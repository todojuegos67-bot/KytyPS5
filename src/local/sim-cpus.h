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
// 0: apagado.
inline int N() {
	// (Read each time: the launcher sets it from settings.ini sim_cpu before the game starts.)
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
} // namespace SimCpus
