#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_IMAGE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_IMAGE_H_

#include "common/alignment.h"
#include "common/assert.h"
#include "common/slotVector.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/image/imageInfo.h"
#include "local/weave.h" // wolv-weave-b (2f-b)

#include <mutex>
#include <compare>
#include <limits>
#include <atomic>
#include <optional>
#include <source_location>
#include <span>
#include <utility>
#include <vector>

namespace Libs::Graphics {

class Buffer;
class CommandScheduler;
class TileManager;
class CommandRecorder;
struct ImageTestAccess;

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
};

// ---- wolv-weave-b (2f-b) solo weave
class Image;
// wolv-weave-b (2f-b, weaveImageDebts.cpp): solo en un worker del weave (Weave::OffGpuThread()). Su enlace del draw
// (no el de la imagen compartida), su transicion apuntada como deuda del empalme, y su nota de bindless como deuda.
[[nodiscard]] ImageBinding& WeaveBindingOf(const Image& image);
// (18/12 c) True: una escritura repetida de un draw posterior ("en su sitio"): el llamador graba aqui la barrera que
// pondria Image::GetBarriers en un solo hilo (repeat_guest: t_guest_transit).
[[nodiscard]] bool WeaveNoteTransit(const Image& image, vk::ImageLayout layout, vk::AccessFlags2 access,
                                    const std::optional<ImageSubresourceRange>& range, bool guest_scope,
                                    bool repeat_guest);
void WeaveNoteBindless(const Image& image);
// ---- fin (2f-b)

class Image final {
public:
	Image(GraphicContext& graphics, CommandScheduler& scheduler, const ImageInfo& info);
	~Image();
	KYTY_CLASS_NO_COPY(Image);

	[[nodiscard]] vk::ImageView FindView(const ImageViewInfo& view_info);
// ---- wolv-weave-b (2f-b) solo weave
	// wolv-weave-b (2f-b): la vista que FindView devolveria si ya existe (nula si la crearia o si tocaria niveles
	// dispersos); no escribe nada. Un worker del weave la pide bajo el m_lock de la TextureCache.
	[[nodiscard]] vk::ImageView FindViewNoCreate(const ImageViewInfo& view_info) const;
	// wolv-weave-b (2f-b): el enlace del draw (is_bound, is_target...). En un worker del weave, el suyo (empieza vacio
	// en cada parcela y lo vacia ResetBindings, como en el hilo GPU); sin el weave, `binding`.
	[[nodiscard]] ImageBinding& Binding() {
		if (Weave::OffGpuThread()) [[unlikely]]
			return WeaveBindingOf(*this);
		return binding;
	}
	[[nodiscard]] const ImageBinding& Binding() const {
		if (Weave::OffGpuThread()) [[unlikely]]
			return WeaveBindingOf(*this);
		return binding;
	}
// ---- fin (2f-b)
	using Barriers = std::vector<vk::ImageMemoryBarrier2>;
	// KYTY_GUEST_STORAGE_REPEAT=1: a shader write that guest draws and dispatches repeat in the same
	// layout and access gets no barrier between them, as nothing but the guest's own barriers
	// (EmitGlobalBarrier) orders them on the console. A repeated write after any other access (an
	// upload, a copy, a helper pass) keeps its barrier. The scope marks the transitions of a guest
	// draw's or dispatch's bindings.
	struct GuestTransitScope {
		GuestTransitScope();
		~GuestTransitScope();
		GuestTransitScope(const GuestTransitScope&)            = delete;
		GuestTransitScope& operator=(const GuestTransitScope&) = delete;
		bool m_previous;
		bool m_previous_bind;
	};
	// KYTY_GENERAL_GUEST (image.cpp).
	[[nodiscard]] static bool GeneralGuestEnabled();
	[[nodiscard]] Barriers GetBarriers(vk::ImageLayout                      destination_layout,
	                                   vk::AccessFlags2                     destination_access,
	                                   vk::PipelineStageFlags2              destination_stage,
	                                   std::optional<ImageSubresourceRange> range);
	// Records through the recording thread when given a threaded CommandBuffer::Recorder(); a raw
	// command buffer converts.
	void Transit(vk::ImageLayout destination_layout, vk::AccessFlags2 destination_access,
	             std::optional<ImageSubresourceRange> range, const CommandRecorder& command_buffer,
	             std::source_location site = std::source_location::current());
	void Upload(std::span<const vk::BufferImageCopy> copies, vk::Buffer buffer, uint64_t offset,
	            uint64_t size);
	void Download(std::span<const vk::BufferImageCopy> copies, vk::Buffer buffer, uint64_t offset,
	              uint64_t size);
	void CopyImage(Image& source);
	void Resolve(Image& source, const ImageSubresourceRange& source_range,
	             const ImageSubresourceRange& destination_range);
	void CopyImageWithBuffer(Image& source, Buffer& buffer, TileManager& tiler);
	void CopyMip(Image& source, uint32_t mip, uint32_t layer);

	void InvalidateCpuWrite(uint64_t vaddr, uint64_t size) {
		if (ImageRangeOverlaps(info.data.address, info.data.size, vaddr, size)) {
			m_cpu_dirty        = true;
			m_maybe_cpu_dirty  = false;
			m_maybe_hash_valid = false;
		} else if (ImagePageRangesOverlap(info.data.address, info.data.size, vaddr, size)) {
			m_maybe_cpu_dirty = true;
		}
	}

	[[nodiscard]] bool IsCpuDirty() const { return m_cpu_dirty || m_maybe_cpu_dirty; }
	[[nodiscard]] bool IsDefinitelyCpuDirty() const { return m_cpu_dirty; }
	[[nodiscard]] bool IsMaybeCpuDirty() const { return m_maybe_cpu_dirty; }
	void               MarkMaybeCpuDirty() {
		if (!m_cpu_dirty) {
			m_maybe_cpu_dirty = true;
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
	}

	[[nodiscard]] bool IsGpuModified() const noexcept { return m_gpu_modified; }
	void               MarkGpuModified() noexcept { m_gpu_modified = true; }
	void               ClearGpuModified() noexcept { m_gpu_modified = false; }

	[[nodiscard]] bool IsBufferModified() const noexcept { return m_buffer_modified; }
	void               MarkBufferModified() noexcept { m_buffer_modified = true; }
	void               ClearBufferModified() noexcept { m_buffer_modified = false; }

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
		return backing.image == nullptr ? 0 : Common::AlignUp(info.data.size, 1024);
	}
	[[nodiscard]] uint64_t HashGuestEdges() const;

	ImageInfo        info;
	VulkanImage      backing;
	std::vector<CachedImageView> views;
	ImageUsage       usage;
	ImageBinding     binding;
	// KYTY_TEX_SAME_SKIP (textureCache.cpp InitializeImage): XXH3 of the guest bytes of the last
	// CPU upload; state 0 never uploaded, 1 uploaded once (no hash yet), 2 hash valid. Anything
	// but a CPU upload writing the image (copy, clear, shader write) sets it back to 1.
	uint64_t         same_upload_hash  = 0;
	uint8_t          same_upload_state = 0;
	void             InvalidateSameUpload() noexcept {
		if (same_upload_state > 1) same_upload_state = 1;
	}
	bool             registered     = false;
	// Referenced by a bindless table slot: the collector keeps it, and unregistering it tells the
	// table (TextureCache::on_bindless_unregister) to repoint the slot.
	bool             bindless_pinned = false;
	// v438zn ([tex-levels]): the finest level any view of this image has asked for since it was
	// made, and the base level of the view asked for last (0xff: no view yet). Read by the census
	// only: the host image holds every level of the chain, whatever the views ask for.
	uint8_t          lowest_view_level = 0xff;
	uint8_t          latest_view_level = 0xff;
	// v438zp ([tex-reach]): the same with the view's minimum LOD counted in: the finest level a
	// filtered sample through the view can touch is its base level plus the whole part of the clamp.
	uint8_t          lowest_reach_level = 0xff;
	uint8_t          latest_reach_level = 0xff;
	// v438zr (KYTY_TEX_SPARSE): set when the host image is sparse; which levels have memory.
	SparseImageState sparse;
	// Gives memory to the levels from `first` on that have none. True when levels were added;
	// with `upload_again` the image is then uploaded again from guest memory (the new levels are
	// empty). Nothing to do for an image that is not sparse.
	bool EnsureSparseLevels(uint32_t first, bool upload_again = true);
	// [tex-offload] (cache/texOffload.h, KYTY_TEX_OFFLOAD): 0 in RAM, 1 being checked, 2 RAM dropped (lives only in
	// VRAM). The epoch moves with every change of the contents (TextureCache::OffloadGuard); the quiet frame is
	// the presented frame of the last change; skip_epoch: the epoch an exclusion was counted for (once each).
	uint8_t          offload_state      = 0;
	uint32_t         offload_epoch      = 0;
	uint32_t         offload_skip_epoch = UINT32_MAX;
	uint64_t         offload_quiet_frame = 0;
	ImageId          self_id {}; // set by TextureCache::InsertImage
	mutable uint32_t query_epoch    = 0;
	uint64_t         track_addr     = 0;
	uint64_t         track_addr_end = 0;
	ImageId          depth_id {};
	// The current stencil plane's mapping into the depth image, also retained by its association.
	ImageSubresourceRange stencil_subresources;
	uint64_t         tick_accessed_last = 0;
	// Presented frame of the last access: overlapping aliases age by frames as well as by ticks
	// (TextureCache::ResolveOverlap, KYTY_IMAGE_ALIAS_AGE).
	uint64_t         frame_accessed_last = 0;
	uint64_t         frame_guest_dropped = 0; // when the guest last dropped it from its heaps
	size_t           lru_id             = 0;
	// Last GPU writer among live overlapping aliases; cleared when another alias takes the bytes.
	bool             alias_owner        = false;
	// CommandScheduler tick, and metadata slices, MaterializeDccClear last resolved this image's
	// DCC metadata for. UINT64_MAX means never checked. Lets repeated FindImage lookups within
	// the same still-unsubmitted recording (i.e. many draws to the same bound render target) skip
	// the synchronous GPU readback after the first one -- a real re-clear in a later recording
	// still gets caught because the tick will have advanced by then.
	uint64_t         dcc_clear_checked_tick  = UINT64_MAX;
	uint32_t         dcc_clear_checked_first = 0;
	uint32_t         dcc_clear_checked_count = 0;

private:
	friend struct ImageTestAccess;

	[[nodiscard]] static vk::ImageAspectFlags FullAspectMask(vk::Format format) noexcept;
	[[nodiscard]] static uint32_t             CopyRows(uint64_t row_size, uint32_t rows,
	                                                   uint64_t capacity) noexcept;
	[[nodiscard]] static std::pair<uint32_t, uint32_t>
	SanitizeCopyLayers(const Image& source, const Image& destination, uint32_t depth);

	GraphicContext&   m_graphics;
	CommandScheduler& m_scheduler;
	uint64_t          m_maybe_cpu_hash   = 0;
	bool              m_cpu_dirty        = false;
	bool              m_maybe_cpu_dirty  = false;
	bool              m_maybe_hash_valid = false;
	bool              m_gpu_modified     = false;
	bool              m_buffer_modified  = false;
};

// Changes of a bindless-pinned image's state that the per-draw bindless pass checks
// (RenderExecutor::CommitBindings): its layout, render-target use and registration. A heap is
// rechecked only when this changed since it was last checked, or for the images resolved since.
inline std::atomic<uint64_t> g_bindless_state_generation {1};
// The pinned images whose state changed, for the engine method's per-draw pass (E5), which looks
// at these and at newly settled images only, instead of every image of a heap.
struct BindlessStateChanges {
	std::mutex           mutex;
	std::vector<ImageId> ids;
};
inline BindlessStateChanges g_bindless_state_changes;
inline void NoteBindlessStateChange(const Image& image) noexcept {
	// wolv-weave-b (2f-b): en un worker, deuda del empalme (lo hace el hilo GPU, en orden).
	if (Weave::OffGpuThread()) [[unlikely]] {
		WeaveNoteBindless(image);
		return;
	}
	if (image.bindless_pinned) {
		g_bindless_state_generation.fetch_add(1, std::memory_order_relaxed);
		std::scoped_lock lock {g_bindless_state_changes.mutex};
		g_bindless_state_changes.ids.push_back(image.self_id);
	}
}

namespace ImageOps {

void                                 Validate(const ImageInfo& info);
[[nodiscard]] Prospero::BufferFormat RenderTargetTransferFormat(uint32_t bytes_per_element);

} // namespace ImageOps

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_IMAGE_H_
