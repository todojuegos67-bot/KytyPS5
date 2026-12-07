#ifndef EMULATOR_SRC_LOCAL_RENDER_DESGLOSE_H_
#define EMULATOR_SRC_LOCAL_RENDER_DESGLOSE_H_
// (render-desglose, solo KYTY_TECHO=1: medida; apagado = un salto sobre un bool estatico) La emision Vulkan de los draws
// de tabla (TableDraw, fases 4+9 = "vk" de [techo], 2.26 ms en el log 20261130-001135-390): llamadas por tipo y por
// fotograma, cuantas repiten lo anterior en el mismo command buffer (push constants con los mismos bytes, estado dinamico
// igual), y ciclos muestreados (1/8) de cada trozo: BeginRendering, estado dinamico, binds+push, draw.
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

#include "local/techo.h"

namespace RenderDesglose {

enum Cell : uint32_t {
	NDraws, NBegin, NDynamic, NPipe, NSet, NPush, NPushSame, NIndex, NDrawCalls,
	YBegin, YDynamic, YBinds, YDraw,
	// (decodificar) TableEvaluate entero, sus lecturas de palabras (read_run) y localizar (locate), TableGather: ciclos y
	// llamadas, ambos muestreados 1/8 (las llamadas = muestras x 8: sin contar cada llamada).
	YEval, YRead, YLocate, YGather, NEval, NRead, NLocate, NGather,
	// (repite) Evaluaciones (draws+dispatches de tabla) cuyo contenido evaluado (bloques + palabras de imagen), cuyas
	// direcciones leidas, o ambas, son las mismas que en el fotograma anterior (tabla directa de 64K con etiqueta de
	// fotograma: una colision solo cuenta de menos). Y el suelo del reloj: ciclos de un par de lecturas TSC vacio.
	NRepEval, NRepContent, NRepAddr, NRepBoth, YFloor, NFloor,
	// (en-sitio) Draws de tabla que no reusan en sitio y por que (el primer motivo que falla), y cuantos emiten
	// targets / transitan el set. Solo contadores, sin reloj.
	NSitioNo, NSitioCmd, NSitioState, NSitioSet, NSitioEpoch, NSitioOwn, NSitioTargets, NSitioTransit,
	NCells
};
inline std::atomic<uint64_t> g[NCells] {};
// (reuso-memo) KYTY_MEMO_DISPATCH: TableDispatch's evaluation in course (its repetition measured, as KYTY_REPITE's).
inline thread_local bool t_memo_dispatch = false;
inline void Add(Cell c, uint64_t v = 1) { g[c].fetch_add(v, std::memory_order_relaxed); }

// Ultimo push de este hilo (command buffer, layout, bytes).
struct LastPush {
	uint64_t                  cb = 0, layout = 0;
	uint32_t                  size = 0;
	std::array<uint32_t, 128> bytes {};
};
inline thread_local LastPush t_last;
inline void NotePush(uint64_t cb, uint64_t layout, const void* data, uint32_t size) {
	Add(NPush);
	auto& l = t_last;
	if (size <= sizeof(l.bytes)) {
		if (l.cb == cb && l.layout == layout && l.size == size && std::memcmp(l.bytes.data(), data, size) == 0) Add(NPushSame);
		l.cb = cb, l.layout = layout, l.size = size;
		std::memcpy(l.bytes.data(), data, size);
	}
}

// Muestreo 1/8 por trozo.
struct Clock {
	Cell     cell;
	uint64_t t0 = 0;
	explicit Clock(Cell c, bool on): cell(c) {
		thread_local uint32_t n[NCells] {};
		if (on && (++n[c] & 7u) == 0) t0 = __rdtsc();
	}
	~Clock() {
		if (t0 != 0) Add(cell, __rdtsc() - t0);
	}
	Clock(const Clock&)            = delete;
	Clock& operator=(const Clock&) = delete;
};

// Como Clock, con las llamadas estimadas (x8 en cada muestra): nada por llamada salvo un contador del hilo.
struct SampledCall {
	Cell     cell, count;
	uint64_t t0 = 0;
	SampledCall(Cell c, Cell n): cell(c), count(n) {
		if (!Techo::On()) return;
		thread_local uint32_t k[NCells] {};
		if ((++k[c] & 7u) == 0) {
			Add(n, 8);
			t0 = __rdtsc();
		}
	}
	~SampledCall() {
		if (t0 != 0) Add(cell, __rdtsc() - t0);
	}
	SampledCall(const SampledCall&)            = delete;
	SampledCall& operator=(const SampledCall&) = delete;
};

// (repite) Una evaluacion con exito: su hash de contenido y de direcciones, del fotograma `frame`.
struct RepEntry {
	uint64_t hash = 0, frame = 0;
};
inline RepEntry g_rep[3][65536] {};
inline bool RepSeen(uint32_t kind, uint64_t hash, uint64_t frame) {
	auto&      e    = g_rep[kind][hash & 65535u];
	const bool seen = e.hash == hash && e.frame + 1 == frame;
	if (e.hash != hash || e.frame != frame) e.hash = hash, e.frame = frame;
	return seen;
}
// (repite) Solo con KYTY_REPITE=1 (y KYTY_TECHO=1): sus hashes costaban ~1,1 ms/fotograma dentro de "evaluar".
[[nodiscard]] inline bool RepiteOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_REPITE");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
inline void NoteEval(uint64_t content, uint64_t addresses, uint64_t frame) {
	Add(NRepEval);
	const bool c = RepSeen(0, content, frame), a = RepSeen(1, addresses, frame);
	const bool b = RepSeen(2, content ^ (addresses * 0x9e3779b97f4a7c15ull), frame);
	if (c) Add(NRepContent);
	if (a) Add(NRepAddr);
	if (b) Add(NRepBoth);
	// El suelo del reloj, una muestra cada 64 evaluaciones (para restar de leer/localizar: cada muestra paga un par).
	thread_local uint32_t k = 0;
	if ((++k & 63u) == 0) {
		const uint64_t t0 = __rdtsc();
		Add(YFloor, __rdtsc() - t0);
		Add(NFloor);
	}
}

inline void Window(double frames, double ns_per_cycle) {
	if (!Techo::On() || frames <= 0) return;
	static uint64_t last[NCells] {};
	uint64_t        v[NCells];
	for (uint32_t i = 0; i < NCells; ++i) v[i] = g[i].load(std::memory_order_relaxed);
	const auto pf = [&](Cell c) { return static_cast<double>(v[c] - last[c]) / frames; };
	const auto ms = [&](Cell c) { return static_cast<double>(v[c] - last[c]) * 8.0 * ns_per_cycle / frames / 1e6; };
	std::printf("[render-desglose] emision de draws de tabla por fotograma: draws %.0f | BeginRendering %.0f (%.3f ms) | estado "
	            "dinamico %.0f (%.3f ms) | binds+push %.3f ms: pipeline %.0f, set %.0f, push %.0f (iguales al anterior %.0f), "
	            "indices %.0f | draw %.0f llamadas (%.3f ms)\n",
	            pf(NDraws), pf(NBegin), ms(YBegin), pf(NDynamic), ms(YDynamic), ms(YBinds), pf(NPipe), pf(NSet), pf(NPush),
	            pf(NPushSame), pf(NIndex), pf(NDrawCalls), ms(YDraw));
	std::printf("[render-desglose] decodificar por fotograma: evaluar %.3f ms (%.0f llamadas) de ello leer palabras %.3f ms "
	            "(%.0f) y localizar %.3f ms (%.0f) | reunir %.3f ms (%.0f)\n",
	            ms(YEval), pf(NEval), ms(YRead), pf(NRead), ms(YLocate), pf(NLocate), ms(YGather), pf(NGather));
	std::printf("[render-desglose] en sitio: no %.0f de %.0f draws (motivo: otro command buffer %.0f, otro estado %.0f, otro set %.0f, "
	            "imagenes cambiadas %.0f, no propio %.0f) | emiten targets %.0f, transitan set %.0f\n",
	            pf(NSitioNo), pf(NDraws), pf(NSitioCmd), pf(NSitioState), pf(NSitioSet), pf(NSitioEpoch), pf(NSitioOwn),
	            pf(NSitioTargets), pf(NSitioTransit));
	{
		const double floors = static_cast<double>(v[NFloor] - last[NFloor]);
		const double floor_ns = floors > 0 ? static_cast<double>(v[YFloor] - last[YFloor]) * ns_per_cycle / floors : 0.0;
		const auto   net = [&](Cell y, Cell n) {
            const double total = ms(y) - pf(n) * floor_ns / 1e6;
            return total > 0 ? total : 0.0;
		};
		const double evals = pf(NRepEval);
		const auto   pct   = [&](Cell c) { return evals > 0 ? pf(c) * 100.0 / evals : 0.0; };
		std::printf("[render-desglose] reloj: par TSC vacio %.1f ns; sin el reloj: evaluar %.3f ms, leer %.3f ms, localizar %.3f ms "
		            "| repiten del fotograma anterior (de %.0f evaluaciones): contenido %.1f%%, direcciones %.1f%%, ambos %.1f%%\n",
		            floor_ns, net(YEval, NEval), net(YRead, NRead), net(YLocate, NLocate), evals, pct(NRepContent),
		            pct(NRepAddr), pct(NRepBoth));
	}
	std::fflush(stdout);
	for (uint32_t i = 0; i < NCells; ++i) last[i] = v[i];
}

} // namespace RenderDesglose

#endif
