#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_GRABACIONKYTY_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_GRABACIONKYTY_H_
// (kyty-base-multihilo, paso 5-2) La grabacion T de mt/grabacion.h con las piezas reales de Kyty (docs/DISENO-MULTIHILO.md
// §20). Nadie lo llama todavia: con KYTY_MT=0 (y con KYTY_MT=1) el emulador no ejecuta nada de esto.
//
// Por hilo de traduccion (Hilo, creado en el hilo de render = M):
//  - el secundario de su Lane (MhSecondaries::Pools::ForThread), empezado con Inheritance{inside_rendering = false}: el
//    pase de render se abre y se cierra DENTRO del secundario (vkCmdBeginRendering en un secundario, Vulkan 1.3);
//  - pools de descriptores creados de antemano (Grabacion::DescHilo; T solo asigna, escribe y reinicia los suyos);
//  - anillo de subida sobre el StreamBuffer de su traductor (como Speculation::Translator::shader_upload), con vallas
//    por segmento: nunca espera; sin sitio, corte AnilloLleno;
//  - el handle del pipeline de FindGraphicsMt (Pipeline::pipeline; desalojado: corte), estado dinamico
//    (ResuelveDinamicoMt, renderDraw.cpp: el mismo calculo sin publicar), VB/IB de los aciertos del sondeo y la draw.
// Nada de Transit, barreras, M ni cerrojos globales: las transiciones son el PlanLayouts del segmento (efecto previo).
//
// Union (hilo de render, en orden; Ejecuta): descartes sin efectos (Grabacion::ReabreConLimpieza; publicacion dinamica;
// globales del BufferCache distintos (M2); promocion pendiente hecha y generacion de algun pipeline distinta (B1)) ->
// EndRendering del primario -> por cada efecto en orden: InicioPase =
// FrameGen::OnBeginRendering(state), UsoPipeline = BindPipelineHandle -> Pools::Execute -> Valla::Marcar(tick) ->
// InvalidateGraphicsState -> si Grabacion::DejaPaseConLimpieza: ResumeRendering(ultimo).
// (PROHIBIDO GRABAR, docs §24) Las transiciones NO las hace la union: las hace AcquireRenderTargets en MaterializaDraw,
// draw a draw, en la fase en orden de backendMt.h; antes, la prevalidacion (Mt::Prohibido::Ambito) asegura que ninguna
// draw del segmento necesita grabar nada en el primario (barrera, EndRendering, subida, copia, Flush, limpieza): si alguna
// lo necesita, el segmento entero va a serie sin materializar nada.
#include "graphics/guest_gpu/mt/extractorKyty.h"
#include "graphics/guest_gpu/mt/grabacion.h"
#include "graphics/host_gpu/renderer/mhSecondaries.h"
#include "graphics/host_gpu/renderer/pipeline/descriptorsMt.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <span>

namespace Libs::Graphics {
class StreamBuffer;
class Buffer;
class BufferCache;
class RenderContext;
class CommandBuffer;
class Image;
struct ImageSubresourceRange;
struct GraphicContext;
namespace HW {
class Context;
class UserConfig;
} // namespace HW
} // namespace Libs::Graphics

namespace Libs::Graphics::Mt::GrabacionKyty {

// El "device" de Grabacion::DescHilo / Grabador: vk::Device sobre los pools de UN hilo y su anillo.
struct Dev {
	using Pool      = vk::DescriptorPool;
	using Set       = vk::DescriptorSet;
	using SetLayout = vk::DescriptorSetLayout;
	vk::Device device        = nullptr;
	Buffer*    anillo        = nullptr; // (el StreamBuffer del traductor; nulo: memoria coherente, sin Flush)
	vk::Buffer anillo_handle = nullptr;
	[[nodiscard]] Pool CreaPool();                                   // M
	[[nodiscard]] bool Asigna(Pool pool, SetLayout layout, Set& out); // T (pool del hilo)
	void               Reinicia(Pool pool);                          // T (pool del hilo, GPU ya terminada)
	void               Escribe(uint32_t n, const vk::WriteDescriptorSet* w); // T (sets de sus pools)
	[[nodiscard]] vk::Buffer AnilloHandle() const;
	void                     AnilloFlush(uint64_t off, uint64_t tam);
};

using DrawT = Grabacion::DrawT<vk::DescriptorSet>;

struct SegmentoKyty {
	MhSecondaries::Recorded sec;
	Grabacion::Segmento     seg;
};

// Lo que un Hilo toma del emulador (M, en el hilo de render). `Piezas(context, anillo)` lo saca del RenderContext; la
// prueba de enlace (tests/GrabacionKytyEnlace.cpp) lo da con su doble de Vulkan.
struct PiezasHilo {
	vk::Device                              device = nullptr;
	vk::Buffer                              nulo   = nullptr; // BufferCache::GetBuffer(NULL_BUFFER_ID).Handle()
	Buffer*                                 anillo = nullptr; // su StreamBuffer (Flush); nulo: coherente
	vk::Buffer                              anillo_handle = nullptr;
	std::span<uint8_t>                      anillo_mem;
	std::unique_ptr<DescriptorSetBuilderMt> escrituras;
};
[[nodiscard]] PiezasHilo Piezas(RenderContext& context, StreamBuffer& anillo);

// Un hilo de traduccion. Construir y destruir: hilo de render (M; destruir con la GPU parada o tras el tick de su ultimo
// segmento). Lo demas: solo su hilo.
class Hilo {
public:
	Hilo(RenderContext& context, MhSecondaries::Pools& pools, uint32_t indice, StreamBuffer& anillo, uint32_t num_pools = 8);
	Hilo(PiezasHilo piezas, MhSecondaries::Pools& pools, uint32_t indice, uint32_t num_pools = 8);
	~Hilo();
	Hilo(const Hilo&)            = delete;
	Hilo& operator=(const Hilo&) = delete;

	// T: empieza un segmento (secundario del Lane) con el PlanLayouts del sondeo. `completado`: ultimo tick terminado.
	void Abre(TexMt::PlanLayouts* plan, uint64_t completado);
	// T, antes de preparar una draw: marca del anillo (lo que Sube reserve para ella se devuelve si la draw corta).
	void IniciaDraw();
	// T: datos de la draw al anillo (SRT aplanado / shader data de los PreparedBindings T). false: sin sitio.
	[[nodiscard]] bool Sube(const void* datos, uint64_t tam, uint64_t alin, vk::DescriptorBufferInfo& out);
	// T: graba la draw. Con corte: nada grabado; quita del plan del segmento y del Ctx lo de `elem` (el sondeo ya lo
	// habia apuntado) y devuelve el anillo a IniciaDraw.
	template <class Ctx>
	[[nodiscard]] Trad::Motivo Graba(const DrawT& d, size_t elem, TexMt::PlanLayouts& plan, Ctx& ctx) {
		const auto m = GrabaImpl(d, elem);
		if (m != Trad::Motivo::Ninguno) {
			plan.DescartarDesde(elem);
			std::erase_if(ctx.buferes, [&](const auto& b) { return b.first >= elem; });
			std::erase_if(ctx.imagenes, [&](const auto& t) { return t.first >= elem; });
		}
		return m;
	}
	// T: cierra el segmento (pase cerrado dentro del secundario) y termina el secundario.
	[[nodiscard]] SegmentoKyty Cierra(uint64_t orden);
	// T: lo tira sin ejecutar (Lane::Discard); su anillo y sus sets quedan libres.
	void Descarta();
	[[nodiscard]] uint64_t FallosAbre() const { return m_fallos_abre; }
	[[nodiscard]] bool     Abierto() const { return m_abierto; }

	// T: el VkBuffer nulo de los slots de vertices vacios (tomado en la M al crear el hilo).
	[[nodiscard]] vk::Buffer BuferNulo() const noexcept { return m_nulo; }
	// T: las escrituras de descriptores de los PreparedBindings T (DescriptorSetBuilderMt::BuildWrites: la misma
	// disposicion que CommitBindings), copiadas en `d`.
	[[nodiscard]] bool Escrituras(std::span<const PreparedBindings* const> prepared, DrawT& d);

private:
	[[nodiscard]] Trad::Motivo GrabaImpl(const DrawT& d, size_t elem);

	MhSecondaries::Lane&                                 m_lane;
	Dev                                                  m_dev;
	Grabacion::DescHilo<Dev>                             m_desc;
	Grabacion::Anillo                                    m_anillo;
	Grabacion::Vallas                                    m_vallas;
	Grabacion::Grabador<vk::CommandBuffer, Dev>          m_g;
	std::unique_ptr<DescriptorSetBuilderMt>              m_escrituras;
	std::vector<vk::DescriptorPool>                      m_pools; // (para destruirlos)
	Grabacion::Anillo::Marca                             m_marca {};
	Grabacion::Valla*                                    m_valla_draw = nullptr;
	vk::Buffer                                           m_nulo = nullptr;
	bool                                                 m_abierto = false;
	uint64_t                                             m_fallos_abre = 0; // (Abre sin secundario: fallo de Vulkan)
};

// Lo que T sabe de la draw (extractor + sondeo) para construir la DrawT.
struct EntradaDraw {
	const Extractor::Entrada*                   entrada = nullptr;
	const ExtractorKyty::Plan*                  plan    = nullptr;
	const Sondeo::PlanDraw<SondeoKyty::Cache>*  sondeo  = nullptr;
	const HW::Context*                          regs    = nullptr;
	const HW::UserConfig*                       ucfg    = nullptr;
	const GraphicContext*                       graphics = nullptr;
	vk::Buffer                                  nulo    = nullptr; // Hilo::BuferNulo
};
// T: la DrawT de una draw extraida y sondeada, salvo los descriptores (Hilo::Escrituras con los PreparedBindings T).
[[nodiscard]] Trad::Motivo ConstruyeDrawT(const EntradaDraw& in, DrawT& out);

// renderDraw.cpp: el estado dinamico desde un traductor (ResolveGraphicsDynamicParams sin publicar). false: una cascada
// nativa activa (corte); la M lo vuelve a mirar con PublicacionDinamicaActiva (si esta activa: descarte).
[[nodiscard]] bool ResuelveDinamicoMt(const HW::Context& regs, const GraphicContext& graphics,
                                      const ShaderVertexInputInfo& vs, const RenderColorInfo* colors, uint32_t color_count,
                                      const RenderDepthInfo& depth, bool con_prof, Grabacion::EstadoDinamico& out);
[[nodiscard]] bool PublicacionDinamicaActiva() noexcept;

// Lo que la union necesita del emulador (hilo de render).
struct Union {
	// (B1) PipelineCache::PromueveMt: m_mutex + PromoteOptimized, como la busqueda con cerrojo de la serie.
	std::function<void()> promueve;
	// (I-b, PROHIBIDO GRABAR) `prevalidado`: todas las draws del segmento pasaron la prevalidacion (MaterializaDraw con
	// Mt::Prohibido::Ambito contra el estado actual: ningun punto pidio grabar, ningun recurso repetido sin asegurar,
	// ninguna termina). `materializado`: despues, MaterializaDraw real de todas, en orden (sus Transit de
	// AcquireRenderTargets ya hechos, sin grabar nada). La union ya no transita nada.
	bool prevalidado   = false;
	bool materializado = false;
	// (M2) Los globales del BufferCache de ahora (GlobalesActuales).
	Grabacion::Globales globales {};
	// (5c, I-c) La TexMt::Seccion del trozo del segmento: tiene que seguir ABIERTA durante la union y el Execute (los
	// handles de vistas y pipelines que grabo T no se destruyen antes de cerrarla). Ejecuta sale con EXIT si es nula o
	// esta cerrada; el orquestador la cierra en Unir, despues de ejecutar todos los segmentos del trozo.
	const TexMt::Seccion* seccion = nullptr;
	// (SOLO controles de la prueba de enlace: error metido a proposito; en el emulador siempre false.)
	bool control_compara_handle = false; // compara el handle (ABA) en vez de la generacion
	bool control_sin_promover   = false; // no promueve antes de comparar
};
// (5c) Las condiciones de la union, comprobadas al entrar en Ejecuta (y por el verificador, que no ejecuta): I-a, ningun
// cerrojo de la cache de pipelines ni de los compiladores tomado en este hilo (PipelineMt::CerrojosEnEsteHilo() == 0);
// I-b (PROHIBIDO GRABAR), el segmento prevalidado y, para ejecutar (`para_ejecutar`), sus draws ya materializadas; I-c,
// `seccion` abierta. Sale con EXIT (activo tambien con KYTY_FINAL) y el motivo; `sin_salir` (solo las pruebas) devuelve el
// motivo en vez de salir. PrevalidaIncoherente: la usa backendMt.h si la materializacion real termina tras prevalidar.
enum class FalloUnion : uint8_t { Ninguno = 0, DentroDeCerrojo, SinPrevalidar, SinMaterializar, SeccionCerrada, PrevalidaIncoherente };
[[nodiscard]] const char* Nombre(FalloUnion f) noexcept;
FalloUnion CompruebaUnion(const Union& u, bool sin_salir = false, bool para_ejecutar = false);

// Hilo de render: los globales que AppendNativeWrites leeria ahora.
[[nodiscard]] Grabacion::Globales GlobalesActuales(BufferCache& cache);

// (5c) Hilo de render: si la union descartaria el segmento (sin efectos salvo la promocion de Union::promueve, que la serie
// haria igual). El verificador lo usa para no comparar lo que la union no ejecutaria.
[[nodiscard]] bool SeDescartaria(const CommandBuffer& primario, const SegmentoKyty& s, const Union& u);
// (5c) Hilo de render: el segmento no se ejecuta (su valla y su Slot quedan libres; el secundario no llega a la GPU).
void Suelta(SegmentoKyty& s);

// Union (hilo de render). false: descarte (ReabreConLimpieza, publicacion dinamica, globales o generacion de un pipeline
// distintos): las draws del segmento van en serie y el secundario no se ejecuta (su valla queda Libre).
[[nodiscard]] bool Ejecuta(CommandBuffer& primario, MhSecondaries::Pools& pools, SegmentoKyty& s, uint64_t tick_entrega,
                           const Union& u);
// [MT-EJECUTA inicio]

// (paso 3c-a, docs §31) KYTY_MT_EJECUTA=1 (leido una vez). Sin uso aun: nadie llama a EjecutaEnFlujo.
[[nodiscard]] bool EjecutaActivo() noexcept;
// (paso 3c-a) La union de una LISTA de segmentos (en el orden del juego) dentro del flujo del grabador Kyty.Record: lo de
// Ejecuta por segmento (mt/ejecutaFlujo.h), con vkCmdExecuteCommands como PAQUETE en su posicion exacta (los secundarios
// seguidos sin nada grabado entre ellos, en un solo paquete). `previas` (opcional): barreras del segmento i que quien
// llama graba en el primario justo antes de el. Devuelve cuantos se consumieron; el siguiente se descarto (Suelta: sus
// draws y las de despues van en serie). Sin KYTY_MT_EJECUTA=1: no ejecuta nada (Suelta todos) y devuelve 0.
[[nodiscard]] size_t EjecutaEnFlujo(CommandBuffer& primario, std::span<SegmentoKyty* const> segs, uint64_t tick_entrega,
                                    const Union& u, const std::function<void(size_t)>& previas = {});
// [MT-EJECUTA fin]

} // namespace Libs::Graphics::Mt::GrabacionKyty

#endif
