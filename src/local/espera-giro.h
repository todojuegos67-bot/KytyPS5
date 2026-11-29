#pragma once
// (espera-giro, 11-29) Esperas activas de cerrojos que ceden de verdad. Paradas de 4.6-7.2 s con 8 CPUs simuladas (logs
// 20261129-203947-818, 214451-775, 221652-158, este con [ram-emu] apagado): el render (THREAD_PRIORITY_HIGHEST) gasta CPU
// durante la parada (cpu=2177-4859 ms de 4787-7227) y las faltas del hilo de envio tardan ~1 ms cada una (505/fot).
// Patron de inversion de prioridad: un hilo de prioridad baja o normal suelta un cerrojo de giro tarde porque Windows lo
// quito de la CPU dentro, y quien espera gira con _mm_pause o cede con SwitchToThread / this_thread::yield, que solo
// dejan correr a otro hilo listo en la MISMA CPU (yield: de igual o mayor prioridad). Con las 8 CPUs ocupadas el dueno
// no vuelve hasta el empujon anti-inanicion de Windows (~4 s): justo la duracion de las paradas. Con 32 CPUs siempre hay
// una libre para el dueno: no pasa.
// Aqui: 512 PAUSE, 64 cesiones y despues Sleep(1) (deja correr a cualquier hilo, de cualquier prioridad, en esta CPU)
// hasta que el cerrojo se libere. Sin contencion larga nada cambia (las 512 + 64 primeras vueltas son las de antes).
// KYTY_ESPERA_DORMIR=0: sin el Sleep(1) (como antes).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <thread>
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <immintrin.h>
#endif

namespace EsperaGiro {
inline bool Dormir() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_ESPERA_DORMIR");
		return !(v != nullptr && v[0] == '0');
	}();
	return on;
}
inline std::atomic<uint64_t> g_dormidas {0}; // (Sleep(1) hechos: contencion larga)
// Una vuelta de espera; `vuelta` la cuenta el que espera (empieza en 0).
inline void Paso(uint32_t& vuelta) noexcept {
	++vuelta;
	if (vuelta < 512) {
		_mm_pause();
	} else if (vuelta < 512 + 64 || !Dormir()) {
		std::this_thread::yield();
	} else {
		g_dormidas.fetch_add(1, std::memory_order_relaxed);
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}
} // namespace EsperaGiro
