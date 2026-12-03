#pragma once
// (ram-diag2) Who asks for the big blocks the "[ram-emu]" line calls "desconocido": with KYTY_RAM_DIAG=1 the import
// slots (IAT) of every loaded module but ntdll / kernel32 / KernelBase that point at HeapAlloc / RtlAllocateHeap,
// HeapReAlloc / RtlReAllocateHeap, VirtualAlloc, VirtualAllocEx, VirtualAlloc2 or NtAllocateVirtualMemory /
// ZwAllocateVirtualMemory are pointed at a thin hook (malloc / _aligned_malloc / realloc of the C runtime, the NVIDIA
// driver's own heap and reservations, Streamline, the Vulkan loader...). A heap block of 1 MiB or more, or a
// reservation of 1 MiB or more, is noted with four return addresses (RtlCaptureStackBackTrace) in a lock-free ring
// (ram-dueno.h); "[ram-emu]" names it "heap@<module>+0x<rva>" / "virtual@<module>+0x<rva>" after the first frame
// outside the C runtime and the system. Cost: smaller blocks pay one compare; nothing is locked, nothing is searched.
// Modules loaded later (the driver at vkCreateInstance) are patched when the loader announces them
// (LdrRegisterDllNotification, after their imports are bound) and again at every "[ram-emu]" line. A slot is patched only
// while it still holds the system function (another hook of the emulator in the same slot is left alone).
// (ram-diag3) Only with KYTY_RAM_GANCHOS=1 (a mode of its own, RAM-DUENOS.cmd): KYTY_RAM_DIAG=1 alone leaves them out,
// so a render measurement with the RAM line never carries them (log 101710: base 14.4 ms against 13.6). The exe's own
// slots are never patched: the guardian (memory.cpp, KYTY_GUARDIAN) keeps its set of reservations through them and
// patches only slots that still hold the system function (in log 101710 these hooks, put first, took them from it).
// Not seen: memory the kernel maps into the process on its own (the GPU driver's system-memory allocations made through
// D3DKMT); "[ram-emu-bloque]" tells those apart with VirtualQuery and the working-set flags (Locked).
#include <windows.h>
#include <psapi.h>
#include <intrin.h>
#include "ram-dueno.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include <algorithm>

namespace RamGanchos {

using HeapAllocFn     = void*(WINAPI*)(HANDLE, DWORD, SIZE_T);
using HeapReAllocFn   = void*(WINAPI*)(HANDLE, DWORD, void*, SIZE_T);
using HeapFreeFn      = BOOL(WINAPI*)(HANDLE, DWORD, void*);
using VirtualAllocFn  = void*(WINAPI*)(void*, SIZE_T, DWORD, DWORD);
using VirtualAllocExFn = void*(WINAPI*)(HANDLE, void*, SIZE_T, DWORD, DWORD);
using VirtualAlloc2Fn = void*(WINAPI*)(HANDLE, void*, SIZE_T, ULONG, ULONG, void*, ULONG);
using NtAllocFn       = LONG(NTAPI*)(HANDLE, void**, ULONG_PTR, SIZE_T*, ULONG, ULONG);

inline HeapAllocFn      g_heap_alloc   = nullptr;
inline HeapReAllocFn    g_heap_realloc = nullptr;
inline HeapFreeFn       g_heap_free    = nullptr; // (monton-modulos)
inline VirtualAllocFn   g_va           = nullptr;
inline VirtualAllocExFn g_va_ex        = nullptr;
inline VirtualAlloc2Fn  g_va2          = nullptr;
inline NtAllocFn        g_nt_alloc     = nullptr;
inline std::atomic<int> g_patched {0}; // import slots pointed at a hook so far
inline bool             g_on = false;

// (monton-modulos, 12-03) KYTY_RAM_GANCHOS=1: who holds the C++ heap's in-use bytes that the new census
// (monton-censo.h) does not see. Logs 20261203 (16 GB: [ram-emu] "1-64 MiB desconocido" 751-930 MiB in RAM = the
// Segment Heap's segments, ram-monton; HeapSummary 12-02: 1.64-1.73 GB in use) against new sampled 615-1068 MiB: ~0.6-1.1
// GB is malloc / HeapAlloc of some module. Same sampling as monton-censo (one note per KYTY_RAM_GANCHOS_KB, 256 KiB by
// default, of the bytes each thread asks through the hooked HeapAlloc / HeapReAlloc), with six return addresses; the
// hooked HeapFree takes a note out. Every 30 s "[monton-modulos]": live MiB by owner module (the first frame outside
// ntdll / kernel32 / KernelBase / the C runtimes) and the 16 largest owners (module+rva). The exe's own new / malloc go
// through ucrtbase's slots: "Demon's Souls.exe" = new + malloc of the emulator (monton-censo names its callers).
// Cost: only in this mode (each heap call one thread-local subtraction; a noted one ~1 us; each free one hash and one
// load). Never on in a render measurement.
namespace HeapCenso {
struct Note {
	uint64_t ptr, weight, frames[6];
};
constexpr uint32_t TableBits  = 17;
constexpr uint32_t TableSlots = 1u << TableBits;
constexpr uint32_t FilterBits = 18;
inline Note*                  g_table  = nullptr;
inline std::atomic<uint16_t>* g_filter = nullptr;
inline SRWLOCK                g_lock   = SRWLOCK_INIT;
inline uint32_t               g_used   = 0;
inline uint64_t               g_sample = uint64_t {256} << 10u;
inline std::atomic<bool>      g_on {false};
inline std::atomic<uint64_t>  g_noted {0}, g_freed {0}, g_dropped {0};
inline thread_local int64_t   t_left   = 0;
inline thread_local bool      t_ready  = false;
inline thread_local bool      t_inside = false;
inline uint32_t Hash(uint64_t p, uint32_t bits) { return static_cast<uint32_t>(((p >> 4u) * 0x9E3779B97F4A7C15ull) >> (64u - bits)); }
inline bool Insert(const Note& n) {
	if (g_used >= TableSlots - TableSlots / 8) return false;
	for (uint32_t i = Hash(n.ptr, TableBits);; i = (i + 1) & (TableSlots - 1)) {
		if (g_table[i].ptr == 0 || g_table[i].ptr == n.ptr) {
			if (g_table[i].ptr == 0) g_used++;
			else g_filter[Hash(n.ptr, FilterBits)].fetch_sub(1, std::memory_order_relaxed);
			g_table[i] = n;
			return true;
		}
	}
}
inline bool Erase(uint64_t ptr) {
	uint32_t i = Hash(ptr, TableBits);
	for (;; i = (i + 1) & (TableSlots - 1)) {
		if (g_table[i].ptr == 0) return false;
		if (g_table[i].ptr == ptr) break;
	}
	for (uint32_t j = i;;) {
		j = (j + 1) & (TableSlots - 1);
		if (g_table[j].ptr == 0) break;
		const uint32_t home = Hash(g_table[j].ptr, TableBits);
		if (((j - home) & (TableSlots - 1)) >= ((j - i) & (TableSlots - 1))) {
			g_table[i] = g_table[j];
			i          = j;
		}
	}
	g_table[i] = {};
	g_used--;
	return true;
}
__declspec(noinline) inline void Record(void* p, uint64_t weight) {
	t_inside = true;
	void*        f[6] {};
	const USHORT n = RtlCaptureStackBackTrace(2, 6, f, nullptr);
	Note         x {reinterpret_cast<uint64_t>(p), weight, {}};
	for (USHORT i = 0; i < n && i < 6; i++) x.frames[i] = reinterpret_cast<uint64_t>(f[i]);
	AcquireSRWLockExclusive(&g_lock);
	const bool ok = Insert(x);
	if (ok) g_filter[Hash(x.ptr, FilterBits)].fetch_add(1, std::memory_order_relaxed);
	ReleaseSRWLockExclusive(&g_lock);
	(ok ? g_noted : g_dropped).fetch_add(1, std::memory_order_relaxed);
	t_inside = false;
}
inline void OnAlloc(void* p, uint64_t size) {
	if (p == nullptr || t_inside || !g_on.load(std::memory_order_relaxed)) return;
	if (!t_ready) {
		t_ready = true;
		t_left  = static_cast<int64_t>(((GetCurrentThreadId() * 0x9E3779B97F4A7C15ull) ^ __rdtsc()) % g_sample) + 1;
	}
	t_left -= static_cast<int64_t>(size);
	if (t_left > 0) return;
	const auto    r     = static_cast<int64_t>(g_sample);
	const int64_t marks = -t_left / r + 1;
	t_left += marks * r;
	Record(p, static_cast<uint64_t>(marks * r));
}
inline void OnFree(void* p) {
	if (p == nullptr || !g_on.load(std::memory_order_relaxed)) return;
	const auto u = reinterpret_cast<uint64_t>(p);
	if (g_filter[Hash(u, FilterBits)].load(std::memory_order_relaxed) == 0) return;
	AcquireSRWLockExclusive(&g_lock);
	const bool found = Erase(u);
	if (found) g_filter[Hash(u, FilterBits)].fetch_sub(1, std::memory_order_relaxed);
	ReleaseSRWLockExclusive(&g_lock);
	if (found) g_freed.fetch_add(1, std::memory_order_relaxed);
}
// (The line's thread only.) Module of an address and whether it is the system's / a C runtime's.
struct Where {
	std::string module;
	uint64_t    rva    = 0;
	bool        system = false;
};
inline Where Resolve(uint64_t a, std::unordered_map<uint64_t, std::pair<std::string, bool>>& modules) {
	Where   w;
	HMODULE m = nullptr;
	if (a == 0 || GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
	                                 reinterpret_cast<LPCSTR>(a), &m) == 0) {
		w.module = "?";
		return w;
	}
	const auto base = reinterpret_cast<uint64_t>(m);
	auto       it   = modules.find(base);
	if (it == modules.end()) {
		char path[MAX_PATH] {};
		(void)GetModuleFileNameA(m, path, MAX_PATH);
		const char* name   = std::strrchr(path, '\\');
		name               = name != nullptr ? name + 1 : path;
		bool system        = false;
		for (const char* s: {"ntdll.dll", "kernel32.dll", "kernelbase.dll", "ucrtbase.dll", "ucrtbased.dll", "vcruntime140.dll",
		                     "vcruntime140_1.dll", "msvcp140.dll", "msvcrt.dll"})
			if (_stricmp(name, s) == 0) system = true;
		it = modules.emplace(base, std::make_pair(std::string(name), system)).first;
	}
	w.module = it->second.first;
	w.system = it->second.second;
	w.rva    = a - base;
	return w;
}
inline void Line(int seconds) {
	t_inside            = true;
	const auto   t0     = std::chrono::steady_clock::now();
	static Note* copy   = static_cast<Note*>(VirtualAlloc(nullptr, sizeof(Note) * TableSlots, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	if (copy == nullptr) {
		t_inside = false;
		return;
	}
	uint32_t n = 0;
	AcquireSRWLockShared(&g_lock);
	for (uint32_t i = 0; i < TableSlots; i++)
		if (g_table[i].ptr != 0) copy[n++] = g_table[i];
	ReleaseSRWLockShared(&g_lock);
	static std::unordered_map<uint64_t, std::pair<std::string, bool>> modules;
	std::unordered_map<std::string, uint64_t>                          by_module, by_owner;
	uint64_t                                                           live = 0;
	for (uint32_t i = 0; i < n; i++) {
		live += copy[i].weight;
		Where owner;
		owner.module = "?";
		for (uint64_t f: copy[i].frames) {
			if (f == 0) break;
			Where w = Resolve(f, modules);
			if (!w.system) {
				owner = w;
				break;
			}
		}
		by_module[owner.module] += copy[i].weight;
		char key[160];
		std::snprintf(key, sizeof(key), "%s+0x%llx", owner.module.c_str(), static_cast<unsigned long long>(owner.rva));
		by_owner[key] += copy[i].weight;
	}
	const auto sorted = [](const std::unordered_map<std::string, uint64_t>& m) {
		std::vector<std::pair<uint64_t, std::string>> v;
		for (const auto& [k, b]: m) v.emplace_back(b, k);
		std::sort(v.begin(), v.end(), std::greater<>());
		return v;
	};
	constexpr double MiB = 1024.0 * 1024.0;
	std::string      text;
	char             buf[256];
	std::snprintf(buf, sizeof(buf),
	              "[monton-modulos] %d s, MiB vivos de HeapAlloc/HeapReAlloc (muestreado 1 cada %llu KiB; notas %u, anotadas %llu, "
	              "liberadas %llu, perdidas %llu): total %.0f | por modulo:",
	              seconds, static_cast<unsigned long long>(g_sample >> 10u), n, static_cast<unsigned long long>(g_noted.load()),
	              static_cast<unsigned long long>(g_freed.load()), static_cast<unsigned long long>(g_dropped.load()), live / MiB);
	text += buf;
	for (const auto& [b, k]: sorted(by_module)) {
		std::snprintf(buf, sizeof(buf), " %s %.0f;", k.c_str(), b / MiB);
		text += buf;
	}
	text += " | mayores duenos:";
	const auto owners = sorted(by_owner);
	for (size_t i = 0; i < owners.size() && i < 16; i++) {
		std::snprintf(buf, sizeof(buf), " %s %.1f;", owners[i].second.c_str(), owners[i].first / MiB);
		text += buf;
	}
	std::snprintf(buf, sizeof(buf), " (%.1f ms)\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
	text += buf;
	std::fputs(text.c_str(), stdout);
	std::fflush(stdout);
	t_inside = false;
}
inline void Start() {
	if (const char* kb = std::getenv("KYTY_RAM_GANCHOS_KB"); kb != nullptr && kb[0] != '\0') {
		const unsigned long long k = std::strtoull(kb, nullptr, 10);
		if (k >= 16 && k <= 65536) g_sample = static_cast<uint64_t>(k) << 10u;
	}
	g_table  = static_cast<Note*>(VirtualAlloc(nullptr, sizeof(Note) * TableSlots, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	g_filter = static_cast<std::atomic<uint16_t>*>(VirtualAlloc(nullptr, sizeof(uint16_t) << FilterBits, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	if (g_table == nullptr || g_filter == nullptr) return;
	g_on.store(true, std::memory_order_release);
	std::printf("[monton-modulos] ON (KYTY_RAM_GANCHOS=1): HeapAlloc/HeapReAlloc/HeapFree de todos los modulos muestreados 1 cada %llu KiB "
	            "(KYTY_RAM_GANCHOS_KB); linea cada 30 s\n",
	            static_cast<unsigned long long>(g_sample >> 10u));
	std::fflush(stdout);
	std::thread([] {
		SetThreadDescription(GetCurrentThread(), L"Kyty.MontonModulos");
		(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
		for (int s = 30;; s += 30) {
			std::this_thread::sleep_for(std::chrono::seconds(30));
			Line(s);
		}
	}).detach();
}
} // namespace HeapCenso

// Skips itself and the hook: frame 0 is the code that called the system function.
__declspec(noinline) inline void Note(int kind, const void* p, uint64_t size) {
	void*        f[4] {};
	const USHORT n = RtlCaptureStackBackTrace(2, 4, f, nullptr);
	uint64_t     u[4] {reinterpret_cast<uint64_t>(f[0]), reinterpret_cast<uint64_t>(f[1]), reinterpret_cast<uint64_t>(f[2]),
                   reinterpret_cast<uint64_t>(f[3])};
	RamDueno::AddRing(kind, reinterpret_cast<uint64_t>(p), size, u, n);
}
inline bool Self(HANDLE process) { return process == nullptr || process == GetCurrentProcess() || GetProcessId(process) == GetCurrentProcessId(); }

inline void* WINAPI HookHeapAlloc(HANDLE heap, DWORD flags, SIZE_T size) {
	void* p = g_heap_alloc(heap, flags, size);
	if (size >= RamDueno::MinBytes && p != nullptr) Note(RamDueno::KindHeap, p, size);
	HeapCenso::OnAlloc(p, size); // (monton-modulos)
	return p;
}
inline void* WINAPI HookHeapReAlloc(HANDLE heap, DWORD flags, void* old, SIZE_T size) {
	void* p = g_heap_realloc(heap, flags, old, size);
	if (size >= RamDueno::MinBytes && p != nullptr) Note(RamDueno::KindHeap, p, size);
	if (p != nullptr) {
		HeapCenso::OnFree(old); // (monton-modulos: the old block's note out, the new one sampled)
		HeapCenso::OnAlloc(p, size);
	}
	return p;
}
inline BOOL WINAPI HookHeapFree(HANDLE heap, DWORD flags, void* p) {
	HeapCenso::OnFree(p); // (monton-modulos; before the free: the address may be handed out again at once)
	return g_heap_free(heap, flags, p);
}
// Only reservations (MEM_RESERVE, or a commit with no address, which reserves too): later commits inside them are the
// same block; the emulator's guest commits do not fill the ring.
inline void* WINAPI HookVirtualAlloc(void* address, SIZE_T size, DWORD type, DWORD protect) {
	void* p = g_va(address, size, type, protect);
	if (size >= RamDueno::MinBytes && p != nullptr && ((type & MEM_RESERVE) != 0 || address == nullptr)) Note(RamDueno::KindVirtual, p, size);
	return p;
}
inline void* WINAPI HookVirtualAllocEx(HANDLE process, void* address, SIZE_T size, DWORD type, DWORD protect) {
	void* p = g_va_ex(process, address, size, type, protect);
	if (size >= RamDueno::MinBytes && p != nullptr && ((type & MEM_RESERVE) != 0 || address == nullptr) && Self(process))
		Note(RamDueno::KindVirtual, p, size);
	return p;
}
inline void* WINAPI HookVirtualAlloc2(HANDLE process, void* address, SIZE_T size, ULONG type, ULONG protect, void* params, ULONG count) {
	void* p = g_va2(process, address, size, type, protect, params, count);
	if (size >= RamDueno::MinBytes && p != nullptr && ((type & MEM_RESERVE) != 0 || address == nullptr) && Self(process))
		Note(RamDueno::KindVirtual, p, size);
	return p;
}
inline LONG NTAPI HookNtAlloc(HANDLE process, void** base, ULONG_PTR zero_bits, SIZE_T* size, ULONG type, ULONG protect) {
	const bool reserve = (type & MEM_RESERVE) != 0 || (base != nullptr && *base == nullptr);
	const LONG status  = g_nt_alloc(process, base, zero_bits, size, type, protect);
	if (status >= 0 && reserve && base != nullptr && *base != nullptr && size != nullptr && *size >= RamDueno::MinBytes && Self(process))
		Note(RamDueno::KindVirtual, *base, *size);
	return status;
}

struct Target {
	void* address[6]; // the system function as an import slot holds it (kernel32 / KernelBase / ntdll exports)
	void* hook;
};
inline Target  g_targets[7] {};
inline int     g_target_n = 0;
inline HMODULE g_system[3] {};

inline void PatchModule(HMODULE module) {
	if (module == nullptr || module == g_system[0] || module == g_system[1] || module == g_system[2] || module == GetModuleHandleW(nullptr)) return;
	auto* base = reinterpret_cast<uint8_t*>(module);
	auto* dos  = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
	auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE) return;
	const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
	if (dir.VirtualAddress == 0 || dir.Size == 0) return;
	for (auto* desc = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); desc->Name != 0; ++desc) {
		if (desc->FirstThunk == 0) continue;
		for (auto* thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(base + desc->FirstThunk); thunk->u1.Function != 0; ++thunk) {
			void* const fn   = reinterpret_cast<void*>(thunk->u1.Function);
			void*       hook = nullptr;
			for (int t = 0; t < g_target_n && hook == nullptr; t++)
				for (void* a: g_targets[t].address)
					if (a != nullptr && a == fn) {
						hook = g_targets[t].hook;
						break;
					}
			if (hook == nullptr) continue;
			DWORD old = 0;
			if (VirtualProtect(&thunk->u1.Function, sizeof(thunk->u1.Function), PAGE_READWRITE, &old) == 0) continue;
			InterlockedExchangePointer(reinterpret_cast<void* volatile*>(&thunk->u1.Function), hook);
			DWORD ignored = 0;
			VirtualProtect(&thunk->u1.Function, sizeof(thunk->u1.Function), old, &ignored);
			g_patched.fetch_add(1, std::memory_order_relaxed);
		}
	}
}

// Every loaded module (again at each "[ram-emu]" line: modules loaded since, slots bound late).
inline void PatchAll() {
	if (!g_on) return;
	HMODULE mods[1024];
	DWORD   need = 0;
	if (K32EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &need) == 0) return;
	const DWORD n = need / sizeof(HMODULE) < 1024 ? need / sizeof(HMODULE) : 1024;
	for (DWORD i = 0; i < n; i++) PatchModule(mods[i]);
}

struct DllLoaded { // LDR_DLL_LOADED_NOTIFICATION_DATA
	ULONG       flags;
	const void* full_name;
	const void* base_name;
	void*       base;
	ULONG       size;
};
inline VOID CALLBACK OnDll(ULONG reason, const void* data, void* /*context*/) {
	if (reason == 1 && data != nullptr) PatchModule(static_cast<HMODULE>(static_cast<const DllLoaded*>(data)->base));
}

inline void Install() {
	static bool done = false;
	if (done) return;
	done = true;
	if (const char* v = std::getenv("KYTY_RAM_GANCHOS"); v == nullptr || v[0] != '1') return;
	g_system[0] = GetModuleHandleW(L"ntdll.dll");
	g_system[1] = GetModuleHandleW(L"kernel32.dll");
	g_system[2] = GetModuleHandleW(L"KernelBase.dll");
	if (g_system[0] == nullptr) return;
	const auto proc = [](HMODULE m, const char* name) -> void* {
		return m != nullptr ? reinterpret_cast<void*>(GetProcAddress(m, name)) : nullptr;
	};
	const auto real = [&](const char* name) -> void* {
		void* p = proc(g_system[2], name);
		return p != nullptr ? p : proc(g_system[1], name);
	};
	g_heap_alloc   = reinterpret_cast<HeapAllocFn>(proc(g_system[0], "RtlAllocateHeap"));
	g_heap_realloc = reinterpret_cast<HeapReAllocFn>(proc(g_system[0], "RtlReAllocateHeap"));
	g_heap_free    = reinterpret_cast<HeapFreeFn>(proc(g_system[0], "RtlFreeHeap"));
	g_va           = reinterpret_cast<VirtualAllocFn>(real("VirtualAlloc"));
	g_va_ex        = reinterpret_cast<VirtualAllocExFn>(real("VirtualAllocEx"));
	g_va2          = reinterpret_cast<VirtualAlloc2Fn>(real("VirtualAlloc2"));
	g_nt_alloc     = reinterpret_cast<NtAllocFn>(proc(g_system[0], "NtAllocateVirtualMemory"));
	const auto add = [&](void* original, void* hook, const char* a, const char* b) {
		if (original == nullptr) return;
		Target& t = g_targets[g_target_n++];
		t         = {};
		t.hook    = hook;
		int k     = 0;
		for (const char* name: {a, b})
			if (name != nullptr)
				for (HMODULE m: g_system)
					if (void* p = proc(m, name); p != nullptr && k < 6) t.address[k++] = p;
	};
	add(reinterpret_cast<void*>(g_heap_alloc), reinterpret_cast<void*>(&HookHeapAlloc), "HeapAlloc", "RtlAllocateHeap");
	add(reinterpret_cast<void*>(g_heap_realloc), reinterpret_cast<void*>(&HookHeapReAlloc), "HeapReAlloc", "RtlReAllocateHeap");
	// (monton-modulos) Its census first: a free hooked before the tables exist would read them.
	HeapCenso::Start();
	if (HeapCenso::g_on.load(std::memory_order_relaxed))
		add(reinterpret_cast<void*>(g_heap_free), reinterpret_cast<void*>(&HookHeapFree), "HeapFree", "RtlFreeHeap");
	add(reinterpret_cast<void*>(g_va), reinterpret_cast<void*>(&HookVirtualAlloc), "VirtualAlloc", nullptr);
	add(reinterpret_cast<void*>(g_va_ex), reinterpret_cast<void*>(&HookVirtualAllocEx), "VirtualAllocEx", nullptr);
	add(reinterpret_cast<void*>(g_va2), reinterpret_cast<void*>(&HookVirtualAlloc2), "VirtualAlloc2", nullptr);
	add(reinterpret_cast<void*>(g_nt_alloc), reinterpret_cast<void*>(&HookNtAlloc), "NtAllocateVirtualMemory", "ZwAllocateVirtualMemory");
	g_on = true;
	using Register = LONG(NTAPI*)(ULONG, VOID(CALLBACK*)(ULONG, const void*, void*), void*, void**);
	if (auto reg = reinterpret_cast<Register>(proc(g_system[0], "LdrRegisterDllNotification")); reg != nullptr) {
		static void* cookie = nullptr;
		(void)reg(0, &OnDll, nullptr, &cookie);
	}
	PatchAll();
}

} // namespace RamGanchos
