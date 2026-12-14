#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_WOLVERINEHUDLESS_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_WOLVERINEHUDLESS_H_

#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/commandRecorder.h"
#include "graphics/host_gpu/vulkanCommon.h"

#include <cstdint>
#include <functional>
#include <span>

// Marvel's Wolverine: the HUD-less image for frame generation (FSR 3 FG and DLSS-G), ported from Frank's
// wolverine-base. The game composes its HUD at the end of each frame with one compute pass, under the Agc marker
// "UIViewComposite" (eboot 0x3f25e30: one 8x8-group dispatch per UI view over the display size): it reads the scene
// and the UI layer (an 8-bit RGBA display-size image) and writes the flip buffer as storage. Before the game's first
// merge of a frame, the merge runs once more with the UI layer cleared and the flip buffer is kept: the frame without
// its HUD. The UI layer is put back and the game's merge runs as before. Frame generation takes that copy as the
// HUD-less colour, so the HUD comes from the real frame and is not interpolated (no ghosting/trail on the HUD).
// KYTY_FG_HUDLESS=0 turns it off.
namespace Libs::Graphics {
class CommandBuffer;
class CommandScheduler;
struct TextureBinding;
} // namespace Libs::Graphics
namespace Libs::Graphics::ShaderRecompiler::IR {
struct ImageResource;
} // namespace Libs::Graphics::ShaderRecompiler::IR

namespace Libs::Graphics::WolverineHudless {

// On unless KYTY_FG_HUDLESS=0, and only while a frame generation (FSR 3 FG switched on, or DLSS-G) runs.
[[nodiscard]] bool Wanted();
// CpOpPushMarker / CpOpPopMarker: the game's pass names (only "UIViewComposite" matters).
void PushMarker(const char* name, uint32_t max_chars);
void PopMarker();
// Guest address of the UI layer the merge reads (0 until the merge was seen; needs Wanted()). Diagnostics only.
[[nodiscard]] uint64_t UiLayerAddress();
// Renderer, before each compute dispatch while Wanted(), with the dispatch's bound images (descriptors committed,
// pipeline bound). `dispatch` records the same dispatch again (the HUD-less merge).
void BeforeDispatch(CommandBuffer& buffer, uint64_t hash, std::span<const ShaderRecompiler::IR::ImageResource> resources,
                    std::span<const TextureBinding> images, const std::function<void()>& dispatch);
// Presenter, as a flip is copied from the guest surface at `address` into `frame`: the HUD-less copy made in the same
// guest frame as that flip goes into `into` (raw copy, made `format` and the copy's size). False when there is none.
// Every 5 s it also reads back HUD zones of `into` and `frame` for the "[fg] hudless verif" log line.
[[nodiscard]] bool TakeFor(CommandRecorder command, GraphicContext& graphics, uint64_t address, vk::Format format,
                           VulkanImage& into, VulkanImage& frame);

// Makes `image` a 2D colour image of that size, format and usage (again when they differ). With `scheduler`, an image
// replaced goes once the GPU is past the work recorded so far, which may still read it; without, at once.
void Ensure(GraphicContext& graphics, VulkanImage& image, vk::Extent2D extent, vk::Format format,
            vk::ImageUsageFlags usage, CommandScheduler* scheduler = nullptr);
// One barrier from the image's tracked state.
void Transit(CommandRecorder command, VulkanImage& image, vk::ImageLayout layout, vk::AccessFlags2 access);

} // namespace Libs::Graphics::WolverineHudless

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_WOLVERINEHUDLESS_H_
