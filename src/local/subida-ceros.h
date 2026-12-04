#pragma once
// (subida-ceros, KYTY_SUBIDA_CEROS=1, A/B; 0 / unset: as before) The upload worker's large texture copies (TIRON8 windows)
// write zeros for guest pages never touched instead of reading them (async-upload.h, CerosCopy). Windows is asked per page
// (NtQueryVirtualMemory, MemoryWorkingSetExInformation): not in the working set AND its contents nowhere (not standby,
// not modified, not page file) = a committed page no one ever wrote, which reads as zeros. Checked once at start
// (kernel/memory.cpp, NativeUntouchedPagesUsable): if this Windows does not tell a trimmed page apart, the copy is as before.
// Line [subida-ceros] every 5 s: bytes written as zeros (no read, no new RAM) and bytes read.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace SubidaCeros {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_SUBIDA_CEROS");
		const bool  set = v != nullptr && v[0] == '1';
		std::printf("[subida-ceros] %s\n", set ? "ON (KYTY_SUBIDA_CEROS=1): paginas nunca tocadas se suben como ceros sin leerlas"
		                                       : "off (KYTY_SUBIDA_CEROS=1 lo enciende)");
		std::fflush(stdout);
		return set;
	}();
	return on;
}

inline constexpr uint64_t MinBytes = uint64_t {64} << 10u; // (a query per 64 pages; smaller pieces as before)

inline std::atomic<uint64_t> g_zero_bytes {0}, g_read_bytes {0};

// Called by the worker after its copies: one line every 5 s when something was copied.
inline void Report() {
	if (!On()) return;
	using Clock = std::chrono::steady_clock;
	static std::atomic<int64_t> last {0};
	const int64_t now  = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();
	int64_t       prev = last.load(std::memory_order_relaxed);
	if (prev == 0) {
		last.compare_exchange_strong(prev, now);
		return;
	}
	if (now - prev < 5000 || !last.compare_exchange_strong(prev, now)) return;
	const uint64_t zero = g_zero_bytes.exchange(0, std::memory_order_relaxed);
	const uint64_t read = g_read_bytes.exchange(0, std::memory_order_relaxed);
	if (zero + read == 0) return;
	std::printf("[subida-ceros] 5 s: texturas subidas como ceros sin leer %.1f MiB (RAM que no se crea), leidas %.1f MiB\n",
	            static_cast<double>(zero) / 1048576.0, static_cast<double>(read) / 1048576.0);
	std::fflush(stdout);
}

} // namespace SubidaCeros
