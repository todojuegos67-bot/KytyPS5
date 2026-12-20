#pragma once
// Arreglos de parpadeos y sombras traidos de todojuegos67-bot/kytyps5 (GPL-2). Cada uno detras de su KYTY_* (encendido
// salvo =0) y con un contador de cuantas veces actua; Parpadeos::Linea() los imprime (linea [parpadeos]) cada ~600
// flips, solo si alguno cambio. Incrementos relajados desde cualquier hilo (hilo GPU, lector o workers del weave).

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace Parpadeos {

enum Id : uint32_t {
	ShadowFix,        // KYTY_SHADOW_FIX: sesgo de profundidad fijo (D16) escalado sobre un destino D32F del host
	PofTrasAlpha,     // KYTY_POF_TRAS_ALPHA: PA_SU_POLY_OFFSET_* en un SET_CONTEXT_REG que empieza en DB_ALPHA_TO_MASK
	SpotFix6,         // KYTY_SPOT_FIX6: profundidad borrada por su load (draw sin escritura) guardada (STORE)
	DepthArrayGuard,  // KYTY_DEPTH_ARRAY_GUARD: array de profundidad pintado por la GPU: solo sus capas sucias, nunca entero
	ShadowRefreshFix, // KYTY_SHADOW_REFRESH_FIX: capas sin cambios en memoria desde su ultima subida: se quedan las de la GPU
	CubeShadowFix,    // KYTY_CUBE_SHADOW_FIX: gemela aparcada del pool de sombras reutilizada (sin imagen nueva)
	AlphaToMaskFix,   // KYTY_ALPHA_TO_MASK_FIX: pixel shaders compilados con DB_ALPHA_TO_MASK emulado
	CubeSeamFix,      // KYTY_CUBE_SEAM_FIX: lecturas de cubos traducidas con la coordenada sujeta dentro de la cara
	CubeWrapBind,     // (detector) binds de un cubo con un sampler en repetir/borde: sin KYTY_CUBE_SEAM_FIX, lineas
	Count
};

inline std::atomic<uint64_t> g_n[Count] {};

inline void Nota(Id id, uint64_t n = 1) { g_n[id].fetch_add(n, std::memory_order_relaxed); }

// Encendido salvo `name`=0; el valor se lee una vez.
inline bool Encendido(const char* name) {
	const char* v = std::getenv(name);
	return v == nullptr || v[0] != '0';
}

// Llamada en cada pasada del recolector (una por flip): cada 600, la linea si algo cambio.
inline void Linea(uint64_t tick) {
	static uint64_t last[Count] {};
	if (tick % 600 != 0) return;
	uint64_t now[Count];
	bool     changed = false;
	for (uint32_t i = 0; i < Count; i++) {
		now[i]  = g_n[i].load(std::memory_order_relaxed);
		changed = changed || now[i] != last[i];
	}
	if (!changed) return;
	std::printf("[parpadeos] actuaciones (total): shadow_fix=%llu pof_tras_alpha=%llu spot_fix6=%llu depth_array_guard=%llu "
	            "shadow_refresh_fix=%llu cube_shadow_fix=%llu alpha_to_mask_fix=%llu cube_seam_fix=%llu cubo_sampler_repetir=%llu\n",
	            static_cast<unsigned long long>(now[ShadowFix]), static_cast<unsigned long long>(now[PofTrasAlpha]),
	            static_cast<unsigned long long>(now[SpotFix6]), static_cast<unsigned long long>(now[DepthArrayGuard]),
	            static_cast<unsigned long long>(now[ShadowRefreshFix]), static_cast<unsigned long long>(now[CubeShadowFix]),
	            static_cast<unsigned long long>(now[AlphaToMaskFix]), static_cast<unsigned long long>(now[CubeSeamFix]),
	            static_cast<unsigned long long>(now[CubeWrapBind]));
	std::fflush(stdout);
	for (uint32_t i = 0; i < Count; i++) last[i] = now[i];
}

} // namespace Parpadeos
