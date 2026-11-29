#pragma once
// (backoff-ab, 11-29) KYTY_BACKOFF_AB=2 (con KYTY_TECHO=1; apagado por defecto): A/B cada ventana de 5 s de [techo] de la
// espera de los BPE JobWorkerThread del juego. Ghidra: FUN_00820db0 crea el planificador de jobs (_DAT_02ee6550) con
// FUN_00833830, que hace un JobWorkerThread por bit de la mascara param_2[8] (uStack_30): 0xff (8) si FUN_00846940
// (sceKernelGetOperationMode NH6xARDOVv8 == 2/1) y si no 0x1fff = 13 workers; el emulador devuelve modo 2 submodo 0
// (libKernel.cpp KernelGetOperationMode): 13 workers, cada uno con un bit de afinidad, prioridad 700. Su espera de
// trabajo FUN_0083b640 recorre las colas y lee el TSC (eboot+0x83b707, sustituido por SpinBackoff de
// demonsSoulsIdle.cpp: duerme kyty_local_spin_backoff_us, 50 por defecto) hasta bloquearse tras DAT_02ee6538*2 de ocio.
// Con 8 CPUs (KYTY_SIM_CPUS=8, log 20261129-203947-818: 0.8-2.7 de 8 CPUs libres, render 1.6-2.6x mas lento por parte
// y 6.5 migraciones/fot) 13 workers despertando cada ~50 us compiten con el render y su hermano SMT.
//   A = el valor en uso (KYTY_SPIN_BACKOFF_US; 50, o 200 por defecto con 16 CPUs o menos desde 11-29); B =
//   KYTY_BACKOFF_B_US (por defecto 200 frente a 50, 400 frente a 200).
// Linea [backoff-ab]: render ocupado, % >17 / >25 ms, despertares de los workers por segundo y delta B-A interpolado.
// Regla: si B sube los >25 ms se descarta aunque baje la media.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/techo.h"

extern "C" {
extern volatile std::atomic<uint32_t> kyty_local_spin_backoff_us;
extern volatile std::atomic<uint64_t> kyty_local_spin_backoff_calls; // (demonsSoulsIdle.cpp SpinBackoff)
}

namespace BackoffAb {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_BACKOFF_AB");
		int         m = v != nullptr && v[0] == '2' ? 2 : 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[backoff-ab] KYTY_BACKOFF_AB=2 sin KYTY_TECHO=1: apagado\n");
			m = 0;
		}
		if (m != 0) std::printf("[backoff-ab] KYTY_BACKOFF_AB=2: A/B cada 5 s de la espera de los JobWorker del juego\n");
		std::fflush(stdout);
		return m;
	}();
	return mode;
}
[[nodiscard]] inline uint32_t B() {
	static const uint32_t b = [] {
		const char* v = std::getenv("KYTY_BACKOFF_B_US");
		// (Default: 200 against A = 50 on 17+ CPUs; 400 against A = 200, the default on 16 CPUs or fewer.)
		const long a = static_cast<long>(kyty_local_spin_backoff_us.load(std::memory_order_relaxed));
		const long d = a >= 200 ? 2 * a : 200;
		const long n = v != nullptr ? std::strtol(v, nullptr, 10) : d;
		return static_cast<uint32_t>(n >= 0 && n <= 5000 ? n : d);
	}();
	return b;
}

inline std::atomic<uint32_t> g_frames {0}, g_over17 {0}, g_over25 {0};
inline std::atomic<bool>     g_ab_on {false};

// Hilo de render, cada fotograma.
inline void NoteFrame(double ms) {
	if (Mode() != 2) return;
	g_frames.fetch_add(1, std::memory_order_relaxed);
	if (ms > 17.0) g_over17.fetch_add(1, std::memory_order_relaxed);
	if (ms > 25.0) g_over25.fetch_add(1, std::memory_order_relaxed);
}

// Ventana de 5 s de [techo].
inline void Window(double busy_ms, double fps, double frames, double wall_ms, bool keep) {
	if (Mode() != 2 || frames <= 0) return;
	static const uint32_t a = kyty_local_spin_backoff_us.load(std::memory_order_relaxed);
	static uint64_t       last_calls = 0;
	const uint64_t        calls      = kyty_local_spin_backoff_calls.load(std::memory_order_relaxed);
	const double          wakes      = wall_ms > 0 ? static_cast<double>(calls - last_calls) * 1000.0 / wall_ms : 0;
	last_calls                       = calls;
	const double f = static_cast<double>(g_frames.exchange(0, std::memory_order_relaxed));
	const double p17 = f > 0 ? 100.0 * static_cast<double>(g_over17.exchange(0, std::memory_order_relaxed)) / f : 0;
	const double p25 = f > 0 ? 100.0 * static_cast<double>(g_over25.exchange(0, std::memory_order_relaxed)) / f : 0;
	const bool   was = g_ab_on.load(std::memory_order_relaxed);
	struct W { bool b; double v[4]; };
	static W      w[4096];
	static size_t k = 0;
	if (keep && k < 4096) w[k++] = {was, {busy_ms, p17, p25, wakes}};
	double delta[4] {}, ca = 0, cb = 0;
	for (int j = 0; j < 4; ++j) {
		double sum[2] {}, c[2] {};
		for (size_t i = 1; i + 1 < k; ++i)
			if (w[i - 1].b != w[i].b && w[i + 1].b != w[i].b) {
				const double d = w[i].v[j] - 0.5 * (w[i - 1].v[j] + w[i + 1].v[j]);
				sum[w[i].b ? 1 : 0] += d, c[w[i].b ? 1 : 0] += 1;
			}
		const double db = c[1] > 0 ? sum[1] / c[1] : 0, da = c[0] > 0 ? sum[0] / c[0] : 0;
		delta[j] = (c[0] > 0 && c[1] > 0) ? 0.5 * (db - da) : c[1] > 0 ? db : -da;
		ca = c[0], cb = c[1];
	}
	std::printf("[backoff-ab] ventana %s (%u us): render ocupado %.2f ms, %.1f fps, >17 ms %.1f %%, >25 ms %.1f %%, despertares "
	            "%.0f/s | ventanas A %.0f B %.0f | delta B-A: render %+.3f ms/fot, >17 ms %+.1f, >25 ms %+.1f puntos, "
	            "despertares %+.0f/s (negativo = mejor)\n",
	            was ? "B" : "A", was ? B() : a, busy_ms, fps, p17, p25, wakes, ca, cb, delta[0], delta[1], delta[2], delta[3]);
	std::fflush(stdout);
	g_ab_on.store(!was, std::memory_order_relaxed);
	kyty_local_spin_backoff_us.store(!was ? B() : a, std::memory_order_relaxed);
}

} // namespace BackoffAb
