#include "common/proConfig.h"
#include "common/assert.h"
#include "common/emulatorConfig.h"
#include "common/portHooks.h"
#include "common/threads.h"
#include "gpu_blit_shaders/gpu_pssr_linear_spv.h"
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
		return v == nullptr || std::atoi(v) != 0;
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
                        const VkImageSubresourceRange& range, vk::Extent2D extent) {
	static vk::Format checked = vk::Format::eUndefined;
	static bool       ok      = true;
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
	if (reduce) {
		Upscaler::TransitionOwnImage(command, g_target.reduced, vk::ImageLayout::eTransferDstOptimal);
		BlitOwn(command, g_target.upscaled, g_target.reduced.image, vk::ImageLayout::eTransferDstOptimal,
		        {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}, g_target.reduced.extent);
		from = &g_target.reduced;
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
	        output_descriptor.Format() != Prospero::BufferFormat::k11_11_10Float ||
	        output_descriptor.TileMode() != Prospero::TileMode::kStandard256B ||
	        output_descriptor.BaseLevel() != 0 || output_descriptor.LastLevel() != 0 ||
	        output_descriptor.MaxMip() != 0 || output_descriptor.BaseArray5() != 0 ||
	        output_descriptor.Depth() != 0 || request.width == 0 || request.height == 0);
	const auto input_width = std::max(1u, (input_descriptor.Width5() + 1u) >>
	                                         input_descriptor.BaseLevel());
	const auto input_height = std::max(1u, (input_descriptor.Height5() + 1u) >>
	                                          input_descriptor.BaseLevel());
	EXIT_IF(request.width > input_width || request.height > input_height);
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
	const bool have_inputs = dlss_bindings[0].has_value() && dlss_bindings[1].has_value();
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
		                 shared_resource(*dlss_bindings[1], false), dlss_bindings[2] ? &shared_exposure : nullptr,
		                 shared_resource(output, true)};
	}
	// DLSS-G's copies of this frame's depth and motion (after the upscale, whichever ran).
	const auto prepare_framegen = [&] {
		if (dlssg && have_inputs) {
			NoteUnhookedCommands(command);
			Dlssg::Prepare(m_context.GetGraphics(), command, request, shared_inputs, (request.flags & Pssr::kReset) != 0);
			NoteUnhookedCommands(command);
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
				                   {game_output.width, game_output.height});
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
	if (dlss_bindings[0] && dlss) {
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
		const auto motion   = whole(*dlss_bindings[1], 0, 0);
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
					                   {upscaled->width, upscaled->height});
					NoteUnhookedCommands(command);
				}
				prepare_framegen();
				ResetBindings();
				return;
			}
		}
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

} // namespace Libs::Graphics
