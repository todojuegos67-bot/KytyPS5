// Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_KBM_WARP (kbm-warp.h).
#include "kbm-warp.h"

#include "frame-gen.h"
#include "gpu_tiler_shaders/kbm_warp_spv.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <string_view>

namespace Libs::Graphics::KbmWarp {

namespace {

bool EnvIs(const char* name, const char* value) {
	const char* v = std::getenv(name);
	return v != nullptr && std::string_view(v) == value;
}
float EnvNum(const char* name, float def) {
	const char* v = std::getenv(name);
	if (v == nullptr || *v == '\0') return def;
	const float f = std::strtof(v, nullptr);
	return std::isfinite(f) ? f : def;
}

struct Scratch {
	VulkanImage   image;
	vk::ImageView view = nullptr;
};

struct View {
	vk::Image     image = nullptr;
	vk::ImageView view  = nullptr;
};

struct State {
	vk::DescriptorSetLayout set_layout = nullptr;
	vk::PipelineLayout      layout     = nullptr;
	vk::Pipeline            pipeline   = nullptr;
	vk::Sampler             sampler    = nullptr;
	bool                    failed     = false;
	Scratch                 color;
	std::array<View, 6>     views {}; // the HUD-less images' views, a slot reused 6 frames later
	uint32_t                next_view = 0;
	uint32_t                logs      = 0;
	uint32_t                frames = 0, with_hudless = 0, moved = 0;
} g;

bool Ensure(GraphicContext& graphics, Scratch& s, vk::Extent3D extent) {
	constexpr auto format = vk::Format::eR16G16B16A16Sfloat;
	if (s.image.image != nullptr && s.image.extent.width == extent.width && s.image.extent.height == extent.height) return true;
	if (s.view != nullptr) graphics.device.destroyImageView(s.view, nullptr);
	s.view = nullptr;
	if (s.image.image != nullptr) graphics.DeleteImage(s.image);
	s.image.image = nullptr;
	vk::ImageCreateInfo create {};
	create.imageType     = vk::ImageType::e2D;
	create.extent        = vk::Extent3D {extent.width, extent.height, 1};
	create.mipLevels     = 1;
	create.arrayLayers   = 1;
	create.format        = format;
	create.tiling        = vk::ImageTiling::eOptimal;
	create.initialLayout = vk::ImageLayout::eUndefined;
	create.usage = vk::ImageUsageFlagBits::eStorage | vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eSampled;
	create.sharingMode = vk::SharingMode::eExclusive;
	create.samples     = vk::SampleCountFlagBits::e1;
	if (!graphics.CreateImage(create, s.image)) {
		s.image.image = nullptr;
		return false;
	}
	s.image.state = {};
	vk::ImageViewCreateInfo view {};
	view.image            = s.image.image;
	view.viewType         = vk::ImageViewType::e2D;
	view.format           = format;
	view.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
	if (graphics.device.createImageView(&view, nullptr, &s.view) != vk::Result::eSuccess) {
		graphics.DeleteImage(s.image);
		s.image.image = nullptr;
		s.view        = nullptr;
		return false;
	}
	return true;
}

bool EnsurePipeline(GraphicContext& graphics) {
	if (g.pipeline != nullptr) return true;
	if (g.failed) return false;
	g.failed          = true; // until it is made
	const auto device = graphics.device;
	std::array<vk::DescriptorSetLayoutBinding, 4> bindings {};
	for (uint32_t i = 0; i < 4; ++i) {
		bindings[i].binding         = i;
		bindings[i].descriptorType  = i < 2 ? vk::DescriptorType::eCombinedImageSampler : vk::DescriptorType::eStorageImage;
		bindings[i].descriptorCount = 1;
		bindings[i].stageFlags      = vk::ShaderStageFlagBits::eCompute;
	}
	vk::DescriptorSetLayoutCreateInfo set_info {};
	set_info.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
	set_info.bindingCount = static_cast<uint32_t>(bindings.size());
	set_info.pBindings    = bindings.data();
	if (device.createDescriptorSetLayout(&set_info, nullptr, &g.set_layout) != vk::Result::eSuccess) return false;
	vk::PushConstantRange        push {vk::ShaderStageFlagBits::eCompute, 0, 64};
	vk::PipelineLayoutCreateInfo layout_info {};
	layout_info.setLayoutCount         = 1;
	layout_info.pSetLayouts            = &g.set_layout;
	layout_info.pushConstantRangeCount = 1;
	layout_info.pPushConstantRanges    = &push;
	if (device.createPipelineLayout(&layout_info, nullptr, &g.layout) != vk::Result::eSuccess) return false;
	vk::ShaderModuleCreateInfo module_info {};
	module_info.codeSize    = sizeof(KBM_WARP_SPV);
	module_info.pCode       = KBM_WARP_SPV;
	vk::ShaderModule module = nullptr;
	if (device.createShaderModule(&module_info, nullptr, &module) != vk::Result::eSuccess) return false;
	vk::ComputePipelineCreateInfo pipeline_info {};
	pipeline_info.stage.stage  = vk::ShaderStageFlagBits::eCompute;
	pipeline_info.stage.module = module;
	pipeline_info.stage.pName  = "main";
	pipeline_info.layout       = g.layout;
	const auto created         = device.createComputePipelines(nullptr, 1, &pipeline_info, nullptr, &g.pipeline);
	device.destroyShaderModule(module, nullptr);
	if (created != vk::Result::eSuccess) {
		g.pipeline = nullptr;
		return false;
	}
	vk::SamplerCreateInfo sampler {};
	sampler.magFilter    = vk::Filter::eLinear;
	sampler.minFilter    = vk::Filter::eLinear;
	sampler.mipmapMode   = vk::SamplerMipmapMode::eNearest;
	sampler.addressModeU = vk::SamplerAddressMode::eClampToEdge;
	sampler.addressModeV = vk::SamplerAddressMode::eClampToEdge;
	sampler.addressModeW = vk::SamplerAddressMode::eClampToEdge;
	sampler.maxLod       = 0.0f;
	if (device.createSampler(&sampler, nullptr, &g.sampler) != vk::Result::eSuccess) return false;
	g.failed = false;
	return true;
}

vk::ImageView HudlessView(GraphicContext& graphics, const VulkanImage& image) {
	// One per frame, kept for the next few (the presenter waits for each present's work long before a slot comes back).
	auto& slot  = g.views[g.next_view];
	g.next_view = (g.next_view + 1) % static_cast<uint32_t>(g.views.size());
	if (slot.view != nullptr) graphics.device.destroyImageView(slot.view, nullptr);
	slot = {};
	vk::ImageViewCreateInfo view {};
	view.image            = image.image;
	view.viewType         = vk::ImageViewType::e2D;
	view.format           = image.format;
	view.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
	vk::ImageView created = nullptr;
	if (graphics.device.createImageView(&view, nullptr, &created) != vk::Result::eSuccess) return nullptr;
	slot = {image.image, created};
	return created;
}

struct Push {
	float   rect[4];
	float   prev[4];
	float   threshold;
	int32_t radius;
	int32_t mode;
	int32_t write1;
	float   mv_sign;
	float   pad[3];
};
static_assert(sizeof(Push) == 64);

} // namespace

bool On() {
	static const bool on = [] {
		const bool asked = EnvIs("KYTY_KBM_WARP", "1") && EnvIs("KYTY_KBM", "1");
		if (asked && FrameGen::Requested()) {
			std::printf("[kbm-warp] camara instantanea apagada: hay frame generation (solo sin ella)\n");
			std::fflush(stdout);
			return false;
		}
		if (asked) {
			std::printf("[kbm-warp] camara instantanea encendida (KYTY_KBM_WARP=1): el 3D se reproyecta con el giro pendiente "
			            "del raton bajo el HUD quieto, una vez por fotograma en la presentacion\n");
			std::fflush(stdout);
		}
		return asked;
	}();
	return on && !FrameGen::Requested(); // (menu-22: la FG encendida desde el menu la apaga, y al reves)
}

VulkanImage* Record(GraphicContext& graphics, vk::CommandBuffer command, VulkanImage& final_image, vk::ImageView final_view,
                    VulkanImage* hudless, double yaw_deg, double pitch_deg) {
	if (!On() || final_image.image == nullptr || final_view == nullptr ||
	    !(final_image.usage & vk::ImageUsageFlagBits::eSampled) || final_image.extent.width == 0 ||
	    final_image.extent.height == 0 || final_image.state.layout != vk::ImageLayout::eTransferSrcOptimal)
		return nullptr;
	if (hudless != nullptr &&
	    (hudless->image == nullptr || !(hudless->usage & vk::ImageUsageFlagBits::eSampled) ||
	     hudless->extent.width != final_image.extent.width || hudless->extent.height != final_image.extent.height ||
	     hudless->state.layout != vk::ImageLayout::eTransferSrcOptimal))
		hudless = nullptr; // (the whole image moves this frame)
	if (!EnsurePipeline(graphics)) return nullptr;
	const vk::Extent3D size {final_image.extent.width, final_image.extent.height, 1};
	if (!Ensure(graphics, g.color, size)) return nullptr;
	const auto hudless_view = hudless != nullptr ? HudlessView(graphics, *hudless) : final_view;
	if (hudless_view == nullptr) return nullptr;

	// Degrees to pixels (pinhole: f = (w/2) / tan(hfov/2)), held inside the constant edge zoom's margin.
	static const float hfov = std::clamp(EnvNum("KYTY_KBM_WARP_FOV", 70.0f), 20.0f, 150.0f);
	static const float zoom = std::clamp(EnvNum("KYTY_KBM_WARP_ZOOM", 0.05f), 0.0f, 0.25f);
	constexpr double   kPi  = 3.14159265358979323846;
	const double       f    = 0.5 * size.width / std::tan(0.5 * hfov * kPi / 180.0);
	auto               px   = [&](double deg) {
		const double v = f * std::tan(std::clamp(deg, -60.0, 60.0) * kPi / 180.0);
		return std::isfinite(v) ? static_cast<float>(v) : 0.0f;
	};
	auto keep = [](float v, float m) { return m <= 0.0f ? 0.0f : m * std::tanh(v / m); };
	const float hw = 0.5f * static_cast<float>(size.width), hh = 0.5f * static_cast<float>(size.height);
	const float shift_x = keep(px(yaw_deg), zoom * hw), shift_y = keep(px(pitch_deg), zoom * hh);
	const float scale   = 1.0f - zoom;
	const float rect[4] = {0.5f - 0.5f * scale + shift_x / static_cast<float>(size.width),
	                       0.5f - 0.5f * scale + shift_y / static_cast<float>(size.height), scale, scale};

	static const float threshold = EnvNum("KYTY_KBM_WARP_THRESHOLD", 3.0f / 1023.0f);
	static const int   radius    = std::clamp(static_cast<int>(EnvNum("KYTY_KBM_WARP_RADIUS", 2.0f)), 0, 6);
	FrameGen::Transition(command, final_image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eShaderReadOnlyOptimal,
	                     vk::AccessFlagBits2::eShaderRead, vk::PipelineStageFlagBits2::eComputeShader);
	if (hudless != nullptr)
		FrameGen::Transition(command, *hudless, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eShaderReadOnlyOptimal,
		                     vk::AccessFlagBits2::eShaderRead, vk::PipelineStageFlagBits2::eComputeShader);
	FrameGen::Transition(command, g.color.image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eGeneral,
	                     vk::AccessFlagBits2::eShaderWrite, vk::PipelineStageFlagBits2::eComputeShader);
	{
		vk::DescriptorImageInfo images[4] {};
		images[0] = {g.sampler, final_view, vk::ImageLayout::eShaderReadOnlyOptimal};
		images[1] = {g.sampler, hudless_view, vk::ImageLayout::eShaderReadOnlyOptimal};
		images[2] = {nullptr, g.color.view, vk::ImageLayout::eGeneral};
		images[3] = {nullptr, g.color.view, vk::ImageLayout::eGeneral}; // (write1 0: not written)
		vk::WriteDescriptorSet writes[4] {};
		for (uint32_t i = 0; i < 4; ++i) {
			writes[i].dstBinding      = i;
			writes[i].descriptorCount = 1;
			writes[i].descriptorType  = i < 2 ? vk::DescriptorType::eCombinedImageSampler : vk::DescriptorType::eStorageImage;
			writes[i].pImageInfo      = &images[i];
		}
		const Push push {{rect[0], rect[1], rect[2], rect[3]}, {0.0f, 0.0f, 1.0f, 1.0f}, threshold, radius, 0, 0, 1.0f, {}};
		command.bindPipeline(vk::PipelineBindPoint::eCompute, g.pipeline);
		command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, g.layout, 0, 4, writes);
		command.pushConstants(g.layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(push), &push);
		command.dispatch((size.width + 7) / 8, (size.height + 7) / 8, 1);
	}
	// All back to transfer sources (the present blit, the HUD-less image's other readers).
	FrameGen::Transition(command, final_image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eTransferSrcOptimal,
	                     vk::AccessFlagBits2::eTransferRead, vk::PipelineStageFlagBits2::eTransfer);
	if (hudless != nullptr)
		FrameGen::Transition(command, *hudless, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eTransferSrcOptimal,
		                     vk::AccessFlagBits2::eTransferRead, vk::PipelineStageFlagBits2::eTransfer);
	FrameGen::Transition(command, g.color.image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eTransferSrcOptimal,
	                     vk::AccessFlagBits2::eTransferRead, vk::PipelineStageFlagBits2::eTransfer);
	++g.frames;
	g.with_hudless += hudless != nullptr ? 1u : 0u;
	g.moved += std::fabs(shift_x) >= 0.5f || std::fabs(shift_y) >= 0.5f ? 1u : 0u;
	if (g.logs < 3 && (std::fabs(shift_x) >= 0.5f || std::fabs(shift_y) >= 0.5f)) {
		++g.logs;
		std::printf("[kbm-warp] 3D desplazado %.1f,%.1f px (%.2f / %.2f grados) %s, zoom de borde %.1f%% (%ux%u)\n",
		            shift_x, shift_y, yaw_deg, pitch_deg, hudless != nullptr ? "bajo el HUD quieto" : "(sin imagen sin HUD: el HUD tambien)",
		            zoom * 100.0f, size.width, size.height);
		std::fflush(stdout);
	}
	if (g.frames >= 1800) {
		std::printf("[kbm-warp] %u fotogramas: %u con imagen sin HUD, %u desplazados\n", g.frames, g.with_hudless, g.moved);
		std::fflush(stdout);
		g.frames = g.with_hudless = g.moved = 0;
	}
	return &g.color.image;
}

} // namespace Libs::Graphics::KbmWarp
