#pragma once
// (sitio) KYTY_SITIO=1 (off by default): TableDraw skips NativeXprEmitTargets / TableTransit for a draw whose state is
// another one than the last table draw's in the same command buffer but whose targets are identical (table-xpr.inc).
// (sitio-ab) KYTY_SITIO_AB=1 inside a KYTY_CONVAR_AB window: on in that window only.
// With KYTY_TECHO=1 a line [sitio] every ~5 s: targets skipped and set transits skipped a frame.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/ab-interruptores.h"
#include "local/techo.h"

namespace Sitio {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_SITIO");
		const bool  is = v != nullptr && v[0] == '1';
		std::printf("[sitio] KYTY_SITIO=%d (%s)\n", is ? 1 : 0, is ? "encendido" : "apagado");
		return is;
	}();
	if (!on) {
		// (sitio-ab) KYTY_SITIO_AB=1 en una ventana de KYTY_CONVAR_AB (local/convar-ab.h): encendido solo en esa ventana.
		static std::atomic<std::atomic<int>*> slot {nullptr};
		auto* sw = slot.load(std::memory_order_relaxed);
		if (sw == nullptr) {
			if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
			sw = AbInterruptores::Slot("KYTY_SITIO_AB");
			slot.store(sw, std::memory_order_relaxed);
		}
		return sw->load(std::memory_order_relaxed) != 0;
	}
	// (sitio-alterna) KYTY_SITIO_ALTERNA=1: on 10 s / off 10 s, to compare in the same spot; each switch is logged.
	static const bool alterna = [] { const char* a = std::getenv("KYTY_SITIO_ALTERNA"); return a != nullptr && a[0] == '1'; }();
	if (!alterna) return true;
	using Clock = std::chrono::steady_clock;
	static const Clock::time_point t0 = Clock::now();
	const auto                     secs  = std::chrono::duration_cast<std::chrono::seconds>(Clock::now() - t0).count();
	const bool                     phase = ((secs / 10) % 2) == 0;
	static std::atomic<int>        last {-1};
	const int                      prev = last.exchange(phase ? 1 : 0, std::memory_order_relaxed);
	if (prev != (phase ? 1 : 0)) {
		std::printf("[sitio] ALTERNA: %s (segundo %lld)\n", phase ? "ENCENDIDO" : "APAGADO", static_cast<long long>(secs));
		std::fflush(stdout);
	}
	return phase;
}

inline std::atomic<uint64_t> g_targets {0}, g_transits {0};

inline void Count(bool transit) {
	if (!Techo::On()) return;
	g_targets.fetch_add(1, std::memory_order_relaxed);
	if (transit) g_transits.fetch_add(1, std::memory_order_relaxed);
}

inline void Window(double frames) {
	if (!On() || !Techo::On() || frames <= 0) return;
	static uint64_t last_t = 0, last_s = 0;
	const uint64_t  t = g_targets.load(std::memory_order_relaxed), s = g_transits.load(std::memory_order_relaxed);
	std::printf("[sitio] por fotograma: targets sin reemitir %.0f, transitos de set evitados %.0f\n",
	            static_cast<double>(t - last_t) / frames, static_cast<double>(s - last_s) / frames);
	std::fflush(stdout);
	last_t = t, last_s = s;
}

} // namespace Sitio
