#pragma once
// (velo, 12-14) Medida por fases del trabajo en serie de KYTY_CORTE_PAR (modo 4), para quitar lo que aun retrasa al render:
//   - pasada de estado (Speculation::StatePass, en un trabajador, UNA a la vez): ms por fotograma, DCB, trozos y lo que cuesta
//     preparar cada trozo (CommandProcessor de inicio + CopyStateFrom); empuje -> inicio de su pasada (cola de pasadas);
//   - traduccion normal del render en la region: trozos con fin conocido (segmentos del render) frente a COLA ENTERA (la
//     pasada no habia cortado aun: el render traduce el resto de la DCB y lo de los trabajadores se pierde);
//   - estados de inicio reutilizados (pool) frente a nuevos.
// Solo atomicos relajados; no cambia nada de la traduccion ni de la re-validacion.
#include <atomic>
#include <cstdint>
#include <cstdio>

namespace Velo {

inline std::atomic<uint64_t> g_pass_ns {0}, g_pass_dcb {0}, g_pass_chunks {0}, g_pass_prep_ns {0}, g_push_pass_ns {0},
    g_norm_end_ns {0}, g_norm_end_n {0}, g_norm_tail_ns {0}, g_norm_tail_n {0}, g_pool_hit {0}, g_pool_new {0};

inline void Report(double frames) {
	const auto t = [](std::atomic<uint64_t>& a) { return static_cast<double>(a.exchange(0, std::memory_order_relaxed)); };
	const double pn = t(g_pass_ns), pd = t(g_pass_dcb), pc = t(g_pass_chunks), pp = t(g_pass_prep_ns), pq = t(g_push_pass_ns),
	             ne = t(g_norm_end_ns), nen = t(g_norm_end_n), nt = t(g_norm_tail_ns), ntn = t(g_norm_tail_n), ph = t(g_pool_hit),
	             pw = t(g_pool_new);
	std::printf("[velo] por fotograma: pasada de estado %.2f ms (%.1f DCB, %.1f trozos, preparar trozos %.3f ms; empuje->pasada "
	            "%.2f ms de media por DCB) | render, traduccion normal: segmentos del render %.2f ms (%.1f) / COLA ENTERA sin "
	            "cortar %.2f ms (%.1f) | estados de inicio reutilizados %.1f, nuevos %.1f\n",
	            pn / frames / 1e6, pd / frames, pc / frames, pp / frames / 1e6, pd != 0 ? pq / pd / 1e6 : 0.0,
	            ne / frames / 1e6, nen / frames, nt / frames / 1e6, ntn / frames, ph / frames, pw / frames);
}

} // namespace Velo
