// (kyty-base-multihilo, paso 5-1b) El espejo sin cerrojo de g_shader_map (src/local/espejo-mt.h, codigo real): un escritor
// registra y re-registra programas (como ShaderMapUserData, bajo su cerrojo) mientras N lectores buscan sin cerrojo. Cada
// valor lleva su clave y una version; un lector nunca puede ver un valor de otra clave, una version que no se escribio ni
// un objeto a medio escribir. Ademas: lo que el lector encuentra tras la publicacion es lo ultimo escrito (sin carreras de
// visibilidad: lo comprueba el propio hilo escritor).
//   g++ -std=c++20 -O2 -pthread -I src tests/EspejoMtSim.cpp -o /tmp/espejo && /tmp/espejo 3
#include "local/espejo-mt.h"

#include <atomic>
#include <cstdio>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <vector>

namespace {
struct Valor {
	uint64_t clave = 0, version = 0, a = 0, b = 0; // a, b: funcion de (clave, version): un objeto a medias no cuadra
	[[nodiscard]] bool Cuadra() const { return a == clave * 31 + version && b == (clave ^ version) * 7; }
};
Valor Hace(uint64_t clave, uint64_t version) { return {clave, version, clave * 31 + version, (clave ^ version) * 7}; }
} // namespace

int main(int argc, char** argv) {
	const uint64_t semillas = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 3;
	bool           ok       = true;
	for (uint64_t s = 0; s < semillas; ++s) {
		EspejoMt::Espejo<Valor, 12> espejo;
		std::mutex                  mx;
		std::unordered_map<uint64_t, uint64_t> version; // (bajo mx) la ultima de cada clave
		std::atomic<uint64_t>       max_version {0};
		std::atomic<bool>           parar {false};
		std::atomic<uint64_t>       malos {0}, vistos {0}, busquedas {0};
		std::vector<std::thread>    lectores;
		for (int h = 0; h < 6; ++h)
			lectores.emplace_back([&, h] {
				std::mt19937_64 r(s * 977 + h);
				while (!parar.load(std::memory_order_relaxed)) {
					const uint64_t k = 1 + r() % 1500;
					const Valor*   v = espejo.Busca(k);
					busquedas.fetch_add(1, std::memory_order_relaxed);
					if (v == nullptr) continue;
					vistos.fetch_add(1, std::memory_order_relaxed);
					if (v->clave != k || !v->Cuadra() || v->version > max_version.load(std::memory_order_acquire))
						malos.fetch_add(1, std::memory_order_relaxed);
				}
			});
		std::mt19937_64 r(s);
		uint64_t        tarde = 0;
		for (uint64_t i = 0; i < 2000000; ++i) {
			const uint64_t k = 1 + r() % 1500;
			{
				std::lock_guard l(mx);
				const uint64_t ver = ++version[k];
				max_version.fetch_add(0, std::memory_order_relaxed);
				uint64_t m = max_version.load(std::memory_order_relaxed);
				while (ver > m && !max_version.compare_exchange_weak(m, ver)) {}
				(void)espejo.Publica(k, Hace(k, ver));
				const Valor* v = espejo.Busca(k);
				if (v == nullptr || v->version != ver) ++tarde;
			}
			if ((i & 1023) == 0) std::this_thread::yield();
		}
		parar = true;
		for (auto& t: lectores) t.join();
		std::printf("semilla %llu: 2 M publicaciones, %llu busquedas concurrentes (%llu con valor): VALORES MALOS %llu, "
		            "el escritor no ve lo suyo %llu\n",
		            (unsigned long long)s, (unsigned long long)busquedas.load(), (unsigned long long)vistos.load(),
		            (unsigned long long)malos.load(), (unsigned long long)tarde);
		ok = ok && malos.load() == 0 && tarde == 0 && vistos.load() != 0;
	}
	std::printf(ok ? "RESULTADO: OK\n" : "RESULTADO: FALLO\n");
	return ok ? 0 : 1;
}
