#pragma once
// (par-acb-ya, 12-13) KYTY_PAR_ACB_YA=1 SOLO como interruptor en vivo de una ventana de KYTY_CONVAR_AB (apagado por defecto;
// sin esa ventana vale 0). Solo actua con el modo 4 (KYTY_PAR_RENDER) armado; sin el modo 4 no cambia nada.
//
// CAUSA (logs 20261213-211515-614 / 20261213-212306-610, ventana B del modo 4 frente a BASE):
//   - [cull-bits] lecturas de vuelta de los bits del cull que esperan "aun detras de la cola grafica": A 248-279 / 5 s,
//     B 292-409 / 5 s; espera media de los bits A 1.52 ms, B 1.66-1.93 ms; [parpadeo6] esperas de los workers del juego
//     A ~3.9 s / 5 s, B 4.5-5.7 s / 5 s (suma de hilos). El trabajo que escribe esos bits esta TRADUCIDO (la etiqueta que
//     el juego espera se escribe al traducir: el juego ya esta leyendo), pero su command buffer sigue ABIERTO.
//   - Por que: en el modo 4 armado las etiquetas aplazadas (E1) van apagadas, asi que BufferFlushDeferrable ya no ve
//     "etiqueta en el buffer abierto" y aplica DeferrableFlush: con la GPU con >= 2 envios en cola, el buffer se queda
//     abierto. Afecta a lo que el modo 4 traduce por el camino normal en el hilo de render: los ACB de las colas de
//     computo (la cadena del cull q49: Hi-Z / LOD / cull, [render-mt] computo ACB 4.4-5.3 ms/fot, ~60 trozos) y las DCB
//     ligeras (KYTY_PAR_LIGERO). Las DCB de los trabajadores ya se envian al entregarse (BufferFlush en el commit).
//   - cull-flush intenta tapar esto por granulos calientes, pero su tope de 24 envios/fotograma se agota cada fotograma
//     (1100-2200 peticiones / 5 s sin hacer por el tope).
// ARREGLO (B): en el modo 4 armado, un trozo de ACB (cola != 0) o de DCB por el camino normal que acaba COMPLETO se envia
// a la GPU YA (BufferFlush, su propio envio), como el commit de los trabajadores. No cambia el orden de traduccion, ni lo
// que ve el juego (las etiquetas ya se escribian al traducir), ni los bytes: solo cierra antes un envio que ya iba a salir,
// en el mismo orden de la cola de Vulkan. Sin parpadeos posibles por construccion (mismo orden en GPU, mismas barreras).
// No toca la generacion de fotogramas. Vale para cualquier GPU (solo vkQueueSubmit antes).
//
// MEDIDA: linea [par-acb-ya] cada 5 s, por ventana (A = 0, B = 1, segun el valor del interruptor en cada fotograma):
// envios adelantados/fot, espera media de los bits del cull (latencia etiqueta -> GPU acaba -> el juego los ve), lecturas
// aun detras de la cola grafica/fot, espera de los workers del juego en esas lecturas (ms/fot, suma de hilos), render
// parado (ms/fot) y fotograma medio. La ocupacion de la GPU: [alimenta] / [gpu-tiempo] de la misma partida.
#include "local/ab-interruptores.h"
#include "local/cull-bits.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>

namespace ParAcbYa {

// El interruptor en vivo (0 sin ventana que lo nombre).
[[nodiscard]] inline bool On() noexcept {
	static std::atomic<int>* slot = nullptr;
	return AbInterruptores::Cached(slot, "KYTY_PAR_ACB_YA") != 0;
}

inline std::atomic<uint64_t> g_adelantados {0}; // envios hechos YA en vez de aplazables (hilo de render)

struct Side {
	uint64_t frames = 0, adel = 0, settles = 0, settle_us = 0, graf = 0;
	double   idle_ms = 0, frame_ms = 0;
};

// Hilo de render, en cada frontera de fotograma. idle_ns = LiveControl::g_render_idle_ns (acumulado).
inline void OnFrame(uint64_t idle_ns) {
	static bool     any = false;
	static Side     side[2];
	static uint64_t last_idle = 0, last_adel = 0, last_s = 0, last_us = 0, last_g = 0;
	static int64_t  last_t = 0, last_rep = 0;
	const int64_t   now = std::chrono::duration_cast<std::chrono::nanoseconds>(
                          std::chrono::steady_clock::now().time_since_epoch())
                          .count();
	const bool b = On();
	any |= b;
	uint64_t s = 0, us = 0, g = 0;
	for (const auto& a: CullBits::g_acc) {
		s += a.settles.load(std::memory_order_relaxed);
		us += a.settle_us.load(std::memory_order_relaxed);
		g += a.paths[CullBits::PGraphics].load(std::memory_order_relaxed);
	}
	const uint64_t adel = g_adelantados.load(std::memory_order_relaxed);
	if (last_t != 0) {
		auto& x = side[b ? 1 : 0];
		++x.frames;
		x.adel += adel - last_adel;
		x.settles += s - last_s;
		x.settle_us += us - last_us;
		x.graf += g - last_g;
		x.idle_ms += static_cast<double>(idle_ns - last_idle) / 1e6;
		x.frame_ms += static_cast<double>(now - last_t) / 1e6;
	} else {
		last_rep = now;
	}
	last_t = now, last_idle = idle_ns, last_adel = adel, last_s = s, last_us = us, last_g = g;
	if (!any || now - last_rep < 5'000'000'000LL) return;
	last_rep = now;
	for (int i = 0; i < 2; ++i) {
		auto& x = side[i];
		if (x.frames == 0) continue;
		const double f = static_cast<double>(x.frames);
		std::printf("[par-acb-ya] 5 s %s: %llu fot, fotograma %.2f ms, render parado %.2f ms/fot | envios adelantados %.1f/fot | "
		            "bits del cull: lecturas %.1f/fot, espera media %.3f ms, espera de los workers %.2f ms/fot (suma de hilos), "
		            "aun detras de la cola grafica %.1f/fot\n",
		            i != 0 ? "B (KYTY_PAR_ACB_YA=1)" : "A", static_cast<unsigned long long>(x.frames), x.frame_ms / f,
		            x.idle_ms / f, static_cast<double>(x.adel) / f, static_cast<double>(x.settles) / f,
		            x.settles != 0 ? static_cast<double>(x.settle_us) / 1000.0 / static_cast<double>(x.settles) : 0.0,
		            static_cast<double>(x.settle_us) / 1000.0 / f, static_cast<double>(x.graf) / f);
		x = Side {};
	}
	std::fflush(stdout);
}

} // namespace ParAcbYa
