#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_ESPECIALDESTINOS_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_ESPECIALDESTINOS_H_
// (kyty-base-multihilo, revision I3) Grupo 2 por destino del extractor (ExecutePreparedDraw), UNA sola implementacion:
// la usan ExtractorKyty::Fuente::EspecialDestinos (extractorKyty.cpp) y la simulacion tests/ExtractorKytySim.cpp.
//  - pase de flip (FlipSlot -> UpscaleComposite/BeforeFlipDraw; AfterDraw): destino de color que solapa un flip publicado
//    (mt/flips.h). Todos los destinos con la misma epoca: si un flip se publica entre dos lecturas, se vuelve a mirar
//    (nada de cortar "por si acaso"); la M descarta si la epoca del plan ya no es la actual;
//  - particulas RT (BeforeSceneDraw): la condicion de "particula" de frame-gen.cpp con los registros, sin `taken` (una vez
//    por fotograma: superconjunto); con el censo de depuracion, toda draw de color; con VS fijados: EspecialProgramas.
// Generico: `P` (Extractor::Plan<F>: num_colores, con_prof, epoca_flips), `M` (modos: rt_particulas, rt_part_censo,
// rt_part_fijados, rt_part_anyprof), `Dir(i, dir, tam)` (rango del destino de color i) y `Part()` -> DatosParticula
// (registros de mezcla del destino 0 y de profundidad; solo se llama si hace falta).
#include "graphics/guest_gpu/mt/extractor.h"
#include "graphics/guest_gpu/mt/flips.h"
#include "graphics/guest_gpu/mt/mtTrad.h"

#include <cstdint>

namespace Libs::Graphics::Mt::Extractor {

struct DatosParticula {
	bool mezcla   = false; // GetBlendControl(colores[0].target_slot).enable
	bool z_enable = false; // GetDepthControl().z_enable
	bool z_write  = false; // GetDepthControl().z_write_enable
};

template <class P, class M, class Dir, class Part>
[[nodiscard]] inline Trad::Motivo EspecialDestinos(const Entrada& e, P& p, const M& modos, Dir&& dir, Part&& part,
                                                   const Flips::Tabla& flips = Flips::G(),
                                                   bool control_flip_no_corta = false) {
	using Trad::Motivo;
	for (bool estable = false; !estable;) {
		p.epoca_flips = Flips::Epoca(flips);
		estable       = true;
		for (uint32_t i = 0; i < p.num_colores && estable; ++i) {
			uint64_t epoca = 0, d = 0, t = 0;
			dir(i, d, t);
			if (Flips::Solapa(d, t, epoca, flips) && !control_flip_no_corta) return Motivo::PaseNativo;
			estable = epoca == p.epoca_flips;
		}
	}
	if (modos.rt_particulas && p.num_colores > 0) {
		if (modos.rt_part_censo) return Motivo::PaseNativo;
		if (!modos.rt_part_fijados) {
			const DatosParticula r          = part();
			const bool           depth_test  = p.con_prof && r.z_enable;
			const bool           depth_write = p.con_prof && r.z_write;
			const bool           full_screen = !e.indirecta && e.gpu_args == 0 && e.cuenta <= 6 && e.instancias <= 1;
			if (r.mezcla && !depth_write && (depth_test || modos.rt_part_anyprof) && !full_screen) return Motivo::PaseNativo;
		}
	}
	return Motivo::Ninguno;
}

} // namespace Libs::Graphics::Mt::Extractor

#endif
