#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_COMMANDSCHEDULER_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_COMMANDSCHEDULER_H_

#include "common/common.h"
#include "common/uniqueFunction.h"
#include "graphics/host_gpu/renderer/masterSemaphore.h"
#include "graphics/host_gpu/renderer/render.h"
#include "local/vulkan-recording.h"

#include <source_location>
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

// ---- wolv-weave-b (18-12f) solo weave
struct WeaveSplicePass; // wolv-weave-b (18/12 f): render.h
// ---- fin (18-12f)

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
		const auto& command = ThreadCommand();
		return {command.m_registers, command.m_user_config, command.m_shaders};
	}
	void RebindRegisters(HW::Context& registers, HW::UserConfig& user_config,
	                     HW::Shader& shaders) noexcept {
		ThreadCommand().Bind(registers, user_config, shaders);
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
	// (wolv-weave-b: never on a thread with a recorder, which records directly against the placeholder.)
	[[nodiscard]] bool Threaded() const noexcept { return m_threaded && ThreadRecorder() == nullptr; }
	// Queues fn(vk::CommandBuffer) for the recording thread (threaded only). Captures must be
	// values; arrays go through Stash().
	template <typename F>
	void Record(F&& fn) {
		if (ThreadRecorder() != nullptr) [[unlikely]] RefuseRecorder("Record");
		if (m_upload_batch_open && !m_upload_batch_recording) {
			FlushUploadBatch();
		}
		RecordRaw(std::forward<F>(fn));
	}
	// KYTY_UPLOAD_BATCH (bufferCache.cpp, threaded recording only): CPU->buffer uploads recorded
	// back to back share one barrier before (when the batch opens) and one after, recorded here
	// right before the first other command queued (or at DrainRecording / Submit).
	[[nodiscard]] bool UploadBatchOpen() const noexcept {
		return m_upload_batch_open && ThreadRecorder() == nullptr;
	}
	[[nodiscard]] bool UploadBatchHas(vk::Buffer buffer) const noexcept {
		if (ThreadRecorder() != nullptr) [[unlikely]] return false;
		for (const auto& b: m_upload_batch_buffers) {
			if (b == buffer) return true;
		}
		return false;
	}
	void UploadBatchRecording(bool on) noexcept { m_upload_batch_recording = on; }
	void UploadBatchAdd(vk::Buffer buffer) {
		if (ThreadRecorder() != nullptr) [[unlikely]] RefuseRecorder("UploadBatchAdd");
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
		if (ThreadRecorder() != nullptr) [[unlikely]] RefuseRecorder("RecordRaw");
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
		if (ThreadRecorder() != nullptr) [[unlikely]] RefuseRecorder("Stash");
		if (data == nullptr || count == 0) {
			return nullptr;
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
	void NoteComputeState() noexcept {
		if (auto* recorder = ThreadRecorder(); recorder != nullptr) [[unlikely]] {
			recorder->compute_serial++;
			return;
		}
		m_compute_state_serial++;
	}
	[[nodiscard]] uint64_t ComputeStateSerial() const noexcept {
		if (const auto* recorder = ThreadRecorder(); recorder != nullptr) [[unlikely]] return recorder->compute_serial;
		return m_compute_state_serial;
	}
	// v445d: one per command buffer begun (BeginCommand), whatever ended the one before. The
	// producer's name for "the command buffer being recorded": with the recording thread the
	// VkCommandBuffer itself is only known on that thread. A new one has nothing bound.
	// wolv-weave-b (riesgo de la pieza b): moves at each splice of recorded work into the open command buffer
	// (SubmitRecorded, SpliceApart): what the spliced calls bound is not what a GPU-thread cache keyed by the tick and the
	// command buffer remembers (RenderExecutor's replay base). Always 0 without the weave (only the splices move it).
	[[nodiscard]] uint64_t SpliceSerial() const noexcept { return m_splice_serial; }
	[[nodiscard]] uint64_t CommandSerial() const noexcept {
		if (const auto* recorder = ThreadRecorder(); recorder != nullptr) [[unlikely]] return recorder->command_serial;
		return m_command_serial;
	}

	[[nodiscard]] bool Active() const noexcept { return ThreadCommand().m_registers != nullptr; }
	void                           CheckActive() const;
	CommandBuffer&                 Current();
	// (wolv-weave-b: on a thread with a recorder, its pending tick: no GPU completion reaches it.)
	[[nodiscard]] uint64_t CurrentTick() const noexcept {
		if (const auto* recorder = ThreadRecorder(); recorder != nullptr) [[unlikely]] return recorder->pending_tick;
		return m_master.CurrentTick();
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

	// ---- wolv-weave-b pieza (b) (KYTY_WEAVE): grabacion por hilo. Adaptado de DevList1454/KytyPS5 (weave-base
	// 7bc1a47b2, commandScheduler: Recorder, en su modo de paquetes de worker), GPL-2, al CommandScheduler de Wolverine.
	// A translation made on another thread (a weave worker, a speculation) records its Vulkan calls with a Recorder
	// current on that thread (SetThreadRecorder): this scheduler's recording calls there (Begin, Current,
	// BeginRendering, ...) use the recorder's own CommandBuffer, whose handle is the passive producer's placeholder
	// (vulkan-recording.h), so every call is recorded into the thread's passive producer and none reaches the driver.
	// Calls that would submit, wait for the GPU or touch the GPU thread's recording refuse (RecorderRefusal, thrown:
	// the translation is dropped). The GPU thread then hands the recorded segments, in guest order, to its open command
	// buffer (SubmitRecorded): replayed in place, or inside a RecordRaw closure on Wolverine's own recording thread. With
	// no recorder set on any thread (KYTY_WEAVE off) every path is the base's: one relaxed load of a zero count.
	static constexpr uint64_t PendingTick = uint64_t {1} << 62u;
	struct RecorderRefusal {
		const char* what = nullptr;
	};
	struct Recorder {
		struct Recorded {
			bool                            empty = false; // nothing recorded (its segment holds no call)
			LocalVulkanRecording::ChunkList chunks;
			// ---- wolv-weave-b (18-12f) solo weave
			std::shared_ptr<WeaveSplicePass> pass; // wolv-weave-b (18/12 f): solo con weave_pass
			// ---- fin (18-12f)
		};
		std::unique_ptr<CommandBuffer> command;
		std::vector<Recorded>          recorded; // in order
		// What its translation fences (CurrentTick): PendingTick and up.
		uint64_t pending_tick = PendingTick;
		// Its own serials (CommandSerial, ComputeStateSerial), in a space of their own: a cache entry made against one
		// is never taken for the GPU thread's command buffer, nor the other way round.
		uint64_t command_serial = 0;
		uint64_t compute_serial = 0;
		// ---- wolv-weave-b (18-12f) solo weave
		// wolv-weave-b (18/12 f): un worker del weave: el render pass se continua a traves del empalme (weave-pass.h).
		bool weave_pass = false;
		uint64_t flow_begins = 0, flow_ends = 0, flow_barriers = 0, flow_guest = 0, flow_draws = 0;
		// ---- fin (18-12f)
	};
	[[nodiscard]] std::unique_ptr<Recorder> CreateRecorder();
	void                                    DestroyRecorder(std::unique_ptr<Recorder> recorder);
	static void                             SetThreadRecorder(Recorder* recorder) noexcept;
	[[nodiscard]] static Recorder*          ThreadRecorder() noexcept {
		return s_thread_recorders.load(std::memory_order_relaxed) != 0 ? t_thread_recorder : nullptr;
	}
	[[noreturn]] static void RefuseRecorder(const char* what);
	// Begins a segment bound to these registers (the calling thread's passive producer armed) / ends the open one
	// (kept for SubmitRecorded).
	void BeginRecording(Recorder& recorder, HW::Context& registers, HW::UserConfig& user_config, HW::Shader& shaders);
	void EndRecording(Recorder& recorder);
	// GPU thread: the first `count` recorded segments, in order, after everything recorded into its open command
	// buffer so far; the tick they are fenced with (0: nothing recorded in them).
	uint64_t SubmitRecorded(Recorder& recorder, size_t count);
	// ---- wolv-weave-b (2h) solo weave
	// wolv-weave-b (2h) GPU thread: a weave parcel's calls (what its worker's EndRecording kept, moved out of the
	// recorder: Weave::Result::chunks) after everything recorded into its open command buffer, as SubmitRecorded does
	// for one segment (SpliceSerial moves). The tick they are fenced with.
	uint64_t SpliceChunks(std::shared_ptr<LocalVulkanRecording::ChunkList> chunks, const WeaveSplicePass* pass = nullptr,
	                      bool* extra_pass = nullptr, bool* extra_barrier = nullptr);
	// ---- fin (2h)
	// GPU thread: the open command buffer, with what SubmitRecorded put in it, submitted now.
	void FlushRecorded();
	// Drops what was recorded (never replayed): the open segment and every recorded one / the first `count`.
	void DiscardRecorded(Recorder& recorder);
	void DiscardFirst(Recorder& recorder, size_t count);
	// GPU thread: calls [begin, end) of a worker's apart buffer (vulkan-recording.h) after everything recorded into its
	// open command buffer, on the thread that records it. False: the part was refused, nothing recorded.
	bool SpliceApart(const std::shared_ptr<LocalVulkanRecording::Apart>& buffer, uint64_t begin, uint64_t end,
	                 bool last);

private:
	// The command buffer the calling thread records into: its recorder's, else this scheduler's.
	[[nodiscard]] CommandBuffer& ThreadCommand() noexcept {
		if (auto* recorder = ThreadRecorder(); recorder != nullptr) [[unlikely]] return *recorder->command;
		return m_command;
	}
	[[nodiscard]] const CommandBuffer& ThreadCommand() const noexcept {
		if (const auto* recorder = ThreadRecorder(); recorder != nullptr) [[unlikely]] return *recorder->command;
		return m_command;
	}
	// Threads with a recorder set (0: every path is the base's), and the calling thread's.
	static inline std::atomic<uint32_t>   s_thread_recorders {0};
	static inline thread_local Recorder* t_thread_recorder = nullptr;
	uint64_t                             m_recorders_made = 0;
	bool                                 m_spliced        = false; // SubmitRecorded put segments in the open buffer
	uint64_t                             m_splice_serial  = 0;     // SpliceSerial()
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
