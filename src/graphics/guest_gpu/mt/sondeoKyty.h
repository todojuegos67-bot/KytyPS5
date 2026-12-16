#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_SONDEOKYTY_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_SONDEOKYTY_H_
// (kyty-base-multihilo, paso 5a) La cache T de Kyty para el sondeo generico (mt/sondeo.h). Solo llamadas T:
//   BufferCache::LookupBufferMh, TextureCache::ResolveImageMt(..., Seccion), PipelineCache::FindComputeMt,
//   MhCopias::CanReadGuestDirect. Nada crea, sube, protege ni transita.
// En este paso nadie lo incluye fuera de la comprobacion de sintaxis: con KYTY_MT=0 (y con KYTY_MT=1) el emulador no
// cambia. El extractor de Necesidades desde el estado de una draw y la grabacion son el paso 5b.
//
// Contrato de la materializacion (lo que la simulacion tests/MtSondeoSim.cpp demuestra que hace falta):
//  1. Por segmento (secundario), en orden: validar los aciertos de cada draw (MaterializeBufferMh == id del acierto;
//     MaterializeImage + Find* y MtVistaSigue; el pipeline M == el del sondeo) y, si todo vale, EJECUTAR el segmento
//     (transiciones previas de su PlanLayouts en el primario y el secundario) ANTES de cualquier M posterior: la M de un
//     corte no puede ir antes que lo ya grabado (control "M del corte antes que lo ya grabado").
//  2. Si la M de un acierto ESCRIBE la imagen (limpieza pendiente de FindRenderTarget, subida de FindTexture) y la draw
//     no es la primera de su segmento: descarte desde esa draw (nuevo segmento; en la primera si se hace). Hace falta
//     preguntarlo ANTES de llamar a Find* (control "M de un acierto que escribe").
//  3. Con un id/vista/layout distinto: descarte desde esa draw (MaterializarAciertos del orquestador).
#include "graphics/guest_gpu/mt/copiaKyty.h"
#include "graphics/guest_gpu/mt/cortesDetalle.h"
#include "graphics/guest_gpu/mt/sondeo.h"
#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "graphics/host_gpu/renderer/cache/gpuResourceManager.h"
#include "graphics/host_gpu/renderer/cache/textureCache.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"
#include "local/mh-copias.h"

#include <cstdint>

namespace Libs::Graphics::Mt::SondeoKyty {

struct PetImagen {
	TextureCache::ImageDesc desc {};
	bool                    exact    = false;
	bool                    may_fail = false;
};
struct PetBufer {
	uint64_t vaddr = 0, size = 0;
};
// Computo: el id del programa. Graficos (paso 5-1b punto 3): la clave de ConstruyeClaveGraficos (mt/extractorKyty.cpp).
struct PetPipeline {
	bool          computo = false;
	uint64_t      id      = 0; // ShaderProgram::id del compute
	ClaveGraficos clave {};    // graficos
};

struct Cache {
	using PetImagen   = SondeoKyty::PetImagen;
	using PetBufer    = SondeoKyty::PetBufer;
	using PetPipeline = SondeoKyty::PetPipeline;
	using HitB        = BufferCache::MhHit;
	using Ticket      = TextureCache::ImageTicket;
	using Pipe        = PipelineCache::Pipeline*;
	using Directa     = MhCopias::Directa;

	BufferCache*              buffers   = nullptr;
	const TextureCache*       textures  = nullptr;
	PipelineCache*            pipelines = nullptr;
	const GpuResourceManager* resources = nullptr;

	[[nodiscard]] bool Bufer(const PetBufer& p, HitB& hit) const {
		if (buffers->LookupBufferMh(p.vaddr, p.size, hit)) return true;
		const uint32_t k = buffers->DiagnosticaFalloMh(p.vaddr, p.size); // (int-cachet, docs §41: desglose del corte)
		if (k < CortesDetalle::BufNum) CortesDetalle::C().buf[k].fetch_add(1, std::memory_order_relaxed);
		if (CopiaKyty::Elegible(p.vaddr, p.size, k)) { // (int-cachet §41, arreglo 1: la copia la hace la grabacion)
			hit       = {};
			hit.copia = true;
			CopiaKyty::C().aciertos_copia.fetch_add(1, std::memory_order_relaxed);
			return true;
		}
		return false;
	}
	[[nodiscard]] Ticket Imagen(const PetImagen& p, const TexMt::Seccion& seccion) const {
		const uint64_t map_ep = resources->MappingEpoch(); // (antes de ResolveImageMt, como pide su contrato)
		return textures->ResolveImageMt(p.desc, p.exact, p.may_fail, map_ep, seccion);
	}
	[[nodiscard]] bool Pipeline(const PetPipeline& p, Pipe& out) const {
		out = p.computo ? pipelines->FindComputeMt(p.id) : pipelines->FindGraphicsMt(p.clave);
		return out != nullptr;
	}
	[[nodiscard]] Directa Lectura(const PetBufer& p) const { return MhCopias::CanReadGuestDirect(p.vaddr, p.size); }
};

// Un sondeo con la cache real (para el extractor del paso 5b).
[[nodiscard]] inline Trad::Motivo Sondear(const Cache& c, const Sondeo::Necesidades<Cache>& n, const TexMt::Seccion& seccion,
                                          TexMt::PlanLayouts& plan, Trad::Ctx<Cache::HitB, Cache::Ticket>& ctx, size_t elem,
                                          Sondeo::PlanDraw<Cache>& out) {
	return Sondeo::Sondear(c, n, seccion, plan, ctx, elem, out);
}

} // namespace Libs::Graphics::Mt::SondeoKyty

#endif
