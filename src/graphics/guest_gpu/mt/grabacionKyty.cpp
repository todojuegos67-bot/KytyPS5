// (kyty-base-multihilo, paso 5-2) Grabacion T de una draw en el secundario del Lane del hilo con las piezas reales de
// Kyty: ver mt/grabacionKyty.h y docs/DISENO-MULTIHILO.md §20. Nadie lo llama todavia (KYTY_MT=0 y =1: sin cambios).
#include "graphics/guest_gpu/mt/grabacionKyty.h"

#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "graphics/host_gpu/renderer/cache/streamBuffer.h"
#include "graphics/host_gpu/renderer/image/image.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"
#include "graphics/host_gpu/renderer/rangosVertices.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/shader/shader.h"
#include "local/frame-gen.h"
#include "graphics/guest_gpu/mt/ejecutaFlujo.h" // [MT-EJECUTA]
#ifdef KYTY_LOCAL_VULKAN_RECORDING // [MT-EJECUTA]
#include "local/vulkan-recording.h" // [MT-EJECUTA]
#include "graphics/guest_gpu/mt/purgaDinamico.h" // (int-tramos: estado dinamico tras el secundario) [MT-EJECUTA]
#endif // [MT-EJECUTA]

#include <algorithm>
#include <x86intrin.h> // [MT-EJECUTA]
#include <cstdlib> // [MT-EJECUTA]
#include <atomic>
#include <bit>
#include <limits>

namespace Libs::Graphics::Mt::GrabacionKyty {

using Trad::Motivo;

static_assert(Grabacion::MaxVertices == ShaderVertexInputInfo::RES_MAX);
static_assert(sizeof(ShaderRecompiler::IR::PushData) % sizeof(uint32_t) == 0);

namespace {
// (Los mismos tamanos que DescriptorHeap / DescriptorSetBuilderMt.)
constexpr uint32_t   PoolSets  = 1024;
constexpr std::array PoolSizes = {
    vk::DescriptorPoolSize {vk::DescriptorType::eStorageBuffer, 8192},
    vk::DescriptorPoolSize {vk::DescriptorType::eSampledImage, 8192},
    vk::DescriptorPoolSize {vk::DescriptorType::eStorageImage, 1024},
    vk::DescriptorPoolSize {vk::DescriptorType::eSampler, 1024},
};
} // namespace

// ------------------------------------------------------------------------------------------------------ Dev
Dev::Pool Dev::CreaPool() {
	vk::DescriptorPoolCreateInfo create {};
	create.maxSets       = PoolSets;
	create.poolSizeCount = static_cast<uint32_t>(PoolSizes.size());
	create.pPoolSizes    = PoolSizes.data();
	vk::DescriptorPool pool = nullptr;
	if (device.createDescriptorPool(&create, nullptr, &pool) != vk::Result::eSuccess) return nullptr;
	return pool;
}

bool Dev::Asigna(Pool pool, SetLayout layout, Set& out) {
	if (!pool) return false;
	vk::DescriptorSetAllocateInfo allocate {};
	allocate.descriptorPool     = pool;
	allocate.descriptorSetCount = 1;
	allocate.pSetLayouts        = &layout;
	// (Un pool solo lo usa su hilo: vkAllocateDescriptorSets exige sincronizar el pool, no el device.)
	return device.allocateDescriptorSets(&allocate, &out) == vk::Result::eSuccess;
}

void Dev::Reinicia(Pool pool) {
	if (pool) (void)device.resetDescriptorPool(pool, {});
}

void Dev::Escribe(uint32_t n, const vk::WriteDescriptorSet* w) {
	// (Sets de los pools de este hilo, que nadie mas escribe ni liga hasta la union: sin sincronizacion externa.)
	device.updateDescriptorSets(n, w, 0, nullptr);
}

vk::Buffer Dev::AnilloHandle() const { return anillo_handle; }

void Dev::AnilloFlush(uint64_t off, uint64_t tam) { // (vmaFlushAllocation: con su propio cerrojo)
	if (anillo != nullptr) anillo->Flush(off, tam);
}

// ------------------------------------------------------------------------------------------------------ Hilo
PiezasHilo Piezas(RenderContext& context, StreamBuffer& anillo) {
	PiezasHilo p;
	p.device        = context.GetGraphics().device;
	p.nulo          = context.GetBufferCache().GetBuffer(NULL_BUFFER_ID).Handle();
	p.anillo        = &anillo;
	p.anillo_handle = anillo.Handle();
	p.anillo_mem    = anillo.Mapped();
	p.escrituras    = std::make_unique<DescriptorSetBuilderMt>(context);
	return p;
}

Hilo::Hilo(RenderContext& context, MhSecondaries::Pools& pools, uint32_t indice, StreamBuffer& anillo, uint32_t num_pools)
    : Hilo(Piezas(context, anillo), pools, indice, num_pools) {}

Hilo::Hilo(PiezasHilo piezas, MhSecondaries::Pools& pools, uint32_t indice, uint32_t num_pools)
    : m_lane(pools.ForThread(indice)), m_dev {piezas.device, piezas.anillo, piezas.anillo_handle},
      m_g(m_dev, m_desc, m_anillo, m_vallas), m_escrituras(std::move(piezas.escrituras)) {
	// M: todo lo que crea objetos Vulkan o lee la cache de buferes, aqui (hilo de render).
	m_desc.Crea(m_dev, num_pools);
	m_anillo.Configura(piezas.anillo_mem.data(), piezas.anillo_mem.size());
	m_nulo = piezas.nulo;
}

Hilo::~Hilo() = default; // (los pools: con el device; el dueno espera a la GPU antes, como con los Lanes)

void Hilo::Abre(TexMt::PlanLayouts* plan, uint64_t completado) {
	MhSecondaries::Inheritance herencia {}; // (inside_rendering = false: el pase va dentro del secundario)
	// (revision 3b-2, 3) Un fallo de Vulkan aqui no aborta: el segmento queda sin abrir y cada draw corta
	// (GrabacionNoCubierta) hasta el siguiente Abre.
	const vk::CommandBuffer cb = m_lane.TryBegin(herencia, completado);
	if (!cb) {
		m_abierto = false;
		++m_fallos_abre;
		return;
	}
	m_g.Abre(cb, plan, completado);
	m_abierto = true;
}

void Hilo::IniciaDraw() { m_marca = m_anillo.Marcar(); }

bool Hilo::Sube(const void* datos, uint64_t tam, uint64_t alin, vk::DescriptorBufferInfo& out) {
	if (!m_abierto || datos == nullptr) return false;
	uint64_t off = 0;
	if (!m_anillo.Reserva(tam, alin, m_g.VallaActual(), off)) return false;
	std::memcpy(m_anillo.Memoria() + off, datos, static_cast<size_t>(tam));
	m_dev.AnilloFlush(off, tam);
	out = vk::DescriptorBufferInfo {m_dev.AnilloHandle(), off, tam};
	return true;
}

bool Hilo::Escrituras(std::span<const PreparedBindings* const> prepared, DrawT& d) {
	DescriptorSetBuilderMt::Output o;
	if (!m_escrituras->BuildWrites(vk::PipelineBindPoint::eGraphics, prepared, o)) return false;
	d.escrituras.clear();
	d.buferes.clear();
	d.imagenes.clear();
	for (const auto& w: o.writes) {
		Grabacion::Escritura e;
		e.w             = w;
		e.w.pBufferInfo = nullptr;
		e.w.pImageInfo  = nullptr;
		if (w.pBufferInfo != nullptr) {
			e.bufer0 = static_cast<int32_t>(d.buferes.size());
			d.buferes.insert(d.buferes.end(), w.pBufferInfo, w.pBufferInfo + w.descriptorCount);
		}
		if (w.pImageInfo != nullptr) {
			e.imagen0 = static_cast<int32_t>(d.imagenes.size());
			d.imagenes.insert(d.imagenes.end(), w.pImageInfo, w.pImageInfo + w.descriptorCount);
		}
		d.escrituras.push_back(e);
	}
	d.hay_push    = o.has_push_data;
	d.push_etapas = o.push_stages;
	d.push.assign(o.push_data.dwords.begin(), o.push_data.dwords.end());
	d.globales.v = o.globales; // (M2)
	return true;
}

Motivo Hilo::GrabaImpl(const DrawT& d, size_t elem) {
	if (!m_abierto) return Motivo::GrabacionNoCubierta;
	const auto m = m_g.Graba(d, elem);
	if (m != Motivo::Ninguno) m_anillo.Restaura(m_marca);
	return m;
}

SegmentoKyty Hilo::Cierra(uint64_t orden) {
	SegmentoKyty s;
	s.seg     = m_g.Cierra();
	s.sec     = m_lane.End(orden);
	m_abierto = false;
	return s;
}

void Hilo::Descarta() {
	if (m_abierto) m_g.Descarta(); // (Abre fallido: no hay segmento)
	m_lane.Discard();
	m_abierto = false;
}

// ------------------------------------------------------------------------------------------------------ DrawT
namespace {
Grabacion::Primitiva PrimitivaDe(Prospero::PrimitiveType t) {
	switch (t) {
		case Prospero::PrimitiveType::kPointList:
		case Prospero::PrimitiveType::kLineList:
		case Prospero::PrimitiveType::kLineStrip:
		case Prospero::PrimitiveType::kTriList:
		case Prospero::PrimitiveType::kTriFan:
		case Prospero::PrimitiveType::kTriStrip:
		case Prospero::PrimitiveType::kRectList: return Grabacion::Primitiva::Normal;
		case Prospero::PrimitiveType::kRectListLegacy: return Grabacion::Primitiva::RectListLegacy;
		case Prospero::PrimitiveType::kQuadListLegacy: return Grabacion::Primitiva::QuadListLegacy;
		default: return Grabacion::Primitiva::Desconocida;
	}
}
} // namespace

Motivo ConstruyeDrawT(const EntradaDraw& in, DrawT& out) {
	out.Limpia();
	if (in.entrada == nullptr || in.plan == nullptr || in.sondeo == nullptr || in.regs == nullptr || in.ucfg == nullptr ||
	    in.graphics == nullptr || in.nulo == nullptr)
		return Motivo::GrabacionNoCubierta;
	const auto& p = *in.plan;
	const auto& s = *in.sondeo;
	const auto& e = *in.entrada;
	// Orden de las vistas del sondeo: colores, profundidad, texturas VS, texturas PS (extractor.h).
	const size_t n_dest = p.num_colores + (p.con_prof ? 1u : 0u);
	if (s.vistas.size() < n_dest) return Motivo::GrabacionNoCubierta;

	// ---- Pase (AcquireRenderTargets: tamano, capas y adjuntos; los valores de limpieza de HTile son de la M, que los
	// compara: si la M ve una limpieza de metadatos, su RenderState no es esta y descarta).
	RenderState& st = out.pase;
	st.width = st.height = st.num_layers = std::numeric_limits<uint32_t>::max();
	st.num_color_attachments = p.num_colores;
	for (uint32_t i = 0; i < p.num_colores; ++i) {
		const auto& c = p.colores[i];
		const auto& v = s.vistas[i];
		auto&       a = st.color_attachments[i];
		a.image_view   = vk::ImageView(reinterpret_cast<VkImageView>(static_cast<uintptr_t>(v.vista)));
		a.image_layout = static_cast<vk::ImageLayout>(v.layout);
		const auto ext = c.Extent();
		st.width       = std::min(st.width, ext.width);
		st.height      = std::min(st.height, ext.height);
		st.num_layers  = std::min(st.num_layers, c.desc.view_info.layer_count);
		// (I1) El acceso de la serie (AcquireRenderTargets: attachment_access de color).
		out.usos.push_back({v.serial, v.layout, Grabacion::Rol::Adjunto,
		                    static_cast<uint64_t>(static_cast<VkAccessFlags2>(vk::AccessFlagBits2::eColorAttachmentRead |
		                                                                      vk::AccessFlagBits2::eColorAttachmentWrite))});
	}
	if (p.con_prof) {
		const auto& d  = p.prof;
		const auto& v  = s.vistas[p.num_colores];
		auto&       a  = st.depth_stencil_attachment;
		const auto  as = ImageViewOps::DepthAspectMask(d.desc.view_info.format);
		a.image_view     = vk::ImageView(reinterpret_cast<VkImageView>(static_cast<uintptr_t>(v.vista)));
		a.image_layout   = static_cast<vk::ImageLayout>(v.layout);
		a.clear_value[0] = std::bit_cast<uint32_t>(d.depth_clear_value);
		a.clear_value[1] = d.stencil_clear_value;
		a.has_depth      = static_cast<bool>(as & vk::ImageAspectFlagBits::eDepth);
		a.depth_clear    = d.depth_clear_enable; // (sin limpieza de metadatos: la M lo compara)
		a.has_stencil    = static_cast<bool>(as & vk::ImageAspectFlagBits::eStencil);
		a.stencil_clear  = d.stencil_clear_enable;
		st.width         = std::min(st.width, d.desc.info.extent.width);
		st.height        = std::min(st.height, d.desc.info.extent.height);
		st.num_layers    = std::min(st.num_layers, d.desc.view_info.layer_count);
		// (I1) El acceso base de la serie (AcquireRenderTargets); el eShaderRead que la serie anade segun el estado actual
		// de la imagen lo decide la M en AcquireRenderTargets (MaterializaDraw, estado real, como la serie); la prevalidacion
		// (PROHIBIDO GRABAR) manda el segmento a serie si ese Transit pondria una barrera.
		out.usos.push_back({v.serial, v.layout, Grabacion::Rol::AdjuntoProf,
		                    static_cast<uint64_t>(static_cast<VkAccessFlags2>(vk::AccessFlagBits2::eDepthStencilAttachmentRead |
		                                                                      vk::AccessFlagBits2::eDepthStencilAttachmentWrite))});
		if (a.image_layout == vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT) out.feedback = vk::ImageAspectFlagBits::eDepth;
	}
	if (p.num_colores == 0 && !p.con_prof) {
		const auto& limits = in.graphics->GetPhysicalDeviceProperties().limits;
		st.width  = limits.maxFramebufferWidth;
		st.height = limits.maxFramebufferHeight;
	}
	if (st.num_layers == std::numeric_limits<uint32_t>::max()) st.num_layers = 1;
	if (st.width == 0 || st.height == 0 || st.width == std::numeric_limits<uint32_t>::max() ||
	    st.height == std::numeric_limits<uint32_t>::max())
		return Motivo::GrabacionNoCubierta;
	for (size_t i = n_dest; i < s.vistas.size(); ++i) // (CommitBindings: textura de lectura -> eShaderRead)
		out.usos.push_back({s.vistas[i].serial, s.vistas[i].layout, Grabacion::Rol::Muestreo,
		                    static_cast<uint64_t>(static_cast<VkAccessFlags2>(vk::AccessFlagBits2::eShaderRead))});
	out.feedback_ext = in.graphics->attachment_feedback_loop_enabled;

	// ---- Vertices (AcquireVertexBuffers con los aciertos: rangos enteros, FullyCommittedMt).
	size_t hit = 0;
	for (uint32_t etapa = 0; etapa < 2; ++etapa)
		for (const auto& r: p.buferes[etapa]) hit += r.tam != 0 ? 1u : 0u;
	const auto& vs = p.prog.vs;
	if (vs.buffers_num < 0 || vs.buffers_num > ShaderVertexInputInfo::RES_MAX) return Motivo::GrabacionNoCubierta;
	if (hit + p.vertices.size() + (p.indices.tam != 0 ? 1u : 0u) != s.buferes.size()) return Motivo::GrabacionNoCubierta;
	out.num_vb = static_cast<uint32_t>(vs.buffers_num);
	for (int i = 0; i < vs.buffers_num; ++i) {
		const auto& vertex = vs.buffers[i];
		if (VertexBufferDescriptorSize(vertex, vs) == 0) {
			out.vb[i]     = in.nulo;
			out.vb_off[i] = 0;
			continue;
		}
		size_t j = 0;
		while (j < p.vertices.size() && !(vertex.addr >= p.vertices[j].dir && vertex.addr < p.vertices[j].dir + p.vertices[j].tam))
			++j;
		if (j == p.vertices.size()) return Motivo::GrabacionNoCubierta;
		if (s.buferes[hit + j].copia && s.buferes[hit + j].copia_buf) { // (int-cachet §41: la copia de T, ya hecha en GrabaUltimaDeFoto) [MT-EJECUTA]
			out.vb[i] = s.buferes[hit + j].copia_buf, out.vb_off[i] = s.buferes[hit + j].copia_off + vertex.addr - p.vertices[j].dir; // [MT-EJECUTA]
			continue; // [MT-EJECUTA]
		} // [MT-EJECUTA]
		const auto& h = s.buferes[hit + j];
		if (h.buffer == nullptr) return Motivo::GrabacionNoCubierta;
		out.vb[i]     = h.buffer->Handle(); // (campo inmutable del Buffer, dentro de la ReadSection del trozo)
		out.vb_off[i] = h.offset + vertex.addr - p.vertices[j].dir;
	}
	// ---- Indices (PrepareIndexBuffer: siempre de la cache; los de 8 bits cortaron en el extractor).
	if (e.indexada && p.indices.tam != 0) {
		const auto& h = s.buferes.back();
		if (h.copia && h.copia_buf) out.ib = h.copia_buf, out.ib_off = h.copia_off; // (int-cachet §41) [MT-EJECUTA]
		else { // [MT-EJECUTA]
		if (h.buffer == nullptr) return Motivo::GrabacionNoCubierta;
		out.ib      = h.buffer->Handle();
		out.ib_off  = h.offset;
		} // [MT-EJECUTA]
		out.ib_tipo = p.indices.tam == uint64_t {e.cuenta} * 4 ? vk::IndexType::eUint32 : vk::IndexType::eUint16;
	}
	// ---- Pipeline (FindGraphicsMt). El handle desalojado lo rehace BindPipelineHandle: es M (corte). (B1) El par
	// (handle, generacion) coherente (seqlock, pipelineMt.h), leido dentro de la Seccion del trozo: el handle no se
	// destruye antes de cerrarla (EBR de RetiraPipelineMt); la union compara la generacion.
	const PipelineCache::Pipeline* pipe = s.pipe;
	if (pipe == nullptr) return Motivo::FalloPipeline;
	PipelineMt::Lectura<VkPipeline> lect;
	if (!LeePipelineMt(*pipe, lect) || lect.handle == VK_NULL_HANDLE) return Motivo::GrabacionNoCubierta;
	out.pipeline     = vk::Pipeline(lect.handle);
	out.pipeline_gen = lect.generacion;
	out.pipeline_obj = pipe;
	out.layout       = pipe->pipeline_layout;
	out.set_layout   = pipe->descriptor_set_layout;
	out.push_desc    = pipe->uses_push_descriptors;
	// ---- Estado dinamico (el mismo calculo, sin publicar).
	if (!ResuelveDinamicoMt(*in.regs, *in.graphics, vs, p.colores.data(), p.num_colores, p.prof, p.con_prof, out.din))
		return Motivo::PaseNativo;
	// ---- Emision (ExecutePreparedDraw / EmitDrawPrimitives, sin gpu_args ni direct_run: cortados).
	out.em.prim           = PrimitivaDe(in.ucfg->GetPrimType());
	out.em.indexada       = p.emision.indexada;
	out.em.cuenta         = e.cuenta;
	out.em.instancias     = e.instancias;
	out.em.vertex_offset  = p.emision.vertex_offset;
	out.em.first_vertex   = p.emision.first_vertex;
	out.em.first_instance = p.emision.first_instance;
	out.em.buffers_num    = vs.buffers_num;
	return Motivo::Ninguno;
}

// ------------------------------------------------------------------------------------------------------ Union
Grabacion::Globales GlobalesActuales(BufferCache& cache) {
	Grabacion::Globales g;
	g.v[0] = BufferCache::BdaTableGeneration();
	g.v[1] = reinterpret_cast<uintptr_t>(cache.GetBdaPageTableBuffer());
	g.v[2] = reinterpret_cast<uintptr_t>(cache.GetFaultBuffer());
	g.v[3] = reinterpret_cast<uintptr_t>(cache.GetLodStatsBuffer());
	return g;
}

const char* Nombre(FalloUnion f) noexcept {
	switch (f) {
		case FalloUnion::DentroDeCerrojo: return "I-a: union dentro de un cerrojo de la cache de pipelines o de los compiladores";
		case FalloUnion::SinPrevalidar: return "I-b: union de un segmento sin prevalidar (PROHIBIDO GRABAR)";
		case FalloUnion::SinMaterializar: return "I-b: Execute de un segmento sin materializar sus draws (MaterializaDraw)";
		case FalloUnion::PrevalidaIncoherente:
			return "I-b: la materializacion real termino una draw que la prevalidacion dio por buena";
		case FalloUnion::SeccionCerrada: return "I-c: TexMt::Seccion del trozo nula o cerrada antes de su union y Execute";
		default: return "ninguno";
	}
}

FalloUnion CompruebaUnion(const Union& u, bool sin_salir, bool para_ejecutar) {
	FalloUnion f = FalloUnion::Ninguno;
	if (PipelineMt::CerrojosEnEsteHilo() != 0) f = FalloUnion::DentroDeCerrojo;
	else if (!u.prevalidado) f = FalloUnion::SinPrevalidar;
	else if (para_ejecutar && !u.materializado) f = FalloUnion::SinMaterializar;
	else if (u.seccion == nullptr || !u.seccion->ok()) f = FalloUnion::SeccionCerrada;
	if (f != FalloUnion::Ninguno && !sin_salir) EXIT("[mt] %s\n", Nombre(f));
	return f;
}

bool SeDescartaria(const CommandBuffer& primario, const SegmentoKyty& s, const Union& u) {
	const auto& seg = s.seg;
	if (Grabacion::ReabreConLimpieza(primario.IsRendering(), primario.CurrentRenderState(), seg.primer_pase)) return true;
	if (PublicacionDinamicaActiva()) return true;
	// (M2) Los buferes globales que AppendNativeWrites leyo en T (tabla BDA crecida: otra generacion).
	if (seg.hay_globales && !(seg.globales == u.globales)) return true;
	// (B1) Pipelines: primero la promocion que haria la serie (FindGraphics con cerrojo -> PromoteOptimized); luego se
	// compara la GENERACION apuntada en T con la de ahora (desalojado, rehecho o promovido: descarte; el valor del handle
	// no sirve: ABA).
	if (u.promueve && !u.control_sin_promover) u.promueve();
	for (const auto& ef: seg.efectos) {
		if (ef.tipo != Grabacion::Efecto::Tipo::UsoPipeline) continue;
		const auto& p = *static_cast<const PipelineCache::Pipeline*>(ef.pipeline_obj);
		if (u.control_compara_handle ? p.pipeline != ef.pipeline : PipelineMt::Generacion(p.mt_generacion) != ef.generacion)
			return true;
	}
	return false;
}

void Suelta(SegmentoKyty& s) {
	s.seg.valla->Marcar(Grabacion::Libre);
	if (s.sec.tick != nullptr) s.sec.tick->store(0, std::memory_order_release); // (el Slot vuelve libre)
}

bool Ejecuta(CommandBuffer& primario, MhSecondaries::Pools& pools, SegmentoKyty& s, uint64_t tick_entrega, const Union& u) {
	(void)CompruebaUnion(u, false, true); // (5c: I-a, I-b, I-c; EXIT si falla, antes de tocar nada)
	auto& seg = s.seg;
	if (!seg.draws) {
		seg.valla->Marcar(Grabacion::Libre);
		return true;
	}
	// Descartes sin efectos (salvo la promocion, que la serie haria igual en su FindGraphics). Luego, en orden, los efectos
	// de BindPipelineHandle (notas de escena, last_flip) y de BeginRendering (FrameGen), como al grabar en serie.
	if (SeDescartaria(primario, s, u)) {
		Suelta(s);
		return false;
	}
	primario.EndRendering();
	// (PROHIBIDO GRABAR) Sin transiciones aqui: las hizo AcquireRenderTargets en MaterializaDraw, y la prevalidacion
	// aseguro que ningun Transit de las draws del segmento (adjuntos y texturas, layout Y acceso: I1) grababa una barrera.
	for (const auto& ef: seg.efectos) {
		if (ef.tipo == Grabacion::Efecto::Tipo::UsoPipeline)
			(void)BindPipelineHandle(*static_cast<const PipelineCache::Pipeline*>(ef.pipeline_obj));
		else
			FrameGen::OnBeginRendering(primario, ef.pase);
	}
	MhSecondaries::Recorded lote[] {s.sec};
	(void)pools.Execute(primario.Handle(), lote, tick_entrega);
	seg.valla->Marcar(tick_entrega);
	primario.InvalidateGraphicsState();
	if (Grabacion::DejaPaseConLimpieza(seg.ultimo_pase)) primario.ResumeRendering(seg.ultimo_pase);
	return true;
}

namespace {
// (int-tramos) Los vkCmdSet* de PurgaDinamico sobre el primario, con el dispatcher que toque.
template <class D>
struct PurgaVk {
	vk::CommandBuffer c;
	const D&          d;
	void Viewport(float f) const { const vk::Viewport v {0.0f, 0.0f, 1.0f + f, 1.0f + f, 0.0f, 1.0f}; c.setViewportWithCount(1, &v, d); }
	void Scissor(int32_t k) const { const vk::Rect2D r {{k, k}, {1u, 1u}}; c.setScissorWithCount(1, &r, d); }
	void LineWidth(float w) const { c.setLineWidth(w, d); }
	void BlendConstants(float f) const { const float b[4] {f, f, f, f}; c.setBlendConstants(b, d); }
	void DepthTest(bool b) const { c.setDepthTestEnable(b, d); }
	void DepthWrite(bool b) const { c.setDepthWriteEnable(b, d); }
	void DepthCompare(uint32_t o) const { c.setDepthCompareOp(static_cast<vk::CompareOp>(o), d); }
	void DepthBiasEnable(bool b) const { c.setDepthBiasEnable(b, d); }
	void DepthBias(float f) const { c.setDepthBias(f, 0.0f, -f, d); }
	void StencilCompareMask(uint32_t m) const { c.setStencilCompareMask(vk::StencilFaceFlagBits::eFrontAndBack, m, d); }
	void StencilWriteMask(uint32_t m) const { c.setStencilWriteMask(vk::StencilFaceFlagBits::eFrontAndBack, m, d); }
	void StencilReference(uint32_t m) const { c.setStencilReference(vk::StencilFaceFlagBits::eFrontAndBack, m, d); }
	void ColorWrite(uint32_t n, bool b) const {
#if !defined(__APPLE__)
		const vk::Bool32 v[8] {b, b, b, b, b, b, b, b};
		c.setColorWriteEnableEXT(n, v, d);
#else
		(void)n, (void)b;
#endif
	}
};
template <class D>
void PurgaPrimario(vk::CommandBuffer c, const D& d) {
	const uint64_t t0 = __rdtsc();
	PurgaVk<D> p {c, d};
	Mt::PurgaDinamico::Purga(p, 8u);
	Mt::PurgaDinamico::g_ciclos.fetch_add(__rdtsc() - t0, std::memory_order_relaxed), Mt::PurgaDinamico::g_llamadas.fetch_add(1, std::memory_order_relaxed);
}
} // namespace
// [MT-EJECUTA inicio] (paso 3c-a, docs §31)
bool EjecutaActivo() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MT_EJECUTA");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

namespace {
// El paquete ExecuteCommands: [cabecera][handles]. Se reproduce en Kyty.Record con su dispatcher, en orden con los draws.
struct CabEjecuta {
	VkCommandBuffer primario = VK_NULL_HANDLE;
	uint32_t        n        = 0;
};
#ifdef KYTY_LOCAL_VULKAN_RECORDING
void ReplayEjecuta(std::span<const LocalVulkanRecording::Segment> segs, const vk::detail::DispatchLoaderDynamic& d) {
	const auto& c = *static_cast<const CabEjecuta*>(segs[0].data);
	EXIT_IF(segs[1].size != c.n * sizeof(VkCommandBuffer));
	d.vkCmdExecuteCommands(c.primario, c.n, static_cast<const VkCommandBuffer*>(segs[1].data));
	PurgaPrimario(vk::CommandBuffer(c.primario), d); // (int-tramos: estado dinamico indefinido tras el secundario)
	// Tras un secundario el estado ligado del primario no vale: la reutilizacion de pipeline/estado dinamico de los
	// paquetes de draw (StateEpoch) se corta, como tras una llamada directa que cambia estado.
	LocalVulkanRecording::InvalidateReplayState();
}
#endif
void EmiteEjecuta(vk::CommandBuffer primario, std::span<const vk::CommandBuffer> h) {
	static_assert(sizeof(vk::CommandBuffer) == sizeof(VkCommandBuffer));
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	const CabEjecuta cab {static_cast<VkCommandBuffer>(primario), static_cast<uint32_t>(h.size())};
	const LocalVulkanRecording::Segment segs[] {{&cab, sizeof(cab)}, {h.data(), h.size_bytes()}};
	if (LocalVulkanRecording::PacketsEnabled()) {
		if (!LocalVulkanRecording::EnqueuePacket(ReplayEjecuta, segs)) LocalVulkanRecording::ReplayInline(ReplayEjecuta, segs);
		return;
	}
#endif
	primario.executeCommands(static_cast<uint32_t>(h.size()), h.data());
	PurgaPrimario(primario, VULKAN_HPP_DEFAULT_DISPATCHER); // (int-tramos: estado dinamico indefinido tras el secundario)
	LocalVulkanRecording::InvalidateReplayState();
}

struct FlujoKyty {
	CommandBuffer&                          primario;
	std::span<SegmentoKyty* const>          segs;
	const Union&                            u;
	const std::function<void(size_t)>&      previas;
	bool Vacio(size_t i) const { return !segs[i]->seg.draws; }
	void LibreVacio(size_t i) const { segs[i]->seg.valla->Marcar(Grabacion::Libre); }
	bool Descarta(size_t i) const { return SeDescartaria(primario, *segs[i], u); }
	void Suelta(size_t i) const { GrabacionKyty::Suelta(*segs[i]); }
	bool HayPrevias(size_t) const { return static_cast<bool>(previas); }
	void Previas(size_t i) const { previas(i); }
	bool Abierto() const { return primario.IsRendering(); }
	void Cierra() const { primario.EndRendering(); }
	void Efectos(size_t i) const {
		for (const auto& ef: segs[i]->seg.efectos) {
			if (ef.tipo == Grabacion::Efecto::Tipo::UsoPipeline)
				(void)BindPipelineHandle(*static_cast<const PipelineCache::Pipeline*>(ef.pipeline_obj));
			else
				FrameGen::OnBeginRendering(primario, ef.pase);
		}
	}
	vk::CommandBuffer Handle(size_t i) const { return segs[i]->sec.handle; }
	void Emite(std::span<const vk::CommandBuffer> h) const { EmiteEjecuta(primario.Handle(), h); }
	void Marca(size_t i, uint64_t tick) const {
		if (segs[i]->sec.tick != nullptr) segs[i]->sec.tick->store(tick, std::memory_order_release);
		segs[i]->seg.valla->Marcar(tick);
	}
	void Invalida() const { primario.InvalidateGraphicsState(); }
	bool Reanuda(size_t i) const { return Grabacion::DejaPaseConLimpieza(segs[i]->seg.ultimo_pase); }
	void Resume(size_t i) const { primario.ResumeRendering(segs[i]->seg.ultimo_pase); }
};
} // namespace

size_t EjecutaEnFlujo(CommandBuffer& primario, std::span<SegmentoKyty* const> segs, uint64_t tick_entrega, const Union& u,
                      const std::function<void(size_t)>& previas) {
	if (!EjecutaActivo()) {
		for (auto* s: segs) Suelta(*s);
		return 0;
	}
	(void)CompruebaUnion(u, false, true);
	if (tick_entrega == Grabacion::Libre || tick_entrega == Grabacion::Ocupada) EXIT("[mt] EjecutaEnFlujo con un tick invalido\n");
	for (size_t i = 1; i < segs.size(); ++i)
		if (segs[i]->sec.order < segs[i - 1]->sec.order) EXIT("[mt] EjecutaEnFlujo: segmentos fuera de orden\n");
	FlujoKyty p {primario, segs, u, previas};
	thread_local std::vector<vk::CommandBuffer> pendientes;
	thread_local std::vector<size_t>            indices;
	return EjecutaFlujo::Ejecuta(p, segs.size(), tick_entrega, pendientes, indices);
}

// [MT-EJECUTA fin]
} // namespace Libs::Graphics::Mt::GrabacionKyty
