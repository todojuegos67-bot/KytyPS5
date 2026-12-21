#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_IMAGE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_IMAGE_H_

#include "common/assert.h"
#include "common/slotVector.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/image/imageInfo.h"

#include <algorithm>
#include <atomic>
#include <compare>
#include <immintrin.h>
#include <limits>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace Libs::Graphics {

class Buffer;
class CommandScheduler;
struct ImageTestAccess;
namespace Spec {
struct ImageEntry;
} // namespace Spec

using ImageId = Common::SlotId;

struct CachedImageView {
	ImageViewInfo info;
	vk::ImageView view = nullptr;
};

struct ImageUsage {
	bool texture       = false;
	bool storage       = false;
	bool render_target = false;
	bool depth_target  = false;
	bool video_out     = false;
};

struct ImageBinding {
	vk::ImageLayout  attachment_layout = vk::ImageLayout::eUndefined;
	vk::AccessFlags2 attachment_access;
	bool             is_bound      = false;
	bool             is_target     = false;
	bool             needs_rebind  = false;
	bool             force_general = false;
	bool             shader_write  = false;
	vk::ImageAspectFlags pixel_sampled_aspects;
	vk::ImageAspectFlags other_sampled_aspects;
};

// Scopes a group of transitions that all precede the same recorded command. No
// command executes between transitions in one group, so repeating an identical
// transition of the same image inside a group cannot be covering a hazard.
// Transitions recorded outside any group are never treated as repeats, which is
// what keeps the copy and upload paths correct.
void BeginTransitGroup() noexcept;
void EndTransitGroup() noexcept;

// Moves whenever an image's barrier state (layout, access) is set outside a speculation's own view: what was found
// in place holds while it does not.
[[nodiscard]] uint64_t ImageStateEpoch() noexcept;
// (Mode 4) Moves when an image gets a new view (Image::FindView) or is first used as a colour or depth target
// (TextureCache::FindRenderTarget / FindDepthTarget). With the resolution epoch (TextureCache::CaptureRefusalEpoch): what a
// worker capture's target lookups depend on beyond the registers, but an image's needs_rebind or depth alias.
inline std::atomic<uint64_t> g_target_lookup_epoch {0};
class Image;
// (`image`: the one whose state moved, which its serial records too; null when unknown, which moves every image's.)
void MoveImageStateEpoch(const Image* image = nullptr) noexcept;
// The moves of TextureCache::ImagesEpoch's parts (the image state, resolution and metadata epochs, CpuDirtyEpoch)
// made by the calling thread: a call's own moves, apart from other threads' (KYTY_WEAVE_CONTRACT's verify).
inline thread_local uint64_t t_images_moves = 0;
[[nodiscard]] inline uint64_t ThreadImagesMoves() noexcept { return t_images_moves; }

// The image serials (KYTY_TABLE_SERIALS): one per image slot, in a table apart from the images, moved by each change of
// one image that TextureCache::ImagesEpoch moves with (its barrier state or GPU-written state, a CPU write, its
// registration, its metadata, a registration over its pages), and never reset (a slot reused goes on counting). A sum of
// the serials of some images, with the unattributed serial (a change no image was named for), is unchanged only while
// each of them is: a table draw's state and set keep the sum at their last emission and check it without reading an
// image (RenderExecutor::TableDraw).
namespace ImageSerials {
inline constexpr uint32_t ChunkBits = 12;
inline constexpr uint32_t ChunkSize = 1u << ChunkBits;
inline constexpr uint32_t Chunks    = 1024;
extern std::atomic<std::atomic<uint64_t>*> g_chunks[Chunks];
extern std::atomic<uint64_t>               g_unattributed;
// (KYTY_TABLE_SERIALS on: the table path's TableSerialsMode sets it as the switch changes; off, no serial moves, and
// the switch's change moves the unattributed serial, so no sum kept before it holds after.)
extern std::atomic<bool>                   g_on;
extern std::atomic<uint64_t>               g_beyond; // (Read's for a slot beyond the table)
void Ensure(uint32_t slot); // (the texture cache, as it makes an image)
inline void Move(uint32_t slot) noexcept {
	if (!g_on.load(std::memory_order_relaxed) || (slot >> ChunkBits) >= Chunks) return;
	if (auto* chunk = g_chunks[slot >> ChunkBits].load(std::memory_order_acquire))
		chunk[slot & (ChunkSize - 1)].fetch_add(1, std::memory_order_acq_rel);
}
[[nodiscard]] inline uint64_t Read(uint32_t slot) noexcept {
	// (A slot beyond the table has no serial: it reads differently every time, so a sum over it never holds and a state
	// or set with that image is always checked.)
	if ((slot >> ChunkBits) >= Chunks) return g_beyond.fetch_add(1, std::memory_order_relaxed) + 1;
	auto* chunk = g_chunks[slot >> ChunkBits].load(std::memory_order_acquire);
	return chunk != nullptr ? chunk[slot & (ChunkSize - 1)].load(std::memory_order_acquire) : 0;
}
[[nodiscard]] inline uint64_t Unattributed() noexcept { return g_unattributed.load(std::memory_order_acquire); }
} // namespace ImageSerials

class TransitGroup final {
public:
	TransitGroup() noexcept { BeginTransitGroup(); }
	~TransitGroup() { EndTransitGroup(); }
	KYTY_CLASS_NO_COPY(TransitGroup);
};

class Image final {
public:
	// `may_fail`: an image the GPU cannot make (its memory full, more layers or bytes than the format allows) is left
	// without one (CreateFailed) instead of ending the emulator: a sampled texture's lookup binds a null image instead.
	// One that must exist is tried past those limits, and left without one only when its memory could not be had
	// (TextureCache::InsertImage makes room and tries again).
	// `trim` (vram-recorte, local/vram-recorte.h): the Vulkan image holds levels [trim, levels) only (0: all of them).
	Image(GraphicContext& graphics, CommandScheduler& scheduler, const ImageInfo& info, bool may_fail = false,
	      uint32_t trim = 0);
	~Image();
	KYTY_CLASS_NO_COPY(Image);

	[[nodiscard]] bool CreateFailed() const noexcept { return m_create_failed; }

	// `find_only` (spec_worker_sets): an existing view or null, none made (the caller holds the texture cache's lock).
	[[nodiscard]] vk::ImageView FindView(const ImageViewInfo& view_info, bool find_only = false);
	// A parked image taken back for `image_info` (TextureCache::TakeParkedImage, the same Vulkan image): the state the
	// constructor gives a new one, but for its Vulkan image, views and barrier state (and serial: the same object).
	void PrepareReuse(const ImageInfo& image_info);
	using Barriers = std::vector<vk::ImageMemoryBarrier2>;
	// `read_after_write`: for a draw that reads the image it writes (bound both as a texture and as storage), which
	// keeps the barrier after an earlier guest write that a repeated write in the same layout and access skips.
	[[nodiscard]] const Barriers& GetBarriers(vk::ImageLayout                      destination_layout,
	                                   vk::AccessFlags2                     destination_access,
	                                   vk::PipelineStageFlags2              destination_stage,
	                                   std::optional<ImageSubresourceRange> range, bool read_after_write = false);
	void Transit(vk::ImageLayout destination_layout, vk::AccessFlags2 destination_access,
	             std::optional<ImageSubresourceRange> range, vk::CommandBuffer command_buffer,
	             bool read_after_write = false);
	// The whole-image barrier state the calling thread's next transition starts from (a speculative translation's
	// own once it used the image: speculation-state.h).
	[[nodiscard]] const VulkanImageState& CurrentState() const;
	// A speculative translation's work uses the image as it is now (its commit puts it there first: a use without a
	// transition needs this too); null outside one.
	Spec::ImageEntry* SpeculativeEntry();
	// The barrier state set to `state` (each subresource's: `subresources`, unless empty), with the barriers there
	// from the image's (a speculative translation's work is committed where it found the image).
	void RestoreState(const VulkanImageState& state, const std::vector<VulkanImageState>& subresources,
	                  vk::CommandBuffer command_buffer);
	void Upload(std::span<const vk::BufferImageCopy> copies, vk::Buffer buffer, uint64_t offset,
	            uint64_t size);
	void Download(std::span<const vk::BufferImageCopy> copies, vk::Buffer buffer, uint64_t offset,
	              uint64_t size);
	void CopyImage(Image& source);
	void Resolve(Image& source, const ImageSubresourceRange& source_range,
	             const ImageSubresourceRange& destination_range);
	void CopyImageWithBuffer(Image& source, Buffer& buffer);
	void CopyMip(Image& source, uint32_t mip, uint32_t layer);

	// Moves whenever an image becomes (maybe) CPU-dirty: a proof that bound images were clean
	// holds while it stays (native XPR records used again within a frame).
	[[nodiscard]] static uint64_t CpuDirtyEpoch() noexcept { return s_cpu_dirty_epoch.load(std::memory_order_acquire); }

	void InvalidateCpuWrite(uint64_t vaddr, uint64_t size) {
		if (ImageRangeOverlaps(info.data.address, info.data.size, vaddr, size)) {
			m_cpu_dirty        = true;
			m_maybe_cpu_dirty  = false;
			m_maybe_hash_valid = false;
			DropPartialDirty();
			NoteCpuDirty();
			++validity;
		} else if (ImagePageRangesOverlap(info.data.address, info.data.size, vaddr, size)) {
			m_maybe_cpu_dirty = true;
			NoteCpuDirty();
			++validity;
		}
	}

	// Partial CPU writes (KYTY_PARTIAL_IMAGE_DIRTY): while the image is dirty only in the
	// recorded guest ranges, it keeps watching its other pages, so a refresh uploads just the
	// subresources over those ranges. A clean image or one already dirty this way can take one.
	[[nodiscard]] bool CanTakePartialDirty() const noexcept {
		return !m_maybe_cpu_dirty && (!m_cpu_dirty || m_partial_dirty);
	}
	void InvalidateCpuWritePartial(uint64_t begin, uint64_t end) {
		if (!CanTakePartialDirty() || begin >= end) {
			EXIT("image cannot take a partial CPU write\n");
		}
		if (!m_cpu_dirty) {
			m_cpu_dirty        = true;
			m_partial_dirty    = true;
			m_maybe_hash_valid = false;
			m_dirty_ranges.clear();
		}
		AddRange(m_dirty_ranges, begin, end);
		NoteCpuDirty();
		++validity;
	}
	[[nodiscard]] bool IsPartiallyCpuDirty() const noexcept { return m_cpu_dirty && m_partial_dirty; }
	[[nodiscard]] const std::vector<std::pair<uint64_t, uint64_t>>& CpuDirtyRanges() const noexcept {
		return m_dirty_ranges;
	}
	// A whole-image CPU-dirty state as the one dirty range it amounts to (a refresh of part of it completes that part:
	// TextureCache::RefreshTextureLevels).
	void NarrowCpuDirty() {
		if (!m_cpu_dirty || m_partial_dirty || m_maybe_cpu_dirty) {
			EXIT("image cannot narrow its dirty state\n");
		}
		m_partial_dirty = true;
		m_dirty_ranges.assign(1, {info.data.address, info.data.End()});
		++validity;
	}
	// The whole image must be uploaded again (the image stopped watching all of its pages).
	void DropPartialDirty() noexcept {
		m_partial_dirty = false;
		m_dirty_ranges.clear();
		++validity;
	}
	// A refresh of [begin, end) only (the layers one binding covers): the other ranges stay dirty.
	void RefreshRangeComplete(uint64_t begin, uint64_t end) {
		if (!IsPartiallyCpuDirty() || m_maybe_cpu_dirty || begin >= end) {
			EXIT("image cannot complete a partial refresh\n");
		}
		SubtractRange(m_dirty_ranges, begin, end);
		if (m_dirty_ranges.empty()) {
			RefreshComplete();
		}
	}
	// Removes [begin, end) from sorted, disjoint ranges.
	static void SubtractRange(std::vector<std::pair<uint64_t, uint64_t>>& ranges, uint64_t begin,
	                          uint64_t end) {
		std::vector<std::pair<uint64_t, uint64_t>> kept;
		kept.reserve(ranges.size() + 1);
		for (const auto& [range_begin, range_end]: ranges) {
			if (range_end <= begin || range_begin >= end) {
				kept.emplace_back(range_begin, range_end);
				continue;
			}
			if (range_begin < begin) kept.emplace_back(range_begin, begin);
			if (end < range_end) kept.emplace_back(end, range_end);
		}
		ranges = std::move(kept);
	}
	// Sorted, disjoint [begin, end) ranges; merges adjacent and overlapping ones.
	static void AddRange(std::vector<std::pair<uint64_t, uint64_t>>& ranges, uint64_t begin,
	                     uint64_t end) {
		auto at = ranges.begin();
		while (at != ranges.end() && at->second < begin) ++at;
		auto last = at;
		while (last != ranges.end() && last->first <= end) {
			begin = std::min(begin, last->first);
			end   = std::max(end, last->second);
			++last;
		}
		at = ranges.erase(at, last);
		ranges.insert(at, {begin, end});
	}

	[[nodiscard]] bool IsCpuDirty() const { return m_cpu_dirty || m_maybe_cpu_dirty; }
	[[nodiscard]] bool IsDefinitelyCpuDirty() const { return m_cpu_dirty; }
	[[nodiscard]] bool IsMaybeCpuDirty() const { return m_maybe_cpu_dirty; }
	void               MarkMaybeCpuDirty() {
		if (!m_cpu_dirty) {
			m_maybe_cpu_dirty = true;
			NoteCpuDirty();
			++validity;
		}
	}
	[[nodiscard]] bool NeedsMaybeCpuHash() const {
		return m_maybe_cpu_dirty && !m_maybe_hash_valid;
	}
	void SetMaybeCpuHash(uint64_t hash) {
		if (!NeedsMaybeCpuHash()) {
			EXIT("image cannot initialize maybe-dirty hash\n");
		}
		m_maybe_cpu_hash   = hash;
		m_maybe_hash_valid = true;
	}
	// Whether the normal path's refresh of a maybe-dirty image would find it written (RefreshImage: the stored hash of its
	// guest edges no longer theirs; one with no hash yet only takes one). Reads only (spec_set_cpu_dirty_stop).
	[[nodiscard]] bool MaybeCpuHashMoved() const { return m_maybe_hash_valid && HashGuestEdges() != m_maybe_cpu_hash; }
	[[nodiscard]] bool ResolveMaybeCpuHash(uint64_t hash) {
		if (!m_maybe_cpu_dirty || !m_maybe_hash_valid || m_cpu_dirty) {
			EXIT("image cannot resolve maybe-dirty hash\n");
		}
		m_maybe_cpu_dirty  = false;
		m_maybe_hash_valid = false;
		m_cpu_dirty |= hash != m_maybe_cpu_hash;
		return m_cpu_dirty;
	}

	void RefreshComplete() {
		if (!IsCpuDirty()) {
			EXIT("clean image cannot complete a refresh\n");
		}
		m_cpu_dirty        = false;
		m_maybe_cpu_dirty  = false;
		m_maybe_hash_valid = false;
		DropPartialDirty();
	}

	[[nodiscard]] bool IsGpuModified() const noexcept { return m_gpu_modified; }
	void               MarkGpuModified() noexcept {
		if (!m_gpu_modified) ++validity; // (a texture GPU work writes refreshes whole: TextureCache::LevelRefreshCandidate)
		m_gpu_modified = true;
	}
	void               ClearGpuModified() noexcept {
		m_gpu_modified = false;
		MoveImageStateEpoch(this);
	}

	[[nodiscard]] bool IsBufferModified() const noexcept { return m_buffer_modified; }
	// Bytes GPU work wrote through a buffer: all of the image (where it is not known), or [begin, end) ranges of it, which
	// TextureCache::InitializeImage uploads alone (BufferModifiedRanges: sorted, merged; empty when all of it).
	void               MarkBufferModified() noexcept {
		m_buffer_modified = true;
		m_buffer_whole    = true;
		m_buffer_ranges.clear();
		m_buffer_fill     = BufferFill::Mixed;
		++validity;
		MoveImageStateEpoch(this);
	}
	void MarkBufferModified(uint64_t begin, uint64_t end) {
		AddBufferRange(begin, end);
		m_buffer_fill = BufferFill::Mixed;
	}
	// The same from a compute fill of one 32-bit value: while every buffer write since the last upload was a fill of that
	// value and they cover all of the image, BufferFilledWith gives the value (InitializeImage clears to it).
	void MarkBufferFilled(uint64_t begin, uint64_t end, uint32_t value) {
		const bool first = !m_buffer_modified;
		AddBufferRange(begin, end);
		if (first) {
			m_buffer_fill       = BufferFill::Value;
			m_buffer_fill_value = value;
		} else if (m_buffer_fill != BufferFill::Value || m_buffer_fill_value != value) {
			m_buffer_fill = BufferFill::Mixed;
		}
	}
	[[nodiscard]] std::optional<uint32_t> BufferFilledWith() const noexcept {
		if (!m_buffer_modified || m_buffer_fill != BufferFill::Value || m_buffer_whole || m_buffer_ranges.size() != 1 ||
		    m_buffer_ranges.front().first > info.data.address || m_buffer_ranges.front().second < info.data.End())
			return std::nullopt;
		return m_buffer_fill_value;
	}
	[[nodiscard]] const std::vector<std::pair<uint64_t, uint64_t>>& BufferModifiedRanges() const noexcept {
		return m_buffer_ranges;
	}
	void ClearBufferModified() noexcept {
		m_buffer_modified = false;
		m_buffer_whole    = false;
		m_buffer_ranges.clear();
		m_buffer_fill = BufferFill::None;
	}

private:
	void AddBufferRange(uint64_t begin, uint64_t end) {
		if (!m_buffer_modified) {
			m_buffer_whole = false;
			m_buffer_ranges.clear();
		}
		m_buffer_modified = true;
		if (!m_buffer_whole && begin < end) {
			auto at = std::lower_bound(m_buffer_ranges.begin(), m_buffer_ranges.end(), begin,
			                           [](const auto& range, uint64_t value) { return range.second < value; });
			auto last = at;
			while (last != m_buffer_ranges.end() && last->first <= end) {
				begin = std::min(begin, last->first);
				end   = std::max(end, last->second);
				++last;
			}
			at = m_buffer_ranges.erase(at, last);
			m_buffer_ranges.insert(at, {begin, end});
			// (Past a few, all of it: what a whole upload costs. More in an image uploaded a piece at a time anyway (256 MiB
			// and up, TextureCache's ChunkedUploadMin), where the whole is GBs: a texture pool's range over memory the GPU
			// writes in many places, issue #49.)
			if (m_buffer_ranges.size() > (info.data.size >= (uint64_t {256} << 20u) ? 256u : 16u)) {
				m_buffer_whole = true;
				m_buffer_ranges.clear();
			}
		}
		++validity;
		MoveImageStateEpoch(this);
	}

public:
	[[nodiscard]] bool IsStencilModified() const noexcept { return m_stencil_modified; }
	void               MarkStencilModified() noexcept {
		m_stencil_modified = true;
		++validity;
		MoveImageStateEpoch(this);
	}
	void               ClearStencilModified() noexcept { m_stencil_modified = false; }

	[[nodiscard]] bool Overlaps(uint64_t address, uint64_t size,
	                            bool pages = false) const noexcept {
		return pages ? ImagePageRangesOverlap(info.data.address, info.data.size, address, size)
		             : ImageRangeOverlaps(info.data.address, info.data.size, address, size);
	}
	[[nodiscard]] bool SafeToDownload() const noexcept {
		return IsGpuModified() && !IsBufferModified() && !IsCpuDirty();
	}
	[[nodiscard]] bool IsTracked() const noexcept { return track_addr != 0 && track_addr_end != 0; }
	[[nodiscard]] uint64_t AccountedSize() const noexcept {
		// (vram-recorte: without the levels it does not hold; fixed for the image's life, as its registration counts it)
		return backing.image == nullptr ? 0 : (info.data.size - recorte_bytes + 1023) & ~uint64_t {1023};
	}
	[[nodiscard]] uint64_t HashGuestEdges() const;

	// Unique per image object: a deleted image's slot id goes to later images. (First, with validity: on the line of
	// the slot's liveness, which a lookup reads anyway.)
	uint64_t         serial             = 0;
	// Its slot's entry in the image serials (ImageSerials; UINT32_MAX until the texture cache inserted it).
	uint32_t         serial_slot        = UINT32_MAX;
	// Moves with each change of what a use of the image was proven by (RenderExecutor::TableValidateSet): bytes the CPU
	// wrote or may have written, a GPU buffer or stencil-plane write over them, the first GPU write or use as a target or
	// storage (a texture used so refreshes whole), its metadata, a stencil association. Registrations over its pages are
	// stamped instead (TextureCache::RegistrationsSince). (Atomic: the fault handler's threads move it too.)
	std::atomic<uint64_t> validity {0};
	ImageInfo        info;
	VulkanImage      backing;
	std::vector<CachedImageView> views;
	ImageUsage       usage;
	ImageBinding     binding;
	bool             registered     = false;
	bool             guest_alias    = false; // TextureCache::GuestTexture: another view of its memory is an image too
	// (Mode 4) Its upload is running with the texture cache's shared readers let in (TextureCache::UploadWindow); they take
	// it as not current. Written by the GPU thread with no reader inside. (In the padding before query_epoch: no field
	// moves.)
	bool             refreshing     = false;
	mutable uint32_t query_epoch    = 0;
	uint64_t         track_addr     = 0;
	uint64_t         track_addr_end = 0;
	// Page-aligned ranges inside the tracked pages the image stopped watching after partial
	// CPU writes; always inside CpuDirtyRanges while the image is partially dirty.
	std::vector<std::pair<uint64_t, uint64_t>> untracked_holes;
	ImageId          depth_id {};
	uint64_t         frame_accessed_last = 0; // TextureCache::AdvanceFrame count at the last use
	size_t           lru_id             = 0;
	// Transit group that last set the whole-image state; see BeginTransitGroup.
	uint64_t         transit_group      = 0;
	// The staging copy of the last whole-image upload (null: none or not refillable) and the command buffer it was
	// recorded in (CommandScheduler::CommandSerial): TextureCache::InitializeImage.
	const Buffer*    staged_ring        = nullptr;
	uint64_t         staged_offset      = 0;
	uint64_t         staged_serial      = 0;
	// The barrier state (backing.state, backing.subresource_states, transit_group): changed under this lock, which a
	// speculative translation's thread reads it under (SpeculativeEntry). state_busy: 0 free, 1 held, 2 held with a
	// thread asleep on it. A taker that finds it held spins a little, then sleeps (LockStateContended). Under
	// KYTY_SPECULATE=4 the render thread (above the normal priority) and the speculation's threads share CPUs. Before,
	// every waiter spun without end. A holder preempted inside this lock (its subresource vector copies allocate) then
	// waited behind the render thread spinning on its CPU, and the speculation's threads spinning on the others, until
	// Windows raised it for having been ready ~4 s: mode-4 frames of 1.3-5.7 s, 20 in 43 min of the soak.
	struct StateLock {
		explicit StateLock(const Image& owner) noexcept: image(owner) {
			uint32_t expected = 0;
			if (!image.state_busy.compare_exchange_strong(expected, 1, std::memory_order_acquire, std::memory_order_relaxed))
				image.LockStateContended();
		}
		~StateLock() {
			if (image.state_busy.exchange(0, std::memory_order_release) == 2) image.state_busy.notify_one();
		}
		KYTY_CLASS_NO_COPY(StateLock);
		const Image& image;
	};
	void LockStateContended() const noexcept;
	mutable std::atomic<uint32_t> state_busy {0};
	// RegisterImage calls on this object: a proof names one registration.
	uint32_t         registrations      = 0;
	// TextureCache::ViewLevelBytes's last answer: the view's levels (base | count << 8; UINT32_MAX: none yet) and their
	// bytes [level_begin, level_end) (level_end 0: the view needs the whole image).
	mutable uint32_t level_view         = UINT32_MAX;
	mutable uint64_t level_begin        = 0;
	mutable uint64_t level_end          = 0;

private:
	friend struct ImageTestAccess;

	[[nodiscard]] static vk::ImageAspectFlags FullAspectMask(vk::Format format) noexcept;
	[[nodiscard]] static uint32_t             CopyRows(uint64_t row_size, uint32_t rows,
	                                                   uint64_t capacity) noexcept;
	[[nodiscard]] static std::pair<uint32_t, uint32_t>
	SanitizeCopyLayers(const Image& source, const Image& destination, uint32_t depth);

	GraphicContext&   m_graphics;
	CommandScheduler& m_scheduler;
	bool              m_create_failed    = false;
	uint64_t          m_maybe_cpu_hash   = 0;
	void NoteCpuDirty() const noexcept {
		++t_images_moves;
		s_cpu_dirty_epoch.fetch_add(1, std::memory_order_release);
		ImageSerials::Move(serial_slot);
	}
	inline static std::atomic<uint64_t> s_cpu_dirty_epoch {1};
	bool              m_cpu_dirty        = false;
	bool              m_maybe_cpu_dirty  = false;
	bool              m_maybe_hash_valid = false;
	bool              m_gpu_modified     = false;
	bool              m_buffer_modified  = false;
	bool              m_buffer_whole     = false; // (with m_buffer_modified: where is not known)
	std::vector<std::pair<uint64_t, uint64_t>> m_buffer_ranges;
	enum class BufferFill : uint8_t { None, Value, Mixed };
	BufferFill        m_buffer_fill       = BufferFill::None;
	uint32_t          m_buffer_fill_value = 0;
	bool              m_stencil_modified  = false;
	bool              m_partial_dirty     = false;
	std::vector<std::pair<uint64_t, uint64_t>> m_dirty_ranges;

public:
	// (Mode 4 only; last, after every field the other modes read, whose offsets stay as they were.) Changed's stamps: the
	// latest resolution epoch of a registration or unregistration over its bytes (its own too), kept while KYTY_SPECULATE
	// is 4 (TextureCache::StampRegistrationPages).
	mutable std::atomic<uint64_t> overlap_epoch {0};
	// (vram-recorte, local/vram-recorte.h; last: no field above moves) The guest level the Vulkan image's level 0 is (0: the
	// whole chain) and the guest bytes of the levels below it (not in video memory), fixed at its making. The lowest
	// BASE_LEVEL its views asked for in this window of 10 s and the one before (0xff: none), its making (ms), and whether
	// it was made again for a lower level (its first refresh is timed).
	uint32_t                      recorte       = 0;
	uint64_t                      recorte_bytes = 0;
	std::atomic<uint8_t>          recorte_min_cur {0xff}, recorte_min_prev {0xff};
	uint64_t                      recorte_ms     = 0;
	bool                          recorte_rehecha = false;
	double                        recorte_up_ms   = 0; // (its lookup's part: the old one freed, this one made)
	void NoteViewBase(uint32_t base) noexcept {
		const auto b = static_cast<uint8_t>(base < 0xfe ? base : 0xfe);
		if (b < recorte_min_cur.load(std::memory_order_relaxed)) recorte_min_cur.store(b, std::memory_order_relaxed);
	}
};

namespace ImageOps {

void                                 Validate(const ImageInfo& info);
[[nodiscard]] Prospero::BufferFormat RenderTargetTransferFormat(uint32_t bytes_per_element);

} // namespace ImageOps

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_IMAGE_H_
