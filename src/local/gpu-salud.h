#pragma once
// (gpu-salud, 12-02) Diagnostico para el caso "destellos blancos + ~30 fps + cierres" de un jugador con RTX 5060 Ti 8 GB
// (con Kyty normal ~60 fps sin fallos; en la RTX 5080 limitada a 8 GB no se reproduce). Sin su log no se sabe la causa;
// lo que si es exclusivo del port y depende de la VRAM REAL de la tarjeta es que el driver no pueda dar memoria:
// texturas nativas (sparseImage.cpp AllocateSparse prueba otro tipo de memoria si la VRAM no da), bloques de VMA (render
// targets, FSR4/DLSS/FG, anillos) y el pool de la VRAM. Un render target o textura que no se crea o queda en memoria del
// sistema explica fotogramas con basura (destello) y la bajada a ~30 fps; un fallo de memoria del driver, los cierres.
// Aqui: cada vkAllocateMemory que FALLA (todas pasan por TaggedAllocateMemory, vma.cpp, con KYTY_VRAM_DRV encendido por
// defecto) se cuenta por categoria y tipo (VRAM / sistema); las 16 primeras salen en el log con su tamano, y luego una
// linea por cada potencia de 2. Coste: nada mientras no falle ninguna (solo la rama del resultado, que ya existia).
// La telemetria (ds-telemetria.cpp) lee estas lineas ("[gpu-salud] ") y las manda en "gpu.salud".
#include <atomic>
#include <cstdint>
#include <cstdio>

namespace GpuSalud {

inline std::atomic<uint64_t> g_fallos {0}, g_fallos_vram {0}, g_fallos_mib {0};

inline const char* CatNombre(int cat) {
	switch (cat) {
		case 0: return "otro";
		case 1: return "VMA (render targets, texturas, bufferes, FSR4/FG)";
		case 2: return "texturas nativas";
		case 3: return "bufferes sparse";
		case 4: return "vramStore";
		case 5: return "memoria importada del juego";
		case 6: return "lastre de la simulacion";
		default: return "?";
	}
}

// vma.cpp TaggedAllocateMemory, solo cuando el driver devuelve error. result: VkResult.
inline void FalloAsignacion(int result, uint64_t bytes, bool vram, int cat, uint32_t type) {
	const uint64_t n = g_fallos.fetch_add(1, std::memory_order_relaxed) + 1;
	if (vram) g_fallos_vram.fetch_add(1, std::memory_order_relaxed);
	g_fallos_mib.fetch_add((bytes + (1u << 20u) - 1) >> 20u, std::memory_order_relaxed);
	if (n > 16 && (n & (n - 1)) != 0) return;
	std::printf("[gpu-salud] vkAllocateMemory FALLO #%llu: resultado %d (%s), %.1f MiB, tipo %u (%s), %s | en total %llu fallos "
	            "(%llu en VRAM, %llu MiB pedidos)\n",
	            static_cast<unsigned long long>(n), result,
	            result == -2 ? "sin memoria de video" : result == -1 ? "sin memoria del sistema" : result == -4 ? "dispositivo perdido" : "otro",
	            static_cast<double>(bytes) / 1048576.0, type, vram ? "VRAM" : "sistema", CatNombre(cat),
	            static_cast<unsigned long long>(n), static_cast<unsigned long long>(g_fallos_vram.load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(g_fallos_mib.load(std::memory_order_relaxed)));
	std::fflush(stdout);
}

} // namespace GpuSalud
