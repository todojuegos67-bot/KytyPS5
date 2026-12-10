#include "common/proConfig.h"
#include "common/assert.h"
#include "common/emulatorConfig.h"
#include "common/portHooks.h"
#include "common/threads.h"
#include "gpu_blit_shaders/gpu_pssr_linear_spv.h"
#include "gpu_blit_shaders/taa_encode_spv.h"
#include "graphics/guest_gpu/pssr.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/fsr3FrameGen.h"
#include "graphics/host_gpu/renderer/barrierMerge.h"
#include "graphics/host_gpu/renderer/commandRecorder.h"
#include "graphics/host_gpu/renderer/image/image.h"
#include "graphics/host_gpu/renderer/pipeline/shaderResourceBarrier.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/renderer/upscaler/dlssg.h"
#include "graphics/host_gpu/renderer/upscaler/fsr.h"
#include "graphics/host_gpu/renderer/upscaler/fsr4.h"
#include "graphics/host_gpu/renderer/upscaler/ownImage.h"
#include "graphics/host_gpu/renderer/upscaler/sharpen.h"
#include "graphics/host_gpu/renderer/upscaler/xess.h"
#include "graphics/shader/shaderBindings.h"
#include "graphics/shader/shader.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/host_gpu/renderer/pipeline/descriptors.h"
#include "kernel/res3dGuard.h"
#include <atomic>
#include <chrono>
#include <cstdarg>
#include <mutex>
#include <unordered_map>
#include <vector>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <optional>
#include <string>

namespace Libs::Graphics {
namespace {

struct PssrParameters {
	uint32_t input_size[2];
	uint32_t output_size[2];
	uint32_t output_channels[4];
};

// A level's extent (the image's at level 0, halved per level, at least 1).
vk::Extent3D MipExtentOf(const ImageInfo& info, uint32_t level) {
	return {std::max(info.extent.width >> level, 1u), std::max(info.extent.height >> level, 1u),
	        std::max(info.extent.depth >> level, 1u)};
}

// Upscalers read and write with stages and accesses of their own.
void MemoryBarrier(vk::CommandBuffer command) {
	const vk::MemoryBarrier2 barrier {.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands,
	                                  .srcAccessMask = vk::AccessFlagBits2::eMemoryWrite,
	                                  .dstStageMask  = vk::PipelineStageFlagBits2::eAllCommands,
	                                  .dstAccessMask = vk::AccessFlagBits2::eMemoryRead |
	                                                   vk::AccessFlagBits2::eMemoryWrite};
	command.pipelineBarrier2(
	    vk::DependencyInfo {.memoryBarrierCount = 1, .pMemoryBarriers = &barrier});
}

// KYTY_WOLV_TARGET_WH (wv-settings BuildLaunch, "WxH"): the graphics mode's target resolution. Wolverine creates its
// Mfsr2 context at its display size (eboot FUN_03ec4100: *(0xbea3d64 + idx*0xe50), from the "TV" the emulator
// declares: 1920x1080 or 3840x2160 only) and composes its HUD afterwards on that 4K/1080p back buffer. So the
// upscaler writes into an image of the target size (its real output: 2560x1440 at PS5 Rendimiento), and that image
// is then scaled (linear) into the game's output texture: the 3D has the target resolution and the HUD, drawn later
// by the game at the display size, stays sharp. A target at or above the display size changes nothing.
// Below the render size (720p: the game's lowest level is 1664x936) the upscaler runs 1:1 (anti-aliasing only) and
// its image goes down to the target first, so the 3D is 1280x720 as asked.
vk::Extent2D TargetSize() {
	static const vk::Extent2D size = [] {
		vk::Extent2D r {};
		if (const char* v = std::getenv("KYTY_WOLV_TARGET_WH"); v != nullptr) {
			unsigned w = 0, h = 0;
			if (std::sscanf(v, "%ux%u", &w, &h) == 2 && w >= 320 && h >= 180 && w <= 7680 && h <= 4320) {
				r = {w, h};
			}
		}
		return r;
	}();
	return size;
}

// ---- taa-upscale: the game's TAA output in 10:10:10:2 UNORM (Wolverine base mode, log taa-afa2297) ----
// The base-mode TAA (FUN_03ec6e00, slot 0x169) writes its output (UAV0, set+0x13990+0x40) and keeps it as next frame's
// history (SRV1) in k10_10_10_2UNorm, render-target tiling, while its colour input (SRV0 set+0x4668) is linear HDR
// k11_11_10Float (texel probes: 0.0005..0.4). So the shader encodes the colour into 10 bits; the pass after it (slot
// 0x16a) decodes it. The shader's code is in the game's data (not in eboot: no AGC header there hashes to it), so the
// curve is measured instead: while it is unknown the game's TAA runs, and its history (its previous output) is
// compared texel by texel with its colour input (TaaEncodeSample); power curves, Reinhard and max-channel Reinhard,
// each with an exposure scale, are fitted (median). Once one fits, the upscaler writes linear RGBA16F into its own
// image, taa_encode.comp encodes it with that curve and a blit writes the game's output.
namespace TaaEncode {
std::atomic<int> g_state {0}; // 0 measuring, 1 measured, 2 not measurable (the game's TAA stays)
struct Curve {
	uint32_t mode = 0, swap = 0; // mode 0 power, 1 Reinhard, 2 max-channel Reinhard; swap: B, G, R
	float    k = 1.0f, p = 1.0f;
	float    err = 0.0f;
	uint32_t samples = 0;
} g_curve;
bool Ready() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_WOLV_TAA_ENCODE");
		return v != nullptr && std::atoi(v) != 0;
	}();
	return on && g_state.load(std::memory_order_acquire) == 1;
}
bool Enabled() {
	const char* v = std::getenv("KYTY_WOLV_TAA_ENCODE");
	return v != nullptr && std::atoi(v) != 0;
}

constexpr uint32_t kGrid = 16; // 256 points
struct SampleState {
	VkBuffer                              buffer  = VK_NULL_HANDLE;
	VmaAllocation                         memory  = VK_NULL_HANDLE;
	void*                                 mapped  = nullptr;
	vk::Format                            formats[2] {};
	bool                                  pending = false;
	std::chrono::steady_clock::time_point last {};
	uint32_t                              tries = 0;
} g_sample;

float Uf(uint32_t x, int mb) {
	const uint32_t e = x >> mb, m = x & ((1u << mb) - 1);
	return e == 0 ? std::ldexp(static_cast<float>(m), -14 - mb)
	       : e == 31 ? 65504.0f
	                 : std::ldexp(1.0f + m / static_cast<float>(1u << mb), static_cast<int>(e) - 15);
}
bool Decode(vk::Format f, uint32_t v, float out[3]) {
	switch (f) {
		case vk::Format::eB10G11R11UfloatPack32:
			out[0] = Uf(v & 0x7ff, 6), out[1] = Uf((v >> 11) & 0x7ff, 6), out[2] = Uf(v >> 22, 5);
			return true;
		case vk::Format::eA2B10G10R10UnormPack32:
			out[0] = (v & 1023) / 1023.0f, out[1] = ((v >> 10) & 1023) / 1023.0f, out[2] = ((v >> 20) & 1023) / 1023.0f;
			return true;
		case vk::Format::eA2R10G10B10UnormPack32:
			out[2] = (v & 1023) / 1023.0f, out[1] = ((v >> 10) & 1023) / 1023.0f, out[0] = ((v >> 20) & 1023) / 1023.0f;
			return true;
		default: return false;
	}
}
bool Is4ByteKnown(vk::Format f) {
	float t[3];
	return Decode(f, 0, t);
}

float Median(std::vector<float>& v) {
	std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
	return v[v.size() / 2];
}

// The texels of the last sample: x linear colour, e the game's encoded output. Sets g_state 1 when a curve fits.
void Fit() {
	const auto* words = static_cast<const uint32_t*>(g_sample.mapped);
	const uint32_t n  = kGrid * kGrid;
	std::vector<std::array<float, 3>> xs, es;
	for (uint32_t i = 0; i < n; ++i) {
		std::array<float, 3> x {}, e {};
		if (!Decode(g_sample.formats[0], words[i], x.data()) || !Decode(g_sample.formats[1], words[n + i], e.data())) return;
		xs.push_back(x);
		es.push_back(e);
	}
	struct Cand {
		uint32_t mode;
		float    p;
	};
	const Cand cands[] = {{0, 1.0f}, {0, 1.5f}, {0, 2.0f}, {0, 2.2f}, {0, 2.4f}, {0, 3.0f}, {0, 4.0f}, {1, 0.0f}, {2, 0.0f}};
	Curve best {};
	best.err = 1e9f;
	for (uint32_t swap = 0; swap < 2; ++swap) {
		for (const auto& c: cands) {
			std::vector<float> r;
			for (size_t i = 0; i < xs.size(); ++i) {
				const float* x = xs[i].data();
				float        e[3] = {es[i][swap ? 2 : 0], es[i][1], es[i][swap ? 0 : 2]};
				const float  emax = std::max(e[0], std::max(e[1], e[2]));
				for (int ch = 0; ch < 3; ++ch) {
					if (x[ch] < 1e-4f || e[ch] < 0.004f || e[ch] > 0.996f) continue;
					float inv = 0.0f;
					if (c.mode == 0) inv = std::pow(e[ch], c.p);
					else if (c.mode == 1) inv = e[ch] / (1.0f - e[ch]);
					else inv = e[ch] / std::max(1.0f - emax, 1e-3f);
					r.push_back(inv / x[ch]);
				}
			}
			if (r.size() < 60) continue;
			const float k = Median(r);
			if (!(k > 0.0f) || !std::isfinite(k)) continue;
			std::vector<float> d;
			d.reserve(r.size());
			for (const float v: r) d.push_back(std::fabs(v / k - 1.0f));
			const float err = Median(d);
			if (err < best.err) {
				best = {c.mode, swap, k, c.p, err, static_cast<uint32_t>(r.size())};
			}
		}
	}
	static const char* names[] = {"potencia", "Reinhard", "Reinhard (canal maximo)"};
	if (best.err < 0.12f) {
		g_curve = best;
		g_state.store(1, std::memory_order_release);
		std::fprintf(stderr, "[taa-upscale] codificacion de la salida 10:10:10:2 medida (muestra %u): %s p %.2f, escala %.4g, orden %s, "
		             "error mediano %.1f%% en %u canales -> el reescalador escribe la salida del juego\n",
		             g_sample.tries, names[best.mode], static_cast<double>(best.p), static_cast<double>(best.k),
		             best.swap ? "BGR" : "RGB", static_cast<double>(best.err) * 100.0, best.samples);
	} else {
		std::fprintf(stderr, "[taa-upscale] codificacion 10:10:10:2 (muestra %u): ninguna curva encaja (mejor %s p %.2f escala %.4g, "
		             "error %.1f%%, %u canales); se repite\n",
		             g_sample.tries, best.err < 1e8f ? names[best.mode] : "-", static_cast<double>(best.p),
		             static_cast<double>(best.k), static_cast<double>(best.err) * 100.0, best.samples);
	}
}

struct EncodePipeline {
	vk::DescriptorSetLayout set_layout = nullptr;
	vk::PipelineLayout      layout     = nullptr;
	vk::Pipeline            pipeline   = nullptr;
	bool                    failed     = false;
} g_pipe;
struct EncodePush {
	uint32_t mode, swap;
	float    k, p;
	uint32_t size[2];
};

// taa_encode.comp over a whole own image (RGBA16F), in place; layout General after it.
bool Encode(GraphicContext& graphics, vk::CommandBuffer command, Upscaler::OwnImage& image) {
	if (g_pipe.failed) return false;
	const auto device = graphics.device;
	if (g_pipe.pipeline == nullptr) {
		const vk::DescriptorSetLayoutBinding binding {0, vk::DescriptorType::eStorageImage, 1, vk::ShaderStageFlagBits::eCompute};
		vk::DescriptorSetLayoutCreateInfo    set_info {};
		set_info.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
		set_info.bindingCount = 1;
		set_info.pBindings    = &binding;
		const vk::PushConstantRange push {vk::ShaderStageFlagBits::eCompute, 0, sizeof(EncodePush)};
		vk::PipelineLayoutCreateInfo layout_info {};
		layout_info.setLayoutCount         = 1;
		layout_info.pSetLayouts            = &g_pipe.set_layout;
		layout_info.pushConstantRangeCount = 1;
		layout_info.pPushConstantRanges    = &push;
		vk::ShaderModuleCreateInfo module_info {};
		module_info.codeSize    = sizeof(TAA_ENCODE_SPV);
		module_info.pCode       = TAA_ENCODE_SPV;
		vk::ShaderModule module = nullptr;
		bool             ok     = device.createDescriptorSetLayout(&set_info, nullptr, &g_pipe.set_layout) == vk::Result::eSuccess &&
		              device.createPipelineLayout(&layout_info, nullptr, &g_pipe.layout) == vk::Result::eSuccess &&
		              device.createShaderModule(&module_info, nullptr, &module) == vk::Result::eSuccess;
		if (ok) {
			vk::ComputePipelineCreateInfo create {};
			create.stage.stage  = vk::ShaderStageFlagBits::eCompute;
			create.stage.module = module;
			create.stage.pName  = "main";
			create.layout       = g_pipe.layout;
			ok = device.createComputePipelines(nullptr, 1, &create, nullptr, &g_pipe.pipeline) == vk::Result::eSuccess;
		}
		if (module) device.destroyShaderModule(module, nullptr);
		if (!ok) {
			g_pipe.failed = true;
			std::fprintf(stderr, "[taa-upscale] codificacion 10:10:10:2: el pipeline no se pudo crear\n");
			return false;
		}
	}
	Upscaler::TransitionOwnImage(command, image, vk::ImageLayout::eGeneral);
	const vk::DescriptorImageInfo info {nullptr, image.view, vk::ImageLayout::eGeneral};
	vk::WriteDescriptorSet        write {};
	write.dstBinding      = 0;
	write.descriptorCount = 1;
	write.descriptorType  = vk::DescriptorType::eStorageImage;
	write.pImageInfo      = &info;
	const EncodePush push {g_curve.mode, g_curve.swap, g_curve.k, g_curve.p, {image.extent.width, image.extent.height}};
	command.bindPipeline(vk::PipelineBindPoint::eCompute, g_pipe.pipeline);
	command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, g_pipe.layout, 0, 1, &write);
	command.pushConstants(g_pipe.layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(push), &push);
	command.dispatch((image.extent.width + 7) / 8, (image.extent.height + 7) / 8, 1);
	Upscaler::FullBarrier(command);
	return true;
}

Upscaler::OwnImage g_output; // the upscaler's linear output at the game's output size (no graphics-mode target)
Upscaler::OwnImage g_zero;   // zero motion vectors (frames where the game made none: [0x0bea33cf] = 0)

// An own image of `extent` (recreated when it changes; frames in flight keep the old one until they end).
bool Make(RenderContext& context, Upscaler::OwnImage& image, vk::Extent2D extent, vk::Format format, vk::ImageUsageFlags usage) {
	if (image.image != nullptr && image.extent == extent && image.format == format) return true;
	auto& graphics = context.GetGraphics();
	if (image.image != nullptr) {
		context.GetCommandScheduler().DeferOperation([&graphics, old = image]() mutable { Upscaler::DestroyOwnImage(graphics, old); });
		image = {};
	}
	return Upscaler::CreateOwnImage(graphics, image, extent, format, usage);
}

Upscaler::OwnImage* OutputImage(RenderContext& context, vk::CommandBuffer command, vk::Extent2D extent) {
	const auto usage = vk::ImageUsageFlagBits::eStorage | vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferSrc |
	                   vk::ImageUsageFlagBits::eTransferDst;
	if (!Make(context, g_output, extent, vk::Format::eR16G16B16A16Sfloat, usage)) return nullptr;
	Upscaler::TransitionOwnImage(command, g_output, vk::ImageLayout::eGeneral);
	return &g_output;
}

// The game's null motion texture means "no motion" (Ghidra 0x03f147ed..0x03f16531: [0x0bea33cf] = 0 when the camera is
// the previous frame's and the level set is unchanged; the motion pass, 0x03ec5469, is then skipped and the TAA binds
// the null texture 0x09b8fac0): the upscalers get an image of zeros of the colour's size, which is exactly that.
Upscaler::OwnImage* ZeroMotion(RenderContext& context, vk::CommandBuffer command, vk::Extent2D extent) {
	const bool fresh = g_zero.image == nullptr || g_zero.extent != extent;
	if (!Make(context, g_zero, extent, vk::Format::eR16G16Sfloat,
	          vk::ImageUsageFlagBits::eStorage | vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst))
		return nullptr;
	if (fresh) {
		Upscaler::TransitionOwnImage(command, g_zero, vk::ImageLayout::eTransferDstOptimal);
		const vk::ClearColorValue       zero {std::array<float, 4> {0.0f, 0.0f, 0.0f, 0.0f}};
		const vk::ImageSubresourceRange all {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
		command.clearColorImage(g_zero.image, vk::ImageLayout::eTransferDstOptimal, &zero, 1, &all);
		std::fprintf(stderr, "[taa-upscale] vectores de movimiento a cero %ux%u (fotogramas sin movimiento del juego: 0x0bea33cf = 0)\n",
		             extent.width, extent.height);
	}
	Upscaler::TransitionOwnImage(command, g_zero, vk::ImageLayout::eGeneral);
	return &g_zero;
}
} // namespace TaaEncode

struct TargetImages {
	Upscaler::OwnImage upscaled; // the upscaler's output
	Upscaler::OwnImage reduced;  // the target, when it is below the render size
};
TargetImages g_target;

// Linear blit of a whole own image (layout: transfer source after it) into a region of `dst` (layout `dst_layout`).
void BlitOwn(vk::CommandBuffer command, Upscaler::OwnImage& src, vk::Image dst, vk::ImageLayout dst_layout,
             const VkImageSubresourceRange& dst_range, vk::Extent2D dst_extent) {
	Upscaler::TransitionOwnImage(command, src, vk::ImageLayout::eTransferSrcOptimal);
	vk::ImageBlit blit {};
	blit.srcSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	blit.dstSubresource = {vk::ImageAspectFlagBits::eColor, dst_range.baseMipLevel, dst_range.baseArrayLayer, 1};
	blit.srcOffsets[1]  = vk::Offset3D {static_cast<int32_t>(src.extent.width), static_cast<int32_t>(src.extent.height), 1};
	blit.dstOffsets[1]  = vk::Offset3D {static_cast<int32_t>(dst_extent.width), static_cast<int32_t>(dst_extent.height), 1};
	command.blitImage(src.image, vk::ImageLayout::eTransferSrcOptimal, dst, dst_layout, 1, &blit, vk::Filter::eLinear);
	Upscaler::FullBarrier(command);
}

void DestroyTargetImages(RenderContext& context) {
	auto& graphics = context.GetGraphics();
	Upscaler::DestroyOwnImage(graphics, g_target.upscaled);
	Upscaler::DestroyOwnImage(graphics, g_target.reduced);
}

// The image the upscaler writes when the target is below the game's output (null: the game's output itself).
Upscaler::OwnImage* TargetImage(RenderContext& m_context, vk::CommandBuffer command, vk::Extent2D render, vk::Extent2D output) {
	const auto target = TargetSize();
	if (target.width == 0 || (target.width >= output.width && target.height >= output.height)) {
		return nullptr;
	}
	// The upscaler never goes below the render size (no upscaler takes a larger input). It only grows, so the
	// game's dynamic resolution (1664x936 <-> 1792x1008) does not recreate it every few frames.
	static vk::Extent2D grown {};
	grown = {std::max(grown.width, render.width), std::max(grown.height, render.height)};
	const vk::Extent2D up {std::max(target.width, grown.width), std::max(target.height, grown.height)};
	const bool         reduce = up != target;
	auto&              graphics = m_context.GetGraphics();
	const auto         usage = vk::ImageUsageFlagBits::eStorage | vk::ImageUsageFlagBits::eSampled |
	                   vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst |
	                   vk::ImageUsageFlagBits::eColorAttachment;
	const auto make = [&](Upscaler::OwnImage& image, vk::Extent2D extent) {
		if (image.image != nullptr && image.extent == extent) return true;
		if (image.image != nullptr) {
			// Frames still in flight may use the old one.
			m_context.GetCommandScheduler().DeferOperation(
			    [&graphics, old = image]() mutable { Upscaler::DestroyOwnImage(graphics, old); });
			image = {};
		}
		return Upscaler::CreateOwnImage(graphics, image, extent, vk::Format::eR16G16B16A16Sfloat, usage);
	};
	if (!make(g_target.upscaled, up) || (reduce && !make(g_target.reduced, target))) {
		static bool said = false;
		if (!said) {
			said = true;
			std::fprintf(stderr, "[res3d] objetivo %ux%u: la imagen propia no se pudo crear; el reescalador sale a %ux%u\n",
			             target.width, target.height, output.width, output.height);
		}
		return nullptr;
	}
	static uint64_t last = 0;
	const uint64_t  key  = (uint64_t(render.width) << 48u) ^ (uint64_t(render.height) << 32u) ^
	                     (uint64_t(output.width) << 16u) ^ output.height;
	if (key != last) {
		last = key;
		std::fprintf(stderr, "[res3d] objetivo %ux%u: dibuja %ux%u -> reescalador %ux%u%s -> pantalla %ux%u\n", target.width,
		             target.height, render.width, render.height, up.width, up.height,
		             reduce ? (std::string(" -> reducido a ") + std::to_string(target.width) + "x" + std::to_string(target.height)).c_str() : "",
		             output.width, output.height);
	}
	Upscaler::TransitionOwnImage(command, g_target.upscaled, vk::ImageLayout::eGeneral);
	return &g_target.upscaled;
}

// Whether `format` takes a linear blit into it (BLIT_DST) and is not an integer format (a float source into an integer
// image is not a valid blit: undefined contents, black at best).
bool BlitDstOk(GraphicContext& graphics, vk::Format format) {
	const auto props = graphics.physical_device.getFormatProperties(format);
	const bool dst   = (props.optimalTilingFeatures & vk::FormatFeatureFlagBits::eBlitDst) != vk::FormatFeatureFlags {};
	const auto name  = vk::to_string(format);
	const bool integer = name.find("int") != std::string::npos; // Uint / Sint (Unorm/Snorm/Sfloat/Ufloat have no "int")
	return dst && !integer;
}

// Diagnosis of a black screen ([res3d] muestra): every ~3 s, one texel from the centre of the game's 3D input, the
// upscaler's own image and the game's output is copied into a host-visible buffer and logged (read on the next sample,
// long finished by then). input bright + upscaled black: the upscaler; upscaled bright + output black: the resolve;
// input black: the game's 3D itself (e.g. its no-ray-tracing path), not the port's scaling.
struct Probe {
	VkBuffer      buffer = VK_NULL_HANDLE;
	VmaAllocation memory = VK_NULL_HANDLE;
	void*         mapped = nullptr;
	vk::Format    formats[3] {};
	bool          pending = false;
	double        last    = -100.0;
	uint32_t      count   = 0;
};
Probe g_probe;

std::string TexelText(vk::Format format, const uint8_t* p) {
	char b[96];
	if (format == vk::Format::eR16G16B16A16Sfloat) {
		uint16_t h[4];
		std::memcpy(h, p, 8);
		const auto half = [](uint16_t v) {
			const int e = (v >> 10) & 31, m = v & 1023;
			const float f = e == 0 ? m / 16777216.0f : e == 31 ? (m ? NAN : INFINITY) : std::ldexp(1.0f + m / 1024.0f, e - 15);
			return (v & 0x8000) ? -f : f;
		};
		std::snprintf(b, sizeof(b), "rgba16f %.4g %.4g %.4g", half(h[0]), half(h[1]), half(h[2]));
	} else if (format == vk::Format::eB10G11R11UfloatPack32) {
		uint32_t v;
		std::memcpy(&v, p, 4);
		const auto uf = [](uint32_t x, int mb) {
			const uint32_t e = x >> mb, m = x & ((1u << mb) - 1);
			return e == 0 ? std::ldexp(static_cast<float>(m), -14 - mb) : e == 31 ? (m ? NAN : INFINITY)
			                                                                  : std::ldexp(1.0f + m / static_cast<float>(1u << mb), static_cast<int>(e) - 15);
		};
		std::snprintf(b, sizeof(b), "r11g11b10 %.4g %.4g %.4g", uf(v & 0x7ff, 6), uf((v >> 11) & 0x7ff, 6), uf(v >> 22, 5));
	} else {
		uint32_t v[2];
		std::memcpy(v, p, 8);
		std::snprintf(b, sizeof(b), "%s raw %08x%08x", vk::to_string(format).c_str(), v[1], v[0]);
	}
	return b;
}

// `images`: {input, upscaled (may be null), output}, each with its layout and extent at this point of the command.
void ProbeTexels(GraphicContext& graphics, vk::CommandBuffer command, const std::array<vk::Image, 3>& images,
                 const std::array<vk::ImageLayout, 3>& layouts, const std::array<vk::Extent2D, 3>& extents,
                 const std::array<vk::Format, 3>& formats) {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RES3D_PROBE");
		return v != nullptr && std::atoi(v) != 0;
	}();
	if (!on) return;
	const double now = static_cast<double>(std::clock()) / CLOCKS_PER_SEC; // CPU time: only spacing
	if (now - g_probe.last < 3.0) return;
	g_probe.last = now;
	if (g_probe.buffer == VK_NULL_HANDLE) {
		VkBufferCreateInfo create {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		create.size  = 64;
		create.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		VmaAllocationCreateInfo alloc {};
		alloc.usage = VMA_MEMORY_USAGE_AUTO;
		alloc.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
		VmaAllocationInfo info {};
		if (vmaCreateBuffer(graphics.allocator, &create, &alloc, &g_probe.buffer, &g_probe.memory, &info) != VK_SUCCESS) {
			g_probe.buffer = VK_NULL_HANDLE;
			return;
		}
		g_probe.mapped = info.pMappedData;
	}
	const char* names[3] = {"entrada 3D", "reescalador", "salida del juego"};
	if (g_probe.pending && g_probe.mapped != nullptr) {
		vmaInvalidateAllocation(graphics.allocator, g_probe.memory, 0, 64);
		std::string line;
		for (int i = 0; i < 3; i++) {
			if (g_probe.formats[i] == vk::Format::eUndefined) continue;
			line += std::string(line.empty() ? "" : " | ") + names[i] + ": " +
			        TexelText(g_probe.formats[i], static_cast<const uint8_t*>(g_probe.mapped) + 16 * i);
		}
		if (g_probe.count++ < 40 || (g_probe.count % 20) == 0)
			std::fprintf(stderr, "[res3d] muestra centro (%u): %s\n", g_probe.count, line.c_str());
	}
	for (int i = 0; i < 3; i++) {
		g_probe.formats[i] = vk::Format::eUndefined;
		if (!images[i] || extents[i].width == 0) continue;
		if (layouts[i] != vk::ImageLayout::eGeneral && layouts[i] != vk::ImageLayout::eTransferSrcOptimal) continue;
		vk::BufferImageCopy copy {};
		copy.bufferOffset     = 16 * i;
		copy.imageSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
		copy.imageOffset      = vk::Offset3D {static_cast<int32_t>(extents[i].width / 2), static_cast<int32_t>(extents[i].height / 2), 0};
		copy.imageExtent      = vk::Extent3D {1, 1, 1};
		command.copyImageToBuffer(images[i], layouts[i], vk::Buffer(g_probe.buffer), 1, &copy);
		g_probe.formats[i] = formats[i];
	}
	Upscaler::FullBarrier(command);
	g_probe.pending = true;
}

// After the upscaler: its own image (to the target first, if reduced) into the game's output, linearly.
// Returns false (nothing written) when the output's format does not take a linear blit.
bool ResolveTargetImage(GraphicContext& graphics, vk::CommandBuffer command, vk::Image output, vk::Format output_format,
                        const VkImageSubresourceRange& range, vk::Extent2D extent, bool encode = false,
                        Upscaler::OwnImage* own = nullptr) {
	static vk::Format checked = vk::Format::eUndefined;
	static bool       ok      = true;
	// taa-upscale's 10:10:10:2 output without a graphics-mode target: its own linear image, encoded, then blitted.
	if (own == &TaaEncode::g_output) {
		if (!BlitDstOk(graphics, output_format) || !TaaEncode::Encode(graphics, command, *own)) return false;
		BlitOwn(command, *own, output, vk::ImageLayout::eGeneral, range, extent);
		Upscaler::TransitionOwnImage(command, *own, vk::ImageLayout::eGeneral);
		return true;
	}
	Upscaler::OwnImage* from = &g_target.upscaled;
	const bool reduce = g_target.reduced.image != nullptr && g_target.reduced.extent == TargetSize() &&
	                    g_target.upscaled.extent != TargetSize();
	if (output_format != checked) {
		checked = output_format;
		ok      = BlitDstOk(graphics, output_format);
		const auto& src = reduce ? g_target.reduced.extent : g_target.upscaled.extent;
		std::fprintf(stderr, "[res3d] resolve: src %ux%u (%s) -> dst %ux%u (%s, capa %u, nivel %u) %s\n", src.width, src.height,
		             vk::to_string(g_target.upscaled.format).c_str(), extent.width, extent.height,
		             vk::to_string(output_format).c_str(), range.baseArrayLayer, range.baseMipLevel,
		             ok ? "ok (blit lineal)" : "fallo (formato sin BLIT_DST o entero): el reescalador sale a la salida del juego");
	}
	if (!ok) return false;
	if (encode && !reduce && !TaaEncode::Encode(graphics, command, g_target.upscaled)) return false;
	if (reduce) {
		Upscaler::TransitionOwnImage(command, g_target.reduced, vk::ImageLayout::eTransferDstOptimal);
		BlitOwn(command, g_target.upscaled, g_target.reduced.image, vk::ImageLayout::eTransferDstOptimal,
		        {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}, g_target.reduced.extent);
		from = &g_target.reduced;
		if (encode && !TaaEncode::Encode(graphics, command, g_target.reduced)) return false;
	}
	BlitOwn(command, *from, output, vk::ImageLayout::eGeneral, range, extent);
	Upscaler::TransitionOwnImage(command, g_target.upscaled, vk::ImageLayout::eGeneral);
	return true;
}

// Whether the target path can be used for this output (format checked once; false: the upscaler writes the output).
bool TargetResolvable(GraphicContext& graphics, vk::Format output_format) {
	static vk::Format f  = vk::Format::eUndefined;
	static bool       ok = true;
	if (output_format != f) {
		f  = output_format;
		ok = BlitDstOk(graphics, output_format);
	}
	return ok;
}

// The output PSSR (Mfsr2, Pro) writes: 11:11:10 float, 256 B tiles. The game's TAA output (taa-upscale, base mode)
// may also be RGBA16F and in 4 KB / 64 KB tiles: the upscalers write it through their own image and a blit.
bool TaaOutputOk(const ShaderTextureResource& d) {
	const auto f = d.Format();
	const auto t = d.TileMode();
	if (f == Prospero::BufferFormat::k11_11_10Float && t == Prospero::TileMode::kStandard256B) return true;
	// taa-upscale's 10:10:10:2 output (render-target tiling), once its encoding is measured: through an own image.
	if (f == Prospero::BufferFormat::k10_10_10_2UNorm && TaaEncode::Ready() &&
	    (t == Prospero::TileMode::kRenderTarget || t == Prospero::TileMode::kStandard256B ||
	     t == Prospero::TileMode::kStandard4KB || t == Prospero::TileMode::kStandard64KB))
		return true;
	return Config::TaaUpscaleEnabled() && Pssr::IsColorFormat(f) &&
	       (t == Prospero::TileMode::kStandard256B || t == Prospero::TileMode::kStandard4KB ||
	        t == Prospero::TileMode::kStandard64KB);
}

// ---- taa-upscale (Wolverine, PS5 base mode, KYTY_WOLV_UPSCALE_TAA=1) ----
// Ghidra (eboot PPSA03671 v01.001.005, base 0; runtime +0x900000000):
//  - job "TemporalAa" FUN_03ec6e00 (job table 0x0be9ff80, right before Mfsr2 0x0be9ff88 / FUN_03ec4720).
//    view = [0x0bea3050]; level set = [view+0x25a0] (the DRS render-target set, res3dGuard.h).
//    Main dispatch: shader slot 0x168, or 0x169 when the output size [out+0x1cc] differs from the 3D size
//    [set+0x479c] (the upscaling TAA), or 0x16e when [0x0bea2965] = 1; the shader handles are
//    [0x0beb2258] + slot*0x28 (made lazily by FUN_03f85f40 from the table [0x0beb2280]).
//    Groups ((w+7)/8, (h+7)/8, 1) of the output size. UAV 0 = output set+0x13990 (or +0x13f30 when [0x0beab14c]) +0x40;
//    SRV 0 = colour set+0x4668 (target +0x45d0, +0x88+0x10), 1 = history (the previous output), 2 = motion vectors
//    set+0x60b8+0x10 (only when [0x0bea33cf], else the null texture 0x09b8fac0), 3 = set+0xbdd0+0x98 (optional),
//    4 = depth set+0x41c8, 5 = set+0xbbf0+0x98, 6 = set+0x4488.
//    Constants (0xe0 bytes, ring FUN_03f0aac0): +0x00 reprojection matrix (view [0..3] x inverse [0x530..0x560],
//    FUN_039f4730 / FUN_03a62610), +0x40 view [0x3b0], +0xb8/+0xbc jitter in render pixels =
//    (w * 0.5 * jx, h * -0.5 * jy) with (jx, jy) the NDC jitter at [view+0x428] (0x077f0350 = {0.5, -0.5}) -
//    the same formula FUN_03ec4720 hands Mfsr2 (its parameters +0x44), with motion scale (-1, -1) (+0x4c).
//  - a second dispatch (slot 0x16a) then reads the TAA output (+0x98) and writes set+0x137b0/+0x13d50 (the frame's
//    final colour, [0x0bea3170]): it is left to the game.
// Here the main dispatch is replaced by a PSSR request on the same inputs (ProcessPssr: DLSS / FSR 3.1 / FSR 4 / XeSS),
// written to the TAA's output; the history the game would read next frame is that output (unused: its TAA no longer runs).
namespace Taa {
constexpr uint64_t kView = 0x0bea3050, kHandles = 0x0beb2258, kMotionOn = 0x0bea33cf;
constexpr uint32_t kSlots[] = {0x168, 0x169, 0x16e};

struct Stats {
	std::atomic<uint64_t> done {0}, fallback {0};
	std::atomic<int64_t>  last_report {0};
} g_stats;

template <class T> bool Get(uint64_t eboot, T* out) {
	const uint64_t base = Kernel::Res3dGuard::EbootBase();
	return base != 0 && Kernel::Res3dGuard::ReadGuest(base + eboot, out, sizeof(T));
}
template <class T> bool At(uint64_t addr, T* out) {
	return Kernel::Res3dGuard::ReadGuest(addr, out, sizeof(T));
}

// Whether a qword or (address >> 8) dword equal to the shader's code address is in the first 0x200 bytes of p.
bool Holds(uint64_t p, uint64_t code) {
	std::array<uint64_t, 64> q {};
	if (p == 0 || p == ~0ull || !At(p, &q)) return false;
	for (const auto v: q) {
		if (v == code || (v & 0xFFFFFFFFFFull) == code) return true;
		if (static_cast<uint32_t>(v) == static_cast<uint32_t>(code >> 8u) ||
		    static_cast<uint32_t>(v >> 32u) == static_cast<uint32_t>(code >> 8u))
			return true;
	}
	return false;
}

// The CS address -> TAA slot (0 = not the TAA). Looked up in the game's shader handles (and one pointer deeper).
uint32_t SlotOf(uint64_t code) {
	static std::mutex                             m;
	static std::unordered_map<uint64_t, uint32_t> known; // code -> slot | (handles mask << 16)
	uint64_t table = 0;
	if (!Get(kHandles, &table) || table == 0) return 0;
	uint32_t mask = 0;
	std::array<uint64_t, 3> handles {};
	for (size_t i = 0; i < handles.size(); ++i) {
		if (At(table + kSlots[i] * 0x28ull, &handles[i]) && handles[i] != 0 && handles[i] != ~0ull) mask |= 1u << i;
	}
	std::lock_guard lock(m);
	if (const auto it = known.find(code); it != known.end() && (it->second >> 16u) == mask) return it->second & 0xffffu;
	uint32_t slot = 0;
	for (size_t i = 0; i < handles.size() && slot == 0; ++i) {
		if ((mask & (1u << i)) == 0) continue;
		if (Holds(handles[i], code)) {
			slot = kSlots[i];
			break;
		}
		std::array<uint64_t, 16> inner {};
		if (!At(handles[i], &inner)) continue;
		for (const auto p: inner) {
			if (p > 0x10000 && (p >> 47u) == 0 && Holds(p, code)) {
				slot = kSlots[i];
				break;
			}
		}
	}
	known[code] = slot | (mask << 16u);
	return slot;
}

// KYTY_WOLV_TAA_HASH=hex[,hex]: shader hashes taken as the TAA without the handle lookup.
bool HashListed(uint64_t hash) {
	static const std::vector<uint64_t> list = [] {
		std::vector<uint64_t> v;
		if (const char* e = std::getenv("KYTY_WOLV_TAA_HASH"); e != nullptr) {
			std::string s(e);
			size_t      p = 0;
			while (p < s.size()) {
				const size_t c = s.find(',', p);
				v.push_back(std::strtoull(s.substr(p, c == std::string::npos ? std::string::npos : c - p).c_str(), nullptr, 16));
				if (c == std::string::npos) break;
				p = c + 1;
			}
		}
		return v;
	}();
	return std::find(list.begin(), list.end(), hash) != list.end();
}

float EnvFloat(const char* name, float def) {
	const char* v = std::getenv(name);
	return v != nullptr && v[0] != 0 ? static_cast<float>(std::atof(v)) : def;
}

void Log(const char* fmt, ...) {
	va_list args;
	va_start(args, fmt);
	std::fputs("[taa-upscale] ", stderr);
	std::vfprintf(stderr, fmt, args);
	va_end(args);
}
} // namespace Taa

} // namespace

RenderExecutor::~RenderExecutor() {
	m_upscaler_contexts.clear(); // each feature releases its upscaler's resources
	DestroyTargetImages(m_context);
	for (const auto& context: m_fsr_contexts) {
		Fsr3::Destroy(context.fsr);
	}
	const auto device = m_context.GetGraphics().device;
	device.destroyPipeline(m_pssr_pipeline, nullptr);
	device.destroyPipelineLayout(m_pssr_pipeline_layout, nullptr);
	device.destroyDescriptorSetLayout(m_pssr_descriptor_layout, nullptr);
}

bool RenderExecutor::Upscale(vk::CommandBuffer command, const Pssr::Request& request,
                             Dlss::Inputs& inputs) {
	const auto release = [&](std::unique_ptr<Upscaler::Feature>& feature) {
		if (feature != nullptr) {
			m_context.GetCommandScheduler().DeferOperation(
			    [feature = std::move(feature)]() mutable { feature.reset(); });
		}
	};
	auto context =
	    std::ranges::find(m_upscaler_contexts, request.context, &UpscalerContext::context);
	bool reset = (request.flags & Pssr::kReset) != 0;
	if (context == m_upscaler_contexts.end() || !Dlss::Takes(context->creation, request, inputs)) {
		// A render size the upscaler can't take scales linearly.
		const auto creation = Upscaler::Choose(request, inputs);
		if (!creation) {
			return false;
		}
		if (context != m_upscaler_contexts.end()) {
			release(context->feature);
		} else {
			// A library has at most four contexts.
			if (m_upscaler_contexts.size() == 4) {
				release(m_upscaler_contexts.front().feature);
				m_upscaler_contexts.erase(m_upscaler_contexts.begin());
			}
			context = m_upscaler_contexts.insert(m_upscaler_contexts.end(),
			                                     {request.context, {}, nullptr});
		}
		context->creation = *creation;
		context->feature  = Upscaler::Create(command, *creation);
		reset             = true;
	}
	// A failed create or evaluate forgets the context, so the next frame creates it again (as UpscaleFsr).
	if (context->feature == nullptr) {
		m_upscaler_contexts.erase(context);
		return false;
	}
	MemoryBarrier(command);
	// The upscaler records through its own driver pointers: the barrier merge must not take what
	// follows as still behind this barrier.
	NoteUnhookedCommands(command);
	if (!context->feature->Evaluate(command, request, inputs, reset)) {
		release(context->feature);
		m_upscaler_contexts.erase(context);
		return false;
	}
	NoteUnhookedCommands(command);
	MemoryBarrier(command);
	return true;
}

bool RenderExecutor::UpscaleFsr(vk::CommandBuffer command, const Pssr::Request& request,
                                const Fsr3::Inputs& inputs) {
	const auto release = [&](Fsr3::Context* fsr) {
		if (fsr != nullptr) {
			m_context.GetCommandScheduler().DeferOperation([fsr] { Fsr3::Destroy(fsr); });
		}
	};
	auto creation = Fsr3::CreationFor(request, inputs);
	auto context  = std::ranges::find(m_fsr_contexts, request.context, &FsrContext::context);
	bool reset    = (request.flags & Pssr::kReset) != 0;
	// The game's dynamic resolution swaps between input images of different sizes (1664x936 and
	// 1792x1008 at the Pro title, ~6 times a second): a context made for the larger serves both.
	const auto fits = [&](const Fsr3::Creation& have) {
		return have.max_width >= creation.max_width && have.max_height >= creation.max_height &&
		       have.output_width == creation.output_width &&
		       have.output_height == creation.output_height && have.flags == creation.flags;
	};
	if (context == m_fsr_contexts.end() || !fits(context->creation)) {
		if (context != m_fsr_contexts.end()) {
			creation.max_width  = std::max(creation.max_width, context->creation.max_width);
			creation.max_height = std::max(creation.max_height, context->creation.max_height);
			release(context->fsr);
		} else {
			// A library has at most four contexts.
			if (m_fsr_contexts.size() == 4) {
				release(m_fsr_contexts.front().fsr);
				m_fsr_contexts.erase(m_fsr_contexts.begin());
			}
			context = m_fsr_contexts.insert(m_fsr_contexts.end(), {request.context, {}, nullptr});
		}
		context->creation = creation;
		context->fsr      = Fsr3::Create(m_context.GetGraphics(), creation);
		reset             = true;
	}
	// A failed context is forgotten: its creation would still fit the next request, which would then scale linearly
	// without trying again.
	if (context->fsr == nullptr) {
		m_fsr_contexts.erase(context);
		return false;
	}
	MemoryBarrier(command);
	NoteUnhookedCommands(command);
	if (!Fsr3::Dispatch(context->fsr, command, request, inputs, reset)) {
		release(context->fsr);
		m_fsr_contexts.erase(context);
		return false;
	}
	if (Fsr3::FrameGen::Enabled()) {
		Fsr3::FrameGen::Prepare(command, request, inputs, reset);
	}
	NoteUnhookedCommands(command);
	MemoryBarrier(command);
	return true;
}

void RenderExecutor::ProcessPssr(CommandBuffer& buffer, const Pssr::Request& request) {
	EXIT_IF(buffer.IsInvalid());
	m_context.GetCommandScheduler().PopPendingOperations();
	Common::LockGuard lock(m_context.GetMutex());
	ShaderTextureResource input_descriptor {}, output_descriptor {};
	std::copy_n(request.input, 8, input_descriptor.fields);
	std::copy_n(request.output, 8, output_descriptor.fields);
	const auto is_2d = [](const ShaderTextureResource& descriptor) {
		return !descriptor.IsNull() &&
		       (descriptor.Type() == Prospero::ImageType::kColor2D ||
		        descriptor.Type() == Prospero::ImageType::kColor2DArray) &&
		       descriptor.TileMode() != Prospero::TileMode::kDepth;
	};
	EXIT_IF(!is_2d(input_descriptor) || !is_2d(output_descriptor) ||
	        !Pssr::IsColorFormat(input_descriptor.Format()) ||
	        !TaaOutputOk(output_descriptor) ||
	        output_descriptor.BaseLevel() != 0 || output_descriptor.LastLevel() != 0 ||
	        output_descriptor.MaxMip() != 0 || output_descriptor.BaseArray5() != 0 ||
	        output_descriptor.Depth() != 0 || request.width == 0 || request.height == 0);
	const auto input_width = std::max(1u, (input_descriptor.Width5() + 1u) >>
	                                         input_descriptor.BaseLevel());
	const auto input_height = std::max(1u, (input_descriptor.Height5() + 1u) >>
	                                          input_descriptor.BaseLevel());
	EXIT_IF(request.width > input_width || request.height > input_height);
	// taa-upscale: the game's TAA output in 10:10:10:2 UNORM holds its encoded colour (TaaEncode): the upscaler writes
	// an own linear image, encoded and blitted into it.
	const bool encoded = output_descriptor.Format() == Prospero::BufferFormat::k10_10_10_2UNorm;
	// taa-upscale: no motion texture (the game made none this frame): zero motion vectors (TaaEncode::ZeroMotion).
	ShaderTextureResource motion_descriptor {};
	std::copy_n(request.motion, 8, motion_descriptor.fields);
	const bool zero_motion = motion_descriptor.IsNull();
	PssrParameters parameters {{request.width, request.height},
	                           {output_descriptor.Width5() + 1u, output_descriptor.Height5() + 1u},
	                           {4, 4, 4, 4}};
	for (uint32_t component = 0; component < 3; ++component) {
		for (uint32_t source = 0; source < 4; ++source) {
			if (GetDstSel(output_descriptor.DstSelXYZW(), source) == 4u + component) {
				parameters.output_channels[component] = source;
				break;
			}
		}
	}
	const auto resolve = [&](const uint32_t* words, bool output) {
		ShaderRecompiler::IR::ImageResource resource {};
		resource.resource_class = output ? ShaderRecompiler::IR::ImageResourceClass::Storage
		                                 : ShaderRecompiler::IR::ImageResourceClass::Sampled;
		resource.numeric_class = Prospero::TextureNumericClass::Float;
		resource.dimension = ShaderRecompiler::Decoder::ImageDimension::Dim2D;
		resource.read = !output;
		resource.written = output;
		ShaderRecompiler::IR::DescriptorValue value {};
		std::copy_n(words, 8, value.dwords.begin());
		value.dword_count = 8;
		if (!output) { // la clase numerica sale del formato (vista stencil k8UInt de la profundidad -> Uint)
			ShaderTextureResource d {};
			std::copy_n(words, 8, d.fields);
			resource.numeric_class = Prospero::SampledTextureNumericClass(d.Format());
		}
		auto binding = ResolveTexture(resource, value);
		binding.desc.view_info.level_count = 1;
		binding.desc.view_info.min_lod = 0;
		return binding;
	};
	auto& cache = m_context.GetTextureCache();
	auto input = resolve(request.input, false);
	BindImage(input.image_id, false);
	auto output = resolve(request.output, true);
	BindImage(output.image_id, true);
	EXIT_IF(input.desc.info.data.address < output.desc.info.data.End() &&
	        output.desc.info.data.address < input.desc.info.data.End());
	// Depth, motion vectors and exposure for DLSS or FSR, which write the output unswizzled.
	const std::array<const uint32_t*, 3>         dlss_words {request.depth, request.motion,
	                                                         request.exposure};
	std::array<std::optional<TextureBinding>, 3> dlss_bindings;
	// Upstream's upscaler (DLSS, or FSR from AMD's DLLs) when one is up; else the built-in FSR 3.1 when FSR is chosen.
	const bool dlss = Upscaler::Enabled() && Dlss::Accepts(request);
	const bool fsr  = !Upscaler::Enabled() && Config::GetPssrUpscaler() == Config::PssrUpscaler::FSR &&
	                 Fsr3::Accepts(request);
	// wolv-upscalers: XeSS and FSR 4 on the same PSSR inputs; DLSS-G copies PSSR's depth and motion for the present.
	const bool temporal = (request.flags & Pssr::kSpatialOnly) == 0;
	const bool xess  = temporal && Config::GetPssrUpscaler() == Config::PssrUpscaler::XeSS && Xess::Ready();
	const bool fsr4  = temporal && Config::GetPssrUpscaler() == Config::PssrUpscaler::FSR4 && Fsr4::Ready();
	const bool dlssg = temporal && Dlssg::Active();
	// --pssr-upscaler DLSS: DLSS super resolution through NVIDIA Streamline (dlssg.cpp, as Demon's Souls), with the same
	// shared inputs as XeSS / FSR 4. Frank's direct NGX path (dlss.cpp, `dlss` above) is no longer loaded in the port:
	// its 3 device extensions crashed the driver at vkCreateDevice (RTX 5080), and Streamline's interposer is the loader.
	const bool dlss_sl = temporal && Config::GetPssrUpscaler() == Config::PssrUpscaler::DLSS && Dlssg::SrReady();
	if ((dlss || fsr || xess || fsr4 || dlssg || dlss_sl) && parameters.output_channels[0] == 0 &&
	    parameters.output_channels[1] == 1 && parameters.output_channels[2] == 2) {
		for (size_t i = 0; i < dlss_words.size(); ++i) {
			ShaderTextureResource descriptor {};
			std::copy_n(dlss_words[i], 8, descriptor.fields);
			if (!descriptor.IsNull()) {
				dlss_bindings[i] = resolve(dlss_words[i], false);
				BindImage(dlss_bindings[i]->image_id, false);
			}
		}
	}
	const auto acquire = [&](TextureBinding& binding, const uint32_t* words, bool storage) {
		auto& previous = cache.GetImage(binding.image_id);
		if (!previous.registered || previous.binding.needs_rebind) {
			previous.binding = {};
			binding = resolve(words, storage);
			BindImage(binding.image_id, storage);
		}
		binding.image_view = cache.FindTexture(binding.image_id, binding.desc);
	};
	for (size_t i = 0; i < dlss_words.size(); ++i) {
		if (dlss_bindings[i]) {
			acquire(*dlss_bindings[i], dlss_words[i], false);
		}
	}
	acquire(input, request.input, false);
	acquire(output, request.output, true);
	auto& source = cache.GetImage(input.image_id);
	auto& destination = cache.GetImage(output.image_id);
	const auto& source_view = input.desc.view_info;
	const auto& destination_view = output.desc.view_info;
	EXIT_IF(source.info.IsDepth() || destination.info.IsDepth() ||
	        source.backing.samples != 1 || destination.backing.samples != 1 ||
	        (input.image_id == output.image_id &&
	         source_view.base_level == destination_view.base_level &&
	         source_view.base_layer == destination_view.base_layer));

	buffer.EndRendering();
	const auto command = buffer.Handle();
	Upscaler::OwnImage* zero = zero_motion && dlss_bindings[0]
	                               ? TaaEncode::ZeroMotion(m_context, command,
	                                                       {source.backing.extent.width, source.backing.extent.height})
	                               : nullptr;
	if (zero != nullptr) NoteUnhookedCommands(command);
	const auto range   = [](const ImageViewInfo& view) {
		return ImageSubresourceRange {view.base_level, 1, view.base_layer, 1};
	};
	source.Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eShaderRead, range(source_view),
	               command);
	destination.Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eShaderWrite,
	                    range(destination_view), command);
	// The PSSR inputs as upscalers take them (DLSS's resource description, shared by XeSS, FSR 4 and DLSS-G).
	const auto shared_resource = [&](const TextureBinding& binding, bool write) {
		const auto& image  = cache.GetImage(binding.image_id);
		const auto& view   = binding.desc.view_info;
		const auto  extent = MipExtentOf(binding.desc.info, view.base_level);
		const bool  depth  = image.info.IsDepth();
		const auto  aspect = depth ? vk::ImageAspectFlagBits::eDepth : view.aspect;
		return Dlss::Resource {
		    .view       = static_cast<VkImageView>(binding.image_view),
		    .image      = static_cast<VkImage>(image.backing.image),
		    .range      = {static_cast<VkImageAspectFlags>(aspect), view.base_level, 1, view.base_layer, 1},
		    .format     = static_cast<VkFormat>(depth ? image.backing.format : view.format),
		    .width      = extent.width,
		    .height     = extent.height,
		    .read_write = write};
	};
	const bool have_inputs = dlss_bindings[0].has_value() && (dlss_bindings[1].has_value() || zero != nullptr);
	const auto zero_resource = [&] {
		return Dlss::Resource {.view       = static_cast<VkImageView>(zero->view),
		                       .image      = static_cast<VkImage>(zero->image),
		                       .range      = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1},
		                       .format     = static_cast<VkFormat>(zero->format),
		                       .width      = zero->extent.width,
		                       .height     = zero->extent.height,
		                       .read_write = 0};
	};
	if (have_inputs && (xess || fsr4 || dlssg || dlss_sl)) {
		for (const auto& binding: dlss_bindings) {
			if (binding) {
				cache.GetImage(binding->image_id)
				    .Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eShaderRead,
				             range(binding->desc.view_info), command);
			}
		}
	}
	Dlss::Resource shared_exposure = dlss_bindings[2] ? shared_resource(*dlss_bindings[2], false) : Dlss::Resource {};
	Dlss::Inputs   shared_inputs {};
	if (have_inputs) {
		shared_inputs = {shared_resource(input, false), shared_resource(*dlss_bindings[0], false),
		                 dlss_bindings[1] ? shared_resource(*dlss_bindings[1], false) : zero_resource(),
		                 dlss_bindings[2] ? &shared_exposure : nullptr, shared_resource(output, true)};
	}
	// DLSS-G's copies of this frame's depth and motion (after the upscale, whichever ran).
	const auto prepare_framegen = [&] {
		if (dlssg && have_inputs) {
			NoteUnhookedCommands(command);
			Dlssg::Prepare(m_context.GetGraphics(), command, request, shared_inputs, (request.flags & Pssr::kReset) != 0);
			NoteUnhookedCommands(command);
		}
		// FSR 3.1 frame generation with another upscaler (DLSS / XeSS / FSR 4 / linear) in the TAA route: the same
		// depth and motion vectors the upscaler took (the built-in FSR 3.1 prepares it itself, UpscaleFsr).
		if (!fsr && have_inputs && Config::TaaUpscaleEnabled() && Fsr3::FrameGen::Enabled()) {
			const auto img = [&](const TextureBinding& binding, uint32_t w, uint32_t h) {
				const auto& image = cache.GetImage(binding.image_id);
				const bool  depth = image.info.IsDepth();
				return Fsr3::Image {
				    .image   = static_cast<VkImage>(image.backing.image),
				    .format  = static_cast<VkFormat>(depth ? image.backing.format : binding.desc.view_info.format),
				    .width   = w != 0 ? w : image.backing.extent.width,
				    .height  = h != 0 ? h : image.backing.extent.height,
				    .depth   = depth,
				    .stencil = depth && image.backing.format != vk::Format::eD32Sfloat &&
				               image.backing.format != vk::Format::eD16Unorm};
			};
			for (const auto& binding: dlss_bindings) {
				if (binding) {
					cache.GetImage(binding->image_id)
					    .Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eShaderRead, std::nullopt, command);
				}
			}
			const Fsr3::Image  fg_motion = dlss_bindings[1] ? img(*dlss_bindings[1], 0, 0)
			                                                : Fsr3::Image {.image   = static_cast<VkImage>(zero->image),
			                                                               .format  = static_cast<VkFormat>(zero->format),
			                                                               .width   = zero->extent.width,
			                                                               .height  = zero->extent.height,
			                                                               .depth   = false,
			                                                               .stencil = false};
			const Fsr3::Inputs fg_inputs {img(input, request.width, request.height), img(*dlss_bindings[0], 0, 0),
			                              fg_motion, nullptr,
			                              img(output, parameters.output_size[0], parameters.output_size[1])};
			NoteUnhookedCommands(command);
			Fsr3::FrameGen::Prepare(command, request, fg_inputs, (request.flags & Pssr::kReset) != 0);
			NoteUnhookedCommands(command);
			static std::atomic<bool> once {false};
			if (!once.exchange(true))
				std::fprintf(stderr, "[fg] FSR 3.1 frame generation alimentada desde el TAA (profundidad + movimiento %ux%u, reescalador %d)\n",
				     request.width, request.height, static_cast<int>(Config::GetPssrUpscaler()));
		}
	};
	if (have_inputs && (xess || fsr4 || dlss_sl)) {
		MemoryBarrier(command);
		NoteUnhookedCommands(command);
		// The graphics mode's target below the game's output: the upscaler writes an image of the target size.
		const Dlss::Resource game_output = shared_inputs.output;
		// The blit and the probe act on the backing image: its format, not the view's.
		const vk::Format out_backing = cache.GetImage(output.image_id).backing.format;
		const vk::Format in_backing  = cache.GetImage(input.image_id).backing.format;
		Upscaler::OwnImage*  own         = TargetResolvable(m_context.GetGraphics(), out_backing)
		                                       ? TargetImage(m_context, command, {request.width, request.height},
		                                                     {game_output.width, game_output.height})
		                                       : nullptr;
		// 10:10:10:2 output without a graphics-mode target: the upscaler's own linear image at the output size.
		if (own == nullptr && encoded && TargetResolvable(m_context.GetGraphics(), out_backing))
			own = TaaEncode::OutputImage(m_context, command, {game_output.width, game_output.height});
		if (encoded && own == nullptr) {
			std::fprintf(stderr, "[taa-upscale] salida 10:10:10:2 %s: sin imagen propia, no se escribe\n", vk::to_string(out_backing).c_str());
			ResetBindings();
			return;
		}
		PortHooks::g_upscaled_size.store(own != nullptr ? (own->extent.width << 16u) | own->extent.height
		                                                : (std::min(game_output.width, 0xffffu) << 16u) | std::min(game_output.height, 0xffffu),
		                                 std::memory_order_relaxed);
		Dlss::Inputs         inputs      = shared_inputs;
		if (own != nullptr) {
			inputs.output = {.view       = static_cast<VkImageView>(own->view),
			                 .image      = static_cast<VkImage>(own->image),
			                 .range      = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1},
			                 .format     = static_cast<VkFormat>(own->format),
			                 .width      = own->extent.width,
			                 .height     = own->extent.height,
			                 .read_write = 1};
		}
		const bool reset = (request.flags & Pssr::kReset) != 0;
		const bool done  = dlss_sl ? Dlssg::SrUpscale(command, request, inputs, reset)
		                   : xess  ? Xess::Upscale(command, request, inputs, reset)
		                           : Fsr4::Upscale(m_context.GetGraphics(), command, request, inputs, reset);
		NoteUnhookedCommands(command);
		MemoryBarrier(command);
		if (done) {
			if (xess || dlss_sl) {
				// KYTY_UPSCALE_SHARPNESS (FSR 4 has its own RCAS).
				Sharpen::Apply(m_context.GetGraphics(), command, inputs.output);
				NoteUnhookedCommands(command);
			}
			if (own != nullptr) {
				ResolveTargetImage(m_context.GetGraphics(), command, vk::Image(game_output.image),
				                   out_backing, game_output.range,
				                   {game_output.width, game_output.height}, encoded, own);
				NoteUnhookedCommands(command);
			}
			ProbeTexels(m_context.GetGraphics(), command,
			            {vk::Image(shared_inputs.color.image), own != nullptr ? own->image : vk::Image {}, vk::Image(game_output.image)},
			            {vk::ImageLayout::eGeneral, vk::ImageLayout::eGeneral, vk::ImageLayout::eGeneral},
			            {vk::Extent2D {request.width, request.height}, own != nullptr ? own->extent : vk::Extent2D {},
			             vk::Extent2D {game_output.width, game_output.height}},
			            {in_backing, own != nullptr ? own->format : vk::Format::eUndefined, out_backing});
			NoteUnhookedCommands(command);
			prepare_framegen();
			ResetBindings();
			return;
		}
	}
	if (dlss_bindings[0] && dlss_bindings[1] && dlss && !encoded) {
		// Whether a binding is a whole one-level, one-layer image, unswizzled in its channels.
		const auto raw = [&](const TextureBinding& binding, uint32_t channels) {
			const auto&      image  = cache.GetImage(binding.image_id);
			const auto&      view   = binding.desc.view_info;
			const auto       extent = MipExtentOf(binding.desc.info, view.base_level);
			const std::array swizzles {view.mapping.r, view.mapping.g, view.mapping.b};
			for (uint32_t i = 0; i < channels; ++i) {
				if (swizzles[i] != vk::ComponentSwizzle::eIdentity &&
				    swizzles[i] != static_cast<vk::ComponentSwizzle>(VK_COMPONENT_SWIZZLE_R + i)) {
					return false;
				}
			}
			return view.base_level == 0 && view.base_layer == 0 && image.backing.layers == 1 &&
			       image.backing.mip_levels == 1 && image.backing.samples == 1 &&
			       image.backing.extent.width == extent.width &&
			       image.backing.extent.height == extent.height;
		};
		const auto resource = [&](const TextureBinding& binding, bool write) {
			const auto& image  = cache.GetImage(binding.image_id);
			const auto& view   = binding.desc.view_info;
			const auto  extent = MipExtentOf(binding.desc.info, view.base_level);
			// Upscalers take a depth image in its backing format and depth aspect.
			const bool depth  = image.info.IsDepth();
			const auto aspect = depth ? vk::ImageAspectFlagBits::eDepth : view.aspect;
			return Dlss::Resource {
			    .view       = static_cast<VkImageView>(binding.image_view),
			    .image      = static_cast<VkImage>(image.backing.image),
			    .range      = {static_cast<VkImageAspectFlags>(aspect), view.base_level, 1,
			                   view.base_layer, 1},
			    .format     = static_cast<VkFormat>(depth ? image.backing.format : view.format),
			    .width      = extent.width,
			    .height     = extent.height,
			    .read_write = write};
		};
		for (const auto& binding: dlss_bindings) {
			if (binding) {
				cache.GetImage(binding->image_id)
				    .Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eShaderRead,
					         range(binding->desc.view_info), command);
			}
		}
		auto exposure = dlss_bindings[2] ? resource(*dlss_bindings[2], false) : Dlss::Resource {};
		Dlss::Inputs inputs {resource(input, false), resource(*dlss_bindings[0], false),
		                     resource(*dlss_bindings[1], false),
		                     dlss_bindings[2] ? &exposure : nullptr, resource(output, true)};
		const bool   readable =
		    !Fsr::Enabled() || (Fsr::Reads(request, inputs) && raw(input, 3) &&
		                        raw(*dlss_bindings[0], 1) && raw(*dlss_bindings[1], 2) &&
		                        (!dlss_bindings[2] || raw(*dlss_bindings[2], 1)) && raw(output, 3));
		if (readable && Upscale(command, request, inputs)) {
			// KYTY_UPSCALE_SHARPNESS after DLSS (not after AMD's DLLs: FSR has its own RCAS).
			if (!Fsr::Enabled()) {
				Sharpen::Apply(m_context.GetGraphics(), command, inputs.output);
				NoteUnhookedCommands(command);
			}
			prepare_framegen();
			ResetBindings();
			return;
		}
	}
	if (dlss_bindings[0] && fsr) {
		// FSR's backend views and transitions whole images from level 0: one layer, one sample, the
		// view's format the image's own or one it can take.
		const auto whole = [&](const TextureBinding& binding, uint32_t width,
		                       uint32_t height) -> std::optional<Fsr3::Image> {
			const auto& image = cache.GetImage(binding.image_id);
			const auto& view  = binding.desc.view_info;
			const bool  depth = image.info.IsDepth();
			const auto  format = depth ? image.backing.format : view.format;
			if (view.base_level != 0 || view.base_layer != 0 || image.backing.layers != 1 ||
			    image.backing.samples != 1 ||
			    (format != image.backing.format &&
			     !(image.backing.flags & vk::ImageCreateFlagBits::eMutableFormat)) ||
			    !Fsr3::Supports(static_cast<VkFormat>(format))) {
				return std::nullopt;
			}
			return Fsr3::Image {
			    .image   = static_cast<VkImage>(image.backing.image),
			    .format  = static_cast<VkFormat>(format),
			    .width   = width != 0 ? width : image.backing.extent.width,
			    .height  = height != 0 ? height : image.backing.extent.height,
			    .depth   = depth,
			    .stencil = depth && image.backing.format != vk::Format::eD32Sfloat &&
			               image.backing.format != vk::Format::eD16Unorm};
		};
		const auto color    = whole(input, 0, 0);
		const auto depth    = whole(*dlss_bindings[0], 0, 0);
		const auto motion   = dlss_bindings[1] ? whole(*dlss_bindings[1], 0, 0)
		                      : zero != nullptr ? std::optional<Fsr3::Image> {Fsr3::Image {
		                                              .image   = static_cast<VkImage>(zero->image),
		                                              .format  = static_cast<VkFormat>(zero->format),
		                                              .width   = zero->extent.width,
		                                              .height  = zero->extent.height,
		                                              .depth   = false,
		                                              .stencil = false}}
		                                        : std::nullopt;
		const auto exposure = dlss_bindings[2] ? whole(*dlss_bindings[2], 0, 0) : std::nullopt;
		const auto upscaled = whole(output, parameters.output_size[0], parameters.output_size[1]);
		if (color && depth && motion && upscaled && (!dlss_bindings[2] || exposure)) {
			for (const auto& binding: dlss_bindings) {
				if (binding) {
					cache.GetImage(binding->image_id)
					    .Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eShaderRead,
					             std::nullopt, command);
				}
			}
			source.Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eShaderRead,
			               std::nullopt, command);
			destination.Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eShaderWrite,
			                    std::nullopt, command);
			Fsr3::Image          target_image = *upscaled;
			Upscaler::OwnImage*  own          = TargetResolvable(m_context.GetGraphics(), cache.GetImage(output.image_id).backing.format)
			                                        ? TargetImage(m_context, command, {request.width, request.height},
			                                                      {upscaled->width, upscaled->height})
			                                        : nullptr;
			if (own == nullptr && encoded && TargetResolvable(m_context.GetGraphics(), cache.GetImage(output.image_id).backing.format))
				own = TaaEncode::OutputImage(m_context, command, {upscaled->width, upscaled->height});
			if (encoded && own == nullptr) {
				ResetBindings();
				return;
			}
			PortHooks::g_upscaled_size.store(own != nullptr ? (own->extent.width << 16u) | own->extent.height
			                                                : (std::min(upscaled->width, 0xffffu) << 16u) | std::min(upscaled->height, 0xffffu),
			                                 std::memory_order_relaxed);
			if (own != nullptr) {
				target_image = {.image   = static_cast<VkImage>(own->image),
				                .format  = static_cast<VkFormat>(own->format),
				                .width   = own->extent.width,
				                .height  = own->extent.height,
				                .depth   = false,
				                .stencil = false};
			}
			const Fsr3::Inputs inputs {*color, *depth, *motion, exposure ? &*exposure : nullptr,
			                           target_image};
			if (UpscaleFsr(command, request, inputs)) {
				if (own != nullptr) {
					ResolveTargetImage(m_context.GetGraphics(), command, vk::Image(upscaled->image),
					                   cache.GetImage(output.image_id).backing.format, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1},
					                   {upscaled->width, upscaled->height}, encoded, own);
					NoteUnhookedCommands(command);
				}
				prepare_framegen();
				ResetBindings();
				return;
			}
		}
	}
	if (encoded) {
		// No upscaler took it (taa-upscale checks it can): the output is left as it is rather than written unencoded.
		static std::atomic<uint32_t> said {0};
		if (said.fetch_add(1) < 4)
			std::fprintf(stderr, "[taa-upscale] salida 10:10:10:2: ningun reescalador la escribio este fotograma\n");
		ResetBindings();
		return;
	}
	auto& graphics = m_context.GetGraphics();
	if (m_pssr_pipeline == nullptr) {
		const std::array bindings {
		    vk::DescriptorSetLayoutBinding {0, vk::DescriptorType::eSampledImage, 1,
		                                    vk::ShaderStageFlagBits::eCompute},
		    vk::DescriptorSetLayoutBinding {1, vk::DescriptorType::eStorageImage, 1,
		                                    vk::ShaderStageFlagBits::eCompute}};
		vk::DescriptorSetLayoutCreateInfo descriptor_info {};
		descriptor_info.flags = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
		descriptor_info.bindingCount = bindings.size();
		descriptor_info.pBindings = bindings.data();
		RequireVulkanSuccess(graphics.device.createDescriptorSetLayout(
		                         &descriptor_info, nullptr, &m_pssr_descriptor_layout),
		                     "create upscaling descriptor layout");
		const vk::PushConstantRange push {vk::ShaderStageFlagBits::eCompute, 0,
		                                  sizeof(PssrParameters)};
		vk::PipelineLayoutCreateInfo layout_info {};
		layout_info.setLayoutCount = 1;
		layout_info.pSetLayouts = &m_pssr_descriptor_layout;
		layout_info.pushConstantRangeCount = 1;
		layout_info.pPushConstantRanges = &push;
		RequireVulkanSuccess(graphics.device.createPipelineLayout(
		                         &layout_info, nullptr, &m_pssr_pipeline_layout),
		                     "create upscaling pipeline layout");
		const auto shader = CompileSPV(GPU_PSSR_LINEAR_SPV, graphics.device);
		vk::ComputePipelineCreateInfo create {};
		create.stage.stage = vk::ShaderStageFlagBits::eCompute;
		create.stage.module = shader;
		create.stage.pName = "main";
		create.layout = m_pssr_pipeline_layout;
		const auto result = graphics.device.createComputePipelines(
		    nullptr, 1, &create, nullptr, &m_pssr_pipeline);
		graphics.device.destroyShaderModule(shader, nullptr);
		RequireVulkanSuccess(result, "create upscaling pipeline");
	}
	const std::array images {
	    vk::DescriptorImageInfo {nullptr, input.image_view, vk::ImageLayout::eGeneral},
	    vk::DescriptorImageInfo {nullptr, output.image_view, vk::ImageLayout::eGeneral}};
	std::array<vk::WriteDescriptorSet, 2> writes {};
	for (uint32_t i = 0; i < writes.size(); ++i) {
		writes[i].dstBinding = i;
		writes[i].descriptorCount = 1;
		writes[i].descriptorType = i == 0 ? vk::DescriptorType::eSampledImage
		                                 : vk::DescriptorType::eStorageImage;
		writes[i].pImageInfo = &images[i];
	}
	command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, m_pssr_pipeline_layout,
	                             0, writes.size(), writes.data());
	command.bindPipeline(vk::PipelineBindPoint::eCompute, m_pssr_pipeline);
	command.pushConstants(m_pssr_pipeline_layout, vk::ShaderStageFlagBits::eCompute,
	                      0, sizeof(parameters), &parameters);
	command.dispatch((parameters.output_size[0] + 7) / 8,
	                 (parameters.output_size[1] + 7) / 8, 1);
	ShaderAccessBarrier(command, vk::PipelineStageFlagBits::eComputeShader);
	prepare_framegen(); // DLSS-G also over linear PSSR
	ResetBindings();
}

void RenderExecutor::TaaEncodeSample(CommandBuffer& buffer, const uint32_t* color_words, const uint32_t* history_words,
                                     uint32_t width, uint32_t height) {
	using namespace TaaEncode;
	if (g_state.load(std::memory_order_acquire) != 0 || buffer.IsInvalid()) return;
	const auto now = std::chrono::steady_clock::now();
	// One sample a second: the previous one's copies are long finished when it is read.
	if (g_sample.tries != 0 && now - g_sample.last < std::chrono::seconds(1)) return;
	g_sample.last = now;
	m_context.GetCommandScheduler().PopPendingOperations();
	Common::LockGuard lock(m_context.GetMutex());
	auto& graphics = m_context.GetGraphics();
	if (g_sample.pending && g_sample.mapped != nullptr) {
		g_sample.pending = false;
		vmaInvalidateAllocation(graphics.allocator, g_sample.memory, 0, VK_WHOLE_SIZE);
		Fit();
		if (g_state.load(std::memory_order_acquire) != 0) return;
	}
	if (++g_sample.tries > 30) {
		g_state.store(2, std::memory_order_release);
		std::fprintf(stderr, "[taa-upscale] codificacion 10:10:10:2: sin curva tras 30 muestras -> TAA del juego\n");
		return;
	}
	constexpr uint32_t n = kGrid * kGrid;
	if (g_sample.buffer == VK_NULL_HANDLE) {
		VkBufferCreateInfo create {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		create.size  = 2 * n * sizeof(uint32_t);
		create.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		VmaAllocationCreateInfo alloc {};
		alloc.usage = VMA_MEMORY_USAGE_AUTO;
		alloc.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
		VmaAllocationInfo info {};
		if (vmaCreateBuffer(graphics.allocator, &create, &alloc, &g_sample.buffer, &g_sample.memory, &info) != VK_SUCCESS) {
			g_sample.buffer = VK_NULL_HANDLE;
			g_state.store(2, std::memory_order_release);
			return;
		}
		g_sample.mapped = info.pMappedData;
	}
	const auto resolve = [&](const uint32_t* words) {
		ShaderRecompiler::IR::ImageResource resource {};
		resource.resource_class = ShaderRecompiler::IR::ImageResourceClass::Sampled;
		resource.numeric_class  = Prospero::TextureNumericClass::Float;
		resource.dimension      = ShaderRecompiler::Decoder::ImageDimension::Dim2D;
		resource.read           = true;
		ShaderRecompiler::IR::DescriptorValue value {};
		std::copy_n(words, 8, value.dwords.begin());
		value.dword_count = 8;
		{
			ShaderTextureResource d {};
			std::copy_n(words, 8, d.fields);
			resource.numeric_class = Prospero::SampledTextureNumericClass(d.Format());
		}
		auto binding = ResolveTexture(resource, value);
		binding.desc.view_info.level_count = 1;
		binding.desc.view_info.min_lod     = 0;
		BindImage(binding.image_id, false);
		return binding;
	};
	auto  color   = resolve(color_words);
	auto  history = resolve(history_words);
	auto& cache   = m_context.GetTextureCache();
	auto& ci      = cache.GetImage(color.image_id);
	auto& hi      = cache.GetImage(history.image_id);
	g_sample.formats[0] = ci.backing.format;
	g_sample.formats[1] = hi.backing.format;
	if (!Is4ByteKnown(ci.backing.format) || !Is4ByteKnown(hi.backing.format) || ci.info.IsDepth() || hi.info.IsDepth()) {
		g_state.store(2, std::memory_order_release);
		std::fprintf(stderr, "[taa-upscale] codificacion 10:10:10:2: formatos %s / %s sin lectura -> TAA del juego\n",
		             vk::to_string(ci.backing.format).c_str(), vk::to_string(hi.backing.format).c_str());
		ResetBindings();
		return;
	}
	buffer.EndRendering();
	const auto command = buffer.Handle();
	ci.Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eTransferRead, std::nullopt, command);
	hi.Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eTransferRead, std::nullopt, command);
	const uint32_t cw = std::min(width, ci.backing.extent.width), ch = std::min(height, ci.backing.extent.height);
	const uint32_t hw = hi.backing.extent.width, hh = hi.backing.extent.height;
	std::vector<vk::BufferImageCopy> cc, hc;
	for (uint32_t j = 0; j < kGrid; ++j) {
		for (uint32_t i = 0; i < kGrid; ++i) {
			// The middle 80 % of the screen (no edge effects), the same point in both images.
			const float u = 0.1f + 0.8f * (static_cast<float>(i) + 0.5f) / kGrid;
			const float v = 0.1f + 0.8f * (static_cast<float>(j) + 0.5f) / kGrid;
			vk::BufferImageCopy copy {};
			copy.imageSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
			copy.imageExtent      = vk::Extent3D {1, 1, 1};
			copy.bufferOffset     = (j * kGrid + i) * sizeof(uint32_t);
			copy.imageOffset      = vk::Offset3D {static_cast<int32_t>(u * cw), static_cast<int32_t>(v * ch), 0};
			cc.push_back(copy);
			copy.bufferOffset = (n + j * kGrid + i) * sizeof(uint32_t);
			copy.imageOffset  = vk::Offset3D {static_cast<int32_t>(u * hw), static_cast<int32_t>(v * hh), 0};
			hc.push_back(copy);
		}
	}
	command.copyImageToBuffer(ci.backing.image, vk::ImageLayout::eGeneral, vk::Buffer(g_sample.buffer),
	                          static_cast<uint32_t>(cc.size()), cc.data());
	command.copyImageToBuffer(hi.backing.image, vk::ImageLayout::eGeneral, vk::Buffer(g_sample.buffer),
	                          static_cast<uint32_t>(hc.size()), hc.data());
	Upscaler::FullBarrier(command);
	NoteUnhookedCommands(command);
	g_sample.pending = true;
	if (g_sample.tries == 1)
		std::fprintf(stderr, "[taa-upscale] midiendo la codificacion de la salida 10:10:10:2: color %s %ux%u, historial %s %ux%u\n",
		             vk::to_string(ci.backing.format).c_str(), cw, ch, vk::to_string(hi.backing.format).c_str(), hw, hh);
	ResetBindings();
}

bool RenderExecutor::TryTaaUpscale(CommandBuffer& buffer, const HW::ComputeShaderInfo& cs_regs,
                                   const ShaderComputeInputInfo& input_info) {
	if (!Config::TaaUpscaleEnabled() || GuestGpu::IsAsyncThread() || input_info.stage.program == nullptr ||
	    input_info.stage.resources == nullptr) {
		return false;
	}
	const auto& program   = *input_info.stage.program;
	const auto& resources = *input_info.stage.resources;
	const uint64_t code   = cs_regs.cs_regs.data_addr;
	const uint32_t slot   = Taa::HashListed(program.shader_hash) ? 0x168u : Taa::SlotOf(code);
	if (slot == 0) return false;
	static std::atomic<uint32_t> logs {0};
	const bool log = logs.load(std::memory_order_relaxed) < 24;
	const auto fail = [&](const char* why) {
		Taa::g_stats.fallback.fetch_add(1, std::memory_order_relaxed);
		if (log && logs.fetch_add(1, std::memory_order_relaxed) < 24)
			Taa::Log("shader %016llx (cs %llx, ranura 0x%x): %s -> TAA del juego este fotograma\n",
			         static_cast<unsigned long long>(program.shader_hash), static_cast<unsigned long long>(code), slot, why);
		return false;
	};
	// Inputs from the dispatch's own descriptors (Ghidra FUN_03ec6e00: SRV0 colour, SRV1 history, SRV2 motion, SRV4 depth,
	// UAV0 output). The view [0x0bea3050] / level set [view+0x25a0] are CPU-side state the game rewrites for the next
	// frame (and clears between jobs) while this GPU command buffer runs later: read here they belonged to another
	// frame / DRS level (log fg-1e54: "sin vista/nivel", "no ligados"). They are only a cross-check for the 3D size.
	struct In {
		const ShaderRecompiler::IR::DescriptorValue* v;
		ShaderTextureResource                        d;
		uint32_t                                     source, w, h;
	};
	std::vector<In> reads;
	const ShaderRecompiler::IR::DescriptorValue* output = nullptr;
	ShaderTextureResource out_d {};
	uint32_t written = 0;
	for (uint32_t k = 0; k < program.info.images.size() && k < resources.images.size(); ++k) {
		const auto& v = resources.images[k];
		if (v.dword_count < 8) continue;
		const auto d = DecodeNativeDescriptor<ShaderTextureResource>(v);
		if (d.IsNull()) continue;
		if (program.info.images[k].written) {
			written++;
			output = &v;
			out_d  = d;
			continue;
		}
		reads.push_back({&v, d, program.info.images[k].source, d.Width5() + 1u, d.Height5() + 1u});
	}
	std::stable_sort(reads.begin(), reads.end(), [](const In& x, const In& y) { return x.source < y.source; });
	static std::atomic<bool> dumped {false};
	const auto dump = [&](const char* why) {
		if (dumped.exchange(true)) return;
		uint64_t view = 0, set = 0;
		std::array<uint32_t, 8> cw {}, dw {}, mw {};
		Taa::Get(Taa::kView, &view);
		if (view != 0) Taa::At(view + 0x25a0, &set);
		if (set != 0) {
			Taa::At(set + 0x4668, &cw);
			Taa::At(set + 0x41c8, &dw);
			Taa::At(set + 0x60c8, &mw);
		}
		const auto b40 = [](const std::array<uint32_t, 8>& w) {
			ShaderTextureResource d {};
			std::copy_n(w.data(), 8, d.fields);
			return static_cast<unsigned long long>(d.Base40());
		};
		Taa::Log("motivo '%s': vista %llx nivel %llx (esperado por el juego: color %llx prof %llx mov %llx); salida %llx %ux%u fmt %u; "
		         "%zu SRV del dispatch:\n", why, static_cast<unsigned long long>(view), static_cast<unsigned long long>(set),
		         b40(cw), b40(dw), b40(mw), static_cast<unsigned long long>(out_d.Base40()), out_d.Width5() + 1u,
		         out_d.Height5() + 1u, static_cast<uint32_t>(out_d.Format()), reads.size());
		for (const auto& r: reads)
			Taa::Log("  srt %u: %llx %ux%u fmt %u tesela %u\n", r.source, static_cast<unsigned long long>(r.d.Base40()), r.w, r.h,
			         static_cast<uint32_t>(r.d.Format()), static_cast<uint32_t>(r.d.TileMode()));
	};
	const auto fail_dump = [&](const char* why) {
		dump(why);
		return fail(why);
	};
	if (written != 1 || output == nullptr) return fail_dump("salida no unica");
	const uint32_t out_w = out_d.Width5() + 1u;
	// Colour: SRV0 = the first colour-format read below the output size (the history, SRV1, is output-sized); else the first one.
	const In* color_in = nullptr;
	for (const auto& r: reads) {
		if (!Pssr::IsColorFormat(r.d.Format()) || r.d.Base40() == out_d.Base40()) continue;
		if (r.w < out_w) { color_in = &r; break; }
		if (color_in == nullptr) color_in = &r;
	}
	if (color_in == nullptr) return fail_dump("sin color en los SRV del dispatch");
	const In* depth_in = nullptr, *motion_in = nullptr;
	for (const auto& r: reads) {
		if (&r == color_in || r.w != color_in->w || r.h != color_in->h) continue;
		const auto f = r.d.Format();
		if (depth_in == nullptr && (f == Prospero::BufferFormat::k32Float || r.d.TileMode() == Prospero::TileMode::kDepth)) depth_in = &r;
		else if (motion_in == nullptr && f == Prospero::BufferFormat::k16_16Float) motion_in = &r;
	}
	if (depth_in == nullptr) return fail_dump("sin profundidad en los SRV del dispatch");
	// No motion texture: [0x0bea33cf] = 0 (camera as the previous frame's, Ghidra 0x03f14857 / 0x03f16531), the game's TAA
	// binds the null texture: zero motion (ProcessPssr makes the image of zeros).
	const ShaderRecompiler::IR::DescriptorValue* color = color_in->v, *depth = depth_in->v,
	                                            *motion = motion_in != nullptr ? motion_in->v : nullptr;
	// The history (SRV1): the game's previous output, output-sized, in the output's format.
	const In* history_in = nullptr;
	for (const auto& r: reads) {
		if (r.w == out_w && r.h == out_d.Height5() + 1u && r.d.Format() == out_d.Format() && r.d.Base40() != out_d.Base40()) {
			history_in = &r;
			break;
		}
	}
	// 3D size: the level set's [set+0x479c] only when that set is this dispatch's (its colour is our SRV0).
	int16_t wh[2] {};
	{
		uint64_t view = 0, set = 0;
		std::array<uint32_t, 8> cw {};
		if (Taa::Get(Taa::kView, &view) && view != 0 && Taa::At(view + 0x25a0, &set) && set != 0 && Taa::At(set + 0x4668, &cw)) {
			ShaderTextureResource d {};
			std::copy_n(cw.data(), 8, d.fields);
			if (d.Base40() != color_in->d.Base40() || !Taa::At(set + 0x479c, &wh)) wh[0] = wh[1] = 0;
		}
	}
	const auto base_of = [](const ShaderTextureResource& d) { return d.Base40(); };
	const auto depth_base = base_of(depth_in->d), motion_base = motion_in != nullptr ? base_of(motion_in->d) : 0;
	uint64_t view = 0;
	Taa::Get(Taa::kView, &view);
	ShaderTextureResource in_d {};
	std::copy_n(color->dwords.data(), 8, in_d.fields);
	std::copy_n(output->dwords.data(), 8, out_d.fields);
	if (!Pssr::IsColorFormat(in_d.Format())) return fail("formato de color no soportado");
	// 10:10:10:2 output (base mode): encoded by the game; measured first (TaaEncode), then written through an own image.
	if (out_d.Format() == Prospero::BufferFormat::k10_10_10_2UNorm) {
		if (!TaaEncode::Enabled()) return fail("salida 10:10:10:2 codificada (KYTY_WOLV_TAA_ENCODE=0)");
		const auto up = Config::GetPssrUpscaler();
		const bool can = (up == Config::PssrUpscaler::DLSS && Dlssg::SrReady()) ||
		                 (up == Config::PssrUpscaler::XeSS && Xess::Ready()) ||
		                 (up == Config::PssrUpscaler::FSR4 && Fsr4::Ready()) ||
		                 (up == Config::PssrUpscaler::FSR && !Upscaler::Enabled());
		if (!can) return fail("salida 10:10:10:2: el reescalador elegido no esta listo");
		const int st = TaaEncode::g_state.load(std::memory_order_acquire);
		if (st == 2) return fail("salida 10:10:10:2: su codificacion no se pudo medir");
		if (st == 0) {
			if (history_in == nullptr) return fail_dump("salida 10:10:10:2: sin historial para medir la codificacion");
			int16_t rwh[2] {};
			std::memcpy(rwh, wh, sizeof(rwh));
			TaaEncodeSample(buffer, color->dwords.data(), history_in->v->dwords.data(),
			                rwh[0] > 0 ? static_cast<uint32_t>(rwh[0]) : color_in->w, rwh[1] > 0 ? static_cast<uint32_t>(rwh[1]) : color_in->h);
			return fail("salida 10:10:10:2: midiendo la codificacion del TAA del juego");
		}
	}
	if (!TaaOutputOk(out_d) || out_d.BaseLevel() != 0 || out_d.LastLevel() != 0 || out_d.MaxMip() != 0 ||
	    out_d.BaseArray5() != 0 || out_d.Depth() != 0)
		return fail("salida no soportada (formato/teselado/mips)");
	if (in_d.Base40() == out_d.Base40()) return fail("entrada = salida");
	const uint32_t in_w = in_d.Width5() + 1u, in_h = in_d.Height5() + 1u;
	uint32_t       w = wh[0] > 0 ? static_cast<uint32_t>(wh[0]) : in_w, h = wh[1] > 0 ? static_cast<uint32_t>(wh[1]) : in_h;
	w = std::min(w, in_w);
	h = std::min(h, in_h);
	// Jitter: the constants' +0xb8 (render pixels, y down); else from the view's NDC jitter.
	float jitter[2] {};
	bool  from_cb = false;
	for (const auto& b: resources.buffers) {
		if (b.dword_count < 4) continue;
		const auto d = DecodeNativeDescriptor<ShaderBufferResource>(b);
		if (d.GetSize() == 0xe0 && Taa::At(d.Base48() + 0xb8, &jitter)) {
			from_cb = true;
			break;
		}
	}
	if (!from_cb) {
		float j[2] {};
		if (view != 0) Taa::At(view + 0x428, &j);
		jitter[0] = static_cast<float>(w) * 0.5f * j[0];
		jitter[1] = static_cast<float>(h) * -0.5f * j[1];
	}
	Pssr::Request request {};
	std::copy_n(output->dwords.data(), 8, request.output);
	std::copy_n(color->dwords.data(), 8, request.input);
	std::copy_n(depth->dwords.data(), 8, request.depth);
	if (motion != nullptr) std::copy_n(motion->dwords.data(), 8, request.motion);
	request.width           = w;
	request.height          = h;
	request.context         = 0x7aa0'0000'0000ull | slot;
	request.jitter[0]       = jitter[0] * Taa::EnvFloat("KYTY_WOLV_TAA_JITTER_X", 1.0f);
	request.jitter[1]       = jitter[1] * Taa::EnvFloat("KYTY_WOLV_TAA_JITTER_Y", 1.0f);
	// Mfsr2's motion scale (FUN_03ec4720, parameters +0x4c = {-1, -1}); KYTY_WOLV_TAA_MV_X / _Y override it.
	request.motion_scale[0] = Taa::EnvFloat("KYTY_WOLV_TAA_MV_X", -1.0f);
	request.motion_scale[1] = Taa::EnvFloat("KYTY_WOLV_TAA_MV_Y", -1.0f);
	request.pre_exposure    = 1.0f;
	static const uint32_t flags = [] {
		const char* v = std::getenv("KYTY_WOLV_TAA_FLAGS");
		return v != nullptr ? static_cast<uint32_t>(std::strtoul(v, nullptr, 0))
		                    : static_cast<uint32_t>(Pssr::kReverseDepth | Pssr::kAutoExposure);
	}();
	static uint64_t last_size = 0;
	const uint64_t  size_key  = (uint64_t {w} << 48u) | (uint64_t {h} << 32u) | out_d.Base40();
	request.flags             = flags | (size_key != last_size ? Pssr::kReset : 0u);
	last_size                 = size_key;
	if (logs.load(std::memory_order_relaxed) < 24 && logs.fetch_add(1, std::memory_order_relaxed) < 24) {
		Taa::Log("detectado shader %016llx (cs %llx, ranura 0x%x): color %llx %ux%u (3D %ux%u) fmt %u, prof %llx, mov %llx, "
		         "salida %llx %ux%u fmt %u tesela %u, jitter %.3f,%.3f (%s), mv x%.2f,%.2f, flags %u, reescalador %d\n",
		         static_cast<unsigned long long>(program.shader_hash), static_cast<unsigned long long>(code), slot,
		         static_cast<unsigned long long>(in_d.Base40()), in_w, in_h, w, h, static_cast<uint32_t>(in_d.Format()),
		         static_cast<unsigned long long>(depth_base), static_cast<unsigned long long>(motion_base),
		         static_cast<unsigned long long>(out_d.Base40()), out_d.Width5() + 1u, out_d.Height5() + 1u,
		         static_cast<uint32_t>(out_d.Format()), static_cast<uint32_t>(out_d.TileMode()), request.jitter[0],
		         request.jitter[1], from_cb ? "constantes +0xb8" : "vista +0x428", request.motion_scale[0],
		         request.motion_scale[1], request.flags, static_cast<int>(Config::GetPssrUpscaler()));
	}
	PortHooks::g_pssr_size.store((std::min(w, 0xffffu) << 16u) | std::min(h, 0xffffu), std::memory_order_relaxed);
	PortHooks::g_pssr_count.fetch_add(1, std::memory_order_relaxed);
	ProcessPssr(buffer, request);
	Taa::g_stats.done.fetch_add(1, std::memory_order_relaxed);
	const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
	                    std::chrono::steady_clock::now().time_since_epoch()).count();
	auto last = Taa::g_stats.last_report.load(std::memory_order_relaxed);
	if (last == 0) {
		Taa::g_stats.last_report.compare_exchange_strong(last, ms);
	} else if (ms - last >= 10000 && Taa::g_stats.last_report.compare_exchange_strong(last, ms)) {
		Taa::Log("ok: %llu reescalados, %llu al TAA del juego en %.0f s (3D %ux%u)\n",
		         static_cast<unsigned long long>(Taa::g_stats.done.exchange(0)),
		         static_cast<unsigned long long>(Taa::g_stats.fallback.exchange(0)), (ms - last) / 1000.0, w, h);
	}
	return true;
}

} // namespace Libs::Graphics
