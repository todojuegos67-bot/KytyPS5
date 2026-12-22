// (ram-23) local/ram-minuto.h y lo que local/ram-vistas.h cuenta para el: el reparto y las muestras.
// g++ -std=c++20 -O2 -I src tests/RamMinutoTests.cpp && ./a.out   (-DFALLO=1: el paso sin tope; 2: sin el tope de lo comprometido)
#include "local/ram-minuto.h"
#include "local/ram-vistas.h"

#include <cstdio>
#include <random>
#ifndef FALLO
#define FALLO 0
#endif
using namespace RamMinuto;
int main() {
	uint64_t   n = 0, mal = 0;
	const auto mira = [&](bool b, const char* q) { n++; if (!b && mal++ < 9) std::printf("  mal: %s\n", q); };
	std::mt19937_64 az(3);
	for (int i = 0; i < 3000000; i++) {
		const uint64_t tam = (1 + az() % (az() % 2 ? 600 : 70000)) * 65536;
		uint64_t       p   = PasoDe(tam);
#if FALLO == 1
		p = MiB;
#endif
		mira(p % 4096 == 0 && p >= MiB && (tam + p - 1) / p <= 256 + (tam <= 256 * MiB ? 0u : 0u), "256 muestras como mucho");
		const uint64_t com = az() % (tam + 1), mir = az() % 257, ram = mir ? az() % (mir + 1) : 0;
		uint64_t       e   = Estima(tam, com, ram, mir);
#if FALLO == 2
		e = mir ? tam * ram / mir : 0;
#endif
		mira(e <= com && (mir != 0 || e == 0) && (ram != 0 || e == 0) && (ram != mir || mir == 0 || e == com), "la estima");
	}
	mira(ParteDe(uint64_t {1} << 30u, 0x04, 0) == Pools && ParteDe(64 * MiB, 0x04, 0) == Resto && ParteDe(uint64_t {1} << 30u, 0x04, 0xFFEEFFEEu) == Monton &&
	         ParteDe(4 * MiB, 0x04, 0xDDEEDDEEu) == Monton && ParteDe(uint64_t {1} << 30u, 0x404, 0) == Grafica && ParteDe(2 * MiB, 0x40, 0) == Resto, "de quien es");
	Freno f; f.Nota(900); f.Nota(2000); f.Nota(1001); mira(!f.Fuera() && f.mayor_us == 2000, "dos lentas"); f.Nota(1500); mira(f.Fuera(), "tres, fuera");
	// El muestreo del juego: mapeado al azar, una parte en RAM.
	double peor = 0;
	for (int v = 0; v < 400; v++) {
		std::vector<RamVistas::Tramo> t;
		std::vector<std::vector<bool>> en;
		uint64_t dir = 1ull << 40u, real = 0;
		for (int k = 0; k < 800; k++) {
			const uint64_t trozos = 1 + az() % 400;
			t.push_back({dir, trozos * 65536, 0}); dir += trozos * 65536 * 2;
			std::vector<bool> r(trozos);
			const auto parte = az() % 101; // (en RAM a rachas, como de verdad)
			bool      a = az() % 100 < parte;
			for (size_t i = 0; i < trozos; i++) { if (az() % 8 == 0) a = az() % 100 < parte; r[i] = a; real += a ? 65536 : 0; }
			en.push_back(r);
		}
		RamVistas::Vuelta u; auto copia = t; u.Empieza(std::move(copia), RamVistas::Muestras, az());
		size_t k = 0; uint64_t d = 0, m = 0;
		while (u.Siguiente(&k, &d)) { const bool p = en[k][d / 65536]; u.Nota(false); u.NotaPresente(p); m++; }
		peor = std::max(peor, std::abs(static_cast<double>(u.Presentes()) - static_cast<double>(real)) / static_cast<double>(u.Total()));
		mira(m == RamVistas::Muestras && u.Dobles() == 0, "todas las muestras");
	}
	mira(peor < 0.03, "error del muestreo < 3 % de lo mapeado");
	std::printf("fallo %d: %llu casos, %llu mal; error peor del muestreo %.2f %% de lo mapeado\n", FALLO, (unsigned long long)n, (unsigned long long)mal, peor * 100);
	return mal != 0;
}
