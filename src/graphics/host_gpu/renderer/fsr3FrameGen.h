#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_FSR3FRAMEGEN_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_FSR3FRAMEGEN_H_

#include "graphics/host_gpu/renderer/fsr3.h"
#include "graphics/host_gpu/vulkanCommon.h"

#include <cstdint>
#include <functional>
#include <vector>

// AMD FidelityFX frame generation (FSR 3.1, SDK 1.1.4, MIT): one frame generated between each two
// frames PSSR upscaled with FSR, presented by FidelityFX's frame interpolation swapchain, which
// paces the presents itself. Off by default; KYTY_FSR3_FG=1 turns it on in Pro mode with FSR 3.1
// (Windows only). PSSR's
// output is the scene before the game's tone mapping, so it can't serve as the HUD-less image; the
// presenter passes the game's flip buffer from before its HUD (WolverineHudless) when there is one,
// else the finished frame, HUD included, is interpolated (59-fsr-framegen.md).
namespace Libs::Graphics::Fsr3::FrameGen {

// Pro mode, FSR 3.1 upscaling, and KYTY_FSR3_FG=1, on a build that has frame generation.
[[nodiscard]] bool Requested();
// Device creation: adds the present and image-acquire queues the swapchain needs, apart from the
// ones Kyty uses (already in `queues`). Without two spare queues frame generation stays off.
void AddQueues(vk::PhysicalDevice physical_device, vk::SurfaceKHR surface,
               std::vector<vk::DeviceQueueCreateInfo>& queues);
// After the device exists: fetches those queues. The swapchain's submissions to graphics.queue
// hold queue_mutex, as Kyty's own do.
void Start(GraphicContext& graphics);
// Frame generation can run: Requested() and the device gave it its queues.
[[nodiscard]] bool Active();
// v0.5 FG (Mac 11-24): frame generation is switched on now (Active() and the player's switch). Off at
// start unless KYTY_FSR3_FG=1; F8 flips it while playing (the presenter makes its swapchain again).
[[nodiscard]] bool Enabled();
// Flips the switch; returns the new state (false when frame generation can't run).
bool Toggle();

// Renderer, after FSR upscaled a frame, in the same command buffer: the depth and motion vector
// inputs frame generation keeps for that frame.
void Prepare(vk::CommandBuffer command, const Pssr::Request& request, const Inputs& inputs, bool reset);
// Normal mode (no Pro mode, KYTY_FSR3_FG=1): frame generation runs on optical flow alone.
[[nodiscard]] bool OpticalFlowOnly();
// OpticalFlowOnly: the presenter, for each new game frame, in the command buffer that copies it
// (outside any rendering): zero motion and a flat depth stand in for the game's.
void PrepareBlank(vk::CommandBuffer command);
// The newest prepared frame; 0 before the first.
[[nodiscard]] uint64_t LatestFrame();
// KYTY_LOAD_CURTAIN: el siguiente Configure de un fotograma nuevo genera desde un reset (copia).
void ResetNext();
[[nodiscard]] uint64_t Presents(); // every present, real and generated (the window title's rate)

// Presenter: the swapchain, through FidelityFX's replacements. Present wants the image in
// SHADER_READ_ONLY_OPTIMAL, not PRESENT_SRC.
vk::Result CreateSwapchain(const vk::SwapchainCreateInfoKHR& info, vk::SwapchainKHR* swapchain);
void       DestroySwapchain(vk::SwapchainKHR swapchain);
vk::Result GetSwapchainImages(vk::SwapchainKHR swapchain, uint32_t* count, vk::Image* images);
vk::Result AcquireNextImage(vk::SwapchainKHR swapchain, vk::Semaphore semaphore, uint32_t* index);
vk::Result Present(vk::Queue queue, const vk::PresentInfoKHR& present);
// Before each Present: `frame` is the presented frame's LatestFrame() when the flip was prepared,
// `rect` where the game image lies in the swapchain image. A frame equal to the previous present's
// is a repeat and gets no motion. `hudless`, when set, is the same image before the game drew its HUD
// (swapchain size and format, SHADER_READ_ONLY_OPTIMAL): the HUD then comes from the real frame, not
// interpolated. `dump`, when set, is called with the generated image (GENERAL
// layout) inside the command buffer that made it.
using DumpGenerated = std::function<void(vk::CommandBuffer command, vk::Image image, vk::Extent2D extent)>;
void Configure(vk::SwapchainKHR swapchain, uint64_t frame, vk::Rect2D rect, vk::Image hudless,
               const DumpGenerated& dump);

} // namespace Libs::Graphics::Fsr3::FrameGen

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_FSR3FRAMEGEN_H_
