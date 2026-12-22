#ifndef EMULATOR_SRC_LOCAL_RESULT_SNAPSHOTS_H_
#define EMULATOR_SRC_LOCAL_RESULT_SNAPSHOTS_H_
// KYTY_RESULT_SNAPSHOTS (live result_snapshots, 2 with the weave, LiveSwitch::BaseValues): small GPU results the game reads back, copied into a
// host-visible ring right behind the game's own barriers, and handed over at the game's read fault. The tables are here;
// BufferCache drives them (NoteResultWrite, FlushResultSnapshotsNow, CloseResultSnapshots, TryServeResultSnapshot).
//   Mark:  a guest read fault marks its 64 KiB block with the frame.
//   Note:  a GPU buffer write of 64 KiB or less into a block marked in the last 8 frames notes its 4 KiB pages (the
//          written buffer's whole pages) for the open command buffer.
//   Copy:  after the next global barrier of the game's stream, the noted pages are copied into page slots of the ring,
//          one copy call per source buffer; one transfer-to-host barrier as the buffer closes.
//   Serve: a fault whose pages' GPU-written bytes the ring holds (each page copied after its last GPU write, the copy's
//          slot still indexed) is answered from the ring: at once when the copy's tick is complete, else as a readback
//          request that waits for that tick.
// Nothing is written into guest memory before the game's fault asks. Values: 0 off (nothing marked or noted), 1 on,
// 2 on with the pages still pending as a buffer closes copied there behind a drain. The GPU thread's alone, read at each
// flip (BufferCache::SnapshotFrame).
#include "graphics/host_gpu/vulkanCommon.h"
#include "live-counters.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

struct ResultSnapshots {
	static constexpr uint64_t PageBits  = 12;
	static constexpr uint64_t PageSize  = uint64_t {1} << PageBits;
	static constexpr uint64_t PageMask  = PageSize - 1;
	static constexpr uint64_t BlockBits = 16;        // a mark's block, 64 KiB
	static constexpr uint64_t MaxWrite  = 64 * 1024; // the largest write noted
	static constexpr uint64_t Recent    = 8;         // frames before the current one a mark counts
	static constexpr uint32_t SlotCount = 2048;      // page slots: 8 MiB (KYTY_SNAP_GRANDES: SlotMax, 16 MiB)
	static constexpr uint32_t SlotMax   = 4096;      // (the arrays' size; slot_count says how many are used)
	static constexpr uint32_t MaxRun    = 64;        // pages one copy region takes at most
	static constexpr uint32_t MaxPending = 1024;     // pages noted for one buffer at most (more are not noted)
	static constexpr uint32_t None      = UINT32_MAX;

	// The counts, as live counters (LiveCounters::SnapMarks on, in this order).
	enum Stat : uint32_t {
		Marks,       // read faults marked
		Notes,       // pages noted
		Copies,      // copy regions recorded (runs of pages)
		Pages,       // pages copied
		Flushes,     // flushes that copied (behind a barrier or at a close)
		CloseCopied, // value 2: pages copied at a buffer's close
		CloseDropped, // value 1: pages still pending at a buffer's close, dropped
		NoSlot,      // pages dropped: no free slot (in flight or pinned)
		ServedNow,   // faults served at once (the copy's tick complete)
		ServedWait,  // faults served by a request waiting for the copy's tick
		ServedFlush, // ... of them, the copy's buffer still open: submitted first
		Declined,    // faults with a snapshot of one of their pages, not served (today's path ran)
		WindowPages, // pages served beside a fault's own (its 512 KiB window, the same buffer)
		Verified,    // live result_snapshots_verify N: serves checked against a synchronous readback
		Mismatch,    // ... whose bytes differed (zero is the bar)
		StatCount
	};
	static_assert(uint32_t {LiveCounters::SnapMismatch} - uint32_t {LiveCounters::SnapMarks} + 1 == uint32_t {StatCount});
	static void Count(Stat stat, uint64_t n = 1) {
		LiveCounters::Add(static_cast<LiveCounters::Id>(uint32_t {LiveCounters::SnapMarks} + uint32_t {stat}), n);
	}

	struct Slot {
		uint64_t   page          = 0; // the guest page it holds while indexed (0: none)
		uint64_t   tick          = 0; // its copy's
		uint64_t   mapping_epoch = 0; // GpuResourceManager::MappingEpoch at its copy
		vk::Buffer owner         = nullptr;
		uint32_t   pins          = 0; // waited serves reading it (unpinned by BufferCache::FinishGuestReadback)
	};
	struct Pending {
		uint64_t   page; // 0: dropped (an invalidation met it)
		vk::Buffer owner;
		uint64_t   offset; // the page's in owner
	};
	struct Run {
		vk::Buffer owner;
		uint64_t   offset, page;
		uint32_t   pages;
	};

	// Page address (non-zero) to a value, open addressing with linear probing, deletion by backward shift. At most half
	// full (the callers' limits).
	template <uint32_t N>
	struct PageMap {
		static_assert(std::has_single_bit(N));
		struct Entry {
			uint64_t page  = 0;
			uint32_t value = 0;
		};
		std::array<Entry, N> entries {};
		uint32_t             count = 0;
		[[nodiscard]] static uint32_t Home(uint64_t page) {
			return static_cast<uint32_t>((page >> PageBits) * 0x9e3779b97f4a7c15ull >> (64u - std::countr_zero(N)));
		}
		[[nodiscard]] uint32_t Find(uint64_t page) const {
			for (uint32_t i = Home(page);; i = (i + 1) & (N - 1)) {
				if (entries[i].page == page) return entries[i].value;
				if (entries[i].page == 0) return None;
			}
		}
		// The value replaced (None: a new entry).
		uint32_t Put(uint64_t page, uint32_t value) {
			for (uint32_t i = Home(page);; i = (i + 1) & (N - 1)) {
				if (entries[i].page == page) return std::exchange(entries[i].value, value);
				if (entries[i].page == 0) {
					entries[i] = {page, value};
					++count;
					return None;
				}
			}
		}
		bool Erase(uint64_t page) {
			uint32_t hole = Home(page);
			for (;; hole = (hole + 1) & (N - 1)) {
				if (entries[hole].page == page) break;
				if (entries[hole].page == 0) return false;
			}
			for (uint32_t j = (hole + 1) & (N - 1); entries[j].page != 0; j = (j + 1) & (N - 1)) {
				// (An entry moves back into the hole when the hole lies between its home and it.)
				if (((j - Home(entries[j].page)) & (N - 1)) >= ((j - hole) & (N - 1))) {
					entries[hole] = entries[j];
					hole          = j;
				}
			}
			entries[hole] = {};
			--count;
			return true;
		}
		void Clear() {
			entries.fill({});
			count = 0;
		}
	};

	struct Mark {
		uint64_t block = 0, frame = 0;
	};

	uint64_t                    frame = 1000; // (an empty mark's frame 0 is never recent)
	std::array<Mark, 4096>      marks {};
	std::array<Slot, SlotMax>   slots {};
	uint32_t                    slot_count = SlotCount; // slots in use (the ring's pages): SlotMax with KYTY_SNAP_GRANDES
	uint32_t                    head = 0;     // the next slot taken
	PageMap<2 * SlotMax>        index;        // page -> slot (at most half full)
	// KYTY_SNAP_GRANDES (local/lecturas-gpu.h, log 20261221-004450-059): the pages (not 64 KiB blocks) the game's read
	// faults met lately, hashed; a GPU write over 64 KiB notes those of its pages alone (NoteResultWrite).
	bool                        grandes = false;
	std::array<Mark, 16384>     page_marks {};
	std::vector<Pending>        pending;      // the open buffer's noted pages, in note order
	PageMap<2048>               pending_index; // page -> its entry in pending
	uint32_t                    pending_live = 0;
	// Pages indexed or pending in each 64 KiB block (hashed; a block sharing another's counter only costs lookups): the
	// invalidation test of the writes that meet none.
	std::array<uint16_t, 8192> blocks {};
	uint32_t                   counted = 0;
	// The same by 4 MiB superblock: an invalidation passes a superblock counted 0 whole.
	static constexpr uint64_t  SuperBits = 22;
	std::array<uint16_t, 2048> supers {};

	[[nodiscard]] static uint32_t MarkHome(uint64_t block) {
		return static_cast<uint32_t>(block * 0x9e3779b97f4a7c15ull >> 52u);
	}
	[[nodiscard]] static uint32_t BlockHome(uint64_t block) {
		return static_cast<uint32_t>(block * 0xc2b2ae3d27d4eb4full >> 51u);
	}
	[[nodiscard]] static uint32_t SuperHome(uint64_t super) {
		return static_cast<uint32_t>(super * 0xc2b2ae3d27d4eb4full >> 53u);
	}
	[[nodiscard]] static uint64_t Key(vk::Buffer buffer) {
		const auto handle = static_cast<VkBuffer>(buffer);
		uint64_t       key    = 0;
		std::memcpy(&key, &handle, sizeof(handle));
		return key;
	}

	// KYTY_NOTAS_SUPER (render-22): the frame of the last mark in each 4 MiB superblock (hashed; one sharing another's entry
	// only costs lookups: the frame never goes back, so the entry holds the latest of both). A write over many blocks
	// passes a superblock with no mark in the last frames whole (EachMarkedPage), where it asked each of its 64 blocks:
	// that loop was ~0.08 ms a frame of the render thread (profile 20261222-001148-755, NoteResultWrite).
	std::array<uint64_t, 2048> super_marks {};

	void NewFrame() { ++frame; }
	void MarkRead(uint64_t address) {
		const auto block       = address >> BlockBits;
		marks[MarkHome(block)] = {block, frame};
		super_marks[SuperHome(address >> SuperBits)] = frame;
	}
	// No block of `address`'s superblock was marked in the last frames (false: one may have been).
	[[nodiscard]] bool SuperUnmarked(uint64_t address) const {
		return frame - super_marks[SuperHome(address >> SuperBits)] > Recent;
	}
	// The pages of [lo, hi) (page aligned) marked lately in a block marked lately, in order, the first `most` of them:
	// `note` called with each. `by_super`: the superblocks with no mark passed whole (the same pages).
	template <typename Note>
	void EachMarkedPage(uint64_t lo, uint64_t hi, uint64_t most, bool by_super, Note&& note) const {
		constexpr uint64_t Block = uint64_t {1} << BlockBits, Super = uint64_t {1} << SuperBits;
		uint64_t           seen  = 0;
		for (uint64_t block = lo & ~(Block - 1); block < hi && seen < most; block += Block) {
			if (by_super && SuperUnmarked(block)) {
				block = (block | (Super - 1)) + 1 - Block; // (its last block: the loop goes on at the next superblock)
				continue;
			}
			if (!Marked(block)) continue;
			for (uint64_t page = std::max(block, lo); page < std::min(block + Block, hi) && seen < most; page += PageSize) {
				if (!PageMarked(page)) continue;
				++seen;
				note(page);
			}
		}
	}
	void MarkReadPage(uint64_t address) {
		const auto page                 = address >> PageBits;
		page_marks[PageHome(page)] = {page, frame};
	}
	[[nodiscard]] bool PageMarked(uint64_t address) const {
		const auto  page = address >> PageBits;
		const auto& mark = page_marks[PageHome(page)];
		return mark.block == page && frame - mark.frame <= Recent;
	}
	[[nodiscard]] static uint32_t PageHome(uint64_t page) {
		return static_cast<uint32_t>(page * 0x9e3779b97f4a7c15ull >> 50u);
	}
	[[nodiscard]] bool Marked(uint64_t address) const {
		const auto  block = address >> BlockBits;
		const auto& mark  = marks[MarkHome(block)];
		return mark.block == block && frame - mark.frame <= Recent;
	}

	void CountPage(uint64_t page, int delta) {
		auto& n = blocks[BlockHome(page >> BlockBits)];
		n       = static_cast<uint16_t>(n + delta);
		auto& s = supers[SuperHome(page >> SuperBits)];
		s       = static_cast<uint16_t>(s + delta);
		counted = static_cast<uint32_t>(static_cast<int64_t>(counted) + delta);
	}
	void Unindex(Slot& slot) {
		if (slot.page == 0) return;
		index.Erase(slot.page);
		CountPage(slot.page, -1);
		slot.page = 0;
	}

	// A page for the open buffer. True: newly noted.
	bool Note(uint64_t page, vk::Buffer owner, uint64_t offset) {
		if (pending.size() >= MaxPending || pending_index.Find(page) != None) return false;
		pending_index.Put(page, static_cast<uint32_t>(pending.size()));
		pending.push_back({page, owner, offset});
		++pending_live;
		CountPage(page, 1);
		return true;
	}
	// The pending pages dropped (a close that doesn't copy them, the switch off): how many.
	uint32_t DropPending() {
		const auto dropped = pending_live;
		for (const auto& entry: pending) {
			if (entry.page == 0) continue;
			pending_index.Erase(entry.page);
			CountPage(entry.page, -1);
		}
		pending.clear();
		pending_live = 0;
		return dropped;
	}
	// The pending pages as runs (one owner, consecutive pages at consecutive offsets), sorted by owner then page; the
	// pending set emptied.
	void TakeRuns(std::vector<Run>& runs) {
		runs.clear();
		if (pending_live == 0) {
			pending.clear();
			return;
		}
		std::erase_if(pending, [](const Pending& entry) { return entry.page == 0; });
		std::sort(pending.begin(), pending.end(), [](const Pending& a, const Pending& b) {
			const auto ka = Key(a.owner), kb = Key(b.owner);
			return ka != kb ? ka < kb : a.page < b.page;
		});
		for (const auto& entry: pending) {
			pending_index.Erase(entry.page);
			CountPage(entry.page, -1);
			if (!runs.empty()) {
				auto& run = runs.back();
				if (run.owner == entry.owner && run.pages < MaxRun && run.page + run.pages * PageSize == entry.page &&
				    run.offset + run.pages * PageSize == entry.offset) {
					++run.pages;
					continue;
				}
			}
			runs.push_back({entry.owner, entry.offset, entry.page, 1});
		}
		pending.clear();
		pending_live = 0;
	}

	// `pages` slots in a row at the head, each copied at or before `completed` and unpinned: the first of them (the head
	// moves past them), or None (nothing moves). Wraps to slot 0 when the tail is too short.
	uint32_t Reserve(uint32_t pages, uint64_t completed) {
		if (pages == 0 || pages > slot_count) return None;
		const uint32_t at = head + pages <= slot_count ? head : 0;
		for (uint32_t i = at; i < at + pages; ++i)
			if (slots[i].tick > completed || slots[i].pins != 0) return None;
		head = (at + pages) % slot_count;
		return at;
	}
	// The run's pages into the slots from `at`: their old pages unindexed, the run's indexed (an older slot of one of its
	// pages unindexed).
	void Place(uint32_t at, const Run& run, uint64_t tick, uint64_t mapping_epoch) {
		for (uint32_t i = 0; i < run.pages; ++i) {
			auto& slot = slots[at + i];
			Unindex(slot);
			const auto page = run.page + i * PageSize;
			if (const auto old = index.Put(page, at + i); old != None)
				slots[old].page = 0; // (the page stays counted once)
			else
				CountPage(page, 1);
			slot = {page, tick, mapping_epoch, run.owner, slot.pins};
		}
	}

	// A range whose bytes change (BufferCache::InvalidateCopyFeedback's callers): the snapshots of its pages unindexed,
	// their pending notes dropped. A smaller range's 4 MiB superblocks with no page counted are passed over whole, and
	// the others' blocks taken one by one, in order (exact: S250's verify found no difference).
	void Invalidate(uint64_t vaddr, uint64_t size) {
		if (size == 0 || counted == 0) return;
		const uint64_t end = vaddr + size, first_block = vaddr >> BlockBits, last_block = (end - 1) >> BlockBits;
		if (last_block - first_block >= blocks.size()) {
			// (A large range, an unregistered buffer's: every slot and note tested.)
			for (auto& slot: slots)
				if (slot.page != 0 && slot.page < end && vaddr < slot.page + PageSize) Unindex(slot);
			for (auto& entry: pending)
				if (entry.page != 0 && entry.page < end && vaddr < entry.page + PageSize) DropNote(entry);
			return;
		}
		const auto block_pages = [&](uint64_t block) {
			if (blocks[BlockHome(block)] == 0) return;
			const uint64_t lo = std::max(vaddr, block << BlockBits) & ~PageMask;
			const uint64_t hi = std::min(end, (block + 1) << BlockBits);
			for (uint64_t page = lo; page < hi; page += PageSize) {
				if (const auto s = index.Find(page); s != None) Unindex(slots[s]);
				if (pending_live != 0)
					if (const auto i = pending_index.Find(page); i != None) DropNote(pending[i]);
			}
		};
		// (A superblock counted 0 holds no page indexed or pending: every page's moves are counted, CountPage.)
		constexpr uint64_t per    = SuperBits - BlockBits;
		uint64_t           passed = 0;
		for (uint64_t super = first_block >> per; super <= last_block >> per; ++super) {
			if (supers[SuperHome(super)] == 0) {
				++passed;
				continue;
			}
			const uint64_t to = std::min(last_block, ((super + 1) << per) - 1);
			for (uint64_t block = std::max(first_block, super << per); block <= to; ++block)
				block_pages(block);
		}
		if (passed != 0) LiveCounters::Add(LiveCounters::SnapCoarsePassed, passed);
	}
	void DropNote(Pending& entry) {
		pending_index.Erase(entry.page);
		CountPage(entry.page, -1);
		entry.page = 0;
		--pending_live;
	}

	// The switch back to 0: nothing indexed, pending or marked (slots keep their ticks and pins).
	void Reset() {
		DropPending();
		for (auto& slot: slots) slot.page = 0;
		index.Clear();
		marks.fill({});
		page_marks.fill({});
		super_marks.fill(0);
		blocks.fill(0);
		supers.fill(0);
		counted = 0;
	}
};

#endif // EMULATOR_SRC_LOCAL_RESULT_SNAPSHOTS_H_
