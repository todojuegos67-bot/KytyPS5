#pragma once
// (dispatch-camino) Diagnostico (siempre, solo el ejecutor principal, sin relojes): por que camino va cada dispatch de
// compute (RenderExecutor::DispatchDirect) y, si la tabla lo rechaza, con que motivo (m_dispatch_declined). Linea
// [dispatch-camino] cada 5 s: tabla/s, normal/s y los 8 motivos de rechazo mas frecuentes. Para decidir con datos que
// quitar del camino normal (~0.9 us "resto" por dispatch en [render-nativo]).
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace DispatchCamino {

constexpr int kN = 32;
struct Motivo {
	const char* que = nullptr;
	uint64_t    n   = 0;
};
inline Motivo   g_m[kN];
inline uint64_t g_tabla = 0, g_normal = 0, g_sin_motivo = 0, g_ultimo_ms = 0;

inline void Informe() {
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
