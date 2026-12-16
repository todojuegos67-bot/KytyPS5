#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_TEXTURECACHE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_TEXTURECACHE_H_

#include "common/abi.h"
#include "common/common.h"
#include "common/lruCache.h"
#include "common/slotVector.h"
#include "graphics/host_gpu/pageManager.h"
#include "graphics/host_gpu/regionManager.h"
#include "graphics/host_gpu/renderer/cache/multiLevelPageTable.h"
#include "graphics/host_gpu/renderer/image/blitHelper.h"
#include "graphics/host_gpu/renderer/image/image.h"
#include "graphics/host_gpu/renderer/image/tiler.h"
#include "speculation-state.h"
#include "local/cache-mt.h"
#include "graphics/host_gpu/renderer/cache/textureCacheMt.h"

#include <array>
#include <atomic>
#include <map>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <mutex>
#include <vector>

namespace GpuResidency {
struct Range;
} // namespace GpuResidency

namespace Libs::Graphics {

struct GraphicContext;
class Buffer;
class BufferCache;
class CommandBuffer;
class CommandScheduler;
class RenderExecutor;
struct TextureCacheTestAccess;

void                   KytyTextureGcThresholds(uint64_t total_budget, uint64_t& trigger, uint64_t& pressure,
                                               uint64_t& critical);
[[nodiscard]] bool     KytyGcLiveBudget();
[[nodiscard]] uint64_t KytyGcLiveBudgetValue(const GraphicContext& graphics);

// (vram8, 11-23) The "[vram8]" line's counters: array images of 256 MiB or more made (their bytes), and the views of a
// block-compressed texture pool not widened to every layer to the T#'s last (KYTY_VRAM8_BC_BOUND), with the bytes the
// widening would have added.
namespace Vram8 {
inline std::atomic<uint64_t> big_n {0}, big_bytes {0}, kept_n {0}, kept_bytes {0};
// (vram8 gc) Collector passes skipped because the video memory still had room, and passes run.
inline std::atomic<uint64_t> gc_skipped {0}, gc_runs {0};
} // namespace Vram8

class TextureCache {
public:
	// Every image as a tab-separated row (live "images <path>").
	void WriteReport(const char* path);
	// KYTY_GPU_RESIDENCY (gpu-residency.h): the registered images' guest ranges and kinds appended to `out` (under the
	// lock, briefly), their number in `count`.
	void CollectResidencyRanges(std::vector<GpuResidency::Range>& out, uint64_t& count);

	enum class BindingType : uint8_t { Texture, Storage, RenderTarget, DepthTarget, VideoOut };

	struct ImageDesc {
		ImageInfo     info;
		ImageViewInfo view_info;
		BindingType   type = BindingType::Texture;
	};

	// A depth-compare sample may read an R32 float image as it is (ResolveDepthOverlap: the spot-shadow pool).
	[[nodiscard]] bool R32DepthCompareSupported() const;

	TextureCache(GraphicContext& graphics, CommandScheduler& scheduler, PageManager& page_manager,
	             BufferCache& buffer_cache);
	~TextureCache();
	KYTY_CLASS_NO_COPY(TextureCache);

	// `may_fail` (a sampled texture's lookup): no image when the GPU cannot make one (its memory full, or more layers or
	// bytes than the format allows), an invalid id, and none tried again for that memory for a while.
	[[nodiscard]] ImageId       FindImage(ImageDesc& desc, bool exact_format = false, bool may_fail = false);
	// (cache-mt, KYTY_CACHE_MT, texturas) El "resolver" de FindImage desde cualquier hilo y sin cerrojo: la imagen que la
	// ultima busqueda de esta misma peticion (desc.info entera, tipo de enlace, exact_format) encontro de forma directa
	// (sin crear, liberar, solapar ni vista de formato), mientras la epoca de imagenes (ImageMtEpoch) no haya cambiado,
	// ninguna lectura de la GPU pendiente toque sus rangos y no sea VideoOut. id nulo = "resuelvelo en el render"
	// (FindImage). No toca nada: el "tocar" (frame_accessed_last, LRU, sucios) es UseImageMt, en el hilo de render.
	struct MtImageHit {
		ImageId  id;
		uint64_t epoch = 0;
	};
	[[nodiscard]] MtImageHit FindImageMt(const ImageDesc& desc, bool exact_format) const;
	// Hilo que graba (como FindImage): con `hit` aun valido bajo el cerrojo (misma epoca, registrada, sin compartir ni
	// memoria mala) hace lo mismo que el acierto de FindImage; si no, FindImage entero. Mismo resultado que FindImage.
	[[nodiscard]] ImageId UseImageMt(ImageDesc& desc, bool exact_format, MtImageHit hit, bool may_fail = false);
	// (mh-texturas, docs/MH-TEXTURAS.md) Peticion de imagen de un hilo de traduccion. Opaca: el traductor no ve ningun
	// ImageId; solo MaterializeImage (fase serial) lo da, tras comprobar que ninguna epoca cambio.
	class ImageTicket {
	public:
		[[nodiscard]] const ImageDesc& Desc() const { return m_desc; }
		[[nodiscard]] bool             HadHit() const { return static_cast<bool>(m_hit.id); } // (solo estadistica)
		[[nodiscard]] ImageId          MtId() const { return m_hit.id; } // (hito 6: la imagen del acierto; la serie la comprueba con la epoca y el serial) [MT-EJECUTA]
		// (paso 4) Vista de solo lectura para grabar, o null: solo con acierto, KYTY_MT=1 y pedido con una
		// TexMt::Seccion abierta. Vale (no se destruye) mientras esa seccion siga abierta; la materializacion la
		// compara (MtVistaSigue) y, si cambio, el orquestador descarta lo grabado desde esa draw.
		[[nodiscard]] const TexMt::VistaMt* Vista() const { return m_tiene_vista ? &m_vista : nullptr; }

	private:
		friend class TextureCache;
		ImageDesc      m_desc {};
		MtImageHit     m_hit {};
		TexMt::VistaMt m_vista {};
		uint64_t       m_mapping_epoch = 0, m_meta_epoch = 0;
		bool           m_exact_format = false, m_may_fail = false, m_valid = false, m_used = false;
		bool           m_tiene_vista = false;
	};
	// Cualquier hilo, sin cerrojo y sin efectos: la peticion y lo que se ve de ella ahora. `mapping_epoch`:
	// GpuResourceManager::MappingEpoch() leido por el llamador antes de esta llamada.
	[[nodiscard]] ImageTicket ResolveImageMt(const ImageDesc& desc, bool exact_format, bool may_fail,
	                                         uint64_t mapping_epoch) const;
	// Fase serial (hilo de render, nunca un traductor), en el orden de los DCBs. Mismo resultado que FindImage(desc)
	// llamado aqui: atajo solo con las tres epocas iguales y el acierto valido bajo m_lock; si no, FindImage de cero.
	// `desc_out` recibe la peticion (FindImage puede ajustarla, como siempre). Un ticket se materializa una sola vez.
	[[nodiscard]] ImageId MaterializeImage(ImageTicket& ticket, uint64_t mapping_epoch_now, ImageDesc& desc_out);
	// (paso 4, docs/MH-TEXTURAS.md) Como ResolveImageMt y, si acierta y hay vista publicada para esa imagen y esa
	// vista (desc.view_info, desc.type), el ticket lleva su VistaMt (Vista()). `seccion` debe seguir abierta hasta que el
	// trozo se haya materializado y unido. Sin cerrojo, sin crear nada, sin cambiar layouts: una vista que no esta
	// publicada es "sin vista" (el traductor corta).
	[[nodiscard]] ImageTicket ResolveImageMt(const ImageDesc& desc, bool exact_format, bool may_fail,
	                                         uint64_t mapping_epoch, const TexMt::Seccion& seccion) const;
	// Fase serial, tras MaterializeImage(ticket) == id y el Find* (FindTexture/FindRenderTarget/FindDepthTarget) en
	// orden que dio `view` y, ya transitada, `layout`: lo grabado con ticket.Vista() sigue valiendo (mismo id, misma vista,
	// mismo layout). false: descartar desde esa draw y re-traducir.
	[[nodiscard]] static bool MtVistaSigue(const ImageTicket& ticket, ImageId id, vk::ImageView view,
	                                       vk::ImageLayout layout) noexcept;
	// Fase serial (donde la draw en orden hace image.Transit para este uso): publica el layout real que deja, para que
	// la siguiente prediccion acierte. Sin efecto con KYTY_MT=0.
	void MtPublicarLayout(ImageId id, const ImageDesc& desc, vk::ImageView view, vk::ImageLayout layout);
	// (mt paso 5b.3, hilo de render, antes del Find* de un acierto) ¿Ese Find* escribe el contenido de la imagen (subida,
	// limpieza DCC/HTile pendiente, huecos)? Conservador. Si es true y la draw no es la primera de su segmento: descarte.
	[[nodiscard]] bool MtEscribeAlMaterializar(ImageId id, const ImageDesc& desc);
	// Contadores: borrados aplazados por secciones abiertas, tabla llena.
	[[nodiscard]] uint64_t MtVistasAplazadas() const;
	// Sube con todo cambio del conjunto o la identidad de las imagenes registradas (ver ImageMtEpoch en el .cpp).
	[[nodiscard]] uint64_t ImageMtEpoch() const {
		return m_resolution_epoch.load(std::memory_order_acquire) +
		       CacheMt::g_image_extra_epoch.load(std::memory_order_acquire);
	}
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
	// (tej F1d) Alguna imagen registrada o quitada sobre [address, address+size) desde `epoch` (hilo de render).
	[[nodiscard]] bool RegisteredOverSince(uint64_t address, uint64_t size, uint64_t epoch) const {
		return RegistrationsSince(address, size, epoch);
	}
	[[nodiscard]] uint64_t ResolutionEpoch() const {
		return m_resolution_epoch.load(std::memory_order_acquire);
	}
	// (tej-cos2) Alguna imagen registrada o quitada que solape (a paginas de TRACKER_PAGE_SIZE: lo que mira
	// ImagePageRangesOverlap; las busquedas de resolucion miran bytes) alguno de `ranges` ([begin, end) ordenados, sin
	// solaparse) desde `epoch`. Anillo de los ultimos RegLogN cambios (epoca escrita la ultima), sin m_lock; `known` false:
	// el anillo no llega (o se reescribia): el llamador usa RegisteredOverSince. `hit` (opcional): el cambio que choco
	// (begin, end, 1 alta / 0 baja).
	struct RegHit {
		uint64_t begin = 0, end = 0;
		bool     reg   = false;
	};
	[[nodiscard]] bool RegisteredOverlapSince(const std::pair<uint64_t, uint64_t>* ranges, size_t n, uint64_t epoch, bool& known,
	                                          RegHit* hit = nullptr) const;
	// Moves whenever an image's slot is erased (EraseRetired, the only place): an id allocated when it was E is still
	// allocated while it is E.
	[[nodiscard]] uint64_t EraseEpoch() const { return m_erase_epoch.load(std::memory_order_acquire); }
	// Only reuses discovery. FindTexture still refreshes contents and selects the current view.
	[[nodiscard]] bool TryReuseSampledImage(ImageId id, const ImageDesc& desc, uint64_t& epoch);
	// (tej-libre) TryReuseSampledImage de un hilo de la sombra sin m_lock (KYTY_TEJ_LIBRE=1): 1 si/0 no, -1 = no se pudo
	// probar sin cerrojo (el llamador hace el camino normal).
	[[nodiscard]] int TryReuseSampledImageLibre(ImageId id, const ImageDesc& desc, uint64_t& epoch);
	// (desc-mt, KYTY_CACHE_MT) TryReuseSampledImage desde cualquier hilo, sin cerrojo y sin tocar nada (ni LRU ni epoca):
	// 1 = la imagen `id` sigue siendo la de `desc` a la MISMA epoca de resolucion `epoch` (sin recorrer paginas), no es
	// destino de render ni force_general (su disposicion en el draw es la de lectura: `layout`); 0 = resolver en el hilo
	// de render. El "tocar" (frame_accessed_last, LRU) lo hace el hilo de render al confirmar (TryReuseSampledImage).
	// (12-08e) `paginas`: con otra epoca vale si RingRegistrationsSince prueba que nada se registro ni quito sobre sus
	// paginas desde `epoch` (como TryReuseSampledImage en modo paginas). 2 = fallo por la epoca (no 0).
	// (12-08e5) `identidad`: si las paginas no lo prueban (el anillo ya no llega a esa epoca o hubo registros en esas
	// paginas), vale igual si la imagen sigue registrada con el mismo respaldo y recursos, sin re-enlazar ni ser destino
	// (lo que IsSampledImageCurrent mira para las cachés de la tabla XPR, sin cerrojo ni efectos); devuelve 3.
	[[nodiscard]] int PeekSampledImageMt(ImageId id, const ImageDesc& desc, uint64_t epoch, vk::ImageLayout& layout,
	                                     bool paginas = false, bool identidad = false) const;
	// (tej-libre) RegistrationsSince(address, size, epoch) contestado con el anillo m_reg_ring a la pagina de los sellos
	// (ImageEpochTable::kPageBits), sin m_lock. `known` false: el anillo no llega o se reescribia.
	[[nodiscard]] bool RingRegistrationsSince(uint64_t address, uint64_t size, uint64_t epoch, bool& known) const;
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
	// (cull-nativo HiZ) Copia de la imagen que empieza en `address` a memoria propia del emulador (no a la del juego), sin
	// esperar: la pide (hilo de render; false si ya hay una pendiente o no se puede) y la recoge cuando la GPU acabo (true:
	// `out` = los niveles en lineal, sin el tileado del juego). Una a la vez.
	// Sin tileado: los niveles en lineal (CopiaHostMip: offset en `out`, ancho, alto, texeles por fila). Solo 4 bytes/texel.
	struct CopiaHostMip {
		uint32_t mip = 0, ancho = 0, alto = 0, fila = 0;
		uint64_t offset = 0;
	};
	bool CopiaHostPedir(uint64_t address);
	bool CopiaHostRecoger(std::vector<uint8_t>& out, uint64_t& address, std::vector<CopiaHostMip>& mips);
	[[nodiscard]] ImageId       FindImageFromRange(uint64_t address, uint64_t size,
	                                               bool ensure_valid = true);
	[[nodiscard]] vk::ImageView FindTexture(ImageId id, const ImageDesc& desc);
	// Whether FindTexture with `desc` uploads anything first: guest bytes the CPU wrote, a GPU buffer write over them or
	// over the stencil plane. A sampled view of a texture whose levels below it stay dirty (RefreshTextureLevels) needs
	// its own levels' bytes only. Caller holds no lock (the render thread's images).
	// (corte-tex) The bits RefreshPending looks at, packed: a speculation notes them per touched image and its commit
	// compares (Speculation::Changed).
	[[nodiscard]] static uint8_t DirtyBits(const Image& image) noexcept {
		return static_cast<uint8_t>((image.IsBufferModified() ? 1u : 0u) | (image.IsStencilModified() ? 2u : 0u) |
		                            (image.IsMaybeCpuDirty() ? 4u : 0u) | (image.IsDefinitelyCpuDirty() ? 8u : 0u));
	}
	[[nodiscard]] static bool RefreshPending(const Image& image, const ImageDesc& desc) {
		if (image.IsBufferModified() || image.IsStencilModified() || image.IsMaybeCpuDirty()) return true;
		return image.IsDefinitelyCpuDirty() && DirtyForView(image, desc);
	}
	[[nodiscard]] vk::ImageView FindRenderTarget(ImageId id, const ImageDesc& desc);
	// (huecos CLEAR, KYTY_HUECO_CLEAR) FindRenderTarget's pending DCC fast clear only (its other steps the speculative
	// draw proved unneeded), at a speculation's commit; true when a clear was pending on the view's layers. And whether the
	// metadata at `address` is a DCC record (a color target's fast clear PrepareDccClear applies).
	bool               ApplyPendingDccClear(ImageId id, const ImageDesc& desc);
	[[nodiscard]] bool MetaIsDcc(uint64_t address);
	[[nodiscard]] vk::ImageView FindDepthTarget(ImageId id, const ImageDesc& desc);
	[[nodiscard]] Image&        GetImage(ImageId id) {
		auto& image = m_slot_images[id];
		TouchImage(image);
		return image;
	}
	// The image, or null when `id` names no live image (an erased one, kept by a record): not touched.
	[[nodiscard]] Image*        TryGetImage(ImageId id) noexcept { return m_slot_images.try_get(id); }
	// (PROHIBIDO GRABAR, pg6) Consultas puras para mt/prevalidaKyty.h (solo con el modo activo): textura (codigo de Punto o // [PG]
	// el de Count = nada; PgTexturaLocked bajo m_lock) y adjunto (algo que subir o una limpieza DCC pendiente). // [PG]
	[[nodiscard]] uint8_t PgTexturaMt(const Image& image, const ImageDesc& desc) { std::scoped_lock lock {m_lock}; return PgTexturaLocked(image, desc); } // [PG]
	[[nodiscard]] bool PgAdjuntoMt(const Image& image, const ImageDesc& desc) { std::scoped_lock lock {m_lock}; return PgSucia(image) || PgDccLimpiaLocked(image, desc); } // [PG]
	void MarkGpuWritten(ImageId id);
	// A speculative translation's use of the image, when it is committed (`serial`: the image it used).
	void TouchSpeculated(Image& image, uint64_t serial);

	[[nodiscard]] bool ClearImageFromBuffer(CommandBuffer& command, uint64_t address, uint64_t size,
	                                        uint32_t packed_clear);
	void               InvalidateMemory(uint64_t address, uint64_t size);
	// KYTY_NATIVE_MEMORY=1 (GpuResourceManager::SweepCpuWrites): InvalidateMemory for whole pages the write watch saw
	// written, which knows no bytes. An image GPU work wrote that only shares a page at its first or last page with what
	// the game wrote is left alone (its write fault saw a byte outside the image: the image stayed valid); a page all
	// inside an image invalidates it as before.
	void               InvalidateCpuWrittenPages(uint64_t address, uint64_t size);
	// KYTY_NATIVE_MEMORY=1 (GPU thread; GpuResourceManager::NativeFlushGpuWrites): whether GPU work wrote an image since the
	// last call below, and those images (render targets, storage images, copy destinations) downloaded to their guest
	// memory (TryDownloadImage: written back when the GPU is done; the caller waits for that). Returns the images whose
	// download was recorded, adds their bytes to `bytes` and the refused ones to `refused`.
	[[nodiscard]] bool NativeHasGpuWrites() const noexcept { return !m_native_written.empty(); }
	uint64_t           NativeDownloadWritten(uint64_t* bytes, uint64_t* refused);
	// `fill`: the GPU wrote the range with that one 32-bit value (a compute fill): the images over it note it
	// (Image::MarkBufferFilled).
	void               InvalidateMemoryFromGPU(uint64_t address, uint64_t size, const char* source = "",
	                                           const uint32_t* fill = nullptr);
	[[nodiscard]] bool HasTrackedDataOverlap(uint64_t address, uint64_t size);
	// An image over the range holds data the GPU wrote to it (a download of the range must come
	// from the image, not from the buffer).
	[[nodiscard]] bool HasGpuWrittenImageOverlap(uint64_t address, uint64_t size);
	// (etapa2, 11-23) True on a small video memory heap (8 GB cards and simular_vram_8gb): KYTY_VRAM8_BC_BOUND's default.
	[[nodiscard]] bool SmallVramHeap() const;
	// (etapa 2.1, 11-23, KYTY_TEX_DIRECTA; local/tex-directa.h) Escritura directa a la GPU de un trozo del streaming
	// de texturas que el juego acaba de copiar a VirtualMemo (memcpy eboot+0x901459): sube ya los subresources (mip/capa)
	// de la imagen que cubren [address, address+size), con el mismo plan de tiles que la subida normal
	// (2.1d: subida parcial vigilada como RefreshTextureLevels, marca el rango limpio). `expected_hash` sin uso.
	// Devuelve un TexDirecta::Result. Hilo de render.
	[[nodiscard]] int DirectUploadRange(uint64_t address, uint64_t size, uint64_t expected_hash, uint32_t* diff_fmt,
	                                    uint32_t* diff_tile, uint64_t* diff_offset);
	// (N2+N3, KYTY_TEX_NATIVA; local/tex-nativa.h) Sube a su textura nativa los bytes de un trozo que el juego copio (memcpy
	// 0x901459) y que NO se escribieron en la RAM emulada: destilado de tiles desde esos bytes, rango limpio. Si no se
	// puede (sin imagen nativa, tile partido, plan no valido) los escribe en la RAM y marca la imagen sucia, como siempre.
	// True: subido directo. Hilo de render.
	// (11-25c) base != 0: la base del T# de la CTexture del trozo; su imagen nativa se toma de su registro (sin buscar).
	// (11-25d) Sin la espera en el anillo (t_us/wait): codigo muerto desde la 11-25b.
	bool NativeUploadHost(uint64_t address, uint64_t size, uint64_t ring_offset, uint64_t seq, uint64_t base = 0);
	bool NativeUploadHostLocked(uint64_t address, uint64_t size, uint64_t ring_offset, uint64_t seq, Image* known,
	                            uint64_t base = 0);
	[[nodiscard]] bool IsNativeSparse(const Image& image) const; // (11-25c) imagen dispersa por mip de una CTexture
	void NativeApplyPending(Image& image); // (11-25) trozos del anillo de esta imagen, antes de usarla
	// (N2+N3c) El anillo de subida fijo de los trozos nativos (creado una vez) y la liberacion de lo que la GPU ya uso.
	void NativeRingPrepare();
	void NativeRingCollect();
	enum class ReadOnlyBufferOverlap { None, CpuSampled, Unsafe };
	[[nodiscard]] ReadOnlyBufferOverlap ClassifyReadOnlyBufferOverlap(uint64_t address, uint64_t size);
	[[nodiscard]] bool IsRegionGpuModified(uint64_t address, uint64_t size);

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
	[[nodiscard]] uint8_t MetaClearOrigin(uint64_t address); // (spec5)
	// (Traslado weave P4, de DSW: `dcc_ok`, el quinto argumento del weave; aqui sin efecto, no hay spec_predict_dcc.)
	[[nodiscard]] bool IsMetaCleared(uint64_t address, uint32_t slice,
	                                 uint32_t* fill_value = nullptr, bool* fill_known = nullptr, bool dcc_ok = true);
	[[nodiscard]] bool ClearMeta(uint64_t address);
	// Record deferred DCC state while the original guest dispatch writes the metadata.
	bool               TrackDccFill(uint64_t address, uint64_t size, uint32_t fill_value); // (spec6: cleared a DCC surface)
	[[nodiscard]] bool ClearMeta(uint64_t address, uint32_t fill_value);
	[[nodiscard]] bool TouchMeta(uint64_t address, uint32_t slice, bool is_clear);

	void MapMemory(uint64_t address, uint64_t size);
	void UnmapMemory(uint64_t address, uint64_t size);
	void ProcessDownloadImages();
	void RunGarbageCollector();
	// KYTY_TEXTURE_OFFLOAD(_PROBE) (texture-offload.h): the guest bytes of clean sampled textures probed for touches, or
	// dropped from RAM after a download checked to give them back exactly (RunGarbageCollector).
	void OffloadScan(uint64_t tick);
	// Render thread: the dropped bytes over [vaddr, vaddr + size) downloaded back from their images (texture-offload.h;
	// `touch`: TextureOffload::Touch; `async`: written back by the offload worker when the GPU is done, touches waiting
	// till then). Takes m_lock unless the caller holds it.
	void RestoreOffloaded(uint64_t vaddr, uint64_t size, uint8_t touch, bool async = false);
	// (ram17) The native offload's dropped bytes over an upload's guest range back first (textureCache.cpp).
	void RestoreBeforeUpload(uint64_t vaddr, uint64_t size);
	struct OffloadCheck;
	struct OffloadRestore;
	std::vector<std::unique_ptr<OffloadRestore>> m_offload_restores;   // asynchronous restores (until done)
	bool                                         m_offload_unsubmitted = false; // one is not submitted yet
	std::unordered_set<uint64_t>                 m_offload_differ_kinds; // image kinds a check found to differ
	std::unordered_map<uint64_t, uint64_t>      m_offload_clean;    // image serial -> the first scan it was clean at
	std::unordered_map<uint64_t, bool>          m_offload_exact;    // image serial -> its download gave its guest bytes
	std::unordered_set<uint64_t>                m_offload_checking; // image serials a check downloads
	std::vector<std::unique_ptr<OffloadCheck>> m_offload_checks;
	// KYTY_GPU_ONLY_OFFLOAD: formats (guest format, tiling, bgra16) a check proved (or found to differ) the download of.
	std::unordered_set<uint64_t>                m_offload_good_formats;
	std::unordered_set<uint64_t>                m_offload_bad_formats;
	// (ram1b) KYTY_RAM_NATIVE_TEX=1|2 (ram-native-tex.h), once a flip from RunGarbageCollector: every 120 flips the guest
	// copy of the arrays' layers and the render targets the cache holds, clean at two scans, to the disk store (=1); every
	// 5 s the "[rnt]" line and (=2) one sparse image's verification (RntVerify).
	void RntScan(uint64_t tick);
	void RntVerify();
	struct RntCheck;
	std::vector<std::unique_ptr<RntCheck>>      m_rnt_checks;
	std::unordered_map<uint64_t, uint64_t>      m_rnt_clean;        // image serial -> the first scan it was eligible at
	uint64_t                                    m_rnt_verify_after = 0; // the serial the next verification starts after
	// RunGarbageCollector's line on the PC's memory, when it moved.
	void LogPcMemory(uint64_t tick);
	// The images no draw or dispatch used for a while go (RunGarbageCollector, once a flip).
	void RetireStaleImages(uint64_t tick);
	void DropFreedNativeImages(); // (VRAM-FREE)
	// (M7) Gestor central de memoria: candidatas del gestor, copias RAM, linea [tex-dedup] (RunGarbageCollector, m_lock).
	void GestorPass(uint64_t tick);
	// (M7, TEX-DEDUP) Fuente con el mismo contenido para compartir su VkImage; alta tras InsertImage (m_lock).
	[[nodiscard]] ImageId TexDedupFuente(const ImageInfo& info, uint64_t hash);
	[[nodiscard]] ImageId TexDedupAlta(ImageId id, const ImageInfo& info, uint64_t hash, bool may_fail);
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
		// KYTY_SAMPLE_PENDING_HTILE_CLEAR (upstream 5a65bfb): the slice whose depth a sample cleared while its clear stays
		// pending for the target bind's stencil (bit 0: one-layer surfaces only), and the clears applied (the line's count).
		uint32_t sample_depth_done = 0;
		uint64_t sample_clears     = 0;
		uint8_t  clear_origin      = 0; // (spec5/6: Spec::ClearOriginNow)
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

	[[nodiscard]] ImageId FindImageImpl(ImageDesc& desc, bool exact_format, bool may_fail, MtImageHit hint);
	// (cache-mt) Peticion -> ultima imagen hallada directamente y la epoca en que se hallo (SeqPair: id, epoca).
	struct MtImageEntry {
		ImageInfo         info;
		BindingType       type         = BindingType::Texture;
		bool              exact_format = false;
		bool              page_mode    = false; // kyty_local_preparation_lookup_mode != 0
		CacheMt::SeqPair  hit;
	};
	[[nodiscard]] static uint64_t MtImageKey(const ImageInfo& info, BindingType type, bool exact_format, bool page_mode);
	[[nodiscard]] static bool     MtSameRequest(const MtImageEntry& e, const ImageInfo& info, BindingType type,
	                                            bool exact_format, bool page_mode);
	[[nodiscard]] bool            MtHitStillValidLocked(const ImageDesc& desc, MtImageHit hit);
	void MtRecordLocked(const ImageDesc& desc, bool exact_format, bool page_mode, ImageId id, uint64_t epoch);
	CacheMt::InsertOnlyIndex<MtImageEntry>        m_mt_images;
	// (paso 4) Vistas publicadas para los traductores (null con KYTY_MT=0 o KYTY_CACHE_MT=0: ni RAM ni trabajo).
	// Escritor: el hilo de render, bajo m_mt_vistas_lock (Find*, UnregisterImage, EraseRetired).
	std::unique_ptr<TexMt::TablaVistas<14>>       m_mt_vistas;
	mutable std::mutex                            m_mt_vistas_lock;
	[[nodiscard]] static uint64_t MtPackId(ImageId id) noexcept {
		return (static_cast<uint64_t>(id.generation) << 32u) | id.index;
	}
	[[nodiscard]] static uint64_t MtClaveVista(const ImageDesc& desc) noexcept;
	void MtPublicarVista(ImageId id, const Image& image, const ImageDesc& desc, vk::ImageView view, vk::ImageLayout layout);
	[[nodiscard]] static vk::ImageLayout MtLayoutEsperado(const Image& image, BindingType type) noexcept;
	std::vector<std::unique_ptr<MtImageEntry>>    m_mt_image_entries; // (dueno de las entradas; nunca se borran)
	static constexpr size_t                       MtImageMaxEntries = size_t {1} << 14u; // (~0,5 KiB cada una: <= ~8 MiB, solo con KYTY_CACHE_MT)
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
	uint64_t                  m_pres_freed_bytes = 0, m_pres_native_evicted = 0, m_pres_native_evicted_bytes = 0; // (VRAM-PRES)
	[[nodiscard]] bool        RecentlyFailed(const ImageInfo& info) const;
	[[nodiscard]] ImageId     GetNullImage(const ImageDesc& desc);
	void                      RegisterImage(ImageId id);
	void                      UnregisterImage(ImageId id);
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
	// KYTY_SHADOW_REFRESH_FIX: the layers of a depth array the GPU rendered (an image's serial -> per layer: rendered,
	// what dirtied it since, and a hash of its guest bytes when the GPU took it). A refresh keeps a rendered layer whose
	// guest bytes are unchanged since (they never held the GPU's depth), UploadDepthPartial.
	struct LayerOwner {
		std::vector<uint8_t>  state; // LayerRendered | LayerDirtyBy*
		std::vector<uint64_t> hash;
	};
	std::unordered_map<uint64_t, LayerOwner> m_layer_owners;
	void NoteDepthLayersRendered(Image& image, uint32_t first, uint32_t count);
	void NoteDepthLayersDirtied(const Image& image, uint64_t begin, uint64_t end, uint8_t cause);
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
	// `granule`: the released span grows to these boundaries (counted from the image start).
	[[nodiscard]] bool TryInvalidatePartial(Image& image, uint64_t address, uint64_t size,
	                                        uint64_t granule);
	void               UntrackImagePages(Image& image, uint64_t begin, uint64_t end);
	void               RetrackHoles(Image& image);
	// The holes' pages inside [begin, end) only (page-aligned); the others stay released.
	void               RetrackHoles(Image& image, uint64_t begin, uint64_t end);
	void               FinishRefresh(Image& image);
	// (N2+N3) Los rangos "solo en la GPU" de una textura nativa nunca se suben desde la RAM: se quitan de lo sucio.
	void               NativeGuardDirty(Image& image);
	// (N2+N3c) Antes de borrar una imagen con bytes "solo en la GPU": se descargan y se escriben en la RAM emulada.
	// (N2+N3g) keep_on_fail: si no se pueden recuperar los bytes "solo en la GPU", devuelve false y no los da por perdidos.
	bool               NativeRestoreBeforeDelete(Image& image, bool keep_on_fail = false, uint64_t desde = ~uint64_t {0});
	void               RamSpillPass(uint64_t tick); // (VRAM-RAM-SPILL) KYTY_VRAM_RAM_SPILL=1, tarjetas <= 8 GB
	void               BossRushSoltarPass(uint64_t tick); // (BOSSRUSH-SOLTAR) el mundo dejado en el Boss Rush, de una vez
	void               ResVivoBarrido(uint64_t tick, void* estado); // (fuga-reescalado) los tamanos viejos de toda la sesion
	uint64_t           ResVivoImagenesVivas();
	void               ResVivoPass(uint64_t tick);  // (reescalado-vivo 3) los RT del tamano viejo tras un cambio de resolucion en vivo
	static constexpr size_t NativeEvictMax = 2; // (N2+N3g) expulsiones con descarga sincrona por pasada
	// The dirty subresources over [window_begin, window_end) only (a whole one where it crosses an end).
	[[nodiscard]] bool UploadImagePartial(Image& image, uint64_t window_begin = 0, uint64_t window_end = UINT64_MAX);
	// A whole upload of a large image a piece of guest memory at a time; false: not such an image (ObtainBufferForImage's).
	// `only`: the subresources over those [begin, end) ranges alone, of an image of any size.
	[[nodiscard]] bool UploadImageChunked(Image& image, const std::vector<std::pair<uint64_t, uint64_t>>* only = nullptr);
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
	[[nodiscard]] static bool ViewLevelBytes(const Image& image, const ImageViewInfo& view, uint64_t& begin,
	                                         uint64_t& end);
	// A sampled view's refresh of its levels (the others stay dirty); false: RefreshImage's.
	[[nodiscard]] bool RefreshTextureLevels(ImageId id, const ImageViewInfo& view);
	// (SUBIDA-REP) Refresco de una textura grande por capas repartido entre fotogramas (local/subida-rep.h); false:
	// RefreshImage's. MarcarContenido: la imagen ya tiene contenido valido en la GPU (se puede aplazar su refresco).
	[[nodiscard]] bool SubidaRepartida(ImageId id);
	void               MarcarContenido(const Image& image);
	void               UpdatePartialHashes(Image& image, bool all);
	[[nodiscard]] bool CheckPartialHashes(const Image& image);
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
	// (upstream 495e2a8) Why the uncompressed `texels` cannot be the texels of the block-compressed `blocks`; null: they
	// can. `common_levels`: the levels both hold (ExpandImage's copy), `texels` may have more.
	[[nodiscard]] static const char* BlockTexelRefusal(const ImageInfo& texels, const ImageInfo& blocks,
	                                                   bool common_levels = false);
	// KYTY_BLOCK_CLASS_OVERLAP_REPLACE (textureCache.cpp): an image at the requested address of the other block class
	// whose bytes are not the requested one's is replaced, not returned for it.
	[[nodiscard]] static bool BlockClassOverlapReplaceOn();
	void                      ReplaceBlockClassOverlap(const ImageInfo& requested, ImageId cached_id, const char* why);
	uint64_t                  m_block_class_replaced = 0; // (since start-up)
	uint64_t                  m_block_class_logged   = 0; // (the count the last summary line gave)
	uint64_t                  m_block_class_tick     = 0; // (the collector tick of that line)
	[[nodiscard]] ImageId       ExpandImage(const ImageInfo& info, ImageId source);
	void                        RefreshImage(ImageId id);
	void                        PrepareDccClear(ImageId id, const ImageDesc& desc);
	// KYTY_SAMPLE_PENDING_HTILE_CLEAR (textureCache.cpp, upstream 5a65bfb): a one-layer depth surface sampled with its
	// HTile fast clear pending gets the clear first (FindTexture, m_lock held).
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
	// Modo PROHIBIDO GRABAR (mt/prohibidoGrabar.h, docs/MH-TEXTURAS.md): consultas PURAS de si un Find*/refresco/alta // [PG]
	// grabaria algo en el primario. valor de Mt::Prohibido::Punto (Count = nada); sin la cabecera // [PG]
	// aqui (no mete el espacio Kyty en quien incluye esto). Solo se llaman con Mt::Prohibido::Activo() (KYTY_MT=0: nunca). // [PG]
	[[nodiscard]] static bool             PgSucia(const Image& image) noexcept; // [PG]
	[[nodiscard]] bool                    PgDccLimpiaLocked(const Image& image, const ImageDesc& desc) const; // [PG]
	[[nodiscard]] uint8_t                 PgTexturaLocked(const Image& image, const ImageDesc& desc); // [PG]
	[[nodiscard]] uint8_t                 PgFindImage(const ImageDesc& desc, bool exact_format, MtImageHit hint); // [PG]
	[[nodiscard]] uint8_t                 PgInicializa(const Image& image) const; // [PG]

public:
	// KYTY_SAMPLE_PENDING_HTILE_CLEAR (default 1; read once): on.
	[[nodiscard]] static bool SampleHtileClearOn();
	// (With it on) Whether FindTexture would clear this sampled depth view first: the native and table paths, which bind
	// without it, leave such a use to the normal path. `meta`: the HTile's address; `consume`: that clear consumes the bit.
	[[nodiscard]] bool SampleHtileClearPending(const Image& image, const ImageDesc& desc, uint64_t* meta, bool* consume);

private:
	void                        InitializeImage(ImageId id);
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

	// `written_pages`: InvalidateCpuWrittenPages' (whole pages the write watch saw written).
	void               InvalidateCpuAliases(uint64_t address, uint64_t size, bool written_pages = false);
	[[nodiscard]] bool TryDownloadImage(ImageId id);

	GraphicContext&                                   m_graphics;
	CommandScheduler&                                 m_scheduler;
	// (tej-linea) En su propia linea: la sombra lo toma en sus busquedas de imagen y antes arrastraba la linea de
	// m_graphics/m_scheduler/m_page_manager/m_buffer_cache/m_slot_images, que el render lee en cada draw.
	alignas(64) TrackingSpinLock                      m_lock;
	char                                              m_lock_pad[64 - sizeof(TrackingSpinLock) % 64] {};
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
	// KYTY_NATIVE_MEMORY: the serials of the images GPU work wrote since the last NativeDownloadWritten (NoteNativeGpuWrite).
	std::unordered_set<uint64_t>                      m_native_written;
	void                                              NoteNativeGpuWrite(const Image& image);
	// UploadImagePartial: the transfer plan of each large image it uploads (by Image::serial);
	// a 256-layer mip-mapped array has 2816 subresources to plan otherwise on every refresh.
	struct PartialPlan {
		BindingType                          binding {};
		std::shared_ptr<TextureTransferPlan> plan;
	};
	std::unordered_map<uint64_t, PartialPlan> m_partial_plans;
	std::unique_ptr<Buffer>                    m_native_ring; // (N2+N3c) KYTY_TEX_NATIVA
	std::map<uint64_t, MetaDataInfo>                  m_surface_metas;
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
	uint64_t         m_scene_generation       = 0; // RetireStaleImages: the world the game is in (SceneTags), entered
	uint64_t         m_scene_tick             = 0; // at this tick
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
	void               StampRegistrationPages(const Image& image, uint64_t epoch, bool reg = true);
	// (tej-cos2) RegisteredOverlapSince: los ultimos RegLogN altas/bajas, por epoca % RegLogN.
	static constexpr uint64_t RegLogN = 8192;
	struct RegLogEntry {
		std::atomic<uint64_t> epoch {0}, begin {0}, end {0};
	};
	std::unique_ptr<RegLogEntry[]> m_reg_ring = std::make_unique<RegLogEntry[]>(RegLogN);
	[[nodiscard]] bool RegistrationsSince(uint64_t address, uint64_t size, uint64_t epoch) const;
	// The latest registrations and unregistrations, in order: the epoch each moved m_resolution_epoch to (one each) and
	// the image's memory. Whether any after `epoch` reached [address, address + size)'s stamp pages; `known` false when
	// the log no longer reaches back to it (RegistrationsSince answers then).
	struct RegistrationEntry {
		uint64_t epoch = 0, begin = 0, end = 0;
	};
	std::vector<RegistrationEntry> m_registration_log;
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

public:
	// (F5 pase 2, sombras nativas) The cache lock for DsNatStart (a free function of renderCompute.cpp).
	[[nodiscard]] TrackingSpinLock& DsNatLock() noexcept { return m_lock; }
	// (sombras-puras =2, native/rn/rn-sombras-puras.h) La imagen de profundidad (D32, 1 muestra, densa) registrada que
	// EMPIEZA en `address`: VkImage, formato, tamano, capas y su VulkanImage. Cualquier hilo (toma m_lock).
	bool NatDestinoSombras(uint64_t address, void* out);
	// (limpieza-pura, native/rn/rn-limpieza-pura.h) La imagen VIVA (color RT o profundidad D32) que empieza en `address`
	// (cualquier hilo, sin esperar: m_lock por try_lock) y su transicion en el hilo de render al ejecutar la limpieza.
	bool NatLimpiezaBuscar(uint64_t address, bool depth, void* out);
	bool NatLimpiezaTransitar(uint64_t address, uint64_t vk_image, uint32_t layout, uint64_t access, void* cmd);
	// (sombras-puras =2, texturas: native/rn/rn-sombras-tex.h) La imagen muestreada de un T# (hilo del juego, try_lock),
	// FIJADA hasta NatTexturaSoltar (EraseRetired no la destruye mientras); su transicion a SHADER_READ_ONLY al ejecutar.
	bool NatTexturaBuscar(const uint32_t* t, void* out, uint32_t* fallo);
	void NatTexturaSoltar(uint32_t id);
	bool NatTexturaRefijar(uint32_t id); // (una fijacion mas solo si sigue fijada: sin m_lock)
	bool NatTexturaTransitar(uint32_t id, uint32_t gen, uint64_t vk_image, void* cmd);

private:
	std::mutex                             m_nat_pin_mx;
	std::unordered_map<uint32_t, uint32_t> m_nat_pins; // (indice de ImageId -> fijaciones; con m_nat_pin_mx)
	[[nodiscard]] bool                     NatFijada(uint32_t id);

public:
	// (escena-pura =2, native/rn/rn-escena-pura.h) La imagen VIVA de un destino del G-buffer que empieza en `address`: color
	// (RT, 1 muestra, densa, con uso de adjunto) o profundidad (D32 o D32S8). Cualquier hilo, sin esperar (try_lock).
	bool NatEscenaBuscar(uint64_t address, bool depth, void* out);
};

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_TEXTURECACHE_H_
