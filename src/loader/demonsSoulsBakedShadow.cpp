// Demon's Souls 01.007.000: the BakedShadow texture array (1024x1024 x 80 layers, 4 bytes/texel, 1 mip = 320 MiB of guest
// memory and the same in VRAM) is created by TextureArrayManager at boot (eboot+0xac4160, called from eboot+0x902cb3 on the
// manager eboot+0x2f684b0): FUN_00ac3f20(mgr, 10 /*ETextureArrayID::BakedShadow*/, 0x400, 1 mip, 0x50 layers, fmt 3, 2,
// flags 7, ...). The manager entry is mgr->table + id*0x60: +0 texture, +0x10..+0x48 a 512-bit "layer in use" bitmask
// (FUN_00ac3f20 sets every bit >= layer count, so layers past the count are never handed out), +0x50 flags. After the
// creation eboot+0xac456f ORs 0xffff into the BakedShadow bitmask (+0x3d0): layers 0..15 are reserved.
// Layers are handed out by eboot+0xac4980 (lowest free bit, under the manager spin lock) and returned by the deferred
// unregister job eboot+0xac4e00 (after the GPU fence, TextureArrayManager::CPUGPUSync eboot+0xac4f10). When the bitmask is
// full and flags & 4 (BakedShadow: 7), the light gets layer 0 (the fallback) instead of its own shadow.
//
// KYTY_SOMBRAS_HORNEADAS=medir: read-only census every 30 s of the layers in use (peak, times full). No change to the game.
// KYTY_SOMBRAS_HORNEADAS=N (32..79): the immediate 0x50 at eboot+0xac454e becomes N, before any game code runs, so the
// array is created with N layers by the game itself (guest allocation, Vulkan image and bitmask all follow): saves
// (80-N)*4 MiB of VRAM and (80-N)*4 MiB of guest memory. Nothing is freed at run time (no GPU read of freed memory).
// The census stays on with it and says when the array was full (a light would get the fallback layer 0).
#include "loader/demonsSoulsBakedShadow.h"

#include "common/virtualMemory.h"
#include "graphics/host_gpu/renderer/demonsSouls.h"
#include "loader/guestCode.h"
#include "loader/runtimeLinker.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

namespace Loader::DemonsSoulsBakedShadow {
namespace {

// mov esi,10; mov edx,0x400; mov ecx,1; mov r8d,0x50; mov r9d,3; push -1
constexpr const char* CreateCall = "be 0a 00 00 00 ba 00 04 00 00 b9 01 00 00 00 41 b8 50 00 00 00 41 b9 03 00 00 00 6a ff";
constexpr uint64_t    LayersOffset  = 17;
constexpr uint64_t    ManagerGlobal = 0x2f684b0; // eboot offset of the TextureArrayManager pointer
constexpr uint64_t    BakedShadowId = 10;
constexpr int         kOriginal     = 0x50;
constexpr int         kLayerMiB     = 4; // 1024 * 1024 * 4 bytes, 1 mip

void Census(uint64_t base, int layers) {
	int peak = 0, highest_peak = -1;
	uint64_t full_samples = 0, samples = 0;
	for (;;) {
		std::this_thread::sleep_for(std::chrono::seconds(30));
		const uint64_t mgr = *reinterpret_cast<const volatile uint64_t*>(base + ManagerGlobal);
		if (mgr == 0) continue;
		const uint64_t table = *reinterpret_cast<const volatile uint64_t*>(mgr);
		if (table == 0) continue;
		const uint64_t entry = table + BakedShadowId * 0x60;
		int used = 0, highest = -1;
		for (int i = 0; i < layers; i++) {
			const uint64_t word = *reinterpret_cast<const volatile uint64_t*>(entry + 0x10 + 8 * (i >> 6));
			if ((word >> (i & 63)) & 1) {
				used++;
				highest = i;
			}
		}
		samples++;
		if (used >= layers) full_samples++;
		if (used > peak) peak = used;
		if (highest > highest_peak) highest_peak = highest;
		std::printf("[sombras-horneadas] capas %d (juego 80): en uso %d (16 reservadas por el juego), la mas alta %d; pico %d, "
		            "llena en %llu de %llu muestras%s; ahorro %d MiB VRAM + %d MiB RAM del juego\n",
		            layers, used, highest, peak, static_cast<unsigned long long>(full_samples),
		            static_cast<unsigned long long>(samples), used >= layers ? " (LLENA: alguna luz usa la capa 0 de reserva)" : "",
		            (kOriginal - layers) * kLayerMiB, (kOriginal - layers) * kLayerMiB);
		std::fflush(stdout);
	}
}

} // namespace

void Install(Program* program) {
#if defined(__x86_64__) || defined(_M_X64)
	const char* v = std::getenv("KYTY_SOMBRAS_HORNEADAS");
	if (v == nullptr || v[0] == '\0' || v[0] == '0') return;
	if (program == nullptr || !Libs::Graphics::DemonsSouls::IsSupportedGame() || program->file_name.filename() != "eboot.bin")
		return;
	int layers = kOriginal;
	if (std::strcmp(v, "medir") != 0) {
		const int n = std::atoi(v);
		if (n < 32 || n >= kOriginal) {
			std::printf("[sombras-horneadas] KYTY_SOMBRAS_HORNEADAS=%s no valido (medir o 32..79): sin cambios\n", v);
			return;
		}
		const auto found = GuestCode::FindUnique(*program, GuestCode::Pattern(CreateCall));
		if (!found) {
			std::printf("[sombras-horneadas] parche NO aplicado (no se encuentra la creacion del array: no es 01.007.000?)\n");
			return;
		}
		auto* imm = reinterpret_cast<uint8_t*>(*found + LayersOffset);
		if (imm[0] != kOriginal) {
			std::printf("[sombras-horneadas] parche NO aplicado (bytes inesperados %02x)\n", imm[0]);
			return;
		}
		// Installation occurs before module initializers or guest threads run; program memory is writable to the host.
		imm[0] = static_cast<uint8_t>(n);
		Common::VirtualMemory::FlushInstructionCache(reinterpret_cast<uint64_t>(imm), 1);
		layers = n;
		std::printf("[sombras-horneadas] array BakedShadow creado con %d capas en vez de 80 (eboot+0x%llx): -%d MiB VRAM, -%d MiB RAM "
		            "del juego\n",
		            n, static_cast<unsigned long long>(reinterpret_cast<uint64_t>(imm) - program->base_vaddr),
		            (kOriginal - n) * kLayerMiB, (kOriginal - n) * kLayerMiB);
	} else {
		std::printf("[sombras-horneadas] solo medir: array BakedShadow sin cambios (80 capas)\n");
	}
	std::thread(Census, program->base_vaddr, layers).detach();
#endif
}

} // namespace Loader::DemonsSoulsBakedShadow
