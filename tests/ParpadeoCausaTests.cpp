// (parpadeo-23) local/parpadeo-causa.h: las rachas contra un modelo aparte (millones de notas), errores metidos a proposito, dos
// hilos (TSan) y lo que cuesta un fotograma sin nada.
//   g++ -std=c++20 -O2 -pthread -I src tests/ParpadeoCausaTests.cpp -o p && ./p            (./p <1..4>: con ese error; debe fallar)
//   g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -I src tests/ParpadeoCausaTests.cpp -o t && ./t 0 hilos
#include "local/parpadeo-causa.h"
#include <map>
#include <random>
#include <thread>
using namespace ParpadeoCausa;
static int g_error = 0;
#define EXIGE(c, ...) do { if (!(c)) { std::printf("FALLO %d: " #c "  ", __LINE__); std::printf(__VA_ARGS__); std::puts(""); std::exit(1); } } while (0)
struct Modelo { uint64_t desde, hasta, ultimo, veces, fotogramas; };
int main(int argc, char** argv) {
	g_error = argc > 1 ? std::atoi(argv[1]) : 0;
	if (argc > 2) { // dos hilos anotando y otro contando fotogramas
		std::freopen("/dev/null", "w", stdout);
		std::atomic<bool> fin {false};
		std::thread a([&] { for (uint32_t i = 0; i < 200000; ++i) Nota(ImagenSinMemoria, i % 7); });
		std::thread b([&] { for (uint32_t i = 0; i < 200000; ++i) Nota(DespachoSinTablas, i % 5); });
		std::thread c([&] { while (!fin.load()) Fotograma(); });
		a.join(), b.join(), fin = true, c.join();
		return 0;
	}
	std::mt19937_64 r(23);
	uint64_t notas = 0, rachas = 0;
	for (int s = 0; s < 2000; ++s) {
		Registro reg;
		std::map<std::pair<int, uint64_t>, Modelo> m;
		const uint32_t claves = 1 + r() % 90; // (a veces mas de las que caben)
		uint64_t ns = 0, sin_sitio = 0;
		for (uint64_t f = 1; f < 3000; ++f) {
			std::map<std::pair<int, uint64_t>, Racha> acabadas;
			reg.Fotograma(f, [&](const Racha& x) { acabadas[{x.causa, x.clave}] = x; });
			for (auto it = m.begin(); it != m.end();) {
				if (f >= it->second.ultimo + (g_error == 1 ? Silencio + 1 : Silencio)) {
					const auto a = acabadas.find(it->first);
					EXIGE(a != acabadas.end(), "racha que no acaba");
					const auto& x = a->second; const auto& y = it->second;
					EXIGE(!x.viva && x.veces == y.veces && x.fotogramas == y.fotogramas + (g_error == 2) && x.desde_ns == y.desde && x.hasta_ns == y.hasta,
					      "cuentas: %llu veces, %llu fotogramas", (unsigned long long)x.veces, (unsigned long long)x.fotogramas);
					acabadas.erase(a), it = m.erase(it), ++rachas;
				} else ++it;
			}
			EXIGE(acabadas.empty(), "racha acabada de mas");
			if (r() % 8 != 0) continue;
			for (uint64_t n = r() % 12; n != 0; --n) {
				const std::pair<int, uint64_t> k {static_cast<int>(r() % Causas), r() % claves};
				ns += r() % 1000 + 1, ++notas;
				const Racha* nueva = reg.Nota(static_cast<Causa>(k.first), k.second, f, ns);
				auto it = m.find(k);
				if (it != m.end()) {
					EXIGE(nueva == nullptr, "empieza dos veces");
					it->second.veces++, it->second.hasta = ns;
					if (it->second.ultimo != f || g_error == 3) it->second.fotogramas++, it->second.ultimo = f;
				} else if (m.size() < Rachas) {
					EXIGE(nueva != nullptr && nueva->clave == k.second && nueva->causa == k.first && nueva->viva, "no empieza");
					m[k] = {ns, ns, f, 1, 1};
				} else { EXIGE(nueva == nullptr, "sin sitio y empieza"); ++sin_sitio; }
			}
			EXIGE(reg.Vivas() == m.size() + (g_error == 4), "vivas %u, modelo %zu", reg.Vivas(), m.size());
		}
		EXIGE(reg.SinSitio() == sin_sitio, "sin sitio");
	}
	std::printf("%llu notas, %llu rachas: iguales al modelo\n", (unsigned long long)notas, (unsigned long long)rachas);
	Nota(DespachoCompilando, 0x6be32a28a3623a8bull);
	for (int i = 0; i < 40; ++i) Fotograma();
	const auto t = std::chrono::steady_clock::now();
	for (int i = 0; i < 100000000; ++i) Fotograma();
	std::printf("un fotograma sin nada: %.2f ns\n", std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t).count() / 1e8);
}
