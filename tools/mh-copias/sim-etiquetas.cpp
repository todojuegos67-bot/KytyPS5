// (MH-COPIAS) Simulacion del protocolo constantes/etiquetas para el render multihilo. Compilar y ejecutar:
//   clang++ -std=c++20 -O2 tools/mh-copias/sim-etiquetas.cpp -o sim && ./sim
// Modelo (Ghidra 01.007.000, frame-nativo2.h): TaggedFrameAllocator con num_buffers N (1,2,3,5,6); el juego escribe las
// constantes del fotograma f en el trozo f%N, envia, y antes de reutilizar ese trozo espera la etiqueta de fin del
// fotograma f-N. Ademas los trozos liberados pasan al padre compartido: cualquier asignador puede reutilizarlos en cuanto
// la etiqueta los da por acabados (por eso N no protege nada por si solo).
// Verdad PS5 = el valor que habia al enviar (el PS5 prohibe reescribir antes de la etiqueta).
// Lectores: COPIA al traducir (anillo, hoy) o EN VIVO al ejecutar la GPU (lectura directa del arena importado).
// Etiqueta: AL TRADUCIR (Kyty viejo) o AL ACABAR LA GPU (FRAME-NATIVO2 VIVO / DeferLabelWrite).
#include <cstdint>
#include <cstdio>
#include <deque>
#include <random>
#include <vector>

struct Resultado { uint64_t lecturas = 0, diferencias = 0, espera_cpu = 0; };

// lat_trad: ticks de envio a traduccion; lat_gpu: de traduccion a ejecucion GPU (variable).
static Resultado Simula(bool etiqueta_al_acabar, bool en_vivo, int n_buf, int frames, uint32_t semilla) {
	std::mt19937 rng(semilla);
	std::uniform_int_distribution<int> trad(1, 6), gpu(2, 40), draws(5, 30);
	std::vector<uint64_t> mem(n_buf, 0);         // un valor por trozo (basta: cada byte sigue la misma regla)
	std::vector<int64_t>  etiqueta(frames, -1);  // tick en que la etiqueta del fotograma f es visible para la CPU
	struct Draw { int trozo; uint64_t verdad, copia; int64_t t_trad, t_gpu; int f; };
	std::vector<Draw> vuelo;
	Resultado r;
	int64_t t = 0;
	// Escrituras del juego pendientes de aplicar en el tiempo (trozo, valor, tick).
	struct Esc { int trozo; uint64_t v; int64_t t; };
	std::vector<Esc> escrituras;
	auto valor_en = [&](int trozo, int64_t tick) {
		uint64_t v = 0; int64_t mejor = -1;
		for (const auto& e: escrituras) if (e.trozo == trozo && e.t <= tick && e.t >= mejor) { mejor = e.t; v = e.v; }
		return v;
	};
	for (int f = 0; f < frames; ++f) {
		const int trozo = f % n_buf;
		if (f >= n_buf) { // espera la etiqueta del fotograma que uso este trozo
			const int64_t lista = etiqueta[f - n_buf];
			if (lista > t) { r.espera_cpu += static_cast<uint64_t>(lista - t); t = lista; }
		}
		const int nd = draws(rng);
		int64_t fin_gpu = 0, fin_trad = 0;
		for (int d = 0; d < nd; ++d) {
			const uint64_t v = (static_cast<uint64_t>(f) << 16) | static_cast<uint64_t>(d);
			escrituras.push_back({trozo, v, t});
			Draw dr {trozo, v, 0, t + trad(rng), 0, f};
			dr.t_gpu = dr.t_trad + gpu(rng);
			fin_trad = std::max(fin_trad, dr.t_trad);
			fin_gpu  = std::max(fin_gpu, dr.t_gpu);
			vuelo.push_back(dr);
			t += 1; // la CPU sigue escribiendo el siguiente draw en el mismo trozo (sin etiqueta: el caso de "~100 us")
		}
		etiqueta[f] = etiqueta_al_acabar ? fin_gpu + 1 : fin_trad + 1;
		t += 1;
	}
	for (auto& d: vuelo) {
		// cada draw lee su propia ranura: el valor de SU escritura si nadie la piso antes de leer
		const int64_t tick = en_vivo ? d.t_gpu : d.t_trad;
		uint64_t leido = 0; int64_t mejor = -1;
		for (const auto& e: escrituras)
			if (e.trozo == d.trozo && e.t <= tick && (e.v & 0xffff) == (d.verdad & 0xffff) && e.t >= mejor) { mejor = e.t; leido = e.v; }
		r.lecturas++;
		if (leido != d.verdad) r.diferencias++;
	}
	(void)valor_en;
	return r;
}

int main() {
	int fallos = 0;
	const int bufs[] = {1, 2, 3, 5, 6};
	std::printf("N  etiqueta      lector    lecturas  diferencias  espera_cpu\n");
	for (int n: bufs) {
		for (int ea = 0; ea < 2; ++ea) for (int ev = 0; ev < 2; ++ev) {
			Resultado tot;
			for (uint32_t s = 1; s <= 200; ++s) {
				const auto r = Simula(ea != 0, ev != 0, n, 64, s);
				tot.lecturas += r.lecturas; tot.diferencias += r.diferencias; tot.espera_cpu += r.espera_cpu;
			}
			std::printf("%d  %-12s  %-8s  %8llu  %11llu  %10llu\n", n, ea ? "al-acabar" : "al-traducir", ev ? "en-vivo" : "copia",
			            (unsigned long long)tot.lecturas, (unsigned long long)tot.diferencias, (unsigned long long)tot.espera_cpu);
			if (ea && tot.diferencias != 0) fallos++;             // con etiqueta al acabar todo debe dar 0
			if (!ea && !ev && tot.diferencias != 0) fallos++;      // la copia al traducir siempre es correcta
		}
	}
	std::printf(fallos == 0 ? "RESULTADO: OK\n" : "RESULTADO: FALLO (%d)\n", fallos);
	return fallos == 0 ? 0 : 1;
}
