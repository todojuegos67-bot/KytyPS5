#pragma once
// (cpu-pequena, 12-01) KYTY_CPU_PEQUENA_AB: en CPUs de 12 hilos o menos (las simuladas con KYTY_SIM_CPUS cuentan), los
// hilos de shaders de fondo (prefetch, warmup, compilaciones de pipelines: MakeShaderWorkerThread) pasan a prioridad
// minima (LOWEST, antes BELOW_NORMAL) y se quedan fuera del nucleo fisico del hilo de render (sus dos hilos SMT).
// Motivo (codigo): MakeShaderWorkerThread pone a cada worker TODAS las CPU (SetThreadSelectedCpuSets), por encima del
// reparto por defecto de NUCLEO, asi que hasta 12 prefetch + 2 follow + 12 warmup + los de pipelines comparten nucleo
// con el render. Log 5600X 20261130-024829: "Shader warmup: 12 threads of 12 CPUs", "Shader prefetch ... on 12 threads",
// el spin gate vio 0.0 de 12 CPU ociosas en los tramos de 45-55 fps.
// Valor: 1 encendido, 0 apagado (por defecto apagado hasta medirlo). Dentro de una ventana de KYTY_CONVAR_AB
// ("KYTY_CPU_PEQUENA_AB=1") se enciende solo en esa ventana: A/B en el mismo sitio.
// Linea "[cpu-hilos]" cada 5 s siempre (cualquier CPU): ms de CPU por segundo del render, de los hilos de shaders de
// fondo y del resto del proceso (hilo del juego, sus jobs, GPU, subidas, driver), y la ocupacion de la maquina.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/ab-interruptores.h"
#include "local/cpu5-hibrido.h"
#include "local/espera-giro.h" // (aparcar1: esperas de cerrojo aparcadas / dormidas por segundo)
#include "local/local-platform.h"
#include "local/vp-render.h"

namespace CpuPequena {

[[nodiscard]] inline int EnvValue() {
	static const int v = [] {
		const char* e = std::getenv("KYTY_CPU_PEQUENA_AB");
		return e != nullptr && e[0] == '1' ? 1 : 0;
	}();
	return v;
}

// Hilo de render, en cada flip.
inline void OnFlip() {
	using Clock = std::chrono::steady_clock;
	static bool              init = false;
	static Clock::time_point last, check;
	static double            prev_render = 0.0, prev_bg = 0.0, prev_proc = 0.0;
	static int               applied = -1;
	static std::atomic<int>* ab      = nullptr;
	const auto               now     = Clock::now();
	const auto&              t       = Cpu5::Get();
	const bool               pequena = t.hilos > 0 && t.hilos <= 12;
	if (!init) {
		init        = true;
		last        = now;
		check       = now;
		prev_render = LocalPlatform::CurrentThreadCpuMs();
		prev_bg     = LocalPlatform::BackgroundThreadsCpuMs(nullptr);
		prev_proc   = LocalPlatform::ProcessCpuMs();
		std::printf("[cpu-pequena] KYTY_CPU_PEQUENA_AB=%d; %d hilos: %s\n", EnvValue(), t.hilos,
		            pequena ? "se aplica (12 hilos o menos)" : "no se aplica (mas de 12 hilos)");
		std::fflush(stdout);
	}
	// Cada 0,5 s: el estado (variable o ventana A/B) y, si cambia, aplicarlo a los hilos de fondo.
	if (now - check >= std::chrono::milliseconds(500)) {
		check = now;
		if (ab == nullptr && AbInterruptores::g_ready.load(std::memory_order_acquire)) ab = AbInterruptores::Slot("KYTY_CPU_PEQUENA_AB");
		const bool in_ab = ab != nullptr && ab != &AbInterruptores::g_zero;
		const int  want  = pequena && (in_ab ? ab->load(std::memory_order_relaxed) != 0 : EnvValue() != 0) ? 1 : 0;
		if (want != applied) {
			const int      ideal = VpRender::g_ideal_cpu.load(std::memory_order_relaxed);
			const int      cpu   = ideal >= 0 ? ideal : static_cast<int>(LocalPlatform::CurrentCpu());
			const uint64_t core  = cpu >= 0 && cpu < 64 ? LocalPlatform::CoreMaskOfCpu(static_cast<uint32_t>(cpu)) : 0;
			LocalPlatform::BackgroundThreadsMode(want != 0, core);
			if (applied != -1 || want != 0) {
				std::printf("[cpu-pequena] %s: hilos de shaders de fondo %s (nucleo del render 0x%llx)%s\n", want ? "ON" : "off",
				            want ? "a prioridad minima y fuera del nucleo del render" : "como antes (debajo de normal, todas las CPU)",
				            static_cast<unsigned long long>(core), in_ab ? " [ventana convar-ab]" : "");
				std::fflush(stdout);
			}
			applied = want;
		}
	}
	if (now - last < std::chrono::seconds(5)) return;
	const double secs   = std::chrono::duration<double>(now - last).count();
	int          live   = 0;
	const double render = LocalPlatform::CurrentThreadCpuMs(), bg = LocalPlatform::BackgroundThreadsCpuMs(&live),
	             proc   = LocalPlatform::ProcessCpuMs();
	const double r = (render - prev_render) / secs, b = (bg - prev_bg) / secs, p = (proc - prev_proc) / secs;
	const int    h = t.hilos > 0 ? t.hilos : 1;
	// (aparcar1) Esperas de cerrojo que pasaron del giro: aparcadas (despiertan al soltarse) y dormidas (Sleep(1) entero).
	static uint64_t prev_ap = 0, prev_dor = 0;
	const uint64_t  ap = EsperaGiro::g_aparcadas.load(std::memory_order_relaxed), dor = EsperaGiro::g_dormidas.load(std::memory_order_relaxed);
	std::printf("[cpu-hilos] %.1f s, ms de CPU por segundo: render %.0f, shaders de fondo %.0f (%d hilos vivos), juego y resto "
	            "%.0f; proceso %.0f = %.1f de %d hilos (%.0f %%); cpu-pequena %s; cerrojos: aparcadas %.0f/s, dormidas 1 ms %.0f/s\n",
	            secs, r, b, live, p - r - b > 0.0 ? p - r - b : 0.0, p, p / 1000.0, h, p / 10.0 / h, applied == 1 ? "ON" : "off",
	            static_cast<double>(ap - prev_ap) / secs, static_cast<double>(dor - prev_dor) / secs);
	prev_ap = ap, prev_dor = dor;
	std::fflush(stdout);
	prev_render = render, prev_bg = bg, prev_proc = proc, last = now;
}

} // namespace CpuPequena
