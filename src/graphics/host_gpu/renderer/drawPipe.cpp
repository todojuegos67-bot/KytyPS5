#include "graphics/host_gpu/renderer/drawPipe.h"

#include "common/assert.h"
#include "common/cpuAffinity.h"
#include "common/fpsLog.h"
#include "common/profiler.h"
#include "common/sampler.h"
#include "common/threads.h"
#include "graphics/guest_gpu/command_processor/commandProcessor.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/host_gpu/pageManager.h"
#include "graphics/host_gpu/renderer/dispatchRun.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/occlusionQueries.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/renderer/renderStats.h"

#include <atomic>
#include <immintrin.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <thread>
#include <tuple>
#include <vector>

namespace Libs::Graphics::DrawPipe {

namespace {

// Packets in the ring. Stage B runs a draw in ~10 us; 64 is far more than it falls behind
// between drains, and bounds what a drain waits for.
constexpr uint64_t kSlots = 64;
// Spins (CPU pause) before a thread sleeps on the other: ~20-40 us.
constexpr uint32_t kSpins = 4096;

inline void CpuRelax() {
#if defined(_MSC_VER) || defined(__x86_64__) || defined(_M_X64)
	_mm_pause();
#endif
}

struct Pipe {
	RenderContext*              context = nullptr;
	std::unique_ptr<Packet[]>   slots;
	// Packets published by stage A / finished by stage B (monotonic). Stage B waits on
	// `published`, stage A on `finished`.
	std::atomic<uint64_t>       published {0};
	std::atomic<uint64_t>       finished {0};
	uint64_t                    acquired = 0; // stage A: Acquire handed out slot published
	bool                        pending  = false;
	std::thread                 thread;
	std::once_flag              started;
	// Statistics (stage A writes all but busy_ns).
	uint64_t                    pipelined  = 0;
	uint64_t                    events     = 0;
	uint64_t                    indirect_piped = 0, indirect_sync = 0, mesh_piped = 0; // KYTY_DRAW_PIPE_INDIRECT
	uint64_t                    sync_draws = 0;
	uint64_t                    drains[static_cast<size_t>(Reason::Count)] = {};
	uint64_t                    drain_waits = 0; // drains that found packets in flight
	uint64_t                    wait_ns     = 0; // stage A waiting (drains and a full ring)
	uint64_t                    full_waits  = 0;
	std::atomic<uint64_t>       busy_ns {0};      // stage B running packets
	// The writes of queued draws: (packet number, begin, end). Stage A adds before publishing,
	// stage B drops a packet's entries after recording it; readers on any thread look.
	std::mutex                                        pending_mutex;
	std::vector<std::tuple<uint64_t, uint64_t, uint64_t>> pending_writes;
	std::atomic<uint32_t>                             pending_count {0};
	uint64_t                                          ranged = 0; // stage A: writers queued with ranges
	std::chrono::steady_clock::time_point last_log = std::chrono::steady_clock::now();
	uint32_t                    drain_opcodes[256] = {};
	uint32_t                    drain_nops[64]     = {}; // IT_NOP drains by R field
};

Pipe& GetPipe() {
	static Pipe pipe;
	return pipe;
}

thread_local bool                    t_stage_a     = false;
thread_local bool                    t_stage_b     = false;
thread_local const PreparedPrograms* t_prepared    = nullptr;
thread_local bool                    t_draw_packet = false;

void RunPacket(Pipe& pipe, Packet& packet) {
	// The whole packet under the renderer mutex: stage A takes it for guest reads of GPU-written
	// bytes while preparing later draws (ReadShaderGuestMemory), and RenderExecutor::DrawIndex
	// pops pending operations before taking it itself.
	Common::LockGuard lock(pipe.context->GetMutex());
	if (packet.kind == Kind::Event) {
		if (packet.event_type == 0x39u) {
			// KYTY_DRAW_PIPE_EVENTS: after the draws before it were recorded (their queries).
			DrainProtectionHelper(ProtectDrainReason::GuestSignal); // as TriggerEvent does first
			Occlusion::DumpWithControl(*pipe.context, packet.event_count_control, packet.event_address);
			return;
		}
		packet.cp->TriggerEvent(packet.event_type, packet.event_index, 0);
		return;
	}
	auto& scheduler = pipe.context->GetCommandScheduler();
	auto& executor  = pipe.context->GetRenderExecutor();
	const auto bound = scheduler.BoundRegisters();
	scheduler.RebindRegisters(packet.ctx, packet.ucfg, packet.sh);
	t_prepared = &packet.prepared;
	Occlusion::NoteGuestDraw();
	if (packet.mesh_run) {
		// KYTY_DRAW_PIPE_MESH: what PrepareMeshArgsRun leaves for this packet (the recorder's state is
		// this thread's now); a batch that does not hold it converts from stage A's list.
		auto& run  = MeshArgsRun();
		run.packet = packet.mesh_packet;
		run.upcoming.clear();
		if (packet.mesh_packet != nullptr && !run.Contains(packet.mesh_packet) && packet.mesh_list != nullptr) {
			run.upcoming.assign(packet.mesh_list->begin() + packet.mesh_from, packet.mesh_list->end());
		}
	}
	if (packet.kind == Kind::DrawIndex) {
		executor.RunPipeDraw(packet.submit_id, scheduler.Current(), &packet.index_args, nullptr);
	} else {
		executor.RunPipeDraw(packet.submit_id, scheduler.Current(), nullptr, &packet.auto_args);
	}
	if (packet.mesh_run) {
		MeshArgsRun().packet = nullptr;
		packet.mesh_list.reset();
	}
	packet.cp->CompleteDraw();
	t_prepared = nullptr;
	scheduler.RebindRegisters(*bound.registers, *bound.user_config, *bound.shaders);
}

void StageBMain(Pipe* pipe) {
	KYTY_PROFILER_THREAD("Thread_GpuDraw");
	Common::PreferPerformanceCores("GPU draw thread (KYTY_DRAW_PIPE)");
	Common::RaiseGpuThreadPriority();
	Common::Sampler::RegisterCurrentThread("gpu-draw");
	GuestGpu::MarkDrawPipeThread();
	t_stage_b = true;
	uint64_t next = 0;
	for (;;) {
		auto published = pipe->published.load(std::memory_order_acquire);
		// A short spin first: the command processor publishes the next draw within microseconds
		// in a run of draws, and a sleep and wake-up cost more than that.
		for (uint32_t spin = 0; published == next && spin < kSpins; spin++) {
			CpuRelax();
			published = pipe->published.load(std::memory_order_acquire);
		}
		while (published == next) {
			pipe->published.wait(published, std::memory_order_acquire);
			published = pipe->published.load(std::memory_order_acquire);
		}
		const auto begin = std::chrono::steady_clock::now();
		for (; next != published; next++) {
			auto& packet = pipe->slots[next % kSlots];
			RunPacket(*pipe, packet);
			if (packet.kind != Kind::Event && !packet.prepared.write_ranges.empty()) {
				// Recorded: the buffer cache marks those bytes GPU-written now.
				std::lock_guard lock(pipe->pending_mutex);
				std::erase_if(pipe->pending_writes, [&](const auto& entry) { return std::get<0>(entry) <= next; });
				pipe->pending_count.store(static_cast<uint32_t>(pipe->pending_writes.size()), std::memory_order_release);
			}
			pipe->finished.store(next + 1, std::memory_order_release);
			pipe->finished.notify_all();
		}
		pipe->busy_ns.fetch_add(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
		                                                  std::chrono::steady_clock::now() - begin)
		                                                  .count()),
		                        std::memory_order_relaxed);
	}
}

void WaitFinished(Pipe& pipe, uint64_t target) {
	auto finished = pipe.finished.load(std::memory_order_acquire);
	if (finished >= target) {
		return;
	}
	// KYTY_DRAW_PIPE_ASYNC: stage A may hold the renderer mutex here (the per-packet scope of the
	// async-compute mode); stage B needs it for every packet, so it is released while waiting and
	// this thread's registers are bound again afterwards.
	struct Released {
		RenderContext* context = nullptr;
		uint32_t       depth   = 0;
		~Released() {
			if (depth != 0) {
				context->ReacquireRenderer(depth);
				GuestGpu::RebindCurrentProcessor();
			}
		}
	} released;
	if (RenderContext::HoldsRenderer() && pipe.context != nullptr) {
		released.context = pipe.context;
		released.depth   = pipe.context->ReleaseRenderer();
	}
	const auto begin = std::chrono::steady_clock::now();
	for (uint32_t spin = 0; finished < target && spin < kSpins; spin++) {
		CpuRelax();
		finished = pipe.finished.load(std::memory_order_acquire);
	}
	while (finished < target) {
		pipe.finished.wait(finished, std::memory_order_acquire);
		finished = pipe.finished.load(std::memory_order_acquire);
	}
	pipe.wait_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
	                                          std::chrono::steady_clock::now() - begin)
	                                          .count());
}

void MaybeLog(Pipe& pipe) {
	// KYTY_DRAW_PIPE_STATS=1: the 5 s [draw-pipe] stats without the full FPS diagnostics.
	static const bool log = Common::FpsLogDiagnostics() || [] {
		const char* value = std::getenv("KYTY_DRAW_PIPE_STATS");
		return value != nullptr && value[0] == '1';
	}();
	if (!log) {
		return;
	}
	const auto now = std::chrono::steady_clock::now();
	if (now - pipe.last_log < std::chrono::seconds(5)) {
		return;
	}
	const double seconds = std::chrono::duration<double>(now - pipe.last_log).count();
	pipe.last_log        = now;
	const auto   busy    = pipe.busy_ns.exchange(0, std::memory_order_relaxed);
	const auto   per_s   = [&](uint64_t value) { return static_cast<double>(value) / seconds; };
	std::string  top;
	for (int round = 0; round < 5; round++) {
		uint32_t best = 0, best_count = 0;
		for (uint32_t op = 0; op < 256; op++) {
			if (pipe.drain_opcodes[op] > best_count) {
				best       = op;
				best_count = pipe.drain_opcodes[op];
			}
		}
		if (best_count == 0) break;
		char item[32];
		std::snprintf(item, sizeof(item), " 0x%02x:%.0f", best, per_s(best_count));
		top += item;
		pipe.drain_opcodes[best] = 0;
	}
	for (auto& count: pipe.drain_opcodes) count = 0;
	std::string nops;
	for (uint32_t r = 0; r < 64; r++) {
		if (pipe.drain_nops[r] == 0) continue;
		char item[32];
		std::snprintf(item, sizeof(item), " r%02x:%.0f", r, per_s(pipe.drain_nops[r]));
		nops += item;
		pipe.drain_nops[r] = 0;
	}
	if (!nops.empty()) top += " | NOP drains:" + nops;
	if (IndirectEnabled()) {
		char item[160];
		std::snprintf(item, sizeof(item), " | indirect pipelined %.0f/s, mesh pipelined %.0f/s, mesh on stage A %.0f/s",
		              per_s(pipe.indirect_piped), per_s(pipe.mesh_piped), per_s(pipe.indirect_sync));
		top += item;
		pipe.indirect_piped = pipe.indirect_sync = pipe.mesh_piped = 0;
	}
	const auto& d = pipe.drains;
	std::fprintf(stderr,
	             "[draw-pipe] 5 s: pipelined %.0f/s, events %.0f/s, on stage A %.0f/s | drains/s packet %.0f commands %.0f "
	             "slice %.0f fault %.0f gpu-state %.0f writes %.0f pending-read %.0f unready %.0f (waited %.0f/s, full %.0f/s) | writers ranged %.0f/s | "
	             "stage A waiting %.0f ms/s, stage B busy %.0f ms/s | drain packets:%s\n",
	             per_s(pipe.pipelined), per_s(pipe.events), per_s(pipe.sync_draws), per_s(d[0]), per_s(d[1]), per_s(d[2]),
	             per_s(d[3]), per_s(d[4]), per_s(d[5]), per_s(d[6]), per_s(d[7]), per_s(pipe.drain_waits),
	             per_s(pipe.full_waits), per_s(pipe.ranged), per_s(pipe.wait_ns) / 1e6, per_s(busy) / 1e6, top.c_str());
	pipe.pipelined = pipe.events = pipe.sync_draws = pipe.ranged = pipe.drain_waits = pipe.full_waits = pipe.wait_ns = 0;
	for (auto& count: pipe.drains) count = 0;
}

} // namespace

bool AsyncAllowed() {
	static const bool allowed = [] {
		const char* value = std::getenv("KYTY_DRAW_PIPE_ASYNC");
		return value == nullptr || value[0] != '0'; // on by default (=0 off)
	}();
	return allowed;
}

bool Enabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_DRAW_PIPE");
		if (value != nullptr && value[0] == '0') { // on by default (=0 off)
			return false;
		}
		if ((GuestGpu::AsyncThreadConfigured() && !AsyncAllowed()) || RenderStats::IndirectReplayConfigured()) {
			std::fprintf(stderr, "[draw-pipe] off: needs the async-compute thread and indirect replay off\n");
			return false;
		}
		std::fprintf(stderr, "[draw-pipe] on: direct draws run on a second thread%s\n",
		             GuestGpu::AsyncThreadConfigured() ? " (with the async-compute thread, KYTY_DRAW_PIPE_ASYNC)" : "");
		return true;
	}();
	return enabled;
}

bool InFlightHere() {
	if (!t_stage_a) {
		return false;
	}
	auto& pipe = GetPipe();
	return pipe.finished.load(std::memory_order_acquire) != pipe.published.load(std::memory_order_relaxed);
}

bool IsStageB() {
	return t_stage_b;
}

Packet& Acquire(RenderContext& context) {
	auto& pipe = GetPipe();
	std::call_once(pipe.started, [&] {
		pipe.context = &context;
		pipe.slots   = std::make_unique<Packet[]>(kSlots);
		pipe.thread  = std::thread(StageBMain, &pipe);
		pipe.thread.detach();
	});
	t_stage_a = true;
	EXIT_IF(pipe.pending);
	const auto published = pipe.published.load(std::memory_order_relaxed);
	if (published - pipe.finished.load(std::memory_order_acquire) >= kSlots) {
		pipe.full_waits++;
		WaitFinished(pipe, published - kSlots + 1);
	}
	pipe.pending = true;
	return pipe.slots[published % kSlots];
}

void Publish() {
	auto& pipe = GetPipe();
	EXIT_IF(!pipe.pending);
	const auto number = pipe.published.load(std::memory_order_relaxed);
	auto&      packet = pipe.slots[number % kSlots];
	if (packet.kind != Kind::Event && !packet.prepared.write_ranges.empty()) {
		std::lock_guard lock(pipe.pending_mutex);
		for (const auto& [begin, end]: packet.prepared.write_ranges) {
			pipe.pending_writes.emplace_back(number, begin, end);
		}
		pipe.pending_count.store(static_cast<uint32_t>(pipe.pending_writes.size()), std::memory_order_release);
		pipe.ranged++;
	}
	pipe.pending = false;
	pipe.pipelined++;
	pipe.published.fetch_add(1, std::memory_order_release);
	pipe.published.notify_one();
	MaybeLog(pipe);
}

void Cancel() {
	auto& pipe = GetPipe();
	EXIT_IF(!pipe.pending);
	pipe.pending = false;
}

void Drain(Reason reason, uint32_t opcode) {
	if (!t_stage_a) {
		return;
	}
	auto& pipe = GetPipe();
	EXIT_IF(pipe.pending);
	const auto published = pipe.published.load(std::memory_order_relaxed);
	if (pipe.finished.load(std::memory_order_acquire) == published) {
		return;
	}
	pipe.drains[static_cast<size_t>(reason)]++;
	if (reason == Reason::Packet) {
		pipe.drain_opcodes[opcode & 0xffu]++;
		if ((opcode & 0xffu) == 0x10u) pipe.drain_nops[(opcode >> 8u) & 0x3fu]++;
	}
	pipe.drain_waits++;
	WaitFinished(pipe, published);
}

bool DeferrableEvent(uint32_t event_type) {
	switch (event_type) {
		// Partial flushes and cache writebacks: barriers (TriggerEvent).
		case 0x07u:
		case 0x0fu:
		case 0x10u:
		case 0x16u:
		case 0x31u:
		case 0x2au:
		case 0x2cu:
		case 0x2eu: return true;
		// KYTY_DRAW_PIPE_EVENTS: types TriggerEvent only logs, and occlusion dumps with host
		// queries (they read the queries the draws in flight record, so they belong on stage B).
		case 0x0du:
		case 0x0eu:
		case 0x12u:
		case 0x17u:
		case 0x18u:
		case 0x19u:
		case 0x1au:
		case 0x1bu:
		case 0x38u:
		case 0x3au: return EventsEnabled();
		case 0x39u: return EventsEnabled() && Occlusion::Enabled();
		default: return false;
	}
}

bool EventsEnabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_DRAW_PIPE_EVENTS");
		const bool  on    = value == nullptr || value[0] != '0'; // on by default (=0 off)
		if (on) {
			std::fprintf(stderr, "[draw-pipe] events: occlusion dumps and ignored event types run on stage B\n");
		}
		return on;
	}();
	return enabled;
}

void QueueEvent(CommandProcessor& cp, uint32_t event_type, uint32_t event_index, uint64_t event_address,
                uint32_t event_count_control) {
	auto& pipe = GetPipe();
	auto& packet       = Acquire(*pipe.context);
	packet.kind        = Kind::Event;
	packet.cp          = &cp;
	packet.event_type  = event_type;
	packet.event_index = event_index;
	packet.event_address       = event_address;
	packet.event_count_control = event_count_control;
	pipe.events++;
	pipe.pending = false;
	pipe.published.fetch_add(1, std::memory_order_release);
	pipe.published.notify_one();
}

bool PendingWriteOverlaps(uint64_t address, uint64_t size) {
	auto& pipe = GetPipe();
	if (pipe.pending_count.load(std::memory_order_acquire) == 0 || size == 0) {
		return false;
	}
	std::lock_guard lock(pipe.pending_mutex);
	const auto end = address + size;
	for (const auto& [number, begin, stop]: pipe.pending_writes) {
		if (begin < end && address < stop) {
			return true;
		}
	}
	return false;
}

void DrainIfPendingWrite(uint64_t address, uint64_t size) {
	if (InFlightHere() && PendingWriteOverlaps(address, size)) {
		Drain(Reason::PendingRead);
	}
}

bool HasPendingWrites() {
	return GetPipe().pending_count.load(std::memory_order_acquire) != 0;
}

bool RangesEnabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_DRAW_PIPE_RANGES");
		return value == nullptr || value[0] != '0';
	}();
	return enabled;
}

const PreparedPrograms* CurrentPrepared() {
	return t_prepared;
}

void SetDrawPacket(bool draw_packet) {
	t_draw_packet = draw_packet;
}

bool DrawPacket() {
	return t_draw_packet;
}

bool IndirectEnabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_DRAW_PIPE_INDIRECT");
		const bool  on    = (value != nullptr && value[0] == '1') || MeshEnabled();
		if (on) {
			std::fprintf(stderr, "[draw-pipe] indirect: DRAW_INDIRECT with GPU counts (vertex pipeline) runs on stage B\n");
		}
		return on;
	}();
	return enabled;
}

bool MeshEnabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_DRAW_PIPE_MESH");
		const bool  on    = value != nullptr && value[0] == '1';
		if (on) {
			std::fprintf(stderr, "[draw-pipe] mesh: mesh DRAW_INDIRECT runs on stage B with its mesh-args run\n");
		}
		return on;
	}();
	return enabled;
}

void NoteMesh() {
	GetPipe().mesh_piped++;
}

void NoteIndirect(bool pipelined) {
	auto& pipe = GetPipe();
	(pipelined ? pipe.indirect_piped : pipe.indirect_sync)++;
}

bool VerifyEnabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_DRAW_PIPE_VERIFY");
		const bool  on    = value != nullptr && value[0] == '1';
		if (on) {
			std::fprintf(stderr, "[draw-pipe] verify: stage B selects each pipelined draw's programs again and compares\n");
		}
		return on;
	}();
	return enabled;
}

std::mutex& VerifyMutex() {
	static std::mutex mutex;
	return mutex;
}

// Stage B only (what 0x80: skipped, stage A was selecting).
void NoteVerify(bool same, uint32_t what) {
	static uint64_t compared = 0, different = 0, by_what[8] = {};
	static auto     last     = std::chrono::steady_clock::now();
	static uint64_t skipped = 0;
	if (what == 0x80u) {
		skipped++;
	} else {
		compared++;
	}
	if (!same && what != 0x80u) {
		different++;
		for (uint32_t bit = 0; bit < 8; bit++) {
			if ((what & (1u << bit)) != 0) by_what[bit]++;
		}
	}
	const auto now = std::chrono::steady_clock::now();
	if (now - last < std::chrono::seconds(5)) {
		return;
	}
	last = now;
	std::fprintf(stderr,
	             "[draw-pipe-verify] 5 s: %llu draws compared, %llu different (programs %llu, buffers %llu, images %llu, "
	             "samplers %llu, srt %llu, user data %llu, vertex inputs %llu), %llu skipped\n",
	             static_cast<unsigned long long>(compared), static_cast<unsigned long long>(different),
	             static_cast<unsigned long long>(by_what[0]), static_cast<unsigned long long>(by_what[1]),
	             static_cast<unsigned long long>(by_what[2]), static_cast<unsigned long long>(by_what[3]),
	             static_cast<unsigned long long>(by_what[4]), static_cast<unsigned long long>(by_what[5]),
	             static_cast<unsigned long long>(by_what[6]), static_cast<unsigned long long>(skipped));
	compared = different = skipped = 0;
	for (auto& count: by_what) count = 0;
}

void NoteSyncDraw() {
	auto& pipe = GetPipe();
	pipe.sync_draws++;
	MaybeLog(pipe);
}

} // namespace Libs::Graphics::DrawPipe
