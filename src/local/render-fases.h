#pragma once
// (render-fases, 12-07) Reparto del reloj del HILO DE RENDER por fase del bucle (GuestGpu::ThreadRun), tiempo
// EXCLUSIVO (una fase anidada se resta de la que la contiene), y CPU real del hilo (QueryThreadCycleTime) frente al
// reloj, para separar "ni CPU ni ocioso" (expulsado del nucleo / bloqueo sin medir).
//
// Por que: log 20261207-103201-776: [pm4-ops] 13.7 ms/fot de reloj, solo 4.3 dentro de manejadores PM4; ~9.4 ms/fot
// sin repartir. Los 4 picos jugando (SLOW Frame 25.4/30.6/49.4/25.8) tienen cpu 23-29 e idle 0, y los cubos del
// SLOW Frame solo explican 1.5-4.7 ms; el de 49.4 tiene ~26 ms ni CPU ni ocioso.
//
// Lineas: "[render-fases] 5 s" con la media por fotograma; "[render-fases] SLOW" en cada fotograma del hilo de render
// de 25 ms o mas, con sus fases. Coste: 2 rdtsc por ambito, solo en el hilo de render. KYTY_RENDER_FASES=0 lo apaga.
#include "local/local-platform.h"
#include "local/pm4-ops.h"

#include <x86intrin.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace RenderFases {

enum Fase : uint32_t {
	Bucle = 0,     // resto del bucle (seleccion de cola, senales, contadores)
	Ocioso,        // esperas de trabajo (m_work_available)
	Pre,           // FlushDeferredProtection + E1Land
	ColaLock,      // tomar m_queue_mutex
	FlushDiferido, // FlushDeferred del planificador (envios aplazados)
	ComandoGuest,  // comandos del juego (command())
	ProcesoResto,  // GuestGpu::Process fuera de lo de abajo
	Pm4Parse,      // CommandProcessor::Process (incluye manejadores; se restan al imprimir con [pm4-ops])
	Envio,         // BufferFlush / FlushDeferrable / FlushAndWait (vkQueueSubmit y cierre de lista)
	FinEnvio,      // GpuResourceManager::EndSubmission
	AvanzaFot,     // AdvanceFrame + PromoteFinished
	N
};
inline const char* const g_nombre[N] = {"bucle", "ocioso", "pre(prot+e1)", "cola-lock", "flush-diferido", "comando-guest",
                                        "process-resto", "pm4-parse(sin manejadores)", "envio(submit)", "fin-envio",
                                        "avanza-fot"};

struct Estado {
	uint64_t c[N] {}; // ciclos exclusivos del fotograma actual
	uint64_t acc[N] {};
	uint64_t pila_hijos[16] {};
	uint32_t prof = 0;
	uint64_t fot_tsc = 0, fot_cpu = 0, pm4_prev = 0;
	uint64_t acc_wall = 0, acc_cpu = 0, acc_pm4 = 0, acc_fot = 0;
	uint64_t t5_tsc = 0;
	double   tsc_ms = 0.0;
	uint64_t cal_tsc = 0;
	std::chrono::steady_clock::time_point cal_t {};
};
inline thread_local Estado* t_e  = nullptr; // solo el hilo de render (Activar en ThreadRun)
inline int8_t               g_on = -1;

[[gnu::noinline]] inline bool Leer() {
	const char* v = std::getenv("KYTY_RENDER_FASES");
	g_on          = (v != nullptr && v[0] == '1') ? 1 : 0; // (medidas-off 12-07) apagado por defecto
	return g_on != 0;
}
inline void Activar() {
	if (!(g_on < 0 ? Leer() : g_on != 0)) return;
	t_e          = new Estado;
	t_e->cal_tsc = __rdtsc();
	t_e->cal_t   = std::chrono::steady_clock::now();
	std::printf("[render-fases] KYTY_RENDER_FASES=1: reparto del hilo de render por fase del bucle cada 5 s y en cada "
	            "fotograma de 25 ms o mas (=0 lo apaga)\n");
	std::fflush(stdout);
}

class Scope {
public:
	explicit Scope(Fase f): m_e(t_e), m_f(f) {
		if (m_e == nullptr || m_e->prof >= 16) {
			m_e = nullptr;
			return;
		}
		m_e->pila_hijos[m_e->prof++] = 0;
		m_t0                         = __rdtsc();
	}
	~Scope() {
		if (m_e == nullptr) return;
		const uint64_t d     = __rdtsc() - m_t0;
		const uint64_t hijos = m_e->pila_hijos[--m_e->prof];
		m_e->c[m_f] += d > hijos ? d - hijos : 0;
		if (m_e->prof > 0) m_e->pila_hijos[m_e->prof - 1] += d;
	}
	Scope(const Scope&)            = delete;
	Scope& operator=(const Scope&) = delete;

private:
	Estado*  m_e;
	Fase     m_f;
	uint64_t m_t0 = 0;
};

// Un tramo ya medido (sin ambito), p.ej. la toma del cerrojo de la cola.
inline void Sumar(Fase f, uint64_t ciclos) {
	Estado* e = t_e;
	if (e == nullptr) return;
	e->c[f] += ciclos;
	if (e->prof > 0) e->pila_hijos[e->prof - 1] += ciclos;
}

inline uint64_t Pm4Total() {
	if (Pm4Ops::t_e == nullptr) return 0;
	uint64_t t = 0;
	for (uint64_t v: Pm4Ops::t_e->ciclos) t += v;
	return t;
}

// En el flip del juego, en el hilo de render (bucle de ThreadRun).
inline void Fotograma(unsigned long long unix_ms) {
	Estado* e = t_e;
	if (e == nullptr) return;
	const uint64_t now = __rdtsc();
	const uint64_t cpu = LocalPlatform::CurrentThreadCycles();
	const uint64_t pm4 = Pm4Total();
	if (e->tsc_ms == 0.0) {
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - e->cal_t).count();
		if (ms > 1000.0) e->tsc_ms = static_cast<double>(now - e->cal_tsc) / ms;
	}
	if (e->fot_tsc != 0 && e->tsc_ms > 0.0) {
		const uint64_t wall = now - e->fot_tsc;
		const uint64_t dcpu = cpu > e->fot_cpu ? cpu - e->fot_cpu : 0;
		const uint64_t dpm4 = pm4 - e->pm4_prev;
		uint64_t       med  = 0;
		for (uint32_t i = 1; i < N; ++i) med += e->c[i];
		e->c[Bucle] += wall > med ? wall - med : 0; // lo no cubierto por ninguna fase
		const auto ms = [&](uint64_t c) { return static_cast<double>(c) / e->tsc_ms; };
		// la parte del parse que son manejadores ([pm4-ops]) fuera del parse
		const uint64_t parse = e->c[Pm4Parse] > dpm4 ? e->c[Pm4Parse] - dpm4 : 0;
		if (ms(wall) >= 25.0) {
			uint32_t idx[N];
			for (uint32_t i = 0; i < N; ++i) idx[i] = i;
			uint64_t v[N];
			for (uint32_t i = 0; i < N; ++i) v[i] = i == Pm4Parse ? parse : e->c[i];
			std::sort(idx, idx + N, [&](uint32_t a, uint32_t b) { return v[a] > v[b]; });
			const double sin_cpu = std::max(0.0, ms(wall) - ms(dcpu) - ms(e->c[Ocioso]));
			std::printf("[render-fases] SLOW %.1f ms (unix_ms %llu): CPU del hilo %.1f, ocioso %.1f, NI CPU NI OCIOSO %.1f "
			            "(expulsado/bloqueo sin medir) | manejadores PM4 %.1f |",
			            ms(wall), unix_ms, ms(dcpu), ms(e->c[Ocioso]), sin_cpu, ms(dpm4));
			for (uint32_t k = 0; k < 6 && v[idx[k]] != 0; ++k) std::printf(" %s %.1f", g_nombre[idx[k]], ms(v[idx[k]]));
			std::printf("\n");
			std::fflush(stdout);
		}
		for (uint32_t i = 0; i < N; ++i) e->acc[i] += i == Pm4Parse ? parse : e->c[i];
		e->acc_wall += wall, e->acc_cpu += dcpu, e->acc_pm4 += dpm4, e->acc_fot++;
		if (e->t5_tsc == 0) e->t5_tsc = now;
		if (ms(now - e->t5_tsc) >= 5000.0 && e->acc_fot != 0) {
			const double f = static_cast<double>(e->acc_fot);
			std::printf("[render-fases] 5 s, %llu fot, ms/fot: reloj %.2f, CPU del hilo %.2f, ni CPU ni ocioso %.2f, "
			            "manejadores PM4 %.2f |",
			            static_cast<unsigned long long>(e->acc_fot), ms(e->acc_wall) / f, ms(e->acc_cpu) / f,
			            std::max(0.0, ms(e->acc_wall) - ms(e->acc_cpu) - ms(e->acc[Ocioso])) / f, ms(e->acc_pm4) / f);
			for (uint32_t i = 0; i < N; ++i) std::printf(" %s %.2f", g_nombre[i], ms(e->acc[i]) / f);
			std::printf("\n");
			std::fflush(stdout);
			for (auto& x: e->acc) x = 0;
			e->acc_wall = e->acc_cpu = e->acc_pm4 = e->acc_fot = 0;
			e->t5_tsc                                          = now;
		}
	}
	for (auto& x: e->c) x = 0;
	e->fot_tsc = now, e->fot_cpu = cpu, e->pm4_prev = pm4;
}

} // namespace RenderFases
