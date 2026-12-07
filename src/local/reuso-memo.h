#pragma once
// (reuso-memo, 12-07) Dos atajos del camino de tabla (table-xpr.inc), APAGADOS por defecto, cada uno con modo de
// verificacion (=2: hace el camino normal y cuenta en que se habria diferenciado el atajo).
//
// KYTY_REUSO_ESTADO=1: un draw de tabla que no es "en sitio" solo porque su NativeXprDrawState es otro objeto
// ("otro estado" del render-desglose, ~2.119 draws/f en Boletaria) se trata como en sitio cuando el ultimo draw de
// tabla de este command buffer (misma generacion) dejo los MISMOS targets (id, serial, layout, access, subrecurso,
// metadatos, slice), con el mismo set y sin que se moviera TextureCache::ImagesEpoch (ninguna barrera, registro,
// metadato ni escritura de CPU de imagenes desde entonces): ni NativeXprEmitTargets ni TableTransit harian nada.
// =2: se hace el camino normal igualmente; si mueve ImageStateEpoch (una barrera que el atajo se habria saltado) o
// rechaza, cuenta una diferencia; mide su coste (lo que se ahorraria).
//
// KYTY_MEMO_DISPATCH=1: un dispatch de tabla con el mismo par (y su epoca de catalogo) y la misma user data que la
// ultima evaluacion de ese par no se evalua: se comprueban las paginas mapeadas de sus tramos y se releen sus palabras
// (el mismo lector que TableEvaluate) contra las guardadas; iguales -> mismas direcciones, mismos bloques y mismas
// palabras de imagen por induccion (los tramos de un nivel salen de user data y de tramos anteriores). Una epoca de
// paginas sola no vale (una pagina ya sucia de CPU no vuelve a marcar; la GPU no marca). Sin pares con lecturas
// indirectas/dinamicas. =2: evalua igualmente y compara palabras, LOD y direcciones; mide evaluar vs validar.
// Con KYTY_MEMO_DISPATCH puesto se enciende tambien la medida "repiten del fotograma anterior" (solo dispatches).
//
// Una linea "[reuso-memo]" cada 5 s con aciertos, fallos por motivo, diferencias y us ahorrados estimados.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

#include "local/render-desglose.h"

namespace ReusoMemo {

[[gnu::cold]] inline int ReadMode(const char* name) {
	const char* v = std::getenv(name);
	const int   m = v == nullptr ? 0 : v[0] == '1' ? 1 : v[0] == '2' ? 2 : 0;
	std::printf("[reuso-memo] %s=%d (%s)\n", name, m, m == 0 ? "apagado" : m == 1 ? "encendido" : "verificacion");
	std::fflush(stdout);
	return m;
}
inline int EstadoMode() {
	static const int m = ReadMode("KYTY_REUSO_ESTADO");
	return m;
}
inline int MemoMode() {
	static const int m = ReadMode("KYTY_MEMO_DISPATCH");
	return m;
}

enum Cell : uint32_t {
	// reuso por estado: draws "otro estado" (mismo cb), y por que no se reusan
	EOtro, ESet, EEpoch, ESinPrevio, ENumTargets, EIdSerial, ELayout, ERango, EMeta, EReusable, EAciertos,
	EDifs, ECiclosNormal, // (=2) diferencias y ciclos del camino normal en los reusables
	// memo de dispatch
	MLlamadas, MNoApto, MSinEntrada, MUserData, MMapa, MContenido, MAciertos, MDifs, MCiclosEval, MCiclosValidar,
	MEvals, MValidaciones,
	NCells
};
inline std::atomic<uint64_t> g[NCells] {};
inline void Add(Cell c, uint64_t v = 1) { g[c].fetch_add(v, std::memory_order_relaxed); }

// Cada 5 s (mirado cada 256 llamadas): la linea, con los ns por ciclo TSC medidos en la propia ventana.
inline void Tick() {
	if (EstadoMode() == 0 && MemoMode() == 0) return;
	thread_local uint32_t n = 0;
	if ((++n & 255u) != 0) return;
	static std::atomic<int64_t> last_ns {0};
	static uint64_t             last_tsc = 0;
	static uint64_t             last[NCells] {};
	const int64_t now = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	int64_t       prev = last_ns.load(std::memory_order_relaxed);
	if (prev == 0) {
		if (last_ns.compare_exchange_strong(prev, now)) last_tsc = __rdtsc();
		return;
	}
	if (now - prev < 5'000'000'000ll || !last_ns.compare_exchange_strong(prev, now)) return;
	const uint64_t tsc         = __rdtsc();
	const double   ns_per_tick = tsc > last_tsc ? static_cast<double>(now - prev) / static_cast<double>(tsc - last_tsc) : 0.0;
	const double   secs        = static_cast<double>(now - prev) / 1e9;
	last_tsc                   = tsc;
	uint64_t d[NCells];
	for (uint32_t i = 0; i < NCells; ++i) {
		const uint64_t v = g[i].load(std::memory_order_relaxed);
		d[i]             = v - last[i];
		last[i]          = v;
	}
	const auto us = [&](uint64_t cycles) { return static_cast<double>(cycles) * ns_per_tick / 1000.0; };
	if (EstadoMode() != 0) {
		// Ahorro: =2 lo mide (ciclos del camino normal en los reusables); =1 lo estima con la media de una =2 no hay: 0.
		const double ahorro_us_s = us(d[ECiclosNormal]) / secs;
		std::printf("[reuso-memo] estado (KYTY_REUSO_ESTADO=%d) por s: otro estado %.0f | no: otro set %.0f, imagenes "
		            "cambiadas %.0f, sin previo %.0f, n targets %.0f, id/serial %.0f, layout/access %.0f, subrecurso %.0f, "
		            "metadatos %.0f | reusables %.0f, reusados %.0f | diferencias (=2) %.0f | coste normal de los reusables "
		            "(=2) %.1f us/s = %.3f us/draw\n",
		            EstadoMode(), d[EOtro] / secs, d[ESet] / secs, d[EEpoch] / secs, d[ESinPrevio] / secs, d[ENumTargets] / secs,
		            d[EIdSerial] / secs, d[ELayout] / secs, d[ERango] / secs, d[EMeta] / secs, d[EReusable] / secs,
		            d[EAciertos] / secs, d[EDifs] / secs, ahorro_us_s,
		            d[EReusable] != 0 ? us(d[ECiclosNormal]) / static_cast<double>(d[EReusable]) : 0.0);
	}
	if (MemoMode() != 0) {
		const double eval_us = d[MEvals] != 0 ? us(d[MCiclosEval]) / static_cast<double>(d[MEvals]) : 0.0;
		const double val_us  = d[MValidaciones] != 0 ? us(d[MCiclosValidar]) / static_cast<double>(d[MValidaciones]) : 0.0;
		const double aptos   = static_cast<double>(d[MLlamadas] - d[MNoApto]);
		std::printf("[reuso-memo] memo dispatch (KYTY_MEMO_DISPATCH=%d) por s: dispatches %.0f, no aptos %.0f | aciertos %.0f "
		            "(%.1f%% de aptos) | fallos: sin entrada %.0f, user data %.0f, mapa %.0f, contenido %.0f | diferencias (=2) "
		            "%.0f | evaluar %.3f us, validar %.3f us | ahorro estimado %.1f us/s\n",
		            MemoMode(), d[MLlamadas] / secs, d[MNoApto] / secs, d[MAciertos] / secs,
		            aptos > 0 ? d[MAciertos] * 100.0 / aptos : 0.0, d[MSinEntrada] / secs, d[MUserData] / secs, d[MMapa] / secs,
		            d[MContenido] / secs, d[MDifs] / secs, eval_us, val_us,
		            eval_us > val_us ? (eval_us - val_us) * static_cast<double>(d[MAciertos]) / secs : 0.0);
	}
	if (MemoMode() != 0) { // (repite, dispatches only: the evaluations made, against the last frame's)
		using RD = RenderDesglose::Cell;
		static uint64_t rl[4] {};
		const RD        cells[4] = {RenderDesglose::NRepEval, RenderDesglose::NRepContent, RenderDesglose::NRepAddr, RenderDesglose::NRepBoth};
		uint64_t        rd[4];
		for (int i = 0; i < 4; ++i) {
			const uint64_t v = RenderDesglose::g[cells[i]].load(std::memory_order_relaxed);
			rd[i]            = v - rl[i];
			rl[i]            = v;
		}
		const auto pct = [&](int i) { return rd[0] != 0 ? rd[i] * 100.0 / static_cast<double>(rd[0]) : 0.0; };
		std::printf("[reuso-memo] repiten del fotograma anterior (dispatches evaluados %.0f/s%s): contenido %.1f%%, "
		            "direcciones %.1f%%, ambos %.1f%%\n",
		            rd[0] / secs, Techo::On() ? ", con los draws de TECHO" : "", pct(1), pct(2), pct(3));
	}
	std::fflush(stdout);
}

} // namespace ReusoMemo
