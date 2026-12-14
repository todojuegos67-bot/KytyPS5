#pragma once
// The speculative translation of the calling thread (KYTY_SPECULATE, docs/PARALLEL-TRANSLATION.md), as the caches
// see it. A speculation records the GPU work of a graphics command buffer into its own command buffers without
// changing what other translations see: what the work needs from the shared caches is noted here and done when the
// translation is committed, in guest order, before its command buffers are submitted (uploads of the ranges it
// reads, page-table preparation for its BDA reads), or after them (the ranges it writes become GPU-owned, image
// layouts, guest memory writes of the command processor). Its own later decisions see those notes (a range it will
// upload counts as clean, one it writes as GPU-modified, an image as its work left it).
//
// A packet whose translation needs more (a buffer or image to create, a texture to upload, a program to compile,
// the normal path) is refused (Refuse). A draw or dispatch the speculation cannot take becomes a hole: the work
// recorded so far is a segment, the commit translates the packet the normal way between it and the next segment.
// At any other refused packet the speculation stops; what it recorded before is committed and the command buffer is
// translated on from there.

#include "common/slotVector.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/rangeSet.h"
#include "graphics/host_gpu/regionDefinitions.h"
#include "graphics/host_gpu/renderer/image/imageInfo.h" // (huecos CLEAR: PreClear)
#include "label-pages.h" // (up1120, upstream a8b5a8c)

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <immintrin.h>
#include <mutex>

#include "local/tej-lag.h"
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "local/prep-mt-notas.h" // (prep-mt: escrituras del emulador por pagina)

namespace Libs::Graphics {
class Image;
class StreamBuffer;
} // namespace Libs::Graphics

namespace Libs::LibKernel::Memory {
bool TryReadBackingToHost(uint64_t vaddr, void* data, uint64_t size);
bool ReadFaults(uint64_t vaddr, uint64_t size);
} // namespace Libs::LibKernel::Memory

namespace Libs::Graphics::Spec {

// (modo4-verifica 2) Guest bytes for the clean-read checks: from the backing (no page fault); where it has no single
// mapping, straight from guest memory when no read watcher is there (no fault reads GPU data back: as the translation
// read them). False: not readable without a fault (the check stops: redone in order).
inline bool ReadForCheck(uint64_t vaddr, void* data, uint64_t size) {
	if (Libs::LibKernel::Memory::TryReadBackingToHost(vaddr, data, size)) return true;
	if (Libs::LibKernel::Memory::ReadFaults(vaddr, size)) return false;
	std::memcpy(data, reinterpret_cast<const void*>(vaddr), size);
	return true;
}

struct Range {
	uint64_t begin = 0, end = 0;
};

// A guest memory write of the command processor (a label) or a copy made on the CPU (a linear copy:
// BufferCache::CopyBuffer), applied at commit in order.
// (tej-cosibles) Los bytes que una lectura limpia leyo (los mismos que la traduccion usa), para quien los quiera
// (la sombra de KYTY_TEJ: valida por VALOR en el render). Nulo: nada (todo lo demas, identico).
inline thread_local void (*t_clean_value_hook)(uint64_t address, uint64_t bytes, const void* data) = nullptr;
inline void CleanValue(uint64_t address, uint64_t bytes, const void* data) {
	if (t_clean_value_hook != nullptr) t_clean_value_hook(address, bytes, data);
}
// (corte-limpias, 12-14) Worker threads (Speculation::AheadRun) keep each clean read's bytes hash (State::clean_vals):
// the commit hashes the guest memory again and stops (the render thread translates the rest in order) where the game's
// CPU rewrote what the worker read (V#/T#/S# descriptors, user data tables, constants, indirect args read on the CPU)
// after it translated. Its writes are not in the effects log (only the emulator's are) and the fault path does not note
// them as host writes: before this nothing saw them (par-verifica H3). The state pass and the render thread: off.
inline thread_local bool t_track_values = false;
struct CleanVal {
	uint64_t address = 0, hash = 0;
	uint32_t bytes = 0;
};
struct MemoryWrite {
	uint64_t address = 0;
	uint64_t value   = 0; // a copy's source address
	uint32_t size    = 0; // 4 or 8; a copy's bytes
	bool     copy    = false;
};

// A word read from the pending guest memory writes of a speculation before it (State::previous), and a wait
// found satisfied: the commit checks memory still holds that word / the wait is still satisfied before the segment.
struct ChainRead {
	uint64_t address = 0;
	uint32_t value   = 0;
};
struct WaitCheck {
	uint64_t address = 0, reference = 0, mask = 0;
	uint32_t function = 0, bytes = 4;
};
// (corte-anillo, 12-14) A copy the translation made of guest memory into its upload ring (TableBlocks' copy of a small
// CPU-written range, the v5 copy of BufferCache): the bytes as they were at translation, frozen in the ring. The game's
// CPU writes them again between a worker's translation and the commit (per-frame constants of lights/torches: log
// 20261214-033251-232), and neither the commit's checks (the effects log only has the emulator's writes) nor the H1
// upload (buffer ranges, not ring copies) see it: the commit copies the bytes as they are NOW into the same place of the
// ring before the segment (Speculation::RefreshRingCopies) = what the in-order translation copies.
struct RingCopy {
	uint64_t address = 0, size = 0, hash = 0;
	uint8_t* host    = nullptr; // the ring's mapping (persistent; the ring space is fenced only at the commit)
};
[[nodiscard]] inline uint64_t RingHash(const uint8_t* d, uint64_t n) noexcept {
	uint64_t h = 0x9e3779b97f4a7c15ull ^ n, i = 0;
	for (; i + 8 <= n; i += 8) {
		uint64_t w;
		std::memcpy(&w, d + i, 8);
		h = (h ^ w) * 0xff51afd7ed558ccdull;
		h ^= h >> 32u;
	}
	if (i < n) {
		uint64_t w = 0;
		std::memcpy(&w, d + i, n - i);
		h = (h ^ w) * 0xc4ceb9fe1a85ec53ull;
	}
	return h ^ (h >> 29u);
}

// The notes' counts: a segment's notes are those after the previous segment's counts, up to its own.
struct Counts {
	size_t current = 0, written = 0, bda = 0, invalidated = 0, writes = 0, touched_images = 0, touched_buffers = 0,
	       clean_reads = 0, feedbacks = 0, buffer_ranges = 0, sets = 0, chain_reads = 0, waits = 0, cpu_copies = 0, ring_copies = 0,
	       clean_vals = 0, pre_clears = 0;
};

// An image's barrier state as a segment found it (the commit transitions the image there first if other work moved
// it since) and as it left it.
struct ImageUse {
	Image*                        image  = nullptr;
	uint64_t                      serial = 0;
	VulkanImageState              found, left;
	std::vector<VulkanImageState> found_subresources, left_subresources;
	uint64_t                      found_group = 0, left_group = 0; // Image::transit_group
};

// The 64 KiB granules ranges were added over, hashed into 4096 bits (a range over 64 granules or more: all): one look
// before a range set's search, for reads mostly of memory nothing pending writes.
struct GranuleFilter {
	std::array<uint64_t, 64> bits {};
	bool                     all = false;
	[[nodiscard]] static uint32_t Bit(uint64_t granule) noexcept {
		return static_cast<uint32_t>((granule * 0x9E3779B97F4A7C15ull) >> 52u);
	}
	void Add(uint64_t address, uint64_t size) noexcept {
		if (size == 0) return;
		const auto first = address >> 16u, last = (address + size - 1) >> 16u;
		if (last - first >= 64) {
			all = true;
			return;
		}
		for (auto granule = first; granule <= last; ++granule) bits[Bit(granule) >> 6u] |= uint64_t {1} << (Bit(granule) & 63u);
	}
	[[nodiscard]] bool MayHold(uint64_t address, uint64_t size) const noexcept {
		if (all) return true;
		if (size == 0) return false;
		const auto first = address >> 16u, last = (address + size - 1) >> 16u;
		if (last - first >= 64) return true;
		for (auto granule = first; granule <= last; ++granule)
			if (((bits[Bit(granule) >> 6u] >> (Bit(granule) & 63u)) & 1u) != 0) return true;
		return false;
	}
	void Merge(const GranuleFilter& other) noexcept {
		all = all || other.all;
		for (size_t i = 0; i < bits.size(); ++i) bits[i] |= other.bits[i];
	}
	void Clear() noexcept {
		bits.fill(0);
		all = false;
	}
};

struct Segment {
	Counts                end;
	bool                  bda_all = false; // all BDA ranges prepared before it (an unbounded plan)
	std::vector<ImageUse> images;
	size_t                recorded = 0; // the recorder's recorded command buffers up to this count
};

// An image's barrier state as the speculation's work leaves it so far (Image::GetBarriers uses it), and as the open
// segment found it (`used`: the open segment transitioned it).
struct ImageEntry {
	Image*                        image  = nullptr;
	uint64_t                      serial = 0;
	VulkanImageState              state;
	std::vector<VulkanImageState> subresources;
	uint64_t                      group = 0;
	bool                          used  = false;
	VulkanImageState              found;
	std::vector<VulkanImageState> found_subresources;
	uint64_t                      found_group = 0;
};

struct State {
	// What the work needs, in order, for all segments (Segment::end splits them):
	// - ranges it reads, made current before it (buffer uploads); ranges it writes (obtained written before it:
	//   their CPU-dirty pages uploaded, then GPU-owned);
	// - BDA read ranges (GpuResourceManager::PrepareBdaReadRanges) before it;
	// - TextureCache::InvalidateMemoryFromGPU calls (formatted buffers the work writes), before it;
	// - guest memory writes (labels, linear copies made on the CPU) and copy feedback snapshots of what its linear copies
	//   made on the GPU (BufferCache::ScheduleCopyFeedback), after it;
	// - the images and buffers it uses, touched in the caches' LRU after it (an image only a speculation uses must
	//   not age out under it);
	// - guest memory it read on the CPU as no GPU work had written it: a hole that writes it there since stops the
	//   commit before the segment.
	std::vector<Range>                       current, written, invalidated, clean_reads, feedbacks;
	// - the ranges of the game buffers it uses on the GPU (their buffers registered over them still: none registered
	//   or unregistered in their tracker regions since it began);
	std::vector<Range> buffer_ranges;
	// - the descriptor sets it binds (a hole that retires one stops the commit before it: it may be reused under it);
	std::vector<uint64_t> sets;
	// - words it read from a previous speculation's pending writes, and the waits it found satisfied (ChainRead);
	std::vector<ChainRead> chain_reads;
	std::vector<WaitCheck> waits;
	// - the sources and destinations of the copies it makes on the CPU at its commit (in order: what the guest or the
	//   processor writes there before is copied, or copied over): no GPU work may have written them since.
	std::vector<Range> cpu_copies;
	// - (corte-anillo) the guest memory it copied into its upload rings, refreshed at its commit (RingCopy).
	std::vector<RingCopy> ring_copies;
	std::vector<CleanVal> clean_vals; // (corte-limpias)
	size_t                unhashed_from = SIZE_MAX; // (modo4-verifica) first segment with a clean read not kept
	// - (huecos CLEAR) the pending DCC fast clears of color targets its draws drew into instead of being holes: the commit
	//   applies each (TextureCache::ApplyPendingDccClear, FindRenderTarget's clear) before the segment, in the scheduler's
	//   command buffer, with the cache's state then.
	struct PreClear {
		Image*                    image  = nullptr;
		uint64_t                  serial = 0;
		Common::SlotId id;
		ImageInfo      info; // the target's, as the registers ask (its metadata: the surface and its clear register)
		ImageViewInfo  view;
	};
	std::vector<PreClear> pre_clears;
	std::vector<GuestRange>                  bda;
	bool                                     bda_all = false; // the open segment's
	std::vector<MemoryWrite>                 writes;
	std::vector<std::pair<Image*, uint64_t>> touched_images; // and the serial
	// (corte-tex, 12-14) Per touched image (same index): its CPU/buffer dirty bits when the translation used it
	// (DirtyBits). The commit stops when they are set now and were not then: the game wrote the texture (or a GPU buffer
	// write its bytes) between the worker's translation and the commit; the in-order translation would upload it there.
	std::vector<uint8_t> touched_dirty;
	std::vector<Common::SlotId>              touched_buffers;
	// All segments' current and written ranges and guest memory writes, for the caches' questions; the open
	// segment's guest memory writes (made after its work: its work cannot read them) and the sources of its copies
	// (read after its work: its work cannot write them).
	RangeSet current_set, written_set, journal_set, open_journal_set, open_copy_sources;
	std::vector<Segment>                     closed;
	std::vector<ImageEntry>                  overlay;
	std::unordered_map<const Image*, size_t> overlay_index;
	std::vector<size_t>                      used; // overlay entries the open segment transitioned
	// The upload rings its work reads (BufferCache::GetTableUploadBuffer, GetShaderUploadBuffer): its own, what they
	// fence gets the commit's tick.
	StreamBuffer* table_upload  = nullptr;
	StreamBuffer* shader_upload = nullptr;
	// Why the packet being translated cannot be (null: it can); whether the speculation stops there even when the
	// packet could be a hole (Stop).
	const char* refused = nullptr;
	bool        stop    = false;
	// The speculation of the command buffer before this one while it is not committed (run-ahead): its pending guest
	// memory writes, the ranges its work writes and the image states it leaves are this one's too (ReadJournaled,
	// JournalIntersects, WrittenIntersects, ChainImage). Null: none. What the speculations before it write, merged
	// (Inherit: one lookup, the chain walked when it hits).
	std::atomic<const State*> previous {nullptr}; // (unlinked by the thread that commits)
	RangeSet                  chain_journal, chain_written;
	// The granules of journal_set, written_set, chain_journal and chain_written (a look before their searches).
	GranuleFilter pending;
	// The notes as the packet being translated found them (Mark): a refused packet leaves none (Rollback). (Its image
	// transitions stay: they are recorded, the overlay holds where they leave the images.)
	Counts   checkpoint;
	bool     checkpoint_bda_all = false;
	uint64_t checkpoint_work    = 0; // LocalVulkanRecording::RecordedWrites()
	size_t   checkpoint_meta    = 0; // (huecos CLEAR) meta_facts.size()

	[[nodiscard]] Counts Sizes() const noexcept {
		return {current.size(),        written.size(),         bda.size(),         invalidated.size(), writes.size(),
		        touched_images.size(), touched_buffers.size(), clean_reads.size(), feedbacks.size(), buffer_ranges.size(),
		        sets.size(),           chain_reads.size(),     waits.size(),       cpu_copies.size(),
		        ring_copies.size(),    clean_vals.size(),      pre_clears.size()};
	}
	// Its pending guest memory writes or a previous speculation's over the range; the ranges its work or a previous
	// one's writes.
	[[nodiscard]] bool JournalIntersects(uint64_t address, uint64_t size) const {
		return pending.MayHold(address, size) &&
		       (journal_set.Intersects(address, size) || chain_journal.Intersects(address, size));
	}
	[[nodiscard]] bool WrittenIntersects(uint64_t address, uint64_t size) const {
		return pending.MayHold(address, size) &&
		       (written_set.Intersects(address, size) || chain_written.Intersects(address, size));
	}
	// After `previous` is set: what the speculations before it not committed yet write (one committed is unlinked:
	// memory holds its writes).
	void Inherit() {
		chain_journal.Clear();
		chain_written.Clear();
		for (const State* state = previous.load(); state != nullptr; state = state->previous.load()) {
			state->journal_set.ForEach([&](uint64_t begin, uint64_t end) { chain_journal.Add(begin, end - begin); });
			state->written_set.ForEach([&](uint64_t begin, uint64_t end) { chain_written.Add(begin, end - begin); });
			pending.Merge(state->pending);
		}
	}
	// An image as the latest speculation before it leaves it (null: none used it).
	[[nodiscard]] const ImageEntry* ChainImage(const Image* image, uint64_t serial) const {
		for (const State* state = previous.load(); state != nullptr; state = state->previous.load())
			if (const auto found = state->overlay_index.find(image); found != state->overlay_index.end())
				return state->overlay[found->second].serial == serial ? &state->overlay[found->second] : nullptr;
		return nullptr;
	}
	[[nodiscard]] Counts Sealed() const noexcept { return closed.empty() ? Counts {} : closed.back().end; }

	void NoteCurrent(uint64_t address, uint64_t size) {
		if (Note(current, Sealed().current, address, size)) current_set.Add(address, size);
	}
	void NoteWritten(uint64_t address, uint64_t size) {
		if (Note(written, Sealed().written, address, size)) {
			written_set.Add(address, size);
			pending.Add(address, size);
		}
	}
	void NoteInvalidated(uint64_t address, uint64_t size) { (void)Note(invalidated, Sealed().invalidated, address, size); }
	// (corte-limpias) A clean read: noted; on a worker thread its bytes' hash is kept too (read from the backing, no
	// page fault), for the commit to compare (Speculation::CommitSegments).
	void NoteCleanRead(uint64_t address, uint64_t size) {
		(void)Note(clean_reads, Sealed().clean_reads, address, size);
		// (modo4-verifica, 12-14) Any size, in pieces of MaxCleanVal (before: reads over 4 KiB were never checked).
		if (t_track_values && size != 0) {
			static thread_local uint8_t tmp[MaxCleanVal];
			for (uint64_t at = 0; at < size; at += MaxCleanVal) {
				const uint64_t n = std::min<uint64_t>(MaxCleanVal, size - at);
				if (ReadForCheck(address + at, tmp, n)) KeepValue(address + at, n, tmp);
				else NoteUnhashed();
			}
		}
	}
	// A clean read whose bytes are a ring copy (NoteRingCopy: refreshed at the commit, not a stop): noted only.
	void NoteCleanReadRing(uint64_t address, uint64_t size) { (void)Note(clean_reads, Sealed().clean_reads, address, size); }
	// A clean read and its bytes (the ones the translation uses): noted, kept, and the hook (par-verifica H3).
	void NoteCleanValue(uint64_t address, uint64_t size, const void* data) {
		(void)Note(clean_reads, Sealed().clean_reads, address, size);
		if (t_track_values && size != 0) KeepValue(address, size, data);
		CleanValue(address, size, data);
	}
	static constexpr uint64_t MaxCleanVal = 4096;
	// (modo4-verifica) A clean read whose bytes could not be kept: the commit cannot check it, the segment is redone in order.
	void NoteUnhashed() noexcept { unhashed_from = std::min(unhashed_from, closed.size()); }
	// (modo4-verifica) Kept in pieces of at most MaxCleanVal bytes: CorteLimpias::Check hashes into a MaxCleanVal buffer
	// (before: NoteCleanValue kept reads of any size and the check overflowed its stack buffer past 4 KiB).
	void KeepValue(uint64_t address, uint64_t size, const void* data) {
		const auto* bytes = static_cast<const uint8_t*>(data);
		for (uint64_t at = 0; at < size; at += MaxCleanVal) KeepPiece(address + at, std::min<uint64_t>(MaxCleanVal, size - at), bytes + at);
	}
	void KeepPiece(uint64_t address, uint64_t size, const void* data) {
		const auto h = RingHash(static_cast<const uint8_t*>(data), size);
		if (clean_vals.size() > Sealed().clean_vals && clean_vals.back().address == address && clean_vals.back().bytes == size &&
		    clean_vals.back().hash == h)
			return;
		clean_vals.push_back({address, h, static_cast<uint32_t>(size)});
	}
	void NoteBufferRange(uint64_t address, uint64_t size) { (void)Note(buffer_ranges, Sealed().buffer_ranges, address, size); }
	void NoteCpuCopy(uint64_t address, uint64_t size) { (void)Note(cpu_copies, Sealed().cpu_copies, address, size); }
	// (corte-anillo) `bytes` (read from guest memory now) were copied to `host` in its upload ring.
	void NoteRingCopy(uint64_t address, const void* bytes, uint64_t size, void* host) {
		if (size == 0 || host == nullptr) return;
		ring_copies.push_back({address, size, RingHash(static_cast<const uint8_t*>(bytes), size), static_cast<uint8_t*>(host)});
		CleanValue(address, size, bytes); // (par-verifica H3 sees them too)
	}
	void NoteSet(uint64_t set) {
		if (sets.size() == Sealed().sets || sets.back() != set) sets.push_back(set);
	}
	// What it holds of surface metadata clears (TextureCache::IsMetaCleared), by slice (all: UINT32_MAX), from a segment
	// on: found not cleared (the commit checks it before the segments that relied on it, first..last); consumed by a
	// hole whose draw the normal path clears a target for (NativeXprEmitTargets, TableTransit: the segment after it
	// finds it not cleared, checked as well); cleared by a hole (a compute clear the normal path consumes: the draws
	// after it are holes that apply it).
	struct MetaFact {
		uint64_t address = 0;
		uint32_t slice   = 0;
		bool     cleared = false;
		size_t   first = 0, last = 0;
		bool     pre     = false; // (huecos CLEAR) consumed by the commit before segment `first` (PreClear): not checked there
	};
	std::vector<MetaFact> meta_facts;

	// IsMetaCleared's answer for the open segment from the latest fact: 1 cleared, 0 not, -1 none (the cache answers).
	// Without one of its own, as a speculation before it not committed yet leaves the surface: cleared by a hole of
	// its (the draw here is a hole that applies the clear), or not (noted: the commit checks it).
	[[nodiscard]] int KnownMeta(uint64_t address, uint32_t slice) noexcept {
		MetaFact* latest = nullptr;
		for (auto& fact: meta_facts)
			if ((fact.address == address || (fact.address == 0 && fact.cleared)) && (fact.slice == slice || fact.slice == UINT32_MAX) &&
			    fact.first <= closed.size() &&
			    (latest == nullptr || fact.first >= latest->first))
				latest = &fact;
		if (latest != nullptr) {
			if (latest->cleared) return 1;
			latest->last = std::max(latest->last, closed.size());
			return 0;
		}
		for (const State* state = previous.load(); state != nullptr; state = state->previous.load()) {
			const MetaFact* last = nullptr;
			for (const auto& fact: state->meta_facts)
				if ((fact.address == address || (fact.address == 0 && fact.cleared)) &&
				    (fact.slice == slice || fact.slice == UINT32_MAX) && (last == nullptr || fact.first >= last->first))
					last = &fact;
			if (last == nullptr) continue;
			if (last->cleared) return 1;
			NoteMetaRead(address, slice);
			return 0;
		}
		return -1;
	}
	void NoteMetaRead(uint64_t address, uint32_t slice) {
		meta_facts.push_back({address, slice, false, closed.size(), closed.size()});
	}
	// The open segment's packet is a hole that consumes the clear / clears the surface.
	void ConsumeMeta(uint64_t address, uint32_t slice) {
		meta_facts.push_back({address, slice, false, closed.size() + 1, closed.size() + 1});
	}
	// (huecos CLEAR) The open segment's draw draws into the target: the commit applies the clear before the segment.
	void PreConsumeMeta(uint64_t address, uint32_t slice) {
		meta_facts.push_back({address, slice, false, closed.size(), closed.size(), true});
	}
	void PredictClear(uint64_t address) { meta_facts.push_back({address, UINT32_MAX, true, closed.size() + 1, closed.size() + 1}); }
	void Journal(uint64_t address, uint64_t value, uint32_t size, bool copy = false) {
		writes.push_back({address, value, size, copy});
		journal_set.Add(address, size);
		pending.Add(address, size);
		open_journal_set.Add(address, size);
		if (copy) open_copy_sources.Add(value, size);
	}
	// The words at `address` as the translation reads them: as the processor's pending writes leave them (in order it
	// writes before the commands after it; a copy's word is its source's), its own, then a previous speculation's;
	// false when one is the GPU's (its own work's or a previous one's), a write it took back (a hole's, made before the
	// work after it) or a copy's source a write is pending over. A word a previous one gives is noted (chain_reads),
	// one memory gives is a clean read (`clean`: noted; the source a copy of its own reads too).
	[[nodiscard]] bool ReadJournaled(uint64_t address, uint32_t count, uint32_t* out, bool clean = true) {
		// (Mostly nothing pending over the words: one look for all of them.)
		const uint64_t bytes = uint64_t {4} * count;
		if (bytes != 0 && !pending.MayHold(address, bytes)) {
			std::memcpy(out, reinterpret_cast<const void*>(address), bytes);
			if (clean) NoteCleanValue(address, bytes, out);
			return true;
		}
		if (bytes != 0 && !journal_set.Intersects(address, bytes) && !written_set.Intersects(address, bytes) &&
		    !chain_written.Intersects(address, bytes) &&
		    (previous.load(std::memory_order_relaxed) == nullptr || !chain_journal.Intersects(address, bytes))) {
			std::memcpy(out, reinterpret_cast<const void*>(address), bytes);
			if (clean) NoteCleanValue(address, bytes, out);
			return true;
		}
		for (uint32_t i = 0; i < count; ++i) {
			const uint64_t at = address + 4ull * i;
			const State*   by = nullptr;
			if (!ReadWord(at, out[i], by)) return false;
			if (by == nullptr && clean) NoteCleanValue(at, 4, &out[i]);
			else if (by != nullptr && by != this) chain_reads.push_back({at, out[i]});
			// (modo4-verifica, 12-14) Its own pending write of an EARLIER segment (a label): made in memory by that segment's
			// commit (After), and anything may write there between that commit and this segment's (the game's CPU resetting
			// it, another queue). Checked as a chain read: memory must still hold it (tests/Modo4SpecSim.cpp). One of the
			// open segment: the in-order translation writes and reads it at the same point, nothing between.
			else if (by == this && !open_journal_set.Intersects(at, 4)) chain_reads.push_back({at, out[i]});
		}
		return true;
	}

	// One word (ReadJournaled): `by` the speculation whose pending write gave it (null: memory).
	[[nodiscard]] bool ReadWord(uint64_t at, uint32_t& value, const State*& by) {
		if (journal_set.Intersects(at, 4)) return Resolve(*this, at, value, by);
		if (written_set.Intersects(at, 4)) return false;
		if (chain_journal.Intersects(at, 4))
			for (const State* state = previous.load(); state != nullptr; state = state->previous.load()) {
				if (state->journal_set.Intersects(at, 4)) return Resolve(*state, at, value, by);
				if (state->written_set.Intersects(at, 4)) return false;
			}
		// (A previous speculation's work's; a write of one finished since is in memory, or will be: a clean read.)
		if (chain_written.Intersects(at, 4)) return false;
		std::memcpy(&value, reinterpret_cast<const void*>(at), 4);
		return true;
	}
	// The word `state`'s latest pending write over it gives (a copy: its source's, with no write of that speculation
	// or an earlier one pending over the source).
	[[nodiscard]] bool Resolve(const State& state, uint64_t at, uint32_t& value, const State*& by) {
		const auto latest = std::find_if(state.writes.rbegin(), state.writes.rend(), [&](const MemoryWrite& write) {
			return write.address <= at && at + 4 <= write.address + write.size;
		});
		if (latest == state.writes.rend()) return false;
		by = &state;
		if (!latest->copy) {
			value = static_cast<uint32_t>(latest->value);
			return true;
		}
		const auto source = latest->value + (at - latest->address);
		if (state.JournalIntersects(source, 4) || state.WrittenIntersects(source, 4)) return false;
		std::memcpy(&value, reinterpret_cast<const void*>(source), 4);
		if (&state == this) NoteCleanValue(source, 4, &value);
		return true;
	}

	void Mark(uint64_t work) noexcept {
		checkpoint         = Sizes();
		checkpoint_bda_all = bda_all;
		checkpoint_work    = work;
		checkpoint_meta    = meta_facts.size();
	}
	// (The cumulative sets keep what the packet noted: they only make later decisions more careful.)
	void Rollback() {
		current.resize(std::min(current.size(), checkpoint.current));
		written.resize(std::min(written.size(), checkpoint.written));
		bda.resize(std::min(bda.size(), checkpoint.bda));
		invalidated.resize(std::min(invalidated.size(), checkpoint.invalidated));
		writes.resize(std::min(writes.size(), checkpoint.writes));
		touched_images.resize(std::min(touched_images.size(), checkpoint.touched_images));
		touched_dirty.resize(touched_images.size());
		touched_buffers.resize(std::min(touched_buffers.size(), checkpoint.touched_buffers));
		clean_reads.resize(std::min(clean_reads.size(), checkpoint.clean_reads));
		feedbacks.resize(std::min(feedbacks.size(), checkpoint.feedbacks));
		buffer_ranges.resize(std::min(buffer_ranges.size(), checkpoint.buffer_ranges));
		sets.resize(std::min(sets.size(), checkpoint.sets));
		chain_reads.resize(std::min(chain_reads.size(), checkpoint.chain_reads));
		waits.resize(std::min(waits.size(), checkpoint.waits));
		cpu_copies.resize(std::min(cpu_copies.size(), checkpoint.cpu_copies));
		ring_copies.resize(std::min(ring_copies.size(), checkpoint.ring_copies));
		clean_vals.resize(std::min(clean_vals.size(), checkpoint.clean_vals));
		// (huecos CLEAR) A refused packet's draw is a hole: the normal path clears, the segment after it relies on that.
		if (pre_clears.size() > checkpoint.pre_clears) {
			pre_clears.resize(checkpoint.pre_clears);
			for (size_t i = checkpoint_meta; i < meta_facts.size(); ++i)
				if (meta_facts[i].pre) meta_facts[i].pre = false, meta_facts[i].first = meta_facts[i].last = closed.size() + 1;
		}
		bda_all = checkpoint_bda_all;
	}

	void Clear() {
		current.clear();
		written.clear();
		invalidated.clear();
		clean_reads.clear();
		feedbacks.clear();
		buffer_ranges.clear();
		sets.clear();
		chain_reads.clear();
		waits.clear();
		cpu_copies.clear();
		ring_copies.clear();
		clean_vals.clear();
		unhashed_from = SIZE_MAX;
		pre_clears.clear();
		bda.clear();
		bda_all = false;
		writes.clear();
		touched_images.clear();
		touched_dirty.clear();
		touched_buffers.clear();
		current_set.Clear();
		written_set.Clear();
		journal_set.Clear();
		open_journal_set.Clear();
		open_copy_sources.Clear();
		closed.clear();
		meta_facts.clear();
		overlay.clear();
		overlay_index.clear();
		used.clear();
		refused  = nullptr;
		stop     = false;
		previous = nullptr;
		chain_journal.Clear();
		chain_written.Clear();
		pending.Clear();
	}
	// The open segment ends (its command buffers: the recorder's first `recorded_count`): its image uses taken from
	// the overlay.
	// (modo4-verifica 2, coste) The open segment's kept clean reads (worker thread, at its close): sorted and merged into
	// runs of at most MaxCleanVal bytes (gaps up to RunGap), each run read ONCE from the backing; every read is checked
	// against the run's bytes (the bytes the translation used: a write between the read and now marks the segment
	// unhashed: redone in order) and the run's hash replaces them. The commit then reads each run once (one backing
	// transaction per run instead of per read: ~130K reads a frame, mostly repeated descriptors/tables). A write to a
	// gap byte after the close stops the commit (safe: redone in order). Proven in tests/Modo4SpecSim.cpp.
	static constexpr uint64_t RunGap = 256;
	void CompactCleanVals() {
		const size_t from = Sealed().clean_vals;
		if (clean_vals.size() <= from + 1) return;
		std::sort(clean_vals.begin() + static_cast<ptrdiff_t>(from), clean_vals.end(), [](const CleanVal& a, const CleanVal& b) {
			return a.address != b.address ? a.address < b.address : a.bytes < b.bytes;
		});
		static thread_local std::vector<CleanVal> runs;
		static thread_local uint8_t               buf[MaxCleanVal];
		runs.clear();
		size_t i = from;
		while (i < clean_vals.size()) {
			const uint64_t begin = clean_vals[i].address;
			uint64_t       end   = begin + clean_vals[i].bytes;
			size_t         j     = i + 1;
			for (; j < clean_vals.size(); ++j) {
				const auto& v = clean_vals[j];
				const uint64_t e = std::max(end, v.address + v.bytes);
				if (v.address > end + RunGap || e - begin > MaxCleanVal) break;
				end = e;
			}
			if (!ReadForCheck(begin, buf, end - begin)) {
				NoteUnhashed();
				return;
			}
			for (size_t k = i; k < j; ++k)
				if (RingHash(buf + (clean_vals[k].address - begin), clean_vals[k].bytes) != clean_vals[k].hash) {
					NoteUnhashed();
					return;
				}
			runs.push_back({begin, RingHash(buf, end - begin), static_cast<uint32_t>(end - begin)});
			i = j;
		}
		clean_vals.resize(from);
		clean_vals.insert(clean_vals.end(), runs.begin(), runs.end());
	}
	void CloseSegment(size_t recorded_count) {
		if (t_track_values) CompactCleanVals();
		auto& segment    = closed.emplace_back();
		segment.end      = Sizes();
		segment.bda_all  = bda_all;
		segment.recorded = recorded_count;
		for (const auto index: used) {
			auto& entry = overlay[index];
			segment.images.push_back({entry.image, entry.serial, entry.found, entry.state,
			                          std::move(entry.found_subresources), entry.subresources, entry.found_group,
			                          entry.group});
			entry.used = false;
		}
		used.clear();
		bda_all = false;
		open_journal_set.Clear();
		open_copy_sources.Clear();
	}

private:
	// A range noted, merged into the open segment's last one when it extends it (draws mostly read consecutive
	// ranges); false when one of the open segment's last few covers it (a repeat only costs the commit a lookup).
	static bool Note(std::vector<Range>& ranges, size_t sealed, uint64_t address, uint64_t size) {
		if (size == 0) return false;
		if (ranges.size() > sealed && ranges.back().begin <= address && address <= ranges.back().end) {
			ranges.back().end = std::max(ranges.back().end, address + size);
			return true;
		}
		const auto first = std::max(sealed, ranges.size() - std::min<size_t>(ranges.size(), 8));
		if (std::any_of(ranges.begin() + static_cast<ptrdiff_t>(first), ranges.end(),
		                [&](const Range& r) { return r.begin <= address && address + size <= r.end; }))
			return false;
		ranges.push_back({address, address + size});
		return true;
	}
};

inline thread_local State* t_state = nullptr;
// The state pass's record of the command buffer it passes (KYTY_SPECULATE=4, CommandProcessor::SetStateOnly): the guest
// memory writes of its processor (journaled, not made; one it cannot tell: written) and the surfaces its compute clears
// clear (predicted). A speculation of a command buffer after it reads through it while it is not done.
inline thread_local State* t_record = nullptr;
// (spec5) Who clears surface metadata (TextureCache::ClearMeta notes it with the surface): 1 a compute meta clear, 2 a
// draw's depth clear, 3 a CP fill; 0 other. The commit's "a surface cleared" stop names it.
inline thread_local uint8_t t_clear_origin = 0;
// (spec6) The origin noted with the surface: bits 0-2 who (1 compute meta clear, 2 depth clear draw, 3 CP fill, 4 DCC
// fill of a compute image clear, 5 a depth bind's first metadata record or retype; 0 other), bit 3 in a speculation's hole.
// (spec6, KYTY_SPECULATE_DCC_PREDICT=1, off by default) A DCC fill of a compute image clear (the AGC toolkit's metadata
// fill) is learned like a compute meta clear: its dispatch hole predicts its surface cleared (the draws over it are holes).
[[nodiscard]] inline bool DccPredict() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_SPECULATE_DCC_PREDICT");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
struct ClearOriginScope {
	uint8_t saved;
	explicit ClearOriginScope(uint8_t origin) noexcept: saved(t_clear_origin) { t_clear_origin = origin; }
	~ClearOriginScope() { t_clear_origin = saved; }
};
// (spec5, KYTY_SPECULATE_CLEAR_GUESS=1, off by default) A dispatch hole of a shader that has cleared metadata before
// with other user data (no entry of its key): every surface is taken as cleared from the next segment on (the draws
// over metadata are holes that the normal path translates as it finds them), instead of the commit stopping.
[[nodiscard]] inline bool ClearGuess() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_SPECULATE_CLEAR_GUESS");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

// (corte-limpias / modo4-verifica) The commit's check of a segment's clean reads: each kept piece hashed again from the
// backing now; a difference, a piece it cannot read again or a read the worker could not keep -> why (the segment and
// the rest are translated in order), else null.
[[nodiscard]] inline const char* CleanValsChanged(const State& state, size_t index) {
	if (index >= state.unhashed_from) return "commit: a clean read the worker could not keep (modo4-verifica)";
	const size_t from = index == 0 ? 0 : state.closed[index - 1].end.clean_vals;
	const size_t to   = std::min(state.closed[index].end.clean_vals, state.clean_vals.size());
	uint8_t      tmp[State::MaxCleanVal];
	for (size_t i = from; i < to; ++i) {
		const auto& v = state.clean_vals[i];
		if (v.bytes > State::MaxCleanVal || !ReadForCheck(v.address, tmp, v.bytes))
			return "commit: a clean read the worker could not keep (modo4-verifica)";
		if (RingHash(tmp, v.bytes) != v.hash) return "commit: the CPU rewrote what the worker read (corte-limpias)";
	}
	return nullptr;
}

// The commit's check of a segment's chain reads (words read from pending writes of a speculation before it, or of its
// own earlier segments): memory must hold them now.
[[nodiscard]] inline const char* ChainReadsChanged(const State& state, size_t index) {
	const size_t from = index == 0 ? 0 : state.closed[index - 1].end.chain_reads;
	for (size_t i = from; i < state.closed[index].end.chain_reads; ++i) {
		const auto& read = state.chain_reads[i];
		if (*reinterpret_cast<const uint32_t*>(read.address) != read.value)
			return "commit: a command buffer before wrote otherwise";
	}
	return nullptr;
}

[[nodiscard]] inline State* Current() noexcept {
	return t_state;
}

// (decal-tabla 2) The last refusal's reason on this thread, speculating or not (the [decal-tabla] line's breakdown).
inline thread_local const char* t_ultimo = nullptr;
inline void Refuse(const char* why) noexcept {
	t_ultimo = why;
	if (t_state != nullptr && t_state->refused == nullptr) t_state->refused = why;
}
// The speculation stops at the packet (not a hole).
inline void Stop(const char* why) noexcept {
	Refuse(why);
	if (t_state != nullptr) t_state->stop = true;
}

// The guest memory the command processor writes (labels): a wait on one is satisfied by work of the GPU queues, which
// the commit checks a speculation against (EffectsLog); one on memory only the CPU writes orders CPU writes the
// speculation cannot see (it stops there). The words by guest page (LabelPages::Set: a bit a word, nothing rehashed
// as it grows; a std::unordered_set rehashed every word under the mutex at each doubling, tens of ms past a million).
struct Labels {
	std::mutex      mutex;
	LabelPages::Set addresses;
};
inline Labels g_labels;
inline void   NoteLabel(uint64_t address) {
	  const TejLag::Guard lock(g_labels.mutex, TejLag::Labels); // (tej-lag)
	  g_labels.addresses.Insert(address & ~uint64_t {3});
}
[[nodiscard]] inline bool IsLabel(uint64_t address) {
	const TejLag::Guard lock(g_labels.mutex, TejLag::Labels); // (tej-lag)
	return g_labels.addresses.Contains(address & ~uint64_t {3});
}

// What the thread that commits is doing (its effects' source, for the commits' stop reasons): translating the normal
// way, running a hole, committing a speculation's segments.
enum class EffectSource : uint8_t { Normal, Hole, Commit };
inline thread_local EffectSource t_effect_source = EffectSource::Normal;
struct EffectSourceScope {
	explicit EffectSourceScope(EffectSource source) noexcept: saved(std::exchange(t_effect_source, source)) {}
	~EffectSourceScope() { t_effect_source = saved; }
	EffectSourceScope(const EffectSourceScope&)            = delete;
	EffectSourceScope& operator=(const EffectSourceScope&) = delete;
	EffectSource       saved;
};
[[nodiscard]] inline uint8_t ClearOriginNow(uint8_t origin) noexcept {
	return static_cast<uint8_t>((origin & 7u) | (t_effect_source == EffectSource::Hole ? 8u : 0u));
}

// (tej-lag) Cola circular de las entradas del registro: potencia de dos que solo crece (doblando) y nunca devuelve la
// memoria; sin una asignacion por entrada (std::deque de MSVC guarda 16 bytes por bloque: un malloc/free por entrada de
// 24 bytes). Mismas operaciones que usaba el registro: push_back, pop_front, front, empty, size, [].
template <class T>
class EffRing {
public:
	[[nodiscard]] size_t   size() const noexcept { return static_cast<size_t>(m_tail - m_head); }
	[[nodiscard]] bool     empty() const noexcept { return m_tail == m_head; }
	[[nodiscard]] const T& operator[](size_t i) const noexcept { return m_v[(m_head + i) & m_mask]; }
	[[nodiscard]] const T& front() const noexcept { return m_v[m_head & m_mask]; }
	void                   pop_front() noexcept { ++m_head; }
	void                   push_back(const T& x) {
		                  if (size() == m_v.size()) Grow();
		                  m_v[m_tail++ & m_mask] = x;
	}

private:
	void Grow() {
		const size_t   n = m_v.empty() ? 8192 : m_v.size() * 2;
		std::vector<T> v(n);
		for (size_t i = 0; i < size(); ++i) v[i] = (*this)[i];
		m_tail -= m_head;
		m_head = 0;
		m_v.swap(v);
		m_mask = n - 1;
	}
	std::vector<T> m_v;
	uint64_t       m_head = 0, m_tail = 0;
	size_t         m_mask = 0;
};

// What the translation of the thread that commits does (the normal translation, holes) that a speculation translated
// before it must see, in order (each speculation is checked against what was logged since it began): the ranges its
// GPU work writes, the guest memory it writes on the CPU (the processor's writes, copies, fills), the descriptor sets
// it retires.
struct EffectsLog {
	enum class Kind : uint8_t { GpuWrite, HostWrite, RetiredSet };
	struct Entry {
		Kind         kind   = Kind::GpuWrite;
		EffectSource source = EffectSource::Normal;
		uint64_t     address = 0, size = 0; // a set: its handle
	};
	EffRing<Entry>        entries; // (tej-lag: anillo, sin asignacion por entrada)
	uint64_t              base = 0;  // the index of entries.front() since the log began
	std::atomic<uint64_t> end {0};   // entries since the log began (read where a speculation begins)
	uint64_t*             cost_ticks = nullptr; // (tej-lag: si no es nulo, TSC gastado en Add; solo el registro de tej)
	uint32_t              cost_k     = 0;
	[[nodiscard]] uint64_t End() const noexcept { return end.load(std::memory_order_acquire); }
	void                   Add(Kind kind, uint64_t address, uint64_t size) {
		                  // (tej-lag3) MEDIDA muestreada: el TSC solo en 1 de cada 16 entradas (x16); antes 2 rdtsc por entrada
		                  // (3193/fot) eran casi todo el coste medido.
		                  const bool     timed = cost_ticks != nullptr && (++cost_k & 15u) == 0;
		                  const uint64_t t0    = timed ? __rdtsc() : 0;
		                  entries.push_back({kind, t_effect_source, address, size});
		                  end.store(base + entries.size(), std::memory_order_release);
		                  if (timed) *cost_ticks += (__rdtsc() - t0) * 16u;
	}
	// The first write logged from `from` on over the range (null: none).
	[[nodiscard]] const Entry* FirstWriteOver(uint64_t from, uint64_t address, uint64_t size) const {
		for (auto i = std::max(from, base); i < base + entries.size(); ++i) {
			const auto& entry = entries[i - base];
			if (entry.kind != Kind::RetiredSet && entry.address < address + size && address < entry.address + entry.size)
				return &entry;
		}
		return nullptr;
	}
	// What no speculation began before.
	void DropBefore(uint64_t index) {
		while (base < index && !entries.empty()) {
			entries.pop_front();
			++base;
		}
	}
};
// The log's entries since a speculation began, as its commit checks them.
struct Effects {
	RangeSet              gpu_writes, host_writes;
	std::vector<uint64_t> retired_sets;
	uint64_t              next = 0; // the log's next entry to take
	// (commit-barato, 12-14) Filtro EXACTO por exceso de lo escrito (GPU + CPU) desde que empezo la especulacion: caja
	// [lo, hi) y un bit por granulo de 64 KiB (hash: granulo & mascara). Un rango cuyos granulos no tienen bit no corta
	// ningun rango escrito -> Intersects daria false sin mirar los dos conjuntos (CommitSegments: ~70 lecturas limpias
	// por segmento x 2 busquedas binarias = RangeSet::Intersects 5.9 % del hilo de render, perfil 20261214-055251-490).
	// Con bit (o rango grande) se mira el conjunto como siempre: misma decision.
	static constexpr unsigned kGranShift = 16, kBits = 1u << 15;
	static constexpr uint64_t kMaxSpan   = 64; // granulos que se miran por consulta (mas: busqueda exacta)
	struct Filter {
		std::array<uint64_t, kBits / 64> bits {};
		uint64_t lo = UINT64_MAX, hi = 0;
		bool     any = false, full = false;
		void Clear() {
			if (any) bits.fill(0);
			lo = UINT64_MAX, hi = 0, any = false, full = false;
		}
		void Add(uint64_t address, uint64_t size) {
			if (size == 0) return;
			const uint64_t end = address + size;
			lo = std::min(lo, address), hi = std::max(hi, end), any = true;
			if (full) return;
			const uint64_t g0 = address >> kGranShift, g1 = (end - 1) >> kGranShift;
			if (g1 - g0 >= kBits) {
				bits.fill(~uint64_t {0});
				full = true;
				return;
			}
			for (uint64_t g = g0; g <= g1; ++g) bits[(g & (kBits - 1)) >> 6] |= uint64_t {1} << (g & 63);
		}
		// false: seguro que [address, address + size) no corta nada de lo anadido.
		[[nodiscard]] bool May(uint64_t address, uint64_t size) const {
			if (!any || size == 0) return false;
			const uint64_t end = address + size;
			if (end <= lo || address >= hi) return false;
			if (full) return true;
			const uint64_t g0 = address >> kGranShift, g1 = (end - 1) >> kGranShift;
			if (g1 - g0 >= kMaxSpan) return true;
			for (uint64_t g = g0; g <= g1; ++g)
				if ((bits[(g & (kBits - 1)) >> 6] >> (g & 63)) & 1u) return true;
			return false;
		}
	};
	Filter any_write, host_write; // (gpu | host) y solo host
	void                  Clear(uint64_t from) {
		gpu_writes.Clear();
		host_writes.Clear();
		retired_sets.clear();
		any_write.Clear();
		host_write.Clear();
		next = from;
	}
	// Exacto: lo mismo que gpu_writes.Intersects || host_writes.Intersects.
	[[nodiscard]] bool AnyWriteOver(uint64_t address, uint64_t size) const {
		return any_write.May(address, size) && (gpu_writes.Intersects(address, size) || host_writes.Intersects(address, size));
	}
	[[nodiscard]] bool HostWriteOver(uint64_t address, uint64_t size) const {
		return host_write.May(address, size) && host_writes.Intersects(address, size);
	}
	[[nodiscard]] bool GpuWriteOver(uint64_t address, uint64_t size) const {
		return any_write.May(address, size) && gpu_writes.Intersects(address, size);
	}
	void Take(const EffectsLog& log) {
		for (next = std::max(next, log.base); next < log.base + log.entries.size(); ++next) {
			const auto& entry = log.entries[next - log.base];
			switch (entry.kind) {
				case EffectsLog::Kind::GpuWrite:
					gpu_writes.Add(entry.address, entry.size);
					any_write.Add(entry.address, entry.size);
					break;
				case EffectsLog::Kind::HostWrite:
					host_writes.Add(entry.address, entry.size);
					any_write.Add(entry.address, entry.size);
					host_write.Add(entry.address, entry.size);
					break;
				case EffectsLog::Kind::RetiredSet: retired_sets.push_back(entry.address); break;
			}
		}
	}
};
inline thread_local EffectsLog* t_effects = nullptr;
// (corte-acb, KYTY_CORTE_ACB) Un segundo registro que recibe las mismas entradas: con el modo 4 y las ACB de Kyty.Acb2 a la
// vez, lo que el render escribe debe llegar a las dos especulaciones en vuelo. Nulo (siempre sin KYTY_CORTE_ACB): nada.
inline thread_local EffectsLog* t_effects2 = nullptr;
// (corte-acb3) Los registros de las especulaciones del modo 4 de las colas de computo (una por cola, KYTY_CORTE_ACB): lo que
// el render escribe llega tambien a ellas mientras tienen trabajo en vuelo. Nulos: nada.
inline constexpr size_t                                MaxComputeLogs = 4;
inline thread_local std::array<EffectsLog*, MaxComputeLogs> t_effects_c {};
// (tej, KYTY_TEJ F1) A packet a translation made a hole of, and why (Speculation::Translate): the shadow thread's count.
inline thread_local void (*t_hole_hook)(const uint32_t* packet, const char* reason) = nullptr;
// (tej F1d) Speculation::Shadow, antes de Finish, con el estado de la traduccion aun vivo: cierra el ultimo paquete.
inline thread_local void (*t_shadow_end_hook)(const State* state) = nullptr;
// (tej-cose, KYTY_TEJ=4) Finish de una traduccion de la sombra: true = el hook se queda (pending) y lo devuelve cuando el
// render publique el tick del command buffer donde coso sus paquetes (Speculation::ShadowRelease); false = como siempre.
inline thread_local bool (*t_hold_hook)(uint64_t pending) = nullptr;

// The speculation threads' packets (KYTY_SPECULATE=4): each thread's number while it translates one (its slot:
// t_packet_slot), 0 between translations. A buffer or image the thread that commits releases (unregistered: no later
// lookup finds it) is destroyed after the packets it may have been looked up in: PacketNow when it is released,
// WaitPacketPassed before it is destroyed.
inline constexpr size_t                                MaxPacketSlots = 8;
inline std::array<std::atomic<uint64_t>, MaxPacketSlots> g_packet {};
inline thread_local size_t                             t_packet_slot = 0;
inline thread_local uint64_t                           t_packets     = 0;
inline void EnterPacket() noexcept { g_packet[t_packet_slot].store(++t_packets, std::memory_order_seq_cst); }
inline void LeavePackets() noexcept { g_packet[t_packet_slot].store(0, std::memory_order_seq_cst); }
using PacketMarks = std::array<uint64_t, MaxPacketSlots>;
[[nodiscard]] inline PacketMarks PacketNow() noexcept {
	std::atomic_thread_fence(std::memory_order_seq_cst); // (after the release: a later packet does not find it)
	PacketMarks marks {};
	for (size_t i = 0; i < MaxPacketSlots; ++i) marks[i] = g_packet[i].load(std::memory_order_seq_cst);
	return marks;
}
// (Not waited for: the thread that releases may hold what a packet waits for. What a packet may still read waits in
// a list of the cache's, destroyed once the packets passed: BufferCache::EraseRetired, TextureCache::EraseRetired.)
[[nodiscard]] inline bool PacketsPassed(const PacketMarks& marks) noexcept {
	for (size_t i = 0; i < MaxPacketSlots; ++i)
		if (marks[i] != 0 && g_packet[i].load(std::memory_order_acquire) == marks[i]) return false;
	return true;
}

inline void NoteGpuWrite(uint64_t address, uint64_t size) {
	PrepMtNotas::NoteWrite(address, size); // (prep-mt; apagado: una carga)
	if (t_effects != nullptr && size != 0) t_effects->Add(EffectsLog::Kind::GpuWrite, address, size);
	if (t_effects2 != nullptr && t_effects2 != t_effects && size != 0) t_effects2->Add(EffectsLog::Kind::GpuWrite, address, size);
	if (size != 0)
		for (auto* log: t_effects_c)
			if (log != nullptr) log->Add(EffectsLog::Kind::GpuWrite, address, size);
}
inline void NoteHostWrite(uint64_t address, uint64_t size) {
	PrepMtNotas::NoteWrite(address, size); // (prep-mt; apagado: una carga)
	if (t_effects != nullptr && size != 0) t_effects->Add(EffectsLog::Kind::HostWrite, address, size);
	if (t_effects2 != nullptr && t_effects2 != t_effects && size != 0) t_effects2->Add(EffectsLog::Kind::HostWrite, address, size);
	if (size != 0)
		for (auto* log: t_effects_c)
			if (log != nullptr) log->Add(EffectsLog::Kind::HostWrite, address, size);
}
inline void NoteRetiredSet(uint64_t set) {
	if (t_effects != nullptr) t_effects->Add(EffectsLog::Kind::RetiredSet, set, 0);
	if (t_effects2 != nullptr && t_effects2 != t_effects) t_effects2->Add(EffectsLog::Kind::RetiredSet, set, 0);
	for (auto* log: t_effects_c)
		if (log != nullptr) log->Add(EffectsLog::Kind::RetiredSet, set, 0);
}

} // namespace Libs::Graphics::Spec
