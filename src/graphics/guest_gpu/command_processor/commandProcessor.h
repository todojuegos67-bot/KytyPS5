#ifndef GRAPHICS_GUEST_GPU_COMMAND_PROCESSOR_COMMAND_PROCESSOR_H
#define GRAPHICS_GUEST_GPU_COMMAND_PROCESSOR_COMMAND_PROCESSOR_H

#include "common/assert.h"
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/guest_gpu/pssr.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/renderer/drawPipe.h"

#include <array>
#include <cstdint>
#include <source_location>
#include <span>
#include <vector>

namespace Libs::Graphics {

bool TestWaitRegMemValue(uint64_t value, uint64_t ref, uint64_t mask, uint32_t func);

enum class Pm4ProcessResult { Complete, Blocked };

enum class ContextStateOperation : uint32_t {
	Clear     = 0,
	Push      = 1,
	Pop       = 2,
	PushClear = 3,
};

class Pm4Execution {
public:
	[[nodiscard]] bool MadeProgress() const noexcept { return m_made_progress; }
	// Draw prep (KYTY_DRAW_PREP): the submission number of a graphics command stream (0: not
	// counted), whose draw and dispatch packets are numbered as the scanner numbers them.
	void SetPrepSeq(uint64_t seq, uint32_t queue) noexcept {
		m_prep_seq   = seq;
		m_prep_queue = queue;
	}

private:
	friend class CommandProcessor;

	struct BufferCursor {
		std::span<const uint32_t> commands;
		uint32_t                  offset_dw = 0;
	};

	std::vector<BufferCursor> m_buffer_stack;
	std::span<const uint32_t> m_next_buffer;
	bool                      m_chain         = false;
	bool                      m_suspended     = false;
	bool                      m_made_progress = false;
	uint64_t                  m_prep_seq      = 0;
	uint32_t                  m_prep_queue    = 0;
	uint32_t                  m_prep_ordinal  = 0;
	const uint32_t*           m_prep_packet   = nullptr; // the last numbered packet
	// KYTY_SRT_DEFER: the dispatch packet last suspended for SRT bytes to land, and how often.
	const uint32_t*           m_deferred_packet = nullptr;
	uint32_t                  m_defer_count     = 0;
	uint64_t                  m_deferred_tick   = 0;
};

struct CommandProcessorState;

class CommandProcessor {
public:
	struct FlipInfo {
		int     handle    = 0;
		int     index     = 0;
		int     flip_mode = 0;
		int64_t flip_arg  = 0;
	};

	CommandProcessor(RenderContext& renderer, int interrupt_event_id)
	    : m_renderer(renderer), m_interrupt_event_id(interrupt_event_id) {}
	~CommandProcessor() = default;

	KYTY_CLASS_NO_COPY(CommandProcessor);

	void Reset();
	void ApplyContextStateOperation(ContextStateOperation operation);
	// wolv-weave-b (KYTY_WEAVE; adaptado de DevList1454/KytyPS5 weave-base, GPL-2): los registros y el resto del
	// estado del procesador (no la cola que sirve) guardados en un CommandProcessorState y tomados de uno; una
	// traduccion del weave empieza desde el estado del procesador y, empalmada, deja el suyo. Solo los llama el weave.
	void SaveStateTo(CommandProcessorState& state) const;
	void CopyStateFrom(const CommandProcessorState& state);
	// El estado que los draws y dispatches cambian ademas de los registros que leen es el mismo.
	[[nodiscard]] bool SameDrawState(const CommandProcessorState& other) const;
	// Los mismos registros, RAM de constantes y estado de draw (todo lo que CopyStateFrom copia salvo el flip, el
	// submit id y m_ce_complete).
	[[nodiscard]] bool SameState(const CommandProcessorState& other) const;
	// ---- wolv-weave-b (2h) solo weave
	// wolv-weave-b (2h): el empalme. El primer miembro de los registros (R) o del estado de draw (D) que un draw lee y
	// que difiere de `other` (su nombre), o null si todos coinciden. Fuera: los contadores CE/DE, el aplazamiento de
	// CompleteDraw y el contador de oclusion sintetico (los usan otros paquetes, que el worker no toma).
	[[nodiscard]] const char* WeaveDrawDifference(const CommandProcessorState& other) const;
	// wolv-weave-b (18/12): la barrera de un vaciado parcial grabada por un worker del weave en su Recorder (la de
	// EmitGlobalBarrier sin el mutex del renderizador ni las capas skip/sink, que el weave apaga). Solo la llama
	// el WorkerFlush del weave (weaveTurn.cpp).
	void WeaveFlushBarrier();
	// wolv-weave-b (18/12 d): el lector del weave sigue un draw indirecto (DRAW_INDIRECT 0x24, DRAW_INDEX_INDIRECT 0x25,
	// DRAW_INDIRECT_MULTI 0x2C, DRAW_INDEX_INDIRECT_MULTI 0x38) como lo deja el hilo GPU en el estado: el registro de
	// START_INST, las instancias y los SGPR de usuario que escribe (indice de draw e instancia inicial, leidos de los
	// argumentos en memoria). False: no puede (el lector pierde el paso). Lo comprueba el empalme (registros iguales).
	// Y un draw directo: DRAW_INDEX_2, 0x3A sin instancias, DRAW_INDEX_OFFSET_2 y DRAW_INDEX_AUTO (sin
	// KYTY_GPU_INDIRECT_DRAWS) toman las instancias que dejo un DRAW_INDIRECT (NumInstances: m_num_instances y
	// m_num_instances_args cambian). Solo lo llama el lector (weaveTurn.cpp).
	[[nodiscard]] bool WeaveFollowDraw(const uint32_t* packet, uint32_t dwords);
	// ---- fin (2h)

	void            BufferInit();
	void            BufferFlush();
	void            BufferWait();
	// See CommandScheduler::CompleteReleaseMemWrite -- only safe for a RELEASE_MEM that already
	// wrote its guest-visible value synchronously and scheduled no interrupt callback.
	void            CompleteReleaseMemWrite();
	// See CommandScheduler::CompleteReleaseMemInterrupt -- for a RELEASE_MEM that DOES request a
	// guest interrupt/event; uses a smaller batch bound as a hedge against delaying it.
	void            CompleteReleaseMemInterrupt();
	// See CommandScheduler::CompleteDraw -- called after every DrawIndex/DrawAuto.
	void            CompleteDraw();
	HW::Context&    GetCtx() { return m_ctx; }
	HW::UserConfig& GetUcfg() { return m_ucfg; }
	HW::Shader&     GetShCtx() { return m_sh_ctx; }

	void SetIndexType(uint32_t index_type_and_size);
	void SetIndexBaseAddress(uint64_t index_base_addr);
	void SetIndexBufferSize(uint32_t index_buffer_size);
	void SetDrawIndirectArgsBaseAddress(uint64_t draw_indirect_args_base_addr);
	void SetDispatchIndirectArgsBaseAddress(uint64_t dispatch_indirect_args_base_addr);
	[[nodiscard]] uint64_t GetDrawIndirectArgsBaseAddress() const {
		return m_draw_indirect_args_base_addr;
	}
	[[nodiscard]] uint64_t GetDispatchIndirectArgsBaseAddress() const {
		return m_dispatch_indirect_args_base_addr;
	}
	void SetNumInstances(uint32_t num_instances);
	void DrawIndex(DrawIndexArgs args);
	void DrawIndexOffset(uint32_t index_offset, uint32_t index_count);
	void DrawIndexAuto(DrawAutoArgs args);
	// DRAW_INDIRECT(_MULTI) START_INST_LOC: the SH register the CP writes each draw's start
	// instance into (0: none). Set by the PM4 handler before the draw.
	void SetIndirectStartInstanceRegister(uint32_t reg) { m_start_instance_register = reg; }
	void DrawIndirect(uint32_t data_offset, uint32_t draw_initiator, bool indexed);
	void DrawIndirectMulti(uint32_t data_offset, uint32_t max_count_or_count,
	                       const volatile uint32_t* count_addr, uint32_t stride_in_bytes,
	                       uint32_t draw_initiator, bool indexed, uint32_t draw_index_register);
	void WriteAtEndOfPipe32(uint32_t cache_policy, uint32_t event_write_dest,
	                        uint32_t eop_event_type, uint32_t cache_action, uint32_t event_index,
	                        uint32_t event_write_source, void* dst_gpu_addr, uint32_t value,
	                        uint32_t interrupt_selector, uint32_t interrupt_context_id = 0);
	void WriteAtEndOfPipe64(uint32_t cache_policy, uint32_t event_write_dest,
	                        uint32_t eop_event_type, uint32_t cache_action, uint32_t event_index,
	                        uint32_t event_write_source, void* dst_gpu_addr, uint64_t value,
	                        uint32_t interrupt_selector, uint32_t interrupt_context_id = 0);
	void Flip();
	void Flip(void* dst_gpu_addr, uint32_t value);
	void FlipWithInterrupt(uint32_t eop_event_type, uint32_t cache_action, void* dst_gpu_addr,
	                       uint32_t value);
	void PrepareCpuFlip(uint64_t request_id);
	void SynchronizeGpu();
	void EmitGlobalBarrier(std::source_location site = std::source_location::current());
	// The guest's flush/release/suspend barriers: none with SyncToggle::NoGuestBarriers().
	void EmitGuestBarrier(std::source_location site = std::source_location::current());
	// KYTY_BARRIER_SKIP: a CS_PARTIAL_FLUSH the Vulkan layer may hold (barrierSkip.h).
	void EmitSkippableCsFlush(std::source_location site);
	// v307: a guest partial flush (CS/VS/PS_PARTIAL_FLUSH) as a barrier whose source is the
	// stage it waits for, when KYTY_PRECISE_FLUSHES=1 or the sync toggle's mode "precise" is on;
	// otherwise the global barrier.
	void EmitPartialFlushBarrier(uint32_t event_type,
	                             std::source_location site = std::source_location::current());
	void TriggerEopEventAtEndOfPipe(uint32_t interrupt_context_id);
	void DispatchDirect(uint32_t thread_group_x, uint32_t thread_group_y, uint32_t thread_group_z,
	                    uint32_t mode);
	void DispatchIndirect(uint64_t args_addr, uint32_t mode);
	void WaitFlipDone(uint32_t video_out_handle, uint32_t display_buffer_index);
	void ProcessPssr(const Pssr::Request& request);
	void TriggerEvent(uint32_t event_type, uint32_t event_index, uint64_t event_address = 0);

	void SetUserDataMarker(HW::UserSgprType type) { m_user_data_marker = type; }
	[[nodiscard]] HW::UserSgprType GetUserDataMarker() const { return m_user_data_marker; }

	void ResetDeCe();
	void SetCeComplete(bool complete) { m_ce_complete = complete; }
	void WaitCe();
	void WaitDeDiff(uint32_t diff);
	void WaitForRewind(bool valid);
	void IncrementDe();
	void IncrementCe();

	void WriteConstRam(uint32_t offset, const uint32_t* src, uint32_t dw_num);
	void DumpConstRam(uint32_t* dst, uint32_t offset, uint32_t dw_num);

	template <typename T>
	void WaitRegMem(uint32_t func, const T* addr, T ref, T mask, uint32_t poll, uint32_t wait_op);
	// A label as the command processor sees it: end-of-pipe writes count once recorded, even
	// before the CPU can see them (GuestGpu::LabelsAtCompletion).
	template <typename T>
	[[nodiscard]] T ReadLabel(const volatile T* addr) const;
	void WriteData(uint32_t* dst, const uint32_t* src, uint32_t dw_num, uint32_t write_control);
	void WriteReferenceClock(uint64_t dst_address, uint32_t num_bytes);
	void DmaData(uint8_t engine, uint8_t dst_sel, uint8_t dst_cache_policy,
	             uint64_t dst_address_or_offset, uint8_t src_sel, uint8_t src_cache_policy,
	             uint64_t src_address_or_offset_or_immediate, uint32_t num_bytes,
	             uint8_t wait_for_previous, uint8_t write_confirm, uint8_t block_engine);
	void SetPredication(uint32_t condition, uint32_t op, uint32_t wait_op,
	                    const volatile void* address, uint32_t count_in_dwords);
	[[nodiscard]] bool ShouldSkipPredicatedPackets() const { return m_predicate_skip; }

	Pm4ProcessResult Process(Pm4Execution& execution, std::span<const uint32_t> commands);
	void             ProcessIndirectBuffer(std::span<const uint32_t> commands, bool chain);

	void SetFlip(const FlipInfo& flip) { m_flip = flip; }

	[[nodiscard]] uint64_t GetSubmitId() const { return m_submit_id; }
	void                   SetSubmitId(uint64_t submit_id) { m_submit_id = submit_id; }
	[[nodiscard]] bool     IsAsyncComputeQueue() const { return m_interrupt_event_id >= 0x20; }
	[[nodiscard]] RenderContext& GetRenderContext() const { return m_renderer; }

private:
	// wolv-weave-b: los miembros de CommandProcessorState, en los dos sentidos (commandProcessorState.inc).
	template <typename To, typename From>
	static void CopyStateParts(To& to, const From& from);
	friend struct CommandProcessorStateCheck; // (tools/weave-b/sim-estado: comprueba que ningun miembro se queda fuera)
	template <typename T>
	void WriteAtEndOfPipe(uint32_t cache_policy, uint32_t event_write_dest, uint32_t eop_event_type,
	                      uint32_t cache_action, uint32_t event_index, uint32_t event_write_source,
	                      void* dst_gpu_addr, T value, uint32_t interrupt_selector,
	                      uint32_t interrupt_context_id);
	void ProcessPm4(Pm4Execution& execution);
	void SuspendPm4();
	// KYTY_SRT_DEFER: around a dispatch's RenderExecutor call. EndDispatchDefer suspends the
	// packet when its SRT refresh was deferred (PipelineCache::SrtDeferRead).
	// BeginDispatchDefer returns true when the packet is still waiting: it is suspended again and
	// the dispatch is not attempted.
	[[nodiscard]] bool BeginDispatchDefer();
	void               EndDispatchDefer();
	// G4 stage 1, the async-compute thread with KYTY_ASYNC_BATCH (graphicsRun.cpp): the renderer
	// mutex is held for a run of packets (a segment). Enter takes it if needed, binds this
	// processor and records the dispatches queued since; Leave records them and releases it.
	void               AsyncSegmentEnter();
	void               AsyncSegmentLeave();
	CommandScheduler&   GetScheduler() const { return m_renderer.GetCommandScheduler(); }
	CommandBuffer&      CurrentBuffer() { return GetScheduler().Current(); }

	RenderContext&   m_renderer;
	HW::Context      m_ctx;
	HW::Context      m_saved_ctx;
	bool             m_context_state_pushed = false;
	HW::UserConfig   m_ucfg;
	HW::Shader       m_sh_ctx;
	HW::UserSgprType m_user_data_marker                 = HW::UserSgprType::Unknown;
	uint32_t         m_index_type_and_size              = 0;
	uint32_t         m_index_buffer_size                = 0;
	uint64_t         m_index_base_addr                  = 0;
	uint64_t         m_draw_indirect_args_base_addr     = 0;
	uint64_t         m_dispatch_indirect_args_base_addr = 0;
	// Persistent draw state: indirect draws update it for subsequent draws.
	uint32_t m_num_instances = 1;
	// The DrawIndirectArgs whose instance count NUM_INSTANCES holds after a GPU-read indirect draw;
	// read on the CPU only if a later draw takes its instance count from there.
	uint64_t m_num_instances_args = 0;
	uint32_t m_start_instance_register = 0;
	void     WriteIndirectStartInstance(uint32_t start_instance);
	bool     PipeDraw(DrawPipe::Kind kind, const DrawIndexArgs* index_args,
	                  const DrawAutoArgs* auto_args);
	[[nodiscard]] uint32_t NumInstances();

	uint32_t m_de_count    = 0;
	uint32_t m_ce_count    = 0;
	bool     m_ce_complete = false;

	uint32_t m_const_ram[0x3000] = {0};

	FlipInfo  m_flip;
	const int m_interrupt_event_id;
	uint64_t  m_submit_id                   = 0;
	// Inside a replayed multi-draw packet (DrawIndirectMulti): a sub-draw drawn in full that left
	// a replay base is counted for the draw-flush interval at the packet's end.
	bool      m_multi_draw_defer            = false;
	uint32_t  m_multi_draw_deferred         = 0;
	uint64_t  m_synthetic_occlusion_counter = 0;
	bool      m_predicate_skip              = false;
	// (wolv-weave-b: un miembro nuevo de estado va tambien en KYTY_CP_STATE_MEMBERS, abajo; si no,
	// tools/weave-b/sim-estado falla con su nombre.)
};

// wolv-weave-b (KYTY_WEAVE): el estado del procesador tal como CopyStateFrom lo toma y SameState lo compara, una
// lista unica para la estructura, la copia y la comparacion. Clase: R = registros (SameState), D = estado de draw
// (SameDrawState y SameState), C = RAM de constantes (SameState), N = copiado y no comparado (como en el fork:
// m_ce_complete, m_flip, m_submit_id). Fuera del estado: m_renderer, m_interrupt_event_id (de la cola).
// Adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, GPL-2) a los miembros de Wolverine.
#define KYTY_CP_STATE_MEMBERS(X)                                                                   \
	X(R, HW::Context, m_ctx, {})                                                                   \
	X(R, HW::Context, m_saved_ctx, {})                                                             \
	X(D, bool, m_context_state_pushed, false)                                                      \
	X(R, HW::UserConfig, m_ucfg, {})                                                               \
	X(R, HW::Shader, m_sh_ctx, {})                                                                 \
	X(D, HW::UserSgprType, m_user_data_marker, HW::UserSgprType::Unknown)                          \
	X(D, uint32_t, m_index_type_and_size, 0)                                                       \
	X(D, uint32_t, m_index_buffer_size, 0)                                                         \
	X(D, uint64_t, m_index_base_addr, 0)                                                           \
	X(D, uint64_t, m_draw_indirect_args_base_addr, 0)                                              \
	X(D, uint64_t, m_dispatch_indirect_args_base_addr, 0)                                          \
	X(D, uint32_t, m_num_instances, 1)                                                             \
	X(D, uint64_t, m_num_instances_args, 0)                                                        \
	X(D, uint32_t, m_start_instance_register, 0)                                                   \
	X(D, uint32_t, m_de_count, 0)                                                                  \
	X(D, uint32_t, m_ce_count, 0)                                                                  \
	X(N, bool, m_ce_complete, false)                                                               \
	X(C, KYTY_CP_CONST_RAM, m_const_ram, {})                                                       \
	X(N, CommandProcessor::FlipInfo, m_flip, {})                                                   \
	X(N, uint64_t, m_submit_id, 0)                                                                 \
	X(D, bool, m_multi_draw_defer, false)                                                          \
	X(D, uint32_t, m_multi_draw_deferred, 0)                                                       \
	X(D, uint64_t, m_synthetic_occlusion_counter, 0)                                               \
	X(D, bool, m_predicate_skip, false)

// (La RAM de constantes del procesador es un arreglo C: en el estado, un std::array del mismo tamano.)
#define KYTY_CP_CONST_RAM std::array<uint32_t, 0x3000>

struct CommandProcessorState {
#define KYTY_CP_STATE_DECLARE(kind, type, name, init) type name = init;
	KYTY_CP_STATE_MEMBERS(KYTY_CP_STATE_DECLARE)
#undef KYTY_CP_STATE_DECLARE
};

} // namespace Libs::Graphics

#endif // GRAPHICS_GUEST_GPU_COMMAND_PROCESSOR_COMMAND_PROCESSOR_H
