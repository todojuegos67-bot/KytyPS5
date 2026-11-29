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
	NCells
};
inline std::atomic<uint64_t> g[NCells] {};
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
	std::fflush(stdout);
	for (uint32_t i = 0; i < NCells; ++i) last[i] = v[i];
}

} // namespace RenderDesglose

#endif
