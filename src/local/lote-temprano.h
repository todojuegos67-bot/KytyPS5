#pragma once
// (lote-temprano, 12-11) KYTY_LOTE_TEMPRANO=N (APAGADO por defecto; N>=1 = rangos pendientes que disparan la entrega).
// CAUSA (log 20261211-034824-269, vista pesada ~40 fps): con PROT-LOTE el sin-acceso de lo que escribe la GPU solo se
// entrega al hilo aparte en el envio y en paquetes "sin efecto" (NOP, EVENT_WRITE, ACQUIRE_MEM...). Lo acumulado entre
// esa entrega y el siguiente punto de sincronia (WRITE_DATA 0x37, etiquetas E1, comando del juego) lo aplica el propio
// hilo de render, y en ese punto espera ademas al hilo aparte, que acaba de recibir su lote:
//   [raiz8] hilo de render read-flush 139.8 VirtualProtect/fot, 844 paginas, 0.57 ms/fot;
//   [prot-lote] esperas en puntos de sincronia 755/s 16.8 ms/s (~0.42 ms/fot; 22 us cada una), 244 flushes/s en el render.
// AQUI: cada rango sin-acceso se entrega al hilo aparte EN CUANTO se anota (al llegar a N pendientes), con el mismo
// mecanismo ya encendido por defecto en el envio (LoteHandOff: cola FIFO con secuencia; una proteccion posterior del
// render sobre esas paginas espera solo esos lotes, LoteWaitOverlapping; un punto de sincronia espera todos, como antes).
// El hilo aparte trabaja mientras el render sigue traduciendo: al llegar al punto de sincronia ya esta hecho.
// Lo que ve el juego no cambia: el sin-acceso sigue en efecto antes de cualquier etiqueta/espera/escritura (el punto de
// sincronia espera todos los lotes); solo se adelanta su aplicacion (como sin aplazar, pero fuera del render). El hilo
// aparte junta los rangos de sus lotes hasta cada etiqueta (mismo argumento que prot-junta: todos NO_ACCESS, el orden
// entre ellos no importa, cada etiqueta despues de todos los anteriores).
// KYTY_LOTE_TEMPRANO_AB=1: ventanas de 5 s alternas A (apagado) / B (encendido) en el mismo proceso; linea
// [lote-temprano-ab] por ventana con ms del hilo de render por fotograma (media, p99, max), esperas y entregas.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace LoteTemprano {

struct Config {
	uint32_t n  = 0; // rangos pendientes que disparan la entrega (0 = apagado)
	bool     ab = false;
};
inline const Config& Cfg() {
	static const Config c = [] {
		Config      r;
		const char* v  = std::getenv("KYTY_LOTE_TEMPRANO");
		const char* ab = std::getenv("KYTY_LOTE_TEMPRANO_AB");
		r.ab           = ab != nullptr && ab[0] == '1';
		r.n            = v != nullptr ? static_cast<uint32_t>(std::strtoul(v, nullptr, 10)) : 0u;
		if (r.ab && r.n == 0) r.n = 1;
		std::printf("[lote-temprano] KYTY_LOTE_TEMPRANO=%u%s: %s\n", r.n, r.ab ? " (A/B cada 5 s, B = encendido)" : "",
		            r.n == 0 ? "apagado (el sin-acceso se entrega al hilo aparte solo en el envio, como antes)"
		                     : "ENCENDIDO (el sin-acceso se entrega al hilo aparte en cuanto se anota; requiere KYTY_PROT_LOTE=1)");
		std::fflush(stdout);
		return r;
	}();
	return c;
}

inline std::atomic<bool> g_b {false}; // ventana B del A/B (encendido)

// Rangos pendientes a partir de los cuales se entrega ya (0 = no entregar antes del envio).
[[nodiscard]] inline uint32_t Umbral() {
	const auto& c = Cfg();
	if (c.n == 0) return 0;
	if (c.ab && !g_b.load(std::memory_order_relaxed)) return 0;
	return c.n;
}
// El hilo aparte junta rangos entre etiquetas (solo con el modo configurado; apagado: exactamente como antes).
[[nodiscard]] inline bool Junta() { return Cfg().n != 0; }

struct alignas(64) Lado {
	std::atomic<uint64_t> entregas {0}, rangos {0}, esperas_sync {0}, sync_ns {0}, esperas_solape {0}, solape_ns {0},
	    flush_rangos {0};
};
inline Lado g_lado[2];
[[nodiscard]] inline Lado& Ahora() { return g_lado[g_b.load(std::memory_order_relaxed) ? 1 : 0]; }

inline void NotaEntrega(uint64_t rangos) {
	if (Cfg().n == 0) return;
	auto& l = Ahora();
	l.entregas.fetch_add(1, std::memory_order_relaxed);
	l.rangos.fetch_add(rangos, std::memory_order_relaxed);
}
inline void NotaEspera(bool solape, uint64_t ns) {
	if (Cfg().n == 0) return;
	auto& l = Ahora();
	(solape ? l.esperas_solape : l.esperas_sync).fetch_add(1, std::memory_order_relaxed);
	(solape ? l.solape_ns : l.sync_ns).fetch_add(ns, std::memory_order_relaxed);
}
inline void NotaFlushRender(uint64_t rangos) {
	if (Cfg().n == 0 || rangos == 0) return;
	Ahora().flush_rangos.fetch_add(rangos, std::memory_order_relaxed);
}

// ---- medida por fotograma (solo el hilo de render: graphicsRun, gancho de render-mt) ----
inline thread_local uint64_t t_frame_ns = 0;
inline void NotaTrozo(uint64_t ns) {
	if (Cfg().n == 0) return;
	t_frame_ns += ns;
}
inline void Fotograma() {
	const auto& c = Cfg();
	if (c.n == 0) return;
	thread_local std::vector<double> fot;
	thread_local auto                inicio = std::chrono::steady_clock::now();
	thread_local double              acum_ms[2] {}, acum_n[2] {};
	fot.push_back(static_cast<double>(t_frame_ns) / 1e6);
	t_frame_ns     = 0;
	const auto now = std::chrono::steady_clock::now();
	if (now - inicio < std::chrono::seconds(5) || fot.empty()) return;
	inicio        = now;
	const bool b  = g_b.load(std::memory_order_relaxed);
	const auto n  = static_cast<double>(fot.size());
	double     s  = 0;
	for (double v: fot) s += v;
	std::sort(fot.begin(), fot.end());
	const double media = s / n, mx = fot.back();
	const double p99   = fot[std::min(fot.size() - 1, static_cast<size_t>(0.99 * n))];
	auto&        l     = g_lado[b ? 1 : 0];
	const auto   x     = [n](std::atomic<uint64_t>& a) { return static_cast<double>(a.exchange(0, std::memory_order_relaxed)) / n; };
	const double e = x(l.entregas), r = x(l.rangos), es = x(l.esperas_sync), sns = x(l.sync_ns), eo = x(l.esperas_solape),
	             ons = x(l.solape_ns), fr = x(l.flush_rangos);
	// (La primera ventana de cada lado tras el arranque cuenta igual; el lector compara ventanas vecinas.)
	acum_ms[b ? 1 : 0] += media, acum_n[b ? 1 : 0] += 1;
	std::printf("[lote-temprano-ab] ventana %s: hilo de render %.0f fot, media %.2f ms, p99 %.2f, max %.2f | entregas tempranas "
	            "%.1f/fot (%.1f rangos) | esperas del render: sincronia %.1f/fot %.3f ms, solape %.1f/fot %.3f ms | rangos "
	            "aplicados por el render en sincronia %.1f/fot | acumulado: A %.2f ms (%.0f ventanas), B %.2f ms (%.0f)\n",
	            !c.ab ? "encendido" : b ? "B (encendido)" : "A (apagado)", n, media, p99, mx, e, r, es, sns / 1e6, eo, ons / 1e6,
	            fr, acum_n[0] > 0 ? acum_ms[0] / acum_n[0] : 0.0, acum_n[0], acum_n[1] > 0 ? acum_ms[1] / acum_n[1] : 0.0,
	            acum_n[1]);
	std::fflush(stdout);
	fot.clear();
	if (c.ab) g_b.store(!b, std::memory_order_relaxed);
}

} // namespace LoteTemprano
