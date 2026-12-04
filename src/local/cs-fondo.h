#pragma once
// (cs-fondo, KYTY_CS_FONDO=1, A/B; 0 / unset: as before) A dispatch whose compute program meets a new specialization (a
// translation of 40-100 ms on the render thread: log 20261204-023716-213, SLOW TranslateProgram CS x7, the 448.8 ms frame
// compile=417.2 and the 162.4 ms one compile=133.6) hands it to a compile worker and is skipped while it translates, for at
// most KYTY_CS_FONDO_HOLD_MS (default 250): past that it waits for the worker. Never skipped: the TAA pass.
// Line [cs-fondo] every 5 s: translations sent to the workers, published, dispatches skipped, waits.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace CsFondo {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v   = std::getenv("KYTY_CS_FONDO");
		const bool  set = v != nullptr && v[0] == '1';
		std::printf("[cs-fondo] %s\n", set ? "ON (KYTY_CS_FONDO=1): especializaciones nuevas de compute se traducen en segundo "
		                                     "plano; el dispatch se salta mientras (max KYTY_CS_FONDO_HOLD_MS)"
		                                   : "off (KYTY_CS_FONDO=1 lo enciende)");
		std::fflush(stdout);
		return set;
	}();
	return on;
}

[[nodiscard]] inline int64_t HoldMs() {
	static const int64_t ms = [] {
		const char* v = std::getenv("KYTY_CS_FONDO_HOLD_MS");
		return v != nullptr && v[0] != '\0' ? std::strtoll(v, nullptr, 10) : 250;
	}();
	return ms;
}

// Set by the dispatch just before GetComputeProgram (render thread), taken by it.
inline thread_local bool t_request = false;

inline std::atomic<uint64_t> g_queued {0}, g_done {0}, g_skipped {0}, g_held {0}, g_held_us {0};

inline void Report() {
	using Clock = std::chrono::steady_clock;
	static Clock::time_point last = Clock::now();
	const auto now = Clock::now();
	if (now - last < std::chrono::seconds(5)) return;
	last = now;
	const auto q = g_queued.exchange(0), d = g_done.exchange(0), s = g_skipped.exchange(0), h = g_held.exchange(0),
	           hu = g_held_us.exchange(0);
	if (q + d + s + h == 0) return;
	std::printf("[cs-fondo] 5 s: traducciones de compute enviadas a segundo plano %llu, publicadas %llu, dispatches "
	            "saltados %llu, esperas por pasar el limite %llu (%.1f ms)\n",
	            static_cast<unsigned long long>(q), static_cast<unsigned long long>(d), static_cast<unsigned long long>(s),
	            static_cast<unsigned long long>(h), static_cast<double>(hu) / 1000.0);
	std::fflush(stdout);
}

} // namespace CsFondo
