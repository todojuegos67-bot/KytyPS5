#ifndef EMULATOR_SRC_LOCAL_BLOQUES_ESP_H_
#define EMULATOR_SRC_LOCAL_BLOQUES_ESP_H_
// (bloques-esp) KYTY_BLOQUES_ESP (ENCENDIDO por defecto; 0 apaga; 2 A/B cada 5 s bajo KYTY_TECHO=1).
// TableBlocks, V# de solo lectura "special" (formateados, o recortados por el mapeo): su entrada held caia entera cada
// vez que se movia table.special_generation, que sube con CUALQUIER imagen nueva (StartEpoch) o con un cambio de mapeo:
// "resolver por: special" 534-776/fot (log 20261128-212628-274), cada uno una copia al anillo o un ObtainBuffer.
// Encendido: si desde que se resolvio NO cambio el mapeo (special >= la generacion del ultimo cambio de mapeo), lo unico
// que pudo cambiar es que empiece una imagen en su direccion: se pregunta eso (image_starts, memo por StartEpoch) y, si
// no, se resella. El resto de su validacion (registro, epoca CPU, reprueba, copia del anillo) sigue igual despues.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/techo.h"

namespace BloquesEsp {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_BLOQUES_ESP");
		int         m = v != nullptr ? std::atoi(v) : 1; // encendido por defecto: B-A -0.80/-0.72/-0.68 ms (log 20261128-214004-485), sin fallos; =0 apaga
		if (m != 1 && m != 2) m = 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[bloques-esp] KYTY_BLOQUES_ESP=2 sin KYTY_TECHO=1: queda en 1\n");
			m = 1;
		}
		if (m != 0) {
			std::printf("[bloques-esp] KYTY_BLOQUES_ESP=%d (%s): reselle de V# special sin imagen nueva ni mapeo en TableBlocks\n", m,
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
	std::printf("[bloques-esp] ventana %s: render ocupado %.2f ms, %.1f fps", m == 2 ? (was ? "B (encendido)" : "A (normal)") : "encendido", busy_ms, fps);
	if (m == 2) std::printf(" | ventanas A %.0f B %.0f | delta interpolado B-A %+.3f ms/fot", cnt[0], cnt[1], delta);
	std::printf("\n");
	std::fflush(stdout);
	if (m == 2) g_ab_on.store(!was, std::memory_order_relaxed);
}

} // namespace BloquesEsp

#endif
