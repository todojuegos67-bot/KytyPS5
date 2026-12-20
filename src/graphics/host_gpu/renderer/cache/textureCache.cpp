#include "graphics/host_gpu/renderer/cache/textureCache.h"
#include "graphics/host_gpu/renderer/weaveImageDebts.h" // wolv-weave-b (2f-b)
#include "local/weave.h"
#include "common/loadCurtain.h"
#include "graphics/host_gpu/renderer/cache/padIcons.h"
namespace PadIcons = ::Kyty::Graphics::PadIcons;
#include "graphics/host_gpu/timeline.h"
#include "graphics/host_gpu/renderer/queueShare.h"

#include "common/alignment.h"
#include "common/floorStats.h"
#include "common/assert.h"
#include "common/emulatorConfig.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "graphics/guest_gpu/gpu_format.h"
#include "graphics/guest_gpu/tile.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/image/textureCommon.h"
#include "graphics/host_gpu/renderer/image/tiler.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/commandRecorder.h"
#include "graphics/host_gpu/renderer/imgTrace.h"
#include "graphics/host_gpu/renderer/drawPipe.h"
#include "kernel/memory.h"

#include <fmt/format.h>
#include <algorithm>
#include <filesystem>
#include <array>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <unordered_set>
#include <bit>
#include <cinttypes>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#include <mutex>
#include <unordered_set>
#include <span>
#include <tuple>
#include <vulkan/vulkan_format_traits.hpp>
#include <xxhash.h>

namespace Libs::Graphics {

namespace {

// v438zk (next-phase plan, S2): KYTY_TEX_UPLOAD_STATS=1. In Mac's play of 11-16 the frames of
// 100 ms or more uploaded 50-170 textures (105-529 MB) with 0-36 new ones: textures already
// uploaded are uploaded again, whole. How much of that is bytes that did not change decides what
// to build (upload only changed levels, or nothing), so every upload's guest bytes are hashed in
// 64 KB pieces and compared with the pieces of the last upload of the same guest address.
// [tex-upload] every 5 s:
//   uploads N (MB) | first M: guest addresses not uploaded before | again K (MB): of them
//   "same image" (the image object that was uploaded last time) and "another image" (a new image
//   over the same bytes) | unchanged: the bytes of the "again" uploads whose 64 KB piece hashes
//   as at the last upload, and their share | GPU-written source: not compared (the bytes come
//   from a buffer a shader wrote, not from guest memory).
// The two "again" numbers also go into [long-frame] ("textures again N (MB unchanged)").
// Costs a read and a hash of every uploaded byte: a measurement switch, off by default.
bool TexUploadStatsEnabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_TEX_UPLOAD_STATS");
		return value != nullptr && value[0] != '0' && value[0] != 0;
	}();
	return enabled;
}

struct TexUploadStats {
	struct Last {
		uint64_t              size  = 0;
		uintptr_t             image = 0;
		std::vector<uint64_t> pieces;
	};
	static constexpr uint64_t Piece = 64 * 1024;
	std::mutex                         mutex;
	std::unordered_map<uint64_t, Last> last; // by guest address
	std::vector<uint8_t>               scratch;
	std::chrono::steady_clock::time_point window = std::chrono::steady_clock::now();
	uint64_t uploads = 0, bytes = 0, first = 0, first_bytes = 0, again = 0, again_bytes = 0, same_image = 0,
	         other_image = 0, compared_bytes = 0, same_bytes = 0, gpu_sourced = 0, gpu_sourced_bytes = 0,
	         unreadable = 0;

	void Note(uint64_t address, uint64_t size, uintptr_t image, bool gpu_sourced_now) {
		std::lock_guard lock(mutex);
		uploads++;
		bytes += size;
		if (gpu_sourced_now) {
			gpu_sourced++;
			gpu_sourced_bytes += size;
			last.erase(address); // its next upload from guest memory has nothing to compare with
		} else {
			std::vector<uint64_t> pieces;
			pieces.reserve(static_cast<size_t>((size + Piece - 1) / Piece));
			scratch.resize(static_cast<size_t>(Piece));
			bool readable = true;
			for (uint64_t offset = 0; offset < size && readable; offset += Piece) {
				const auto count = std::min(Piece, size - offset);
				readable = Libs::LibKernel::Memory::TryReadSparseBacking(address + offset, scratch.data(), count);
				pieces.push_back(readable ? XXH3_64bits(scratch.data(), static_cast<size_t>(count)) : 0);
			}
			if (!readable) {
				unreadable++;
				last.erase(address);
			} else {
				auto& before = last[address];
				if (before.pieces.empty()) {
					first++;
					first_bytes += size;
				} else {
					again++;
					again_bytes += size;
					(before.image == image ? same_image : other_image)++;
					uint64_t same = 0;
					for (size_t i = 0; i < pieces.size() && i < before.pieces.size(); i++) {
						const auto offset = static_cast<uint64_t>(i) * Piece;
						// A last piece of another length is another piece.
						const auto count        = std::min(Piece, size - offset);
						const auto count_before = std::min(Piece, before.size - offset);
						compared_bytes += count;
						if (count == count_before && pieces[i] == before.pieces[i]) {
							same += count;
						}
					}
					same_bytes += same;
					auto& floor = Common::FloorStats::Get();
					Common::FloorStats::Add(floor.tex_again, 1);
					Common::FloorStats::Add(floor.tex_same_bytes, same);
				}
				before.size   = size;
				before.image  = image;
				before.pieces = std::move(pieces);
			}
		}
		const auto now     = std::chrono::steady_clock::now();
		const auto elapsed = std::chrono::duration<double>(now - window).count();
		if (elapsed < 5.0) {
			return;
		}
		const auto mb = [](uint64_t value) { return static_cast<double>(value) / (1024.0 * 1024.0); };
		std::fprintf(stderr,
		             "[tex-upload] %.1f s: uploads %llu (%.0f MB) | first %llu (%.0f MB) | again %llu (%.0f MB): same "
		             "image %llu, another image %llu | unchanged %.0f MB of %.0f MB uploaded again (%.0f %%) | "
		             "GPU-written source %llu (%.0f MB), unreadable %llu | %zu addresses known\n",
		             elapsed, static_cast<unsigned long long>(uploads), mb(bytes), static_cast<unsigned long long>(first),
		             mb(first_bytes), static_cast<unsigned long long>(again), mb(again_bytes),
		             static_cast<unsigned long long>(same_image), static_cast<unsigned long long>(other_image),
		             mb(same_bytes), mb(compared_bytes),
		             compared_bytes != 0 ? 100.0 * static_cast<double>(same_bytes) / static_cast<double>(compared_bytes) : 0.0,
		             static_cast<unsigned long long>(gpu_sourced), mb(gpu_sourced_bytes),
		             static_cast<unsigned long long>(unreadable), last.size());
		window  = now;
		uploads = bytes = first = first_bytes = again = again_bytes = same_image = other_image = compared_bytes =
		    same_bytes = gpu_sourced = gpu_sourced_bytes = unreadable = 0;
	}
};

// KYTY_TEX_SAME_SKIP (default on; =0 off). image.cpp:392 re-uploaded ~27 textures a frame
// (15 M texels/f): the guest's pages were written (or shared a written page) but the bytes may be
// the same. From an image's second CPU upload on, its guest bytes are hashed (XXH3, ~0.05 ms/MB,
// less than the staging copy it saves) and an upload whose bytes hash as the last one's is
// skipped. Only sampled-only images (never a render, depth or storage target, no stencil
// association), only from guest memory (no shader-written source), up to 8 MB; any other write
// to the image (copy, clear, shader) drops the hash. One-shot streaming uploads are not hashed.
bool SameSkipEnabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_TEX_SAME_SKIP");
		return value != nullptr && value[0] == '1'; // apagado mientras se aisla lo borroso
	}();
	return enabled;
}

struct SameSkipCounters {
	std::atomic<uint64_t> skipped {0}, skipped_bytes {0}, hashed {0};
	std::atomic<int64_t>  last_report_ns {0};
};
SameSkipCounters& GetSameSkip() {
	static SameSkipCounters counters;
	return counters;
}

TexUploadStats& GetTexUploadStats() {
	static TexUploadStats stats;
	return stats;
}

constexpr uint64_t NumFramesBeforeRemoval = 32;
// Overlapping aliases (transient render targets sharing memory) stay registered until unused for
// this many presented frames as well; see AliasAgeByFrames.
constexpr uint64_t AliasFramesBeforeRemoval = 4;

// An overlapped alias was freed once unused for NumFramesBeforeRemoval scheduler ticks. A title
// submits hundreds of times a frame, so that is usually within the frame that used it: the
// aliases of a transient image pool (Wolverine: ~4 a frame) were destroyed and recreated from
// guest memory every frame. They now also have to be unused for AliasFramesBeforeRemoval
// presented frames, and live aliases follow a single-owner rule (CommitGpuWrite).
// KYTY_IMAGE_ALIAS_AGE=0 (or =ticks) restores the tick rule alone.
[[nodiscard]] bool AliasAgeByFrames() {
	static const bool enabled = [] {
		const auto* value = std::getenv("KYTY_IMAGE_ALIAS_AGE");
		return value == nullptr ||
		       (std::strcmp(value, "0") != 0 && std::strcmp(value, "ticks") != 0);
	}();
	return enabled;
}

// The collector writes a GPU-written image back to guest memory before it frees it (under
// memory pressure). Whether the image is CPU-dirty is checked when the copy is recorded, but the
// bytes land only once the GPU is done with that tick, and the image is untracked by then: a
// guest that reused the memory in between (a retired render target becoming a CPU-written vertex
// table, as in Jetsku's 919e712a) had it overwritten with stale pixels. The guest bytes are hashed
// when the copy is recorded and again before it is published; if they changed, the write-back
// is dropped. KYTY_EVICT_WRITEBACK_GUARD=0 publishes unconditionally again.
[[nodiscard]] bool EvictWriteBackGuard() {
	static const bool enabled = [] {
		const auto* value = std::getenv("KYTY_EVICT_WRITEBACK_GUARD");
		return value == nullptr || std::strcmp(value, "0") != 0;
	}();
	return enabled;
}

// Hash of the guest backing bytes of a range, read in chunks; false if a chunk is unreadable.
[[nodiscard]] bool HashGuestBacking(uint64_t address, uint64_t size, uint64_t& hash) {
	constexpr uint64_t   Chunk = 64 * 1024;
	std::vector<uint8_t> bytes(static_cast<size_t>(std::min(size, Chunk)));
	uint64_t             seed = 0;
	for (uint64_t done = 0; done < size;) {
		const auto part = std::min(size - done, Chunk);
		if (!LibKernel::Memory::TryReadBacking(address + done, bytes.data(), part)) {
			return false;
		}
		seed = XXH3_64bits_withSeed(bytes.data(), static_cast<size_t>(part), seed);
		done += part;
	}
	hash = seed;
	return true;
}

[[nodiscard]] bool DecodeColorClear(const TextureCache::ImageDesc& desc, uint8_t code,
                                  vk::ClearColorValue& clear) {
	const auto& metadata = desc.info.metadata;
	const auto  format   = desc.view_info.format;
	const bool  cmask    = metadata.kind == ImageMetadataKind::Cmask;
	if (cmask ? code == 0 : code == 0x20) {
		// Register clears belong to the color buffer; the texture pipe cannot decode them.
		if (desc.type != TextureCache::BindingType::RenderTarget || !metadata.clear_register_valid) {
			return false;
		}
		if (DecodePackedColorClear(format, metadata.clear_word, clear)) {
			return true;
		}
		// KYTY_CLEAR_REGISTER_WIDE: 64-bit, 16-bit-channel and B10G11R11 targets (both words).
		if (!DecodePackedColorClear64(format, metadata.clear_word, metadata.clear_word1, clear)) {
			return false;
		}
		static std::mutex                   logged_mutex;
		static std::unordered_set<uint32_t> logged;
		if (std::lock_guard lock(logged_mutex); logged.insert(static_cast<uint32_t>(format)).second) {
			LOGF("Register clear of format %u decoded with both clear words (was dropped)\n",
			     static_cast<uint32_t>(format));
		}
		return true;
	}
	if (cmask) {
		return false;
	}
	switch (code) {
		case 0x00:
		case 0x40:
		case 0x80:
		case 0xc0: break;
		default: return false;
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

[[nodiscard]] std::vector<vk::BufferImageCopy> BuildDepthCopies(const ImageInfo& info,
                                                              uint64_t slice_stride,
                                                              vk::ImageAspectFlags aspect) {
	std::vector<vk::BufferImageCopy> copies(info.resources.layers);
	for (uint32_t layer = 0; layer < info.resources.layers; ++layer) {
		auto& copy             = copies[layer];
		copy.bufferOffset      = slice_stride * layer;
		copy.bufferRowLength   = info.pitch;
		copy.bufferImageHeight = info.extent.height;
		copy.imageSubresource  = {aspect, 0, layer, 1};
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

// KYTY_TEXTURE_CACHE_MB / KYTY_BUFFER_CACHE_MB: an upper bound for a cache's collection thresholds,
// whatever the card's size (default 6 GiB each; 0 = no bound). The thresholds otherwise follow the
// device budget, and on a 32 GB card the caches kept everything up to ~25 GB: textures and buffers
// of scenes the game had left stayed until the card was full (a new game's prologue, 2026-10-07).
// Unset, the bound is the larger of 6 GiB and 60 % of the video memory budget (a 24 GB card held
// ~19 GB in the Trask compound; a 6 GiB bound there collected and re-uploaded all the time).
static uint64_t CacheCapBytes(const char* name, uint64_t budget) {
	const char* value = std::getenv(name);
	if (value == nullptr) {
		return std::max<uint64_t>(6144ull << 20u, budget / 10 * 6);
	}
	const auto mib = std::strtoull(value, nullptr, 10);
	return mib == 0 ? UINT64_MAX : mib << 20u;
}

TextureCache::TextureCache(GraphicContext& graphics, CommandScheduler& scheduler,
                           PageManager& page_manager, BufferCache& buffer_cache)
    : m_graphics(graphics), m_scheduler(scheduler), m_page_manager(page_manager),
      m_blit_helper(graphics, scheduler),
      m_tiler(graphics, scheduler, buffer_cache.GetUtilityBuffer(MemoryUsage::Stream)),
      m_buffer_cache(buffer_cache),
      m_readback_linear_images(Config::ReadbackLinearImagesEnabled()) {
	if (Weave::Enabled()) [[unlikely]] { // wolv-weave-b (d): before any registration
		m_weave_regs = std::make_unique<WeaveEpochs::ImageRegistrations>();
	}
	if (m_graphics.CanReportMemoryUsage()) {
		constexpr int64_t GiB = 1024ll * 1024 * 1024;
		const auto        budget =
		    static_cast<int64_t>(std::min<uint64_t>(m_graphics.GetTotalMemoryBudget(), INT64_MAX));
		const auto threshold = std::min<int64_t>(budget, 8 * GiB);
		m_pressure_gc_memory = static_cast<uint64_t>(
		    std::max<int64_t>(std::min(budget - 6 * threshold / 10, budget - GiB), GiB + GiB / 2));
		m_critical_gc_memory = static_cast<uint64_t>(
		    std::max<int64_t>(std::min(budget - 2 * threshold / 10, budget - GiB / 2), 3 * GiB));
		m_trigger_gc_memory = static_cast<uint64_t>(std::max<int64_t>((budget - threshold) / 2, 0));
	}
	if (const auto cap = CacheCapBytes("KYTY_TEXTURE_CACHE_MB",
	                                   m_graphics.CanReportMemoryUsage() ? m_graphics.GetTotalMemoryBudget() : 0);
	    cap != UINT64_MAX) {
		m_pressure_gc_memory = std::min(m_pressure_gc_memory, cap);
		m_critical_gc_memory = std::min(m_critical_gc_memory, cap + cap / 4);
		m_trigger_gc_memory  = std::min(m_trigger_gc_memory, cap / 4 * 3);
		LOGF("TextureCache: thresholds capped at %" PRIu64 " MB (trigger %" PRIu64 ", critical %" PRIu64
		     " MB)\n",
		     m_pressure_gc_memory >> 20u, m_trigger_gc_memory >> 20u, m_critical_gc_memory >> 20u);
	}
}

TextureCache::~TextureCache() {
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
	if (cached.resources.levels < requested.resources.levels ||
	    cached.resources.layers < requested.resources.layers) {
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
	if (cached.GetColorTransform() != requested.GetColorTransform()) {
		return false;
	}
	if (!ImageViewOps::FormatsCompatible(cached.pixel_format, requested.pixel_format) ||
	    cached.type != requested.type) {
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

namespace {
// Menu-crash diagnostics (11-11, the upgrade menu's null write between the depth-only draw's start
// and its commit): with KYTY_NV_CHECKPOINTS=1 each texture-cache GPU operation recorded inside a
// draw's preparation gets its own checkpoint (op 11 upload, 12 download, 13 clear, 14 copy; args:
// guest address low/high, size low, 1 when the image is a stencil association / 2 when depth, and
// the depth image's guest address for an association), so the checkpoint report names it.
void MarkTextureOp(CommandScheduler& scheduler, uint32_t op, const Image& image, uint64_t depth_address) {
	auto& command = scheduler.Current();
	if (command.IsInvalid()) {
		return;
	}
	const auto address = image.info.data.address;
	command.SetDebugInfo(op, 0, static_cast<uint32_t>(address), static_cast<uint32_t>(address >> 32u),
	                     static_cast<uint32_t>(image.info.data.size),
	                     image.depth_id ? 1u : image.info.IsDepth() ? 2u : 0u, depth_address);
}
} // namespace

ImageId TextureCache::InsertImage(const ImageInfo& info) {
	const CpuCost::Phase cpu_phase_("Texture::Insert");
	Common::FloorStats::ScopedNs create_ns_(Common::FloorStats::Get().tex_create_ns);
	const auto id = m_slot_images.insert(m_graphics, m_scheduler, info);
	if (ImgTrace::Overlaps(info.data.address, info.data.size)) {
		ImgTrace::Log("create id=%u 0x%llx+0x%llx %ux%u fmt%u", static_cast<uint32_t>(id.index),
		              static_cast<unsigned long long>(info.data.address),
		              static_cast<unsigned long long>(info.data.size), info.extent.width,
		              info.extent.height, static_cast<uint32_t>(info.pixel_format));
	}
	m_slot_images[id].self_id = id;
	Profiler::Add(Profiler::Counter::ImagesCreated);
	if (!info.data.Empty()) {
		RegisterImage(id);
	}
	if (Common::FloorStats::Enabled()) {
		auto& floor = Common::FloorStats::Get();
		Common::FloorStats::Add(floor.tex_created, 1);
		Common::FloorStats::Add(floor.tex_created_bytes, m_slot_images[id].AccountedSize());
	}
	return id;
}

// ---- wolv-weave-b pieza (d) (KYTY_WEAVE). Adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, textureCache.cpp:
// StampRegistrationPages, StampOverlaps, StillResolved, StillResolvedExact, RefreshAtCommit, TouchSpeculated), GPL-2.
// Only with m_weave_regs (KYTY_WEAVE). Caller holds m_lock (RegisterImage / UnregisterImage).
void TextureCache::WeaveNoteRegistration(const Image& image, bool insert) {
	std::vector<uint64_t> overlapping;
	for (const auto other: FindImagesInRegion(image.info.data.address, image.info.data.size, false))
		overlapping.push_back(WeaveSerial(other));
	const auto own = WeaveSerial(image.self_id);
	if (std::find(overlapping.begin(), overlapping.end(), own) == overlapping.end()) overlapping.push_back(own);
	(void)m_weave_regs->Note(image.info.data.address, image.info.data.End(), overlapping);
	if (!insert) m_weave_regs->Forget(own); // (no proof holds for an unregistered image)
}

const Image* TextureCache::WeaveLiveImage(ImageId id, uint64_t serial) const {
	if (m_weave_regs == nullptr || WeaveSerial(id) != serial) return nullptr;
	const auto* image = m_slot_images.try_get(id);
	if (image == nullptr || !image->registered || image->offload_state != 0) return nullptr;
	return image;
}

bool TextureCache::StillResolved(ImageId id, uint64_t serial, uint64_t epoch) const {
	const auto* image = WeaveLiveImage(id, serial);
	return image != nullptr && !m_weave_regs->PagesSince(image->info.data.address, image->info.data.size, epoch);
}

bool TextureCache::StillResolvedExact(ImageId id, uint64_t serial, uint64_t epoch) const {
	const auto* image = WeaveLiveImage(id, serial);
	return image != nullptr && m_weave_regs->NoneSinceExact(image->info.data.address, image->info.data.End(), epoch);
}

bool TextureCache::StillResolvedStamped(ImageId id, uint64_t serial, uint64_t epoch) const {
	const auto* image = WeaveLiveImage(id, serial);
	return image != nullptr && m_weave_regs->OverlapStampsCover(epoch) && !m_weave_regs->StampedSince(serial, epoch);
}

bool TextureCache::RefreshAtCommit(ImageId id, uint64_t serial) {
	std::scoped_lock lock {m_lock};
	auto*            image = const_cast<Image*>(WeaveLiveImage(id, serial));
	if (image == nullptr) return false;
	RefreshImage(id);
	return !image->IsBufferModified();
}

void TextureCache::TouchSpeculated(ImageId id, uint64_t serial) {
	std::scoped_lock lock {m_lock};
	if (auto* image = const_cast<Image*>(WeaveLiveImage(id, serial)); image != nullptr) {
		image->tick_accessed_last = m_scheduler.CurrentTick(); // (2b) lo que FindImage hace al encontrarla
		TouchImage(*image);
	}
}

// ---- wolv-weave-b (18-12g) solo weave
// Por que sale "imagen-registrada" al empalmar (la linea [weave] imagen-registrada).
namespace { // (18-12g)
// 0 ya-no-registrada, 1 log-corto, 2 mismo-rango, 3 la-cubre, 4 dentro, 5 parcial
std::array<uint64_t, 6> g_regwhy_kind {};
std::array<uint64_t, 2> g_regwhy_still {}; // la alta/baja mas reciente: su rango sigue con imagen (0) o ya no (1)
std::array<uint64_t, 3> g_regwhy_size {};  // tamano de la imagen del draw
std::array<uint64_t, 3> g_regwhy_count {}; // altas/bajas que la solapan desde que empezo el worker: 1, 2-7, 8+
} // namespace

void TextureCache::WeaveNoteRegisteredWhy(ImageId id, uint64_t serial, uint64_t epoch) {
	EXIT_IF(Weave::OffGpuThread());
	if (m_weave_regs == nullptr) return;
	std::scoped_lock lock {m_lock};
	const auto* image = WeaveLiveImage(id, serial);
	if (image == nullptr) {
		g_regwhy_kind[0]++;
		return;
	}
	const uint64_t a = image->info.data.address, e = image->info.data.End();
	g_regwhy_size[image->info.data.size < (1u << 20u) ? 0 : image->info.data.size < (16u << 20u) ? 1 : 2]++;
	WeaveEpochs::ImageRegistrations::Entry newest {};
	uint32_t                               count = 0;
	if (!m_weave_regs->OverlapsSince(a, e, epoch, newest, count)) {
		g_regwhy_kind[1]++;
		return;
	}
	g_regwhy_count[count == 1 ? 0 : count < 8 ? 1 : 2]++;
	const size_t kind = (newest.begin == a && newest.end == e)   ? 2
	                    : (newest.begin <= a && newest.end >= e) ? 3
	                    : (newest.begin >= a && newest.end <= e) ? 4
	                                                             : 5;
	g_regwhy_kind[kind]++;
	bool still = false;
	for (const auto other: FindImagesInRegion(newest.begin, newest.end - newest.begin, false)) {
		const auto* o = m_slot_images.try_get(other);
		if (o != nullptr && o->info.data.address == newest.begin && o->info.data.End() == newest.end) still = true;
	}
	g_regwhy_still[still ? 0 : 1]++;
}

// ---- wolv-weave-d solo weave
// La repeticion de las busquedas de un worker en el hilo GPU al empalmar (WeaveStillFinds): no cuenta en imagen-no-creada.
thread_local bool t_weave_recheck = false;
// Hilo GPU, al empalmar: la busqueda que hizo el worker da hoy la misma imagen, sin crear ni cambiar nada (la misma
// FindImageNoCreate: lo que FindImage devolveria tal cual; ella toma m_lock).
bool TextureCache::WeaveStillFinds(const ImageDesc& desc, bool exact_format, ImageId id) {
	EXIT_IF(Weave::OffGpuThread());
	t_weave_recheck   = true;
	WeaveImageMiss miss = WeaveImageMiss::None;
	const auto     now  = FindImageNoCreate(desc, exact_format, miss);
	t_weave_recheck   = false;
	return miss == WeaveImageMiss::None && now == id;
}
// Worker: la busqueda va a un rango distinto del de la imagen que dio (la lectura del stencil por su imagen de profundidad): una
// alta encima de ESE rango no la ve StillResolvedExact de la imagen; el empalme la repite siempre.
bool TextureCache::WeaveLookupOffRange(const ImageDesc& desc, ImageId id) {
	std::scoped_lock lock {m_lock}; // (el worker, tras su FindImageNoCreate)
	const auto*      image = m_slot_images.try_get(id);
	return image == nullptr || image->info.data.address != desc.info.data.address ||
	       image->info.data.size != desc.info.data.size;
}
// ---- fin (wolv-weave-d)

std::string TextureCache::WeaveRegisteredReport() {
	char item[512];
	const auto u = [](uint64_t v) { return static_cast<unsigned long long>(v); };
	std::snprintf(item, sizeof(item),
	              "ya no registrada %llu, log corto %llu; la alta/baja mas reciente: mismo rango %llu, la cubre %llu, "
	              "dentro %llu, parcial %llu (su rango sigue con imagen %llu, ya no %llu); altas/bajas encima 1: %llu, "
	              "2-7: %llu, 8+: %llu; tamano de la imagen <1 MiB %llu, <16 MiB %llu, mas %llu",
	              u(g_regwhy_kind[0]), u(g_regwhy_kind[1]), u(g_regwhy_kind[2]), u(g_regwhy_kind[3]), u(g_regwhy_kind[4]),
	              u(g_regwhy_kind[5]), u(g_regwhy_still[0]), u(g_regwhy_still[1]), u(g_regwhy_count[0]),
	              u(g_regwhy_count[1]), u(g_regwhy_count[2]), u(g_regwhy_size[0]), u(g_regwhy_size[1]), u(g_regwhy_size[2]));
	g_regwhy_kind = {};
	g_regwhy_still = {};
	g_regwhy_size = {};
	g_regwhy_count = {};
	return item;
}
// ---- fin (18-12g)

void TextureCache::RegisterImage(ImageId id) {
	auto& image = m_slot_images[id];
	if (image.registered || image.info.data.Empty()) {
		EXIT("TextureCache: invalid image registration\n");
	}
	ImagePageTable::PageRange pages {};
	if (!ImagePageTable::TryGetPageRange(image.info.data.address, image.info.data.size, pages)) {
		EXIT("TextureCache: image registration is outside the guest address space\n");
	}
	ForEachPage(image.info.data.address, image.info.data.size, [this, id](uint64_t page) {
		m_image_page_table[page].push_back(id);
	});
	image.registered = true;
	if (m_weave_regs) [[unlikely]] { // wolv-weave-b (d)
		WeaveNoteRegistration(image, true);
	}
	NoteBindlessStateChange(image);
	image.lru_id     = m_lru_cache.Insert(id, LruClock());
	m_total_used_memory += image.AccountedSize();
}

void TextureCache::UnregisterImage(ImageId id) {
	auto& image = m_slot_images[id];
	if (!image.registered) {
		return;
	}
	if (image.bindless_pinned) {
		NoteBindlessStateChange(image);
		image.bindless_pinned = false;
		if (on_bindless_unregister) {
			on_bindless_unregister(id);
		}
	}
	UntrackImage(id);
	if (m_weave_regs) [[unlikely]] { // wolv-weave-b (d): still in the page table, still registered
		WeaveNoteRegistration(image, false);
	}
	ImagePageTable::PageRange pages {};
	if (!ImagePageTable::TryGetPageRange(image.info.data.address, image.info.data.size, pages)) {
		EXIT("TextureCache: registered image is outside the guest address space\n");
	}
	ForEachPage(image.info.data.address, image.info.data.size, [this, id](uint64_t page) {
		auto* owners = m_image_page_table.Find(page);
		if (owners == nullptr || !owners->Erase(id)) {
			EXIT("TextureCache: image missing from page owner index\n");
		}
	});
	m_lru_cache.Free(image.lru_id);
	const auto accounted = image.AccountedSize();
	if (accounted > m_total_used_memory) {
		EXIT("TextureCache: image accounting underflow\n");
	}
	m_total_used_memory -= accounted;
	image.registered = false;
}

void TextureCache::DeleteImage(ImageId id) {
	const CpuCost::Phase cpu_phase_("Texture::Delete");
	if (Common::FloorStats::Enabled()) {
		Common::FloorStats::Add(Common::FloorStats::Get().tex_deleted, 1);
	}
	if (const auto* traced = m_slot_images.try_get(id);
	    traced != nullptr && ImgTrace::Overlaps(traced->info.data.address, traced->info.data.size)) {
		ImgTrace::Log("delete id=%u 0x%llx %ux%u gpumod=%d", static_cast<uint32_t>(id.index),
		              static_cast<unsigned long long>(traced->info.data.address),
		              traced->info.extent.width, traced->info.extent.height,
		              traced->IsGpuModified() ? 1 : 0);
	}
	auto* image = m_slot_images.try_get(id);
	if (image == nullptr || !image->registered) {
		return;
	}
	OffloadGuard(*image, TexOffload::Kind::Delete); // [tex-offload] su RAM vuelve antes de que la imagen se vaya
	if (!image->depth_id) {
		std::vector<ImageId> associations;
		m_slot_images.ForEach([&](ImageId candidate, const Image& associated) {
			if (associated.depth_id == id) {
				associations.push_back(candidate);
			}
		});
		for (const auto association: associations) {
			FreeImage(association);
		}
	}
	if (image->IsGpuModified()) {
		EXIT("TextureCache: deleting a GPU-modified image without resolving its contents\n");
	}
	m_download_images.erase(id);
	if (image->info.HasMetadata()) {
		const auto metadata = m_surface_metas.find(image->info.metadata.range.address);
		if (metadata != m_surface_metas.end() &&
		    image->info.metadata.kind == ImageMetadataKind::Htile &&
		    metadata->second.type == MetaDataInfo::Type::HTile) {
			// A later binding may have reused this address for another metadata type.
			m_surface_metas.erase(metadata);
			NoteMetaSetChanged();
		}
	}
	UnregisterImage(id);
	// Also between guest command buffers (a guest unmap runs there): command buffers submitted
	// earlier may still be sampling the image on the GPU. Destroying it at once let them read
	// freed memory (device loss at the title, 2026-10-04).
	m_scheduler.DeferRelease([this, id] { ReleaseImage(id); });
}

void TextureCache::ReleaseImage(ImageId id) {
	const auto* image = m_slot_images.try_get(id);
	if (image != nullptr && on_image_release && on_image_release(*image)) {
		// Work recorded with the repointed slot runs until the current tick is done.
		m_scheduler.DeferRelease([this, id] { ReleaseImage(id); });
		return;
	}
	if (image != nullptr && !m_scheduler.IsFree(image->tick_accessed_last)) {
		// Used after it was dropped, in a tick the GPU has not finished: keep it until then.
		static std::atomic<uint32_t> reported = 0;
		if (reported.fetch_add(1) < 16) {
			LOGF("TextureCache: image %ux%u guest=0x%016" PRIx64 " used in tick %" PRIu64
			     " after its release was queued; destruction waits for that tick\n",
			     image->info.extent.width, image->info.extent.height, image->info.data.address,
			     image->tick_accessed_last);
		}
		m_scheduler.DeferRelease([this, id] { ReleaseImage(id); });
		return;
	}
	m_slot_images.erase(id);
	if (m_weave_regs) [[unlikely]] { // wolv-weave-b (d)
		m_weave_regs->NoteErase();
	}
	Profiler::Add(Profiler::Counter::ImagesDestroyed);
}

void TextureCache::FreeImage(ImageId id) {
	auto& image = m_slot_images[id];
	if (image.IsGpuModified()) {
		image.ClearGpuModified();
	}
	DeleteImage(id);
}

void TextureCache::TouchImage(Image& image) {
	image.frame_accessed_last = m_graphics.presented_frames.load(std::memory_order_relaxed);
	if (image.registered) {
		m_lru_cache.Touch(image.lru_id, LruClock());
	}
}

void TextureCache::MarkAsMaybeDirty(ImageId id, Image& image) {
	OffloadGuard(image, TexOffload::Kind::Other);
	image.MarkMaybeCpuDirty();
	if (image.NeedsMaybeCpuHash()) {
		image.SetMaybeCpuHash(image.HashGuestEdges());
	}
	UntrackImage(id);
}

void TextureCache::TrackImage(ImageId id) {
	auto& image = m_slot_images[id];
	if (!image.registered) {
		return;
	}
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

void TextureCache::UntrackImage(ImageId id) {
	auto& image = m_slot_images[id];
	if (!image.IsTracked()) {
		return;
	}
	const auto address   = image.track_addr;
	const auto size      = image.track_addr_end - image.track_addr;
	image.track_addr     = 0;
	image.track_addr_end = 0;
	if (size != 0) {
		m_page_manager.UpdatePageWatchers<false>(address, size);
	}
}

void TextureCache::UntrackImageHead(ImageId id) {
	auto&      image = m_slot_images[id];
	const auto begin = image.info.data.address;
	if (!image.IsTracked() || begin < image.track_addr) {
		return;
	}
	const auto address = Common::AlignDown(begin + TRACKER_PAGE_SIZE, TRACKER_PAGE_SIZE);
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
	const auto address   = Common::AlignDown(end, TRACKER_PAGE_SIZE);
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

TextureCache::ImageIds TextureCache::FindImagesInRegion(uint64_t address, uint64_t size,
                                                        bool page_overlap) const {
	ImagePageTable::PageRange pages {};
	if (!ImagePageTable::TryGetPageRange(address, size, pages)) {
		return {};
	}

	uint32_t query_epoch = ++m_image_query_epoch;
	if (query_epoch == 0) {
		m_slot_images.ForEach([](ImageId, const Image& image) { image.query_epoch = 0; });
		query_epoch = ++m_image_query_epoch;
	}

	ImageIds result;
	ForEachPage(address, size, [&](uint64_t page) {
		const auto* owners = m_image_page_table.Find(page);
		if (owners == nullptr) {
			return;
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
	});
	return result;
}

ImageId TextureCache::GetNullImage(const ImageDesc& desc) {
	const auto key = std::pair {desc.info.pixel_format, desc.info.type};
	if (const auto found = m_null_images.find(key); found != m_null_images.end()) {
		return found->second;
	}
	ImageInfo info {};
	info.pixel_format    = desc.info.pixel_format;
	info.guest_format    = desc.info.guest_format;
	info.type            = desc.info.type;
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

void TextureCache::ValidateImageDesc(const ImageDesc& desc) const {
	ImageOps::Validate(desc.info);
	if (desc.view_info.format == vk::Format::eUndefined || desc.view_info.level_count == 0 ||
	    desc.view_info.layer_count == 0 ||
	    desc.view_info.base_level >= desc.info.resources.levels ||
	    desc.view_info.level_count > desc.info.resources.levels - desc.view_info.base_level ||
	    (!desc.info.IsVolume() &&
	     (desc.view_info.base_layer >= desc.info.resources.layers ||
	      desc.view_info.layer_count > desc.info.resources.layers - desc.view_info.base_layer))) {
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
	OffloadGuard(image); // [tex-offload] destino de una copia
	image.InvalidateSameUpload();
	if (image.IsCpuDirty()) {
		image.RefreshComplete();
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
	auto                         color_buffer = m_tiler.GetScratchBuffer(color_size, depth_buffer.buffer);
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
	if (ImgTrace::Overlaps(destination.info.data.address, destination.info.data.size) ||
	    ImgTrace::Overlaps(source.info.data.address, source.info.data.size)) {
		ImgTrace::Log("copy id=%u (0x%llx %ux%u fmt%u) -> id=%u (0x%llx %ux%u fmt%u) src_bufmod=%d src_gpumod=%d",
		              static_cast<uint32_t>(source_id.index),
		              static_cast<unsigned long long>(source.info.data.address), source.info.extent.width,
		              source.info.extent.height, static_cast<uint32_t>(source.backing.format),
		              static_cast<uint32_t>(destination_id.index),
		              static_cast<unsigned long long>(destination.info.data.address),
		              destination.info.extent.width, destination.info.extent.height,
		              static_cast<uint32_t>(destination.backing.format),
		              source.IsBufferModified() ? 1 : 0, source.IsGpuModified() ? 1 : 0);
	}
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
	    source.info.GetColorTransform() == destination.info.GetColorTransform() &&
	    (source.backing.image_type == destination.backing.image_type ||
	     (source.backing.image_type != vk::ImageType::e1D &&
	      destination.backing.image_type != vk::ImageType::e1D)) &&
	    (source.backing.format == destination.backing.format ||
	     (!source_depth && !dest_depth &&
	      vk::blockSize(source.backing.format) == vk::blockSize(destination.backing.format)));
	if (direct_copy) {
		destination.CopyImage(source);
	} else if (!CopyD16(destination, source)) {
		if (source.backing.samples != 1 || destination.backing.samples != 1) {
			EXIT("TextureCache: cross-format multisample image copy is unsupported\n");
		}
		auto& copy_buffer = m_buffer_cache.GetUtilityBuffer(MemoryUsage::DeviceLocal);
		destination.CopyImageWithBuffer(source, copy_buffer, m_tiler);
	}
	if (source.IsGpuModified()) {
		destination.MarkGpuModified();
	}
	destination.ClearBufferModified();
}

void TextureCache::CopyImageMip(ImageId destination_id, ImageId source_id, uint32_t mip,
                                uint32_t layer) {
	MarkTextureOp(m_scheduler, 14u, m_slot_images[destination_id], m_slot_images[source_id].info.data.address);
	RefreshCopySource(source_id);
	auto& destination = m_slot_images[destination_id];
	auto& source      = m_slot_images[source_id];
	TrackImage(destination_id);
	OffloadGuard(destination); // [tex-offload]
	if (source.IsBufferModified() || source.backing.samples != destination.backing.samples) {
		EXIT("TextureCache: invalid mip-copy ownership or sample count\n");
	}
	destination.CopyMip(source, mip, layer);
	if (source.IsGpuModified()) {
		destination.MarkGpuModified();
	}
}

ImageId TextureCache::ResolveDepthOverlap(const ImageInfo& requested, BindingType binding,
                                          ImageId cached_id) {
	auto& cached = m_slot_images[cached_id];
	if ((!cached.info.IsDepth() && !requested.IsDepth()) ||
	    cached.info.tile_mode != requested.tile_mode) {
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
	    !requested.HasStencil() && !cached.info.HasStencil() && !requested.HasMetadata() &&
	    !cached.info.HasMetadata();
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
	    requested.mip_layout[0].offset == 0 &&
	    cached.info.mip_layout[0].offset == 0 &&
	    requested.mip_layout[0].size == requested.data.size &&
	    cached.info.mip_layout[0].size == cached.info.data.size &&
	    requested.data.size % requested.resources.layers == 0 &&
	    cached.info.data.size % cached.info.resources.layers == 0 &&
	    requested.data.size / requested.resources.layers ==
	        cached.info.data.size / cached.info.resources.layers &&
	    !requested.HasStencil() && !cached.info.HasStencil() && !requested.HasMetadata() &&
	    !cached.info.HasMetadata();
	bool recreate = cached.info.resources < requested.resources ||
	                requested.IsVolume() != cached.info.IsVolume();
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
	RefreshImage(cached_id);
	auto info = requested;
	if (retain_cached_layout) {
		info.data       = cached.info.data;
		info.resources  = cached.info.resources;
		info.mip_layout = cached.info.mip_layout;
	} else {
		info.resources = std::max(requested.resources, cached.info.resources);
	}
	info.htile_clear_mask     = 0;
	const auto replacement_id = InsertImage(info);
	auto&      replacement    = m_slot_images[replacement_id];
	replacement.usage         = cached.usage;
	if (cached.binding.is_bound || cached.binding.is_target) {
		cached.binding.needs_rebind = true;
	}
	if (cached.backing.samples == replacement.backing.samples) {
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
	FreeImage(cached_id);
	return replacement_id;
}

TextureCache::OverlapResult TextureCache::ResolveOverlap(const ImageInfo& requested,
                                                         BindingType binding, ImageId cached_id,
                                                         ImageId merged_id) {
	auto owner = m_slot_images.try_get(cached_id);
	if (owner == nullptr) {
		return {merged_id};
	}
	auto&      cached       = *owner;
	const auto current_tick  = m_scheduler.CurrentTick();
	const auto current_frame = m_graphics.presented_frames.load(std::memory_order_relaxed);
	const bool safe_to_delete =
	    current_tick - std::min(current_tick, cached.tick_accessed_last) > NumFramesBeforeRemoval &&
	    (!AliasAgeByFrames() || current_frame - std::min(current_frame, cached.frame_accessed_last) >
	                                AliasFramesBeforeRemoval);

	const uint32_t requested_block = requested.bytes_per_block * requested.samples;
	const uint32_t cached_block    = cached.info.bytes_per_block * cached.info.samples;
	// KYTY_LOG_IMAGE_OVERLAPS=1: each overlap of differently laid-out images, once per pair.
	if (static const bool log_overlaps = std::getenv("KYTY_LOG_IMAGE_OVERLAPS") != nullptr;
	    log_overlaps && !Weave::OffGpuThread() && // wolv-weave-b (2e): diagnostico, no en un worker
	    (requested.tile_mode != cached.info.tile_mode ||
	                     requested.pixel_format != cached.info.pixel_format ||
	                     requested.extent != cached.info.extent ||
	                     requested.data.address != cached.info.data.address)) {
		static std::unordered_set<uint64_t> seen;
		const uint64_t key = requested.data.address * 31u ^ cached.info.data.address * 17u ^
		                     static_cast<uint64_t>(requested.tile_mode) << 56u ^
		                     static_cast<uint64_t>(cached.info.tile_mode) << 48u ^
		                     static_cast<uint64_t>(requested.pixel_format) << 32u ^
		                     static_cast<uint64_t>(cached.info.pixel_format) << 40u;
		if (seen.size() < 400 && seen.insert(key).second) {
			std::fprintf(
			    stderr,
			    "[img-overlap] req 0x%llx+0x%llx %ux%ux%u fmt=%d tile=%u lv=%u ly=%u bind=%u | "
			    "cached 0x%llx+0x%llx %ux%ux%u fmt=%d tile=%u lv=%u ly=%u target=%d bound=%d "
			    "gpu_written=%d age_ticks=%llu safe=%d\n",
			    static_cast<unsigned long long>(requested.data.address),
			    static_cast<unsigned long long>(requested.data.size), requested.extent.width,
			    requested.extent.height, requested.extent.depth,
			    static_cast<int>(requested.pixel_format), static_cast<uint32_t>(requested.tile_mode),
			    requested.resources.levels, requested.resources.layers,
			    static_cast<uint32_t>(binding),
			    static_cast<unsigned long long>(cached.info.data.address),
			    static_cast<unsigned long long>(cached.info.data.size), cached.info.extent.width,
			    cached.info.extent.height, cached.info.extent.depth,
			    static_cast<int>(cached.info.pixel_format),
			    static_cast<uint32_t>(cached.info.tile_mode), cached.info.resources.levels,
			    cached.info.resources.layers, cached.binding.is_target ? 1 : 0,
			    cached.binding.is_bound ? 1 : 0, cached.IsGpuModified() ? 1 : 0,
			    static_cast<unsigned long long>(current_tick -
			                                    std::min(current_tick, cached.tick_accessed_last)),
			    safe_to_delete ? 1 : 0);
		}
	}
	if (requested.data.address == cached.info.data.address &&
	    requested.BlockExtent() == cached.info.BlockExtent() && requested_block == cached_block) {
		if (const auto depth_id = ResolveDepthOverlap(requested, binding, cached_id)) {
			return {depth_id};
		}
		// Equal pitch does not imply equal mip placement: a changed extent can move
		// a level into or out of the mip tail. These are separate guest layouts.
		if (requested.tile_mode != cached.info.tile_mode ||
		    (requested.resources == cached.info.resources &&
		     requested.mip_layout != cached.info.mip_layout)) {
			if (safe_to_delete) {
				FreeImage(cached_id);
			}
			return {merged_id};
		}
		if (requested.GetColorTransform() != cached.info.GetColorTransform()) {
			return {ExpandImage(requested, cached_id)};
		}
		if (requested.IsBlock() && !cached.info.IsBlock()) {
			return {ExpandImage(requested, cached_id)};
		}
		// Volume depth is not an array-layer count. A larger depth can retain the
		// same block-slice layout while requiring a larger native image.
		if ((requested.IsVolume() || cached.info.IsVolume()) &&
		    (requested.data.size == cached.info.data.size ||
		     (requested.type == cached.info.type && requested.resources == cached.info.resources &&
		      requested.extent.width == cached.info.extent.width &&
		      requested.extent.height == cached.info.extent.height &&
		      requested.extent.depth > cached.info.extent.depth))) {
			return {ExpandImage(requested, cached_id)};
		}
		// PPSA08394
		// A view cannot change the native image type or grow its extent.
		if (requested.data.size == cached.info.data.size &&
		    requested.resources == cached.info.resources &&
		    ImageViewOps::FormatsCompatible(cached.info.pixel_format, requested.pixel_format) &&
		    (requested.type != cached.info.type
		         ? requested.extent == cached.info.extent
		         : requested.extent.width > cached.info.extent.width &&
		               requested.extent.height >= cached.info.extent.height &&
		               requested.extent.depth >= cached.info.extent.depth)) {
			return {ExpandImage(requested, cached_id)};
		}
		// PS5 mip tails can expose more levels without increasing the guest allocation.
		if (requested.pixel_format == cached.info.pixel_format &&
		    requested.type == cached.info.type && requested.resources > cached.info.resources &&
		    (requested.data.size > cached.info.data.size ||
		     (requested.data.size == cached.info.data.size &&
		      requested.extent == cached.info.extent &&
		      cached.info.resources.levels > 1 &&
		      requested.resources.layers == cached.info.resources.layers))) {
			return {ExpandImage(requested, cached_id)};
		}
		if (requested.type != cached.info.type) {
			return {merged_id};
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

	const int32_t requested_mip = requested.MipOf(cached.info);
	if (requested_mip >= 0) {
		const int32_t layer = requested.SliceOf(cached.info, requested_mip);
		return {cached_id, requested_mip, layer};
	}

	const int32_t mip = cached.info.MipOf(requested);
	if (mip >= 0) {
		const int32_t layer = cached.info.SliceOf(requested, mip);
		if (!merged_id) {
			return {ExpandImage(requested, cached_id)};
		}
		cached.binding.needs_rebind |= cached.binding.is_bound || cached.binding.is_target;
		if (cached.binding.is_target && !m_slot_images[merged_id].binding.is_target) {
			NoteBindlessStateChange(m_slot_images[merged_id]);
		}
		m_slot_images[merged_id].binding.is_target |= cached.binding.is_target;
		CopyImageMip(merged_id, cached_id, static_cast<uint32_t>(mip),
		             static_cast<uint32_t>(layer));
		FreeImage(cached_id);
		return {merged_id};
	}
	if (requested.data.address >= cached.info.data.address && safe_to_delete) {
		FreeImage(cached_id);
	}
	return {merged_id};
}

ImageId TextureCache::ExpandImage(const ImageInfo& info, ImageId source_id) {
	RefreshCopySource(source_id);
	const auto expanded_id = InsertImage(info);
	auto&      source      = m_slot_images[source_id];
	if (source.binding.is_bound || source.binding.is_target) {
		source.binding.needs_rebind = true;
	}
	InitializeImage(expanded_id);
	const int32_t mip = source.info.MipOf(info);
	const int32_t layer = source.info.SliceOf(info, mip);
	if (layer >= 0) {
		CopyImageMip(expanded_id, source_id, static_cast<uint32_t>(mip),
		             static_cast<uint32_t>(layer));
	} else {
		CopyImage(expanded_id, source_id);
	}
	FreeImage(source_id);
	return expanded_id;
}

struct TextureCache::TextureTransfer {
	TextureUploadLayout              layout;
	std::vector<vk::BufferImageCopy> regions;
	std::vector<GpuTileInfo>         tiles;
	ColorTransform                   color_transform = ColorTransform::None;
	bool                             valid           = false;

	[[nodiscard]] uint64_t LinearSize() const {
		uint64_t size = 0;
		for (const auto& tile: tiles) {
			size = std::max(size, tile.linear_offset + tile.linear_size);
		}
		return size;
	}
};

struct TextureCache::ImageDownload {
	TextureTransfer texture;
	bool                depth_target = false;
	bool                valid        = false;
};

TextureCache::TextureTransfer
TextureCache::BuildTextureTransfer(const Image& image, BindingType binding,
                                    TransferDirection direction) const {
	const auto& info             = image.info;
	const bool  upload           = direction == TransferDirection::Upload;
	const bool  render_target    = binding == BindingType::RenderTarget;
	const bool  video_out        = binding == BindingType::VideoOut;
	uint32_t    layers           = info.TransferLayers();
	bool        volume           = info.IsVolume();
	const char* owner            = "TextureCache readback";

	TextureTransfer transfer;
	transfer.color_transform = info.GetColorTransform();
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

	transfer.layout = TextureCalcUploadLayout(info.guest_format, info.extent.width,
	                                         info.extent.height, info.resources.levels, layers,
	                                         info.tile_mode, info.data.size, volume, owner);
	transfer.regions = TextureBuildImageCopies(transfer.layout);
	if (info.IsDepth()) {
		for (auto& region: transfer.regions) {
			region.imageSubresource.aspectMask = vk::ImageAspectFlagBits::eDepth;
		}
	}
	if (transfer.layout.surface.description.tile_mode != Prospero::TileMode::kLinear) {
		if (!TextureBuildGpuTileInfos(info.data.size, transfer.regions, transfer.layout,
		                              info.resources.levels, transfer.tiles)) {
			return transfer;
		}
	}
	transfer.valid = true;
	return transfer;
}

TextureCache::ImageDownload TextureCache::BuildDownload(const Image& image) const {
	const auto&  info    = image.info;
	const auto   binding = UploadBinding(image);
	ImageDownload transfer {.depth_target = binding == BindingType::DepthTarget};
	if (info.samples != 1 || image.backing.samples != 1) {
		return transfer;
	}
	if (transfer.depth_target) {
		transfer.valid = IsSupportedDepthPlaneReadback(info) && info.resources.layers != 0 &&
		             info.data.size % info.resources.layers == 0 &&
		             Prospero::NumBytesPerElement(info.guest_format) == info.bytes_per_block;
		return transfer;
	}
	if (info.metadata.compression != VideoOutCompression::Uncompressed) {
		return transfer;
	}
	transfer.texture = BuildTextureTransfer(image, binding, TransferDirection::Download);
	transfer.valid   = transfer.texture.valid;
	return transfer;
}



void TextureCache::UploadImage(Image& image, Buffer& source, uint64_t source_offset) {
	const CpuCost::Phase cpu_phase_("Texture::Upload");
	uploaded_bytes_total.fetch_add(image.info.data.size, std::memory_order_relaxed);
	if (Common::FloorStats::Enabled()) {
		auto& floor = Common::FloorStats::Get();
		Common::FloorStats::Add(floor.tex_uploads, 1);
		Common::FloorStats::Add(floor.tex_upload_bytes, image.info.data.size);
	}
	MarkTextureOp(m_scheduler, 11u, image, image.depth_id ? m_slot_images[image.depth_id].info.data.address : 0);
	auto& destination = image.depth_id ? m_slot_images[image.depth_id] : image;
	const auto binding = image.depth_id ? BindingType::DepthTarget : UploadBinding(image);
	const auto  upload  = [&](std::vector<vk::BufferImageCopy>& copies, TileManager::Result linear) {
		for (auto& copy: copies) {
			copy.bufferOffset += linear.offset;
		}
		destination.Upload(copies, linear.buffer, linear.offset, linear.size);
	};

	if (binding != BindingType::DepthTarget) {
		const auto& info = image.info;
		auto transfer = BuildTextureTransfer(image, binding, TransferDirection::Upload);
		if (!transfer.valid) {
			EXIT("TextureCache: invalid texture upload: binding=%u addr=0x%016" PRIx64
			     " size=0x%016" PRIx64 " format=%u tile=%u family=%u extent=%ux%ux%u "
			     "pitch=%u levels=%u layers=%u samples=%u\n",
			     static_cast<uint32_t>(binding), info.data.address, info.data.size,
			     static_cast<uint32_t>(info.guest_format), static_cast<uint32_t>(info.tile_mode),
			     static_cast<uint32_t>(transfer.layout.surface.texture.block.family), info.extent.width,
			     info.extent.height, info.extent.depth, info.pitch, info.resources.levels,
			     info.resources.layers, info.samples);
		}
		TileManager::Result linear {source.Handle(), source_offset, info.data.size};
		if (!transfer.tiles.empty()) {
			linear = m_tiler.Detile(source.Handle(), source_offset, info.data.size,
			                        transfer.LinearSize(), transfer.tiles, transfer.color_transform);
		} else if (transfer.color_transform != ColorTransform::None) {
			linear = m_tiler.TransformColor(linear, transfer.color_transform, true);
		}
		upload(transfer.regions, linear);
		return;
	}

	// The stencil plane has its own row pitch and shares the native image
	// with the depth plane.
	auto info = destination.info;
	if (image.depth_id) {
		info.data            = image.info.data;
		info.resources       = {image.stencil_subresources.level_count,
		                        image.stencil_subresources.layer_count};
		info.guest_format    = Prospero::BufferFormat::k8UInt;
		info.bytes_per_block = 1;
		if (info.IsTiled()) info.pitch = TileGetDepthPitch(info.extent.width, 1, 0);
	}
	if (info.samples != 1 || destination.backing.samples != 1 ||
	    info.resources.layers == 0 || info.data.size % info.resources.layers != 0 ||
	    Prospero::NumBytesPerElement(info.guest_format) != info.bytes_per_block) {
		EXIT("TextureCache: invalid depth upload\n");
	}
	const auto          layers          = info.resources.layers;
	const auto          full_slice_size = info.data.size / layers;
	auto copies = BuildDepthCopies(info, full_slice_size, image.depth_id
	                                                        ? vk::ImageAspectFlagBits::eStencil
	                                                        : vk::ImageAspectFlagBits::eDepth);
	if (image.depth_id) {
		for (auto& copy: copies) {
			copy.imageSubresource.baseArrayLayer += image.stencil_subresources.base_layer;
		}
	}
	TileManager::Result linear {source.Handle(), source_offset, source.Size() - source_offset};
	if (info.IsTiled()) {
		const auto tiles = BuildDepthTiles(info);
		linear =
		    m_tiler.Detile(source.Handle(), source_offset, info.data.size, info.data.size, tiles);
	}
	const auto transfer_bytes = image.depth_id ? 1u : DepthAspectTransferBytes(info.pixel_format);
	if (transfer_bytes != info.bytes_per_block) {
		const uint64_t texels_per_slice = static_cast<uint64_t>(info.pitch) * info.extent.height;
		EXIT_NOT_IMPLEMENTED(info.bytes_per_block != sizeof(uint16_t) ||
		                     transfer_bytes != sizeof(uint32_t) || texels_per_slice > UINT32_MAX ||
		                     texels_per_slice > UINT64_MAX / transfer_bytes);
		const uint64_t transfer_slice = texels_per_slice * transfer_bytes;
		EXIT_NOT_IMPLEMENTED(transfer_slice > UINT64_MAX / layers);
		auto promoted = m_tiler.GetScratchBuffer(transfer_slice * layers, linear.buffer);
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

bool TextureCache::SameUploadSkip(Image& image) {
	constexpr uint64_t MaxBytes = 8ull * 1024 * 1024;
	const auto&        usage    = image.usage;
	const auto         size     = image.info.data.size;
	if (!SameSkipEnabled() || image.IsBufferModified() || image.depth_id || usage.render_target ||
	    usage.depth_target || usage.storage || usage.video_out || image.info.IsDepth() ||
	    size == 0 || size > MaxBytes ||
	    m_buffer_cache.IsRegionGpuModified(image.info.data.address, size)) {
		image.same_upload_state = 0;
		return false;
	}
	if (image.same_upload_state == 0) {
		image.same_upload_state = 1; // first upload: not hashed
		return false;
	}
	thread_local std::vector<uint8_t> scratch;
	scratch.resize(static_cast<size_t>(size));
	if (!Libs::LibKernel::Memory::TryReadBacking(image.info.data.address, scratch.data(), size) &&
	    !Libs::LibKernel::Memory::TryReadSparseBacking(image.info.data.address, scratch.data(), size)) {
		image.same_upload_state = 1;
		return false;
	}
	const auto hash = XXH3_64bits(scratch.data(), static_cast<size_t>(size));
	auto&      counters = GetSameSkip();
	counters.hashed.fetch_add(1, std::memory_order_relaxed);
	const bool same = image.same_upload_state == 2 && image.same_upload_hash == hash;
	image.same_upload_hash  = hash;
	image.same_upload_state = 2;
	if (same) {
		counters.skipped.fetch_add(1, std::memory_order_relaxed);
		counters.skipped_bytes.fetch_add(size, std::memory_order_relaxed);
	}
	const auto now = std::chrono::duration_cast<std::chrono::nanoseconds>(
	                     std::chrono::steady_clock::now().time_since_epoch())
	                     .count();
	auto last = counters.last_report_ns.load(std::memory_order_relaxed);
	if (now - last > 10'000'000'000LL &&
	    counters.last_report_ns.compare_exchange_strong(last, now, std::memory_order_relaxed)) {
		std::fprintf(stderr, "[tex-same] KYTY_TEX_SAME_SKIP: hashed %llu, skipped %llu (%.1f MB) since start\n",
		             static_cast<unsigned long long>(counters.hashed.load()),
		             static_cast<unsigned long long>(counters.skipped.load()),
		             static_cast<double>(counters.skipped_bytes.load()) / (1024.0 * 1024.0));
	}
	return same;
}

void TextureCache::InitializeImage(ImageId id) {
	auto& image = m_slot_images[id];
	if (image.info.data.Empty()) {
		return;
	}
	TrackImage(id);
	if (image.info.metadata.compression != VideoOutCompression::Uncompressed) {
		if (image.IsCpuDirty()) {
			image.RefreshComplete();
		}
		return;
	}
	if (image.info.samples > 1) {
		return;
	}
	bool upload = image.IsBufferModified() || image.IsCpuDirty();
	if (upload && SameUploadSkip(image)) {
		upload = false;
	}
	if (upload) {
		Common::FloorStats::ScopedNs upload_ns_(Common::FloorStats::Get().tex_upload_ns);
		Buffer*  source        = nullptr;
		uint64_t source_offset = 0;
		{
			// The guest's bytes into the staging ring (a copy of the whole texture on this thread).
			const CpuCost::Phase source_phase_("Texture::Source");
			std::tie(source, source_offset) =
			    m_buffer_cache.ObtainBufferForImage(image.info.data.address, image.info.data.size);
		}
		if (source == nullptr) {
			EXIT("TextureCache: failed to obtain image upload source\n");
		}
		if (TexUploadStatsEnabled()) {
			// As ObtainBufferForImage chose: guest bytes, or a buffer a shader wrote.
			GetTexUploadStats().Note(image.info.data.address, image.info.data.size, reinterpret_cast<uintptr_t>(&image),
			                         m_buffer_cache.IsRegionGpuModified(image.info.data.address, image.info.data.size));
		}
		UploadImage(image, *source, source_offset);
		image.ClearBufferModified();
		if (PadIcons::Enabled() || PadIcons::DumpEnabled()) {
			PadIconsAfterUpload(id); // (iconos-xbox) the game's own bytes are on the image now
		}
	}
	if (image.IsCpuDirty()) {
		image.RefreshComplete();
	}
}

// (iconos-xbox) See padIcons.h. A small 2D texture just uploaded from the guest: hashed; a button icon of the table
// gets the Xbox drawing when the Xbox icons are wanted; KYTY_WOLV_ICON_DUMP queues a copy of it for the table.
void TextureCache::PadIconsAfterUpload(ImageId id) {
	auto&       image = m_slot_images[id];
	const auto& info  = image.info;
	const auto  w = info.extent.width, h = info.extent.height;
	// Up to 1024: the button icons. Up to 2048 (16 MB) only for a dump run or when the table has the pad picture of
	// Opciones -> Controles (a big texture: the dump of <=512 never had it), so normal play hashes nothing more.
	// Over 1024 only for a dump run or at the pad picture's own size (1477x831): nothing else big is hashed in play.
	const bool big = PadIcons::DumpEnabled() || (PadIcons::Enabled() && std::max(w, h) > 1024u && PadIcons::LargeSize(w, h));
	if (info.IsDepth() || info.extent.depth > 1 || info.samples != 1 || w < 8 || h < 8 ||
	    std::max(w, h) > (big ? 2048u : 1024u) || info.data.size == 0 || info.data.size > (big ? (16ull << 20u) : (4ull << 20u))) {
		return;
	}
	thread_local std::vector<uint8_t> guest;
	guest.resize(static_cast<size_t>(info.data.size));
	if (!Libs::LibKernel::Memory::TryReadBacking(info.data.address, guest.data(), guest.size())) {
		return;
	}
	uint64_t hash = XXH3_64bits(guest.data(), guest.size());
	if (std::max(w, h) > 1024u && PadIcons::Enabled() && !Weave::OffGpuThread()) { // wolv-weave-b (2e): diag.; (iconos-xbox) diagnosis: once per texture of the pad's size
		static std::mutex                   m;
		static std::unordered_set<uint64_t> seen;
		std::scoped_lock                    lock {m};
		if (seen.size() < 16 && seen.insert(hash).second) {
			std::fprintf(stderr, "[iconos-xbox] visto pad candidato %016llx %ux%u fmt %d bytes %llu\n",
			             static_cast<unsigned long long>(hash), w, h, static_cast<int>(info.pixel_format),
			             static_cast<unsigned long long>(info.data.size));
		}
	}
	if (PadIcons::DumpEnabled() && std::max(w, h) <= 2048 && PadIcons::FormatSupported(info.pixel_format) &&
	    m_pad_icon_dumps.size() < 256 && PadIcons::DumpFirstSeen(hash)) {
		const uint64_t bytes = PadIcons::LevelBytes(info.pixel_format, w, h, w);
		PadIconDump    dump {id, hash,
                          std::make_unique<Buffer>(m_graphics, m_scheduler, MemoryUsage::Download, 0,
                                                   vk::BufferUsageFlagBits::eTransferDst, bytes),
                          bytes, 0};
		vk::BufferImageCopy region {};
		region.imageSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
		region.imageExtent      = vk::Extent3D {w, h, 1};
		image.Download(std::span {&region, 1}, dump.buffer->Handle(), 0, bytes);
		dump.tick = m_scheduler.CurrentTick();
		m_pad_icon_dumps.push_back(std::move(dump));
	}
	if (!PadIcons::Enabled()) {
		return;
	}
	const auto* entries = PadIcons::Lookup(hash);
	if (entries == nullptr) {
		// The pad picture by exact size + format (only one 1477x831 RGBA8 in the game): another hash (padding of the
		// tiled data, another build of the archive) still gets the Xbox drawing.
		uint64_t pad_hash = 0;
		if ((entries = PadIcons::PadBySize(w, h, info.pixel_format, &pad_hash)) != nullptr) {
			hash = pad_hash;
		}
	}
	if (entries == nullptr || !PadIcons::FormatSupported(info.pixel_format)) {
		m_pad_icons.erase(id.index);
		return;
	}
	auto& rec   = m_pad_icons[id.index];
	rec         = {id, hash, info.data.address, 0};
	if (const int set = PadIcons::WantSet(); set != 0 && PadIconsWrite(id, set)) {
		rec.shown = set;
	}
}

// WantXbox changed since the last check: every recorded texture (icons and pad) gets the other set now, without
// waiting for the game to upload or bind it again. One bool compare per FindTexture otherwise.
void TextureCache::PadIconsSyncAll() {
	const int want = PadIcons::WantSet();
	if (want == m_pad_want) {
		return;
	}
	m_pad_want = want;
	for (auto it = m_pad_icons.begin(); it != m_pad_icons.end();) {
		auto* image = m_slot_images.try_get(it->second.id);
		if (image == nullptr || image->info.data.address != it->second.address) {
			it = m_pad_icons.erase(it);
			continue;
		}
		if (want != it->second.shown && PadIconsWrite(it->second.id, want)) {
			it->second.shown = want;
		}
		++it;
	}
}

// On each bind of a recorded icon: the Tipo de mando or the pad changed -> the other set, in caliente.
void TextureCache::PadIconsOnBind(ImageId id) {
	const auto it = m_pad_icons.find(id.index);
	if (it == m_pad_icons.end()) {
		return;
	}
	auto* image = m_slot_images.try_get(id);
	if (image == nullptr || image->info.data.address != it->second.address) {
		m_pad_icons.erase(it); // the slot holds another image now
		return;
	}
	const int want = PadIcons::WantSet();
	if (want != it->second.shown && PadIconsWrite(id, want)) {
		it->second.shown = want;
	}
}

bool TextureCache::PadIconsWrite(ImageId id, int set) {
	auto& image = m_slot_images[id];
	OffloadGuard(image); // [tex-offload] iconos del port escritos en la imagen
	if (set == 0) { // the game's own bytes again
		auto [source, offset] = m_buffer_cache.ObtainBufferForImage(image.info.data.address, image.info.data.size);
		if (source == nullptr) {
			return false;
		}
		UploadImage(image, *source, offset);
		return true;
	}
	const auto* entries = PadIcons::Lookup(m_pad_icons[id.index].hash);
	if (entries == nullptr) {
		return false;
	}
	const auto& info   = image.info;
	const auto  levels = std::max<uint32_t>(info.resources.levels, 1u);
	const auto  layers = std::max<uint32_t>(info.resources.layers, 1u);
	std::vector<vk::BufferImageCopy> copies;
	std::vector<uint64_t>            offsets;
	uint64_t                         total = 0;
	for (uint32_t level = 0; level < levels; level++) {
		const uint32_t lw = std::max(info.extent.width >> level, 1u), lh = std::max(info.extent.height >> level, 1u);
		const uint64_t bytes = PadIcons::LevelBytes(info.pixel_format, lw, lh, lw);
		vk::BufferImageCopy copy {};
		copy.bufferOffset     = total;
		copy.imageSubresource = {vk::ImageAspectFlagBits::eColor, level, 0, layers};
		copy.imageExtent      = vk::Extent3D {lw, lh, 1};
		copies.push_back(copy);
		offsets.push_back(total);
		total += (bytes * layers + 15) & ~uint64_t {15};
	}
	auto staging = std::make_unique<Buffer>(m_graphics, m_scheduler, MemoryUsage::Upload, 0,
	                                        vk::BufferUsageFlagBits::eTransferSrc, total);
	auto* base = staging->Mapped().data();
	for (uint32_t level = 0; level < levels; level++) {
		const uint32_t lw = std::max(info.extent.width >> level, 1u), lh = std::max(info.extent.height >> level, 1u);
		const uint64_t bytes = PadIcons::LevelBytes(info.pixel_format, lw, lh, lw);
		uint8_t*       dst   = base + offsets[level];
		PadIcons::Render(*entries, info.pixel_format, lw, lh, lw, 1u << level, 1u << level, dst, set);
		for (uint32_t layer = 1; layer < layers; layer++) {
			std::memcpy(dst + bytes * layer, dst, bytes);
		}
	}
	staging->Flush(0, total);
	image.Upload(copies, staging->Handle(), 0, total);
	PadIcons::LogReplaced(m_pad_icons[id.index].hash, *entries);
	m_scheduler.DeferOperation([owner = std::move(staging)]() mutable { owner.reset(); });
	return true;
}

void TextureCache::PadIconsPollDumps() {
	for (auto it = m_pad_icon_dumps.begin(); it != m_pad_icon_dumps.end();) {
		if (!m_scheduler.IsFree(it->tick)) {
			++it;
			continue;
		}
		if (auto* image = m_slot_images.try_get(it->id); image != nullptr) {
			const auto& info = image->info;
			it->buffer->Invalidate(0, it->bytes);
			PadIcons::DumpWrite(it->hash, info.extent.width, info.extent.height, info.resources.levels,
			                    info.resources.layers, info.pixel_format, static_cast<uint32_t>(info.guest_format),
			                    static_cast<uint32_t>(info.tile_mode), it->buffer->Mapped().data(), it->bytes,
			                    info.extent.width);
		}
		it = m_pad_icon_dumps.erase(it);
	}
}

void TextureCache::MaterializeColorClear(ImageId id, const ImageDesc& desc,
                                       uint32_t metadata_base_layer) {
	if (desc.info.metadata.kind != ImageMetadataKind::Dcc &&
	    desc.info.metadata.kind != ImageMetadataKind::Cmask) {
		return;
	}
	const auto range        = desc.info.metadata.range;
	const auto current_tick = m_scheduler.CurrentTick();
	const auto layers       = desc.info.TransferLayers();
	const auto& view           = desc.view_info;
	const bool  volume_texture = desc.info.IsVolume() && view.type == vk::ImageViewType::e3D;
	const auto  first          = volume_texture ? 0u : metadata_base_layer;
	const auto  image_first    = volume_texture ? 0u : view.base_layer;
	const auto  count          = volume_texture ? desc.info.extent.depth : view.layer_count;
	{
		std::scoped_lock lock {m_lock};
		auto& image         = m_slot_images[id];
		image.info.metadata = desc.info.metadata;
		// Native color metadata must not retain a reused HTile/CMask/FMask clear flag.
		if (m_surface_metas.erase(range.address) != 0) NoteMetaSetChanged();
		if (range.size == 0 || desc.info.resources.levels != 1) {
			return;
		}
		// A fast-clear stamps the whole DCC metadata range with one uniform code; an ordinary
		// draw also touches these bytes (per-block compression state) but leaves a mixed
		// pattern, so it never passes the all-same-code check below -- yet it re-marks the range
		// GPU-dirty just the same, so gating purely on that flag re-triggers the synchronous
		// readback on every draw to an already-bound render target. Gate on the scheduler tick
		// instead: within one still-unsubmitted recording no GPU write can land in guest memory
		// after the first check, so a later FindImage for the same slices of the same image
		// this tick is redundant. Other slices of the image (another layer or face) keep their
		// own check, a CPU store to the metadata (a guest-side clear) is caught through the
		// tracker below, and a real re-clear in a later recording still gets caught, since the
		// tick will have advanced.
		const bool already_resolved_this_tick =
		    image.dcc_clear_checked_tick == current_tick &&
		    image.dcc_clear_checked_first == first && image.dcc_clear_checked_count == count;
		image.dcc_clear_checked_tick  = current_tick;
		image.dcc_clear_checked_first = first;
		image.dcc_clear_checked_count = count;
		if (already_resolved_this_tick &&
		    !m_buffer_cache.IsRegionCpuModified(range.address, range.size)) {
			return;
		}
	}
	// These one-mip surfaces use complete 4 KiB color metadata blocks.
	constexpr uint64_t MetadataBlockSize = 0x1000;
	if (!range.Valid() || range.address % MetadataBlockSize != 0 || layers == 0 ||
	    range.size % layers != 0 || (range.size / layers) % MetadataBlockSize != 0) {
		EXIT("TextureCache: color metadata slices must contain aligned 4 KiB blocks\n");
	}
	if (first >= layers || count > layers - first) {
		EXIT("TextureCache: color view exceeds its native metadata slices\n");
	}
	// Finish native metadata writes before reading backing bytes. This can submit the scheduler,
	// so discovery runs before final draw uploads and never holds the texture lock across it.
	if (m_buffer_cache.IsRegionGpuModified(range.address, range.size)) {
		KYTY_PROFILER_BLOCK("ReadMemory: color metadata");
		m_buffer_cache.ReadMemory(range.address, range.size, false);
	}
	const auto slice_size = range.size / layers;
	for (uint32_t slice = 0; slice < count; slice++) {
		const auto address = range.address + slice_size * (first + slice);
		uint8_t code = 0;
		if (!LibKernel::Memory::TryReadBacking(address, &code, sizeof(code))) {
			EXIT("TextureCache: failed to read color metadata backing\n");
		}
		vk::ClearValue clear {};
		if (!DecodeColorClear(desc, code, clear.color)) {
			continue;
		}
		std::vector<uint8_t> bytes(slice_size);
		if (!LibKernel::Memory::TryReadBacking(address, bytes.data(), bytes.size())) {
			EXIT("TextureCache: failed to read color metadata slice\n");
		}
		if (!std::all_of(bytes.begin(), bytes.end(), [code](uint8_t byte) { return byte == code; })) {
			continue;
		}
		{
			std::scoped_lock lock {m_lock};
			ClearImage(m_scheduler.Current(), id, view.format,
			           {vk::ImageAspectFlagBits::eColor, view.base_level, view.level_count,
			            image_first + slice, 1}, clear);
		}
		// Publish the conversion's expanded keys without treating them as guest writes
		// to overlapping image data. Invalidate the buffer before updating its backing.
		if (desc.type != BindingType::VideoOut) {
			std::fill(bytes.begin(), bytes.end(), uint8_t {0xff});
			m_buffer_cache.InvalidateMemory(address, slice_size);
			LibKernel::Memory::WriteBacking(address, bytes.data(), bytes.size());
		}
	}
}

void TextureCache::RefreshImage(ImageId id) {
	const CpuCost::Phase cpu_phase_("Texture::Refresh");
	auto& image = m_slot_images[id];
	if (image.depth_id &&
	    (m_slot_images[image.depth_id].info.metadata.stencil_compressed ||
	     m_slot_images[image.depth_id].info.samples != 1)) {
		return;
	}
	TrackImage(id);
	if (image.IsMaybeCpuDirty()) {
		const CpuCost::Phase hash_phase_("Texture::Hash");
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
	InitializeImage(id);
}

ImageId TextureCache::AssociateStencil(ImageId depth_id, GuestRange stencil) {
	if (!stencil.Valid()) {
		EXIT("TextureCache: invalid stencil association range\n");
	}
	auto& depth = m_slot_images[depth_id];
	if (!depth.info.IsDepth() || !depth.info.HasStencil()) {
		EXIT("TextureCache: stencil association requires a depth/stencil image\n");
	}

	ImageId association {};
	for (const auto id: FindImagesInRegion(stencil.address, stencil.size, false)) {
		const auto owner = m_slot_images.try_get(id);
		// v395 (11-11, mac_v393_1, the upgrade menu): only an existing stencil association is
		// reused. A color image of the same range and extent (the game also draws a 1024x1024
		// RGBA8 target in that memory) was taken over: it got a depth_id, and the next color
		// draw found it and exited ("color target changed after render-state discovery",
		// [rt-rediscover] ... depth_id 538, fmt 37).
		if (owner != nullptr && owner->depth_id && owner->info.data == stencil &&
		    owner->info.extent == depth.info.extent) {
			association = id;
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
	record.depth_id             = depth_id;
	record.stencil_subresources = depth.stencil_subresources;
	return association;
}

// wolv-weave-b (2b): el emparejamiento exacto de FindImage (lecturas de stencil por su imagen de profundidad, luego la
// ultima candidata con el mismo respaldo), sacado tal cual para FindImageNoCreate. Caller holds m_lock.
ImageId TextureCache::MatchExistingImage(const ImageDesc& desc, bool exact_format, const ImageIds& candidates) const {
	ImageId result {};
	if (desc.type == BindingType::Texture &&
	    (StencilReadFormat(desc.info.pixel_format) || StencilReadFormat(desc.view_info.format))) {
		for (const auto id: candidates) {
			const auto& image = m_slot_images[id];
			if (image.depth_id && image.registered && image.info.data == desc.info.data) {
				result = id;
			}
		}
	}
	for (const auto id: candidates) {
		if (result && m_slot_images[result].depth_id) {
			break; // the stencil read found its association above
		}
		const auto& image = m_slot_images[id];
		// v395/v397: a stencil association is reached through its depth image (the stencil-format
		// read above), never as a color target, storage image, video-out surface or color texture.
		if (image.depth_id) {
			continue;
		}
		if (SameBacking(image.info, desc.info, exact_format)) {
			result = id;
		}
	}
	return result;
}

// wolv-weave-b (2b): FindImage de un worker del weave: solo la imagen que FindImage encontraria por emparejamiento
// exacto y devolveria tal cual. Todo lo que FindImage crearia, liberaria, ampliaria o escribiria es un fallo con motivo
// (la parcela se desconfia y la hace el hilo GPU): imagen nula, solapada (ResolveOverlap), alias viejo, menos recursos,
// formato exacto distinto, metadatos DCC/CMASK (MaterializeColorClear escribe), video-out comprimido, tex-offload.
// No toca la imagen: su uso (tick y LRU) lo hace el hilo GPU al empalmar (TouchSpeculated). Toma m_lock solo para leer.
// ---- wolv-weave-b (18-12f) solo weave
// (18/12 f) Las "imagen-no-creada": uso, tamano y formato (contadores relajados, cualquier hilo).
namespace {
std::array<std::atomic<uint64_t>, 5>   g_absent_type {};
std::array<std::atomic<uint64_t>, 3>   g_absent_size {};
std::array<std::atomic<uint64_t>, 256> g_absent_format {};
void WeaveNoteAbsent(const TextureCache::ImageDesc& desc) noexcept {
	g_absent_type[std::min<size_t>(static_cast<size_t>(desc.type), 4)].fetch_add(1, std::memory_order_relaxed);
	const uint64_t size = desc.info.data.size;
	g_absent_size[size < (1u << 20u) ? 0 : size < (16u << 20u) ? 1 : 2].fetch_add(1, std::memory_order_relaxed);
	g_absent_format[static_cast<size_t>(desc.info.pixel_format) & 0xffu].fetch_add(1, std::memory_order_relaxed);
}
} // namespace

std::string TextureCache::WeaveAbsentReport() {
	constexpr const char* types[] = {"textura", "storage", "color", "profundidad", "video-out"};
	std::string out;
	char        item[96];
	for (size_t i = 0; i < 5; i++)
		if (const uint64_t n = g_absent_type[i].exchange(0, std::memory_order_relaxed); n != 0) {
			std::snprintf(item, sizeof(item), "%s%s %llu", out.empty() ? "" : ", ", types[i], static_cast<unsigned long long>(n));
			out += item;
		}
	if (out.empty()) out = "-";
	uint64_t sizes[3];
	for (size_t i = 0; i < 3; i++) sizes[i] = g_absent_size[i].exchange(0, std::memory_order_relaxed);
	std::snprintf(item, sizeof(item), "; tamano <1 MiB %llu, <16 MiB %llu, mas %llu; formatos:",
	              static_cast<unsigned long long>(sizes[0]), static_cast<unsigned long long>(sizes[1]),
	              static_cast<unsigned long long>(sizes[2]));
	out += item;
	std::array<std::pair<uint64_t, size_t>, 256> formats {};
	for (size_t i = 0; i < 256; i++) formats[i] = {g_absent_format[i].exchange(0, std::memory_order_relaxed), i};
	std::partial_sort(formats.begin(), formats.begin() + 3, formats.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
	for (size_t i = 0; i < 3 && formats[i].first != 0; i++) {
		std::snprintf(item, sizeof(item), " %zu x%llu", formats[i].second, static_cast<unsigned long long>(formats[i].first));
		out += item;
	}
	return out;
}

// ---- fin (18-12f)

ImageId TextureCache::FindImageNoCreate(const ImageDesc& desc, bool exact_format, WeaveImageMiss& miss) {
	miss = WeaveImageMiss::None;
	if (desc.info.data.Empty()) {
		// ---- wolv-weave-b (2f-b) solo weave
		// La imagen nula (direccion 0: GetNullImage) que el hilo GPU ya creo en un draw anterior para este formato y
		// tipo, tal cual (solo se lee el mapa bajo m_lock; nunca se borra de el). Si aun no existe, falla.
		{
			std::scoped_lock lock {m_lock};
			const auto       found = m_null_images.find(std::pair {desc.info.pixel_format, desc.info.type});
			if (found != m_null_images.end() && m_slot_images.try_get(found->second) != nullptr) return found->second;
		}
		// ---- fin (2f-b)
		miss = WeaveImageMiss::Null;
		return {};
	}
	if (desc.info.metadata.kind == ImageMetadataKind::Dcc || desc.info.metadata.kind == ImageMetadataKind::Cmask) {
		miss = WeaveImageMiss::Metadata;
		return {};
	}
	if (desc.type == BindingType::VideoOut) {
		miss = WeaveImageMiss::VideoOut;
		return {};
	}
	std::scoped_lock lock {m_lock};
	const auto candidates = FindImagesInRegion(desc.info.data.address, desc.info.data.size, false);
	const auto result     = MatchExistingImage(desc, exact_format, candidates);
	if (!result) {
		miss = WeaveImageMiss::Absent;
		// ---- wolv-weave-b (18-12f) solo weave
		if (!t_weave_recheck) WeaveNoteAbsent(desc); // (18/12 f; wolv-weave-d: no la repeticion del hilo GPU)
		// ---- fin (18-12f)
		return {};
	}
	const auto& resolved = m_slot_images[result];
	// Como FindImage: un alias viejo solo cambia el resultado con KYTY_ALIAS_REFRESH=1 (lo libera); sin el, FindImage lo
	// devuelve igual (solo lo cuenta en [alias-stale], que el worker no cuenta).
	static const bool alias_refresh = [] {
		const char* value = std::getenv("KYTY_ALIAS_REFRESH");
		return value != nullptr && value[0] == '1';
	}();
	if (alias_refresh && AliasAgeByFrames() && !resolved.alias_owner && !resolved.depth_id) {
		for (const auto id: candidates) {
			if (id == result) {
				continue;
			}
			const auto* other = m_slot_images.try_get(id);
			if (other != nullptr && other->alias_owner && other->registered && !other->depth_id &&
			    other->IsGpuModified()) {
				miss = WeaveImageMiss::StaleAlias;
				return {};
			}
		}
	}
	const bool stencil_read = resolved.depth_id && desc.type == BindingType::Texture &&
	                          (StencilReadFormat(desc.info.pixel_format) || StencilReadFormat(desc.view_info.format));
	if (!stencil_read && exact_format && resolved.info.pixel_format != desc.info.pixel_format) {
		miss = WeaveImageMiss::Format;
		return {};
	}
	if (!stencil_read && resolved.info.resources < desc.info.resources) {
		miss = WeaveImageMiss::Resources;
		return {};
	}
	if (resolved.offload_state != 0) {
		miss = WeaveImageMiss::Offload;
		return {};
	}
	return result;
}

ImageId TextureCache::FindImage(ImageDesc& desc, bool exact_format) {
	// wolv-weave-b (2f): a weave worker takes what FindImageNoCreate finds, or its draw is cut (Weave::Refused).
	if (Weave::OffGpuThread()) [[unlikely]] {
		ValidateImageDesc(desc);
		WeaveImageMiss miss = WeaveImageMiss::None;
		const auto     id   = FindImageNoCreate(desc, exact_format, miss);
		if (miss != WeaveImageMiss::None) Weave::Refuse(WeaveImageMissName(miss));
		WeaveNoteImageLookup(desc, exact_format, id, WeaveLookupOffRange(desc, id)); // (wolv-weave-d: el empalme la repite)
		return id;
	}
	const CpuCost::Phase cpu_phase_("FindImage");
	auto& command = m_scheduler.Current();
	if (command.IsInvalid()) {
		EXIT("TextureCache: image lookup requires a valid command buffer\n");
	}
	ValidateImageDesc(desc);
	if (desc.info.data.Empty()) {
		std::scoped_lock lock {m_lock};
		return GetNullImage(desc);
	}
	const auto metadata_base_layer = desc.view_info.base_layer;

	ImageId result {};
	{
		std::scoped_lock lock {m_lock};
		const auto       candidates =
		    FindImagesInRegion(desc.info.data.address, desc.info.data.size, false);

		// v396 (11-11, mac_v395_1, the upgrade menu): a texture of exactly a stencil association's
		// range is the stencil plane read through its depth image (FindResolvedTexture). With v395's
		// separate association record the read resolved to the depth image itself and exited
		// ("unsupported sampled depth image ... image_format=130 view_format=13", an R8_UINT read of
		// the D32S8 image's stencil memory).
		// Only a stencil-format read (v397, 11-11 mac_v396_1: an RGBA8 read of the same memory, the
		// color target the game draws there, was sent to the D32S8 image: "invalid image view:
		// image_format=130 view_format=37").
		const auto stencil_format = StencilReadFormat;
		// wolv-weave-b (2b): el emparejamiento exacto, compartido con FindImageNoCreate (mismo codigo, sin cambio).
		result = MatchExistingImage(desc, exact_format, candidates);

		// An alias that frame aging keeps alive next to the alias that wrote its memory last
		// (CommitGpuWrite's owner) holds the bytes of its own last write, not the owner's: on the
		// console the read sees the owner's bytes. KYTY_ALIAS_REFRESH=1 drops the stale alias and
		// resolves the read as if it had been freed (the tick rule's outcome). With
		// KYTY_FRAME_SKIPS=1 such reads are counted per flip ([alias-stale]) either way.
		ImageId freed_alias {};
		if (result && AliasAgeByFrames() && !m_slot_images[result].alias_owner &&
		    !m_slot_images[result].depth_id) {
			bool stale = false;
			for (const auto id: candidates) {
				if (id == result) {
					continue;
				}
				const auto* other = m_slot_images.try_get(id);
				if (other != nullptr && other->alias_owner && other->registered && !other->depth_id &&
				    other->IsGpuModified()) {
					stale = true;
					break;
				}
			}
			if (stale) {
				static const bool refresh = [] {
					const char* value = std::getenv("KYTY_ALIAS_REFRESH");
					return value != nullptr && value[0] == '1';
				}();
				static std::atomic<uint64_t> stale_reads {0};
				stale_reads.fetch_add(1, std::memory_order_relaxed);
				// wolv-weave-b (2e): last_flip/in_flip follow the GPU thread's flips in order: a worker stays out.
				if (Common::FrameSkips::Enabled() && !Weave::KeepsOut("flip-alias")) {
					static uint64_t last_flip = ~uint64_t {0};
					static uint64_t in_flip   = 0;
					const auto      flip      = Common::FrameSkips::g_flip.load(std::memory_order_relaxed);
					if (flip != last_flip) {
						last_flip = flip;
						in_flip   = 0;
					}
					if (in_flip++ < 4) {
						std::fprintf(stderr,
						             "[alias-stale] flip=%llu image 0x%llx+0x%llx %ux%u fmt=%u type=%u refresh=%d\n",
						             static_cast<unsigned long long>(flip),
						             static_cast<unsigned long long>(desc.info.data.address),
						             static_cast<unsigned long long>(desc.info.data.size),
						             desc.info.extent.width, desc.info.extent.height,
						             static_cast<unsigned>(desc.info.pixel_format),
						             static_cast<unsigned>(desc.type), refresh ? 1 : 0);
					}
				}
				if (refresh) {
					FreeImage(result);
					freed_alias = result;
					result      = {};
				}
			}
		}

		int32_t view_mip   = -1;
		int32_t view_layer = -1;
		if (!result) {
			for (const auto candidate: candidates) {
				if (candidate == freed_alias) {
					continue;
				}
				if (const auto* other = m_slot_images.try_get(candidate); other != nullptr && other->depth_id) {
					continue; // v397: see above
				}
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
			// v396: a stencil read keeps its association (the depth image holds the plane).
			const bool stencil_read = resolved.depth_id && desc.type == BindingType::Texture &&
			                          (stencil_format(desc.info.pixel_format) || stencil_format(desc.view_info.format));
			if (stencil_read) {
			} else if (exact_format && resolved.info.pixel_format != desc.info.pixel_format) {
				result = {};
			} else if (resolved.info.resources < desc.info.resources) {
				FreeImage(result);
				result = {};
			}
		}
		if (!result) {
			result         = InsertImage(desc.info);
			auto& inserted = m_slot_images[result];
			if (m_buffer_cache.HasGpuDirtyBytes(inserted.info.data.address,
			                                    inserted.info.data.size)) {
				inserted.MarkBufferModified();
			}
		}
		auto& image = m_slot_images[result];
		if (view_mip >= 0) {
			desc.view_info.base_level = static_cast<uint32_t>(view_mip);
		}
		if (view_layer >= 0) {
			desc.view_info.base_layer = static_cast<uint32_t>(view_layer);
		}
		image.tick_accessed_last = m_scheduler.CurrentTick();
		TouchImage(image);
	}
	MaterializeColorClear(result, desc, metadata_base_layer);
	if (desc.type == BindingType::VideoOut &&
	    desc.info.metadata.compression != VideoOutCompression::Uncompressed) {
		std::scoped_lock lock {m_lock};
		const auto& image = m_slot_images[result];
		const bool guest_dirty = image.IsBufferModified() || image.IsCpuDirty();
		const bool native_current =
		    (image.usage.render_target || image.IsGpuModified()) && !guest_dirty;
		if (!native_current) {
			EXIT("TextureCache: compressed video-out read requires clean native GPU "
			     "contents\n");
		}
	}
	return result;
}

void TextureCache::UpdateImage(ImageId id) {
	std::scoped_lock lock {m_lock};
	auto&            image = m_slot_images[id];
	TouchImage(image);
	RefreshImage(id);
}

ImageId TextureCache::FindImageFromRange(uint64_t address, uint64_t size, bool ensure_valid) {
	if (!GuestRange {address, size}.Valid()) {
		return {};
	}
	std::scoped_lock lock {m_lock};
	ImageIds         matches;
	// Only an image that starts at the address qualifies, and it covers that byte: one page to
	// query instead of every page of the range (a multi-megabyte texel buffer on every draw).
	for (const auto id: FindImagesInRegion(address, 1, false)) {
		auto owner = m_slot_images.try_get(id);
		if (owner == nullptr || owner->info.data.address != address) {
			continue;
		}
		if (ensure_valid && owner->depth_id) {
			owner = m_slot_images.try_get(owner->depth_id);
		}
		if (owner == nullptr || (ensure_valid && !owner->SafeToDownload())) {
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

void TextureCache::BeginTextureDump(uint64_t frame) {
	std::scoped_lock lock {m_lock};
	if (m_dump_frame == UINT64_MAX) {
		m_dump_frame         = frame + 1;
		m_dump_wait_bindless = true;
	}
}

void TextureCache::AddTextureDumpImages(std::span<const ImageId> ids) {
	std::scoped_lock lock {m_lock};
	for (const auto id: ids) {
		if (std::find(m_dump_ids.begin(), m_dump_ids.end(), id) == m_dump_ids.end()) {
			m_dump_ids.push_back(id);
		}
	}
	m_dump_wait_bindless = false;
}

void TextureCache::DumpTextureNote(ImageId id) {
	if (m_dump_done || m_dump_frame == UINT64_MAX || Weave::OffGpuThread()) { // wolv-weave-b (2e): diagnostico, no en un worker
		return;
	}
	const auto frame = m_graphics.presented_frames.load(std::memory_order_relaxed);
	if (frame == m_dump_frame) {
		if (std::find(m_dump_ids.begin(), m_dump_ids.end(), id) == m_dump_ids.end()) {
			m_dump_ids.push_back(id);
		}
		return;
	}
	if (frame < m_dump_frame || m_dump_wait_bindless) {
		return;
	}
	if (m_dumps.empty() && !m_dump_ids.empty()) {
		// Record the copies; they land with the GPU's progress, no wait here.
		uint64_t total = 0;
		for (const auto dump_id: m_dump_ids) {
			auto* image = m_slot_images.try_get(dump_id);
			if (image == nullptr || m_dumps.size() >= 1500 || total >= (1ull << 30u)) {
				continue;
			}
			// Material textures only: block-compressed, 512 or more on a side.
			if (std::max(image->info.extent.width, image->info.extent.height) < 512 ||
			    !image->info.IsBlock()) {
				continue;
			}
			const auto& info = image->info;
			const auto  w = info.extent.width, h = info.extent.height;
			const auto  format = info.pixel_format;
			const bool  depth  = format == vk::Format::eD16Unorm || format == vk::Format::eD32Sfloat ||
			                   format == vk::Format::eD24UnormS8Uint ||
			                   format == vk::Format::eD32SfloatS8Uint ||
			                   format == vk::Format::eD16UnormS8Uint || format == vk::Format::eS8Uint ||
			                   format == vk::Format::eX8D24UnormPack32;
			if (w < 16 || h < 16 || info.extent.depth > 1 || info.bytes_per_block == 0 || depth) {
				continue;
			}
			const uint64_t bytes = info.IsBlock()
			                           ? uint64_t {(w + 3u) / 4u} * ((h + 3u) / 4u) * info.bytes_per_block
			                           : uint64_t {w} * h * info.bytes_per_block;
			if (bytes > (96ull << 20u)) {
				continue;
			}
			TextureDump dump {dump_id,
			                  std::make_unique<Buffer>(m_graphics, m_scheduler, MemoryUsage::Download, 0,
			                                           vk::BufferUsageFlagBits::eTransferDst, bytes),
			                  bytes};
			vk::BufferImageCopy region {};
			region.imageSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
			region.imageExtent      = vk::Extent3D {w, h, 1};
			image->Download(std::span {&region, 1}, dump.buffer->Handle(), 0, bytes);
			m_dumps.push_back(std::move(dump));
			total += bytes;
		}
		m_dump_tick = m_scheduler.CurrentTick();
		std::fprintf(stderr, "[texdump] %zu textures sampled in frame %llu, %zu copies recorded\n",
		             m_dump_ids.size(), static_cast<unsigned long long>(m_dump_frame),
		             m_dumps.size());
		return;
	}
	if (m_dumps.empty() || !m_scheduler.IsFree(m_dump_tick)) {
		return;
	}
	static uint32_t dump_count = 0;
	const auto      dir = std::filesystem::path("_ShaderDump") / fmt::format("texdump_{}", dump_count++);
	std::error_code error;
	std::filesystem::create_directories(dir, error);
	FILE* index = std::fopen((dir / "index.txt").string().c_str(), "w");
	for (size_t i = 0; i < m_dumps.size(); i++) {
		auto&       dump  = m_dumps[i];
		auto*       image = m_slot_images.try_get(dump.id);
		dump.buffer->Invalidate(0, dump.bytes);
		const auto name = fmt::format("tex_{:04}.bin", i);
		if (FILE* file = std::fopen((dir / name).string().c_str(), "wb"); file != nullptr) {
			std::fwrite(dump.buffer->Mapped().data(), 1, dump.bytes, file);
			std::fclose(file);
		}
		if (index != nullptr && image != nullptr) {
			const auto& info = image->info;
			std::fprintf(index, "%s guest=0x%llx size=0x%llx w=%u h=%u mips=%u layers=%u fmt=%d tile=%u bpb=%u block=%d\n",
			             name.c_str(), static_cast<unsigned long long>(info.data.address),
			             static_cast<unsigned long long>(info.data.size), info.extent.width,
			             info.extent.height, info.resources.levels, info.resources.layers,
			             static_cast<int>(info.pixel_format), static_cast<uint32_t>(info.tile_mode),
			             info.bytes_per_block, info.IsBlock() ? 1 : 0);
		}
	}
	if (index != nullptr) {
		std::fclose(index);
	}
	std::fprintf(stderr, "[texdump] wrote %zu textures to %s\n", m_dumps.size(),
	             dir.string().c_str());
	m_dumps.clear();
	// Ready for the next trigger.
	m_dump_ids.clear();
	m_dump_frame = UINT64_MAX;
}

void TextureCache::WatchImageDump(ImageId id, uint64_t frame, const char* tag) {
	std::scoped_lock lock {m_lock};
	auto*            image = m_slot_images.try_get(id);
	if (image == nullptr || m_watch_dumps.size() >= 64) {
		return;
	}
	const auto& info    = image->info;
	const auto  w       = info.extent.width, h = info.extent.height;
	const bool  stencil = info.IsDepth() && info.HasStencil();
	const auto  layers  = stencil ? 1u : std::max<uint32_t>(info.resources.layers, 1u);
	if (!stencil && (info.IsDepth() || info.IsBlock() || info.bytes_per_block == 0 ||
	                 info.extent.depth > 1)) {
		return;
	}
	const uint64_t bytes = uint64_t {w} * h * (stencil ? 1u : info.bytes_per_block) * layers;
	if (bytes == 0 || bytes > (64ull << 20u)) {
		return;
	}
	WatchDump dump {id,
	                std::make_unique<Buffer>(m_graphics, m_scheduler, MemoryUsage::Download, 0,
	                                         vk::BufferUsageFlagBits::eTransferDst, bytes),
	                bytes, 0, frame, tag != nullptr ? tag : "", {}};
	vk::BufferImageCopy region {};
	region.imageSubresource = {stencil ? vk::ImageAspectFlagBits::eStencil
	                                   : vk::ImageAspectFlagBits::eColor,
	                           0, 0, layers};
	region.imageExtent      = vk::Extent3D {w, h, 1};
	image->Download(std::span {&region, 1}, dump.buffer->Handle(), 0, bytes);
	dump.tick = m_scheduler.CurrentTick();
	dump.guest.resize(stencil ? 0 : std::min<uint64_t>(info.data.size, 64ull << 20u));
	if (!dump.guest.empty() &&
	    !Libs::LibKernel::Memory::TryReadBacking(info.data.address, dump.guest.data(), dump.guest.size())) {
		dump.guest.clear();
	}
	std::fprintf(stderr,
	             "[wimg-dump] f=%llu id=%u queued %llu host bytes (%ux%u x%u bpb=%u), %zu guest bytes\n",
	             static_cast<unsigned long long>(frame), static_cast<uint32_t>(id.index),
	             static_cast<unsigned long long>(bytes), w, h, layers, info.bytes_per_block,
	             dump.guest.size());
	m_watch_dumps.push_back(std::move(dump));
}

void TextureCache::WatchImagePatches(ImageId id, uint64_t frame, std::string label) {
	std::scoped_lock lock {m_lock};
	auto*            image = m_slot_images.try_get(id);
	if (image == nullptr || m_watch_patches.size() >= 4096) {
		return;
	}
	const auto& info = image->info;
	if (info.IsDepth() || info.IsBlock() || info.bytes_per_block == 0 || info.extent.depth > 1 ||
	    info.extent.width < 128 || info.extent.height < 80) {
		return;
	}
	constexpr uint32_t Cols = 8, Rows = 5, Size = 16;
	const uint32_t     patch_bytes = Size * Size * info.bytes_per_block;
	const uint64_t     bytes       = uint64_t {patch_bytes} * Cols * Rows;
	WatchPatches       patches {std::make_unique<Buffer>(m_graphics, m_scheduler, MemoryUsage::Download, 0,
	                                                 vk::BufferUsageFlagBits::eTransferDst, bytes),
	                      bytes, 0, frame, patch_bytes, Cols * Rows, std::move(label)};
	std::vector<vk::BufferImageCopy> regions;
	for (uint32_t r = 0; r < Rows; r++) {
		for (uint32_t c = 0; c < Cols; c++) {
			vk::BufferImageCopy region {};
			region.bufferOffset     = uint64_t {patch_bytes} * (r * Cols + c);
			region.imageSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
			region.imageOffset      = vk::Offset3D {
                static_cast<int32_t>((2 * c + 1) * info.extent.width / (2 * Cols) - Size / 2),
                static_cast<int32_t>((2 * r + 1) * info.extent.height / (2 * Rows) - Size / 2), 0};
			region.imageExtent = vk::Extent3D {Size, Size, 1};
			regions.push_back(region);
		}
	}
	image->Download(regions, patches.buffer->Handle(), 0, bytes);
	patches.tick = m_scheduler.CurrentTick();
	m_watch_patches.push_back(std::move(patches));
	static uint32_t queued = 0;
	if ((queued++ % 200) == 0) {
		std::fprintf(stderr, "[gpatch-dbg] queued=%u pending=%zu tick=%llu\n", queued,
		             m_watch_patches.size(), static_cast<unsigned long long>(m_watch_patches.back().tick));
	}
}

void TextureCache::PollWatchImageDumps() {
	std::scoped_lock lock {m_lock};
	for (auto it = m_watch_patches.begin(); it != m_watch_patches.end();) {
		if (!m_scheduler.IsFree(it->tick)) {
			++it;
			continue;
		}
		it->buffer->Invalidate(0, it->bytes);
		const auto* data = it->buffer->Mapped().data();
		std::string line = fmt::format("[gpatch] f={} {}", it->frame, it->label);
		// Per patch: the mean of each byte of the texel (bytes_per_block of them), two hex digits
		// each; a hash changed every frame with the camera jitter.
		const uint32_t texels = 16u * 16u;
		const uint32_t bpb    = it->patch_bytes / texels;
		for (uint32_t i = 0; i < it->count; i++) {
			line += ' ';
			for (uint32_t k = 0; k < bpb; k++) {
				uint32_t sum = 0;
				for (uint32_t t = 0; t < texels; t++) {
					sum += data[uint64_t {i} * it->patch_bytes + uint64_t {t} * bpb + k];
				}
				line += fmt::format("{:02x}", sum / texels);
			}
		}
		std::fprintf(stderr, "%s\n", line.c_str());
		it = m_watch_patches.erase(it);
	}
	for (auto it = m_watch_dumps.begin(); it != m_watch_dumps.end();) {
		if (!m_scheduler.IsFree(it->tick)) {
			++it;
			continue;
		}
		it->buffer->Invalidate(0, it->bytes);
		std::error_code error;
		std::filesystem::create_directories("_ShaderDump", error);
		const auto host_name  = fmt::format("_ShaderDump/wimg_{}{}_host.bin", it->frame, it->tag);
		const auto guest_name = fmt::format("_ShaderDump/wimg_{}{}_guest.bin", it->frame, it->tag);
		if (FILE* file = std::fopen(host_name.c_str(), "wb"); file != nullptr) {
			std::fwrite(it->buffer->Mapped().data(), 1, it->bytes, file);
			std::fclose(file);
		}
		if (FILE* file = std::fopen(guest_name.c_str(), "wb"); file != nullptr) {
			std::fwrite(it->guest.data(), 1, it->guest.size(), file);
			std::fclose(file);
		}
		std::fprintf(stderr, "[wimg-dump] wrote %s and %s\n", host_name.c_str(), guest_name.c_str());
		it = m_watch_dumps.erase(it);
	}
}

// ---- wolv-weave-b (2f-b) solo weave
// Busquedas de un worker del weave, sin escribir nada (deudas en weaveImageDebts.cpp).
vk::ImageView TextureCache::WeavePeekView(ImageId id, const ImageDesc& desc, uint32_t kind, WeavePeek& peek,
                                          const char*& miss) {
	std::scoped_lock lock {m_lock};
	auto* image = m_slot_images.try_get(id);
	if (image == nullptr) return miss = "imagen-ya-no-esta", nullptr;
	if (Weave::ImageRetiring(id.index, id.generation)) return miss = "imagen-retirandose", nullptr;
	const bool empty = image->info.data.Empty();
	switch (kind) {
		case 0: // FindTexture
			if (desc.type == BindingType::Storage) {
				// wolv-weave-b (17/12): la escritura de shader (resource.written de ResourceTracking: el shader tiene
				// un store/atomico sobre ESTE recurso) es deuda: el pago hace la FindTexture real (OffloadGuard,
				// MarkGpuModified, CommitGpuWrite, TrackImageDownload) y la transicion, en orden (weave-debts.h).
				WeaveNoteStorage(*image, desc);
			} else if (desc.type != BindingType::Texture) {
				return miss = "textura-tipo", nullptr;
			}
			if (!empty && (!image->registered || image->depth_id)) return miss = "textura-cambiada", nullptr;
			if (WeaveSparseReach(*image, desc)) return miss = "textura-dispersa", nullptr;
			break;
		case 1: // FindRenderTarget
			if (desc.type != BindingType::RenderTarget) return miss = "objetivo-tipo", nullptr;
			if ((!image->registered && !empty) || image->depth_id) return miss = "objetivo-cambiado", nullptr;
			break;
		case 2: // FindDepthTarget
			if (desc.type != BindingType::DepthTarget) return miss = "objetivo-tipo", nullptr;
			if (!image->registered || image->depth_id) return miss = "objetivo-cambiado", nullptr;
			break;
		default: return miss = "objetivo-tipo", nullptr;
	}
	const auto view = image->FindViewNoCreate(desc.view_info);
	if (view == nullptr) return miss = "vista-no-creada", nullptr;
	peek.image   = image;
	peek.samples = image->backing.samples;
	peek.extent  = image->backing.extent;
	return view;
}

namespace {
// wolv-weave-b (17/12): las texturas de escritura que buscan los workers (bajo m_lock), para la linea [weave] escritura.
struct WeaveStorageStats {
	uint64_t                               peeks = 0, empty = 0, render_target = 0, depth = 0, known = 0;
	uint64_t                               size_small = 0, size_medium = 0, size_large = 0; // <1 MiB, <16 MiB, el resto
	std::unordered_set<uint64_t>           images;
	std::unordered_map<uint32_t, uint64_t> formats;
};
WeaveStorageStats g_weave_storage;
} // namespace

void TextureCache::WeaveNoteStorage(const Image& image, const ImageDesc& /*desc*/) {
	auto& s = g_weave_storage;
	s.peeks++;
	if (image.info.data.Empty()) s.empty++;
	if (image.usage.render_target) s.render_target++;
	if (image.usage.depth_target || image.info.IsDepth()) s.depth++;
	if (image.usage.storage) s.known++;
	const uint64_t bytes = image.info.data.size;
	(bytes < (uint64_t {1} << 20u) ? s.size_small : bytes < (uint64_t {16} << 20u) ? s.size_medium : s.size_large)++;
	if (s.images.size() < 4096) s.images.insert(Weave::Debts::Key(image.self_id.index, image.self_id.generation));
	s.formats[static_cast<uint32_t>(image.info.pixel_format)]++;
}

std::string TextureCache::WeaveTakeStorageStats() {
	std::scoped_lock lock {m_lock};
	auto& s = g_weave_storage;
	std::vector<std::pair<uint64_t, uint32_t>> top;
	for (const auto& [format, n]: s.formats) top.emplace_back(n, format);
	std::sort(top.rbegin(), top.rend());
	std::string formats;
	for (size_t i = 0; i < top.size() && i < 4; i++)
		formats += fmt::format("{}{} {}", i == 0 ? "" : ", ", vk::to_string(static_cast<vk::Format>(top[i].second)),
		                       top[i].first);
	auto out = fmt::format("busquedas {}, imagenes distintas {}, ya de escritura {}, nulas {}, objetivo de color {}, "
	                       "profundidad {}; tamano <1 MiB {}, <16 MiB {}, mas {}; formatos: {}",
	                       s.peeks, s.images.size(), s.known, s.empty, s.render_target, s.depth, s.size_small, s.size_medium,
	                       s.size_large, formats.empty() ? "-" : formats);
	s = {};
	return out;
}

bool TextureCache::WeaveSparseReach(const Image& image, const ImageDesc& desc) {
	// (El nivel desde el que FindTexture daria memoria, EnsureSparseLevels: hace algo solo por debajo de lo ya dado.)
	if (!image.sparse.sparse) return false;
	const auto reach = desc.whole_chain || desc.type == BindingType::Storage
	                       ? 0u
	                       : desc.view_info.base_level + (desc.view_info.min_lod >> 8u);
	return reach < std::min(image.sparse.bound_first, image.sparse.tail_first);
}

bool TextureCache::WeaveMetaCleared(uint64_t address, uint32_t slice, bool& exists) {
	std::scoped_lock lock {m_lock};
	const auto       found = m_surface_metas.find(address);
	exists                 = found != m_surface_metas.end();
	return exists && slice < 32 && (found->second.clear_mask & (1u << slice)) != 0;
}

bool TextureCache::WeaveViewInfo(ImageId id, vk::ImageView view, ImageViewInfo& info) {
	std::scoped_lock lock {m_lock};
	const auto* image = m_slot_images.try_get(id);
	if (image == nullptr) return false;
	const auto native = std::ranges::find(image->views, view, &CachedImageView::view);
	if (native == image->views.end()) return false;
	info = native->info;
	return true;
}
// ---- fin (2f-b)

vk::ImageView TextureCache::FindTexture(ImageId id, const ImageDesc& desc) {
	// wolv-weave-b (2f-b): ligar una textura toca la imagen (uso, refresco, subida, descarga): es deuda del empalme. Un
	// worker del weave toma la vista que ya existe (sin crear, como FindImage) y apunta la deuda; si no la hay, su
	// parcela se desconfia (Weave::Refused con el motivo).
	if (Weave::OffGpuThread()) [[unlikely]] return WeaveFindTexture(*this, id, desc);
	QueueShare::NoteImage(id.index, false); // KYTY_QUEUE_STATS, [queue-share]: sampled or read storage
	std::scoped_lock lock {m_lock};
	DumpTextureNote(id);
	if (!m_pad_icons.empty()) {
		PadIconsSyncAll();  // (iconos-xbox) WantXbox changed: every recorded icon / pad, bound now or not
		PadIconsOnBind(id); // (iconos-xbox) Xbox / PlayStation icons in caliente
	}
	if (!m_pad_icon_dumps.empty()) {
		PadIconsPollDumps();
	}
	auto&            image = m_slot_images[id];
	TouchImage(image);
	if (!image.info.data.Empty()) {
		if (!image.registered || image.depth_id || image.binding.needs_rebind) {
			EXIT("TextureCache: texture requires rediscovery before final acquisition\n");
		}
	}
	if (desc.type == BindingType::Storage) {
		OffloadGuard(image); // [tex-offload] escritura de shader
		image.MarkGpuModified();
	}
	// v438zr (KYTY_TEX_SPARSE=2): the levels this view can reach get memory before the refresh
	// below uploads them: from its base level plus the whole part of its minimum LOD, or all of
	// them for a view that is read without filtering.
	if (image.sparse.sparse) {
		const auto reach = desc.whole_chain || desc.type == BindingType::Storage
		                       ? 0u
		                       : desc.view_info.base_level + (desc.view_info.min_lod >> 8u);
		(void)image.EnsureSparseLevels(reach);
	}
	if (!image.info.data.Empty()) {
		RefreshImage(id);
		if (image.info.HasStencil() &&
		    desc.info.data.address >= image.info.stencil.address &&
		    desc.info.data.End() <= image.info.stencil.End()) {
			for (const auto stencil_id:
			     FindImagesInRegion(image.info.stencil.address, image.info.stencil.size, false)) {
				const auto* stencil = m_slot_images.try_get(stencil_id);
				if (stencil != nullptr && stencil->depth_id == id &&
				    stencil->info.data == image.info.stencil) {
					RefreshImage(stencil_id);
					break;
				}
			}
		}
	}
	switch (desc.type) {
		case BindingType::Texture: break;
		case BindingType::Storage:
			if (!image.info.data.Empty()) {
				CommitGpuWrite(image);
			}
			TrackImageDownload(id, image);
			break;
		default: EXIT("TextureCache: invalid texture binding\n");
	}
	return image.FindView(desc.view_info);
}

vk::ImageView TextureCache::FindRenderTarget(ImageId id, const ImageDesc& desc) {
	// wolv-weave-b (2f): acquiring a target writes the image (gpu-modified, refresh, commit, download, metadata): the
	// GPU thread's, in order. A weave worker's draw is cut.
	if (Weave::OffGpuThread()) [[unlikely]] Weave::Refuse("draw-targets");
	if (desc.type != BindingType::RenderTarget) {
		EXIT("TextureCache: invalid color-target binding\n");
	}
	QueueShare::NoteImage(id.index, true); // KYTY_QUEUE_STATS, [queue-share]
	std::scoped_lock lock {m_lock};
	auto&            image = m_slot_images[id];
	// v393: a target without guest memory is never registered (as in FindTexture); there is
	// nothing to refresh from or write back to.
	const bool empty = image.info.data.Empty();
	if ((!image.registered && !empty) || image.depth_id || image.binding.needs_rebind) {
		EXIT("TextureCache: color target requires rediscovery before final acquisition\n");
	}
	TouchImage(image);
	OffloadGuard(image); // [tex-offload]
	image.MarkGpuModified();
	image.usage.render_target = true;
	if (!empty) {
		RefreshImage(id);
		CommitGpuWrite(image);
		TrackImageDownload(id, image);
	}
	return image.FindView(desc.view_info);
}

vk::ImageView TextureCache::FindDepthTarget(ImageId id, const ImageDesc& desc) {
	// wolv-weave-b (2f): acquiring a target writes the image (gpu-modified, refresh, commit, download, metadata): the
	// GPU thread's, in order. A weave worker's draw is cut.
	if (Weave::OffGpuThread()) [[unlikely]] Weave::Refuse("draw-targets");
	if (desc.type != BindingType::DepthTarget) {
		EXIT("TextureCache: invalid depth-target binding\n");
	}
	QueueShare::NoteImage(id.index, true); // KYTY_QUEUE_STATS, [queue-share]
	std::scoped_lock lock {m_lock};
	auto&            image = m_slot_images[id];
	if (!image.registered || image.depth_id || image.binding.needs_rebind) {
		EXIT("TextureCache: depth target requires rediscovery before final acquisition\n");
	}
	TouchImage(image);
	OffloadGuard(image); // [tex-offload]
	image.MarkGpuModified();
	image.usage.depth_target = true;
	if (desc.info.HasStencil()) {
		const auto layers = image.info.resources.layers;
		EXIT_IF(layers == 0 || image.info.data.size % layers != 0 ||
		        desc.info.data.address < image.info.data.address);
		const auto slice_size = image.info.data.size / layers;
		const auto offset     = desc.info.data.address - image.info.data.address;
		EXIT_IF(slice_size == 0 || offset % slice_size != 0 || offset / slice_size >= layers ||
		        desc.info.resources.layers > layers - offset / slice_size);
		image.stencil_subresources = {0, desc.info.resources.levels,
		                             static_cast<uint32_t>(offset / slice_size),
		                             desc.info.resources.layers};
	}
	image.info.stencil = desc.info.stencil;
	image.info.metadata = desc.info.metadata;
	if (desc.info.HasMetadata()) {
		m_surface_metas.emplace(desc.info.metadata.range.address,
		                        MetaDataInfo {.type       = MetaDataInfo::Type::HTile,
		                                      .clear_mask = image.info.htile_clear_mask});
		NoteMetaSetChanged();
	}
	RefreshImage(id);
	CommitGpuWrite(image);
	if (desc.info.HasStencil()) {
		RefreshImage(AssociateStencil(id, desc.info.stencil));
	}
	return image.FindView(desc.view_info);
}

void TextureCache::MarkGpuWritten(ImageId id) {
	if (Weave::OffGpuThread()) [[unlikely]] Weave::Refuse("imagen-escrita"); // wolv-weave-b (2f): hilo GPU, en orden
	QueueShare::NoteImage(id.index, true); // KYTY_QUEUE_STATS, [queue-share]: a shader's storage write
	std::scoped_lock lock {m_lock};
	auto&            image = m_slot_images[id];
	if (!image.registered || image.depth_id) {
		EXIT("TextureCache: cannot mark an unavailable image GPU-written\n");
	}
	TrackImage(id);
	CommitGpuWrite(image);
	if (image.info.HasStencil()) {
		const auto stencil_id = AssociateStencil(id, image.info.stencil);
		TrackImage(stencil_id);
		CommitGpuWrite(m_slot_images[stencil_id]);
	}
}

void TextureCache::CommitGpuWrite(Image& image) {
	if (!image.depth_id && image.backing.image == nullptr) {
		EXIT("TextureCache: GPU writes require a native image or stencil association\n");
	}
	OffloadGuard(image); // [tex-offload]
	image.ClearBufferModified();
	image.InvalidateSameUpload();
	if (image.IsCpuDirty()) {
		image.RefreshComplete();
	}
	// Aliases aged by frames stay alive side by side. A single owner among them: this write
	// supersedes the bytes of every other live image overlapping it, so none of those may later
	// be written back (collector, linear readback, buffer sync) over it. Their native contents
	// stay as they are; the tick rule freed them without a write-back. Scanned only when the
	// owner changes, not on every bind.
	if (AliasAgeByFrames() && !image.alias_owner && !image.depth_id && image.registered &&
	    !image.info.data.Empty()) {
		for (const auto id: FindImagesInRegion(image.info.data.address, image.info.data.size, false)) {
			auto* other = m_slot_images.try_get(id);
			if (other == nullptr || other == &image || other->depth_id || !other->registered) {
				continue;
			}
			other->alias_owner = false;
			if (other->IsGpuModified()) {
				other->ClearGpuModified();
			}
		}
		image.alias_owner = true;
	}
	image.MarkGpuModified();
}

bool TextureCache::ClearImageFromBuffer(CommandBuffer& command, uint64_t address, uint64_t size,
                                        uint32_t packed_clear) {
	if (command.IsInvalid() || !GuestRange {address, size}.Valid()) {
		EXIT("TextureCache: invalid image clear\n");
	}
	std::scoped_lock      lock {m_lock};
	ImageId               selected {};
	ImageId               stencil_id {};
	vk::ImageAspectFlags  aspect {};
	ImageSubresourceRange subresources;
	for (const auto id: FindImagesInRegion(address, size, false)) {
		auto owner = m_slot_images.try_get(id);
		if (owner == nullptr) {
			continue;
		}
		vk::ImageAspectFlags candidate {};
		ImageId              candidate_id = id;
		ImageSubresourceRange candidate_subresources {
		    0, owner->info.resources.levels, 0, owner->info.TransferLayers()};
		if (owner->depth_id && owner->info.data.address == address &&
		    owner->info.data.size == size) {
			candidate              = vk::ImageAspectFlagBits::eStencil;
			candidate_id           = owner->depth_id;
			candidate_subresources = owner->stencil_subresources;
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
		if (selected && (selected != candidate_id || subresources != candidate_subresources)) {
			return false;
		}
		selected     = candidate_id;
		stencil_id   = candidate == vk::ImageAspectFlagBits::eStencil ? id : ImageId {};
		aspect       = candidate;
		subresources = candidate_subresources;
	}
	if (!selected) {
		return false;
	}
	auto&          image = m_slot_images[selected];
	vk::ClearValue clear {};
	if (aspect == vk::ImageAspectFlagBits::eColor) {
		if (!DecodeColorDwordFill(image.info.pixel_format, packed_clear, clear.color)) {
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
	ClearImage(command, selected, image.backing.format,
	           {aspect, subresources.base_level, subresources.level_count,
	            subresources.base_layer, subresources.layer_count}, clear);
	if (stencil_id) {
		TrackImage(stencil_id);
		CommitGpuWrite(m_slot_images[stencil_id]);
	}
	return true;
}

void TextureCache::ClearImage(CommandBuffer& command, ImageId id, vk::Format format,
                              const vk::ImageSubresourceRange& range, const vk::ClearValue& clear) {
	MarkTextureOp(m_scheduler, 13u, m_slot_images[id], 0);
	auto& image = m_slot_images[id];
	OffloadGuard(image); // [tex-offload]
	image.InvalidateSameUpload();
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
	const bool full_subresources = range.baseMipLevel == 0 &&
	                               range.levelCount == image.info.resources.levels &&
	                               range.baseArrayLayer == 0 && range.layerCount == layers;
	const bool full_image = range.aspectMask == aspects && full_subresources;
	TrackImage(id);
	if (!full_image && (image.IsBufferModified() || image.IsCpuDirty())) {
		InitializeImage(id);
		if (image.info.samples == 1 && (image.IsBufferModified() || image.IsCpuDirty())) {
			EXIT("TextureCache: image clear retained guest ownership\n");
		}
	}
	if (image.info.HasStencil() && (range.aspectMask & vk::ImageAspectFlagBits::eStencil)) {
		const auto stencil_id = AssociateStencil(id, image.info.stencil);
		if (!full_subresources) {
			RefreshImage(stencil_id);
		} else {
			TrackImage(stencil_id);
			CommitGpuWrite(m_slot_images[stencil_id]);
		}
	}
	command.EndRendering();
	// Transfer clears use the backing format; aliased clears must encode through their view.
	if (format != image.backing.format || (image.info.IsVolume() && !full_image)) {
		EXIT_NOT_IMPLEMENTED(range.aspectMask != vk::ImageAspectFlagBits::eColor ||
		                     range.levelCount != 1);
		ImageViewInfo view {};
		view.format = format;
		view.type   = range.layerCount == 1 ? vk::ImageViewType::e2D : vk::ImageViewType::e2DArray;
		view.base_level  = range.baseMipLevel;
		view.base_layer  = range.baseArrayLayer;
		view.layer_count = range.layerCount;
		view.usage       = vk::ImageUsageFlagBits::eColorAttachment;
		image.Transit(vk::ImageLayout::eColorAttachmentOptimal,
		              vk::AccessFlagBits2::eColorAttachmentWrite, {}, command.Recorder());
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
		command.Recorder().beginRendering(&rendering);
		command.Recorder().endRendering();
		CommitGpuWrite(image);
		return;
	}
	image.Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, {},
	              command.Recorder());
	auto native_range = range;
	if (image.info.IsVolume()) {
		native_range.baseArrayLayer = 0;
		native_range.layerCount     = 1;
	}
	if (range.aspectMask == vk::ImageAspectFlagBits::eColor) {
		command.Recorder().clearColorImage(image.backing.image, vk::ImageLayout::eTransferDstOptimal,
		                                 &clear.color, 1, &native_range);
	} else {
		command.Recorder().clearDepthStencilImage(image.backing.image,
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
	auto copies = BuildDepthCopies(info, full_slice_size, vk::ImageAspectFlagBits::eDepth);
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
	auto       guest_linear = tiled ? m_tiler.GetScratchBuffer(info.data.size, host_linear.buffer)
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

void TextureCache::DownloadImage(Image& image, Buffer& destination, uint64_t destination_offset,
                                     uint64_t destination_size, ImageDownload transfer) {
	MarkTextureOp(m_scheduler, 12u, image, image.depth_id ? m_slot_images[image.depth_id].info.data.address : 0);
	if (!transfer.valid) {
		EXIT("TextureCache: invalid image download transfer\n");
	}
	if (transfer.depth_target) {
		if (destination_size != image.info.data.size) {
			EXIT("TextureCache: partial depth image download is unsupported\n");
		}
		DownloadDepth(image, destination, destination_offset);
		return;
	}

	auto&      texture   = transfer.texture;
	const auto transform = texture.color_transform;
	if (texture.tiles.empty()) {
		if (transform != ColorTransform::None) {
			auto linear = m_tiler.GetScratchBuffer(destination_size);
			image.Download(texture.regions, linear.buffer, 0, linear.size);
			m_tiler.TransformColor(linear,
			                       {destination.Handle(), destination_offset, destination_size},
			                       transform, false);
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
	if (!image.SafeToDownload()) {
		return false;
	}
	if (!buffer.IsInBounds(image.info.data.address, 1)) {
		return false;
	}
	const auto buf_offset = buffer.Offset(image.info.data.address);
	const auto available  = buffer.Size() - buf_offset;
	uint32_t   levels     = 0;
	uint64_t   copy_size  = 0;
	if (buffer.IsInBounds(image.info.data.address, image.info.data.size)) {
		levels    = image.info.resources.levels;
		copy_size = image.info.data.size;
	} else if (image.info.IsVolume() || image.info.resources.layers > 1) {
		// Array and volume slices are strided across the full mip chain.
		return false;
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
	auto transfer = m_texture_cache.BuildDownload(image);
	if (!transfer.valid) {
		return false;
	}
	if (transfer.depth_target && copy_size != image.info.data.size) {
		return false;
	}
	if (!transfer.depth_target && levels < image.info.resources.levels) {
		auto& texture = transfer.texture;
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
	CommitSparse(buffer, image.info.data.address, copy_size);
	m_texture_cache.DownloadImage(image, buffer, buf_offset, copy_size, std::move(transfer));
	return true;
}

bool TextureCache::DownloadImageMemory(ImageId id, bool evicting,
                                       std::shared_ptr<std::atomic<bool>>* landed) {
	auto& image = m_slot_images[id];
	if (image.depth_id) {
		return false;
	}
	auto transfer = BuildDownload(image);
	if (!transfer.valid || !image.SafeToDownload()) {
		return false;
	}
	const auto range = image.info.data;
	auto&      ring  = m_buffer_cache.GetUtilityBuffer(MemoryUsage::Download);
	// An image larger than the download ring gets a staging buffer of its own for this one
	// transfer: the ring cannot map it, and its regions cannot be cut into ring-sized pieces
	// the way a buffer download can.
	std::shared_ptr<Buffer> dedicated;
	Buffer*                 download = &ring;
	uint8_t*                mapped   = nullptr;
	uint64_t                offset   = 0;
	if (range.size > ring.Size()) {
		dedicated = std::make_shared<Buffer>(m_graphics, m_scheduler, MemoryUsage::Download, 0,
		                                     AllFlags, range.size);
		download  = dedicated.get();
		mapped    = dedicated->Mapped().data();
		if (mapped == nullptr) {
			return false;
		}
	} else {
		std::tie(mapped, offset) =
		    ring.Map(range.size, std::max<uint64_t>(image.info.bytes_per_block, 4));
		if (mapped == nullptr) {
			EXIT("TextureCache: failed to map reusable download buffer\n");
		}
		ring.Commit();
	}
	if (!LibKernel::Memory::TryReadBacking(range.address, mapped, range.size)) {
		return false;
	}
	const bool guard      = evicting && EvictWriteBackGuard();
	uint64_t   guest_hash = 0;
	if (guard && !HashGuestBacking(range.address, range.size, guest_hash)) {
		return false;
	}
	download->Flush(offset, range.size);

	DownloadImage(image, *download, offset, range.size, std::move(transfer));
	vk::BufferMemoryBarrier barrier {};
	barrier.srcAccessMask = vk::AccessFlagBits::eMemoryWrite | vk::AccessFlagBits::eTransferWrite |
	                        vk::AccessFlagBits::eShaderWrite;
	barrier.dstAccessMask = vk::AccessFlagBits::eHostRead;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.buffer              = download->Handle();
	barrier.offset              = offset;
	barrier.size                = range.size;
	m_scheduler.EndRendering();
	m_scheduler.Current().Recorder().pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
	                                               vk::PipelineStageFlagBits::eHost, {}, 0, nullptr,
	                                               1, &barrier, 0, nullptr);
	std::shared_ptr<std::atomic<bool>> landed_flag;
	if (landed != nullptr) {
		landed_flag = std::make_shared<std::atomic<bool>>(false);
		*landed     = landed_flag;
	}
	m_scheduler.DeferPriorityOperation([download, dedicated, range, mapped, offset, guard,
	                                    guest_hash, landed_flag] {
		struct Landed {
			const std::shared_ptr<std::atomic<bool>>& flag;
			~Landed() {
				if (flag != nullptr) flag->store(true, std::memory_order_release);
			}
		} landed_scope {landed_flag};
		download->Invalidate(offset, range.size);
		uint64_t current = 0;
		if (guard && (!HashGuestBacking(range.address, range.size, current) ||
		              current != guest_hash)) {
			// The guest wrote (or unmapped) these bytes after the image was evicted: they are
			// newer than its pixels.
			static std::atomic<uint32_t> reported = 0;
			if (reported.fetch_add(1, std::memory_order_relaxed) < 16) {
				LOGF("TextureCache: evicted image write-back dropped, guest=0x%016" PRIx64
				     " size=0x%" PRIx64 ": the guest bytes changed before it landed\n",
				     range.address, range.size);
			}
			return;
		}
		LibKernel::Memory::WriteBacking(range.address, mapped, range.size);
	});
	return true;
}

void TextureCache::InvalidateMemoryFromGPU(uint64_t address, uint64_t size) {
	if (Weave::OffGpuThread()) [[unlikely]] Weave::Refuse("imagen-escrita"); // wolv-weave-b (2f): hilo GPU, en orden
	if (!GuestRange {address, size}.Valid()) {
		return;
	}
	std::scoped_lock lock {m_lock};
	for (const auto id: FindImagesInRegion(address, size, true)) {
		auto& image = m_slot_images[id];
		if (image.info.data.address != address) {
			continue;
		}
		OffloadGuard(image); // [tex-offload] la GPU escribio su memoria por un bufer
		if (image.IsGpuModified()) {
			image.ClearGpuModified();
		}
		image.MarkBufferModified();
	}
}

void TextureCache::NoteShaderBufferWrite(uint64_t address) {
	if (!GuestRange {address, 1}.Valid()) {
		return;
	}
	std::scoped_lock lock {m_lock};
	for (const auto id: FindImagesInRegion(address, 1, true)) {
		auto& image = m_slot_images[id];
		if (image.info.data.address != address || image.IsGpuModified() ||
		    image.IsBufferModified()) {
			continue;
		}
		OffloadGuard(image); // [tex-offload]
		image.MarkBufferModified();
		if (ImgTrace::Overlaps(image.info.data.address, image.info.data.size)) {
			ImgTrace::Log("buffer-write id=%u 0x%llx %ux%u: refresh from buffer",
			              static_cast<uint32_t>(id.index),
			              static_cast<unsigned long long>(image.info.data.address),
			              image.info.extent.width, image.info.extent.height);
		}
	}
}

void TextureCache::InvalidateCpuAliases(uint64_t address, uint64_t size) {
	const auto page_begin = Common::AlignDown(address, TRACKER_PAGE_SIZE);
	const auto page_end   = Common::AlignUp(address + size, TRACKER_PAGE_SIZE);
	for (const auto id: FindImagesInRegion(address, size, true)) {
		auto owner = m_slot_images.try_get(id);
		if (owner == nullptr) {
			continue;
		}
		OffloadGuard(*owner, TexOffload::Kind::CpuFault); // [tex-offload] escritura de la CPU
		if (owner->Overlaps(address, size)) {
			owner->InvalidateCpuWrite(address, size);
			UntrackImage(id);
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
	std::scoped_lock lock {m_lock};
	const auto       found = m_surface_metas.find(address);
	return found != m_surface_metas.end();
}

bool TextureCache::IsMetaCleared(uint64_t address, uint32_t slice) {
	std::scoped_lock lock {m_lock};
	const auto       found = m_surface_metas.find(address);
	if (found == m_surface_metas.end() || slice >= 32) {
		return false;
	}
	return (found->second.clear_mask & (1u << slice)) != 0;
}

bool TextureCache::ClearMeta(uint64_t address) {
	std::scoped_lock lock {m_lock};
	const auto       found = m_surface_metas.find(address);
	if (found == m_surface_metas.end()) {
		return false;
	}
	found->second.clear_mask = UINT32_MAX;
	return true;
}

bool TextureCache::TouchMeta(uint64_t address, uint32_t slice, bool is_clear) {
	std::scoped_lock lock {m_lock};
	const auto       found = m_surface_metas.find(address);
	if (found == m_surface_metas.end() || slice >= 32) {
		return false;
	}
	if (is_clear) {
		found->second.clear_mask |= 1u << slice;
	} else {
		found->second.clear_mask &= ~(1u << slice);
	}
	return true;
}

void TextureCache::UnmapMemory(uint64_t address, uint64_t size) {
	const CpuCost::Phase cpu_phase_("Texture::UnmapMemory");
	if (!GuestRange {address, size}.Valid()) {
		EXIT("TextureCache: invalid unmap range\n");
	}
	std::scoped_lock lock {m_lock};
	for (auto metadata = m_surface_metas.begin(); metadata != m_surface_metas.end();) {
		const auto base = metadata->first;
		if (base >= address && base < address + size) {
			metadata = m_surface_metas.erase(metadata);
			NoteMetaSetChanged();
		} else {
			++metadata;
		}
	}
	auto images = FindImagesInRegion(address, size, false);
	for (const auto id: images) {
		auto owner = m_slot_images.try_get(id);
		if (owner == nullptr) {
			continue;
		}
		FreeImage(id);
	}
}

uint64_t TextureCache::LruClock() const noexcept {
	return m_graphics.presented_frames.load(std::memory_order_relaxed) + m_gc_tick / 512;
}

namespace {
// Why the collector does not free: over each TexStats window, candidates it visited and what
// happened to them.
struct GcSkipStats {
	uint64_t visited      = 0;
	uint64_t freed        = 0;
	uint64_t freed_mb     = 0;
	uint64_t gone         = 0; // no longer registered
	uint64_t depth        = 0; // part of a depth/stencil association
	uint64_t gpu_tiled    = 0; // GPU-written tiled: needs a write-back it cannot do
	uint64_t gpu_unpress  = 0; // GPU-written, not under pressure
	uint64_t gpu_download = 0; // GPU-written, write-back failed
	uint64_t young        = 0; // runs where the LRU had nothing old enough
	uint64_t written_back = 0; // GPU-written tiled images written back, then freed
	uint64_t bindless     = 0; // bindless images freed: unsampled in the last usage probe
	uint64_t small_target = 0; // render targets of at most 1024x1024 kept (glyphs, cached layers)
	uint64_t pending      = 0; // evicted, write-back not landed yet
	uint64_t revived      = 0; // used again before the write-back landed: stays
	uint64_t trim_gpu     = 0; // v388: GPU-written images the trim left (it never writes back)
};
GcSkipStats g_gc_skip;
uint64_t    g_gc_trim_runs = 0; // v387: collector runs that had device memory past the trim mark
uint64_t    g_gc_trim_backoffs = 0; // v388: trim passes that freed nothing (each pauses the trim 2 s)

// v387: the share of the device budget above which the texture collector trims (default 85): the
// shared shortfall (MemoryShortfall, 90 %) left too little room before the budget, past which the
// driver moves allocations to system memory and the frame rate falls to ~6.
uint32_t VramTrimPercent() {
	static const uint32_t percent = [] {
		const char* value = std::getenv("KYTY_VRAM_TRIM_PERCENT");
		const auto  set   = value != nullptr ? static_cast<uint32_t>(std::strtoul(value, nullptr, 10)) : 85u;
		return set >= 100 ? 0u : set;
	}();
	return percent;
}

// v1a4165 (KYTY_VRAM_HYST=1, default): the trim's marks. The budget (GetTotalMemoryBudget) is
// already the driver's budget less 1 GB (or 1/8); 85 % of it started the trim at 11.26 GB of a
// 14.27 GB driver budget on a 16 GB card (Wolverine, PS5 Calidad 1440p -> FSR4 4K: 18,772 trim
// passes in 70 s, textures used 4 frames before freed and made again, frames of 300-365 ms).
// Start past budget - KYTY_VRAM_TRIM_HEADROOM_MB (default 1024), stop below that less
// KYTY_VRAM_TRIM_HYST_MB (default 256); never an image used in the last KYTY_VRAM_TRIM_MIN_AGE
// frames (default 120); at most KYTY_VRAM_TRIM_MB_PER_S (default 256) freed per second.
// KYTY_VRAM_TRIM_PERCENT, when set, restores the old percentage mark.
uint64_t EnvMb(const char* name, uint64_t fallback) {
	const char* value = std::getenv(name);
	return (value != nullptr ? std::strtoull(value, nullptr, 10) : fallback) << 20u;
}
uint64_t TrimHeadroom() {
	static const uint64_t v = EnvMb("KYTY_VRAM_TRIM_HEADROOM_MB", 1024);
	return v;
}
uint64_t TrimHystBytes() {
	static const uint64_t v = EnvMb("KYTY_VRAM_TRIM_HYST_MB", 256);
	return v;
}
uint64_t TrimMinAgeFrames() {
	static const uint64_t v = [] {
		const char* value = std::getenv("KYTY_VRAM_TRIM_MIN_AGE");
		return value != nullptr ? std::strtoull(value, nullptr, 10) : uint64_t {120};
	}();
	return v;
}
uint64_t TrimBytesPerSecond() {
	static const uint64_t v = EnvMb("KYTY_VRAM_TRIM_MB_PER_S", 256);
	return v;
}
bool TrimUsesMarks() {
	static const bool v = Libs::Graphics::VramHysteresis() && std::getenv("KYTY_VRAM_TRIM_PERCENT") == nullptr;
	return v;
}
} // namespace

void TextureCache::ReleaseDroppedByGuest(ImageId id) {
	std::scoped_lock lock {m_lock};
	if (auto* image = m_slot_images.try_get(id); image != nullptr) {
		image->frame_guest_dropped = m_graphics.presented_frames.load(std::memory_order_relaxed);
		m_guest_dropped.push_back(id);
	}
}

void TextureCache::RunGarbageCollector() {
	std::scoped_lock lock {m_lock};
	m_gc_tick++;
	const uint64_t clock = LruClock();
	// Evictions whose write-back has landed: free the image now, unless it was used since (then
	// its pixels are newer than the guest bytes and it stays, as if never a candidate).
	std::erase_if(m_pending_evictions, [&](const PendingEviction& pending) {
		if (!pending.landed->load(std::memory_order_acquire)) {
			return false;
		}
		m_evicting.erase(pending.id);
		auto* image = m_slot_images.try_get(pending.id);
		if (image == nullptr || !image->registered || image->info.data.address != pending.address) {
			return true;
		}
		if (image->frame_accessed_last != pending.frame) {
			g_gc_skip.revived++;
			return true;
		}
		const auto freed = image->AccountedSize();
		g_gc_skip.freed++;
		g_gc_skip.freed_mb += freed >> 20u;
		FreeImage(pending.id);
		return true;
	});
	// Memory pressure (GraphicContext::MemoryShortfall: device use past 90 % of the video memory
	// target): the thresholds sit that far below what the cache holds, so the collector frees its
	// oldest images until there is room again.
	if (m_trigger_gc_memory != m_applied_trigger_gc_memory ||
	    m_pressure_gc_memory != m_applied_pressure_gc_memory ||
	    m_critical_gc_memory != m_applied_critical_gc_memory) {
		m_base_trigger_gc_memory  = m_trigger_gc_memory;
		m_base_pressure_gc_memory = m_pressure_gc_memory;
		m_base_critical_gc_memory = m_critical_gc_memory;
	}
	const auto shared_shortfall = m_graphics.MemoryShortfall();
	const auto now_steady       = std::chrono::steady_clock::now();
	uint64_t   trim_excess      = 0;
	if (TrimUsesMarks()) {
		// v1a4165: hysteresis. Start past the high mark; once trimming, go on to the low mark;
		// below it, stop. Logged at each change ([vram-trim]).
		const auto budget = m_graphics.GetTotalMemoryBudget();
		const auto high   = budget > TrimHeadroom() ? budget - TrimHeadroom() : 0;
		const auto low    = high > TrimHystBytes() ? high - TrimHystBytes() : 0;
		const auto over_low = high != 0 ? m_graphics.DeviceExcessOverBytes(low) : 0;
		const bool was    = m_trim_active;
		m_trim_active     = high != 0 && (m_trim_active ? over_low != 0 : over_low > TrimHystBytes());
		trim_excess       = m_trim_active ? over_low : 0;
		if (was != m_trim_active && m_trim_log_count < 200) {
			m_trim_log_count++;
			std::fprintf(stderr,
			             "[vram-trim] %s: device %" PRIu64 " MB, budget %" PRIu64 " MB, start at %" PRIu64
			             " MB, stop below %" PRIu64 " MB (min age %" PRIu64 " frames, max %" PRIu64
			             " MB/s); freed by the trim so far %" PRIu64 " MB\n",
			             m_trim_active ? "start" : "stop", m_graphics.GetDeviceMemoryUsage() >> 20u, budget >> 20u,
			             high >> 20u, low >> 20u, TrimMinAgeFrames(), TrimBytesPerSecond() >> 20u,
			             m_trim_freed_total >> 20u);
		}
	} else {
		trim_excess = m_graphics.DeviceExcessOver(VramTrimPercent());
	}
	if (trim_excess != 0 && shared_shortfall == 0 && now_steady >= m_trim_second_start + std::chrono::seconds(1)) {
		m_trim_second_start = now_steady;
		m_trim_freed_second = 0;
	}
	if (trim_excess != 0 && shared_shortfall == 0 && TrimUsesMarks() &&
	    m_trim_freed_second >= Common::LoadCurtain::TrimBytesPerSecond(TrimBytesPerSecond())) {
		trim_excess = 0; // v1a4165: this second's trim allowance is spent
	}
	if (trim_excess != 0 && shared_shortfall == 0 && now_steady < m_trim_backoff_until) {
		trim_excess = 0; // v388: the last trim pass freed nothing; wait before trying again
	}
	m_trim_only            = trim_excess != 0 && shared_shortfall == 0;
	m_trim_freed_bytes_run = 0;
	// v392: unsampled pinned images count as collectable while memory is short (CollectableMemory).
	m_pressure_counts_evictable = trim_excess != 0 || shared_shortfall != 0;
	if (const auto shortfall = std::max(shared_shortfall, trim_excess); shortfall != 0) {
		const auto collectable = CollectableMemory();
		const auto cap =
		    std::max<uint64_t>(collectable > shortfall ? collectable - shortfall : 0, 512ull << 20u);
		m_trigger_gc_memory  = std::min(m_base_trigger_gc_memory, cap);
		m_pressure_gc_memory = std::min(m_base_pressure_gc_memory, cap);
		m_critical_gc_memory = std::min(m_base_critical_gc_memory, cap + cap / 8);
	} else {
		m_trigger_gc_memory  = m_base_trigger_gc_memory;
		m_pressure_gc_memory = m_base_pressure_gc_memory;
		m_critical_gc_memory = m_base_critical_gc_memory;
	}
	m_applied_trigger_gc_memory  = m_trigger_gc_memory;
	m_applied_pressure_gc_memory = m_pressure_gc_memory;
	m_applied_critical_gc_memory = m_critical_gc_memory;
	if (!m_guest_dropped.empty()) {
		// Engine method: the guest's own streaming dropped these textures from its heaps, as an
		// engine unloads a texture; free them once no draw has used them for a few frames, not
		// when the cache reaches its memory threshold. Images the GPU wrote keep their data for
		// the regular collector (it writes them back); one a heap entry or a render target uses
		// again stays.
		const auto frame = m_graphics.presented_frames.load(std::memory_order_relaxed);
		std::erase_if(m_guest_dropped, [&](ImageId id) {
			auto* image = m_slot_images.try_get(id);
			if (image == nullptr || !image->registered || image->bindless_pinned ||
			    image->binding.is_target || image->IsGpuModified()) {
				return true;
			}
			// A grace of 300 frames (10-20 s): the guest drops entries and takes the same texture
			// back shortly after (the jungle slash stalled 13 s with a grace of 3 frames, each
			// texture freed and created again). The drop time counts as a use.
			if (std::max(image->frame_accessed_last, image->frame_guest_dropped) + 300 > frame) {
				return false; // used or dropped lately: look again later
			}
			m_guest_dropped_freed++;
			m_guest_dropped_freed_bytes += image->AccountedSize();
			FreeImage(id);
			return true;
		});
		if (m_gc_tick % 500 == 0) {
			LOGF("TexGuestDrop: frame=%" PRIu64 " freed=%" PRIu64 " (%" PRIu64 "MB) waiting=%zu\n",
			     frame, m_guest_dropped_freed, m_guest_dropped_freed_bytes >> 20u,
			     m_guest_dropped.size());
		}
	}
	if (m_graphics.CanReportMemoryUsage()) {
		// Pressure is judged by this cache's own image bytes, which RegisterImage and
		// UnregisterImage already track. Device-wide usage counts the images this cache has
		// spilled to host memory (and every buffer), so it reads "critical" no matter how
		// small the cache is -- and never falls, so the collector cannot tell that it is the
		// one holding too much. Spider-Man's world then grew to 7.6 GB of images on a 6 GB
		// card, all of it spilled, and every shader access crossed PCIe (3 fps).
		// KYTY_GC_DEVICE_BYTES=1 restores the old policy, as in the buffer cache.
		static const bool device_bytes = std::getenv("KYTY_GC_DEVICE_BYTES") != nullptr;
		if (device_bytes) {
			m_total_used_memory = m_graphics.GetDeviceMemoryUsage();
		}
	}
	if (m_pinned_frame != clock) {
		// Heap textures follow the guest (settled when it writes an entry, freed when it drops
		// them) and the collector cannot free them; counted against the bound they kept the cache
		// over it, and it freed every other image again and again (33,916 in 4 minutes of a new
		// game, the frame rate a fifth lower). The bounds apply to the images it can free.
		m_pinned_frame    = clock;
		m_pinned_bytes    = 0;
		m_evictable_bytes = 0;
		m_slot_images.ForEach([&](ImageId id, const Image& image) {
			if (image.registered && image.bindless_pinned) {
				m_pinned_bytes += image.AccountedSize();
				if (m_bindless_evictable.contains(id)) {
					m_evictable_bytes += image.AccountedSize();
				}
			}
		});
	}
	if (CollectableMemory() < m_trigger_gc_memory) {
		if (m_trim_only) {
			// v392: nothing the trim may free; wait as after a pass that freed nothing (v388), instead
			// of trying again at every submission (11,377 empty tries in 40 s, 11-11).
			m_trim_backoff_until = now_steady + std::chrono::seconds(2);
			g_gc_trim_backoffs++;
		}
		return;
	}
	if (m_trim_only) {
		g_gc_trim_runs++; // v392: passes that looked for images, not every submission past the mark
	}
	// The collector runs once per guest submission -- this title submits hundreds of times a
	// frame -- so a budget counted per run is really that many evictions per frame, and every
	// eviction is an image recreated, synchronized and submitted. Budget the work per frame
	// instead: 7 600 submissions a frame came from a per-run budget of 256.
	if (m_gc_budget_frame != clock) {
		m_gc_budget_frame       = clock;
		m_gc_freed_bytes_frame  = 0;
		m_gc_freed_images_frame = 0;
		m_gc_written_back_bytes_frame = 0;
	}
	const auto collect = [&](bool allow_aggressive) {
		bool pressured  = CollectableMemory() >= m_pressure_gc_memory;
		bool aggressive = allow_aggressive && CollectableMemory() >= m_critical_gc_memory;
		// Ages in frames. This collector runs once per guest submission, and a title can
		// submit a hundred times a frame: an age counted in its ticks evicted textures inside
		// the frame that used them, to recreate them the next (11 000 images a second at the
		// title menu). An image used in the frame being recorded is never a candidate, at any
		// pressure; over budget the collector reaches back only as far as the previous frame.
		uint64_t age = std::min<uint64_t>(aggressive ? 1 : pressured ? 4 : 16, clock);
		if (m_trim_only && TrimUsesMarks()) {
			// v1a4165: the trim frees only what has not been used for a while; an image used 4
			// frames ago is one the game draws again, freed and made again in a loop (thrash).
			age = std::min<uint64_t>(std::max<uint64_t>(age, TrimMinAgeFrames()), clock);
		}
		// Under pressure the work is budgeted per frame, in bytes actually freed, and in
		// proportion to the excess, so the cache converges on its threshold instead of either
		// churning (a per-run budget: 7 600 submissions a frame) or growing without bound (a
		// small fixed count, spent on GPU-written render targets that are skipped: 13.5 GB).
		// Only frees count against it. A cap on images per frame bounds the synchronization
		// that recreating them costs.
		constexpr uint64_t MiB             = 1024 * 1024;
		constexpr size_t   MaxFreesInFrame = 1024;
		uint64_t           byte_budget     = 0;
		size_t             deletions       = 10;
		if (pressured || aggressive) {
			const auto threshold = aggressive ? m_critical_gc_memory : m_pressure_gc_memory;
			const auto excess    = CollectableMemory() - threshold;
			byte_budget = aggressive ? std::max<uint64_t>(64 * MiB, excess / 4)
			                         : std::max<uint64_t>(16 * MiB, excess / 8);
			if (m_gc_freed_bytes_frame >= byte_budget ||
			    m_gc_freed_images_frame >= MaxFreesInFrame) {
				return;
			}
			deletions = MaxFreesInFrame - m_gc_freed_images_frame;
		}
		// Skipped candidates (GPU-written tiled images, depth associations) do not use up the
		// budget, so look further down the LRU than the number of frees wanted.
		const size_t         visit_limit = pressured || aggressive ? deletions * 4 : deletions;
		std::vector<ImageId> candidates;
		candidates.reserve(std::min<size_t>(visit_limit, 4096));
		// Deleting depth recursively deletes its stencil association, so finish LRU traversal
		// first.
		m_lru_cache.ForEachItemBelow(clock - age, [&](ImageId id) {
			candidates.push_back(id);
			return candidates.size() >= visit_limit || candidates.size() >= 4096;
		});
		if (candidates.empty() && (pressured || aggressive)) {
			g_gc_skip.young++;
		}
		for (const auto id: candidates) {
			if (deletions == 0) {
				break;
			}
			if (!(pressured || aggressive)) {
				--deletions;
			}
			g_gc_skip.visited++;
			auto owner = m_slot_images.try_get(id);
			if (owner == nullptr || !owner->registered) {
				g_gc_skip.gone++;
				continue;
			}
			if (owner->depth_id) {
				g_gc_skip.depth++;
				continue;
			}
			if (m_evicting.contains(id)) {
				g_gc_skip.pending++;
				continue;
			}
			// Small render targets are the layers the game draws once and samples from then on
			// (glyph atlases, cached UI): a few MB each, and a lost one is lost text (letters went
			// missing when they were evicted under "critical", 2026-10-09). They are never evicted;
			// the guest dropping them (ReleaseDroppedByGuest) is what frees them.
			if (owner->usage.render_target && owner->info.extent.width <= 1024 &&
			    owner->info.extent.height <= 1024) {
				g_gc_skip.small_target++;
				continue;
			}
			if (owner->bindless_pinned) {
				// Pinned for bindless draws; under pressure one no draw sampled during the last
				// usage probe may go (ISSUES #15: on 4-8 GB cards these grew to 2-5 GB and never
				// shrank).
				if (!(pressured || aggressive) || !m_bindless_evictable.contains(id)) {
					continue;
				}
				m_bindless_evictable.erase(id);
				m_evictable_bytes -= std::min(m_evictable_bytes, owner->AccountedSize());
				g_gc_skip.bindless++;
			}
			if (m_trim_only && owner->IsGpuModified()) {
				g_gc_skip.trim_gpu++;
				continue; // v388: the trim never writes back; the 90 % shortfall still can
			}
			if (owner->IsGpuModified()) {
				const bool safe = owner->SafeToDownload();
				// A GPU-written tiled image was never evicted: render targets and textures the
				// GPU decompresses are almost all of a 4K title's images, so under pressure the
				// collector found nothing else it could free (Spider-Man: 3 500 of every 4 000
				// candidates) and the cache grew to 13.5 GB until the driver crashed in
				// present. Under pressure such an image is now written back, detiled, like any
				// other, within a per-frame write-back budget; candidates are never ones used in
				// the frame being recorded. KYTY_GC_KEEP_TILED=1 restores the old rule.
				static const bool keep_tiled = std::getenv("KYTY_GC_KEEP_TILED") != nullptr;
				constexpr uint64_t WriteBackPerFrame = 256 * MiB;
				if (safe && owner->info.IsTiled() &&
				    (keep_tiled || !(pressured || aggressive) ||
				     (m_gc_written_back_bytes_frame != 0 &&
				      m_gc_written_back_bytes_frame + owner->info.data.size > WriteBackPerFrame))) {
					g_gc_skip.gpu_tiled++;
					continue;
				}
				if (safe && !pressured) {
					g_gc_skip.gpu_unpress++;
					continue;
				}
				if (!safe) {
					// GPU-written, and CPU- or copy-written as well: its contents exist only in
					// this image and cannot be written back as they are. Freeing it lost them:
					// under a 6 GiB bound the Leap Attack prompt read "L p Att k" (the glyph atlas,
					// filled by both). It stays until it is safe or the guest drops it.
					g_gc_skip.gpu_download++;
					continue;
				}
				std::shared_ptr<std::atomic<bool>> landed;
				if (safe && !DownloadImageMemory(id, true, &landed)) {
					g_gc_skip.gpu_download++;
					continue;
				}
				if (safe && owner->info.IsTiled()) {
					m_gc_written_back_bytes_frame += owner->info.data.size;
					g_gc_skip.written_back++;
				}
				// Freed once the write-back has landed (the top of the next run); the bytes count
				// against this frame's budget now, since they are going.
				m_pending_evictions.push_back(
				    {id, owner->info.data.address, owner->frame_accessed_last, std::move(landed)});
				m_evicting.insert(id);
				if (pressured || aggressive) {
					--deletions;
					m_gc_freed_images_frame++;
					m_gc_freed_bytes_frame += owner->AccountedSize();
					if (m_gc_freed_bytes_frame >= byte_budget) {
						break;
					}
				}
				continue;
			}
			const auto freed = owner->AccountedSize();
			g_gc_skip.freed++;
			g_gc_skip.freed_mb += freed >> 20u;
			m_trim_freed_bytes_run += freed;
			if (m_trim_only) {
				m_trim_freed_second += freed;
				m_trim_freed_total += freed;
			}
			FreeImage(id);
			if (m_trim_only && TrimUsesMarks() && m_trim_freed_second >= TrimBytesPerSecond()) {
				break; // v1a4165: at most KYTY_VRAM_TRIM_MB_PER_S a second
			}
			if (pressured || aggressive) {
				--deletions;
				m_gc_freed_images_frame++;
				m_gc_freed_bytes_frame += freed;
				if (m_gc_freed_bytes_frame >= byte_budget) {
					break;
				}
			}
			if (CollectableMemory() < m_critical_gc_memory && aggressive) {
				deletions >>= 2;
				aggressive = false;
			}
			if (CollectableMemory() < m_pressure_gc_memory && pressured) {
				deletions >>= 1;
				pressured = false;
			}
		}
	};
	collect(false);
	if (CollectableMemory() >= m_critical_gc_memory) {
		collect(true);
	}
	if (m_trim_only && m_trim_freed_bytes_run == 0 && m_gc_freed_bytes_frame == 0) {
		m_trim_backoff_until = now_steady + std::chrono::seconds(2);
		g_gc_trim_backoffs++;
	}
	if (m_gc_tick % 500 == 0) {
		uint64_t images = 0;
		uint64_t bytes  = 0;
		m_slot_images.ForEach([&](ImageId, const Image& image) {
			if (image.registered) {
				images++;
				bytes += image.AccountedSize();
			}
		});
		LOGF("TexStats: runs=%" PRIu64 " frame=%" PRIu64 " images=%" PRIu64 " image_bytes=%" PRIu64
		     "MB device_used=%" PRIu64 "MB pressure=%" PRIu64 "MB critical=%" PRIu64 "MB\n",
		     m_gc_tick, m_graphics.presented_frames.load(std::memory_order_relaxed), images,
		     bytes >> 20u, m_total_used_memory >> 20u, m_pressure_gc_memory >> 20u,
		     m_critical_gc_memory >> 20u);
		LOGF("TexGc: visited=%" PRIu64 " freed=%" PRIu64 " (%" PRIu64 "MB) written_back=%" PRIu64
		     " gone=%" PRIu64 " depth=%" PRIu64 " gpu_tiled=%" PRIu64 " gpu_unpressured=%" PRIu64
		     " gpu_download_failed=%" PRIu64 " nothing_old_enough=%" PRIu64 " bindless=%" PRIu64
		     " small_target=%" PRIu64 " pending=%" PRIu64 " revived=%" PRIu64 "\n",
		     g_gc_skip.visited, g_gc_skip.freed, g_gc_skip.freed_mb, g_gc_skip.written_back,
		     g_gc_skip.gone, g_gc_skip.depth, g_gc_skip.gpu_tiled, g_gc_skip.gpu_unpress,
		     g_gc_skip.gpu_download, g_gc_skip.young, g_gc_skip.bindless, g_gc_skip.small_target,
		     g_gc_skip.pending, g_gc_skip.revived);
		g_gc_skip = {};
	}
}

TextureCache::GcTotals TextureCache::GetGcTotals() const {
	return {g_gc_skip.freed, g_gc_skip.freed_mb, g_gc_skip.bindless, g_gc_skip.written_back, g_gc_trim_runs,
	        g_gc_trim_backoffs, g_gc_skip.trim_gpu};
}

TextureCache::LevelCensus TextureCache::GetLevelCensus() {
	LevelCensus census;
	// The unasked levels' guest ranges: asked of the kernel after the cache's lock is released.
	std::vector<std::pair<uint64_t, uint64_t>> unasked_ranges;
	{
	std::scoped_lock lock {m_lock};
	m_slot_images.ForEach([&](ImageId, const Image& image) {
		const auto& info   = image.info;
		const auto  levels = info.resources.levels;
		if (!image.registered || image.backing.image == nullptr || levels <= 1 || levels > info.mip_layout.size() ||
		    info.samples != 1 || info.data.Empty() || image.IsGpuModified()) {
			return;
		}
		const auto bytes = image.AccountedSize();
		census.images++;
		census.bytes += bytes;
		census.pinned_bytes += image.bindless_pinned ? bytes : 0;
		if (image.lowest_view_level == 0xff) {
			census.unviewed_images++;
			census.unviewed_bytes += bytes;
			return;
		}
		// The bytes of the levels below `level` (finer than it), as the guest lays them out.
		const auto below = [&](uint32_t level, bool collect) {
			uint64_t sum = 0;
			for (uint32_t l = 0; l < std::min(level, levels); l++) {
				const auto& mip = info.mip_layout[l];
				if (mip.size == 0 || mip.offset > info.data.size || mip.size > info.data.size - mip.offset) {
					continue;
				}
				sum += mip.size;
				if (collect) {
					unasked_ranges.emplace_back(info.data.address + mip.offset, mip.size);
				}
			}
			return sum;
		};
		if (const auto unasked = below(image.lowest_view_level, true); unasked != 0) {
			census.unasked_images++;
			census.unasked_bytes += unasked;
			census.unasked_pinned_bytes += image.bindless_pinned ? unasked : 0;
		}
		if (const auto latest = below(image.latest_view_level, false); latest != 0) {
			census.below_latest_images++;
			census.below_latest_bytes += latest;
			census.below_latest_pinned_bytes += image.bindless_pinned ? latest : 0;
		}
	});
	}
	for (const auto& [address, size]: unasked_ranges) {
		// The committed bytes from the level's first byte on: a level mapped only in part counts
		// from its first unmapped byte.
		const auto mapped = Libs::LibKernel::Memory::TryClampRangeSize(address, size);
		census.unasked_unmapped_bytes += size - std::min<uint64_t>(mapped, size);
	}
	return census;
}

TextureCache::SparseCensus TextureCache::GetSparseCensus() {
	std::scoped_lock lock {m_lock};
	SparseCensus     census;
	m_slot_images.ForEach([&](ImageId, const Image& image) {
		if (!image.sparse.sparse) {
			return;
		}
		census.images++;
		census.bound_bytes += image.sparse.bound_bytes;
		census.binds       += image.sparse.binds;
		const auto first = std::min(image.sparse.bound_first, image.sparse.tail_first);
		uint64_t   unbound = 0;
		for (uint32_t l = 0; l < std::min<uint32_t>(first, static_cast<uint32_t>(image.info.mip_layout.size())); l++) {
			unbound += image.info.mip_layout[l].size;
		}
		census.unbound_bytes += unbound;
		census.partly_images += unbound != 0 ? 1 : 0;
		if (image.latest_reach_level != 0xff) {
			uint64_t   idle = 0;
			const auto to   = std::min<uint32_t>({image.latest_reach_level, image.sparse.tail_first,
			                                      static_cast<uint32_t>(image.info.mip_layout.size())});
			for (uint32_t l = first; l < to; l++) {
				idle += image.info.mip_layout[l].size;
			}
			census.idle_bytes  += idle;
			census.idle_images += idle != 0 ? 1 : 0;
		}
	});
	return census;
}

TextureCache::ReachCensus TextureCache::GetReachCensus() {
	struct Entry {
		uint64_t                                    address;
		std::array<std::pair<uint64_t, uint64_t>, 16> levels; // offset, size
		uint32_t                                    count;
		uint8_t                                     lowest_reach, latest_reach, lowest_view;
		bool                                        pinned;
	};
	ReachCensus        census;
	std::vector<Entry> entries;
	{
		std::scoped_lock lock {m_lock};
		m_slot_images.ForEach([&](ImageId, const Image& image) {
			const auto& info   = image.info;
			const auto  levels = info.resources.levels;
			if (!image.registered || image.backing.image == nullptr || levels <= 1 || levels > info.mip_layout.size() ||
			    info.samples != 1 || info.data.Empty() || image.IsGpuModified() || image.lowest_reach_level == 0xff) {
				return;
			}
			Entry e {};
			e.address      = info.data.address;
			e.count        = levels;
			e.lowest_reach = image.lowest_reach_level;
			e.latest_reach = image.latest_reach_level;
			e.lowest_view  = image.lowest_view_level;
			e.pinned       = image.bindless_pinned;
			for (uint32_t l = 0; l < levels; l++) {
				const auto& mip = info.mip_layout[l];
				const bool  ok  = mip.size != 0 && mip.offset <= info.data.size && mip.size <= info.data.size - mip.offset;
				e.levels[l]     = ok ? std::pair {mip.offset, mip.size} : std::pair {uint64_t {0}, uint64_t {0}};
			}
			census.images++;
			census.bytes += image.AccountedSize();
			entries.push_back(e);
		});
	}
	for (const auto& e: entries) {
		uint64_t out = 0, out_unmapped = 0, reachable_unmapped = 0, below_latest = 0, all = 0, all_unmapped = 0;
		for (uint32_t l = 0; l < e.count; l++) {
			const auto [offset, size] = e.levels[l];
			// Levels under 64 KB are left out: a thousandth of the bytes, most of the kernel queries.
			if (size < (64u << 10u)) {
				continue;
			}
			// Committed bytes from the level's first byte on (asked outside the cache's lock).
			const auto mapped   = std::min<uint64_t>(Libs::LibKernel::Memory::TryClampRangeSize(e.address + offset, size), size);
			const auto unmapped = size - mapped;
			if (uint8_t probe = 0; unmapped != 0 &&
			                       Libs::LibKernel::Memory::TryReadBacking(e.address + offset + mapped, &probe, 1)) {
				census.unmapped_but_readable_bytes += unmapped;
			}
			all          += size;
			all_unmapped += unmapped;
			if (l < e.lowest_reach) {
				out          += size;
				out_unmapped += unmapped;
			} else {
				reachable_unmapped += unmapped;
			}
			below_latest += l < e.latest_reach ? size : 0;
		}
		if (out != 0) {
			census.out_of_reach_images++;
			census.out_of_reach_bytes += out;
			census.out_of_reach_pinned_bytes += e.pinned ? out : 0;
			census.out_of_reach_unmapped_bytes += out_unmapped;
		}
		if (reachable_unmapped != 0) {
			census.reachable_unmapped_images++;
			census.reachable_unmapped_bytes += reachable_unmapped;
		}
		if (all != 0 && all_unmapped == all) {
			census.no_level_mapped_images++;
			census.no_level_mapped_bytes += all;
		}
		census.below_latest_reach_bytes += below_latest;
		census.clamped_images += e.lowest_reach > e.lowest_view ? 1 : 0;
	}
	return census;
}

TextureCache::ShareCensus TextureCache::GetShareCensus() {
	struct Entry {
		uint64_t address, size;
		bool     pinned;
	};
	ShareCensus        census;
	std::vector<Entry> entries;
	{
		std::scoped_lock lock {m_lock};
		m_slot_images.ForEach([&](ImageId, const Image& image) {
			if (!image.registered || image.backing.image == nullptr || image.info.data.Empty()) {
				return;
			}
			const auto bytes = image.AccountedSize();
			census.images++;
			census.bytes += bytes;
			census.host_bytes += m_graphics.ImageAllocationBytes(image.backing);
			census.gpu_written_bytes += image.IsGpuModified() ? bytes : 0;
			if (image.bindless_pinned) {
				census.pinned_images++;
				census.pinned_bytes += bytes;
			}
			entries.push_back({image.info.data.address, image.info.data.size, image.bindless_pinned});
		});
	}
	// By address, the larger range first where two begin together.
	std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
		return a.address != b.address ? a.address < b.address : a.size > b.size;
	});
	const auto covered = [&](bool pinned_only) {
		uint64_t sum = 0, end = 0;
		for (const auto& e: entries) {
			if (pinned_only && !e.pinned) {
				continue;
			}
			const auto e_end = e.address + e.size;
			if (e_end > end) {
				sum += e_end - std::max(e.address, end);
				end = e_end;
			}
		}
		return sum;
	};
	census.covered_bytes        = covered(false);
	census.pinned_covered_bytes = covered(true);
	uint64_t reach = 0; // the end of the ranges before this one
	for (size_t i = 0; i < entries.size(); i++) {
		const auto& e     = entries[i];
		const auto  e_end = e.address + e.size;
		if (i != 0 && e_end <= reach) {
			census.inside_images++;
			census.inside_bytes += e.size;
			if (entries[i - 1].address == e.address && entries[i - 1].size == e.size) {
				census.same_range_images++;
				census.same_range_bytes += e.size;
			}
		}
		reach = std::max(reach, e_end);
		// Committed bytes from the range's first byte on (asked outside the cache's lock).
		const auto mapped = Libs::LibKernel::Memory::TryClampRangeSize(e.address, e.size);
		if (mapped < e.size) {
			census.unmapped_images++;
			census.unmapped_bytes += e.size - mapped;
		}
	}
	return census;
}

void TextureCache::SetBindlessEvictable(std::span<const ImageId> ids) {
	std::scoped_lock lock {m_lock};
	m_bindless_evictable.clear();
	m_bindless_evictable.insert(ids.begin(), ids.end());
}

void TextureCache::ProcessDownloadImages() {
	std::scoped_lock lock {m_lock};
	for (const auto id: m_download_images) {
		const auto owner = m_slot_images.try_get(id);
		if (owner != nullptr && owner->registered && owner->IsGpuModified()) {
			(void)DownloadImageMemory(id);
		}
	}
	m_download_images.clear();
}


// ---------------------------------------------------------------------------------------------------------------
// [tex-offload] (texOffload.h, KYTY_TEX_OFFLOAD=1). Las texturas viven solo en la VRAM: ver texOffload.h.
// ---------------------------------------------------------------------------------------------------------------

namespace {
constexpr uint64_t OffloadPage = 0x1000;
// Fotogramas sin cambios antes de comprobar una imagen (los render targets que se redibujan no entran).
constexpr uint64_t OffloadQuietFrames = 120;
// Anillo de comprobacion: un bufer de lectura de 64 MB hecho una vez (ninguna reserva por imagen en el hilo de la
// GPU). Por fotograma se graban como mucho 8 MB de descargas (copias de la GPU dentro del cmdbuf normal; la
// comparacion la hace el trabajador cuando la marca termino). Una imagen mayor que el anillo no entra ("grande").
constexpr uint64_t OffloadRingBytes   = 64ull << 20u;
constexpr uint64_t OffloadFrameBudget = 8ull << 20u;
constexpr uint64_t OffloadMaxArmsPerFrame = 32;
uint64_t OffloadNowUs() {
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
	                                 std::chrono::steady_clock::now().time_since_epoch())
	                                 .count());
}
} // namespace

bool TextureCache::OffloadRecordDownload(Image& image, Buffer& destination, uint64_t offset) {
	if (!m_scheduler.Active() || m_scheduler.Current().IsInvalid()) {
		return false;
	}
	auto transfer = BuildDownload(image);
	if (!transfer.valid || transfer.depth_target) {
		return false;
	}
	// El estado de la imagen como lo dejo su ultimo uso: la descarga la pasa a TransferSrc y aqui se devuelve
	// a ese mismo estado (las imagenes fijadas en la tabla bindless se muestrean con el suyo sin otra transicion).
	// Sin estado conocido (nunca inicializada, o por subrecursos) no se descarga.
	const auto previous = image.backing.state;
	if (previous.layout == vk::ImageLayout::eUndefined || !image.backing.subresource_states.empty()) {
		return false;
	}
	const auto size = image.info.data.size;
	m_scheduler.EndRendering();
	auto recorder = m_scheduler.Current().Recorder();
	// Cero en lo que la descarga no escribe (relleno), en la GPU: la comprobacion y la vuelta parten de lo mismo.
	recorder.fillBuffer(destination.Handle(), offset, Common::AlignUp(size, 4), 0);
	vk::MemoryBarrier fill_done {};
	fill_done.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
	fill_done.dstAccessMask = vk::AccessFlagBits::eTransferWrite | vk::AccessFlagBits::eShaderWrite |
	                          vk::AccessFlagBits::eShaderRead;
	recorder.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
	                         vk::PipelineStageFlagBits::eTransfer | vk::PipelineStageFlagBits::eComputeShader, {}, 1,
	                         &fill_done, 0, nullptr, 0, nullptr);
	DownloadImage(image, destination, offset, size, std::move(transfer));
	if (previous.layout != vk::ImageLayout::eTransferSrcOptimal || image.backing.state.layout != previous.layout) {
		image.Transit(previous.layout, previous.access_mask, {}, m_scheduler.Current().Recorder());
	}
	NoteBindlessStateChange(image);
	vk::BufferMemoryBarrier barrier {};
	barrier.srcAccessMask = vk::AccessFlagBits::eMemoryWrite | vk::AccessFlagBits::eTransferWrite |
	                        vk::AccessFlagBits::eShaderWrite;
	barrier.dstAccessMask       = vk::AccessFlagBits::eHostRead;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.buffer              = destination.Handle();
	barrier.offset              = offset;
	barrier.size                = Common::AlignUp(size, 4);
	m_scheduler.EndRendering();
	m_scheduler.Current().Recorder().pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
	                                               vk::PipelineStageFlagBits::eHost, {}, 0, nullptr, 1, &barrier, 0,
	                                               nullptr);
	return true;
}

void TextureCache::OffloadGuard(Image& image, TexOffload::Kind kind) {
	if (!TexOffload::Enabled()) {
		return;
	}
	image.offload_epoch++;
	image.offload_quiet_frame = m_graphics.presented_frames.load(std::memory_order_relaxed);
	if (image.offload_state == 2) {
		// La descarga se graba antes del cambio; la RAM se rellena cuando llegue (o cuando alguien la necesite).
		const uint64_t begin = Common::AlignUp(image.info.data.address, OffloadPage);
		(void)OffloadStartRestore(begin, kind);
	}
	image.offload_state = 0;
}

void TextureCache::OffloadForget(uint64_t begin) {
	const auto it = m_offload_dropped.find(begin);
	if (it == m_offload_dropped.end()) {
		return;
	}
	const uint64_t bytes = it->second.end - begin;
	if (auto* image = m_slot_images.try_get(it->second.id); image != nullptr && image->offload_state == 2) {
		image->offload_state = 0;
	}
	{
		ProtectReasonScope reason {"tex-offload"};
		m_page_manager.UpdateAccessWatchers<false>(begin, bytes);
	}
	TexOffload::Remove(begin);
	m_offload_dropped.erase(it);
}

bool TextureCache::OffloadStartRestore(uint64_t begin, TexOffload::Kind kind) {
	if (m_offload_restoring.contains(begin)) {
		return true;
	}
	const auto it = m_offload_dropped.find(begin);
	if (it == m_offload_dropped.end()) {
		return false;
	}
	auto&           state = *it->second.state;
	std::lock_guard state_lock(state.mutex); // (el trabajador lo toma solo para su hash + soltar)
	if (state.state.load() != TexOffload::State::Dropped) {
		// Aun no soltada (o el trabajador no la solto): la RAM vale. Se anula, sin descarga.
		state.state.store(TexOffload::State::Cancelled);
		OffloadForget(begin);
		return true;
	}
	auto* image = m_slot_images.try_get(it->second.id);
	if (image == nullptr || image->offload_state != 2) {
		// No puede pasar: toda salida de una imagen soltada pasa por OffloadGuard.
		TexOffload::NoteLost(begin, it->second.end - begin);
		return false;
	}
	OffloadRestore restore;
	restore.start   = std::chrono::steady_clock::now();
	restore.staging = std::make_shared<Buffer>(m_graphics, m_scheduler, MemoryUsage::Download, 0, AllFlags,
	                                           Common::AlignUp(image->info.data.size, 4));
	if (restore.staging->Mapped().data() == nullptr || !OffloadRecordDownload(*image, *restore.staging, 0)) {
		TexOffload::NoteLost(begin, it->second.end - begin);
		return false;
	}
	state.state.store(TexOffload::State::Restoring);
	restore.end        = it->second.end;
	restore.image_addr = it->second.image_addr;
	restore.tick       = m_scheduler.CurrentTick();
	restore.kind       = kind;
	m_offload_restoring.emplace(begin, std::move(restore));
	m_offload_dropped.erase(it);
	image->offload_state = 0;
	return true;
}

void TextureCache::OffloadFinishRestore(uint64_t begin, bool wait) {
	const auto it = m_offload_restoring.find(begin);
	if (it == m_offload_restoring.end()) {
		return;
	}
	auto& r = it->second;
	if (!m_scheduler.IsFree(r.tick)) {
		if (!wait) {
			return;
		}
		m_scheduler.Wait(r.tick); // (solo cuando alguien necesita los bytes ya: fallo de CPU o lectura del emulador)
	}
	const uint64_t bytes = r.end - begin;
	r.staging->Invalidate(begin - r.image_addr, bytes);
	{
		TexOffload::t_restoring = true;
		const bool ok = LibKernel::Memory::TryWriteBacking(begin, r.staging->Mapped().data() + (begin - r.image_addr), bytes);
		TexOffload::t_restoring = false;
		if (!ok) {
			TexOffload::NoteLost(begin, bytes); // (desmapeado ya: nada que leer)
		}
	}
	{
		ProtectReasonScope reason {"tex-offload"};
		m_page_manager.UpdateAccessWatchers<false>(begin, bytes);
	}
	TexOffload::Remove(begin);
	TexOffload::NoteReleased(bytes);
	TexOffload::NoteRestore(r.kind, bytes,
	                        static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
	                                                  std::chrono::steady_clock::now() - r.start)
	                                                  .count()));
	m_scheduler.DeferOperation([staging = std::move(r.staging)]() mutable { staging.reset(); });
	m_offload_restoring.erase(it);
}

void TextureCache::OffloadRestoreRangeLocked(uint64_t vaddr, uint64_t size, TexOffload::Kind kind) {
	const auto entries = TexOffload::Find(vaddr, size);
	if (entries.empty()) {
		return;
	}
	for (const auto& e: entries) {
		if (!m_offload_restoring.contains(e.begin)) {
			(void)OffloadStartRestore(e.begin, kind);
		}
	}
	for (const auto& e: entries) {
		OffloadFinishRestore(e.begin, true);
	}
	// La proteccion de las paginas devueltas, aplicada antes de volver al que espera (el acceso se repite).
	DrainProtectionHelper(ProtectDrainReason::Fault);
}

void TextureCache::OffloadRestoreRange(uint64_t vaddr, uint64_t size, TexOffload::Kind kind) {
	if (!TexOffload::Overlaps(vaddr, size)) {
		return;
	}
	if (m_lock.HeldByThisThread()) {
		OffloadRestoreRangeLocked(vaddr, size, kind);
		return;
	}
	std::scoped_lock lock {m_lock};
	OffloadRestoreRangeLocked(vaddr, size, kind);
}

void TextureCache::OffloadSkip(Image& image, TexOffload::Skip skip) {
	if (image.offload_skip_epoch != image.offload_epoch) {
		image.offload_skip_epoch = image.offload_epoch;
		TexOffload::NoteSkip(skip);
	}
}

// Solo comprobaciones baratas (sin mutex de la memoria fisica ni de AMPR: esas van en el trabajador).
bool TextureCache::OffloadEligible(Image& image, uint64_t frame) {
	using TexOffload::Skip;
	if (!image.registered || image.offload_state != 0 || image.info.data.Empty() || image.backing.image == nullptr ||
	    image.IsCpuDirty() || image.IsBufferModified() || image.binding.is_target ||
	    frame < image.offload_quiet_frame + OffloadQuietFrames || image.offload_skip_epoch == image.offload_epoch) {
		return false;
	}
	const uint64_t addr  = image.info.data.address;
	const uint64_t size  = image.info.data.size;
	const uint64_t begin = Common::AlignUp(addr, OffloadPage);
	const uint64_t end   = Common::AlignDown(addr + size, OffloadPage);
	if (image.sparse.sparse) {
		OffloadSkip(image, Skip::Sparse);
		return false;
	}
	if (image.depth_id || image.info.IsDepth() || image.info.HasStencil() || image.usage.depth_target) {
		OffloadSkip(image, Skip::DepthStencil);
		return false;
	}
	if (end <= begin) {
		OffloadSkip(image, Skip::NoPage);
		return false;
	}
	if (TexOffload::HelperTouched(addr, size)) {
		OffloadSkip(image, Skip::Helper);
		return false;
	}
	if (Common::AlignUp(size, 256) > OffloadRingBytes) {
		OffloadSkip(image, Skip::TooBig);
		return false;
	}
	if (FindImagesInRegion(addr, size, true).size() != 1) {
		OffloadSkip(image, Skip::Overlap);
		return false;
	}
	switch (m_buffer_cache.TexOffloadConflict(addr, size)) {
		case 1: OffloadSkip(image, Skip::Shared); return false;
		case 2: OffloadSkip(image, Skip::GpuDirty); return false;
		default: break;
	}
	// Solo los caminos de descarga que el emulador ya usa (render targets, storage): formatos sin bloques
	// comprimidos (BC/ASTC) e imagenes no volumetricas, con un estado conocido. La descarga de texturas
	// comprimidas o 3D por el tiler nunca se ejercito: un fallo ahi cuelga la GPU (device lost).
	const auto block = vk::blockExtent(image.backing.format);
	if (block[0] != 1 || block[1] != 1 || image.info.IsVolume() || image.backing.image_type == vk::ImageType::e3D ||
	    image.backing.state.layout == vk::ImageLayout::eUndefined || !image.backing.subresource_states.empty() ||
	    !BuildDownload(image).valid) {
		OffloadSkip(image, Skip::NoDownload);
		return false;
	}
	return !TexOffload::Overlaps(begin, end - begin);
}

void TextureCache::OffloadArm(OffloadCheck& check, const TexOffload::CheckResult& result) {
	using TexOffload::Skip;
	auto* image = m_slot_images.try_get(check.id);
	const bool same = image != nullptr && image->offload_state == 1 && image->offload_epoch == check.epoch;
	if (image != nullptr && image->offload_state == 1) {
		image->offload_state = 0;
	}
	if (!same) {
		TexOffload::NoteSkip(Skip::Changed);
		return;
	}
	if (!result.ok) {
		if (result.skip == Skip::Amm || result.skip == Skip::Apr) {
			TexOffload::NoteSkip(result.skip); // pasajero: se reintenta
		} else {
			OffloadSkip(*image, result.skip);
		}
		return;
	}
	// Otra vez lo barato (pudo cambiar algo mientras la GPU descargaba y el trabajador comparaba).
	const auto saved_quiet     = image->offload_quiet_frame;
	image->offload_quiet_frame = 0;
	const bool eligible        = OffloadEligible(*image, UINT64_MAX / 2);
	image->offload_quiet_frame = saved_quiet;
	if (!eligible) {
		return;
	}
	const uint64_t addr  = image->info.data.address;
	const uint64_t begin = Common::AlignUp(addr, OffloadPage);
	const uint64_t end   = Common::AlignDown(addr + image->info.data.size, OffloadPage);
	// Vigiladas (la proteccion la aplica el ayudante, sin esperar aqui); el trabajador espera al ayudante, vuelve
	// a comparar (hash) y suelta. Toda vuelta antes de eso solo anula (la RAM aun vale).
	TexOffload::Entry entry {begin, end, static_cast<uint32_t>(check.id.index), std::make_shared<TexOffload::EntryState>()};
	TexOffload::Add(entry);
	m_offload_dropped[begin] = {check.id, end, addr, image->info.data.size, entry.state};
	image->offload_state     = 2;
	{
		ProtectReasonScope reason {"tex-offload"};
		m_page_manager.UpdateAccessWatchers<true>(begin, end - begin);
	}
	TexOffload::PostDrop(entry, result.hash_lo, result.hash_hi);
}

void TextureCache::RunTexOffload() {
	if (!TexOffload::Enabled()) {
		return;
	}
	static const bool off = [] {
		if (DrawPipe::Enabled()) {
			std::fprintf(stderr, "[tex-offload] apagado: KYTY_DRAW_PIPE=1 (el hilo de dibujo no puede pedir vueltas)\n");
			return true;
		}
		std::fprintf(stderr, "[tex-offload] encendido (KYTY_TEX_OFFLOAD=1): texturas solo en VRAM tras comprobarlas\n");
		return false;
	}();
	if (off) {
		return;
	}
	const uint64_t   t0 = OffloadNowUs();
	uint64_t         arm_us = 0;
	std::scoped_lock lock {m_lock};
	// Vueltas que ya llegaron (sin esperar).
	for (auto it = m_offload_restoring.begin(); it != m_offload_restoring.end();) {
		const auto begin = it->first;
		++it;
		OffloadFinishRestore(begin, false);
	}
	// Lo que el trabajador no solto: la RAM vale, fuera la vigilancia.
	for (uint64_t begin = 0; TexOffload::TakeCancelled(&begin);) {
		const auto it = m_offload_dropped.find(begin);
		if (it != m_offload_dropped.end() && it->second.state->state.load() == TexOffload::State::Cancelled) {
			OffloadForget(begin);
		}
	}
	if (m_offload_ring == nullptr) {
		m_offload_ring = std::make_shared<Buffer>(m_graphics, m_scheduler, MemoryUsage::Download, 0, AllFlags, OffloadRingBytes);
		if (m_offload_ring->Mapped().data() == nullptr) {
			std::fprintf(stderr, "[tex-offload] apagado: sin anillo de lectura\n");
			m_offload_ring.reset();
			return;
		}
	}
	// Descargas terminadas: al trabajador (sin esperar ninguna).
	for (auto& c: m_offload_checks) {
		if (c.posted) {
			continue;
		}
		if (!m_scheduler.IsFree(c.tick)) {
			break; // (en orden de marca)
		}
		const auto& image = m_slot_images.try_get(c.id);
		c.posted          = true;
		uint64_t addr = 0, size = 0;
		if (image != nullptr) {
			addr = image->info.data.address;
			size = image->info.data.size;
		}
		m_offload_ring->Invalidate(c.offset, c.bytes);
		TexOffload::PostCheck({c.token, addr, size, Common::AlignUp(addr, OffloadPage), Common::AlignDown(addr + size, OffloadPage),
		                       m_offload_ring->Mapped().data() + c.offset});
		if (image == nullptr || size == 0) {
			// (se va: el trabajador contestara "alias" o "cambio"; la epoca ya no coincide)
		}
	}
	// Resultados (FIFO): el anillo se libera en orden; las buenas se arman.
	{
		const uint64_t a0 = OffloadNowUs();
		uint64_t       armed = 0;
		for (TexOffload::CheckResult r; armed < OffloadMaxArmsPerFrame && TexOffload::TakeCheckResult(&r); armed++) {
			// El trabajador contesta en orden (FIFO). Un resultado de una comprobacion ya descartada (token menor que
			// la cabeza) se ignora; uno posterior a la cabeza dice que las anteriores no tendran respuesta: se
			// descartan (su hueco del anillo se libera en orden, su imagen vuelve a 0) hasta llegar a la suya.
			if (m_offload_checks.empty() || r.token < m_offload_checks.front().token) {
				continue;
			}
			while (!m_offload_checks.empty() && m_offload_checks.front().token < r.token) {
				static std::atomic<uint32_t> told {0};
				if (told.fetch_add(1) < 8) {
					std::fprintf(stderr, "[tex-offload] AVISO: comprobacion sin respuesta descartada\n");
				}
				const auto head = m_offload_checks.front();
				m_offload_checks.pop_front();
				m_offload_ring_tail += head.bytes;
				if (auto* im = m_slot_images.try_get(head.id); im != nullptr && im->offload_state == 1) {
					im->offload_state = 0;
				}
			}
			if (m_offload_checks.empty() || m_offload_checks.front().token != r.token) {
				continue;
			}
			auto check = m_offload_checks.front();
			m_offload_checks.pop_front();
			m_offload_ring_tail += check.bytes;
			OffloadArm(check, r);
		}
		arm_us = OffloadNowUs() - a0;
	}
	// Nuevas comprobaciones: candidatas buscadas cada 8 fotogramas; grabadas como mucho 8 MB por fotograma.
	const uint64_t frame = m_graphics.presented_frames.load(std::memory_order_relaxed);
	if (m_offload_candidates.empty() && frame >= m_offload_scan_frame + 8) {
		m_offload_scan_frame = frame;
		uint64_t picked      = 0;
		m_slot_images.ForEach([&](ImageId id, Image& image) {
			if (picked < 4 * OffloadFrameBudget && OffloadEligible(image, frame)) {
				m_offload_candidates.push_back(id);
				picked += image.info.data.size;
			}
		});
		std::reverse(m_offload_candidates.begin(), m_offload_candidates.end());
	}
	for (uint64_t recorded = 0; !m_offload_candidates.empty() && recorded < OffloadFrameBudget;) {
		const auto id    = m_offload_candidates.back();
		auto*      image = m_slot_images.try_get(id);
		if (image == nullptr || !OffloadEligible(*image, frame)) {
			m_offload_candidates.pop_back();
			continue;
		}
		const uint64_t bytes = Common::AlignUp(image->info.data.size, 256);
		// Sitio contiguo en el anillo (lo que no cabe al final salta al principio, contando el hueco).
		uint64_t at  = m_offload_ring_head % OffloadRingBytes;
		uint64_t pad = at + bytes > OffloadRingBytes ? OffloadRingBytes - at : 0;
		if (m_offload_ring_head + pad + bytes - m_offload_ring_tail > OffloadRingBytes) {
			break; // anillo lleno: el trabajador aun no contesto
		}
		if (pad != 0) {
			// El hueco se libera con la comprobacion anterior: se suma a la siguiente que se encola.
			at = 0;
		}
		if (!OffloadRecordDownload(*image, *m_offload_ring, at)) {
			OffloadSkip(*image, TexOffload::Skip::NoDownload);
			m_offload_candidates.pop_back();
			continue;
		}
		m_offload_ring_head += pad + bytes;
		image->offload_state = 1;
		TexOffload::NoteVerify(image->info.data.size);
		m_offload_checks.push_back({++m_offload_token, id, image->offload_epoch, m_scheduler.CurrentTick(), at, pad + bytes, false});
		m_offload_candidates.pop_back();
		recorded += bytes;
	}
	TexOffload::NoteGpuThreadFrame(OffloadNowUs() - t0 - arm_us, arm_us);
	TexOffload::Report();
}

} // namespace Libs::Graphics
