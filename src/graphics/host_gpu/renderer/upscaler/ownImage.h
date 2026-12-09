#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_OWNIMAGE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_OWNIMAGE_H_

// Small images the upscalers own (FSR 4's history and scratch, the sharpen copy, DLSS-G's input copies): VMA memory,
// one level, one layer, layout tracked here.
#include "graphics/host_gpu/graphicContext.h"

namespace Libs::Graphics::Upscaler {

struct OwnImage {
	vk::Image       image  = nullptr;
	VmaAllocation   memory = VK_NULL_HANDLE;
	vk::ImageView   view   = nullptr;
	vk::Format      format = vk::Format::eUndefined;
	vk::Extent2D    extent {};
	vk::ImageAspectFlags aspect = vk::ImageAspectFlagBits::eColor;
	vk::ImageLayout layout = vk::ImageLayout::eUndefined;
};

inline void DestroyOwnImage(GraphicContext& graphics, OwnImage& t) {
	if (t.view) graphics.device.destroyImageView(t.view);
	if (t.image) vmaDestroyImage(graphics.allocator, static_cast<VkImage>(t.image), t.memory);
	t = {};
}

inline bool CreateOwnImage(GraphicContext& graphics, OwnImage& t, vk::Extent2D extent, vk::Format format,
                           vk::ImageUsageFlags usage, vk::ImageAspectFlags aspect = vk::ImageAspectFlagBits::eColor) {
	DestroyOwnImage(graphics, t);
	VkImageCreateInfo create {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
	create.imageType     = VK_IMAGE_TYPE_2D;
	create.extent        = {extent.width, extent.height, 1};
	create.mipLevels     = 1;
	create.arrayLayers   = 1;
	create.format        = static_cast<VkFormat>(format);
	create.tiling        = VK_IMAGE_TILING_OPTIMAL;
	create.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	create.usage         = static_cast<VkImageUsageFlags>(usage);
	create.sharingMode   = VK_SHARING_MODE_EXCLUSIVE;
	create.samples       = VK_SAMPLE_COUNT_1_BIT;
	VmaAllocationCreateInfo alloc {};
	alloc.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
	VkImage image = VK_NULL_HANDLE;
	if (vmaCreateImage(graphics.allocator, &create, &alloc, &image, &t.memory, nullptr) != VK_SUCCESS) {
		t = {};
		return false;
	}
	t.image  = image;
	t.format = format;
	t.extent = extent;
	t.aspect = aspect;
	vk::ImageViewCreateInfo view_info {};
	view_info.image            = t.image;
	view_info.viewType         = vk::ImageViewType::e2D;
	view_info.format           = format;
	view_info.subresourceRange = {aspect, 0, 1, 0, 1};
	if (graphics.device.createImageView(&view_info, nullptr, &t.view) != vk::Result::eSuccess) {
		DestroyOwnImage(graphics, t);
		return false;
	}
	return true;
}

// Whole-image layout change; everything before it (any stage) is waited for.
inline void TransitionOwnImage(vk::CommandBuffer command, OwnImage& t, vk::ImageLayout layout) {
	if (t.layout == layout) return;
	vk::ImageMemoryBarrier2 barrier {};
	barrier.srcStageMask     = vk::PipelineStageFlagBits2::eAllCommands;
	barrier.srcAccessMask    = vk::AccessFlagBits2::eMemoryWrite;
	barrier.dstStageMask     = vk::PipelineStageFlagBits2::eAllCommands;
	barrier.dstAccessMask    = vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;
	barrier.oldLayout        = t.layout;
	barrier.newLayout        = layout;
	barrier.image            = t.image;
	// A depth-stencil image changes layout in both aspects (no separateDepthStencilLayouts needed).
	const bool stencil = t.format == vk::Format::eD32SfloatS8Uint || t.format == vk::Format::eD24UnormS8Uint ||
	                     t.format == vk::Format::eD16UnormS8Uint;
	barrier.subresourceRange = {stencil ? t.aspect | vk::ImageAspectFlagBits::eStencil : t.aspect, 0, 1, 0, 1};
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	vk::DependencyInfo dependency {};
	dependency.imageMemoryBarrierCount = 1;
	dependency.pImageMemoryBarriers    = &barrier;
	command.pipelineBarrier2(dependency);
	t.layout = layout;
}

inline void FullBarrier(vk::CommandBuffer command) {
	vk::MemoryBarrier2 barrier {};
	barrier.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	barrier.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite;
	barrier.dstStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	barrier.dstAccessMask = vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;
	vk::DependencyInfo dependency {};
	dependency.memoryBarrierCount = 1;
	dependency.pMemoryBarriers    = &barrier;
	command.pipelineBarrier2(dependency);
}

} // namespace Libs::Graphics::Upscaler

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_OWNIMAGE_H_
