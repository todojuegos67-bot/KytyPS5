#pragma once
// (alimenta, 12-13) Huecos de la GPU por falta de trabajo: medida (KYTY_ALIMENTA=1) y arreglo (KYTY_ALIMENTA_FIX).
//
// CAUSA (codigo, commandScheduler.cpp CompleteDraws / CompleteDispatch / GpuBusy): un lote de draws (256) o de dispatches
// (32) ya traducido se RETIENE mientras la GPU "aun tiene trabajo" y solo se entrega cuando GpuBusy() es falso, es decir,
// cuando la GPU YA HA ACABADO todo lo entregado (m_driver_tick completo). Cada lote retenido sale, por construccion, con
// la GPU parada: la GPU se queda sin trabajo durante la deteccion (cada 16 draws / 4 dispatches), la cola del grabador
// (Kyty.Record: lo grabado hasta el envio + vkEndCommandBuffer + vkQueueSubmit) y el arranque del buffer, aunque el
// trabajo ya estaba traducido. Ademas el ultimo lote del fotograma sale grande (hasta 8 lotes = 2048 draws) y la GPU lo
// ejecuta entero DESPUES de la ultima entrega: esa cola retrasa la etiqueta del fotograma que espera el cull (q49) y con
// el los bits que leen los workers del juego mientras el hilo de render espera (~2,8 ms/fot "esperando al juego").
// El aplazamiento de flushes sin espera (DeferrableFlush / FlushedDeferred) ya usa la regla buena: entregar cuando la GPU
// esta en su ULTIMA entrega (BacklogAtLeast(2) falso: "so it never runs dry waiting for this one").
// ARREGLO (KYTY_ALIMENTA_FIX=1, o "KYTY_ALIMENTA_FIX=1" en una ventana de KYTY_CONVAR_AB; APAGADO por defecto): el lote
// retenido se entrega con la misma regla que los flushes aplazados: en cuanto a la GPU solo le queda la entrega que esta
// ejecutando (siempre una en cola detras: no se vacia), en vez de esperar a que este parada. No cambia el orden (las
// fronteras de lote ya existen, con la misma barrera completa), ni lo que se dibuja, ni la generacion de fotogramas.
//
// MEDIDA (KYTY_ALIMENTA=1, enciende tambien gpu-tiempo; solo mide): con las marcas de tiempo de gpu-tiempo (TOP al empezar
// cada buffer, BOTTOM al acabar) y tres relojes de CPU por buffer (primera retencion del lote, entrega del hilo de render,
// vkQueueSubmit devuelto en el grabador), cada hueco de la GPU entre buffers se reparte en:
//   sin traducir (render traduciendo)  - el render aun no habia llegado a ninguna frontera de ese trabajo
//   sin traducir (render parado)       - idem, con el render esperando trabajo del juego (cull / workers)
//   retenido                           - ya traducido y en frontera, retenido por la regla de entrega
//   grabador                           - entregado por el render, aun no en vkQueueSubmit (Kyty.Record)
//   dependencia                        - ya en la GPU y sin empezar (semaforos: subidas, otra cola)
// mas la cola tras la ultima entrega del fotograma (GPU trabajando despues de que la CPU entrego lo ultimo), el primer
// envio desde el flip y envios por fotograma. Reloj de la GPU a CPU sin extensiones: desfase = minimo por fotograma de
// (inicio en GPU - vkQueueSubmit) (algun buffer empieza en cuanto se entrega con la GPU parada); vale en NVIDIA/AMD/Intel.
// Linea [alimenta] cada 10 s, separada por el valor del arreglo (A = apagado, B = encendido) para un A/B en un solo proceso;
// los fotogramas en el primer segundo tras un cambio de ventana no cuentan. Apagado: una carga relajada por consulta.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

namespace Alimenta {

inline int64_t NowNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

[[nodiscard]] inline bool Medir() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_ALIMENTA");
		const bool  r = v != nullptr && v[0] == '1';
		if (r) {
			std::printf("[alimenta] KYTY_ALIMENTA=1: SOLO MIDE los huecos de la GPU (sin traducir / retenido / grabador / "
			            "dependencia), la cola tras la ultima entrega y los envios por fotograma. Linea [alimenta] cada 10 s.\n");
			std::fflush(stdout);
		}
		return r;
	}();
	return on;
}

// 0 apagado (como antes), 1 encendido, 3 lo deciden las ventanas de KYTY_CONVAR_AB.
inline std::atomic<int>  g_modo {-1};
inline std::atomic<int>* g_slot = nullptr;
[[gnu::noinline]] inline int Leer() {
	const char* v    = std::getenv("KYTY_ALIMENTA_FIX");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	int         modo = 0;
	if (ab != nullptr && std::strstr(ab, "KYTY_ALIMENTA_FIX") != nullptr) modo = 3;
	else if (v != nullptr && v[0] == '2') modo = 2;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[alimenta] KYTY_ALIMENTA_FIX: %s\n",
		            modo == 0   ? "0 (como antes: cada entrega lleva todas sus esperas de semaforo)"
		            : modo == 2 ? "2 (el grabador quita de cada entrega las esperas de semaforo ya cumplidas)"
		                        : "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_ALIMENTA_FIX=2)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}
[[nodiscard, gnu::always_inline]] inline int Fix() {
	int modo = g_modo.load(std::memory_order_relaxed);
	if (modo < 0) modo = Leer();
	if (modo != 3) return modo;
	return AbInterruptores::Cached(g_slot, "KYTY_ALIMENTA_FIX") != 0 ? 2 : 0;
}
// (12-13, build 3) El 1 (soltar lotes retenidos antes) se quito: log 20261213-183334-253, 4 ciclos, render -0.85/+0.02/
// +0.12/-0.38 ms (ruido), ocupado max +3.63 ms, retenido 0.31 -> 0.15 ms/fot: no ayuda. KYTY_ALIMENTA_FIX=1 = apagado.
// 2: ver ReplaySubmit (commandScheduler.cpp): esperas de semaforo timeline ya cumplidas fuera del vkQueueSubmit.
inline std::atomic<uint64_t> g_esperas[2], g_quitadas[2], g_entregas[2]; // (grabador) esperas vistas / quitadas / entregas

// ---- Hilo que graba (render): primera retencion del buffer abierto (0 = ninguna).
inline thread_local int64_t t_hold_ns = 0;
inline void NoteHold() noexcept {
	if (t_hold_ns == 0) t_hold_ns = NowNs();
}

// ---- Por valor del arreglo (0 = A, 1 = B).
struct Acc {
	uint64_t frames = 0, envios = 0, huecos = 0, huecos_100 = 0, sueltas = 0, sueltas_seco = 0;
	double   busy = 0, ocio = 0, trad = 0, juego = 0, retenido = 0, grabador = 0, dep = 0, cola = 0, primer = 0;
	double   grab_cola = 0, dep_sem = 0; // grabador: hasta que el grabador llega a la entrega; dependencia: con espera de semaforo
};
inline Acc g_acc[2];                        // (hilo de render: lo llena ReadSlot de gpu-tiempo, en el flip)
inline std::atomic<uint64_t> g_sueltas[2];   // lotes retenidos entregados
inline std::atomic<uint64_t> g_seco[2];      // de ellos, con la GPU ya parada

// Entrega de un lote que se retuvo (`seco`: la GPU ya no tenia nada).
inline void NoteRelease(int fix, bool seco) noexcept {
	fix = fix != 0 ? 1 : 0;
	g_sueltas[fix].fetch_add(1, std::memory_order_relaxed);
	if (seco) g_seco[fix].fetch_add(1, std::memory_order_relaxed);
}

// ---- Intervalos del render parado (esperando trabajo del juego); escribe y lee el hilo de render.
constexpr uint32_t IdleRing = 16384;
struct Iv {
	int64_t a = 0, b = 0;
};
inline Iv       g_idle[IdleRing];
inline uint64_t g_idle_n  = 0;
inline int64_t  g_idle_a  = 0;
inline void IdleIni() noexcept {
	if (Medir()) g_idle_a = NowNs();
}
inline void IdleFin() noexcept {
	if (!Medir() || g_idle_a == 0) return;
	g_idle[g_idle_n % IdleRing] = {g_idle_a, NowNs()};
	++g_idle_n;
	g_idle_a = 0;
}
// ns de [a, b) con el render parado (intervalos cronologicos: del mas nuevo hacia atras).
[[nodiscard]] inline double IdleOverlap(int64_t a, int64_t b) noexcept {
	if (b <= a) return 0;
	double   r = 0;
	uint64_t k = g_idle_n;
	for (uint32_t i = 0; i < IdleRing && k > 0; ++i) {
		const Iv& iv = g_idle[--k % IdleRing];
		if (iv.b <= a) break;
		const int64_t lo = std::max(a, iv.a), hi = std::min(b, iv.b);
		if (hi > lo) r += static_cast<double>(hi - lo);
	}
	return r;
}

// ---- Fronteras de ventana: los fotogramas abiertos en el primer segundo tras un cambio no cuentan.
inline int     g_ultimo_fix    = -1;
inline int64_t g_cambio_ns     = 0;
// En el flip que abre un fotograma: su cubeta (0/1) o -1 si no cuenta.
[[nodiscard]] inline int8_t Cubeta(int64_t now) noexcept {
	const int f = Fix();
	if (f != g_ultimo_fix) {
		g_ultimo_fix = f;
		g_cambio_ns  = now;
	}
	return now - g_cambio_ns < 1'000'000'000ll ? int8_t {-1} : static_cast<int8_t>(f != 0 ? 1 : 0);
}

inline void Informe(int64_t now) {
	static int64_t last = 0;
	if (last == 0) {
		last = now;
		return;
	}
	if (now - last < 10'000'000'000ll) return;
	last = now;
	for (int c = 0; c < 2; ++c) {
		Acc&           a  = g_acc[c];
		const uint64_t su = g_sueltas[c].exchange(0, std::memory_order_relaxed);
		const uint64_t se = g_seco[c].exchange(0, std::memory_order_relaxed);
		const uint64_t es = g_esperas[c].exchange(0, std::memory_order_relaxed), qu = g_quitadas[c].exchange(0, std::memory_order_relaxed);
		const uint64_t en = g_entregas[c].exchange(0, std::memory_order_relaxed);
		if (a.frames == 0) continue;
		const double n = static_cast<double>(a.frames), ms = 1e6 * n;
		std::printf("[alimenta] %s: %llu fot | GPU ocupada %.2f ociosa %.2f ms/fot = sin traducir (render traduciendo) %.2f + "
		            "sin traducir (render parado) %.2f + retenido %.2f + grabador %.2f (cola del grabador %.2f, end+submit %.2f) + "
		            "dependencia %.2f (con semaforo %.2f, sin %.2f) | cola tras la ultima "
		            "entrega %.2f ms | primer envio desde el flip %.2f ms | envios %.1f/fot, huecos %.1f/fot (>100 us %.1f) | lotes "
		            "retenidos entregados %.1f/fot (con la GPU ya parada %.1f) | esperas de semaforo %.2f/entrega, quitadas por ya "
		            "cumplidas %.2f/entrega (%llu entregas)\n",
		            c == 0 ? "A (arreglo apagado)" : "B (KYTY_ALIMENTA_FIX=2)", static_cast<unsigned long long>(a.frames), a.busy / ms,
		            a.ocio / ms, a.trad / ms, a.juego / ms, a.retenido / ms, a.grabador / ms, a.grab_cola / ms,
		            (a.grabador - a.grab_cola) / ms, a.dep / ms, a.dep_sem / ms, (a.dep - a.dep_sem) / ms, a.cola / ms, a.primer / ms,
		            static_cast<double>(a.envios) / n, static_cast<double>(a.huecos) / n, static_cast<double>(a.huecos_100) / n,
		            static_cast<double>(su) / n, static_cast<double>(se) / n, en ? static_cast<double>(es) / static_cast<double>(en) : 0.0,
		            en ? static_cast<double>(qu) / static_cast<double>(en) : 0.0, static_cast<unsigned long long>(en));
		a = Acc {};
	}
	std::fflush(stdout);
}

} // namespace Alimenta
