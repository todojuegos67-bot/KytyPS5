// (kyty-base-multihilo, paso 5-2) Grabacion T de una draw en el secundario del Lane del hilo con las piezas reales de
// Kyty: ver mt/grabacionKyty.h y docs/DISENO-MULTIHILO.md §20. Nadie lo llama todavia (KYTY_MT=0 y =1: sin cambios).
#include "graphics/guest_gpu/mt/grabacionKyty.h"

#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "graphics/host_gpu/renderer/cache/streamBuffer.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"
#include "graphics/host_gpu/renderer/rangosVertices.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/shader/shader.h"
#include "local/frame-gen.h"

#include <algorithm>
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

vk::Buffer Dev::AnilloHandle() const { return anillo->Handle(); }

void Dev::AnilloFlush(uint64_t off, uint64_t tam) { anillo->Flush(off, tam); } // (vmaFlushAllocation: con su propio cerrojo)

// ------------------------------------------------------------------------------------------------------ Hilo
Hilo::Hilo(RenderContext& context, MhSecondaries::Pools& pools, uint32_t indice, StreamBuffer& anillo, uint32_t num_pools)
    : m_context(context), m_lane(pools.ForThread(indice)), m_dev {context.GetGraphics().device, &anillo},
      m_g(m_dev, m_desc, m_anillo, m_vallas), m_escrituras(std::make_unique<DescriptorSetBuilderMt>(context)) {
	// M: todo lo que crea objetos Vulkan o lee la cache de buferes, aqui (hilo de render).
	m_desc.Crea(m_dev, num_pools);
	const auto mem = anillo.Mapped();
	m_anillo.Configura(mem.data(), mem.size());
	m_nulo = context.GetBufferCache().GetBuffer(NULL_BUFFER_ID).Handle();
}

Hilo::~Hilo() = default; // (los pools: con el device; el dueno espera a la GPU antes, como con los Lanes)

void Hilo::Abre(const TexMt::PlanLayouts* plan, uint64_t completado) {
	MhSecondaries::Inheritance herencia {}; // (inside_rendering = false: el pase va dentro del secundario)
	const vk::CommandBuffer    cb = m_lane.Begin(herencia, completado);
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
	m_g.Descarta();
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
		out.usos.push_back({v.serial, v.layout, Grabacion::Rol::Adjunto});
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
		out.usos.push_back({v.serial, v.layout, Grabacion::Rol::Adjunto});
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
	for (size_t i = n_dest; i < s.vistas.size(); ++i)
		out.usos.push_back({s.vistas[i].serial, s.vistas[i].layout, Grabacion::Rol::Muestreo});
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
		const auto& h = s.buferes[hit + j];
		if (h.buffer == nullptr) return Motivo::GrabacionNoCubierta;
		out.vb[i]     = h.buffer->Handle(); // (campo inmutable del Buffer, dentro de la ReadSection del trozo)
		out.vb_off[i] = h.offset + vertex.addr - p.vertices[j].dir;
	}
	// ---- Indices (PrepareIndexBuffer: siempre de la cache; los de 8 bits cortaron en el extractor).
	if (e.indexada && p.indices.tam != 0) {
		const auto& h = s.buferes.back();
		if (h.buffer == nullptr) return Motivo::GrabacionNoCubierta;
		out.ib      = h.buffer->Handle();
		out.ib_off  = h.offset;
		out.ib_tipo = p.indices.tam == uint64_t {e.cuenta} * 4 ? vk::IndexType::eUint32 : vk::IndexType::eUint16;
	}
	// ---- Pipeline (FindGraphicsMt). El handle desalojado lo rehace BindPipelineHandle: es M (corte).
	const PipelineCache::Pipeline* pipe = s.pipe;
	if (pipe == nullptr) return Motivo::FalloPipeline;
	const VkPipeline handle = std::atomic_ref<VkPipeline>(*reinterpret_cast<VkPipeline*>(
	                                                          const_cast<vk::Pipeline*>(&pipe->pipeline)))
	                              .load(std::memory_order_acquire);
	if (handle == VK_NULL_HANDLE) return Motivo::GrabacionNoCubierta;
	out.pipeline     = vk::Pipeline(handle);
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
bool Ejecuta(CommandBuffer& primario, MhSecondaries::Pools& pools, SegmentoKyty& s, uint64_t tick_entrega) {
	auto& seg = s.seg;
	if (!seg.draws) {
		seg.valla->Marcar(Grabacion::Libre);
		return true;
	}
	const auto descarta = [&] {
		seg.valla->Marcar(Grabacion::Libre);
		if (s.sec.tick != nullptr) s.sec.tick->store(0, std::memory_order_release); // (el Slot vuelve libre)
		return false;
	};
	if (Grabacion::ReabreConLimpieza(primario.IsRendering(), primario.CurrentRenderState(), seg.primer_pase)) return descarta();
	if (PublicacionDinamicaActiva()) return descarta();
	// Pipelines: primero se compara sin efectos (un pipeline desalojado o rehecho: descarte); luego, en orden, los efectos
	// de BindPipelineHandle (notas de escena, last_flip) y de BeginRendering (FrameGen), como al grabar en serie.
	for (const auto& ef: seg.efectos)
		if (ef.tipo == Grabacion::Efecto::Tipo::UsoPipeline &&
		    static_cast<const PipelineCache::Pipeline*>(ef.pipeline_obj)->pipeline != ef.pipeline)
			return descarta();
	primario.EndRendering();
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

} // namespace Libs::Graphics::Mt::GrabacionKyty
