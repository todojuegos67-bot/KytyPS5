#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_COMMANDSCHEDULER_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_COMMANDSCHEDULER_H_

#include "common/common.h"
#include "common/uniqueFunction.h"
#include "graphics/host_gpu/renderer/masterSemaphore.h"
#include "graphics/host_gpu/renderer/render.h"

#include <source_location>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <new>
#include <type_traits>

#include <queue>

#include <thread>
#include <vector>

namespace Libs::Graphics {

// (KYTY_MT) Counters of the [mt] line (CommandScheduler::g_mt).
struct CommandSchedulerMtStats {
	std::atomic<uint64_t> recorders {0}, recorded {0}, submitted {0}, submissions {0}, discarded {0}, refused {0},
	    order_ok {0}, order_bad {0}, redirect_ok {0}, redirect_bad {0}, refusal_ok {0}, refusal_bad {0}, buffers {0},
	    sessions {0}, skipped {0}, splits {0}, record_now {0}, ab_off {0};
};

class CommandScheduler {
public:
	CommandScheduler(RenderContext& context, GraphicContext& graphics);
	~CommandScheduler();
	KYTY_CLASS_NO_COPY(CommandScheduler);

	void           Begin(HW::Context& registers, HW::UserConfig& user_config, HW::Shader& shaders);
	// KYTY_DRAW_PIPE: the draw thread points the command buffer at a packet's copy of the
	// registers for its draw, and back.
	struct BoundState {
		HW::Context*    registers   = nullptr;
		HW::UserConfig* user_config = nullptr;
		HW::Shader*     shaders     = nullptr;
	};
	[[nodiscard]] BoundState BoundRegisters() const noexcept {
		return {m_command.m_registers, m_command.m_user_config, m_command.m_shaders};
	}
	void RebindRegisters(HW::Context& registers, HW::UserConfig& user_config,
	                     HW::Shader& shaders) noexcept {
		m_command.Bind(registers, user_config, shaders);
	}
	void           BeginRendering(const RenderState& state);
	void           EndRendering(std::source_location site = std::source_location::current());
	void           Flush();
	void           Flush(SubmitInfo& submit);
	void           FlushAndWait();
	void           Finish();
	// Bounds how many no-interrupt RELEASE_MEM fence writes accumulate in one command buffer
	// before it is submitted, so consecutive fence updates that nothing is blocked waiting on
	// don't each pay a host vkQueueSubmit. Only safe for a RELEASE_MEM whose guest-visible write
	// already happened synchronously and that scheduled no interrupt callback -- see the call
	// site in pm4Handlers.cpp CpOpReleaseMem for the exact condition. Never waits itself.
	void           CompleteReleaseMemWrite();
	// Same idea, but for a RELEASE_MEM that DOES request a guest interrupt/event (a guest thread
	// may be waiting on it via an event queue) -- deferring the flush delays real event delivery,
	// so this uses a much smaller batch bound than CompleteReleaseMemWrite as a hedge, trading
	// some of the possible win for less added latency. Never waits itself.
	void           CompleteReleaseMemInterrupt();
	// Called after every DrawIndex/DrawAuto. Long chains of draws with no intervening
	// RELEASE_MEM/wait can otherwise sit fully recorded but unsubmitted for a long time, leaving
	// the GPU idle until something else finally forces a flush -- this periodically calls Flush()
	// (non-blocking: Submit() + BeginNext(), same as CompleteReleaseMemWrite) every
	// KYTY_DRAW_FLUSH_INTERVAL draws to keep the queue fed instead. Submitting while the GPU is
	// still executing earlier work is always legal (vkQueueSubmit never waits on prior submissions
	// completing), so this never blocks the CPU. Defaults to 16, validated against real gameplay --
	// override via KYTY_DRAW_FLUSH_INTERVAL (0 disables) if a different workload needs retuning:
	// too small reintroduces per-submit overhead, too large leaves the same idle bubbles this
	// exists to remove.
	void           CompleteDraw();
	CommandBuffer& BeginCommand();
	uint64_t       Submit(SubmitInfo submit = {});
	// Deferred callbacks can observe an externally owned drain, but cannot initiate shutdown:
	// the priority runner cannot join itself.
	void                      Shutdown();
	void                      Wait(uint64_t tick);
	void                      PopPendingOperations();
	void                      DrainPriorityOperations();
	void                      WaitPriorityOperations(uint64_t tick);
	void                      DeferOperation(Common::UniqueFunction<void>&& operation);
	// As DeferOperation, also between guest command buffers (no active command buffer): runs
	// once the GPU has finished the current tick, so work submitted earlier, still running, can
	// keep using what the operation releases.
	void                      DeferRelease(Common::UniqueFunction<void>&& operation);
	void                      DeferPriorityOperation(Common::UniqueFunction<void>&& operation);
	// KYTY_QUEUE_STATS, [op-latency] (v445m, counters only). Inside a deferred operation: the
	// steady-clock time (ns since its epoch) at which a thread waiting on the timeline alone saw
	// the operation's tick finished on the GPU; 0 with the stats off or outside an operation.
	[[nodiscard]] static int64_t OperationDoneNs() noexcept;
	// A deferred end-of-pipe label is written now; done_ns is its operation's OperationDoneNs().
	static void                  NoteLabelLatency(int64_t done_ns) noexcept;
	[[nodiscard]] static bool InDeferredOperation() noexcept;
	// Hands later submissions to a dedicated queue thread, which submits them in tick order, so
	// vkQueueSubmit (and the queue lock that present also takes) leaves the recording thread.
	// Submit() then returns once the tick is allocated; host waits on a timeline value may precede
	// its signal operation. Enable before the first Submit().
	void EnableAsyncSubmit();
	[[nodiscard]] bool AsyncSubmit() const noexcept { return m_async_submit; }
	// A Vulkan recording thread (KYTY_RECORD_THREAD=0 turns it off; the pattern and the
	// CommandRecorder are IDXTRI's, d9958e28). The GPU thread queues the current command
	// buffer's Vulkan commands (CommandBuffer::Recorder(), Record()); the recording thread begins,
	// records, ends and submits the command buffers in order, so the driver's recording cost
	// leaves the GPU thread. Ticks are still allocated here, in order, at Submit(). Code that
	// records through the raw CommandBuffer::Handle() first waits for the thread to catch up
	// (DrainRecording), so it stays correct. Replaces the queue thread (EnableAsyncSubmit).
	// Enable before the first command buffer.
	void EnableRecordingThread();
	// The current command buffer's commands go through the recording thread.
	// (KYTY_MT) A thread with a recorder records directly into its own buffers: never threaded there.
	[[nodiscard]] bool Threaded() const noexcept { return m_threaded && !OnRecorderThread(); }
	// Queues fn(vk::CommandBuffer) for the recording thread (threaded only). Captures must be
	// values; arrays go through Stash().
	template <typename F>
	void Record(F&& fn) {
		if (OnRecorderThread()) [[unlikely]] { // (KYTY_MT) never reached: not threaded there
			if (RecordNow(fn)) return;
		}
		if (m_upload_batch_open && !m_upload_batch_recording) {
			FlushUploadBatch();
		}
		RecordRaw(std::forward<F>(fn));
	}
	// KYTY_UPLOAD_BATCH (bufferCache.cpp, threaded recording only): CPU->buffer uploads recorded
	// back to back share one barrier before (when the batch opens) and one after, recorded here
	// right before the first other command queued (or at DrainRecording / Submit).
	[[nodiscard]] bool UploadBatchOpen() const noexcept { return m_upload_batch_open; }
	[[nodiscard]] bool UploadBatchHas(vk::Buffer buffer) const noexcept {
		for (const auto& b: m_upload_batch_buffers) {
			if (b == buffer) return true;
		}
		return false;
	}
	void UploadBatchRecording(bool on) noexcept { m_upload_batch_recording = on; }
	void UploadBatchAdd(vk::Buffer buffer) {
		m_upload_batch_open = true;
		m_upload_batch_buffers.push_back(buffer);
	}
	void FlushUploadBatch() {
		if (!m_upload_batch_open) {
			return;
		}
		m_upload_batch_open = false;
		m_upload_batch_buffers.clear();
		RecordRaw([](vk::CommandBuffer command) {
			vk::MemoryBarrier after {};
			after.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
			after.dstAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
			command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
			                        vk::PipelineStageFlagBits::eAllCommands,
			                        vk::DependencyFlagBits::eByRegion, 1, &after, 0, nullptr, 0, nullptr);
		});
	}
	template <typename F>
	void RecordRaw(F&& fn) {
		if (OnRecorderThread()) [[unlikely]] {
			if (RecordNow(fn)) return;
		}
		RecordUnchecked(std::forward<F>(fn));
	}
	// The recording thread's queue itself (also SubmitRecorded's, with an in-order recorder current).
	template <typename F>
	void RecordUnchecked(F&& fn) {
		using Command = TypedCommand<std::decay_t<F>>;
		void* memory  = Allocate(sizeof(Command), alignof(Command));
		auto* command = new (memory) Command(std::forward<F>(fn));
		if (m_chunk->last != nullptr) {
			m_chunk->last->next = command;
		} else {
			m_chunk->first = command;
		}
		m_chunk->last = command;
		// v441d: oversized stashes made since the last command belong to this command's chunk.
		for (auto& block: m_pending_big) {
			m_chunk->big.push_back(std::move(block));
		}
		m_pending_big.clear();
	}
	// Copies count elements into memory that stays valid until the recording thread has run the
	// next command recorded after this call (threaded only).
	template <typename T>
	[[nodiscard]] const T* Stash(const T* data, size_t count) {
		if (data == nullptr || count == 0) {
			return nullptr;
		}
		if (OnRecorderThread()) [[unlikely]] { // (KYTY_MT=2: Record runs at once there; a worker's is refused)
			return t_recorder->in_order ? data : (RefuseOnRecorder("Stash"), nullptr);
		}
		auto* copy = static_cast<T*>(Allocate(sizeof(T) * count, alignof(T)));
		std::memcpy(static_cast<void*>(copy), data, sizeof(T) * count);
		return copy;
	}
	// Waits until the recording thread has run every queued command, and returns the command
	// buffer it records into, for code that records directly.
	vk::CommandBuffer DrainRecording();
	// v445b (KYTY_DISPATCH_DELTA, renderCompute.cpp): moves whenever the compute bind point's state
	// (the bound pipeline, the pushed descriptors) may have changed other than by a guest dispatch's
	// own commit: a compute or ray-tracing pipeline bound through a threaded recorder
	// (CommandRecorder::bindPipeline: every helper pass binds its own) or raw recording
	// (DrainRecording). A new command buffer moves CurrentTick() instead. Producer thread only.
	void                   NoteComputeState() noexcept { m_compute_state_serial++; }
	[[nodiscard]] uint64_t ComputeStateSerial() const noexcept { return m_compute_state_serial; }
	// v445d: one per command buffer begun (BeginCommand), whatever ended the one before. The
	// producer's name for "the command buffer being recorded": with the recording thread the
	// VkCommandBuffer itself is only known on that thread. A new one has nothing bound.
	[[nodiscard]] uint64_t CommandSerial() const noexcept { return m_command_serial; }

	[[nodiscard]] bool Active() const noexcept {
		if (OnRecorderThread()) [[unlikely]] return RecorderActive();
		return m_command.m_registers != nullptr;
	}
	void                           CheckActive() const;
	CommandBuffer&                 Current();
	// (KYTY_MT) On a thread with a recorder: its pending tick (PendingTick and up), which no GPU completion reaches.
	[[nodiscard]] uint64_t         CurrentTick() const noexcept {
		if (OnWorkerRecorder()) [[unlikely]] return RecorderPendingTick();
		return m_master.CurrentTick(); // (KYTY_MT=2: an in-order recorder's buffer gets the real next tick)
	}
	// The last tick whose submission reached vkQueueSubmit (v314): a wait on it from another queue
	// depends on no further CPU progress.
	[[nodiscard]] uint64_t VkSubmittedTick() const noexcept {
		return m_vk_submitted_tick.load(std::memory_order_acquire);
	}
	[[nodiscard]] bool             IsFree(uint64_t tick);
	// Waits at most timeout_ns for the GPU to reach a submitted tick; true when it has.
	bool                           WaitFor(uint64_t tick, uint64_t timeout_ns);
	[[nodiscard]] MasterSemaphore& GetMasterSemaphore() noexcept { return m_master; }
	[[nodiscard]] RenderContext&   Context() const noexcept { return m_context; }
	[[nodiscard]] GraphicContext&  Graphics() const noexcept { return m_graphics; }
	// Called on the submitting thread right after every successful vkQueueSubmit of the main
	// timeline (C4b: bindless translation entries are published there). One hook; null clears.
	// Called on the recording thread at the start of every Submit, the command buffer still open
	// (KYTY_SRT_EARLY_READBACK records its copies there). Must not submit.
	using BeforeSubmitFn = void (*)(void*);
	void SetBeforeSubmit(BeforeSubmitFn fn, void* user) {
		m_before_submit_user = user;
		m_before_submit      = fn;
	}
	void SetAfterSubmit(Common::UniqueFunction<void> hook) {
		std::lock_guard lock(m_after_submit_mutex);
		m_after_submit = std::move(hook);
	}

	// ---------------------------------------------------------------------------------------------
	// KYTY_MT=1 (docs/WOLV-MT-PLAN.md, phase 1; ported by hand from the Demon's Souls port's
	// CommandScheduler::Recorder / SubmitRecorded, branch tj/tirones-gpu f7bd7154): per-thread
	// recording and an in-order submit timeline. A worker thread makes a Recorder current
	// (SetThreadRecorder); while it is, that thread's Begin / Current / Active / CurrentTick /
	// EndRendering / Threaded use the recorder's own command pool and buffer, recorded directly (never
	// through the recording thread). Calls that would submit or wait for the recorder's own work are
	// refused: the call does nothing and the recorder is marked (Recorder::refused) so its owner
	// discards it (no exceptions: clang/GCC builds have them off). The thread that owns the scheduler
	// later submits the recorded buffers in guest order (SubmitRecorded): after everything this
	// scheduler submitted before, with the next tick of the one timeline. Off (KYTY_MT unset, the
	// default) no recorder exists and every path is the one it was.
	static constexpr uint64_t PendingTick    = uint64_t {1} << 62u;
	static_assert(PendingTick == PendingTicks::Base);
	static constexpr size_t   MaxSubmitEntries = 8; // command buffers in one recorded submission
	struct Recorder {
		vk::CommandPool                pool = nullptr;
		std::unique_ptr<CommandBuffer> command;
		size_t                         open = SIZE_MAX; // the buffer `command` records into
		// Each buffer and the tick of its last submission (UINT64_MAX: being recorded or recorded, not submitted).
		std::vector<std::pair<vk::CommandBuffer, uint64_t>> buffers;
		std::vector<size_t>                                 recorded; // indices into buffers, ended, in order
		// What its translation fences (CurrentTick): PendingTick and up, one value per recorder in flight.
		uint64_t    pending_tick = PendingTick;
		// The first refused call (Submit, Wait on its own work, DeferOperation, ...): discard, never submit.
		const char* refused = nullptr;
		// KYTY_MT=2: the owner thread's own recorder, in timeline order (refused nothing; real ticks).
		bool in_order = false;
	};
	// Whether KYTY_MT=1 (read once).
	// KYTY_MT (read once): 0 off, 1 phase-1 self-test, 2 phase 2a (graphics submissions recorded in
	// an in-order recorder on the GPU thread).
	[[nodiscard]] static int MtMode() noexcept;
	// KYTY_MT=2 (phase 2a): the GPU thread records the commands that follow into an in-order recorder
	// (its open buffer is submitted first). An in-order recorder is not refused anything: Submit /
	// Flush / Wait / Finish submit what it recorded with the next tick of the one timeline (a
	// "split") and go on in a new buffer of it; Defer* and every fence use real ticks (its buffer is
	// submitted with exactly CurrentTick(), so nothing has to be resolved later); Record runs at once
	// on its buffer. End: what is left is submitted and this scheduler's own buffer begun again.
	// False: not started (another thread shares this scheduler: async-compute thread, draw pipe).
	bool MtBeginInOrder();
	void MtEndInOrder();
	[[nodiscard]] std::unique_ptr<Recorder> CreateRecorder();
	void                                    DestroyRecorder(std::unique_ptr<Recorder> recorder);
	static void                             SetThreadRecorder(Recorder* recorder) noexcept;
	[[nodiscard]] static Recorder*          ThreadRecorder() noexcept { return t_recorder; }
	// Begins a command buffer bound to these registers / ends the open one (kept for SubmitRecorded).
	void BeginRecording(Recorder& recorder, HW::Context& registers, HW::UserConfig& user_config, HW::Shader& shaders);
	void EndRecording(Recorder& recorder);
	// Owner thread only. Submits this scheduler's open buffer (its commands come first), then the
	// first `count` recorded buffers, in order, in one submission with the next tick; returns that
	// tick (0: nothing recorded). The open buffer is begun again after them. A refused recorder is
	// never submitted (EXIT).
	uint64_t SubmitRecorded(Recorder& recorder, size_t count, SubmitInfo submit = {});
	// Drops what was recorded (never submitted): the buffers are free again.
	void DiscardRecorded(Recorder& recorder);
	// Counters of the [mt] line.
	static inline CommandSchedulerMtStats g_mt;

private:
	static inline thread_local Recorder* t_recorder = nullptr;
	static inline std::atomic<uint32_t>  s_recorders {0}; // live recorders made current anywhere (0: fast path)
	[[nodiscard]] static bool OnRecorderThread() noexcept {
		return s_recorders.load(std::memory_order_relaxed) != 0 && t_recorder != nullptr;
	}
	[[nodiscard]] static bool OnWorkerRecorder() noexcept { return OnRecorderThread() && !t_recorder->in_order; }
	// KYTY_MT=2, in-order recorder: runs a queued command at once on its buffer (true); a worker's is refused.
	template <typename F>
	static bool RecordNow(F& fn) {
		if (!t_recorder->in_order) {
			return RefuseOnRecorder("Record");
		}
		fn(t_recorder->command->m_buffer);
		g_mt.record_now.fetch_add(1, std::memory_order_relaxed);
		return true;
	}
	uint64_t SubmitInOrder(SubmitInfo& submit);
	std::unique_ptr<Recorder> m_in_order;     // KYTY_MT=2
	uint64_t                  m_mt_report_ns = 0;
	[[nodiscard]] static bool     RecorderActive() noexcept;
	[[nodiscard]] static uint64_t RecorderPendingTick() noexcept { return t_recorder->pending_tick; }
	// Marks the thread's recorder refused (true: the caller must do nothing).
	static bool RefuseOnRecorder(const char* what) noexcept;
	// KYTY_MT=1 self-test of the timeline (commandScheduler.cpp, MtSelfTest).
	struct MtSelfTest;
	std::unique_ptr<MtSelfTest> m_mt;
	void MtAfterFlush();
	void MtStop();

	std::atomic<uint64_t>        m_vk_submitted_tick {0};
	BeforeSubmitFn               m_before_submit      = nullptr;
	void*                        m_before_submit_user = nullptr;
	bool                         m_in_before_submit   = false;
	std::mutex                   m_after_submit_mutex;
	Common::UniqueFunction<void> m_after_submit;
	class CommandPool {
	public:
		CommandPool(GraphicContext& graphics, MasterSemaphore& master);
		~CommandPool();
		KYTY_CLASS_NO_COPY(CommandPool);

		// tick: the tick the command buffer will be submitted with.
		vk::CommandBuffer Commit(uint64_t tick);

	private:
		static constexpr size_t GrowStep = 4;

		size_t Grow();

		GraphicContext&                m_graphics;
		MasterSemaphore&               m_master;
		vk::CommandPool                m_pool = nullptr;
		std::vector<vk::CommandBuffer> m_buffers;
		std::vector<uint64_t>          m_ticks;
		size_t                         m_hint = 0;
	};

	enum class OperationState { Open, Draining, Closed };

	struct PendingOperation {
		Common::UniqueFunction<void> callback;
		uint64_t                     tick = 0;
	};

	// A finished command buffer and everything its vkQueueSubmit needs, including the recording
	// state that a fatal submit report prints.
	struct SubmitJob {
		vk::CommandBuffer buffer = nullptr;
		SubmitInfo        submit;
		uint64_t          tick         = 0;
		uint32_t          debug_op     = 0;
		uint64_t          debug_submit = 0;
		uint32_t          debug_arg0   = 0;
		uint32_t          debug_arg1   = 0;
		uint32_t          debug_arg2   = 0;
		uint32_t          debug_arg3   = 0;
		uint64_t          debug_arg4   = 0;
		uint64_t          upload_reads = 0; // KYTY_UPLOAD_WORKER: reads queued before this submit
		// (KYTY_MT) Recorded buffers submitted after `buffer` in the same vkQueueSubmit (SubmitRecorded).
		std::array<vk::CommandBuffer, MaxSubmitEntries> extra {};
		uint32_t                                        extra_count = 0;
	};

	struct RecordedCommand {
		virtual ~RecordedCommand()                  = default;
		virtual void     Execute(vk::CommandBuffer) = 0;
		RecordedCommand* next                       = nullptr;
	};
	template <typename F>
	struct TypedCommand final: RecordedCommand {
		explicit TypedCommand(F&& function): fn(std::move(function)) {}
		explicit TypedCommand(const F& function): fn(function) {}
		void Execute(vk::CommandBuffer command) override { fn(command); }
		F    fn;
	};
	struct Chunk {
		static constexpr size_t Size = 256 * 1024;
		alignas(64) std::byte storage[Size];
		size_t           used  = 0;
		RecordedCommand* first = nullptr;
		RecordedCommand* last  = nullptr;
		// v441d: stashes larger than a chunk (a big barrier or region list), freed with the chunk.
		std::vector<std::unique_ptr<std::byte[]>> big;
	};
	void* Allocate(size_t size, size_t alignment);
	void  DispatchChunk();
	void  RecordingThread(std::stop_token stop);
	void  StopRecordingThread();
	void  ReportRecording();

	void BeginNext();
	void QueueSubmit(SubmitJob& job);
	void SubmitThread(std::stop_token stop);
	void StopSubmitThread();
	void PriorityOperationsThread(std::stop_token stop);
	void RunOperation(Common::UniqueFunction<void>&& operation);

	// KYTY_GPU_TIME (see commandScheduler.cpp).
	struct GpuTimer;
	std::unique_ptr<GpuTimer> m_gpu_timer;
	uint32_t                  m_timer_slot = UINT32_MAX;

	MasterSemaphore              m_master;
	RenderContext&               m_context;
	GraphicContext&              m_graphics;
	CommandPool                  m_command_pool;
	CommandBuffer                m_command;
	uint32_t                     m_recorded_release_mem_writes     = 0;
	uint32_t                     m_recorded_release_mem_interrupts = 0;
	uint32_t                     m_recorded_draws                  = 0;
	std::queue<PendingOperation> m_pending_operations;
	std::queue<PendingOperation> m_priority_operations;
	std::mutex                   m_operation_mutex;
	std::condition_variable      m_operation_available;
	std::jthread                 m_priority_thread;
	bool                         m_priority_active      = false;
	uint64_t                     m_priority_active_tick = 0;
	OperationState               m_operation_state      = OperationState::Open;
	bool                         m_async_submit         = false;
	std::deque<SubmitJob>        m_submit_jobs;
	std::mutex                   m_submit_mutex;
	std::condition_variable_any  m_submit_available;
	std::jthread                 m_submit_thread;
	// Recording thread. m_threaded and m_chunk belong to the producer (the GPU thread); the queue,
	// free list and counters to m_record_mutex; m_worker_buffer to the recording thread (read by
	// the producer only after a drain).
	bool                                m_threaded = false;
	std::vector<std::unique_ptr<std::byte[]>> m_pending_big; // v441d: see Allocate
	bool                                      m_upload_batch_open      = false;
	bool                                      m_upload_batch_recording = false;
	std::vector<vk::Buffer>                   m_upload_batch_buffers;
	std::unique_ptr<Chunk>              m_chunk;
	std::mutex                          m_record_mutex;
	std::condition_variable_any         m_record_available;
	std::condition_variable             m_record_executed;
	std::deque<std::unique_ptr<Chunk>>  m_record_queue;
	std::vector<std::unique_ptr<Chunk>> m_free_chunks;
	uint64_t                            m_chunks_dispatched = 0;
	uint64_t                            m_compute_state_serial = 0; // NoteComputeState()
	uint64_t                            m_command_serial       = 0; // CommandSerial()
	uint64_t                            m_chunks_executed   = 0;
	uint64_t                            m_drains            = 0;
	uint32_t                            m_lag_sample_counter = 0; // GPU thread ([floor] lag=)
	// v445e (KYTY_POP_POLL_US): the tick and time of PopPendingOperations' last look at the GPU.
	uint64_t                              m_pop_poll_tick = 0;
	std::chrono::steady_clock::time_point m_pop_poll_time {};
	vk::CommandBuffer                   m_worker_buffer     = nullptr;
	uint64_t                            m_record_report_buffers = 0;
	uint64_t                            m_record_report_chunks  = 0;
	uint64_t                            m_record_report_drains  = 0;
	std::chrono::steady_clock::time_point m_record_report_time {};
	std::jthread                        m_record_thread;
};

} // namespace Libs::Graphics

namespace Libs::Graphics {
// Diagnostics (KYTY_FPS_LOG): what the next submission on this thread is for, counted by Submit().
void SetSubmitReason(const char* reason);
void SetSubmitReasonIfUnset(const char* reason);
} // namespace Libs::Graphics
#define KYTY_SUBMIT_REASON_STR2(x) #x
#define KYTY_SUBMIT_REASON_STR(x)  KYTY_SUBMIT_REASON_STR2(x)
#define KYTY_SUBMIT_REASON()       ::Libs::Graphics::SetSubmitReason(__FILE__ ":" KYTY_SUBMIT_REASON_STR(__LINE__))

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_COMMANDSCHEDULER_H_
