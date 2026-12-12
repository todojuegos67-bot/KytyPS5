#include "graphics/host_gpu/renderer/wolverineHudless.h"

#include "common/assert.h"
#include "common/logging/log.h"
#include "graphics/host_gpu/renderer/fsr3FrameGen.h"
#include "graphics/host_gpu/renderer/pipeline/descriptors.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/renderer/upscaler/dlssg.h"
#include "graphics/shader/recompiler/ir/ShaderIR.h"

#include <atomic>
#include <chrono>
#include <cinttypes>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>

namespace Libs::Graphics::WolverineHudless {

namespace {

// Frank's hash of the compute merge (title and play); the marker scope below finds it too if our hash differs.
constexpr uint64_t FinalMergeCompute = 0x0cd99ace1ed451f6ull;
constexpr uint32_t MinWidth          = 1280;

struct Capture {
	VulkanImage image;
	bool        fresh = false; // taken since the buffer's last flip
};

std::mutex                  g_mutex;
std::map<uint64_t, Capture> g_captures; // by the flip buffer's guest address
VulkanImage                 g_ui_saved;
bool                        g_logged      = false;
thread_local bool           t_in_merge    = false;
std::atomic<int>            g_ui_depth {0};     // inside "UIViewComposite" (depth of markers below it + 1)
std::atomic<bool>           g_ui_done {false};  // this scope's first merge already has its copy
std::atomic<uint64_t>       g_taken {0}, g_made {0};
std::chrono::steady_clock::time_point g_window {};
// The game's flip buffers (guest addresses), as the presenter copies them (TakeFor). The retail game sends no pass
// markers and the merge's hash differs from build to build, so the merge is found by what it does: one compute
// dispatch that reads one RGBA8 UI layer (>= MinWidth) and writes one of these flip buffers as storage.
constexpr size_t      MaxFlips = 8;
std::atomic<uint64_t> g_flips[MaxFlips] {};
std::atomic<uint64_t> g_merge_hash {0}; // the merge's hash once found (logged once)

bool IsFlip(uint64_t address) {
	if (address == 0) {
		return false;
	}
	for (auto& f: g_flips) {
		const uint64_t v = f.load(std::memory_order_relaxed);
		if (v == address) {
			return true;
		}
		if (v == 0) {
			return false;
		}
	}
	return false;
}

void NoteFlip(uint64_t address) {
	for (auto& f: g_flips) {
		uint64_t v = f.load(std::memory_order_relaxed);
		if (v == address) {
			return;
		}
		if (v == 0 && f.compare_exchange_strong(v, address, std::memory_order_relaxed)) {
			return;
		}
		if (v == address) {
			return;
		}
	}
}

bool EnvOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_FG_HUDLESS");
		return v == nullptr || v[0] != '0';
	}();
	return on;
}

void Copy(CommandRecorder command, vk::Image source, VulkanImage& destination) {
	Transit(command, destination, vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite);
	vk::ImageCopy copy {};
	copy.srcSubresource = vk::ImageSubresourceLayers {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	copy.dstSubresource = vk::ImageSubresourceLayers {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	copy.extent         = destination.extent;
	command.copyImage(source, vk::ImageLayout::eTransferSrcOptimal, destination.image,
	                  vk::ImageLayout::eTransferDstOptimal, 1, &copy);
}

} // namespace

bool Wanted() {
	return EnvOn() && (Fsr3::FrameGen::Enabled() || Dlssg::Active());
}

void PushMarker(const char* name, uint32_t max_chars) {
	const int depth = g_ui_depth.load(std::memory_order_relaxed);
	if (depth > 0) {
		g_ui_depth.store(depth + 1, std::memory_order_relaxed);
		return;
	}
	if (max_chars >= 12 && std::strncmp(name, "UIViewCompos", 12) == 0) {
		g_ui_depth.store(1, std::memory_order_relaxed);
		g_ui_done.store(false, std::memory_order_relaxed);
	}
}

void PopMarker() {
	const int depth = g_ui_depth.load(std::memory_order_relaxed);
	if (depth > 0) {
		g_ui_depth.store(depth - 1, std::memory_order_relaxed);
	}
}

void Ensure(GraphicContext& graphics, VulkanImage& image, vk::Extent2D extent, vk::Format format,
            vk::ImageUsageFlags usage, CommandScheduler* scheduler) {
	if (image.image != nullptr && image.extent.width == extent.width && image.extent.height == extent.height &&
	    image.format == format && image.usage == usage) {
		return;
	}
	if (image.image != nullptr && scheduler != nullptr) {
		scheduler->DeferOperation([&graphics, handle = image.image, allocation = image.allocation] {
			VulkanImage old;
			old.image      = handle;
			old.allocation = allocation;
			graphics.DeleteImage(old);
		});
		image.image      = nullptr;
		image.allocation = nullptr;
		image.state      = {};
	} else if (image.image != nullptr) {
		graphics.DeleteImage(image);
		image.state = {};
	}
	vk::ImageCreateInfo create {};
	create.sType         = vk::StructureType::eImageCreateInfo;
	create.imageType     = vk::ImageType::e2D;
	create.extent        = vk::Extent3D {extent.width, extent.height, 1};
	create.mipLevels     = 1;
	create.arrayLayers   = 1;
	create.format        = format;
	create.tiling        = vk::ImageTiling::eOptimal;
	create.initialLayout = vk::ImageLayout::eUndefined;
	create.usage         = usage;
	create.sharingMode   = vk::SharingMode::eExclusive;
	create.samples       = vk::SampleCountFlagBits::e1;
	if (!graphics.CreateImage(create, image)) {
		EXIT("failed to allocate a HUD-less image, extent=%ux%u format=%d\n", extent.width, extent.height,
		     static_cast<int>(format));
	}
}

void Transit(CommandRecorder command, VulkanImage& image, vk::ImageLayout layout, vk::AccessFlags2 access) {
	const auto stage = access == vk::AccessFlagBits2::eTransferRead || access == vk::AccessFlagBits2::eTransferWrite
	                       ? vk::PipelineStageFlagBits2::eTransfer
	                       : vk::PipelineStageFlagBits2::eAllCommands;
	vk::ImageMemoryBarrier2 barrier {};
	barrier.srcStageMask                    = image.state.pl_stage;
	barrier.srcAccessMask                   = image.state.access_mask;
	barrier.dstStageMask                    = stage;
	barrier.dstAccessMask                   = access;
	barrier.oldLayout                       = image.state.layout;
	barrier.newLayout                       = layout;
	barrier.srcQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
	barrier.image                           = image.image;
	barrier.subresourceRange.aspectMask     = vk::ImageAspectFlagBits::eColor;
	barrier.subresourceRange.baseMipLevel   = 0;
	barrier.subresourceRange.levelCount     = 1;
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount     = 1;
	vk::DependencyInfo dependency {};
	dependency.imageMemoryBarrierCount = 1;
	dependency.pImageMemoryBarriers    = &barrier;
	command.pipelineBarrier2(dependency);
	image.state = {stage, access, layout};
}

void BeforeDispatch(CommandBuffer& buffer, uint64_t hash, std::span<const ShaderRecompiler::IR::ImageResource> resources,
                    std::span<const TextureBinding> images, const std::function<void()>& dispatch) {
	if (t_in_merge || resources.size() != images.size()) {
		return;
	}
	const bool in_scope = g_ui_depth.load(std::memory_order_relaxed) > 0;
	const uint64_t known = g_merge_hash.load(std::memory_order_relaxed);
	if (!in_scope && hash != FinalMergeCompute && (known != 0 ? hash != known : false)) {
		return;
	}
	if (!in_scope) {
		// No marker scope (retail): only a dispatch that writes a flip buffer as storage can be the merge.
		bool writes_flip = false;
		for (size_t i = 0; i < images.size() && !writes_flip; ++i) {
			writes_flip = images[i].image_id && resources[i].written &&
			              resources[i].resource_class == ShaderRecompiler::IR::ImageResourceClass::Storage &&
			              IsFlip(images[i].desc.info.data.address);
		}
		if (!writes_flip) {
			return;
		}
	}
	if (in_scope && g_ui_done.load(std::memory_order_relaxed)) {
		return; // only the first merge of the frame: later views' flip already holds the first view's UI
	}
	const TextureBinding* ui    = nullptr;
	const TextureBinding* flip  = nullptr;
	uint32_t              uis   = 0;
	uint32_t              flips = 0;
	for (size_t i = 0; i < images.size(); ++i) {
		const auto& info = images[i].desc.info;
		if (!images[i].image_id || info.extent.width < MinWidth) {
			continue;
		}
		if (resources[i].written && resources[i].resource_class == ShaderRecompiler::IR::ImageResourceClass::Storage) {
			flip = &images[i];
			flips++;
		} else if (!resources[i].written &&
		           (info.pixel_format == vk::Format::eR8G8B8A8Unorm || info.pixel_format == vk::Format::eR8G8B8A8Srgb)) {
			ui = &images[i];
			uis++;
		}
	}
	auto& context = buffer.GetContext();
	auto& cache   = context.GetTextureCache();
	auto& graphics = context.GetGraphics();
	std::lock_guard lock(g_mutex);
	if (!g_logged) {
		g_logged = true;
		LOGF("[fg] hudless: UI merge %016" PRIx64 " (%s): %u UI layer(s), %u flip target(s)\n", hash,
		     in_scope ? "UIViewComposite" : "hash", uis, flips);
		for (size_t i = 0; i < images.size(); ++i) {
			const auto& info = images[i].desc.info;
			LOGF("[fg] hudless:   image[%zu] addr=0x%010" PRIx64 " %ux%u vk format %d %s\n", i, info.data.address,
			     info.extent.width, info.extent.height, static_cast<int>(info.pixel_format),
			     resources[i].written ? "written" : "read");
		}
	}
	if (uis != 1 || flips != 1) {
		return; // not the merge as expected: leave it alone (no HUD-less this frame)
	}
	if (g_merge_hash.load(std::memory_order_relaxed) == 0) {
		g_merge_hash.store(hash, std::memory_order_relaxed);
		Log::WriteToConsoleAndLog(fmt::format("[fg] hudless: fusion de la UI encontrada, shader {:016x} ({}), {}x{}\n",
		                                      hash, in_scope ? "UIViewComposite" : "escribe el flip",
		                                      flip->desc.info.extent.width, flip->desc.info.extent.height));
	}
	if (!in_scope) {
		const auto found = g_captures.find(flip->desc.info.data.address);
		if (found != g_captures.end() && found->second.fresh) {
			return; // this flip buffer already has its HUD-less copy (first view only)
		}
	}
	g_ui_done.store(true, std::memory_order_relaxed);
	auto& ui_image   = cache.GetImage(ui->image_id);
	auto& flip_image = cache.GetImage(flip->image_id);
	if (ui_image.backing.image == nullptr || flip_image.backing.image == nullptr) {
		return;
	}
	auto&      capture     = g_captures[flip_image.info.data.address];
	const auto ui_extent   = vk::Extent2D {ui_image.backing.extent.width, ui_image.backing.extent.height};
	const auto flip_extent = vk::Extent2D {flip_image.backing.extent.width, flip_image.backing.extent.height};
	auto*      scheduler   = &context.GetCommandScheduler();
	Ensure(graphics, g_ui_saved, ui_extent, ui_image.backing.format,
	       vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst, scheduler);
	Ensure(graphics, capture.image, flip_extent, flip_image.backing.format,
	       vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst, scheduler);
	const auto shader_access = vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite;
	const auto ui_layout     = ui->layout;
	const auto flip_layout   = flip->layout;

	// Keep the UI layer, clear it, and merge into the flip buffer: the frame without its HUD.
	buffer.EndRendering();
	auto command = buffer.Recorder();
	ui_image.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, {}, command);
	Copy(command, ui_image.backing.image, g_ui_saved);
	ui_image.Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, {}, command);
	const vk::ClearColorValue       clear {};
	const vk::ImageSubresourceRange range {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
	command.clearColorImage(ui_image.backing.image, vk::ImageLayout::eTransferDstOptimal, &clear, 1, &range);
	ui_image.Transit(ui_layout, vk::AccessFlagBits2::eShaderRead, {}, command);
	flip_image.Transit(flip_layout, shader_access, {}, command);
	t_in_merge = true;
	dispatch();
	t_in_merge = false;

	// Keep that frame, put the UI layer back; the game's own merge follows and overwrites the flip buffer.
	buffer.EndRendering();
	command = buffer.Recorder();
	flip_image.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, {}, command);
	Copy(command, flip_image.backing.image, capture.image);
	capture.fresh = true;
	Transit(command, g_ui_saved, vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead);
	ui_image.Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, {}, command);
	vk::ImageCopy back {};
	back.srcSubresource = vk::ImageSubresourceLayers {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	back.dstSubresource = vk::ImageSubresourceLayers {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	back.extent         = g_ui_saved.extent;
	command.copyImage(g_ui_saved.image, vk::ImageLayout::eTransferSrcOptimal, ui_image.backing.image,
	                  vk::ImageLayout::eTransferDstOptimal, 1, &back);
	ui_image.Transit(ui_layout, vk::AccessFlagBits2::eShaderRead, {}, command);
	flip_image.Transit(flip_layout, shader_access, {}, command);
	g_made.fetch_add(1, std::memory_order_relaxed);
}

bool TakeFor(CommandRecorder command, GraphicContext& graphics, uint64_t address, vk::Format format, VulkanImage& into) {
	std::lock_guard lock(g_mutex);
	const auto now = std::chrono::steady_clock::now();
	if (g_window == std::chrono::steady_clock::time_point {}) {
		g_window = now;
	}
	if (now - g_window >= std::chrono::seconds(5)) {
		const float s = std::chrono::duration<float>(now - g_window).count();
		Log::WriteToConsoleAndLog(fmt::format("[fg] hudless (5 s): {:.1f}/s entregadas a la frame gen, {:.1f}/s hechas, "
		                                      "shader {:016x}\n",
		                                      static_cast<float>(g_taken.exchange(0)) / s,
		                                      static_cast<float>(g_made.exchange(0)) / s,
		                                      g_merge_hash.load(std::memory_order_relaxed)));
		g_window = now;
	}
	NoteFlip(address);
	const auto found = g_captures.find(address);
	if (found == g_captures.end() || !found->second.fresh) {
		return false;
	}
	auto& capture = found->second;
	capture.fresh = false;
	// Same raw bits as the frame's own copy (an sRGB flip buffer goes into a UNORM frame): copy, not blit.
	Ensure(graphics, into, {capture.image.extent.width, capture.image.extent.height}, format,
	       vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst |
	           vk::ImageUsageFlagBits::eSampled);
	Transit(command, capture.image, vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead);
	Copy(command, capture.image.image, into);
	g_taken.fetch_add(1, std::memory_order_relaxed);
	return true;
}

} // namespace Libs::Graphics::WolverineHudless
