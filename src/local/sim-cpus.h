// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (sim-cpus, 11-29) KYTY_SIM_CPUS=<n> (1-63): simula una CPU pequena en un PC grande. `start /affinity FF` no servia:
// LocalPlatform::ApplyGameCpus devolvia al proceso TODAS las CPUs (SetProcessAffinityMask(system), log 20261129-195408:
// "shader work on all 32 CPUs", [hilos-modestos] 16 nucleos) y cpu5/cpu-auto contaban hilos con hardware_concurrency.
// Con KYTY_SIM_CPUS el proceso se queda en las n primeras CPUs logicas (Windows numera juntos los dos hilos de un
// nucleo: 8 = 4 nucleos con SMT, 6 = 3 nucleos), sus hijos lo heredan (compat, precompilacion), ApplyGameCpus no lo
// amplia y AllCpus / cpu5 / cpu-auto / los pools cuentan solo esas. Sin la variable: nada cambia.
#pragma once
#include <cstdint>
#include <cstdlib>

namespace SimCpus {
// (cpu-vieja, 11-30) KYTY_SIM_CPU_VIEJA=1: CPU vieja de 4 nucleos / 8 hilos. Los 4 primeros nucleos fisicos (sus 8
// hilos SMT) del CCD SIN 3D V-Cache (el de L3 mas pequena; si no hay CCD asimetrico, los de EfficiencyClass mas baja;
// si no, los 4 primeros nucleos), y menos frecuencia (EcoQoS + ciclo de trabajo, local-platform.cpp StartCpuVieja).
inline bool Vieja() {
	const char* v = std::getenv("KYTY_SIM_CPU_VIEJA");
	return v != nullptr && v[0] == '1';
}
// La mascara de la CPU vieja (la pone local-platform.cpp en Windows; sin ella, las 8 primeras CPUs).
inline uint64_t (*g_vieja_mask)(uint64_t system) = nullptr;
// 0: apagado.
inline int N() {
	if (Vieja()) return 8; // (cpu-vieja: lo que ve el emulador, la ruta de KYTY_SIM_CPUS=8)
	// (Read each time: settings.ini extra= puts it in the process before the CPU is counted.)
	const char* v = std::getenv("KYTY_SIM_CPUS");
	const int   k = v != nullptr ? std::atoi(v) : 0;
	return k >= 1 && k <= 63 ? k : 0;
}
// (sim-cpus2) Los hilos logicos que cuentan los repartos (precompilacion, warmup): los simulados si los hay.
inline unsigned Logical(unsigned real) {
	const int n = N();
	return n != 0 && static_cast<unsigned>(n) < real ? static_cast<unsigned>(n) : real;
}
// Pura (banco): las n primeras CPUs de `system`.
inline uint64_t MaskFrom(uint64_t system, int n) {
	uint64_t mask = 0;
	for (int bit = 0; bit < 64 && n > 0; bit++) {
		if ((system >> bit) & 1u) {
			mask |= uint64_t {1} << bit;
			n--;
		}
	}
	return mask;
}
// Las CPUs simuladas: las de la CPU vieja si esta puesta, si no las n primeras.
inline uint64_t Mask(uint64_t system, int n) {
	if (Vieja() && g_vieja_mask != nullptr)
		if (const uint64_t m = g_vieja_mask(system); m != 0) return m;
	return MaskFrom(system, n);
}
} // namespace SimCpus
