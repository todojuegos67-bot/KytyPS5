#pragma once
// (FRAME-NATIVO2 v16, =6) GUARDIA UNICA de los arenas DefaultTagg importados (VK_EXT_external_memory_host).
//
// Por que: un arena importado lo lee la GPU por sus PAGINAS FISICAS, fijadas por el driver al importar. Lo que puede tumbar
// la GPU (pérdida de dispositivo) es que esas paginas cambien o desaparezcan bajo la importacion: MEM_DECOMMIT / MEM_RELEASE
// (VirtualFree), MEM_RESET (VirtualAlloc/VirtualAlloc2), DiscardVirtualMemory / OfferVirtualMemory
// (NtSetInformationVirtualMemory) o UnmapViewOfFile. Log 20261207-062550-310 (77eca39): "Device fault" un fotograma despues
// de "arena 2 importado", con [ram16] devolviendo "bloques libres del juego" (DemonsSoulsPageFree decommit) en ese momento.
// v15b puso SkipPinned en 8 llamadores conocidos; cualquier sistema nuevo (o uno olvidado) podia volver a hacerlo.
//
// Ahora la comprobacion esta en UN punto por debajo de todos: los stubs de ntdll (NtProtectVirtualMemory,
// NtFreeVirtualMemory, NtAllocateVirtualMemory(Ex), NtUnmapViewOfSection(Ex), NtSetInformationVirtualMemory). Todo
// VirtualProtect / VirtualFree / VirtualAlloc(MEM_RESET) / DiscardVirtualMemory / UnmapViewOfFile del proceso pasa por
// ellos (incluidos los ganchos IAT del guardian, de lazy-commit y ram-ganchos, que acaban en KernelBase -> ntdll, y los
// punteros sacados con GetProcAddress). Si el rango toca un arena importado (o excluido, en pleno import):
//   - decommit / release / reset / discard / offer / unmap: NO se hace (todo o nada) y devuelve STATUS_ACCESS_DENIED
//     (el llamador ve un fallo y no cree haber devuelto la memoria: estado coherente). Contado.
//   - proteccion: RW / RWX pasa siempre (es lo que el import necesita). Cualquier otra proteccion pasa SOLO si ninguna de
//     sus paginas esta en un granulo que la GPU lee en vivo desde el arena (bloques de solo lectura sin vigilar, RoAll);
//     sobre los bloques vigilados (los que van por la cache, incluidos los que escribe la GPU: tag 41) la vigilancia
//     sigue como siempre. Si alguna pagina cae en un granulo leido en vivo: nada (todo o nada) y STATUS_ACCESS_DENIED.
// Sin la guardia instalada NO se importa ningun arena (bufferCache.cpp, FrameNativo2Import).
// La auditoria (Audit, cada informe) recorre con VirtualQuery los arenas importados: bytes sin comprometer y bytes no-RW
// dentro de granulos leidos en vivo. Deben ser 0 siempre: son los efectivos.
#include "local/frame-nativo2.h"

#include <atomic>
#include <cstdint>
#include <cstring>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#endif

namespace ArenaPin {

// Intentos evitados (deben ser > 0 si algun sistema lo intenta; el arena sigue intacto).
inline std::atomic<uint64_t> g_protect {0}, g_reset {0}, g_decommit {0}, g_release {0}, g_unmap {0}, g_info {0}, g_commit {0};
inline std::atomic<uint64_t> g_protect_ok {0}; // protecciones permitidas dentro de un arena (bloques vigilados por la cache)
inline std::atomic<uint64_t> g_guest_free {0}; // liberaciones/unmap denegadas (v16b: solo si la retirada no llego a tiempo)
inline std::atomic<uint64_t> g_no_guard {0};   // imports rechazados por no tener la guardia
inline std::atomic<int>      g_installed {0};  // 1 instalada, -1 fallo (motivo en g_why)
inline const char*           g_why = "sin intentar";
// Auditoria (efectivos): deben ser 0.
inline std::atomic<uint64_t> g_audit_uncommitted {0}, g_audit_bad_prot {0}, g_audits {0};

[[nodiscard]] inline bool Installed() noexcept { return g_installed.load(std::memory_order_acquire) == 1; }

// Algun arena fijado (importado o en pleno import). Barato: con =6 apagado no hay ninguno.
[[nodiscard]] inline bool AnyPinned() noexcept {
	if (FrameNativo2::g_imported_count.load(std::memory_order_relaxed) > 0 || FrameNativo2::AnyExcluded()) return true;
	for (int i = 0; i < FrameNativo2::kArenas; ++i) // (v16b: retirandose, la GPU aun puede leerlo)
		if (FrameNativo2::g_retire[i].load(std::memory_order_acquire) == 1) return true;
	return false;
}

// Algun granulo de [lo, hi) que la GPU lee en vivo (bloque de solo lectura sin vigilar) dentro de un arena fijado.
[[nodiscard]] inline bool TouchesLiveRead(uint64_t lo, uint64_t hi) noexcept {
	if (hi <= lo) return false;
	for (int i = 0; i < FrameNativo2::kArenas; ++i) {
		const uint64_t b = FrameNativo2::g_base[i].load(std::memory_order_acquire);
		if (b == 0) continue;
		const uint64_t e = b + FrameNativo2::kArenaSize;
		if (hi <= b || lo >= e) continue;
		if (!FrameNativo2::g_imported[i].load(std::memory_order_acquire) && !FrameNativo2::g_excluded[i].load(std::memory_order_acquire) &&
		    FrameNativo2::g_retire[i].load(std::memory_order_acquire) != 1)
			continue;
		const uint64_t a = lo > b ? lo : b, z = hi < e ? hi : e;
		for (uint64_t g = a >> FrameNativo2::kRoShift; g <= (z - 1) >> FrameNativo2::kRoShift; ++g)
			if (FrameNativo2::RoGranuleUnwatched(g)) return true;
	}
	return false;
}

[[nodiscard]] inline bool ProtRw(unsigned long prot) noexcept {
	const unsigned long p = prot & 0xffu;
	return (p == 0x04u /*PAGE_READWRITE*/ || p == 0x40u /*PAGE_EXECUTE_READWRITE*/) && (prot & 0x700u) == 0; // sin GUARD/NOCACHE/WC
}

#if defined(_WIN32)
using Status = LONG;
constexpr Status kOk     = 0;
constexpr Status kDenied = static_cast<Status>(0xC0000022L); // STATUS_ACCESS_DENIED

using ProtectFn = Status(NTAPI*)(HANDLE, PVOID*, PSIZE_T, ULONG, PULONG);
using FreeFn    = Status(NTAPI*)(HANDLE, PVOID*, PSIZE_T, ULONG);
using AllocFn   = Status(NTAPI*)(HANDLE, PVOID*, ULONG_PTR, PSIZE_T, ULONG, ULONG);
using AllocExFn = Status(NTAPI*)(HANDLE, PVOID*, PSIZE_T, ULONG, ULONG, PVOID, ULONG);
using UnmapFn   = Status(NTAPI*)(HANDLE, PVOID);
using UnmapExFn = Status(NTAPI*)(HANDLE, PVOID, ULONG);
using InfoFn    = Status(NTAPI*)(HANDLE, int, ULONG_PTR, PVOID, PVOID, ULONG);
struct RangeEntry {
	PVOID  address;
	SIZE_T bytes;
};

inline ProtectFn g_nt_protect  = nullptr;
inline FreeFn    g_nt_free     = nullptr;
inline AllocFn   g_nt_alloc    = nullptr;
inline AllocExFn g_nt_alloc_ex = nullptr;
inline UnmapFn   g_nt_unmap    = nullptr;
inline UnmapExFn g_nt_unmap_ex = nullptr;
inline InfoFn    g_nt_info     = nullptr;

[[nodiscard]] inline bool Self(HANDLE h) noexcept {
	return h == reinterpret_cast<HANDLE>(static_cast<intptr_t>(-1)) || GetProcessId(h) == GetCurrentProcessId();
}
// [lo, hi) de la reserva/vista que contiene a (VirtualQuery = NtQueryVirtualMemory, no enganchado).
[[nodiscard]] inline bool Extent(uint64_t a, uint64_t* lo, uint64_t* hi) noexcept {
	MEMORY_BASIC_INFORMATION info {};
	if (VirtualQuery(reinterpret_cast<const void*>(a), &info, sizeof(info)) != sizeof(info) || info.AllocationBase == nullptr) return false;
	const auto base = reinterpret_cast<uint64_t>(info.AllocationBase);
	uint64_t   at   = base;
	for (int n = 0; n < (1 << 16); ++n) {
		MEMORY_BASIC_INFORMATION r {};
		if (VirtualQuery(reinterpret_cast<const void*>(at), &r, sizeof(r)) != sizeof(r) || r.AllocationBase != info.AllocationBase) break;
		at = reinterpret_cast<uint64_t>(r.BaseAddress) + r.RegionSize;
	}
	*lo = base;
	*hi = at;
	return at > base;
}
[[nodiscard]] inline bool PinnedRange(uint64_t lo, uint64_t hi) noexcept { return hi > lo && FrameNativo2::Pinned(lo, hi - lo); }

inline Status NTAPI HookProtect(HANDLE h, PVOID* base, PSIZE_T size, ULONG prot, PULONG old) {
	if (base != nullptr && size != nullptr && !ProtRw(prot) && AnyPinned() && Self(h)) {
		const uint64_t lo = reinterpret_cast<uint64_t>(*base) & ~uint64_t {0xfff};
		const uint64_t hi = (reinterpret_cast<uint64_t>(*base) + (*size == 0 ? 1 : *size) + 0xfff) & ~uint64_t {0xfff};
		if (PinnedRange(lo, hi)) {
			if (TouchesLiveRead(lo, hi)) {
				g_protect.fetch_add(1, std::memory_order_relaxed);
				return kDenied;
			}
			g_protect_ok.fetch_add(1, std::memory_order_relaxed);
		}
	}
	return g_nt_protect(h, base, size, prot, old);
}
inline Status NTAPI HookFree(HANDLE h, PVOID* base, PSIZE_T size, ULONG type) {
	if (base != nullptr && size != nullptr && AnyPinned() && Self(h)) {
		const uint64_t a  = reinterpret_cast<uint64_t>(*base);
		uint64_t       lo = a & ~uint64_t {0xfff}, hi = (a + *size + 0xfff) & ~uint64_t {0xfff};
		if (*size == 0 || (type & MEM_RELEASE) != 0) {
			uint64_t elo = 0, ehi = 0;
			if (Extent(a, &elo, &ehi)) {
				if ((type & MEM_RELEASE) != 0) lo = elo; // (MEM_RELEASE suelta la reserva o vista entera)
				if (*size == 0 || (type & MEM_RELEASE) != 0) hi = ehi > hi ? ehi : hi;
			} else if (*size == 0) {
				hi = lo + 0x1000;
			}
		}
		if (PinnedRange(lo, hi)) {
			((type & MEM_RELEASE) != 0 ? g_release : g_decommit).fetch_add(1, std::memory_order_relaxed);
			g_guest_free.fetch_add((type & MEM_RELEASE) != 0 ? 1 : 0, std::memory_order_relaxed);
			return kDenied;
		}
	}
	return g_nt_free(h, base, size, type);
}
// MEM_RESET sobre un arena fijado; o un MEM_COMMIT no-RW (un cambio de proteccion) sobre granulos leidos en vivo.
[[nodiscard]] inline bool AllocDenied(HANDLE h, PVOID* base, PSIZE_T size, ULONG type, ULONG prot) noexcept {
	if (base == nullptr || *base == nullptr || size == nullptr || !AnyPinned() || !Self(h)) return false;
	const bool reset  = (type & MEM_RESET) != 0;
	const bool commit = (type & MEM_COMMIT) != 0 && !ProtRw(prot);
	if (!reset && !commit) return false;
	const uint64_t a  = reinterpret_cast<uint64_t>(*base);
	const uint64_t lo = a & ~uint64_t {0xfff}, hi = (a + (*size == 0 ? 1 : *size) + 0xfff) & ~uint64_t {0xfff};
	if (!PinnedRange(lo, hi)) return false;
	if (!reset && !TouchesLiveRead(lo, hi)) return false; // (commit no-RW sobre bloques vigilados: como una proteccion permitida)
	(reset ? g_reset : g_commit).fetch_add(1, std::memory_order_relaxed);
	return true;
}
inline Status NTAPI HookAlloc(HANDLE h, PVOID* base, ULONG_PTR zero, PSIZE_T size, ULONG type, ULONG prot) {
	if (AllocDenied(h, base, size, type, prot)) return kDenied;
	return g_nt_alloc(h, base, zero, size, type, prot);
}
inline Status NTAPI HookAllocEx(HANDLE h, PVOID* base, PSIZE_T size, ULONG type, ULONG prot, PVOID ext, ULONG n) {
	if (AllocDenied(h, base, size, type, prot)) return kDenied;
	return g_nt_alloc_ex(h, base, size, type, prot, ext, n);
}
[[nodiscard]] inline bool UnmapDenied(HANDLE h, PVOID base) noexcept {
	if (base == nullptr || !AnyPinned() || !Self(h)) return false;
	uint64_t lo = 0, hi = 0;
	if (!Extent(reinterpret_cast<uint64_t>(base), &lo, &hi) || !PinnedRange(lo, hi)) return false;
	g_unmap.fetch_add(1, std::memory_order_relaxed);
	g_guest_free.fetch_add(1, std::memory_order_relaxed);
	return true;
}
inline Status NTAPI HookUnmap(HANDLE h, PVOID base) { return UnmapDenied(h, base) ? kDenied : g_nt_unmap(h, base); }
inline Status NTAPI HookUnmapEx(HANDLE h, PVOID base, ULONG f) { return UnmapDenied(h, base) ? kDenied : g_nt_unmap_ex(h, base, f); }
// Clases 0 (prefetch) y 1 (prioridad de pagina) no tocan las paginas; las demas (offer/discard/...) sobre un arena: no.
inline Status NTAPI HookInfo(HANDLE h, int cls, ULONG_PTR n, PVOID entries, PVOID info, ULONG len) {
	if (cls > 1 && entries != nullptr && AnyPinned() && Self(h)) {
		const auto* e = static_cast<const RangeEntry*>(entries);
		for (ULONG_PTR k = 0; k < n && k < 4096; ++k) {
			const uint64_t a = reinterpret_cast<uint64_t>(e[k].address);
			if (PinnedRange(a & ~uint64_t {0xfff}, (a + e[k].bytes + 0xfff) & ~uint64_t {0xfff})) {
				g_info.fetch_add(1, std::memory_order_relaxed);
				return kDenied;
			}
		}
	}
	return g_nt_info(h, cls, n, entries, info, len);
}

// Stub de llamada al sistema de ntdll x64 (Windows 10/11):
//   4C 8B D1            mov r10, rcx
//   B8 nn nn nn nn      mov eax, numero
//   F6 04 25 08 03 FE 7F 01  test byte ptr [7FFE0308h], 1
//   75 03 / 0F 05 / C3 / CD 2E / C3
// Se sustituyen los 12 primeros bytes por "mov rax, gancho; jmp rax". El original: un trampolin propio
// "mov r10, rcx; mov eax, numero; syscall; ret" (el mismo camino que toma el stub en x64 sin la bandera de int 2e).
struct Target {
	const char* name;
	void*       hook;
	void**      real;
	bool        required;
	uint8_t*    stub = nullptr;
	uint32_t    number = 0;
};

// Una vez, antes del primer import (InstallFrameNativo2 al cargar el eboot; FrameNativo2Import otra vez, sin efecto).
// Con todos los demas hilos del proceso suspendidos y ninguno dentro de los 16 bytes que se cambian.
inline bool Install() noexcept {
	static std::atomic<int> once {0};
	int expected = 0;
	if (!once.compare_exchange_strong(expected, 1, std::memory_order_acq_rel)) {
		while (g_installed.load(std::memory_order_acquire) == 0) Sleep(0);
		return Installed();
	}
	const auto fail = [](const char* why) {
		g_why = why;
		g_installed.store(-1, std::memory_order_release);
		std::printf("[frame-nativo2] GUARDIA de arenas NO instalada: %s -> no se importa ningun arena (=6 queda como el camino normal)\n", why);
		std::fflush(stdout);
		return false;
	};
	HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
	if (ntdll == nullptr) return fail("sin ntdll");
	Target targets[] = {
	    {"NtProtectVirtualMemory", reinterpret_cast<void*>(&HookProtect), reinterpret_cast<void**>(&g_nt_protect), true},
	    {"NtFreeVirtualMemory", reinterpret_cast<void*>(&HookFree), reinterpret_cast<void**>(&g_nt_free), true},
	    {"NtAllocateVirtualMemory", reinterpret_cast<void*>(&HookAlloc), reinterpret_cast<void**>(&g_nt_alloc), true},
	    {"NtAllocateVirtualMemoryEx", reinterpret_cast<void*>(&HookAllocEx), reinterpret_cast<void**>(&g_nt_alloc_ex), false},
	    {"NtUnmapViewOfSection", reinterpret_cast<void*>(&HookUnmap), reinterpret_cast<void**>(&g_nt_unmap), true},
	    {"NtUnmapViewOfSectionEx", reinterpret_cast<void*>(&HookUnmapEx), reinterpret_cast<void**>(&g_nt_unmap_ex), false},
	    {"NtSetInformationVirtualMemory", reinterpret_cast<void*>(&HookInfo), reinterpret_cast<void**>(&g_nt_info), false},
	};
	constexpr int kN = static_cast<int>(sizeof(targets) / sizeof(targets[0]));
	// 1) Validar TODOS los stubs antes de tocar nada (uno ya enganchado por otro programa: no se instala ninguno).
	for (auto& t: targets) {
		auto* p = reinterpret_cast<uint8_t*>(reinterpret_cast<void*>(GetProcAddress(ntdll, t.name)));
		if (p == nullptr) {
			if (t.required) return fail(t.name);
			continue; // (no existe en este Windows: nadie puede llamarla)
		}
		static const uint8_t head[3] = {0x4C, 0x8B, 0xD1};
		static const uint8_t test[8] = {0xF6, 0x04, 0x25, 0x08, 0x03, 0xFE, 0x7F, 0x01};
		if (std::memcmp(p, head, 3) != 0 || p[3] != 0xB8 || std::memcmp(p + 8, test, 8) != 0 ||
		    (reinterpret_cast<uintptr_t>(p) & 15u) != 0)
			return fail("un stub de ntdll no tiene la forma esperada (otro gancho?)");
		std::memcpy(&t.number, p + 4, 4);
		t.stub = p;
	}
	// 2) Trampolines (16 B por funcion) en una pagina propia, despues solo lectura y ejecucion.
	auto* tramp = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	if (tramp == nullptr) return fail("sin memoria para los trampolines");
	for (int k = 0; k < kN; ++k) {
		if (targets[k].stub == nullptr) continue;
		uint8_t* q = tramp + k * 16;
		const uint8_t code[11] = {0x4C, 0x8B, 0xD1, 0xB8, 0, 0, 0, 0, 0x0F, 0x05, 0xC3};
		std::memcpy(q, code, sizeof(code));
		std::memcpy(q + 4, &targets[k].number, 4);
		*targets[k].real = q;
	}
	DWORD old = 0;
	if (VirtualProtect(tramp, 0x1000, PAGE_EXECUTE_READ, &old) == 0) return fail("VirtualProtect de los trampolines");
	FlushInstructionCache(GetCurrentProcess(), tramp, 0x1000);
	// 3) Stubs escribibles (aun sin enganchar: estas llamadas van por el camino original).
	DWORD prot_old[kN] {};
	for (int k = 0; k < kN; ++k)
		if (targets[k].stub != nullptr && VirtualProtect(targets[k].stub, 16, PAGE_EXECUTE_READWRITE, &prot_old[k]) == 0)
			return fail("VirtualProtect de ntdll");
	// 4) Suspender los demas hilos; si alguno esta dentro de los 16 bytes de un stub, reanudar y repetir.
	std::vector<HANDLE> held;
	held.reserve(8192); // (nada de memoria del monton con hilos suspendidos: podrian tener su cerrojo)
	const DWORD self = GetCurrentThreadId(), pid = GetCurrentProcessId();
	bool        done = false;
	for (int attempt = 0; attempt < 200 && !done; ++attempt) {
		HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
		if (snap == INVALID_HANDLE_VALUE) break;
		bool          inside = false;
		THREADENTRY32 te {};
		te.dwSize = sizeof(te);
		for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
			if (te.th32OwnerProcessID != pid || te.th32ThreadID == self || held.size() >= held.capacity()) continue;
			HANDLE t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
			if (t == nullptr) continue;
			if (SuspendThread(t) == static_cast<DWORD>(-1)) {
				CloseHandle(t);
				continue;
			}
			held.push_back(t);
			CONTEXT ctx {};
			ctx.ContextFlags = CONTEXT_CONTROL;
			if (GetThreadContext(t, &ctx) != 0) { // (tambien obliga a que la suspension se complete)
				for (const auto& tg: targets)
					if (tg.stub != nullptr && ctx.Rip >= reinterpret_cast<DWORD64>(tg.stub) && ctx.Rip < reinterpret_cast<DWORD64>(tg.stub) + 16)
						inside = true;
			} else {
				inside = true; // (sin contexto no se puede asegurar)
			}
		}
		CloseHandle(snap);
		if (!inside) {
			for (const auto& tg: targets) {
				if (tg.stub == nullptr) continue;
				uint8_t patch[12] = {0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0}; // mov rax, imm64; jmp rax
				const auto hook   = reinterpret_cast<uint64_t>(tg.hook);
				std::memcpy(patch + 2, &hook, 8);
				std::memcpy(tg.stub, patch, sizeof(patch));
			}
			FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
			done = true;
		}
		for (HANDLE t: held) {
			ResumeThread(t);
			CloseHandle(t);
		}
		held.clear();
		if (!done) Sleep(1);
	}
	for (int k = 0; k < kN; ++k) {
		DWORD dummy = 0;
		if (targets[k].stub != nullptr) VirtualProtect(targets[k].stub, 16, prot_old[k], &dummy);
	}
	if (!done) return fail("un hilo seguia dentro de un stub de ntdll (200 intentos)");
	g_why = "instalada";
	g_installed.store(1, std::memory_order_release);
	std::printf("[frame-nativo2] GUARDIA de arenas instalada en ntdll (NtProtect/NtFree/NtAllocate%s/NtUnmapViewOfSection%s%s): "
	            "ningun decommit, reset, discard, unmap ni proteccion sobre lo que la GPU lee en vivo de un arena importado\n",
	            g_nt_alloc_ex != nullptr ? "(Ex)" : "", g_nt_unmap_ex != nullptr ? "(Ex)" : "",
	            g_nt_info != nullptr ? "/NtSetInformationVirtualMemory" : "");
	std::fflush(stdout);
	return true;
}

// Auditoria (hilo de la GPU, cada informe): lo que de verdad hay en los arenas importados.
inline void Audit() noexcept {
	uint64_t uncommitted = 0, bad = 0;
	for (int i = 0; i < FrameNativo2::kArenas; ++i) {
		if (!FrameNativo2::g_imported[i].load(std::memory_order_acquire)) continue;
		const uint64_t b = FrameNativo2::Base(i), e = b + FrameNativo2::kArenaSize;
		for (uint64_t at = b; at < e;) {
			MEMORY_BASIC_INFORMATION r {};
			if (VirtualQuery(reinterpret_cast<const void*>(at), &r, sizeof(r)) != sizeof(r)) {
				uncommitted += e - at;
				break;
			}
			const uint64_t rb = std::max<uint64_t>(at, reinterpret_cast<uint64_t>(r.BaseAddress));
			const uint64_t re = std::min<uint64_t>(e, reinterpret_cast<uint64_t>(r.BaseAddress) + r.RegionSize);
			if (re <= at) break;
			if (r.State != MEM_COMMIT) uncommitted += re - rb;
			else if (!ProtRw(r.Protect) && TouchesLiveRead(rb, re)) bad += re - rb;
			at = re;
		}
	}
	g_audits.fetch_add(1, std::memory_order_relaxed);
	g_audit_uncommitted.store(uncommitted, std::memory_order_relaxed);
	g_audit_bad_prot.store(bad, std::memory_order_relaxed);
}
#else
inline bool Install() noexcept {
	g_why = "solo Windows";
	g_installed.store(-1, std::memory_order_release);
	return false;
}
inline void Audit() noexcept {}
#endif

} // namespace ArenaPin
