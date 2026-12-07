#include "loader/demonsSoulsCbufGpu.h"
#include "common/logging/log.h"
#include "common/virtualMemory.h"
#include "graphics/host_gpu/hostMemory.h"
#include "graphics/host_gpu/renderer/demonsSouls.h"
#include "kernel/memory.h"
#include "loader/demonsSoulsGpuPages.h"
#include "loader/runtimeLinker.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace Loader::DemonsSoulsCbufGpu {
namespace {
constexpr uint64_t CaveOffset = 0x8090000; // (GpuPages usa 0x8080000..0x8088000)
constexpr size_t   ImageSize = 0x2000, StatsOffset = 0x1000;
constexpr uint64_t Site = 0x909509, Alloc = 0x7f9cf0, CpuCat = 0x2ea0d18, GpuCat = 0x2ea0d00;
constexpr uint64_t LeaCpu = 0x9094ea, LeaGpu = 0x9094fd, TestFlag1 = 0x9094e4;
uint64_t base = 0, cave = 0;
bool     written = false;
int      mode    = 0;
std::array<uint8_t, 5> original {}, installed {};

bool Lea(const uint8_t* g, uint64_t at, uint64_t target) {
	return g[at] == 0x48 && g[at + 1] == 0x8d && g[at + 2] == 0x35 &&
	       Loader::DemonsSoulsGpuPages::RelativeTarget(g + at + 3, at + 7) == target;
}
} // namespace

void Install(Program* program) {
#if defined(__x86_64__) || defined(_M_X64)
	const char* v = std::getenv("KYTY_CBUF_GPU");
	// (PICOS) =2: TODOS los CBuffer de categoria CPUMemory (los que la GPU lee o escribe: flag 0/4/0x10/0x14/0x100/0x200, con
	// o sin datos) -> GPUMemory en paginas propias. Asi ninguna pagina del cpuheap con objetos de dibujo (FUN_00ab46f0
	// escribe obj+0x174..0x193 cada fotograma en 0xab4857/0xab4893/0xab4939/0xab4a3a) contiene bytes que use la GPU, y
	// esas paginas no se vigilan: se acaba el ciclo fallo -> liberar -> subir -> re-proteger de cada fotograma.
	// Riesgos revisados (Ghidra 01.007.000):
	//  - GPUMemory 0x2ea0d00 es otro HeapAllocator (0x7f756f: bloque 0x6400000 en +0xd8 por 0x8020b0): si no cabe,
	//    0x802745 pide otro bloque de max(100 MiB, tamano+0x30) a PlatformPageAllocator 0x801d00: crece, no se agota.
	//    Cabecera del bloque en linea (0x30 B, antes del puntero): con alin 0x1000 cae en la pagina ANTERIOR, nunca
	//    dentro de las paginas del CBuffer; con el tamano redondeado a 4 KiB la ultima pagina es solo suya.
	//  - Esas paginas se vigilan como cualquier otra (RegionManager generico; zona "otros"), pero la CPU solo las escribe
	//    al crear (memcpy 0x90954b, antes de que la GPU las use) y en Alloc/Free (cabeceras, otra pagina): sin ciclo.
	//  - Liberacion: Destroy 0x9093c0/0x909410 -> cola diferida del backend 0x903460 -> Free por direccion (sirve igual
	//    para GPUMemory; los flag 1 ya iban ahi).
	//  - Fuera: flag 0x800 (V# a datos del llamador: mallas, estaticas), flag 2/0x1000 y AllocFrame 0x909890 (arena por
	//    fotograma 0x2f643f0, memoria de frame con su propia politica). El V# en el objeto CBuffer (0x9098ba) lo lee la
	//    CPU, no la GPU: su pagina dejaba de vetarse al salir de ella los datos.
	mode = v == nullptr ? 0 : (v[0] == '1' ? 1 : (v[0] == '2' ? 2 : 0));
	const bool on = mode != 0;
	std::printf("[cbuf-gpu] KYTY_CBUF_GPU=%d: %s\n", mode,
	            mode == 2   ? "TODOS los CBuffer de CPUMemory (los que usa la GPU) -> GPUMemory en paginas propias (sin compartir pagina "
	                          "con objetos de CPU)"
	            : mode == 1 ? "CBuffer escritos por la GPU (flag 4, sin datos) -> GPUMemory en paginas propias"
	                        : "apagado (como antes: en cpuheap)");
	if (!on || cave || !program || program->file_name.filename() != "eboot.bin" ||
	    !Libs::Graphics::DemonsSouls::IsSupportedGame() || program->mapped_size >= CaveOffset ||
	    program->base_vaddr > UINT64_MAX - CaveOffset - ImageSize)
		return;
	const auto* g = reinterpret_cast<const uint8_t*>(program->base_vaddr);
	// Verificacion byte a byte de lo que se usa (01.007.000): test $1,%r8b; las dos lea de categoria; la llamada.
	static constexpr uint8_t test1[] = {0x41, 0xf6, 0xc0, 0x01, 0x75, 0x13};
	if (!Libs::Graphics::HostMemoryRangeIsReadable(program->base_vaddr + TestFlag1, 0x30) ||
	    std::memcmp(g + TestFlag1, test1, sizeof(test1)) != 0 || !Lea(g, LeaCpu, CpuCat) || !Lea(g, LeaGpu, GpuCat) ||
	    g[Site] != 0xe8 || Loader::DemonsSoulsGpuPages::RelativeTarget(g + Site + 1, Site + 5) != Alloc) {
		std::printf("[cbuf-gpu] el codigo de CBuffer::Create no es el verificado (01.007.000) u otro gancho ya esta "
		            "en 0x909509: no se instala\n");
		return;
	}
	const uint64_t cpu = program->base_vaddr + CpuCat, gpu = program->base_vaddr + GpuCat;
	std::array<uint8_t, 0x5a> b {
	    0x41, 0xf6, 0xc0, 0x04, 0x74, 0x4f,             // 00 test $4,%r8b; je orig
	    0x41, 0xf6, 0xc0, 0x01, 0x75, 0x49,             // 06 test $1,%r8b; jne orig
	    0x4d, 0x85, 0xc9, 0x75, 0x44,                   // 0c test %r9,%r9; jne orig (con datos iniciales)
	    0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,             // 11 movabs $cpu,%rax
	    0x48, 0x39, 0xc6, 0x75, 0x35,                   // 1b cmp %rax,%rsi; jne orig
	    0x48, 0xbe, 0, 0, 0, 0, 0, 0, 0, 0,             // 20 movabs $gpu,%rsi
	    0xf0, 0x48, 0xff, 0x05, 0, 0, 0, 0,             // 2a lock incq stats[0]
	    0x48, 0x81, 0xc7, 0xff, 0x0f, 0x00, 0x00,       // 32 add $0xfff,%rdi
	    0x48, 0x81, 0xe7, 0x00, 0xf0, 0xff, 0xff,       // 39 and $-0x1000,%rdi
	    0xf0, 0x48, 0x01, 0x3d, 0, 0, 0, 0,             // 40 lock add %rdi,stats[1]
	    0x81, 0xfa, 0x00, 0x10, 0x00, 0x00, 0x73, 0x05, // 48 cmp $0x1000,%edx; jae orig
	    0xba, 0x00, 0x10, 0x00, 0x00,                   // 50 mov $0x1000,%edx
	    0xe9, 0, 0, 0, 0};                              // 55 orig: jmp 0x7f9cf0
	if (mode == 2) { // sin exigir flag 4 ni r9 == 0 (los bytes iniciales los copia el juego despues, 0x90954b)
		b[0x04] = b[0x05] = 0x90;
		b[0x0f] = b[0x10] = 0x90;
	}
	std::memcpy(&b[0x13], &cpu, 8);
	std::memcpy(&b[0x22], &gpu, 8);
	using Loader::DemonsSoulsGpuPages::WriteRelative;
	const uint64_t c = program->base_vaddr + CaveOffset;
	if (!WriteRelative(&b[0x2e], CaveOffset + 0x32, CaveOffset + StatsOffset) ||
	    !WriteRelative(&b[0x44], CaveOffset + 0x48, CaveOffset + StatsOffset + 8) ||
	    !WriteRelative(&b[0x56], CaveOffset + 0x5a, Alloc))
		return;
	installed[0] = 0xe8;
	if (!WriteRelative(&installed[1], Site + 5, CaveOffset)) return;
	const auto allocated = Libs::LibKernel::Memory::AllocateRuntimeMemory(c, ImageSize, Common::VirtualMemory::Mode::ReadWrite,
	                                                                      "cbuf_gpu", true);
	if (allocated != c) {
		if (allocated) Libs::LibKernel::Memory::FreeGuestMemory(allocated, ImageSize);
		std::printf("[cbuf-gpu] no hay sitio para el puente: no se instala\n");
		return;
	}
	cave = c;
	base = program->base_vaddr;
	std::memset(reinterpret_cast<void*>(cave), 0xcc, StatsOffset);
	std::memset(reinterpret_cast<void*>(cave + StatsOffset), 0, ImageSize - StatsOffset);
	std::memcpy(reinterpret_cast<void*>(cave), b.data(), b.size());
	if (!Common::VirtualMemory::FlushInstructionCache(cave, StatsOffset) ||
	    !Libs::LibKernel::Memory::ProtectGuestMemory(cave, StatsOffset, Common::VirtualMemory::Mode::ExecuteRead, nullptr)) {
		Clear();
		return;
	}
	std::memcpy(original.data(), g + Site, 5);
	std::memcpy(reinterpret_cast<void*>(base + Site), installed.data(), 5);
	written = true;
	Common::VirtualMemory::FlushInstructionCache(base + Site, 5);
	g_stats.store(reinterpret_cast<const volatile uint64_t*>(cave + StatsOffset));
	std::printf("[cbuf-gpu] instalado en 0x909509 (CBuffer::Create -> 0x7f9cf0): %s -> GPUMemory 0x2ea0d00, "
	            "paginas de 4 KiB propias\n", mode == 2 ? "todo CPUMemory" : "flag 4 sin datos");
	g_mode.store(mode);
#endif
}

void Clear() {
	if (!cave) return;
	g_stats.store(nullptr);
	auto* at = reinterpret_cast<void*>(base + Site);
	if (written && std::memcmp(at, installed.data(), 5) == 0) {
		std::memcpy(at, original.data(), 5);
		Common::VirtualMemory::FlushInstructionCache(base + Site, 5);
	}
	const auto* s = reinterpret_cast<const uint64_t*>(cave + StatsOffset);
	LOGF("[cbuf-gpu] total: %llu bufferes redirigidos, %.1f MB\n", static_cast<unsigned long long>(s[0]),
	     static_cast<double>(s[1]) / 1048576.0);
	Libs::LibKernel::Memory::FreeGuestMemory(cave, ImageSize);
	base = cave = 0;
	mode = 0;
	g_mode.store(0);
	written = false;
}
} // namespace Loader::DemonsSoulsCbufGpu
