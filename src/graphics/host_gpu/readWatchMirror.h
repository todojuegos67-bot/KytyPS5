#pragma once
// wolv-weave-b pieza (c) (KYTY_WEAVE): lecturas vigiladas del PageManager de Wolverine.
// Adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, src/graphics/host_gpu/pageManager.cpp: read_hint,
// read_granules, HasReadWatchers, WatchedRuns), GPL-2, al estado de paginas de Wolverine (PageState con
// access_watchers/write_watchers, los bits stale y offload de cada Region).
//
// The page state of Wolverine's tracker is a bit field changed under its region's spin lock and read nowhere else. A
// thread of the weave reads guest memory through the backing view (memory.h TryGetBackingPointer) without that lock:
// it must know whether the GPU owns a page (its guest bytes are not current: a read watcher, the GPU wrote it, or
// buf-single holds it in VRAM only), and, reading it, that no such change happened meanwhile. This mirror is that
// state for lock-free readers: one byte per page (its bits below, written under the region's lock), one bit per 64 KiB
// granule (some page there is owned: a filter, a superset), and one sequence per region (odd while its bytes change).
//
// Writers (under the region's lock, which serializes them): Begin, Set for each page, End.
// Readers: AnyOwned (the fork's HasReadWatchers), or a watched read: BeginRead, the copy, EndRead (a seqlock across
// the range's regions: true only when no page of the range was owned and no region of it changed during the copy).
// Nothing here runs with KYTY_WEAVE off: the PageManager makes no mirror then.

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <new>

namespace Libs::Graphics::WeaveWatch {

// A page's mirror byte.
enum : uint8_t {
	Access  = 1u << 0u, // access_watchers (GPU-dirty read watcher, tex-offload's hold)
	Write   = 1u << 1u, // write_watchers (CPU-clean)
	Stale   = 1u << 2u, // LazyReadRelease: host no access, the bytes current
	Offload = 1u << 3u, // buf-single: the page's RAM only in VRAM
	Owned   = Access | Offload,
};

constexpr uint64_t PAGE_BITS     = 12;
constexpr uint64_t GRANULE_BITS  = 16; // PageManager::READ_GRANULE_BITS
constexpr uint64_t REGION_BITS   = 22; // TRACKER_REGION_SIZE
constexpr uint64_t ADDRESS_BITS  = 44; // TRACKER_ADDRESS_SIZE
constexpr uint64_t REGION_PAGES  = uint64_t {1} << (REGION_BITS - PAGE_BITS);
constexpr uint64_t GRANULE_PAGES = uint64_t {1} << (GRANULE_BITS - PAGE_BITS);
constexpr uint64_t GRANULES      = uint64_t {1} << (ADDRESS_BITS - GRANULE_BITS);
constexpr uint64_t GRANULE_WORDS = GRANULES / 64;
static_assert(REGION_PAGES % GRANULE_PAGES == 0);
static_assert(std::atomic<uint64_t>::is_always_lock_free && std::atomic<uint8_t>::is_always_lock_free);

// The protection a page's bits give (Region::HostPerms of Wolverine): `native` is NativeUnprotected of its region.
enum class Mode : uint8_t { ReadWrite, Read, NoAccess };
[[nodiscard]] constexpr Mode ModeOf(uint8_t bits, bool native) noexcept {
	if ((bits & (Owned | Stale)) != 0) return Mode::NoAccess;
	if ((bits & Write) != 0 && !native) return Mode::Read;
	return Mode::ReadWrite;
}

struct RegionMirror {
	std::atomic<uint64_t> seq {0};
	std::atomic<uint8_t>  bytes[REGION_PAGES] {};
};

// One bit per granule of the tracker's address space (32 MiB, zero pages from calloc: only what is touched is made).
class Granules {
public:
	Granules() {
		void* memory = std::calloc(GRANULE_WORDS, sizeof(std::atomic<uint64_t>));
		if (memory == nullptr) throw std::bad_alloc();
		m_words = static_cast<std::atomic<uint64_t>*>(memory);
	}
	~Granules() { std::free(m_words); }
	Granules(const Granules&)            = delete;
	Granules& operator=(const Granules&) = delete;

	[[nodiscard]] const std::atomic<uint64_t>* Words() const noexcept { return m_words; }
	[[nodiscard]] bool Test(uint64_t granule) const noexcept {
		return ((m_words[granule / 64].load(std::memory_order_acquire) >> (granule % 64)) & 1u) != 0;
	}
	void Mark(uint64_t granule) noexcept {
		const auto bit = uint64_t {1} << (granule % 64);
		if ((m_words[granule / 64].load(std::memory_order_relaxed) & bit) == 0)
			m_words[granule / 64].fetch_or(bit, std::memory_order_release);
	}
	void Clear(uint64_t granule) noexcept {
		const auto bit = uint64_t {1} << (granule % 64);
		if ((m_words[granule / 64].load(std::memory_order_relaxed) & bit) != 0)
			m_words[granule / 64].fetch_and(~bit, std::memory_order_release);
	}

private:
	std::atomic<uint64_t>* m_words = nullptr;
};

// --- Writers (the region's lock held) ---

inline void Begin(RegionMirror& mirror) noexcept {
	mirror.seq.store(mirror.seq.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_release); // (the odd sequence before any byte of this change)
}

// The page's granule bit is set before its byte says owned (the bits stay a superset of the owned pages).
inline void Set(Granules& granules, RegionMirror& mirror, uint64_t region_base, uint64_t page, uint8_t bits) noexcept {
	if ((bits & Owned) != 0) granules.Mark((region_base >> GRANULE_BITS) + page / GRANULE_PAGES);
	mirror.bytes[page].store(bits, std::memory_order_release);
}

// The granules of pages [first, last) cleared where no page is owned any more, then the even sequence.
inline void End(Granules& granules, RegionMirror& mirror, uint64_t region_base, uint64_t first, uint64_t last) noexcept {
	if (first < last) {
		for (uint64_t g = first / GRANULE_PAGES; g <= (last - 1) / GRANULE_PAGES; ++g) {
			bool owned = false;
			for (uint64_t p = g * GRANULE_PAGES; p < (g + 1) * GRANULE_PAGES && !owned; ++p)
				owned = (mirror.bytes[p].load(std::memory_order_relaxed) & Owned) != 0;
			if (!owned) granules.Clear((region_base >> GRANULE_BITS) + g);
		}
	}
	mirror.seq.store(mirror.seq.load(std::memory_order_relaxed) + 1, std::memory_order_release);
}

// --- Readers (no lock). `find(region_index)`: the region's mirror, null when the region was never made. ---

// Some page of [vaddr, vaddr + size) owned (a hint: it may change at once). A range outside the tracker: true.
template <typename Find>
[[nodiscard]] bool AnyOwned(const Granules& granules, Find&& find, uint64_t vaddr, uint64_t size) noexcept {
	if (size == 0) return false;
	const uint64_t last_byte = vaddr + size - 1;
	if (last_byte < vaddr || (last_byte >> ADDRESS_BITS) != 0) return true;
	for (uint64_t g = vaddr >> GRANULE_BITS; g <= last_byte >> GRANULE_BITS; ++g) {
		if (!granules.Test(g)) continue;
		const RegionMirror* mirror = find(g >> (REGION_BITS - GRANULE_BITS));
		if (mirror == nullptr) continue; // (a granule bit is only set through a region's mirror: a superset)
		const uint64_t from = g == vaddr >> GRANULE_BITS ? vaddr >> PAGE_BITS : g << (GRANULE_BITS - PAGE_BITS);
		const uint64_t to   = g == last_byte >> GRANULE_BITS ? last_byte >> PAGE_BITS : ((g + 1) << (GRANULE_BITS - PAGE_BITS)) - 1;
		for (uint64_t page = from; page <= to; ++page)
			if ((mirror->bytes[page % REGION_PAGES].load(std::memory_order_acquire) & Owned) != 0) return true;
	}
	return false;
}

// The sum of the range's region sequences, or false when one is odd (a change in progress) or the range is outside
// the tracker. A region made later counts 0 before: its first change moves the sum.
template <typename Find>
[[nodiscard]] bool SequenceSum(Find&& find, uint64_t vaddr, uint64_t size, uint64_t* sum) noexcept {
	const uint64_t last_byte = vaddr + size - 1;
	if (size == 0 || last_byte < vaddr || (last_byte >> ADDRESS_BITS) != 0) return false;
	uint64_t total = 0;
	for (uint64_t r = vaddr >> REGION_BITS; r <= last_byte >> REGION_BITS; ++r) {
		if (const RegionMirror* mirror = find(r); mirror != nullptr) {
			const auto seq = mirror->seq.load(std::memory_order_acquire);
			if ((seq & 1u) != 0) return false;
			total += seq;
		}
	}
	*sum = total;
	return true;
}

// A watched read of [vaddr, vaddr + size): BeginRead (false: owned, or changing: do not read), the copy, EndRead
// (false: discard the copy). Sequences only rise, so an unchanged sum is unchanged sequences.
template <typename Find>
[[nodiscard]] bool BeginRead(const Granules& granules, Find&& find, uint64_t vaddr, uint64_t size,
                             uint64_t* stamp) noexcept {
	if (!SequenceSum(find, vaddr, size, stamp)) return false;
	return !AnyOwned(granules, find, vaddr, size);
}

template <typename Find>
[[nodiscard]] bool EndRead(Find&& find, uint64_t vaddr, uint64_t size, uint64_t stamp) noexcept {
	std::atomic_thread_fence(std::memory_order_acquire); // (the copy's loads before the sequences read again)
	uint64_t now = 0;
	return SequenceSum(find, vaddr, size, &now) && now == stamp;
}

// The runs of [vaddr, vaddr + size) (whole pages) whose mode is not ReadWrite, adjacent runs of one mode joined:
// `run(address, bytes, mode)` for each, in order. `native(region_index)`: NativeUnprotected. Lock-free (each byte read
// once). A range outside the tracker: nothing.
template <typename Find, typename Native, typename Run>
void ForEachWatchedRun(Find&& find, Native&& native, uint64_t vaddr, uint64_t size, Run&& run) {
	const uint64_t last_byte = vaddr + size - 1;
	if (size == 0 || last_byte < vaddr || (last_byte >> ADDRESS_BITS) != 0) return;
	uint64_t open_address = 0, open_bytes = 0;
	Mode     open_mode    = Mode::ReadWrite;
	for (uint64_t page = vaddr >> PAGE_BITS; page <= last_byte >> PAGE_BITS;) {
		const uint64_t      region = page >> (REGION_BITS - PAGE_BITS);
		const uint64_t      stop   = std::min((region + 1) << (REGION_BITS - PAGE_BITS), (last_byte >> PAGE_BITS) + 1);
		const RegionMirror* mirror = find(region);
		if (mirror == nullptr) { // (never watched)
			page = stop;
			continue;
		}
		const bool is_native = native(region);
		for (; page < stop; ++page) {
			const auto mode = ModeOf(mirror->bytes[page % REGION_PAGES].load(std::memory_order_acquire), is_native);
			if (mode == Mode::ReadWrite) continue;
			const uint64_t address = page << PAGE_BITS;
			if (open_bytes != 0 && open_address + open_bytes == address && open_mode == mode) {
				open_bytes += uint64_t {1} << PAGE_BITS;
				continue;
			}
			if (open_bytes != 0) run(open_address, open_bytes, open_mode);
			open_address = address;
			open_bytes   = uint64_t {1} << PAGE_BITS;
			open_mode    = mode;
		}
	}
	if (open_bytes != 0) run(open_address, open_bytes, open_mode);
}

} // namespace Libs::Graphics::WeaveWatch
