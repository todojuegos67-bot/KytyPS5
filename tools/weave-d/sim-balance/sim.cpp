// wolv-weave-d: la cuenta de [weave] balance (src/local/weave-balance.h REAL) frente a un calculo hecho aparte, con
// millones de entradas al azar (y extremos: 0 fotogramas, 0 muestras, esperas mayores que la ventana, contadores de 64
// bits grandes); la linea nunca se corta (cabe en su bufer) y lleva todos los campos; Text desde 8 hilos a la vez (TSan:
// sin estado compartido). Errores metidos (BUGX en el calculo de control, para ver que la comparacion los caza):
// 1 "sin weave" con el signo del neto al reves; 2 sin el coste del primer draw tras empalme; 3 sin restar el empalmado.
#include "weave-balance.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <thread>
#include <vector>

#ifndef BUGX
#define BUGX 0
#endif

using Weave::Balance::Input;

static double Ms(uint64_t ns, double f) { return (double)ns / 1e6 / f; }
static double Us(uint64_t ns, uint64_t n) { return n ? (double)ns / (double)n / 1000.0 : 0.0; }

struct Ref { double busy, saved, cost, net, without; };
static Ref Oracle(const Input& in) {
	const double f = in.frames ? (double)in.frames : 1.0;
	long double waits = (long double)in.wait_ns[0] + in.wait_ns[1] + in.wait_ns[2];
	long double busy_ns = (long double)in.elapsed_ns - waits;
	if (busy_ns < 0) busy_ns = 0;
	Ref r;
	r.busy = (double)(busy_ns / 1e6L / f);
	double full = Us(in.full_ns, in.full_n), spl = Us(in.spliced_ns, in.spliced_n), aft = Us(in.after_ns, in.after_n);
	double per = full - (BUGX == 3 ? 0.0 : spl);
	if (per < 0) per = 0;
	r.saved = (double)in.accepted * per / 1000.0 / f + (double)in.disp_accepted * Us(in.disp_ns, in.disp_n) / 1000.0 / f;
	double after = (in.after_n && in.full_n) ? (double)in.splices * std::fmax(0.0, aft - full) / 1000.0 / f : 0.0;
	if (BUGX == 2) after = 0;
	r.cost = Ms(in.open_ns, f) + Ms(in.walk_ns, f) + Ms(in.hold_ns, f) + after;
	r.net = r.saved - r.cost;
	r.without = BUGX == 1 ? r.busy - r.net : r.busy + r.net;
	return r;
}
static bool Near(double a, double b) { return std::fabs(a - b) <= 1e-9 * std::fmax(1.0, std::fmax(std::fabs(a), std::fabs(b))); }

int main(int argc, char** argv) {
	const uint64_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2000000;
	std::mt19937_64 rng(argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1);
	auto pick = [&](uint64_t big) -> uint64_t {
		switch (rng() % 8) { case 0: return 0; case 1: return big; case 2: return rng(); default: return rng() % (big + 1); }
	};
	uint64_t diffs = 0, cut = 0, missing = 0;
	for (uint64_t i = 0; i < n; i++) {
		Input in;
		in.elapsed_ns = pick(10'000'000'000ull); in.frames = pick(400);
		for (auto& w: in.wait_ns) w = pick(4'000'000'000ull);
		in.full_ns = pick(1'000'000'000ull); in.full_n = pick(100000); in.full_seen = pick(400000);
		in.spliced_ns = pick(100'000'000ull); in.spliced_n = pick(100000); in.spliced_seen = pick(400000);
		in.after_ns = pick(100'000'000ull); in.after_n = pick(10000); in.splices = pick(10000);
		in.accepted = pick(300000); in.disp_ns = pick(100'000'000ull); in.disp_n = pick(10000);
		in.disp_seen = pick(100000); in.disp_accepted = pick(100000);
		in.open_ns = pick(100'000'000ull); in.walk_ns = pick(10'000'000ull); in.hold_ns = pick(100'000'000ull);
		in.holds = pick(100000); in.hold_waits = pick(100000);
		in.srt_early = rng() & 1; in.multi_replay = rng() & 1; in.dispatches_on = rng() & 1;
		const auto o = Weave::Balance::Compute(in);
		const Ref  r = Oracle(in);
		if (!Near(o.busy_ms, r.busy) || !Near(o.saved_ms + o.saved_disp_ms, r.saved) || !Near(o.cost_ms, r.cost) ||
		    !Near(o.net_ms, r.net) || !Near(o.without_ms, r.without))
			diffs++;
		if ((i & 63) == 0) {
			const std::string t = Weave::Balance::Text(in);
			if (t.size() >= 1399) cut++;
			for (const char* field: {"ocupado con weave", "sin weave estimado", "ahorrado", "coste", "NETO", "atajos: srt-early", "dispatches en parcelas"})
				if (t.find(field) == std::string::npos) missing++;
		}
	}
	// Text desde varios hilos (TSan).
	std::vector<std::thread> threads;
	for (int t = 0; t < 8; t++)
		threads.emplace_back([t] {
			Input in; in.frames = 30 + t; in.elapsed_ns = 5'000'000'000ull; in.full_ns = 7000ull * 1000; in.full_n = 1000;
			for (int k = 0; k < 20000; k++) { in.accepted = k; (void)Weave::Balance::Text(in); }
		});
	for (auto& t: threads) t.join();
	std::printf("balance: %llu entradas, DIFERENCIAS %llu, lineas cortadas %llu, campos que faltan %llu\n",
	            (unsigned long long)n, (unsigned long long)diffs, (unsigned long long)cut, (unsigned long long)missing);
	const bool ok = diffs == 0 && cut == 0 && missing == 0;
	std::printf("%s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
