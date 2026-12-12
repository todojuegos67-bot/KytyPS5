#pragma once
// (sombras-puras =2) Lo que el grabador de sombras puras (native/rn-sombras-puras.cpp, hilo del juego) pide a la cache de
// texturas: la VkImage del mapa de sombras por DIRECCION del juego (DB_Z_READ_BASE del CxDepthRenderTarget que pone
// 0x912080 en 0xa13650), sin aprender nada de los draws del emulador. Lo publica TextureCache al construirse.
#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace SombrasPurasDestino {
struct Destino {
	void*    emu    = nullptr; // (VulkanImage del emulador: su `state` para las barreras de rn-envio)
	uint64_t imagen = 0;       // (VkImage)
	uint32_t formato = 0, ancho = 0, alto = 0, capas = 0;
};
using Fn = bool (*)(void* tc, uint64_t direccion, Destino* out);
inline std::atomic<Fn>    g_fn {nullptr};
inline std::atomic<void*> g_tc {nullptr};
inline std::atomic<uint64_t> g_espera[2] {}; // (12-10z) cerrojo ocupado: [0] conseguido esperando, [1] no (cascada al juego)
[[nodiscard]] inline bool Buscar(uint64_t direccion, Destino* out) {
	const Fn f  = g_fn.load(std::memory_order_acquire);
	void*    tc = g_tc.load(std::memory_order_acquire);
	return f != nullptr && tc != nullptr && f(tc, direccion, out);
}
} // namespace SombrasPurasDestino

// (12-11k, KYTY_SOMBRAS_HILO=1) Envio de una DCB del juego (AgcDriverSubmitDcb / MultiDcbs, hilo del juego): las listas de
// sombras nativas cuyo ancla cae en [addr, addr + dw*4) fotografian ahi lo que el ancla relee (filas, PS, indices) para
// medir si ya es definitivo al enviar. Nulo: nada.
namespace SombrasPurasEnvio {
using Fn = void (*)(uint64_t addr, uint32_t dw);
inline std::atomic<Fn> g_fn {nullptr};
inline void AlEnviar(const void* addr, uint32_t dw) {
	if (const Fn f = g_fn.load(std::memory_order_acquire); f != nullptr) f(reinterpret_cast<uint64_t>(addr), dw);
}
} // namespace SombrasPurasEnvio

// (12-12 sesgo-9c5f, KYTY_SOMBRAS_9C5F=1; apagado: 9c5f1fe2 al juego como antes) Sesgo EXACTO del emulador para el VS
// 9c5f1fe2 nativo: renderDraw.cpp (ConvertPolygonOffsetConstantFactor) usa PA_SU_POLY_OFFSET_DB_FMT_CNTL (NEG_NUM_DB_BITS,
// DB_IS_FLOAT_FMT) y PA_SU_POLY_OFFSET_CLAMP del contexto, que el bloque del material no trae. El grabador publica el
// destino de cada cascada (hilo del juego) y el hilo de render (graphicsRun.cpp, SOLO LEE el contexto en cada draw de esa
// cascada; renderDraw.cpp no se toca) anota esos dos registros. Sin anotar: ese draw al juego (nunca cero nativos).
namespace SombrasPurasSesgo {
[[nodiscard]] inline bool On() {
	static const bool on = [] { const char* v = std::getenv("KYTY_SOMBRAS_9C5F"); return v != nullptr && v[0] == '1'; }();
	return on;
}
inline std::atomic<uint64_t> g_z[4] {};
inline std::atomic<uint32_t> g_capa[4] {};
inline std::atomic<uint64_t> g_pof[4] {}; // (bit 63 = anotado | bit 62 = SIN recorte Z | clamp (bits de float) << 16 | float << 8 | neg_num_db_bits)
// (12-12 zclip-9c5f) draws del emulador de cada cascada con PA_CL_CLIP_CNTL IsZClipEnabled: [c][0] con recorte, [c][1] sin
inline std::atomic<uint64_t> g_zc[4][2] {};
inline std::atomic<uint64_t> g_neg11[4] {}; // (12-12 zclip-9c5f, diagnostico) draws con !dx_clip_space (Z en [-1, 1]: negativeOneToOne)
inline void PublicarDestino(int c, uint64_t z, uint32_t capa) {
	if (!On() || c < 0 || c > 3) return;
	g_capa[c].store(capa, std::memory_order_relaxed);
	g_z[c].store(z, std::memory_order_release);
}
inline void Anotar(uint64_t z, uint32_t capa, int8_t neg, bool flot, uint32_t clamp_bits, bool zclip = true, bool dx = true) {
	if (z == 0) return;
	for (int c = 0; c < 4; ++c)
		if (g_z[c].load(std::memory_order_acquire) == z && g_capa[c].load(std::memory_order_relaxed) == capa) {
			g_pof[c].store((1ull << 63u) | (zclip ? 0ull : 1ull << 62u) | (uint64_t {clamp_bits} << 16u) | (flot ? 1u << 8u : 0u) |
			                   static_cast<uint8_t>(neg),
			               std::memory_order_relaxed);
			g_zc[c][zclip ? 0 : 1].fetch_add(1, std::memory_order_relaxed);
			if (!dx) g_neg11[c].fetch_add(1, std::memory_order_relaxed);
		}
}
} // namespace SombrasPurasSesgo
