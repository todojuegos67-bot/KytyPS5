#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_EXTRACTORKYTY_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_EXTRACTORKYTY_H_
// (kyty-base-multihilo, paso 5-1b punto 3) El extractor de mt/extractor.h con las piezas T reales de Kyty
// (docs/DISENO-MULTIHILO.md §19). Nadie lo llama todavia: con KYTY_MT=0 (y con KYTY_MT=1) el emulador no cambia.
//
// Piezas (todas T): DecodificaRenderColorTarget, DecodificaRenderDepthTargetMt, PrepareProgramIntoMt + FindProgramMt,
// RenderExecutor::ResolveTextureDescT, DecodificaBufer + Memory::FullyCommittedMt, PlanificaRangosVertices,
// GetDrawTopology + ResolvePrimitiveRestart(necesita_memoria), ConstruyeClaveGraficos (+ FindGraphicsMt en el sondeo),
// ResolveVertexOffset / ResolveInstanceOffset. Sin M: nada crea, sube, protege, transita ni toma cerrojos globales.
//
// Lo que se queda para la materializacion (hilo de render, en orden; NO lo hace el extractor):
//  - al empezar la draw: PopPendingOperations, TexAnticipadaDrain, uc_check/hw_check (salidas fatales de registros);
//  - FindImage + BindRenderTarget de color y profundidad (m_ds_last_depth_*), PrepareBindingsInto (FrameNativo2Pump,
//    BindImage, samplers: NativeSampler / LodBias / AF), FindBuffers / RebindBuffers / RebindImages, ObtainBuffer de
//    vertices e indices; cada id comparado con el acierto (descarte si difiere);
//  - AcquireRenderTargets entero: re-FindImage si la imagen ya no esta registrada, FindRenderTarget/FindDepthTarget,
//    metadatos HTile (ClearMeta / IsMetaCleared / TouchMeta: valores de limpieza de la RenderState), realimentacion de
//    profundidad y layout GENERAL (el layout se compara con MtVistaSigue), NoteTarget, SombraCaida, ShadowPoolTrace;
//  - pipeline: CreateGraphicsPipeline (o TryCreate) comparado con el acierto de FindGraphicsMt;
//  - ganchos diferidos en orden: ObservaDraw(Observacion(plan)) (FrameGen sin cambiar una linea) y
//    ShaderAlphaToMaskNoteDraw si plan.alpha_to_mask; con FrameGen::Capturing: NoteDraw(destino 0), FlipSlot (da -1:
//    el destino no es flip, mt/flips.h) y AfterDraw (vuelve sin hacer nada fuera del pase de flip), en orden;
//  - descartar si Flips::Epoca() != plan.epoca_flips o si CapturaModos cambio desde el trozo;
//  - modo tabla (Modos::tabla): TableStore(...) tras la draw, en orden, con los registros de la draw (instantanea).
#include "graphics/guest_gpu/mt/copiaKyty.h" // (int-cachet) [MT-EJECUTA]
#include "graphics/guest_gpu/mt/extractor.h"
#include "graphics/guest_gpu/mt/corteT.h" // [MT-EJECUTA]
#include "graphics/guest_gpu/mt/datosDraw.h" // [MT-EJECUTA]
#include "graphics/guest_gpu/mt/sondeoKyty.h"
#include "graphics/host_gpu/renderer/colorRenderTarget.h"
#include "graphics/host_gpu/renderer/depthRenderTarget.h"
#include "graphics/host_gpu/renderer/observacionDraw.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/shader/shader.h"

#include <cstdint>
#include <vector>

namespace Libs::Graphics {
struct GraphicContext;
namespace HW {
class Context;
class UserConfig;
class Shader;
} // namespace HW
} // namespace Libs::Graphics

namespace Libs::Graphics::Mt::ExtractorKyty {

// Lo que el extractor no puede leer desde un traductor (estado del hilo de render, thread_local o del ejecutor): una
// instantanea por trozo, tomada en el hilo de render (CapturaModos) antes de repartir.
struct Modos {
	bool salta_shader = false; // KYTY_PAINT activo o algun PS saltado (SkipShader)
	bool captura      = false; // FrameCapture::Active, XprCapture (activa o pendiente), niebla2 (diagnostico)
	bool escena_rn    = false; // RnEscena::Modo() >= 2 (escena nativa: graba su propia receta por draw)
	bool efecto_draw  = false; // paquetes de grabacion local; NativeXprStore / NativeXprVerify pedidos
	// Grupo 2 por draw (FrameGen::Capturing por si solo NO corta: los ganchos se difieren en orden).
	bool rt_particulas   = false; // FrameGen::RtParticlesWanted (BeforeSceneDraw)
	bool rt_part_censo   = false; // FrameGen::RtParticlesDebug (censo de toda draw de color conocida: corta las de color)
	bool rt_part_fijados = false; // KYTY_RT_PARTICLES_VS: la particula es por VS
	bool rt_part_anyprof = false; // KYTY_RT_PARTICLES_ANYDEPTH=1
	bool particula_nativa = false; // FrameGen::ParticleNativeWanted (ParticleNativeCapture, por VS)
	// Informativo para la M (no corta): modo tabla; TableStore va como efecto en orden tras la draw.
	bool tabla = false;
	// [MT-BINDT] (paso 3a, log 20261216-031724: 33,1 % "efecto de draw" = todo) record_draw = LocalVulkanRecording::PacketsEnabled(): // [MT-BINDT]
	// [MT-BINDT] la serie manda la draw como paquete al grabador Kyty.Record (otra forma de grabar, no un efecto): T la graba en // [MT-BINDT]
	// [MT-BINDT] su secundario, que la M mete en ese mismo flujo en orden. No corta; se cuenta aparte. // [MT-BINDT]
	bool paquetes = false; // [MT-BINDT]
	// (hito 2 de 3c, mt/corteT.h) donde T corta el tramo: FrameGen::Capturing (AfterDraw / flip), la serie puede tomar runs // [MT-EJECUTA]
	// (direct_run) o dar draws a XPR/tabla nativas (con KYTY_MT_EJECUTA=1 las guardias de graphicsRun.cpp no lo dejan). // [MT-EJECUTA]
	bool fg_captura = false, run_serie = false, xpr_serie = false; // [MT-EJECUTA]
};
// Hilo de render.
[[nodiscard]] Modos CapturaModos(const RenderExecutor& ex);

// Los registros de la draw (los de su CommandBuffer en la instantanea del traductor).
struct Registros {
	const HW::Context*    ctx  = nullptr;
	const HW::UserConfig* ucfg = nullptr;
	const HW::Shader*     sh   = nullptr;
};

struct Fuente {
	using Cache       = SondeoKyty::Cache;
	using PetImagen   = SondeoKyty::PetImagen;
	using PetBuferT   = SondeoKyty::PetBufer;
	using Color       = RenderColorInfo;
	using Prof        = RenderDepthInfo;
	using Topo        = vk::PrimitiveTopology;
	using DescTex     = TextureCache::ImageDesc;
	using Clave       = ClaveGraficos;
	struct Programas {
		ShaderVertexInputInfo           vs;
		ShaderPixelInputInfo            ps;
		PipelineCache::GraphicsPrograms prog;
	};

	Registros             regs;
	Modos                 modos;
	const GraphicContext* graphics  = nullptr;
	const RenderExecutor* ex        = nullptr; // ResolveTextureDescT (const, T)
	const PipelineCache*  pipelines = nullptr; // FindProgramMt (const, T)

	[[nodiscard]] Trad::Motivo EspecialRegistros(const Extractor::Entrada& e) const;
	[[nodiscard]] bool         Topologia(const Extractor::Entrada& e, Topo& t, bool& reinicio, bool& lee_indices) const;
	[[nodiscard]] bool         SlotColor(uint32_t slot) const;
	[[nodiscard]] bool         DecodificaColor(Color& c, uint32_t slice, uint32_t slot) const;
	[[nodiscard]] bool         DecodificaProf(Prof& p, bool& corte) const;
	[[nodiscard]] bool         PsActivo() const;
	[[nodiscard]] Trad::Motivo EspecialDestinos(const Extractor::Entrada& e, Extractor::Plan<Fuente>& p) const;
	[[nodiscard]] Trad::Motivo BuscaProgramas(const Color* colores, uint32_t num, bool ps_activo, Programas& out) const;
	[[nodiscard]] Trad::Motivo EspecialProgramas(const Extractor::Entrada& e, const Programas& p, bool ps_activo,
	                                             Topo t) const;
	[[nodiscard]] uint32_t     NumTexturas(const Programas& p, uint32_t etapa) const;
	[[nodiscard]] bool DescTextura(const Programas& p, uint32_t etapa, uint32_t i, DescTex& d, uint32_t& motivo) const;
	[[nodiscard]] uint32_t         NumBuferes(const Programas& p, uint32_t etapa) const;
	[[nodiscard]] Extractor::Rango VSharp(const Programas& p, uint32_t etapa, uint32_t i) const;
	void                           RangosVertices(const Programas& p, std::vector<Extractor::Rango>& out) const;
	[[nodiscard]] uint32_t         TamIndice(const Extractor::Entrada& e) const;
	[[nodiscard]] bool             Comprometida(uint64_t dir, uint64_t tam) const;
	[[nodiscard]] PetImagen        PetColor(const Color& c) const;
	[[nodiscard]] PetImagen        PetProf(const Prof& p) const;
	[[nodiscard]] PetImagen        PetTextura(const DescTex& d) const;
	[[nodiscard]] PetBuferT        PetBufer(Extractor::Rango r) const;
	void ConstruyeClave(const Extractor::Plan<Fuente>& p, Clave& k) const;
	[[nodiscard]] SondeoKyty::PetPipeline PetPipe(const Clave& k) const;
	void Emision(const Extractor::Entrada& e, const Programas& p, Extractor::Emision& out) const;
	[[nodiscard]] bool AlphaToMask(const Programas& p, bool ps_activo) const;
};

using Plan = Extractor::Plan<Fuente>;

// T, dentro de la TexMt::Seccion del trozo (FindProgramMt, ResolveTextureDescT y el sondeo lo piden). Compone y, si no
// corta, sondea (mt/sondeo.h). Motivo::Ninguno: `n`, `plan` y `out` listos; si no, el corte (ctx.corte/elem_corte).
[[nodiscard]] Trad::Motivo Extraer(const Fuente& f, const SondeoKyty::Cache& c, const Extractor::Entrada& e,
                                   const TexMt::Seccion& seccion, TexMt::PlanLayouts& layouts,
                                   Trad::Ctx<SondeoKyty::Cache::HitB, SondeoKyty::Cache::Ticket>& ctx, size_t elem,
                                   Sondeo::Necesidades<SondeoKyty::Cache>& n, Plan& plan,
                                   Sondeo::PlanDraw<SondeoKyty::Cache>& out);

// Hilo de render, al materializar la draw (en orden): lo que leen los ganchos de observacion (ObservaDraw), sin copias:
// referencias al plan, que vive hasta ejecutar el segmento (y no mas que la TexMt::Seccion del trozo: stage.program es
// del indice de programas). Antes, la M de destinos tiene que haber trabajado EN SITIO sobre plan.colores / plan.prof
// (FindImage pone image_id y puede ajustar la desc, como en el camino de siempre): los ganchos leen ids y desc.
[[nodiscard]] ObservacionDraw Observacion(const Plan& p);
// [MT-BINDT]
// [MT-BINDT] (paso 2 punto 3, docs §29) T, en el hilo de la foto: los PreparedBindings de la draw de una foto (pasos 3-4 // [MT-BINDT]
// [MT-BINDT] del extractor: destinos, programas; luego RenderExecutor::PrepareBindingsT), resumidos en `hash` // [MT-BINDT]
// [MT-BINDT] (RenderExecutor::HashBindings). Devuelve 0 si compuso; si no, 100 + Trad::Motivo o el Motivo de bindingsT. // [MT-BINDT]
// [MT-BINDT] (paso 3a, docs §30) T, en el hilo de la foto: los pasos 1-5 del extractor (Extractor::Extraer, sin sondeo) para la // [MT-BINDT]
// [MT-BINDT] draw `e` con los registros de la foto y los modos del trozo. Devuelve el Trad::Motivo (0 = grabable en T), // [MT-BINDT]
// [MT-BINDT] o 255 si no quedaba TexMt::Seccion libre. Solo mide. // [MT-BINDT]
// [MT-BINDT] `indirecta_gpu` (salida): era una indirecta que la serie dibuja con los argumentos en la GPU // [MT-BINDT]
// [MT-BINDT] (TryGpuIndirectDraw: vkCmdDraw*Indirect, lista de triangulos sobre todo el bufer de indices): se mide como draw. // [MT-BINDT]
[[nodiscard]] uint32_t MideDeFoto(const Registros& regs, const Modos& modos, const GraphicContext& g, const RenderExecutor& ex, // [MT-BINDT]
                                  const PipelineCache& pc, Extractor::Entrada e, uint32_t index_buffer_size, uint32_t stride, // [MT-BINDT]
                                  bool& indirecta_gpu, const SondeoKyty::Cache* sondeo = nullptr, void* hilo = nullptr, // [MT-BINDT]
                                  uint32_t* grabado = nullptr, uint32_t args_count = 0); // (3b-2: con hilo, ademas graba la draw; indirecta: cuantos argumentos) // [MT-BINDT]
// [MT-BINDT] (paso 3b-1) `sondeo` no nulo: ademas el sondeo (aciertos de imagenes, buferes y pipeline sin cerrojo, como la // [MT-BINDT]
// [MT-BINDT] traduccion de verdad): el % que de es el de draws que T podria grabar ya. El PlanLayouts es del hilo, por DCB: // [MT-BINDT]
void MideDeFotoNuevaDcb(); // [MT-BINDT]
[[nodiscard]] TexMt::PlanLayouts& MideLayouts(); // (del hilo de la foto: el del segmento que se graba) // [MT-BINDT]
// [MT-BINDT] (paso 3b-2) Grabar de verdad en T, en el hilo de la foto: tras un MideDeFoto con sondeo que no corta, la DrawT // [MT-BINDT]
// [MT-BINDT] (GrabacionKyty::ConstruyeDrawT), los PreparedBindings T de VS/PS (sin V# pendientes de d5 en este paso), sus // [MT-BINDT]
// [MT-BINDT] subidas al anillo del Hilo (flattened_srt, shader_data), las escrituras de descriptores y Hilo::Graba en el // [MT-BINDT]
// [MT-BINDT] secundario abierto. Devuelve 0 si grabo; si no, 100 + Trad::Motivo o 200 + motivo de bindingsT. `hilo` es un // [MT-BINDT]
// [MT-BINDT] GrabacionKyty::Hilo* (opaco aqui). Solo mide: el segmento se descarta al acabar la DCB. // [MT-BINDT]
[[nodiscard]] uint32_t GrabaUltimaDeFoto(void* hilo, const Registros& regs, const GraphicContext& g, const RenderExecutor& ex); // [MT-BINDT]
// [MT-EJECUTA] (hitos 1 y 2 de 3c, docs §34) Antes de MideDeFoto, la cabecera del paquete (CorteT: direct_run / XPR). Tras // [MT-EJECUTA]
// [MT-EJECUTA] un MideDeFoto que grabo (grabado == 0): UltimosDatos() = indice de los datos PROPIOS de esa draw (mt/datosDraw.h) // [MT-EJECUTA]
// [MT-EJECUTA] en el almacen de la DCB; DatosNuevaDcb al empezar cada pasada; Datos(i) los lee (foto publicada). // [MT-EJECUTA]
// [MT-EJECUTA] (hito 6) Lo propio de Kyty por draw: el ImageId de cada uso (en el orden de Datos::usos; vacio si no se supo) y // [MT-EJECUTA]
// [MT-EJECUTA] las descripciones de los destinos (colores, profundidad), para la prevalidacion de EjecutaSegmento. // [MT-EJECUTA]
struct ExtraKyty { // [MT-EJECUTA]
	std::vector<ImageId>                 ids; // [MT-EJECUTA]
	std::vector<TextureCache::ImageDesc> destinos; // [MT-EJECUTA]
	std::vector<CopiaKyty::Copia>        copias; // (int-cachet §41: rangos leidos de la copia de T; la serie los valida) [MT-EJECUTA]
	void Limpia() { ids.clear(), destinos.clear(), copias.clear(); } // [MT-EJECUTA]
}; // [MT-EJECUTA]
using DatosKyty = DatosDraw::Datos<PreparedBindings, ExtraKyty>; // [MT-EJECUTA]
// [MT-EJECUTA] (hito 6) Antes de MideDeFoto, en el hilo T: las epocas de retiro (TexMt::g_epoca) y de imagenes leidas ANTES de // [MT-EJECUTA]
// [MT-EJECUTA] buscar nada (van a los datos de la draw). // [MT-EJECUTA]
void FijaEpocas(uint64_t retiro, uint64_t imagenes); // [MT-EJECUTA]
void FijaPaquete(const uint32_t* paquete, uint64_t seg, const uint32_t* lee = nullptr); // (lee: el paquete en la copia de la DCB, hito 3) [MT-EJECUTA]
[[nodiscard]] uint32_t UltimosDatos(); // [MT-EJECUTA]
void DatosNuevaDcb(); // [MT-EJECUTA]
[[nodiscard]] const DatosKyty* Datos(uint32_t idx); // [MT-EJECUTA]
[[nodiscard]] const DatosDraw::Almacen<DatosKyty>& AlmacenDatos(); // [MT-EJECUTA]
[[nodiscard]] uint64_t CortesT(CorteT::Razon r); // (contadores, hilo de la foto; relajados) // [MT-EJECUTA]
void CuentaCorteT(CorteT::Razon r); // [MT-EJECUTA]
// [MT-EJECUTA] (hito 4, docs §35) Un almacen de datos por hilo que graba (0 = Kyty.Foto, 1..MaxHilosT = hilos T): DatosHilo(i) // [MT-EJECUTA]
// [MT-EJECUTA] en ese hilo antes de usarlo. El indice de UltimosDatos lleva el almacen en los bits altos (Datos lo decodifica). // [MT-EJECUTA]
inline constexpr uint32_t MaxHilosT = 8; // [MT-EJECUTA]
void DatosHilo(uint32_t i); // [MT-EJECUTA]
[[nodiscard]] uint32_t BindingsDeFoto(const Registros& regs, const GraphicContext& g, const RenderExecutor& ex, // [MT-BINDT]
                                      const PipelineCache& pc, uint64_t& hash); // [MT-BINDT]

} // namespace Libs::Graphics::Mt::ExtractorKyty

#endif
