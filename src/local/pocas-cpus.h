#pragma once
// (pocas-cpus, 11-30) Solo con 16 CPUs logicas o menos (las simuladas con KYTY_SIM_CPUS): lo que con pocos nucleos para
// el juego 4.6-7.2 s (logs 20261129-203947-818, 214451-775, 221652-158, KYTY_SIM_CPUS=8; en 32 hilos no pasa):
//   - EsperaGiro (espera-giro.h): los cerrojos de giro duermen tras 512 PAUSE + 64 cesiones (inversion de prioridad).
//   - Diagnosticos que recorren la memoria del proceso sin KYTY_TECHO, a su valor 0 si no estan puestos: KYTY_RAM_EMU,
//     KYTY_RAM_LINE, KYTY_PRIVATE_RESIDENCY, KYTY_RESIDENCY_LOG, KYTY_GPU_RESIDENCY, KYTY_MEMMAP.
// Con 17+ CPUs nada cambia (en 32 hilos el build entero empeoro con espera-giro). KYTY_ESPERA_DORMIR=0 lo apaga todo
// (como 102f9904); =1 lo enciende con cualquier CPU.
#include <cstdio>
#include <cstdlib>

#include "local/local-platform.h"

namespace PocasCpus {
[[nodiscard]] inline bool Activo() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_ESPERA_DORMIR");
		if (v != nullptr && v[0] == '0') return false;
		if (v != nullptr && v[0] == '1') return true;
		return LocalPlatform::AllCpus() <= 16;
	}();
	return on;
}
// Arranque, antes de que nada lea esas variables (emulator.cpp).
inline void ApplyDefaults() {
	const bool on = Activo();
	std::printf("[pocas-cpus] %u CPUs: %s (KYTY_ESPERA_DORMIR=0 lo apaga)\n", LocalPlatform::AllCpus(),
	            on ? "cerrojos que duermen y diagnosticos de memoria apagados" : "sin cambios");
	std::fflush(stdout);
	if (!on) return;
	for (const char* k: {"KYTY_RAM_EMU", "KYTY_RAM_LINE", "KYTY_PRIVATE_RESIDENCY", "KYTY_RESIDENCY_LOG", "KYTY_GPU_RESIDENCY",
	                     "KYTY_MEMMAP"}) {
		if (const char* v = std::getenv(k); v != nullptr && *v != '\0') continue;
#if defined(_WIN32)
		_putenv_s(k, "0");
#else
		setenv(k, "0", 1);
#endif
	}
}
} // namespace PocasCpus
