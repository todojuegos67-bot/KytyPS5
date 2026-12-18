#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PICKSHADER_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PICKSHADER_H_

#include "graphics/host_gpu/vulkanCommon.h"

#include <atomic>
#include <cstdint>
#include <span>

// Diagnostics (off by default, nothing runs without KYTY_PICK=1): which draws write one pixel.
//
// F9 in game (or KYTY_PICK_FLIP=<guest flip>) arms the next guest frame. In that frame every
// draw is recorded with its scissor cut to the picked pixel (the same fraction of each render
// target: centre of the screen, KYTY_PICK_POS=mouse for the mouse, or KYTY_PICK_POS=<fx>,<fy>)
// inside a host occlusion query, so the samples a draw leaves after depth/stencil/discard at
// that pixel are counted on the GPU (NVIDIA, AMD and Intel alike: core Vulkan occlusion
// queries, reset from the host). Once the GPU has run the frame, [pick] lines list the draws
// with samples there, in recording order (the last one is the top one): VS/PS hashes, kind,
// render target 0 size/format/address, blend, bindless patches. Dispatches of that frame are
// listed by CS hash (a dispatch has no pixel to test).
//
// KYTY_PICK_DUMP=1: the guest code of the picked shaders is written at their next lookup
// (<KYTY_DUMP_GAVE_UP or pick-dump>/<STAGE>_<hash>.bin) and their SPIR-V when a permutation
// loads (shader log folder); the hashes go to pick-dump/pick-hashes.txt, and the next run with
// KYTY_PICK_DUMP=1 dumps their SPIR-V as the shaders load. For tools/shadercmp.
namespace Libs::Graphics {

class CommandBuffer;
class RenderContext;

namespace PickShader {

bool Enabled();
bool DumpEnabled();

namespace Detail {
inline std::atomic_bool g_active {false};
} // namespace Detail

// Cheap: false without KYTY_PICK, and outside the armed frame.
inline bool Active() {
	return Enabled() && Detail::g_active.load(std::memory_order_relaxed);
}

// F9 (window thread): fx, fy are the window fractions of the pixel to test.
void Request(float fx, float fy);
// The guest flip (CP thread): arms or closes the picked frame.
void AtFlip(uint64_t guest_flip);

// The draw's scissors as set (SetGraphicsDynamicParams), to cut and restore them.
void NoteScissors(uint32_t count, const vk::Rect2D* scissors, vk::Extent2D extent);

struct DrawInfo {
    char pass[80] {};
    uint32_t target_mask = 0, shader_mask = 0, export_modes = 0;
    uint32_t formats[8] {};
    uint32_t alpha_src = 0, alpha_dst = 0, separate = 0;
	uint64_t    vs        = 0;
	uint64_t    ps        = 0;
	const char* kind      = "";
	uint32_t    count     = 0;
	uint32_t    instances = 0;
	uint32_t    colors    = 0;
	bool        depth     = false;
	uint64_t    rt0       = 0;
	uint32_t    rt0_w     = 0;
	uint32_t    rt0_h     = 0;
	int         rt0_fmt   = 0;
	bool        blend     = false;
	uint32_t    blend_src = 0;
	uint32_t    blend_dst = 0;
	uint32_t    bindless  = 0; // bindless patches bound for the draw
	bool        gpu_args  = false;
	bool        mesh      = false;
};

// Right around the draw command, inside the rendering. can: the draw is one command in one
// rendering instance (not split per triangle or instance).
void Begin(RenderContext& context, CommandBuffer& buffer, bool can);
void End(CommandBuffer& buffer, const DrawInfo& info);
void NoteDispatch(uint64_t cs_hash);

// KYTY_PICK_DUMP: whether this shader was picked (cheap without KYTY_PICK_DUMP).
bool WantsDump(uint64_t hash);
void DumpGuest(const char* stage, uint64_t hash, std::span<const uint32_t> code);

} // namespace PickShader
} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PICKSHADER_H_
