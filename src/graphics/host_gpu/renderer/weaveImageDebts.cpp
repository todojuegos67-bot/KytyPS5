// wolv-weave-b (2f-b): weaveImageDebts.h. Copiado/adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, GPL-2),
// weave-draw.inc (needs) y weave-turn.inc (el turno del hilo GPU las paga antes de empalmar).
//
// Se compila con excepciones (CMakeLists.txt): WeaveFindTexture/WeaveFindTarget lanzan Weave::Refused.

#include "graphics/host_gpu/renderer/weaveImageDebts.h"

#include "common/assert.h"
#include "graphics/host_gpu/renderer/commandRecorder.h"
#include "graphics/host_gpu/renderer/render.h"

#include <bit>
#include <optional>

namespace Libs::Graphics {

namespace {

namespace Debts = Weave::Debts;

thread_local WeaveDebtList*                       t_debts = nullptr;
thread_local Debts::BindingOverlay<ImageBinding> t_overlay;

[[nodiscard]] uint64_t ViewBits(vk::ImageView view) noexcept {
	return std::bit_cast<uint64_t>(static_cast<VkImageView>(view));
}

[[nodiscard]] uint64_t KeyOf(const Image& image) noexcept {
	return Debts::Key(image.self_id.index, image.self_id.generation);
}

// Lo que la busqueda real pide a la imagen (FindTexture/FindRenderTarget/FindDepthTarget salen con EXIT si no): el
// mismo texto que WeavePeekView, en el hilo GPU (binding es el del hilo GPU: vacio entre draws).
[[nodiscard]] bool StillAcquirable(const Image& image, Debts::Kind kind) noexcept {
	const bool empty = image.info.data.Empty();
	if (image.binding.needs_rebind) return false;
	switch (kind) {
		case Debts::Kind::Texture: return empty || (image.registered && !image.depth_id);
		case Debts::Kind::Color: return !((!image.registered && !empty) || image.depth_id);
		case Debts::Kind::Depth: return image.registered && !image.depth_id;
		default: return true;
	}
}

} // namespace

// --- Worker ---

void WeaveBeginDebts(WeaveDebtList* list) noexcept {
	t_debts = list;
	if (list != nullptr) list->Clear();
	t_overlay.Clear();
}

void WeaveNextDraw() noexcept {
	// (El enlace no se vacia aqui: como en el hilo GPU, lo vacia ResetBindings al acabar cada draw.)
	if (t_debts != nullptr) t_debts->ledger.NextDraw();
}

ImageBinding& WeaveBindingOf(const Image& image) {
	return t_overlay.Get(KeyOf(image));
}

bool WeaveNoteTransit(const Image& image, vk::ImageLayout layout, vk::AccessFlags2 access,
                      const std::optional<ImageSubresourceRange>& range, bool guest_scope, bool repeat_guest) {
	if (t_debts == nullptr) {
		Weave::Distrust("transicion-sin-deudas");
		return false;
	}
	constexpr auto writes =
	    vk::AccessFlagBits2::eTransferWrite | vk::AccessFlagBits2::eShaderWrite | vk::AccessFlagBits2::eMemoryWrite;
	Debts::Range r;
	if (range) {
		r = Debts::Range {range->base_level, range->level_count, range->base_layer, range->layer_count, false};
	}
	bool        in_place = false, barrier = false;
	const char* reason   = t_debts->ledger.NoteTransit(
        image.self_id.index, image.self_id.generation, static_cast<uint32_t>(layout),
        static_cast<uint64_t>(static_cast<VkFlags64>(access)), r, static_cast<bool>(access & writes), guest_scope,
        repeat_guest, std::bit_cast<uint64_t>(static_cast<VkImage>(image.backing.image)), &in_place, &barrier);
	if (reason != nullptr) {
		Weave::Distrust(reason); // (la transicion no se apunta; la parcela no se aceptara)
		return false;
	}
	return in_place && barrier;
}

void WeaveNoteBindless(const Image& image) {
	if (t_debts == nullptr) {
		Weave::Distrust("bindless-sin-deudas");
		return;
	}
	t_debts->ledger.NoteAcquire(Debts::Kind::Bindless, image.self_id.index, image.self_id.generation, 0, 0);
}

void WeaveNoteImageLookup(const TextureCache::ImageDesc& desc, bool exact_format, ImageId id, bool off_range) {
	if (t_debts != nullptr) t_debts->lookups.push_back({desc, exact_format, off_range, id});
}

void WeaveNoteImageLink(ImageId id) {
	if (t_debts != nullptr) t_debts->linked.push_back(id);
}

vk::ImageLayout WeaveBoundLayout(const Image& image) {
	uint32_t layout = 0;
	if (t_debts == nullptr || !t_debts->ledger.ReadLayout(image.self_id.index, image.self_id.generation, layout)) {
		Weave::Distrust("disposicion-sin-transicion");
		return vk::ImageLayout::eGeneral;
	}
	return static_cast<vk::ImageLayout>(layout);
}

void WeaveResetBindings(std::span<const ImageId> bound) {
	// (Como ResetBindings del hilo GPU: cada imagen enlazada se vacia en el bucle; una que esta dos veces en la lista
	// solo da su nota la primera.)
	for (const auto id: bound) {
		auto* binding = t_overlay.Find(Debts::Key(id.index, id.generation));
		if (binding == nullptr) continue;
		if (binding->is_target) {
			if (t_debts == nullptr) Weave::Distrust("bindless-sin-deudas");
			else t_debts->ledger.NoteAcquire(Debts::Kind::Bindless, id.index, id.generation, 0, 0);
		}
		*binding = {};
	}
	t_overlay.Clear();
}

vk::ImageView WeaveFindTexture(TextureCache& cache, ImageId id, const TextureCache::ImageDesc& desc) {
	if (t_debts == nullptr) Weave::Refuse("textura-sin-deudas");
	TextureCache::WeavePeek peek;
	const char*             miss = nullptr;
	const auto              view = cache.WeavePeekView(id, desc, 0, peek, miss);
	if (view == nullptr) Weave::Refuse(miss);
	t_debts->descs.push_back(desc);
	t_debts->ledger.NoteAcquire(Debts::Kind::Texture, id.index, id.generation, ViewBits(view),
	                            static_cast<uint32_t>(t_debts->descs.size() - 1));
	return view;
}

vk::ImageView WeaveFindTarget(TextureCache& cache, ImageId id, const TextureCache::ImageDesc& desc, bool depth,
                              TextureCache::WeavePeek& peek, uint64_t meta_address, uint32_t meta_slice) {
	if (t_debts == nullptr) Weave::Refuse("objetivo-sin-deudas");
	const char* miss = nullptr;
	const auto  view = cache.WeavePeekView(id, desc, depth ? 2u : 1u, peek, miss);
	if (view == nullptr) Weave::Refuse(miss);
	t_debts->descs.push_back(desc);
	t_debts->ledger.NoteAcquire(depth ? Debts::Kind::Depth : Debts::Kind::Color, id.index, id.generation,
	                            ViewBits(view), static_cast<uint32_t>(t_debts->descs.size() - 1), meta_address,
	                            meta_slice);
	return view;
}

// --- Hilo GPU ---

bool WeavePayImageDebts(TextureCache& cache, CommandBuffer& buffer, const WeaveDebtList& list, const char*& why) {
	EXIT_IF(Weave::OffGpuThread());
	why                 = nullptr;
	const auto& entries = list.ledger.Entries();
	// 1. Lo que el worker dio por hecho, sin tocar nada: si algo cambio, nada se paga.
	// (18/12 c) Una imagen con barreras en su sitio: solo como almacenamiento en la parcela, y la misma VkImage.
	if (const char* reads = list.ledger.InPlaceReads([&](uint32_t desc) {
		    return desc < list.descs.size() && list.descs[desc].type == TextureCache::BindingType::Storage;
	    });
	    reads != nullptr)
		return why = reads, false;
	for (const auto& e: entries) {
		const ImageId id {e.index, e.generation};
		const auto*   image = cache.TryGetImage(id);
		if (image == nullptr) return why = "imagen-ya-no-esta", false;
		if (e.kind == Debts::Kind::Transit && e.handle != 0 &&
		    std::bit_cast<uint64_t>(static_cast<VkImage>(image->backing.image)) != e.handle)
			return why = "imagen-otra-memoria", false;
		if (e.kind == Debts::Kind::Texture || e.kind == Debts::Kind::Color || e.kind == Debts::Kind::Depth) {
			if (e.desc >= list.descs.size()) return why = "deuda-rota", false;
			if (!StillAcquirable(*image, e.kind)) return why = "objetivo-cambiado", false;
			if (e.kind == Debts::Kind::Texture && TextureCache::WeaveSparseReach(*image, list.descs[e.desc]))
				return why = "textura-dispersa", false;
			if (ViewBits(image->FindViewNoCreate(list.descs[e.desc].view_info)) != e.view)
				return why = "vista-cambiada", false;
		}
		if (e.kind == Debts::Kind::Depth && e.meta_address != 0) {
			bool exists = false;
			if (cache.WeaveMetaCleared(e.meta_address, e.meta_slice, exists) || !exists)
				return why = "htile-cambiado", false;
		}
	}
	// 2. Cada deuda con la llamada real, en el orden en que un solo hilo la habria hecho.
	for (const auto& e: entries) {
		const ImageId id {e.index, e.generation};
		switch (e.kind) {
			case Debts::Kind::Texture:
				if (ViewBits(cache.FindTexture(id, list.descs[e.desc])) != e.view) return why = "vista-cambiada", false;
				break;
			case Debts::Kind::Color:
				if (ViewBits(cache.FindRenderTarget(id, list.descs[e.desc])) != e.view)
					return why = "vista-cambiada", false;
				break;
			case Debts::Kind::Depth:
				if (ViewBits(cache.FindDepthTarget(id, list.descs[e.desc])) != e.view)
					return why = "vista-cambiada", false;
				break;
			case Debts::Kind::Transit: {
				auto& image = cache.GetImage(id);
				if (e.in_place) {
					// (18/12 c) Su barrera ya esta en lo grabado, en su sitio; el estado que deja es el de la primera.
					if (e.layout_read && image.backing.state.layout != static_cast<vk::ImageLayout>(e.layout))
						return why = "disposicion-distinta", false;
					break;
				}
				std::optional<Image::GuestTransitScope> scope;
				if (e.guest) scope.emplace();
				std::optional<ImageSubresourceRange> range;
				if (!e.range.whole) {
					range = ImageSubresourceRange {e.range.base_level, e.range.level_count, e.range.base_layer,
					                               e.range.layer_count};
				}
				image.Transit(static_cast<vk::ImageLayout>(e.layout),
				              vk::AccessFlags2 {static_cast<VkFlags64>(e.access)}, range, buffer.Recorder());
				if (e.layout_read && image.backing.state.layout != static_cast<vk::ImageLayout>(e.layout))
					return why = "disposicion-distinta", false;
				break;
			}
			case Debts::Kind::Bindless: NoteBindlessStateChange(cache.GetImage(id)); break;
		}
	}
	return true;
}

} // namespace Libs::Graphics
