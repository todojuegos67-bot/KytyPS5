#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_SONDEO_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_SONDEO_H_
// (kyty-base-multihilo, paso 5a) Sondeo T de una draw o un dispatch: fase 1 de las dos fases por draw
// (docs/DISENO-MULTIHILO.md §16).
//
// Por que dos fases: el camino serial graba comandos (Transit, BeginRendering...) intercalados con llamadas M
// (FindImage, ObtainBuffer...). Si un traductor cortara a mitad de draw, el secundario ya llevaria medio draw, y Vulkan
// no deja quitarlo. Aqui se hacen TODAS las busquedas de la draw antes de grabar nada:
//   - render targets, texturas y almacenes: ResolveImageMt con Seccion -> VistaMt;
//   - buferes (V#, VB/IB, indirectos): LookupBufferMh;
//   - pipeline: acierto sin cerrojo (FindGraphicsFast / FindComputeFast);
//   - lecturas directas: CanReadGuestDirect (si no, copia al anillo del hilo: tambien es T).
// Resultado: el plan completo de la draw (PlanDraw) o un corte ANTES del primer comando. Nada se apunta en el Ctx ni en el
// PlanLayouts del segmento hasta que todo acierta (transaccional): un corte no deja rastro.
//
// Generico (sin Vulkan ni tipos de Kyty): la simulacion tests/MtSondeoSim.cpp usa este mismo codigo; el emulador lo usa
// con el adaptador mt/sondeoKyty.h. Requisitos de `C` (la cache), todo T (solo lectura, sin cerrojos globales):
//   using PetImagen, PetBufer, PetPipeline, HitB, Ticket, Pipe, Directa;
//   bool    Bufer(const PetBufer&, HitB&) const;                         // LookupBufferMh
//   Ticket  Imagen(const PetImagen&, const TexMt::Seccion&) const;       // ResolveImageMt(..., seccion)
//           (Ticket: const TexMt::VistaMt* Vista() const; bool HadHit() const)
//   bool    Pipeline(const PetPipeline&, Pipe&) const;                  // acierto sin cerrojo
//   Directa Lectura(const PetBufer&) const;                             // CanReadGuestDirect (vacia: copia al anillo)
#include "graphics/guest_gpu/mt/mtTrad.h"
#include "graphics/host_gpu/renderer/cache/textureCacheMt.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace Libs::Graphics::Mt::Sondeo {

// Lo que necesita una draw/dispatch, ya extraido de su estado (registros de la instantanea). `especial`: lo que el
// extractor sabe que no es pura lectura (etiqueta, espera, memoria escrita por la GPU, pase especial): corte directo.
template <class C>
struct Necesidades {
	std::vector<typename C::PetImagen>        imagenes;
	std::vector<typename C::PetBufer>         buferes;
	std::vector<typename C::PetBufer>         lecturas; // datos sin garantia (§2 fila 3): directa o copia al anillo
	std::optional<typename C::PetPipeline>    pipeline;
	Trad::Motivo                              especial = Trad::Motivo::Ninguno;
	void Limpia() {
		imagenes.clear();
		buferes.clear();
		lecturas.clear();
		pipeline.reset();
		especial = Trad::Motivo::Ninguno;
	}
};

// El plan de una draw: todo lo que la fase 2 (grabacion) necesita, en el orden de Necesidades.
template <class C>
struct PlanDraw {
	std::vector<TexMt::VistaMt>       vistas;
	std::vector<typename C::HitB>     buferes;
	std::vector<typename C::Directa>  lecturas;
	typename C::Pipe                  pipe {};
	void Limpia() {
		vistas.clear();
		buferes.clear();
		lecturas.clear();
		pipe = {};
	}
};

// Conflicto de layout sin tocar el plan: ¿la imagen `serial` ya esta en el plan del segmento con otro layout?
[[nodiscard]] inline bool ChocaConPlan(const TexMt::PlanLayouts& plan, uint64_t serial, uint32_t layout) noexcept {
	for (const auto& e: plan.Efectos())
		if (e.serial == serial) return e.layout != layout;
	return false;
}

namespace Detalle {
template <class Ctx>
inline Trad::Motivo Corta(Ctx& ctx, size_t elem, Trad::Motivo m) noexcept {
	if (ctx.corte == Trad::Motivo::Ninguno) {
		ctx.corte      = m;
		ctx.elem_corte = elem;
	}
	return m;
}
} // namespace Detalle

// T. Devuelve Motivo::Ninguno con `out` lleno, o el motivo del corte (ctx.corte/elem_corte puestos; ni ctx ni plan
// cambian). `elem`: indice del elemento en el envio. `sin_cortar_layout`: SOLO para el control de la simulacion.
template <class C>
[[nodiscard]] Trad::Motivo Sondear(const C& c, const Necesidades<C>& n, const TexMt::Seccion& seccion,
                                   TexMt::PlanLayouts& plan, Trad::Ctx<typename C::HitB, typename C::Ticket>& ctx,
                                   size_t elem, PlanDraw<C>& out, bool sin_cortar_layout = false) {
	using Trad::Motivo;
	out.Limpia();
	ctx.elem = elem;
	if (n.especial != Motivo::Ninguno) return Detalle::Corta(ctx, elem, n.especial);
	if (!seccion.ok()) return Detalle::Corta(ctx, elem, Motivo::VistaNueva); // (sin ranura EBR: sin vistas)
	if (n.pipeline.has_value() && !c.Pipeline(*n.pipeline, out.pipe)) return Detalle::Corta(ctx, elem, Motivo::FalloPipeline);
	out.buferes.resize(n.buferes.size());
	for (size_t i = 0; i < n.buferes.size(); ++i)
		if (!c.Bufer(n.buferes[i], out.buferes[i])) return Detalle::Corta(ctx, elem, Motivo::FalloBufer);
	out.lecturas.reserve(n.lecturas.size());
	for (const auto& l: n.lecturas) out.lecturas.push_back(c.Lectura(l));
	std::vector<typename C::Ticket> tickets;
	tickets.reserve(n.imagenes.size());
	out.vistas.reserve(n.imagenes.size());
	for (const auto& p: n.imagenes) {
		tickets.push_back(c.Imagen(p, seccion));
		const TexMt::VistaMt* v = tickets.back().Vista();
		if (v == nullptr)
			return Detalle::Corta(ctx, elem, tickets.back().HadHit() ? Motivo::VistaNueva : Motivo::FalloImagen);
		out.vistas.push_back(*v);
	}
	// Layouts: dentro de la draw (la misma imagen con dos layouts) y contra el plan del segmento. Sin tocar nada aun.
	if (!sin_cortar_layout) {
		for (size_t i = 0; i < out.vistas.size(); ++i) {
			const auto& a = out.vistas[i];
			if (ChocaConPlan(plan, a.serial, a.layout)) return Detalle::Corta(ctx, elem, Motivo::TransicionLayout);
			for (size_t j = 0; j < i; ++j)
				if (out.vistas[j].serial == a.serial && out.vistas[j].layout != a.layout)
					return Detalle::Corta(ctx, elem, Motivo::TransicionLayout);
		}
	}
	// Todo acierta: se apunta (Ctx para MaterializarAciertos, plan para las transiciones previas del segmento).
	for (const auto& v: out.vistas) (void)plan.Requerir(v.serial, v.layout, elem);
	for (const auto& h: out.buferes) ctx.buferes.emplace_back(elem, h);
	for (auto& t: tickets) ctx.imagenes.emplace_back(elem, std::move(t));
	return Motivo::Ninguno;
}

} // namespace Libs::Graphics::Mt::Sondeo

#endif
