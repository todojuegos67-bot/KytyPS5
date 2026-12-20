// Simulador de KYTY_SRT_HUECO (src/graphics/guest_gpu/srtIdleWork.h, el codigo REAL).
// Modelo: el hilo GPU procesa dispatches (cada uno llama a PopPendingOperations al empezar, como
// RenderExecutor::DispatchDirect), difiere operaciones al tick abierto, envia command buffers
// (Flush) y a veces se suspende esperando una descarga de SRT (bucle de trozos de 2 ms de
// GuestGpu::ThreadRunRole). La GPU termina cada tick enviado tras su duracion. Se ejecuta el mismo
// guion con la espera de antes (WaitFor) y con la nueva (WaitDoingOperations / RunFreeOperations)
// y se comprueba:
//  1. mismas operaciones, mismo orden FIFO;
//  2. ninguna operacion antes de que su tick termine;
//  3. ninguna con el command buffer cerrado (Active false);
//  5. la espera devuelve "llego" solo si el tick de la descarga termino; el dispatch suspendido
//     nunca sigue antes;
//  6. desde que llega la descarga hasta el trabajo propio del dispatch suspendido solo corren
//     operaciones (y sondeos del driver): la espera nunca duerme pasada la llegada;
//  7. tiempo del hilo GPU nuevo <= antes.
// Errores metidos con -DBUG=n (1..5): cada uno tiene que salir como diferencia.
#include "graphics/guest_gpu/srtIdleWork.h"

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <random>
#include <vector>

#ifndef BUG
#define BUG 0
#endif

namespace H = Libs::Graphics::SrtHueco;

struct Op {
	uint64_t id, tick, cost;
};

struct Exec {
	uint64_t id;
	uint64_t at;       // virtual ns at start
	uint64_t dispatch; // index of the next dispatch that had not started yet
	uint64_t cost;
};

struct World {
	// GPU
	std::vector<uint64_t> done_at {0, 0}; // done_at[tick]: completion time (tick 0 unused, tick 1..)
	uint64_t              current_tick = 1;
	uint64_t              known_tick   = 0;
	uint64_t              gpu_busy_to  = 0;
	// CPU
	uint64_t        now = 0;
	bool            active = true;
	std::deque<Op>  ops;
	std::vector<Exec> log;
	uint64_t        dispatch_index = 0;
	uint64_t        violations[8] {};
	uint64_t        idle_ns = 0;
	uint64_t        refresh_cost = 1000; // driver poll ~1 us

	uint64_t Clock() const { return now; }
	bool     Completed(uint64_t tick) const { return tick < current_tick && done_at[tick] <= now; }
	void     Refresh() {
        now += refresh_cost;
        while (known_tick + 1 < current_tick && done_at[known_tick + 1] <= now) known_tick++;
	}
	// CommandScheduler interface
	bool     Active() const { return active; }
	uint64_t CurrentTick() const { return current_tick; }
	uint64_t OldestPendingTick() const { return ops.empty() ? 0 : ops.front().tick; }
	bool     IsFree(uint64_t tick) {
        if (known_tick >= tick) return true;
        Refresh();
        return known_tick >= tick;
	}
	bool WaitFor(uint64_t tick, uint64_t timeout_ns) {
		if (IsFree(tick)) return true;
		if (tick >= current_tick) return false;
		const uint64_t until = now + timeout_ns;
		const uint64_t t     = done_at[tick];
		if (t <= until) {
			idle_ns += t > now ? t - now : 0;
			now        = std::max(now, t);
			known_tick = std::max(known_tick, tick);
			while (known_tick + 1 < current_tick && done_at[known_tick + 1] <= now) known_tick++;
			return true;
		}
		idle_ns += until - now;
		now = until;
		return false;
	}
	void RunOp(const Op& op) {
		if (!Completed(op.tick)) violations[2]++;
		if (!active) violations[3]++;
		log.push_back({op.id, now, dispatch_index, op.cost});
		now += op.cost;
	}
	void PopPendingOperations() {
		for (;;) {
			if (ops.empty()) return;
#if BUG == 1
			const bool free = true; // error: sin mirar si el tick termino
#else
			const bool free = IsFree(ops.front().tick);
#endif
			if (!free) return;
			Op op = ops.front();
			ops.pop_front();
			RunOp(op);
		}
	}
	// Flush: submits the open tick
	void Submit(uint64_t gpu_ns) {
		const uint64_t tick = current_tick++;
		gpu_busy_to         = std::max(gpu_busy_to, now) + gpu_ns;
		done_at.push_back(0);
		done_at[tick] = gpu_busy_to;
	}
};

struct Event {
	enum Kind { Dispatch, Defer, Flush, SrtWait, Empty, SetActive } kind;
	uint64_t a = 0, b = 0;
};

static std::vector<Event> Script(uint32_t seed, size_t n) {
	std::mt19937_64 rng(seed);
	std::vector<Event> e;
	e.reserve(n);
	uint64_t op_id = 1;
	for (size_t i = 0; i < n; i++) {
		const uint32_t r = rng() % 1000;
		if (r < 620) {
			e.push_back({Event::Dispatch, 1000 + rng() % 12000});
		} else if (r < 820) {
			// operation cost: mostly small, sometimes large (readback publish of big ranges)
			const uint64_t cost = (rng() % 10 == 0) ? 20000 + rng() % 300000 : 200 + rng() % 4000;
			e.push_back({Event::Defer, op_id++, cost});
		} else if (r < 900) {
			e.push_back({Event::Flush, 50000 + rng() % 900000});
		} else if (r < 960) {
			// SRT wait on a tick: 0 = the open one (flushed first), k = k ticks back
			e.push_back({Event::SrtWait, rng() % 4});
		} else if (r < 985) {
			e.push_back({Event::Empty, 20000 + rng() % 400000});
		} else {
			e.push_back({Event::SetActive, rng() % 8 != 0 ? 1u : 0u});
		}
	}
	return e;
}

struct Result {
	std::vector<Exec>     log;
	std::vector<uint64_t> resume_at;      // per SrtWait: when the dispatch went on
	std::vector<uint64_t> pending_done;   // per SrtWait: when its tick completed
	uint64_t              end = 0, idle = 0;
	uint64_t              violations[8] {};
	uint64_t              max_op = 0;
	H::Stats              stats;
};

static Result Run(const std::vector<Event>& script, int mode) {
	World    w;
	Result   res;
	for (const auto& ev: script) {
		switch (ev.kind) {
			case Event::Dispatch:
				if (w.active) w.PopPendingOperations(); // RenderExecutor::DispatchDirect
				w.dispatch_index++;
				w.now += ev.a;
				break;
			case Event::Defer:
				if (!w.active) break; // DeferOperation: CheckActive
				w.ops.push_back({ev.a, w.current_tick, ev.b});
				res.max_op = std::max(res.max_op, ev.b);
				break;
			case Event::Flush: w.Submit(ev.a); break;
			case Event::SrtWait: {
				// the download's tick: the open one (then flushed, as in the idle block) or an older
				uint64_t pending = w.current_tick > ev.a ? w.current_tick - ev.a : 1;
				if (pending >= w.current_tick) {
					w.Submit(300000);
				}
				if (pending == 0) pending = 1;
				const uint64_t done    = w.done_at[pending];
				const uint64_t started = w.now;
				for (int slice = 0;; slice++) {
					bool landed;
					if (mode == 0) {
						landed = w.WaitFor(pending, 2'000'000);
					} else {
#if BUG == 2
						// error: espera al tick de la operacion aunque sea posterior a la descarga
						landed = false;
						if (!w.ops.empty() && w.ops.front().tick < w.current_tick && w.active) {
							w.WaitFor(w.ops.front().tick, 2'000'000);
							w.PopPendingOperations();
						}
						landed = H::WaitDoingOperations(
						    w, [](auto&& f) { f(); }, pending, 2'000'000, res.stats, [&w] { return w.Clock(); });
#elif BUG == 3
						// error: da por llegada la descarga al llegar el tick de una operacion
						landed = false;
						if (!w.ops.empty() && w.ops.front().tick < pending && w.active) {
							landed = w.WaitFor(w.ops.front().tick, 2'000'000);
							w.PopPendingOperations();
						} else {
							landed = w.WaitFor(pending, 2'000'000);
						}
#elif BUG == 4
						// error: sin mirar Active
						if (!w.ops.empty() && w.IsFree(w.ops.front().tick)) w.PopPendingOperations();
						landed = H::WaitDoingOperations(
                            w, [](auto&& f) { f(); }, pending, 2'000'000, res.stats, [&w] { return w.Clock(); });
#else
						landed = H::WaitDoingOperations(
						    w, [](auto&& f) { f(); }, pending, 2'000'000, res.stats, [&w] { return w.Clock(); });
#endif
					}
					if (landed && !w.Completed(pending)) res.violations[5]++;
					if (landed) break;
					if (slice > 100000) {
						res.violations[7]++;
						break;
					}
				}
				if (w.now < done) res.violations[5]++;
				// the suspended dispatch goes on: its PopPendingOperations, then its own work
				if (w.active) w.PopPendingOperations();
				{
					// 6 (in this run): from the download's landing to the dispatch's own work, only
					// operations ran (plus driver polls): the wait never slept past the landing.
					const uint64_t landing   = std::max(done, started);
					uint64_t       ops_after = 0;
					for (size_t k = w.log.size(); k-- > 0 && w.log[k].at + w.log[k].cost > landing;) {
						ops_after += std::min(w.log[k].cost, w.log[k].at + w.log[k].cost - landing);
					}
					if (w.now > landing + ops_after + 10 * w.refresh_cost) res.violations[6]++;
				}
				res.resume_at.push_back(w.now); // its own work starts here
				res.pending_done.push_back(done);
				w.dispatch_index++;
				w.now += 3000;
				break;
			}
			case Event::Empty:
			{
				// new work arrives at a fixed time; what runs before sleeping does not move it
				const uint64_t arrival = w.now + ev.a;
#if BUG == 5
				// error: antes de dormir, la operacion mas antigua sin mirar si su tick termino
				if (mode == 2 && w.active && !w.ops.empty()) {
					Op op = w.ops.front();
					w.ops.pop_front();
					w.RunOp(op);
				}
#endif
				if (mode == 2) {
					while (H::RunFreeOperations(w, [](auto&& f) { f(); }, res.stats, [&w] { return w.Clock(); })) {
					}
				}
				if (w.now < arrival) {
					w.idle_ns += arrival - w.now;
					w.now = arrival;
				}
				break;
			}
			case Event::SetActive: w.active = ev.a != 0; break;
		}
	}
	// drain at the end (shutdown): everything runs
	w.active = true;
	w.now += 100'000'000;
	w.Refresh();
	w.PopPendingOperations();
	res.log  = std::move(w.log);
	res.end  = w.now - 100'000'000;
	res.idle = w.idle_ns;
	for (int i = 0; i < 8; i++) res.violations[i] += w.violations[i];
	return res;
}

int main(int argc, char** argv) {
	const uint32_t seeds  = argc > 1 ? static_cast<uint32_t>(std::atoi(argv[1])) : 200;
	const size_t   events = argc > 2 ? static_cast<size_t>(std::atoll(argv[2])) : 20000;
	const int      mode   = argc > 3 ? std::atoi(argv[3]) : 1;
	uint64_t diffs[8] {}, cases = 0, ops = 0, waits = 0, later = 0;
	double   saved_ms = 0, base_ms = 0, absorbed_ms = 0, base_idle = 0;
	for (uint32_t seed = 1; seed <= seeds; seed++) {
		const auto script = Script(seed, events);
		cases += script.size();
		const auto a = Run(script, 0);
		const auto b = Run(script, mode);
		ops += b.log.size();
		waits += b.resume_at.size();
		// 1: same operations, same order
		if (a.log.size() != b.log.size()) diffs[1]++;
		for (size_t i = 0; i < std::min(a.log.size(), b.log.size()); i++) {
			if (a.log[i].id != b.log[i].id) {
				diffs[1]++;
				break;
			}
			// informativo (no es error: la CPU va por delante y el tick aun no termino)
			if (b.log[i].dispatch > a.log[i].dispatch) later++;
		}
		for (int i = 2; i <= 7; i++) diffs[i] += b.violations[i];
		// 7: the GPU thread finishes no later (10 us of polls allowed)
		if (b.end > a.end + 10'000) diffs[7]++;
		saved_ms += (static_cast<double>(a.end) - static_cast<double>(b.end)) / 1e6;
		base_ms += static_cast<double>(a.end) / 1e6;
		base_idle += static_cast<double>(a.idle) / 1e6;
		absorbed_ms += static_cast<double>(b.stats.pop_ns + b.stats.empty_pop_ns) / 1e6;
	}
	uint64_t total = 0;
	for (int i = 1; i < 8; i++) total += diffs[i];
	std::printf("modo %d BUG=%d: %u semillas x %zu eventos = %" PRIu64 " casos, %" PRIu64 " operaciones, %" PRIu64
	            " esperas SRT\n",
	            mode, BUG, seeds, events, cases, ops, waits);
	std::printf("diferencias: orden %" PRIu64 " | antes-de-su-tick %" PRIu64 " | sin-cmdbuf %" PRIu64
	            " | sigue-antes-de-la-descarga %" PRIu64 " | dispatch-mas-tarde %" PRIu64
	            " | hilo-mas-lento %" PRIu64 " => TOTAL %" PRIu64 "\n",
	            diffs[1], diffs[2], diffs[3], diffs[5], diffs[6], diffs[7], total);
	std::printf("(informativo: operaciones que corrieron en un dispatch posterior porque la CPU iba por delante de la GPU: %" PRIu64 ")\n", later);
	std::printf("tiempo del hilo GPU: %.1f ms antes, %.1f ms ahorrados (%.2f %%), trabajo hecho en las esperas %.1f ms, "
	            "esperas de antes %.1f ms\n",
	            base_ms, saved_ms, 100.0 * saved_ms / base_ms, absorbed_ms, base_idle);
	return total == 0 ? 0 : 1;
}
