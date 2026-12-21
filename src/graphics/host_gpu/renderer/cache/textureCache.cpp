#include "hoist-watch.h"
#include "graphics/host_gpu/renderer/cache/textureCache.h"
#include "slow-log.h"
#include "live-switch.h"
#include "mode-toggle.h"

#include "common/assert.h"
#include "common/emulatorConfig.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "graphics/guest_gpu/gpu_format.h"
#include "graphics/guest_gpu/scout.h"
#include "graphics/guest_gpu/tile.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/image/textureCommon.h"
#include "graphics/host_gpu/renderer/image/tiler.h"
#include "graphics/host_gpu/renderer/render.h"
#include "kernel/memory.h"
#include "fresh-memory.h"
#include "texture-offload.h"
#include "async-upload.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "kernel/pthread.h"
#include "common/hostException.h"
#include "live-counters.h"
#include "local-platform.h"
#include "local/vram-prop.h" // (vram-prop: KYTY_VRAM_PROPORCIONAL)
#include "local/vram-total.h" // (vram-total: KYTY_VRAM_TOTAL_MIB)
#include "local/vram-vaiven.h" // (vram-vaiven)
#include "local/vram-recorte.h" // (vram-recorte)
#include "local/textura-final.h" // (vram-recorte: no trimming over final ranges)
#include "local/texpool-auto.h" // (texpool-auto)
#include "kernel/memory.h"
#include "native-resource-state.h"
#include "scene-tags.h"
#include "weave.h"

#include <algorithm>
#include <atomic>
#include <unordered_map>
#include <array>
#include <bit>
#include <chrono>
#include <cinttypes>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>
#include <mutex>
#include <optional>
#include <span>
#include <thread>
#include <tuple>
#include <vulkan/vulkan_format_traits.hpp>
#include <xxhash.h>
#include "speculation-state.h"
#include "parpadeos.h"
#include "local/textura-final.h" // (textura-final)
#include "iconos-botones.h" // Traido de todojuegos67-bot/kytyps5 (GPL-2): (iconos-teclado) cambio de iconos en caliente
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
#include <windows.h>
#endif
#include "graphics/host_gpu/renderer/depthRenderTarget.h"

[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_write_window_handoff_mode {1};
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_image_granules_mode {2};
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_texture_resolve_pages_mode {1};
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_partial_image_dirty_mode {1};
// 1: a partial refresh uploads only the rows of tile blocks over the dirty ranges of a large
// subresource, not the whole subresource (UploadImagePartial).
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_partial_row_bands_mode {1};
// 0: a sampled view refreshes the whole texture, not only its levels (RefreshTextureLevels; on by default, 0 for an A/B).
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_texture_levels_mode {1};
// 0: a compute fill over images it does not match runs as the dispatch, and the images are uploaded after it, not cleared
// (TryConsumeComputeImageClear, InitializeImage; on by default, 0 for an A/B; KYTY_FILL_CLEAR=0 from the start).
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_fill_clear_mode {[] {
	const char* value = std::getenv("KYTY_FILL_CLEAR");
	return value != nullptr && value[0] == '0' ? 0u : 1u;
}()};

namespace Libs::Graphics {

namespace {

// The longest the weave's reader or a worker waits for m_lock before its question gives the answer that declines. A
// holder inside one of the cache's calls is usually out within it; declined at the first look, each such question of a
// worker's was a hole (Inner Ward: 830-1,385 holes a frame with 8 workers and the GPU thread asking).
constexpr auto AskWait = std::chrono::microseconds {5};

// m_lock for a question the weave's reader or one of its workers asks (Weave::OffGpuThread; a worker inside its draw,
// the reader as it reads guest memory, Memory::TryReadGpuCleanBackingToHost): waited for at most AskWait there, never
// without limit, since the GPU thread may hold it while it keeps a slot a worker's draw holds (EraseRetired,
// Weave::HoldsSlot, under InsertImage's retries; the reader holds none: a declined answer there fails its read, the
// conservative way). False: still held after the wait, and the caller gives the answer that declines. Every other
// thread takes it as before.
[[nodiscard]] bool LockToAsk(std::unique_lock<TextureCacheLock>& lock) {
	if (!Weave::OffGpuThread()) {
		lock.lock();
		return true;
	}
	if (lock.try_lock()) return true;
	// (try_lock looks with a plain load first: the wait leaves the lock's line to the holder, as lock()'s spin does.)
	const auto until = std::chrono::steady_clock::now() + AskWait;
	do {
		for (int i = 0; i < 4; ++i) _mm_pause();
		if (lock.try_lock()) return true;
	} while (std::chrono::steady_clock::now() < until);
	return false;
}
// The lock-free first look of such a question (TextureCacheLock::ReadShared): on the reader or a worker, a holder
// inside reads as `held`, not waited for here (each caller's `held` goes on to its locked question, whose LockToAsk
// waits).
template <typename Read>
[[nodiscard]] bool ReadToAsk(TextureCacheLock& lock, Read&& read, bool held) {
	if (!Weave::OffGpuThread()) return lock.ReadShared(read);
	bool result = held;
	return lock.TryReadShared(read, result) ? result : held;
}

// Guest frames an overlapping image must stay unused before a lookup of another image may delete
// it. (Compared with scheduler ticks before, dozens a frame: a 4K target and a 2560x1440 one the
// game renders into the same transient memory every frame deleted and re-created each other,
// 64 MiB of page tracking both ways, ~54 times a second.)
constexpr uint64_t NumFramesBeforeRemoval = 32;

// KYTY_PARTIAL_IMAGE_DIRTY: a game streaming textures into a large array writes one layer at a
// time. The whole-image path stopped watching all of the image's pages on the first write and
// then re-watched, copied, detiled and uploaded all of it (a 352 MiB array: 20-70 ms on the
// render thread, several times a second while walking into a new area). Such images keep
// watching everything but the written granules and upload only the subresources over them.
// (Size from which the diagnostic logs report images.)
constexpr uint64_t PartialDirtyMinSize = uint64_t {16} << 20;
// A write fault releases the image's granule around it (granules start at the image start):
// a streamed layer faults a few times instead of once per 4 KiB page.
constexpr uint64_t PartialDirtyGranule = uint64_t {1} << 20;
// Every image of two granules or more takes partial writes: below that one granule is the whole image. Mip-streamed
// textures (5-11 MiB BC: the game writes the levels while draws already sample it) uploaded all of it at each use
// between the writes (2-10 times in a few ms when entering an area).
constexpr uint64_t PartialDirtyCandidateSize = 2 * PartialDirtyGranule;
// A refresh whose subresources cover more than this share of the image uploads all of it.
constexpr uint64_t PartialUploadMaxShare = 2;
// Staged runs of picked subresources closer than this are staged as one run.
constexpr uint64_t PartialStageGap = uint64_t {64} << 10;
// UploadImageChunked: images from this size (or half the staging ring, where that is less: an image past it would take
// a buffer of its own size) whose bytes no cached buffer holds whole, uploaded this much of guest memory at a time.
constexpr uint64_t ChunkedUploadMax   = uint64_t {256} << 20;
constexpr uint64_t ChunkedUploadPiece = uint64_t {64} << 20;

[[nodiscard]] bool DecodeDccClear(const TextureCache::ImageDesc& desc, vk::Format format,
                                  uint32_t fill, vk::ClearColorValue& clear) {
	const auto code = static_cast<uint8_t>(fill);
	if (fill != static_cast<uint32_t>(code) * 0x01010101u) {
		return false;
	}
	const auto& metadata = desc.info.metadata;
	if (code == 0x20) {
		// Clear-to-register is a color-buffer operation; the texture pipe cannot decode it.
		return desc.type == TextureCache::BindingType::RenderTarget &&
		       metadata.dcc_clear_register_valid &&
		       DecodePackedColorClear(format, metadata.dcc_clear_word, clear);
	}
	if (code != 0x00 && code != 0x40 && code != 0x80 && code != 0xc0) {
		return false;
	}
	clear = {};
	if (code == 0x00) {
		return true;
	}
	switch (format) {
		case vk::Format::eR8Unorm:
		case vk::Format::eR8G8Unorm:
		case vk::Format::eR8G8B8A8Unorm:
		case vk::Format::eR8G8B8A8Srgb:
		case vk::Format::eB8G8R8A8Unorm:
		case vk::Format::eB8G8R8A8Srgb:
		case vk::Format::eA2B10G10R10UnormPack32:
		case vk::Format::eA2R10G10B10UnormPack32:
		case vk::Format::eR5G6B5UnormPack16:
		case vk::Format::eA1R5G5B5UnormPack16:
		case vk::Format::eR4G4B4A4UnormPack16:
		case vk::Format::eR16Unorm:
		case vk::Format::eR16G16Unorm:
		case vk::Format::eR16G16B16A16Unorm:
		case vk::Format::eR16Sfloat:
		case vk::Format::eR16G16Sfloat:
		case vk::Format::eR16G16B16A16Sfloat:
		case vk::Format::eR32Sfloat:
		case vk::Format::eR32G32Sfloat:
		case vk::Format::eR32G32B32A32Sfloat:
		case vk::Format::eB10G11R11UfloatPack32: break;
		default: return false;
	}
	const float          rgb   = (code & 0x80u) != 0 ? 1.0f : 0.0f;
	const float          alpha = (code & 0x40u) != 0 ? 1.0f : 0.0f;
	std::array<float, 4> channels {rgb, rgb, rgb, alpha};
	if (!metadata.dcc_alpha_msb) {
		std::swap(channels[0], channels[3]);
	}
	// DCC clear decoding clamps missing lanes before applying the format swizzle.
	const auto components = vk::componentCount(format);
	if (components == 1) {
		channels[0] = channels[3];
	} else if (components == 2) {
		channels[1] = channels[3];
	}
	switch (format) {
		case vk::Format::eB8G8R8A8Unorm:
		case vk::Format::eB8G8R8A8Srgb:
		case vk::Format::eA2R10G10B10UnormPack32:
		case vk::Format::eA1R5G5B5UnormPack16:
		case vk::Format::eR5G6B5UnormPack16: std::swap(channels[0], channels[2]); break;
		case vk::Format::eR4G4B4A4UnormPack16:
			std::reverse(channels.begin(), channels.end());
			break;
		default: break;
	}
	clear.float32 = channels;
	return true;
}

[[nodiscard]] const char* BindingTypeName(TextureCache::BindingType type) {
	switch (type) {
		case TextureCache::BindingType::Texture: return "Texture";
		case TextureCache::BindingType::Storage: return "StorageTexture";
		case TextureCache::BindingType::RenderTarget: return "ColorTarget";
		case TextureCache::BindingType::DepthTarget: return "DepthTarget";
		case TextureCache::BindingType::VideoOut: return "VideoOut";
	}
	return "Image";
}

void NameImageBinding(GraphicContext& graphics, Image& image, vk::ImageView view,
                      TextureCache::BindingType type, const ImageViewInfo& view_info) {
	const auto* role = BindingTypeName(type);
	SetVulkanObjectNameF(
	    graphics.device, image.backing.image,
	    "Kyty.{}.Image[guest=0x{:016x} size=0x{:x} extent={}x{}x{} format={} mips={} layers={} "
	    "samples={}]",
	    role, image.info.data.address, image.info.data.size, image.info.extent.width,
	    image.info.extent.height, image.info.extent.depth,
	    static_cast<uint32_t>(image.info.pixel_format), image.info.resources.levels,
	    image.info.resources.layers, image.info.samples);
	SetVulkanObjectNameF(
	    graphics.device, view,
	    "Kyty.{}.View[guest=0x{:016x} format={} aspect=0x{:x} mip={}+{} layer={}+{}]", role,
	    image.info.data.address, static_cast<uint32_t>(view_info.format),
	    static_cast<vk::ImageAspectFlags::MaskType>(view_info.aspect), view_info.base_level,
	    view_info.level_count, view_info.base_layer, view_info.layer_count);
}

[[nodiscard]] std::vector<vk::BufferImageCopy> BuildDepthCopies(const ImageInfo& info,
                                                                uint64_t         slice_stride) {
	std::vector<vk::BufferImageCopy> copies(info.resources.layers);
	for (uint32_t layer = 0; layer < info.resources.layers; ++layer) {
		auto& copy             = copies[layer];
		copy.bufferOffset      = slice_stride * layer;
		copy.bufferRowLength   = info.pitch;
		copy.bufferImageHeight = info.extent.height;
		copy.imageSubresource  = {vk::ImageAspectFlagBits::eDepth, 0, layer, 1};
		copy.imageExtent       = {info.extent.width, info.extent.height, 1};
	}
	return copies;
}

[[nodiscard]] std::vector<GpuTileInfo> BuildDepthTiles(const ImageInfo& info) {
	TileBlockLayout block {};
	EXIT_NOT_IMPLEMENTED(
	    !TileGetBlockLayout(TileBlockFamily::Depth64KB, info.bytes_per_block, block));
	const auto               full_slice_size = info.data.size / info.resources.layers;
	std::vector<GpuTileInfo> tiles;
	tiles.reserve(info.resources.layers);
	for (uint32_t layer = 0; layer < info.resources.layers; ++layer) {
		const auto offset = full_slice_size * layer;
		tiles.push_back({block.family, block.bytes_per_element, offset, full_slice_size, offset,
		                 full_slice_size, 0, info.extent.width, info.extent.height, 1, info.pitch});
		tiles.back().surface_z = layer;
	}
	return tiles;
}

} // namespace

namespace {
constexpr uint32_t ImageGranuleBits  = 16;
constexpr uint64_t ImageGranuleSpace = uint64_t {1} << 40; // the image page table's address space
} // namespace

static TextureCache* g_report_cache = nullptr;

void TextureCache::WriteReport(const char* path) {
	FILE* file = std::fopen(path, "wb");
	if (file == nullptr) return;
	std::fputs("id\taddress\tguest_size\tbytes\tformat\tguest_format\ttype\twidth\theight\tdepth\tlevels\tlayers\tsamples\ttile\tusage\tregistered\tgpu_modified\tlru_tick\tgc_tick\tmemory_type\n", file);
	std::scoped_lock lock {m_lock};
	m_slot_images.ForEach([&](ImageId id, Image& image) {
		VmaAllocationInfo allocation {};
		if (image.backing.allocation != nullptr) vmaGetAllocationInfo(m_graphics.allocator, image.backing.allocation, &allocation);
		const auto& usage = image.usage;
		char        kinds[8] {};
		size_t      k = 0;
		if (usage.texture) kinds[k++] = 't';
		if (usage.storage) kinds[k++] = 's';
		if (usage.render_target) kinds[k++] = 'r';
		if (usage.depth_target) kinds[k++] = 'd';
		if (usage.video_out) kinds[k++] = 'v';
		if (k == 0) kinds[k++] = '-';
		std::fprintf(file, "%u\t0x%" PRIx64 "\t%" PRIu64 "\t%" PRIu64 "\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%s\t%d\t%d\t%" PRIu64 "\t%" PRIu64 "\t%d\n",
		             id.index, image.info.data.address, image.info.data.size, static_cast<uint64_t>(allocation.size),
		             vk::to_string(image.backing.format).c_str(), static_cast<uint32_t>(image.info.guest_format),
		             static_cast<uint32_t>(image.info.type), image.info.extent.width, image.info.extent.height,
		             image.info.extent.depth, image.info.resources.levels, image.info.resources.layers, image.info.samples,
		             static_cast<uint32_t>(image.info.tile_mode), kinds, image.registered ? 1 : 0, image.IsGpuModified() ? 1 : 0,
		             image.registered ? m_lru_cache.TickOf(image.lru_id) : uint64_t {0}, m_gc_tick,
		             image.backing.allocation != nullptr ? static_cast<int>(allocation.memoryType) : -1);
	});
	std::fclose(file);
}

// KYTY_TEXTURE_OFFLOAD (texture-offload.h): the cache its restores go to, while it lives.
static TextureCache*     g_offload_cache = nullptr;
static std::atomic<bool> g_offload_alive {false};

// A check of images' downloads against their guest bytes (OffloadScan): downloaded into one buffer, compared by the
// offload worker when the GPU is done.
struct TextureCache::OffloadCheck {
	struct Entry {
		uint64_t    serial = 0, address = 0, begin = 0, end = 0, offset = 0; // (offset: of the image's first byte, `address`)
		uint64_t    kind = 0;                                                // (OffloadKind)
		std::string what;                                                    // (for the log)
	};
	struct Result {
		uint64_t serial = 0, kind = 0;
		bool     equal = false, known = true; // (known: its guest bytes were there to compare)
	};
	std::unique_ptr<Buffer> buffer, scratch; // (system memory; video memory the images are detiled into first)
	std::vector<Entry>      entries;
	std::vector<Result>     results;
	std::atomic<bool>       done {false};
};

// An asynchronous restore (RestoreOffloaded): the images' bytes downloaded into one buffer, written back to the ranges by
// the offload worker when the GPU is done.
struct TextureCache::OffloadRestore {
	struct Copy {
		size_t   range  = 0;
		uint64_t source = 0; // (offset of the range's first byte in the buffer)
	};
	std::unique_ptr<Buffer>                buffer, scratch; // (as OffloadCheck's)
	std::vector<TextureOffload::Restoring> ranges;
	std::vector<Copy>                      copies;
	uint64_t                               bytes = 0, lost = 0;
	std::chrono::steady_clock::time_point  start;
	std::atomic<bool>                      done {false};
};

// The checks' compares, the asynchronous restores' write-backs and the discards of taken ranges: on a thread of their
// own (the first two handed over by the priority thread when the GPU is done, where they would hold up the game's
// end-of-pipe and flip operations; the discards took 10-90 ms of the render thread a scan).
class OffloadWorker {
public:
	static void Post(std::function<void()> job) {
		static auto* worker = new OffloadWorker; // (never destroyed: its thread may outlive static destructors)
		{
			std::lock_guard lock(worker->m_mutex);
			worker->m_jobs.push_back(std::move(job));
		}
		worker->m_ready.notify_one();
	}

private:
	OffloadWorker() {
		std::thread([this] {
			LocalPlatform::SetThreadName("Kyty.Offload");
			std::vector<std::function<void()>> jobs;
			for (;;) {
				{
					std::unique_lock lock(m_mutex);
					m_ready.wait(lock, [this] { return !m_jobs.empty(); });
					jobs.swap(m_jobs);
				}
				for (auto& job: jobs) job();
				jobs.clear();
			}
		}).detach();
	}
	std::mutex                         m_mutex;
	std::condition_variable            m_ready;
	std::vector<std::function<void()>> m_jobs;
};

// What makes two images' downloads the same transformation of their bytes: format, tiling, extent, levels, layers.
[[maybe_unused]] static uint64_t OffloadKind(const Image& image) {
	const auto& info = image.info;
	uint64_t    kind = static_cast<uint64_t>(info.guest_format);
	for (const uint64_t value: {static_cast<uint64_t>(info.tile_mode), static_cast<uint64_t>(info.extent.width),
	                            static_cast<uint64_t>(info.extent.height), static_cast<uint64_t>(info.extent.depth),
	                            static_cast<uint64_t>(info.resources.levels), static_cast<uint64_t>(info.resources.layers),
	                            static_cast<uint64_t>(info.bgra16 ? 1 : 0)})
		kind = kind * 0x100000001b3ull ^ value;
	return kind;
}

TextureCache::TextureCache(GraphicContext& graphics, CommandScheduler& scheduler,
                           PageManager& page_manager, BufferCache& buffer_cache)
    : m_graphics(graphics), m_scheduler(scheduler), m_page_manager(page_manager),
      m_blit_helper(graphics, scheduler),
      m_tiler(graphics, scheduler),
      m_buffer_cache(buffer_cache),
      m_readback_linear_images(Config::ReadbackLinearImagesEnabled()) {
	m_image_granules.assign((ImageGranuleSpace >> ImageGranuleBits) / 64, 0);
	(void)BlockClassOverlapReplaceOn(); // (its start-up line)
	g_report_cache               = this;
	LiveCounters::g_image_report = [](const char* path) {
		if (g_report_cache != nullptr) g_report_cache->WriteReport(path);
	};
	// Collection starts where the video memory use reaches the budget less its headroom (GetTotalMemoryBudget):
	// below it a kept image costs nothing, a deleted one an upload when the game uses it again.
	m_trigger_gc_memory       = m_graphics.GetTotalMemoryBudget();
	m_start_trigger_gc_memory = m_trigger_gc_memory;
#if KYTY_TEXTURE_OFFLOAD_SUPPORTED
	if (TextureOffload::AnyEnabled()) {
		const bool offload = TextureOffload::GetMode() == TextureOffload::Mode::Offload;
		g_offload_cache    = this;
		g_offload_alive.store(true, std::memory_order_release);
		auto& state = TextureOffload::Get();
		// (Every page then gets the protection the page manager has for it: the touch let reads
		// through (TouchLocked), and a page other read watchers hold (the GPU wrote it) keeps its
		// no access without a change the hold's end would make.)
		state.remove.store(+[](uint64_t vaddr, uint64_t size) {
			g_offload_cache->m_page_manager.UpdateReadWatchers<false, true>(vaddr, size);
		});
		if (offload) {
			// A restore on the render thread; from a game thread through it (as a guest readback: BufferCache::ReadMemory).
			state.restore.store(+[](uint64_t vaddr, uint64_t size, TextureOffload::Touch touch) {
				auto* cache = g_offload_cache;
				if (cache == nullptr || !g_offload_alive.load(std::memory_order_acquire)) return;
				if (GuestGpu::IsGpuThread()) {
					cache->RestoreOffloaded(vaddr, size, static_cast<uint8_t>(touch));
					return;
				}
				cache->m_scheduler.Context().GetGpu().SendCommandSync(
				    [cache, vaddr, size, touch] { cache->RestoreOffloaded(vaddr, size, static_cast<uint8_t>(touch)); });
			});
			// Not: the upload worker (the render thread waits for it), deferred GPU work, a speculation's recorder (they
			// cannot wait for the GPU), other host threads (the render thread may wait for them).
			state.can_wait.store(+[] {
				if (AsyncUpload::t_worker || CommandScheduler::InDeferredOperation() || CommandScheduler::ThreadRecorder() != nullptr)
					return false;
				return GuestGpu::IsGpuThread() || LibKernel::PthreadSelfOrNull() != nullptr;
			});
			// (A host write's wait for the asynchronous restores under it, on the render thread:
			// their downloads go first.)
			state.submit.store(+[] {
				auto* cache = g_offload_cache;
				if (cache == nullptr || !g_offload_alive.load(std::memory_order_acquire) ||
				    !GuestGpu::IsGpuThread() || CommandScheduler::InDeferredOperation() ||
				    !cache->m_offload_unsubmitted)
					return;
				cache->m_offload_unsubmitted = false;
				cache->m_scheduler.Flush();
			});
		}
		Common::HostException::SetProbeHandler(TextureOffload::OnFault);
		if (FileOffload::Enabled()) {
			std::printf(FileOffload::GetMode() == FileOffload::Mode::Offload
			                ? "File offload: on (APR-read guest pages still equal to their files "
			                  "dropped from RAM, read back from the files when touched)\n"
			                : "File offload probe: on (APR-read guest pages still equal to their "
			                  "files made inaccessible; touches counted, nothing dropped)\n");
		}
		if (TextureOffload::Enabled()) {
			std::printf(offload ? "Texture offload: on (the guest bytes of clean sampled textures "
			                      "of 256 KiB or more dropped from RAM after 2 s clean and a "
			                      "download that gives them back exactly; KYTY_TEXTURE_OFFLOAD=0 "
			                      "keeps them)\n"
			                    : "Texture offload probe: on (clean sampled textures of 256 KiB or "
			                      "more made inaccessible after 2 s clean; nothing discarded)\n");
		}
	}
#endif
}

uint64_t KytyGcLiveBudgetValue(const GraphicContext& graphics) {
	static const uint64_t cap = [] {
		const char* env = std::getenv("KYTY_GC_BUDGET_CAP_MB");
		return env != nullptr ? std::strtoull(env, nullptr, 10) << 20 : 0ull;
	}();
	const uint64_t budget     = graphics.GetTotalMemoryBudget();
	uint64_t       now_budget = cap != 0 ? std::min(budget, cap) : budget;
	// (vram-total) Y el tope del juego para que la tarjeta entera no pase de KYTY_VRAM_TOTAL_MIB (el total menos lo que
	// usan los demas programas ahora). Como el resto, el menor de los ultimos 30 s: baja al momento, sube despacio.
	if (const uint64_t total = graphics.GetTotalCapLimit(); total != 0) now_budget = std::min(now_budget, total);
	static std::mutex                        mutex;
	static std::array<uint64_t, 15>          samples {};
	static size_t                            next = 0;
	static std::chrono::steady_clock::time_point last {};
	std::scoped_lock                        lock {mutex};
	const auto                              now = std::chrono::steady_clock::now();
	if (samples[0] == 0) {
		samples.fill(now_budget);
		last = now;
	} else if (now - last >= std::chrono::seconds(2)) {
		next          = (next + 1) % samples.size();
		samples[next] = now_budget;
		last          = now;
	} else {
		samples[next] = std::min(samples[next], now_budget);
	}
	return *std::min_element(samples.begin(), samples.end());
}

TextureCache::~TextureCache() {
	g_offload_alive.store(false, std::memory_order_release); // (no restores: the images go)
	// (Jobs of the priority thread and the offload worker may still name them: never freed.)
	for (auto& check: m_offload_checks) (void)check.release();
	for (auto& restore: m_offload_restores) (void)restore.release();
	LiveCounters::g_image_report = nullptr;
	g_report_cache               = nullptr;
	m_slot_images.ForEach([&](ImageId id, const Image& image) {
		if (image.registered) {
			UnregisterImage(id);
		}
	});
}

bool TextureCache::SameBacking(const ImageInfo& cached, const ImageInfo& requested,
                               bool exact_format) {
	if (cached.data.address != requested.data.address) {
		return false;
	}
	if (cached.data.size != requested.data.size) {
		return false;
	}
	if (cached.extent != requested.extent) {
		return false;
	}
	if (cached.samples != requested.samples) {
		return false;
	}
	if (cached.bytes_per_block != requested.bytes_per_block) {
		return false;
	}
	if (cached.tile_mode != requested.tile_mode) {
		return false;
	}
	if (!ImageViewOps::FormatsCompatible(cached.pixel_format, requested.pixel_format) ||
	    (cached.type != requested.type && requested.extent != vk::Extent3D {1, 1, 1})) {
		return false;
	}
	if (exact_format && cached.pixel_format != requested.pixel_format) {
		return false;
	}
	return true;
}

TextureCache::BindingType TextureCache::UploadBinding(const Image& image) {
	if (image.info.IsDepth()) {
		if (image.info.tile_mode == Prospero::TileMode::kDepth ||
		    image.info.tile_mode == Prospero::TileMode::kLinear) {
			return BindingType::DepthTarget;
		}
		return BindingType::Texture;
	}
	if (image.usage.render_target) {
		return BindingType::RenderTarget;
	}
	if (image.usage.video_out) {
		return BindingType::VideoOut;
	}
	return image.usage.storage ? BindingType::Storage : BindingType::Texture;
}

bool TextureCache::SafeToDownload(const Image& image) {
	if (!image.SafeToDownload()) {
		return false;
	}
	const auto range = image.info.data;
	return !m_buffer_cache.HasGpuDirtyBytes(range.address, range.size);
}

// Collector runs (flips) before memory an image could not be made for is asked for again.
constexpr uint64_t FailedRetryTicks = 30;

// The collectors count ages in time (m_tick_clock), not flips: at -Fps120 the 600 and 1200 flips they were came in 5
// and 10 s (issue #221: an RTX 4080 SUPER at its video memory budget lost the textures a 5 s menu kept from being drawn
// and made ~1.3 GB of them again as it closed, frames of 1.2-4.8 s), and flips scaled by the vblank rate were 4 times
// as long with a 240 Hz vblank and the game at 45-60 fps (issue #215). Never an image used in the last MinIdleTicks
// flips (a long frame is no idle time).
constexpr auto     StaleTime    = std::chrono::seconds(10);
constexpr auto     RetireTime   = std::chrono::seconds(20);
constexpr uint64_t MinIdleTicks = 120;

// KYTY_TEST_RECLAIM=<n>: the first n images that must exist, of 1 MiB and more, asked for from the 600th flip on, are
// taken as not made once (ReclaimImageMemory, then made again); KYTY_TEST_RECLAIM_ROUNDS=2: twice (the second round's
// downloads too).
[[gnu::noinline]] static bool TestReclaim(const ImageInfo& info, uint64_t tick) {
	static std::atomic<int64_t> left {[] {
		const char* value = std::getenv("KYTY_TEST_RECLAIM");
		return value != nullptr ? std::strtoll(value, nullptr, 10) : int64_t {0};
	}()};
	return tick >= 600 && info.data.size >= (uint64_t {1} << 20u) && left.load(std::memory_order_relaxed) > 0 &&
	       left.fetch_sub(1, std::memory_order_relaxed) > 0;
}

static uint32_t TestReclaimRounds() {
	static const uint32_t rounds = [] {
		const char* value = std::getenv("KYTY_TEST_RECLAIM_ROUNDS");
		return value != nullptr ? std::clamp<uint32_t>(static_cast<uint32_t>(std::strtoul(value, nullptr, 10)), 1, 2) : 1u;
	}();
	return rounds;
}

ImageId TextureCache::InsertImage(const ImageInfo& info, bool may_fail, uint32_t trim) {
	auto id = m_slot_images.insert(m_graphics, m_scheduler, info, may_fail, trim);
	// An image that must exist (a render target, a depth image, a copy's) the GPU could not make: room is made at once
	// (the second time all there is, the images the GPU wrote too) and it is made again; then again for a while, as a
	// buffer is (GraphicContext::RetryAllocation); failing still ends the emulator, as it did at once before.
	// Issue #53: a 16 GB RX 7800 XT whose video memory another program had taken switched to the cinematic mode (AMD
	// gives these images no system memory). Issue #252: an 8 GB RX 6650 XT with FSR 3 frame generation at 3840x1200,
	// 1.3 GB over its budget, freed 143 MiB of textures for a 135 MiB target and still had no room: the textures freed
	// sat between others in VMA's 64 MiB blocks (2 of 121 memory objects went), and the target needs its own.
	const bool test = !may_fail && TestReclaim(info, m_gc_tick);
	if (!may_fail && (m_slot_images[id].CreateFailed() || test)) {
		if (!test) m_failed_tick = m_gc_tick + 1; // (the collector takes more for a while: RunGarbageCollector)
		for (uint32_t round = 0;; ++round) {
			RetireImage(id); // (never registered)
			(void)ReclaimImageMemory(info.data.size, round != 0);
			id = m_slot_images.insert(m_graphics, m_scheduler, info, false, trim);
			if (!m_slot_images[id].CreateFailed() && !(test && round + 1 < TestReclaimRounds())) break;
			if (round == 0) continue;
			const bool made = m_graphics.RetryAllocation("an image", info.data.size, [&] {
				RetireImage(id); // (never registered)
				EraseRetired();  // (the reclaimed images a speculation's packet held, once it passed: their room)
				id = m_slot_images.insert(m_graphics, m_scheduler, info, false, trim);
				return !m_slot_images[id].CreateFailed();
			});
			if (made) break;
			EXIT("failed to create image: extent=%ux%ux%u format=%d layers=%u levels=%u: no memory for it\n",
			     info.extent.width, info.extent.height, info.extent.depth, static_cast<int>(info.pixel_format),
			     info.resources.layers, info.resources.levels);
		}
	}
	if (m_slot_images[id].CreateFailed()) {
		RetireImage(id); // (never registered)
		if (m_failed_images.size() >= 16) m_failed_images.erase(m_failed_images.begin());
		m_failed_images.push_back({info.data.address, info.data.size, m_gc_tick});
		m_failed_tick = m_gc_tick + 1;
		return {};
	}
	// (vram-recorte) Made without its levels below `recorte`.
	if (auto& made = m_slot_images[id]; made.recorte != 0) {
		made.recorte_ms = RecorteNowMs();
		m_recorte.stats.created++;
		m_recorte.stats.w_created++;
		m_recorte.stats.created_bytes += made.recorte_bytes;
	}
	// (A slot reused goes on counting: what held the one before sees its sum move.)
	m_slot_images[id].serial_slot = id.index;
	ImageSerials::Ensure(id.index);
	ImageSerials::Move(id.index);
	if (!info.data.Empty()) {
		RegisterImage(id);
		// (vram-vaiven) Una textura que el colector habia expulsado y el juego vuelve a pedir: aprende su plazo.
		if (GraphicContext::TotalCapBytes() != 0)
			(void)m_vaiven.NoteCreated(VramVaiven::Key(info.data.address, info.data.size), m_slot_images[id].AccountedSize(), m_gc_tick);
	}
	return id;
}

// The images no draw or dispatch used for 16 flips whose bytes guest memory holds (none the GPU wrote: one used again is
// made again from them) go at once, least recently used first, until twice the room asked for (at least 256 MiB) is
// freed (`all`: every one, and those the GPU wrote, their bytes downloaded to guest memory first, as the collector takes
// them while memory is short: RunGarbageCollector); the GPU finishes the work in flight first (it may read them still).
// (The collector frees images unused for 30 flips at the earliest, and a mode switch needs the room in the flip it makes
// its targets. A table set touches its images at least every 8 flips: TableImageSet::TouchTicks.)
size_t TextureCache::ReclaimImageMemory(uint64_t bytes, bool all) {
	constexpr uint64_t UnusedTicks  = 16;
	// (A speculation's recorder cannot wait for the GPU: the GPU thread translates that work again.)
	if (CommandScheduler::ThreadRecorder() != nullptr) throw CommandScheduler::RecorderRefusal {"ReclaimImageMemory"};
	m_reclaims.fetch_add(1, std::memory_order_relaxed); // (mode 4: AcquireVirtualTargetAtCommit's test)
	const auto         start        = std::chrono::steady_clock::now();
	const uint64_t     goal         = all ? UINT64_MAX : std::max(bytes * 2, uint64_t {256} << 20u);
	const uint64_t     download_max = m_buffer_cache.GetUtilityBuffer(MemoryUsage::Download).Size() / 2;
	uint64_t           freed = 0, written_bytes = 0;
	size_t             written = 0;
	std::vector<ImageId> victims;
	if (m_gc_tick >= UnusedTicks) {
		m_lru_cache.ForEachItemBelow(m_gc_tick - UnusedTicks, [&](ImageId id) {
			const auto* owner = m_slot_images.try_get(id);
			if (owner == nullptr || !owner->registered || owner->depth_id) return false;
			// (A tiled one too large for the download buffer stays, as in the collector.)
			if (owner->IsGpuModified() && (!all || (owner->info.IsTiled() && SafeToDownload(*owner) &&
			                                        owner->info.data.size > download_max)))
				return false;
			victims.push_back(id);
			freed += owner->AccountedSize();
			return freed >= goal;
		});
	}
	// (One the GPU wrote whose download did not start stays. Not safe to download: a GPU buffer write is newer.)
	std::erase_if(victims, [&](ImageId id) {
		auto& owner = m_slot_images[id];
		if (!owner.IsGpuModified()) return false;
		if (SafeToDownload(owner) && !TryDownloadImage(id)) {
			freed -= owner.AccountedSize();
			return true;
		}
		owner.ClearGpuModified();
		written++;
		written_bytes += owner.AccountedSize();
		return false;
	});
	std::erase_if(victims, [&](ImageId id) { return !DetachImage(id); });
	// (KYTY_CUBE_SHADOW_FIX: a shadow pool's parked twin goes first - out of every index already, retired with them;
	// the next switch makes it again.)
	std::erase_if(m_parked, [&](const auto& item) {
		if (item.second.keep <= 1 || (freed >= goal && !all)) return false;
		if (const auto* twin = m_slot_images.try_get(item.second.id)) freed += twin->AccountedSize();
		victims.push_back(item.second.id);
		return true;
	});
	size_t   held       = 0;
	uint64_t held_bytes = 0;
	if (!victims.empty()) {
		m_scheduler.Wait(m_scheduler.CurrentTick());
		// (Destroyed now, not after RetireImage's operation: the GPU is done with them.)
		const auto packet = Spec::PacketNow();
		for (const auto id: victims) m_retired.emplace_back(id, packet);
		EraseRetired();
		// (KYTY_SPECULATE=4: one a speculation's packet may still read stays retired until the packet passed, and its room
		// with it: not counted as freed. The caller's retries erase it then, InsertImage.)
		for (const auto id: victims)
			if (const auto* image = m_slot_images.try_get(id); image != nullptr) {
				++held;
				held_bytes += image->AccountedSize();
			}
		LiveCounters::Add(LiveCounters::GcImageDeletes, victims.size() - held);
	}
	static std::atomic<uint32_t> reports {0};
	if (reports.fetch_add(1, std::memory_order_relaxed) < 16) {
		std::printf("Texture cache: no memory for a %llu MiB image, %zu images unused for %llu flips freed (%llu MiB; %zu "
		            "of them the GPU wrote, %llu MiB; %zu more retired, %llu MiB, held by a speculation's packet) in %.1f ms\n",
		            static_cast<unsigned long long>(bytes >> 20u), victims.size() - held,
		            static_cast<unsigned long long>(UnusedTicks), static_cast<unsigned long long>((freed - held_bytes) >> 20u),
		            written, static_cast<unsigned long long>(written_bytes >> 20u), held,
		            static_cast<unsigned long long>(held_bytes >> 20u),
		            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
		std::fflush(stdout);
	}
	return victims.size() - held;
}

// KYTY_SPEC_TEXCACHE_SHARED (live spec_texcache_shared; mode-toggle row {1, 0}: on under KYTY_SPECULATE=4, off in
// mode 0): m_lock's shared mode (ApplySharedMode) and the readers' shared takes (ReadLock). Off live: they take the
// exclusive flag again (the mode, once on, stays on: an exclusive take drains).
[[nodiscard]] static bool TexcacheSharedOn() {
	static auto& on = LiveSwitch::Find("spec_texcache_shared", ModeToggle::Default("spec_texcache_shared"));
	return on.load(std::memory_order_relaxed) != 0;
}
// KYTY_SPEC_TEXCACHE_UPLOAD_UNLOCKED (live spec_texcache_upload_unlocked; mode-toggle row {0, 0}: off in both modes, as
// the lab's): the upload window (UploadWindow), which needs the shared mode too.
[[nodiscard]] static bool TexcacheUploadUnlockedOn() {
	static auto& on = LiveSwitch::Find("spec_texcache_upload_unlocked", ModeToggle::Default("spec_texcache_upload_unlocked"));
	return on.load(std::memory_order_relaxed) != 0;
}

// The GPU thread, once the performance switches are set (GuestGpu::ThreadRun after InitializePerformanceSwitches, and a
// live `mode 4` before it takes m_queue_mutex), before the speculation threads are made, holding no lock: for mode 4
// (`four`), m_lock's shared mode on when the switch is on in mode 4 (its variable when set, else the mode table's mode-4
// value: a live `mode 4` asks before ApplyTable(4) sets the switch) (TextureCacheLock::EnableShared: under the flag, so
// whatever took the lock before is out, and every take after drains). The lab's line when it turns on; none otherwise.
void TextureCache::ApplySharedMode(bool four) {
	if (!four || m_lock.SharedMode()) return;
	int64_t     on  = 0;
	const char* env = std::getenv("KYTY_SPEC_TEXCACHE_SHARED");
	if (env != nullptr && *env != '\0') {
		on = std::atoll(env);
	} else {
		for (const auto& row: ModeToggle::Table)
			if (std::strcmp(row.name, "spec_texcache_shared") == 0) on = row.on4;
	}
	if (on == 0) return;
	m_lock.EnableShared();
	std::printf("TextureCache: m_lock in its shared mode (KYTY_SPEC_TEXCACHE_SHARED)\n");
	std::fflush(stdout);
}

// (Mode 4, m_lock in its shared mode: KYTY_SPEC_TEXCACHE_SHARED) A speculation's thread takes m_lock shared for the
// read-only queries. Under a shared hold each of them writes nothing the cache shares: its speculation's own lists,
// thread-locals and counters only (TouchImage's speculation branch; frame_accessed_last is the GPU thread's;
// FindImagesInRegion and ViewLevelBytes leave their caches unwritten under it; MayHaveImagesRead rebuilds no granules).
// Every write to what they read is made under the exclusive take, which waits for them to leave. Else (the GPU thread, no
// speculation, the mode not 4 now, or no shared mode): the exclusive take, as before.
class TextureCache::ReadLock {
public:
	explicit ReadLock(TextureCacheLock& lock) noexcept
	    : m_lock(lock), m_shared(lock.SharedMode() && kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 &&
	                             Spec::Current() != nullptr && !GuestGpu::IsGpuThread() && TexcacheSharedOn()) {
		if (m_shared) m_lock.lock_shared();
		else m_lock.lock();
	}
	~ReadLock() {
		if (m_shared) m_lock.unlock_shared();
		else m_lock.unlock();
	}
	ReadLock(const ReadLock&)            = delete;
	ReadLock& operator=(const ReadLock&) = delete;

private:
	TextureCacheLock& m_lock;
	bool              m_shared;
};

// (Mode 4, m_lock in its shared mode, KYTY_SPEC_TEXCACHE_UPLOAD_UNLOCKED) The GPU-side work of a whole upload (InitializeImage: the chunked upload, or the
// staging buffer's fill and the detile) runs with the shared readers let in, the GPU thread keeping the lock's flag:
// - Only m_lock's readers come in. Every other taker (guest threads' faults, unmaps and maps; the offload, upload and
//   priority threads' takes) still waits for the flag, as for the whole hold before: the image stays registered and
//   alive, its dirty state unchanged by anyone else, its memory mapped, until the upload is done and the window shut.
// - Inside, the GPU thread writes nothing a reader reads: the buffer cache (its own state), the tiler and the command
//   buffer, the image's barrier state (its own StateLock), its staged_* fields and m_partial_plans (GPU thread only). A
//   texture-cache take nested in it would end the emulator as before (the GPU thread holds the flag), and the one owned
//   path, RestoreOffloaded, shuts the window first (CloseWindow: the readers waited out) before it writes.
// - What the readers find is the cache as it stood when the window opened: complete for every image but the one being
//   refreshed, and that one is `refreshing`: each query taking an image refuses it (not current, a refusal or a hole the
//   normal path decides), each region query meeting it answers as when unsure (written by the GPU: true / Unsafe).
// - Shut (CloseWindow: readers barred, those inside waited out) before the upload's results are written (its dirty and
//   buffer-written state cleared) and before the lock is released.
// - Opened only from RefreshImage as FindTexture, FindRenderTarget, FindDepthTarget and UpdateImage call it (each with
//   the image found and the cache otherwise at rest), on the GPU thread holding m_lock.
class TextureCache::UploadWindow {
public:
	UploadWindow(TextureCache& cache, Image& image, bool window) noexcept
	    : m_cache(cache), m_image(image),
	      m_open(window && cache.m_lock.SharedMode() && kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 &&
	             cache.m_lock.OwnedByCurrentThread() && !cache.m_lock.WindowOpen() && GuestGpu::IsGpuThread() &&
	             TexcacheUploadUnlockedOn()) {
		if (!m_open) return;
		m_image.refreshing = true; // (no reader inside: written before they are let in)
		m_cache.m_lock.OpenWindow();
	}
	~UploadWindow() {
		if (!m_open) return;
		m_cache.m_lock.CloseWindow();
		m_image.refreshing = false; // (the readers out)
	}
	UploadWindow(const UploadWindow&)            = delete;
	UploadWindow& operator=(const UploadWindow&) = delete;

private:
	TextureCache& m_cache;
	Image&        m_image;
	bool          m_open;
};

bool TextureCache::RecentlyFailed(const ImageInfo& info) const {
	return std::ranges::any_of(m_failed_images, [&](const FailedImage& failed) {
		return failed.address == info.data.address && info.data.size >= failed.size &&
		       m_gc_tick < failed.tick + FailedRetryTicks;
	});
}

void TextureCache::StampRegistrationPages(const Image& image, uint64_t epoch) {
	if (m_registration_log.size() >= 8192) m_registration_log.erase(m_registration_log.begin(), m_registration_log.begin() + 4096);
	m_registration_log.push_back({epoch, image.info.data.address, image.info.data.End()});
	if (Spec::ChangedStampsOn()) StampOverlaps(image, epoch); // (Changed's stamps: mode 4 only)
	ImagePageTable::PageRange pages {};
	if (!ImagePageTable::TryGetPageRange(image.info.data.address, image.info.data.size, pages)) return;
	for (size_t page = pages.first; page < pages.last_exclusive; ++page) m_registration_pages[page] = epoch;
}

// Changed's stamps (mode 4): the log entry just made stamped into the images over its bytes: the image itself, and
// every registered image FindImagesInRegion(.., false) finds over them (Image::Overlaps' byte test, ImageRangeOverlaps: the
// log test's own predicate in StillResolvedExact). An image not registered at an entry is registered after it, and its own
// registration stamps a later epoch. So, while every entry after an epoch was stamped (OverlapStampsCover), an image's
// overlap epoch is past it exactly when an entry after it overlaps the image's bytes. A stamp after a registration made in
// another mode (m_overlap_last behind) starts a new run.
void TextureCache::StampOverlaps(const Image& image, uint64_t epoch) {
	const auto stamp = [epoch](const Image& over) {
		auto seen = over.overlap_epoch.load(std::memory_order_relaxed);
		while (seen < epoch && !over.overlap_epoch.compare_exchange_weak(seen, epoch, std::memory_order_acq_rel)) {}
	};
	stamp(image);
	for (const auto other: FindImagesInRegion(image.info.data.address, image.info.data.size, false))
		if (const auto* found = m_slot_images.try_get(other)) stamp(*found);
	if (m_overlap_last.load(std::memory_order_relaxed) + 1 != epoch) m_overlap_from.store(epoch, std::memory_order_release);
	m_overlap_last.store(epoch, std::memory_order_release);
}

bool TextureCache::RegistrationsOverlapSince(uint64_t address, uint64_t size, uint64_t epoch, bool& known) const {
	// (A speculation's thread holds m_lock for the read: the GPU thread's registrations erase from the log and
	// append to it under m_lock, which moves or frees its storage; a worker read it unlocked and faulted (8 Nov). The
	// GPU thread, the log's only other user, reads it as before. Not m_lock.ReadShared: its first try reads unlocked.)
	auto&                   guard = const_cast<TextureCacheLock&>(m_lock);
	std::optional<ReadLock> lock; // (mode 4: shared; the log is written under the exclusive take)
	if (Spec::Current() != nullptr && !guard.OwnedByCurrentThread()) lock.emplace(guard);
	const auto& log = m_registration_log;
	known           = log.empty() || log.front().epoch <= epoch + 1;
	if (!known) return true;
	// (At the stamps' page size: what RegistrationsSince would see.)
	constexpr uint64_t page  = uint64_t {1} << ImageEpochTable::kPageBits;
	const auto         begin = address & ~(page - 1), end = (address + size + page - 1) & ~(page - 1);
	for (auto entry = log.rbegin(); entry != log.rend() && entry->epoch > epoch; ++entry)
		if ((entry->begin & ~(page - 1)) < end && begin < ((entry->end + page - 1) & ~(page - 1))) return true;
	return false;
}

bool TextureCache::StillResolved(const Image& image, uint64_t serial, uint64_t epoch) const {
	return image.serial == serial && image.registered &&
	       !RegistrationsSince(image.info.data.address, image.info.data.size, epoch);
}

bool TextureCache::StillResolvedExact(const Image& image, uint64_t serial, uint64_t epoch) const {
	if (image.serial != serial || !image.registered) return false;
	if (!RegistrationsSince(image.info.data.address, image.info.data.size, epoch)) return true;
	const auto& log     = m_registration_log;
	const auto  address = image.info.data.address, end = image.info.data.End();
	if (!log.empty() && log.front().epoch > epoch + 1) return false; // (the log does not reach back to the proof)
	for (auto entry = log.rbegin(); entry != log.rend() && entry->epoch > epoch; ++entry)
		if (entry->begin < end && address < entry->end) return false;
	return true;
}

bool TextureCache::RegistrationsSince(uint64_t address, uint64_t size, uint64_t epoch) const {
	ImagePageTable::PageRange pages {};
	if (!ImagePageTable::TryGetPageRange(address, size, pages)) return true;
	for (size_t page = pages.first; page < pages.last_exclusive; ++page) {
		const auto* stamp = m_registration_pages.Find(page);
		if (stamp != nullptr && *stamp > epoch) return true;
	}
	return false;
}

void TextureCache::MoveRegistrationSerials(const Image& image) {
	if (!ImageSerials::g_on.load(std::memory_order_relaxed)) return; // (KYTY_TABLE_SERIALS off: no serial moves)
	ImageSerials::Move(image.serial_slot);
	for (const auto other: FindImagesInRegion(image.info.data.address, image.info.data.size, true))
		if (const auto* found = m_slot_images.try_get(other)) ImageSerials::Move(found->serial_slot);
}

void TextureCache::MoveMeta(uint64_t begin, uint64_t end) {
	if (ImageSerials::g_on.load(std::memory_order_relaxed)) {
		const std::lock_guard lock(m_meta_slots_lock);
		for (auto it = m_meta_slots.lower_bound(begin); it != m_meta_slots.end() && it->first < end; ++it)
			ImageSerials::Move(it->second);
	}
	++t_images_moves;
	m_meta_epoch.fetch_add(1, std::memory_order_release);
}

void TextureCache::NoteMetaUse(uint64_t address, uint32_t slot) {
	if (address == 0 || slot == UINT32_MAX) return;
	const std::lock_guard lock(m_meta_slots_lock);
	for (auto [it, end] = m_meta_slots.equal_range(address); it != end; ++it)
		if (it->second == slot) return;
	m_meta_slots.emplace(address, slot);
	m_meta_by_slot[slot].push_back(address);
}

void TextureCache::NoteMetaSlot(const Image& image, bool add) {
	const auto address = image.info.metadata.range.address;
	if (image.info.metadata.kind == ImageMetadataKind::None || address == 0) return;
	if (add) return NoteMetaUse(address, image.serial_slot); // (A parked image taken back holds its entry already.)
	const std::lock_guard lock(m_meta_slots_lock);
	for (auto [it, end] = m_meta_slots.equal_range(address); it != end; ++it)
		if (it->second == image.serial_slot) {
			m_meta_slots.erase(it);
			if (const auto found = m_meta_by_slot.find(image.serial_slot); found != m_meta_by_slot.end()) {
				if (const auto at = std::ranges::find(found->second, address); at != found->second.end()) found->second.erase(at);
			}
			return;
		}
}

// KYTY_TABLE_SERIALS: every metadata entry of a slot whose image is gone (its own, NoteMetaSlot, and each view's a table
// draw noted, NoteMetaUse): none would move the serial of an image there, and a new image in the slot notes its own. Not
// at an unregistration: a parked image comes back (TakeParkedImage) to the sets that hold it, which note no view again.
void TextureCache::ForgetMetaSlot(uint32_t slot) {
	const std::lock_guard lock(m_meta_slots_lock);
	const auto            found = m_meta_by_slot.find(slot);
	if (found == m_meta_by_slot.end()) return;
	for (const auto address: found->second)
		for (auto [it, end] = m_meta_slots.equal_range(address); it != end;) it = it->second == slot ? m_meta_slots.erase(it) : std::next(it);
	m_meta_by_slot.erase(found);
}

// Traido de todojuegos67-bot/kytyps5 (GPL-2). (iconos-teclado) A 128 KiB image at a 64 KiB boundary, with the port's
// button icons in Automatico: its first bytes say whether it is one of them (local/iconos-botones.h: the hot swap
// rewrites it there). Only a committed, readable page is read (never a fault from here).
static void NoteButtonIcon(uint64_t address, uint64_t size) {
	if (size != 0x20000u || (address & 0xffffu) != 0 || !ButtonIcons::g_active.load(std::memory_order_relaxed)) return;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	MEMORY_BASIC_INFORMATION mbi {};
	if (VirtualQuery(reinterpret_cast<const void*>(address), &mbi, sizeof(mbi)) == 0 || mbi.State != MEM_COMMIT ||
	    (mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_WRITECOPY)) == 0 ||
	    (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) != 0)
		return;
	ButtonIcons::NoteImage(address, size);
#endif
}

void TextureCache::RegisterImage(ImageId id) {
	auto& image = m_slot_images[id];
	if (image.registered || image.info.data.Empty()) {
		EXIT("TextureCache: invalid image registration\n");
	}
	// (textura-final) Otra imagen encima de rangos finales: subira desde la RAM (si ya se descartaron, es una perdida).
	TexturaFinal::ImagenNueva(image.info.data.address, image.info.data.size, image.serial);
	++t_images_moves;
	StampRegistrationPages(image, m_resolution_epoch.fetch_add(1, std::memory_order_release) + 1);
	MoveRegistrationSerials(image); // (KYTY_TABLE_SERIALS)
	NoteMetaSlot(image, true);
	ImagePageTable::PageRange pages {};
	if (!ImagePageTable::TryGetPageRange(image.info.data.address, image.info.data.size, pages)) {
		EXIT("TextureCache: image registration is outside the guest address space\n");
	}
	for (size_t page = pages.first; page < pages.last_exclusive; ++page) {
		m_image_page_table[page].push_back(id);
	}
	MarkImageGranules(image.info.data.address, image.info.data.size);
	if (m_image_starts[image.info.data.address]++ == 0) {
		if (const auto bucket = StartBucket(image.info.data.address); m_start_buckets[bucket]++ == 0)
			m_start_bucket_bits[bucket / 64u] |= uint64_t {1} << (bucket % 64u);
		const auto epoch = m_start_epoch.load(std::memory_order_relaxed) + 1;
		if (m_start_log.size() >= 8192) m_start_log.erase(m_start_log.begin(), m_start_log.begin() + 4096);
		m_start_log.emplace_back(epoch, image.info.data.address);
		m_start_epoch.store(epoch, std::memory_order_release);
	}
	NoteButtonIcon(image.info.data.address, image.info.data.size); // (iconos-teclado) Traido de todojuegos67-bot/kytyps5 (GPL-2)
	image.registered = true;
	++image.registrations;
	(void)HoistWatch::NoteRegistration(image.info.data.address, image.info.data.size); // (the batch's hoist check: marks it touched)
	image.lru_id     = m_lru_cache.Insert(id, m_gc_tick);
	m_total_used_memory += image.AccountedSize();
}

void TextureCache::UnregisterImage(ImageId id) {
	auto& image = m_slot_images[id];
	if (!image.registered) {
		return;
	}
	// Its dropped guest bytes back first (texture-offload.h).
	if (TextureOffload::GetMode() == TextureOffload::Mode::Offload && g_offload_alive.load(std::memory_order_relaxed) &&
	    TextureOffload::Overlaps(image.info.data.address, image.info.data.size)) {
		// (Its download goes with the work before the image is erased; the bytes land when the GPU is done.)
		RestoreOffloaded(image.info.data.address, image.info.data.size, static_cast<uint8_t>(TextureOffload::Touch::ImageGone),
		                 true);
	}
	++t_images_moves;
	StampRegistrationPages(image, m_resolution_epoch.fetch_add(1, std::memory_order_release) + 1);
	MoveRegistrationSerials(image); // (KYTY_TABLE_SERIALS)
	++m_image_granule_releases;
	UntrackImage(id, "unregister");
	ImagePageTable::PageRange pages {};
	if (!ImagePageTable::TryGetPageRange(image.info.data.address, image.info.data.size, pages)) {
		EXIT("TextureCache: registered image is outside the guest address space\n");
	}
	for (size_t page = pages.first; page < pages.last_exclusive; ++page) {
		auto* owners = m_image_page_table.Find(page);
		if (owners == nullptr || !owners->Erase(id)) {
			EXIT("TextureCache: image missing from page owner index\n");
		}
	}
	if (const auto start = m_image_starts.find(image.info.data.address);
	    start == m_image_starts.end() || start->second == 0) {
		EXIT("TextureCache: image missing from start index\n");
	} else if (--start->second == 0) {
		m_image_starts.erase(start);
		if (const auto bucket = StartBucket(image.info.data.address); --m_start_buckets[bucket] == 0)
			m_start_bucket_bits[bucket / 64u] &= ~(uint64_t {1} << (bucket % 64u));
	}
	m_lru_cache.Free(image.lru_id);
	const auto accounted = image.AccountedSize();
	if (accounted > m_total_used_memory) {
		EXIT("TextureCache: image accounting underflow\n");
	}
	m_total_used_memory -= accounted;
	image.registered = false;
}

void TextureCache::DeleteImage(ImageId id) {
	if (DetachImage(id)) RetireImage(id);
}

bool TextureCache::DetachImage(ImageId id) {
	auto* image = m_slot_images.try_get(id);
	if (image == nullptr || !image->registered) {
		return false;
	}
	m_partial_plans.erase(image->serial);
	if (!image->depth_id) {
		std::vector<ImageId> associations;
		for (const auto candidate: m_stencil_associations) {
			const auto* associated = m_slot_images.try_get(candidate);
			if (associated != nullptr && associated->depth_id == id) {
				associations.push_back(candidate);
			}
		}
		for (const auto association: associations) {
			auto& associated = m_slot_images[association];
			if (associated.IsGpuModified()) {
				associated.ClearGpuModified();
			}
			DeleteImage(association);
		}
	} else {
		std::erase(m_stencil_associations, id);
	}
	if (image->IsGpuModified()) {
		EXIT("TextureCache: deleting a GPU-modified image without resolving its contents\n");
	}
	m_download_images.erase(id);
	if (image->info.HasMetadata()) {
		const auto metadata = m_surface_metas.find(image->info.metadata.range.address);
		if (metadata != m_surface_metas.end() &&
		    ((image->info.metadata.kind == ImageMetadataKind::Dcc &&
		      metadata->second.type == MetaDataInfo::Type::Dcc) ||
		     (image->info.metadata.kind == ImageMetadataKind::Htile &&
		      metadata->second.type == MetaDataInfo::Type::HTile))) {
			// A later binding may have reused this address for another metadata type.
			const auto meta_address = metadata->first;
			m_surface_metas.erase(metadata);
			MoveMeta(meta_address);
		}
	}
	UnregisterImage(id);
	return true;
}

void TextureCache::RetireImage(ImageId id) {
	// (A speculation's packet may still read it: Spec::PacketNow.)
	const auto packet = Spec::PacketNow();
	if (m_scheduler.Active()) {
		m_scheduler.DeferOperation([this, id, packet] {
			m_retired.emplace_back(id, packet);
			EraseRetired();
		});
	} else {
		m_retired.emplace_back(id, packet);
		EraseRetired();
	}
}

[[gnu::noinline]] void TextureCache::FreeImage(ImageId id, const char* site) {
	auto& image = m_slot_images[id];
	if (SlowLog::Threshold() > 0.0 && image.info.data.size >= PartialDirtyMinSize) {
		std::printf("[tsc %llu] FREE %s addr=0x%llx size=0x%llx fmt=%u %ux%u layers=%u levels=%u tile=%u target=%d "
		            "gpu=%d\n",
		            static_cast<unsigned long long>(__rdtsc()), site,
		            static_cast<unsigned long long>(image.info.data.address),
		            static_cast<unsigned long long>(image.info.data.size),
		            static_cast<uint32_t>(image.info.guest_format), image.info.extent.width,
		            image.info.extent.height, image.info.resources.layers, image.info.resources.levels,
		            static_cast<uint32_t>(image.info.tile_mode), image.binding.is_target ? 1 : 0,
		            image.IsGpuModified() ? 1 : 0);
		std::fflush(stdout);
	}
	if (image.IsGpuModified()) {
		image.ClearGpuModified();
	}
	DeleteImage(id);
}

// The guest's bytes are all of the image: only sampled (no GPU write, target, storage or video-out use), without
// metadata, stencil or depth. Another view of its memory can be another image: each refreshes from those bytes (as
// the buffer cache holds them), a CPU write invalidates both (InvalidateCpuAliases), a GPU buffer write marks both.
bool TextureCache::GuestTexture(const Image& image) {
	return image.registered && !image.depth_id && !image.IsGpuModified() && !image.usage.storage &&
	       !image.usage.render_target && !image.usage.depth_target && !image.usage.video_out && !image.binding.is_target &&
	       !image.info.IsDepth() && !image.info.HasMetadata() && !image.info.HasStencil() && image.info.samples == 1;
}

bool TextureCache::GuestTextureRequest(BindingType type, const ImageInfo& info) {
	return type == BindingType::Texture && !info.IsDepth() && !info.HasMetadata() && !info.HasStencil() &&
	       info.samples == 1;
}

void TextureCache::NoteGuestAlias(const ImageInfo& requested, Image& kept) {
	++m_guest_aliases;
	kept.guest_alias = true;
	m_alias_insert   = true; // (FindImage marks the image it inserts)
	static std::atomic<uint32_t> reports {0};
	if (reports.fetch_add(1, std::memory_order_relaxed) < 32) {
		std::printf("TextureCache: guest texture alias addr=0x%llx size=0x%llx levels=%u layers=%u next to size=0x%llx "
		            "levels=%u layers=%u fmt=%u %ux%u\n",
		            static_cast<unsigned long long>(requested.data.address),
		            static_cast<unsigned long long>(requested.data.size), requested.resources.levels,
		            requested.resources.layers, static_cast<unsigned long long>(kept.info.data.size),
		            kept.info.resources.levels, kept.info.resources.layers, static_cast<uint32_t>(requested.guest_format),
		            requested.extent.width, requested.extent.height);
		std::fflush(stdout);
	}
}

// An image a write binding found: the guest-texture aliases at its address go (written, it no longer holds what they
// read from the guest's bytes).
void TextureCache::FreeGuestAliases(ImageId written) {
	const auto                address = m_slot_images[written].info.data.address;
	ImagePageTable::PageRange pages {};
	if (!ImagePageTable::TryGetPageRange(address, 1, pages)) return;
	ImageIds others;
	if (const auto* owners = m_image_page_table.Find(pages.first)) {
		owners->ForEach([&](ImageId id) {
			const auto* image = m_slot_images.try_get(id);
			if (id != written && image != nullptr && image->guest_alias && image->info.data.address == address &&
			    GuestTexture(*image)) {
				others.push_back(id);
			}
		});
	}
	for (const auto id: others) FreeImage(id, "guest-alias-written");
}

void TextureCache::TouchImage(Image& image) {
	if (auto* spec = Spec::Current()) { // (touched when the speculative translation is committed)
		// spec_touch_null_skip (under KYTY_SPECULATE=4): the null image
		// (GetNullImage: no guest memory, never registered) is not one its commit must find still resolved; recorded, its
		// commit always stopped ("images registered").
		if (kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 && !image.registered &&
		    image.info.data.address == 0 && image.info.data.size == 0)
			return;
		auto& touched = spec->touched_images;
		if (touched.empty() || touched.back().first != &image) touched.emplace_back(&image, image.serial);
		return;
	}
	if (image.registered) {
		m_lru_cache.Touch(image.lru_id, m_gc_tick);
	}
}

void TextureCache::MarkAsMaybeDirty(ImageId id, Image& image) {
	image.MarkMaybeCpuDirty();
	if (image.NeedsMaybeCpuHash()) {
		image.SetMaybeCpuHash(image.HashGuestEdges());
	}
	UntrackImage(id, "maybe-dirty");
}

namespace {

// KYTY_ASYNC_REPROTECT: the write protection of the pages TrackImage starts watching (again: the pages a refresh
// released) goes to the upload worker ahead of the upload's copies that read them whole (BufferCache::ImageProtectSink),
// is applied before any other read of them, and when the upload returns where nothing read them. In the frames that
// stream textures in, those protection calls took milliseconds of the render thread.
class DeferredImageProtects {
public:
	DeferredImageProtects(BufferCache& cache, PageManager& manager): m_cache(cache), m_manager(manager) {}
	DeferredImageProtects(const DeferredImageProtects&)            = delete;
	DeferredImageProtects& operator=(const DeferredImageProtects&) = delete;
	~DeferredImageProtects() { m_cache.ApplyImageProtects(); }

	template <class F>
	void Track(F&& track) {
		const bool defer = kyty_local_async_reprotect_mode.load(std::memory_order_relaxed) != 0;
		if (defer) PageManager::SetDeferredWriteProtectSink(m_cache.ImageProtectSink(m_manager));
		track();
		if (defer) PageManager::SetDeferredWriteProtectSink(nullptr);
	}

private:
	BufferCache& m_cache;
	PageManager& m_manager;
};

} // namespace

void TextureCache::TrackImage(ImageId id) {
	auto& image = m_slot_images[id];
	if (!image.registered) {
		return;
	}
	RetrackHoles(image);
	const auto image_begin = image.info.data.address;
	const auto image_end   = image.info.data.End();
	if (image_begin == image.track_addr && image_end == image.track_addr_end) {
		return;
	}
	if (!image.IsTracked()) {
		image.track_addr     = image_begin;
		image.track_addr_end = image_end;
		m_page_manager.UpdatePageWatchers<true>(image_begin, image.info.data.size);
		return;
	}
	if (image_begin < image.track_addr) {
		TrackImageHead(id);
	}
	if (image.track_addr_end < image_end) {
		TrackImageTail(id);
	}
}

void TextureCache::TrackImageHead(ImageId id) {
	auto& image = m_slot_images[id];
	if (!image.registered) {
		return;
	}
	const auto image_begin = image.info.data.address;
	if (image_begin == image.track_addr) {
		return;
	}
	if (!image.IsTracked() || image_begin > image.track_addr) {
		EXIT("TextureCache: invalid image head tracking range\n");
	}
	const auto size  = image.track_addr - image_begin;
	image.track_addr = image_begin;
	m_page_manager.UpdatePageWatchers<true>(image_begin, size);
}

void TextureCache::TrackImageTail(ImageId id) {
	auto& image = m_slot_images[id];
	if (!image.registered) {
		return;
	}
	const auto image_end = image.info.data.End();
	if (image_end == image.track_addr_end) {
		return;
	}
	if (!image.IsTracked() || image.track_addr_end > image_end) {
		EXIT("TextureCache: invalid image tail tracking range\n");
	}
	const auto address   = image.track_addr_end;
	const auto size      = image_end - address;
	image.track_addr_end = image_end;
	m_page_manager.UpdatePageWatchers<true>(address, size);
}

void TextureCache::UntrackImage(ImageId id, const char* why) {
	auto& image = m_slot_images[id];
	// (textura-final) Sin vigilancia entera, solo una subida entera la deja completa otra vez (y al irse, nada la tiene):
	// sus rangos finales dejan de serlo; descartados ya, es una perdida (se cuenta y el modo se para).
	TexturaFinal::ImagenSeVa(image.info.data.address, image.info.data.size, image.serial, why);
	if (SlowLog::Threshold() > 0.0 && image.IsTracked() && image.info.data.size >= PartialDirtyMinSize) {
		std::printf("[tsc %llu] UNTRACK %s addr=0x%llx size=0x%llx holes=%zu partial=%d\n",
		            static_cast<unsigned long long>(__rdtsc()), why,
		            static_cast<unsigned long long>(image.info.data.address),
		            static_cast<unsigned long long>(image.info.data.size), image.untracked_holes.size(),
		            image.IsPartiallyCpuDirty() ? 1 : 0);
	}
	// Unwatched pages no longer report writes: only a whole upload is complete again.
	image.DropPartialDirty();
	if (!image.IsTracked()) {
		return;
	}
	const auto address   = image.track_addr;
	const auto size      = image.track_addr_end - image.track_addr;
	image.track_addr     = 0;
	image.track_addr_end = 0;
	if (!image.untracked_holes.empty()) {
		const auto holes = std::move(image.untracked_holes);
		image.untracked_holes.clear();
		auto       cursor = address & ~(TRACKER_PAGE_SIZE - 1);
		const auto end    = (address + size + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
		for (const auto& [hole_begin, hole_end]: holes) {
			if (cursor < hole_begin) {
				m_page_manager.UpdatePageWatchers<false>(cursor, hole_begin - cursor);
			}
			cursor = std::max(cursor, hole_end);
		}
		if (cursor < end) {
			m_page_manager.UpdatePageWatchers<false>(cursor, end - cursor);
		}
		return;
	}
	if (size != 0) {
		m_page_manager.UpdatePageWatchers<false>(address, size);
	}
}

bool TextureCache::UntrackImagePages(Image& image, uint64_t begin, uint64_t end) {
	const auto tracked_begin = image.track_addr & ~(TRACKER_PAGE_SIZE - 1);
	const auto tracked_end =
	    (image.track_addr_end + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
	begin = std::max(begin, tracked_begin);
	end   = std::min(end, tracked_end);
	if (begin >= end) {
		return false;
	}
	bool released = false;
	auto cursor   = begin;
	for (const auto& [hole_begin, hole_end]: image.untracked_holes) {
		if (hole_end <= cursor) {
			continue;
		}
		if (hole_begin >= end) {
			break;
		}
		if (cursor < hole_begin) {
			m_page_manager.UpdatePageWatchers<false>(cursor, hole_begin - cursor);
			released = true;
		}
		cursor = std::max(cursor, hole_end);
	}
	if (cursor < end) {
		m_page_manager.UpdatePageWatchers<false>(cursor, end - cursor);
		released = true;
	}
	Image::AddRange(image.untracked_holes, begin, end);
	return released;
}

void TextureCache::RetrackHoles(Image& image) {
	if (image.untracked_holes.empty()) {
		return;
	}
	if (!image.IsTracked()) {
		EXIT("TextureCache: untracked image keeps page holes\n");
	}
	for (const auto& [hole_begin, hole_end]: image.untracked_holes) {
		m_page_manager.UpdatePageWatchers<true>(hole_begin, hole_end - hole_begin);
	}
	image.untracked_holes.clear();
}

void TextureCache::RetrackHoles(Image& image, uint64_t begin, uint64_t end) {
	if (image.untracked_holes.empty()) {
		return;
	}
	if (!image.IsTracked()) {
		EXIT("TextureCache: untracked image keeps page holes\n");
	}
	std::vector<std::pair<uint64_t, uint64_t>> kept;
	kept.reserve(image.untracked_holes.size() + 1);
	for (const auto& [hole_begin, hole_end]: image.untracked_holes) {
		const auto from = std::max(hole_begin, begin);
		const auto to   = std::min(hole_end, end);
		if (from >= to) {
			kept.emplace_back(hole_begin, hole_end);
			continue;
		}
		m_page_manager.UpdatePageWatchers<true>(from, to - from);
		if (hole_begin < from) kept.emplace_back(hole_begin, from);
		if (to < hole_end) kept.emplace_back(to, hole_end);
	}
	image.untracked_holes = std::move(kept);
}

void TextureCache::FinishRefresh(Image& image) {
	// Watch the released pages again before the image counts as clean.
	RetrackHoles(image);
	image.RefreshComplete();
}

bool TextureCache::PartialDirtyCandidate(const Image& image) {
	const auto& info = image.info;
	// Surface metadata (DCC of a color target) does not change how guest data uploads: the
	// whole-image path uploads the same subresources from the same guest bytes. A depth array
	// in a texture tile mode (the game's streamed shadow maps) uploads as a texture too; one
	// that uploads as a depth target takes the whole-image path at refresh (UploadImagePartial).
	return kyty_local_partial_image_dirty_mode.load(std::memory_order_relaxed) != 0 &&
	       info.data.size >= PartialDirtyCandidateSize && !image.depth_id &&
	       image.backing.image != nullptr && info.samples == 1 && !info.IsVolume() &&
	       !info.HasStencil() && info.metadata.compression == VideoOutCompression::Uncompressed;
}

// An image the GPU wrote stays GPU-owned outside the invalidated span: its other bytes are the GPU's, the span is
// uploaded from guest memory at the next use (RefreshImage -> InitializeImage takes the partial path; a depth array
// uploads whole layers, UploadDepthPartial; a target binding refreshes it before the GPU writes again), as on the
// console, where a CPU write or a remap replaces only those bytes. A whole-image invalidation uploaded everything from
// memory, which does not hold what the GPU rendered. The game's shadow-map pool (an 80-layer depth array, 320 MiB) lends
// its free layers to the texture streamer, which remaps one layer at a time and tiles textures into it from the CPU
// while shadows render into others: the whole array went to the GPU again every few seconds (100-270 ms frames) and the
// rendered layers were lost.
bool TextureCache::TakesPartialDirty(const Image& image) {
	const auto& info = image.info;
	// (With GPU buffer writes over known ranges of it too: a refresh uploads those with the dirty ranges, InitializeImage.
	// One written all over, or where not known, goes up whole anyway.)
	return PartialDirtyCandidate(image) && image.registered && image.IsTracked() &&
	       image.track_addr == info.data.address && image.track_addr_end == info.data.End() &&
	       image.CanTakePartialDirty() && !(image.IsBufferModified() && image.BufferModifiedRanges().empty()) &&
	       !image.IsStencilModified();
}

bool TextureCache::TryInvalidatePartial(Image& image, uint64_t address, uint64_t size,
                                        uint64_t granule) {
	const auto& info = image.info;
	if (!TakesPartialDirty(image)) {
		return false;
	}
	const auto base  = info.data.address;
	const auto first = std::max(address, base) - base;
	const auto last  = std::min(address + size, info.data.End()) - base;
	if (first >= last) {
		return false;
	}
	const auto granule_begin = base + first / granule * granule;
	const auto granule_end   = base + std::min(info.data.size, ((last - 1) / granule + 1) * granule);
	const auto page_begin = granule_begin & ~(TRACKER_PAGE_SIZE - 1);
	const auto page_end   = (granule_end + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
	// (textura-final) Los rangos finales que toca el redondeo (granulos de 1 MiB) no cambiaron: ni sucios ni sin vigilar
	// (sus bytes de RAM ya no estan; la imagen tiene los buenos). Los que toca la escritura misma dejan de ser finales.
	thread_local std::vector<std::pair<uint64_t, uint64_t>> resto;
	if (TexturaFinal::RestarExcepto(page_begin, page_end, address, address + size, TexturaFinal::Causa::Escrito, resto)) {
		bool released = false;
		for (const auto& [from, to]: resto) {
			const auto dirty_begin = std::max(from, base), dirty_end = std::min(to, info.data.End());
			if (dirty_begin < dirty_end) image.InvalidateCpuWritePartial(dirty_begin, dirty_end);
			released = UntrackImagePages(image, from, to) || released;
		}
		if (released) LiveCounters::Add(LiveCounters::PartialDirtyFaults);
		return true;
	}
	// The released pages are dirty wherever they hold image bytes.
	image.InvalidateCpuWritePartial(std::max(page_begin, base), std::min(page_end, info.data.End()));
	// Counted where it released pages only: a write fault into a granule already released (the fault being another
	// watcher's, a buffer's) marked it again and counted again (in a partial-dirty storm the counter then read about
	// the write faults' count).
	if (UntrackImagePages(image, page_begin, page_end)) {
		LiveCounters::Add(LiveCounters::PartialDirtyFaults);
	}
	return true;
}

void TextureCache::UntrackImageHead(ImageId id) {
	auto&      image = m_slot_images[id];
	const auto begin = image.info.data.address;
	if (!image.IsTracked() || begin < image.track_addr) {
		return;
	}
	if (!image.untracked_holes.empty()) {
		UntrackImage(id, "head");
		return;
	}
	const auto address = (begin + TRACKER_PAGE_SIZE) & ~(TRACKER_PAGE_SIZE - 1);
	const auto size    = address - begin;
	image.track_addr   = address;
	if (image.track_addr == image.track_addr_end) {
		MarkAsMaybeDirty(id, image);
	}
	if (size != 0) {
		m_page_manager.UpdatePageWatchers<false>(begin, size);
	}
}

void TextureCache::UntrackImageTail(ImageId id) {
	auto&      image = m_slot_images[id];
	const auto end   = image.info.data.End();
	if (!image.IsTracked() || image.track_addr_end < end) {
		return;
	}
	if (!image.untracked_holes.empty()) {
		UntrackImage(id, "tail");
		return;
	}
	const auto address   = end & ~(TRACKER_PAGE_SIZE - 1);
	const auto size      = end - address;
	image.track_addr_end = address;
	if (image.track_addr == image.track_addr_end) {
		MarkAsMaybeDirty(id, image);
	}
	if (size != 0) {
		m_page_manager.UpdatePageWatchers<false>(address, size);
	}
}

void TextureCache::TrackImageDownload(ImageId id, Image& image) {
	if (m_readback_linear_images && !image.info.IsTiled() && !image.info.data.Empty()) {
		if (!image.IsGpuModified()) {
			EXIT("TextureCache: cannot enroll a non-GPU-owned image for download\n");
		}
		m_download_images.insert(id);
	}
}

void TextureCache::MarkImageGranules(uint64_t address, uint64_t size) const {
	if (size == 0 || address >= ImageGranuleSpace) return;
	if (m_image_granules.empty()) m_image_granules.assign((ImageGranuleSpace >> ImageGranuleBits) / 64, 0);
	const uint64_t last = (std::min(address + size, ImageGranuleSpace) - 1) >> ImageGranuleBits;
	for (uint64_t g = address >> ImageGranuleBits; g <= last; ++g) m_image_granules[g >> 6] |= uint64_t {1} << (g & 63);
}

bool TextureCache::MayHaveImages(uint64_t address, uint64_t size) const {
	if (m_image_granule_releases > 4096 && kyty_local_image_granules_mode.load(std::memory_order_relaxed) != 0) {
		// Released images leave their bits; rebuild from the registered ones.
		std::fill(m_image_granules.begin(), m_image_granules.end(), 0);
		m_slot_images.ForEach([&](ImageId, const Image& image) {
			if (image.registered) MarkImageGranules(image.info.data.address, image.info.data.size);
		});
		m_image_granule_releases = 0;
	}
	return MayHaveImagesRead(address, size);
}

bool TextureCache::MayHaveImagesRead(uint64_t address, uint64_t size) const {
	if (kyty_local_image_granules_mode.load(std::memory_order_relaxed) == 0 || m_image_granule_releases > 4096 ||
	    size == 0 || address >= ImageGranuleSpace || size > ImageGranuleSpace - address)
		return true;
	const uint64_t last = (address + size - 1) >> ImageGranuleBits;
	for (uint64_t g = address >> ImageGranuleBits; g <= last;) {
		const uint64_t bit  = g & 63;
		const uint64_t span = std::min<uint64_t>(64 - bit, last - g + 1);
		const uint64_t mask = (span == 64 ? ~uint64_t {0} : (uint64_t {1} << span) - 1) << bit;
		if ((m_image_granules[g >> 6] & mask) != 0) return true;
		g += span;
	}
	return false;
}

TextureCache::ImageIds TextureCache::FindImagesInRegion(uint64_t address, uint64_t size,
                                                        bool page_overlap) const {
	ImagePageTable::PageRange pages {};
	if (!ImagePageTable::TryGetPageRange(address, size, pages)) {
		return {};
	}
	// (Mode 4: a shared holder writes neither the query epochs nor the granules (MayHaveImagesRead: no rebuild, true while
	// one is due): the same ids in the same order (each at its first page), duplicates dropped by a search of the result
	// instead of the epoch (an image's overlap is the same from every page).)
	if (m_lock.SharedMode() && TextureCacheLock::HeldSharedHere()) {
		if (!MayHaveImagesRead(address, size)) return {};
		ImageIds result;
		for (size_t page = pages.first; page < pages.last_exclusive; ++page) {
			const auto* owners = m_image_page_table.Find(page);
			if (owners == nullptr) continue;
			owners->ForEach([&](ImageId id) {
				const auto* image = m_slot_images.try_get(id);
				if (image == nullptr) return;
				for (const ImageId seen: result)
					if (seen == id) return;
				if (image->Overlaps(address, size, page_overlap)) result.push_back(id);
			});
		}
		return result;
	}
	if (!MayHaveImages(address, size)) {
		return {};
	}

	uint32_t query_epoch = ++m_image_query_epoch;
	if (query_epoch == 0) {
		m_slot_images.ForEach([](ImageId, const Image& image) { image.query_epoch = 0; });
		query_epoch = ++m_image_query_epoch;
	}

	ImageIds result;
	for (size_t page = pages.first; page < pages.last_exclusive; ++page) {
		const auto* owners = m_image_page_table.Find(page);
		if (owners == nullptr) {
			continue;
		}
		owners->ForEach([&](ImageId id) {
			auto* image = m_slot_images.try_get(id);
			if (image == nullptr) {
				return;
			}
			if (image->query_epoch == query_epoch) {
				return;
			}
			image->query_epoch = query_epoch;
			if (image->Overlaps(address, size, page_overlap)) {
				result.push_back(id);
			}
		});
	}
	return result;
}

ImageId TextureCache::GetNullImage(const ImageDesc& desc) {
	// The view's type needs an image of that type (NullTextureDesc: 1D, 2D or 3D).
	const auto type = desc.info.type == Prospero::ImageType::kColor1D || desc.info.type == Prospero::ImageType::kColor3D
	                      ? desc.info.type
	                      : Prospero::ImageType::kColor2D;
	const auto key  = std::pair {desc.info.pixel_format, type};
	if (const auto found = m_null_images.find(key); found != m_null_images.end()) {
		return found->second;
	}
	ImageInfo info {};
	info.pixel_format    = desc.info.pixel_format;
	info.guest_format    = desc.info.guest_format;
	info.type            = type;
	info.extent          = {1, 1, 1};
	info.resources       = {1, 1};
	info.pitch           = 1;
	info.bytes_per_block = std::max(desc.info.bytes_per_block, 1u);
	info.samples         = 1;
	info.tile_mode       = Prospero::TileMode::kLinear;
	info.mip_layout[0]   = {0, info.bytes_per_block, 1, 1};
	const auto id        = InsertImage(info);
	m_null_images.emplace(key, id);
	return id;
}

bool TextureCache::ViewFitsImage(const ImageDesc& desc) {
	const auto& view      = desc.view_info;
	const auto& resources = desc.info.resources;
	return view.level_count != 0 && view.layer_count != 0 && view.base_level < resources.levels &&
	       view.level_count <= resources.levels - view.base_level &&
	       (desc.info.IsVolume() ||
	        (view.base_layer < resources.layers && view.layer_count <= resources.layers - view.base_layer));
}

void TextureCache::ValidateImageDesc(const ImageDesc& desc) const {
	ImageOps::Validate(desc.info);
	if (desc.view_info.format == vk::Format::eUndefined || !ViewFitsImage(desc)) {
		EXIT("TextureCache: invalid image view description\n");
	}
	if (desc.type == BindingType::DepthTarget && !IsSupportedDepthTargetFormat(desc.info)) {
		EXIT("TextureCache: unsupported depth image description\n");
	}
	if (desc.type == BindingType::VideoOut && !IsSupportedVideoOutFormat(desc.info)) {
		EXIT("TextureCache: unsupported video-out image description\n");
	}
	if (desc.type == BindingType::VideoOut &&
	    desc.info.metadata.compression == VideoOutCompression::Unsupported) {
		EXIT("TextureCache: unsupported compressed video-out description\n");
	}
}

void TextureCache::PrepareImageCopy(Image& image) {
	if (image.IsCpuDirty()) {
		FinishRefresh(image);
	}
}

void TextureCache::RefreshCopySource(ImageId id) {
	auto& image = m_slot_images[id];
	RefreshImage(id);
	if (image.IsDefinitelyCpuDirty()) {
		EXIT("TextureCache: image copy source remained CPU-dirty after refresh\n");
	}
}

bool TextureCache::CopyD16(Image& destination, Image& source) {
	const bool source_depth      = source.info.IsDepth();
	const bool destination_depth = destination.info.IsDepth();
	if (source_depth == destination_depth) {
		return false;
	}
	auto&      depth          = source_depth ? source : destination;
	auto&      color          = source_depth ? destination : source;
	const auto transfer_bytes = DepthAspectTransferBytes(depth.backing.format);
	if (depth.info.bytes_per_block != sizeof(uint16_t) ||
	    color.info.bytes_per_block != sizeof(uint16_t) || transfer_bytes != sizeof(uint32_t)) {
		return false;
	}
	EXIT_IF(source.backing.samples != 1 || destination.backing.samples != 1 ||
	        source.info.resources.levels != 1 || destination.info.resources.levels != 1 ||
	        source.info.extent != destination.info.extent ||
	        source.info.resources.layers != destination.info.resources.layers);

	const auto     layers = depth.info.resources.layers;
	const uint64_t depth_slice =
	    static_cast<uint64_t>(depth.info.pitch) * depth.info.extent.height * transfer_bytes;
	const uint64_t color_slice =
	    static_cast<uint64_t>(color.info.pitch) * color.info.extent.height * sizeof(uint16_t);
	EXIT_IF(layers == 0 || depth_slice > UINT64_MAX / layers || color_slice > UINT64_MAX / layers);
	const auto                       depth_size = depth_slice * layers;
	const auto                       color_size = color_slice * layers;
	std::vector<vk::BufferImageCopy> depth_copies(layers);
	std::vector<vk::BufferImageCopy> color_copies(layers);
	for (uint32_t layer = 0; layer < layers; layer++) {
		depth_copies[layer].bufferOffset      = depth_slice * layer;
		depth_copies[layer].bufferRowLength   = depth.info.pitch;
		depth_copies[layer].bufferImageHeight = depth.info.extent.height;
		depth_copies[layer].imageSubresource  = {vk::ImageAspectFlagBits::eDepth, 0, layer, 1};
		depth_copies[layer].imageExtent       = depth.info.extent;
		color_copies[layer].bufferOffset      = color_slice * layer;
		color_copies[layer].bufferRowLength   = color.info.pitch;
		color_copies[layer].bufferImageHeight = color.info.extent.height;
		color_copies[layer].imageSubresource  = {vk::ImageAspectFlagBits::eColor, 0, layer, 1};
		color_copies[layer].imageExtent       = color.info.extent;
	}

	auto                         depth_buffer = m_tiler.GetScratchBuffer(depth_size);
	auto                         color_buffer = m_tiler.GetScratchBuffer(color_size);
	const TileManager::D16Layout promote_layout {
	    .width               = depth.info.extent.width,
	    .height              = depth.info.extent.height,
	    .layers              = layers,
	    .source_row_stride   = static_cast<uint64_t>(color.info.pitch) * sizeof(uint16_t),
	    .target_row_stride   = static_cast<uint64_t>(depth.info.pitch) * transfer_bytes,
	    .source_slice_stride = color_slice,
	    .target_slice_stride = depth_slice,
	};
	const bool d32 = DepthAspectTransferFormat(depth.backing.format) == vk::Format::eD32Sfloat;
	if (source_depth) {
		source.Download(depth_copies, depth_buffer.buffer, depth_buffer.offset, depth_buffer.size);
		m_tiler.ConvertD16(depth_buffer, color_buffer, TileManager::D16Direction::Demote, d32,
		                   {.width               = promote_layout.width,
		                    .height              = promote_layout.height,
		                    .layers              = promote_layout.layers,
		                    .source_row_stride   = promote_layout.target_row_stride,
		                    .target_row_stride   = promote_layout.source_row_stride,
		                    .source_slice_stride = promote_layout.target_slice_stride,
		                    .target_slice_stride = promote_layout.source_slice_stride});
		destination.Upload(color_copies, color_buffer.buffer, color_buffer.offset,
		                   color_buffer.size);
	} else {
		source.Download(color_copies, color_buffer.buffer, color_buffer.offset, color_buffer.size);
		m_tiler.ConvertD16(color_buffer, depth_buffer, TileManager::D16Direction::Promote, d32,
		                   promote_layout);
		destination.Upload(depth_copies, depth_buffer.buffer, depth_buffer.offset,
		                   depth_buffer.size);
	}
	return true;
}

void TextureCache::CopyImage(ImageId destination_id, ImageId source_id) {
	RefreshCopySource(source_id);
	auto& destination = m_slot_images[destination_id];
	auto& source      = m_slot_images[source_id];
	TrackImage(destination_id);
	if (source.backing.samples != destination.backing.samples) {
		EXIT("TextureCache: cannot issue an unequal-sample image copy\n");
	}
	PrepareImageCopy(destination);
	if (source.IsBufferModified()) {
		if (source.info.data == destination.info.data) {
			destination.MarkBufferModified();
		}
		return;
	}
	const bool source_depth = source.info.IsDepth();
	const bool dest_depth   = destination.info.IsDepth();
	const bool direct_copy =
	    source.backing.format == destination.backing.format ||
	    (!source_depth && !dest_depth &&
	     vk::blockSize(source.backing.format) == vk::blockSize(destination.backing.format));
	if (direct_copy) {
		destination.CopyImage(source);
	} else if (!CopyD16(destination, source)) {
		if (source.backing.samples != 1 || destination.backing.samples != 1) {
			EXIT("TextureCache: cross-format multisample image copy is unsupported\n");
		}
		auto& copy_buffer = m_buffer_cache.GetUtilityBuffer(MemoryUsage::DeviceLocal);
		destination.CopyImageWithBuffer(source, copy_buffer);
	}
	if (source.IsGpuModified()) {
		destination.MarkGpuModified();
	}
	destination.ClearBufferModified();
}

void TextureCache::CopyImageMip(ImageId destination_id, ImageId source_id, uint32_t mip,
                                uint32_t layer) {
	RefreshCopySource(source_id);
	auto& destination = m_slot_images[destination_id];
	auto& source      = m_slot_images[source_id];
	TrackImage(destination_id);
	if (source.IsBufferModified() || source.backing.samples != destination.backing.samples) {
		EXIT("TextureCache: invalid mip-copy ownership or sample count\n");
	}
	destination.CopyMip(source, mip, layer);
	if (source.IsGpuModified()) {
		destination.MarkGpuModified();
	}
}

static bool GrowImageToLayers(ImageInfo& info, uint32_t layers) {
	const auto current = info.resources.layers;
	if (info.resources.levels != 1 || current == 0 || layers <= current ||
	    info.mip_layout[0].offset != 0 || info.mip_layout[0].size != info.data.size) {
		return false;
	}
	const auto stretch = [&](GuestRange& range) {
		if (range.Empty()) {
			return true;
		}
		if (range.size % current != 0 || range.size / current > UINT64_MAX / layers) {
			return false;
		}
		range.size = range.size / current * layers;
		return true;
	};
	auto grown = info;
	if (!stretch(grown.data) || !stretch(grown.stencil) || !stretch(grown.metadata.range)) {
		return false;
	}
	grown.mip_layout[0].size = grown.data.size;
	grown.resources.layers   = layers;
	info                     = grown;
	return true;
}

// KYTY_CUBE_SHADOW_FIX (on unless 0; from todojuegos67-bot/kytyps5, GPL-2): a layered shadow pool the GPU rendered
// (the 384x384x360 D16 cube pool, written as R16 storage by a compute pass and then sampled with a depth compare again)
// switches depth <-> colour with a full copy both ways. The image it leaves stayed parked one flip only: the next
// switch, seconds later in a burst of them, made a new 135 MiB image (and its views) each time. Now the one it leaves
// stays parked as its twin for CubeTwinKeep collector runs (taken back at the next switch, copied over whole as before;
// freed first when video memory runs short, and with its memory). Contents as before: only the image's lifetime.
static bool CubeShadowFixOn() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_CUBE_SHADOW_FIX");
		return value == nullptr || value[0] != '0';
	}();
	return on;
}
static constexpr uint64_t CubeTwinKeep = 1800;

ImageId TextureCache::ResolveDepthOverlap(const ImageInfo& requested, BindingType binding,
                                          ImageId cached_id) {
	auto& cached = m_slot_images[cached_id];
	if (!cached.info.IsDepth() && !requested.IsDepth()) {
		return {};
	}
	const bool stencil_match = requested.HasStencil() == cached.info.HasStencil();
	const bool bpp_match     = requested.bytes_per_block == cached.info.bytes_per_block;
	// PPSA04264
	const bool raw_d16_texture =
	    binding == BindingType::Texture && cached.info.IsDepth() &&
	    cached.info.guest_format == Prospero::BufferFormat::k16UNorm &&
	    requested.guest_format == Prospero::BufferFormat::k16UInt &&
	    requested.pixel_format == vk::Format::eR16Uint && cached.backing.samples == 1 &&
	    requested.samples == 1 && requested.data == cached.info.data &&
	    requested.extent == cached.info.extent && requested.resources == cached.info.resources &&
	    requested.type == cached.info.type && requested.pitch == cached.info.pitch &&
	    requested.tile_mode == cached.info.tile_mode && !requested.HasStencil() &&
	    !cached.info.HasStencil() && !requested.HasMetadata() && !cached.info.HasMetadata();
	// PPSA04264
	const bool retain_cached_layout =
	    requested.samples == 1 && cached.info.samples == 1 && cached.backing.samples == 1 &&
	    requested.bytes_per_block == cached.info.bytes_per_block &&
	    requested.data.address == cached.info.data.address &&
	    requested.data.size < cached.info.data.size && requested.extent == cached.info.extent &&
	    requested.resources.levels == 1 && cached.info.resources.levels == 1 &&
	    requested.resources.layers != 0 && cached.info.resources.layers != 0 &&
	    requested.resources.layers < cached.info.resources.layers &&
	    requested.type == cached.info.type && requested.pitch == cached.info.pitch &&
	    requested.tile_mode == cached.info.tile_mode && requested.mip_layout[0].offset == 0 &&
	    cached.info.mip_layout[0].offset == 0 &&
	    requested.mip_layout[0].size == requested.data.size &&
	    cached.info.mip_layout[0].size == cached.info.data.size &&
	    requested.data.size % requested.resources.layers == 0 &&
	    cached.info.data.size % cached.info.resources.layers == 0 &&
	    requested.data.size / requested.resources.layers ==
	        cached.info.data.size / cached.info.resources.layers &&
	    !requested.HasStencil() && !cached.info.HasStencil() && !requested.HasMetadata() &&
	    !cached.info.HasMetadata();
	bool recreate = !cached.info.resources.Contains(requested.resources);
	switch (binding) {
		case BindingType::Texture:
			recreate |= requested.IsDepth() && !cached.info.IsDepth();
			recreate |= raw_d16_texture;
			break;
		case BindingType::Storage: recreate |= cached.info.IsDepth(); break;
		case BindingType::RenderTarget: recreate |= cached.info.IsDepth(); break;
		case BindingType::DepthTarget:
			recreate |= !cached.info.IsDepth();
			recreate |= cached.info.IsDepth() && !(stencil_match && bpp_match);
			break;
		case BindingType::VideoOut: recreate |= cached.info.IsDepth(); break;
	}
	if (!recreate) {
		return cached_id;
	}
	LiveCounters::Add(LiveCounters::DepthOverlaps);
	LiveCounters::Add(LiveCounters::DepthOverlapBytes, cached.info.data.size);
	// (KYTY_CUBE_SHADOW_FIX: a layered depth/colour pool the GPU rendered, before the refresh.)
	const bool twin_pool = CubeShadowFixOn() && cached.IsGpuModified() && cached.info.resources.layers > 1 &&
	                       cached.info.resources.levels == 1 && cached.backing.samples == 1;
	RefreshImage(cached_id);
	auto info = requested;
	if (retain_cached_layout) {
		info.data       = cached.info.data;
		info.resources  = cached.info.resources;
		info.mip_layout = cached.info.mip_layout;
	} else if (cached.info.resources.layers > requested.resources.layers) {
		// Extend only a layout whose byte ranges can actually be grown. Mip and
		// layer counts are independent capacities, not a lexicographic maximum;
		// importing cached mip counts would leave the requested layout invalid.
		(void)GrowImageToLayers(info, cached.info.resources.layers);
	}
	info.htile_clear_mask = 0;
	auto replacement_id   = TakeParkedImage(info);
	if (!replacement_id) replacement_id = InsertImage(info);
	auto& replacement = m_slot_images[replacement_id];
	replacement.usage         = cached.usage;
	if (cached.binding.is_bound || cached.binding.is_target) {
		cached.binding.needs_rebind = true;
	}
	if (cached.backing.samples == replacement.backing.samples) {
		if (!cached.info.resources.Contains(info.resources)) {
			// A copy covers only common subresources. Seed newly added layers/mips
			// from their guest backing before retaining the existing native contents.
			InitializeImage(replacement_id);
		}
		const bool copy_supported =
		    cached.backing.samples == 1 || cached.backing.format == replacement.backing.format ||
		    (!cached.info.IsDepth() && !replacement.info.IsDepth() &&
		     ImageViewOps::FormatsCompatible(cached.backing.format, replacement.backing.format));
		if (copy_supported) {
			CopyImage(replacement_id, cached_id);
		} else {
			LOGF_COLOR(Log::Color::BrightYellow,
			           "TextureCache: unsupported cross-format multisample depth copy\n");
		}
	} else if (cached.backing.samples == 1 && replacement.backing.samples > 1 &&
	           replacement.info.IsDepth()) {
		RefreshCopySource(cached_id);
		if (cached.IsBufferModified() || cached.IsDefinitelyCpuDirty()) {
			EXIT("TextureCache: multisample depth conversion source is not native-current\n");
		}
		PrepareImageCopy(replacement);
		m_blit_helper.ReinterpretColorAsMsDepth(cached, replacement);
		CommitGpuWrite(replacement);
	} else {
		LOGF_COLOR(Log::Color::BrightYellow,
		           "TextureCache: unsupported unequal-sample depth overlap copy (%u -> %u)\n",
		           cached.backing.samples, replacement.backing.samples);
	}
	// The replacement covers the same guest bytes: it takes over the watch on their pages. Freeing
	// dropped it and the replacement's first use set it again, two page-watcher passes over the whole
	// range (a 135 MiB shadow-map array switching between depth and colour: ~10 ms each).
	if (cached.IsTracked() && !replacement.IsTracked() && replacement.info.data.address == cached.info.data.address &&
	    replacement.info.data.size == cached.info.data.size) {
		replacement.track_addr      = cached.track_addr;
		replacement.track_addr_end  = cached.track_addr_end;
		replacement.untracked_holes = std::move(cached.untracked_holes);
		cached.untracked_holes.clear();
		cached.track_addr     = 0;
		cached.track_addr_end = 0;
	}
	const bool keep_twin = twin_pool && (cached.info.IsDepth() || replacement.info.IsDepth()) &&
	                       replacement.info.resources.layers == cached.info.resources.layers &&
	                       replacement.info.data == cached.info.data;
	if (keep_twin) Parpadeos::Nota(Parpadeos::CubeShadowFix);
	ParkImage(cached_id, keep_twin ? CubeTwinKeep : 1);
	return replacement_id;
}

// (FreeImage's, but parked: TakeParkedImage takes it back for its description; the collector retires it `keep` flips
// on.)
void TextureCache::ParkImage(ImageId id, uint64_t keep) {
	auto& image = m_slot_images[id];
	if (image.IsGpuModified()) {
		image.ClearGpuModified();
	}
	const auto address = image.info.data.address;
	if (!DetachImage(id)) return;
	auto& parked = m_parked[address];
	if (parked.id) RetireImage(parked.id);
	parked = {id, m_gc_tick, keep};
}

// An image a depth overlap parked at `info`'s memory made for the same Vulkan image (all of its description but the
// metadata, which ImageInfo leaves out of the Vulkan image): as InsertImage's new one, registered again.
ImageId TextureCache::TakeParkedImage(const ImageInfo& info) {
	const auto parked = m_parked.find(info.data.address);
	if (parked == m_parked.end()) return {};
	auto*       image = m_slot_images.try_get(parked->second.id);
	const auto& held  = image != nullptr ? image->info : info;
	if (image == nullptr || image->registered || image->recorte != 0 || !(held.data == info.data) || !(held.stencil == info.stencil) ||
	    held.pixel_format != info.pixel_format || held.guest_format != info.guest_format || held.type != info.type ||
	    held.extent != info.extent || held.resources != info.resources || held.pitch != info.pitch ||
	    held.bytes_per_block != info.bytes_per_block || held.samples != info.samples || held.tile_mode != info.tile_mode ||
	    held.bgra16 != info.bgra16 || held.mip_layout != info.mip_layout || info.data.Empty())
		return {};
	const auto id = parked->second.id;
	m_parked.erase(parked);
	image->PrepareReuse(info);
	RegisterImage(id);
	return id;
}

TextureCache::OverlapResult TextureCache::ResolveOverlap(const ImageInfo& requested,
                                                         BindingType binding, ImageId cached_id,
                                                         ImageId merged_id) {
	auto owner = m_slot_images.try_get(cached_id);
	if (owner == nullptr) {
		return {merged_id};
	}
	auto&      cached       = *owner;
	// (vram-recorte) A trimmed image is never a copy source, an expanded or parked image, nor another request's container:
	// it goes (its guest memory holds all of it: only sampled, never GPU-written). For a write's request (a target, storage)
	// its address is never trimmed again; another sampled view's lets it be (each one finds its own exact image after).
	if (cached.recorte != 0) [[unlikely]] {
		if (CommandScheduler::ThreadRecorder() != nullptr) throw CommandScheduler::RecorderRefusal {"vram-recorte"};
		m_recorte.stats.conflicts++;
		m_recorte.stats.w_conflicts++;
		if (binding != BindingType::Texture) m_recorte.NoConflict(cached.info.data.address);
		if (cached.binding.is_bound || cached.binding.is_target) cached.binding.needs_rebind = true; // (as ExpandImage)
		FreeImage(cached_id, "vram-recorte-solape");
		return {merged_id};
	}
	const auto current_frame = m_frame.load(std::memory_order_relaxed);
	const bool safe_to_delete =
	    current_frame - std::min(current_frame, cached.frame_accessed_last) > NumFramesBeforeRemoval;

	if (requested.data.address == cached.info.data.address) {
		const uint32_t requested_block = requested.bytes_per_block * requested.samples;
		const uint32_t cached_block    = cached.info.bytes_per_block * cached.info.samples;
		if (requested.BlockExtent() != cached.info.BlockExtent() ||
		    requested_block != cached_block) {
			if (safe_to_delete) {
				FreeImage(cached_id, "same-address-extent");
			}
			return {merged_id};
		}

		if (const auto depth_id = ResolveDepthOverlap(requested, binding, cached_id)) {
			return {depth_id};
		}
		if (const auto texel_id = ResolveBlockTexelOverlap(requested, cached_id)) {
			return {texel_id};
		}
		// (KYTY_BLOCK_CLASS_OVERLAP_REPLACE: of the other block class and not its texels or blocks, the cached image does
		// not hold the requested one's bytes: the checks below would return it for it, as a view of another format.)
		if (requested.IsBlock() != cached.info.IsBlock() && BlockClassOverlapReplaceOn()) {
			// (A compressed request over texels: ExpandImage copies the levels both hold, whichever has more.)
			const char* why = requested.IsBlock() ? BlockTexelRefusal(cached.info, requested, true)
			                                      : BlockTexelRefusal(requested, cached.info);
			// (Both only sampled: an image of its own beside the other, as other sampled views of one allocation in
			// shapes neither holds are; a write binding at the address frees the other, FreeGuestAliases.)
			if (why != nullptr && GuestTextureRequest(binding, requested) && GuestTexture(cached)) {
				NoteGuestAlias(requested, cached);
				return {merged_id};
			}
			if (why != nullptr) {
				ReplaceBlockClassOverlap(requested, cached_id, why);
				return {merged_id};
			}
		}
		if (requested.IsBlock() && !cached.info.IsBlock()) {
			return {ExpandImage(requested, cached_id)};
		}
		if (requested.data.size == cached.info.data.size &&
		    (requested.IsVolume() || cached.info.IsVolume())) {
			return {ExpandImage(requested, cached_id)};
		}
		// Equal pitch does not imply equal mip placement: a changed extent can move
		// a level into or out of the mip tail. These are separate guest layouts.
		if (requested.tile_mode != cached.info.tile_mode ||
		    (requested.resources == cached.info.resources &&
		     requested.mip_layout != cached.info.mip_layout)) {
			if (safe_to_delete) {
				FreeImage(cached_id, "same-address-layout");
			}
			return {merged_id};
		}
		// PPSA08394
		if (requested.data.size == cached.info.data.size &&
		    requested.resources == cached.info.resources && requested.type == cached.info.type &&
		    requested.extent.width > cached.info.extent.width &&
		    requested.extent.height >= cached.info.extent.height &&
		    requested.extent.depth >= cached.info.extent.depth &&
		    ImageViewOps::FormatsCompatible(cached.info.pixel_format, requested.pixel_format)) {
			return {ExpandImage(requested, cached_id)};
		}
		if (requested.pixel_format != cached.info.pixel_format ||
		    requested.data.size <= cached.info.data.size) {
			const auto result_id = merged_id ? merged_id : cached_id;
			const auto result    = m_slot_images.try_get(result_id);
			return {result != nullptr && ImageViewOps::FormatsCompatible(result->info.pixel_format,
			                                                             requested.pixel_format)
			            ? result_id
			            : ImageId {}};
		}
		if (requested.type == cached.info.type && !cached.info.resources.Contains(requested.resources)) {
			// (A sampled view of a guest texture in a shape it does not hold, and the expanded image would not hold the
			// texture's own: an image of its own, GuestTexture. One holding it replaces it as before.)
			if (GuestTextureRequest(binding, requested) && GuestTexture(cached) &&
			    !requested.resources.Contains(cached.info.resources)) {
				NoteGuestAlias(requested, cached);
				return {merged_id};
			}
			return {ExpandImage(requested, cached_id)};
		}
		EXIT("TextureCache: unresolvable equal-address image overlap, address=0x%016" PRIx64
		     " requested=%ux%u "
		     "cached=%ux%u requested_size=0x%016" PRIx64 " cached_size=0x%016" PRIx64
		     " type=%u/%u tile=%u/%u\n",
		     requested.data.address, requested.resources.levels, requested.resources.layers,
		     cached.info.resources.levels, cached.info.resources.layers, requested.data.size,
		     cached.info.data.size, static_cast<uint32_t>(requested.type),
		     static_cast<uint32_t>(cached.info.type), static_cast<uint32_t>(requested.tile_mode),
		     static_cast<uint32_t>(cached.info.tile_mode));
	}

	if (requested.data.address > cached.info.data.address) {
		const int32_t mip = requested.MipOf(cached.info);
		if (mip >= 0) {
			const int32_t layer = requested.SliceOf(cached.info, mip);
			if (layer >= 0) {
				return {cached_id, mip, layer};
			}
		}
		if (safe_to_delete) {
			if (SlowLog::Threshold() > 0.0 && cached.info.data.size >= PartialDirtyMinSize) {
				std::printf("[tsc %llu] OVERLAP-FREE requested=0x%llx+0x%llx fmt=%u %ux%u cached=0x%llx+0x%llx "
				            "fmt=%u %ux%u idle_frames=%llu gpu=%d target=%d\n",
				            static_cast<unsigned long long>(__rdtsc()),
				            static_cast<unsigned long long>(requested.data.address),
				            static_cast<unsigned long long>(requested.data.size),
				            static_cast<uint32_t>(requested.guest_format), requested.extent.width,
				            requested.extent.height, static_cast<unsigned long long>(cached.info.data.address),
				            static_cast<unsigned long long>(cached.info.data.size),
				            static_cast<uint32_t>(cached.info.guest_format), cached.info.extent.width,
				            cached.info.extent.height,
				            static_cast<unsigned long long>(current_frame - std::min(current_frame, cached.frame_accessed_last)),
				            cached.IsGpuModified() ? 1 : 0, cached.binding.is_target ? 1 : 0);
			}
			FreeImage(cached_id, "overlap-after");
		}
		return {};
	}

	const int32_t mip = cached.info.MipOf(requested);
	if (mip >= 0) {
		const int32_t layer = cached.info.SliceOf(requested, mip);
		if (layer >= 0) {
			if (cached.binding.is_target) {
				cached.binding.needs_rebind = true;
				if (merged_id) {
					auto& merged = m_slot_images[merged_id];
					if (!merged.binding.is_target) ++merged.validity;
					merged.binding.is_target = true;
				}
				FreeImage(cached_id, "overlap-target-mip");
				return {merged_id};
			}
			if (merged_id) {
				CopyImageMip(merged_id, cached_id, static_cast<uint32_t>(mip),
				             static_cast<uint32_t>(layer));
				FreeImage(cached_id, "overlap-copy-mip");
			}
		}
	}
	return {merged_id};
}

// The blocks of a block-compressed image as an uncompressed image of them: the same tiling, element grid (BlockExtent,
// bytes per block: ResolveOverlap's checks before) and placement of the levels both hold. The game's GPU block
// compressors write BC textures so (Demon's Souls' character creation: each head preset's face, composited and then
// compressed to BC3 / BC7 2048x2048 by CS 55d35da67c9a387a / b59223a986bb112e through R32G32B32A32_UINT 512x512 storage
// views of the textures' bytes). Vulkan views of one image cannot be that over more than a level, so the requested form
// is an image of its own made from the other's contents, and the other is parked (ExpandImage takes it back the other
// way, with the texels' contents). Before, the storage view was an image of its own made from the guest's bytes and the
// compressed texture kept its old contents: faces showed the previous preset's makeup, tattoos or stale bytes.
const char* TextureCache::BlockTexelRefusal(const ImageInfo& texels, const ImageInfo& blocks, bool common_levels) {
	if (texels.IsBlock() || !blocks.IsBlock()) return "block class";
	if (texels.IsDepth() || blocks.IsDepth() || texels.samples != 1 || blocks.samples != 1) return "depth or samples";
	if (texels.tile_mode != blocks.tile_mode) return "tiling";
	if (texels.type != blocks.type || texels.IsVolume()) return "type";
	if (texels.resources.layers != blocks.resources.layers) return "layers";
	if (texels.HasMetadata() || blocks.HasMetadata() || texels.HasStencil() || blocks.HasStencil())
		return "metadata or stencil";
	const uint32_t levels =
	    common_levels ? std::min(texels.resources.levels, blocks.resources.levels) : texels.resources.levels;
	if ((!common_levels && texels.resources.levels > blocks.resources.levels) || levels > texels.mip_layout.size() ||
	    levels > blocks.mip_layout.size())
		return "levels";
	for (uint32_t level = 0; level < levels; ++level) {
		if (texels.mip_layout[level].offset != blocks.mip_layout[level].offset ||
		    texels.mip_layout[level].size != blocks.mip_layout[level].size)
			return "level placement";
	}
	return nullptr;
}

ImageId TextureCache::ResolveBlockTexelOverlap(const ImageInfo& requested, ImageId cached_id) {
	if (BlockTexelRefusal(requested, m_slot_images[cached_id].info) != nullptr) return {};
	RefreshCopySource(cached_id);
	auto texel_id = TakeParkedImage(requested);
	if (!texel_id) texel_id = InsertImage(requested);
	auto& texels = m_slot_images[texel_id];
	auto& blocks = m_slot_images[cached_id];
	texels.usage = blocks.usage;
	if (blocks.binding.is_bound || blocks.binding.is_target) {
		blocks.binding.needs_rebind = true;
	}
	InitializeImage(texel_id);
	CopyImage(texel_id, cached_id);
	ParkImage(cached_id);
	static std::atomic<uint32_t> reports {0};
	if (reports.fetch_add(1, std::memory_order_relaxed) < 8) {
		std::printf("TextureCache: 0x%llx+0x%llx as the texels of its blocks (fmt %u %ux%u levels %u from fmt %u %ux%u "
		            "levels %u)\n",
		            static_cast<unsigned long long>(requested.data.address),
		            static_cast<unsigned long long>(requested.data.size), static_cast<uint32_t>(requested.guest_format),
		            requested.extent.width, requested.extent.height, requested.resources.levels,
		            static_cast<uint32_t>(m_slot_images[cached_id].info.guest_format),
		            m_slot_images[cached_id].info.extent.width, m_slot_images[cached_id].info.extent.height,
		            m_slot_images[cached_id].info.resources.levels);
	}
	return texel_id;
}

// KYTY_BLOCK_CLASS_OVERLAP_REPLACE (default 1; 0 off, read once): an image registered at the requested address of the
// other block class (block-compressed against uncompressed) that is not its texels or blocks (BlockTexelRefusal: another
// tiling, level placement, metadata...) is replaced: parked, and the requested image made from guest memory as any new
// one. Before, ResolveOverlap's later checks returned it whenever the formats shared a size class (a BC1 image for an
// R32G32 request: both 8-byte blocks, FormatsCompatible), and the binding viewed that image's bytes in the other format.
// Demon's Souls: after some reloads a 2048x2048 BC1 texture of the previous load stayed registered where the water
// simulation's 512x512 R32G32_UINT state now lives (the same 2 MiB of 8-byte blocks); the simulation read and wrote
// through it from the old texture's blocks and never from its own initial state: a spiked stream-bed sheet until the
// game set the simulation up again. It fires only where the old code returned an image of the other block class:
// ResolveBlockTexelOverlap (the texels of a texture's blocks, a GPU block compressor's) and ExpandImage of an image
// holding the blocks' bytes keep their paths, and a sampled request over an image only sampled gets an image of its own
// beside it (NoteGuestAlias, as other sampled views of one allocation in shapes neither holds). The replaced image's
// contents are not copied or downloaded (its bytes are not the requested image's); parked (unregistered), its Vulkan
// image stays until the collector retires it a flip later. A speculation's recorder thread refuses the binding (the GPU
// thread translates it again).
// One line at start-up, one at each of the first 32 replacements, then one every 60 flips the count moved.
bool TextureCache::BlockClassOverlapReplaceOn() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_BLOCK_CLASS_OVERLAP_REPLACE");
		const bool  set   = value == nullptr || value[0] != '0';
		std::printf("Texture cache: an image of the other block class at a requested address replaced, not viewed: %s "
		            "(KYTY_BLOCK_CLASS_OVERLAP_REPLACE=%s)\n",
		            set ? "on" : "off", set ? "0 turns it off" : "0");
		std::fflush(stdout);
		return set;
	}();
	return on;
}

void TextureCache::ReplaceBlockClassOverlap(const ImageInfo& requested, ImageId cached_id, const char* why) {
	// (A speculation's recorder thread changes no registration: the GPU thread translates the binding again.)
	if (CommandScheduler::ThreadRecorder() != nullptr)
		throw CommandScheduler::RecorderRefusal {"image of the other block class"};
	auto&      cached      = m_slot_images[cached_id];
	const bool gpu_written = cached.IsGpuModified();
	if (cached.binding.is_bound || cached.binding.is_target) {
		cached.binding.needs_rebind = true;
	}
	if (++m_block_class_replaced <= 32) {
		std::printf("Texture cache: 0x%llx: fmt %u %ux%u levels %u (gpu-written %d) replaced for fmt %u %ux%u levels %u "
		            "(%s, refused for: %s); %llu replaced so far\n",
		            static_cast<unsigned long long>(requested.data.address), static_cast<uint32_t>(cached.info.guest_format),
		            cached.info.extent.width, cached.info.extent.height, cached.info.resources.levels, gpu_written ? 1 : 0,
		            static_cast<uint32_t>(requested.guest_format), requested.extent.width, requested.extent.height,
		            requested.resources.levels,
		            requested.IsBlock() ? "the cached image is not the texels of the requested blocks"
		                                : "the request is not the texels of the cached blocks",
		            why,
		            static_cast<unsigned long long>(m_block_class_replaced));
		std::fflush(stdout);
		m_block_class_logged = m_block_class_replaced;
	}
	ParkImage(cached_id);
}

ImageId TextureCache::ExpandImage(const ImageInfo& info, ImageId source_id) {
	RefreshCopySource(source_id);
	// (The blocks' image parked for these texels: ResolveBlockTexelOverlap.)
	auto expanded_id = TakeParkedImage(info);
	if (!expanded_id) expanded_id = InsertImage(info);
	auto&      expanded    = m_slot_images[expanded_id];
	auto&      source      = m_slot_images[source_id];
	expanded.usage         = source.usage;
	if (source.binding.is_bound || source.binding.is_target) {
		source.binding.needs_rebind = true;
	}
	InitializeImage(expanded_id);
	CopyImage(expanded_id, source_id);
	FreeImage(source_id, "expand");
	return expanded_id;
}

struct TextureCache::TextureTransferPlan {
	TextureUploadLayout              layout;
	std::vector<vk::BufferImageCopy> regions;
	std::vector<GpuTileInfo>         tiles;
	bool                             swap_bgra16 = false;
	bool                             valid       = false;

	[[nodiscard]] uint64_t LinearSize() const {
		uint64_t size = 0;
		for (const auto& tile: tiles) {
			size = std::max(size, tile.linear_offset + tile.linear_size);
		}
		return size;
	}
};

struct TextureCache::DownloadPlan {
	TextureTransferPlan texture;
	bool                depth_target = false;
	bool                valid        = false;
};

TextureCache::TextureTransferPlan
TextureCache::BuildTextureTransfer(const Image& image, BindingType binding,
                                    TransferDirection direction) const {
	const auto& info             = image.info;
	const bool  upload           = direction == TransferDirection::Upload;
	const bool  render_target    = binding == BindingType::RenderTarget;
	const bool  video_out        = binding == BindingType::VideoOut;
	auto        format           = info.guest_format;
	uint32_t    layers           = info.TransferLayers();
	bool        volume           = info.IsVolume();
	bool        allow_depth_tile = upload;
	const char* owner            = "TextureCache readback";

	TextureTransferPlan plan;
	plan.swap_bgra16 = info.bgra16 && (!upload || render_target || video_out);
	if (render_target) {
		format = ImageOps::RenderTargetTransferFormat(info.bytes_per_block);
	}
	if (video_out) {
		allow_depth_tile = false;
	} else if (render_target || binding == BindingType::Storage) {
		allow_depth_tile = true;
	}
	if (upload) {
		if ((render_target || video_out) &&
		    (info.resources.layers == 0 || info.data.size % info.resources.layers != 0 ||
		     info.samples != 1 || image.backing.samples != 1)) {
			EXIT("TextureCache: invalid color-attachment upload\n");
		}
		owner = "TextureCache";
		if (render_target) {
			owner = "RenderTarget";
		} else if (binding == BindingType::Storage) {
			owner = "StorageTextureCache";
		} else if (video_out) {
			if (info.metadata.compression != VideoOutCompression::Uncompressed) {
				EXIT("TextureCache: invalid color-attachment upload\n");
			}
			layers = info.resources.layers;
			volume = false;
			owner  = "VideoOut";
		}
	}

	plan.layout  = TextureCalcUploadLayout(format, info.extent.width, info.extent.height,
	                                       info.resources.levels, layers, info.tile_mode,
	                                       info.data.size, allow_depth_tile, volume, owner);
	plan.regions = TextureBuildImageCopies(plan.layout);
	if (info.IsDepth()) {
		for (auto& region: plan.regions) {
			region.imageSubresource.aspectMask = vk::ImageAspectFlagBits::eDepth;
		}
	}
	if (plan.layout.surface.description.tile_mode != Prospero::TileMode::kLinear) {
		if (!TextureBuildGpuTileInfos(info.data.size, plan.regions, plan.layout,
		                              info.resources.levels, plan.tiles)) {
			return plan;
		}
	}
	plan.valid = true;
	return plan;
}

TextureCache::DownloadPlan TextureCache::BuildDownload(const Image& image) const {
	const auto&  info    = image.info;
	const auto   binding = UploadBinding(image);
	DownloadPlan plan {.depth_target = binding == BindingType::DepthTarget};
	if (info.samples != 1 || image.backing.samples != 1) {
		return plan;
	}
	if (plan.depth_target) {
		plan.valid = IsSupportedDepthPlaneReadback(info) && info.resources.layers != 0 &&
		             info.data.size % info.resources.layers == 0 &&
		             Prospero::NumBytesPerElement(info.guest_format) == info.bytes_per_block;
		return plan;
	}
	if (info.metadata.compression != VideoOutCompression::Uncompressed) {
		return plan;
	}
	plan.texture = BuildTextureTransfer(image, binding, TransferDirection::Download);
	plan.valid   = plan.texture.valid;
	return plan;
}

void TextureCache::UploadImage(Image& image, Buffer& source, uint64_t source_offset) {
	const auto& info    = image.info;
	const auto  binding = UploadBinding(image);
	const auto  upload  = [&](std::vector<vk::BufferImageCopy>& copies, TileManager::Result linear) {
		for (auto& copy: copies) {
			copy.bufferOffset += linear.offset;
		}
		image.Upload(copies, linear.buffer, linear.offset, linear.size);
	};

	if (binding != BindingType::DepthTarget) {
		const auto plan_start = std::chrono::steady_clock::now();
		auto plan = BuildTextureTransfer(image, binding, TransferDirection::Upload);
		SlowLog::Scope slow([&](double ms) {
			std::printf("SLOW UploadImage %.1f ms (plan %.1f ms) addr=0x%llx size=0x%llx regions=%zu tiles=%zu "
			            "linear=0x%llx\n",
			            ms,
			            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - plan_start).count() - ms,
			            static_cast<unsigned long long>(info.data.address), static_cast<unsigned long long>(info.data.size),
			            plan.regions.size(), plan.tiles.size(), static_cast<unsigned long long>(plan.LinearSize()));
		}, SlowLog::HitchThreshold());
		if (!plan.valid) {
			EXIT("TextureCache: invalid texture upload: binding=%u addr=0x%016" PRIx64
			     " size=0x%016" PRIx64 " format=%u tile=%u family=%u extent=%ux%ux%u "
			     "pitch=%u levels=%u layers=%u samples=%u\n",
			     static_cast<uint32_t>(binding), info.data.address, info.data.size,
			     static_cast<uint32_t>(info.guest_format), static_cast<uint32_t>(info.tile_mode),
			     static_cast<uint32_t>(plan.layout.surface.texture.block.family), info.extent.width,
			     info.extent.height, info.extent.depth, info.pitch, info.resources.levels,
			     info.resources.layers, info.samples);
		}
		TileManager::Result linear {source.Handle(), source_offset, info.data.size};
		if (!plan.tiles.empty()) {
			linear = m_tiler.Detile(source.Handle(), source_offset, info.data.size,
			                        plan.LinearSize(), plan.tiles, source.Usage() == MemoryUsage::Upload);
		}
		if (plan.swap_bgra16) {
			linear = m_tiler.SwapBgra16(linear);
		}
		upload(plan.regions, linear);
		return;
	}

	if (info.samples != 1 || image.backing.samples != 1 ||
	    info.resources.layers == 0 || info.data.size % info.resources.layers != 0 ||
	    Prospero::NumBytesPerElement(info.guest_format) != info.bytes_per_block) {
		EXIT("TextureCache: invalid depth upload\n");
	}
	const auto          layers          = info.resources.layers;
	const auto          full_slice_size = info.data.size / layers;
	auto                copies          = BuildDepthCopies(info, full_slice_size);
	TileManager::Result linear {source.Handle(), source_offset, source.Size() - source_offset};
	if (info.IsTiled()) {
		const auto tiles = BuildDepthTiles(info);
		linear =
		    m_tiler.Detile(source.Handle(), source_offset, info.data.size, info.data.size, tiles,
		                   source.Usage() == MemoryUsage::Upload);
	}
	const auto transfer_bytes = DepthAspectTransferBytes(info.pixel_format);
	if (transfer_bytes != info.bytes_per_block) {
		const uint64_t texels_per_slice = static_cast<uint64_t>(info.pitch) * info.extent.height;
		EXIT_NOT_IMPLEMENTED(info.bytes_per_block != sizeof(uint16_t) ||
		                     transfer_bytes != sizeof(uint32_t) || texels_per_slice > UINT32_MAX ||
		                     texels_per_slice > UINT64_MAX / transfer_bytes);
		const uint64_t transfer_slice = texels_per_slice * transfer_bytes;
		EXIT_NOT_IMPLEMENTED(transfer_slice > UINT64_MAX / layers);
		auto promoted = m_tiler.GetScratchBuffer(transfer_slice * layers);
		m_tiler.ConvertD16(
		    linear, promoted, TileManager::D16Direction::Promote,
		    info.pixel_format == vk::Format::eD32SfloatS8Uint,
		    {.width               = info.extent.width,
		     .height              = info.extent.height,
		     .layers              = layers,
		     .source_row_stride   = static_cast<uint64_t>(info.pitch) * sizeof(uint16_t),
		     .target_row_stride   = static_cast<uint64_t>(info.pitch) * sizeof(uint32_t),
		     .source_slice_stride = full_slice_size,
		     .target_slice_stride = transfer_slice});
		linear = promoted;
		for (uint32_t layer = 0; layer < layers; layer++) {
			copies[layer].bufferOffset = transfer_slice * layer;
		}
	}
	upload(copies, linear);
}

void TextureCache::UploadStencil(Image& image, Buffer& source, uint64_t source_offset) {
	const auto&     info = image.info;
	TileBlockLayout block {};
	if (!info.HasStencil() || info.samples != 1 || image.backing.samples != 1 ||
	    info.resources.layers == 0 || info.stencil.size % info.resources.layers != 0 ||
	    !TileGetBlockLayout(TileBlockFamily::Depth64KB, 1, block) ||
	    (info.pixel_format != vk::Format::eD32SfloatS8Uint &&
	     info.pixel_format != vk::Format::eD24UnormS8Uint &&
	     info.pixel_format != vk::Format::eD16UnormS8Uint)) {
		EXIT("TextureCache: invalid stencil upload: addr=0x%016" PRIx64 " size=0x%016" PRIx64
		     " layers=%u samples=%u format=%u\n",
		     info.stencil.address, info.stencil.size, info.resources.layers, info.samples,
		     static_cast<uint32_t>(info.pixel_format));
	}
	const auto     layers     = info.resources.layers;
	const uint64_t slice_size = info.stencil.size / layers;
	const auto     align      = [](uint64_t value, uint64_t alignment) {
        return (value + alignment - 1) / alignment * alignment;
	};
	const uint64_t pitch = align(info.extent.width, block.block_width);
	const uint64_t rows  = align(info.extent.height, block.block_height);
	if (info.tile_mode == Prospero::TileMode::kLinear || pitch * rows != slice_size ||
	    pitch > UINT32_MAX) {
		LOGF("TextureCache: stencil upload skipped addr=0x%016" PRIx64 " size=0x%016" PRIx64
		     " extent=%ux%u pitch=%" PRIu64 " rows=%" PRIu64 " layers=%u tile=%u\n",
		     info.stencil.address, info.stencil.size, info.extent.width, info.extent.height, pitch,
		     rows, layers, static_cast<uint32_t>(info.tile_mode));
		return;
	}
	std::vector<GpuTileInfo>         tiles;
	std::vector<vk::BufferImageCopy> copies(layers);
	tiles.reserve(layers);
	for (uint32_t layer = 0; layer < layers; layer++) {
		const uint64_t offset  = slice_size * layer;
		auto&          copy    = copies[layer];
		copy.bufferOffset      = offset;
		copy.bufferRowLength   = static_cast<uint32_t>(pitch);
		copy.bufferImageHeight = info.extent.height;
		copy.imageSubresource  = {vk::ImageAspectFlagBits::eStencil, 0, layer, 1};
		copy.imageExtent       = {info.extent.width, info.extent.height, 1};
		tiles.push_back({block.family, 1, offset, slice_size, offset, slice_size, 0,
		                 info.extent.width, info.extent.height, 1, static_cast<uint32_t>(pitch)});
		tiles.back().surface_z = layer;
	}
	const auto linear =
	    m_tiler.Detile(source.Handle(), source_offset, info.stencil.size, info.stencil.size, tiles,
	                   source.Usage() == MemoryUsage::Upload);
	for (auto& copy: copies) {
		copy.bufferOffset += linear.offset;
	}
	image.Upload(copies, linear.buffer, linear.offset, linear.size);
}

// Local diagnostic: why the latest UploadImagePartial fell back to a whole upload (SLOW log).
static thread_local const char* g_partial_fail = "";

// KYTY_UPLOAD_LOG: a partial refresh's staged bytes (UPLOAD lines are the whole ones).
static void LogPartialUpload(const Image& image, size_t pieces, uint64_t bytes) {
	static const bool log_uploads = std::getenv("KYTY_UPLOAD_LOG") != nullptr;
	if (!log_uploads) return;
	std::printf("[tsc %llu] UPLOAD-PART addr=0x%llx size=0x%llx layers=%u levels=%u pieces=%zu bytes=0x%llx serial=%llu\n",
	            static_cast<unsigned long long>(__rdtsc()), static_cast<unsigned long long>(image.info.data.address),
	            static_cast<unsigned long long>(image.info.data.size), image.info.resources.layers,
	            image.info.resources.levels, pieces, static_cast<unsigned long long>(bytes),
	            static_cast<unsigned long long>(image.serial));
}
static bool PartialFail(const char* why) {
	g_partial_fail = why;
	return false;
}

// A texture the game writes while draws sample it (mip streaming: its threads write the levels while the frame is
// translated) was dirty again at each draw, and each uploaded all of it: 6-14 times in a millisecond for one 2.75 MiB
// texture, 1.5 GB of the 2.85 GB uploaded in a 10 s walk. While the command buffer that recorded its last whole upload
// is open, those copies have not run: the upload worker copies the guest bytes again into the same staging, and
// that upload carries them. Images only sampled (the GPU never writes them): draws recorded since its upload read
// the bytes written up to the submission, as the console's GPU, a frame behind, reads them when it runs the draws.
// KYTY_UPLOAD_LOG: why the last RefillUpload did not refill.
static thread_local const char* g_refill_refusal = "";

bool TextureCache::RefillUpload(Image& image) {
	const auto refuse = [](const char* why) {
		g_refill_refusal = why;
		return false;
	};
	if (image.staged_ring == nullptr) return refuse("none");
	if (image.staged_serial != m_scheduler.CommandSerial() || m_scheduler.CurrentTick() >= CommandScheduler::PendingTick ||
	    m_scheduler.Current().IsInvalid())
		return refuse("submitted");
	if (image.IsBufferModified() || image.IsGpuModified() || image.usage.storage || image.usage.render_target ||
	    image.usage.depth_target || image.binding.is_target || UploadBinding(image) == BindingType::DepthTarget)
		return refuse("written");
	if (!m_buffer_cache.RefillImageStaging(*image.staged_ring, image.staged_offset, image.info.data.address,
	                                       image.info.data.size))
		return refuse("source");
	LiveCounters::Add(LiveCounters::ImageRefills);
	LiveCounters::Add(LiveCounters::ImageRefillBytes, image.info.data.size);
	return true;
}

void TextureCache::InitializeImage(ImageId id, bool window) {
	using Clock = std::chrono::steady_clock;
	auto&             image = m_slot_images[id];
	Clock::time_point marks[3] {Clock::now()};
	// (buffer: GPU buffer writes over known ranges; buffer-all: over all of it or where not known; +cpu: and CPU writes)
	const bool        buffer_all = image.IsBufferModified() && image.BufferModifiedRanges().empty();
	const bool        cpu        = image.IsCpuDirty();
	const char*       kind = image.IsPartiallyCpuDirty() ? (image.IsBufferModified() ? "partial+buffer" : "partial")
	                         : !image.IsBufferModified() ? (cpu ? "cpu" : "clean")
	                         : buffer_all                ? (cpu ? "buffer-all+cpu" : "buffer-all")
	                                                     : (cpu ? "buffer+cpu" : "buffer");
	SlowLog::Scope    slow([&](double ms) {
        const auto at = [&](int i) {
            return marks[i] == Clock::time_point {}
		               ? 0.0
		               : std::chrono::duration<double, std::milli>(marks[i] - marks[0]).count();
        };
        std::printf("SLOW InitializeImage %.1f ms addr=0x%llx size=0x%llx levels=%u layers=%u kind=%s track=%.1f "
		               "source=%.1f partial_fail=%s\n",
		               ms, static_cast<unsigned long long>(image.info.data.address),
		               static_cast<unsigned long long>(image.info.data.size), image.info.resources.levels,
		               image.info.resources.layers, kind, at(1), at(2), g_partial_fail);
    }, SlowLog::HitchThreshold());
	if (image.info.data.Empty()) {
		return;
	}
	// Guest bytes it reads that were dropped from RAM come back first (texture-offload.h), the asynchronous restores of
	// images gone too (submitted first: the offload worker writes them back when the GPU is done).
	if (TextureOffload::Overlaps(image.info.data.address, image.info.data.size)) {
		RestoreOffloaded(image.info.data.address, image.info.data.size, static_cast<uint8_t>(TextureOffload::Touch::Upload));
	}
	if (TextureOffload::IsRestoring(image.info.data.address, image.info.data.size)) {
		if (CommandScheduler::ThreadRecorder() != nullptr) throw CommandScheduler::RecorderRefusal {"texture offload restore"};
		if (m_offload_unsubmitted) {
			m_offload_unsubmitted = false;
			m_scheduler.Flush();
		}
		TextureOffload::WaitRestores(image.info.data.address, image.info.data.size);
	}
	DeferredImageProtects protects {m_buffer_cache, m_page_manager};
	protects.Track([&] { TrackImage(id); });
	marks[1] = Clock::now();
	if (image.info.metadata.compression != VideoOutCompression::Uncompressed) {
		if (image.IsCpuDirty()) {
			FinishRefresh(image);
		}
		return;
	}
	if (image.info.samples > 1) {
		return;
	}
	const bool upload = image.IsBufferModified() || image.IsCpuDirty();
	if (upload) {
		// (textura-final) Con rangos finales, nada que lea la imagen entera de la RAM: ni refill ni subida entera.
		const bool finales = TexturaFinal::Tiene(image.info.data.address, image.info.data.size);
		// A refill first: no GPU work at all, where a partial upload records some (and would end the refills: its
		// copies come after the whole upload's, which a refill would then overwrite with older bytes).
		bool uploaded = !finales && RefillUpload(image);
		if (!uploaded && image.IsPartiallyCpuDirty() && !image.IsBufferModified()) {
			g_partial_fail = "";
			uploaded = UploadImagePartial(image);
			if (!uploaded) {
				LiveCounters::Add(LiveCounters::PartialFallbacks);
			} else {
				image.staged_ring = nullptr;
			}
		}
		// GPU buffer writes that only filled all of it with one 32-bit value since its last upload (compute fills over
		// it, TryConsumeComputeImageClear): a clear to that value, as an upload of those bytes would leave it. The game
		// clears render targets that way in 4 MiB pieces: at Stonefang every frame four 720p RGBA16F, a 1440p R32 array
		// of 4 and a 1440p target - 105 MiB of detiles of zeros a frame (10-14).
		if (!uploaded && image.IsBufferModified() && !image.IsCpuDirty() && !image.info.IsDepth() && !image.depth_id &&
		    !image.info.IsVolume() && image.backing.image != nullptr &&
		    kyty_local_fill_clear_mode.load(std::memory_order_relaxed) != 0) {
			vk::ClearValue clear {};
			if (const auto value = image.BufferFilledWith();
			    value.has_value() && DecodeFilledColorClear(image.info.pixel_format, *value, clear.color)) {
				m_scheduler.EndRendering();
				const auto command = m_scheduler.Current().Handle();
				image.Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, {}, command);
				const vk::ImageSubresourceRange range {vk::ImageAspectFlagBits::eColor, 0, VK_REMAINING_MIP_LEVELS, 0,
				                                       VK_REMAINING_ARRAY_LAYERS};
				command.clearColorImage(image.backing.image, vk::ImageLayout::eTransferDstOptimal, &clear.color, 1, &range);
				image.Transit(vk::ImageLayout::eGeneral,
				              vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eTransferRead, {}, command);
				uploaded          = true;
				image.staged_ring = nullptr;
				static std::atomic<uint32_t> reports {0};
				if (reports.fetch_add(1, std::memory_order_relaxed) < 16) {
					std::printf("TextureCache: image filled by compute fills cleared to 0x%08x instead of uploaded: addr=0x%llx "
					            "size=0x%llx fmt=%u %ux%u layers=%u\n",
					            *value, static_cast<unsigned long long>(image.info.data.address),
					            static_cast<unsigned long long>(image.info.data.size),
					            static_cast<uint32_t>(image.info.guest_format), image.info.extent.width,
					            image.info.extent.height, image.info.resources.layers);
				}
			}
		}
		// GPU buffer writes over known parts of it and no CPU write: the subresources over those parts alone, from the
		// buffers holding them. At Boletaria every frame a compute shader writes two 15 MiB buffers in memory shared with
		// render targets - a 1440p R32 array, 720p RGBA16F ones - and each of them was uploaded whole again: 105 MiB of
		// detiles a frame for 30 MiB written (10-13).
		if (!uploaded && image.IsBufferModified() && !image.IsCpuDirty() && !image.BufferModifiedRanges().empty()) {
			const auto ranges = image.BufferModifiedRanges();
			uploaded          = UploadImageChunked(image, &ranges);
			if (uploaded) image.staged_ring = nullptr;
		}
		// CPU writes over known parts of it, and GPU buffer writes over known parts or none: the subresources over either
		// alone. The partial upload above takes no image with buffer writes and stages guest bytes alone: a texture pool's
		// range over memory the GPU writes too (issue #49: 1 GB of 1024x1024 slots) went up whole when the game streamed a
		// texture into it, 190-360 ms frames. The sources are the whole upload's (one for all of it below ChunkedUploadMin,
		// a piece at a time past it): asked for pieces, the buffer cache made and joined buffers inside the image's range
		// again and again (an 8 GB laptop's GPU faults in the culling chain came 3 times in 4 tours with that, 10-18).
		if (!uploaded && image.IsPartiallyCpuDirty() && !image.IsMaybeCpuDirty() &&
		    kyty_local_partial_image_dirty_mode.load(std::memory_order_relaxed) == 1 &&
		    (!image.IsBufferModified() || !image.BufferModifiedRanges().empty())) {
			auto ranges = image.CpuDirtyRanges();
			if (image.IsBufferModified()) {
				for (const auto& [begin, end]: image.BufferModifiedRanges()) Image::AddRange(ranges, begin, end);
			}
			uploaded = image.info.data.size >= ChunkedUploadMin() || finales ? UploadImageChunked(image, &ranges)
			                                                                 : UploadImageSubresources(image, ranges);
			if (uploaded) image.staged_ring = nullptr;
		}
		// (textura-final) Lo que queda es la subida entera desde la RAM: los rangos finales subirian ceros.
		if (!uploaded && finales) TexturaFinal::ImagenSeVa(image.info.data.address, image.info.data.size, image.serial, "subida-entera");
		bool chunked = false;
		if (!uploaded) {
			const UploadWindow open {*this, image, window}; // (mode 4)
			chunked = UploadImageChunked(image);
		}
		if (chunked) {
			uploaded            = true;
			image.staged_ring   = nullptr;
		}
		if (!uploaded) {
			const UploadWindow open {*this, image, window}; // (mode 4: to its end)
			bool refillable = false;
			const auto [source, source_offset] =
			    m_buffer_cache.ObtainBufferForImage(image.info.data.address, image.info.data.size, &refillable);
			marks[2] = Clock::now();
			if (source == nullptr) {
				EXIT("TextureCache: failed to obtain image upload source\n");
			}
			LiveCounters::Add(LiveCounters::FullUploads);
			LiveCounters::Add(LiveCounters::FullUploadBytes, image.info.data.size);
			static const bool log_uploads = std::getenv("KYTY_UPLOAD_LOG") != nullptr;
			if (log_uploads) {
				std::printf("[tsc %llu] UPLOAD %s addr=0x%llx size=0x%llx fmt=%u %ux%u layers=%u levels=%u tile=%u "
				            "target=%d usage=%d%d%d%d gpu=%d serial=%llu partial_fail=%s refill=%s\n",
				            static_cast<unsigned long long>(__rdtsc()), kind,
				            static_cast<unsigned long long>(image.info.data.address),
				            static_cast<unsigned long long>(image.info.data.size),
				            static_cast<uint32_t>(image.info.guest_format), image.info.extent.width,
				            image.info.extent.height, image.info.resources.layers, image.info.resources.levels,
				            static_cast<uint32_t>(image.info.tile_mode), image.binding.is_target ? 1 : 0,
				            image.usage.texture ? 1 : 0, image.usage.storage ? 1 : 0,
				            image.usage.render_target ? 1 : 0, image.usage.depth_target ? 1 : 0,
				            image.IsGpuModified() ? 1 : 0, static_cast<unsigned long long>(image.serial),
				            image.IsPartiallyCpuDirty() && !image.IsBufferModified() ? g_partial_fail : "",
				            g_refill_refusal);
			}
			UploadImage(image, *source, source_offset);
			image.staged_ring   = refillable ? source : nullptr;
			image.staged_offset = source_offset;
			image.staged_serial = m_scheduler.CommandSerial();
		}
		image.ClearBufferModified();
	}
	if (image.IsCpuDirty()) {
		FinishRefresh(image);
	}
}

namespace {

[[nodiscard]] bool IntersectsRanges(const std::vector<std::pair<uint64_t, uint64_t>>& ranges,
                                    uint64_t begin, uint64_t end) {
	const auto at = std::upper_bound(ranges.begin(), ranges.end(), begin,
	                                 [](uint64_t value, const auto& range) { return value < range.second; });
	return at != ranges.end() && at->first < end;
}

// KYTY_PARTIAL_ROW_BANDS: the game streams into small parts of large textures (mip 0 of an 8192x8192
// BC texture is 64 MiB of an 85 MiB image), and a refresh that picks whole subresources then
// uploads more than half the image, i.e. all of it (three times within 60 ms: a 58 ms frame).
// Within a subresource, blocks are laid out row-major (block index = by * blocks_per_row + bx) and
// these families swizzle inside a block with in-block coordinate bits only, so the rows of blocks
// over the dirty ranges detile like a shorter surface of the same width (no shader change).
// Render-target and depth blocks XOR the block row's parity into the in-block offset: whole.
[[nodiscard]] bool RowBandable(const GpuTileInfo& tile) {
	if (tile.tail || tile.depth != 1) {
		return false;
	}
	switch (tile.family) {
		case TileBlockFamily::Standard256B:
		case TileBlockFamily::Standard4KB:
		case TileBlockFamily::Standard64KB:
		case TileBlockFamily::Prt64KB: return true;
		default: return false;
	}
}

struct RowBand {
	uint32_t first = 0; // block rows [first, last)
	uint32_t last  = 0;
};

// The block rows of one subresource [begin, end) (rows of row_bytes) that dirty ranges touch.
void DirtyRowBands(const std::vector<std::pair<uint64_t, uint64_t>>& dirty, uint64_t begin, uint64_t end,
                   uint64_t row_bytes, uint32_t rows, std::vector<RowBand>& bands) {
	bands.clear();
	auto at = std::upper_bound(dirty.begin(), dirty.end(), begin,
	                           [](uint64_t value, const auto& range) { return value < range.second; });
	for (; at != dirty.end() && at->first < end; ++at) {
		const uint64_t lo    = std::max(at->first, begin) - begin;
		const uint64_t hi    = std::min(at->second, end) - begin;
		const auto     first = static_cast<uint32_t>(lo / row_bytes);
		const auto     last  = static_cast<uint32_t>(std::min<uint64_t>(rows, (hi + row_bytes - 1) / row_bytes));
		if (!bands.empty() && first <= bands.back().last) {
			bands.back().last = std::max(bands.back().last, last);
		} else {
			bands.push_back({first, last});
		}
	}
}

} // namespace

// A depth array whose CPU writes cover some layers (the game's 80-layer shadow-map pool, whose free 4 MiB layers its
// texture streamer fills from the CPU): only those layers are staged, detiled and copied (of [first_layer, last_layer)
// only, for RefreshDepthLayers). The whole-image path staged and detiled every layer (320 MiB), 20-65 ms per refresh.
// KYTY_DEPTH_ARRAY_GUARD (on unless 0; from todojuegos67-bot/kytyps5, GPL-2): a layered depth image the GPU rendered
// into (the game's 80-layer shadow-map pool, 320 MiB, whose free layers its texture streamer borrows from the CPU)
// refreshes only its dirty layers, however many, never all of it from guest memory: past the share a whole upload
// replaced its rendered layers with guest memory, which never held them - the spot shadows kept from frame to frame
// came back as stale depth (black shapes on lit floors that came and went). Only which layers the upload copies
// changes: no image, view or register the weave reads.
static bool DepthArrayGuardOn() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_DEPTH_ARRAY_GUARD");
		return value == nullptr || value[0] != '0';
	}();
	return on;
}
static bool DepthArrayGuarded(const Image& image) {
	return DepthArrayGuardOn() && image.IsGpuModified() && image.info.IsDepth() && image.info.resources.layers > 1;
}

bool TextureCache::UploadDepthPartial(Image& image, uint32_t first_layer, uint32_t last_layer) {
	const auto& info = image.info;
	// What UploadImage's depth path handles without a D16 promotion, one level, whole layers.
	if (info.samples != 1 || image.backing.samples != 1 || info.HasStencil() || info.IsVolume() ||
	    info.resources.levels != 1 || info.resources.layers < 2 || info.data.size % info.resources.layers != 0 ||
	    Prospero::NumBytesPerElement(info.guest_format) != info.bytes_per_block ||
	    DepthAspectTransferBytes(info.pixel_format) != info.bytes_per_block) {
		return PartialFail("depth_kind");
	}
	const uint32_t layers = info.resources.layers;
	const uint64_t slice  = info.data.size / layers;
	const uint64_t base   = info.data.address;
	const auto&    dirty  = image.CpuDirtyRanges();
	std::vector<uint32_t> picked;
	for (uint32_t layer = first_layer; layer < std::min(layers, last_layer); ++layer) {
		if (IntersectsRanges(dirty, base + slice * layer, base + slice * (layer + 1))) {
			picked.push_back(layer);
		}
	}
	if (picked.empty()) {
		LiveCounters::Add(LiveCounters::PartialUploads);
		return true;
	}
	if (slice * picked.size() > info.data.size / PartialUploadMaxShare) {
		if (!DepthArrayGuarded(image)) return PartialFail("depth_share");
		Parpadeos::Nota(Parpadeos::DepthArrayGuard); // (KYTY_DEPTH_ARRAY_GUARD: its dirty layers only)
	}
	// Runs of consecutive layers stage as one piece each.
	std::vector<BufferCache::StagingPiece> pieces;
	std::vector<uint64_t>                  staged(picked.size());
	uint64_t                               total = 0;
	for (size_t i = 0; i < picked.size(); ++i) {
		const uint64_t vaddr = base + slice * picked[i];
		if (!pieces.empty() && pieces.back().vaddr + pieces.back().size == vaddr) {
			staged[i] = pieces.back().offset + pieces.back().size;
			pieces.back().size += slice;
		} else {
			const uint64_t offset = (total + 255) & ~uint64_t {255};
			pieces.push_back({vaddr, slice, offset});
			staged[i] = offset;
		}
		total = pieces.back().offset + pieces.back().size;
	}
	const char* refused = nullptr;
	const auto [source, source_offset] = m_buffer_cache.StageImagePieces(pieces, total, &refused);
	if (source == nullptr) {
		return PartialFail(refused == nullptr        ? "depth_stage"
		                   : refused[0] == 'g' ? "depth_stage:gpu"
		                                       : "depth_stage:map");
	}
	// The picked layers, packed: as the whole path's copies and tiles, at their own layer.
	std::vector<vk::BufferImageCopy> copies(picked.size());
	for (size_t i = 0; i < picked.size(); ++i) {
		auto& copy             = copies[i];
		copy.bufferOffset      = info.IsTiled() ? slice * i : staged[i];
		copy.bufferRowLength   = info.pitch;
		copy.bufferImageHeight = info.extent.height;
		copy.imageSubresource  = {vk::ImageAspectFlagBits::eDepth, 0, picked[i], 1};
		copy.imageExtent       = {info.extent.width, info.extent.height, 1};
	}
	TileManager::Result linear {source->Handle(), source_offset, total};
	if (info.IsTiled()) {
		TileBlockLayout block {};
		EXIT_NOT_IMPLEMENTED(!TileGetBlockLayout(TileBlockFamily::Depth64KB, info.bytes_per_block, block));
		std::vector<GpuTileInfo> tiles;
		tiles.reserve(picked.size());
		for (size_t i = 0; i < picked.size(); ++i) {
			tiles.push_back({block.family, block.bytes_per_element, slice * i, slice, staged[i], slice, 0,
			                 info.extent.width, info.extent.height, 1, info.pitch});
			tiles.back().surface_z = picked[i];
		}
		linear = m_tiler.Detile(source->Handle(), source_offset, total, slice * picked.size(), tiles,
		                        source->Usage() == MemoryUsage::Upload);
	}
	for (auto& copy: copies) {
		copy.bufferOffset += linear.offset;
	}
	image.Upload(copies, linear.buffer, linear.offset, linear.size);
	LiveCounters::Add(LiveCounters::PartialUploads);
	LiveCounters::Add(LiveCounters::PartialUploadBytes, total);
	LogPartialUpload(image, pieces.size(), total);
	return true;
}

// The subresources over `ranges` alone, from the source a whole upload of the image takes (ObtainBufferForImage over all
// of it: the buffer cache sees the same request), detiled only where the ranges are.
bool TextureCache::UploadImageSubresources(Image& image, const std::vector<std::pair<uint64_t, uint64_t>>& ranges) {
	const auto& info    = image.info;
	const auto  binding = UploadBinding(image);
	if (binding == BindingType::DepthTarget || info.IsVolume()) {
		return false;
	}
	auto& cached = m_partial_plans[image.serial];
	if (cached.plan == nullptr || cached.binding != binding) {
		cached.plan    = std::make_shared<TextureTransferPlan>(BuildTextureTransfer(image, binding, TransferDirection::Upload));
		cached.binding = binding;
	}
	const auto& plan = *cached.plan;
	if (!plan.valid || plan.swap_bgra16 || plan.tiles.empty() || plan.tiles.size() != plan.regions.size()) {
		return false;
	}
	std::vector<GpuTileInfo>         tiles;
	std::vector<vk::BufferImageCopy> regions;
	uint64_t                         linear_total = 0;
	for (size_t index = 0; index < plan.tiles.size(); index++) {
		auto       tile   = plan.tiles[index];
		auto       region = plan.regions[index];
		const auto begin  = info.data.address + tile.tiled_offset;
		if (!IntersectsRanges(ranges, begin, begin + tile.tiled_size)) {
			continue;
		}
		if (region.bufferOffset < tile.linear_offset) {
			return false;
		}
		const auto linear_offset = (linear_total + 255) & ~uint64_t {255};
		region.bufferOffset      = linear_offset + (region.bufferOffset - tile.linear_offset);
		tile.linear_offset       = linear_offset;
		linear_total             = linear_offset + tile.linear_size;
		tiles.push_back(tile);
		regions.push_back(region);
	}
	LiveCounters::Add(LiveCounters::PartialUploads);
	if (tiles.empty()) {
		return true; // (only padding between subresources)
	}
	const auto [source, source_offset] = m_buffer_cache.ObtainBufferForImage(info.data.address, info.data.size);
	if (source == nullptr) {
		EXIT("TextureCache: failed to obtain image upload source\n");
	}
	const auto linear = m_tiler.Detile(source->Handle(), source_offset, info.data.size, linear_total, tiles,
	                                   source->Usage() == MemoryUsage::Upload);
	for (auto& region: regions) {
		region.bufferOffset += linear.offset;
	}
	image.Upload(regions, linear.buffer, linear.offset, linear.size);
	LiveCounters::Add(LiveCounters::PartialUploadBytes, linear_total);
	return true;
}

// A whole upload of a large image, a piece of guest memory at a time, each piece from the source ObtainBufferForImage
// picks for it: staged guest bytes, the buffer holding it, or (a subresource with GPU-written bytes, a piece of its
// own) a buffer over that subresource. The whole range at once took a buffer over all of it: a texture-pool view at
// Shrine of Storms 4-2 (1568 1 MiB layers) joined the 103 small buffers inside it into one 1.57 GB buffer (3.2 s), and
// with the image and its detiling scratch (2 GiB) an 8 GB laptop paged for seconds; its shadow-map pool, inside that
// buffer, then took whole 320 MiB uploads at every layer the game streamed. The pieces detile into one reused scratch
// buffer: one each lived until the submission completed, as much again. (An image a cached buffer holds whole too: its
// pieces copy from that buffer, where its whole detile asked for a scratch buffer of the image's size - a user's 8 GB
// GPU had neither the video nor the system memory for one of 2 GiB, and the emulator exited, 10-13.)
uint64_t TextureCache::ChunkedUploadMin() const {
	return std::min(ChunkedUploadMax, std::max(m_buffer_cache.StagingSize() / 2, ChunkedUploadPiece));
}

bool TextureCache::UploadImageChunked(Image& image, const std::vector<std::pair<uint64_t, uint64_t>>* only) {
	const auto& info    = image.info;
	const auto  binding = UploadBinding(image);
	const auto  base    = info.data.address;
	if (binding == BindingType::DepthTarget || (only == nullptr && info.data.size < ChunkedUploadMin()) ||
	    info.IsVolume() || base % 256 != 0) {
		return false;
	}
	// (`only`: of an image of any size, the subresources over those ranges alone.)
	const auto selected = [&](uint64_t begin, uint64_t end) {
		return only == nullptr || IntersectsRanges(*only, begin, end);
	};
	auto& cached = m_partial_plans[image.serial];
	if (cached.plan == nullptr || cached.binding != binding) {
		cached.plan    = std::make_shared<TextureTransferPlan>(
            BuildTextureTransfer(image, binding, TransferDirection::Upload));
		cached.binding = binding;
	}
	const auto& plan = *cached.plan;
	if (!plan.valid || plan.swap_bgra16 || plan.tiles.empty() || plan.tiles.size() != plan.regions.size()) {
		return false;
	}
	std::vector<size_t> order(plan.tiles.size());
	for (size_t index = 0; index < order.size(); index++) {
		if (plan.regions[index].bufferOffset < plan.tiles[index].linear_offset) {
			return false;
		}
		order[index] = index;
	}
	std::sort(order.begin(), order.end(),
	          [&](size_t left, size_t right) { return plan.tiles[left].tiled_offset < plan.tiles[right].tiled_offset; });
	// A whole upload's tiles over no mapped guest memory: zeros, what their staged copy reads (ReadMappedOrZero),
	// written on the GPU instead of staged, detiled and copied. Texture pools' released layers were most of their bytes
	// at Stonefang 2-1's entry (10-23: 202 of 352 MiB and 167 of 256 MiB; a 1.47 GB pool's upload made a 780 ms
	// frame with an 8 GB video memory budget, 234 ms with 32 GB).
	std::vector<bool> unmapped;
	if (only == nullptr) {
		RangeSet mapped;
		m_buffer_cache.MappedRanges(base, info.data.size, mapped);
		unmapped.resize(plan.tiles.size());
		// (Not over GPU-written bytes: their upload reads the buffer the GPU wrote, ObtainBufferForImage's "gpu" path.)
		for (size_t index = 0; index < plan.tiles.size(); index++) {
			const auto& tile = plan.tiles[index];
			unmapped[index]  = !mapped.Intersects(base + tile.tiled_offset, tile.tiled_size) &&
			                  !m_buffer_cache.IsRegionGpuModified(base + tile.tiled_offset, tile.tiled_size);
		}
	}
	const auto skipped = [&](size_t index) { return !unmapped.empty() && unmapped[index]; };
	const auto start   = std::chrono::steady_clock::now();
	std::vector<GpuTileInfo>         tiles;
	std::vector<vk::BufferImageCopy> regions;
	uint64_t                         pieces     = 0;
	uint64_t                         gpu_pieces = 0;
	uint64_t                         uploaded   = 0;
	for (size_t at = 0; at < order.size();) {
		const auto& first   = plan.tiles[order[at]];
		uint64_t    begin   = base + first.tiled_offset;
		uint64_t    end     = begin + first.tiled_size;
		if (!selected(begin, end) || skipped(order[at])) {
			at++;
			continue;
		}
		size_t      next    = at + 1;
		const bool  written = m_buffer_cache.IsRegionGpuModified(begin, end - begin);
		while (!written && next < order.size()) {
			const auto&    tile       = plan.tiles[order[next]];
			const uint64_t tile_begin = base + tile.tiled_offset;
			const uint64_t tile_end   = tile_begin + tile.tiled_size;
			if (std::max(end, tile_end) - begin > ChunkedUploadPiece || !selected(tile_begin, tile_end) ||
			    skipped(order[next]) || m_buffer_cache.IsRegionGpuModified(tile_begin, tile.tiled_size)) {
				break;
			}
			end = std::max(end, tile_end);
			next++;
		}
		begin                              = begin & ~uint64_t {255};
		end                                = std::min(info.data.End(), (end + 255) & ~uint64_t {255});
		const auto [source, source_offset] = m_buffer_cache.ObtainBufferForImage(begin, end - begin);
		if (source == nullptr) {
			EXIT("TextureCache: failed to obtain image upload source\n");
		}
		tiles.clear();
		regions.clear();
		uint64_t linear_total = 0;
		for (size_t k = at; k < next; k++) {
			auto       tile          = plan.tiles[order[k]];
			auto       region        = plan.regions[order[k]];
			const auto linear_offset = (linear_total + 255) & ~uint64_t {255};
			region.bufferOffset      = linear_offset + (region.bufferOffset - tile.linear_offset);
			tile.linear_offset       = linear_offset;
			tile.tiled_offset        = base + tile.tiled_offset - begin;
			linear_total             = linear_offset + tile.linear_size;
			tiles.push_back(tile);
			regions.push_back(region);
		}
		const auto linear = m_tiler.Detile(source->Handle(), source_offset, end - begin, linear_total, tiles,
		                                   source->Usage() == MemoryUsage::Upload, true);
		for (auto& region: regions) {
			region.bufferOffset += linear.offset;
		}
		image.Upload(regions, linear.buffer, linear.offset, linear.size);
		pieces++;
		gpu_pieces += written ? 1 : 0;
		uploaded += end - begin;
		at = next;
	}
	uint64_t zero_bytes = 0;
	if (!unmapped.empty()) {
		uint64_t zero_size = 0;
		regions.clear();
		for (size_t index = 0; index < plan.tiles.size(); index++) {
			if (!unmapped[index]) continue;
			auto region = plan.regions[index];
			region.bufferOffset -= plan.tiles[index].linear_offset; // (into one tile's zeros: they all read the same)
			regions.push_back(region);
			zero_size = std::max(zero_size, plan.tiles[index].linear_size);
			zero_bytes += plan.tiles[index].tiled_size;
		}
		if (!regions.empty()) {
			const auto zeros = m_tiler.GetScratchBuffer(zero_size);
			m_scheduler.EndRendering();
			m_scheduler.Current().Handle().fillBuffer(zeros.buffer, zeros.offset, zeros.size, 0);
			for (auto& region: regions) region.bufferOffset += zeros.offset;
			image.Upload(regions, zeros.buffer, zeros.offset, zeros.size); // (its barrier waits for the fill)
			LiveCounters::Add(LiveCounters::UnmappedUploadBytes, zero_bytes);
		}
	}
	if (only != nullptr) {
		LiveCounters::Add(LiveCounters::PartialUploads);
		LiveCounters::Add(LiveCounters::PartialUploadBytes, uploaded);
		static const bool log_uploads = std::getenv("KYTY_UPLOAD_LOG") != nullptr;
		if (log_uploads) {
			std::printf("[tsc %llu] UPLOAD-RANGES addr=0x%llx size=0x%llx fmt=%u %ux%u layers=%u levels=%u tile=%u ranges=%zu "
			            "pieces=%llu gpu=%llu bytes=0x%llx serial=%llu\n",
			            static_cast<unsigned long long>(__rdtsc()), static_cast<unsigned long long>(base),
			            static_cast<unsigned long long>(info.data.size), static_cast<uint32_t>(info.guest_format),
			            info.extent.width, info.extent.height, info.resources.layers, info.resources.levels,
			            static_cast<uint32_t>(info.tile_mode), only->size(), static_cast<unsigned long long>(pieces),
			            static_cast<unsigned long long>(gpu_pieces), static_cast<unsigned long long>(uploaded),
			            static_cast<unsigned long long>(image.serial));
		}
		return true;
	}
	LiveCounters::Add(LiveCounters::FullUploads);
	LiveCounters::Add(LiveCounters::FullUploadBytes, info.data.size);
	static std::atomic<uint32_t> reports {0};
	if (reports.fetch_add(1, std::memory_order_relaxed) < 64) {
		std::printf("TextureCache: chunked upload addr=0x%llx size=0x%llx layers=%u levels=%u: %llu pieces (%llu with "
		            "GPU-written bytes), %llu MiB over unmapped memory as zeros, in %.1f ms\n",
		            static_cast<unsigned long long>(base), static_cast<unsigned long long>(info.data.size),
		            info.resources.layers, info.resources.levels, static_cast<unsigned long long>(pieces),
		            static_cast<unsigned long long>(gpu_pieces), static_cast<unsigned long long>(zero_bytes >> 20u),
		            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
	}
	return true;
}

bool TextureCache::UploadImagePartial(Image& image, uint64_t window_begin, uint64_t window_end) {
	const auto& info    = image.info;
	const auto  binding = UploadBinding(image);
	const auto  base    = info.data.address;
	if (binding == BindingType::DepthTarget) {
		return UploadDepthPartial(image);
	}
	if (info.IsVolume() || base % 256 != 0) {
		return PartialFail("binding");
	}
	auto& cached = m_partial_plans[image.serial];
	if (cached.plan == nullptr || cached.binding != binding) {
		cached.plan    = std::make_shared<TextureTransferPlan>(
            BuildTextureTransfer(image, binding, TransferDirection::Upload));
		cached.binding = binding;
	}
	const auto& plan = *cached.plan;
	if (!plan.valid || plan.swap_bgra16 || plan.tiles.empty() ||
	    plan.tiles.size() != plan.regions.size()) {
		return PartialFail("plan");
	}
	// The subresources over the dirty ranges (region i is the copy of tile i), or the rows of
	// blocks over them (KYTY_PARTIAL_ROW_BANDS).
	struct Pick {
		uint64_t begin     = 0;
		uint64_t end       = 0;
		size_t   index     = 0;
		uint32_t first_row = 0; // a band's block rows; last_row 0: the whole subresource
		uint32_t last_row  = 0;
	};
	// A fragmented dirty set uploads the whole subresource rather than many small dispatches.
	constexpr size_t MaxBandsPerSubresource = 16;
	const auto&          dirty    = image.CpuDirtyRanges();
	const bool           bands_on = kyty_local_partial_row_bands_mode.load(std::memory_order_relaxed) != 0;
	uint64_t             picked   = 0;
	std::vector<Pick>    picks;
	std::vector<RowBand> bands;
	for (size_t index = 0; index < plan.tiles.size(); index++) {
		const auto& tile  = plan.tiles[index];
		const auto  begin = base + tile.tiled_offset;
		const auto  end   = begin + tile.tiled_size;
		if (plan.regions[index].bufferOffset < tile.linear_offset) {
			return PartialFail("tile_offset");
		}
		if (const auto from = std::max(begin, window_begin), to = std::min(end, window_end);
		    from >= to || !IntersectsRanges(dirty, from, to)) {
			continue;
		}
		TileBlockLayout block {};
		if (bands_on && RowBandable(tile) && TileGetBlockLayout(tile.family, tile.bytes_per_element, block) &&
		    block.block_width != 0 && block.block_height != 0 && tile.tiled_width % block.block_width == 0 &&
		    tile.tiled_height % block.block_height == 0) {
			const uint64_t row_bytes = uint64_t {tile.tiled_width / block.block_width} * block.block_size;
			const uint32_t rows      = tile.tiled_height / block.block_height;
			if (rows > 1 && row_bytes * rows == tile.tiled_size) {
				DirtyRowBands(dirty, begin, end, row_bytes, rows, bands);
				if (bands.size() <= MaxBandsPerSubresource) {
					for (const auto& band: bands) {
						// Rows past the subresource's last element row are padding only.
						if (uint64_t {band.first} * block.block_height >= tile.height) {
							continue;
						}
						picks.push_back({begin + band.first * row_bytes, begin + band.last * row_bytes, index,
						                 band.first, band.last});
						picked += uint64_t {band.last - band.first} * row_bytes;
					}
					continue;
				}
			}
		}
		picks.push_back({begin, end, index});
		picked += tile.tiled_size;
	}
	// (A window's refresh leaves the rest dirty: no whole upload instead.)
	if (window_begin == 0 && window_end == UINT64_MAX && picked > info.data.size / PartialUploadMaxShare &&
	    !DepthArrayGuarded(image) && !TexturaFinal::Tiene(info.data.address, info.data.size)) {
		return PartialFail("share");
	}
	if (picks.empty()) {
		// Only padding between subresources changed.
		LiveCounters::Add(LiveCounters::PartialUploads);
		return true;
	}
	// Stage the picked guest ranges back to back; runs that nearly touch stay one piece.
	std::sort(picks.begin(), picks.end(), [](const Pick& left, const Pick& right) {
		return left.begin < right.begin;
	});
	std::vector<BufferCache::StagingPiece> pieces;
	std::vector<size_t>                    piece_of(picks.size());
	uint64_t                               total = 0;
	for (size_t at = 0; at < picks.size(); at++) {
		const auto begin = picks[at].begin & ~uint64_t {255};
		const auto end   = std::min(info.data.End(), (picks[at].end + 255) & ~uint64_t {255});
		if (!pieces.empty() && begin <= pieces.back().vaddr + pieces.back().size + PartialStageGap) {
			auto& piece = pieces.back();
			piece.size  = std::max(piece.vaddr + piece.size, end) - piece.vaddr;
			total       = piece.offset + piece.size;
		} else {
			const auto offset = (total + 255) & ~uint64_t {255};
			pieces.push_back({begin, end - begin, offset});
			total = offset + (end - begin);
		}
		piece_of[at] = pieces.size() - 1;
	}
	// The picked tiles read from their piece and detile into a packed linear buffer.
	std::vector<GpuTileInfo>         tiles;
	std::vector<vk::BufferImageCopy> regions;
	tiles.reserve(picks.size());
	regions.reserve(picks.size());
	uint64_t linear_total = 0;
	for (size_t at = 0; at < picks.size(); at++) {
		const auto& piece  = pieces[piece_of[at]];
		auto        tile   = plan.tiles[picks[at].index];
		auto        region = plan.regions[picks[at].index];
		if (picks[at].last_row != 0) {
			// A band: a shorter surface of the same width starting at its first row of blocks.
			TileBlockLayout block {};
			(void)TileGetBlockLayout(tile.family, tile.bytes_per_element, block);
			const uint32_t texel_height = plan.layout.surface.texture.texel_height;
			const uint32_t block_rows   = picks[at].last_row - picks[at].first_row;
			const uint32_t first        = picks[at].first_row * block.block_height; // element row
			const uint32_t count        = std::min(block_rows * block.block_height, tile.height - first);
			tile.height                 = count;
			tile.tiled_height           = block_rows * block.block_height;
			tile.tiled_size             = picks[at].end - picks[at].begin;
			tile.linear_size            = uint64_t {tile.pitch} * count * tile.bytes_per_element;
			region.imageOffset.y        = static_cast<int32_t>(first * texel_height);
			region.imageExtent.height   = std::min(count * texel_height, region.imageExtent.height - first * texel_height);
		}
		const auto linear_offset = (linear_total + 255) & ~uint64_t {255};
		region.bufferOffset       = linear_offset + (region.bufferOffset - tile.linear_offset);
		tile.linear_offset        = linear_offset;
		tile.tiled_offset         = piece.offset + (picks[at].begin - piece.vaddr);
		linear_total              = linear_offset + tile.linear_size;
		tiles.push_back(tile);
		regions.push_back(region);
	}
	const auto [source, source_offset] = m_buffer_cache.StageImagePieces(pieces, total);
	if (source == nullptr) {
		return PartialFail("stage");
	}
	const auto linear = m_tiler.Detile(source->Handle(), source_offset, total, linear_total, tiles,
	                                   source->Usage() == MemoryUsage::Upload);
	for (auto& region: regions) {
		region.bufferOffset += linear.offset;
	}
	image.Upload(regions, linear.buffer, linear.offset, linear.size);
	LiveCounters::Add(LiveCounters::PartialUploads);
	LiveCounters::Add(LiveCounters::PartialUploadBytes, total);
	LogPartialUpload(image, pieces.size(), total);
	return true;
}

// KYTY_SAMPLE_PENDING_HTILE_CLEAR (default 1; 0 off, read once): a one-layer depth surface whose HTile says it is fast
// cleared gets that clear before it is sampled. The clear was applied only where the image is bound as a depth target
// (renderDraw.cpp: the draw's load op, htile_load_decision); a surface the game cleared and then only samples kept the
// image's older contents, where the console's texture unit reads the cleared value through the HTile (Demon's Souls: the
// 1024x512 occlusion depth at 0x2b3970000 is HTile-cleared by a compute fill every frame and sampled to build its min/max
// pyramid, while occluders are drawn into it only in some stretches; it held the last stretch's occluders, a previous
// load's after a reload, and far shadow casters were culled). Exactness:
// - the extent: one-layer, one-level images only, the whole depth aspect. (A layered surface's clear bits are not exact
//   per slice: a target bind's clear marks every slice and consumes only its base slice's bit.)
// - the value: the fill's own, its Z range (htile_fill_depth_value) where the fill clears the depth (ZMask 0) or holds
//   one uniform depth, as the texture unit decodes a cleared tile; a fill not known (a clear of no recorded value) is
//   left pending, as before. (The target path takes a ZMask-0 fill's value from DB_DEPTH_CLEAR instead: the two differ
//   only where the game's HTile word and its register disagree.)
// - the stencil: a fill that also clears a compressed stencil plane (stencil_meta_clear) gets its depth cleared and
//   keeps its bit, so the next target bind still clears the stencil (DB_STENCIL_CLEAR, the bind's), and its depth again:
//   the same value over contents nothing changed in between but sampling (a write of the surface is a target bind,
//   which is that bind); sample_depth_done keeps a second sample from clearing it again. Without, the bit is consumed as
//   the target path consumes it, so a later target bind loads what the clear left;
// - the order: decided before the binding's upload and applied after it (which it overrides), recorded in the current
//   command buffer before the draw or dispatch that samples (ClearImage ends an open rendering, as PrepareDccClear's
//   colour clears do). A pending bit means no write of the surface since the clear (a depth write is a target bind,
//   which consumes it), so the clear never lands after a draw;
// - the paths: FindTexture (the normal path's draws and dispatches); the native and table paths, which bind without it,
//   leave a draw or dispatch sampling such a view to the normal path (SampleHtileClearPending: exactly where FindTexture
//   would clear), as they do a pending DCC clear;
// - a speculation (mode 4): asked as after its holes (HtileWouldClearLocked: Spec::KnownMeta first, as IsMetaCleared asks
//   it before its filter): a hole of its own that clears the surface (a fill) makes the sample's FindTexture clear at
//   the commit; else the record decides as on the GPU thread, a "not cleared" answer noted for the commit. Its table or
//   native use of such a view is refused, a hole that consumes the clear (ConsumeMeta); its recorder thread's
//   FindTexture clears nothing: refused (RecorderRefusal).
// Not covered: a sampled stencil aspect (its pending stencil clear stays the target bind's); an image bound later at the
// address without HTile keeps the record's bits (as the target path does).
// One line at the first clear of a surface and at every 256th: "Depth: pending HTile clear applied before a sample ...".
bool TextureCache::SampleHtileClearOn() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_SAMPLE_PENDING_HTILE_CLEAR");
		const bool  set   = value == nullptr || value[0] != '0';
		std::printf("Depth: a sampled depth surface's pending HTile clear applied first: %s (KYTY_SAMPLE_PENDING_HTILE_CLEAR=%s)\n",
		            set ? "on" : "off", set ? "0 turns it off" : "0");
		std::fflush(stdout);
		return set;
	}();
	return on;
}

// The HTile address of a sampled view the clear may apply to (0: none), and whether its stencil is compressed. (The
// image's and the binding's own fields only: no lock.)
uint64_t TextureCache::HtileSampleMeta(const Image& image, const ImageDesc& desc, bool* stencil_compressed) {
	if (desc.type != BindingType::Texture) return 0;
	const auto& meta = desc.info.metadata.kind == ImageMetadataKind::Htile ? desc.info.metadata : image.info.metadata;
	if (meta.kind != ImageMetadataKind::Htile || !image.info.IsDepth() || image.depth_id || image.info.resources.levels != 1 ||
	    image.info.resources.layers != 1 || desc.view_info.base_layer != 0)
		return 0;
	*stencil_compressed = meta.stencil_compressed;
	return meta.range.address;
}

// (m_lock held) The clear a fill record gives a sampled depth: whether there is one, its value, whether its bit stays.
TextureCache::HtileSampleClear TextureCache::HtileFillClearLocked(const MetaDataInfo& record, uint64_t meta,
                                                                  bool stencil_compressed) {
	if (record.type != MetaDataInfo::Type::HTile || !record.fill_known) return {};
	const auto decision = htile_load_decision(true, record.fill_value, true, stencil_compressed);
	if (!htile_fill_clears_depth(record.fill_value) && !decision.depth_uniform) return {};
	return {1u, meta, htile_fill_depth_value(record.fill_value, stencil_compressed), decision.stencil_meta_clear};
}

// (m_lock held) Whether FindTexture clears the sampled view of the HTile at `meta` (`clear`: that clear, as the record's
// fill gives it). `spec` (a speculation's thread): as after its holes. Its own hole that clears the surface (a fill,
// KnownMeta 1) makes the commit's FindTexture clear with that fill, which is not known here: yes. One that consumed it
// (0): no. Else the record, as on the GPU thread; an answer of "not cleared" noted for the commit (NoteMetaRead), and a
// clear another speculation's hole consumes first (ConsumedElsewhere) not this one's.
bool TextureCache::HtileWouldClearLocked(uint64_t meta, bool stencil_compressed, Spec::State* spec, HtileSampleClear* clear) {
	const auto  found  = m_surface_metas.find(meta);
	const auto* record = found != m_surface_metas.end() && found->second.type == MetaDataInfo::Type::HTile ? &found->second
	                                                                                                        : nullptr;
	*clear = record != nullptr ? HtileFillClearLocked(*record, meta, stencil_compressed) : HtileSampleClear {};
	const bool pending = record != nullptr && (record->clear_mask & 1u) != 0 && (record->sample_depth_done & 1u) == 0;
	if (spec == nullptr) return clear->slices != 0 && pending;
	if (const auto known = spec->KnownMeta(meta, 0, false); known >= 0) return known == 1;
	if (record != nullptr && (record->clear_mask & 1u) != 0 && !spec->ConsumedElsewhere(meta, 0))
		return clear->slices != 0 && pending; // (cleared: as the GPU thread's FindTexture decides it)
	spec->NoteMetaRead(meta, 0);
	return false;
}

TextureCache::HtileSampleClear TextureCache::HtileSampleClearLocked(const Image& image, const ImageDesc& desc) {
	bool       stencil_compressed = false;
	const auto meta               = HtileSampleMeta(image, desc, &stencil_compressed);
	if (meta == 0) return {};
	HtileSampleClear clear;
	if (CommandScheduler::ThreadRecorder() != nullptr) {
		// (A speculation's recorder thread clears nothing: where FindTexture would, the work is the GPU thread's.)
		if (HtileWouldClearLocked(meta, stencil_compressed, Spec::Current(), &clear))
			throw CommandScheduler::RecorderRefusal {"sampled depth's HTile clear"};
		return {};
	}
	return HtileWouldClearLocked(meta, stencil_compressed, nullptr, &clear) ? clear : HtileSampleClear {};
}

bool TextureCache::SampleHtileClearPending(const Image& image, const ImageDesc& desc, uint64_t* meta, bool* consume) {
	if (!SampleHtileClearOn()) return false;
	bool       stencil_compressed = false;
	const auto address            = HtileSampleMeta(image, desc, &stencil_compressed); // (before the lock)
	if (address == 0) return false;
	*meta     = address;
	auto* spec = Spec::Current();
	// (The GPU thread: a surface with no record has nothing pending. A speculation asks its holes first.)
	if (spec == nullptr && !MetaFilterMayHold(address)) return false;
	std::scoped_lock lock {m_lock};
	HtileSampleClear clear;
	const bool       would = HtileWouldClearLocked(address, stencil_compressed, spec, &clear);
	*consume               = clear.slices == 0 || !clear.keep; // (a hole's fill not known here: as a plain one)
	return would;
}

void TextureCache::ApplyHtileSampleClear(ImageId id, const HtileSampleClear& clear) {
	const auto found = m_surface_metas.find(clear.meta);
	if (found == m_surface_metas.end() || found->second.type != MetaDataInfo::Type::HTile) return;
	auto&          record = found->second;
	const auto&    image  = m_slot_images[id];
	vk::ClearValue value {};
	value.depthStencil = vk::ClearDepthStencilValue {clear.value, 0};
	ClearImage(m_scheduler.Current(), id, {vk::ImageAspectFlagBits::eDepth, 0, 1, 0, 1}, value);
	if (clear.keep) record.sample_depth_done |= 1u; // (the target bind still clears the stencil)
	else record.clear_mask &= ~1u;
	if (const auto clears = ++record.sample_clears; clears == 1 || clears % 256 == 0) {
		std::printf("Depth: pending HTile clear applied before a sample at 0x%llx (%s %ux%u, value %g%s): %llu times\n",
		            static_cast<unsigned long long>(image.info.data.address), vk::to_string(image.backing.format).c_str(),
		            image.info.extent.width, image.info.extent.height, static_cast<double>(clear.value),
		            clear.keep ? ", depth only: the stencil's left to the bind" : "", static_cast<unsigned long long>(clears));
		std::fflush(stdout);
	}
}

void TextureCache::PrepareDccClear(ImageId id, const ImageDesc& desc) {
	if (desc.info.metadata.kind != ImageMetadataKind::Dcc) {
		return;
	}
	auto&      image       = m_slot_images[id];
	bool       changed     = !(image.info.metadata == desc.info.metadata);
	if (changed) ++image.validity;
	if (changed && image.registered) NoteMetaSlot(image, false);
	image.info.metadata    = desc.info.metadata;
	if (changed && image.registered) NoteMetaSlot(image, true);
	if (changed) ImageSerials::Move(image.serial_slot);
	auto [entry, inserted] = m_surface_metas.try_emplace(
	    desc.info.metadata.range.address, MetaDataInfo {.type = MetaDataInfo::Type::Dcc});
	MetaFilterAdd(desc.info.metadata.range.address);
	changed |= inserted;
	auto& metadata = entry->second;
	if (!inserted && metadata.type == MetaDataInfo::Type::PendingDcc) {
		metadata.type = MetaDataInfo::Type::Dcc;
		changed       = true;
	} else if (metadata.type != MetaDataInfo::Type::Dcc) {
		EXIT("TextureCache: image reuses non-DCC metadata\n");
	}
	// (Only when the record changed: every DCC target acquisition passes here.)
	if (changed) MoveMeta(desc.info.metadata.range.address);
	if (metadata.clear_mask == 0 || image.info.resources.levels != 1 ||
	    desc.info.metadata.range.size == 0 || metadata.fill_size < desc.info.metadata.range.size) {
		return;
	}
	vk::ClearValue clear {};
	if (!DecodeDccClear(desc, image.backing.format, metadata.fill_value, clear.color)) {
		return;
	}
	const auto& view           = desc.view_info;
	const bool  volume_texture = image.info.IsVolume() && view.type == vk::ImageViewType::e3D;
	const auto  first          = volume_texture ? 0u : view.base_layer;
	const auto  count = volume_texture ? std::max(image.info.extent.depth >> view.base_level, 1u)
	                                   : view.layer_count;
	if (first >= 32 || count > 32 - first) {
		return;
	}
	// The metadata fill covers the complete allocation. Consume each layer only after its
	// native image contents exist; already materialized layers may have been rendered since.
	for (uint32_t layer = first; layer < first + count;) {
		if ((metadata.clear_mask & (1u << layer)) == 0) {
			layer++;
			continue;
		}
		const auto start = layer;
		uint32_t   mask  = 0;
		do {
			mask |= 1u << layer++;
		} while (layer < first + count && (metadata.clear_mask & (1u << layer)) != 0);
		ClearImage(m_scheduler.Current(), id,
		           {vk::ImageAspectFlagBits::eColor, view.base_level, view.level_count, start,
		            layer - start},
		           clear);
		metadata.clear_mask &= ~mask;
	}
}

void TextureCache::RefreshImage(ImageId id, bool window) {
	DeferredImageProtects protects {m_buffer_cache, m_page_manager};
	protects.Track([&] { TrackImage(id); });
	auto& image = m_slot_images[id];
	if (image.IsStencilModified()) {
		const auto [source, source_offset] =
		    m_buffer_cache.ObtainBufferForImage(image.info.stencil.address, image.info.stencil.size);
		if (source == nullptr) {
			EXIT("TextureCache: failed to obtain stencil upload source\n");
		}
		UploadStencil(image, *source, source_offset);
		image.ClearStencilModified();
	}
	if (image.IsMaybeCpuDirty()) {
		m_buffer_cache.ApplyImageProtects(); // (the hash reads the pages: a write after it has to fault)
		const auto hash = image.HashGuestEdges();
		if (image.NeedsMaybeCpuHash()) {
			image.SetMaybeCpuHash(hash);
			return;
		}
		(void)image.ResolveMaybeCpuHash(hash);
	}
	bool cpu_dirty = image.IsBufferModified() || image.IsDefinitelyCpuDirty();
	if (image.info.metadata.compression != VideoOutCompression::Uncompressed) {
		if (cpu_dirty) {
			EXIT("TextureCache: compressed guest image refresh is unsupported\n");
		}
		return;
	}
	if (!cpu_dirty) {
		return;
	}
	InitializeImage(id, window);
}

// A depth target binding writes only the layers its view covers. Of a depth array that is also dirty in other layers,
// only the dirty layers it covers are uploaded; the others stay dirty (their pages released: no write faults) until a
// binding covers them. The game's 80-layer shadow-map pool (320 MiB) renders shadows into layers 0-4 while its texture
// streamer tiles textures into free layers from the CPU: each shadow pass uploaded the layer being streamed (4 MiB per
// binding, 145 times = 600 MiB in one 101 ms frame at the Shrine).
bool TextureCache::RefreshDepthLayers(ImageId id, const ImageViewInfo& view) {
	auto&       image  = m_slot_images[id];
	const auto& info   = image.info;
	const auto  layers = info.resources.layers;
	if (!image.IsPartiallyCpuDirty() || image.IsBufferModified() || image.IsStencilModified() ||
	    image.IsMaybeCpuDirty() || image.track_addr != info.data.address || image.track_addr_end != info.data.End() ||
	    layers < 2 || view.layer_count == 0 ||
	    view.base_layer >= layers || view.layer_count > layers - view.base_layer ||
	    view.layer_count == layers || info.data.size % layers != 0 ||
	    (info.data.size / layers) % TRACKER_PAGE_SIZE != 0 || info.data.address % TRACKER_PAGE_SIZE != 0 ||
	    info.metadata.compression != VideoOutCompression::Uncompressed ||
	    UploadBinding(image) != BindingType::DepthTarget) {
		return false;
	}
	const uint32_t first = view.base_layer;
	const uint32_t last  = view.base_layer + view.layer_count;
	const uint64_t slice = info.data.size / layers;
	const uint64_t begin = info.data.address + slice * first;
	const uint64_t end   = info.data.address + slice * last;
	if (IntersectsRanges(image.CpuDirtyRanges(), begin, end)) {
		g_partial_fail = "";
		if (!UploadDepthPartial(image, first, last)) {
			return false;
		}
		// As FinishRefresh, for these layers: watched again before they count as clean.
		RetrackHoles(image, begin, end);
		image.RefreshRangeComplete(begin, end);
	}
	return true;
}

TextureCache::DepthLayers TextureCache::DepthLayersClean(const Image& image, uint32_t first, uint32_t last, ReadPath* path) {
	// (Read under a hold of m_lock and never a wait, in either mode: every write to what it reads (the image's dirty flags
	// and ranges, its tracked range, its backing) is made under the exclusive flag.
	// - This thread holding it already, exclusive (an UploadWindow open or not: the readers it admits only read, as this
	//   does) or shared: read directly, no new take (Held).
	// - Holding nothing, the shared mode on: one shared take that never waits (TextureCacheLock::try_lock_shared: the flag
	//   held by anyone, who may be draining the workers' readers, and no window open: refused), released after the read
	//   (Shared).
	// - Holding nothing, the shared mode off (a worker's query takes the exclusive flag too): the flag taken only if free
	//   (TextureCacheLock::try_lock: no spin, no wait), released after the read (Tried).
	// A try refused: Busy, nothing read (the stop stands).)
	const bool held = m_lock.OwnedByCurrentThread() || TextureCacheLock::HeldSharedHere();
	const auto how  = held ? ReadPath::Held : m_lock.SharedMode() ? ReadPath::Shared : ReadPath::Tried;
	if (how == ReadPath::Tried && !m_lock.try_lock()) return DepthLayers::Busy;
	if (how == ReadPath::Shared && !m_lock.try_lock_shared()) return DepthLayers::Busy;
	if (path != nullptr) *path = how;
	struct Hold {
		Hold(TextureCacheLock& taken, ReadPath kind) noexcept: lock(taken), how(kind) {}
		~Hold() {
			if (how == ReadPath::Shared) lock.unlock_shared();
			else if (how == ReadPath::Tried) lock.unlock();
		}
		Hold(const Hold&)            = delete;
		Hold& operator=(const Hold&) = delete;
		TextureCacheLock& lock;
		ReadPath          how;
	} hold {m_lock, how};
	const auto& info   = image.info;
	const auto  layers = info.resources.layers;
	// (UploadDepthPartial's own kind tests: a later refresh of any layers of it, in order or after this commit, is the
	// partial upload of the dirty layers it covers, never a whole one over the span's.)
	if (info.samples != 1 || image.backing.samples != 1 || info.HasStencil() || info.IsVolume() || info.resources.levels != 1 ||
	    Prospero::NumBytesPerElement(info.guest_format) != info.bytes_per_block ||
	    DepthAspectTransferBytes(info.pixel_format) != info.bytes_per_block)
		return DepthLayers::RefusedKind;
	// (RefreshDepthLayers' own tests, for the view [first, last); then its slice arithmetic.)
	if (!image.IsPartiallyCpuDirty() || image.IsBufferModified() || image.IsStencilModified() || image.IsMaybeCpuDirty() ||
	    image.track_addr != info.data.address || image.track_addr_end != info.data.End() || layers < 2 || first >= last ||
	    last > layers || last - first == layers || info.data.size % layers != 0 ||
	    (info.data.size / layers) % TRACKER_PAGE_SIZE != 0 || info.data.address % TRACKER_PAGE_SIZE != 0 ||
	    info.metadata.compression != VideoOutCompression::Uncompressed || UploadBinding(image) != BindingType::DepthTarget)
		return DepthLayers::Dirty;
	const uint64_t slice = info.data.size / layers;
	return IntersectsRanges(image.CpuDirtyRanges(), info.data.address + slice * first, info.data.address + slice * last)
	           ? DepthLayers::Dirty
	           : DepthLayers::Clean;
}

bool TextureCache::LevelRefreshCandidate(const Image& image) {
	// Textures the CPU writes and the GPU only samples (one written as a target or storage keeps whole refreshes),
	// without layers (a level is one range of bytes), on whole pages.
	const auto& info = image.info;
	return kyty_local_texture_levels_mode.load(std::memory_order_relaxed) != 0 &&
	       kyty_local_partial_image_dirty_mode.load(std::memory_order_relaxed) == 1 && PartialDirtyCandidate(image) &&
	       image.registered && !image.IsGpuModified() && !image.IsBufferModified() && !image.IsStencilModified() &&
	       !image.usage.storage && !image.usage.render_target && !image.usage.depth_target && !image.usage.video_out &&
	       !image.binding.is_target && !info.IsDepth() && !info.HasMetadata() && info.resources.layers == 1 &&
	       info.resources.levels > 1 && info.resources.levels <= info.mip_layout.size() &&
	       info.data.address % TRACKER_PAGE_SIZE == 0 && info.data.End() % TRACKER_PAGE_SIZE == 0;
}

// (ViewLevelBytes' range, worked out: [begin, end), end 0 when none.)
void TextureCache::LevelBytesFor(const ImageInfo& info, const ImageViewInfo& view, uint64_t& begin, uint64_t& end) {
	begin = 0, end = 0;
	const auto levels = info.resources.levels;
	if (view.base_level != 0 && levels <= info.mip_layout.size() && view.base_level < levels &&
	    view.level_count != 0 && view.level_count <= levels - view.base_level) {
		uint64_t first = UINT64_MAX, last = 0;
		for (uint32_t level = view.base_level; level < view.base_level + view.level_count; ++level) {
			first = std::min(first, info.mip_layout[level].offset);
			last  = std::max(last, info.mip_layout[level].offset + info.mip_layout[level].size);
		}
		// Every level whose bytes the range touches is in it whole (the levels of the mip tail share one block).
		for (bool grew = true; grew;) {
			grew = false;
			for (uint32_t level = 0; level < levels; ++level) {
				const auto& mip = info.mip_layout[level];
				if (mip.size == 0 || mip.offset >= last || mip.offset + mip.size <= first) continue;
				if (mip.offset < first || mip.offset + mip.size > last) {
					first = std::min(first, mip.offset);
					last  = std::max(last, mip.offset + mip.size);
					grew  = true;
				}
			}
		}
		// Levels left out (the range is not the whole image), on pages of their own: the range ends on page
		// boundaries.
		const auto from = info.data.address + first;
		const auto to   = info.data.address + std::min(last, info.data.size);
		if (first < last && from < to && (first != 0 || last < info.data.size) && from % TRACKER_PAGE_SIZE == 0 &&
		    to % TRACKER_PAGE_SIZE == 0) {
			begin = from;
			end   = to;
		}
	}
}

bool TextureCache::ViewLevelBytes(const Image& image, const ImageViewInfo& view, uint64_t& begin, uint64_t& end) {
	const auto key = view.base_level | view.level_count << 8u;
	// (Mode 4: a shared holder writes no cache of the image (another holder may read it meanwhile): another view's range
	// is worked out here, the image's cache left as it is (the same answer).)
	if (image.level_view != key && Spec::On() && TextureCacheLock::HeldSharedHere()) {
		LevelBytesFor(image.info, view, begin, end);
		return end != 0;
	}
	if (image.level_view != key) {
		image.level_view = key;
		LevelBytesFor(image.info, view, image.level_begin, image.level_end);
	}
	begin = image.level_begin;
	end   = image.level_end;
	return end != 0;
}

bool TextureCache::DirtyForView(const Image& image, const ImageDesc& desc) {
	uint64_t begin = 0, end = 0;
	return !image.IsPartiallyCpuDirty() || desc.type != BindingType::Texture || !LevelRefreshCandidate(image) ||
	       !ViewLevelBytes(image, desc.view_info, begin, end) || IntersectsRanges(image.CpuDirtyRanges(), begin, end);
}

// A sampled view reads its levels only. The game streams a texture in from its smallest levels and its T# starts at the
// first level loaded (2-2 walk: 185 first uploads of textures sampled from level 3, which of a 4096x4096 BC texture is
// 0.4 of its 21 MiB; the larger levels are bytes the game has not written yet). A whole refresh uploaded all of it, at
// first use and again after each level that came in: turning into a new view, ~1 GB in three frames (50-68 ms, the GPU
// behind on the PCIe transfers). Of a texture dirty below the view's levels, only the dirty bytes of its levels (and of
// the levels sharing their pages) are uploaded; the others stay dirty, their pages released (no write faults while the
// game streams them in), until a view covers them (the game lowers the T#'s base level once a level is loaded).
bool TextureCache::RefreshTextureLevels(ImageId id, const ImageViewInfo& view) {
	auto&       image = m_slot_images[id];
	const auto& info  = image.info;
	uint64_t    begin = 0, end = 0;
	if (!image.IsDefinitelyCpuDirty() || image.IsMaybeCpuDirty() || !LevelRefreshCandidate(image) ||
	    !ViewLevelBytes(image, view, begin, end)) {
		return false;
	}
	const bool whole = !image.IsPartiallyCpuDirty();
	if (whole ? image.IsTracked()
	          : image.track_addr != info.data.address || image.track_addr_end != info.data.End()) {
		return false;
	}
	if (!whole && !IntersectsRanges(image.CpuDirtyRanges(), begin, end)) {
		return true; // its levels are current
	}
	// Watched before the guest bytes are read (as RefreshImage's TrackImage): a write after the read faults.
	if (whole) {
		image.track_addr     = info.data.address;
		image.track_addr_end = info.data.End();
		m_page_manager.UpdatePageWatchers<true>(begin, end - begin);
		if (info.data.address < begin) Image::AddRange(image.untracked_holes, info.data.address, begin);
		if (end < info.data.End()) Image::AddRange(image.untracked_holes, end, info.data.End());
		image.NarrowCpuDirty();
		LiveCounters::Add(LiveCounters::LevelSkippedBytes, info.data.size - (end - begin));
	} else {
		RetrackHoles(image, begin, end);
	}
	g_partial_fail = "";
	if (!UploadImagePartial(image, begin, end)) {
		return false; // (RefreshImage watches the rest again and uploads what is dirty)
	}
	image.staged_ring = nullptr;
	image.RefreshRangeComplete(begin, end);
	LiveCounters::Add(LiveCounters::LevelRefreshes);
	return true;
}

// (upload_at_copy; textureCache.h) EXACT: the same steps as RefreshTextureLevels' partial path (the range watched again
// before its bytes are read, so a guest write after the read faults and dirties it; the dirty bytes uploaded; the range
// marked complete), made ~one frame earlier: right after the guest's copy instead of at the first view. Only levels the
// image holds (info.resources.levels), whole and on whole pages, as a view's range is grown.
void TextureCache::UploadLevelAhead(uint64_t vaddr, uint64_t size) {
	if (size == 0) return;
	const uint64_t page = TRACKER_PAGE_SIZE;
	const uint64_t from = vaddr & ~(page - 1), to = (vaddr + size + page - 1) & ~(page - 1);
	std::scoped_lock lock {m_lock};
	for (const auto id: FindImagesInRegion(from, to - from, false)) {
		auto* found = m_slot_images.try_get(id);
		if (found == nullptr) continue;
		auto&       image = *found;
		const auto& info  = image.info;
		if (image.recorte != 0) continue; // (vram-recorte: its levels below stay dirty; a view of them makes it again)
		if (!LevelRefreshCandidate(image) || !image.IsPartiallyCpuDirty() || image.IsMaybeCpuDirty() ||
		    image.track_addr != info.data.address || image.track_addr_end != info.data.End())
			continue;
		const uint64_t lo = std::max(vaddr, info.data.address) - info.data.address;
		const uint64_t hi = std::min(vaddr + size, info.data.End()) - info.data.address;
		if (lo >= hi) continue;
		const auto levels = info.resources.levels;
		uint64_t   first = UINT64_MAX, last = 0;
		for (uint32_t level = 0; level < levels; ++level) {
			const auto& mip = info.mip_layout[level];
			if (mip.size == 0 || mip.offset >= hi || mip.offset + mip.size <= lo) continue;
			first = std::min(first, mip.offset);
			last  = std::max(last, mip.offset + mip.size);
		}
		if (first >= last) continue; // (bytes of no level the image holds)
		for (bool grew = true; grew;) { // (the levels sharing those bytes, whole, as ViewLevelBytes)
			grew = false;
			for (uint32_t level = 0; level < levels; ++level) {
				const auto& mip = info.mip_layout[level];
				if (mip.size == 0 || mip.offset >= last || mip.offset + mip.size <= first) continue;
				if (mip.offset < first || mip.offset + mip.size > last) {
					first = std::min(first, mip.offset);
					last  = std::max(last, mip.offset + mip.size);
					grew  = true;
				}
			}
		}
		const uint64_t begin = info.data.address + first, end = info.data.address + std::min(last, info.data.size);
		if (begin >= end || begin % page != 0 || end % page != 0) continue;
		if (!IntersectsRanges(image.CpuDirtyRanges(), begin, end)) continue; // (already current)
		RetrackHoles(image, begin, end);
		g_partial_fail = "";
		if (!UploadImagePartial(image, begin, end)) continue; // (left dirty: the view's own refresh uploads it)
		image.staged_ring = nullptr;
		image.RefreshRangeComplete(begin, end);
	}
}

void TextureCache::AssociateStencil(ImageId depth_id, GuestRange stencil) {
	if (!stencil.Valid()) {
		EXIT("TextureCache: invalid stencil association range\n");
	}
	auto& depth = m_slot_images[depth_id];
	if (!depth.info.IsDepth() || !depth.info.HasStencil()) {
		EXIT("TextureCache: stencil association requires a depth/stencil image\n");
	}

	// (Not an image the GPU draws or writes to at that address: memory it shares with the stencil plane (a pool of
	// targets reused while an area loads) made it the depth image's from then on, and the next draw to it ended the
	// emulator, "color target requires rediscovery before final acquisition" (issue #94, fast travel to 1-1). A record of
	// its own beside it.)
	ImageId association {};
	for (const auto id: FindImagesInRegion(stencil.address, stencil.size, false)) {
		const auto owner = m_slot_images.try_get(id);
		if (owner == nullptr || owner->info.data.address != stencil.address) continue;
		if (!owner->usage.render_target && !owner->usage.depth_target && !owner->usage.storage) {
			association = id;
		} else if (static std::atomic<uint32_t> reports {0}; reports.fetch_add(1, std::memory_order_relaxed) < 4) {
			std::printf("TextureCache: a %s target at 0x%llx shares its memory with a depth image's stencil: kept apart\n",
			            owner->usage.depth_target ? "depth" : "color", static_cast<unsigned long long>(stencil.address));
		}
	}
	if (!association) {
		ImageInfo info {};
		info.data   = stencil;
		info.extent = depth.info.extent;
		association = InsertImage(info);
	}
	auto& record = m_slot_images[association];
	TouchImage(record);
	if (record.depth_id != depth_id) ++record.validity;
	record.depth_id = depth_id;
	if (std::find(m_stencil_associations.begin(), m_stencil_associations.end(), association) ==
	    m_stencil_associations.end()) {
		m_stencil_associations.push_back(association);
	}
}

bool TextureCache::HoldsImage(const ImageInfo& info) {
	if (info.data.Empty()) return false;
	std::scoped_lock          lock {m_lock};
	ImagePageTable::PageRange pages {};
	if (!ImagePageTable::TryGetPageRange(info.data.address, info.data.size, pages)) return false;
	const auto* owners = m_image_page_table.Find(pages.first);
	if (owners == nullptr) return false;
	bool held = false;
	owners->ForEach([&](ImageId id) {
		const auto* image = m_slot_images.try_get(id);
		held              = held || (image != nullptr && image->registered && SameBacking(image->info, info, false));
	});
	return held;
}

// descriptors.cpp HoldLayerRange: `info` holds the layers of a one-level array a sampled view reads, slices one after
// another. An image of the same shape whose layers lie on the same grid of slices holds the same texture in the same
// bytes, so it can serve the view: one holding all these layers (`info` becomes its own, `first` the view's first layer
// in it), or else the ones over part of them grow into one image of all their layers, made once: their layers copied on
// the GPU, the others uploaded, and they go. The game's texture pools are sampled through views from a few first layers
// to a last one that grows as more streams in: each became an image of its own (0.8-3.6 GB a piece on a 16 GB RX 9070,
// with the whole pool's beside them), each larger last layer a new image uploaded whole beside the old one (3.2 s
// frames), until the GPU's memory was full and the emulator exited (issue #49). Without such images `info` stays.
void TextureCache::HoldLayers(ImageInfo& info, uint32_t& first) {
	first             = 0;
	const auto layers = info.resources.layers;
	if (info.data.Empty() || layers == 0 || info.resources.levels != 1 || info.data.size % layers != 0 ||
	    info.mip_layout[0].offset != 0 || info.mip_layout[0].size != info.data.size) {
		return;
	}
	const uint64_t slice   = info.data.size / layers;
	const auto     on_grid = [&](const ImageInfo& held) {
		return held.resources.levels == 1 && held.resources.layers != 0 &&
		       held.data.size == slice * held.resources.layers && held.samples == info.samples && held.type == info.type &&
		       held.pixel_format == info.pixel_format && held.guest_format == info.guest_format &&
		       held.extent == info.extent && held.pitch == info.pitch && held.bytes_per_block == info.bytes_per_block &&
		       held.tile_mode == info.tile_mode && held.bgra16 == info.bgra16 && !held.HasMetadata() &&
		       !held.HasStencil() && held.mip_layout[0].offset == 0 && held.mip_layout[0].size == held.data.size &&
		       held.mip_layout[0].pitch == info.mip_layout[0].pitch &&
		       held.mip_layout[0].height == info.mip_layout[0].height &&
		       (std::max(held.data.address, info.data.address) - std::min(held.data.address, info.data.address)) % slice ==
		           0;
	};
	const auto           view_address = info.data.address;
	ImageInfo            grown        = info;
	std::vector<ImageId> parts;
	{
		std::scoped_lock lock {m_lock};
		// (One holding them all is over their first page: the lookup of every draw that binds them looks there alone.)
		ImageId                   holder {};
		ImagePageTable::PageRange pages {};
		if (!ImagePageTable::TryGetPageRange(info.data.address, info.data.size, pages)) return;
		if (const auto* owners = m_image_page_table.Find(pages.first)) {
			owners->ForEach([&](ImageId id) {
				const auto* image = m_slot_images.try_get(id);
				if (image == nullptr || !image->registered || !on_grid(image->info) ||
				    image->info.data.address > info.data.address || image->info.data.End() < info.data.End()) {
					return;
				}
				if (!holder || image->info.data.size < m_slot_images[holder].info.data.size) holder = id;
			});
		}
		if (holder) {
			info  = m_slot_images[holder].info;
			first = static_cast<uint32_t>((view_address - info.data.address) / slice);
			return;
		}
		uint64_t begin = info.data.address;
		uint64_t end   = info.data.End();
		for (const auto id: FindImagesInRegion(info.data.address, info.data.size, false)) {
			const auto* image = m_slot_images.try_get(id);
			if (image == nullptr || !image->registered || !on_grid(image->info) || !GuestTexture(*image)) continue;
			parts.push_back(id);
			begin = std::min(begin, image->info.data.address);
			end   = std::max(end, image->info.data.End());
		}
		if (parts.empty()) return;
		grown.data               = {begin, end - begin};
		grown.resources.layers   = static_cast<uint32_t>((end - begin) / slice);
		grown.mip_layout[0].size = grown.data.size;
		if ((end - begin) / slice > m_graphics.GetPhysicalDeviceProperties().limits.maxImageArrayLayers ||
		    RecentlyFailed(grown)) {
			return;
		}
	}
	// (A speculation's thread building an image set (spec_worker_sets) only reads: growing the image inserts, tracks,
	// copies and uploads through the buffer cache's staging, all the GPU thread's. The set is refused; the GPU thread
	// builds it and grows the image there.)
	if (ReadOnly()) return ReadOnlyFail("worker set: hold layers");
	// (Guest memory current before its bytes are uploaded, as FindImage does.)
	m_buffer_cache.DrainGuestReadback(grown.data.address, grown.data.size);
	std::scoped_lock lock {m_lock};
	const auto       id = InsertImage(grown, true);
	if (!id) return;
	if (const auto* part = m_slot_images.try_get(parts.front())) m_slot_images[id].usage = part->usage;
	DeferredImageProtects protects {m_buffer_cache, m_page_manager};
	protects.Track([&] { TrackImage(id); });
	std::vector<std::pair<uint64_t, uint64_t>> uploads {{grown.data.address, grown.data.End()}};
	for (const auto part: parts) {
		const auto* image = m_slot_images.try_get(part);
		if (image == nullptr || !image->registered) continue;
		CopyImageMip(id, part, 0, static_cast<uint32_t>((image->info.data.address - grown.data.address) / slice));
		// (One whose pages a write may have touched since gives its layers from guest memory instead.)
		if (const auto& copied = m_slot_images[part]; !copied.IsCpuDirty()) {
			Image::SubtractRange(uploads, copied.info.data.address, copied.info.data.End());
		}
	}
	// The layers no image held: uploaded alone. (Otherwise it stays dirty as made, and its first use uploads all of it.)
	if (auto& image = m_slot_images[id]; uploads.empty() || UploadImageChunked(image, &uploads)) {
		image.staged_ring = nullptr;
		if (image.IsCpuDirty()) FinishRefresh(image);
	}
	for (const auto part: parts) {
		auto* image = m_slot_images.try_get(part);
		if (image == nullptr || !image->registered) continue;
		if (image->binding.is_bound || image->binding.is_target) image->binding.needs_rebind = true;
		FreeImage(part, "layer-range");
	}
	static std::atomic<uint32_t> reports {0};
	if (reports.fetch_add(1, std::memory_order_relaxed) < 32) {
		std::printf("TextureCache: layers 0x%llx+0x%llx (%u) held with %zu image(s) beside them as one of %u layers "
		            "(0x%llx)\n",
		            static_cast<unsigned long long>(view_address), static_cast<unsigned long long>(info.data.size), layers,
		            parts.size(), grown.resources.layers, static_cast<unsigned long long>(grown.data.address));
		std::fflush(stdout);
	}
	info  = grown;
	first = static_cast<uint32_t>((view_address - grown.data.address) / slice);
}

// (Mode 4, FindImageReadOnly) FindImage's loop (`merged`: the image picked so far, whose info the next candidate is resolved
// against; the view's level and layer those of the last candidate's answer) with ResolveOverlap's branches in its order,
// read only: a branch that would free, make, merge, copy into or note anything ends it; one that returns the merged image
// or none changes nothing. A depth image or request (ResolveDepthOverlap), a block image under a plain request
// (ResolveBlockTexelOverlap's first test) and a candidate the request contains (CopyImageMip, or freed as a target by a
// draw's own binding state, which a worker's lookup does not know) end it whatever they would do. Stale-image frees are
// judged by the frame counter now (an image not old enough now gives the merged image, as FindImage then). After the loop
// FindImage's own tests: the pick of another format (exact_format) or without the request's resources is freed or aliased
// and an image inserted: refused; and the pick must be GPU-owned.
ImageId TextureCache::ResolveOverlapReadOnly(ImageDesc& desc, bool exact_format, const ImageIds& candidates,
                                             std::pair<int32_t, int32_t>* view) {
	const auto frame      = m_frame.load(std::memory_order_relaxed);
	ImageId    merged     {};
	int32_t    view_mip   = -1;
	int32_t    view_layer = -1;
	for (const auto candidate: candidates) {
		view_mip          = -1;
		view_layer        = -1;
		const auto* owner = m_slot_images.try_get(candidate);
		if (owner == nullptr) continue; // ({merged})
		if (owner->recorte != 0) return {}; // (vram-recorte: the in-order ResolveOverlap frees it)
		const auto& cached         = *owner;
		const auto& requested      = merged ? m_slot_images[merged].info : desc.info;
		const bool  safe_to_delete = frame - std::min(frame, cached.frame_accessed_last) > NumFramesBeforeRemoval;
		if (requested.data.address == cached.info.data.address) {
			if (requested.BlockExtent() != cached.info.BlockExtent() ||
			    requested.bytes_per_block * requested.samples != cached.info.bytes_per_block * cached.info.samples) {
				if (safe_to_delete) return {};
				continue;
			}
			if (cached.info.IsDepth() || requested.IsDepth()) return {};
			if (requested.IsBlock() != cached.info.IsBlock()) return {};
			if (requested.data.size == cached.info.data.size && (requested.IsVolume() || cached.info.IsVolume())) return {};
			if (requested.tile_mode != cached.info.tile_mode ||
			    (requested.resources == cached.info.resources && requested.mip_layout != cached.info.mip_layout)) {
				if (safe_to_delete) return {};
				continue;
			}
			if (requested.data.size == cached.info.data.size && requested.resources == cached.info.resources &&
			    requested.type == cached.info.type && requested.extent.width > cached.info.extent.width &&
			    requested.extent.height >= cached.info.extent.height && requested.extent.depth >= cached.info.extent.depth &&
			    ImageViewOps::FormatsCompatible(cached.info.pixel_format, requested.pixel_format))
				return {};
			if (requested.pixel_format != cached.info.pixel_format || requested.data.size <= cached.info.data.size) {
				const auto  id   = merged ? merged : candidate;
				const auto* pick = m_slot_images.try_get(id);
				if (pick != nullptr && ImageViewOps::FormatsCompatible(pick->info.pixel_format, requested.pixel_format))
					merged = id; // (the view's level and layer: ResolveOverlap's defaults)
				continue;
			}
			return {}; // (an image made, an alias noted, or FindImage's EXIT)
		}
		if (requested.data.address > cached.info.data.address) {
			const int32_t mip   = requested.MipOf(cached.info);
			const int32_t layer = mip >= 0 ? requested.SliceOf(cached.info, mip) : -1;
			if (layer >= 0) {
				merged     = candidate;
				view_mip   = mip;
				view_layer = layer;
			} else if (safe_to_delete) {
				return {};
			}
			continue;
		}
		const int32_t mip = cached.info.MipOf(requested);
		if (mip >= 0 && cached.info.SliceOf(requested, mip) >= 0) return {};
	}
	if (!merged) return {};
	const auto& image = m_slot_images[merged];
	// (FindImage's tests after the loop: either failing frees or notes an alias, and inserts.)
	if ((exact_format && image.info.pixel_format != desc.info.pixel_format) || !image.info.resources.Contains(desc.info.resources))
		return {};
	if (!image.IsGpuModified()) return {};
	if (view_mip >= 0) desc.view_info.base_level = static_cast<uint32_t>(view_mip);
	if (view_layer >= 0) desc.view_info.base_layer = static_cast<uint32_t>(view_layer);
	if (view != nullptr) *view = {view_mip, view_layer};
	return merged;
}

const char* TextureCache::StorageChanges(const Image& image) {
	if (!image.registered || image.depth_id || image.binding.needs_rebind) return "worker storage: image not current";
	if (image.info.HasMetadata()) return "worker storage: metadata";
	if (!image.IsGpuModified()) return "worker storage: not GPU-owned";
	if (image.IsCpuDirty() || image.IsBufferModified() || image.IsStencilModified()) return "worker storage: upload";
	if (!image.untracked_holes.empty() || image.track_addr != image.info.data.address ||
	    image.track_addr_end != image.info.data.End())
		return "worker storage: untracked";
	if (!image.info.IsTiled()) return "worker storage: linear";
	if (!image.usage.storage) return "worker storage: first storage use";
	return nullptr;
}

// spec_copy_image_refuse: the bytes of an image a speculation's set binds, written by its own open segment (a copy or
// guest memory write it journaled, made in its After; a range its work writes on the GPU, obtained in its Before):
// the normal path's binding comes after them in order and uploads them, this one before them (a pending image's
// completion too: TableCompletePendingImages uploads in Before). A refusal then, as the depth layers2 target's test (its
// bytes or its metadata).
static bool OpenSegmentWrote(const ImageInfo& info) {
	if (info.data.Empty() || !Spec::CopyImageRefuseOn()) return false;
	const auto* spec = Spec::Current();
	if (spec == nullptr || !spec->OpenSegmentWritesAny() || !spec->OpenSegmentWritesImage(info)) return false;
	if (TextureCache::ReadOnlyFailed() == nullptr) LiveCounters::Add(LiveCounters::SpecImageOpenWritesN);
	TextureCache::ReadOnlyFail("worker set: written in its segment");
	return true;
}

// spec_worker_sets: FindImage on a speculation's thread building an image set (ReadOnlyScope). The exact
// match FindImage's first lookups find (the last image of the same backing, by the page table or the region), registered,
// current and holding the view's resources; anything FindImage would make, merge, free, alias or replace is a failure.
// (DrainGuestReadback is a speculation's no-op anyway: its ranges are obtained again when it is committed.)
// Mode 4: a storage view's as well, never left pending, its image one whose guest aliases FindImage would not free
// (FreeGuestAliases) and on which FindTexture would change nothing (StorageChanges); and with no exact match, a sampled or
// storage view's image as ResolveOverlap picks it, read only (ResolveOverlapReadOnly), the checks below as for any.
ImageId TextureCache::FindImageReadOnly(ImageDesc& desc, bool exact_format) {
	const bool mode4   = kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4;
	const bool storage = desc.type == BindingType::Storage && mode4;
	if (desc.type != BindingType::Texture && !storage) return ReadOnlyFail("worker set: not a texture"), ImageId {};
	// (Mode 4: memory a no-image target of this translation covers, from its capture on: in order its image is there from
	// that draw on (its commit makes it ahead of the segment's replay); a lookup there is not translated against it.)
	if (!desc.info.data.Empty() && SpecVirtualOverlap(desc.info.data.address, desc.info.data.size))
		return ReadOnlyFail("worker: a no-image target's memory"), ImageId {};
	const ReadLock lock {m_lock}; // (mode 4: shared on a speculation's thread)
	if (desc.info.data.Empty()) {
		const auto type = desc.info.type == Prospero::ImageType::kColor1D || desc.info.type == Prospero::ImageType::kColor3D
		                      ? desc.info.type
		                      : Prospero::ImageType::kColor2D;
		const auto found = m_null_images.find(std::pair {desc.info.pixel_format, type});
		if (found == m_null_images.end()) return ReadOnlyFail("worker set: new null image"), ImageId {};
		return found->second;
	}
	ImageId result {};
	if (kyty_local_preparation_lookup_mode.load(std::memory_order_relaxed) != 0) {
		ImagePageTable::PageRange pages {};
		if (ImagePageTable::TryGetPageRange(desc.info.data.address, desc.info.data.size, pages)) {
			if (const auto* owners = m_image_page_table.Find(pages.first)) {
				owners->ForEach([&](ImageId id) {
					const auto* image = m_slot_images.try_get(id);
					if (image != nullptr && SameBacking(image->info, desc.info, exact_format)) result = id;
				});
			}
		}
	}
	ImageIds candidates;
	if (!result) {
		candidates = FindImagesInRegion(desc.info.data.address, desc.info.data.size, false);
		for (const auto id: candidates)
			if (SameBacking(m_slot_images[id].info, desc.info, exact_format)) result = id;
		if (!result && mode4) result = ResolveOverlapReadOnly(desc, exact_format, candidates);
	}
	if (!result) {
		if (storage) return ReadOnlyFail("worker storage: no image"), ImageId {};
		if (OpenSegmentWrote(desc.info)) return ImageId {};
		if (t_pending_images_ok && !desc.info.HasMetadata()) return t_pending_hit = true, ImageId {}; // (spec_worker_images)
		return ReadOnlyFail("worker set: no image"), ImageId {};
	}
	auto& image = m_slot_images[result];
	// (Mode 4: an image being uploaded with the readers let in (UploadWindow), found or among those the pick looked at: not
	// current.)
	if (m_lock.SharedMode()) {
		bool refreshing = image.refreshing;
		for (const ImageId id: candidates)
			if (const auto* other = m_slot_images.try_get(id); other != nullptr && other->refreshing) refreshing = true;
		if (refreshing) return ReadOnlyFail("worker set: image refreshing"), ImageId {};
	}
	if (OpenSegmentWrote(image.info) || OpenSegmentWrote(desc.info)) return ImageId {};
	if (storage) {
		if (exact_format && image.info.pixel_format != desc.info.pixel_format)
			return ReadOnlyFail("worker storage: image format"), ImageId {};
		if (!image.info.resources.Contains(desc.info.resources)) return ReadOnlyFail("worker storage: image resources"), ImageId {};
		// (FindImage frees the guest aliases of an image bound for writing: FreeGuestAliases' own test, read only.)
		if (m_guest_aliases != 0) {
			bool                      aliased = false;
			ImagePageTable::PageRange pages {};
			if (ImagePageTable::TryGetPageRange(image.info.data.address, 1, pages))
				if (const auto* owners = m_image_page_table.Find(pages.first))
					owners->ForEach([&](ImageId id) {
						const auto* other = m_slot_images.try_get(id);
						aliased |= id != result && other != nullptr && other->guest_alias &&
						           other->info.data.address == image.info.data.address && GuestTexture(*other);
					});
			if (aliased) return ReadOnlyFail("worker storage: guest alias"), ImageId {};
		}
		if (const char* why = StorageChanges(image)) return ReadOnlyFail(why), ImageId {};
		TouchImage(image); // (a speculation's: noted for its commit)
		return result;
	}
	if (!image.registered || image.depth_id || image.binding.needs_rebind) {
		// (spec_worker_images, mode 4: a sampled view's own-backing image unregistered or replaced, left to the commit as a
		// missing one is: FindImage there finds or makes what the in-order lookup does. Not under a depth association, nor
		// with metadata on either side.)
		if (t_pending_images_ok && !image.depth_id && !image.info.HasMetadata() && !desc.info.HasMetadata() &&
		    SameBacking(image.info, desc.info, false))
			return t_pending_hit = true, ImageId {};
		return ReadOnlyFail("worker set: image not current"), ImageId {};
	}
	if (exact_format && image.info.pixel_format != desc.info.pixel_format)
		return ReadOnlyFail("worker set: image format"), ImageId {};
	if (!image.info.resources.Contains(desc.info.resources)) return ReadOnlyFail("worker set: image resources"), ImageId {};
	// (vram-recorte: a view below a trimmed image's first level: the in-order FindImage makes it again)
	if (VramRecorte::MustRebuild(image.recorte, true, desc.view_info.base_level))
		return ReadOnlyFail("worker set: vram-recorte"), ImageId {};
	TouchImage(image); // (a speculation's: noted for its commit)
	return result;
}

bool TextureCache::GuestAliasedAt(ImageId id) {
	if (m_guest_aliases == 0) return false;
	const auto*               written = m_slot_images.try_get(id);
	ImagePageTable::PageRange pages {};
	if (written == nullptr || !ImagePageTable::TryGetPageRange(written->info.data.address, 1, pages)) return false;
	bool aliased = false;
	if (const auto* owners = m_image_page_table.Find(pages.first))
		owners->ForEach([&](ImageId other_id) {
			const auto* other = m_slot_images.try_get(other_id);
			aliased |= other_id != id && other != nullptr && other->guest_alias &&
			           other->info.data.address == written->info.data.address && GuestTexture(*other);
		});
	return aliased;
}

// (Mode 4, a worker's capture of a new draw state: RenderExecutor::WorkerCaptureTargets) FindImage on its thread for a
// colour or depth target (ReadOnlyScope with t_read_only_targets): FindImage's first lookups' exact match (the last image
// of the same backing), registered, current, holding the view's resources, already used as that kind of target, with no
// guest alias the in-order FindImage of a target would free (FreeGuestAliases); a colour target with no exact match whose
// in-order FindImage would reuse an existing image (ResolveOverlapReadOnly's pick, noted in t_adopt_picks, the same tests
// after it); a colour target with nothing on its pages (the in-order FindImage makes it fresh, with no overlap to resolve)
// and no metadata or DCC metadata: a hit (t_virtual_hit), made by the commit (AcquireVirtualTargetAtCommit). Anything else
// fails (ReadOnlyFail): nothing is made, merged, freed, bound or drained.
ImageId TextureCache::FindTargetReadOnly(ImageDesc& desc, bool exact_format) {
	if (desc.type != BindingType::RenderTarget && desc.type != BindingType::DepthTarget)
		return ReadOnlyFail("worker capture: not a target"), ImageId {};
	if (desc.info.data.Empty()) return ReadOnlyFail("worker capture: no target memory"), ImageId {};
	if (SpecVirtualOverlap(desc.info.data.address, desc.info.data.size))
		return ReadOnlyFail("worker: a no-image target's memory"), ImageId {};
	const bool     color = desc.type == BindingType::RenderTarget;
	const ReadLock lock {m_lock}; // (mode 4: shared on a speculation's thread)
	ImageId        result {};
	if (kyty_local_preparation_lookup_mode.load(std::memory_order_relaxed) != 0) {
		ImagePageTable::PageRange pages {};
		if (ImagePageTable::TryGetPageRange(desc.info.data.address, desc.info.data.size, pages)) {
			if (const auto* owners = m_image_page_table.Find(pages.first)) {
				owners->ForEach([&](ImageId id) {
					const auto* image = m_slot_images.try_get(id);
					if (image != nullptr && SameBacking(image->info, desc.info, exact_format)) result = id;
				});
			}
		}
	}
	ImageIds candidates;
	if (!result) {
		candidates = FindImagesInRegion(desc.info.data.address, desc.info.data.size, false);
		for (const auto id: candidates)
			if (SameBacking(m_slot_images[id].info, desc.info, exact_format)) result = id;
		if (!result && color && t_adopt_targets_ok && !candidates.empty()) {
			std::pair<int32_t, int32_t> view {-1, -1}; // (the view the mirror sets: kept with the pick)
			if (const auto pick = ResolveOverlapReadOnly(desc, exact_format, candidates, &view); pick && !GuestAliasedAt(pick)) {
				result = pick;
				t_adopt_picks.push_back({desc.info.data.address, pick, m_slot_images[pick].serial, exact_format, view.first,
				                         view.second});
			}
		}
	}
	if (!result) {
		if (color && t_virtual_targets_ok &&
		    (!desc.info.HasMetadata() || desc.info.metadata.kind == ImageMetadataKind::Dcc) &&
		    FindImagesInRegion(desc.info.data.address, desc.info.data.size, true).empty())
			return t_virtual_hit = true, ImageId {};
		return ReadOnlyFail("worker capture: no image"), ImageId {};
	}
	auto& image = m_slot_images[result];
	// (Mode 4: an image being uploaded with the readers let in (UploadWindow), found or among those the pick looked at: not
	// current.)
	if (m_lock.SharedMode()) {
		bool refreshing = image.refreshing;
		for (const ImageId id: candidates)
			if (const auto* other = m_slot_images.try_get(id); other != nullptr && other->refreshing) refreshing = true;
		if (refreshing) return ReadOnlyFail("worker set: image refreshing"), ImageId {};
	}
	if (OpenSegmentWrote(image.info) || OpenSegmentWrote(desc.info)) return ImageId {};
	if (!image.registered || image.depth_id || image.binding.needs_rebind)
		return ReadOnlyFail("worker capture: image not current"), ImageId {};
	if (exact_format && image.info.pixel_format != desc.info.pixel_format)
		return ReadOnlyFail("worker set: image format"), ImageId {};
	if (!image.info.resources.Contains(desc.info.resources)) return ReadOnlyFail("worker set: image resources"), ImageId {};
	if (color ? !image.usage.render_target : !image.usage.depth_target)
		return ReadOnlyFail("worker capture: not a target yet"), ImageId {};
	if (GuestAliasedAt(result)) return ReadOnlyFail("worker capture: guest alias"), ImageId {};
	TouchImage(image); // (a speculation's: noted for its commit)
	return result;
}

bool TextureCache::FindTargetViewReadOnly(ImageId id, const ImageDesc& desc, TargetView& out) {
	const ReadLock lock {m_lock}; // (mode 4: shared on a speculation's thread)
	auto*          image = m_slot_images.try_get(id);
	if (image == nullptr) return ReadOnlyFail("worker capture: image gone"), false;
	if (!image->registered || image->depth_id || image->binding.needs_rebind || (m_lock.SharedMode() && image->refreshing))
		return ReadOnlyFail("worker capture: image not current"), false;
	if (desc.type == BindingType::RenderTarget ? !image->usage.render_target : !image->usage.depth_target)
		return ReadOnlyFail("worker capture: not a target yet"), false;
	if (image->backing.samples != desc.info.samples) return ReadOnlyFail("worker capture: samples"), false;
	const auto view = image->FindView(desc.view_info, true);
	if (!view) return ReadOnlyFail("worker capture: new view"), false;
	TouchImage(*image); // (a speculation's: noted for its commit)
	out.view   = view;
	out.serial = image->serial;
	return true;
}

bool TextureCache::AdoptedTargetCurrent(const ImageInfo& requested, const AdoptPick& pick) {
	std::scoped_lock lock {m_lock};
	const auto*      image = m_slot_images.try_get(pick.id);
	if (image == nullptr || image->serial != pick.serial || !image->registered || image->depth_id || image->binding.needs_rebind)
		return false;
	// (The same pick now: FindImage's loop over those images, read only; a stale one it would free refuses. And the same
	// view: a level / layer inside the image, which FindImage sets afresh at each candidate.)
	ImageDesc desc;
	desc.type                              = BindingType::RenderTarget;
	desc.info                              = requested;
	const auto                  candidates = FindImagesInRegion(requested.data.address, requested.data.size, false);
	std::pair<int32_t, int32_t> view {-1, -1};
	return !candidates.empty() && ResolveOverlapReadOnly(desc, pick.exact_format, candidates, &view) == pick.id &&
	       view == std::pair {pick.view_level, pick.view_layer} && !GuestAliasedAt(pick.id);
}

// spec_worker_sets: FindTexture on a set-building speculation's thread (ReadOnlyScope): the view of a current image that
// needs no upload, no metadata clear and no new view, which the normal path already acquired for sampling.
vk::ImageView TextureCache::FindTextureReadOnly(ImageId id, const ImageDesc& desc) {
	const ReadLock lock {m_lock}; // (mode 4: shared on a speculation's thread)
	auto*          image = m_slot_images.try_get(id);
	if (image == nullptr) return ReadOnlyFail("worker set: image gone"), vk::ImageView {};
	if (m_lock.SharedMode() && image->refreshing) // (mode 4, UploadWindow: not current)
		return ReadOnlyFail("worker set: image refreshing"), vk::ImageView {};
	if (OpenSegmentWrote(image->info) || OpenSegmentWrote(desc.info)) return vk::ImageView {};
	if (desc.type != BindingType::Texture) {
		if (desc.type != BindingType::Storage || kyty_local_speculate_mode.load(std::memory_order_relaxed) != 4)
			return ReadOnlyFail("worker set: storage"), vk::ImageView {};
		// (Mode 4: the existing storage view of an image FindTexture would change nothing on (a null image too would be
		// marked GPU-owned: refused), never left pending.)
		if (image->info.data.Empty()) return ReadOnlyFail("worker storage: null image"), vk::ImageView {};
		if (desc.info.HasMetadata()) return ReadOnlyFail("worker storage: metadata"), vk::ImageView {};
		if (const char* why = StorageChanges(*image)) return ReadOnlyFail(why), vk::ImageView {};
		const auto view = image->FindView(desc.view_info, true);
		if (!view) return ReadOnlyFail("worker storage: new view"), vk::ImageView {};
		TouchImage(*image);
		return view;
	}
	// (An image ResolveOverlap picked (mode 4, FindImageReadOnly) is not the request's own backing, and the desc holds the
	// view's place in it: left pending, the commit's FindImage of that desc (TableCompletePendingImages) would fail
	// ValidateImageDesc and end the emulator (issue #102). Refused instead.)
	const auto pending = [&](const char* why) {
		if (image->info.data.Empty() || SameBacking(image->info, desc.info, false)) return t_pending_hit = true, vk::ImageView {};
		return ReadOnlyFail(why), vk::ImageView {};
	};
	if (!image->info.data.Empty()) {
		if (!image->registered || image->depth_id || image->binding.needs_rebind) {
			// (spec_worker_images: as FindImageReadOnly's, an image not current left to the commit.)
			if (t_pending_images_ok && !image->depth_id && !image->info.HasMetadata() && !desc.info.HasMetadata())
				return pending("worker set: image not current");
			return ReadOnlyFail("worker set: image not current"), vk::ImageView {};
		}
		if (image->info.HasMetadata()) {
			// (spec_worker_images: FindTexture's metadata step a no-op on it (MetadataBindNoopLocked), the slot completed at
			// the commit, which tests the step again before its FindTexture (PendingImage::metadata); its upload, first
			// sampling and new view there too.)
			if (t_pending_images_ok && MetadataBindNoopLocked(*image, desc) == 0) return pending("worker set: metadata");
			return ReadOnlyFail("worker set: metadata"), vk::ImageView {};
		}
		if (RefreshPending(*image, desc)) {
			if (t_pending_images_ok && !image->depth_id) return pending("worker set: upload"); // (spec_worker_images)
			return ReadOnlyFail("worker set: upload"), vk::ImageView {};
		}
	}
	if (!image->usage.texture) {
		if (t_pending_images_ok && !image->info.HasMetadata() && !image->depth_id) return pending("worker set: first sampling");
		return ReadOnlyFail("worker set: first sampling"), vk::ImageView {};
	}
	const auto view = image->FindView(desc.view_info, true);
	if (!view) {
		if (t_pending_images_ok && !image->info.HasMetadata() && !image->depth_id) return pending("worker set: new view");
		return ReadOnlyFail("worker set: new view"), vk::ImageView {};
	}
	// (The sampled aspects AcquireImages notes are the draw's binding state, which the set build resets: none here.)
	TouchImage(*image);
	return view;
}

int TextureCache::MetadataBindNoopLocked(const Image& image, const ImageDesc& desc) const {
	// (FindTexture's metadata step is PrepareDccClear: on an image without metadata, a view without DCC changes nothing.)
	if (!image.info.HasMetadata() && desc.info.metadata.kind != ImageMetadataKind::Dcc) return 0;
	if (image.info.IsDepth() || desc.info.IsDepth() || image.depth_id || image.info.IsVolume() || desc.info.IsVolume())
		return 1;
	if (!(image.info.metadata == desc.info.metadata)) return 2;
	const auto& meta  = desc.info.metadata;
	const auto  found = m_surface_metas.find(meta.range.address);
	if (meta.kind == ImageMetadataKind::Dcc && (found == m_surface_metas.end() || found->second.type != MetaDataInfo::Type::Dcc))
		return 3;
	if (found != m_surface_metas.end()) {
		const uint32_t first = desc.view_info.base_layer, count = desc.view_info.layer_count;
		if (first >= 32 || count == 0 || count > 32 - first) return 4; // (past the mask's layers: taken as cleared)
		const uint32_t mask = count == 32 ? ~0u : ((1u << count) - 1u) << first;
		if ((found->second.clear_mask & mask) != 0) return 4;
	}
	return 0;
}

bool TextureCache::MetadataBindNoop(ImageId id, const ImageDesc& desc) {
	std::scoped_lock lock {m_lock};
	const auto*      image = m_slot_images.try_get(id);
	return image != nullptr && MetadataBindNoopLocked(*image, desc) == 0;
}

bool TextureCache::ImagesOverWritten(uint64_t address, uint64_t size,
                                     const std::function<bool(uint64_t, uint64_t)>& written) {
	std::scoped_lock lock {m_lock};
	for (const auto id: FindImagesInRegion(address, size, false)) {
		const auto& info = m_slot_images[id].info;
		if (written(info.data.address, info.data.size) ||
		    (info.HasMetadata() && written(info.metadata.range.address, info.metadata.range.size)) ||
		    (info.HasStencil() && written(info.stencil.address, info.stencil.size)))
			return true;
	}
	return false;
}

ImageId TextureCache::FindImage(ImageDesc& desc, bool exact_format, bool may_fail) {
	if (ReadOnly()) return t_read_only_targets ? FindTargetReadOnly(desc, exact_format) : FindImageReadOnly(desc, exact_format);
	size_t         slow_candidates = 0;
	SlowLog::Scope slow([&](double ms) {
		std::printf("SLOW FindImage %.1f ms addr=0x%llx size=0x%llx type=%u fmt=%u %ux%ux%u levels=%u layers=%u "
		            "tile=%u candidates=%zu\n",
		            ms, static_cast<unsigned long long>(desc.info.data.address),
		            static_cast<unsigned long long>(desc.info.data.size), static_cast<uint32_t>(desc.type),
		            static_cast<uint32_t>(desc.info.guest_format), desc.info.extent.width, desc.info.extent.height,
		            desc.info.extent.depth, desc.info.resources.levels, desc.info.resources.layers,
		            static_cast<uint32_t>(desc.info.tile_mode), slow_candidates);
	});
	if (desc.info.data.size) m_buffer_cache.DrainGuestReadback(desc.info.data.address, desc.info.data.size);
	if (desc.info.stencil.size) m_buffer_cache.DrainGuestReadback(desc.info.stencil.address, desc.info.stencil.size);
	auto& command = m_scheduler.Current();
	if (command.IsInvalid()) {
		EXIT("TextureCache: image lookup requires a valid command buffer\n");
	}
	ValidateImageDesc(desc);
	if (desc.info.data.Empty()) {
		std::scoped_lock lock {m_lock};
		return GetNullImage(desc);
	}

	ImageId result {};
	{
		std::scoped_lock lock {m_lock};
		// (vram-recorte: a trimmed image found for a use it cannot serve goes, and the lookup runs again once.)
		std::chrono::steady_clock::time_point recorte_up_start {}; // (a rebuild for a lower level: timed to its first refresh)
		for (uint32_t recorte_pass = 0;; ++recorte_pass) {
		result = {};
		m_alias_insert = false;
		ImageIds candidates;
		if (kyty_local_preparation_lookup_mode.load(std::memory_order_relaxed) != 0) {
			// Every exact match starts on the requested first page. Traversing
			// that page preserves the original order (including the last match)
			// without visiting and deduplicating the same owners on later pages.
			ImagePageTable::PageRange pages {};
			if (ImagePageTable::TryGetPageRange(desc.info.data.address, desc.info.data.size, pages)) {
				if (const auto* owners = m_image_page_table.Find(pages.first)) {
					owners->ForEach([&](ImageId id) {
						const auto* image = m_slot_images.try_get(id);
						if (image != nullptr && SameBacking(image->info, desc.info, exact_format)) {
							result = id;
						}
					});
				}
			}
		}
		if (!result) {
			candidates      = FindImagesInRegion(desc.info.data.address, desc.info.data.size, false);
			slow_candidates = candidates.size();
			for (const auto id: candidates) {
				const auto& image = m_slot_images[id];
				if (SameBacking(image.info, desc.info, exact_format)) {
					result = id;
				}
			}
		}

		int32_t view_mip   = -1;
		int32_t view_layer = -1;
		if (!result) {
			for (const auto candidate: candidates) {
				view_mip                = -1;
				view_layer              = -1;
				const auto& merged_info = result ? m_slot_images[result].info : desc.info;
				const auto  overlap     = ResolveOverlap(merged_info, desc.type, candidate, result);
				if (overlap.image) {
					result     = overlap.image;
					view_mip   = overlap.mip;
					view_layer = overlap.layer;
				}
			}
		}

		if (result) {
			auto& resolved = m_slot_images[result];
			if (exact_format && resolved.info.pixel_format != desc.info.pixel_format) {
				result = {};
			} else if (!resolved.info.resources.Contains(desc.info.resources)) {
				if (SlowLog::Threshold() > 0.0 && resolved.info.data.size >= PartialDirtyMinSize) {
					std::printf("[tsc %llu] FIND-RESOURCES requested=0x%llx+0x%llx fmt=%u %ux%u layers=%u levels=%u "
					            "type=%u tile=%u\n",
					            static_cast<unsigned long long>(__rdtsc()),
					            static_cast<unsigned long long>(desc.info.data.address),
					            static_cast<unsigned long long>(desc.info.data.size),
					            static_cast<uint32_t>(desc.info.guest_format), desc.info.extent.width,
					            desc.info.extent.height, desc.info.resources.layers, desc.info.resources.levels,
					            static_cast<uint32_t>(desc.type), static_cast<uint32_t>(desc.info.tile_mode));
				}
				// (A sampled view of a guest texture in a shape it does not hold, which would not hold the texture's
				// own either: an image of its own, the other view keeps this one, GuestTexture. One holding it replaces
				// it as before: requests of the old shape find it.)
				if (resolved.info.data.address == desc.info.data.address && GuestTextureRequest(desc.type, desc.info) &&
				    GuestTexture(resolved) && !desc.info.resources.Contains(resolved.info.resources)) {
					NoteGuestAlias(desc.info, resolved);
				} else {
					FreeImage(result, "find-resources");
				}
				result = {};
			}
		}
		if (!result) {
			// (No image: the caller binds a null one. Memory it could not have is not asked for at every draw.)
			// (vram-recorte: made again for a lower level, the texture had an image: one must exist, room made as for a
			// target's, never a null texture where there was one.)
			const bool can_fail = may_fail && recorte_up_start == std::chrono::steady_clock::time_point {};
			if (can_fail && RecentlyFailed(desc.info)) return {};
			result = InsertImage(desc.info, can_fail, VramRecorte::Enabled() ? RecorteAlCrear(desc) : 0);
			if (!result) return {};
			if (VramRecorte::Enabled() && desc.type == BindingType::Texture) // (vram-recorte: una bajada que no prendio)
				m_recorte.NoteMade(desc.info.data.address, desc.info.data.size, desc.view_info.base_level,
				                   m_slot_images[result].recorte, RecorteNowMs());
			auto& inserted       = m_slot_images[result];
			inserted.guest_alias = m_alias_insert;
			m_alias_insert       = false;
			if (m_buffer_cache.HasGpuDirtyBytes(inserted.info.data.address,
			                                    inserted.info.data.size)) {
				inserted.MarkBufferModified();
			}
		}
		// (vram-recorte) A trimmed image serves sampled views from its first level on: a view below it (the game lowered the
		// T#'s BASE_LEVEL once its streamer copied that level in) or another use (a target, storage) takes it away, and the
		// lookup runs again: a new image from the guest's bytes (trimmed at the view's level, or whole). Never a level it
		// does not hold, never black: its upload is recorded before the draw that samples it.
		if (auto& found = m_slot_images[result]; found.recorte != 0) [[unlikely]] {
			const bool     texture = desc.type == BindingType::Texture;
			const uint32_t base    = view_mip >= 0 ? static_cast<uint32_t>(view_mip) : desc.view_info.base_level;
			if (VramRecorte::MustRebuild(found.recorte, texture, base) && recorte_pass >= 3) [[unlikely]] {
				// (Never: each pass frees the one it found and makes an image this request fits. Kept, as an error.)
				VramRecorte::Error("busqueda que no encuentra imagen entera tras 3 vueltas", found.info.data.address,
				                   found.recorte, base);
			} else if (VramRecorte::MustRebuild(found.recorte, texture, base)) {
				if (CommandScheduler::ThreadRecorder() != nullptr) // (a speculation's recorder frees nothing: the GPU thread)
					throw CommandScheduler::RecorderRefusal {"vram-recorte"};
				const auto start   = std::chrono::steady_clock::now();
				const auto address = found.info.data.address, size = found.info.data.size;
				if (texture) {
					m_recorte.stats.up++;
					m_recorte.stats.w_up++;
					m_recorte.NoteUp(address, size, base, RecorteNowMs());
				} else {
					m_recorte.stats.conflicts++;
					m_recorte.stats.w_conflicts++;
					m_recorte.NoConflict(address);
				}
				if (found.binding.is_bound || found.binding.is_target) found.binding.needs_rebind = true; // (as ExpandImage)
				FreeImage(result, "vram-recorte");
				if (texture) recorte_up_start = start; // (the new image's first refresh ends the timing: FindTexture)
				continue;
			}
		}
		if (m_guest_aliases != 0 && desc.type != BindingType::Texture) {
			FreeGuestAliases(result);
		}
		auto& image = m_slot_images[result];
		if (recorte_up_start != std::chrono::steady_clock::time_point {}) [[unlikely]] {
			// (vram-recorte: made again for a lower level; FindTexture adds its first refresh to this)
			image.recorte_rehecha = true;
			image.recorte_up_ms =
			    std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - recorte_up_start).count();
		}
		if (desc.info.tile_mode == Prospero::TileMode::kDepth &&
		    (desc.type == BindingType::Texture || desc.type == BindingType::Storage) &&
		    (image.info.data.size != desc.info.data.size ||
		     !(image.info.resources == desc.info.resources))) {
			LOGF("TextureCache: depth-tiled view matched a differently shaped image: requested"
			     " addr=0x%016" PRIx64 " size=0x%016" PRIx64 " levels=%u layers=%u extent=%ux%u,"
			     " image addr=0x%016" PRIx64 " size=0x%016" PRIx64 " levels=%u layers=%u"
			     " extent=%ux%u fmt=%u depth=%d usage=%s%s%s%s gpu_modified=%d cpu_dirty=%d"
			     " view_mip=%d view_layer=%d\n",
			     desc.info.data.address, desc.info.data.size, desc.info.resources.levels,
			     desc.info.resources.layers, desc.info.extent.width, desc.info.extent.height,
			     image.info.data.address, image.info.data.size, image.info.resources.levels,
			     image.info.resources.layers, image.info.extent.width, image.info.extent.height,
			     static_cast<uint32_t>(image.info.guest_format), image.info.IsDepth() ? 1 : 0,
			     image.usage.texture ? "texture " : "", image.usage.storage ? "storage " : "",
			     image.usage.render_target ? "render_target " : "",
			     image.usage.depth_target ? "depth_target " : "", image.IsGpuModified() ? 1 : 0,
			     image.IsCpuDirty() ? 1 : 0, view_mip, view_layer);
		}
		if (desc.type == BindingType::VideoOut &&
		    desc.info.metadata.compression != VideoOutCompression::Uncompressed) {
			const bool guest_dirty = image.IsBufferModified() || image.IsCpuDirty();
			const bool native_current =
			    (image.usage.render_target || image.IsGpuModified()) && !guest_dirty;
			if (!native_current) {
				EXIT("TextureCache: compressed video-out read requires clean native GPU "
				     "contents\n");
			}
		}
		if (view_mip >= 0) {
			desc.view_info.base_level = static_cast<uint32_t>(view_mip);
		}
		if (view_layer >= 0) {
			desc.view_info.base_layer = static_cast<uint32_t>(view_layer);
		}
		image.frame_accessed_last = m_frame.load(std::memory_order_relaxed);
		TouchImage(image);
		break;
		}
	}
	return result;
}

bool TextureCache::SameDccSurface(const Image& image, const ImageMetadataInfo& metadata) const {
	const auto& held = image.info.metadata;
	if (held.kind != metadata.kind || !(held.range == metadata.range) || held.compression != metadata.compression) {
		return false;
	}
	const auto entry = m_surface_metas.find(metadata.range.address);
	return entry != m_surface_metas.end() && entry->second.type == MetaDataInfo::Type::Dcc;
}

bool TextureCache::IsSampledImageCurrent(ImageId id, const ImageDesc& desc, bool storage_dcc) {
	const ReadLock lock {m_lock}; // (mode 4: shared on a speculation's thread)
	// A DCC image keeps the surface FindTexture gave it (its user checks for a pending clear): sampled, or written as
	// storage by a caller that checks at every use too.
	const bool dcc = (desc.type == BindingType::Texture || (storage_dcc && desc.type == BindingType::Storage)) &&
	                 desc.info.metadata.kind == ImageMetadataKind::Dcc;
	if (m_scheduler.Current().IsInvalid() || (desc.type != BindingType::Texture && desc.type != BindingType::Storage) ||
	    desc.info.data.Empty() || desc.info.IsDepth() || (desc.info.HasMetadata() && !dcc) ||
	    desc.info.HasStencil() || desc.info.tile_mode == Prospero::TileMode::kDepth) {
		return false;
	}
	auto* image = m_slot_images.try_get(id);
	if (image == nullptr || !image->registered || image->depth_id || (m_lock.SharedMode() && image->refreshing) ||
	    image->binding.needs_rebind || image->info.IsDepth() || (image->info.HasMetadata() && !dcc) ||
	    (dcc && !SameDccSurface(*image, desc.info.metadata)) ||
	    image->info.HasStencil() || !SameBacking(image->info, desc.info, true) ||
	    !(image->info.resources == desc.info.resources)) {
		return false;
	}
	// (vram-recorte: a view below a trimmed image's first level, or storage on one, is FindImage's: it makes it again)
	if (VramRecorte::Enabled()) {
		if (VramRecorte::MustRebuild(image->recorte, desc.type == BindingType::Texture, desc.view_info.base_level)) return false;
		if (desc.type == BindingType::Texture) image->NoteViewBase(desc.view_info.base_level);
	}
	if (Spec::Current() == nullptr) image->frame_accessed_last = m_frame.load(std::memory_order_relaxed);
	TouchImage(*image);
	return true;
}

bool TextureCache::IsOverlapImageCurrent(ImageId id, const ImageDesc& desc, uint64_t epoch) {
	std::scoped_lock lock {m_lock};
	if (m_scheduler.Current().IsInvalid() || (desc.type != BindingType::Texture && desc.type != BindingType::Storage) ||
	    desc.info.data.Empty() || desc.info.IsDepth() || desc.info.HasMetadata() || desc.info.HasStencil() ||
	    desc.info.tile_mode == Prospero::TileMode::kDepth)
		return false;
	auto* image = m_slot_images.try_get(id);
	if (image == nullptr || !image->registered || image->depth_id || image->binding.needs_rebind || image->info.IsDepth() ||
	    image->info.HasMetadata() || image->info.HasStencil() || SameBacking(image->info, desc.info, true) ||
	    !image->info.resources.Contains(desc.info.resources) || !image->IsGpuModified() ||
	    RegistrationsSince(desc.info.data.address, desc.info.data.size, epoch))
		return false;
	TouchImage(*image);
	return true;
}

bool TextureCache::IsSampledDepthCurrent(ImageId id, const ImageDesc& desc, uint64_t epoch) {
	std::scoped_lock lock {m_lock};
	// (A DCC view would ask PrepareDccClear for work.)
	auto* image = m_slot_images.try_get(id);
	if (m_scheduler.Current().IsInvalid() || desc.type != BindingType::Texture || desc.info.data.Empty() ||
	    desc.info.metadata.kind == ImageMetadataKind::Dcc || image == nullptr || !image->registered || image->depth_id ||
	    image->binding.needs_rebind || !image->info.IsDepth() || image->IsCpuDirty() || image->IsBufferModified() ||
	    image->IsStencilModified() || RegistrationsSince(desc.info.data.address, desc.info.data.size, epoch)) {
		return false;
	}
	// A view of the stencil plane: the lookup finds the plane's association (one per address: AssociateStencil reuses
	// it), which leads to the depth image the last depth target binding with that plane was given, without registering
	// anything: the same while the one association there leads to this image.
	if (image->info.data.address != desc.info.data.address) {
		if (!image->info.HasStencil() || image->info.stencil.address != desc.info.data.address) return false;
		uint32_t associations = 0;
		bool     leads_here   = false;
		for (const auto association: m_stencil_associations) {
			const auto* record = m_slot_images.try_get(association);
			if (record == nullptr || !record->registered || record->info.data.address != desc.info.data.address) continue;
			++associations;
			leads_here = record->depth_id == id;
		}
		if (associations != 1 || !leads_here) return false;
	}
	if (Spec::Current() == nullptr) image->frame_accessed_last = m_frame.load(std::memory_order_relaxed);
	TouchImage(*image);
	return true;
}

bool TextureCache::IsTargetCurrent(ImageId id, const ImageInfo& requested, uint64_t& epoch) {
	std::optional<ReadLock> lock; // (mode 4: shared on a speculation's thread)
	std::unique_lock        ask {m_lock, std::defer_lock};
	if (!Weave::OffGpuThread()) lock.emplace(m_lock);
	else if (!LockToAsk(ask)) return false; // (a weave worker's: not proven)
	const auto current = m_resolution_epoch.load(std::memory_order_relaxed);
	if (m_lock.SharedMode()) // (mode 4, UploadWindow: a target being uploaded is not current)
		if (const auto* target = m_slot_images.try_get(id); target != nullptr && target->refreshing) return false;
	// FindImage takes the last owner with the requested backing (on the first page or in the region);
	// only without one does it resolve an overlap (a target found as part of another image).
	if (epoch != current && RegistrationsSince(requested.data.address, 1, epoch)) {
		const auto* target = m_slot_images.try_get(id);
		ImageId     last {};
		const auto  same = [&](ImageId owner) {
			const auto* image = m_slot_images.try_get(owner);
			if (image != nullptr && SameBacking(image->info, requested, false)) last = owner;
		};
		ImagePageTable::PageRange pages {};
		if (kyty_local_preparation_lookup_mode.load(std::memory_order_relaxed) != 0 &&
		    ImagePageTable::TryGetPageRange(requested.data.address, requested.data.size, pages)) {
			if (const auto* owners = m_image_page_table.Find(pages.first)) owners->ForEach(same);
		} else {
			for (const auto owner: FindImagesInRegion(requested.data.address, requested.data.size, false)) same(owner);
		}
		if (target == nullptr || last != (SameBacking(target->info, requested, false) ? id : ImageId {})) return false;
	}
	epoch = current;
	return true;
}

bool TextureCache::TryReuseSampledImage(ImageId id, const ImageDesc& desc, uint64_t& epoch) {
	std::scoped_lock lock {m_lock};
	const auto current = m_resolution_epoch.load(std::memory_order_relaxed);
	const bool epoch_holds =
	    epoch == current ||
	    (kyty_local_texture_resolve_pages_mode.load(std::memory_order_relaxed) != 0 && epoch != 0 &&
	     !RegistrationsSince(desc.info.data.address, desc.info.data.size, epoch));
	if (m_scheduler.Current().IsInvalid() || epoch == 0 || !epoch_holds ||
	    desc.type != BindingType::Texture || desc.info.data.Empty() || desc.info.IsDepth() ||
	    desc.info.HasMetadata() || desc.info.HasStencil() ||
	    desc.info.tile_mode == Prospero::TileMode::kDepth) {
		return false;
	}
	auto* image = m_slot_images.try_get(id);
	if (image == nullptr || !image->registered || image->depth_id ||
	    image->binding.needs_rebind || image->info.IsDepth() || image->info.HasMetadata() ||
	    image->info.HasStencil() || !SameBacking(image->info, desc.info, true) ||
	    !(image->info.resources == desc.info.resources)) {
		return false;
	}
	// (vram-recorte: a view below a trimmed image's first level is FindImage's: it makes it again)
	if (VramRecorte::Enabled()) {
		if (VramRecorte::MustRebuild(image->recorte, true, desc.view_info.base_level)) return false;
		image->NoteViewBase(desc.view_info.base_level);
	}
	// The caller recorded this owner after an ordinary lookup, without an intervening
	// registration change. A new compatible alias also changes the epoch, so it cannot
	// silently take precedence over the cached owner. Subresource/format remaps fall back.
	if (Spec::Current() == nullptr) image->frame_accessed_last = m_frame.load(std::memory_order_relaxed);
	TouchImage(*image);
	// Nothing registered over the pages since `epoch`, so nothing since `current` either: the
	// caller's proof moves to the current epoch (registrations stamp their pages under m_lock),
	// and the next check compares one number instead of walking the pages again.
	epoch = current;
	return true;
}

void TextureCache::UpdateImage(ImageId id) {
	std::scoped_lock lock {m_lock};
	auto&            image = m_slot_images[id];
	TouchImage(image);
	RefreshImage(id, true);
}

bool TextureCache::HasImageStartingAt(uint64_t address) {
	// (The bucket bits are written under m_lock: a clear one needs neither the lock nor the map.)
	if (!ReadToAsk(m_lock, [&] { return MayStartAt(address); }, true)) return false;
	std::unique_lock lock {m_lock, std::defer_lock};
	if (!LockToAsk(lock)) return true; // (a weave worker's: one may)
	return MayStartAt(address) && m_image_starts.contains(address);
}

bool TextureCache::NewImageStartsSince(uint64_t epoch, std::vector<std::pair<uint64_t, uint64_t>>& out) {
	std::scoped_lock lock {m_lock};
	// Entries carry consecutive epochs; the log covers (front - 1, current].
	if (!m_start_log.empty() && epoch + 1 < m_start_log.front().first) return false;
	const auto first = std::ranges::upper_bound(m_start_log, epoch, {}, &std::pair<uint64_t, uint64_t>::first);
	out.insert(out.end(), first, m_start_log.end());
	return true;
}

ImageId TextureCache::FindImageAt(uint64_t address, uint32_t width, uint32_t height, vk::Format format, uint32_t* count) {
	if (count != nullptr) *count = 0;
	if (!GuestRange {address, 1}.Valid()) {
		return {};
	}
	std::scoped_lock lock {m_lock};
	if (!MayStartAt(address) || !m_image_starts.contains(address)) {
		return {};
	}
	ImageId  selected {};
	uint64_t last = 0;
	for (const auto id: FindImagesInRegion(address, 1, false)) {
		const auto* image = m_slot_images.try_get(id);
		if (image == nullptr || image->info.data.address != address) continue;
		if (count != nullptr) ++*count;
		if (image->recorte != 0) continue; // (vram-recorte: a sampled texture, never frame generation's canvas)
		if (image->backing.image == nullptr || image->backing.extent.width != width ||
		    image->backing.extent.height != height ||
		    (format != vk::Format::eUndefined && image->backing.format != format)) {
			continue;
		}
		if (!selected || image->frame_accessed_last >= last) {
			selected = id;
			last     = image->frame_accessed_last;
		}
	}
	return selected;
}

ImageId TextureCache::FindImageFromRange(uint64_t address, uint64_t size, bool ensure_valid) {
	if (!GuestRange {address, size}.Valid()) {
		return {};
	}
	// (Mode 4: in order an image is there, which the calling translation's commit makes; it has no id for it: its packet
	// refused, the in-order path then answers.)
	if (SpecVirtualOverlap(address, size))
		return Spec::Refuse("worker: a no-image target's memory"), ImageId {};
	std::scoped_lock lock {m_lock};
	if (kyty_local_image_granules_mode.load(std::memory_order_relaxed) == 2 && !MayHaveImages(address, 1)) {
		return {};
	}
	// Only registered images starting at `address` qualify.
	if (!MayStartAt(address) || !m_image_starts.contains(address)) {
		return {};
	}
	ImageIds matches;
	// Each qualifying image covers that byte: the images over it are the same
	// candidates, in the same order, as the images over the whole range (which
	// can span many image pages).
	for (const auto id: FindImagesInRegion(address, 1, false)) {
		auto owner = m_slot_images.try_get(id);
		if (owner == nullptr || owner->info.data.address != address) {
			continue;
		}
		if (ensure_valid && owner->depth_id) {
			owner = m_slot_images.try_get(owner->depth_id);
		}
		if (owner == nullptr || (ensure_valid && !SafeToDownload(*owner))) {
			continue;
		}
		matches.push_back(id);
	}
	ImageId selected {};
	if (matches.size() == 1) {
		selected = matches.front();
	} else {
		for (const auto id: matches) {
			const auto& image = m_slot_images[id];
			if (image.info.data.size == size) {
				selected = id;
				break;
			}
		}
	}
	if (selected && ensure_valid) {
		const auto owner = m_slot_images.try_get(selected);
		if (owner != nullptr && owner->depth_id) {
			selected = owner->depth_id;
		}
	}
	return selected;
}

vk::ImageView TextureCache::FindTexture(ImageId id, const ImageDesc& desc) {
	if (ReadOnly()) return FindTextureReadOnly(id, desc);
	std::scoped_lock lock {m_lock};
	auto&            image = m_slot_images[id];
	SlowLog::Scope   slow([&](double ms) {
        std::printf("SLOW FindTexture %.1f ms addr=0x%llx size=0x%llx fmt=%u %ux%ux%u levels=%u layers=%u tile=%u "
	                  "maybe_cpu_dirty=%d cpu_dirty=%d buffer_modified=%d views=%zu\n",
	                  ms, static_cast<unsigned long long>(image.info.data.address),
	                  static_cast<unsigned long long>(image.info.data.size), static_cast<uint32_t>(image.info.guest_format),
	                  image.info.extent.width, image.info.extent.height, image.info.extent.depth,
	                  image.info.resources.levels, image.info.resources.layers,
	                  static_cast<uint32_t>(image.info.tile_mode), image.IsMaybeCpuDirty() ? 1 : 0,
	                  image.IsCpuDirty() ? 1 : 0, image.IsBufferModified() ? 1 : 0, image.views.size());
    });
	TouchImage(image);
	if (!image.info.data.Empty()) {
		if (!image.registered || image.depth_id || image.binding.needs_rebind) {
			EXIT("TextureCache: texture requires rediscovery before final acquisition\n");
		}
	}
	// (KYTY_SAMPLE_PENDING_HTILE_CLEAR: decided before the upload, a speculation's recorder refused before anything
	// changed; applied after the upload, which it overrides.)
	const auto htile = desc.type == BindingType::Texture && !image.info.data.Empty() && SampleHtileClearOn()
	                       ? HtileSampleClearLocked(image, desc)
	                       : HtileSampleClear {};
	if (desc.type == BindingType::Storage) {
		image.MarkGpuModified();
	}
	// (vram-recorte) Its views' lowest level in this window; a trimmed image found by a lookup always fits the view (it is
	// made again first): a use below its first level or not sampled is an error, counted.
	if (VramRecorte::Enabled()) {
		if (desc.type == BindingType::Texture) image.NoteViewBase(desc.view_info.base_level);
		if (VramRecorte::MustRebuild(image.recorte, desc.type == BindingType::Texture, desc.view_info.base_level))
			VramRecorte::Error("FindTexture fuera del recorte", image.info.data.address, image.recorte, desc.view_info.base_level);
	}
	const auto recorte_start = image.recorte_rehecha ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point {};
	if (!image.info.data.Empty()) {
		PrepareDccClear(id, desc);
		if (desc.type != BindingType::Texture || !RefreshTextureLevels(id, desc.view_info)) {
			RefreshImage(id, true);
		}
		if (htile.slices != 0) ApplyHtileSampleClear(id, htile);
	}
	if (image.recorte_rehecha) [[unlikely]] { // (vram-recorte: made again for a lower level: the lookup's part and this)
		image.recorte_rehecha = false;
		const double ms = image.recorte_up_ms +
		                  std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - recorte_start).count();
		m_recorte.stats.max_up_ms   = std::max(m_recorte.stats.max_up_ms, ms);
		m_recorte.stats.w_max_up_ms = std::max(m_recorte.stats.w_max_up_ms, ms);
	}
	switch (desc.type) {
		case BindingType::Texture: break;
		case BindingType::Storage:
			if (!image.info.data.Empty()) {
				if (!image.registered || image.depth_id) {
					EXIT("TextureCache: cannot acquire an unavailable storage image\n");
				}
				CommitGpuWrite(image);
			}
			TrackImageDownload(id, image);
			break;
		default: EXIT("TextureCache: invalid texture binding\n");
	}
	const auto view = image.FindView(desc.view_info);
	NameImageBinding(m_graphics, image, view, desc.type, desc.view_info);
	return view;
}

bool TextureCache::AcquireTargetAtCommit(ImageId id, uint64_t serial, uint32_t base_level, uint32_t level_count,
                                         uint32_t base_layer, uint32_t layer_count, bool clear) {
	std::scoped_lock lock {m_lock};
	auto*            image = m_slot_images.try_get(id);
	if (image == nullptr || image->serial != serial || !image->registered || image->depth_id || image->binding.needs_rebind)
		return false;
	TouchImage(*image);
	image->MarkGpuModified();
	const bool depth = image->info.IsDepth();
	auto&      used  = depth ? image->usage.depth_target : image->usage.render_target;
	if (!used) ++image->validity;
	used = true;
	if (!depth && image->info.metadata.kind == ImageMetadataKind::Dcc) {
		// (The draw's own metadata, as the worker found it equal to the image's.)
		ImageDesc desc;
		desc.type                  = BindingType::RenderTarget;
		desc.info                  = image->info;
		desc.view_info.base_level  = base_level;
		desc.view_info.level_count = level_count;
		desc.view_info.base_layer  = base_layer;
		desc.view_info.layer_count = layer_count;
		PrepareDccClear(id, desc);
	} else if (clear) {
		return false; // (only a color DCC clear is the acquisition's)
	}
	RefreshImage(id);
	CommitGpuWrite(*image);
	TrackImageDownload(id, *image);
	return image->SafeToDownload();
}

bool TextureCache::RefreshAtCommit(Image& image, uint64_t serial) {
	std::scoped_lock lock {m_lock};
	const auto       id = m_slot_images.live_id(image.serial_slot, &image);
	if (!id || image.serial != serial || !image.registered) return false;
	RefreshImage(id);
	return !image.IsBufferModified();
}

vk::ImageView TextureCache::FindRenderTarget(ImageId id, const ImageDesc& desc) {
	if (desc.type != BindingType::RenderTarget) {
		EXIT("TextureCache: invalid color-target binding\n");
	}
	std::scoped_lock lock {m_lock};
	auto&            image = m_slot_images[id];
	if (!image.registered || image.depth_id || image.binding.needs_rebind) {
		EXIT("TextureCache: color target requires rediscovery before final acquisition\n");
	}
	TouchImage(image);
	image.MarkGpuModified();
	if (!image.usage.render_target) {
		++image.validity;
		g_target_lookup_epoch.fetch_add(1, std::memory_order_release); // (mode 4: a worker's refused capture tried again)
	}
	image.usage.render_target = true;
	PrepareDccClear(id, desc);
	RefreshImage(id, true);
	CommitGpuWrite(image);
	TrackImageDownload(id, image);
	const auto view = image.FindView(desc.view_info);
	NameImageBinding(m_graphics, image, view, desc.type, desc.view_info);
	return view;
}

ImageId TextureCache::AcquireVirtualTargetAtCommit(ImageDesc& desc, vk::ImageView& view, uint64_t& serial) {
	view   = nullptr;
	serial = 0;
	// (A DCC target's: FindRenderTarget's PrepareDccClear applies its pending clear, as in order.)
	if (desc.type != BindingType::RenderTarget || desc.info.data.Empty() ||
	    (desc.info.HasMetadata() && desc.info.metadata.kind != ImageMetadataKind::Dcc))
		return {};
	{
		// (What FindImage meets: nothing on the target's pages (a fresh image, no overlap resolved, no alias freed), or the
		// one image of its exact backing, current, alone there.)
		std::scoped_lock lock {m_lock};
		const auto       owners = FindImagesInRegion(desc.info.data.address, desc.info.data.size, true);
		if (owners.size() > 1) return {};
		if (owners.size() == 1) {
			const auto  only  = owners[0];
			const auto* image = m_slot_images.try_get(only);
			if (image == nullptr || !image->registered || image->depth_id || image->binding.needs_rebind ||
			    !SameBacking(image->info, desc.info, true) || GuestAliasedAt(only))
				return {};
		}
	}
	const auto reclaims = m_reclaims.load(std::memory_order_relaxed);
	const auto asked    = desc;
	const auto id       = FindImage(desc);
	// (A creation that had to reclaim memory may have freed an image the segment's recorded work uses (one its draws before
	// this one would have touched first in order); a lookup that moved the view or the image's format is not the worker's.)
	if (!id || m_reclaims.load(std::memory_order_relaxed) != reclaims || !(desc.view_info == asked.view_info) ||
	    desc.info.pixel_format != asked.info.pixel_format || desc.info.samples != asked.info.samples ||
	    !(desc.info.extent == asked.info.extent))
		return {};
	{
		// (The test above and FindImage take the lock apart: an image put on those pages between them (another thread's)
		// would have been met by FindImage. Only the one image it gave is there, or the segment stops.)
		std::scoped_lock lock {m_lock};
		const auto       owners = FindImagesInRegion(desc.info.data.address, desc.info.data.size, true);
		if (owners.size() != 1 || owners[0] != id) return {};
	}
	view = FindRenderTarget(id, desc);
	if (!view) return {};
	serial = m_slot_images[id].serial;
	return id;
}

bool TextureCache::AcquireDepthDrawAtCommit(ImageId id, uint64_t serial, const ImageDesc& desc, DepthDrawState* out) {
	{
		std::scoped_lock lock {m_lock};
		auto*            image = m_slot_images.try_get(id);
		if (image == nullptr || image->serial != serial || !image->registered || image->depth_id || image->binding.needs_rebind ||
		    !image->info.IsDepth() || desc.info.HasStencil())
			return false;
	}
	// (The normal path's acquisition: its own upload choice, metadata and entry, and the draw's view.)
	const auto view = FindDepthTarget(id, desc);
	{
		std::scoped_lock lock {m_lock};
		auto&            image  = m_slot_images[id];
		const auto&      info   = image.info;
		const auto       layers = std::max(info.resources.layers, 1u);
		bool             clean  = !image.IsCpuDirty();
		if (!clean && image.IsPartiallyCpuDirty() && info.data.size % layers == 0) {
			const uint64_t slice = info.data.size / layers;
			const uint64_t begin = info.data.address + slice * desc.view_info.base_layer;
			clean = !IntersectsRanges(image.CpuDirtyRanges(), begin, begin + slice * desc.view_info.layer_count);
		}
		if (!clean || !(image.info.metadata == desc.info.metadata)) return false;
	}
	*out      = {};
	out->view = view;
	if (!view) return false;
	const auto& metadata = desc.info.metadata;
	if (metadata.kind == ImageMetadataKind::Htile)
		out->meta_cleared = IsMetaCleared(metadata.range.address, desc.view_info.base_layer, &out->fill, &out->fill_known);
	return true;
}

vk::ImageView TextureCache::FindDepthTarget(ImageId id, const ImageDesc& desc) {
	if (desc.type != BindingType::DepthTarget) {
		EXIT("TextureCache: invalid depth-target binding\n");
	}
	std::scoped_lock lock {m_lock};
	auto&            image = m_slot_images[id];
	if (!image.registered || image.depth_id || image.binding.needs_rebind) {
		EXIT("TextureCache: depth target requires rediscovery before final acquisition\n");
	}
	TouchImage(image);
	image.MarkGpuModified();
	if (!image.usage.depth_target) {
		++image.validity;
		g_target_lookup_epoch.fetch_add(1, std::memory_order_release); // (mode 4: a worker's refused capture tried again)
	}
	image.usage.depth_target = true;
	const bool scoped = RefreshDepthLayers(id, desc.view_info);
	if (!scoped) {
		RefreshImage(id, true);
	}
	if (desc.info.HasMetadata()) {
		// The epoch moves only when metadata state changes: every depth target
		// acquisition passes here.
		bool changed        = !(image.info.metadata == desc.info.metadata);
		if (changed) ++image.validity;
		if (changed && image.registered) NoteMetaSlot(image, false);
		image.info.metadata = desc.info.metadata;
		if (changed && image.registered) NoteMetaSlot(image, true);
		if (changed) ImageSerials::Move(image.serial_slot);
		auto [metadata, inserted] =
		    m_surface_metas.try_emplace(desc.info.metadata.range.address,
		                                MetaDataInfo {.type       = MetaDataInfo::Type::HTile,
		                                              .clear_mask = image.info.htile_clear_mask});
		MetaFilterAdd(desc.info.metadata.range.address);
		changed |= inserted;
		if (!inserted && metadata->second.type != MetaDataInfo::Type::HTile) {
			// PS5 allocations can reuse DCC storage as HTile while the old color image is cached.
			// The depth binding defines the new type; incompatible fill state cannot carry over.
			metadata->second = {.type       = MetaDataInfo::Type::HTile,
			                    .clear_mask = image.info.htile_clear_mask};
			changed          = true;
		}
		if (changed) MoveMeta(desc.info.metadata.range.address);
	}
	CommitGpuWrite(image, scoped);
	if (desc.info.HasStencil()) {
		AssociateStencil(id, desc.info.stencil);
	}
	const auto view = image.FindView(desc.view_info);
	NameImageBinding(m_graphics, image, view, desc.type, desc.view_info);
	return view;
}

void TextureCache::MarkGpuWritten(ImageId id) {
	std::scoped_lock lock {m_lock};
	auto&            image = m_slot_images[id];
	if (!image.registered || image.depth_id) {
		EXIT("TextureCache: cannot mark an unavailable image GPU-written\n");
	}
	TrackImage(id);
	CommitGpuWrite(image);
}

void TextureCache::CommitGpuWrite(Image& image, bool keep_partial) {
	if (image.depth_id || image.backing.image == nullptr) {
		EXIT("TextureCache: stencil association cannot own image contents\n");
	}
	if (image.recorte != 0) [[unlikely]] // (vram-recorte: never; FindImage takes a trimmed image away from any write)
		VramRecorte::Error("escritura de la GPU en una imagen recortada", image.info.data.address, image.recorte, 0);
	image.ClearBufferModified();
	if (image.IsCpuDirty() && !(keep_partial && image.IsPartiallyCpuDirty())) {
		FinishRefresh(image);
	}
	image.MarkGpuModified();
	Spec::NoteGpuWrite(image.info.data.address, image.info.data.size);
}

bool TextureCache::ClearImageFromBuffer(CommandBuffer& command, uint64_t address, uint64_t size,
                                        uint32_t packed_clear) {
	if (command.IsInvalid() || !GuestRange {address, size}.Valid()) {
		EXIT("TextureCache: invalid image clear\n");
	}
	std::scoped_lock     lock {m_lock};
	ImageId              selected {};
	vk::ImageAspectFlags aspect {};
	for (const auto id: FindImagesInRegion(address, size, false)) {
		auto owner = m_slot_images.try_get(id);
		if (owner == nullptr) {
			continue;
		}
		vk::ImageAspectFlags candidate {};
		ImageId              candidate_id = id;
		if (owner->depth_id && owner->info.data.address == address &&
		    owner->info.data.size == size) {
			candidate    = vk::ImageAspectFlagBits::eStencil;
			candidate_id = owner->depth_id;
			owner        = m_slot_images.try_get(candidate_id);
			if (owner == nullptr || owner->backing.image == nullptr || !owner->info.HasStencil()) {
				continue;
			}
		} else if (!owner->depth_id && owner->info.data.address == address &&
		           owner->info.data.size == size) {
			candidate = owner->info.IsDepth() ? vk::ImageAspectFlagBits::eDepth
			                                  : vk::ImageAspectFlagBits::eColor;
		}
		if (!candidate) {
			continue;
		}
		if (selected && selected != candidate_id) {
			return false;
		}
		selected = candidate_id;
		aspect   = candidate;
	}
	if (!selected) {
		return false;
	}
	// (vram-recorte) A trimmed image is not cleared on the GPU: it goes (its bytes are the guest's), the fill writes memory.
	if (m_slot_images[selected].recorte != 0) [[unlikely]] {
		if (CommandScheduler::ThreadRecorder() != nullptr) throw CommandScheduler::RecorderRefusal {"vram-recorte"};
		m_recorte.stats.conflicts++;
		m_recorte.stats.w_conflicts++;
		m_recorte.NoConflict(m_slot_images[selected].info.data.address);
		FreeImage(selected, "vram-recorte-relleno");
		return false;
	}
	auto&          image = m_slot_images[selected];
	vk::ClearValue clear {};
	if (aspect == vk::ImageAspectFlagBits::eColor) {
		if (!DecodeFilledColorClear(image.info.pixel_format, packed_clear, clear.color)) {
			return false;
		}
	} else {
		uint8_t stencil_clear = 0;
		if ((aspect == vk::ImageAspectFlagBits::eDepth &&
		     !DecodePackedDepthClear(image.info.pixel_format, packed_clear, clear.depthStencil.depth)) ||
		    (aspect == vk::ImageAspectFlagBits::eStencil &&
		     !DecodePackedStencilClear(packed_clear, stencil_clear))) {
			return false;
		}
		clear.depthStencil.stencil = stencil_clear;
	}
	ClearImage(command, selected,
	           {aspect, 0, image.info.resources.levels, 0, image.info.TransferLayers()}, clear);
	return true;
}

void TextureCache::ClearImage(CommandBuffer& command, ImageId id,
                              const vk::ImageSubresourceRange& range, const vk::ClearValue& clear) {
	auto& image = m_slot_images[id];
	const auto aspects = image.info.IsDepth() ? ImageViewOps::DepthAspectMask(image.backing.format)
	                                          : vk::ImageAspectFlagBits::eColor;
	EXIT_IF(range.baseMipLevel >= image.info.resources.levels);
	const auto layers = image.info.IsVolume()
	                        ? std::max(image.info.extent.depth >> range.baseMipLevel, 1u)
	                        : image.backing.layers;
	EXIT_IF(command.IsInvalid() || image.depth_id || !range.aspectMask || range.levelCount == 0 ||
	        range.levelCount > image.info.resources.levels - range.baseMipLevel ||
	        range.layerCount == 0 || range.baseArrayLayer >= layers ||
	        range.layerCount > layers - range.baseArrayLayer ||
	        (range.aspectMask & aspects) != range.aspectMask);
	const bool full_image = range.aspectMask == aspects && range.baseMipLevel == 0 &&
	                        range.levelCount == image.info.resources.levels &&
	                        range.baseArrayLayer == 0 && range.layerCount == layers;
	TrackImage(id);
	if (!full_image && (image.IsBufferModified() || image.IsCpuDirty())) {
		InitializeImage(id);
		if (image.info.samples == 1 && (image.IsBufferModified() || image.IsCpuDirty())) {
			EXIT("TextureCache: image clear retained guest ownership\n");
		}
	}
	command.EndRendering();
	if (image.info.IsVolume() && !full_image) {
		EXIT_NOT_IMPLEMENTED(range.aspectMask != vk::ImageAspectFlagBits::eColor ||
		                     range.levelCount != 1);
		ImageViewInfo view {};
		view.format = image.backing.format;
		view.type   = range.layerCount == 1 ? vk::ImageViewType::e2D : vk::ImageViewType::e2DArray;
		view.base_level  = range.baseMipLevel;
		view.base_layer  = range.baseArrayLayer;
		view.layer_count = range.layerCount;
		view.usage       = vk::ImageUsageFlagBits::eColorAttachment;
		image.Transit(vk::ImageLayout::eColorAttachmentOptimal,
		              vk::AccessFlagBits2::eColorAttachmentWrite, {}, command.Handle());
		vk::RenderingAttachmentInfo attachment {};
		attachment.imageView   = image.FindView(view);
		attachment.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
		attachment.loadOp      = vk::AttachmentLoadOp::eClear;
		attachment.storeOp     = vk::AttachmentStoreOp::eStore;
		attachment.clearValue  = clear;
		vk::RenderingInfo rendering {};
		rendering.renderArea.extent = {
		    std::max(image.info.extent.width >> range.baseMipLevel, 1u),
		    std::max(image.info.extent.height >> range.baseMipLevel, 1u)};
		rendering.layerCount           = range.layerCount;
		rendering.colorAttachmentCount = 1;
		rendering.pColorAttachments    = &attachment;
		command.Handle().beginRendering(&rendering);
		command.Handle().endRendering();
		CommitGpuWrite(image);
		return;
	}
	image.Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, {},
	              command.Handle());
	auto native_range = range;
	if (image.info.IsVolume()) {
		native_range.baseArrayLayer = 0;
		native_range.layerCount     = 1;
	}
	if (range.aspectMask == vk::ImageAspectFlagBits::eColor) {
		command.Handle().clearColorImage(image.backing.image, vk::ImageLayout::eTransferDstOptimal,
		                                 &clear.color, 1, &native_range);
	} else {
		command.Handle().clearDepthStencilImage(image.backing.image,
		                                        vk::ImageLayout::eTransferDstOptimal,
		                                        &clear.depthStencil, 1, &native_range);
	}
	CommitGpuWrite(image);
}

void TextureCache::InvalidateMemory(uint64_t address, uint64_t size) {
	if (!GuestRange {address, size}.Valid()) {
		EXIT("TextureCache: invalid memory-invalidation range\n");
	}
	std::scoped_lock lock {m_lock};
	// (KYTY_SLOW_LOG_MS: the time under the lock, which the render thread waits for.)
	SlowLog::Scope slow([&](double ms) {
		std::printf("SLOW TextureCache::InvalidateMemory %.1f ms under its lock addr=0x%llx size=0x%llx\n", ms,
		            static_cast<unsigned long long>(address), static_cast<unsigned long long>(size));
	});
	ReleaseDownloadPages(address, size);
	InvalidateCpuAliases(address, size);
}

void TextureCache::DownloadDepth(Image& image, Buffer& destination, uint64_t destination_offset) {
	const auto&    info             = image.info;
	const auto     layers           = info.resources.layers;
	const auto     full_slice_size  = info.data.size / layers;
	const auto     transfer_bytes   = DepthAspectTransferBytes(info.pixel_format);
	const uint64_t texels_per_slice = static_cast<uint64_t>(info.pitch) * info.extent.height;
	EXIT_NOT_IMPLEMENTED(transfer_bytes == 0 || texels_per_slice > UINT32_MAX ||
	                     texels_per_slice > UINT64_MAX / transfer_bytes ||
	                     texels_per_slice > UINT64_MAX / info.bytes_per_block);
	const uint64_t transfer_slice = texels_per_slice * transfer_bytes;
	const uint64_t guest_slice    = texels_per_slice * info.bytes_per_block;
	EXIT_NOT_IMPLEMENTED(transfer_slice > UINT64_MAX / layers);
	const uint64_t transfer_size = transfer_slice * layers;
	EXIT_NOT_IMPLEMENTED(guest_slice > full_slice_size);
	auto copies = BuildDepthCopies(info, full_slice_size);
	if (transfer_bytes == info.bytes_per_block) {
		if (!info.IsTiled()) {
			for (auto& copy: copies) {
				copy.bufferOffset += destination_offset;
			}
			image.Download(copies, destination.Handle(), destination_offset, info.data.size);
			return;
		}
		const auto tiles = BuildDepthTiles(info);
		m_tiler.TileImage(image, copies, destination.Handle(), destination_offset, info.data.size,
		                  info.data.size, tiles);
		return;
	}
	EXIT_NOT_IMPLEMENTED(info.bytes_per_block != sizeof(uint16_t) ||
	                     transfer_bytes != sizeof(uint32_t));
	for (uint32_t layer = 0; layer < layers; layer++) {
		copies[layer].bufferOffset = transfer_slice * layer;
	}
	auto host_linear = m_tiler.GetScratchBuffer(transfer_size);
	image.Download(copies, host_linear.buffer, 0, host_linear.size);
	const bool tiled        = info.IsTiled();
	auto       guest_linear = tiled ? m_tiler.GetScratchBuffer(info.data.size)
	                                : TileManager::Result {destination.Handle(), destination_offset,
	                                                       destination.Size() - destination_offset};
	m_tiler.ConvertD16(host_linear, guest_linear, TileManager::D16Direction::Demote,
	                   DepthAspectTransferFormat(info.pixel_format) == vk::Format::eD32Sfloat,
	                   {.width               = info.extent.width,
	                    .height              = info.extent.height,
	                    .layers              = layers,
	                    .source_row_stride   = static_cast<uint64_t>(info.pitch) * sizeof(uint32_t),
	                    .target_row_stride   = static_cast<uint64_t>(info.pitch) * sizeof(uint16_t),
	                    .source_slice_stride = transfer_slice,
	                    .target_slice_stride = full_slice_size});
	if (!tiled) {
		return;
	}
	const auto tiles = BuildDepthTiles(info);
	m_tiler.Tile(guest_linear.buffer, guest_linear.offset, info.data.size, destination.Handle(),
	             destination_offset, info.data.size, tiles);
}

void TextureCache::DownloadImageData(Image& image, Buffer& destination, uint64_t destination_offset,
                                     uint64_t destination_size, DownloadPlan plan) {
	if (!plan.valid) {
		EXIT("TextureCache: invalid image download plan\n");
	}
	destination.written_serial = m_scheduler.CommandSerial();
	if (plan.depth_target) {
		if (destination_size != image.info.data.size) {
			EXIT("TextureCache: partial depth image download is unsupported\n");
		}
		DownloadDepth(image, destination, destination_offset);
		return;
	}

	auto&      texture   = plan.texture;
	const auto transform = texture.swap_bgra16 ? TileManager::ColorTransform::SwapBgra16
	                                           : TileManager::ColorTransform::None;
	if (texture.tiles.empty()) {
		if (transform == TileManager::ColorTransform::SwapBgra16) {
			auto linear = m_tiler.GetScratchBuffer(destination_size);
			image.Download(texture.regions, linear.buffer, 0, linear.size);
			m_tiler.SwapBgra16(linear,
			                   {destination.Handle(), destination_offset, destination_size});
			return;
		}
		for (auto& copy: texture.regions) {
			copy.bufferOffset += destination_offset;
		}
		image.Download(texture.regions, destination.Handle(), destination_offset, destination_size);
		return;
	}

	m_tiler.TileImage(image, texture.regions, destination.Handle(), destination_offset,
	                  destination_size, texture.LinearSize(), texture.tiles, transform);
}

bool BufferCache::SynchronizeBufferFromImage(Buffer& buffer, uint64_t vaddr, uint64_t size) {
	const auto selected = m_texture_cache.FindImageFromRange(vaddr, size);
	if (!selected) {
		return false;
	}

	std::scoped_lock lock {m_texture_cache.m_lock};
	auto& image = m_texture_cache.m_slot_images[selected];
	// The GPU thread owns image retirement; CPU invalidation can dirty this image after lookup.
	if (!m_texture_cache.SafeToDownload(image)) {
		return false;
	}
	if (!buffer.IsInBounds(image.info.data.address, 1)) {
		return false;
	}
	const auto buf_offset = buffer.Offset(image.info.data.address);
	const auto available  = buffer.Size() - buf_offset;
	uint32_t   levels     = 0;
	uint64_t   copy_size  = 0;
	if (image.info.IsVolume()) {
		// Volume mips contain strided block slices, so a mip's linear span cannot prove that
		// every retained slice fits. Keep volume synchronization whole-image only.
		if (!buffer.IsInBounds(image.info.data.address, image.info.data.size)) {
			return false;
		}
		levels    = image.info.resources.levels;
		copy_size = image.info.data.size;
	} else {
		for (; levels < image.info.resources.levels; ++levels) {
			const auto& mip = image.info.mip_layout[levels];
			if (mip.size == 0 || mip.offset > available || mip.size > available - mip.offset) {
				break;
			}
			copy_size = std::max(copy_size, mip.offset + mip.size);
		}
	}
	if (copy_size == 0) {
		return false;
	}
	auto plan = m_texture_cache.BuildDownload(image);
	if (!plan.valid) {
		return false;
	}
	if (plan.depth_target && copy_size != image.info.data.size) {
		return false;
	}
	if (!plan.depth_target && levels < image.info.resources.levels) {
		auto& texture = plan.texture;
		std::erase_if(texture.regions, [levels](const vk::BufferImageCopy& region) {
			return region.imageSubresource.mipLevel >= levels;
		});
		if (texture.regions.empty()) {
			return false;
		}
		if (!texture.tiles.empty()) {
			texture.tiles.clear();
			if (!TextureBuildGpuTileInfos(copy_size, texture.regions, texture.layout, levels,
			                              texture.tiles)) {
				return false;
			}
		}
	}
	InvalidateCopyFeedback(image.info.data.address, copy_size);
	NoteGpuWrite(image.info.data.address, copy_size);
	m_texture_cache.DownloadImageData(image, buffer, buf_offset, copy_size, std::move(plan));
	return true;
}

bool TextureCache::TryDownloadImage(ImageId id) {
	auto& image = m_slot_images[id];
	if (image.depth_id) {
		return false;
	}
	auto plan = BuildDownload(image);
	if (!plan.valid || !SafeToDownload(image)) {
		return false;
	}
	const auto range    = image.info.data;
	auto&      download = m_buffer_cache.GetUtilityBuffer(MemoryUsage::Download);
	// (Larger than the download buffer, it could not be mapped: not downloaded, and kept by the caller.)
	if (range.size > download.Size() / 2) {
		return false;
	}
	auto [mapped, offset] =
	    download.Map(range.size, std::max<uint64_t>(image.info.bytes_per_block, 4));
	if (mapped == nullptr) {
		EXIT("TextureCache: failed to map reusable download buffer\n");
	}
	download.Commit();
	if (!LibKernel::Memory::TryReadBacking(range.address, mapped, range.size)) {
		return false;
	}
	download.Flush(offset, range.size);

	DownloadImageData(image, download, offset, range.size, std::move(plan));
	vk::BufferMemoryBarrier barrier {};
	barrier.srcAccessMask = vk::AccessFlagBits::eMemoryWrite | vk::AccessFlagBits::eTransferWrite |
	                        vk::AccessFlagBits::eShaderWrite;
	barrier.dstAccessMask = vk::AccessFlagBits::eHostRead;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.buffer              = download.Handle();
	barrier.offset              = offset;
	barrier.size                = range.size;
	m_scheduler.EndRendering();
	m_scheduler.Current().Handle().pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
	                                               vk::PipelineStageFlagBits::eHost, {}, 0, nullptr,
	                                               1, &barrier, 0, nullptr);
	const auto tick = m_scheduler.CurrentTick();
	// The pages stay write-watched until the write-back: a CPU write before it (the collector deletes the image at
	// once, a CPU write untracks it) is newer than the image's bytes, and takes its page from the write-back
	// (ReleaseDownloadPages). Written back whole, it overwrote such writes (game data in reused memory).
	const auto first_page = range.address & ~(TRACKER_PAGE_SIZE - 1);
	const auto end_page   = (range.address + range.size + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
	m_page_manager.UpdatePageWatchers<true>(first_page, end_page - first_page);
	{
		std::lock_guard lock(m_download_mutex);
		m_pending_downloads.push_back(
		    {range.address, range.size, tick, first_page, std::vector<bool>((end_page - first_page) / TRACKER_PAGE_SIZE, true)});
	}
	m_scheduler.DeferPriorityOperation([this, &download, range, mapped, offset, tick] {
		download.Invalidate(offset, range.size);
		std::lock_guard lock(m_download_mutex);
		const auto done = std::ranges::find_if(m_pending_downloads, [&](const PendingDownload& pending) {
			return pending.address == range.address && pending.size == range.size && pending.tick == tick;
		});
		if (done == m_pending_downloads.end()) return;
		// The pages it still holds, by runs: written back, then let go.
		const auto& held = done->held;
		for (size_t first = 0; first < held.size();) {
			if (!held[first]) {
				++first;
				continue;
			}
			auto last = first + 1;
			while (last < held.size() && held[last]) ++last;
			const auto run_begin = done->first_page + first * TRACKER_PAGE_SIZE;
			const auto run_end   = done->first_page + last * TRACKER_PAGE_SIZE;
			const auto begin     = std::max(run_begin, range.address);
			const auto end       = std::min(run_end, range.address + range.size);
			LibKernel::Memory::WriteBacking(begin, mapped + (begin - range.address), end - begin, "image");
			if (Scout::Running()) Scout::NoteHostWrite(begin, end - begin, true);
			m_page_manager.UpdatePageWatchers<false>(run_begin, run_end - run_begin);
			first = last;
		}
		m_pending_downloads.erase(done);
	});
	return true;
}

// The offload's downloads (checks, restores) into `host` (system memory, `total` bytes, zeros where no subresource lands):
// each image detiled into a video-memory scratch buffer, then one linear copy over. The tiler's scattered writes went
// straight over the bus before, a few bytes at a time: after each scan the frame's GPU work ended hundreds of ms late
// and the game waited for it (walk frames of 130-830 ms, the render thread idle). The scratch buffer lives until the GPU
// is done with it (the caller keeps it).
std::unique_ptr<Buffer> TextureCache::StageOffloadDownloads(std::vector<std::pair<Image*, DownloadPlan>>& images,
                                                            const std::vector<uint64_t>& offsets, uint64_t total,
                                                            Buffer& host) {
	auto scratch = std::make_unique<Buffer>(m_graphics, m_scheduler, MemoryUsage::DeviceLocal, 0, AllFlags, total);
	m_scheduler.EndRendering();
	scratch->Fill(0, total, 0);
	for (size_t i = 0; i < images.size(); i++)
		DownloadImageData(*images[i].first, *scratch, offsets[i], images[i].first->info.data.size, std::move(images[i].second));
	m_scheduler.EndRendering();
	host.CopyFrom(m_scheduler.Current(), *scratch, 0, 0, total);
	vk::BufferMemoryBarrier barrier {};
	barrier.srcAccessMask       = vk::AccessFlagBits::eMemoryWrite | vk::AccessFlagBits::eTransferWrite;
	barrier.dstAccessMask       = vk::AccessFlagBits::eHostRead;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.buffer              = host.Handle();
	barrier.offset              = 0;
	barrier.size                = total;
	m_scheduler.Current().Handle().pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands, vk::PipelineStageFlagBits::eHost,
	                                               {}, 0, nullptr, 1, &barrier, 0, nullptr);
	return scratch;
}

// KYTY_TEXTURE_OFFLOAD(_PROBE) (texture-offload.h): every 120 flips, a sampled-only texture image clean at two scans in
// a row (GPU work never wrote it, no CPU write since its upload, tracked whole) has its whole pages probed, or dropped
// once a download of it gave its guest bytes back exactly (checked here first, 16 MiB of images a scan by default).
void TextureCache::OffloadScan(uint64_t tick) {
#if KYTY_TEXTURE_OFFLOAD_SUPPORTED
	const bool offload = TextureOffload::GetMode() == TextureOffload::Mode::Offload;
	TextureOffload::Drain();
	TextureOffload::Report(false);
	std::erase_if(m_offload_checks, [&](const std::unique_ptr<OffloadCheck>& check) {
		if (!check->done.load(std::memory_order_acquire)) return false;
		for (const auto& result: check->results) {
			m_offload_exact[result.serial] = result.equal;
			if (!result.equal && result.known) m_offload_differ_kinds.insert(result.kind);
		}
		for (const auto& entry: check->entries) m_offload_checking.erase(entry.serial);
		return true;
	});
	std::erase_if(m_offload_restores,
	              [](const std::unique_ptr<OffloadRestore>& restore) { return restore->done.load(std::memory_order_acquire); });
	// (The collector's retirements just recorded theirs: on their way now, for whoever waits for them.)
	if (m_offload_unsubmitted) {
		m_offload_unsubmitted = false;
		m_scheduler.Flush();
	}
	if (tick % 120 != 0) return;
#if KYTY_FILE_OFFLOAD_SUPPORTED
	if (FileOffload::Enabled()) OffloadFiles();
#endif
	if (!TextureOffload::Enabled()) return;
	// (Diagnostics: where a scan's time goes, printed when it took 10 ms or more.)
	using Clock          = std::chrono::steady_clock;
	const auto scan_start = Clock::now();
	double     ms[8] {}; // images, drain, watch, discard, protect, buffer, record, total
	const auto since = [](Clock::time_point from) { return std::chrono::duration<double, std::milli>(Clock::now() - from).count(); };
	constexpr uint64_t MinSize     = uint64_t {256} << 10u;
	constexpr uint64_t MaxSize     = uint64_t {512} << 20u;
	// (KYTY_TEXTURE_OFFLOAD_CHECK_MB, default 16: the images a scan checks. Their downloads go with the frame's GPU work: 128
	// MiB a scan made walk frames of 30-55 ms every 2 s, the game waiting for its GPU work behind them.)
	static const uint64_t CheckBudget = [] {
		const char* value = std::getenv("KYTY_TEXTURE_OFFLOAD_CHECK_MB");
		return (value != nullptr && value[0] != '\0' ? std::strtoull(value, nullptr, 10) : uint64_t {16}) << 20u;
	}();
	const auto         pages_of    = [](const Image& image) {
        return std::pair {(image.info.data.address + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1),
                          image.info.data.End() & ~(TRACKER_PAGE_SIZE - 1)};
	};
	std::unordered_map<uint64_t, uint64_t>        seen;
	std::vector<ImageId>                          take;
	std::vector<std::pair<ImageId, DownloadPlan>> check;
	uint64_t                                      check_bytes = 0;
	m_slot_images.ForEach([&](ImageId id, Image& image) {
		if (!image.registered || image.depth_id || image.IsGpuModified() || image.IsCpuDirty() || image.IsBufferModified() ||
		    !image.usage.texture || image.usage.storage || image.usage.render_target || image.usage.depth_target ||
		    image.usage.video_out || !image.IsTracked() || !image.untracked_holes.empty())
			return;
		if (image.recorte != 0) return; // (vram-recorte: no download gives its guest bytes back: never offloaded)
		const auto [begin, end] = pages_of(image);
		if (end <= begin || end - begin < MinSize) return;
		const auto first   = m_offload_clean.find(image.serial);
		seen[image.serial] = first != m_offload_clean.end() ? first->second : tick;
		if (first == m_offload_clean.end() || TextureOffload::Taken(begin, end - begin, image.serial)) return;
		if (!offload) {
			take.push_back(id);
			return;
		}
		if (image.backing.image == nullptr || image.info.data.size > MaxSize ||
		    HasPendingDownload(image.info.data.address, image.info.data.size))
			return;
		if (const auto exact = m_offload_exact.find(image.serial); exact != m_offload_exact.end()) {
			if (exact->second) take.push_back(id);
			return;
		}
		if (m_offload_checking.contains(image.serial) || check_bytes >= CheckBudget) return;
		// (A texture in depth tiling has no download: BuildTextureTransfer ends the emulator on one. Of a kind a check found
		// to differ: not checked again.)
		if (image.info.tile_mode == Prospero::TileMode::kDepth || m_offload_differ_kinds.contains(OffloadKind(image))) {
			m_offload_exact[image.serial] = false;
			return;
		}
		for (uint64_t at = begin; at < end;) {
			const auto mapping_end = Libs::LibKernel::Memory::BackingMappingEnd(at);
			const auto piece       = mapping_end > at ? std::min(mapping_end, end) - at : 0;
			if (piece == 0 || Libs::LibKernel::Memory::TryGetBackingPointer(at, piece) == nullptr) {
				m_offload_exact[image.serial] = false; // (no backing bytes for all of it: never taken)
				return;
			}
			at += piece;
		}
		auto plan = BuildDownload(image);
		// (No buffer the GPU wrote over it: its guest bytes are the image's.)
		if (!plan.valid || plan.depth_target || m_buffer_cache.HasGpuDirtyBytes(image.info.data.address, image.info.data.size)) {
			m_offload_exact[image.serial] = false;
			return;
		}
		check_bytes += (image.info.data.size + 255) & ~uint64_t {255};
		check.emplace_back(id, std::move(plan));
	});
	m_offload_clean.swap(seen);
	std::erase_if(m_offload_exact, [&](const auto& item) { return !m_offload_clean.contains(item.first); });
	ms[0] = since(scan_start);
	const auto report = [&] {
		ms[7] = since(scan_start);
		if (ms[7] < 10.0) return;
		std::printf("Texture offload: scan %.1f ms (images %.1f; %zu taken: drain %.1f, watch %.1f, discard %.1f, protect %.1f; %zu "
		            "checked: buffer %.1f, record %.1f)\n",
		            ms[7], ms[0], take.size(), ms[1], ms[2], ms[3], ms[4], check.size(), ms[5], ms[6]);
	};
	std::vector<std::pair<uint64_t, uint64_t>> discards;
	for (const auto id: take) {
		auto& image             = m_slot_images[id];
		const auto [begin, end] = pages_of(image);
		std::vector<TextureOffload::Piece> pieces;
		uint64_t                           covered = 0;
		for (uint64_t at = begin; at < end;) {
			const auto  mapping_end = Libs::LibKernel::Memory::BackingMappingEnd(at);
			const auto  piece       = mapping_end > at ? std::min(mapping_end, end) - at : 0;
			const auto* backing     = piece != 0 ? Libs::LibKernel::Memory::TryGetBackingPointer(at, piece) : nullptr;
			if (backing == nullptr) break;
			pieces.push_back({reinterpret_cast<uint64_t>(backing), piece});
			covered += piece;
			at += piece;
		}
		// (Two images of one scan over the same pages, aliases of a format: the first one only. A range's pages are one
		// image's.)
		if (covered != end - begin || TextureOffload::Taken(begin, end - begin, image.serial)) continue;
		// (Pending upload jobs read its backing first. Known before its protection: a fault on its pages finds it; a
		// game thread's waits for the render thread, which drops its pages first.)
		auto mark = Clock::now();
		if (offload) AsyncUpload::DrainRange(begin, end - begin);
		ms[1] += since(mark);
		mark = Clock::now();
		TextureOffload::Add(begin, end - begin, pieces, image.serial,
		                    (static_cast<uint64_t>(id.generation) << 32u) | id.index, offload, [&] {
			                    m_page_manager.UpdateReadWatchers<true>(begin, end - begin);
			                    // (Its no access now, not with this thread's other deferred
			                    // ones: TextureOffload::Add.)
			                    PageManager::FlushDeferredProtection(begin, end - begin);
		                    });
		ms[2] += since(mark);
		if (offload) {
			discards.emplace_back(begin, end - begin);
			continue;
		}
		mark = Clock::now();
		for (const auto& piece: pieces)
			(void)TextureOffload::Protect(piece.backing, piece.size, TextureOffload::Access::None);
		ms[4] += since(mark);
	}
	// The pages dropped by the worker thread (DiscardVirtualMemory took 10-90 ms of the render thread a scan): until then
	// they hold their bytes, and a restore meanwhile has nothing to wait for.
	if (!discards.empty()) {
		OffloadWorker::Post([discards = std::move(discards)] {
			// (Windows, KYTY_TEXTURE_OFFLOAD_TRIM=0: the guest view's pages left to Windows. Linux:
			// the hole freed them.)
			static const bool trim = [] {
				const char* value = std::getenv("KYTY_TEXTURE_OFFLOAD_TRIM");
				return value == nullptr || value[0] != '0';
			}();
			for (const auto& [begin, size]: discards)
				if (TextureOffload::DiscardRange(begin) && trim)
					Libs::LibKernel::Memory::TrimGuestRange(begin, size);
		});
	}
	if (check.empty()) {
		report();
		return;
	}
	auto mark     = Clock::now();
	auto entry    = std::make_unique<OffloadCheck>();
	entry->buffer = std::make_unique<Buffer>(m_graphics, m_scheduler, MemoryUsage::Download, 0, AllFlags, check_bytes);
	ms[5]         = since(mark);
	mark          = Clock::now();
	uint64_t                                      offset = 0;
	std::vector<std::pair<Image*, DownloadPlan>> downloads;
	std::vector<uint64_t>                         offsets;
	for (auto& [id, plan]: check) {
		auto& image             = m_slot_images[id];
		const auto [begin, end] = pages_of(image);
		const auto& info = image.info;
		char        what[160];
		std::snprintf(what, sizeof(what), "fmt=%u tile=%u %ux%ux%u levels=%u layers=%u size=0x%llx bgra16=%d",
		              static_cast<uint32_t>(info.guest_format), static_cast<uint32_t>(info.tile_mode), info.extent.width,
		              info.extent.height, info.extent.depth, info.resources.levels, info.resources.layers,
		              static_cast<unsigned long long>(info.data.size), info.bgra16 ? 1 : 0);
		entry->entries.push_back({image.serial, info.data.address, begin, end, offset, OffloadKind(image), what});
		m_offload_checking.insert(image.serial);
		downloads.emplace_back(&image, std::move(plan));
		offsets.push_back(offset);
		offset += (image.info.data.size + 255) & ~uint64_t {255};
	}
	// (Bytes between subresources: zeros, as a restore leaves them.)
	entry->scratch = StageOffloadDownloads(downloads, offsets, check_bytes, *entry->buffer);
	ms[6]          = since(mark);
	auto* raw = entry.get();
	m_offload_checks.push_back(std::move(entry));
	report();
	m_scheduler.DeferPriorityOperation([raw] { OffloadWorker::Post([raw] {
		if (!g_offload_alive.load(std::memory_order_acquire)) {
			raw->done.store(true, std::memory_order_release);
			return;
		}
		raw->buffer->Invalidate(0, raw->buffer->Size());
		const auto* mapped = raw->buffer->Mapped().data();
		uint64_t    bytes = 0, failed = 0;
		static std::atomic<uint32_t> reports {0};
		for (const auto& item: raw->entries) {
			// The image's whole pages against guest memory's backing bytes, a mapping at a time.
			bool     equal = true, known = true;
			uint64_t first = 0;
			// (Not over another image's range taken since (a texture streamed in where an offloaded one was): its bytes
			// are gone, a read of them a miss and zeros, "differs" for the kind. Discards run on this thread: none during
			// the compare.)
			if (TextureOffload::Overlaps(item.begin, item.end - item.begin)) equal = known = false;
			for (uint64_t at = item.begin; at < item.end && equal;) {
				const auto  mapping_end = Libs::LibKernel::Memory::BackingMappingEnd(at);
				const auto  piece       = mapping_end > at ? std::min(mapping_end, item.end) - at : 0;
				const auto* backing     = piece != 0 ? Libs::LibKernel::Memory::TryGetBackingPointer(at, piece) : nullptr;
				const auto* downloaded  = mapped + item.offset + (at - item.address);
				known = backing != nullptr;
				equal = known && std::memcmp(backing, downloaded, piece) == 0;
				if (!equal && known) {
					first = at;
					while (first < at + piece && backing[first - at] == downloaded[first - at]) ++first;
				}
				at += std::max<uint64_t>(piece, 1);
			}
			if (!equal && known && reports.fetch_add(1, std::memory_order_relaxed) < 24) {
				std::printf("Texture offload: download differs from the guest bytes at +0x%llx: %s\n",
				            static_cast<unsigned long long>(first - item.address), item.what.c_str());
			}
			bytes += item.end - item.begin;
			failed += equal || !known ? 0 : 1;
			raw->results.push_back({item.serial, item.kind, equal, known});
		}
		TextureOffload::NoteCheck(raw->entries.size(), bytes, failed);
		raw->done.store(true, std::memory_order_release);
	}); });
#else
	(void)tick;
#endif
}

#if KYTY_FILE_OFFLOAD_SUPPORTED
// The offload worker's compares of a scan's file ranges (CheckFileRange) 8 MiB at a time, each
// batch posting the next: an image's asynchronous restore posted meanwhile, which threads wait for,
// runs between two batches, not after a whole scan's (up to 256 MiB of reads and compares).
static void PostFileChecks(std::shared_ptr<std::vector<std::pair<uint64_t, uint64_t>>> taken,
                           size_t first, bool drop) {
	OffloadWorker::Post([taken = std::move(taken), first, drop]() mutable {
		constexpr uint64_t Batch = uint64_t {8} << 20u;
		uint64_t           bytes = 0;
		size_t             next  = first;
		for (; next < taken->size() && bytes < Batch; ++next) {
			TextureOffload::CheckFileRange((*taken)[next].first, drop);
			bytes += (*taken)[next].second;
		}
		if (next < taken->size()) PostFileChecks(std::move(taken), next, drop);
	});
}
#endif

// KYTY_FILE_OFFLOAD (file-offload.h; from OffloadScan, every 120 flips): pieces of APR reads that
// no read replaced for 10 s are taken (the page manager's hold on the guest view, no access in the
// backing view: each touch faults from now on) and compared with their files by the offload
// worker, which drops the equal ones (KYTY_FILE_OFFLOAD=1).
void TextureCache::OffloadFiles() {
#if KYTY_FILE_OFFLOAD_SUPPORTED
	static const auto age = [] {
		const char* value = std::getenv("KYTY_FILE_OFFLOAD_AGE");
		return std::chrono::seconds(
		    value != nullptr && value[0] != '\0' ? std::strtoull(value, nullptr, 10) : 10);
	}();
	// (KYTY_FILE_OFFLOAD_SCAN_MB, default 256: the bytes a scan takes;
	// KYTY_FILE_OFFLOAD_SCAN_RANGES, default 256: the ranges, each a hold and protection changes on
	// this thread.)
	static const uint64_t budget = [] {
		const char* value = std::getenv("KYTY_FILE_OFFLOAD_SCAN_MB");
		return (value != nullptr && value[0] != '\0' ? std::strtoull(value, nullptr, 10)
		                                             : uint64_t {256})
		       << 20u;
	}();
	static const size_t count = [] {
		const char* value = std::getenv("KYTY_FILE_OFFLOAD_SCAN_RANGES");
		return static_cast<size_t>(
		    value != nullptr && value[0] != '\0' ? std::strtoull(value, nullptr, 10) : 256);
	}();
	const auto start = std::chrono::steady_clock::now();
	const bool drop  = FileOffload::GetMode() == FileOffload::Mode::Offload;
	auto       taken = std::make_shared<std::vector<std::pair<uint64_t, uint64_t>>>();
	// (As IsRegionGpuModified, under the lock this thread holds: OffloadScan's caller.)
	const auto gpu_written = [&](uint64_t begin, uint64_t size) {
		if (m_buffer_cache.IsRegionGpuModified(begin, size)) return true;
		for (const auto id: FindImagesInRegion(begin, size, false)) {
			const auto& image = m_slot_images[id];
			if (!image.depth_id && image.IsGpuModified() && !image.IsDefinitelyCpuDirty())
				return true;
		}
		return false;
	};
	for (const auto& candidate: FileOffload::Take(age, budget, count)) {
		const uint64_t                     size = candidate.end - candidate.begin;
		std::vector<TextureOffload::Piece> pieces;
		uint64_t                           covered = 0;
		for (uint64_t at = candidate.begin; at < candidate.end;) {
			const auto  mapping_end = Libs::LibKernel::Memory::BackingMappingEnd(at);
			const auto  piece = mapping_end > at ? std::min(mapping_end, candidate.end) - at : 0;
			const auto* backing =
			    piece != 0 ? Libs::LibKernel::Memory::TryGetBackingPointer(at, piece) : nullptr;
			if (backing == nullptr) break;
			pieces.push_back({reinterpret_cast<uint64_t>(backing), piece});
			covered += piece;
			at += piece;
		}
		// (Memory without backing bytes for all of it, flexible memory, or under a taken range:
		// left alone. So is memory mapped at another guest address too (a write there would not
		// fault) and memory the GPU wrote (its bytes are the GPU's, read back when the game reads
		// them).)
		if (covered != size || TextureOffload::AnyTaken(candidate.begin, size) ||
		    !Libs::LibKernel::Memory::IsUniqueGuestBackingRangeAcrossMappings(candidate.begin,
		                                                                      size) ||
		    gpu_written(candidate.begin, size))
			continue;
		const auto hold = [&] {
			m_page_manager.UpdateReadWatchers<true>(candidate.begin, size);
			// (Its no access now, not with this thread's other deferred ones: TextureOffload::Add.
			// The worker's compare comes after it too.)
			PageManager::FlushDeferredProtection(candidate.begin, size);
		};
		if (TextureOffload::AddFile(candidate.begin, size, std::move(pieces), candidate.file,
		                            candidate.offset, hold))
			taken->emplace_back(candidate.begin, size);
	}
	const auto us = std::chrono::duration_cast<std::chrono::microseconds>(
	    std::chrono::steady_clock::now() - start);
	TextureOffload::NoteFileScan(taken->size(), static_cast<uint64_t>(us.count()));
	if (!taken->empty()) PostFileChecks(std::move(taken), 0, drop);
#endif
}

// Render thread (a speculation's recorder refuses): the discarded ranges over [vaddr, vaddr + size) downloaded back from their images in one submission,
// the render thread waiting for it; their read watchers then go.
void TextureCache::RestoreOffloaded(uint64_t vaddr, uint64_t size, uint8_t touch_value, bool async) {
#if KYTY_TEXTURE_OFFLOAD_SUPPORTED
	if (CommandScheduler::ThreadRecorder() != nullptr) throw CommandScheduler::RecorderRefusal {"texture offload restore"};
	const auto touch  = static_cast<TextureOffload::Touch>(touch_value);
#if KYTY_FILE_OFFLOAD_SUPPORTED
	// (Dropped file bytes there: read back from their files first, on this thread. Not for an image
	// gone: nothing reads them.)
	if (touch != TextureOffload::Touch::Count && touch != TextureOffload::Touch::ImageGone)
		TextureOffload::RestoreFiles(vaddr, size, touch);
#endif
	auto       ranges = TextureOffload::BeginRestore(vaddr, size, touch, touch == TextureOffload::Touch::Count, async);
	if (ranges.empty()) return;
	const auto                         start = std::chrono::steady_clock::now();
	std::unique_lock<TextureCacheLock> lock(m_lock, std::defer_lock);
	if (!m_lock.OwnedByCurrentThread()) lock.lock();
	else m_lock.CloseWindow(); // (mode 4: a restore inside an upload's window writes: the readers out first)
	struct Job {
		size_t       range  = 0;
		Image*       image  = nullptr;
		DownloadPlan plan   = {};
		uint64_t     offset = 0;
	};
	std::vector<Job> jobs;
	uint64_t         total = 0, bytes = 0, lost = 0;
	for (size_t i = 0; i < ranges.size(); i++) {
		const auto& range = ranges[i];
		for (const auto& piece: range.pieces)
			(void)TextureOffload::Protect(piece.backing, piece.size,
			                              TextureOffload::Access::ReadWrite);
		auto* image = m_slot_images.try_get(ImageId {static_cast<uint32_t>(range.image), static_cast<uint32_t>(range.image >> 32u)});
		auto  plan  = image != nullptr && image->serial == range.serial && image->backing.image != nullptr ? BuildDownload(*image)
		                                                                                                 : DownloadPlan {};
		if (!plan.valid || plan.depth_target) {
			lost++;
			std::printf("Texture offload: LOST 0x%llx..0x%llx (its image gone or not downloadable: zeros)\n",
			            static_cast<unsigned long long>(range.begin), static_cast<unsigned long long>(range.end));
			continue;
		}
		jobs.push_back({i, image, std::move(plan), total});
		total += (image->info.data.size + 255) & ~uint64_t {255};
	}
	if (!jobs.empty()) {
		auto                                          owned    = std::make_unique<Buffer>(m_graphics, m_scheduler, MemoryUsage::Download, 0, AllFlags, total);
		auto&                                         download = *owned;
		std::vector<std::pair<Image*, DownloadPlan>> downloads;
		std::vector<uint64_t>                         offsets;
		for (auto& job: jobs) {
			downloads.emplace_back(job.image, std::move(job.plan));
			offsets.push_back(job.offset);
		}
		auto scratch = StageOffloadDownloads(downloads, offsets, total, download);
		if (async) {
			auto restore     = std::make_unique<OffloadRestore>();
			restore->buffer  = std::move(owned);
			restore->scratch = std::move(scratch);
			restore->lost   = lost;
			restore->start  = start;
			for (const auto& job: jobs) {
				const auto& range = ranges[job.range];
				restore->copies.push_back({job.range, job.offset + (range.begin - job.image->info.data.address)});
				restore->bytes += range.end - range.begin;
			}
			restore->ranges = std::move(ranges);
			auto* raw       = restore.get();
			m_offload_restores.push_back(std::move(restore));
			m_offload_unsubmitted = true;
			m_scheduler.DeferPriorityOperation([this, raw] { OffloadWorker::Post([this, raw] {
				if (!g_offload_alive.load(std::memory_order_acquire)) {
					raw->done.store(true, std::memory_order_release);
					return;
				}
				raw->buffer->Invalidate(0, raw->buffer->Size());
				const auto* mapped = raw->buffer->Mapped().data();
				for (const auto& copy: raw->copies) {
					const auto* source = mapped + copy.source;
					for (const auto& piece: raw->ranges[copy.range].pieces) {
						std::memcpy(reinterpret_cast<void*>(piece.backing), source, piece.size);
						source += piece.size;
					}
				}
				if (Scout::Running())
					for (const auto& range: raw->ranges) Scout::NoteHostWrite(range.begin, range.end - range.begin, true);
				for (const auto& range: raw->ranges) m_page_manager.UpdateReadWatchers<false>(range.begin, range.end - range.begin);
				const auto us = static_cast<uint64_t>(
				    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - raw->start).count());
				TextureOffload::EndRestore(raw->ranges, raw->bytes, us, raw->lost);
				raw->done.store(true, std::memory_order_release);
			}); });
			return;
		}
		m_scheduler.Wait(m_scheduler.CurrentTick());
		download.Invalidate(0, total);
		const auto* mapped = download.Mapped().data();
		for (const auto& job: jobs) {
			const auto& range  = ranges[job.range];
			const auto* source = mapped + job.offset + (range.begin - job.image->info.data.address);
			for (const auto& piece: range.pieces) {
				std::memcpy(reinterpret_cast<void*>(piece.backing), source, piece.size);
				source += piece.size;
			}
			bytes += range.end - range.begin;
		}
	}
	if (Scout::Running())
		for (const auto& range: ranges) Scout::NoteHostWrite(range.begin, range.end - range.begin, true);
	for (const auto& range: ranges) m_page_manager.UpdateReadWatchers<false>(range.begin, range.end - range.begin);
	const auto us = static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
	TextureOffload::EndRestore(ranges, bytes, us, lost);
	static std::atomic<uint32_t> reports {0};
	if (us >= 2000 && reports.fetch_add(1, std::memory_order_relaxed) < 64) {
		std::printf("Texture offload: restore of %zu ranges (%.1f MiB, %s) took %.1f ms\n", ranges.size(), bytes / 1048576.0,
		            touch == TextureOffload::Touch::Count ? "after a miss" : TextureOffload::TouchName(touch), us / 1000.0);
	}
#else
	(void)vaddr, (void)size, (void)touch_value;
#endif
}

bool TextureCache::HasPendingDownload(uint64_t address, uint64_t size) {
	std::lock_guard lock(m_download_mutex);
	return std::ranges::any_of(m_pending_downloads, [&](const PendingDownload& pending) {
		return address < pending.address + pending.size && pending.address < address + size;
	});
}

void TextureCache::ReleaseDownloadPages(uint64_t address, uint64_t size) {
	std::lock_guard lock(m_download_mutex);
	for (auto& pending: m_pending_downloads) {
		if (address >= pending.address + pending.size || pending.address >= address + size) continue;
		const auto begin = std::max(address, pending.address) & ~(TRACKER_PAGE_SIZE - 1);
		const auto end   = std::min(address + size, pending.address + pending.size);
		for (auto page = begin; page < end; page += TRACKER_PAGE_SIZE) {
			const auto index = (page - pending.first_page) / TRACKER_PAGE_SIZE;
			if (index >= pending.held.size() || !pending.held[index]) continue;
			pending.held[index] = false;
			m_page_manager.UpdatePageWatchers<false>(page, TRACKER_PAGE_SIZE);
			LiveCounters::Add(LiveCounters::DownloadPagesReleased);
		}
	}
}

uint64_t TextureCache::PendingDownloadTick(uint64_t address, uint64_t size) {
	std::lock_guard lock(m_download_mutex);
	uint64_t        latest = 0;
	for (const auto& pending: m_pending_downloads) {
		if (address < pending.address + pending.size && pending.address < address + size) {
			latest = std::max(latest, pending.tick);
		}
	}
	return latest;
}

void TextureCache::TouchSpeculated(Image& image, uint64_t serial) {
	std::scoped_lock lock {m_lock};
	if (image.serial != serial || !image.registered) return;
	image.frame_accessed_last = m_frame.load(std::memory_order_relaxed);
	TouchImage(image);
}

void TextureCache::TouchSpeculated(std::span<const std::pair<Image*, uint64_t>> images) {
	if (images.empty()) return;
	std::scoped_lock lock {m_lock};
	const auto   frame = m_frame.load(std::memory_order_relaxed);
	const Image* last  = nullptr;
	for (const auto& [image, serial]: images) {
		if (image == last) continue;
		last = image;
		if (image->serial != serial || !image->registered) continue;
		image->frame_accessed_last = frame;
		TouchImage(*image);
	}
}

void TextureCache::InvalidateMemoryFromGPU(uint64_t address, uint64_t size, const char* source, const uint32_t* fill) {
	if (!GuestRange {address, size}.Valid()) {
		return;
	}
	if (auto* spec = Spec::Current()) {
		spec->NoteInvalidated(address, size); // (when it is committed)
		return;
	}
	std::scoped_lock lock {m_lock};
	const auto images = FindImagesInRegion(address, size, true);
	for (const auto id: images) {
		auto& image = m_slot_images[id];
		if (!image.Overlaps(address, size)) {
			continue;
		}
		if (image.depth_id) {
			auto* depth = m_slot_images.try_get(image.depth_id);
			if (depth != nullptr && depth->info.HasStencil() && depth->backing.image != nullptr) {
				depth->MarkStencilModified();
			}
			continue;
		}
		static const bool log_uploads = std::getenv("KYTY_UPLOAD_LOG") != nullptr;
		if (log_uploads && !image.IsBufferModified()) {
			std::printf("[tsc %llu] BUFFER-WRITE %s write=0x%llx+0x%llx image=0x%llx+0x%llx fmt=%u %ux%u shader=0x%llx\n",
			            static_cast<unsigned long long>(__rdtsc()), source,
			            static_cast<unsigned long long>(address), static_cast<unsigned long long>(size),
			            static_cast<unsigned long long>(image.info.data.address),
			            static_cast<unsigned long long>(image.info.data.size),
			            static_cast<uint32_t>(image.info.guest_format), image.info.extent.width,
			            image.info.extent.height,
			            static_cast<unsigned long long>(LiveCounters::g_last_dispatch_shader));
		}
		if (image.IsGpuModified()) {
			image.ClearGpuModified();
		}
		// (The written bytes of it: InitializeImage uploads only the subresources over them.)
		const auto begin = std::max(address, image.info.data.address), end = std::min(address + size, image.info.data.End());
		if (fill != nullptr) {
			image.MarkBufferFilled(begin, end, *fill);
		} else {
			image.MarkBufferModified(begin, end);
		}
	}
}

bool TextureCache::SpecTargetOver(uint64_t address, uint64_t size) {
	const auto* spec = Spec::Current();
	if (spec == nullptr || size == 0) return false;
	for (const auto& target: spec->pending_targets)
		if (target.image != nullptr && target.image->Overlaps(address, size)) return true;
	return false;
}

bool TextureCache::SpecVirtualOverlap(uint64_t address, uint64_t size) {
	if (!Spec::On() || size == 0 || t_virtual_ranges.ranges.empty()) return false;
	const auto* spec = Spec::Current();
	return spec != nullptr && spec->id == t_virtual_ranges.spec_id && t_virtual_ranges.Overlaps(address, size);
}

bool TextureCache::HasTrackedDataOverlap(uint64_t address, uint64_t size) {
	if (!GuestRange {address, size}.Valid()) return true;
	// (Mode 4: a no-image target of the calling translation, its image the commit's.)
	if (SpecVirtualOverlap(address, size)) return true;
	std::scoped_lock lock {m_lock};
	return !FindImagesInRegion(address, size, false).empty();
}

bool TextureCache::TryTrackedDataOverlap(uint64_t address, uint64_t size, bool* overlap) {
	if (!GuestRange {address, size}.Valid() || SpecVirtualOverlap(address, size)) {
		*overlap = true;
		return true;
	}
	if (!m_lock.try_lock()) return false;
	std::unique_lock<TextureCacheLock> lock(m_lock, std::adopt_lock);
	*overlap = !FindImagesInRegion(address, size, false).empty();
	return true;
}

bool TextureCache::HasGpuWrittenImageOverlap(uint64_t address, uint64_t size) {
	if (!GuestRange {address, size}.Valid()) return true;
	// (Mode 4: a no-image target of the calling translation, GPU-written by its draw from it on in order.)
	if (SpecVirtualOverlap(address, size)) return true;
	const ReadLock lock {m_lock}; // (mode 4: shared on a speculation's thread)
	for (const auto id: FindImagesInRegion(address, size, false)) {
		const auto& image = m_slot_images[id];
		if (image.IsGpuModified() || image.IsStencilModified()) return true;
		if (m_lock.SharedMode() && image.refreshing) return true; // (mode 4, UploadWindow: as when unsure)
	}
	return false;
}

bool TextureCache::SpeculationUsesGpuWrittenImage(uint64_t address, uint64_t size) {
	const auto* spec = Spec::Current();
	if (spec == nullptr || !GuestRange {address, size}.Valid()) return true;
	const ReadLock lock {m_lock}; // (mode 4: shared on a speculation's thread)
	for (const auto id: FindImagesInRegion(address, size, false)) {
		const auto& image = m_slot_images[id];
		// (Any use of its own, conservatively: its work may write it before the texel read. A speculation before it is
		// committed before it: what that one writes lands first, as in order.)
		if ((image.IsGpuModified() || image.IsStencilModified()) && spec->overlay_index.contains(&image)) return true;
		if (m_lock.SharedMode() && image.refreshing) return true; // (mode 4, UploadWindow: as when unsure)
	}
	return false;
}

TextureCache::ReadOnlyBufferOverlap TextureCache::ClassifyReadOnlyBufferOverlap(
    uint64_t address, uint64_t size) {
	if (!GuestRange {address, size}.Valid()) return ReadOnlyBufferOverlap::Unsafe;
	const ReadLock lock {m_lock}; // (mode 4: shared on a speculation's thread)
	const auto     images = FindImagesInRegion(address, size, false);
	for (const auto id : images) {
		const auto& image = m_slot_images[id];
		// Only ordinary sampled images whose contents still come from the CPU.
		// In particular, derived depth/stencil views are not covered by the
		// simpler IsRegionGpuModified query and must remain excluded here.
		if (!image.usage.texture || image.usage.storage || image.usage.render_target ||
		    image.usage.depth_target || image.usage.video_out || image.depth_id ||
		    image.info.IsDepth() || image.info.HasStencil() ||
		    image.info.metadata.kind != ImageMetadataKind::None ||
		    image.IsGpuModified() || image.IsStencilModified() || image.IsBufferModified() ||
		    (m_lock.SharedMode() && image.refreshing)) // (mode 4, UploadWindow: as when unsure)
			return ReadOnlyBufferOverlap::Unsafe;
	}
	return images.empty() ? ReadOnlyBufferOverlap::None : ReadOnlyBufferOverlap::CpuSampled;
}

namespace {

// [begin, end) inside the union of sorted, disjoint [first, second) ranges.
[[nodiscard]] bool RangesCover(const std::vector<std::pair<uint64_t, uint64_t>>& ranges, uint64_t begin,
                               uint64_t end) {
	for (const auto& [from, to]: ranges) {
		if (begin >= end) break;
		if (to <= begin) continue;
		if (from > begin) return false;
		begin = to;
	}
	return begin >= end;
}

} // namespace

// KYTY_WRITE_WINDOW_IMAGES (live write_window_images; -1, the default: on under KYTY_SPECULATE=4; 1 on, 0 off). A buffer the CPU
// rewrites every frame under a large image's released granule (the shadow-map pool's free layers stay released until a
// binding covers them, RefreshDepthLayers) faulted one page at a time every frame: any image over the window refused it
// (~1 boot in 6: 150-380 write faults a frame, ~1 ms). An image lets the window through when a write into it would take it
// partially, every window page holding its bytes is among its released holes (it watches none of them) and its bytes
// there are already dirty: the window hides no write from it and marks nothing of it dirty that was not (the bytes the GPU
// rendered stay outside its dirty ranges). Off: any image refuses.
bool TextureCache::WriteWindowPassesImages(const ImageIds& images, uint64_t begin, uint64_t size) const {
	static auto& on    = LiveSwitch::Find("write_window_images", -1);
	const int64_t mode = on.load(std::memory_order_relaxed);
	if (mode == 0 || (mode < 0 && ::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 4)) {
		return false;
	}
	const auto end = begin + size;
	for (const auto id: images) {
		const auto* image = m_slot_images.try_get(id);
		if (image == nullptr) {
			continue;
		}
		const auto& info = image->info;
		if (!TakesPartialDirty(*image)) {
			return false;
		}
		const auto page_begin = std::max(begin, info.data.address & ~(TRACKER_PAGE_SIZE - 1));
		const auto page_end   = std::min(end, (info.data.End() + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1));
		if (page_begin >= page_end || !RangesCover(image->untracked_holes, page_begin, page_end)) {
			return false;
		}
		const auto byte_begin = std::max(begin, info.data.address);
		const auto byte_end   = std::min(end, info.data.End());
		if (byte_begin >= byte_end || !image->IsPartiallyCpuDirty() ||
		    !RangesCover(image->CpuDirtyRanges(), byte_begin, byte_end)) {
			return false;
		}
	}
	return true;
}

// The CPU-dirty notice a write fault into their released pages gave (validity, the CPU-dirty epoch): the ranges are dirty
// already (WriteWindowPassesImages, under the same lock), so they do not change.
void TextureCache::NoteWriteWindowImages(const ImageIds& images, uint64_t begin, uint64_t size) {
	for (const auto id: images) {
		auto* image = m_slot_images.try_get(id);
		if (image == nullptr) {
			continue;
		}
		const auto& info = image->info;
		image->InvalidateCpuWritePartial(std::max(begin, info.data.address), std::min(begin + size, info.data.End()));
	}
}

bool BufferCache::TryInvalidateCpuWriteWindow(uint64_t fault, uint64_t begin, uint64_t size) {
	if (!GuestRange {begin, size}.Valid()) return false;
	// Follow image -> buffer-region -> page lock order. Hold the image lock
	// through invalidation so registration cannot introduce an alias in between.
	std::unique_lock lock(m_texture_cache.m_lock);
	// (An image over the window refuses it, but with write_window_images one partially dirty there that watches none of
	// its pages: TextureCache::WriteWindowPassesImages.)
	const auto images = m_texture_cache.FindImagesInRegion(begin, size, true);
	if (!images.empty() && !m_texture_cache.WriteWindowPassesImages(images, begin, size)) return false;
	// (Nor a page a pending image download holds: its write fault goes to the texture cache, which lets it go.)
	if (m_texture_cache.HasPendingDownload(begin, size)) return false;
	if (!images.empty()) m_texture_cache.NoteWriteWindowImages(images, begin, size);
	// Registration takes the image lock and then this region lock, so handing the image
	// lock over once the region lock is held keeps the check and the state change atomic
	// for it, while the page protection change no longer blocks image lookups.
	const bool handoff = kyty_local_write_window_handoff_mode.load(std::memory_order_relaxed) != 0;
	return m_memory_tracker.TryInvalidateCpuWriteWindow(fault, begin, size, handoff ? &lock : nullptr);
}

bool TextureCache::IsRegionGpuModified(uint64_t address, uint64_t size) {
	if (!GuestRange {address, size}.Valid()) {
		return false;
	}
	// (Mode 4: a no-image target of the calling translation, its image the commit's, GPU-written by its draw from it on in
	// order.)
	if (SpecVirtualOverlap(address, size)) return true;
	// No image over the range: neither the lock nor the page walk. (The command processor asks for every indirect
	// register table, ~11K a frame at 1-1, in memory the CPU writes; the locked instruction alone was 0.7% of the GPU
	// thread.) A registration racing a reader without the lock makes no image the GPU wrote.
	if (!ReadToAsk(m_lock, [&] { return MayHaveImagesRead(address, size); }, true)) return false;
	std::unique_lock lock {m_lock, std::defer_lock};
	if (!LockToAsk(lock)) return true; // (the weave reader's or a worker's: one may be)
	for (const auto id: FindImagesInRegion(address, size, false)) {
		const auto& image = m_slot_images[id];
		// Guest memory holds the CPU's write into the image, and the image can no longer
		// be downloaded: it would only refuse the read. A dead image in reused memory
		// otherwise failed every CPU-side read of the new data until eviction.
		if (!image.depth_id && image.IsGpuModified() && !image.IsDefinitelyCpuDirty()) {
			return true;
		}
	}
	return false;
}

bool TextureCache::IsRegionImageBacked(uint64_t address, uint64_t size) {
	if (!GuestRange {address, size}.Valid()) return false;
	if (SpecVirtualOverlap(address, size)) return true; // (a no-image target the calling speculation's commit makes)
	if (!m_lock.ReadShared([&] { return MayHaveImagesRead(address, size); })) return false;
	const ReadLock lock {m_lock}; // (mode 4: shared on a speculation's thread)
	return !FindImagesInRegion(address, size, false).empty();
}

namespace {

// KYTY_SLOW_LOG_MS: a large image a CPU write or a map made dirty whole, or a partial unmap deleted, and why it took no
// partial dirty state (TextureCache::TryInvalidatePartial).
void LogFullDirty(const char* why, const Image& image, uint64_t address, uint64_t size, bool candidate) {
	if (SlowLog::Threshold() <= 0.0 || image.info.data.size < PartialDirtyMinSize || !image.IsTracked() ||
	    kyty_local_partial_image_dirty_mode.load(std::memory_order_relaxed) == 0) {
		return;
	}
	const auto& info = image.info;
	std::printf("[tsc %llu] FULL-DIRTY %s addr=0x%llx size=0x%llx write=0x%llx+0x%llx candidate=%d "
	            "(depth_id=%d backing=%d samples=%u volume=%d depth=%d stencil_plane=%d compression=%u) "
	            "registered=%d tracked=%d whole=%d take=%d maybe=%d cpu=%d partial=%d gpu=%d buffer=%d "
	            "buffer_ranges=%zu stencil=%d\n",
	            static_cast<unsigned long long>(__rdtsc()), why, static_cast<unsigned long long>(info.data.address),
	            static_cast<unsigned long long>(info.data.size), static_cast<unsigned long long>(address),
	            static_cast<unsigned long long>(size), candidate ? 1 : 0, image.depth_id ? 1 : 0,
	            image.backing.image != nullptr ? 1 : 0, info.samples, info.IsVolume() ? 1 : 0, info.IsDepth() ? 1 : 0,
	            info.HasStencil() ? 1 : 0, static_cast<uint32_t>(info.metadata.compression), image.registered ? 1 : 0,
	            image.IsTracked() ? 1 : 0,
	            image.track_addr == info.data.address && image.track_addr_end == info.data.End() ? 1 : 0,
	            image.CanTakePartialDirty() ? 1 : 0, image.IsMaybeCpuDirty() ? 1 : 0,
	            image.IsDefinitelyCpuDirty() ? 1 : 0, image.IsPartiallyCpuDirty() ? 1 : 0,
	            image.IsGpuModified() ? 1 : 0, image.IsBufferModified() ? 1 : 0, image.BufferModifiedRanges().size(),
	            image.IsStencilModified() ? 1 : 0);
	std::fflush(stdout);
}

} // namespace

void TextureCache::InvalidateCpuAliases(uint64_t address, uint64_t size) {
	const auto page_begin = address & ~(TRACKER_PAGE_SIZE - 1);
	const auto page_end   = (address + size + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
	for (const auto id: FindImagesInRegion(address, size, true)) {
		auto owner = m_slot_images.try_get(id);
		if (owner == nullptr) {
			continue;
		}
		if (owner->Overlaps(address, size)) {
			if (TryInvalidatePartial(*owner, address, size, PartialDirtyGranule)) {
				continue;
			}
			LogFullDirty("write", *owner, address, size, PartialDirtyCandidate(*owner));
			owner->InvalidateCpuWrite(address, size);
			UntrackImage(id, "cpu-write");
			continue;
		}
		const auto image_begin = owner->info.data.address;
		const auto image_end   = owner->info.data.End();
		if (page_end < image_end) {
			UntrackImageHead(id);
		} else if (image_begin < page_begin) {
			UntrackImageTail(id);
		} else {
			MarkAsMaybeDirty(id, *owner);
		}
	}
}

bool TextureCache::IsMeta(uint64_t address) {
	if (!MetaFilterMayHold(address)) return false;
	std::scoped_lock lock {m_lock};
	const auto       found = m_surface_metas.find(address);
	return found != m_surface_metas.end() && found->second.type != MetaDataInfo::Type::PendingDcc;
}

bool TextureCache::IsMetaCleared(uint64_t address, uint32_t slice, uint32_t* fill_value,
                                 bool* fill_known, bool dcc_ok) {
	// A speculation's answer is as after its holes; one it relies on is noted (speculation-state.h).
	auto* spec = slice < 32 && fill_value == nullptr && fill_known == nullptr ? Spec::Current() : nullptr;
	if (spec != nullptr)
		if (const auto known = spec->KnownMeta(address, slice, dcc_ok); known >= 0) return known == 1;
	const auto not_cleared = [&] {
		if (spec != nullptr) spec->NoteMetaRead(address, slice);
		return false;
	};
	if (!MetaFilterMayHold(address)) return not_cleared();
	std::optional<ReadLock> lock; // (mode 4: shared on a speculation's thread)
	std::unique_lock        ask {m_lock, std::defer_lock};
	if (!Weave::OffGpuThread()) lock.emplace(m_lock);
	else if (!LockToAsk(ask)) return true; // (a weave worker's: one may be pending)
	const auto found = m_surface_metas.find(address);
	// KYTY_SPEC_PREDICT_DCC (live spec_predict_dcc): a surface DCC fills clear (every frame, in the game) is read by a
	// speculation as cleared when it finds it not: a fill in work not committed yet, of its command buffer or an earlier
	// one it is not chained to, may clear it before its commit ("commit: a surface cleared"). The draw that would consume
	// the clear becomes a hole (the normal path decides at commit); a not-cleared answer would be checked at commit
	// instead, and a fill meanwhile made the rest of the chunk go in order.
	// (Only for a surface the caller may hold as DCC: m_dcc_filled keeps the addresses fills were tracked at while no
	// image said what the metadata was, no entry or a pending one, and some are depth targets' HTile, which the normal
	// path never finds cleared there: ~42 needless holes a frame on depth targets at the arch, 2 Nov.)
	static auto& predict_dcc = LiveSwitch::Find("spec_predict_dcc", ModeToggle::Default("spec_predict_dcc"));
	const auto   dcc_filled  = [&] {
		return spec != nullptr && dcc_ok && slice < 32 && predict_dcc.load(std::memory_order_relaxed) != 0 &&
		       m_dcc_filled.contains(address);
	};
	if (found == m_surface_metas.end() || found->second.type == MetaDataInfo::Type::PendingDcc ||
	    slice >= 32) {
		return (dcc_filled() && (spec == nullptr || !spec->ConsumedElsewhere(address, slice))) || not_cleared();
	}
	if (fill_value != nullptr) {
		*fill_value = found->second.fill_value;
	}
	if (fill_known != nullptr) {
		*fill_known = found->second.fill_known;
	}
	// (spec_predict_dcc=3: a clear another speculation's hole will consume before this one commits is not this one's.)
	if (spec != nullptr && ((found->second.clear_mask & (1u << slice)) != 0 || dcc_filled()))
		return !spec->ConsumedElsewhere(address, slice) || not_cleared();
	return (found->second.clear_mask & (1u << slice)) != 0 || dcc_filled() || not_cleared();
}

bool TextureCache::ClearMeta(uint64_t address) {
	if (!MetaFilterMayHold(address)) return false;
	std::scoped_lock lock {m_lock};
	const auto       found = m_surface_metas.find(address);
	if (found == m_surface_metas.end() || found->second.type == MetaDataInfo::Type::PendingDcc ||
	    found->second.type == MetaDataInfo::Type::Dcc) {
		// Preserve the broad metadata-clear operation for CMask/FMask/HTile. DCC requires a
		// validated fill value, so an arbitrary compute write must not clear it.
		return false;
	}
	found->second.clear_mask        = UINT32_MAX;
	found->second.fill_known        = false;
	found->second.sample_depth_done = 0;
	MoveMeta(address); // (a clear pending: cached answers ask again)
	return true;
}

bool TextureCache::ClearMeta(uint64_t address, uint32_t fill_value) {
	if (!MetaFilterMayHold(address)) return false;
	std::scoped_lock lock {m_lock};
	const auto       found = m_surface_metas.find(address);
	if (found == m_surface_metas.end() || found->second.type == MetaDataInfo::Type::PendingDcc ||
	    found->second.type == MetaDataInfo::Type::Dcc) {
		return false;
	}
	found->second.clear_mask        = UINT32_MAX;
	found->second.fill_value        = fill_value;
	found->second.fill_known        = true;
	found->second.sample_depth_done = 0;
	MoveMeta(address);
	return true;
}

bool TextureCache::TrackDccFill(uint64_t address, uint64_t size, uint32_t fill_value) {
	if (!GuestRange {address, size}.Valid()) {
		EXIT("TextureCache: invalid DCC fill range\n");
	}
	// DCC fills use a repeated byte code. Require all four bytes of the detected dword to agree,
	// and mark only recognized deferred-clear encodings as logically clear.
	const auto dcc_clear_mask = [fill_value] {
		const auto code = static_cast<uint8_t>(fill_value);
		if (fill_value != static_cast<uint32_t>(code) * 0x01010101u) {
			return 0u;
		}
		switch (code) {
			case 0x00:
			case 0x20:
			case 0x40:
			case 0x80:
			case 0xc0: return UINT32_MAX;
			default: return 0u;
		}
	}();
	std::scoped_lock lock {m_lock};
	// The guest dispatch still writes metadata. An unknown address remains PendingDcc until an
	// image descriptor confirms its role; never reinterpret CMask/FMask/HTile as DCC.
	const auto found = m_surface_metas.try_emplace(address).first;
	MetaFilterAdd(address);
	MoveMeta(address);
	if (found->second.type == MetaDataInfo::Type::PendingDcc ||
	    found->second.type == MetaDataInfo::Type::Dcc) {
		found->second.clear_mask = dcc_clear_mask;
		found->second.fill_value = fill_value;
		found->second.fill_size  = size;
		found->second.fill_known = true;
		// (Mode 4's predictions read it: KYTY_SPECULATE unset keeps nothing.)
		if (dcc_clear_mask != 0 && ::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4) m_dcc_filled.insert(address);
		return dcc_clear_mask != 0;
	}
	return false;
}

void TextureCache::NoteDccClear(uint64_t address, bool sticks) {
	std::scoped_lock lock {m_lock};
	if (sticks) m_dcc_sticky.insert(address);
	else m_dcc_sticky.erase(address);
}

bool TextureCache::DccClearSticks(uint64_t address) {
	static auto& predict = LiveSwitch::Find("spec_predict_dcc", ModeToggle::Default("spec_predict_dcc"));
	if (predict.load(std::memory_order_relaxed) == 0) return false;
	std::scoped_lock lock {m_lock};
	return m_dcc_sticky.contains(address);
}

// PrepareDccClear's no-op, read only: its record update changes nothing (the image's metadata the view's, the record
// there a DCC one: nothing inserted, retyped or moved), and its clear is never applied (levels != 1, range.size == 0:
// the image's own, the same at the commit while its serial is). FindTexture's checks before it as the caller's
// (registered, no depth_id, no rebind).
bool TextureCache::DccClearLeftPending(ImageId id, const ImageDesc& desc, uint64_t& serial, uint64_t& validity) {
	if (desc.info.metadata.kind != ImageMetadataKind::Dcc) return false;
	const ReadLock lock {m_lock}; // (mode 4: shared on a speculation's thread)
	const auto*    image = m_slot_images.try_get(id);
	if (image == nullptr || image->info.data.Empty() || !image->registered || image->depth_id ||
	    image->binding.needs_rebind || !(image->info.metadata == desc.info.metadata) ||
	    (m_lock.SharedMode() && image->refreshing)) // (mode 4, UploadWindow: the hole, as when unsure)
		return false;
	const auto found = m_surface_metas.find(desc.info.metadata.range.address);
	if (found == m_surface_metas.end() || found->second.type != MetaDataInfo::Type::Dcc) return false;
	serial   = image->serial; // (under the lock: the slot not reused before the serial is read)
	validity = image->validity.load(std::memory_order_relaxed);
	return image->info.resources.levels != 1 || desc.info.metadata.range.size == 0;
}

bool TextureCache::TouchMeta(uint64_t address, uint32_t slice, bool is_clear) {
	if (!MetaFilterMayHold(address)) return false;
	std::scoped_lock lock {m_lock};
	const auto       found = m_surface_metas.find(address);
	if (found == m_surface_metas.end() || found->second.type == MetaDataInfo::Type::PendingDcc ||
	    slice >= 32) {
		return false;
	}
	found->second.sample_depth_done &= ~(1u << slice); // (KYTY_SAMPLE_PENDING_HTILE_CLEAR: a new clear, or consumed)
	if (is_clear) {
		found->second.clear_mask |= 1u << slice;
		MoveMeta(address);
	} else {
		found->second.clear_mask &= ~(1u << slice);
	}
	return true;
}

void TextureCache::MapMemory(uint64_t address, uint64_t size) {
	if (!GuestRange {address, size}.Valid()) {
		EXIT("TextureCache: invalid map range\n");
	}
	std::scoped_lock lock {m_lock};
	// Memory mapped under a cached image replaces its contents without a CPU write through the
	// watched pages (the new pages may have been filled through another mapping).
	for (const auto id: FindImagesInRegion(address, size, false)) {
		auto owner = m_slot_images.try_get(id);
		if (owner == nullptr) {
			continue;
		}
		if (TryInvalidatePartial(*owner, address, size, TRACKER_PAGE_SIZE)) {
			continue;
		}
		LogFullDirty("map", *owner, address, size, PartialDirtyCandidate(*owner));
		owner->InvalidateCpuWrite(address, size);
		UntrackImage(id, "map");
	}
}

void TextureCache::UnmapMemory(uint64_t address, uint64_t size) {
	if (!GuestRange {address, size}.Valid()) {
		EXIT("TextureCache: invalid unmap range\n");
	}
	uint32_t       slow_deleted = 0, slow_partial = 0;
	uint64_t       slow_bytes   = 0, slow_largest = 0, slow_largest_address = 0;
	struct Count {
		uint32_t&                             deleted;
		std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
		~Count() {
			LiveCounters::Add(LiveCounters::TextureUnmaps);
			LiveCounters::Add(LiveCounters::TextureUnmapDeletes, deleted);
			LiveCounters::Add(LiveCounters::TextureUnmapUs,
			                  static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
			                                            std::chrono::steady_clock::now() - start)
			                                            .count()));
		}
	} count {slow_deleted};
	SlowLog::Scope slow([&](double ms) {
		std::printf("SLOW TextureUnmap %.1f ms unmap=0x%llx+0x%llx deleted=%u bytes=0x%llx largest=0x%llx@0x%llx "
		            "partial=%u\n",
		            ms, static_cast<unsigned long long>(address), static_cast<unsigned long long>(size), slow_deleted,
		            static_cast<unsigned long long>(slow_bytes), static_cast<unsigned long long>(slow_largest),
		            static_cast<unsigned long long>(slow_largest_address), slow_partial);
	}, SlowLog::HitchThreshold());
	std::scoped_lock lock {m_lock};
	TexturaFinal::Terminar(address, size, TexturaFinal::Causa::Desmapeado); // (textura-final: antes de las imagenes)
	// (KYTY_CUBE_SHADOW_FIX: a shadow pool's parked twin goes with its memory, not CubeTwinKeep flips later.)
	std::erase_if(m_parked, [&](const auto& item) {
		if (item.second.keep <= 1 || item.first < address || item.first >= address + size) return false;
		RetireImage(item.second.id);
		return true;
	});
	const auto       end = address + size;
	bool             erased_metadata = false;
	for (auto metadata = m_surface_metas.lower_bound(address);
	     metadata != m_surface_metas.end() && metadata->first < end;) {
		metadata        = m_surface_metas.erase(metadata);
		erased_metadata = true;
	}
	if (erased_metadata) {
		// Each word keeps the bits of the remaining keys (a subset of what it holds).
		std::array<uint64_t, 16> bits {};
		for (const auto& [key, info]: m_surface_metas) {
			const auto bit = MetaFilterBit(key);
			bits[bit >> 6u] |= uint64_t {1} << (bit & 63u);
		}
		for (size_t i = 0; i < bits.size(); ++i) m_meta_filter[i].store(bits[i], std::memory_order_release);
	}
	MoveMeta(address, address + size);
	auto images = FindImagesInRegion(address, size, false);
	for (const auto id: images) {
		auto owner = m_slot_images.try_get(id);
		if (owner == nullptr) {
			continue;
		}
		// A texture pool the game streams through keeps its other layers: the game unmaps one
		// layer's memory at a time. The unmapped span becomes dirty (read back as it is when
		// the image is next used) and stays unwatched until then; MapMemory marks it again
		// when memory returns there.
		if (address > owner->info.data.address || address + size < owner->info.data.End()) {
			if (TryInvalidatePartial(*owner, address, size, TRACKER_PAGE_SIZE)) {
				LiveCounters::Add(LiveCounters::PartialUnmaps);
				++slow_partial;
				continue;
			}
			LogFullDirty("unmap", *owner, address, size, PartialDirtyCandidate(*owner));
		}
		++slow_deleted;
		slow_bytes += owner->info.data.size;
		m_vcache_freed[VramCache::FreedUnmap] += owner->AccountedSize(); // (vram-cache)
		if (owner->info.data.size > slow_largest) {
			slow_largest         = owner->info.data.size;
			slow_largest_address = owner->info.data.address;
		}
		if (owner->IsGpuModified()) {
			owner->ClearGpuModified();
		}
		DeleteImage(id);
	}
}

void TextureCache::EraseRetired() {
	std::erase_if(m_retired, [&](const auto& retired) {
		if (!Spec::PacketsPassed(retired.second)) return false;
		// (A weave worker inside a draw may have found it by its id: kept until that draw ends. Weave::ImageRetiring.)
		if (Weave::Active() && Weave::HoldsSlot(Weave::Slot::Image, retired.first.index, retired.first.generation))
			return false;
		ImageSerials::Move(m_slot_images[retired.first].serial_slot);
		ForgetMetaSlot(m_slot_images[retired.first].serial_slot);
		m_slot_images.erase(retired.first);
		m_erase_epoch.fetch_add(1, std::memory_order_release);
		return true;
	});
}

// Per flip, whatever the memory use (the collector below runs only near the video memory budget, never on a 32 GB GPU):
// images no draw or dispatch used for RetireTime go, at most MaxRetirements a flip, as stale buffers do
// (BufferCache::RetireStaleBuffers). Kept, their page watchers took a fault at every write the game made when it gave
// that memory to other data (the third loop of the user's 1-1 route: partial dirty faults 17 -> 164 a frame, write
// faults 73 -> 232), and they held their video memory for good. One the game draws again is made again from its bytes.
// Passed over (to the back of the list): images whose bytes only the GPU has (no download here), depth images with a
// stencil association (deleting depth deletes it too), unregistered ones.
// Texture pools of the world the game is in stay where the budget is 12 GiB or more (the collector below takes them,
// oldest first, when it runs): one-level arrays of ChunkedUploadMax and up that shaders only sample. The game samples a
// pool through views from a few first layers to a last one that moves as it streams, and leaves one for minutes as the
// camera moves on: retired, the next view made it again whole from guest memory (2-2 and 5-2 tours: 1.3-2 GB, 150-460
// ms frames, 2-3 times a map), where the image kept serves it or gives its layers on the GPU (HoldLayers). A kept
// pool's watchers take a fault per MiB the game writes at most (partial dirty state). One last used before the game
// entered its world (SceneTags) goes as before: the memory of the worlds left comes back.
void TextureCache::RetireStaleImages(uint64_t tick) {
	constexpr size_t MaxRetirements = 16;
	if (const auto generation = SceneTags::Generation(); generation != m_scene_generation) {
		m_scene_generation = generation;
		m_scene_tick       = tick;
	}
	if (tick <= MinIdleTicks) return;
	const uint64_t below = std::min(m_tick_clock.Before(tick, RetireTime), tick - MinIdleTicks);
	if (below == 0) return;
	thread_local std::vector<ImageId> stale, kept;
	stale.clear();
	kept.clear();
	const bool keep_pools = !m_graphics.small_video_memory;
	m_lru_cache.ForEachItemBelow(below, [&](ImageId id) {
		const auto* owner = m_slot_images.try_get(id);
		if (owner == nullptr || !owner->registered) return false;
		// (Left at its age: the collector's.)
		if (keep_pools && owner->info.resources.levels == 1 && owner->info.resources.layers > 1 &&
		    owner->info.data.size >= ChunkedUploadMax && GuestTexture(*owner) &&
		    m_lru_cache.TickOf(owner->lru_id) >= m_scene_tick)
			return false;
		if (owner->depth_id || owner->IsGpuModified())
			kept.push_back(id);
		else
			stale.push_back(id);
		return stale.size() == MaxRetirements;
	});
	for (const auto id: kept) TouchImage(m_slot_images[id]);
	for (const auto id: stale) {
		m_vcache_freed[VramCache::FreedStale] += m_slot_images[id].AccountedSize(); // (vram-cache)
		DeleteImage(id);
		LiveCounters::Add(LiveCounters::GcImageDeletes);
	}
}

[[gnu::noinline]] void TextureCache::LogPcMemory(uint64_t tick) {
	if (tick % 60 != 30) return;
	const auto     use       = LocalPlatform::ProcessMemory();
	const auto     available = LocalPlatform::AvailablePhysicalMemory();
	const uint64_t step      = uint64_t {1} << 30u;
	const auto     moved     = [&](uint64_t now, uint64_t logged) { return now > logged + step || now + step < logged; };
	const bool     short_of_ram = available != 0 && available < (uint64_t {2} << 30u);
	if (!moved(use.working_set, m_logged_working_set) && !moved(use.private_bytes, m_logged_private) &&
	    short_of_ram == m_logged_short_of_ram)
		return;
	m_logged_working_set  = use.working_set;
	m_logged_private      = use.private_bytes;
	m_logged_short_of_ram = short_of_ram;
	std::printf("PC memory (flip %llu): emulator working set %llu MiB, private %llu MiB; the system has %llu MiB of %llu "
	            "MiB left\n",
	            static_cast<unsigned long long>(tick), static_cast<unsigned long long>(use.working_set >> 20u),
	            static_cast<unsigned long long>(use.private_bytes >> 20u), static_cast<unsigned long long>(available >> 20u),
	            static_cast<unsigned long long>(LocalPlatform::PhysicalMemory() >> 20u));
	if (const auto* fresh = FreshMemory::Get())
		std::printf("Fresh memory: %llu MiB of uploads were never-written bytes (zeros, not read); %llu MiB watched, %llu MiB "
		            "written at a first write, %llu MiB by other writes\n",
		            static_cast<unsigned long long>(fresh->zero_upload_bytes.load() >> 20u),
		            static_cast<unsigned long long>(fresh->watched_bytes.load() >> 20u),
		            static_cast<unsigned long long>(fresh->faults.load() >> 20u),
		            static_cast<unsigned long long>(fresh->marked.load() >> 20u));
	std::fflush(stdout);
}

void TextureCache::RunGarbageCollector() {
	EraseRetired();
	std::scoped_lock lock {m_lock};
	const uint64_t   tick = m_gc_tick++;
	m_tick_clock.Begin(tick);
	Parpadeos::Linea(tick); // (la linea [parpadeos], cada 600 flips si algo cambio)
	// Parked images not taken back since the flip before: the game left that use of the memory.
	std::erase_if(m_parked, [&](const auto& item) {
		if (item.second.tick + item.second.keep >= tick) return false;
		RetireImage(item.second.id);
		return true;
	});
	RetireStaleImages(tick);
	// (KYTY_BLOCK_CLASS_OVERLAP_REPLACE: past its first 32 lines, the replacements since the last, every 60 flips.)
	if (m_block_class_replaced != m_block_class_logged && tick >= m_block_class_tick + 60) {
		std::printf("Texture cache: %llu images of the other block class replaced since the last line (%llu in all)\n",
		            static_cast<unsigned long long>(m_block_class_replaced - m_block_class_logged),
		            static_cast<unsigned long long>(m_block_class_replaced));
		std::fflush(stdout);
		m_block_class_logged = m_block_class_replaced;
		m_block_class_tick   = tick;
	}
	if (TextureOffload::AnyEnabled()) OffloadScan(tick);
	if (m_graphics.CanReportMemoryUsage()) {
		m_total_used_memory = m_graphics.GetDeviceMemoryUsage();
	}
	if (m_graphics.CanReportMemoryUsage()) {
		// The budget Windows gives now, not the one at start-up: another program's video memory lowers it (a Discord
		// stream: 15.2 -> 13.9 GB on a 16 GB GPU), and past it Windows moves the game's memory out of video memory
		// (60 -> 20-30 fps). Its lowest of the last 30 s (KytyGcLiveBudgetValue), less GetTotalMemoryBudget's headroom
		// as at start-up. Below 12 GiB of budget it only lowers the start-up trigger (issue #276: an 8 GB RX 6650 XT's
		// budget went from 7378 to ~5570 MiB in the world; the collector, still at 6455, let the use stay up to 1.2 GiB
		// over it once frame generation took its share, and frames waited on the memory Windows had moved out).
		static uint64_t logged  = 0;
		const uint64_t  live    = KytyGcLiveBudgetValue(m_graphics);
		const uint64_t  trigger = m_graphics.small_video_memory ? std::min(live, m_start_trigger_gc_memory) : live;
		if ((trigger > logged ? trigger - logged : logged - trigger) >= (uint64_t {256} << 20u)) {
			logged = trigger;
			std::printf("Texture collector: collects above %llu MiB (the video memory budget now, less its headroom)\n",
			            static_cast<unsigned long long>(trigger >> 20u));
		}
		m_trigger_gc_memory = trigger;
	}
	// A log line on where the GPU's memory goes when its use moved (checked every 60 flips): on a GPU short of video
	// memory by 256 MiB of video memory, on others by 1 GiB of video or GPU system memory (issue #14: an RX 9070 XT held
	// 16 GB of the game's GPU memory in system memory with video memory to spare, and nothing in its log said when).
	if (uint64_t video = 0, budget = 0, shared = 0; tick % 60 == 0 && m_graphics.QueryLocalVideoMemory(&video, &budget) &&
	                                                LocalPlatform::QuerySharedGpuMemory(&shared)) {
		const bool     short_of_video = m_graphics.small_video_memory;
		const uint64_t step           = short_of_video ? uint64_t {256} << 20u : uint64_t {1} << 30u;
		const auto moved = [&](uint64_t now, uint64_t logged) { return now > logged + step || now + step < logged; };
		if (moved(video, m_logged_video_memory) || (!short_of_video && moved(shared, m_logged_shared_memory))) {
			m_logged_video_memory  = video;
			m_logged_shared_memory = shared;
			char label[32];
			std::snprintf(label, sizeof(label), "flip %llu", static_cast<unsigned long long>(tick));
			m_graphics.LogVideoMemory(label);
		}
	}
	// And one on the PC's memory when the emulator's working set or private bytes moved by 1 GiB, or the memory the
	// system has left went under 2 GiB or back (checked every 60 flips; issue #47: "the emulator uses all 32 GB of my
	// RAM", with spiky frame times, and nothing in its log said how much it held).
	LogPcMemory(tick);
	// Over the budget: the images no draw or dispatch used for StaleTime, least recently used first, at most
	// MaxDeletions a flip. What the game stops drawing it stops binding: 1-1 standing, 3.2 GiB of images were used in
	// the last 2 flips, 3.0 GiB not for 160 and more, 0.05 GiB in between; turning the camera, images behind it come
	// back after a few seconds (160 flips: 5-7 MB of uploads a frame instead of 0.2-1.7, 1% low 47 -> 27 fps).
	constexpr size_t MaxDeletions = 40;
	const uint64_t   stale_tick   = m_tick_clock.Before(tick, StaleTime);
	// For StaleTime after the GPU could not make an image (InsertImage), images unused for FailedRetryTicks go too:
	// the superseded ones whose memory it needs (issue #49: a 16 GB GPU full of texture-pool images).
	const bool     failing = m_failed_tick != 0 && m_failed_tick > stale_tick;
	const uint64_t below   = failing ? tick - std::min(tick, FailedRetryTicks)
	                                 : std::min(stale_tick, tick - std::min(tick, MinIdleTicks));
	// Less the room game buffers in use that got system memory need back (BufferCache::MoveSpilledBufferBack).
	const uint64_t collect_above = m_trigger_gc_memory - std::min(m_trigger_gc_memory, m_buffer_cache.SpilledRoom());
	// (vram-total) Pasado el tope del juego (con el total de la tarjeta encendido), primero la memoria muerta: imagenes del
	// pool de reutilizacion que llevan 2 s o mas sin volver a usarse (las de cada fotograma vuelven antes). No se ve nada.
	// Sin tirones: como mucho 64 MiB y 16 imagenes por fotograma (a 60 fps, ~3,8 GB/s: de sobra).
	if (m_total_used_memory >= collect_above && m_graphics.GetTotalCapLimit() != 0) {
		const uint64_t want  = std::min<uint64_t>(VramTotal::PoolTrimMb(m_total_used_memory >> 20u, collect_above >> 20u), 64) << 20u;
		const uint64_t freed = m_graphics.TrimIdleImagePool(want, 2000, 16);
		if (freed != 0) {
			m_vram_total_pool_freed += freed;
			m_vcache_freed[VramCache::FreedPool] += freed; // (vram-cache)
			m_total_used_memory -= std::min(m_total_used_memory, freed);
		}
	}
	// (vram-total) Y los huecos del pool de texturas comprimidas: sus bloques medio vacios se vacian del todo (CompactTexturePool).
	if (m_total_used_memory >= collect_above && m_graphics.GetTotalCapLimit() != 0) CompactTexturePool(tick);
	TexPoolAutoPass(tick, collect_above); // (texpool-auto)
	VramTotalLine(collect_above);
	if (VramCache::Enabled()) VramCacheLine(tick); // (vram-cache: cada 10 s, solo mira)
	if (VramRecorte::Enabled()) VramRecortePass(); // (vram-recorte: bajar recortes, repartido; linea cada 10 s)
	// (vram-prop) Proporcional: mas exceso sobre el tope, antes salen las lejanas y mas por fotograma; las cercanas
	// (ultimos VramProp::NearTicks) nunca, tampoco con `failing`. Mundo-retiro y linea [vram-prop] en VramPropPass.
	const bool     prop      = VramProp::Enabled();
	uint64_t       max_del   = MaxDeletions;
	uint64_t       use_below = below;
	if (prop) {
		VramPropPass(tick, collect_above);
		const auto plan = VramProp::Proportional(tick, below, m_total_used_memory, collect_above);
		if (plan.below != 0) {
			if (below > plan.below) m_vram_prop.near_skipped += 1;
			use_below = plan.below;
			max_del   = plan.deletions;
		} else {
			use_below = std::min(below, tick > VramProp::NearTicks ? tick - VramProp::NearTicks : 0);
		}
	}
	if (m_total_used_memory < collect_above || use_below == 0) {
		return;
	}
	// An image the collector keeps (a depth image with its stencil association; one the GPU wrote, tiled: no download
	// for its data) is passed over, not counted: never used again, kept images stay at the front of the list, and the
	// first images from the front were only those (until 10-09 no image was collected on any GPU). Deleting depth
	// deletes its stencil association too, so the traversal ends first.
	// In that while, images the GPU wrote, tiled, go too, their bytes downloaded to guest memory first (TryDownloadImage,
	// which takes no image larger than its buffer): a switch of the graphics mode leaves the old mode's targets bound by
	// nothing, and kept they left no room for the new mode's (issue #53: a 16 GB RX 7800 XT switching to the cinematic
	// mode, its images unable to go to system memory).
	// (vram-vaiven) Con el tope total encendido. Critico (como antes, sin plazos): al proceso le quedan menos de 256 MiB
	// de su presupuesto de video, o la GPU no pudo crear una imagen hace poco.
	const bool vaiven = prop && GraphicContext::TotalCapBytes() != 0;
	m_vaiven_critical = vaiven && (failing || m_graphics.GetVideoMemoryRoom() < (uint64_t {256} << 20u));
	const auto walk_start = std::chrono::steady_clock::now();
	const uint64_t       download_max = m_buffer_cache.GetUtilityBuffer(MemoryUsage::Download).Size() / 2;
	std::vector<ImageId> candidates;
	candidates.reserve(max_del);
	const auto takeable = [&](ImageId id) {
		const auto* owner = m_slot_images.try_get(id);
		if (owner == nullptr || !owner->registered || owner->depth_id ||
		    (owner->IsGpuModified() && owner->info.IsTiled() && SafeToDownload(*owner) &&
		     !(failing && owner->info.data.size <= download_max))) {
			return false;
		}
		if (prop && !VramProp::MayTake(tick, m_lru_cache.TickOf(owner->lru_id), use_below)) return false;
		// (textura-final) Con rangos finales, la RAM ya no tiene sus bytes: no se rehace desde ella (la lista de lejanas es de
		// hasta 5 s antes; el LRU ya la ve usada).
		if (TexturaFinal::Tiene(owner->info.data.address, owner->info.data.size)) return false;
		// (vram-vaiven) Una que ya volvio tras expulsarla no sale hasta llevar el doble de su hueco sin usarse (salvo critico).
		return !vaiven || m_vaiven.Allows(VramVaiven::Key(owner->info.data.address, owner->info.data.size),
		                                  m_lru_cache.TickOf(owner->lru_id), tick, m_vaiven_critical);
	};
	// (vram-total) Con el tope total encendido, primero las lejanas de bloques de VMA donde todo es lejano: al salir todas,
	// el bloque se vacia y vuelve al driver; sueltas por el LRU solo dejaban huecos que el driver sigue contando (log
	// 20261221-004450-059: 1488 lejanas fuera y el juego quieto en 11,2-11,4 GB). Las mismas reglas que el LRU (nunca
	// cercanas). La lista se rehace cada 5 s mientras se pasa del tope (o al vaciarse, cada 1 s).
	if (m_graphics.GetTotalCapLimit() != 0) {
		if (tick >= m_vram_block_scan_tick + 300 || (m_vram_block_far.empty() && tick >= m_vram_block_scan_tick + 60))
			ScanFarBlocks(tick, use_below);
		while (!m_vram_block_far.empty() && candidates.size() < max_del) {
			const auto id = m_vram_block_far.back();
			m_vram_block_far.pop_back();
			if (takeable(id)) candidates.push_back(id);
		}
	}
	if (candidates.size() < max_del)
		m_lru_cache.ForEachItemBelow(use_below, [&](ImageId id) {
			if (!takeable(id) || std::find(candidates.begin(), candidates.end(), id) != candidates.end()) return false;
			candidates.push_back(id);
			return candidates.size() == max_del;
		});
	for (const auto id: candidates) {
		auto owner = m_slot_images.try_get(id);
		if (m_total_used_memory < collect_above) {
			break;
		}
		if (owner == nullptr || !owner->registered) {
			continue;
		}
		if (owner->IsGpuModified()) {
			if (SafeToDownload(*owner) && !TryDownloadImage(id)) {
				continue;
			}
			owner->ClearGpuModified();
		}
		if (SlowLog::Threshold() > 0.0 && owner->info.data.size >= PartialDirtyMinSize) {
			std::printf("[tsc %llu] GC-DELETE addr=0x%llx size=0x%llx used=%llu\n",
			            static_cast<unsigned long long>(__rdtsc()),
			            static_cast<unsigned long long>(owner->info.data.address),
			            static_cast<unsigned long long>(owner->info.data.size),
			            static_cast<unsigned long long>(m_total_used_memory));
			std::fflush(stdout);
		}
		if (vaiven)
			m_vaiven.NoteExpelled(VramVaiven::Key(owner->info.data.address, owner->info.data.size), owner->AccountedSize(),
			                      m_lru_cache.TickOf(owner->lru_id));
		m_vcache_freed[VramCache::FreedFar] += owner->AccountedSize(); // (vram-cache)
		DeleteImage(id);
		LiveCounters::Add(LiveCounters::GcImageDeletes);
		if (prop) m_vram_prop.taken_far++;
	}
	m_vaiven_walk_ms = std::max(m_vaiven_walk_ms, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - walk_start).count());
}

// (vram-prop) Mundo-retiro y linea [vram-prop] cada 10 s. Hilo de la GPU, bajo m_lock (RunGarbageCollector). Tras un
// cambio de mundo (CullNativoReiniciarMundo o SceneTags) y VramProp::WorldGraceTicks, salen hasta WorldPerFlip imagenes
// por fotograma sin uso desde el cambio, aunque no se pase del tope: limpias o del juego (no las que solo tiene la GPU,
// ni profundidad con estencil: como RetireStaleImages). Todo por DeleteImage: el borrado espera a las parcelas en vuelo.
void TextureCache::VramPropPass(uint64_t tick, uint64_t above) {
	const uint32_t world = VramProp::WorldCounter().load(std::memory_order_acquire) + static_cast<uint32_t>(m_scene_generation);
	if (world != m_vram_prop_world) {
		m_vram_prop_world      = world;
		m_vram_prop_world_tick = tick;
	}
	if (m_vram_prop_world_tick != 0 && tick >= m_vram_prop_world_tick + VramProp::WorldGraceTicks) {
		thread_local std::vector<ImageId> old;
		old.clear();
		const uint64_t limit = m_vram_prop_world_tick;
		m_lru_cache.ForEachItemBelow(limit, [&](ImageId id) {
			const auto* owner = m_slot_images.try_get(id);
			if (owner == nullptr || !owner->registered || owner->depth_id || owner->IsGpuModified()) return false;
			if (!VramProp::MayTake(tick, m_lru_cache.TickOf(owner->lru_id), limit)) return false;
			old.push_back(id);
			return old.size() == VramProp::WorldPerFlip;
		});
		for (const auto id: old) {
			if (const auto* owner = m_slot_images.try_get(id); owner != nullptr && GraphicContext::TotalCapBytes() != 0)
				m_vaiven.NoteExpelled(VramVaiven::Key(owner->info.data.address, owner->info.data.size), owner->AccountedSize(),
				                      m_lru_cache.TickOf(owner->lru_id)); // (vram-vaiven: si vuelve, aprende)
			if (const auto* owner = m_slot_images.try_get(id); owner != nullptr)
				m_vcache_freed[VramCache::FreedWorld] += owner->AccountedSize(); // (vram-cache)
			DeleteImage(id);
			LiveCounters::Add(LiveCounters::GcImageDeletes);
			m_vram_prop.taken_world++;
		}
		if (old.empty()) m_vram_prop_world_tick = 0; // nada mas del mundo anterior
	}
	const auto now = std::chrono::steady_clock::now();
	if (now - m_vram_prop_logged >= std::chrono::seconds(10)) {
		m_vram_prop_logged = now;
		std::printf("[vram-prop] uso %llu MiB, tope %llu MiB; expulsadas: lejanas %llu (calidad bajada), mundo anterior %llu; "
		            "cercanas intactas (el fork las habria tocado %llu veces, 0 retiradas)\n",
		            static_cast<unsigned long long>(m_total_used_memory >> 20u), static_cast<unsigned long long>(above >> 20u),
		            static_cast<unsigned long long>(m_vram_prop.taken_far),
		            static_cast<unsigned long long>(m_vram_prop.taken_world),
		            static_cast<unsigned long long>(m_vram_prop.near_skipped));
		std::fflush(stdout);
	}
}

// (vram-cache) Linea [vram-cache] cada 10 s (local/vram-cache.h): toda la cache de texturas por clase (comprimidas, sin
// comprimir, arrays del juego, render targets, profundidad, storage, escritas por la GPU), por edad, lo retenido por el
// plazo del vaiven, y los mips que el juego no tiene (niveles por debajo del BASE_LEVEL de las vistas de cada textura que
// solo se muestrea: lo que la VRAM no baja cuando el streamer del juego suelta mips). Solo lee. Hilo de la GPU, bajo m_lock.
void TextureCache::VramCacheLine(uint64_t tick) {
	const auto now = std::chrono::steady_clock::now();
	if (now - m_vcache_logged < std::chrono::seconds(10)) return;
	m_vcache_logged  = now;
	const auto start = now;
	VramCache::Totals totals;
	m_slot_images.ForEach([&](ImageId /*id*/, const Image& image) {
		if (image.backing.image == nullptr) return;
		VramCache::ImageFacts f;
		if (image.backing.allocation != nullptr) {
			VmaAllocationInfo info {};
			vmaGetAllocationInfo(m_graphics.allocator, image.backing.allocation, &info);
			f.bytes = info.size;
		} else {
			f.bytes = image.AccountedSize();
		}
		const auto& info = image.info;
		f.guest_size     = info.data.size;
		f.registered     = image.registered;
		f.texture        = image.usage.texture;
		f.render_target  = image.usage.render_target || image.usage.video_out;
		f.depth          = image.usage.depth_target || info.IsDepth();
		f.storage        = image.usage.storage;
		f.gpu_modified   = image.IsGpuModified();
		f.block          = info.IsBlock();
		f.array_pool     = info.resources.levels == 1 && info.resources.layers > 1 && info.data.size >= ChunkedUploadMax &&
		               GuestTexture(image);
		f.alias          = image.guest_alias;
		f.last_use       = m_lru_cache.TickOf(image.lru_id);
		f.vaiven_held    = m_vaiven.Holds(VramVaiven::Key(info.data.address, info.data.size), f.last_use, tick);
		f.levels         = std::min<uint32_t>(info.resources.levels, static_cast<uint32_t>(info.mip_layout.size()));
		for (uint32_t l = 0; l < f.levels; ++l) f.level_bytes[l] = info.mip_layout[l].size;
		for (const auto& view: image.views) {
			if (view.view == nullptr) continue;
			f.min_base = std::min(f.min_base, view.info.base_level);
			f.max_base = f.max_base == UINT32_MAX ? view.info.base_level : std::max(f.max_base, view.info.base_level);
		}
		// (vram-recorte: a trimmed image holds levels [recorte, levels): what is left over is above them)
		if (const uint32_t t = image.recorte; t != 0 && t < f.levels) {
			f.guest_size -= std::min(f.guest_size, image.recorte_bytes);
			f.levels -= t;
			for (uint32_t l = 0; l < f.levels; ++l) f.level_bytes[l] = info.mip_layout[l + t].size;
			for (uint32_t l = f.levels; l < f.level_bytes.size(); ++l) f.level_bytes[l] = 0;
			if (f.min_base != UINT32_MAX) f.min_base = f.min_base > t ? f.min_base - t : 0;
			if (f.max_base != UINT32_MAX) f.max_base = f.max_base > t ? f.max_base - t : 0;
		}
		VramCache::Add(totals, f, tick);
	});
	char line[1024];
	if (VramCache::Format(line, sizeof(line), totals, m_vcache_freed) > 0)
		std::printf("%s | recorrido %.2f ms\n", line,
		            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
	std::fflush(stdout);
}

// (vram-recorte, local/vram-recorte.h) El reloj de las reglas (ms desde el arranque; nunca 0).
uint64_t TextureCache::RecorteNowMs() {
	static const auto start = std::chrono::steady_clock::now();
	return 1 + static_cast<uint64_t>(
	               std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
}

// (vram-recorte) El nivel desde el que se crea la imagen de una vista de muestreo (0: entera). Solo una textura 2D de una
// capa y varios niveles, de una muestra, sin profundidad, metadatos ni estencil, de la que la memoria del juego tiene todo
// (sin bufer de la GPU encima, sin textura-final, sin offload), no un alias ni una direccion que otro uso pidio entera.
uint32_t TextureCache::RecorteAlCrear(const ImageDesc& desc) {
	const auto& info = desc.info;
	if (desc.type != BindingType::Texture || m_alias_insert || desc.view_info.base_level == 0 || info.data.Empty() ||
	    (info.type != Prospero::ImageType::kColor2D && info.type != Prospero::ImageType::kColor2DArray) ||
	    info.resources.layers != 1 || info.resources.levels < 2 || info.resources.levels > info.mip_layout.size() ||
	    info.resources.levels > VramRecorte::MaxLevels || info.IsVolume() || info.samples != 1 || info.IsDepth() ||
	    info.HasMetadata() || info.HasStencil() || info.tile_mode == Prospero::TileMode::kDepth ||
	    info.pixel_format == vk::Format::eUndefined ||
	    (desc.view_info.type != vk::ImageViewType::e2D && desc.view_info.type != vk::ImageViewType::e2DArray))
		return 0;
	if (m_recorte.Refused(info.data.address) || TexturaFinal::Tiene(info.data.address, info.data.size) ||
	    (TextureOffload::AnyEnabled() && TextureOffload::Overlaps(info.data.address, info.data.size)) ||
	    m_buffer_cache.HasGpuDirtyBytes(info.data.address, info.data.size))
		return 0;
	std::array<uint64_t, VramRecorte::MaxLevels> offsets {}, sizes {};
	for (uint32_t level = 0; level < info.resources.levels; ++level) {
		offsets[level] = info.mip_layout[level].offset;
		sizes[level]   = info.mip_layout[level].size;
	}
	const auto now = RecorteNowMs();
	return VramRecorte::TrimForCreate(info.resources.levels, desc.view_info.base_level,
	                                  m_recorte.Find(info.data.address, info.data.size), now, offsets.data(), sizes.data(),
	                                  info.data.size);
}

// (vram-recorte) Cada 10 s: las imagenes de muestreo cuyas vistas no bajaron de un nivel m por encima de su recorte en las
// dos ventanas de 10 s se apuntan para soltarse (se rehacen con recorte m en su proxima vista); se sueltan repartidas, como
// mucho DownBytesPerFrame de niveles que volver a subir por fotograma. Y la linea [vram-recorte]. Bajo m_lock.
void TextureCache::VramRecortePass() {
	const uint64_t now   = RecorteNowMs();
	const auto     start = std::chrono::steady_clock::now();
	// Las apuntadas, poco a poco (cada una con su serial: si ya no es la misma imagen, nada).
	uint64_t budget = 0;
	while (m_recorte.pending_at < m_recorte.pending_n &&
	       budget + m_recorte.pending_bytes[m_recorte.pending_at] <= VramRecorte::DownBytesPerFrame) {
		const uint64_t again  = m_recorte.pending_bytes[m_recorte.pending_at];
		const uint64_t packed = m_recorte.pending[m_recorte.pending_at++];
		const ImageId  id {static_cast<uint32_t>(packed), static_cast<uint32_t>(packed >> 32u)};
		auto*          image = m_slot_images.try_get(id);
		if (image == nullptr || !image->registered || !GuestTexture(*image) || image->guest_alias || image->IsBufferModified() ||
		    image->IsStencilModified() || image->binding.is_bound || image->binding.is_target || image->binding.needs_rebind ||
		    TexturaFinal::Tiene(image->info.data.address, image->info.data.size) ||
		    (TextureOffload::AnyEnabled() && TextureOffload::Overlaps(image->info.data.address, image->info.data.size)))
			continue;
		budget += again;
		m_recorte.stats.down++;
		m_recorte.stats.w_down++;
		FreeImage(id, "vram-recorte-baja");
	}
	if (m_recorte.window_ms == 0) m_recorte.window_ms = now;
	if (now - m_recorte.window_ms < VramRecorte::WindowMs) return;
	m_recorte.window_ms = now;
	// La ventana: las que bajan (de lo que quedara apuntado de la anterior, nada: se vuelve a mirar) y el cambio de ventana.
	m_recorte.pending_n = m_recorte.pending_at = 0;
	uint64_t live = 0, saved = 0, live_bytes = 0;
	m_slot_images.ForEach([&](ImageId id, Image& image) {
		const uint8_t cur  = image.recorte_min_cur.exchange(VramRecorte::NoView, std::memory_order_relaxed);
		const uint8_t prev = image.recorte_min_prev.exchange(cur, std::memory_order_relaxed);
		if (image.backing.image == nullptr || !image.registered) return;
		if (image.recorte != 0) {
			live++;
			saved += image.recorte_bytes;
			live_bytes += image.AccountedSize();
		}
		const auto& info = image.info;
		if (m_recorte.pending_n >= m_recorte.pending.size() || !GuestTexture(image) || image.guest_alias ||
		    image.IsBufferModified() || image.IsGpuModified() || info.resources.layers != 1 || info.resources.levels < 2 ||
		    info.resources.levels > VramRecorte::MaxLevels || info.resources.levels > info.mip_layout.size() ||
		    info.IsVolume() || (info.type != Prospero::ImageType::kColor2D && info.type != Prospero::ImageType::kColor2DArray) ||
		    info.tile_mode == Prospero::TileMode::kDepth || m_recorte.Refused(info.data.address))
			return;
		std::array<uint64_t, VramRecorte::MaxLevels> offsets {}, sizes {};
		for (uint32_t level = 0; level < info.resources.levels; ++level) {
			offsets[level] = info.mip_layout[level].offset;
			sizes[level]   = info.mip_layout[level].size;
		}
		// (Edad: la de su creacion recortada; una entera creada antes de encender esto cuenta desde su primer uso visto.)
		if (image.recorte_ms == 0) image.recorte_ms = now;
		const uint32_t to = VramRecorte::DownTo(image.recorte, cur, prev, now - image.recorte_ms, now,
		                                        m_recorte.Find(info.data.address, info.data.size), info.resources.levels,
		                                        offsets.data(), sizes.data(), info.data.size);
		if (to == 0) return;
		// (Su suelo: la vista que la rehaga empieza en `to` o mas arriba.)
		m_recorte.NoteDown(info.data.address, info.data.size, to, now);
		m_recorte.pending_bytes[m_recorte.pending_n] = static_cast<uint32_t>(
		    info.data.size - VramRecorte::DroppedBytes(offsets.data(), sizes.data(), info.resources.levels, to, info.data.size));
		m_recorte.pending[m_recorte.pending_n++] = (uint64_t {id.generation} << 32u) | id.index;
	});
	m_recorte.Prune(now);
	char line[768];
	m_recorte.stats.errors = VramRecorte::g_errors.load(std::memory_order_relaxed);
	if (VramRecorte::Format(line, sizeof(line), m_recorte.stats, live, saved, live_bytes, m_recorte.pending_n) > 0) {
		std::printf("%s | recorrido %.2f ms\n", line,
		            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
		std::fflush(stdout);
	}
	m_recorte.stats.w_up = m_recorte.stats.w_down = m_recorte.stats.w_created = m_recorte.stats.w_conflicts = 0;
	m_recorte.stats.w_max_up_ms = 0;
}

// (vram-total) Las imagenes lejanas (las mismas reglas que el colector: registradas, sin estencil asociado, no solo de la
// GPU, sin uso desde use_below y nunca de los ultimos VramProp::NearTicks) agrupadas por bloque de VMA (VkDeviceMemory):
// las de los bloques donde no hay nada mas de la cache de texturas (nada cercano, nada retirado ni aparcado) van a
// m_vram_block_far, los bloques con mas bytes lejanos al final (se sacan primero). Hilo de la GPU, bajo m_lock.
void TextureCache::ScanFarBlocks(uint64_t tick, uint64_t use_below) {
	const auto start       = std::chrono::steady_clock::now();
	m_vram_block_scan_tick = tick;
	struct Block {
		uint64_t             far_bytes = 0;
		bool                 blocked   = false;
		std::vector<ImageId> ids;
	};
	std::unordered_map<VkDeviceMemory, Block> blocks;
	uint64_t near_bytes = 0, far_bytes = 0;
	m_slot_images.ForEach([&](ImageId id, const Image& image) {
		if (image.backing.allocation == nullptr) return;
		VmaAllocationInfo info {};
		vmaGetAllocationInfo(m_graphics.allocator, image.backing.allocation, &info);
		auto&      block = blocks[info.deviceMemory];
		const bool lejana = image.registered && !image.depth_id &&
		                    !(image.IsGpuModified() && image.info.IsTiled() && SafeToDownload(image)) &&
		                    VramProp::MayTake(tick, m_lru_cache.TickOf(image.lru_id), use_below) &&
		                    (m_vaiven_critical || !m_vaiven.Holds(VramVaiven::Key(image.info.data.address, image.info.data.size),
		                                                          m_lru_cache.TickOf(image.lru_id), tick)); // (vram-vaiven)
		if (lejana) {
			block.far_bytes += info.size;
			block.ids.push_back(id);
			far_bytes += info.size;
		} else {
			block.blocked = true;
			near_bytes += info.size;
		}
	});
	std::vector<std::pair<uint64_t, std::vector<ImageId>*>> order;
	for (auto& [memory, block]: blocks)
		if (!block.blocked && block.far_bytes != 0) order.emplace_back(block.far_bytes, &block.ids);
	std::sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
	m_vram_block_far.clear();
	m_vram_block_far_blocks = static_cast<uint32_t>(order.size());
	m_vram_block_far_bytes  = 0;
	for (const auto& [bytes, ids]: order) {
		m_vram_block_far.insert(m_vram_block_far.end(), ids->begin(), ids->end());
		m_vram_block_far_bytes += bytes;
	}
	m_vram_tex_near_bytes = near_bytes;
	m_vram_tex_far_bytes  = far_bytes;
	const double ms       = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
	m_vram_block_scan_ms  = std::max(m_vram_block_scan_ms, ms);
}

// (vram-total) Compactacion del pool de texturas comprimidas (vma.cpp g_texture_pool). Log 20261221-014852-678 (4K, 16 GB):
// VMA 10,8 GB en 140 bloques, 2,2-4,3 GB de ellos huecos, las texturas todas cercanas y nada lejano que soltar: el driver
// cuenta bloques enteros y un bloque solo vuelve cuando se vacia. Con el juego por encima de su tope y 128 MiB o mas de
// huecos en el pool, cada 1 s se buscan los bloques de 64 MiB donde vive la mitad o menos y todo es de la cache y limpio
// (registrada, no escrita por la GPU, sin estencil asociado, sin subida a medias); sus texturas salen por DeleteImage como
// las del colector (espera a lo que la GPU y el weave tengan en vuelo) y se vuelven a crear de los bytes del juego en su
// siguiente uso, en los bloques llenos (VMA prueba antes los mas llenos): la misma calidad (no se baja nada, no es un
// recorte), el bloque se vacia y VMA lo devuelve. Como mucho 8 MiB y 32 texturas por fotograma (lo que se vuelve a subir),
// y 256 MiB por busqueda. Hilo de la GPU, bajo m_lock.
void TextureCache::CompactTexturePool(uint64_t tick) {
	uint64_t pool_block = 0, pool_live = 0;
	uint32_t pool_blocks = 0;
	m_graphics.TexturePoolStats(&pool_block, &pool_live, &pool_blocks);
	if (pool_block < pool_live + (uint64_t {128} << 20u)) {
		m_compact_list.clear();
		return;
	}
	const auto movable = [&](const Image& image) {
		return image.registered && !image.depth_id && !image.IsGpuModified() && !image.refreshing &&
		       !TexturaFinal::Tiene(image.info.data.address, image.info.data.size); // (textura-final)
	};
	if (m_compact_list.empty() && tick >= m_compact_scan_tick + 60) {
		m_compact_scan_tick = tick;
		// (Sin fruto: si tras tres busquedas con texturas rehechas el pool no tiene menos bloques, lo rehecho volvio a los
		// mismos bloques: 30 s de pausa, para no subir texturas de mas.)
		if (m_compact_images != m_compact_images_at_scan && pool_blocks >= m_compact_blocks_at_scan) m_compact_fruitless++;
		else m_compact_fruitless = 0;
		m_compact_images_at_scan = m_compact_images;
		m_compact_blocks_at_scan = pool_blocks;
		if (m_compact_fruitless >= 3) {
			m_compact_fruitless = 0;
			m_compact_pauses++;
			m_compact_scan_tick = tick + 1800;
			return;
		}
		struct Block {
			uint64_t             live = 0, size = 0;
			bool                 pinned = false;
			std::vector<ImageId> ids;
		};
		std::unordered_map<VkDeviceMemory, Block> blocks;
		m_slot_images.ForEach([&](ImageId id, const Image& image) {
			VkDeviceMemory memory = VK_NULL_HANDLE;
			uint64_t       size = 0, block_size = 0;
			if (!m_graphics.TexturePoolBlockOf(image.backing.allocation, &memory, &size, &block_size)) return;
			auto& block = blocks[memory];
			block.live += size;
			block.size = block_size;
			if (movable(image)) block.ids.push_back(id);
			else block.pinned = true;
		});
		std::vector<Block*> order;
		for (auto& [memory, block]: blocks)
			if (!block.pinned && block.size != 0 && block.live * 2 <= block.size) order.push_back(&block);
		std::sort(order.begin(), order.end(), [](const Block* a, const Block* b) { return a->live < b->live; });
		uint64_t planned = 0;
		size_t   count   = 0;
		for (const auto* block: order) {
			if (planned + block->live > (uint64_t {256} << 20u)) break;
			planned += block->live;
			count++;
		}
		// (La lista se gasta por el final: los bloques con menos vivo, al final.)
		for (size_t i = count; i-- > 0;) m_compact_list.insert(m_compact_list.end(), order[i]->ids.begin(), order[i]->ids.end());
		m_compact_blocks_planned += count;
	}
	uint64_t moved  = 0;
	uint32_t images = 0;
	while (!m_compact_list.empty() && moved < (uint64_t {8} << 20u) && images < 32) {
		const auto id = m_compact_list.back();
		m_compact_list.pop_back();
		const auto*    owner  = m_slot_images.try_get(id);
		VkDeviceMemory memory = VK_NULL_HANDLE;
		uint64_t       size = 0, block_size = 0;
		if (owner == nullptr || !movable(*owner) ||
		    !m_graphics.TexturePoolBlockOf(owner->backing.allocation, &memory, &size, &block_size))
			continue;
		DeleteImage(id);
		LiveCounters::Add(LiveCounters::GcImageDeletes);
		moved += size;
		images++;
	}
	m_compact_bytes += moved;
	m_compact_images += images;
}

// (texpool-auto) El pool de streaming de texturas del propio juego en marcha (local/texpool-auto.h): cada 2 s baja si el
// juego se pasa de su tope (cada 10 s sube si sobra), escribiendo el valor del convar que el streamer lee en cada pasada.
// Solo con KYTY_DS_TEXPOOL_AUTO=1 (el lanzador, en Demon's Souls) y si el convar esta donde dice Ghidra (su valor por
// defecto 8192 y el puntero de su valor): en otro juego no escribe nada. Hilo de la GPU, bajo m_lock.
void TextureCache::TexPoolAutoPass(uint64_t tick, uint64_t above) {
	namespace Mem = Libs::LibKernel::Memory;
	if (m_texpool_state == 0) {
		const char* on = std::getenv("KYTY_DS_TEXPOOL_AUTO");
		if (on == nullptr || std::strcmp(on, "1") != 0 || m_graphics.GetTotalCapLimit() == 0) {
			m_texpool_state = 2;
			return;
		}
		m_texpool_state = 1;
		const char* height = std::getenv("KYTY_OUTPUT_HEIGHT");
		const char* start  = std::getenv("KYTY_DS_TEXTURE_POOL_MB");
		m_texpool_floor    = TexPoolAuto::FloorMb(height != nullptr ? std::strtoull(height, nullptr, 10) : 1080);
		m_texpool_top      = start != nullptr && std::strtoll(start, nullptr, 10) > 0 ? std::strtoll(start, nullptr, 10) : TexPoolAuto::FactoryMb;
	}
	if (m_texpool_state != 1 || tick < m_texpool_tick + 120) return;
	m_texpool_tick = tick;
	// (El convar donde dice Ghidra: puntero a su valor y valor por defecto 8192. Si no, nada; se mira en cada paso.)
	// Lectura con copia protegida de la direccion del juego, como demonsSoulsRenderSize.cpp (NativeGuardedRead): el eboot
	// no es memoria del "backing" del emulador. La primera version leia con TryReadBacking, que en el .data del eboot
	// devuelve false: log 20261221-093239-088, las 51 lineas [texpool] en 0 MiB y 0 cambios.
	const auto read = [](uint64_t address, void* out, uint64_t size) {
		return Mem::NativeGuardedRead(out, reinterpret_cast<const void*>(address), size);
	};
	uint64_t value_ptr = 0, manager = 0;
	int32_t  value = 0, factory = 0;
	const char* fail = nullptr;
	if (!read(TexPoolAuto::EbootBase + TexPoolAuto::PointerOffset, &value_ptr, 8)) fail = "no se lee el puntero del convar";
	else if (value_ptr != TexPoolAuto::EbootBase + TexPoolAuto::ValueOffset) fail = "el puntero del convar no apunta a su valor";
	else if (!read(TexPoolAuto::EbootBase + TexPoolAuto::DefaultOffset, &factory, 4) || factory != TexPoolAuto::FactoryMb)
		fail = "el valor por defecto no es 8192";
	else if (!read(value_ptr, &value, 4) || value <= 0) fail = "no se lee el valor";
	else if (!read(TexPoolAuto::EbootBase + TexPoolAuto::ManagerGlobal, &manager, 8) || manager < 0x10000 || (manager & 7) != 0)
		fail = "el gestor de streaming aun no existe";
	int64_t used = 0, room = 0;
	if (fail == nullptr && (!read(manager + TexPoolAuto::UsedOffset, &used, 8) || !read(manager + TexPoolAuto::RoomOffset, &room, 8) || used < 0))
		fail = "no se lee el gestor";
	m_texpool_fail = fail;
	if (fail != nullptr) return;
	m_texpool_value = value;
	m_texpool_used  = used >> 20;
	m_texpool_room  = room / (int64_t {1} << 20);
	const int64_t over = (static_cast<int64_t>(m_total_used_memory) - static_cast<int64_t>(above)) / (int64_t {1} << 20);
	// (Sube como mucho cada 10 s; baja cada 2 s.)
	if (over < 0 && tick < m_texpool_up_tick + 600) return;
	// (vram-fijo) Con el juego a menos del 10 % de su tope (o de 768 MiB) no se rellena lo soltado: el pool no sube.
	const int64_t room_up   = static_cast<int64_t>(VramTotal::RefillRoomMb(above >> 20u, TexPoolAuto::RoomMb));
	const int64_t over_used = over < 0 && -over <= room_up ? 0 : over;
	const int64_t next      = TexPoolAuto::Next(value, m_texpool_used, over_used, m_texpool_floor, m_texpool_top);
	if (next == value) return;
	// (Un int alineado que el streamer lee en cada pasada: escritura atomica en su direccion, la misma que acaba de leerse.)
	std::atomic_ref<int32_t>(*reinterpret_cast<int32_t*>(value_ptr)).store(static_cast<int32_t>(next), std::memory_order_relaxed);
	if (next > value) m_texpool_up_tick = tick;
	m_texpool_changes++;
	m_texpool_value = next;
	std::printf("[texpool] pool del juego %d -> %lld MiB (el streaming del juego usa %lld MiB; el juego %+lld MiB sobre su tope)\n", value,
	            static_cast<long long>(next), static_cast<long long>(m_texpool_used), static_cast<long long>(over));
	std::fflush(stdout);
}

// (vram-total) Linea [vram-total] cada 10 s (con el total encendido): la tarjeta entera, los demas programas, el juego
// y su tope, el presupuesto de Windows, la memoria del juego que esta en la del sistema (si sube, Windows esta sacando
// memoria del juego de la tarjeta) y el pool de imagenes muertas. Hilo de la GPU, bajo m_lock.
void TextureCache::VramTotalLine(uint64_t above) {
	const auto now = std::chrono::steady_clock::now();
	if (now - m_vram_total_logged < std::chrono::seconds(10)) return;
	m_vram_total_logged = now;
	uint64_t       others = 0;
	const uint64_t limit  = m_graphics.GetTotalCapLimit(&others);
	if (limit == 0) return;
	const auto card   = LocalPlatform::LastCardMemory();
	uint64_t   shared = 0;
	(void)LocalPlatform::QuerySharedGpuMemory(&shared);
	const auto mib = [](uint64_t bytes) { return static_cast<unsigned long long>(bytes >> 20u); };
	GraphicContext::VideoMemoryBlockStats vma {};
	m_graphics.VideoMemoryBlocks(&vma);
	// (vram-fijo) Los demas de ahora con el juego de la misma lectura del contador (si esta; si no, DXGI).
	const uint64_t ours_now   = card.card_used != 0 && card.ours_card != 0 ? card.ours_card : card.ours;
	const uint64_t now_others = card.card_used > ours_now ? card.card_used - ours_now : others;
	// (vram-fijo) Linea pedida: el tope del juego (fijo), el juego, el resto del PC segun Windows y el total de la tarjeta
	// (el contador del Administrador de tareas). Sin contador: el juego segun Vulkan y la reserva.
	{
		const bool     counted = card.card_used != 0 && card.age_ms <= 3000;
		const uint64_t game    = counted ? ours_now : m_total_used_memory;
		const uint64_t rest    = counted ? now_others : others;
		std::printf("[vram-fijo] tope del juego %llu MiB (fijo), juego %llu MiB, resto del PC segun Windows %llu MiB, total %llu MiB "
		            "(reserva del resto %llu MiB, tope total %llu MiB%s)\n",
		            mib(limit), mib(game), mib(rest), mib(counted ? card.card_used : game + rest), mib(others),
		            mib(GraphicContext::TotalCapBytes()), counted ? "" : "; sin contador de la tarjeta");
	}
	std::printf("[vram-total] sistema ahora %llu MiB, reserva fija %llu MiB (el tope del juego cuenta con esta)\n", mib(now_others), mib(others));
	std::printf("[vram-total] reparto: reserva del sistema (Windows y otros programas) %llu MiB + juego %llu MiB = %llu MiB de la tarjeta, tope total "
	            "%llu MiB (%s) | tope del juego %llu MiB (recoge sobre %llu) | presupuesto de Windows %llu MiB | juego en memoria del "
	            "sistema %llu MiB | pool de imagenes %llu MiB (liberadas por el tope %llu MiB)\n",
	            mib(others), mib(m_total_used_memory), mib(others + m_total_used_memory), mib(GraphicContext::TotalCapBytes()),
	            card.card_used != 0 ? "contador de Windows de la tarjeta entera" : "sin contador: tarjeta - presupuesto de Windows",
	            mib(limit), mib(above), mib(card.budget), mib(shared), mib(GraphicContext::ImagePoolBytes()), mib(m_vram_total_pool_freed));
	// (Donde esta el juego: bloques de VMA y huecos dentro, buferes del juego, texturas cercanas y lejanas de la ultima
	// pasada por bloques, y lo que no es de VMA: driver, reescalador, swapchain.)
	std::printf("[vram-total] dentro del juego: VMA %llu MiB en %u bloques, ocupado %llu MiB (huecos %llu MiB, %u asignaciones); buferes del "
	            "juego %llu MiB en bloques, ocupado %llu MiB; fuera de VMA (driver, reescalador, swapchain) %llu MiB | texturas de la cache: "
	            "cercanas %llu MiB, lejanas %llu MiB; bloques solo con lejanas %u (%llu MiB), pasada mas lenta %.2f ms\n",
	            mib(vma.block_bytes), vma.blocks, mib(vma.allocation_bytes), mib(vma.block_bytes - std::min(vma.block_bytes, vma.allocation_bytes)),
	            vma.allocations, mib(vma.buffer_block_bytes), mib(vma.buffer_allocation_bytes),
	            mib(m_total_used_memory - std::min(m_total_used_memory, vma.block_bytes)), mib(m_vram_tex_near_bytes), mib(m_vram_tex_far_bytes),
	            m_vram_block_far_blocks, mib(m_vram_block_far_bytes), m_vram_block_scan_ms);
	m_vram_block_scan_ms = 0;
	uint64_t pool_block = 0, pool_live = 0;
	uint32_t pool_blocks = 0;
	m_graphics.TexturePoolStats(&pool_block, &pool_live, &pool_blocks);
	std::printf("[vram-total] texturas comprimidas (pool propio): %llu MiB en %u bloques de 64 MiB, ocupado %llu MiB (huecos %llu MiB) | "
	            "compactacion: %llu bloques medio vacios elegidos, %llu texturas rehechas (%llu MiB, misma calidad), pausas sin fruto %u\n",
	            mib(pool_block), pool_blocks, mib(pool_live), mib(pool_block - std::min(pool_block, pool_live)),
	            static_cast<unsigned long long>(m_compact_blocks_planned), static_cast<unsigned long long>(m_compact_images),
	            mib(m_compact_bytes), m_compact_pauses);
	// (vram-huecos) Lo que devuelve cada arreglo de la VRAM, cada 10 s: los huecos del pool de los buferes del juego (bloques de
	// 64 MiB y compactacion FAST, local/defrag-gate.h) y lo devuelto al driver por sus compactaciones desde el inicio.
	{
		const auto& gate = m_buffer_cache.DefragStats();
		std::printf("[vram-ahorro] buferes del juego (KYTY_VRAM_HUECOS%s): bloques de %llu MiB, huecos ahora %llu MiB en %llu MiB | "
		            "compactaciones %u (sin fruto %u), devuelto al driver %llu MiB desde el inicio | texturas comprimidas: huecos "
		            "ahora %llu MiB, rehechas %llu MiB\n",
		            m_graphics.game_buffer_pool_block != 0 ? "" : "=0, como antes",
		            mib(m_graphics.game_buffer_pool_block != 0 ? m_graphics.game_buffer_pool_block : uint64_t {256} << 20u),
		            mib(vma.buffer_block_bytes - std::min(vma.buffer_block_bytes, vma.buffer_allocation_bytes)), mib(vma.buffer_block_bytes),
		            gate.runs, gate.fruitless_n, mib(gate.freed_bytes), mib(pool_block - std::min(pool_block, pool_live)),
		            mib(m_compact_bytes));
	}
	// (vram-vaiven) El vaiven de estos 10 s: lo expulsado y lo que el juego volvio a pedir.
	std::printf("[vram-vaiven] 10 s: expulsadas %llu (%llu MiB), recargadas %llu (%llu MiB: expulsadas que el juego volvio a pedir) | con "
	            "plazo %llu texturas (no salen hasta llevar el doble de su hueco sin uso), saltadas por su plazo %llu veces | total: "
	            "expulsadas %llu (%llu MiB), recargadas %llu (%llu MiB) | recorrido del colector mas lento %.2f ms%s\n",
	            static_cast<unsigned long long>(m_vaiven.w_expelled), mib(m_vaiven.w_expelled_bytes),
	            static_cast<unsigned long long>(m_vaiven.w_reloaded), mib(m_vaiven.w_reloaded_bytes),
	            static_cast<unsigned long long>(m_vaiven.Guarded()), static_cast<unsigned long long>(m_vaiven.w_skipped),
	            static_cast<unsigned long long>(m_vaiven.t_expelled), mib(m_vaiven.t_expelled_bytes),
	            static_cast<unsigned long long>(m_vaiven.t_reloaded), mib(m_vaiven.t_reloaded_bytes), m_vaiven_walk_ms,
	            m_vaiven_critical ? " | CRITICO: sin plazos (queda poco presupuesto de video)" : "");
	m_vaiven.EndWindow(m_gc_tick);
	m_vaiven_walk_ms = 0;
	if (m_texpool_state == 1)
		std::printf("[texpool] pool del juego %lld MiB (automatico; de partida %lld, minimo %lld) | el streaming del juego usa %lld MiB, "
		            "libre %lld MiB | texturas comprimidas en video %llu MiB | cambios %u%s%s\n",
		            static_cast<long long>(m_texpool_value), static_cast<long long>(m_texpool_top), static_cast<long long>(m_texpool_floor),
		            static_cast<long long>(m_texpool_used), static_cast<long long>(m_texpool_room), mib(pool_live), m_texpool_changes,
		            m_texpool_fail != nullptr ? " | SIN TOCAR: " : "", m_texpool_fail != nullptr ? m_texpool_fail : "");
	std::fflush(stdout);
}

void TextureCache::ProcessDownloadImages() {
	std::scoped_lock lock {m_lock};
	for (const auto id: m_download_images) {
		const auto owner = m_slot_images.try_get(id);
		if (owner != nullptr && owner->registered && owner->IsGpuModified()) {
			(void)TryDownloadImage(id);
		}
	}
	m_download_images.clear();
}

// (textura-final, local/textura-final.h) Bajo m_lock, como toda marca de sucio (InvalidateCpuAliases, MapMemory,
// UnmapMemory): o la escritura llego antes y la imagen esta sucia ahi (no se marca), o llega despues y TryInvalidatePartial
// ve el rango final (y lo termina si lo escribe).
bool TextureCache::TexturaFinalMarcar(const TexturaFinal::Candidato& candidato, uint64_t tick, const char** motivo,
                                      bool* reintentar) {
	*reintentar = false;
	std::scoped_lock lock {m_lock};
	const uint64_t   begin = candidato.begin, end = candidato.end;
	const auto       ids   = FindImagesInRegion(begin, end - begin, false);
	if (ids.size() != 1) {
		// (Sin imagen aun: la vista que la crea llega luego.)
		*reintentar = ids.size() == 0;
		*motivo     = ids.size() == 0 ? "sin-imagen" : "varias-imagenes";
		return false;
	}
	const auto id    = *ids.begin();
	auto*      image = m_slot_images.try_get(id);
	if (image == nullptr || !image->registered) {
		*motivo = "sin-imagen";
		return false;
	}
	const auto& info = image->info;
	if (!GuestTexture(*image) || image->guest_alias || image->usage.storage || image->binding.is_target) {
		*motivo = "no-muestreo";
		return false;
	}
	if (image->recorte != 0) { // (vram-recorte: made again from the guest's bytes when the game lowers its level)
		*motivo = "recortada";
		return false;
	}
	if (info.resources.layers != 1 || info.resources.levels < 2 || info.IsVolume() || info.data.address % 256 != 0) {
		*motivo = "forma";
		return false;
	}
	if (begin < info.data.address || end > info.data.End()) {
		*motivo = "fuera";
		return false;
	}
	if (!TakesPartialDirty(*image) || image->IsBufferModified() || m_download_images.contains(id) || image->refreshing) {
		*motivo = "sin-parcial";
		return false;
	}
	if (image->IsMaybeCpuDirty() || (image->IsDefinitelyCpuDirty() && (!image->IsPartiallyCpuDirty() ||
	                                                                    IntersectsRanges(image->CpuDirtyRanges(), begin, end)))) {
		// (La parte aun no subida: su vista la subira; se vuelve a mirar.)
		*reintentar = true;
		*motivo     = "sucia";
		return false;
	}
	if (IntersectsRanges(image->untracked_holes, begin, end) || begin < image->track_addr || end > image->track_addr_end) {
		*motivo = "sin-vigilar";
		return false;
	}
	if (image->staged_ring != nullptr) {
		*reintentar = true;
		*motivo     = "anillo";
		return false;
	}
	const uint64_t imagen = (uint64_t {id.generation} << 32u) | id.index;
	if (!TexturaFinal::Marcar(candidato, image->serial, imagen, tick)) {
		*motivo = "terminado";
		return false;
	}
	return true;
}

void TextureCache::TexturaFinalTocar(const std::vector<std::pair<uint64_t, uint64_t>>& imagenes) {
	if (imagenes.empty()) return;
	std::scoped_lock lock {m_lock};
	for (const auto& [imagen, serial]: imagenes) {
		const ImageId id {static_cast<uint32_t>(imagen), static_cast<uint32_t>(imagen >> 32u)};
		auto*         image = m_slot_images.try_get(id);
		if (image == nullptr || !image->registered || image->serial != serial) continue;
		m_lru_cache.Touch(image->lru_id, m_gc_tick);
	}
}

} // namespace Libs::Graphics
