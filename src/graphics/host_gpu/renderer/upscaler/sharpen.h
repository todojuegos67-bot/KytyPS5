#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_SHARPEN_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_SHARPEN_H_

// KYTY_UPSCALE_SHARPNESS=<0..1> (--upscale-sharpness): sharpening after DLSS or XeSS on the PSSR path (FSR 3.1 and
// FSR 4 have their own RCAS). An unsharp mask on the 4 neighbours in a tonemapped space, held within the
// neighbourhood's range (upscale_sharpen.comp). 0 (default): nothing recorded.
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/upscaler/dlss.h"

namespace Libs::Graphics::Sharpen {

// The upscaled output (GENERAL, storage view), sharpened in place. false: nothing done.
bool Apply(GraphicContext& graphics, vk::CommandBuffer command, const Dlss::Resource& output);
void Shutdown(GraphicContext& graphics);

} // namespace Libs::Graphics::Sharpen

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_SHARPEN_H_
