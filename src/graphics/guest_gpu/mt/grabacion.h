#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_GRABACION_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_GRABACION_H_
// (kyty-base-multihilo, paso 5-2) Grabacion T de una draw ya extraida y sondeada en el SECUNDARIO del Lane del hilo
// (docs/DISENO-MULTIHILO.md §20). Generico: la simulacion tests/GrabacionMtSim.cpp lo usa con un doble de Vulkan que
// anota cada llamada; el emulador, con vk::CommandBuffer / vk::Device (mt/grabacionKyty.h).
//
// Que graba, en el orden de ExecutePreparedDraw (renderDraw.cpp) para una draw normal:
//   CommitVertexBuffers -> CommitBindings (push constants, push descriptors o set) -> CommitIndexBuffer ->
//   CommitGraphicsState (estado dinamico entero, feedback loop, pipeline) -> BeginRendering (solo si cambia el pase,
//   como CommandBuffer::BeginRendering) -> la draw (EmitDrawPrimitives).
// Que NO graba (reglas T, §8): barreras, transiciones (Image::Transit), nada de la M, ningun cerrojo global, ninguna
// creacion de objetos Vulkan. Las transiciones son el efecto previo del segmento (TexMt::PlanLayouts, ya llenado por el
// sondeo); aqui solo se COMPRUEBA que esta cada uso con su layout (si no, corte). Lo que en serie pediria una barrera
// DENTRO del segmento (la misma imagen como adjunto y como textura, o adjunto en dos pases distintos) corta ANTES del
// primer comando de la draw (BarreraEnSegmento): el sondeo solo mira layouts, no accesos.
//
// Pase de render (decision de Vulkan, §20): el pase se abre y se cierra DENTRO del secundario (vkCmdBeginRendering es
// valido en secundarios: Vulkan 1.3 / VK_KHR_dynamic_rendering, "Command Buffer Levels: Primary, Secondary"). El
// secundario empieza sin RENDER_PASS_CONTINUE (Lane::Begin con Inheritance{inside_rendering=false}) y el primario lo
// ejecuta FUERA de cualquier pase (el orquestador hace EndRendering antes de Pools::Execute). Dos reglas de la union para
// que sea exacto con las limpiezas (loadOp CLEAR): ReabreConLimpieza / DejaPaseConLimpieza (abajo).
//
// Transaccional: Graba() comprueba TODO (handles, plan de layouts, peligros, anillo, set de descriptores) antes de
// grabar el primer comando; si algo falta, corta y no deja nada en el secundario (el anillo se restaura; un set ya
// asignado queda sin usar en su pool, que se recicla con la valla del segmento).
#include "graphics/guest_gpu/mt/mtTrad.h"
#include "graphics/host_gpu/renderer/cache/textureCacheMt.h"
#include "graphics/host_gpu/renderer/renderTarget.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <deque>
#include <memory>
#include <vector>

namespace Libs::Graphics::Mt::Grabacion {

using Trad::Motivo;

// ------------------------------------------------------------------------------------------------------ Vallas
// La valla de un segmento (un secundario): lo que el anillo y los pools de descriptores del hilo esperan antes de
// reutilizar su memoria. Mismos valores que el tick de un Slot de MhSecondaries: Ocupada mientras se graba o esta
// grabado sin entregar; el orquestador pone el tick de la entrega (Marcar, tras Pools::Execute); un segmento descartado
// pone Libre (nunca llego a la GPU). Solo el hilo dueno toca `refs`; el orquestador solo escribe `tick`.
constexpr uint64_t Libre   = 0;
constexpr uint64_t Ocupada = UINT64_MAX;

struct Valla {
	std::atomic<uint64_t> tick {Ocupada};
	uint32_t              refs = 0; // (hilo dueno) regiones del anillo y pools que la esperan
	void Marcar(uint64_t entrega) noexcept { tick.store(entrega, std::memory_order_release); }
	[[nodiscard]] bool Terminada(uint64_t completado) const noexcept {
		const uint64_t t = tick.load(std::memory_order_acquire);
		return t == Libre || (t != Ocupada && t <= completado);
	}
};

// Las vallas de UN hilo (deque: una Valla no se mueve; el orquestador escribe en ella).
class Vallas {
public:
	[[nodiscard]] Valla* Nueva(uint64_t completado) {
		for (auto& v: m_v)
			if (v.refs == 0 && !v.abierta && v.Terminada(completado)) {
				v.tick.store(Ocupada, std::memory_order_relaxed);
				v.abierta = true;
				return &v;
			}
		auto& v   = m_v.emplace_back();
		v.abierta = true;
		return &v;
	}
	// El segmento se cerro (entregado o descartado): la valla ya solo la retienen sus usuarios.
	static void Suelta(Valla* v) noexcept { static_cast<V*>(v)->abierta = false; }
	[[nodiscard]] size_t Total() const noexcept { return m_v.size(); }

private:
	struct V: Valla {
		bool abierta = false;
	};
	std::deque<V> m_v;
};

// ------------------------------------------------------------------------------------------------------ Anillo
// Anillo de subida de UN hilo (sobre la memoria mapeada del StreamBuffer de su traductor). Nunca espera: si el rango
// pedido pisa una region cuya valla no termino, falla (corte AnilloLleno). Sin cerrojos: solo lo usa su hilo.
class Anillo {
public:
	void Configura(uint8_t* memoria, uint64_t capacidad) noexcept {
		m_mem = memoria;
		m_cap = capacidad;
		m_cabeza = 0;
		m_regiones.clear();
	}
	[[nodiscard]] uint8_t* Memoria() const noexcept { return m_mem; }
	[[nodiscard]] uint64_t Capacidad() const noexcept { return m_cap; }
	// Hilo dueno, al abrir un segmento: suelta las regiones terminadas (todas, no solo las primeras).
	void Recicla(uint64_t completado) {
		std::erase_if(m_regiones, [&](const Region& r) {
			if (!r.valla->Terminada(completado)) return false;
			--r.valla->refs;
			return true;
		});
	}
	struct Marca {
		uint64_t cabeza = 0;
		size_t   n      = 0;
		uint64_t fin_ultima = 0;
	};
	[[nodiscard]] Marca Marcar() const noexcept {
		return {m_cabeza, m_regiones.size(), m_regiones.empty() ? 0 : m_regiones.back().fin};
	}
	void Restaura(const Marca& m) noexcept {
		while (m_regiones.size() > m.n) {
			--m_regiones.back().valla->refs;
			m_regiones.pop_back();
		}
		if (!m_regiones.empty() && m.n != 0) m_regiones.back().fin = m.fin_ultima;
		m_cabeza = m.cabeza;
	}
	// false: no cabe sin pisar memoria en vuelo.
	[[nodiscard]] bool Reserva(uint64_t tam, uint64_t alin, Valla* v, uint64_t& off) {
		if (tam == 0 || tam > m_cap || alin == 0 || (alin & (alin - 1)) != 0) return false;
		uint64_t a = (m_cabeza + alin - 1) & ~(alin - 1);
		if (a > m_cap || m_cap - a < tam) a = 0;
		for (const auto& r: m_regiones)
			if (a < r.fin && r.ini < a + tam) return false;
		if (!m_regiones.empty() && m_regiones.back().valla == v && m_regiones.back().fin == a) {
			m_regiones.back().fin = a + tam;
		} else {
			m_regiones.push_back({a, a + tam, v});
			++v->refs;
		}
		m_cabeza = a + tam;
		off      = a;
		return true;
	}
	[[nodiscard]] size_t Regiones() const noexcept { return m_regiones.size(); }

private:
	struct Region {
		uint64_t ini = 0, fin = 0;
		Valla*   valla = nullptr;
	};
	uint8_t*            m_mem = nullptr;
	uint64_t            m_cap = 0, m_cabeza = 0;
	std::deque<Region>  m_regiones;
};

// ------------------------------------------------------------------------------------------------------ Descriptores
// Pools de descriptores de UN hilo. Los crea la M (hilo de render, al crear el traductor: Crea); el hilo dueno solo
// asigna sets, los escribe (vkUpdateDescriptorSets sobre sets de SUS pools: sin sincronizacion externa) y reinicia pools
// cuyas vallas terminaron. Requisitos de Dev: using Pool, Set, SetLayout; Pool CreaPool() (M); bool Asigna(Pool,
// SetLayout, Set&) (false: pool lleno); void Reinicia(Pool).
template <class Dev>
class DescHilo {
public:
	// M: `n` pools creados de antemano (un traductor nunca crea objetos Vulkan).
	void Crea(Dev& dev, uint32_t n) {
		m_dev = &dev;
		for (uint32_t i = 0; i < n; ++i) m_pools.push_back({dev.CreaPool(), {}});
		m_actual = 0;
	}
	// T: pools cuyas vallas terminaron TODAS: reiniciados.
	void Recicla(uint64_t completado) {
		for (auto& p: m_pools) {
			if (p.vallas.empty()) continue;
			bool todas = true;
			for (const Valla* v: p.vallas) todas = todas && v->Terminada(completado);
			if (!todas) continue;
			for (Valla* v: p.vallas) --v->refs;
			p.vallas.clear();
			m_dev->Reinicia(p.pool);
		}
	}
	// T: un set de `layout` del pool actual o de uno libre; false: ninguno sin esperar (corte AnilloLleno).
	[[nodiscard]] bool Asigna(typename Dev::SetLayout layout, Valla* v, typename Dev::Set& out) {
		for (size_t k = 0; k < m_pools.size(); ++k) {
			const size_t i = (m_actual + k) % m_pools.size();
			auto&        p = m_pools[i];
			// (Un pool en uso por un segmento anterior en vuelo solo se sigue llenando si es el actual.)
			if (k != 0 && !p.vallas.empty()) continue;
			if (!m_dev->Asigna(p.pool, layout, out)) continue;
			m_actual = i;
			if (std::find(p.vallas.begin(), p.vallas.end(), v) == p.vallas.end()) {
				p.vallas.push_back(v);
				++v->refs;
			}
			return true;
		}
		return false;
	}
	[[nodiscard]] size_t Pools() const noexcept { return m_pools.size(); }

private:
	struct P {
		typename Dev::Pool  pool {};
		std::vector<Valla*> vallas;
	};
	Dev*           m_dev = nullptr;
	std::vector<P> m_pools;
	size_t         m_actual = 0;
};

// ------------------------------------------------------------------------------------------------------ La draw
constexpr uint32_t RanurasViewport = 16;  // (HW::ScreenViewport::viewports; static_assert en grabacionKyty.cpp)
constexpr uint32_t MaxVertices     = 32;  // (ShaderVertexInputInfo::RES_MAX; static_assert en grabacionKyty.cpp)

// Lo que graba SetGraphicsDynamicParamsImpl (ResolvedDynamicState de renderDraw.cpp, mismos campos y significado).
struct EstadoDinamico {
	uint32_t                                       viewport_count = 0;
	std::array<vk::Viewport, RanurasViewport>      viewports {};
	std::array<vk::Rect2D, RanurasViewport>        scissors {};
	float                                          line_width = 1.0f;
	std::array<float, 4>                           blend_constants {};
	vk::Bool32                                     depth_test = VK_FALSE, depth_write = VK_FALSE;
	vk::CompareOp                                  depth_compare     = vk::CompareOp::eNever;
	vk::Bool32                                     depth_bias_enable = VK_FALSE;
	float                                          bias_constant = 0.0f, bias_clamp = 0.0f, bias_slope = 0.0f;
	bool                                           stencil = false;
	PipelineStencilDynamicState                    stencil_front {}, stencil_back {};
	uint32_t                                       color_count = 0;
	std::array<vk::Bool32, RENDER_COLOR_ATTACHMENTS_MAX> color_write {};
};

// Una escritura de descriptores con sus infos por indice (las direcciones las pone el grabador).
struct Escritura {
	vk::WriteDescriptorSet w {};      // dstBinding, descriptorType, descriptorCount (punteros nulos)
	int32_t                bufer0  = -1; // primer DescriptorBufferInfo en DrawT::buferes
	int32_t                imagen0 = -1; // primer DescriptorImageInfo en DrawT::imagenes
};

// Datos que la draw sube al anillo del hilo (SRT aplanado, shader data): la info `bufer` de DrawT::buferes se apunta a
// la copia (buffer del anillo, desplazamiento, tamano).
struct CopiaAnillo {
	const void* datos = nullptr;
	uint64_t    tam   = 0;
	uint64_t    alin  = 256; // (NativeUpload: 256)
	uint32_t    bufer = 0;
};

// (revision I1) El rol y el acceso de cada uso van al PlanLayouts del segmento. (PROHIBIDO GRABAR, §24) Ya no transita la
// union: el Transit de la serie (layout + acceso) lo hace MaterializaDraw, y la prevalidacion exige que no ponga barrera.
enum class Rol : uint8_t { Adjunto = 0, Muestreo = 1, AdjuntoProf = 2, Almacenamiento = 3 };
[[nodiscard]] constexpr bool EsAdjunto(Rol r) noexcept { return r == Rol::Adjunto || r == Rol::AdjuntoProf; }
struct UsoImagen {
	uint64_t serial = 0; // Image::serial (VistaMt::serial)
	uint32_t layout = 0; // el del plan del sondeo
	Rol      rol    = Rol::Muestreo;
	uint64_t acceso = 0; // VkAccessFlags2 del uso (el que la serie pasa a Image::Transit)
};

// (revision M2) Lo que AppendNativeWrites lee del BufferCache desde T (bufer de la tabla BDA y su generacion, bufer de
// fallos, bufer de estadisticas de LOD): se apunta por draw y la union lo compara con lo actual (distinto: descarte).
struct Globales {
	std::array<uint64_t, 4> v {}; // {BdaTableGeneration, GetBdaPageTableBuffer, GetFaultBuffer, GetLodStatsBuffer}
	[[nodiscard]] bool operator==(const Globales& o) const noexcept { return v == o.v; }
};

enum class Primitiva : uint8_t { Normal = 0, RectListLegacy, QuadListLegacy, Desconocida };
struct Emision {
	Primitiva prim           = Primitiva::Normal;
	bool      indexada       = false;
	uint32_t  cuenta         = 0; // draw.index_count
	uint32_t  instancias     = 0;
	int32_t   vertex_offset  = 0;
	uint32_t  first_vertex   = 0;
	uint32_t  first_instance = 0;
	int32_t   buffers_num    = 0; // vs_input_info.buffers_num (RectListLegacy)
	// (paso 3b-2) Argumentos que lee la GPU (TryGpuIndirectDraw: vkCmdDraw(Indexed)Indirect, renderDraw.cpp emit_draw): el
	// VkBuffer (crudo) y desplazamiento de los argumentos, cuantos y su paso. La barrera de lectura indirecta antes del
	// segmento es de la M (en orden).
	bool      indirecta   = false;
	uint64_t  args_buffer = 0, args_off = 0;
	uint32_t  args_count  = 0, args_stride = 0;
};

// La draw lista para grabar: TODO ya resuelto por T (extractor + sondeo + vistas/aciertos del plan).
template <class Set>
struct DrawT {
	RenderState pase {};
	bool        feedback_ext = false;          // attachment_feedback_loop_enabled
	vk::ImageAspectFlags feedback {};          // aspectos con layout de feedback loop
	uint32_t                                 num_vb = 0;
	std::array<vk::Buffer, MaxVertices>      vb {};
	std::array<vk::DeviceSize, MaxVertices>  vb_off {};
	vk::Buffer                               ib = nullptr;
	vk::DeviceSize                           ib_off  = 0;
	vk::IndexType                            ib_tipo = vk::IndexType::eUint16;
	vk::PipelineLayout                       layout = nullptr;
	vk::DescriptorSetLayout                  set_layout = nullptr;
	bool                                     push_desc  = false;
	std::vector<Escritura>                   escrituras;
	std::vector<vk::DescriptorBufferInfo>    buferes;
	std::vector<vk::DescriptorImageInfo>     imagenes;
	std::vector<CopiaAnillo>                 copias;
	bool                                     hay_push = false;
	vk::ShaderStageFlags                     push_etapas {};
	std::vector<uint32_t>                    push; // (PushData entera: sizeof(PushData) / 4 dwords)
	EstadoDinamico                           din {};
	vk::Pipeline                             pipeline = nullptr;
	uint64_t                                 pipeline_gen = 0;       // (B1) generacion leida con el handle (LeePipelineMt)
	const void*                              pipeline_obj = nullptr; // (PipelineCache::Pipeline*: la M lo vuelve a ligar)
	Globales                                 globales {};            // (M2) los del BufferCache que leyo BuildWrites
	Emision                                  em {};
	std::vector<UsoImagen>                   usos;
	void Limpia() { *this = DrawT {}; }
};

// Efectos en orden que deja la grabacion (para la M de la union): los ganchos que el camino serial hace al grabar.
struct Efecto {
	enum class Tipo : uint8_t { InicioPase, UsoPipeline };
	Tipo        tipo = Tipo::InicioPase;
	size_t      elem = 0;
	RenderState pase {};            // InicioPase: FrameGen::OnBeginRendering(state) (y el contador de pases)
	const void* pipeline_obj = nullptr; // UsoPipeline: la generacion de ahora == `generacion` o descarte (B1: no el handle)
	vk::Pipeline pipeline = nullptr;
	uint64_t     generacion = 0;
};

// ------------------------------------------------------------------------------------------------------ Pases
// CommandBuffer::BeginRendering compara con SameRendering (context.cpp): misma regla.
[[nodiscard]] inline bool MismoPase(const RenderState& a, const RenderState& b) noexcept {
	if (a.num_color_attachments != b.num_color_attachments || a.width != b.width || a.height != b.height ||
	    a.num_layers != b.num_layers || !(a.depth_stencil_attachment == b.depth_stencil_attachment))
		return false;
	for (uint32_t i = 0; i < a.num_color_attachments; i++)
		if (!(a.color_attachments[i] == b.color_attachments[i])) return false;
	return true;
}
[[nodiscard]] inline bool Limpia(const RenderState& s) noexcept {
	for (uint32_t i = 0; i < s.num_color_attachments; i++)
		if (s.color_attachments[i].is_clear) return true;
	return s.depth_stencil_attachment.depth_clear || s.depth_stencil_attachment.stencil_clear;
}
// context.cpp DepthStoreOp / StencilStoreOp (un aspecto que el layout deja de solo lectura no se guarda).
[[nodiscard]] inline vk::AttachmentStoreOp OpGuardaProf(vk::ImageLayout layout) noexcept {
	switch (layout) {
		case vk::ImageLayout::eDepthStencilReadOnlyOptimal:
		case vk::ImageLayout::eDepthReadOnlyStencilAttachmentOptimal:
		case vk::ImageLayout::eDepthReadOnlyOptimal: return vk::AttachmentStoreOp::eNone;
		default: return vk::AttachmentStoreOp::eStore;
	}
}
[[nodiscard]] inline vk::AttachmentStoreOp OpGuardaStencil(vk::ImageLayout layout) noexcept {
	switch (layout) {
		case vk::ImageLayout::eDepthStencilReadOnlyOptimal:
		case vk::ImageLayout::eDepthAttachmentStencilReadOnlyOptimal:
		case vk::ImageLayout::eStencilReadOnlyOptimal: return vk::AttachmentStoreOp::eNone;
		default: return vk::AttachmentStoreOp::eStore;
	}
}

// Union, antes de ejecutar el segmento (hilo de render): el primario tenia abierto `abierto`. Si el primer pase del
// secundario es ese mismo y limpia algo, el camino serial NO lo habria vuelto a empezar (no limpiaria otra vez); el
// secundario si lo haria: descarte desde la primera draw (va en serie, que lo continua). Sin limpiezas, reabrir con
// LOAD es lo mismo que continuar.
[[nodiscard]] inline bool ReabreConLimpieza(bool primario_abierto, const RenderState& abierto,
                                           const RenderState& primero) noexcept {
	return primario_abierto && MismoPase(abierto, primero) && Limpia(primero);
}
// Union, despues de ejecutar: el secundario cerro su ultimo pase. Si limpia algo, la siguiente draw serial con el mismo
// pase lo volveria a empezar limpiando: el primario lo reanuda (CommandBuffer::ResumeRendering(ultimo): LOAD, y queda
// como pase actual). Sin limpiezas no hace falta.
[[nodiscard]] inline bool DejaPaseConLimpieza(const RenderState& ultimo) noexcept { return Limpia(ultimo); }

// Un segmento cerrado: lo que la union necesita ademas del secundario.
struct Segmento {
	bool                   draws     = false;
	bool                   hay_pase  = false;
	RenderState            primer_pase {}, ultimo_pase {};
	Valla*                 valla = nullptr;
	std::vector<Efecto>    efectos;
	std::vector<UsoImagen> usos; // = efectos del PlanLayouts del segmento (un rol y un acceso por imagen), en orden
	bool                   hay_globales = false;
	Globales               globales {};  // (M2) los de todas sus draws (iguales; si no, corte)
};

// ------------------------------------------------------------------------------------------------------ Grabador
// Un grabador por hilo de traduccion. CB: vk::CommandBuffer (o el doble): metodos de vulkan.hpp. Dev: el de DescHilo
// mas void Escribe(uint32_t n, const vk::WriteDescriptorSet*) (vkUpdateDescriptorSets), vk::Buffer AnilloHandle() y
// void AnilloFlush(off, tam) (memoria no coherente).
template <class CB, class Dev>
class Grabador {
public:
	using Set   = typename Dev::Set;
	using Draw  = DrawT<Set>;

	Grabador(Dev& dev, DescHilo<Dev>& desc, Anillo& anillo, Vallas& vallas)
	    : m_dev(dev), m_desc(desc), m_anillo(anillo), m_vallas(vallas) {}
	Grabador(const Grabador&)            = delete;
	Grabador& operator=(const Grabador&) = delete;

	// T, al empezar un segmento (el secundario ya empezado: Lane::Begin). `plan`: el PlanLayouts del segmento (sondeo).
	void Abre(CB cb, TexMt::PlanLayouts* plan, uint64_t completado) {
		m_anillo.Recicla(completado);
		m_desc.Recicla(completado);
		m_cb    = cb;
		m_plan  = plan;
		m_seg   = Segmento {};
		m_seg.valla = m_vallas.Nueva(completado);
		m_abierto   = false;
		m_instancia = 0;
		m_imgs.clear();
		m_listo = true;
	}

	// T. Motivo::Ninguno: grabada; si no, el corte (nada grabado de esta draw).
	[[nodiscard]] Motivo Graba(const Draw& d, size_t elem) {
		if (!m_listo) return Motivo::GrabacionNoCubierta;
		// ---- 1. Comprobaciones (ningun comando aun).
		if (d.pipeline == nullptr || d.layout == nullptr) return Motivo::FalloPipeline;
		if (d.num_vb > MaxVertices) return Motivo::GrabacionNoCubierta;
		for (uint32_t i = 0; i < d.num_vb; ++i)
			if (d.vb[i] == nullptr) return Motivo::GrabacionNoCubierta;
		if (!PaseValido(d.pase)) return Motivo::GrabacionNoCubierta;
		if (!EmisionValida(d.em)) return Motivo::GrabacionNoCubierta;
		if (!d.escrituras.empty() && !d.push_desc && d.set_layout == nullptr) return Motivo::GrabacionNoCubierta;
		for (const auto& e: d.escrituras) {
			if (e.bufer0 >= 0 && static_cast<size_t>(e.bufer0) + e.w.descriptorCount > d.buferes.size())
				return Motivo::GrabacionNoCubierta;
			if (e.imagen0 >= 0 && static_cast<size_t>(e.imagen0) + e.w.descriptorCount > d.imagenes.size())
				return Motivo::GrabacionNoCubierta;
		}
		for (const auto& c: d.copias)
			if (c.datos == nullptr || c.bufer >= d.buferes.size()) return Motivo::GrabacionNoCubierta;
		// Layouts: cada uso, en el plan del segmento con ese layout (lo garantiza el sondeo; se comprueba). Acceso (I1): un
		// uso con otro rol u otro acceso que el ya grabado pediria una barrera dentro del secundario.
		if (m_plan == nullptr) return Motivo::GrabacionNoCubierta;
		for (size_t i = 0; i < d.usos.size(); ++i) {
			const auto&   u = d.usos[i];
			const auto*   e = m_plan->Busca(u.serial);
			if (e == nullptr || e->layout != u.layout) return Motivo::TransicionLayout;
			if (!control_sin_acceso && m_plan->ChocaAcceso(u.serial, static_cast<uint32_t>(u.rol), u.acceso))
				return Motivo::BarreraEnSegmento;
			for (size_t j = 0; j < i; ++j)
				if (!control_sin_acceso && d.usos[j].serial == u.serial && (d.usos[j].rol != u.rol || d.usos[j].acceso != u.acceso))
					return Motivo::BarreraEnSegmento;
		}
		// Globales del BufferCache (M2): todas las draws del segmento con los mismos (la union compara una vez).
		if (m_seg.hay_globales && !(m_seg.globales == d.globales)) return Motivo::GlobalesCambio;
		// Peligros: lo que en serie pondria una barrera dentro del segmento.
		const bool     nuevo_pase = !m_abierto || !MismoPase(m_pase, d.pase);
		const uint32_t instancia  = nuevo_pase ? m_instancia + 1 : m_instancia;
		if (!control_sin_peligros && Peligro(d, instancia)) return Motivo::BarreraEnSegmento;
		// Seguir dentro del segmento un pase abierto que limpia: en serie, una transicion de esta draw (EndRendering +
		// barrera) lo reabriria con la MISMA RenderState y limpiaria otra vez; aqui no hay barrera y no limpiaria. Como
		// no se sabe si la serie la pondria, la draw va en serie (la union ya dejo el pase reanudado: DejaPaseConLimpieza).
		if (!control_sin_pase_limpieza && !nuevo_pase && Limpia(d.pase)) return Motivo::PaseConLimpieza;
		// Anillo y set (transaccional).
		const auto marca = m_anillo.Marcar();
		m_buf.assign(d.buferes.begin(), d.buferes.end());
		for (const auto& c: d.copias) {
			uint64_t off = 0;
			if (!m_anillo.Reserva(c.tam, c.alin, m_seg.valla, off)) {
				m_anillo.Restaura(marca);
				return Motivo::AnilloLleno;
			}
			m_buf[c.bufer] = vk::DescriptorBufferInfo {m_dev.AnilloHandle(), off, c.tam};
		}
		Set set {};
		if (!d.escrituras.empty() && !d.push_desc && !m_desc.Asigna(d.set_layout, m_seg.valla, set)) {
			m_anillo.Restaura(marca);
			return Motivo::AnilloLleno;
		}
		// ---- 2. Datos (anillo, descriptores): sin comandos.
		for (const auto& c: d.copias) {
			const auto& b = m_buf[c.bufer];
			std::memcpy(m_anillo.Memoria() + b.offset, c.datos, static_cast<size_t>(c.tam));
			m_dev.AnilloFlush(b.offset, c.tam);
		}
		m_esc.clear();
		for (const auto& e: d.escrituras) {
			vk::WriteDescriptorSet w = e.w;
			w.pBufferInfo            = e.bufer0 >= 0 ? m_buf.data() + e.bufer0 : nullptr;
			w.pImageInfo             = e.imagen0 >= 0 ? d.imagenes.data() + e.imagen0 : nullptr;
			if (!d.push_desc) w.dstSet = set;
			m_esc.push_back(w);
		}
		if (!m_esc.empty() && !d.push_desc) m_dev.Escribe(static_cast<uint32_t>(m_esc.size()), m_esc.data());
		// ---- 3. Comandos, en el orden de ExecutePreparedDraw.
		if (d.num_vb != 0) m_cb.bindVertexBuffers(0, d.num_vb, d.vb.data(), d.vb_off.data());
		if (d.hay_push)
			m_cb.pushConstants(d.layout, d.push_etapas, 0, static_cast<uint32_t>(d.push.size() * sizeof(uint32_t)),
			                   d.push.data());
		if (!m_esc.empty()) {
			if (d.push_desc) {
				m_cb.pushDescriptorSetKHR(vk::PipelineBindPoint::eGraphics, d.layout, 0, static_cast<uint32_t>(m_esc.size()),
				                          m_esc.data());
			} else {
				const Set ligar = control_set_anterior && m_set_ant ? m_set_ant : set;
				m_set_ant       = set;
				m_cb.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, d.layout, 0, 1, &ligar, 0, nullptr);
			}
		}
		if (d.ib != nullptr) m_cb.bindIndexBuffer(d.ib, d.ib_off, d.ib_tipo);
		EmiteDinamico(d.din);
		if (d.feedback_ext) m_cb.setAttachmentFeedbackLoopEnableEXT(d.feedback);
		m_cb.bindPipeline(vk::PipelineBindPoint::eGraphics, d.pipeline);
		m_seg.efectos.push_back({Efecto::Tipo::UsoPipeline, elem, {}, d.pipeline_obj, d.pipeline, d.pipeline_gen});
		if (nuevo_pase) {
			if (m_abierto) m_cb.endRendering();
			EmpiezaPase(d.pase);
			m_seg.efectos.push_back({Efecto::Tipo::InicioPase, elem, d.pase, nullptr, nullptr, 0});
			if (!m_seg.hay_pase) m_seg.primer_pase = d.pase;
			m_seg.hay_pase = true;
			m_pase         = d.pase;
			m_abierto      = true;
			m_instancia    = instancia;
		}
		m_seg.ultimo_pase = m_pase;
		EmiteDraw(d.em);
		// ---- 4. Lo apuntado del segmento.
		for (const auto& u: d.usos) {
			auto it = std::find_if(m_imgs.begin(), m_imgs.end(), [&](const Img& i) { return i.serial == u.serial; });
			if (it == m_imgs.end()) {
				m_imgs.push_back({u.serial, u.rol, instancia});
				m_seg.usos.push_back(u);
			}
			m_plan->FijaAcceso(u.serial, static_cast<uint32_t>(u.rol), u.acceso);
		}
		m_seg.hay_globales = true;
		m_seg.globales     = d.globales;
		m_seg.draws = true;
		return Motivo::Ninguno;
	}

	// T: la valla del segmento abierto (quien sube al anillo del hilo fuera de Graba la usa para sus regiones).
	[[nodiscard]] Valla* VallaActual() const noexcept { return m_seg.valla; }
	// T: cierra el pase abierto dentro del secundario y devuelve el segmento (el secundario se termina con Lane::End).
	[[nodiscard]] Segmento Cierra() {
		if (m_abierto) m_cb.endRendering();
		m_abierto = false;
		m_listo   = false;
		Vallas::Suelta(m_seg.valla);
		return std::move(m_seg);
	}
	// T: el segmento se tira sin ejecutar (Lane::Discard): su anillo y sus sets vuelven libres.
	void Descarta() {
		m_abierto = false;
		m_listo   = false;
		m_seg.valla->Marcar(Libre);
		Vallas::Suelta(m_seg.valla);
		m_seg = Segmento {};
	}

	// (SOLO controles de la simulacion, error metido a proposito; en el emulador siempre false: liga el set de la draw
	// anterior / no mira los peligros de barrera.)
	bool control_set_anterior = false;
	bool control_sin_peligros = false;
	bool control_sin_pase_limpieza = false;
	bool control_sin_acceso        = false; // (I1) no mira rol/acceso del plan
	// (Solo para el control de la simulacion: graba una barrera en el secundario. Nunca se usa en el emulador.)
	void ControlBarrera() {
		vk::MemoryBarrier b {};
		m_cb.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands, vk::PipelineStageFlagBits::eAllCommands, vk::DependencyFlags {}, 1, &b,
		                     0, nullptr, 0, nullptr);
	}

private:
	struct Img {
		uint64_t serial = 0;
		Rol      rol    = Rol::Muestreo;
		uint32_t instancia = 0;
	};

	[[nodiscard]] static bool PaseValido(const RenderState& s) noexcept {
		if (s.width == 0 || s.height == 0 || s.num_layers == 0 || s.num_color_attachments > RENDER_COLOR_ATTACHMENTS_MAX)
			return false;
		for (uint32_t i = 0; i < s.num_color_attachments; ++i)
			if (s.color_attachments[i].image_view == nullptr) return false;
		const auto& ds = s.depth_stencil_attachment;
		return !(ds.has_depth || ds.has_stencil) || ds.image_view != nullptr;
	}
	[[nodiscard]] static bool EmisionValida(const Emision& e) noexcept {
		switch (e.prim) {
			case Primitiva::Normal: return true;
			case Primitiva::RectListLegacy: return !e.indexada && e.cuenta == 3 && e.buffers_num == 0;
			case Primitiva::QuadListLegacy: return (e.cuenta & 3u) == 0;
			default: return false;
		}
	}
	// Una imagen como adjunto y como textura en el segmento (en cualquier orden, tambien en la misma draw), o adjunto en
	// dos pases distintos: en serie llevaria una barrera (y el corte del pase) entre medias.
	[[nodiscard]] bool Peligro(const Draw& d, uint32_t instancia) const {
		for (size_t i = 0; i < d.usos.size(); ++i) {
			const auto& u = d.usos[i];
			for (size_t j = 0; j < i; ++j)
				if (d.usos[j].serial == u.serial && d.usos[j].rol != u.rol) return true;
			for (const auto& m: m_imgs) {
				if (m.serial != u.serial) continue;
				if (m.rol != u.rol) return true;
				if (EsAdjunto(u.rol) && m.instancia != instancia) return true;
			}
		}
		return false;
	}
	void EmiteDinamico(const EstadoDinamico& s) {
		// (EmitGraphicsDynamicParams con held = nullptr: todo, en el mismo orden.)
		m_cb.setViewportWithCount(s.viewport_count, s.viewports.data());
		m_cb.setScissorWithCount(s.viewport_count, s.scissors.data());
		m_cb.setLineWidth(s.line_width);
		m_cb.setBlendConstants(s.blend_constants.data());
		m_cb.setDepthTestEnable(s.depth_test);
		m_cb.setDepthWriteEnable(s.depth_write);
		m_cb.setDepthCompareOp(s.depth_compare);
		m_cb.setDepthBiasEnable(s.depth_bias_enable);
		if (s.depth_bias_enable) m_cb.setDepthBias(s.bias_constant, s.bias_clamp, s.bias_slope);
		if (s.stencil) {
			m_cb.setStencilCompareMask(vk::StencilFaceFlagBits::eFront, s.stencil_front.compareMask);
			m_cb.setStencilWriteMask(vk::StencilFaceFlagBits::eFront, s.stencil_front.writeMask);
			m_cb.setStencilReference(vk::StencilFaceFlagBits::eFront, s.stencil_front.reference);
			m_cb.setStencilCompareMask(vk::StencilFaceFlagBits::eBack, s.stencil_back.compareMask);
			m_cb.setStencilWriteMask(vk::StencilFaceFlagBits::eBack, s.stencil_back.writeMask);
			m_cb.setStencilReference(vk::StencilFaceFlagBits::eBack, s.stencil_back.reference);
		}
#if !defined(__APPLE__)
		if (s.color_count != 0) m_cb.setColorWriteEnableEXT(s.color_count, s.color_write.data());
#endif
	}
	void EmpiezaPase(const RenderState& state) {
		// (CommandBuffer::BeginRendering, context.cpp: los mismos adjuntos.)
		std::array<vk::RenderingAttachmentInfo, RENDER_COLOR_ATTACHMENTS_MAX> colors {};
		for (uint32_t i = 0; i < state.num_color_attachments; i++) {
			const auto& attachment            = state.color_attachments[i];
			colors[i].imageView               = attachment.image_view;
			colors[i].imageLayout             = attachment.image_layout;
			colors[i].loadOp                  = attachment.is_clear ? vk::AttachmentLoadOp::eClear : vk::AttachmentLoadOp::eLoad;
			colors[i].storeOp                 = vk::AttachmentStoreOp::eStore;
			colors[i].clearValue.color.uint32 = attachment.clear_value;
		}
		const auto&                 ds = state.depth_stencil_attachment;
		vk::RenderingAttachmentInfo depth {};
		depth.imageView                     = ds.image_view;
		depth.imageLayout                   = ds.image_layout;
		depth.loadOp                        = ds.depth_clear ? vk::AttachmentLoadOp::eClear : vk::AttachmentLoadOp::eLoad;
		depth.storeOp                       = OpGuardaProf(ds.image_layout);
		depth.clearValue.depthStencil.depth = std::bit_cast<float>(ds.clear_value[0]);
		vk::RenderingAttachmentInfo stencil {};
		stencil.imageView                       = ds.image_view;
		stencil.imageLayout                     = ds.image_layout;
		stencil.loadOp                          = ds.stencil_clear ? vk::AttachmentLoadOp::eClear : vk::AttachmentLoadOp::eLoad;
		stencil.storeOp                         = OpGuardaStencil(ds.image_layout);
		stencil.clearValue.depthStencil.stencil = ds.clear_value[1];
		vk::RenderingInfo rendering {};
		rendering.renderArea.extent    = vk::Extent2D {state.width, state.height};
		rendering.layerCount           = state.num_layers;
		rendering.colorAttachmentCount = state.num_color_attachments;
		rendering.pColorAttachments    = colors.data();
		rendering.pDepthAttachment     = ds.has_depth ? &depth : nullptr;
		rendering.pStencilAttachment   = ds.has_stencil ? &stencil : nullptr;
		m_cb.beginRendering(rendering);
	}
	void EmiteDraw(const Emision& e) {
		// (EmitDrawPrimitives; los casos que alli salen con EXIT ya cortaron en EmisionValida.)
		switch (e.prim) {
			case Primitiva::Normal:
				if (e.indirecta && e.indexada)
					m_cb.drawIndexedIndirect(vk::Buffer(reinterpret_cast<VkBuffer>(e.args_buffer)), e.args_off, e.args_count, e.args_stride);
				else if (e.indirecta)
					m_cb.drawIndirect(vk::Buffer(reinterpret_cast<VkBuffer>(e.args_buffer)), e.args_off, e.args_count, e.args_stride);
				else if (e.indexada) m_cb.drawIndexed(e.cuenta, e.instancias, 0, e.vertex_offset, e.first_instance);
				else m_cb.draw(e.cuenta, e.instancias, e.first_vertex, e.first_instance);
				break;
			case Primitiva::RectListLegacy: m_cb.draw(4, e.instancias, e.first_vertex, e.first_instance); break;
			case Primitiva::QuadListLegacy:
				for (uint32_t i = 0; i < e.cuenta; i += 4) {
					if (e.indexada) m_cb.drawIndexed(4, e.instancias, i, e.vertex_offset, e.first_instance);
					else m_cb.draw(4, e.instancias, i + e.first_vertex, e.first_instance);
				}
				break;
			default: break;
		}
	}

	Dev&                                  m_dev;
	DescHilo<Dev>&                        m_desc;
	Anillo&                               m_anillo;
	Vallas&                               m_vallas;
	CB                                    m_cb {};
	TexMt::PlanLayouts*                   m_plan = nullptr;
	Segmento                              m_seg;
	bool                                  m_listo   = false;
	bool                                  m_abierto = false;
	RenderState                           m_pase {};
	uint32_t                              m_instancia = 0;
	std::vector<Img>                      m_imgs;
	std::vector<vk::DescriptorBufferInfo> m_buf;
	std::vector<vk::WriteDescriptorSet>   m_esc;
	Set                                   m_set_ant {};
};

} // namespace Libs::Graphics::Mt::Grabacion

#endif
