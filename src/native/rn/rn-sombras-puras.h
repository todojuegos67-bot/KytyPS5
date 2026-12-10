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
