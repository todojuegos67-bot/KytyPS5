#ifndef EMULATOR_SRC_LOCAL_BLOQUES_SUB_H_
#define EMULATOR_SRC_LOCAL_BLOQUES_SUB_H_
// (bloques-sub) TableBlocks (table-xpr.inc; fase 6 de los dispatches de tabla y 13 de los draws).
// 1) Medida (solo KYTY_TECHO=1, 1 de cada 8 V# con rdtsc, escalado x8): ms/fot por subpaso: V# escritos (memo /
//    atajo trad1 / ObtainBuffer), V# leidos tomados del held, reprueba, resolucion (copia al anillo / ObtainBuffer) y
//    la copia final del bloque al anillo; y por que se resuelve (palabras nuevas, special, registro, reprueba fallida).
// 2) Mejora KYTY_BLOQUES_SUB (apagado por defecto; 1 encendido; 2 A/B cada 5 s bajo KYTY_TECHO=1): la memo de V#
//    escritos (TableXpr::written) era directa de 1024 entradas para ~5100 V# escritos/fot: "pruebas_V#_rehechas
//    palabras=1548/fot" ([trad1]); una colision tira una prueba viva del mismo tick y el V# vuelve al atajo trad1 o a
//    ObtainBuffer (2.2 us). Encendido usa 4096 entradas (mismas comprobaciones por uso: solo cambia donde vive).
//    Contador "expulsadas vivas": colisiones que tiraron una memo valida del mismo tick (lo que la mejora recupera).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

#include "local/reent.h"
#include "local/techo.h"

namespace BloquesSub {

inline constexpr uint32_t BigEntries   = 4096;
inline constexpr uint32_t SmallEntries = 1024;

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_BLOQUES_SUB");
		int         m = v != nullptr ? std::atoi(v) : 0;
		if (m != 1 && m != 2) m = 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[bloques-sub] KYTY_BLOQUES_SUB=2 sin KYTY_TECHO=1: queda en 1\n");
			m = 1;
		}
		if (m != 0) {
			std::printf("[bloques-sub] KYTY_BLOQUES_SUB=%d (%s): memo de V# escritos de %u entradas (antes %u)\n", m,
			            m == 1 ? "encendido" : "A/B cada 5 s, B = encendido", BigEntries, SmallEntries);
			std::fflush(stdout);
		}
		return m;
	}();
	return mode;
}
inline std::atomic<bool> g_ab_on {false};
[[nodiscard]] inline uint32_t WrittenMask() {
	const int m = Mode();
	return (m == 1 || (m == 2 && g_ab_on.load(std::memory_order_relaxed))) ? BigEntries - 1 : SmallEntries - 1;
}

struct Tag;
enum Cell : uint32_t {
	// ciclos muestreados (x8 al informar)
	YWritten, YRead, YReprove, YResolveRing, YResolveObtain, YBlockCopy,
	// cuentas exactas
	NWritten, NWrittenObtain, NRead, NReprove, NResolve, NResolveRing, NResolveObtain, NBlocks,
	NWhyWords, NWhySpecial, NWhyRegistration, NWhyReproveFail, NWhyRingCopy,
	NResets, NEvictedLive,
	NCells
};
inline void Count(Cell c, uint64_t v = 1) { Reent::Add<Tag, NCells>(c, v); }

// Muestreo: 1 de cada 8 usos (por hilo), solo con KYTY_TECHO=1.
[[nodiscard]] inline bool Sample(Cell c) {
	if (!Techo::On()) return false;
	thread_local uint32_t n[NCells] {}; // (por celda: sin aliasing entre temporizadores anidados)
	return (++n[c] & 7u) == 0;
}
struct Timer {
	Cell     cell;
	uint64_t start;
	explicit Timer(Cell c): cell(c), start(Sample(c) ? __rdtsc() : 0) {}
	~Timer() {
		if (start != 0) Count(cell, __rdtsc() - start);
	}
	Timer(const Timer&)            = delete;
	Timer& operator=(const Timer&) = delete;
};

// Ventana de 5 s de [techo] (como BloquesChk::Window).
inline void Window(double busy_ms, double fps, double frames, bool keep, double ns_per_cycle) {
	if (!Techo::On() || frames <= 0) return;
	const int m = Mode();
	uint64_t  c[NCells];
	Reent::Take<Tag, NCells>(c);
	const bool was   = g_ab_on.load(std::memory_order_relaxed);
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
	const auto ms = [&](Cell y) { return static_cast<double>(c[y]) * 8.0 * ns_per_cycle / frames / 1e6; };
	const auto pf = [&](Cell n) { return static_cast<double>(c[n]) / frames; };
	std::printf("[bloques-sub] ventana %s: render ocupado %.2f ms, %.1f fps | ms/fot (muestreo 1/8): escritos %.3f (%.0f, "
	            "obtain %.0f) leidos-held %.3f (%.0f) reprueba %.3f (%.0f) resolver total %.3f (%.0f; anillo %.0f) de ello obtain "
	            "%.3f (%.0f) copia bloque %.3f (%.0f) | resolver por: palabras %.0f special %.0f registro %.0f "
	            "reprueba %.0f copia-anillo %.0f | memo escritos: rehechas %.0f expulsadas vivas %.0f",
	            m == 2 ? (was ? "B (encendido)" : "A (normal)") : m == 1 ? "encendido" : "apagado", busy_ms, fps,
	            ms(YWritten), pf(NWritten), pf(NWrittenObtain), ms(YRead), pf(NRead), ms(YReprove), pf(NReprove),
	            ms(YResolveRing), pf(NResolve), pf(NResolveRing), ms(YResolveObtain), pf(NResolveObtain), ms(YBlockCopy), pf(NBlocks),
	            pf(NWhyWords), pf(NWhySpecial), pf(NWhyRegistration), pf(NWhyReproveFail), pf(NWhyRingCopy),
	            pf(NResets), pf(NEvictedLive));
	if (m == 2) std::printf(" | ventanas A %.0f B %.0f | delta interpolado B-A %+.3f ms/fot", cnt[0], cnt[1], delta);
	std::printf("\n");
	std::fflush(stdout);
	if (m == 2) g_ab_on.store(!was, std::memory_order_relaxed);
}

} // namespace BloquesSub

#endif
