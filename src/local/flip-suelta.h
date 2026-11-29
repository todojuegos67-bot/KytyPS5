#ifndef EMULATOR_SRC_LOCAL_FLIP_SUELTA_H_
#define EMULATOR_SRC_LOCAL_FLIP_SUELTA_H_
// (flip-suelta) KYTY_FLIP_SUELTA (apagado por defecto; 1 encendido; 2 A/B cada 5 s bajo KYTY_TECHO=1, sobre el fotograma).
// R_WAIT_FLIP_DONE (CpOpWaitFlipDone -> VideoOutDriver::WaitFlipDone -> FlipQueue::Wait): el hilo de render esperaba
// a que el presentador SACARA de la cola el flip de ese bufer (tras el ritmo de presentacion): 3.7-12.9 ms/fot en el
// log 20261129-193355-498 con la GPU con 3.5 ms de holgura. Pero el flip ya se presenta desde su propia copia:
// FlipQueue::Prepare -> Presenter::PrepareFrame graba frame->CopyFrom(bufer del juego) en el envio del flip, y
// FlipQueue::Complete lo marca Ready cuando ese trabajo de GPU termino. Encendido, y SOLO sin generacion de fotogramas
// (Presenter::GeneratesFrames: el FG guarda las imagenes del flip para despues), un flip Ready/Presenting ya no retiene el
// bufer del juego. El ritmo de presentacion no cambia (cuando se presenta sigue igual); solo cuando se libera el bufer.
// Medida (solo TECHO): espera del render en Wait, y pedido -> listo (GPU) -> sacado de la cola por el presentador.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/techo.h"

namespace FlipSuelta {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_FLIP_SUELTA");
		int         m = v != nullptr ? std::atoi(v) : 0;
		if (m != 1 && m != 2) m = 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[flip-suelta] KYTY_FLIP_SUELTA=2 sin KYTY_TECHO=1: queda en 1\n");
			m = 1;
		}
		if (m != 0) {
			std::printf("[flip-suelta] KYTY_FLIP_SUELTA=%d (%s): el bufer del juego se libera al acabar su copia (sin FG)\n", m,
			            m == 1 ? "encendido" : "A/B cada 5 s, B = encendido");
			std::fflush(stdout);
		}
		return m;
	}();
	return mode;
}
inline std::atomic<bool> g_ab_on {false};
inline std::atomic<uint64_t> g_wait_us {0}, g_waits {0}, g_released_early {0}, g_ready_us {0}, g_pop_us {0}, g_pops {0};
inline std::atomic<uint64_t> g_fg_frames {0};
[[nodiscard]] inline bool Active() {
	const int m = Mode();
	return m == 1 || (m == 2 && g_ab_on.load(std::memory_order_relaxed));
}

// Ventana de 5 s de [techo] (como BloquesRapido::Window).
inline void Window(double busy_ms, double fps, double frames, bool keep) {
	const int m = Mode();
	if ((m == 0 && !Techo::On()) || frames <= 0) return;
	const bool was = g_ab_on.load(std::memory_order_relaxed);
	double     delta = 0, cnt[2] {};
	if (m == 2) {
		struct W {
			bool   b;
			double busy;
		};
		static W      w[4096];
		static size_t k = 0;
		if (keep && k < 4096) w[k++] = {was, busy_ms};
		double sum[2] {};
		for (size_t i = 1; i + 1 < k; ++i)
			if (w[i - 1].b != w[i].b && w[i + 1].b != w[i].b) {
				const double d = w[i].busy - 0.5 * (w[i - 1].busy + w[i + 1].busy);
				sum[w[i].b ? 1 : 0] += d, cnt[w[i].b ? 1 : 0] += 1;
			}
		const double db = cnt[1] > 0 ? sum[1] / cnt[1] : 0, da = cnt[0] > 0 ? sum[0] / cnt[0] : 0;
		delta = (cnt[0] > 0 && cnt[1] > 0) ? 0.5 * (db - da) : cnt[1] > 0 ? db : -da;
	}
	std::printf("[flip-suelta] ventana %s: render ocupado %.2f ms, %.1f fps", m == 2 ? (was ? "B (encendido)" : "A (normal)") : "encendido", busy_ms, fps);
	{
		static uint64_t lw = 0, ln = 0, le = 0, lr = 0, lp = 0, lq = 0, lf = 0;
		const uint64_t  w = g_wait_us.load(), n = g_waits.load(), e = g_released_early.load(), r = g_ready_us.load(),
		               p = g_pop_us.load(), q = g_pops.load(), fg = g_fg_frames.load();
		const double pops = static_cast<double>(q - lq);
		std::printf(" | render en Wait %.2f ms/fot (%.1f/fot, liberadas antes %.1f/fot) | flip: pedido->listo %.2f ms, "
		            "pedido->sacado %.2f ms (media) | con FG %.0f%%",
		            static_cast<double>(w - lw) / 1e3 / frames, static_cast<double>(n - ln) / frames,
		            static_cast<double>(e - le) / frames, pops > 0 ? static_cast<double>(r - lr) / 1e3 / pops : 0.0,
		            pops > 0 ? static_cast<double>(p - lp) / 1e3 / pops : 0.0,
		            pops > 0 ? 100.0 * static_cast<double>(fg - lf) / pops : 0.0);
		lw = w, ln = n, le = e, lr = r, lp = p, lq = q, lf = fg;
	}
	if (m == 2) std::printf(" | ventanas A %.0f B %.0f | delta interpolado B-A %+.3f ms/fot", cnt[0], cnt[1], delta);
	std::printf("\n");
	std::fflush(stdout);
	if (m == 2) g_ab_on.store(!was, std::memory_order_relaxed);
}

} // namespace FlipSuelta

#endif
