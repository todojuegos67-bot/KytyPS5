#pragma once
// KYTY_ASYNC_UPLOAD: buffer upload copies (guest memory -> host-visible staging memory) run on
// one worker, in the order the render thread recorded them; a queue submission first waits for
// the copies recorded before it. The render thread only records the copy commands.
// KYTY_ASYNC_UPLOAD=2: the staging copies of image uploads (ObtainBufferForImage) as well.
//
// The worker reads the guest range through the guest's mapping where it can (CopyFrom: a page without access
// ends a guarded copy) and through the backing view past that: a guest write or protection change never takes it
// into the guest's fault handler, and unmapping a range waits for the jobs on it before the range can be reused.

#include "local/espera-hilos.h" // (espera-hilos)
#include "common/guardedCopy.h"
#include "raiz.h" // (raiz2: KYTY_RAIZ, CopyFrom)
#include "tiron8.h" // (tiron8: KYTY_TIRON8)
#include "subida-caminos.h" // (subida-caminos: diagnostico por camino, KYTY_RAM_DIAG)
#include "subida-ceros.h" // (subida-ceros: KYTY_SUBIDA_CEROS)

namespace Libs::LibKernel::Memory {
bool NativeUntouchedPages(uint64_t page, uint32_t pages, uint64_t* untouched); // (subida-ceros, kernel/memory.h)
bool NativeGuardedRead(void* destination, const void* guest, uint64_t size); // (raiz2, kernel/memory.h)
void NativeWindowRun(const void* guest, uint64_t size, void (*access)(void*), void* context); // (tiron8, kernel/memory.h)
} // namespace Libs::LibKernel::Memory
#include "live-census.h"
#include "live-counters.h"
#include "local-platform.h"
#include "parallel-pages.h"
#include "spin-gate.h"

#include <algorithm>
#include <cstdio>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>
#include <x86intrin.h>

extern "C" {
extern volatile std::atomic<uint32_t> kyty_local_async_upload_mode;
// KYTY_UPLOAD_LANES (live 1..3, default 1; re-notes agent/tasks/20261103-UPLOAD-WORKERS-2.md): 2 = a run's write protections split by
// guest region (4 MiB, the trackers' and the page manager's region: their per-region locks) over the worker and a second thread
// (Kyty.Upload2), which sleeps on a futex between runs and never spins; the run's copies still start only after both lanes are done,
// and one region's protections stay in queue order in its one lane. 3 = 2 with the order checks (upload_lane_mismatch must stay 0).
// (A census at 1-1, usc 1103-1817: the waited batches' protections all single-region with no call among them, the lanes 45-57 / 43-55 %.)
extern volatile std::atomic<uint32_t> kyty_local_upload_lanes;
// KYTY_UPLOAD_HELP (live kyty_local_upload_help): whether the render thread's Drain runs the jobs the upload worker is not
// at itself (Worker::Help): 1 always (the Steam Deck build's default), 0 never, 2 (the default elsewhere) while the
// process's CPUs are busy, the spin gate shut (fewer than three of them idle, spin-gate.h). On the Deck's four cores the
// worker, asleep or waiting for a CPU, left the render thread waiting 7.2-7.7 ms a frame, 1.1-1.3 with it helping (stand
// 30.5 -> 32.8 fps). The 22-CPU desktop held to six of them: the wait 1.8-1.9 -> 0.6 ms, 63.7-66.3 -> 66.6-68.5 fps at
// 1-1, the same lows; to four: 4.1-4.4 -> 0.9-1.0 ms, +4% (the jobs at normal priority: Help). With CPUs to spare the
// worker is at its jobs at once, and the render thread taking them gained nothing and made the 1% lows worse (10-27).
inline volatile std::atomic<uint32_t> kyty_local_upload_help {[] {
	const char* value = std::getenv("KYTY_UPLOAD_HELP");
	if (value != nullptr && (value[0] == '0' || value[0] == '1' || value[0] == '2') && value[1] == '\0')
		return static_cast<uint32_t>(value[0] - '0');
	return 0u; // (DeS port: 0 = never, the behaviour before Help; upstream's default is 2)
}()};
}

namespace AsyncUpload {

// (raiz10) Now OFF by default (=1 turns it on): 20261116-044058 (KYTY_RAIZ=1) measured it - the worker waited for the
// protection side's lock 102.6 ms/s out of the protection thread's 128.6 ms/s (the two serialized through it, no overlap),
// the GPU thread's upload wait as before (upw 2.93 against raiz8's 2.89), and a protection queued after a copy may run
// during that copy (the flicker the user saw rising with the frame rate is suspected of it: not proven).
// (raiz9) KYTY_UPLOAD_PROT_THREAD (default on; =0: as before): the upload jobs' write protections run on a thread of their
// own (Kyty.UploadProt), in queue order, ahead of the worker, which copies every run whose protections are done while the
// next ones are being protected. Before, the worker did a whole backlog's protections, then its copies: its time was their
// sum, and the GPU thread's wait at each submission (Drain) waited for both. 20261116-034739 (KYTY_RAIZ=1), at 4-6.5 k table
// draws: the worker busy 4.6-6.1 ms/frame, 2.3-3.2 of it protections (upload_call_us), the GPU thread waiting for it 2.0-3.6
// ms/frame (upload); the old memory (203605, 215649): busy 2.7-4.2, protections 1.0-1.3, waits 1.0-1.7. A copy still comes
// after every protection pushed before it (the order the write faults need: a write after the copy faults), and a call
// that is not a protection still runs on the worker, in order, with every protection before it done and none after it
// begun. The worker protects too when it has nothing protected to copy (never slower than before), and copies a run only
// once it holds 1 MiB or the protections caught up with it (the copies' helper threads start at 1 MiB: CopyRun).
[[nodiscard]] inline bool ProtThreadOn() {
	static const bool on = [] {
		const char* v   = std::getenv("KYTY_UPLOAD_PROT_THREAD");
		const bool  set = v != nullptr && v[0] == '1'; // (raiz10: off unless =1)
		std::printf("Upload worker: protection thread %s (KYTY_UPLOAD_PROT_THREAD%s): the uploads' write protections run ahead "
		            "of their copies on a thread of their own\n",
		            set ? "ON" : "off", set ? "=0 turns it off" : "=1 turns it on");
		std::fflush(stdout);
		return set;
	}();
	return on;
}

// True on the worker's thread (a fault there cannot wait for the render thread, which may wait for the worker).
inline thread_local bool t_worker = false;

// KYTY_SERVE_IN_WAITS (GuestGpu::ServeInWaits), set by the GPU thread. Asked only by a Wait that was told to serve
// (the drains before a guest memory write of the command processor and at the frame boundary; a submit's or an
// unmap's drain never serves). With false: whether that Wait spins to the copies' end, running the guest commands
// queued for the GPU thread meanwhile (a game thread's readback fault waits for its command there); with true: run
// them, true when some ran.
inline bool (*g_serve_hook)(bool serve) = nullptr;

// (anuncio2, KYTY_RAIZ_ANNOUNCE with KYTY_RAIZ_VERIFY or KYTY_DS_WRITE_FRAME=2: the audits of the no-watch pages) Told
// on the copying thread just before (`done` false) and just after (`done` true, `destination` holding the bytes read)
// each copy of guest [guest, guest + size) into staging memory. Null (the default): one relaxed load per copy.
// Set by BufferCache (bufferCache.cpp) when an audit is on.
inline std::atomic<void (*)(uint64_t guest, const uint8_t* destination, uint64_t size, bool done)> g_copy_hook {nullptr};

// (subida-timeline, KYTY_SUBIDA_TIMELINE=1) Told the new done sequence each time it is published (any thread that
// publishes it): commandScheduler.cpp signals a Vulkan timeline semaphore to it, the deferred submits wait for it on
// the GPU instead of Kyty.Record waiting on the CPU. Null (the default): one relaxed load per publish.
inline std::atomic<void (*)(uint64_t done)> g_done_hook {nullptr};

class Worker {
public:
	static constexpr uint64_t Capacity = 1u << 16;
	// KYTY_UPLOAD_LANES: the guest region a lane is chosen by: the trackers' region managers' and the page manager's region,
	// whose locks protections take (bufferCache.cpp asserts it is TRACKER_REGION_SIZE).
	static constexpr uint64_t LaneRegion = uint64_t {4} << 20u;

	Worker(): m_jobs(std::make_unique<Job[]>(Capacity)), m_pipeline(ProtThreadOn()), m_thread([this] { Run(); }) {
		(void)Tiron8::On(); // (tiron8 v2: its start-up line, on or off)
		if (m_pipeline) m_prot_thread = std::thread([this] { ProtRun(); }); // (raiz9)
	}
	~Worker() {
		m_stop.store(true, std::memory_order_seq_cst);
		m_head.fetch_add(0, std::memory_order_seq_cst);
		m_head.notify_all();
		m_done.notify_all(); // (raiz9: the protection thread may wait for the worker's progress)
		m_thread.join();
		if (m_prot_thread.joinable()) m_prot_thread.join();
		m_lane_posted.fetch_add(1, std::memory_order_seq_cst);
		m_lane_posted.notify_all();
		if (m_lane_thread.joinable()) m_lane_thread.join();
	}
	Worker(const Worker&)            = delete;
	Worker& operator=(const Worker&) = delete;

	// Render thread only: copies the backing of guest [guest, guest + size). Returns the sequence number
	// that covers this copy. A null source zero-fills (an unmapped part of a streamed texture pool).
	uint64_t Push(uint8_t* destination, const uint8_t* source, uint64_t size, uint64_t guest) {
		return Add({destination, source, size, nullptr, nullptr, guest, size, false});
	}
	// Render thread only: runs call(context, a, b) on the worker in queue order; it works on guest
	// [guest, guest + guest_size).
	uint64_t PushCall(void (*call)(void*, uint64_t, uint64_t), void* context, uint64_t a, uint64_t b, uint64_t guest,
	                  uint64_t guest_size) {
		return Add({reinterpret_cast<uint8_t*>(a), nullptr, b, call, context, guest, guest_size, false});
	}
	// Render thread only: as PushCall, for a write protection of guest pages the copies pushed after it read
	// (KYTY_ASYNC_REPROTECT): it may run before copies pushed ahead of it too (Run).
	uint64_t PushProtection(void (*call)(void*, uint64_t, uint64_t), void* context, uint64_t a, uint64_t b,
	                        uint64_t guest, uint64_t guest_size) {
		return Add({reinterpret_cast<uint8_t*>(a), nullptr, b, call, context, guest, guest_size, true});
	}
	// Render thread only: wakes the worker after a batch of pushes.
	void Kick() {
		// (raiz9: two threads may sleep on m_head - the worker, the protection thread -: both woken.)
		if (m_sleeping.load(std::memory_order_seq_cst) || m_prot_sleeping.load(std::memory_order_seq_cst)) m_head.notify_all();
	}
	// Render thread only: the sequence number of the last pushed copy.
	[[nodiscard]] uint64_t Pushed() const { return m_head.load(std::memory_order_relaxed); }
	// Render thread only: the sequence number of the last finished job (KYTY_WRITE_GUARD: whether any is pending).
	[[nodiscard]] uint64_t Done() const { return m_done.load(std::memory_order_acquire); }
	// Render thread only: the sequence number of the last pending job on guest [vaddr, vaddr + size), or 0.
	[[nodiscard]] uint64_t PendingOn(uint64_t vaddr, uint64_t size) const {
		const uint64_t head = m_head.load(std::memory_order_relaxed);
		uint64_t       last = 0;
		for (uint64_t sequence = m_done.load(std::memory_order_acquire); sequence < head; ++sequence) {
			const Job& job = m_jobs[sequence % Capacity];
			if (job.guest < vaddr + size && vaddr < job.guest + job.guest_size) last = sequence + 1;
		}
		return last;
	}

	// Any thread: returns once every copy up to `sequence` is in staging memory. `serve`: GPU thread only, run the
	// guest commands queued meanwhile (g_serve_hook).
	void Wait(uint64_t sequence, bool serve = false) {
		if (m_done.load(std::memory_order_acquire) >= sequence) return;
		const auto start = std::chrono::steady_clock::now();
		const auto note  = [&] {
			const auto ns = (std::chrono::steady_clock::now() - start).count();
			LiveCensus::g_upload_wait_ns.fetch_add(ns, std::memory_order_relaxed);
			LiveCounters::Add(LiveCounters::UploadWaitUs, static_cast<uint64_t>(ns) / 1000u);
		};
		if (serve && g_serve_hook != nullptr && g_serve_hook(false)) {
			Kick();
			while (m_done.load(std::memory_order_acquire) < sequence)
				if (!g_serve_hook(true)) _mm_pause();
			return note();
		}
		for (int spin = 0; spin < 4000; ++spin) {
			if (m_done.load(std::memory_order_acquire) >= sequence) return note();
			_mm_pause();
		}
		const EsperaHilos::Espera espera_hilos("subidas (Kyty.Upload)"); // (espera-hilos)
		m_waiters.fetch_add(1, std::memory_order_seq_cst);
		for (uint64_t done; (done = m_done.load(std::memory_order_seq_cst)) < sequence;)
			m_done.wait(done, std::memory_order_seq_cst);
		m_waiters.fetch_sub(1, std::memory_order_relaxed);
		note();
	}

	// Render thread (Drain): as Wait, but the jobs up to `sequence` that the worker is not at (asleep, or not yet given a
	// CPU) are run here, in queue order: on the Steam Deck's four cores the render thread waited ~7 ms a frame for jobs
	// the worker ran in ~3.6 ms. Only write protections and copies: a call of another kind (a read through the guest's
	// mapping, which may fault into a readback) is left to the worker, and waited for.
	void Help(uint64_t sequence) {
		if (m_done.load(std::memory_order_acquire) >= sequence) return;
		// (raiz9: with the protection thread the jobs' order is kept by the worker and that thread alone: waited for.)
		if (m_pipeline) {
			Kick();
			Wait(sequence);
			return;
		}
		const auto start = std::chrono::steady_clock::now();
		// The jobs at the worker's priority, not the render thread's above the game's threads: held to four CPUs, the game's
		// threads starved behind them, frames of 100-500 ms with the render thread idle (1-1, 1% lows 25-45 -> 7-13 fps;
		// at normal priority the lows as without the help, +4% fps). (The Steam Deck build keeps the render thread's core
		// for it alone, KYTY_RENDER_CORE: nothing of the game's runs there.)
		std::optional<LocalPlatform::NormalPriority> normal;
		for (int spin = 0; m_done.load(std::memory_order_acquire) < sequence;) {
			if (m_process.try_lock()) {
#if !defined(KYTY_STEAM_DECK)
				if (!normal) normal.emplace();
#endif
				const uint64_t done = m_done.load(std::memory_order_relaxed);
				const uint64_t head = m_head.load(std::memory_order_acquire);
				const uint64_t ran  = done < head ? Process(done, head, true) : done;
				m_process.unlock();
				if (ran == done) break; // (the next job is the worker's)
				continue;
			}
			if (++spin >= 4000) break; // (the worker is at them)
			_mm_pause();
		}
		normal.reset();
		const auto helped = (std::chrono::steady_clock::now() - start).count();
		if (m_done.load(std::memory_order_acquire) < sequence) {
			Kick();
			Wait(sequence);
		}
		LiveCounters::Add(LiveCounters::UploadHelpUs, static_cast<uint64_t>(helped) / 1000u);
	}

private:
	struct Job {
		uint8_t*       destination;
		const uint8_t* source;
		uint64_t       size;
		void (*call)(void*, uint64_t, uint64_t); // with destination as `a`, size as `b`
		void*    context;
		uint64_t guest, guest_size;
		bool     protection; // a call PushProtection queued
	};

	uint64_t Add(const Job& job) {
		const uint64_t head = m_head.load(std::memory_order_relaxed);
		// (raiz9: a slot is free once the worker and the protection thread are both past it.)
		while (head - OldestInUse() >= Capacity) {
			Kick();
			_mm_pause();
		}
		m_jobs[head % Capacity] = job;
		m_head.store(head + 1, std::memory_order_seq_cst);
		return head + 1;
	}

	void Run() {
		LocalPlatform::SetThreadName("Kyty.Upload");
		t_worker               = true;
		Raiz::t_upload_thread  = true; // (raiz9: the "[raiz]" line's PROTECT COST, upload threads)
		// Created by the render thread: do not inherit its dedicated CPU.
		LocalPlatform::PinThreadToCpuList(std::getenv("KYTY_RECORDING_CPUS"));
		// Pause iterations the worker polls for new copies before it sleeps (while its CPUs idle: spin-gate.h).
		constexpr uint32_t UploadSpins = 20000;
		for (;;) {
			uint64_t       done  = m_done.load(std::memory_order_acquire);
			uint64_t       head  = m_head.load(std::memory_order_acquire);
			const uint32_t spins = head == done && SpinGate::Open(true) ? UploadSpins : 0;
			for (uint32_t spin = 0; head == done && spin < spins; ++spin) {
				_mm_pause();
				head = m_head.load(std::memory_order_acquire);
				done = m_done.load(std::memory_order_acquire);
			}
			if (head == done) {
				LiveCounters::Add(LiveCounters::UploadSleeps);
				m_sleeping.store(true, std::memory_order_seq_cst);
				head = m_head.load(std::memory_order_seq_cst);
				if (head == done) {
					if (m_stop.load(std::memory_order_seq_cst)) return;
					m_head.wait(done, std::memory_order_seq_cst);
				}
				m_sleeping.store(false, std::memory_order_relaxed);
				continue;
			}
			// (The render thread may be running jobs itself: Help.)
			std::lock_guard process(m_process);
			done = m_done.load(std::memory_order_relaxed);
			head = m_head.load(std::memory_order_acquire);
			if (done < head) Process(done, head, false);
		}
	}

	// Jobs [done, head) in queue order (the caller holds m_process), m_done published as they finish; `helper`: stops at a
	// call other than a write protection. Returns the jobs' new end.
	uint64_t Process(uint64_t done, uint64_t head, bool helper) {
		if (m_pipeline && !helper) return ProcessPipelined(done, head); // (raiz9)
		const auto start = std::chrono::steady_clock::now();
		const auto since = [](std::chrono::steady_clock::time_point from) {
			return static_cast<uint64_t>((std::chrono::steady_clock::now() - from).count()) / 1000u;
		};
		const auto     call  = [](const Job& job) { CallJob(job); };
		// (KYTY_UPLOAD_LANES, read once a batch. Only the worker splits: a helping render thread would wait on the second
		// thread, the stall Help exists to avoid, and the second thread takes its creator's priority and CPUs.)
		const uint32_t lanes = helper ? 1u : kyty_local_upload_lanes.load(std::memory_order_relaxed);
		while (done < head) {
			if (const Job& job = m_jobs[done % Capacity]; job.call != nullptr && !job.protection) {
				if (helper) break;
				const auto called = std::chrono::steady_clock::now();
				call(job);
				const auto called_us = since(called);
				LiveCounters::Add(LiveCounters::UploadCallUs, called_us);
				if (SubidaCaminos::On()) SubidaCaminos::Sumar(SubidaCaminos::Prot, job.size, called_us); // (subida-caminos)
				++done;
				continue;
			}
			// The jobs up to the next other call (which keeps its place): their write protections first, in their
			// order, then their copies, which are independent of each other. A copy follows the protection of its
			// pages (pushed before it) either way: one pushed after the copy only re-arms its pages sooner, and the
			// copy that is its own still comes after it. (Each upload pushes its protections then its copies: in
			// queue order the copies came in runs of one upload's few, a few KiB to tens of KiB each.)
			uint64_t end = done, bytes = 0;
			for (; end < head; ++end) {
				const Job& next = m_jobs[end % Capacity];
				if (next.call == nullptr) bytes += next.size;
				else if (!next.protection) break;
			}
			const auto protecting = std::chrono::steady_clock::now();
			Protections(done, end, lanes);
			const auto protected_us = since(protecting);
			LiveCounters::Add(LiveCounters::UploadCallUs, protected_us);
			if (SubidaCaminos::On()) SubidaCaminos::Sumar(SubidaCaminos::Prot, 0, protected_us); // (subida-caminos)
			CopyRun(done, end, bytes);
			done = end;
		}
		if (!helper) LiveCounters::Add(LiveCounters::UploadBusyUs, since(start));
		if (SubidaCaminos::On()) SubidaCaminos::Informe(); // (subida-caminos)
		m_done.store(done, std::memory_order_seq_cst);
		if (auto* hook = g_done_hook.load(std::memory_order_relaxed)) hook(done); // (subida-timeline)
		if (m_waiters.load(std::memory_order_seq_cst) != 0) m_done.notify_all();
		return done;
	}

	static void CallJob(const Job& job) { job.call(job.context, reinterpret_cast<uint64_t>(job.destination), job.size); }

	// ---- (raiz9) KYTY_UPLOAD_PROT_THREAD ---------------------------------------------------------------------------
	// m_prot_next: every protection job before it is done, and no protection job from it on has begun. Changed under
	// m_prot_mutex by whichever thread protects (the protection thread, or the worker when it has nothing to copy).
	static constexpr uint64_t PipelineMinBytes = uint64_t {1} << 20u; // (CopyRun's helper threads start there)
	static constexpr uint32_t ProtBatch        = 8;                   // protections per lock hold
	static uint64_t           UsSince(std::chrono::steady_clock::time_point from) {
        return static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - from).count());
	}

	[[nodiscard]] uint64_t OldestInUse() const {
		const uint64_t done = m_done.load(std::memory_order_acquire);
		if (!m_pipeline) return done;
		return std::min(done, m_prot_next.load(std::memory_order_acquire));
	}

	void PublishDone(uint64_t done) {
		m_done.store(done, std::memory_order_seq_cst);
		if (auto* hook = g_done_hook.load(std::memory_order_relaxed)) hook(done); // (subida-timeline)
		if (m_waiters.load(std::memory_order_seq_cst) != 0) m_done.notify_all();
	}

	// The protection jobs from m_prot_next up to `limit` (at most ProtBatch of them), in queue order. A call that is not a
	// protection stops it until the worker ran it (m_done past it). `worker`: the worker's own (timed apart). Returns the
	// new m_prot_next.
	uint64_t AdvanceProtections(uint64_t limit, bool worker) {
		std::unique_lock lock(m_prot_mutex, std::try_to_lock);
		if (!lock.owns_lock()) {
			if (!worker) return m_prot_next.load(std::memory_order_acquire); // (the worker protects: the thread lets it)
			const auto waiting = std::chrono::steady_clock::now();
			lock.lock();
			Raiz::g_up_prot_lock_us.fetch_add(UsSince(waiting), std::memory_order_relaxed);
		}
		uint64_t       next  = m_prot_next.load(std::memory_order_relaxed);
		const uint64_t head  = m_head.load(std::memory_order_acquire);
		const uint64_t until = std::min(limit, head);
		const auto     start = std::chrono::steady_clock::now();
		uint32_t       ran   = 0;
		while (next < until && ran < ProtBatch) {
			const Job& job = m_jobs[next % Capacity];
			if (job.call != nullptr) {
				if (job.protection) {
					if (m_last_call == job.call && m_last_context == job.context && m_last_end == job.guest)
						Raiz::g_up_adjacent.fetch_add(1, std::memory_order_relaxed);
					m_last_call    = job.call;
					m_last_context = job.context;
					m_last_end     = job.guest + job.guest_size;
					CallJob(job);
					++ran;
				} else if (m_done.load(std::memory_order_acquire) <= next) {
					break; // (another call: the worker's, in order; protections after it wait for it)
				}
			}
			++next;
		}
		m_prot_next.store(next, std::memory_order_release);
		if (ran != 0) {
			const uint64_t us = UsSince(start);
			Raiz::g_up_prot_jobs.fetch_add(ran, std::memory_order_relaxed);
			(worker ? Raiz::g_up_prot_us_worker : Raiz::g_up_prot_us_thread).fetch_add(us, std::memory_order_relaxed);
			LiveCounters::Add(LiveCounters::UploadCallUs, us);
		}
		return next;
	}

	// The worker's jobs [done, head) with the protection thread: calls in order (every protection before each done), the
	// copies of each run as soon as their protections are (1 MiB at least, or the run's rest). Publishes m_done as it goes.
	uint64_t ProcessPipelined(uint64_t done, uint64_t head) {
		const auto start = std::chrono::steady_clock::now();
		while (done < head) {
			if (const Job& job = m_jobs[done % Capacity]; job.call != nullptr && !job.protection) {
				while (m_prot_next.load(std::memory_order_acquire) < done) (void)AdvanceProtections(done, true);
				const auto called = std::chrono::steady_clock::now();
				CallJob(job);
				LiveCounters::Add(LiveCounters::UploadCallUs, UsSince(called));
				PublishDone(++done);
				continue;
			}
			uint64_t end = done;
			for (; end < head; ++end) {
				const Job& next = m_jobs[end % Capacity];
				if (next.call != nullptr && !next.protection) break;
			}
			while (done < end) {
				const uint64_t ready = std::min(m_prot_next.load(std::memory_order_acquire), end);
				if (ready <= done) {
					(void)AdvanceProtections(end, true); // (nothing protected ahead: the worker protects)
					continue;
				}
				uint64_t bytes = 0;
				for (uint64_t i = done; i < ready; ++i)
					if (const Job& next = m_jobs[i % Capacity]; next.call == nullptr) bytes += next.size;
				if (ready < end && bytes < PipelineMinBytes) {
					(void)AdvanceProtections(end, true); // (too little to copy as a run yet: protect meanwhile)
					continue;
				}
				const auto copying = std::chrono::steady_clock::now();
				CopyRun(done, ready, bytes);
				if (bytes != 0) {
					Raiz::g_up_copy_us.fetch_add(UsSince(copying), std::memory_order_relaxed);
					Raiz::g_up_copy_runs.fetch_add(1, std::memory_order_relaxed);
					Raiz::g_up_copy_bytes.fetch_add(bytes, std::memory_order_relaxed);
				}
				done = ready;
				PublishDone(done);
			}
		}
		LiveCounters::Add(LiveCounters::UploadBusyUs, UsSince(start));
		return done;
	}

	// The protection thread: the protection jobs as they are pushed, ahead of the worker; between them it spins a little,
	// then sleeps on m_head (Kick wakes it). Stopped at another call, it waits for the worker to run it.
	void ProtRun() {
		LocalPlatform::SetThreadName("Kyty.UploadProt");
		t_worker              = true;
		Raiz::t_upload_thread = true;
		LocalPlatform::PinThreadToCpuList(std::getenv("KYTY_RECORDING_CPUS"));
		for (;;) {
			if (m_stop.load(std::memory_order_seq_cst)) return;
			const uint64_t head = m_head.load(std::memory_order_acquire);
			const uint64_t next = m_prot_next.load(std::memory_order_acquire);
			if (next < head) {
				if (AdvanceProtections(head, false) != next) continue;
				const Job& job = m_jobs[next % Capacity];
				if (job.call != nullptr && !job.protection) {
					// (Stopped at another call: until the worker ran it.)
					m_waiters.fetch_add(1, std::memory_order_seq_cst);
					for (uint64_t d; (d = m_done.load(std::memory_order_seq_cst)) <= next && !m_stop.load(std::memory_order_seq_cst);)
						m_done.wait(d, std::memory_order_seq_cst);
					m_waiters.fetch_sub(1, std::memory_order_relaxed);
				} else {
					_mm_pause(); // (the worker holds the protection lock)
				}
				continue;
			}
			// (A short spin, where the spin gate lets the hand-off workers spin: spin-gate.h.)
			bool      more  = false;
			const int spins = SpinGate::Open(false) ? 2000 : 0;
			for (int spin = 0; spin < spins && !more; ++spin) {
				_mm_pause();
				more = m_head.load(std::memory_order_acquire) != head;
			}
			if (more) continue;
			m_prot_sleeping.store(true, std::memory_order_seq_cst);
			if (m_head.load(std::memory_order_seq_cst) == head && !m_stop.load(std::memory_order_seq_cst))
				m_head.wait(head, std::memory_order_seq_cst);
			m_prot_sleeping.store(false, std::memory_order_relaxed);
		}
	}

	// KYTY_UPLOAD_LANES: the jobs each lane needs at least for a run to be split: the second thread's wake-up (~3-4 us, protwait)
	// plus the waker's FUTEX_WAKE (~2-3 us) against ~3 us a protection; lane 1 runs late by the wake-up, so it needs more.
	static constexpr size_t LaneMinJobs0 = 2;
	static constexpr size_t LaneMinJobs1 = 4;

	// The write protections among jobs [first, last), in queue order (lanes 1), or split by region over two lanes (2, 3 =
	// with the order checks) when no job spans regions and both lanes get LaneMinJobs. (The caller holds m_process.)
	void Protections(uint64_t first, uint64_t last, uint32_t lanes) {
		if (lanes >= 2) {
			m_lane_jobs[0].clear();
			m_lane_jobs[1].clear();
			bool serial = false;
			for (uint64_t i = first; i < last && !serial; ++i) {
				const Job& job = m_jobs[i % Capacity];
				if (job.call == nullptr) continue;
				const uint64_t region = job.guest / LaneRegion;
				if (region != (job.guest + std::max<uint64_t>(job.guest_size, 1) - 1) / LaneRegion) serial = true;
				else m_lane_jobs[region & 1u].push_back(i);
			}
			// (Only while the process's CPUs keep idle ones, the spin gate open: else the second thread waits for a CPU.)
			if (!serial && m_lane_jobs[0].size() >= LaneMinJobs0 && m_lane_jobs[1].size() >= LaneMinJobs1 &&
			    SpinGate::g_open.load(std::memory_order_relaxed)) {
				RunLanes(lanes == 3, first, last);
				return;
			}
		}
		for (uint64_t i = first; i < last; ++i)
			if (const Job& next = m_jobs[i % Capacity]; next.call != nullptr) CallJob(next);
	}

	// Lane 1's jobs to the second thread, lane 0's here, then waits for the second (a short spin: the lanes are about even;
	// then a futex), so the run's copies start after both. (The caller holds m_process: one run in lanes at a time.)
	void RunLanes(bool verify, uint64_t first, uint64_t last) {
		if (!m_lane_thread.joinable()) {
			m_lane_thread = std::thread([this] { LaneRun(); });
			std::printf("Upload lanes: on (KYTY_UPLOAD_LANES=%u: a second upload thread runs the odd 4 MiB regions' write protections; "
			            "it sleeps between runs)\n",
			            verify ? 3u : 2u);
			std::fflush(stdout);
		}
		m_lane_verify.store(verify, std::memory_order_relaxed);
		const uint32_t generation = m_lane_posted.load(std::memory_order_relaxed) + 1;
		m_lane_posted.store(generation, std::memory_order_seq_cst);
		m_lane_posted.notify_one();
		for (const uint64_t i: m_lane_jobs[0]) CallJob(m_jobs[i % Capacity]);
		// (The join, after this lane's own jobs: its wait is the split's cost, upload_lane_join_us.)
		const auto joining = std::chrono::steady_clock::now();
		for (int spin = 0; spin < 2000 && m_lane_finished.load(std::memory_order_acquire) != generation; ++spin) _mm_pause();
		if (m_lane_finished.load(std::memory_order_seq_cst) != generation) {
			LiveCounters::Add(LiveCounters::UploadLaneFutexJoins);
			m_lane_main_waiting.store(true, std::memory_order_seq_cst);
			for (uint32_t finished; (finished = m_lane_finished.load(std::memory_order_seq_cst)) != generation;)
				m_lane_finished.wait(finished, std::memory_order_seq_cst);
			m_lane_main_waiting.store(false, std::memory_order_relaxed);
		}
		LiveCounters::Add(LiveCounters::UploadLaneJoinUs,
		                  static_cast<uint64_t>((std::chrono::steady_clock::now() - joining).count()) / 1000u);
		LiveCounters::Add(LiveCounters::UploadLaneRuns);
		LiveCounters::Add(LiveCounters::UploadLaneJobs, m_lane_jobs[1].size());
		if (verify) LiveCounters::Add(LiveCounters::UploadLaneMismatch, CheckLanes(first, last));
	}

	// The second lane's thread: each posted run's lane-1 jobs in their order, then sleeps again (never spins: a spinning
	// thread in the process makes every protection's TLB flush reach one more CPU, ~0.27 us each).
	void LaneRun() {
		LocalPlatform::SetThreadName("Kyty.Upload2");
		t_worker              = true;
		Raiz::t_upload_thread = true; // (raiz9)
		LocalPlatform::PinThreadToCpuList(std::getenv("KYTY_RECORDING_CPUS"));
		uint32_t seen = 0;
		for (;;) {
			uint32_t posted = 0;
			while ((posted = m_lane_posted.load(std::memory_order_acquire)) == seen) {
				if (m_stop.load(std::memory_order_seq_cst)) return;
				m_lane_posted.wait(seen, std::memory_order_acquire);
			}
			seen = posted;
			// (A post runs and finishes even when stopping: its poster waits for it; the destructor's wake carries no jobs
			// of its own: the worker has stopped by then.)
			const bool verify = m_lane_verify.load(std::memory_order_relaxed);
			if (verify) m_lane_ran.clear();
			for (const uint64_t i: m_lane_jobs[1]) {
				if (verify) m_lane_ran.push_back(i);
				CallJob(m_jobs[i % Capacity]);
			}
			m_lane_finished.store(seen, std::memory_order_seq_cst);
			if (m_lane_main_waiting.load(std::memory_order_seq_cst)) m_lane_finished.notify_one();
			if (m_stop.load(std::memory_order_seq_cst)) return;
		}
	}

	// KYTY_UPLOAD_LANES=3, after both lanes are done: the order rules a split must keep, the violations counted. Each lane holds
	// only its regions (one region never in both: its protections keep their queue order), in queue order; the second thread
	// ran exactly lane 1's jobs, in that order.
	[[nodiscard]] uint64_t CheckLanes(uint64_t first, uint64_t last) const {
		uint64_t mismatches = 0;
		// (Every protection job of the run in one of the lanes, each single-region.)
		size_t protections = 0;
		for (uint64_t i = first; i < last; ++i) {
			const Job& job = m_jobs[i % Capacity];
			if (job.call == nullptr) continue;
			protections++;
			if (job.guest / LaneRegion != (job.guest + std::max<uint64_t>(job.guest_size, 1) - 1) / LaneRegion) mismatches++;
		}
		if (protections != m_lane_jobs[0].size() + m_lane_jobs[1].size()) mismatches++;
		for (uint32_t lane = 0; lane < 2; ++lane) {
			for (size_t k = 0; k < m_lane_jobs[lane].size(); ++k) {
				const Job& job = m_jobs[m_lane_jobs[lane][k] % Capacity];
				if (((job.guest / LaneRegion) & 1u) != lane) mismatches++;
				if (k != 0 && m_lane_jobs[lane][k] <= m_lane_jobs[lane][k - 1]) mismatches++;
			}
		}
		for (const uint64_t a: m_lane_jobs[0])
			for (const uint64_t b: m_lane_jobs[1])
				if (m_jobs[a % Capacity].guest / LaneRegion == m_jobs[b % Capacity].guest / LaneRegion) mismatches++;
		if (m_lane_ran != m_lane_jobs[1]) mismatches++;
		return mismatches;
	}

	// The copies among jobs [first, last) (calls skipped), `bytes` in all. Copies of 1 MiB or more together are
	// shared with helper threads of their own (not the render thread's page comparisons' pool, which would wait
	// behind it), as one job over their bytes: an image the game streams in comes as many copies (its pieces, its
	// small neighbours), and a frame where it brings a new area (~1 GB of textures, every submission waiting for their
	// copies) stalled ~300 ms. (Copied one by one, a walk's slow frames at Boletarian Palace 1-3 waited 25-28 ms for
	// them; as runs, 14 ms.)
	// (tiron8, KYTY_TIRON8=1) A large copy (1 MiB or more, a texture) whose guest pages RAIZ may have made no-access: one
	// window over it (NativeWindowRun: the gate taken once, every no-access region opened READ-ONLY at once - a game write
	// meanwhile still faults and waits at the gate -, the kept GPU bytes put in first, the protections back at the end),
	// the copy made by the eight helper threads while it is open; at most 64 MiB a window. Before, each 256 KiB piece that
	// met such a page took the gate alone for its own window: the eight threads in a row (20261119-204418: 343 MB in
	// 320 ms, 910 stops, ~1 GB/s; the 354 ms frame).
	static constexpr uint64_t Tiron8MinBytes    = uint64_t {1} << 20u;  // a span's least bytes (KYTY_TIRON8_MIN_KB)
	// a window's most: 64 MiB; (tiron12, KYTY_TIRON12=1) 8 MiB. The window holds the protection gate alone while its eight
	// threads copy (64 MiB at 7.8 GB/s: ~8 ms), and every protection change of the render thread waits for it
	// (20261120-020146, the 276.2 ms frame: 11% NativeProtectLock <- ProtectMappedUnlocked, 16% in
	// UpdatePageWatchersForRegion's lock under RegionManager::UpdateGpuProtection). 8 MiB: ~1 ms a wait, the same copies.
	static uint64_t Tiron8WindowBytesNow() {
		static const uint64_t bytes = [] {
			const char* v   = std::getenv("KYTY_TIRON12");
			const bool  set = v == nullptr || v[0] != '0'; // (picos) on by default
			std::printf("[tiron12] ventanas de copia de TIRON8 de %s MiB como maximo%s\n", set ? "8" : "64",
			            set ? " (KYTY_TIRON12=1): esperas del hilo de render al candado de ~1 ms" : "");
			std::fflush(stdout);
			return (set ? uint64_t {8} : uint64_t {64}) << 20u;
		}();
		return bytes;
	}
	static ParallelPages::Pool& CopyPool() {
		static auto* const pool = new ParallelPages::Pool(7, "Kyty.UploadCopy"); // (never destroyed)
		return *pool;
	}
	// (v2) A span: guest-contiguous copies of the run (an image comes as many copies - its pieces, one per guest mapping,
	// most under 1 MiB: 20261120-001423, 657 guard stops in the 564 ms frame and no copy of 1 MiB alone), the copies' bytes
	// at offsets in the span; the last entry its end.
	static void Tiron8Window(void* context) {
		const auto& span  = *static_cast<const std::vector<RunCopy>*>(context);
		const bool  diag  = SubidaCaminos::On(); // (subida-caminos: the threads' copying, apart from the gate)
		const auto  desde = diag ? SubidaCaminos::Ahora() : 0;
		CopyPool().For(span.back().offset, uint64_t {256} << 10u, [](void* at, uint64_t from, uint64_t to) {
			const auto& run = *static_cast<const std::vector<RunCopy>*>(at);
			auto it = std::prev(std::upper_bound(run.begin(), std::prev(run.end()), from,
			                                     [](uint64_t at_byte, const RunCopy& copy) { return at_byte < copy.offset; }));
			for (; from < to; ++it) {
				const auto end  = std::min(to, std::next(it)->offset);
				const auto skip = from - it->offset;
				// (Inside the window every committed page reads; one not committed reads as zeros, as NativeGuardedRead.)
				CerosCopy(it->destination + skip, it->guest + skip, end - from); // (subida-ceros)
				from = end;
			}
		}, const_cast<std::vector<RunCopy>*>(&span));
		if (diag) SubidaCaminos::g_t8_copia_us.fetch_add(SubidaCaminos::Ahora() - desde, std::memory_order_relaxed);
	}
	// The window's copy of guest [guest, + size) (every committed page reads; one not committed reads as zeros).
	static void GuardedPiece(uint8_t* destination, uint64_t guest, uint64_t size) {
		if (const uint64_t rest = Common::GuardedCopy(destination, reinterpret_cast<const uint8_t*>(guest), size); rest != 0)
			std::memset(destination + size - rest, 0, rest);
	}
	// (subida-ceros, KYTY_SUBIDA_CEROS=1) Inside the window (the kept GPU bytes and the offloaded texture bytes are in the
	// pages already): a page never touched - not in RAM and with no contents anywhere (NativeUntouchedPages) - reads as
	// zeros, so zeros are written for it instead of reading it. Reading it made Windows give the process a zeroed page
	// for nothing: 20261204-*, the 145-210 ms frame at every arrival in a map (the 180 MiB 360-layer pool and the textures
	// around it), ~200 000 faults and +360-400 MiB of RAM in that one game step; t8<10%RAM copies at 9 GB/s against 22.
	static void CerosCopy(uint8_t* destination, uint64_t guest, uint64_t size) {
		if (!SubidaCeros::On() || size < SubidaCeros::MinBytes) {
			GuardedPiece(destination, guest, size);
			return;
		}
		constexpr uint64_t Page = 0x1000;
		uint64_t           at   = guest;
		const uint64_t     end  = guest + size;
		while (at < end) {
			const uint64_t page  = at & ~(Page - 1u);
			const uint32_t pages = static_cast<uint32_t>(std::min<uint64_t>(64u, (end - page + Page - 1u) / Page));
			uint64_t       untouched = 0;
			if (!Libs::LibKernel::Memory::NativeUntouchedPages(page, pages, &untouched)) untouched = 0;
			for (uint32_t i = 0; i < pages && at < end;) {
				const bool     zero = ((untouched >> i) & 1u) != 0;
				uint32_t       j    = i + 1;
				while (j < pages && (((untouched >> j) & 1u) != 0) == zero) ++j;
				const uint64_t stop = std::min(end, page + uint64_t {j} * Page);
				if (zero) {
					std::memset(destination + (at - guest), 0, stop - at);
					SubidaCeros::g_zero_bytes.fetch_add(stop - at, std::memory_order_relaxed);
				} else {
					GuardedPiece(destination + (at - guest), at, stop - at);
					SubidaCeros::g_read_bytes.fetch_add(stop - at, std::memory_order_relaxed);
				}
				at = stop;
				i  = j;
			}
		}
	}
	// m_span's copies, through one window over guest [m_span.front().guest, + its bytes).
	void Tiron8Flush() {
		const uint64_t bytes = m_span.back().offset;
		// (subida-caminos) The guest pages' residency before the copy (64 samples), and the window's time by it.
		const bool     diag  = SubidaCaminos::On();
		const double   share = diag ? Libs::LibKernel::Memory::NativeResidentShare(reinterpret_cast<const void*>(m_span.front().guest), bytes, 64)
		                            : -1.0;
		const uint64_t copia = diag ? SubidaCaminos::g_t8_copia_us.load(std::memory_order_relaxed) : 0;
		const auto     start = std::chrono::steady_clock::now();
		Libs::LibKernel::Memory::NativeWindowRun(reinterpret_cast<const void*>(m_span.front().guest), bytes, Tiron8Window, &m_span);
		if (diag) {
			const auto us = static_cast<uint64_t>(
			    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
			SubidaCaminos::Sumar(SubidaCaminos::PorResidencia(share), bytes, us);
			SubidaCaminos::Lenta("t8", m_span.front().guest, bytes, us, share,
			                     SubidaCaminos::g_t8_copia_us.load(std::memory_order_relaxed) - copia);
		}
		Tiron8::g_windows.fetch_add(1, std::memory_order_relaxed);
		Tiron8::g_bytes.fetch_add(bytes, std::memory_order_relaxed);
		Tiron8::g_us.fetch_add(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
		                                                 std::chrono::steady_clock::now() - start)
		                                                 .count()),
		                       std::memory_order_relaxed);
	}
	// The run's copies in guest-contiguous spans of Tiron8MinBytes or more, each through its windows (a copy over 64 MiB in
	// pieces of 64 MiB); m_tiron8_done marks the jobs made. Returns their bytes.
	uint64_t Tiron8Spans(uint64_t first, uint64_t last) {
		static const uint64_t min_bytes = [] {
			const char* v = std::getenv("KYTY_TIRON8_MIN_KB");
			return v != nullptr && v[0] != '\0' ? std::strtoull(v, nullptr, 10) * 1024u : Tiron8MinBytes;
		}();
		m_tiron8_done.assign(last - first, 0);
		uint64_t made = 0;
		const auto eligible = [&](const Job& job) {
			return job.call == nullptr && job.source != nullptr && job.size != 0 &&
			       job.source == reinterpret_cast<const uint8_t*>(job.guest); // (RAIZ: the source is guest memory itself)
		};
		for (uint64_t at = first; at < last;) {
			const Job& head = m_jobs[at % Capacity];
			if (!eligible(head)) {
				++at;
				continue;
			}
			// The span from `at`: the next copies (calls - protections - between them are done already: Protections) that go
			// on where it ends.
			uint64_t end = at + 1, span_end = head.guest + head.size, total = head.size;
			for (; end < last; ++end) {
				const Job& next = m_jobs[end % Capacity];
				if (next.call != nullptr) continue;
				if (!eligible(next) || next.guest != span_end) break;
				span_end = next.guest + next.size;
				total += next.size;
			}
			if (total < min_bytes) {
				at = end;
				continue;
			}
			// Windows of at most 64 MiB, cut at copy boundaries (a copy over 64 MiB: in pieces).
			m_span.clear();
			uint64_t offset = 0;
			const auto flush = [&] {
				if (m_span.empty()) return;
				m_span.push_back({offset, nullptr, nullptr, 0});
				Tiron8Flush();
				m_span.clear();
				offset = 0;
			};
			for (uint64_t k = at; k < end; ++k) {
				const Job& job = m_jobs[k % Capacity];
				if (job.call != nullptr) continue;
				for (uint64_t done = 0; done < job.size;) {
					const uint64_t part = std::min(Tiron8WindowBytesNow(), job.size - done);
					if (offset != 0 && offset + part > Tiron8WindowBytesNow()) flush();
					m_span.push_back({offset, job.destination + done, job.source + done, job.guest + done});
					offset += part;
					done += part;
				}
				m_tiron8_done[k - first] = 1;
				made += job.size;
			}
			flush();
			at = end;
		}
		return made;
	}

	void CopyRun(uint64_t first, uint64_t last, uint64_t bytes) {
		constexpr uint64_t Chunk = uint64_t {256} << 10u;
		if (bytes == 0) return;
		// (tiron8) The large copies first, each in its windows; the rest as before. (Only without the audits' hook, and
		// with RAIZ: there `source` is guest memory itself.)
		if (Tiron8::On() && Raiz::On() && g_copy_hook.load(std::memory_order_relaxed) == nullptr) {
			bytes -= std::min(bytes, Tiron8Spans(first, last));
			Tiron8::Report();
			SubidaCeros::Report();
			if (bytes == 0) return;
		} else {
			m_tiron8_done.clear();
		}
		const auto taken = [&](uint64_t at) { return !m_tiron8_done.empty() && m_tiron8_done[at - first] != 0; };
		const bool     diag  = SubidaCaminos::On(); // (subida-caminos)
		const uint64_t desde = diag ? SubidaCaminos::Ahora() : 0;
		if (bytes < 4 * Chunk) {
			for (uint64_t at = first; at < last; ++at)
				if (const Job& job = m_jobs[at % Capacity]; job.call == nullptr && !taken(at))
					CopyFrom(job.destination, job.source, job.guest, job.size);
			if (diag) SubidaCaminos::Sumar(SubidaCaminos::Directo, bytes, SubidaCaminos::Ahora() - desde);
			return;
		}
		// The run's copies, each at its offset in the run's bytes.
		m_run.clear();
		uint64_t offset = 0;
		for (uint64_t at = first; at < last; ++at) {
			const Job& job = m_jobs[at % Capacity];
			if (job.call != nullptr || taken(at)) continue;
			m_run.push_back({offset, job.destination, job.source, job.guest});
			offset += job.size;
		}
		m_run.push_back({offset, nullptr, nullptr, 0});
		LiveCounters::Add(LiveCounters::UploadSharedRuns);
		CopyPool().For(offset, Chunk, [](void* at, uint64_t from, uint64_t to) {
			const auto& run = *static_cast<const std::vector<RunCopy>*>(at);
			// The copy holding byte `from`, then the ones after it up to `to`.
			auto it = std::prev(std::upper_bound(run.begin(), std::prev(run.end()), from,
			                                     [](uint64_t at_byte, const RunCopy& copy) { return at_byte < copy.offset; }));
			for (; from < to; ++it) {
				const auto end  = std::min(to, std::next(it)->offset);
				const auto skip = from - it->offset;
				CopyFrom(it->destination + skip, it->source != nullptr ? it->source + skip : nullptr, it->guest + skip,
				         end - from);
				from = end;
			}
		}, &m_run);
		if (diag) {
			const uint64_t us = SubidaCaminos::Ahora() - desde;
			SubidaCaminos::Sumar(SubidaCaminos::Pool, offset, us);
			SubidaCaminos::Lenta("pool", m_run.front().guest, offset, us, -1.0, us);
		}
	}

	// The guest's bytes read through its own mapping where it can (Windows): a page of the backing view faults on its
	// first read (~1.2 us: 2.3-3.8 GB/s on one thread, 6-11 GB/s on eight), where most uploaded pages were just
	// written through the guest mapping, which has them (the waits of those 1-3 slow frames: 18 -> 4 ms). A page that
	// mapping cannot read (GPU-written, read-protected) ends that part (GuardedCopy); the rest comes from the backing
	// view, the same bytes (unmapping a range waits for its jobs: the guest mapping is the backing's).
	static void CopyFrom(uint8_t* destination, const uint8_t* backing, uint64_t guest, uint64_t size) {
		// (anuncio2) The audits' hook, around the copy.
		if (auto* const hook = g_copy_hook.load(std::memory_order_relaxed); hook != nullptr) {
			hook(guest, destination, size, false);
			CopyFromGuest(destination, backing, guest, size);
			hook(guest, destination, size, true);
			return;
		}
		CopyFromGuest(destination, backing, guest, size);
	}
	static void CopyFromGuest(uint8_t* destination, const uint8_t* backing, uint64_t guest, uint64_t size) {
		// (des-launcherfog-1108) A null source zero-fills (an unmapped part of a streamed texture pool): restored, the
		// KYTY_UPLOAD_LANES merge (0c88c496) had dropped it, and a shared run read from null + offset ~15 s into play.
		if (backing == nullptr) {
			std::memset(destination, 0, size);
			if (SubidaCaminos::On()) SubidaCaminos::Sumar(SubidaCaminos::Cero, size, 0); // (subida-caminos)
			return;
		}
#if defined(_WIN32)
		if (const auto left = Common::GuardedCopy(destination, reinterpret_cast<const void*>(guest), size); left != 0) {
			LiveCounters::Add(LiveCounters::UploadGuardStops);
			const auto done = size - left;
			// (raiz2, KYTY_RAIZ: no backing view - `backing` is guest memory itself -: the rest through a window over
			// the no-access pages, no guest fault on this thread. Memory::NativeGuardedRead.)
			if (Raiz::On()) {
				const bool     diag  = SubidaCaminos::On(); // (subida-caminos: a piece through the gate alone)
				const uint64_t desde = diag ? SubidaCaminos::Ahora() : 0;
				(void)Libs::LibKernel::Memory::NativeGuardedRead(destination + done, reinterpret_cast<const void*>(guest + done), left);
				if (diag) SubidaCaminos::Sumar(SubidaCaminos::Guarded, left, SubidaCaminos::Ahora() - desde);
				return;
			}
			std::memcpy(destination + done, backing + done, left);
		}
#else
		std::memcpy(destination, backing, size);
#endif
	}

	struct RunCopy {
		uint64_t       offset;
		uint8_t*       destination;
		const uint8_t* source;
		uint64_t       guest;
	};
	std::vector<RunCopy>               m_run; // (the worker's)
	std::vector<uint8_t>               m_tiron8_done; // (tiron8: the run's jobs made in windows)
	std::vector<RunCopy>               m_span;        // (tiron8 v2: a window's copies, Tiron8Spans)
	// KYTY_UPLOAD_LANES: the run's jobs per lane (written under m_process before a post, read by the second thread until it
	// finishes that post), the second thread, its post / finish generations, and whether the poster sleeps on the finish.
	std::vector<uint64_t>              m_lane_jobs[2];
	std::vector<uint64_t>              m_lane_ran; // (=3: the second thread's)
	std::thread                        m_lane_thread;
	alignas(64) std::atomic<uint32_t>  m_lane_posted {0};
	alignas(64) std::atomic<uint32_t>  m_lane_finished {0};
	std::atomic<bool>                  m_lane_main_waiting {false};
	std::atomic<bool>                  m_lane_verify {false};
	std::unique_ptr<Job[]>             m_jobs;
	alignas(64) std::atomic<uint64_t>  m_head {0};
	alignas(64) std::atomic<uint64_t>  m_done {0};
	alignas(64) std::atomic<bool>      m_sleeping {false};
	std::atomic<uint32_t>              m_waiters {0};
	std::atomic<bool>                  m_stop {false};
	std::mutex                         m_process; // held by whichever thread runs jobs (the worker, or Help)
	// (raiz9) KYTY_UPLOAD_PROT_THREAD: whether on, the protection side's progress and lock, its thread and its sleep; the
	// last protection run (under m_prot_mutex: the adjacency count).
	const bool                         m_pipeline;
	alignas(64) std::atomic<uint64_t>  m_prot_next {0};
	std::mutex                         m_prot_mutex;
	alignas(64) std::atomic<bool>      m_prot_sleeping {false};
	std::thread                        m_prot_thread;
	void (*m_last_call)(void*, uint64_t, uint64_t) = nullptr;
	void*                              m_last_context = nullptr;
	uint64_t                           m_last_end     = 0;
	std::thread                        m_thread;
};

[[nodiscard]] inline bool Enabled() {
	return kyty_local_async_upload_mode.load(std::memory_order_relaxed) != 0;
}

// Set by the render thread before its first push; waits stay armed after the switch goes off.
inline std::atomic<bool> g_used {false};

inline Worker& Get() {
	// Never destroyed: threads that still record or submit may outlive static destruction.
	static Worker* const worker = new Worker();
	g_used.store(true, std::memory_order_relaxed);
	return *worker;
}

// Render thread: the sequence a submission recorded now must wait for (0: nothing pending).
[[nodiscard]] inline uint64_t SubmitSequence() {
	return g_used.load(std::memory_order_relaxed) ? Get().Pushed() : 0;
}

// Any thread, with a sequence taken on the render thread.
inline void Wait(uint64_t sequence) {
	if (sequence != 0) Get().Wait(sequence);
}

// Render thread: every recorded copy reaches staging memory before this returns; the jobs the worker is not at made
// here where kyty_local_upload_help says (above). `serve`: the guest commands queued for the GPU thread run meanwhile
// (KYTY_SERVE_IN_WAITS); only from a drain that no command and no submit is inside.
// (raiz9) The "[upload]" line, every 5 s (render thread, from Drain): the protection jobs and who ran them, the worker's
// copies, the render thread's drains that had to wait. Per second (the "[render]" line's fps turns them into per frame).
inline void Report() {
	using Clock = std::chrono::steady_clock;
	static Clock::time_point last  = Clock::now();
	static uint64_t          prev[10] = {};
	const auto               now   = Clock::now();
	if (now - last < std::chrono::seconds(5)) return;
	const double   secs   = std::chrono::duration<double>(now - last).count();
	const uint64_t cur[10] = {Raiz::g_up_prot_jobs.load(),   Raiz::g_up_prot_us_thread.load(), Raiz::g_up_prot_us_worker.load(),
	                          Raiz::g_up_prot_lock_us.load(), Raiz::g_up_adjacent.load(),       Raiz::g_up_copy_runs.load(),
	                          Raiz::g_up_copy_bytes.load(),   Raiz::g_up_copy_us.load(),        Raiz::g_up_waits.load(),
	                          Raiz::g_up_wait_us.load()};
	double d[10];
	for (int i = 0; i < 10; ++i) d[i] = static_cast<double>(cur[i] - prev[i]) / secs;
	std::printf("[upload] (raiz9, %.1f s) protection thread %s: protection jobs %.0f/s (%.0f%% starting where the one before "
	            "ended), run by the protection thread %.1f ms/s + the worker %.1f ms/s (its waits for the protection lock %.1f "
	            "ms/s); worker copies %.0f runs/s %.0f MB/s %.1f ms/s; render thread drains that waited %.0f/s, %.1f ms/s\n",
	            secs, ProtThreadOn() ? "ON" : "off", d[0], d[0] > 0.0 ? 100.0 * d[4] / d[0] : 0.0, d[1] / 1000.0, d[2] / 1000.0,
	            d[3] / 1000.0, d[5], d[6] / 1e6, d[7] / 1000.0, d[8], d[9] / 1000.0);
	std::fflush(stdout);
	for (int i = 0; i < 10; ++i) prev[i] = cur[i];
	last = now;
}

inline void Drain(bool serve = false) {
	if (const auto sequence = SubmitSequence(); sequence != 0) {
		const bool waits = Get().Done() < sequence; // (raiz9: the "[upload]" line's waited drains)
		const auto start = waits ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point {};
		const auto help  = kyty_local_upload_help.load(std::memory_order_relaxed);
		if (help == 1 || (help == 2 && !SpinGate::g_open.load(std::memory_order_relaxed)))
			Get().Help(sequence);
		else
			Get().Wait(sequence, serve);
		if (waits) {
			Raiz::g_up_waits.fetch_add(1, std::memory_order_relaxed);
			Raiz::g_up_wait_us.fetch_add(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
			                                                       std::chrono::steady_clock::now() - start)
			                                                       .count()),
			                             std::memory_order_relaxed);
		}
		Report();
	}
}

// Render thread: every recorded job on guest [vaddr, vaddr + size) is done before this returns.
// (tiron7) Set by BufferCache with KYTY_TIRON7=1: waits for the GPU work reading guest [vaddr, vaddr + size) through an
// imported buffer, and frees those imports.
inline void (*g_import_drain)(uint64_t vaddr, uint64_t size) = nullptr;

inline void DrainRange(uint64_t vaddr, uint64_t size) {
	if (g_used.load(std::memory_order_relaxed)) Wait(Get().PendingOn(vaddr, size));
	if (auto* const drain = g_import_drain; drain != nullptr) drain(vaddr, size); // (tiron7)
}

} // namespace AsyncUpload
