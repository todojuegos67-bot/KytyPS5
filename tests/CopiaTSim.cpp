// (int-cachet, docs §41, arreglo 1) Simulacion con hilos reales de mt/copiaT.h: el juego escribe rangos (constantes) por
// envio y solo los reescribe tras mover la epoca de observacion (algunas escrituras sueltas fallan pagina: mueven antes
// la epoca de su region); 1-4 hilos T copian a su anillo; la serie valida en orden; la "GPU" ejecuta en orden y comprueba
// los bytes del anillo. Fallos: copia validada con bytes distintos de los del envio (serie) o anillo pisado antes de
// ejecutar (GPU). uso: CopiaTSim <envios> <hilos T> [control 0-3] [semilla] [bytes del anillo] [juego fiel 0/1]
#include "graphics/guest_gpu/mt/copiaT.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

using namespace Libs::Graphics::Mt::CopiaT;

namespace {
constexpr uint64_t RegionB = 64 * 1024, Regiones = 16, Palabras = RegionB * Regiones / 4;
std::atomic<uint32_t>* g_mem;
std::atomic<uint64_t>  g_obs {1};
std::atomic<uint64_t>  g_reg[Regiones];

struct Fuente {
	[[nodiscard]] uint64_t Observacion() const { return g_obs.load(std::memory_order_seq_cst); }
	[[nodiscard]] uint64_t TamRegion() const { return RegionB; }
	[[nodiscard]] bool     Region_(uint64_t r, uint64_t& e) const {
		if (r >= Regiones) return false;
		e = g_reg[r].load(std::memory_order_seq_cst);
		return true;
	}
	[[nodiscard]] bool Region(uint64_t r, uint64_t& e) const { return Region_(r, e); }
	void CopiaBytes(uint8_t* dst, const uint8_t* src, uint64_t n) const {
		const uint64_t w0 = reinterpret_cast<uintptr_t>(src) / 4;
		for (uint64_t i = 0; i < n / 4; ++i) {
			const uint32_t v = g_mem[w0 + i].load(std::memory_order_relaxed);
			std::memcpy(dst + i * 4, &v, 4);
		}
	}
};
// valor de la palabra w escrita para el envio s
uint32_t Valor(uint64_t s, uint64_t w) { return static_cast<uint32_t>((s * 0x9e3779b97f4a7c15ull) ^ (w * 0xbf58476d1ce4e5b9ull) ^ (w >> 7)); }

struct Draw {
	uint64_t dir, tam; // bytes (dir = direccion "del juego": indice de palabra * 4)
};
struct Envio {
	uint64_t          s;
	std::vector<Draw> draws;
};
struct Hecho { // lo que un T dejo para la draw
	int      res = -1;
	uint32_t hilo = 0;
	uint64_t off = 0;
	Prueba   p {};
	std::atomic<bool> listo {false};
};
} // namespace

int main(int argc, char** argv) {
	const uint64_t envios = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2000;
	const uint32_t hilos  = argc > 2 ? static_cast<uint32_t>(std::atoi(argv[2])) : 3;
	const int      ctrl   = argc > 3 ? std::atoi(argv[3]) : 0;
	const uint64_t seed   = argc > 4 ? std::strtoull(argv[4], nullptr, 10) : 1;
	const bool     fiel   = argc > 6 && std::atoi(argv[6]) == 1; // juego fiel: reescribe solo tras ver terminado el envio anterior
	Controles      c;
	c.sin_observacion = ctrl == 1;
	c.reusar_antes    = ctrl == 2;
	c.copia_corta     = ctrl == 3;
	g_mem = new std::atomic<uint32_t>[Palabras];
	for (uint64_t w = 0; w < Palabras; ++w) g_mem[w].store(0, std::memory_order_relaxed);
	for (auto& r: g_reg) r.store(1);
	// Rangos fijos (las constantes de cada draw): 64 por envio, 16 B..8 KiB, algunos cruzan region.
	std::mt19937_64       rng(seed);
	std::vector<Draw>     rangos(64);
	for (auto& d: rangos) {
		d.tam = (16 + rng() % 8192) & ~uint64_t {3};
		d.dir = (rng() % (RegionB * Regiones - d.tam)) & ~uint64_t {3};
	}
	const Fuente f;
	const uint64_t Cap = argc > 5 ? std::strtoull(argv[5], nullptr, 10) : (1u << 20); // (pequeno: el anillo da la vuelta a menudo)
	std::vector<std::vector<uint8_t>> mem_anillo(hilos, std::vector<uint8_t>(Cap));
	std::vector<std::unique_ptr<Anillo>> an;
	for (uint32_t i = 0; i < hilos; ++i) an.push_back(std::make_unique<Anillo>(mem_anillo[i].data(), Cap, c));
	std::atomic<uint64_t> completado {0}, publicado {0}, validado {0};
	std::vector<std::atomic<uint64_t>> obs_envio(envios + 2);
	std::vector<std::unique_ptr<Hecho[]>> hechos(envios + 1);
	for (auto& h: hechos) h = std::make_unique<Hecho[]>(rangos.size());
	std::atomic<uint64_t> fallos_serie {0}, fallos_gpu {0}, copiadas {0}, validas {0}, huecos {0}, draws {0};
	std::atomic<bool> fin {false};
	// Juego: escribe el envio s (tras mover la observacion), lo publica; 1/8 de las veces espera a la GPU antes de seguir.
	std::thread juego([&] {
		std::mt19937_64 r(seed * 7 + 1);
		for (uint64_t s = 1; s <= envios; ++s) {
			if (fiel || r() % 8 == 0) while (completado.load() + (fiel ? 1 : 2) < s) std::this_thread::yield();
			g_obs.fetch_add(1, std::memory_order_seq_cst); // (supo que la GPU avanzo: puede reescribir)
			for (const auto& d: rangos) {
				if (r() % 4 == 0) g_reg[d.dir / RegionB].fetch_add(1, std::memory_order_seq_cst); // (falta de pagina)
				for (uint64_t w = d.dir / 4; w < (d.dir + d.tam) / 4; ++w) g_mem[w].store(Valor(s, w), std::memory_order_relaxed);
			}
			obs_envio[s].store(g_obs.load());
			std::atomic_thread_fence(std::memory_order_seq_cst);
			publicado.store(s, std::memory_order_seq_cst);
			// y escrituras del envio siguiente ANTES de que nadie copie este (el caso de la carrera): con la observacion movida
			if (!fiel && r() % 3 == 0 && s < envios) {
				g_obs.fetch_add(1, std::memory_order_seq_cst);
				const auto& d = rangos[r() % rangos.size()];
				for (uint64_t w = d.dir / 4; w < (d.dir + d.tam) / 4; ++w) g_mem[w].store(Valor(s + 1, w), std::memory_order_relaxed);
			}
			while (validado.load() + 4 < s) std::this_thread::yield(); // (la pasada no adelanta mas de 4 envios)
		}
	});
	// Hilos T: cada uno las draws d con d % hilos == i del envio s.
	std::vector<std::thread> ts;
	for (uint32_t i = 0; i < hilos; ++i)
		ts.emplace_back([&, i] {
			for (uint64_t s = 1; s <= envios; ++s) {
				while (publicado.load(std::memory_order_seq_cst) < s) std::this_thread::yield();
				for (size_t d = i; d < rangos.size(); d += hilos) {
					auto& h = hechos[s][d];
					const Res res = Copia(f, *an[i], reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(rangos[d].dir)), rangos[d].dir,
					                      rangos[d].tam, s, completado.load(std::memory_order_acquire), obs_envio[s].load(), h.off, h.p, c);
					h.res  = static_cast<int>(res);
					h.hilo = i;
					h.listo.store(true, std::memory_order_release);
				}
			}
		});
	// Serie + GPU (la GPU en otro hilo, en orden): la serie valida y pasa el envio; la GPU comprueba el anillo y completa.
	std::atomic<uint64_t> a_gpu {0};
	std::vector<std::vector<int>> ok_envio(envios + 1);
	std::thread gpu([&] {
		for (uint64_t s = 1; s <= envios; ++s) {
			while (a_gpu.load(std::memory_order_acquire) < s) std::this_thread::yield();
			for (size_t d = 0; d < rangos.size(); ++d) {
				if (!ok_envio[s][d]) continue;
				const auto& h = hechos[s][d];
				const uint8_t* m = mem_anillo[h.hilo].data() + h.off;
				for (uint64_t w = 0; w < rangos[d].tam / 4; ++w) {
					uint32_t v;
					std::memcpy(&v, m + w * 4, 4);
					if (v != Valor(s, rangos[d].dir / 4 + w)) { ++fallos_gpu; break; }
				}
			}
			if ((s & 7) == 0) std::this_thread::yield(); // (GPU algo lenta)
			completado.store(s, std::memory_order_release);
		}
	});
	for (uint64_t s = 1; s <= envios; ++s) {
		ok_envio[s].assign(rangos.size(), 0);
		for (size_t d = 0; d < rangos.size(); ++d) {
			auto& h = hechos[s][d];
			while (!h.listo.load(std::memory_order_acquire)) std::this_thread::yield();
			++draws;
			if (h.res != static_cast<int>(Res::Copiada)) { ++huecos; continue; }
			++copiadas;
			if (!Valida(f, h.p, s, s, c)) { ++huecos; continue; }
			++validas;
			ok_envio[s][d] = 1;
			// la copia validada tiene que ser la del envio s (los bytes que la GPU de este envio tiene que leer)
			const uint8_t* m = mem_anillo[h.hilo].data() + h.off;
			for (uint64_t w = 0; w < rangos[d].tam / 4; ++w) {
				uint32_t v;
				std::memcpy(&v, m + w * 4, 4);
				if (v != Valor(s, rangos[d].dir / 4 + w)) { ++fallos_serie; break; }
			}
		}
		validado.store(s);
		a_gpu.store(s, std::memory_order_release);
	}
	juego.join();
	for (auto& t: ts) t.join();
	gpu.join();
	std::printf("CopiaTSim envios %llu hilos %u control %d: draws %llu, copiadas %llu, validadas (sin corte) %llu (%.1f %%), huecos %llu | FALLOS serie %llu, GPU %llu -> %s\n",
	            (unsigned long long)envios, hilos, ctrl, (unsigned long long)draws.load(), (unsigned long long)copiadas.load(),
	            (unsigned long long)validas.load(), 100.0 * validas.load() / (draws.load() ? draws.load() : 1), (unsigned long long)huecos.load(),
	            (unsigned long long)fallos_serie.load(), (unsigned long long)fallos_gpu.load(),
	            fallos_serie + fallos_gpu == 0 ? "OK" : "FALLOS");
	return fallos_serie + fallos_gpu == 0 ? 0 : 1;
}
