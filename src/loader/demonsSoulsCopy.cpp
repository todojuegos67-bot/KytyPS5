#include "loader/demonsSoulsCopy.h"

#include "common/logging/log.h"
#include "common/virtualMemory.h"
#include "graphics/host_gpu/hostMemory.h"
#include "graphics/host_gpu/renderer/demonsSouls.h"
#include "kernel/memory.h"
#include "live-counters.h"
#include "loader/runtimeLinker.h"
#include "local/iconos-botones.h" // Traído de todojuegos67-bot/kytyps5 (GPL-2)
#include "local/mallas-nativas.h"   // Traído de todojuegos67-bot/kytyps5 (GPL-2)

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <xxhash.h>

extern "C" {
// KYTY_GUEST_MOVE_COMPARE (default on; 0 for an A/B): a large move writes only the destination pages whose bytes
// differ (CompareMove).
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_move_compare {1};
}

namespace Loader::DemonsSoulsCopy {
namespace {
uint64_t                site = 0;
std::array<uint8_t, 13> original {}, patch {};

// A large move into memory the GPU caches, page by page: a page the GPU wrote (its bytes here are stale, and reading them
// would fault) or whose bytes differ is written (runs prepared as overwritten, Memory::TryPrepareHostOverwrite); a page
// that already holds the source's bytes is left alone, clean: no upload of it again, no protection change.
void* CompareMove(uint64_t to, uint64_t from, size_t size) {
	constexpr uint64_t Page = 4096;
	// (The images over all of it as before: a GPU-written image's bytes here are stale, equal or not.)
	(void)Libs::LibKernel::Memory::TryPrepareHostImageWrite(to, size);
	uint64_t           run = 0, run_end = 0, same = 0, gpu = 0;
	const auto         write = [&] {
        if (run_end == run) return;
        (void)Libs::LibKernel::Memory::TryPrepareHostOverwrite(to + run, run_end - run);
        // (Made again after an exception taken in it, MoveBytes: the source is not overlapped here.)
        (void)MoveBytes(reinterpret_cast<void*>(to + run), reinterpret_cast<const void*>(from + run), run_end - run);
	};
	for (uint64_t at = 0; at < size;) {
		const auto next  = std::min<uint64_t>(size, ((to + at) / Page + 1) * Page - to);
		const auto bytes = next - at;
		bool       differs = Libs::LibKernel::Memory::ReadFaults(to + at, bytes);
		if (differs) gpu += bytes;
		else differs = std::memcmp(reinterpret_cast<const void*>(to + at), reinterpret_cast<const void*>(from + at), bytes) != 0;
		if (!differs) {
			same += bytes;
		} else {
			if (run_end != at) {
				write();
				run = at;
			}
			run_end = next;
		}
		at = next;
	}
	write();
	LiveCounters::Add(LiveCounters::GuestMoveBytes, size);
	LiveCounters::Add(LiveCounters::GuestMoveSameBytes, same);
	LiveCounters::Add(LiveCounters::GuestMoveGpuBytes, gpu);
	return reinterpret_cast<void*>(to);
}

void* KYTY_SYSV_ABI     CoherentMove(void* destination, const void* source, size_t size) {
	// Traído de todojuegos67-bot/kytyps5 (GPL-2). (iconos-nativas) El cuerpo de un icono de botón (nuestra marca en el
	// origen): su dirección, para el cambio en caliente (local/iconos-botones.h). Destino no alineado a 64 KiB: sale ya.
	::ButtonIcons::NoteCopy(destination, source, size, 0);
	// A move within one range reads bytes it then writes: their GPU data is read back first. Else the destination's is
	// replaced whole and dropped (Memory::InvalidateMemoryForWrite).
	const auto to = reinterpret_cast<uint64_t>(destination), from = reinterpret_cast<uint64_t>(source);
	const bool overlap = to < from + size && from < to + size;
	if (!overlap && size >= 256 * 1024 && kyty_local_move_compare.load(std::memory_order_relaxed) != 0)
		return CompareMove(to, from, size);
	if (size >= 256 * 1024) LiveCounters::Add(LiveCounters::GuestMoveBytes, size);
	return Move(destination, source, size,
	            overlap ? &Libs::LibKernel::Memory::TryPrepareHostWrite : &Libs::LibKernel::Memory::TryPrepareHostOverwrite);
}
// libc.prx's memmove/bcopy/memcpy body, shared by the three entries, which jump to it after the guest's
// argument/stack checks with one saved RBP. Hashed whole, not just the prologue, in each build audited; nothing
// else branches into the replaced bytes (the body's size jump table neither). Other builds, relocations or
// platform loader patches fail closed.
struct Body {
	const char* build;
	uint64_t    offset, size, hash;
};
constexpr std::array<Body, 2> Bodies {{
    {"01.007.000", 0x3c36, 2048, 0xe654325b8be848a9ull},
    {"01.005.000", 0x3d06, 1705, 0xc4be692ee02e9f77ull}, // an older body (another small-size table), the same entries
}};
} // namespace

void Install(Program* program) {
#if defined(__x86_64__) || defined(_M_X64)
	if (site || !program || !Libs::Graphics::DemonsSouls::IsSupportedGame() || program->file_name.filename() != "libc.prx")
		return;
	const auto body = std::find_if(Bodies.begin(), Bodies.end(), [&](const Body& b) {
		const auto address = program->base_vaddr + b.offset;
		return program->mapped_size >= b.offset + b.size && program->base_vaddr <= UINT64_MAX - b.offset - b.size &&
		       Libs::Graphics::HostMemoryRangeIsReadable(address, b.size) &&
		       XXH3_64bits(reinterpret_cast<const void*>(address), b.size) == b.hash;
	});
	if (body == Bodies.end()) {
		std::printf("Demon's Souls copy: libc.prx of an unknown build; retaining its memmove\n");
		return;
	}
	const auto address = program->base_vaddr + body->offset;
	std::memcpy(original.data(), reinterpret_cast<const void*>(address), original.size());
	patch = Tailcall(reinterpret_cast<uint64_t>(&CoherentMove));
	std::memcpy(reinterpret_cast<void*>(address), patch.data(), patch.size());
	if (!Common::VirtualMemory::FlushInstructionCache(address, patch.size())) {
		std::memcpy(reinterpret_cast<void*>(address), original.data(), original.size());
		Common::VirtualMemory::FlushInstructionCache(address, original.size());
		return;
	}
	site = address;
	std::printf("Demon's Souls copy: installed verified coherent memmove (libc.prx of %s)\n", body->build);
#endif
}

// --- (mallas-nativas) Traído de todojuegos67-bot/kytyps5 (GPL-2): MALLA-NATIVA, solo alta/baja del bloque -------------
// Ghidra 01.007.000: 0xaa06a0 construye la CMesh (bloques +0x298/+0x2a0, 14 CBuffer 0x800 dentro); 0xaa1d10 la destruye.
// Las dos empiezan por 13 bytes sin RIP-relativo: se copian a un trampolin y la entrada salta al gancho, que llama al
// original entero. Nada del juego cambia; solo se apunta el rango de la malla.
namespace {
constexpr uint64_t                MeshBuildOffset = 0xaa06a0, MeshFreeOffset = 0xaa1d10;
constexpr size_t                  MeshMoved       = 13;
constexpr std::array<uint8_t, 13> MeshBuildCode {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53};
constexpr std::array<uint8_t, 13> MeshFreeCode {0x55, 0x48, 0x89, 0xe5, 0x53, 0x50, 0x48, 0x8b, 0xb7, 0x98, 0x02, 0x00, 0x00};
using MeshBuildFunction = KYTY_SYSV_ABI uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
using MeshFreeFunction  = KYTY_SYSV_ABI void (*)(uint64_t);
MeshBuildFunction g_mesh_build_original = nullptr;
MeshFreeFunction  g_mesh_free_original  = nullptr;
bool              g_mallas_installed    = false;

uint64_t KYTY_SYSV_ABI MallaBuildHook(uint64_t mesh, uint64_t block, uint64_t indices, uint64_t a3, uint64_t a4, uint64_t a5) {
	const uint64_t result = g_mesh_build_original(mesh, block, indices, a3, a4, a5);
	::MallasNativas::OnBuild(mesh);
	return result;
}

void KYTY_SYSV_ABI MallaFreeHook(uint64_t mesh) {
	::MallasNativas::OnFree(mesh);
	g_mesh_free_original(mesh);
}

bool PatchEntry(uint64_t address, const std::array<uint8_t, MeshMoved>& code, uint64_t hook, uint64_t trampoline) {
	std::array<uint8_t, MeshMoved + 13> t {};
	std::memcpy(t.data(), code.data(), MeshMoved);
	const uint64_t resume = address + MeshMoved;
	t[MeshMoved]          = 0x49;
	t[MeshMoved + 1]      = 0xbb;
	std::memcpy(t.data() + MeshMoved + 2, &resume, sizeof(resume));
	t[MeshMoved + 10] = 0x41;
	t[MeshMoved + 11] = 0xff;
	t[MeshMoved + 12] = 0xe3;
	std::memcpy(reinterpret_cast<void*>(trampoline), t.data(), t.size());
	if (!Common::VirtualMemory::FlushInstructionCache(trampoline, t.size())) return false;
	std::array<uint8_t, MeshMoved> e {0x49, 0xbb};
	std::memcpy(e.data() + 2, &hook, sizeof(hook));
	e[10] = 0x41;
	e[11] = 0xff;
	e[12] = 0xe3;
	std::memcpy(reinterpret_cast<void*>(address), e.data(), e.size());
	if (!Common::VirtualMemory::FlushInstructionCache(address, e.size())) {
		std::memcpy(reinterpret_cast<void*>(address), code.data(), MeshMoved);
		Common::VirtualMemory::FlushInstructionCache(address, MeshMoved);
		return false;
	}
	return true;
}
} // namespace

void InstallMallas(Program* program) {
#if defined(__x86_64__) || defined(_M_X64)
	if (g_mallas_installed || program == nullptr || program->file_name.filename() != "eboot.bin" ||
	    !Libs::Graphics::DemonsSouls::IsSupportedGame())
		return;
	if (!::MallasNativas::On()) return; // (apagado: nada parcheado ni escrito en el log, como antes)
	const auto refuse = [](const char* why) {
		std::printf("[mallas-nativas] NO instalado: %s; mallas como siempre\n", why);
		std::fflush(stdout);
	};
	const uint64_t base = program->base_vaddr;
	if (program->mapped_size < MeshFreeOffset + 64 || base > UINT64_MAX - MeshFreeOffset - 64) return refuse("eboot demasiado corto");
	const auto same = [&](uint64_t offset, const std::array<uint8_t, MeshMoved>& code) {
		return Libs::Graphics::HostMemoryRangeIsReadable(base + offset, MeshMoved) &&
		       std::memcmp(reinterpret_cast<const void*>(base + offset), code.data(), MeshMoved) == 0;
	};
	if (!same(MeshBuildOffset, MeshBuildCode)) return refuse("eboot+0xaa06a0 no es el de 01.007.000");
	if (!same(MeshFreeOffset, MeshFreeCode)) return refuse("eboot+0xaa1d10 no es el de 01.007.000");
	const uint64_t mem = Libs::LibKernel::Memory::AllocateRuntimeMemory(0, 0x1000, Common::VirtualMemory::Mode::ExecuteReadWrite,
	                                                                    "demons_souls_mallas_nativas");
	if (mem == 0) return refuse("sin memoria para los trampolines");
	g_mesh_build_original = reinterpret_cast<MeshBuildFunction>(mem);
	g_mesh_free_original  = reinterpret_cast<MeshFreeFunction>(mem + 0x80);
	if (!PatchEntry(base + MeshFreeOffset, MeshFreeCode, reinterpret_cast<uint64_t>(&MallaFreeHook), mem + 0x80))
		return refuse("no se pudo parchear eboot+0xaa1d10");
	if (!PatchEntry(base + MeshBuildOffset, MeshBuildCode, reinterpret_cast<uint64_t>(&MallaBuildHook), mem))
		return refuse("no se pudo parchear eboot+0xaa06a0 (0xaa1d10 enganchado: no hace nada)");
	g_mallas_installed = true;
	std::printf("[mallas-nativas] ganchos puestos (0xaa06a0 alta, 0xaa1d10 baja): cada malla, un solo buffer de la cache del "
	            "emulador sobre la malla entera (el mismo para lector y workers del weave); linea [mallas-nativas] cada 5 s\n");
	std::fflush(stdout);
#else
	(void)program;
#endif
}

void Clear() {
	if (!site) return;
	if (std::memcmp(reinterpret_cast<const void*>(site), patch.data(), patch.size()) == 0) {
		std::memcpy(reinterpret_cast<void*>(site), original.data(), original.size());
		Common::VirtualMemory::FlushInstructionCache(site, original.size());
	}
	site = 0;
}
} // namespace Loader::DemonsSoulsCopy
