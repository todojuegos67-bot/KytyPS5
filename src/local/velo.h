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
#include <cstdlib>

namespace Velo {

inline std::atomic<uint64_t> g_pass_ns {0}, g_pass_dcb {0}, g_pass_chunks {0}, g_pass_prep_ns {0}, g_push_pass_ns {0},
    g_norm_end_ns {0}, g_norm_end_n {0}, g_norm_tail_ns {0}, g_norm_tail_n {0}, g_pool_hit {0}, g_pool_new {0},
    g_cut0_ns {0}, g_cut0_n {0}; // (adelanta) empuje -> primer trozo cortado por la pasada

// (velo2) Pasada de estado en un trabajador dedicado (el 0): la pasada de la DCB N+1 ya no espera a que un trabajador
// termine su trozo (retraso de inicio 4.2 ms en el log 20261214-043608-963: la pasada iba detras de las traducciones).
// Solo con KYTY_CORTE_PAR y 3+ hilos (quedan 2+ para traducir). KYTY_VELO_PASE=0 lo quita (como antes).
inline std::atomic<int> g_dedicada {0};
[[nodiscard]] inline bool PaseDedicada(uint32_t threads) {
	// (adelanta, 12-14) Tambien en el modo 4 solo (KYTY_PAR_RENDER=N sin KYTY_CORTE_PAR): log 20261214-055251-490, retraso
	// de inicio 1.13-1.37 ms por DCB con la pasada compitiendo con las traducciones por los 6 hilos.
	const char* v  = std::getenv("KYTY_VELO_PASE");
	const bool  on = threads >= 3 && !(v != nullptr && v[0] == '0');
	g_dedicada.store(on ? 1 : 0, std::memory_order_relaxed);
	std::printf("[velo] pasada de estado en trabajador dedicado: %s (%u hilos)\n", on ? "SI" : "no", threads);
	std::fflush(stdout);
	return on;
}
// (velo2) DCB graficas de la cola 0 NO empujadas (van al render enteras), por su mayor segmento seguro: <16, 16-31,
// 32-63 draws, ninguno seguro; y su trabajo total. Para decidir KYTY_CORTE_PAR2_MIN con datos.
inline std::atomic<uint64_t> g_cr_lock_ns {0}, g_cr_drop_ns {0}, g_cr_drop_n {0}; // (velo2, CommitReady)
inline std::atomic<uint64_t> g_np_lt16 {0}, g_np_16 {0}, g_np_32 {0}, g_np_unsafe {0}, g_np_work {0};
inline void NoteNotPushed(uint32_t max_safe, bool any_safe, uint32_t work) {
	(!any_safe ? g_np_unsafe : max_safe < 16 ? g_np_lt16 : max_safe < 32 ? g_np_16 : g_np_32).fetch_add(1, std::memory_order_relaxed);
	g_np_work.fetch_add(work, std::memory_order_relaxed);
}

inline void Report(double frames) {
	const auto t = [](std::atomic<uint64_t>& a) { return static_cast<double>(a.exchange(0, std::memory_order_relaxed)); };
	const double pn = t(g_pass_ns), pd = t(g_pass_dcb), pc = t(g_pass_chunks), pp = t(g_pass_prep_ns), pq = t(g_push_pass_ns),
	             ne = t(g_norm_end_ns), nen = t(g_norm_end_n), nt = t(g_norm_tail_ns), ntn = t(g_norm_tail_n), ph = t(g_pool_hit),
	             pw = t(g_pool_new), c0 = t(g_cut0_ns), c0n = t(g_cut0_n);
	std::printf("[velo] por fotograma: pasada de estado %.2f ms (%.1f DCB, %.1f trozos, preparar trozos %.3f ms; empuje->pasada "
	            "%.2f ms de media por DCB) | render, traduccion normal: segmentos del render %.2f ms (%.1f) / COLA ENTERA sin "
	            "cortar %.2f ms (%.1f) | estados de inicio reutilizados %.1f, nuevos %.1f\n",
	            pn / frames / 1e6, pd / frames, pc / frames, pp / frames / 1e6, pd != 0 ? pq / pd / 1e6 : 0.0,
	            ne / frames / 1e6, nen / frames, nt / frames / 1e6, ntn / frames, ph / frames, pw / frames);
	std::printf("[adelanta] empuje->primer trozo cortado %.3f ms de media (%.1f DCB/fot); COLA ENTERA al render %.2f/fot "
	            "(%.2f ms) [antes, log 20261214-055251-490: 1.04/fot, retraso de inicio 1.13-1.37 ms, esperas al primer "
	            "trozo 1.00 ms/fot]\n",
	            c0n != 0 ? c0 / c0n / 1e6 : 0.0, c0n / frames, ntn / frames, nt / frames / 1e6);
}

} // namespace Velo
