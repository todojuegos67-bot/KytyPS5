#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_SEGMENTOS_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_SEGMENTOS_H_
// (kyty-base-multihilo, paso 5b.3) Materializacion por segmentos: las dos reglas que encontro la simulacion del sondeo
// (docs/DISENO-MULTIHILO.md §16), en codigo comun para la simulacion (tests/MtSondeoSim.cpp) y el backend Kyty.
//  1. Cada segmento (secundario) se valida draw a draw y se EJECUTA (transiciones previas de su PlanLayouts + el
//     secundario) en cuanto su ultima draw valida, ANTES de devolver el control: la M de un corte o de una draw en serie,
//     que el orquestador hace despues, nunca va antes que lo ya grabado.
//  2. `valida(seg, draw, primera)` recibe si la draw es la primera de su segmento: la M de un acierto que ESCRIBE la
//     imagen (TextureCache::MtEscribeAlMaterializar) solo se permite en la primera; si no, se descarta desde esa draw
//     (el resto del trozo se re-traduce en un segmento nuevo, donde esa draw sera la primera).
// Al descartar desde una draw: sus grabaciones, sus aciertos (Ctx) y sus efectos de layout se van, y la parte valida del
// segmento se ejecuta.
// Requisitos: Salida::segs (vector de Segmento); Segmento::{draws (vector con .elem), mat, hecho, layouts
// (TexMt::PlanLayouts), ctx (Trad::Ctx)}.
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace Libs::Graphics::Mt::Segmentos {

// Devuelve el elemento desde el que se descarto, o SIZE_MAX si todo valio. `ejecutar_ya` = false SOLO para el control
// de la simulacion (todo se ejecutaria al unir: la M de un corte quedaria antes de lo ya grabado).
template <class Salida, class Valida, class Ejecuta>
size_t Materializar(Salida& out, Valida&& valida, Ejecuta&& ejecuta, bool ejecutar_ya = true) {
	for (size_t si = 0; si < out.segs.size(); ++si) {
		auto& s = out.segs[si];
		if (s.hecho) continue;
		for (; s.mat < s.draws.size(); ++s.mat) {
			if (valida(s, s.draws[s.mat], s.mat == 0)) continue;
			const size_t elem = s.draws[s.mat].elem;
			s.draws.resize(s.mat);
			s.layouts.DescartarDesde(elem);
			std::erase_if(s.ctx.buferes, [&](const auto& b) { return b.first >= elem; });
			std::erase_if(s.ctx.imagenes, [&](const auto& t) { return t.first >= elem; });
			out.segs.resize(si + 1);
			if (ejecutar_ya) ejecuta(s);
			return elem;
		}
		if (ejecutar_ya) ejecuta(s);
	}
	return SIZE_MAX;
}

} // namespace Libs::Graphics::Mt::Segmentos

#endif
