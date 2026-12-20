// The weave's switches, start-up gates, threads, parcels, safepoints and free log (weave.h).
//
// Threads. The reader (Kyty.WeaveRead) and the workers (Kyty.Weave1 on) are plain threads the GPU thread starts at
// queue 0's first draw packet (Start) and joins before the scout stops (StopAll). What they run is the command
// processor's and the executor's (Bodies); this file only hands work between them. None is pinned: on Windows they
// take the process's default CPU set, which leaves out the GPU thread's core while KYTY_RENDER_CORE keeps it; on
// Linux each leaves the GPU thread's CPUs it was born on (AvoidCpuList).
//
// Handing off. Submissions reach the reader through a ring of FeedEntries (PushFeed, under GuestGpu's queue mutex);
// parcels reach the workers through a ring of ParcelSlots slots, numbered by serial. A worker takes serials in
// turn (one ticket each), so each parcel has one worker that may take it. The reader and the workers spin for work
// only while the spin gate is open (spin-gate.h), and block otherwise. The gate stops only the spinning: a worker
// takes its parcel shut or open, since a parcel left is made by the GPU thread, on the frame's path.
//
// A slot: Free, then the reader's (Filling) until published (Cut); a worker takes it (Taken) and finishes it (Done);
// one the GPU thread passes before its worker took it becomes Skipped. The GPU thread passes each parcel
// once (PassParcel); whoever comes last, it or the worker, releases the slot (Releasing, then Free).
//
// Safepoints. Each worker has a gate it marks busy around one draw (DrawScope). A Hold asks every worker to stay
// out of its next draw and waits until none is inside one, so the GPU thread may then change what workers read
// (a pair rebuilt, a map grown). A worker never waits for the GPU thread inside a draw; the GPU thread's wait is
// one draw's at most: it spins briefly, then sleeps until the worker leaves the draw, and a line tells once it has
// lasted a second (a freeze would sit there).

#include "weave.h"

#include "common/assert.h"
#include "graphics/guest_gpu/scout.h"
#include "live-counters.h"
#include "live-switch.h"
#include "local-platform.h"
#include "speculation-ram-gate.h"
#include "spin-gate.h"
#include "weave-parcel.h"
#include "weave-pocos-hilos.h"
#if defined(KYTY_LOCAL_VULKAN_RECORDING)
#include "vulkan-recording.h"
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#if defined(_M_X64) || defined(__x86_64__)
#include <immintrin.h>
#endif

extern "C" {
// 0 until InitializePerformanceSwitches gives it its default (Weave::DefaultMode) or the variable's value: nothing
// before the switches are read, and no program that never reads them (a test), counts the weave on.
volatile std::atomic_uint32_t kyty_local_weave_mode {0};
volatile std::atomic_uint32_t kyty_local_weave_workers {0};
volatile std::atomic_uint32_t kyty_local_weave_calls {128};

// (Read only: the weave stands down while mode 4 runs, and needs the scout.)
extern volatile std::atomic_uint32_t kyty_local_speculate_mode;    // KYTY_SPECULATE
extern volatile std::atomic_uint32_t kyty_local_speculate_threads; // KYTY_SPECULATE_THREADS
extern volatile std::atomic_uint32_t kyty_local_scout_mode;     // KYTY_SCOUT (graphics/guest_gpu/scout.cpp)
#if defined(KYTY_LOCAL_VULKAN_RECORDING)
extern volatile std::atomic_uint32_t kyty_local_vulkan_recording_mode; // KYTY_VULKAN_RECORDING
extern volatile std::atomic_uint32_t kyty_local_table_xpr_mode;        // KYTY_TABLE_XPR
extern volatile std::atomic_uint32_t kyty_local_native_xpr_mode;       // KYTY_NATIVE_XPR
#endif
}

namespace Weave {

std::atomic<bool>   g_active {false};
std::atomic<int64_t>* g_keep_dirty = nullptr;
std::atomic<int64_t>* g_turn_cuts  = nullptr;
std::atomic<int64_t>* g_turn_lists = nullptr;
std::atomic<int64_t>* g_contract   = nullptr;
thread_local Thread t_thread = Thread::None;
Census              g_census;
bool                g_census_on = false; // (KYTY_WEAVE_INFORME, leido en Start antes de los hilos del weave)
uint32_t            g_adapt_calls = 0;   // (KYTY_WEAVE_ADAPT, el tamano pequeno; leido en Start, 0 apagado)
uint32_t            g_wait_max_us = 0;   // (KYTY_WEAVE_WAIT: la espera mas larga al abrir; 0 = WaitBudgetUs, como antes)
namespace {
bool g_wake_one = false; // (KYTY_WEAVE_WAKE_ONE, leido en Start antes de los hilos)
// (weave-pocos-hilos) KYTY_WEAVE_POCOS: la tabla de workers de pocos hilos (Windows: 1 por defecto; 0 la de antes, y
// entonces nada de lo de abajo cambia). Leido en ApplyStartGates.
bool g_pocos_table = false;
// Con pocos hilos (menos de 12 CPUs logicas de rendimiento y la tabla de pocos): los workers con prioridad baja
// (KYTY_WEAVE_PRIORIDAD: sin poner, asi; 0 normal como antes; 1 baja tambien con 12 o mas) y el arbitro
// (KYTY_WEAVE_ARBITRO: sin poner, asi; 0 apagado; 1 tambien con 12 o mas). Decididos en ApplyStartGates.
bool g_low_priority = false;
bool g_arbiter      = false;
// Cada worker con prioridad baja: su handle (LocalPlatform::CurrentThreadHandle, guardado por el antes de su primer
// draw) y las esperas que lo han subido (Hold::Open, Pause).
std::array<std::atomic<uint64_t>, MaxWorkers> g_worker_handles {};
PocosHilos::Boosts<MaxWorkers>                g_boosts;

void SetWorkerPriority(uint32_t worker, bool up) {
	if (const auto handle = g_worker_handles[worker].load(std::memory_order_acquire); handle != 0)
		(void)LocalPlatform::SetThreadPriorityOf(handle,
		                                         up ? LocalPlatform::PriorityHighest : LocalPlatform::PriorityBelowNormal);
}
// Una espera del hilo GPU (u otro que sostiene) a un worker con prioridad baja que esta dentro de un draw: sube mientras
// dura, para que un hilo del juego no lo deje parado a mitad (la espera seria un turno entero del planificador).
void BoostUp(uint32_t worker) {
	if (g_low_priority) g_boosts.Up(worker, SetWorkerPriority);
}
void BoostDown(uint32_t worker) {
	if (g_low_priority) g_boosts.Down(worker, SetWorkerPriority);
}

// Un interruptor de pocos hilos: sin poner o vacio `fallback`; si no, distinto de 0.
[[nodiscard]] bool PocosSwitch(const char* name, bool fallback) {
	const char* text = std::getenv(name);
	return text == nullptr || *text == '\0' ? fallback : std::strtol(text, nullptr, 10) != 0;
}
} // namespace

namespace {

// The spins before a reader or worker with nothing to do blocks (while the spin gate is open).
constexpr uint32_t IdleSpins = 2048;

[[nodiscard]] int64_t NowNs() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch())
	    .count();
}

// A short pause in a spin (x64: PAUSE; elsewhere a yield).
void SpinPause() {
#if defined(_M_X64) || defined(__x86_64__)
	_mm_pause();
#else
	std::this_thread::yield();
#endif
}

// A wait on the GPU thread (a hold's, a pause's) and its report. It spins while it is short, about 50 us by the clock
// (a hold waits one draw at most, usually far less), then sleeps a step at a time, each step the caller's (until
// woken, or a tick passes): the GPU thread runs above the normal priority, and with the core placement off
// (KYTY_RENDER_CORE=off, or KYTY_RENDER_CPUS set) the thread it waits for may be on its CPU, which a spin would keep it
// off. The report: a line once the wait has lasted a second, and again at each doubling, so a wait that never ends (a
// freeze) says so where it is. The clock is read once every 256 pauses and after each sleep, never in a shorter wait.
class Stall {
public:
	static constexpr int64_t SpinNs = 50'000;

	explicit Stall(const char* what) noexcept: m_what(what) {}
	// One step of the wait: a pause, or once the spin is over `sleep()` and the report when one is due.
	template <typename Sleep, typename Line>
	void Step(Sleep&& sleep, Line&& line) {
		if (!m_sleeping) {
			SpinPause();
			if ((++m_spins & 255u) != 0) return;
			if (const auto now = NowNs(); m_start == 0)
				m_start = now;
			else if (now - m_start >= SpinNs)
				m_sleeping = true;
			return;
		}
		sleep();
		if (const auto waited_ms = static_cast<uint64_t>((NowNs() - m_start) / 1'000'000); waited_ms >= m_next_ms) {
			m_next_ms *= 2;
			line(static_cast<uint32_t>(waited_ms), m_what);
			std::fflush(stdout);
		}
	}

private:
	const char* m_what     = nullptr;
	uint32_t    m_spins    = 0;
	bool        m_sleeping = false;
	int64_t     m_start    = 0;
	uint64_t    m_next_ms  = 1000;
};

// A worker's gate: inside a draw (DrawScope), the slot clock as that draw began (HoldsSlot), and the holders asleep
// until it leaves (Hold::Open, SleepOnGate). Each gate's holders sleep on its own mutex and condition variable.
struct alignas(64) Gate {
	std::atomic<uint32_t> busy {0};
	std::atomic<uint64_t> seen {0};
	std::atomic<uint32_t> waiters {0};
};
struct GateSleep {
	std::mutex              mutex;
	std::condition_variable woken;
};

std::array<Gate, MaxWorkers> g_gates;

// Worker `worker`'s gate's sleep, made once and never freed: a holder or a worker may still use one while the game's
// exit runs the static destructors.
[[nodiscard]] GateSleep& GateSleepOf(uint32_t worker) {
	static auto* const sleeps = new std::array<GateSleep, MaxWorkers>();
	return (*sleeps)[worker];
}

// A holder past its spins: asleep until worker `worker` is out of its draw, or a tick has passed (Hold::Open reports
// between). The worker's leaving is a store, then a load (~DrawScope: `busy`, then `waiters`); this is a store, the
// flush, then a load (`waiters`, FlushProcessWriteBuffers, `busy` under the mutex). After the flush either the worker's
// `busy` 0 is visible here, or its look at `waiters` comes after and finds this holder (RenderMutex's asymmetric form,
// renderContext.h). The worker wakes under the same mutex, so no wake falls between that look and the sleep. Where the
// host has no flush a wake can be missed in that one window, and the 1 ms tick bounds it.
void SleepOnGate(uint32_t worker) {
	auto& gate  = g_gates[worker];
	auto& sleep = GateSleepOf(worker);
	gate.waiters.fetch_add(1, std::memory_order_seq_cst);
	const bool flushed = LocalPlatform::FlushProcessWriteBuffers();
	{
		std::unique_lock lock(sleep.mutex);
		(void)sleep.woken.wait_for(lock, std::chrono::milliseconds(flushed ? 100 : 1),
		                           [&] { return gate.busy.load(std::memory_order_seq_cst) == 0; });
	}
	gate.waiters.fetch_sub(1, std::memory_order_seq_cst);
}

// The holders asleep on worker `worker`'s gate woken: it has left its draw, or stays out of the next one.
void WakeHolders(uint32_t worker) {
	auto& sleep = GateSleepOf(worker);
	{ const std::lock_guard lock(sleep.mutex); }
	sleep.woken.notify_all();
}
// Holds open (each thread's outermost Hold counts one): a worker stays out of its next draw while this isn't 0.
std::atomic<uint32_t> g_requested {0};
// Moves at each slot first asked about (HoldsSlot): a draw that began before a slot's stamp may hold that slot.
std::atomic<uint64_t> g_slot_clock {1};
// The image slots retiring (ImageRetiring), each an entry naming the image's id (RetiringId; 0: free), taken lowest
// first below `high`. The id, not the index: a slot erased goes back to the slot vector's free list, whose next insert
// takes it, so a new image may hold the index while the entry of the one before is still here. An entry is written
// before its slot's stamp, so a draw that read the clock after the stamp finds it (seq_cst, as the gates); it goes at
// the next image ask after its slot was let go, by when that slot is erased (the texture cache's EraseRetired runs one
// at a time, and erases a slot let go before it asks about the next).
constexpr uint32_t                                 RetiringEntries = 64;
std::array<std::atomic<uint64_t>, RetiringEntries> g_retiring {};
std::atomic<uint32_t>                              g_retiring_used {0}, g_retiring_high {0};
// The free log's entries written (NoteFreed; FreedClock, FreedHits read it). Resume moves it past a whole log.
std::atomic<uint64_t> g_freed_seq {0};
thread_local uint32_t t_holds       = 0;     // (the calling thread's Holds open, nested)
uint32_t              g_workers     = 0;     // (ApplyStartGates' count)
uint32_t              g_cpus        = 0;     // (ApplyStartGates': logical CPUs on the performance cores)
int                   g_answer      = -1;    // (the GPU thread's: Start's answer, -1 not decided)
bool                  g_told_paused = false; // (Pause's line, once a run)

// What runs once Start made it: never freed (a late PushFeed from a guest thread may still read it after StopAll).
struct Runtime {
	Bodies   bodies;
	uint32_t workers = 0;

	std::unique_ptr<Parcel[]>                   parcels; // ParcelSlots
	std::unique_ptr<std::atomic<bool>[]>        passed;  // each slot's: the GPU thread is done with its parcel
	std::unique_ptr<std::atomic<const void*>[]> freed;   // the free log, FreedEntries (entry i at i % FreedEntries)

	// The feed: written under GuestGpu's queue mutex (tail), read by the reader (head).
	std::array<Feed, FeedEntries> feeds;
	alignas(64) std::atomic<uint64_t> feed_tail {0};
	alignas(64) std::atomic<uint64_t> feed_head {0};

	// The reader's wake: `wakes` moves with each feed, WakeReader, pause, resume and stop; the reader says when it
	// blocks on it (`reader_sleeping`), so a waker makes the system call only then. `parked`: the pause it has stopped
	// for (WaitReader, while `epoch` is odd).
	alignas(64) std::atomic<uint32_t> wakes {0};
	std::atomic<uint32_t> reader_sleeping {0};
	std::atomic<uint32_t> parked {0};

	// The parcels: published so far (the reader's), the next serial a worker takes, and the workers' wake (`signal`
	// moves with each parcel published and the stop; `sleepers` say they block on it).
	alignas(64) std::atomic<uint64_t> published {0};
	alignas(64) std::atomic<uint64_t> take {0};
	std::atomic<uint32_t> signal {0}, sleepers {0};
	// KYTY_WEAVE_WAKE_ONE: each worker's own wake, and the ticket it blocks for (none: UINT64_MAX), so a parcel published
	// wakes only the worker that waits for it, not every sleeper.
	struct alignas(64) WorkerWake {
		std::atomic<uint64_t> ticket {UINT64_MAX};
		std::atomic<uint32_t> wake {0};
	};
	std::array<WorkerWake, MaxWorkers> worker_wakes;
	// Slots released (the reader blocks on it while the slot it needs is not Free; `release_waiter` says so).
	std::atomic<uint32_t> releases {0}, release_waiter {0};

	// Odd while paused (Pause, Resume: the GPU thread's).
	std::atomic<uint32_t> epoch {0};
	std::atomic<bool>     stopping {false};
	bool                  stopped = false; // (the GPU thread's)

	std::thread                         reader;
	std::array<std::thread, MaxWorkers> threads;

	// The slots kept retired (HoldsSlot): kind << 32 | index, its stamp, and an image's retiring entry (NoEntry: a
	// buffer). The entries of the image slots let go at the last ask.
	// EraseRetired may run off the GPU thread (a cache's deferred operation), so under a lock.
	static constexpr uint32_t NoEntry = UINT32_MAX;
	struct Held {
		uint64_t key = 0, stamp = 0;
		uint32_t entry = NoEntry;
	};
	std::mutex            holds_mutex;
	std::vector<Held>     holds;
	std::vector<uint32_t> released;
};

std::atomic<Runtime*> g_runtime {nullptr};

[[nodiscard]] Runtime* Started() noexcept {
	return g_runtime.load(std::memory_order_acquire);
}

[[nodiscard]] bool Paused(const Runtime& r) noexcept {
	return (r.epoch.load(std::memory_order_seq_cst) & 1u) != 0;
}

[[nodiscard]] uint32_t SlotIndex(const Runtime& r, const Parcel& parcel) noexcept {
	return static_cast<uint32_t>(&parcel - r.parcels.get());
}

// Every thread of the weave woken from its block (a pause, the stop).
void WakeAll(Runtime& r) {
	r.wakes.fetch_add(1, std::memory_order_seq_cst);
	r.wakes.notify_all();
	r.signal.fetch_add(1, std::memory_order_seq_cst);
	r.signal.notify_all();
	for (auto& worker: r.worker_wakes) { // (KYTY_WEAVE_WAKE_ONE's own wakes too)
		worker.wake.fetch_add(1, std::memory_order_seq_cst);
		worker.wake.notify_all();
	}
	r.releases.fetch_add(1, std::memory_order_seq_cst);
	r.releases.notify_all();
}

// Slot `index` released by the thread that moved it to Releasing: what its parcel holds, then the slot Free, and a
// reader that waits for it told.
void ReleaseSlot(Runtime& r, uint32_t index) {
	auto& parcel = r.parcels[index];
	r.bodies.release(parcel);
	parcel.state.store(Parcel::Free, std::memory_order_seq_cst);
	r.releases.fetch_add(1, std::memory_order_seq_cst);
	if (r.release_waiter.load(std::memory_order_seq_cst) != 0) r.releases.notify_all();
}

// The GPU thread done with slot `index`'s parcel: its worker stops at its next draw; a parcel no worker took is
// Skipped and released now, as is a Done one; a Taken one its worker releases as it stops (it reads `passed` after
// its Done, and this reads the state after `passed`: one of the two sees the other's store). A Free or Filling slot
// holds nothing published and is left alone.
void PassSlot(Runtime& r, uint32_t index) {
	auto&    parcel = r.parcels[index];
	uint32_t state  = parcel.state.load(std::memory_order_seq_cst);
	if (state == Parcel::Free || state == Parcel::Filling) return;
	r.passed[index].store(true, std::memory_order_seq_cst);
	parcel.dropped.store(true, std::memory_order_seq_cst);
	state = parcel.state.load(std::memory_order_seq_cst);
	if (state == Parcel::Cut && parcel.state.compare_exchange_strong(state, Parcel::Skipped, std::memory_order_acq_rel))
		state = Parcel::Skipped;
	if ((state == Parcel::Skipped || state == Parcel::Done) &&
	    parcel.state.compare_exchange_strong(state, Parcel::Releasing, std::memory_order_acq_rel))
		ReleaseSlot(r, index);
}

// An image's id as a retiring entry holds it: generation << 32 | index, plus 1 (never 0, a free entry's).
[[nodiscard]] constexpr uint64_t RetiringId(uint32_t index, uint32_t generation) noexcept {
	return ((uint64_t {generation} << 32u) | index) + 1;
}

// An image slot's retiring entry taken (HoldsSlot, before its stamp), and given back once its slot is erased;
// Runtime::NoEntry while every entry is taken.
[[nodiscard]] uint32_t Retire(uint64_t id) noexcept {
	for (uint32_t entry = 0; entry < RetiringEntries; ++entry)
		if (g_retiring[entry].load(std::memory_order_relaxed) == 0) {
			g_retiring_used.fetch_add(1, std::memory_order_seq_cst);
			g_retiring[entry].store(id, std::memory_order_seq_cst);
			if (entry >= g_retiring_high.load(std::memory_order_relaxed))
				g_retiring_high.store(entry + 1, std::memory_order_seq_cst);
			return entry;
		}
	return Runtime::NoEntry;
}
void Unretire(uint32_t entry) noexcept {
	g_retiring[entry].store(0, std::memory_order_release);
	auto high = g_retiring_high.load(std::memory_order_relaxed);
	while (high != 0 && g_retiring[high - 1].load(std::memory_order_relaxed) == 0)
		--high;
	g_retiring_high.store(high, std::memory_order_release);
	g_retiring_used.fetch_sub(1, std::memory_order_release);
}

// The slots kept retired let go: no worker is inside a draw (paused, stopped).
void ForgetSlotHolds(Runtime& r) {
	std::lock_guard lock(r.holds_mutex);
	for (const auto& held: r.holds)
		if (held.entry != Runtime::NoEntry) Unretire(held.entry);
	for (const auto entry: r.released)
		Unretire(entry);
	r.holds.clear();
	r.released.clear();
}

// A thread the GPU thread made is on its CPUs (Linux: a new thread takes its creator's, one CPU while
// KYTY_RENDER_CORE keeps a core, else KYTY_RENDER_CPUS): moved to the process's other CPUs, as mode 4's workers and
// the helpers are (AvoidCpuList). Windows gives a new thread the process's CPUs, and its default CPU set leaves the
// kept core out: nothing to do.
void LeaveRenderCpus() {
#if defined(__linux__)
	LocalPlatform::AvoidCpuList(std::getenv("KYTY_RENDER_CPUS"));
#endif
}

// A worker, holding serial `ticket`: until that parcel is published (false: the stop).
[[nodiscard]] bool WaitPublished(Runtime& r, uint64_t ticket, uint32_t worker) {
	for (uint32_t spin = 0; r.published.load(std::memory_order_acquire) <= ticket;) {
		if (r.stopping.load(std::memory_order_acquire)) return false;
		if (spin < IdleSpins && SpinGate::Open(false)) {
			++spin;
			SpinPause();
			continue;
		}
		if (g_wake_one) {
			// KYTY_WEAVE_WAKE_ONE: blocked on its own wake, its ticket posted. Its wake read first, then the ticket stored,
			// then `published` loaded (all seq_cst); PublishParcel stores `published`, then loads the ticket: one of the two
			// sees the other's store, and a bump after the ticket's store is after the wake's read here.
			auto&      own  = r.worker_wakes[worker];
			const auto seen = own.wake.load(std::memory_order_seq_cst);
			own.ticket.store(ticket, std::memory_order_seq_cst);
			if (r.published.load(std::memory_order_seq_cst) <= ticket && !r.stopping.load(std::memory_order_seq_cst))
				own.wake.wait(seen, std::memory_order_seq_cst);
			own.ticket.store(UINT64_MAX, std::memory_order_seq_cst);
			spin = 0;
			continue;
		}
		r.sleepers.fetch_add(1, std::memory_order_seq_cst);
		const auto signal = r.signal.load(std::memory_order_seq_cst);
		if (r.published.load(std::memory_order_seq_cst) <= ticket && !r.stopping.load(std::memory_order_seq_cst))
			r.signal.wait(signal, std::memory_order_seq_cst);
		r.sleepers.fetch_sub(1, std::memory_order_seq_cst);
		spin = 0;
	}
	return true;
}

void ReaderMain(Runtime& r) {
	LocalPlatform::SetThreadName("Kyty.WeaveRead");
	t_thread = Thread::Reader;
	LeaveRenderCpus();
	r.bodies.read();
}

// Worker `worker` (Kyty.Weave<worker + 1>): the parcels in serial order, one ticket at a time.
void WorkerMain(Runtime& r, uint32_t worker) {
	char name[16];
	std::snprintf(name, sizeof(name), "Kyty.Weave%u", worker + 1);
	LocalPlatform::SetThreadName(name);
	t_thread = Thread::Worker;
	LeaveRenderCpus();
	// (weave-pocos-hilos) Con pocos hilos, prioridad baja: cede la CPU a los hilos del juego. Antes de su primer draw, y
	// su handle despues: una espera que lo sube (BoostUp) solo llega con el ya bajado.
	if (g_low_priority) {
		const auto handle = LocalPlatform::CurrentThreadHandle();
		(void)LocalPlatform::SetThreadPriorityOf(handle, LocalPlatform::PriorityBelowNormal);
		g_worker_handles[worker].store(handle, std::memory_order_release);
	}
	for (;;) {
		const uint64_t ticket = r.take.fetch_add(1, std::memory_order_relaxed);
		if (!WaitPublished(r, ticket, worker)) return;
		const auto index  = static_cast<uint32_t>(ticket % ParcelSlots);
		auto&      parcel = r.parcels[index];
		// (Passed and its slot made over to a later parcel while this worker was away: that one is its own worker's.)
		if (parcel.state.load(std::memory_order_acquire) != Parcel::Cut || parcel.serial != ticket) continue;
		// (Before the take, so a GPU thread that sees it Taken sees them: its wait reads the worker's pace.)
		parcel.progress.store(0, std::memory_order_relaxed);
		parcel.taken_ns.store(NowNs(), std::memory_order_relaxed);
		uint32_t expected = Parcel::Cut;
		if (!parcel.state.compare_exchange_strong(expected, Parcel::Taken, std::memory_order_acq_rel)) continue;
		// Made while the spin gate is shut too: the gate stops the spinning (WaitPublished blocks), and a parcel left
		// would be the GPU thread's to make, on the frame's path. Counted, so a window shows the gate shut.
		if (!SpinGate::Open(false)) LiveCounters::Add(LiveCounters::WeaveParcelsGateSkipped);
		// (KYTY_WEAVE_INFORME: su tiempo y si acabo o el hilo de GPU paso antes; solo cuenta.)
		const int64_t made_from = g_census_on ? NowNs() : 0;
		r.bodies.make(worker, parcel);
		if (g_census_on) {
			g_census.worker_ns.fetch_add(static_cast<uint64_t>(std::max<int64_t>(NowNs() - made_from, 0)),
			                             std::memory_order_relaxed);
			(parcel.dropped.load(std::memory_order_relaxed) ? g_census.worker_dropped : g_census.worker_done)
			    .fetch_add(1, std::memory_order_relaxed);
		}
		parcel.state.store(Parcel::Done, std::memory_order_seq_cst);
		if (r.passed[index].load(std::memory_order_seq_cst)) {
			expected = Parcel::Done;
			if (parcel.state.compare_exchange_strong(expected, Parcel::Releasing, std::memory_order_acq_rel))
				ReleaseSlot(r, index);
		}
	}
}

// The GPU thread's core as the start line names it, from the switches KeepRenderCoreAlone read (the CPU it kept is
// in the Performance switches line).
[[nodiscard]] std::string CoreText() {
	if (const char* core = std::getenv("KYTY_RENDER_CORE"); core != nullptr && *core != '\0')
		return std::string("KYTY_RENDER_CORE=") + core;
	if (const char* cpus = std::getenv("KYTY_RENDER_CPUS"); cpus != nullptr && *cpus != '\0')
		return std::string("placed by KYTY_RENDER_CPUS=") + cpus;
	if (const char* fallback = RenderCoreFallback(); fallback != nullptr)
		return std::string("KYTY_RENDER_CORE=") + fallback;
	return "not kept";
}

// The weave's threads stopped and joined (a worker stops at its next draw: every parcel is dropped), every slot that
// holds anything released, every retired slot let go, and Active() false. The GPU thread's, once.
void Shut(Runtime& r) {
	r.stopped = true;
	r.stopping.store(true, std::memory_order_seq_cst);
	for (uint32_t index = 0; index < ParcelSlots; ++index)
		r.parcels[index].dropped.store(true, std::memory_order_seq_cst);
	WakeAll(r);
	if (r.reader.joinable()) r.reader.join();
	for (auto& thread: r.threads)
		if (thread.joinable()) thread.join();
	// (No thread of the weave runs now.)
	for (uint32_t index = 0; index < ParcelSlots; ++index)
		if (r.parcels[index].state.load(std::memory_order_acquire) != Parcel::Free) ReleaseSlot(r, index);
	ForgetSlotHolds(r);
	g_active.store(false, std::memory_order_seq_cst);
	SpinGate::Quiet(SpinGate::QuietWeave, false);
#if defined(KYTY_LOCAL_VULKAN_RECORDING)
	LocalVulkanRecording::SetSecondaryWeave(false); // (the passes' secondary contents with Active())
#endif
}

void StandDown(const char* line) {
	kyty_local_weave_mode.store(0, std::memory_order_relaxed);
	g_workers = 0;
	std::printf("%s This run stays in mode 0.\n", line);
	std::fflush(stdout);
}

// The logical CPUs on the performance cores the process may run on (where the classes are not known, every core
// counts), counted before any core is kept.
uint32_t PerformanceCpus() {
	uint32_t cores = 0, performance = 0, logical = 0;
	LocalPlatform::CoreCounts(cores, performance, logical);
	return performance != 0 ? performance : logical != 0 ? logical : std::thread::hardware_concurrency();
}

// The workers the performance cores spare after the GPU thread's core, the recording and upload workers, the reader and
// the game's threads: their logical CPUs less 8, at most 8 (8 on a 16-thread CPU, 4 on a 6-core with SMT). Under 2 the
// weave stands down. (weave-pocos-hilos) With the few-threads table (Windows, KYTY_WEAVE_POCOS unset or 1): 10-11 -> 3,
// 8-9 -> 2, under 8 -> 0 (weave-pocos-hilos.h; workers then at a low priority and the arbiter on).
[[nodiscard]] bool PocosTable() {
#if defined(_WIN32)
	return PocosSwitch("KYTY_WEAVE_POCOS", true);
#else
	return false; // (Linux: the table of before; nothing of the few-threads work was measured there)
#endif
}
uint32_t AutoWorkers(uint32_t cpus) {
	return PocosHilos::AutoWorkers(cpus, PocosTable(), MaxWorkers);
}
[[nodiscard]] uint32_t AutoMinimum() {
	return PocosTable() ? 1u : 2u;
}

} // namespace

// --- Start-up ---

// The start gates, in ApplyStartGates' order (keep the two in step: Predicted reads the environment where the switches
// are not read yet; ApplyStartGates reads them, says why it stands down and acts).
bool Predicted() {
	const auto value = [](const char* name, uint32_t fallback) -> uint64_t {
		const char* text = std::getenv(name);
		return text != nullptr && *text != '\0' ? std::strtoull(text, nullptr, 10) : fallback;
	};
	const auto now = [](const volatile std::atomic_uint32_t& value) { return value.load(std::memory_order_relaxed); };
	if (value("KYTY_WEAVE", DefaultMode) == 0) return false;
#if !defined(KYTY_LOCAL_VULKAN_RECORDING)
	return false;
#else
	// (Mode 4 asked: the weave stands down, unless mode 4 stands down itself, for memory or for the CPUs its threads need,
	// as InitializePerformanceSwitches decides.)
	if (value("KYTY_SPECULATE", now(kyty_local_speculate_mode)) != 0) {
		const char* named   = std::getenv("KYTY_SPECULATE_CPUS");
		const auto  cpus    = LocalPlatform::PerformanceLogicalCpus();
		const auto  threads = value("KYTY_SPECULATE_THREADS", now(kyty_local_speculate_threads));
		const bool  few     = (named == nullptr || *named == '\0') && cpus != 0 && cpus < 3u + threads + 2u;
		if (!SpeculationRamGate::StandsDown() && !few) return false;
	}
	if (value("KYTY_WEAVE_WORKERS", now(kyty_local_weave_workers)) == 0 && AutoWorkers(PerformanceCpus()) < AutoMinimum())
		return false;
	return value("KYTY_SCOUT", now(kyty_local_scout_mode)) != 0 &&
	       value("KYTY_VULKAN_RECORDING", now(kyty_local_vulkan_recording_mode)) != 0 &&
	       value("KYTY_TABLE_XPR", now(kyty_local_table_xpr_mode)) != 0 &&
	       value("KYTY_NATIVE_XPR", now(kyty_local_native_xpr_mode)) != 0;
#endif
}

void ApplyStartGates() {
	if (kyty_local_weave_mode.load(std::memory_order_relaxed) == 0) return;
#if !defined(KYTY_LOCAL_VULKAN_RECORDING)
	// (Non-x86-64 builds, and the test targets that compile the emulator's sources without it.)
	StandDown("Weave: needs the Vulkan recording (this build has none).");
#else
	// One parallel path at a time: mode 4 wins, as the weave may not write its switch.
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0) {
		StandDown("Weave: stands down: KYTY_SPECULATE=4 is on (one parallel path at a time).");
		return;
	}
	// The worker count reads the CPUs, and UploadCpuFallback, with KYTY_WEAVE_WORKERS set too.
	g_cpus = PerformanceCpus();
	// The workers: KYTY_WEAVE_WORKERS, or AutoWorkers; a count set lifts the check.
	uint32_t workers = kyty_local_weave_workers.load(std::memory_order_relaxed);
	g_pocos_table    = PocosTable();
	if (workers == 0) {
		workers = AutoWorkers(g_cpus);
		if (workers < AutoMinimum()) {
			kyty_local_weave_mode.store(0, std::memory_order_relaxed);
			std::printf(
			    "Weave: stands down: %u logical CPUs on the performance cores, under the %u it needs "
			    "(KYTY_WEAVE_WORKERS lifts the check). This run stays in mode 0.\n",
			    g_cpus, g_pocos_table ? 8u : 10u);
			std::fflush(stdout);
			return;
		}
	}
	// (weave-pocos-hilos) Con pocos hilos: workers con prioridad baja y el arbitro, salvo que se pida otra cosa.
	const bool pocos = PocosHilos::Pocos(g_cpus, g_pocos_table);
	g_low_priority   = PocosSwitch("KYTY_WEAVE_PRIORIDAD", pocos);
	g_arbiter        = PocosSwitch("KYTY_WEAVE_ARBITRO", pocos);
	// The workers' draws are the scout's write ring's to check, and the table path's to make.
	if (kyty_local_scout_mode.load(std::memory_order_relaxed) == 0) {
		StandDown("Weave: needs the scout (KYTY_SCOUT=0).");
		return;
	}
	if (kyty_local_vulkan_recording_mode.load(std::memory_order_relaxed) == 0 ||
	    kyty_local_table_xpr_mode.load(std::memory_order_relaxed) == 0 ||
	    kyty_local_native_xpr_mode.load(std::memory_order_relaxed) == 0) {
		StandDown("Weave: needs KYTY_VULKAN_RECORDING, KYTY_TABLE_XPR and KYTY_NATIVE_XPR.");
		return;
	}
	g_workers = std::min(workers, MaxWorkers);
#endif
}

// While the weave runs, an unset KYTY_RENDER_CORE means auto: the GPU thread on a core of its own and every other
// thread of the process kept off it (KeepRenderCoreAlone; KYTY_RENDER_CPUS set, the thread is placed and nothing is
// chosen). Without the weave nothing changes.
const char* RenderCoreFallback() noexcept {
	return Enabled() ? "auto" : nullptr;
}

uint32_t Workers() noexcept {
	return Enabled() ? g_workers : 0;
}

bool ArbiterOn() noexcept {
	return Enabled() && g_arbiter;
}

bool LowPriorityWorkers() noexcept {
	return Enabled() && g_low_priority;
}

// While the weave runs on UploadCpuMinCpus or more logical CPUs of the performance class (weave.h), an unset
// KYTY_LINUX_UPLOAD_CPU keeps the upload worker alone on a CPU (async-upload.h). Without the weave the worker seldom
// waits for a CPU.
bool UploadCpuFallback() noexcept {
	return Enabled() && g_cpus >= UploadCpuMinCpus;
}

bool Start(const Bodies& bodies) {
	if (g_answer >= 0) return g_answer != 0;
	if (!Enabled()) return false;
	// (Not decided while mode 4 runs: a run started in mode 0 may come back to it.)
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0) return false;
	const auto decide = [](bool started) {
		g_answer = started ? 1 : 0;
		if (!started) kyty_local_weave_mode.store(0, std::memory_order_relaxed);
		return started;
	};
	if (!Libs::Graphics::Scout::Running()) {
		std::printf("Weave: needs the scout (not running at queue 0's first draw); the weave stays off.\n");
		std::fflush(stdout);
		return decide(false);
	}
	if (bodies.read == nullptr || bodies.make == nullptr || bodies.release == nullptr || g_workers == 0)
		return decide(false);
	// (KYTY_WEAVE_KEEP_DIRTY: made here, before the threads that read it, so a `set` reaches it from the start.)
	g_keep_dirty = &LiveSwitch::FindBase("weave_keep_dirty");
	g_turn_cuts  = &LiveSwitch::FindBase("weave_turn_cuts"); // (KYTY_WEAVE_TURN_CUTS: the same)
	g_turn_lists = &LiveSwitch::FindBase("weave_turn_lists"); // (KYTY_WEAVE_TURN_LISTS: the same)
	g_contract   = &LiveSwitch::FindBase("weave_contract");   // (KYTY_WEAVE_CONTRACT: the same)
	// (KYTY_WEAVE_INFORME: 0 lo apaga; cualquier otro valor, o sin poner, lo deja encendido. Antes de los hilos.)
	if (const char* informe = std::getenv("KYTY_WEAVE_INFORME"); informe != nullptr && *informe != '\0')
		g_census_on = std::strtol(informe, nullptr, 10) != 0;
	else
		g_census_on = true;
	// (KYTY_WEAVE_WAKE_ONE: 1 por defecto; 0 despierta a todos los workers en cada parcela, como antes.)
	{
		const char* one = std::getenv("KYTY_WEAVE_WAKE_ONE");
		g_wake_one      = one == nullptr || *one == '\0' || std::strtol(one, nullptr, 10) != 0;
	}
	// (KYTY_WEAVE_WAIT: 1 por defecto = hasta 50 us; 0 = WaitBudgetUs (20), como antes; 21-200 = ese tope en us.)
	{
		long asked = 1;
		if (const char* wait = std::getenv("KYTY_WEAVE_WAIT"); wait != nullptr && *wait != '\0')
			asked = std::strtol(wait, nullptr, 10);
		g_wait_max_us = asked == 1 ? 50u : asked > static_cast<long>(WaitBudgetUs) && asked <= 200 ? static_cast<uint32_t>(asked) : 0u;
	}
	// (KYTY_WEAVE_ADAPT: sin poner o 0 apagado, como antes; 1, KYTY_WEAVE_CALLS / 2; 16-1024, ese tamano. Por debajo del
	// tamano de siempre, o no hace nada. Apagado por defecto: el modelo con los ritmos del log 20261220-192647 gana con
	// un coste de abrir parcela de ~5 us y pierde desde ~10 us; la linea [weave] ritmo mide ese coste.)
	{
		const uint32_t calls = kyty_local_weave_calls.load(std::memory_order_relaxed);
		long           asked = 0;
		if (const char* adapt = std::getenv("KYTY_WEAVE_ADAPT"); adapt != nullptr && *adapt != '\0')
			asked = std::strtol(adapt, nullptr, 10);
		uint32_t small = asked == 1 ? calls / 2u : asked >= 16 && asked <= 1024 ? static_cast<uint32_t>(asked) : 0u;
		if (small != 0) small = std::max(small, ShortestParcel);
		g_adapt_calls = small != 0 && small < calls ? small : 0u;
	}
	auto* r    = new Runtime;
	r->bodies  = bodies;
	r->workers = g_workers;
	r->parcels = std::make_unique<Parcel[]>(ParcelSlots);
	r->passed  = std::make_unique<std::atomic<bool>[]>(ParcelSlots);
	r->freed   = std::make_unique<std::atomic<const void*>[]>(FreedEntries);
	// (Each slot's result, its vectors kept allocated from parcel to parcel.)
	for (uint32_t i = 0; i < ParcelSlots; ++i)
		r->parcels[i].result = std::make_shared<Result>();
	g_runtime.store(r, std::memory_order_release);
	g_active.store(true, std::memory_order_seq_cst);
	// (While Active(), nothing spins beside the shader prefetch: spin-gate.h's Quiet. Pause and Shut clear it.)
	SpinGate::Quiet(SpinGate::QuietWeave, true);
#if defined(KYTY_LOCAL_VULKAN_RECORDING)
	LocalVulkanRecording::SetSecondaryWeave(true); // (the passes' secondary contents with Active())
#endif
	try {
		r->reader = std::thread([r] { ReaderMain(*r); });
		for (uint32_t worker = 0; worker < r->workers; ++worker)
			r->threads[worker] = std::thread([r, worker] { WorkerMain(*r, worker); });
	} catch (const std::system_error& error) {
		Shut(*r);
		std::printf("Weave: its threads could not start (%s); the weave stays off.\n", error.what());
		std::fflush(stdout);
		return decide(false);
	}
	std::printf("Weave: on (KYTY_WEAVE=1): %u workers, %u calls a parcel, the GPU thread's core %s\n", r->workers,
	            kyty_local_weave_calls.load(std::memory_order_relaxed), CoreText().c_str());
	std::printf("Weave: pocos hilos: %u CPUs logicas de rendimiento, tabla %s (KYTY_WEAVE_POCOS), workers con prioridad %s "
	            "(KYTY_WEAVE_PRIORIDAD; en los safepoints y pausas suben mientras se les espera), arbitro %s "
	            "(KYTY_WEAVE_ARBITRO: mide en la partida con y sin weave y lo apaga si no gana)\n",
	            g_cpus, g_pocos_table ? "de pocos hilos (10-11: 3, 8-9: 2, <8: 0; 12 o mas como antes)" : "de antes",
	            g_low_priority ? "baja" : "normal", g_arbiter ? "encendido" : "apagado");
	std::printf("Weave: KYTY_WEAVE_ADAPT=%u (parcelas de %u llamadas con el hilo de GPU cerca del lector; 0 apagado), "
	            "KYTY_WEAVE_WAIT=%u us (0 = %u us, como antes), KYTY_WEAVE_WAKE_ONE=%d, KYTY_WEAVE_INFORME=%d\n",
	            g_adapt_calls != 0 ? 1u : 0u, g_adapt_calls, g_wait_max_us, WaitBudgetUs, g_wake_one ? 1 : 0,
	            g_census_on ? 1 : 0);
	std::fflush(stdout);
	return decide(true);
}

void StartFailed() noexcept {
	kyty_local_weave_mode.store(0, std::memory_order_relaxed);
	g_workers = 0;
	LocalPlatform::ReleaseRenderCore();
	LiveSwitch::FollowWeave(); // (the base's switches 0 again for the run in mode 0)
}

bool Stopping() noexcept {
	const auto* r = Started();
	return r == nullptr || r->stopping.load(std::memory_order_relaxed);
}

// --- Pause, resume, stop ---

void Pause() {
	auto* r = Started();
	if (r == nullptr || r->stopped || Paused(*r)) return;
	// (Mode 4's pause says so once; the arbiter's windows, weave-pocos-hilos, have their own [weave] arbitro lines.)
	if (!g_told_paused && kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0) {
		g_told_paused = true;
		std::printf("Weave: paused while KYTY_SPECULATE=4.\n");
		std::fflush(stdout);
	}
	// From here the reader cuts nothing (BeginParcel, PublishParcel) and is given no feed (PeekFeed), so it reaches
	// WaitReader and stays there; each parcel is passed, so a worker stops at its next draw and releases it.
	const uint32_t epoch = r->epoch.fetch_add(1, std::memory_order_seq_cst) + 1;
	WakeAll(*r);
	Stall stall("pausing");
	bool  boosted = false; // (weave-pocos-hilos: los workers con prioridad baja, subidos mientras se espera)
	for (;;) {
		const bool parked = r->parked.load(std::memory_order_seq_cst) == epoch;
		bool       busy   = false;
		// (Scanned after `parked` was read: a parcel the reader published before it parked is seen here.)
		for (uint32_t index = 0; index < ParcelSlots; ++index) {
			PassSlot(*r, index);
			const auto state = r->parcels[index].state.load(std::memory_order_acquire);
			busy |= state == Parcel::Cut || state == Parcel::Taken || state == Parcel::Releasing;
		}
		if (parked && !busy) break;
		// (Once a run, at a live change: a millisecond's sleep at a time, no wake.)
		stall.Step(
		    [&] {
			    if (!boosted && g_low_priority) {
				    boosted = true;
				    for (uint32_t worker = 0; worker < r->workers; ++worker)
					    BoostUp(worker);
			    }
			    std::this_thread::sleep_for(std::chrono::milliseconds(1));
		    },
		           [&](uint32_t waited_ms, const char* what) {
			           std::printf("Weave: the GPU thread has waited %u ms %s (the reader %s)\n", waited_ms, what,
			                       parked ? "stopped" : "still reading");
		           });
	}
	if (boosted)
		for (uint32_t worker = 0; worker < r->workers; ++worker)
			BoostDown(worker);
	// The submissions fed before the pause go unread: the reader finds a gap after Resume and asks for the GPU
	// thread's registers (no submission is fed while paused, PushFeed).
	r->feed_head.store(r->feed_tail.load(std::memory_order_acquire), std::memory_order_release);
	ForgetSlotHolds(*r);
	g_active.store(false, std::memory_order_seq_cst);
	SpinGate::Quiet(SpinGate::QuietWeave, false);
#if defined(KYTY_LOCAL_VULKAN_RECORDING)
	LocalVulkanRecording::SetSecondaryWeave(false); // (the passes' secondary contents with Active())
#endif
}

void Resume() {
	auto* r = Started();
	if (r == nullptr || r->stopped || !Paused(*r)) return;
	// The frees made while paused went unlogged: every clock read before reads as the log turned over (FreedHits 2).
	g_freed_seq.store(g_freed_seq.load(std::memory_order_relaxed) + FreedEntries + 1, std::memory_order_release);
	g_active.store(true, std::memory_order_seq_cst);
	SpinGate::Quiet(SpinGate::QuietWeave, true);
#if defined(KYTY_LOCAL_VULKAN_RECORDING)
	LocalVulkanRecording::SetSecondaryWeave(true); // (the passes' secondary contents with Active())
#endif
	r->epoch.fetch_add(1, std::memory_order_seq_cst);
	WakeReader();
}

void StopAll() {
	if (auto* r = Started(); r != nullptr && !r->stopped) Shut(*r);
}

// --- Safepoints ---

void Hold::Open() noexcept {
	EXIT_IF(t_thread != Thread::None);
	m_open = true;
	if (t_holds++ != 0) return;
	g_requested.fetch_add(1, std::memory_order_seq_cst);
	// (Each worker either is inside a draw, which it ends without waiting for this thread, or sees the request
	// before its next one and stays out: both sides store, then load the other's, seq_cst. Past the spins the wait
	// sleeps on the worker's gate, SleepOnGate.)
	// (KYTY_WEAVE_INFORME: el reloj solo se lee si algun worker estaba dentro de un draw, la espera de verdad.)
	int64_t waited_from = 0;
	for (uint32_t worker = 0; worker < MaxWorkers; ++worker) {
		Stall stall("at a safepoint");
		bool  boosted = false; // (weave-pocos-hilos: un worker con prioridad baja, subido mientras se le espera dormido)
		while (g_gates[worker].busy.load(std::memory_order_seq_cst) != 0) {
			if (g_census_on && waited_from == 0) waited_from = NowNs();
			stall.Step(
			    [&] {
				    if (!boosted && g_low_priority) {
					    boosted = true;
					    BoostUp(worker);
				    }
				    SleepOnGate(worker);
			    },
			    [&](uint32_t waited_ms, const char* what) {
				    std::printf("Weave: the GPU thread has waited %u ms %s (worker %u in a draw)\n", waited_ms, what,
				                worker + 1);
			    });
		}
		if (boosted) BoostDown(worker);
	}
	if (waited_from != 0) {
		const auto ns = static_cast<uint64_t>(std::max<int64_t>(NowNs() - waited_from, 0));
		g_census.hold_wait_ns.fetch_add(ns, std::memory_order_relaxed);
		g_census.hold_waits.fetch_add(1, std::memory_order_relaxed);
		for (auto max = g_census.hold_max_ns.load(std::memory_order_relaxed);
		     ns > max && !g_census.hold_max_ns.compare_exchange_weak(max, ns, std::memory_order_relaxed);) {
		}
	}
	LiveCounters::Add(LiveCounters::WeaveSafepoints);
}

void Hold::Close() noexcept {
	if (--t_holds == 0) g_requested.fetch_sub(1, std::memory_order_seq_cst);
}

DrawScope::DrawScope(uint32_t worker) noexcept: m_worker(worker) {
	auto& gate = g_gates[m_worker];
	for (;;) {
		// (Busy first, then the clock: a slot first asked about after this draw's clock read can't be one it finds,
		// HoldsSlot.)
		gate.busy.store(1, std::memory_order_seq_cst);
		gate.seen.store(g_slot_clock.load(std::memory_order_seq_cst), std::memory_order_seq_cst);
		if (g_requested.load(std::memory_order_seq_cst) == 0) return;
		// A hold is open: out of the draw until it ends (a structural write, short), so the holder never waits for a
		// draw begun after it asked. A holder that saw this draw's `busy` and slept is woken.
		gate.busy.store(0, std::memory_order_seq_cst);
		if (gate.waiters.load(std::memory_order_seq_cst) != 0) [[unlikely]]
			WakeHolders(m_worker);
		for (uint32_t spin = 0; g_requested.load(std::memory_order_acquire) != 0; ++spin) {
			if (spin < 4096)
				SpinPause();
			else
				std::this_thread::yield();
		}
	}
}

uint64_t DrawScope::Seen() const noexcept {
	return g_gates[m_worker].seen.load(std::memory_order_relaxed);
}

uint64_t SlotClock() noexcept {
	return g_slot_clock.load(std::memory_order_seq_cst);
}

DrawScope::~DrawScope() {
	auto& gate = g_gates[m_worker];
	gate.busy.store(0, std::memory_order_release);
	// (The store before the load in program order: a sleeping holder's flush is what orders them on the CPU,
	// SleepOnGate. A holder asleep is rare; the look at `waiters` is one load of this gate's line.)
	std::atomic_signal_fence(std::memory_order_seq_cst);
	if (gate.waiters.load(std::memory_order_relaxed) != 0) [[unlikely]]
		WakeHolders(m_worker);
}

// --- The free log ---

void NoteFreed(const void* object) noexcept {
	if (!Active()) return;
	auto* r = Started();
	if (r == nullptr) return;
	// (Only the GPU thread writes the log.)
	const auto seq = g_freed_seq.load(std::memory_order_relaxed);
	r->freed[seq % FreedEntries].store(object, std::memory_order_relaxed);
	g_freed_seq.store(seq + 1, std::memory_order_release);
}

uint64_t FreedClock() noexcept {
	return g_freed_seq.load(std::memory_order_acquire);
}

uint32_t FreedHits(uint64_t& scanned, std::span<const void* const> sorted, std::vector<const void*>& hits) {
	const auto* r   = Started();
	const auto  seq = g_freed_seq.load(std::memory_order_acquire);
	if (r == nullptr || scanned >= seq) return 0;
	if (seq - scanned > FreedEntries) {
		scanned = seq;
		return 2;
	}
	uint32_t found = 0;
	for (; scanned < seq; ++scanned)
		if (const void* object = r->freed[scanned % FreedEntries].load(std::memory_order_relaxed);
		    object != nullptr && std::binary_search(sorted.begin(), sorted.end(), object, std::less<>())) {
			hits.push_back(object);
			found = 1;
		}
	return found;
}

// --- Deferred erase ---

bool HoldsSlot(Slot kind, uint32_t index, uint32_t generation) noexcept {
	auto* r = Started();
	if (r == nullptr) return false;
	const uint64_t  key = (static_cast<uint64_t>(kind) << 32u) | index;
	std::lock_guard lock(r->holds_mutex);
	// (The image slots let go at the last image ask are erased by now, its caller's next: their entries go. A buffer
	// ask may come from the other cache, whose erase is no sign of it.)
	if (kind == Slot::Image) {
		for (const auto entry: r->released)
			Unretire(entry);
		r->released.clear();
	}
	auto       held  = std::find_if(r->holds.begin(), r->holds.end(), [key](const auto& h) { return h.key == key; });
	const bool known = held != r->holds.end();
	// The stamp of its first ask: a buffer slot was out of every lookup by then (retired), so a draw that read the
	// clock after it can't have found it; an image slot is in the retiring entries from before it, so such a draw
	// doesn't read it (ImageRetiring). Kept while a worker is inside a draw that began before. An image slot that finds
	// every entry taken is kept as it is, with no stamp, until an ask finds one free: a draw may read a slot not
	// erased, and every entry is then a slot held, let go once the draws in progress end.
	const uint32_t entry = known                 ? held->entry
	                       : kind == Slot::Image ? Retire(RetiringId(index, generation))
	                                             : Runtime::NoEntry;
	if (kind == Slot::Image && entry == Runtime::NoEntry) return true;
	const uint64_t stamp = known ? held->stamp : g_slot_clock.fetch_add(1, std::memory_order_seq_cst) + 1;
	bool           busy  = false;
	for (const auto& gate: g_gates)
		if (gate.busy.load(std::memory_order_seq_cst) != 0 && gate.seen.load(std::memory_order_seq_cst) < stamp) {
			busy = true;
			break;
		}
	if (!busy) {
		if (known) r->holds.erase(held);
		if (entry != Runtime::NoEntry) r->released.push_back(entry);
		return false;
	}
	if (!known) r->holds.push_back({.key = key, .stamp = stamp, .entry = entry});
	return true;
}

bool ImagesRetiring() noexcept {
	return g_retiring_used.load(std::memory_order_acquire) != 0;
}

bool ImageRetiring(uint32_t index, uint32_t generation) noexcept {
	if (g_retiring_used.load(std::memory_order_acquire) == 0) return false;
	const uint64_t id = RetiringId(index, generation);
	for (uint32_t entry = 0, high = g_retiring_high.load(std::memory_order_acquire); entry < high; ++entry)
		if (g_retiring[entry].load(std::memory_order_acquire) == id) return true;
	return false;
}

// --- The feed ---

bool PushFeed(const Feed& feed) noexcept {
	auto* r = Started();
	if (r == nullptr || r->stopping.load(std::memory_order_relaxed) || Paused(*r)) return false;
	// (One producer at a time: the queue mutex.)
	const auto tail = r->feed_tail.load(std::memory_order_relaxed);
	if (tail - r->feed_head.load(std::memory_order_acquire) >= FeedEntries) return false;
	r->feeds[tail % FeedEntries] = feed;
	r->feed_tail.store(tail + 1, std::memory_order_release);
	WakeReader();
	return true;
}

bool PeekFeed(Feed& feed) noexcept {
	auto* r = Started();
	if (r == nullptr || Paused(*r)) return false;
	const auto head = r->feed_head.load(std::memory_order_acquire);
	if (head == r->feed_tail.load(std::memory_order_acquire)) return false;
	feed = r->feeds[head % FeedEntries];
	return true;
}

void TakeFeed() noexcept {
	auto* r = Started();
	if (r == nullptr) return;
	const auto head = r->feed_head.load(std::memory_order_acquire);
	if (head != r->feed_tail.load(std::memory_order_acquire)) r->feed_head.store(head + 1, std::memory_order_release);
}

uint32_t ReaderWakes() noexcept {
	const auto* r = Started();
	return r != nullptr ? r->wakes.load(std::memory_order_seq_cst) : 0;
}

void WaitReader(uint32_t seen) noexcept {
	auto* r = Started();
	if (r == nullptr) return;
	for (uint32_t spin = 0;;) {
		if (r->stopping.load(std::memory_order_acquire)) return;
		// Paused: stopped here until Resume, and Pause told (`parked` names the pause seen, so an earlier one's word
		// never counts for a later one).
		const uint32_t epoch  = r->epoch.load(std::memory_order_seq_cst);
		const bool     paused = (epoch & 1u) != 0;
		if (paused)
			r->parked.store(epoch, std::memory_order_seq_cst);
		else if (r->wakes.load(std::memory_order_acquire) != seen)
			return;
		if (!paused && spin < IdleSpins && SpinGate::Open(false)) {
			++spin;
			SpinPause();
			continue;
		}
		// (Said before the last look, so a waker that moves `wakes` after it sees the reader blocked and wakes it.)
		const auto now = r->wakes.load(std::memory_order_seq_cst);
		r->reader_sleeping.store(1, std::memory_order_seq_cst);
		if (r->wakes.load(std::memory_order_seq_cst) == now && r->epoch.load(std::memory_order_seq_cst) == epoch &&
		    !r->stopping.load(std::memory_order_seq_cst) && (paused || now == seen))
			r->wakes.wait(now, std::memory_order_seq_cst);
		r->reader_sleeping.store(0, std::memory_order_relaxed);
		spin = 0;
	}
}

void WakeReader() noexcept {
	auto* r = Started();
	if (r == nullptr) return;
	r->wakes.fetch_add(1, std::memory_order_seq_cst);
	if (r->reader_sleeping.load(std::memory_order_seq_cst) != 0) r->wakes.notify_one();
}

// --- The parcels ---

Parcel* BeginParcel() noexcept {
	auto* r = Started();
	if (r == nullptr) return nullptr;
	const uint64_t serial = r->published.load(std::memory_order_relaxed);
	const auto     index  = static_cast<uint32_t>(serial % ParcelSlots);
	auto&          parcel = r->parcels[index];
	// (The ring holds about nine frames' parcels: its next slot is nearly always Free. Otherwise the GPU thread or a
	// worker releases it.)
	for (uint32_t spin = 0;;) {
		if (r->stopping.load(std::memory_order_acquire) || Paused(*r) || !Active()) return nullptr;
		if (parcel.state.load(std::memory_order_acquire) == Parcel::Free) break;
		if (spin < IdleSpins && SpinGate::Open(false)) {
			++spin;
			SpinPause();
			continue;
		}
		const auto seen = r->releases.load(std::memory_order_seq_cst);
		r->release_waiter.store(1, std::memory_order_seq_cst);
		if (parcel.state.load(std::memory_order_seq_cst) != Parcel::Free && !Paused(*r) &&
		    !r->stopping.load(std::memory_order_seq_cst))
			r->releases.wait(seen, std::memory_order_seq_cst);
		r->release_waiter.store(0, std::memory_order_relaxed);
		spin = 0;
	}
	r->passed[index].store(false, std::memory_order_relaxed);
	parcel.serial = serial;
	parcel.dropped.store(false, std::memory_order_relaxed);
	parcel.progress.store(0, std::memory_order_relaxed);
	parcel.taken_ns.store(0, std::memory_order_relaxed);
	parcel.calls = parcel.draws = 0;
	parcel.cuts.clear();
	parcel.state.store(Parcel::Filling, std::memory_order_release);
	return &parcel;
}

void PublishParcel(Parcel& parcel) noexcept {
	auto* r = Started();
	if (r == nullptr) return;
	// (Paused or stopping: the parcel goes unpublished, as one too short, and its serial is the next one's.)
	if (Paused(*r) || r->stopping.load(std::memory_order_seq_cst)) {
		AbandonParcel(parcel);
		return;
	}
	LiveCounters::Add(LiveCounters::WeaveParcels);
	parcel.state.store(Parcel::Cut, std::memory_order_release);
	if (g_wake_one) {
		// KYTY_WEAVE_WAKE_ONE: only a worker blocked for this serial (or an older one) is woken (WaitPublished's order).
		r->published.store(parcel.serial + 1, std::memory_order_seq_cst);
		for (uint32_t worker = 0; worker < r->workers; ++worker)
			if (auto& own = r->worker_wakes[worker]; own.ticket.load(std::memory_order_seq_cst) <= parcel.serial) {
				own.wake.fetch_add(1, std::memory_order_seq_cst);
				own.wake.notify_one();
			}
		return;
	}
	r->published.store(parcel.serial + 1, std::memory_order_release);
	r->signal.fetch_add(1, std::memory_order_seq_cst);
	// (Every sleeper: each waits for its own serial.)
	if (r->sleepers.load(std::memory_order_seq_cst) != 0) r->signal.notify_all();
}

void AbandonParcel(Parcel& parcel) noexcept {
	auto* r = Started();
	if (r == nullptr) return;
	r->bodies.release(parcel);
	parcel.state.store(Parcel::Free, std::memory_order_release);
}

uint64_t Published() noexcept {
	const auto* r = Started();
	return r != nullptr ? r->published.load(std::memory_order_acquire) : 0;
}

Parcel& ParcelAt(uint64_t serial) noexcept {
	auto* r = Started();
	if (r == nullptr) {
		std::fprintf(stderr, "Weave: ParcelAt before Start\n");
		std::abort();
	}
	return r->parcels[serial % ParcelSlots];
}

void PassParcel(Parcel& parcel) noexcept {
	auto* r = Started();
	if (r == nullptr) return;
	PassSlot(*r, SlotIndex(*r, parcel));
}

} // namespace Weave
