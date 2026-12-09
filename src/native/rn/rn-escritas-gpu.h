#pragma once
// (sombras24) ESCRITURAS DE LA GPU RECIENTES, por granulo de 64 KiB: el hilo de render apunta cada escritura de la GPU que
// traduce (BufferCache::NoteGpuWrite: buferes escritos por shaders -skinning/animacion por compute, particulas- y copias);
// rn-sombras pregunta si la malla de un draw se escribio hace poco para volver a copiarla GPU->GPU en el punto de su lista
// (las mallas que la GPU reescribe EN EL MISMO SITIO cada fotograma no cambian de V#: la deteccion de "dinamicas" por V#
// no las veia y el nativo dibujaba la pose de otro momento -errores de 100-1400 px en c0/c3, log 20261209-013642-527-).
// Sin dependencias (lo incluye bufferCache.cpp).
#include <atomic>
#include <chrono>
#include <cstdint>

namespace RnEscritasGpu {
constexpr uint32_t Bits = 20, N = 1u << 20u, Granulo = 16; // (1 M huecos: pocas colisiones con miles de escrituras por fotograma)
inline std::atomic<uint32_t> g_ms[N] {}; // (ms de steady_clock + 1 de la ultima escritura; hash del granulo)
inline std::atomic<uint64_t> g_notas {0};
[[nodiscard]] inline uint32_t AhoraMs() {
	return static_cast<uint32_t>(
	           std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()) |
	       1u;
}
[[nodiscard]] inline uint32_t Hueco(uint64_t granulo) { return static_cast<uint32_t>((granulo * 0x9E3779B97F4A7C15ull) >> (64u - Bits)); }
// (hilo de render) [vaddr, vaddr + size) acaba de escribirse por la GPU. Como mucho 64 granulos (4 MiB): mas, se apuntan los
// extremos (un bufer tan grande escrito entero no es una malla de sombras).
inline void Nota(uint64_t vaddr, uint64_t size) {
	if (size == 0) return;
	const uint32_t ms = AhoraMs();
	const uint64_t g0 = vaddr >> Granulo, g1 = (vaddr + size - 1u) >> Granulo;
	if (g1 - g0 >= 64u) {
		g_ms[Hueco(g0)].store(ms, std::memory_order_relaxed);
		g_ms[Hueco(g1)].store(ms, std::memory_order_relaxed);
	} else {
		for (uint64_t g = g0; g <= g1; ++g) g_ms[Hueco(g)].store(ms, std::memory_order_relaxed);
	}
	g_notas.fetch_add(1, std::memory_order_relaxed);
}
// (hilo del juego) ¿Alguna escritura de la GPU sobre [vaddr, vaddr + size) en los ultimos `ventana_ms`? (hash: puede decir
// que si de mas -otra region en el mismo hueco-, nunca que no de menos)
[[nodiscard]] inline bool Reciente(uint64_t vaddr, uint64_t size, uint32_t ventana_ms = 3000) {
	if (size == 0) return false;
	const uint32_t ahora = AhoraMs();
	const uint64_t g0 = vaddr >> Granulo, g1 = (vaddr + size - 1u) >> Granulo;
	for (uint64_t g = g0; g <= g1 && g - g0 < 64u; ++g) {
		const uint32_t t = g_ms[Hueco(g)].load(std::memory_order_relaxed);
		if (t != 0 && ahora - t <= ventana_ms) return true;
	}
	return false;
}
} // namespace RnEscritasGpu
