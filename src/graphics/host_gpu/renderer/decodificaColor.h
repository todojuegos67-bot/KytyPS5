#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_DECODIFICACOLOR_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_DECODIFICACOLOR_H_
// (kyty-base-multihilo, paso 5b.2b) Decodificacion T de un render target de color: lo que ResolveRenderColorTarget hace
// antes de FindImage (la M). Solo lee registros: la puede llamar un traductor. False: el slot no tiene salida (r queda
// como `{}` con su target_slot), igual que la vuelta temprana de antes.
#include "graphics/host_gpu/renderer/colorRenderTarget.h"

#include <cstdint>

namespace Libs::Graphics {
namespace HW {
class Context;
} // namespace HW

[[nodiscard]] bool DecodificaRenderColorTarget(const HW::Context& hw, RenderColorInfo& r, uint32_t render_target_slice_offset,
                                               uint32_t rt_slot, bool ignore_target_mask);

} // namespace Libs::Graphics

#endif
