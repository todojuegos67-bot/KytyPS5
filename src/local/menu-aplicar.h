#pragma once
// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (boton-aplicar 2) KYTY_MENU_NATIVO=1: the APLICAR CAMBIOS button of the port's Options tabs. The user asked for the
// game to be patched for this ("pues parchea el juego").
//
// [Ghidra, eboot 01.007.000] FUN_0159d510 = SettingsCP11's message handler (vtable 0x263c6b0, slot 5; class 0x1083c5f5,
// constructor FUN_0159cc60). It reads the message's hash [rsi+0x50] and handles five (ShowDisplayAdjustments 0x22316b6e,
// SaveProfile 0x28b68a2d, CacheDisplaySettings 0xb83f8cb8, RestoreDisplaySettings 0x52471954, CommitDisplaySettings
// 0x9a6c9f47); any other returns without doing anything. Our button (local/menu-nativo-ui.h: a copy of DisplayAdjust)
// sends kApplyMsg = FNV-upper("PORTAPPLY") 0x4c00a21e to it, so the game itself ignores the press.
// Prologue (15 bytes, whole instructions, none RIP-relative; the next one, 4c 8b 35 = mov r14,[rip+..], is not moved):
//   55 push rbp | 48 89 e5 mov rbp,rsp | 41 57 push r15 | 41 56 push r14 | 41 54 push r12 | 53 push rbx | 48 83 ec 20 sub rsp,0x20
// (the same 15 bytes as FUN_003c3230, hooked the same way by [golpes]); no reference into bytes 1..14 (Ghidra xrefs).
// Hook: RandoMsb::InstallStubBytes (registers + flags + FP state saved, stack 16-aligned at the call, prologue moved,
// bytes checked first; installed from RuntimeLinker before any game thread runs). Here only a read of [rsi+0x50] (what
// the handler does next anyway) and an atomic add: no register, memory or flow of the game changes. No thread_local.

#include "local/menu-nativo-ui.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(_WIN32) && (defined(__clang__) || defined(__GNUC__))
#include "local/rando-msb.h"

namespace MenuAplicar {

constexpr uint64_t kHandler = 0x159d510; // FUN_0159d510, SettingsCP11 message handler

// The stub's call: fn(rdi = component, rsi = message, rdx, return address, register slot).
__attribute__((sysv_abi, noinline)) inline void OnSettingsMessage(uint64_t, uint64_t msg, uint64_t, uint64_t, uint64_t) {
	if (!RandoMsb::GuestPtrOk(msg)) return;
	if (*reinterpret_cast<const uint32_t*>(msg + 0x50) != MenuNativoUi::kApplyMsg) return;
	MenuNativoUi::g_apply_presses.fetch_add(1, std::memory_order_relaxed);
}

inline void Install(uint64_t eboot_base) {
	const char* v = std::getenv("KYTY_MENU_NATIVO");
	if (v == nullptr || std::strcmp(v, "1") != 0) return;
	const char* why = nullptr;
	if (eboot_base != RandoMsb::kEbootBase) {
		why = "el eboot no esta en 0x900000000";
	} else {
		static const uint8_t prologue[15] {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec, 0x20};
		// (the bytes after the moved ones too: 4c 8b 35 = mov r14,[rip+..], 48 89 fb = mov rbx,rdi; checked, not moved)
		static const uint8_t after[6] {0x4c, 0x8b, 0x35, 0x9a, 0x4d, 0x13};
		if (std::memcmp(reinterpret_cast<const void*>(eboot_base + kHandler + sizeof(prologue)), after, sizeof(after)) != 0) {
			why = "los bytes de FUN_0159d510 no son los de 01.007.000";
		} else if (!RandoMsb::InstallStubBytes(kHandler, reinterpret_cast<uint64_t>(&OnSettingsMessage), "[menu-nativo] boton APLICAR (SettingsCP11 FUN_0159d510)",
		                                       prologue, sizeof(prologue))) {
			why = "no se pudo poner el gancho (bytes distintos o memoria)";
		}
	}
	MenuNativoUi::g_apply_hook.store(why == nullptr);
	if (why == nullptr) std::printf("[menu-nativo] boton APLICAR: gancho instalado en eboot+0x159d510\n");
	else std::printf("[menu-nativo] boton APLICAR: gancho NO instalado (%s); queda la fila < APLICAR CAMBIOS >\n", why);
	std::fflush(stdout);
}

} // namespace MenuAplicar
#else
namespace MenuAplicar {
inline void Install(uint64_t) {}
} // namespace MenuAplicar
#endif
