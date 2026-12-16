// (int-cachet, docs §41, arreglo 1 enganchado) Simulacion con hilos reales de LO QUE CORRE EN EL EMULADOR:
// CopiaT::HazConPrueba (T, GrabaUltimaDeFoto) y CopiaT::ValidaCopias (serie, prevalidacion del segmento), con el mismo
// reparto que mt/copiaKyty.h: T usa la observacion de la serie al lanzar la pasada; la serie la del hilo de render ahora.
// Mundo: el hilo de render procesa DCB en orden, con puntos de observacion a mitad (1/16 draws) tras los que el juego puede
// reescribir lo que quiera (unas veces moviendo antes la generacion de la pagina -falta-, otras no: pagina ya escribible);
// escrituras de la GPU sobre paginas (la verdad pasa a ser la de la GPU); 1-4 hilos T copian las draws de la DCB en curso;
// la GPU ejecuta en orden y comprueba el anillo. Oraculo = la serie: la draw tiene que leer los bytes que la serie leeria
// en su sitio (memoria del juego en ese momento, o la de la GPU en paginas escritas por la GPU).
// uso: CopiaKytySim <DCB> <hilos T> [control 0-4] [semilla] [bytes del anillo]
//   controles: 1 la serie no mira la observacion, 2 anillo reutilizado antes de acabar el envio, 3 copia corta,
//              4 la serie no mira las paginas escritas por la GPU.
#include "graphics/guest_gpu/mt/copiaT.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <random>
#include <span>
#include <thread>
#include <vector>

using namespace Libs::Graphics::Mt::CopiaT;

namespace {
constexpr uint64_t Pag = 16 * 1024, Paginas = 64, Palabras = Pag * Paginas / 4, DrawsDcb = 48;
std::atomic<uint32_t>* g_mem;      // memoria del juego (CPU)
std::atomic<uint32_t>* g_gpu_val;  // lo que la GPU escribio (si la pagina esta marcada)
std::atomic<uint64_t>  g_gen[Paginas];
std::atomic<bool>      g_gpu_pag[Paginas];
std::atomic<uint64_t>  g_obs {1};  // del hilo de render (solo el lo mueve)
std::atomic<uint64_t>  g_obs_pasada {1};
int                    g_ctrl = 0;

struct FuenteT {
	uint64_t obs;
	[[nodiscard]] uint64_t Observacion() const { return obs; }
	[[nodiscard]] uint64_t TamRegion() const { return Pag; }
	[[nodiscard]] bool     Region(uint64_t r, uint64_t& e) const {
		if (r >= Paginas) return false;
		e = g_gen[r].load(std::memory_order_seq_cst);
		return true;
	}
};
struct FuenteSerie {
	uint64_t pasada;
	[[nodiscard]] uint64_t Observacion() const { return g_ctrl == 1 ? pasada : g_obs.load(std::memory_order_seq_cst); }
	[[nodiscard]] uint64_t TamRegion() const { return Pag; }
	[[nodiscard]] bool     Region(uint64_t r, uint64_t& e) const { return FuenteT {0}.Region(r, e); }
};
uint32_t Verdad(uint64_t w) {
	return g_gpu_pag[w * 4 / Pag].load(std::memory_order_seq_cst) ? g_gpu_val[w].load(std::memory_order_relaxed) : g_mem[w].load(std::memory_order_relaxed);
}
struct Draw {
	uint64_t dir, tam;
};
struct Hecho {
	std::atomic<int> estado {0}; // 0 nada, 1 copiada, 2 hueco
	uint32_t         hilo = 0;
	uint64_t         off  = 0;
	CopiaHecha       c;
};
} // namespace

int main(int argc, char** argv) {
	const uint64_t dcbs  = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2000;
	const uint32_t hilos = argc > 2 ? static_cast<uint32_t>(std::atoi(argv[2])) : 3;
	g_ctrl               = argc > 3 ? std::atoi(argv[3]) : 0;
	const uint64_t sd    = argc > 4 ? std::strtoull(argv[4], nullptr, 10) : 1;
	const uint64_t cap   = argc > 5 ? std::strtoull(argv[5], nullptr, 10) : (1u << 20);
	Controles      cc;
	cc.reusar_antes = g_ctrl == 2;
	g_mem     = new std::atomic<uint32_t>[Palabras];
	g_gpu_val = new std::atomic<uint32_t>[Palabras];
	for (uint64_t w = 0; w < Palabras; ++w) g_mem[w].store(static_cast<uint32_t>(w * 2654435761u)), g_gpu_val[w].store(~static_cast<uint32_t>(w));
	for (auto& g: g_gen) g.store(1);
	std::vector<std::vector<uint8_t>>   mem(hilos, std::vector<uint8_t>(cap));
	std::vector<std::unique_ptr<Anillo>> an;
	for (uint32_t i = 0; i < hilos; ++i) an.push_back(std::make_unique<Anillo>(mem[i].data(), cap, cc));
	std::mt19937_64       rng(sd);
	std::vector<std::vector<Draw>> draws(dcbs + 1);
	for (auto& v: draws)
		for (uint64_t d = 0; d < DrawsDcb; ++d) {
			Draw x;
			x.tam = (16 + rng() % 24000) & ~uint64_t {3};
			x.dir = (rng() % (Pag * Paginas - x.tam)) & ~uint64_t {3};
			v.push_back(x);
		}
	std::vector<std::unique_ptr<Hecho[]>> hechos(dcbs + 1);
	for (auto& h: hechos) h = std::make_unique<Hecho[]>(DrawsDcb);
	std::atomic<uint64_t> lanzada {0}, completado {0}, permiso {0}, a_gpu {0}, escrito {0};
	std::atomic<bool>     fin {false};
	std::atomic<uint64_t> fallos_serie {0}, fallos_gpu {0}, n_draws {0}, n_copiadas {0}, n_validas {0}, n_inval {0}, n_gpu {0};
	// Juego: tras cada punto de observacion (permiso), reescribe rangos; a veces mueve antes la generacion (falta).
	std::thread juego([&] {
		std::mt19937_64 r(sd * 3 + 7);
		uint64_t        visto = 0;
		while (!fin.load()) {
			const uint64_t p = permiso.load(std::memory_order_seq_cst);
			if (p == visto) { std::this_thread::yield(); continue; }
			visto = p;
			for (int k = 0; k < 6; ++k) {
				const uint64_t pg = r() % Paginas;
				if (r() % 2) g_gen[pg].fetch_add(1, std::memory_order_seq_cst); // (falta: antes de los bytes)
				const uint64_t w0 = pg * Pag / 4 + r() % (Pag / 4 - 64);
				for (uint64_t w = w0; w < w0 + 64; ++w) g_mem[w].store(static_cast<uint32_t>(r()), std::memory_order_relaxed);
			}
			escrito.store(p, std::memory_order_seq_cst); // (y manda la DCB siguiente: lo que lee ya esta escrito)
		}
	});
	// T: las draws de la DCB lanzada (d % hilos == i).
	std::vector<std::thread> ts;
	for (uint32_t i = 0; i < hilos; ++i)
		ts.emplace_back([&, i] {
			for (uint64_t s = 1; s <= dcbs; ++s) {
				while (lanzada.load(std::memory_order_seq_cst) < s) std::this_thread::yield();
				const FuenteT f {g_obs_pasada.load(std::memory_order_seq_cst)};
				for (uint64_t d = i; d < DrawsDcb; d += hilos) {
					auto&      h  = hechos[s][d];
					const auto& x = draws[s][d];
					const bool ok = HazConPrueba(f, x.dir, x.tam, 32 * 1024, [&](uint64_t dir, uint64_t n) {
						if (!an[i]->Reserva(n, s, completado.load(std::memory_order_acquire), h.off)) return false;
						const uint64_t m = g_ctrl == 3 && n > 4 ? n - 4 : n;
						for (uint64_t k = 0; k < m / 4; ++k) {
							const uint32_t v = g_mem[dir / 4 + k].load(std::memory_order_relaxed);
							std::memcpy(an[i]->Memoria() + h.off + k * 4, &v, 4);
						}
						return true;
					}, h.c);
					h.hilo = i;
					h.estado.store(ok ? 1 : 2, std::memory_order_release);
				}
			}
		});
	std::vector<std::vector<std::vector<uint32_t>>> visto_serie(dcbs + 1); // lo que la serie dio por bueno (para la GPU)
	std::thread gpu([&] {
		for (uint64_t s = 1; s <= dcbs; ++s) {
			while (a_gpu.load(std::memory_order_acquire) < s) std::this_thread::yield();
			for (uint64_t d = 0; d < DrawsDcb; ++d) {
				if (visto_serie[s][d].empty()) continue;
				const auto& h = hechos[s][d];
				for (size_t k = 0; k < visto_serie[s][d].size(); ++k) {
					uint32_t v;
					std::memcpy(&v, mem[h.hilo].data() + h.off + k * 4, 4);
					if (v != visto_serie[s][d][k]) { ++fallos_gpu; break; }
				}
			}
			if ((s & 3) == 0) std::this_thread::yield();
			completado.store(s, std::memory_order_release);
		}
	});
	// Hilo de render.
	std::mt19937_64 r(sd * 11);
	for (uint64_t s = 1; s <= dcbs; ++s) {
		while (escrito.load(std::memory_order_seq_cst) != permiso.load(std::memory_order_seq_cst)) std::this_thread::yield(); // (el juego mando esta DCB tras escribir)
		g_obs_pasada.store(g_obs.load()); // (FijaObservacion: al lanzar la pasada)
		lanzada.store(s, std::memory_order_seq_cst);
		visto_serie[s].resize(DrawsDcb);
		for (uint64_t d = 0; d < DrawsDcb; ++d) {
			if (r() % 16 == 0) { // punto de observacion a mitad de la DCB: el juego puede escribir desde aqui
				g_obs.fetch_add(1, std::memory_order_seq_cst);
				permiso.fetch_add(1, std::memory_order_seq_cst);
			}
			if (r() % 24 == 0) { // una escritura de la GPU (dispatch anterior) sobre una pagina
				const uint64_t pg = r() % Paginas;
				for (uint64_t w = pg * Pag / 4; w < (pg + 1) * Pag / 4; w += 97) g_gpu_val[w].store(static_cast<uint32_t>(r()), std::memory_order_relaxed);
				g_gpu_pag[pg].store(true, std::memory_order_seq_cst);
			}
			auto& h = hechos[s][d];
			while (h.estado.load(std::memory_order_acquire) == 0) std::this_thread::yield();
			++n_draws;
			if (h.estado.load() != 1) continue;
			++n_copiadas;
			const CopiaHecha* c = &h.c;
			uint64_t     inv = 0, gp = 0;
			const bool ok = ValidaCopias(FuenteSerie {g_obs_pasada.load()}, std::span<const CopiaHecha>(c, 1), [&](uint64_t dir, uint64_t n) {
				if (g_ctrl == 4) return false;
				for (uint64_t p = dir / Pag; p <= (dir + n - 1) / Pag; ++p) if (g_gpu_pag[p].load(std::memory_order_seq_cst)) return true;
				return false;
			}, &inv, &gp);
			n_inval += inv, n_gpu += gp;
			if (!ok) continue;
			++n_validas;
			// oraculo: lo que leeria la serie en su sitio
			auto& vs = visto_serie[s][d];
			bool  mal = false;
			for (uint64_t k = 0; k < h.c.tam / 4; ++k) {
				uint32_t v;
				std::memcpy(&v, mem[h.hilo].data() + h.off + k * 4, 4);
				mal = mal || v != Verdad(h.c.dir / 4 + k);
				vs.push_back(v);
			}
			if (mal) ++fallos_serie;
		}
		if (r() % 8 == 0) for (auto& g: g_gpu_pag) g.store(false); // (la GPU devuelve las paginas: bytes a la CPU)
		a_gpu.store(s, std::memory_order_release);
		while (completado.load() + 3 < s) std::this_thread::yield();
	}
	fin = true;
	juego.join();
	for (auto& t: ts) t.join();
	gpu.join();
	std::printf("CopiaKytySim DCB %llu hilos %u control %d: draws %llu, copiadas %llu, validadas %llu (%.1f %%), invalidas por epoca %llu, por GPU %llu | FALLOS serie %llu, GPU %llu -> %s\n",
	            (unsigned long long)dcbs, hilos, g_ctrl, (unsigned long long)n_draws.load(), (unsigned long long)n_copiadas.load(),
	            (unsigned long long)n_validas.load(), 100.0 * n_validas.load() / (n_draws.load() ? n_draws.load() : 1), (unsigned long long)n_inval.load(),
	            (unsigned long long)n_gpu.load(), (unsigned long long)fallos_serie.load(), (unsigned long long)fallos_gpu.load(),
	            fallos_serie + fallos_gpu == 0 ? "OK" : "FALLOS");
	return fallos_serie + fallos_gpu == 0 ? 0 : 1;
}
