#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_IMAGE_BARRIERDECISION_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_IMAGE_BARRIERDECISION_H_
// (mt PROHIBIDO GRABAR, docs/DISENO-MULTIHILO.md §24) La decision de barrera de Image::GetBarriers, pura: sin efectos,
// sin contadores, sin cerrojo, sin epoch. GetBarriers la usa tal cual (y cuenta P7 con lo que devuelve), asi que con
// KYTY_MT=0 el comportamiento es el mismo (tests/BarreraPuraCheck.py: cuerpo reconstruido == original).
// Plantillas sobre el tipo de estado y de mascaras: la simulacion (tests/BarreraPuraSim.cpp) la usa sin Vulkan.
#include <cstdint>

namespace Libs::Graphics::BarrierDecision {

// Lo que GetBarriers lee del hilo y de la imagen para decidir (leido una vez; todo lo escribe este mismo hilo).
struct Ctx {
	bool     guest          = false;      // g_transit_group != 0
	uint64_t cur_group      = 0;          // g_transit_group
	bool     raw            = false;      // KYTY_DRAW_READ_AFTER_WRITE en esta transicion
	bool     dedupe         = false;      // DedupeTransitGroups()
	bool     precise        = false;      // P7::PreciseBarriers()
	bool     spec           = false;      // entry != nullptr (estado de una especulacion)
	bool     partial        = false;      // la transicion es de una parte de la imagen
	uint64_t transit_writes = UINT64_MAX; // Image::transit_writes
};

// La respuesta de in_place y lo que GetBarriers cuenta con ella (P7: DedupeDrops, StageUncovered, DedupeUnproven,
// PreciseAdded).
struct InPlace {
	bool evaluated = false; // paso las salidas tempranas (layout/acceso iguales y repeticion justificada)
	bool in        = false;
	bool by_dedupe = false;
	bool uncovered = false;
	bool unproven  = false;
};

// in_place: el estado ya esta en el layout y acceso destino y la repeticion no necesita barrera. `now` solo se llama si
// la repeticion se justifica por dedupe (como antes).
template <class State, class Layout, class Access, class Stage, class Cover, class Now>
[[nodiscard]] InPlace EvalInPlace(const State& state, uint64_t group, Layout destination_layout, Access destination_access,
                                  Stage destination_stage, Access write_access, const Ctx& c, Cover&& cover, Now&& now) {
	InPlace r {};
	if (state.layout != destination_layout || state.access_mask != destination_access) return r;
	const bool repeated_write = static_cast<bool>(state.access_mask & write_access);
	const bool by_guest       = !repeated_write || (c.guest && state.guest && !c.raw);
	const bool by_dedupe      = !by_guest && !c.raw && c.dedupe && c.cur_group != 0 && group == c.cur_group;
	if (!by_guest && !by_dedupe) return r;
	r.evaluated        = true;
	r.by_dedupe        = by_dedupe;
	r.uncovered        = !cover(state.pl_stage, destination_stage);
	const uint64_t n   = by_dedupe ? now() : 0;
	r.unproven         = by_dedupe && !(!c.spec && !c.partial && n != UINT64_MAX && c.transit_writes == n);
	r.in               = !(c.precise && (r.uncovered || r.unproven));
	return r;
}

// La via rapida de una parte en solo lectura: la imagen entera y cada subrecurso de la parte ya en layout y acceso.
// (Sin las condiciones `entry == nullptr && partial && !write`: las pone el llamante.)
template <class State, class Subs, class Layout, class Access, class Stage, class Cover>
[[nodiscard]] bool PartialReadInPlace(const State& whole, const Subs& subs, uint32_t layers, uint32_t base_level,
                                      uint32_t level_count, uint32_t base_layer, uint32_t layer_count,
                                      Layout destination_layout, Access destination_access, Stage destination_stage,
                                      bool precise, Cover&& cover) {
	if (!(whole.layout == destination_layout && whole.access_mask == destination_access &&
	      (!precise || cover(whole.pl_stage, destination_stage))))
		return false;
	bool all = true;
	for (uint32_t level = base_level; all && !subs.empty() && level < base_level + level_count; ++level)
		for (uint32_t layer = base_layer; layer < base_layer + layer_count; ++layer) {
			const auto index = level * layers + layer;
			if (index >= subs.size() || subs[index].layout != destination_layout ||
			    subs[index].access_mask != destination_access ||
			    (precise && !cover(subs[index].pl_stage, destination_stage))) {
				all = false;
				break;
			}
		}
	return all;
}

// La consulta completa y conservadora (sin especulacion ni mem_alias: esos dicen "barrera" antes de llegar aqui).
// true = GetBarriers podria grabar una barrera o cambiar estado (cerrojo, epoch, estado, grupo, transit_writes).
// false = GetBarriers sale por una de sus dos vias rapidas: sin barrera y sin tocar el estado de la imagen.
template <class State, class Subs, class Layout, class Access, class Stage, class Cover, class Now>
[[nodiscard]] bool NeedsBarrier(const State& whole, const Subs& subs, uint64_t group, uint32_t layers, uint32_t base_level,
                                uint32_t level_count, uint32_t base_layer, uint32_t layer_count, Layout destination_layout,
                                Access destination_access, Stage destination_stage, Access write_access, const Ctx& c,
                                Cover&& cover, Now&& now) {
	if (c.spec) return true;
	if (!c.partial && subs.empty() &&
	    EvalInPlace(whole, group, destination_layout, destination_access, destination_stage, write_access, c, cover, now).in)
		return false;
	if (c.partial && !static_cast<bool>(destination_access & write_access) &&
	    PartialReadInPlace(whole, subs, layers, base_level, level_count, base_layer, layer_count, destination_layout,
	                       destination_access, destination_stage, c.precise, cover))
		return false;
	return true;
}

} // namespace Libs::Graphics::BarrierDecision

#endif /* EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_IMAGE_BARRIERDECISION_H_ */
