#pragma once
// (espera-giro) Esperas activas de cerrojos que ceden de verdad, solo con PocasCpus::Activo() (16 CPUs o menos;
// KYTY_ESPERA_DORMIR=0 lo apaga). Paradas de 4.6-7.2 s con 8 CPUs simuladas: el render (HIGHEST) gasta CPU durante la
// parada y las faltas del hilo de envio tardan ~1 ms. Inversion de prioridad: quien espera gira con _mm_pause o cede con
// SwitchToThread / this_thread::yield, que solo dejan correr a otro hilo listo en la MISMA CPU (yield: de igual o mayor
// prioridad); el dueno, quitado de la CPU dentro del cerrojo, no vuelve hasta el empujon anti-inanicion de Windows (~4 s).
// Aqui: 512 PAUSE, 64 cesiones y despues Sleep(1) hasta el cerrojo. Inactivo: cada sitio hace lo de antes.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <thread>
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <immintrin.h>
#endif

#include "local/pocas-cpus.h"

namespace EsperaGiro {
[[nodiscard]] inline bool On() noexcept {
	static const bool on = PocasCpus::Activo();
	return on;
}
inline std::atomic<uint64_t> g_dormidas {0};
inline void Paso(uint32_t& vuelta) noexcept {
	++vuelta;
	if (vuelta < 512) {
		_mm_pause();
	} else if (vuelta < 512 + 64) {
		std::this_thread::yield();
	} else {
		g_dormidas.fetch_add(1, std::memory_order_relaxed);
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}
} // namespace EsperaGiro
