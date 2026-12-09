#include "graphics/host_gpu/renderer/upscaler/sharpen.h"

#include "gpu_blit_shaders/upscale_sharpen_spv.h"
#include "graphics/host_gpu/renderer/upscaler/ownImage.h"
#include "graphics/host_gpu/renderer/upscaler/upscaleOptions.h"

#include <array>
#include <cstdio>
#include <mutex>

namespace Libs::Graphics::Sharpen {
namespace {

struct State {
	vk::DescriptorSetLayout set_layout = nullptr;
	vk::PipelineLayout      layout     = nullptr;
	vk::Pipeline            pipeline   = nullptr;
	vk::Sampler             sampler    = nullptr;
	Upscaler::OwnImage      copy; // the upscaled image before sharpening
	bool                    failed = false;
	std::mutex              mutex;
} g;

bool Build(GraphicContext& graphics) {
	const auto device = graphics.device;
	const std::array bindings {
	    vk::DescriptorSetLayoutBinding {0, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eCompute},
	    vk::DescriptorSetLayoutBinding {1, vk::DescriptorType::eStorageImage, 1, vk::ShaderStageFlagBits::eCompute}};
	vk::DescriptorSetLayoutCreateInfo set_info {};
	set_info.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
	set_info.bindingCount = static_cast<uint32_t>(bindings.size());
	set_info.pBindings    = bindings.data();
	if (device.createDescriptorSetLayout(&set_info, nullptr, &g.set_layout) != vk::Result::eSuccess) return false;
	const vk::PushConstantRange push {vk::ShaderStageFlagBits::eCompute, 0, sizeof(float)};
	vk::PipelineLayoutCreateInfo layout_info {};
	layout_info.setLayoutCount         = 1;
	layout_info.pSetLayouts            = &g.set_layout;
	layout_info.pushConstantRangeCount = 1;
	layout_info.pPushConstantRanges    = &push;
	if (device.createPipelineLayout(&layout_info, nullptr, &g.layout) != vk::Result::eSuccess) return false;
	vk::ShaderModuleCreateInfo module_info {};
	module_info.codeSize = sizeof(UPSCALE_SHARPEN_SPV);
	module_info.pCode    = UPSCALE_SHARPEN_SPV;
	vk::ShaderModule module = nullptr;
	if (device.createShaderModule(&module_info, nullptr, &module) != vk::Result::eSuccess) return false;
	vk::ComputePipelineCreateInfo create {};
	create.stage.stage  = vk::ShaderStageFlagBits::eCompute;
	create.stage.module = module;
	create.stage.pName  = "main";
	create.layout       = g.layout;
	const auto result   = device.createComputePipelines(nullptr, 1, &create, nullptr, &g.pipeline);
	device.destroyShaderModule(module, nullptr);
	if (result != vk::Result::eSuccess) return false;
	vk::SamplerCreateInfo sampler {};
	sampler.magFilter    = vk::Filter::eNearest;
	sampler.minFilter    = vk::Filter::eNearest;
	sampler.addressModeU = vk::SamplerAddressMode::eClampToEdge;
	sampler.addressModeV = vk::SamplerAddressMode::eClampToEdge;
	sampler.addressModeW = vk::SamplerAddressMode::eClampToEdge;
	return device.createSampler(&sampler, nullptr, &g.sampler) == vk::Result::eSuccess;
}

} // namespace

bool Apply(GraphicContext& graphics, vk::CommandBuffer command, const Dlss::Resource& output) {
	const float amount = UpscaleOptions::Sharpness();
	if (amount <= 0.0f || output.image == VK_NULL_HANDLE || output.view == VK_NULL_HANDLE) return false;
	std::lock_guard lock(g.mutex);
	if (g.failed) return false;
	if (g.pipeline == nullptr && !Build(graphics)) {
		std::printf("Sharpening: its pipeline was not created: off\n");
		std::fflush(stdout);
		g.failed = true;
		return false;
	}
	const auto format = static_cast<vk::Format>(output.format);
	if (g.copy.image == nullptr || g.copy.format != format || g.copy.extent.width != output.width ||
	    g.copy.extent.height != output.height) {
		if (g.copy.image != nullptr) (void)graphics.device.waitIdle();
		if (!Upscaler::CreateOwnImage(graphics, g.copy, {output.width, output.height}, format,
		                              vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst)) {
			std::printf("Sharpening: its %ux%u copy was not created: off\n", output.width, output.height);
			std::fflush(stdout);
			g.failed = true;
			return false;
		}
		std::printf("Sharpening: %.2f after the upscaler, %ux%u\n", static_cast<double>(amount), output.width, output.height);
		std::fflush(stdout);
	}
	Upscaler::FullBarrier(command);
	Upscaler::TransitionOwnImage(command, g.copy, vk::ImageLayout::eTransferDstOptimal);
	vk::ImageCopy region {};
	region.srcSubresource = {vk::ImageAspectFlagBits::eColor, output.range.baseMipLevel, output.range.baseArrayLayer, 1};
	region.dstSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	region.extent         = vk::Extent3D {output.width, output.height, 1};
	command.copyImage(vk::Image(output.image), vk::ImageLayout::eGeneral, g.copy.image, vk::ImageLayout::eTransferDstOptimal, 1,
	                  &region);
	Upscaler::TransitionOwnImage(command, g.copy, vk::ImageLayout::eShaderReadOnlyOptimal);
	const vk::DescriptorImageInfo src {g.sampler, g.copy.view, vk::ImageLayout::eShaderReadOnlyOptimal};
	const vk::DescriptorImageInfo dst {nullptr, vk::ImageView(output.view), vk::ImageLayout::eGeneral};
	std::array<vk::WriteDescriptorSet, 2> writes {};
	writes[0].dstBinding      = 0;
	writes[0].descriptorCount = 1;
	writes[0].descriptorType  = vk::DescriptorType::eCombinedImageSampler;
	writes[0].pImageInfo      = &src;
	writes[1].dstBinding      = 1;
	writes[1].descriptorCount = 1;
	writes[1].descriptorType  = vk::DescriptorType::eStorageImage;
	writes[1].pImageInfo      = &dst;
	command.bindPipeline(vk::PipelineBindPoint::eCompute, g.pipeline);
	command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, g.layout, 0, static_cast<uint32_t>(writes.size()), writes.data());
	command.pushConstants(g.layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(float), &amount);
	command.dispatch((output.width + 7) / 8, (output.height + 7) / 8, 1);
	Upscaler::FullBarrier(command);
	return true;
}

void Shutdown(GraphicContext& graphics) {
	std::lock_guard lock(g.mutex);
	if (graphics.device == nullptr) return;
	Upscaler::DestroyOwnImage(graphics, g.copy);
	if (g.pipeline) graphics.device.destroyPipeline(g.pipeline);
	if (g.layout) graphics.device.destroyPipelineLayout(g.layout);
	if (g.set_layout) graphics.device.destroyDescriptorSetLayout(g.set_layout);
	if (g.sampler) graphics.device.destroySampler(g.sampler);
	g.pipeline   = nullptr;
	g.layout     = nullptr;
	g.set_layout = nullptr;
	g.sampler    = nullptr;
}

} // namespace Libs::Graphics::Sharpen
