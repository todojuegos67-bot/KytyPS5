#ifndef EMULATOR_SRC_LOCAL_BLOQUES_SUB_H_
#define EMULATOR_SRC_LOCAL_BLOQUES_SUB_H_
// (bloques-sub) TableBlocks (table-xpr.inc; fase 6 de los dispatches de tabla y 13 de los draws).
// 1) Medida (solo KYTY_TECHO=1, 1 de cada 8 V# con rdtsc, escalado x8): ms/fot por subpaso: V# escritos (memo /
//    atajo trad1 / ObtainBuffer), V# leidos tomados del held, reprueba, resolucion (copia al anillo / ObtainBuffer) y
//    la copia final del bloque al anillo; y por que se resuelve (palabras nuevas, special, registro, reprueba fallida).
// 2) (La memo de escritos de 4096 entradas se retiro: expulsadas vivas 18-20/fot, log 20261128-205626-998.)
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

struct Tag;
enum Cell : uint32_t {
	// ciclos muestreados (x8 al informar)
	YWritten, YRead, YReprove, YResolveRing, YResolveObtain, YBlockCopy,
	// cuentas exactas
	NWritten, NWrittenObtain, NRead, NReprove, NResolve, NResolveRing, NResolveObtain, NBlocks,
	NWhyWords, NWhySpecial, NWhyRegistration, NWhyReproveFail, NWhyRingCopy,
	NResets, NEvictedLive,
	// (obtain de escritos) por que no hubo atajo, y sus ciclos muestreados
	NObFormatted, NObRole, NObSpec, NObLane, NObMemoOff, NObTrad1Miss, YObFormatted, YObPlain,
	// (copia del anillo held que no vale) por que: rol/especulacion, epoca de observacion, epoca CPU, pagina GPU
	NRcOwn, NRcObservation, NRcCpu, NRcGpu,
	// (evaluar) TableEvaluate entero y sus partes; TableGather (ciclos 1/8 + llamadas)
	YEvTotal, YEvRead, YEvLocate, YEvOperands, YEvIndirect, YGather, NEvTotal, NEvRead, NEvLocate, NEvOperands, NEvIndirect,
	NGather,
	// (emision de dispatches de tabla) binds del mismo pipeline / set que el anterior en el mismo command buffer
	NDispBinds, NDispSamePipe, NDispSameSet,
	// (eval-repite) evaluaciones con el mismo programa y los mismos datos de usuario que una anterior del fotograma / la ultima
	NEvRepFrame, NEvRepLast,
	NCells
};
inline void Count(Cell c, uint64_t v = 1) { Reent::Add<Tag, NCells>(c, v); }
// (eval-repite, solo TECHO) clave = par + datos de usuario de cada etapa; tabla directa de 4096 por hilo con el fotograma.
inline void NoteEvalKey(uint64_t key, uint64_t frame) {
	struct E {
		uint64_t key = 0, frame = ~0ull;
	};
	thread_local E      t[4096];
	thread_local uint64_t last = 0;
	auto&                 e    = t[(key * 0x9e3779b97f4a7c15ull) >> 52];
	if (e.key == key && e.frame == frame) Count(NEvRepFrame);
	if (key == last) Count(NEvRepLast);
	e = {key, frame}, last = key;
}

// Muestreo: 1 de cada 8 usos (por hilo), solo con KYTY_TECHO=1.
[[nodiscard]] inline bool Sample(Cell c) {
	if (!Techo::On()) return false;
	thread_local uint32_t n[NCells] {}; // (por celda: sin aliasing entre temporizadores anidados)
	return (++n[c] & 7u) == 0;
}
// Temporizador que tambien cuenta la llamada (solo TECHO).
struct CountedTimer {
	Cell     cell, count;
	uint64_t start;
	CountedTimer(Cell c, Cell n): cell(c), count(n), start(0) {
		if (!Techo::On()) return;
		Count(n);
		if (Sample(c)) start = __rdtsc();
	}
	~CountedTimer() {
		if (start != 0) Count(cell, __rdtsc() - start);
	}
	CountedTimer(const CountedTimer&)            = delete;
	CountedTimer& operator=(const CountedTimer&) = delete;
};
// Ultimo bind de compute de los dispatches de tabla en este hilo (cota: otros binds del mismo command buffer no se ven).
struct LastCompute {
	uint64_t cb = 0, pipe = 0, set = 0;
};
inline thread_local LastCompute t_last_compute;
inline void NoteComputeBind(uint64_t cb, uint64_t pipe, uint64_t set) {
	if (!Techo::On()) return;
	Count(NDispBinds);
	auto& l = t_last_compute;
	if (l.cb == cb && l.pipe == pipe) Count(NDispSamePipe);
	if (l.cb == cb && l.set == set) Count(NDispSameSet);
	l = {cb, pipe, set};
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
	const int m = 0;
	uint64_t  c[NCells];
	Reent::Take<Tag, NCells>(c);
	const bool was   = false;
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
	std::printf(" | obtain escritos por: formateado %.0f (%.3f ms) rol %.0f especulacion %.0f lane %.0f memo-apagada %.0f "
	            "fallo-trad1 %.0f (sin formato %.3f ms)",
	            pf(NObFormatted), ms(YObFormatted), pf(NObRole), pf(NObSpec), pf(NObLane), pf(NObMemoOff),
	            pf(NObTrad1Miss), ms(YObPlain));
	std::printf(" | evaluar %.3f ms (%.0f) leer %.3f (%.0f) localizar %.3f (%.0f) operandos %.3f (%.0f) indirecto %.3f (%.0f) | "
	            "reunir %.3f ms (%.0f) | dispatches de tabla: binds %.0f, mismo pipeline %.0f, mismo set %.0f",
	            ms(YEvTotal), pf(NEvTotal), ms(YEvRead), pf(NEvRead), ms(YEvLocate), pf(NEvLocate), ms(YEvOperands),
	            pf(NEvOperands), ms(YEvIndirect), pf(NEvIndirect), ms(YGather), pf(NGather), pf(NDispBinds),
	            pf(NDispSamePipe), pf(NDispSameSet));
	std::printf(" | copia-anillo por: rol %.0f observacion %.0f cpu %.0f gpu %.0f", pf(NRcOwn), pf(NRcObservation),
	            pf(NRcCpu), pf(NRcGpu));
	std::printf(" | evaluar repetida (mismo par y datos de usuario): en el fotograma %.0f, la anterior %.0f", pf(NEvRepFrame), pf(NEvRepLast));
	std::printf("\n");
	std::fflush(stdout);
}

} // namespace BloquesSub

#endif
