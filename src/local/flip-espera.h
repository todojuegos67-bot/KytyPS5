#ifndef EMULATOR_SRC_LOCAL_FLIP_ESPERA_H_
#define EMULATOR_SRC_LOCAL_FLIP_ESPERA_H_
// (flip-espera, solo KYTY_TECHO=1: medida) Lo que hace de verdad el paquete R_WAIT_FLIP_DONE en el hilo de render
// (CommandProcessor::WaitFlipDone): BufferFlush (envio de lo traducido a la cola: GetScheduler().Flush()) y la espera de
// VideoOutDriver::WaitFlipDone. El censo de PM4 cuenta un paquete hasta el siguiente: lo que no salga aqui es el hueco
// hasta el siguiente trabajo del juego (el render esperando al hilo del juego), no el paquete.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>

#include "local/techo.h"

namespace FlipEspera {

inline std::atomic<uint64_t> g_flush_us {0}, g_wait_us {0}, g_n {0}, g_max_flush_us {0};

struct Clock {
	bool                                  on = Techo::On();
	std::chrono::steady_clock::time_point t  = on ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point {};
	uint64_t                              Lap() {
        const auto now = std::chrono::steady_clock::now();
        const auto us  = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(now - t).count());
        t              = now;
        return us;
	}
};

inline void Note(uint64_t flush_us, uint64_t wait_us) {
	g_flush_us.fetch_add(flush_us, std::memory_order_relaxed);
	g_wait_us.fetch_add(wait_us, std::memory_order_relaxed);
	g_n.fetch_add(1, std::memory_order_relaxed);
	uint64_t m = g_max_flush_us.load(std::memory_order_relaxed);
	while (flush_us > m && !g_max_flush_us.compare_exchange_weak(m, flush_us, std::memory_order_relaxed)) {}
}

inline void Window(double frames) {
	if (frames <= 0) return;
	static uint64_t lf = 0, lw = 0, ln = 0;
	const uint64_t  f = g_flush_us.load(), w = g_wait_us.load(), n = g_n.load(), mx = g_max_flush_us.exchange(0);
	std::printf("[flip-espera] R_WAIT_FLIP_DONE %.1f/fot: BufferFlush %.2f ms/fot (max %.2f ms), espera VideoOut %.2f ms/fot "
	            "(el resto del paquete en [techo] pm4 = hueco hasta el siguiente trabajo del juego)\n",
	            static_cast<double>(n - ln) / frames, static_cast<double>(f - lf) / 1e3 / frames, static_cast<double>(mx) / 1e3,
	            static_cast<double>(w - lw) / 1e3 / frames);
	std::fflush(stdout);
	lf = f, lw = w, ln = n;
}

} // namespace FlipEspera

#endif
