#pragma once
// (rango-rapido, 12-02) KYTY_RANGO_RAPIDO=1 (ENCENDIDO por defecto desde el A/B 20261202-192506-486, =0 lo apaga; KYTY_RANGO_RAPIDO_AB=1 en una ventana de KYTY_CONVAR_AB
// lo enciende solo en ella): RegionManager::GetPageRange en linea, con su EXIT fuera, en una funcion fria aparte.
// Perfil 20261202-122939-017 + mapa 5498d4f2a: GetPageRange (0x141a24e30) no estaba en linea: el EXIT de su comprobacion
// (fmt::sprintf en linea) le daba un marco de 0x8f8 B, tres XMM guardados y estado de excepciones, y el PGO la dejo entre
// el codigo de arranque del CRT. 9266 muestras propias (2,73 % del hilo de render), 7844 en sus primeros 0x40 bytes
// (7310 en +0x23, el prologo); 8326 llegan desde MemoryTracker::AnyNoWatch (PolicyBeforeUse de cada
// BufferCache::CpuModificationEpoch: ~35.500 consultas/fot en [censo-coh]). Su trabajo real son 4 instrucciones.
// Apagado (=0, como antes): la misma funcion de siempre (GetPageRangeAntes, fuera de linea, con el EXIT dentro).
#include "local/ab-interruptores.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace RangoRapido {

inline std::atomic<int>  g_modo {-1};
inline std::atomic<int>* g_slot = nullptr;

[[gnu::noinline, gnu::cold]] inline int Leer() {
	const char* v    = std::getenv("KYTY_RANGO_RAPIDO");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	// (12-02, A/B 20261202-192506-486, 7 ciclos quieto, 12 hilos: los dos juntos -1.23 ms/fot de render, 6/6 ciclos,
	// p99 -1.62, max -1.55) Encendido por defecto; =0 lo apaga; KYTY_*_AB en KYTY_CONVAR_AB sigue alternandolo.
	int         modo = 1;
	if (ab != nullptr && std::strstr(ab, "KYTY_RANGO_RAPIDO_AB") != nullptr) modo = 2;
	if (v != nullptr && v[0] == '0') modo = 0;
	else if (v != nullptr && v[0] == '1') modo = 1;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[rango-rapido] KYTY_RANGO_RAPIDO: %s\n",
		            modo == 1   ? "encendido (GetPageRange en linea, EXIT fuera)"
		            : modo == 2 ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_RANGO_RAPIDO_AB=1)"
		                        : "apagado (como antes)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}

[[nodiscard, gnu::always_inline]] inline bool On() {
	int modo = g_modo.load(std::memory_order_relaxed);
	if (modo < 0) [[unlikely]]
		modo = Leer();
	if (modo != 2) return modo == 1;
	return AbInterruptores::Cached(g_slot, "KYTY_RANGO_RAPIDO_AB") != 0;
}

} // namespace RangoRapido
