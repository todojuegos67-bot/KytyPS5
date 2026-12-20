#pragma once
// wolv-weave-d: "imagen-registrada" sin tirar la parcela. Hasta ahora el empalme la rechazaba en cuanto una imagen de la
// parcela tenia cualquier alta o baja encima desde que empezo el worker (StillResolvedExact), aunque FindImage siguiera
// dando la misma imagen (47 % de los rechazos en el log de c7feed22a). Aqui, como CheckBuffers con los buferes, el hilo
// GPU repite la misma busqueda sin crear (TextureCache::WeaveStillFinds = FindImageNoCreate) de CADA FindImage que hizo
// el worker: si todas dan la misma imagen, cada draw de la parcela encontraria hoy lo mismo (entre el empalme y sus draws
// el hilo GPU no registra imagenes: solo recorre registros y paga oclusion/CompleteDraw).
// Reglas (Decide):
//  - Sin imagenes con altas encima: solo se repiten las busquedas a OTRO rango que el de su imagen (la lectura del stencil
//    por su imagen de profundidad: StillResolvedExact de la imagen no ve una alta sobre el rango del stencil).
//  - Con alguna: cada una debe haber salido de una busqueda apuntada (si no, no se sabe de donde vino: rechazo) y no
//    haber llegado por otra via (la imagen de profundidad de una lectura de stencil, depth_id: rechazo), y TODAS las
//    busquedas se repiten.
// Busquedas iguales (los mismos bytes) se repiten una vez. Sin dependencias del emulador: tools/weave-d/sim-reresolve usa
// este mismo texto.

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace Weave::ReResolve {

struct Stats {
	uint64_t parcels_rescued = 0; // con altas encima y todas las busquedas iguales: la parcela sigue
	uint64_t not_covered     = 0; // una imagen con altas encima sin busqueda apuntada
	uint64_t other_image     = 0; // una busqueda da hoy otra imagen (o ninguna)
	uint64_t off_range_fail  = 0; // una busqueda a otro rango cambio (sin imagenes con altas encima)
	uint64_t lookups_redone  = 0;
};

// `lookups`: las del worker (Lookup con .desc, .exact, .id, trivialmente copiables); `failed`: las imagenes con altas
// encima. StillFinds(lookup) -> bool, OffRange(lookup) -> bool, SameId(a, b) -> bool, Linked(id) -> bool (llego por
// otra via). Null si la parcela vale.
template <class Lookup, class Id, class StillFinds, class OffRange, class SameId, class Linked>
[[nodiscard]] const char* Decide(const std::vector<Lookup>& lookups, const std::vector<Id>& failed,
                                 std::vector<const Lookup*>& scratch, StillFinds&& still_finds, OffRange&& off_range,
                                 SameId&& same_id, Linked&& linked, Stats& stats) {
	scratch.clear();
	for (const auto& l: lookups) scratch.push_back(&l);
	// Una vez cada busqueda (los mismos bytes: desc, exact, id).
	const auto less = [](const Lookup* a, const Lookup* b) { return std::memcmp(a, b, sizeof(Lookup)) < 0; };
	const auto same = [](const Lookup* a, const Lookup* b) { return std::memcmp(a, b, sizeof(Lookup)) == 0; };
	std::sort(scratch.begin(), scratch.end(), less);
	scratch.erase(std::unique(scratch.begin(), scratch.end(), same), scratch.end());
	if (failed.empty()) {
		for (const Lookup* l: scratch) {
			if (!off_range(*l)) continue;
			stats.lookups_redone++;
			if (!still_finds(*l)) {
				stats.off_range_fail++;
				return "imagen-registrada-otro-rango";
			}
		}
		return nullptr;
	}
	for (const auto& id: failed) {
		if (linked(id)) {
			stats.not_covered++;
			return "imagen-registrada";
		}
		bool covered = false;
		for (const Lookup* l: scratch)
			if (same_id(l->id, id)) {
				covered = true;
				break;
			}
		if (!covered) {
			stats.not_covered++;
			return "imagen-registrada";
		}
	}
	for (const Lookup* l: scratch) {
		stats.lookups_redone++;
		if (!still_finds(*l)) {
			stats.other_image++;
			return "imagen-registrada";
		}
	}
	stats.parcels_rescued++;
	return nullptr;
}

} // namespace Weave::ReResolve
