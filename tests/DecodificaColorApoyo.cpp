// (kyty-base-multihilo, paso 5b.2b) Apoyo de tests/DecodificaColorTest.cpp. Copias literales de las funciones pequenas que
// usan las dos rutas (iguales para ambas) y salidas fatales RECUPERABLES: EXIT/EXIT_IF guardan su texto y vuelven al test
// (longjmp), que compara que las dos rutas paren en la misma salida con el mismo texto.
// Enlazar con: decodificaColor.cpp, guest_gpu/tile.cpp, guest_gpu/gpu_format.cpp, renderer/image/textureCommon.cpp,
// host_gpu/vulkanCommon.cpp (las reales: tileado, formatos).
#include "common/assert.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "graphics/guest_gpu/gpu_defs.h"
#include "graphics/host_gpu/renderer/debug.h"

#include <client/TracyProfiler.hpp>
#include <csetjmp>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace Libs::Graphics {
uint32_t render_target_mask_slot(uint32_t mask, uint32_t slot) { // (debug.cpp)
	return (mask >> (slot * 4u)) & 0x0fu;
}
bool RenderIsColorTileModeLinear(Prospero::TileMode tile_mode) { // (debug.cpp)
	return tile_mode == Prospero::TileMode::kLinear;
}
bool graphics_debug_dump_enabled() { return false; } // (debug.cpp: KYTY_GRAPHICS_DEBUG_DUMP; los LOGF no cambian nada)
namespace ImageOps {
Prospero::BufferFormat RenderTargetTransferFormat(uint32_t bytes_per_element) { // (image/image.cpp)
	switch (bytes_per_element) {
		case 1: return Prospero::BufferFormat::k8UNorm;
		case 2: return Prospero::BufferFormat::k16UNorm;
		case 4: return Prospero::BufferFormat::k32Float;
		case 8: return Prospero::BufferFormat::k16_16_16_16Float;
		case 16: return Prospero::BufferFormat::k32_32_32_32Float;
		default: EXIT("unsupported render-target element size: %u\n", bytes_per_element);
	}
}
} // namespace ImageOps
} // namespace Libs::Graphics

// Salida fatal recuperable.
std::jmp_buf* g_salida = nullptr;
std::string   g_texto;
[[noreturn]] static void Sale(std::string t) {
	g_texto = std::move(t);
	if (g_salida == nullptr) {
		std::printf("[decodifica-color] salida fatal fuera de una prueba: %s\n", g_texto.c_str());
		std::fflush(stdout);
		std::abort();
	}
	std::longjmp(*g_salida, 1);
}
namespace Common {
void DbgExit(int status) { Sale("exit " + std::to_string(status)); }
int  DbgExitHandler(char const*, int, std::string_view text) { Sale(std::string(text)); }
int  DbgExitIfHandler(char const* expr, char const*, int) { Sale(std::string("EXIT_IF ") + expr); }
int  DbgNotImplementedHandler(char const* expr, char const*, int) { Sale(std::string("NOT_IMPLEMENTED ") + expr); }
} // namespace Common
namespace Log {
bool IsSilent() { return true; }
void Write(std::string_view) {}
} // namespace Log
namespace MemGuard {
void FatalOutOfMemory(const char*, uint64_t) { std::abort(); }
} // namespace MemGuard
namespace Profiler {
void ScopedBlock::Begin(const tracy::SourceLocationData*) {}
void ScopedBlock::End() {}
} // namespace Profiler
namespace tracy {
moodycamel::ConcurrentQueue<QueueItem>::ExplicitProducer* GetToken() { std::abort(); }
void  InitRpmalloc() {}
void* rpmalloc(size_t) { std::abort(); }
} // namespace tracy
