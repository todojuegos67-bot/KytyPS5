// (int-cachet, docs §41, arreglo 2) Simulacion con hilos reales del sello por pagina (local/mh-gen-pagina.h) frente al de
// region: 2 hilos "CPU" escriben paginas (falta: generacion -> epoca -> sucia/escribible -> bytes, bajo el cerrojo de la
// region); el render sube paginas sucias al bufer A y las sella (SynchronizeBuffer), o las limpia subiendolas a OTRO
// destino (una imagen: A queda viejo y sin sellar); 2 hilos T buscan sin cerrojo (sello == valor + 1) y la serie (M) valida
// bajo el cerrojo como MaterializeBufferMh. Fallo: M acepta y A no tiene los bytes de la CPU.
// Controles (M solo con el sello): 1 M sin recalcular el valor (sello viejo), 2 una falta sin mover su pagina; 3 = M solo
// con el sello y todo bien (tiene que dar 0). uso: GenPaginaSim <iteraciones> [control 0-3] [modo 0 pagina / 1 region] [semilla]
#include "local/mh-gen-pagina.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

namespace {
constexpr size_t Pag = 64, Pag16 = Pag / 4, Pal = 256; // paginas del tracker, de 16 KiB, palabras por pagina (modelo)
struct Region {
	std::mutex                      lock;
	MhGenPagina::Gen<Pag>           gen;
	std::atomic<uint64_t>           epoca {1};
	bool                            sucia[Pag] {}, escribible[Pag] {};
	std::atomic<uint32_t>           cpu[Pag * Pal] {};
	uint32_t                        a[Pag * Pal] {}; // bufer A (la "GPU"; solo bajo el cerrojo)
	std::atomic<uint64_t>           sello[Pag16] {};
};
Region g;
int    g_ctrl = 0, g_modo = 0;
uint64_t Valor(size_t p16) { return g_modo == 1 ? g.epoca.load(std::memory_order_acquire) : g.gen.Valor(p16 * 4, p16 * 4 + 4); }
} // namespace

int main(int argc, char** argv) {
	const uint64_t it = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	g_ctrl            = argc > 2 ? std::atoi(argv[2]) : 0;
	g_modo            = argc > 3 ? std::atoi(argv[3]) : 0;
	const uint64_t sd = argc > 4 ? std::strtoull(argv[4], nullptr, 10) : 1;
	for (size_t p = 0; p < Pag; ++p) g.sucia[p] = g.escribible[p] = true;
	std::atomic<bool>     fin {false};
	std::atomic<uint64_t> fallos {0}, aceptadas {0}, pedidas {0}, rechazadas {0}, t_aciertos {0}, t_busquedas {0};
	struct Hit {
		size_t   p16;
		uint64_t sello;
	};
	std::mutex       qm;
	std::vector<Hit> cola;
	std::vector<std::thread> th;
	for (int w = 0; w < 2; ++w)
		th.emplace_back([&, w] {
			std::mt19937_64 r(sd * 31 + w);
			uint32_t        val = static_cast<uint32_t>(w) << 28u;
			while (!fin.load(std::memory_order_relaxed)) {
				const size_t p = r() % Pag;
				std::scoped_lock l(g.lock);
				if (!g.escribible[p]) { // falta de pagina
					const bool mueve = !(g_ctrl == 2 && r() % 8 == 0);
					if (mueve) g.gen.Mueve(p, p + 1);
					g.epoca.fetch_add(1, std::memory_order_release);
					g.sucia[p] = g.escribible[p] = true;
				}
				for (size_t i = 0; i < Pal; i += 1 + r() % 16) g.cpu[p * Pal + i].store(++val, std::memory_order_relaxed);
				for (int k = 0; k < 50; ++k) std::this_thread::yield(), (void)0;
			}
		});
	for (int t = 0; t < 2; ++t)
		th.emplace_back([&, t] {
			std::mt19937_64 r(sd * 77 + t);
			while (!fin.load(std::memory_order_relaxed)) {
				const size_t   p16 = r() % Pag16;
				const uint64_t s   = g.sello[p16].load(std::memory_order_acquire);
				const uint64_t v   = Valor(p16);
				++t_busquedas;
				if (s != 0 && s == v + 1) {
					++t_aciertos;
					std::scoped_lock l(qm);
					if (cola.size() < 4096) cola.push_back({p16, s});
				}
			}
		});
	// Render (este hilo): subidas/limpiezas y validacion M.
	std::mt19937_64 r(sd);
	for (uint64_t i = 0; i < it; ++i) {
		const size_t p16 = r() % Pag16;
		{
			std::scoped_lock l(g.lock);
			const bool a_imagen = r() % 4 == 0;
			bool       algo     = false;
			for (size_t p = p16 * 4; p < p16 * 4 + 4; ++p) {
				if (!g.sucia[p]) continue;
				algo = true;
				// (Invariante del emulador: limpiar una pagina deja al dia todo lo que la copia; una subida a una imagen que
				// solapa el bufer tambien lo pone al dia. Si no, la serie misma leeria bytes viejos.)
				for (size_t k = 0; k < Pal; ++k) g.a[p * Pal + k] = g.cpu[p * Pal + k].load(std::memory_order_relaxed);
				g.sucia[p] = g.escribible[p] = false;
			}
			if (!a_imagen) { // SynchronizeBuffer: sella (MhPublishClean) las paginas limpias y protegidas
				bool limpias = true;
				for (size_t p = p16 * 4; p < p16 * 4 + 4; ++p) limpias = limpias && !g.sucia[p] && !g.escribible[p];
				if (limpias) g.sello[p16].store(Valor(p16) + 1, std::memory_order_release);
			}
			(void)algo;
		}
		// M: valida lo que T encontro
		std::vector<Hit> v;
		{
			std::scoped_lock l(qm);
			v.swap(cola);
		}
		for (const auto& h: v) {
			++pedidas;
			std::scoped_lock l(g.lock);
			bool ok = true;
			if (g_ctrl == 0) // (controles 1-3: M solo con el sello, sin mirar el estado: prueba el sello por si solo)
				for (size_t p = h.p16 * 4; p < h.p16 * 4 + 4; ++p) ok = ok && !g.sucia[p] && !g.escribible[p];
			ok = ok && g.sello[h.p16].load() == h.sello && (g_ctrl == 1 || h.sello == Valor(h.p16) + 1);
			if (!ok) { ++rechazadas; continue; }
			++aceptadas;
			for (size_t k = h.p16 * 4 * Pal; k < (h.p16 * 4 + 4) * Pal; ++k)
				if (g.a[k] != g.cpu[k].load(std::memory_order_relaxed)) { ++fallos; break; }
		}
	}
	fin = true;
	for (auto& x: th) x.join();
	std::printf("GenPaginaSim %s control %d: iteraciones %llu, T busquedas %llu aciertos %llu (%.1f %%), M validadas %llu aceptadas %llu rechazadas %llu | FALLOS %llu -> %s\n",
	            g_modo ? "REGION" : "PAGINA", g_ctrl, (unsigned long long)it, (unsigned long long)t_busquedas.load(), (unsigned long long)t_aciertos.load(),
	            100.0 * t_aciertos.load() / (t_busquedas.load() ? t_busquedas.load() : 1), (unsigned long long)pedidas.load(),
	            (unsigned long long)aceptadas.load(), (unsigned long long)rechazadas.load(), (unsigned long long)fallos.load(), fallos ? "FALLOS" : "OK");
	return fallos ? 1 : 0;
}
