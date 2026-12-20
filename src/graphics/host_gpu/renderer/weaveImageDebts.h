#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_WEAVEIMAGEDEBTS_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_WEAVEIMAGEDEBTS_H_
// wolv-weave-b (2f-b): las deudas de imagen de un worker del weave (weave-debts.h: la regla y por que da lo mismo que
// un solo hilo). Copiado/adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, GPL-2), weave-draw.inc (needs de
// objetivos y de imagenes de los conjuntos, pagados por el hilo GPU al empalmar).
//
// Worker (Weave::OffGpuThread()): los objetivos y las texturas se buscan SIN crear (TextureCache::WeavePeekView); lo
// que FindTexture/FindRenderTarget/FindDepthTarget, Image::Transit y NoteBindlessStateChange harian en la imagen
// compartida se apunta en la lista de la parcela, en orden. El enlace del draw (Image::Binding) es del worker.
// Hilo GPU, al empalmar y ANTES de reproducir lo grabado: WeavePayImageDebts comprueba lo que el worker dio por hecho
// y paga cada deuda con la llamada real, en orden. False: la parcela no se acepta (la traduce el hilo GPU).
// Solo con KYTY_WEAVE (apagado-identico.sh).

#include "graphics/host_gpu/renderer/cache/textureCache.h"
#include "local/weave-debts.h"

#include <span>
#include <vector>

namespace Libs::Graphics {

class CommandBuffer;

struct WeaveDebtList {
	Weave::Debts::Ledger                 ledger;
	std::vector<TextureCache::ImageDesc> descs; // las de Texture/Color/Depth (Entry::desc)
	// wolv-weave-d: cada FindImage del worker (lo que busco y la imagen que le dio FindImageNoCreate). Al empalmar, si
	// alguna imagen de la parcela tuvo altas/bajas encima (StillResolvedExact falso: "imagen-registrada"), el hilo GPU
	// repite TODAS estas busquedas sin crear (la misma busqueda, como CheckBuffers con los buferes): si cada una da la
	// misma imagen, FindImage daria hoy lo mismo en cada draw de la parcela y la parcela vale.
	struct Lookup {
		TextureCache::ImageDesc desc;
		bool                    exact     = false;
		bool                    off_range = false; // la busqueda iba a otro rango que el de su imagen (stencil)
		ImageId                 id {};
	};
	std::vector<Lookup>  lookups;
	std::vector<ImageId> linked; // imagenes que no salen de una busqueda: la de profundidad de una lectura de stencil
	void                 Clear() noexcept {
		ledger.Clear();
		descs.clear();
		lookups.clear();
		linked.clear();
	}
};

// --- Worker ---
// La lista del hilo mientras traduce una parcela (null: ninguna; una deuda sin lista corta el draw).
void WeaveBeginDebts(WeaveDebtList* list) noexcept;
// El siguiente draw de la parcela (su numero en las deudas). El enlace del worker empieza vacio en cada parcela y lo
// vacia ResetBindings, como en el hilo GPU.
void WeaveNextDraw() noexcept;
// FindTexture de un worker: la vista que ya existe y su deuda; si no, Weave::Refuse con el motivo.
[[nodiscard]] vk::ImageView WeaveFindTexture(TextureCache& cache, ImageId id, const TextureCache::ImageDesc& desc);
// FindRenderTarget (depth false) / FindDepthTarget (depth true) de un worker: igual; `meta_address` (0: sin HTile)
// y `meta_slice`: el estado HTile que el worker dio por hecho (entrada y capa sin limpiar), comprobado al pagar.
[[nodiscard]] vk::ImageView WeaveFindTarget(TextureCache& cache, ImageId id, const TextureCache::ImageDesc& desc,
                                            bool depth, TextureCache::WeavePeek& peek, uint64_t meta_address = 0,
                                            uint32_t meta_slice = 0);
// wolv-weave-d: un FindImage de un worker que encontro `id` (en la lista de la parcela; sin lista, nada).
void WeaveNoteImageLookup(const TextureCache::ImageDesc& desc, bool exact_format, ImageId id, bool off_range);
// wolv-weave-d: una imagen a la que el worker llego sin FindImage (depth_id de la imagen de un stencil).
void WeaveNoteImageLink(ImageId id);
// La disposicion en la que la ultima transicion apuntada deja la imagen (lo que el hilo GPU leeria de
// backing.state.layout tras Transit); el pago comprueba que quedo asi.
[[nodiscard]] vk::ImageLayout WeaveBoundLayout(const Image& image);
// ResetBindings de un worker: las notas de bindless de los objetivos y el enlace del draw vaciado.
void WeaveResetBindings(std::span<const ImageId> bound);

// --- Hilo GPU, al empalmar ---
[[nodiscard]] bool WeavePayImageDebts(TextureCache& cache, CommandBuffer& buffer, const WeaveDebtList& list,
                                      const char*& why);

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_WEAVEIMAGEDEBTS_H_
