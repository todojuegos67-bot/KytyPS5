#ifndef EMULATOR_SRC_LOCAL_PUTIN_MUERTAS_H_
#define EMULATOR_SRC_LOCAL_PUTIN_MUERTAS_H_
// (putin-muertas) KYTY_PUTIN_MUERTAS (apagado por defecto; 1 encendido; 2 A/B cada 5 s bajo KYTY_TECHO=1).
// BufferCache::ReadMemory (lectura de vuelta del hilo del juego): tras la copia, el hilo del juego aplicaba
// (PageManager::ApplyDeferredReleases) las liberaciones diferidas de TODAS las paginas de la ventana de la lectura
// (449-575 muertas + 319-402 vivas por fotograma, log 20261129-005904-283), "put-in de guardados" 2.5-3.5 ms/fot.
// Encendido, las paginas que RECICLADO sabe muertas (FaltasReciclado::PageDead: todo lo que la GPU escribio en ellas
// se reservo de nuevo despues) se dejan diferidas: las aplica el hilo de liberacion (KYTY_RAIZ_RELEASE_LAZY apagado),
// o una falta sobre ellas antes de nada (ApplyDeferredReleaseAt). Una liberacion solo quita proteccion: tarde no
// esconde ninguna escritura (pageManager.h, raiz8). El rango pedido por la lectura se aplica siempre.
// Ghidra: el sitio mayor, 0x812046 en FUN_00811f60 = TaggedFrameAllocator (DefaultTagg), escribe el enlace de su lista
// libre en un bloque reciclado: memoria cuyo contenido de GPU ya no se lee.
// Medida (solo TECHO, 1 de cada 8 lecturas): ciclos del put-in sin el recorrido de PageDead, y paginas dejadas.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/techo.h"

namespace PutinMuertas {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_PUTIN_MUERTAS");
		int         m = v != nullptr ? std::atoi(v) : 0;
		if (m != 1 && m != 2) m = 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[putin-muertas] KYTY_PUTIN_MUERTAS=2 sin KYTY_TECHO=1: queda en 1\n");
			m = 1;
		}
		if (m != 0) {
			std::printf("[putin-muertas] KYTY_PUTIN_MUERTAS=%d (%s): put-in de paginas muertas al hilo de liberacion\n", m,
			            m == 1 ? "encendido" : "A/B cada 5 s, B = encendido");
			std::fflush(stdout);
		}
		return m;
	}();
	return mode;
}
inline std::atomic<bool> g_ab_on {false};
inline std::atomic<uint64_t> g_cyc {0}, g_n {0}, g_left {0}, g_applied {0};
[[nodiscard]] inline bool Active() {
	const int m = Mode();
	return m == 1 || (m == 2 && g_ab_on.load(std::memory_order_relaxed));
}

// Ventana de 5 s de [techo] (como BloquesRapido::Window).
inline void Window(double busy_ms, double fps, double frames, bool keep, double ms_cyc) {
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
	std::printf("[putin-muertas] ventana %s: fotograma %.2f ms, %.1f fps", m == 2 ? (was ? "B (encendido)" : "A (normal)") : "encendido", busy_ms, fps);
	{
		static uint64_t lc = 0, ln = 0, ll = 0, la = 0;
		const uint64_t  c = g_cyc.load(), n = g_n.load(), l = g_left.load(), ap = g_applied.load();
		const double    tsc_ms = ms_cyc;
		std::printf(" | put-in (1/8, x8): %.3f ms/fot en %.1f lecturas/fot; paginas dejadas %.0f/fot aplicadas %.0f/fot",
		            static_cast<double>(c - lc) * 8.0 * tsc_ms / frames, static_cast<double>(n - ln) * 8.0 / frames,
		            static_cast<double>(l - ll) * 8.0 / frames, static_cast<double>(ap - la) * 8.0 / frames);
		lc = c, ln = n, ll = l, la = ap;
	}
	if (m == 2) std::printf(" | ventanas A %.0f B %.0f | delta interpolado B-A %+.3f ms/fot", cnt[0], cnt[1], delta);
	std::printf("\n");
	std::fflush(stdout);
	if (m == 2) g_ab_on.store(!was, std::memory_order_relaxed);
}

} // namespace PutinMuertas

#endif
