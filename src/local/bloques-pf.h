#ifndef EMULATOR_SRC_LOCAL_BLOQUES_PF_H_
#define EMULATOR_SRC_LOCAL_BLOQUES_PF_H_
// (bloques-pf) KYTY_BLOQUES_PF (apagado por defecto; 1 encendido; 2 A/B cada 5 s bajo KYTY_TECHO=1).
// TableBlocks: leer la entrada held de cada V# de solo lectura (TableXpr::resolved, 65536 x 64 B = 4 MiB, dispersa)
// costaba ~50-90 ns por V# ([bloques-sub] leidos-held 2.4-2.8 ms para 27-31k/fot, log 20261128-205626-998): una falta
// de cache por entrada. Encendido, al empezar cada etapa se piden a memoria (prefetch) todas sus entradas held, antes
// de la pasada de los escritos: las faltas se solapan entre si y con esa pasada. No cambia ningun dato ni decision.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <xmmintrin.h>

#include "local/techo.h"

namespace BloquesPf {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_BLOQUES_PF");
		int         m = v != nullptr ? std::atoi(v) : 0;
		if (m != 1 && m != 2) m = 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[bloques-pf] KYTY_BLOQUES_PF=2 sin KYTY_TECHO=1: queda en 1\n");
			m = 1;
		}
		if (m != 0) {
			std::printf("[bloques-pf] KYTY_BLOQUES_PF=%d (%s): prefetch de las entradas held de TableBlocks\n", m,
			            m == 1 ? "encendido" : "A/B cada 5 s, B = encendido");
			std::fflush(stdout);
		}
		return m;
	}();
	return mode;
}
inline std::atomic<bool> g_ab_on {false};
[[nodiscard]] inline bool Active() {
	const int m = Mode();
	return m == 1 || (m == 2 && g_ab_on.load(std::memory_order_relaxed));
}
inline void Prefetch(const void* p) { _mm_prefetch(static_cast<const char*>(p), _MM_HINT_T0); }

// Ventana de 5 s de [techo] (como BloquesRapido::Window).
inline void Window(double busy_ms, double fps, double frames, bool keep) {
	const int m = Mode();
	if (m == 0 || frames <= 0) return;
	const bool was = g_ab_on.load(std::memory_order_relaxed);
	double     delta = 0, cnt[2] {};
	if (m == 2) {
		struct W {
			bool   b;
			double busy;
		};
		static W      w[4096];
		static size_t k = 0;
		if (keep && k < 4096) w[k++] = {was, busy_ms};
		double sum[2] {};
		for (size_t i = 1; i + 1 < k; ++i)
			if (w[i - 1].b != w[i].b && w[i + 1].b != w[i].b) {
				const double d = w[i].busy - 0.5 * (w[i - 1].busy + w[i + 1].busy);
				sum[w[i].b ? 1 : 0] += d, cnt[w[i].b ? 1 : 0] += 1;
			}
		const double db = cnt[1] > 0 ? sum[1] / cnt[1] : 0, da = cnt[0] > 0 ? sum[0] / cnt[0] : 0;
		delta = (cnt[0] > 0 && cnt[1] > 0) ? 0.5 * (db - da) : cnt[1] > 0 ? db : -da;
	}
	std::printf("[bloques-pf] ventana %s: render ocupado %.2f ms, %.1f fps", m == 2 ? (was ? "B (encendido)" : "A (normal)") : "encendido", busy_ms, fps);
	if (m == 2) std::printf(" | ventanas A %.0f B %.0f | delta interpolado B-A %+.3f ms/fot", cnt[0], cnt[1], delta);
	std::printf("\n");
	std::fflush(stdout);
	if (m == 2) g_ab_on.store(!was, std::memory_order_relaxed);
}

} // namespace BloquesPf

#endif
