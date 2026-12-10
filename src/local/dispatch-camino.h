#pragma once
// (dispatch-camino) Diagnostico (siempre, solo el ejecutor principal, sin relojes): por que camino va cada dispatch de
// compute (RenderExecutor::DispatchDirect) y, si la tabla lo rechaza, con que motivo (m_dispatch_declined). Linea
// [dispatch-camino] cada 5 s: tabla/s, normal/s y los 8 motivos de rechazo mas frecuentes. Para decidir con datos que
// quitar del camino normal (~0.9 us "resto" por dispatch en [render-nativo]).
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "native/rn/rn-fases.h"
#include "local/bloques-chk-epoch.h"

namespace DispatchCamino {

constexpr int kN = 32;
struct Motivo {
	const char* que = nullptr;
	uint64_t    n   = 0;
};
inline Motivo   g_m[kN];
inline uint64_t g_escritos = 0, g_escritos_colision = 0, g_escritos_nuevo = 0; // (memo-escritos)
inline uint64_t g_held_gpu_hit = 0, g_held_gpu_miss = 0; // (held-gpu)
inline uint64_t g_tabla = 0, g_normal = 0, g_sin_motivo = 0, g_ultimo_ms = 0;

// (dispatch-camino v2) Fases de TODOS los dispatches del ejecutor principal, 1 de cada 32 (RnFases, hueco 31, que los
// pases capturados de render-nativo no usan): donde se van los us de cada dispatch por la tabla.
constexpr uint32_t kHueco = RnFases::MaxPases; // (t_pase = hueco + 1 -> indice MaxPases - 1)
inline uint32_t    g_contador = 0;
struct Muestra {
	bool activa = false;
	Muestra() {
		if (RnFases::t_pase != 0 || (++g_contador & 31u) != 0) return;
		activa = true;
		RnFases::Empezar(kHueco, __rdtsc());
	}
	~Muestra() {
		if (!activa) return;
		RnFases::Marca(RnFases::Resto); // (tras la ultima marca: emitir/fin de la tabla o el camino normal)
		RnFases::g_n[kHueco - 1u].fetch_add(1, std::memory_order_relaxed);
		if (RnFases::t_tabla) RnFases::g_tabla[kHueco - 1u].fetch_add(1, std::memory_order_relaxed);
		RnFases::t_pase = 0;
	}
	Muestra(const Muestra&)            = delete;
	Muestra& operator=(const Muestra&) = delete;
};

inline void InformeFases() {
	static double tsc_us = [] {
		const auto     t0 = std::chrono::steady_clock::now();
		const uint64_t c0 = __rdtsc();
		while (std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(10)) {}
		return static_cast<double>(__rdtsc() - c0) / 10000.0;
	}();
	const uint32_t h = kHueco - 1u;
	const uint64_t n = RnFases::g_n[h].exchange(0), t = RnFases::g_tabla[h].exchange(0);
	if (n == 0) return;
	double total = 0;
	std::printf("[dispatch-fases] muestra 1/32: %llu dispatches (%.0f%% tabla), us/dispatch:", static_cast<unsigned long long>(n),
	            100.0 * static_cast<double>(t) / static_cast<double>(n));
	for (uint32_t f = RnFases::Prologo; f < RnFases::Fases; ++f) {
		const double us = static_cast<double>(RnFases::g_ciclos[h][f].exchange(0)) / tsc_us / static_cast<double>(n);
		total += us;
		std::printf(" %s %.3f", RnFases::Nombres[f], us);
	}
	std::printf(" | total %.3f\n", total);
}

inline void Informe() {
	// (12-10) El reloj solo 1 de cada 256 llamadas: antes steady_clock::now() (QPC) en cada dispatch, ~1.500/fot en el
	// hilo de render (parte de "resto" en [dispatch-fases]). La linea sigue saliendo cada ~5 s (127.000 dispatches/s).
	static uint32_t llamadas = 0;
	if ((++llamadas & 255u) != 0) return;
	const uint64_t ahora = static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
	if (g_ultimo_ms == 0) g_ultimo_ms = ahora;
	if (ahora - g_ultimo_ms < 5000) return;
	const double s = static_cast<double>(ahora - g_ultimo_ms) / 1000.0;
	g_ultimo_ms    = ahora;
	Motivo orden[kN];
	std::memcpy(orden, g_m, sizeof(orden));
	for (int i = 0; i < kN; ++i)
		for (int j = i + 1; j < kN; ++j)
			if (orden[j].n > orden[i].n) std::swap(orden[i], orden[j]);
	std::printf("[dispatch-camino] %.1f s: tabla %.0f/s, camino normal %.0f/s (sin motivo %.0f/s) | rechazos de la tabla:", s,
	            static_cast<double>(g_tabla) / s, static_cast<double>(g_normal) / s, static_cast<double>(g_sin_motivo) / s);
	for (int i = 0; i < 8 && orden[i].n != 0; ++i)
		std::printf(" '%s'=%.0f/s", orden[i].que, static_cast<double>(orden[i].n) / s);
	std::printf("\n");
	InformeFases();
	std::printf("[memo-escritos] V# escritos %.0f/s: prueba de otras palabras pisada %.0f/s, hueco vacio %.0f/s (tabla 1024)\n",
	            static_cast<double>(g_escritos) / s, static_cast<double>(g_escritos_colision) / s,
	            static_cast<double>(g_escritos_nuevo) / s);
	std::printf("[held-gpu] copias del anillo compartidas: consulta GPU del tracker evitada %.0f/s, hecha %.0f/s\n",
	            static_cast<double>(g_held_gpu_hit) / s, static_cast<double>(g_held_gpu_miss) / s);
	g_held_gpu_hit = g_held_gpu_miss = 0;
	g_escritos = g_escritos_colision = g_escritos_nuevo = 0;
	std::fflush(stdout);
	for (auto& m: g_m) m.n = 0;
	g_tabla = g_normal = g_sin_motivo = 0;
}

inline void Tabla() {
	++g_tabla;
	Informe();
}
inline void Normal(const char* motivo) {
	++g_normal;
	Informe();
	if (motivo == nullptr) {
		++g_sin_motivo;
		return;
	}
	for (auto& m: g_m) {
		if (m.que == motivo || m.que == nullptr) {
			m.que = motivo;
			++m.n;
			return;
		}
	}
}

} // namespace DispatchCamino
