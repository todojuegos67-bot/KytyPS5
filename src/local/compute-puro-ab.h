#pragma once
// (compute-puro A/B, 12-11) KYTY_COMPUTE_PURO_AB=1: el CS de argumentos indirectos cs_fe938d3a2d22b5c2 (0x269ec7300,
// ~435 dispatches de 1 grupo/fot, el primero del censo "[render-nativo] fuera") en ventanas de 5 s: A = camino del
// emulador (traduccion PM4 por dispatch), B = lote nativo (renderer/computePuro.inc). Misma partida, mismo sitio.
// Linea "[compute-puro-ab] A/B acumulado: render A x ms | B y ms | B-A z ms; p99 A/B" cada 30 s (render = fotograma
// menos la espera ociosa del hilo de render, LiveControl::g_render_idle_ns, como [cull-prio]).
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace ComputePuroAb {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_COMPUTE_PURO_AB");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

[[nodiscard]] inline int64_t NowNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

constexpr uint32_t HistN = 1000; // 0.1 ms por cubo
struct Side {
	uint64_t frames = 0;
	double   frame_ms = 0, render_ms = 0;
	uint32_t hist[HistN] {}, hist_r[HistN] {};
};
struct State {
	Side    side[2];
	Side    win[2]; // (12-11) solo los ultimos 30 s (desde la linea anterior): p99 por ventana
	int     cur = 0; // 0 = A (emulador), 1 = B (nativo)
	int64_t t0 = 0, last = 0, last_report = 0, last_idle = 0;
	bool    skip = true;
};
inline State& S() {
	static State* s = new State;
	return *s;
}
// (12-11) Fotogramas vistos (hilo de render) y la linea [compute-puro] que se escribe con cada linea A/B
// (computePuro.inc la pone): antes solo salia cada 5000 dispatches nativos y, si el lote no entraba, nunca.
inline uint64_t g_frame = 0;
inline void (*g_informe)() = nullptr;

// Hilo de render: el lote nativo esta activo ahora (sin A/B: siempre).
[[nodiscard]] inline bool Nativo() noexcept { return !On() || S().cur == 1; }

inline double P99(const uint32_t* h, uint64_t n) {
	if (n == 0) return 0.0;
	const uint64_t lim = n - n / 100;
	uint64_t       acc = 0;
	for (uint32_t i = 0; i < HistN; ++i)
		if ((acc += h[i]) >= lim) return (i + 1) * 0.1;
	return 100.0;
}

inline void Report(int64_t now) {
	auto&       s = S();
	const Side& a = s.side[0];
	const Side& b = s.side[1];
	const auto  avg = [](double v, uint64_t n) { return n ? v / static_cast<double>(n) : 0.0; };
	const double ra = avg(a.render_ms, a.frames), rb = avg(b.render_ms, b.frames);
	std::printf("[compute-puro-ab] A/B acumulado (A = emulador, B = cs_fe938d3a2d22b5c2 nativo en lote): render A %.3f ms | B %.3f ms | "
	            "B-A %+.3f ms (%llu/%llu fot); fotograma A %.2f | B %.2f ms; p99 fotograma A %.1f | B %.1f; p99 render A %.1f | B %.1f\n",
	            ra, rb, rb - ra, static_cast<unsigned long long>(a.frames), static_cast<unsigned long long>(b.frames),
	            avg(a.frame_ms, a.frames), avg(b.frame_ms, b.frames), P99(a.hist, a.frames), P99(b.hist, b.frames),
	            P99(a.hist_r, a.frames), P99(b.hist_r, b.frames));
	const Side& wa = s.win[0];
	const Side& wb = s.win[1];
	std::printf("[compute-puro-ab] ultimos 30 s: render A %.3f | B %.3f ms | B-A %+.3f (%llu/%llu fot); p99 render A %.1f | B %.1f | "
	            "B-A %+.1f; p99 fotograma A %.1f | B %.1f\n",
	            avg(wa.render_ms, wa.frames), avg(wb.render_ms, wb.frames), avg(wb.render_ms, wb.frames) - avg(wa.render_ms, wa.frames),
	            static_cast<unsigned long long>(wa.frames), static_cast<unsigned long long>(wb.frames), P99(wa.hist_r, wa.frames),
	            P99(wb.hist_r, wb.frames), P99(wb.hist_r, wb.frames) - P99(wa.hist_r, wa.frames), P99(wa.hist, wa.frames),
	            P99(wb.hist, wb.frames));
	s.win[0] = Side {}, s.win[1] = Side {};
	if (g_informe != nullptr) g_informe();
	std::fflush(stdout);
	s.last_report = now;
}

// Hilo de render, en cada frontera de fotograma.
inline void OnFrame(int64_t idle_ns) {
	if (!On()) return;
	auto&         s   = S();
	const int64_t now = NowNs();
	if (s.t0 == 0) {
		s.t0 = s.last = s.last_report = now, s.last_idle = idle_ns;
		std::printf("[compute-puro-ab] KYTY_COMPUTE_PURO_AB=1: ventanas de 5 s A (emulador) / B (nativo en lote)\n");
		std::fflush(stdout);
		return;
	}
	const double frame = static_cast<double>(now - s.last) / 1e6;
	const double idle  = static_cast<double>(idle_ns - s.last_idle) / 1e6;
	s.last = now, s.last_idle = idle_ns;
	if (!s.skip && frame > 0 && frame < 1000) {
		Side&        x = s.side[s.cur];
		const double r = frame - (idle > 0 ? idle : 0);
		++x.frames, x.frame_ms += frame, x.render_ms += r;
		const auto i = static_cast<uint32_t>(frame * 10.0);
		const auto j = static_cast<uint32_t>((r > 0 ? r : 0) * 10.0);
		++x.hist[i < HistN ? i : HistN - 1];
		++x.hist_r[j < HistN ? j : HistN - 1];
		Side& w = s.win[s.cur];
		++w.frames, w.frame_ms += frame, w.render_ms += r;
		++w.hist[i < HistN ? i : HistN - 1];
		++w.hist_r[j < HistN ? j : HistN - 1];
	}
	++g_frame;
	s.skip       = false;
	const int nc = static_cast<int>(((now - s.t0) / 5'000'000'000ll) & 1);
	if (nc != s.cur) s.cur = nc, s.skip = true;
	if (now - s.last_report >= 30'000'000'000ll) Report(now);
}

} // namespace ComputePuroAb
