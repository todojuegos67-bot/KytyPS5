#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_EXTRACTOR_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_EXTRACTOR_H_
// (kyty-base-multihilo, paso 5-1b punto 3) Extractor T de una draw (docs/DISENO-MULTIHILO.md §19): compone las piezas T ya
// hechas para una draw normal, indexada (DrawIndex) o no (DrawAuto), en el orden del camino de siempre, y devuelve las
// Sondeo::Necesidades de la draw mas su plan, o un corte con su motivo (mtTrad.h).
//
//  1. Caminos especiales, SOLO con registros y modos (antes de componer nada): F::EspecialRegistros.
//  2. Topologia y reinicio (topologiaDraw.h; el reinicio con indice propio lee la memoria del juego: corte).
//  3. Destinos de color (DecodificaRenderColorTarget) y profundidad (DecodificaRenderDepthTargetMt), pixel shader activo,
//     draw sin destinos ni PS: vacia; grupo 2 por destino (pase de flip, particulas RT): F::EspecialDestinos.
//  4. Programas (PrepareProgramIntoMt + FindProgramMt, en el orden de GetGraphicsPrograms) y lo que solo se sabe con el
//     programa (mesh, escrituras de shader, GDS, BDA, rect-list sin salidas): F::EspecialProgramas.
//  5. Texturas (ResolveTextureDescT) y V# (DecodificaBufer + FullyCommittedMt) por etapa, rangos de vertices
//     (PlanificaRangosVertices) e indices.
//  6. Clave del pipeline (ConstruyeClaveGraficos), emision (desplazamientos) y datos de los ganchos diferidos.
// Nada se apunta en el Ctx ni en ninguna cache: solo se llenan `n` y `p` (transaccional). El sondeo (mt/sondeo.h) va
// despues, con `n`. Generico: la prueba tests/ExtractorKytySim.cpp usa este mismo codigo con dobles; el emulador, con
// mt/extractorKyty.h. Todo lo de F es T (solo lectura, sin cerrojos globales, sin crear, subir, proteger ni transitar).
//
// Requisitos de F (todos const):
//   tipos: Cache (la del sondeo), Color, Prof, Topo, DescTex, Clave, Programas;
//   Trad::Motivo EspecialRegistros(const Entrada&);
//   bool Topologia(const Entrada&, Topo&, bool& reinicio, bool& lee_indices);   // false: sin topologia (vacia)
//   bool SlotColor(uint32_t slot); bool DecodificaColor(Color&, uint32_t slice, uint32_t slot);
//   bool DecodificaProf(Prof&, bool& corte); bool PsActivo();
//   Trad::Motivo EspecialDestinos(const Entrada&, Plan<F>&);   // grupo 2 por destino (flip, particulas RT); pone
//                                                               // plan.epoca_flips
//   Trad::Motivo BuscaProgramas(const Color*, uint32_t, bool ps_activo, Programas&);
//   Trad::Motivo EspecialProgramas(const Entrada&, const Programas&, bool ps_activo, Topo);
//   uint32_t NumTexturas(const Programas&, uint32_t etapa); bool DescTextura(const Programas&, uint32_t, uint32_t, DescTex&,
//            uint32_t& motivo);   // motivo 1: no cubierta, 2: sin publicar (ResolveTextureDescT)
//   uint32_t NumBuferes(const Programas&, uint32_t etapa); Rango VSharp(const Programas&, uint32_t, uint32_t);
//   void RangosVertices(const Programas&, std::vector<Rango>&); uint32_t TamIndice(const Entrada&);
//   bool Comprometida(uint64_t, uint64_t);
//   PetImagen PetColor(const Color&), PetProf(const Prof&), PetTextura(const DescTex&); PetBufer PetBufer(Rango);
//   void ConstruyeClave(const Plan<F>&, Clave&); PetPipeline PetPipe(const Clave&);
//   void Emision(const Entrada&, const Programas&, Emision&); bool AlphaToMask(const Programas&, bool ps_activo);
#include "graphics/guest_gpu/mt/mtTrad.h"
#include "graphics/guest_gpu/mt/sondeo.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Libs::Graphics::Mt::Extractor {

constexpr uint32_t MaxColores = 8; // RENDER_COLOR_ATTACHMENTS_MAX

// Los argumentos de la draw (DrawIndexArgs / DrawAutoArgs), sin leer la memoria del juego.
struct Entrada {
	bool     indexada          = false;
	uint32_t cuenta            = 0; // index_count / vertex_count
	uint32_t instancias        = 0;
	uint32_t primera_instancia = 0;
	int32_t  base_vertex       = 0; // DrawIndex
	uint32_t primer_vertice    = 0; // DrawAuto
	uint64_t dir_indices       = 0;
	uint32_t tipo_indice       = 0; // index_type_and_size tal cual
	bool     indirecta         = false; // offset_source == IndirectArgs
	uint64_t gpu_args          = 0;
	bool     run_directo       = false; // TryDrawIndexRun (emit.direct_run)
	uint32_t slice             = 0; // render_target_slice_offset
};

struct Rango {
	uint64_t dir = 0, tam = 0;
	bool     operator==(const Rango&) const = default;
};

// Lo que ExecutePreparedDraw pone en DrawEmitInfo sin gpu_args ni direct_run (cortados).
struct Emision {
	bool     indexada       = false;
	bool     state_offsets  = false;
	int32_t  vertex_offset  = 0;
	uint32_t first_vertex   = 0;
	uint32_t first_instance = 0;
	bool     operator==(const Emision&) const = default;
};

template <class F>
struct Plan {
	std::array<typename F::Color, MaxColores>              colores {};
	uint32_t                                               num_colores = 0;
	typename F::Prof                                       prof {};
	bool                                                   con_prof  = false;
	bool                                                   ps_activo = false;
	typename F::Programas                                  prog {};
	typename F::Topo                                       topologia {};
	bool                                                   reinicio = false;
	std::array<std::vector<typename F::DescTex>, 2>        texturas; // [0] VS, [1] PS
	std::array<std::vector<Rango>, 2>                      buferes;  // V# por etapa; {0,0}: bufer nulo
	std::vector<Rango>                                     vertices; // rangos unidos, por direccion
	Rango                                                  indices {};
	typename F::Clave                                      clave {};
	Emision                                                emision {};
	bool                                                   alpha_to_mask = false; // gancho ShaderAlphaToMaskNoteDraw
	uint64_t epoca_flips = 0; // (mt/flips.h) la leida al decidir el pase de flip: la M descarta la draw si cambio
	// Orden de Necesidades::imagenes: colores [0, num_colores), profundidad (si con_prof), texturas VS, texturas PS.
	// Orden de Necesidades::buferes: V# no nulos VS, PS, vertices, indices (el de las M del camino de siempre).
	void Limpia() {
		*this = Plan {};
	}
};

// T. Motivo::Ninguno con `n` y `p` llenos, o el motivo del corte (ctx.corte/elem_corte puestos como en el sondeo; nada mas
// cambia en el Ctx).
template <class F, class Ctx>
[[nodiscard]] Trad::Motivo Extraer(const F& f, const Entrada& e, Ctx& ctx, size_t elem,
                                   Sondeo::Necesidades<typename F::Cache>& n, Plan<F>& p) {
	using Trad::Motivo;
	n.Limpia();
	p.Limpia();
	ctx.elem        = elem;
	const auto corta = [&](Motivo m) { return Sondeo::Detalle::Corta(ctx, elem, m); };

	// 1. Caminos especiales: solo registros y modos.
	if (const Motivo m = f.EspecialRegistros(e); m != Motivo::Ninguno) return corta(m);
	// 2. Topologia y reinicio.
	bool lee_indices = false;
	if (!f.Topologia(e, p.topologia, p.reinicio, lee_indices)) return corta(Motivo::DrawVacia);
	if (lee_indices) return corta(Motivo::LecturaIndices);
	// 3. Destinos (PrepareDrawRenderState).
	for (uint32_t slot = 0; slot < MaxColores; ++slot) {
		if (!f.SlotColor(slot)) continue;
		typename F::Color c {};
		if (f.DecodificaColor(c, e.slice, slot)) p.colores[p.num_colores++] = c;
	}
	bool corte_formato = false;
	p.con_prof         = f.DecodificaProf(p.prof, corte_formato);
	if (corte_formato) return corta(Motivo::FormatoSinPublicar);
	p.ps_activo = f.PsActivo();
	if (p.num_colores == 0 && !p.con_prof && !p.ps_activo) return corta(Motivo::DrawVacia);
	if (const Motivo m = f.EspecialDestinos(e, p); m != Motivo::Ninguno) return corta(m);
	// 4. Programas (RefreshShaders) y lo que depende de ellos.
	if (const Motivo m = f.BuscaProgramas(p.colores.data(), p.num_colores, p.ps_activo, p.prog); m != Motivo::Ninguno)
		return corta(m);
	if (const Motivo m = f.EspecialProgramas(e, p.prog, p.ps_activo, p.topologia); m != Motivo::Ninguno) return corta(m);
	// 5. Imagenes y buferes, en el orden de las M del camino de siempre.
	for (uint32_t i = 0; i < p.num_colores; ++i) n.imagenes.push_back(f.PetColor(p.colores[i]));
	if (p.con_prof) n.imagenes.push_back(f.PetProf(p.prof));
	const uint32_t etapas = p.ps_activo ? 2u : 1u;
	for (uint32_t etapa = 0; etapa < etapas; ++etapa) {
		const uint32_t nt = f.NumTexturas(p.prog, etapa);
		p.texturas[etapa].reserve(nt);
		for (uint32_t i = 0; i < nt; ++i) {
			typename F::DescTex d {};
			uint32_t            motivo = 0;
			if (!f.DescTextura(p.prog, etapa, i, d, motivo))
				return corta(motivo == 1 ? Motivo::TexturaNoCubierta : Motivo::TexturaSinPublicar);
			p.texturas[etapa].push_back(d);
			n.imagenes.push_back(f.PetTextura(d));
		}
	}
	for (uint32_t etapa = 0; etapa < etapas; ++etapa) {
		const uint32_t nb = f.NumBuferes(p.prog, etapa);
		p.buferes[etapa].reserve(nb);
		for (uint32_t i = 0; i < nb; ++i) {
			const Rango r = f.VSharp(p.prog, etapa, i);
			if (r.dir == 0 || r.tam == 0) {
				p.buferes[etapa].push_back({});
				continue;
			}
			if (!f.Comprometida(r.dir, r.tam)) return corta(Motivo::MemoriaSinMapa);
			p.buferes[etapa].push_back(r);
			n.buferes.push_back(f.PetBufer(r));
		}
	}
	f.RangosVertices(p.prog, p.vertices);
	for (const Rango& r: p.vertices) {
		if (!f.Comprometida(r.dir, r.tam)) return corta(Motivo::MemoriaSinMapa);
		n.buferes.push_back(f.PetBufer(r));
	}
	if (e.indexada) {
		p.indices = {e.dir_indices, static_cast<uint64_t>(e.cuenta) * f.TamIndice(e)};
		if (p.indices.tam != 0) {
			if (!f.Comprometida(p.indices.dir, p.indices.tam)) return corta(Motivo::MemoriaSinMapa);
			n.buferes.push_back(f.PetBufer(p.indices));
		}
	}
	// 6. Clave, emision y ganchos.
	f.ConstruyeClave(p, p.clave);
	n.pipeline = f.PetPipe(p.clave);
	f.Emision(e, p.prog, p.emision);
	p.alpha_to_mask = f.AlphaToMask(p.prog, p.ps_activo);
	return Motivo::Ninguno;
}

} // namespace Libs::Graphics::Mt::Extractor

#endif
