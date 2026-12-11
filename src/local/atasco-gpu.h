#pragma once
// (atasco-gpu, 12-11) ENCENDIDO por defecto; KYTY_ATASCO_GPU=0 lo apaga. Detecta cuando TODA la GPU va lenta (no solo
// la cola grafica) y, mientras dura, pide a tex-stream bajar las texturas LEJANAS (nivel 2, umbral 2; cercanas y fijadas
// intactas) para soltar VRAM. Sale solo cuando la GPU vuelve a responder.
//
// Por que (log 20261211-020052-476, a35f2b3, PC pequeno simulado, Optimizado 16/8, FG), lineas 92423-95993:
//   - 40 fps -> 15 fps durante 30 s con el hilo de render parado (idle 35-45 ms/fot) esperando al juego, y el juego
//     esperando lecturas de vuelta de los bits del cull ([cull-bits] espera media 1.0 -> 12.8-20.1 ms; [parpadeo6]
//     1.7 s -> 11 s de esperas por 5 s).
//   - NO es el cull nativo: en 93555 y 94063 hay 0 culls nativos y sigue igual; antes (91565) habia 468 sin problema.
//     "[cull-nativo-ab] ... 191" (92308) es la linea normal de cada 5 s (1 nativo/fot), no un A/B que se activa.
//   - Es la GPU ENTERA: la copia trivial de la segunda cola de transferencia (rb-libre: escritor YA acabado, nada
//     delante) pasa de 0.056 ms a 1.6-2.9 ms (x30-50); la etiqueta de la mascara del cull de decales 3 -> 29 ms
//     ([mascara-cull], 10 por la salvaguarda de 50 ms); [padlate] input -> gpu done 9.4 -> 24-35 ms; [esperas-render]
//     "gpu" 0 -> 190-224 ms por 5 s; [rb-compartida] fase "cola" max ~50 ms (un fotograma de GPU) en cada ventana.
//     El hilo de render graba lo mismo (render-mt ~24 ms/fot): lo que tarda es la ejecucion en la GPU.
//   - VRAM del proceso 6828-6894 MiB contra presupuesto del driver 7047 (97-98 %), que cae a 6993 (94532) y 6947
//     (95552) DENTRO del atasco: el sintoma de paginacion de WDDM (todas las colas esperan a las operaciones de
//     paginacion). [vram] 6894 sobre su presupuesto 6791. tex-stream estaba en nivel 1 (0 mips limitados).
// Lo que hace: cada 1 s (hilo de render, desde TexStream::Tick) mira la espera media de las copias de rb-libre (sonda
// de latencia de toda la GPU, sin coste anadido). ENTRA si > 0.5 ms con >= 8 copias en 1 s durante 2 s seguidos;
// SALE si < 0.25 ms durante 3 s seguidos. Mientras: TexStream trata la VRAM como >= 100 % (nivel 2, umbral 2), con su
// propia salvaguarda "inutil" (si en 10 s no suelta nada, deja de limitar 60 s). No toca la FG, ni el cull, ni las
// sombras, ni la resolucion.
// Linea "[atasco-gpu]" al entrar y al salir (con el porque) y resumen cada 5 s mientras dura.

#include "local/cull-bits.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace AtascoGpu {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_ATASCO_GPU");
		const bool  r = v != nullptr && v[0] == '1'; // (12-11) APAGADO por defecto: el usuario no quiere que se toquen las texturas
		std::printf("[atasco-gpu] %s\n", r ? "encendido por defecto (KYTY_ATASCO_GPU=0 lo apaga): si toda la GPU va lenta "
		                                     "(copias de rb-libre > 0.5 ms) baja las texturas lejanas hasta que se recupere"
		                                   : "apagado (KYTY_ATASCO_GPU=0)");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

inline std::atomic<bool> g_activo {false};
[[nodiscard]] inline bool Activo() noexcept { return g_activo.load(std::memory_order_relaxed); }

// Hilo de render, cada ~200 ms (TexStream::Tick). used/tope en bytes.
inline void Tick(uint64_t ahora_ms, uint64_t used, uint64_t tope) {
	if (!On()) return;
	static uint64_t desde = 0, l_n = 0, l_ns = 0, l_bits_n = 0, l_bits_ns = 0;
	static int      malos = 0, buenos = 0;
	static uint64_t entradas = 0, entrada_ms = 0, ult_rep = 0;
	static double   peor_ms = 0.0;
	if (desde == 0) {
		desde = ahora_ms;
		l_n = CullBits::g_libre_n.load(std::memory_order_relaxed), l_ns = CullBits::g_libre_ns.load(std::memory_order_relaxed);
		return;
	}
	if (ahora_ms - desde < 1000) return;
	desde = ahora_ms;
	const uint64_t n = CullBits::g_libre_n.load(std::memory_order_relaxed), ns = CullBits::g_libre_ns.load(std::memory_order_relaxed);
	const uint64_t dn = n - l_n, dns = ns - l_ns;
	l_n = n, l_ns = ns;
	// Espera media de los asentados de bits (todas las rutas), solo para el log.
	const uint64_t bn = CullBits::g_acc[1].rb_n.load(std::memory_order_relaxed), bns = CullBits::g_acc[1].rb_ns.load(std::memory_order_relaxed);
	const uint64_t dbn = bn - l_bits_n, dbns = bns - l_bits_ns;
	l_bits_n = bn, l_bits_ns = bns;
	const double media    = dn > 0 ? static_cast<double>(dns) / 1e6 / static_cast<double>(dn) : 0.0;
	const double bits_ms  = dbn > 0 ? static_cast<double>(dbns) / 1e6 / static_cast<double>(dbn) : 0.0;
	const double used_mib = static_cast<double>(used) / 1048576.0, tope_mib = static_cast<double>(tope) / 1048576.0;
	const bool   activo   = g_activo.load(std::memory_order_relaxed);
	if (dn >= 8 && media > 0.5) ++malos, buenos = 0;
	else if (dn == 0 || media < 0.25) ++buenos, malos = 0;
	if (!activo && malos >= 2) {
		g_activo.store(true, std::memory_order_relaxed);
		++entradas, entrada_ms = ahora_ms, ult_rep = ahora_ms, peor_ms = media;
		std::printf("[atasco-gpu] ENTRA (%llu): toda la GPU lenta 2 s seguidos: copia de rb-libre (escritor ya acabado) "
		            "%.2f ms de media en %llu copias (normal ~0.06), bits del cull %.2f ms; VRAM %.0f / %.0f MiB (%.0f %%) -> "
		            "texturas lejanas -1 (tex-stream nivel 2), cercanas intactas\n",
		            static_cast<unsigned long long>(entradas), media, static_cast<unsigned long long>(dn), bits_ms, used_mib,
		            tope_mib, tope_mib > 0 ? used_mib * 100.0 / tope_mib : 0.0);
		std::fflush(stdout);
	} else if (activo) {
		if (media > peor_ms) peor_ms = media;
		if (buenos >= 3) {
			g_activo.store(false, std::memory_order_relaxed);
			std::printf("[atasco-gpu] SALE tras %.1f s: rb-libre %.2f ms (< 0.25 ms 3 s seguidos), bits del cull %.2f ms, "
			            "peor %.2f ms; VRAM %.0f / %.0f MiB\n",
			            static_cast<double>(ahora_ms - entrada_ms) / 1000.0, media, bits_ms, peor_ms, used_mib, tope_mib);
			std::fflush(stdout);
		} else if (ahora_ms - ult_rep >= 5000) {
			ult_rep = ahora_ms;
			std::printf("[atasco-gpu] SIGUE (%.0f s): rb-libre %.2f ms (%llu copias/s), bits del cull %.2f ms; VRAM %.0f / %.0f MiB\n",
			            static_cast<double>(ahora_ms - entrada_ms) / 1000.0, media, static_cast<unsigned long long>(dn),
			            bits_ms, used_mib, tope_mib);
			std::fflush(stdout);
		}
	}
}

} // namespace AtascoGpu
