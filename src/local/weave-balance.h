#pragma once
// wolv-weave-d: la linea [weave] balance (cada 5 s, con el informe del weave). Sin dependencias del emulador: la usa
// tal cual tools/weave-d/sim-balance. Lo que el weave le quita y le pone al hilo GPU, en ms por fotograma del juego:
//  - ocupado con weave: la ventana menos sus esperas (sin trabajo, todas las colas bloqueadas, descarga del SRT);
//  - ahorrado: draws aceptados x (lo que cuesta un draw entero en el hilo GPU - lo que cuesta uno empalmado, que solo
//    paga oclusion y CompleteDraw), mas los dispatches aceptados x lo que cuesta uno entero;
//  - coste: abrir/comprobar/empalmar las parcelas (incluye pagar las deudas: SynchronizeBuffer, RefreshAtCommit, deudas
//    de imagen y de escritura, SpliceChunks), las esperas en los Holds y en el walk_mutex, y lo que el primer draw entero
//    tras un empalme cuesta de mas (vuelve a ligar pipeline y conjuntos: SpliceChunks sube CommandSerial);
//  - neto = ahorrado - coste; sin weave estimado = ocupado + neto.
// Cuando una media no tiene muestras se toma 0 (y la linea dice cuantas hubo).

#include <cstdint>
#include <cstdio>
#include <string>

namespace Weave::Balance {

struct Input {
	uint64_t elapsed_ns = 0, frames = 0;
	uint64_t wait_ns[3] {}; // sin trabajo, bloqueado, SRT
	uint64_t full_ns = 0, full_n = 0, full_seen = 0;
	uint64_t spliced_ns = 0, spliced_n = 0, spliced_seen = 0;
	uint64_t after_ns = 0, after_n = 0, splices = 0;
	uint64_t accepted = 0; // draws aceptados en la ventana
	uint64_t disp_ns = 0, disp_n = 0, disp_seen = 0, disp_accepted = 0;
	uint64_t open_ns = 0, walk_ns = 0, hold_ns = 0, holds = 0, hold_waits = 0;
	bool     srt_early = false, multi_replay = false, dispatches_on = false;
};

struct Output {
	double busy_ms = 0, wait_ms[3] {}, full_us = 0, spliced_us = 0, after_us = 0, disp_us = 0;
	double saved_ms = 0, saved_disp_ms = 0, open_ms = 0, walk_ms = 0, hold_ms = 0, after_ms = 0, cost_ms = 0;
	double net_ms = 0, without_ms = 0, accepted_f = 0;
};

// (sin std::max: la macro max de windows.h)
[[nodiscard]] inline double Positive(double x) noexcept {
	return x > 0.0 ? x : 0.0;
}

[[nodiscard]] inline double Mean(uint64_t ns, uint64_t n) noexcept {
	return n == 0 ? 0.0 : static_cast<double>(ns) / static_cast<double>(n) / 1000.0; // us
}

[[nodiscard]] inline Output Compute(const Input& in) noexcept {
	Output         o;
	const double   f     = in.frames != 0 ? static_cast<double>(in.frames) : 1.0;
	// (en long double: tres esperas de 64 bits no se desbordan al sumarlas)
	const long double waits =
	    static_cast<long double>(in.wait_ns[0]) + static_cast<long double>(in.wait_ns[1]) + static_cast<long double>(in.wait_ns[2]);
	const long double busy = static_cast<long double>(in.elapsed_ns) - waits;
	o.busy_ms              = static_cast<double>((busy > 0 ? busy : 0) / 1e6L / static_cast<long double>(f));
	for (int i = 0; i < 3; i++) o.wait_ms[i] = static_cast<double>(in.wait_ns[i]) / 1e6 / f;
	o.full_us       = Mean(in.full_ns, in.full_n);
	o.spliced_us    = Mean(in.spliced_ns, in.spliced_n);
	o.after_us      = Mean(in.after_ns, in.after_n);
	o.disp_us       = Mean(in.disp_ns, in.disp_n);
	o.accepted_f    = static_cast<double>(in.accepted) / f;
	o.saved_ms      = static_cast<double>(in.accepted) * Positive(o.full_us - o.spliced_us) / 1000.0 / f;
	o.saved_disp_ms = static_cast<double>(in.disp_accepted) * o.disp_us / 1000.0 / f;
	o.open_ms       = static_cast<double>(in.open_ns) / 1e6 / f;
	o.walk_ms       = static_cast<double>(in.walk_ns) / 1e6 / f;
	o.hold_ms       = static_cast<double>(in.hold_ns) / 1e6 / f;
	o.after_ms      = in.after_n != 0 && in.full_n != 0
	                      ? static_cast<double>(in.splices) * Positive(o.after_us - o.full_us) / 1000.0 / f
	                      : 0.0;
	o.cost_ms    = o.open_ms + o.walk_ms + o.hold_ms + o.after_ms;
	o.net_ms     = o.saved_ms + o.saved_disp_ms - o.cost_ms;
	o.without_ms = o.busy_ms + o.net_ms;
	return o;
}

[[nodiscard]] inline std::string Text(const Input& in) {
	const Output o = Compute(in);
	char         line[1400];
	std::snprintf(
	    line, sizeof(line),
	    "[weave] balance: hilo GPU ocupado con weave %.2f ms/f (esperas: sin trabajo %.2f, bloqueado %.2f, SRT %.2f ms/f); "
	    "sin weave estimado %.2f ms/f; ahorrado %.3f ms/f (draws aceptados %.1f/f x (%.2f us entero - %.2f us empalmado)"
	    "; dispatches %.3f ms/f: %llu x %.2f us); coste %.3f ms/f (abrir/comprobar/empalmar y pagar deudas %.3f, Holds "
	    "%.3f en %llu de %llu, walk_mutex %.3f, primer draw tras empalme %.3f: %.2f us en %llu empalmes); NETO %+.3f "
	    "ms/f (%+.1f %% del hilo GPU); muestras: enteros %llu de %llu, empalmados %llu de %llu, tras empalme %llu, "
	    "dispatches %llu de %llu; atajos: srt-early %s, multi-draw %s, dispatches en parcelas %s",
	    o.busy_ms, o.wait_ms[0], o.wait_ms[1], o.wait_ms[2], o.without_ms, o.saved_ms + o.saved_disp_ms, o.accepted_f,
	    o.full_us, o.spliced_us, o.saved_disp_ms, static_cast<unsigned long long>(in.disp_accepted), o.disp_us,
	    o.cost_ms, o.open_ms, o.hold_ms, static_cast<unsigned long long>(in.hold_waits),
	    static_cast<unsigned long long>(in.holds), o.walk_ms, o.after_ms, o.after_us,
	    static_cast<unsigned long long>(in.splices), o.net_ms,
	    o.without_ms > 0 ? 100.0 * o.net_ms / o.without_ms : 0.0, static_cast<unsigned long long>(in.full_n),
	    static_cast<unsigned long long>(in.full_seen), static_cast<unsigned long long>(in.spliced_n),
	    static_cast<unsigned long long>(in.spliced_seen), static_cast<unsigned long long>(in.after_n),
	    static_cast<unsigned long long>(in.disp_n), static_cast<unsigned long long>(in.disp_seen),
	    in.srt_early ? "si" : "no", in.multi_replay ? "si" : "no", in.dispatches_on ? "si" : "no");
	return line;
}

} // namespace Weave::Balance
