#pragma once
// (hilo-prio, 11-29) KYTY_HILO_PRIO: Kyty.Upload y Kyty.Record (los dos hilos que el render espera cada fotograma) en
// prioridad ABOVE_NORMAL en vez de NORMAL. Log 20261129-203947-818 (CPU simulada 4c/8h, KYTY_SIM_CPUS=8): el render
// espera a las subidas 5.09 ms/fot ("[techo] fase esperas de subida") y al worker de grabacion 1.64 ms/fot, frente a
// 0.33-0.46 ms/fot de subidas con las 32 CPUs (logs 204230-786, 204457-907, 202113-214), con 0.8-2.7 de 8 CPUs libres
// ("Spin gate: ... stop spinning"): los workers esperan turno detras de los hilos del juego (BPE JobWorkerThread,
// FUN_00833830, cuantos fija el juego) a su misma prioridad. Solo trabajan lo que el render les da (su CPU esta acotada
// por el trabajo del fotograma), asi que la prioridad no les da mas trabajo, solo turno antes.
// RIESGO medido antes (async-upload.h Help): con 4 CPUs, los trabajos de subida a la prioridad del render (HIGHEST)
// dejaron sin CPU a los hilos del juego (fotogramas de 100-500 ms). ABOVE_NORMAL esta por debajo; por eso solo A/B:
//   0 (por defecto) como antes; 1 siempre; 2 A/B cada ventana de 5 s de [techo] (KYTY_TECHO=1) con delta interpolado
//   B-A de render ocupado Y de fotogramas de mas de 17 / 25 ms (regla: no puede haber tirones).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/local-platform.h"
#include "local/techo.h"

namespace HiloPrio {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_HILO_PRIO");
		int         m = v != nullptr ? std::atoi(v) : 0;
		if (m != 1 && m != 2) m = 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[hilo-prio] KYTY_HILO_PRIO=2 sin KYTY_TECHO=1: apagado\n");
			m = 0;
		}
		if (m != 0)
			std::printf("[hilo-prio] KYTY_HILO_PRIO=%d: Kyty.Upload y Kyty.Record en ABOVE_NORMAL (%s)\n", m,
			            m == 1 ? "siempre" : "A/B cada 5 s, B = encima de lo normal");
		std::fflush(stdout);
		return m;
	}();
	return mode;
}

inline std::atomic<uint32_t> g_upload {0}, g_record {0}; // (ids de los hilos)
inline std::atomic<bool>     g_ab_on {false};
inline std::atomic<uint32_t> g_frames {0}, g_over17 {0}, g_over25 {0};

inline void Apply(bool above) {
	for (const auto* id: {&g_upload, &g_record}) LocalPlatform::SetThreadAboveNormal(id->load(std::memory_order_relaxed), above);
}
// El hilo que se registra (al empezar su Run): `upload` Kyty.Upload, si no Kyty.Record.
inline void Register(bool upload) {
	if (Mode() == 0) return;
	(upload ? g_upload : g_record).store(LocalPlatform::ThreadId(), std::memory_order_relaxed);
	Apply(Mode() == 1 || g_ab_on.load(std::memory_order_relaxed));
}
// Hilo de render, cada fotograma (flip a flip).
inline void NoteFrame(double ms) {
	if (Mode() != 2) return;
	g_frames.fetch_add(1, std::memory_order_relaxed);
	if (ms > 17.0) g_over17.fetch_add(1, std::memory_order_relaxed);
	if (ms > 25.0) g_over25.fetch_add(1, std::memory_order_relaxed);
}

// Ventana de 5 s de [techo] (hilo del informe).
inline void Window(double busy_ms, double fps, double frames, bool keep) {
	if (Mode() != 2 || frames <= 0) return;
	const double f   = static_cast<double>(g_frames.exchange(0, std::memory_order_relaxed));
	const double o17 = static_cast<double>(g_over17.exchange(0, std::memory_order_relaxed));
	const double o25 = static_cast<double>(g_over25.exchange(0, std::memory_order_relaxed));
	const double p17 = f > 0 ? 100.0 * o17 / f : 0, p25 = f > 0 ? 100.0 * o25 / f : 0;
	const bool   was = g_ab_on.load(std::memory_order_relaxed);
	struct W { bool b; double v[3]; };
	static W      w[4096];
	static size_t k = 0;
	if (keep && k < 4096) w[k++] = {was, {busy_ms, p17, p25}};
	double delta[3] {}, cnt[2] {};
	for (int j = 0; j < 3; ++j) {
		double sum[2] {}, c[2] {};
		for (size_t i = 1; i + 1 < k; ++i)
			if (w[i - 1].b != w[i].b && w[i + 1].b != w[i].b) {
				const double d = w[i].v[j] - 0.5 * (w[i - 1].v[j] + w[i + 1].v[j]);
				sum[w[i].b ? 1 : 0] += d, c[w[i].b ? 1 : 0] += 1;
			}
		const double db = c[1] > 0 ? sum[1] / c[1] : 0, da = c[0] > 0 ? sum[0] / c[0] : 0;
		delta[j] = (c[0] > 0 && c[1] > 0) ? 0.5 * (db - da) : c[1] > 0 ? db : -da;
		cnt[0] = c[0], cnt[1] = c[1];
	}
	std::printf("[hilo-prio] ventana %s: render ocupado %.2f ms, %.1f fps, >17 ms %.1f %%, >25 ms %.1f %% | ventanas A %.0f B %.0f"
	            " | delta interpolado B-A: render %+.3f ms/fot, >17 ms %+.1f puntos, >25 ms %+.1f puntos (negativo = mejor)\n",
	            was ? "B (encima de lo normal)" : "A (normal)", busy_ms, fps, p17, p25, cnt[0], cnt[1], delta[0], delta[1], delta[2]);
	std::fflush(stdout);
	g_ab_on.store(!was, std::memory_order_relaxed);
	Apply(!was);
}

} // namespace HiloPrio
