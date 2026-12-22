#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_TEXTURECACHE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_TEXTURECACHE_H_

#include "common/abi.h"
#include "local/vram-prop.h" // (vram-prop)
#include "local/vram-vaiven.h" // (vram-vaiven)
#include "local/vram-cache.h" // (vram-cache)
#include "local/ram-duenos.h" // (ram-duenos)
#include <chrono>
#include "common/common.h"
#include "common/lruCache.h"
#include "common/slotVector.h"
#include "graphics/host_gpu/pageManager.h"
#include "graphics/host_gpu/regionManager.h"
#include "graphics/host_gpu/renderer/cache/multiLevelPageTable.h"
#include "graphics/host_gpu/renderer/cache/tickClock.h"
#include "graphics/host_gpu/renderer/image/blitHelper.h"
#include "graphics/host_gpu/renderer/image/image.h"
#include "graphics/host_gpu/renderer/image/tiler.h"
#include "speculation-state.h"

#include <span>
#include <array>
#include <atomic>
#include <map>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <mutex>
#include <vector>

namespace TexturaFinal { // (textura-final, local/textura-final.h)
struct Candidato;
} // namespace TexturaFinal

namespace Libs::Graphics {

struct GraphicContext;
class Buffer;
class BufferCache;
class CommandBuffer;
class CommandScheduler;
class RenderExecutor;
struct TextureCacheTestAccess;

[[nodiscard]] uint64_t KytyGcLiveBudgetValue(const GraphicContext& graphics);

class TextureCache {
public:
	// Every image as a tab-separated row (live "images <path>").
	void WriteReport(const char* path);

	enum class BindingType : uint8_t { Texture, Storage, RenderTarget, DepthTarget, VideoOut };

	struct ImageDesc {
		ImageInfo     info;
		ImageViewInfo view_info;
		BindingType   type = BindingType::Texture;
	};

	TextureCache(GraphicContext& graphics, CommandScheduler& scheduler, PageManager& page_manager,
	             BufferCache& buffer_cache);
	~TextureCache();
	KYTY_CLASS_NO_COPY(TextureCache);

	// `may_fail` (a sampled texture's lookup): no image when the GPU cannot make one (its memory full, or more layers or
	// bytes than the format allows), an invalid id, and none tried again for that memory for a while.
	[[nodiscard]] ImageId       FindImage(ImageDesc& desc, bool exact_format = false, bool may_fail = false);
	// (t_read_only; mode 4: a view of an image ResolveOverlap picks gets its base level and layer as FindImage sets them.)
	[[nodiscard]] ImageId FindImageReadOnly(ImageDesc& desc, bool exact_format);
	// (Mode 4, a worker's capture of a new draw state: t_read_only with t_read_only_targets) A colour or depth target's image
	// as FindImage's first lookups find it (the exact registered, current image of the same backing), only one already used
	// as that kind of target; a colour target with no image on its pages (t_virtual_hit) or one whose in-order FindImage
	// reuses an existing image (t_adopt_picks), as below; anything else fails (ReadOnlyFail). Nothing is made, bound or
	// acquired.
	[[nodiscard]] ImageId FindTargetReadOnly(ImageDesc& desc, bool exact_format);
	// ... and the attachment view such an image already has for `desc`'s view (no new view), its serial and sample count
	// checked; false (ReadOnlyFail) else. The acquisition (upload, metadata, the GPU write) stays the commit's.
	struct TargetView {
		vk::ImageView view   = nullptr;
		uint64_t      serial = 0;
	};
	[[nodiscard]] bool FindTargetViewReadOnly(ImageId id, const ImageDesc& desc, TargetView& out);
	// (Mode 4, at a commit, the GPU thread) A colour target a worker's capture found no image for, made and acquired as the
	// in-order draw makes it (FindImage, then FindRenderTarget, whose PrepareDccClear applies a DCC target's pending clear),
	// only where that FindImage makes a fresh image with no other image on its pages, or finds the one image of its exact
	// backing alone there (made since by the GPU thread's own work), and no image's memory is reclaimed meanwhile; else
	// null, and nothing done but what FindImage did. `desc` as FindImage leaves it; `view` FindRenderTarget's; `serial` the
	// image's.
	[[nodiscard]] ImageId AcquireVirtualTargetAtCommit(ImageDesc& desc, vk::ImageView& view, uint64_t& serial);
	// spec_commit_targets: a speculation's target acquired at its commit, as FindRenderTarget / FindDepthTarget do
	// (the color DCC clear over the view's layers when `clear`); false: not that image any more, or not safe after.
	[[nodiscard]] bool AcquireTargetAtCommit(ImageId id, uint64_t serial, uint32_t base_level, uint32_t level_count,
	                                         uint32_t base_layer, uint32_t layer_count, bool clear);
	// A speculation's image GPU work wrote through a buffer since its translation found it, refreshed at its commit's
	// Before as the normal path's binding refreshes it (RefreshImage); false: not that image any more (its slot's, serial,
	// registered), or still buffer-modified after.
	[[nodiscard]] bool RefreshAtCommit(Image& image, uint64_t serial);
	// An image of exactly this guest texture is registered (what FindImage takes first; no lookup side effects).
	[[nodiscard]] bool          HoldsImage(const ImageInfo& info);
	// The layers of a one-level array a sampled view reads, `info` (slices one after another: descriptors.cpp
	// HoldLayerRange), held by an image of other layers too: `info` becomes that image's and `first` the view's first
	// layer in it. See the definition.
	void                        HoldLayers(ImageInfo& info, uint32_t& first);
	// Addresses that gained their first registered image, in registration
	// order: a caller that proved "no image starts here" at StartEpoch() E only
	// needs the addresses logged after E.
	[[nodiscard]] uint64_t StartEpoch() const { return m_start_epoch.load(std::memory_order_acquire); }
	[[nodiscard]] bool     HasImageStartingAt(uint64_t address);
	// Appends the (epoch, address) entries logged after `epoch`; false when the
	// log no longer reaches back that far.
	[[nodiscard]] bool NewImageStartsSince(uint64_t epoch, std::vector<std::pair<uint64_t, uint64_t>>& out);
	// The image (of `serial`) still registered, and no image registered or unregistered over its pages since `epoch`
	// (a speculation's work used it: speculation.cpp).
	[[nodiscard]] bool StillResolved(const Image& image, uint64_t serial, uint64_t epoch) const;
	// spec_exact_image_stop (GPU thread): as StillResolved, the pages' stamps refined by the registration log's exact ranges:
	// no image registered or unregistered over the image's bytes since `epoch` (false when the log does not reach back).
	[[nodiscard]] bool StillResolvedExact(const Image& image, uint64_t serial, uint64_t epoch) const;
	// (GPU thread, as StillResolvedExact) Whether the registration log reaches back to `epoch`: StillResolvedExact's own
	// test, which refuses an image whose pages moved when it does not.
	[[nodiscard]] bool RegistrationLogReaches(uint64_t epoch) const {
		return m_registration_log.empty() || m_registration_log.front().epoch <= epoch + 1;
	}
	// Changed's stamps (mode 4, GPU thread): every registration and unregistration after `epoch` was stamped into the images
	// over its bytes (one run of stamps made under mode 4, none made in another mode since), and the log reaches back to
	// `epoch` (so StillResolvedExact would not refuse for the reach alone). Then StillResolvedStamped answers as
	// StillResolvedExact.
	[[nodiscard]] bool OverlapStampsCover(uint64_t epoch) const {
		// (The latest stamp first, then the run's start StampOverlaps stored before it.)
		const auto now = m_resolution_epoch.load(std::memory_order_acquire);
		if (m_overlap_last.load(std::memory_order_acquire) != now) return false;
		const auto from = m_overlap_from.load(std::memory_order_acquire);
		return from != UINT64_MAX && from <= epoch + 1 && RegistrationLogReaches(epoch);
	}
	// StillResolvedExact's answer, with OverlapStampsCover(epoch): an entry after `epoch` overlapped the image's bytes
	// exactly when its overlap epoch is past `epoch`.
	[[nodiscard]] static bool StillResolvedStamped(const Image& image, uint64_t serial, uint64_t epoch) {
		return image.serial == serial && image.registered && image.overlap_epoch.load(std::memory_order_acquire) <= epoch;
	}
	[[nodiscard]] uint64_t ResolutionEpoch() const {
		return m_resolution_epoch.load(std::memory_order_acquire);
	}
	// (Mode 4, a worker's refused capture kept: RenderExecutor::TableWorkerEntry) Moves with any image's registration or
	// unregistration, new view, or first use as a colour or depth target (g_target_lookup_epoch). A sum of two counters that
	// only rise.
	[[nodiscard]] uint64_t CaptureRefusalEpoch() const {
		return m_resolution_epoch.load(std::memory_order_acquire) + g_target_lookup_epoch.load(std::memory_order_acquire);
	}
	// Moves whenever an image's slot is erased (EraseRetired, the only place): an id allocated when it was E is still
	// allocated while it is E.
	[[nodiscard]] uint64_t EraseEpoch() const { return m_erase_epoch.load(std::memory_order_acquire); }
	// spec_worker_sets (mode 4): a speculation's image set built on its own thread resolves read only
	// (ReadOnlyScope): FindImage finds an exact, registered image or fails; FindTexture an existing view of a current
	// image the normal path already acquired for sampling, or fails. Nothing is made, merged, freed, refreshed or
	// drained; the first failure's reason is kept (ReadOnlyFailed) and the caller refuses the set.
	static inline thread_local bool        t_read_only        = false;
	static inline thread_local const char* t_read_only_failed = nullptr;
	// spec_worker_images: a sampled texture not made or not ready may be left to the commit (a hit, no refusal).
	static inline thread_local bool t_pending_images_ok = false;
	static inline thread_local bool t_pending_hit       = false;
	// (Mode 4, a worker's capture: RenderExecutor::WorkerCaptureTargets sets them) FindImage under t_read_only takes the
	// target lookup (FindTargetReadOnly) for a target's desc. A colour target with no image on any of its pages and no
	// metadata, or DCC metadata, is a hit (t_virtual_hit, no refusal): the commit makes it (AcquireVirtualTargetAtCommit).
	// A colour target with no image of its exact backing whose in-order FindImage would REUSE an existing image
	// (ResolveOverlap's pick: the target a view of a bigger image at its base, or inside one at a level / layer) takes that
	// image, read only (ResolveOverlapReadOnly: any branch that would free, make, merge or copy refuses), refused when
	// FindImage would free a guest alias of it (GuestAliasedAt); each such pick is noted (its address, image, serial,
	// exact_format and the view's level and layer the mirror set) in t_adopt_picks, kept with the captured state, and its
	// entry's commit check proves it again on the GPU thread (AdoptedTargetCurrent).
	static inline thread_local bool t_read_only_targets  = false;
	static inline thread_local bool t_virtual_targets_ok = false;
	static inline thread_local bool t_virtual_hit        = false;
	struct AdoptPick {
		uint64_t address      = 0;
		ImageId  id           {};
		uint64_t serial       = 0;
		bool     exact_format = false;
		int32_t  view_level = -1, view_layer = -1; // (the mirror's view: -1 where it left desc.view_info as it was)
	};
	static inline thread_local bool        t_adopt_targets_ok = false;
	static thread_local std::vector<AdoptPick> t_adopt_picks; // (defined after the class)
	// (The GPU thread, an entry's commit check:) the pick still what the in-order FindImage of `requested` would reuse: the
	// image alive and unchanged (serial), and the same pick with the same view by the same mirror now (staleness judged by
	// the frame counter then, as the in-order FindImage at that draw), no guest alias.
	[[nodiscard]] bool AdoptedTargetCurrent(const ImageInfo& requested, const AdoptPick& pick);
	// (Mode 4) The memory of the no-image targets this thread's captures took in its translation (a speculation's id), from
	// each capture on: in order the image is there from that draw on (made, then GPU-written by it), so the translation's
	// later questions over that memory get the in-order answers (SpecVirtualOverlap): a read-only image lookup refused
	// (FindImageReadOnly, FindTargetReadOnly), an image GPU-written and tracked there (HasGpuWrittenImageOverlap,
	// HasTrackedDataOverlap, IsRegionImageBacked), a range lookup refusing the packet (FindImageFromRange), the region
	// GPU-modified (IsRegionGpuModified).
	struct VirtualRanges {
		uint64_t                                   spec_id = 0;
		std::vector<std::pair<uint64_t, uint64_t>> ranges; // [begin, end)
		void Hold(uint64_t id) {
			if (id == spec_id) return;
			ranges.clear();
			spec_id = id;
		}
		[[nodiscard]] bool Overlaps(uint64_t address, uint64_t size) const {
			for (const auto& r: ranges)
				if (r.first < address + size && address < r.second) return true;
			return false;
		}
		void Note(uint64_t address, uint64_t size) { ranges.emplace_back(address, address + size); }
	};
	static thread_local VirtualRanges t_virtual_ranges; // (defined after the class: its initializers need it complete)
	// The calling speculation's no-image target memory over the range (a speculation's thread only: the GPU thread captures
	// none; the global first).
	[[nodiscard]] static bool SpecVirtualOverlap(uint64_t address, uint64_t size);
	// The calling speculation's targets its own draws leave to their commits' acquisition (Spec::State::pending_targets,
	// any segment of the translation: one not GPU-owned or CPU / buffer dirty when drawn, a layered depth target's draw,
	// which the in-order FindRenderTarget / FindDepthTarget marks GPU-modified at the draw): whether one is over the range;
	// false without one or a speculation. Pushed at the draw's emit, after its own lookups' reads, as in order the draw's
	// target acquisition follows its programs' and bindings' reads. Not any image: a target the draw emits as it is
	// (SafeToDownload: GPU-modified, CPU-clean) and a storage image a worker binds (GPU-owned) are GPU-modified already, as
	// IsRegionGpuModified asks (a CPU write or unmap after that stops the segment at its commit).
	[[nodiscard]] static bool SpecTargetOver(uint64_t address, uint64_t size);
	struct ReadOnlyScope {
		ReadOnlyScope() { t_read_only = true; t_read_only_failed = nullptr; }
		~ReadOnlyScope() { t_read_only = false; }
		KYTY_CLASS_NO_COPY(ReadOnlyScope);
	};
	static void ReadOnlyFail(const char* why) noexcept { if (t_read_only_failed == nullptr) t_read_only_failed = why; }
	[[nodiscard]] static const char* ReadOnlyFailed() noexcept { return t_read_only_failed; }
	// (Mode 4, a worker's set: FindImageReadOnly / FindTextureReadOnly) Why FindTexture with a storage view of `image` would
	// change something (null: nothing but the GPU write, which the set's commit notes): MarkGpuModified (not GPU-owned yet),
	// RefreshImage (a CPU, GPU-buffer or stencil-plane write pending; its pages not tracked whole, TrackImage),
	// PrepareDccClear (metadata), TrackImageDownload (linear), AcquireImages (its first storage use moves its validity).
	// Reads only.
	[[nodiscard]] static const char* StorageChanges(const Image& image);
	// (Mode 4, a set's validation outside role 0's own: a worker's) A view of an image ResolveOverlap picked (not the
	// request's own backing, which IsSampledImageCurrent proves) still the image FindImage would pick: registered, current,
	// GPU-owned, holding the request's resources, and no image registered or unregistered over the request's pages since
	// `epoch` (the candidates FindImage resolves over unchanged: its pick is theirs alone).
	[[nodiscard]] bool IsOverlapImageCurrent(ImageId id, const ImageDesc& desc, uint64_t epoch);
	// The normal path's tests: the global first. Both flags are set only on a speculation's thread, which runs only
	// while the mode is not 0 (started after it is set, joined before it is cleared), so mode 0 reads no thread-local
	// here, as the base.
	[[nodiscard]] static bool ReadOnly() noexcept { return Spec::On() && t_read_only; }
	static void               ClearPendingHit() noexcept {
		if (Spec::On()) t_pending_hit = false;
	}
	// Only reuses discovery. FindTexture still refreshes contents and selects the current view.
	[[nodiscard]] bool TryReuseSampledImage(ImageId id, const ImageDesc& desc, uint64_t& epoch);
	// TryReuseSampledImage without the resolution-epoch proof, for caches that must
	// survive image registrations elsewhere (native XPR records): the owner is
	// still registered, not being rebound, and has the same backing and resources.
	// Also for a storage binding (an image a record's programs only write); a sampled image may have
	// DCC metadata (whose pending fast clears FindTexture applies: the caller checks IsMetaCleared), and with
	// `storage_dcc` one written as storage too.
	[[nodiscard]] bool IsSampledImageCurrent(ImageId id, const ImageDesc& desc, bool storage_dcc = false);
	// The view's levels and layers lie in the image `desc` describes. FindImage moves a view into a larger image it found
	// (its first level and layer in that image), so a description it was given is not a request of its own any more.
	[[nodiscard]] static bool ViewFitsImage(const ImageDesc& desc);
	// A depth image sampled through a view of its memory (FindImage takes it through ResolveDepthOverlap, a 32-bit
	// float view of a D32S8 image having no format of the same class, or through its stencil plane's association): the
	// lookup finds it again while no image was registered or unregistered over the view's pages since `epoch` (the same
	// owners, whose descriptions do not change), and its use needs nothing of FindTexture but the LRU while no CPU,
	// GPU-buffer or stencil-plane write is pending.
	[[nodiscard]] bool IsSampledDepthCurrent(ImageId id, const ImageDesc& desc, uint64_t epoch);
	// Whether a render target lookup of `requested` (FindImage, any format) still finds `id`: nothing
	// registered over its first page since `epoch`, or no newer image with the requested backing there
	// (it would take precedence). `epoch` moves to the current one when it holds.
	[[nodiscard]] bool IsTargetCurrent(ImageId id, const ImageInfo& requested, uint64_t& epoch);
	void                        UpdateImage(ImageId id);
	[[nodiscard]] ImageId       FindImageFromRange(uint64_t address, uint64_t size,
	                                               bool ensure_valid = true);
	// The image starting at `address` with a `width`x`height` backing (of `format`, unless undefined), the one used
	// last if several are; `count`: how many images start there (frame generation's interface canvas, frame-gen.cpp).
	[[nodiscard]] ImageId FindImageAt(uint64_t address, uint32_t width, uint32_t height,
	                                  vk::Format format = vk::Format::eUndefined, uint32_t* count = nullptr);
	[[nodiscard]] vk::ImageView FindTexture(ImageId id, const ImageDesc& desc);
	[[nodiscard]] vk::ImageView FindTextureReadOnly(ImageId id, const ImageDesc& desc); // (t_read_only)
	// 0 when FindTexture of `desc` on `image` leaves the metadata state as it is: on an image without metadata a view
	// without DCC (PrepareDccClear changes nothing); else a colour, non-volume image with no depth association, whose
	// metadata is the view's (no adoption: PrepareDccClear's validity and serial move, MoveMeta), a DCC one's entry
	// already there and classified DCC (no insert, no PendingDcc promotion), and no clear pending over the view's layers
	// (no ClearImage). Else why not: 1 depth / volume / associated, 2 another metadata, 3 no DCC entry, 4 a clear
	// pending. Caller holds m_lock.
	[[nodiscard]] int MetadataBindNoopLocked(const Image& image, const ImageDesc& desc) const;
	// ... taking the lock (the commit's TableCompletePendingImages, the GPU thread).
	[[nodiscard]] bool MetadataBindNoop(ImageId id, const ImageDesc& desc);
	// A speculation's commit, before a pending slot's completion (read only): whether `written` holds a part of one of the
	// images over [address, address + size) (the in-order FindImage's candidates, FindImagesInRegion(.., false)): its
	// data, its metadata range (HasMetadata) or its stencil plane (HasStencil).
	[[nodiscard]] bool ImagesOverWritten(uint64_t address, uint64_t size, const std::function<bool(uint64_t, uint64_t)>& written);
	// Whether FindTexture with `desc` uploads anything first: guest bytes the CPU wrote, a GPU buffer write over them or
	// over the stencil plane. A sampled view of a texture whose levels below it stay dirty (RefreshTextureLevels) needs
	// its own levels' bytes only. Caller holds no lock (the render thread's images).
	[[nodiscard]] static bool RefreshPending(const Image& image, const ImageDesc& desc) {
		if (image.IsBufferModified() || image.IsStencilModified() || image.IsMaybeCpuDirty()) return true;
		return image.IsDefinitelyCpuDirty() && DirtyForView(image, desc);
	}
	[[nodiscard]] vk::ImageView FindRenderTarget(ImageId id, const ImageDesc& desc);
	[[nodiscard]] vk::ImageView FindDepthTarget(ImageId id, const ImageDesc& desc);
	// spec_depth_layers2: a layered depth target's draw acquired at a speculation's commit as the normal path does at the
	// draw (FindDepthTarget: the layers' upload, the metadata, the HTile entry), then its HTile clear state as the normal
	// path reads it next (IsMetaCleared with the fill, after the acquisition). False when the image is not the one the
	// worker left (serial, registration, a depth link, a rebind, stencil), or the draw's layers are not CPU-clean after the
	// acquisition: the segment stops, and what was done is the normal path's own first step for this draw (its re-run
	// finds nothing to do).
	struct DepthDrawState {
		vk::ImageView view;                 // (FindDepthTarget's, as the normal path's draw gets it)
		bool          meta_cleared = false;
		uint32_t      fill         = 0;
		bool          fill_known   = false;
	};
	[[nodiscard]] bool AcquireDepthDrawAtCommit(ImageId id, uint64_t serial, const ImageDesc& desc, DepthDrawState* out);
	// KYTY_SPEC_TEXCACHE_SHARED: for mode 4 (`four`), m_lock's shared mode on with the switch on in mode 4 (the GPU
	// thread holding no lock, after the performance switches, before the speculation threads; once on, never off), and
	// the lab's line when it turns on.
	void ApplySharedMode(bool four);
	// spec_pool_layers (the GPU thread, a commit's checks; read only, under a shared hold of m_lock): Clean when a depth
	// target binding of layers [first, last) would upload nothing now (RefreshDepthLayers' preconditions for a scoped
	// refresh hold and none of those layers' bytes is CPU-dirty) and a later refresh of the other layers is itself the
	// partial one (UploadDepthPartial's kind tests: RefusedKind); Busy: m_lock held by another thread, so its try (the
	// shared one in the shared mode, the exclusive one otherwise) refused (nothing read; a try never waits). `path`: the
	// hold it read under (this thread's own, a shared take by try_lock_shared, or the exclusive flag taken by try_lock).
	enum class DepthLayers : uint8_t { Clean, Dirty, RefusedKind, Busy };
	enum class ReadPath : uint8_t { Held, Shared, Tried };
	[[nodiscard]] DepthLayers DepthLayersClean(const Image& image, uint32_t first, uint32_t last, ReadPath* path = nullptr);
	[[nodiscard]] Image&        GetImage(ImageId id) {
		auto& image = m_slot_images[id];
		TouchImage(image);
		return image;
	}
	// The image, or null when `id` names no live image (an erased one a record kept): not touched.
	[[nodiscard]] Image*        TryGetImage(ImageId id) noexcept { return m_slot_images.try_get(id); }
	// The id `image` is live under now ({} once erased): TryGetImage of it later gives `image` until it is erased. (Its
	// slot from serial_slot, which an erase leaves and a reuse of the slot sets to the same index.)
	[[nodiscard]] ImageId       LiveImageId(const Image& image) const noexcept {
		return m_slot_images.live_id(image.serial_slot, &image);
	}
	void MarkGpuWritten(ImageId id);
	// A speculative translation's use of the image, when it is committed (`serial`: the image it used).
	void TouchSpeculated(Image& image, uint64_t serial);
	// A committed segment's images (each with its serial at the touch) under one lock, repeats in a row once.
	void TouchSpeculated(std::span<const std::pair<Image*, uint64_t>> images);

	[[nodiscard]] bool ClearImageFromBuffer(CommandBuffer& command, uint64_t address, uint64_t size,
	                                        uint32_t packed_clear);
	void               InvalidateMemory(uint64_t address, uint64_t size);
	// `fill`: the GPU wrote the range with that one 32-bit value (a compute fill): the images over it note it
	// (Image::MarkBufferFilled).
	void               InvalidateMemoryFromGPU(uint64_t address, uint64_t size, const char* source = "",
	                                           const uint32_t* fill = nullptr);
	[[nodiscard]] bool HasTrackedDataOverlap(uint64_t address, uint64_t size);
	// S299 (KYTY_SELF_SERVE): HasTrackedDataOverlap for a thread that must not wait: false (`overlap` untouched) while
	// the lock is held, else true with the answer in `overlap`.
	[[nodiscard]] bool TryTrackedDataOverlap(uint64_t address, uint64_t size, bool* overlap);
	// An image over the range holds data the GPU wrote to it (a download of the range must come
	// from the image, not from the buffer).
	[[nodiscard]] bool HasGpuWrittenImageOverlap(uint64_t address, uint64_t size);
	// A speculation's (Spec::Current): whether one of those images is one its own work uses (its commit cannot then
	// synchronize a texel buffer over it before that work: KYTY_SPECULATE_TEXEL_SYNC). True without a speculation.
	[[nodiscard]] bool SpeculationUsesGpuWrittenImage(uint64_t address, uint64_t size);
	enum class ReadOnlyBufferOverlap { None, CpuSampled, Unsafe };
	[[nodiscard]] ReadOnlyBufferOverlap ClassifyReadOnlyBufferOverlap(uint64_t address, uint64_t size);
	[[nodiscard]] bool IsRegionGpuModified(uint64_t address, uint64_t size);
	// Any image over the range's bytes, registered, GPU-modified or not, or a no-image target the calling speculation's
	// capture leaves to its commit (spec_nofault_journal: Memory::TryReadGuestNoFault; Memory::SrtVerifyEligible), from one
	// look under the image lock.
	[[nodiscard]] bool IsRegionImageBacked(uint64_t address, uint64_t size);

	[[nodiscard]] bool IsMeta(uint64_t address);
	// Bumped on every insertion, erasure or type change of a surface-metadata
	// record, so a cached negative IsMeta/ClearMeta answer for an address stays
	// valid while this value is unchanged.
	[[nodiscard]] uint64_t MetaEpoch() const {
		return m_meta_epoch.load(std::memory_order_acquire);
	}
	// Moves with any image's barrier state or GPU-written state, registration, metadata or CPU-written bytes: images
	// found in place (a table draw's targets and set) stay so while it does not.
	[[nodiscard]] uint64_t ImagesEpoch() const {
		return ImageStateEpoch() + m_resolution_epoch.load(std::memory_order_acquire) +
		       m_meta_epoch.load(std::memory_order_acquire) + Image::CpuDirtyEpoch();
	}
	// A use of the metadata at `address` by the image in serial slot `slot` (a table set's texture, a draw state's
	// target, whose view names it): a change there moves the slot's image serial too (MoveMeta; ImageSerials).
	void               NoteMetaUse(uint64_t address, uint32_t slot);
	// (`dcc_ok` false: the caller knows the surface is not DCC, e.g. a depth target's HTile; a speculation's DCC
	// predictions, KYTY_SPEC_PREDICT_DCC, do not answer for it.)
	[[nodiscard]] bool IsMetaCleared(uint64_t address, uint32_t slice,
	                                 uint32_t* fill_value = nullptr, bool* fill_known = nullptr, bool dcc_ok = true);
	[[nodiscard]] bool ClearMeta(uint64_t address);
	// Record deferred DCC state while the original guest dispatch writes the metadata.
	// True when the fill leaves the surface's DCC cleared (a recognized clear code over a DCC entry).
	bool               TrackDccFill(uint64_t address, uint64_t size, uint32_t fill_value);
	[[nodiscard]] bool ClearMeta(uint64_t address, uint32_t fill_value);
	[[nodiscard]] bool TouchMeta(uint64_t address, uint32_t slice, bool is_clear);

	void MapMemory(uint64_t address, uint64_t size);
	void UnmapMemory(uint64_t address, uint64_t size);
	// upload_at_copy (GPU thread, takes m_lock): the guest has just copied a streamed level's bytes into
	// [vaddr, vaddr + size) (the streamer's apply, eboot+0x901459): each streamed image there (a level-refresh candidate,
	// partially dirty) has the held levels those bytes touch watched again and their dirty bytes uploaded now, as
	// RefreshTextureLevels does at its first view of them, so that view finds them current.
	void UploadLevelAhead(uint64_t vaddr, uint64_t size);
	void ProcessDownloadImages();
	// (menu-22) The images of the output and 3D sizes the menu left while playing, freed once the game does not use them.
	void RetireOldSizes(uint64_t tick);
	struct {
		std::array<uint64_t, 4> sizes {}; // output height << 32 | render height, the last changes'
		uint32_t                count = 0, seq = 0, passes = 0;
		uint64_t                tick = 0, frame = 0;
	} m_old_sizes;
	void RunGarbageCollector();
	// (vram-prop) Mundo-retiro y linea [vram-prop] (KYTY_VRAM_PROPORCIONAL; local/vram-prop.h).
	void VramPropPass(uint64_t tick, uint64_t above);
	void VramTotalLine(uint64_t above); // (vram-total) linea [vram-total] (KYTY_VRAM_TOTAL_MIB; local/vram-total.h)
	void VramCacheLine(uint64_t tick);  // (vram-cache) linea [vram-cache] cada 10 s (local/vram-cache.h)
	void ScanFarBlocks(uint64_t tick, uint64_t use_below); // (vram-total) lejanas por bloque de VMA
	void CompactTexturePool(uint64_t tick); // (vram-total) vacia bloques medio vacios del pool de texturas comprimidas
	void TexPoolAutoPass(uint64_t tick, uint64_t above); // (texpool-auto) el pool de streaming del juego en marcha
	// KYTY_TEXTURE_OFFLOAD(_PROBE) (texture-offload.h): the guest bytes of clean sampled textures probed for touches, or
	// dropped from RAM after a download checked to give them back exactly (RunGarbageCollector).
	void OffloadScan(uint64_t tick);
	// KYTY_FILE_OFFLOAD (file-offload.h): APR-read pages still equal to their files probed, or
	// dropped (OffloadScan).
	void OffloadFiles();
	// Render thread: the dropped bytes over [vaddr, vaddr + size) downloaded back from their images (texture-offload.h;
	// `touch`: TextureOffload::Touch; `async`: written back by the offload worker when the GPU is done, touches waiting
	// till then). Takes m_lock unless the caller holds it.
	void RestoreOffloaded(uint64_t vaddr, uint64_t size, uint8_t touch, bool async = false);
	struct OffloadCheck;
	struct OffloadRestore;
	std::vector<std::unique_ptr<OffloadRestore>> m_offload_restores;   // asynchronous restores (until done)
	bool                                         m_offload_unsubmitted = false; // one is not submitted yet
	std::unordered_set<uint64_t>                 m_offload_differ_kinds; // image kinds a check found to differ
	std::unordered_map<uint64_t, uint64_t>      m_offload_clean;    // image serial -> the first scan it was clean at
	std::unordered_map<uint64_t, bool>          m_offload_exact;    // image serial -> its download gave its guest bytes
	std::unordered_set<uint64_t>                m_offload_checking; // image serials a check downloads
	std::vector<std::unique_ptr<OffloadCheck>> m_offload_checks;
	// RunGarbageCollector's line on the PC's memory, when it moved.
	void LogPcMemory(uint64_t tick);
	// The images no draw or dispatch used for a while go (RunGarbageCollector, once a flip).
	void RetireStaleImages(uint64_t tick);
	// The latest tick of a GPU-written image's download that will write guest memory overlapping
	// the range once the GPU completes it (on the priority thread); 0 when none is pending.
	[[nodiscard]] uint64_t PendingDownloadTick(uint64_t address, uint64_t size);
	// Whether a pending image download holds a page of the range (TryDownloadImage).
	[[nodiscard]] bool HasPendingDownload(uint64_t address, uint64_t size);
	// Once per guest flip (the unit of NumFramesBeforeRemoval).
	void AdvanceFrame() noexcept { m_frame.fetch_add(1, std::memory_order_relaxed); }
	[[nodiscard]] uint64_t CurrentFrame() const noexcept { return m_frame.load(std::memory_order_relaxed); }
	// The collector's runs (one a flip): the LRU's clock. The GPU thread's.
	[[nodiscard]] uint64_t GcTick() const noexcept { return m_gc_tick; }
	// (textura-final, local/textura-final.h; el hilo de la GPU) El candidato pasa a final si UNA sola imagen lo tiene encima,
	// de muestreo, limpia y vigilada ahi, sin copia en el anillo; si no, `motivo` (`reintentar`: aun sucia, se mira luego).
	bool TexturaFinalMarcar(const TexturaFinal::Candidato& candidato, uint64_t tick, const char** motivo, bool* reintentar);
	// Las imagenes con rangos finales (id empaquetado, serial) cuentan como usadas ahora: el recolector no las retira (la
	// RAM ya no tiene sus bytes).
	void TexturaFinalTocar(const std::vector<std::pair<uint64_t, uint64_t>>& imagenes);

private:
	enum class TransferDirection { Upload, Download };
	struct TextureTransferPlan;
	struct DownloadPlan;
	// (The texture offload's checks and restores: detiled in video memory, then one linear copy to `host`; the
	// scratch buffer returned.)
	std::unique_ptr<Buffer> StageOffloadDownloads(std::vector<std::pair<Image*, DownloadPlan>>& images,
	                                              const std::vector<uint64_t>& offsets, uint64_t total, Buffer& host);

	struct MetaDataInfo {
		// A guest metadata-fill dispatch may initialize DCC before its render target is bound.
		// PendingDcc retains that exact fill until an image binding classifies the address,
		// without exposing an unconfirmed buffer address to the normal metadata heuristics.
		// Keep all surface metadata in one entry so CMask/FMask can be
		// registered beside HTile and DCC without introducing parallel tracking paths.
		enum class Type : uint8_t { PendingDcc, CMask, FMask, HTile, Dcc };

		Type     type       = Type::PendingDcc;
		uint32_t clear_mask = 0;
		uint32_t fill_value = 0xffffffffu;
		uint64_t fill_size  = 0;
		bool     fill_known = false;
		// KYTY_SAMPLE_PENDING_HTILE_CLEAR: the slice whose depth a sample cleared while its clear stays pending for the target
		// bind's stencil (bit 0: one-layer surfaces only), and the clears applied (the line's count).
		uint32_t sample_depth_done = 0;
		uint64_t sample_clears     = 0;
	};

	struct OverlapResult {
		ImageId image;
		int32_t mip   = -1;
		int32_t layer = -1;
	};

	using ImageIds       = InlinePageOwnerList<ImageId, 16>;
	using ImagePageTable = MultiLevelPageTable<ImageIds, 20, 40, 10>;
	// Resolution epoch of the last (un)registration per image page.
	using ImageEpochTable = MultiLevelPageTable<uint64_t, 20, 40, 10>;

	[[nodiscard]] ImageId     InsertImage(const ImageInfo& info, bool may_fail = false);
	// Room for an image that must exist, which the GPU could not make (InsertImage): the images freed. Caller holds m_lock.
	size_t                    ReclaimImageMemory(uint64_t bytes, bool all);
	// Images the GPU could not make (InsertImage's `may_fail`): their memory is not asked for again for FailedRetryTicks
	// collector runs, and meanwhile the collector takes images unused for a shorter time (RunGarbageCollector).
	struct FailedImage {
		uint64_t address = 0, size = 0, tick = 0;
	};
	std::vector<FailedImage>  m_failed_images;
	uint64_t                  m_failed_tick = 0; // (+1: 0 is none)
	[[nodiscard]] bool        RecentlyFailed(const ImageInfo& info) const;
	[[nodiscard]] ImageId     GetNullImage(const ImageDesc& desc);
	void                      RegisterImage(ImageId id);
	void                      UnregisterImage(ImageId id);
	// The image serials (ImageSerials) of a registration change: the image's and those of the images over its pages.
	void                      MoveRegistrationSerials(const Image& image);
	// The metadata epoch, and the serials of the registered images whose metadata starts in [begin, end).
	void                      MoveMeta(uint64_t begin, uint64_t end);
	void                      MoveMeta(uint64_t address) { MoveMeta(address, address + 1); }
	// A registered image's metadata address in m_meta_slots (`add` false: out of it).
	void                      NoteMetaSlot(const Image& image, bool add);
	// Every m_meta_slots entry of `slot` out (its image gone: NoteMetaUse's entries too).
	void                      ForgetMetaSlot(uint32_t slot);
	void                      DeleteImage(ImageId id);
	// DeleteImage's halves: out of every index (false: it was not registered), then destroyed once no recorded work
	// can read it.
	[[nodiscard]] bool        DetachImage(ImageId id);
	void                      RetireImage(ImageId id);
	// Deleted images a speculation's packet may still read (Spec::PacketsPassed), destroyed once it passed.
	std::vector<std::pair<ImageId, Spec::PacketMarks>> m_retired;
	void                                               EraseRetired();
	// An image a depth overlap replaced, out of every index but kept (one an address, the collector's run it was parked
	// at): ResolveDepthOverlap takes it back when the memory is asked for in its description again, instead of making
	// another image (the game takes one surface as a depth target and as a color target in turn every frame).
	struct ParkedImage {
		ImageId  id;
		uint64_t tick = 0;
		uint64_t keep = 1; // collector runs it stays parked (KYTY_CUBE_SHADOW_FIX: a shadow pool's twin, longer)
	};
	std::unordered_map<uint64_t, ParkedImage> m_parked;
	// Views of one allocation in shapes neither holds (a texture pool sampled as 256 layers of 11 levels and as 1649
	// layers of one: another layer pitch), both only sampled: images of their own side by side (GuestTexture), where an
	// image for one freed the other's (a draw sampling both re-uploaded GBs per pass, 10-11). Their count: a write
	// binding at an address with some frees the others there (FreeGuestAliases), which would go stale.
	uint64_t                  m_guest_aliases = 0;
	bool                      m_alias_insert  = false;
	[[nodiscard]] static bool GuestTexture(const Image& image);
	[[nodiscard]] static bool GuestTextureRequest(BindingType type, const ImageInfo& info);
	void                      NoteGuestAlias(const ImageInfo& requested, Image& kept);
	void                      FreeGuestAliases(ImageId written);
	void                      ParkImage(ImageId id, uint64_t keep = 1);
	[[nodiscard]] ImageId     TakeParkedImage(const ImageInfo& info);
	void                      FreeImage(ImageId id, const char* site = "");
	void                      TouchImage(Image& image);
	void                      TrackImage(ImageId id);
	void                      TrackImageHead(ImageId id);
	void                      TrackImageTail(ImageId id);
	void                      UntrackImage(ImageId id, const char* why = "");
	void                      UntrackImageHead(ImageId id);
	void                      UntrackImageTail(ImageId id);
	// Partial CPU writes of large images (KYTY_PARTIAL_IMAGE_DIRTY). Caller holds m_lock.
	[[nodiscard]] static bool PartialDirtyCandidate(const Image& image);
	// A CPU write into the image now would take it partially (TryInvalidatePartial's precondition).
	[[nodiscard]] static bool TakesPartialDirty(const Image& image);
	// `granule`: the released span grows to these boundaries (counted from the image start).
	[[nodiscard]] bool TryInvalidatePartial(Image& image, uint64_t address, uint64_t size,
	                                        uint64_t granule);
	// True when it released a page the image still watched.
	bool               UntrackImagePages(Image& image, uint64_t begin, uint64_t end);
	// KYTY_WRITE_WINDOW_IMAGES (BufferCache::TryInvalidateCpuWriteWindow): every image over [begin, begin + size) lets the
	// CPU write window through; then their CPU-dirty notice, their dirty ranges unchanged.
	[[nodiscard]] bool WriteWindowPassesImages(const ImageIds& images, uint64_t begin, uint64_t size) const;
	void               NoteWriteWindowImages(const ImageIds& images, uint64_t begin, uint64_t size);
	void               RetrackHoles(Image& image);
	// The holes' pages inside [begin, end) only (page-aligned); the others stay released.
	void               RetrackHoles(Image& image, uint64_t begin, uint64_t end);
	void               FinishRefresh(Image& image);
	// The dirty subresources over [window_begin, window_end) only (a whole one where it crosses an end).
	[[nodiscard]] bool UploadImagePartial(Image& image, uint64_t window_begin = 0, uint64_t window_end = UINT64_MAX);
	// A whole upload of a large image a piece of guest memory at a time; false: not such an image (ObtainBufferForImage's).
	// `only`: the subresources over those [begin, end) ranges alone, of an image of any size.
	[[nodiscard]] bool UploadImageChunked(Image& image, const std::vector<std::pair<uint64_t, uint64_t>>* only = nullptr);
	// The size from which images upload in pieces (UploadImageChunked): 256 MiB, or half the staging ring where less.
	[[nodiscard]] uint64_t ChunkedUploadMin() const;
	[[nodiscard]] bool UploadImageSubresources(Image& image, const std::vector<std::pair<uint64_t, uint64_t>>& ranges);
	// The dirty layers in [first_layer, last_layer) only.
	[[nodiscard]] bool UploadDepthPartial(Image& image, uint32_t first_layer = 0,
	                                      uint32_t last_layer = UINT32_MAX);
	// A depth target binding's refresh of the layers its view covers; false: RefreshImage's.
	[[nodiscard]] bool RefreshDepthLayers(ImageId id, const ImageViewInfo& view);
	// RefreshPending of a CPU-dirty image: dirty where the binding reads.
	[[nodiscard]] static bool DirtyForView(const Image& image, const ImageDesc& desc);
	// Images a sampled view may refresh in its levels only (RefreshTextureLevels).
	[[nodiscard]] static bool LevelRefreshCandidate(const Image& image);
	// The guest bytes [begin, end) of the view's levels and every level sharing them, when that leaves levels out whose
	// pages are theirs alone; false: the view needs the whole image.
	static void               LevelBytesFor(const ImageInfo& info, const ImageViewInfo& view, uint64_t& begin, uint64_t& end);
	[[nodiscard]] static bool ViewLevelBytes(const Image& image, const ImageViewInfo& view, uint64_t& begin,
	                                         uint64_t& end);
	// A sampled view's refresh of its levels (the others stay dirty); false: RefreshImage's.
	[[nodiscard]] bool RefreshTextureLevels(ImageId id, const ImageViewInfo& view);
	void                      MarkAsMaybeDirty(ImageId id, Image& image);
	void                      TrackImageDownload(ImageId id, Image& image);
	[[nodiscard]] static bool SameBacking(const ImageInfo& cached, const ImageInfo& requested,
	                                      bool exact_format);
	[[nodiscard]] static BindingType UploadBinding(const Image& image);
	[[nodiscard]] bool               SafeToDownload(const Image& image);

	// Caller holds m_lock; it also serializes the per-image query epoch.
	[[nodiscard]] ImageIds      FindImagesInRegion(uint64_t address, uint64_t size,
	                                               bool page_overlap) const;
	[[nodiscard]] OverlapResult ResolveOverlap(const ImageInfo& requested, BindingType binding,
	                                           ImageId cached, ImageId merged);
	[[nodiscard]] ImageId       ResolveDepthOverlap(const ImageInfo& requested, BindingType binding,
	                                                ImageId cached);
	[[nodiscard]] ImageId       ResolveBlockTexelOverlap(const ImageInfo& requested, ImageId cached_id);
	// Why the uncompressed `texels` cannot be the texels of the block-compressed `blocks` (ResolveBlockTexelOverlap's
	// rule: the same tiling, and every level `texels` holds at the same bytes); null: they can. `common_levels`: the
	// levels both hold (ExpandImage's copy), `texels` may have more.
	[[nodiscard]] static const char* BlockTexelRefusal(const ImageInfo& texels, const ImageInfo& blocks,
	                                                   bool common_levels = false);
	// KYTY_BLOCK_CLASS_OVERLAP_REPLACE (textureCache.cpp): an image at the requested address of the other block class
	// (block-compressed against uncompressed) whose bytes are not the requested one's is replaced, not returned for it.
	[[nodiscard]] static bool BlockClassOverlapReplaceOn();
	void                      ReplaceBlockClassOverlap(const ImageInfo& requested, ImageId cached_id, const char* why);
	uint64_t                  m_block_class_replaced = 0; // (since start-up)
	uint64_t                  m_block_class_logged   = 0; // (the count the last summary line gave)
	uint64_t                  m_block_class_tick     = 0; // (the collector tick of that line)
	// (Mode 4, FindImageReadOnly) ResolveOverlap's pick over the candidates, read only; caller holds m_lock. (`view`: the
	// pick's view level and layer as it set them in desc.view_info, -1 each where it left them.)
	[[nodiscard]] ImageId       ResolveOverlapReadOnly(ImageDesc& desc, bool exact_format, const ImageIds& candidates,
	                                                   std::pair<int32_t, int32_t>* view = nullptr);
	// (Mode 4) FindImage would free a guest-texture alias of the image `id` names when bound for writing (FreeGuestAliases'
	// own test, read only); caller holds m_lock.
	[[nodiscard]] bool          GuestAliasedAt(ImageId id);
	[[nodiscard]] ImageId       ExpandImage(const ImageInfo& info, ImageId source);
	// (`window`: mode 4's UploadWindow may open: FindTexture's, FindRenderTarget's, FindDepthTarget's, UpdateImage's.)
	void                        RefreshImage(ImageId id, bool window = false);
	void                        PrepareDccClear(ImageId id, const ImageDesc& desc);
	// KYTY_SAMPLE_PENDING_HTILE_CLEAR (textureCache.cpp): a one-layer depth surface sampled with its HTile fast clear
	// pending gets the clear first (FindTexture, m_lock held): HtileSampleClearLocked decides it before the binding's
	// upload (a speculation's recorder thread: refused there, RecorderRefusal), ApplyHtileSampleClear records it after.
	struct HtileSampleClear {
		uint32_t slices = 0; // (1: the surface's one slice; 0: no clear)
		uint64_t meta   = 0; // the HTile's address
		float    value  = 0.0f;
		bool     keep   = false; // the fill clears a compressed stencil too: the bit stays for the target bind
	};
	[[nodiscard]] static uint64_t         HtileSampleMeta(const Image& image, const ImageDesc& desc, bool* stencil_compressed);
	[[nodiscard]] static HtileSampleClear HtileFillClearLocked(const MetaDataInfo& record, uint64_t meta,
	                                                           bool stencil_compressed);
	[[nodiscard]] bool HtileWouldClearLocked(uint64_t meta, bool stencil_compressed, Spec::State* spec, HtileSampleClear* clear);
	[[nodiscard]] HtileSampleClear        HtileSampleClearLocked(const Image& image, const ImageDesc& desc);
	void                                  ApplyHtileSampleClear(ImageId id, const HtileSampleClear& clear);

public:
	// KYTY_SAMPLE_PENDING_HTILE_CLEAR (default 1; read once): on.
	[[nodiscard]] static bool SampleHtileClearOn();
	// (With it on) Whether FindTexture would clear this sampled depth view first (a speculation's thread: as after its
	// holes): the native and table paths, which bind without it, leave such a use to the normal path. `meta`: the HTile's
	// address; `consume`: that clear consumes the bit (a speculation notes it: ConsumeMeta).
	[[nodiscard]] bool SampleHtileClearPending(const Image& image, const ImageDesc& desc, uint64_t* meta, bool* consume);

private:
	void                        InitializeImage(ImageId id, bool window = false);
	[[nodiscard]] bool          RefillUpload(Image& image);
	[[nodiscard]] TextureTransferPlan
	BuildTextureTransfer(const Image& image, BindingType binding, TransferDirection direction) const;
	[[nodiscard]] DownloadPlan BuildDownload(const Image& image) const;
	void UploadImage(Image& image, Buffer& source, uint64_t source_offset);
	void UploadStencil(Image& image, Buffer& source, uint64_t source_offset);
	void DownloadImageData(Image& image, Buffer& destination, uint64_t destination_offset,
	                       uint64_t destination_size, DownloadPlan plan);
	void DownloadDepth(Image& image, Buffer& destination, uint64_t destination_offset);
	// `keep_partial`: the image stays dirty in the ranges a scoped refresh left (RefreshDepthLayers).
	void CommitGpuWrite(Image& image, bool keep_partial = false);
	// Caller holds m_lock. Volume layer ranges select depth slices.
	void ClearImage(CommandBuffer& command, ImageId id, const vk::ImageSubresourceRange& range,
	                const vk::ClearValue& clear);
	void PrepareImageCopy(Image& image);
	void RefreshCopySource(ImageId id);
	[[nodiscard]] bool CopyD16(Image& destination, Image& source);
	void               CopyImage(ImageId destination, ImageId source);
	void               AssociateStencil(ImageId depth, GuestRange stencil);
	void CopyImageMip(ImageId destination, ImageId source, uint32_t mip, uint32_t layer);
	void ValidateImageDesc(const ImageDesc& desc) const;

	void               InvalidateCpuAliases(uint64_t address, uint64_t size);
	[[nodiscard]] bool TryDownloadImage(ImageId id);

	GraphicContext&                                   m_graphics;
	CommandScheduler&                                 m_scheduler;
	TextureCacheLock                                  m_lock;
	// (Mode 4) A read-only query's hold (ReadLock: shared on a speculation's thread, off the GPU thread, in the shared mode;
	// else exclusive, as before), and a whole upload's GPU-side work with the readers let in (UploadWindow).
	class ReadLock;
	class UploadWindow;
	PageManager&                                      m_page_manager;
	BlitHelper                                        m_blit_helper;
	TileManager                                       m_tiler;
	BufferCache&                                      m_buffer_cache;
	Common::SlotVector<Image>                         m_slot_images;
	// Images with a depth_id (stencil associations): deleting an image looks for the ones
	// pointing at it here instead of walking every slot.
	std::vector<ImageId>                              m_stencil_associations;
	ImagePageTable                                    m_image_page_table;
	// Start address -> number of registered images starting there, and the
	// log of addresses that gained their first one.
	std::unordered_map<uint64_t, uint32_t>            m_image_starts;
	// Start addresses per bucket of 4 KiB pages (hashed), and a bit per bucket that has any (8 KiB: it stays in the
	// cache): a lookup of an address in an empty bucket needs no walk of the map (HasImageStartingAt: every formatted
	// buffer of a table draw or dispatch asks, mostly at per-frame ring addresses no image starts at; the map's node
	// walk was ~1% of the GPU thread on the 1-1 walk).
	static constexpr uint32_t StartBucketBits = 16;
	[[nodiscard]] static size_t StartBucket(uint64_t address) {
		return static_cast<size_t>(((address >> 12u) * 0x9e3779b97f4a7c15ull) >> (64u - StartBucketBits));
	}
	[[nodiscard]] bool MayStartAt(uint64_t address) const {
		const auto bucket = StartBucket(address);
		return ((m_start_bucket_bits[bucket / 64u] >> (bucket % 64u)) & 1u) != 0;
	}
	std::unique_ptr<uint32_t[]>                         m_start_buckets = std::make_unique<uint32_t[]>(size_t {1} << StartBucketBits);
	std::array<uint64_t, (size_t {1} << StartBucketBits) / 64> m_start_bucket_bits {};
	std::atomic<uint64_t>                             m_start_epoch {1};
	std::vector<std::pair<uint64_t, uint64_t>>        m_start_log; // (epoch, address)
	std::atomic<uint64_t>                             m_resolution_epoch {1};
	std::atomic<uint64_t>                             m_erase_epoch {1};
	// Null textures: a 1x1 image per format and type (1D, 2D or 3D).
	std::map<std::pair<vk::Format, Prospero::ImageType>, ImageId> m_null_images;
	Common::LeastRecentlyUsedCache<ImageId, uint64_t> m_lru_cache;
	std::unordered_set<ImageId>                       m_download_images;
	// UploadImagePartial: the transfer plan of each large image it uploads (by Image::serial);
	// a 256-layer mip-mapped array has 2816 subresources to plan otherwise on every refresh.
	struct PartialPlan {
		BindingType                          binding {};
		std::shared_ptr<TextureTransferPlan> plan;
	};
	std::unordered_map<uint64_t, PartialPlan> m_partial_plans;
	std::map<uint64_t, MetaDataInfo>                  m_surface_metas;
	// KYTY_SPEC_PREDICT_DCC: the surfaces a DCC fill has cleared (kept apart from m_surface_metas, whose entries image
	// registrations rebuild), and those whose pending clear FindTexture left pending when the normal path sampled them.
	std::unordered_set<uint64_t> m_dcc_filled, m_dcc_sticky;
	// KYTY_TABLE_SERIALS: the registered images by their metadata address, as their serial slots (MoveMeta).
	std::multimap<uint64_t, uint32_t> m_meta_slots;
	// (Each slot's addresses in m_meta_slots: ForgetMetaSlot erases them alone, not a pass over every entry.)
	std::unordered_map<uint32_t, std::vector<uint64_t>> m_meta_by_slot;
	std::mutex                        m_meta_slots_lock;

public:
	// KYTY_SPEC_PREDICT_DCC: the normal path sampled a DCC surface with a pending clear; `sticks`: FindTexture left it
	// pending. DccClearSticks: with the switch on, whether it was seen to (a speculation does not assume that a hole of
	// such a use consumes the clear).
	void               NoteDccClear(uint64_t address, bool sticks);
	[[nodiscard]] bool DccClearSticks(uint64_t address);
	// Whether FindTexture's PrepareDccClear with `desc` would change nothing and clear nothing of image `id` whatever its
	// metadata record holds (more than one level, or an empty metadata range: its pending clears stay pending, and the
	// normal path binds it uncleared). Read only, under m_lock. `validity`: the image's then (a record change
	// PrepareDccClear would make moves it).
	[[nodiscard]] bool DccClearLeftPending(ImageId id, const ImageDesc& desc, uint64_t& serial, uint64_t& validity);

private:
	std::atomic<uint64_t>                             m_meta_epoch {1};
	// The m_surface_metas keys as bits of a 1024-bit filter: a clear bit proves an address holds
	// no metadata without m_lock (IsMeta and ClearMeta run for the buffers of every dispatch).
	// Inserts set their bit under m_lock; UnmapMemory rebuilds it from the remaining keys (a
	// word only loses bits of erased keys); other erases leave a stale bit (a locked lookup).
	std::array<std::atomic<uint64_t>, 16> m_meta_filter {};
	static uint32_t MetaFilterBit(uint64_t address) {
		return static_cast<uint32_t>((address * 0x9e3779b97f4a7c15ull) >> 54u);
	}
	void MetaFilterAdd(uint64_t address) {
		const auto bit = MetaFilterBit(address);
		m_meta_filter[bit >> 6u].fetch_or(uint64_t {1} << (bit & 63u), std::memory_order_release);
	}
	[[nodiscard]] bool MetaFilterMayHold(uint64_t address) const {
		const auto bit = MetaFilterBit(address);
		return ((m_meta_filter[bit >> 6u].load(std::memory_order_acquire) >> (bit & 63u)) & 1u) != 0;
	}
	uint64_t                                          m_total_used_memory  = 0;
	uint64_t                                          m_trigger_gc_memory  = 0;
	uint64_t                                          m_start_trigger_gc_memory = 0; // (the trigger at start-up)
	uint64_t                                          m_logged_video_memory = 0; // RunGarbageCollector's log line
	uint64_t                                          m_logged_shared_memory = 0;
	uint64_t                                          m_logged_working_set   = 0; // (and its line on the PC's memory)
	uint64_t                                          m_logged_private       = 0;
	bool                                              m_logged_short_of_ram  = false;
	uint64_t         m_gc_tick                = 0;
	std::atomic<uint64_t> m_reclaims {0}; // ReclaimImageMemory's calls (AcquireVirtualTargetAtCommit's test; mode 4)
	TickClock        m_tick_clock;                 // the collectors count ages in time
	uint64_t         m_scene_generation       = 0; // RetireStaleImages: the world the game is in (SceneTags), entered
	uint64_t         m_scene_tick             = 0; // at this tick
	VramProp::Stats  m_vram_prop {};             // (vram-prop) contadores de la linea
	uint32_t         m_vram_prop_world      = 0;
	uint64_t         m_vram_prop_world_tick = 0;
	std::chrono::steady_clock::time_point m_vram_prop_logged {};
	std::chrono::steady_clock::time_point m_vram_total_logged {};        // (vram-total) linea cada 10 s
	uint64_t                              m_vram_total_pool_freed = 0;   // (vram-total) del pool, por el tope
	std::vector<ImageId> m_vram_block_far;            // (vram-total) lejanas de bloques sin nada mas (ScanFarBlocks)
	uint64_t             m_vram_block_scan_tick  = 0;
	uint64_t             m_vram_block_far_bytes  = 0;
	uint32_t             m_vram_block_far_blocks = 0;
	uint64_t             m_vram_tex_near_bytes   = 0, m_vram_tex_far_bytes = 0;
	double               m_vram_block_scan_ms    = 0;
	VramVaiven::State    m_vaiven;                       // (vram-vaiven) expulsadas, recargadas y plazos
	std::chrono::steady_clock::time_point m_vcache_logged {};  // (vram-cache) linea cada 10 s
	// (mem-22) La linea [vram-duenos]: lo que tiene la cache, lo que de ello vive en el tipo simple, y la lista cada 60 s.
	void     VramDuenosLine();
	uint64_t m_vcache_total = 0, m_vcache_plain = 0;
	// (mem-22) El recorrido de la linea [vram-cache], repartido entre fotogramas (VramCacheLine).
	struct BigImage {
		uint64_t   bytes = 0, address = 0, last_use = 0;
		uint32_t   width = 0, height = 0, layers = 0, levels = 0, samples = 0;
		vk::Format format     = vk::Format::eUndefined;
		bool       registered = false;
	};
	bool                          m_vcache_walking = false;
	uint32_t                      m_vcache_next    = 0;
	uint64_t                      m_vcache_plain_now = 0;
	double                        m_vcache_ms = 0, m_vcache_max_ms = 0, m_vram_lines_ms = 0;
	VramCache::Totals             m_vcache_totals {};
	std::vector<BigImage>         m_vcache_big;
	std::vector<RamDuenos::Rango> m_vcache_duenos;
	std::chrono::steady_clock::time_point m_vduenos_logged {};
	std::array<uint64_t, VramCache::FreedCount> m_vcache_freed {};   // (vram-cache) soltado por mecanismo (VramCache::Freed)
	int                  m_texpool_state = 0; // (texpool-auto) 0 sin mirar, 1 activo, 2 apagado
	uint64_t             m_texpool_tick = 0, m_texpool_up_tick = 0;
	int64_t              m_texpool_floor = 0, m_texpool_top = 0, m_texpool_value = 0, m_texpool_used = 0, m_texpool_room = 0;
	uint32_t             m_texpool_changes = 0;
	const char*          m_texpool_fail    = nullptr; // (por que no toca el pool, para la linea)
	bool                 m_vaiven_critical = false;
	double               m_vaiven_walk_ms  = 0;
	std::vector<ImageId> m_compact_list;                 // (vram-total) CompactTexturePool: texturas a rehacer
	uint64_t             m_compact_scan_tick      = 0;
	uint64_t             m_compact_blocks_planned = 0, m_compact_images = 0, m_compact_bytes = 0;
	uint64_t             m_compact_images_at_scan = 0;
	uint32_t             m_compact_blocks_at_scan = 0, m_compact_fruitless = 0, m_compact_pauses = 0;
	std::atomic<uint64_t> m_frame {0};
	struct PendingDownload {
		uint64_t address = 0, size = 0, tick = 0;
		// The tracker pages from `first_page` it holds a write watcher on until its write-back (false: a CPU write took
		// the page first, ReleaseDownloadPages: it keeps the CPU's bytes).
		uint64_t          first_page = 0;
		std::vector<bool> held;
	};
	// A CPU or host write over pages pending downloads hold: they are let go, and not written back.
	void ReleaseDownloadPages(uint64_t address, uint64_t size);
	std::mutex                   m_download_mutex; // the priority thread removes finished ones
	std::vector<PendingDownload> m_pending_downloads;
	mutable uint32_t m_image_query_epoch      = 0;
	// KYTY_TEXTURE_RESOLVE_PAGES: a resolution proven at an epoch still holds while no
	// image over its range registered or unregistered since.
	ImageEpochTable    m_registration_pages;
	void               StampRegistrationPages(const Image& image, uint64_t epoch);
	[[nodiscard]] bool RegistrationsSince(uint64_t address, uint64_t size, uint64_t epoch) const;
	// The latest registrations and unregistrations, in order: the epoch each moved m_resolution_epoch to (one each) and
	// the image's memory. Whether any after `epoch` reached [address, address + size)'s stamp pages; `known` false when
	// the log no longer reaches back to it (RegistrationsSince answers then).
	struct RegistrationEntry {
		uint64_t epoch = 0, begin = 0, end = 0;
	};
	std::vector<RegistrationEntry> m_registration_log;
	// Changed's stamps (mode 4): the epoch of the first registration stamped into the images in the run of stamps made under
	// mode 4 (UINT64_MAX: none), and the latest stamped. A registration made in another mode (a live KYTY_SPECULATE change)
	// leaves m_overlap_last behind the resolution epoch (no cover), and the next stamp starts a new run.
	std::atomic<uint64_t> m_overlap_from {UINT64_MAX}, m_overlap_last {0};
	void                  StampOverlaps(const Image& image, uint64_t epoch);
	[[nodiscard]] bool RegistrationsOverlapSince(uint64_t address, uint64_t size, uint64_t epoch, bool& known) const;
	// FindTexture's PrepareDccClear with this view's metadata would change only the fields a color target binding
	// fills (its clear word: no reader but the comparison that moves the meta epoch): the image's DCC surface is the
	// view's and the metadata record there is DCC's (an unknown or pending one it would make DCC). A pending fast clear
	// is the caller's check.
	[[nodiscard]] bool SameDccSurface(const Image& image, const ImageMetadataInfo& metadata) const;
	// KYTY_IMAGE_GRANULES: a bit per 64 KiB granule that a registered image covered
	// since the last rebuild (a superset); region queries skip the page walk on a miss.
	// Allocated with the cache (never moved): MayHaveImagesRead reads it without m_lock.
	mutable std::vector<uint64_t> m_image_granules;
	mutable uint32_t              m_image_granule_releases = 0;
	void                          MarkImageGranules(uint64_t address, uint64_t size) const;
	[[nodiscard]] bool            MayHaveImages(uint64_t address, uint64_t size) const;
	// MayHaveImages without the rebuild (true while one is due): only reads what holders of m_lock write, so
	// m_lock.ReadShared can ask it.
	[[nodiscard]] bool            MayHaveImagesRead(uint64_t address, uint64_t size) const;
	bool             m_readback_linear_images = false;

	friend struct TextureCacheTestAccess;
	friend class BufferCache;
	friend class RenderExecutor;
};

inline thread_local TextureCache::VirtualRanges          TextureCache::t_virtual_ranges;
inline thread_local std::vector<TextureCache::AdoptPick> TextureCache::t_adopt_picks;

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_TEXTURECACHE_H_
