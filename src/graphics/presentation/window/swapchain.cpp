#include "common/assert.h"
#include "common/common.h"
#include "common/emulatorConfig.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "common/threads.h"
#include "common/loadCurtain.h"
#include "gpu_blit_shaders/gpu_blit_fs_triangle_spv.h"
#include "gpu_blit_shaders/gpu_video_out_overlay_spv.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/barrierMerge.h"
#include "graphics/host_gpu/renderer/fsr3FrameGen.h"
#include "graphics/host_gpu/renderer/upscaler/dlssg.h"
#include "graphics/host_gpu/renderer/wolverineHudless.h"
#include "graphics/host_gpu/renderer/gpuTiming.h"
#include "graphics/host_gpu/timeline.h"

#include <optional>
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/vulkanCommon.h"
#include "graphics/presentation/presenter.h"
#include "graphics/presentation/systemOverlay.h"
#include "graphics/presentation/videoOut.h"
#include "graphics/presentation/window/windowInternal.h"
#include "graphics/host_gpu/renderer/commandRecorder.h"
#include "graphics/host_gpu/renderer/presentRt.h"
#include "graphics/host_gpu/renderer/sync.h"
#include "graphics/host_gpu/renderer/blackBox.h"
#include "graphics/presentation/window/sceneProbe.h"
#include "graphics/presentation/window/glitchCore.h"
namespace GlitchCore = Kyty::GlitchCore;

// A private copy for the frame dump (libPngEnc.cpp has its own, without file output).
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#include "stb_image_write.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cinttypes>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <memory>
#include <string>
#include <vector>
#include <vulkan/vk_platform.h>

// IWYU pragma: no_include <intrin.h>

namespace Libs::Graphics {

struct Presenter::Frame {
	VulkanImage   image;
	vk::ImageView view         = nullptr;
	uint64_t      present_tick = 0;
	bool          busy         = false;
	// The guest flip that produced this frame (sync.cpp's flip count when it was prepared):
	// lines up KYTY_FRAME_PROBE samples with per-flip renderer logs.
	uint64_t      guest_flip   = 0;
	// Frame generation's newest prepared frame when this flip was made (0: none, no motion).
	uint64_t      fg_frame     = 0;
	// Frame generation: the flip buffer before the game drew its HUD (WolverineHudless), when taken.
	VulkanImage   hudless;
	bool          has_hudless = false;

	void Configure(GraphicContext& graphics, vk::Extent2D extent, vk::Format format);
	void Transit(vk::CommandBuffer command, vk::ImageLayout layout, vk::AccessFlags2 access);
	void Transit(const CommandRecorder& command, vk::ImageLayout layout, vk::AccessFlags2 access);
	template <typename C>
	void TransitWith(const C& command, vk::ImageLayout layout, vk::AccessFlags2 access);
	void CopyFrom(CommandBuffer& command, Image& source);
	void BlitFrom(CommandBuffer& command, Image& source);
	void BlitAliasFrom(CommandBuffer& command, Image& source, vk::Format alias,
	                   GraphicContext& graphics);
	void Clear(CommandBuffer& command, const vk::ClearColorValue& color);
};

class FramePool final {
public:
	FramePool(WindowContext& window, CommandScheduler& scheduler)
	    : m_window(window), m_scheduler(scheduler) {}
	~FramePool() {
		m_scheduler.Wait(m_scheduler.CurrentTick() - 1);
		for (auto& frame: m_frames) {
			m_window.graphic_ctx.device.destroyImageView(frame->view, nullptr);
			if (frame->image.image != nullptr) {
				m_window.graphic_ctx.DeleteImage(frame->image);
			}
			if (frame->hudless.image != nullptr) {
				m_window.graphic_ctx.DeleteImage(frame->hudless);
			}
		}
	}
	KYTY_CLASS_NO_COPY(FramePool);

	void Initialize(uint32_t count, vk::Format format) {
		if (count == 0 || format == vk::Format::eUndefined) {
			EXIT("prepared-frame pool requires at least one frame\n");
		}
		Common::LockGuard lock(m_mutex);
		if (!m_frames.empty()) {
			EXIT("prepared-frame pool was initialized twice\n");
		}
		m_format = format;
		m_frames.reserve(count);
		m_free.reserve(count);
		for (uint32_t i = 0; i < count; i++) {
			auto frame = std::make_unique<Presenter::Frame>();
			m_free.push_back(frame.get());
			m_frames.push_back(std::move(frame));
		}
	}

	void SetFormat(vk::Format format) {
		if (format == vk::Format::eUndefined) {
			EXIT("prepared-frame pool requires a presentation format\n");
		}
		Common::LockGuard lock(m_mutex);
		m_format = format;
	}

	vk::Format GetFormat() {
		Common::LockGuard lock(m_mutex);
		if (m_format == vk::Format::eUndefined) {
			EXIT("prepared-frame pool has no presentation format\n");
		}
		return m_format;
	}

	Presenter::Frame* Acquire(vk::Extent2D extent, vk::Format format) {
		m_mutex.Lock();
		if (m_frames.empty()) {
			EXIT("prepared-frame pool was used before swapchain initialization\n");
		}
		// A synchronized flip may need more frames than the swapchain has images.
		// Queue capacity bounds growth; waiting here can prevent its master from recording.
		if (m_free.empty()) {
			auto frame = std::make_unique<Presenter::Frame>();
			m_free.push_back(frame.get());
			m_frames.push_back(std::move(frame));
		}
		// v-flipwait (12-14): m_free is a stack: the frame released last (the one presented last,
		// its present work maybe still on the GPU) came back first and Acquire waited for it
		// (part of "PM4 NOP FLIP", ~2 ms each). Among compatible free frames, one whose last present
		// already finished (else the oldest) is taken: same frames, same wait rule, no wait when one
		// is done. KYTY_FLIP_FRAME_LIFO=1: as before.
		static const bool lifo = [] {
			const char* value = std::getenv("KYTY_FLIP_FRAME_LIFO");
			return value != nullptr && value[0] == '1';
		}();
		auto compatible = m_free.end();
		for (auto it = m_free.begin(); it != m_free.end(); ++it) {
			const auto* f = *it;
			if (f->image.extent.width != extent.width || f->image.extent.height != extent.height ||
			    f->image.format != format) {
				continue;
			}
			if (lifo) {
				if (compatible == m_free.end()) compatible = it;
				continue;
			}
			if (compatible == m_free.end() || f->present_tick < (*compatible)->present_tick) {
				compatible = it;
			}
		}
		auto*      frame      = compatible == m_free.end() ? m_free.back() : *compatible;
		if (compatible != m_free.end()) {
			*compatible = m_free.back();
		}
		m_free.pop_back();
		if (frame->busy) {
			EXIT("prepared-frame pool returned an invalid frame\n");
		}
		frame->busy = true;
		m_mutex.Unlock();

		if (!m_scheduler.IsFree(frame->present_tick)) {
			const CpuCost::Phase wait_phase_("Flip::EsperaFramePresentado");
			m_scheduler.Wait(frame->present_tick);
		}
		return frame;
	}

	void ValidateForPresent(Presenter::Frame* frame) {
		Common::LockGuard lock(m_mutex);
		if (frame == nullptr || !frame->busy) {
			EXIT("prepared frame has invalid presentation ownership\n");
		}
	}

	void Release(Presenter::Frame* frame) {
		if (frame == nullptr) {
			EXIT("cannot release a null prepared frame\n");
		}
		Common::LockGuard lock(m_mutex);
		if (!frame->busy) {
			EXIT("prepared frame was released twice\n");
		}
		frame->busy = false;
		m_free.push_back(frame);
	}

private:
	WindowContext&                                 m_window;
	CommandScheduler&                              m_scheduler;
	Common::Mutex                                  m_mutex;
	std::vector<std::unique_ptr<Presenter::Frame>> m_frames;
	std::vector<Presenter::Frame*>                 m_free;
	vk::Format                                     m_format = vk::Format::eUndefined;
};

void Presenter::Frame::Configure(GraphicContext& graphics, vk::Extent2D extent, vk::Format format) {
	if (extent.width == 0 || extent.height == 0 || format == vk::Format::eUndefined) {
		EXIT("unsupported prepared frame, extent=%ux%u format=%d\n", extent.width, extent.height,
		     static_cast<int>(format));
	}
	auto&      dst        = image;
	const bool compatible = dst.image != nullptr && dst.extent.width == extent.width &&
	                        dst.extent.height == extent.height && dst.format == format;
	if (compatible) {
		return;
	}

	const auto features = graphics.GetFormatProperties(format).optimalTilingFeatures;
	const auto required =
	    vk::FormatFeatureFlagBits::eBlitSrc | vk::FormatFeatureFlagBits::eSampledImageFilterLinear |
	    vk::FormatFeatureFlagBits::eSampledImage | vk::FormatFeatureFlagBits::eTransferSrc |
	    vk::FormatFeatureFlagBits::eTransferDst;
	if ((features & required) != required) {
		EXIT("prepared presentation format lacks optimal blit support: format=%d features=0x%x\n",
		     static_cast<int>(format), static_cast<vk::FormatFeatureFlags::MaskType>(features));
	}

	if (dst.image != nullptr) {
		graphics.device.destroyImageView(view, nullptr);
		view = nullptr;
		graphics.DeleteImage(dst);
	}

	vk::ImageCreateInfo create {};
	create.sType         = vk::StructureType::eImageCreateInfo;
	create.imageType     = vk::ImageType::e2D;
	create.extent        = {extent.width, extent.height, 1};
	create.mipLevels     = 1;
	create.arrayLayers   = 1;
	create.format        = format;
	create.tiling        = vk::ImageTiling::eOptimal;
	create.initialLayout = vk::ImageLayout::eUndefined;
	create.usage = vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst |
	               vk::ImageUsageFlagBits::eSampled;
	create.sharingMode = vk::SharingMode::eExclusive;
	create.samples     = vk::SampleCountFlagBits::e1;
	if (!graphics.CreateImage(create, dst)) {
		EXIT("failed to allocate prepared presentation image, extent=%ux%u format=%d\n",
		     extent.width, extent.height, static_cast<int>(format));
	}
}

void Presenter::Frame::Transit(vk::CommandBuffer command, vk::ImageLayout layout, vk::AccessFlags2 access) {
	TransitWith(command, layout, access);
}

void Presenter::Frame::Transit(const CommandRecorder& command, vk::ImageLayout layout, vk::AccessFlags2 access) {
	TransitWith(command, layout, access);
}

template <typename C>
void Presenter::Frame::TransitWith(const C& command, vk::ImageLayout layout, vk::AccessFlags2 access) {
	const auto     stage  = access == vk::AccessFlagBits2::eTransferRead ||
	                                access == vk::AccessFlagBits2::eTransferWrite
	                            ? vk::PipelineStageFlagBits2::eTransfer
	                            : vk::PipelineStageFlagBits2::eAllCommands;
	constexpr auto writes = vk::AccessFlagBits2::eTransferWrite |
	                        vk::AccessFlagBits2::eShaderWrite | vk::AccessFlagBits2::eMemoryWrite;
	if (image.state.layout == layout && image.state.access_mask == access &&
	    !static_cast<bool>(image.state.access_mask & writes)) {
		return;
	}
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
	barrier.subresourceRange.levelCount     = VK_REMAINING_MIP_LEVELS;
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount     = VK_REMAINING_ARRAY_LAYERS;
	vk::DependencyInfo dependency {};
	dependency.imageMemoryBarrierCount = 1;
	dependency.pImageMemoryBarriers    = &barrier;
	command.pipelineBarrier2(dependency);
	image.state = {stage, access, layout};
	image.subresource_states.clear();
}

void Presenter::Frame::CopyFrom(CommandBuffer& command_buffer, Image& source) {
	command_buffer.EndRendering();
	// v-flipcopy (12-14): Handle() made the GPU thread wait for the recording thread to record
	// everything queued (DrainRecording: Flip::GrabaCopia 1.35 ms a flip). The copy is queued on
	// the recorder like any other command; same commands, same order. KYTY_FLIP_COPY_DIRECT=1: as before.
	static const bool direct = [] {
		const char* value = std::getenv("KYTY_FLIP_COPY_DIRECT");
		return value != nullptr && value[0] == '1';
	}();
	const CommandRecorder command = direct ? CommandRecorder(command_buffer.Handle()) : command_buffer.Recorder();
	source.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, {},
	               command);
	Transit(command, vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite);
	vk::ImageCopy copy {};
	copy.srcSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, source.backing.layers};
	copy.dstSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, image.layers};
	copy.extent         = {std::min(source.backing.extent.width, image.extent.width),
	                       std::min(source.backing.extent.height, image.extent.height), 1};
	EXIT_IF(copy.srcSubresource.layerCount != copy.dstSubresource.layerCount);
	command.copyImage(source.backing.image, vk::ImageLayout::eTransferSrcOptimal, image.image,
	                  vk::ImageLayout::eTransferDstOptimal, 1, &copy);
}

// KYTY_PRESENT_RT: another image (any extent and blittable format) scaled onto the frame.
void Presenter::Frame::BlitFrom(CommandBuffer& command_buffer, Image& source) {
	command_buffer.EndRendering();
	auto command = command_buffer.Handle();
	source.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, {},
	               command);
	Transit(command, vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite);
	vk::ImageBlit region {};
	region.srcSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	region.srcOffsets[1]  = vk::Offset3D {static_cast<int>(source.backing.extent.width),
	                                      static_cast<int>(source.backing.extent.height), 1};
	region.dstSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	region.dstOffsets[1]  = vk::Offset3D {static_cast<int>(image.extent.width),
	                                      static_cast<int>(image.extent.height), 1};
	command.blitImage(source.backing.image, vk::ImageLayout::eTransferSrcOptimal, image.image,
	                  vk::ImageLayout::eTransferDstOptimal, 1, &region, vk::Filter::eLinear);
}

void Presenter::Frame::BlitAliasFrom(CommandBuffer& command_buffer, Image& source, vk::Format alias,
                                     GraphicContext& graphics) {
	// One staging image, replaced (and the old one leaked: frames in flight may use it) when the
	// extent or alias changes. Diagnostics only.
	static VulkanImage* staging = nullptr;
	const auto          extent  = source.backing.extent;
	if (staging == nullptr || staging->format != alias || staging->extent.width != extent.width ||
	    staging->extent.height != extent.height) {
		staging = new VulkanImage;
		vk::ImageCreateInfo create {};
		create.sType         = vk::StructureType::eImageCreateInfo;
		create.imageType     = vk::ImageType::e2D;
		create.extent        = vk::Extent3D {extent.width, extent.height, 1};
		create.mipLevels     = 1;
		create.arrayLayers   = 1;
		create.format        = alias;
		create.tiling        = vk::ImageTiling::eOptimal;
		create.initialLayout = vk::ImageLayout::eUndefined;
		create.usage = vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst;
		create.sharingMode = vk::SharingMode::eExclusive;
		create.samples     = vk::SampleCountFlagBits::e1;
		if (!graphics.CreateImage(create, *staging)) {
			EXIT("failed to allocate the KYTY_PRESENT_RT staging image\n");
		}
	}
	command_buffer.EndRendering();
	auto command = command_buffer.Handle();
	source.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, {},
	               command);
	vk::ImageMemoryBarrier barrier {};
	barrier.sType               = vk::StructureType::eImageMemoryBarrier;
	barrier.srcAccessMask       = vk::AccessFlagBits::eTransferRead | vk::AccessFlagBits::eTransferWrite;
	barrier.dstAccessMask       = vk::AccessFlagBits::eTransferWrite;
	barrier.oldLayout           = vk::ImageLayout::eUndefined;
	barrier.newLayout           = vk::ImageLayout::eTransferDstOptimal;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image               = staging->image;
	barrier.subresourceRange    = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
	command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eTransfer,
	                        vk::DependencyFlags {}, 0, nullptr, 0, nullptr, 1, &barrier);
	vk::ImageCopy copy {};
	copy.srcSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	copy.dstSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	copy.extent         = vk::Extent3D {extent.width, extent.height, 1};
	command.copyImage(source.backing.image, vk::ImageLayout::eTransferSrcOptimal, staging->image,
	                  vk::ImageLayout::eTransferDstOptimal, copy);
	barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
	barrier.dstAccessMask = vk::AccessFlagBits::eTransferRead;
	barrier.oldLayout     = vk::ImageLayout::eTransferDstOptimal;
	barrier.newLayout     = vk::ImageLayout::eTransferSrcOptimal;
	command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eTransfer,
	                        vk::DependencyFlags {}, 0, nullptr, 0, nullptr, 1, &barrier);
	Transit(command, vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite);
	vk::ImageBlit region {};
	region.srcSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	region.srcOffsets[1]  = vk::Offset3D {static_cast<int>(extent.width),
	                                      static_cast<int>(extent.height), 1};
	region.dstSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	region.dstOffsets[1]  = vk::Offset3D {static_cast<int>(image.extent.width),
	                                      static_cast<int>(image.extent.height), 1};
	command.blitImage(staging->image, vk::ImageLayout::eTransferSrcOptimal, image.image,
	                  vk::ImageLayout::eTransferDstOptimal, 1, &region, vk::Filter::eNearest);
}

void Presenter::Frame::Clear(CommandBuffer& command_buffer, const vk::ClearColorValue& color) {
	command_buffer.EndRendering();
	auto command = command_buffer.Handle();
	Transit(command, vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite);
	const vk::ImageSubresourceRange range {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
	command.clearColorImage(image.image, vk::ImageLayout::eTransferDstOptimal, &color, 1, &range);
}

// KYTY_FRAME_DUMP=<folder> writes the presented frame to <folder>/frame_<seconds>.bmp every
// KYTY_FRAME_DUMP_EVERY seconds (default 15), counted from the presenter's creation. The frame is
// read back from the GPU, so this works for runs nobody watches: with the monitor off, the window
// covered or the session locked, where window captures come back black.
class FrameDump final {
public:
	static std::unique_ptr<FrameDump> FromEnvironment(GraphicContext& graphics) {
		const char* folder = std::getenv("KYTY_FRAME_DUMP");
		if (folder == nullptr || *folder == '\0') {
			return nullptr;
		}
		const char* every    = std::getenv("KYTY_FRAME_DUMP_EVERY");
		const int   parsed   = every != nullptr ? std::atoi(every) : 0;
		const int   interval = parsed > 0 ? parsed : 15;
		std::error_code error;
		std::filesystem::create_directories(folder, error);
		LOGF("Frame dump: every %d s into %s\n", interval, folder);
		return std::make_unique<FrameDump>(graphics, folder, interval);
	}

	FrameDump(GraphicContext& graphics, std::string folder, int interval)
	    : m_graphics(graphics), m_folder(std::move(folder)), m_interval(interval),
	      m_start(std::chrono::steady_clock::now()) {}
	~FrameDump() {
		// Every dump waits for its submission, so nothing here is still in use by the GPU.
		if (m_image.image != nullptr) {
			m_graphics.DeleteImage(m_image);
		}
		if (m_buffer != VK_NULL_HANDLE) {
			vmaDestroyBuffer(m_graphics.allocator, m_buffer, m_buffer_allocation);
		}
	}
	KYTY_CLASS_NO_COPY(FrameDump);

	// True when this presentation should be dumped; then Record and, after the submission
	// finished, Write follow.
	bool Due() {
		const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
		                         std::chrono::steady_clock::now() - m_start)
		                         .count();
		if (elapsed < static_cast<int64_t>(m_next) * m_interval) {
			return false;
		}
		m_seconds = static_cast<uint32_t>(elapsed);
		m_next    = static_cast<uint32_t>(elapsed / m_interval) + 1u;
		return true;
	}

	// The source is in TRANSFER_SRC_OPTIMAL (RecordPresentCommands leaves it there). A blit
	// converts any presentable format to RGBA8.
	void Record(vk::CommandBuffer command, Presenter::Frame& source) {
		const vk::Extent2D extent {source.image.extent.width, source.image.extent.height};
		Configure(extent);
		vk::ImageMemoryBarrier to_transfer {};
		to_transfer.sType               = vk::StructureType::eImageMemoryBarrier;
		to_transfer.srcAccessMask       = vk::AccessFlagBits::eTransferRead;
		to_transfer.dstAccessMask       = vk::AccessFlagBits::eTransferWrite;
		to_transfer.oldLayout           = vk::ImageLayout::eUndefined;
		to_transfer.newLayout           = vk::ImageLayout::eTransferDstOptimal;
		to_transfer.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		to_transfer.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		to_transfer.image               = m_image.image;
		to_transfer.subresourceRange    = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
		command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                        vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags {}, 0,
		                        nullptr, 0, nullptr, 1, &to_transfer);
		vk::ImageBlit region {};
		region.srcSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
		region.srcOffsets[1]  = vk::Offset3D {static_cast<int>(extent.width),
                                             static_cast<int>(extent.height), 1};
		region.dstSubresource = region.srcSubresource;
		region.dstOffsets[1]  = region.srcOffsets[1];
		command.blitImage(source.image.image, vk::ImageLayout::eTransferSrcOptimal, m_image.image,
		                  vk::ImageLayout::eTransferDstOptimal, 1, &region, vk::Filter::eNearest);
		auto to_source          = to_transfer;
		to_source.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		to_source.dstAccessMask = vk::AccessFlagBits::eTransferRead;
		to_source.oldLayout     = vk::ImageLayout::eTransferDstOptimal;
		to_source.newLayout     = vk::ImageLayout::eTransferSrcOptimal;
		command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                        vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags {}, 0,
		                        nullptr, 0, nullptr, 1, &to_source);
		vk::BufferImageCopy copy {};
		copy.imageSubresource = region.srcSubresource;
		copy.imageExtent      = vk::Extent3D {extent.width, extent.height, 1};
		command.copyImageToBuffer(m_image.image, vk::ImageLayout::eTransferSrcOptimal,
		                          vk::Buffer(m_buffer), 1, &copy);
		vk::BufferMemoryBarrier to_host {};
		to_host.sType               = vk::StructureType::eBufferMemoryBarrier;
		to_host.srcAccessMask       = vk::AccessFlagBits::eTransferWrite;
		to_host.dstAccessMask       = vk::AccessFlagBits::eHostRead;
		to_host.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		to_host.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		to_host.buffer              = vk::Buffer(m_buffer);
		to_host.size                = VK_WHOLE_SIZE;
		command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                        vk::PipelineStageFlagBits::eHost, vk::DependencyFlags {}, 0, nullptr,
		                        1, &to_host, 0, nullptr);
	}

	void Write(uint64_t presented) {
		RequireVulkanSuccess(static_cast<vk::Result>(vmaInvalidateAllocation(
		                         m_graphics.allocator, m_buffer_allocation, 0, VK_WHOLE_SIZE)),
		                     "invalidate frame dump buffer");
		char name[32];
		std::snprintf(name, sizeof(name), "frame_%04u.bmp", m_seconds);
		const auto path = (std::filesystem::path(m_folder) / name).string();
		// RGB only: the frame's alpha is whatever the game left there.
		const auto*          rgba = static_cast<const uint8_t*>(m_mapped);
		std::vector<uint8_t> rgb(static_cast<size_t>(m_extent.width) * m_extent.height * 3u);
		for (size_t pixel = 0; pixel < rgb.size() / 3u; pixel++) {
			rgb[pixel * 3u + 0u] = rgba[pixel * 4u + 0u];
			rgb[pixel * 3u + 1u] = rgba[pixel * 4u + 1u];
			rgb[pixel * 3u + 2u] = rgba[pixel * 4u + 2u];
		}
		const bool ok = stbi_write_bmp(path.c_str(), static_cast<int>(m_extent.width),
		                               static_cast<int>(m_extent.height), 3, rgb.data()) != 0;
		LOGF("Frame dump: %s %s (%ux%u, presented frame %" PRIu64 ")\n",
		     ok ? "wrote" : "failed to write", path.c_str(), m_extent.width, m_extent.height,
		     presented);
	}

private:
	void Configure(vk::Extent2D extent) {
		if (m_image.image != nullptr && m_extent == extent) {
			return;
		}
		if (m_image.image != nullptr) {
			m_graphics.DeleteImage(m_image);
			vmaDestroyBuffer(m_graphics.allocator, m_buffer, m_buffer_allocation);
			m_buffer = VK_NULL_HANDLE;
		}
		m_extent = extent;
		vk::ImageCreateInfo create {};
		create.sType         = vk::StructureType::eImageCreateInfo;
		create.imageType     = vk::ImageType::e2D;
		create.extent        = vk::Extent3D {extent.width, extent.height, 1};
		create.mipLevels     = 1;
		create.arrayLayers   = 1;
		create.format        = vk::Format::eR8G8B8A8Unorm;
		create.tiling        = vk::ImageTiling::eOptimal;
		create.initialLayout = vk::ImageLayout::eUndefined;
		create.usage = vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst;
		create.sharingMode = vk::SharingMode::eExclusive;
		create.samples     = vk::SampleCountFlagBits::e1;
		if (!m_graphics.CreateImage(create, m_image)) {
			EXIT("failed to allocate the frame dump image, extent=%ux%u\n", extent.width,
			     extent.height);
		}
		vk::BufferCreateInfo buffer {};
		buffer.size  = static_cast<vk::DeviceSize>(extent.width) * extent.height * 4u;
		buffer.usage = vk::BufferUsageFlagBits::eTransferDst;
		VmaAllocationCreateInfo allocate {};
		allocate.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
		allocate.flags =
		    VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
		VmaAllocationInfo info {};
		const auto        raw = static_cast<VkBufferCreateInfo>(buffer);
		RequireVulkanSuccess(static_cast<vk::Result>(vmaCreateBuffer(m_graphics.allocator, &raw,
		                                                             &allocate, &m_buffer,
		                                                             &m_buffer_allocation, &info)),
		                     "allocate frame dump buffer");
		m_mapped = info.pMappedData;
	}

	GraphicContext&                       m_graphics;
	std::string                           m_folder;
	int                                   m_interval = 15;
	std::chrono::steady_clock::time_point m_start;
	uint32_t                              m_next    = 1;
	uint32_t                              m_seconds = 0;
	vk::Extent2D                          m_extent {};
	VulkanImage                           m_image;
	VkBuffer                              m_buffer            = VK_NULL_HANDLE;
	VmaAllocation                         m_buffer_allocation = nullptr;
	void*                                 m_mapped            = nullptr;
};

// KYTY_FRAME_PROBE=1: every presented frame is blitted down to 128x72 (linear) and copied to a
// host buffer (a ring of four, read once their present tick completed, never waited for);
// stderr gets the mean luma of each cell of a 16x9 grid per frame, two hex digits a cell
// ([probe] f=<presented frame> <144 cells>). Flicker of a region shows as cells that jump between
// frames while the camera stands still.
class FrameProbe final {
public:
	static constexpr uint32_t Width = 128, Height = 72, CellsX = 16, CellsY = 9, Slots = 4;

	static std::unique_ptr<FrameProbe> FromEnvironment(GraphicContext& graphics) {
		const char* value = std::getenv("KYTY_FRAME_PROBE");
		if (value == nullptr || value[0] != '1') {
			return nullptr;
		}
		LOGF("Frame probe: 16x9 luma grid of every presented frame on stderr\n");
		return std::make_unique<FrameProbe>(graphics);
	}

	explicit FrameProbe(GraphicContext& graphics): m_graphics(graphics) {
		vk::ImageCreateInfo create {};
		create.sType         = vk::StructureType::eImageCreateInfo;
		create.imageType     = vk::ImageType::e2D;
		create.extent        = vk::Extent3D {Width, Height, 1};
		create.mipLevels     = 1;
		create.arrayLayers   = 1;
		create.format        = vk::Format::eR8G8B8A8Unorm;
		create.tiling        = vk::ImageTiling::eOptimal;
		create.initialLayout = vk::ImageLayout::eUndefined;
		create.usage = vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst;
		create.sharingMode = vk::SharingMode::eExclusive;
		create.samples     = vk::SampleCountFlagBits::e1;
		if (!m_graphics.CreateImage(create, m_image)) {
			EXIT("failed to allocate the frame probe image\n");
		}
		for (auto& slot: m_slots) {
			vk::BufferCreateInfo buffer {};
			buffer.size  = static_cast<vk::DeviceSize>(Width) * Height * 4u;
			buffer.usage = vk::BufferUsageFlagBits::eTransferDst;
			VmaAllocationCreateInfo allocate {};
			allocate.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
			allocate.flags =
			    VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
			VmaAllocationInfo info {};
			const auto        raw = static_cast<VkBufferCreateInfo>(buffer);
			RequireVulkanSuccess(static_cast<vk::Result>(vmaCreateBuffer(
			                         m_graphics.allocator, &raw, &allocate, &slot.buffer,
			                         &slot.allocation, &info)),
			                     "allocate frame probe buffer");
			slot.mapped = info.pMappedData;
		}
	}
	~FrameProbe() {
		m_graphics.DeleteImage(m_image);
		for (auto& slot: m_slots) {
			vmaDestroyBuffer(m_graphics.allocator, slot.buffer, slot.allocation);
		}
	}
	KYTY_CLASS_NO_COPY(FrameProbe);

	// Prints the completed slots, then records this frame into a free one (none free: skipped).
	// Returns the slot recorded, or -1.
	int Record(CommandScheduler& scheduler, vk::CommandBuffer command, Presenter::Frame& source,
	           uint64_t presented) {
		Harvest(scheduler);
		int free = -1;
		for (uint32_t i = 0; i < Slots; i++) {
			if (!m_slots[i].busy) {
				free = static_cast<int>(i);
				break;
			}
		}
		if (free < 0) {
			return -1;
		}
		auto&                  slot = m_slots[static_cast<size_t>(free)];
		vk::ImageMemoryBarrier to_transfer {};
		to_transfer.sType               = vk::StructureType::eImageMemoryBarrier;
		to_transfer.srcAccessMask       = vk::AccessFlagBits::eTransferRead;
		to_transfer.dstAccessMask       = vk::AccessFlagBits::eTransferWrite;
		to_transfer.oldLayout           = vk::ImageLayout::eUndefined;
		to_transfer.newLayout           = vk::ImageLayout::eTransferDstOptimal;
		to_transfer.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		to_transfer.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		to_transfer.image               = m_image.image;
		to_transfer.subresourceRange    = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
		command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                        vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags {}, 0,
		                        nullptr, 0, nullptr, 1, &to_transfer);
		vk::ImageBlit region {};
		region.srcSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
		region.srcOffsets[1]  = vk::Offset3D {static_cast<int>(source.image.extent.width),
                                             static_cast<int>(source.image.extent.height), 1};
		region.dstSubresource = region.srcSubresource;
		region.dstOffsets[1]  = vk::Offset3D {static_cast<int>(Width), static_cast<int>(Height), 1};
		command.blitImage(source.image.image, vk::ImageLayout::eTransferSrcOptimal, m_image.image,
		                  vk::ImageLayout::eTransferDstOptimal, 1, &region, vk::Filter::eLinear);
		auto to_source          = to_transfer;
		to_source.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		to_source.dstAccessMask = vk::AccessFlagBits::eTransferRead;
		to_source.oldLayout     = vk::ImageLayout::eTransferDstOptimal;
		to_source.newLayout     = vk::ImageLayout::eTransferSrcOptimal;
		command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                        vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags {}, 0,
		                        nullptr, 0, nullptr, 1, &to_source);
		vk::BufferImageCopy copy {};
		copy.imageSubresource = region.srcSubresource;
		copy.imageExtent      = vk::Extent3D {Width, Height, 1};
		command.copyImageToBuffer(m_image.image, vk::ImageLayout::eTransferSrcOptimal,
		                          vk::Buffer(slot.buffer), 1, &copy);
		vk::BufferMemoryBarrier to_host {};
		to_host.sType               = vk::StructureType::eBufferMemoryBarrier;
		to_host.srcAccessMask       = vk::AccessFlagBits::eTransferWrite;
		to_host.dstAccessMask       = vk::AccessFlagBits::eHostRead;
		to_host.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		to_host.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		to_host.buffer              = vk::Buffer(slot.buffer);
		to_host.size                = VK_WHOLE_SIZE;
		command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                        vk::PipelineStageFlagBits::eHost, vk::DependencyFlags {}, 0, nullptr,
		                        1, &to_host, 0, nullptr);
		slot.busy      = true;
		slot.presented = presented;
		slot.guest_flip = source.guest_flip;
		slot.tick      = 0;
		return free;
	}
	void SetTick(int slot, uint64_t tick) {
		if (slot >= 0) {
			m_slots[static_cast<size_t>(slot)].tick = tick;
		}
	}

private:
	struct Slot {
		VkBuffer      buffer     = VK_NULL_HANDLE;
		VmaAllocation allocation = nullptr;
		void*         mapped     = nullptr;
		bool          busy       = false;
		uint64_t      tick       = 0;
		uint64_t      presented  = 0;
		uint64_t      guest_flip = 0;
	};

	void Harvest(CommandScheduler& scheduler) {
		for (auto& slot: m_slots) {
			if (!slot.busy || slot.tick == 0 || !scheduler.IsFree(slot.tick)) {
				continue;
			}
			(void)vmaInvalidateAllocation(m_graphics.allocator, slot.allocation, 0, VK_WHOLE_SIZE);
			const auto* rgba = static_cast<const uint8_t*>(slot.mapped);
			constexpr uint32_t cw = Width / CellsX, ch = Height / CellsY;
			std::string line = "[probe] f=" + std::to_string(slot.presented) + " ";
			if (slot.guest_flip != 0) {
				line = "[probe] f=" + std::to_string(slot.presented) +
				       " g=" + std::to_string(slot.guest_flip) + " ";
			}
			for (uint32_t cy = 0; cy < CellsY; cy++) {
				for (uint32_t cx = 0; cx < CellsX; cx++) {
					uint32_t sum = 0;
					for (uint32_t y = cy * ch; y < (cy + 1) * ch; y++) {
						for (uint32_t x = cx * cw; x < (cx + 1) * cw; x++) {
							const auto* p = rgba + (static_cast<size_t>(y) * Width + x) * 4u;
							sum += (p[0] * 54u + p[1] * 183u + p[2] * 19u) >> 8u;
						}
					}
					char cell[4];
					std::snprintf(cell, sizeof(cell), "%02x", sum / (cw * ch));
					line += cell;
				}
			}
			line += "\n";
			std::fputs(line.c_str(), stderr);
			slot.busy = false;
		}
	}

	GraphicContext&          m_graphics;
	VulkanImage              m_image;
	std::array<Slot, Slots>  m_slots {};
};

// KYTY_DETECTOR_GLITCH=1 (diagnostico, apagado por defecto): cada fotograma presentado se reduce a
// 320x180 (blit lineal en la GPU) y se copia a un bufer del host (anillo de 4, se lee cuando su
// present termino, nunca se espera). Un hilo aparte (no el de presentacion) juzga con GlitchCore el
// fotograma anterior (colores de reserva, planos anomalos, rayas, negro/blanco de un fotograma, NaN
// negro, parpadeo de ida y vuelta). Al detectar: linea [glitch] con tipo y rectangulo, las imagenes
// reducidas n-2, n-1, n en glitch/g-<flip>-<tipo>-{a,b,c}.bmp (170 KB cada una) y, si
// KYTY_CAJA_NEGRA=1 tambien esta, glitch/g-<flip>-<tipo>-caja.txt con los eventos de la caja negra
// de ese flip y los 3 anteriores (primero los que cruzan el rectangulo). Maximo KYTY_DETECTOR_GLITCH_MIN
// capturas por minuto (6 por defecto). Tambien se crea solo con KYTY_CAJA_NEGRA (sin juzgar nada)
// para que F10 guarde las ultimas 8 imagenes reducidas junto al volcado.
class GlitchProbe final {
public:
	static constexpr uint32_t Width = GlitchCore::Width, Height = GlitchCore::Height, Slots = 4,
	                          History = 8;

	static std::unique_ptr<GlitchProbe> FromEnvironment(GraphicContext& graphics) {
		const char* value  = std::getenv("KYTY_DETECTOR_GLITCH");
		const bool  detect = value != nullptr && value[0] == '1';
		if (!detect && !BlackBox::On()) {
			return nullptr;
		}
		uint32_t    per_minute = 6;
		const char* limit      = std::getenv("KYTY_DETECTOR_GLITCH_MIN");
		if (limit != nullptr && std::atoi(limit) > 0) per_minute = static_cast<uint32_t>(std::atoi(limit));
		if (detect) {
			std::error_code ec;
			std::filesystem::create_directories("glitch", ec);
			std::fprintf(stderr, "[glitch] detector activo: imagen reducida %ux%u, maximo %u capturas/min en glitch/%s\n",
			             Width, Height, per_minute, BlackBox::On() ? " (cruzado con la caja negra)" : "");
		}
		return std::make_unique<GlitchProbe>(graphics, detect, per_minute);
	}

	GlitchProbe(GraphicContext& graphics, bool detect, uint32_t per_minute)
	    : m_graphics(graphics), m_detect(detect), m_per_minute(per_minute),
	      m_start(std::chrono::steady_clock::now()) {
		vk::ImageCreateInfo create {};
		create.sType         = vk::StructureType::eImageCreateInfo;
		create.imageType     = vk::ImageType::e2D;
		create.extent        = vk::Extent3D {Width, Height, 1};
		create.mipLevels     = 1;
		create.arrayLayers   = 1;
		create.format        = vk::Format::eR8G8B8A8Unorm;
		create.tiling        = vk::ImageTiling::eOptimal;
		create.initialLayout = vk::ImageLayout::eUndefined;
		create.usage = vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst;
		create.sharingMode = vk::SharingMode::eExclusive;
		create.samples     = vk::SampleCountFlagBits::e1;
		if (!m_graphics.CreateImage(create, m_image)) {
			EXIT("failed to allocate the glitch probe image\n");
		}
		for (auto& slot: m_slots) {
			vk::BufferCreateInfo buffer {};
			buffer.size  = static_cast<vk::DeviceSize>(Width) * Height * 4u;
			buffer.usage = vk::BufferUsageFlagBits::eTransferDst;
			VmaAllocationCreateInfo allocate {};
			allocate.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
			allocate.flags =
			    VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
			VmaAllocationInfo info {};
			const auto        raw = static_cast<VkBufferCreateInfo>(buffer);
			RequireVulkanSuccess(static_cast<vk::Result>(vmaCreateBuffer(
			                         m_graphics.allocator, &raw, &allocate, &slot.buffer,
			                         &slot.allocation, &info)),
			                     "allocate glitch probe buffer");
			slot.mapped = info.pMappedData;
		}
		for (auto& h: m_history) h.rgba.resize(static_cast<size_t>(Width) * Height * 4u);
		for (uint32_t i = 0; i < 6; i++) m_free.emplace_back(static_cast<size_t>(Width) * Height * 4u);
		m_dumps_seen = BlackBox::DumpGeneration();
		m_worker     = std::thread([this] { Worker(); });
	}
	~GlitchProbe() {
		{
			std::lock_guard lock(m_mutex);
			m_stop = true;
		}
		m_cv.notify_one();
		if (m_worker.joinable()) m_worker.join();
		m_graphics.DeleteImage(m_image);
		for (auto& slot: m_slots) {
			vmaDestroyBuffer(m_graphics.allocator, slot.buffer, slot.allocation);
		}
		if (m_detect) {
			std::fprintf(stderr, "[glitch] final: %" PRIu64 " fotogramas juzgados, %" PRIu64
			             " con glitch, %" PRIu64 " capturas guardadas (%" PRIu64 " sobre el limite), %" PRIu64
			             " sin analizar (analisis atrasado)\n",
			             m_judged, m_found, m_saved, m_limited, m_dropped);
		}
	}
	KYTY_CLASS_NO_COPY(GlitchProbe);

	int Record(CommandScheduler& scheduler, vk::CommandBuffer command, Presenter::Frame& source,
	           uint64_t presented) {
		Harvest(scheduler);
		int free = -1;
		for (uint32_t i = 0; i < Slots; i++) {
			if (!m_slots[i].busy) {
				free = static_cast<int>(i);
				break;
			}
		}
		if (free < 0) {
			return -1;
		}
		auto&                  slot = m_slots[static_cast<size_t>(free)];
		vk::ImageMemoryBarrier to_transfer {};
		to_transfer.sType               = vk::StructureType::eImageMemoryBarrier;
		to_transfer.srcAccessMask       = vk::AccessFlagBits::eTransferRead;
		to_transfer.dstAccessMask       = vk::AccessFlagBits::eTransferWrite;
		to_transfer.oldLayout           = vk::ImageLayout::eUndefined;
		to_transfer.newLayout           = vk::ImageLayout::eTransferDstOptimal;
		to_transfer.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		to_transfer.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		to_transfer.image               = m_image.image;
		to_transfer.subresourceRange    = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
		command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                        vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags {}, 0,
		                        nullptr, 0, nullptr, 1, &to_transfer);
		vk::ImageBlit region {};
		region.srcSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
		region.srcOffsets[1]  = vk::Offset3D {static_cast<int>(source.image.extent.width),
                                             static_cast<int>(source.image.extent.height), 1};
		region.dstSubresource = region.srcSubresource;
		region.dstOffsets[1]  = vk::Offset3D {static_cast<int>(Width), static_cast<int>(Height), 1};
		command.blitImage(source.image.image, vk::ImageLayout::eTransferSrcOptimal, m_image.image,
		                  vk::ImageLayout::eTransferDstOptimal, 1, &region, vk::Filter::eLinear);
		auto to_source          = to_transfer;
		to_source.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		to_source.dstAccessMask = vk::AccessFlagBits::eTransferRead;
		to_source.oldLayout     = vk::ImageLayout::eTransferDstOptimal;
		to_source.newLayout     = vk::ImageLayout::eTransferSrcOptimal;
		command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                        vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags {}, 0,
		                        nullptr, 0, nullptr, 1, &to_source);
		vk::BufferImageCopy copy {};
		copy.imageSubresource = region.srcSubresource;
		copy.imageExtent      = vk::Extent3D {Width, Height, 1};
		command.copyImageToBuffer(m_image.image, vk::ImageLayout::eTransferSrcOptimal,
		                          vk::Buffer(slot.buffer), 1, &copy);
		vk::BufferMemoryBarrier to_host {};
		to_host.sType               = vk::StructureType::eBufferMemoryBarrier;
		to_host.srcAccessMask       = vk::AccessFlagBits::eTransferWrite;
		to_host.dstAccessMask       = vk::AccessFlagBits::eHostRead;
		to_host.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		to_host.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		to_host.buffer              = vk::Buffer(slot.buffer);
		to_host.size                = VK_WHOLE_SIZE;
		command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                        vk::PipelineStageFlagBits::eHost, vk::DependencyFlags {}, 0, nullptr,
		                        1, &to_host, 0, nullptr);
		slot.busy       = true;
		slot.presented  = presented;
		slot.guest_flip = source.guest_flip;
		slot.tick       = 0;
		return free;
	}
	void SetTick(int slot, uint64_t tick) {
		if (slot >= 0) {
			m_slots[static_cast<size_t>(slot)].tick = tick;
		}
	}

private:
	struct Slot {
		VkBuffer      buffer     = VK_NULL_HANDLE;
		VmaAllocation allocation = nullptr;
		void*         mapped     = nullptr;
		bool          busy       = false;
		uint64_t      tick       = 0;
		uint64_t      presented  = 0;
		uint64_t      guest_flip = 0;
	};
	struct Shot {
		std::vector<uint8_t>   rgba;
		GlitchCore::FrameStats stats;
		uint64_t               presented  = 0;
		uint64_t               guest_flip = 0;
	};

	// Los huecos terminados, en orden de presentacion: copia (230 KB) y a la cola del hilo de
	// analisis. El hilo de presentacion no mide ni escribe nada.
	void Harvest(CommandScheduler& scheduler) {
		for (;;) {
			Slot* next = nullptr;
			for (auto& slot: m_slots) {
				if (slot.busy && slot.tick != 0 && scheduler.IsFree(slot.tick) &&
				    (next == nullptr || slot.presented < next->presented)) {
					next = &slot;
				}
			}
			if (next == nullptr) break;
			(void)vmaInvalidateAllocation(m_graphics.allocator, next->allocation, 0, VK_WHOLE_SIZE);
			{
				std::lock_guard lock(m_mutex);
				if (m_free.empty()) {
					m_dropped++; // el analisis va atrasado: se salta (el siguiente no se compara con este)
				} else {
					auto buffer = std::move(m_free.back());
					m_free.pop_back();
					std::memcpy(buffer.data(), next->mapped, buffer.size());
					m_queue.push_back({std::move(buffer), next->presented, next->guest_flip});
				}
			}
			m_cv.notify_one();
			next->busy = false;
		}
	}

	void Worker() {
		for (;;) {
			Queued q;
			{
				std::unique_lock lock(m_mutex);
				m_cv.wait_for(lock, std::chrono::milliseconds(100), [&] { return m_stop || !m_queue.empty(); });
				if (m_stop && m_queue.empty()) return;
				if (m_queue.empty()) {
					lock.unlock();
					CheckDump();
					continue;
				}
				q = std::move(m_queue.front());
				m_queue.pop_front();
			}
			if (m_count > 0 && q.presented != m_history[(m_count - 1u) % History].presented + 1u) {
				m_run = 0; // hueco: n-2, n-1, n deben ser seguidos
			}
			Shot& shot = m_history[m_count % History];
			std::swap(shot.rgba, q.rgba);
			shot.presented   = q.presented;
			shot.guest_flip  = q.guest_flip;
			shot.stats.valid = false;
			if (m_detect) GlitchCore::Measure(shot.rgba.data(), shot.stats);
            static const Kyty::SceneProbe::Templates probe(std::getenv("KYTY_AUTO_PICK_REFS"));
            if (probe.ready && BlackBox::On()) {
                if (m_series_left) {
                    --m_series_left;
                    WriteBmp("caja-negra/periodico-" + std::to_string(m_start.time_since_epoch().count()) + "-" + std::to_string(m_series_start) +
                             "-f" + std::to_string(shot.guest_flip) + ".bmp", shot);
                }
                if (m_probe_dump != 0 && m_count >= m_probe_dump) {
                    BlackBox::RequestDump();
                    m_probe_dump = 0;
                }
                if (m_count >= m_probe_next) {
                    auto hit = probe.locate(shot.rgba.data());
                    if (hit.scene && m_probe_counts[hit.scene] >= 6) hit = {};
                    if (!hit.scene) hit = m_periodic.sample(shot.guest_flip);
                    if (hit.scene) {
                        auto& count = m_probe_counts[hit.scene];
                        const bool ui = hit.scene == 1 && count % 3 == 2;
                        const int x = ui ? 272 : hit.x, y = ui ? 60 : hit.y;
                        std::fprintf(stderr, "[auto-scene] %s flip=%llu referencia=%d,%d error=%d\n",
                            ui ? "X" : hit.scene == 1 ? "cara" : hit.scene == 2 ? "acantilado" : "periodico",
                            static_cast<unsigned long long>(shot.guest_flip), x, y, hit.error);
                        // No usar la sonda F9: su scissor de 1x1 altera el fotograma.
                        // La miniatura y el anillo de la caja negra son pasivos.
                        ++count;
                        m_probe_next = m_count + 10;
                        if (hit.scene == 3) {
                            m_series_left = 9;
                            m_series_start = shot.guest_flip;
                        } else {
                            m_probe_dump = m_count + 5;
                        }
                    }
                }
            }
			m_count++;
			m_run++;
			{
				std::lock_guard lock(m_mutex);
				m_free.push_back(std::move(q.rgba));
			}
			if (m_detect && m_run >= 3) Judge();
			CheckDump();
		}
	}

	void CheckDump() {
		const uint32_t dumps = BlackBox::DumpGeneration();
		if (dumps != m_dumps_seen) {
			m_dumps_seen = dumps;
			const std::string base = BlackBox::LastDumpBase();
			for (uint32_t k = 0; k < History && k < m_count; k++) {
				const Shot& s = m_history[(m_count - 1u - k) % History];
				WriteBmp(base + "-img" + std::to_string(k) + "-f" + std::to_string(s.guest_flip) + ".bmp", s);
			}
		}
	}

	void Judge() {
		const Shot& prev = m_history[(m_count - 3u) % History];
		const Shot& mid  = m_history[(m_count - 2u) % History];
		const Shot& next = m_history[(m_count - 1u) % History];
		m_judged++;
		const auto r = GlitchCore::Judge(prev.stats, mid.stats, next.stats);
		if (r.kinds == 0) return;
		m_found++;
		const auto now_min = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::minutes>(
		                                               std::chrono::steady_clock::now() - m_start)
		                                               .count());
		if (now_min != m_minute) {
			m_minute       = now_min;
			m_minute_saved = 0;
		}
		std::string kinds;
		for (uint32_t k = 1; k <= GlitchCore::KindFlicker; k <<= 1u) {
			if ((r.kinds & k) != 0) kinds += std::string(kinds.empty() ? "" : "+") + GlitchCore::KindName(k);
		}
		const auto     cw = static_cast<double>(GlitchCore::CellsX), ch = static_cast<double>(GlitchCore::CellsY);
		const double   fx0 = r.x0 / cw, fy0 = r.y0 / ch, fx1 = (r.x1 + 1u) / cw, fy1 = (r.y1 + 1u) / ch;
		if (m_minute_saved >= m_per_minute) {
			m_limited++;
			return;
		}
		m_minute_saved++;
		m_saved++;
		char base[96];
		std::snprintf(base, sizeof(base), "glitch/g-%06" PRIu64 "-%s", mid.guest_flip, kinds.c_str());
		uint32_t crossed = 0;
		if (BlackBox::On()) {
			const auto q = [](double v) { return static_cast<uint16_t>(std::clamp(v, 0.0, 1.0) * 65535.0); };
			crossed = BlackBox::DumpForGlitch((std::string(base) + "-caja.txt").c_str(),
			                                  mid.guest_flip > 3 ? mid.guest_flip - 3 : 0, mid.guest_flip,
			                                  q(fx0), q(fy0), q(fx1), q(fy1));
		}
		WriteBmp(std::string(base) + "-a-antes.bmp", prev);
		WriteBmp(std::string(base) + "-b-glitch.bmp", mid);
		WriteBmp(std::string(base) + "-c-despues.bmp", next);
		std::fprintf(stderr, "[glitch] flip=%" PRIu64 " presentado=%" PRIu64 " %s rect=%.2f,%.2f-%.2f,%.2f celdas=%u%s -> %s-*\n",
		             mid.guest_flip, mid.presented, kinds.c_str(), fx0, fy0, fx1, fy1, r.cells,
		             BlackBox::On() ? (" eventos-caja-negra=" + std::to_string(crossed)).c_str() : "", base);
	}

	static void WriteBmp(const std::string& path, const Shot& s) {
		std::vector<uint8_t> rgb(static_cast<size_t>(Width) * Height * 3u);
		for (size_t p = 0; p < static_cast<size_t>(Width) * Height; p++) {
			rgb[p * 3u + 0u] = s.rgba[p * 4u + 0u];
			rgb[p * 3u + 1u] = s.rgba[p * 4u + 1u];
			rgb[p * 3u + 2u] = s.rgba[p * 4u + 2u];
		}
		(void)stbi_write_bmp(path.c_str(), static_cast<int>(Width), static_cast<int>(Height), 3, rgb.data());
	}

	GraphicContext&                       m_graphics;
	bool                                  m_detect     = false;
	uint32_t                              m_per_minute = 6;
	std::chrono::steady_clock::time_point m_start;
	VulkanImage                           m_image;
	std::array<Slot, Slots>               m_slots {};
	std::array<Shot, History>             m_history {};
	uint64_t                              m_count = 0, m_judged = 0, m_found = 0, m_saved = 0, m_limited = 0;
	uint64_t                              m_minute = 0, m_minute_saved = 0;
	uint32_t                              m_dumps_seen = 0;
	uint64_t m_probe_next = 0, m_probe_dump = 0;
	std::array<unsigned,4> m_probe_counts {};
    Kyty::SceneProbe::Periodic m_periodic;
    unsigned m_series_left = 0;
    uint64_t m_series_start = 0;
	struct Queued {
		std::vector<uint8_t> rgba;
		uint64_t             presented  = 0;
		uint64_t             guest_flip = 0;
	};
	uint64_t                          m_run = 0, m_dropped = 0;
	std::mutex                        m_mutex;
	std::condition_variable           m_cv;
	std::deque<Queued>                m_queue;
	std::vector<std::vector<uint8_t>> m_free;
	bool                              m_stop = false;
	std::thread                       m_worker;
};

class Swapchain final {
public:
	enum class Status : uint8_t { Success, Recreate, SurfaceLost };

	explicit Swapchain(WindowContext& window): m_window(window) {}
	~Swapchain();
	KYTY_CLASS_NO_COPY(Swapchain);

	void                 Create();
	void                 Recreate(bool surface_lost = false);
	[[nodiscard]] bool   NeedsResize() const;
	[[nodiscard]] Status AcquireNextImage();
	[[nodiscard]] bool   PrepareSystemOverlay();
	void     RecordPresentCommands(CommandBuffer& command, Presenter::Frame* source,
	                               const Presenter::Layer& overlay, bool draw_system_overlay);
	uint64_t Submit(CommandScheduler& scheduler);
	[[nodiscard]] Status Present();

	[[nodiscard]] uint32_t ImageCount() const noexcept {
		return static_cast<uint32_t>(m_images.size());
	}
	[[nodiscard]] vk::Format Format() const noexcept { return m_format; }
	[[nodiscard]] bool       FrameGeneration() const noexcept { return m_frame_generation; }
	[[nodiscard]] vk::SwapchainKHR Handle() const noexcept { return m_handle; }
	// Where RecordPresentCommands put the game image.
	[[nodiscard]] vk::Rect2D GameRect() const noexcept { return m_game_rect; }
	// Frame generation's HUD-less colour for this present (swapchain size and format, SHADER_READ_ONLY_OPTIMAL), or none.
	[[nodiscard]] vk::Image     Hudless() const noexcept { return m_hudless_ready ? m_hudless.image : nullptr; }
	[[nodiscard]] vk::ImageView HudlessView() const noexcept { return m_hudless_ready ? m_hudless_view : nullptr; }

private:
	void Destroy();
	// Frame generation's swapchain takes images to present in SHADER_READ_ONLY_OPTIMAL.
	[[nodiscard]] vk::ImageLayout PresentLayout() const noexcept {
		return m_frame_generation ? vk::ImageLayout::eShaderReadOnlyOptimal : vk::ImageLayout::ePresentSrcKHR;
	}
	void DrawOverlay(vk::CommandBuffer command, const Presenter::Layer& layer);
	// Frame generation's HUD-less colour: the flip's pre-HUD copy, scaled and placed as the game image is.
	void RecordHudless(vk::CommandBuffer command, Presenter::Frame* source, const vk::ImageBlit& region,
	                   const vk::Rect2D& rect);

	WindowContext&   m_window;
	vk::SwapchainKHR m_handle = nullptr;
	vk::Format       m_format = vk::Format::eUndefined;
	bool             m_frame_generation = false;
	vk::Rect2D       m_game_rect {};
	VulkanImage      m_hudless;
	vk::ImageView    m_hudless_view  = nullptr;
	bool             m_hudless_ready = false;
	vk::Extent2D     m_extent {};
	// Drawable pixel size observed when this swapchain was created.
	vk::Extent2D                   m_window_extent {};
	std::vector<vk::Image>         m_images;
	std::vector<vk::ImageView>     m_image_views;
	std::vector<vk::Semaphore>     m_image_acquired;
	std::vector<vk::Semaphore>     m_render_complete;
	std::unique_ptr<SystemOverlay> m_system_overlay;
	vk::DescriptorSetLayout        m_overlay_descriptors = nullptr;
	vk::PipelineLayout             m_overlay_layout      = nullptr;
	vk::Pipeline                   m_overlay_pipeline    = nullptr;
	vk::Sampler                    m_overlay_sampler     = nullptr;
	uint32_t                       m_image_index         = static_cast<uint32_t>(-1);
	uint32_t                       m_frame_index         = 0;
};

struct Presenter::Impl {
	explicit Impl(WindowContext& owner)
	    : renderer(*owner.render_context), window(owner), swapchain(owner),
	      present_scheduler(renderer, owner.graphic_ctx), frames(owner, present_scheduler) {
		EXIT_IF(owner.render_context == nullptr);
		swapchain.Create();
		frames.Initialize(swapchain.ImageCount(), swapchain.Format());
		frame_dump  = FrameDump::FromEnvironment(owner.graphic_ctx);
		frame_probe = FrameProbe::FromEnvironment(owner.graphic_ctx);
		glitch_probe = GlitchProbe::FromEnvironment(owner.graphic_ctx); // KYTY_DETECTOR_GLITCH / KYTY_CAJA_NEGRA
	}

	void RecoverSwapchain(Swapchain::Status status) {
		LOGF("Recovering Vulkan swapchain%s\n",
		     status == Swapchain::Status::SurfaceLost ? " and surface" : "");
		swapchain.Recreate(status == Swapchain::Status::SurfaceLost);
		frames.SetFormat(swapchain.Format());
	}

	Image& ResolveSurface(const ImageInfo& info) {
		TextureCache::ImageDesc desc {};
		desc.info                  = info;
		desc.view_info.format      = info.pixel_format;
		desc.view_info.type        = vk::ImageViewType::e2D;
		desc.view_info.aspect      = vk::ImageAspectFlagBits::eColor;
		desc.view_info.base_level  = 0;
		desc.view_info.level_count = 1;
		desc.view_info.base_layer  = 0;
		desc.view_info.layer_count = 1;
		desc.view_info.usage       = vk::ImageUsageFlagBits::eTransferSrc;
		desc.type                  = TextureCache::BindingType::VideoOut;

		auto&      cache      = renderer.GetTextureCache();
		const auto image_id   = [&] {
			const CpuCost::Phase find_phase_("Flip::BuscaSuperficie");
			return cache.FindImage(desc);
		}();
		auto&      image      = cache.GetImage(image_id);
		image.usage.video_out = true;
		const CpuCost::Phase update_phase_("Flip::ActualizaSuperficie"); // CPU-written bytes uploaded / synced
		cache.UpdateImage(image_id);
		return image;
	}
	void Present(bool repeat = false);

	RenderContext&        renderer;
	WindowContext&        window;
	Swapchain             swapchain;
	CommandScheduler      present_scheduler;
	FramePool             frames;
	Common::Mutex         present_mutex;
	std::array<Layer, 2>  layers {};
	std::atomic<uint64_t> presented_overlay_revision {0};
	// Declared last: destroyed first, while the device is still alive.
	std::unique_ptr<FrameDump>  frame_dump;
	std::unique_ptr<FrameProbe> frame_probe;
	std::unique_ptr<GlitchProbe> glitch_probe;
};

void Swapchain::Create() {
	auto& graphics = m_window.graphic_ctx;
	EXIT_IF(graphics.device == nullptr);
	EXIT_IF(m_window.surface == nullptr);

	// Capture the size before querying surface capabilities. If the window changes
	// during creation, the next presentation will detect the newer size.
	{
		Common::LockGuard lock(m_window.mutex);
		m_window_extent = {graphics.screen_width, graphics.screen_height};
	}
	EXIT_IF(m_window_extent.width == 0);
	EXIT_IF(m_window_extent.height == 0);
	m_window.RefreshSurfaceCapabilities();
	const auto& surface = m_window.surface_capabilities;
	EXIT_NOT_IMPLEMENTED(surface.formats.empty());

	m_extent = surface.capabilities.currentExtent;
	if (m_extent.width == std::numeric_limits<uint32_t>::max()) {
		m_extent.width =
		    std::clamp(m_window_extent.width, surface.capabilities.minImageExtent.width,
		               surface.capabilities.maxImageExtent.width);
		m_extent.height =
		    std::clamp(m_window_extent.height, surface.capabilities.minImageExtent.height,
		               surface.capabilities.maxImageExtent.height);
	}
	uint32_t image_count = surface.capabilities.minImageCount + 1;
	if (surface.capabilities.maxImageCount != 0) {
		image_count = std::min(image_count, surface.capabilities.maxImageCount);
	}
	const auto transform =
	    surface.capabilities.supportedTransforms & vk::SurfaceTransformFlagBitsKHR::eIdentity
	        ? vk::SurfaceTransformFlagBitsKHR::eIdentity
	        : surface.capabilities.currentTransform;
	const auto composite =
	    surface.capabilities.supportedCompositeAlpha & vk::CompositeAlphaFlagBitsKHR::eOpaque
	        ? vk::CompositeAlphaFlagBitsKHR::eOpaque
	        : vk::CompositeAlphaFlagBitsKHR::eInherit;

	vk::SurfaceFormatKHR format {vk::Format::eR8G8B8A8Unorm, vk::ColorSpaceKHR::eSrgbNonlinear};
	if (surface.formats.size() != 1 || surface.formats.front().format != vk::Format::eUndefined) {
		const auto it = std::find_if(surface.formats.begin(), surface.formats.end(),
		                             [](const vk::SurfaceFormatKHR& candidate) {
			                             return candidate.format == vk::Format::eB8G8R8A8Unorm ||
			                                    candidate.format == vk::Format::eR8G8B8A8Unorm;
		                             });
		if (it == surface.formats.end()) {
			EXIT("no supported UNORM swapchain format\n");
		}
		format = *it;
	}
	m_format                      = format.format;
	const auto swapchain_features = graphics.GetFormatProperties(m_format).optimalTilingFeatures;
	if (!static_cast<bool>(swapchain_features & vk::FormatFeatureFlagBits::eBlitDst)) {
		EXIT("swapchain format cannot be a blit destination: format=%d\n",
		     static_cast<int>(m_format));
	}

	vk::SwapchainCreateInfoKHR create_info {};
	create_info.sType            = vk::StructureType::eSwapchainCreateInfoKHR;
	create_info.surface          = m_window.surface;
	create_info.minImageCount    = image_count;
	create_info.imageFormat      = format.format;
	create_info.imageColorSpace  = format.colorSpace;
	create_info.imageExtent      = m_extent;
	create_info.imageArrayLayers = 1;
	create_info.imageUsage =
	    vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferDst;
	create_info.imageSharingMode = vk::SharingMode::eExclusive;
	create_info.preTransform     = transform;
	create_info.compositeAlpha   = composite;
	switch (Config::GetPresentMode()) {
		case Config::PresentMode::Mailbox:
			create_info.presentMode = vk::PresentModeKHR::eMailbox;
			break;
		case Config::PresentMode::Immediate:
			create_info.presentMode = vk::PresentModeKHR::eImmediate;
			break;
		case Config::PresentMode::Fifo:
		default: create_info.presentMode = vk::PresentModeKHR::eFifo; break;
	}
	// AMD's Windows driver offers Mailbox but shows a black window with it (the frames render;
	// reported on an RX 7900 XT, Immediate and Fifo present fine). KYTY_AMD_MAILBOX=1 keeps it.
	if (create_info.presentMode == vk::PresentModeKHR::eMailbox &&
	    graphics.GetPhysicalDeviceProperties().vendorID == 0x1002u) {
		const char* keep = std::getenv("KYTY_AMD_MAILBOX");
		if (keep == nullptr || keep[0] != '1') {
			LOGF("AMD GPU: presenting with Fifo instead of Mailbox (KYTY_AMD_MAILBOX=1 keeps "
			     "Mailbox)\n");
			create_info.presentMode = vk::PresentModeKHR::eFifo;
		}
	}
	if (std::find(surface.present_modes.begin(), surface.present_modes.end(),
	              create_info.presentMode) == surface.present_modes.end()) {
		LOGF("warning: requested present mode is unavailable; falling back to Fifo\n");
		create_info.presentMode = vk::PresentModeKHR::eFifo;
	}
	create_info.clipped = VK_TRUE;
	// FSR 3.1 frame generation (KYTY_FSR3_FG=1 in Pro mode with FSR): FidelityFX's swapchain, which
	// presents a generated frame between each two real ones and paces them.
	m_frame_generation = Fsr3::FrameGen::Enabled(); // v0.5 FG: the F8 switch decides
	RequireVulkanSuccess(m_frame_generation ? Fsr3::FrameGen::CreateSwapchain(create_info, &m_handle)
	                                        : graphics.device.createSwapchainKHR(&create_info, nullptr, &m_handle),
	                     "vkCreateSwapchainKHR");
	EXIT_IF(m_handle == nullptr);

	m_images = EnumerateVulkan<vk::Image>(
	    "vkGetSwapchainImagesKHR", [&](uint32_t* count, vk::Image* images) {
		    return m_frame_generation ? Fsr3::FrameGen::GetSwapchainImages(m_handle, count, images)
		                              : graphics.device.getSwapchainImagesKHR(m_handle, count, images);
	    });
	EXIT_NOT_IMPLEMENTED(m_images.empty());

	m_image_views.resize(m_images.size());
	for (size_t i = 0; i < m_images.size(); i++) {
		vk::ImageViewCreateInfo view {};
		view.sType                           = vk::StructureType::eImageViewCreateInfo;
		view.image                           = m_images[i];
		view.viewType                        = vk::ImageViewType::e2D;
		view.format                          = m_format;
		view.components                      = {};
		view.subresourceRange.aspectMask     = vk::ImageAspectFlagBits::eColor;
		view.subresourceRange.baseArrayLayer = 0;
		view.subresourceRange.baseMipLevel   = 0;
		view.subresourceRange.layerCount     = 1;
		view.subresourceRange.levelCount     = 1;
		RequireVulkanSuccess(graphics.device.createImageView(&view, nullptr, &m_image_views[i]),
		                     "vkCreateImageView");
		EXIT_IF(m_image_views[i] == nullptr);
	}

	vk::SemaphoreCreateInfo semaphore_info {};
	semaphore_info.sType = vk::StructureType::eSemaphoreCreateInfo;
	m_image_acquired.resize(m_images.size());
	m_render_complete.resize(m_images.size());
	for (size_t i = 0; i < m_images.size(); i++) {
		RequireVulkanSuccess(
		    graphics.device.createSemaphore(&semaphore_info, nullptr, &m_image_acquired[i]),
		    "create swapchain image-acquired semaphore");
		RequireVulkanSuccess(
		    graphics.device.createSemaphore(&semaphore_info, nullptr, &m_render_complete[i]),
		    "create swapchain render-complete semaphore");
	}
	m_image_index = static_cast<uint32_t>(-1);
	m_frame_index = 0;
}

Swapchain::~Swapchain() {
	Destroy();
}

void Swapchain::Destroy() {
	if (m_handle == nullptr && m_image_acquired.empty() && m_render_complete.empty() &&
	    m_image_views.empty()) {
		return;
	}
	auto& graphics = m_window.graphic_ctx;

	{
		Common::LockGuard queue_lock(graphics.queue_mutex);
		RequireVulkanSuccess(graphics.queue.waitIdle(), "wait for swapchain queue");
	}
	if (m_system_overlay != nullptr) {
		m_system_overlay->ReleaseVulkan();
	}
	graphics.device.destroyPipeline(m_overlay_pipeline, nullptr);
	graphics.device.destroyPipelineLayout(m_overlay_layout, nullptr);
	graphics.device.destroyDescriptorSetLayout(m_overlay_descriptors, nullptr);
	graphics.device.destroySampler(m_overlay_sampler, nullptr);
	m_overlay_pipeline    = nullptr;
	m_overlay_layout      = nullptr;
	m_overlay_descriptors = nullptr;
	m_overlay_sampler     = nullptr;

	for (const auto semaphore: m_image_acquired) {
		if (semaphore != nullptr) {
			graphics.device.destroySemaphore(semaphore, nullptr);
		}
	}
	for (const auto semaphore: m_render_complete) {
		if (semaphore != nullptr) {
			graphics.device.destroySemaphore(semaphore, nullptr);
		}
	}
	for (const auto view: m_image_views) {
		if (view != nullptr) {
			graphics.device.destroyImageView(view, nullptr);
		}
	}
	if (m_hudless_view != nullptr) {
		graphics.device.destroyImageView(m_hudless_view, nullptr);
		m_hudless_view = nullptr;
	}
	if (m_hudless.image != nullptr) {
		graphics.DeleteImage(m_hudless);
		m_hudless.state = {};
	}
	m_hudless_ready = false;
	if (m_handle != nullptr && m_frame_generation) {
		Fsr3::FrameGen::DestroySwapchain(m_handle);
	} else if (m_handle != nullptr) {
		graphics.device.destroySwapchainKHR(m_handle, nullptr);
	}

	m_handle        = nullptr;
	m_format        = vk::Format::eUndefined;
	m_extent        = {};
	m_window_extent = {};
	m_image_index   = static_cast<uint32_t>(-1);
	m_frame_index   = 0;
	m_images.clear();
	m_image_views.clear();
	m_image_acquired.clear();
	m_render_complete.clear();
}

void Swapchain::Recreate(bool surface_lost) {
	Destroy();
	if (surface_lost) {
#if defined(__APPLE__)
		// Surface recreation goes through SDL_Vulkan_CreateSurface, which touches the
		// window's view/layer and must run on the main thread on macOS.
		EXIT_IF(!SDL_RunOnMainThread(
		    [](void* window) { static_cast<WindowContext*>(window)->RecreateSurface(); }, &m_window,
		    true));
#else
		m_window.RecreateSurface();
#endif
	}
	Create();
}

bool Swapchain::NeedsResize() const {
	Common::LockGuard lock(m_window.mutex);
	// v0.5 FG: F8 switched frame generation: the swapchain is made again (FidelityFX's or the plain one).
	return m_window_extent.width != m_window.graphic_ctx.screen_width ||
	       m_window_extent.height != m_window.graphic_ctx.screen_height ||
	       m_frame_generation != Fsr3::FrameGen::Enabled();
}

Swapchain::Status Swapchain::AcquireNextImage() {
	EXIT_IF(m_handle == nullptr || m_frame_index >= m_image_acquired.size());
	m_image_index     = static_cast<uint32_t>(-1);
	const auto result =
	    m_frame_generation
	        ? Fsr3::FrameGen::AcquireNextImage(m_handle, m_image_acquired[m_frame_index], &m_image_index)
	        : m_window.graphic_ctx.device.acquireNextImageKHR(m_handle, std::numeric_limits<uint64_t>::max(),
	                                                          m_image_acquired[m_frame_index], nullptr,
	                                                          &m_image_index);
	switch (result) {
		case vk::Result::eSuccess: break;
		case vk::Result::eSuboptimalKHR:
			LOGF("vkAcquireNextImageKHR returned vk::Result::eSuboptimalKHR\n");
			return Status::Recreate;
		case vk::Result::eErrorOutOfDateKHR:
			LOGF("vkAcquireNextImageKHR returned vk::Result::eErrorOutOfDateKHR\n");
			return Status::Recreate;
		case vk::Result::eErrorUnknown:
			LOGF("vkAcquireNextImageKHR returned vk::Result::eErrorUnknown\n");
			return Status::Recreate;
		case vk::Result::eErrorSurfaceLostKHR:
			LOGF("vkAcquireNextImageKHR returned vk::Result::eErrorSurfaceLostKHR\n");
			return Status::SurfaceLost;
		default: EXIT("vkAcquireNextImageKHR failed: %s\n", vk::to_string(result).c_str());
	}
	EXIT_IF(m_image_index >= m_images.size());
	return Status::Success;
}

bool Swapchain::PrepareSystemOverlay() {
	if (m_system_overlay == nullptr) {
		m_system_overlay = std::make_unique<SystemOverlay>(m_window.graphic_ctx);
	}
	return m_system_overlay->PrepareFrame(m_extent, m_format, ImageCount());
}

namespace {
// KYTY_KEEP_ASPECT=1: the guest frame keeps its aspect ratio on a window or screen of another one
// (16:9 on a 16:10 laptop panel: black bars above and below instead of a vertical stretch); the
// overlay layers use the same rectangle. Off: the frame fills the window, as before.
bool KeepAspect() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_KEEP_ASPECT");
		return value != nullptr && value[0] == '1';
	}();
	return enabled;
}
// The rectangle the frame fills on the swapchain image (the whole image unless KeepAspect).
vk::Rect2D PresentRect(vk::Extent2D target, uint32_t source_width, uint32_t source_height) {
	if (!KeepAspect() || source_width == 0 || source_height == 0 || target.width == 0 ||
	    target.height == 0) {
		return {{0, 0}, target};
	}
	const uint64_t scaled_w = uint64_t {target.height} * source_width / source_height;
	if (scaled_w <= target.width) {
		const auto w = static_cast<uint32_t>(scaled_w);
		return {{static_cast<int32_t>((target.width - w) / 2), 0}, {w, target.height}};
	}
	const auto h = static_cast<uint32_t>(uint64_t {target.width} * source_height / source_width);
	return {{0, static_cast<int32_t>((target.height - h) / 2)}, {target.width, h}};
}
thread_local vk::Rect2D t_present_rect {}; // set by RecordPresentCommands for DrawOverlay
} // namespace

void Swapchain::DrawOverlay(vk::CommandBuffer command, const Presenter::Layer& layer) {
	auto device = m_window.graphic_ctx.device;
	if (m_overlay_pipeline == nullptr) {
		vk::SamplerCreateInfo sampler {};
		sampler.magFilter    = vk::Filter::eLinear;
		sampler.minFilter    = vk::Filter::eLinear;
		sampler.addressModeU = vk::SamplerAddressMode::eClampToEdge;
		sampler.addressModeV = vk::SamplerAddressMode::eClampToEdge;
		sampler.addressModeW = vk::SamplerAddressMode::eClampToEdge;
		RequireVulkanSuccess(device.createSampler(&sampler, nullptr, &m_overlay_sampler),
		                     "create video-out overlay sampler");
		const vk::DescriptorSetLayoutBinding binding {0, vk::DescriptorType::eCombinedImageSampler,
		                                              1, vk::ShaderStageFlagBits::eFragment};
		vk::DescriptorSetLayoutCreateInfo    descriptors {};
		descriptors.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
		descriptors.bindingCount = 1;
		descriptors.pBindings    = &binding;
		RequireVulkanSuccess(
		    device.createDescriptorSetLayout(&descriptors, nullptr, &m_overlay_descriptors),
		    "create video-out overlay descriptor layout");
		const vk::PushConstantRange alpha {vk::ShaderStageFlagBits::eFragment, 0, sizeof(uint32_t)};
		vk::PipelineLayoutCreateInfo layout {};
		layout.setLayoutCount         = 1;
		layout.pSetLayouts            = &m_overlay_descriptors;
		layout.pushConstantRangeCount = 1;
		layout.pPushConstantRanges    = &alpha;
		RequireVulkanSuccess(device.createPipelineLayout(&layout, nullptr, &m_overlay_layout),
		                     "create video-out overlay pipeline layout");
		const auto vertex   = CompileSPV(GPU_BLIT_FS_TRIANGLE_SPV, device);
		const auto fragment = CompileSPV(GPU_VIDEO_OUT_OVERLAY_SPV, device);
		std::array<vk::PipelineShaderStageCreateInfo, 2> stages {};
		stages[0].stage  = vk::ShaderStageFlagBits::eVertex;
		stages[0].module = vertex;
		stages[0].pName  = "main";
		stages[1].stage  = vk::ShaderStageFlagBits::eFragment;
		stages[1].module = fragment;
		stages[1].pName  = "main";
		vk::PipelineVertexInputStateCreateInfo   vertex_input {};
		vk::PipelineInputAssemblyStateCreateInfo assembly {};
		assembly.topology = vk::PrimitiveTopology::eTriangleList;
		vk::PipelineViewportStateCreateInfo viewport {};
		viewport.viewportCount = 1;
		viewport.scissorCount  = 1;
		vk::PipelineRasterizationStateCreateInfo rasterization {};
		rasterization.lineWidth = 1.0f;
		vk::PipelineMultisampleStateCreateInfo multisample {};
		multisample.rasterizationSamples = vk::SampleCountFlagBits::e1;
		vk::PipelineColorBlendAttachmentState attachment {};
		attachment.blendEnable         = VK_TRUE;
		attachment.srcColorBlendFactor = vk::BlendFactor::eOne;
		attachment.dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha;
		attachment.srcAlphaBlendFactor = vk::BlendFactor::eOne;
		attachment.dstAlphaBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha;
		attachment.colorWriteMask = vk::ColorComponentFlagBits::eR |
		                            vk::ColorComponentFlagBits::eG |
		                            vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;
		vk::PipelineColorBlendStateCreateInfo blend {};
		blend.attachmentCount = 1;
		blend.pAttachments    = &attachment;
		const std::array dynamic_states {vk::DynamicState::eViewport, vk::DynamicState::eScissor};
		vk::PipelineDynamicStateCreateInfo dynamic {};
		dynamic.dynamicStateCount = static_cast<uint32_t>(dynamic_states.size());
		dynamic.pDynamicStates    = dynamic_states.data();
		vk::PipelineRenderingCreateInfo rendering {};
		rendering.colorAttachmentCount    = 1;
		rendering.pColorAttachmentFormats = &m_format;
		vk::GraphicsPipelineCreateInfo create {};
		create.pNext               = &rendering;
		create.stageCount          = static_cast<uint32_t>(stages.size());
		create.pStages             = stages.data();
		create.pVertexInputState   = &vertex_input;
		create.pInputAssemblyState = &assembly;
		create.pViewportState      = &viewport;
		create.pRasterizationState = &rasterization;
		create.pMultisampleState   = &multisample;
		create.pColorBlendState    = &blend;
		create.pDynamicState       = &dynamic;
		create.layout              = m_overlay_layout;
		RequireVulkanSuccess(
		    device.createGraphicsPipelines(nullptr, 1, &create, nullptr, &m_overlay_pipeline),
		    "create video-out overlay pipeline");
		device.destroyShaderModule(fragment, nullptr);
		device.destroyShaderModule(vertex, nullptr);
	}
	auto& frame = *layer.frame;
	if (frame.view == nullptr) {
		vk::ImageViewCreateInfo view {};
		view.image            = frame.image.image;
		view.viewType         = vk::ImageViewType::e2D;
		view.format           = frame.image.format;
		view.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
		RequireVulkanSuccess(device.createImageView(&view, nullptr, &frame.view),
		                     "create video-out overlay image view");
	}
	const vk::DescriptorImageInfo image {m_overlay_sampler, frame.view,
	                                     vk::ImageLayout::eShaderReadOnlyOptimal};
	vk::WriteDescriptorSet        write {};
	write.dstBinding      = 0;
	write.descriptorCount = 1;
	write.descriptorType  = vk::DescriptorType::eCombinedImageSampler;
	write.pImageInfo      = &image;
	command.pushDescriptorSetKHR(vk::PipelineBindPoint::eGraphics, m_overlay_layout, 0, 1, &write);
	const uint32_t premultiplied = layer.premultiplied_alpha;
	command.pushConstants(m_overlay_layout, vk::ShaderStageFlagBits::eFragment, 0,
	                      sizeof(premultiplied), &premultiplied);
	command.bindPipeline(vk::PipelineBindPoint::eGraphics, m_overlay_pipeline);
	vk::RenderingAttachmentInfo attachment {};
	attachment.imageView   = m_image_views[m_image_index];
	attachment.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
	attachment.loadOp      = vk::AttachmentLoadOp::eLoad;
	attachment.storeOp     = vk::AttachmentStoreOp::eStore;
	vk::RenderingInfo rendering {};
	rendering.renderArea.extent    = m_extent;
	rendering.layerCount           = 1;
	rendering.colorAttachmentCount = 1;
	rendering.pColorAttachments    = &attachment;
	command.beginRendering(&rendering);
	// The same rectangle as the frame (KYTY_KEEP_ASPECT), the whole image otherwise.
	const auto rect = t_present_rect.extent.width != 0 ? t_present_rect : vk::Rect2D {{0, 0}, m_extent};
	const vk::Viewport viewport {static_cast<float>(rect.offset.x),
	                             static_cast<float>(rect.offset.y),
	                             static_cast<float>(rect.extent.width),
	                             static_cast<float>(rect.extent.height), 0.0f, 1.0f};
	const vk::Rect2D scissor = rect;
	command.setViewport(0, 1, &viewport);
	command.setScissor(0, 1, &scissor);
	command.draw(3, 1, 0, 0);
	command.endRendering();
}


void Swapchain::RecordHudless(vk::CommandBuffer vk_command, Presenter::Frame* source, const vk::ImageBlit& region,
                              const vk::Rect2D& rect) {
	// Same source rectangle as the frame (the Wolverine crop); a minimised window (0x0) goes without.
	m_hudless_ready = (m_frame_generation || Libs::Graphics::Dlssg::Active()) && source->has_hudless &&
	                  m_extent.width != 0 && m_extent.height != 0 &&
	                  source->hudless.extent.width == source->image.extent.width &&
	                  source->hudless.extent.height == source->image.extent.height;
	if (!m_hudless_ready) {
		return;
	}
	auto& graphics = m_window.graphic_ctx;
	if (m_hudless.image == nullptr || m_hudless.extent.width != m_extent.width ||
	    m_hudless.extent.height != m_extent.height || m_hudless.format != m_format) {
		// Only after the swapchain was made (Destroy frees it, and extent and format change only with a new swapchain).
		if (m_hudless_view != nullptr) {
			graphics.device.destroyImageView(m_hudless_view, nullptr);
			m_hudless_view = nullptr;
		}
		WolverineHudless::Ensure(graphics, m_hudless, m_extent, m_format,
		                         vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled);
		vk::ImageViewCreateInfo view {};
		view.sType            = vk::StructureType::eImageViewCreateInfo;
		view.image            = m_hudless.image;
		view.viewType         = vk::ImageViewType::e2D;
		view.format           = m_format;
		view.subresourceRange = vk::ImageSubresourceRange {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
		if (graphics.device.createImageView(&view, nullptr, &m_hudless_view) != vk::Result::eSuccess) {
			m_hudless_view = nullptr;
		}
	}
	WolverineHudless::Transit(vk_command, source->hudless, vk::ImageLayout::eTransferSrcOptimal,
	                          vk::AccessFlagBits2::eTransferRead);
	WolverineHudless::Transit(vk_command, m_hudless, vk::ImageLayout::eTransferDstOptimal,
	                          vk::AccessFlagBits2::eTransferWrite);
	if (rect.extent != m_extent) {
		const vk::ClearColorValue       black {};
		const vk::ImageSubresourceRange range {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
		vk_command.clearColorImage(m_hudless.image, vk::ImageLayout::eTransferDstOptimal, &black, 1, &range);
		WolverineHudless::Transit(vk_command, m_hudless, vk::ImageLayout::eTransferDstOptimal,
		                          vk::AccessFlagBits2::eTransferWrite);
	}
	vk_command.blitImage(source->hudless.image, vk::ImageLayout::eTransferSrcOptimal, m_hudless.image,
	                     vk::ImageLayout::eTransferDstOptimal, 1, &region, vk::Filter::eLinear);
	WolverineHudless::Transit(vk_command, m_hudless, vk::ImageLayout::eShaderReadOnlyOptimal,
	                          vk::AccessFlagBits2::eShaderRead);
}

void Swapchain::RecordPresentCommands(CommandBuffer& command, Presenter::Frame* source,
                                      const Presenter::Layer& overlay, bool draw_system_overlay) {
	EXIT_IF(m_image_index >= m_images.size());
	auto       vk_command      = command.Handle();
	const bool draw_overlay    = overlay.frame != nullptr;
	const bool draw_attachment = draw_overlay || draw_system_overlay;
	if (source != nullptr) {
		source->Transit(vk_command, vk::ImageLayout::eTransferSrcOptimal,
		                vk::AccessFlagBits2::eTransferRead);
	}
	if (draw_overlay) {
		overlay.frame->Transit(vk_command, vk::ImageLayout::eShaderReadOnlyOptimal,
		                       vk::AccessFlagBits2::eShaderRead);
	}

	vk::ImageMemoryBarrier to_transfer {};
	to_transfer.sType                           = vk::StructureType::eImageMemoryBarrier;
	to_transfer.dstAccessMask                   = vk::AccessFlagBits::eTransferWrite;
	to_transfer.oldLayout                       = vk::ImageLayout::eUndefined;
	to_transfer.newLayout                       = vk::ImageLayout::eTransferDstOptimal;
	to_transfer.srcQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
	to_transfer.dstQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
	to_transfer.image                           = m_images[m_image_index];
	to_transfer.subresourceRange.aspectMask     = vk::ImageAspectFlagBits::eColor;
	to_transfer.subresourceRange.baseMipLevel   = 0;
	to_transfer.subresourceRange.levelCount     = 1;
	to_transfer.subresourceRange.baseArrayLayer = 0;
	to_transfer.subresourceRange.layerCount     = 1;
	// Match the acquire wait stage so the layout transition cannot precede acquisition.
	vk_command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
	                           vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags {}, 0,
	                           nullptr, 0, nullptr, 1, &to_transfer);

	// Wolverine: the game composes into the top-left WxH of its 4K display buffers (videoOut WolvContentCrop).
	uint32_t src_w = source != nullptr ? source->image.extent.width : 0;
	uint32_t src_h = source != nullptr ? source->image.extent.height : 0;
	if (const uint32_t crop = Libs::VideoOut::WolvContentCrop();
	    crop != 0 && src_w == 3840 && src_h == 2160) {
		src_w = crop >> 16u;
		src_h = crop & 0xffffu;
	}
	t_present_rect = source != nullptr ? PresentRect(m_extent, src_w, src_h)
	                                   : vk::Rect2D {{0, 0}, m_extent};
	const auto& rect = t_present_rect;
	m_game_rect      = rect;
	if (source != nullptr && (rect.extent.width != m_extent.width ||
	                          rect.extent.height != m_extent.height)) {
		// Black bars: clear the whole image, then blit into the rectangle.
		const vk::ClearColorValue black {};
		vk_command.clearColorImage(m_images[m_image_index], vk::ImageLayout::eTransferDstOptimal,
		                           &black, 1, &to_transfer.subresourceRange);
		vk::ImageMemoryBarrier cleared = to_transfer;
		cleared.srcAccessMask          = vk::AccessFlagBits::eTransferWrite;
		cleared.dstAccessMask          = vk::AccessFlagBits::eTransferWrite;
		cleared.oldLayout              = vk::ImageLayout::eTransferDstOptimal;
		cleared.newLayout              = vk::ImageLayout::eTransferDstOptimal;
		vk_command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                           vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags {}, 0,
		                           nullptr, 0, nullptr, 1, &cleared);
	}
	if (source != nullptr) {
		vk::ImageBlit region {};
		region.srcSubresource.aspectMask     = vk::ImageAspectFlagBits::eColor;
		region.srcSubresource.mipLevel       = 0;
		region.srcSubresource.baseArrayLayer = 0;
		region.srcSubresource.layerCount     = 1;
		region.srcOffsets[1].x               = static_cast<int>(src_w);
		region.srcOffsets[1].y               = static_cast<int>(src_h);
		region.srcOffsets[1].z               = 1;
		region.dstSubresource.aspectMask     = vk::ImageAspectFlagBits::eColor;
		region.dstSubresource.mipLevel       = 0;
		region.dstSubresource.baseArrayLayer = 0;
		region.dstSubresource.layerCount     = 1;
		region.dstOffsets[0].x               = rect.offset.x;
		region.dstOffsets[0].y               = rect.offset.y;
		region.dstOffsets[1].x               = rect.offset.x + static_cast<int>(rect.extent.width);
		region.dstOffsets[1].y               = rect.offset.y + static_cast<int>(rect.extent.height);
		region.dstOffsets[1].z               = 1;
		vk_command.blitImage(source->image.image, vk::ImageLayout::eTransferSrcOptimal,
		                     m_images[m_image_index], vk::ImageLayout::eTransferDstOptimal, 1,
		                     &region, vk::Filter::eLinear);
		RecordHudless(vk_command, source, region, rect);
	} else {
		m_hudless_ready = false;
		const vk::ClearColorValue black {};
		vk_command.clearColorImage(m_images[m_image_index], vk::ImageLayout::eTransferDstOptimal,
		                           &black, 1, &to_transfer.subresourceRange);
	}

	vk::ImageMemoryBarrier to_present {};
	to_present.sType               = vk::StructureType::eImageMemoryBarrier;
	to_present.srcAccessMask       = vk::AccessFlagBits::eTransferWrite;
	to_present.dstAccessMask       = draw_attachment ? vk::AccessFlagBits::eColorAttachmentRead |
	                                                       vk::AccessFlagBits::eColorAttachmentWrite
	                                                 : vk::AccessFlagBits::eMemoryRead;
	to_present.oldLayout           = vk::ImageLayout::eTransferDstOptimal;
	to_present.newLayout           = draw_attachment ? vk::ImageLayout::eColorAttachmentOptimal
	                                                 : PresentLayout();
	to_present.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	to_present.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	to_present.image               = m_images[m_image_index];
	to_present.subresourceRange.aspectMask     = vk::ImageAspectFlagBits::eColor;
	to_present.subresourceRange.baseMipLevel   = 0;
	to_present.subresourceRange.levelCount     = 1;
	to_present.subresourceRange.baseArrayLayer = 0;
	to_present.subresourceRange.layerCount     = 1;
	vk_command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
	                           draw_attachment ? vk::PipelineStageFlagBits::eColorAttachmentOutput
	                                           : vk::PipelineStageFlagBits::eAllCommands,
	                           vk::DependencyFlagBits::eByRegion, 0, nullptr, 0, nullptr, 1,
	                           &to_present);
	if (draw_attachment) {
		if (draw_overlay) {
			DrawOverlay(vk_command, overlay);
			if (draw_system_overlay) {
				to_present.srcAccessMask = vk::AccessFlagBits::eColorAttachmentWrite;
				to_present.oldLayout     = vk::ImageLayout::eColorAttachmentOptimal;
				vk_command.pipelineBarrier(vk::PipelineStageFlagBits::eColorAttachmentOutput,
				                           vk::PipelineStageFlagBits::eColorAttachmentOutput,
				                           vk::DependencyFlagBits::eByRegion, 0, nullptr, 0,
				                           nullptr, 1, &to_present);
			}
		}
		if (draw_system_overlay) {
			m_system_overlay->Record(vk_command, m_image_views[m_image_index]);
		}
		to_present.srcAccessMask = vk::AccessFlagBits::eColorAttachmentWrite;
		to_present.dstAccessMask = vk::AccessFlagBits::eMemoryRead;
		to_present.oldLayout     = vk::ImageLayout::eColorAttachmentOptimal;
		to_present.newLayout     = PresentLayout();
		vk_command.pipelineBarrier(vk::PipelineStageFlagBits::eColorAttachmentOutput,
		                           vk::PipelineStageFlagBits::eAllCommands,
		                           vk::DependencyFlagBits::eByRegion, 0, nullptr, 0, nullptr, 1,
		                           &to_present);
	}
}

uint64_t Swapchain::Submit(CommandScheduler& scheduler) {
	EXIT_IF(m_frame_index >= m_image_acquired.size() || m_image_index >= m_render_complete.size());
	SubmitInfo submit;
	submit.AddWait(m_image_acquired[m_frame_index], 1, vk::PipelineStageFlagBits::eTransfer);
	submit.AddSignal(m_render_complete[m_image_index]);
	return scheduler.Submit(submit);
}

Swapchain::Status Swapchain::Present() {
	EXIT_IF(m_image_index >= m_render_complete.size());
	const auto         ready = m_render_complete[m_image_index];
	vk::PresentInfoKHR present {};
	present.sType              = vk::StructureType::ePresentInfoKHR;
	present.swapchainCount     = 1;
	present.pSwapchains        = &m_handle;
	present.pImageIndices      = &m_image_index;
	present.pWaitSemaphores    = &ready;
	present.waitSemaphoreCount = 1;

	vk::Result result;
	if (m_frame_generation) {
		// Not under queue_mutex: the swapchain's submissions to the queue take it themselves.
		result = Fsr3::FrameGen::Present(m_window.graphic_ctx.queue, present);
	} else {
		// DLSS-G (KYTY_FRAMEGEN_BACKEND=dlssg): Streamline's present hook generates frames from the tags set here.
		Libs::Graphics::Dlssg::BeforePresent(m_extent, m_format, static_cast<uint32_t>(m_images.size()), m_game_rect,
		                                     Hudless(), HudlessView());
		{
			Common::LockGuard lock(m_window.graphic_ctx.queue_mutex);
			result = m_window.graphic_ctx.queue.presentKHR(&present);
		}
		Libs::Graphics::Dlssg::AfterPresent();
	}
	switch (result) {
		case vk::Result::eSuccess: break;
		case vk::Result::eSuboptimalKHR:
			LOGF("vkQueuePresentKHR returned vk::Result::eSuboptimalKHR\n");
			return Status::Recreate;
		case vk::Result::eErrorOutOfDateKHR:
			LOGF("vkQueuePresentKHR returned vk::Result::eErrorOutOfDateKHR\n");
			return Status::Recreate;
		case vk::Result::eErrorSurfaceLostKHR:
			LOGF("vkQueuePresentKHR returned vk::Result::eErrorSurfaceLostKHR\n");
			return Status::SurfaceLost;
		default: EXIT("vkQueuePresentKHR failed: %s\n", vk::to_string(result).c_str());
	}
	m_frame_index = (m_frame_index + 1u) % static_cast<uint32_t>(m_images.size());
	return Status::Success;
}

// KYTY_PRESENT_RT: an integer target is shown through a UNORM format of the same texel size
// (its bits as colour), copied into a staging image first: integer formats cannot be blitted.
static vk::Format PresentRtAlias(vk::Format format) {
	switch (format) {
		case vk::Format::eR8Uint:
		case vk::Format::eR8Sint: return vk::Format::eR8Unorm;
		case vk::Format::eR8G8Uint:
		case vk::Format::eR8G8Sint:
		case vk::Format::eR16Uint:
		case vk::Format::eR16Sint: return vk::Format::eR8G8Unorm;
		case vk::Format::eR8G8B8A8Uint:
		case vk::Format::eR8G8B8A8Sint:
		case vk::Format::eR16G16Uint:
		case vk::Format::eR16G16Sint:
		case vk::Format::eR32Uint:
		case vk::Format::eR32Sint:
		case vk::Format::eA2B10G10R10UintPack32: return vk::Format::eR8G8B8A8Unorm;
		case vk::Format::eR16G16B16A16Uint:
		case vk::Format::eR16G16B16A16Sint:
		case vk::Format::eR32G32Uint:
		case vk::Format::eR32G32Sint: return vk::Format::eR16G16B16A16Unorm;
		default: return vk::Format::eUndefined;
	}
}

static bool PresentRtBlittable(vk::Format format) {
	const auto name = vk::to_string(format);
	return name.find("int") == std::string::npos && name.find("Int") == std::string::npos &&
	       name.find("D16") == std::string::npos && name.find("D32") == std::string::npos &&
	       name.find("S8") == std::string::npos && format != vk::Format::eUndefined;
}

Presenter::Presenter(WindowContext& window): m_impl(std::make_unique<Impl>(window)) {}

Presenter::~Presenter() = default;

Presenter::Frame& Presenter::PrepareFrame(CommandBuffer& buffer, const ImageInfo& info) {
	KYTY_PROFILER_FUNCTION();
	EXIT_IF(buffer.IsInvalid());
	auto frame_format = info.pixel_format;
	switch (frame_format) {
		case vk::Format::eR8G8B8A8Srgb: frame_format = vk::Format::eR8G8B8A8Unorm; break;
		case vk::Format::eB8G8R8A8Srgb: frame_format = vk::Format::eB8G8R8A8Unorm; break;
		default: break;
	}
	auto* frame = m_impl->frames.Acquire({info.extent.width, info.extent.height}, frame_format);
	std::optional<CpuCost::Phase> lock_phase_;
	lock_phase_.emplace("Flip::BloqueoRender");
	Common::LockGuard render_lock(m_impl->renderer.GetMutex());
	lock_phase_.reset();
	const CpuCost::Phase copy_phase_("Flip::CopiaFrame");
	auto&             image = m_impl->ResolveSurface(info);
	if (image.backing.format == vk::Format::eUndefined) {
		EXIT("unsupported presentation source, image=%p\n", static_cast<const void*>(&image));
	}
	frame->Configure(m_impl->window.graphic_ctx,
	                 {image.backing.extent.width, image.backing.extent.height}, frame_format);
	frame->guest_flip = Libs::Graphics::Sync::GuestFlipCount();
	// Frame generation in normal mode: this frame's stand-in inputs, recorded with its copy. FidelityFX
	// records through its own driver pointers, so the barrier merge is told around it.
	if (Fsr3::FrameGen::Enabled() && Fsr3::FrameGen::OpticalFlowOnly()) {
		const CpuCost::Phase fg_phase_("Flip::FrameGenEntradas");
		buffer.EndRendering();
		const auto command = buffer.Handle();
		NoteUnhookedCommands(command);
		Fsr3::FrameGen::PrepareBlank(command);
		NoteUnhookedCommands(command);
	}
	frame->fg_frame    = Fsr3::FrameGen::LatestFrame();
	frame->has_hudless = false;
	if (PresentRt::Get().enabled) {
		auto&      cache = m_impl->renderer.GetTextureCache();
		const auto id    = PresentRt::Chosen();
		auto*      other = id ? cache.TryGetImage(id) : nullptr;
		if (other != nullptr && other->backing.image != nullptr && other->backing.samples == 1) {
			const auto alias = PresentRtAlias(other->backing.format);
			if (alias != vk::Format::eUndefined) {
				frame->BlitAliasFrom(buffer, *other, alias, m_impl->window.graphic_ctx);
				return *frame;
			}
			if (PresentRtBlittable(other->backing.format)) {
				frame->BlitFrom(buffer, *other);
				return *frame;
			}
		}
	}
	{
		const CpuCost::Phase rec_phase_("Flip::GrabaCopia");
		frame->CopyFrom(buffer, image);
	}
	const CpuCost::Phase hudless_phase_("Flip::Hudless");
	// TakeFor may replace frame->hudless at once: Acquire waited for this frame's last present, the only reader.
	frame->has_hudless = WolverineHudless::Wanted() &&
	                     WolverineHudless::TakeFor(buffer.Handle(), m_impl->window.graphic_ctx, image.info.data.address,
	                                               frame_format, frame->hudless, frame->image);
	return *frame;
}

Presenter::Frame& Presenter::PrepareBlankFrame(uint32_t width, uint32_t height, bool opaque,
                                               CommandBuffer* producer) {
	KYTY_PROFILER_FUNCTION();
	auto              format = m_impl->frames.GetFormat();
	auto*             frame  = m_impl->frames.Acquire({width, height}, format);
	frame->fg_frame         = 0;
	frame->has_hudless      = false;
	Common::LockGuard render_lock(m_impl->renderer.GetMutex());
	frame->Configure(m_impl->window.graphic_ctx, {width, height}, format);
	vk::ClearColorValue clear {};
	clear.float32[3] = opaque ? 1.0f : 0.0f;
	if (producer != nullptr) {
		EXIT_IF(producer->IsInvalid());
		frame->Clear(*producer, clear);
	} else {
		auto& command = m_impl->present_scheduler.BeginCommand();
		frame->Clear(command, clear);
		frame->present_tick = m_impl->present_scheduler.Submit();
	}
	return *frame;
}

bool Presenter::PresentLastFrame() {
	Common::LockGuard lock(m_impl->present_mutex);
	if (m_impl->layers[0].frame == nullptr && m_impl->layers[1].frame == nullptr) {
		return false;
	}
	m_impl->Present(true);
	return true;
}

bool Presenter::IsGuestPaused() const noexcept {
	return m_impl->window.loop.paused.load(std::memory_order_acquire);
}

bool Presenter::NeedsSystemOverlayRefresh() const noexcept {
	const auto visual = GetSystemOverlayVisualState();
	return (visual.active && visual.animating) ||
	       visual.revision != m_impl->presented_overlay_revision.load(std::memory_order_acquire);
}

RenderContext& Presenter::Renderer() const noexcept {
	return m_impl->renderer;
}

void Presenter::Present(Frame& frame) {
	const Layer layer {&frame, 0, false};
	Present(std::span(&layer, 1));
}


// KYTY_FPSLOG=<file>: writes one line per presented frame (unix time in microseconds) so an
// external script can compute average fps and 1% lows. Unset = no file, no cost beyond one check.
static void KytyFpsLogFrame() {
	static FILE* f = [] {
		const char* path = std::getenv("KYTY_FPSLOG");
		return (path != nullptr && path[0] != '\0') ? std::fopen(path, "w") : nullptr;
	}();
	if (f == nullptr) {
		return;
	}
	static unsigned n = 0;
	const auto us = std::chrono::duration_cast<std::chrono::microseconds>(
	                    std::chrono::system_clock::now().time_since_epoch())
	                    .count();
	std::fprintf(f, "%lld\n", static_cast<long long>(us));
	if (++n % 60 == 0) {
		std::fflush(f);
	}
}

void Presenter::Present(std::span<const Layer> layers) {
	Common::LockGuard lock(m_impl->present_mutex);
	for (const auto& layer: layers) {
		EXIT_IF(layer.bus < 0 || layer.bus >= static_cast<int>(m_impl->layers.size()));
		m_impl->frames.ValidateForPresent(layer.frame);
		auto& previous = m_impl->layers[layer.bus];
		if (previous.frame != nullptr) {
			m_impl->frames.Release(previous.frame);
		}
		previous = layer;
	}
	const auto presented =
	    m_impl->window.graphic_ctx.presented_frames.fetch_add(1, std::memory_order_relaxed) + 1;
	Timeline::Present(presented);
	GpuTiming::Present(presented);
	m_impl->Present();
	KytyFpsLogFrame();
}

bool Presenter::PresentHeld(std::span<const Layer> layers) {
	Common::LockGuard lock(m_impl->present_mutex);
	if (m_impl->layers[0].frame == nullptr && m_impl->layers[1].frame == nullptr) {
		return false; // nada que repetir: se presenta normal
	}
	for (const auto& layer: layers) {
		EXIT_IF(layer.bus < 0 || layer.bus >= static_cast<int>(m_impl->layers.size()));
		m_impl->frames.ValidateForPresent(layer.frame);
		if (layer.frame != nullptr && m_impl->layers[layer.bus].frame != layer.frame) {
			m_impl->frames.Release(layer.frame);
		}
	}
	// El contador sigue avanzando: las rondas de bindless y sus topes van por fotograma presentado.
	const auto presented =
	    m_impl->window.graphic_ctx.presented_frames.fetch_add(1, std::memory_order_relaxed) + 1;
	Timeline::Present(presented);
	GpuTiming::Present(presented);
	m_impl->Present(true);
	KytyFpsLogFrame();
	return true;
}

void Presenter::ClearLayer(int bus) {
	if (static_cast<size_t>(bus) >= m_impl->layers.size()) {
		return;
	}
	Common::LockGuard lock(m_impl->present_mutex);
	auto& layer = m_impl->layers[bus];
	if (layer.frame != nullptr) {
		m_impl->frames.Release(layer.frame);
		layer = {};
	}
}

void Presenter::Impl::Present(bool repeat) {
	KYTY_PROFILER_FUNCTION();

	const auto overlay_visual = GetSystemOverlayVisualState();
	// Some window systems keep presenting an old swapchain after a resize.
	if (swapchain.NeedsResize()) {
		RecoverSwapchain(Swapchain::Status::Recreate);
	}
	for (uint32_t attempt = 0; attempt < 2; attempt++) {
		auto status = swapchain.AcquireNextImage();
		if (status != Swapchain::Status::Success) {
			RecoverSwapchain(status);
			continue;
		}
		bool     dumped    = false;
		uint64_t dump_tick = 0;
		{
			Common::LockGuard render_lock(renderer.GetMutex());
			auto&             command = present_scheduler.BeginCommand();
			const bool        draw_system_overlay =
			    overlay_visual.active && swapchain.PrepareSystemOverlay();
			swapchain.RecordPresentCommands(command, layers[0].frame, layers[1],
			                                draw_system_overlay);
			if (frame_dump != nullptr && layers[0].frame != nullptr && frame_dump->Due()) {
				frame_dump->Record(command.Handle(), *layers[0].frame);
				dumped = true;
			}
			int probe_slot = -1;
			if (frame_probe != nullptr && layers[0].frame != nullptr) {
				probe_slot = frame_probe->Record(
				    present_scheduler, command.Handle(), *layers[0].frame,
				    window.graphic_ctx.presented_frames.load(std::memory_order_relaxed));
			}
			int glitch_slot = -1;
			if (glitch_probe != nullptr && layers[0].frame != nullptr) {
				glitch_slot = glitch_probe->Record(
				    present_scheduler, command.Handle(), *layers[0].frame,
				    window.graphic_ctx.presented_frames.load(std::memory_order_relaxed));
			}
			const auto tick = swapchain.Submit(present_scheduler);
			if (frame_probe != nullptr) {
				frame_probe->SetTick(probe_slot, tick);
			}
			if (glitch_probe != nullptr) {
				glitch_probe->SetTick(glitch_slot, tick);
			}
			for (const auto& layer: layers) {
				if (layer.frame != nullptr) {
					layer.frame->present_tick = tick;
				}
			}
			dump_tick = tick;
		}
		if (dumped) {
			present_scheduler.Wait(dump_tick);
			frame_dump->Write(window.graphic_ctx.presented_frames.load(std::memory_order_relaxed));
		}
		// Frame generation: which prepared frame this present shows (a repeat gets no motion), and
		// where the game image lies, and the HUD-less image when the game's UI merge gave one (WolverineHudless).
		const Fsr3::FrameGen::DumpGenerated dump_generated; // none; lives until swapchain.Present returns
		// KYTY_LOAD_CURTAIN: los 2 primeros fotogramas reales tras quitar la cortina van con reset de la FG
		// (nada interpolado contra la imagen retenida; mientras esta puesta, cada presentacion es repeticion).
		if (!repeat && Common::LoadCurtain::Enabled() && Common::LoadCurtain::TakeFgReset()) {
			Fsr3::FrameGen::ResetNext();
			Libs::Graphics::Dlssg::ResetNext();
		}
		if (swapchain.FrameGeneration()) {
			const auto* shown = layers[0].frame;
			Fsr3::FrameGen::Configure(swapchain.Handle(), shown != nullptr ? shown->fg_frame : 0,
			                          swapchain.GameRect(), swapchain.Hudless(), dump_generated);
		}
		status = swapchain.Present();
		if (status != Swapchain::Status::Success) {
			RecoverSwapchain(status);
			continue;
		}

		presented_overlay_revision.store(overlay_visual.revision, std::memory_order_release);
		window.UpdateTitle(!repeat);
		return;
	}
	LOGF("Vulkan presentation retry exhausted; dropping frame\n");
}

void Presenter::Discard(Frame& frame) {
	m_impl->frames.Release(&frame);
}

WindowContext::WindowContext() = default;

} // namespace Libs::Graphics
