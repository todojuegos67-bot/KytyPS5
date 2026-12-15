#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_DECODIFICAPROFUNDIDAD_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_DECODIFICAPROFUNDIDAD_H_
// (kyty-base-multihilo, paso 5b.2b) Decodificacion T del destino de profundidad: lo que ResolveRenderDepthTarget hace antes
// de FindImage. False: sin profundidad (las tres vueltas tempranas de antes). Ojo: MakeDepthTargetDesc consulta los
// formatos del dispositivo con GraphicContext::GetImageFormatProperties (cache con su propio cerrojo, corto).
#include "graphics/host_gpu/renderer/cache/textureCache.h"
#include "graphics/host_gpu/renderer/depthRenderTarget.h"

#include <cstdint>

namespace Libs::Graphics {
struct GraphicContext;
namespace HW {
class Context;
struct DepthRenderTarget;
} // namespace HW

[[nodiscard]] bool DecodificaRenderDepthTarget(const GraphicContext& graphics, const HW::Context& hw, RenderDepthInfo& r);

// Ayudantes (antes static en depthRenderTarget.cpp).
[[noreturn]] void DepthFatal(const char* format, ...);
[[nodiscard]] vk::StencilOp ConvertStencilOp(uint8_t value, uint8_t write_mask, uint8_t op_value);
[[nodiscard]] bool          UsesStencilOpValue(uint8_t fail, uint8_t pass, uint8_t depth_fail);
[[nodiscard]] TextureCache::ImageDesc MakeDepthTargetDesc(const GraphicContext& graphics, const HW::DepthRenderTarget& z,
                                                          bool write_buffer = false);

} // namespace Libs::Graphics

#endif
