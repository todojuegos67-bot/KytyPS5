#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_MEMORYTRACKER_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_MEMORYTRACKER_H_

#include "common/assert.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "graphics/host_gpu/pageManager.h"
#include "graphics/host_gpu/rangeSet.h"
#include "graphics/host_gpu/regionManager.h"
#include "graphics/host_gpu/timeline.h"

#include <algorithm>
#include <atomic>
#include <bit>
#include <optional>
#include <source_location>
#include <span>
#include <cstdlib>
#include <cstdio>
#include <memory>
#include <mutex>
#include <type_traits>
#include <utility>
#include <vector>

namespace Libs::Graphics {

// A/B switch for the clean-region skip (KYTY_TRACKER_SKIP_CLEAN=0 disables it).
inline const bool g_tracker_skip_clean =
    std::getenv("KYTY_TRACKER_SKIP_CLEAN") == nullptr || std::getenv("KYTY_TRACKER_SKIP_CLEAN")[0] == '1';

// A/B switch for the per-region bitmap fast path (KYTY_TRACKER_BITMAP=0 disables it).
inline const bool g_tracker_bitmap =
    std::getenv("KYTY_TRACKER_BITMAP") == nullptr || std::getenv("KYTY_TRACKER_BITMAP")[0] == '1';

// A/B switch for the dirty-region walk of read-only uploads (KYTY_TRACKER_DIRTY_WALK=0 disables
// it): a read-only sync whose regions all exist visits only the regions the bitmap marks
// CPU-dirty, instead of loading every region of the range. The game binds heap-wide V#s (up to
// 2.7 GB, ~700 regions) many times a draw; one dirty region anywhere sent each of those through
// every region (~0.3 us a sync, 27 syncs a draw at the Leap Attack prompt).
inline const bool g_tracker_dirty_walk = std::getenv("KYTY_TRACKER_DIRTY_WALK") == nullptr ||
                                         std::getenv("KYTY_TRACKER_DIRTY_WALK")[0] == '1';

// Which path the last ForEachUploadRange on this thread took (KYTY_SYNC_STATS): 0 clean hint,
// 1 dirty-region walk, 2 full read-only walk, 3 written.
inline thread_local int g_upload_path = 0;

class MemoryTracker final {
public:
	explicit MemoryTracker(PageManager& page_manager);
	~MemoryTracker();

	KYTY_CLASS_NO_COPY(MemoryTracker);

	// Lock-free and without touching the regions: every tracker region of the range exists and
	// none may hold CPU-dirty pages. The regions' own summaries, mirrored one bit per region, so a
	// buffer spanning hundreds of clean regions is answered from a few words. False is
	// conservative.
	[[nodiscard]] bool IsRangeCpuCleanHint(uint64_t vaddr, uint64_t size) const noexcept;
	// The sum of the range's region versions (RegionManager::Version), for ranges of at most
	// `max_regions` regions that all exist; false otherwise. The versions only grow, so an equal
	// sum means no page of the range became CPU-dirty or stopped being GPU-dirty.
	[[nodiscard]] bool RangeVersion(uint64_t vaddr, uint64_t size, uint64_t max_regions,
	                                uint64_t& version) const noexcept {
		if (size == 0 || vaddr >= TRACKER_ADDRESS_SIZE || size > TRACKER_ADDRESS_SIZE - vaddr) {
			return false;
		}
		const uint64_t first = vaddr / TRACKER_REGION_SIZE;
		const uint64_t last  = (vaddr + size - 1) / TRACKER_REGION_SIZE;
		if (last - first >= max_regions) {
			return false;
		}
		uint64_t sum = 0;
		for (uint64_t index = first; index <= last; index++) {
			const auto* manager = m_regions[index].load(std::memory_order_acquire);
			if (manager == nullptr || manager->HasHotPages()) {
				return false;
			}
			sum += manager->Version();
		}
		version = sum;
		return true;
	}

	[[nodiscard]] bool IsRegionCpuModified(uint64_t vaddr, uint64_t size);
	[[nodiscard]] bool IsRegionGpuModified(uint64_t vaddr, uint64_t size);
	// wolv-weave-b (2c): para un worker del weave: false sin crear ninguna region (`tracked` false si falta alguna: el
	// worker no puede saber nada de ese tramo); true si alguna parte esta CPU- o GPU-modificada (bajo el candado de cada
	// region, como IsRegionCpuModified/IsRegionGpuModified, sin la pista de bitmap del hilo GPU).
	[[nodiscard]] bool IsRegionModifiedNoCreate(uint64_t vaddr, uint64_t size, bool& tracked) {
		tracked = AllRegionsPresent(vaddr, size);
		if (!tracked) {
			return true;
		}
		return Iterate<false>(vaddr, size, [](RegionManager* manager, uint64_t offset, uint64_t bytes) {
			std::scoped_lock lock(manager->lock);
			return manager->IsModified<DirtySource::Cpu>(offset, bytes) ||
			       manager->IsModified<DirtySource::Gpu>(offset, bytes);
		});
	}
	// wolv-weave-b (17/12): lo mismo, separado: si alguna parte esta CPU-modificada (`cpu`) y si alguna GPU-modificada
	// (`gpu`). False si falta alguna region (nada se sabe).
	[[nodiscard]] bool RegionDirtyNoCreate(uint64_t vaddr, uint64_t size, bool& cpu, bool& gpu) {
		cpu = gpu = false;
		if (!AllRegionsPresent(vaddr, size)) {
			return false;
		}
		(void)Iterate<false>(vaddr, size, [&](RegionManager* manager, uint64_t offset, uint64_t bytes) {
			std::scoped_lock lock(manager->lock);
			cpu = cpu || manager->IsModified<DirtySource::Cpu>(offset, bytes);
			gpu = gpu || manager->IsModified<DirtySource::Gpu>(offset, bytes);
			return false;
		});
		return true;
	}
	void               MarkRegionAsCpuModified(uint64_t vaddr, uint64_t size);
	void               MarkRegionAsGpuModified(uint64_t vaddr, uint64_t size);
	// The caller's line goes to the [page-protect] stats (KYTY_FPS_LOG).
	void               UnmarkRegionAsGpuModified(uint64_t vaddr, uint64_t size,
	                                             std::source_location site = std::source_location::current());
	// Check byte ownership under the region lock before lifting GPU protection. Readback's fast
	// path uses this with the dirty-range lock, matching ForEachDownloadRange's lock order.
	template <typename Check>
	[[nodiscard]] bool UnmarkRegionAsGpuModifiedIf(uint64_t vaddr, uint64_t size, Check&& check) {
		if (size == 0) {
			return false;
		}
		CheckNotInUploadCallback();
		ValidateRange(vaddr, size);
		if (vaddr / TRACKER_REGION_SIZE != (vaddr + size - 1) / TRACKER_REGION_SIZE) {
			return false;
		}
		const auto index   = vaddr / TRACKER_REGION_SIZE;
		auto*      manager = m_regions[index].load(std::memory_order_acquire);
		if (manager == nullptr) {
			return false;
		}
		std::scoped_lock lock(manager->lock);
		if (!check()) {
			return false;
		}
		const auto offset = vaddr % TRACKER_REGION_SIZE;
		manager->ChangeState<DirtySource::Gpu, false>(manager->GetCpuAddr() + offset, size);
		return true;
	}
	// KYTY_READ_SNAPSHOT (RegionManager::SetReadLift).
	void               LiftReads(uint64_t vaddr, uint64_t size);
	void               RestoreReads(uint64_t vaddr, uint64_t size);
	// MarkRegionAsGpuModified, atomically skipping the tracker regions that hold CPU-dirty pages
	// there; false when one did. Pass a page for an all-or-nothing answer.
	[[nodiscard]] bool TryMarkRegionAsGpuModified(uint64_t vaddr, uint64_t size);
	void               UntrackMemory(uint64_t vaddr, uint64_t size);
	// Calls func(address, bytes) for each part of the range, one per tracker region, that may
	// hold CPU-dirty pages (lock-free summaries: false is exact, true is conservative).
	template <typename Func>
	void ForEachMaybeCpuDirtyRegion(uint64_t vaddr, uint64_t size, Func&& func) {
		if (g_tracker_bitmap && size != 0) {
			// Only the regions the bitmap marks CPU-dirty, 64 at a time: the caller (the BDA sync
			// walk, PrepareBda) passes every mapped range, thousands of mostly clean regions, and
			// loading each one cost ~6 % of the GPU thread (env3, 2026-10-20). A bit is set before
			// its region is published (GetOrCreateRegion), so a null region is skipped.
			ValidateRange(vaddr, size);
			const uint64_t first = vaddr / TRACKER_REGION_SIZE;
			const uint64_t last  = (vaddr + size - 1) / TRACKER_REGION_SIZE;
			const uint64_t end   = vaddr + size;
			for (uint64_t word = first / 64; word <= last / 64; word++) {
				auto dirty = m_cpu_dirty_regions[word].load(std::memory_order_acquire) &
				             WordMask(word == first / 64 ? first % 64 : 0,
				                      word == last / 64 ? last % 64 : 63);
				while (dirty != 0) {
					const uint64_t index = word * 64 + static_cast<uint64_t>(std::countr_zero(dirty));
					dirty &= dirty - 1;
					auto* manager = m_regions[index].load(std::memory_order_acquire);
					if (manager == nullptr || !manager->MaybeModified<DirtySource::Cpu>()) {
						continue;
					}
					const uint64_t region_begin = index * TRACKER_REGION_SIZE;
					const uint64_t begin        = std::max(vaddr, region_begin);
					const uint64_t finish       = std::min(end, region_begin + TRACKER_REGION_SIZE);
					func(begin, finish - begin);
				}
			}
			return;
		}
		Iterate<false>(vaddr, size, [&](RegionManager* manager, uint64_t offset, uint64_t bytes) {
			if (manager->MaybeModified<DirtySource::Cpu>()) {
				func(manager->GetCpuAddr() + offset, bytes);
			}
		});
	}
	// func(address, bytes) for the part of the range in each region where pages became CPU-dirty
	// since the last call that covered it, clearing those touched bits first (a page dirtied
	// meanwhile sets its bit again). Regions no longer CPU-dirty are skipped.
	template <typename Func>
	void ForEachCpuTouchedRegion(uint64_t vaddr, uint64_t size, Func&& func) {
		if (size == 0) {
			return;
		}
		ValidateRange(vaddr, size);
		const uint64_t first = vaddr / TRACKER_REGION_SIZE;
		const uint64_t last  = (vaddr + size - 1) / TRACKER_REGION_SIZE;
		const uint64_t end   = vaddr + size;
		for (uint64_t word = first / 64; word <= last / 64; word++) {
			const auto mask = WordMask(word == first / 64 ? first % 64 : 0,
			                           word == last / 64 ? last % 64 : 63);
			if ((m_cpu_touched_regions[word].load(std::memory_order_relaxed) & mask) == 0) {
				continue;
			}
			auto touched =
			    m_cpu_touched_regions[word].fetch_and(~mask, std::memory_order_acq_rel) & mask;
			while (touched != 0) {
				const uint64_t index = word * 64 + static_cast<uint64_t>(std::countr_zero(touched));
				touched &= touched - 1;
				auto* manager = m_regions[index].load(std::memory_order_acquire);
				if (manager == nullptr) {
					// Not published yet (GetOrCreateRegion sets the bit first): keep it for later.
					m_cpu_touched_regions[word].fetch_or(uint64_t {1} << (index % 64),
					                                     std::memory_order_acq_rel);
					continue;
				}
				if (!manager->MaybeModified<DirtySource::Cpu>()) {
					continue;
				}
				const uint64_t region_begin = index * TRACKER_REGION_SIZE;
				const uint64_t begin        = std::max(vaddr, region_begin);
				const uint64_t finish       = std::min(end, region_begin + TRACKER_REGION_SIZE);
				func(begin, finish - begin);
			}
		}
	}
	// KYTY_OPT_SYNCMAP: appends to `out` the CPU-dirty page runs of [vaddr, vaddr + size), which
	// lies inside one region (the BDA walk's touched region), read under the region lock without
	// clearing anything. Returns false when the region does not exist.
	bool CollectCpuDirtyRuns(uint64_t vaddr, uint64_t size,
	                         std::vector<std::pair<uint64_t, uint64_t>>& out) {
		if (size == 0) {
			return true;
		}
		auto* manager = m_regions[vaddr / TRACKER_REGION_SIZE].load(std::memory_order_acquire);
		if (manager == nullptr) {
			return false;
		}
		std::scoped_lock lock(manager->lock);
		manager->template ForEachModifiedRange<DirtySource::Cpu, false>(
		    vaddr, size, [&](uint64_t address, uint64_t bytes) {
			    const uint64_t begin = std::max(address, vaddr);
			    const uint64_t end   = std::min(address + bytes, vaddr + size);
			    if (begin < end) {
				    out.emplace_back(begin, end);
			    }
		    });
		return true;
	}
	// Removes protection from a range and flushes GPU-owned data when required.
	template <typename Flush>
	void InvalidateRegion(uint64_t vaddr, uint64_t size, Flush&& on_flush) noexcept {
		BumpSyncGeneration();
		static_assert(std::is_invocable_v<Flush&>);
		CheckNotInUploadCallback();

		Iterate<false>(vaddr, size, [&](RegionManager* manager, uint64_t offset, uint64_t bytes) {
			const bool should_flush = [&] {
				// Perform both the GPU modification check and CPU state change with the lock in
				// case the GPU thread is racing to mark the page modified. If a flush is needed,
				// on_flush performs the CPU state change.
				std::scoped_lock lock(manager->lock);
				if (manager->IsModified<DirtySource::Gpu>(offset, bytes)) {
					return true;
				}
				manager->NoteCpuWrite(manager->GetCpuAddr() + offset, bytes);
				manager->ChangeState<DirtySource::Cpu, true>(manager->GetCpuAddr() + offset, bytes);
				return false;
			}();
			if (should_flush) {
				on_flush();
			}
		});
	}
#if KYTY_BUILD == KYTY_BUILD_DEBUG
	void ValidateGpuDirtyPages(const RangeSet& dirty, uint64_t vaddr, uint64_t size,
	                           const char* operation) const noexcept;
	void ValidateGpuDirtyOwnership(const RangeSet& dirty, uint64_t vaddr, uint64_t size,
	                               const char* operation);
#else
	void ValidateGpuDirtyPages(const RangeSet&, uint64_t, uint64_t, const char*) const noexcept {}
	void ValidateGpuDirtyOwnership(const RangeSet&, uint64_t, uint64_t, const char*) {}
#endif

	template <bool clear, typename Func>
	void ForEachDownloadRange(uint64_t vaddr, uint64_t size, Func&& func) {
		static_assert(std::is_nothrow_invocable_v<Func&, uint64_t, uint64_t>);
		CheckNotInUploadCallback();
		Iterate<false>(vaddr, size, [&](RegionManager* manager, uint64_t offset, uint64_t bytes) {
			std::scoped_lock lock(manager->lock);
			const auto       address = manager->GetCpuAddr() + offset;
			manager->template ForEachModifiedRange<DirtySource::Gpu, false>(address, bytes, func);
			if constexpr (clear) {
				manager->template ChangeState<DirtySource::Gpu, false>(address, bytes);
			}
		});
	}

	template <typename RangeFunc, typename UploadFunc>
	void ForEachUploadRange(uint64_t vaddr, uint64_t size, bool is_written, RangeFunc&& range_func,
	                        UploadFunc&& upload_func) {
		static_assert(std::is_nothrow_invocable_v<RangeFunc&, uint64_t, uint64_t>);
		static_assert(std::is_nothrow_invocable_v<UploadFunc&>);
		CheckNotInUploadCallback();
		if (!is_written && g_tracker_skip_clean && g_tracker_bitmap &&
		    IsRangeCpuCleanHint(vaddr, size)) {
			g_upload_path = 0;
			// What the walk below finds for a read-only range whose regions all exist and are
			// clean: nothing to copy.
			const auto* previous_upload_owner = std::exchange(s_upload_owner, this);
			upload_func();
			s_upload_owner = previous_upload_owner;
			return;
		}
		if (!is_written && g_tracker_skip_clean && g_tracker_bitmap && g_tracker_dirty_walk &&
		    AllRegionsPresent(vaddr, size)) {
			g_upload_path = 1;
			// The loop below for a read-only range, with the clean regions skipped by their bitmap
			// bits rather than by loading each region (the bits mirror the regions' summaries).
			const auto* previous_upload_owner = std::exchange(s_upload_owner, this);
			ForEachCpuDirtyRegion(vaddr, size,
			                      [&](RegionManager* manager, uint64_t offset, uint64_t bytes) {
				                      manager->lock.lock();
				                      manager->ForEachModifiedRange<DirtySource::Cpu, true>(
				                          manager->GetCpuAddr() + offset, bytes, range_func);
				                      manager->lock.unlock();
			                      });
			upload_func();
			s_upload_owner = previous_upload_owner;
			return;
		}
		g_upload_path = is_written ? 3 : 2;
		Iterate<true>(vaddr, size, [](RegionManager*, uint64_t, uint64_t) {});
		const auto* previous_upload_owner = std::exchange(s_upload_owner, this);
		Iterate<false>(vaddr, size, [&](RegionManager* manager, uint64_t offset, uint64_t bytes) {
			const bool summary_clean = !manager->MaybeModified<DirtySource::Cpu>();
			if (!is_written && g_tracker_skip_clean && summary_clean) {
				return;
			}
			manager->lock.lock();
			if (summary_clean && manager->IsModified<DirtySource::Cpu>(offset, bytes)) {
				static std::atomic<uint32_t> misses = 0;
				if (misses.fetch_add(1) < 32) {
					LOGF("Tracker: CPU summary miss region=0x%016" PRIx64 " offset=0x%" PRIx64
					     " bytes=0x%" PRIx64 " written=%d\n",
					     manager->GetCpuAddr(), offset, bytes, static_cast<int>(is_written));
				}
			}
			manager->ForEachModifiedRange<DirtySource::Cpu, true>(manager->GetCpuAddr() + offset,
			                                                      bytes, range_func);
			if (!is_written) {
				manager->lock.unlock();
			}
		});
		upload_func();
		if (is_written) {
			Iterate<false>(vaddr, size,
			               [](RegionManager* manager, uint64_t offset, uint64_t bytes) {
				               manager->template ChangeState<DirtySource::Gpu, true>(
				                   manager->GetCpuAddr() + offset, bytes);
				               manager->lock.unlock();
			               });
		}
		s_upload_owner = previous_upload_owner;
	}

	// Batch counterpart for sorted [address, size] spans. Region locks are acquired once in
	// ascending region order, while copy discovery and GPU transitions retain input order.
	// batch_protect (v445j): the GPU transitions set every span's bits first and bring each
	// region's page protection up to date once, with all its locks still held (the same pages end
	// with the same protection; fewer host calls when many spans share a region).
	template <typename RangeFunc, typename UploadFunc>
	void ForEachUploadRanges(std::span<const std::pair<uint64_t, uint64_t>> ranges,
	                         RangeFunc&& range_func, UploadFunc&& upload_func,
	                         bool batch_protect = false) {
		static_assert(std::is_nothrow_invocable_v<RangeFunc&, uint64_t, uint64_t>);
		static_assert(std::is_nothrow_invocable_v<UploadFunc&>);
		CheckNotInUploadCallback();
		// v445k: KYTY_CPU_COST sub-phases (UR::Pieces, UR::Scan, UR::UploadFn, UR::State).
		std::optional<CpuCost::Phase> sub_phase_;
		sub_phase_.emplace("UR::Pieces");
		struct Piece { uint64_t region, offset, bytes; RegionManager* manager; };
		std::vector<Piece> pieces;
		std::vector<std::pair<uint64_t, RegionManager*>> managers;
		for (const auto [vaddr, size]: ranges) {
			ValidateRange(vaddr, size);
			uint64_t remaining = size, index = vaddr / TRACKER_REGION_SIZE;
			uint64_t offset = vaddr % TRACKER_REGION_SIZE;
			while (remaining != 0) {
				const auto bytes = std::min(TRACKER_REGION_SIZE - offset, remaining);
				auto* manager = m_regions[index].load(std::memory_order_acquire);
				if (manager == nullptr) {
					manager = GetOrCreateRegion(index);
				}
				pieces.push_back({index, offset, bytes, manager});
				managers.emplace_back(index, manager);
				remaining -= bytes; ++index; offset = 0;
			}
		}
		std::sort(managers.begin(), managers.end(), [](const auto& a, const auto& b) {
			return a.first < b.first;
		});
		managers.erase(std::unique(managers.begin(), managers.end(),
		                           [](const auto& a, const auto& b) { return a.first == b.first; }),
		               managers.end());
		for (const auto& [region, manager]: managers) { (void)region; manager->lock.lock(); }
		const auto* previous_upload_owner = std::exchange(s_upload_owner, this);
		sub_phase_.reset();
		sub_phase_.emplace("UR::Scan");
		for (const auto& piece: pieces) {
			piece.manager->template ForEachModifiedRange<DirtySource::Cpu, true>(
			    piece.manager->GetCpuAddr() + piece.offset, piece.bytes, range_func);
		}
		sub_phase_.reset();
		sub_phase_.emplace("UR::UploadFn");
		upload_func();
		sub_phase_.reset();
		// v445l: the state phase named by how many tracker regions the call's spans touch.
		sub_phase_.emplace(managers.size() > 256  ? "UR::State regions>256"
		                   : managers.size() > 64 ? "UR::State regions65-256"
		                   : managers.size() > 16 ? "UR::State regions17-64"
		                   : managers.size() > 1  ? "UR::State regions2-16"
		                                          : "UR::State region1");
		if (batch_protect) {
			for (const auto& piece: pieces) {
				piece.manager->template ChangeStateBits<DirtySource::Gpu, true>(
				    piece.manager->GetCpuAddr() + piece.offset, piece.bytes);
			}
			for (const auto& [region, manager]: managers) {
				(void)region;
				manager->template ApplyStateProtection<DirtySource::Gpu, true>();
			}
			// KYTY_OPT_DISPATCH_VERIFY=1: each region ends with the protection its bits ask for,
			// which is what a ChangeState per span leaves (UpdateProtection works by difference).
			static const bool verify = [] {
				const char* value = std::getenv("KYTY_OPT_DISPATCH_VERIFY");
				return value != nullptr && value[0] == '1';
			}();
			if (verify) {
				static std::atomic<uint64_t> checked {0}, different {0};
				for (const auto& [region, manager]: managers) {
					checked.fetch_add(1, std::memory_order_relaxed);
					if (!manager->ProtectionMatchesBits() &&
					    different.fetch_add(1, std::memory_order_relaxed) < 32) {
						std::fprintf(stderr, "[opt-dispatch-verify] upload batch: region %llu protection differs from its bits\n",
						             static_cast<unsigned long long>(region));
					}
				}
				if ((checked.load(std::memory_order_relaxed) & 0xffffu) == 0) {
					std::fprintf(stderr, "[opt-dispatch] upload batch protection: %llu regions checked, %llu different\n",
					             static_cast<unsigned long long>(checked.load()), static_cast<unsigned long long>(different.load()));
				}
			}
		} else {
			for (const auto& piece: pieces) {
				piece.manager->template ChangeState<DirtySource::Gpu, true>(
				    piece.manager->GetCpuAddr() + piece.offset, piece.bytes);
			}
		}
		s_upload_owner = previous_upload_owner;
		for (auto it = managers.rbegin(); it != managers.rend(); ++it) it->second->lock.unlock();
	}

private:
	static constexpr size_t REGION_COUNT = TRACKER_ADDRESS_SIZE / TRACKER_REGION_SIZE;
	inline static thread_local const MemoryTracker* s_upload_owner = nullptr;

	void CheckNotInUploadCallback() const noexcept {
		if (s_upload_owner == this) {
			EXIT("memory tracker re-entered from upload callback\n");
		}
	}

	template <bool create, typename Func>
	bool Iterate(uint64_t vaddr, uint64_t size, Func&& func) {
		ValidateRange(vaddr, size);
		using Result = std::invoke_result_t<Func, RegionManager*, uint64_t, uint64_t>;
		constexpr bool returns_bool = std::is_same_v<Result, bool>;
		uint64_t       remaining    = size;
		uint64_t       index        = vaddr / TRACKER_REGION_SIZE;
		uint64_t       offset       = vaddr % TRACKER_REGION_SIZE;
		while (remaining != 0) {
			const auto bytes   = std::min(TRACKER_REGION_SIZE - offset, remaining);
			auto*      manager = m_regions[index].load(std::memory_order_acquire);
			if (manager == nullptr && create) {
				manager = GetOrCreateRegion(index);
			}
			if (manager != nullptr) {
				if constexpr (returns_bool) {
					if (func(manager, offset, bytes)) {
						return true;
					}
				} else {
					func(manager, offset, bytes);
				}
			}
			remaining -= bytes;
			offset = 0;
			index++;
		}
		return false;
	}

	// Bits [low, high] of a bitmap word.
	static uint64_t WordMask(uint64_t low, uint64_t high) noexcept {
		return high - low == 63 ? ~uint64_t {0} : ((uint64_t {1} << (high - low + 1)) - 1) << low;
	}

	// Every tracker region of the range exists (regions are never removed once created).
	[[nodiscard]] bool AllRegionsPresent(uint64_t vaddr, uint64_t size) const noexcept {
		if (size == 0 || vaddr >= TRACKER_ADDRESS_SIZE || size > TRACKER_ADDRESS_SIZE - vaddr) {
			return false;
		}
		const uint64_t first = vaddr / TRACKER_REGION_SIZE;
		const uint64_t last  = (vaddr + size - 1) / TRACKER_REGION_SIZE;
		for (uint64_t word = first / 64; word <= last / 64; word++) {
			const auto mask = WordMask(word == first / 64 ? first % 64 : 0,
			                           word == last / 64 ? last % 64 : 63);
			if ((m_present_regions[word].load(std::memory_order_acquire) & mask) != mask) {
				return false;
			}
		}
		return true;
	}

	// func(manager, offset, bytes) for the part of the range in each region whose CPU summary
	// bit is set; the range's regions must all exist (AllRegionsPresent).
	template <typename Func>
	void ForEachCpuDirtyRegion(uint64_t vaddr, uint64_t size, Func&& func) {
		const uint64_t first = vaddr / TRACKER_REGION_SIZE;
		const uint64_t last  = (vaddr + size - 1) / TRACKER_REGION_SIZE;
		const uint64_t end   = vaddr + size;
		for (uint64_t word = first / 64; word <= last / 64; word++) {
			auto dirty = m_cpu_dirty_regions[word].load(std::memory_order_acquire) &
			             WordMask(word == first / 64 ? first % 64 : 0,
			                      word == last / 64 ? last % 64 : 63);
			while (dirty != 0) {
				const uint64_t index = word * 64 + static_cast<uint64_t>(std::countr_zero(dirty));
				dirty &= dirty - 1;
				const uint64_t region_begin = index * TRACKER_REGION_SIZE;
				const uint64_t begin        = std::max(vaddr, region_begin);
				const uint64_t finish       = std::min(end, region_begin + TRACKER_REGION_SIZE);
				func(m_regions[index].load(std::memory_order_acquire), begin - region_begin,
				     finish - begin);
			}
		}
	}

	static void    ValidateRange(uint64_t vaddr, uint64_t size);
	RegionManager* GetOrCreateRegion(uint64_t index);

	std::unique_ptr<std::atomic<RegionManager*>[]> m_regions;
	// One bit per region: the region exists / its CPU summary is set (RegionManager::StoreSummary).
	std::unique_ptr<std::atomic<uint64_t>[]> m_present_regions;
	std::unique_ptr<std::atomic<uint64_t>[]> m_cpu_dirty_regions;
	// One bit per region: pages became CPU-dirty since the BDA walk last covered it.
	std::unique_ptr<std::atomic<uint64_t>[]> m_cpu_touched_regions;
	std::vector<std::unique_ptr<RegionManager>>    m_region_storage;
	std::mutex                                     m_region_mutex;
	PageManager&                                   m_page_manager;
};

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_MEMORYTRACKER_H_
