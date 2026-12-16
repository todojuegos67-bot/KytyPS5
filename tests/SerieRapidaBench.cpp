// (int-weave2-a, docs §42.2) Microbenchmark del coste de KYTY_MT=1 en el hilo de render con la ruta rapida, con las llamadas
// reales del log 20261216-080339-390 ([mt-serie]: 15 DCB/fot, ~15 500 paquetes/fot, ~6 700 draws/fot) y 0 draws ejecutadas:
//  - lanzar: copiar el estado inicial (Estado 6928 B, como CopyStateFrom) y encolar el puntero (release + notify) al lector;
//  - por paquete: FotoMtAnotaRapida (marca + comparacion de opcode; tablas: ~1 de cada 20 paquetes, sin copia pendiente);
//  - por draw: FotoMtPasoRapido con el indice compacto: foto esperada, tramo perdido o sin tramo -> Ejecuta::Paso inline.
// uso: SerieRapidaBench [fotogramas]
#include "graphics/guest_gpu/mt/ejecuta.h"
#include "graphics/guest_gpu/mt/salto.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

using namespace Libs::Graphics::Mt;
static std::atomic<bool> g_copiada {true};
static uint64_t          g_tablas = 0;
[[gnu::noinline]] static void AnotaRapida(uint32_t opcode) noexcept {
	if (Ejecuta::t.marcada) Ejecuta::Anota();
	if (opcode != 0x73 && opcode != 0x74 && opcode != 0x75) return;
	if (!g_copiada.load(std::memory_order_acquire)) std::this_thread::yield();
	++g_tablas;
}
static uint64_t g_k = 0, g_mt0 = 0;
static uint32_t g_perdido = UINT32_MAX;
[[gnu::noinline]] static const uint32_t* PasoRapido(const uint32_t* packet, const Salto::Ind* ind, const std::atomic<size_t>& publicadas) {
	const auto     pub = static_cast<uint32_t>(publicadas.load(std::memory_order_acquire));
	const auto     k   = static_cast<uint32_t>(g_k);
	const uint32_t i   = k < pub && ind[k].paquete == packet ? k : Salto::Busca(ind, pub, k, packet);
	if (i == Salto::Ninguno) return ++g_k, ++g_mt0, (void)Ejecuta::Paso(packet, true, false, false, 0), nullptr;
	g_k = i + 1;
	const auto& e = ind[i];
	if (e.tramo == UINT32_MAX || e.tramo == g_perdido) return ++g_mt0, (void)Ejecuta::Paso(packet, true, true, false, 0), nullptr;
	g_perdido = e.tramo; // (primera draw del tramo: Reclama lo da por perdido; las siguientes, una comparacion)
	return ++g_mt0, (void)Ejecuta::Paso(packet, true, true, false, 0), nullptr;
}
int main(int argc, char** argv) {
	const int frames = argc > 1 ? std::atoi(argv[1]) : 2000;
	constexpr int dcbs = 15, paq = 15500 / dcbs, draws = 6700 / dcbs;
	std::mt19937 r(5);
	std::vector<std::vector<uint32_t>> dcb(dcbs, std::vector<uint32_t>(paq * 4));
	std::vector<std::vector<uint8_t>>  op(dcbs, std::vector<uint8_t>(paq));
	for (auto& o: op) for (auto& x: o) x = r() % 20 == 0 ? 0x73 : 0x69;
	std::vector<Salto::Ind> ind(4096);
	std::atomic<size_t>     publicadas {0};
	alignas(64) static uint8_t estado[6928], copia[6928];
	std::atomic<uint64_t>      pedido {0};
	std::atomic<bool>          parar {false};
	std::thread lector([&] { uint64_t v = 0; for (;;) { pedido.wait(v); v = pedido.load(); if (parar.load()) return; } });
	double lanzar = 0, paquete = 0, draw = 0;
	for (int f = 0; f < frames; ++f)
		for (int d = 0; d < dcbs; ++d) {
			// el lector "ya publico" fotos (la mitad de los draws), cada 50 draws un tramo
			publicadas.store(draws / 2, std::memory_order_relaxed);
			for (int k = 0; k < draws; ++k) ind[k] = Salto::Ind {dcb[d].data() + k * 4, static_cast<uint32_t>(k / 50 + f * 100), 4, 0};
			auto t0 = std::chrono::steady_clock::now();
			std::memcpy(copia, estado, sizeof estado); // CopyStateFrom
			g_copiada.store(false, std::memory_order_relaxed), g_k = 0, g_perdido = UINT32_MAX;
			pedido.fetch_add(1, std::memory_order_release), pedido.notify_one();
			g_copiada.store(true, std::memory_order_release); // (el lector lo haria; aqui no se espera)
			auto t1 = std::chrono::steady_clock::now();
			lanzar += std::chrono::duration<double, std::milli>(t1 - t0).count();
			t0 = std::chrono::steady_clock::now();
			for (int k = 0; k < paq; ++k) AnotaRapida(op[d][k]);
			t1 = std::chrono::steady_clock::now();
			paquete += std::chrono::duration<double, std::milli>(t1 - t0).count();
			t0 = std::chrono::steady_clock::now();
			for (int k = 0; k < draws; ++k) (void)PasoRapido(dcb[d].data() + k * 4, ind.data(), publicadas);
			t1 = std::chrono::steady_clock::now();
			draw += std::chrono::duration<double, std::milli>(t1 - t0).count();
		}
	parar.store(true), pedido.fetch_add(1), pedido.notify_one(), lector.join();
	std::printf("SerieRapidaBench (%d DCB, %d paquetes, %d draws por fotograma, 0 ejecutadas): lanzar %.4f ms/fot, por paquete %.4f ms/fot, por draw %.4f ms/fot, TOTAL %.4f ms/fot (criterio <= 0,3) [tablas %llu, MT=0 directo %llu]\n",
	            dcbs, paq * dcbs, draws * dcbs, lanzar / frames, paquete / frames, draw / frames, (lanzar + paquete + draw) / frames,
	            (unsigned long long)g_tablas, (unsigned long long)g_mt0);
	return (lanzar + paquete + draw) / frames <= 0.3 ? 0 : 1;
}
