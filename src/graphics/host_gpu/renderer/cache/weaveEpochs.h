#pragma once
// wolv-weave-b pieza (d) (KYTY_WEAVE): epocas y registro de buferes e imagenes, para la comprobacion de confianza del
// weave al empalmar (lo que un worker resolvio sigue siendo lo que el hilo GPU resolveria). Adaptado de
// DevList1454/KytyPS5 (weave-base 7bc1a47b2: BufferCache m_registration_epoch / m_region_registrations /
// m_reg_granule_epochs / RegisteredSince / RegisteredSinceExact, TextureCache m_resolution_epoch / m_registration_log /
// m_registration_pages / StampOverlaps / StillResolved / StillResolvedExact / OverlapStampsCover / m_erase_epoch), GPL-2,
// sin dependencias de las caches: BufferCache y TextureCache de Wolverine lo llaman solo con KYTY_WEAVE.
//
// Threads: the GPU thread alone registers (Note*) and asks the exact questions (Since*, the log); any thread may read
// the published epochs (Epoch, RegionEpoch). Publication order (the fork's, see BufferCache::ChangeRegister there): the
// caller's lookup structure first (the page table entries), then the region epochs, then the global epoch, so a reader
// that acquires an epoch E and then reads an entry sees an entry at least as new as E; a commit that finds nothing
// registered over its range since E then knows the entry it read is the current one.

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <new>
#include <unordered_map>
#include <vector>

namespace Libs::Graphics::WeaveEpochs {

// Epochs of the leaves of a sparse table over the 44-bit address space, `bits` per entry (GPU thread only).
template <uint64_t EntryBits, uint64_t LeafBits>
class SparseStamps {
public:
	void Stamp(uint64_t begin, uint64_t size, uint64_t epoch) {
		if (size == 0) return;
		for (uint64_t e = begin >> EntryBits, last = (begin + size - 1) >> EntryBits; e <= last; ++e) {
			auto& leaf = m_leaves[e >> LeafBits];
			if (!leaf) leaf = std::make_unique<uint64_t[]>(LeafMask + 1);
			leaf[e & LeafMask] = epoch;
		}
	}
	// Some entry of the range stamped after `epoch`.
	[[nodiscard]] bool Since(uint64_t begin, uint64_t size, uint64_t epoch) const {
		if (size == 0) return false;
		for (uint64_t e = begin >> EntryBits, last = (begin + size - 1) >> EntryBits; e <= last;) {
			const uint64_t stop = std::min(last, e | LeafMask);
			if (const auto it = m_leaves.find(e >> LeafBits); it != m_leaves.end()) {
				const uint64_t* epochs = it->second.get();
				for (uint64_t i = e & LeafMask; i <= (stop & LeafMask); ++i)
					if (epochs[i] > epoch) return true;
			}
			e = stop + 1;
		}
		return false;
	}

private:
	static constexpr uint64_t                                 LeafMask = (uint64_t {1} << LeafBits) - 1;
	std::unordered_map<uint64_t, std::unique_ptr<uint64_t[]>> m_leaves;
};

// ---- Buffers ----
class BufferRegistrations {
public:
	static constexpr uint64_t RegionBits  = 22; // TRACKER_REGION_SIZE
	static constexpr uint64_t AddressBits = 44; // TRACKER_ADDRESS_SIZE
	static constexpr uint64_t RegionCount = uint64_t {1} << (AddressBits - RegionBits);

	BufferRegistrations() {
		// (32 MiB of zero pages: only the regions registered in are touched.)
		void* memory = std::calloc(RegionCount, sizeof(std::atomic<uint64_t>));
		if (memory == nullptr) throw std::bad_alloc();
		m_regions = static_cast<std::atomic<uint64_t>*>(memory);
	}
	~BufferRegistrations() { std::free(m_regions); }
	BufferRegistrations(const BufferRegistrations&)            = delete;
	BufferRegistrations& operator=(const BufferRegistrations&) = delete;

	// GPU thread: a buffer over [begin, begin + size) registered or unregistered; its lookup entries already stored.
	uint64_t Note(uint64_t begin, uint64_t size) {
		const auto epoch = m_epoch.load(std::memory_order_relaxed) + 1;
		m_granules.Stamp(begin, size, epoch);
		if (size != 0)
			for (uint64_t r = begin >> RegionBits, last = (begin + size - 1) >> RegionBits; r <= last && r < RegionCount; ++r)
				m_regions[r].store(epoch, std::memory_order_release);
		m_epoch.store(epoch, std::memory_order_release); // (last: an epoch read covers every region store of it)
		return epoch;
	}
	[[nodiscard]] uint64_t Epoch() const noexcept { return m_epoch.load(std::memory_order_acquire); }
	[[nodiscard]] uint64_t RegionEpoch(uint64_t vaddr) const noexcept {
		const auto r = vaddr >> RegionBits;
		return r < RegionCount ? m_regions[r].load(std::memory_order_acquire) : 0;
	}
	// A buffer registered or unregistered in the tracker regions of the range since `epoch` (any thread).
	[[nodiscard]] bool Since(uint64_t vaddr, uint64_t size, uint64_t epoch) const noexcept {
		if (size == 0) return false;
		for (uint64_t r = vaddr >> RegionBits, last = (vaddr + size - 1) >> RegionBits; r <= last; ++r)
			if (r >= RegionCount || m_regions[r].load(std::memory_order_acquire) > epoch) return true;
		return false;
	}
	// The same over the range's 16 KiB granules (GPU thread).
	[[nodiscard]] bool SinceExact(uint64_t vaddr, uint64_t size, uint64_t epoch) const {
		return m_granules.Since(vaddr, size, epoch);
	}

private:
	std::atomic<uint64_t>   m_epoch {1};
	std::atomic<uint64_t>*  m_regions = nullptr;
	SparseStamps<14, 16>    m_granules;
};

// ---- Images ----
class ImageRegistrations {
public:
	static constexpr uint64_t PageBits = 20; // ImagePageTable's
	static constexpr size_t   LogMax   = 8192;

	struct Entry {
		uint64_t epoch, begin, end;
	};

	// GPU thread (m_lock held): an image over [begin, end) registered or unregistered. `overlapping`: the registered
	// images over its bytes at this moment (the image itself included), each stamped with the epoch (StillResolvedStamped).
	template <typename Ids>
	uint64_t Note(uint64_t begin, uint64_t end, const Ids& overlapping) {
		const auto epoch = m_resolution_epoch.load(std::memory_order_relaxed) + 1;
		if (m_log.size() >= LogMax) m_log.erase(m_log.begin(), m_log.begin() + LogMax / 2);
		m_log.push_back({epoch, begin, end});
		m_pages.Stamp(begin, end - begin, epoch);
		for (const uint64_t id: overlapping) m_overlap[id] = epoch;
		if (m_overlap_from == UINT64_MAX) m_overlap_from = epoch; // (every entry from here on is stamped)
		m_resolution_epoch.store(epoch, std::memory_order_release);
		return epoch;
	}
	// An image's slot erased (its id is not reused: a reuse has another generation). Any thread.
	void NoteErase() noexcept { m_erase_epoch.fetch_add(1, std::memory_order_release); }
	// GPU thread: the stamp of an image unregistered dropped (no proof holds for it; keeps the map to the registered).
	void Forget(uint64_t id) { m_overlap.erase(id); }
	[[nodiscard]] uint64_t ResolutionEpoch() const noexcept { return m_resolution_epoch.load(std::memory_order_acquire); }
	[[nodiscard]] uint64_t EraseEpoch() const noexcept { return m_erase_epoch.load(std::memory_order_acquire); }
	// The log reaches back to `epoch` (every entry after it is still in the log).
	[[nodiscard]] bool LogReaches(uint64_t epoch) const noexcept {
		return m_log.empty() || m_log.front().epoch <= epoch + 1;
	}
	// The epoch of the oldest entry the log keeps (0: none): every entry since is kept.
	[[nodiscard]] uint64_t LogFront() const noexcept { return m_log.empty() ? 0 : m_log.front().epoch; }
	// Some registration over the range's 1 MiB pages since `epoch`.
	[[nodiscard]] bool PagesSince(uint64_t address, uint64_t size, uint64_t epoch) const {
		return m_pages.Since(address, size, epoch);
	}
	// No registration overlapping [address, end) since `epoch`, by the log's exact ranges (false: one did, or the log
	// no longer reaches back).
	[[nodiscard]] bool NoneSinceExact(uint64_t address, uint64_t end, uint64_t epoch) const {
		if (!PagesSince(address, end - address, epoch)) return true;
		if (!LogReaches(epoch)) return false;
		for (auto entry = m_log.rbegin(); entry != m_log.rend() && entry->epoch > epoch; ++entry)
			if (entry->begin < end && address < entry->end) return false;
		return true;
	}
	// (18/12 g, solo para el informe) Por que NoneSinceExact dio false: las altas/bajas que solapan [address, end) desde
	// `epoch` (`count`), la mas reciente en `newest`. False: el log no llega (o ninguna: no deberia pasar).
	[[nodiscard]] bool OverlapsSince(uint64_t address, uint64_t end, uint64_t epoch, Entry& newest, uint32_t& count) const {
		count = 0;
		if (!LogReaches(epoch)) return false;
		for (auto entry = m_log.rbegin(); entry != m_log.rend() && entry->epoch > epoch; ++entry)
			if (entry->begin < end && address < entry->end) {
				if (count++ == 0) newest = *entry;
			}
		return count != 0;
	}
	// Every registration after `epoch` was stamped into the images over its bytes, and the log reaches back.
	[[nodiscard]] bool OverlapStampsCover(uint64_t epoch) const noexcept {
		return m_overlap_from != UINT64_MAX && m_overlap_from <= epoch + 1 && LogReaches(epoch);
	}
	// With OverlapStampsCover(epoch): no registration after `epoch` overlapped image `id`'s bytes.
	[[nodiscard]] bool StampedSince(uint64_t id, uint64_t epoch) const {
		const auto it = m_overlap.find(id);
		return it != m_overlap.end() && it->second > epoch;
	}

private:
	std::atomic<uint64_t>                  m_resolution_epoch {1};
	std::atomic<uint64_t>                  m_erase_epoch {0};
	std::vector<Entry>                     m_log;
	SparseStamps<PageBits, 14>             m_pages;
	std::unordered_map<uint64_t, uint64_t> m_overlap;
	uint64_t                               m_overlap_from = UINT64_MAX;
};

} // namespace Libs::Graphics::WeaveEpochs
