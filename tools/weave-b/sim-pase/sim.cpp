// wolv-weave-b (18/12 f): sim-pase. El render pass a traves del empalme (src/local/weave-pass.h, las mismas funciones).
// Modelo de CommandBuffer (context.cpp: BeginRendering / EndRendering / FlushDrawWriteBarrier y la cabeza diferida de un
// worker; commandScheduler.cpp: EndRecording con cola abierta y SpliceChunks). Una secuencia aleatoria de operaciones
// (draws con estado de pase y escrituras diferidas, barreras y trabajo fuera de pase, que cierran el pase) se hace:
//  - sin weave: todo en el hilo GPU -> flujo de referencia (Begin(estado), End, Barrera(etapas), Draw(estado));
//  - con weave: tramos al azar los graba un "worker" en su flujo y el hilo GPU los empalma.
// Se compara: sin extras contados, flujo identico al de referencia; con extras, los Begin/End/barreras de mas son
// exactamente los contados, y cada draw se graba con el mismo pase abierto. Errores metidos (SIM_ERR):
//   1 la cola abierta no pasa las escrituras pendientes; 2 se continua aunque haya pendientes y cierres dentro;
//   3 la cola no queda abierta en el hilo GPU; 4 se difiere la cabeza aunque haya trabajo antes; 5 sin continuar (como
//   antes del arreglo: End al empalmar y End al terminar, sin contarlos).
#include "../../../src/local/weave-pass.h"

#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

namespace {
int g_err = 0;

struct Ev {
	int  kind; // 0 Begin, 1 End, 2 Barrera, 3 Draw, 4 Trabajo
	int  value;
	bool operator==(const Ev& o) const { return kind == o.kind && value == o.value; }
};

struct Buffer {
	std::vector<Ev>* out = nullptr;
	bool  rendering = false;
	int   state     = 0;
	int   pending   = 0;
	// worker
	bool  lazy = false, head = false;
	int   head_state = 0;
	int   work = 0, work0 = 0;
	int   ends = 0;
	void Flush() {
		if (pending == 0) return;
		out->push_back({2, pending});
		pending = 0;
		work++;
	}
	void End() {
		if (!rendering) {
			Flush();
			return;
		}
		out->push_back({1, state});
		ends++;
		rendering = false;
		state     = 0;
		Flush();
	}
	void Begin(int s) {
		if (rendering && state == s) return;
		if (lazy) {
			lazy = false;
			const bool defer = g_err == 4 ? !rendering : Weave::Pass::DeferFirst(rendering, work, work0, pending != 0);
			if (defer) {
				head = true, head_state = s, rendering = true, state = s;
				return;
			}
		}
		End();
		out->push_back({0, s});
		work++;
		rendering = true;
		state     = s;
	}
};

struct Op {
	int kind; // 0 draw, 1 barrera, 2 trabajo
	int state, writes;
};

void Do(Buffer& b, const Op& op) {
	if (op.kind == 0) {
		b.Begin(op.state);
		b.out->push_back({3, op.state});
		b.work++;
		b.pending |= op.writes;
	} else if (op.kind == 1) {
		b.End();
		b.out->push_back({2, 0x100});
		b.work++;
	} else {
		b.End();
		b.out->push_back({4, 0});
		b.work++;
	}
}
} // namespace

int main() {
	if (const char* e = std::getenv("SIM_ERR")) g_err = std::atoi(e);
	const long runs = std::getenv("SIM_N") ? std::atol(std::getenv("SIM_N")) : 100000;
	const unsigned seed = std::getenv("SIM_SEED") ? static_cast<unsigned>(std::atol(std::getenv("SIM_SEED"))) : 1u;
	std::mt19937 rng(seed);
	long diffs = 0, count_bad = 0, draw_state_bad = 0, splices = 0, continued = 0, extras = 0, identical = 0;
	for (long r = 0; r < runs; r++) {
		const int n = 5 + static_cast<int>(rng() % 40);
		std::vector<Op> ops(n);
		for (auto& op: ops) {
			const int k = static_cast<int>(rng() % 10);
			op.kind   = k < 7 ? 0 : k < 9 ? 1 : 2;
			op.state  = 1 + static_cast<int>(rng() % 3);
			op.writes = (rng() % 4 == 0) ? (1 << (rng() % 3)) : 0;
		}
		// referencia
		std::vector<Ev> ref;
		{
			Buffer g;
			g.out = &ref;
			for (const auto& op: ops) Do(g, op);
			g.End();
		}
		// con weave
		std::vector<Ev> got;
		Buffer          g;
		g.out = &got;
		long extra_pass = 0, extra_barrier = 0;
		for (int i = 0; i < n;) {
			if (rng() % 3 != 0) {
				Do(g, ops[i++]);
				continue;
			}
			const int len = 1 + static_cast<int>(rng() % 12);
			const int end = std::min(n, i + len);
			std::vector<Ev> wstream;
			Buffer          w;
			w.out  = &wstream;
			w.lazy = g_err != 5;
			w.work0 = w.work = 0;
			for (int j = i; j < end; j++) Do(w, ops[j]);
			bool tail_open = false;
			int  tail_state = 0, tail_writes = 0;
			if (w.rendering && g_err != 5) {
				tail_open = true, tail_state = w.state, tail_writes = w.pending;
			} else {
				w.End();
			}
			auto d = Weave::Pass::AtSplice(g.rendering, g.rendering && g.state == w.head_state, g.pending != 0, w.head,
			                               static_cast<uint32_t>(w.ends));
			if (g_err == 2 && w.head && g.rendering && g.state == w.head_state) d = {false, false, false, false};
			if (g_err == 5) d = {};
			splices++;
			if (w.head && !d.end_gpu) continued++;
			extra_pass += d.extra_pass;
			extra_barrier += d.extra_barrier;
			if (d.end_gpu) g.End();
			if (d.begin_head) g.Begin(w.head_state);
			for (const auto& e: wstream) got.push_back(e);
			// tras reproducir, el pase del hilo GPU es el que dejo el worker (abierto o cerrado)
			if (g_err != 5) {
				g.rendering = tail_open && g_err != 3;
				g.state     = g.rendering ? tail_state : 0;
				if (tail_open && g_err != 1) g.pending |= tail_writes;
			}
			i = end;
		}
		g.End();
		// comparacion
		auto count = [](const std::vector<Ev>& s, int kind) {
			long c = 0;
			for (const auto& e: s) c += e.kind == kind;
			return c;
		};
		// cada draw con el mismo pase abierto (el ultimo Begin sin End antes de el), y pase equilibrado
		auto draw_states = [](const std::vector<Ev>& s, bool& balanced) {
			std::vector<int> out;
			int              open = 0;
			balanced              = true;
			for (const auto& e: s) {
				if (e.kind == 0) {
					if (open != 0) balanced = false;
					open = e.value;
				} else if (e.kind == 1) {
					if (open == 0) balanced = false;
					open = 0;
				} else if (e.kind == 3) {
					out.push_back(open);
				}
			}
			if (open != 0) balanced = false;
			return out;
		};
		bool       b1 = true, b2 = true;
		const auto ds_ref = draw_states(ref, b1), ds_got = draw_states(got, b2);
		if (ds_ref != ds_got || !b2) {
			draw_state_bad++;
			if (std::getenv("SIM_DUMP") && draw_state_bad == 1) {
				for (const auto& e: ref) std::printf("%d:%d ", e.kind, e.value);
				std::printf("\n");
				for (const auto& e: got) std::printf("%d:%d ", e.kind, e.value);
				std::printf("\n");
			}
		}
		const long dp = count(got, 0) - count(ref, 0);
		const long dbar = count(got, 2) - count(ref, 2);
		long       stages_ref = 0, stages_got = 0;
		for (const auto& e: ref) if (e.kind == 2) stages_ref |= e.value;
		for (const auto& e: got) if (e.kind == 2) stages_got |= e.value;
		if (extra_pass == 0 && extra_barrier == 0) {
			if (got == ref) identical++;
			else diffs++;
		} else {
			extras++;
			// los extras: un End+Begin por pase extra y una barrera por cada una contada; nunca menos barreras de
			// escrituras de las que habia (mismas etapas vaciadas).
			if (dp != extra_pass || dbar < 0 || dbar > extra_barrier || stages_got != stages_ref) count_bad++;
		}
	}
	std::printf("sim-pase: %ld casos, %ld empalmes (continuados %ld); identicos %ld, diferencias sin extra %ld, casos con "
	            "extra %ld (cuenta mal %ld), draws con otro pase %ld\n",
	            runs, splices, continued, identical, diffs, extras, count_bad, draw_state_bad);
	const bool ok = diffs == 0 && count_bad == 0 && draw_state_bad == 0 && continued > 0;
	std::printf("%s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
