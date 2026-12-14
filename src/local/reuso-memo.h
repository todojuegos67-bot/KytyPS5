#pragma once
// (reuso-memo, 12-07) Atajo del camino de tabla (table-xpr.inc), APAGADO por defecto, con modo de verificacion (=2: hace
// el camino normal y cuenta en que se habria diferenciado el atajo). (KYTY_REUSO_ESTADO, el otro atajo, borrado el 12-08:
// medido, ahorraba ~0,003 ms/f.)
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
inline int MemoMode() {
	// (vgeo3) KYTY_NATIVO_VGEO=3 sin KYTY_MEMO_DISPATCH puesto: el memo de evaluacion encendido (=1) para todos los
	// dispatches de tabla (los ~1000/f de la ACB #4 de a0ed3e repiten user data y tramos del fotograma anterior).
	static const int m = [] {
		const char* vg = std::getenv("KYTY_NATIVO_VGEO");
		if (std::getenv("KYTY_MEMO_DISPATCH") == nullptr && vg != nullptr && std::atoi(vg) == 3) {
			std::printf("[vgeo-nativo] KYTY_NATIVO_VGEO=3: memo de evaluacion de dispatch encendido (KYTY_MEMO_DISPATCH=1)\n");
			std::fflush(stdout);
			return 1;
		}
		// (dispatch-barato) KYTY_DISPATCH_BARATO=1/2 sin KYTY_MEMO_DISPATCH puesto: el memo en ese modo (=2 verifica).
		if (std::getenv("KYTY_MEMO_DISPATCH") == nullptr) {
			const char* b = std::getenv("KYTY_DISPATCH_BARATO");
			const int   m = b == nullptr ? 0 : b[0] == '1' ? 1 : b[0] == '2' ? 2 : 0;
			if (m != 0) {
				std::printf("[dispatch-barato] KYTY_DISPATCH_BARATO=%d: memo de evaluacion de los dispatches de tabla %s; "
				            "rangos BDA del dispatch repetido sin re-evaluar; linea [dispatch-barato] cada 5 s\n",
				            m, m == 1 ? "encendido" : "en verificacion (evalua y compara)");
				std::fflush(stdout);
				return m;
			}
		}
		return ReadMode("KYTY_MEMO_DISPATCH");
	}();
	return m;
}
// (dispatch-barato) La medida "repiten del fotograma anterior" (hashes, ~1 ms/f) solo con KYTY_MEMO_DISPATCH puesto a mano.
inline bool RepiteMeasure() {
	static const bool on = std::getenv("KYTY_MEMO_DISPATCH") != nullptr;
	return on;
}
inline bool Barato() {
	static const bool on = std::getenv("KYTY_MEMO_DISPATCH") == nullptr && MemoMode() != 0;
	return on;
}

enum Cell : uint32_t {
	// memo de dispatch
	MLlamadas, MNoApto, MSinEntrada, MUserData, MMapa, MContenido, MAciertos, MDifs, MCiclosEval, MCiclosValidar,
	MEvals, MValidaciones,
	// (dispatch-barato) TableDispatch entero, 1 de cada 8: ciclos y llamadas con acierto / sin; rangos BDA reusados,
	// evaluados, comparados (=2) y diferentes.
	BCicHit, BHit, BCicMiss, BMiss, BBdaReuso, BBdaEval, BBdaComp, BBdaDifs,
	NCells
};
inline std::atomic<uint64_t> g[NCells] {};
inline void Add(Cell c, uint64_t v = 1) { g[c].fetch_add(v, std::memory_order_relaxed); }

// Cada 5 s (mirado cada 256 llamadas): la linea, con los ns por ciclo TSC medidos en la propia ventana.
inline void Tick() {
	if (MemoMode() == 0) return;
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
	if (MemoMode() != 0) {
		const double eval_us = d[MEvals] != 0 ? us(d[MCiclosEval]) / static_cast<double>(d[MEvals]) : 0.0;
		const double val_us  = d[MValidaciones] != 0 ? us(d[MCiclosValidar]) / static_cast<double>(d[MValidaciones]) : 0.0;
		const double aptos   = static_cast<double>(d[MLlamadas] - d[MNoApto]);
		if (std::getenv("KYTY_MEMO_DISPATCH") == nullptr) // (vgeo3: la medida pedida)
			std::printf("[vgeo-nativo] %.1f%% de dispatches de tabla sin re-evaluar (%.0f/s de %.0f/s), ahorro %.3f ms/s del hilo de render\n",
			            d[MLlamadas] != 0 ? d[MAciertos] * 100.0 / static_cast<double>(d[MLlamadas]) : 0.0, d[MAciertos] / secs,
			            d[MLlamadas] / secs,
			            (d[MEvals] != 0 && d[MValidaciones] != 0 && us(d[MCiclosEval]) / d[MEvals] > us(d[MCiclosValidar]) / d[MValidaciones])
			                ? (us(d[MCiclosEval]) / d[MEvals] - us(d[MCiclosValidar]) / d[MValidaciones]) * d[MAciertos] / secs / 1000.0
			                : 0.0);
		std::printf("[reuso-memo] memo dispatch (KYTY_MEMO_DISPATCH=%d) por s: dispatches %.0f, no aptos %.0f | aciertos %.0f "
		            "(%.1f%% de aptos) | fallos: sin entrada %.0f, user data %.0f, mapa %.0f, contenido %.0f | diferencias (=2) "
		            "%.0f | evaluar %.3f us, validar %.3f us | ahorro estimado %.1f us/s\n",
		            MemoMode(), d[MLlamadas] / secs, d[MNoApto] / secs, d[MAciertos] / secs,
		            aptos > 0 ? d[MAciertos] * 100.0 / aptos : 0.0, d[MSinEntrada] / secs, d[MUserData] / secs, d[MMapa] / secs,
		            d[MContenido] / secs, d[MDifs] / secs, eval_us, val_us,
		            eval_us > val_us ? (eval_us - val_us) * static_cast<double>(d[MAciertos]) / secs : 0.0);
	}
	if (Barato()) {
		const double hit_us  = d[BHit] != 0 ? us(d[BCicHit]) / static_cast<double>(d[BHit]) : 0.0;
		const double miss_us = d[BMiss] != 0 ? us(d[BCicMiss]) / static_cast<double>(d[BMiss]) : 0.0;
		const double hits_s  = d[MAciertos] / secs;
		std::printf("[dispatch-barato] por s: dispatches %.0f, aciertos %.0f (%.1f%%), fallos %.0f | us por dispatch (TableDispatch "
		            "entero, 1/8): con acierto %.3f, sin acierto %.3f | BDA: reusados %.0f, evaluados %.0f, comparados %.0f, "
		            "DIFERENCIAS %llu + memo %llu | ahorro estimado %.3f ms/s\n",
		            d[MLlamadas] / secs, hits_s, d[MLlamadas] != 0 ? d[MAciertos] * 100.0 / static_cast<double>(d[MLlamadas]) : 0.0,
		            (d[MLlamadas] - d[MAciertos]) / secs, hit_us, miss_us, d[BBdaReuso] / secs, d[BBdaEval] / secs,
		            d[BBdaComp] / secs, static_cast<unsigned long long>(d[BBdaDifs]), static_cast<unsigned long long>(d[MDifs]),
		            miss_us > hit_us && MemoMode() == 1 ? (miss_us - hit_us) * hits_s / 1000.0 : 0.0);
	}
	if (RepiteMeasure()) { // (repite, dispatches only: the evaluations made, against the last frame's)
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
