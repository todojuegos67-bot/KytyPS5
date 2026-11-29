// (hilos-modestos) Banco: CPUs simuladas (nucleos con 2 hilos SMT) y mascaras de afinidad como `start /affinity`; cuenta
// los nucleos fisicos de la mascara como LocalPlatform::PhysicalCoresInAffinity y los hilos de cada pool.
// g++ -std=c++20 -I.. hilos-modestos-bench.cpp && ./a.out
#include "../hilos-modestos.h"
#include <cstdio>
#include <vector>

static uint32_t Fisicos(uint32_t nucleos, uint32_t smt, uint64_t mascara) {
	uint32_t n = 0;
	for (uint32_t c = 0; c < nucleos; c++) {
		const uint64_t hilos = ((uint64_t {1} << smt) - 1) << (c * smt);
		if ((hilos & mascara) != 0) n++;
	}
	return n;
}
int main() {
	struct Caso { const char* nombre; uint32_t nucleos, smt; uint64_t mascara; };
	const std::vector<Caso> casos = {
	    {"Ryzen 5 5600 (6c/12h)", 6, 2, 0xfff},           {"Ryzen 7 5700X (8c/16h)", 8, 2, 0xffff},
	    {"9950X3D completo (16c/32h)", 16, 2, 0xffffffff}, {"9950X3D /affinity FFF (6c)", 16, 2, 0xfff},
	    {"9950X3D /affinity FFFF (8c)", 16, 2, 0xffff},    {"9950X3D /affinity 5555 (8c, 1 hilo/nucleo)", 16, 2, 0x5555},
	    {"i5 sin SMT (6c/6h)", 6, 1, 0x3f},              {"4c/8h", 4, 2, 0xff}};
	int fallos = 0;
	for (const auto& c: casos) {
		uint32_t hilos = 0;
		for (uint64_t m = c.mascara; m; m >>= 1) hilos += m & 1;
		const uint32_t f = Fisicos(c.nucleos, c.smt, c.mascara);
		const uint32_t tabla0 = std::max(2u, hilos / 2u), opt0 = std::max(2u, hilos / 4u);
		const uint32_t tabla = HilosModestos::Calcular(HilosModestos::Pool::Tabla, tabla0, f, -1);
		const uint32_t opt   = HilosModestos::Calcular(HilosModestos::Pool::Optimizado, opt0, f, -1);
		const uint32_t off   = HilosModestos::Calcular(HilosModestos::Pool::Tabla, tabla0, f, 0);
		std::printf("%-44s hilos %2u fisicos %2u | tabla %u -> %u | optimizado %u -> %u | =0: %u\n", c.nombre, hilos, f,
		            tabla0, tabla, opt0, opt, off);
		if (off != tabla0) fallos++;
		if (f > 8 && (tabla != tabla0 || opt != opt0)) fallos++;     // (CPU grande: sin cambio)
		if (f <= 8 && tabla + 2 > std::max(f, 4u)) fallos++;         // (deja 2 nucleos libres desde 4)
		if (tabla < 1 || opt < 1) fallos++;
	}
	std::printf("fallos %d\n", fallos);
	return fallos;
}
