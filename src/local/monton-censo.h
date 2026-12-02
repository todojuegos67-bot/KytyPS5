#pragma once
// (monton-censo, 12-02) Who holds the C++ heap's ~1.7 GB in use (HeapSummary 12-02, logs 20261202-075631 / 075336:
// committed 1.8-1.9 GB, in use 1.64-1.73 GB; 1087 -> 1713 MiB entering the world). HeapSummary / HeapWalk are NOT used:
// they hold the heap's lock 80-124 ms (91879cde0). Instead, three cheap measures, one "[monton-censo]" line every 30 s on
// its own lowest-priority thread (nothing on the render thread):
//  1. C++ new by caller, sampled (like tcmalloc's heap profiler): each thread counts the bytes it asks of operator new;
//     every 256 KiB (KYTY_MONTON_CENSO_KB) the new that crosses the mark is noted with its weight (the 256 KiB it stands
//     for; a bigger block its own size) and three return addresses in a fixed table outside the heap. Its delete takes it
//     out (a 512 KiB filter of counts by address tells, with one load, that a pointer was never noted). Sum of the live
//     notes = estimated live bytes of C++ new (since the census started: blocks of the first second of the process are
//     left out), by caller (Demon's Souls.exe+0x<rva>: kyty_emulator-<commit>.map names it).
//     Cost on: each new one thread-local subtraction and a compare; each delete one hash and one load; a noted block
//     (1 in ~256 KiB asked) ~1 us (stack capture + an exclusive lock only these take). Off: one relaxed load per new/delete.
//  2. The Vulkan driver's host memory by scope (VkAllocationCallbacks given to vkCreateDevice: every device child -
//     pipelines, caches, command pools... - allocates through the device's callbacks, "the most specific allocator
//     available is used: object, else device, else instance"). Only with KYTY_MONTON_CENSO=1 (a RAM mode of its own: the
//     driver's blocks then come from this process's heap through _aligned_offset_malloc, which could change both what is
//     measured and the render time), never with KYTY_RAM_DIAG=1 alone; KYTY_MONTON_CENSO_VK=0 leaves them out.
//     Cost: per driver allocation, one atomic add on its scope's counter and a 16-byte header.
//  3. Counters the emulator already keeps (JIT arena), named.
// On with KYTY_RAM_DIAG=1 or KYTY_MONTON_CENSO=1 (KYTY_MONTON_CENSO=0 off even with the first). Off: nothing runs.
#if defined(_WIN32)
#include <windows.h>
#include <intrin.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace MontonCenso {

inline std::atomic<bool>& OnFlag() {
	static std::atomic<bool> on {false};
	return on;
}
inline uint64_t& SampleBytes() {
	static uint64_t bytes = uint64_t {256} << 10u;
	return bytes;
}

struct Note {
	uint64_t ptr, weight, f0, f1, f2;
};
constexpr uint32_t TableBits   = 17; // 131072 notes (5 MiB, VirtualAlloc: outside the heap it measures)
constexpr uint32_t TableSlots  = 1u << TableBits;
constexpr uint32_t FilterBits  = 18; // 262144 uint16 counts (512 KiB)
inline Note*                 g_table  = nullptr;
inline std::atomic<uint16_t>* g_filter = nullptr;
inline SRWLOCK               g_lock   = SRWLOCK_INIT;
inline uint32_t              g_used   = 0;
inline std::atomic<uint64_t> g_noted {0}, g_noted_weight {0}, g_dropped {0}, g_freed {0}, g_freed_weight {0};
inline thread_local int64_t  t_left   = 0;
inline thread_local bool     t_inside = false;
inline thread_local bool     t_ready  = false; // t_left started at a random point of its first 256 KiB

inline uint32_t Hash(uint64_t p, uint32_t bits) { return static_cast<uint32_t>(((p >> 4u) * 0x9E3779B97F4A7C15ull) >> (64u - bits)); }

// (Under the lock.) Linear probing with backward-shift deletion: no tombstones, the table never fills with them.
inline bool Insert(const Note& n) {
	if (g_used >= TableSlots - TableSlots / 8) return false;
	for (uint32_t i = Hash(n.ptr, TableBits);; i = (i + 1) & (TableSlots - 1)) {
		if (g_table[i].ptr == 0 || g_table[i].ptr == n.ptr) {
			if (g_table[i].ptr == 0) g_used++;
			else g_filter[Hash(n.ptr, FilterBits)].fetch_sub(1, std::memory_order_relaxed); // (stale: freed by free())
			g_table[i] = n;
			return true;
		}
	}
}
inline bool Erase(uint64_t ptr, uint64_t* weight) {
	uint32_t i = Hash(ptr, TableBits);
	for (;; i = (i + 1) & (TableSlots - 1)) {
		if (g_table[i].ptr == 0) return false;
		if (g_table[i].ptr == ptr) break;
	}
	*weight = g_table[i].weight;
	for (uint32_t j = i;;) {
		j = (j + 1) & (TableSlots - 1);
		if (g_table[j].ptr == 0) break;
		const uint32_t home = Hash(g_table[j].ptr, TableBits);
		// j's note may move to i if its home is not cyclically in (i, j].
		if (((j - home) & (TableSlots - 1)) >= ((j - i) & (TableSlots - 1))) {
			g_table[i] = g_table[j];
			i          = j;
		}
	}
	g_table[i] = {};
	g_used--;
	return true;
}

__declspec(noinline) inline void Record(uint64_t ptr, uint64_t weight, uint64_t caller) {
	t_inside = true;
	void*        frames[12] {};
	const USHORT n  = RtlCaptureStackBackTrace(1, 12, frames, nullptr);
	uint64_t     f1 = 0, f2 = 0;
	for (USHORT i = 0; i + 1 < n; i++)
		if (reinterpret_cast<uint64_t>(frames[i]) == caller) {
			f1 = reinterpret_cast<uint64_t>(frames[i + 1]);
			f2 = i + 2 < n ? reinterpret_cast<uint64_t>(frames[i + 2]) : 0;
			break;
		}
	AcquireSRWLockExclusive(&g_lock);
	const bool ok = Insert({ptr, weight, caller, f1, f2});
	if (ok) g_filter[Hash(ptr, FilterBits)].fetch_add(1, std::memory_order_relaxed);
	ReleaseSRWLockExclusive(&g_lock);
	if (ok) {
		g_noted.fetch_add(1, std::memory_order_relaxed);
		g_noted_weight.fetch_add(weight, std::memory_order_relaxed);
	} else {
		g_dropped.fetch_add(1, std::memory_order_relaxed);
	}
	t_inside = false;
}

// operator new (local-platform.cpp KytyNew), after malloc gave 'memory'.
inline void OnNew(void* memory, size_t size, void* caller) {
	if (!OnFlag().load(std::memory_order_relaxed) || t_inside) return;
	if (!t_ready) {
		// (Not 0: every thread's first new would be noted with a whole 256 KiB, ~100 MiB too many over ~400 threads.)
		t_ready = true;
		t_left  = static_cast<int64_t>(((GetCurrentThreadId() * 0x9E3779B97F4A7C15ull) ^ __rdtsc()) % SampleBytes()) + 1;
	}
	t_left -= static_cast<int64_t>(size);
	if (t_left > 0) return;
	const auto     r      = static_cast<int64_t>(SampleBytes());
	const int64_t  marks  = -t_left / r + 1;
	t_left += marks * r;
	Record(reinterpret_cast<uint64_t>(memory), static_cast<uint64_t>(marks * r), reinterpret_cast<uint64_t>(caller));
}
// operator delete (KytyDelete), before free().
inline void OnDelete(void* memory) {
	if (!OnFlag().load(std::memory_order_relaxed) || memory == nullptr) return;
	const auto p = reinterpret_cast<uint64_t>(memory);
	if (g_filter[Hash(p, FilterBits)].load(std::memory_order_relaxed) == 0) return;
	uint64_t weight = 0;
	AcquireSRWLockExclusive(&g_lock);
	const bool found = Erase(p, &weight);
	if (found) g_filter[Hash(p, FilterBits)].fetch_sub(1, std::memory_order_relaxed);
	ReleaseSRWLockExclusive(&g_lock);
	if (found) {
		g_freed.fetch_add(1, std::memory_order_relaxed);
		g_freed_weight.fetch_add(weight, std::memory_order_relaxed);
	}
}

// ---- 2. The Vulkan driver's host memory (KYTY_MONTON_CENSO=1 only; the callbacks: monton-censo-vk.h) ----
inline std::atomic<int64_t>  g_vk_live[6] {}; // VkSystemAllocationScope 0..4; [5] = internal (pfnInternalAllocation)
inline std::atomic<int64_t>  g_vk_count[6] {};
inline std::atomic<uint64_t> g_vk_calls {0};
inline std::atomic<bool>     g_vk_on {false}; // the device was created with them
inline bool EnvIs(const char* name, char value) {
	const char* v = std::getenv(name);
	return v != nullptr && v[0] == value;
}

// ---- The line ----
inline std::string Where(uint64_t address) {
	HMODULE module = nullptr;
	char    path[MAX_PATH] {};
	char    buf[160];
	if (address != 0 &&
	    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
	                       reinterpret_cast<LPCSTR>(address), &module) != 0 &&
	    GetModuleFileNameA(module, path, MAX_PATH) != 0) {
		const char* name = std::strrchr(path, '\\');
		name             = name != nullptr ? name + 1 : path;
		// The emulator's own exe as "exe" (its .map is kyty_emulator-<commit>.map).
		if (module == GetModuleHandleW(nullptr)) name = "exe";
		std::snprintf(buf, sizeof(buf), "%s+0x%llx", name, static_cast<unsigned long long>(address - reinterpret_cast<uint64_t>(module)));
	} else {
		std::snprintf(buf, sizeof(buf), "0x%llx", static_cast<unsigned long long>(address));
	}
	return buf;
}

inline void Line(int seconds) {
	t_inside = true; // (this thread's own news are never noted: they could take the lock it holds)
	const auto   t0 = std::chrono::steady_clock::now();
	static Note* copy = static_cast<Note*>(VirtualAlloc(nullptr, sizeof(Note) * TableSlots, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	if (copy == nullptr) {
		t_inside = false;
		return;
	}
	uint32_t n = 0;
	AcquireSRWLockShared(&g_lock);
	for (uint32_t i = 0; i < TableSlots; i++)
		if (g_table[i].ptr != 0) copy[n++] = g_table[i];
	ReleaseSRWLockShared(&g_lock);
	const double lock_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
	struct Owner {
		uint64_t bytes = 0, notes = 0;
		std::unordered_map<uint64_t, uint64_t> parents; // f1 -> bytes
	};
	std::unordered_map<uint64_t, Owner> by_caller;
	uint64_t                            live = 0;
	for (uint32_t i = 0; i < n; i++) {
		live += copy[i].weight;
		Owner& o = by_caller[copy[i].f0];
		o.bytes += copy[i].weight;
		o.notes++;
		o.parents[copy[i].f1] += copy[i].weight;
	}
	std::vector<std::pair<uint64_t, uint64_t>> top; // bytes, caller
	top.reserve(by_caller.size());
	for (const auto& [c, o]: by_caller) top.emplace_back(o.bytes, c);
	std::sort(top.begin(), top.end(), std::greater<>());
	constexpr double MiB = 1024.0 * 1024.0;
	std::string      text;
	text.reserve(4096);
	char buf[512];
	std::snprintf(buf, sizeof(buf),
	              "[monton-censo] %d s, MiB vivos (referencia: el monton tenia EN USO 1641-1718 segun HeapSummary 12-02): "
	              "C++ new estimado %.0f (%u notas de 1 cada %llu KiB; anotadas %llu, liberadas %llu, perdidas por tabla llena %llu; "
	              "pedido por new desde el inicio ~%.0f)",
	              seconds, live / MiB, n, static_cast<unsigned long long>(SampleBytes() >> 10u),
	              static_cast<unsigned long long>(g_noted.load(std::memory_order_relaxed)),
	              static_cast<unsigned long long>(g_freed.load(std::memory_order_relaxed)),
	              static_cast<unsigned long long>(g_dropped.load(std::memory_order_relaxed)),
	              g_noted_weight.load(std::memory_order_relaxed) / MiB);
	text += buf;
	int64_t vk_total = 0;
	if (g_vk_on.load(std::memory_order_relaxed)) {
		for (int i = 0; i < 5; i++) vk_total += g_vk_live[i].load(std::memory_order_relaxed);
		std::snprintf(buf, sizeof(buf),
		              " | driver Vulkan (VkAllocationCallbacks del dispositivo) %.0f = comando %.0f (%lld) + objeto %.0f (%lld) + cache %.0f "
		              "(%lld) + dispositivo %.0f (%lld) + instancia %.0f (%lld); aviso interno del driver (fuera del monton) %.0f (%lld); %llu llamadas",
		              vk_total / MiB, g_vk_live[0].load() / MiB, static_cast<long long>(g_vk_count[0].load()), g_vk_live[1].load() / MiB,
		              static_cast<long long>(g_vk_count[1].load()), g_vk_live[2].load() / MiB, static_cast<long long>(g_vk_count[2].load()),
		              g_vk_live[3].load() / MiB, static_cast<long long>(g_vk_count[3].load()), g_vk_live[4].load() / MiB,
		              static_cast<long long>(g_vk_count[4].load()), g_vk_live[5].load() / MiB, static_cast<long long>(g_vk_count[5].load()),
		              static_cast<unsigned long long>(g_vk_calls.load()));
		text += buf;
	} else {
		text += " | driver Vulkan: sin contar (solo con KYTY_MONTON_CENSO=1)";
	}
	const double known = (static_cast<double>(live) + static_cast<double>(vk_total)) / MiB;
	std::snprintf(buf, sizeof(buf), " | contado %.0f; el resto hasta ~1700 (~%.0f) es malloc directo (driver sin callbacks, CRT, otros DLL) o new de "
	                                "antes del censo | mayores llamadores de new (MiB, notas, <- padre):",
	              known, 1700.0 - known);
	text += buf;
	for (size_t i = 0; i < top.size() && i < 24; i++) {
		const Owner& o      = by_caller[top[i].second];
		uint64_t     parent = 0, best = 0;
		for (const auto& [p, b]: o.parents)
			if (b > best) best = b, parent = p;
		std::snprintf(buf, sizeof(buf), " %s %.1f (%llu) <- %s;", Where(top[i].second).c_str(), top[i].first / MiB,
		              static_cast<unsigned long long>(o.notes), Where(parent).c_str());
		text += buf;
	}
	std::snprintf(buf, sizeof(buf), " cerrojo %.2f ms, linea %.1f ms\n", lock_ms,
	              std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
	text += buf;
	std::fputs(text.c_str(), stdout);
	std::fflush(stdout);
	t_inside = false;
}

// From RamEmu::Start (ram-guard's start, before Vulkan): turns the census on and starts its thread.
inline void Start() {
	static bool started = false;
	if (started) return;
	started = true;
	if (EnvIs("KYTY_MONTON_CENSO", '0')) return;
	if (!EnvIs("KYTY_MONTON_CENSO", '1') && !EnvIs("KYTY_RAM_DIAG", '1')) return;
	if (const char* kb = std::getenv("KYTY_MONTON_CENSO_KB"); kb != nullptr && kb[0] != '\0') {
		const unsigned long long k = std::strtoull(kb, nullptr, 10);
		if (k >= 16 && k <= 65536) SampleBytes() = static_cast<uint64_t>(k) << 10u;
	}
	g_table  = static_cast<Note*>(VirtualAlloc(nullptr, sizeof(Note) * TableSlots, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	g_filter = static_cast<std::atomic<uint16_t>*>(
	    VirtualAlloc(nullptr, sizeof(uint16_t) << FilterBits, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	if (g_table == nullptr || g_filter == nullptr) return;
	OnFlag().store(true, std::memory_order_release);
	std::printf("[monton-censo] ON: new muestreado 1 cada %llu KiB por llamador (KYTY_MONTON_CENSO_KB), driver Vulkan por ambito %s; "
	            "linea cada 30 s en su hilo de prioridad minima; sin HeapSummary/HeapWalk\n",
	            static_cast<unsigned long long>(SampleBytes() >> 10u),
	            EnvIs("KYTY_MONTON_CENSO", '1') && !EnvIs("KYTY_MONTON_CENSO_VK", '0') ? "SI (KYTY_MONTON_CENSO=1, al crear el dispositivo)" : "no (solo con KYTY_MONTON_CENSO=1)");
	std::fflush(stdout);
	std::thread([] {
		SetThreadDescription(GetCurrentThread(), L"Kyty.MontonCenso");
		(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
		for (int s = 30;; s += 30) {
			std::this_thread::sleep_for(std::chrono::seconds(30));
			Line(s);
		}
	}).detach();
}

} // namespace MontonCenso
#endif
