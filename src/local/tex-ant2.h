#ifndef EMULATOR_SRC_LOCAL_TEX_ANT2_H_
#define EMULATOR_SRC_LOCAL_TEX_ANT2_H_
// (tex-ant2) KYTY_TEX_ANT2 (apagado por defecto; 1 encendido; 2 A/B cada 5 s bajo KYTY_TECHO=1, sobre el fotograma).
// tex-anticipada no creaba nada: log 20261129-212754-887 "no legibles por: puntero 0, base 0 622, base fuera de
// VirtualMemo 496". Ghidra eboot+0x8fe750 (fabrica de CTexture): en la rama que pide la memoria a otro gestor
// (FUN_00ac4980 + FUN_008fedc0, streaming) lVar12 = 0 y al final escribe this+0xbc = 0>>8: la base llega DESPUES
// (cuando llega la memoria); en la otra rama la base sale de FUN_007f9f70 (VirtualMemo). Encendido:
//  - (base 0: el reencolado se quito; 0 legibles tras 64 vueltas, log 20261129-221033-345: la base no llega a +0xbc)
//  - base fuera de VirtualMemo pero en la memoria del juego (0x0200000000-0x1400000000: flexible, gpupage...): se acepta
//    (se resuelve por el mismo camino que un draw, ResolveTextureUncached);
//  - la cola se vacia tambien antes de cada dispatch (con sus mismas puertas de tiempo y presupuesto), no solo de draws:
//    el pico de 403 ms lo pidio un compute (rebind_images 175 ms).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/techo.h"

namespace TexAnt2 {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_TEX_ANT2");
		int         m = v != nullptr ? std::atoi(v) : 0;
		if (m != 1 && m != 2) m = 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[tex-ant2] KYTY_TEX_ANT2=2 sin KYTY_TECHO=1: queda en 1\n");
			m = 1;
		}
		if (m != 0) {
			std::printf("[tex-ant2] KYTY_TEX_ANT2=%d (%s): reintento de base 0, rangos del juego y vaciado antes de dispatches\n", m,
			            m == 1 ? "encendido" : "A/B cada 5 s, B = encendido");
			std::fflush(stdout);
		}
		return m;
	}();
	return mode;
}
inline std::atomic<bool> g_ab_on {false};
inline std::atomic<uint64_t> g_hits {0}, g_tries {0}; // (reintentos que acabaron legibles / reencolados)
[[nodiscard]] inline bool Active() {
	const int m = Mode();
	return m == 1 || (m == 2 && g_ab_on.load(std::memory_order_relaxed));
}

// Ventana de 5 s de [techo] (como BloquesRapido::Window).
inline void Window(double busy_ms, double fps, double frames, bool keep) {
	const int m = Mode();
	if ((m == 0 && !Techo::On()) || frames <= 0) return;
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
	std::printf("[tex-ant2] ventana %s: render ocupado %.2f ms, %.1f fps", m == 2 ? (was ? "B (encendido)" : "A (normal)") : "encendido", busy_ms, fps);
	{
		static uint64_t lh = 0, lt = 0;
		std::printf(" | reintentos legibles %.0f/fot de %.0f reencolados", static_cast<double>(g_hits.load() - lh) / frames,
		            static_cast<double>(g_tries.load() - lt) / frames);
		lh = g_hits.load(), lt = g_tries.load();
	}
	if (m == 2) std::printf(" | ventanas A %.0f B %.0f | delta interpolado B-A %+.3f ms/fot", cnt[0], cnt[1], delta);
	std::printf("\n");
	std::fflush(stdout);
	if (m == 2) g_ab_on.store(!was, std::memory_order_relaxed);
}

} // namespace TexAnt2

#endif
