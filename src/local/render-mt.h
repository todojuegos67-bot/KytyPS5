#pragma once
// (render-mt, paso 1, 12-10) Reparto del hilo de render: lo que se quita YA y lo que mide el paso 2.
//  1) Despertares: perfil 20261210-100025-451 (mapa 9fe4a20a1): el hilo de render pasa ~6.8 % de sus muestras en
//     NtAlertThreadByThreadId(Ex), despertando a OTRO hilo dormido: Kyty.Record (Publish de cada trozo de 128 comandos,
//     ~1.150 muestras en las pilas de cabeza) y el hilo del juego de SendCommandSync (~1.090). Los dos giraban un numero
//     fijo de _mm_pause (4000 y 500: de ~10 a ~120 us segun la CPU) y despues dormian. Ahora giran por TIEMPO
//     (KYTY_RENDER_MT_GRABADOR_US, por defecto 500; KYTY_RENDER_MT_SYNC_US, por defecto 150): mientras giran, el render
//     les pasa trabajo sin llamada al sistema. Seguro por construccion: solo cambia cuanto espera despierto el que ya
//     esperaba; el orden, los datos y la sincronizacion (mismos atomicos seq_cst) no cambian.
//  2) Medida para el paso 2: ms/fotograma del hilo de render por cola (grafica / computo ACB), despertares que aun
//     hace y su coste, para decidir con UN log el traslado del ACB a su hilo (KYTY_TRADUCCION_MT) y el lector PM4.
// KYTY_RENDER_MT=0: todo como antes (giros por cuenta de pausas, sin linea). Linea [render-mt] cada 5 s.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <immintrin.h>

namespace RenderMt {

inline bool On() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_RENDER_MT");
		const bool  r  = v == nullptr || *v != '0';
		std::printf("[render-mt] KYTY_RENDER_MT=%d (%s)\n", r ? 1 : 0,
		            r ? "giros por tiempo antes de dormir (Kyty.Record, esperas sincronas del juego) + medida por cola"
		              : "como antes");
		std::fflush(stdout);
		return r;
	}();
	return on;
}
inline uint32_t EnvUs(const char* name, uint32_t def) {
	const char* v = std::getenv(name);
	return v != nullptr ? static_cast<uint32_t>(std::strtoul(v, nullptr, 10)) : def;
}
inline uint32_t GrabadorUs() {
	static const uint32_t us = On() ? EnvUs("KYTY_RENDER_MT_GRABADOR_US", 500) : 0;
	return us;
}
inline uint32_t SyncUs() {
	static const uint32_t us = On() ? EnvUs("KYTY_RENDER_MT_SYNC_US", 150) : 0;
	return us;
}

inline int64_t NowNs() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Gira hasta que `done()` o pasen `us` microsegundos. true: hecho girando (sin dormir).
template<typename Done>
inline bool SpinFor(uint32_t us, Done done) {
	if (done()) return true;
	if (us == 0) return false;
	const int64_t end = NowNs() + static_cast<int64_t>(us) * 1000;
	for (uint32_t i = 0;; ++i) {
		_mm_pause();
		if (done()) return true;
		if ((i & 31u) == 31u && NowNs() >= end) return false;
	}
}

struct Totals {
	std::atomic<uint64_t> ns_graf {0}, ns_acb {0}, n_graf {0}, n_acb {0};
	std::atomic<uint64_t> frames {0};
	std::atomic<uint64_t> wake_rec {0}, wake_rec_ns {0}; // el render despierta a Kyty.Record
	std::atomic<uint64_t> wake_sync {0}, wake_sync_ns {0}; // el render despierta a un hilo del juego (SendCommandSync)
	std::atomic<uint64_t> sync_total {0}, sync_spun {0};   // esperas sincronas del juego; resueltas girando
	std::atomic<uint64_t> rec_sleeps {0};                  // veces que Kyty.Record se durmio
	std::atomic<int64_t>  last_ns {0};
};
inline Totals g_t;

inline void Add(std::atomic<uint64_t>& a, uint64_t v = 1) { a.fetch_add(v, std::memory_order_relaxed); }

inline void Print() {
	if (!On()) return;
	const int64_t now  = NowNs();
	int64_t       last = g_t.last_ns.load(std::memory_order_relaxed);
	if (last == 0) { g_t.last_ns.store(now, std::memory_order_relaxed); return; }
	if (now - last < 5'000'000'000LL) return;
	g_t.last_ns.store(now, std::memory_order_relaxed);
	auto          take = [](std::atomic<uint64_t>& a) { return a.exchange(0, std::memory_order_relaxed); };
	const double  f    = static_cast<double>(std::max<uint64_t>(1, take(g_t.frames)));
	const double  ng = static_cast<double>(take(g_t.ns_graf)), na = static_cast<double>(take(g_t.ns_acb));
	const double  cg = static_cast<double>(take(g_t.n_graf)), ca = static_cast<double>(take(g_t.n_acb));
	const double  wr = static_cast<double>(take(g_t.wake_rec)), wrn = static_cast<double>(take(g_t.wake_rec_ns));
	const double  ws = static_cast<double>(take(g_t.wake_sync)), wsn = static_cast<double>(take(g_t.wake_sync_ns));
	const double  st = static_cast<double>(take(g_t.sync_total)), sp = static_cast<double>(take(g_t.sync_spun));
	const double  rs = static_cast<double>(take(g_t.rec_sleeps));
	std::printf("[render-mt] 5 s, %.0f fot: hilo de render en Process (con sus esperas dentro) %.2f ms/fot = grafica %.2f (%.1f trozos) + computo ACB "
	            "%.2f (%.1f trozos) | despertares que aun hace: Kyty.Record %.1f/fot (%.3f ms), juego %.1f/fot (%.3f ms) | "
	            "esperas sincronas del juego %.1f/fot, %.0f %% resueltas girando (%u us) | Kyty.Record se durmio %.1f/fot (gira %u us)\n",
	            f, (ng + na) / 1e6 / f, ng / 1e6 / f, cg / f, na / 1e6 / f, ca / f, wr / f, wrn / 1e6 / f, ws / f, wsn / 1e6 / f,
	            st / f, st > 0 ? 100.0 * sp / st : 0.0, SyncUs(), rs / f, GrabadorUs());
	std::fflush(stdout);
}

} // namespace RenderMt
