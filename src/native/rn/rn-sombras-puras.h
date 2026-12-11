#pragma once
// (sombras-puras =2) Lo que el grabador de sombras puras (native/rn-sombras-puras.cpp, hilo del juego) pide a la cache de
// texturas: la VkImage del mapa de sombras por DIRECCION del juego (DB_Z_READ_BASE del CxDepthRenderTarget que pone
// 0x912080 en 0xa13650), sin aprender nada de los draws del emulador. Lo publica TextureCache al construirse.
#include <atomic>
#include <cstdint>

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
