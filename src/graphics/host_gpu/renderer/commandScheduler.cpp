#include "local/espera-hilos.h" // (espera-hilos)
#include "local/acb-diag.h" // (acb-diag, KYTY_ACB_DIAG: solo medida)
#include <optional>
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/guest_gpu/mt/prohibidoGrabar.h" // (mt PROHIBIDO GRABAR, docs §24)

#include "common/assert.h"
#include "common/logging/log.h"
#include "graphics/host_gpu/pageManager.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/regionManager.h"
#include "graphics/host_gpu/renderer/image/sparseImage.h" // (P5)
#include "async-upload.h"
#include "blackbox.h"
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-recording.h"
#include "device-fault.h"
#endif
#include "live-trace-gpu.h"
#include "local/sombras-cascadas.h" // (sombras-lejanas, KYTY_SOMBRAS_CASCADAS=1)
#include "local/sombras-xpr-medir.h" // (sombras-xpr-args, KYTY_SOMBRAS_XPR_MEDIR=1)
#include "graphics/host_gpu/renderer/renderContext.h" // (sombras-xpr-args: BufferCache::UnregisterEpoch)
#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "local-platform.h"
#include "lane-sync.h"
#include "local/serie1.h" // (serie1: KYTY_SERIE1)
#include "local/f0-measure.h" // (f0: KYTY_F0)
#include "local/gpu-tiempo.h" // (gpu-tiempo: KYTY_TECHO=1)
#include "local/alimenta.h"   // (alimenta: KYTY_ALIMENTA=1 / KYTY_ALIMENTA_FIX)
#include "local/cola1.h"      // (cola1, KYTY_COLA1=1)
#include "local/medir-cull.h" // (medir-cull, KYTY_MEDIR_CULL=1)
#include "local/cull-flush.h" // (cull-flush, KYTY_CULL_FLUSH)
#include "local/rascar1.h" // (rascar1: KYTY_TIMELINE_RALO)
#include "local/envio-junto.h" // (envio-junto: KYTY_ENVIO_JUNTO / KYTY_LIGERA)
#include "local/gpu-recorte.h" // (gpu-recorte: KYTY_GPU_RECORTE / KYTY_LIGERA)
#include "local/live-control.h" // (gpu-recorte: fotogramas del informe)

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>
#include <array>
#include <atomic>
#include <chrono>
#include <mutex>
#include <cstdio>
#include <cstdlib>
#include <optional>

extern "C" {
// Dispatches recorded per submission (KYTY_DISPATCH_BATCH).
volatile std::atomic_uint32_t kyty_local_dispatch_batch {32};
// Draws recorded per submission (KYTY_DRAW_BATCH, 0: no limit): about 0.5 ms of translated draws.
volatile std::atomic_uint32_t kyty_local_draw_batch {256};
// Buffer uploads of pages dirty since before the open command buffer began go into its upload prologue
// (CommandScheduler::UploadPrologue).
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_upload_prologue {1};
// 0: refresh the master timeline before every drain attempt.
// 1: prove the pending-operation queue empty before the timeline query and the
//    operation lock. Draws and dispatches call this with nothing to retire.
volatile std::atomic<uint32_t> kyty_local_pending_drain_mode {0};
// Flush points nothing waits on (a label without an interrupt, the end of a queue's slice) leave the open buffer open
// while the GPU still runs work it was handed (CommandScheduler::DeferrableFlush; KYTY_FLUSH_DEFER=0: flush at once).
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_flush_defer {2};
}

// (subida-presentador) Entregas directas que ya no esperan en la CPU a las subidas: del presentador, y en la GPU.
namespace SubidaPresentador {
inline std::atomic<uint64_t> g_saltadas {0}, g_en_gpu {0};
} // namespace SubidaPresentador

namespace Libs::Graphics {

static thread_local CommandScheduler* g_deferred_callback_scheduler = nullptr;
static thread_local CommandScheduler::Recorder* t_recorder           = nullptr;

namespace {

void ReportVulkanFatal(const char* what, vk::Result result, uint64_t tick, uint32_t debug_op,
                       uint64_t debug_submit, uint32_t arg0, uint32_t arg1, uint32_t arg2,
                       uint32_t arg3, uint64_t arg4) {
	LOGF("%s failed: %s (%d), tick=%" PRIu64 " debug_op=%u debug_submit=%" PRIu64
	     " args=%u,%u,%u,%u,0x%016" PRIx64 "\n",
	     what, vk::to_string(result).c_str(), static_cast<int>(result), tick, debug_op,
	     debug_submit, arg0, arg1, arg2, arg3, arg4);
	std::printf("%s failed: %s (%d), tick=%" PRIu64 " debug_op=%u debug_submit=%" PRIu64
	            " args=%u,%u,%u,%u,0x%016" PRIx64 "\n",
	            what, vk::to_string(result).c_str(), static_cast<int>(result), tick, debug_op,
	            debug_submit, arg0, arg1, arg2, arg3, arg4);
	std::fflush(stdout);
	if (result == vk::Result::eErrorDeviceLost) DeviceFault::Report();
}

} // namespace

CommandScheduler::CommandPool::CommandPool(GraphicContext& graphics, MasterSemaphore& master)
    : m_graphics(graphics), m_master(master) {
	EXIT_IF(graphics.queue_family == static_cast<uint32_t>(-1));
	vk::CommandPoolCreateInfo create {};
	create.queueFamilyIndex = graphics.queue_family;
	create.flags            = vk::CommandPoolCreateFlagBits::eTransient |
	                          vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
	const auto result       = graphics.device.createCommandPool(&create, nullptr, &m_pool);
	EXIT_NOT_IMPLEMENTED(result != vk::Result::eSuccess || m_pool == nullptr);
}

CommandScheduler::CommandPool::~CommandPool() {
	m_graphics.device.destroyCommandPool(m_pool, nullptr);
}

size_t CommandScheduler::CommandPool::Grow() {
	const auto first = m_ticks.size();
	m_ticks.resize(first + GrowStep);
	m_buffers.resize(first + GrowStep);

	vk::CommandBufferAllocateInfo allocate {};
	allocate.commandPool        = m_pool;
	allocate.level              = vk::CommandBufferLevel::ePrimary;
	allocate.commandBufferCount = static_cast<uint32_t>(GrowStep);
	EXIT_IF(m_graphics.device.allocateCommandBuffers(&allocate, m_buffers.data() + first) !=
	        vk::Result::eSuccess);
	return first;
}

vk::CommandBuffer CommandScheduler::CommandPool::Commit() {
	auto       gpu_tick = m_master.KnownGpuTick();
	const auto search   = [this, &gpu_tick](size_t begin, size_t end) -> std::optional<size_t> {
		for (size_t index = begin; index < end; ++index) {
			if (gpu_tick >= m_ticks[index]) {
				m_ticks[index] = m_master.CurrentTick();
				return index;
			}
		}
		return std::nullopt;
	};

	auto found = search(m_hint, m_ticks.size());
	if (!found) {
		m_master.Refresh();
		gpu_tick = m_master.KnownGpuTick();
		found    = search(m_hint, m_ticks.size());
	}
	if (!found) {
		found = search(0, m_hint);
	}
	if (!found) {
		found           = Grow();
		m_ticks[*found] = m_master.CurrentTick();
	}

	m_hint = (*found + 1) % m_ticks.size();
	return m_buffers[*found];
}

bool CommandScheduler::InDeferredOperation() noexcept {
	return g_deferred_callback_scheduler != nullptr;
}

CommandScheduler::CommandScheduler(RenderContext& context, GraphicContext& graphics)
    : m_master(graphics), m_context(context), m_graphics(graphics),
      m_command_pool(graphics, m_master), m_command(*this), m_prologue(*this),
      m_priority_thread([this](std::stop_token stop) { PriorityOperationsThread(stop); }),
      m_tick_monitor([this](std::stop_token stop) {
	      LocalPlatform::SetThreadName("Kyty.TickMon");
	      {
		      vk::QueryPoolCreateInfo info {};
		      info.queryType  = vk::QueryType::eTimestamp;
		      info.queryCount = LiveTrace::TimestampSlots * 2u;
		      vk::QueryPool pool {};
		      if (m_graphics.device.createQueryPool(&info, nullptr, &pool) == vk::Result::eSuccess) {
			      LiveTrace::g_timestamp_period = m_graphics.GetPhysicalDeviceProperties().limits.timestampPeriod;
			      LiveTrace::g_timestamp_pool   = static_cast<VkQueryPool>(pool);
		      }
		      // Per-draw marks (`tracem`): reset on the host, read after tracing stops.
		      info.queryCount = LiveTrace::MarkSlots;
		      vk::QueryPool marks {};
		      if (m_graphics.device.createQueryPool(&info, nullptr, &marks) == vk::Result::eSuccess) {
			      m_graphics.device.resetQueryPool(marks, 0, LiveTrace::MarkSlots);
			      LiveTrace::g_mark_pool = static_cast<VkQueryPool>(marks);
			      static vk::Device device = m_graphics.device;
			      LiveTrace::g_read_marks = [](uint32_t count) {
				      const auto            pool = static_cast<VkQueryPool>(LiveTrace::g_mark_pool);
				      std::vector<uint64_t> values(count);
				      if (count != 0 &&
				          device.getQueryPoolResults(pool, 0, count, count * sizeof(uint64_t), values.data(),
				                                     sizeof(uint64_t),
				                                     vk::QueryResultFlagBits::e64 | vk::QueryResultFlagBits::eWait) ==
				              vk::Result::eSuccess) {
					      for (uint32_t i = 0; i < count; ++i)
						      LiveTrace::Append(LiveTrace::GpuMarkValue, i,
						                        static_cast<uint64_t>(static_cast<double>(values[i]) *
						                                              LiveTrace::g_timestamp_period));
				      }
				      device.resetQueryPool(pool, 0, LiveTrace::MarkSlots);
			      };
		      }
	      }
	      uint64_t next = 0;
	      while (!stop.stop_requested()) {
		      if (!LiveTrace::g_on.load(std::memory_order_relaxed) && !Cadena::g_on.load(std::memory_order_relaxed)) { // (cadena: TickDone)
			      next = 0;
			      std::this_thread::sleep_for(std::chrono::milliseconds(5));
			      continue;
		      }
		      if (next == 0) next = m_master.KnownGpuTick() + 1;
		      vk::SemaphoreWaitInfo wait {};
		      const auto            semaphore = m_master.Handle();
		      wait.semaphoreCount           = 1;
		      wait.pSemaphores              = &semaphore;
		      wait.pValues                  = &next;
		      if (m_graphics.device.waitSemaphores(&wait, 2000000) == vk::Result::eSuccess) {
			      LiveTrace::Event(LiveTrace::TickDone, next);
			      auto& mapped = LiveTrace::g_tick_slot[next % LiveTrace::TimestampSlots];
			      if (const auto slot = mapped.exchange(0); slot != 0 && LiveTrace::g_timestamp_pool != nullptr) {
				      uint64_t times[2] {};
				      if (m_graphics.device.getQueryPoolResults(
				              static_cast<VkQueryPool>(LiveTrace::g_timestamp_pool), (slot - 1u) * 2u, 2u,
				              sizeof(times), times, sizeof(uint64_t), vk::QueryResultFlagBits::e64) == vk::Result::eSuccess) {
					      LiveTrace::Event(LiveTrace::GpuSpan, next);
					      LiveTrace::Event(LiveTrace::GpuSpanNs,
					                       static_cast<uint64_t>(static_cast<double>(times[0]) * LiveTrace::g_timestamp_period),
					                       static_cast<uint64_t>(static_cast<double>(times[1]) * LiveTrace::g_timestamp_period));
				      }
			      }
			      ++next;
		      }
	      }
      }) {
	if (AcbDiag::On()) { // (acb-diag: ticks para las lineas de medida)
		AcbDiag::g_cur_fn   = [](const void* m) { return static_cast<const MasterSemaphore*>(m)->CurrentTick(); };
		AcbDiag::g_known_fn = [](const void* m) { return static_cast<const MasterSemaphore*>(m)->KnownGpuTick(); };
		AcbDiag::g_master   = &m_master;
	}
}

void CommandScheduler::CompleteDispatch() {
	// Expose command-processor/GPU overlap without a host fence. Bound the
	// recording batch; resource retirement still uses the submission timeline.
	// The boundary costs one all-commands dependency, which lets no part of the
	// next batch begin before this one drains, so its size trades that drain
	// against how early the queue receives work. Dispatches inside a batch keep
	// the same chain barriers at any size. (A recorder's buffers are submitted later, whole.)
	if (t_recorder != nullptr) return;
	if (CullFlushNow()) return; // (cull-flush)
	if (FlushedDeferred(4)) return;
	const auto batch = std::clamp(kyty_local_dispatch_batch.load(std::memory_order_relaxed), 1u, 65536u);
	if (++m_recorded_dispatches < batch) {
		return;
	}
	// While the GPU still runs work handed to it the batch goes on (GpuBusy, asked at the batch's end and every 4
	// dispatches after it), up to 8 batches.
	if (m_recorded_dispatches < 8 * batch &&
	    ((m_recorded_dispatches != batch && (m_recorded_dispatches & 3u) != 0) || KeepHolding())) {
		return;
	}
	CheckActive();
	m_command.EndRendering();
	// (gpu-recorte, KYTY_GPU_RECORTE: local/gpu-recorte.h) the batch cut is the emulator's, not the guest's: without the
	// all-commands drain. Handle() still records what the buffer owes (chain end, copy run) before the submission.
	const bool recorte = GpuRecorte::On();
	GpuRecorte::Nota(true, recorte, LiveControl::g_flips.load(std::memory_order_relaxed));
	if (recorte) {
		(void)m_command.Handle();
		Flush();
		return;
	}
	VulkanMemoryBarrier dependency {};
	dependency.srcAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
	dependency.dstAccessMask = dependency.srcAccessMask;
	m_command.Handle().pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
	                                   vk::PipelineStageFlagBits::eAllCommands, {}, 1, &dependency,
	                                   0, nullptr, 0, nullptr);
	Flush();
}

// As CompleteDispatch for draws: a draw-heavy guest command buffer reaches the GPU in parts while it is still being
// translated. Whole, the GPU idled through its translation (3-4.5 ms for the big passes) and ran it after, late into the
// next frame, where the next frame's culling readbacks waited for it.
void CommandScheduler::CompleteDraws(uint32_t draws) {
	SombrasCascadas::OnDraws(draws); // (sombras-lejanas: the draws of the cascade in progress; off: one load)
	if (t_recorder == nullptr && CullFlushNow()) return; // (cull-flush)
	if (t_recorder == nullptr && FlushedDeferred(draws)) return;
	const auto batch = kyty_local_draw_batch.load(std::memory_order_relaxed);
	if (t_recorder != nullptr || batch == 0 || (m_recorded_draws += draws) < batch) {
		return;
	}
	// As CompleteDispatch's: on while the GPU is busy (asked at the batch's end and about every 16 draws after it), up
	// to 8 batches.
	const bool end = m_recorded_draws - draws < batch;
	if (m_recorded_draws < 8 * batch && ((!end && (m_recorded_draws & 15u) >= draws && draws < 16) || KeepHolding())) {
		return;
	}
	CheckActive();
	m_command.EndRendering();
	// (gpu-recorte, KYTY_GPU_RECORTE: local/gpu-recorte.h) the batch cut is the emulator's, not the guest's: without the
	// all-commands drain. Handle() still records what the buffer owes (chain end, copy run) before the submission.
	const bool recorte = GpuRecorte::On();
	GpuRecorte::Nota(false, recorte, LiveControl::g_flips.load(std::memory_order_relaxed));
	if (recorte) {
		(void)m_command.Handle();
		Flush();
		return;
	}
	VulkanMemoryBarrier dependency {};
	dependency.srcAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
	dependency.dstAccessMask = dependency.srcAccessMask;
	m_command.Handle().pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
	                                   vk::PipelineStageFlagBits::eAllCommands, {}, 1, &dependency,
	                                   0, nullptr, 0, nullptr);
	Flush();
}

// A batch boundary gives the GPU work early, where it would idle through the batch's translation; while it still runs
// work it was handed, the boundary gives it nothing it lacks and costs a drain on the GPU (~8 us between back-to-back
// command buffers) and a submission on the recording worker (~13 us, half of it in the kernel; at 1-1 standing 141
// submissions a frame were ~1 ms of the GPU's and ~1.8 ms of the worker's, whose lag left the GPU idle ~1.35 ms a frame
// with work already submitted). The batch then goes on until the GPU has run what it was handed. Same-process A/B, 3-4
// rounds each: 1-1 standing 60.2 -> 62.4 fps, low1 52.8 -> 56.0 (a boot paced at 60: low1 54.2 -> 55.6); Latria spin
// 74.2 -> 75.9, low1 53.9 -> 55.4; Shrine standing unchanged (75.3 / 75.3).
bool CommandScheduler::GpuBusy() {
	const auto handed = m_driver_tick.load(std::memory_order_acquire);
	if (m_master.IsFree(handed)) return false;
	m_master.Refresh();
	return !m_master.IsFree(handed);
}

// (alimenta, local/alimenta.h) GpuBusy lets a held batch go only once the GPU has run everything handed to it: every such
// batch reaches a GPU that is already idle, which then waits for the batch's last commands to be replayed, ended and
// submitted by Kyty.Record, and the frame's last batch (up to 8 batches) runs whole after the CPU has handed it, delaying
// the frame label the next culling chain waits for. (Releasing at the GPU's last submission instead, KYTY_ALIMENTA_FIX=1,
// was measured and dropped: log 20261213-183334-253, retenido 0.31 -> 0.15 ms/frame, render noise, busy max +3.63 ms.)
// Here only the hold/release notes of KYTY_ALIMENTA=1.
bool CommandScheduler::KeepHolding() {
	const bool keep = GpuBusy();
	if (Alimenta::Medir()) {
		if (keep) Alimenta::NoteHold();
		else if (Alimenta::t_hold_ns != 0) Alimenta::NoteRelease(Alimenta::Fix(), true);
	}
	return keep;
}

// A flush point nothing waits on (a label without an interrupt, the end of a queue's slice: CommandProcessor::
// BufferFlushDeferrable) while the GPU has kyty_local_flush_defer (or more) submissions still to run: the buffer stays
// open, and goes with the next flush, or once the GPU is down to its last submission (FlushedDeferred: asked every 16
// draws or 4 dispatches, so it never runs dry waiting for this one), or before the GPU thread waits for work
// (FlushDeferred). Each submission costs the GPU a drain between back-to-back command buffers (~8 us) and the recording
// worker a submission; ~118 a frame at 1-1, mostly labels and the async queues' slices. A flush while the GPU merely
// still ran something (GpuBusy, as CompleteDraws asks) halved the submissions but starved the GPU after short ones.
// (Ended as a submission ends it: the render pass and a compute chain's pending barrier, so the commands after it are
// recorded as they would be into the next buffer.)
void CommandScheduler::DeferrableFlush() {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Flush)) return; // (mt §24)
	if (CullFlushNow()) return; // (cull-flush: a writer of the culling bits' pages goes now, not held open)
	if (const auto backlog = kyty_local_flush_defer.load(std::memory_order_relaxed);
	    backlog != 0 && t_recorder == nullptr && !m_command.IsInvalid() && BacklogAtLeast(backlog)) {
		m_command.EndRendering();
		(void)m_command.Handle();
		m_flush_deferred = true;
		if (Alimenta::Medir()) Alimenta::NoteHold(); // (alimenta: retenido desde aqui)
		return;
	}
	Flush();
}

// (cull-flush, KYTY_CULL_FLUSH; local/cull-flush.h) A GPU write into a granule of pages a culling-bits readback found
// behind the graphics queue asked for a submission: the open buffer goes now, its noted writes dated in its tick, so a
// read of those pages waits on the transfer queue for that tick alone. Between commands, never in a recorder; at most
// KYTY_CULL_FLUSH_MAX a frame.
bool CommandScheduler::CullFlushNow() {
	if (!CullFlush::g_want.load(std::memory_order_relaxed) || t_recorder != nullptr || m_command.IsInvalid()) return false;
	// Every request noted until here goes in this one submission (grouped); a refused one is not counted as spent.
	CullFlush::g_want.store(false, std::memory_order_relaxed);
	if (CullFlush::g_this_frame.load(std::memory_order_relaxed) >= CullFlush::MaxPerFrame()) {
		CullFlush::g_tope.fetch_add(1, std::memory_order_relaxed);
		CullFlush::g_want_age.store(UINT64_MAX, std::memory_order_relaxed);
		return false;
	}
	if (CullFlush::g_stamp != nullptr) CullFlush::g_stamp(CullFlush::g_stamp_ctx);
	const uint64_t tick = CurrentTick();
	Flush();
	CullFlush::g_this_frame.fetch_add(1, std::memory_order_relaxed); // (only submissions actually made)
	CullFlush::NoteTick(tick);
	CullFlush::g_envios.fetch_add(1, std::memory_order_relaxed);
	CullFlush::NoteSent();
	return true;
}

bool CommandScheduler::DeferWouldHold() {
	const auto backlog = kyty_local_flush_defer.load(std::memory_order_relaxed);
	return backlog != 0 && t_recorder == nullptr && !m_command.IsInvalid() && BacklogAtLeast(backlog);
}

void CommandScheduler::FlushDeferred() {
	if (m_flush_deferred) Flush(); // (mt §24: Flush() lo comprueba)
}

// While a flush is deferred, every 16 draws (or 4 dispatches: `weight`) whether the GPU is down to its last submission:
// then the open buffer is submitted (true).
bool CommandScheduler::FlushedDeferred(uint32_t weight) {
	if (!m_flush_deferred) return false;
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Flush)) return false; // (mt §24)
	if ((m_deferred_checks += weight) < 16) return false;
	m_deferred_checks = 0;
	if (BacklogAtLeast(2)) return false;
	Flush();
	return true;
}

// The GPU's tick as last read is never ahead of it: the backlog it gives is never short. Under `count` that way, under
// `count` for sure, without a timeline read (a system call on Linux' RADV, ~9 us; these polls asked ~400 times a frame
// at 1-1, issue #80).
bool CommandScheduler::BacklogAtLeast(uint64_t count) {
	const auto backlog = [this] {
		const auto submitted = m_master.CurrentTick() - 1;
		const auto done      = m_master.KnownGpuTick();
		return submitted > done ? submitted - done : 0;
	};
	if (backlog() < count) return false;
	m_master.Refresh();
	return backlog() >= count;
}

CommandScheduler::~CommandScheduler() {
	Shutdown();
}

void CommandScheduler::Shutdown() {
	{
		std::unique_lock lock(m_operation_mutex);
		if (m_operation_state == OperationState::Closed) {
			return;
		}
		if (g_deferred_callback_scheduler == this) {
			EXIT_IF(m_operation_state == OperationState::Open);
			// A priority callback cannot join its own runner, while a normal callback can be
			// executing inside the shutdown owner's final PopPendingOperations. The owning
			// thread will finish shutdown after this callback returns.
			return;
		}
		if (m_operation_state == OperationState::Draining) {
			m_operation_available.wait(
			    lock, [this] { return m_operation_state == OperationState::Closed; });
			return;
		}
		m_operation_state = OperationState::Draining;
	}
	if (!m_command.IsInvalid()) {
		Submit();
	}
	m_master.WaitAll();
	PopPendingOperations();
	DrainPriorityOperations();
	m_priority_thread.request_stop();
	m_operation_available.notify_all();
	if (m_priority_thread.joinable()) {
		m_priority_thread.join();
	}
	{
		std::lock_guard lock(m_operation_mutex);
		EXIT_IF(!m_pending_operations.empty() || !m_priority_operations.empty() ||
		        m_priority_active);
		m_operation_state = OperationState::Closed;
	}
	m_operation_available.notify_all();
}

void CommandScheduler::Begin(HW::Context& registers, HW::UserConfig& user_config,
                             HW::Shader& shaders) {
	if (t_recorder != nullptr) {
		BeginRecording(*t_recorder, registers, user_config, shaders);
		return;
	}
	{
		std::lock_guard lock(m_operation_mutex);
		EXIT_IF(m_operation_state != OperationState::Open);
	}
	m_command.Bind(registers, user_config, shaders);

	if (m_command.IsInvalid()) {
		BeginNext();
	}
}

void CommandScheduler::BeginRendering(const RenderState& state) {
	Current().BeginRendering(state);
}

// (sombras-xpr-args, KYTY_SOMBRAS_XPR_MEDIR=1: local/sombras-xpr-medir.h) Outside the render pass just closed: the
// sampled arguments copied to a host staging buffer (one barrier before and after), read by a deferred operation once
// the GPU completed this submission. Nothing waits. Samples of another submission or of a reorganized buffer: dropped.
namespace XprMedirVk {
using ::SombrasXprMedir::Sample;
using ::SombrasXprMedir::t_pendientes;
using ::SombrasXprMedir::g_copiadas;
using ::SombrasXprMedir::g_descartadas;
struct Staging {
	VkBuffer       buffer = VK_NULL_HANDLE;
	VmaAllocation  memory = nullptr;
	VmaAllocator   allocator = nullptr;
	const uint8_t* mapped = nullptr;
	uint32_t       next   = 0;
	bool           tried  = false;
};
constexpr uint32_t StagingSlots = 1024, ArgBytes = 20, SlotBytes = 32;
static Staging g_staging; // (render thread only)

static void Print(const std::vector<Sample>& list, const std::vector<uint32_t>& slots, const uint8_t* mapped) {
	std::string out;
	char        line[768];
	for (size_t i = 0; i < list.size(); ++i) {
		const Sample& m = list[i];
		int at = std::snprintf(line, sizeof(line),
		                       "[sombras-xpr-args] r%u c%u #%u base 0x%llx ranura %u (desp 0x%x) args 0x%llx (gpu-escritos %d)",
		                       m.ronda, m.cascada, m.n, static_cast<unsigned long long>(m.base), m.offset / ArgBytes, m.offset,
		                       static_cast<unsigned long long>(m.args), m.args_gpu ? 1 : 0);
		uint32_t a[5] {};
		const bool leido = slots[i] != UINT32_MAX && mapped != nullptr;
		if (leido) std::memcpy(a, mapped + uint64_t {slots[i]} * SlotBytes, ArgBytes);
		const uint32_t isz = m.ib_type == 1 ? 4u : m.ib_type == 2 ? 1u : 2u;
		if (leido)
			at += std::snprintf(line + at, sizeof(line) - static_cast<size_t>(at),
			                    " | GPU: %08x %08x %08x %08x %08x = indices %u inst %u primero %u bv %d inst0 %u",
			                    a[0], a[1], a[2], a[3], a[4], a[0], a[1], a[2], static_cast<int32_t>(a[3]), a[4]);
		else
			at += std::snprintf(line + at, sizeof(line) - static_cast<size_t>(at), " | GPU: sin leer");
		at += std::snprintf(line + at, sizeof(line) - static_cast<size_t>(at),
		                    " | IB 0x%llx %u idx x%uB (%s, gpu-escrito %d) | s2 0x%08x s10 0x%08x | VS es 0x%llx gs 0x%llx",
		                    static_cast<unsigned long long>(m.ib), m.ib_count, isz, m.ib_gpu ? "compactado" : "original",
		                    m.ib_gpu ? 1 : 0, m.s2, m.s10, static_cast<unsigned long long>(m.es),
		                    static_cast<unsigned long long>(m.gs));
		if (leido)
			std::snprintf(line + at, sizeof(line) - static_cast<size_t>(at), " | inst>1 %d dentro-IB %d\n", a[1] > 1 ? 1 : 0,
			              m.ib_count != 0 && uint64_t {a[2]} + a[0] <= m.ib_count ? 1 : 0);
		else
			std::snprintf(line + at, sizeof(line) - static_cast<size_t>(at), "\n");
		out += line;
	}
	if (!out.empty()) {
		std::fputs(out.c_str(), stdout);
		std::printf("[sombras-xpr-args] lote %zu (copiadas %llu, descartadas %llu)\n", list.size(),
		            static_cast<unsigned long long>(g_copiadas.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_descartadas.load(std::memory_order_relaxed)));
		std::fflush(stdout);
	}
}

static void Flush(CommandScheduler& scheduler, CommandBuffer& command) {
	auto& pend = t_pendientes;
	if (pend.empty()) return;
	Staging& g = g_staging;
	if (!g.tried) {
		g.tried = true;
		VkBufferCreateInfo create {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		create.size  = uint64_t {StagingSlots} * SlotBytes;
		create.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		VmaAllocationCreateInfo allocate {};
		allocate.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
		allocate.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
		VmaAllocationInfo info {};
		auto&             graphics = scheduler.Graphics();
		if (vmaCreateBuffer(graphics.allocator, &create, &allocate, &g.buffer, &g.memory, &info) == VK_SUCCESS) {
			g.allocator = graphics.allocator;
			g.mapped    = static_cast<const uint8_t*>(info.pMappedData);
		} else {
			g.buffer = VK_NULL_HANDLE;
			std::printf("[sombras-xpr-args] no se pudo crear el bufer de staging: sin args leidos\n");
		}
	}
	const uint64_t        tick  = scheduler.CurrentTick();
	const uint64_t        epoch = scheduler.Context().GetBufferCache().UnregisterEpoch();
	std::vector<Sample>   list;
	std::vector<uint32_t> slots;
	std::vector<vk::BufferCopy> copies;
	std::vector<VkBuffer>       sources;
	list.reserve(pend.size());
	for (const Sample& m: pend) {
		uint32_t slot = UINT32_MAX;
		if (m.vk_buffer != 0 && g.buffer != VK_NULL_HANDLE) {
			if (m.tick != tick || m.epoch != epoch) {
				g_descartadas.fetch_add(1, std::memory_order_relaxed);
				continue;
			}
			slot   = g.next;
			g.next = (g.next + 1u) % StagingSlots;
			copies.push_back(vk::BufferCopy {m.vk_offset, uint64_t {slot} * SlotBytes, ArgBytes});
			sources.push_back(reinterpret_cast<VkBuffer>(m.vk_buffer));
		}
		list.push_back(m);
		slots.push_back(slot);
	}
	pend.clear();
	if (!copies.empty()) {
		const vk::CommandBuffer cmd = command.Handle();
		VulkanMemoryBarrier before {};
		before.srcAccessMask = vk::AccessFlagBits::eMemoryWrite;
		before.dstAccessMask = vk::AccessFlagBits::eTransferRead;
		cmd.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands, vk::PipelineStageFlagBits::eTransfer, {}, 1, &before, 0,
		                    nullptr, 0, nullptr);
		for (size_t i = 0; i < copies.size(); ++i) cmd.copyBuffer(vk::Buffer(sources[i]), vk::Buffer(g.buffer), 1, &copies[i]);
		// (After the copies: the host reads them; later writes of the arguments wait for the copies to read.)
		VulkanMemoryBarrier after {};
		after.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		after.dstAccessMask = vk::AccessFlagBits::eHostRead;
		cmd.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                    vk::PipelineStageFlagBits::eHost | vk::PipelineStageFlagBits::eAllCommands, {}, 1, &after, 0,
		                    nullptr, 0, nullptr);
		command.InvalidateGraphicsState();
		g_copiadas.fetch_add(copies.size(), std::memory_order_relaxed);
	}
	if (list.empty()) return;
	VmaAllocator  allocator = g.allocator;
	VmaAllocation memory    = g.memory;
	const uint8_t* mapped   = g.mapped;
	scheduler.DeferOperation([list = std::move(list), slots = std::move(slots), allocator, memory, mapped] {
		if (allocator != nullptr) (void)vmaInvalidateAllocation(allocator, memory, 0, VK_WHOLE_SIZE);
		Print(list, slots, mapped);
	});
}
} // namespace XprMedirVk

void CommandScheduler::EndRendering() {
	auto& command = t_recorder != nullptr ? *t_recorder->command : m_command;
	if (Active() && !command.IsInvalid()) {
		if (command.IsRendering() && Mt::Prohibido::Necesita(Mt::Prohibido::Punto::EndRendering)) return; // (mt §24)
		command.EndRendering();
	}
}

// (sombras-xpr-args) CommandBuffer::EndRendering, with samples pending on this thread: copied only from the scheduler's
// own open buffer (not a recorder's, not a side buffer such as frame generation's); otherwise dropped.
void SombrasXprMedirAlCerrar(CommandBuffer& command) {
	auto& scheduler = command.GetContext().GetCommandScheduler();
	if (t_recorder == nullptr && scheduler.Active() && &scheduler.Current() == &command) {
		XprMedirVk::Flush(scheduler, command);
		return;
	}
	::SombrasXprMedir::g_descartadas.fetch_add(::SombrasXprMedir::t_pendientes.size(), std::memory_order_relaxed);
	::SombrasXprMedir::t_pendientes.clear();
}

// (cuelgue-025925) Quien envio cada marca (las ultimas 256): la direccion de retorno del llamador de Flush, para el STALL
// (DescribeStall). Solo el hilo que envia escribe; el informe lee sin cerrojo (diagnostico).
namespace StallOrigen {
struct Nota {
	std::atomic<uint64_t> tick {0};
	std::atomic<uint64_t> desde {0};
};
inline std::array<Nota, 256> g_notas;
inline void Anota(uint64_t tick, const void* desde) {
	auto& n = g_notas[tick % g_notas.size()];
	if (n.tick.load(std::memory_order_relaxed) == tick) return; // (Flush() ya la anoto con su llamador)
	n.desde.store(reinterpret_cast<uint64_t>(desde), std::memory_order_relaxed);
	n.tick.store(tick, std::memory_order_release);
}
} // namespace StallOrigen

void CommandScheduler::Flush() {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Flush)) return; // (mt §24)
	SubmitInfo submit;
	if (DeviceFault::g_stall_state_ctx.load(std::memory_order_relaxed) == nullptr) { // (cuelgue-025925) el primero
		void* expected = nullptr;
		if (DeviceFault::g_stall_state_ctx.compare_exchange_strong(expected, this))
			DeviceFault::g_stall_state.store(
			    [](void* ctx, uint64_t waited, uint64_t reached, std::string& out) {
				    static_cast<CommandScheduler*>(ctx)->DescribeStall(waited, reached, out);
			    },
			    std::memory_order_release);
	}
	if (t_recorder == nullptr) StallOrigen::Anota(m_master.CurrentTick(), __builtin_return_address(0));
	Flush(submit);
}

void CommandScheduler::Flush(SubmitInfo& submit) {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Flush)) return; // (mt §24)
	if (t_recorder == nullptr) StallOrigen::Anota(m_master.CurrentTick(), __builtin_return_address(0));
	Submit(submit);
	BeginNext();
}

void CommandScheduler::FlushAndWait() {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Flush)) return; // (mt §24)
	if (t_recorder != nullptr) throw RecorderRefusal {"FlushAndWait"};
	const auto tick = Submit();
	m_master.Wait(tick);
	BeginNext();
}

void CommandScheduler::Finish() {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Flush)) return; // (mt §24)
	if (t_recorder != nullptr) throw RecorderRefusal {"Finish"};
	CheckActive();
	if (!m_command.IsInvalid()) {
		Submit();
	}
	m_master.WaitAll();
	BeginNext();
	PopPendingOperations();
}

void CommandScheduler::Wait(uint64_t tick) {
	if (t_recorder != nullptr) {
		// (A recorder's own work is not submitted: waiting for it would never end.)
		if (tick >= PendingTick) throw RecorderRefusal {"Wait"};
		m_master.Wait(tick);
		return;
	}
	EXIT_IF(tick > CurrentTick());
	if (tick == CurrentTick()) {
		CheckActive();
		// A stream-buffer wrap can wait while a draw is being prepared through a reference to
		// Current(). The wrapper stays stable while its pooled Vulkan buffer is retired. Deferred
		// resources are released only at the next GPU operation boundary.
		const auto submitted_tick = Submit();
		EXIT_IF(submitted_tick != tick);
		m_master.Wait(tick);
		BeginNext();
	} else {
		m_master.Wait(tick);
	}
}

void CommandScheduler::PopPendingOperations() {
	if (t_recorder != nullptr) return; // (the owning thread retires them)
	// The pending queue is empty for the large majority of draws and dispatches.
	// Refresh() issues a Vulkan timeline query and the drain takes the operation
	// mutex, so let an atomic count prove there is nothing to retire first. The
	// count is only a hint: the queue is still re-checked under the lock.
	if (kyty_local_pending_drain_mode.load(std::memory_order_relaxed) != 0) {
		if (m_pending_operation_count.load(std::memory_order_acquire) == 0) return;
		// Nor while the oldest waits for a submission the driver has not been handed yet (the open buffer, or one still
		// with the recording worker: the GPU cannot have run it), and no timeline read when the GPU was seen past it
		// already (a system call each on Linux' RADV, issue #80).
		const auto front = m_pending_front_tick.load(std::memory_order_acquire);
		if (front > m_driver_tick.load(std::memory_order_acquire)) return;
		if (!m_master.IsFree(front)) {
			// (rascar1, KYTY_TIMELINE_RALO) Leido y aun sin terminar: las 15 llamadas siguientes de este hilo no lo leen otra
			// vez (la operacion se retira como mucho 16 draws/dispatches despues; quien espera a la GPU lee por su cuenta).
			thread_local uint32_t t_ralo = 0;
			if (t_ralo != 0) {
				--t_ralo;
				return;
			}
			m_master.Refresh();
			if (!m_master.IsFree(front) && Rascar1::Activo(Rascar1::TimelineRalo)) {
				t_ralo = 15;
				return;
			}
		}
	} else {
		m_master.Refresh();
	}
	for (;;) {
		PendingOperation operation;
		{
			std::lock_guard lock(m_operation_mutex);
			if (m_pending_operations.empty() ||
			    !m_master.IsFree(m_pending_operations.front().tick)) {
				return;
			}
			operation = std::move(m_pending_operations.front());
			m_pending_operations.pop();
			m_pending_front_tick.store(m_pending_operations.empty() ? UINT64_MAX : m_pending_operations.front().tick,
			                           std::memory_order_relaxed);
			m_pending_operation_count.fetch_sub(1, std::memory_order_relaxed);
		}
		WaitPriorityOperations(operation.tick);
		RunOperation(std::move(operation.callback));
	}
}

void CommandScheduler::DeferOperation(Common::UniqueFunction<void>&& operation) {
	if (t_recorder != nullptr) throw RecorderRefusal {"DeferOperation"};
	CheckActive();
	EXIT_IF(!operation);
	std::unique_lock lock(m_operation_mutex);
	if (m_operation_state == OperationState::Open) {
		m_pending_operations.push({std::move(operation), CurrentTick()});
		if (m_pending_operations.size() == 1) m_pending_front_tick.store(CurrentTick(), std::memory_order_relaxed);
		m_pending_operation_count.fetch_add(1, std::memory_order_release);
		return;
	}
	if (g_deferred_callback_scheduler == this) {
		lock.unlock();
		operation();
		return;
	}
	m_operation_available.wait(lock,
	                           [this] { return m_operation_state == OperationState::Closed; });
	lock.unlock();
	operation();
}

void CommandScheduler::DeferPriorityOperation(Common::UniqueFunction<void>&& operation) {
	if (t_recorder != nullptr) throw RecorderRefusal {"DeferPriorityOperation"};
	CheckActive();
	EXIT_IF(!operation);
	std::unique_lock lock(m_operation_mutex);
	if (m_operation_state == OperationState::Open) {
		m_priority_operations.push({std::move(operation), CurrentTick()});
		lock.unlock();
		m_operation_available.notify_one();
		return;
	}
	if (g_deferred_callback_scheduler == this) {
		lock.unlock();
		operation();
		return;
	}
	m_operation_available.wait(lock,
	                           [this] { return m_operation_state == OperationState::Closed; });
	lock.unlock();
	operation();
}

void CommandScheduler::PriorityOperationsThread(std::stop_token stop) {
	while (!stop.stop_requested()) {
		PendingOperation operation;
		{
			std::unique_lock lock(m_operation_mutex);
			m_operation_available.wait(lock, [this, &stop] {
				return stop.stop_requested() || !m_priority_operations.empty();
			});
			if (stop.stop_requested()) {
				return;
			}
			operation = std::move(m_priority_operations.front());
			m_priority_operations.pop();
			m_priority_active      = true;
			m_priority_active_tick = operation.tick;
		}
		m_master.Wait(operation.tick);
		LiveTrace::Event(LiveTrace::GpuDone, operation.tick);
		if (!stop.stop_requested()) {
			RunOperation(std::move(operation.callback));
		}
		{
			std::lock_guard lock(m_operation_mutex);
			m_priority_active      = false;
			m_priority_active_tick = 0;
		}
		m_operation_available.notify_all();
	}
}

void CommandScheduler::DrainPriorityOperations() {
	EXIT_IF(g_deferred_callback_scheduler == this);
	std::unique_lock lock(m_operation_mutex);
	m_operation_available.wait(
	    lock, [this] { return m_priority_operations.empty() && !m_priority_active; });
}

void CommandScheduler::WaitPriorityOperations(uint64_t tick) {
	EXIT_IF(g_deferred_callback_scheduler == this);
	std::unique_lock lock(m_operation_mutex);
	m_operation_available.wait(lock, [this, tick] {
		const bool active_before_or_at = m_priority_active && m_priority_active_tick <= tick;
		const bool queued_before_or_at =
		    !m_priority_operations.empty() && m_priority_operations.front().tick <= tick;
		return !active_before_or_at && !queued_before_or_at;
	});
}

void CommandScheduler::RunOperation(Common::UniqueFunction<void>&& operation) {
	auto* previous                = g_deferred_callback_scheduler;
	g_deferred_callback_scheduler = this;
	operation();
	g_deferred_callback_scheduler = previous;
}

bool CommandScheduler::IsFree(uint64_t tick) {
	if (m_master.IsFree(tick)) {
		return true;
	}
	m_master.Refresh();
	return m_master.IsFree(tick);
}

bool CommandScheduler::Active() const noexcept {
	return (t_recorder != nullptr ? *t_recorder->command : m_command).m_registers != nullptr;
}

uint64_t CommandScheduler::CurrentTick() const noexcept {
	return t_recorder != nullptr ? t_recorder->pending_tick : m_master.CurrentTick();
}

void CommandScheduler::CheckActive() const {
	EXIT_IF(!Active());
}

CommandBuffer& CommandScheduler::Current() {
	CheckActive();
	return t_recorder != nullptr ? *t_recorder->command : m_command;
}

CommandBuffer& CommandScheduler::BeginCommand() {
	EXIT_IF(!m_command.IsInvalid() || !m_prologue.IsInvalid());
	++m_command_serial;
	m_command_clock    = g_cpu_dirty_clock.load(std::memory_order_acquire);
	m_command.m_buffer = m_command_pool.Commit();
	m_command.Begin();
	F0Measure::BufferBegin(&m_graphics, static_cast<VkCommandBuffer>(m_command.m_buffer), true); // (f0)
	if (GpuTiempo::On()) { // (gpu-tiempo: marca de inicio; nada si KYTY_TECHO apagado)
		static const bool init = [this] {
			const auto& d = VULKAN_HPP_DEFAULT_DISPATCHER;
			GpuTiempo::Init(static_cast<VkDevice>(m_graphics.device), static_cast<VkPhysicalDevice>(m_graphics.physical_device),
			                m_graphics.queue_family, m_graphics.GetPhysicalDeviceProperties().limits.timestampPeriod,
			                d.vkCmdWriteTimestamp, d.vkGetQueryPoolResults, d.vkResetQueryPool, d.vkCreateQueryPool,
			                d.vkGetPhysicalDeviceQueueFamilyProperties);
			return true;
		}();
		(void)init;
		GpuTiempo::Begin(static_cast<VkCommandBuffer>(m_command.m_buffer), true);
	}
	if (Cola1::On()) { // (cola1: su pool de marcas, una vez; solo mide)
		static const bool init = [this] {
			const auto& d = VULKAN_HPP_DEFAULT_DISPATCHER;
			// (cola1-sin-vaciar, 12-10) Lectura y reinicio de las marcas en el host con el dispatcher DIRECTO: por el
			// envuelto, cada vkGetQueryPoolResults/vkResetQueryPool de GpuPoll vaciaba Kyty.Record (BeforeDirect -> Drain).
			// Log 20261210-115638-570 (KYTY_COLA1=1): [esperas-render] grabador ~200 ms cada 5 s y [fps] record 0.75 ms/fot,
			// frente a 0.1 ms / 0.00 sin COLA1 (log 20261210-105128-477, mismo sitio). Solo se leen/reinician consultas cuya
			// marca ya esta en la GPU (disponibles) o perdidas 2 s: ningun paquete sin reproducir las nombra. La marca
			// (vkCmdWriteTimestamp) sigue grabada en orden. KYTY_COLA1_VACIAR=1: como antes.
			const char* v       = std::getenv("KYTY_COLA1_VACIAR");
			const bool  vaciar  = v != nullptr && v[0] == '1';
#ifdef KYTY_LOCAL_VULKAN_RECORDING
			const auto& host    = vaciar ? d : LocalVulkanRecording::DirectDispatch();
#else
			const auto& host    = d;
#endif
			std::printf("[cola1] lectura de marcas %s\n", vaciar ? "vaciando el grabador (KYTY_COLA1_VACIAR=1, como antes)"
			                                                     : "directa, sin vaciar el grabador (cola1-sin-vaciar)");
			Cola1::InitGpu(static_cast<VkDevice>(m_graphics.device), static_cast<VkPhysicalDevice>(m_graphics.physical_device),
			               m_graphics.queue_family, m_graphics.GetPhysicalDeviceProperties().limits.timestampPeriod,
			               d.vkCmdWriteTimestamp, host.vkGetQueryPoolResults, host.vkResetQueryPool, d.vkCreateQueryPool,
			               d.vkGetPhysicalDeviceQueueFamilyProperties);
			return true;
		}();
		(void)init;
	}
	if (MedirCull::On()) { // (medir-cull: su pool de marcas y la calibracion, una vez; solo mide)
		static const bool init = [this] {
			const auto& d   = VULKAN_HPP_DEFAULT_DISPATCHER;
			const int   ext = MedirCull::g_ext_cal.load(std::memory_order_relaxed);
			const PFN_vkGetCalibratedTimestampsKHR cal =
			    ext == 1 ? d.vkGetCalibratedTimestampsKHR
			             : ext == 2 ? reinterpret_cast<PFN_vkGetCalibratedTimestampsKHR>(d.vkGetCalibratedTimestampsEXT) : nullptr;
			MedirCull::InitGpu(static_cast<VkDevice>(m_graphics.device), static_cast<VkPhysicalDevice>(m_graphics.physical_device),
			                   m_graphics.queue_family, m_graphics.GetPhysicalDeviceProperties().limits.timestampPeriod,
			                   d.vkCmdWriteTimestamp, d.vkGetQueryPoolResults, d.vkResetQueryPool, d.vkCreateQueryPool,
			                   d.vkGetPhysicalDeviceQueueFamilyProperties, cal);
			return true;
		}();
		(void)init;
	}
	LiveTrace::g_mark_command = static_cast<VkCommandBuffer>(m_command.m_buffer);
	return m_command;
}

#ifdef KYTY_LOCAL_VULKAN_RECORDING
namespace {
// ---- (subida-timeline, KYTY_SUBIDA_TIMELINE=1; A/B, off by default) Log 20261204-000615-013 ([grabador-lento]): the
// deferred submit's AsyncUpload::Wait held Kyty.Record 16.5 ms (also 41.3, 14.0, 8.3, 7.9, 5.4 ms), vkQueueSubmit
// itself 0.02-0.30 ms, the queue lock 0; the render thread then waited 16.6 ms to drain the worker (a 37 ms frame,
// the game's readback fault behind it). With this on, a submit whose staging copies are not done yet waits for them
// on the GPU: a timeline semaphore the upload side signals from the host (vkSignalSemaphore) at each published done
// sequence, added to the submit's waits; the worker goes on at once. The CPU wait stays when the submit has no free
// wait slot or the semaphore could not be made.
namespace SubidaTl {
inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_SUBIDA_TIMELINE");
		return v == nullptr || *v != '0'; // (04/12) encendido por defecto: probado sin texturas rotas (log 20261204-023716-213)
	}();
	return on;
}
VkDevice             g_device = VK_NULL_HANDLE;
VkSemaphore          g_sem    = VK_NULL_HANDLE;
std::mutex           g_mutex;
uint64_t             g_signaled = 0;
std::atomic<uint64_t> g_gpu_waits {0}, g_cpu_waits {0};
void Hook(uint64_t done) {
	const std::lock_guard lock(g_mutex);
	if (done <= g_signaled || g_sem == VK_NULL_HANDLE) return;
	VkSemaphoreSignalInfo info {};
	info.sType     = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO;
	info.semaphore = g_sem;
	info.value     = done;
	if (VULKAN_HPP_DEFAULT_DISPATCHER.vkSignalSemaphore(g_device, &info) == VK_SUCCESS) g_signaled = done;
}
// Render thread: the semaphore (made at the first call; null: not available).
VkSemaphore Get(VkDevice device) {
	static bool tried = false;
	if (tried) return g_sem;
	tried = true;
	VkSemaphoreTypeCreateInfo type {};
	type.sType         = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
	type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
	const uint64_t done = AsyncUpload::Get().Done();
	type.initialValue   = done;
	VkSemaphoreCreateInfo info {};
	info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
	info.pNext = &type;
	VkSemaphore sem = VK_NULL_HANDLE;
	if (VULKAN_HPP_DEFAULT_DISPATCHER.vkCreateSemaphore(device, &info, nullptr, &sem) != VK_SUCCESS) sem = VK_NULL_HANDLE;
	{
		const std::lock_guard lock(g_mutex);
		g_device = device, g_sem = sem, g_signaled = done;
	}
	if (sem != VK_NULL_HANDLE) {
		AsyncUpload::g_done_hook.store(&Hook, std::memory_order_release);
		Hook(AsyncUpload::Get().Done()); // (a sequence published before the hook was in)
	}
	std::printf("[subida-timeline] KYTY_SUBIDA_TIMELINE=1: %s\n",
	            sem != VK_NULL_HANDLE ? "ON - los envios diferidos esperan a Kyty.Upload en la GPU (semaforo timeline), no en Kyty.Record"
	                                  : "no se pudo crear el semaforo: espera en la CPU como siempre");
	std::fflush(stdout);
	return sem;
}
} // namespace SubidaTl

// vkEndCommandBuffer + vkQueueSubmit executed by the recording worker, in order with
// the commands it has replayed. The tick is assigned on the producer as before.
struct DeferredSubmit {
	VkCommandBuffer      commands[CommandScheduler::MaxSubmitEntries];
	bool                 ended[CommandScheduler::MaxSubmitEntries]; // recorded and ended on another thread
	uint32_t             count;
	VkQueue              queue;
	Common::Mutex*       queue_mutex;
	uint32_t             waits, signals;
	VkSemaphore          wait_semaphores[SubmitInfo::MaxSemaphores];
	uint64_t             wait_ticks[SubmitInfo::MaxSemaphores];
	VkPipelineStageFlags wait_stages[SubmitInfo::MaxSemaphores];
	VkSemaphore          signal_semaphores[SubmitInfo::MaxSemaphores];
	uint64_t             signal_ticks[SubmitInfo::MaxSemaphores];
	uint64_t             tick;
	uint64_t             upload_sequence; // KYTY_ASYNC_UPLOAD copies these buffers read
	uint32_t             timestamp_slot;  // live trace (the last buffer the stream ends)
	std::atomic<uint64_t>* driver_tick;   // CommandScheduler::m_driver_tick (GpuBusy)
	void*                gt_rec[CommandScheduler::MaxSubmitEntries]; // (alimenta) gpu-tiempo records (nullptr: none)
	VkDevice             device; // (alimenta, KYTY_ALIMENTA_FIX=2: vkGetSemaphoreCounterValue)
	uint32_t             caller_waits; // (alimenta) the first waits came from the caller (may be binary: never left out)
};
// ---- (envio-junto, KYTY_ENVIO_JUNTO; local/envio-junto.h) Entregas guardadas por el grabador (solo su hilo: thread_local
// del trabajador de cada flujo) y dadas juntas en una vkQueueSubmit, un VkSubmitInfo por entrega, en orden.
namespace Junto {
constexpr uint32_t MaxLotes = 8;
struct Lote {
	VkCommandBuffer               commands[CommandScheduler::MaxSubmitEntries];
	uint32_t                      count;
	VkSemaphore                   w_sem[SubmitInfo::MaxSemaphores];
	uint64_t                      w_val[SubmitInfo::MaxSemaphores];
	VkPipelineStageFlags          w_stage[SubmitInfo::MaxSemaphores];
	uint32_t                      w_n;
	VkSemaphore                   s_sem[SubmitInfo::MaxSemaphores];
	uint64_t                      s_val[SubmitInfo::MaxSemaphores];
	uint32_t                      s_n;
	uint64_t                      tick;
	std::atomic<uint64_t>*        driver_tick;
	void*                         gt_rec[CommandScheduler::MaxSubmitEntries];
	VkTimelineSemaphoreSubmitInfo timeline;
};
struct Guardado {
	Lote                          lotes[MaxLotes];
	uint32_t                      n = 0;
	VkQueue                       queue       = VK_NULL_HANDLE;
	Common::Mutex*                queue_mutex = nullptr;
	const vk::detail::DispatchLoaderDynamic* dispatch = nullptr;
	std::chrono::steady_clock::time_point    desde {};
	// La ultima entrega dada al driver: su semaforo y tick (la GPU ya la acabo = sin trabajo: no guardar).
	VkSemaphore last_sem  = VK_NULL_HANDLE;
	uint64_t    last_tick = 0;
	VkDevice    device    = VK_NULL_HANDLE;
};
thread_local Guardado t_g;
std::atomic<int64_t>  g_informe_ns {0};

void Informe() {
	const int64_t now = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	int64_t       prev = g_informe_ns.load(std::memory_order_relaxed);
	if (prev == 0) { g_informe_ns.compare_exchange_strong(prev, now); return; }
	if (now - prev < 5'000'000'000LL || !g_informe_ns.compare_exchange_strong(prev, now)) return;
	auto&          c = EnvioJunto::g_c;
	const uint64_t e = c.entregas.exchange(0), l = c.llamadas.exchange(0);
	std::printf("[envio-junto] %s 5 s: entregas %llu, llamadas vkQueueSubmit %llu (%.2f entregas por llamada); entregado lo guardado por: "
	            "fin de trozos %llu, otro paquete diferido %llu, GPU sin trabajo %llu, 8 lotes %llu, 1 ms %llu, espera a Kyty.Upload %llu\n",
	            EnvioJunto::On() ? "ENCENDIDO" : "apagado", static_cast<unsigned long long>(e), static_cast<unsigned long long>(l),
	            l != 0 ? static_cast<double>(e) / static_cast<double>(l) : 0.0,
	            static_cast<unsigned long long>(c.fin_trozo.exchange(0)), static_cast<unsigned long long>(c.otro_paquete.exchange(0)),
	            static_cast<unsigned long long>(c.gpu_libre.exchange(0)), static_cast<unsigned long long>(c.lleno.exchange(0)),
	            static_cast<unsigned long long>(c.tiempo.exchange(0)), static_cast<unsigned long long>(c.subida.exchange(0)));
	std::fflush(stdout);
}

// Da al driver todo lo guardado (en orden) con una sola vkQueueSubmit. Solo el hilo del grabador que lo guardo.
void Entregar() {
	auto& g = t_g;
	if (g.n == 0) return;
	VkSubmitInfo infos[MaxLotes] {};
	for (uint32_t b = 0; b < g.n; ++b) {
		auto& lote                              = g.lotes[b];
		lote.timeline                           = {};
		lote.timeline.sType                     = VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO;
		lote.timeline.waitSemaphoreValueCount   = lote.w_n;
		lote.timeline.pWaitSemaphoreValues      = lote.w_val;
		lote.timeline.signalSemaphoreValueCount = lote.s_n;
		lote.timeline.pSignalSemaphoreValues    = lote.s_val;
		auto& info                = infos[b];
		info.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		info.pNext                = &lote.timeline;
		info.waitSemaphoreCount   = lote.w_n;
		info.pWaitSemaphores      = lote.w_sem;
		info.pWaitDstStageMask    = lote.w_stage;
		info.commandBufferCount   = lote.count;
		info.pCommandBuffers      = lote.commands;
		info.signalSemaphoreCount = lote.s_n;
		info.pSignalSemaphores    = lote.s_sem;
	}
	VkResult result;
	{
		std::optional<EsperaHilos::Espera> espera_cola;
		espera_cola.emplace("cerrojo de la cola grafica (queue_mutex)"); // (espera-hilos)
		Common::LockGuard lock(*g.queue_mutex);
		espera_cola.reset();
		const EsperaHilos::Cerrojo cerrojo_cola("queue_mutex"); // (espera-hilos)
		Blackbox::InFlightScope    in_submit(Blackbox::g_submits);
		result = g.dispatch->vkQueueSubmit(g.queue, g.n, infos, VK_NULL_HANDLE);
	}
	if (result != VK_SUCCESS) {
		if (result == VK_ERROR_DEVICE_LOST) DeviceFault::Report();
		EXIT("deferred vkQueueSubmit (envio-junto, %u lotes) failed: %d, tick=%" PRIu64 "\n", g.n, static_cast<int>(result),
		     g.lotes[0].tick);
	}
	EnvioJunto::g_c.llamadas.fetch_add(1, std::memory_order_relaxed);
	const bool    medir = Alimenta::Medir();
	const int64_t now   = medir ? Alimenta::NowNs() : 0;
	for (uint32_t b = 0; b < g.n; ++b) {
		const auto& lote = g.lotes[b];
		lote.driver_tick->store(lote.tick, std::memory_order_release);
		if (medir)
			for (uint32_t i = 0; i < lote.count; ++i) GpuTiempo::Handed(lote.gt_rec[i], now, lote.w_n != 0);
		for (uint32_t i = 0; i < lote.s_n; ++i)
			if (lote.s_val[i] == lote.tick) g.last_sem = lote.s_sem[i], g.last_tick = lote.tick;
		LocalVulkanRecording::NoteDeferredSubmitDone();
	}
	g.n = 0;
	Informe();
}
void EntregarPor(std::atomic<uint64_t>& motivo) {
	if (t_g.n == 0) return;
	motivo.fetch_add(1, std::memory_order_relaxed);
	Entregar();
}
// (Kyty.Record) antes de otro paquete diferido / al acabar el ultimo trozo publicado.
void AntesDeOtro() { EntregarPor(EnvioJunto::g_c.otro_paquete); }
void FinDeTrozos() { EntregarPor(EnvioJunto::g_c.fin_trozo); }
} // namespace Junto

void ReplaySubmit(std::span<const LocalVulkanRecording::Segment> segments,
                  const vk::detail::DispatchLoaderDynamic& dispatch) {
	const auto& submit = *static_cast<const DeferredSubmit*>(segments[0].data);
	// (grabador-lento) the phases' times, for the worker's [grabador-lento] line (4 clock reads per submit).
	using Reloj           = std::chrono::steady_clock;
	const auto fase_us    = [](Reloj::time_point a, Reloj::time_point b) {
        return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(b - a).count());
	};
	const bool medir = Alimenta::Medir();
	if (medir) { // (alimenta: the worker reached this submission)
		const int64_t now = Alimenta::NowNs();
		for (uint32_t i = 0; i < submit.count; ++i) GpuTiempo::Worker(submit.gt_rec[i], now);
	}
	// (envio-junto) Guardar solo en el hilo del grabador; esperar a Kyty.Upload con algo guardado: entregarlo antes.
	const bool junto = LocalVulkanRecording::OnRecordingWorker() && EnvioJunto::On();
	if (junto) LocalVulkanRecording::SetHeldHooks(ReplaySubmit, Junto::AntesDeOtro, Junto::FinDeTrozos);
	if (Junto::t_g.n != 0 && (!junto || Junto::t_g.queue != submit.queue ||
	                          (submit.upload_sequence != 0 && AsyncUpload::Get().Done() < submit.upload_sequence)))
		Junto::EntregarPor(EnvioJunto::g_c.subida);
	const auto t_upload0 = Reloj::now();
	AsyncUpload::Wait(submit.upload_sequence);
	const auto t_upload1 = Reloj::now();
	LiveTrace::Event(LiveTrace::GpuSubmit, submit.tick, 1);
	for (uint32_t i = 0; i < submit.count; ++i) {
		if (submit.ended[i]) continue;
		if (submit.timestamp_slot != UINT32_MAX && i + 1 == submit.count && LiveTrace::g_timestamp_pool != nullptr) {
			dispatch.vkCmdWriteTimestamp(submit.commands[i], VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
			                             static_cast<VkQueryPool>(LiveTrace::g_timestamp_pool),
			                             submit.timestamp_slot * 2u + 1u);
			LiveTrace::g_tick_slot[submit.tick % LiveTrace::TimestampSlots].store(submit.timestamp_slot + 1u,
			                                                                        std::memory_order_release);
		}
		if (dispatch.vkEndCommandBuffer(submit.commands[i]) != VK_SUCCESS) {
			EXIT("deferred vkEndCommandBuffer failed, tick=%" PRIu64 "\n", submit.tick);
		}
	}
	// (alimenta, KYTY_ALIMENTA_FIX=2) A timeline wait whose value the semaphore has already reached orders nothing, but a
	// submission that carries waits goes through the OS scheduler's wait path (WDDM monitored fences) before the GPU may
	// start it. Waits already met when the worker submits (lane waits, the upload timeline of subida-timeline, a
	// WaitBeforeNextSubmit value) are left out; a wait not met stays. Same order, same dependencies.
	const int fix_esperas = Alimenta::Fix();
	VkSemaphore          w_sem[SubmitInfo::MaxSemaphores];
	uint64_t             w_val[SubmitInfo::MaxSemaphores];
	VkPipelineStageFlags w_stage[SubmitInfo::MaxSemaphores];
	uint32_t             w_n = 0;
	for (uint32_t i = 0; i < submit.waits; ++i) {
		if (fix_esperas == 2 && i >= submit.caller_waits && dispatch.vkGetSemaphoreCounterValue != nullptr) {
			uint64_t value = 0;
			if (dispatch.vkGetSemaphoreCounterValue(submit.device, submit.wait_semaphores[i], &value) == VK_SUCCESS &&
			    value >= submit.wait_ticks[i])
				continue;
		}
		w_sem[w_n] = submit.wait_semaphores[i], w_val[w_n] = submit.wait_ticks[i], w_stage[w_n] = submit.wait_stages[i];
		++w_n;
	}
	if (medir) {
		const int c = fix_esperas != 0 ? 1 : 0;
		Alimenta::g_entregas[c].fetch_add(1, std::memory_order_relaxed);
		Alimenta::g_esperas[c].fetch_add(submit.waits, std::memory_order_relaxed);
		Alimenta::g_quitadas[c].fetch_add(submit.waits - w_n, std::memory_order_relaxed);
	}
	VkTimelineSemaphoreSubmitInfo timeline {};
	timeline.sType                     = VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO;
	timeline.waitSemaphoreValueCount   = w_n;
	timeline.pWaitSemaphoreValues      = w_val;
	timeline.signalSemaphoreValueCount = submit.signals;
	timeline.pSignalSemaphoreValues    = submit.signal_ticks;
	VkSubmitInfo info {};
	info.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	info.pNext                = &timeline;
	info.waitSemaphoreCount   = w_n;
	info.pWaitSemaphores      = w_sem;
	info.pWaitDstStageMask    = w_stage;
	info.commandBufferCount   = submit.count;
	info.pCommandBuffers      = submit.commands;
	info.signalSemaphoreCount = submit.signals;
	info.pSignalSemaphores    = submit.signal_semaphores;
	for (uint32_t i = 0; i < submit.signals; ++i) {
		if (submit.signal_ticks[i] != submit.tick) continue;
		DeviceFault::NoteSubmit((uint64_t)(submit.signal_semaphores[i]), submit.tick, submit.commands, submit.count, // NOLINT
		                        submit.wait_semaphores, submit.wait_ticks, submit.waits);
		break;
	}
	if (junto) { // (envio-junto) guardar esta entrega tal cual (mismas esperas, senales, buffers); entregar si toca
		auto& g    = Junto::t_g;
		auto& lote = g.lotes[g.n];
		lote.count = submit.count;
		std::copy_n(submit.commands, submit.count, lote.commands);
		std::copy_n(submit.gt_rec, submit.count, lote.gt_rec);
		lote.w_n = w_n;
		std::copy_n(w_sem, w_n, lote.w_sem);
		std::copy_n(w_val, w_n, lote.w_val);
		std::copy_n(w_stage, w_n, lote.w_stage);
		lote.s_n = submit.signals;
		std::copy_n(submit.signal_semaphores, submit.signals, lote.s_sem);
		std::copy_n(submit.signal_ticks, submit.signals, lote.s_val);
		lote.tick        = submit.tick;
		lote.driver_tick = submit.driver_tick;
		if (g.n == 0) g.desde = Reloj::now();
		g.queue       = submit.queue;
		g.queue_mutex = submit.queue_mutex;
		g.dispatch    = &dispatch;
		g.device      = submit.device;
		++g.n;
		EnvioJunto::g_c.entregas.fetch_add(1, std::memory_order_relaxed);
		// Guardar solo si el grabador va retrasado (el siguiente trozo ya esta publicado: se reproduce ya) y la GPU
		// aun tiene trabajo de antes (si no, esperaria por nada).
		bool gpu_ocupada = false;
		if (g.last_sem != VK_NULL_HANDLE && dispatch.vkGetSemaphoreCounterValue != nullptr) {
			uint64_t value = 0;
			gpu_ocupada    = dispatch.vkGetSemaphoreCounterValue(g.device, g.last_sem, &value) == VK_SUCCESS && value < g.last_tick;
		}
		if (!gpu_ocupada) Junto::EntregarPor(EnvioJunto::g_c.gpu_libre);
		else if (g.n >= Junto::MaxLotes) Junto::EntregarPor(EnvioJunto::g_c.lleno);
		else if (Reloj::now() - g.desde >= std::chrono::milliseconds(1)) Junto::EntregarPor(EnvioJunto::g_c.tiempo);
		else if (!LocalVulkanRecording::MorePublished()) Junto::EntregarPor(EnvioJunto::g_c.fin_trozo);
		LocalVulkanRecording::NoteSubmitPhases(fase_us(t_upload0, t_upload1), fase_us(t_upload1, Reloj::now()), 0, 0);
		return;
	}
	VkResult result;
	const auto t_lock0 = Reloj::now();
	auto       t_lock1 = t_lock0;
	{
		std::optional<EsperaHilos::Espera> espera_cola;
		espera_cola.emplace("cerrojo de la cola grafica (queue_mutex)"); // (espera-hilos)
		Common::LockGuard       lock(*submit.queue_mutex);
		espera_cola.reset();
		t_lock1 = Reloj::now();
		const EsperaHilos::Cerrojo cerrojo_cola("queue_mutex"); // (espera-hilos)
		Blackbox::InFlightScope in_submit(Blackbox::g_submits); // (the black box: a submit that does not return)
		result = dispatch.vkQueueSubmit(submit.queue, 1, &info, VK_NULL_HANDLE);
	}
	LocalVulkanRecording::NoteSubmitPhases(fase_us(t_upload0, t_upload1), fase_us(t_upload1, t_lock0), fase_us(t_lock0, t_lock1),
	                                       fase_us(t_lock1, Reloj::now()));
	if (result != VK_SUCCESS) {
		if (result == VK_ERROR_DEVICE_LOST) DeviceFault::Report();
		EXIT("deferred vkQueueSubmit failed: %d, tick=%" PRIu64 "\n", static_cast<int>(result), submit.tick);
	}
	submit.driver_tick->store(submit.tick, std::memory_order_release);
	if (medir) { // (alimenta: vkQueueSubmit returned)
		const int64_t now = Alimenta::NowNs();
		for (uint32_t i = 0; i < submit.count; ++i) GpuTiempo::Handed(submit.gt_rec[i], now, w_n != 0);
	}
	LocalVulkanRecording::NoteDeferredSubmitDone();
}
// A recorded buffer dropped before submission, in order with the commands replayed into it.
void ReplayDiscard(std::span<const LocalVulkanRecording::Segment> segments,
                   const vk::detail::DispatchLoaderDynamic& dispatch) {
	const auto command = *static_cast<const VkCommandBuffer*>(segments[0].data);
	DeviceFault::NoteDiscard(command);
	if (dispatch.vkResetCommandBuffer(command, 0) != VK_SUCCESS) {
		EXIT("deferred vkResetCommandBuffer failed\n");
	}
}
} // namespace
#endif

vk::CommandBuffer CommandScheduler::UploadPrologue(uint64_t last_dirty, uint64_t written_serial) {
	if (t_recorder != nullptr || kyty_local_upload_prologue.load(std::memory_order_relaxed) == 0 ||
	    m_command.IsInvalid() || last_dirty > m_command_clock || written_serial == m_command_serial)
		return nullptr;
	if (m_prologue.IsInvalid()) {
		// (Committed for the open buffer's submission: the pool reuses it once that completes.)
		m_prologue.m_buffer = m_command_pool.Commit();
		m_prologue.Begin();
		F0Measure::BufferBegin(&m_graphics, static_cast<VkCommandBuffer>(m_prologue.m_buffer), false); // (f0)
		if (GpuTiempo::On()) GpuTiempo::Begin(static_cast<VkCommandBuffer>(m_prologue.m_buffer), false); // (gpu-tiempo)
		// The copies after everything submitted before (which may read or write their destinations).
		VulkanMemoryBarrier before {};
		before.srcAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
		before.dstAccessMask = vk::AccessFlagBits::eTransferWrite;
		m_prologue.Handle().pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands, vk::PipelineStageFlagBits::eTransfer,
		                                    {}, 1, &before, 0, nullptr, 0, nullptr);
	}
	return m_prologue.Handle();
}

CommandScheduler::SubmitEntry CommandScheduler::ClosePrologue() {
	if (m_prologue_hook) m_prologue_hook(m_prologue.Handle());
	// Everything after the copies (the open buffer's commands) sees them.
	VulkanMemoryBarrier after {};
	after.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
	after.dstAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
	m_prologue.Handle().pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eAllCommands, {},
	                                    1, &after, 0, nullptr, 0, nullptr);
	const SubmitEntry entry {m_prologue.m_buffer, false, UINT32_MAX};
	m_prologue.m_buffer = nullptr;
	return entry;
}

uint64_t CommandScheduler::Submit(SubmitInfo submit) {
	if (t_recorder != nullptr) throw RecorderRefusal {"Submit"};
	EXIT_IF(m_command.IsInvalid());
	m_command.EndRendering();
	if (m_epilogue_hook) m_epilogue_hook(m_command); // (KYTY_FEEDBACK_BATCH)
	// A compute chain's pending barrier closes this buffer (left pending, the next Begin recorded it into a buffer
	// that had not begun).
	(void)m_command.Handle();
	std::array<SubmitEntry, 2> entries {};
	size_t                     n = 0;
	if (!m_prologue.IsInvalid()) entries[n++] = ClosePrologue();
	entries[n++]          = {m_command.m_buffer, false, m_command.m_timestamp_slot};
	const auto tick       = SubmitBuffers({entries.data(), n}, submit);
	m_command.m_buffer    = nullptr;
	m_recorded_dispatches = 0;
	m_recorded_draws      = 0;
	m_flush_deferred      = false;
	CullFlush::g_want.store(false, std::memory_order_relaxed); // (cull-flush: the writer went with this one)
	CullFlush::g_want_age.store(UINT64_MAX, std::memory_order_relaxed);
	return tick;
}

void CommandScheduler::WaitBeforeNextSubmit(vk::Semaphore semaphore, uint64_t value) {
	// (One semaphore at a time: a later value of the same one replaces the earlier; another one is waited for now.)
	if (m_next_wait_semaphore == semaphore) {
		m_next_wait_value = std::max(m_next_wait_value, value);
		return;
	}
	if (m_next_wait_semaphore != nullptr) {
		vk::SemaphoreWaitInfo wait {};
		wait.semaphoreCount = 1;
		wait.pSemaphores    = &m_next_wait_semaphore;
		wait.pValues        = &m_next_wait_value;
		EXIT_NOT_IMPLEMENTED(m_graphics.device.waitSemaphores(&wait, UINT64_MAX) != vk::Result::eSuccess);
	}
	m_next_wait_semaphore = semaphore;
	m_next_wait_value     = value;
}

uint64_t CommandScheduler::SubmitBuffers(std::span<const SubmitEntry> entries_in, SubmitInfo submit) {
	// (corte-lote) The carried buffers go first, in this submission (their tick: this one). Never more than fit: the
	// carry leaves room for a Submit's two; SubmitRecorded takes them into its first batch itself.
	std::array<SubmitEntry, MaxSubmitEntries> merged {};
	std::span<const SubmitEntry>              entries = entries_in;
	if (m_carry_n != 0) {
		EXIT_IF(m_carry_n + entries_in.size() > MaxSubmitEntries);
		std::copy_n(m_carry.begin(), m_carry_n, merged.begin());
		std::copy(entries_in.begin(), entries_in.end(), merged.begin() + static_cast<ptrdiff_t>(m_carry_n));
		entries   = {merged.data(), m_carry_n + entries_in.size()};
		m_carry_n = 0;
		g_lote.merged_submits.fetch_add(1, std::memory_order_relaxed);
	}
	if (F0Measure::On()) // (f0: the end stamps, recorded before the buffers end)
		for (const auto& entry: entries) F0Measure::BufferSubmit(static_cast<VkCommandBuffer>(entry.buffer), entry.ended, m_lane);
	std::array<void*, MaxSubmitEntries> gt_rec {}; // (alimenta: the records, for the time vkQueueSubmit returns)
	if (GpuTiempo::On()) { // (gpu-tiempo: marcas de fin, antes de cerrar los buffers)
		const int64_t hold = m_presenter ? 0 : Alimenta::t_hold_ns;
		for (size_t i = 0; i < entries.size(); ++i)
			gt_rec[i] = GpuTiempo::Submit(static_cast<VkCommandBuffer>(entries[i].buffer), entries[i].ended, hold);
	}
	if (!m_presenter) Alimenta::t_hold_ns = 0; // (alimenta: the open buffer's hold ends with its submission)
	// (P5) Los ligados de texturas nativas pendientes, en un solo vkQueueBindSparse; esta entrega los espera (abajo).
	// (subida-presentador) No en el presentador: sus entregas no leen texturas nativas y su espera (al hilo de ligados)
	// paraba la presentacion; las entregas del hilo de render siguen esperandolos como siempre (su valor por planificador).
	[[maybe_unused]] const uint32_t caller_waits = submit.num_wait_semaphores; // (alimenta: the timeline waits are added below)
	if (!m_presenter) SparseFlushPendingBinds(m_graphics, *this);
	if (m_next_wait_semaphore != nullptr) {
		if (submit.num_wait_semaphores < SubmitInfo::MaxSemaphores) {
			submit.AddWait(m_next_wait_semaphore, m_next_wait_value);
		} else {
			vk::SemaphoreWaitInfo wait {};
			wait.semaphoreCount = 1;
			wait.pSemaphores    = &m_next_wait_semaphore;
			wait.pValues        = &m_next_wait_value;
			EXIT_NOT_IMPLEMENTED(m_graphics.device.waitSemaphores(&wait, UINT64_MAX) != vk::Result::eSuccess);
		}
		m_next_wait_semaphore = nullptr;
	}
	// The work may run once submitted: the pages it writes are read-protected first (PROT-LOTE: by the worker).
	PageManager::FlushDeferredProtectionAtSubmit();
	EXIT_IF(submit.num_wait_semaphores > SubmitInfo::MaxSemaphores ||
	        submit.num_signal_semaphores >= SubmitInfo::MaxSemaphores);
	EXIT_IF(m_graphics.queue == nullptr || entries.empty() || entries.size() > MaxSubmitEntries);

#ifdef KYTY_LOCAL_VULKAN_RECORDING
	if (LocalVulkanRecording::DeferredSubmitEnabled()) {
		DeferredSubmit deferred {};
		// This thread alone allocates ticks and the worker submits them in stream order: no queue
		// lock here (it only waited for the worker's vkQueueSubmit, 1.2% of the render thread).
		AddLaneWaits(submit);
		deferred.tick = m_master.NextTick(m_lane);
		submit.AddSignal(m_master.Handle(m_lane), deferred.tick);
		// (prisa1) El buffer que lleva la etiqueta del ultimo cull: su tick, para medir cuando lo acaba la GPU.
		if (Serie1::PrisaAb())
			Serie1::PrisaSubmitted(deferred.tick, &m_master, [](void* m, uint64_t t) { static_cast<MasterSemaphore*>(m)->Wait(t); });
		if (m_lanes) LaneSync::g_cur_tick = deferred.tick + 1;
		deferred.count          = static_cast<uint32_t>(entries.size());
		deferred.timestamp_slot = UINT32_MAX;
		deferred.driver_tick    = &m_driver_tick;
		for (size_t i = 0; i < entries.size(); ++i) {
			deferred.commands[i] = entries[i].buffer;
			deferred.ended[i]    = entries[i].ended;
			deferred.gt_rec[i]   = gt_rec[i];
			deferred.device      = static_cast<VkDevice>(m_graphics.device);
			deferred.caller_waits = caller_waits;
			if (!entries[i].ended) deferred.timestamp_slot = entries[i].timestamp_slot;
		}
		deferred.upload_sequence = AsyncUpload::SubmitSequence();
		// (subida-timeline) copies still pending: the GPU waits for them, not Kyty.Record.
		bool tl_wait = false;
		if (SubidaTl::On() && deferred.upload_sequence != 0 && AsyncUpload::Get().Done() < deferred.upload_sequence) {
			const VkSemaphore sem = SubidaTl::Get(static_cast<VkDevice>(m_graphics.device));
			if (sem != VK_NULL_HANDLE && submit.num_wait_semaphores < SubmitInfo::MaxSemaphores) {
				const uint32_t w            = submit.num_wait_semaphores;
				deferred.wait_semaphores[w] = sem;
				deferred.wait_ticks[w]      = deferred.upload_sequence;
				deferred.wait_stages[w]     = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
				deferred.upload_sequence    = 0;
				tl_wait                     = true;
				SubidaTl::g_gpu_waits.fetch_add(1, std::memory_order_relaxed);
			} else {
				SubidaTl::g_cpu_waits.fetch_add(1, std::memory_order_relaxed);
			}
		}
		deferred.queue           = m_lane == 1 ? m_graphics.compute_queue : m_graphics.queue;
		deferred.queue_mutex     = &m_graphics.queue_mutex;
		deferred.waits           = submit.num_wait_semaphores;
		deferred.signals         = submit.num_signal_semaphores;
		if (tl_wait) ++deferred.waits; // (subida-timeline: the wait added above, after the submit's own)
		for (uint32_t i = 0; i < submit.num_wait_semaphores; ++i) {
			deferred.wait_semaphores[i] = submit.wait_semaphores[i];
			deferred.wait_ticks[i]      = submit.wait_ticks[i];
			deferred.wait_stages[i]     = static_cast<VkPipelineStageFlags>(submit.wait_stages[i]);
		}
		for (uint32_t i = 0; i < deferred.signals; ++i) {
			deferred.signal_semaphores[i] = submit.signal_semaphores[i];
			deferred.signal_ticks[i]      = submit.signal_ticks[i];
		}
		const LocalVulkanRecording::Segment segments[] {{&deferred, sizeof(deferred)}};
		LocalVulkanRecording::NoteDeferredSubmitQueued();
		if (!LocalVulkanRecording::EnqueueDeferred(ReplaySubmit, segments, true)) {
			// Keep order: everything recorded so far, then this exact submit.
			LocalVulkanRecording::Drain();
			ReplaySubmit(segments, VULKAN_HPP_DEFAULT_DISPATCHER);
		}
		LiveTrace::Event(LiveTrace::GpuSubmit, deferred.tick);
		return deferred.tick;
	}
#endif
	std::array<vk::CommandBuffer, MaxSubmitEntries> buffers {};
	for (size_t i = 0; i < entries.size(); ++i) {
		buffers[i] = entries[i].buffer;
		if (!entries[i].ended) EXIT_NOT_IMPLEMENTED(buffers[i].end() != vk::Result::eSuccess);
	}
	auto& graphics = m_graphics;
	// (subida-presentador, KYTY_SUBIDA_PRESENTADOR=1 por defecto; =0 como antes) Esta entrega directa (sin grabador: el hilo
	// presentador, ver SetPresenter) esperaba en la CPU a TODAS las copias pendientes del trabajador de subida, que son del
	// hilo de render. Log 20261208-215509-693 (6f80198), llegada a Boletaria: 537 MB subidos en un fotograma, la unica espera
	// de Drain de esos 5 s 107 ms ("[upload] render thread drains that waited 1/s, 21.4 ms/s"; SLOW Frame upload_wait 106.1
	// ms), y el desvio de sync-pronto en 0 imagenes porque no es el anillo de staging (StreamBuffer::Map) sino esta espera.
	// El hilo de render nunca pasa por aqui con KYTY_DEFERRED_SUBMIT (sus entregas esperan a las copias en la GPU,
	// subida-timeline). Ahora: el presentador no espera (no lee nada de esas copias); cualquier otra entrega directa espera
	// en la GPU (el semaforo timeline de subida-timeline, si ya existe y hay hueco) en vez de en la CPU; si no, como antes.
	{
		static const bool presentador = [] {
			const char* v = std::getenv("KYTY_SUBIDA_PRESENTADOR");
			const bool  r = !(v != nullptr && v[0] == '0');
			std::printf("[subida-presentador] KYTY_SUBIDA_PRESENTADOR=%d: %s\n", r ? 1 : 0,
			            r ? "las entregas del presentador no esperan a las subidas del render; otras entregas directas esperan "
			                "en la GPU"
			              : "como antes (toda entrega directa espera en la CPU a todas las subidas)");
			std::fflush(stdout);
			return r;
		}();
		bool waited_on_gpu = false;
		if (presentador && m_presenter) {
			waited_on_gpu = true; // (nada que esperar)
			SubidaPresentador::g_saltadas.fetch_add(1, std::memory_order_relaxed);
		}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
		else if (const uint64_t sequence = AsyncUpload::SubmitSequence();
		         presentador && SubidaTl::On() && sequence != 0 && AsyncUpload::Get().Done() < sequence &&
		         submit.num_wait_semaphores + 2 <= SubmitInfo::MaxSemaphores) {
			VkSemaphore sem = VK_NULL_HANDLE;
			{
				const std::lock_guard lock(SubidaTl::g_mutex);
				sem = SubidaTl::g_sem; // (solo si ya existe: Get() lo crea el hilo de render)
			}
			if (sem != VK_NULL_HANDLE) {
				submit.AddWait(vk::Semaphore(sem), sequence, vk::PipelineStageFlagBits::eAllCommands);
				waited_on_gpu = true;
				SubidaPresentador::g_en_gpu.fetch_add(1, std::memory_order_relaxed);
			}
		}
#endif
		if (!waited_on_gpu) AsyncUpload::Drain();
	}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	// (espera-hilos, 11-30) The direct submit below goes through the recording layer, which drains the worker first: done
	// here, BEFORE the queue's lock, because the worker's deferred submits (ReplaySubmit) take that lock - a drain under it
	// (deferred submits still queued when the mode changed) was a deadlock. The same wait as before, not a new one.
	LocalVulkanRecording::Drain();
#endif

	vk::Result result;
	uint64_t   tick;
	{
		Common::LockGuard lock(graphics.queue_mutex);
		AddLaneWaits(submit);
		tick = m_master.NextTick(m_lane);
		submit.AddSignal(m_master.Handle(m_lane), tick);
		// (prisa1) El buffer que lleva la etiqueta del ultimo cull: su tick, para medir cuando lo acaba la GPU.
		if (Serie1::PrisaAb())
			Serie1::PrisaSubmitted(tick, &m_master, [](void* m, uint64_t t) { static_cast<MasterSemaphore*>(m)->Wait(t); });
		if (m_lanes) LaneSync::g_cur_tick = tick + 1;

		vk::TimelineSemaphoreSubmitInfo timeline_info {};
		timeline_info.waitSemaphoreValueCount   = submit.num_wait_semaphores;
		timeline_info.pWaitSemaphoreValues      = submit.wait_ticks.data();
		timeline_info.signalSemaphoreValueCount = submit.num_signal_semaphores;
		timeline_info.pSignalSemaphoreValues    = submit.signal_ticks.data();

		vk::SubmitInfo submit_info {};
		submit_info.pNext                = &timeline_info;
		submit_info.waitSemaphoreCount   = submit.num_wait_semaphores;
		submit_info.pWaitSemaphores      = submit.wait_semaphores.data();
		submit_info.pWaitDstStageMask    = submit.wait_stages.data();
		submit_info.commandBufferCount   = static_cast<uint32_t>(entries.size());
		submit_info.pCommandBuffers      = buffers.data();
		submit_info.signalSemaphoreCount = submit.num_signal_semaphores;
		submit_info.pSignalSemaphores    = submit.signal_semaphores.data();
#ifdef KYTY_LOCAL_VULKAN_RECORDING
		static_assert(sizeof(vk::CommandBuffer) == sizeof(VkCommandBuffer));
		DeviceFault::NoteSubmit((uint64_t)(static_cast<VkSemaphore>(m_master.Handle())), tick, // NOLINT
		                        reinterpret_cast<const VkCommandBuffer*>(buffers.data()),
		                        static_cast<uint32_t>(entries.size()),
		                        reinterpret_cast<const VkSemaphore*>(submit.wait_semaphores.data()), submit.wait_ticks.data(),
		                        submit.num_wait_semaphores);
#endif

		{
			Blackbox::InFlightScope in_submit(Blackbox::g_submits); // (the black box: a submit that does not return)
			result = (m_lane == 1 ? graphics.compute_queue : graphics.queue).submit(1, &submit_info, nullptr);
		}
		m_driver_tick.store(tick, std::memory_order_release);
	}
	if (Alimenta::Medir()) { // (alimenta)
		const int64_t now = Alimenta::NowNs();
		for (size_t i = 0; i < entries.size(); ++i) GpuTiempo::Handed(gt_rec[i], now, submit.num_wait_semaphores != 0);
	}

	if (result != vk::Result::eSuccess) {
		ReportVulkanFatal("vkQueueSubmit", result, tick, m_command.m_debug_op,
		                  m_command.m_debug_submit_id, m_command.m_debug_arg0,
		                  m_command.m_debug_arg1, m_command.m_debug_arg2, m_command.m_debug_arg3,
		                  m_command.m_debug_arg4);
	}
	EXIT_NOT_IMPLEMENTED(result != vk::Result::eSuccess);
	return tick;
}

std::unique_ptr<CommandScheduler::Recorder> CommandScheduler::CreateRecorder() {
	auto                      recorder = std::make_unique<Recorder>();
	vk::CommandPoolCreateInfo create {};
	create.queueFamilyIndex = m_graphics.queue_family;
	create.flags = vk::CommandPoolCreateFlagBits::eTransient | vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
	EXIT_NOT_IMPLEMENTED(m_graphics.device.createCommandPool(&create, nullptr, &recorder->pool) != vk::Result::eSuccess);
	recorder->command = std::unique_ptr<CommandBuffer>(new CommandBuffer(*this));
	return recorder;
}

void CommandScheduler::DestroyRecorder(std::unique_ptr<Recorder> recorder) {
	if (!recorder) return;
	for (const auto& [buffer, tick]: recorder->buffers)
		if (tick != UINT64_MAX && tick != 0) m_master.Wait(tick);
	m_graphics.device.destroyCommandPool(recorder->pool, nullptr);
}

void CommandScheduler::SetThreadRecorder(Recorder* recorder) noexcept {
	t_recorder = recorder;
}

CommandScheduler::Recorder* CommandScheduler::ThreadRecorder() noexcept {
	return t_recorder;
}

void CommandScheduler::BeginRecording(Recorder& recorder, HW::Context& registers, HW::UserConfig& user_config,
                                      HW::Shader& shaders) {
	auto& command = *recorder.command;
	command.Bind(registers, user_config, shaders);
	if (!command.IsInvalid()) return;
	// A buffer whose last submission completed, else a new one.
	size_t index = recorder.buffers.size();
	for (size_t i = 0; i < recorder.buffers.size(); ++i) {
		const auto tick = recorder.buffers[i].second;
		if (tick != UINT64_MAX && (tick == 0 || m_master.IsFree(tick))) {
			index = i;
			break;
		}
	}
	if (index == recorder.buffers.size()) {
		m_master.Refresh();
		for (size_t i = 0; i < recorder.buffers.size() && index == recorder.buffers.size(); ++i)
			if (recorder.buffers[i].second != UINT64_MAX && m_master.IsFree(recorder.buffers[i].second)) index = i;
	}
	if (index == recorder.buffers.size()) {
		vk::CommandBufferAllocateInfo allocate {};
		allocate.commandPool        = recorder.pool;
		allocate.level              = vk::CommandBufferLevel::ePrimary;
		allocate.commandBufferCount = 1;
		vk::CommandBuffer buffer;
		EXIT_NOT_IMPLEMENTED(m_graphics.device.allocateCommandBuffers(&allocate, &buffer) != vk::Result::eSuccess);
		recorder.buffers.emplace_back(buffer, 0);
	}
	recorder.buffers[index].second = UINT64_MAX;
	recorder.open                  = index;
	command.m_buffer               = recorder.buffers[index].first;
	command.Begin();
}

void CommandScheduler::EndRecording(Recorder& recorder) {
	auto& command = *recorder.command;
	if (command.IsInvalid()) return;
	command.EndRendering();
	(void)command.Handle(); // (a pending compute chain barrier)
	Recorder::Recorded recorded {.index = recorder.open, .timestamp_slot = command.m_timestamp_slot};
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	// Through a recording stream the commands are replayed later: the submission ends the buffer, in order.
	const bool streamed = LocalVulkanRecording::DeferredSubmitEnabled() && !recorder.own_thread;
#else
	const bool streamed = false;
#endif
	if (!streamed) {
		EXIT_NOT_IMPLEMENTED(command.m_buffer.end() != vk::Result::eSuccess);
		recorded.ended = true;
	}
	recorder.recorded.push_back(recorded);
	recorder.open    = SIZE_MAX;
	command.m_buffer = nullptr;
}

uint64_t CommandScheduler::SubmitRecorded(Recorder& recorder, size_t count, bool carry) {
	EXIT_IF(t_recorder != nullptr || !recorder.command->IsInvalid() || count > recorder.recorded.size());
	// This scheduler's open buffer first (its commands precede the recorded ones), its next one begun after them:
	// what is recorded into a buffer is fenced with the tick the buffer is submitted with (CurrentTick).
	CheckActive();
	const bool open = !m_command.IsInvalid();
	// (corte-lote, KYTY_CORTE_LOTE; local/corte.h) Each committed segment of a worker was one vkQueueSubmit (with the
	// open buffer before it): log 20261214-014811-513, heavy zone, 88 -> 134 submissions a frame and the GPU idle "ya en
	// la GPU y sin empezar" 0.77 -> 2.61 ms a frame ([alimenta]), eating the render thread's gain. While the GPU still
	// has a backlog (the DeferrableFlush rule) the open buffer and the recorded ones are carried, ended, into this
	// scheduler's next submission: same order, same tick (CurrentTick does not move until then), so every fence noted
	// for them holds. Never with lanes (another queue's ticks), never without an open buffer to ride with, never past
	// MaxSubmitEntries - 2 (the next Submit's prologue and open buffer always fit with them: never split).
	if (carry && count != 0) {
		const size_t need    = (open ? 1u : 0u) + (open && !m_prologue.IsInvalid() ? 1u : 0u) + count;
		const auto   backlog = std::max<uint64_t>(2, kyty_local_flush_defer.load(std::memory_order_relaxed));
		if (!open || m_lanes || m_presenter || m_carry_n + need + 2 > MaxSubmitEntries) {
			g_lote.refused_room.fetch_add(1, std::memory_order_relaxed);
		} else if (!BacklogAtLeast(backlog)) {
			g_lote.refused_backlog.fetch_add(1, std::memory_order_relaxed);
		} else {
			m_command.EndRendering();
			(void)m_command.Handle(); // (a pending compute chain barrier closes it, as the submission below would)
			if (!m_prologue.IsInvalid()) m_carry[m_carry_n++] = ClosePrologue();
			// (Ended here, as a submission would end it; the recording stream replays the end in order.)
			m_carry[m_carry_n++] = {m_command.m_buffer, false, m_command.m_timestamp_slot};
			m_command.m_buffer    = nullptr;
			m_recorded_dispatches = 0;
			m_recorded_draws      = 0;
			const uint64_t tick   = CurrentTick();
			for (size_t i = 0; i < count; ++i) {
				const auto& recorded  = recorder.recorded[i];
				m_carry[m_carry_n++]  = {recorder.buffers[recorded.index].first, recorded.ended, recorded.timestamp_slot};
				recorder.buffers[recorded.index].second = tick;
			}
			recorder.recorded.erase(recorder.recorded.begin(), recorder.recorded.begin() + static_cast<ptrdiff_t>(count));
			g_lote.carried.fetch_add(1, std::memory_order_relaxed);
			BeginNext();
			// (Submitted by the next flush point: FlushedDeferred once the GPU is down to its last submission, FlushDeferred
			// before the GPU thread waits, any Submit.)
			m_flush_deferred  = true;
			m_deferred_checks = 0;
			return tick;
		}
	}
	g_lote.recorded_submits.fetch_add(carry ? 1 : 0, std::memory_order_relaxed);
	// (One submission for the open buffer and the recorded ones after it.)
	std::array<SubmitEntry, MaxSubmitEntries> entries {};
	size_t                                    n = 0;
	// (corte-lote) What was carried goes first, in the first batch (it leaves room for the prologue and the open buffer).
	if (m_carry_n != 0) {
		std::copy_n(m_carry.begin(), m_carry_n, entries.begin());
		n         = m_carry_n;
		m_carry_n = 0;
		g_lote.merged_submits.fetch_add(1, std::memory_order_relaxed);
	}
	if (open) {
		m_command.EndRendering();
		(void)m_command.Handle(); // (a pending compute chain barrier closes it, as Submit's)
		if (!m_prologue.IsInvalid()) entries[n++] = ClosePrologue();
		entries[n++]          = {m_command.m_buffer, false, m_command.m_timestamp_slot};
		m_command.m_buffer    = nullptr;
		m_recorded_dispatches = 0;
		m_recorded_draws      = 0;
		m_flush_deferred      = false;
	}
	// (corte-lote fix, log 20261214-022839-808) The carry may fill the first batch up to MaxSubmitEntries with the open
	// buffer and its prologue: a full batch is submitted BEFORE the next entry is added (was: entries[MaxSubmitEntries]
	// written past the end and a batch of MaxSubmitEntries + 1). Same order; each recorded buffer gets its batch's tick.
	uint64_t tick  = 0;
	size_t   first = 0;
	for (size_t i = 0; i < count; ++i) {
		if (n == MaxSubmitEntries) {
			tick = SubmitBuffers({entries.data(), n}, {});
			for (size_t j = first; j < i; ++j) recorder.buffers[recorder.recorded[j].index].second = tick;
			first = i;
			n     = 0;
		}
		const auto& recorded = recorder.recorded[i];
		entries[n++]         = {recorder.buffers[recorded.index].first, recorded.ended, recorded.timestamp_slot};
	}
	if (n != 0) { // (never empty: nothing to submit, no submission)
		const uint64_t last = SubmitBuffers({entries.data(), n}, {});
		for (size_t j = first; j < count; ++j) recorder.buffers[recorder.recorded[j].index].second = last;
		if (count != 0) tick = last; // (the open buffer alone: nothing recorded, tick 0 as before)
	}
	recorder.recorded.erase(recorder.recorded.begin(), recorder.recorded.begin() + static_cast<ptrdiff_t>(count));
	if (open) BeginNext();
	return tick;
}

void CommandScheduler::DiscardRecorded(Recorder& recorder) {
	EndRecording(recorder);
	for (const auto& recorded: recorder.recorded) {
		const VkCommandBuffer command = recorder.buffers[recorded.index].first;
		if (recorder.own_thread) { // (ended: begun again, the pool resets it)
			recorder.buffers[recorded.index].second = 0;
			continue;
		}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
		const LocalVulkanRecording::Segment segments[] {{&command, sizeof(command)}};
		if (!recorded.ended && LocalVulkanRecording::EnqueueDeferred(ReplayDiscard, segments, false)) {
			recorder.buffers[recorded.index].second = 0; // (reset by the stream, before any later use of it there)
			continue;
		}
		if (!recorded.ended) LocalVulkanRecording::Drain();
#endif
		EXIT_NOT_IMPLEMENTED(vk::CommandBuffer {command}.reset() != vk::Result::eSuccess);
		recorder.buffers[recorded.index].second = 0;
	}
	recorder.recorded.clear();
}

void CommandScheduler::BeginNext() {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Otro)) return; // (mt §24)
	CheckActive();
	BeginCommand();
	if (m_lanes) LaneSync::g_cur_tick = m_master.CurrentTick();
}

void CommandScheduler::EnableLanes() {
	if (m_lanes || m_graphics.compute_queue == nullptr) return;
	m_master.EnableLanes();
	m_lanes          = true;
	LaneSync::g_on   = true;
	if (const char* async = std::getenv("KYTY_ASYNC_COMPUTE"); async != nullptr && *async == '2') LaneSync::g_safe = false;
	if (const char* war = std::getenv("KYTY_ACQ_WAR"); war != nullptr && *war == '0') LaneSync::g_war = false;
	LaneSync::g_lane = 0;
	LaneSync::g_cur_tick = m_master.CurrentTick();
	if (Serie1::WantsLanes() && !Serie1::AsyncComputeEnv())
		std::printf("[serie1] KYTY_SERIE1=1: segunda cola Vulkan activa SOLO para el cull del XPR (DCB de computo con etiqueta); "
		            "las colas de computo del juego siguen en la cola grafica. Orden por semaforos (marcas de datos de "
		            "lane-sync.h); la cola grafica espera siempre al cull (modo seguro). Linea [serie1] cada 5 s.\n");
	else
		std::printf("Async compute: the game's compute queues go to a second Vulkan queue (KYTY_ASYNC_COMPUTE)%s\n",
		            Serie1::WantsLanes() ? " (and the XPR culling, KYTY_SERIE1=1)" : "");
}

void CommandScheduler::SetLane(int lane) {
	if (lane != 0 && !m_lanes) lane = 0;
	if (lane == m_lane) return;
	if (t_recorder != nullptr) throw RecorderRefusal {"SetLane"};
	// (serie2) A buffer that was open is submitted on its lane and the next one begun on the new lane, as Flush does
	// (Submit + BeginNext). Before, the scheduler was left with no open buffer (m_command.m_buffer == nullptr): fine for
	// GuestGpu::Process, whose BufferInit -> Begin begins one, but not for BufferCache::BeginGuestReadback, which changes
	// lane (KYTY_ACQ_READBACK_LANE, on with KYTY_SERIE1=1) and records the copy at once (Buffer::CopyFrom ->
	// CommandBuffer::Handle: EXIT_IF(IsInvalid()), context.cpp:34), and changes it back after its Flush - between two
	// packets of a translation that then records into no buffer. 20261116-112448-084.
	const bool was_open = !m_command.IsInvalid();
	if (was_open) Submit();
	m_lane           = lane;
	LaneSync::g_lane = lane;
	LaneSync::g_cur_tick = m_master.CurrentTick();
	if (was_open) BeginNext();
}

// The cross-lane waits the open command buffer's uses asked for (LaneSync::Note), on the other lane's timeline.
void CommandScheduler::AddLaneWaits(SubmitInfo& submit) {
	if (!m_lanes) return;
	const int other = m_lane ^ 1;
	// KYTY_ASYNC_COMPUTE=1 (safe): a graphics submission also waits for every compute submission before it. Some
	// paths reuse buffers and images without asking the caches again (memos, held V#s, deduplicated barriers) and
	// note no use: the graphics lane, which reads what the culling writes, never sees a compute result early. The
	// compute lane still runs ahead of graphics, which is where the game's readbacks waited. =2: data marks only.
	if (m_lane == 0 && LaneSync::g_safe) {
		const auto last = m_master.LastTick(1);
		if (last > LaneSync::g_required[1]) LaneSync::g_required[1] = last;
	}
	// KYTY_ACQ_NO_GFX_WAIT=1 (diagnostic only, may show wrong frames): the compute lane never waits for graphics.
	static const bool no_gfx_wait = [] {
		const char* value = std::getenv("KYTY_ACQ_NO_GFX_WAIT");
		return value != nullptr && *value == '1';
	}();
	if (m_lane == 1 && no_gfx_wait) LaneSync::g_required[0] = 0;
	// (serie1) A culling's lane-1 submission: did it overtake graphics work still pending (local/serie1.h)?
	if (m_lane == 1 && Serie1::g_open_cull) {
		const uint64_t newest = m_master.LastTick(0);
		Serie1::NoteCullSubmit(LaneSync::g_required[0], newest, newest != 0 && m_master.IsFree(newest));
	}
	if (const auto need = LaneSync::g_required[other]; need != 0) {
		// (A tick of the other lane not submitted yet cannot be waited for: it is the other lane's open buffer's, which
		// was submitted when the lane changed; never the case here.)
		submit.AddWait(m_master.Handle(other), need);
		LaneSync::g_waits[other].fetch_add(1, std::memory_order_relaxed);
	}
	LaneSync::g_required[0] = LaneSync::g_required[1] = 0;
	LaneSync::g_submits[m_lane].fetch_add(1, std::memory_order_relaxed);
}

// (cuelgue-025925, log 20261208-025925-814) 8 hilos del juego en WaitGuestReadbackGpu -> MasterSemaphore::Wait de marcas
// 2509910..2509924 con la GPU parada en 2509899, el render sin trabajo y las entregas 2509900..2509903 anotadas (sin
// esperas propias). Sin saber si la marca esperada llego a vkQueueSubmit ni que espera GPU no anotada la frenaba, no se
// podia cerrar. Una linea por STALL (la primera ronda de cada espera): la marca esperada, la ultima asignada y la ultima
// entregada por el grabador; si la esperada NO se envio, quien la abrio; y las esperas GPU fuera de las entregas.
void CommandScheduler::DescribeStall(uint64_t waited, uint64_t reached, std::string& out) {
	char buf[1024];
	const uint64_t allocated = m_master.CurrentTick() - 1;
	const uint64_t driver    = m_driver_tick.load(std::memory_order_acquire);
	const char*    estado    = waited == 0 ? "?" : waited > allocated ? "AUN ABIERTA (CB sin cerrar: nadie la envia)"
	                           : driver != 0 && waited > driver   ? "ASIGNADA PERO NO ENTREGADA a vkQueueSubmit (cola del grabador)"
	                                                              : "ENTREGADA a la GPU (espera en la GPU)";
	std::snprintf(buf, sizeof(buf),
	              "  STALL estado: marca esperada %llu, GPU en %llu, ultima asignada %llu, ultima entregada %llu -> %s; "
	              "CB abierto %s (%s), lane %d\n",
	              static_cast<unsigned long long>(waited), static_cast<unsigned long long>(reached),
	              static_cast<unsigned long long>(allocated), static_cast<unsigned long long>(driver), estado,
	              m_command.IsInvalid() ? "no" : "si", m_flush_deferred ? "envio diferido pendiente" : "sin diferir", m_lane);
	out += buf;
	// Quien envio las marcas desde la primera sin acabar hasta la esperada (direcciones del exe: el .map de la build).
	std::string origenes;
	const uint64_t hasta = std::min<uint64_t>(waited != 0 ? waited : reached + 4, reached + 32);
	for (uint64_t t = reached + 1; t <= hasta; ++t) {
		const auto& n = StallOrigen::g_notas[t % StallOrigen::g_notas.size()];
		if (n.tick.load(std::memory_order_acquire) != t) continue;
		std::snprintf(buf, sizeof(buf), " %llu<-%llx", static_cast<unsigned long long>(t),
		              static_cast<unsigned long long>(n.desde.load(std::memory_order_relaxed)));
		origenes += buf;
	}
	out += "  STALL origen (marca<-llamador de Flush):" + (origenes.empty() ? std::string(" ninguna anotada") : origenes) + "\n";
	// Esperas GPU que no salen en las entregas: WaitBeforeNextSubmit (ligados sparse de bufer), ligados de imagenes,
	// subida-timeline (Kyty.Upload).
	const auto valor = [this](VkSemaphore sem) -> long long {
		if (sem == VK_NULL_HANDLE) return -1;
		uint64_t v = 0;
		return m_graphics.device.getSemaphoreCounterValue(vk::Semaphore(sem), &v) == vk::Result::eSuccess ? static_cast<long long>(v) : -2;
	};
	VkSemaphore    sparse      = VK_NULL_HANDLE;
	const uint64_t sparse_sent = SparseTimelineSent(&sparse);
	std::snprintf(buf, sizeof(buf),
	              "  STALL esperas fuera de entregas: siguiente-espera %s >= %llu (ahora %lld); ligados sparse enviados %llu "
	              "(timeline ahora %lld)",
	              m_next_wait_semaphore ? "si" : "no", static_cast<unsigned long long>(m_next_wait_value),
	              valor(static_cast<VkSemaphore>(m_next_wait_semaphore)), static_cast<unsigned long long>(sparse_sent), valor(sparse));
	out += buf;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	const bool     usado  = AsyncUpload::g_used.load(std::memory_order_relaxed);
	const uint64_t pushed = usado ? AsyncUpload::Get().Pushed() : 0;
	const uint64_t done   = usado ? AsyncUpload::Get().Done() : 0;
	uint64_t       senal  = 0;
	if (SubidaTl::g_mutex.try_lock()) { // (sin colgarse aqui tambien)
		senal = SubidaTl::g_signaled;
		SubidaTl::g_mutex.unlock();
	}
	std::snprintf(buf, sizeof(buf),
	              "; subidas: encoladas %llu hechas %llu, subida-timeline senalado %llu (semaforo ahora %lld, esperas GPU %llu)",
	              static_cast<unsigned long long>(pushed), static_cast<unsigned long long>(done), static_cast<unsigned long long>(senal),
	              valor(SubidaTl::g_sem), static_cast<unsigned long long>(SubidaTl::g_gpu_waits.load(std::memory_order_relaxed)));
	out += buf;
#endif
	out += "\n";
}

} // namespace Libs::Graphics
