// (kyty-base-multihilo, paso 5b.2b) Apoyo de tests/DecodificaProfundidadTest.cpp (ademas de tests/DecodificaColorApoyo.cpp):
// DepthAspectMask (copia literal de image/imageView.cpp) y el Common::Mutex que GraphicContext lleva (no se usa aqui).
#include "common/assert.h"
#include "common/threads.h"
#include "graphics/host_gpu/renderer/image/imageView.h"

#include <memory>

namespace Common {
struct MutexPrivate {};
Mutex::Mutex(): m_mutex(std::make_unique<MutexPrivate>()) {}
Mutex::~Mutex() {
	m_mutex.reset();
}
} // namespace Common

namespace Libs::Graphics::ImageViewOps {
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
} // namespace Libs::Graphics::ImageViewOps
