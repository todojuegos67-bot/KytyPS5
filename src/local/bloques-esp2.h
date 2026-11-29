#ifndef EMULATOR_SRC_LOCAL_BLOQUES_ESP2_H_
#define EMULATOR_SRC_LOCAL_BLOQUES_ESP2_H_
// (bloques-esp2) KYTY_BLOQUES_ESP2 (ENCENDIDO por defecto; 0 apaga; 2 A/B cada 5 s bajo KYTY_TECHO=1).
// TableBlocks, V# de solo lectura special: bloques-esp solo resellaba si el mapeo no se habia movido; con mapeos que se
// mueven seguido, "resolver por: special" seguia en 1688/fot (log 20261129-191116-871, 0.678 ms de resolver). special
// existe por dos cosas: una imagen que empiece en la direccion (formateados) y el recorte del rango por el mapeo
// (ClampRangeSize). Encendido, si el mapeo se movio se vuelve a calcular el rango del V# (range_of) y, si sale el mismo
// (direccion y tamano) y no empieza ninguna imagen, se resella. El resto de la validacion (registro por region: un
// desmapeo borra buffers y mueve el registro; epoca CPU; reprueba; copia del anillo) sigue igual despues.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/techo.h"

namespace BloquesEsp2 {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_BLOQUES_ESP2");
		int         m = v != nullptr ? std::atoi(v) : 1; // encendido por defecto: B-A -1.084/-1.071 ms, 2807 de 2807 reselladas/fot (log 20261129-192351-802), sin fallos; =0 apaga
		if (m != 1 && m != 2) m = 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[bloques-esp2] KYTY_BLOQUES_ESP2=2 sin KYTY_TECHO=1: queda en 1\n");
			m = 1;
		}
		if (m != 0) {
			std::printf("[bloques-esp2] KYTY_BLOQUES_ESP2=%d (%s): reselle de V# special tras mover el mapeo si su rango no cambia\n", m,
			            m == 1 ? "encendido" : "A/B cada 5 s, B = encendido");
			std::fflush(stdout);
		}
		return m;
	}();
	return mode;
}
inline std::atomic<bool> g_ab_on {false};
inline uint64_t g_hits = 0, g_tries = 0; // (solo el hilo de render principal)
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
	std::printf("[bloques-esp2] ventana %s: render ocupado %.2f ms, %.1f fps", m == 2 ? (was ? "B (encendido)" : "A (normal)") : "encendido", busy_ms, fps);
	{
		static uint64_t lh = 0, lt = 0;
		std::printf(" | reselladas tras mapeo %.0f/fot de %.0f intentadas", static_cast<double>(g_hits - lh) / frames,
		            static_cast<double>(g_tries - lt) / frames);
		lh = g_hits, lt = g_tries;
	}
	if (m == 2) std::printf(" | ventanas A %.0f B %.0f | delta interpolado B-A %+.3f ms/fot", cnt[0], cnt[1], delta);
	std::printf("\n");
	std::fflush(stdout);
	if (m == 2) g_ab_on.store(!was, std::memory_order_relaxed);
}

} // namespace BloquesEsp2

#endif
