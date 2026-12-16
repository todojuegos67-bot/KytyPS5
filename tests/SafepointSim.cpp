// (int-weave-t, docs §40) mt/safepoint.h tal cual con hilos reales. La serie, en bucle: (a) Para -> reescribe EN SU SITIO un
// objeto de 4 campos no atomicos -> Sigue; (b) cambia el puntero publicado a un objeto nuevo y RETIRA el viejo (EBR);
// (c) Recoge. W lectores: Entra -> leen el objeto publicado y el fijo (4 campos iguales, vivo) -> Sale.
// Comprobaciones: 0 lecturas rotas o de objetos liberados, ninguna espera de Para > TopeNs (sin lo que el SO quita al hilo).
// Controles: 1 liberar sin diferir, 2 escribir en su sitio sin Safepoint.
// uso: SafepointSim <semilla> <vueltas> <lectores> [control]
#include "graphics/guest_gpu/mt/safepoint.h"

#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

using namespace Libs::Graphics::Mt;

struct Obj {
	uint64_t magia = 0x5afe;
	uint64_t c[4] {};
};
static void BorraObj(void* p) {
	static_cast<Obj*>(p)->magia = 0xdead;
	delete static_cast<Obj*>(p);
}

int main(int argc, char** argv) {
	const uint64_t semilla = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
	const uint64_t N       = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1000000;
	const uint32_t W       = argc > 3 ? static_cast<uint32_t>(std::strtoul(argv[3], nullptr, 10)) : 1;
	const int      control = argc > 4 ? std::atoi(argv[4]) : 0;
	Safepoint::Controles cs;
	cs.liberar_sin_diferir = control == 1;
	cs.sin_parar           = control == 2;
	Safepoint::Ebr       ebr(cs);
	Obj                  fijo;
	std::atomic<Obj*>    pub {new Obj};
	std::atomic<bool>    fin {false};
	std::atomic<uint64_t> malas {0}, lecturas {0}, rechazos {0};
	std::vector<std::thread> ts;
	for (uint32_t w = 0; w < W; ++w)
		ts.emplace_back([&, w] {
			uint64_t x = semilla * 77 + w;
			while (!fin.load(std::memory_order_relaxed)) {
				if (!ebr.Entra(1 + w)) {
					rechazos.fetch_add(1, std::memory_order_relaxed);
					continue;
				}
				Obj* p = pub.load(std::memory_order_seq_cst);
				for (int r = 0; r < 2; ++r) {
					const Obj& o = r == 0 ? *p : fijo;
					const uint64_t a = o.c[0];
					x = x * 6364136223846793005ull + 1;
					for (uint64_t s = 0; s < (x >> 60u); ++s) asm volatile("");
					if (o.magia != 0x5afe || o.c[1] != a || o.c[2] != a || o.c[3] != a) malas.fetch_add(1, std::memory_order_relaxed);
				}
				ebr.Sale(1 + w);
				lecturas.fetch_add(1, std::memory_order_relaxed);
			}
		});
	uint64_t ok = 0, fallidas = 0, max_e = 0, quitado = 0;
	for (uint64_t i = 1; i <= N; ++i) {
		uint64_t e = 0, q = 0;
		if (ebr.Para(0, Safepoint::TopeNs, &e, &q)) {
			for (auto& c: fijo.c) c = i; // en su sitio: solo con todos fuera
			if (control != 2) ebr.Sigue();
			++ok;
		} else {
			++fallidas;
		}
		max_e = e > max_e ? e : max_e, quitado += q;
		auto* n = new Obj;
		for (auto& c: n->c) c = i;
		ebr.Retira(pub.exchange(n, std::memory_order_seq_cst), &BorraObj);
		if ((i & 15u) == 0) (void)ebr.Recoge();
	}
	fin.store(true);
	for (auto& t: ts) t.join();
	delete pub.load();
	const uint64_t fallos = malas.load() + (max_e > Safepoint::LimiteNs ? 1 : 0);
	std::printf("SafepointSim semilla %llu vueltas %llu lectores %u control %d: FALLOS %llu (lecturas rotas/liberadas %llu) | "
	            "lecturas %llu, entradas rechazadas por parada %llu | Para ok %llu, sin conseguir en %llu us %llu, espera max %.1f us "
	            "(el SO quito al hilo %.1f ms) | liberados %llu\n",
	            static_cast<unsigned long long>(semilla), static_cast<unsigned long long>(N), W, control,
	            static_cast<unsigned long long>(fallos), static_cast<unsigned long long>(malas.load()),
	            static_cast<unsigned long long>(lecturas.load()), static_cast<unsigned long long>(rechazos.load()),
	            static_cast<unsigned long long>(ok), static_cast<unsigned long long>(Safepoint::TopeNs / 1000),
	            static_cast<unsigned long long>(fallidas), static_cast<double>(max_e) / 1000.0, static_cast<double>(quitado) / 1e6,
	            static_cast<unsigned long long>(ebr.Liberados()));
	return fallos == 0 ? 0 : 1;
}
