#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_TEXTURECACHE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_TEXTURECACHE_H_

#include "local/weave.h" // wolv-weave-b (2f)
#include <chrono>
#include "common/abi.h"
#include "common/common.h"
#include "common/lruCache.h"
#include "common/slotVector.h"
#include "graphics/host_gpu/pageManager.h"
#include "graphics/host_gpu/regionManager.h"
#include "graphics/host_gpu/renderer/cache/multiLevelPageTable.h"
#include "graphics/host_gpu/renderer/cache/texOffload.h"
#include "graphics/host_gpu/renderer/cache/weaveEpochs.h"
#include "graphics/host_gpu/renderer/image/blitHelper.h"
#include "graphics/host_gpu/renderer/image/image.h"
#include "graphics/host_gpu/renderer/image/tiler.h"

#include <algorithm>
#include <atomic>
#include <bit>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Libs::Graphics {

struct GraphicContext;
class Buffer;
class BufferCache;
class CommandBuffer;
class CommandScheduler;
class RenderExecutor;
struct TextureCacheTestAccess;

class TextureCache {
public:
	// Bytes of every image upload so far (UploadImage); the bindless feedback round meters its
	// per-frame streaming bandwidth with it (KYTY_BINDLESS_FEEDBACK_MB).
	std::atomic<uint64_t> uploaded_bytes_total {0};
	// Called before a bindless-pinned image is unregistered.
	std::function<void(ImageId)> on_bindless_unregister;
	// Called right before an image is destroyed; true keeps it one more GPU tick (a bindless slot
	// still held one of its views and was repointed).
	std::function<bool(const Image&)> on_image_release;
	enum class BindingType : uint8_t { Texture, Storage, RenderTarget, DepthTarget, VideoOut };

	struct ImageDesc {
		ImageInfo     info;
		ImageViewInfo view_info;
		BindingType   type = BindingType::Texture;
		// v438zr: the shader reads this texture without filtering (a texel fetch or a size
		// query), or writes it: such a view keeps every level (a fetch is not clamped by the
		// minimum LOD). Not part of any lookup.
		bool          whole_chain = false;
	};

	TextureCache(GraphicContext& graphics, CommandScheduler& scheduler, PageManager& page_manager,
	             BufferCache& buffer_cache);
	~TextureCache();
	KYTY_CLASS_NO_COPY(TextureCache);

	[[nodiscard]] ImageId       FindImage(ImageDesc& desc, bool exact_format = false);
	// wolv-weave-b (2b): FindImage sin crear para un worker del weave (textureCache.cpp); fallo = motivo en `miss`.
	enum class WeaveImageMiss : uint8_t { None, Null, Absent, StaleAlias, Format, Resources, Metadata, VideoOut, Offload };
	[[nodiscard]] static const char* WeaveImageMissName(WeaveImageMiss miss) noexcept {
		constexpr const char* names[] = {"ninguno", "imagen-nula", "imagen-no-creada", "alias-viejo", "formato",
		                                 "recursos", "metadatos-dcc", "video-out", "tex-offload"};
		return names[static_cast<uint32_t>(miss)];
	}
	[[nodiscard]] ImageId FindImageNoCreate(const ImageDesc& desc, bool exact_format, WeaveImageMiss& miss);
	// ---- wolv-weave-b (18-12f) solo weave
	// (18/12 f) "imagen-no-creada" de los workers por uso (textura, storage, color, profundidad), tamano y formato (los 3
	// mas vistos), desde el ultimo informe (la linea [weave] imagen-no-creada).
	[[nodiscard]] static std::string WeaveAbsentReport();
	// wolv-weave-b (18-12g) solo weave: por que "imagen-registrada" (hilo GPU, en el rechazo) y el informe cada 5 s.
	void                             WeaveNoteRegisteredWhy(ImageId id, uint64_t serial, uint64_t epoch);
	[[nodiscard]] static std::string WeaveRegisteredReport();
	// wolv-weave-d solo weave: el empalme repite una FindImage del worker (misma imagen, sin crear) y mira si la busqueda
	// iba a otro rango que el de su imagen (lo mira el worker al buscar; stencil por su profundidad: se repite siempre).
	[[nodiscard]] bool WeaveStillFinds(const ImageDesc& desc, bool exact_format, ImageId id);
	[[nodiscard]] bool WeaveLookupOffRange(const ImageDesc& desc, ImageId id);
	// ---- fin (18-12f)
// ---- wolv-weave-b (2f-b) solo weave
	// wolv-weave-b (2f-b): un worker del weave, bajo m_lock, sin escribir nada. `kind` 0 textura (FindTexture), 1
	// objetivo de color (FindRenderTarget), 2 de profundidad (FindDepthTarget): la vista que daria si la imagen esta
	// viva (id y generacion), cumple lo que la busqueda pide (si no, saldria con EXIT o crearia) y la vista existe; si
	// no, nula con el motivo en `miss`. `samples` y `extent`: los del respaldo de la imagen.
	struct WeavePeek {
		Image*          image   = nullptr;
		uint32_t        samples = 1;
		vk::Extent3D    extent {};
	};
	// wolv-weave-b (17/12): la linea [weave] escritura (hilo GPU; vacia lo contado).
	[[nodiscard]] std::string WeaveTakeStorageStats();
	void                      WeaveNoteStorage(const Image& image, const ImageDesc& desc); // (bajo m_lock)
	[[nodiscard]] vk::ImageView WeavePeekView(ImageId id, const ImageDesc& desc, uint32_t kind, WeavePeek& peek,
	                                          const char*& miss);
	// wolv-weave-b (2f-b): una textura dispersa a la que FindTexture daria memoria (EnsureSparseLevels haria algo).
	[[nodiscard]] static bool WeaveSparseReach(const Image& image, const ImageDesc& desc);
	// wolv-weave-b (2f-b): el estado HTile de `address` (bajo m_lock): si hay entrada y si su capa esta limpia.
	[[nodiscard]] bool WeaveMetaCleared(uint64_t address, uint32_t slice, bool& exists);
	// wolv-weave-b (2f-b): la imagen por id; en un worker del weave, bajo m_lock (m_slot_images es un deque que el hilo
	// GPU hace crecer bajo m_lock).
	[[nodiscard]] Image* WeaveTryGetImage(ImageId id) {
		if (Weave::OffGpuThread()) [[unlikely]] {
			std::scoped_lock lock {m_lock};
			return m_slot_images.try_get(id);
		}
		return m_slot_images.try_get(id);
	}
	// wolv-weave-b (2f-b): la descripcion de la vista `view` de la imagen `id` (bajo m_lock); false si no esta.
	[[nodiscard]] bool WeaveViewInfo(ImageId id, vk::ImageView view, ImageViewInfo& info);
// ---- fin (2f-b)
	void                        UpdateImage(ImageId id);
	[[nodiscard]] ImageId       FindImageFromRange(uint64_t address, uint64_t size,
	                                               bool ensure_valid = true);
	[[nodiscard]] vk::ImageView FindTexture(ImageId id, const ImageDesc& desc);
	// Texture dump (KYTY_DUMP_TEXTURES_TRIGGER): textures bound in the frame after `frame`, plus
	// the bindless images the usage probe saw sampled (AddTextureDumpImages), are written out.
	void BeginTextureDump(uint64_t frame);
	// KYTY_WATCH_IMAGE_ADDR (descriptors.cpp): copies every layer of mip 0 of one image out, with
	// the guest bytes at the same moment, and writes both to _ShaderDump once the copy lands.
	void WatchImageDump(ImageId id, uint64_t frame, const char* tag = "");
	// Diagnostics (KYTY_GBUF_PATCHES): an 8x5 grid of 16x16 patches of the image, read back
	// in command order; PollWatchImageDumps prints one hash a patch ([gpatch]).
	void WatchImagePatches(ImageId id, uint64_t frame, std::string label);
	void PollWatchImageDumps();
	void AddTextureDumpImages(std::span<const ImageId> ids);
	[[nodiscard]] vk::ImageView FindRenderTarget(ImageId id, const ImageDesc& desc);
	[[nodiscard]] vk::ImageView FindDepthTarget(ImageId id, const ImageDesc& desc);
	// Null when the slot is free (diagnostics outside the renderer, KYTY_PRESENT_RT).
	[[nodiscard]] Image*        TryGetImage(ImageId id) { return m_slot_images.try_get(id); }
	[[nodiscard]] Image&        GetImage(ImageId id) {
		// wolv-weave-b (2f-b): en un worker del weave, bajo m_lock (sin TouchImage: el uso lo paga el empalme).
		if (Weave::OffGpuThread()) [[unlikely]] {
			std::scoped_lock lock {m_lock};
			return m_slot_images[id];
		}
		auto& image = m_slot_images[id];
		// wolv-weave-b (2f): el uso (LRU) es del hilo GPU; el de un worker del weave lo debe el empalme (TouchSpeculated).
		if (!Weave::OffGpuThread()) [[likely]] TouchImage(image);
		return image;
	}
	void MarkGpuWritten(ImageId id);

	[[nodiscard]] bool ClearImageFromBuffer(CommandBuffer& command, uint64_t address, uint64_t size,
	                                        uint32_t packed_clear);
	void               InvalidateMemory(uint64_t address, uint64_t size);
	void               InvalidateMemoryFromGPU(uint64_t address, uint64_t size);
	// A shader bound a written storage buffer starting at address: images that start there and
	// hold guest-memory contents (not GPU-rendered ones, whose data lives only in the image) are
	// refreshed from the buffer before their next use.
	void               NoteShaderBufferWrite(uint64_t address);

	[[nodiscard]] bool IsMeta(uint64_t address);
	[[nodiscard]] bool IsMetaCleared(uint64_t address, uint32_t slice);
	[[nodiscard]] bool ClearMeta(uint64_t address);
	[[nodiscard]] bool TouchMeta(uint64_t address, uint32_t slice, bool is_clear);
	// KYTY_OPT_DISPATCH (renderCompute.cpp): the metadata address set without the lock. The count
	// and the generation change, under m_lock, with every insert or erase of m_surface_metas.
	[[nodiscard]] size_t   MetaCount() const noexcept { return m_meta_count.load(std::memory_order_acquire); }
	[[nodiscard]] uint64_t MetaGeneration() const noexcept {
		return m_meta_generation.load(std::memory_order_acquire);
	}

	void UnmapMemory(uint64_t address, uint64_t size);
	// [tex-offload] (texOffload.h, KYTY_TEX_OFFLOAD=1): once a frame on the GPU thread: finishes restores and
	// checks, starts the check of quiet images, drops the RAM of the checked ones, prints [tex-offload].
	void RunTexOffload();
	// GPU thread (or the renderer held): every dropped texture over [vaddr, vaddr + size) back in guest memory
	// (downloaded from the GPU, waited for) before this returns. Takes m_lock unless this thread holds it.
	void OffloadRestoreRange(uint64_t vaddr, uint64_t size, TexOffload::Kind kind);
	void ProcessDownloadImages();
	void RunGarbageCollector();
	// The guest no longer refers to this bindless image from any heap entry (it replaced or
	// cleared them): free it once no draw has used it for a few frames (engine method).
	void ReleaseDroppedByGuest(ImageId id);
	// Bindless images no draw sampled during the last usage probe (BindlessTable::
	// CollectUnusedImages). They stay pinned, but under memory pressure the collector may free
	// them like any other image; a key that samples one again asks for it anew. Replaces the
	// previous set.
	void SetBindlessEvictable(std::span<const ImageId> ids);
	// Whether the cache's images are above the collector's pressure threshold.
	// All images, pinned ones included, against the bound: eager settling pauses on it. Settling
	// ahead while the collector freed other images under the bound lost the device at ~57 s into
	// a new game, every time (2026-10-07, ISSUES #17); the collector's own thresholds use
	// CollectableMemory.
	[[nodiscard]] bool UnderPressure() const noexcept {
		return m_total_used_memory >= m_pressure_gc_memory;
	}
	// v386 [mem-census]: what the cache holds.
	[[nodiscard]] uint64_t TotalUsedMemory() const noexcept { return m_total_used_memory; }
	[[nodiscard]] uint64_t PinnedMemory() const noexcept { return m_pinned_bytes; }
	[[nodiscard]] size_t   ImageCount() const noexcept { return m_slot_images.size(); }
	[[nodiscard]] uint64_t PressureThreshold() const noexcept { return m_pressure_gc_memory; }
	[[nodiscard]] size_t   EvictableCount() const noexcept { return m_bindless_evictable.size(); }
	[[nodiscard]] uint64_t EvictableBytes() const noexcept { return m_evictable_bytes; }
	// v387: the collector's totals since start ([mem-census]): images freed, MB freed, of them
	// bindless ones (unsampled in the last usage probe), GPU-written ones written back first.
	struct GcTotals {
		uint64_t freed = 0, freed_mb = 0, bindless = 0, written_back = 0, trim_runs = 0, trim_backoffs = 0,
		         trim_gpu_skipped = 0;
	};
	[[nodiscard]] GcTotals GetGcTotals() const;
	// v438zn [tex-levels]: how much of the texture memory is in levels finer than any view asks
	// for. A streamed texture's descriptor names the whole chain and a base level; the game maps
	// memory for the levels from the base level on, and the host image is made for the whole chain.
	// Counted over registered images with more than one level, one sample, a host image and no
	// GPU writes; `pinned_*` is the part of each number that heap textures hold.
	struct LevelCensus {
		uint64_t images = 0, bytes = 0, pinned_bytes = 0;
		// Levels finer than the finest level any view has asked for since the image was made.
		uint64_t unasked_images = 0, unasked_bytes = 0, unasked_pinned_bytes = 0;
		// Of those bytes: in guest memory the game does not have mapped now.
		uint64_t unasked_unmapped_bytes = 0;
		// Levels finer than the base level of the view asked for last.
		uint64_t below_latest_images = 0, below_latest_bytes = 0, below_latest_pinned_bytes = 0;
		// Images no view has asked for at all.
		uint64_t unviewed_images = 0, unviewed_bytes = 0;
	};
	[[nodiscard]] LevelCensus GetLevelCensus();
	// v438zo [tex-share]: whether the texture memory is held once. Over every registered image with
	// a host image and a guest range: the guest bytes they are accounted with, the bytes the
	// allocator gave them, the bytes of guest memory their ranges cover together (less than the
	// sum when images share memory), the images whose range lies inside another image's, and the
	// bytes of their ranges the game does not have mapped now.
	struct ShareCensus {
		uint64_t images = 0, bytes = 0, host_bytes = 0, covered_bytes = 0;
		uint64_t inside_images = 0, inside_bytes = 0, same_range_images = 0, same_range_bytes = 0;
		uint64_t unmapped_images = 0, unmapped_bytes = 0;
		uint64_t pinned_images = 0, pinned_bytes = 0, pinned_covered_bytes = 0;
		uint64_t gpu_written_bytes = 0;
	};
	[[nodiscard]] ShareCensus GetShareCensus();
	// v438zp [tex-reach]: [tex-share] counts an image as not mapped from its first unmapped byte
	// on, and a chain's finest level comes first: 5 GB "not mapped" (E1) is then either images
	// the game dropped, or chains whose finest levels the game has not mapped and keeps out of
	// reach with the descriptor's minimum LOD. This census tells them apart, level by level. Over
	// the images of LevelCensus:
	struct ReachCensus {
		uint64_t images = 0, bytes = 0;
		// Levels finer than any view can reach (base level plus the whole part of its LOD clamp).
		uint64_t out_of_reach_images = 0, out_of_reach_bytes = 0, out_of_reach_pinned_bytes = 0;
		uint64_t out_of_reach_unmapped_bytes = 0; // of them: not mapped by the game
		// Levels a view can reach whose memory the game has not mapped (they upload as zeros).
		uint64_t reachable_unmapped_images = 0, reachable_unmapped_bytes = 0;
		// Images with no level mapped at all.
		uint64_t no_level_mapped_images = 0, no_level_mapped_bytes = 0;
		// Levels finer than the last view can reach.
		uint64_t below_latest_reach_bytes = 0;
		// Images whose views carry a LOD clamp of one level or more.
		uint64_t clamped_images = 0;
		// The check on the test itself: bytes the range table calls not mapped whose first byte the
		// backing store can still read (the two tables disagree; should be 0).
		uint64_t unmapped_but_readable_bytes = 0;
	};
	[[nodiscard]] ReachCensus GetReachCensus();
	// v438zr [tex-sparse]: the sparse images, the memory bound to them, and the bytes of their
	// levels that have none.
	struct SparseCensus {
		uint64_t images = 0, bound_bytes = 0, unbound_bytes = 0, partly_images = 0, binds = 0;
		// v438zu: levels that have memory but are finer than the last view can reach (by guest
		// size): what unbinding could free. Small as long as the game unmaps what it drops, since
		// an unmap frees the image and it is made again with the levels in reach.
		uint64_t idle_images = 0, idle_bytes = 0;
	};
	[[nodiscard]] SparseCensus GetSparseCensus();
	// Image bytes the collector may free: all but the bindless-pinned ones (refreshed once a frame).
	// v392: under memory pressure (the trim mark or the shared shortfall) the pinned images the
	// last usage probe found unsampled count too: the collector may free them then, and with only
	// the unpinned bytes counted it stopped short of them (an early return under 512 MB) while
	// the pinned ones were what grew.
	[[nodiscard]] uint64_t CollectableMemory() const noexcept {
		const uint64_t fixed = m_pinned_bytes - std::min(m_pinned_bytes, m_pressure_counts_evictable ? m_evictable_bytes : 0);
		return m_total_used_memory - std::min(m_total_used_memory, fixed);
	}

private:
	enum class TransferDirection { Upload, Download };
	struct TextureTransfer;
	struct ImageDownload;

	struct MetaDataInfo {
		enum class Type : uint8_t { CMask, FMask, HTile };

		Type     type;
		uint32_t clear_mask = UINT32_MAX;
	};

	struct OverlapResult {
		ImageId image;
		int32_t mip   = -1;
		int32_t layer = -1;
	};

	using ImageIds       = InlinePageOwnerList<ImageId, 16>;
	using ImagePageTable = MultiLevelPageTable<ImageIds, 20, 44, 14>;

	// Callers have validated the nonempty 44-bit range with TryGetPageRange.
	template <typename Func>
	static void ForEachPage(uint64_t address, size_t size, Func&& func) {
		using FuncReturn = typename std::invoke_result<Func, uint64_t>::type;
		static constexpr bool RETURNS_BOOL = std::is_same_v<FuncReturn, bool>;
		const uint64_t page_end = (address + size - 1) >> ImagePageTable::kPageBits;
		for (uint64_t page = address >> ImagePageTable::kPageBits; page <= page_end; ++page) {
			if constexpr (RETURNS_BOOL) {
				if (func(page)) {
					break;
				}
			} else {
				func(page);
			}
		}
	}

	[[nodiscard]] ImageId     InsertImage(const ImageInfo& info);
	[[nodiscard]] ImageId     GetNullImage(const ImageDesc& desc);

public:
	// (wolv-weave-b 2h: publico, lo llama el empalme de weaveTurn.cpp; hasta 2g nadie lo llamaba)
	// ---- wolv-weave-b pieza (d) (KYTY_WEAVE): epocas y registro de imagenes. Adaptado de DevList1454/KytyPS5
	// (weave-base 7bc1a47b2, TextureCache: ResolutionEpoch, EraseEpoch, StillResolved, StillResolvedExact,
	// RegistrationLogReaches, OverlapStampsCover, StillResolvedStamped, RefreshAtCommit, RefreshPending, LiveImageId,
	// TouchSpeculated), GPL-2 (weaveEpochs.h). Kept only when KYTY_WEAVE was on when the cache was made; without it the
	// epochs are 0 and every proof fails (a weave commit refuses). Wolverine's images have no serial of their own: an
	// image's serial is its id (slot index and generation, WeaveSerial), which a reuse of the slot changes; a
	// re-registration moves the epochs. The proofs take the id, not an Image&: the slot is checked first (no read of an
	// erased image). An image tex-offload holds (offload_state != 0) proves nothing (the weave distrusts it). GPU thread.
	[[nodiscard]] bool            WeaveEpochsOn() const noexcept { return m_weave_regs != nullptr; }
	[[nodiscard]] static uint64_t WeaveSerial(ImageId id) noexcept { return std::bit_cast<uint64_t>(id); }
	[[nodiscard]] uint64_t        ResolutionEpoch() const noexcept { return m_weave_regs ? m_weave_regs->ResolutionEpoch() : 0; }
	// Moves whenever an image's slot is erased: an id allocated when it was E is still allocated while it is E.
	[[nodiscard]] uint64_t        EraseEpoch() const noexcept { return m_weave_regs ? m_weave_regs->EraseEpoch() : 0; }
	// The id `image` is live under now ({} once its slot was erased or reused). `image` must still be readable.
	[[nodiscard]] ImageId         LiveImageId(const Image& image) const noexcept {
		const auto* live = m_slot_images.try_get(image.self_id);
		return live == &image ? image.self_id : ImageId {};
	}
	// The image `id` (of `serial`) still registered, and no image registered or unregistered over its pages since `epoch`.
	[[nodiscard]] bool StillResolved(ImageId id, uint64_t serial, uint64_t epoch) const;
	// As StillResolved, the pages refined by the registration log's exact ranges (false when the log does not reach back).
	[[nodiscard]] bool StillResolvedExact(ImageId id, uint64_t serial, uint64_t epoch) const;
	[[nodiscard]] bool RegistrationLogReaches(uint64_t epoch) const noexcept {
		return m_weave_regs != nullptr && m_weave_regs->LogReaches(epoch);
	}
	// Every registration after `epoch` was stamped into the images over its bytes (then StillResolvedStamped answers as
	// StillResolvedExact).
	[[nodiscard]] bool OverlapStampsCover(uint64_t epoch) const noexcept {
		return m_weave_regs != nullptr && m_weave_regs->OverlapStampsCover(epoch);
	}
	[[nodiscard]] bool StillResolvedStamped(ImageId id, uint64_t serial, uint64_t epoch) const;
	// A weave translation's image GPU work wrote through a buffer since it was found, refreshed at the commit as the
	// binding refreshes it (RefreshImage); false: not that image any more, or still buffer-modified after.
	[[nodiscard]] bool RefreshAtCommit(ImageId id, uint64_t serial);
	// Whether a binding of the image uploads anything first (a GPU buffer write or CPU writes over its bytes).
	[[nodiscard]] static bool RefreshPending(const Image& image) noexcept {
		return image.IsBufferModified() || image.IsCpuDirty();
	}
	// A weave translation's use of the image, when it is committed.
	void TouchSpeculated(ImageId id, uint64_t serial);

private:
	void                      RegisterImage(ImageId id);
	void                      UnregisterImage(ImageId id);
	void                      DeleteImage(ImageId id);
	void                      ReleaseImage(ImageId id);
	void                      FreeImage(ImageId id);
	void                      TouchImage(Image& image);
	void                      TrackImage(ImageId id);
	void                      TrackImageHead(ImageId id);
	void                      TrackImageTail(ImageId id);
	void                      UntrackImage(ImageId id);
	void                      UntrackImageHead(ImageId id);
	void                      UntrackImageTail(ImageId id);
	void                      MarkAsMaybeDirty(ImageId id, Image& image);
	void                      TrackImageDownload(ImageId id, Image& image);
	[[nodiscard]] static bool SameBacking(const ImageInfo& cached, const ImageInfo& requested,
	                                      bool exact_format);
	[[nodiscard]] static BindingType UploadBinding(const Image& image);

	// Caller holds m_lock; it also serializes the per-image query epoch.
	// wolv-weave-b (2b): el emparejamiento exacto de FindImage. Caller holds m_lock.
	[[nodiscard]] ImageId MatchExistingImage(const ImageDesc& desc, bool exact_format, const ImageIds& candidates) const;
	[[nodiscard]] static bool StencilReadFormat(vk::Format format) noexcept {
		return format == vk::Format::eS8Uint || format == vk::Format::eR8Uint || format == vk::Format::eR8Unorm;
	}
	[[nodiscard]] ImageIds      FindImagesInRegion(uint64_t address, uint64_t size,
	                                               bool page_overlap) const;
	[[nodiscard]] OverlapResult ResolveOverlap(const ImageInfo& requested, BindingType binding,
	                                           ImageId cached, ImageId merged);
	[[nodiscard]] ImageId       ResolveDepthOverlap(const ImageInfo& requested, BindingType binding,
	                                                ImageId cached);
	[[nodiscard]] ImageId       ExpandImage(const ImageInfo& info, ImageId source);
	void                        RefreshImage(ImageId id);
	void                        MaterializeColorClear(ImageId id, const ImageDesc& desc,
	                                                uint32_t metadata_base_layer);
	void                        InitializeImage(ImageId id);
	bool                        SameUploadSkip(Image& image); // KYTY_TEX_SAME_SKIP
	[[nodiscard]] TextureTransfer
	BuildTextureTransfer(const Image& image, BindingType binding, TransferDirection direction) const;
	[[nodiscard]] ImageDownload BuildDownload(const Image& image) const;
	void UploadImage(Image& image, Buffer& source, uint64_t source_offset);
	void DownloadImage(Image& image, Buffer& destination, uint64_t destination_offset,
	                       uint64_t destination_size, ImageDownload transfer);
	void DownloadDepth(Image& image, Buffer& destination, uint64_t destination_offset);
	void CommitGpuWrite(Image& image);
	// Caller holds m_lock. Volume layer ranges select depth slices.
	void ClearImage(CommandBuffer& command, ImageId id, vk::Format format,
	                const vk::ImageSubresourceRange& range, const vk::ClearValue& clear);
	void PrepareImageCopy(Image& image);
	void RefreshCopySource(ImageId id);
	[[nodiscard]] bool CopyD16(Image& destination, Image& source);
	void               CopyImage(ImageId destination, ImageId source);
	[[nodiscard]] ImageId AssociateStencil(ImageId depth, GuestRange stencil);
	void CopyImageMip(ImageId destination, ImageId source, uint32_t mip, uint32_t layer);
	void ValidateImageDesc(const ImageDesc& desc) const;

	// [tex-offload]. Caller holds m_lock. Every change of an image's contents passes here first: a dropped
	// image starts its restore (download recorded before the change), a check in flight is void.
	void OffloadGuard(Image& image, TexOffload::Kind kind = TexOffload::Kind::GpuWrite);
	struct OffloadDropped {
		ImageId  id;
		uint64_t end        = 0;
		uint64_t image_addr = 0;
		uint64_t image_size = 0;
		std::shared_ptr<TexOffload::EntryState> state;
	};
	struct OffloadRestore {
		std::shared_ptr<Buffer> staging;
		uint64_t                end        = 0;
		uint64_t                image_addr = 0;
		uint64_t                tick       = 0;
		TexOffload::Kind        kind       = TexOffload::Kind::Other;
		std::chrono::steady_clock::time_point start;
	};
	struct OffloadCheck {
		uint64_t token = 0;
		ImageId  id;
		uint32_t epoch  = 0;
		uint64_t tick   = 0;
		uint64_t offset = 0; // in the check ring
		uint64_t bytes  = 0; // ring bytes held (aligned)
		bool     posted = false;
	};
	// Records the download of `image` (zeroed first on the GPU) into destination at offset.
	[[nodiscard]] bool OffloadRecordDownload(Image& image, Buffer& destination, uint64_t offset);
	bool OffloadStartRestore(uint64_t begin, TexOffload::Kind kind); // caller holds m_lock
	void OffloadFinishRestore(uint64_t begin, bool wait);             // caller holds m_lock
	void OffloadRestoreRangeLocked(uint64_t vaddr, uint64_t size, TexOffload::Kind kind);
	void OffloadForget(uint64_t begin);                               // unwatched, RAM valid
	void OffloadSkip(Image& image, TexOffload::Skip skip);
	[[nodiscard]] bool OffloadEligible(Image& image, uint64_t frame);
	void OffloadArm(OffloadCheck& check, const TexOffload::CheckResult& result);

	void               InvalidateCpuAliases(uint64_t address, uint64_t size);
	// evicting: the collector writes the image back before freeing it; the write is dropped if
	// the guest bytes change before it lands (KYTY_EVICT_WRITEBACK_GUARD).
	// `landed`, when given, is set once the write-back has reached guest memory (or was dropped
	// because the guest wrote the bytes first): an evicted image is freed only then.
	[[nodiscard]] bool DownloadImageMemory(ImageId id, bool evicting = false,
	                                       std::shared_ptr<std::atomic<bool>>* landed = nullptr);

	GraphicContext&                                   m_graphics;
	CommandScheduler&                                 m_scheduler;
	TrackingSpinLock                                  m_lock;
	// KYTY_DUMP_TEXTURES_TRIGGER=<file>: the textures sampled in the frame after the file appears
	// are copied out (mip 0, layer 0) and written to _ShaderDump/texdump with their guest layout.
	struct TextureDump {
		ImageId                 id;
		std::unique_ptr<Buffer> buffer;
		uint64_t                bytes = 0;
	};
	void                     DumpTextureNote(ImageId id); // caller holds m_lock
	struct WatchDump {
		ImageId                 id;
		std::unique_ptr<Buffer> buffer;
		uint64_t                bytes = 0;
		uint64_t                tick  = 0;
		uint64_t                frame = 0;
		std::string             tag;
		std::vector<uint8_t>    guest;
	};
	std::vector<WatchDump>   m_watch_dumps;
	// (iconos-xbox, padIcons.h) The game's button icon textures: shown 0 the game's own, 1 the Xbox drawing, >= 2 keys.
	struct PadIconImage {
		ImageId  id;
		uint64_t hash    = 0;
		uint64_t address = 0;
		int      shown   = 0;
	};
	std::unordered_map<uint32_t, PadIconImage> m_pad_icons;
	int                                        m_pad_want = -1; // (iconos-xbox) last WantSet() seen
	struct PadIconDump {
		ImageId                 id;
		uint64_t                hash  = 0;
		std::unique_ptr<Buffer> buffer;
		uint64_t                bytes = 0;
		uint64_t                tick  = 0;
	};
	std::vector<PadIconDump> m_pad_icon_dumps;
	void                     PadIconsAfterUpload(ImageId id);      // caller holds m_lock
	void                     PadIconsSyncAll();                    // caller holds m_lock
	void                     PadIconsOnBind(ImageId id);           // caller holds m_lock
	bool                     PadIconsWrite(ImageId id, int set); // caller holds m_lock; set as PadIcons::WantSet
	void                     PadIconsPollDumps();                  // caller holds m_lock
	struct WatchPatches {
		std::unique_ptr<Buffer> buffer;
		uint64_t                bytes = 0;
		uint64_t                tick  = 0;
		uint64_t                frame = 0;
		uint32_t                patch_bytes = 0;
		uint32_t                count       = 0;
		std::string             label;
	};
	std::vector<WatchPatches> m_watch_patches;
	uint64_t                 m_dump_checked_frame = UINT64_MAX;
	uint64_t                 m_dump_frame         = UINT64_MAX;
	uint64_t                 m_dump_tick          = 0;
	bool                     m_dump_done          = false;
	bool                     m_dump_wait_bindless = false;
	std::vector<ImageId>     m_dump_ids;
	std::vector<TextureDump> m_dumps;
	PageManager&                                      m_page_manager;
	BlitHelper                                        m_blit_helper;
	TileManager                                       m_tiler;
	BufferCache&                                      m_buffer_cache;
	Common::SlotVector<Image>                         m_slot_images;
	// wolv-weave-b (d): only with KYTY_WEAVE (the constructor). WeaveNoteRegistration: the image's change logged, with
	// the registered images over its bytes stamped (the image still in the page table).
	std::unique_ptr<WeaveEpochs::ImageRegistrations> m_weave_regs;
	void                                             WeaveNoteRegistration(const Image& image, bool insert);
	[[nodiscard]] const Image*                       WeaveLiveImage(ImageId id, uint64_t serial) const;
	ImagePageTable                                    m_image_page_table;
	std::map<std::pair<vk::Format, Prospero::ImageType>, ImageId> m_null_images;
	Common::LeastRecentlyUsedCache<ImageId, uint64_t> m_lru_cache;
	std::unordered_set<ImageId>                       m_download_images;
	// [tex-offload]: by first dropped page.
	std::map<uint64_t, OffloadDropped>                m_offload_dropped;
	std::map<uint64_t, OffloadRestore>                m_offload_restoring;
	std::deque<OffloadCheck>                          m_offload_checks; // FIFO, as the worker answers
	std::vector<ImageId>                              m_offload_candidates;
	std::shared_ptr<Buffer>                           m_offload_ring; // 64 MB, host-visible, made once
	uint64_t                                          m_offload_ring_head = 0, m_offload_ring_tail = 0;
	uint64_t                                          m_offload_token     = 0;
	uint64_t                                          m_offload_scan_frame = 0;
	std::unordered_set<ImageId>                       m_bindless_evictable;
	std::map<uint64_t, MetaDataInfo>                  m_surface_metas;
	std::atomic<size_t>                               m_meta_count {0};
	std::atomic<uint64_t>                             m_meta_generation {0};
	void NoteMetaSetChanged() noexcept {
		m_meta_count.store(m_surface_metas.size(), std::memory_order_release);
		m_meta_generation.fetch_add(1, std::memory_order_acq_rel);
	}
	uint64_t                                          m_total_used_memory  = 0;
	uint64_t                                          m_trigger_gc_memory  = 0;
	uint64_t                                          m_pressure_gc_memory = 1536ull * 1024 * 1024;
	// The thresholds as configured; the ones above come down from them while memory is short
	// (GraphicContext::MemoryShortfall: device use past 90 % of the video memory target).
	uint64_t                                          m_base_trigger_gc_memory  = 0;
	uint64_t                                          m_base_pressure_gc_memory = 0;
	uint64_t                                          m_base_critical_gc_memory = 0;
	// What the collector last wrote into the thresholds: values that differ were set anew
	// (the constructor's caps, a test's configuration) and become the base.
	uint64_t                                          m_applied_trigger_gc_memory  = UINT64_MAX;
	uint64_t                                          m_applied_pressure_gc_memory = UINT64_MAX;
	uint64_t                                          m_applied_critical_gc_memory = UINT64_MAX;
	// Engine method: images the guest dropped from its texture heaps (no key refers to them any
	// more), freed once no draw has used them for a few frames, whatever the memory pressure.
	uint64_t                                          m_pinned_bytes = 0;
	uint64_t                                          m_evictable_bytes = 0; // v392: pinned and in m_bindless_evictable
	bool                                              m_pressure_counts_evictable = false; // v392
	uint64_t                                          m_pinned_frame = UINT64_MAX;
	std::vector<ImageId>                              m_guest_dropped;
	uint64_t                                          m_guest_dropped_freed       = 0;
	uint64_t                                          m_guest_dropped_freed_bytes = 0;
	uint64_t         m_critical_gc_memory     = 3ull * 1024 * 1024 * 1024;
	uint64_t         m_gc_tick                = 0;
	// Evictions are budgeted per frame, not per collector run: see RunGarbageCollector.
	uint64_t         m_gc_budget_frame        = 0;
	uint64_t         m_gc_freed_bytes_frame   = 0;
	// v388: the trim (device memory past KYTY_VRAM_TRIM_PERCENT, below the shared 90 % shortfall)
	// frees only images it can drop without a write-back, and backs off for 2 s after a pass that
	// freed nothing (the 70 % test spun tens of thousands of passes writing GPU images back).
	bool                                  m_trim_only = false;
	uint64_t                              m_trim_freed_bytes_run = 0;
	std::chrono::steady_clock::time_point m_trim_backoff_until {};
	// v1a4165: hysteresis and rate of the trim (KYTY_VRAM_HYST).
	bool                                  m_trim_active       = false;
	uint32_t                              m_trim_log_count    = 0;
	uint64_t                              m_trim_freed_second = 0;
	uint64_t                              m_trim_freed_total  = 0;
	std::chrono::steady_clock::time_point m_trim_second_start {};
	size_t           m_gc_freed_images_frame  = 0;
	uint64_t         m_gc_written_back_bytes_frame = 0;
	// Two-phase eviction of GPU-written images: the write-back is deferred until the GPU is done,
	// and the image stays registered until it has landed. Freeing it at once let a draw in between
	// recreate it from the old guest bytes, without what the GPU had drawn into it (the glyph
	// atlases: "half of the text is missing", 2026-10-09). One used again in the meantime stays.
	struct PendingEviction {
		ImageId                            id;
		uint64_t                           address = 0; // the slot may be reused: checked
		uint64_t                           frame   = 0; // frame_accessed_last at eviction
		std::shared_ptr<std::atomic<bool>> landed;
	};
	std::vector<PendingEviction> m_pending_evictions;
	std::unordered_set<ImageId>  m_evicting;
	// The LRU clock: presented frames, advanced by the collector's own ticks as well so a
	// stretch without presents (a loading screen) still ages its entries.
	[[nodiscard]] uint64_t LruClock() const noexcept;
	mutable uint32_t m_image_query_epoch      = 0;
	bool             m_readback_linear_images = false;

	friend struct TextureCacheTestAccess;
	friend class BufferCache;
	friend class RenderExecutor;
};

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_TEXTURECACHE_H_
