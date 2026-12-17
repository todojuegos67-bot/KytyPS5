// (fork-weave-efectos) Traído de todojuegos67-bot/kytyps5 (GPL-2): frame-gen.cpp SsrCaptureGbuffer, rehecho (ver la
// cabecera). Diferencias: el consumidor no se aprende de los draws del G-buffer (esos van por los workers del weave y
// no queremos enganches ahí): es el primer dispatch del fotograma que enlaza una imagen R32_UINT de 4+ capas de al
// menos 640x360; KYTY_GBUF_CS=<hash hex> lo fija a un shader concreto (los candidatos salen en el log).
#include "local/gbuf-captura.h"

#include "graphics/host_gpu/renderer/cache/textureCache.h"
#include "graphics/host_gpu/renderer/image/image.h"
#include "graphics/host_gpu/renderer/pipeline/descriptors.h"

#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "local/vulkan-recording.h"
#endif

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <vector>

namespace Libs::Graphics::FrameGen {
namespace {

struct Copy {
	VkImage       image = VK_NULL_HANDLE;
	VmaAllocation mem   = nullptr;
	vk::ImageView views[4] {};
	uint64_t      retired_at = 0;
};

struct State {
	std::mutex            mutex; // (copy / views: escritos en el hilo de GPU, leídos en el del reescalado)
	Copy                  cur;
	vk::Extent2D          extent {};
	vk::ImageLayout       layout = vk::ImageLayout::eUndefined;
	std::vector<Copy>     retired;
	bool                  failed = false;
	uint64_t              copied_frame = ~0ull;
	vk::Extent2D          resize_to {};
	uint32_t              resize_seen = 0;
	std::vector<uint64_t> candidates;
	std::atomic<uint64_t> frame {0};
	std::atomic<uint64_t> copies {0};
	GraphicContext*       graphics = nullptr;
	// (fork-weave-rt3) El depth del consumidor (Reflejos RT: detección de agua), como SsrCaptureDepth del fork viejo.
	Copy                  depth;
	vk::Format            depth_format = vk::Format::eUndefined;
	vk::Extent2D          depth_extent {};
	vk::ImageLayout       depth_layout = vk::ImageLayout::eUndefined;
	uint64_t              depth_frame  = ~0ull;
	bool                  depth_failed = false;
} g;

bool DepthWanted() {
	static const bool wanted = [] {
		const char* v = std::getenv("KYTY_RT_REFLECTIONS");
		return v != nullptr && *v != '\0' && *v != '0';
	}();
	return wanted;
}

bool IsDepthFormat(vk::Format f) {
	return f == vk::Format::eD32Sfloat || f == vk::Format::eD32SfloatS8Uint || f == vk::Format::eD24UnormS8Uint ||
	       f == vk::Format::eX8D24UnormPack32 || f == vk::Format::eD16Unorm || f == vk::Format::eD16UnormS8Uint;
}

uint64_t PinnedCs() {
	static const uint64_t pinned = [] {
		const char* v = std::getenv("KYTY_GBUF_CS");
		return v != nullptr && *v != '\0' ? std::strtoull(v, nullptr, 16) : 0ull;
	}();
	return pinned;
}

void Destroy(GraphicContext& graphics, Copy& c) {
	for (auto& v: c.views)
		if (v != nullptr) graphics.device.destroyImageView(v, nullptr), v = nullptr;
	if (c.image != VK_NULL_HANDLE) vmaDestroyImage(graphics.allocator, c.image, c.mem);
	c.image = VK_NULL_HANDLE, c.mem = nullptr;
}

bool Create(GraphicContext& graphics, vk::Extent2D extent) {
	VkImageCreateInfo create {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
	create.imageType   = VK_IMAGE_TYPE_2D;
	create.format      = VK_FORMAT_R32_UINT;
	create.extent      = {extent.width, extent.height, 1};
	create.mipLevels   = 1;
	create.arrayLayers = 4;
	create.samples     = VK_SAMPLE_COUNT_1_BIT;
	create.tiling      = VK_IMAGE_TILING_OPTIMAL;
	create.usage       = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
	VmaAllocationCreateInfo allocate {};
	allocate.usage = VMA_MEMORY_USAGE_AUTO;
	if (vmaCreateImage(graphics.allocator, &create, &allocate, &g.cur.image, &g.cur.mem, nullptr) != VK_SUCCESS) {
		g.cur.image = VK_NULL_HANDLE;
		return false;
	}
	for (uint32_t i = 0; i < 4; ++i) {
		vk::ImageViewCreateInfo view_info {};
		view_info.image            = vk::Image(g.cur.image);
		view_info.viewType         = vk::ImageViewType::e2D;
		view_info.format           = vk::Format::eR32Uint;
		view_info.subresourceRange = vk::ImageSubresourceRange {vk::ImageAspectFlagBits::eColor, 0, 1, i, 1};
		if (graphics.device.createImageView(&view_info, nullptr, &g.cur.views[i]) != vk::Result::eSuccess) {
			Destroy(graphics, g.cur);
			return false;
		}
	}
	g.extent = extent;
	g.layout = vk::ImageLayout::eUndefined;
	return true;
}

void Barrier(vk::CommandBuffer command, vk::ImageLayout from, vk::ImageLayout to, vk::PipelineStageFlags2 src_stage,
             vk::AccessFlags2 src_access, vk::PipelineStageFlags2 dst_stage, vk::AccessFlags2 dst_access) {
	vk::ImageMemoryBarrier2 b {};
	b.srcStageMask        = src_stage;
	b.srcAccessMask       = src_access;
	b.dstStageMask        = dst_stage;
	b.dstAccessMask       = dst_access;
	b.oldLayout           = from;
	b.newLayout           = to;
	b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	b.image               = vk::Image(g.cur.image);
	b.subresourceRange    = vk::ImageSubresourceRange {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 4};
	vk::DependencyInfo dependency {};
	dependency.imageMemoryBarrierCount = 1;
	dependency.pImageMemoryBarriers    = &b;
	command.pipelineBarrier2(dependency);
}

// (fork-weave-rt3) SsrCaptureDepth del fork viejo: el depth del consumidor (un backing de formato depth de al menos el
// tamaño del G-buffer; KYTY_RT_REFLECTIONS_DEPTH=<n>: el n-ésimo) copiado justo después de las capas, mismo comando.
// Llamado con g.mutex tomado.
void CaptureDepth(GraphicContext& graphics, TextureCache& cache, vk::CommandBuffer command, std::span<const TextureBinding> images,
                  vk::Extent2D extent, uint64_t frame) {
	if (!DepthWanted() || g.depth_failed) return;
	static const int which = [] {
		const char* v = std::getenv("KYTY_RT_REFLECTIONS_DEPTH");
		return v != nullptr ? std::clamp(std::atoi(v), 0, 7) : 0;
	}();
	const TextureBinding* binding = nullptr;
	Image*                image   = nullptr;
	int                   seen    = 0;
	for (const auto& b: images) {
		if (!b.image_id || b.pending) continue;
		Image* im = cache.TryGetImage(b.image_id);
		if (im == nullptr || im->backing.image == nullptr || !IsDepthFormat(im->backing.format)) continue;
		if (im->backing.extent.width < extent.width || im->backing.extent.height < extent.height) continue;
		if (seen++ < which) continue;
		binding = &b, image = im;
		break;
	}
	if (image == nullptr) {
		static bool said = false;
		if (!said) {
			said = true;
			std::printf("[efectos] G-buffer: el consumidor no enlaza depth: Reflejos RT sin detección de agua\n");
			std::fflush(stdout);
		}
		return;
	}
	const vk::Format fmt = image->backing.format;
	if (g.depth.image != VK_NULL_HANDLE && (g.depth_extent != extent || g.depth_format != fmt)) {
		Copy r       = g.depth;
		r.retired_at = frame;
		g.retired.push_back(r);
		g.depth        = {};
		g.depth_layout = vk::ImageLayout::eUndefined;
		g.depth_frame  = ~0ull;
	}
	if (g.depth.image == VK_NULL_HANDLE) {
		VkImageCreateInfo create {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
		create.imageType   = VK_IMAGE_TYPE_2D;
		create.format      = static_cast<VkFormat>(fmt);
		create.extent      = {extent.width, extent.height, 1};
		create.mipLevels   = 1;
		create.arrayLayers = 1;
		create.samples     = VK_SAMPLE_COUNT_1_BIT;
		create.tiling      = VK_IMAGE_TILING_OPTIMAL;
		create.usage       = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
		VmaAllocationCreateInfo allocate {};
		allocate.usage = VMA_MEMORY_USAGE_AUTO;
		if (vmaCreateImage(graphics.allocator, &create, &allocate, &g.depth.image, &g.depth.mem, nullptr) != VK_SUCCESS) {
			g.depth.image  = VK_NULL_HANDLE;
			g.depth_failed = true;
			std::printf("[efectos] G-buffer: no se pudo crear la copia del depth: Reflejos RT sin detección de agua\n");
			std::fflush(stdout);
			return;
		}
		vk::ImageViewCreateInfo view_info {};
		view_info.image            = vk::Image(g.depth.image);
		view_info.viewType         = vk::ImageViewType::e2D;
		view_info.format           = fmt;
		view_info.subresourceRange = vk::ImageSubresourceRange {vk::ImageAspectFlagBits::eDepth, 0, 1, 0, 1};
		if (graphics.device.createImageView(&view_info, nullptr, &g.depth.views[0]) != vk::Result::eSuccess) {
			g.depth.views[0] = nullptr;
			Destroy(graphics, g.depth);
			g.depth_failed = true;
			return;
		}
		g.depth_extent = extent, g.depth_format = fmt;
		std::printf("[efectos] G-buffer: depth copiado con el G-buffer (%ux%u, formato %d @0x%llx): detección de agua\n", extent.width,
		            extent.height, static_cast<int>(fmt), static_cast<unsigned long long>(binding->desc.info.data.address));
		std::fflush(stdout);
	}
	const ImageSubresourceRange range {0, 1, 0, 1};
	// (las transiciones nombran todos los aspectos de una imagen depth / stencil; la copia y la vista solo el depth)
	const vk::ImageAspectFlags full_aspect =
	    (fmt == vk::Format::eD32Sfloat || fmt == vk::Format::eD16Unorm || fmt == vk::Format::eX8D24UnormPack32)
	        ? vk::ImageAspectFlags(vk::ImageAspectFlagBits::eDepth)
	        : (vk::ImageAspectFlagBits::eDepth | vk::ImageAspectFlagBits::eStencil);
	image->Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, range, command);
	const auto barrier = [&](vk::ImageLayout from, vk::ImageLayout to, vk::PipelineStageFlags2 src_stage, vk::AccessFlags2 src_access,
	                         vk::PipelineStageFlags2 dst_stage, vk::AccessFlags2 dst_access) {
		vk::ImageMemoryBarrier2 b {};
		b.srcStageMask        = src_stage;
		b.srcAccessMask       = src_access;
		b.dstStageMask        = dst_stage;
		b.dstAccessMask       = dst_access;
		b.oldLayout           = from;
		b.newLayout           = to;
		b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.image               = vk::Image(g.depth.image);
		b.subresourceRange    = vk::ImageSubresourceRange {full_aspect, 0, 1, 0, 1};
		vk::DependencyInfo dependency {};
		dependency.imageMemoryBarrierCount = 1;
		dependency.pImageMemoryBarriers    = &b;
		command.pipelineBarrier2(dependency);
	};
	barrier(g.depth_layout, vk::ImageLayout::eTransferDstOptimal, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eShaderRead,
	        vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite);
	vk::ImageCopy copy {};
	copy.srcSubresource = vk::ImageSubresourceLayers {vk::ImageAspectFlagBits::eDepth, 0, 0, 1};
	copy.dstSubresource = vk::ImageSubresourceLayers {vk::ImageAspectFlagBits::eDepth, 0, 0, 1};
	copy.extent         = vk::Extent3D {extent.width, extent.height, 1};
	command.copyImage(image->backing.image, vk::ImageLayout::eTransferSrcOptimal, vk::Image(g.depth.image), vk::ImageLayout::eTransferDstOptimal,
	                  1, &copy);
	barrier(vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal, vk::PipelineStageFlagBits2::eTransfer,
	        vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eShaderRead);
	g.depth_layout = vk::ImageLayout::eShaderReadOnlyOptimal;
	const vk::ImageLayout back = binding->layout == vk::ImageLayout::eUndefined ? vk::ImageLayout::eGeneral : binding->layout;
	image->Transit(back, vk::AccessFlagBits2::eShaderRead, range, command);
	g.depth_frame = frame;
}

} // namespace

uint64_t GbufFrame() { return g.frame.load(std::memory_order_relaxed); }

bool GbufWanted() {
	static const bool wanted = [] {
		const auto on = [](const char* name) {
			const char* v = std::getenv(name);
			return v != nullptr && *v != '\0' && *v != '0';
		};
		return on("KYTY_SSGI") || on("KYTY_SSR") || on("KYTY_RT_REFLECTIONS"); // (fork-weave-rt3: Reflejos RT)
	}();
	return wanted;
}

void GbufFrameTick() {
	if (GbufWanted()) g.frame.fetch_add(1, std::memory_order_relaxed);
}

uint64_t GbufCopies() { return g.copies.load(std::memory_order_relaxed); }

uint64_t GbufCopiedFrame() {
	std::lock_guard lock(g.mutex);
	return g.copied_frame;
}

void GbufOnDispatch(GraphicContext& graphics, TextureCache& cache, vk::CommandBuffer command, uint64_t cs_hash,
                    std::span<const TextureBinding> images) {
	if (!GbufWanted() || command == nullptr) return;
	const uint64_t frame = g.frame.load(std::memory_order_relaxed);
	std::lock_guard lock(g.mutex);
	if (g.failed || g.copied_frame == frame) return; // (una vez por fotograma: el primer consumidor)
	if (PinnedCs() != 0 && cs_hash != PinnedCs()) return;
	const TextureBinding* binding = nullptr;
	Image*                image   = nullptr;
	for (const auto& b: images) {
		if (!b.image_id || b.pending) continue;
		Image* im = cache.TryGetImage(b.image_id);
		if (im == nullptr || im->backing.image == nullptr || im->backing.format != vk::Format::eR32Uint || im->backing.layers < 4 ||
		    im->backing.extent.width < 640 || im->backing.extent.height < 360)
			continue;
		binding = &b, image = im;
		break;
	}
	if (image == nullptr) return;
	if (std::find(g.candidates.begin(), g.candidates.end(), cs_hash) == g.candidates.end() && g.candidates.size() < 8) {
		g.candidates.push_back(cs_hash);
		std::printf("[efectos] G-buffer: consumidor CS %016llx (%ux%u x%u R32_UINT @0x%llx)%s\n", static_cast<unsigned long long>(cs_hash),
		            image->backing.extent.width, image->backing.extent.height, image->backing.layers,
		            static_cast<unsigned long long>(binding->desc.info.data.address),
		            g.candidates.size() == 1 ? " (se copia en el primero de cada fotograma; KYTY_GBUF_CS=<hash> lo fija)" : "");
		std::fflush(stdout);
	}
	g.graphics = &graphics;
	const vk::Extent2D extent {image->backing.extent.width, image->backing.extent.height};
	for (size_t i = 0; i < g.retired.size();) {
		if (frame < g.retired[i].retired_at + 8) {
			++i;
			continue;
		}
		Destroy(graphics, g.retired[i]);
		g.retired[i] = g.retired.back();
		g.retired.pop_back();
	}
	if (g.cur.image != VK_NULL_HANDLE && g.extent != extent) {
		if (g.resize_to != extent) g.resize_to = extent, g.resize_seen = 0;
		if (++g.resize_seen < 30) return; // (otra vista en el fotograma, no un cambio de resolución)
		Copy r = g.cur;
		r.retired_at = frame;
		g.retired.push_back(r);
		g.cur = {};
	}
	g.resize_seen = 0;
	if (g.cur.image == VK_NULL_HANDLE && !Create(graphics, extent)) {
		g.failed = true;
		std::printf("[efectos] G-buffer: no se pudo crear la copia (%ux%u x4): sin G-buffer\n", extent.width, extent.height);
		std::fflush(stdout);
		return;
	}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	LocalVulkanRecording::Drain(); // (como el original: lo grabado antes, antes de las barreras de la caché)
#endif
	const ImageSubresourceRange range {0, 1, 0, 4};
	image->Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, range, command);
	Barrier(command, g.layout, vk::ImageLayout::eTransferDstOptimal, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eShaderRead,
	        vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite);
	vk::ImageCopy copy {};
	copy.srcSubresource = vk::ImageSubresourceLayers {vk::ImageAspectFlagBits::eColor, 0, 0, 4};
	copy.dstSubresource = vk::ImageSubresourceLayers {vk::ImageAspectFlagBits::eColor, 0, 0, 4};
	copy.extent         = vk::Extent3D {extent.width, extent.height, 1};
	command.copyImage(image->backing.image, vk::ImageLayout::eTransferSrcOptimal, vk::Image(g.cur.image), vk::ImageLayout::eTransferDstOptimal, 1,
	                  &copy);
	Barrier(command, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal, vk::PipelineStageFlagBits2::eTransfer,
	        vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eShaderRead);
	g.layout = vk::ImageLayout::eShaderReadOnlyOptimal;
	// (de vuelta al layout con que el dispatch la enlazó: CommitBindings parte de este estado)
	const vk::ImageLayout back = binding->layout == vk::ImageLayout::eUndefined ? vk::ImageLayout::eGeneral : binding->layout;
	image->Transit(back, vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite, range, command);
	CaptureDepth(graphics, cache, command, images, extent, frame); // (fork-weave-rt3: solo con KYTY_RT_REFLECTIONS)
	g.copied_frame = frame;
	g.copies.fetch_add(1, std::memory_order_relaxed);
}

bool GbufGet(GbufCopy& out) {
	std::lock_guard lock(g.mutex);
	const uint64_t frame = g.frame.load(std::memory_order_relaxed);
	if (g.cur.image == VK_NULL_HANDLE || g.copied_frame == ~0ull || frame > g.copied_frame + 1) return false;
	for (int i = 0; i < 4; ++i) out.views[i] = g.cur.views[i];
	out.extent = g.extent;
	out.depth  = nullptr, out.depth_layout = vk::ImageLayout::eUndefined;
	if (g.depth.views[0] != nullptr && g.depth_frame == g.copied_frame && g.depth_extent == g.extent)
		out.depth = g.depth.views[0], out.depth_layout = vk::ImageLayout::eShaderReadOnlyOptimal;
	return true;
}

} // namespace Libs::Graphics::FrameGen
