// (kyty-base-multihilo, paso 5-1b punto 3) Extractor T de una draw con las piezas reales de Kyty (mt/extractorKyty.h,
// docs/DISENO-MULTIHILO.md §19). Cada comprobacion de registros es la del camino de siempre (renderDraw.cpp DrawIndex /
// DrawAuto / PrepareDrawRenderState / RefreshShaders / ExecutePreparedDraw, depthRenderTarget.cpp DepthStencilCopy /
// DepthToColorCopy, renderDraw.cpp ResolveColorTargets, pipelineCache.cpp GetGraphicsPrograms) sin sus M.
// Nadie lo llama todavia (y no esta en el glob de CMake: graphics/guest_gpu/mt/*.cpp): con KYTY_MT=0 nada cambia.
#include "graphics/guest_gpu/mt/extractorKyty.h"
#include "graphics/guest_gpu/mt/cortesDetalle.h" // (int-cachet) [MT-EJECUTA]
#include "graphics/guest_gpu/mt/especialDestinos.h"
#include "graphics/guest_gpu/mt/flips.h"
#include "graphics/guest_gpu/mt/grabacionKyty.h" // [MT-BINDT]
#include "graphics/guest_gpu/mt/ejecuta.h" // [MT-EJECUTA]
#include "graphics/guest_gpu/mt/firmaKyty.h" // [MT-EJECUTA]
#include "local/performance-switches.h" // [MT-EJECUTA]
#include "graphics/host_gpu/renderer/cache/textureCacheMt.h" // [MT-BINDT]

#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/debug.h"
#include "graphics/host_gpu/renderer/decodificaColor.h"
#include "graphics/host_gpu/renderer/decodificaProfundidad.h"
#include "graphics/host_gpu/renderer/pipeline/claveGraficos.h"
#include "graphics/host_gpu/renderer/pipeline/decodificaBufer.h"
#include "graphics/host_gpu/renderer/pipeline/shaderResourceBarrier.h"
#include "graphics/host_gpu/renderer/rangosVertices.h"
#include "graphics/host_gpu/renderer/renderDraw.h"
#include "graphics/host_gpu/renderer/topologiaDraw.h"
#include "graphics/shader/recompiler/ir/passes/BindingLayout.h"
#include "graphics/shader/shaderCompiler.h"
#include "kernel/memory.h"
#include "local/frame-capture.h"
#include "local/frame-gen.h"
#include "local/native-preparation-state.h"
#include "local/niebla2.h"
#include "local/skip-shader.h"
#include "local/xpr-capture.h"
#include "native/rn/rn-escena.h"
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "local/vulkan-recording.h"
#endif

#include <algorithm>
#include <cstdlib>
#include <array>
#include <span>

namespace Libs::Graphics::Mt::ExtractorKyty {

using Trad::Motivo;

namespace {
// FrameGen BeforeSceneDraw: sus dos variables de entorno, leidas igual (frame-gen.cpp, RtParticles).
const std::vector<uint64_t>& VsFijados() {
	static const std::vector<uint64_t> pinned = [] {
		std::vector<uint64_t> out;
		if (const char* v = std::getenv("KYTY_RT_PARTICLES_VS"); v != nullptr)
			for (const char* at = v; *at != '\0';) {
				char*                    end = nullptr;
				const unsigned long long h   = std::strtoull(at, &end, 16);
				if (end == at) break;
				if (h != 0) out.push_back(h);
				if (*end != ',' && *end != ';') break;
				at = end + 1;
			}
		return out;
	}();
	return pinned;
}
bool AnyDepth() {
	static const bool any_depth = [] {
		const char* v = std::getenv("KYTY_RT_PARTICLES_ANYDEPTH");
		return v != nullptr && *v == '1';
	}();
	return any_depth;
}
} // namespace

Modos CapturaModos(const RenderExecutor& ex) {
	Modos m;
	// SkipShader::Paint::SkipDraw no salta nada sin `active`; SkipShader::Skipped, nada sin g_any.
	m.salta_shader = SkipShader::Paint::Get().active || SkipShader::g_any.load(std::memory_order_relaxed);
	// (XprCapture::g_state es thread_local del hilo de render: por eso aqui. Enabled sin mirar capture_this: conservador.)
	m.captura = FrameCapture::Active() || XprCapture::Enabled() || XprCapture::g_state.pending != nullptr ||
	            Kyty::Niebla2::Mode() != 0;
	m.escena_rn        = RnEscena::Modo() >= 2;
	m.rt_particulas    = FrameGen::RtParticlesWanted();
	m.rt_part_censo    = m.rt_particulas && FrameGen::RtParticlesDebug();
	m.rt_part_fijados  = m.rt_particulas && !VsFijados().empty();
	m.rt_part_anyprof  = AnyDepth();
	m.particula_nativa = FrameGen::ParticleNativeWanted();
	m.efecto_draw      = ex.MtModosXpr();
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	m.efecto_draw = m.efecto_draw || LocalVulkanRecording::PacketsEnabled(); // (record_draw)
#endif
	m.tabla = ex.MtTablaActiva();
	m.efecto_draw = ex.MtModosXpr(); // (record_draw no es un efecto: ver Modos::paquetes) // [MT-BINDT]
#ifdef KYTY_LOCAL_VULKAN_RECORDING // [MT-BINDT]
	m.paquetes = LocalVulkanRecording::PacketsEnabled(); // [MT-BINDT]
#endif // [MT-BINDT]
	// (hito 2 de 3c) Lo que CorteT lee: FrameGen::Capturing (solo leer) y si la serie puede tomar runs o XPR/tabla nativas // [MT-EJECUTA]
	// (las guardias !Ejecuta::g_activo de graphicsRun.cpp; diag 16 = XPR nativa apagada por diagnostico). // [MT-EJECUTA]
	m.fg_captura = FrameGen::Capturing(); // [MT-EJECUTA]
	m.run_serie  = true; // (hito 5: la serie toma runs tambien con EJECUTA: T corta toda draw candidata) [MT-EJECUTA]
#ifdef KYTY_LOCAL_VULKAN_RECORDING // (el bloque XPR nativo de ProcessPm4 solo existe con el grabador) [MT-EJECUTA]
	m.xpr_serie  = kyty_local_native_xpr_mode.load(std::memory_order_relaxed) != 0 && // (hito 5: XPR sigue con EJECUTA) [MT-EJECUTA]
	              (kyty_local_native_xpr_diag.load(std::memory_order_relaxed) & 16u) == 0; // [MT-EJECUTA]
#endif // [MT-EJECUTA]
	return m;
}

namespace {

// renderDraw.cpp ConsumeMetadataColorOperation (CbColorMode 2, 5, 6).
bool ConsumeMetadataColorOperationRegs(const HW::Context& ctx) {
	const auto mode = ctx.GetColorControl().mode;
	return mode == 2u || mode == 5u || mode == 6u;
}

// depthRenderTarget.cpp DepthToColorCopy: con cualquiera de los dos bits la draw se consume (copia o salto).
bool DepthToColorCopyRegs(const HW::Context& hw) {
	const auto& rc = hw.GetRenderControl();
	return rc.copy_depth_to_color || rc.copy_stencil_to_color;
}

// depthRenderTarget.cpp DepthStencilCopy, hasta su `return false`.
bool DepthStencilCopyRegs(const HW::Context& hw) {
	const auto& z        = hw.GetDepthRenderTarget();
	const auto& override = hw.GetDepthRenderOverride();
	if (hw.GetColorControl().mode != 0) {
		return false;
	}
	const bool depth_copy = override.force_z_dirty && override.force_z_valid &&
	                        z.z_info.format != Prospero::DepthFormat::kInvalid && z.z_read_base_addr != 0 &&
	                        z.z_write_base_addr != 0 && z.z_read_base_addr != z.z_write_base_addr;
	const bool stencil_copy = override.force_stencil_dirty && override.force_stencil_valid &&
	                          z.stencil_info.format != Prospero::StencilFormat::kInvalid &&
	                          z.stencil_read_base_addr != 0 && z.stencil_write_base_addr != 0 &&
	                          z.stencil_read_base_addr != z.stencil_write_base_addr;
	return depth_copy || stencil_copy;
}

// renderDraw.cpp ResolveColorTargets: true cuando consume la draw (los dos destinos decodifican; FindImage no falla).
bool ResolveColorTargetsRegs(const HW::Context& hw, uint32_t slice) {
	if (hw.GetColorControl().mode != 3) return false;
	if (hw.GetRenderTarget(0).base.addr == 0 || hw.GetRenderTarget(1).base.addr == 0) return false;
	RenderColorInfo src {};
	RenderColorInfo dst {};
	return DecodificaRenderColorTarget(hw, src, slice, 0, true) && DecodificaRenderColorTarget(hw, dst, slice, 1, true);
}

bool IndiceConocido(uint32_t tipo, uint32_t& tam) {
	switch (static_cast<Prospero::IndexType>(tipo)) {
		case Prospero::IndexType::kIndex16: tam = 2; return true;
		case Prospero::IndexType::kIndex32: tam = 4; return true;
		default: tam = 0; return false; // (8 bits: expandidos en la CPU; otro: salida fatal del camino de siempre)
	}
}

Motivo DeProgramaMt(uint32_t motivo) {
	switch (motivo) {
		case 2: return Motivo::MemoriaGpu;
		case 3: return Motivo::PlanDescargado;
		default: return Motivo::FalloPrograma;
	}
}

const ShaderStageRuntime& Etapa(const Fuente::Programas& p, uint32_t etapa) {
	return etapa == 0 ? p.vs.stage : p.ps.stage;
}

} // namespace

Motivo Fuente::EspecialRegistros(const Extractor::Entrada& e) const {
	const auto& ctx = *regs.ctx;
	// DrawIndex / DrawAuto, en su orden.
	if (modos.salta_shader) return Motivo::SaltoShader;
	if (e.cuenta == 0 || e.instancias == 0) return Motivo::DrawVacia;
	if (ConsumeMetadataColorOperationRegs(ctx) || DepthToColorCopyRegs(ctx) || DepthStencilCopyRegs(ctx))
		return Motivo::CopiaEspecial;
	if (!ShaderAddressValid(regs.sh->GetVs().es_regs.data_addr)) return Motivo::DrawVacia; // DrawHasValidVertexShader
	if (e.indexada) {
		uint32_t tam = 0;
		if (!IndiceConocido(e.tipo_indice, tam)) return Motivo::IndicesNoCubiertos;
	}
	if (e.indirecta || e.gpu_args != 0) return Motivo::Indirecta;
	if (e.run_directo) return Motivo::EfectoDraw;
	if (modos.captura) return Motivo::Captura;
	if (modos.escena_rn) return Motivo::PaseNativo;
	if (modos.efecto_draw) return Motivo::EfectoDraw;
	if (ResolveColorTargetsRegs(ctx, e.slice)) return Motivo::CopiaEspecial; // (PrepareDrawRenderState, lo primero)
	return Motivo::Ninguno;
}

bool Fuente::Topologia(const Extractor::Entrada& e, Topo& t, bool& reinicio, bool& lee_indices) const {
	reinicio    = false;
	lee_indices = false;
	if (!GetDrawTopology(*regs.ucfg, !e.indexada, t)) return false;
	if (!e.indexada) return true; // (DrawAuto: sin reinicio)
	DrawIndexBufferSource source {};
	source.address = e.dir_indices;
	uint32_t tam   = 0;
	(void)IndiceConocido(e.tipo_indice, tam);
	source.type               = tam == 4 ? vk::IndexType::eUint32 : vk::IndexType::eUint16;
	source.guest_element_size = tam;
	source.size               = static_cast<uint64_t>(e.cuenta) * tam;
	reinicio                  = ResolvePrimitiveRestart(*regs.ucfg, *regs.ctx, source, &lee_indices);
	return true;
}

bool Fuente::SlotColor(uint32_t slot) const {
	const auto& ctx = *regs.ctx;
	return slot == 0 ||
	       (render_target_mask_slot(ctx.GetRenderTargetMask(), slot) != 0 && ctx.GetRenderTarget(slot).base.addr != 0);
}

bool Fuente::DecodificaColor(Color& c, uint32_t slice, uint32_t slot) const {
	return DecodificaRenderColorTarget(*regs.ctx, c, slice, slot, false);
}

bool Fuente::DecodificaProf(Prof& p, bool& corte) const {
	corte = false;
	return DecodificaRenderDepthTargetMt(*graphics, *regs.ctx, p, corte);
}

// renderDraw.cpp DrawHasActivePixelShader + PixelShaderHasDepthOrCoverageSideEffects.
bool Fuente::PsActivo() const {
	const auto& ctx              = *regs.ctx;
	const auto& sh_regs          = ctx.GetShaderRegisters();
	const bool  has_color_output = (ctx.GetRenderTargetMask() & sh_regs.m_cbShaderMask) != 0;
	const auto& db               = sh_regs.db_shader_control;
	const bool  side_effects     = db.shader_kill_enable || db.shader_z_export_enable || db.shader_mask_export_enable ||
	                          db.shader_dual_export_enable || db.shader_execute_on_noop;
	return ShaderAddressValid(regs.sh->GetPs().ps_regs.data_addr) && (has_color_output || side_effects);
}

// Grupo 2 por destino (ExecutePreparedDraw): la plantilla de mt/especialDestinos.h (la misma que usa la simulacion).
Motivo Fuente::EspecialDestinos(const Extractor::Entrada& e, Extractor::Plan<Fuente>& p) const {
	return Extractor::EspecialDestinos(
	    e, p, modos,
	    [&](uint32_t i, uint64_t& dir, uint64_t& tam) {
		    const auto& data = p.colores[i].desc.info.data;
		    dir              = data.address;
		    tam              = data.size;
	    },
	    [&] {
		    const auto& hw = *regs.ctx;
		    const auto& bc = hw.GetBlendControl(p.colores[0].target_slot);
		    const auto& dc = hw.GetDepthControl();
		    return Extractor::DatosParticula {static_cast<bool>(bc.enable), static_cast<bool>(dc.z_enable),
		                                      static_cast<bool>(dc.z_write_enable)};
	    });
}

// RefreshShaders + GetGraphicsPrograms con PrepareProgramIntoMt y FindProgramMt (mismo orden: pixel antes que vertex,
// el mismo cursor de push data).
Motivo Fuente::BuscaProgramas(const Color* colores, uint32_t num, bool ps_activo, Programas& out) const {
	out.prog = {};
	ResetNativeStageInput(out.ps);
	std::array<Prospero::ColorComponentMapping, RENDER_COLOR_ATTACHMENTS_MAX> target_export_mapping {};
	for (uint32_t i = 0; i < num; i++) target_export_mapping[colores[i].target_slot] = colores[i].export_mapping;
	const auto&               ctx = *regs.ctx;
	thread_local ShaderParams vertex_params, pixel_params;
	if (!PrepareProgramIntoMt(regs.sh->GetVs(), ctx, *regs.ucfg, out.vs, vertex_params)) return Motivo::FalloPrograma;
	if (out.vs.mesh.threads_num[0] != 0) return Motivo::Malla;
	if (ps_activo &&
	    !PrepareProgramIntoMt(regs.sh->GetPs(), ctx.GetShaderRegisters(), target_export_mapping, out.ps, pixel_params))
		return Motivo::FalloPrograma;
	if (ctx.GetClipControl().clip_disable) {
		const auto& viewport = ctx.GetScreenViewport().viewports[0];
		const auto& limits   = graphics->GetPhysicalDeviceProperties().limits;
		auto&       clip     = out.vs.clip_space;
		clip.scale[0]        = viewport.xscale;
		clip.scale[1]        = viewport.yscale;
		clip.offset[0]       = viewport.xoffset;
		clip.offset[1]       = viewport.yoffset;
		clip.half_extent[0]  = static_cast<float>(std::min(limits.maxViewportDimensions[0], 16384u)) * 0.5f;
		clip.half_extent[1]  = static_cast<float>(std::min(limits.maxViewportDimensions[1], 16384u)) * 0.5f;
		clip.enabled         = true;
	}
	uint32_t push_data_cursor = 0;
	uint32_t motivo           = 0;
	if (ps_activo) {
		out.ps.lod_stats_subgroup = graphics->fragment_subgroup_reduction;
		out.prog.pixel            = pipelines->FindProgramMt(pixel_params, out.ps, push_data_cursor, motivo);
		if (!out.prog.pixel) return DeProgramaMt(motivo);
	}
	out.prog.vertex = pipelines->FindProgramMt(vertex_params, out.vs, push_data_cursor, motivo);
	if (!out.prog.vertex) return DeProgramaMt(motivo);
	return Motivo::Ninguno;
}

Motivo Fuente::EspecialProgramas(const Extractor::Entrada& e, const Programas& p, bool ps_activo, Topo t) const {
	const auto* vs = p.vs.stage.program;
	const auto* ps = ps_activo ? p.ps.stage.program : nullptr;
	if (vs == nullptr || (ps_activo && ps == nullptr)) return Motivo::FalloPrograma;
	if (vs->stage == ShaderType::Mesh) return Motivo::Malla;
	// Grupo 2 por VS: ParticleNativeCapture y BeforeSceneDraw con KYTY_RT_PARTICLES_VS (lista fija: puro).
	if (modos.particula_nativa && FrameGen::ParticleNativeVs(vs->shader_hash)) return Motivo::PaseNativo;
	if (modos.rt_part_fijados) { // (superconjunto: sin mirar si hay destino de color)
		const auto& fij = VsFijados();
		if (std::find(fij.begin(), fij.end(), vs->shader_hash) != fij.end()) return Motivo::PaseNativo;
	}
	// DrawAuto: rect-list sin salidas del VS y con entradas del PS: saltada.
	if (!e.indexada && t == vk::PrimitiveTopology::ePatchList && p.vs.buffers_num == 0 && vs->param_export_mask == 0 &&
	    p.ps.input_num != 0)
		return Motivo::DrawVacia;
	// ExecutePreparedDraw: barrera de escrituras de shader (EndRendering + ShaderWriteBarrier).
	if (HasShaderBufferWrites(p.vs.stage) || (ps_activo && HasShaderBufferWrites(p.ps.stage))) return Motivo::EfectoDraw;
	// PrepareBindingsInto: GDS (memoria de la GPU compartida, sin orden con el traductor).
	using ShaderRecompiler::IR::DescriptorBindingKind;
	if (ShaderRecompiler::IR::FindBinding(vs->bindings, DescriptorBindingKind::Gds) != nullptr ||
	    (ps != nullptr && ShaderRecompiler::IR::FindBinding(ps->bindings, DescriptorBindingKind::Gds) != nullptr))
		return Motivo::MemoriaGpu;
	// PrepareBdaBindings: PrepareBdaReadRanges / PrepareBda son M.
	if (vs->info.uses_dma || (ps != nullptr && ps->info.uses_dma)) return Motivo::Bda;
	return Motivo::Ninguno;
}

uint32_t Fuente::NumTexturas(const Programas& p, uint32_t etapa) const {
	return static_cast<uint32_t>(Etapa(p, etapa).program->info.images.size());
}

bool Fuente::DescTextura(const Programas& p, uint32_t etapa, uint32_t i, DescTex& d, uint32_t& motivo) const {
	const auto& s = Etapa(p, etapa);
	return ex->ResolveTextureDescT(s.program->info.images[i], s.resources.images[i], d, motivo) || // [MT-EJECUTA]
	       (motivo == 2 && (CortesDetalle::Anota(ex->DiagnosticaTexturaT(s.program->info.images[i], s.resources.images[i])), false)); // (int-cachet, §41: desglose) [MT-EJECUTA]
	return ex->ResolveTextureDescT(s.program->info.images[i], s.resources.images[i], d, motivo);
}

uint32_t Fuente::NumBuferes(const Programas& p, uint32_t etapa) const {
	return static_cast<uint32_t>(Etapa(p, etapa).program->info.buffers.size());
}

Extractor::Rango Fuente::VSharp(const Programas& p, uint32_t etapa, uint32_t i) const {
	const auto [dir, tam] = DecodificaBufer(Etapa(p, etapa).resources.buffers[i]);
	return {dir, tam};
}

void Fuente::RangosVertices(const Programas& p, std::vector<Extractor::Rango>& out) const {
	EXIT_IF(p.vs.buffers_num < 0 || p.vs.buffers_num > ShaderVertexInputInfo::RES_MAX); // (AcquireVertexBuffers)
	std::array<RangoVertices, ShaderVertexInputInfo::RES_MAX> r {};
	const uint32_t                                            n = PlanificaRangosVertices(p.vs, r);
	out.clear();
	for (uint32_t i = 0; i < n; ++i) out.push_back({r[i].base_address, r[i].requested_end - r[i].base_address});
}

uint32_t Fuente::TamIndice(const Extractor::Entrada& e) const {
	uint32_t tam = 0;
	(void)IndiceConocido(e.tipo_indice, tam);
	return tam;
}

bool Fuente::Comprometida(uint64_t dir, uint64_t tam) const {
	return Libs::LibKernel::Memory::FullyCommittedMt(dir, tam);
}

// Destinos: FindImage(desc) con exact_format = false (ResolveRenderColorTarget / ResolveRenderDepthTarget).
Fuente::PetImagen Fuente::PetColor(const Color& c) const {
	return {c.desc, false, false};
}
Fuente::PetImagen Fuente::PetProf(const Prof& p) const {
	return {p.desc, false, false};
}
// Texturas: la desc del binding final (desc-mt). La M (ResolveTexture) compara desc e id.
Fuente::PetImagen Fuente::PetTextura(const DescTex& d) const {
	return {d, false, true};
}
Fuente::PetBuferT Fuente::PetBufer(Extractor::Rango r) const {
	return {r.dir, r.tam};
}

// CreateGraphicsPipelineImpl: la clave sin image_id; profundidad "con imagen" si decodifico (la M siempre da imagen).
void Fuente::ConstruyeClave(const Extractor::Plan<Fuente>& p, Clave& k) const {
	ConstruyeClaveGraficos(k, std::span<const RenderColorInfo> {p.colores.data(), p.num_colores}, p.prof, p.con_prof,
	                       *regs.ctx, p.prog.vs, p.ps_activo ? &p.prog.ps : nullptr, p.topologia, p.reinicio,
	                       p.prog.prog.vertex.id, p.ps_activo ? p.prog.prog.pixel.id : 0, false,
	                       ClaveGraficosLimites {graphics->GetPhysicalDeviceProperties().limits.framebufferNoAttachmentsSampleCounts,
	                                             graphics->sample_rate_shading_enabled});
}

SondeoKyty::PetPipeline Fuente::PetPipe(const Clave& k) const {
	SondeoKyty::PetPipeline p;
	p.computo = false;
	p.clave   = k;
	return p;
}

// DrawIndex / DrawAuto sin argumentos indirectos (cortados).
void Fuente::Emision(const Extractor::Entrada& e, const Programas& p, Extractor::Emision& out) const {
	out             = {};
	const auto base = ResolveVertexOffset(regs.ucfg->GetIndexOffset(), p.vs);
	out.first_instance = ResolveInstanceOffset(p.vs);
	if (e.indexada) {
		out.indexada      = true;
		out.state_offsets = e.base_vertex == 0;
		out.vertex_offset = base + e.base_vertex;
	} else {
		out.first_vertex = static_cast<uint32_t>(base + static_cast<int32_t>(e.primer_vertice));
	}
}

bool Fuente::AlphaToMask(const Programas& p, bool ps_activo) const {
	return ps_activo && p.ps.ps_alpha_to_mask != 0u;
}

Motivo Extraer(const Fuente& f, const SondeoKyty::Cache& c, const Extractor::Entrada& e, const TexMt::Seccion& seccion,
               TexMt::PlanLayouts& layouts, Trad::Ctx<SondeoKyty::Cache::HitB, SondeoKyty::Cache::Ticket>& ctx,
               size_t elem, Sondeo::Necesidades<SondeoKyty::Cache>& n, Plan& plan, Sondeo::PlanDraw<SondeoKyty::Cache>& out) {
	out.Limpia();
	if (const Motivo m = Extractor::Extraer(f, e, ctx, elem, n, plan); m != Motivo::Ninguno) return m;
	return SondeoKyty::Sondear(c, n, seccion, layouts, ctx, elem, out);
}

ObservacionDraw Observacion(const Plan& p) {
	return {&p.prog.vs.stage, p.ps_activo, &p.prog.ps.stage,
	        std::span<const RenderColorInfo> {p.colores.data(), p.num_colores}, &p.prof};
}

thread_local TexMt::PlanLayouts t_mide_layouts; // (las disposiciones del "segmento" medido: una DCB) // [MT-BINDT]
struct UltimaFoto { // (la ultima draw de MideDeFoto con sondeo que no corto: lo que GrabaUltimaDeFoto necesita) // [MT-BINDT]
	const Plan*                                       plan   = nullptr; // [MT-BINDT]
	const Sondeo::PlanDraw<SondeoKyty::Cache>*        sondeo = nullptr; // [MT-BINDT]
	Trad::Ctx<SondeoKyty::Cache::HitB, SondeoKyty::Cache::Ticket>* ctx = nullptr; // [MT-BINDT]
	Extractor::Entrada                                e {}; // [MT-BINDT]
	size_t                                            elem = 0; // [MT-BINDT]
	bool                                              indirecta = false, valida = false; // [MT-BINDT]
	uint64_t                                          args = 0; // (indirecta: direccion, cuantos y paso) // [MT-BINDT]
	uint32_t                                          args_count = 0, args_stride = 0; // [MT-BINDT]
	BufferCache*                                      buffers = nullptr; // [MT-BINDT]
}; // [MT-BINDT]
thread_local UltimaFoto t_ultima; // [MT-BINDT]
// (hitos 1 y 2 de 3c, docs §34) Datos propios por draw grabada (almacen por DCB del hilo de la foto) y el paquete/modos // [MT-EJECUTA]
// para CorteT. Solo el hilo de la foto escribe; el render lee entradas de fotos ya publicadas. // [MT-EJECUTA]
DatosDraw::Almacen<DatosKyty>** const g_datos_h = [] { // (sin liberar: como el Hilo; 0 = Kyty.Foto, 1.. = hilos T; todos al arrancar) [MT-EJECUTA]
	auto** a = new DatosDraw::Almacen<DatosKyty>*[MaxHilosT + 1]; // [MT-EJECUTA]
	for (uint32_t i = 0; i <= MaxHilosT; ++i) a[i] = new DatosDraw::Almacen<DatosKyty>(); // [MT-EJECUTA]
	return a; // [MT-EJECUTA]
}(); // [MT-EJECUTA]
thread_local uint32_t t_almacen = 0; // (hito 4) el almacen de este hilo [MT-EJECUTA]
inline DatosDraw::Almacen<DatosKyty>* Alm() { return g_datos_h[t_almacen]; } // [MT-EJECUTA]
thread_local Modos           t_modos_corte; // [MT-EJECUTA]
thread_local const uint32_t* t_paquete = nullptr; // [MT-EJECUTA]
thread_local const uint32_t* t_lee     = nullptr; // (hito 3: el mismo paquete en la copia de la DCB; nulo: t_paquete) [MT-EJECUTA]
thread_local uint64_t        t_seg     = 0; // [MT-EJECUTA]
thread_local uint32_t        t_datos_ult = DatosDraw::Ninguno; // [MT-EJECUTA]
thread_local uint64_t        t_ep_retiro = 0, t_ep_imagenes = 0; // (hito 6) [MT-EJECUTA]
std::atomic<uint64_t>        g_cortes[static_cast<size_t>(CorteT::Razon::Num)] {}; // [MT-EJECUTA]
thread_local size_t             t_mide_elem = 0; // [MT-BINDT]
uint32_t MideDeFoto(const Registros& regs, const Modos& modos, const GraphicContext& g, const RenderExecutor& ex, // [MT-BINDT]
                    const PipelineCache& pc, Extractor::Entrada e, uint32_t index_buffer_size, uint32_t stride, // [MT-BINDT]
                    bool& indirecta_gpu, const SondeoKyty::Cache* sondeo, void* hilo, uint32_t* grabado, uint32_t args_count) { // [MT-BINDT]
	indirecta_gpu = false; // [MT-BINDT]
	t_modos_corte = modos; // (hito 2: CorteT en GrabaUltimaDeFoto) [MT-EJECUTA]
	t_datos_ult   = DatosDraw::Ninguno; // [MT-EJECUTA]
	const uint64_t args_orig = e.gpu_args; // [MT-BINDT]
	if (e.indirecta) { // (TryGpuIndirectDraw, su parte de registros; la de memoria (GPU sucia, mapeada) la decide la M) // [MT-BINDT]
		using Prospero::PrimitiveType; // [MT-BINDT]
		const auto     prim = regs.ucfg->GetPrimType(); // [MT-BINDT]
		const uint32_t tam  = e.indexada ? 20u : 16u; // (DrawIndexedIndirectArgs / DrawIndirectArgs) // [MT-BINDT]
		const bool     ok   = (e.gpu_args & 3u) == 0 && stride % 4u == 0 && stride >= tam && // [MT-BINDT]
		                (e.indexada ? prim == PrimitiveType::kTriList && e.tipo_indice <= 1 && e.dir_indices != 0 && index_buffer_size != 0 // [MT-BINDT]
		                            : prim == PrimitiveType::kTriList || prim == PrimitiveType::kTriStrip || prim == PrimitiveType::kTriFan || // [MT-BINDT]
		                                  prim == PrimitiveType::kLineList || prim == PrimitiveType::kLineStrip || prim == PrimitiveType::kPointList); // [MT-BINDT]
		if (!ok) return static_cast<uint32_t>(Motivo::Indirecta); // [MT-BINDT]
		indirecta_gpu = true; // [MT-BINDT]
		e.indirecta = false, e.gpu_args = 0, e.instancias = 1; // (se extrae como la draw que la serie graba) // [MT-BINDT]
		e.cuenta = e.indexada ? index_buffer_size : 1u; // [MT-BINDT]
	} // [MT-BINDT]
	Fuente f; // [MT-BINDT]
	f.regs = regs, f.modos = modos, f.graphics = &g, f.ex = &ex, f.pipelines = &pc; // [MT-BINDT]
	const auto seccion = TexMt::Seccion::Abrir(); // (FindProgramMt / ResolveTextureDescT: hasta acabar) // [MT-BINDT]
	if (!seccion.ok()) return 255; // [MT-BINDT]
	thread_local Trad::Ctx<SondeoKyty::Cache::HitB, SondeoKyty::Cache::Ticket> ctx; // [MT-BINDT]
	thread_local Sondeo::Necesidades<SondeoKyty::Cache>                         n; // [MT-BINDT]
	thread_local Plan                                                           plan; // [MT-BINDT]
	ctx.Limpia(); // [MT-BINDT]
	if (sondeo == nullptr) return static_cast<uint32_t>(Extractor::Extraer(f, e, ctx, 0, n, plan)); // [MT-BINDT]
	thread_local Sondeo::PlanDraw<SondeoKyty::Cache> out; // [MT-BINDT]
	t_ultima = {}; // [MT-BINDT]
	const auto mot = Extraer(f, *sondeo, e, seccion, t_mide_layouts, ctx, t_mide_elem, n, plan, out); // [MT-BINDT]
	if (mot == Motivo::Ninguno) // (para GrabaUltimaDeFoto) // [MT-BINDT]
		t_ultima = {&plan, &out, &ctx, e, t_mide_elem, indirecta_gpu, true, args_orig, args_count, stride, sondeo->buffers}; // [MT-BINDT]
	if (mot == Motivo::Ninguno && hilo != nullptr && grabado != nullptr) *grabado = GrabaUltimaDeFoto(hilo, regs, g, ex); // [MT-BINDT]
	++t_mide_elem; // [MT-BINDT]
	return static_cast<uint32_t>(mot); // [MT-BINDT]
} // [MT-BINDT]
void MideDeFotoNuevaDcb() { t_mide_layouts.Limpia(), t_mide_elem = 0; } // [MT-BINDT]
TexMt::PlanLayouts& MideLayouts() { return t_mide_layouts; } // [MT-BINDT]
// (hito 6, verificador) La firma de lo que T grabo (mt/firmaKyty.h). [MT-EJECUTA]
static std::array<uint64_t, 4> FirmaT(const GrabacionKyty::DrawT& d) { // [MT-EJECUTA]
	return FirmaKyty::Firma(d.pipeline_obj, d.num_vb, d.vb.data(), d.vb_off.data(), d.em.indexada, d.ib, d.ib_off, d.ib_tipo, d.pase); // [MT-EJECUTA]
} // [MT-EJECUTA]
uint32_t GrabaUltimaDeFoto(void* hilo_opaco, const Registros& regs, const GraphicContext& g, const RenderExecutor& ex) { // [MT-BINDT]
	auto& u = t_ultima; // [MT-BINDT]
	if (!u.valida || hilo_opaco == nullptr) return 100 + static_cast<uint32_t>(Motivo::GrabacionNoCubierta); // [MT-BINDT]
	u.valida = false; // [MT-BINDT]
	// (indirecta: los argumentos los lee la GPU; su VkBuffer, de la cache, para lo que solo lee la GPU; cuantos: del paquete) // [MT-BINDT]
	vk::Buffer args_buf; // [MT-BINDT]
	uint64_t   args_off = 0; // [MT-BINDT]
	if (u.indirecta) { // [MT-BINDT]
		const uint64_t tam = u.e.indexada ? 20u : 16u; // [MT-BINDT]
		bool pendiente = false; // [MT-BINDT]
		if (u.args_count == 0 || u.buffers == nullptr || // [MT-BINDT]
		    u.buffers->FindGpuReadBufferMt(u.args, uint64_t {u.args_count - 1u} * u.args_stride + tam, args_buf, args_off, &pendiente) != 0) // [MT-BINDT]
			return 100 + static_cast<uint32_t>(Motivo::Indirecta); // [MT-BINDT]
	} // [MT-BINDT]
	// (hito 2 de 3c, mt/corteT.h) flip / AfterDraw (destino que solapa un flip publicado), direct_run y XPR/tabla: la draw // [MT-EJECUTA]
	// no se graba (cierra el segmento; va a la serie). Antes de grabar nada (un secundario no se deshace por draw). // [MT-EJECUTA]
	uint64_t epoca = u.plan->epoca_flips; // [MT-EJECUTA]
	CorteT::Entrada ce; // [MT-EJECUTA]
	ce.cabecera = t_lee != nullptr ? t_lee[0] : t_paquete != nullptr ? t_paquete[0] : 0u, ce.captura_fg = t_modos_corte.fg_captura; // [MT-EJECUTA]
	ce.run_serie = t_modos_corte.run_serie, ce.xpr_serie = t_modos_corte.xpr_serie; // [MT-EJECUTA]
	for (uint32_t i = 0; i < u.plan->num_colores && !ce.destino_flip; ++i) { // [MT-EJECUTA]
		const auto& data = u.plan->colores[i].desc.info.data; // [MT-EJECUTA]
		uint64_t    ep   = 0; // [MT-EJECUTA]
		ce.destino_flip  = Flips::Solapa(data.address, data.size, ep); // [MT-EJECUTA]
		if (ep != epoca) ce.destino_flip = true; // (un flip publicado desde la extraccion: conservador) [MT-EJECUTA]
	} // [MT-EJECUTA]
	if (const CorteT::Razon r = CorteT::Decide(ce); r != CorteT::Razon::Ninguna) return CuentaCorteT(r), 280u + static_cast<uint32_t>(r); // [MT-EJECUTA]
	uint32_t   di  = DatosDraw::Ninguno; // [MT-EJECUTA]
	DatosKyty* dat = Alm()->Nueva(di); // [MT-EJECUTA]
	if (dat == nullptr) return 100 + static_cast<uint32_t>(Motivo::AnilloLleno); // (tope de datos por DCB) [MT-EJECUTA]
	struct Deshaz { uint32_t i; bool ok = false; ~Deshaz() { if (!ok) Alm()->Deshace(i); } } deshaz {di}; // [MT-EJECUTA]
	auto& hilo = *static_cast<GrabacionKyty::Hilo*>(hilo_opaco); // [MT-BINDT]
	// (se llama DENTRO de la Seccion de MideDeFoto: programas, vistas y pipelines del sondeo siguen vivos) // [MT-BINDT]
	hilo.IniciaDraw(); // [MT-BINDT]
	thread_local GrabacionKyty::DrawT d; // [MT-BINDT]
	// (int-cachet §41, arreglo 1) Aciertos-COPIA del sondeo: VB/IB se copian aqui al anillo del Hilo (con prueba); los de V# // [MT-EJECUTA]
	// tienen que ir por el anillo de BindingsT (Pendiente, abajo). Lo copiado no va a dat->rangos: la serie lo valida aparte. // [MT-EJECUTA]
	thread_local std::vector<CopiaKyty::Copia> copias; // [MT-EJECUTA]
	copias.clear(); // [MT-EJECUTA]
	const auto copia_a = [&](uint64_t dir, uint64_t tam, uint64_t alin, vk::DescriptorBufferInfo& info) { // [MT-EJECUTA]
		CopiaKyty::Copia c; // [MT-EJECUTA]
		if (u.buffers == nullptr || !CopiaKyty::Haz(*u.buffers, dir, tam, [&](const void* src, uint64_t n) { return hilo.Sube(src, n, alin, info); }, c)) return false; // [MT-EJECUTA]
		copias.push_back(c); // [MT-EJECUTA]
		return true; // [MT-EJECUTA]
	}; // [MT-EJECUTA]
	const auto copiado = [&](uint64_t dir, uint64_t tam) { // [MT-EJECUTA]
		for (const auto& c: copias) if (c.dir == dir && c.tam == tam) return true; // [MT-EJECUTA]
		return false; // [MT-EJECUTA]
	}; // [MT-EJECUTA]
	size_t nv = 0; // [MT-EJECUTA]
	for (uint32_t s = 0; s < 2; ++s) for (const auto& r: u.plan->buferes[s]) nv += r.tam != 0 ? 1u : 0u; // [MT-EJECUTA]
	std::vector<std::pair<uint64_t, uint64_t>> vsharp_copia; // [MT-EJECUTA]
	{ // [MT-EJECUTA]
		auto& sb = const_cast<Sondeo::PlanDraw<SondeoKyty::Cache>*>(u.sondeo)->buferes; // [MT-EJECUTA]
		size_t k = 0; // [MT-EJECUTA]
		for (uint32_t s = 0; s < 2; ++s) // [MT-EJECUTA]
			for (const auto& r: u.plan->buferes[s]) // [MT-EJECUTA]
				if (r.tam != 0 && k < sb.size()) { if (sb[k].copia) vsharp_copia.emplace_back(r.dir, r.tam); ++k; } // [MT-EJECUTA]
		for (size_t j = 0; j < u.plan->vertices.size() && nv + j < sb.size(); ++j) { // [MT-EJECUTA]
			auto& h = sb[nv + j]; // [MT-EJECUTA]
			if (!h.copia) continue; // [MT-EJECUTA]
			vk::DescriptorBufferInfo info; // [MT-EJECUTA]
			if (!copia_a(u.plan->vertices[j].dir, u.plan->vertices[j].tam, 16, info)) return 100 + static_cast<uint32_t>(Motivo::FalloBufer); // [MT-EJECUTA]
			h.copia_buf = info.buffer, h.copia_off = info.offset; // [MT-EJECUTA]
		} // [MT-EJECUTA]
		if (u.plan->indices.tam != 0 && !sb.empty() && sb.back().copia) { // [MT-EJECUTA]
			vk::DescriptorBufferInfo info; // [MT-EJECUTA]
			if (!copia_a(u.plan->indices.dir, u.plan->indices.tam, 16, info)) return 100 + static_cast<uint32_t>(Motivo::FalloBufer); // [MT-EJECUTA]
			sb.back().copia_buf = info.buffer, sb.back().copia_off = info.offset; // [MT-EJECUTA]
		} // [MT-EJECUTA]
	} // [MT-EJECUTA]
	GrabacionKyty::EntradaDraw in {&u.e, u.plan, u.sondeo, regs.ctx, regs.ucfg, &g, hilo.BuferNulo()}; // [MT-BINDT]
	if (const Motivo m = GrabacionKyty::ConstruyeDrawT(in, d); m != Motivo::Ninguno) return 100 + static_cast<uint32_t>(m); // [MT-BINDT]
	if (u.indirecta) { // [MT-BINDT]
		d.em.indirecta   = true; // [MT-BINDT]
		d.em.args_buffer = reinterpret_cast<uint64_t>(static_cast<VkBuffer>(args_buf)); // [MT-BINDT]
		d.em.args_off    = args_off, d.em.args_count = u.args_count, d.em.args_stride = u.args_stride; // [MT-BINDT]
	} // [MT-BINDT]
	thread_local PreparedBindings v, px; // [MT-BINDT]
	thread_local std::vector<BindingsT::Pendiente> pv, pp; // [MT-BINDT]
	const bool ps = u.plan->ps_activo; // [MT-BINDT]
	if (const uint32_t m = ex.PrepareBindingsT(u.plan->prog.vs.stage, v, &pv) & 0xffu; m != 0) return 200 + m; // [MT-BINDT]
	if (ps) // [MT-BINDT]
		if (const uint32_t m = ex.PrepareBindingsT(u.plan->prog.ps.stage, px, &pp) & 0xffu; m != 0) return 200 + m; // [MT-BINDT]
	{ // (int-cachet §41) V# pequenos (d5): T copia los bytes del juego a SU anillo con prueba; la serie valida en orden. // [MT-EJECUTA]
		const auto& lim  = g.GetPhysicalDeviceProperties().limits; // [MT-EJECUTA]
		const uint64_t alin = std::max<uint64_t>({lim.minUniformBufferOffsetAlignment, 4, g.StorageMinAlignment()}); // (la de BindingsT::Reserva) // [MT-EJECUTA]
		const auto llena = [&](PreparedBindings& b, std::vector<BindingsT::Pendiente>& pend) { // [MT-EJECUTA]
			for (const auto& q: pend) if (q.i >= b.buffers.size() || !copia_a(q.dir, q.tam, alin, b.buffers[q.i])) return false; // [MT-EJECUTA]
			return true; // [MT-EJECUTA]
		}; // [MT-EJECUTA]
		if (!llena(v, pv) || (ps && !llena(px, pp))) return 200 + BindingsT::Bufer; // [MT-EJECUTA]
		for (const auto& [dir, tam]: vsharp_copia) if (!copiado(dir, tam)) return 200 + BindingsT::Bufer; // (V# sucio grande: no va por el anillo) // [MT-EJECUTA]
	} // [MT-EJECUTA]
	// Las subidas de la serie (RebindBuffers: NativeUpload, 256 de alineacion) al anillo del Hilo. // [MT-BINDT]
	const auto sube = [&](PreparedBindings& b) { // [MT-BINDT]
		const auto& prog = *b.runtime->program; // [MT-BINDT]
		using ShaderRecompiler::IR::DescriptorBindingKind; // [MT-BINDT]
		if (ShaderRecompiler::IR::FindBinding(prog.bindings, DescriptorBindingKind::FlattenedSrt) != nullptr) { // [MT-BINDT]
			const auto& srt = b.runtime->resources.flattened_srt; // [MT-BINDT]
			if (srt.empty() || !hilo.Sube(srt.data(), srt.size() * sizeof(uint32_t), 256, b.flattened_srt)) return false; // [MT-BINDT]
		} // [MT-BINDT]
		if (ShaderRecompiler::IR::FindBinding(prog.bindings, DescriptorBindingKind::ShaderData) != nullptr) { // [MT-BINDT]
			if (b.shader_data.empty() || !hilo.Sube(b.shader_data.data(), b.shader_data.size() * sizeof(uint32_t), 256, b.shader_data_buffer)) return false; // [MT-BINDT]
		} // [MT-BINDT]
		return true; // [MT-BINDT]
	}; // [MT-BINDT]
	if (!sube(v) || (ps && !sube(px))) return 100 + static_cast<uint32_t>(Motivo::AnilloLleno); // [MT-BINDT]
	const PreparedBindings* lista[2] = {&v, &px}; // [MT-BINDT]
	if (!hilo.Escrituras(std::span<const PreparedBindings* const>(lista, ps ? 2u : 1u), d)) return 100 + static_cast<uint32_t>(Motivo::AnilloLleno); // [MT-BINDT]
	const Motivo m = hilo.Graba(d, u.elem, t_mide_layouts, *u.ctx); // [MT-BINDT]
	if (m == Motivo::Ninguno) { // (hito 1: los datos PROPIOS de esta draw, copiados: el thread_local de la siguiente los pisa) [MT-EJECUTA]
		using DatosDraw::Clase; // [MT-EJECUTA]
		dat->paquete = t_paquete, dat->seg = t_seg, dat->epoca_flips = epoca, dat->ps = ps; // [MT-EJECUTA]
		for (uint32_t s = 0; s < 2; ++s) // [MT-EJECUTA]
			for (const auto& r: u.plan->buferes[s]) if (!copiado(r.dir, r.tam)) dat->rangos.push_back({r.dir, r.tam, s == 0 ? Clase::VsharpVs : Clase::VsharpPs, false}); // (int-cachet: lo copiado, aparte) [MT-EJECUTA]
		for (const auto& r: u.plan->vertices) if (!copiado(r.dir, r.tam)) dat->rangos.push_back({r.dir, r.tam, Clase::Vertices, false}); // [MT-EJECUTA]
		if (u.plan->indices.tam != 0 && !copiado(u.plan->indices.dir, u.plan->indices.tam)) dat->rangos.push_back({u.plan->indices.dir, u.plan->indices.tam, Clase::Indices, false}); // [MT-EJECUTA]
		dat->extra.copias.assign(copias.begin(), copias.end()); // (int-cachet §41) [MT-EJECUTA]
		if (u.indirecta) dat->rangos.push_back({u.args, uint64_t {u.args_count - 1u} * u.args_stride + (u.e.indexada ? 20u : 16u), Clase::Args, false}); // [MT-EJECUTA]
		for (const auto& x: d.usos) dat->usos.push_back({x.serial, x.layout, static_cast<uint8_t>(x.rol), x.acceso}); // [MT-EJECUTA]
		dat->epoca_retiro = t_ep_retiro, dat->epoca_imagenes = t_ep_imagenes; // (hito 6) [MT-EJECUTA]
		for (const auto& im: u.ctx->imagenes) // (hito 6: los ImageId de los usos, en el orden del sondeo = el de d.usos) [MT-EJECUTA]
			if (im.first == u.elem) dat->extra.ids.push_back(im.second.MtId()); // [MT-EJECUTA]
		if (dat->extra.ids.size() != dat->usos.size()) dat->extra.ids.clear(); // (no casan: la serie devuelve el segmento) [MT-EJECUTA]
		for (uint32_t i = 0; i < u.plan->num_colores; ++i) dat->extra.destinos.push_back(u.plan->colores[i].desc); // [MT-EJECUTA]
		if (u.plan->con_prof) dat->extra.destinos.push_back(u.plan->prof.desc); // [MT-EJECUTA]
		dat->firma = FirmaT(d); // (verificador) [MT-EJECUTA]
		dat->v = v; // [MT-EJECUTA]
		if (ps) dat->px = px; // [MT-EJECUTA]
		deshaz.ok = true, t_datos_ult = di; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	return m == Motivo::Ninguno ? 0u : 100 + static_cast<uint32_t>(m); // [MT-BINDT]
} // [MT-BINDT]
void FijaEpocas(uint64_t retiro, uint64_t imagenes) { t_ep_retiro = retiro, t_ep_imagenes = imagenes; } // [MT-EJECUTA]
void FijaPaquete(const uint32_t* paquete, uint64_t seg, const uint32_t* lee) { t_paquete = paquete, t_seg = seg, t_lee = lee; } // [MT-EJECUTA]
uint32_t UltimosDatos() { return t_datos_ult == DatosDraw::Ninguno ? t_datos_ult : t_datos_ult | (t_almacen << 24u); } // [MT-EJECUTA]
void DatosNuevaDcb() { Alm()->NuevaDcb(); } // [MT-EJECUTA]
const DatosKyty* Datos(uint32_t idx) { // (hito 4: almacen en los bits altos) [MT-EJECUTA]
	const uint32_t a = idx == DatosDraw::Ninguno ? 0u : idx >> 24u; // [MT-EJECUTA]
	return a <= MaxHilosT ? g_datos_h[a]->Lee(idx == DatosDraw::Ninguno ? idx : idx & 0xffffffu) : nullptr; // [MT-EJECUTA]
} // [MT-EJECUTA]
void DatosHilo(uint32_t i) { // (hilo T, al arrancar; el almacen vive toda la partida) [MT-EJECUTA]
	t_almacen = i <= MaxHilosT ? i : 0; // [MT-EJECUTA]
} // [MT-EJECUTA]
const DatosDraw::Almacen<DatosKyty>& AlmacenDatos() { return *g_datos_h[0]; } // [MT-EJECUTA]
uint64_t CortesT(CorteT::Razon r) { return g_cortes[static_cast<size_t>(r)].load(std::memory_order_relaxed); } // [MT-EJECUTA]
void CuentaCorteT(CorteT::Razon r) { g_cortes[static_cast<size_t>(r)].fetch_add(1, std::memory_order_relaxed); } // [MT-EJECUTA]
uint32_t BindingsDeFoto(const Registros& regs, const GraphicContext& g, const RenderExecutor& ex, const PipelineCache& pc, // [MT-BINDT]
                        uint64_t& hash) { // [MT-BINDT]
	hash = 0; // [MT-BINDT]
	Fuente f; // [MT-BINDT]
	f.regs = regs, f.graphics = &g, f.ex = &ex, f.pipelines = &pc; // [MT-BINDT]
	std::array<Fuente::Color, Extractor::MaxColores> colores {}; // [MT-BINDT]
	uint32_t num = 0; // [MT-BINDT]
	for (uint32_t slot = 0; slot < Extractor::MaxColores; ++slot) { // (slice 0: el de la draw directa) // [MT-BINDT]
		if (!f.SlotColor(slot)) continue; // [MT-BINDT]
		Fuente::Color c {}; // [MT-BINDT]
		if (f.DecodificaColor(c, 0, slot)) colores[num++] = c; // [MT-BINDT]
	} // [MT-BINDT]
	const bool ps_activo = f.PsActivo(); // [MT-BINDT]
	const auto seccion   = TexMt::Seccion::Abrir(); // (FindProgramMt y ResolveTextureMt: los programas viven hasta cerrarla) // [MT-BINDT]
	if (!seccion.ok()) return 100 + static_cast<uint32_t>(Motivo::FalloPrograma); // [MT-BINDT]
	thread_local Fuente::Programas prog; // [MT-BINDT]
	if (const Motivo m = f.BuscaProgramas(colores.data(), num, ps_activo, prog); m != Motivo::Ninguno) return 100 + static_cast<uint32_t>(m); // [MT-BINDT]
	thread_local PreparedBindings v, px; // [MT-BINDT]
	if (const uint32_t m = ex.PrepareBindingsT(prog.vs.stage, v) & 0xffu; m != 0) return m; // [MT-BINDT]
	if (ps_activo) // [MT-BINDT]
		if (const uint32_t m = ex.PrepareBindingsT(prog.ps.stage, px) & 0xffu; m != 0) return m; // [MT-BINDT]
	hash = RenderExecutor::HashBindings(v, ps_activo ? &px : nullptr); // [MT-BINDT]
	return 0; // [MT-BINDT]
} // [MT-BINDT]
// [MT-BINDT]
} // namespace Libs::Graphics::Mt::ExtractorKyty
