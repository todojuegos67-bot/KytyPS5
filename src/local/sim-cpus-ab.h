#pragma once
// (sim-cpus-ab, 11-29) KYTY_SIM_CPUS_AB=2 (con KYTY_SIM_CPUS y KYTY_TECHO=1; solo prueba): cada ventana de 5 s de [techo]
// el proceso alterna entre la CPU simulada (A) y todas las CPUs (B), en el MISMO sitio del juego. Por que: los logs de 8 y
// de 32 hilos no son comparables (20261129-213937-383 frente a 204230-786: table_draws 3224 frente a 2313/fot, xpr_tries
// 13.6 frente a 5): otra escena. Con esto el delta B-A de render ocupado (y de >17 / >25 ms) es lo que cuesta tener solo
// esas CPUs, y las lineas [render] de cada ventana (xpr 0, native draws, region_sync_us...) dicen en que parte.
// Los pools de hilos conservan el tamano con el que se crearon (los de la CPU simulada).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/local-platform.h"
#include "local/sim-cpus.h"
#include "local/techo.h"

namespace SimCpusAb {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_SIM_CPUS_AB");
		int         m = v != nullptr && v[0] == '2' ? 2 : 0;
		if (m == 2 && (!Techo::On() || SimCpus::N() == 0)) {
			std::printf("[sim-cpus-ab] KYTY_SIM_CPUS_AB=2 necesita KYTY_SIM_CPUS y KYTY_TECHO=1: apagado\n");
			m = 0;
		}
		if (m != 0) std::printf("[sim-cpus-ab] A/B cada 5 s: A = %d CPUs simuladas, B = todas\n", SimCpus::N());
		std::fflush(stdout);
		return m;
	}();
	return mode;
}

inline std::atomic<uint32_t> g_frames {0}, g_over17 {0}, g_over25 {0};
inline std::atomic<bool>     g_ab_on {false};

inline void NoteFrame(double ms) {
	if (Mode() != 2) return;
	g_frames.fetch_add(1, std::memory_order_relaxed);
	if (ms > 17.0) g_over17.fetch_add(1, std::memory_order_relaxed);
	if (ms > 25.0) g_over25.fetch_add(1, std::memory_order_relaxed);
}

inline void Window(double busy_ms, double fps, double frames, bool keep) {
	if (Mode() != 2 || frames <= 0) return;
	const double f   = static_cast<double>(g_frames.exchange(0, std::memory_order_relaxed));
	const double p17 = f > 0 ? 100.0 * static_cast<double>(g_over17.exchange(0, std::memory_order_relaxed)) / f : 0;
	const double p25 = f > 0 ? 100.0 * static_cast<double>(g_over25.exchange(0, std::memory_order_relaxed)) / f : 0;
	const bool   was = g_ab_on.load(std::memory_order_relaxed);
	struct W { bool b; double v[3]; };
	static W      w[4096];
	static size_t k = 0;
	if (keep && k < 4096) w[k++] = {was, {busy_ms, p17, p25}};
	double delta[3] {}, ca = 0, cb = 0;
	for (int j = 0; j < 3; ++j) {
		double sum[2] {}, c[2] {};
		for (size_t i = 1; i + 1 < k; ++i)
			if (w[i - 1].b != w[i].b && w[i + 1].b != w[i].b) {
				const double d = w[i].v[j] - 0.5 * (w[i - 1].v[j] + w[i + 1].v[j]);
				sum[w[i].b ? 1 : 0] += d, c[w[i].b ? 1 : 0] += 1;
			}
		const double db = c[1] > 0 ? sum[1] / c[1] : 0, da = c[0] > 0 ? sum[0] / c[0] : 0;
		delta[j] = (c[0] > 0 && c[1] > 0) ? 0.5 * (db - da) : c[1] > 0 ? db : -da;
		ca = c[0], cb = c[1];
	}
	std::printf("[sim-cpus-ab] ventana %s: render ocupado %.2f ms, %.1f fps, >17 ms %.1f %%, >25 ms %.1f %% | ventanas A %.0f B %.0f"
	            " | delta B-A (todas - simuladas): render %+.3f ms/fot, >17 ms %+.1f, >25 ms %+.1f puntos\n",
	            was ? "B (todas las CPUs)" : "A (CPU simulada)", busy_ms, fps, p17, p25, ca, cb, delta[0], delta[1], delta[2]);
	std::fflush(stdout);
	g_ab_on.store(!was, std::memory_order_relaxed);
	LocalPlatform::SimCpusWide(!was);
}

} // namespace SimCpusAb
