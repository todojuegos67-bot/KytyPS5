#ifndef EMULATOR_SRC_LOCAL_BLOQUES_DEDUP_H_
#define EMULATOR_SRC_LOCAL_BLOQUES_DEDUP_H_
// (bloques-dedup) KYTY_BLOQUES_DEDUP (ENCENDIDO por defecto; 0 apaga; 2 A/B cada 5 s bajo KYTY_TECHO=1).
// TableBlocks: cada etapa copiaba su bloque (V# resueltos + slots) al anillo de subida: 6-7k copias/fot, 0.35-0.39 ms
// ([bloques-sub] copia bloque, log 20261128-214004-485). Encendido, un bloque identico (XXH3 64 de sus bytes + tamano
// + sus primeros 8 dwords guardados aqui, sin leer el anillo write-combined) a uno ya copiado EN EL MISMO ENVIO (tick:
// el anillo guarda lo copiado hasta que la GPU acaba ese envio, como TableXpr::RingCopy) y con la misma base del anillo
// usa su direccion: la GPU lee los mismos bytes. Solo el hilo de render principal, sin especulacion.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/techo.h"

namespace BloquesDedup {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_BLOQUES_DEDUP");
		int         m = v != nullptr ? std::atoi(v) : 1; // encendido por defecto: B-A -0.414/-0.377 ms, 1623 de 5804 bloques compartidos/fot (log 20261129-191116-871), sin fallos; =0 apaga
		if (m != 1 && m != 2) m = 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[bloques-dedup] KYTY_BLOQUES_DEDUP=2 sin KYTY_TECHO=1: queda en 1\n");
			m = 1;
		}
		if (m != 0) {
			std::printf("[bloques-dedup] KYTY_BLOQUES_DEDUP=%d (%s): bloques identicos del mismo envio compartidos en el anillo\n", m,
			            m == 1 ? "encendido" : "A/B cada 5 s, B = encendido");
			std::fflush(stdout);
		}
		return m;
	}();
	return mode;
}
inline std::atomic<bool> g_ab_on {false};
struct Slot {
	uint64_t hash = 0, tick = UINT64_MAX, base = 0, device = 0;
	uint32_t bytes = 0;
	uint32_t head[8] {};
};
inline constexpr uint32_t Slots = 2048;
inline Slot               g_slots[Slots]; // (solo el hilo de render principal)
inline uint64_t           g_hits = 0, g_tries = 0; // (idem)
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
	std::printf("[bloques-dedup] ventana %s: render ocupado %.2f ms, %.1f fps", m == 2 ? (was ? "B (encendido)" : "A (normal)") : "encendido", busy_ms, fps);
	{
		static uint64_t lh = 0, lt = 0;
		std::printf(" | bloques compartidos %.0f/fot de %.0f", static_cast<double>(g_hits - lh) / frames,
		            static_cast<double>(g_tries - lt) / frames);
		lh = g_hits, lt = g_tries;
	}
	if (m == 2) std::printf(" | ventanas A %.0f B %.0f | delta interpolado B-A %+.3f ms/fot", cnt[0], cnt[1], delta);
	std::printf("\n");
	std::fflush(stdout);
	if (m == 2) g_ab_on.store(!was, std::memory_order_relaxed);
}

} // namespace BloquesDedup

#endif
