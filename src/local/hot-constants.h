#ifndef EMULATOR_SRC_LOCAL_HOT_CONSTANTS_H_
#define EMULATOR_SRC_LOCAL_HOT_CONSTANTS_H_
// KYTY_HOT_CONSTANTS (live hot_constants, 1 with the weave, LiveSwitch::BaseValues; read as 0 under KYTY_SPECULATE=4): pages the pointer-read (BDA)
// syncs upload frame after frame, left out of those syncs for a lease while their entries in the BDA page tables are
// holes. The GPU thread's table: every caller runs there (GpuResourceManager::PrepareBdaReadRanges and PrepareBda, the
// buffer collector at each flip, frees and unmaps, the fault buffer's processing).
//
// Why. A range of 16 KiB or less that the guest wrote (CPU-dirty) is copied into the ring when a table draw reads it
// (table-xpr.inc): the cheap way for a frame's constants. Before every draw or dispatch that reads through pointers, the
// BDA syncs upload every CPU-dirty page of the registered buffers within 4 GiB above those pointers (BdaReadPlan.h). A
// page the game rewrites every frame that lies under such a buffer is then uploaded mid-frame behind two full barriers,
// write-protected again and faulted again by the game's next write, every frame, and the table reads find it clean and
// read the buffer instead. After one of Demon's Souls' 120 MiB engine frees its per-frame data lies so for a minute or
// more: +0.8 to +1.35 ms a frame with the weave (v3 S226; the design: S227's B).
//
// The rule:
// - Noted: each 16 KiB page (BufferCache::CACHING_PAGESIZE, the page table's) a BDA sync uploads, once a frame (the
//   buffer collector's tick, once a flip).
// - Streak: an upload within 2 frames of the page's previous one adds one; a longer gap starts again at one. Hot at 3:
//   only data rewritten at least every other frame for several frames, never data written once.
// - Holed (v3 S334's H): a hot page's entry in every BDA page table is written 0 at the next flip (Holes, in one batch
//   with the lifts owed, BufferCache::HotApply), recorded after every draw of the frame. Only then are its tracker pages
//   its region's keep mask: a BDA sync leaves them CPU-dirty and writable (MemoryTracker::ForEachUploadRangeExcept), so
//   the table reads ring-copy them, the weave's workers copy them into their slabs, and any other reader that asks the
//   tracker uploads them as before (ObtainBuffer's syncs, index uploads). A registration over a holed page writes 0
//   there too (MaskHoles, from BufferCache::WriteBdaEntries).
// - So a shader that reads a skipped page through a pointer finds no entry and marks the page in the fault buffer, as
//   for memory no buffer holds (spirvEmitterMemory.cpp's get_bda_pointer). The submission's fault scan
//   passes the page here (NoteFault); at the next preparation or flip it is banned and given back (Faults), its lift
//   written before that preparation's syncs. Counted: hot_hole_faults, and the 30 s report lists the pages.
// - Lease: 128 frames. At its end the page is given back with a streak of 2: the next BDA sync uploads it (in the same
//   frame: not counted), and an upload within 2 frames after that (the game wrote it again) makes it hot again.
// - Given back: its keep bits cleared at once, its hole lifted (the owner's entry written again, or 0 where no buffer
//   holds it) at the next preparation or flip, before any later pointer-reading draw, and its region's CPU epoch moved
//   (MemoryTracker::NoteHostWrite) and the region marked for the BDA syncs (BdaDirtyRegions::Mark), when a sync left
//   pages of the region dirty since it was last given back: a request or sync stamp proven meanwhile proves nothing
//   more, and the next sync uploads what is dirty.
// - Heads: a page within 64 KiB of a BDA range's base (the head EnsureBdaReadable trusts) is banned: never hot, and given
//   back at once if it was, before that preparation's syncs, which then upload it. A ban lasts until the page is forgotten.
//   (A per-preparation exception alone would not hold: a region proven by an earlier preparation isn't visited again.)
// - An unbounded preparation (PrepareBda, no bases) gives back every region with skipped pages and lifts every hole
//   before its syncs, which sync as before; its pages stay hot, holed again at the next flip.
// - Forgotten at a free and an unmap (BufferCache::DropFreedRange, DeleteUnmappedBuffers): given back, then unknown.
// - At 0 every region with skipped pages is given back, every hole lifted at once, and the table emptied.
#include "graphics/host_gpu/regionDefinitions.h"
#include "live-counters.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace Libs::Graphics {

class HotConstants final {
public:
	static constexpr uint64_t PageBits     = 14; // (BufferCache::CACHING_PAGEBITS)
	static constexpr uint64_t PageSize     = uint64_t {1} << PageBits;
	static constexpr uint32_t RegionPages  = static_cast<uint32_t>(TRACKER_REGION_SIZE / PageSize);
	static constexpr uint32_t TrackerPages = static_cast<uint32_t>(PageSize / TRACKER_PAGE_SIZE);
	static constexpr uint32_t MaxRegions   = 512;
	static constexpr uint32_t HotStreak    = 3;
	static constexpr uint32_t StreakGap    = 2;
	static constexpr uint32_t LeaseFrames  = 128;
	static constexpr uint64_t HeadBytes    = uint64_t {64} << 10u; // (EnsureBdaReadable's)
	static constexpr uint32_t ReportRuns   = 24;
	static constexpr uint32_t ReportFaults = 8;
	static constexpr size_t   MaxFaults    = 4096; // (queued between two preparations; past them not noted)

	// The keep mask of the region at `base` (the tracker pages of its holed pages); nullptr when none is holed.
	[[nodiscard]] const RegionBits* Keep(uint64_t base) const {
		const auto* region = Find(base);
		return region != nullptr && region->holed != 0 ? &region->keep : nullptr;
	}

	// A BDA sync left pages of the region at `base` dirty (value 1).
	void Skipped(uint64_t base) {
		if (auto* region = Find(base)) region->skipped = true;
	}

	// A BDA sync uploaded [address, address + bytes) into a buffer (`bda_read`: one marked pointer-read).
	void NoteUpload(uint64_t address, uint64_t bytes, bool bda_read) {
		if (bytes == 0) return;
		for (uint64_t page = address >> PageBits, last = (address + bytes - 1) >> PageBits; page <= last; ++page) {
			const uint64_t at = page << PageBits;
			if (at >= TRACKER_ADDRESS_SIZE) return;
			auto* region = FindOrMake(at & ~(TRACKER_REGION_SIZE - 1));
			if (region == nullptr) return; // (hot_regions_full)
			const auto index = static_cast<uint32_t>((at % TRACKER_REGION_SIZE) >> PageBits);
			auto&      p     = region->pages[index];
			region->last_note = m_tick;
			if (p.streak != 0 && p.last == m_tick) continue; // (once a frame)
			p.streak = p.streak != 0 && m_tick - p.last <= StreakGap ? static_cast<uint8_t>(std::min<uint32_t>(p.streak + 1u, 255u))
			                                                         : uint8_t {1};
			p.last   = m_tick;
			if (p.streak >= HotStreak && !p.hot && !p.banned) MakeHot(*region, index, bda_read);
		}
	}

	// A bounded BDA preparation's ranges: the pages of their heads banned (a hot one given back through `back(region)`).
	template <typename Back>
	void Heads(std::span<const GuestRange> ranges, Back&& back) {
		if (m_regions.empty()) return;
		for (const auto& range: ranges) {
			const auto end = range.address + std::min(range.size, HeadBytes);
			for (uint64_t page = range.address >> PageBits, last = (end - 1) >> PageBits; page <= last; ++page) {
				const uint64_t at = page << PageBits;
				if (at >= TRACKER_ADDRESS_SIZE) break;
				auto* region = Find(at & ~(TRACKER_REGION_SIZE - 1));
				if (region == nullptr) continue;
				const auto index = static_cast<uint32_t>((at % TRACKER_REGION_SIZE) >> PageBits);
				auto&      p     = region->pages[index];
				if (p.banned) continue;
				p.banned = true;
				region->banned++;
				m_report.banned++;
				m_changed = true;
				LiveCounters::Add(LiveCounters::HotHeadKept);
				if (p.hot) {
					Unhot(*region, index);
					GiveBack(*region, back);
				}
			}
		}
	}

	// An unbounded BDA preparation: every region with skipped pages given back (its hot pages uploaded by the syncs), and
	// every hole lifted (its reads may be anywhere); the pages stay hot, holed again at the next flip.
	template <typename Back>
	void Full(Back&& back) {
		for (auto& region: m_regions) {
			if (region->skipped) {
				LiveCounters::Add(LiveCounters::HotFullKept, region->hot);
				GiveBack(*region, back);
			}
			if (region->holed == 0) continue;
			for (uint32_t index = 0; index < RegionPages; ++index)
				if (region->pages[index].holed) Unhole(*region, index);
			region->due = true;
			m_due       = true;
		}
	}

	// At each flip (the collector's tick): the hot count, the leases that end, idle regions let go.
	template <typename Back>
	void Frame(uint32_t tick, Back&& back) {
		m_tick = tick;
		LiveCounters::Add(LiveCounters::HotPages, m_hot);
		for (auto& region: m_regions)
			if (region->hot != 0 && region->next_lease <= tick) Lapse(*region, back);
		if (tick % 256 != 0) return;
		for (size_t i = 0; i < m_regions.size();) {
			const auto& region = *m_regions[i];
			if (region.hot == 0 && region.banned == 0 && !region.skipped && tick - region.last_note > 64) {
				Release(i);
			} else {
				++i;
			}
		}
	}

	// A free or an unmap of [vaddr, vaddr + size): its pages given back (when hot) and forgotten. (Their holes are lifted
	// at the next preparation or flip: Lifts.)
	template <typename Back>
	void Forget(uint64_t vaddr, uint64_t size, Back&& back) {
		if (m_regions.empty() || size == 0 || vaddr >= TRACKER_ADDRESS_SIZE) return;
		const uint64_t end = std::min(vaddr + size, TRACKER_ADDRESS_SIZE);
		for (uint64_t base = vaddr & ~(TRACKER_REGION_SIZE - 1); base < end; base += TRACKER_REGION_SIZE) {
			const auto slot = SlotOf(base);
			if (slot == 0) continue;
			auto&          region = *m_regions[slot - 1];
			const uint64_t from = std::max(vaddr, base), to = std::min(end, base + TRACKER_REGION_SIZE);
			const auto     first = static_cast<uint32_t>((from - base) >> PageBits);
			const auto     last  = static_cast<uint32_t>((to - 1 - base) >> PageBits);
			bool           hot   = false;
			for (auto index = first; index <= last; ++index) {
				auto& p = region.pages[index];
				if (p.hot) {
					Unhot(region, index);
					hot = true;
				}
				if (p.banned) region.banned--;
				p = {};
			}
			if (hot) GiveBack(region, back);
			m_report.forgotten++;
			m_changed = true;
			if (first == 0 && last == RegionPages - 1 && region.hot == 0 && !region.skipped) Release(slot - 1);
		}
	}

	// Value 0: every region with skipped pages given back, every hole lifted (Lifts, at once), and the table emptied.
	template <typename Back>
	void Clear(Back&& back) {
		for (auto& region: m_regions) {
			if (region->skipped) GiveBack(*region, back);
			if (region->holed == 0) continue;
			for (uint32_t index = 0; index < RegionPages; ++index)
				if (region->pages[index].holed) Unhole(*region, index);
		}
		while (!m_regions.empty()) Release(m_regions.size() - 1);
		m_hot = 0;
		m_due = false;
		m_faults.clear();
	}

	// At a flip, after the lifts owed are taken: each hot page not yet holed made a hole, `write(page)` (its 16 KiB page
	// number), and its tracker pages added to its region's keep mask.
	template <typename Write>
	void Holes(Write&& write) {
		if (!m_due) return;
		m_due = false;
		for (auto& region: m_regions) {
			if (!region->due) continue;
			region->due = false;
			for (uint32_t index = 0; index < RegionPages; ++index) {
				auto& p = region->pages[index];
				if (!p.hot || p.holed) continue;
				p.holed     = true;
				p.was_holed = true;
				region->keep.SetRange(index * TrackerPages, (index + 1) * TrackerPages);
				region->holed++;
				m_holed++;
				m_report.holes++;
				m_changed = true;
				LiveCounters::Add(LiveCounters::HotHoles);
				write((region->base >> PageBits) + index);
			}
		}
	}

	// The lifts owed, each `lift(page)` (its 16 KiB page number), then none.
	template <typename Lift>
	void Lifts(Lift&& lift) {
		for (const auto page: m_lifts) lift(page);
		LiveCounters::Add(LiveCounters::HotLifts, m_lifts.size());
		m_report.lifts += m_lifts.size();
		if (!m_lifts.empty()) m_changed = true;
		m_lifts.clear();
	}

	// A pointer read faulted on [address, address + bytes) (the fault buffer's processing, on the GPU thread): queued for
	// the next preparation or flip (Faults).
	void NoteFault(uint64_t address, uint64_t bytes) {
		if (m_regions.empty() || bytes == 0) return;
		for (uint64_t page = address >> PageBits, last = (address + bytes - 1) >> PageBits; page <= last; ++page) {
			if ((page << PageBits) >= TRACKER_ADDRESS_SIZE || m_faults.size() >= MaxFaults) return;
			m_faults.push_back(page);
		}
	}

	// The faults queued: each on a page holed since it was last forgotten is a hole's (hot_hole_faults); the page is
	// banned, and given back if hot (its lift owed).
	template <typename Back>
	void Faults(Back&& back) {
		if (m_faults.empty()) return;
		for (const auto page: m_faults) {
			auto* region = Find((page << PageBits) & ~(TRACKER_REGION_SIZE - 1));
			if (region == nullptr) continue;
			const auto index = static_cast<uint32_t>(((page << PageBits) % TRACKER_REGION_SIZE) >> PageBits);
			auto&      p     = region->pages[index];
			if (!p.was_holed) continue;
			p.was_holed = false; // (counted once)
			LiveCounters::Add(LiveCounters::HotHoleFaults);
			m_report.faults++;
			if (m_report_faults.size() < ReportFaults) m_report_faults.push_back(page << PageBits);
			m_changed = true;
			if (!p.banned) {
				p.banned = true;
				region->banned++;
			}
			if (p.hot) {
				Unhot(*region, index);
				GiveBack(*region, back);
			}
		}
		m_faults.clear();
	}

	// A registration's entries from page `first` on: the holed pages' made 0 (true when any was).
	[[nodiscard]] bool MaskHoles(uint64_t first, std::span<uint64_t> entries) const {
		bool masked = false;
		for (uint64_t page = first, end = first + entries.size(); page < end;) {
			const uint64_t at = page << PageBits;
			if (at >= TRACKER_ADDRESS_SIZE) break;
			const uint64_t base = at & ~(TRACKER_REGION_SIZE - 1);
			const uint64_t next = std::min(end, (base + TRACKER_REGION_SIZE) >> PageBits);
			if (const auto* region = Find(base); region != nullptr && region->holed != 0) {
				for (; page < next; ++page) {
					if (!region->pages[static_cast<uint32_t>(page - (base >> PageBits))].holed) continue;
					entries[page - first] = 0;
					masked                = true;
				}
			}
			page = next;
		}
		return masked;
	}

	[[nodiscard]] uint32_t HotCount() const { return m_hot; }
	[[nodiscard]] uint32_t HoledCount() const { return m_holed; }
	[[nodiscard]] bool     Due() const { return m_due || !m_lifts.empty(); } // (holes or lifts)
	[[nodiscard]] bool     LiftsDue() const { return !m_lifts.empty(); }
	void                   NoteMidFrameWrite() { m_report.mid_frame++; }

	// The 30 s report: one line while the table changed. `owner(address, &begin, &size, &bda_read)`: the buffer over a
	// page (false when none).
	template <typename Owner>
	void Report(int64_t mode, Owner&& owner) {
		const auto now = std::chrono::steady_clock::now();
		if (m_report_next == std::chrono::steady_clock::time_point {}) m_report_next = now + std::chrono::seconds(30);
		if (now < m_report_next || !m_changed) return;
		m_report_next = now + std::chrono::seconds(30);
		m_changed     = false;
		// The hot pages as runs of consecutive pages, by address.
		std::vector<const Region*> regions;
		for (const auto& region: m_regions) regions.push_back(region.get());
		std::sort(regions.begin(), regions.end(), [](const Region* a, const Region* b) { return a->base < b->base; });
		const auto buffer_text = [&](uint64_t at, char* text, size_t size) {
			uint64_t buffer = 0, buffer_size = 0;
			bool     bda = false;
			if (owner(at, &buffer, &buffer_size, &bda)) {
				std::snprintf(text, size, " [buffer 0x%" PRIx64 "+%.2fM%s]", buffer,
				              static_cast<double>(buffer_size) / 1048576.0, bda ? " bda" : "");
			} else {
				std::snprintf(text, size, " [no buffer]");
			}
		};
		std::string runs;
		uint32_t    count = 0, shown = 0;
		uint64_t    run_begin = 0, run_end = 0;
		const auto  flush = [&] {
			if (run_end == run_begin) return;
			++count;
			if (shown < ReportRuns) {
				++shown;
				char text[192], held[128];
				buffer_text(run_begin, held, sizeof(held));
				std::snprintf(text, sizeof(text), " 0x%" PRIx64 "+%" PRIu64 "K%s", run_begin, (run_end - run_begin) >> 10u, held);
				runs += text;
			}
			run_begin = run_end = 0;
		};
		uint32_t hot_regions = 0, banned = 0;
		for (const auto* region: regions) {
			hot_regions += region->hot != 0 ? 1u : 0u;
			banned += region->banned;
			for (uint32_t index = 0; index < RegionPages; ++index) {
				if (!region->pages[index].hot) continue;
				const uint64_t at = region->base + (uint64_t {index} << PageBits);
				if (at != run_end) {
					flush();
					run_begin = at;
				}
				run_end = at + PageSize;
			}
		}
		flush();
		std::string faults;
		for (const auto at: m_report_faults) {
			char text[192], held[128];
			buffer_text(at, held, sizeof(held));
			std::snprintf(text, sizeof(text), " 0x%" PRIx64 "%s", at, held);
			faults += text;
		}
		std::printf("Hot constants (hot_constants=%lld): %u pages of 16 KiB hot in %u regions, %u holed (%zu regions known, "
		            "%u pages banned in heads); since the last report %llu made hot, %llu lapsed, %llu banned, %llu known "
		            "regions under frees or unmaps, %llu holes made, %llu lifted (%llu mid-frame writes), %llu hole faults%s%s; "
		            "%u runs:%s%s\n",
		            static_cast<long long>(mode), m_hot, hot_regions, m_holed, m_regions.size(), banned,
		            static_cast<unsigned long long>(m_report.made), static_cast<unsigned long long>(m_report.lapsed),
		            static_cast<unsigned long long>(m_report.banned), static_cast<unsigned long long>(m_report.forgotten),
		            static_cast<unsigned long long>(m_report.holes), static_cast<unsigned long long>(m_report.lifts),
		            static_cast<unsigned long long>(m_report.mid_frame), static_cast<unsigned long long>(m_report.faults),
		            faults.empty() ? "" : ":", faults.c_str(), count, runs.c_str(), count > shown ? " ..." : "");
		std::fflush(stdout);
		m_report = {};
		m_report_faults.clear();
	}

private:
	struct Page {
		uint32_t last      = 0; // the tick of its last noted upload
		uint32_t lease_end = 0;
		uint8_t  streak    = 0;
		bool     hot       = false;
		bool     banned    = false;
		bool     holed     = false; // skipped: its BDA entries 0 (as recorded), its tracker pages in the keep mask
		bool     was_holed = false; // holed since it was last forgotten: a fault on it is a hole's
	};
	struct Region {
		uint64_t                       base       = 0;
		RegionBits                     keep;               // the tracker pages of its holed pages
		uint32_t                       hot        = 0;     // hot pages
		uint32_t                       holed      = 0;     // holed pages (all hot)
		uint32_t                       banned     = 0;     // banned pages
		uint32_t                       next_lease = UINT32_MAX;
		uint32_t                       last_note  = 0;
		bool                           skipped    = false; // a sync left pages dirty since it was last given back
		bool                           due        = false; // a hot page not holed: a hole due at the flip
		std::array<Page, RegionPages> pages {};
	};
	static constexpr uint64_t SlotCount = TRACKER_ADDRESS_SIZE / TRACKER_REGION_SIZE;

	[[nodiscard]] uint32_t SlotOf(uint64_t base) const {
		return m_slot_of != nullptr && base < TRACKER_ADDRESS_SIZE ? m_slot_of[base / TRACKER_REGION_SIZE] : 0u;
	}
	[[nodiscard]] Region* Find(uint64_t base) const {
		const auto slot = SlotOf(base);
		return slot != 0 ? m_regions[slot - 1].get() : nullptr;
	}
	Region* FindOrMake(uint64_t base) {
		if (auto* region = Find(base)) return region;
		if (m_regions.size() >= MaxRegions) {
			LiveCounters::Add(LiveCounters::HotRegionsFull);
			return nullptr;
		}
		if (m_slot_of == nullptr) m_slot_of = std::make_unique<uint16_t[]>(SlotCount); // (zeroed)
		auto& region = m_regions.emplace_back(std::make_unique<Region>());
		region->base = base;
		region->last_note = m_tick;
		m_slot_of[base / TRACKER_REGION_SIZE] = static_cast<uint16_t>(m_regions.size());
		return region.get();
	}
	void Release(size_t at) {
		m_slot_of[m_regions[at]->base / TRACKER_REGION_SIZE] = 0;
		m_hot -= m_regions[at]->hot;
		if (at + 1 != m_regions.size()) {
			m_regions[at] = std::move(m_regions.back());
			m_slot_of[m_regions[at]->base / TRACKER_REGION_SIZE] = static_cast<uint16_t>(at + 1);
		}
		m_regions.pop_back();
	}
	// Hot from now; skipped only once holed, at the next flip (Holes).
	void MakeHot(Region& region, uint32_t index, bool bda_read) {
		auto& p     = region.pages[index];
		p.hot       = true;
		p.lease_end = m_tick + LeaseFrames;
		region.hot++;
		region.next_lease = std::min(region.next_lease, p.lease_end);
		region.due        = true;
		m_due             = true;
		m_hot++;
		m_report.made++;
		m_changed = true;
		LiveCounters::Add(LiveCounters::HotNew);
		if (bda_read) LiveCounters::Add(LiveCounters::HotBdaRead);
	}
	void Unhot(Region& region, uint32_t index) {
		if (region.pages[index].holed) Unhole(region, index);
		region.pages[index].hot = false;
		region.hot--;
		m_hot--;
		m_changed = true;
	}
	// Synced again from now (its keep bits cleared), its lift owed.
	void Unhole(Region& region, uint32_t index) {
		region.pages[index].holed = false;
		region.keep.UnsetRange(index * TrackerPages, (index + 1) * TrackerPages);
		region.holed--;
		m_holed--;
		m_lifts.push_back((region.base >> PageBits) + index);
	}
	template <typename Back>
	void GiveBack(Region& region, Back&& back) {
		if (!region.skipped) return;
		region.skipped = false;
		back(region.base);
	}
	template <typename Back>
	void Lapse(Region& region, Back&& back) {
		uint32_t next   = UINT32_MAX;
		bool     lapsed = false;
		for (uint32_t index = 0; index < RegionPages; ++index) {
			auto& p = region.pages[index];
			if (!p.hot) continue;
			if (p.lease_end <= m_tick) {
				Unhot(region, index);
				p.streak = 2;
				p.last   = m_tick;
				lapsed   = true;
				m_report.lapsed++;
				LiveCounters::Add(LiveCounters::HotLapsed);
			} else {
				next = std::min(next, p.lease_end);
			}
		}
		region.next_lease = next;
		if (lapsed) GiveBack(region, back);
	}

	std::vector<std::unique_ptr<Region>> m_regions;
	std::unique_ptr<uint16_t[]>          m_slot_of; // per tracker region: its index in m_regions + 1, 0 for none
	uint32_t                             m_tick  = 0;
	uint32_t                             m_hot   = 0;
	uint32_t                             m_holed = 0;
	bool                                 m_due   = false; // a region with a hole due
	bool                                 m_changed = false;
	std::vector<uint64_t>                m_lifts;  // 16 KiB page numbers whose holes are to be lifted
	std::vector<uint64_t>                m_faults; // 16 KiB page numbers a pointer read faulted on, not yet applied
	struct {
		uint64_t made = 0, lapsed = 0, banned = 0, forgotten = 0, holes = 0, lifts = 0, mid_frame = 0, faults = 0;
	} m_report;
	std::vector<uint64_t>                 m_report_faults;
	std::chrono::steady_clock::time_point m_report_next {};
};

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_LOCAL_HOT_CONSTANTS_H_
