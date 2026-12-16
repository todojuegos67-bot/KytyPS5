#ifndef EMULATOR_INCLUDE_EMULATOR_GRAPHICS_GRAPHICSRENDER_H_
#define EMULATOR_INCLUDE_EMULATOR_GRAPHICS_GRAPHICSRENDER_H_

#include "common/abi.h"
#include "common/assert.h"
#include "common/common.h"
#include "graphics/guest_gpu/superResolution.h"
#include "graphics/host_gpu/renderer/pipeline/descriptors.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"
#include "graphics/host_gpu/renderer/renderTarget.h"
#include "graphics/guest_gpu/mt/bindingsT.h" // [MT-BINDT]
#include "graphics/guest_gpu/mt/grabacionAparte.h" // [MT-WEAVE]
#include "graphics/guest_gpu/mt/trad1Diferido.h" // [MT-WEAVE]
#include "graphics/host_gpu/vulkanCommon.h"
#include "local/tej-lag.h" // (tej-sinmutex: CatalogWrite)

#include "live-switch.h"
#include "weave.h"

#include <array>
#include <atomic>
#include <memory>
#include <optional>
#include <span>
#include <functional>
#include <shared_mutex>

#include "local/tej-linea.h"
#include <unordered_set>
#include <vector>

namespace DsNativoSombras {
struct NatSlot; // (ALFA-a: local/ds-nativo-sombras.h)
} // namespace DsNativoSombras
namespace PrepMt {
class Worker; // (prep-mt, KYTY_PREP_MT: src/local/prep-mt.h)
} // namespace PrepMt
namespace RnEscena {
struct Pase; // (ESCENA NATIVA: native/rn/rn-escena.h)
} // namespace RnEscena

namespace Libs::Graphics {
class StreamBuffer; // [MT-WEAVE]

// (mt materializa, docs §23) Los usos de imagen de una draw tal como los fijo AcquireRenderTargets: la imagen, el rango,
// el layout y el acceso con que la serie la transita, en el orden de sus Transit. Para I-b (TransitaKyty con la imagen
// real). Solo se rellena si quien llama lo pide (puntero no nulo): el camino de siempre no lo pide.
struct MtUsosDraw {
	struct Uso {
		ImageId               image {};
		ImageSubresourceRange range {};
		vk::ImageLayout       layout = vk::ImageLayout::eUndefined;
		vk::AccessFlags2      access {};
		bool                  profundidad = false;
	};
	std::array<Uso, RENDER_COLOR_ATTACHMENTS_MAX + 1> usos {};
	uint32_t                                          num = 0;
	void Apunta(ImageId image, const ImageSubresourceRange& range, vk::ImageLayout layout, vk::AccessFlags2 access,
	            bool profundidad) {
		EXIT_IF(num >= usos.size());
		usos[num++] = {image, range, layout, access, profundidad};
	}
};
struct DrawMaterializada; // (renderDraw.cpp: lo que MaterializaDraw deja para GrabaDraw)

class Image;  // (render1 F2)
class Buffer; // (render1 F2)

namespace HW {
class Context;
class UserConfig;
class Shader;
} // namespace HW
namespace Spec {
struct State;
} // namespace Spec

struct GraphicContext;
struct ShaderBufferResource;
struct ShaderComputeInputInfo;
struct RenderDepthInfo;
struct RenderColorInfo;
struct DrawCallInfo;
struct DrawEmitInfo;
struct DrawIndexBufferSource;
struct DrawRenderState;
class RenderContext;
class CommandScheduler;
struct RenderExecutorTestAccess;

enum class CommandBufferDebugOp : uint32_t {
	DispatchDirect,
	DrawIndex,
	DrawIndexAuto,
	EopWrite,
	EopInterrupt,
	EopWriteBack,
	EopFlip,
	EopWriteBackFlip,
	EopOnlyFlip,
	Unknown,
};

enum class DrawOffsetSource : uint8_t {
	DrawState,
	IndirectArgs,
};

struct DrawIndexArgs {
	uint32_t         index_count                = 0;
	const void*      index_addr                 = nullptr;
	uint32_t         instance_count             = 0;
	uint32_t         index_type_and_size        = 0;
	int32_t          base_vertex                = 0;
	uint32_t         first_instance             = 0;
	DrawOffsetSource offset_source              = DrawOffsetSource::DrawState;
	uint32_t         render_target_slice_offset = 0;
	// Arguments the GPU reads (gpu_args_count DrawIndexedIndirectArgs at gpu_args, gpu_args_stride
	// apart), not read on the CPU: index_count and index_addr then cover the whole index buffer.
	uint64_t gpu_args        = 0;
	uint32_t gpu_args_count  = 0;
	uint32_t gpu_args_stride = 0;
};

struct DrawAutoArgs {
	uint32_t         vertex_count               = 0;
	uint32_t         instance_count             = 0;
	uint32_t         first_vertex               = 0;
	uint32_t         first_instance             = 0;
	DrawOffsetSource offset_source              = DrawOffsetSource::DrawState;
	uint32_t         render_target_slice_offset = 0;
	// Arguments the GPU reads (DrawIndirectArgs), as in DrawIndexArgs.
	uint64_t gpu_args        = 0;
	uint32_t gpu_args_count  = 0;
	uint32_t gpu_args_stride = 0;
};

struct SubmitInfo {
	static constexpr uint32_t MaxSemaphores = 4;

	std::array<vk::Semaphore, MaxSemaphores>          wait_semaphores {};
	std::array<uint64_t, MaxSemaphores>               wait_ticks {};
	std::array<vk::PipelineStageFlags, MaxSemaphores> wait_stages {};
	std::array<vk::Semaphore, MaxSemaphores>          signal_semaphores {};
	std::array<uint64_t, MaxSemaphores>               signal_ticks {};
	uint32_t                                          num_wait_semaphores   = 0;
	uint32_t                                          num_signal_semaphores = 0;

	void AddWait(vk::Semaphore semaphore, uint64_t tick = 1,
	             vk::PipelineStageFlags stage = vk::PipelineStageFlagBits::eAllCommands) {
		EXIT_IF(semaphore == nullptr || num_wait_semaphores >= MaxSemaphores);
		wait_semaphores[num_wait_semaphores] = semaphore;
		wait_ticks[num_wait_semaphores]      = tick;
		wait_stages[num_wait_semaphores++]   = stage;
	}

	void AddSignal(vk::Semaphore semaphore, uint64_t tick = 1) {
		EXIT_IF(semaphore == nullptr || num_signal_semaphores >= MaxSemaphores);
		signal_semaphores[num_signal_semaphores] = semaphore;
		signal_ticks[num_signal_semaphores++]    = tick;
	}
};

class CommandBuffer {
public:
	~CommandBuffer() = default;

	KYTY_CLASS_NO_COPY(CommandBuffer);

	[[nodiscard]] bool IsInvalid() const;

	void SetDebugInfo(uint32_t op, uint64_t submit_id, uint32_t arg0 = 0, uint32_t arg1 = 0,
	                  uint32_t arg2 = 0, uint32_t arg3 = 0, uint64_t arg4 = 0);
	void BeginRendering(const RenderState& state) const;
	// (Mode 4, a speculation's thread, around one BeginRendering: RenderingHookScope) The begin's call recorded by the hook
	// instead when it returns true (a rendering naming a view its commit makes: table-xpr.inc's TableVirtualRendering).
	using RenderingHook = bool (*)(void* data, vk::CommandBuffer command, const vk::RenderingInfo& rendering);
	static inline thread_local RenderingHook t_rendering_hook      = nullptr;
	static inline thread_local void*         t_rendering_hook_data = nullptr;
	struct RenderingHookScope {
		RenderingHookScope(RenderingHook hook, void* data) noexcept { t_rendering_hook = hook, t_rendering_hook_data = data; }
		~RenderingHookScope() { t_rendering_hook = nullptr, t_rendering_hook_data = nullptr; }
		RenderingHookScope(const RenderingHookScope&)            = delete;
		RenderingHookScope& operator=(const RenderingHookScope&) = delete;
	};
	void EndRendering() const;
	// The render pass `state` again after an interruption (a copy of an attachment): its attachments loaded, not
	// cleared, and `state` kept as the current one, so that the next BeginRendering with it continues the pass.
	void ResumeRendering(const RenderState& state) const;
	// The render pass in progress is `state`'s, as BeginRendering compares them.
	[[nodiscard]] bool RenderingWith(const RenderState& state) const;
	// A render pass is in progress.
	[[nodiscard]] bool Rendering() const noexcept { return m_rendering; }
	// The render pass in progress (none: nullptr), as BeginRendering began it (spec_depth_layers2's commit).
	[[nodiscard]] const RenderState* OpenRendering() const noexcept { return m_rendering ? &m_render_state : nullptr; }
	// Raw internal graphics operations must invalidate the values recorded by
	// the ordinary draw path. Compute and transfer commands do not alter them.
	void InvalidateGraphicsState() const noexcept;
	// Advances with every InvalidateGraphicsState: a path that binds graphics
	// state itself can tell whether anything else bound state since.
	[[nodiscard]] uint64_t GraphicsGeneration() const noexcept { return m_graphics_generation; }

	[[nodiscard]] vk::CommandBuffer Handle() const;
	// (F5 pase 2, KYTY_NATIVO_SOMBRAS_INPASS) El render pass abierto y su estado (BeginRendering), para dibujar dentro.
	[[nodiscard]] bool               IsRendering() const noexcept { return m_rendering; }
	[[nodiscard]] const RenderState& CurrentRenderState() const noexcept { return m_render_state; }
	// Only the dispatch path can bypass a pending dependency, after preparing
	// resources. Every other host command drains it through Handle().
	[[nodiscard]] vk::CommandBuffer ChainHandle() const;
	[[nodiscard]] bool ComputeChainPending() const noexcept { return m_compute_access_pending; }
	void ContinueComputeChain() const;
	[[nodiscard]] vk::CommandBuffer HandleForFullBarrier() const;
	// Guest buffer copies in a row (Buffer::CopyInRun): one barrier before the run and one after it, recorded before
	// the next other command (Handle, ChainHandle; a full barrier covers it). A copy that reads what an earlier copy of
	// the run writes, or writes what one reads or writes, starts a new run.
	[[nodiscard]] vk::CommandBuffer CopyRunHandle(vk::Buffer source, uint64_t source_offset, vk::Buffer destination,
	                                              uint64_t destination_offset, uint64_t size) const;
	// A run is open: everything recorded since its barrier is its copies (any other command flushes it first).
	[[nodiscard]] bool InCopyRun() const noexcept { return !m_copy_run.empty(); }
	// A copy of what the open run wrote (a copy-feedback snapshot, BufferCache::ScheduleCopyFeedback): recorded when the
	// run ends, after its copies, behind one transfer barrier, then made available to the host. A copy of the run that
	// writes its source range starts a new run, which records it first.
	void CopyAfterRun(vk::Buffer source, uint64_t source_offset, vk::Buffer destination, uint64_t destination_offset,
	                  uint64_t size) const;
	// Local diagnostic (GPU marks): the handle without draining a pending dependency.
	[[nodiscard]] vk::CommandBuffer RawHandle() const noexcept { return m_buffer; }
	// The recorded work count after this buffer's last global barrier (CommandProcessor::EmitGlobalBarrier).
	[[nodiscard]] uint64_t& BarrierWork() const noexcept { return m_barrier_work; }

	[[nodiscard]] GraphicContext&   GetGraphics() const noexcept { return m_graphics; }
	[[nodiscard]] RenderContext&    GetContext() const noexcept { return m_context; }
	[[nodiscard]] HW::Context&      GetRegisters() const noexcept { return *m_registers; }
	[[nodiscard]] HW::UserConfig&   GetUserConfig() const noexcept { return *m_user_config; }
	[[nodiscard]] HW::Shader&       GetShaders() const noexcept { return *m_shaders; }

	// (int-weave2-b3) La vista de un worker del weave: los registros de la foto y un handle marcador (nadie graba en el: las // [MT-WEAVE]
	// ordenes del worker van a su grabacion aparte). // [MT-WEAVE]
	[[nodiscard]] static std::unique_ptr<CommandBuffer> WeaveVista(CommandScheduler& scheduler) { // [MT-WEAVE]
		static char marca = 0; // [MT-WEAVE]
		std::unique_ptr<CommandBuffer> b(new CommandBuffer(scheduler)); // [MT-WEAVE]
		b->m_buffer = vk::CommandBuffer(reinterpret_cast<VkCommandBuffer>(&marca)); // [MT-WEAVE]
		return b; // [MT-WEAVE]
	} // [MT-WEAVE]
	void WeaveFija(HW::Context& registers, HW::UserConfig& user_config, HW::Shader& shaders) noexcept { Bind(registers, user_config, shaders); } // [MT-WEAVE]
private:
	explicit CommandBuffer(CommandScheduler& scheduler);
	// A weave worker's view of `real` (context.cpp): its graphics generation and handle, with the worker's own
	// registers. Only the table path's worker instantiation is given it; it records through the apart marker (Aim), and
	// its calls go into the worker's apart buffer.
	CommandBuffer(const CommandBuffer& real, HW::Context& registers, HW::UserConfig& user_config, HW::Shader& shaders);
	void Aim(VkCommandBuffer_T* marker) noexcept { m_buffer = vk::CommandBuffer(marker); }
	// A worker's view at a render pass change inside its strand (context.cpp): the pass ended and `next` begun in its
	// buffer, as EndRendering and BeginRendering make them.
	void PassChange(const RenderState& next);
	// The weave's turn: the pass the spliced part of a worker's strand left open is `state`'s (nothing recorded).
	void AdoptRendering(const RenderState& state) {
		m_render_state = state;
		m_rendering    = true;
		m_secondary_contents = false; // (begun by the part's calls)
	}
	// KYTY_WEAVE_SECONDARIES: the open pass was begun with both contents flags (a whole strand's secondary may run in it).
	[[nodiscard]] bool SecondaryContents() const noexcept { return m_rendering && m_secondary_contents; }
	void Bind(HW::Context& registers, HW::UserConfig& user_config, HW::Shader& shaders) noexcept {
		m_registers   = &registers;
		m_user_config = &user_config;
		m_shaders     = &shaders;
	}

	void Begin();
	void End() const;
	void FlushCopyRun() const;
	void FlushRunTail() const;

	struct CopyRunRange {
		VkBuffer buffer;
		uint64_t begin, end;
		bool     written;
	};
	struct RunTailCopy {
		VkBuffer source, destination;
		uint64_t source_offset, destination_offset, size;
	};

	RenderContext&      m_context;
	GraphicContext&     m_graphics;
	mutable bool        m_compute_access_pending = false;
	mutable std::vector<CopyRunRange> m_copy_run; // a run's ranges (not empty: its after barrier is owed)
	mutable std::vector<RunTailCopy>  m_run_tail; // CopyAfterRun's copies, owed with the run's end
	mutable uint64_t    m_graphics_generation    = 0;
	vk::CommandBuffer   m_buffer          = nullptr;
	uint32_t            m_timestamp_slot  = UINT32_MAX; // live trace GPU timestamps
	uint32_t            m_debug_op        = 0;
	uint64_t            m_debug_submit_id = 0;
	uint32_t            m_debug_arg0      = 0;
	uint32_t            m_debug_arg1      = 0;
	uint32_t            m_debug_arg2      = 0;
	uint32_t            m_debug_arg3      = 0;
	uint64_t            m_debug_arg4      = 0;
	mutable RenderState m_render_state;
	mutable uint64_t    m_barrier_work = UINT64_MAX;
	mutable bool        m_rendering   = false;
	mutable bool        m_secondary_contents = false; // (SecondaryContents)
	mutable uint32_t    m_handle_requests = 0; // Handle and the like since Begin (none: nothing recorded)
	HW::Context*        m_registers   = nullptr;
	HW::UserConfig*     m_user_config = nullptr;
	HW::Shader*         m_shaders     = nullptr;

	friend class CommandScheduler;
	// The weave's: a worker's view and its pass changes; the turn reads m_rendering and m_render_state.
	friend class RenderExecutor;
};

class RenderExecutor {
public:
	explicit RenderExecutor(RenderContext& context): m_context(context) {}
	// (etapa1, KYTY_TEX_ANTICIPADA) Crea antes de su primer draw las texturas que el juego creo (descriptors.cpp).
	void TexAnticipadaDrain();
#if defined(KYTY_LOCAL_VULKAN_RECORDING) && defined(KYTY_WEAVE_TRASLADO)
	// (Traslado del weave, DSW GPL-2) The weave's executor state, when WeaveStart made it for this executor, goes with it:
	// weave-turn.inc.
	~RenderExecutor();
#endif
	KYTY_CLASS_NO_COPY(RenderExecutor);

	void DispatchDirect(uint64_t submit_id, CommandBuffer& buffer, uint32_t thread_group_x,
	                    uint32_t thread_group_y, uint32_t thread_group_z, uint32_t mode,
	                    uint64_t indirect_args = 0);
	// (compute-puro, KYTY_COMPUTE_PURO=1; computePuro.inc) El CS de argumentos indirectos cs_fe938d3a2d22b5c2 en
	// nativo y en lote. ComputePuroEs: ese CS y el modo encendido. ComputePuroAnadir: un dispatch del juego (tabla ud en
	// `ud`) comprobado y apuntado al lote (false: va por el camino normal; el lote pendiente se lanza antes).
	// ComputePuroLanzar: el lote pendiente, un solo dispatch propio, en este punto del envio.
	[[nodiscard]] bool ComputePuroEs(uint64_t cs_addr);
	[[nodiscard]] bool ComputePuroAnadir(CommandBuffer& buffer, uint64_t ud);
	void               ComputePuroLanzar(CommandBuffer& buffer, bool contar = true);
	// (verificacion, KYTY_COMPUTE_PURO_VERIFICAR=1) Tras el dispatch del emulador de una muestra: copia para comparar.
	void               ComputePuroTras(CommandBuffer& buffer);
	void               ComputePuroCorte(uint32_t opcode); // (el paquete que corto el lote, para el log)
	void               ComputePuroPuerta(uint32_t g);     // (12-11: por que un candidato no entra; ComputePuroNat::Puerta)
	// A state pass's direct dispatch (Spec::t_record): the copy the linear copy shader makes (journaled, as a speculation's
	// CopyBuffer journals it; one on GPU-written memory: its destination written) or the surface a compute clear clears
	// (predicted), as the catalog knows them.
	void PredictDispatch(const HW::Shader& sh_ctx, uint32_t thread_group_x, uint32_t thread_group_y,
	                     uint32_t thread_group_z, uint32_t mode, Spec::State& record);
	// An R_SUPER_RESOLUTION packet's upscale (graphics/guest_gpu/superResolution.h; renderSuperResolution.cpp).
	void RunSuperResolution(CommandBuffer& buffer, const SuperResolution::Packet& packet);
	// (render4, KYTY_DS_LINEAR_COPY_HOOK; local/ds-linear-copy-hook.h) The game's linear copy as its function announced
	// it in the command buffer (`commands`, `commands_bytes`: the announcement and the game's own packets after it),
	// made as DispatchDirect makes the copy shader's dispatch from its registers. False: not made (the game's packets
	// run). The GPU thread's executor only.
	[[nodiscard]] bool DsLinearCopy(CommandBuffer& buffer, uint64_t dst, uint64_t src, uint32_t count, uint32_t period,
	                                uint64_t commands, uint64_t commands_bytes);
	// (copia1, KYTY_COPIA1=1; local/copia1.h) A run of consecutive sealed announcements made as DsLinearCopy makes each,
	// in their order, under one check of its terms, one render lock and one census scope. Returns how many were made:
	// the first `made` of them; the one after (if any) was not made and its game's packets run, and the rest are left
	// to the command processor again.
	struct DsLinearCopyItem {
		uint64_t dst = 0, src = 0;
		uint32_t count = 0, period = 0;
		uint64_t commands = 0, commands_bytes = 0;
	};
	[[nodiscard]] uint32_t DsLinearCopyBatch(CommandBuffer& buffer, const DsLinearCopyItem* items, uint32_t n);
	// (F5 pase 1, KYTY_NATIVO_PASE_SSRCLEAR; local/ds-nativo-pase.h) The SSRClear pass made natively: the image of the
	// texture whose T# (8 dwords) the game's clear announced, cleared to 0 with Vulkan. False: not made (the game's
	// packets run). The GPU thread's executor only.
	[[nodiscard]] bool DsNativeClear(CommandBuffer& buffer, const uint32_t* tsharp);
	// (F5 pase 2, B1, KYTY_NATIVO_PASE_SOMBRAS=3; local/ds-nativo-sombras.h) Copia la capa `layer` de la imagen de
	// profundidad de las sombras (direccion `address`) a una imagen propia: la imagen de la cache pasa a TransferSrc con
	// su Transit y vuelve a su estado previo. Solo comprueba el mecanismo (nada se dibuja). El ejecutor del hilo de la GPU.
	[[nodiscard]] bool DsShadowCopyLayer(CommandBuffer& buffer, uint64_t address, uint32_t layer, const char** why);
	// (F5 pase 2, =3 / =1; dsSombrasNativas.inc) Sombras en cascada nativas. DsNatMark: una marca NATV del gancho de
	// 0xab57d0 (inicio o fin de un cubo; `kind_pass` = tipo | pase << 8). DsNatBeforeDraw: antes de cada draw; en el
	// primero del cubo copia la capa emulada a la imagen propia; true (solo =1, cascada ya validada): no hacer el draw.
	// El ejecutor de draws del hilo de la GPU.
	void               DsNatMark(CommandBuffer& buffer, uint32_t kind_pass, uint32_t seq);
	void DsNatAlfaProbe(CommandBuffer& buffer, const DsNativoSombras::NatSlot& slot); // (ALFA-a: resolver T#/S#, contar)
	[[nodiscard]] bool DsNatBeforeDraw(CommandBuffer& buffer, uint64_t index_addr, uint32_t index_count);
	[[nodiscard]] bool DsNatWants() const noexcept; // (un cubo de sombras marcado en curso: ProcessPm4 llama a DsNatBeforeDraw)
	// (RENDER-NATIVO F2b, KYTY_RN_SOMBRAS; dsSombrasNativas.inc) Alrededor de RnEnvio::Enviar de un punto / tramo de una
	// cascada de sombras grabada en el hilo del juego. Antes: false = no se puede ahora (descartar la lista, PM4 normal).
	[[nodiscard]] bool RnSombrasAntes(CommandBuffer& buffer, const uint32_t* packet);
	void               RnSombrasDespues(CommandBuffer& buffer, const uint32_t* packet);
	// (F2c) Las texturas de los PS que descartan (RnSombras::g_tex): resuelve las pedidas; con `usadas` (bit por entrada),
	// comprueba las de la lista y las pasa a lectura. false: alguna cambio o no se puede (descartar la lista).
	[[nodiscard]] bool RnSombrasTexturas(CommandBuffer& buffer, const uint64_t* usadas);
	// (escena-pura =2, native/rn/rn-escena-pura.h; dsSombrasNativas.inc) Antes de ejecutar una lista del G-buffer nativo:
	// 1 no es suya, 2 lista, 0 descartar (el emulador traduce el tramo). Servir: texturas pedidas por el hilo del juego.
	[[nodiscard]] int EscenaPuraAntes(CommandBuffer& buffer, const uint32_t* packet);
	void              EscenaPuraServir(CommandBuffer& buffer);
	// (RENDER-NATIVO F3b, KYTY_RN_PREPASO; rnPrepaso.inc) Lo mismo para la profundidad previa (DepthPrePass): VERIFICAR.
	[[nodiscard]] bool RnPrepasoAntes(CommandBuffer& buffer, const uint32_t* packet);
	void               RnPrepasoDespues(CommandBuffer& buffer, const uint32_t* packet);
	// (ESCENA NATIVA, KYTY_ESCENA_NATIVA=2/3; rnEscena.inc) El GBuffer grabado en el hilo del juego con recetas del hilo de
	// render. Iniciar: fija el grabador (hilo de render, una vez). Inicio: al llegar el recorrido del PM4 al primer paquete
	// del tramo de un pase registrado (graphicsRun.cpp): ANTES + envio de la lista (true: los draws del tramo se saltan);
	// false: el tramo se traduce y aprende (o verifica). Fin: al llegar al paquete de cierre. Grabar: hilo del juego.
	struct RnEscenaDraw; // (rnEscena.inc: lo que ExecutePreparedDraw sabe de un draw ya preparado)
	void               RnEscenaIniciar();
	// `itype_cp`: el tipo de indice del procesador al llegar al tramo (m_index_type_and_size: el heredado del ambito).
	[[nodiscard]] bool RnEscenaInicio(CommandBuffer& buffer, RnEscena::Pase* pase, int32_t itype_cp);
	void               RnEscenaFin();
	void               RnEscenaFotograma();
	void               RnEscenaDrawHecho(CommandBuffer& buffer, const RnEscenaDraw& d);
	[[nodiscard]] bool RnEscenaGrabar(RnEscena::Pase& pase);
	// (B1) La imagen de profundidad del ultimo draw (ResolveRenderDepthTarget: la misma busqueda del draw) y su direccion.
	ImageId  m_ds_last_depth_id {};
	uint64_t m_ds_last_depth_addr = 0;
	uint64_t m_ds_last_depth_seq  = 0; // (sube en cada ResolveRenderDepthTarget: =1 exige uno dentro del cubo)

	[[nodiscard]] PreparedBindings PrepareBindings(const ShaderStageRuntime& runtime);
	void PrepareBindingsInto(const ShaderStageRuntime& runtime, PreparedBindings& prepared);
	void                           FindBuffers(PreparedBindings& bindings);
	void PrepareBdaBindings(const PreparedBindings& first, const PreparedBindings* second = nullptr);
	void                           RebindBuffers(PreparedBindings& bindings);
	void                           RebindImages(PreparedBindings& bindings);
	[[nodiscard]] bool             AcquireImages(PreparedBindings& bindings);
	[[nodiscard]] bool             AcquirableImage(const TextureBinding& binding);
	void CommitBindings(CommandBuffer& buffer, vk::PipelineBindPoint pipeline_bind_point,
	                    const PipelineCache::Pipeline&     pipeline,
	                    std::span<PreparedBindings* const> bindings, bool compute_chain = false);
	// (mt PROHIBIDO GRABAR, pg5) Solo los Transit de texturas de CommitBindings (copia literal; descriptors.cpp).
	void TransitaTexturasCommit(vk::CommandBuffer vk_buffer, vk::PipelineBindPoint pipeline_bind_point,
	                            std::span<PreparedBindings* const> prepared_bindings, bool apunta);

	// (desc-mt, KYTY_CACHE_MT; descriptors.cpp) Descriptores por draw desde CUALQUIER hilo, solo aciertos: no crean nada,
	// no tocan estado (ni LRU, ni BindImage, ni subidas). true = `out` es exactamente lo que la via normal
	// (ResolveTexture / NativeSampler / NativeStorageBuffer) daria ahora; false = "fallo: resolver en el hilo de render".
	// Con KYTY_CACHE_MT=2 la via normal las llama tambien y cuenta las DIFERENCIAS ([cache-mt] descriptores).
	// Textura: solo muestreadas ya resueltas por el hilo de render a la misma epoca; `out.layout` = la de lectura.
	// (12-08e) `paginas`: una entrada de otra epoca de resolucion vale si ninguna imagen se registro ni se quito sobre sus
	// paginas desde entonces (el anillo sin cerrojo, como TryReuseSampledImage en modo paginas). `why` (opcional): 1 no
	// muestreada, 2 sin estado, 3 sin entrada (nunca publicada o otro T# en su hueco), 4 epoca, 5 la imagen ya no vale.
	[[nodiscard]] bool ResolveTextureMt(const ShaderRecompiler::IR::ImageResource&   resource,
	                                    const ShaderRecompiler::IR::DescriptorValue& value, TextureBinding& out,
	                                    bool paginas = false, int* why = nullptr) const;
	// (mt paso 5b.2b, T) La desc que el hilo de render publico (desc-mt) para este T# y este recurso, sin decodificar ni
	// consultar la cache de texturas: la del binding final (con HoldFromBaseLevel / HoldLayerRange ya aplicados). Llamar
	// dentro de la TexMt::Seccion del trozo. `motivo`: 1 tipo no cubierto (almacenamiento, escrita, atomica, comparacion),
	// 2 textura sin publicar. La M vuelve a resolver en orden y compara desc e id.
	[[nodiscard]] bool ResolveTextureDescT(const ShaderRecompiler::IR::ImageResource&   resource,
	                                       const ShaderRecompiler::IR::DescriptorValue& value, TextureCache::ImageDesc& desc,
	                                       uint32_t& motivo) const;
	// (int-cachet, T, tras motivo 2) Por que el T# no esta en desc-mt: Mt::CortesDetalle::Tex. // [MT-EJECUTA]
	[[nodiscard]] uint32_t DiagnosticaTexturaT(const ShaderRecompiler::IR::ImageResource& resource, // [MT-EJECUTA]
	                                           const ShaderRecompiler::IR::DescriptorValue& value) const; // [MT-EJECUTA]
	// (mt paso 5-1b punto 3, hilo de render) Peticiones de un solo uso para la draw siguiente que el extractor no ve desde
	// los registros: NativeXprStore y NativeXprVerify (graban y comparan tras la draw: M). mt/extractorKyty.cpp corta.
	[[nodiscard]] bool MtModosXpr() const noexcept { return m_native_xpr_store || m_native_xpr_verify.record != nullptr; }
	// Modo tabla: TableStore corre tras cada draw del camino normal. Sin TableTry de esa draw (el orquestador no lo hace)
	// no hay pareja pendiente y queda en StoreSinDraw::Note + NativeXprCaptureState: efecto en orden de la M (docs §19).
	[[nodiscard]] bool MtTablaActiva() const noexcept { return m_table_xpr != nullptr; }
	// Sampler `index` de `program` con las imagenes ya resueltas del draw (`images`, para el LOD bias / AF forzado).
	[[nodiscard]] bool ResolveSamplerMt(const ShaderRecompiler::IR::CompiledShaderInfo& program, uint32_t index,
	                                    const ShaderRecompiler::IR::DescriptorValue& value,
	                                    std::span<const TextureBinding> images, vk::Sampler& out) const;
	// V# de solo lectura: VkBuffer + desplazamiento alineado (y `buffer_offset`, el ajuste que va a shader_data). El
	// contenido NO se sincroniza aqui: el hilo de render sigue haciendo la subida de paginas sucias (ObtainBuffer).
	// [MT-BINDT] (paso 2, mt/bindingsT.h) PreparedBindings de `runtime` solo con aciertos T; devuelve el Motivo (0 = ok). Sin // [MT-BINDT]
	// [MT-BINDT] subidas (flattened_srt / shader_data_buffer quedan vacios: van al anillo). VerificaBindingsT: hilo de render. // [MT-BINDT]
	[[nodiscard]] static bool BindTActivo() noexcept; // [MT-BINDT]
	[[nodiscard]] static int  BindTModo() noexcept; // (KYTY_MT_BINDT: 0 no, 1 en la serie, 2 ademas desde la foto) // [MT-BINDT]
	[[nodiscard]] static uint64_t HashBindings(const PreparedBindings& v, const PreparedBindings* p); // [MT-BINDT]
	static void BindTFoto(uint32_t motivo, uint64_t hash) noexcept; // (hilo de render: la foto de la draw que viene) // [MT-BINDT]
	// [MT-BINDT] `pend` (d5 por anillo): los V# de lectura <= 16 KiB van al anillo de T y quedan ahi pendientes de la M; nulo: // [MT-BINDT]
	// [MT-BINDT] no se componen (detalle 5). VerificaBindingsT los materializa (mt/bindingsT.h::MaterializaSubidas) y compara. // [MT-BINDT]
	[[nodiscard]] uint32_t    PrepareBindingsT(const ShaderStageRuntime& runtime, PreparedBindings& out, // [MT-BINDT]
	                                           std::vector<Mt::BindingsT::Pendiente>* pend = nullptr) const; // [MT-BINDT]
	void VerificaBindingsT(PreparedBindings& t, uint32_t motivo, const PreparedBindings& serie, char etapa, // [MT-BINDT]
	                       const std::vector<Mt::BindingsT::Pendiente>& pend); // [MT-BINDT]
	[[nodiscard]] bool ResolveStorageBufferMt(const PreparedBindings::BufferSource& source,
	                                          const ShaderRecompiler::IR::BufferResource& resource,
	                                          vk::DescriptorBufferInfo& out, uint32_t& buffer_offset) const;

private:
	[[nodiscard]] bool ReadOnlyDrawBufferRangeSafe(GuestRange range, const DrawRenderState& state,
	                                               bool sampled_overlaps);
	struct TextureResolveCache;
	std::shared_ptr<TextureResolveCache> m_texture_resolve_cache;
	// (desc-mt) Lo publicado para los *Mt: entradas inmutables de ResolveTexture y decisiones de sampler (descriptors.cpp).
	struct DescMtState;
	std::shared_ptr<DescMtState> m_desc_mt_owner;
	std::atomic<DescMtState*>    m_desc_mt {nullptr};
	[[nodiscard]] bool DescMtPublicada(uint64_t hash, const ShaderRecompiler::IR::DescriptorValue& value, const ShaderRecompiler::IR::ImageResource& resource, uint64_t epoch) const; // [MT-EJECUTA]
	void                         DescMtPublishTexture(uint64_t hash, const ShaderRecompiler::IR::DescriptorValue& value,
	                                                  const ShaderRecompiler::IR::ImageResource& resource,
	                                                  const TextureBinding& binding, uint64_t epoch);
	void DescMtPublishSampler(const ShaderRecompiler::IR::CompiledShaderInfo& program, uint32_t index,
	                          const ShaderRecompiler::IR::DescriptorValue& value, std::span<const TextureBinding> images,
	                          bool lod_bias, bool no_force_af);

	bool TryDrawIndexRun(uint64_t submit_id, CommandBuffer& buffer, std::span<const DrawIndexArgs> draws,
	                     std::span<const uint64_t> argument_addresses);
	// False only for GPU-read arguments this draw cannot use (a mesh draw): the caller reads
	// them on the CPU and draws again.
	bool DrawIndex(uint64_t submit_id, CommandBuffer& buffer, const DrawIndexArgs& args);
	bool DrawAuto(uint64_t submit_id, CommandBuffer& buffer, const DrawAutoArgs& args); // as DrawIndex

	struct GraphicsBindings {
		PreparedBindings                vertex;
		std::optional<PreparedBindings> pixel;
	};

	[[nodiscard]] TextureBinding ResolveTexture(const ShaderRecompiler::IR::ImageResource& resource,
	                                            const ShaderRecompiler::IR::DescriptorValue& value);
	[[nodiscard]] TextureBinding ResolveTextureUncached(
	    const ShaderRecompiler::IR::ImageResource& resource,
	    const ShaderRecompiler::IR::DescriptorValue& value);
	[[nodiscard]] GraphicsBindings PrepareGraphicsBindings(const ShaderStageRuntime& vertex,
	                                                       const ShaderStageRuntime& pixel,
	                                                       bool                      pixel_active);
	void PrepareGraphicsBindingsInto(const ShaderStageRuntime& vertex,
	                                  const ShaderStageRuntime& pixel, bool pixel_active,
	                                  GraphicsBindings& bindings);
	void ResolveRenderColorTarget(CommandBuffer& buffer, RenderColorInfo& target,
	                              uint32_t render_target_slice_offset, uint32_t render_target_slot,
	                              bool ignore_target_mask = false, bool exact_format = false);
	void ResolveRenderDepthTarget(CommandBuffer& buffer, RenderDepthInfo& target);
	[[nodiscard]] bool DepthStencilCopy(CommandBuffer& buffer);
	[[nodiscard]] bool DepthToColorCopy(CommandBuffer& buffer);
	[[nodiscard]] bool PrepareDrawRenderState(CommandBuffer& buffer,
	                                          const DrawCallInfo& draw,
	                                          uint32_t            render_target_slice_offset,
	                                          bool log_setup_phases, DrawRenderState& state);
	bool ExecutePreparedDraw(uint64_t submit_id, CommandBuffer& buffer, const DrawCallInfo& draw,
	                         DrawRenderState& state, vk::PrimitiveTopology topology,
	                         const DrawEmitInfo& emit, const DrawIndexBufferSource& index_source,
	                         bool primitive_restart_enable, bool log_pipeline_phase,
	                         bool set_bind_debug, bool set_auto_debug);
	friend struct DrawMaterializada; // (usa GraphicsBindings)
	// (mt materializa, docs §23) ExecutePreparedDraw = MaterializaDraw y, si no termino, GrabaDraw, en ese orden.
	// MaterializaDraw: bindings, pipeline, buferes, render targets, NoteDraw/FlipSlot (estado de caches y efectos; las
	// transiciones y subidas que la serie mete en el primario ANTES de la draw siguen ahi). GrabaDraw: los comandos de la
	// draw y los ganchos que graban (Upscale, BeforeFlipDraw, RT particulas, AfterDraw, barrera, TableStore...).
	void MaterializaDraw(uint64_t submit_id, CommandBuffer& buffer, const DrawCallInfo& draw, DrawRenderState& state,
	                     vk::PrimitiveTopology topology, const DrawEmitInfo& emit,
	                     const DrawIndexBufferSource& index_source, bool primitive_restart_enable,
	                     bool log_pipeline_phase, bool set_bind_debug, bool set_auto_debug, DrawMaterializada& m,
	                     MtUsosDraw* usos);
	void GrabaDraw(uint64_t submit_id, CommandBuffer& buffer, const DrawCallInfo& draw, DrawRenderState& state,
	               vk::PrimitiveTopology topology, const DrawEmitInfo& emit, const DrawIndexBufferSource& index_source,
	               bool primitive_restart_enable, bool set_bind_debug, bool set_auto_debug, DrawMaterializada& m);
	void MtEjecutaGanchos(CommandBuffer& buffer, const DrawRenderState& state, vk::PrimitiveTopology topology, // [MT-EJECUTA]
	                      bool primitive_restart_enable, DrawMaterializada& m); // (mt 3c-b: draw de un segmento de T) [MT-EJECUTA]
	void CommitGraphicsState(CommandBuffer& buffer, const ShaderVertexInputInfo& input,
	                         const RenderColorInfo* colors, uint32_t color_count,
	                         const RenderDepthInfo& depth, vk::Pipeline pipeline,
	                         vk::ImageAspectFlags feedback_aspects);
	[[nodiscard]] RenderState AcquireRenderTargets(CommandBuffer& buffer, RenderColorInfo* colors,
	                                               uint32_t color_count, RenderDepthInfo& depth,
	                                               const std::optional<PreparedBindings>& pixel = std::nullopt,
	                                               MtUsosDraw* usos = nullptr);
	[[nodiscard]] bool        ResolveColorTargets(CommandBuffer& buffer,
	                                              uint32_t render_target_slice_offset);
	void                      BindImage(ImageId id, bool storage);
	void                      BindRenderTarget(ImageId id);
	void                      TrackImageBinding(ImageId id);
	void                      ResetBindings();
	// (`cleared`: the metadata address it cleared.)
	[[nodiscard]] bool        TryConsumeComputeMetaClear(const ShaderComputeInputInfo& input,
	                                                     const CommandBuffer& buffer, uint32_t group_x,
	                                                     uint32_t group_y, uint32_t group_z,
	                                                     uint32_t mode, uint64_t& cleared);
	[[nodiscard]] bool TryConsumeComputeImageClear(const ShaderComputeInputInfo& input,
	                                              CommandBuffer& command, uint32_t group_x,
	                                              uint32_t group_y, uint32_t group_z, uint32_t mode,
	                                              uint64_t* dcc_cleared = nullptr); // (spec6)

	// XPR draw capture for the offline replay tests (xpr-capture.h).
	void CaptureXprDraw(CommandBuffer& buffer, const DrawRenderState& state, const DrawIndexArgs& args);
	void CaptureXprTargets(const DrawRenderState& state, const GraphicsBindings& bindings);

	// Native XPR draws (src/local/native-xpr.inc).
	struct NativeXprDrawState;
	struct NativeXprRecord;
	struct NativeXprCache;
	struct NativeXprDrawArgs {
		uint64_t      index_address = 0, index_bytes = 0;
		vk::IndexType index_type    = vk::IndexType::eUint16;
		uint64_t      args_address  = 0; // GPU-side DrawIndexedIndirectCommand
		bool          keep_clears   = false;
	};
	std::shared_ptr<NativeXprCache> m_native_xpr;
	bool                            m_native_xpr_store = false; // next prepared draw stores
	struct NativeXprVerifyRequest {
		const NativeXprRecord*    record = nullptr;
		const NativeXprDrawState* state  = nullptr;
	} m_native_xpr_verify; // mode 2: the next prepared draw is compared with this record
	void NativeXprVerify(CommandBuffer& buffer, const DrawRenderState& state, const RenderState& rendering,
	                     std::span<PreparedBindings* const> stages, const DrawEmitInfo& emit);
	NativeXprCache& NativeXprState();
	void NativeXprRequestStore();
	void NativeXprKey(CommandBuffer& buffer, std::vector<uint32_t>& key) const;
	[[nodiscard]] uint64_t NativeXprStateKey(CommandBuffer& buffer) const;
	[[nodiscard]] vk::DescriptorSet NativeXprAllocateSet(vk::DescriptorSetLayout layout,
	                                                     vk::DescriptorPool& pool);
	void NativeXprRetire(std::unique_ptr<NativeXprRecord> record, bool keep_for_learning);
	void NativeXprRetireSet(vk::DescriptorPool pool, vk::DescriptorSet set);
	[[nodiscard]] const char* NativeXprBindResources(NativeXprRecord& record,
	                                                 std::span<PreparedBindings* const> stages,
	                                                 vk::DescriptorSetLayout layout, bool runtime);
	[[nodiscard]] bool NativeXprRebind(NativeXprRecord& record,
	                                   std::array<ShaderRecompiler::IR::ResourceSnapshot, 2>& fresh);
	[[nodiscard]] bool NativeXprTexelRangesClear(const NativeXprRecord& record);
	[[nodiscard]] bool NativeXprSwitchVariant(NativeXprRecord& record, uint64_t signature);
	void               NativeXprDropVariants(NativeXprRecord& record);
	[[nodiscard]] bool NativeXprRebindSlots(NativeXprRecord& record,
	                                        std::span<const std::pair<uint32_t, uint32_t>> images,
	                                        std::span<const std::pair<uint32_t, uint32_t>> buffers);
	void NativeXprCollect();
	void NativeXprSweepStates(NativeXprCache& cache, uint64_t frame);
	// A draw state's dynamic state, only what differs from what the emissions recorded in the command buffer.
	static void NativeXprEmitDynamic(NativeXprCache& cache, vk::CommandBuffer vk_buffer, const NativeXprDrawState& draw_state,
	                                 bool same_command);
	void NativeXprLearn(const NativeXprRecord& stale, NativeXprRecord& fresh);
	void NativeXprStore(CommandBuffer& buffer, const DrawRenderState& state,
	                    vk::PrimitiveTopology topology, bool primitive_restart_enable,
	                    const RenderState& rendering, std::span<PreparedBindings* const> stages,
	                    const DrawEmitInfo& emit);
	[[nodiscard]] bool NativeXprValidate(NativeXprRecord& record, uint64_t frame);
	[[nodiscard]] bool NativeXprReevaluate(NativeXprRecord& record);
	[[nodiscard]] bool NativeXprValidateResources(NativeXprRecord& record, uint64_t frame, bool mapping_moved);
	void NativeXprRetrace(NativeXprRecord& record);
	[[nodiscard]] bool NativeXprGather(NativeXprRecord& record);
	enum class NativeXprPatch { Done, Evaluate, Invalid };
	[[nodiscard]] NativeXprPatch NativeXprPatchDescriptors(NativeXprRecord& record);
	struct NativeXprDirect; // one direct draw (public NativeXprDirectDraw) with its record's offsets
	[[nodiscard]] bool NativeXprEmit(CommandBuffer& buffer, NativeXprRecord& record,
	                                 const NativeXprDrawState& draw_state,
	                                 const PipelineCache::Pipeline& pipeline,
	                                 std::span<const uint64_t> commands, uint64_t index_base,
	                                 uint64_t index_bytes, vk::IndexType index_type, bool keep_clears,
	                                 const NativeXprDirect* direct = nullptr);
	[[nodiscard]] bool NativeXprDraw(CommandBuffer& buffer, const NativeXprDrawArgs& args);
	// (render1 F2) Before a table / native record emission binds anything: whether this draw goes into the native batch
	// (`refuse` < Render1::Reasons: it cannot, for that reason); after the emission: its item.
	[[nodiscard]] bool Render1Begin(CommandBuffer& buffer, const NativeXprDrawState& draw_state, uint32_t refuse);
	[[nodiscard]] bool Render1Begin2(CommandBuffer& buffer, const NativeXprDrawState& draw_state, Image& image, uint32_t depth_index);
	void Render1Add(CommandBuffer& buffer, const NativeXprDrawState& draw_state, const PipelineCache::Pipeline& pipeline,
	                vk::DescriptorSet set, std::span<const uint32_t> offsets, vk::ShaderStageFlags push_stages,
	                std::span<const uint32_t> push, bool index_bound, vk::Buffer index_buffer, uint64_t index_offset,
	                uint64_t index_base, uint64_t index_bytes, vk::IndexType index_type,
	                std::span<const std::pair<Buffer*, uint64_t>> arguments, std::span<const uint32_t> group_sizes,
	                std::span<const uint64_t> commands);

public:
	// (Mode 4; table-xpr.inc) What a worker made for a draw until its commit publishes it (public: the kept holders' list is
	// a file-level static there).
	struct TableEntryHolder;
	// Runtime entry points for the command processor (kyty_local_native_xpr_mode).
	// A direct indexed draw (DRAW_INDEX_2 / DRAW_INDEX_OFFSET_2): its indices, count and instances; or a direct draw
	// of vertices (DRAW_INDEX_AUTO, not `indexed`: the count is of vertices; table draws only).
	struct NativeXprDirectDraw {
		uint64_t index_address  = 0;
		uint32_t index_count    = 0;
		uint32_t instance_count = 1;
		bool     indexed        = true;
		uint64_t indirect_args  = 0; // (indirect-tabla) no indexado: drawIndirect de estos argumentos (DrawIndirectArgs en la GPU)
		// (Traslado del weave, DSW GPL-2: KYTY_WEAVE_DRAW_INDIRECT) The fork's name for the same: a draw of vertices whose
		// one VkDrawIndirectCommand the GPU reads at this guest address (as DrawAutoArgs::gpu_args); 0 none. Set only by the
		// weave's reader (weave-order.inc); our own paths set indirect_args.
		uint64_t gpu_args = 0;
		bool     indirect = false; // (the fork's: a draw of vertices whose arguments the GPU reads; with gpu_args)
	};
	// `direct`: that draw instead of the DRAW_INDEX_INDIRECT run `commands`.
	[[nodiscard]] bool NativeXprTry(CommandBuffer& buffer, bool clean, std::span<const uint64_t> commands,
	                                uint64_t index_base, uint64_t index_bytes, vk::IndexType index_type,
	                                const NativeXprDirectDraw* direct = nullptr);
	// After a refused NativeXprTry: the normal path stores. Returns the log the
	// caller's ShaderReadObserver fills with the SRT evaluation's reads.
	[[nodiscard]] std::vector<std::pair<uint64_t, uint64_t>>* NativeXprReadLog();
	void NativeXprEndPacket();
	// (render1 F2, KYTY_RENDER1=2; local/render1-native.inc) The native depth batch: open, ended (drawn natively into
	// the shadow image and compared; `why`: Render1::End), and a draw of it not reproduced (`reason`: Render1::Reason).
	[[nodiscard]] bool Render1BatchOpen() const noexcept;
	void               Render1EndBatch(CommandBuffer& buffer, uint32_t why);
	void               Render1Taint(uint32_t reason);
	// (render1 F3, KYTY_RENDER1=3; local/render1-native.inc) A p0/p1 depth draw run (paired, Render1::t_current) drawn
	// ONLY the native way, into the game's own targets, where the packet is: true when drawn (the normal path then
	// neither translates nor records it); false: the normal path draws it, the reason counted.
	[[nodiscard]] bool Render1Draw(CommandBuffer& buffer, bool clean, std::span<const uint64_t> commands, uint64_t index_base,
	                               uint64_t index_bytes, vk::IndexType index_type);
	// Graphics registers may have changed without the observer seeing it.
	void NativeXprForgetState();
	// A clean draw (only user data and index state changed) after a table draw whose bindings still stand:
	// drawn the same way without the native path's lookups (KYTY_TABLE_XPR=2).
	[[nodiscard]] bool TableContinue(CommandBuffer& buffer, std::span<const uint64_t> commands, uint64_t index_base,
	                                 uint64_t index_bytes, vk::IndexType index_type, const NativeXprDirectDraw* direct);
	template <class Pol> // [MT-WEAVE]
	[[nodiscard]] bool TableContinueT(CommandBuffer& buffer, std::span<const uint64_t> commands, uint64_t index_base, // [MT-WEAVE]
	                                  uint64_t index_bytes, vk::IndexType index_type, const NativeXprDirectDraw* direct); // [MT-WEAVE]
	// Table dispatches (KYTY_TABLE_DISPATCH): a dispatch drawn the table way, and the normal path's dispatches.
	[[nodiscard]] bool TableDispatch(CommandBuffer& buffer, uint32_t groups_x, uint32_t groups_y, uint32_t groups_z,
	                                 uint64_t indirect_args, bool thread_dimensions);
	// Why the last TableDispatch that declined did (the hole's reason when a speculation's dispatch has no other way).
	const char* m_dispatch_declined = nullptr;
	// (`special`: the special path that took the dispatch, as a speculation's hole reason; null: none.)
	void TableDispatchSeen(const HW::ComputeShaderInfo& cs, const char* special, bool thread_dimensions);
	// What a speculative translation retired with `pending` (descriptor sets; CommandScheduler::PendingTick and up)
	// gets `tick`.
	void ResolvePendingTicks(uint64_t pending, uint64_t tick);
	// A speculation's executor draws with what `owner` (the graphics queue's) learned: its table pairs and dispatches,
	// draw states, linear copy shader and compute clears (RenderExecutor::Catalog); `role` its own proofs' (1..Roles-1:
	// one per speculation thread).
	void ReadCatalogOf(RenderExecutor& owner, uint32_t role) noexcept {
		m_catalog = &owner;
		m_role    = role;
		owner.m_catalog_readers.fetch_add(1, std::memory_order_relaxed);
	}
	static constexpr uint32_t Roles = 9;
	// (int-weave2-b2) Un executor worker del weave: su anillo (16 MiB, parcelas de 1 MiB) y las notas trad1 de su parcela. // [MT-WEAVE]
	// (int-compila1-fix) Tambien su cache de emision (NativeXprState) y su tabla (OwnTable): las crea el camino normal de la // [MT-WEAVE]
	// serie, que un worker nunca recorre; sin ellas WeaveEmpiezaTramo / TableTry desreferenciaban m_native_xpr NULO en la // [MT-WEAVE]
	// primera parcela (el juego se cerraba en la carga). En el hilo de render, en WeaveKyty::Arranca. // [MT-WEAVE]
	void WeaveHazWorker(StreamBuffer* ring) { m_weave_ring = ring; (void)NativeXprState(); (void)OwnTable(); } // [MT-WEAVE]
	[[nodiscard]] bool WeaveListo() const noexcept { return m_native_xpr != nullptr && m_table_xpr != nullptr; } // [MT-WEAVE]
	// (int-compila1-fix) Worker, tras una excepcion SEH en su draw (los destructores de esa draw no corrieron): deja la lectura // [MT-WEAVE]
	// del catalogo de este hilo y los punteros de la draw, para que la serie no espere a un lector que ya no existe. // [MT-WEAVE]
	void WeaveSueltaTrasExcepcion() noexcept { Catalog().m_catalog_mutex.SueltaLecturaDeEsteHilo(); m_weave_usos = nullptr, m_weave_trad1 = nullptr, m_weave_llamada = 0; } // [MT-WEAVE]
	void WeaveNotas(Mt::Trad1Dif::Notas* notas, uint32_t llamada) noexcept { m_weave_trad1 = notas, m_weave_llamada = llamada; } // [MT-WEAVE]
	void WeaveUsos(std::vector<Mt::Trad1Dif::Uso>* usos) noexcept { m_weave_usos = usos; } // [MT-WEAVE]
	// La serie, en orden, aplica el efecto trad1 diferido de una draw del worker (false: la draw la hace la serie). // [MT-WEAVE]
	[[nodiscard]] bool WeaveAplicaTrad1(const Mt::Trad1Dif::Nota& n); // [MT-WEAVE]
	// El worker: TableBlocksT<Worker> de una draw de tabla con el par del catalogo (como PrepEvaluate). false = hueco. // [MT-WEAVE]
	[[nodiscard]] bool WeaveTablaDraw(const HW::Shader& sh, std::array<vk::DeviceAddress, 2>& blocks, bool* writes); // [MT-WEAVE]
	// (prep-mt, KYTY_PREP_MT, src/local/prep-mt.h / prep-mt.inc) On the preparation worker's thread, from its state pass at a
	// draw (`sh`: the registers there): the table evaluation of that draw with `owner`'s catalog (read shared), stored in
	// the worker's slot for `packet`. Reads only guest pages without read watchers; changes nothing shared.
	static void PrepEvaluate(RenderExecutor& owner, const HW::Shader& sh, const uint32_t* packet, PrepMt::Worker& worker);

private:
	// Table draws (src/local/table-xpr.inc).
	struct TableXpr;
	struct TablePair;
	void TableMemoRetired(); // KYTY_TABLE_MEMO: a set left service (memo_epoch moves; table-xpr.inc)
	struct TableFlatStage;
	struct TableVariant;
	void TablePack(TablePair& pair, const std::array<TableFlatStage, 2>& flat);
	struct TableImageSet;
	// Deferred: the pair's table variant is on its way (TableTry): the normal path draws, storing no native record.
	enum class TableResult { Drawn, Native, Store, Deferred };
	std::shared_ptr<TableXpr> m_table_xpr;
	// The executor whose catalog this one reads (a speculation's: the graphics queue's), null: its own. It changes none
	// of it but its own proofs in it (Role: TablePair::generation, TableImageSet::validated_frame...); what it holds of
	// it across draws is dropped when the owner changed it (TableXpr::epoch).
	RenderExecutor* m_catalog = nullptr;
	uint32_t        m_role    = 0;
	// Executors that read this one's catalog (ReadCatalogOf): its draw states stay while there are any.
	std::atomic<uint32_t> m_catalog_readers {0};
	[[nodiscard]] RenderExecutor& Catalog() noexcept { return m_catalog != nullptr ? *m_catalog : *this; }
	// The catalog's owner changes its pairs and dispatches, image sets, draw states and compute clears under its lock
	// exclusively (CatalogWrite); another executor reads them under it shared (CatalogRead, on its own thread).
	// (tej-linea) Sin escritura compartida al leer (TejLinea::BrLock: contador por hilo lector en su linea) y en su
	// propia linea: antes un std::shared_mutex junto a m_catalog/m_role/m_table_xpr, que los trabajadores escribian
	// (lock_shared/unlock_shared) en cada draw y el render leia en cada draw.
	using CatalogMutex = TejLinea::BrLock;
	alignas(64) mutable CatalogMutex m_catalog_mutex;
	[[nodiscard]] std::unique_lock<CatalogMutex> CatalogWrite() const {
		// (tej-sinmutex) Si la sombra lo esta leyendo, el render espera: se cuenta (solo cuando lo encuentra ocupado).
		std::unique_lock l(m_catalog_mutex, std::try_to_lock);
		if (!l.owns_lock()) {
			const uint64_t t0 = __rdtsc();
			l.lock();
			if (TejLag::t_render) {
				TejLag::g_acc[TejLag::CatW].n.fetch_add(1, std::memory_order_relaxed);
				TejLag::g_acc[TejLag::CatW].ticks.fetch_add(__rdtsc() - t0, std::memory_order_relaxed);
			}
		}
		return l;
	}
	[[nodiscard]] std::shared_lock<CatalogMutex> CatalogRead() { return std::shared_lock(Catalog().m_catalog_mutex); }
	// (int-weave2-b) Anillo de subida propio de un executor worker del weave (16 MiB, parcelas de 1 MiB); nulo en la serie. // [MT-WEAVE]
	StreamBuffer* m_weave_ring = nullptr; // [MT-WEAVE]
	// (int-weave2-b3, docs §44) Grabacion aparte de un executor worker del weave (TableDrawT<Worker> graba en ella; nula en // [MT-WEAVE]
	// la serie). Los tipos de handle de Vulkan de mt/grabacionAparte.h. // [MT-WEAVE]
public: // [MT-WEAVE]
	struct WeaveVk { // [MT-WEAVE]
		using Pipeline = vk::Pipeline; using Layout = vk::PipelineLayout; using Set = vk::DescriptorSet; using Buffer = vk::Buffer; // [MT-WEAVE]
		using Punto = vk::PipelineBindPoint; using Etapas = vk::ShaderStageFlags; using TipoIndice = vk::IndexType; // [MT-WEAVE]
	}; // [MT-WEAVE]
	using WeaveGrabacion = Mt::Aparte::Grabacion<WeaveVk>; // [MT-WEAVE]
private: // [MT-WEAVE]
	WeaveGrabacion* m_weave_grab = nullptr; // [MT-WEAVE]
	Mt::Trad1Dif::Notas* m_weave_trad1   = nullptr; // [MT-WEAVE] (int-weave2-b2: las notas trad1 de la parcela en curso)
	uint32_t             m_weave_llamada = 0;       // [MT-WEAVE]
	std::vector<Mt::Trad1Dif::Uso>* m_weave_usos = nullptr; // [MT-WEAVE] (int-weave2-b2: rangos de V# de la draw del worker)
	[[nodiscard]] bool WeaveTrad1Worker(uint64_t address, uint64_t size, bool formatted, vk::DeviceAddress& device); // [MT-WEAVE]
	[[nodiscard]] uint32_t        Role() const noexcept { return m_role; }
	// The catalog's table (null: nothing learned yet), and this executor's own table state.
	[[nodiscard]] TableXpr*       CatalogTable() noexcept { return Catalog().m_table_xpr.get(); }
	TableXpr&                     OwnTable();
	void                          DropStaleCatalog();
	void                          TableForgetStates();
	void                          TableSweepPairs();
	// The linear copy shader the normal path last copied with (DemonsSouls::TryLinearCopy), the shader map generation
	// before its program was prepared, and its dispatches since (every 64th takes the normal path again).
	std::atomic<uint64_t> m_linear_copy_shader {0}, m_linear_copy_generation {0};
	uint32_t              m_linear_copy_uses = 0;
	// (clear-rapido, KYTY_CLEAR_RAPIDO=0 off, =2 verify) The pattern-fill clear shader (V# and value in its user data)
	// the normal path cleared an image with (TryConsumeComputeImageClear): its next dispatches clear from the registers
	// without preparing the program, as the linear copy above; every 64th takes the normal path again.
	struct PatternClearLearned {
		uint64_t shader = 0, generation = 0, regs = 0;
		uint32_t packed_stride = 0;
		bool     formatted = false;
	} m_pattern_clear;
	uint32_t m_pattern_clear_uses = 0;
	[[nodiscard]] bool TryPatternClearFromRegs(CommandBuffer& buffer, uint32_t group_x, uint32_t group_y,
	                                           uint32_t group_z, uint32_t mode);
	uint32_t              m_linear_copy_hook_uses = 0; // (render4: DsLinearCopy's; every 64th is left to the game's packets)
	// The metadata surfaces compute dispatches cleared (TryConsumeComputeMetaClear), by their shader and user data: a
	// speculation's hole of such a dispatch clears it (Spec::State::PredictClear). (Not the DCC fills
	// TryConsumeComputeImageClear tracks: the normal path consumes those only where it can clear the image, 10-06.)
	std::unordered_map<uint64_t, uint64_t> m_meta_clears;
	std::unordered_set<uint64_t>           m_meta_clear_shaders; // (spec5: their shaders, Spec::ClearGuess)
	TableResult TableTry(CommandBuffer& buffer, std::span<const uint64_t> commands, uint64_t index_base,
	                     uint64_t index_bytes, vk::IndexType index_type, const NativeXprDirectDraw* direct);
	template <class Pol> // (traslado weave parte 1: Mt::TablaPol::Politica::Serie / Worker, como Weave::Ordered / Worker) // [MT-WEAVE]
	TableResult TableTryT(CommandBuffer& buffer, std::span<const uint64_t> commands, uint64_t index_base, uint64_t index_bytes, // [MT-WEAVE]
	                      vk::IndexType index_type, const NativeXprDirectDraw* direct); // [MT-WEAVE]
	TableResult TableDraw(CommandBuffer& buffer, TablePair& pair, TableVariant& variant,
	                      const NativeXprDrawState& draw_state, std::span<const uint64_t> commands,
	                      uint64_t index_base, uint64_t index_bytes, vk::IndexType index_type,
	                      const NativeXprDirectDraw* direct);
	template <class Pol> // [MT-WEAVE] (int-weave2-b3: Mt::TablaPol::Politica::Serie / Worker)
	TableResult TableDrawT(CommandBuffer& buffer, TablePair& pair, TableVariant& variant, const NativeXprDrawState& draw_state, // [MT-WEAVE]
	                       std::span<const uint64_t> commands, uint64_t index_base, uint64_t index_bytes, vk::IndexType index_type, // [MT-WEAVE]
	                       const NativeXprDirectDraw* direct); // [MT-WEAVE]
public: // [MT-WEAVE]
	// (int-weave2-b3) Worker: la draw de tabla grabada en m_weave_grab (Drawn: una llamada mas; si no, hueco y nada grabado). // [MT-WEAVE]
	TableResult TableDrawWeave(CommandBuffer& buffer, TablePair& pair, TableVariant& variant, const NativeXprDrawState& draw_state, // [MT-WEAVE]
	                           std::span<const uint64_t> commands, uint64_t index_base, uint64_t index_bytes, vk::IndexType index_type, // [MT-WEAVE]
	                           const NativeXprDirectDraw* direct); // [MT-WEAVE]
	// Worker: al empezar un tramo, olvida lo ligado (su cache de emision y lo ultimo de su tabla), como la serie tras la purga. // [MT-WEAVE]
	void WeaveEmpiezaTramo(CommandBuffer& buffer); // [MT-WEAVE]
	// Serie, en orden: las llamadas [ini, fin) de `g` reproducidas en el primario de `buffer` (acciones aplicadas aqui), con // [MT-WEAVE]
	// la purga de estado dinamico y las caches de emision invalidadas despues. Devuelve las llamadas reproducidas enteras. // [MT-WEAVE]
	// `notas` (int-weave2-b2): las notas trad1 de la grabacion (por llamada, en orden): WeaveAplicaTrad1 antes de cada // [MT-WEAVE]
	// llamada; si una falla, se para ahi (esa draw y las siguientes, la serie). // [MT-WEAVE]
	// Worker: una draw del lector con su vista (CommandBuffer::WeaveVista con el estado de la foto). Drawn: grabada. // [MT-WEAVE]
	bool WeaveDrawTry(CommandBuffer& vista, std::span<const uint64_t> commands, uint64_t index_base, uint64_t index_bytes, // [MT-WEAVE]
	                         vk::IndexType index_type, const NativeXprDirectDraw* direct); // [MT-WEAVE]
	void WeaveGraba(WeaveGrabacion* g) noexcept { m_weave_grab = g; } // [MT-WEAVE]
	uint32_t WeaveReproduce(const WeaveGrabacion& g, uint32_t ini, uint32_t fin, CommandBuffer& buffer, // [MT-WEAVE]
	                        const Mt::Trad1Dif::Notas* notas = nullptr, bool (*antes)(const void*, uint32_t) = nullptr, // [MT-WEAVE]
	                        const void* ctx = nullptr); // [MT-WEAVE] (antes: p. ej. WeaveKyty::AplicaTrad1Llamada por llamada)
private: // [MT-WEAVE]
	[[nodiscard]] bool WeaveAplica(const Mt::Aparte::Orden<WeaveVk>& o, vk::CommandBuffer vk_buffer); // [MT-WEAVE]
	[[nodiscard]] TableImageSet* TableSetWeave(TablePair& pair); // [MT-WEAVE]
	[[nodiscard]] std::pair<Buffer*, uint64_t> WeaveObtiene(uint64_t address, uint64_t size); // [MT-WEAVE] (int-weave2-b3: IB/argumentos del worker)
	std::vector<uint32_t> m_weave_palabras; // [MT-WEAVE]
	std::vector<std::array<uint64_t, 3>> m_weave_copias; // [MT-WEAVE] (dir, bytes, epoca de CPU antes de la copia) de la llamada en curso
	[[nodiscard]] TableImageSet* TableResolveSet(CommandBuffer& buffer, TablePair& pair, const TableVariant* variant,
	                                             const NativeXprDrawState* draw_state, std::span<const uint32_t> words);
	[[nodiscard]] bool           TableValidateSet(TableImageSet& set);
	// TableValidateSet's answer read only, when it would write nothing but the set's stamps: proven this frame under
	// these registrations, or every image held as it was proven and its full check not due (a weave worker's proof).
	[[nodiscard]] bool           TableSetProven(const TableImageSet& set) const;
	void                         TableRuns(TablePair& pair);
	void                         TableReset(TablePair& pair);
	[[nodiscard]] bool           TableEvaluate(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data);
	template <class Pol> // [MT-WEAVE]
	[[nodiscard]] bool TableEvaluateT(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data); // [MT-WEAVE]
	// (prep-mt) The worker's evaluation of the current draw when still valid (1/0: TableEvaluate's result), else -1 (the
	// caller evaluates). KYTY_PREP_VERIFICA: a sample evaluated here too and compared.
	[[nodiscard]] int            PrepTry(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data);
	void LotesTemplado(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data, uint32_t stages, uint32_t kind,
	                   uint64_t t0); // (medir-lotes, KYTY_MEDIR_LOTES: solo mide)
	void                         TableGather(const TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data);
	template <class Pol> // [MT-WEAVE]
	void TableGatherT(const TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data); // [MT-WEAVE]
	[[nodiscard]] TableImageSet* TableSet(CommandBuffer& buffer, TablePair& pair, const TableVariant* variant,
	                                      const NativeXprDrawState* draw_state);
	template <class Pol> // [MT-WEAVE]
	[[nodiscard]] TableImageSet* TableSetT(CommandBuffer& buffer, TablePair& pair, const TableVariant* variant, // [MT-WEAVE]
	                                       const NativeXprDrawState* draw_state); // [MT-WEAVE]
	[[nodiscard]] bool           TableBlocks(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data,
	                                         std::array<vk::DeviceAddress, 2>& blocks, bool* writes);
	template <class Pol> // [MT-WEAVE] (int-weave2-b: Mt::TablaPol::Politica::Serie / Worker)
	[[nodiscard]] bool TableBlocksT(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data, // [MT-WEAVE]
	                                std::array<vk::DeviceAddress, 2>& blocks, bool* writes); // [MT-WEAVE]
	void                         TablePrepareBda(const TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data);
	[[nodiscard]] bool           TableTransit(const TableImageSet& set, vk::CommandBuffer vk_buffer,
	                                          const NativeXprDrawState* draw_state);
	// TableTransit would record nothing: the set's images are those the draw state's targets allow, none awaits an
	// upload or a clear, none is written by the shaders, and each is in its layout and access (read only; a weave
	// worker's).
	[[nodiscard]] bool TableTransitPlaced(const TableImageSet& set, const NativeXprDrawState* draw_state) const;
	void TableStore(CommandBuffer& buffer, const DrawRenderState& state, vk::PrimitiveTopology topology,
	                bool primitive_restart_enable, const RenderState& rendering, bool storable);
	void NativeXprCaptureState(CommandBuffer& buffer, const DrawRenderState& state, const RenderState& rendering,
	                           uint64_t state_key);
	[[nodiscard]] bool NativeXprTargetsCurrent(const NativeXprDrawState& draw_state);
	[[nodiscard]] bool NativeXprEmitTargets(const NativeXprDrawState& draw_state, vk::CommandBuffer vk_buffer);
public: // (traslado weave)
	// --- Traslado del weave (DevList1454/KytyPS5, weave-base, GPL-2): declarations of the fork's render.h. ---
	// NativeXprTargetsCurrent's proof, read only: the targets current at the resolution epoch of now, and what it then
	// writes to the draw state. `shortcut`: the registration log may be read (the GPU thread's; never a weave
	// worker's).
	struct NativeXprTargetsProof {
		uint64_t epoch = 0, erased = 0, checked = 0, span_begin = 0, span_end = 0;
	};
	[[nodiscard]] bool NativeXprTargetsProve(const NativeXprDrawState& draw_state, NativeXprTargetsProof& proof,
	                                         bool shortcut);
	// (The fork's form, which the weave's turn calls: `reading` and `command` are its own (KYTY_TABLE_TARGET_READ,
	// spec_depth_layers2), which ours has not; the turn emits the targets as our GPU thread's own draw would.)
	[[nodiscard]] bool NativeXprEmitTargets(const NativeXprDrawState& draw_state, vk::CommandBuffer vk_buffer,
	                                        const TableImageSet* /*reading*/, const CommandBuffer* /*command*/) {
		return NativeXprEmitTargets(draw_state, vk_buffer);
	}
	// NativeXprEmitTargets would refuse nothing and record nothing: every target live, GPU-owned, with no fast clear
	// pending since its last emission, its whole image in the target's layout (read only; a weave worker's).
	[[nodiscard]] bool NativeXprTargetsPlaced(const NativeXprDrawState& draw_state) const;
	// The shader access a table image set adds to target `id` (KYTY_TABLE_TARGET_READ; none: empty).
	[[nodiscard]] static vk::AccessFlags2 TableTargetRead(const TableImageSet& set, ImageId id);
	// A weave worker's own state for the table path's worker instantiation (weave-draw.inc): its own lookups, entries,
	// ring copies, emission, last draw and proofs. One a thread, made at its first use.
	struct WeaveScratch;
	[[nodiscard]] static WeaveScratch& WeaveHere();
	// The table a policy keeps its lookups, entries and last draw in: the executor's own, or the worker's scratch's;
	// what its last emission left bound (NativeXprCache::Emit); and its NativeXprTargetsCurrent.
	template <typename P>
	[[nodiscard]] TableXpr& TableOf();
	template <typename P>
	[[nodiscard]] auto& TableEmit();
	template <typename P>
	[[nodiscard]] bool TableTargetsCurrent(const NativeXprDrawState& draw_state);
	// The worker's thread, before its parcel's first draw: the linear copies listed before the parcel and not yet run
	// as it began (`run`: the records the GPU thread has run), one WeaveCopy each, which its reads go through.
	static void WeaveCopiesBegin(const std::atomic<uint64_t>* run);
	static void WeaveCopy(uint64_t index, uint64_t dst, uint64_t src, uint64_t bytes, bool decoded);
	static void WeaveCopiesEnd();
	// The weave (weave.h). A worker's table draw (weave-draw.inc), from the command processor's walk of a parcel on
	// `view`, the worker's view of the GPU thread's command buffer: the table path's worker instantiation,
	// TableContinue<Weave::Worker> when `clean`, else TableTry<Weave::Worker>.
	TableResult WeaveTableDraw(CommandBuffer& view, std::span<const uint64_t> commands, uint64_t index_base,
	                           uint64_t index_bytes, vk::IndexType index_type, const NativeXprDirectDraw* direct,
	                           bool clean);
	// The linear copy shader's address (0: none found yet) and the shader map generation it was found at, for the
	// weave's reader (its records of the game's linear copies).
	[[nodiscard]] uint64_t LinearCopyShader(uint64_t& generation) const {
		generation = m_linear_copy_generation.load(std::memory_order_acquire);
		return m_linear_copy_shader.load(std::memory_order_acquire);
	}
	// Weave: the worker and the turn
	// A worker's side (weave-worker.inc), from the command processor's walk of a parcel on worker `worker`'s thread, in
	// this order. WeaveParcelBegin, once the processor holds the parcel's start registers: the worker's view bound to
	// them, the parcel's result cleared (the apart buffers its slot's last parcel left freed here, on the worker), the
	// clocks taken before any read, a slab of the worker's ring, its recording apart begun; false: nothing of it can be
	// made, and it is never opened. WeaveStretch at its first draw packet and at each cut: its needs are grouped from
	// there, and the strand breaks. WeaveDraw at each draw packet, with the arguments the native entries decode: the
	// table draw under a DrawScope, made (a Made record, its calls in the strand's apart buffer) or a hole. WeaveHole:
	// a draw packet the walk declines itself. WeaveStrandStart after a made draw: the start image of the strand it
	// began, for the walk to fill as the registers were before the draw packet (null: it went on in the strand before).
	// WeaveSpoil: a packet the walk could not take. WeaveParcelEnd, always: the last strand closed, the slab kept, the
	// pages merged, the objects, the strands' lists and the register log's block_next made.
	[[nodiscard]] bool              WeaveParcelBegin(uint32_t worker, Weave::Parcel& parcel, HW::Context& registers,
	                                                 HW::UserConfig& user_config, HW::Shader& shaders);
	void                            WeaveStretch(const uint32_t* packet);
	[[nodiscard]] bool              WeaveDraw(const uint32_t* packet, const uint32_t* packet_end, bool clean,
	                                          std::span<const uint64_t> commands, uint64_t index_base, uint64_t index_bytes,
	                                          vk::IndexType index_type, const NativeXprDirectDraw* direct);
	void                            WeaveHole(Weave::Miss miss);
	[[nodiscard]] Weave::Registers* WeaveStrandStart() noexcept;
	void                            WeaveSpoil() noexcept;
	[[nodiscard]] uint32_t          WeaveMadeCount() const noexcept; // (the register log takes one entry each)
	void                            WeaveParcelEnd();
#if !defined(_WIN32)
	// (Linux, KYTY_WEAVE_TABLE_READS: a register table the walk read itself, noted among the pages the parcel read, so
	// the turn's mapping and write-ring tests cover it as they cover the draws' reads.)
	void WeaveNoteRead(uint64_t address, uint64_t bytes);
#endif
	// What the table path's worker instantiation asks of its worker (weave-worker.inc). The parcel being made: its
	// result takes the draw's notes, and result->made.back() is the draw's own record (WeaveDraw made it). Why the draw
	// is declined. Bytes of the parcel's slab for a block or a copy ({null, 0}: no room). The parcel's serial, its ring
	// copies' sharing terms. A count that moves whenever nothing the worker's buffer bound may be assumed bound (the
	// worker's emission and last draw are then forgotten). WeavePass, first in the worker's TableDraw: the draw's pass
	// noted, and at a change a new stretch there, the pass ended and the next begun in the strand's buffer.
	[[nodiscard]] static Weave::Parcel&                         WeaveParcel() noexcept;
	static void                                                 WeaveMiss(Weave::Miss miss) noexcept;
	[[nodiscard]] static std::pair<uint8_t*, vk::DeviceAddress> WeaveSlabTake(uint64_t size,
	                                                                          uint64_t alignment) noexcept;
	[[nodiscard]] static uint64_t                               WeaveParcelSerial() noexcept;
	[[nodiscard]] static uint64_t                               WeaveForgetCount() noexcept;
	void WeavePass(CommandBuffer& view, const RenderState& rendering);
	// The GPU thread's side (weave-turn.inc). WeaveStart, before the threads start: each worker's view of the command
	// buffer aimed at the apart marker, and its ring (direct calls); `same` compares the processor's registers with the
	// worker's before a strand's draw (its start image, and the register log past its first draw). WeaveOpen at a
	// parcel's first draw packet, its worker done and its start registers the GPU thread's: nothing it read moved since
	// (each refusal counted); true: open. What the command processor's records of the game's linear copies say of the
	// parcel: every copy it read through ran as recorded (`copies_matched`), and the write-clock windows of those
	// copies, (begin, end] and sorted, which the write ring's test passes over
	// (`copies_passed`). WeaveTurnAt at each draw packet of the open parcel: true when a part of a strand was spliced
	// there (`until` the packet after it); false: the GPU thread makes the draw. WeaveSkip after a splice: the part's
	// made draws, when its packets may be skipped by the parcel's register log. WeaveClose: the open parcel closed.
	// WeaveRelease: a parcel's slab released once (`used`: by the GPU thread, with the tick of now). WeaveReclaim: the
	// slabs whose tick is done freed (`sparing`, KYTY_WEAVE_TURN_CUTS bit 1: only at every 16th call, or at once after a
	// worker found no room).
	[[nodiscard]] bool WeaveStart(uint32_t workers, const void* processor,
	                              bool (*same)(const void* processor, const Weave::Registers& start,
	                                           const Weave::RegisterLog& log, uint32_t first, uint32_t index));
	// A start that failed (no weave thread runs, no parcel was opened): what WeaveStart made, the views and rings,
	// freed.
	void WeaveForget();
	[[nodiscard]] bool WeaveOpen(Weave::Parcel& parcel, bool copies_matched,
	                             std::span<const std::pair<uint64_t, uint64_t>> copies_passed);
	[[nodiscard]] bool WeaveTurnAt(const uint32_t* packet, const uint32_t*& until);
	[[nodiscard]] bool WeaveSkip(uint32_t& begin, uint32_t& end) noexcept;
	void               WeaveClose() noexcept;
	void               WeaveRelease(Weave::Parcel& parcel, bool used);
	void               WeaveReclaim(bool sparing = false);
	// KYTY_WEAVE_TURN_NOTES (weave_turn_notes; 1 with the weave): the turn emits a draw state's targets and transits a
	// set only when TableDraw's note of their last placement no longer holds, and notes what it places. WeaveOpen
	// reads it once a turn; the weave's start line gives it.
	[[nodiscard]] static std::atomic<int64_t>& WeaveTurnNotes();
	// (The turn's recopy: a copy in the table upload ring of a small range the guest wrote, as TableBlocks makes one; 0:
	// none. table-xpr.inc.)
	[[nodiscard]] vk::DeviceAddress TableRingCopy(uint64_t address, uint64_t size);
	// KYTY_WEAVE_PAGE_CHAINS (weave_page_chains; 1 with the weave): a worker keeps the bytes it reads as pieces chained
	// by page, so the parcel's end sorts its pages, not its ranges, and the open's write-ring test walks the pieces of
	// a page an entry lands on. WeaveParcelBegin reads it once a make; the weave's start line gives it.
	[[nodiscard]] static std::atomic<int64_t>& WeavePageChains();
	// Their parts: a worker's strand break and stretch; the turn's needs, strand test, depth clear plan, recopies,
	// stamps and image-start test.
	struct WeaveClear;
	static void        WeaveBreak();
	static void        WeaveSecondary(); // (KYTY_WEAVE_SECONDARIES: the strand just ended, as a secondary)
	static void        WeaveNewStretch(const uint32_t* packet);
	void               WeaveNeedsAt(const uint32_t* packet);
	void               WeaveTest(uint32_t strand);
	[[nodiscard]] bool WeaveClearPlan(const NativeXprDrawState& state, WeaveClear& clear);
	[[nodiscard]] bool WeaveRecopyable(uint32_t made, uint32_t use);
	[[nodiscard]] bool WeaveRecopy(uint32_t made, uint32_t use);
	void               WeaveStamps(uint32_t strand, uint32_t begin, uint32_t end);
	[[nodiscard]] bool WeaveStartsHit(const Weave::Parcel& parcel);
	// Weave: end of the worker and the turn
private: // (traslado weave)


private:
	RenderContext&                        m_context;
	std::vector<ImageId>                  m_bound_images;
	std::vector<vk::DescriptorBufferInfo> m_descriptor_buffers;
	std::vector<vk::DescriptorImageInfo>  m_descriptor_images;
	std::vector<vk::WriteDescriptorSet>   m_descriptor_writes;
	std::vector<uint32_t>                 m_image_occurrences;
	std::unordered_set<uint64_t> m_unrepresentable_textures;
	std::unordered_set<uint64_t> m_depth_tiled_reports;

	friend class CommandProcessor;
	friend struct RenderExecutorTestAccess;
};

[[nodiscard]] bool ResolveComputeBufferFill(const ShaderComputeInputInfo& input, uint32_t group_x,
                                            uint32_t group_y, uint32_t group_z, uint32_t mode,
                                            ShaderBufferResource& descriptor,
                                            uint32_t& packed_clear, uint64_t& size);

} // namespace Libs::Graphics

#endif /* EMULATOR_INCLUDE_EMULATOR_GRAPHICS_GRAPHICSRENDER_H_ */
