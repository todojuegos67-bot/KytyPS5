#pragma once
// SPDX-License-Identifier: GPL-2.0-only
// (decal-tabla, traido de todojuegos67-bot/kytyps5, des-candle-1111 / decal-tabla; GPL-2)
// KYTY_DECAL_TABLA (APAGADO por defecto; =1 lo enciende).
//
// Un draw con mezcla y prueba de profundidad sin escritura (calcomanias, cera de velas, sangre, translucidos) no se
// dibuja nunca desde un registro XPR nativo: esos registros identifican el draw por su par, su estado y su N-esimo uso
// en el fotograma y solo parchean palabras de datos; un pase de calcomanias dibuja muchos objetos pequenos del mismo par
// en un orden que cambia cada fotograma, asi que un registro podia reproducirse para otro objeto (la calcomania aparecia
// y desaparecia con la camara quieta). La tabla (TableTry / TableContinue -> TableDraw) lee el SRT de la memoria del
// juego en cada draw y elige el conjunto de imagenes por las palabras T#/S#, asi que sigue permitida.
//
// Weave: los workers solo dibujan por la tabla (WeaveTableDraw), nunca por un registro nativo; este corte actua solo en
// NativeXprTry DESPUES de que la tabla no tomara el draw, es decir, en un draw que el worker tampoco tenia preparado:
// no descarta parcelas. Contador [decal-tabla] cada 5 s: registros nativos evitados.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace DecalTabla {

inline bool On() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_DECAL_TABLA");
		const bool  is = v != nullptr && v[0] == '1';
		std::printf("[decal-tabla] KYTY_DECAL_TABLA=%d: %s\n", is ? 1 : 0,
		            is ? "calcomanias (mezcla + profundidad sin escritura) nunca por registro nativo; tabla o camino normal"
		               : "sin cambios (apagado)");
		std::fflush(stdout);
		return is;
	}();
	return on;
}

// Mezcla en algun destino de color activo y prueba de profundidad sin escritura que no sea igual ni siempre.
template <typename Ctx>
inline bool DecalLike(const Ctx& ctx) {
	const auto& depth = ctx.GetDepthControl();
	if (!depth.z_enable || depth.z_write_enable || depth.zfunc == 2u /* EQUAL */ || depth.zfunc == 7u /* ALWAYS */)
		return false;
	const uint32_t mask = ctx.GetRenderTargetMask();
	for (uint32_t slot = 0; slot < 8; ++slot) {
		if (((mask >> (slot * 4u)) & 0xfu) == 0) continue;
		const auto& target = ctx.GetRenderTarget(slot);
		if (target.base.addr == 0 || target.info.blend_bypass) continue;
		if (ctx.GetBlendControl(slot).enable) return true;
	}
	return false;
}

inline std::atomic<uint64_t> g_evitados {0}, g_tabla {0};
inline void Note(bool by_table) {
	(by_table ? g_tabla : g_evitados).fetch_add(1, std::memory_order_relaxed);
	static std::atomic<int64_t> last {0};
	const int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(
	                        std::chrono::steady_clock::now().time_since_epoch()).count();
	int64_t prev = last.load(std::memory_order_relaxed);
	if (prev == 0) {
		last.compare_exchange_strong(prev, now);
		return;
	}
	if (now - prev < 5000 || !last.compare_exchange_strong(prev, now)) return;
	const double s = static_cast<double>(now - prev) / 1000.0;
	std::printf("[decal-tabla] 5 s: calcomanias por la tabla %.1f/s, registro nativo evitado (camino normal) %.1f/s\n",
	            static_cast<double>(g_tabla.exchange(0)) / s, static_cast<double>(g_evitados.exchange(0)) / s);
	std::fflush(stdout);
}

} // namespace DecalTabla
