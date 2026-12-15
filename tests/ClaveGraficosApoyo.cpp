// (kyty-base-multihilo, paso 5b.2a) Apoyo del test de la clave de graficos (tests/ClaveGraficosTest.cpp): copias literales
// de las tres funciones pequenas que usan las dos rutas (iguales para ambas) y salidas fatales que abortan con su texto.
#include "common/assert.h"
#include "common/logging/log.h"
#include "graphics/host_gpu/renderer/debug.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace Libs::Graphics {
// (debug.cpp)
uint32_t render_target_mask_slot(uint32_t mask, uint32_t slot) {
	return (mask >> (slot * 4u)) & 0x0fu;
}
// (pipelineCache.cpp)
bool PipelineStaticParameters::operator==(const PipelineStaticParameters& other) const noexcept {
	return std::memcmp(this, &other, sizeof(*this)) == 0;
}
namespace ImageViewOps {
// (image/imageView.cpp)
vk::ImageAspectFlags DepthAspectMask(vk::Format format) {
	switch (format) {
		case vk::Format::eD16Unorm:
		case vk::Format::eD32Sfloat: return vk::ImageAspectFlagBits::eDepth;
		case vk::Format::eD16UnormS8Uint:
		case vk::Format::eD24UnormS8Uint:
		case vk::Format::eD32SfloatS8Uint:
			return vk::ImageAspectFlagBits::eDepth | vk::ImageAspectFlagBits::eStencil;
		default: EXIT("unsupported depth/stencil image format: %d\n", static_cast<int>(format));
	}
}
} // namespace ImageViewOps
} // namespace Libs::Graphics

namespace Common {
void DbgExit(int status) {
	std::printf("[clave-graficos] salida fatal %d\n", status);
	std::fflush(stdout);
	std::abort();
}
int DbgExitHandler(char const* file, int line, std::string_view text) {
	std::printf("[clave-graficos] EXIT %s:%d %.*s\n", file, line, static_cast<int>(text.size()), text.data());
	std::fflush(stdout);
	std::abort();
}
int DbgExitIfHandler(char const* expr, char const* file, int line) {
	std::printf("[clave-graficos] EXIT_IF %s %s:%d\n", expr, file, line);
	std::fflush(stdout);
	std::abort();
}
int DbgNotImplementedHandler(char const* expr, char const* file, int line) {
	std::printf("[clave-graficos] NOT_IMPLEMENTED %s %s:%d\n", expr, file, line);
	std::fflush(stdout);
	std::abort();
}
} // namespace Common
namespace Log {
bool IsSilent() { return true; }
void Write(std::string_view) {}
} // namespace Log
