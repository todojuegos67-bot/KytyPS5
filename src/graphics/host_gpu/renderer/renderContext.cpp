#include "graphics/host_gpu/renderer/renderContext.h"
#include "common/systemInfo.h"
#include "graphics/host_gpu/timeline.h"
#include "graphics/host_gpu/regionDefinitions.h"
#include <array>
#include "common/floorStats.h"
#include "common/fpsLog.h"

#include "common/profiler.h"

#include "common/assert.h"
#include "common/logging/log.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/pipeline/descriptors.h"
#include "graphics/presentation/videoOut.h"
#include "kernel/guestWait.h"
#include "kernel/memory.h"
#include "libs/errno.h"

#include <mutex>
#include <chrono>
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <utility>
#include <thread>

namespace Libs::Graphics {

// vulkanCommon.cpp: run on a device loss reported through RequireVulkanSuccess.
extern void (*g_device_lost_report)();
extern void (*g_device_lost_extra)(); // diagnosticCheckpoints.cpp
extern void (*g_device_fault_guest_scan)(uint64_t lo, uint64_t hi); // diagnosticCheckpoints.cpp

// image.cpp: run before an image's views are destroyed (KYTY_FAULT_MAP=1).
extern void (*g_image_views_destroying)(const Image& image);

// g_cpu_dirty_epoch when the guest submitted the submission the GPU thread is running (0: unknown).
std::atomic<uint64_t> g_bda_submission_cpu_epoch {0};

namespace {
thread_local uint32_t t_renderer_depth    = 0;
thread_local bool     t_renderer_released = false;
thread_local RenderContext::LockStats            t_lock_stats;
thread_local std::chrono::steady_clock::time_point t_released_at;
RenderContext*        g_render_context    = nullptr;
} // namespace

namespace {
// Graphics command-processor threads waiting for the renderer mutex (RenderContext::GraphicsWaiting).
std::atomic<uint32_t> g_graphics_waiting {0};
} // namespace

bool RenderContext::PoliteAsync() noexcept {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_ASYNC_POLITE");
		return value == nullptr || value[0] != '0';
	}();
	return enabled;
}

bool RenderContext::GraphicsWaiting() noexcept {
	return g_graphics_waiting.load(std::memory_order_acquire) != 0;
}

void RenderContext::LockRenderer() {
	t_lock_stats.acquires++;
	// The graphics thread (the frame's critical path) announces that it waits, so the async
	// thread hands the mutex over at its next packet instead of finishing its segment.
	const bool graphics = PoliteAsync() && t_renderer_depth == 0 && GuestGpu::IsGpuThread() &&
	                      !GuestGpu::IsAsyncThread();
	if (graphics && !m_mutex.TryLock()) {
		g_graphics_waiting.fetch_add(1, std::memory_order_acq_rel);
		const auto begin = std::chrono::steady_clock::now();
		m_mutex.Lock();
		g_graphics_waiting.fetch_sub(1, std::memory_order_acq_rel);
		t_lock_stats.contended++;
		t_lock_stats.wait_ns += static_cast<uint64_t>(
		    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - begin)
		        .count());
		t_renderer_depth++;
		return;
	}
	if (graphics) {
		t_renderer_depth++;
		return;
	}
	if (!m_mutex.TryLock()) {
		const auto begin = std::chrono::steady_clock::now();
		m_mutex.Lock();
		t_lock_stats.contended++;
		t_lock_stats.wait_ns += static_cast<uint64_t>(
		    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - begin)
		        .count());
	}
	t_renderer_depth++;
}

RenderContext::LockStats RenderContext::TakeLockStats() noexcept {
	return std::exchange(t_lock_stats, {});
}

void RenderContext::UnlockRenderer() {
	EXIT_IF(t_renderer_depth == 0);
	t_renderer_depth--;
	m_mutex.Unlock();
}

uint32_t RenderContext::ReleaseRenderer() {
	const auto depth = t_renderer_depth;
	if (depth == 0) {
		return 0;
	}
	for (uint32_t i = 0; i < depth; i++) {
		UnlockRenderer();
	}
	t_renderer_released = true;
	t_released_at       = std::chrono::steady_clock::now();
	LibKernel::Memory::SetGpuReadDelegate(true);
	return depth;
}

void RenderContext::ReacquireRenderer(uint32_t depth) {
	if (depth == 0) {
		return;
	}
	LibKernel::Memory::SetGpuReadDelegate(false);
	t_renderer_released = false;
	t_lock_stats.released_ns += static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() -
	                                                         t_released_at)
	        .count());
	for (uint32_t i = 0; i < depth; i++) {
		LockRenderer();
	}
}

RenderContext::UnlockedScope::UnlockedScope(RenderContext& context)
    : m_context(context), m_depth(context.ReleaseRenderer()) {}

RenderContext::UnlockedScope::~UnlockedScope() {
	if (m_depth != 0) {
		m_context.ReacquireRenderer(m_depth);
		GuestGpu::RebindCurrentProcessor();
	}
}

bool RenderContext::RendererReleased() noexcept {
	return t_renderer_released;
}

bool RenderContext::HoldsRenderer() noexcept {
	return t_renderer_depth != 0;
}

void RenderContext::MarkOffLock(bool off) {
	EXIT_IF(t_renderer_depth != 0);
	if (off) {
		t_released_at = std::chrono::steady_clock::now();
	} else if (t_renderer_released) {
		t_lock_stats.released_ns += static_cast<uint64_t>(
		    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() -
		                                                         t_released_at)
		        .count());
	}
	t_renderer_released = off;
	LibKernel::Memory::SetGpuReadDelegate(off);
}

RenderContext::ReacquireScope::ReacquireScope(RenderContext& context) {
	if (t_renderer_released) {
		m_context = &context;
		context.ReacquireRenderer(1);
	}
}

RenderContext::ReacquireScope::ReacquireScope() {
	if (t_renderer_released && g_render_context != nullptr) {
		m_context = g_render_context;
		m_context->ReacquireRenderer(1);
	}
}

RenderContext::ReacquireScope::~ReacquireScope() {
	if (m_context != nullptr) {
		m_context->UnlockRenderer();
		t_renderer_released = true;
		LibKernel::Memory::SetGpuReadDelegate(true);
	}
}

RenderContext::RenderContext(GraphicContext& graphics)
    : m_graphics(graphics), m_render_executor(*this), m_command_scheduler(*this, graphics),
      m_descriptor_heap(graphics, m_command_scheduler.GetMasterSemaphore()),
      m_pipeline_cache(graphics), m_sampler_cache(graphics),
      m_buffer_cache(graphics, m_command_scheduler, m_page_manager, m_texture_cache),
      m_texture_cache(graphics, m_command_scheduler, m_page_manager, m_buffer_cache),
      m_bindless_table(graphics, m_command_scheduler, m_page_manager) {
	EXIT_NOT_IMPLEMENTED(!Common::Thread::IsMainThread());
	g_render_context = this;
	m_texture_cache.on_bindless_unregister = [this](ImageId id) {
		m_bindless_table.OnImageUnregistered(id);
	};
	m_buffer_cache.on_cpu_write_range = [this](uint64_t vaddr, uint64_t size) {
		if (!IsMapped(vaddr, size)) {
			return;
		}
		m_buffer_cache.InvalidateMemory(vaddr, size);
		m_texture_cache.InvalidateMemory(vaddr, size);
		m_bindless_table.OnCpuWrite(vaddr, size);
	};
	g_device_fault_guest_scan = [](uint64_t lo, uint64_t hi) {
		if (g_render_context != nullptr && g_render_context->m_bindless_table.Enabled()) {
			g_render_context->m_bindless_table.DescribeKeysForGuestRange(lo, hi, stderr);
		}
	};
	g_device_lost_extra = [] {
		if (g_render_context != nullptr) {
			g_render_context->m_buffer_cache.TakeLoopGuardReport(true);
		}
		if (g_render_context != nullptr && g_render_context->m_bindless_table.Enabled() &&
		    [] { const char* v = std::getenv("KYTY_FAULT_MAP"); return v != nullptr && v[0] == '1'; }()) {
			g_render_context->m_bindless_table.AuditForFault();
			g_render_context->m_bindless_table.ReportSweep(0);
		}
	};
	g_device_lost_report = [] {
		if (g_render_context != nullptr) {
			DumpDeviceLossDiagnostics(g_render_context->m_graphics);
		}
	};
	g_image_views_destroying = [](const Image& image) {
		if (g_render_context == nullptr || !g_render_context->m_bindless_table.Enabled()) {
			return;
		}
		std::vector<vk::ImageView> views;
		for (const auto& cached: image.views) {
			views.push_back(cached.view);
		}
		char what[128];
		std::snprintf(what, sizeof(what), "a destroyed %ux%u image (fmt %d, guest 0x%llx)",
		              image.info.extent.width, image.info.extent.height,
		              static_cast<int>(image.info.pixel_format),
		              static_cast<unsigned long long>(image.info.data.address));
		g_render_context->m_bindless_table.ReportHeldViews(views, what);
	};
	m_texture_cache.on_image_release = [this](const Image& image) {
		if (!m_bindless_table.Enabled()) {
			return false;
		}
		std::vector<vk::ImageView> views;
		views.reserve(image.views.size());
		for (const auto& cached: image.views) {
			views.push_back(cached.view);
		}
		return m_bindless_table.ReleaseViews(views);
	};
	// vkQueueSubmit, and the queue lock that present also holds, runs on a queue thread instead
	// of the GPU thread. Frames reach the presenter only after their flip tick completed, and the
	// presenter's own scheduler stays synchronous. KYTY_ASYNC_SUBMIT=0 submits on the GPU thread.
	// KYTY_RECORD_THREAD=0: no recording thread (CommandScheduler::EnableRecordingThread), which
	// submits too.
	const char* record_thread = std::getenv("KYTY_RECORD_THREAD");
	const char* async_submit  = std::getenv("KYTY_ASYNC_SUBMIT");
	if (record_thread == nullptr || std::strcmp(record_thread, "0") != 0) {
		m_command_scheduler.EnableRecordingThread();
	} else if (async_submit == nullptr || std::strcmp(async_submit, "0") != 0) {
		m_command_scheduler.EnableAsyncSubmit();
	}
	LOGF("Recording thread: %s, async queue submit: %s\n",
	     m_command_scheduler.Threaded() ? "on" : "off",
	     m_command_scheduler.AsyncSubmit() ? "on" : "off");
}

RenderContext::~RenderContext() {
	ShutdownGpu();
	m_command_scheduler.Shutdown();
}

void WarmUpLocalMemory(GraphicContext& graphics, CommandScheduler& scheduler);

void RenderContext::InitializeGpu(VideoOut::VideoOutDriver* video_out) {
	EXIT_IF(m_gpu != nullptr);
	WarmUpLocalMemory(m_graphics, m_command_scheduler);
	m_video_out = video_out;
	m_gpu       = std::make_unique<GuestGpu>(*this);
}

void RenderContext::ShutdownGpu() {
	if (m_gpu != nullptr) {
		m_gpu->Shutdown();
		m_gpu.reset();
	}
	if (m_video_out != nullptr) {
		if (m_command_scheduler.Active()) {
			(KYTY_SUBMIT_REASON(), m_command_scheduler.Finish());
		}
		m_command_scheduler.DrainPriorityOperations();
		m_video_out = nullptr;
	}
}

GuestGpu& RenderContext::GetGpu() const {
	EXIT_IF(m_gpu == nullptr);
	return *m_gpu;
}

// wolv-weave-b (e). Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2).
uint64_t RenderContext::FrameNumber() const {
	return m_gpu != nullptr ? static_cast<uint64_t>(m_gpu->GetFrameNum()) : 0;
}

VideoOut::VideoOutDriver& RenderContext::GetVideoOut() const {
	EXIT_IF(m_video_out == nullptr);
	return *m_video_out;
}

namespace {
// KYTY_FAULT_GRANULE_KB (default 0 = one page): a power of two of at least 4 KB. Read once at
// start-up: HandleFault runs in the fault handler. Port of Senaxx/KytyPS5 PR #17 (aea48484).
// 64 KB: env3 18.2/18.9 -> 19.2/19.1 fps, fight 23.5 -> 24.3, grass 25.7 -> 26.1, but loads froze
// with it (the game stopped presenting, GPU at 100%) in most of the player's sessions, 2026-10-20.
uint64_t FaultGranuleFromEnv() {
	const char*    value = std::getenv("KYTY_FAULT_GRANULE_KB");
	const uint64_t bytes = (value != nullptr ? std::strtoull(value, nullptr, 10) : 0) << 10u;
	return bytes >= 4096 && (bytes & (bytes - 1)) == 0 ? bytes : 0;
}
const uint64_t g_fault_granule = FaultGranuleFromEnv();
// KYTY_WOLV_RING_GRANULE_KB (Wolverine; default 64, 0 = off, power of two >= 4): the fault granule
// only inside the game's per-frame ring 0x12c0000000-0x12c8000000 (KYTY_WOLV_RING_NATIVE_RANGE),
// used when that ring could not go native (driver without VK_EXT_map_memory_placed).
// Ghidra: the ring allocator FUN_03f0aac0 / FUN_03f103e0 hands the ring out linearly; the main
// writer, game+3dc951d (Late Skinning, FUN_03d27540 caller), stores 64 bytes a step (vmovups
// [rdi+rsi] .. +0x30, add rsi,0x40) straight through it, and the GPU tail is a separate label
// (FUN_03f0a8c0: [rbx+0x18] vtable+0x38). jugar-1ba1a53: 110-121k write faults/s, ~80 % in this
// ring (fault-pcs: 3dc951d 48k/s): one page per fault. With 64 KB, one fault per 16 pages.
// Pages holding GPU-written bytes keep the single page (same check as KYTY_FAULT_GRANULE_KB).
// 15/12 (KYTY_GUEST_WAIT_STATS, presentation, no DLSS): still 41k write faults/s = 790/frame,
// 3.2 ms/f of guest time in the handler (~4 us each); 40.2k/s were widened and only 2.1k/s of
// those by the repeat granule (+32k pages/s / 15), so ~38k/s (~93 %) are this ring at one fault
// per 64 KB (~47 MB written a frame). Default 1024 KB: one fault per 256 pages (16x fewer); a
// 1 MB granule holding GPU-written bytes falls back to 64 KB, then to the single page. Extra pages
// only become CPU-dirty (uploaded when bound, re-armed later): no write is missed.
// KYTY_WOLV_RING_GRANULE_KB=64 restores the previous behaviour.
uint64_t RingGranuleFromEnv() {
	const char*    value = std::getenv("KYTY_WOLV_RING_GRANULE_KB");
	const uint64_t bytes = (value != nullptr ? std::strtoull(value, nullptr, 10) : 1024) << 10u;
	return bytes >= 4096 && (bytes & (bytes - 1)) == 0 ? bytes : 0;
}
const uint64_t g_ring_granule = RingGranuleFromEnv();
std::pair<uint64_t, uint64_t> RingRangeFromEnv() {
	std::pair<uint64_t, uint64_t> r {0x12c0000000ull, 0x12c8000000ull};
	if (const char* s = std::getenv("KYTY_WOLV_RING_NATIVE_RANGE"); s != nullptr) {
		char* end = nullptr;
		r.first   = std::strtoull(s, &end, 16);
		r.second  = (end != nullptr && *end == '-') ? std::strtoull(end + 1, nullptr, 16) : r.first;
	}
	return r;
}
const std::pair<uint64_t, uint64_t> g_ring_range = RingRangeFromEnv();
// KYTY_PROTECT_REPEAT_GRANULE_KB (default 64, 0 = off, power of two >= 4 KB): outside the ring, a
// CPU write fault in a granule that already faulted in an earlier presented frame (a buffer the
// game rewrites every frame) takes the whole granule as CPU-written, as the ring granule does.
// [protect-origen] / medir-gpu (13/12): 80k write faults/s, 58k cpu-dirty host calls/s from
// fault handlers (92 ms/s) at 2.7 pages a call, 89-93 % of the GPU thread's re-arms on pages
// armed >= 5 times; besides the ring: game+3ee1f8b/3ee1fa4/3ee1f97 ~16k/s in 0x118f92c000+36.7 MB,
// game+40fe7e5/40e45e7/40e2e91 ~12k/s in 0x11f1fe6000+8.7 MB, game+3edab5a/3ee9558 ~4k/s. The
// first fault of a granule (one-off writes, loads) still takes one page; a granule with
// GPU-written bytes keeps the single page. Extra pages only become CPU-dirty (uploaded and
// re-armed later in one ranged call): writes are never missed.
uint64_t RepeatGranuleFromEnv() {
	const char*    value = std::getenv("KYTY_PROTECT_REPEAT_GRANULE_KB");
	const uint64_t bytes = (value != nullptr ? std::strtoull(value, nullptr, 10) : 64) << 10u;
	return bytes >= 4096 && (bytes & (bytes - 1)) == 0 ? bytes : 0;
}
const uint64_t g_repeat_granule = RepeatGranuleFromEnv();
// Last fault per granule (direct-mapped by granule index): (granule index << 20) | frame (20 bits).
constexpr size_t                                          REPEAT_SLOTS = 1u << 16u;
std::array<std::atomic<uint64_t>, REPEAT_SLOTS>           g_repeat_slots {};
bool RepeatFaultGranule(uint64_t fault_vaddr, uint64_t frame) noexcept {
	const uint64_t index = fault_vaddr / g_repeat_granule;
	const uint64_t slot  = (index ^ (index >> 16u)) & (REPEAT_SLOTS - 1);
	const uint64_t now   = (index << 20u) | (frame & 0xfffffu);
	const uint64_t seen  = g_repeat_slots[slot].exchange(now, std::memory_order_relaxed);
	return (seen >> 20u) == index && (seen & 0xfffffu) != (frame & 0xfffffu);
}
} // namespace

bool RenderContext::HandleFault(PageFaultAccess access, uint64_t fault_vaddr) noexcept {
	DrainProtectionHelper(ProtectDrainReason::Fault);
	// The host reports the faulting byte, not the instruction's access width. Both caches
	// resolve its page; guessing a width can cross the end of a valid guest mapping.
	constexpr uint64_t fault_size = 1;
	if (!IsMapped(fault_vaddr, fault_size)) {
		return false;
	}
	// A command-processor thread in an off-lock window handles its fault as the GPU thread does,
	// which needs the renderer.
	const ReacquireScope reacquire(*this);
	if (access == PageFaultAccess::Write) {
		m_page_manager.NoteWriteFault(fault_vaddr); // [native-memory] counts (KYTY_NATIVE_MEMORY*)
		// Diagnostics: KYTY_TRACE_WRITERS=<hex address>:<hex size>: guest CPU write faults in that
		// range ([cpu-write], first 200), with whether the page holds GPU-written bytes.
		static const std::pair<uint64_t, uint64_t> trace = [] {
			std::pair<uint64_t, uint64_t> range {0, 0};
			if (const char* value = std::getenv("KYTY_TRACE_WRITERS"); value != nullptr) {
				char* end    = nullptr;
				range.first  = std::strtoull(value, &end, 16);
				range.second = (end != nullptr && *end == ':') ? std::strtoull(end + 1, nullptr, 16) : 4u;
			}
			return range;
		}();
		static std::atomic<uint32_t> traced {0};
		if (trace.first != 0 && fault_vaddr >= trace.first && fault_vaddr < trace.first + trace.second &&
		    traced.fetch_add(1) < 200u) {
			std::fprintf(stderr, "[cpu-write] 0x%012llx frame=%llu gpu_dirty_page=%d\n",
			             static_cast<unsigned long long>(fault_vaddr),
			             static_cast<unsigned long long>(GetGraphics().presented_frames.load()),
			             m_buffer_cache.HasGpuDirtyBytes(fault_vaddr & ~uint64_t {0xfff}, 0x1000) ? 1 : 0);
		}
		// KYTY_FAULT_GRANULE_KB: the buffer cache takes the whole aligned granule around the written
		// byte as CPU-written, not just its page, so a guest filling a buffer page by page faults
		// (and changes protection) once per granule instead of once per page. A granule holding
		// GPU-written bytes keeps the single page, so nothing is downloaded for it. Images and the
		// bindless table still take only the page.
		uint64_t vaddr = fault_vaddr;
		uint64_t size  = fault_size;
		uint64_t granule = g_fault_granule;
		if (granule == 0 && g_ring_granule != 0 && fault_vaddr >= g_ring_range.first &&
		    fault_vaddr < g_ring_range.second) {
			granule = g_ring_granule;
		}
		const bool in_ring = fault_vaddr >= g_ring_range.first && fault_vaddr < g_ring_range.second;
		bool repeat = false;
		if (granule == 0 && g_repeat_granule != 0 &&
		    RepeatFaultGranule(fault_vaddr, GetGraphics().presented_frames.load(std::memory_order_relaxed))) {
			granule = g_repeat_granule;
			repeat  = true;
		}
		// Largest granule first; one with GPU-written bytes falls back to 64 KB (ring only), then
		// to the single page.
		for (uint64_t g = granule; g >= TRACKER_PAGE_SIZE * 2; g = (in_ring && g > (64u << 10u)) ? (64u << 10u) : 0) {
			const uint64_t base = fault_vaddr & ~(g - 1);
			if (IsMapped(base, g) && !m_buffer_cache.IsRegionGpuModified(base, g)) {
				vaddr = base;
				size  = g;
				break;
			}
		}
		(in_ring ? g_fault_ring : repeat ? g_fault_repeat : g_fault_other).fetch_add(1, std::memory_order_relaxed);
		if (size > TRACKER_PAGE_SIZE) {
			g_fault_widened.fetch_add(1, std::memory_order_relaxed);
			if (repeat) {
				g_fault_widened_pages.fetch_add(size / TRACKER_PAGE_SIZE - 1, std::memory_order_relaxed);
			}
		} else {
			g_fault_single.fetch_add(1, std::memory_order_relaxed);
		}
		m_buffer_cache.InvalidateMemory(vaddr, size);
		m_texture_cache.InvalidateMemory(fault_vaddr, fault_size);
		m_bindless_table.OnCpuWrite(fault_vaddr, fault_size);
	} else {
		KYTY_PROFILER_BLOCK("ReadMemory: read fault");
		m_buffer_cache.ReadMemory(fault_vaddr, fault_size);
	}
	return true;
}

void RenderContext::TexOffloadRestore(uint64_t vaddr, uint64_t size, TexOffload::Kind kind) {
	if (!TexOffload::Overlaps(vaddr, size)) {
		return;
	}
	// An off-lock command-processor window first (a read delegate, possibly the GPU thread itself: g_gpu_thread is
	// set for both command processors): the renderer back for the restore, as HandleFault does. Recording without
	// it would share the scheduler's command buffer with the other command processor (KYTY_ASYNC_THREAD).
	if (RendererReleased()) {
		const ReacquireScope reacquire(*this);
		m_texture_cache.OffloadRestoreRange(vaddr, size, kind);
		return;
	}
	if (GuestGpu::IsGpuThread() || HoldsRenderer()) {
		m_texture_cache.OffloadRestoreRange(vaddr, size, kind);
		return;
	}
	GetGpu().SendCommandSync([this, vaddr, size, kind] { m_texture_cache.OffloadRestoreRange(vaddr, size, kind); });
}

void RenderContext::BufSingleRestore(uint64_t vaddr, uint64_t size, BufSingle::Kind kind) {
	if (!BufSingle::Overlaps(vaddr, size)) {
		return;
	}
	// A command-processor thread in an off-lock window (a read delegate, possibly the GPU thread itself) takes the
	// renderer back first, as HandleFault does; then the GPU thread or a holder of the renderer restores at once.
	if (RendererReleased()) {
		const ReacquireScope reacquire(*this);
		m_buffer_cache.BufSingleRestoreRange(vaddr, size, kind);
		return;
	}
	if (GuestGpu::IsGpuThread() || HoldsRenderer()) {
		m_buffer_cache.BufSingleRestoreRange(vaddr, size, kind);
		return;
	}
	// Any other thread (DrawPrepScanner, game threads): through the GPU thread, which never waits for them.
	GetGpu().SendCommandSync([this, vaddr, size, kind] { m_buffer_cache.BufSingleRestoreRange(vaddr, size, kind); });
}

bool RenderContext::CanServeCleanRead(uint64_t fault_vaddr, uint64_t vaddr,
                                      uint64_t size) const noexcept {
	static const bool stats = std::getenv("KYTY_READBACK_STATS") != nullptr;
	if (!stats) {
		return IsMapped(vaddr, size) && m_page_manager.IsReadWatched(fault_vaddr) &&
		       m_buffer_cache.IsCleanForConcurrentRead(vaddr, size);
	}
	// Which check declines a clean-read emulation (KYTY_READBACK_STATS): [clean-read-check].
	static std::atomic<uint64_t> unmapped {0}, unwatched {0}, dirty {0}, served {0}, next {4096};
	bool ok = false;
	if (!IsMapped(vaddr, size)) {
		unmapped.fetch_add(1, std::memory_order_relaxed);
	} else if (!m_page_manager.IsReadWatched(fault_vaddr)) {
		unwatched.fetch_add(1, std::memory_order_relaxed);
	} else if (!m_buffer_cache.IsCleanForConcurrentRead(vaddr, size)) {
		dirty.fetch_add(1, std::memory_order_relaxed);
	} else {
		served.fetch_add(1, std::memory_order_relaxed);
		ok = true;
	}
	const auto total = unmapped.load() + unwatched.load() + dirty.load() + served.load();
	auto       due   = next.load(std::memory_order_relaxed);
	if (total >= due && next.compare_exchange_strong(due, due * 2)) {
		std::fprintf(stderr,
		             "[clean-read-check] served=%llu gpu-dirty=%llu not-read-watched=%llu unmapped=%llu\n",
		             static_cast<unsigned long long>(served.load()),
		             static_cast<unsigned long long>(dirty.load()),
		             static_cast<unsigned long long>(unwatched.load()),
		             static_cast<unsigned long long>(unmapped.load()));
	}
	return ok;
}

int RenderContext::TryLiftCleanReadPage(uint64_t fault_vaddr) noexcept {
	// Game threads only: the GPU thread (and a command processor in or out of an off-lock window)
	// can fault while it holds the buffer cache's write-state mutex.
	// KYTY_CLEANREAD_LIFT (default 1; 0 = as before, only with ffclean): a read-watched page with
	// no GPU-written byte left (Wolverine's sparse heap 0x1210000000 after the write bitmap
	// cleared it) was served by clean-read emulation and left protected, so every later read
	// faulted again: 1.5 M faults/s, 300-550 ms stalls (medir-todo-7). The same predicate as the
	// readback's lift (no GPU-written, downloading or copy-readback byte on the page, under the
	// write-state and dirty-range locks) lifts it once instead.
	static const bool cleanread_lift = [] {
		const char* v = std::getenv("KYTY_CLEANREAD_LIFT");
		return v == nullptr || v[0] != '0';
	}();
	if (!(cleanread_lift || BufferCache::FastFinishCleanReadEnabled()) || GuestGpu::IsGpuThread() || RendererReleased() ||
	    HoldsRenderer() || !IsMapped(fault_vaddr, 1) || !m_page_manager.IsReadWatched(fault_vaddr)) {
		return 0;
	}
	// As HandleFault: protection changes the GPU thread handed to the helper come first.
	DrainProtectionHelper(ProtectDrainReason::Fault);
	const int result = m_buffer_cache.TryFastFinishCleanRead(fault_vaddr);
	if (result == 1 && m_page_manager.IsReadWatched(fault_vaddr)) {
		// Another watcher keeps the page protected: the access would fault again, so it is
		// emulated as before (never a loop of lifts).
		BufferCache::NoteCleanReadStillWatched();
		return 0;
	}
	return result;
}

void RenderContext::SweepNativeWrites() {
	auto* self = g_render_context;
	if (self == nullptr) {
		return;
	}
	// One sweep per presented frame (a GetWriteWatch over the 2.7 GB heap cost ~1.25 ms, 589/s in
	// nativa-8fps). KYTY_NATIVE_MEMORY_SWEEP=submit: every submission (exact, slower).
	static const bool per_submit = [] {
		const char* v = std::getenv("KYTY_NATIVE_MEMORY_SWEEP");
		return v != nullptr && std::strcmp(v, "submit") == 0;
	}();
	static uint64_t last_frame = UINT64_MAX;
	const uint64_t  frame      = self->GetGraphics().presented_frames.load(std::memory_order_relaxed);
	if (!per_submit && frame == last_frame) {
		return;
	}
	last_frame = frame;
	thread_local std::vector<std::pair<uint64_t, uint64_t>> runs;
	self->m_page_manager.SweepNativeWrites(&runs);
	if (runs.empty()) {
		return;
	}
	const ReacquireScope reacquire(*self); // as HandleFault: an off-lock window needs the renderer
	for (const auto& [vaddr, size]: runs) {
		(void)self->InvalidateMemory(vaddr, size);
	}
}

bool RenderContext::InvalidateMemory(uint64_t vaddr, uint64_t size) {
	if (!IsMapped(vaddr, size)) {
		return false;
	}
	m_buffer_cache.InvalidateMemory(vaddr, size);
	m_texture_cache.InvalidateMemory(vaddr, size);
	m_bindless_table.OnCpuWrite(vaddr, size);
	return true;
}

bool RenderContext::IsMapped(uint64_t vaddr, uint64_t size) const noexcept {
	if (!GuestRange {vaddr, size}.Valid()) {
		return false;
	}
	std::shared_lock lock(m_mapped_ranges_mutex);
	return m_mapped_ranges.Contains(vaddr, size);
}

namespace {
// F4.1 (KYTY_UNMAP_DRAIN=1 restores the old behaviour): a guest unmap used to drain the whole GPU
// (CommandScheduler::Finish), 28 times a second in the Performance save, ~1.2 ms of waiting each
// plus the bubble after it. Only one thing an unmap does needs that: dropping a shared buffer,
// whose Vulkan import points into the guest memory being unmapped and is freed at once
// (BufferCache::UnmapShared). Everything else is ordered by ticks already: images and buffers
// over the range are released with DeferRelease after the GPU finished the ticks that used them,
// GPU-written bytes are downloaded by InvalidateMemory -> ReadMemory, which waits for their own
// tick, the BDA page table is cleared in command order, and downloads still in flight into the
// range are waited for (WaitDownloadsLanded, their ticks only) before the range goes.
bool UnmapDrainAlways() {
	static const bool always = [] {
		const char* value = std::getenv("KYTY_UNMAP_DRAIN");
		return value != nullptr && value[0] == '1';
	}();
	return always;
}
struct UnmapDrainStats {
	std::atomic<uint64_t> drained {0}, skipped {0};
};
UnmapDrainStats g_unmap_drain_stats;
void ReportUnmapDrains() {
	static const bool stats = Common::FpsLogDiagnostics();
	if (!stats) {
		return;
	}
	static auto last = std::chrono::steady_clock::now();
	const auto  now  = std::chrono::steady_clock::now();
	if (now - last < std::chrono::seconds(5)) {
		return;
	}
	const double s = std::chrono::duration<double>(now - last).count();
	last           = now;
	std::fprintf(stderr, "[unmap-drain] %.1f/s drained (shared buffer in range), %.1f/s without a drain\n",
	             static_cast<double>(g_unmap_drain_stats.drained.exchange(0)) / s,
	             static_cast<double>(g_unmap_drain_stats.skipped.exchange(0)) / s);
}
} // namespace

void RenderContext::DrainForUnmap(std::span<const std::pair<uint64_t, uint64_t>> ranges) {
	if (!m_command_scheduler.Active()) {
		return;
	}
	bool drain = UnmapDrainAlways();
	for (size_t i = 0; !drain && i < ranges.size(); i++) {
		drain = m_buffer_cache.HasSharedBuffersIn(ranges[i].first, ranges[i].second);
	}
	if (drain) {
		g_unmap_drain_stats.drained.fetch_add(1, std::memory_order_relaxed);
		const auto tick = m_command_scheduler.CurrentTick();
		(KYTY_SUBMIT_REASON(), m_command_scheduler.Finish());
		m_command_scheduler.WaitPriorityOperations(tick);
	} else {
		g_unmap_drain_stats.skipped.fetch_add(1, std::memory_order_relaxed);
		for (const auto& [vaddr, size]: ranges) {
			m_buffer_cache.WaitDownloadsLanded(vaddr, size);
		}
	}
	ReportUnmapDrains();
}

void RenderContext::MapMemory(uint64_t vaddr, uint64_t size) {
	m_page_manager.ForgetProtectionFaults(vaddr, size);
	std::lock_guard lock(m_mapped_ranges_mutex);
	m_mapped_ranges.Add(vaddr, size);
}

void RenderContext::UnmapMemory(uint64_t vaddr, uint64_t size) {
	if (CommandScheduler::InDeferredOperation()) {
		EXIT("unsupported memory unmap from an asynchronous GPU completion, "
		     "addr=0x%016" PRIx64 " size=0x%016" PRIx64 "\n",
		     vaddr, size);
	}
	// The kernel unmaps every free range it is about to (re)map, most of which were never GPU
	// mapped. Buffers, images and GPU-dirty pages are only tracked inside mapped ranges (faults
	// and invalidations outside them are ignored), so such an unmap has nothing to invalidate:
	// skip the GPU-thread round trip and the full drain it forces. KYTY_UNMAP_SKIP_UNMAPPED=0
	// sends every unmap to the GPU thread again.
	static const bool skip_unmapped = [] {
		const auto* value = std::getenv("KYTY_UNMAP_SKIP_UNMAPPED");
		return value == nullptr || std::strcmp(value, "0") != 0;
	}();
	if (skip_unmapped && GuestRange {vaddr, size}.Valid()) {
		std::shared_lock lock(m_mapped_ranges_mutex);
		if (!m_mapped_ranges.Intersects(vaddr, size)) {
			return;
		}
	}
	const auto unmap = [this, vaddr, size] {
		const CpuCost::Phase cpu_phase_("Unmap::GpuThread");
		if (Common::FloorStats::Enabled()) {
			Common::FloorStats::Add(Common::FloorStats::Get().gpu_unmaps, 1);
		}
		// [tex-offload] dropped textures back in the memory before it goes (its bytes may be mapped again).
		m_texture_cache.OffloadRestoreRange(vaddr, size, TexOffload::Kind::Delete);
		m_buffer_cache.BufSingleRestoreRange(vaddr, size, BufSingle::Kind::Delete); // [buf-single]
		m_page_manager.ForgetStale(vaddr, size);
		const std::pair<uint64_t, uint64_t> range {vaddr, size};
		DrainForUnmap({&range, 1});
		m_buffer_cache.UnmapShared(vaddr, size);
		m_buffer_cache.InvalidateMemory(vaddr, size);
		m_texture_cache.UnmapMemory(vaddr, size);
		m_bindless_table.UnwatchRange(vaddr, size);
		std::lock_guard lock(m_mapped_ranges_mutex);
		m_mapped_ranges.Subtract(vaddr, size);
	};
	// Shutdown still owns the GPU while queued rendering drains, but its command lane no
	// longer accepts external work. Use the guest GPU's state for the teardown route.
	if (m_gpu == nullptr || m_gpu->IsStopping()) {
		unmap();
		return;
	}
	// KYTY_FPS_LOG: time the GPU-thread round trips of unmaps (each drains the GPU) every 5 s.
	static const bool stats = Common::FpsLogDiagnostics();
	const auto        begin = std::chrono::steady_clock::now();
	m_gpu->SendCommandSync(unmap);
	if (stats) {
		static std::mutex mutex;
		static double     total_ms = 0.0, max_ms = 0.0;
		static uint64_t   count    = 0;
		static auto       last     = std::chrono::steady_clock::now();
		const auto        now      = std::chrono::steady_clock::now();
		const double      ms = std::chrono::duration<double, std::milli>(now - begin).count();
		std::lock_guard   lock(mutex);
		total_ms += ms;
		max_ms = std::max(max_ms, ms);
		count++;
		if (now - last > std::chrono::seconds(5)) {
			std::fprintf(stderr, "[unmap-sync] %llu GPU-thread unmaps in %.1f s: %.1f ms total, max %.1f ms\n",
			             static_cast<unsigned long long>(count),
			             std::chrono::duration<double>(now - last).count(), total_ms, max_ms);
			total_ms = max_ms = 0.0;
			count             = 0;
			last              = now;
		}
	}
}

void RenderContext::UnmapMemoryRanges(std::span<const std::pair<uint64_t, uint64_t>> ranges) {
	if (CommandScheduler::InDeferredOperation()) {
		EXIT("unsupported memory unmap from an asynchronous GPU completion\n");
	}
	std::vector<std::pair<uint64_t, uint64_t>> mapped;
	{
		std::shared_lock lock(m_mapped_ranges_mutex);
		for (const auto& [vaddr, size]: ranges) {
			if (GuestRange {vaddr, size}.Valid() && m_mapped_ranges.Intersects(vaddr, size)) {
				mapped.emplace_back(vaddr, size);
			}
		}
	}
	if (mapped.empty()) {
		return;
	}
	const auto unmap = [this, &mapped] {
		const CpuCost::Phase cpu_phase_("Unmap::GpuThread");
		if (Common::FloorStats::Enabled()) {
			Common::FloorStats::Add(Common::FloorStats::Get().gpu_unmaps, mapped.size());
		}
		DrainForUnmap(mapped);
		for (const auto& [vaddr, size]: mapped) {
			m_texture_cache.OffloadRestoreRange(vaddr, size, TexOffload::Kind::Delete); // [tex-offload]
			m_buffer_cache.BufSingleRestoreRange(vaddr, size, BufSingle::Kind::Delete); // [buf-single]
			m_page_manager.ForgetStale(vaddr, size);
			m_buffer_cache.UnmapShared(vaddr, size);
			m_buffer_cache.InvalidateMemory(vaddr, size);
			m_texture_cache.UnmapMemory(vaddr, size);
			m_bindless_table.UnwatchRange(vaddr, size);
		}
		std::lock_guard lock(m_mapped_ranges_mutex);
		for (const auto& [vaddr, size]: mapped) {
			m_mapped_ranges.Subtract(vaddr, size);
		}
	};
	if (m_gpu == nullptr || m_gpu->IsStopping()) {
		unmap();
		return;
	}
	m_gpu->SendCommandSync(unmap);
}

void RenderContext::PrepareBda() {
	const CpuCost::Phase cpu_phase_("PrepareBda");
	if (!m_bda_logged) {
		Log::WriteToConsoleAndLog("GPU: using buffer device address (BDA) shader memory access.\n");
		m_bda_logged = true;
	}
	// Every cached buffer is synchronized so a global-memory shader sees the CPU's writes.
	// That walk touched every buffer per dispatch (a quarter of the GPU thread in the
	// world); it only has to repeat once something became CPU-dirty or a buffer appeared.
	// The walk runs at most once per guest submission: what the game wrote before submitting is
	// visible to all its commands, as on the console, and the GPU thread runs behind the game
	// anyway. Per draw, the walk and the re-protection it triggers took ~38 % of the GPU thread
	// on the title menu (21 -> 32 fps).
	const auto epoch = g_cpu_dirty_epoch.load(std::memory_order_acquire);
	if (epoch != m_bda_synced_epoch) {
		// The running submission only reads what the guest wrote before submitting it. The last
		// walk started at m_bda_synced_epoch: when the guest submitted no later than that, every
		// page it had dirtied by then was synced (and one written again since faulted, which
		// moved the epoch past the walk's). The GPU thread runs behind the game, so most
		// submissions were made before the previous walk (KYTY_BDA_SUBMIT_EPOCH=0: walk anyway).
		static const bool submit_epoch = [] {
			const char* value = std::getenv("KYTY_BDA_SUBMIT_EPOCH");
			return value == nullptr || value[0] != '0';
		}();
		// KYTY_BDA_EVERY=1: walk whenever something became CPU-dirty, not once per submission. A
		// submission can wait on a label and then read what the CPU wrote after it; per-binding
		// syncs see those writes, buffers read through the table (KYTY_GPU_RESOURCES) do not.
		static const bool every = [] {
			const char* value = std::getenv("KYTY_BDA_EVERY");
			return value != nullptr && value[0] == '1';
		}();
		// G6 (KYTY_G6): the table's buffers get no sync per binding, so a WAIT_REG_MEM passed or a
		// WRITE_DATA since the last walk walks again (g_bda_resync_seq): the CPU may have written
		// data before the label the submission waited on, after it was submitted, and WRITE_DATA
		// writes on the CPU in command order (a per-binding sync, made when the GPU thread reaches
		// the binding, sees both). KYTY_G6_WAIT_SYNC=0: once per submission only.
		static const bool wait_sync = [] {
			const char* value = std::getenv("KYTY_G6_WAIT_SYNC");
			return G6Compute() && (value == nullptr || value[0] != '0');
		}();
		const auto waits       = g_bda_resync_seq.load(std::memory_order_relaxed);
		const bool wait_passed = wait_sync && waits != m_bda_synced_waits;
		const auto needed      = g_bda_submission_cpu_epoch.load(std::memory_order_relaxed);
		if (!every && !wait_passed && submit_epoch && needed != 0 && m_bda_synced_epoch != 0 &&
		    needed <= m_bda_synced_epoch) {
			m_fault_process_pending = true;
			return;
		}
		const auto submission = g_guest_submission_seq.load(std::memory_order_relaxed);
		if (!every && !wait_passed && submission == m_bda_synced_submission) {
			m_fault_process_pending = true;
			return;
		}
		m_bda_synced_submission = submission;
		m_bda_synced_waits      = waits;
	}
	if (epoch != m_bda_synced_epoch) {
		// The guest writes somewhere nearly all the time, so the epoch moves between most
		// dispatches; walk only the regions holding CPU-dirty pages, not every buffer.
		KYTY_PROFILER_BLOCK("PrepareBda::Walk");
		std::shared_lock lock(m_mapped_ranges_mutex);
		if (BufferCache::BdaTouchedEnabled()) {
			m_buffer_cache.SynchronizeTouchedMappedBuffers(m_mapped_ranges);
		} else {
			m_mapped_ranges.ForEach([this](uint64_t start, uint64_t end) {
				m_buffer_cache.SynchronizeCpuDirtyBuffersInRange(start, end - start);
			});
		}
		m_bda_synced_epoch = epoch;
	}
	m_fault_process_pending = true;
}

// Diagnostics: KYTY_DUMP_GUEST=<frame>:<address>+<size>[,<address>+<size>...] (frame decimal,
// the rest hex) writes guest memory, with the GPU's writes downloaded first, to
// dump_<frame>_<address>.bin once that many frames have been presented. A frame written +<n>
// counts from the first use of the KYTY_WATCH_SHADER shader.
static void DumpGuestMemory(GraphicContext& graphics, BufferCache& cache) {
	struct Request {
		uint64_t                                   frame    = 0;
		bool                                       relative = false;
		std::vector<std::pair<uint64_t, uint64_t>> ranges;
	};
	static const Request request = [] {
		Request     result;
		const char* value = std::getenv("KYTY_DUMP_GUEST");
		if (value == nullptr) {
			return result;
		}
		char* end       = nullptr;
		result.relative = *value == '+';
		result.frame    = std::strtoull(result.relative ? value + 1 : value, &end, 10);
		value        = end != nullptr && *end == ':' ? end + 1 : nullptr;
		while (value != nullptr && *value != '\0') {
			const auto address = std::strtoull(value, &end, 16);
			uint64_t   size    = 4;
			if (end != nullptr && *end == '+') {
				size = std::strtoull(end + 1, &end, 16);
			}
			result.ranges.emplace_back(address, size);
			value = end != nullptr && *end == ',' ? end + 1 : nullptr;
		}
		return result;
	}();
	static bool done = false;
	if (done || request.ranges.empty()) {
		return;
	}
	const auto first = WatchedShaderFirstFrame();
	if (request.relative && first == UINT64_MAX) {
		return;
	}
	const auto frame = request.relative ? first + request.frame : request.frame;
	if (graphics.presented_frames.load(std::memory_order_relaxed) < frame) {
		return;
	}
	done = true;
	for (const auto& [address, size]: request.ranges) {
		cache.DownloadRangeForDiagnostics(address, size);
		std::vector<uint8_t> bytes(size);
		const bool read = LibKernel::Memory::TryReadBacking(address, bytes.data(), size);
		const auto name = "dump_" + std::to_string(frame) + "_" +
		                  std::to_string(address) + ".bin";
		if (read) {
			if (auto* file = std::fopen(name.c_str(), "wb"); file != nullptr) {
				std::fwrite(bytes.data(), 1, bytes.size(), file);
				std::fclose(file);
			}
		}
		LOGF("DumpGuest: 0x%016" PRIx64 "+0x%" PRIx64 " -> %s (%s)\n", address, size, name.c_str(),
		     read ? "written" : "not readable");
	}
}

void RenderContext::RunGarbageCollector() {
	const CpuCost::Phase cpu_phase_("GarbageCollector");
	DumpGuestMemory(GetGraphics(), m_buffer_cache);
	LogWatchedRereads(m_buffer_cache, GetGraphics().presented_frames.load(std::memory_order_relaxed));
	if (m_fault_process_pending) {
		m_fault_process_pending = false;
		m_buffer_cache.ProcessFaultBuffer();
	}
	m_texture_cache.ProcessDownloadImages();
	m_texture_cache.RunGarbageCollector();
	m_texture_cache.RunTexOffload(); // [tex-offload] (KYTY_TEX_OFFLOAD=1)
	m_buffer_cache.RunGarbageCollector();
	m_buffer_cache.BufCensusReport(); // [buf-censo], KYTY_BUF_CENSUS=1
	m_buffer_cache.RunBufSingle();    // [buf-single], KYTY_BUF_SINGLE=1
	// v386 [mem-census] every 10 s (KYTY_MEM_CENSUS=0 turns it off): who holds the video memory, to
	// find what fills the card over a long session (fps fell to ~6 at ~20 min with 22 GB of 24 in use).
	static const bool census = [] {
		const char* value = std::getenv("KYTY_MEM_CENSUS");
		return value == nullptr || value[0] != '0';
	}();
	static const auto start = std::chrono::steady_clock::now();
	static auto       last  = start;
	if (const auto now = std::chrono::steady_clock::now(); census && now - last >= std::chrono::seconds(10)) {
		last            = now;
		auto& graphics  = GetGraphics();
		const auto gc   = m_texture_cache.GetGcTotals();
		std::fprintf(stderr,
		             "[mem-census] t=%.0f device %" PRIu64 "/%" PRIu64 " MB short %" PRIu64 " MB | textures %" PRIu64
		             " MB (pinned %" PRIu64 ", %zu images, pressure at %" PRIu64 ", evictable %zu; gc freed %" PRIu64
		             " / %" PRIu64 " MB, bindless %" PRIu64 ", written back %" PRIu64 ", trim runs %" PRIu64 " (backoffs %" PRIu64 ", GPU-written left %" PRIu64 ")"
		             ") | buffers %" PRIu64 " MB (%zu) |%s | evictable %" PRIu64 " MB | bda table %" PRIu64 " MB (%s)%s\n",
		             std::chrono::duration<double>(now - start).count(), graphics.GetDeviceMemoryUsage() >> 20u,
		             graphics.GetTotalMemoryBudget() >> 20u, graphics.MemoryShortfall() >> 20u,
		             m_texture_cache.TotalUsedMemory() >> 20u, m_texture_cache.PinnedMemory() >> 20u,
		             m_texture_cache.ImageCount(), m_texture_cache.PressureThreshold() >> 20u,
		             m_texture_cache.EvictableCount(), gc.freed, gc.freed_mb, gc.bindless, gc.written_back, gc.trim_runs, gc.trim_backoffs, gc.trim_gpu_skipped,
		             m_buffer_cache.TotalUsedMemory() >> 20u, m_buffer_cache.BufferCount(),
		             graphics.DescribeDeviceMemory().c_str(), m_texture_cache.EvictableBytes() >> 20u,
		             m_buffer_cache.BdaTableCommittedBytes() >> 20u, m_buffer_cache.BdaTableSparse() ? "sparse" : "whole",
		             Common::DescribeProcessMemory().c_str());
		// [ram-census]: where the process's RAM is (guest memory vs emulator copies), on its own thread so
		// the address-space walk never stalls the render thread (no hitch every 10 s).
		{
			static std::atomic_bool busy {false};
			if (!busy.exchange(true)) {
				const double t = std::chrono::duration<double>(now - start).count();
				std::thread([t] {
					// v-picos: DescribeHostRam walks the whole address space with VirtualQuery and
					// QueryWorkingSetEx; that holds the process's address-space lock, so every
					// VirtualProtect of the render/game threads waits behind it (medir-todo-4: 7 of
					// the 100-160 ms frames at t=200/220/240/250/290/300/380, each right after this
					// line). Only with KYTY_RAM_CENSUS=1; the guest totals stay (a counter walk).
					static const bool walk = [] {
						const char* value = std::getenv("KYTY_RAM_CENSUS");
						return value != nullptr && value[0] == '1';
					}();
					const auto g = LibKernel::Memory::GetGuestRamCensus();
					const auto h = walk ? Common::DescribeHostRam(0x40000ull, 0xfc00000000ull)
					                    : std::string("host walk off (KYTY_RAM_CENSUS=1 on)");
					std::fprintf(stderr,
					             "[ram-census] t=%.0f guest backing committed %llu of %llu MB (mapped direct %llu MB, flexible %llu MB) | %s\n",
					             t, static_cast<unsigned long long>(g.backing_committed >> 20u),
					             static_cast<unsigned long long>(g.backing_size >> 20u),
					             static_cast<unsigned long long>(g.mapped_backing >> 20u),
					             static_cast<unsigned long long>(g.mapped_private >> 20u), h.c_str());
					busy = false;
				}).detach();
			}
		}
		// [tex-real]: the census's "textures" counts the sparse images by guest size; the levels the game
		// has unmapped (streamed-out mips behind the LOD clamp) are already left without memory
		// (KYTY_TEX_SPARSE), so they hold no VRAM. Real = guest size minus those levels.
		if (TexSparseMode() != 0 && graphics.sparse_images) {
			const auto sc    = m_texture_cache.GetSparseCensus();
			const auto total = m_texture_cache.TotalUsedMemory();
			const auto real  = total > sc.unbound_bytes ? total - sc.unbound_bytes : 0;
			std::fprintf(stderr,
			             "[tex-real] t=%.0f textures real %llu MB of %llu MB by guest size: %llu MB in %llu sparse "
			             "images is unmapped by the game and already holds no memory\n",
			             std::chrono::duration<double>(now - start).count(),
			             static_cast<unsigned long long>(real >> 20u), static_cast<unsigned long long>(total >> 20u),
			             static_cast<unsigned long long>(sc.unbound_bytes >> 20u),
			             static_cast<unsigned long long>(sc.partly_images));
		}
		// KYTY_BUFFER_SPARSE_MB: the census's "buffers" counts the sparse buffers whole; real = with memory.
		if (const auto sp = Buffer::GetGameSparseStats(); sp.buffers != 0) {
			std::fprintf(stderr,
			             "[buf-sparse] t=%.0f %llu sparse buffers: %llu MB with memory of %llu MB (saved %llu MB); buffers "
			             "real %llu MB; all-zero guest bytes not uploaded %llu MB\n",
			             std::chrono::duration<double>(now - start).count(), static_cast<unsigned long long>(sp.buffers),
			             static_cast<unsigned long long>(sp.committed >> 20u),
			             static_cast<unsigned long long>(sp.virtual_ >> 20u),
			             static_cast<unsigned long long>((sp.virtual_ - sp.committed) >> 20u),
			             static_cast<unsigned long long>((m_buffer_cache.TotalUsedMemory() - (sp.virtual_ - sp.committed)) >> 20u),
			             static_cast<unsigned long long>(BufferCache::SparseZeroSkippedBytes() >> 20u));
		}
		// v438zn: every third census (30 s), how much of the texture memory is in levels no view
		// asks for (TextureCache::LevelCensus). Off by default (KYTY_TEX_LEVELS=1 turns it on): these
		// walks run on the GPU thread and cost ~100 ms every 30 s (medir-todo-2: [long-frame] 122-140 ms
		// at t=220.1, 250.1, 280.1, 310.1, exactly the census_count%3==0 ticks).
		static const bool levels_on = [] {
			const char* value = std::getenv("KYTY_TEX_LEVELS");
			return value != nullptr && value[0] == '1';
		}();
		static uint32_t census_count = 0;
		if (levels_on && census_count++ % 3 == 0) {
			const auto c  = m_texture_cache.GetLevelCensus();
			const auto mb = [](uint64_t bytes) { return static_cast<unsigned long long>(bytes >> 20u); };
			std::fprintf(stderr,
			             "[tex-levels] t=%.0f textures with a level chain: %llu images, %llu MB (pinned %llu MB) | levels "
			             "finer than any view has asked for: %llu MB in %llu images (pinned %llu MB), of it %llu MB the "
			             "game does not have mapped now | finer than the view asked for last: %llu MB in %llu images "
			             "(pinned %llu MB) | never viewed: %llu MB in %llu images\n",
			             std::chrono::duration<double>(now - start).count(), static_cast<unsigned long long>(c.images),
			             mb(c.bytes), mb(c.pinned_bytes), mb(c.unasked_bytes),
			             static_cast<unsigned long long>(c.unasked_images), mb(c.unasked_pinned_bytes),
			             mb(c.unasked_unmapped_bytes), mb(c.below_latest_bytes),
			             static_cast<unsigned long long>(c.below_latest_images), mb(c.below_latest_pinned_bytes),
			             mb(c.unviewed_bytes), static_cast<unsigned long long>(c.unviewed_images));
			// v438zo: whether that memory is held once, and how the allocator's blocks are filled.
			const auto s = m_texture_cache.GetShareCensus();
			const auto n = [](uint64_t count) { return static_cast<unsigned long long>(count); };
			std::fprintf(stderr,
			             "[tex-share] t=%.0f %llu images: %llu MB by guest size, %llu MB from the allocator | their ranges "
			             "cover %llu MB of guest memory: %llu MB is held more than once (%llu images, %llu MB, lie inside "
			             "another's range; %llu of them, %llu MB, have exactly another's range) | not mapped by the game "
			             "now: %llu MB in %llu images | pinned: %llu images, %llu MB over %llu MB of guest memory | "
			             "GPU-written: %llu MB\n",
			             std::chrono::duration<double>(now - start).count(), n(s.images), mb(s.bytes), mb(s.host_bytes),
			             mb(s.covered_bytes), mb(s.bytes > s.covered_bytes ? s.bytes - s.covered_bytes : 0),
			             n(s.inside_images), mb(s.inside_bytes), n(s.same_range_images), mb(s.same_range_bytes),
			             mb(s.unmapped_bytes), n(s.unmapped_images), n(s.pinned_images), mb(s.pinned_bytes),
			             mb(s.pinned_covered_bytes), mb(s.gpu_written_bytes));
			std::fprintf(stderr, "[vma-frag] t=%.0f%s\n", std::chrono::duration<double>(now - start).count(),
			             graphics.DescribeFragmentation().c_str());
			if (TexSparseMode() != 0) {
				const auto sc = m_texture_cache.GetSparseCensus();
				std::fprintf(stderr,
				             "[tex-sparse] t=%.0f mode %u%s: %llu sparse images, %llu MB of memory bound in %llu binds | "
				             "%llu of them have levels without memory: %llu MB by guest size | bound but finer than "
				             "the last view can reach: %llu MB in %llu images\n",
				             std::chrono::duration<double>(now - start).count(), TexSparseMode(),
				             graphics.sparse_images ? "" : " (the device features are off: no image is sparse)",
				             n(sc.images), mb(sc.bound_bytes), n(sc.binds), n(sc.partly_images), mb(sc.unbound_bytes),
				             mb(sc.idle_bytes), n(sc.idle_images));
			}
			// v438zp: the "not mapped" bytes of [tex-share], level by level against what the views
			// can reach.
			const auto r = m_texture_cache.GetReachCensus();
			std::fprintf(stderr,
			             "[tex-reach] t=%.0f %llu images with a level chain, %llu MB; %llu of them have a LOD clamp of a "
			             "level or more | levels no view can reach: %llu MB in %llu images (pinned %llu MB), of it %llu MB "
			             "not mapped by the game | levels a view can reach that the game has not mapped: %llu MB in %llu "
			             "images | no level mapped at all: %llu MB in %llu images | finer than the last view can reach: "
			             "%llu MB | called not mapped but readable in the backing store: %llu MB\n",
			             std::chrono::duration<double>(now - start).count(), n(r.images), mb(r.bytes), n(r.clamped_images),
			             mb(r.out_of_reach_bytes), n(r.out_of_reach_images), mb(r.out_of_reach_pinned_bytes),
			             mb(r.out_of_reach_unmapped_bytes), mb(r.reachable_unmapped_bytes),
			             n(r.reachable_unmapped_images), mb(r.no_level_mapped_bytes), n(r.no_level_mapped_images),
			             mb(r.below_latest_reach_bytes), mb(r.unmapped_but_readable_bytes));
		}
	}
}

void RenderContext::AddInterruptEq(LibKernel::EventQueue::KernelEqueue eq, int event_id) {
	Common::LockGuard lock(m_interrupt_mutex);

	auto it = std::find_if(
	    m_interrupt_eqs.begin(), m_interrupt_eqs.end(),
	    [eq, event_id](const auto& entry) { return entry.eq == eq && entry.event_id == event_id; });
	if (it != m_interrupt_eqs.end()) {
		return;
	}

	m_interrupt_eqs.push_back({eq, event_id});
}

void RenderContext::DeleteInterruptEq(LibKernel::EventQueue::KernelEqueue eq, int event_id) {
	Common::LockGuard lock(m_interrupt_mutex);

	auto it = std::find_if(
	    m_interrupt_eqs.begin(), m_interrupt_eqs.end(),
	    [eq, event_id](const auto& entry) { return entry.eq == eq && entry.event_id == event_id; });
	if (it == m_interrupt_eqs.end()) {
		return;
	}

	m_interrupt_eqs.erase(it);
}

void RenderContext::TriggerInterrupt(int event_id, uint32_t context_id) {
	DrainProtectionHelper(ProtectDrainReason::GuestSignal);
	LibKernel::GuestWait::NoteEvent(LibKernel::GuestWait::Event::Eop);
	std::vector<InterruptEqRegistration> registrations;
	{
		Common::LockGuard lock(m_interrupt_mutex);
		for (const auto& registration: m_interrupt_eqs) {
			if (registration.event_id == event_id) {
				registrations.push_back(registration);
			}
		}
	}

	for (const auto& registration: registrations) {
		const auto result = LibKernel::EventQueue::KernelTriggerEvent(
		    registration.eq, static_cast<uintptr_t>(registration.event_id),
		    LibKernel::EventQueue::KERNEL_EVFILT_GRAPHICS,
		    reinterpret_cast<void*>(static_cast<uintptr_t>(context_id)));
		if (result == LibKernel::KERNEL_ERROR_EBADF || result == LibKernel::KERNEL_ERROR_ENOENT) {
			DeleteInterruptEq(registration.eq, registration.event_id);
			continue;
		}
		EXIT_NOT_IMPLEMENTED(result != OK);
	}
}

} // namespace Libs::Graphics
