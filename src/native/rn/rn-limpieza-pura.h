#pragma once
// (limpieza-pura) Lo que los ganchos de las limpiezas del juego (native/rn-limpieza-pura.cpp, hilo del juego) piden a la
// cache de texturas, sin aprender nada de los draws ni de los dispatches del emulador:
//  - Buscar: la VkImage VIVA del RT (color) o de la profundidad (D32) que empieza en esa direccion del juego (la base que
//    el juego tiene en los registros de su CxRenderTarget / CxDepthRenderTarget). Una sola candidata o nada.
//  - Transitar (hilo de render, al ejecutar la lista en su sitio de la DCB): la transicion de la imagen al layout de la
//    limpieza con la maquina de estados del propio emulador (Image::Transit, tambien por subrecurso), la subida previa si
//    la imagen aun tuviera datos de la CPU (InitializeImage, como TextureCache::ClearImage) y la nota de escritura de la
//    GPU (CommitGpuWrite). false: la imagen ya no existe (o no es esa VkImage): el tramo no se ejecuta.
// Lo publica TextureCache al construirse (como SombrasPurasDestino).
#include <atomic>
#include <cstdint>

namespace LimpiezaPura {
struct Imagen {
	uint64_t imagen  = 0; // (VkImage)
	uint32_t formato = 0, ancho = 0, alto = 0, capas = 0, mips = 0;
};
using FnBuscar    = bool (*)(void* tc, uint64_t direccion, bool profundidad, Imagen* out);
using FnTransitar = bool (*)(void* tc, uint64_t direccion, uint64_t imagen, uint32_t layout, uint64_t acceso, void* cmd);
inline std::atomic<FnBuscar>    g_buscar {nullptr};
inline std::atomic<FnTransitar> g_transitar {nullptr};
inline std::atomic<void*>       g_tc {nullptr};
[[nodiscard]] inline bool Buscar(uint64_t direccion, bool profundidad, Imagen* out) {
	const FnBuscar f  = g_buscar.load(std::memory_order_acquire);
	void*          tc = g_tc.load(std::memory_order_acquire);
	return f != nullptr && tc != nullptr && f(tc, direccion, profundidad, out);
}
[[nodiscard]] inline bool Transitar(uint64_t direccion, uint64_t imagen, uint32_t layout, uint64_t acceso, void* cmd) {
	const FnTransitar f  = g_transitar.load(std::memory_order_acquire);
	void*             tc = g_tc.load(std::memory_order_acquire);
	return f != nullptr && tc != nullptr && f(tc, direccion, imagen, layout, acceso, cmd);
}
} // namespace LimpiezaPura
