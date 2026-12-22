#include "graphics/host_gpu/renderer/cache/gpuResourceManager.h"
#include "local/parpadeo-causa.h"
#include "live-census.h"
#include "write-guard.h"
#include "live-counters.h"
#include "mode-toggle.h"
#include "async-upload.h"
#include "graphics/host_gpu/bdaDirtyRegions.h"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <unordered_set>
#include <utility>
#include <x86intrin.h>

#include "common/assert.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "kernel/memory.h"
#include "loader/demonsSoulsPageFree.h"
#include "speculation-state.h"
#include "fresh-memory.h"
#include "texture-offload.h"
#include "textura-final.h" // (textura-final)
#include "weave.h"

extern "C" {
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_bda_dirty_regions_mode {1};
// 1: watchers removed while memory is released skip the host protection change there
// (PageManager::SetUnmappingRange); a write fault on a page nothing watches unprotects it.
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_unmap_protect_skip_mode {1};
}

namespace Libs::Graphics {

namespace {

// While the weave is enabled (from the start-up gates on): the latest WeaveLogEntries maps and unmaps with their
// mapping epochs, kept here rather than in the manager (there is one, the render context's). Written by MapOnGpuThread
// (under m_mapped_ranges_mutex) and UnmapOnGpuThread, read by MappedSinceLogged and UnmappedSinceLogged, all on the
// GPU thread.
struct WeaveLogEntry {
	uint64_t epoch = 0, vaddr = 0, size = 0;
};
constexpr uint64_t                         WeaveLogEntries = 256;
std::array<WeaveLogEntry, WeaveLogEntries> g_weave_map_log {};
uint64_t                                   g_weave_map_logged = 0;
std::array<WeaveLogEntry, WeaveLogEntries> g_weave_unmap_log {};
uint64_t                                   g_weave_unmap_logged = 0;

} // namespace

GpuResourceManager::GpuResourceManager(GraphicContext& graphics, CommandScheduler& scheduler)
    : m_scheduler(scheduler), m_buffer_cache(graphics, scheduler, m_page_manager, m_texture_cache, this),
      m_texture_cache(graphics, scheduler, m_page_manager, m_buffer_cache) {}

GpuResourceManager::~GpuResourceManager() = default;

void GpuResourceManager::BeginAliasWrite() noexcept {
	{
		const auto old = m_preparation_alias_epoch.fetch_add((uint64_t{1} << 32u) + 1u,
		    std::memory_order_acq_rel);
		EXIT_IF(uint32_t(old >> 32u) == UINT32_MAX || uint32_t(old) == UINT32_MAX);
	}
}

void GpuResourceManager::EndAliasWrite() noexcept {
	{
		const auto old = m_preparation_alias_epoch.fetch_sub(1u, std::memory_order_release);
		EXIT_IF(uint32_t(old) == 0);
	}
}

uint64_t GpuResourceManager::PreparationAliasEpoch() const noexcept {
	const auto value = m_preparation_alias_epoch.load(std::memory_order_acquire);
	return uint32_t(value) == 0 ? value : 0;
}

bool GpuResourceManager::TryInvalidateCpuWriteWindow(uint64_t fault) {
	// A small window amortizes faults from sequential CPU writes. Expanding a
	// fault is allowed only for mapped, unaliased pages with no GPU/image owner.
	constexpr uint64_t window_size  = 4 * TRACKER_PAGE_SIZE;
	constexpr uint64_t stream_size  = 16 * TRACKER_PAGE_SIZE;
	const auto         window_begin = fault & ~(window_size - 1);
	// The window after the one this thread's last window fault ended in, within 2 ms (~6.4M TSC ticks at 3.2 GHz): a
	// stream, whose next 64 KiB goes at once (the next fault in it is the window after that). (1-1 route, 120 cap, A-B-A
	// over 29 points: window faults -13.6%, fps +0.7%, 1% low +3.8%, p99 -4.1%; uploads +9%, on the upload worker.)
	thread_local uint64_t last_end = 0, last_tsc = 0;
	const uint64_t        now      = __rdtsc();
	const bool            stream   = window_begin == last_end && now - last_tsc < 6'400'000;
	if (stream && TryInvalidateCpuWriteWindow(fault, window_begin, stream_size)) {
		last_end = window_begin + stream_size;
		last_tsc = now;
		return true;
	}
	if (!TryInvalidateCpuWriteWindow(fault, window_begin, window_size)) return false;
	last_end = window_begin + window_size;
	last_tsc = now;
	return true;
}

bool GpuResourceManager::TryInvalidateCpuWriteWindow(uint64_t fault, uint64_t window_begin, uint64_t window_size) {
	GuestRange selected {};
	uint64_t   mapping_epoch;
	{
		std::shared_lock mapped_lock(m_mapped_ranges_mutex);
		mapping_epoch = m_mapping_epoch;
		m_mapped_ranges.ForEachIntersection(window_begin, window_size, [&](RangeSet::Range range) {
			if (fault >= range.address && fault - range.address < range.size) {
				const auto begin =
				    (range.address + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
				const auto end = (range.address + range.size) & ~(TRACKER_PAGE_SIZE - 1);
				if (begin < end) selected = {begin, end - begin};
			}
		});
	}
	if (selected.size <= TRACKER_PAGE_SIZE || fault < selected.address ||
	    fault - selected.address >= selected.size ||
	    !LibKernel::Memory::IsUniqueGuestBackingRange(selected.address, selected.size))
		return false;
	// Kernel backing queries must not run while holding the resource-map lock.
	std::shared_lock mapped_lock(m_mapped_ranges_mutex);
	if (mapping_epoch != m_mapping_epoch ||
	    !m_mapped_ranges.Contains(selected.address, selected.size))
		return false;
	return m_buffer_cache.TryInvalidateCpuWriteWindow(fault, selected.address, selected.size);
}

bool GpuResourceManager::HandleFault(PageFaultAccess access, uint64_t fault_vaddr) noexcept {
	// The host reports the faulting byte, not the instruction's access width. Both caches
	// resolve its page; guessing a width can cross the end of a valid guest mapping.
	constexpr uint64_t fault_size = 1;
	if (!IsMapped(fault_vaddr, fault_size)) {
		return false;
	}
	if (access == PageFaultAccess::Write) {
		// A never-written granule's first write (fresh memory): unwatched, done unless another watcher holds the page.
		if (FreshFirstWrite(fault_vaddr)) {
			uint64_t first = 0, end = 0;
			if (!m_page_manager.WatchedSpan(fault_vaddr & ~(TRACKER_PAGE_SIZE - 1), TRACKER_PAGE_SIZE, &first, &end))
				return true;
		}
		// (A write to a watched page of a view a partial unmap is mapping again: unseen while such a view came back
		// writable.)
		const bool in_remap = LibKernel::Memory::InRemapWindow(fault_vaddr);
		if (TryInvalidateCpuWriteWindow(fault_vaddr)) {
			LiveCounters::Add(LiveCounters::WindowFault);
			if (in_remap) LiveCounters::Add(LiveCounters::RemapWindowWrites);
			return true;
		}
		LiveCounters::Add(LiveCounters::WriteFault);
		// No watcher holds the page, so no cache expects this fault: the protection outlived its
		// watchers and would fault forever. It gets the guest's own protection back.
		if (m_page_manager.RestoreIfUnwatched(fault_vaddr)) {
			LiveCounters::Add(LiveCounters::StaleProtectRepairs);
			return true;
		}
		if (in_remap) LiveCounters::Add(LiveCounters::RemapWindowWrites);
		m_buffer_cache.InvalidateMemory(fault_vaddr, fault_size);
		m_texture_cache.InvalidateMemory(fault_vaddr, fault_size);
	} else {
		LiveCounters::Add(LiveCounters::ReadFault);
		if (LiveCensus::g_render) LiveCounters::Add(LiveCounters::RenderReadFaults);
		// A speculative translation's thread read GPU-written memory: the readback is the normal path's (the
		// scheduler's own command buffers and ticks), as the translation in order would make it there.
		struct NormalPath {
			Spec::State*                state    = std::exchange(Spec::t_state, nullptr);
			CommandScheduler::Recorder* recorder = CommandScheduler::ThreadRecorder();
			NormalPath() { CommandScheduler::SetThreadRecorder(nullptr); }
			~NormalPath() {
				Spec::t_state = state;
				CommandScheduler::SetThreadRecorder(recorder);
			}
		} normal_path;
		m_buffer_cache.ReadMemory(fault_vaddr, fault_size);
	}
	return true;
}

bool GpuResourceManager::InvalidateMemory(uint64_t vaddr, uint64_t size) {
	if (!IsMapped(vaddr, size)) {
		return false;
	}
	TextureOffload::OnHostAccess(vaddr, size, false, false);
	TexturaFinal::Terminar(vaddr, size, TexturaFinal::Causa::Host); // (textura-final: el emulador va a escribir ahi)
	FreshOverwrite(vaddr, size); // (a host write follows: its pages are writable, its granules written)
	m_buffer_cache.InvalidateMemory(vaddr, size);
	m_texture_cache.InvalidateMemory(vaddr, size);
	return true;
}

bool GpuResourceManager::InvalidateImages(uint64_t vaddr, uint64_t size) {
	if (!IsMapped(vaddr, size)) return false;
	TextureOffload::OnHostAccess(vaddr, size, false, true); // (its caller writes all of it: CompareMove)
	TexturaFinal::Terminar(vaddr, size, TexturaFinal::Causa::Host);
	m_texture_cache.InvalidateMemory(vaddr, size);
	return true;
}

bool GpuResourceManager::InvalidateMemoryForWrite(uint64_t vaddr, uint64_t size) {
	if (!IsMapped(vaddr, size)) {
		return false;
	}
	TextureOffload::OnHostAccess(vaddr, size, false, true); // (it writes all of it)
	TexturaFinal::Terminar(vaddr, size, TexturaFinal::Causa::Host);
	FreshOverwrite(vaddr, size);
	m_buffer_cache.InvalidateMemoryForWrite(vaddr, size);
	m_texture_cache.InvalidateMemory(vaddr, size);
	return true;
}

void GpuResourceManager::MappedRanges(uint64_t vaddr, uint64_t size, RangeSet& out) const {
	std::shared_lock lock(m_mapped_ranges_mutex);
	m_mapped_ranges.ForEachIntersection(vaddr, size, [&](RangeSet::Range range) { out.Add(range.address, range.size); });
}

bool GpuResourceManager::IsMapped(uint64_t vaddr, uint64_t size) const noexcept {
	if (!GuestRange {vaddr, size}.Valid()) {
		return false;
	}
	std::shared_lock lock(m_mapped_ranges_mutex);
	return m_mapped_ranges.Contains(vaddr, size);
}

void GpuResourceManager::MapMemory(uint64_t vaddr, uint64_t size) {
	const auto map = [this, vaddr, size] { MapOnGpuThread(vaddr, size); };
	if (m_gpu) {
		// A pending readback writes its backing when it finishes, which a new mapping aliasing
		// mapped memory would show; memory nothing else maps has no readback pending.
		const bool aliased = !LibKernel::Memory::IsUniqueGuestBackingRange(vaddr, size);
		m_gpu->SendCommandSync([this, map, aliased] {
			if (aliased) m_buffer_cache.DrainGuestReadback();
			map();
		});
	} else {
		map();
	}
}

void GpuResourceManager::MapOnGpuThread(uint64_t vaddr, uint64_t size) {
	m_texture_cache.MapMemory(vaddr, size);
	{
		std::lock_guard lock(m_mapped_ranges_mutex);
		m_mapped_ranges.Add(vaddr, size);
		++m_mapping_epoch;
		// (While the weave is enabled, the map by its epoch, the one just raised under this lock: MappingMovedSince.)
		if (Weave::Enabled()) {
			const auto epoch                                        = m_mapping_epoch.load(std::memory_order_relaxed);
			g_weave_map_log[g_weave_map_logged++ % WeaveLogEntries] = {epoch, vaddr, size};
		}
		if (size != 0 && m_buffer_cache.IsRegionRegistered(vaddr, size)) NoteBdaSpan(vaddr, size);
	}
	FreshWatch(vaddr, size);
}

// batch_map_syncs (kernel/memory.cpp KernelBatchMap2): a guest batch's ranges mapped on the GPU thread in
// one command (each as MapMemory does, in order), not a command a range.
void GpuResourceManager::MapMemoryBatch(const std::vector<std::pair<uint64_t, uint64_t>>& ranges) {
	if (ranges.empty()) return;
	bool aliased = false;
	for (const auto& [vaddr, size]: ranges) aliased |= !LibKernel::Memory::IsUniqueGuestBackingRange(vaddr, size);
	const auto map = [this, &ranges, aliased] {
		if (aliased) m_buffer_cache.DrainGuestReadback();
		for (const auto& [vaddr, size]: ranges) MapOnGpuThread(vaddr, size);
	};
	if (m_gpu) m_gpu->SendCommandSync(map);
	else map();
}

// batch_map_syncs: a guest batch's ranges unmapped on the GPU thread in one command (each as UnmapMemory does, not
// releasing: the host protection is the trackers' until the guest's own unmap or map changes it).
void GpuResourceManager::UnmapMemoryBatch(const std::vector<std::pair<uint64_t, uint64_t>>& ranges, bool releasing) {
	if (ranges.empty()) return;
	if (CommandScheduler::InDeferredOperation()) {
		EXIT("unsupported memory unmap from an asynchronous GPU completion (batch of %zu)\n", ranges.size());
	}
	for (const auto& [vaddr, size]: ranges) TextureOffload::OnHostAccess(vaddr, size, true, false);
	for (const auto& [vaddr, size]: ranges) TexturaFinal::Terminar(vaddr, size, TexturaFinal::Causa::Desmapeado);
	const auto unmap = [this, &ranges, releasing] {
		for (const auto& [vaddr, size]: ranges) UnmapOnGpuThread(vaddr, size, releasing);
	};
	if (m_gpu == nullptr) unmap();
	else m_gpu->SendCommandSync(unmap);
}

void GpuResourceManager::UnmapMemory(uint64_t vaddr, uint64_t size, bool releasing) {
	if (CommandScheduler::InDeferredOperation()) {
		EXIT("unsupported memory unmap from an asynchronous GPU completion, "
		     "addr=0x%016" PRIx64 " size=0x%016" PRIx64 "\n",
		     vaddr, size);
	}
	TextureOffload::OnHostAccess(vaddr, size, true, false);
	TexturaFinal::Terminar(vaddr, size, TexturaFinal::Causa::Desmapeado); // (textura-final: antes de que se desmapee)
	const auto unmap = [this, vaddr, size, releasing] { UnmapOnGpuThread(vaddr, size, releasing); };
	if (m_gpu == nullptr) {
		unmap();
		return;
	}
	m_gpu->SendCommandSync(unmap);
}

void GpuResourceManager::UnmapOnGpuThread(uint64_t vaddr, uint64_t size, bool releasing) {
	// Released memory loses its host protection with the mapping: the watchers removed
	// below need not restore it page run by page run first.
	struct UnmappingRange {
		explicit UnmappingRange(uint64_t begin, uint64_t end) { PageManager::SetUnmappingRange(begin, end); }
		~UnmappingRange() { PageManager::SetUnmappingRange(0, 0); }
	};
	std::optional<UnmappingRange> unmapping;
	if (releasing && kyty_local_unmap_protect_skip_mode.load(std::memory_order_relaxed) != 0) {
		unmapping.emplace(vaddr, vaddr + size);
	}
	// Readbacks write guest memory when they finish: the ones into the range finish first
	// (the others do not touch it).
	m_buffer_cache.DrainGuestReadback(vaddr, size);
	// Pending upload jobs on the range read its backing (or change its protection): they finish before
	// it changes owner. Jobs elsewhere keep running.
	AsyncUpload::DrainRange(vaddr, size);
	// Guards of pending guest writes on the range (KYTY_WRITE_GUARD) dropped: a lift after the unmap would protect
	// whatever is mapped there next (its lift job then finds none).
	WriteGuard::Drop(vaddr, size);
	// The GPU only works on the caches' own buffers and images, which are freed after the
	// work in flight completes (deferred operations), so the unmap need not wait for the GPU
	// (it used to finish all of it: up to a frame of GPU work, for every guest unmap). What
	// writes guest memory after the GPU are the readbacks drained above and GPU-written
	// images' downloads, which complete on the priority thread: wait for those over the range.
	// (Deferred fault-buffer processing skips ranges no longer mapped.)
	const auto download_tick = m_scheduler.Active() ? m_texture_cache.PendingDownloadTick(vaddr, size) : 0;
	if (download_tick != 0) {
		const auto start = std::chrono::steady_clock::now();
		if (!m_scheduler.IsFree(download_tick)) m_scheduler.Wait(download_tick);
		m_scheduler.WaitPriorityOperations(download_tick);
		LiveCounters::Add(LiveCounters::UnmapFinishes);
		LiveCounters::Add(LiveCounters::UnmapFinishUs,
		                  static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
		                                            std::chrono::steady_clock::now() - start)
		                                            .count()));
	}
	FreshUnwatch(vaddr, size, !releasing);
	const bool registered = size != 0 && m_buffer_cache.IsRegionRegistered(vaddr, size);
	m_buffer_cache.InvalidateMemory(vaddr, size);
	if (registered) {
		m_buffer_cache.DeleteUnmappedBuffers(vaddr, size);
		m_buffer_cache.SplitUnmappedBuffers(vaddr, size);
	}
	m_texture_cache.UnmapMemory(vaddr, size);
	std::lock_guard lock(m_mapped_ranges_mutex);
	m_mapped_ranges.Subtract(vaddr, size);
	const auto epoch = ++m_mapping_epoch;
	if (registered) NoteBdaSpan(vaddr, size);
	if (size == 0) return;
	m_unmap_latest = epoch;
	// (While the weave is enabled, the unmap by its epoch: UnmappedSinceLogged.)
	if (Weave::Enabled()) g_weave_unmap_log[g_weave_unmap_logged++ % WeaveLogEntries] = {epoch, vaddr, size};
	{ // (spec_unmap_list, under KYTY_SPECULATE=4: the unmap in the log, rounded out to granules, the granule walk's grain;
	  // otherwise nothing logged and the log marked incomplete up to here, so a list after a flip to mode 4 answers only
	  // what it saw)
		if (kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4) {
			constexpr uint64_t granule = uint64_t {1} << UnmapGranuleBits;
			m_unmap_log.push_back({epoch, vaddr & ~(granule - 1), (vaddr + size + granule - 1) & ~(granule - 1)});
			while (m_unmap_log.size() > 65536) m_unmap_log_dropped = m_unmap_log.front().epoch, m_unmap_log.pop_front();
		} else {
			m_unmap_log_dropped = epoch;
		}
	}
	constexpr uint64_t leaf_mask = (uint64_t {1} << UnmapLeafBits) - 1;
	for (uint64_t g = vaddr >> UnmapGranuleBits, last = (vaddr + size - 1) >> UnmapGranuleBits; g <= last; ++g) {
		auto& leaf = m_unmap_epochs[g >> UnmapLeafBits];
		if (!leaf) leaf = std::make_unique<uint64_t[]>(leaf_mask + 1);
		leaf[g & leaf_mask] = epoch;
	}
}

void GpuResourceManager::PostLevelUploadAhead(uint64_t vaddr, uint64_t size) {
	if (m_gpu == nullptr || !GuestRange {vaddr, size}.Valid()) return;
	(void)m_gpu->TrySendCommand([this, vaddr, size] {
		RenderLockGuard lock(m_gpu->Renderer().GetMutex()); // (as the draw path's)
		if (!IsMapped(vaddr, size)) return; // (unmapped meanwhile)
		m_texture_cache.UploadLevelAhead(vaddr, size);
	});
}

// What the engine-free hook did, reported every 30 s it happened (the GPU thread's own counts: all of its time at the frees,
// a freed block's read back there included when nothing went; and its time on the freed ranges left pending, while it had
// nothing else to do).
namespace {
struct FreedReport {
	BufferCache::FreeBlockSplits          splits;
	uint64_t                              blocks = 0, bytes = 0, let_go = 0, ns = 0, max_ns = 0, idle_ns = 0, idle_max_ns = 0;
	std::chrono::steady_clock::time_point next {};
};
FreedReport& Freed() {
	static FreedReport report;
	return report;
}
uint64_t NsSince(std::chrono::steady_clock::time_point start) {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start).count());
}
} // namespace

void GpuResourceManager::FreedByGame(uint64_t vaddr, uint64_t size) {
	static const uint32_t mode = [] {
		const char* value = std::getenv("KYTY_ENGINE_FREE_BUFFERS");
		return value != nullptr && (value[0] == '0' || value[0] == '2') ? static_cast<uint32_t>(value[0] - '0') : 1u;
	}();
	if (mode == 0 || m_gpu == nullptr || !GuestRange {vaddr, size}.Valid()) return;
	(void)m_gpu->TrySendCommand([this, vaddr, size] {
		// (Unmapped meanwhile: UnmapMemory dealt with its buffers.)
		if (!IsMapped(vaddr, size)) return;
		const auto start  = std::chrono::steady_clock::now();
		auto&      report = Freed();
		if (report.next == std::chrono::steady_clock::time_point {}) report.next = start + std::chrono::seconds(30);
		const auto lists   = report.splits.lists;
		const auto pending = m_buffer_cache.FreedReadbackPendingCount();
		const auto freed = m_buffer_cache.DropFreedRange(vaddr, size, mode != 2, &Loader::DemonsSoulsPageFree::FreeBlocksIn,
		                                                 &report.splits);
		const auto took = NsSince(start);
		report.ns += took;
		report.max_ns = std::max(report.max_ns, took);
		if (freed != 0 || m_buffer_cache.FreedReadbackPendingCount() > pending) {
			report.blocks++;
			report.bytes += size;
			report.let_go += freed;
		}
		if ((freed == 0 && report.splits.lists == lists && m_buffer_cache.FreedReadbackPendingCount() <= pending) ||
		    start < report.next)
			return;
		const auto counts = m_buffer_cache.TakeFreedReadbackCounts();
		std::printf("Engine frees: %llu freed blocks (%.0f MiB) had buffers over them: %.0f MiB of buffers let go (%.0f MiB cut off "
		            "buffers over other free blocks too, the allocator's lists read %llu times), %.1f ms on the GPU thread (at most "
		            "%.2f ms a block); BDA reads of unbuffered pages so far %llu (KYTY_ENGINE_FREE_BUFFERS); read back later %llu "
		            "(%.1f MiB; %llu at the free), %llu done in %.1f ms of the idle GPU thread (at most %.2f ms), %llu kept "
		            "(written again), %.2f MiB not written back (written since), %.2f MiB written back, %.2f MiB refused "
		            "(CPU-owned since the free), %.2f MiB written back already (an older freed range's)\n",
		            static_cast<unsigned long long>(report.blocks), static_cast<double>(report.bytes) / 1048576.0,
		            static_cast<double>(report.let_go) / 1048576.0, static_cast<double>(report.splits.cut) / 1048576.0,
		            static_cast<unsigned long long>(report.splits.lists), static_cast<double>(report.ns) / 1e6,
		            static_cast<double>(report.max_ns) / 1e6,
		            static_cast<unsigned long long>(LiveCounters::Value(LiveCounters::BdaFaultPages)),
		            static_cast<unsigned long long>(counts.pending), static_cast<double>(counts.pending_bytes) / 1048576.0,
		            static_cast<unsigned long long>(counts.at_free), static_cast<unsigned long long>(counts.serviced),
		            static_cast<double>(report.idle_ns) / 1e6, static_cast<double>(report.idle_max_ns) / 1e6,
		            static_cast<unsigned long long>(counts.kept), static_cast<double>(counts.stale_bytes) / 1048576.0,
		            static_cast<double>(counts.written_bytes) / 1048576.0, static_cast<double>(counts.refused_bytes) / 1048576.0,
		            static_cast<double>(counts.older_bytes) / 1048576.0);
		std::fflush(stdout);
		const auto next = start + std::chrono::seconds(30);
		report          = {};
		report.next     = next;
	});
}

void GpuResourceManager::ServiceFreedReadback() {
	const auto start  = std::chrono::steady_clock::now();
	auto&      report = Freed();
	uint64_t   let_go = 0;
	if (!m_buffer_cache.ServiceFreedReadback(&Loader::DemonsSoulsPageFree::FreeBlocksIn, &report.splits, &let_go)) return;
	const auto took = NsSince(start);
	report.idle_ns += took;
	report.idle_max_ns = std::max(report.idle_max_ns, took);
	report.let_go += let_go;
}

thread_local bool t_unmap_list_site = false; // (spec_unmap_list: set while the commit's Changed runs)

bool GpuResourceManager::UnmappedSince(uint64_t epoch, uint64_t vaddr, uint64_t size) const noexcept {
	// (Nothing unmapped since: mostly so. Else each leaf the range spans looked up once.)
	if (size == 0 || m_unmap_latest <= epoch) return false;
	const auto by_granule = [&] {
		constexpr uint64_t leaf_mask = (uint64_t {1} << UnmapLeafBits) - 1;
		for (uint64_t g = vaddr >> UnmapGranuleBits, last = (vaddr + size - 1) >> UnmapGranuleBits; g <= last;) {
			const auto stop = std::min(last, g | leaf_mask);
			if (const auto leaf = m_unmap_epochs.find(g >> UnmapLeafBits); leaf != m_unmap_epochs.end()) {
				const auto* epochs = leaf->second.get();
				for (auto i = g & leaf_mask; i <= (stop & leaf_mask); ++i)
					if (epochs[i] > epoch) return true;
			}
			g = stop + 1;
		}
		return false;
	};
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 && t_unmap_list_site) { // (the global first: mode 0 reads no thread-local)
		if (const int answer = UnmappedSinceByList(epoch, vaddr, size); answer >= 0) return answer != 0;
	}
	return by_granule();
}

int GpuResourceManager::UnmappedSinceByList(uint64_t epoch, uint64_t vaddr, uint64_t size) const noexcept {
	if (epoch < m_unmap_log_dropped) return -1; // (an unmap after `epoch` may be gone from the log)
	if (m_unmap_list_since != epoch || m_unmap_list_latest != m_unmap_latest) {
		m_unmap_list_since  = epoch;
		m_unmap_list_latest = m_unmap_latest;
		m_unmap_list.clear();
		// (The log is in epoch order: the entries after `epoch` are its tail.)
		auto first = std::upper_bound(m_unmap_log.begin(), m_unmap_log.end(), epoch,
		                              [](uint64_t e, const UnmapLogEntry& entry) { return e < entry.epoch; });
		m_unmap_list_ok = static_cast<size_t>(m_unmap_log.end() - first) <= 8192;
		if (m_unmap_list_ok) {
			for (auto it = first; it != m_unmap_log.end(); ++it) m_unmap_list.emplace_back(it->begin, it->end);
			std::sort(m_unmap_list.begin(), m_unmap_list.end());
			size_t out = 0;
			for (size_t i = 0; i < m_unmap_list.size(); ++i) {
				if (out != 0 && m_unmap_list[i].first <= m_unmap_list[out - 1].second)
					m_unmap_list[out - 1].second = std::max(m_unmap_list[out - 1].second, m_unmap_list[i].second);
				else
					m_unmap_list[out++] = m_unmap_list[i];
			}
			m_unmap_list.resize(out);
		}
	}
	if (!m_unmap_list_ok) return -1;
	if (m_unmap_list.empty()) return 0;
	// (The range rounded out to granules, as the granule walk reads it.)
	constexpr uint64_t granule = uint64_t {1} << UnmapGranuleBits;
	const uint64_t     begin = vaddr & ~(granule - 1), end = (vaddr + size + granule - 1) & ~(granule - 1);
	if (end <= m_unmap_list.front().first || begin >= m_unmap_list.back().second) return 0;
	// The first merged range ending after `begin`: over the range when it starts before `end`.
	const auto it = std::upper_bound(m_unmap_list.begin(), m_unmap_list.end(), begin,
	                                 [](uint64_t b, const std::pair<uint64_t, uint64_t>& r) { return b < r.second; });
	return it != m_unmap_list.end() && it->first < end ? 1 : 0;
}

// The weave's open over a parcel's pages in one call: the unmap epochs' granules of every range (as UnmappedSince reads
// them, a leaf looked up once while the ranges ascend through it), then each map since, newest first, matched by a
// binary search of the ranges. A map within a granule of a range counts too: a map beside one may extend a clamp.
bool GpuResourceManager::MappingMovedSince(uint64_t                                       epoch,
                                           std::span<const std::pair<uint64_t, uint64_t>> sorted) const noexcept {
	if (std::none_of(sorted.begin(), sorted.end(), [](const auto& range) { return range.second > range.first; }))
		return false;
	if (m_unmap_latest > epoch) {
		constexpr uint64_t leaf_mask = (uint64_t {1} << UnmapLeafBits) - 1;
		uint64_t           leaf_key  = ~uint64_t {0};
		const uint64_t*    epochs    = nullptr;
		for (const auto& [begin, end]: sorted) {
			if (end <= begin) continue;
			for (uint64_t g = begin >> UnmapGranuleBits, last = (end - 1) >> UnmapGranuleBits; g <= last;) {
				const auto stop = std::min(last, g | leaf_mask);
				if (const auto key = g >> UnmapLeafBits; key != leaf_key) {
					leaf_key        = key;
					const auto leaf = m_unmap_epochs.find(key);
					epochs          = leaf != m_unmap_epochs.end() ? leaf->second.get() : nullptr;
				}
				if (epochs != nullptr)
					for (auto i = g & leaf_mask; i <= (stop & leaf_mask); ++i)
						if (epochs[i] > epoch) return true;
				g = stop + 1;
			}
		}
	}
	return MappedSinceLogged(epoch, sorted);
}

bool GpuResourceManager::MappedSinceLogged(uint64_t                                       epoch,
                                           std::span<const std::pair<uint64_t, uint64_t>> sorted) const noexcept {
	constexpr uint64_t     pad = uint64_t {1} << UnmapGranuleBits;
	const std::shared_lock lock(m_mapped_ranges_mutex); // (the map log's writer holds it: MapOnGpuThread)
	for (uint64_t i = g_weave_map_logged; i != 0; --i) {
		if (g_weave_map_logged - i >= WeaveLogEntries) return true; // (it turned over: not every map since is in it)
		const auto& entry = g_weave_map_log[(i - 1) % WeaveLogEntries];
		if (entry.epoch <= epoch) return false;
		// (The first range ending past the map's start less the pad; then on while one begins before its end and pad.)
		auto range = std::partition_point(sorted.begin(), sorted.end(),
		                                  [&](const auto& r) { return r.second + pad <= entry.vaddr; });
		for (; range != sorted.end() && range->first < entry.vaddr + entry.size + pad; ++range)
			if (range->second > range->first) return true;
	}
	// (Every map is logged from the weave's start-up gates on, and a caller's epoch was read after them.)
	return false;
}

int GpuResourceManager::UnmappedSinceLogged(uint64_t epoch, uint64_t vaddr, uint64_t size) const noexcept {
	if (size == 0 || m_unmap_latest <= epoch) return 0;
	const uint64_t first = vaddr >> UnmapGranuleBits, last = (vaddr + size - 1) >> UnmapGranuleBits;
	for (uint64_t i = g_weave_unmap_logged; i != 0; --i) {
		if (g_weave_unmap_logged - i >= WeaveLogEntries) return 2; // (it turned over: not every unmap since is in it)
		const auto& entry = g_weave_unmap_log[(i - 1) % WeaveLogEntries];
		if (entry.epoch <= epoch) return 0;
		if ((entry.vaddr >> UnmapGranuleBits) <= last && first <= ((entry.vaddr + entry.size - 1) >> UnmapGranuleBits))
			return 1;
	}
	return 2; // (no entry as old as `epoch`: UnmappedSince's walk answers)
}

// KYTY_BDA_SPAN_CAP (live bda_span_cap; -1, the default: 4096 under KYTY_SPECULATE=4, else 0; 0: 256 as before; N: N): the
// registration spans one refresh takes incrementally; past them it rebuilds the requests over the whole address space
// (a commit's batch of registrations in an area's first frame passed 64 / 256 and paid the full rebuild, ~1 ms).
static size_t BdaSpanCap() {
	static auto& span_cap = LiveSwitch::Find("bda_span_cap", -1);
	const auto   cap      = span_cap.load(std::memory_order_relaxed);
	if (cap >= 0) return cap > 0 ? static_cast<size_t>(cap) : 256u;
	return kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 ? 4096u : 256u;
}

void GpuResourceManager::NoteBdaSpan(uint64_t vaddr, uint64_t size) {
	if (m_bda_spans.size() < BdaSpanCap()) {
		m_bda_spans.push_back({vaddr, size});
	} else {
		m_bda_rebuild = true;
	}
}

void GpuResourceManager::RefreshBdaRanges() {
	if (!m_buffer_cache.TakeRegistrationSpans(m_bda_spans) || m_bda_spans.size() > BdaSpanCap()) m_bda_rebuild = true;
	if (!m_bda_rebuild && m_bda_spans.empty()) return;
	LiveCounters::Add(LiveCounters::BdaRebuilds);
	// The tracker regions to collect again, as merged [begin, end) windows (requests lie in one region each).
	std::vector<std::pair<uint64_t, uint64_t>> windows;
	if (m_bda_rebuild) {
		windows.emplace_back(0, UINT64_MAX);
	} else {
		std::ranges::sort(m_bda_spans, {}, &GuestRange::address);
		for (const auto& span : m_bda_spans) {
			const auto begin = span.address / TRACKER_REGION_SIZE * TRACKER_REGION_SIZE;
			const auto end   = (span.End() + TRACKER_REGION_SIZE - 1) / TRACKER_REGION_SIZE * TRACKER_REGION_SIZE;
			if (!windows.empty() && begin <= windows.back().second) {
				windows.back().second = std::max(windows.back().second, end);
			} else {
				windows.emplace_back(begin, end);
			}
		}
	}
	m_bda_spans.clear();
	m_bda_rebuild = false;
	std::vector<RangeSet::Range> ranges;
	for (const auto& [window_begin, window_end] : windows) {
		m_buffer_cache.CollectMappedRegisteredRanges(m_mapped_ranges, window_begin, window_end, ranges);
		auto& fresh = m_fresh_bda_region_requests;
		fresh.clear();
		for (const auto& range : ranges) {
			const auto end = range.address + range.size;
			for (auto start = range.address; start < end;) {
				const auto finish = std::min(end, (start / TRACKER_REGION_SIZE + 1) * TRACKER_REGION_SIZE);
				fresh.push_back({start, finish - start});
				start = finish;
			}
		}
		// An unchanged request keeps its proof: SynchronizeRegionRequest checks it against its region's CPU and
		// registration epochs (an unmap marks the range CPU-dirty, which moves the CPU epoch).
		const auto before = [](const BufferCache::SyncRegionRequest& request, uint64_t address) {
			return request.address < address;
		};
		const auto first = std::lower_bound(m_bda_region_requests.begin(), m_bda_region_requests.end(), window_begin, before);
		const auto last  = std::lower_bound(first, m_bda_region_requests.end(), window_end, before);
		auto       old   = first;
		for (auto& request : fresh) {
			while (old != last && old->address < request.address) ++old;
			if (old != last && old->address == request.address && old->size == request.size) {
				request = *old;
			} else if (request.address / TRACKER_REGION_SIZE < BdaDirtyRegions::Regions) {
				// A new request starts unproven.
				BdaDirtyRegions::Mark(request.address / TRACKER_REGION_SIZE);
			}
		}
		m_bda_region_requests.insert(m_bda_region_requests.erase(first, last), fresh.begin(), fresh.end());
	}
}

bool GpuResourceManager::PrepareBdaReadRanges(std::span<const GuestRange> ranges) {
	if (ranges.empty() || ranges.size() > 128 ||
	    std::ranges::any_of(ranges, [](const auto& range) { return !range.Valid(); })) return false;
	if (auto* spec = Spec::Current()) {
		// Prepared when it is committed (and its guest memory writes made after its work).
		if (std::ranges::any_of(ranges, [&](const auto& range) { return spec->open_journal_set.Intersects(range.address, range.size); }))
			Spec::Refuse("memory the processor writes");
		for (const auto& range: ranges) spec->NoteBda(range); // (KYTY_SPECULATE=4: a repeat in its segment not again)
		return true;
	}
	// (Before the lock: making buffers asks for it.)
	// KYTY_SPECULATE=4: a range whose head pages this thread found all held by registered buffers at the registration
	// epoch that still stands is not walked again (EnsureBdaReadableMemo): EnsureBdaReadable acts only on pages no buffer
	// holds, and a page's owner changes only in BufferCache::ChangeRegister, which moves the epoch (the page table's one
	// writer). The dirty-region syncs below run as before.
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4) [[unlikely]]
		EnsureBdaReadableMemo(ranges);
	else
		m_buffer_cache.EnsureBdaReadable(ranges);
	std::shared_lock lock(m_mapped_ranges_mutex);
	RefreshBdaRanges();
	LiveCounters::Add(LiveCounters::BdaRangeCalls);
	LiveCounters::Add(LiveCounters::BdaRanges, ranges.size());
	for (const auto range : ranges) LiveCounters::Add(LiveCounters::BdaRangeMiB, range.size >> 20u);
	// KYTY_HOT_CONSTANTS (live hot_constants; src/local/hot-constants.h): the ranges' heads banned from the hot pages, and
	// the syncs below leave hot pages dirty (value 1) or count them (2).
	const bool hot = m_buffer_cache.HotOpen(ranges);
	if (kyty_local_bda_dirty_regions_mode.load(std::memory_order_relaxed) != 0) {
		// KYTY_BDA_DIRTY_REGIONS: only regions whose bit is set can hold a stale request.
		for (const auto range : ranges) SynchronizeDirtyBdaRegions(range);
		if (hot) m_buffer_cache.HotClose();
		m_fault_process_pending = true;
		m_bda_used              = true;
		return true;
	}
	for (const auto range : ranges) {
		auto it = std::lower_bound(m_bda_region_requests.begin(), m_bda_region_requests.end(), range.address,
		    [](const auto& request, uint64_t begin) { return request.address + request.size <= begin; });
		for (; it != m_bda_region_requests.end() && it->address < range.End(); ++it)
			m_buffer_cache.SynchronizeRegionRequest(*it);
	}
	if (hot) m_buffer_cache.HotClose();
	m_fault_process_pending = true;
	m_bda_used              = true;
	return true;
}

// KYTY_SPECULATE=4: EnsureBdaReadable for the ranges not known all held at the current registration epoch; those found
// all held after it, at an epoch read before and after the look, remembered (this thread's, cleared when the epoch
// moves).
void GpuResourceManager::EnsureBdaReadableMemo(std::span<const GuestRange> ranges) {
	struct Key {
		uint64_t address = 0, size = 0;
		bool     operator==(const Key&) const = default;
	};
	struct Hash {
		size_t operator()(const Key& key) const noexcept {
			const uint64_t h = key.address * 0x9E3779B97F4A7C15ull ^ (key.size + 0x632BE59BD9B4E019ull);
			return static_cast<size_t>(h ^ (h >> 29u));
		}
	};
	thread_local uint64_t                      memo_epoch = 0;
	thread_local std::unordered_set<Key, Hash> held;
	thread_local std::vector<GuestRange>       todo;
	if (const auto epoch = m_buffer_cache.RegistrationEpoch(); epoch != memo_epoch) {
		held.clear();
		memo_epoch = epoch;
	}
	todo.clear();
	for (const auto& range: ranges)
		if (!held.contains({range.address, range.size})) todo.push_back(range);
	if (todo.empty()) return;
	m_buffer_cache.EnsureBdaReadable(todo);
	const auto before = m_buffer_cache.RegistrationEpoch();
	if (before != memo_epoch) {
		held.clear();
		memo_epoch = before;
	}
	for (const auto& range: todo)
		if (m_buffer_cache.BdaHeadHeld(range) && m_buffer_cache.RegistrationEpoch() == before) held.insert({range.address, range.size});
}

void GpuResourceManager::SynchronizeDirtyBdaRegions(GuestRange range) {
	const auto first = range.address / TRACKER_REGION_SIZE;
	if (first >= BdaDirtyRegions::Regions) return;
	const auto last = std::min((range.End() - 1) / TRACKER_REGION_SIZE, BdaDirtyRegions::Regions - 1);
	// KYTY_SPEC_BDA_CLEAN_SKIP (live spec_bda_clean_skip; on under KYTY_SPECULATE=4, 0 otherwise: mode-toggle.h; set, it
	// acts in either mode): in a region synced, a request with no page CPU-dirty is not visited (below).
	static auto& clean_skip_switch = LiveSwitch::Find("spec_bda_clean_skip", ModeToggle::Default("spec_bda_clean_skip"));
	const bool   clean_skip        = clean_skip_switch.load(std::memory_order_relaxed) != 0;
	for (auto word = first / 64; word <= last / 64; ++word) {
		auto mask = ~uint64_t {0};
		if (word == first / 64) mask &= ~uint64_t {0} << (first % 64);
		if (word == last / 64) mask &= ~uint64_t {0} >> (63 - last % 64);
		auto& bits = BdaDirtyRegions::g_bits[word];
		for (auto pending = bits.load(std::memory_order_acquire) & mask; pending != 0; pending &= pending - 1) {
			const auto bit = uint64_t {1} << std::countr_zero(pending);
			// Clear before synchronizing: a CPU write after the epoch read sets it again.
			if ((bits.fetch_and(~bit, std::memory_order_acq_rel) & bit) == 0) continue;
			const auto region_begin = (word * 64 + static_cast<uint64_t>(std::countr_zero(pending))) * TRACKER_REGION_SIZE;
			auto it = std::lower_bound(m_bda_region_requests.begin(), m_bda_region_requests.end(), region_begin,
			    [](const auto& request, uint64_t begin) { return request.address + request.size <= begin; });
			bool unproven = false;
			for (; it != m_bda_region_requests.end() && it->address < region_begin + TRACKER_REGION_SIZE; ++it) {
				// KYTY_SPEC_BDA_CLEAN_SKIP: a request proven before (not new, not unproven: cpu_epoch set), its region's
				// registrations unchanged since, whose visit would sync (its region's CPU epoch moved), and no page of which
				// is CPU-dirty under the region's lock: its visit would copy nothing (SynchronizeBuffer's read-only sync
				// uploads only what IsRegionCpuModified finds; DrainGuestReadback returns at once for it; a sync stamp left
				// older only makes a later visit look again; the sync index is rebuilt lazily by the next call that needs
				// it). Skipped, it is proven at the epoch read under that lock, as the visit would have proven it; a
				// dirtying after it moves the epoch. A forced request (a registration since, or cpu_epoch 0) is visited.
				if (clean_skip && it->cpu_epoch != 0 &&
				    it->registration_epoch == m_buffer_cache.RegionRegistrationEpoch(it->address)) {
					if (const auto now = m_buffer_cache.CpuModificationEpoch(it->address, it->size); now != 0 && now != it->cpu_epoch)
						if (const auto clean = m_buffer_cache.CleanRangeEpoch(it->address, it->size); clean != 0) {
							it->cpu_epoch = clean;
							continue;
						}
				}
				m_buffer_cache.SynchronizeRegionRequest(*it);
				unproven |= it->cpu_epoch == 0;
			}
			// A request left unproven by its own uploads' queued write protection needs no other visit:
			// a write before the protection lands is in the copies taken after it, and a write after it
			// faults (and marks the region).
			if (unproven && !m_buffer_cache.DeferredProtectionPending(region_begin))
				BdaDirtyRegions::Mark(region_begin / TRACKER_REGION_SIZE);
		}
	}
}

void GpuResourceManager::PrepareBda() {
	if (auto* spec = Spec::Current()) {
		// Prepared when it is committed (and its guest memory writes made after its work).
		if (spec->writes.size() > spec->Sealed().writes) Spec::Refuse("memory the processor writes");
		spec->bda_all = true;
		return;
	}
	// Unknown shader addresses cannot prove disjointness from an in-flight readback.
	LiveCounters::Add(LiveCounters::BdaFullSyncs);
	m_buffer_cache.DrainGuestReadback();
	m_buffer_cache.HotFull(); // (KYTY_HOT_CONSTANTS: regions with skipped pages given back; no bases, so nothing skipped)
	std::shared_lock lock(m_mapped_ranges_mutex);
	RefreshBdaRanges();
	for (auto& request : m_bda_region_requests) m_buffer_cache.SynchronizeRegionRequest(request);
	m_fault_process_pending = true;
	m_bda_used              = true;
}

void GpuResourceManager::EndSubmission() {
	if (m_fault_process_pending) {
		m_fault_process_pending = false;
		m_buffer_cache.ProcessFaultBuffer();
	}
	m_texture_cache.ProcessDownloadImages();
	if (std::exchange(m_gpu_flip_pending, false)) RunCollectors();
}

void GpuResourceManager::AdvanceFrame() {
	m_texture_cache.AdvanceFrame();
	RunCollectors();
	if (auto* fresh = FreshMemory::Get(); fresh != nullptr && ++m_fresh_report_flip % 3600 == 0) {
		size_t parts = 0;
		{
			std::lock_guard lock(m_fresh_mutex);
			parts = m_fresh_parts.size();
		}
		std::printf("Fresh memory: %llu MiB of uploads were never-written bytes (zeros, not read); %zu parts watched; "
		            "%llu MiB written at a first write, %llu MiB by other writes\n",
		            static_cast<unsigned long long>(fresh->zero_upload_bytes.load() >> 20u), parts,
		            static_cast<unsigned long long>(fresh->faults.load() >> 20u),
		            static_cast<unsigned long long>(fresh->marked.load() >> 20u));
		std::fflush(stdout);
	}
}

void GpuResourceManager::FreshWatch(uint64_t vaddr, uint64_t size) {
	auto* fresh = FreshMemory::Get();
	if (fresh == nullptr || size == 0) return;
	bool gpu = false, cpu_write = false;
	if (!LibKernel::Memory::GuestRangeAccess(vaddr, size, &gpu, &cpu_write)) {
		FreshMemory::MarkGuestRange(vaddr, size);
		return;
	}
	if (!cpu_write) return; // (no guest write here goes unseen)
	if (!gpu) {
		FreshMemory::MarkGuestRange(vaddr, size); // (written unwatched)
		return;
	}
	std::lock_guard lock(m_fresh_mutex);
	uint64_t        run_begin = 0, run_end = 0;
	const auto      flush     = [&] {
		if (run_end > run_begin) m_page_manager.UpdatePageWatchers<true>(run_begin, run_end - run_begin);
		run_begin = run_end = 0;
	};
	for (uint64_t done = 0; done < size;) {
		const uint64_t at      = vaddr + done;
		const auto     end     = LibKernel::Memory::BackingMappingEnd(at);
		const auto     piece   = end > at ? std::min(end - at, size - done) : size - done;
		const auto*    backing = end > at ? LibKernel::Memory::TryGetBackingPointer(at, piece) : nullptr;
		if (backing == nullptr) {
			done += piece;
			continue;
		}
		for (uint64_t offset = 0; offset < piece;) {
			const auto address = reinterpret_cast<uint64_t>(backing) + offset;
			const auto granule = FreshMemory::GranuleOf(*fresh, address);
			const auto bytes   = granule == UINT64_MAX
			                         ? piece - offset
			                         : std::min(piece - offset,
			                                    FreshMemory::Granule - ((address - fresh->base) & (FreshMemory::Granule - 1)));
			const auto begin = at + offset;
			offset += bytes;
			if (granule == UINT64_MAX || FreshMemory::IsWritten(*fresh, granule)) continue;
			if ((begin & (TRACKER_PAGE_SIZE - 1)) != 0 || (bytes & (TRACKER_PAGE_SIZE - 1)) != 0 ||
			    m_fresh_parts.contains(begin)) {
				// (Not whole pages, or watched already: counted as written rather than half watched.)
				if (FreshMemory::MarkGranule(*fresh, granule)) fresh->marked.fetch_add(FreshMemory::Granule);
				FreshUnwatchGranule(granule);
				continue;
			}
			m_fresh_parts.emplace(begin, FreshPart {begin + bytes, granule});
			m_fresh_granules[granule].push_back(begin);
			FreshMemory::SetArmed(*fresh, granule, true);
			fresh->watched_bytes.fetch_add(bytes, std::memory_order_relaxed);
			if (begin != run_end) flush();
			if (run_end == 0) run_begin = begin;
			run_end = begin + bytes;
		}
		done += piece;
	}
	flush();
}

void GpuResourceManager::FreshUnwatchGranule(uint64_t granule) {
	const auto found = m_fresh_granules.find(granule);
	if (found == m_fresh_granules.end()) return;
	for (const auto begin: found->second) {
		const auto part = m_fresh_parts.find(begin);
		if (part == m_fresh_parts.end()) continue;
		m_page_manager.UpdatePageWatchers<false>(begin, part->second.end - begin);
		m_fresh_parts.erase(part);
	}
	m_fresh_granules.erase(found);
	if (auto* fresh = FreshMemory::Get()) FreshMemory::SetArmed(*fresh, granule, false);
}

void GpuResourceManager::FreshUnwatch(uint64_t vaddr, uint64_t size, bool mark) {
	auto* fresh = FreshMemory::Get();
	if (fresh == nullptr || size == 0) return;
	std::lock_guard       lock(m_fresh_mutex);
	std::vector<uint64_t> granules;
	auto                  it = m_fresh_parts.upper_bound(vaddr);
	if (it != m_fresh_parts.begin()) --it;
	for (; it != m_fresh_parts.end() && it->first < vaddr + size; ++it) {
		if (it->second.end <= vaddr) continue;
		// (A part left partly mapped loses its watch with the others: written.)
		const bool whole = it->first >= vaddr && it->second.end <= vaddr + size;
		if ((mark || !whole) && FreshMemory::MarkGranule(*fresh, it->second.granule))
			fresh->marked.fetch_add(FreshMemory::Granule);
		granules.push_back(it->second.granule);
	}
	for (const auto granule: granules) FreshUnwatchGranule(granule);
}

bool GpuResourceManager::FreshFirstWrite(uint64_t vaddr) {
	auto* fresh = FreshMemory::Get();
	if (fresh == nullptr) return false;
	std::lock_guard lock(m_fresh_mutex);
	auto            it = m_fresh_parts.upper_bound(vaddr);
	if (it == m_fresh_parts.begin()) return false;
	--it;
	if (vaddr >= it->second.end) return false;
	const auto granule = it->second.granule;
	if (FreshMemory::MarkGranule(*fresh, granule)) fresh->faults.fetch_add(FreshMemory::Granule);
	FreshUnwatchGranule(granule);
	return true;
}

void GpuResourceManager::FreshOverwrite(uint64_t vaddr, uint64_t size) {
	if (FreshMemory::Get() == nullptr || size == 0) return;
	FreshMemory::MarkGuestRange(vaddr, size);
	FreshUnwatch(vaddr, size, true);
}

void GpuResourceManager::RunCollectors() {
	ParpadeoCausa::Fotograma(); // (parpadeo-23: sin nada apuntado, mirar un numero)
	// Collection runs per frame: per submission (dozens a frame here) its ages of 16 to 160 ticks
	// were a few frames, and it deleted what the next frames used again.
	m_texture_cache.RunGarbageCollector();
	// A shader that reads guest memory through the BDA page table touches no buffer in the LRU: a
	// buffer collected under it faults back at once, and each registration invalidates every BDA
	// region proof. Buffers are collected only after a frame without such shaders.
	m_buffer_cache.RunGarbageCollector(!std::exchange(m_bda_used, false));
	LibKernel::Memory::CoolHotReads();
	TexturaFinalTick();
}

// (textura-final, local/textura-final.h) Hilo de la GPU. Lo que cuesta aqui: hasta 128 consultas de un rango a las caches
// por fotograma (cada parte se mira una vez si vale; si aun esta sucia, en cada fotograma hasta 20 s) y, cada 4, un toque
// del LRU por imagen con rangos finales.
void GpuResourceManager::TexturaFinalTick() {
	if (!TexturaFinal::Activo()) return;
	thread_local std::vector<TexturaFinal::Candidato> candidatos;
	TexturaFinal::SacarPendientes(candidatos, 128);
	for (const auto& candidato: candidatos) {
		const uint64_t size       = candidato.end - candidato.begin;
		const char*    motivo     = nullptr;
		bool           reintentar = false;
		if (m_buffer_cache.IsRegionRegistered(candidato.begin, size)) {
			motivo = "bufer"; // (un bufer encima: la GPU podria leer esas paginas por el; se queda en la RAM)
		} else if (!LibKernel::Memory::IsUniqueGuestBackingRangeAcrossMappings(candidato.begin, size)) {
			motivo = "alias-memoria"; // (la misma memoria directa en otra direccion)
		} else if (m_texture_cache.TexturaFinalMarcar(candidato, m_scheduler.CurrentTick(), &motivo, &reintentar)) {
			continue;
		}
		if (reintentar && TexturaFinal::AhoraNs() - candidato.ns < 20'000'000'000) continue;
		TexturaFinal::Soltar(candidato);
		TexturaFinal::Rechazar(motivo != nullptr ? motivo : "?", size);
	}
	TexturaFinal::GpuListos([](void* scheduler, uint64_t tick) { return static_cast<CommandScheduler*>(scheduler)->IsFree(tick); },
	                        &m_scheduler);
	if (++m_textura_final_flip % 4 == 0) {
		thread_local std::vector<std::pair<uint64_t, uint64_t>> imagenes;
		TexturaFinal::Imagenes(imagenes);
		m_texture_cache.TexturaFinalTocar(imagenes);
	}
	TexturaFinal::Linea();
}

} // namespace Libs::Graphics
