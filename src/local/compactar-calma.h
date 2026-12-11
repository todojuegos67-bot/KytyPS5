#pragma once
// (compactar-calma, 12-02) KYTY_COMPACTAR_CALMA: la compactacion del pool de bufferes del juego (BufferCache::Defragment,
// VMA: mueve bufferes a otros bloques para devolver los vacios al driver) no empieza pasadas nuevas mientras el hilo de
// render va cargado (algun fotograma de los ultimos 8 con mas de 20 ms de CPU del render); una pasada ya abierta termina
// siempre. Es limpieza de VRAM del emulador, no trabajo del juego: se puede hacer unos segundos despues.
// Datos (KYTY_SIM_CPUS=12): log 20261202-065711-495, al entrar en Boletaria tras la cinematica la compactacion cae entera
// en los 5 s peores (87 de 197 fotogramas de mas de 25 ms): 2897 bufferes movidos (686 MiB, cada uno un VkBuffer nuevo,
// copia, baja y alta en el registro), 103 pasadas, 33,7 ms del hilo de render; log 20261202-052536-635 (12 hilos): 2818
// movidos, 78,7 ms, una sola pasada de 32,52 ms (14 movimientos) en plena entrada; log 20261202-065457-650 (32 hilos):
// 1802 movidos, 16,2 ms. Fuera de la entrada cada compactacion son 1-17 pasadas de <0,8 ms.
// Seguridad: retrasarla solo deja ~0,5 GiB de bloques medio vacios unos segundos mas (no quita memoria a nadie: VMA
// sigue colocando bufferes nuevos en sus huecos). Nunca mas de 60 s seguidos, y nunca si la VRAM usada esta a menos de
// 1 GiB del tope (VramTope).
// Valor: 1 encendido, 0 apagado (como antes). Por defecto encendido con 12 hilos de CPU o menos (los simulados con
// KYTY_SIM_CPUS cuentan: LocalPlatform::AllCpus, como pocas-cpus), apagado con mas.
// Medida: linea "[compactar-calma]" cuando una compactacion espera y cuando por fin empieza (cuanto espero, por que
// empezo); la linea "Game buffers compacted" de siempre da sus ms.
#include "local/parpadeo-detector.h"
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/local-platform.h"
#include "local/vram-tope.h"

namespace CompactarCalma {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v     = std::getenv("KYTY_COMPACTAR_CALMA");
		const int   hilos = static_cast<int>(LocalPlatform::AllCpus());
		const bool  is    = v != nullptr && *v != '\0' ? v[0] != '0' : false; // (mem28) como el 28/11 (99125876c): APAGADO por defecto (antes: 1 con <=12 hilos); =1 lo enciende
		(void)hilos;
		std::printf("[compactar-calma] %s (KYTY_COMPACTAR_CALMA=%s, %d hilos): la compactacion del pool de bufferes del "
		            "juego %s\n",
		            is ? "ON" : "off", v != nullptr ? v : "(por defecto: 0, como el 28/11)", hilos,
		            is ? "espera a 8 fotogramas seguidos con <=20 ms de CPU del render (max 60 s; no con la VRAM a <1 GiB del "
		                 "tope)"
		               : "empieza en cuanto hay hueco, como antes");
		std::fflush(stdout);
		return is;
	}();
	return on;
}

// Hilo de render, una vez por fotograma (BufferCache::Defragment, desde RunCollectors).
struct Estado {
	double                                last_cpu_ms = -1.0;
	uint32_t                              calm        = 0;
	bool                                  holding     = false;
	std::chrono::steady_clock::time_point hold_since {};
	uint32_t                              held_frames = 0;
};

inline Estado& E() {
	static Estado e;
	return e;
}

// Cada fotograma: la CPU del hilo de render desde la llamada anterior.
inline void Frame() {
	auto&        e   = E();
	const double now = LocalPlatform::CurrentThreadCpuMs();
	if (e.last_cpu_ms >= 0.0) {
		const double ms = now - e.last_cpu_ms;
		e.calm          = ms <= 20.0 ? e.calm + 1 : 0;
	}
	e.last_cpu_ms = now;
	if (e.holding) e.held_frames++;
}

// true: no empezar compactacion ni pasada nueva este fotograma.
[[nodiscard]] inline bool Hold(bool starting) {
	if (!On()) return false;
	auto&      e    = E();
	const auto now  = std::chrono::steady_clock::now();
	const char* why = nullptr;
	if (e.calm >= 8) why = "render en calma";
	const uint64_t tope = VramTope::g_tope_bytes.load(std::memory_order_relaxed);
	const uint64_t uso  = VramTope::g_uso_bytes.load(std::memory_order_relaxed);
	if (why == nullptr && tope != 0 && uso + (uint64_t {1} << 30u) >= tope) why = "VRAM cerca del tope";
	if (why == nullptr && e.holding && now - e.hold_since >= std::chrono::seconds(60)) why = "60 s esperando";
	if (why == nullptr) {
		if (!e.holding) {
			e.holding     = true;
			e.hold_since  = now;
			e.held_frames = 0;
			std::printf("[compactar-calma] %s espera: el hilo de render va cargado (CPU >20 ms en los ultimos 8 "
			            "fotogramas)\n",
			            starting ? "una compactacion" : "la siguiente pasada de la compactacion");
			std::fflush(stdout);
		}
		return true;
	}
	if (e.holding) {
		const double s = std::chrono::duration<double>(now - e.hold_since).count();
		ParpadeoDetector::Marca(ParpadeoDetector::Compactacion);
		std::printf("[compactar-calma] empieza tras esperar %.1f s (%u fotogramas): %s\n", s, e.held_frames, why);
		std::fflush(stdout);
		e.holding = false;
	}
	return false;
}

} // namespace CompactarCalma
