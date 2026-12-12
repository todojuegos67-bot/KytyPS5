#pragma once
// (12-12 sesgo-comun) El sesgo de profundidad de UN solo sitio: el del emulador (renderDraw.cpp, antes en linea) y el de
// sombras-puras (Rasterizado) salen de Calcula(), asi no pueden divergir. Eleccion delante/detras (delante si tiene
// sesgo y no esta recortado), constante con DB_IS_FLOAT_FMT / NEG_NUM_DB_BITS (KYTY_SHADOW_FIX en destino D32F),
// pendiente = escala / 16, clamp tal cual.
// El hilo de la GPU publica por cascada (Publicar, desde el recorrido de la DCB) el PA_SU_POLY_OFFSET_DB_FMT_CNTL y el
// CLAMP que tenia el CP en los draws de esa cascada: el nativo no los lee de la RAM del juego (log 105544: c2 con
// constante -1.1 cruda en el nativo; el emulador la escala si el formato del destino del juego no es float).
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace SesgoProfundidad {
enum Host : int { HostD16 = 16, HostD24 = 24, HostD32F = 32, HostOtro = 0 };

inline bool ShadowFix() {
	static const bool fix = [] {
		const char* env = std::getenv("KYTY_SHADOW_FIX");
		return env == nullptr || env[0] != '0';
	}();
	return fix;
}
// La constante en unidades del destino del host (lo de ConvertPolygonOffsetConstantFactor).
[[nodiscard]] inline float Constante(float guest, bool db_is_float_fmt, int8_t neg_num_db_bits, Host host) {
	if (db_is_float_fmt) return guest;
	switch (host) {
		case HostD16: return std::ldexp(guest, 16 + neg_num_db_bits);
		case HostD24: return std::ldexp(guest, 24 + neg_num_db_bits);
		case HostD32F: return ShadowFix() ? std::ldexp(guest, 24 + neg_num_db_bits) : guest;
		default: return guest;
	}
}
struct Res {
	bool  on     = false;
	float cte    = 0.0f;
	float clamp  = 0.0f;
	float slope  = 0.0f;
	bool  front  = false; // (el par usado)
};
[[nodiscard]] inline Res Calcula(bool cull_front, bool cull_back, bool en_front, bool en_back, float front_scale,
                                 float front_offset, float back_scale, float back_offset, float clamp, bool db_is_float_fmt,
                                 int8_t neg_num_db_bits, Host host) {
	Res        r;
	const bool use_front = en_front && !cull_front;
	const bool use_back  = en_back && !cull_back;
	r.on                 = use_front || use_back;
	if (!r.on) return r;
	r.front = use_front;
	r.cte   = Constante(use_front ? front_offset : back_offset, db_is_float_fmt, neg_num_db_bits, host);
	r.clamp = clamp;
	r.slope = (use_front ? front_scale : back_scale) / 16.0f;
	return r;
}

// ---- lo del CP por cascada (hilo de la GPU escribe, hilo del juego lee) ----
// bit 31 = publicado, bit 8 = float, bits 0-7 = NEG_NUM_DB_BITS
inline std::atomic<uint32_t> g_fmt[4] {};
inline std::atomic<uint32_t> g_clamp[4] {};
inline void Publicar(int c, bool db_is_float_fmt, int8_t neg_num_db_bits, float clamp) {
	if (c < 0 || c > 3) return;
	uint32_t cl = 0;
	std::memcpy(&cl, &clamp, 4);
	g_clamp[c].store(cl, std::memory_order_relaxed);
	g_fmt[c].store(0x80000000u | (db_is_float_fmt ? 0x100u : 0u) | static_cast<uint8_t>(neg_num_db_bits), std::memory_order_release);
}
// false: aun sin publicar (el nativo deja el draw al juego)
[[nodiscard]] inline bool Lee(int c, bool& db_is_float_fmt, int8_t& neg_num_db_bits, float& clamp) {
	if (c < 0 || c > 3) return false;
	const uint32_t f = g_fmt[c].load(std::memory_order_acquire);
	if ((f & 0x80000000u) == 0) return false;
	db_is_float_fmt = (f & 0x100u) != 0;
	neg_num_db_bits = static_cast<int8_t>(f & 0xffu);
	const uint32_t cl = g_clamp[c].load(std::memory_order_relaxed);
	std::memcpy(&clamp, &cl, 4);
	return true;
}
} // namespace SesgoProfundidad
