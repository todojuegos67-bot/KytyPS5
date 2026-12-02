#pragma once
// (ram-monton2, 12-02) The emulator's C++ heap on a 16 GB PC: how much of it is free but still committed, and that part
// given back to Windows while a loading screen is up.
//
// Data: [ram-emu] (logs 20261202-053103 / 065711 / 071702, 64 GB): EMULADOR 4.1 GB in RAM = >=64 MiB 1.97 GB (the NVIDIA
// driver's 1 GiB arenas) + 1-64 MiB 2.1 GB, of which 1.75-1.88 GB "desconocido": 540-550 blocks of 1-32 MiB at 16 MiB
// boundaries, 1.2 GB of them already 5 s after start (before the game ran). The port runs the Segment Heap
// (ds-port.manifest): its segments for blocks of ~0.5-8 MiB are 16 MiB reservations made inside ntdll (no import any
// hook sees), and C++ new >= 1 MiB noted by RamDueno is matched only within 64 KiB of an allocation's base, so a block
// in the middle of a segment names nothing. The frame-generation hole (64 GiB above the guest, released at device
// creation) only says WHERE every later allocation lands (0x80..0x90 00000000), not whose it is (log 101710's
// "virtual@exe+0x3033ea" was that hole). In the 16 GB run (log 20261202-020139, Windows at 16 GB) the emulator process
// held 5.2-7.2 GB in RAM with 0.8-2.4 GB available; nothing gave the heap's free part back (KYTY_TRIM, off).
//
// What this does (KYTY_RAM_MONTON=1; the low-RAM profile, ds-settings.cpp, sets it; =0 or unset: nothing runs):
//   1. The "[ram]" line (KYTY_RAM_LINE, every 10 s) adds the heap as Windows counts it (HeapSummary of the CRT's heap:
//      committed, in blocks in use, free but committed) and what this gave back so far. Any 16 GB log then says
//      whether that 1.75 GB is the heap, and how much of it is free.
//   2. While the game shows no 3D view (a loading screen / fog: frames there are not seen, ram-carga4 uses the same
//      window), at most once per loading screen and at most every 30 s: if the heap holds >= KYTY_RAM_MONTON_MIN_MB
//      (default 64) free but committed, HeapSetInformation(HeapOptimizeResources) on every heap of the process: its free
//      pages decommitted. Only memory no block uses: nothing written to the page file, nothing read back, no data of
//      the game or of any cache touched; a later allocation commits fresh zero pages. On its own thread.
//      Line "[ram-monton] ..." with the MiB given back (commit and RAM, before/after).
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>
#if defined(_WIN32)
#include <windows.h>
#include <psapi.h>
#endif

namespace RamMonton {

inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RAM_MONTON");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

struct Numbers {
	bool     ok        = false;
	uint64_t committed = 0, allocated = 0, reserved = 0;
	double   ms        = 0;
	[[nodiscard]] uint64_t Free() const { return committed > allocated ? committed - allocated : 0; }
};

#if defined(_WIN32)
// HEAP_SUMMARY (heapapi.h), taken by name: not every SDK declares it.
struct HeapSummaryData {
	DWORD  cb;
	SIZE_T allocated, committed, reserved, max_reserve;
};
inline Numbers Summary() {
	using Fn             = BOOL(WINAPI*)(HANDLE, DWORD, HeapSummaryData*);
	static const Fn fn   = [] {
		HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
		return kernel != nullptr ? reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(kernel, "HeapSummary"))) : static_cast<Fn>(nullptr);
	}();
	Numbers         n;
	if (fn == nullptr) return n;
	HeapSummaryData s {};
	s.cb          = sizeof(s);
	const auto t0 = std::chrono::steady_clock::now();
	if (fn(GetProcessHeap(), 0, &s) == 0) return n;
	n.ms        = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
	n.ok        = true;
	n.committed = s.committed;
	n.allocated = s.allocated;
	n.reserved  = s.reserved;
	return n;
}

inline std::atomic<uint64_t> g_given {0}; // bytes of commit given back, all passes
inline std::atomic<uint32_t> g_passes {0}, g_skipped {0};
inline std::atomic<bool>     g_busy {false};
inline std::mutex            g_last_mutex;
inline Numbers               g_last; // (the last pass's numbers after it: its thread writes, the [ram] line reads)
inline void                  SetLast(const Numbers& n) {
	std::lock_guard lock(g_last_mutex);
	g_last = n;
}
inline Numbers GetLast() {
	std::lock_guard lock(g_last_mutex);
	return g_last;
}

inline uint64_t MinFree() {
	static const uint64_t bytes = [] {
		const char* v = std::getenv("KYTY_RAM_MONTON_MIN_MB");
		return (v != nullptr && *v != '\0' ? std::strtoull(v, nullptr, 10) : uint64_t {64}) << 20u;
	}();
	return bytes;
}

inline void Pass(const char* why) {
	PROCESS_MEMORY_COUNTERS_EX before_use {};
	before_use.cb = sizeof(before_use);
	(void)GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&before_use), sizeof(before_use));
	const Numbers before = Summary();
	if (before.ok) SetLast(before);
	if (!before.ok || before.Free() < MinFree()) {
		g_skipped.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	const auto t0 = std::chrono::steady_clock::now();
	struct {
		DWORD version;
		DWORD flags;
	} optimize {1, 0}; // (HEAP_OPTIMIZE_RESOURCES_INFORMATION, HEAP_OPTIMIZE_RESOURCES_CURRENT_VERSION)
	const bool ok = HeapSetInformation(nullptr, static_cast<HEAP_INFORMATION_CLASS>(3), &optimize, sizeof(optimize)) != 0;
	const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
	const Numbers after = Summary();
	if (after.ok) SetLast(after);
	PROCESS_MEMORY_COUNTERS_EX after_use {};
	after_use.cb = sizeof(after_use);
	(void)GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&after_use), sizeof(after_use));
	const uint64_t given = after.ok && before.committed > after.committed ? before.committed - after.committed : 0;
	g_given.fetch_add(given, std::memory_order_relaxed);
	g_passes.fetch_add(1, std::memory_order_relaxed);
	const auto mib = [](uint64_t b) { return static_cast<unsigned long long>(b >> 20u); };
	const auto smib = [](uint64_t a, uint64_t b) { return (static_cast<long long>(a) - static_cast<long long>(b)) / (1 << 20); };
	std::printf("[ram-monton] %s: monton C++ comprometido %llu -> %llu MiB (en uso %llu, libre antes %llu, despues %llu); proceso: "
	            "privado %llu -> %llu MiB, en RAM %llu -> %llu MiB: AHORRO %llu MiB de commit (%lld MiB de RAM); %.1f ms "
	            "(HeapOptimizeResources %s); total %llu MiB en %u pasadas (KYTY_RAM_MONTON=0 lo apaga)\n",
	            why, mib(before.committed), mib(after.committed), mib(after.allocated), mib(before.Free()), mib(after.Free()),
	            mib(before_use.PrivateUsage), mib(after_use.PrivateUsage), mib(before_use.WorkingSetSize), mib(after_use.WorkingSetSize),
	            mib(given), smib(before_use.WorkingSetSize, after_use.WorkingSetSize), ms, ok ? "ok" : "rechazado",
	            mib(g_given.load(std::memory_order_relaxed)), g_passes.load(std::memory_order_relaxed));
	std::fflush(stdout);
}

// Once a second (black box, after ResidentSettle): frame_kind 1 = 3D view, 2 = none (loading screen / fog), held for
// frame_seconds.
inline void AtSecond(uint32_t frame_kind, int64_t frame_seconds) {
	if (!On()) return;
	static bool                                  done_this_load = false;
	static std::chrono::steady_clock::time_point last {};
	if (frame_kind != 2) {
		done_this_load = false;
		return;
	}
	if (done_this_load || frame_seconds < 1) return;
	const auto now = std::chrono::steady_clock::now();
	if (last.time_since_epoch().count() != 0 && now - last < std::chrono::seconds(30)) return;
	if (g_busy.exchange(true, std::memory_order_acq_rel)) return;
	done_this_load = true;
	last           = now;
	std::thread([] {
		SetThreadDescription(GetCurrentThread(), L"Kyty.RamMonton");
		Pass("pantalla de carga (sin vista 3D)");
		g_busy.store(false, std::memory_order_release);
	}).detach();
}

// The "[ram]" line's part (its thread, every 10 s).
inline void LinePart(char* out, size_t size) {
	out[0] = '\0';
	if (!On() || size == 0) return;
	// (A summary that held the heap 2 ms or more is not asked again here, while playing: the last pass's numbers are
	// shown instead, "medido en carga".)
	static std::atomic<bool> slow {false};
	static Numbers           cached;
	Numbers                  n = cached;
	if (!slow.load(std::memory_order_relaxed)) {
		n = Summary();
		if (n.ok && n.ms >= 2.0) slow.store(true, std::memory_order_relaxed);
		if (n.ok) cached = n;
	} else if (const Numbers last = GetLast(); last.ok) {
		n = last;
	}
	if (!n.ok) {
		std::snprintf(out, size, "monton C++: HeapSummary no disponible");
		return;
	}
	std::snprintf(out, size,
	              "monton C++ (SegmentHeap) comprometido %llu, en uso %llu, libre comprometido %llu (%.2f ms%s); devuelto en cargas "
	              "(KYTY_RAM_MONTON) %llu en %u pasadas, %u sin nada que soltar",
	              static_cast<unsigned long long>(n.committed >> 20u), static_cast<unsigned long long>(n.allocated >> 20u),
	              static_cast<unsigned long long>(n.Free() >> 20u), n.ms, slow.load(std::memory_order_relaxed) ? ", medido en carga" : "",
	              static_cast<unsigned long long>(g_given.load(std::memory_order_relaxed) >> 20u),
	              g_passes.load(std::memory_order_relaxed), g_skipped.load(std::memory_order_relaxed));
}
#else
inline void AtSecond(uint32_t, int64_t) {}
inline void LinePart(char* out, size_t size) {
	if (size != 0) out[0] = '\0';
}
#endif

} // namespace RamMonton
