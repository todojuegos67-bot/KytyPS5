#include "graphics/host_gpu/renderer/image/image.h"

#include "common/assert.h"
#include "common/profiler.h"
#include "graphics/host_gpu/renderer/cache/streamBuffer.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/renderTarget.h"
#include "kernel/memory.h"
#include "live-counters.h"
#include "live-trace.h"
#include "local/vram-recorte.h"
#include "speculation-state.h"

#include <vulkan/vulkan_format_traits.hpp>
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <xxhash.h>

extern "C" {
extern volatile std::atomic_uint32_t kyty_local_speculate_mode; // KYTY_SPECULATE (graphics/guest_gpu/speculation.cpp)
}

extern "C" {
// 1: drop a repeated-write barrier that repeats an identical transition of the
// same image inside one transit group.
volatile std::atomic<uint32_t> kyty_local_image_barrier_dedupe {1};
// KYTY_DRAW_READ_AFTER_WRITE=1: a draw that reads an image it writes keeps the barrier after the last draw's write
// (Image::GetBarriers; TableDraw transits its set every time), so overlapping deferred decals keep all their pixels
// (issue #315). Off by default: ~750 barriers a frame at Boletaria, 72.9 -> 61.1 fps on an RTX 5090 without the 60 fps
// cap (a framebuffer-local barrier inside the render pass cost the same: the fragment work drains either way).
volatile std::atomic<uint32_t> kyty_local_draw_read_after_write {0};
}

namespace Libs::Graphics {

namespace {

// A group is opened and read by the thread that records the commands (each translating thread its own; ids are
// unique across them). Zero means no group is open, so nothing can match it and nothing is skipped.
thread_local uint64_t g_transit_group = 0;
std::atomic<uint64_t> g_transit_group_next {1};

std::atomic<uint64_t> g_image_serial_next {1};

std::atomic<uint64_t> g_image_state_epoch {1};

[[nodiscard]] inline bool DedupeTransitGroups() {
	return kyty_local_image_barrier_dedupe.load(std::memory_order_relaxed) != 0;
}

[[nodiscard]] vk::ImageType HostImageType(Prospero::ImageType type) {
	switch (type) {
		case Prospero::ImageType::kColor1D: return vk::ImageType::e1D;
		case Prospero::ImageType::kColor3D: return vk::ImageType::e3D;
		case Prospero::ImageType::kColor2D: return vk::ImageType::e2D;
		default: EXIT("non-base image type: %u\n", static_cast<uint32_t>(type));
	}
}

[[nodiscard]] vk::ImageCreateFlags ImageCreateFlags(const GraphicContext& graphics,
                                                   const ImageInfo& info) {
	vk::ImageCreateFlags flags {};
	if (DepthAspectTransferFormat(info.pixel_format) == vk::Format::eUndefined) {
		flags |= vk::ImageCreateFlagBits::eMutableFormat;
		flags |= vk::ImageCreateFlagBits::eExtendedUsage;
		if (info.IsBlock() && graphics.supports_block_texel_view) {
			flags |= vk::ImageCreateFlagBits::eBlockTexelViewCompatible;
		}
	}
	if (info.IsVolume()) {
		flags |= vk::ImageCreateFlagBits::e2DArrayCompatible;
	}
	return flags;
}

[[nodiscard]] bool HasFormatFeature(vk::FormatProperties      properties,
                                    vk::FormatFeatureFlagBits feature) {
	return static_cast<bool>(properties.optimalTilingFeatures & feature);
}

[[nodiscard]] vk::ImageUsageFlags ImageUsageFlags(GraphicContext& graphics, const ImageInfo& info) {
	if (info.IsBlock()) {
		return vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst |
		       vk::ImageUsageFlagBits::eSampled;
	}
	const auto properties = graphics.GetFormatProperties(info.pixel_format);
	auto       usage = vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst;
	if (HasFormatFeature(properties, vk::FormatFeatureFlagBits::eSampledImage)) {
		usage |= vk::ImageUsageFlagBits::eSampled;
	}
	if (DepthAspectTransferFormat(info.pixel_format) != vk::Format::eUndefined) {
		usage |= vk::ImageUsageFlagBits::eDepthStencilAttachment;
		if (graphics.attachment_feedback_loop_enabled && (usage & vk::ImageUsageFlagBits::eSampled)) {
			usage |= vk::ImageUsageFlagBits::eAttachmentFeedbackLoopEXT;
		}
		return usage;
	}
	if (HasFormatFeature(properties, vk::FormatFeatureFlagBits::eColorAttachment)) {
		usage |= vk::ImageUsageFlagBits::eColorAttachment;
	}
	if (info.samples == 1) {
		usage |= vk::ImageUsageFlagBits::eStorage;
	}
	return usage;
}

void ValidateOptionalRange(GuestRange range, const char* name) {
	if (!range.ValidOrEmpty()) {
		EXIT("invalid %s image range: address=0x%016llx size=0x%016llx\n", name,
		     static_cast<unsigned long long>(range.address),
		     static_cast<unsigned long long>(range.size));
	}
}

} // namespace

vk::ImageAspectFlags Image::FullAspectMask(vk::Format format) noexcept {
	switch (format) {
		case vk::Format::eD16Unorm:
		case vk::Format::eX8D24UnormPack32:
		case vk::Format::eD32Sfloat: return vk::ImageAspectFlagBits::eDepth;
		case vk::Format::eS8Uint: return vk::ImageAspectFlagBits::eStencil;
		case vk::Format::eD16UnormS8Uint:
		case vk::Format::eD24UnormS8Uint:
		case vk::Format::eD32SfloatS8Uint:
			return vk::ImageAspectFlagBits::eDepth | vk::ImageAspectFlagBits::eStencil;
		default: return vk::ImageAspectFlagBits::eColor;
	}
}

// StateLock found the lock held. A hold copies a few states, so a short spin usually takes it. After that the taker
// marks the lock (2) and sleeps on it until it is let go. The holder that finds the mark wakes one sleeper, which takes
// the lock as marked, so a sleeper behind it is woken in turn.
void Image::LockStateContended() const noexcept {
	for (uint32_t spin = 0; spin < 256; ++spin) {
		_mm_pause();
		uint32_t expected = 0;
		if (state_busy.load(std::memory_order_relaxed) == 0 &&
		    state_busy.compare_exchange_weak(expected, 1, std::memory_order_acquire, std::memory_order_relaxed))
			return;
	}
	while (state_busy.exchange(2, std::memory_order_acquire) != 0) state_busy.wait(2, std::memory_order_relaxed);
}

// A speculative translation's image state (speculation-state.h): its own, from the image's when it first used it;
// the open segment notes how it found it.
Spec::ImageEntry* Image::SpeculativeEntry() {
	auto* spec = Spec::Current();
	if (spec == nullptr) return nullptr;
	++spec->overlay_gen; // (any entry taken: a worker's table draw in place, TableDraw)
	const auto [found, inserted] = spec->overlay_index.try_emplace(this, spec->overlay.size());
	Spec::ImageEntry* entry      = nullptr;
	if (inserted) {
		// (As a speculation before it not committed yet leaves it: the commit then finds it there.)
		const auto* chain = spec->ChainImage(this, serial);
		entry             = &spec->overlay.emplace_back();
		entry->image      = this;
		entry->serial     = serial;
		if (chain != nullptr) {
			entry->state        = chain->state;
			entry->subresources = chain->subresources;
			entry->group        = chain->group;
		} else {
			const StateLock lock(*this);
			entry->state        = backing.state;
			entry->subresources = backing.subresource_states;
			entry->group        = transit_group;
		}
	} else {
		entry = &spec->overlay[found->second];
		// An entry of another image object that had this address (its slot erased and taken again within the
		// translation, after an area travel's unmap: slot chunks do not move): its states are that image's, sized for its
		// levels and layers. Refused (RecorderRefusal): from a draw's path the translation is dropped and its packets done
		// in order (Speculation::Translate); from inside a handler's packet (a dispatch's storage image, say) that packet is
		// refused (ProcessPm4Spec: Spec::Refuse, a hole when nothing was recorded).
		if (entry->serial != serial) [[unlikely]] {
			static std::atomic<uint64_t> refused {0}; // (one line each of the first 16, then every 256th)
			if (const auto n = refused.fetch_add(1, std::memory_order_relaxed) + 1; n <= 16 || n % 256 == 0) {
				std::printf("Image: a speculation's overlay entry of another image at the same object (serial %llu, now %llu, "
				            "addr=0x%llx): refused, %llu times\n",
				            static_cast<unsigned long long>(entry->serial), static_cast<unsigned long long>(serial),
				            static_cast<unsigned long long>(info.data.address), static_cast<unsigned long long>(n));
				std::fflush(stdout);
			}
			throw CommandScheduler::RecorderRefusal {"image overlay entry of another image"};
		}
	}
	if (!entry->used) {
		entry->used               = true;
		entry->found              = entry->state;
		entry->found_subresources = entry->subresources;
		entry->found_group        = entry->group;
		// (A GPU buffer write over it before the commit reaches this segment leaves it to be uploaded first: Speculation's
		// CommitSegments.)
		entry->found_buffer_modified = IsBufferModified();
		entry->found_stencil_modified = IsStencilModified(); // (its stencil plane's, as above: spec_copy_image_refuse)
		// (A CPU write since: spec_set_cpu_dirty_stop. The validity first: a write between the two reads moves it.)
		entry->found_validity        = validity.load(std::memory_order_acquire);
		entry->found_cpu_dirty       = IsCpuDirty();
		entry->sample_lo             = UINT32_MAX; // (redo_level_precise: the segment's accesses, from its first)
		entry->sample_hi             = 0;
		entry->sample_other          = false;
		entry->layer_lo              = UINT32_MAX; // (spec_pool_layers: the segment's accesses' layers, from its first)
		entry->layer_hi              = 0;
		entry->layer_other           = false;
		entry->layer_nontarget       = 0;
		entry->writes                = 0;
		entry->not_sampled           = false;
		spec->used.push_back(found->second);
	}
	return entry;
}

const Image::Barriers& Image::GetBarriers(vk::ImageLayout                      destination_layout,
                                   vk::AccessFlags2                     destination_access,
                                   vk::PipelineStageFlags2              destination_stage,
                                   std::optional<ImageSubresourceRange> range, bool read_after_write) {
	// (Behind a plain global: KYTY_SPECULATE unset, no call and no thread-local read per barrier.)
	auto* const entry = ::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 ? SpeculativeEntry() : nullptr;
	if (range && info.IsVolume()) {
		range->base_layer  = 0;
		range->layer_count = 1;
	}
	// redo_level_precise (speculation-state.h ImageEntry): every access of a speculation's segment to the image, recorded
	// whatever the switch (a switch moved mid-translation must not leave a segment's record short).
	if (entry != nullptr) {
		if (destination_layout == vk::ImageLayout::eShaderReadOnlyOptimal &&
		    destination_access == vk::AccessFlags2 {vk::AccessFlagBits2::eShaderRead} && range && range->base_level != 0 &&
		    range->level_count != 0) {
			entry->sample_lo = std::min(entry->sample_lo, range->base_level);
			entry->sample_hi = std::max(entry->sample_hi, range->base_level + range->level_count);
		} else {
			entry->sample_other = true;
		}
		if (destination_layout != vk::ImageLayout::eShaderReadOnlyOptimal ||
		    destination_access != vk::AccessFlags2 {vk::AccessFlagBits2::eShaderRead})
			entry->not_sampled = true; // (Spec::ImageUse::not_sampled)
		// (spec_pool_layers: every access's layers, whatever the switch; no range, or none counted: the whole image.)
		if (range && range->layer_count != 0) {
			entry->layer_lo = std::min(entry->layer_lo, range->base_layer);
			entry->layer_hi = std::max(entry->layer_hi, range->base_layer + range->layer_count);
		} else {
			entry->layer_other = true;
		}
		// (spec_pool_layers: an access not as a depth attachment: a depth layout with attachment access only, else not; the
		// first such access's kind kept.)
		if (entry->layer_nontarget == 0) {
			using Layout             = vk::ImageLayout;
			using Access             = vk::AccessFlagBits2;
			using Use                = Spec::ImageUse;
			constexpr auto attach    = Access::eDepthStencilAttachmentRead | Access::eDepthStencilAttachmentWrite;
			const auto     has       = [&](vk::AccessFlags2 bits) { return static_cast<bool>(destination_access & bits); };
			const bool     depth_lay = destination_layout == Layout::eDepthStencilAttachmentOptimal ||
			                       destination_layout == Layout::eDepthAttachmentOptimal ||
			                       destination_layout == Layout::eDepthStencilReadOnlyOptimal ||
			                       destination_layout == Layout::eDepthReadOnlyOptimal ||
			                       destination_layout == Layout::eDepthAttachmentStencilReadOnlyOptimal ||
			                       destination_layout == Layout::eDepthReadOnlyStencilAttachmentOptimal;
			if (!depth_lay || !static_cast<bool>(destination_access) || has(~vk::AccessFlags2 {attach})) {
				if (destination_layout == Layout::eGeneral)
					entry->layer_nontarget = Use::NontargetGeneral;
				else if (has(Access::eShaderWrite | Access::eShaderStorageWrite | Access::eShaderStorageRead))
					entry->layer_nontarget = Use::NontargetStorage;
				else if (has(Access::eTransferRead | Access::eTransferWrite) || destination_layout == Layout::eTransferSrcOptimal ||
				         destination_layout == Layout::eTransferDstOptimal)
					entry->layer_nontarget = Use::NontargetTransfer;
				else if (depth_lay && has(attach) && has(Access::eShaderRead | Access::eShaderSampledRead))
					entry->layer_nontarget = Use::NontargetFolded;
				else if (has(Access::eShaderRead | Access::eShaderSampledRead))
					entry->layer_nontarget = Use::NontargetSampled;
				else
					entry->layer_nontarget = Use::NontargetOther;
			}
		}
		// (Its write accesses, by kind: Spec::ImageUse::writes.)
		using Access = vk::AccessFlagBits2;
		if (static_cast<bool>(destination_access & (Access::eColorAttachmentWrite | Access::eDepthStencilAttachmentWrite)))
			entry->writes |= Spec::ImageUse::WriteTarget;
		if (static_cast<bool>(destination_access & (Access::eShaderWrite | Access::eShaderStorageWrite)))
			entry->writes |= Spec::ImageUse::WriteStorage;
		if (static_cast<bool>(destination_access & (Access::eTransferWrite | Access::eHostWrite | Access::eMemoryWrite)))
			entry->writes |= Spec::ImageUse::WriteOther;
	}
	// (vram-recorte: a trimmed image's whole is its levels [recorte, levels); with recorte 0, as before.)
	const bool partial =
	    range && (range->base_level != recorte || range->level_count != info.resources.levels - recorte ||
	              range->base_layer != 0 || range->layer_count != info.resources.layers);

	// Reused per thread (each caller records the barriers before the next transition): a vector
	// per transition was one of the render thread's most frequent allocations.
	thread_local Barriers barriers;
	barriers.clear();
	// Guest draws and dispatches repeating a shader write in the same layout and access are ordered by the
	// guest's own barriers (partial flushes and cache events record full barriers, EmitGlobalBarrier), as on
	// the console, where nothing else orders the storage writes of consecutive draws: no barrier between them
	// (each was also a render pass break: ~800 per frame in the deferred decal pass). A repeated write after
	// any other access (an upload, a copy, the emulator's own compute) keeps its barrier.
	// `read_after_write` (with KYTY_DRAW_READ_AFTER_WRITE=1): a draw that reads the image it writes (bound both as a
	// texture and as storage: the deferred decals' G-buffer, each decal reading what it blends into) keeps it too.
	// The game puts no barrier between its decals; on the console the pixels of consecutive draws run nearly in order
	// and an overlapping decal read what the one before it wrote, while a PC GPU runs them together: a decal reads the
	// G-buffer from before the last one's write and writes it back over it, which loses that decal's pixels in 2x2
	// blocks (the Nexus candles' wax, castle walls in 1-3: issue #315). A draw's own bindings share one barrier.
	read_after_write = read_after_write && kyty_local_draw_read_after_write.load(std::memory_order_relaxed) != 0;
	const bool     guest        = g_transit_group != 0;
	constexpr auto write_access = vk::AccessFlagBits2::eTransferWrite | vk::AccessFlagBits2::eShaderWrite |
	                              vk::AccessFlagBits2::eMemoryWrite;
	const auto     in_place     = [&](const VulkanImageState& state, uint64_t group) {
		const bool repeated_write = static_cast<bool>(state.access_mask & write_access);
		return state.layout == destination_layout && state.access_mask == destination_access &&
		       (!repeated_write || (guest && state.guest && !read_after_write) ||
		        (DedupeTransitGroups() && g_transit_group != 0 && group == g_transit_group));
	};
	// An image already in the layout and access as a whole (a table draw's textures, every draw): nothing changes, so
	// neither the state lock nor the state epoch, which moving made every table draw after it check and transit its
	// images again. The barrier state's writer is this thread (the presentation's own transitions run under the
	// renderer's lock); a speculation's thread only reads it, under the lock.
	if (entry == nullptr && !partial && backing.subresource_states.empty() && in_place(backing.state, transit_group))
		return barriers;
	// The same for a part of it (a view's levels or layers: textures streamed in from their small levels, sampled from
	// a base level above 0), read only: the image, as a whole or in each subresource of the part, already in the layout
	// with that access, as is its whole-image state. Before, such a transition took the lock, moved the state epoch
	// (every table draw after it checked and transited its images again) and split a uniform image into subresource
	// states for good, which every later transition of it walked.
	if (entry == nullptr && partial && !static_cast<bool>(destination_access & write_access) &&
	    backing.state.layout == destination_layout && backing.state.access_mask == destination_access) {
		bool all = true;
		for (uint32_t level = range->base_level;
		     all && !backing.subresource_states.empty() && level < range->base_level + range->level_count; ++level)
			for (uint32_t layer = range->base_layer; layer < range->base_layer + range->layer_count; ++layer) {
				const auto index = level * info.resources.layers + layer;
				if (index >= backing.subresource_states.size() || backing.subresource_states[index].layout != destination_layout ||
				    backing.subresource_states[index].access_mask != destination_access) {
					all = false;
					break;
				}
			}
		if (all) return barriers;
	}
	std::optional<StateLock> lock;
	if (entry == nullptr) {
		lock.emplace(*this);
		MoveImageStateEpoch(this);
	}
	auto&      state                  = entry != nullptr ? entry->state : backing.state;
	auto&      subresource_states     = entry != nullptr ? entry->subresources : backing.subresource_states;
	auto&      group                  = entry != nullptr ? entry->group : transit_group;
	const bool has_subresource_states = !subresource_states.empty();
	if (partial || has_subresource_states) {
		const uint32_t base_level  = partial ? range->base_level : 0;
		const uint32_t level_count = partial ? range->level_count : info.resources.levels;
		const uint32_t base_layer  = partial ? range->base_layer : 0;
		const uint32_t layer_count = partial ? range->layer_count : info.resources.layers;
		// The range's last state (the loop's largest index) past the states held (or made below): tested once, before
		// any state changes. A speculative transition (the entry's overlay states) is refused (RecorderRefusal: from a
		// draw's path the translation is dropped and its packets done in order, Speculation::Translate; from inside a
		// handler's packet that packet is refused, ProcessPm4Spec's Spec::Refuse) with none of the overlay's states
		// changed (the entry's first-use notes and access records above have run: they only make its commit more
		// cautious); the GPU thread's keeps the fatal exit the loop's test made, on the same condition.
		if (level_count != 0 && layer_count != 0) {
			const uint64_t states = has_subresource_states ? subresource_states.size()
			                                               : uint64_t {info.resources.levels} * info.resources.layers;
			const uint64_t last = uint64_t {base_level + level_count - 1} * info.resources.layers + base_layer + layer_count - 1;
			if (last >= states) [[unlikely]] {
				if (entry != nullptr) {
					static std::atomic<uint64_t> refused {0}; // (one line each of the first 16, then every 256th)
					if (const auto n = refused.fetch_add(1, std::memory_order_relaxed) + 1; n <= 16 || n % 256 == 0) {
						std::printf("Image: a speculative transition past its subresource states (state %llu of %llu, %u levels x "
						            "%u layers, addr=0x%llx): refused, %llu times\n",
						            static_cast<unsigned long long>(last), static_cast<unsigned long long>(states),
						            info.resources.levels, info.resources.layers,
						            static_cast<unsigned long long>(info.data.address), static_cast<unsigned long long>(n));
						std::fflush(stdout);
					}
					throw CommandScheduler::RecorderRefusal {"image transition past its subresource states"};
				}
				EXIT("Image: subresource state %llu past the %llu states of %u levels x %u layers\n",
				     static_cast<unsigned long long>(last), static_cast<unsigned long long>(states), info.resources.levels,
				     info.resources.layers);
			}
		}
		if (!has_subresource_states) {
			subresource_states.resize(info.resources.levels * info.resources.layers, state);
		}

		for (uint32_t level = base_level; level < base_level + level_count; level++) {
			for (uint32_t layer = base_layer; layer < base_layer + layer_count; layer++) {
				const auto index = level * info.resources.layers + layer;
				EXIT_IF(index >= subresource_states.size());
				auto& subresource_state = subresource_states[index];

				const bool repeated_write =
				    static_cast<bool>(subresource_state.access_mask & write_access) &&
				    !(guest && subresource_state.guest && !read_after_write);
				// (vram-recorte: a level the Vulkan image does not hold has no barrier; its state follows, unused.)
				uint32_t vk_level = level;
				if (recorte != 0 && !VramRecorte::VkLevel(level, recorte, backing.mip_levels, vk_level)) [[unlikely]] {
					subresource_state = {destination_stage, destination_access, destination_layout, guest};
					continue;
				}
				if (subresource_state.layout != destination_layout ||
				    subresource_state.access_mask != destination_access || repeated_write) {
					vk::ImageMemoryBarrier2 barrier {};
					barrier.srcStageMask                    = subresource_state.pl_stage;
					barrier.srcAccessMask                   = subresource_state.access_mask;
					barrier.dstStageMask                    = destination_stage;
					barrier.dstAccessMask                   = destination_access;
					barrier.oldLayout                       = subresource_state.layout;
					barrier.newLayout                       = destination_layout;
					barrier.srcQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
					barrier.dstQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
					barrier.image                           = backing.image;
					barrier.subresourceRange.aspectMask     = FullAspectMask(backing.format);
					barrier.subresourceRange.baseMipLevel   = vk_level;
					barrier.subresourceRange.levelCount     = 1;
					barrier.subresourceRange.baseArrayLayer = layer;
					barrier.subresourceRange.layerCount     = 1;
					barriers.push_back(barrier);
					subresource_state = {destination_stage, destination_access, destination_layout, guest};
				}
			}
		}

		if (!partial) {
			subresource_states.clear();
		}
	} else {
		if (in_place(state, group)) return barriers;

		vk::ImageMemoryBarrier2 barrier {};
		barrier.srcStageMask                    = state.pl_stage;
		barrier.srcAccessMask                   = state.access_mask;
		barrier.dstStageMask                    = destination_stage;
		barrier.dstAccessMask                   = destination_access;
		barrier.oldLayout                       = state.layout;
		barrier.newLayout                       = destination_layout;
		barrier.srcQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
		barrier.image                           = backing.image;
		barrier.subresourceRange.aspectMask     = FullAspectMask(backing.format);
		barrier.subresourceRange.baseMipLevel   = 0;
		barrier.subresourceRange.levelCount     = VK_REMAINING_MIP_LEVELS;
		barrier.subresourceRange.baseArrayLayer = 0;
		barrier.subresourceRange.layerCount     = VK_REMAINING_ARRAY_LAYERS;
		barriers.push_back(barrier);
	}

	state = {destination_stage, destination_access, destination_layout, guest};
	group = g_transit_group;
	return barriers;
}

const VulkanImageState& Image::CurrentState() const {
	if (const auto* spec = ::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 ? Spec::Current() : nullptr) {
		if (const auto found = spec->overlay_index.find(this);
		    found != spec->overlay_index.end() && spec->overlay[found->second].serial == serial) // (this image's only)
			return spec->overlay[found->second].state;
		if (const auto* chain = spec->ChainImage(this, serial)) return chain->state;
	}
	return backing.state;
}

void Image::RestoreState(const VulkanImageState& state, const std::vector<VulkanImageState>& subresources,
                         vk::CommandBuffer command_buffer) {
	const StateLock       lock(*this);
	MoveImageStateEpoch(this);
	thread_local Barriers barriers;
	barriers.clear();
	const auto add = [&](const VulkanImageState& from, const VulkanImageState& to, uint32_t level, uint32_t levels,
	                     uint32_t layer, uint32_t layers) {
		if (from.layout == to.layout && from.access_mask == to.access_mask && from.pl_stage == to.pl_stage) return;
		// (vram-recorte: one subresource's level as the Vulkan image's, none for a level it does not hold)
		if (recorte != 0 && levels == 1 && !VramRecorte::VkLevel(level, recorte, backing.mip_levels, level)) return;
		vk::ImageMemoryBarrier2 barrier {};
		barrier.srcStageMask        = from.pl_stage;
		barrier.srcAccessMask       = from.access_mask;
		barrier.dstStageMask        = to.pl_stage;
		barrier.dstAccessMask       = to.access_mask;
		barrier.oldLayout           = from.layout;
		barrier.newLayout           = to.layout;
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.image               = backing.image;
		barrier.subresourceRange    = {FullAspectMask(backing.format), level, levels, layer, layers};
		barriers.push_back(barrier);
	};
	if (backing.subresource_states.empty() && subresources.empty()) {
		add(backing.state, state, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS);
	} else {
		const uint32_t layers = info.resources.layers;
		const uint32_t count  = info.resources.levels * layers;
		EXIT_IF((!backing.subresource_states.empty() && backing.subresource_states.size() != count) ||
		        (!subresources.empty() && subresources.size() != count));
		for (uint32_t index = 0; index < count; ++index)
			add(backing.subresource_states.empty() ? backing.state : backing.subresource_states[index],
			    subresources.empty() ? state : subresources[index], index / layers, 1, index % layers, 1);
	}
	backing.state              = state;
	backing.subresource_states = subresources;
	if (barriers.empty()) return;
	m_scheduler.EndRendering();
	vk::DependencyInfo dependency {};
	dependency.imageMemoryBarrierCount = static_cast<uint32_t>(barriers.size());
	dependency.pImageMemoryBarriers    = barriers.data();
	command_buffer.pipelineBarrier2(dependency);
}

uint64_t ImageStateEpoch() noexcept {
	return g_image_state_epoch.load(std::memory_order_acquire);
}

namespace ImageSerials {
std::atomic<std::atomic<uint64_t>*> g_chunks[Chunks] {};
std::atomic<uint64_t>               g_unattributed {0};
std::atomic<bool>                   g_on {false};
std::atomic<uint64_t>               g_beyond {0};

void Ensure(uint32_t slot) {
	static std::mutex lock;
	if ((slot >> ChunkBits) >= Chunks) return; // (beyond the table: no chunk; Read gives a new value each time, Move nothing)
	auto& chunk = g_chunks[slot >> ChunkBits];
	if (chunk.load(std::memory_order_acquire) != nullptr) return;
	const std::lock_guard guard(lock);
	if (chunk.load(std::memory_order_acquire) == nullptr) chunk.store(new std::atomic<uint64_t>[ChunkSize] {}, std::memory_order_release);
}
} // namespace ImageSerials

void MoveImageStateEpoch(const Image* image) noexcept {
	++t_images_moves;
	g_image_state_epoch.fetch_add(1, std::memory_order_acq_rel);
	// (An image not inserted yet is in no state or set: its slot's entry moves as it is inserted.)
	if (image != nullptr) ImageSerials::Move(image->serial_slot);
	else {
		ImageSerials::g_unattributed.fetch_add(1, std::memory_order_acq_rel);
		LiveCounters::Add(LiveCounters::SerialsUnattributed);
	}
}

void BeginTransitGroup() noexcept {
	// Groups are only compared for equality: each thread takes a block of numbers at a time (an atomic add per group
	// was 0.6% of the render thread).
	constexpr uint64_t    Block = uint64_t {1} << 20u;
	thread_local uint64_t next = 0, end = 0;
	if (next == end) {
		next = g_transit_group_next.fetch_add(Block, std::memory_order_relaxed);
		end  = next + Block;
	}
	g_transit_group = next++;
}

void EndTransitGroup() noexcept {
	g_transit_group = 0;
}

// A new image's memory is the PS5's fresh memory, zeroed, not whatever the VRAM had (Vulkan leaves a new image
// undefined): an image leaving the undefined layout as a whole is cleared to zero first (block-compressed images, always
// uploaded, are left as they are). Demon's Souls at 1080p FSR with the 43:18 squeeze read its first frame's history of a
// new image and, with garbage there, kept NaN (the 3D green) or huge red in it for the whole session.
// KYTY_ZERO_NEW_IMAGES=0: left undefined, as before.
static bool ZeroNewImages() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_ZERO_NEW_IMAGES");
		const bool  zero  = value == nullptr || value[0] != '0';
		if (!zero) std::printf("Zero new images: off (KYTY_ZERO_NEW_IMAGES=0)\n");
		return zero;
	}();
	return on;
}

// `aspect`: every aspect of the image's format (Image::FullAspectMask: X8D24 is depth alone and S8 stencil alone, both
// cleared as depth/stencil).
static void ZeroNewImage(vk::Image image, vk::ImageAspectFlags aspect, vk::CommandBuffer command_buffer) {
	vk::ImageSubresourceRange whole {};
	whole.aspectMask = aspect;
	const bool depth = !(aspect & vk::ImageAspectFlagBits::eColor);
	whole.levelCount = VK_REMAINING_MIP_LEVELS;
	whole.layerCount = VK_REMAINING_ARRAY_LAYERS;
	vk::ImageMemoryBarrier2 barrier {};
	barrier.srcStageMask        = vk::PipelineStageFlagBits2::eAllCommands;
	barrier.dstStageMask        = vk::PipelineStageFlagBits2::eTransfer;
	barrier.dstAccessMask       = vk::AccessFlagBits2::eTransferWrite;
	barrier.oldLayout           = vk::ImageLayout::eUndefined;
	barrier.newLayout           = vk::ImageLayout::eTransferDstOptimal;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image               = image;
	barrier.subresourceRange    = whole;
	vk::DependencyInfo dependency {};
	dependency.imageMemoryBarrierCount = 1;
	dependency.pImageMemoryBarriers    = &barrier;
	command_buffer.pipelineBarrier2(dependency);
	if (depth) {
		const vk::ClearDepthStencilValue zero {0.0f, 0};
		command_buffer.clearDepthStencilImage(image, vk::ImageLayout::eTransferDstOptimal, &zero, 1, &whole);
	} else {
		vk::ClearColorValue zero {};
		zero.uint32 = std::array<uint32_t, 4> {0u, 0u, 0u, 0u};
		command_buffer.clearColorImage(image, vk::ImageLayout::eTransferDstOptimal, &zero, 1, &whole);
	}
}

void Image::Transit(vk::ImageLayout destination_layout, vk::AccessFlags2 destination_access,
                    std::optional<ImageSubresourceRange> range, vk::CommandBuffer command_buffer,
                    bool read_after_write) {
	// On a speculation's thread the zero is decided on its overlay entry (the state at its first touch, under the state
	// lock or from the chain, then its own transitions: what its recorded commands start from, and what its commit
	// restores the image to, ImageEntry::found) and leaves the entry in the clear's state; the backing, which only the GPU
	// thread writes, is neither read nor written here. The segment's commands then hold the clear exactly where the
	// in-order Transit makes it when the commit finds the image as the segment found it (Speculation::Before stops the
	// segment otherwise). Without a speculation: the backing's, as before.
	auto* const       zero_spec  = ::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 ? Spec::Current() : nullptr;
	Spec::ImageEntry* zero_entry = nullptr;
	if (zero_spec != nullptr && destination_layout != vk::ImageLayout::eUndefined && backing.image && ZeroNewImages() &&
	    vk::blockExtent(info.pixel_format)[0] == 1) {
		auto* const entry = SpeculativeEntry(); // (the entry GetBarriers below takes)
		if (entry->state.layout == vk::ImageLayout::eUndefined && entry->subresources.empty()) zero_entry = entry;
	}
	if (zero_entry != nullptr ||
	    (zero_spec == nullptr && backing.state.layout == vk::ImageLayout::eUndefined && backing.subresource_states.empty() &&
	     destination_layout != vk::ImageLayout::eUndefined && backing.image && ZeroNewImages() &&
	     vk::blockExtent(info.pixel_format)[0] == 1)) {
		m_scheduler.EndRendering();
		ZeroNewImage(backing.image, FullAspectMask(info.pixel_format), command_buffer);
		const VulkanImageState zeroed {vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite,
		                               vk::ImageLayout::eTransferDstOptimal};
		if (zero_entry != nullptr) zero_entry->state = zeroed;
		else backing.state = zeroed;
	}
	if (LiveTrace::WriteTicks()) {
		constexpr auto writes = vk::AccessFlagBits2::eShaderWrite | vk::AccessFlagBits2::eShaderStorageWrite |
		                        vk::AccessFlagBits2::eColorAttachmentWrite |
		                        vk::AccessFlagBits2::eDepthStencilAttachmentWrite |
		                        vk::AccessFlagBits2::eTransferWrite | vk::AccessFlagBits2::eMemoryWrite;
		LiveTrace::Event(LiveTrace::ImageUse, info.data.address,
		                 (info.data.size & 0xffffffffu) |
		                     (static_cast<bool>(destination_access & writes) ? uint64_t {1} << 63u : 0) |
		                     static_cast<uint64_t>(destination_layout) << 32u);
	}
	const auto transfer_access =
	    vk::AccessFlagBits2::eTransferRead | vk::AccessFlagBits2::eTransferWrite;
	vk::PipelineStageFlags2 destination_stage {};
	if (static_cast<bool>(destination_access & transfer_access)) {
		destination_stage |= vk::PipelineStageFlagBits2::eTransfer;
	}
	if (!destination_access ||
	    static_cast<bool>(destination_access & ~vk::AccessFlags2 {transfer_access})) {
		destination_stage |=
		    vk::PipelineStageFlagBits2::eAllGraphics | vk::PipelineStageFlagBits2::eComputeShader;
	}
	const auto& barriers =
	    GetBarriers(destination_layout, destination_access, destination_stage, range, read_after_write);
	if (barriers.empty()) {
		return;
	}
	m_scheduler.EndRendering();
	vk::DependencyInfo dependency {};
	dependency.imageMemoryBarrierCount = static_cast<uint32_t>(barriers.size());
	dependency.pImageMemoryBarriers    = barriers.data();
	command_buffer.pipelineBarrier2(dependency);
}

void Image::Upload(std::span<const vk::BufferImageCopy> copies, vk::Buffer buffer, uint64_t offset,
                   uint64_t size) {
	EXIT_IF(copies.empty() || buffer == nullptr || size == 0);
	// (vram-recorte) The copies of levels the Vulkan image holds, at its levels; none: nothing to upload.
	thread_local std::vector<vk::BufferImageCopy> trimmed;
	if (recorte != 0) [[unlikely]] {
		trimmed.resize(copies.size());
		trimmed.resize(VramRecorte::MapCopies(copies.data(), copies.size(), recorte, backing.mip_levels, trimmed.data()));
		if (trimmed.empty()) return;
		copies = trimmed;
	}
	m_scheduler.EndRendering();
	vk::BufferMemoryBarrier2 buffer_barrier {};
	buffer_barrier.srcStageMask        = vk::PipelineStageFlagBits2::eAllCommands;
	buffer_barrier.srcAccessMask       = vk::AccessFlagBits2::eMemoryWrite;
	buffer_barrier.dstStageMask        = vk::PipelineStageFlagBits2::eTransfer;
	buffer_barrier.dstAccessMask       = vk::AccessFlagBits2::eTransferRead;
	buffer_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	buffer_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	buffer_barrier.buffer              = buffer;
	buffer_barrier.offset              = offset;
	buffer_barrier.size                = size;
	const auto& image_barriers =
	    GetBarriers(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite,
	                vk::PipelineStageFlagBits2::eCopy, {});
	vk::DependencyInfo dependency {};
	dependency.dependencyFlags          = vk::DependencyFlagBits::eByRegion;
	dependency.bufferMemoryBarrierCount = 1;
	dependency.pBufferMemoryBarriers    = &buffer_barrier;
	dependency.imageMemoryBarrierCount  = static_cast<uint32_t>(image_barriers.size());
	dependency.pImageMemoryBarriers     = image_barriers.data();
	auto command                        = m_scheduler.Current().Handle();
	command.pipelineBarrier2(dependency);
	command.copyBufferToImage(buffer, backing.image, vk::ImageLayout::eTransferDstOptimal,
	                          static_cast<uint32_t>(copies.size()), copies.data());
	buffer_barrier.srcStageMask  = vk::PipelineStageFlagBits2::eTransfer;
	buffer_barrier.srcAccessMask = vk::AccessFlagBits2::eTransferRead;
	buffer_barrier.dstStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	buffer_barrier.dstAccessMask =
	    vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;
	dependency.imageMemoryBarrierCount = 0;
	dependency.pImageMemoryBarriers    = nullptr;
	command.pipelineBarrier2(dependency);
	Transit(vk::ImageLayout::eGeneral,
	        vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eTransferRead, {}, command);
}

void Image::Download(std::span<const vk::BufferImageCopy> copies, vk::Buffer buffer,
                     uint64_t offset, uint64_t size) {
	EXIT_IF(copies.empty() || buffer == nullptr || size == 0);
	// (vram-recorte) A trimmed image is never downloaded (the texture cache keeps it out: its guest memory holds it); were
	// one, the levels it holds at its levels, the others left as the buffer has them.
	thread_local std::vector<vk::BufferImageCopy> trimmed;
	if (recorte != 0) [[unlikely]] {
		VramRecorte::Error("descarga de una imagen recortada", info.data.address, recorte, 0);
		trimmed.resize(copies.size());
		trimmed.resize(VramRecorte::MapCopies(copies.data(), copies.size(), recorte, backing.mip_levels, trimmed.data()));
		if (trimmed.empty()) return;
		copies = trimmed;
	}
	m_scheduler.EndRendering();
	vk::BufferMemoryBarrier2 buffer_barrier {};
	buffer_barrier.srcStageMask = vk::PipelineStageFlagBits2::eAllCommands;
	buffer_barrier.srcAccessMask =
	    vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;
	buffer_barrier.dstStageMask        = vk::PipelineStageFlagBits2::eCopy;
	buffer_barrier.dstAccessMask       = vk::AccessFlagBits2::eTransferWrite;
	buffer_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	buffer_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	buffer_barrier.buffer              = buffer;
	buffer_barrier.offset              = offset;
	buffer_barrier.size                = size;
	const auto& image_barriers =
	    GetBarriers(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead,
	                vk::PipelineStageFlagBits2::eCopy, {});
	vk::DependencyInfo dependency {};
	dependency.dependencyFlags          = vk::DependencyFlagBits::eByRegion;
	dependency.bufferMemoryBarrierCount = 1;
	dependency.pBufferMemoryBarriers    = &buffer_barrier;
	dependency.imageMemoryBarrierCount  = static_cast<uint32_t>(image_barriers.size());
	dependency.pImageMemoryBarriers     = image_barriers.data();
	auto command                        = m_scheduler.Current().Handle();
	command.pipelineBarrier2(dependency);
	command.copyImageToBuffer(backing.image, vk::ImageLayout::eTransferSrcOptimal, buffer,
	                          static_cast<uint32_t>(copies.size()), copies.data());
	buffer_barrier.srcStageMask  = vk::PipelineStageFlagBits2::eCopy;
	buffer_barrier.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
	buffer_barrier.dstStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	buffer_barrier.dstAccessMask =
	    vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;
	dependency.imageMemoryBarrierCount = 0;
	dependency.pImageMemoryBarriers    = nullptr;
	command.pipelineBarrier2(dependency);
}

std::pair<uint32_t, uint32_t> Image::SanitizeCopyLayers(const Image& source,
                                                        const Image& destination, uint32_t depth) {
	const auto source_type        = source.backing.image_type;
	const auto destination_type   = destination.backing.image_type;
	uint32_t   source_layers      = source.backing.layers;
	uint32_t   destination_layers = destination.backing.layers;
	if (source_type == vk::ImageType::e3D) {
		source_layers = 1;
	}
	if (destination_type == vk::ImageType::e3D) {
		destination_layers = 1;
	}
	if (source_type == destination_type) {
		source_layers = destination_layers = std::min(source_layers, destination_layers);
	} else if (source_type == vk::ImageType::e2D && destination_type == vk::ImageType::e3D) {
		source_layers = depth;
	} else if (source_type == vk::ImageType::e3D && destination_type == vk::ImageType::e2D) {
		destination_layers = depth;
	}
	return {source_layers, destination_layers};
}

void Image::CopyImage(Image& source) {
	if ((recorte | source.recorte) != 0) [[unlikely]] // (vram-recorte: never; the texture cache keeps trimmed images out)
		VramRecorte::Error("copia de imagen", recorte != 0 ? info.data.address : source.info.data.address,
		                   recorte != 0 ? recorte : source.recorte, 0);
	EXIT_IF(source.backing.samples != backing.samples);
	m_scheduler.EndRendering();
	const uint32_t levels     = std::min(source.backing.mip_levels, backing.mip_levels);
	const uint32_t base_depth = backing.image_type == vk::ImageType::e3D
	                                ? backing.extent.depth
	                                : source.backing.extent.depth;
	const auto     source_aspect =
	    FullAspectMask(source.backing.format) & ~vk::ImageAspectFlagBits::eStencil;
	const auto destination_aspect =
	    FullAspectMask(backing.format) & ~vk::ImageAspectFlagBits::eStencil;
	std::vector<vk::ImageCopy> copies;
	copies.reserve(levels);
	for (uint32_t level = 0; level < levels; level++) {
		const auto width  = std::max(source.backing.extent.width >> level, 1u);
		const auto height = std::max(source.backing.extent.height >> level, 1u);
		const auto depth  = std::max(base_depth >> level, 1u);
		const auto [source_layers, destination_layers] = SanitizeCopyLayers(source, *this, depth);
		vk::ImageCopy copy {};
		copy.srcSubresource = {source_aspect, level, 0, 1};
		copy.dstSubresource = {destination_aspect, level, 0, 1};
		if (source.backing.image_type == backing.image_type) {
			if (source.backing.image_type == vk::ImageType::e3D) {
				copy.extent = {width, height, depth};
			} else {
				copy.srcSubresource.layerCount = std::min(source_layers, destination_layers);
				copy.dstSubresource.layerCount = copy.srcSubresource.layerCount;
				copy.extent                    = {width, height, 1};
			}
		} else if (source.backing.image_type == vk::ImageType::e2D) {
			copy.srcSubresource.layerCount = source_layers;
			copy.extent                    = {width, height, source_layers};
		} else {
			copy.dstSubresource.layerCount = destination_layers;
			copy.extent                    = {width, height, destination_layers};
		}
		copies.push_back(copy);
	}
	if (copies.empty()) {
		return;
	}
	auto command = m_scheduler.Current().Handle();
	source.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, {},
	               command);
	Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, {}, command);
	command.copyImage(source.backing.image, vk::ImageLayout::eTransferSrcOptimal, backing.image,
	                  vk::ImageLayout::eTransferDstOptimal, static_cast<uint32_t>(copies.size()),
	                  copies.data());
	Transit(vk::ImageLayout::eGeneral,
	        vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eTransferRead, {}, command);
}

void Image::Resolve(Image& source, const ImageSubresourceRange& source_range,
                    const ImageSubresourceRange& destination_range) {
	if ((recorte | source.recorte) != 0) [[unlikely]] // (vram-recorte: never; the texture cache keeps trimmed images out)
		VramRecorte::Error("resolve", recorte != 0 ? info.data.address : source.info.data.address,
		                   recorte != 0 ? recorte : source.recorte, 0);
	EXIT_IF(backing.samples != 1 || source.backing.image_type != vk::ImageType::e2D ||
	        backing.image_type != vk::ImageType::e2D || source_range.level_count != 1 ||
	        destination_range.level_count != 1 ||
	        source_range.base_level >= source.backing.mip_levels ||
	        destination_range.base_level >= backing.mip_levels ||
	        source_range.base_layer >= source.backing.layers ||
	        destination_range.base_layer >= backing.layers);
	const auto layers       = std::min({source_range.layer_count, destination_range.layer_count,
	                                    source.backing.layers - source_range.base_layer,
	                                    backing.layers - destination_range.base_layer});
	const auto source_width = std::max(source.backing.extent.width >> source_range.base_level, 1u);
	const auto source_height =
	    std::max(source.backing.extent.height >> source_range.base_level, 1u);
	const auto destination_width =
	    std::max(backing.extent.width >> destination_range.base_level, 1u);
	const auto destination_height =
	    std::max(backing.extent.height >> destination_range.base_level, 1u);
	const bool copy = source.backing.samples == 1;
	EXIT_IF(layers == 0 || info.extent.width > source_width || info.extent.height > source_height ||
	        info.extent.width > destination_width || info.extent.height > destination_height ||
	        (copy ? !ImageViewOps::FormatsCompatible(source.backing.format, backing.format)
	              : source.backing.format != backing.format));
	auto resolved_source_range             = source_range;
	auto resolved_destination_range        = destination_range;
	resolved_source_range.layer_count      = layers;
	resolved_destination_range.layer_count = layers;
	const vk::Extent3D resolve_extent {info.extent.width, info.extent.height, 1};

	m_scheduler.EndRendering();
	auto command = m_scheduler.Current().Handle();
	source.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead,
	               resolved_source_range, command);
	Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite,
	        resolved_destination_range, command);
	if (copy) {
		vk::ImageCopy region {};
		region.srcSubresource = {vk::ImageAspectFlagBits::eColor, resolved_source_range.base_level,
		                         resolved_source_range.base_layer, layers};
		region.dstSubresource = {vk::ImageAspectFlagBits::eColor,
		                         resolved_destination_range.base_level,
		                         resolved_destination_range.base_layer, layers};
		region.extent         = resolve_extent;
		command.copyImage(source.backing.image, vk::ImageLayout::eTransferSrcOptimal, backing.image,
		                  vk::ImageLayout::eTransferDstOptimal, region);
	} else {
		vk::ImageResolve region {};
		region.srcSubresource = {vk::ImageAspectFlagBits::eColor, resolved_source_range.base_level,
		                         resolved_source_range.base_layer, layers};
		region.dstSubresource = {vk::ImageAspectFlagBits::eColor,
		                         resolved_destination_range.base_level,
		                         resolved_destination_range.base_layer, layers};
		region.extent         = resolve_extent;
		command.resolveImage(source.backing.image, vk::ImageLayout::eTransferSrcOptimal,
		                     backing.image, vk::ImageLayout::eTransferDstOptimal, region);
	}
}

uint32_t Image::CopyRows(uint64_t row_size, uint32_t rows, uint64_t capacity) noexcept {
	if (row_size == 0 || rows == 0 || row_size > capacity) {
		return 0;
	}
	return static_cast<uint32_t>(std::min<uint64_t>(rows, capacity / row_size));
}

void Image::CopyImageWithBuffer(Image& source, Buffer& buffer) {
	if ((recorte | source.recorte) != 0) [[unlikely]] // (vram-recorte: never; the texture cache keeps trimmed images out)
		VramRecorte::Error("copia de imagen por bufer", recorte != 0 ? info.data.address : source.info.data.address,
		                   recorte != 0 ? recorte : source.recorte, 0);
	EXIT_IF(buffer.Handle() == nullptr || source.backing.samples != 1 || backing.samples != 1);
	m_scheduler.EndRendering();
	const uint32_t levels = std::min(source.backing.mip_levels, backing.mip_levels);
	const auto     source_aspect =
	    FullAspectMask(source.backing.format) & ~vk::ImageAspectFlagBits::eStencil;
	const auto destination_aspect =
	    FullAspectMask(backing.format) & ~vk::ImageAspectFlagBits::eStencil;
	const auto     source_bytes      = DepthAspectTransferBytes(source.backing.format) != 0
	                                       ? DepthAspectTransferBytes(source.backing.format)
	                                       : source.info.bytes_per_block;
	const auto     destination_bytes = DepthAspectTransferBytes(backing.format) != 0
	                                       ? DepthAspectTransferBytes(backing.format)
	                                       : info.bytes_per_block;
	const uint32_t source_block      = source.info.IsBlock() ? 4u : 1u;
	const uint32_t destination_block = info.IsBlock() ? 4u : 1u;
	EXIT_IF(levels == 0 || source_bytes == 0 || source_bytes != destination_bytes ||
	        source_block != destination_block);

	vk::BufferMemoryBarrier2 barrier {};
	barrier.srcStageMask        = vk::PipelineStageFlagBits2::eTransfer;
	barrier.srcAccessMask       = vk::AccessFlagBits2::eTransferRead;
	barrier.dstStageMask        = vk::PipelineStageFlagBits2::eTransfer;
	barrier.dstAccessMask       = vk::AccessFlagBits2::eTransferWrite;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.buffer              = buffer.Handle();
	barrier.offset              = 0;
	vk::DependencyInfo dependency {};
	dependency.dependencyFlags          = vk::DependencyFlagBits::eByRegion;
	dependency.bufferMemoryBarrierCount = 1;
	dependency.pBufferMemoryBarriers    = &barrier;
	auto command                        = m_scheduler.Current().Handle();
	source.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, {},
	               command);
	Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, {}, command);
	for (uint32_t level = 0; level < levels; level++) {
		const auto width             = std::max(source.backing.extent.width >> level, 1u);
		const auto height            = std::max(source.backing.extent.height >> level, 1u);
		const auto source_depth      = source.backing.image_type == vk::ImageType::e3D
		                                   ? std::max(source.backing.extent.depth >> level, 1u)
		                                   : source.backing.layers;
		const auto destination_depth = backing.image_type == vk::ImageType::e3D
		                                   ? std::max(backing.extent.depth >> level, 1u)
		                                   : backing.layers;
		const auto slices            = std::min(source_depth, destination_depth);
		const auto block_rows        = (height + source_block - 1) / source_block;
		const auto row_size =
		    static_cast<uint64_t>((width + source_block - 1) / source_block) * source_bytes;
		const auto rows_per_copy = CopyRows(row_size, block_rows, buffer.Size());
		EXIT_IF(slices == 0 || rows_per_copy == 0);
		for (uint32_t slice = 0; slice < slices; slice++) {
			for (uint32_t block_row = 0; block_row < block_rows; block_row += rows_per_copy) {
				const auto          copy_rows   = std::min(rows_per_copy, block_rows - block_row);
				const auto          y           = block_row * source_block;
				const auto          copy_height = std::min(copy_rows * source_block, height - y);
				const auto          copy_size   = row_size * copy_rows;
				vk::BufferImageCopy source_copy {};
				source_copy.imageSubresource = {
				    source_aspect, level,
				    source.backing.image_type == vk::ImageType::e3D ? 0u : slice, 1};
				source_copy.imageOffset           = {0, static_cast<int32_t>(y),
				                                     source.backing.image_type == vk::ImageType::e3D
				                                         ? static_cast<int32_t>(slice)
				                                         : 0};
				source_copy.imageExtent           = {width, copy_height, 1};
				auto destination_copy             = source_copy;
				destination_copy.imageSubresource = {
				    destination_aspect, level,
				    backing.image_type == vk::ImageType::e3D ? 0u : slice, 1};
				destination_copy.imageOffset.z =
				    backing.image_type == vk::ImageType::e3D ? static_cast<int32_t>(slice) : 0;
				barrier.size          = copy_size;
				barrier.srcAccessMask = vk::AccessFlagBits2::eTransferRead;
				barrier.dstAccessMask = vk::AccessFlagBits2::eTransferWrite;
				command.pipelineBarrier2(dependency);
				command.copyImageToBuffer(source.backing.image,
				                          vk::ImageLayout::eTransferSrcOptimal, buffer.Handle(),
				                          source_copy);
				barrier.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
				barrier.dstAccessMask = vk::AccessFlagBits2::eTransferRead;
				command.pipelineBarrier2(dependency);
				command.copyBufferToImage(buffer.Handle(), backing.image,
				                          vk::ImageLayout::eTransferDstOptimal, destination_copy);
			}
		}
	}
	Transit(vk::ImageLayout::eGeneral,
	        vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eTransferRead, {}, command);
}

void Image::CopyMip(Image& source, uint32_t mip, uint32_t layer) {
	if ((recorte | source.recorte) != 0) [[unlikely]] // (vram-recorte: never; the texture cache keeps trimmed images out)
		VramRecorte::Error("copia de un mip", recorte != 0 ? info.data.address : source.info.data.address,
		                   recorte != 0 ? recorte : source.recorte, 0);
	EXIT_IF(source.backing.samples != backing.samples || mip >= backing.mip_levels ||
	        layer >= backing.layers);
	m_scheduler.EndRendering();
	const auto width  = std::max(backing.extent.width >> mip, 1u);
	const auto height = std::max(backing.extent.height >> mip, 1u);
	const auto depth  = std::max(backing.extent.depth >> mip, 1u);
	EXIT_IF(width != source.backing.extent.width || height != source.backing.extent.height);
	const auto [source_layers, destination_layers] = SanitizeCopyLayers(source, *this, depth);
	const auto aspects                             = FullAspectMask(source.backing.format);
	EXIT_IF(aspects != FullAspectMask(backing.format));
	std::array<vk::ImageCopy, 2> copies {};
	uint32_t                     copy_count = 0;
	for (const auto aspect: {vk::ImageAspectFlagBits::eColor, vk::ImageAspectFlagBits::eDepth,
	                         vk::ImageAspectFlagBits::eStencil}) {
		if (!static_cast<bool>(aspects & aspect)) {
			continue;
		}
		auto& copy          = copies[copy_count++];
		copy.srcSubresource = {aspect, 0, 0, source_layers};
		copy.dstSubresource = {aspect, mip, layer, destination_layers};
		copy.extent         = {width, height, depth};
	}
	auto command = m_scheduler.Current().Handle();
	Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, {}, command);
	source.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, {},
	               command);
	command.copyImage(source.backing.image, vk::ImageLayout::eTransferSrcOptimal, backing.image,
	                  vk::ImageLayout::eTransferDstOptimal, copy_count, copies.data());
	Transit(vk::ImageLayout::eGeneral,
	        vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eTransferRead, {}, command);
}

namespace ImageOps {

void Validate(const ImageInfo& info) {
	ValidateOptionalRange(info.data, "data");
	ValidateOptionalRange(info.stencil, "stencil");

	if (info.pixel_format == vk::Format::eUndefined) {
		const bool metadata_empty =
		    info.metadata.range.Empty() && info.metadata.kind == ImageMetadataKind::None &&
		    info.metadata.control == 0 &&
		    info.metadata.compression == VideoOutCompression::Uncompressed &&
		    !info.metadata.stencil_compressed;
		if (info.data.Empty() || info.HasStencil() || !metadata_empty || info.extent.width == 0 ||
		    info.extent.height == 0 || info.extent.depth == 0 || info.resources.levels != 1 ||
		    info.resources.layers != 1 || info.samples != 1 || info.pitch != 0 ||
		    info.bytes_per_block != 0) {
			EXIT("invalid stencil association image\n");
		}
		return;
	}

	if (info.extent.width == 0 || info.extent.height == 0 || info.extent.depth == 0 ||
	    info.resources.levels == 0 || info.resources.levels > info.mip_layout.size() ||
	    info.resources.layers == 0 || info.samples == 0 ||
	    vulkan_sample_count(info.samples) == vk::SampleCountFlagBits {} ||
	    info.bytes_per_block == 0 || (info.data.address != 0 && info.pitch == 0)) {
		EXIT("invalid image geometry or format\n");
	}

	switch (info.type) {
		case Prospero::ImageType::kColor1D:
			if (info.extent.height != 1 || info.extent.depth != 1) {
				EXIT("invalid 1D image shape\n");
			}
			break;
		case Prospero::ImageType::kColor3D:
			if (info.resources.layers != 1) {
				EXIT("3D images cannot have array layers\n");
			}
			break;
		case Prospero::ImageType::kColor2D:
			if (info.extent.depth != 1) {
				EXIT("invalid 2D image shape\n");
			}
			break;
		default: EXIT("non-base image type: %u\n", static_cast<uint32_t>(info.type));
	}
	if (info.samples > 1 && info.resources.levels != 1) {
		EXIT("multisampled images cannot have mip levels\n");
	}

	if (info.metadata.stencil_compressed && !info.HasStencil()) {
		EXIT("compressed stencil metadata requires a stencil plane\n");
	}
	switch (info.metadata.kind) {
		case ImageMetadataKind::None:
			if (!info.metadata.range.Empty() || info.metadata.control != 0 ||
			    info.metadata.compression != VideoOutCompression::Uncompressed ||
			    info.metadata.stencil_compressed) {
				EXIT("metadata-free image has metadata state\n");
			}
			break;
		case ImageMetadataKind::Htile:
			if (!info.metadata.range.Valid() ||
			    info.metadata.compression != VideoOutCompression::Uncompressed) {
				EXIT("invalid HTILE metadata\n");
			}
			break;
		case ImageMetadataKind::Dcc:
			if (info.metadata.range.address == 0 ||
			    info.metadata.range.address >= TRACKER_ADDRESS_SIZE ||
			    (info.metadata.range.size != 0 &&
			     info.metadata.range.size > TRACKER_ADDRESS_SIZE - info.metadata.range.address) ||
			    info.metadata.compression == VideoOutCompression::Unsupported) {
				EXIT("invalid DCC metadata\n");
			}
			break;
	}
}

Prospero::BufferFormat RenderTargetTransferFormat(uint32_t bytes_per_element) {
	switch (bytes_per_element) {
		case 1: return Prospero::BufferFormat::k8UNorm;
		case 2: return Prospero::BufferFormat::k16UNorm;
		case 4: return Prospero::BufferFormat::k32Float;
		case 8: return Prospero::BufferFormat::k16_16_16_16Float;
		case 16: return Prospero::BufferFormat::k32_32_32_32Float;
		default: EXIT("unsupported render-target element size: %u\n", bytes_per_element);
	}
}

} // namespace ImageOps

Image::Image(GraphicContext& graphics, CommandScheduler& scheduler, const ImageInfo& image_info, bool may_fail,
             uint32_t trim)
    : serial(g_image_serial_next.fetch_add(1, std::memory_order_relaxed)), info(image_info),
      m_graphics(graphics), m_scheduler(scheduler) {
	KYTY_PROFILER_FUNCTION();
	ImageOps::Validate(info);
	m_cpu_dirty =
	    !info.data.Empty() && info.metadata.compression == VideoOutCompression::Uncompressed;
	if (info.pixel_format == vk::Format::eUndefined) {
		return;
	}
	// (vram-recorte) Only levels [trim, levels): a one-layer, single-sample 2D texture (the cache decides which).
	if (trim != 0 && trim < info.resources.levels && info.resources.levels <= info.mip_layout.size() &&
	    info.resources.levels <= VramRecorte::MaxLevels && !info.IsVolume() && info.resources.layers == 1 &&
	    info.samples == 1 && !info.IsDepth() && !info.HasMetadata() && !info.HasStencil()) {
		std::array<uint64_t, VramRecorte::MaxLevels> offsets {}, sizes {};
		for (uint32_t level = 0; level < info.resources.levels; ++level) {
			offsets[level] = info.mip_layout[level].offset;
			sizes[level]   = info.mip_layout[level].size;
		}
		recorte_bytes = VramRecorte::DroppedBytes(offsets.data(), sizes.data(), info.resources.levels, trim, info.data.size);
		recorte       = recorte_bytes != 0 ? trim : 0;
	}

	vk::ImageCreateInfo create {};
	create.flags         = ImageCreateFlags(graphics, info);
	create.imageType     = HostImageType(info.type);
	create.extent        = info.extent;
	create.mipLevels     = info.resources.levels;
	if (recorte != 0) {
		create.extent    = vk::Extent3D {std::max(info.extent.width >> recorte, 1u), std::max(info.extent.height >> recorte, 1u), 1u};
		create.mipLevels = info.resources.levels - recorte;
	}
	create.arrayLayers   = info.IsVolume() ? 1u : info.resources.layers;
	create.format        = info.pixel_format;
	create.tiling        = vk::ImageTiling::eOptimal;
	create.initialLayout = vk::ImageLayout::eUndefined;
	create.usage         = ImageUsageFlags(graphics, info);
	create.samples       = vulkan_sample_count(info.samples);

	vk::ImageFormatProperties properties {};
	if (graphics.GetImageFormatProperties(create.format, create.imageType, create.tiling,
	                                      create.usage, create.flags,
	                                      &properties) != vk::Result::eSuccess ||
	    !static_cast<bool>(properties.sampleCounts & create.samples)) {
		EXIT("image format does not support required usage: format=%d type=%d usage=0x%x "
		     "flags=0x%x samples=%u\n",
		     static_cast<int>(create.format), static_cast<int>(create.imageType),
		     static_cast<vk::ImageUsageFlags::MaskType>(create.usage),
		     static_cast<vk::ImageCreateFlags::MaskType>(create.flags), info.samples);
	}

	// (More layers, texels or bytes than the format allows is no image at all: the driver may not even refuse it. Images
	// that must exist try anyway, as before.)
	const bool within_limits = create.arrayLayers <= properties.maxArrayLayers &&
	                           create.extent.width <= properties.maxExtent.width &&
	                           create.extent.height <= properties.maxExtent.height &&
	                           create.extent.depth <= properties.maxExtent.depth &&
	                           info.data.size <= properties.maxResourceSize;
	// KYTY_TEST_IMAGE_FAIL_MB=<n>: those that may fail fail past n MiB (a GPU out of memory: null textures, no exit).
	static const uint64_t test_fail_above = [] {
		const char* value = std::getenv("KYTY_TEST_IMAGE_FAIL_MB");
		return value != nullptr ? std::strtoull(value, nullptr, 10) << 20u : 0;
	}();
	const bool test_fail = test_fail_above != 0 && info.data.size > test_fail_above;
	if ((may_fail && (!within_limits || test_fail)) || !graphics.CreateImage(create, backing, true)) {
		m_create_failed = true;
		static std::atomic<uint32_t> reports {0};
		if (reports.fetch_add(1, std::memory_order_relaxed) < 16) {
			std::printf("Image: could not create %ux%ux%u format=%d layers=%u levels=%u (%llu MiB)%s\n",
			            create.extent.width, create.extent.height, create.extent.depth,
			            static_cast<int>(create.format), create.arrayLayers, create.mipLevels,
			            static_cast<unsigned long long>(info.data.size >> 20u),
			            within_limits ? "" : ": past the format's limits");
			std::fflush(stdout);
		}
		return;
	}
}

void Image::PrepareReuse(const ImageInfo& image_info) {
	info               = image_info;
	m_cpu_dirty        = !info.data.Empty() && info.metadata.compression == VideoOutCompression::Uncompressed;
	m_maybe_cpu_dirty  = false;
	m_maybe_hash_valid = false;
	m_maybe_cpu_hash   = 0;
	m_gpu_modified     = false;
	m_buffer_modified  = false;
	m_stencil_modified = false;
	m_partial_dirty    = false;
	m_dirty_ranges.clear();
	usage               = {};
	binding             = {};
	guest_alias         = false;
	query_epoch         = 0;
	track_addr          = 0;
	track_addr_end      = 0;
	untracked_holes.clear();
	depth_id            = {};
	frame_accessed_last = 0;
	staged_ring         = nullptr;
	staged_offset       = 0;
	staged_serial       = 0;
	level_view          = UINT32_MAX;
	level_begin         = 0;
	level_end           = 0;
	++validity;
}

uint64_t Image::HashGuestEdges() const {
	constexpr uint64_t                         page_mask = TRACKER_PAGE_SIZE - 1;
	std::array<uint8_t, TRACKER_PAGE_SIZE * 2> bytes {};
	const auto                                 range = info.data;
	const uint64_t head_end     = std::min(range.End(), (range.address + page_mask) & ~page_mask);
	const uint64_t tail_begin   = std::max(range.address, range.End() & ~page_mask);
	const uint64_t head_size    = head_end - range.address;
	const uint64_t tail_address = tail_begin < head_end ? head_end : tail_begin;
	const uint64_t tail_size    = range.End() - tail_address;
	if ((head_size != 0 &&
	     !LibKernel::Memory::TryReadBacking(range.address, bytes.data(), head_size)) ||
	    (tail_size != 0 &&
	     !LibKernel::Memory::TryReadBacking(tail_address, bytes.data() + head_size, tail_size))) {
		EXIT("Image: failed to hash guest backing\n");
	}
	return XXH3_64bits(bytes.data(), static_cast<size_t>(head_size + tail_size));
}

Image::~Image() {
	KYTY_PROFILER_FUNCTION();
	for (const auto& cached: views) {
		if (cached.view != nullptr) {
			m_graphics.device.destroyImageView(cached.view, nullptr);
		}
	}
	if (backing.image != nullptr) {
		m_graphics.DeleteImage(backing);
	}
}

} // namespace Libs::Graphics
