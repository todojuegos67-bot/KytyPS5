// (ram-duenos) g++ -std=c++20 -O1 -fsanitize=address,undefined -I src tests/RamDuenosTests.cpp -o /tmp/duenos && /tmp/duenos [1|3]
// (0 fallos sin error metido; con 1 (prioridad al reves) o 3 (granulo equivocado) tiene que fallar).
#include "local/ram-duenos.h"
#include <cstdio>
#include <random>
// Prueba de RamDuenos::Celdas / DuenoDe contra un modelo por fuerza bruta (granulos de 64 KiB), con errores metidos.
int main(int argc, char** argv) {
	const int fallo = argc > 1 ? std::atoi(argv[1]) : 0;
	std::mt19937_64 rng(7);
	uint64_t casos = 0, fallos = 0;
	const uint64_t G = RamDuenos::Granulo, Base = 0x1000000000ull;
	for (int ronda = 0; ronda < 4000; ronda++) {
		std::vector<RamDuenos::Rango> img, buf, todos;
		const int n = static_cast<int>(rng() % 40);
		for (int i = 0; i < n; i++) {
			uint64_t b = Base + (rng() % 2000) * 4096, e = b + 1 + (rng() % 300) * 4096 + rng() % 4096;
			uint8_t d = static_cast<uint8_t>(rng() % RamDuenos::Duenos);
			if (rng() % 20 == 0) e = b; // vacio
			(d == RamDuenos::Bufer ? buf : img).push_back({b, e, d});
			todos.push_back({b, e, d});
		}
		auto i2 = img; auto b2 = buf;
		RamDuenos::PublicarImagenes(i2);
		RamDuenos::PublicarBuferes(b2);
		std::vector<RamDuenos::Celda> celdas;
		if (!RamDuenos::Celdas(celdas)) { fallos++; continue; }
		for (int k = 0; k < 500; k++) {
			const uint64_t dir = Base - 4 * G + (rng() % (2400 * 4096 / 1));
			int esperado = -1;
			for (const auto& r: todos) {
				if (r.e <= r.b) continue;
				const uint64_t g = dir / G;
				if (g >= r.b / G && g <= (r.e - 1) / G && (esperado < 0 || r.d < esperado)) esperado = r.d;
			}
			int d = RamDuenos::DuenoDe(celdas, dir);
			if (fallo == 1 && d >= 0) d = RamDuenos::Duenos - 1 - d; // prioridad al reves
			if (fallo == 2 && d < 0 && esperado >= 0) d = esperado;  // (control: no cambia nada)
			if (fallo == 3) d = RamDuenos::DuenoDe(celdas, dir + G);  // granulo equivocado
			casos++;
			if (d != esperado) fallos++;
		}
	}
	std::printf("ram-duenos: %llu casos, %llu fallos (error metido %d)\n", (unsigned long long)casos, (unsigned long long)fallos, fallo);
	return fallos != 0;
}
