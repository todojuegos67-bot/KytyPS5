#pragma once
// (nucleo) KYTY_NUCLEO (encendido por defecto desde nucleo2, =0 lo apaga): el nucleo fisico del hilo de render (sus dos hilos SMT) queda para el
// solo. Los demas hilos del proceso (los del juego, la grabacion Vulkan, las subidas, ...) siguen el conjunto de CPU por
// defecto del proceso (SetProcessDefaultCpuSets), que pasa a ser las CPU del juego (KYTY_GAME_CPUS: el CCD con V-Cache)
// SIN ese nucleo; el render lleva su propio conjunto (todas las CPU del juego: si algo lo expulsa puede irse a otra,
// no es afinidad dura) y su CPU ideal (vp-render, KYTY_RENDER_IDEAL) dentro de su nucleo.
// Por que: el proceso va en 8 nucleos / 16 hilos (X3D: solo el CCD con V-Cache). Cuando el hermano SMT del render
// trabaja, los dos hilos se reparten las unidades, la L1/L2 y la TLB del nucleo; el render (latencia de memoria) corre
// mas lento justo cuando el fotograma depende de el. Nada cambia en lo que se traduce ni en lo que se dibuja.
// KYTY_NUCLEO_ALTERNA=1: 10 s encendido / 10 s apagado, cada cambio apuntado ("[nucleo] ALTERNA: ..."), para comparar
// las lineas [fps] en el mismo sitio. Linea [nucleo] cada ~1 s (solo con KYTY_NUCLEO): ocupacion de las dos CPU del
// nucleo del render y media / maxima del resto de CPU del juego; en que CPU estaba el render en los flips.
// Con KYTY_RENDER_CPUS (afinidad dura del render dada a mano) no hace nada.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/local-platform.h"
#include "local/vp-render.h"

namespace Nucleo {

// (nucleo2) Encendido por defecto (probado por el usuario 30/11: 17.4 -> 16.9 ms de media y 15 -> 5 fotogramas de mas de
// 25 ms en el mismo sitio); KYTY_NUCLEO=0 lo apaga. Solo con 12 hilos o mas en las CPU del juego (6 nucleos / 12 hilos):
// con menos, quitarle un nucleo al resto del juego puede costar mas de lo que gana el render.
[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_NUCLEO");
		const bool  is = !(v != nullptr && v[0] == '0');
		const char* a  = std::getenv("KYTY_NUCLEO_ALTERNA");
		std::printf("[nucleo] KYTY_NUCLEO=%d (%s)%s\n", is ? 1 : 0,
		            is ? "encendido por defecto: el nucleo del render solo para el (con 12 hilos o mas)" : "apagado",
		            is && a != nullptr && a[0] == '1' ? ", KYTY_NUCLEO_ALTERNA=1: 10 s encendido / 10 s apagado" : "");
		std::fflush(stdout);
		return is;
	}();
	return on;
}
// La linea de cada segundo solo cuando se pide (KYTY_NUCLEO=1 a mano o KYTY_NUCLEO_ALTERNA=1).
[[nodiscard]] inline bool Verbose() {
	static const bool v = [] {
		const char* n = std::getenv("KYTY_NUCLEO");
		const char* a = std::getenv("KYTY_NUCLEO_ALTERNA");
		return (n != nullptr && n[0] == '1') || (a != nullptr && a[0] == '1');
	}();
	return v;
}

struct State {
	bool     ready    = false, usable = false, game_list = false, applied = false;
	int      render   = -1;
	uint64_t base     = 0, core = 0;
	uint64_t idle[64] {};
	std::chrono::steady_clock::time_point second {}, start {};
	uint32_t flips = 0, in_core = 0;
};
inline State g_state; // (hilo de render solo)
// (prefetch-juego) El nucleo del render (s.core) publicado para otros hilos (0: aun no se sabe o no se usa).
inline std::atomic<uint64_t> g_core_pub {0};

[[nodiscard]] inline int CountOf(uint64_t m) {
	int n = 0;
	for (; m != 0; m &= m - 1) ++n;
	return n;
}

// Pone o quita el reparto. Hilo de render.
inline void Apply(State& s, bool on) {
	bool ok_default = false, ok_thread = false;
	if (on) {
		ok_default = LocalPlatform::SetProcessDefaultCpus(s.base & ~s.core);
		ok_thread  = LocalPlatform::SetCurrentThreadCpus(s.base);
	} else {
		ok_default = LocalPlatform::SetProcessDefaultCpus(s.game_list ? s.base : 0);
		ok_thread  = LocalPlatform::SetCurrentThreadCpus(0);
	}
	s.applied = on;
	const auto secs = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - s.start).count();
	std::printf("[nucleo] ALTERNA: %s (segundo %lld): resto del proceso en 0x%llx, render en 0x%llx (CPU ideal %d, su "
	            "nucleo 0x%llx)%s\n",
	            on ? "ENCENDIDO" : "APAGADO", static_cast<long long>(secs),
	            static_cast<unsigned long long>(on ? s.base & ~s.core : s.base), static_cast<unsigned long long>(s.base),
	            s.render, static_cast<unsigned long long>(s.core),
	            ok_default && ok_thread ? "" : " (FALLO al poner los conjuntos de CPU)");
	std::fflush(stdout);
}

// Cada flip, hilo de render (LiveControl::Flip). Apagado: una carga.
inline void OnFlip() {
	if (!On()) return;
	auto&      s   = g_state;
	const auto now = std::chrono::steady_clock::now();
	if (!s.ready) {
		s.ready  = true;
		s.start  = now;
		s.second = now;
		if (const char* pin = std::getenv("KYTY_RENDER_CPUS"); pin != nullptr && *pin != '\0') {
			std::printf("[nucleo] KYTY_RENDER_CPUS=%s dado: no hago nada\n", pin);
			std::fflush(stdout);
			return;
		}
		const int ideal = VpRender::g_ideal_cpu.load(std::memory_order_relaxed);
		s.render        = ideal >= 0 ? ideal : static_cast<int>(LocalPlatform::CurrentCpu());
		s.core          = s.render >= 0 && s.render < 64 ? LocalPlatform::CoreMaskOfCpu(static_cast<uint32_t>(s.render)) : 0;
		const uint64_t process = LocalPlatform::ProcessAffinityCpuMask();
		const char*    list    = std::getenv("KYTY_GAME_CPUS");
		s.game_list            = list != nullptr && *list != '\0' && (LocalPlatform::CpuListToMask(list) & process) != 0;
		s.base                 = s.game_list ? LocalPlatform::CpuListToMask(list) & process : process;
		s.usable = s.core != 0 && (s.base & s.core) == s.core && CountOf(s.base) >= 12;
		std::printf("[nucleo] render en CPU %d, su nucleo 0x%llx, CPU del juego 0x%llx (%s): %s\n", s.render,
		            static_cast<unsigned long long>(s.core), static_cast<unsigned long long>(s.base),
		            s.game_list ? "KYTY_GAME_CPUS" : "afinidad del proceso",
		            s.usable ? "en marcha" : "no se usa (nucleo desconocido o menos de 12 hilos): no hago nada");
		std::fflush(stdout);
		if (s.usable) g_core_pub.store(s.core, std::memory_order_relaxed);
		(void)LocalPlatform::CpuIdleTimes(s.idle, 64);
	}
	if (!s.usable) return;
	static const bool alterna = [] {
		const char* a = std::getenv("KYTY_NUCLEO_ALTERNA");
		return a != nullptr && a[0] == '1';
	}();
	bool want = true;
	if (alterna) {
		const auto secs = std::chrono::duration_cast<std::chrono::seconds>(now - s.start).count();
		want            = ((secs / 10) % 2) == 0;
	}
	if (want != s.applied) Apply(s, want);
	if (!Verbose()) return;
	++s.flips;
	if (((s.core >> LocalPlatform::CurrentCpu()) & 1u) != 0) ++s.in_core;
	// Una vez por segundo: la ocupacion de las CPU (1 - tiempo ocioso / pared).
	const double wall_100ns = std::chrono::duration<double>(now - s.second).count() * 1e7;
	if (wall_100ns < 1e7) return;
	uint64_t idle[64] {};
	if (LocalPlatform::CpuIdleTimes(idle, 64)) {
		int    a = -1, b = -1;
		double busy_a = 0, busy_b = 0, sum = 0, top = 0;
		int    others = 0;
		for (int cpu = 0; cpu < 64; ++cpu) {
			if (((s.base >> cpu) & 1u) == 0) continue;
			double busy = 1.0 - static_cast<double>(idle[cpu] - s.idle[cpu]) / wall_100ns;
			busy        = busy < 0 ? 0 : busy > 1 ? 1 : busy;
			if (((s.core >> cpu) & 1u) != 0) {
				if (a < 0) a = cpu, busy_a = busy;
				else b = cpu, busy_b = busy;
			} else {
				sum += busy, ++others;
				if (busy > top) top = busy;
			}
		}
		std::printf("[nucleo] 1 s %s: nucleo del render CPU %d %.0f %% / CPU %d %.0f %% ocupadas | resto de CPU del juego "
		            "(%d) media %.0f %% max %.0f %% | render en su nucleo en %u de %u flips\n",
		            s.applied ? "ENCENDIDO" : "APAGADO", a, busy_a * 100, b, busy_b * 100, others,
		            others > 0 ? sum * 100 / others : 0.0, top * 100, s.in_core, s.flips);
		std::fflush(stdout);
		for (int cpu = 0; cpu < 64; ++cpu) s.idle[cpu] = idle[cpu];
	}
	s.second  = now;
	s.flips   = 0;
	s.in_core = 0;
}

} // namespace Nucleo
