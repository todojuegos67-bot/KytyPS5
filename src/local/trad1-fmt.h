#ifndef EMULATOR_SRC_LOCAL_TRAD1_FMT_H_
#define EMULATOR_SRC_LOCAL_TRAD1_FMT_H_
// (trad1-fmt) KYTY_TRAD1_FMT (apagado por defecto; 1 encendido; 2 A/B cada 5 s bajo KYTY_TECHO=1).
// TableBlocks, V# escritos FORMATEADOS de otro envio: 850-960/fot seguian yendo a ObtainBuffer (0.29-0.33 ms, log
// 20261129-005904-283) porque el atajo trad1 (Trad1RenoteWritten) era solo para los sin formato. En ObtainBuffer la
// escritura no depende de is_texel_buffer (SynchronizeBuffer solo lo mira en lecturas: bufferCache.cpp
// SynchronizeBuffer, ramas !is_written; la memo de escritura solo lo usa como clave). Encendido, los formateados usan
// el mismo atajo con las mismas pruebas (registro, buffer vivo, cobertura) y SIGUEN llamando a InvalidateMemoryFromGPU.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/techo.h"

namespace Trad1Fmt {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_TRAD1_FMT");
		int         m = v != nullptr ? std::atoi(v) : 0;
		if (m != 1 && m != 2) m = 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[trad1-fmt] KYTY_TRAD1_FMT=2 sin KYTY_TECHO=1: queda en 1\n");
			m = 1;
		}
		if (m != 0) {
			std::printf("[trad1-fmt] KYTY_TRAD1_FMT=%d (%s): atajo trad1 tambien para V# escritos formateados\n", m,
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
	std::printf("[trad1-fmt] ventana %s: render ocupado %.2f ms, %.1f fps", m == 2 ? (was ? "B (encendido)" : "A (normal)") : "encendido", busy_ms, fps);
	if (m == 2) std::printf(" | ventanas A %.0f B %.0f | delta interpolado B-A %+.3f ms/fot", cnt[0], cnt[1], delta);
	std::printf("\n");
	std::fflush(stdout);
	if (m == 2) g_ab_on.store(!was, std::memory_order_relaxed);
}

} // namespace Trad1Fmt

#endif
