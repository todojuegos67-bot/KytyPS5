#pragma once
// (fork-weave-port, shcache) Contadores de la linea "[shaders]": lo compilado DURANTE LA PARTIDA (desde el primer mapa;
// debe ser 0 tras la precompilacion y el calentado) y lo cargado de la cache en disco (KYTY_PREFETCH_CACHE, alias
// KYTY_SPIRV_DISK). Solo se cuentan fallos de cache (traducciones y creaciones de pipeline), nunca cada draw.
// Basado en el trabajo de todojuegos67-bot/kytyps5 (GPL-2).
#include <atomic>
#include <cstdint>
#include <cstdio>

namespace ShadersContador {

inline std::atomic<uint64_t> g_traducidos_partida {0}; // programas traducidos por el juego (no calentado/prefetch)
inline std::atomic<uint64_t> g_pipelines_partida {0};  // pipelines compilados por el driver (no del almacen estatico)
inline std::atomic<uint64_t> g_pipelines_render {0};   // de ellos, en el hilo de render (bloqueando: tiron)
inline std::atomic<uint64_t> g_disco {0};              // traducciones cargadas de la cache en disco

inline void Linea(const char* cuando) {
	std::printf("[shaders] %s: compilados durante la partida: %llu traducciones, %llu pipelines (%llu en el hilo de "
	            "render); cargados de disco: %llu\n",
	            cuando, static_cast<unsigned long long>(g_traducidos_partida.load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(g_pipelines_partida.load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(g_pipelines_render.load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(g_disco.load(std::memory_order_relaxed)));
	std::fflush(stdout);
}

} // namespace ShadersContador
