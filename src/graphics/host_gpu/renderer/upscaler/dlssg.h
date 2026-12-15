#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_DLSSG_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_DLSSG_H_

// NVIDIA DLSS Frame Generation (DLSS-G, multi frame: 1..5 generated frames per real one) through NVIDIA Streamline,
// selected with KYTY_FRAMEGEN_BACKEND=dlssg and KYTY_FRAMEGEN=n (see upscaleOptions.h). Streamline's sl.interposer.dll
// becomes the Vulkan loader (SDL_VULKAN_LIBRARY, before the window), so its swapchain hooks present the generated
// frames; Reflex and PCL markers pace them. Inputs: the depth and motion vectors of the game's PSSR call (copied at
// the PSSR dispatch, renderPssr.cpp), its jitter and motion_scale; works with any PSSR upscaler (linear included).
//
// Built with Streamline's headers only when CMake finds them (KYTY_STREAMLINE_SDK, default
// _Build/deps/streamline/sdk: include/sl.h), as the earlier port did; the runtime (sl.interposer.dll, sl.dlss_g.dll,
// sl.reflex.dll, sl.pcl.dll, sl.common.dll, nvngx_dlssg.dll) comes from KYTY_STREAMLINE_DIR / --streamline-dir, else a
// "streamline" folder next to the emulator, else the SDK's bin/x64. Without either: off, Frank as before.
//
// TODO(camera de Wolverine: localizar con Ghidra): DLSS-G gets no camera matrices yet. The constants are Streamline's
// minimum for a camera it does not know: identity matrices, cameraMotionIncluded = true (PSSR's vectors already hold
// the camera's motion), depthInverted from PSSR's kReverseDepth, fixed near/far/FOV stand-ins. Generated frames then
// rest on the motion vectors alone; disocclusion at the screen's edges and fast camera turns will be worse than with
// the game's view/projection (and previous view/projection) matrices, which must be found in the game's code first.
#include "graphics/guest_gpu/pssr.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/upscaler/dlss.h"

#include <cstdint>

namespace Libs::Graphics::Dlssg {

// Process start, before the window (SDL loads the Vulkan loader with it): loads Streamline when asked for.
void Init();
// Streamline is loaded and DLSS-G was asked for (before the device; OnDevice may still turn it off).
[[nodiscard]] bool Requested();
// After vkCreateDevice: the device supports DLSS-G (else off).
void OnDevice(GraphicContext& graphics);
[[nodiscard]] bool Active();

// DLSS super resolution (--trinity --pssr-upscaler DLSS) through the same Streamline (sl::kFeatureDLSS, slDLSSSetOptions,
// slEvaluateFeature), as Demon's Souls' frame-gen.cpp; it replaces Frank's direct NGX (dlss.cpp), which crashed in the
// driver on vkCreateDevice with its 3 extra extensions. Inputs: PSSR's (renderPssr.cpp), all in GENERAL.
// --dlss-preset, KYTY_UPSCALE_QUALITY (auto by the ratio); KYTY_UPSCALE_SHARPNESS is the caller's (Sharpen::Apply).
[[nodiscard]] bool SrReady();
// Records the upscale into `command`; false: not done (the caller scales linearly).
bool SrUpscale(vk::CommandBuffer command, const Pssr::Request& request, const Dlss::Inputs& inputs, bool reset);

// Renderer, at the PSSR dispatch (after the upscale, same command buffer): copies of PSSR's depth and motion vectors
// (their render rectangle) for the frame's present. Depth and motion in GENERAL.
void Prepare(GraphicContext& graphics, vk::CommandBuffer command, const Pssr::Request& request, const Dlss::Inputs& inputs,
             bool reset);
// Present thread, right before vkQueuePresentKHR (through Streamline): options, Reflex, constants and tags for the
// latest prepared frame. `game_rect`: where the game image lies in the backbuffer.
// `hudless` (with its view), when set: the backbuffer before the game's HUD, tagged as kBufferTypeHUDLessColor.
void BeforePresent(vk::Extent2D backbuffer, vk::Format format, uint32_t image_count, vk::Rect2D game_rect,
                   vk::Image hudless = nullptr, vk::ImageView hudless_view = nullptr);
void AfterPresent();
// KYTY_LOAD_CURTAIN: el siguiente fotograma real va con reset (sin interpolar contra la imagen retenida).
void ResetNext();
void Shutdown(GraphicContext& graphics);

} // namespace Libs::Graphics::Dlssg

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_DLSSG_H_
