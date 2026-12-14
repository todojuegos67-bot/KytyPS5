// (kyty-base-multihilo) Simulacion en Linux del orquestador (src/graphics/guest_gpu/mt/orquestador.h): particion,
// corte por fallo de cache, orden de efectos y union. Compara, a 0 diferencias, con la traduccion serial en orden
// (un traductor, elemento a elemento, materializando cada fallo en el momento) en miles de casos aleatorios.
//   g++ -std=c++20 -O2 -pthread -I src tests/MtOrquestadorSim.cpp -o /tmp/mtsim && /tmp/mtsim 5000
#include "graphics/guest_gpu/mt/orquestador.h"

#include <cstdio>
#include <map>
#include <random>
#include <shared_mutex>
#include <string>
#include <unordered_map>

using namespace Libs::Graphics::Mt;

struct Elem {
	enum Tipo { Draw, Etiqueta, Espera, LeeMem } tipo = Draw;
	uint32_t clave = 0;            // Draw/LeeMem: clave de cache (pipeline/bufer/imagen)
	uint32_t dir = 0, valor = 0;   // Etiqueta: escribe dir=valor; Espera/LeeMem: lee dir
};

// Estado "global" del emulador simulado: cache (solo crece en la union), memoria, comandos emitidos, efectos.
struct Mundo {
	mutable std::shared_mutex       mx; // stub del cerrojo de la cache: T lee compartido, M escribe exclusivo
	std::unordered_map<uint32_t, uint32_t> cache;
	uint32_t                        siguiente_id = 1;
	std::map<uint32_t, uint32_t>    mem;
	std::vector<uint64_t>           comandos; // lo grabado, en orden
	std::vector<uint64_t>           efectos;  // escrituras de memoria en orden
};

struct Backend {
	using Elemento = Elem;
	struct Salida {
		std::vector<uint64_t> cmds, efectos;
	};
	struct Peticion {
		uint32_t clave = 0;
	};
	Mundo& w;

	bool EnOrden(const Elem& e) const { return e.tipo == Elem::Espera || e.tipo == Elem::LeeMem; }

	static uint64_t Cmd(uint32_t tipo, uint32_t a, uint32_t b) { return (uint64_t {tipo} << 56) | (uint64_t {a} << 28) | b; }

	// T: sin efectos globales. Fallo de cache -> corte.
	size_t Traducir(std::span<const Elem> e, size_t desde, size_t hasta, Salida& out, Peticion& pet) const {
		for (size_t i = desde; i < hasta; ++i) {
			const Elem& x = e[i];
			if (x.tipo == Elem::Draw) {
				std::shared_lock l(w.mx);
				auto it = w.cache.find(x.clave);
				if (it == w.cache.end()) {
					pet.clave = x.clave;
					return i;
				}
				out.cmds.push_back(Cmd(1, x.clave, it->second));
			} else if (x.tipo == Elem::Etiqueta) {
				out.cmds.push_back(Cmd(2, x.dir, x.valor));
				out.efectos.push_back(Cmd(2, x.dir, x.valor));
			}
		}
		return hasta;
	}
	void Materializar(const Peticion& p) {
		std::unique_lock l(w.mx);
		if (w.cache.find(p.clave) == w.cache.end()) w.cache[p.clave] = w.siguiente_id++;
	}
	void TraducirEnOrden(const Elem& x, Salida& out) {
		uint32_t m = w.mem.count(x.dir) ? w.mem[x.dir] : 0;
		if (x.tipo == Elem::Espera) {
			out.cmds.push_back(Cmd(3, x.dir, m));
		} else { // LeeMem: draw cuyo dato depende de memoria escrita por efectos anteriores
			Materializar({x.clave});
			std::shared_lock l(w.mx);
			out.cmds.push_back(Cmd(4, x.clave, w.cache[x.clave] ^ m));
		}
	}
	void Unir(Salida&& s) {
		for (auto c : s.cmds) w.comandos.push_back(c);
		for (auto f : s.efectos) {
			w.efectos.push_back(f);
			w.mem[static_cast<uint32_t>((f >> 28) & 0xFFFFFFF)] = static_cast<uint32_t>(f & 0xFFFFFFF);
		}
	}
};

// Referencia: un solo hilo, en orden, elemento a elemento (lo que hace hoy el hilo de render).
static void Serial(Mundo& w, const std::vector<Elem>& e) {
	Backend be {w};
	for (const Elem& x : e) {
		Backend::Salida s;
		if (be.EnOrden(x)) {
			be.TraducirEnOrden(x, s);
		} else {
			Backend::Peticion p;
			if (be.Traducir(std::span(&x, 1), 0, 1, s, p) == 0) {
				be.Materializar(p);
				be.Traducir(std::span(&x, 1), 0, 1, s, p);
			}
		}
		be.Unir(std::move(s));
	}
}

int main(int argc, char** argv) {
	const int casos = argc > 1 ? std::atoi(argv[1]) : 2000;
	std::mt19937_64 rng(12345);
	uint64_t diferencias = 0, cortes = 0, trozos = 0;
	for (int c = 0; c < casos; ++c) {
		const size_t n_env  = 1 + rng() % 4;  // envios por "fotograma"
		const uint32_t claves = 1 + rng() % 300;
		const int pct_et = rng() % 10, pct_wait = rng() % 4, pct_lee = rng() % 4;
		std::vector<std::vector<Elem>> envios(n_env);
		for (auto& env : envios) {
			env.resize(rng() % 3000);
			for (auto& x : env) {
				int r = rng() % 100;
				x.clave = rng() % claves;
				x.dir = rng() % 16;
				x.valor = rng() % 1000;
				x.tipo = r < pct_et ? Elem::Etiqueta : r < pct_et + pct_wait ? Elem::Espera : r < pct_et + pct_wait + pct_lee ? Elem::LeeMem : Elem::Draw;
			}
		}
		// cache precalentada al azar (fotogramas anteriores)
		Mundo ref, par;
		for (uint32_t k = 0; k < claves; ++k)
			if (rng() % 2) ref.cache[k] = par.cache[k] = ref.siguiente_id++, par.siguiente_id = ref.siguiente_id;
		for (auto& env : envios) Serial(ref, env);
		Config cfg;
		cfg.hilos = 1 + rng() % 8;
		cfg.tam_trozo = 8 + rng() % 400;
		Backend be {par};
		{
			Orquestador<Backend> o(be, cfg);
			for (auto& env : envios) {
				auto m = o.Procesar(env);
				cortes += m.cortes, trozos += m.trozos;
			}
		}
		const bool igual = ref.comandos == par.comandos && ref.efectos == par.efectos && ref.mem == par.mem &&
		                   ref.cache == par.cache && ref.siguiente_id == par.siguiente_id;
		if (!igual) {
			++diferencias;
			std::printf("DIFERENCIA caso %d (hilos %u trozo %u)\n", c, cfg.hilos, cfg.tam_trozo);
		}
	}
	std::printf("[mt-sim] casos %d, diferencias %llu, trozos %llu, cortes %llu\n", casos,
	            static_cast<unsigned long long>(diferencias), static_cast<unsigned long long>(trozos),
	            static_cast<unsigned long long>(cortes));
	return diferencias == 0 ? 0 : 1;
}
