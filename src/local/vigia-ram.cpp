// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#include "local/vigia-ram.h"

#include "local/mem-guard.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>

#if defined(_WIN32)
#include <windows.h>
#elif defined(__linux__)
#include <sys/sysinfo.h>
#endif

namespace VigiaRam {
namespace {

// (Only the watcher's own stop lock: no other thread of the emulator ever takes it.)
std::mutex              g_stop_mutex;
std::condition_variable g_stop_cv;
bool                    g_stop = false;
std::thread             g_thread;
std::atomic<bool>       g_running {false};
std::atomic<uint64_t>   g_samples {0};
std::atomic<uint64_t>   g_pressures {0};

Sample SystemSample() {
	Sample s;
#if defined(_WIN32)
	MEMORYSTATUSEX st {};
	st.dwLength = sizeof(st);
	if (GlobalMemoryStatusEx(&st) != 0) {
		s.ram_avail   = st.ullAvailPhys;
		s.commit_room = st.ullAvailPageFile; // (commit limit minus commit charge)
		s.ok          = true;
	}
#elif defined(__linux__)
	struct sysinfo info {};
	if (sysinfo(&info) == 0) {
		s.ram_avail   = static_cast<uint64_t>(info.freeram + info.bufferram) * info.mem_unit;
		s.commit_room = static_cast<uint64_t>(info.freeram + info.freeswap) * info.mem_unit;
		s.ok          = true;
	}
#endif
	return s;
}

// Sleeps up to ms; false when asked to stop.
bool Sleep(uint32_t ms) {
	std::unique_lock lock(g_stop_mutex);
	return !g_stop_cv.wait_for(lock, std::chrono::milliseconds(ms), [] { return g_stop; });
}

void ThreadMain(FlipsFn flips, Config cfg) {
#if defined(_WIN32)
	SetThreadDescription(GetCurrentThread(), L"Kyty.VigiaRam");
#endif
	// The first world first: until then nothing but a relaxed atomic read of the flip count every 2 s.
	while (flips != nullptr && flips() < cfg.start_flips) {
		if (!Sleep(cfg.period_ms)) return;
	}
	std::printf("[vigia-ram] on (umbral %llu MiB, cada %u ms)\n", static_cast<unsigned long long>(cfg.threshold >> 20u),
	            cfg.period_ms);
	std::fflush(stdout);
	auto last_log = std::chrono::steady_clock::now();
	for (;;) {
		const Sample s = cfg.sample();
		g_samples.fetch_add(1, std::memory_order_relaxed);
		if (s.ok) {
			const uint64_t room = s.ram_avail < s.commit_room ? s.ram_avail : s.commit_room;
			const auto     now  = std::chrono::steady_clock::now();
			if (room < cfg.threshold) {
				g_pressures.fetch_add(1, std::memory_order_relaxed);
				const uint64_t freed = cfg.pressure("vigia-ram");
				std::printf("[vigia-ram] presion: RAM libre %llu MiB, compromiso libre %llu MiB (< %llu): liberado %llu MiB\n",
				            static_cast<unsigned long long>(s.ram_avail >> 20u),
				            static_cast<unsigned long long>(s.commit_room >> 20u),
				            static_cast<unsigned long long>(cfg.threshold >> 20u),
				            static_cast<unsigned long long>(freed >> 20u));
				std::fflush(stdout);
				last_log = now;
			} else if (now - last_log >= std::chrono::milliseconds(cfg.log_every_ms)) {
				std::printf("[vigia-ram] RAM libre %llu MiB, compromiso libre %llu MiB, presiones %llu\n",
				            static_cast<unsigned long long>(s.ram_avail >> 20u),
				            static_cast<unsigned long long>(s.commit_room >> 20u),
				            static_cast<unsigned long long>(g_pressures.load(std::memory_order_relaxed)));
				std::fflush(stdout);
				last_log = now;
			}
		}
		if (!Sleep(cfg.period_ms)) return;
	}
}

} // namespace

bool StartWith(FlipsFn flips, const Config& cfg_in) {
	if (g_running.exchange(true)) return false;
	Config cfg = cfg_in;
	if (cfg.sample == nullptr) cfg.sample = SystemSample;
	if (cfg.pressure == nullptr) cfg.pressure = MemGuard::OnPressureNoBlock;
	if (cfg.period_ms == 0) cfg.period_ms = 2000;
	{
		std::lock_guard lock(g_stop_mutex);
		g_stop = false;
	}
	try {
		g_thread = std::thread(ThreadMain, flips, cfg);
	} catch (...) {
		g_running = false;
		return false;
	}
	return true;
}

bool Start(FlipsFn flips) {
	const char* v = std::getenv("KYTY_VIGIA_RAM");
	if (v == nullptr || v[0] != '1') return false;
	Config cfg;
	if (const char* mb = std::getenv("KYTY_VIGIA_RAM_MB"); mb != nullptr) {
		const unsigned long long n = std::strtoull(mb, nullptr, 10);
		if (n >= 256 && n <= 65536) cfg.threshold = static_cast<uint64_t>(n) << 20u;
	}
	if (!StartWith(flips, cfg)) return false;
	g_thread.detach(); // (the game ends the process; the thread only sleeps)
	return true;
}

void Stop() {
	{
		std::lock_guard lock(g_stop_mutex);
		g_stop = true;
	}
	g_stop_cv.notify_all();
	if (g_thread.joinable()) g_thread.join();
	g_running = false;
}

uint64_t Samples() {
	return g_samples.load(std::memory_order_relaxed);
}
uint64_t Pressures() {
	return g_pressures.load(std::memory_order_relaxed);
}

} // namespace VigiaRam
