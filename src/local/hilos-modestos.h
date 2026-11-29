// (hilos-modestos, 11-29) Pools de hilos del emulador segun los NUCLEOS FISICOS que el proceso puede usar (su mascara de
// afinidad: `start /affinity` simula una CPU pequena en un PC grande). Solo actua con 8 nucleos fisicos o menos (6-8
// nucleos / 12-16 hilos): ahi los pools que se calculaban por hilos logicos (tabla = hilos/2: 6-8 hilos; optimizado =
// hilos/4: 3-4) se ponen en los hermanos SMT del render y del MainThread en cada rafaga de compilacion de una zona.
//   tabla (pipelines de dispatch/draw en modo tabla): min(actual, max(2, fisicos - 2)) -> 6c: 4 (era 6), 8c: 6 (era 8):
//     dos nucleos enteros (con sus dos hilos) quedan para el render y el MainThread
//   optimizado (re-compilacion optimizada en segundo plano, NVIDIA; nadie la espera): max(1, fisicos / 4) -> 6c: 1, 8c: 2
//   compilacion normal (Workers): sin cambio (hilos/4 = 3-4; el render espera a veces por ellos: menos hilos = mas espera)
// Precarga/warmup ya van a hilos/8 (min 2) bajo 24 hilos (KYTY_SPARE_SMALL, e4056105). 9+ nucleos fisicos: sin cambio.
// KYTY_HILOS_MODESTOS=0 lo apaga; =1 lo fuerza con cualquier CPU (para probar en un PC grande con la mascara).
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace HilosModestos {
enum class Pool { Tabla, Optimizado };
// Pura (banco): `actual` lo que el pool pediria sin esto; `fisicos` nucleos fisicos de la mascara; `modo` 0 apagado, 1
// forzado, -1 automatico.
inline uint32_t Calcular(Pool pool, uint32_t actual, uint32_t fisicos, int modo) {
	if (modo == 0 || fisicos == 0) return actual;
	if (modo < 0 && fisicos > 8) return actual;
	uint32_t limite = 0;
	switch (pool) {
		case Pool::Tabla: limite = std::max(2u, fisicos > 2 ? fisicos - 2 : 0u); break;
		case Pool::Optimizado: limite = std::max(1u, fisicos / 4u); break;
	}
	return std::max(1u, std::min(actual, limite));
}
inline int Modo() {
	static const int modo = [] {
		const char* v = std::getenv("KYTY_HILOS_MODESTOS");
		return v == nullptr || *v == '\0' ? -1 : (v[0] == '0' ? 0 : 1);
	}();
	return modo;
}
// `fisicos`: LocalPlatform::PhysicalCoresInAffinity(). Una linea por pool al crearlo.
inline uint32_t Hilos(Pool pool, uint32_t actual, uint32_t fisicos) {
	const uint32_t n = Calcular(pool, actual, fisicos, Modo());
	std::printf("[hilos-modestos] pool %s: %u hilos (sin esto %u; %u nucleos fisicos en la mascara; %s)\n",
	            pool == Pool::Tabla ? "tabla" : "optimizado", n, actual, fisicos,
	            Modo() == 0 ? "KYTY_HILOS_MODESTOS=0" : (n != actual ? "recortado" : "sin cambio"));
	std::fflush(stdout);
	return n;
}
} // namespace HilosModestos
