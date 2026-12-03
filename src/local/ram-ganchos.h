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
#include "ram-dueno.h"
#include <atomic>
#include <cstdlib>
#include <cstdint>
#include <initializer_list>

namespace RamGanchos {

using HeapAllocFn     = void*(WINAPI*)(HANDLE, DWORD, SIZE_T);
using HeapReAllocFn   = void*(WINAPI*)(HANDLE, DWORD, void*, SIZE_T);
using VirtualAllocFn  = void*(WINAPI*)(void*, SIZE_T, DWORD, DWORD);
using VirtualAllocExFn = void*(WINAPI*)(HANDLE, void*, SIZE_T, DWORD, DWORD);
using VirtualAlloc2Fn = void*(WINAPI*)(HANDLE, void*, SIZE_T, ULONG, ULONG, void*, ULONG);
using NtAllocFn       = LONG(NTAPI*)(HANDLE, void**, ULONG_PTR, SIZE_T*, ULONG, ULONG);

inline HeapAllocFn      g_heap_alloc   = nullptr;
inline HeapReAllocFn    g_heap_realloc = nullptr;
inline VirtualAllocFn   g_va           = nullptr;
inline VirtualAllocExFn g_va_ex        = nullptr;
inline VirtualAlloc2Fn  g_va2          = nullptr;
inline NtAllocFn        g_nt_alloc     = nullptr;
inline std::atomic<int> g_patched {0}; // import slots pointed at a hook so far
inline bool             g_on = false;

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
	return p;
}
inline void* WINAPI HookHeapReAlloc(HANDLE heap, DWORD flags, void* old, SIZE_T size) {
	void* p = g_heap_realloc(heap, flags, old, size);
	if (size >= RamDueno::MinBytes && p != nullptr) Note(RamDueno::KindHeap, p, size);
	return p;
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
inline Target  g_targets[6] {};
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
