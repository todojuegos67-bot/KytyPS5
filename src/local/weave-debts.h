#pragma once
// wolv-weave-b (2f-b): lo que un worker del weave NO hace en el estado compartido de las imagenes y DEBE el hilo GPU al
// empalmar (weaveImageDebts.cpp), y los recursos que cada worker tiene para el solo (un monton de conjuntos de
// descriptores y un anillo de subida por "losa", weave-draw.cpp). Sin Vulkan: la simulacion (tools/weave-b/sim-deudas)
// compila este texto tal cual.
// Copiado/adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, GPL-2): weave-draw.inc (needs: "the GPU thread's
// turn does it at the stretch's first draw (a set's validation, a draw state's targets...)"; "a range of an image at a
// layout and access, as a target or a set's image: ... one overlapping it at another layout breaks the strand") y el
// anillo por worker de weave.h (RingBytes, SlabBytes: "the slab a parcel takes of it").
//
// Regla de las deudas (por que pagarlas todas ANTES de reproducir lo grabado da lo mismo que un solo hilo):
// - Cada uso de una imagen en la parcela (objetivo de color, de profundidad, textura, transicion) se apunta en orden.
// - Una imagen se usa en UNA sola disposicion y UN solo acceso en toda la parcela, y sin escrituras de shader ni de
//   copia (Image::GetBarriers pone barrera en cada uso repetido con ShaderWrite/TransferWrite/MemoryWrite). Con eso, en
//   un solo hilo solo la PRIMERA transicion de cada subrecurso pone barrera y las siguientes no ponen nada: hechas todas
//   al principio dejan el mismo estado y ninguna barrera entre draws se pierde. Si no se cumple: la parcela se
//   desconfia ("imagen-dos-estados", "imagen-escrita").
//   (17/12) Excepcion: escritura de shader (general, lectura/escritura de shader) con todas sus transiciones en UN draw.
// - Lo que el worker dio por hecho (la vista, la disposicion que escribio en un descriptor, el estado HTile) se
//   comprueba al pagar; si no coincide, la parcela no se acepta y la traduce el hilo GPU (nada se rompe).

#include <atomic>
#include <cstdint>
#include <utility>
#include <vector>

namespace Weave::Debts {

// Subrecursos de una vista (whole: la imagen entera, como Transit sin rango).
struct Range {
	uint32_t base_level = 0, level_count = 0, base_layer = 0, layer_count = 0;
	bool     whole      = true;
};

enum class Kind : uint8_t {
	Texture,  // TextureCache::FindTexture (muestreada)
	Color,    // TextureCache::FindRenderTarget
	Depth,    // TextureCache::FindDepthTarget (+ HTile: meta_address, meta_slice; meta_cleared el que vio el worker)
	Transit,  // Image::Transit
	Bindless, // NoteBindlessStateChange (BindRenderTarget/ResetBindings de un objetivo)
};

struct Entry {
	Kind     kind       = Kind::Transit;
	uint32_t index      = 0; // ImageId
	uint32_t generation = 0;
	uint32_t draw       = 0;     // el draw de la parcela (orden)
	uint32_t layout     = 0;     // Transit: vk::ImageLayout
	uint64_t access     = 0;     // Transit: vk::AccessFlags2
	Range    range;              // Transit
	bool     layout_read = false; // Transit: el worker escribio esta disposicion en un descriptor (se comprueba)
	bool     guest       = false; // Transit: hecha dentro de un Image::GuestTransitScope (el pago la hace igual)
	uint64_t view        = 0;     // Texture/Color/Depth: la vista que dio la busqueda sin crear (VkImageView)
	uint32_t desc        = 0;     // Texture/Color/Depth: indice de la descripcion (ImageDesc) en la lista del llamador
	uint64_t meta_address = 0;    // Depth con HTile
	uint32_t meta_slice   = 0;
	bool     in_place     = false; // (18/12 c) Transit: no se paga; el worker grabo su barrera en su sitio
	uint64_t handle       = 0;     // (18/12 c) Transit: la VkImage que vio el worker (se comprueba al pagar)
};

[[nodiscard]] constexpr uint64_t Key(uint32_t index, uint32_t generation) noexcept {
	return (static_cast<uint64_t>(generation) << 32u) | index;
}

// Las deudas de imagen de una parcela, en orden, y el estado (disposicion, acceso) de cada imagen en la parcela.
class Ledger {
public:
	void Clear() noexcept {
		m_entries.clear();
		m_states.clear();
		m_draw = 0;
	}
	void NextDraw() noexcept { m_draw++; }
	[[nodiscard]] uint32_t Draw() const noexcept { return m_draw; }

	// Una transicion: null si se apunta; si no, el motivo para desconfiar la parcela. `writes`: el acceso tiene
	// escrituras que Image::GetBarriers repite en cada uso (ShaderWrite, TransferWrite, MemoryWrite).
	// (18/12 c) `repeat_guest`: la escritura repetida no pone barrera (KYTY_GUEST_STORAGE_REPEAT dentro de un
	// GuestTransitScope: t_guest_transit). `handle`: la VkImage que vio el worker. `in_place` (salida): la transicion es
	// de un draw posterior al primero de la imagen; no se paga al empalmar: su barrera (si `barrier`) la graba el worker
	// en su sitio, como Image::GetBarriers en un solo hilo.
	[[nodiscard]] const char* NoteTransit(uint32_t index, uint32_t generation, uint32_t layout, uint64_t access,
	                                      const Range& range, bool writes, bool guest = false, bool repeat_guest = false,
	                                      uint64_t handle = 0, bool* in_place = nullptr, bool* barrier = nullptr) {
		if (in_place != nullptr) *in_place = false;
		if (barrier != nullptr) *barrier = false;
		// wolv-weave-b (17/12): una escritura de shader (storage) se deja si es SOLO en la disposicion general con
		// lectura/escritura de shader. (17/12) Todas sus transiciones en UN draw: pagadas al principio, su barrera solo
		// adelanta draws que no tocan la imagen.
		// (18/12 c) En VARIOS draws: la primera (y las de su mismo draw) se paga al principio; las de los draws
		// siguientes son "en su sitio": tras la primera, el estado de la imagen es (general, este acceso, su guest) y
		// cada escritura repetida pone en un solo hilo una barrera general->general con ese origen; el worker la graba
		// en su sitio (`barrier`). Exige el mismo rango (los mismos subrecursos con estado conocido) y el mismo guest
		// que la primera, y que nadie la lea por otra via (InPlaceReads, al empalmar).
		if (writes && !(layout == LayoutGeneral && (access & ~(AccessShaderRead | AccessShaderWrite)) == 0))
			return "imagen-escrita";
		const auto key = Key(index, generation);
		for (auto& state: m_states) {
			if (state.key != key) continue;
			if (state.layout != layout || state.access != access) return "imagen-dos-estados";
			bool place = false;
			if (writes && state.draw != m_draw) {
				if (!SameRange(state.range, range) || state.guest != guest || state.repeat_guest != repeat_guest ||
				    state.handle != handle)
					return "imagen-escrita-dos-draws";
				place          = true;
				state.in_place = true;
			}
			if (place) {
				if (in_place != nullptr) *in_place = true;
				if (barrier != nullptr) *barrier = writes && !(repeat_guest && state.repeat_guest);
			}
			return Push(Entry {.kind = Kind::Transit, .index = index, .generation = generation, .draw = m_draw,
			                   .layout = layout, .access = access, .range = range, .guest = guest,
			                   .in_place = place, .handle = handle});
		}
		m_states.push_back(State {key, layout, access, m_draw, range, guest, repeat_guest, handle, false});
		return Push(Entry {.kind = Kind::Transit, .index = index, .generation = generation, .draw = m_draw,
		                   .layout = layout, .access = access, .range = range, .guest = guest, .handle = handle});
	}
	[[nodiscard]] static bool SameRange(const Range& a, const Range& b) noexcept {
		if (a.whole || b.whole) return a.whole == b.whole;
		return a.base_level == b.base_level && a.level_count == b.level_count && a.base_layer == b.base_layer &&
		       a.layer_count == b.layer_count;
	}
	// (18/12 c) Al empalmar: una imagen con transiciones en su sitio no puede usarse por otra via en la parcela (una
	// textura muestreada, un objetivo, bindless): solo como almacenamiento. `storage(desc)`: la descripcion es de
	// almacenamiento. Null si no; si no, el motivo.
	template <typename IsStorage>
	[[nodiscard]] const char* InPlaceReads(IsStorage&& storage) const {
		for (const auto& state: m_states) {
			if (!state.in_place) continue;
			for (const auto& e: m_entries) {
				if (Key(e.index, e.generation) != state.key) continue;
				if (e.kind == Kind::Color || e.kind == Kind::Depth || e.kind == Kind::Bindless)
					return "imagen-escrita-y-leida";
				if (e.kind == Kind::Texture && !storage(e.desc)) return "imagen-escrita-y-leida";
			}
		}
		return nullptr;
	}
	// (Vulkan: VK_IMAGE_LAYOUT_GENERAL, VK_ACCESS_2_SHADER_READ_BIT, VK_ACCESS_2_SHADER_WRITE_BIT.)
	static constexpr uint32_t LayoutGeneral     = 1;
	static constexpr uint64_t AccessShaderRead  = 0x20;
	static constexpr uint64_t AccessShaderWrite = 0x40;
	// Una imagen con transicion de escritura de shader en la parcela.
	[[nodiscard]] bool Written(uint32_t index, uint32_t generation) const noexcept {
		const auto key = Key(index, generation);
		for (const auto& state: m_states)
			if (state.key == key) return (state.access & AccessShaderWrite) != 0;
		return false;
	}
	// La disposicion de la imagen en la parcela (la de su transicion) y la ultima transicion marcada como leida (el
	// pago comprueba que tras pagarla la imagen quedo asi). False: la imagen no tiene transicion en la parcela.
	[[nodiscard]] bool ReadLayout(uint32_t index, uint32_t generation, uint32_t& layout) noexcept {
		const auto key = Key(index, generation);
		for (auto it = m_entries.rbegin(); it != m_entries.rend(); ++it) {
			if (it->kind != Kind::Transit || Key(it->index, it->generation) != key) continue;
			it->layout_read = true;
			layout          = it->layout;
			return true;
		}
		return false;
	}
	// Una busqueda sin crear (Texture/Color/Depth) o una nota de bindless.
	void NoteAcquire(Kind kind, uint32_t index, uint32_t generation, uint64_t view, uint32_t desc,
	                 uint64_t meta_address = 0, uint32_t meta_slice = 0) {
		(void)Push(Entry {.kind = kind, .index = index, .generation = generation, .draw = m_draw, .view = view,
		                  .desc = desc, .meta_address = meta_address, .meta_slice = meta_slice});
	}

	[[nodiscard]] const std::vector<Entry>& Entries() const noexcept { return m_entries; }
	[[nodiscard]] bool                      Empty() const noexcept { return m_entries.empty(); }

private:
	const char* Push(const Entry& entry) {
		m_entries.push_back(entry);
		return nullptr;
	}

	std::vector<Entry>                                           m_entries;
	struct State {
		uint64_t key    = 0;
		uint32_t layout = 0;
		uint64_t access = 0;
		uint32_t draw   = 0; // el draw de su primera transicion
		Range    range;      // (18/12 c) el de su primera transicion
		bool     guest = false, repeat_guest = false;
		uint64_t handle   = 0;
		bool     in_place = false; // tiene transiciones en su sitio
	};
	std::vector<State>                                           m_states; // pocas imagenes por parcela: lineal
	uint32_t                                                     m_draw = 0;
};

// El estado de enlace de un draw (Image::binding: is_bound, is_target...) de las imagenes que toca un worker: suyo, no
// el de la imagen compartida (que el hilo GPU pone y quita en sus propios draws). Empieza vacio en cada parcela (entre
// draws del hilo GPU, ResetBindings deja la imagen asi) y lo vacia ResetBindings del worker, como en el hilo GPU.
template <typename Binding>
class BindingOverlay {
public:
	[[nodiscard]] Binding& Get(uint64_t key) {
		for (auto& [k, binding]: m_items)
			if (k == key) return binding;
		m_items.emplace_back(key, Binding {});
		return m_items.back().second;
	}
	[[nodiscard]] const Binding* Find(uint64_t key) const noexcept {
		for (const auto& [k, binding]: m_items)
			if (k == key) return &binding;
		return nullptr;
	}
	[[nodiscard]] Binding* Find(uint64_t key) noexcept {
		for (auto& [k, binding]: m_items)
			if (k == key) return &binding;
		return nullptr;
	}
	void Clear() noexcept { m_items.clear(); }

private:
	std::vector<std::pair<uint64_t, Binding>> m_items;
};

// Las losas de un worker: cada parcela toma una entera (su monton de conjuntos y su anillo de subida) y la devuelve
// quien libera la parcela, con el tick del envio que la uso (0: no se empalmo; nada grabado se envio). Una losa se
// vuelve a tomar cuando la GPU ha pasado ese tick: entonces su monton se reinicia y su anillo vuelve al principio.
// Take (solo su worker) no espera nunca: sin losa libre, la parcela se desconfia ("losa-ocupada").
template <uint32_t Count>
class Slabs {
public:
	static constexpr uint32_t None = UINT32_MAX;

	template <typename IsFree>
	[[nodiscard]] uint32_t Take(IsFree&& is_free) noexcept {
		for (uint32_t n = 0; n < Count; n++) {
			const uint32_t i = (m_next + n) % Count;
			if (m_busy[i].load(std::memory_order_acquire) != 0) continue;
			if (!is_free(m_tick[i].load(std::memory_order_acquire))) continue;
			m_busy[i].store(1, std::memory_order_relaxed);
			m_next = (i + 1) % Count;
			return i;
		}
		return None;
	}
	// Quien libera la parcela (cualquier hilo): la losa vuelve con el tick que la GPU debe pasar antes de reusarla.
	void Give(uint32_t i, uint64_t tick) noexcept {
		m_tick[i].store(tick, std::memory_order_relaxed);
		m_busy[i].store(0, std::memory_order_release);
	}
	[[nodiscard]] bool Busy(uint32_t i) const noexcept { return m_busy[i].load(std::memory_order_acquire) != 0; }

private:
	std::atomic<uint8_t>  m_busy[Count] {};
	std::atomic<uint64_t> m_tick[Count] {};
	uint32_t              m_next = 0; // solo su worker
};

} // namespace Weave::Debts
