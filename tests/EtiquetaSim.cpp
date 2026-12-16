// (int-tramos, docs §41) Etiqueta a mitad de la DCB sin acabar la pasada (FotoMtEtiqueta): la serie publica su posicion
// (Reparto::Cola::Pasa) y espera a que ningun T este dentro de una draw por debajo (en_k); T anuncia en_k, barrera, y mira
// Sigue (Tarde o posicion de la serie). Tras la espera, el "juego" reutiliza la memoria de las draws ya pasadas (la
// envenena): un T que la lea dentro de una draw es un FALLO. Hilos reales; con TSan.
// Controles: 1 la serie no espera a en_k; 2 T no vuelve a mirar Sigue tras anunciarse; 3 sin Pasa (posicion sin publicar).
// g++ -std=c++20 -O2 -pthread -I src tests/EtiquetaSim.cpp -o /tmp/etiqueta && /tmp/etiqueta [dcbs] [draws] [control]
#include "graphics/guest_gpu/mt/reparto.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <random>
#include <thread>
#include <vector>

namespace R = Libs::Graphics::Mt::Reparto;

int main(int argc, char** argv) {
	const uint32_t dcbs    = argc > 1 ? static_cast<uint32_t>(std::atoi(argv[1])) : 2000;
	const uint32_t draws   = argc > 2 ? static_cast<uint32_t>(std::atoi(argv[2])) : 2000;
	const int      control = argc > 3 ? std::atoi(argv[3]) : 0;
	constexpr uint32_t Hilos = 3;
	uint64_t fallos = 0, leidas = 0, etiquetas = 0;
	std::mt19937 rng(5);
	for (uint32_t d = 0; d < dcbs; ++d) {
		auto cola = std::make_unique<R::Cola>();
		std::vector<std::atomic<uint32_t>> mem(draws); // memoria de cada draw: 1 viva, 0 reutilizada por el juego
		for (auto& m: mem) m.store(1, std::memory_order_relaxed);
		std::atomic<uint32_t> en_k[Hilos];
		for (auto& e: en_k) e.store(UINT32_MAX);
		std::atomic<uint64_t> f {0}, l {0};
		cola->EmpiezaSerie();
		cola->Empieza(Hilos);
		// la pasada: todos los tramos (sin cortes) antes de empezar, como si fuera muy por delante
		for (uint32_t i = 0; i < draws; ++i) (void)cola->Agrega(i, 0);
		cola->Fin();
		std::vector<std::thread> ts;
		for (uint32_t h = 0; h < Hilos; ++h)
			ts.emplace_back([&, h] {
				for (uint32_t t; (t = cola->Toma()) != R::Ninguno;) {
					if (!cola->Empieza(t, h)) continue;
					const auto& tr = (*cola)[t];
					for (uint32_t k = tr.primera; k < tr.primera + tr.n; ++k) {
						if (!cola->Sigue(t, k)) break;
						for (int s = 0; s < 400; ++s) std::atomic_signal_fence(std::memory_order_seq_cst); // (trabajo entre mirar y anunciarse)
						en_k[h].store(k, std::memory_order_seq_cst);
						std::atomic_thread_fence(std::memory_order_seq_cst);
						if (control != 2 && !cola->Sigue(t, k)) { en_k[h].store(UINT32_MAX, std::memory_order_seq_cst); break; }
						for (int r = 0; r < 4; ++r) { // la draw lee su memoria varias veces
							l.fetch_add(1, std::memory_order_relaxed);
							if (mem[k].load(std::memory_order_acquire) == 0) f.fetch_add(1, std::memory_order_relaxed);
							for (int s = 0; s < 300; ++s) std::atomic_signal_fence(std::memory_order_seq_cst); // (la draw tarda)
						}
						en_k[h].store(UINT32_MAX, std::memory_order_seq_cst);
					}
					(void)cola->Termina(t);
				}
			});
		// la serie: avanza draw a draw (no reclama: todo tramo queda sin decidir, el caso que solo protege la posicion);
		// etiquetas al azar; tras cada una, el juego reutiliza la memoria de lo ya pasado
		uint32_t liberado = 0;
		for (uint32_t i = 0; i < draws; ++i) {
			if (rng() % 16u == 0) {
				const uint32_t pos = i;
				if (control != 3) cola->Pasa(pos);
				std::atomic_thread_fence(std::memory_order_seq_cst);
				if (control != 1)
					for (auto& e: en_k)
						while (e.load(std::memory_order_seq_cst) < pos) std::this_thread::yield();
				for (; liberado < pos; ++liberado) mem[liberado].store(0, std::memory_order_release);
				++etiquetas;
			}
			for (int s = 0; s < 50; ++s) std::atomic_signal_fence(std::memory_order_seq_cst);
		}
		for (auto& t: ts) t.join();
		fallos += f.load(), leidas += l.load();
	}
	std::printf("EtiquetaSim control %d: %u DCB x %u draws, etiquetas %llu, lecturas de T %llu, FALLOS (memoria reutilizada leida) %llu\n", control,
	            dcbs, draws, static_cast<unsigned long long>(etiquetas), static_cast<unsigned long long>(leidas), static_cast<unsigned long long>(fallos));
	if (control == 0) return std::printf(fallos ? "FALLO\n" : "OK\n"), fallos ? 1 : 0;
	return std::printf(fallos ? "control DETECTADO\n" : "control NO detectado\n"), fallos ? 0 : 1;
}
