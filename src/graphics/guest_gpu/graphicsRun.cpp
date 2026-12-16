#include "graphics/guest_gpu/mt/weaveKyty.h" // [MT-WEAVE]
#include "local/buffercache-mh.h" // (revision 3b-2: ReadSection del hilo de la foto) // [MT-FOTO]
#include "local/acb-diag.h" // (acb-diag, KYTY_ACB_DIAG: solo medida)
#include "local/velo.h" // (velo)
#include "local/rend-peq.h" // (rend-peq, KYTY_REND_PEQ / _AB)
#include "local/corte-acb.h" // (corte-acb, KYTY_CORTE_ACB)
#include "local/lote-temprano.h" // (lote-temprano, KYTY_LOTE_TEMPRANO / _AB: medida por fotograma)
#include "local/sync-pronto.h" // (sync-pronto, KYTY_SYNC_PRONTO)
#include "local/medir-cull.h" // (medir-cull, KYTY_MEDIR_CULL=1: solo mide)
#include "local/alimenta.h"   // (alimenta, KYTY_ALIMENTA=1: render parado)
#include "local/render-fases.h" // (render-fases, KYTY_RENDER_FASES)
#include "local/medir-lotes.h" // (medir-lotes, KYTY_MEDIR_LOTES)
#include "local/cull-nativo.h" // (paso 2, KYTY_CULL_NATIVO_AB: culls nativos escritos antes de la etiqueta)
#include "local/par-render.h" // (par-render, KYTY_PAR_RENDER)
#include "local/tej-lag.h" // (tej-sinmutex)
#include "local/retardo-ab.h" // (causa-juego)
#include "local/perfil-juego.h" // (perfil-juego2)
#include "local/techo-faltas.h" // (sync1, KYTY_TECHO)
#include "local/skip-shader.h"
#include "local/vgeo-nativo.h" // (w11, KYTY_NATIVO_VGEO)
#include "local/sh-rapido.h" // (sh-rapido, KYTY_SH_RAPIDO)
#include "local/censo-pm4.h" // (w18, KYTY_CENSO_PM4: [censo-pm4])
#include "local/envio1.h"
#include "local/envio2.h"
#include "local/envio3.h"
#include "local/sync-stats.h"
#include "local/copia1.h" // (copia1)
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/guest_gpu/scout.h"
#include "weave.h"
#include "weave-parcel.h"
// (traslado del weave, DevList1454/KytyPS5 weave-base, GPL-2) Sus ganchos en este archivo: con KYTY_WEAVE=0 (por defecto)
// ninguno hace nada (Weave::Enabled() falso, el scout parado). El codigo del weave va siempre compilado con la grabacion de Vulkan (cae al
// juntar las partes 2 y 4 del traslado: RenderExecutor::Weave* y la memoria).
#if defined(KYTY_LOCAL_VULKAN_RECORDING)
#define KYTY_WEAVE_HOOKS 1
#else
#define KYTY_WEAVE_HOOKS 0
#endif
#include "local/anti-lag.h"

#include "common/assert.h"
#include "common/guardedCopy.h"
#include "common/emulatorConfig.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "common/stringUtils.h"
#include "common/threads.h"
#include "graphics/guest_gpu/command_processor/commandProcessor.h"
#include "graphics/guest_gpu/command_processor/pm4Dispatch.h"
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/guest_gpu/pm4.h"
#include "graphics/guest_gpu/speculation.h"
#include "graphics/host_gpu/pageManager.h"
#include "graphics/host_gpu/bdaDirtyRegions.h"
#include "graphics/host_gpu/renderer/pipeline/shaderReadObserver.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/renderer/sync.h"
#include "graphics/presentation/videoOut.h"
#include "graphics/presentation/window.h"
#include "graphics/shader/shader.h"
#include "kernel/memory.h"
#include "libs/agc.h"
#include "libs/errno.h"

#include "live-trace.h"
#include "live-trace-gpu.h"
#include "live-census.h"
#include "otros2.h" // (otros2)
#include "gancho2.h" // (gancho2)
#include "port1.h" // (port1, KYTY_PORT1)
#include "port2.h" // (port2, KYTY_PORT2)
#include "f0-measure.h" // (f0, KYTY_F0)
#include "native/native-render.h" // (f5, KYTY_NATIVE_RENDER)
#include "native/rn/render-nativo.h" // (render-nativo fase 1, KYTY_RENDER_NATIVO: VERIFICAR)
#include "native/rn/rn-sombras.h" // (F2b, KYTY_RN_SOMBRAS)
#include "native/rn/rn-depth-gbuffer-verificar.h" // (render-nativo F3: estado de color/mezcla/MRT/viewport/depth-stencil)
#include "native/rn/rn-limpieza-pura.h" // (limpieza-pura: la transicion de su imagen)
#include "native/rn/rn-sombras-tex.h"   // (sombras-puras: la de sus texturas)
#include "native/rn/rn-escena-pura.h" // (escena-pura =2: el registro de sus listas)
#include "native/rn/rn-envio.h" // (rn-envio, KYTY_RN_ENVIO: listas nativas enviadas en el sitio de su tramo de DCB)
#include "native/verify-gpu.h" // (f5b, KYTY_NATIVE_PASSES ..:2)
#include "native/g1-probe.h" // (g1, KYTY_G1_PROBE / KYTY_G1_STATE)
#include "local/pathtrace.h" // (pt1, BB_PATHTRACING)
#include "render5.h"
#include "draw-state-observer.h"
#include "frame-capture.h"
#include "hud-anchor.h"
#include "live-control.h"
#include "live-switch.h" // (flipserve)
#include "trusted-depth.h" // (trust1)
#include "ds-linear-copy-hook.h"
#include "local/ds-nativo-pase.h" // (F5 pase 1, KYTY_NATIVO_PASE_SSRCLEAR)
#include "local/ds-nativo-sombras.h"
#include "local/ds-sombras-ab.h" // (T43: tiempo de los cubos del sol) // (F5 pase 2, KYTY_NATIVO_PASE_SOMBRAS=2: volcado del VS de sombras)
#include "local/ds-censo-dcb.h" // (w7, KYTY_CENSO_DCB: [censo-dcb])
#include "local/gpu-tiempo.h" // (gpu-tiempo)
#include "local/cull-prio.h" // (cull-prio, KYTY_CULL_PRIO)
#include "local/cull-prio-seg.h" // (cull-prio-seg, KYTY_CULL_PRIO_SEG en vivo)
#include "local/compute-puro-ab.h" // (compute-puro A/B, KYTY_COMPUTE_PURO_AB)
#include "local/cola1.h" // (cola1, KYTY_COLA1: que tiene delante el cull)
#include "local/perfil.h"       // (KYTY_PERFIL)
#include "local/ds-censo-escena.h" // (F5 pase 3, KYTY_NATIVO_PASE_ESCENA=2: censo por pase)
#include "local/censo-nativo.h" // (censo-nativo, KYTY_CENSO_NATIVO=1: [censo-vgeo] y [censo-sombras-xpr], solo mide)
#include "local/sombras-cascadas.h" // (sombras-lejanas, KYTY_SOMBRAS_CASCADAS=1: draws y ms por cascada del sol)
#include "native/rn/rn-sombras-puras.h" // (12-12 sesgo-9c5f)
#include "local/censo-sombras-xpr.h" // (12-12 censo-xpr, KYTY_SOMBRAS_XPR_CENSO=1)
#include "local/piel-sombras.h"     // (12-12 censo-xpr: PielSombras::Soltar)
#include "native/piel-pura-hecho.h"  // (12-12 censo-xpr: PielPuraResolverCacheBda)
#include "local/sombras-xpr-medir.h" // (sombras-xpr-args, KYTY_SOMBRAS_XPR_MEDIR=1: args de los XPR de las cascadas)
#include "graphics/host_gpu/renderer/cache/streamBuffer.h" // (sombras-xpr-args: Buffer::Handle)
#include "render1.h" // (render1 F0+F1)
#include "local/normal-why.h" // (vg1)
#include "local/decal-tabla.h" // (decal-tabla)
#include "local/techo-escena.h" // (techo-escena, KYTY_TECHO_ESCENA: solo prueba)
#include "local/corte.h" // (corte, KYTY_CORTE=1: solo medida)
#include "local/tej.h" // (tej, KYTY_TEJ F1 sombra: solo mide)
#include "local/postnativo.h" // (postnativo, KYTY_POSTNATIVO: contador del tramo del postproceso)
#include "local/regs-rapido.h" // (regs-rapido, KYTY_REGS_RAPIDO)
#include "local/otros-rapido.h" // (otros-rapido, KYTY_OTROS_RAPIDO)
#include "local/recorrido-rapido.h" // (recorrido-rapido, KYTY_RECORRIDO_RAPIDO)
#include "local/indirect-tabla.h" // (indirect-tabla)
#include "local/medir-fases.h" // (otro-motivo)
#include "local/par2.h" // (par2, KYTY_PAR2: carril por hilo + envio en orden, fase 1)
#include "f5p1-techo.h" // (f5p1 techo, KYTY_F5P1_TECHO)
#include "graphics/host_gpu/renderer/demonsSouls.h"
#include "blackbox-run.h"
#include "local/etiq-lote.h" // (etiq-lote, KYTY_ETIQ_LOTE)
#include "local/unificada-etiq.h" // (E1, KYTY_UNIFICADA_ETIQ)
#include "local/mascara-cull.h" // (mascara-cull, KYTY_MASCARA_CULL)
#include "local/unificada-bits.h" // (E2, KYTY_UNIFICADA_BITS)
#include "performance-switches.h"
#include "speculation-state.h"
#include "xpr-capture.h"
#include "par-queues.h" // (par1, KYTY_PAR_QUEUES)
#include "local-platform.h"
#include "parpadeo.h" // (parpadeo2)
#include "parpadeo7.h" // (parpadeo7)
#include "local/juego3.h" // (juego3, KYTY_JUEGO3)
#include "p7-compat.h" // (p7, KYTY_P7)
#include "local/serie1.h" // (serie1: KYTY_SERIE1)
#include "local/cull-bits.h" // (cull-envio: KYTY_CULL_ENVIO)
#include "local/cull-flush.h" // (cull-flush: KYTY_CULL_FLUSH)
#include "local/parpadeo8.h" // (parpadeo8, w21: el tick del ultimo cull para 0xa1f290)
#include "local/cull-anterior.h" // (cull-anterior: tick del cull y A/B por fotograma)
#include "local/frame-nativo2.h" // (FRAME-NATIVO2 v13: g_guest_consumed)
#include "local/censo-coh.h"     // (censo-coh: fotogramas traducidos)
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-recording.h"
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <atomic>
#include <bit>
#include <x86intrin.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <unordered_map>
#include "local/render-mt.h" // (render-mt: paso 1 del reparto del hilo de render)
#include "local/pm4-ops.h" // (pm4-ops: [pm4-ops])
#include "local/redundancia.h" // (redundancia, KYTY_REDUNDANCIA: censo)
#include "local/prep-mt.h" // (prep-mt, KYTY_PREP_MT)
#include "local/par-acb-ya.h" // (par-acb-ya, KYTY_PAR_ACB_YA en KYTY_CONVAR_AB)
#include "local/gpu-pm4.h" // (gpu-pm4, KYTY_GPU_PM4: etiquetas escritas por la GPU)
#include "local/repite-medida.h" // (repite-medida, KYTY_REPITE_MEDIDA=1)
#include "local/modo4-mezcla.h" // (modo4-mezcla, KYTY_MODO4_MEZCLA)
#include "graphics/guest_gpu/mt/copiaKyty.h" // (int-cachet) [MT-EJECUTA]
#include "graphics/guest_gpu/mt/cortesDetalle.h" // (int-cachet) [MT-EJECUTA]
#include "graphics/guest_gpu/mt/enganche.h" // (mt paso 3, KYTY_MT)
#include "graphics/guest_gpu/mt/fotoEstado.h" // [MT-FOTO]
#include "graphics/guest_gpu/mt/extractorKyty.h" // [MT-FOTO]
#include "graphics/guest_gpu/mt/entradaPm4.h" // [MT-FOTO]
#include "graphics/guest_gpu/mt/grabacionKyty.h" // [MT-FOTO]
#include "graphics/guest_gpu/mt/ejecuta.h" // (mt 3c-b, KYTY_MT_EJECUTA) [MT-EJECUTA]
#include "graphics/guest_gpu/mt/flips.h" // (hito 1: epoca de flips de los datos por draw) [MT-EJECUTA]
#include "graphics/guest_gpu/mt/reparto.h" // (hitos 3 y 4: varios hilos T, tramos a tiempo, copia de la DCB) [MT-EJECUTA]
#include "graphics/guest_gpu/mt/ejecutaSeg.h" // (hito 6: EjecutaSegmento) [MT-EJECUTA]
#include "graphics/guest_gpu/mt/purgaDinamico.h" // (int-tramos 3: coste de la purga en [mt-serie]) [MT-EJECUTA]
#include "graphics/guest_gpu/mt/prevalidaKyty.h" // (hito 6: prevalidacion PROHIBIDO GRABAR) [MT-EJECUTA]
#include "graphics/guest_gpu/mt/salto.h" // (int-weave2-a: salto de partes empalmadas, adaptado de DevList1454/KytyPS5 weave-base, GPL-2) [MT-EJECUTA]
#include "local/frame-gen.h" // (int-weave2-a: FrameGen::Capturing, el salto no pasa por AfterDraw) [MT-EJECUTA]
#include <string>
#include <vector>

namespace Libs::Graphics {

extern "C" {
// 0: synchronous frame boundary. 1: the guest may prepare the following frame
// while the renderer consumes the previous one; guest reads of GPU-written
// memory are then served by asynchronous readbacks (BufferCache).
[[gnu::used]] volatile std::atomic_uint32_t kyty_local_frame_pipeline_mode {0};
// 1: a full barrier with no recorded work since the previous one is skipped.
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_global_barrier_dedupe {0};
}

static thread_local CommandProcessor* g_current_processor = nullptr;
static thread_local Pm4Execution*     g_current_execution = nullptr;
static thread_local bool              g_gpu_mutex_owned   = false;
static thread_local bool              g_gpu_thread        = false;
static thread_local GuestGpu*         g_gpu_state         = nullptr;

struct DrawIndirectArgs {
	uint32_t vertex_count_per_instance;
	uint32_t instance_count;
	uint32_t start_vertex_location;
	uint32_t start_instance_location;
};

struct DrawIndexedIndirectArgs {
	uint32_t index_count_per_instance;
	uint32_t instance_count;
	uint32_t start_index_location;
	uint32_t base_vertex_location;
	uint32_t start_instance_location;
};

class GpuMutexLock final {
public:
	explicit GpuMutexLock(Common::Mutex& mutex): m_mutex(mutex) {
		if (g_gpu_mutex_owned) {
			EXIT("recursive GPU mutex acquisition\n");
		}
		g_gpu_mutex_owned = true;
		m_mutex.Lock();
	}
	~GpuMutexLock() {
		if (!g_gpu_mutex_owned) {
			EXIT("invalid GPU mutex release\n");
		}
		m_mutex.Unlock();
		g_gpu_mutex_owned = false;
	}

private:
	Common::Mutex& m_mutex;
};

// The configuration's, once the GPU exists (the command processor asks at every packet).
static bool g_graphics_run_debug_dump = false;

static bool GraphicsRunDebugDumpEnabled() {
	return g_graphics_run_debug_dump;
}

GuestGpu::GuestGpu(RenderContext& renderer): m_renderer(renderer) {
	EXIT_NOT_IMPLEMENTED(!Common::Thread::IsMainThread());
	g_graphics_run_debug_dump =
	    Config::GraphicsDebugDumpEnabled() && Config::GetPrintfDirection() != Config::OutputDirection::Silent;
	GraphicsInitJmpTables();
	m_gfx_cp = std::make_unique<CommandProcessor>(renderer, 0);
	m_thread = std::jthread(ThreadRun, this);
}

GuestGpu::~GuestGpu() {
	Shutdown();
}

void GuestGpu::Shutdown() {
	std::lock_guard shutdown_lock(m_shutdown_mutex);
	if (m_shutdown_complete) {
		return;
	}
	// (parpadeo7) Its helper first: it posts to this queue, and copies what it holds while the GPU thread still runs.
	if (Parpadeo7::On() || Juego3::On()) m_renderer.GetBufferCache().StopPrefetchHelper(); // (juego3: its prefetch too)
	{
		Common::LockGuard lock(m_queue_mutex);
		m_accepting = false;
		m_stopping  = true;
		m_work_available.SignalAll();
	}
	if (m_thread.joinable()) {
		m_thread.join();
	}
	m_shutdown_complete = true;
}

bool GuestGpu::IsStopping() {
	Common::LockGuard lock(m_queue_mutex);
	return m_stopping;
}

void GuestGpu::SendCommand(Common::UniqueFunction<void>&& command) {
	EXIT_IF(!command);
	if (IsGpuThread()) {
		command();
		return;
	}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	// A caller may hand its current command buffer to the GPU thread (for example,
	// fault-driven readback). The receiver can drain only its own recording stream.
	// Finish recording the caller's commands before publishing that handoff.
	LocalVulkanRecording::Drain();
#endif
	{
		Common::LockGuard lock(m_queue_mutex);
		EXIT_IF(!m_accepting);
		m_commands.push_back(std::move(command));
		// (flipserve: sequentially consistent, against the flip wait's flag - FlipQueue::Wait / InterruptWait; on x86 the
		// same lock xadd as release)
		m_pending_commands.fetch_add(1, std::memory_order_seq_cst);
		// (par1: two threads wait on it; the GPU thread runs the guest commands)
		if (ParQueues::On()) m_work_available.SignalAll();
		else m_work_available.Signal();
	}
	// (flipserve) The GPU thread may be waiting for a flip, where it runs the commands queued (CommandProcessor::WaitFlipDone).
	if (auto* video_out = m_renderer.VideoOutIfAny(); video_out != nullptr) video_out->InterruptFlipWait();
}

// (parpadeo7) No Drain of the caller's recording (it hands none over) and no run in place on the GPU thread: the
// command may record and flush, which the packet being translated must not see.
bool GuestGpu::PostCommand(Common::UniqueFunction<void>&& command) {
	if (!command) return false;
	{
		Common::LockGuard lock(m_queue_mutex);
		if (!m_accepting) return false;
		m_commands.push_back(std::move(command));
		m_pending_commands.fetch_add(1, std::memory_order_seq_cst); // (flipserve: as SendCommand)
		if (ParQueues::On()) m_work_available.SignalAll();
		else m_work_available.Signal();
	}
	if (auto* video_out = m_renderer.VideoOutIfAny(); video_out != nullptr) video_out->InterruptFlipWait(); // (flipserve)
	return true;
}

// Packets that only change state or record draws and dispatches.
static constexpr auto KeepsDeferredProtectionBits = [] {
	std::array<uint64_t, 4> bits {};
	for (const uint32_t opcode:
	     {Pm4::IT_DISPATCH_DIRECT, Pm4::IT_DISPATCH_INDIRECT, Pm4::IT_DRAW_INDIRECT, Pm4::IT_DRAW_INDEX_INDIRECT,
	      Pm4::IT_DRAW_INDEX_2, Pm4::IT_DRAW_INDIRECT_MULTI, Pm4::IT_DRAW_INDEX_AUTO, Pm4::IT_DRAW_INDEX_OFFSET_2,
	      Pm4::IT_DRAW_INDEX_INDIRECT_MULTI, Pm4::IT_INDEX_BASE, Pm4::IT_INDEX_TYPE, Pm4::IT_INDEX_BUFFER_SIZE,
	      Pm4::IT_NUM_INSTANCES, Pm4::IT_SET_BASE, Pm4::IT_SET_SH_REG, Pm4::IT_SET_CONTEXT_REG, Pm4::IT_SET_UCONFIG_REG,
	      Pm4::IT_SET_UCONFIG_REG_INDEX, Pm4::IT_SET_SH_REG_INDIRECT, Pm4::IT_SET_CONTEXT_REG_INDIRECT,
	      Pm4::IT_SET_UCONFIG_REG_INDIRECT})
		bits[opcode / 64u] |= uint64_t {1} << (opcode % 64u);
	return bits;
}();
// (A bit per opcode: the switch it replaces cost 0.3% of the GPU thread, once per packet.)
static bool KeepsDeferredProtection(uint32_t opcode) {
	return ((KeepsDeferredProtectionBits[(opcode >> 6u) & 3u] >> (opcode & 63u)) & 1u) != 0;
}

// (render3, KYTY_RENDER_STATS) A packet's class for the [render] line's "pm4" part (LiveCensus::Pm4Clock).
static uint32_t Pm4ClassOfSwitch(uint32_t opcode) {
	switch (opcode) {
		case Pm4::IT_DRAW_INDIRECT:
		case Pm4::IT_DRAW_INDEX_INDIRECT:
		case Pm4::IT_DRAW_INDIRECT_MULTI:
		case Pm4::IT_DRAW_INDEX_INDIRECT_MULTI:
		case Pm4::IT_DRAW_INDEX_2:
		case Pm4::IT_DRAW_INDEX_AUTO:
		case Pm4::IT_DRAW_INDEX_OFFSET_2: return LiveCensus::Pm4Draw;
		case Pm4::IT_DISPATCH_DIRECT:
		case Pm4::IT_DISPATCH_INDIRECT: return LiveCensus::Pm4Dispatch;
		case Pm4::IT_SET_SH_REG:
		case Pm4::IT_SET_SH_REG_INDIRECT: return LiveCensus::Pm4ShReg;
		case Pm4::IT_SET_CONTEXT_REG:
		case Pm4::IT_SET_CONTEXT_REG_INDIRECT: return LiveCensus::Pm4ContextReg;
		case Pm4::IT_SET_UCONFIG_REG:
		case Pm4::IT_SET_UCONFIG_REG_INDEX:
		case Pm4::IT_SET_UCONFIG_REG_INDIRECT: return LiveCensus::Pm4UconfigReg;
		case Pm4::IT_NOP: return LiveCensus::Pm4Nop;
		case Pm4::IT_INDIRECT_BUFFER:
		case Pm4::IT_INDIRECT_BUFFER_CNST: return LiveCensus::Pm4IndirectBuffer;
		default: return LiveCensus::Pm4Other;
	}
}
// (rend-peq 1) La misma clasificacion como tabla de 256 bytes (opcode = 8 bits): una carga en vez de un switch fuera de
// linea llamado hasta 3 veces por paquete. Comprobada contra el switch al arrancar (RendPeq::g_verify_ok).
static const std::array<uint8_t, 256> Pm4ClassTable = [] {
	std::array<uint8_t, 256> t {};
	for (uint32_t op = 0; op < 256; ++op) t[op] = static_cast<uint8_t>(Pm4ClassOfSwitch(op));
	return t;
}();
static const bool Pm4ClassTableVerified = [] {
	uint32_t diff = 0;
	for (uint32_t op = 0; op < 256; ++op) diff += Pm4ClassTable[op] != Pm4ClassOfSwitch(op) ? 1u : 0u;
	RendPeq::g_verify_ok.store(diff == 0, std::memory_order_relaxed);
	if (RendPeq::EnvOn() || RendPeq::AbPedido()) {
		std::printf("[rend-peq] KYTY_REND_PEQ%s: VERIFY tabla Pm4ClassOf: %u diferencias de 256 (debe ser 0)%s\n",
		            RendPeq::AbPedido() ? " (A/B)" : "", diff, diff == 0 ? "" : " -> recorte apagado");
		std::fflush(stdout);
	}
	return diff == 0;
}();
static inline uint32_t Pm4ClassOf(uint32_t opcode) {
	if (RendPeq::On()) [[likely]] return Pm4ClassTable[opcode & 0xffu];
	return Pm4ClassOfSwitch(opcode);
}

// (render5) KYTY_REG_LANE (render5.h): the packets the register lane takes - register writes and index / instance /
// indirect base state. Their handlers only set the command processor's registers and fields (never a memory access, a
// wait, a suspension or another buffer), and each keeps the deferred protections pending (KeepsDeferredProtection).
static constexpr auto RegLaneBits = [] {
	std::array<uint64_t, 4> bits {};
	for (const uint32_t opcode: {Pm4::IT_SET_SH_REG, Pm4::IT_SET_CONTEXT_REG, Pm4::IT_SET_UCONFIG_REG,
	                             Pm4::IT_SET_UCONFIG_REG_INDEX, Pm4::IT_INDEX_BASE, Pm4::IT_INDEX_BUFFER_SIZE,
	                             Pm4::IT_INDEX_TYPE, Pm4::IT_NUM_INSTANCES, Pm4::IT_SET_BASE})
		bits[opcode / 64u] |= uint64_t {1} << (opcode % 64u);
	return bits;
}();
static bool RegLaneOpcode(uint32_t opcode) {
	return ((RegLaneBits[(opcode >> 6u) & 3u] >> (opcode & 63u)) & 1u) != 0;
}
// A packet the lane takes at dword `at` of `total`: a whole type-3 lane packet without the predicate bit (a predicated
// one goes back to the walk, which decides whether it is skipped).
static bool RegLanePacket(const uint32_t* commands, uint32_t at, uint32_t total) {
	if (at >= total || total - at < 2) return false;
	const uint32_t header = commands[at];
	return (header >> 30u) == 3u && (header & 1u) == 0 && RegLaneOpcode((header >> 8u) & 0xffu) &&
	       KYTY_PM4_LEN(header) <= total - at;
}
// (regs-rapido, KYTY_REGS_RAPIDO; local/regs-rapido.h) A whole 5-dword SET_*_REG_INDIRECT block packet without the
// predicate bit at dword `at` of `total` (Agc's per-draw register blocks, FUN_01d182f0 / FUN_01d185d0).
static bool RegsIndirectPacket(const uint32_t* commands, uint32_t at, uint32_t total) {
	if (at >= total || total - at < 5) return false;
	const uint32_t header = commands[at];
	const uint32_t op     = (header >> 8u) & 0xffu;
	return (header >> 30u) == 3u && (header & 1u) == 0 && KYTY_PM4_LEN(header) == 5u &&
	       (op == Pm4::IT_SET_CONTEXT_REG_INDIRECT || op == Pm4::IT_SET_SH_REG_INDIRECT ||
	        op == Pm4::IT_SET_UCONFIG_REG_INDIRECT);
}
// Packets a lane run takes at most before the walk's per-packet work runs again (the guest commands and the copy
// feedback between packets wait at most this long: ~64 register packets, a few microseconds).
constexpr uint32_t RegLaneMaxPackets = 64;

// (sh-rapido, KYTY_SH_RAPIDO; local/sh-rapido.h) A SET_SH_REG of user data in the lane: the stage whose user data
// register `off` begins (0 GS, 1 PS, 2 HS, 3 CS) when g_hw_sh_func[off] is that stage's HwShSetXxUserSgpr and the `n`
// values fit in it (exactly what CpOpSetShaderReg would call and UserSgprWriteNum would accept); else -1 (normal path).
static int ShRapidoStage(uint32_t off, uint32_t n) {
	if (off >= Pm4::SH_NUM || n == 0) return -1;
	const auto f = g_hw_sh_func[off];
	uint32_t   base = 0, cap = 32;
	int        stage = -1;
	if (f == HwShSetGsUserSgpr) { stage = 0; base = Pm4::SPI_SHADER_USER_DATA_GS_0; }
	else if (f == HwShSetPsUserSgpr) { stage = 1; base = Pm4::SPI_SHADER_USER_DATA_PS_0; }
	else if (f == HwShSetHsUserSgpr) { stage = 2; base = Pm4::SPI_SHADER_USER_DATA_HS_0; }
	else if (f == HwShSetCsUserSgpr) { stage = 3; base = Pm4::COMPUTE_USER_DATA_0; cap = 16; }
	if (stage < 0 || off < base) return -1;
	const uint32_t slot = off - base;
	if (slot >= cap || n > cap - slot) return -1;
	return stage;
}
// The same stores as HwShSetXxUserSgpr: values with the current marker as their type, then the marker back to Unknown.
static void ShRapidoApply(CommandProcessor& cp, int stage, uint32_t off, const uint32_t* values, uint32_t n) {
	auto&      sh     = cp.GetShCtx();
	const auto marker = cp.GetUserDataMarker();
	switch (stage) {
		case 0: for (uint32_t i = 0, s = off - Pm4::SPI_SHADER_USER_DATA_GS_0; i < n; ++i) sh.SetGsUserSgpr(s + i, values[i], marker); break;
		case 1: for (uint32_t i = 0, s = off - Pm4::SPI_SHADER_USER_DATA_PS_0; i < n; ++i) sh.SetPsUserSgpr(s + i, values[i], marker); break;
		case 2: for (uint32_t i = 0, s = off - Pm4::SPI_SHADER_USER_DATA_HS_0; i < n; ++i) sh.SetHsUserSgpr(s + i, values[i], marker); break;
		default: for (uint32_t i = 0, s = off - Pm4::COMPUTE_USER_DATA_0; i < n; ++i) sh.SetCsUserSgpr(s + i, values[i], marker); break;
	}
	cp.SetUserDataMarker(HW::UserSgprType::Unknown);
}

static bool DrawsOrDispatches(uint32_t opcode) {
	return opcode == Pm4::IT_DRAW_INDEX_INDIRECT || opcode == Pm4::IT_DRAW_INDEX_OFFSET_2 ||
	       opcode == Pm4::IT_DRAW_INDEX_2 || opcode == Pm4::IT_DRAW_INDEX_AUTO ||
	       opcode == Pm4::IT_DRAW_INDEX_INDIRECT_MULTI || opcode == Pm4::IT_DISPATCH_DIRECT ||
	       opcode == Pm4::IT_DISPATCH_INDIRECT;
}
// The next draw's (or dispatch's) state, asked for while this one is made: it is read ~1 us from now and is cold (the
// game's job threads wrote it). Past this draw (and the draws right after it), up to the next one: the tables of the
// indirect register packets (the draw state observer and the register handlers read them first), and the first lines
// of what each 64-bit word of the SET_SH_REG packets (user data) would point at in the guest's range (the tables a
// draw's SRT evaluation reads first; a prefetch of an address nothing maps does nothing). Census at 1-1 standing, same
// process, 2 rounds: a table draw's evaluation 0.31 -> 0.28 us, the whole table draw 1.42 -> 1.37 us, the frame's PM4
// runs -0.24 ms.
static void PrefetchNextDraw(const uint32_t* packet, uint32_t remaining_dw) {
	bool     state = false;
	uint32_t at    = 0;
	for (uint32_t n = 0; n < 64 && at < remaining_dw; ++n) {
		const uint32_t header = packet[at];
		if (header == 0x80000000u) {
			++at;
			continue;
		}
		if ((header >> 30u) != 3u) return;
		const uint32_t len = KYTY_PM4_LEN(header);
		if (len > remaining_dw - at) return;
		const uint32_t  op = (header >> 8u) & 0xffu;
		const uint32_t* p  = packet + at;
		at += len;
		if (DrawsOrDispatches(op)) {
			if (state) return;
			continue;
		}
		state = true;
		if (op == Pm4::IT_SET_SH_REG_INDIRECT || op == Pm4::IT_SET_CONTEXT_REG_INDIRECT ||
		    op == Pm4::IT_SET_UCONFIG_REG_INDIRECT) {
			if (len < 5) continue;
			const auto*    block = reinterpret_cast<const char*>((uint64_t {p[1]} & 0xfffffffcu) | (uint64_t {p[2]} << 32u));
			const uint32_t bytes = std::min<uint32_t>((p[4] & 0x3fffu) * 8u, 512u);
			for (uint32_t offset = 0; offset < bytes; offset += 64) __builtin_prefetch(block + offset);
		} else if (op == Pm4::IT_SET_SH_REG) {
			for (uint32_t i = 2; i + 1 < len; ++i) {
				if (p[i + 1] - 1u >= 0x20u) continue; // (a guest address: 4 GiB to 128 GiB)
				const auto* table = reinterpret_cast<const char*>(uint64_t {p[i]} | (uint64_t {p[i + 1]} << 32u));
				__builtin_prefetch(table);
				__builtin_prefetch(table + 64);
			}
		}
	}
}

// (sync-pronto) Ordenes ejecutadas por este hilo en ProcessCommands (ServeWhileWaiting las cuenta).
static thread_local uint64_t t_served_commands = 0;

void GuestGpu::ProcessCommands() {
	EXIT_IF(!IsGpuThread());
	// (par1fix, KYTY_PAR_QUEUES=1) The guest commands are the GPU thread's only: the ACB thread runs none (its walk's
	// call returns here). Before, both threads ran them between packets: the ACB thread saw the pending count of a command
	// the GPU thread's loop (ThreadRun) then took, and found the queue empty under the mutex - the EXIT_IF below
	// (20261116-074057, loading). One consumer again, as with one thread.
	if (ParQueues::t_side == 1) return;
	Juego3::NoteGpuThread(); // (juego3: its CPU per window)
	while (m_pending_commands.load(std::memory_order_acquire) != 0) {
		Common::UniqueFunction<void> command;
		{
			Common::LockGuard lock(m_queue_mutex);
			// (The count is read outside the mutex: with one consumer it cannot be ahead of the queue, but stay safe.)
			if (ParQueues::On() && m_commands.empty()) break;
			EXIT_IF(m_commands.empty());
			command = std::move(m_commands.front());
			m_commands.pop_front();
			EXIT_IF(m_pending_commands.fetch_sub(1, std::memory_order_acq_rel) == 0);
		}
		// Fault, readback and mapping callbacks cannot overtake a queued draw.
		PageManager::SetLoteSite(1);
		PageManager::FlushDeferredProtection();
		LiveCounters::Add(LiveCounters::GuestCommands);
		LiveTrace::Event(LiveTrace::GuestCommand, 1, 0);
		command();
		LiveTrace::Event(LiveTrace::GuestCommand, 0, 0);
		++t_served_commands; // (sync-pronto: las que atiende una espera)
	}
}

// (flipserve) Set while ServePendingCommands runs: a command that would reach a flip wait does not serve again inside.
static thread_local bool t_flip_serving = false;

// (Sequentially consistent: a flip wait stores its flag and then asks this, SendCommand adds to the count and then reads
// the flag (FlipQueue::Wait / InterruptWait); one of the two sees the other. An x86 load either way.)
bool GuestGpu::CommandsPending() noexcept {
	return g_gpu_thread && !t_flip_serving && ParQueues::t_side != 1 && g_gpu_state != nullptr &&
	       g_gpu_state->m_pending_commands.load(std::memory_order_seq_cst) != 0;
}

void GuestGpu::ServePendingCommands() {
	if (g_gpu_state == nullptr || t_flip_serving) return;
	t_flip_serving = true;
	g_gpu_state->ProcessCommands();
	t_flip_serving = false;
	// [flip-serve] once at the first, then every 30 s: the flip waits that ran queued commands.
	static std::atomic<uint64_t> served {0};
	static std::atomic<int64_t>  last_ns {0};
	const uint64_t n   = served.fetch_add(1, std::memory_order_relaxed) + 1;
	const int64_t  now = std::chrono::steady_clock::now().time_since_epoch().count();
	if (n == 1) {
		last_ns.store(now, std::memory_order_relaxed);
		std::printf("[flip-serve] on: the GPU thread runs the queued map/unmap/readback commands while it waits for a flip "
		            "(KYTY_SERVE_IN_FLIP_WAITS=0 turns it off)\n");
		std::fflush(stdout);
	} else if (now - last_ns.load(std::memory_order_relaxed) >= 30'000'000'000LL) {
		last_ns.store(now, std::memory_order_relaxed);
		std::printf("[flip-serve] 30 s: %llu flip waits ran queued commands so far\n", static_cast<unsigned long long>(n));
		std::fflush(stdout);
	}
}

// (sync-pronto, KYTY_SYNC_PRONTO) El hilo de render, parado en un punto equivalente a entre paquetes (local/sync-pronto.h:
// un dispatch cuyo pipeline de compute compila, nada del dispatch grabado ni resuelto), ejecuta las ordenes sincronas
// pendientes de los hilos del juego. Cuantas ejecuto (0: ninguna pendiente, no es el hilo de la GPU, o ya dentro).
uint64_t GuestGpu::ServeWhileWaiting() {
	if (!CommandsPending()) return 0; // (no es el hilo de la GPU, el ACB, dentro de una orden o del flip, o nada pendiente)
	const uint64_t before = t_served_commands;
	t_flip_serving        = true;
	g_gpu_state->ProcessCommands();
	t_flip_serving = false;
	return t_served_commands - before;
}

void GuestGpu::SendCommandSync(Common::UniqueFunction<void>&& command) {
	EXIT_IF(!command);
	if (IsGpuThread()) {
		command();
		return;
	}
	// (sync-pronto: la espera del hilo del juego, encolar -> hecha; solo medida, tambien con KYTY_SYNC_PRONTO=0)
	// (pico-causa5, KYTY_ESPERAS) y la misma espera a las fases de lectura del hilo: turno con el render traduciendo o en
	// una espera suya (lo que hacia al encolarla).
	struct SyncProntoMedida {
		int64_t  t0     = SyncPronto::NowNs();
		uint32_t estado = F0Measure::WaitsOn() ? F0Measure::TurnoEstado() : 0;
		~SyncProntoMedida() {
			const int64_t ns = SyncPronto::NowNs() - t0;
			SyncPronto::NoteSync(ns);
			if (F0Measure::WaitsOn()) F0Measure::NotaTurno(ns, estado);
		}
	} sync_pronto_medida;
	Juego3::Scope juego3_wait(Juego3::TagSendSync); // (juego3: the game thread waiting for the GPU thread's turn)
	const Cadena::Espera cadena_sync(Cadena::KSync, __builtin_return_address(0)); // (paso-largo)
	// The caller spins a while (~20 us, about the time a guest readback command waits for its turn and runs) before it
	// sleeps: waking a sleeping caller cost the GPU thread a system call each, ~200 a frame at 1-1 (same process: GPU
	// thread 16.66 -> 16.38 ms a frame). 0 waiting, 1 done, 2 the caller sleeps.
	constexpr uint32_t    Spins = 500;
	std::atomic<uint32_t> state {0};
	// (sync1, KYTY_TECHO: measurement only) the caller's wait for its turn vs the command's own run, game threads.
	const uint64_t sync_t0 = Techo::On() ? __rdtsc() : 0;
	SendCommand([operation = std::move(command), &state, sync_t0]() mutable {
		const uint64_t run0 = sync_t0 != 0 ? __rdtsc() : 0;
		operation();
		if (sync_t0 != 0) {
			const uint64_t run1 = __rdtsc();
			TechoFaltas::g_sync_turn.fetch_add(run0 - sync_t0, std::memory_order_relaxed);
			TechoFaltas::g_sync_run.fetch_add(run1 - run0, std::memory_order_relaxed);
			TechoFaltas::g_sync_n.fetch_add(1, std::memory_order_relaxed);
		}
		if (state.exchange(1, std::memory_order_acq_rel) == 2) {
			if (RenderMt::On()) { // (render-mt) the wake-ups still paid by the GPU thread, and their cost
				const int64_t t0 = RenderMt::NowNs();
				state.notify_one();
				RenderMt::Add(RenderMt::g_t.wake_sync);
				RenderMt::Add(RenderMt::g_t.wake_sync_ns, static_cast<uint64_t>(RenderMt::NowNs() - t0));
			} else state.notify_one();
		}
	});
	if (RenderMt::On()) {
		// (render-mt) spin by TIME (KYTY_RENDER_MT_SYNC_US, 150 us) instead of 500 pauses (~5..20 us by CPU): each
		// caller that sleeps costs the GPU thread a wake-up system call (profile 20261210-100025: ~1.8 % of its samples).
		RenderMt::Add(RenderMt::g_t.sync_total);
		if (RenderMt::SpinFor(RenderMt::SyncUs(), [&] { return state.load(std::memory_order_acquire) == 1; })) {
			RenderMt::Add(RenderMt::g_t.sync_spun);
			return;
		}
	} else {
		for (uint32_t spin = 0; spin < Spins; ++spin) {
			if (state.load(std::memory_order_acquire) == 1) return;
			_mm_pause();
		}
	}
	uint32_t expected = 0;
	if (!state.compare_exchange_strong(expected, 2, std::memory_order_acq_rel)) return; // (done meanwhile)
	while (state.load(std::memory_order_acquire) != 1) state.wait(2, std::memory_order_acquire);
}

void GuestGpu::Submit(std::span<const uint32_t> draw_commands,
                      std::span<const uint32_t> constant_commands) {
	if (draw_commands.empty()) {
		return;
	}
	PerfilJuego::OnSubmit(); // (perfil-juego2, KYTY_PERFIL_JUEGO: el primer envio del fotograma marca su hilo)
	MedirCull::Envio();      // (medir-cull, KYTY_MEDIR_CULL=1: la parada del render que este envio acaba, por el cull?)
	RetardoAb::OnceSite(64); // (causa-juego, KYTY_RETARDO=64: el primer envio grafico del fotograma llega tarde; antes del cerrojo)
	GpuMutexLock lock(m_submission_mutex);
	Submission   submission;
	submission.type              = SubmissionType::Graphics;
	submission.queue_id          = 0;
	submission.commands          = draw_commands;
	submission.constant_commands = constant_commands;
	submission.reset_processor   = m_graphics_done;
	m_graphics_done              = false;
	Enqueue(std::move(submission));
}

void GuestGpu::SubmitCompute(uint32_t queue, std::span<const uint32_t> commands) {
	EXIT_IF(commands.empty());
	GpuMutexLock lock(m_submission_mutex);

	EXIT_NOT_IMPLEMENTED(queue < ComputeQueueBase || queue >= ComputeQueueBase + ComputeQueueCount);

	const auto compute_queue = queue - ComputeQueueBase;
	Submission submission;
	submission.type     = SubmissionType::Compute;
	submission.queue_id = 1 + compute_queue;
	submission.commands = commands;
	Enqueue(std::move(submission));
}

void GuestGpu::SubmitFlipPreparation(uint64_t request_id) {
	GpuMutexLock lock(m_submission_mutex);
	Submission   submission;
	submission.type            = SubmissionType::FlipPreparation;
	submission.queue_id        = 0;
	submission.reset_processor = m_graphics_done;
	submission.flip_request_id = request_id;
	m_graphics_done            = false;
	Enqueue(std::move(submission));
}

void GuestGpu::Done() {
	GpuMutexLock lock(m_submission_mutex);
	if (!IsGpuThread()) {
		if (kyty_local_frame_pipeline_mode.load(std::memory_order_relaxed) != 0) {
			// Permit CPU preparation of one following frame. Before publishing
			// another boundary, the preceding frame must have been consumed on
			// every PM4 queue. Host commands remain serviceable during this wait.
			{
				Common::LockGuard queue_lock(m_queue_mutex);
				while (m_submitted_frame != m_consumed_frame) {
					m_idle.Wait(&m_queue_mutex);
				}
			}
			LiveTrace::Event(LiveTrace::GuestDone, m_submitted_frame);
			Submission boundary;
			boundary.type = SubmissionType::FrameBoundary;
			Enqueue(std::move(boundary));
			++m_submitted_frame;
			FrameNativo2::g_guest_submitted.fetch_add(1, std::memory_order_acq_rel); // (FRAME-NATIVO2 v19f: enviado)
			m_graphics_done = true;
			return;
		}
		WaitForIdle();
		FrameNativo2::g_guest_consumed.fetch_add(1, std::memory_order_acq_rel); // (FRAME-NATIVO2 v13: sin tuberia, todo traducido)
		if (::CensoCoh::On()) ::CensoCoh::g_frame.fetch_add(1, std::memory_order_relaxed); // (censo-coh)
	}
	m_graphics_done = true;
	m_done_num++;
}

int GuestGpu::GetFrameNum() const {
	return m_done_num;
}

CommandProcessor& GuestGpu::GetProcessor(uint32_t queue_id) {
	EXIT_IF(queue_id >= QueueCount);
	if (queue_id == 0) {
		return *m_gfx_cp;
	}
	auto& processor = m_compute_cp[queue_id - 1];
	if (processor == nullptr) {
		processor = std::make_unique<CommandProcessor>(m_renderer, ComputeQueueBase + queue_id - 1);
	}
	return *processor;
}

void CommandProcessor::Reset() {
	m_draw_run_skip = 0;
	m_sh_ctx.Reset();
	m_ucfg.Reset();
	m_ctx.Reset();
	m_saved_ctx.Reset();
	m_context_state_pushed             = false;
	m_index_type_and_size              = 0;
	m_index_buffer_size                = 0;
	m_user_data_marker                 = HW::UserSgprType::Unknown;
	m_draw_indirect_args_base_addr     = 0;
	m_dispatch_indirect_args_base_addr = 0;

	std::memset(m_const_ram, 0, size_t {m_const_ram_used} * sizeof(uint32_t));
	m_const_ram_used = 0;
	// Every register changed: the native path's clean-draw shadow no longer matches.
	DrawStateObserver::Invalidate();
}

const uint32_t* CommandProcessor::SuspendedPacket(const Pm4Execution& execution, uint32_t& dwords) {
	EXIT_IF(execution.m_buffer_stack.empty());
	const auto& cursor = execution.m_buffer_stack.back();
	EXIT_IF(cursor.offset_dw >= cursor.commands.size() || cursor.deferred_advance_dw != 0);
	const auto* packet = cursor.commands.data() + cursor.offset_dw;
	dwords             = *packet == 0x80000000u ? 1u : KYTY_PM4_LEN(*packet);
	EXIT_IF(dwords == 0 || dwords > cursor.commands.size() - cursor.offset_dw);
	return packet;
}

bool CommandProcessor::SamePosition(const Pm4Execution& a, const Pm4Execution& b) {
	// (The innermost first: most packets differ there. Not the deferred advances: an outer level's is set only when the
	// execution was suspended inside the buffer it called.)
	if (a.m_buffer_stack.size() != b.m_buffer_stack.size()) return false;
	for (size_t i = a.m_buffer_stack.size(); i-- > 0;)
		if (a.m_buffer_stack[i].commands.data() != b.m_buffer_stack[i].commands.data() ||
		    a.m_buffer_stack[i].offset_dw != b.m_buffer_stack[i].offset_dw)
			return false;
	return true;
}

// A draw or dispatch: what chunks of a command buffer are counted in.
static bool IsChunkWork(uint32_t opcode) {
	switch (opcode) {
		case Pm4::IT_DRAW_INDEX_2:
		case Pm4::IT_DRAW_INDEX_OFFSET_2:
		case Pm4::IT_DRAW_INDEX_AUTO:
		case Pm4::IT_DRAW_INDIRECT:
		case Pm4::IT_DRAW_INDEX_INDIRECT:
		case Pm4::IT_DRAW_INDIRECT_MULTI:
		case Pm4::IT_DRAW_INDEX_INDIRECT_MULTI:
		case Pm4::IT_DISPATCH_DIRECT:
		case Pm4::IT_DISPATCH_INDIRECT: return true;
		default: return false;
	}
}

bool CommandProcessor::AtWait(const Pm4Execution& execution) {
	if (execution.m_buffer_stack.empty()) return false;
	const auto& cursor = execution.m_buffer_stack.back();
	if (cursor.offset_dw >= cursor.commands.size() || cursor.deferred_advance_dw != 0) return false;
	const auto opcode = (cursor.commands[cursor.offset_dw] >> 8u) & 0xffu;
	return (cursor.commands[cursor.offset_dw] >> 30u) == 3u && (opcode == Pm4::IT_WAIT_REG_MEM || opcode == Pm4::IT_WAIT_REG_MEM_64);
}

void CommandProcessor::SkipSuspendedPacket(Pm4Execution& execution) {
	uint32_t dwords = 0;
	(void)SuspendedPacket(execution, dwords);
	execution.m_buffer_stack.back().offset_dw += dwords;
	execution.m_made_progress = true;
}

bool CommandProcessor::SameDrawState(const CommandProcessor& other) const {
	return m_context_state_pushed == other.m_context_state_pushed && m_user_data_marker == other.m_user_data_marker &&
	       m_index_type_and_size == other.m_index_type_and_size && m_index_buffer_size == other.m_index_buffer_size &&
	       m_index_base_addr == other.m_index_base_addr &&
	       m_draw_indirect_args_base_addr == other.m_draw_indirect_args_base_addr &&
	       m_dispatch_indirect_args_base_addr == other.m_dispatch_indirect_args_base_addr &&
	       m_num_instances == other.m_num_instances && m_de_count == other.m_de_count &&
	       m_ce_count == other.m_ce_count && m_synthetic_occlusion_counter == other.m_synthetic_occlusion_counter &&
	       m_predicate_skip == other.m_predicate_skip;
}

// A state pass's packets (CommandProcessor::SetStateOnly): those that change the processor's state run, and those whose
// guest memory writes and predicted clears its record keeps (Spec::t_record); the others are passed over.
static bool StatePassRuns(uint32_t opcode, uint32_t header) {
	switch (opcode) {
		case Pm4::IT_WRITE_DATA:
		case Pm4::IT_DMA_DATA:
		case Pm4::IT_COPY_DATA:
		case Pm4::IT_DISPATCH_DIRECT:
		case Pm4::IT_DISPATCH_INDIRECT:
		case Pm4::IT_SET_BASE:
		case Pm4::IT_CLEAR_STATE:
		case Pm4::IT_INDEX_BASE:
		case Pm4::IT_INDEX_BUFFER_SIZE:
		case Pm4::IT_INDEX_TYPE:
		case Pm4::IT_NUM_INSTANCES:
		case Pm4::IT_SET_CONTEXT_REG:
		case Pm4::IT_SET_SH_REG:
		case Pm4::IT_SET_UCONFIG_REG:
		case Pm4::IT_SET_UCONFIG_REG_INDEX:
		case Pm4::IT_SET_CONTEXT_REG_INDIRECT:
		case Pm4::IT_SET_SH_REG_INDIRECT:
		case Pm4::IT_SET_UCONFIG_REG_INDIRECT:
		case Pm4::IT_INCREMENT_CE_COUNTER:
		case Pm4::IT_INCREMENT_DE_COUNTER:
		case Pm4::IT_INDIRECT_BUFFER:
		case Pm4::IT_COND_EXEC:
		case Pm4::IT_SET_PREDICATION:
		case Pm4::IT_EVENT_WRITE: return true; // (an occlusion counter dump counts: TriggerEvent)
		case Pm4::IT_NOP: return KYTY_PM4_R(header) == Pm4::R_CONTEXT_STATE || KYTY_PM4_R(header) == Pm4::R_DISPATCH_RESET;
		default: return false;
	}
}

bool CommandProcessor::SameState(const CommandProcessor& other) const {
	return m_draw_run_skip == other.m_draw_run_skip && m_ctx == other.m_ctx && m_saved_ctx == other.m_saved_ctx &&
	       m_ucfg == other.m_ucfg && m_sh_ctx == other.m_sh_ctx && SameDrawState(other);
}

bool CommandProcessor::SameGraphicsState(const CommandProcessor& o) const {
	return m_draw_run_skip == o.m_draw_run_skip && m_ctx == o.m_ctx && m_saved_ctx == o.m_saved_ctx && m_ucfg == o.m_ucfg &&
	       m_sh_ctx.SameGraphics(o.m_sh_ctx) && m_context_state_pushed == o.m_context_state_pushed &&
	       m_user_data_marker == o.m_user_data_marker && m_index_type_and_size == o.m_index_type_and_size &&
	       m_index_buffer_size == o.m_index_buffer_size && m_index_base_addr == o.m_index_base_addr &&
	       m_draw_indirect_args_base_addr == o.m_draw_indirect_args_base_addr && m_num_instances == o.m_num_instances &&
	       m_de_count == o.m_de_count && m_ce_count == o.m_ce_count &&
	       m_synthetic_occlusion_counter == o.m_synthetic_occlusion_counter && m_predicate_skip == o.m_predicate_skip;
}

bool CommandProcessor::SameComputeState(const CommandProcessor& o) const {
	return m_sh_ctx.SameCompute(o.m_sh_ctx) && m_dispatch_indirect_args_base_addr == o.m_dispatch_indirect_args_base_addr;
}

void CommandProcessor::DiffState(const CommandProcessor& o, void (*note)(const char*)) const {
	if (m_draw_run_skip != o.m_draw_run_skip) note("draw_run_skip");
	m_ctx.DiffNames(o.m_ctx, [&](const char* n) { note(n); });
	if (!(m_saved_ctx == o.m_saved_ctx)) note("saved_ctx");
	m_ucfg.DiffNames(o.m_ucfg, [&](const char* n) { note(n); });
	m_sh_ctx.DiffNames(o.m_sh_ctx, [&](const char* n) { note(n); });
#define KYTY_TEJ_DS(f) if (!(f == o.f)) note(#f)
	KYTY_TEJ_DS(m_context_state_pushed); KYTY_TEJ_DS(m_user_data_marker); KYTY_TEJ_DS(m_index_type_and_size);
	KYTY_TEJ_DS(m_index_buffer_size); KYTY_TEJ_DS(m_index_base_addr); KYTY_TEJ_DS(m_draw_indirect_args_base_addr);
	KYTY_TEJ_DS(m_dispatch_indirect_args_base_addr); KYTY_TEJ_DS(m_num_instances); KYTY_TEJ_DS(m_de_count);
	KYTY_TEJ_DS(m_ce_count); KYTY_TEJ_DS(m_synthetic_occlusion_counter); KYTY_TEJ_DS(m_predicate_skip);
#undef KYTY_TEJ_DS
}

void CommandProcessor::CopyStateFrom(const CommandProcessor& other, bool const_ram) {
	m_draw_run_skip                    = other.m_draw_run_skip;
	m_ctx                              = other.m_ctx;
	m_saved_ctx                        = other.m_saved_ctx;
	m_context_state_pushed             = other.m_context_state_pushed;
	m_ucfg                             = other.m_ucfg;
	m_sh_ctx                           = other.m_sh_ctx;
	m_user_data_marker                 = other.m_user_data_marker;
	m_index_type_and_size              = other.m_index_type_and_size;
	m_index_buffer_size                = other.m_index_buffer_size;
	m_index_base_addr                  = other.m_index_base_addr;
	m_draw_indirect_args_base_addr     = other.m_draw_indirect_args_base_addr;
	m_dispatch_indirect_args_base_addr = other.m_dispatch_indirect_args_base_addr;
	m_num_instances                    = other.m_num_instances;
	m_de_count                         = other.m_de_count;
	m_ce_count                         = other.m_ce_count;
	m_ce_complete                      = other.m_ce_complete;
	if (const_ram) {
		std::memcpy(m_const_ram, other.m_const_ram,
		            size_t {std::max(m_const_ram_used, other.m_const_ram_used)} * sizeof(uint32_t));
		m_const_ram_used = other.m_const_ram_used;
	}
	m_flip                        = other.m_flip;
	m_submit_id                   = other.m_submit_id;
	m_synthetic_occlusion_counter = other.m_synthetic_occlusion_counter;
	m_predicate_skip              = other.m_predicate_skip;
}

// (mt paso 6b, KYTY_MT=1; mt/fotoEstado.h, docs §28) La foto de estado por draw. Todo en el hilo de render. // [MT-FOTO]
static Mt::Foto::Pasada* g_foto_mt = nullptr; // (la de la cola 0; no se destruye nunca: su hilo se para en el cierre) // [MT-FOTO]
// [MT-FOTO]
void CommandProcessor::FotoMtToma(Mt::Foto::Estado& e) const { // [MT-FOTO]
	e.ctx = m_ctx, e.saved_ctx = m_saved_ctx, e.ucfg = m_ucfg, e.sh = m_sh_ctx; // [MT-FOTO]
	e.context_state_pushed = m_context_state_pushed, e.user_data_marker = m_user_data_marker; // [MT-FOTO]
	e.index_type_and_size = m_index_type_and_size, e.index_buffer_size = m_index_buffer_size; // [MT-FOTO]
	e.num_instances = m_num_instances, e.de_count = m_de_count, e.ce_count = m_ce_count, e.draw_run_skip = m_draw_run_skip; // [MT-FOTO]
	e.index_base_addr = m_index_base_addr, e.draw_indirect_args_base_addr = m_draw_indirect_args_base_addr; // [MT-FOTO]
	e.dispatch_indirect_args_base_addr = m_dispatch_indirect_args_base_addr; // [MT-FOTO]
	e.synthetic_occlusion_counter = m_synthetic_occlusion_counter, e.predicate_skip = m_predicate_skip; // [MT-FOTO]
} // [MT-FOTO]
// (int-weave-c, §40) La foto p.n por delta (pasada, su hilo): los escalares a Actual() y los bloques de registros leidos // [MT-EJECUTA]
// de su sitio, sin copiarlos (el contexto guardado solo si cambio: m_foto_saved_gen). Devuelve la foto entera vigente. // [MT-EJECUTA]
const Mt::Foto::Estado& CommandProcessor::FotoMtTomaDelta(Mt::Foto::Pasada& p) { // [MT-EJECUTA]
	using E = Mt::Foto::Estado; // [MT-EJECUTA]
	using T = Mt::Foto::Delta::Tramo; // [MT-EJECUTA]
	const auto i = static_cast<uint32_t>(p.n); // [MT-EJECUTA]
	// Los cuatro bloques seguidos y la cola desde context_state_pushed: si el compilador los separa, la toma entera. // [MT-EJECUTA]
	constexpr bool seguidos = offsetof(E, ctx) == 0 && offsetof(E, saved_ctx) == sizeof(HW::Context) && // [MT-EJECUTA]
	                          offsetof(E, ucfg) == 2 * sizeof(HW::Context) && offsetof(E, sh) == offsetof(E, ucfg) + sizeof(HW::UserConfig) && // [MT-EJECUTA]
	                          offsetof(E, context_state_pushed) == offsetof(E, sh) + sizeof(HW::Shader); // [MT-EJECUTA]
	auto& e = p.delta.Actual(); // [MT-EJECUTA]
	if constexpr (!seguidos) { // [MT-EJECUTA]
		FotoMtToma(e); // [MT-EJECUTA]
		p.w_bytes += p.delta.Apunta(i); // [MT-EJECUTA]
		return p.delta.Vigente(); // [MT-EJECUTA]
	} // [MT-EJECUTA]
	e.context_state_pushed = m_context_state_pushed, e.user_data_marker = m_user_data_marker; // [MT-EJECUTA]
	e.index_type_and_size = m_index_type_and_size, e.index_buffer_size = m_index_buffer_size; // [MT-EJECUTA]
	e.num_instances = m_num_instances, e.de_count = m_de_count, e.ce_count = m_ce_count, e.draw_run_skip = m_draw_run_skip; // [MT-EJECUTA]
	e.index_base_addr = m_index_base_addr, e.draw_indirect_args_base_addr = m_draw_indirect_args_base_addr; // [MT-EJECUTA]
	e.dispatch_indirect_args_base_addr = m_dispatch_indirect_args_base_addr; // [MT-EJECUTA]
	e.synthetic_occlusion_counter = m_synthetic_occlusion_counter, e.predicate_skip = m_predicate_skip; // [MT-EJECUTA]
	const bool saved = i % Mt::Foto::Delta::Clave == 0 || m_foto_saved_gen != p.saved_gen; // [MT-EJECUTA]
	p.saved_gen      = m_foto_saved_gen; // [MT-EJECUTA]
	T      t[5]; // [MT-EJECUTA]
	size_t nt = 0; // [MT-EJECUTA]
	t[nt++] = T {static_cast<uint32_t>(offsetof(E, ctx)), static_cast<uint32_t>(sizeof(HW::Context)), &m_ctx}; // [MT-EJECUTA]
	if (saved) t[nt++] = T {static_cast<uint32_t>(offsetof(E, saved_ctx)), static_cast<uint32_t>(sizeof(HW::Context)), &m_saved_ctx}; // [MT-EJECUTA]
	t[nt++] = T {static_cast<uint32_t>(offsetof(E, ucfg)), static_cast<uint32_t>(sizeof(HW::UserConfig)), &m_ucfg}; // [MT-EJECUTA]
	t[nt++] = T {static_cast<uint32_t>(offsetof(E, sh)), static_cast<uint32_t>(sizeof(HW::Shader)), &m_sh_ctx}; // [MT-EJECUTA]
	t[nt++] = T {static_cast<uint32_t>(offsetof(E, context_state_pushed)), static_cast<uint32_t>(sizeof(E) - offsetof(E, context_state_pushed)), nullptr}; // [MT-EJECUTA]
	p.w_bytes += p.delta.Apunta(i, t, nt); // [MT-EJECUTA]
	return p.delta.Vigente(); // [MT-EJECUTA]
} // [MT-EJECUTA]
// (int-weave-c) El cursor de lectura de las fotos por delta de este hilo (T, la serie con VERIFICA). [MT-EJECUTA]
static Mt::Foto::Lector& FotoMtLector() { // [MT-EJECUTA]
	thread_local const std::unique_ptr<Mt::Foto::Lector> l = std::make_unique<Mt::Foto::Lector>(); // [MT-EJECUTA]
	return *l; // [MT-EJECUTA]
} // [MT-EJECUTA]
// [MT-FOTO]
// Las user SGPR que la etapa lee (sus primeras `usadas`), con su tipo, y `count` igual: las demas no son estado del draw. // [MT-FOTO]
// (log 20261216-004900) `con_count = false` en compute: cs_user_sgpr.count es una marca maxima (id+1) que solo apunta el // [MT-FOTO]
// emulador; el dispatch no la lee (solo lee hs/gs.count, graphicsRun ~6273), lee las `usadas` (cs_regs.user_sgpr). // [MT-FOTO]
static bool FotoMtSgpr(const HW::UserSgprInfo& a, const HW::UserSgprInfo& b, uint32_t usadas, bool con_count = true) { // [MT-FOTO]
	if (con_count && a.count != b.count) return false; // [MT-FOTO]
	usadas = std::min<uint32_t>(usadas, HW::UserSgprInfo::SGPRS_MAX); // [MT-FOTO]
	for (uint32_t k = 0; k < usadas; ++k) // [MT-FOTO]
		if (a.value[k] != b.value[k] || a.type[k] != b.type[k]) return false; // [MT-FOTO]
	return true; // [MT-FOTO]
} // [MT-FOTO]
// (log 20261215-220559) Lo que LEE cada clase de paquete (como SameGraphicsState / SameComputeState del propio emulador): un // [MT-FOTO]
// draw, el estado grafico (vs/ps y sus user SGPR); un dispatch, el de compute (cs y sus user SGPR). // [MT-FOTO]
static bool FotoMtShaderGrafico(const HW::Shader& f, const HW::Shader& r) { // [MT-FOTO]
	const auto &fv = f.GetVs(), &rv = r.GetVs(); // [MT-FOTO]
	const auto &fp = f.GetPs(), &rp = r.GetPs(); // [MT-FOTO]
	return fv.es_regs == rv.es_regs && fv.ls_regs == rv.ls_regs && fv.hs_regs == rv.hs_regs && fv.gs_regs == rv.gs_regs && // [MT-FOTO]
	       fv.start_instance_user_sgpr == rv.start_instance_user_sgpr && fp.ps_regs == rp.ps_regs && // [MT-FOTO]
	       FotoMtSgpr(fv.hs_user_sgpr, rv.hs_user_sgpr, rv.hs_regs.rsrc2.user_sgpr) && // [MT-FOTO]
	       FotoMtSgpr(fv.gs_user_sgpr, rv.gs_user_sgpr, rv.gs_regs.rsrc2.user_sgpr) && // [MT-FOTO]
	       FotoMtSgpr(fp.ps_user_sgpr, rp.ps_user_sgpr, rp.ps_regs.rsrc2.user_sgpr); // [MT-FOTO]
} // [MT-FOTO]
static bool FotoMtShaderCompute(const HW::Shader& f, const HW::Shader& r) { // [MT-FOTO]
	const auto &fc = f.GetCs(), &rc = r.GetCs(); // [MT-FOTO]
	return fc.cs_regs == rc.cs_regs && FotoMtSgpr(fc.cs_user_sgpr, rc.cs_user_sgpr, rc.cs_regs.user_sgpr, false); // [MT-FOTO]
} // [MT-FOTO]
static bool FotoMtShaderIgual(const HW::Shader& f, const HW::Shader& r) { // [MT-FOTO]
	const auto &fv = f.GetVs(), &rv = r.GetVs(); // [MT-FOTO]
	const auto &fp = f.GetPs(), &rp = r.GetPs(); // [MT-FOTO]
	const auto &fc = f.GetCs(), &rc = r.GetCs(); // [MT-FOTO]
	return fv.es_regs == rv.es_regs && fv.ls_regs == rv.ls_regs && fv.hs_regs == rv.hs_regs && fv.gs_regs == rv.gs_regs && // [MT-FOTO]
	       fv.start_instance_user_sgpr == rv.start_instance_user_sgpr && fp.ps_regs == rp.ps_regs && fc.cs_regs == rc.cs_regs && // [MT-FOTO]
	       FotoMtSgpr(fv.hs_user_sgpr, rv.hs_user_sgpr, rv.hs_regs.rsrc2.user_sgpr) && // [MT-FOTO]
	       FotoMtSgpr(fv.gs_user_sgpr, rv.gs_user_sgpr, rv.gs_regs.rsrc2.user_sgpr) && // [MT-FOTO]
	       FotoMtSgpr(fp.ps_user_sgpr, rp.ps_user_sgpr, rp.ps_regs.rsrc2.user_sgpr) && // [MT-FOTO]
	       FotoMtSgpr(fc.cs_user_sgpr, rc.cs_user_sgpr, rc.cs_regs.user_sgpr, false); // [MT-FOTO]
} // [MT-FOTO]
// [MT-FOTO]
// Por clase: un draw no lee el estado de compute ni un dispatch el grafico (`clase`: 1 draw, 2 dispatch, 0 todo). // [MT-FOTO]
bool CommandProcessor::FotoMtIgualClase(const Mt::Foto::Estado& e, uint32_t clase) const { // [MT-FOTO]
	if (clase == 2) // [MT-FOTO]
		return FotoMtShaderCompute(e.sh, m_sh_ctx) && m_dispatch_indirect_args_base_addr == e.dispatch_indirect_args_base_addr && // [MT-FOTO]
		       m_ucfg == e.ucfg && m_predicate_skip == e.predicate_skip; // [MT-FOTO]
	if (clase == 1) // [MT-FOTO]
		return m_draw_run_skip == e.draw_run_skip && m_ctx == e.ctx && m_saved_ctx == e.saved_ctx && m_ucfg == e.ucfg && // [MT-FOTO]
		       FotoMtShaderGrafico(e.sh, m_sh_ctx) && m_context_state_pushed == e.context_state_pushed && // [MT-FOTO]
		       m_user_data_marker == e.user_data_marker && m_index_type_and_size == e.index_type_and_size && // [MT-FOTO]
		       m_index_buffer_size == e.index_buffer_size && m_index_base_addr == e.index_base_addr && // [MT-FOTO]
		       m_draw_indirect_args_base_addr == e.draw_indirect_args_base_addr && m_num_instances == e.num_instances && // [MT-FOTO]
		       m_predicate_skip == e.predicate_skip; // [MT-FOTO]
	return FotoMtIgual(e); // [MT-FOTO]
} // [MT-FOTO]
bool CommandProcessor::FotoMtIgual(const Mt::Foto::Estado& e) const { // [MT-FOTO]
	return m_draw_run_skip == e.draw_run_skip && m_ctx == e.ctx && m_saved_ctx == e.saved_ctx && m_ucfg == e.ucfg && // [MT-FOTO]
	       FotoMtShaderIgual(e.sh, m_sh_ctx) && m_context_state_pushed == e.context_state_pushed && m_user_data_marker == e.user_data_marker && // [MT-FOTO]
	       m_index_type_and_size == e.index_type_and_size && m_index_buffer_size == e.index_buffer_size && // [MT-FOTO]
	       m_index_base_addr == e.index_base_addr && m_draw_indirect_args_base_addr == e.draw_indirect_args_base_addr && // [MT-FOTO]
	       m_dispatch_indirect_args_base_addr == e.dispatch_indirect_args_base_addr && m_num_instances == e.num_instances && // [MT-FOTO]
	       m_de_count == e.de_count && m_ce_count == e.ce_count && // [MT-FOTO]
	       m_synthetic_occlusion_counter == e.synthetic_occlusion_counter && m_predicate_skip == e.predicate_skip; // [MT-FOTO]
} // [MT-FOTO]
// [MT-FOTO]
// La primera palabra de 32 bits distinta entre dos objetos del mismo tipo (para el log: offset, foto, real). // [MT-FOTO]
template <class T> // [MT-FOTO]
static bool FotoMtPalabra(const T& foto, const T& real, uint32_t& off, uint32_t& vf, uint32_t& vr) { // [MT-FOTO]
	const auto* a = reinterpret_cast<const uint8_t*>(&foto); // [MT-FOTO]
	const auto* b = reinterpret_cast<const uint8_t*>(&real); // [MT-FOTO]
	for (size_t i = 0; i + 4 <= sizeof(T); i += 4) { // [MT-FOTO]
		std::memcpy(&vf, a + i, 4), std::memcpy(&vr, b + i, 4); // [MT-FOTO]
		if (vf != vr) return off = static_cast<uint32_t>(i), true; // [MT-FOTO]
	} // [MT-FOTO]
	return false; // [MT-FOTO]
} // [MT-FOTO]
// [MT-FOTO]
// La pasada de la foto: un marcador de user data (lo de CpOpMarker para los ids 4 y 0xd, sin los de flip). true: aplicado. // [MT-FOTO]
bool CommandProcessor::FotoMtMarcador(const uint32_t* packet, uint32_t remaining_dw) noexcept { // [MT-FOTO]
	const uint32_t h = packet[0]; // [MT-FOTO]
	if (((h >> 8u) & 0xffu) != Pm4::IT_NOP || KYTY_PM4_R(h) != Pm4::R_ZERO || remaining_dw < 2 || (packet[1] & 0xffff0000u) != 0x68750000u) // [MT-FOTO]
		return false; // [MT-FOTO]
	const uint32_t id = packet[1] & 0xfffu; // [MT-FOTO]
	if (id == 0x4) return SetUserDataMarker(HW::UserSgprType::Vsharp), true; // [MT-FOTO]
	if (id == 0xd) return SetUserDataMarker(HW::UserSgprType::Region), true; // [MT-FOTO]
	return false; // [MT-FOTO]
} // [MT-FOTO]
// [MT-FOTO]
// 0: el camino normal (la tabla no la toca nada pendiente); 1: aplicado aqui con la tabla leida a traves del registro de la // [MT-FOTO]
// pasada; 2: la pasada para (tabla escrita por la GPU o con una escritura de valor desconocido). // [MT-FOTO]
int CommandProcessor::FotoMtIndirecto(const uint32_t* packet, uint32_t remaining_dw, uint32_t opcode) { // [MT-FOTO]
	if (KYTY_PM4_LEN(packet[0]) != 5u || remaining_dw < 5u) return 0; // [MT-FOTO]
	const uint64_t addr = (static_cast<uint64_t>(packet[1]) & 0xfffffffcu) | (static_cast<uint64_t>(packet[2]) << 32u); // [MT-FOTO]
	const uint32_t ndw  = packet[4] & 0x3fffu; // [MT-FOTO]
	if (addr == 0 || ndw == 0) return 0; // [MT-FOTO]
	const uint64_t bytes = uint64_t {ndw} * 8u; // [MT-FOTO]
	auto&          p     = *m_foto_mt; // [MT-FOTO]
	// (determinista) Lo que el hilo de render vio de esta tabla al empezar la DCB (FotoMtEscanea), nada de las caches ahora. // [MT-FOTO]
	if (std::binary_search(p.tablas_sucias.begin(), p.tablas_sucias.end(), addr)) { // [MT-FOTO]
		++p.w_corte_gpu; // [MT-FOTO]
		return 2; // [MT-FOTO]
	} // [MT-FOTO]
	if (!std::binary_search(p.tablas_limpias.begin(), p.tablas_limpias.end(), addr)) { // [MT-FOTO]
		++p.w_corte_sin_escanear; // [MT-FOTO]
		return 2; // [MT-FOTO]
	} // [MT-FOTO]
	if (!p.record.JournalIntersects(addr, bytes) && !p.record.WrittenIntersects(addr, bytes)) return 0; // [MT-FOTO]
	p.tabla.resize(size_t {ndw} * 2u); // [MT-FOTO]
	for (uint32_t i = 0; i < ndw * 2u; ++i) { // [MT-FOTO]
		const Spec::State* by = nullptr; // [MT-FOTO]
		if (!p.record.ReadWord(addr + uint64_t {i} * 4u, p.tabla[i], by)) { // [MT-FOTO]
			++p.w_corte_escrita; // [MT-FOTO]
			return 2; // [MT-FOTO]
		} // [MT-FOTO]
	} // [MT-FOTO]
	const auto     t = reinterpret_cast<uint64_t>(p.tabla.data()); // [MT-FOTO]
	const uint32_t copia[5] {packet[0], static_cast<uint32_t>(t & 0xfffffffcu) | (packet[1] & 3u), static_cast<uint32_t>(t >> 32u), // [MT-FOTO]
	                         packet[3], packet[4]}; // [MT-FOTO]
	(void)g_cp_op_func[opcode](*this, copia[0] & ~1u, copia + 1, 4u, 4u); // [MT-FOTO]
	++p.w_parcheadas; // [MT-FOTO]
	return 1; // [MT-FOTO]
} // [MT-FOTO]
// (log 20261215-211504) El rastro exacto de escrituras de los campos vigilados (mt/fotoEstado.h). // [MT-FOTO]
static Mt::Foto::Vigila FotoMtVigilaDe(const HW::Shader& sh, uint32_t run_skip, uint32_t ninst) { // [MT-FOTO]
	Mt::Foto::Vigila v; // [MT-FOTO]
	const auto& cs = sh.GetCs(); // [MT-FOTO]
	v.data_addr = cs.cs_regs.data_addr; // [MT-FOTO]
	for (uint32_t k = 0; k < 16; ++k) v.ud[k] = cs.cs_user_sgpr.value[k]; // [MT-FOTO]
	v.count = cs.cs_user_sgpr.count, v.run_skip = run_skip, v.ninst = ninst; // [MT-FOTO]
	return v; // [MT-FOTO]
} // [MT-FOTO]
static uint64_t FotoMtCampo(const Mt::Foto::Vigila& v, uint32_t c) { // [MT-FOTO]
	if (c == Mt::Foto::VData) return v.data_addr; // [MT-FOTO]
	if (c >= Mt::Foto::VUd0 && c < Mt::Foto::VUd0 + 16) return v.ud[c - Mt::Foto::VUd0]; // [MT-FOTO]
	if (c == Mt::Foto::VCount) return v.count; // [MT-FOTO]
	if (c == Mt::Foto::VRunSkip) return v.run_skip; // [MT-FOTO]
	return v.ninst; // [MT-FOTO]
} // [MT-FOTO]
static const char* FotoMtNombreCampo(uint32_t c, char* b, size_t n) { // [MT-FOTO]
	if (c == Mt::Foto::VData) return "cs_regs.data_addr"; // [MT-FOTO]
	if (c == Mt::Foto::VCount) return "cs_user_sgpr.count"; // [MT-FOTO]
	if (c == Mt::Foto::VRunSkip) return "draw_run_skip"; // [MT-FOTO]
	if (c == Mt::Foto::VNinst) return "num_instances"; // [MT-FOTO]
	std::snprintf(b, n, "cs_user_sgpr[%u]", c - Mt::Foto::VUd0); // [MT-FOTO]
	return b; // [MT-FOTO]
} // [MT-FOTO]
// (serie, al ejecutar un dispatch) El estado de compute con que corre de verdad, contra la foto de su paquete. // [MT-FOTO]
void CommandProcessor::FotoMtEfectivo() noexcept { // [MT-FOTO]
	auto& p = *m_foto_mt; // [MT-FOTO]
	if (this == p.cp.get() || p.pendiente == SIZE_MAX) return; // [MT-FOTO]
	auto& st = Mt::Foto::S(); // [MT-FOTO]
	++st.efectivo_comparadas; // [MT-FOTO]
	if (!FotoMtIgualClase(p.fotos[p.pendiente]->e, 2)) ++st.efectivo_dif; // [MT-FOTO]
	p.pendiente = SIZE_MAX; // [MT-FOTO]
} // [MT-FOTO]
void CommandProcessor::FotoMtVigilaPaso(Mt::Foto::RastroEscrituras& r, const uint32_t* packet, uint32_t opcode) noexcept { // [MT-FOTO]
	const auto v = FotoMtVigilaDe(m_sh_ctx, m_draw_run_skip, m_num_instances); // [MT-FOTO]
	for (uint32_t c = 0; c < Mt::Foto::VNum; ++c) { // [MT-FOTO]
		const uint64_t x = FotoMtCampo(v, c); // [MT-FOTO]
		if (x == FotoMtCampo(r.prev, c) || r.n >= Mt::Foto::RastroEscrituras::Cap) continue; // [MT-FOTO]
		r.e[r.n++] = {r.ult, packet, r.ult_op, static_cast<uint8_t>(opcode), static_cast<uint8_t>(c), x}; // [MT-FOTO]
	} // [MT-FOTO]
	r.prev = v, r.ult = packet, r.ult_op = static_cast<uint8_t>(opcode); // [MT-FOTO]
} // [MT-FOTO]
// Vuelca, para cada campo vigilado distinto entre la foto y la serie, todas sus escrituras desde el inicio de la DCB en la // [MT-FOTO]
// pasada (hasta esta foto) y en la serie (hasta aqui). Desplazamientos en palabras desde el draw (fuera de su buffer: dir). // [MT-FOTO]
static void FotoMtVuelca(const Mt::Foto::Pasada& p, const Mt::Foto::Foto& f, const Mt::Foto::Vigila& real, const uint32_t* draw, // [MT-FOTO]
                         uint32_t opcode, uint32_t n_volcado) { // [MT-FOTO]
	const auto vf = FotoMtVigilaDe(f.e.sh, f.e.draw_run_skip, f.e.num_instances); // [MT-FOTO]
	const auto pos = [&](const uint32_t* q, char* b, size_t n) { // [MT-FOTO]
		const long long d = q == nullptr ? 0 : static_cast<long long>(q - draw); // [MT-FOTO]
		if (q == nullptr) std::snprintf(b, n, "inicio"); // [MT-FOTO]
		else if (d > -200000 && d < 200000) std::snprintf(b, n, "%+lld", d); // [MT-FOTO]
		else std::snprintf(b, n, "%p", static_cast<const void*>(q)); // [MT-FOTO]
	}; // [MT-FOTO]
	for (uint32_t c = 0; c < Mt::Foto::VNum; ++c) { // [MT-FOTO]
		if (FotoMtCampo(vf, c) == FotoMtCampo(real, c)) continue; // [MT-FOTO]
		char nb[32]; // [MT-FOTO]
		std::printf("[mt-foto-escrituras] diferencia %u, draw %p op 0x%02x, %s: foto 0x%llx real 0x%llx\n", n_volcado, // [MT-FOTO]
		            static_cast<const void*>(draw), opcode, FotoMtNombreCampo(c, nb, sizeof nb), // [MT-FOTO]
		            static_cast<unsigned long long>(FotoMtCampo(vf, c)), static_cast<unsigned long long>(FotoMtCampo(real, c))); // [MT-FOTO]
		for (int lado = 0; lado < 2; ++lado) { // [MT-FOTO]
			const auto&    r = lado == 0 ? *p.esc_pasada : *p.esc_serie; // [MT-FOTO]
			const uint32_t n = lado == 0 ? f.n_escrituras : r.n; // [MT-FOTO]
			std::printf("[mt-foto-escrituras]   %s (%u apuntes, tope %u):", lado == 0 ? "PASADA" : "SERIE ", n, Mt::Foto::RastroEscrituras::Cap); // [MT-FOTO]
			uint32_t impresas = 0; // [MT-FOTO]
			for (uint32_t k = 0; k < n && impresas < 48; ++k) { // [MT-FOTO]
				const auto& w = r.e[k]; // [MT-FOTO]
				if (w.campo != c) continue; // [MT-FOTO]
				char a[32], b[32]; // [MT-FOTO]
				pos(w.desde, a, sizeof a), pos(w.hasta, b, sizeof b); // [MT-FOTO]
				std::printf(" [%s:%02x..%s:%02x = 0x%llx]", a, w.op_desde, b, w.op_hasta, static_cast<unsigned long long>(w.valor)); // [MT-FOTO]
				++impresas; // [MT-FOTO]
			} // [MT-FOTO]
			std::printf("\n"); // [MT-FOTO]
		} // [MT-FOTO]
	} // [MT-FOTO]
	std::fflush(stdout); // [MT-FOTO]
} // [MT-FOTO]
// [MT-FOTO]
// (hito 6) Entre dos draws de un tramo solo puede haber paquetes de ESTADO: el secundario se ejecuta en la primera draw y // [MT-EJECUTA]
// lo que la serie grabe o cambie entre medias (copias, escrituras, eventos, marcas del port) quedaria detras. La pasada corta // [MT-EJECUTA]
// el tramo en cualquier otro paquete. Draws y dispatches: los trata FotoMtPaso. // [MT-EJECUTA]
static bool FotoMtCortaPaquete(const uint32_t* packet, uint32_t opcode) { // [MT-EJECUTA]
	const auto clase = Pm4ClassOf(opcode); // [MT-EJECUTA]
	if (clase == LiveCensus::Pm4Draw || clase == LiveCensus::Pm4Dispatch) return false; // [MT-EJECUTA]
	static_assert(Pm4::IT_NOP == 0x10u && Pm4::IT_SET_CONTEXT_REG == 0x69u && Pm4::IT_SET_SH_REG == 0x76u && Pm4::IT_SET_UCONFIG_REG == 0x79u && // [MT-EJECUTA]
	              Pm4::IT_INDEX_TYPE == 0x2au && Pm4::IT_NUM_INSTANCES == 0x2fu && Pm4::IT_INDEX_BASE == 0x26u && Pm4::IT_SET_BASE == 0x11u); // [MT-EJECUTA]
	const bool marca = opcode == Pm4::IT_NOP && (packet[0] == Port2::Header || packet[0] == DsCensoEscena::MarkHeader || packet[0] == DsNativoSombras::MarkHeader); // [MT-EJECUTA]
	return Mt::CorteT::PaqueteCorta(opcode, marca); // [MT-EJECUTA]
} // [MT-EJECUTA]
// (int-weave2-a, docs §42.2) Lector y salto, como su weave (Kyty.WeaveRead, WeaveSkip, RegisterLog; adaptado de // [MT-EJECUTA]
// DevList1454/KytyPS5 weave-base, GPL-2). El hilo de la pasada (Kyty.Foto) es el LECTOR: copia la DCB, recorre sus tablas e // [MT-EJECUTA]
// IB (FotoMtEscanea) y lanza la pasada; el render solo copia el estado inicial y encola el puntero. La pasada escribe por // [MT-EJECUTA]
// foto un indice compacto (g_salto_ind) y el registro de registros por bloques (g_salto_reg). La serie, por draw, solo mira // [MT-EJECUTA]
// el indice; en la primera draw de un segmento EJECUTADO salta el cursor al final de la parte (ningun draw traducido). // [MT-EJECUTA]
using FotoMtRegSalto = Mt::Salto::Registro<static_cast<uint32_t>(sizeof(Mt::Foto::Estado)), static_cast<uint32_t>(Mt::Foto::TopeFotos), 1u << 16>; // [MT-EJECUTA]
static FotoMtRegSalto*  g_salto_reg = nullptr; // (creado con g_rep; la pasada escribe, la serie lee lo publicado) [MT-EJECUTA]
static Mt::Salto::Ind*  g_salto_ind = nullptr; // [TopeFotos] [MT-EJECUTA]
static uint32_t         g_salto_paq = 0; // (hilo de la pasada) paquetes recorridos en la DCB [MT-EJECUTA]
static std::atomic<bool> g_rep_copiada {true}; // (lector) la copia de la DCB esta hecha (release): Termina/Etiqueta/tablas la esperan [MT-EJECUTA]
static const int        g_salto_modo = [] { const char* v = std::getenv("KYTY_MT_SALTO"); return v != nullptr ? std::atoi(v) : 1; }(); // (0: la ruta por draw de antes) [MT-EJECUTA]
static uint32_t         g_salto_perdido = UINT32_MAX; // (hilo de render) tramo ya decidido como no usable: sus draws, ruta MT=0 sin mas [MT-EJECUTA]
static uint64_t         g_salto_n = 0, g_salto_draws = 0, g_salto_paqs = 0, g_salto_bloques = 0, g_salto_ns = 0, g_salto_espera_copia_ns = 0; // [MT-EJECUTA]
static uint64_t         g_salto_no[6] {}; // (por que un segmento ejecutado no salto: 0 sin registro, 1 otro bufer, 2 frame gen, 3 uso sin asegurar, 4 estado no seguido, 5 apagado) [MT-EJECUTA]
static uint64_t         g_salto_lector_ns = 0; // (lector: copia + escaneo, ns) [MT-EJECUTA]
static uint64_t         g_salto_rapido_draws = 0, g_salto_rapido_mt0 = 0; // (draws por la ruta rapida / de ellas, ruta MT=0 directa) [MT-EJECUTA]
// (int-weave2-b3, docs §46) Tramos grabados por los workers del weave (TableDrawT<Worker>, mt/weaveKyty.h RenderTramo): la // [MT-WEAVE]
// serie, al llegar a su primera foto, los valida en orden, los reproduce y salta el tramo ENTERO. // [MT-WEAVE]
using WeaveParte = Mt::Aparte::ParteHecha<RenderExecutor::WeaveGrabacion>; // [MT-WEAVE]
static uint32_t g_weave_serie_foto = UINT32_MAX; // (parte cortada: desde esta foto la serie hace las draws, ruta MT=0) [MT-WEAVE]
static uint64_t g_weave_sig = 0, g_weave_draws_vistas = 0; // (la parcela siguiente del render; draws de la serie con weave) [MT-WEAVE]
struct WeaveAntes { // [MT-WEAVE] (el gancho `antes`: notas trad1 de la llamada, por su indice k en la parcela)
	RenderExecutor* ex; // [MT-WEAVE]
	uint64_t        parcela; // [MT-WEAVE]
	uint32_t        k0, l0; // [MT-WEAVE]
}; // [MT-WEAVE]
// (int-weave2-b3) Al lanzar una pasada (la anterior y su lector acabaron): sueltan las parcelas que quedaran. [MT-WEAVE]
static void FotoMtWeaveSueltaTodas() { // [MT-WEAVE]
	while (Mt::WeaveKyty::RenderParcela(g_weave_sig) != nullptr) Mt::WeaveKyty::RenderSuelta(g_weave_sig++); // [MT-WEAVE]
} // [MT-WEAVE]
static uint64_t g_weave_saltos = 0, g_weave_draws = 0, g_weave_cortadas = 0, g_weave_no[4] {}; // (no: 0 invalida, 1 otro bufer/fg, 2 toma, 3 registro) [MT-WEAVE]
static void FotoMtWeaveDrawW(const uint32_t* packet, const Mt::Foto::Estado& e, Mt::WeaveKyty::DrawW& dw); // (int-weave2-b3, mas abajo) [MT-WEAVE]
// (int-tramos) Coste de KYTY_MT=1 en la SERIE por punto de entrada (hilo de render), muestreado 1 de cada 64 llamadas con // [MT-EJECUTA]
// __rdtsc y escalado; la linea [mt-serie] (cada 5 s) lo pasa a ms/fot con el reloj del propio intervalo. // [MT-EJECUTA]
namespace MtSerie { // [MT-EJECUTA]
enum Punto : uint32_t { Empieza = 0, Anota, Paso, Termina, Etiqueta, Num }; // [MT-EJECUTA]
inline uint64_t g_ciclos[Num] {}, g_llamadas[Num] {}, g_muestras[Num] {}; // [MT-EJECUTA]
struct Mide { // [MT-EJECUTA]
	uint32_t k; // [MT-EJECUTA]
	uint64_t t0 = 0; // [MT-EJECUTA]
	explicit Mide(uint32_t punto) : k(punto) { if ((g_llamadas[k]++ & 63u) == 0) t0 = __rdtsc(); } // [MT-EJECUTA]
	~Mide() { if (t0 != 0) g_ciclos[k] += __rdtsc() - t0, ++g_muestras[k]; } // [MT-EJECUTA]
}; // [MT-EJECUTA]
} // namespace MtSerie // [MT-EJECUTA]
static void FotoMtPasadaCorta(const uint32_t* packet, uint32_t opcode); // (hito 6, mas abajo: g_rep) [MT-EJECUTA]
static bool FotoMtEjSinCmp(); // [MT-EJECUTA]
static void FotoMtTablaSerie(const uint32_t* packet, uint32_t opcode); // (int-weave, mas abajo) [MT-EJECUTA]
static void FotoMtEsperaCopia() noexcept { // (int-weave2-a, hilo de render) la copia del lector: microsegundos, y casi nunca hace falta [MT-EJECUTA]
	const auto e0 = std::chrono::steady_clock::now(); // [MT-EJECUTA]
	g_rep_copiada.wait(false, std::memory_order_acquire); // [MT-EJECUTA]
	g_salto_espera_copia_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - e0).count()); // [MT-EJECUTA]
} // [MT-EJECUTA]
// (int-weave2-a) Por paquete en la ruta rapida: la marca de la draw anterior y, en una tabla indirecta, la comparacion con la // [MT-EJECUTA]
// instantanea (esperando la copia si el lector aun no la tiene). Nada mas. [MT-EJECUTA]
static void FotoMtAnotaRapida(const uint32_t* packet, uint32_t opcode) noexcept { // [MT-EJECUTA]
	if (Mt::Ejecuta::t.marcada) Mt::Ejecuta::Anota(); // [MT-EJECUTA]
	if (opcode != Pm4::IT_SET_SH_REG_INDIRECT && opcode != Pm4::IT_SET_UCONFIG_REG_INDIRECT && opcode != Pm4::IT_SET_CONTEXT_REG_INDIRECT) return; // [MT-EJECUTA]
	const MtSerie::Mide mide(MtSerie::Anota); // [MT-EJECUTA]
	if (!g_rep_copiada.load(std::memory_order_acquire)) FotoMtEsperaCopia(); // [MT-EJECUTA]
	FotoMtTablaSerie(packet, opcode); // [MT-EJECUTA]
} // [MT-EJECUTA]
void CommandProcessor::FotoMtAnota(const uint32_t* packet, uint32_t opcode) noexcept { // [MT-FOTO]
	auto& p = *m_foto_mt; // [MT-FOTO]
	if (p.leer && this != p.cp.get()) return; // (int-weave2-a: la serie ya hizo FotoMtAnotaRapida) [MT-EJECUTA]
	if (this == p.cp.get()) { // [MT-FOTO]
		FotoMtPasadaCorta(packet, opcode); // (hito 6) [MT-EJECUTA]
		++g_salto_paq; // (int-weave2-a: paquetes de la DCB para las sumas del registro) [MT-EJECUTA]
		if (p.verifica) p.rastro_pasada.Anota(packet, opcode), FotoMtVigilaPaso(*p.esc_pasada, packet, opcode); // [MT-FOTO]
	} else if (Mt::Ejecuta::g_activo && FotoMtEjSinCmp()) { // (hito 6: EJECUTA sin verificador: solo la marca) [MT-EJECUTA]
		const MtSerie::Mide mide(MtSerie::Anota); // (int-tramos) [MT-EJECUTA]
		Mt::Ejecuta::Anota(); // [MT-EJECUTA]
		FotoMtTablaSerie(packet, opcode); // (int-weave) [MT-EJECUTA]
	} else if (p.verifica) { // [MT-FOTO]
		if (Mt::Ejecuta::g_activo) Mt::Ejecuta::Anota(), FotoMtTablaSerie(packet, opcode); // (3c-b: la marca vale solo para su paquete) [MT-EJECUTA]
		p.rastro_serie.Anota(packet, opcode); // [MT-FOTO]
		FotoMtVigilaPaso(*p.esc_serie, packet, opcode); // [MT-FOTO]
	} // [MT-FOTO]
} // [MT-FOTO]
// Los paquetes de un rastro, como desplazamiento en palabras respecto al draw y opcode (en orden, el ultimo el draw). // [MT-FOTO]
static void FotoMtRastro(const Mt::Foto::Rastro& r, const uint32_t* draw, char* out, size_t n) { // [MT-FOTO]
	size_t at = 0; // [MT-FOTO]
	const uint32_t desde = r.i > Mt::Foto::Rastro::N ? r.i - Mt::Foto::Rastro::N : 0; // [MT-FOTO]
	for (uint32_t k = desde; k < r.i && at + 24 < n; ++k) { // [MT-FOTO]
		const auto d = r.p[k % Mt::Foto::Rastro::N] - draw; // [MT-FOTO]
		at += static_cast<size_t>(std::snprintf(out + at, n - at, " %lld:%02x", static_cast<long long>(d), r.op[k % Mt::Foto::Rastro::N])); // [MT-FOTO]
	} // [MT-FOTO]
	if (at == 0 && n != 0) out[0] = 0; // [MT-FOTO]
} // [MT-FOTO]
// [MT-FOTO]
// (paso 3a, docs §30) KYTY_MT=1 KYTY_MT_3A=1: la pasada corre (sin VERIFICA tambien) y mide en su hilo, por draw, que // [MT-FOTO]
// cortaria el extractor (Extractor::Extraer con la Entrada del paquete y los registros de la foto). Solo mide. // [MT-FOTO]
static bool FotoMt3a() { // [MT-FOTO]
	static const bool on = [] { // [MT-FOTO]
		const char* v = std::getenv("KYTY_MT_3A"); // [MT-FOTO]
		const bool  b = v != nullptr && v[0] == '1' && Mt::Enganche::G().cfg.activo; // [MT-FOTO]
		if (b) std::printf("[mt-3a] KYTY_MT_3A=1: la pasada de la foto mide por draw los cortes del extractor (hilo Kyty.Foto; solo mide)\n"); // [MT-FOTO]
		return b; // [MT-FOTO]
	}(); // [MT-FOTO]
	return on; // [MT-FOTO]
} // [MT-FOTO]
// (paso 3b-1) KYTY_MT_3B=1 (con 3a): la medida con el sondeo (aciertos de imagenes/buferes/pipeline sin cerrojo). // [MT-FOTO]
static bool FotoMt3b() { // [MT-FOTO]
	static const bool on = [] { // [MT-FOTO]
		const char* v = std::getenv("KYTY_MT_3B"); // [MT-FOTO]
		const bool  b = v != nullptr && (v[0] == '1' || v[0] == '2') && FotoMt3a(); // [MT-FOTO]
		if (b) std::printf("[mt-3a] KYTY_MT_3B=1: la medida incluye el sondeo de la traduccion (aciertos sin cerrojo)\n"); // [MT-FOTO]
		return b; // [MT-FOTO]
	}(); // [MT-FOTO]
	return on; // [MT-FOTO]
} // [MT-FOTO]
// (paso 3b-2) KYTY_MT_3B=2: ademas GRABA cada draw medida que no corta en un secundario de T (Hilo del hilo de la foto, // [MT-FOTO]
// creado aqui en el hilo de render la primera vez); el segmento se descarta al acabar la DCB (nunca llega a la GPU). // [MT-FOTO]
static bool FotoMt3bGraba() { // [MT-FOTO]
	static const bool on = [] { const char* v = std::getenv("KYTY_MT_3B"); return v != nullptr && v[0] == '2' && FotoMt3a(); }(); // [MT-FOTO]
	return on; // [MT-FOTO]
} // [MT-FOTO]
// (3c-2) Segmentos de draws SEGUIDAS grabadas por T: una draw que no se graba cierra el segmento abierto (Hilo::Cierra) y // [MT-FOTO]
// abre otro. Los cerrados esperan aqui (los deja el hilo de la pasada; el de render los suelta al lanzar la siguiente // [MT-FOTO]
// pasada, con `lista`: aun no se ejecutan). // [MT-FOTO]
static std::vector<Mt::GrabacionKyty::SegmentoKyty> g_foto_segs; // [MT-FOTO]
static uint64_t g_foto_seg_draws = 0, g_foto_seg_orden = 0; // (hilo de la pasada) // [MT-FOTO]
static const MasterSemaphore* g_foto_master = nullptr; // (revision 3b-2, 4: tick completado para Abre) // [MT-FOTO]
static uint64_t FotoMtCompletado() { return g_foto_master != nullptr ? g_foto_master->KnownGpuTick() : 0; } // [MT-FOTO]
static Mt::GrabacionKyty::Hilo* g_foto_hilo = nullptr; // (creado en el hilo de render antes de `pedido`; lo usa la pasada) // [MT-FOTO]
static void FotoMtCreaReparto(RenderContext& r); // (hito 4) [MT-EJECUTA]
static void FotoMtCreaHilo(RenderContext& r) { // [MT-FOTO]
	if (Mt::Ejecuta::g_activo) return FotoMtCreaReparto(r); // (hito 4: varios hilos T en lugar del Hilo de la pasada) [MT-EJECUTA]
	if (g_foto_hilo != nullptr) return; // [MT-FOTO]
	// (revision 3b-2, 1) Con new y sin liberar nunca (como g_foto_hilo y la pasada): un static local se destruiria antes // [MT-FOTO]
	// del atexit que para el hilo (registrado despues) -> uso tras liberar / vkDestroyCommandPool tras el device. // [MT-FOTO]
	auto* pools  = new MhSecondaries::Pools(r.GetGraphics().device, r.GetGraphics().queue_family); // [MT-FOTO]
	auto* anillo = new StreamBuffer(r.GetGraphics(), r.GetCommandScheduler(), MemoryUsage::Upload, uint64_t {32} << 20u); // [MT-FOTO]
	g_foto_master = &r.GetCommandScheduler().GetMasterSemaphore(); // [MT-FOTO]
	g_foto_hilo = new Mt::GrabacionKyty::Hilo(r, *pools, 0, *anillo); // (vive toda la partida, como la pasada) // [MT-FOTO]
	std::printf("[mt-3a] KYTY_MT_3B=2: las draws medidas que no cortan se GRABAN en un secundario de T (descartado al acabar la DCB)\n"); // [MT-FOTO]
} // [MT-FOTO]
static void FotoMtCierraSegmento(bool reabre) { // (hilo de la pasada) // [MT-FOTO]
	if (g_foto_seg_draws == 0) { // [MT-FOTO]
		if (!reabre) g_foto_hilo->Descarta(); // [MT-FOTO]
		return; // [MT-FOTO]
	} // [MT-FOTO]
	auto& m = Mt::EntradaPm4::M(); // [MT-FOTO]
	m.Suma(m.t_segmentos), m.Suma(m.t_seg_draws, g_foto_seg_draws); // [MT-FOTO]
	if (g_foto_seg_draws > m.t_seg_max.load(std::memory_order_relaxed)) m.t_seg_max.store(g_foto_seg_draws, std::memory_order_relaxed); // [MT-FOTO]
	g_foto_segs.push_back(g_foto_hilo->Cierra(g_foto_seg_orden++)); // [MT-FOTO]
	g_foto_seg_draws = 0; // [MT-FOTO]
	if (reabre) Mt::ExtractorKyty::MideDeFotoNuevaDcb(), g_foto_hilo->Abre(&Mt::ExtractorKyty::MideLayouts(), FotoMtCompletado()); // [MT-FOTO]
} // [MT-FOTO]
static const Mt::SondeoKyty::Cache& FotoMtSondeo(RenderContext& r) { // (punteros a las caches: fijos toda la partida) // [MT-FOTO]
	static const Mt::SondeoKyty::Cache c {&r.GetBufferCache(), &r.GetTextureCache(), &r.GetPipelineCache(), &r.GetGpuResources()}; // [MT-FOTO]
	return c; // [MT-FOTO]
} // [MT-FOTO]
static Mt::ExtractorKyty::Modos g_foto_modos; // (hilo de render en FotoMtEmpieza, antes de `pedido`; la pasada lo lee despues) // [MT-FOTO]
// (hitos 3 y 4 de 3c, docs §35, mt/reparto.h) Con KYTY_MT_EJECUTA=1: la pasada (Kyty.Foto) solo hace las fotos y las agrupa en // [MT-EJECUTA]
// tramos; KYTY_MT_HILOS hilos T (Kyty.T<i>, cada uno con sus Pools, su anillo y su Hilo) graban los tramos en paralelo. La // [MT-EJECUTA]
// serie nunca espera: usa un tramo solo si ya estaba hecho al llegar a su primera draw. La pasada lee una COPIA de la DCB // [MT-EJECUTA]
// (si es copiable): el render no espera a la pasada al acabar la DCB (FotoMtTermina) ni al empezar la siguiente (sin fotos). // [MT-EJECUTA]
static Mt::Reparto::Cola* g_rep = nullptr; // (creada en el hilo de render, una vez; vive toda la partida) // [MT-EJECUTA]
static uint32_t           g_rep_hilos = 0; // [MT-EJECUTA]
static Mt::Reparto::Copia g_rep_copia; // (la escribe el render al lanzar la pasada; la lee la pasada y los T hasta `lista`) // [MT-EJECUTA]
static std::atomic<uint32_t> g_rep_salidos {0}; // [MT-EJECUTA]
static GpuResourceManager* g_rep_gr = nullptr; // (int-weave) los recursos de la serie, para Copia::Toma [MT-EJECUTA]
static bool FotoMtTablaCopiable(uint64_t dir, uint32_t bytes); // [MT-EJECUTA]
static uint64_t g_rep_draws_foto = 0, g_rep_draws_tramo = 0; // (int-tramos) draws de la serie con foto / con tramo [MT-EJECUTA]
static thread_local bool t_etiqueta_hecha = false; // (int-tramos) FotoMtEtiqueta la trato: el FotoMtTermina que la sigue no hace nada [MT-EJECUTA]
static uint64_t g_seg_ciclos[3] {}, g_seg_n = 0; // (int-tramos 3) por segmento ejecutado: prevalidar (datos+prevalida+union), IgualEntre, ejecutar (EjecutaEnFlujo) [MT-EJECUTA]
static uint64_t g_rep_etiquetas = 0; // (int-tramos) etiquetas a mitad de DCB que ya no acaban la pasada [MT-EJECUTA]
static bool g_rep_etiqueta_fin = std::getenv("KYTY_MT_ETIQUETA_FIN") != nullptr; // (int-tramos) =1: como antes (la etiqueta acaba la pasada), para comparar [MT-EJECUTA]
static uint64_t g_rep_tabla_seg = 0; // (int-tramos, hilo de render) segmentos devueltos por una tabla cambiada dentro [MT-EJECUTA]
static bool g_rep_tabla_mal = false; // (int-weave, hilo de render) una tabla indirecta cambio desde la copia: el resto de la DCB sin T [MT-EJECUTA]
static uint64_t g_rep_tablas_ok = 0, g_rep_tablas_mal = 0, g_rep_sin_pasada = 0; // [MT-EJECUTA]
// (int-weave) Una tabla de registros indirectos se puede fotografiar al copiar la DCB: mapeada y sin bytes de la GPU. [MT-EJECUTA]
static bool FotoMtTablaCopiable(uint64_t dir, uint32_t bytes) { // [MT-EJECUTA]
	if (g_rep_gr == nullptr || !g_rep_gr->IsMapped(dir, bytes)) return false; // [MT-EJECUTA]
	return !g_rep_gr->GetTextureCache().IsRegionGpuModified(dir, bytes) && !g_rep_gr->GetBufferCache().HasGpuDirtyBytes(dir, bytes); // [MT-EJECUTA]
} // [MT-EJECUTA]
// (int-weave, hilo de render) La serie en una tabla de registros indirectos fotografiada al copiar: si la memoria cambio, // [MT-EJECUTA]
// nada de T vale desde aqui en esta DCB (la pasada corto el tramo en este paquete: lo anterior no lo leyo). // [MT-EJECUTA]
static void FotoMtTablaSerie(const uint32_t* packet, uint32_t opcode) { // [MT-EJECUTA]
	if (opcode != Pm4::IT_SET_SH_REG_INDIRECT && opcode != Pm4::IT_SET_UCONFIG_REG_INDIRECT && opcode != Pm4::IT_SET_CONTEXT_REG_INDIRECT) return; // [MT-EJECUTA]
	if (g_rep_tabla_mal || g_rep_copia.inst.empty()) return; // [MT-EJECUTA]
	if (g_rep_copia.Igual(packet)) return void(++g_rep_tablas_ok); // [MT-EJECUTA]
	g_rep_tabla_mal = true, ++g_rep_tablas_mal; // [MT-EJECUTA]
} // [MT-EJECUTA]
struct FotoMtRepT { // (por hilo T) // [MT-EJECUTA]
	Mt::GrabacionKyty::Hilo*                        hilo = nullptr; // [MT-EJECUTA]
	std::vector<Mt::GrabacionKyty::SegmentoKyty>     segs; // (cerrados en la DCB; el render los suelta al lanzar la siguiente) // [MT-EJECUTA]
	std::atomic<uint64_t>                           ns {0}, tramos {0}, draws {0}, grabadas {0}; // [MT-EJECUTA]
	std::atomic<uint32_t>                           en_k {UINT32_MAX}; // (int-tramos) foto de la draw que este T lee ahora (UINT32_MAX: ninguna) // [MT-EJECUTA]
}; // [MT-EJECUTA]
static FotoMtRepT* g_rep_t = nullptr; // [g_rep_hilos] // [MT-EJECUTA]
// (hito 6) Los segmentos de cada tramo (los escribe SOLO el hilo T que lo graba, antes de Termina/release; el render los lee // [MT-EJECUTA]
// cuando el tramo esta Tomado/acquire). Sin carrera con los vectores `segs` de los hilos (que el render no lee hasta `lista`). // [MT-EJECUTA]
static std::vector<Mt::GrabacionKyty::SegmentoKyty>* g_rep_tseg = nullptr; // [Mt::Reparto::TopeTramos] // [MT-EJECUTA]
static std::vector<uint64_t> g_rep_hechos; // (hilo de render) ordenes de segmentos ejecutados o soltados por el flujo: no se sueltan otra vez // [MT-EJECUTA]
static std::atomic<uint32_t> g_rep_en_draw {0}; // (hito 6, riesgo 3-4) hilos T dentro de una draw (leyendo memoria del juego) // [MT-EJECUTA]
static bool g_ej_cmp = false; // (hito 6) verificador: KYTY_MT_VERIFICA=1 con EJECUTA (sin el, ni la foto ni la firma se comparan) // [MT-EJECUTA]
static uint64_t g_ej_motivo[static_cast<size_t>(Mt::EjecutaSeg::Motivo::Num)] {}, g_ej_draws_ej = 0, g_ej_ns = 0, g_ej_draws_serie = 0; // [MT-EJECUTA]
// Contadores del render (hilo de render) // [MT-EJECUTA]
static uint64_t g_emp_tramos = 0, g_emp_draws = 0, g_emp_ns = 0; // (int-weave-t, §40) tramos en empalme, draws usadas por empalme, espera <= 20 us // [MT-EJECUTA]
static uint64_t g_emp_seg = 0; // (hilo de render) seg (+1) de la ultima draw aceptada por empalme // [MT-EJECUTA]
static uint64_t g_rep_a_tiempo = 0, g_rep_tarde = 0, g_rep_draws_a_tiempo = 0, g_rep_draws_serie = 0, g_rep_serie_k = 0; // [MT-EJECUTA]
static uint64_t g_rep_dcb_copiada = 0, g_rep_dcb_espera = 0, g_rep_dcb_ocupada = 0, g_rep_t_tarde = 0; // [MT-EJECUTA]
// (16/12) Gancho de copia lineal (KYTY_DS_LINEAR_COPY_HOOK=1, encendido en Demon's Souls): la SERIE hace la copia en el // [MT-EJECUTA]
// anuncio y salta los paquetes del juego (0x63 + user data + dispatch). La pasada corta el tramo en el anuncio (nada de T // [MT-EJECUTA]
// puede quedar a los dos lados de la copia) y, si esta sellado, salta esos paquetes igual que la serie: el 0x63 leeria // [MT-EJECUTA]
// memoria del juego y solo tocan registros de compute (las draws no los leen: FotoMtIgualClase 1). // [MT-EJECUTA]
static bool FotoMtEsGancho(const uint32_t* packet) { return packet[0] == DsLinearCopyHook::Header && packet[1] == DsLinearCopyHook::Magic0 && packet[2] == DsLinearCopyHook::Magic1; } // [MT-EJECUTA]
static uint32_t FotoMtGanchoOpaco(const uint32_t* packet, size_t quedan) { // (Reparto::Copia::Toma y la pasada) [MT-EJECUTA]
	if (DsLinearCopyHook::Mode() != 1 || quedan < DsLinearCopyHook::PacketDwords || !FotoMtEsGancho(packet)) return 0; // [MT-EJECUTA]
	const auto q = static_cast<uint32_t>(std::min<size_t>(quedan, 0xffffffffu)); // [MT-EJECUTA]
	return DsLinearCopyHook::IsSealed(packet, q) ? DsLinearCopyHook::PacketDwords + packet[DsLinearCopyHook::SpanWord] : 0; // [MT-EJECUTA]
} // [MT-EJECUTA]
static std::atomic<uint64_t> g_rep_corte_op[Mt::CorteT::NumIndices] {}; // (§40) cortes REALES (clase d) por paquete (Mt::CorteT::Indice); la pasada escribe // [MT-EJECUTA]
static std::atomic<uint64_t> g_rep_evita_op[Mt::CorteT::NumIndices] {}; // (int-tramos) cortes EVITADOS (clases a, b, c que antes cortaban) por paquete // [MT-EJECUTA]
static std::atomic<uint64_t> g_rep_partes {0}; // (int-tramos) particiones de segmento pedidas (clase c dentro de un tramo) // [MT-EJECUTA]
static bool g_rep_parte_pend = false; // (int-tramos, hilo de la pasada) hubo un paquete de clase Orden desde la ultima draw del tramo abierto // [MT-EJECUTA]
static uint64_t g_rep_rechazo[0x101] {}; // (16/12) DCB no copiables por el opcode que lo impidio (hilo de render) [MT-EJECUTA]
// (int-tramos) Clase del paquete (mt/corteT.h) con lo que solo Kyty sabe de los NOP. // [MT-EJECUTA]
static Mt::CorteT::Nop FotoMtNop(const uint32_t* packet, uint32_t opcode) { // [MT-EJECUTA]
	Mt::CorteT::Nop n; // [MT-EJECUTA]
	if (opcode != Pm4::IT_NOP) return n; // [MT-EJECUTA]
	n.r      = KYTY_PM4_R(packet[0]); // [MT-EJECUTA]
	n.gancho = FotoMtEsGancho(packet); // [MT-EJECUTA]
	const uint32_t len = KYTY_PM4_LEN(packet[0]); // [MT-EJECUTA]
	n.port2    = Port2::IsMarker(packet, len); // [MT-EJECUTA]
	n.marca_ds = DsCensoEscena::IsMark(packet, len) || DsNativoSombras::IsMark(packet, len) || DsNativoSombras::IsNatMark(packet, len); // [MT-EJECUTA]
	if (n.r == Pm4::R_ZERO && len >= 2 && (packet[1] & 0xffff0000u) == 0x68750000u) n.hu = static_cast<int32_t>(packet[1] & 0xfffu); // (CpOpMarker) [MT-EJECUTA]
	return n; // [MT-EJECUTA]
} // [MT-EJECUTA]
static void FotoMtPasadaCorta(const uint32_t* packet, uint32_t opcode) { // (hilo de la pasada) [MT-EJECUTA]
	if (g_rep == nullptr) return; // [MT-EJECUTA]
	const auto clase = Pm4ClassOf(opcode); // [MT-EJECUTA]
	if (clase == LiveCensus::Pm4Draw || clase == LiveCensus::Pm4Dispatch) return; // (FotoMtPaso) [MT-EJECUTA]
	const auto n   = FotoMtNop(packet, opcode); // [MT-EJECUTA]
	const auto c   = Mt::CorteT::Clasifica(opcode, n); // [MT-EJECUTA]
	const auto idx = Mt::CorteT::Indice(opcode, n); // [MT-EJECUTA]
	const bool antes = n.gancho || FotoMtCortaPaquete(packet, opcode); // (la regla de 17311ad65: para contar lo evitado) [MT-EJECUTA]
	if (c == Mt::CorteT::Clase::Corte) { // [MT-EJECUTA]
		g_rep->Cierra(), g_rep_parte_pend = false; // [MT-EJECUTA]
		Mt::ExtractorKyty::CuentaCorteT(n.gancho ? Mt::CorteT::Razon::Gancho : Mt::CorteT::Razon::Paquete); // [MT-EJECUTA]
		g_rep_corte_op[idx].fetch_add(1, std::memory_order_relaxed); // [MT-EJECUTA]
		return; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	if (c == Mt::CorteT::Clase::Orden) g_rep_parte_pend = true; // (la draw siguiente del tramo abre segmento nuevo: Foto::parte) [MT-EJECUTA]
	if (antes) g_rep_evita_op[idx].fetch_add(1, std::memory_order_relaxed); // [MT-EJECUTA]
} // [MT-EJECUTA]
static bool FotoMtEjSinCmp() { return !g_ej_cmp; } // [MT-EJECUTA]
static uint32_t FotoMtHilosT() { // [MT-EJECUTA]
	const char*    v = std::getenv("KYTY_MT_HILOS"); // [MT-EJECUTA]
	const uint32_t n = v != nullptr && std::atoi(v) > 0 ? static_cast<uint32_t>(std::atoi(v)) : Mt::Reparto::HilosPorDefecto(std::thread::hardware_concurrency()); // [MT-EJECUTA]
	return std::min<uint32_t>(n, Mt::ExtractorKyty::MaxHilosT); // [MT-EJECUTA]
} // [MT-EJECUTA]
// (hilo T) Graba un tramo: sus draws en uno o varios segmentos (una draw que no se graba parte el segmento). Escribe en cada // [MT-EJECUTA]
// foto grabada/seg/datos ANTES de Termina (release): la serie las lee solo si el tramo quedo Tomado (acquire). // [MT-EJECUTA]
static void FotoMtGrabaTramo(RenderContext& r, uint32_t t, FotoMtRepT& me) { // [MT-EJECUTA]
	auto&          p   = *g_foto_mt; // [MT-EJECUTA]
	const auto&    tr  = (*g_rep)[t]; // [MT-EJECUTA]
	auto&          m   = Mt::EntradaPm4::M(); // [MT-EJECUTA]
	auto&          h   = *me.hilo; // [MT-EJECUTA]
	uint64_t       local = 0, en_seg = 0; // [MT-EJECUTA]
	uint32_t       nsegs = 0; // (§40) subsegmentos cerrados del tramo (Listas) [MT-EJECUTA]
	const auto     seg_id = [&] { return (uint64_t {t} << 16u) | local; }; // [MT-EJECUTA]
	const auto     cierra = [&](bool reabre) { // [MT-EJECUTA]
		if (en_seg == 0) { // [MT-EJECUTA]
			if (!reabre) h.Descarta(); // [MT-EJECUTA]
			return; // [MT-EJECUTA]
		} // [MT-EJECUTA]
		m.Suma(m.t_segmentos), m.Suma(m.t_seg_draws, en_seg); // [MT-EJECUTA]
		me.segs.push_back(h.Cierra(seg_id())); // [MT-EJECUTA]
		g_rep_tseg[t].push_back(me.segs.back()); // (hito 6: los del tramo, para EjecutaSegmento) [MT-EJECUTA]
		++local, en_seg = 0, ++nsegs; // [MT-EJECUTA]
		if (reabre) Mt::ExtractorKyty::MideDeFotoNuevaDcb(), h.Abre(&Mt::ExtractorKyty::MideLayouts(), FotoMtCompletado()); // [MT-EJECUTA]
	}; // [MT-EJECUTA]
	g_rep_tseg[t].clear(); // [MT-EJECUTA]
	g_rep_tseg[t].reserve(Mt::Reparto::DrawsTramo + 1); // (§40: la serie lee [0, Nsegs) en empalme: sin realojar nunca) // [MT-EJECUTA]
	Mt::ExtractorKyty::MideDeFotoNuevaDcb(); // [MT-EJECUTA]
	h.Abre(&Mt::ExtractorKyty::MideLayouts(), FotoMtCompletado()); // [MT-EJECUTA]
	for (uint32_t k = tr.primera; k < tr.primera + tr.n && !p.abortar.load(std::memory_order_acquire); ++k) { // (la serie acabo la DCB: no se graba mas) [MT-EJECUTA]
		auto&                  f = *p.fotos[k]; // [MT-EJECUTA]
		const auto&            fe = p.por_delta ? FotoMtLector().En(p.delta, k) : f.e; // (int-weave-c, §40) [MT-EJECUTA]
		Mt::EntradaPm4::Estado es {fe.index_type_and_size, fe.num_instances, fe.index_base_addr, fe.draw_indirect_args_base_addr}; // [MT-EJECUTA]
		Mt::Extractor::Entrada en; // [MT-EJECUTA]
		f.grabada = false, f.datos = Mt::DatosDraw::Ninguno; // [MT-EJECUTA]
		g_salto_ind[k].grabada = 0; // (int-weave2-a: el indice compacto de la serie) [MT-EJECUTA]
		m.Suma(m.draws), m.Suma(m.medidas); // [MT-EJECUTA]
		uint32_t mot = 1, grabado = 1; // [MT-EJECUTA]
		if (f.parte && k > tr.primera) cierra(true), g_rep->Listas(t, k - tr.primera, nsegs); // (int-tramos) la serie hace un paquete Orden antes de esta draw: segmento nuevo // [MT-EJECUTA]
		if (!g_rep->Sigue(t, k)) break; // (hito 6 / §40: Tarde, o en empalme la serie ya llego a esta draw) [MT-EJECUTA]
		// (hito 6, riesgo 3-4) Dentro de la draw (sondeo/SRT leen memoria del juego) solo si la serie no acabo la DCB: FotoMtTermina // [MT-EJECUTA]
		// pone `abortar` y espera a que ningun T siga dentro de una draw (seq_cst a los dos lados: Dekker). [MT-EJECUTA]
		// (int-tramos) Y, en una etiqueta a mitad de la DCB (FotoMtEtiqueta), la serie espera a que ningun T este dentro de una // [MT-EJECUTA]
		// draw que ella ya paso (en_k < su posicion); T vuelve a mirar Sigue (posicion publicada por la serie) tras anunciarse. [MT-EJECUTA]
		me.en_k.store(k, std::memory_order_seq_cst); // [MT-EJECUTA]
		g_rep_en_draw.fetch_add(1, std::memory_order_seq_cst); // [MT-EJECUTA]
		struct Sale { std::atomic<uint32_t>& k; ~Sale() { k.store(UINT32_MAX, std::memory_order_seq_cst), g_rep_en_draw.fetch_sub(1, std::memory_order_seq_cst); } } sale {me.en_k}; // [MT-EJECUTA]
		if (p.abortar.load(std::memory_order_seq_cst)) break; // [MT-EJECUTA]
		std::atomic_thread_fence(std::memory_order_seq_cst); // (Dekker con FotoMtEtiqueta: en_k antes de mirar la posicion) [MT-EJECUTA]
		if (!g_rep->Sigue(t, k)) break; // [MT-EJECUTA]
		if (f.pkt != nullptr && Mt::EntradaPm4::Decodifica(f.pkt, es, en) == Mt::EntradaPm4::Bien) { // [MT-EJECUTA]
			bool ind = false; // [MT-EJECUTA]
			Mt::ExtractorKyty::FijaPaquete(f.paquete, seg_id(), f.pkt); // [MT-EJECUTA]
			Mt::ExtractorKyty::FijaEpocas(TexMt::g_epoca.load(std::memory_order_seq_cst), r.GetTextureCache().ImageMtEpoch()); // (hito 6: antes de buscar nada) [MT-EJECUTA]
			mot = Mt::ExtractorKyty::MideDeFoto({&fe.ctx, &fe.ucfg, &fe.sh}, g_foto_modos, r.GetGraphics(), r.GetRenderExecutor(), // [MT-EJECUTA]
			                                    r.GetPipelineCache(), en, fe.index_buffer_size, Mt::EntradaPm4::PasoIndirecto(f.pkt), ind, // [MT-EJECUTA]
			                                    &FotoMtSondeo(r), h.Abierto() ? &h : nullptr, &grabado, Mt::EntradaPm4::CuentaIndirecta(f.pkt)); // [MT-EJECUTA]
			if (mot == 0) m.Suma(m.grabables); // [MT-EJECUTA]
			else if (mot != 255) m.Suma(m.motivo[std::min<uint32_t>(mot, Mt::EntradaPm4::Medida::MaxMotivos - 1)]); // [MT-EJECUTA]
			else m.Suma(m.seccion_llena); // [MT-EJECUTA]
			if (mot == 0 && grabado != 0) m.Suma(m.graba_corte[std::min<uint32_t>(grabado, 299)]); // [MT-EJECUTA]
		} // [MT-EJECUTA]
		if (mot == 0 && grabado == 0) { // [MT-EJECUTA]
			f.grabada = true, f.seg = seg_id(), f.datos = Mt::ExtractorKyty::UltimosDatos(), ++en_seg; // [MT-EJECUTA]
			g_salto_ind[k].grabada = 1; // (int-weave2-a) [MT-EJECUTA]
			m.Suma(m.grabadas), me.grabadas.fetch_add(1, std::memory_order_relaxed); // [MT-EJECUTA]
			if (en_seg >= Mt::Reparto::SubsegDraws) cierra(true), g_rep->Listas(t, k + 1 - tr.primera, nsegs); // (§40: subsegmento de K draws, publicado) [MT-EJECUTA]
		} else { // [MT-EJECUTA]
			cierra(true); // [MT-EJECUTA]
			g_rep->Listas(t, k + 1 - tr.primera, nsegs); // (§40: hasta esta draw, no grabada, todo definitivo) [MT-EJECUTA]
		} // [MT-EJECUTA]
	} // [MT-EJECUTA]
	cierra(false); // [MT-EJECUTA]
	g_rep->Listas(t, tr.n, nsegs); // (§40) [MT-EJECUTA]
	me.draws.fetch_add(tr.n, std::memory_order_relaxed), me.tramos.fetch_add(1, std::memory_order_relaxed); // [MT-EJECUTA]
} // [MT-EJECUTA]
// (hilo de render, una vez, en lugar de FotoMtCreaHilo) Los hilos T. // [MT-EJECUTA]
static void FotoMtCreaReparto(RenderContext& r) { // [MT-EJECUTA]
	if (g_rep != nullptr) return; // [MT-EJECUTA]
	g_foto_master = &r.GetCommandScheduler().GetMasterSemaphore(); // [MT-EJECUTA]
	g_rep_hilos   = std::max<uint32_t>(1, FotoMtHilosT()); // [MT-EJECUTA]
	g_rep         = new Mt::Reparto::Cola(); // [MT-EJECUTA]
	g_rep_t       = new FotoMtRepT[g_rep_hilos]; // [MT-EJECUTA]
	g_rep_tseg    = new std::vector<Mt::GrabacionKyty::SegmentoKyty>[Mt::Reparto::TopeTramos]; // (sin liberar, como g_rep_t) [MT-EJECUTA]
	g_salto_reg   = new FotoMtRegSalto(), g_salto_ind = new Mt::Salto::Ind[Mt::Foto::TopeFotos]; // (int-weave2-a; sin liberar, como g_rep_t: los hilos los leen hasta el cierre) [MT-EJECUTA]
	const uint64_t anillo_mb = g_rep_hilos > 1 ? 16u : 32u; // [MT-EJECUTA]
	for (uint32_t i = 0; i < g_rep_hilos; ++i) { // [MT-EJECUTA]
		auto* pools  = new MhSecondaries::Pools(r.GetGraphics().device, r.GetGraphics().queue_family); // (sin liberar: como g_foto_hilo) // [MT-EJECUTA]
		auto* anillo = new StreamBuffer(r.GetGraphics(), r.GetCommandScheduler(), MemoryUsage::Upload, anillo_mb << 20u); // [MT-EJECUTA]
		g_rep_t[i].hilo = new Mt::GrabacionKyty::Hilo(r, *pools, 0, *anillo); // [MT-EJECUTA]
	} // [MT-EJECUTA]
	for (uint32_t i = 0; i < g_rep_hilos; ++i) // [MT-EJECUTA]
		std::thread([&r, i] { // [MT-EJECUTA]
			char nombre[32]; // [MT-EJECUTA]
			std::snprintf(nombre, sizeof nombre, "Kyty.T%u", i); // [MT-EJECUTA]
			LocalPlatform::SetThreadName(nombre); // [MT-EJECUTA]
			Tej::t_no_predict = true; // [MT-EJECUTA]
			Mt::ExtractorKyty::DatosHilo(i + 1); // [MT-EJECUTA]
			auto&    me    = g_rep_t[i]; // [MT-EJECUTA]
			uint64_t visto = 0; // [MT-EJECUTA]
			for (;;) { // [MT-EJECUTA]
				visto = g_rep->EsperaDcb(visto, g_foto_mt->parar); // [MT-EJECUTA]
				if (visto == 0) break; // [MT-EJECUTA]
				const auto w0 = std::chrono::steady_clock::now(); // [MT-EJECUTA]
				Mt::ExtractorKyty::DatosNuevaDcb(); // [MT-EJECUTA]
				BcMh::ReadSection ebr; // (revision 3b-2, 2: VB/IB, V# y args no se destruyen mientras se graba la DCB) // [MT-EJECUTA]
				for (uint32_t t; (t = g_rep->Toma()) != Mt::Reparto::Ninguno;) { // [MT-EJECUTA]
					if (g_foto_mt->abortar.load(std::memory_order_acquire) || !g_rep->Empieza(t, i)) continue; // (la serie ya paso por el: ni se graba) // [MT-EJECUTA]
					FotoMtGrabaTramo(r, t, me); // [MT-EJECUTA]
					(void)g_rep->Termina(t); // (false: llego tarde; sus segmentos se sueltan con los demas) // [MT-EJECUTA]
				} // [MT-EJECUTA]
				me.ns.fetch_add(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - w0).count()), std::memory_order_relaxed); // [MT-EJECUTA]
			} // [MT-EJECUTA]
			g_rep_salidos.fetch_add(1, std::memory_order_release); // [MT-EJECUTA]
			g_rep_salidos.notify_all(); // [MT-EJECUTA]
		}).detach(); // [MT-EJECUTA]
	std::printf("[mt-3a] KYTY_MT_EJECUTA=1: %u hilos T graban los tramos de la pasada en paralelo (KYTY_MT_HILOS; anillo %llu MiB cada uno); la serie no espera\n", // [MT-EJECUTA]
	            g_rep_hilos, static_cast<unsigned long long>(anillo_mb)); // [MT-EJECUTA]
	std::fflush(stdout); // [MT-EJECUTA]
} // [MT-EJECUTA]
// (hilo de render) La serie llega a la foto `i` (una draw): true si T la grabo en un tramo que llego a tiempo. // [MT-EJECUTA]
static bool FotoMtGrabadaSerie(Mt::Foto::Pasada& p, size_t i) { // [MT-EJECUTA]
	if (g_rep == nullptr) return p.fotos[i]->grabada; // [MT-EJECUTA]
	const auto& f = *p.fotos[i]; // [MT-EJECUTA]
	++g_rep_draws_foto, g_rep_draws_tramo += f.tramo != Mt::Reparto::Ninguno; // [MT-EJECUTA]
	if (f.tramo == Mt::Reparto::Ninguno) return false; // [MT-EJECUTA]
	// (int-weave: tabla cambiada: lo que queda, la serie) salvo una draw de un segmento YA ejecutado (int-tramos: las tablas de // [MT-EJECUTA]
	// dentro se compararon antes; desmarcarla la dibujaria dos veces) [MT-EJECUTA]
	if (g_rep_tabla_mal && !(f.grabada && Mt::Ejecuta::t.ult == f.seg + 1 && Mt::Ejecuta::t.devuelto != f.seg + 1)) return false; // [MT-EJECUTA]
	bool       nuevo = false; // [MT-EJECUTA]
	const auto ahora = []() -> uint64_t { return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }; // [MT-EJECUTA]
	const auto& tr   = (*g_rep)[f.tramo]; // [MT-EJECUTA]
	const bool ok    = g_rep->Reclama(f.tramo, tr.primera == i, &nuevo, false, /*espera (§40)*/ true, +ahora, &g_emp_ns); // [MT-EJECUTA]
	if (nuevo) ++(ok ? g_rep_a_tiempo : g_rep_tarde); // [MT-EJECUTA]
	if (ok) return f.grabada; // [MT-EJECUTA]
	if (g_rep->EstadoDe(f.tramo) != Mt::Reparto::Empalme) return false; // [MT-EJECUTA]
	// (§40, empalme) Solo lo ya definitivo al llegar (Llega: Dekker con Listas) y solo segmentos enteros: la draw es la primera de su // [MT-EJECUTA]
	// segmento o la anterior (del mismo segmento) ya se acepto. Nada por encima de `listas` se lee (el T aun lo escribe). // [MT-EJECUTA]
	if (nuevo) ++g_emp_tramos, g_emp_seg = 0; // [MT-EJECUTA]
	const uint32_t L = g_rep->Llega(f.tramo, static_cast<uint32_t>(i)); // [MT-EJECUTA]
	const uint32_t rel = static_cast<uint32_t>(i - tr.primera); // [MT-EJECUTA]
	if (rel >= L) return false; // (por encima de `listas`: ni se lee la foto) [MT-EJECUTA]
	const bool primera_seg = rel == 0 || !p.fotos[i - 1]->grabada || p.fotos[i - 1]->seg != f.seg; // [MT-EJECUTA]
	if (!Mt::Reparto::AceptaEmpalme(L, rel, f.grabada, f.seg, primera_seg, g_emp_seg)) return false; // [MT-EJECUTA]
	++g_emp_draws; // [MT-EJECUTA]
	return true; // [MT-EJECUTA]
} // [MT-EJECUTA]
// (hilo de render, `lista`) Una foto grabada por T de un tramo usado (para contar; sin carrera: Tomado = acquire). // [MT-EJECUTA]
static bool FotoMtGrabadaVista(const Mt::Foto::Foto& f) { // [MT-EJECUTA]
	if (g_rep == nullptr) return f.grabada; // [MT-EJECUTA]
	return f.tramo != Mt::Reparto::Ninguno && g_rep->EstadoDe(f.tramo) == Mt::Reparto::Tomado && f.grabada; // [MT-EJECUTA]
} // [MT-EJECUTA]
// (hito 6 de 3c, docs §36, mt/ejecutaSeg.h) La politica Kyty de EjecutaSegmento: el segmento de T cuya primera draw es la foto // [MT-EJECUTA]
// `i`, prevalidado entero con los datos propios de cada draw y ejecutado en el primario (EjecutaEnFlujo) o devuelto entero. // [MT-EJECUTA]
struct FotoMtSegKyty { // [MT-EJECUTA]
	RenderContext&                          r; // [MT-EJECUTA]
	CommandScheduler&                       sch; // [MT-EJECUTA]
	CommandBuffer&                          prim; // [MT-EJECUTA]
	Mt::Foto::Pasada&                       p; // [MT-EJECUTA]
	Mt::GrabacionKyty::SegmentoKyty*        seg = nullptr; // [MT-EJECUTA]
	std::vector<size_t>                     fotos; // [MT-EJECUTA]
	TexMt::Seccion                          sec; // (I-c: abierta durante la union y el Execute) [MT-EJECUTA]
	Mt::GrabacionKyty::Union                u; // [MT-EJECUTA]
	std::vector<Mt::PrevalidaKyty::Lectura> lect; // [MT-EJECUTA]
	std::vector<Mt::PrevalidaKyty::Adjunto> adj; // [MT-EJECUTA]
	bool                                    soltado = false; // (el flujo lo descarto y lo solto) [MT-EJECUTA]
	[[nodiscard]] size_t Draws() const { return fotos.size(); } // [MT-EJECUTA]
	[[nodiscard]] const Mt::ExtractorKyty::DatosKyty* D(size_t d) const { return Mt::ExtractorKyty::Datos(p.fotos[fotos[d]]->datos); } // [MT-EJECUTA]
	[[nodiscard]] Mt::EjecutaSeg::Motivo Datos(size_t d, bool mira_retiro, bool mira_xpr) { // [MT-EJECUTA]
		using M = Mt::EjecutaSeg::Motivo; // [MT-EJECUTA]
		const auto& f   = *p.fotos[fotos[d]]; // [MT-EJECUTA]
		const auto* dat = D(d); // [MT-EJECUTA]
		if (dat == nullptr || dat->paquete != f.paquete || dat->seg != f.seg || dat->epoca_flips != Mt::Flips::Epoca()) return M::DatosMal; // [MT-EJECUTA]
		const uint32_t cab = f.pkt != nullptr ? f.pkt[0] : f.paquete[0]; // (la copia de la DCB: la direccion original puede estar reescrita) [MT-EJECUTA]
		if (mira_xpr && (Mt::CorteT::XprCandidata(cab) || Mt::CorteT::RunCandidata(cab))) return M::XprRun; // (hito 5: las trata la serie) [MT-EJECUTA]
		if (mira_retiro && dat->epoca_retiro != TexMt::g_epoca.load(std::memory_order_seq_cst)) return M::Retiro; // [MT-EJECUTA]
		auto& tc = r.GetTextureCache(); // [MT-EJECUTA]
		if (dat->epoca_imagenes != tc.ImageMtEpoch() || dat->extra.ids.size() != dat->usos.size() || dat->extra.destinos.size() > dat->usos.size()) return M::Imagenes; // [MT-EJECUTA]
		for (size_t k = 0; k < dat->usos.size(); ++k) { // (identidad: el mismo objeto con el mismo serial) [MT-EJECUTA]
			const Image* im = tc.TryGetImage(dat->extra.ids[k]); // [MT-EJECUTA]
			if (im == nullptr || im->serial != dat->usos[k].serial) return M::Imagenes; // [MT-EJECUTA]
		} // [MT-EJECUTA]
		return M::Ninguno; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	[[nodiscard]] Mt::EjecutaSeg::Motivo Prevalida(size_t d, std::vector<Mt::EjecutaSeg::UsoDraw>& usos, bool& indirecta) { // [MT-EJECUTA]
		using M = Mt::EjecutaSeg::Motivo; // [MT-EJECUTA]
		const auto* dat = D(d); // [MT-EJECUTA]
		auto&       tc  = r.GetTextureCache(); // [MT-EJECUTA]
		lect.clear(), adj.clear(); // [MT-EJECUTA]
		if (!dat->extra.copias.empty() && !Mt::CopiaKyty::Valida(r.GetBufferCache(), dat->extra.copias)) return M::Bufer; // (int-cachet §41: copias de T) [MT-EJECUTA]
		size_t args = SIZE_MAX; // [MT-EJECUTA]
		for (const auto& g: dat->rangos) { // [MT-EJECUTA]
			if (g.clase == Mt::DatosDraw::Clase::Args) args = lect.size(), indirecta = true; // [MT-EJECUTA]
			lect.push_back({g.dir, g.tam, g.escribe}); // [MT-EJECUTA]
		} // [MT-EJECUTA]
		for (size_t k = 0; k < dat->extra.destinos.size(); ++k) { // (colores y profundidad: los primeros usos) [MT-EJECUTA]
			const auto& v = dat->extra.destinos[k].view_info; // [MT-EJECUTA]
			adj.push_back({tc.TryGetImage(dat->extra.ids[k]), ImageSubresourceRange {v.base_level, v.level_count, v.base_layer, v.layer_count}, // [MT-EJECUTA]
			               static_cast<vk::ImageLayout>(dat->usos[k].layout), vk::AccessFlags2(static_cast<VkAccessFlags2>(dat->usos[k].acceso)), // [MT-EJECUTA]
			               &dat->extra.destinos[k]}); // [MT-EJECUTA]
		} // [MT-EJECUTA]
		// (la consulta no cambia los PreparedBindings: TransitaTexturasCommit con apunta = false solo pregunta) [MT-EJECUTA]
		PreparedBindings* const pb[2] {const_cast<PreparedBindings*>(&dat->v), const_cast<PreparedBindings*>(&dat->px)}; // [MT-EJECUTA]
		const Mt::PrevalidaKyty::Entrada e {false, lect, adj, std::span<PreparedBindings* const>(pb, dat->ps ? 2u : 1u)}; // [MT-EJECUTA]
		Mt::BackendMt::Prevalidacion pv; // [MT-EJECUTA]
		{ // [MT-EJECUTA]
			Mt::Prohibido::Ambito amb; // [MT-EJECUTA]
			Mt::PrevalidaKyty::Prevalida(r.GetRenderExecutor(), r.GetBufferCache(), tc, e, pv); // [MT-EJECUTA]
			if (amb.necesita() || pv.termina) { // (el nucleo para en el primer punto: lo hecho dice donde) [MT-EJECUTA]
				const size_t hechos = pv.usos.size(); // [MT-EJECUTA]
				if (hechos < lect.size()) return hechos == args ? M::Indirecta : M::Bufer; // [MT-EJECUTA]
				return hechos < lect.size() + adj.size() ? M::Adjunto : M::Textura; // [MT-EJECUTA]
			} // [MT-EJECUTA]
		} // [MT-EJECUTA]
		for (const auto& x: pv.usos) usos.push_back({x.id, x.asegurado, x.adjunto, d}); // [MT-EJECUTA]
		return M::Ninguno; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	[[nodiscard]] Mt::EjecutaSeg::Motivo Union() { // [MT-EJECUTA]
		u.seccion = &sec, u.prevalidado = true; // [MT-EJECUTA]
		u.materializado = true; // (la materializacion de cada draw es la de la serie en su sitio; la prevalidacion probo que no graba) [MT-EJECUTA]
		u.globales      = Mt::GrabacionKyty::GlobalesActuales(r.GetBufferCache()); // [MT-EJECUTA]
		if (Mt::GrabacionKyty::CompruebaUnion(u, true, true) != Mt::GrabacionKyty::FalloUnion::Ninguno) return Mt::EjecutaSeg::Motivo::Union; // [MT-EJECUTA]
		return Mt::GrabacionKyty::SeDescartaria(prim, *seg, u) ? Mt::EjecutaSeg::Motivo::Descarte : Mt::EjecutaSeg::Motivo::Ninguno; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	[[nodiscard]] bool Ejecuta(bool barrera_indirecta) { // [MT-EJECUTA]
		Mt::GrabacionKyty::SegmentoKyty* lista[1] {seg}; // [MT-EJECUTA]
		std::function<void(size_t)> previas; // [MT-EJECUTA]
		if (barrera_indirecta) // (los argumentos que escribio un dispatch o una copia anterior, leidos por vkCmdDraw*Indirect del secundario) [MT-EJECUTA]
			previas = [this](size_t) { // [MT-EJECUTA]
				if (prim.IsRendering()) prim.EndRendering(); // (una barrera no va dentro de un pase) [MT-EJECUTA]
				vk::MemoryBarrier mb {}; // [MT-EJECUTA]
				mb.srcAccessMask = vk::AccessFlagBits::eShaderWrite | vk::AccessFlagBits::eTransferWrite; // [MT-EJECUTA]
				mb.dstAccessMask = vk::AccessFlagBits::eIndirectCommandRead; // [MT-EJECUTA]
				prim.Handle().pipelineBarrier(vk::PipelineStageFlagBits::eComputeShader | vk::PipelineStageFlagBits::eTransfer, // [MT-EJECUTA]
				                              vk::PipelineStageFlagBits::eDrawIndirect, {}, mb, {}, {}); // [MT-EJECUTA]
			}; // [MT-EJECUTA]
		const uint64_t e0 = __rdtsc(); // (int-tramos 3) [MT-EJECUTA]
		const bool ok = Mt::GrabacionKyty::EjecutaEnFlujo(prim, std::span<Mt::GrabacionKyty::SegmentoKyty* const>(lista, 1), sch.CurrentTick(), u, previas) == 1; // [MT-EJECUTA]
		g_seg_ciclos[2] += __rdtsc() - e0; // [MT-EJECUTA]
		soltado = !ok; // [MT-EJECUTA]
		return ok; // [MT-EJECUTA]
	} // [MT-EJECUTA]
}; // [MT-EJECUTA]
// (hilo de render, FotoMtPaso, en la primera draw de un segmento de T) true = ejecutado entero; false = nada ejecutado (la // [MT-EJECUTA]
// serie graba sus draws: Ejecuta::Devuelve). // [MT-EJECUTA]
static bool FotoMtEjecutaSegmento(RenderContext& r, CommandScheduler& sch, CommandBuffer& prim, Mt::Foto::Pasada& p, size_t i, size_t* ult = nullptr, bool* salta_ok = nullptr) { // [MT-EJECUTA]
	using M = Mt::EjecutaSeg::Motivo; // [MT-EJECUTA]
	const auto t0  = std::chrono::steady_clock::now(); // [MT-EJECUTA]
	const auto fin = [&](M m, size_t draws) { // [MT-EJECUTA]
		++g_ej_motivo[static_cast<size_t>(m)]; // [MT-EJECUTA]
		if (m == M::Ninguno) g_ej_draws_ej += draws; // [MT-EJECUTA]
		g_ej_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count()); // [MT-EJECUTA]
		return m == M::Ninguno; // [MT-EJECUTA]
	}; // [MT-EJECUTA]
	const auto& f0 = *p.fotos[i]; // [MT-EJECUTA]
	const uint8_t est = g_rep != nullptr && f0.tramo != Mt::Reparto::Ninguno ? g_rep->EstadoDe(f0.tramo) : Mt::Reparto::Tarde; // [MT-EJECUTA]
	if (est != Mt::Reparto::Tomado && est != Mt::Reparto::Empalme) return fin(M::NoTomado, 0); // [MT-EJECUTA]
	const auto& tr = (*g_rep)[f0.tramo]; // [MT-EJECUTA]
	// (§40) En empalme solo los subsegmentos ya cerrados [0, Nsegs) y las fotos por debajo de `listas` (Llega en FotoMtGrabadaSerie). // [MT-EJECUTA]
	const uint32_t lim  = est == Mt::Reparto::Tomado ? tr.n : tr.listas.load(std::memory_order_seq_cst); // [MT-EJECUTA]
	const uint32_t nseg = est == Mt::Reparto::Tomado ? static_cast<uint32_t>(g_rep_tseg[f0.tramo].size()) : g_rep->Nsegs(f0.tramo); // [MT-EJECUTA]
	FotoMtSegKyty k {r, sch, prim, p}; // [MT-EJECUTA]
	for (uint32_t s = 0; s < nseg && s < g_rep_tseg[f0.tramo].capacity(); ++s) // [MT-EJECUTA]
		if (g_rep_tseg[f0.tramo].data()[s].sec.order == f0.seg) k.seg = &g_rep_tseg[f0.tramo].data()[s]; // [MT-EJECUTA]
	if (k.seg == nullptr || !k.seg->seg.draws) return fin(M::NoTomado, 0); // [MT-EJECUTA]
	for (size_t j = i; j < size_t {tr.primera} + lim && j < p.n && p.fotos[j]->grabada && p.fotos[j]->seg == f0.seg; ++j) k.fotos.push_back(j); // [MT-EJECUTA]
	// (int-tramos) Las tablas de registros indirectos entre su primera y su ultima draw (clase Estado: no parten el segmento) siguen // [MT-EJECUTA]
	// iguales a la instantanea con la que la pasada hizo las fotos; si no, nada se ejecuta (la serie las comparara y seguira sola). // [MT-EJECUTA]
	const uint64_t i0 = __rdtsc(); // (int-tramos 3) [MT-EJECUTA]
	const bool tablas_ok = k.fotos.empty() || g_rep_copia.IgualEntre(f0.paquete, p.fotos[k.fotos.back()]->paquete); // [MT-EJECUTA]
	g_seg_ciclos[1] += __rdtsc() - i0; // [MT-EJECUTA]
	if (!tablas_ok) return ++g_rep_tabla_seg, fin(M::DatosMal, 0); // [MT-EJECUTA]
	k.sec = TexMt::Seccion::Abrir(); // [MT-EJECUTA]
	if (!k.sec.ok()) return fin(M::Union, 0); // [MT-EJECUTA]
	thread_local std::vector<Mt::EjecutaSeg::UsoDraw> usos; // [MT-EJECUTA]
	size_t  fallo = 0; // [MT-EJECUTA]
	const uint64_t c2 = g_seg_ciclos[2], s0 = __rdtsc(); // (int-tramos 3) [MT-EJECUTA]
	const M m     = Mt::EjecutaSeg::Segmento(k, usos, fallo); // [MT-EJECUTA]
	g_seg_ciclos[0] += (__rdtsc() - s0) - (g_seg_ciclos[2] - c2), ++g_seg_n; // (prevalidar = todo menos ejecutar) [MT-EJECUTA]
	if (m == M::Ninguno || k.soltado) g_rep_hechos.push_back(k.seg->sec.order); // (ejecutado, o soltado por el flujo: no se suelta otra vez) [MT-EJECUTA]
	if (m == M::Ninguno && ult != nullptr && salta_ok != nullptr && !k.fotos.empty()) { // (int-weave2-a) para el salto: la ultima foto y si las draws de en medio no dejan nada en las caches [MT-EJECUTA]
		*ult = k.fotos.back(); // [MT-EJECUTA]
		const size_t d_ult = k.fotos.size() - 1; // [MT-EJECUTA]
		bool ok = true; // (cada uso solo leido -asegurado-, o adjunto que la ULTIMA draw tambien usa: su AcquireRenderTargets lo deja igual) [MT-EJECUTA]
		for (size_t a = 0; a < usos.size() && ok; ++a) { // [MT-EJECUTA]
			if (usos[a].asegurado || usos[a].draw == d_ult) continue; // [MT-EJECUTA]
			bool en_ult = false; // [MT-EJECUTA]
			for (size_t b = 0; b < usos.size() && !en_ult; ++b) en_ult = usos[b].id == usos[a].id && usos[b].draw == d_ult && usos[b].adjunto; // [MT-EJECUTA]
			ok = usos[a].adjunto && en_ult; // [MT-EJECUTA]
		} // [MT-EJECUTA]
		*salta_ok = ok; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	k.sec.Cerrar(); // [MT-EJECUTA]
	return fin(m, k.fotos.size()); // [MT-EJECUTA]
} // [MT-EJECUTA]
// (int-weave2-a, docs §42.2) La serie por la ruta rapida (KYTY_MT=1 sin verificador, KYTY_MT_SALTO != 0): por draw solo el indice // [MT-EJECUTA]
// compacto; un tramo que no llego, o una draw sin foto o sin tramo: exactamente la ruta de MT=0. Adaptado de la ejecucion final // [MT-EJECUTA]
// de su weave (weave-turn.inc / WeaveSkip de DevList1454/KytyPS5 weave-base, GPL-2). Devuelve a donde saltar (nullptr: nada). // [MT-EJECUTA]
static int32_t GsUserSgprAt(uint32_t location); // (mas abajo) [MT-EJECUTA]
const uint32_t* CommandProcessor::FotoMtPasoRapido(const uint32_t* packet, uint32_t opcode, const uint32_t* buf_fin) { // [MT-EJECUTA]
	auto& p = *m_foto_mt; // [MT-EJECUTA]
	const MtSerie::Mide mide(MtSerie::Paso); // [MT-EJECUTA]
	const bool     draw = Pm4ClassOf(opcode) == LiveCensus::Pm4Draw; // [MT-EJECUTA]
	const auto     pub  = static_cast<uint32_t>(std::min<size_t>(p.publicadas.load(std::memory_order_acquire), Mt::Foto::TopeFotos)); // [MT-EJECUTA]
	const auto     k    = static_cast<uint32_t>(std::min<uint64_t>(g_rep_serie_k, UINT32_MAX - 1)); // [MT-EJECUTA]
	const uint32_t i    = k < pub && g_salto_ind[k].paquete == packet ? k : Mt::Salto::Busca(g_salto_ind, pub, k, packet); // [MT-EJECUTA]
	if (draw) ++g_ej_draws_serie, ++g_rep_draws_serie, ++g_salto_rapido_draws; // [MT-EJECUTA]
	if (i == Mt::Salto::Ninguno) { // (sin foto: la ruta de MT=0) [MT-EJECUTA]
		++g_rep_serie_k, g_salto_rapido_mt0 += draw ? 1u : 0u; // [MT-EJECUTA]
		return (void)Mt::Ejecuta::Paso(packet, draw, false, false, 0), nullptr; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	g_rep_serie_k = i + 1, p.cursor = i + 1; // [MT-EJECUTA]
	const auto& e = g_salto_ind[i]; // [MT-EJECUTA]
	if (draw && Mt::WeaveKyty::Activo()) { // [MT-WEAVE] (int-weave2-b3: las parcelas de los workers, en orden)
		if (g_weave_serie_foto == i) return g_weave_serie_foto = UINT32_MAX, (void)Mt::Ejecuta::Paso(packet, true, true, false, 0), nullptr; // [MT-WEAVE]
		for (auto* pc = Mt::WeaveKyty::RenderParcela(g_weave_sig); pc != nullptr && pc->fin <= i; pc = Mt::WeaveKyty::RenderParcela(g_weave_sig)) // [MT-WEAVE]
			Mt::WeaveKyty::RenderSuelta(g_weave_sig++); // [MT-WEAVE] (ya pasadas)
		++g_weave_draws_vistas; // [MT-WEAVE]
		if (Mt::WeaveKyty::TramoW t; Mt::WeaveKyty::RenderTramo(g_weave_sig, i, t)) { // [MT-WEAVE]
			WeaveAntes antes {&m_renderer.GetRenderExecutor(), g_weave_sig, t.k, t.llamada}; // [MT-WEAVE]
			WeaveParte wp; // [MT-WEAVE]
			wp.grabacion = static_cast<RenderExecutor::WeaveGrabacion*>(t.grabacion), wp.paquete = packet; // [MT-WEAVE]
			wp.foto_ini = i, wp.foto_fin = i + t.n - 1, wp.llamadas = t.n, wp.llamada_ini = t.llamada; // [MT-WEAVE]
			wp.valida = [](const void*) { return true; }; // [MT-WEAVE] (Hecha; la prueba va en orden en la grabacion: Prueba/Rango por llamada)
			wp.antes = [](const void* c, uint32_t llamada) { // [MT-WEAVE]
				const auto& a = *static_cast<const WeaveAntes*>(c); // [MT-WEAVE]
				return Mt::WeaveKyty::AplicaTrad1Llamada(*a.ex, a.parcela, a.k0 + (llamada - a.l0)); // [MT-WEAVE]
			}; // [MT-WEAVE]
			wp.ctx = &antes; // [MT-WEAVE]
			if (const uint32_t* d = FotoMtWeaveSalta(wp, i, packet, buf_fin); d != nullptr) return d; // [MT-WEAVE]
		} // [MT-WEAVE]
	} // [MT-WEAVE]
	if (!draw || e.tramo == Mt::Reparto::Ninguno || e.tramo == g_salto_perdido) { // [MT-EJECUTA]
		g_salto_rapido_mt0 += draw ? 1u : 0u; // [MT-EJECUTA]
		return (void)Mt::Ejecuta::Paso(packet, draw, true, false, 0), nullptr; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	++g_rep_draws_foto, ++g_rep_draws_tramo; // [MT-EJECUTA]
	const auto& tr    = (*g_rep)[e.tramo]; // [MT-EJECUTA]
	bool        nuevo = false; // [MT-EJECUTA]
	const auto  ahora = []() -> uint64_t { return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }; // [MT-EJECUTA]
	const bool  tomado = g_rep->Reclama(e.tramo, tr.primera == i, &nuevo, false, /*espera (§40)*/ true, +ahora, &g_emp_ns); // (una decision por tramo; despues, una carga) [MT-EJECUTA]
	if (nuevo) ++(tomado ? g_rep_a_tiempo : g_rep_tarde); // [MT-EJECUTA]
	if (!tomado && g_rep->EstadoDe(e.tramo) != Mt::Reparto::Empalme) { // (tramo perdido: sus draws, MT=0 con una comparacion) [MT-EJECUTA]
		g_salto_perdido = e.tramo, ++g_salto_rapido_mt0; // [MT-EJECUTA]
		return (void)Mt::Ejecuta::Paso(packet, true, true, false, 0), nullptr; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	if (tomado && e.grabada == 0) return ++g_salto_rapido_mt0, (void)Mt::Ejecuta::Paso(packet, true, true, false, 0), nullptr; // [MT-EJECUTA]
	const bool ej_g = tomado ? true : FotoMtGrabadaSerie(p, i); // (Empalme: la regla de §40 de siempre) [MT-EJECUTA]
	const auto* dat    = ej_g ? Mt::ExtractorKyty::Datos(p.fotos[i]->datos) : nullptr; // [MT-EJECUTA]
	const bool  dat_ok = dat != nullptr && dat->paquete == packet && dat->seg == p.fotos[i]->seg && dat->epoca_flips == Mt::Flips::Epoca(); // [MT-EJECUTA]
	if (ej_g && dat_ok) ++g_rep_draws_a_tiempo; // [MT-EJECUTA]
	if (!Mt::Ejecuta::Paso(packet, true, true, ej_g, ej_g ? p.fotos[i]->seg : 0, Mt::Ejecuta::t, dat_ok)) return nullptr; // [MT-EJECUTA]
	size_t L = i; // [MT-EJECUTA]
	bool   salta_ok = false; // [MT-EJECUTA]
	if (!FotoMtEjecutaSegmento(m_renderer, GetScheduler(), CurrentBuffer(), p, i, &L, &salta_ok)) return Mt::Ejecuta::Devuelve(), nullptr; // (todo o nada) [MT-EJECUTA]
	if (L <= i) return nullptr; // (segmento de una draw: nada que saltar) [MT-EJECUTA]
	if (!salta_ok) return ++g_salto_no[3], nullptr; // [MT-EJECUTA]
	return FotoMtSalta(i, static_cast<uint32_t>(L), packet, buf_fin); // [MT-EJECUTA]
} // [MT-EJECUTA]
// (int-weave2-b3, docs §44) La parte [i, L] que grabo un worker (TableDrawT<Worker>): validada en orden, reproducida en el // [MT-WEAVE]
// primario (WeaveReproduce: ordenes, acciones -adjuntos, transito, BeginRendering, dinamico, barrera- y notas trad1, y la // [MT-WEAVE]
// purga despues) y SALTADA ENTERA: registros de la foto L (ultima escritura por bloque), lo que la draw L deja en el // [MT-WEAVE]
// procesador (SGPR de instancia inicial, fin de run), cuentas de i..L de una vez y el cursor tras el paquete de L. Las marcas // [MT-WEAVE]
// de adjuntos de la ultima draw van en sus acciones: la serie ya no recorre L. Parte cortada (una accion o nota que no vale): // [MT-WEAVE]
// lo reproducido se queda, la serie salta a la foto siguiente y la hace por la ruta de MT=0. Adaptado de DevList1454/KytyPS5 // [MT-WEAVE]
// (weave-base, GPL-2): weave-turn.inc (WeaveSkip, acciones de la parte) y weave-recording-api.inc (SpliceApartPart). // [MT-WEAVE]
const uint32_t* CommandProcessor::FotoMtWeaveSalta(WeaveParte& wp, uint32_t i, const uint32_t* packet, const uint32_t* buf_fin) { // [MT-WEAVE]
	const uint32_t L = wp.foto_fin; // [MT-WEAVE]
	auto&          p = *m_foto_mt; // [MT-WEAVE]
	const auto pub   = static_cast<uint32_t>(std::min<size_t>(p.publicadas.load(std::memory_order_acquire), Mt::Foto::TopeFotos)); // [MT-WEAVE]
	if (wp.paquete != packet || wp.foto_ini != i || L < i || L >= pub || wp.llamadas != L - i + 1 || wp.grabacion == nullptr) // [MT-WEAVE]
		return ++g_weave_no[0], nullptr; // [MT-WEAVE]
	const uint32_t* destino = g_salto_ind[L].paquete; // [MT-WEAVE]
	const uint32_t  len     = g_salto_ind[L].len; // [MT-WEAVE]
	if (FrameGen::Capturing() || destino < packet || len == 0 || destino + len > buf_fin) return ++g_weave_no[1], nullptr; // [MT-WEAVE]
	if (!wp.Valida()) return ++g_weave_no[0], nullptr; // [MT-WEAVE] (en orden: memoria y objetos de la parte, registros)
	if (FrameCapture::Active() || SkipShader::g_any.load(std::memory_order_relaxed) || RnEscena::t_pase != nullptr || XprCapture::Enabled() || Render1::On()) return ++g_weave_no[1], nullptr; // [MT-WEAVE] (modos del hilo de render)
	const uint32_t l0 = wp.llamada_ini; // [MT-WEAVE]
	if (wp.grabacion->Cerradas() < l0 + wp.llamadas || !wp.grabacion->Toma(l0, l0 + wp.llamadas)) return ++g_weave_no[2], nullptr; // [MT-WEAVE]
	const auto t0 = __rdtsc(); // [MT-WEAVE]
	const uint32_t hechas = m_renderer.GetRenderExecutor().WeaveReproduce(*wp.grabacion, l0, l0 + wp.llamadas, CurrentBuffer(), // [MT-WEAVE]
	                                                                     static_cast<const Mt::Trad1Dif::Notas*>(wp.notas), wp.antes, wp.ctx); // [MT-WEAVE]
	if (hechas == 0) return ++g_weave_cortadas, nullptr; // [MT-WEAVE] (nada reproducido: la serie hace la draw i como siempre)
	if (hechas < wp.llamadas) { // [MT-WEAVE] (cortada en i + hechas: hasta su paquete, con el estado de su foto; esa la hace la serie)
		++g_weave_cortadas; // [MT-WEAVE]
		const uint32_t c = i + hechas; // [MT-WEAVE]
		const uint32_t* d = FotoMtSalta(i, c, packet, buf_fin); // [MT-WEAVE] (registros de la foto c, cuentas de i..c-1)
		if (d == nullptr) return nullptr; // [MT-WEAVE] (no deberia: misma IB y registro; si pasa, la serie sigue desde i+1 con lo ya grabado) 
		g_weave_serie_foto = c; // [MT-WEAVE]
		return d; // [MT-WEAVE]
	} // [MT-WEAVE]
	const uint32_t* d = L > i ? FotoMtSalta(i, L, packet, buf_fin) : packet; // [MT-WEAVE] (registros de la foto L; cuentas de i..L-1)
	if (d == nullptr) return ++g_weave_no[3], nullptr; // [MT-WEAVE]
	// La draw L, como un draw cosido (tej-cose): lo que deja en el procesador fuera de la traduccion. // [MT-WEAVE]
	const uint32_t op = (destino[0] >> 8u) & 0xffu; // [MT-WEAVE]
	switch (op) { // [MT-WEAVE]
		case Pm4::IT_DRAW_INDIRECT: // [MT-WEAVE]
		case Pm4::IT_DRAW_INDEX_INDIRECT: // [MT-WEAVE]
		case Pm4::IT_DRAW_INDIRECT_MULTI: // [MT-WEAVE]
		case Pm4::IT_DRAW_INDEX_INDIRECT_MULTI: // [MT-WEAVE]
			if (len > 3) m_sh_ctx.SetStartInstanceUserSgpr(GsUserSgprAt(destino[3] & 0xffffu)); // [MT-WEAVE]
			break; // [MT-WEAVE]
		case Pm4::IT_DRAW_INDEX_2: // [MT-WEAVE]
		case Pm4::IT_DRAW_INDEX_AUTO: // [MT-WEAVE]
		case Pm4::IT_DRAW_INDEX_OFFSET_2: // [MT-WEAVE]
		case Pm4::IT_DISPATCH_DRAW_PREAMBLE: m_sh_ctx.SetStartInstanceUserSgpr(-1); break; // [MT-WEAVE]
		default: break; // [MT-WEAVE]
	} // [MT-WEAVE]
	m_draw_run_skip = 0; // [MT-WEAVE]
	GetScheduler().CompleteDraws(1); // [MT-WEAVE] (la L: FotoMtSalta completo i..L-1)
	DrawStateObserver::Invalidate(); // [MT-WEAVE] (registros cambiados sin pasar por el observador)
	m_renderer.GetRenderExecutor().NativeXprForgetState(); // [MT-WEAVE] (la clave de estado de la serie: otra vez entera)
	g_rep_serie_k = L + 1, p.cursor = L + 1; // [MT-WEAVE]
	if (L > i) ++g_ej_draws_serie, ++g_rep_draws_serie; // [MT-WEAVE] (la i ya contada; la L)
	++g_weave_saltos, g_weave_draws += wp.llamadas, g_salto_ns += __rdtsc() - t0; // [MT-WEAVE]
	return destino + len; // [MT-WEAVE]
} // [MT-WEAVE]
// (int-weave2-a) El salto (su WeaveSkip + WeaveLogApply): la serie esta en el paquete de la draw `i` (primera del segmento ya // [MT-EJECUTA]
// ejecutado) con el estado de su foto; va al paquete de la ULTIMA draw L con el estado de la foto L: solo la ultima escritura de // [MT-EJECUTA]
// cada bloque de 64 B de las fotos (i, L]; las draws i..L-1 no se traducen ni se anotan (sus cuentas, de una vez). La draw L la // [MT-EJECUTA]
// recorre la serie ya marcada (sin grabar: va en el secundario), para que su AcquireRenderTargets deje los adjuntos como estaban. // [MT-EJECUTA]
const uint32_t* CommandProcessor::FotoMtSalta(uint32_t i, uint32_t L, const uint32_t* packet, const uint32_t* buf_fin) { // [MT-EJECUTA]
	using E = Mt::Foto::Estado; // [MT-EJECUTA]
	constexpr bool seguidos = offsetof(E, ctx) == 0 && offsetof(E, saved_ctx) == sizeof(HW::Context) && // [MT-EJECUTA]
	                          offsetof(E, ucfg) == 2 * sizeof(HW::Context) && offsetof(E, sh) == offsetof(E, ucfg) + sizeof(HW::UserConfig) && // [MT-EJECUTA]
	                          offsetof(E, context_state_pushed) == offsetof(E, sh) + sizeof(HW::Shader); // [MT-EJECUTA]
	if constexpr (!seguidos) return ++g_salto_no[4], nullptr; // [MT-EJECUTA]
	if (FrameGen::Capturing()) return ++g_salto_no[2], nullptr; // (AfterDraw de cada draw: la copia HUD-less) [MT-EJECUTA]
	const uint32_t* destino = g_salto_ind[L].paquete; // [MT-EJECUTA]
	if (g_salto_ind[i].paquete != packet || destino <= packet || destino >= buf_fin) return ++g_salto_no[1], nullptr; // (otra IB: sin salto) [MT-EJECUTA]
	const auto t0 = __rdtsc(); // [MT-EJECUTA]
	E          cola; // (los escalares: los de ahora, y encima los bloques que los cambian) [MT-EJECUTA]
	cola.context_state_pushed = m_context_state_pushed, cola.user_data_marker = m_user_data_marker; // [MT-EJECUTA]
	cola.index_type_and_size = m_index_type_and_size, cola.index_buffer_size = m_index_buffer_size, cola.num_instances = m_num_instances; // [MT-EJECUTA]
	cola.de_count = m_de_count, cola.ce_count = m_ce_count, cola.draw_run_skip = m_draw_run_skip, cola.index_base_addr = m_index_base_addr; // [MT-EJECUTA]
	cola.draw_indirect_args_base_addr = m_draw_indirect_args_base_addr, cola.dispatch_indirect_args_base_addr = m_dispatch_indirect_args_base_addr; // [MT-EJECUTA]
	cola.synthetic_occlusion_counter = m_synthetic_occlusion_counter, cola.predicate_skip = m_predicate_skip; // [MT-EJECUTA]
	bool       en_cola = false, en_saved = false; // [MT-EJECUTA]
	uint32_t   aplicados = 0; // [MT-EJECUTA]
	const auto pon = [&](uint32_t off, const uint8_t* b, uint32_t n) { // (un bloque de la imagen Estado a los miembros que cubre) [MT-EJECUTA]
		const auto trozo = [&](size_t ini, size_t tam, void* dst) { // [MT-EJECUTA]
			const size_t a = std::max<size_t>(off, ini), z = std::min<size_t>(size_t {off} + n, ini + tam); // [MT-EJECUTA]
			if (a < z) std::memcpy(static_cast<uint8_t*>(dst) + (a - ini), b + (a - off), z - a); // [MT-EJECUTA]
			return a < z; // [MT-EJECUTA]
		}; // [MT-EJECUTA]
		(void)trozo(offsetof(E, ctx), sizeof(HW::Context), static_cast<void*>(&m_ctx)); // [MT-EJECUTA]
		en_saved |= trozo(offsetof(E, saved_ctx), sizeof(HW::Context), static_cast<void*>(&m_saved_ctx)); // [MT-EJECUTA]
		(void)trozo(offsetof(E, ucfg), sizeof(HW::UserConfig), static_cast<void*>(&m_ucfg)); // [MT-EJECUTA]
		(void)trozo(offsetof(E, sh), sizeof(HW::Shader), static_cast<void*>(&m_sh_ctx)); // [MT-EJECUTA]
		constexpr size_t c0 = offsetof(E, context_state_pushed); // [MT-EJECUTA]
		en_cola |= trozo(c0, sizeof(E) - c0, reinterpret_cast<uint8_t*>(&cola) + c0); // [MT-EJECUTA]
	}; // [MT-EJECUTA]
	if (!g_salto_reg->Aplica(i, L, pon, &aplicados)) return ++g_salto_no[0], nullptr; // (registro desbordado: sin salto, nada aplicado) [MT-EJECUTA]
	if (en_cola) { // [MT-EJECUTA]
		m_context_state_pushed = cola.context_state_pushed, m_user_data_marker = cola.user_data_marker; // [MT-EJECUTA]
		m_index_type_and_size = cola.index_type_and_size, m_index_buffer_size = cola.index_buffer_size, m_num_instances = cola.num_instances; // [MT-EJECUTA]
		m_de_count = cola.de_count, m_ce_count = cola.ce_count, m_draw_run_skip = cola.draw_run_skip, m_index_base_addr = cola.index_base_addr; // [MT-EJECUTA]
		m_draw_indirect_args_base_addr = cola.draw_indirect_args_base_addr, m_dispatch_indirect_args_base_addr = cola.dispatch_indirect_args_base_addr; // [MT-EJECUTA]
		m_synthetic_occlusion_counter = cola.synthetic_occlusion_counter, m_predicate_skip = cola.predicate_skip; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	if (en_saved) ++m_foto_saved_gen; // [MT-EJECUTA]
	uint32_t paqs = 0, draws = 0; // [MT-EJECUTA]
	g_salto_reg->Cuentas(i, L, paqs, draws); // (sumas prefijas: paquetes desde la draw i hasta antes de la L; draws i..L-1) [MT-EJECUTA]
	DrawStateObserver::Invalidate(); // (el registro del observador: la draw siguiente no esta limpia) [MT-EJECUTA]
	GetScheduler().CompleteDraws(draws); // [MT-EJECUTA]
	g_rep_serie_k = L, g_ej_draws_serie += draws - 1, g_rep_draws_serie += draws - 1; // (la draw i ya contada; la L la cuenta su paso) [MT-EJECUTA]
	Mt::Ejecuta::t.c.saltadas += draws; // [MT-EJECUTA]
	++g_salto_n, g_salto_draws += draws, g_salto_paqs += paqs, g_salto_bloques += aplicados, g_salto_ns += __rdtsc() - t0; // [MT-EJECUTA]
	return destino; // [MT-EJECUTA]
} // [MT-EJECUTA]
// (hilo de render, al lanzar una pasada: la anterior y sus T acabaron) Segmentos de la DCB anterior: aun no se ejecutan. // [MT-EJECUTA]
static void FotoMtSueltaReparto() { // [MT-EJECUTA]
	std::sort(g_rep_hechos.begin(), g_rep_hechos.end()); // [MT-EJECUTA]
	for (uint32_t i = 0; i < g_rep_hilos; ++i) { // [MT-EJECUTA]
		for (auto& sg: g_rep_t[i].segs) // [MT-EJECUTA]
			if (!std::binary_search(g_rep_hechos.begin(), g_rep_hechos.end(), sg.sec.order)) Mt::GrabacionKyty::Suelta(sg); // (hito 6: los ejecutados son de la GPU) [MT-EJECUTA]
		g_rep_t[i].segs.clear(); // [MT-EJECUTA]
	} // [MT-EJECUTA]
	g_rep_hechos.clear(); // [MT-EJECUTA]
} // [MT-EJECUTA]
// (hito 6) Linea [mt-ejecuta] (cada 5 s, con [mt-3a]). [MT-EJECUTA]
static void FotoMtLogEjecuta() { // [MT-EJECUTA]
	static uint32_t frame0 = 0; // [MT-EJECUTA]
	const uint32_t  fr     = Mt::Foto::S().frame; // [MT-EJECUTA]
	const double    frames = fr > frame0 ? static_cast<double>(fr - frame0) : 1.0; // [MT-EJECUTA]
	frame0                 = fr; // [MT-EJECUTA]
	auto&          c  = Mt::Ejecuta::t.c; // [MT-EJECUTA]
	const uint64_t ds = g_ej_draws_serie != 0 ? g_ej_draws_serie : 1; // [MT-EJECUTA]
	std::printf("\n[mt-ejecuta] %.0f fot: segmentos EJECUTADOS %llu, draws desde T %llu de %llu (%.1f %%), EjecutaSegmento %.3f ms/fot (prevalidar + ejecutar); " // [MT-EJECUTA]
	            "DEVUELTOS a la serie %llu (%llu draws):", frames, static_cast<unsigned long long>(g_ej_motivo[0]), static_cast<unsigned long long>(g_ej_draws_ej), // [MT-EJECUTA]
	            static_cast<unsigned long long>(g_ej_draws_serie), 100.0 * static_cast<double>(g_ej_draws_ej) / static_cast<double>(ds), static_cast<double>(g_ej_ns) / 1e6 / frames, // [MT-EJECUTA]
	            static_cast<unsigned long long>(c.devueltos), static_cast<unsigned long long>(c.devueltas)); // [MT-EJECUTA]
	for (size_t k = 1; k < static_cast<size_t>(Mt::EjecutaSeg::Motivo::Num); ++k) // [MT-EJECUTA]
		if (g_ej_motivo[k] != 0) std::printf(" [%s %llu]", Mt::EjecutaSeg::Nombre(static_cast<Mt::EjecutaSeg::Motivo>(k)), static_cast<unsigned long long>(g_ej_motivo[k])); // [MT-EJECUTA]
	std::printf("; forzadas ya ejecutadas %llu, partidos %llu, otra ruta %llu", static_cast<unsigned long long>(c.forzada_ej), static_cast<unsigned long long>(c.partido), // [MT-EJECUTA]
	            static_cast<unsigned long long>(c.otra_ruta)); // [MT-EJECUTA]
	std::printf("; ganchos de copia lineal %llu, VIOLACION draw tras gancho en el mismo segmento %llu", static_cast<unsigned long long>(c.ganchos), // (16/12) [MT-EJECUTA]
	            static_cast<unsigned long long>(c.gancho_seg)); // [MT-EJECUTA]
	if (g_ej_cmp) std::printf("; VERIFICADOR: draws comparadas %llu, DIFERENCIAS %llu%s%s", static_cast<unsigned long long>(c.verificadas), // [MT-EJECUTA]
	                          static_cast<unsigned long long>(c.diferencias), c.diferencias != 0 ? ", la primera: " : "", c.diferencias != 0 ? Mt::Ejecuta::g_primera_dif : ""); // [MT-EJECUTA]
	else std::printf("; verificador apagado (sin coste de comparacion)"); // [MT-EJECUTA]
	std::printf("; (int-weave) DCB sin pasada por no copiables %llu (sin espera), tablas indirectas fotografiadas iguales %llu / CAMBIADAS %llu (resto de la DCB a la serie)", // [MT-EJECUTA]
	            static_cast<unsigned long long>(g_rep_sin_pasada), static_cast<unsigned long long>(g_rep_tablas_ok), static_cast<unsigned long long>(g_rep_tablas_mal)); // [MT-EJECUTA]
	g_rep_sin_pasada = g_rep_tablas_ok = g_rep_tablas_mal = 0; // [MT-EJECUTA]
	std::printf("; (int-weave-t) subsegmentos de %u draws, EMPALME: tramos %llu, draws usadas %llu, espera de la serie %.3f ms/fot (<= 20 us por tramo)", Mt::Reparto::SubsegDraws, // [MT-EJECUTA]
	            static_cast<unsigned long long>(g_emp_tramos), static_cast<unsigned long long>(g_emp_draws), static_cast<double>(g_emp_ns) / 1e6 / frames); // [MT-EJECUTA]
	g_emp_tramos = g_emp_draws = g_emp_ns = 0; // [MT-EJECUTA]
	std::printf("\n"); // [MT-EJECUTA]
	for (auto& x: g_ej_motivo) x = 0; // [MT-EJECUTA]
	g_ej_draws_ej = g_ej_ns = g_ej_draws_serie = 0; // [MT-EJECUTA]
	{ // (int-tramos) [mt-serie]: lo que KYTY_MT=1 cuesta en la serie por punto, en ms/fot (muestreado 1/64, escalado) [MT-EJECUTA]
		static uint64_t tsc0 = 0; // [MT-EJECUTA]
		static auto     w0   = std::chrono::steady_clock::now(); // [MT-EJECUTA]
		const uint64_t  tsc1 = __rdtsc(); // [MT-EJECUTA]
		const auto      w1   = std::chrono::steady_clock::now(); // [MT-EJECUTA]
		const double    ns_w = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(w1 - w0).count()); // [MT-EJECUTA]
		const double    ghz  = tsc0 != 0 && ns_w > 0 ? static_cast<double>(tsc1 - tsc0) / ns_w : 0.0; // (ciclos por ns) [MT-EJECUTA]
		static const char* const nom[MtSerie::Num] {"lanzar pasada (solo encolar; copia+recorrido en el lector)", "tabla indirecta (Anota)", "por draw (indice + salto)", "fin DCB (Termina)", "etiqueta a mitad de DCB (espera a T)"}; // [MT-EJECUTA]
		std::printf("[mt-serie] coste de KYTY_MT=1 en el hilo de render, ms/fot (llamadas/fot):"); // [MT-EJECUTA]
		double tot = 0; // [MT-EJECUTA]
		for (uint32_t k2 = 0; k2 < MtSerie::Num; ++k2) { // [MT-EJECUTA]
			const double llam = static_cast<double>(MtSerie::g_llamadas[k2]); // [MT-EJECUTA]
			const double mues = static_cast<double>(MtSerie::g_muestras[k2]); // [MT-EJECUTA]
			const double ms   = ghz > 0 && mues > 0 ? static_cast<double>(MtSerie::g_ciclos[k2]) / mues * llam / ghz / 1e6 / frames : 0.0; // [MT-EJECUTA]
			tot += ms; // [MT-EJECUTA]
			std::printf(" %s %.3f (%.0f)", nom[k2], ms, llam / frames); // [MT-EJECUTA]
			MtSerie::g_ciclos[k2] = MtSerie::g_llamadas[k2] = MtSerie::g_muestras[k2] = 0; // [MT-EJECUTA]
		} // [MT-EJECUTA]
		auto& st2 = Mt::Foto::S(); // [MT-EJECUTA]
		std::printf(" | TOTAL %.3f ms/fot (de ello copia de la DCB %.3f; DCB sin fotos por pasada aun ocupada %llu; segmentos devueltos por tabla cambiada dentro %llu; etiquetas que ya no acaban la pasada %llu; draws de la serie EN TRAMOS %.1f %% (con foto %llu)) | %s\n", tot, // [MT-EJECUTA]
		            static_cast<double>(std::exchange(st2.copia_ns, 0)) / 1e6 / frames, static_cast<unsigned long long>(g_rep_dcb_ocupada), static_cast<unsigned long long>(g_rep_tabla_seg), // [MT-EJECUTA]
		            static_cast<unsigned long long>(std::exchange(g_rep_etiquetas, 0)), // [MT-EJECUTA]
		            100.0 * static_cast<double>(g_rep_draws_tramo) / static_cast<double>(ds), // [MT-EJECUTA]
		            static_cast<unsigned long long>(g_rep_draws_foto), // [MT-EJECUTA]
		            ghz > 0 ? "" : " (primer intervalo: sin reloj)"); // [MT-EJECUTA]
		std::printf("[mt-serie] (int-weave2-a) LECTOR Kyty.Foto: copia+recorrido %.3f ms/fot fuera del render; espera del render a la copia %.3f ms/fot; ruta rapida: draws %.0f/fot, por MT=0 directo %.0f/fot; " // [MT-EJECUTA]
		            "SALTOS %.1f/fot: draws NO traducidas %.0f/fot, paquetes saltados %.0f/fot, bloques de 64 B aplicados %.1f por salto, %.2f us por salto; sin salto (segmento ejecutado): registro %llu, otra IB %llu, frame gen %llu, usos de cache %llu, estado %llu\n", // [MT-EJECUTA]
		            static_cast<double>(std::exchange(g_salto_lector_ns, 0)) / 1e6 / frames, static_cast<double>(std::exchange(g_salto_espera_copia_ns, 0)) / 1e6 / frames, // [MT-EJECUTA]
		            static_cast<double>(std::exchange(g_salto_rapido_draws, 0)) / frames, static_cast<double>(std::exchange(g_salto_rapido_mt0, 0)) / frames, // [MT-EJECUTA]
		            static_cast<double>(g_salto_n) / frames, static_cast<double>(g_salto_draws) / frames, static_cast<double>(g_salto_paqs) / frames, // [MT-EJECUTA]
		            g_salto_n != 0 ? static_cast<double>(g_salto_bloques) / static_cast<double>(g_salto_n) : 0.0, // [MT-EJECUTA]
		            g_salto_n != 0 && ghz > 0 ? static_cast<double>(g_salto_ns) / ghz / 1e3 / static_cast<double>(g_salto_n) : 0.0, // [MT-EJECUTA]
		            static_cast<unsigned long long>(g_salto_no[0]), static_cast<unsigned long long>(g_salto_no[1]), static_cast<unsigned long long>(g_salto_no[2]), // [MT-EJECUTA]
		            static_cast<unsigned long long>(g_salto_no[3]), static_cast<unsigned long long>(g_salto_no[4])); // [MT-EJECUTA]
		if (Mt::WeaveKyty::Activo()) { // [MT-WEAVE] (int-weave2-b3) partes de los workers reproducidas y saltadas; huecos de TableDrawT<Worker>
			char h[512]; // [MT-WEAVE]
			int  n = 0; // [MT-WEAVE]
			for (uint32_t k = 1; k < Mt::Aparte::NumHuecos && n < 480; ++k) // [MT-WEAVE]
				n += std::snprintf(h + n, sizeof h - n, " %s=%llu", Mt::Aparte::Nombre(k), static_cast<unsigned long long>(Mt::Aparte::g_huecos[k].load(std::memory_order_relaxed))); // [MT-WEAVE]
			std::printf("[mt-weave] B3: draws reproducidas desde worker %.1f %% (%.1f de %.1f draws/fot), partes %.1f/fot, cortadas %llu, no: invalida %llu, modo/ib/fg %llu, toma %llu, registro %llu; worker (acumulado):%s\n", // [MT-WEAVE]
			            g_weave_draws_vistas != 0 ? 100.0 * static_cast<double>(g_weave_draws) / static_cast<double>(g_weave_draws_vistas) : 0.0, // [MT-WEAVE]
			            static_cast<double>(g_weave_draws) / frames, static_cast<double>(g_weave_draws_vistas) / frames, // [MT-WEAVE]
			            static_cast<double>(g_weave_saltos) / frames, // [MT-WEAVE]
			            static_cast<unsigned long long>(g_weave_cortadas), static_cast<unsigned long long>(g_weave_no[0]), // [MT-WEAVE]
			            static_cast<unsigned long long>(g_weave_no[1]), static_cast<unsigned long long>(g_weave_no[2]), // [MT-WEAVE]
			            static_cast<unsigned long long>(g_weave_no[3]), h); // [MT-WEAVE]
			g_weave_saltos = g_weave_draws = g_weave_cortadas = g_weave_draws_vistas = 0; // [MT-WEAVE]
			for (auto& x: g_weave_no) x = 0; // [MT-WEAVE]
		} // [MT-WEAVE]
		g_salto_n = g_salto_draws = g_salto_paqs = g_salto_bloques = g_salto_ns = 0; // [MT-EJECUTA]
		for (auto& x: g_salto_no) x = 0; // [MT-EJECUTA]
		if (ghz > 0) { // (int-tramos 3) coste real POR SEGMENTO (us) [MT-EJECUTA]
			const double n  = g_seg_n ? static_cast<double>(g_seg_n) : 1.0; // [MT-EJECUTA]
			const double us = 1.0 / (ghz * 1000.0); // [MT-EJECUTA]
			const uint64_t pc = Mt::PurgaDinamico::g_ciclos.exchange(0), pn = Mt::PurgaDinamico::g_llamadas.exchange(0); // [MT-EJECUTA]
			std::printf("[mt-serie] POR SEGMENTO (%llu segmentos, %.1f/fot): prevalidar %.2f us, IgualEntre %.2f us, ejecutar (EjecutaEnFlujo) %.2f us, purga dinamica %.2f us (%llu purgas, en el hilo que graba)\n", // [MT-EJECUTA]
			            static_cast<unsigned long long>(g_seg_n), static_cast<double>(g_seg_n) / frames, static_cast<double>(g_seg_ciclos[0]) / n * us, // [MT-EJECUTA]
			            static_cast<double>(g_seg_ciclos[1]) / n * us, static_cast<double>(g_seg_ciclos[2]) / n * us, // [MT-EJECUTA]
			            pn ? static_cast<double>(pc) / static_cast<double>(pn) * us : 0.0, static_cast<unsigned long long>(pn)); // [MT-EJECUTA]
		} // [MT-EJECUTA]
		g_seg_ciclos[0] = g_seg_ciclos[1] = g_seg_ciclos[2] = 0, g_seg_n = 0; // [MT-EJECUTA]
		tsc0 = tsc1, w0 = w1, g_rep_draws_foto = g_rep_draws_tramo = 0; // [MT-EJECUTA]
	} // [MT-EJECUTA]
} // [MT-EJECUTA]
static void FotoMtLogReparto() { // (hilo de render, con el log [mt-3a]) // [MT-EJECUTA]
	static uint32_t frame0 = 0; // [MT-EJECUTA]
	const uint32_t  fr     = Mt::Foto::S().frame; // [MT-EJECUTA]
	const double    fps    = fr > frame0 ? static_cast<double>(fr - frame0) : 1.0; // [MT-EJECUTA]
	frame0                 = fr; // [MT-EJECUTA]
	std::printf(" | HILOS T %u:", g_rep_hilos); // [MT-EJECUTA]
	for (uint32_t i = 0; i < g_rep_hilos; ++i) // [MT-EJECUTA]
		std::printf(" T%u %.2f ms/frame (%llu tramos, %llu draws, %llu grabadas)", i, static_cast<double>(g_rep_t[i].ns.exchange(0, std::memory_order_relaxed)) / 1e6 / fps, // [MT-EJECUTA]
		            static_cast<unsigned long long>(g_rep_t[i].tramos.exchange(0, std::memory_order_relaxed)), static_cast<unsigned long long>(g_rep_t[i].draws.exchange(0, std::memory_order_relaxed)), // [MT-EJECUTA]
		            static_cast<unsigned long long>(g_rep_t[i].grabadas.exchange(0, std::memory_order_relaxed))); // [MT-EJECUTA]
	const uint64_t sd = g_rep_draws_serie != 0 ? g_rep_draws_serie : 1; // [MT-EJECUTA]
	std::printf(" | TRAMOS a tiempo %llu, tarde %llu | draws de la serie %llu, en tramos a tiempo (no grabadas por la serie) %llu (%.1f %%) | DCB copiadas %llu, con espera (no copiables) %llu, sin fotos (pasada ocupada) %llu", // [MT-EJECUTA]
	            static_cast<unsigned long long>(g_rep_a_tiempo), static_cast<unsigned long long>(g_rep_tarde), static_cast<unsigned long long>(g_rep_draws_serie), // [MT-EJECUTA]
	            static_cast<unsigned long long>(g_rep_draws_a_tiempo), 100.0 * static_cast<double>(g_rep_draws_a_tiempo) / static_cast<double>(sd), // [MT-EJECUTA]
	            static_cast<unsigned long long>(g_rep_dcb_copiada), static_cast<unsigned long long>(g_rep_dcb_espera), static_cast<unsigned long long>(g_rep_dcb_ocupada)); // [MT-EJECUTA]
	g_rep_a_tiempo = g_rep_tarde = g_rep_draws_serie = g_rep_draws_a_tiempo = g_rep_dcb_copiada = g_rep_dcb_espera = g_rep_dcb_ocupada = 0; // [MT-EJECUTA]
} // [MT-EJECUTA]
static void FotoMt3aLog() { // (hilo de render, cada 5 s) // [MT-FOTO]
	static auto ultimo = std::chrono::steady_clock::now(); // [MT-FOTO]
	const auto  ahora  = std::chrono::steady_clock::now(); // [MT-FOTO]
	if (ahora - ultimo < std::chrono::seconds(5)) return; // [MT-FOTO]
	const double seg = std::chrono::duration<double>(ahora - ultimo).count(); // [MT-FOTO]
	ultimo = ahora; // [MT-FOTO]
	auto& m = Mt::EntradaPm4::M(); // [MT-FOTO]
	const uint64_t todas = m.draws.load(std::memory_order_relaxed), d = m.medidas.load(std::memory_order_relaxed), g = m.grabables.load(std::memory_order_relaxed); // [MT-FOTO]
	std::printf("[mt-3a] acumulado: draws %llu (medidas 1 de 8: %llu), GRABABLES EN T %llu (%.1f %%; de ellas indirectas con argumentos en la GPU %llu; con record_draw, que T graba en su secundario: %llu), extractor en Kyty.Foto %.3f ms/s (ultimos %.1f s) | paquete raro %llu, sin seccion %llu | cortes:", // [MT-FOTO]
	            static_cast<unsigned long long>(todas), static_cast<unsigned long long>(d), static_cast<unsigned long long>(g), d != 0 ? 100.0 * static_cast<double>(g) / static_cast<double>(d) : 0.0, // [MT-FOTO]
	            static_cast<unsigned long long>(m.grabables_indirectas.load(std::memory_order_relaxed)), static_cast<unsigned long long>(m.con_paquetes.load(std::memory_order_relaxed)), // [MT-FOTO]
	            static_cast<double>(m.ns.exchange(0, std::memory_order_relaxed)) / 1e6 / seg, seg, // [MT-FOTO]
	            static_cast<unsigned long long>(m.forma_rara.load(std::memory_order_relaxed)), static_cast<unsigned long long>(m.seccion_llena.load(std::memory_order_relaxed))); // [MT-FOTO]
	for (uint32_t k = 1; k < static_cast<uint32_t>(Mt::Trad::Motivo::Num) && k < Mt::EntradaPm4::Medida::MaxMotivos; ++k) // [MT-FOTO]
		if (const uint64_t c = m.motivo[k].load(std::memory_order_relaxed); c != 0) // [MT-FOTO]
			std::printf(" [%s %llu, %.1f %%]", Mt::Trad::Nombre(static_cast<Mt::Trad::Motivo>(k)), static_cast<unsigned long long>(c), d != 0 ? 100.0 * static_cast<double>(c) / static_cast<double>(d) : 0.0); // [MT-FOTO]
	{ // (int-cachet, docs §41) desglose de "textura sin publicar" y "fallo de bufer" por causa, y creados por T [MT-EJECUTA]
		auto& cd = Mt::CortesDetalle::C(); // [MT-EJECUTA]
		std::printf(" | DESGLOSE textura sin publicar:"); // [MT-EJECUTA]
		for (uint32_t k = 0; k < Mt::CortesDetalle::TexNum; ++k) std::printf(" [%s %llu]", Mt::CortesDetalle::NombreTex(k), static_cast<unsigned long long>(cd.tex[k].load(std::memory_order_relaxed))); // [MT-EJECUTA]
		std::printf("; fallo de bufer:"); // [MT-EJECUTA]
		for (uint32_t k = 0; k < Mt::CortesDetalle::BufNum; ++k) std::printf(" [%s %llu]", Mt::CortesDetalle::NombreBuf(k), static_cast<unsigned long long>(cd.buf[k].load(std::memory_order_relaxed))); // [MT-EJECUTA]
		std::printf("; creados por T %llu", static_cast<unsigned long long>(cd.creados_t.load(std::memory_order_relaxed))); // [MT-EJECUTA]
		auto& cc = Mt::CopiaKyty::C(); // [MT-EJECUTA]
		std::printf("; COPIAS DE T (arreglo 1): aciertos-copia del sondeo %llu, copiadas %llu (%.1f MB), fallidas %llu, validadas por la serie %llu, invalidas %llu (epoca), escritas por la GPU %llu", // [MT-EJECUTA]
		            static_cast<unsigned long long>(cc.aciertos_copia.load()), static_cast<unsigned long long>(cc.copiadas.load()), static_cast<double>(cc.bytes.load()) / 1048576.0, // [MT-EJECUTA]
		            static_cast<unsigned long long>(cc.copia_fallida.load()), static_cast<unsigned long long>(cc.validas.load()), static_cast<unsigned long long>(cc.invalidas.load()), static_cast<unsigned long long>(cc.gpu.load())); // [MT-EJECUTA]
	} // [MT-EJECUTA]
	if (g_foto_hilo != nullptr) { // [MT-FOTO]
		std::printf(" | GRABADAS DE VERDAD EN T %llu (%.1f %% de las medidas); no grabadas:", static_cast<unsigned long long>(m.grabadas.load(std::memory_order_relaxed)), // [MT-FOTO]
		            d != 0 ? 100.0 * static_cast<double>(m.grabadas.load(std::memory_order_relaxed)) / static_cast<double>(d) : 0.0); // [MT-FOTO]
		for (uint32_t k = 100; k < 300; ++k) // [MT-FOTO]
			if (const uint64_t c = m.graba_corte[k].load(std::memory_order_relaxed); c != 0) // [MT-FOTO]
				std::printf(" [%s %llu]", k < 200 ? Mt::Trad::Nombre(static_cast<Mt::Trad::Motivo>(k - 100)) : Mt::BindingsT::NombreMotivo(k - 200), static_cast<unsigned long long>(c)); // [MT-FOTO]
	} // [MT-FOTO]
	if (const uint64_t ns = m.t_segmentos.load(std::memory_order_relaxed); ns != 0) // [MT-FOTO]
		std::printf(" | SEGMENTOS CERRADOS EN T %llu (media %.1f draws, max %llu)", static_cast<unsigned long long>(ns), // [MT-FOTO]
		            static_cast<double>(m.t_seg_draws.load(std::memory_order_relaxed)) / static_cast<double>(ns), // [MT-FOTO]
		            static_cast<unsigned long long>(m.t_seg_max.load(std::memory_order_relaxed))); // [MT-FOTO]
	if (const uint64_t sd = m.serie_draws.load(std::memory_order_relaxed); sd != 0) { // [MT-FOTO]
		const uint64_t sg = m.serie_grabadas.load(std::memory_order_relaxed), st = m.serie_tramos.load(std::memory_order_relaxed); // [MT-FOTO]
		std::printf(" | EN LA SERIE (VERIFICA): draws %llu, grabadas por T %llu (%.1f %%), segmentos %llu (media %.1f draws, max %llu)", // [MT-FOTO]
		            static_cast<unsigned long long>(sd), static_cast<unsigned long long>(sg), 100.0 * static_cast<double>(sg) / static_cast<double>(sd), // [MT-FOTO]
		            static_cast<unsigned long long>(st), st != 0 ? static_cast<double>(sg) / static_cast<double>(st) : 0.0, // [MT-FOTO]
		            static_cast<unsigned long long>(m.serie_tramo_max.load(std::memory_order_relaxed))); // [MT-FOTO]
	} // [MT-FOTO]
	if (Mt::Ejecuta::g_activo) { // (3c-b) [MT-EJECUTA]
		const auto& c = Mt::Ejecuta::t.c; // [MT-EJECUTA]
		std::printf(" | EJECUTA: marcadas %llu, sin grabar %llu, segmentos %llu, HUD partido %llu, sin llegar a grabar %llu, VIOLACION (grabadas) %llu, " // [MT-EJECUTA]
		            "otra ruta %llu, sin foto %llu, dispatch en segmento %llu, partidos %llu", static_cast<unsigned long long>(c.marcadas), // [MT-EJECUTA]
		            static_cast<unsigned long long>(c.saltadas), static_cast<unsigned long long>(c.segmentos), static_cast<unsigned long long>(c.multi), // [MT-EJECUTA]
		            static_cast<unsigned long long>(c.sin_salto), static_cast<unsigned long long>(c.violacion), static_cast<unsigned long long>(c.otra_ruta), // [MT-EJECUTA]
		            static_cast<unsigned long long>(c.sin_foto), static_cast<unsigned long long>(c.dispatch_seg), static_cast<unsigned long long>(c.partido)); // [MT-EJECUTA]
		std::printf(", datos no validos %llu | CORTES T:", static_cast<unsigned long long>(c.datos_mal)); // (hitos 1 y 2) [MT-EJECUTA]
		for (uint32_t r = 2; r < static_cast<uint32_t>(Mt::CorteT::Razon::Num); ++r) // [MT-EJECUTA]
			std::printf(" %s %llu", Mt::CorteT::Nombre(static_cast<Mt::CorteT::Razon>(r)), static_cast<unsigned long long>(Mt::ExtractorKyty::CortesT(static_cast<Mt::CorteT::Razon>(r)))); // [MT-EJECUTA]
		const auto& al = Mt::ExtractorKyty::AlmacenDatos(); // (relajado: solo informativo) [MT-EJECUTA]
		std::printf(" | datos por draw: reservados %zu, sobre tope %llu", al.Reservadas(), static_cast<unsigned long long>(al.SobreTope())); // [MT-EJECUTA]
		if (g_rep != nullptr) FotoMtLogReparto(); // (hitos 3 y 4) [MT-EJECUTA]
		FotoMtLogEjecuta(); // (hito 6) [MT-EJECUTA]
	} // [MT-EJECUTA]
	std::printf(" | DCB NO COPIABLES por el primer paquete que lo impide (0x3f IB, 0x63/0x64/0x9f registros indirectos, 0x20 predicacion, 0x22 COND_EXEC, 0x100 roto):"); // (16/12) [MT-EJECUTA]
	for (uint32_t k = 0; k <= 0x100u; ++k) // [MT-EJECUTA]
		if (g_rep_rechazo[k] != 0) std::printf(" 0x%x %llu", k, static_cast<unsigned long long>(std::exchange(g_rep_rechazo[k], 0))); // [MT-EJECUTA]
	{ // (int-tramos) por paquete (Mt::CorteT::Indice: opcode; 0x100+R = NOP de Kyty; 0x140 marca DS/Port2; 0x141 gancho), los 10 mayores [MT-EJECUTA]
		const auto saca = [](std::atomic<uint64_t>* src, const char* titulo) { // [MT-EJECUTA]
			uint64_t v[Mt::CorteT::NumIndices], tot = 0; // [MT-EJECUTA]
			for (uint32_t k = 0; k < Mt::CorteT::NumIndices; ++k) v[k] = src[k].exchange(0, std::memory_order_relaxed), tot += v[k]; // [MT-EJECUTA]
			std::printf(" | %s %llu:", titulo, static_cast<unsigned long long>(tot)); // [MT-EJECUTA]
			for (int n = 0; n < 10; ++n) { // [MT-EJECUTA]
				uint32_t mk = 0; // [MT-EJECUTA]
				for (uint32_t k = 1; k < Mt::CorteT::NumIndices; ++k) if (v[k] > v[mk]) mk = k; // [MT-EJECUTA]
				if (v[mk] == 0) break; // [MT-EJECUTA]
				std::printf(" 0x%x %llu", mk, static_cast<unsigned long long>(v[mk])), v[mk] = 0; // [MT-EJECUTA]
			} // [MT-EJECUTA]
		}; // [MT-EJECUTA]
		saca(g_rep_corte_op, "(int-tramos) CORTES REALES de tramo (clase d) por paquete"); // [MT-EJECUTA]
		saca(g_rep_evita_op, "CORTES EVITADOS (clases a/b/c) por paquete"); // [MT-EJECUTA]
		std::printf(" | segmentos partidos por paquetes de orden (la serie los intercala) %llu", static_cast<unsigned long long>(g_rep_partes.exchange(0, std::memory_order_relaxed))); // [MT-EJECUTA]
	} // [MT-EJECUTA]
	std::printf(" (el reparto del hilo de render por bloque: [render-mt] grafica / computo ACB)\n"); // [MT-FOTO]
	std::fflush(stdout); // [MT-FOTO]
} // [MT-FOTO]
// (3c-b, docs §31) KYTY_MT_EJECUTA=1: la serie no graba las draws de los segmentos de T. Solo con la foto grabando // [MT-EJECUTA]
// (KYTY_MT=1, VERIFICA, 3A, 3B=2) y sin ningun modo que salte draws fuera de la ruta paquete a paquete (rutas: docs §31). // [MT-EJECUTA]
static bool EjecutaActivo() { // (hilo de render, una vez) [MT-EJECUTA]
	const char* v = std::getenv("KYTY_MT_EJECUTA"); // [MT-EJECUTA]
	if (v == nullptr || v[0] != '1') return false; // [MT-EJECUTA]
	const char* no = !Mt::Enganche::G().cfg.activo ? "KYTY_MT" // (hito 6: VERIFICA ya no hace falta; con ella, el verificador) [MT-EJECUTA]
	               : !FotoMt3bGraba() ? "KYTY_MT_3A=1 + KYTY_MT_3B=2" : RnEnvio::Modo() != 0 ? "KYTY_RN_ENVIO (tramos)" // [MT-EJECUTA]
	               : RnEscena::Modo() >= 2 ? "KYTY_ESCENA_NATIVA (salta draws)" : Tej::Mode() != 0 ? "KYTY_TEJ (cose draws)" // [MT-EJECUTA]
	               : TechoEscena::Mode() != 0 ? "KYTY_TECHO_ESCENA" : F5p1Techo::On() ? "KYTY_F5P1_TECHO" // [MT-EJECUTA]
	               : NativeRender::WalkOn() ? "KYTY_NATIVE_RENDER (salta draws)" : DsNativoSombras::Mode() != 0 ? "KYTY_NATIVO_PASE_SOMBRAS" // [MT-EJECUTA]
	               : DsNativoPase::Mode() != 0 ? "KYTY_NATIVO_PASE_SSRCLEAR" : DsLinearCopyHook::Mode() == 2 ? "KYTY_DS_LINEAR_COPY_HOOK=2 (verificacion)" // (16/12: =1 convive: corte Gancho) [MT-EJECUTA]
	               : Render1::Mode() != 0 ? "KYTY_RENDER1" : Port1::Mode() != 0 ? "KYTY_PORT1" // [MT-EJECUTA]
	               : RenderNativo::Active() ? "KYTY_RENDER_NATIVO" : nullptr; // [MT-EJECUTA]
	if (no != nullptr) std::printf("[mt-3c] KYTY_MT_EJECUTA=1 NO se activa: falta o choca %s\n", no); // [MT-EJECUTA]
	else std::printf("[mt-ejecuta] KYTY_MT_EJECUTA=1: los segmentos de T se EJECUTAN en el primario (todo o nada); verificador %s\n", // [MT-EJECUTA]
	                 Mt::Enganche::G().cfg.verifica ? "ACTIVO (KYTY_MT_VERIFICA=1: firma por draw y foto)" : "apagado"); // [MT-EJECUTA]
	g_ej_cmp = no == nullptr && Mt::Enganche::G().cfg.verifica; // [MT-EJECUTA]
	std::fflush(stdout); // [MT-EJECUTA]
	Mt::Ejecuta::g_activo = no == nullptr; // [MT-EJECUTA]
	return Mt::Ejecuta::g_activo; // [MT-EJECUTA]
} // [MT-EJECUTA]
void CommandProcessor::FotoMtPaso(const uint32_t* packet, uint32_t opcode) { // [MT-FOTO]
	auto& p = *m_foto_mt; // [MT-FOTO]
	if (p.leer && this != p.cp.get()) return; // (int-weave2-a: la serie ya hizo FotoMtPasoRapido) [MT-EJECUTA]
	if (this == p.cp.get()) { // (la pasada, en su hilo: la foto antes de este draw/dispatch, publicada en orden) // [MT-FOTO]
		if (p.abortar.load(std::memory_order_acquire)) return g_rep != nullptr ? g_rep->Cierra() : void(); // (hito 3: la serie acabo la DCB; sin fotos) [MT-EJECUTA]
		if (p.n >= Mt::Foto::TopeFotos) return void(++p.w_sobre_tope); // (tope por DCB: sin foto) // [MT-FOTO]
		if (!p.fotos[p.n]) p.fotos[p.n] = std::make_unique<Mt::Foto::Foto>(); // [MT-FOTO]
		auto& f = *p.fotos[p.n]; // [MT-FOTO]
		f.paquete = packet, f.opcode = opcode, f.anterior = m_chunk_last_opcode; // [MT-FOTO]
		if (p.verifica) f.rastro = p.rastro_pasada, FotoMtVigilaPaso(*p.esc_pasada, packet, opcode), f.n_escrituras = p.esc_pasada->n; // [MT-FOTO]
		if (p.n == 0) p.por_delta = g_rep != nullptr; // (int-weave-c, §40: con EJECUTA la foto va por delta; T la reconstruye) [MT-EJECUTA]
		if (p.por_delta) (void)FotoMtTomaDelta(p); // (f.e sin escribir: ni 7 KB por draw ni memoria fria) [MT-EJECUTA]
		else // [MT-EJECUTA]
		FotoMtToma(f.e); // [MT-FOTO]
		f.datos = Mt::DatosDraw::Ninguno; // (hito 1) [MT-EJECUTA]
		// (hito 2 de 3c, mt/corteT.h) un dispatch entre draws cierra el segmento abierto (en serie va entre esas draws) [MT-EJECUTA]
		if (g_foto_hilo != nullptr && Pm4ClassOf(opcode) != LiveCensus::Pm4Draw && g_foto_seg_draws != 0) // [MT-EJECUTA]
			Mt::ExtractorKyty::CuentaCorteT(Mt::CorteT::Razon::Dispatch), FotoMtCierraSegmento(true); // [MT-EJECUTA]
		if (g_rep != nullptr) { // (hitos 3 y 4) la foto con la direccion ORIGINAL; la draw a su tramo (lo graba un hilo T); un dispatch corta [MT-EJECUTA]
			f.pkt = packet, f.paquete = g_rep_copia.Original(packet), f.grabada = false, f.bindt = false, f.tramo = Mt::Reparto::Ninguno; // [MT-EJECUTA]
			f.parte = false; // [MT-EJECUTA]
			if (Pm4ClassOf(opcode) == LiveCensus::Pm4Draw) { // [MT-EJECUTA]
				f.tramo = g_rep->Agrega(static_cast<uint32_t>(p.n), 0); // [MT-EJECUTA]
				// (int-tramos) primera draw de un tramo: nada que partir; si no, un paquete Orden desde la anterior parte el segmento // [MT-EJECUTA]
				f.parte = g_rep_parte_pend && f.tramo != Mt::Reparto::Ninguno && (*g_rep)[f.tramo].primera != static_cast<uint32_t>(p.n); // [MT-EJECUTA]
				if (f.parte) g_rep_partes.fetch_add(1, std::memory_order_relaxed); // [MT-EJECUTA]
			} else g_rep->Cierra(), Mt::ExtractorKyty::CuentaCorteT(Mt::CorteT::Razon::Dispatch); // [MT-EJECUTA]
			g_rep_parte_pend = false; // [MT-EJECUTA]
			if (p.leer) { // (int-weave2-a) el indice compacto y el registro de registros de esta foto, antes de publicarla [MT-EJECUTA]
				const auto& vig = p.delta.Vigente(); // (la foto n entera: estado ANTES de la draw) [MT-EJECUTA]
				if (p.n == 0) g_salto_reg->Empieza(&vig); // [MT-EJECUTA]
				g_salto_reg->Apunta(static_cast<uint32_t>(p.n), &vig, nullptr, g_salto_paq); // [MT-EJECUTA]
				g_salto_ind[p.n] = Mt::Salto::Ind {f.paquete, f.tramo, static_cast<uint16_t>(std::min<uint32_t>(KYTY_PM4_LEN(packet[0]), 0xffffu)), 0}; // [MT-EJECUTA]
				if (Pm4ClassOf(opcode) == LiveCensus::Pm4Draw) { Mt::Extractor::Entrada w_en; const Mt::EntradaPm4::Estado w_es {vig.index_type_and_size, vig.num_instances, vig.index_base_addr, vig.draw_indirect_args_base_addr}; const uint64_t w_t = (vig.index_type_and_size & 3u) == 0 ? 2u : (vig.index_type_and_size & 3u) == 1 ? 4u : 1u; if (Mt::EntradaPm4::Decodifica(packet, w_es, w_en) != Mt::EntradaPm4::Bien) Mt::WeaveKyty::LectorCorta(); else if (Mt::WeaveKyty::Activo()) { auto w_lee = [&] { Mt::WeaveKyty::DrawW w_dw; FotoMtWeaveDrawW(packet, vig, w_dw); Mt::WeaveKyty::LectorDraw(vig.sh, static_cast<uint32_t>(p.n), w_en.indexada ? w_en.dir_indices : 0, !w_en.indexada ? 0 : w_en.indirecta ? uint64_t {vig.index_buffer_size} * w_t : uint64_t {w_en.cuenta} * w_t, w_en.indirecta ? w_en.gpu_args : 0, w_en.indirecta ? 20u : 0u, &vig.ctx, &vig.ucfg, &w_dw); }; Mt::WeaveKyty::LectorSeguro(w_lee); } } else Mt::WeaveKyty::LectorCorta(); // (int-weave2-b2: la draw a la parcela de los workers) // [MT-WEAVE]
			} // [MT-EJECUTA]
			p.publicadas.store(++p.n, std::memory_order_release); // [MT-EJECUTA]
			return; // [MT-EJECUTA]
		} // [MT-EJECUTA]
		// (paso 2 punto 3, KYTY_MT_BINDT=2) Los PreparedBindings de la draw, compuestos AQUI en T con la foto; la serie compara // [MT-FOTO]
		f.bindt = p.verifica && RenderExecutor::BindTModo() == 2 && Pm4ClassOf(opcode) == LiveCensus::Pm4Draw; // [MT-FOTO]
		if (FotoMt3a() && Pm4ClassOf(opcode) == LiveCensus::Pm4Draw) { // (paso 3a: medir el extractor en este hilo) // [MT-FOTO]
			auto&                      m  = Mt::EntradaPm4::M(); // [MT-FOTO]
			const auto                 t0 = std::chrono::steady_clock::now(); // [MT-FOTO]
			Mt::EntradaPm4::Estado     es {f.e.index_type_and_size, f.e.num_instances, f.e.index_base_addr, f.e.draw_indirect_args_base_addr}; // [MT-FOTO]
			Mt::Extractor::Entrada     en; // [MT-FOTO]
			const auto                 r = Mt::EntradaPm4::Decodifica(packet, es, en); // [MT-FOTO]
			// (log 20261216-031724: el extractor en cada draw, 116 ms/s, alargaba la pasada y el hilo de render la esperaba en // [MT-FOTO]
			// FotoMtTermina: gráfica de 12 a 20 ms/fot) Se extrae 1 draw de cada 8; los % salen de esa muestra. // [MT-FOTO]
			static thread_local uint32_t muestra = 0; // [MT-FOTO]
			f.grabada = false; // [MT-FOTO]
			g_rep_en_draw.fetch_add(1, std::memory_order_seq_cst); // (16/12, riesgo 3-4 tambien en la pasada: FotoMtTermina no da la DCB por acabada con la pasada dentro) [MT-EJECUTA]
			struct SalePasada { ~SalePasada() { g_rep_en_draw.fetch_sub(1, std::memory_order_seq_cst); } } sale_pasada; // [MT-EJECUTA]
			if (p.abortar.load(std::memory_order_seq_cst)) return; // [MT-EJECUTA]
			if (r == Mt::EntradaPm4::Bien && (g_foto_hilo != nullptr || (muestra++ & 7u) == 0)) { // (3b-2: todas) // [MT-FOTO]
				m.Suma(m.draws), m.Suma(m.medidas); // [MT-FOTO]
				bool           ind = false; // [MT-FOTO]
				uint32_t       grabado = 1; // [MT-FOTO]
				Mt::ExtractorKyty::FijaPaquete(packet, g_foto_seg_orden); // (hitos 1 y 2: CorteT y los datos de la draw) [MT-EJECUTA]
				const uint32_t mot = Mt::ExtractorKyty::MideDeFoto({&f.e.ctx, &f.e.ucfg, &f.e.sh}, g_foto_modos, m_renderer.GetGraphics(), // [MT-FOTO]
				                                                   m_renderer.GetRenderExecutor(), m_renderer.GetPipelineCache(), en, // [MT-FOTO]
				                                                   f.e.index_buffer_size, Mt::EntradaPm4::PasoIndirecto(packet), ind, // [MT-FOTO]
				                                                   FotoMt3b() ? &FotoMtSondeo(m_renderer) : nullptr, g_foto_hilo, &grabado, // [MT-FOTO]
				                                                   Mt::EntradaPm4::CuentaIndirecta(packet)); // [MT-FOTO]
				if (g_foto_hilo != nullptr && mot == 0) { // [MT-FOTO]
					if (grabado == 0) m.Suma(m.grabadas), f.grabada = true, ++g_foto_seg_draws; // [MT-FOTO]
					if (grabado == 0) f.seg = g_foto_seg_orden; // (3c-b: el segmento de T de esta draw, el que se cerrara con ese orden) [MT-EJECUTA]
					if (grabado == 0) f.datos = Mt::ExtractorKyty::UltimosDatos(); // (hito 1: sus datos propios) [MT-EJECUTA]
					else m.Suma(m.graba_corte[std::min<uint32_t>(grabado, 299)]); // [MT-FOTO]
				} // [MT-FOTO]
				if (mot == 255) m.Suma(m.seccion_llena); // [MT-FOTO]
				else if (mot == 0) m.Suma(m.grabables), (void)(ind && (m.Suma(m.grabables_indirectas), true)); // [MT-FOTO]
				else m.Suma(m.motivo[std::min<uint32_t>(mot, Mt::EntradaPm4::Medida::MaxMotivos - 1)]); // [MT-FOTO]
				if (g_foto_modos.paquetes) m.Suma(m.con_paquetes); // [MT-FOTO]
			} else if (r == Mt::EntradaPm4::Bien) { // [MT-FOTO]
				m.Suma(m.draws); // [MT-FOTO]
			} else { // [MT-FOTO]
				m.Suma(r == Mt::EntradaPm4::FormaRara ? m.forma_rara : m.no_es_draw); // [MT-FOTO]
			} // [MT-FOTO]
			m.Suma(m.ns, static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count())); // [MT-FOTO]
			if (g_foto_hilo != nullptr && !f.grabada) FotoMtCierraSegmento(true); // (3c-2: una draw sin grabar corta el segmento) // [MT-FOTO]
		} // [MT-FOTO]
		if (f.bindt) // [MT-FOTO]
			f.bindt_motivo = Mt::ExtractorKyty::BindingsDeFoto({&f.e.ctx, &f.e.ucfg, &f.e.sh}, m_renderer.GetGraphics(), m_renderer.GetRenderExecutor(), // [MT-FOTO]
			                                                   m_renderer.GetPipelineCache(), f.bindt_hash); // [MT-FOTO]
		p.publicadas.store(++p.n, std::memory_order_release); // [MT-FOTO]
		return; // [MT-FOTO]
	} // [MT-FOTO]
	const MtSerie::Mide mide(MtSerie::Paso); // (int-tramos) [MT-EJECUTA]
	if (!p.verifica) return; // (paso 3a sin VERIFICA: la serie no compara) // [MT-FOTO]
	// La serie (KYTY_MT_VERIFICA=1): la foto de este paquete (la siguiente con su direccion; un tramo que la serie no // [MT-FOTO]
	// recorre aqui, p. ej. una lista nativa, deja fotos sin usar) y el estado real comparado. // [MT-FOTO]
	auto&          st = Mt::Foto::S(); // [MT-FOTO]
	FotoMtVigilaPaso(*p.esc_serie, packet, opcode); // (lo hecho entre la decodificacion del draw y aqui) // [MT-FOTO]
	const uint64_t t0 = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); // [MT-FOTO]
	bool   resync = false; // [MT-FOTO]
	if (g_rep != nullptr) { // (hito 3) la pasada va por detras de la serie: lo publicado es de paquetes ya pasados (sin buscar: sin coste) [MT-EJECUTA]
		const size_t pub = p.publicadas.load(std::memory_order_acquire); // [MT-EJECUTA]
		if (pub <= g_rep_serie_k) p.cursor = std::max(p.cursor, pub); // [MT-EJECUTA]
		++g_rep_serie_k; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	const size_t ej_c0 = p.cursor; // (3c-b) [MT-EJECUTA]
	size_t i      = Mt::Foto::Busca(p.fotos, p.publicadas.load(std::memory_order_acquire), p.cursor, packet, resync); // [MT-FOTO]
	if (g_rep == nullptr) // (hito 3: con los hilos T la serie NUNCA espera a la pasada: sin foto, la draw la graba ella) [MT-EJECUTA]
	if (i == SIZE_MAX && !p.lista.load(std::memory_order_acquire)) { // (aun no publicada: esperar a la pasada) // [MT-FOTO]
		const auto e0 = std::chrono::steady_clock::now(); // [MT-FOTO]
		for (uint32_t k = 0; i == SIZE_MAX; ++k) { // [MT-FOTO]
			const bool acabada = p.lista.load(std::memory_order_acquire); // (antes de leer publicadas: la ultima vez, todas) // [MT-FOTO]
			i = Mt::Foto::Busca(p.fotos, p.publicadas.load(std::memory_order_acquire), p.cursor, packet, resync); // [MT-FOTO]
			if (acabada) break; // [MT-FOTO]
			if (k > 64) std::this_thread::yield(); // [MT-FOTO]
		} // [MT-FOTO]
		st.espera_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - e0).count()); // [MT-FOTO]
	} // [MT-FOTO]
	st.resync += resync; // [MT-FOTO]
	if (Mt::Ejecuta::g_activo) { // (3c-b, docs §31) la marca de esta draw y, en la primera de un segmento de T, su enganche [MT-EJECUTA]
		for (size_t k = ej_c0; i != SIZE_MAX && k < i; ++k) // (fotos grabadas que la serie no recorrio: otra ruta) [MT-EJECUTA]
			if (FotoMtGrabadaVista(*p.fotos[k]) && Pm4ClassOf(p.fotos[k]->opcode) == LiveCensus::Pm4Draw) ++Mt::Ejecuta::t.c.otra_ruta; // [MT-EJECUTA]
		const bool ej_f = i != SIZE_MAX && Pm4ClassOf(opcode) == LiveCensus::Pm4Draw; // [MT-EJECUTA]
		const bool ej_g = ej_f && FotoMtGrabadaSerie(p, i); // (hito 3: con hilos T, solo si su tramo llego a tiempo) [MT-EJECUTA]
		if (g_rep != nullptr && Pm4ClassOf(opcode) == LiveCensus::Pm4Draw) ++g_rep_draws_serie; // [MT-EJECUTA]
		// (hito 1) los datos propios de la draw: del mismo paquete y con la epoca de flips de ahora (si no: no se salta) [MT-EJECUTA]
		const auto* dat = ej_g ? Mt::ExtractorKyty::Datos(p.fotos[i]->datos) : nullptr; // [MT-EJECUTA]
		const bool  dat_ok = dat != nullptr && dat->paquete == packet && dat->seg == p.fotos[i]->seg && dat->epoca_flips == Mt::Flips::Epoca(); // [MT-EJECUTA]
		if (g_rep != nullptr && ej_g && dat_ok) ++g_rep_draws_a_tiempo; // [MT-EJECUTA]
		if (Mt::Ejecuta::Paso(packet, Pm4ClassOf(opcode) == LiveCensus::Pm4Draw, i != SIZE_MAX, ej_g, // [MT-EJECUTA]
		                      ej_g ? p.fotos[i]->seg : 0, Mt::Ejecuta::t, dat_ok)) // (§40: la foto solo se lee si es definitiva) [MT-EJECUTA]
			if (!FotoMtEjecutaSegmento(m_renderer, GetScheduler(), CurrentBuffer(), p, i)) Mt::Ejecuta::Devuelve(); // (hito 6: todo o nada) [MT-EJECUTA]
		if (Pm4ClassOf(opcode) == LiveCensus::Pm4Draw) ++g_ej_draws_serie; // [MT-EJECUTA]
		Mt::Ejecuta::t.con_firma = false; // [MT-EJECUTA]
		if (g_ej_cmp && Mt::Ejecuta::t.marcada && dat != nullptr) Mt::Ejecuta::t.con_firma = true, Mt::Ejecuta::t.firma = dat->firma; // (verificador: la compara EPD) [MT-EJECUTA]
	} // [MT-EJECUTA]
	if (Mt::Ejecuta::g_activo && !g_ej_cmp) return; // (hito 6: EJECUTA sin verificador: la serie no compara la foto) [MT-EJECUTA]
	if (i == SIZE_MAX) { // [MT-FOTO]
		++st.sin_foto; // [MT-FOTO]
	} else { // [MT-FOTO]
		if (p.por_delta) p.fotos[i]->e = FotoMtLector().En(p.delta, static_cast<uint32_t>(i)); // (int-weave-c, VERIFICA: la foto entera reconstruida para comparar) [MT-EJECUTA]
		const auto& f = *p.fotos[i]; // [MT-FOTO]
		++st.comparadas; // [MT-FOTO]
		const auto clase = Pm4ClassOf(opcode) == LiveCensus::Pm4Draw ? 1u : Pm4ClassOf(opcode) == LiveCensus::Pm4Dispatch ? 2u : 0u; // [MT-FOTO]
		if (clase == 2) { // (y al ejecutarse: DispatchDirect/Indirect comparan con esta foto el estado con que corre) // [MT-FOTO]
			if (p.pendiente != SIZE_MAX) ++st.efectivo_sin_ejecutar; // [MT-FOTO]
			p.pendiente = i; // [MT-FOTO]
		} // [MT-FOTO]
		if (f.bindt && clase == 1) RenderExecutor::BindTFoto(f.bindt_motivo, f.bindt_hash); // (paso 2: la compara la serie al preparar) // [MT-FOTO]
		if (clase == 1 && g_foto_hilo != nullptr) { // (3c-1: tramos de draws grabadas por T en el orden de la serie) // [MT-FOTO]
			auto& m = Mt::EntradaPm4::M(); // [MT-FOTO]
			static uint64_t tramo = 0; // (hilo de render) // [MT-FOTO]
			m.Suma(m.serie_draws); // [MT-FOTO]
			if (f.grabada) { // [MT-FOTO]
				m.Suma(m.serie_grabadas); // [MT-FOTO]
				if (tramo++ == 0) m.Suma(m.serie_tramos); // [MT-FOTO]
				if (tramo > m.serie_tramo_max.load(std::memory_order_relaxed)) m.serie_tramo_max.store(tramo, std::memory_order_relaxed); // [MT-FOTO]
			} else { // [MT-FOTO]
				tramo = 0; // [MT-FOTO]
			} // [MT-FOTO]
		} // [MT-FOTO]
		if (!FotoMtIgual(f.e)) ++st.dif_todo; // (todo el estado: lo de antes, para comparar) // [MT-FOTO]
		if (FotoMtIgualClase(f.e, clase)) { // [MT-FOTO]
			++st.iguales; // [MT-FOTO]
		} else { // [MT-FOTO]
			++st.diferencias; // [MT-FOTO]
			// La parte y el primer campo distintos (DiffNames) y, en user data de CS, el hueco y si el shader lo usa // [MT-FOTO]
			// (cs_regs.user_sgpr: los que lee). Al desglose; la primera vez, con valores y los dos rastros. // [MT-FOTO]
			const char* parte = "estado de draw"; // [MT-FOTO]
			char        campo[64] = "?"; // [MT-FOTO]
			const auto  primer = [&](const char* nm) { if (campo[0] == '?') std::snprintf(campo, sizeof campo, "%s", nm); }; // [MT-FOTO]
			uint32_t    off = 0, vf = 0, vr = 0; // [MT-FOTO]
			char        hueco[64] = ""; // [MT-FOTO]
			if (!(f.e.ctx == m_ctx)) { // [MT-FOTO]
				parte = "contexto", m_ctx.DiffNames(f.e.ctx, primer), (void)FotoMtPalabra(f.e.ctx, m_ctx, off, vf, vr); // [MT-FOTO]
			} else if (!(f.e.saved_ctx == m_saved_ctx)) { // [MT-FOTO]
				parte = "contexto guardado", primer("m_saved_ctx"), (void)FotoMtPalabra(f.e.saved_ctx, m_saved_ctx, off, vf, vr); // [MT-FOTO]
			} else if (!(f.e.ucfg == m_ucfg)) { // [MT-FOTO]
				parte = "uconfig", m_ucfg.DiffNames(f.e.ucfg, primer), (void)FotoMtPalabra(f.e.ucfg, m_ucfg, off, vf, vr); // [MT-FOTO]
			} else if (!FotoMtShaderIgual(f.e.sh, m_sh_ctx)) { // [MT-FOTO]
				parte = "shader", m_sh_ctx.DiffNames(f.e.sh, primer), (void)FotoMtPalabra(f.e.sh, m_sh_ctx, off, vf, vr); // [MT-FOTO]
				const auto& cf = f.e.sh.GetCs(); // [MT-FOTO]
				const auto& cr = m_sh_ctx.GetCs(); // [MT-FOTO]
				if (!FotoMtSgpr(cf.cs_user_sgpr, cr.cs_user_sgpr, cr.cs_regs.user_sgpr)) { // [MT-FOTO]
					const uint32_t usadas = std::min<uint32_t>(cr.cs_regs.user_sgpr, HW::UserSgprInfo::SGPRS_MAX); // [MT-FOTO]
					uint32_t       k      = 0; // [MT-FOTO]
					while (k < usadas && cf.cs_user_sgpr.value[k] == cr.cs_user_sgpr.value[k] && cf.cs_user_sgpr.type[k] == cr.cs_user_sgpr.type[k]) // [MT-FOTO]
						++k; // [MT-FOTO]
					if (k < usadas) // [MT-FOTO]
						std::snprintf(hueco, sizeof hueco, "/user data CS hueco %u de %u usados", k, usadas); // [MT-FOTO]
					else // [MT-FOTO]
						std::snprintf(hueco, sizeof hueco, "/count foto %u real %u", cf.cs_user_sgpr.count, cr.cs_user_sgpr.count); // [MT-FOTO]
				} // [MT-FOTO]
			} else { // [MT-FOTO]
				Mt::Foto::Estado real; // [MT-FOTO]
				FotoMtToma(real); // [MT-FOTO]
				const auto mira = [&](const char* nm, uint64_t a, uint64_t b) { // [MT-FOTO]
					if (a != b && campo[0] == '?') std::snprintf(campo, sizeof campo, "%s", nm), vf = static_cast<uint32_t>(a), vr = static_cast<uint32_t>(b); // [MT-FOTO]
				}; // [MT-FOTO]
				mira("num_instances", f.e.num_instances, real.num_instances); // [MT-FOTO]
				mira("index_type_and_size", f.e.index_type_and_size, real.index_type_and_size); // [MT-FOTO]
				mira("index_buffer_size", f.e.index_buffer_size, real.index_buffer_size); // [MT-FOTO]
				mira("index_base_addr", f.e.index_base_addr, real.index_base_addr); // [MT-FOTO]
				mira("draw_indirect_args_base_addr", f.e.draw_indirect_args_base_addr, real.draw_indirect_args_base_addr); // [MT-FOTO]
				mira("dispatch_indirect_args_base_addr", f.e.dispatch_indirect_args_base_addr, real.dispatch_indirect_args_base_addr); // [MT-FOTO]
				mira("de_count", f.e.de_count, real.de_count); // [MT-FOTO]
				mira("ce_count", f.e.ce_count, real.ce_count); // [MT-FOTO]
				mira("draw_run_skip", f.e.draw_run_skip, real.draw_run_skip); // [MT-FOTO]
				mira("context_state_pushed", f.e.context_state_pushed, real.context_state_pushed); // [MT-FOTO]
				mira("user_data_marker", static_cast<uint32_t>(f.e.user_data_marker), static_cast<uint32_t>(real.user_data_marker)); // [MT-FOTO]
				mira("predicate_skip", f.e.predicate_skip, real.predicate_skip); // [MT-FOTO]
				mira("synthetic_occlusion_counter", f.e.synthetic_occlusion_counter, real.synthetic_occlusion_counter); // [MT-FOTO]
			} // [MT-FOTO]
			char clave[128]; // [MT-FOTO]
			std::snprintf(clave, sizeof clave, "%s/%s/op 0x%02x%s", parte, campo, opcode, hueco); // [MT-FOTO]
			st.Suma(clave); // [MT-FOTO]
			static uint32_t volcados = 0; // (hilo de render) // [MT-FOTO]
			if (!p.dcb_volcada && volcados < 20) { // (la primera diferencia de cada DCB, 20 por partida) // [MT-FOTO]
				p.dcb_volcada = true; // [MT-FOTO]
				FotoMtVuelca(p, f, FotoMtVigilaDe(m_sh_ctx, m_draw_run_skip, m_num_instances), packet, opcode, ++volcados); // [MT-FOTO]
			} // [MT-FOTO]
			if (!st.hay_primera) { // [MT-FOTO]
				char rp[640], rs[640]; // [MT-FOTO]
				FotoMtRastro(f.rastro, packet, rp, sizeof rp); // [MT-FOTO]
				FotoMtRastro(p.rastro_serie, packet, rs, sizeof rs); // [MT-FOTO]
				std::snprintf(st.primera, sizeof st.primera, // [MT-FOTO]
				              "foto %zu de %zu, paquete %p opcode 0x%02x (anterior en la pasada 0x%02x): %s, campo %s%s, palabra +0x%x foto 0x%08x real 0x%08x; " // [MT-FOTO]
				              "paquetes antes del draw (palabras desde el draw:opcode) pasada%s | serie%s", // [MT-FOTO]
				              i, p.n, static_cast<const void*>(packet), opcode, f.anterior, parte, campo, hueco, off, vf, vr, rp, rs); // [MT-FOTO]
				st.hay_primera = true; // [MT-FOTO]
			} // [MT-FOTO]
		} // [MT-FOTO]
	} // [MT-FOTO]
	st.compara_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()) - t0; // [MT-FOTO]
} // [MT-FOTO]
// [MT-FOTO]
// (hilo de render, al empezar la DCB) Las tablas de los bloques de registros indirectos de `commands` y de sus IB, sucias // [MT-FOTO]
// (escritas por la GPU sin descargar: la serie las descargara) o limpias, con el estado de las caches de AHORA. // [MT-FOTO]
void CommandProcessor::FotoMtEscanea(Mt::Foto::Pasada& p, std::span<const uint32_t> commands, uint32_t nivel) { // [MT-FOTO]
	if (p.leer && this != p.cp.get()) return; // (int-weave2-a: lo hace el lector, no el render) [MT-EJECUTA]
	for (size_t at = 0; at < commands.size();) { // [MT-FOTO]
		const uint32_t h = commands[at]; // [MT-FOTO]
		if (h == 0x80000000u) { // [MT-FOTO]
			++at; // [MT-FOTO]
			continue; // [MT-FOTO]
		} // [MT-FOTO]
		const uint32_t len = KYTY_PM4_LEN(h); // [MT-FOTO]
		if ((h >> 30u) != 3u || len == 0 || len > commands.size() - at) return; // (lo de despues: sin escanear) // [MT-FOTO]
		const uint32_t  op = (h >> 8u) & 0xffu; // [MT-FOTO]
		const uint32_t* b  = commands.data() + at + 1; // [MT-FOTO]
		if ((op == Pm4::IT_SET_SH_REG_INDIRECT || op == Pm4::IT_SET_UCONFIG_REG_INDIRECT || op == Pm4::IT_SET_CONTEXT_REG_INDIRECT) && len == 5u) { // [MT-FOTO]
			const uint64_t addr  = (static_cast<uint64_t>(b[0]) & 0xfffffffcu) | (static_cast<uint64_t>(b[1]) << 32u); // [MT-FOTO]
			const uint64_t bytes = uint64_t {b[3] & 0x3fffu} * 8u; // [MT-FOTO]
			if (addr != 0 && bytes != 0) { // [MT-FOTO]
				const bool sucia = GetGpuResources().GetTextureCache().IsRegionGpuModified(addr, bytes) || // [MT-FOTO]
				                   GetGpuResources().GetBufferCache().HasGpuDirtyBytes(addr, bytes); // [MT-FOTO]
				(sucia ? p.tablas_sucias : p.tablas_limpias).push_back(addr); // [MT-FOTO]
			} // [MT-FOTO]
		} else if (op == Pm4::IT_INDIRECT_BUFFER && len == 4u && nivel < 4) { // (una rama, len 14: no se sigue) // [MT-FOTO]
			const auto* ib = reinterpret_cast<const uint32_t*>(b[0] | (static_cast<uint64_t>(b[1]) << 32u)); // [MT-FOTO]
			const uint32_t n = b[2] & 0xfffffu; // [MT-FOTO]
			if (ib == nullptr || n == 0) { // [MT-FOTO]
			} else if (!GetGpuResources().IsMapped(reinterpret_cast<uint64_t>(ib), uint64_t {n} * 4u)) { // [MT-FOTO]
				return; // (IB sin mapear: no se lee; lo de despues, sin escanear: la pasada para en sus tablas) // [MT-FOTO]
			} else { // [MT-FOTO]
				FotoMtEscanea(p, std::span<const uint32_t>(ib, n), nivel + 1); // [MT-FOTO]
			} // [MT-FOTO]
		} // [MT-FOTO]
		at += len; // [MT-FOTO]
	} // [MT-FOTO]
} // [MT-FOTO]
// [MT-FOTO]
// (hilo de render, al acabar cada parte de una DCB con foto) La pasada ya no lee la DCB: antes de que se de por completa // [MT-FOTO]
// (EOP) y su memoria se pueda reescribir o liberar. // [MT-FOTO]
// (int-tramos) Etiqueta / escritura / interrupcion a mitad de la DCB (WRITE_DATA, DMA_DATA, EOP/EOS/RELEASE_MEM, interrupcion de // [MT-EJECUTA]
// fin de pipe). Con la DCB copiada la pasada solo lee la copia y las tablas fotografiadas: el juego puede reescribir la DCB sin // [MT-EJECUTA]
// afectarla, asi que la pasada y los T SIGUEN (clase Orden: T parte el segmento). Lo unico que el juego puede reutilizar tras // [MT-EJECUTA]
// la etiqueta es la memoria de lo que la GPU ya paso: la serie publica su posicion (Cola::Pasa; ningun T empieza una draw por // [MT-EJECUTA]
// debajo: Sigue) y espera a que ningun T siga dentro de una draw por debajo (en_k, Dekker). Sin copia: como antes (FotoMtTermina). // [MT-EJECUTA]
void CommandProcessor::FotoMtEtiqueta() noexcept { // [MT-EJECUTA]
	if (m_foto_mt == nullptr || this == m_foto_mt->cp.get() || m_foto_mt->lista.load(std::memory_order_acquire)) return; // [MT-EJECUTA]
	if (m_foto_mt->leer && !g_rep_copiada.load(std::memory_order_acquire)) FotoMtEsperaCopia(); // (int-weave2-a: el juego puede reescribir la DCB tras la etiqueta) [MT-EJECUTA]
	if (g_rep == nullptr || !g_rep_copia.ok || g_rep_etiqueta_fin) return; // (sin copia: el FotoMtTermina de debajo, como antes) [MT-EJECUTA]
	const MtSerie::Mide mide(MtSerie::Etiqueta); // [MT-EJECUTA]
	const auto pos = static_cast<uint32_t>(std::min<uint64_t>(g_rep_serie_k, UINT32_MAX - 1)); // (draws/dispatches ya pasados = indice de la foto siguiente) [MT-EJECUTA]
	g_rep->Pasa(pos); // [MT-EJECUTA]
	std::atomic_thread_fence(std::memory_order_seq_cst); // [MT-EJECUTA]
	for (uint32_t i = 0; i < g_rep_hilos; ++i) // [MT-EJECUTA]
		for (uint32_t n = 0; g_rep_t[i].en_k.load(std::memory_order_seq_cst) < pos; ++n) // [MT-EJECUTA]
			if (n > 64) std::this_thread::yield(); // [MT-EJECUTA]
	++g_rep_etiquetas, t_etiqueta_hecha = true; // [MT-EJECUTA]
} // [MT-EJECUTA]
void CommandProcessor::FotoMtTermina() noexcept { // [MT-FOTO]
	if (std::exchange(t_etiqueta_hecha, false)) return; // (int-tramos) etiqueta ya tratada por FotoMtEtiqueta [MT-EJECUTA]
	if (m_foto_mt == nullptr || this == m_foto_mt->cp.get() || m_foto_mt->lista.load(std::memory_order_acquire)) return; // (la pasada misma: nada) // [MT-FOTO]
	const MtSerie::Mide mide(MtSerie::Termina); // (int-tramos) [MT-EJECUTA]
	if (m_foto_mt->leer && !g_rep_copiada.load(std::memory_order_acquire)) FotoMtEsperaCopia(); // (int-weave2-a) [MT-EJECUTA]
	if (m_foto_mt->leer && !g_rep_copia.ok) return; // (int-weave2-a: no copiable: sin pasada ni fotos; la siguiente DCB no espera) [MT-EJECUTA]
	// (hito 3) DCB copiada: la pasada solo lee su copia; los tramos que T no acabo antes de que la serie llegara no se usan. Sin [MT-EJECUTA]
	// espera: la pasada y los T dejan de hacer fotos y de grabar (abortar) y acaban por su cuenta. [MT-EJECUTA]
	if ((g_rep != nullptr || !m_foto_mt->verifica) && g_rep_copia.ok) { // (16/12: tambien sin EJECUTA y sin VERIFICA: nadie en la serie lee las fotos) [MT-EJECUTA]
		m_foto_mt->abortar.store(true, std::memory_order_seq_cst); // [MT-EJECUTA]
		++Mt::Foto::S().sin_espera; // [MT-EJECUTA]
		const auto d0 = std::chrono::steady_clock::now(); // [MT-EJECUTA]
		// (hito 6, riesgo 3-4) Ningun T sigue dentro de una draw (leyendo memoria del juego) cuando la DCB se da por acabada: // [MT-EJECUTA]
		// como mucho lo que tarda una draw en T (decenas de us), y solo si alguno estaba dentro. [MT-EJECUTA]
		for (uint32_t k = 0; g_rep_en_draw.load(std::memory_order_seq_cst) != 0; ++k) // [MT-EJECUTA]
			if (k > 64) std::this_thread::yield(); // [MT-EJECUTA]
		Mt::Foto::S().en_draw_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - d0).count()); // [MT-EJECUTA]
		return; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	const auto e0 = std::chrono::steady_clock::now(); // [MT-FOTO]
	m_foto_mt->lista.wait(false, std::memory_order_acquire); // [MT-FOTO]
	Mt::Foto::S().espera_cierre_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - e0).count()); // [MT-FOTO]
} // [MT-FOTO]
// [MT-FOTO]
void CommandProcessor::FotoMtEmpieza(std::span<const uint32_t> commands, bool sin_ccb) { // [MT-FOTO]
	const MtSerie::Mide mide(MtSerie::Empieza); // (int-tramos) [MT-EJECUTA]
	auto& st = Mt::Foto::S(); // [MT-FOTO]
	st.frame = static_cast<uint32_t>(m_renderer.GetGpu().GetFrameNum()); // [MT-FOTO]
	m_foto_mt = nullptr; // [MT-FOTO]
	if (Mt::Ejecuta::g_activo) Mt::Ejecuta::Anota(), Mt::Ejecuta::t.seg = 0; // (3c-b: nada marcado entre DCB) [MT-EJECUTA]
	if (!sin_ccb) { // (con CCB: el orquestador no la toma; sin foto) // [MT-FOTO]
		++st.dcbs_ccb; // [MT-FOTO]
		return; // [MT-FOTO]
	} // [MT-FOTO]
	if (!Mt::Enganche::G().cfg.verifica && !FotoMt3a()) return; // (revision bd82e0f5f, 1: sin VERIFICA ni 3a nadie usa las fotos) // [MT-FOTO]
	if (FotoMt3a()) FotoMt3aLog(); // [MT-FOTO]
	const auto t0 = std::chrono::steady_clock::now(); // [MT-FOTO]
	if (g_foto_mt == nullptr) { // (una vez: la pasada y su hilo; el hilo se para en el cierre, la pasada no se libera) // [MT-FOTO]
		g_foto_mt     = new Mt::Foto::Pasada(); // [MT-FOTO]
		g_foto_mt->cp = std::make_unique<CommandProcessor>(m_renderer, 0); // [MT-FOTO]
		g_foto_mt->cp->SetStateOnly(true); // [MT-FOTO]
		g_foto_mt->fotos.resize(Mt::Foto::TopeFotos); // (los punteros, no las fotos: el vector no se mueve con el hilo) // [MT-FOTO]
		st.bytes_foto = sizeof(Mt::Foto::Foto); // [MT-FOTO]
		st.bytes_estado = sizeof(Mt::Foto::Estado); // (int-weave-c) [MT-EJECUTA]
		std::thread([p = g_foto_mt] { // [MT-FOTO]
			LocalPlatform::SetThreadName("Kyty.Foto"); // [MT-FOTO]
			Tej::t_no_predict = true; // (sin predecir dispatches; g_gpu_state y g_gpu_thread de este hilo: nulo/false) // [MT-FOTO]
			uint64_t visto = 0; // [MT-FOTO]
			for (;;) { // [MT-FOTO]
				p->pedido.wait(visto, std::memory_order_acquire); // [MT-FOTO]
				visto = p->pedido.load(std::memory_order_acquire); // [MT-FOTO]
				if (p->parar.load(std::memory_order_acquire)) break; // (cierre) // [MT-FOTO]
				const auto   w0 = std::chrono::steady_clock::now(); // [MT-FOTO]
				auto&        pc = *p->cp; // [MT-FOTO]
				p->record.Clear(); // [MT-FOTO]
				Spec::t_record = &p->record; // (las escrituras a memoria de la pasada: a su registro) // [MT-FOTO]
				pc.m_foto_mt   = p; // [MT-FOTO]
				// (revision 3b-2, 2) Lector EBR de la cache de buferes durante toda la DCB (MideDeFoto, GrabaUltimaDeFoto y // [MT-FOTO]
				// los segmentos): VB/IB, V# y args indirectos se usan tras soltar el cerrojo; EraseRetired no destruye // [MT-FOTO]
				// nada retirado despues de abrirla (lo difiere, nunca espera: el render no se bloquea por ella). // [MT-FOTO]
				std::optional<BcMh::ReadSection> ebr; // [MT-FOTO]
				if (g_foto_hilo != nullptr) ebr.emplace(); // [MT-FOTO]
				Mt::ExtractorKyty::MideDeFotoNuevaDcb(); // (3b-1: las disposiciones del segmento medido, por DCB) // [MT-FOTO]
				Mt::ExtractorKyty::DatosNuevaDcb(); // (hito 1: los datos por draw de la DCB anterior ya no se leen) [MT-EJECUTA]
				if (g_foto_hilo != nullptr) g_foto_hilo->Abre(&Mt::ExtractorKyty::MideLayouts(), FotoMtCompletado()); // (3b-2: el segmento de la DCB) // [MT-FOTO]
				if (g_rep != nullptr) g_rep->Empieza(g_rep_hilos); // (hito 4: los hilos T empiezan a esperar tramos de esta DCB) [MT-EJECUTA]
				if (p->leer) { // (int-weave2-a) EL LECTOR (su Kyty.WeaveRead): la copia de la DCB, sus tablas e IB y el orden, fuera del render [MT-EJECUTA]
					const auto l0 = std::chrono::steady_clock::now(); // [MT-EJECUTA]
					const auto orig = p->commands; // [MT-EJECUTA]
					g_salto_paq = 0; // [MT-EJECUTA]
					const bool ok = g_rep_copia.Toma(orig.data(), orig.size(), &FotoMtGanchoOpaco, &FotoMtTablaCopiable); // [MT-EJECUTA]
					p->w_copia_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - l0).count()); // [MT-EJECUTA]
					if (!ok) { // (no copiable: sin pasada; la serie va por MT=0: no hay fotos) [MT-EJECUTA]
						p->w_rechazo = std::min<uint32_t>(g_rep_copia.rechazo, 0x100u), ++p->w_no_copiables; // [MT-EJECUTA]
						p->abortar.store(true, std::memory_order_release); // [MT-EJECUTA]
						p->commands = {}; // [MT-EJECUTA]
					} else { // [MT-EJECUTA]
						++p->w_copiadas, p->commands = std::span<const uint32_t>(g_rep_copia.datos); // [MT-EJECUTA]
						pc.FotoMtEscanea(*p, orig, 0); // (las tablas sucias/limpias con el estado de las caches al leer: la serie compara las fotografiadas) [MT-EJECUTA]
						for (const auto& x: g_rep_copia.inst) p->tablas_limpias.push_back(reinterpret_cast<uint64_t>(g_rep_copia.tablas.data() + x.desde)); // [MT-EJECUTA]
						std::sort(p->tablas_limpias.begin(), p->tablas_limpias.end()), std::sort(p->tablas_sucias.begin(), p->tablas_sucias.end()); // [MT-EJECUTA]
					} // [MT-EJECUTA]
					g_rep_copiada.store(true, std::memory_order_release); // (Termina / Etiqueta / tablas de la serie: la copia ya no lee la DCB) [MT-EJECUTA]
					g_rep_copiada.notify_all(); // [MT-EJECUTA]
					p->w_leer_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - l0).count()); // [MT-EJECUTA]
				} // [MT-EJECUTA]
				if (p->leer) Mt::WeaveKyty::LectorEmpiezaDcb(p->w_dcbs_lector++); // (int-weave2-b2) [MT-WEAVE]
				Pm4Execution execution; // [MT-FOTO]
				if (pc.Process(execution, p->commands) != Pm4ProcessResult::Complete) ++p->w_incompletas; // [MT-FOTO]
				if (p->leer) Mt::WeaveKyty::LectorCorta(); // (int-weave2-b2: la ultima parcela de la DCB) [MT-WEAVE]
				if (g_foto_hilo != nullptr) FotoMtCierraSegmento(false); // (el ultimo; aun no llegan a la GPU) // [MT-FOTO]
				if (g_rep != nullptr) g_rep->Fin(), g_rep->EsperaHilos(); // (hito 4: `lista` = la pasada Y todos los hilos T acabaron) [MT-EJECUTA]
				ebr.reset(); // [MT-FOTO]
				pc.m_foto_mt   = nullptr; // [MT-FOTO]
				Spec::t_record = nullptr; // [MT-FOTO]
				p->w_fotos += p->n, ++p->w_dcbs; // [MT-FOTO]
				p->w_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - w0).count()); // [MT-FOTO]
				p->lista.store(true, std::memory_order_release); // [MT-FOTO]
				p->lista.notify_all(); // [MT-FOTO]
			} // [MT-FOTO]
			p->salido.store(true, std::memory_order_release); // [MT-FOTO]
			p->salido.notify_all(); // [MT-FOTO]
		}).detach(); // [MT-FOTO]
		// (revision bd82e0f5f, 2) Al cerrar el juego, antes de los destructores estaticos registrados antes que esto: el hilo // [MT-FOTO]
		// acaba su DCB (si tiene una), sale del bucle y no vuelve a tocar nada; la pasada se queda (sin liberar). // [MT-FOTO]
		std::atexit([] { // [MT-FOTO]
			auto* p = g_foto_mt; // [MT-FOTO]
			p->lista.wait(false, std::memory_order_acquire); // [MT-FOTO]
			p->parar.store(true, std::memory_order_release); // [MT-FOTO]
			if (g_rep != nullptr) g_rep->Despierta(); // (hito 4: los hilos T salen) [MT-EJECUTA]
			p->pedido.fetch_add(1, std::memory_order_release); // [MT-FOTO]
			p->pedido.notify_one(); // [MT-FOTO]
			p->salido.wait(false, std::memory_order_acquire); // [MT-FOTO]
			for (uint32_t s = g_rep_salidos.load(std::memory_order_acquire); g_rep != nullptr && s < g_rep_hilos; s = g_rep_salidos.load(std::memory_order_acquire)) g_rep_salidos.wait(s); // [MT-EJECUTA]
		}); // [MT-FOTO]
	} // [MT-FOTO]
	auto& p = *g_foto_mt; // [MT-FOTO]
	if (p.parar.load(std::memory_order_acquire)) return; // (el juego se cierra: no se lanza otra pasada) // [MT-FOTO]
	static const bool ej_on0 = EjecutaActivo(); // [MT-EJECUTA]
	// (16/12) Sin espera: con los hilos T, o cuando nadie en la serie compara fotos (sin VERIFICA y sin EJECUTA: solo mide 3a). // [MT-EJECUTA]
	const bool sin_espera = g_rep != nullptr || (!ej_on0 && !Mt::Enganche::G().cfg.verifica); // [MT-EJECUTA]
	if (sin_espera && !p.lista.load(std::memory_order_acquire)) // (hito 3: la pasada o un T aun con la DCB anterior: esta va sin fotos; sin esperar) [MT-EJECUTA]
		return p.abortar.store(true, std::memory_order_release), ++st.ocupadas, void(++g_rep_dcb_ocupada); // [MT-EJECUTA]
	if (sin_espera && g_rep == nullptr) { // (16/12) DCB no copiable sin consumidor: sin pasada (no se espera nunca) [MT-EJECUTA]
		const auto c0 = std::chrono::steady_clock::now(); // [MT-EJECUTA]
		const bool ok = g_rep_copia.Toma(commands.data(), commands.size(), &FotoMtGanchoOpaco); // [MT-EJECUTA]
		if (!ok) ++g_rep_rechazo[std::min<uint32_t>(g_rep_copia.rechazo, 0x100u)]; // [MT-EJECUTA]
		st.copia_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - c0).count()); // [MT-EJECUTA]
		if (!ok) return void(++st.no_copiables); // [MT-EJECUTA]
	} // [MT-EJECUTA]
	if (!p.lista.load(std::memory_order_acquire)) { // (la DCB anterior aun en la pasada: se espera; no deberia: FotoMtTermina) // [MT-FOTO]
		const auto e0 = std::chrono::steady_clock::now(); // [MT-FOTO]
		p.lista.wait(false, std::memory_order_acquire); // [MT-FOTO]
		st.espera_inicio_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - e0).count()); // [MT-FOTO]
	} // [MT-FOTO]
	// Lo del hilo de la pasada (acabada: acquire de `lista`) a los contadores; recorte de las fotos de una DCB grande. // [MT-FOTO]
	st.pasada_ns += std::exchange(p.w_ns, 0), st.fotos += std::exchange(p.w_fotos, 0), st.dcbs += std::exchange(p.w_dcbs, 0); // [MT-FOTO]
	st.incompletas += std::exchange(p.w_incompletas, 0), st.sobre_tope += std::exchange(p.w_sobre_tope, 0); // [MT-FOTO]
	st.parcheadas += std::exchange(p.w_parcheadas, 0), st.corte_gpu += std::exchange(p.w_corte_gpu, 0); // [MT-FOTO]
	st.corte_escrita += std::exchange(p.w_corte_escrita, 0), st.corte_sin_escanear += std::exchange(p.w_corte_sin_escanear, 0); // [MT-FOTO]
	st.bytes_max = std::max<uint64_t>(st.bytes_max, uint64_t {p.n} * sizeof(Mt::Foto::Foto)); // [MT-FOTO]
	st.bytes_delta += std::exchange(p.w_bytes, 0); // (int-weave-c, §40) [MT-EJECUTA]
	st.copia_ns += std::exchange(p.w_copia_ns, 0), g_rep_dcb_copiada += std::exchange(p.w_copiadas, 0), g_salto_lector_ns += std::exchange(p.w_leer_ns, 0); // (int-weave2-a, del lector) [MT-EJECUTA]
	if (const uint64_t nc = std::exchange(p.w_no_copiables, 0); nc != 0) st.no_copiables += nc, g_rep_sin_pasada += nc, g_rep_rechazo[std::min<uint32_t>(p.w_rechazo, 0x100u)] += nc; // [MT-EJECUTA]
	for (size_t k = std::max(p.n, Mt::Foto::RecorteFotos); k < p.fotos.size() && p.fotos[k]; ++k) p.fotos[k].reset(); // [MT-FOTO]
	auto& pc = *p.cp; // [MT-FOTO]
	pc.CopyStateFrom(*this, false); // (el estado real al empezar la DCB) // [MT-FOTO]
	pc.SetChunking(0); // [MT-FOTO]
	pc.SetFlip({}); // [MT-FOTO]
	static const bool ej_on = EjecutaActivo(); // (3c-b: una vez) [MT-EJECUTA]
	if (ej_on && !p.leer) // (int-weave2-a: sin recorrer fotos en el render) (3c-b) fotos grabadas de la DCB anterior que la serie no recorrio [MT-EJECUTA]
		for (size_t k = p.cursor; k < p.n; ++k) Mt::Ejecuta::t.c.otra_ruta += FotoMtGrabadaVista(*p.fotos[k]) && Pm4ClassOf(p.fotos[k]->opcode) == LiveCensus::Pm4Draw; // [MT-EJECUTA]
	p.n = 0, p.cursor = 0, p.verifica = Mt::Enganche::G().cfg.verifica; // [MT-FOTO]
	if (ej_on) p.verifica = true; // (hito 6: la serie empareja fotos aunque no compare; g_ej_cmp decide la comparacion) [MT-EJECUTA]
	p.rastro_pasada = {}, p.rastro_serie = {}; // [MT-FOTO]
	p.dcb_volcada = false; // [MT-FOTO]
	p.pendiente   = SIZE_MAX; // [MT-FOTO]
	p.esc_pasada->n = 0, p.esc_pasada->ult = nullptr, p.esc_pasada->ult_op = 0; // [MT-FOTO]
	p.esc_pasada->prev = FotoMtVigilaDe(pc.m_sh_ctx, pc.m_draw_run_skip, pc.m_num_instances); // [MT-FOTO]
	p.esc_serie->n = 0, p.esc_serie->ult = nullptr, p.esc_serie->ult_op = 0; // [MT-FOTO]
	p.esc_serie->prev = FotoMtVigilaDe(m_sh_ctx, m_draw_run_skip, m_num_instances); // [MT-FOTO]
	if (FotoMt3a()) g_foto_modos = Mt::ExtractorKyty::CapturaModos(m_renderer.GetRenderExecutor()); // (antes de `pedido`) // [MT-FOTO]
	if (FotoMt3bGraba()) FotoMtCreaHilo(m_renderer); // (M: Vulkan, una vez; antes de `pedido`) // [MT-FOTO]
	if (Mt::WeaveKyty::Pedido() && !Mt::WeaveKyty::Activo()) // (int-weave2-b2: los workers del weave, una vez; excluyente con el modo 4) // [MT-WEAVE]
		(void)Mt::WeaveKyty::Arranca(m_renderer, kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 ? "el modo 4 (KYTY_SPECULATE=4 / KYTY_PAR_RENDER)" : CorteAcb::Wanted() ? "KYTY_CORTE_ACB" : nullptr); // [MT-WEAVE]
	for (auto& sg: g_foto_segs) Mt::GrabacionKyty::Suelta(sg); // (3c-2: aun sin ejecutar; la pasada anterior acabo: `lista`) // [MT-FOTO]
	g_foto_segs.clear(); // [MT-FOTO]
	if (g_rep != nullptr) FotoMtSueltaReparto(), g_rep->EmpiezaSerie(), g_rep_serie_k = 0; // (hitos 3 y 4) [MT-EJECUTA]
	if (Mt::WeaveKyty::Activo()) { // [MT-WEAVE] (int-weave2-b3) el render consume las parcelas (las suelta el); las de la pasada anterior, fuera
		static const bool consume = (Mt::WeaveKyty::RenderConsume(true), true); // [MT-WEAVE]
		(void)consume, FotoMtWeaveSueltaTodas(); // [MT-WEAVE]
	} // [MT-WEAVE]
	Mt::CopiaKyty::FijaObservacion(); // (int-cachet §41: la observacion del hilo de render al lanzar la pasada, antes que los T) [MT-EJECUTA]
	p.commands = commands; // [MT-FOTO]
	if (sin_espera && g_rep == nullptr) p.abortar.store(false, std::memory_order_relaxed), p.commands = std::span<const uint32_t>(g_rep_copia.datos); // (16/12: la copia ya tomada) [MT-EJECUTA]
	g_rep_tabla_mal = false; // [MT-EJECUTA]
	p.leer = g_rep != nullptr && g_salto_modo != 0 && !g_ej_cmp; // (int-weave2-a) el render solo encola: copia y recorrido, en el lector [MT-EJECUTA]
	if (p.leer) p.abortar.store(false, std::memory_order_relaxed), g_rep_gr = &GetGpuResources(), g_rep_copiada.store(false, std::memory_order_relaxed), g_salto_perdido = UINT32_MAX; // [MT-EJECUTA]
	if (p.leer) p.tablas_limpias.clear(), p.tablas_sucias.clear(); // [MT-EJECUTA]
	if (g_rep != nullptr && !p.leer) { // (hito 3) la pasada lee una COPIA de la DCB. (int-weave) Si no es copiable: SIN pasada; nunca se espera [MT-EJECUTA]
		p.abortar.store(false, std::memory_order_relaxed); // [MT-EJECUTA]
		const auto c0 = std::chrono::steady_clock::now(); // [MT-EJECUTA]
		g_rep_gr = &GetGpuResources(); // [MT-EJECUTA]
		const bool ok = g_rep_copia.Toma(commands.data(), commands.size(), &FotoMtGanchoOpaco, &FotoMtTablaCopiable); // [MT-EJECUTA]
		st.copia_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - c0).count()); // [MT-EJECUTA]
		if (ok) p.commands = std::span<const uint32_t>(g_rep_copia.datos), ++g_rep_dcb_copiada; // [MT-EJECUTA]
		else { // [MT-EJECUTA]
			++g_rep_rechazo[std::min<uint32_t>(g_rep_copia.rechazo, 0x100u)], ++st.no_copiables, ++g_rep_sin_pasada; // [MT-EJECUTA]
			p.abortar.store(true, std::memory_order_release); // [MT-EJECUTA]
			m_foto_mt = nullptr; // (esta DCB sin fotos: FotoMtTermina no hace nada) [MT-EJECUTA]
			st.render_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count()); // [MT-EJECUTA]
			return; // [MT-EJECUTA]
		} // [MT-EJECUTA]
	} // [MT-EJECUTA]
	p.tablas_limpias.clear(), p.tablas_sucias.clear(); // [MT-FOTO]
	FotoMtEscanea(p, commands, 0); // [MT-FOTO]
	if (g_rep != nullptr && !p.leer && g_rep_copia.ok) // (int-weave) las instantaneas de tablas de la copia: limpias por construccion (la serie las compara en su sitio) [MT-EJECUTA]
		for (const auto& x: g_rep_copia.inst) p.tablas_limpias.push_back(reinterpret_cast<uint64_t>(g_rep_copia.tablas.data() + x.desde)); // [MT-EJECUTA]
	std::sort(p.tablas_limpias.begin(), p.tablas_limpias.end()), std::sort(p.tablas_sucias.begin(), p.tablas_sucias.end()); // [MT-FOTO]
	p.publicadas.store(0, std::memory_order_relaxed); // [MT-FOTO]
	p.lista.store(false, std::memory_order_release); // [MT-FOTO]
	p.pedido.fetch_add(1, std::memory_order_release); // (al hilo de la pasada) // [MT-FOTO]
	p.pedido.notify_one(); // [MT-FOTO]
	m_foto_mt = &p; // (la serie de esta DCB compara) // [MT-FOTO]
	st.render_ns += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count()); // [MT-FOTO]
} // [MT-FOTO]
void CommandProcessor::ApplyContextStateOperation(ContextStateOperation operation) {
	{ // (sombras29, KYTY_RN_SOMBRAS_CULPABLE=1) un Clear / Pop cambia el sesgo y el modo de golpe: tipo 3 + operacion
		static const bool culp = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_CULPABLE"); return v != nullptr && v[0] == '1'; }();
		if (culp && operation != ContextStateOperation::Push)
			for (uint32_t i = 0; i < 7; ++i) {
				g_kyty_ras_quien[i][0].store(static_cast<uint64_t>(operation), std::memory_order_relaxed);
				g_kyty_ras_quien[i][1].store(3u, std::memory_order_relaxed);
				g_kyty_ras_quien[i][2].store(0, std::memory_order_relaxed);
			}
	}
	switch (operation) {
		case ContextStateOperation::Clear: m_ctx.Reset(); break;
		case ContextStateOperation::Push:
			EXIT_IF(m_context_state_pushed);
			m_saved_ctx            = m_ctx;
			m_context_state_pushed = true;
			break;
		case ContextStateOperation::Pop:
			EXIT_IF(!m_context_state_pushed);
			m_ctx                  = m_saved_ctx;
			m_saved_ctx            = {};
			m_context_state_pushed = false;
			break;
		case ContextStateOperation::PushClear:
			EXIT_IF(m_context_state_pushed);
			m_saved_ctx            = m_ctx;
			m_context_state_pushed = true;
			m_ctx.Reset();
			break;
		default: EXIT("unknown context state operation: %u\n", static_cast<uint32_t>(operation));
	}
}

void CommandProcessor::BufferInit() {
	GetScheduler().Begin(m_ctx, m_ucfg, m_sh_ctx);
}

void CommandProcessor::BufferFlush() {
	// (A speculation's work goes to the GPU at its commit, before the guest memory writes that follow it.)
	if (Spec::Current() != nullptr) return;
	RenderFases::Scope rf_(RenderFases::Envio); // (render-fases: nada fuera del hilo de render)
	GetScheduler().Flush();
}

[[nodiscard]] static bool E1OpenTickHasLabel(CommandScheduler& scheduler); // (E1, below)

void CommandProcessor::BufferFlushDeferrable() {
	if (Spec::Current() != nullptr) return;
	RenderFases::Scope rf_(RenderFases::Envio); // (render-fases)
	// (E1) A label in the open buffer: to the GPU now, as the PS5's command processor runs it.
	if (E1OpenTickHasLabel(GetScheduler())) {
		UnificadaEtiq::Nota(UnificadaEtiq::EnviosEtiqueta);
		GetScheduler().Flush();
		return;
	}
	GetScheduler().DeferrableFlush();
}

void CommandProcessor::BufferFlushAndWait() {
	RenderFases::Scope rf_(RenderFases::Envio); // (render-fases)
	GetScheduler().FlushAndWait();
}

void CommandProcessor::BufferWait() {
	BufferInit();
	GetScheduler().Finish();
}

void CommandProcessor::ResetDeCe() {
	m_de_count    = 0;
	m_ce_count    = 0;
	m_ce_complete = false;
}

void CommandProcessor::WaitCe() {
	if (m_ce_count <= m_de_count && !m_ce_complete) {
		SuspendPm4();
	}
}

void CommandProcessor::WaitDeDiff(uint32_t diff) {
	EXIT_IF(m_de_count > m_ce_count);
	if (m_ce_count - m_de_count >= diff) {
		SuspendPm4();
	}
}

void CommandProcessor::WaitForRewind(bool valid) {
	if (!valid) {
		SuspendPm4();
	}
}

void CommandProcessor::IncrementDe() {
	m_de_count++;
}

void CommandProcessor::IncrementCe() {
	m_ce_count++;
}

void CommandProcessor::WriteConstRam(uint32_t offset, const uint32_t* src, uint32_t dw_num) {
	memcpy(m_const_ram + offset / 4, src, static_cast<size_t>(dw_num) * 4);
	m_const_ram_used = std::min(std::max(m_const_ram_used, offset / 4 + dw_num), static_cast<uint32_t>(std::size(m_const_ram)));
}

void CommandProcessor::DumpConstRam(uint32_t* dst, uint32_t offset, uint32_t dw_num) {
	memcpy(dst, m_const_ram + offset / 4, static_cast<size_t>(dw_num) * 4);
	if (Scout::Running()) [[unlikely]] Scout::NoteHostWrite(reinterpret_cast<uint64_t>(dst), uint64_t {dw_num} * 4); // (weave)
}

// KYTY_NATIVE_MEMORY, at each flip (once a frame): what the guest wrote since the last sweep is seen
// (GpuResourceManager::SweepCpuWrites), and all the GPU wrote is put in guest memory before the game can learn the frame
// is done (GpuResourceManager::NativeFlushGpuWrites). Nothing otherwise.
static void NativeFlipSync(GpuResourceManager& resources, bool state_only) {
	if (state_only || !PageManager::NativeWriteWatch()) return;
	resources.NoteFlipForWatchStats(); // (ww2: the "Write watch+" line counts per frame)
	resources.SweepCpuWrites();
	resources.NativeFlushGpuWrites();
}

// (ww2, KYTY_WRITE_WATCH_MODE=poll) The last word each command processor wrote at an address (WriteGuestMemory: labels,
// end-of-pipe values), a slot an address (a collision forgets the older one). A WAIT_REG_MEM satisfied while memory
// holds exactly what a processor wrote there was satisfied by the GPU side - one queue's commands write a label,
// another's wait for it (Demon's Souls: the skinning and particle queues against the graphics queue) - and hands over
// nothing the game wrote: no sweep of the write watch after it (CommandProcessor::WaitRegMem). Anything else - a
// value the game wrote, an address never written here, one written in more than 64 bytes - sweeps as before.
// (The game writing, over a label of the GPU side, the very value last written there, as its own signal, would be
// missed: the same value says nothing new to a waiter on the console either.)
namespace {
struct ProcessorLabels {
	static constexpr size_t Slots = 4096;
	std::mutex              mutex;
	uint64_t                address[Slots] = {};
	uint32_t                word[Slots]    = {};

	static size_t SlotOf(uint64_t at) noexcept { return static_cast<size_t>((at >> 2u) * 0x9E3779B97F4A7C15ull >> 52u) % Slots; }

	void Note(uint64_t at, const void* src, uint32_t size) noexcept {
		if (size == 0 || size > 64 || (at & 3u) != 0 || (size & 3u) != 0) return;
		std::lock_guard lock(mutex);
		for (uint32_t offset = 0; offset < size; offset += 4) {
			const auto slot = SlotOf(at + offset);
			address[slot]   = at + offset;
			std::memcpy(&word[slot], static_cast<const uint8_t*>(src) + offset, 4);
		}
	}
	// Whether every word of [at, at + size) was last written here with the bytes of `value`.
	[[nodiscard]] bool Holds(uint64_t at, const void* value, uint32_t size) noexcept {
		if (size == 0 || (at & 3u) != 0 || (size & 3u) != 0) return false;
		std::lock_guard lock(mutex);
		for (uint32_t offset = 0; offset < size; offset += 4) {
			const auto slot = SlotOf(at + offset);
			if (address[slot] != at + offset || std::memcmp(&word[slot], static_cast<const uint8_t*>(value) + offset, 4) != 0)
				return false;
		}
		return true;
	}
};
ProcessorLabels g_processor_labels;

// (p7, C5: KYTY_P7_C5=1, local/p7-compat.h) Labels written when the GPU has run the work recorded before them: the
// write is a priority operation of the open command buffer's tick (CommandScheduler::DeferPriorityOperation: run in
// order, once that tick is complete), not a store at translation. A later immediate write of the command processor to
// an address with a label still pending goes the same way, behind it (the order of the two is kept). Only on the GPU
// thread, without speculation or KYTY_PAR_QUEUES (their own write logs) and without a recorder.
struct DeferredLabels {
	std::mutex                                                   mutex;
	std::unordered_map<uint64_t, std::pair<uint32_t, uint32_t>> pending; // address -> (labels pending, bytes)
	std::atomic<uint32_t>                                        count {0};
	CommandScheduler*                                            scheduler = nullptr;

	[[nodiscard]] bool Overlaps(uint64_t at, uint32_t size) {
		std::lock_guard lock(mutex);
		for (const auto& [address, entry]: pending)
			if (at < address + entry.second && address < at + size) return true;
		return false;
	}
};
DeferredLabels g_deferred_labels;

// (E1, KYTY_UNIFICADA_ETIQ; local/unificada-etiq.h) The labels written when the GPU has run the work before them, BY THE
// RENDER THREAD (never another thread: the store faults as today's, on the same thread), in translation order. The tick's
// deferred operation (CommandScheduler::DeferOperation) only marks one ready; the render thread writes the ready ones at
// the top of its loop (E1Land), after the pending protections (as at a label's sync point today). The shadow: address ->
// last value translated there, what the command processor reads meanwhile (ReadGuestMemory, WaitRegMem).
struct E1Label {
	uint64_t seq = 0, at = 0, value = 0, tick = 0;
	int64_t  t_ns  = 0;
	uint32_t size  = 0;
	int      lado  = 0;
	uint8_t  state = 0; // 0 GPU not done, 1 done (ready), 2 written
	uint64_t marca = 0;      // (E2) the helper's mark the label waits for (its bits copied in first); 0: none
	int64_t  t_ready_ns = 0; // (E2) when the GPU was done with it
	bool     mascara    = false; // (mascara-cull) the decal culling mask's label (0xa08830), deferred by KYTY_MASCARA_CULL
};
struct E1Shadow {
	uint32_t count = 0, size = 0;
	uint64_t value = 0;
};
struct E1State {
	std::mutex                                 mutex; // records' state (a deferred operation may run on another thread)
	std::deque<E1Label>                        records;
	uint64_t                                   next_seq = 1;
	std::unordered_map<uint64_t, E1Shadow>     shadow; // render thread only
	std::atomic<uint32_t>                      pending {0};
	std::atomic<uint32_t>                      ready {0};
	uint64_t                                   open_tick = 0; // the tick of the last label deferred
};
E1State g_e1;
// (E2, KYTY_UNIFICADA_BITS) The mark of the label being translated (WriteAtEndOfPipe -> DeferLabelWrite, render thread),
// and the resources whose copied readbacks E1WriteFront retires before a label that waited for its bits.
thread_local uint64_t t_e2_marca  = 0;
GpuResourceManager*   g_e2_resources = nullptr;
} // namespace

[[nodiscard]] static bool E1Pending() noexcept {
	return g_e1.pending.load(std::memory_order_acquire) != 0;
}

// (E1) A label's store, made now on the render thread: what WriteGuestMemory's immediate store does.
static void E1StoreNow(uint64_t at, uint64_t value, uint32_t size) {
	auto* dst = reinterpret_cast<void*>(at);
	if (PageManager::NativeWriteWatch() && !PageManager::WatchProtects())
		(void)Libs::LibKernel::Memory::TryPrepareHostWrite(at, size);
	std::memcpy(dst, &value, size);
	if (Scout::Running()) [[unlikely]] Scout::NoteWrite(dst, size, &value); // (weave)
	LiveCensus::Par2::Write(at);
	if (PageManager::WatchPolled() || Libs::Graphics::GpuResourceManager::NativeAllOn()) g_processor_labels.Note(at, &value, size);
	Spec::NoteHostWrite(at, size);
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0)
		for (uint32_t offset = 0; offset < size; offset += 4) Spec::NoteLabel(at + offset);
}

// (E1, render thread) Writes, in order from the oldest, the labels the GPU is done with; with `old_ns` > 0 also those
// pending longer than that (the safeguard); `all`: every one (an order a write / read / mode needs now). The protections
// pending are applied first: a game thread that sees the label and reads GPU-written pages faults and reads back, as when
// the label was written at its sync point.
static void E1WriteFront(int64_t old_ns, bool all, UnificadaEtiq::Cuenta forced_as) {
	if (!E1Pending()) return;
	const int64_t        now = UnificadaEtiq::NowNs();
	std::vector<E1Label> todo;
	{
		std::lock_guard lock(g_e1.mutex);
		for (auto& r: g_e1.records) {
			if (r.state == 2) continue;
			const bool old = old_ns > 0 && now - r.t_ns > old_ns;
			if (r.state != 1 && !all && !old) break; // (in order: nothing after a label not due yet)
			// (E2) Done on the GPU, its bits not yet in guest memory: held (the helper copies them right after the GPU).
			const bool bits_due = r.marca != 0 && !UnificadaBits::Lista(r.marca);
			if (r.state == 1 && bits_due && !all && !old) break;
			if (r.marca != 0) {
				if (bits_due) UnificadaBits::Nota(UnificadaBits::Salvaguardas, 1);
				else if (r.t_ready_ns != 0 && now - r.t_ready_ns > 20'000) { // (more than 20 us after the GPU: held)
					UnificadaBits::Nota(UnificadaBits::Retenidas, 1);
					UnificadaBits::NotaRetencion(now - r.t_ready_ns);
				}
			}
			if (r.state == 1) {
				g_e1.ready.fetch_sub(1, std::memory_order_relaxed);
			} else {
				UnificadaEtiq::Nota(all ? forced_as : UnificadaEtiq::Salvaguardas, r.lado);
			}
			if (r.mascara) MascaraCull::NotaEscrita(now - r.t_ns, bits_due || r.state != 1); // (mascara-cull)
			r.state = 2;
			todo.push_back(r);
		}
		while (!g_e1.records.empty() && g_e1.records.front().state == 2) g_e1.records.pop_front();
	}
	if (todo.empty()) return;
	// (E2) The bits' readbacks the helper copied in: retired here, before the label (their pages the CPU's), so the game's
	// settle after the label finds nothing to read back.
	if (g_e2_resources != nullptr && GuestGpu::IsGpuThread() &&
	    std::any_of(todo.begin(), todo.end(), [](const E1Label& r) { return r.marca != 0; })) {
		try {
			UnificadaBits::Nota(UnificadaBits::Retiradas, 1, g_e2_resources->GetBufferCache().RetirarCopiadas(true));
		} catch (...) {
		}
	}
	PageManager::FlushDeferredProtection();
	for (const auto& r: todo) {
		E1StoreNow(r.at, r.value, r.size);
		ParRender::EtiqPendSub(r.at, r.size); // (par-transicion: after the bytes)
		UnificadaEtiq::Nota(UnificadaEtiq::Escritas, r.lado);
		UnificadaEtiq::NotaLatencia(r.lado, now - r.t_ns);
		if (const auto found = g_e1.shadow.find(r.at); found != g_e1.shadow.end() && --found->second.count == 0)
			g_e1.shadow.erase(found);
		{
			std::lock_guard lock(g_deferred_labels.mutex);
			if (const auto found = g_deferred_labels.pending.find(r.at);
			    found != g_deferred_labels.pending.end() && --found->second.first == 0)
				g_deferred_labels.pending.erase(found);
		}
		g_deferred_labels.count.fetch_sub(1, std::memory_order_acq_rel);
		g_e1.pending.fetch_sub(1, std::memory_order_acq_rel);
	}
}

// (E1, render thread) The shadow at [at, at + size): 1 and `value` when a pending label covers it exactly (its last
// translated value), 0 when none touches it, -1 when one overlaps it partly.
static int E1ShadowRead(uint64_t at, uint32_t size, void* value) {
	if (const auto found = g_e1.shadow.find(at); found != g_e1.shadow.end() && found->second.size >= size) {
		std::memcpy(value, &found->second.value, size);
		return 1;
	}
	for (const auto& [address, entry]: g_e1.shadow)
		if (at < address + entry.size && address < at + size) return -1;
	return 0;
}

// (E1) The open command buffer holds a label deferred: it goes to the GPU when its submission ends (BufferFlushDeferrable),
// as the PS5's command processor runs it, not kept open behind the GPU's backlog.
[[nodiscard]] static bool E1OpenTickHasLabel(CommandScheduler& scheduler) {
	return E1Pending() && scheduler.Active() && g_e1.open_tick == scheduler.CurrentTick();
}

// (E1, render thread, top of its loop and while idle) Run the deferred operations the GPU is done with (they mark labels
// ready), send an open buffer a label has waited in for more than 1 ms, write the ready labels and, past the safeguard,
// the old ones; with par-render armed (its workers read memory, not the shadow): all. The [unificada-etiq] line.
static void E1Land() {
	// (mascara-cull) Its labels use E1 with KYTY_UNIFICADA_ETIQ off too: they are landed here while any is pending.
	if (UnificadaEtiq::Modo() == 0 && !E1Pending()) return;
	const int64_t now = UnificadaEtiq::NowNs();
	if (UnificadaEtiq::Modo() != 0) {
		UnificadaEtiq::Vuelta(LiveControl::g_flips.load(std::memory_order_relaxed), now);
		UnificadaBits::Vuelta(LiveControl::g_flips.load(std::memory_order_relaxed), now); // (E2)
	}
	if (!E1Pending() || g_deferred_labels.scheduler == nullptr) return;
	auto& scheduler = *g_deferred_labels.scheduler;
	// (par-transicion: armed, its workers do not read the pending ones - g_etiq_pend makes such a read a hole -: they are
	// written when the GPU is done, as unarmed, not forced ahead of it.)
	if (ParRender::Armed()) {
		if (!ParRender::Transicion()) {
			E1WriteFront(0, true, UnificadaEtiq::ForzadasOrden);
			return;
		}
		ParRender::g_tr_e1_kept.fetch_add(1, std::memory_order_relaxed);
	}
	scheduler.PopPendingOperations();
	if (scheduler.Active()) {
		bool open_old = false;
		{
			std::lock_guard lock(g_e1.mutex);
			for (const auto& r: g_e1.records)
				if (r.state == 0) {
					open_old = r.tick >= scheduler.CurrentTick() && now - r.t_ns > 1'000'000;
					break;
				}
		}
		if (open_old) {
			UnificadaEtiq::Nota(UnificadaEtiq::EnviosOcioso);
			scheduler.Flush();
		}
	}
	// (E2) The oldest label done on the GPU and held only for its bits: the helper copies them right after the GPU (tens of
	// microseconds), so the render thread waits for that here, at most 0.3 ms, rather than leaving the label for its next
	// turn (a whole submission's translation later). Counted as the render's cost of E2.
	// (mascara-cull) Only a copy already on its way (its prefetch command has run: MascaraCull::g_lanzada): the command
	// that begins it runs on this thread, so waiting for one not begun yet only lost the 0.3 ms.
	uint64_t held = 0;
	bool     held_mascara = false;
	{
		std::lock_guard lock(g_e1.mutex);
		for (const auto& r: g_e1.records) {
			if (r.state == 2) continue;
			if (r.state == 1 && r.marca != 0 && !UnificadaBits::Lista(r.marca)) {
				held         = r.marca;
				held_mascara = r.mascara;
			}
			break;
		}
	}
	if (held != 0 && MascaraCull::g_lanzada.load(std::memory_order_acquire) >= held) {
		const int64_t t0 = UnificadaEtiq::NowNs();
		while (!UnificadaBits::Lista(held) && UnificadaEtiq::NowNs() - t0 < 300'000) std::this_thread::yield();
		UnificadaBits::NotaEsperaRender(UnificadaEtiq::NowNs() - t0);
		if (held_mascara) MascaraCull::g_spin_ns.fetch_add(static_cast<uint64_t>(UnificadaEtiq::NowNs() - t0), std::memory_order_relaxed);
	}
	E1WriteFront(UnificadaEtiq::g_max_ns, false, UnificadaEtiq::Salvaguardas);
}

// (gpu-pm4, paso A) Granulas de 64 KiB de la memoria del juego importadas como VkBuffer para que la GPU escriba etiquetas.
// Se importan una vez y no se sueltan (las etiquetas del juego viven en memoria fija); una granula que falla queda
// marcada y va siempre por la CPU. Solo el hilo de la GPU graba (DeferLabelWrite exige IsGpuThread): sin cerrojo.
namespace {
struct GpuPm4Granule {
	VkBuffer       buffer = VK_NULL_HANDLE;
	VkDeviceMemory memory = VK_NULL_HANDLE;
	bool           failed = false;
};
constexpr uint64_t                                 kGpuPm4Granule = 64ull * 1024ull;
std::unordered_map<uint64_t, GpuPm4Granule>        g_gpu_pm4_granules;
std::chrono::steady_clock::time_point              g_gpu_pm4_last_report = std::chrono::steady_clock::now();

GpuPm4Granule& GpuPm4Import(GraphicContext& graphics, uint64_t base) {
	auto& g = g_gpu_pm4_granules[base];
	if (g.buffer != VK_NULL_HANDLE || g.failed) return g;
	auto&      vk     = VULKAN_HPP_DEFAULT_DISPATCHER;
	const auto device = static_cast<VkDevice>(graphics.device);
	const auto fail   = [&]() -> GpuPm4Granule& {
		if (g.buffer != VK_NULL_HANDLE) vk.vkDestroyBuffer(device, g.buffer, nullptr);
		if (g.memory != VK_NULL_HANDLE) vk.vkFreeMemory(device, g.memory, nullptr);
		g        = {};
		g.failed = true;
		GpuPm4::Add(GpuPm4::ImportFail);
		return g;
	};
	if (vk.vkGetMemoryHostPointerPropertiesEXT == nullptr || g_gpu_pm4_granules.size() > 4096) return fail();
	auto* host = reinterpret_cast<void*>(base);
	VkMemoryHostPointerPropertiesEXT host_props {};
	host_props.sType = VK_STRUCTURE_TYPE_MEMORY_HOST_POINTER_PROPERTIES_EXT;
	if (vk.vkGetMemoryHostPointerPropertiesEXT(device, VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT, host,
	                                           &host_props) != VK_SUCCESS ||
	    host_props.memoryTypeBits == 0)
		return fail();
	VkExternalMemoryBufferCreateInfo external {};
	external.sType       = VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO;
	external.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT;
	VkBufferCreateInfo info {};
	info.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	info.pNext       = &external;
	info.size        = kGpuPm4Granule;
	info.usage       = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
	info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	if (vk.vkCreateBuffer(device, &info, nullptr, &g.buffer) != VK_SUCCESS) return fail();
	VkMemoryRequirements req {};
	vk.vkGetBufferMemoryRequirements(device, g.buffer, &req);
	const uint32_t types = req.memoryTypeBits & host_props.memoryTypeBits;
	const auto&    mp    = graphics.physical_device_memory_properties;
	uint32_t       type  = UINT32_MAX;
	for (uint32_t k = 0; k < mp.memoryTypeCount && type == UINT32_MAX; ++k)
		if ((types & (1u << k)) != 0 && (mp.memoryTypes[k].propertyFlags & vk::MemoryPropertyFlagBits::eHostCoherent))
			type = k;
	if (type == UINT32_MAX || req.size > kGpuPm4Granule) return fail();
	VkImportMemoryHostPointerInfoEXT import_info {};
	import_info.sType        = VK_STRUCTURE_TYPE_IMPORT_MEMORY_HOST_POINTER_INFO_EXT;
	import_info.handleType   = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT;
	import_info.pHostPointer = host;
	VkMemoryAllocateInfo allocate {};
	allocate.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocate.pNext           = &import_info;
	allocate.allocationSize  = kGpuPm4Granule;
	allocate.memoryTypeIndex = type;
	if (vk.vkAllocateMemory(device, &allocate, nullptr, &g.memory) != VK_SUCCESS) return fail();
	if (vk.vkBindBufferMemory(device, g.buffer, g.memory, 0) != VK_SUCCESS) return fail();
	GpuPm4::Add(GpuPm4::ImportOk);
	return g;
}
} // namespace

bool GpuPm4RecordLabel(CommandScheduler& scheduler, CommandBuffer& buffer, uint64_t at, uint64_t value, uint32_t size) {
	GpuPm4Report();
	// vkCmdUpdateBuffer: desplazamiento y tamano multiplos de 4, sin cruzar la granula.
	const uint64_t base = at & ~(kGpuPm4Granule - 1);
	if ((size != 4 && size != 8) || (at & 3u) != 0 || at + size > base + kGpuPm4Granule) {
		GpuPm4::Add(GpuPm4::Refused);
		return false;
	}
	auto& g = GpuPm4Import(scheduler.Graphics(), base);
	if (g.failed) return false;
	scheduler.EndRendering();
	const vk::CommandBuffer cmd = buffer.HandleForFullBarrier();
	// Antes: todo lo grabado antes en el envio termina (como el fin de pipe del PS5) y sus escrituras se ven.
	vk::MemoryBarrier2 before {};
	before.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	before.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite;
	before.dstStageMask  = vk::PipelineStageFlagBits2::eCopy;
	before.dstAccessMask = vk::AccessFlagBits2::eTransferWrite;
	vk::DependencyInfo dep_before {};
	dep_before.memoryBarrierCount = 1;
	dep_before.pMemoryBarriers    = &before;
	cmd.pipelineBarrier2(dep_before);
	cmd.updateBuffer(vk::Buffer(g.buffer), at - base, size, &value);
	// Despues: la escritura visible para la CPU (memoria coherente; la CPU lee al sondear).
	vk::MemoryBarrier2 after {};
	after.srcStageMask  = vk::PipelineStageFlagBits2::eCopy;
	after.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
	after.dstStageMask  = vk::PipelineStageFlagBits2::eHost;
	after.dstAccessMask = vk::AccessFlagBits2::eHostRead;
	vk::DependencyInfo dep_after {};
	dep_after.memoryBarrierCount = 1;
	dep_after.pMemoryBarriers    = &after;
	cmd.pipelineBarrier2(dep_after);
	return true;
}

void GpuPm4Report() {
	if (!GpuPm4::Wanted()) return;
	const auto now = std::chrono::steady_clock::now();
	if (now - g_gpu_pm4_last_report < std::chrono::seconds(5)) return;
	g_gpu_pm4_last_report = now;
	uint64_t c[GpuPm4::CounterCount];
	for (int i = 0; i < GpuPm4::CounterCount; ++i) c[i] = GpuPm4::g_c[i].exchange(0, std::memory_order_relaxed);
	std::printf("[gpu-pm4] 5 s: KYTY_GPU_PM4=1 %s | etiquetas escritas por la GPU %llu, por la CPU (granula no importable) "
	            "%llu, rechazadas (tamano/alineacion) %llu | granulas importadas %llu, fallidas %llu (total %zu)\n",
	            GpuPm4::On() ? "ACTIVO" : "SIN EXTENSION o fabricante no NVIDIA/AMD: camino de la CPU",
	            static_cast<unsigned long long>(c[GpuPm4::Gpu]), static_cast<unsigned long long>(c[GpuPm4::CpuFallback]),
	            static_cast<unsigned long long>(c[GpuPm4::Refused]), static_cast<unsigned long long>(c[GpuPm4::ImportOk]),
	            static_cast<unsigned long long>(c[GpuPm4::ImportFail]), g_gpu_pm4_granules.size());
	std::fflush(stdout);
}

static bool DeferLabelWrite(CommandScheduler& scheduler, void* dst, const void* src, uint32_t size, bool allow_e1 = false,
                            bool mascara = false, RenderMutex* gpu_pm4_mutex = nullptr) {
	if (size == 0 || size > 8 || Spec::t_record != nullptr || Spec::Current() != nullptr || ParQueues::On() ||
	    ParRender::Armed() || !GuestGpu::IsGpuThread() || // (par-render: con KYTY_SPECULATE, solo si puede haber trabajadores)
	    CommandScheduler::ThreadRecorder() != nullptr || !scheduler.Active())
		return false;
	uint64_t value = 0;
	std::memcpy(&value, src, size);
	const auto at = reinterpret_cast<uint64_t>(dst);
	// (E1) Written by the render thread when the GPU is done (E1Land), with a shadow for the command processor: while
	// one is pending every deferred write goes this way (one order); C5's (priority thread) only with none pending.
	const uint32_t e1_pending = g_e1.pending.load(std::memory_order_acquire);
	// (mascara-cull) Its label always this way (E1 with its mark), whatever KYTY_UNIFICADA_ETIQ says.
	if (e1_pending != 0 ||
	    ((mascara || (allow_e1 && UnificadaEtiq::On())) && g_deferred_labels.count.load(std::memory_order_acquire) == 0)) {
		const int     lado = UnificadaEtiq::Lado();
		const auto    tick = scheduler.CurrentTick();
		uint64_t      seq  = 0;
		{
			std::lock_guard lock(g_e1.mutex);
			seq = g_e1.next_seq++;
			g_e1.records.push_back({.seq = seq, .at = at, .value = value, .tick = tick, .t_ns = UnificadaEtiq::NowNs(),
			                        .size = size, .lado = lado, .state = 0,
			                        .marca   = (allow_e1 || mascara) ? std::exchange(t_e2_marca, 0) : 0,
			                        .mascara = mascara});
		}
		auto& shadow = g_e1.shadow[at];
		shadow.count += 1;
		shadow.size  = std::max(shadow.size, size);
		std::memcpy(&shadow.value, &value, size);
		{
			std::lock_guard lock(g_deferred_labels.mutex);
			auto& entry  = g_deferred_labels.pending[at];
			entry.first += 1;
			entry.second = std::max(entry.second, size);
		}
		g_deferred_labels.scheduler = &scheduler;
		g_deferred_labels.count.fetch_add(1, std::memory_order_acq_rel);
		ParRender::EtiqPendAdd(at, size); // (par-transicion)
		g_e1.pending.fetch_add(1, std::memory_order_acq_rel);
		g_e1.open_tick = tick;
		UnificadaEtiq::Nota(UnificadaEtiq::Aplazadas, lado);
		// (Any thread may run it: it only marks the label ready; the render thread writes it.)
		scheduler.DeferOperation([seq] {
			std::lock_guard lock(g_e1.mutex);
			if (g_e1.records.empty() || seq < g_e1.records.front().seq) return;
			auto& r = g_e1.records[static_cast<size_t>(seq - g_e1.records.front().seq)];
			if (r.seq == seq && r.state == 0) {
				r.state      = 1;
				r.t_ready_ns = UnificadaEtiq::NowNs(); // (E2)
				g_e1.ready.fetch_add(1, std::memory_order_relaxed);
			}
		});
		return true;
	}
	if (mascara) return false; // (mascara-cull: only with its mark, through E1; else written now as before)
	{
		std::lock_guard lock(g_deferred_labels.mutex);
		auto& entry  = g_deferred_labels.pending[at];
		entry.first += 1;
		entry.second = std::max(entry.second, size);
	}
	g_deferred_labels.scheduler = &scheduler;
	g_deferred_labels.count.fetch_add(1, std::memory_order_acq_rel);
	ParRender::EtiqPendAdd(at, size); // (par-transicion)
	// (gpu-pm4, KYTY_GPU_PM4=1) La GPU escribe los bytes al final de su trabajo (misma posicion en el envio); la operacion
	// de compleción solo hace la contabilidad. Importacion fallida: la CPU como antes.
	bool by_gpu = false;
	if (GpuPm4::On() && gpu_pm4_mutex != nullptr) {
		// (como EmitGlobalBarrier: el bufer actual se graba con el RenderMutex, salvo la sombra sin mutex)
		std::optional<RenderLockGuard> lock;
		if (!TejLag::NoMutex()) lock.emplace(*gpu_pm4_mutex);
		by_gpu = GpuPm4RecordLabel(scheduler, scheduler.Current(), at, value, size);
	}
	if (GpuPm4::Wanted()) GpuPm4::Add(by_gpu ? GpuPm4::Gpu : GpuPm4::CpuFallback);
	scheduler.DeferPriorityOperation([at, value, size, by_gpu] {
		if (!by_gpu) std::memcpy(reinterpret_cast<void*>(at), &value, size);
		ParRender::EtiqPendSub(at, size); // (par-transicion: after the bytes)
		// (nativo4: also with KYTY_DS_NATIVE_ALL - a wait satisfied by a label the command processor wrote is no hand-over.)
		if (PageManager::WatchPolled() || Libs::Graphics::GpuResourceManager::NativeAllOn()) g_processor_labels.Note(at, &value, size);
		{
			std::lock_guard lock(g_deferred_labels.mutex);
			if (const auto found = g_deferred_labels.pending.find(at);
			    found != g_deferred_labels.pending.end() && --found->second.first == 0)
				g_deferred_labels.pending.erase(found);
		}
		g_deferred_labels.count.fetch_sub(1, std::memory_order_acq_rel);
	});
	return true;
}

// A guest memory write of the command processor: now, or when a speculative translation is committed
// (speculation-state.h), in order with its other writes.
// (etiq-lote) Set by the packet loop for a WRITE_DATA whose sync flush it passed over (EtiqLoteWriteData): its write goes
// to the protection worker (PageManager::DeferLabelBehindProtection) or, refused, the flush is made here first.
static thread_local bool t_etiq_write = false;
// (etiq-lote) The last label deferred so, for the WAIT_REG_MEM after it (EtiqLoteWait); cleared at any other packet that
// is not a draw / dispatch / state / NOP. And the value such a wait is satisfied with (CommandProcessor::WaitRegMem).
struct EtiqLoteLabel {
	uint64_t at = 0, value = 0;
	uint32_t size = 0;
};
static thread_local EtiqLoteLabel t_etiq_last;
static thread_local EtiqLoteLabel t_etiq_known;
static thread_local bool          t_etiq_propia = false; // (etiq-propia: this WRITE_DATA is the engine's own barrier)

static void WriteGuestMemory(void* dst, const void* src, uint32_t size) {
	MedirLotes::Break(); // (medir-lotes, KYTY_MEDIR_LOTES: corta el lote de draws; una carga si apagado)
	if (t_etiq_write) [[unlikely]] {
		t_etiq_write = false;
		const auto r = PageManager::DeferLabelBehindProtection(reinterpret_cast<uint64_t>(dst), src, size);
		if (r == PageManager::LabelDefer::Deferred) {
			// (ww2 / nativo4: the processor wrote it - as at the immediate store below -; the worker stores the bytes.)
			if (PageManager::WatchPolled() || Libs::Graphics::GpuResourceManager::NativeAllOn())
				g_processor_labels.Note(reinterpret_cast<uint64_t>(dst), src, size);
			Spec::NoteHostWrite(reinterpret_cast<uint64_t>(dst), size); // (etiq-otros: as the immediate store below)
			if (Scout::Running()) [[unlikely]] Scout::NoteWrite(dst, size, src); // (weave: its bytes from `src`; memory may not show them yet)
			t_etiq_last = {.at = reinterpret_cast<uint64_t>(dst), .value = 0, .size = size};
			std::memcpy(&t_etiq_last.value, src, size);
			EtiqLote::Nota(EtiqLote::Aplazadas);
			if (t_etiq_propia) EtiqPropia::g_aplazadas.fetch_add(1, std::memory_order_relaxed);
			t_etiq_propia = false;
			return;
		}
		t_etiq_propia = false;
		EtiqLote::Nota(r == PageManager::LabelDefer::NothingPending ? EtiqLote::SinNada
		               : r == PageManager::LabelDefer::Overlap      ? EtiqLote::RechSolape
		                                                            : EtiqLote::RechOff);
		// (As before: the sync flush - waited - the packet loop passed over, then the store.)
		PageManager::FlushDeferredProtection();
	}
	// (A state pass's: its record keeps it.)
	if (auto* record = Spec::t_record) {
		for (uint32_t offset = 0; offset < size; offset += 4) {
			uint32_t word = 0;
			std::memcpy(&word, static_cast<const uint8_t*>(src) + offset, 4);
			record->Journal(reinterpret_cast<uint64_t>(dst) + offset, word, 4);
		}
		return;
	}
	auto* spec = Spec::Current();
	// (p7, C5: an address a label is still pending for - written at GPU completion -: this write behind it.)
	if (spec == nullptr && g_deferred_labels.count.load(std::memory_order_acquire) != 0 &&
	    g_deferred_labels.scheduler != nullptr && GuestGpu::IsGpuThread() &&
	    g_deferred_labels.Overlaps(reinterpret_cast<uint64_t>(dst), size) &&
	    DeferLabelWrite(*g_deferred_labels.scheduler, dst, src, size)) {
		P7::Add(P7::LabelsOrdered);
		if (Scout::Running()) [[unlikely]] Scout::NoteWrite(dst, size, src); // (weave: written behind the pending label, its bytes from `src`)
		return;
	}
	// (E1) One that cannot go behind it (more than 8 bytes): the pending labels written first, in order.
	if (spec == nullptr && E1Pending() && GuestGpu::IsGpuThread() &&
	    g_deferred_labels.Overlaps(reinterpret_cast<uint64_t>(dst), size))
		E1WriteFront(0, true, UnificadaEtiq::ForzadasOrden);
	if (spec == nullptr) {
		// (KYTY_NATIVE_MEMORY: this store's write fault on a page a cache watches invalidated the caches there before the
		// bytes landed - a GPU-written page read back first -, ahead of the packets after it. No fault comes now, and the
		// next sweep may be after those packets: the same invalidation, made here.)
		// (raiz1, KYTY_WRITE_WATCH_MODE=protect - KYTY_RAIZ -: the store faults as without native memory; not here.)
		if (PageManager::NativeWriteWatch() && !PageManager::WatchProtects() && GuestGpu::IsGpuThread())
			(void)Libs::LibKernel::Memory::TryPrepareHostWrite(reinterpret_cast<uint64_t>(dst), size);
		std::memcpy(dst, src, size);
		if (Scout::Running()) [[unlikely]] Scout::NoteWrite(dst, size); // (weave: the command processor's write, WriteGuestMemory)
		LiveCensus::Par2::Write(reinterpret_cast<uint64_t>(dst)); // (thread1, KYTY_RENDER_STATS: measurement only)
		// (par1, KYTY_PAR_QUEUES=1: a queue of the other translating thread waiting at a WAIT_REG_MEM checks again.)
		if (ParQueues::On() && g_gpu_state != nullptr) g_gpu_state->ParWake();
		// (ww2: what a WAIT_REG_MEM there is satisfied by, g_processor_labels.)
		if (PageManager::WatchPolled() || Libs::Graphics::GpuResourceManager::NativeAllOn()) g_processor_labels.Note(reinterpret_cast<uint64_t>(dst), src, size);
		Spec::NoteHostWrite(reinterpret_cast<uint64_t>(dst), size);
		// (The labels a speculation's waits check: none without speculation.)
		if (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0)
			for (uint32_t offset = 0; offset < size; offset += 4) Spec::NoteLabel(reinterpret_cast<uint64_t>(dst) + offset);
		return;
	}
	for (uint32_t offset = 0; offset < size; offset += 4) {
		uint32_t word = 0;
		std::memcpy(&word, static_cast<const uint8_t*>(src) + offset, 4);
		spec->Journal(reinterpret_cast<uint64_t>(dst) + offset, word, 4);
	}
}

// Guest memory as the command processor reads it (a speculative translation sees its own pending writes).
// (E1) Set by ReadGuestMemory when the shadow gave the value (WaitRegMem's measure).
static thread_local bool t_e1_shadow = false;

template <typename T>
static T ReadGuestMemory(const T* address) {
	t_e1_shadow = false;
	// (A speculation's thread does not read what the GPU wrote: only the GPU thread's read fault reads it back.)
	if (Spec::Current() != nullptr && !GuestGpu::IsGpuThread() &&
	    Libs::LibKernel::Memory::ReadFaults(reinterpret_cast<uint64_t>(address), sizeof(T)))
		return Spec::Refuse("GPU-written guest memory"), T {};
	auto* spec = Spec::Current();
	if (spec == nullptr) {
		// (KYTY_NATIVE_MEMORY: a value GPU work wrote - a WAIT_REG_MEM on memory a shader or a copy writes - was read back
		// by this read's fault; no fault comes now: read back first, as the indirect arguments are.)
		// (raiz1, mode protect: the read faults as without native memory; not here.)
		if (PageManager::NativeWriteWatch() && !PageManager::WatchProtects() && GuestGpu::IsGpuThread())
			(void)Libs::LibKernel::Memory::SyncGpuCleanBacking(reinterpret_cast<uint64_t>(address), sizeof(T));
		// (E1) A label still to be written by the GPU's completion: its last translated value, as today's memory.
		if (E1Pending() && GuestGpu::IsGpuThread()) [[unlikely]] {
			T          shadow {};
			const auto r = E1ShadowRead(reinterpret_cast<uint64_t>(address), sizeof(T), &shadow);
			if (r == 1) {
				t_e1_shadow = true;
				UnificadaEtiq::Nota(UnificadaEtiq::LecturasSombra);
				return shadow;
			}
			if (r < 0) E1WriteFront(0, true, UnificadaEtiq::ForzadasOrden);
		}
		return *address;
	}
	static_assert(sizeof(T) % 4 == 0);
	// (par-transicion) A label deferred by the base (E1 / C5) not written yet: the render thread reads it in its order.
	if (ParRender::Transicion() && ParRender::EtiqPendHit(reinterpret_cast<uint64_t>(address), sizeof(T))) {
		ParRender::g_tr_hits.fetch_add(1, std::memory_order_relaxed);
		return Spec::Refuse("deferred label pending"), T {};
	}
	std::array<uint32_t, sizeof(T) / 4> words {};
	if (reinterpret_cast<uint64_t>(address) % 4 != 0 ||
	    !spec->ReadJournaled(reinterpret_cast<uint64_t>(address), static_cast<uint32_t>(words.size()), words.data(), false))
		return Spec::Refuse("memory the processor writes"), T {};
	T value;
	std::memcpy(&value, words.data(), sizeof(T));
	return value;
}

bool TestWaitRegMemValue(uint64_t value, uint64_t ref, uint64_t mask, uint32_t func) {
	switch (func) {
		case 0: return true;
		case 1: return (value & mask) < ref;
		case 2: return (value & mask) <= ref;
		case 3: return (value & mask) == ref;
		case 4: return (value & mask) != ref;
		case 5: return (value & mask) >= ref;
		case 6: return (value & mask) > ref;
		default: EXIT("unknown wait compare function: %" PRIu32 "\n", func);
	}

	return false;
}

// (rn-envio, KYTY_RN_ENVIO; native/rn/rn-envio.h) Los ganchos del modo HIBRIDO: la lista de un pase nativo se ejecuta en
// el primario del emulador (secundarios), en el sitio de su tramo de DCB; sus etiquetas y esperas van por el mismo camino
// que las del PM4 (E1 / P7 / escritura del CP, la sombra de E1 en las esperas). `u` = el CommandScheduler.
namespace RnEnvioGlue {
static void Ejecutar(void* u, const VkCommandBuffer* cbs, uint32_t n) {
	auto&          scheduler = *static_cast<CommandScheduler*>(u);
	const bool     mide      = RnEnvio::t_en_llamada; // (12-12 desglose del ancla de sombras puras)
	const uint64_t e0        = mide ? RnEnvio::AhoraNs() : 0;
	scheduler.EndRendering();
	auto&          cmd = scheduler.Current();
	const uint64_t e1  = mide ? RnEnvio::AhoraNs() : 0;
	// (dispatcher normal: con KYTY_VULKAN_RECORDING va al flujo del primario, en orden con lo traducido)
	cmd.Handle().executeCommands(n, reinterpret_cast<const vk::CommandBuffer*>(cbs));
	const uint64_t e2 = mide ? RnEnvio::AhoraNs() : 0;
	cmd.InvalidateGraphicsState(); // (tras un secundario el estado ligado del primario no vale)
	if (mide) {
		const uint64_t e3 = RnEnvio::AhoraNs();
		RnEnvio::g_ancla_ns[2].fetch_add(e1 - e0, std::memory_order_relaxed);
		RnEnvio::g_ancla_ns[3].fetch_add(e2 - e1, std::memory_order_relaxed);
		RnEnvio::g_ancla_ns[4].fetch_add(e3 - e2, std::memory_order_relaxed);
	}
}
static void Barrera(void* u, const VkDependencyInfo* d) {
	auto& scheduler = *static_cast<CommandScheduler*>(u);
	scheduler.EndRendering();
	VULKAN_HPP_DEFAULT_DISPATCHER.vkCmdPipelineBarrier2(static_cast<VkCommandBuffer>(scheduler.Current().Handle()), d);
}
// RELEASE_MEM con dato (fin de pipe, sin interrupcion): como write_label de CommandProcessor::ReleaseMem.
static void Etiqueta(void* u, uint64_t addr, uint64_t valor, uint32_t size) {
	auto& scheduler = *static_cast<CommandScheduler*>(u);
	auto* dst       = reinterpret_cast<void*>(addr);
	const bool e1   = UnificadaEtiq::Modo() != 0 && UnificadaEtiq::On();
	if (P7::LabelsAtCompletion() || e1) {
		if (e1 && !P7::LabelsAtCompletion()) {
			if (DeferLabelWrite(scheduler, dst, &valor, size, true)) return;
			UnificadaEtiq::Nota(UnificadaEtiq::Inmediatas);
		} else if (DeferLabelWrite(scheduler, dst, &valor, size)) {
			P7::Add(P7::LabelsDeferred);
			return;
		}
	}
	WriteGuestMemory(dst, &valor, size);
}
static void Escribir(void*, uint64_t addr, uint64_t valor, uint32_t size) {
	WriteGuestMemory(reinterpret_cast<void*>(addr), &valor, size);
}
// WAIT_REG_MEM: lo que lee el CP (la sombra de E1 incluida); no cumplido -> el tramo se suspende (sin esperar aqui).
static bool Esperar(void*, uint64_t addr, uint64_t ref, uint64_t mask, uint32_t func, uint32_t size) {
	uint64_t v = 0;
	if (size == 8) v = ReadGuestMemory(reinterpret_cast<const uint64_t*>(addr));
	else v = ReadGuestMemory(reinterpret_cast<const uint32_t*>(addr));
	if (TestWaitRegMemValue(v, ref, mask, func)) return true;
	// (E1: la sombra puede no cumplir y la memoria si, un valor que escribio el juego)
	uint64_t raw = 0;
	std::memcpy(&raw, reinterpret_cast<const void*>(addr), size == 8 ? 8u : 4u);
	return TestWaitRegMemValue(raw, ref, mask, func);
}
static uint64_t Marca(void* u) { return static_cast<CommandScheduler*>(u)->GetMasterSemaphore().CurrentTick(); }
static bool Completada(void* u, uint64_t m) { return static_cast<CommandScheduler*>(u)->GetMasterSemaphore().IsFree(m); }
static void EsperarGpu(void* u, uint64_t m) {
	// (hilos del juego al reciclar su pool, K fotogramas despues: ya completo casi siempre; si no, sondeo sin tocar la
	// cola, que es del hilo de render)
	auto& master = static_cast<CommandScheduler*>(u)->GetMasterSemaphore();
	while (!master.IsFree(m)) std::this_thread::yield();
}
// El estado de una imagen del emulador (VulkanImage::state): el layout que dejo lo traducido y el que deja el pase.
static bool LeerEstado(void*, const RnEnvio::Recurso& r, RnEnvio::Uso* out) {
	auto* img = static_cast<VulkanImage*>(r.emu);
	if (img == nullptr || !img->subresource_states.empty()) return false; // (por subrecurso: el seguimiento propio)
	out->etapa   = static_cast<VkPipelineStageFlags2>(img->state.pl_stage);
	out->acceso  = static_cast<VkAccessFlags2>(img->state.access_mask);
	out->layout  = static_cast<VkImageLayout>(img->state.layout);
	out->escribe = (out->acceso & (VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT |
	                               VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT |
	                               VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT)) != 0;
	return true;
}
static void FijarEstado(void*, const RnEnvio::Recurso& r, const RnEnvio::Uso* in) {
	auto* img = static_cast<VulkanImage*>(r.emu);
	if (img == nullptr || !img->subresource_states.empty()) return;
	img->state.pl_stage    = static_cast<vk::PipelineStageFlags2>(in->etapa);
	img->state.access_mask = static_cast<vk::AccessFlags2>(in->acceso);
	img->state.layout      = static_cast<vk::ImageLayout>(in->layout);
}
// (limpieza-pura) La transicion de la imagen de una limpieza nativa con la maquina de estados del emulador, en su primario.
static bool Transitar(void* u, const RnEnvio::Recurso& r) {
	auto& scheduler = *static_cast<CommandScheduler*>(u);
	scheduler.EndRendering();
	if (r.emu_tipo == 1) // (sombras-puras: textura fijada de un PS de sombra)
		return SombrasTex::Transitar(static_cast<uint32_t>(r.clave), static_cast<uint32_t>(r.clave >> 32u),
		                             reinterpret_cast<uint64_t>(r.imagen),
		                             static_cast<void*>(static_cast<VkCommandBuffer>(scheduler.Current().Handle())));
	return LimpiezaPura::Transitar(r.clave, reinterpret_cast<uint64_t>(r.imagen), static_cast<uint32_t>(r.uso.layout),
	                               static_cast<uint64_t>(r.uso.acceso),
	                               static_cast<void*>(static_cast<VkCommandBuffer>(scheduler.Current().Handle())));
}
// Una vez, en el hilo de render (CommandProcessor::Flip), con el dispositivo del emulador.
static void IniciarSiHace(CommandScheduler& scheduler) {
	if (RnEnvio::Modo() == 0 || RnEnvio::g_listo.load(std::memory_order_relaxed)) return;
	auto&                 g = scheduler.Graphics();
	RnEnvio::Dispositivo  d;
	d.device    = static_cast<VkDevice>(g.device);
	d.allocator = g.allocator;
	d.familia   = g.queue_family;
	d.cola      = static_cast<VkQueue>(g.queue);
	RnEnvio::Ganchos h;
	h.u            = &scheduler;
	h.ejecutar     = Ejecutar;
	h.barrera      = Barrera;
	h.etiqueta     = Etiqueta;
	h.escribir     = Escribir;
	h.esperar      = Esperar;
	h.marca        = Marca;
	h.completada   = Completada;
	h.esperar_gpu  = EsperarGpu;
	h.leer_estado  = LeerEstado;
	h.fijar_estado = FijarEstado;
	h.transitar    = Transitar;
	RnEnvio::Iniciar(d, h);
}
static void Flip(CommandScheduler& scheduler, bool state_only) {
	if (RnEnvio::Modo() == 0 || state_only || Spec::Current() != nullptr || !GuestGpu::IsGpuThread()) return;
	IniciarSiHace(scheduler);
	RnEnvio::NuevoFotograma();
	// (ESCENA NATIVA) recetas retiradas, tramos viejos, informe
	if (void* ex = RnEscena::g_ex.load(std::memory_order_acquire); ex != nullptr && RnEscena::g_fotograma != nullptr) RnEscena::g_fotograma(ex);
}
} // namespace RnEnvioGlue

// (etiq-lote, local/etiq-lote.h) A WRITE_DATA of 1-2 words (a label) whose sync flush the packet loop may pass over: its
// store goes to the protection worker, behind the no-access ranges (WriteGuestMemory, t_etiq_write). The conditions of
// DeferLabelWrite (no speculation, record, recorder, KYTY_PAR_QUEUES; the GPU thread) and no native memory, no C5 label
// pending there.
static bool EtiqLoteWait(const uint32_t* packet, uint32_t remaining_dw, uint32_t opcode);
// (etiq-propia, local/etiq-lote.h EtiqPropia) The engine's own GPU barrier (0x912a00): the label of this WRITE_DATA lies in
// the DCB's own memory (within 4 MB of the packet) and the next packet (NOPs passed over) is a WAIT_REG_MEM on it that its
// value satisfies. Nothing but that wait reads it.
// (etiq-propia 2, 12-08) Why it never matched (log 20261208-060704-451: 0/s): AgcDcbWaitRegMem (libs/agc.cpp) wraps the
// WAIT_REG_MEM between two Agc internal data packets (SET_UCONFIG_REG R=1 to AGC_INTERNAL_DATA_REGISTER 0x342, begin
// tag + address / end tag), so the packet after the WRITE_DATA is that SET_UCONFIG_REG, not the wait. Those markers
// write no memory and wait for nothing: passed over like NOPs. (And the barrier of 0x912a00 itself - sel 0, flags 0 -
// writes its label with RELEASE_MEM - 0x1d18830 -> 0x1d0a920 AgcCbReleaseMem 0x28 -, NOT WRITE_DATA: the WRITE_DATA
// ones are 0x912890 / 0x912bc0 - 0x1d18830(cb, 3, 0x13, 2, label, 1): EVENT_WRITE 7, EVENT_WRITE 0x10, ACQUIRE_MEM,
// WRITE_DATA 2 words dst 4 -, followed by AgcDcbWaitRegMem(cb, 0, 3|5, 1, 0, label, 1, mask, 400).)
static bool EtiqPropiaPattern(const uint32_t* packet, uint32_t remaining_dw, uint32_t count, uint64_t dst, uint32_t size) {
	const auto here = reinterpret_cast<uint64_t>(packet);
	if ((dst > here ? dst - here : here - dst) >= (4ull << 20u)) return EtiqPropia::Nota(EtiqPropia::RLejos), false;
	uint32_t at = count + 2;
	for (int hops = 0; hops < 8 && at < remaining_dw; ++hops) {
		const uint32_t header = packet[at];
		if ((header >> 30u) == 2u) { // (type-2 filler)
			++at;
			continue;
		}
		if ((header >> 30u) != 3u) return EtiqPropia::Nota(EtiqPropia::ROtroPaquete), false;
		const uint32_t op  = (header >> 8u) & 0xffu;
		const uint32_t len = KYTY_PM4_LEN(header);
		if (op == Pm4::IT_NOP && KYTY_PM4_R(header) == Pm4::R_ZERO) {
			at += len;
			continue;
		}
		if (op == Pm4::IT_SET_UCONFIG_REG && at + len <= remaining_dw &&
		    Libs::Graphics::Gen5::AgcIsInternalDataPacket(header, packet + at + 1)) {
			at += len;
			continue;
		}
		if (op != Pm4::IT_WAIT_REG_MEM && op != Pm4::IT_WAIT_REG_MEM_64)
			return EtiqPropia::Nota(EtiqPropia::ROtroPaquete), false;
		// EtiqLoteWait's test on this label's value (t_etiq_last as the handler would set it; restored).
		const auto saved_last  = t_etiq_last;
		const auto saved_known = t_etiq_known;
		t_etiq_last            = {.at = dst, .value = 0, .size = size};
		std::memcpy(&t_etiq_last.value, &packet[4], size);
		const bool ok = EtiqLoteWait(packet + at, remaining_dw - at, op);
		t_etiq_last   = saved_last;
		t_etiq_known  = saved_known;
		if (!ok) EtiqPropia::Nota(EtiqPropia::REspera);
		return ok;
	}
	return EtiqPropia::Nota(EtiqPropia::ROtroPaquete), false;
}

static bool EtiqLoteWriteData(const uint32_t* packet, uint32_t remaining_dw, bool state_only, bool speculating) {
	t_etiq_propia = false;
	const bool lote = EtiqLote::On();
	if (!lote && !EtiqPropia::On()) return false;
	const uint32_t count = (packet[0] >> 16u) & 0x3fffu;
	if (count < 3 || count > 4 || remaining_dw < count + 2) return false;
	const uint32_t control = packet[1];
	const uint32_t dst_sel = ((control >> 30u) & 0x1u) | ((control >> 7u) & 0x1eu);
	if (dst_sel != 0 && dst_sel != 2 && dst_sel != 4 && dst_sel != 5 && dst_sel != 6) return false;
	const bool     one  = ((control >> 16u) & 0x1u) != 0;
	const uint64_t dst  = packet[2] | (static_cast<uint64_t>(packet[3]) << 32u);
	const uint32_t size = one ? 4u : (count - 2) * 4u;
	if (dst < 0x10000 || (dst & 3u) != 0) return false;
	if (!lote) {
		// (etiq-propia) Only the engine's own barrier; any other label flushes as before. (A 1-word write of several
		// words, `one`, is not this pattern.)
		if (one || size > 8 || !EtiqPropiaPattern(packet, remaining_dw, count, dst, size)) {
			EtiqPropia::g_otras.fetch_add(1, std::memory_order_relaxed);
			EtiqPropia::Line();
			return false;
		}
		EtiqPropia::g_patron.fetch_add(1, std::memory_order_relaxed);
		EtiqPropia::Line();
		t_etiq_propia = true;
	}
	// (etiq-otros, 12-03) The refusals by motive ([etiq-lote] line). Log 20261203-023426-691: every label of side B was
	// refused here by the native memory test alone (otros == etiquetas WRITE_DATA, 2 434 345): KYTY_NATIVE_MEMORY=1 is on by
	// default, but in KYTY_WRITE_WATCH_MODE=protect (KYTY_RAIZ, the user's default) the write watchers protect read-only
	// again and the processor's own store is a plain memcpy (no TryPrepareHostWrite, no sweep that would take the worker's
	// store for a game write): the same as without native memory, which this was built for. Poll / sweep modes stay out.
	EtiqLote::Cuenta motivo = EtiqLote::Cuentas;
	if (state_only || speculating || Spec::t_record != nullptr || Spec::Current() != nullptr ||
	    ParRender::Armed()) // (par-render: con KYTY_SPECULATE, solo si puede haber trabajadores)
		motivo = EtiqLote::RechEspec;
	else if (ParQueues::On())
		motivo = EtiqLote::RechParQ;
	else if (!GuestGpu::IsGpuThread() || CommandScheduler::ThreadRecorder() != nullptr)
		motivo = EtiqLote::RechHilo;
	else if (PageManager::NativeWriteWatch() && !PageManager::WatchProtects())
		motivo = EtiqLote::RechNativa;
	else if (g_deferred_labels.count.load(std::memory_order_acquire) != 0 && g_deferred_labels.Overlaps(dst, size))
		motivo = EtiqLote::RechC5;
	if (motivo != EtiqLote::Cuentas) {
		EtiqLote::Nota(motivo);
		t_etiq_propia = false;
		return false;
	}
	return true;
}

// (etiq-lote) A WAIT_REG_MEM on the label just deferred (t_etiq_last) whose condition that label's value satisfies: no
// flush (it does not block: nothing the guest can observe happens here) and CommandProcessor::WaitRegMem takes that value
// (t_etiq_known) instead of memory's, which the worker may not have stored yet.
static bool EtiqLoteWait(const uint32_t* packet, uint32_t remaining_dw, uint32_t opcode) {
	const auto last = t_etiq_last;
	if (last.size == 0) return false;
	const bool     is64 = opcode == Pm4::IT_WAIT_REG_MEM_64;
	const uint32_t len  = is64 ? 9u : 7u;
	if (KYTY_PM4_LEN(packet[0]) != len || remaining_dw < len || KYTY_PM4_R(packet[0]) != 0u) return false;
	const uint32_t ctrl = packet[1];
	if ((ctrl & 0x10u) == 0) return false;
	const uint32_t wait_op = is64 ? (((ctrl >> 8u) & 0x1u) | ((ctrl >> 5u) & 0x6u)) : (((ctrl >> 8u) & 0x3u) | ((ctrl >> 4u) & 0xcu));
	if ((wait_op & ~1u) != 0) return false;
	const uint32_t func = ctrl & 0x7u;
	if (func == 0 || func == 7) return false;
	const uint64_t align = is64 ? 0x7u : 0x3u;
	const uint64_t addr  = (packet[2] & ~align) | (static_cast<uint64_t>(packet[3] & 0x3ffffu) << 32u);
	const uint32_t wsize = is64 ? 8u : 4u;
	if (addr < last.at || addr + wsize > last.at + last.size) return false;
	uint64_t value = 0;
	std::memcpy(&value, reinterpret_cast<const uint8_t*>(&last.value) + (addr - last.at), wsize);
	const uint64_t ref  = is64 ? (packet[4] | (static_cast<uint64_t>(packet[5]) << 32u)) : packet[4];
	const uint64_t mask = is64 ? (packet[6] | (static_cast<uint64_t>(packet[7]) << 32u)) : packet[5];
	if (!TestWaitRegMemValue(value, ref, mask, func)) return false;
	t_etiq_known = {.at = addr, .value = value, .size = wsize};
	return true;
}

template <typename T>
void CommandProcessor::WaitRegMem(uint32_t func, const T* addr, T ref, T mask, uint32_t poll,
                                  uint32_t wait_op) {
	EXIT_IF(addr == nullptr);
	if ((wait_op & ~1u) != 0) {
		EXIT("unsupported wait_reg_mem operation: 0x%08" PRIx32 "\n", wait_op);
	}

	(void)poll;
	BreakComputeChain();
	// (etiq-lote) Satisfied by the label just deferred to the protection worker (EtiqLoteWait): its value, not memory's.
	T value {};
	if (t_etiq_known.size == sizeof(T) && t_etiq_known.at == reinterpret_cast<uint64_t>(addr)) [[unlikely]] {
		std::memcpy(&value, &t_etiq_known.value, sizeof(T));
		t_etiq_known = {};
	} else {
		value = ReadGuestMemory(addr);
	}
	// (E1) Read from the shadow: satisfied there - an avoided wait for the GPU when memory does not have it yet - or by
	// what memory holds (a value the game wrote), as today's memory would be either.
	const bool e1_shadow = t_e1_shadow;
	if (e1_shadow) {
		t_e1_shadow = false;
		const T raw = *addr;
		if (TestWaitRegMemValue(value, ref, mask, func)) {
			if (!TestWaitRegMemValue(raw, ref, mask, func)) UnificadaEtiq::Nota(UnificadaEtiq::EsperasSombra);
		} else if (TestWaitRegMemValue(raw, ref, mask, func)) {
			value = raw;
		}
	}
	// (A speculation's, satisfied by what memory holds: satisfied at its commit too, Spec::WaitCheck. By its pending
	// writes: they come first; by a previous speculation's: its chain reads.)
	if (auto* spec = Spec::Current(); spec != nullptr && TestWaitRegMemValue(value, ref, mask, func) &&
	                                  !spec->JournalIntersects(reinterpret_cast<uint64_t>(addr), sizeof(T)))
		spec->waits.push_back({reinterpret_cast<uint64_t>(addr), ref, mask, func, static_cast<uint32_t>(sizeof(T))});
	if (!TestWaitRegMemValue(value, ref, mask, func)) {
		// A speculation's: a hole on a label the processor writes (the commit waits there; what work of the GPU queues
		// writes before the label is checked against what the speculation read). On memory only the CPU writes it
		// stops: what the guest writes before is for the commands after it (a new speculation starts at the wait when
		// it is satisfied: GuestGpu::Process).
		if (Spec::Current() != nullptr) {
			if (Spec::IsLabel(reinterpret_cast<uint64_t>(addr))) return Spec::Refuse("wait");
			// (tej F1c, solo la sombra: la espera se supone cumplida y la traduccion sigue; los paquetes desde aqui se
			// cuentan aparte como "con espera supuesta". KYTY_TEJ_ESPERA=0: se para como antes.)
			if (Tej::t_side == 2 && Tej::AssumeWait(reinterpret_cast<uint64_t>(addr), static_cast<uint64_t>(value),
			                                        static_cast<uint64_t>(ref), func))
				return;
			// (traduccion-mt2) En Kyty.Acb2 (KYTY_TRADUCCION_MT=1): la espera la hace este hilo, no el de render. Cumplida
			// en el plazo: hueco (como las etiquetas del procesador): la traduccion sigue y el commit, en orden, ejecuta la
			// espera ya cumplida en el hilo de render con su barrido de escrituras de la CPU (trabajo diferido en bloque);
			// lo que ese barrido encuentre escrito lo comprueba el commit de los segmentos de despues (RAIZ). No cumplida:
			// se para como antes.
			if (Envio2::t_acb2 && Envio3::Mode() == 1 && Envio2::Acb2WaitBudgetNs() != 0) {
				const auto t0 = std::chrono::steady_clock::now();
				for (uint32_t spin = 0;; ++spin) {
					const T now = *static_cast<const volatile T*>(addr);
					std::atomic_thread_fence(std::memory_order_acquire);
					if (TestWaitRegMemValue(now, ref, mask, func)) {
						Envio2::Add(Envio2::g_totals.acb2_waits_ok);
						Envio2::Add(Envio2::g_totals.acb2_wait_ns, static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
						                                               std::chrono::steady_clock::now() - t0).count()));
						return Spec::Refuse("wait (CPU, esperada en Acb2)");
					}
					const auto spent = static_cast<uint64_t>(
					    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
					if (spent >= Envio2::Acb2WaitBudgetNs() || Envio2::g_render_waiting.load(std::memory_order_relaxed) != 0) {
						Envio2::Add(Envio2::g_totals.acb2_waits_timeout);
						Envio2::Add(Envio2::g_totals.acb2_wait_ns, spent);
						break;
					}
					if (spin < 64) std::this_thread::yield();
					else std::this_thread::sleep_for(std::chrono::microseconds(50));
				}
			}
			return Spec::Stop("wait on memory the CPU writes");
		}
		if (Tej::t_side == 1) Tej::RenderWait(reinterpret_cast<uint64_t>(addr), false); // (tej F1c: el render tuvo que esperar)
		UnificadaEtiq::Nota(UnificadaEtiq::SuspTraductor); // (E1: the render waits at a WAIT_REG_MEM)
		if (AcbDiag::On()) // (acb-diag (d))
			AcbDiag::NoteWaitUnsat(static_cast<uint32_t>(m_interrupt_event_id), reinterpret_cast<uint64_t>(addr), static_cast<uint64_t>(value),
			                       static_cast<uint64_t>(ref), static_cast<uint64_t>(mask), func);
		LiveTrace::Event(LiveTrace::FrontSuspend, reinterpret_cast<uint64_t>(addr),
		                 (static_cast<uint64_t>(value) << 32u) | static_cast<uint32_t>(ref));
		SuspendPm4();
	} else if (Spec::Current() == nullptr) { // (a speculation's commit publishes them)
		if (Tej::t_side == 1) Tej::RenderWait(reinterpret_cast<uint64_t>(addr), true); // (tej F1c: ya cumplida al llegar)
		if (AcbDiag::On()) AcbDiag::NoteWaitMet(reinterpret_cast<uint64_t>(addr)); // (acb-diag4)
		LiveCensus::Par2::Waited(reinterpret_cast<uint64_t>(addr)); // (thread1, KYTY_RENDER_STATS: measurement only)
		// (KYTY_NATIVE_MEMORY: what the guest wrote before the label it waited for, seen before the packets after it.)
		// (ww2, KYTY_WRITE_WATCH_MODE=poll: not when the value that satisfies the wait is one a command processor wrote
		// there itself - the game handed nothing over through this label -, g_processor_labels.)
		// (nativo4, KYTY_DS_NATIVE_ALL: the same test - such a wait skips the native write-watch sweep.)
		const bool processor_label = (PageManager::WatchPolled() || Libs::Graphics::GpuResourceManager::NativeAllOn()) &&
		                             (e1_shadow || // (E1: a label the processor wrote, still pending)
		                              g_processor_labels.Holds(reinterpret_cast<uint64_t>(addr), &value, static_cast<uint32_t>(sizeof(T))));
		GetGpuResources().SweepCpuWrites(processor_label ? GpuResourceManager::SweepReason::ProcessorWait
		                                                 : GpuResourceManager::SweepReason::Handover);
		BdaDirtyRegions::Publish();
		// KYTY_SCOUT=2 (with the weave): a wait the scout passes, on a word another writer changed (Scout::CheckWait).
		if (Scout::Mode() == 2 && !IsAsyncComputeQueue() && Scout::Running()) [[unlikely]]
			Scout::CheckWait(addr, sizeof(T));
	}
}

template void CommandProcessor::WaitRegMem<uint32_t>(uint32_t, const uint32_t*, uint32_t, uint32_t,
                                                     uint32_t, uint32_t);
template void CommandProcessor::WaitRegMem<uint64_t>(uint32_t, const uint64_t*, uint64_t, uint64_t,
                                                     uint32_t, uint32_t);

static void PrefetchXprBits(uint64_t label, GpuResourceManager& resources); // (lab1 p7b2, below)

// (mascara-cull, KYTY_MASCARA_CULL; local/mascara-cull.h) The WRITE_DATA (a 64-bit 1) after the decal culling's dispatches
// (0xa08830: 0xa20ce0 per group, then 0x912960 -> the label *(view+0x120)+0x200): the masks those dispatches wrote are
// read back right behind them (one command for this thread, run between packets; the helper copies the bytes in when the
// GPU is done) and the label is held by E1 until they are in guest memory - the PS5's order, the data then the label -.
// The game waits for it in 0x8351b0 (helping with jobs) instead of faulting in 0xadac62. False: written now, as before.
static bool MascaraAtLabel(void* dst, const uint32_t* src, CommandScheduler& scheduler, GpuResourceManager& resources) {
	thread_local std::vector<std::pair<uint64_t, uint64_t>> ranges;
	if (!MascaraCull::TakePending(ranges)) return false;
	MascaraCull::Informe();
	if (g_gpu_state == nullptr || !scheduler.Active() || ParQueues::On() || ParRender::Armed() ||
	    CommandScheduler::ThreadRecorder() != nullptr ||
	    (g_deferred_labels.count.load(std::memory_order_acquire) != 0 && !E1Pending())) {
		MascaraCull::g_inmediatas.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	Parpadeo7::JoinRanges(ranges);
	uint64_t bytes = 0;
	for (const auto& r: ranges) bytes += r.second;
	g_e2_resources       = &resources;
	const uint64_t marca = UnificadaBits::Pedir();
	const int64_t  ns    = MascaraCull::NowNs();
	if (!g_gpu_state->PostCommand([&resources, spans = ranges, ns, marca] { resources.PrefetchGuestReads(spans, ns, marca); })) {
		UnificadaBits::Hecha(marca); // (the GPU thread stopping: nothing to wait for)
		MascaraCull::g_inmediatas.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	t_e2_marca = marca;
	if (!DeferLabelWrite(scheduler, dst, src, 8, false, true)) {
		t_e2_marca = 0; // (its copy still goes: the game's read then finds the bytes in, or the copy on its way)
		MascaraCull::g_inmediatas.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	MascaraCull::g_etiquetas.fetch_add(1, std::memory_order_relaxed);
	MascaraCull::g_rangos.fetch_add(ranges.size(), std::memory_order_relaxed);
	MascaraCull::g_bytes.fetch_add(bytes, std::memory_order_relaxed);
	return true;
}

void CommandProcessor::WriteData(uint32_t* dst, const uint32_t* src, uint32_t dw_num,
                                 uint32_t write_control) {
	if (m_foto_mt != nullptr) FotoMtEtiqueta(); // (int-tramos: sin acabar la pasada; la linea de abajo no hace nada entonces) [MT-EJECUTA]
	if (m_foto_mt != nullptr) FotoMtTermina(); // (etiqueta/interrupcion: el juego puede reescribir la DCB; la pasada antes acaba) // [MT-FOTO]
	const uint32_t dst_sel = ((write_control >> 30u) & 0x1u) | ((write_control >> 7u) & 0x1eu);
	const bool     write_one_address = ((write_control >> 16u) & 0x1u) != 0;

	switch (dst_sel) {
		case 0:
		case 2:
		case 4:
		case 5:
		case 6: break;
		default: EXIT("unsupported writeData destination selector 0x%02" PRIx32 "\n", dst_sel);
	}
	if (dw_num == 0) {
		return;
	}
	if (!m_state_only && Spec::Current() == nullptr && CullNativo::HayPendientes()) {
		// (paso 2b) La etiqueta del XPR (un 1 de 64 bits) con culls nativos pendientes: la escribe el grupo de hilos detras de
		// los bits; el hilo de render no espera. Solo sin la sombra de etiquetas del procesador (WatchPolled / NativeAllOn,
		// que la anotan para los WAIT_REG_MEM) ni el aplazamiento de etiq-lote; si no, se espera como antes.
		// (paso 2c) La sombra de etiquetas (WatchPolled / NativeAllOn) ya no lo impide: el grupo de hilos anota la etiqueta en
		// ella al escribirla (g_nota_etiqueta, ProcessorLabels::Note tiene su cerrojo). Cada otra razon, contada.
		int no = -1;
		if (write_one_address || dw_num != 2 || src[0] != 1 || src[1] != 0) no = CullNativo::ENoForma;
		else if (t_etiq_write) no = CullNativo::ENoEtiqLote;
		else if (g_deferred_labels.count.load(std::memory_order_acquire) != 0) no = CullNativo::ENoDiferidas;
		else if (E1Pending()) no = CullNativo::ENoE1;
		else if (ParQueues::On()) no = CullNativo::ENoParColas;
		else if (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0) no = CullNativo::ENoEspec;
		if (CullNativo::g_nota_etiqueta == nullptr)
			CullNativo::g_nota_etiqueta = [](uint64_t at, uint64_t valor) {
				if (PageManager::WatchPolled() || Libs::Graphics::GpuResourceManager::NativeAllOn()) g_processor_labels.Note(at, &valor, 8);
			};
		if (no < 0 && CullNativo::AplazarEtiqueta(reinterpret_cast<uint64_t>(dst), 1u)) return;
		CullNativo::NotaEtiqNo(no);
		CullNativo::AntesDeEtiqueta();
	}
	LiveTrace::Event(LiveTrace::LabelWrite, reinterpret_cast<uint64_t>(dst),
	                 src[write_one_address ? dw_num - 1 : 0] | uint64_t {2} << 56u);
	if (AcbDiag::On() && !m_state_only && dw_num <= 2) { // (acb-diag (b): WRITE_DATA de etiqueta, visible ya)
		uint64_t v = src[0];
		if (dw_num == 2 && !write_one_address) v |= uint64_t {src[1]} << 32u;
		AcbDiag::NoteLabel(1, reinterpret_cast<uint64_t>(dst), v, false, static_cast<uint32_t>(m_interrupt_event_id), Spec::Current() != nullptr);
	}
	// (lab1 p7b2) The XPR labels are a WRITE_DATA, not an end-of-pipe write: 0x912960 -> 0x1d18830(cb, 0, 0x53, 2,
	// label, 1) takes its "param_4 == 2" branch, DcbWriteData(cb, 4, 0, label, &1, 2 dwords) (Ghidra, eboot 01.007.000).
	// parpadeo7 only looked at WriteAtEndOfPipe, so it never met one (logs 054809 / 062037: "del XPR 0"). Same check
	// here, before the 1 is written: a 64-bit 1 to one address range.
	if (Parpadeo7::On() && !m_state_only && !write_one_address && dw_num == 2 && src[0] == 1 && src[1] == 0 &&
	    Spec::Current() == nullptr)
		PrefetchXprBits(reinterpret_cast<uint64_t>(dst), GetGpuResources());
	// (mascara-cull) The decal culling mask's label: held until the mask is in guest memory.
	if (MascaraCull::On() && !m_state_only && !write_one_address && dw_num == 2 && src[0] == 1 && src[1] == 0 &&
	    Spec::Current() == nullptr && Spec::t_record == nullptr && !t_etiq_write && GuestGpu::IsGpuThread() &&
	    MascaraAtLabel(dst, src, GetScheduler(), GetGpuResources()))
		return;

	if (write_one_address) {
		WriteGuestMemory(dst, src + dw_num - 1, sizeof(uint32_t));
	} else {
		WriteGuestMemory(dst, src, dw_num * sizeof(uint32_t));
	}
}

void CommandProcessor::WriteReferenceClock(uint64_t dst_address, uint32_t num_bytes) {
	if (dst_address == 0 || (num_bytes != sizeof(uint32_t) && num_bytes != sizeof(uint64_t)) ||
	    (dst_address & (num_bytes - 1u)) != 0) {
		EXIT("invalid reference-clock copy, dst=0x%016" PRIx64 " size=%u\n", dst_address,
		     num_bytes);
	}
	// (A state pass's record cannot tell the clock its commit reads.)
	if (auto* record = Spec::t_record) return record->NoteWritten(dst_address, num_bytes);
	const auto value = Sync::ReadReferenceClock();
	WriteGuestMemory(reinterpret_cast<void*>(dst_address), &value, num_bytes);
	LOGF("\t copy_data reference clock: dst=0x%016" PRIx64 " value=0x%016" PRIx64 " size=%u\n",
	     dst_address, value, num_bytes);
}

void CommandProcessor::DmaData(uint8_t engine, uint8_t dst_sel, uint8_t dst_cache_policy,
                               uint64_t dst_address_or_offset, uint8_t src_sel,
                               uint8_t  src_cache_policy,
                               uint64_t src_address_or_offset_or_immediate, uint32_t num_bytes,
                               uint8_t wait_for_previous, uint8_t write_confirm,
                               uint8_t block_engine) {
	if (m_foto_mt != nullptr) FotoMtEtiqueta(); // (int-tramos: sin acabar la pasada; la linea de abajo no hace nada entonces) [MT-EJECUTA]
	if (m_foto_mt != nullptr) FotoMtTermina(); // (etiqueta/interrupcion: el juego puede reescribir la DCB; la pasada antes acaba) // [MT-FOTO]
	EXIT_NOT_IMPLEMENTED(engine > 1);
	if (num_bytes == 0) {
		return;
	}
	EXIT_NOT_IMPLEMENTED(dst_cache_policy > 3);
	EXIT_NOT_IMPLEMENTED(src_cache_policy > 3);
	EXIT_NOT_IMPLEMENTED(wait_for_previous > 1);
	EXIT_NOT_IMPLEMENTED(write_confirm > 1);
	EXIT_NOT_IMPLEMENTED(block_engine > 1);
	if (static_cast<uint32_t>(dst_address_or_offset) == 0x3022cu) {
		return;
	}
	auto decode_gds = [](uint8_t selector, bool& is_gds) {
		switch (selector) {
			case 0:
			case 3: is_gds = false; return true;
			case 1: is_gds = true; return true;
			default: return false;
		}
	};
	if (dst_sel == 2) {
		// kNowhere discards the GL2 prefetch destination without a guest-visible write.
		if (src_sel != 3) {
			EXIT("unsupported dmaData nowhere source selector 0x%02" PRIx8 "\n", src_sel);
		}
		return;
	}
	bool dst_gds = false;
	if (!decode_gds(dst_sel, dst_gds)) {
		EXIT("unsupported dmaData destination selector 0x%02" PRIx8 "\n", dst_sel);
	}
	auto& buffer_cache = GetGpuResources().GetBufferCache();
	if (auto* record = Spec::t_record) {
		// A state pass's record: a small fill's words; a copy between guest memory no GPU work wrote (made on the CPU at
		// the commit, as BufferCache::CopyBuffer's); else the destination as written.
		bool       src_gds = false;
		const auto dst     = dst_address_or_offset;
		const auto src     = src_address_or_offset_or_immediate;
		if (dst_gds) return;
		if (src_sel == 2 && num_bytes <= 64 && num_bytes % 4 == 0) {
			for (uint32_t at = 0; at < num_bytes; at += 4) record->Journal(dst + at, src & 0xffffffffu, 4);
		} else if (src_sel != 2 && decode_gds(src_sel, src_gds) && !src_gds && !buffer_cache.IsRegionGpuModified(dst, num_bytes) &&
		           !buffer_cache.IsRegionGpuModified(src, num_bytes)) {
			record->Journal(dst, src, num_bytes, true);
		} else {
			record->NoteWritten(dst, num_bytes);
		}
		return;
	}
	if (src_sel == 2) {
		buffer_cache.FillBuffer(
		    dst_address_or_offset, num_bytes,
		    static_cast<uint32_t>(src_address_or_offset_or_immediate & 0xffffffffu), dst_gds);
		return;
	}
	bool src_gds = false;
	if (!decode_gds(src_sel, src_gds)) {
		EXIT("unsupported dmaData source selector 0x%02" PRIx8 "\n", src_sel);
	}
	if (src_gds && dst_gds) {
		EXIT("unsupported dmaData GDS-to-GDS copy\n");
	}
	buffer_cache.CopyBuffer(dst_address_or_offset, src_address_or_offset_or_immediate, num_bytes,
	                        dst_gds, src_gds);
}

// (par-ligero) A command buffer's draws and dispatches, by its type-3 headers; UINT32_MAX when it calls another (its
// work is not here) or holds what the walk cannot step over.
static uint32_t CountChunkWork(std::span<const uint32_t> commands) {
	uint32_t n = 0;
	for (size_t i = 0; i < commands.size();) {
		const uint32_t header = commands[i];
		switch (header >> 30u) {
			case 3: {
				const uint32_t op = (header >> 8u) & 0xffu;
				if (op == Pm4::IT_INDIRECT_BUFFER || op == Pm4::IT_INDIRECT_BUFFER_CNST) return UINT32_MAX;
				if (IsChunkWork(op)) ++n;
				const uint32_t len = KYTY_PM4_LEN(header);
				if (len == 0) return UINT32_MAX;
				i += len;
				break;
			}
			case 2: i += 1; break;
			default: return UINT32_MAX;
		}
	}
	return n;
}

void GuestGpu::ParPush(Speculation* ahead, Submission& submission) {
	submission.par_pushed = true;
	if (submission.type == SubmissionType::Graphics)
		ParRender::g_push_graphics.fetch_add(1, std::memory_order_relaxed);
	const auto kind = submission.type == SubmissionType::FlipPreparation ||
	                          submission.type == SubmissionType::FrameBoundary
	                      ? Speculation::Job::Kind::Flip
	                  : submission.type == SubmissionType::Graphics && submission.constant_commands.empty()
	                      ? Speculation::Job::Kind::Graphics
	                      : Speculation::Job::Kind::Other;
	// (par-ligero) Few draws: the state pass only (its record), the GPU thread the normal way (graphicsRun.h).
	if (kind == Speculation::Job::Kind::Graphics) {
		const uint32_t limit = ParRender::LigeroUmbral();
		submission.par_work  = CountChunkWork(submission.commands);
		const uint32_t entera = ParRender::ShadowOnly() ? 0u : ParRender::EnteraUmbral(); // (par-entera)
		submission.par_whole  = entera != 0 && submission.par_work < entera;
		submission.par_light  = !submission.par_whole && limit != 0 && !ParRender::ShadowOnly() && submission.par_work < limit;
		if (Corte::ParOn()) { // (corte-par) light = no big safe segment: the state pass's record only, the render thread
			submission.par_whole = false;
			submission.par_light = !Corte::HasBig(submission.commands, submission.reset_processor);
		}
		if (submission.par_whole) {
			ParRender::g_ent_dcb.fetch_add(1, std::memory_order_relaxed);
			ParRender::g_ent_draws.fetch_add(submission.par_work, std::memory_order_relaxed);
		} else if (submission.par_light) {
			ParRender::g_lig_dcb.fetch_add(1, std::memory_order_relaxed);
			ParRender::g_lig_draws.fetch_add(submission.par_work, std::memory_order_relaxed);
		} else {
			ParRender::g_spec_dcb.fetch_add(1, std::memory_order_relaxed);
			if (submission.par_work != UINT32_MAX)
				ParRender::g_spec_draws.fetch_add(submission.par_work, std::memory_order_relaxed);
		}
	}
	Speculation::Job job {submission.serial, submission.commands, submission.reset_processor, kind};
	job.light = submission.par_light;
	ParRender::g_tr_frame_push.fetch_add(1, std::memory_order_relaxed); // (par-transicion: a heavy frame)
	job.whole = submission.par_whole; // (par-entera)
	ahead->Push(job);
}

void GuestGpu::M4cFeed() {
	Spec::t_effects_c = {};
	if (!m_m4c_on) return;
	const bool on = CorteAcb::On();
	size_t     n  = 0;
	for (uint32_t q = 1; q < QueueCount && n < Spec::MaxComputeLogs; ++q)
		if (auto& m4c = m_m4c[q]; m4c && m4c->UpdateFeed(on)) Spec::t_effects_c[n++] = &m4c->Log();
}

Speculation* GuestGpu::M4cEnsure(uint32_t queue_id) {
	if (!m_m4c_on || queue_id == 0 || queue_id >= QueueCount) return nullptr;
	if (m_m4c[queue_id]) return m_m4c[queue_id].get();
	// (Una ranura por cola, como mucho Spec::MaxComputeLogs colas; las demas, la traduccion de siempre.)
	if (!CorteAcb::On() || m_m4c_slot >= m_m4c_slot_end || m_m4c_count >= Spec::MaxComputeLogs) return nullptr;
	const int event_id = static_cast<int>(ComputeQueueBase + queue_id - 1);
	m_m4c[queue_id]    = std::make_unique<Speculation>(m_renderer, Speculation::ComputeTag {}, event_id, m_m4c_slot, 1u);
	m_m4c[queue_id]->SetSharedVerifier(m_speculation.get());
	std::printf("[corte-acb3] cola 0x%x: modo 4 creado (trabajador en la ranura %u)\n", static_cast<unsigned>(event_id), m_m4c_slot);
	std::fflush(stdout);
	++m_m4c_slot, ++m_m4c_count;
	// (Desde la siguiente ACB que encole el juego; las ya encoladas, la traduccion de siempre: la pasada de estado empieza
	// del estado que deja la que el render termine, Done.)
	m_m4c_ptr[queue_id].store(m_m4c[queue_id].get(), std::memory_order_release);
	return m_m4c[queue_id].get();
}

void GuestGpu::ParFlushDeferred(Submission* current) {
	if (m_par_deferred == 0) return;
	auto* ahead = m_ahead.load(std::memory_order_acquire);
	auto  push  = [&](Submission& s) {
		if (!s.par_deferred) return;
		s.par_deferred = false;
		ParRender::g_aplazados.fetch_add(1, std::memory_order_relaxed);
		if (ahead != nullptr) ParPush(ahead, s);
	};
	if (current != nullptr && current->queue_id == 0) push(*current);
	for (auto& s: m_queues[0]) push(s);
	m_par_deferred = 0; // (all queue-0 ones were walked)
}

void GuestGpu::Enqueue(Submission submission) {
	EXIT_IF(submission.queue_id >= QueueCount);
	Common::LockGuard lock(m_queue_mutex);
	EXIT_IF(!m_accepting);
	submission.frame_epoch = m_submitted_frame;
#if KYTY_WEAVE_HOOKS
	// (weave, GPL-2 DevList1454) The scout follows queue 0's graphics submissions, each with the reset the command
	// processor makes before it, and the weave's reader is fed as the scout is (weave-reader.inc). KYTY_WEAVE=0: nothing.
	if (Weave::Enabled()) [[unlikely]] {
		if (submission.queue_id == 0 && submission.type == SubmissionType::Graphics) {
			submission.scout_sequence = ++m_scout_sequence;
			Scout::Feed(submission.scout_sequence, submission.commands, !submission.constant_commands.empty(),
			            submission.reset_processor || m_scout_reset);
			if (kyty_local_speculate_mode.load(std::memory_order_relaxed) == 0)
				CommandProcessor::WeaveFeed(submission.scout_sequence, submission.commands,
				                            !submission.constant_commands.empty(),
				                            submission.reset_processor || m_scout_reset);
			m_scout_reset = false;
		} else if (submission.type == SubmissionType::FlipPreparation && submission.reset_processor) {
			m_scout_reset = true;
		}
	}
#endif
	submission.serial      = ++m_serials[submission.queue_id];
	submission.gseq        = ++m_gseq; // (cull-prio-seg)
	// (corte-acb3) Una ACB al modo 4 de su cola desde que el juego la encola (pasada de estado + trabajador), si existe y su
	// registro de efectos se alimenta (TryPush).
	if (submission.type == SubmissionType::Compute && submission.queue_id != 0)
		if (auto* m4c = m_m4c_ptr[submission.queue_id].load(std::memory_order_acquire); m4c != nullptr)
			submission.m4c_pushed = m4c->TryPush({submission.serial, submission.commands});
	// (ww2, KYTY_WRITE_WATCH_MODE=poll: the game wrote all it hands over with this submission before it queued it; a sweep
	// of the write watch that begins after this needs no other at the submission's first slice, GuestGpu::Process.)
	submission.sweep_stamp = PageManager::SweepStamp();
	// (nativo3, KYTY_DS_NATIVE_ALL: without the poll mode its stamp never moves; the native sweep's instead.)
	if (!PageManager::WatchPolled() && Libs::Graphics::BufferCache::NativeAllOn())
		submission.sweep_stamp = Libs::Graphics::GpuResourceManager::NativeSweepStamp();
	// (serie1) KYTY_SERIE1: when the game queued it (the culling's: its passes wait for its label from about now).
	if (Serie1::Mode() != 0 || Cola1::On() || CullPrio::On()) submission.enqueue_ns = Serie1::NowNs(); // (cola1 tambien)
	// (KYTY_SPECULATE=4: the graphics queue's, translated ahead from now on.)
	// (par-render: with KYTY_PAR_RENDER_AB only while the render thread has a B window latched, ParRender::PushNow; the
	// counters say which share of the graphics ones went, for the report.)
	if (submission.queue_id == 0 && submission.type == SubmissionType::Graphics && ParRender::ModeOn())
		ParRender::g_enq_graphics.fetch_add(1, std::memory_order_relaxed);
	if (auto* ahead = m_ahead.load(std::memory_order_acquire);
	    ahead != nullptr && submission.queue_id == 0 && ParRender::PushNow()) {
		// (par-ligero 2, par-render.h invariants I1-I3; all under m_queue_mutex)
		bool bypass = false;
		if (Corte::ParOn() && m_par_deferred == 0 && ParRender::g_inflight.load(std::memory_order_acquire) == 0) {
			// (corte-par) With nothing in flight, only a DCB with a big safe segment is pushed; the rest (flips, light DCB)
			// go unarmed: the base path with all its shortcuts (a light frame is the base exactly).
			const bool graphics = submission.type == SubmissionType::Graphics && submission.constant_commands.empty();
			if (graphics) { // (velo2: y por que no se empuja, para [velo2])
				thread_local Corte::PlanOut plan;
				Corte::Plan(submission.commands, submission.reset_processor, plan);
				bypass = !plan.big;
				if (bypass) {
					uint32_t max_safe = 0, work = 0;
					bool     any_safe = false;
					for (const auto& sg: plan.segs) {
						work += sg.work;
						if (sg.safe) any_safe = true, max_safe = std::max(max_safe, sg.work);
					}
					Velo::NoteNotPushed(max_safe, any_safe, work);
				}
			} else {
				bypass = true;
			}
		} else if (ParRender::LigeroTotal() && m_par_deferred == 0 &&
		    ParRender::g_inflight.load(std::memory_order_acquire) == 0) {
			const bool graphics = submission.type == SubmissionType::Graphics && submission.constant_commands.empty();
			const uint32_t work = graphics ? CountChunkWork(submission.commands) : 0;
			bypass              = !ParRender::ShadowOnly() && (!graphics || work < ParRender::LigeroUmbral());
			// (par-entera) A DCB that goes whole to a worker is pushed (nothing else changes: flips/others as before).
			if (graphics && work < ParRender::EnteraUmbral()) bypass = false;
		}
		if (bypass) {
			ParRender::g_lig_total.fetch_add(1, std::memory_order_relaxed);
		} else if (ParRender::g_slice_unarmed || ParRender::g_need_drain || m_par_deferred != 0) { // (par-transicion)
			submission.par_deferred = true;
			++m_par_deferred;
		} else {
			ParPush(ahead, submission);
		}
	}
	// (corte, KYTY_CORTE=1) Puntos de reinicio de cada DCB grafica de la cola 0: solo cuenta (Corte::OnDcb).
	if (submission.queue_id == 0 && Corte::On() && submission.type == SubmissionType::Graphics &&
	    submission.constant_commands.empty())
		Corte::OnDcb(submission.commands, submission.reset_processor);
	// (tej, KYTY_TEJ F1) La sombra recibe una copia de cada envio de la cola 0 (sus ordenes copiadas aqui).
	if (submission.queue_id == 0 && Tej::Mode() != 0)
		Tej::OnEnqueue(submission.queue_id, submission.serial,
		               submission.type == SubmissionType::FlipPreparation || submission.type == SubmissionType::FrameBoundary
		                   ? Tej::Shadow::Job::Flip
		               : submission.type == SubmissionType::Graphics && submission.constant_commands.empty()
		                   ? Tej::Shadow::Job::Graphics
		                   : Tej::Shadow::Job::Other,
		               submission.reset_processor, submission.commands);
	LiveTrace::Event(LiveTrace::Submit, submission.queue_id | static_cast<uint32_t>(submission.type) << 8u,
	                 submission.commands.size());
	m_queues[submission.queue_id].push_back(std::move(submission));
	m_submission_count++;
	// (par1: the GPU thread and the ACB thread wait on it)
	if (ParQueues::On()) m_work_available.SignalAll();
	else m_work_available.Signal();
}

void GuestGpu::WaitForIdle() {
	Common::LockGuard lock(m_queue_mutex);
	while (m_processing || m_acb_processing || !m_commands.empty() || m_submission_count != 0) {
		m_idle.Wait(&m_queue_mutex);
	}
}

bool GuestGpu::CanProcessSubmission(const Submission& submission) const {
	// Caller holds m_queue_mutex. Later-frame compute work must not overtake
	// the graphics boundary, nor may that boundary pass earlier compute work.
	if (submission.frame_epoch != m_consumed_frame) return false;
	if (submission.type == SubmissionType::FrameBoundary) {
		for (uint32_t id = 1; id < QueueCount; ++id) {
			if (!m_queues[id].empty() &&
			    m_queues[id].front().frame_epoch == submission.frame_epoch) return false;
		}
		// (par1: nor while the ACB thread runs one of its frame.)
		if (m_acb_processing && m_acb_epoch == submission.frame_epoch) return false;
	}
	return true;
}

bool GuestGpu::ParRetry(const Submission& submission) const {
	return ParQueues::On() && submission.blocked && submission.block_epoch != ParQueues::WakeEpoch();
}

void GuestGpu::ParWake() {
	if (!ParQueues::NoteLabelWrite()) return;
	Common::LockGuard lock(m_queue_mutex);
	m_work_available.SignalAll();
}

// (tej F2p, KYTY_TEJ) El registro de efectos de tej solo en el hilo GPU y sin la segunda cola de par1 (un solo escritor).
static Spec::EffectsLog* TejEffLog() {
	return !ParQueues::On() && GuestGpu::IsGpuThread() ? Tej::EffLog() : nullptr;
}

void GuestGpu::ThreadRun(void* data) {
	auto* gpu = static_cast<GuestGpu*>(data);
	EXIT_IF(gpu == nullptr);
	KYTY_PROFILER_THREAD("Thread_Gpu");
	g_gpu_thread = true;
	g_gpu_state  = gpu;
	PageManager::DeferReadProtection(true);
	gpu->m_renderer.GetMutex().BecomeOwner();
	BdaDirtyRegions::g_translating = true;
	LiveTrace::g_mark_thread = true;
	InitializePerformanceSwitches();
	// (par1) KYTY_PAR_QUEUES=1: this thread translates the graphics queue, the ACB thread (started below) the compute
	// queues. Not with what translates elsewhere or reads one thread's own recording: speculation, the global barrier
	// dedupe (it counts this thread's recorded work only), the second Vulkan queue (one open command buffer is shared).
	if (ParQueues::On()) {
		ParQueues::t_side = 0;
		ParQueues::g_side[0].cpu_handle.store(LocalPlatform::CurrentThreadHandle(), std::memory_order_relaxed);
		kyty_local_speculate_mode.store(0, std::memory_order_relaxed);
		kyty_local_global_barrier_dedupe.store(0, std::memory_order_relaxed);
		std::printf("par1: KYTY_PAR_QUEUES=1: compute queues (ACB) on their own thread, graphics (DCB) on this one; "
		            "KYTY_SPECULATE and the barrier dedupe off, KYTY_ASYNC_COMPUTE's second queue unused%s\n",
		            Render5::Mode(Render5::RegLane) == 1 ? "" : " (KYTY_REG_LANE is not 1: the threads never overlap)");
		std::fflush(stdout);
	}
	// (p7, KYTY_P7: the live fixes on - C1, C2, C5, C6, C7 -, after every switch above; local/p7-compat.h.)
	P7::ApplyAtGpuStart();
	// (spec5: with KYTY_NATIVE_MEMORY too - what each write-watch sweep finds CPU-written is logged for the speculation's
	// commits, Spec::NoteHostWrite in GpuResourceManager::InvalidateCpuWrittenPages, and checked there.)
	// (par-render) KYTY_PAR_RENDER=N: KYTY_SPECULATE=4 with N workers, unless something that cannot go with it is on.
	ParRender::Apply(kyty_local_speculate_mode, kyty_local_speculate_threads,
	                 ParQueues::On()      ? "KYTY_PAR_QUEUES"
	                 : Tej::Mode() != 0    ? "KYTY_TEJ"
	                 : Envio2::Mode() != 0 ? "KYTY_ENVIO2/3" // (corte-acb3: KYTY_CORTE_ACB ya no usa Envio2)
	                                       : nullptr);
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 && Mt::WeaveKyty::Pedido()) { // (int-weave2-b2: excluyentes; manda el weave pedido) [MT-WEAVE]
		kyty_local_speculate_mode.store(0, std::memory_order_relaxed); // [MT-WEAVE]
		std::printf("[mt-weave] KYTY_MT_WEAVE=1: el modo 4 (KYTY_SPECULATE=4 / KYTY_PAR_RENDER) queda APAGADO (comparten catalogo y papeles)\n"); // [MT-WEAVE]
		std::fflush(stdout); // [MT-WEAVE]
	} // [MT-WEAVE]
	// (traslado del weave, DevList1454/KytyPS5 weave-base, GPL-2) KYTY_WEAVE=1: sus compuertas de arranque (KYTY_SPECULATE=4
	// gana; CPUs; el scout y la ruta de tablas), y aparte lo que en este emulador traduce en otro hilo u orden. Nuestro MT
	// ya quedo apagado en main (local/weave-sin-mt.h). Si se aparta, la partida sigue en modo 0, como siempre.
	if (Weave::Enabled()) [[unlikely]] {
		const char* otro = !KYTY_WEAVE_HOOKS          ? "esta compilacion no lleva la grabacion de Vulkan (KYTY_LOCAL_VULKAN_RECORDING)"
		                   : ParQueues::On()          ? "KYTY_PAR_QUEUES"
		                   : Tej::Mode() != 0         ? "KYTY_TEJ"
		                   : Envio2::Mode() != 0      ? "KYTY_ENVIO2/3"
		                   : CorteAcb::Wanted()       ? "KYTY_CORTE_ACB"
		                   : Mt::Enganche::Activo() || Mt::WeaveKyty::Pedido() ? "nuestro MT (KYTY_MT / KYTY_MT_WEAVE)"
		                                              : nullptr;
		if (otro != nullptr) {
			kyty_local_weave_mode.store(0, std::memory_order_relaxed);
			std::printf("Weave: stands down: %s. This run stays in mode 0.\n", otro);
			std::fflush(stdout);
		} else {
			Weave::ApplyStartGates();
		}
		LiveSwitch::FollowWeave(); // (the weave's base switches: on with it, 0 without)
	}
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4) {
		gpu->m_speculation = std::make_unique<Speculation>(gpu->m_renderer);
		gpu->m_ahead.store(gpu->m_speculation.get(), std::memory_order_release);
	}
	// (corte-acb3, KYTY_CORTE_ACB) Las ACB por el mismo camino que KYTY_CORTE_PAR: el modo 4 de cada cola de computo (sin
	// Kyty.Acb2, sin barreras ni huecos retenidos: se entregan en su turno, el orden de un solo hilo). Ranuras de traductor
	// tras los trabajadores de la cola grafica y su verificador; la 7 es de la sombra de tej (solo si esta apagada).
	if (CorteAcb::Wanted()) {
		if (gpu->m_speculation != nullptr && Envio2::Mode() == 0 && !ParQueues::On()) { // (corte-acb-m4: sin KYTY_CORTE_PAR)
			gpu->m_m4c_on       = true;
			gpu->m_m4c_slot     = gpu->m_speculation->FreeTranslatorSlot();
			gpu->m_m4c_slot_end = Tej::Mode() != 0 ? 7u : 8u;
			std::printf("[corte-acb3] KYTY_CORTE_ACB: ACB por el modo 4 (%s) (pasada de estado al encolar, trabajador "
			            "por cola de computo en las ranuras %u-%u, entrega en su turno con la re-validacion del modo 4; %s; "
			            "verificacion %s)\n",
			            Corte::ParOn() ? "con KYTY_CORTE_PAR" : "solo, sin KYTY_CORTE_PAR", gpu->m_m4c_slot, gpu->m_m4c_slot_end - 1,
			            CorteAcb::AbConfigured() ? "en vivo en las ventanas KYTY_CORTE_ACB_AB=1" : "siempre",
			            Corte::VerificaEnv() || Corte::VerificaAb() || ParRender::VerificaPedida()
			                ? "la del modo 4 (KYTY_PAR_VERIFICA / KYTY_CORTE_VERIFICA)"
			                : "apagada");
		} else {
			std::printf("[corte-acb3] APAGADO: necesita el modo 4 (KYTY_PAR_RENDER=N), sin KYTY_ENVIO2/3/TRADUCCION_MT ni "
			            "KYTY_PAR_QUEUES\n");
		}
		std::fflush(stdout);
	}
	Tej::Start(gpu->m_renderer); // (tej, KYTY_TEJ: el hilo Kyty.Tej; nada con 0)
	// (envio2) KYTY_ENVIO2=1/2: the compute queues translated on their own thread (local/envio2.h). Not with what else
	// translates elsewhere or in another order (KYTY_PAR_QUEUES, KYTY_SPECULATE: one effects log per thread) nor with the
	// second Vulkan queue (its commits go to the one queue, lane 0).
	if (Envio2::Mode() != 0) {
		const bool lanes = gpu->m_renderer.GetCommandScheduler().GetMasterSemaphore().LanesOn();
		// (corte-acb, KYTY_CORTE_ACB) Junto al modo 4 de KYTY_CORTE_PAR: registro de efectos duplicado (Spec::t_effects2),
		// ranura propia tras los trabajadores y su verificador, huecos de etiqueta del modo 4 retenidos (OrdenAcbHole).
		const bool corte_acb = false; // (corte-acb3: KYTY_CORTE_ACB ya no usa Kyty.Acb2)
		const bool speculate = kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 && !corte_acb;
		const bool verify    = corte_acb && (Corte::VerificaEnv() || Corte::VerificaAb());
		const uint32_t slot  = corte_acb ? gpu->m_speculation->FreeTranslatorSlot() : 0u;
		// (Ranuras 0-6: la 7 es la sombra de tej; papeles del catalogo 1-8, RenderExecutor::Roles.)
		const bool no_slot = corte_acb && slot + (verify ? 1u : 0u) > 6u;
		if (no_slot)
			std::printf("[corte-acb] APAGADO: sin ranura de traductor libre (trabajadores+verificador ocupan %u de 7)\n", slot);
		if (ParQueues::On() || speculate || lanes || no_slot) {
			std::printf("envio2: KYTY_ENVIO2 off: needs KYTY_PAR_QUEUES and KYTY_SPECULATE off and one Vulkan queue "
			            "(par %d, speculate %u, lanes %d)\n",
			            ParQueues::On() ? 1 : 0, kyty_local_speculate_mode.load(std::memory_order_relaxed), lanes ? 1 : 0);
		} else {
			gpu->m_acb_spec = std::make_unique<Speculation>(
			    gpu->m_renderer, static_cast<int>(ComputeQueueBase),
			    [gpu] {
				    Common::LockGuard lock(gpu->m_queue_mutex);
				    gpu->m_work_available.SignalAll();
			    },
			    slot, verify);
			if (corte_acb)
				std::printf("[corte-acb] KYTY_CORTE_ACB: las ACB se traducen en Kyty.Acb2 (ranura %u) junto a los %u trabajadores del "
				            "modo 4; entrega en orden en el render con la re-validacion del modo 4; %s; verificacion %s\n",
				            slot, kyty_local_speculate_threads.load(std::memory_order_relaxed),
				            CorteAcb::AbConfigured() ? "en vivo en las ventanas KYTY_CORTE_ACB_AB=1" : "siempre",
				            verify ? "KYTY_CORTE_VERIFICA (ranura propia)" : "apagada");
			std::printf("envio2: KYTY_ENVIO2=%u: compute queues (ACB) translated on Kyty.Acb2, committed in order by "
			            "this thread%s\n",
			            Envio2::Mode(), Envio2::Mode() == 2 ? " (verification: committed at once, no overlap)" : "");
			if (Envio3::Mode() != 0)
				std::printf("envio3: KYTY_ENVIO3=%u: up to %u compute submissions in flight, continuations after waits on "
				            "Kyty.Acb2, sweeps logged for their commits\n",
				            Envio3::Mode(), Envio3::MaxInFlight);
		}
		std::fflush(stdout);
	}
	LiveControl::Start();
	Blackbox::Start(); // (the crash / freeze black box: logs/blackbox-<stamp>.txt, local/blackbox-run.h)
	AcbDiag::StartWatchdog(&LiveControl::g_flips, &Blackbox::g_render_wait, &Blackbox::g_render_wait_since, &Blackbox::g_scene_frame,
	                       &Blackbox::g_paused); // (acb-diag (d), KYTY_ACB_DIAG=1)
	if (AcbDiag::On()) { // (acb-diag4) Las colas de verdad en el volcado del cuelgue (con su cerrojo; sin el, lo dice).
		static GuestGpu* diag_gpu = nullptr;
		diag_gpu                  = gpu;
		AcbDiag::g_dump_queues    = [] {
            GuestGpu* g = diag_gpu;
            bool      locked = false;
            for (int i = 0; i < 200 && !(locked = g->m_queue_mutex.TryLock()); ++i)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            if (!locked) {
                std::printf("[acb-diag-cuelgue]   colas: cerrojo de colas OCUPADO 200 ms (el render lo tiene: no esta ocioso)\n");
                return;
            }
            std::printf("[acb-diag-cuelgue]   colas: enviados %u, fotograma enviado %llu consumido %llu, procesando %d, ACB %d, "
                        "comandos del juego %zu, etiquetas E1 pendientes %u\n",
                        g->m_submission_count, static_cast<unsigned long long>(g->m_submitted_frame),
                        static_cast<unsigned long long>(g->m_consumed_frame), g->m_processing ? 1 : 0, g->m_acb_processing ? 1 : 0,
                        g->m_commands.size(), g_e1.pending.load(std::memory_order_relaxed));
            for (uint32_t q = 0; q < QueueCount; ++q) {
                const auto& queue = g->m_queues[q];
                if (queue.empty()) continue;
                const auto& h = queue.front();
                std::printf("[acb-diag-cuelgue]   cola %u: %zu envios; cabeza serie %llu tipo %u epoca %llu%s%s%s%s, puede tomarse %s\n", q,
                            queue.size(), static_cast<unsigned long long>(h.serial), static_cast<uint32_t>(h.type),
                            static_cast<unsigned long long>(h.frame_epoch), h.blocked ? " BLOQUEADA" : "", h.started ? " empezada" : "",
                            h.m4c_pushed ? " modo4" : "", h.spec_normal ? " camino-normal" : "",
                            g->CanProcessSubmission(h) ? "SI" : "NO");
            }
            g->m_queue_mutex.Unlock();
		};
	}
	Perfil::Start();   // (KYTY_PERFIL=1: sampling profiler of this thread, logs/perfil-<stamp>.txt, local/perfil.h)
	XprCapture::Initialize();
	// (weave) KYTY_SCOUT: only for the weave in this emulator (KYTY_WEAVE=1), not while a capture sees every draw.
	if (Weave::Enabled() && !XprCapture::Enabled()) [[unlikely]]
		Scout::Start(gpu->m_renderer.GetGpuResources());
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	LocalVulkanRecording::ProducerScope recording;
	void* const recording_stream = LocalVulkanRecording::CurrentProducer();
#else
	void* const recording_stream = nullptr;
#endif
	if (ParQueues::On()) gpu->m_acb_thread = std::thread(AcbThreadRun, gpu, recording_stream);

	RenderFases::Activar(); // (render-fases: este hilo)
	for (;;) {
		PageManager::SetLoteSite(1);
		{
			RenderFases::Scope rf_(RenderFases::Pre); // (render-fases)
			PageManager::FlushDeferredProtection(); // (before a guest command, an idle wait, another queue's turn)
			E1Land(); // (E1, KYTY_UNIFICADA_ETIQ: the labels the GPU is done with, written here; nothing when off)
		}
#if KYTY_WEAVE_HOOKS
		// KYTY_WEAVE: paused once a live change has set KYTY_SPECULATE to 4, before another packet or guest command
		// runs (weave-order.inc).
		if (Weave::Active() && kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0) [[unlikely]]
			gpu->m_gfx_cp->WeaveModeChanged();
#endif
		Submission                   submission;
		Common::UniqueFunction<void> command;
		bool                         has_submission = false;
		bool                         should_stop    = false;
		{
			const auto        lock_start = std::chrono::steady_clock::now();
			const uint64_t    rf_lock0   = __rdtsc(); // (render-fases)
			Common::LockGuard lock(gpu->m_queue_mutex);
			RenderFases::Sumar(RenderFases::ColaLock, __rdtsc() - rf_lock0);
			LiveCounters::Add(LiveCounters::QueueLockUs,
			                  static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
			                                            std::chrono::steady_clock::now() - lock_start)
			                                            .count()));
			while (gpu->m_commands.empty() && gpu->m_submission_count == 0 && !gpu->m_stopping) {
				// (A flush deferred while the GPU was busy goes before the thread waits: nothing else would submit it.)
				// (par1: the scheduler is read only with the queue lock, never taken with the queue mutex held.)
				if (ParQueues::On()) {
					gpu->m_queue_mutex.Unlock();
					bool flushed = false;
					{
						ParQueues::WorkScope work;
						if (gpu->m_renderer.GetCommandScheduler().FlushPending()) {
							{ RenderFases::Scope rf_fd_(RenderFases::FlushDiferido); gpu->m_renderer.GetCommandScheduler().FlushDeferred(); }
							flushed = true;
						}
					}
					gpu->m_queue_mutex.Lock();
					if (flushed) continue;
					if (!(gpu->m_commands.empty() && gpu->m_submission_count == 0 && !gpu->m_stopping)) break;
				} else if (gpu->m_renderer.GetCommandScheduler().FlushPending()) {
					gpu->m_queue_mutex.Unlock();
					{ RenderFases::Scope rf_fd_(RenderFases::FlushDiferido); gpu->m_renderer.GetCommandScheduler().FlushDeferred(); }
					gpu->m_queue_mutex.Lock();
					continue;
				}
				gpu->m_processing = false;
				gpu->m_idle.Signal();
				LiveTrace::Event(LiveTrace::RenderIdle, 1, 0);
				const auto idle = std::chrono::steady_clock::now();
				LiveControl::NoteRenderIdle(idle.time_since_epoch().count());
				MedirCull::ParadoIni(1); // (medir-cull: render parado sin trabajo)
				Alimenta::IdleIni(); // (alimenta: render parado, KYTY_ALIMENTA=1)
				// (E1) Labels pending: back every 0.2 ms to write them (the game may be waiting on one to send more).
				RenderFases::Scope rf_idle_(RenderFases::Ocioso); // (render-fases)
				if (E1Pending()) {
					gpu->m_work_available.WaitFor(&gpu->m_queue_mutex, 200);
					gpu->m_queue_mutex.Unlock();
					E1Land();
					gpu->m_queue_mutex.Lock();
				} else {
					gpu->m_work_available.Wait(&gpu->m_queue_mutex);
				}
				LiveControl::g_render_idle_ns += (std::chrono::steady_clock::now() - idle).count();
				MedirCull::ParadoFin(); // (medir-cull)
				Alimenta::IdleFin(); // (alimenta)
				LiveTrace::Event(LiveTrace::RenderIdle, 0, 0);
			}
			if (gpu->m_stopping && gpu->m_commands.empty() && gpu->m_submission_count == 0 && !gpu->m_acb_processing) {
				gpu->m_processing = false;
				gpu->m_idle.SignalAll();
				should_stop = true;
				gpu->m_acb_stop = true; // (par1)
				gpu->m_work_available.SignalAll();
			} else if (!gpu->m_commands.empty()) {
				command = std::move(gpu->m_commands.front());
				gpu->m_commands.pop_front();
				EXIT_IF(gpu->m_pending_commands.fetch_sub(1, std::memory_order_acq_rel) == 0);
				gpu->m_processing = true;
			} else {
				int selected_queue = -1;
				// (par1, KYTY_PAR_QUEUES=1: the graphics queue only here, the compute queues are the ACB thread's; a
				// blocked submission is tried again once the other thread wrote a label since its slice began.)
				const bool     par        = ParQueues::On();
				const uint32_t candidates = par ? 1u : QueueCount;
				const uint64_t seen_epoch = par ? ParQueues::WakeEpoch() : 0;
				for (uint32_t offset = 0; offset < candidates; offset++) {
					const auto id = par ? 0u : (gpu->m_next_queue + offset) % QueueCount;
					if (!gpu->m_queues[id].empty() &&
					    (!gpu->m_queues[id].front().blocked || gpu->ParRetry(gpu->m_queues[id].front())) &&
					    gpu->CanProcessSubmission(gpu->m_queues[id].front())) {
						selected_queue = static_cast<int>(id);
						break;
					}
				}
				// (cull-prio, KYTY_CULL_PRIO=1) La cola 0 tiene en cabeza la DCB del cull y el turno iba a otra cola (ACB):
				// se toma la cola 0 si esta lista (sin bloquear, frontera permitida); si no, no se adelanta (dependencia).
				// Nunca cambia el orden dentro de una cola.
				bool prio_pick = false;
				if (!par && selected_queue > 0 && CullPrio::On() && !gpu->m_queues[0].empty()) {
					auto& head = gpu->m_queues[0].front();
					if (head.type == SubmissionType::Graphics && head.queue_id == 0 && head.constant_commands.empty()) {
						if (head.prio_kind == 0xff) head.prio_kind = head.started ? 0 : Serie1::Classify(head.commands);
						if (head.prio_kind == Serie1::Cull) {
							const bool ready = !head.blocked && gpu->CanProcessSubmission(head);
							if (!ready) CullPrio::NoteDep();
							else {
								CullPrio::NoteAhead();
								if (CullPrio::Active()) selected_queue = 0, prio_pick = true;
							}
						}
					}
				}
				// (cull-prio-seg, KYTY_CULL_PRIO_SEG=1 en vivo) Igual, pero solo sobre ACB enviados DESPUES del cull: si alguna
				// cola de computo tiene pendiente un envio anterior (gseq menor), no se adelanta (local/cull-prio-seg.h).
				bool seg_pick = false;
				if (!par && !prio_pick && selected_queue > 0 && !gpu->m_queues[0].empty() && CullPrioSeg::Active()) {
					auto& head = gpu->m_queues[0].front();
					if (head.type == SubmissionType::Graphics && head.queue_id == 0 && head.constant_commands.empty()) {
						if (head.prio_kind == 0xff) head.prio_kind = head.started ? 0 : Serie1::Classify(head.commands);
						if (head.prio_kind == Serie1::Cull) {
							CullPrioSeg::NoteSeen();
							bool older = false;
							for (uint32_t q = 1; q < QueueCount && !older; q++)
								older = !gpu->m_queues[q].empty() && gpu->m_queues[q].front().gseq < head.gseq;
							if (older) CullPrioSeg::NoteDenyOlder();
							else if (head.blocked) CullPrioSeg::NoteDenyBlocked();
							else if (!gpu->CanProcessSubmission(head)) CullPrioSeg::NoteDenyBoundary();
							else {
								// Verificacion: todas las colas enteras, ningun envio anterior al cull (peligros = 0).
								uint64_t hz = 0;
								for (uint32_t q = 1; q < QueueCount; q++)
									for (const auto& sub: gpu->m_queues[q])
										if (sub.gseq < head.gseq) ++hz;
								if (hz != 0) CullPrioSeg::NoteHazard(hz);
								else {
									CullPrioSeg::NoteAhead();
									selected_queue = 0, seg_pick = true;
								}
							}
						}
					}
				}
				if (selected_queue < 0) {
					if (par) {
						gpu->m_queue_mutex.Unlock();
						bool flushed = false;
						{
							ParQueues::WorkScope work;
							if (gpu->m_renderer.GetCommandScheduler().FlushPending()) {
								{ RenderFases::Scope rf_fd_(RenderFases::FlushDiferido); gpu->m_renderer.GetCommandScheduler().FlushDeferred(); }
								flushed = true;
							}
						}
						gpu->m_queue_mutex.Lock();
						if (flushed) continue;
					} else if (gpu->m_renderer.GetCommandScheduler().FlushPending()) {
						gpu->m_queue_mutex.Unlock();
						{ RenderFases::Scope rf_fd_(RenderFases::FlushDiferido); gpu->m_renderer.GetCommandScheduler().FlushDeferred(); }
						gpu->m_queue_mutex.Lock();
						continue;
					}
					gpu->m_processing = false;
					LiveTrace::Event(LiveTrace::RenderIdle, 1, 1);
					const auto idle = std::chrono::steady_clock::now();
					LiveControl::NoteRenderIdle(idle.time_since_epoch().count());
					MedirCull::ParadoIni(2); // (medir-cull: render parado con la DCB de delante bloqueada)
					if (AcbDiag::On()) AcbDiag::RenderPhase(4, 0, 0, 0); // (acb-diag4: ocioso con envios que no puede tomar)
					Alimenta::IdleIni(); // (alimenta: render parado, DCB bloqueada)
					if (par) {
						// (par1) Asleep until a label write of the ACB thread (ParWake), a submission, or 100 us.
						const bool waits = !gpu->m_queues[0].empty();
						ParQueues::g_sleepers.fetch_add(1, std::memory_order_seq_cst);
						if (ParQueues::WakeEpoch() == seen_epoch) {
							RenderFases::Scope rf_idle_(RenderFases::Ocioso); // (render-fases)
							gpu->m_work_available.WaitFor(&gpu->m_queue_mutex, 100);
						}
						ParQueues::g_sleepers.fetch_sub(1, std::memory_order_seq_cst);
						if (waits) {
							ParQueues::g_side[0].label_waits.fetch_add(1, std::memory_order_relaxed);
							ParQueues::g_side[0].label_wait_ns.fetch_add(
							    static_cast<uint64_t>((std::chrono::steady_clock::now() - idle).count()),
							    std::memory_order_relaxed);
						}
					} else {
						RenderFases::Scope rf_idle_(RenderFases::Ocioso); // (render-fases)
						gpu->m_work_available.WaitFor(&gpu->m_queue_mutex, 100);
					}
					LiveControl::g_render_idle_ns += (std::chrono::steady_clock::now() - idle).count();
					MedirCull::ParadoFin(); // (medir-cull)
					Alimenta::IdleFin(); // (alimenta)
					LiveTrace::Event(LiveTrace::RenderIdle, 0, 1);
					for (auto& queue: gpu->m_queues) {
						if (!queue.empty()) {
							queue.front().blocked = false;
						}
					}
					continue;
				}
				auto& queue = gpu->m_queues[static_cast<uint32_t>(selected_queue)];
				submission  = std::move(queue.front());
				queue.pop_front();
				if (AcbDiag::On()) { // (acb-diag (d): que envio toma el render y la cabeza que queda)
					AcbDiag::RenderPhase(1, submission.queue_id, submission.serial, static_cast<uint32_t>(submission.type));
					AcbDiag::NoteHead(submission.queue_id, queue.empty() ? 0 : queue.front().serial, queue.size(),
					                  !queue.empty() && queue.front().blocked, queue.empty() ? 0 : static_cast<uint32_t>(queue.front().type));
				}
				gpu->m_submission_count--;
				gpu->m_next_queue = (static_cast<uint32_t>(selected_queue) + 1) % QueueCount;
				if (CullPrio::On()) {
					submission.prio_pick = prio_pick;
					if (selected_queue == 0) CullPrio::NoteQ0Pop(submission.serial);
				}
				submission.seg_pick = seg_pick; // (cull-prio-seg)
				gpu->m_processing = true;
				has_submission    = true;
				// (par-transicion) The first push after an unarmed slice: PROT-LOTE emptied first (its labels in memory).
				if (ParRender::g_need_drain && gpu->m_par_deferred != 0) {
					const uint64_t t0 = Speculation::NowNs();
					PageManager::FlushDeferredProtection();
					ParRender::g_tr_drains.fetch_add(1, std::memory_order_relaxed);
					ParRender::g_tr_drain_ns.fetch_add(Speculation::NowNs() - t0, std::memory_order_relaxed);
					ParRender::g_need_drain = false;
				} else if (ParRender::g_need_drain && !ParRender::Transicion()) {
					ParRender::g_need_drain = false;
				}
				gpu->ParFlushDeferred(&submission); // (par-ligero 2: I1/I2, before the slice is latched)
				ParRender::Latch(submission.par_pushed); // (par-render: the A/B window and whether this slice is armed, under the queue mutex)
				LiveControl::g_render_idle_since.store(0, std::memory_order_relaxed);
			}
		}
		if (should_stop) {
			// (par1) The ACB thread first: it records into this thread's stream, gone when this thread returns.
			if (gpu->m_acb_thread.joinable()) gpu->m_acb_thread.join();
			gpu->m_acb_spec.reset(); // (envio2: its thread; nothing is handed, the queues are empty)
			Tej::Stop();             // (tej: su hilo, antes que el renderer)
			if (Weave::Enabled()) Weave::StopAll(); // (weave: before the scout, its threads read the scout's write clock)
			Scout::Stop();                          // (nothing when it never started)
			{
				ParQueues::WorkScope work;
				gpu->m_gfx_cp->BufferWait();
			}
			gpu->m_renderer.GetMutex().ResignOwner();
			g_gpu_state  = nullptr;
			g_gpu_thread = false;
			return;
		}

		if (command) {
			EXIT_IF(g_current_processor != nullptr);
			LiveCounters::Add(LiveCounters::GuestCommands);
			{
				ParQueues::WorkScope work; // (par1: nothing unless KYTY_PAR_QUEUES=1)
				LiveCensus::Scope census(LiveCensus::GuestCommand, 0);
				// (envio2: what a guest command writes while a compute submission is handed is logged for its commit.)
				Spec::t_effects = gpu->m_acb_spec && gpu->m_acb_spec->Pending() ? &gpu->m_acb_spec->Log() : TejEffLog(); // (tej F2p)
				{
					RenderFases::Scope rf_cmd_(RenderFases::ComandoGuest); // (render-fases)
					command();
				}
				Spec::t_effects = nullptr;
			}

			Common::LockGuard lock(gpu->m_queue_mutex);
			gpu->m_processing = false;
			if (gpu->m_commands.empty() && gpu->m_submission_count == 0 && !gpu->m_acb_processing) {
				gpu->m_idle.SignalAll();
			}
			continue;
		}

		EXIT_IF(!has_submission);
		LiveTrace::Event(LiveTrace::RenderSlice,
		                 submission.queue_id | static_cast<uint32_t>(submission.type) << 8u | 1u << 17u,
		                 submission.frame_epoch | uint64_t {submission.commands.size()} << 32u);
		// (thread1, KYTY_RENDER_STATS: the slice's time on its side's virtual clock, LiveCensus::Par2; measurement only.)
		LiveCensus::Par2::Begin(submission.queue_id != 0 ? 1u : 0u);
		const uint64_t slice_epoch = ParQueues::On() ? ParQueues::WakeEpoch() : 0; // (par1)
		F0Measure::SliceBegin(submission.queue_id != 0); // (f0: a GPU stamp where the side changes)
		NativeRender::SliceBegin(submission.queue_id); // (f5, KYTY_NATIVE_RENDER=map)
		const bool complete = [&] {
			ParQueues::WorkScope work; // (par1: the queue lock for the slice; nothing unless KYTY_PAR_QUEUES=1)
			LiveCensus::Scope census(LiveCensus::Submission, submission.queue_id);
			RenderFases::Scope rf_proc_(RenderFases::ProcesoResto); // (render-fases)
			if (!RenderMt::On()) return gpu->Process(submission);
			// (render-mt) the GPU thread's translation time per queue: graphics (DCB) vs compute (ACB), for step 2
			const int64_t rm0 = RenderMt::NowNs();
			const bool    r   = gpu->Process(submission);
			const auto    rmd = static_cast<uint64_t>(RenderMt::NowNs() - rm0);
			if (submission.type != SubmissionType::FrameBoundary) LoteTemprano::NotaTrozo(rmd); // (lote-temprano)
			if (submission.type == SubmissionType::FrameBoundary) {
				RenderMt::Add(RenderMt::g_t.frames);
				RenderMt::Print();
				LoteTemprano::Fotograma(); // (lote-temprano: ventana A/B de 5 s)
			} else if (submission.queue_id == 0) {
				RenderMt::Add(RenderMt::g_t.ns_graf, rmd), RenderMt::Add(RenderMt::g_t.n_graf);
			} else {
				RenderMt::Add(RenderMt::g_t.ns_acb, rmd), RenderMt::Add(RenderMt::g_t.n_acb);
			}
			return r;
		}();
		NativeRender::SliceEnd(); // (f5)
		F0Measure::SliceEnd(); // (f0)
		if (ParQueues::On()) {
			ParQueues::g_side[0].slices.fetch_add(1, std::memory_order_relaxed);
			ParQueues::MaybeReport(static_cast<uint64_t>(gpu->m_done_num.load(std::memory_order_relaxed)),
			                       [](uint64_t handle) { return LocalPlatform::ThreadCpuSeconds(handle); });
		}
		LiveCensus::Par2::End(complete);
		// (trust1) ... and at the game's flip too (CommandProcessor::Flip during this slice): FlipPreparation alone never
		// came in a game session.
		if (const bool flipped = LiveCensus::Par2::TakeFlip(); flipped || submission.type == SubmissionType::FlipPreparation) {
			LiveCensus::Par2::Frame();
			RenderFases::Fotograma(static_cast<unsigned long long>(std::chrono::duration_cast<std::chrono::milliseconds>(
			                                                           std::chrono::system_clock::now().time_since_epoch())
			                                                           .count())); // (render-fases)
		}
		LiveTrace::Event(LiveTrace::RenderSlice,
		                 submission.queue_id | static_cast<uint32_t>(submission.type) << 8u |
		                     static_cast<uint32_t>(complete) << 16u,
		                 submission.frame_epoch | uint64_t {submission.commands.size()} << 32u);

		Common::LockGuard lock(gpu->m_queue_mutex);
		if (ParRender::g_slice_unarmed && ParRender::Transicion()) ParRender::g_need_drain = true; // (par-transicion)
		ParRender::g_slice_unarmed = false; // (par-ligero 2, I1: the unarmed slice is over)
		LiveCounters::Add(LiveCounters::Submissions);
		if (submission.seg_pick) { // (cull-prio-seg)
			if (!complete) CullPrioSeg::NoteBlockedInside();
			submission.seg_pick = false;
		}
		if (CullPrio::On()) { // (cull-prio)
			if (!complete && submission.prio_pick) CullPrio::NoteTriedBlocked();
			submission.prio_pick = false;
			if (complete && submission.queue_id == 0 && submission.prio_kind == Serie1::Cull) CullPrio::NoteCull(submission.enqueue_ns);
		}
		if (!complete) {
			LiveCounters::Add(LiveCounters::SubmissionRequeues);
			// (orden-acb) Suspended at a barrier: not blocked by anything outside; the compute heads (handed, blocked
			// when handed) are tried now, round robin from the next queue, and committed.
			const bool barrera     = std::exchange(gpu->m_orden_suspendida, false);
			submission.blocked     = !barrera;
			submission.block_epoch = slice_epoch; // (par1)
			if (AcbDiag::On()) { // (acb-diag (d))
				AcbDiag::RenderPhase(3, submission.queue_id, submission.serial, static_cast<uint32_t>(submission.type));
				AcbDiag::NoteHead(submission.queue_id, submission.serial, gpu->m_queues[submission.queue_id].size() + 1, submission.blocked,
				                  static_cast<uint32_t>(submission.type));
			}
			gpu->m_queues[submission.queue_id].push_front(std::move(submission));
			gpu->m_submission_count++;
			if (barrera)
				for (uint32_t id = 0; id < QueueCount; ++id)
					if (!gpu->m_queues[id].empty()) gpu->m_queues[id].front().blocked = false;
		} else {
			if (AcbDiag::On()) // (acb-diag4: el envio acabo; antes la fase seguia en "procesando" para siempre)
				AcbDiag::RenderPhase(5, submission.queue_id, submission.serial, static_cast<uint32_t>(submission.type));
			for (auto& queue: gpu->m_queues) {
				if (!queue.empty()) {
					queue.front().blocked = false;
				}
			}
		}
		gpu->m_processing = false;
		if (gpu->m_commands.empty() && gpu->m_submission_count == 0 && !gpu->m_acb_processing) {
			gpu->m_idle.SignalAll();
		}
	}
}

// (par1, KYTY_PAR_QUEUES=1) The ACB thread: the compute queues' submissions, round robin, as the GPU thread took them
// before (ThreadRun), each slice with the queue lock (par-queues.h); a submission stopped at a WAIT_REG_MEM is tried
// again when the GPU thread writes a label (ParWake) or after 100 us (memory the game's CPU writes). It runs no guest
// commands of its own accord (ProcessPm4 runs those queued, between packets, as on the GPU thread) and stops when the
// GPU thread stops (m_acb_stop) with its queues empty.
void GuestGpu::AcbThreadRun(GuestGpu* gpu, void* stream) {
	LocalPlatform::SetThreadName("Kyty.Acb");
	KYTY_PROFILER_THREAD("Thread_Acb");
	g_gpu_thread      = true;
	g_gpu_state       = gpu;
	ParQueues::t_side = 1;
	ParQueues::g_side[1].cpu_handle.store(LocalPlatform::CurrentThreadHandle(), std::memory_order_relaxed);
	PageManager::DeferReadProtection(true);
	gpu->m_renderer.GetMutex().BecomeOwner();
	BdaDirtyRegions::g_translating = true;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	LocalVulkanRecording::AdoptProducer(stream);
#else
	(void)stream;
#endif
	constexpr uint32_t ComputeQueues = QueueCount - 1;
	for (;;) {
		PageManager::FlushDeferredProtection();
		Submission submission;
		bool       stop = false;
		{
			Common::LockGuard lock(gpu->m_queue_mutex);
			for (;;) {
				const uint64_t seen     = ParQueues::WakeEpoch();
				int            selected = -1;
				bool           queued   = false;
				for (uint32_t offset = 0; offset < ComputeQueues; ++offset) {
					const auto id    = 1u + (gpu->m_acb_next_queue - 1u + offset) % ComputeQueues;
					auto&      queue = gpu->m_queues[id];
					if (queue.empty()) continue;
					queued = true;
					if ((!queue.front().blocked || gpu->ParRetry(queue.front())) && gpu->CanProcessSubmission(queue.front())) {
						selected = static_cast<int>(id);
						break;
					}
				}
				if (selected >= 0) {
					auto& queue = gpu->m_queues[static_cast<uint32_t>(selected)];
					submission  = std::move(queue.front());
					queue.pop_front();
					gpu->m_submission_count--;
					gpu->m_acb_next_queue = 1u + static_cast<uint32_t>(selected) % ComputeQueues;
					gpu->m_acb_processing = true;
					gpu->m_acb_epoch      = submission.frame_epoch;
					break;
				}
				if (gpu->m_acb_stop && !queued) {
					stop = true;
					break;
				}
				// (A flush either thread deferred goes before this one sleeps: the open command buffer is shared.)
				gpu->m_queue_mutex.Unlock();
				bool flushed = false;
				{
					ParQueues::WorkScope work;
					if (gpu->m_renderer.GetCommandScheduler().FlushPending()) {
						gpu->m_renderer.GetCommandScheduler().FlushDeferred();
						flushed = true;
					}
				}
				gpu->m_queue_mutex.Lock();
				if (flushed) continue;
				const uint64_t start = ParQueues::NowNs();
				ParQueues::g_sleepers.fetch_add(1, std::memory_order_seq_cst);
				if (ParQueues::WakeEpoch() == seen && !gpu->m_acb_stop) {
					if (queued) gpu->m_work_available.WaitFor(&gpu->m_queue_mutex, 100);
					else gpu->m_work_available.Wait(&gpu->m_queue_mutex);
				}
				ParQueues::g_sleepers.fetch_sub(1, std::memory_order_seq_cst);
				if (queued) {
					ParQueues::g_side[1].label_waits.fetch_add(1, std::memory_order_relaxed);
					ParQueues::g_side[1].label_wait_ns.fetch_add(ParQueues::NowNs() - start, std::memory_order_relaxed);
					// (As the GPU thread's 100 us wait: a label the game's CPU writes moves no epoch.)
					for (uint32_t id = 1; id < QueueCount; ++id)
						if (!gpu->m_queues[id].empty()) gpu->m_queues[id].front().blocked = false;
				}
			}
		}
		if (stop) break;

		LiveTrace::Event(LiveTrace::RenderSlice,
		                 submission.queue_id | static_cast<uint32_t>(submission.type) << 8u | 1u << 17u,
		                 submission.frame_epoch | uint64_t {submission.commands.size()} << 32u);
		const uint64_t slice_epoch = ParQueues::WakeEpoch();
		const bool     complete    = [&] {
            ParQueues::WorkScope work;
            return gpu->Process(submission);
		}();
		ParQueues::g_side[1].slices.fetch_add(1, std::memory_order_relaxed);
		LiveTrace::Event(LiveTrace::RenderSlice,
		                 submission.queue_id | static_cast<uint32_t>(submission.type) << 8u |
		                     static_cast<uint32_t>(complete) << 16u,
		                 submission.frame_epoch | uint64_t {submission.commands.size()} << 32u);

		Common::LockGuard lock(gpu->m_queue_mutex);
		LiveCounters::Add(LiveCounters::Submissions);
		if (!complete) {
			LiveCounters::Add(LiveCounters::SubmissionRequeues);
			submission.blocked     = true;
			submission.block_epoch = slice_epoch;
			gpu->m_queues[submission.queue_id].push_front(std::move(submission));
			gpu->m_submission_count++;
		} else {
			for (uint32_t id = 1; id < QueueCount; ++id)
				if (!gpu->m_queues[id].empty()) gpu->m_queues[id].front().blocked = false;
		}
		gpu->m_acb_processing = false;
		gpu->m_work_available.SignalAll(); // (the GPU thread's frame boundary, or its stop, may wait for this)
		if (!gpu->m_processing && gpu->m_commands.empty() && gpu->m_submission_count == 0) gpu->m_idle.SignalAll();
	}
	{
		ParQueues::WorkScope work; // (the other owner is outside the render mutex)
		gpu->m_renderer.GetMutex().ResignOwner();
	}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	LocalVulkanRecording::AdoptProducer(nullptr);
#endif
	PageManager::FlushDeferredProtection();
	PageManager::DeferReadProtection(false);
	BdaDirtyRegions::g_translating = false;
	ParQueues::t_side              = -1;
	g_gpu_state                    = nullptr;
	g_gpu_thread                   = false;
}

// (medir-cull, KYTY_MEDIR_CULL=1) Una marca de tiempo de GPU en el buffer abierto del planificador (solo el hilo que traduce
// sin grabadora de especulacion; como cola1).
static void MedirCullMarca(CommandScheduler& scheduler, MedirCull::Marca marca) {
	if (CommandScheduler::ThreadRecorder() != nullptr || !scheduler.Active()) return;
	MedirCull::GpuMarca(static_cast<VkCommandBuffer>(scheduler.Current().Handle()), marca);
}

bool GuestGpu::Process(Submission& submission) {
	// (fuera-region, medida; only with the speculation made - KYTY_SPECULATE on -, two clock reads) Where the render
	// thread's Process time goes outside the parallel region (Speculation::Report, line [fuera-region]).
	struct OutsideTime {
		Speculation* speculation;
		Submission&  s;
		uint64_t     start;
		~OutsideTime() {
			if (speculation == nullptr) return;
			// (corte-lote, medida) Con KYTY_CORTE_PAR en ventanas, solo las de B (el informe divide por fotogramas B).
			if (Corte::ParOn() && ParRender::AbConfigured() && !ParRender::g_latch_b.load(std::memory_order_relaxed)) return;
			const auto kind = s.queue_id != 0 || s.type == SubmissionType::Compute       ? Speculation::OutCompute
			                  : s.type != SubmissionType::Graphics                         ? Speculation::OutFlip
			                  : !s.constant_commands.empty()                               ? Speculation::OutCcb
			                  : !s.par_pushed                                              ? Speculation::OutNotPushed
			                                                                               : Speculation::OutRegion;
			const uint64_t ns = Speculation::NowNs() - start;
			speculation->NoteOutside(kind, ns);
			if (!CorteAcb::Wanted()) return;
			// (corte-acb, medida) ACB y DCB fuera del bucle de trozos por su plan de cortes (despues de medir).
			if (kind == Speculation::OutCompute) {
				CorteAcb::Add(CorteAcb::g.acb_ns, ns);
				CorteAcb::Add(CorteAcb::g.acb_n);
			} else if ((kind == Speculation::OutNotPushed || (kind == Speculation::OutRegion && s.par_light)) &&
			           Corte::ParOn()) {
				if (s.corte_cat == 0xff) {
					thread_local Corte::PlanOut plan;
					Corte::Plan(s.commands, s.reset_processor, plan);
					uint32_t safe_max = 0;
					for (const auto& sg: plan.segs)
						if (sg.safe) safe_max = std::max(safe_max, sg.work);
					s.corte_cat = static_cast<uint8_t>(safe_max >= 64              ? CorteAcb::LightSafeMid
					                                   : safe_max > 0              ? CorteAcb::LightSafeSmall
					                                   : plan.opaque               ? CorteAcb::LightOpaque
					                                                               : CorteAcb::LightUnsafe);
					CorteAcb::Add(CorteAcb::g.light_n[s.corte_cat]);
				}
				CorteAcb::Add(CorteAcb::g.light_ns[s.corte_cat], ns);
			}
		}
	} outside_time {m_speculation.get(), submission, m_speculation ? Speculation::NowNs() : 0};
	BdaDirtyRegions::Publish();
	if (submission.type == SubmissionType::FrameBoundary) {
		EXIT_IF(submission.started || submission.queue_id != 0);
		Common::LockGuard lock(m_queue_mutex);
		EXIT_IF(submission.frame_epoch != m_consumed_frame);
		++m_done_num;
		++m_consumed_frame;
		ParRender::LigeroTotalFrame(); // (par-ligero 2)
		ParRender::TransicionFrame();  // (par-transicion)
		ParRender::NoteFrameWindow();  // (corte-lote, medida: fotogramas B del informe)
		CullPrio::OnFrame(LiveControl::g_render_idle_ns); // (cull-prio: A/B por fotograma)
		CullPrioSeg::OnFrame(Serie1::NowNs()); // (cull-prio-seg)
		CullAnterior::OnFrame(LiveControl::g_render_idle_ns); // (cull-anterior: A/B por fotograma)
		ComputePuroAb::OnFrame(LiveControl::g_render_idle_ns); // (compute-puro A/B)
		FrameNativo2::g_guest_consumed.fetch_add(1, std::memory_order_acq_rel); // (FRAME-NATIVO2 v13: fotograma traducido)
		if (::CensoCoh::On()) ::CensoCoh::g_frame.fetch_add(1, std::memory_order_relaxed); // (censo-coh)
		m_idle.SignalAll();
		if (Serie1::Mode() != 0) ++Serie1::g_c.frames; // (serie1; the GPU thread's, as every Serie1 counter)
		if (ParQueues::On()) m_work_available.SignalAll(); // (par1: the ACB thread waits for the next frame's)
		if (DsCensoDcb::On()) DsCensoDcb::OnFrameBoundary(); // (w7: [censo-dcb] cada 5 s)
		Envio1::NoteFrame(); // (envio1, KYTY_ENVIO1=1)
		PrepMt::OnFrame();   // (prep-mt: [prep-mt] cada 5 s)
		if (Mt::WeaveKyty::Activo()) Mt::WeaveKyty::LogCada5s(); // (int-weave2-b2: [mt-weave] B2 cada 5 s) // [MT-WEAVE]
		CensoPm4::OnFrame(); // (w18)
		CullFlush::OnFrame(); // (cull-flush: the per-frame cap restarts here; FlipPreparation never comes in a game session)
		if (ParRender::ModeOn()) ParAcbYa::OnFrame(LiveControl::g_render_idle_ns); // (par-acb-ya: solo con el modo 4)
		if (CorteAcb::Wanted()) { // (corte-acb: [corte-acb] cada 300 fotogramas)
			// (Como [fuera-region]: con KYTY_CORTE_PAR en ventanas solo cuentan los fotogramas B.)
			if (!(Corte::ParOn() && ParRender::AbConfigured() && !ParRender::g_latch_b.load(std::memory_order_relaxed)))
				CorteAcb::Frame(CorteAcb::On());
			CorteAcb::MaybePrint([](double) {});
		}
		if (const double frames = Envio2::NoteFrame(); frames > 0) Envio3::Print(frames); // (envio2/envio3)
		if (Repite::On()) Repite::EndFrame(); // (repite-medida: [repite] cada 5 s)
		return true;
	}
	// (repite-medida, KYTY_REPITE_MEDIDA=1) La DCB de la cola 0: lo que el hilo de render traduce de ella, un trozo (otro
	// envio: nada en la huella).
	const Repite::DcbScope repite_dcb(submission.queue_id == 0 && submission.type == SubmissionType::Graphics);
	struct RepiteDone {
		const Repite::DcbScope& scope;
		const Submission&       s;
		~RepiteDone() { scope.Complete(s.command_complete); }
	} repite_done {repite_dcb, submission};
	const bool first_slice = !submission.started;
	// (mt paso 3, KYTY_MT=1; mt/enganche.h) Cada envio se cuenta una vez con su camino y su motivo; en este paso ninguno entra
	// al orquestador (todo sigue por el camino actual de abajo). Con KYTY_MT=0 Activo() es false: no hace nada.
	const bool mt_on = Mt::Enganche::Activo() && GuestGpu::IsGpuThread();
	if (mt_on && first_slice)
		(void)Mt::Enganche::Nota({submission.type == SubmissionType::Graphics, submission.type == SubmissionType::Compute,
		                          submission.queue_id, !submission.constant_commands.empty(),
		                          kyty_local_speculate_mode.load(std::memory_order_relaxed), static_cast<uint32_t>(Tej::Mode())});
	const Mt::Enganche::Tiempo mt_tiempo(mt_on && submission.queue_id == 0 && submission.type == SubmissionType::Graphics);
	const PrepMt::ProcessTimer prep_timer; // (prep-mt: ms/fot del render en Process, A/B)
	// (cola1, KYTY_COLA1=1: solo mide) el trozo, con su tipo; un cull de la cola 0 lleva sus marcas de GPU.
	const bool cola1_q0 = Cola1::On() && submission.queue_id == 0 && submission.type == SubmissionType::Graphics &&
	                      submission.constant_commands.empty();
	if (Cola1::On()) {
		Cola1::SliceBegin();
		if (cola1_q0 && first_slice) {
			submission.cola1_kind = Serie1::Classify(submission.commands);
			if (submission.cola1_kind == Serie1::Cull)
				submission.cola1_waits = static_cast<uint16_t>(
				    std::min<uint32_t>(65535u, Cola1::CountWaits(submission.commands.data(), submission.commands.size())));
		}
	}
	const bool cola1_cull = cola1_q0 && submission.cola1_kind == Serie1::Cull;
	// (par2, KYTY_PAR2=1/2) Una DCB de la cola 0 en el carril 0 de este hilo: ticket = serial, enviada en orden al
	// completarse (local/par2.h). Fase 1: identidad (mismos executors, buffer abierto y anillo): misma imagen.
	Par2::DcbScope par2_dcb(submission.queue_id == 0 && submission.type == SubmissionType::Graphics, first_slice,
	                        submission.serial, kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0,
	                        ParQueues::On(), CommandScheduler::ThreadRecorder() != nullptr);
	// (w7) KYTY_CENSO_DCB=1: el tiempo de este trozo, al sitio del juego que envio la DCB (local/ds-censo-dcb.h).
	std::optional<DsCensoDcb::Slice> censo_dcb;
	if (DsCensoDcb::On())
		censo_dcb.emplace(submission.queue_id == 0 && submission.type == SubmissionType::Graphics, submission.commands.data());
	// (gpu-tiempo, KYTY_TECHO=1) marca de GPU con el grupo del sitio al empezar el trozo y "emulador" al acabarlo.
	const GpuTiempo::SliceScope gpu_tiempo(censo_dcb.has_value(),
	                                       censo_dcb ? static_cast<uint32_t>(DsCensoDcb::g_sites[censo_dcb->site].key.load(
	                                                       std::memory_order_relaxed))
	                                                 : 0u,
	                                       !(submission.queue_id == 0 && submission.type == SubmissionType::Graphics));
	// (w11b) [nativo-vgeo]: dispatches por CS dentro de la ACB #4 de a0ed3e.
	const VgeoNativo::TargetScope vgeo_target(censo_dcb ? DsCensoDcb::g_sites[censo_dcb->site].key.load(std::memory_order_relaxed) : 0);
	// (w18) [censo-pm4]: tiempo por paquete PM4 y por fase en los bloques caros del censo.
	const CensoPm4::SliceScope censo_pm4(censo_dcb ? DsCensoDcb::g_sites[censo_dcb->site].key.load(std::memory_order_relaxed) : 0);
	// (techo-escena, KYTY_TECHO_ESCENA=1/2, solo prueba) los draws de las DCB del pase de escena, saltados.
	const TechoEscena::Scope techo_escena(censo_dcb && TechoEscena::Mode() != 0
	                                          ? DsCensoDcb::g_sites[censo_dcb->site].key.load(std::memory_order_relaxed)
	                                          : 0);
	// (envio1, KYTY_ENVIO1=1: a compute queue's submission, measured.)
	const Envio1::AcbScope envio1_acb(submission.queue_id != 0);
	const Envio2::GpuScope envio2_gpu(submission.queue_id != 0 && m_acb_spec != nullptr); // (envio2)
	auto& cp = GetProcessor(submission.queue_id);
	if (first_slice && submission.queue_id == 0) cp.FotoMtSuelta(); // (una DCB que no llega a la pasada no compara con la anterior) // [MT-FOTO]
	// (serie1) KYTY_SERIE1=1/2: a queue-0 command buffer of the XPR culling's shape (dispatches and a label, no draw, no
	// indirect buffer, no flip: local/serie1.h). =1: recorded into a command buffer of the second Vulkan queue (lane 1),
	// translated here as always (same processor, same order); its semaphore waits are the graphics ticks that last wrote
	// (or used, for its writes) what it touches, and every later graphics submission waits for it (lanes' safe mode).
	bool serie1_cull = false;
	bool envio_cull  = false; // (cull-envio) solo decide el envio; nada mas de serie1/parpadeo8 cambia
	// (cull-envio) Sin serie1: solo clasificar (sale en el primer draw) para enviar el cull al traducirlo.
	if (Serie1::Mode() == 0 && CullBits::Envio() && submission.queue_id == 0 && submission.type == SubmissionType::Graphics &&
	    submission.constant_commands.empty()) {
		if (first_slice) submission.serie1_kind = Serie1::Classify(submission.commands);
		envio_cull = submission.serie1_kind == Serie1::Cull;
	}
	if (Serie1::Mode() != 0 && submission.queue_id == 0 && submission.type == SubmissionType::Graphics &&
	    submission.constant_commands.empty()) {
		if (first_slice) {
			submission.serie1_kind = Serie1::Classify(submission.commands);
			++Serie1::g_c.classified[submission.serie1_kind & 7u];
		}
		serie1_cull = submission.serie1_kind == Serie1::Cull;
		if (first_slice && !serie1_cull) Serie1::NoteGraphicsStart();
		Serie1::MaybeReport(m_renderer.GetCommandScheduler().GetMasterSemaphore().LanesOn());
	}
	// (cpu2, KYTY_SERIE1_AB: the window decides at the culling's first slice; its later slices keep that lane.)
	if (serie1_cull && first_slice) submission.serie1_lane1 = Serie1::LaneNow();
	const bool serie1_lane = serie1_cull && submission.serie1_lane1 && !ParQueues::On() &&
	                         m_renderer.GetCommandScheduler().GetMasterSemaphore().LanesOn();
	if (serie1_cull && first_slice) {
		++(serie1_lane ? Serie1::g_c.culls_lane1 : Serie1::g_c.no_lane);
		Serie1::g_ultimo = serie1_lane || Serie1::PrisaNow() ? 1 : 0; // (prisa1: en mode 2, B = ventana de prisa)
	}
	// KYTY_ASYNC_COMPUTE: the game's compute queues on the second Vulkan queue (lane-sync.h).
	// (par1, KYTY_PAR_QUEUES=1: lane 0 always: both threads record into the one open command buffer.)
	// (serie1: KYTY_SERIE1=1 alone makes the second queue for the culling only: the compute queues stay on lane 0.)
	static const bool acb_lane = !Serie1::WantsLanes() || Serie1::AsyncComputeEnv();
	m_renderer.GetCommandScheduler().SetLane(serie1_lane || (submission.queue_id != 0 && !ParQueues::On() && acb_lane) ? 1 : 0);
	Serie1::g_open_cull = serie1_lane;
	// KYTY_NATIVE_MEMORY: what the guest wrote before this submission invalidated before the command processor reads any
	// of its memory (command buffers, descriptors, constants: the guest wrote them before submitting, and the queue's
	// lock orders those writes before this thread took the submission) and before any of its resources is used
	// (GpuResourceManager::SweepCpuWrites). At its first slice only: a slice resumed at a WAIT_REG_MEM sweeps when the
	// wait is satisfied (CommandProcessor::WaitRegMem), the only point where the guest hands memory over meanwhile; one
	// before each retry of an unsatisfied wait was most of the ~1100 sweeps a second. Nothing otherwise.
	// (ww2, KYTY_WRITE_WATCH_MODE=poll: no sweep when one began after the game queued this submission - it read every
	// write the game made before queueing it, PageManager::SweptSince; the queue was a few submissions deep.)
	if (first_slice) {
		// (envio3: what it finds CPU-written is logged for the compute submissions in flight, Speculation::Log.)
		// (spec5: or for the graphics speculation's commits, with KYTY_SPECULATE under KYTY_NATIVE_MEMORY.)
		Spec::t_effects = Envio3::Mode() != 0 && m_acb_spec && m_acb_spec->Pending() ? &m_acb_spec->Log()
		                  : m_speculation                                            ? &m_speculation->Log()
		                                                                             : TejEffLog(); // (tej F2p)
		// (corte-acb) Con las dos especulaciones, el barrido llega a las dos.
		Spec::t_effects2 = m_acb_spec && m_speculation && Spec::t_effects == &m_acb_spec->Log() ? &m_speculation->Log() : nullptr;
		M4cFeed(); // (corte-acb3)
		const uint64_t censo_sweep_t0 = DsCensoDcb::On() ? DsCensoDcb::NowNs() : 0; // (w7)
		CensoPm4::Mark(CensoPm4::KSweep); // (w18)
		m_renderer.GetGpuResources().SweepCpuWrites((PageManager::SweptSince(submission.sweep_stamp) ||
		                                             (!PageManager::WatchPolled() && GpuResourceManager::NativeSweptSince(submission.sweep_stamp)))
		                                                ? GpuResourceManager::SweepReason::CoveredSubmission
		                                                : GpuResourceManager::SweepReason::Handover);
		Spec::t_effects  = nullptr;
		Spec::t_effects2 = nullptr; // (corte-acb)
		Spec::t_effects_c = {}; // (corte-acb3)
		if (censo_sweep_t0 != 0) DsCensoDcb::g_sweep_ns.fetch_add(DsCensoDcb::NowNs() - censo_sweep_t0, std::memory_order_relaxed);
		CensoPm4::Mark(CensoPm4::KSlice); // (w18)
	}

	if (first_slice && submission.reset_processor) {
		cp.Reset();
	}

	if (first_slice) {
		submission.started = true;
		if (submission.type == SubmissionType::Graphics && Scout::Running()) [[unlikely]]
			Scout::BeginSubmission(submission.scout_sequence);
#if KYTY_WEAVE_HOOKS
		// (The weave: queue 0's graphics submissions woven, its others not; paused while KYTY_SPECULATE=4.)
		if (Weave::Enabled() && submission.queue_id == 0) [[unlikely]]
			cp.WeaveSubmission(submission.type == SubmissionType::Graphics ? submission.scout_sequence : 0);
#endif
		cp.SetSubmitId(++m_submit_id);
		cp.ResetDeCe();
		cp.SetFlip({});
	}
	// (mt paso 6b) Despues de Reset/ResetDeCe/SetFlip, como prep-mt: la pasada parte del estado con el que la serie empieza. // [MT-FOTO]
	if (mt_on && first_slice && submission.queue_id == 0 && submission.type == SubmissionType::Graphics) // [MT-FOTO]
		cp.FotoMtEmpieza(submission.commands, submission.constant_commands.empty()); // [MT-FOTO]
	struct FotoMtFin { // (al salir de esta parte, por donde sea: la pasada ya no lee la DCB) // [MT-FOTO]
		CommandProcessor& c; // [MT-FOTO]
		~FotoMtFin() { c.FotoMtTermina(); } // [MT-FOTO]
	} foto_mt_fin {cp}; // [MT-FOTO]
	// (prep-mt, KYTY_PREP_MT) Una DCB de la cola grafica traducida por el camino normal: el trabajador la pasa con el estado
	// de ahora (despues del barrido de lo que escribio la CPU) y prepara la evaluacion de las tablas de sus draws.
	const bool prep_dcb = PrepMt::g_mode && submission.queue_id == 0 && submission.type == SubmissionType::Graphics &&
	                      submission.constant_commands.empty() && kyty_local_speculate_mode.load(std::memory_order_relaxed) == 0 &&
	                      Tej::Mode() == 0;
	if (prep_dcb && first_slice) {
		if (PrepMt::g_worker == nullptr) PrepMt::g_worker = new PrepMt::Worker();
		PrepMt::g_worker->Begin(m_renderer, cp, submission.commands);
	}

	// The graphics queue's command buffers, speculation on: speculatively first (speculation.h).
	// (spec5, KYTY_NATIVE_MEMORY: a speculation translates on other threads, ahead of the sweeps of the write watch that
	// tell the caches what the guest wrote, GpuResourceManager::SweepCpuWrites. Every sweep logs what it found
	// CPU-written in the speculation's effects log - the first slice's below, the waits' and flips' inside the
	// EffectsScope -, and each commit checks its clean reads, its images and its buffers against it: a stop, translated
	// the normal way, never stale data.)
	// (par-render: in mode 4 only what was pushed; the rest the normal way, as without it.)
	const bool speculate = submission.type == SubmissionType::Graphics && submission.queue_id == 0 &&
	                       kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 &&
	                       (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 4 ||
	                        (submission.par_pushed && !submission.par_light)); // (par-ligero: normal way)
	// (par-ligero) The GPU thread's time on a light one, for the report.
	struct LightTime {
		const Submission& s;
		uint64_t          start = 0;
		explicit LightTime(const Submission& sub): s(sub) {
			if (s.par_light) start = Speculation::NowNs();
		}
		~LightTime() {
			if (start != 0) ParRender::g_lig_ns.fetch_add(Speculation::NowNs() - start, std::memory_order_relaxed);
		}
		KYTY_CLASS_NO_COPY(LightTime);
	} light_time {submission};
	if (speculate && !m_speculation) m_speculation = std::make_unique<Speculation>(m_renderer);
	// (What the translation does a speculation not committed yet must see.)
	struct EffectsScope {
		EffectsScope(Speculation* speculation, Speculation* also) {
			Spec::t_effects  = speculation != nullptr ? &speculation->Log() : TejEffLog(); // (tej F2p: KYTY_TEJ, su registro)
			Spec::t_effects2 = also != nullptr && also != speculation ? &also->Log() : nullptr; // (corte-acb)
		}
		~EffectsScope() { Spec::t_effects = nullptr, Spec::t_effects2 = nullptr, Spec::t_effects_c = {}; }
		KYTY_CLASS_NO_COPY(EffectsScope);
	} effects_scope {m_speculation && ParRender::Armed() ? m_speculation.get() // (par-render: not in a slice not armed)
	                 : m_acb_spec && m_acb_spec->Pending() ? m_acb_spec.get() // (envio2: one handed or blocked)
	                                                        : nullptr,
	                 // (corte-acb) armado y con ACB en vuelo: lo que escribe esta entrega llega tambien a esas ACB
	                 m_speculation && ParRender::Armed() && m_acb_spec && m_acb_spec->Pending() ? m_acb_spec.get() : nullptr};
	M4cFeed(); // (corte-acb3: y a los modos 4 de las colas de computo con trabajo en vuelo)
	// (tej, KYTY_TEJ F1) Una DCB de la cola 0: el hilo de render compara en el primer draw de cada paquete de la sombra.
	const Tej::GpuSlice tej_slice(submission.queue_id == 0 && submission.type == SubmissionType::Graphics &&
	                                  submission.constant_commands.empty(),
	                              submission.serial, first_slice);

	cp.BufferInit();
	bool complete = true;
	// (cola1) Marcas de GPU al empezar el cull (en el buffer abierto, carril 0, sin grabadora de especulacion).
	if (cola1_cull && first_slice && submission.cola1_gpu < 0 && !serie1_lane &&
	    CommandScheduler::ThreadRecorder() == nullptr && m_renderer.GetCommandScheduler().Active())
		submission.cola1_gpu = Cola1::GpuBegin(static_cast<VkCommandBuffer>(m_renderer.GetCommandScheduler().Current().Handle()));
	// (medir-cull, KYTY_MEDIR_CULL=1) Cull del XPR de la cola 0: TOP + BOTTOM al empezar (la GPU llega / lo de delante acabado);
	// la primera DCB de la cola 0 tras un cull: TOP (inicio del trabajo siguiente). Solo mide.
	if (MedirCull::On() && first_slice && submission.queue_id == 0 && submission.type == SubmissionType::Graphics &&
	    submission.constant_commands.empty() && !serie1_lane) {
		submission.medir_cull = Serie1::Classify(submission.commands) == Serie1::Cull ? 1 : 2;
		auto& scheduler = m_renderer.GetCommandScheduler();
		if (submission.medir_cull == 1) {
			MedirCullMarca(scheduler, MedirCull::MCullTop);
			MedirCullMarca(scheduler, MedirCull::MCullIni);
		} else if (MedirCull::SigPendiente()) {
			MedirCullMarca(scheduler, MedirCull::MSigTop);
		}
	}

	switch (submission.type) {
		case SubmissionType::Graphics: {
			bool progressed = false;
			// (The speculation's report: the graphics queue's time while it is on.)
			struct QueueTime {
				Speculation* speculation;
				uint64_t     start = Speculation::NowNs();
				~QueueTime() {
					if (speculation != nullptr) speculation->NoteQueueTime(Speculation::NowNs() - start);
				}
			} queue_time {speculate ? m_speculation.get() : nullptr};
			// KYTY_SPECULATE=4: chunk by chunk, each committed as the speculation's threads translated it, or translated
			// the normal way up to where the next begins (Speculation::CommitReady).
			if (speculate && submission.constant_commands.empty() &&
			    kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4) {
				const Speculation::Job job {submission.serial, submission.commands};
				for (;;) {
					if (!submission.spec_normal) {
						const auto outcome = m_speculation->Blocked(submission.serial)
						                         ? m_speculation->Resume(cp, submission.command_execution)
						                         : m_speculation->CommitReady(cp, job, submission.spec_chunk,
						                                                      submission.command_execution, submission.spec_end);
						progressed |= outcome != Speculation::Outcome::None;
						if (outcome == Speculation::Outcome::Blocked) break;
						if (outcome == Speculation::Outcome::Whole) {
							submission.command_complete = true;
							break;
						}
						if (outcome == Speculation::Outcome::Chunk) {
							++submission.spec_chunk;
							continue;
						}
						submission.spec_normal = true;
					}
					cp.SetStopAt(submission.spec_end ? &*submission.spec_end : nullptr);
					const auto normal_t0 = Speculation::NowNs(); // (espera-pase: el "rest" del informe, la parte normal)
					const auto processed = cp.Process(submission.command_execution, submission.commands);
					{
						const auto normal_ns = Speculation::NowNs() - normal_t0;
						m_speculation->NoteNormalTime(normal_ns);
						// (velo) Con fin conocido: un segmento del render; sin el: la cola entera (la pasada no habia cortado).
						(submission.spec_end ? Velo::g_norm_end_ns : Velo::g_norm_tail_ns).fetch_add(normal_ns, std::memory_order_relaxed);
						(submission.spec_end ? Velo::g_norm_end_n : Velo::g_norm_tail_n).fetch_add(1, std::memory_order_relaxed);
					}
					if (CorteAcb::Wanted()) { // (corte-acb, medida: el "resto" por causa)
						const auto miss = std::min<uint32_t>(m_speculation->LastMiss(), CorteAcb::MissKinds - 1);
						CorteAcb::Add(CorteAcb::g.miss_ns[miss], Speculation::NowNs() - normal_t0);
						CorteAcb::Add(CorteAcb::g.miss_n[miss]);
					}
					cp.SetStopAt(nullptr);
					progressed |= submission.command_execution.MadeProgress();
					if (cp.TakeStopReached()) {
						submission.spec_normal = false;
						submission.spec_end.reset();
						++submission.spec_chunk;
						continue;
					}
					submission.command_complete = processed == Pm4ProcessResult::Complete;
					break;
				}
				submission.constant_complete = true;
				complete                     = submission.command_complete;
				if (complete) m_renderer.GetGpuResources().EndSubmission();
				// (What a commit blocked at a wait committed before it is flushed too.)
				if (progressed || m_speculation->Blocked(submission.serial)) cp.BufferFlush();
				break;
			}
			// (From its start, or from a wait the normal translation stopped at, which a speculation may find satisfied
			// now; one that stopped at a wait goes on from there when the work it committed satisfied it.)
			auto outcome = Speculation::Outcome::None;
			if (speculate && m_speculation->Blocked(submission.serial)) {
				// (A commit waiting at a wait hole: on from there.)
				outcome = m_speculation->Resume(cp, submission.command_execution);
				progressed |= outcome == Speculation::Outcome::Partly;
				while (outcome == Speculation::Outcome::Partly && CommandProcessor::AtWait(submission.command_execution)) {
					outcome = m_speculation->TranslateAndCommit(cp, submission.serial, submission.commands,
					                                            submission.command_execution);
					progressed |= outcome == Speculation::Outcome::Partly;
				}
			} else if (speculate && submission.constant_commands.empty() &&
			           (first_slice || CommandProcessor::AtWait(submission.command_execution))) {
				const auto mode = kyty_local_speculate_mode.load(std::memory_order_relaxed);
				// KYTY_SPECULATE=3: from its start, translated ahead with the graphics queue's command buffers after it.
				if (first_slice && mode == 3) {
					std::vector<Speculation::Job> queued;
					{
						Common::LockGuard lock(m_queue_mutex);
						for (const auto& next: m_queues[0])
							queued.push_back({next.serial, next.commands, next.reset_processor,
							                  next.type == SubmissionType::FlipPreparation ? Speculation::Job::Kind::Flip
							                  : next.type == SubmissionType::Graphics && next.constant_commands.empty()
							                      ? Speculation::Job::Kind::Graphics
							                      : Speculation::Job::Kind::Other});
					}
					outcome = m_speculation->CommitAhead(cp, {submission.serial, submission.commands}, queued,
					                                     submission.command_execution);
				} else {
					outcome = m_speculation->TranslateAndCommit(cp, submission.serial, submission.commands,
					                                            submission.command_execution);
				}
				progressed |= outcome == Speculation::Outcome::Partly;
				while (outcome == Speculation::Outcome::Partly && CommandProcessor::AtWait(submission.command_execution)) {
					outcome = m_speculation->TranslateAndCommit(cp, submission.serial, submission.commands,
					                                            submission.command_execution);
					progressed |= outcome == Speculation::Outcome::Partly;
				}
			}
			if (outcome == Speculation::Outcome::Blocked) {
				// (What it committed before the wait is flushed; the submission waits as at a wait of its own.)
				cp.BufferFlush();
				complete = false;
				break;
			}
			if (outcome == Speculation::Outcome::Whole) {
				submission.command_complete  = true;
				submission.constant_complete = true;
				m_renderer.GetGpuResources().EndSubmission();
				cp.BufferFlush();
				break;
			}
			// The rest the normal way (what was committed is progress: its holes' work is flushed with it).
			submission.constant_complete |= submission.constant_commands.empty();
			for (;;) {
				bool round_progress = false;
				if (!submission.constant_complete) {
					submission.constant_complete =
					    cp.Process(submission.constant_execution, submission.constant_commands) ==
					    Pm4ProcessResult::Complete;
					round_progress |= submission.constant_execution.MadeProgress();
				}
				cp.SetCeComplete(submission.constant_complete);
				if (!submission.command_complete) {
					submission.command_complete =
					    cp.Process(submission.command_execution, submission.commands) ==
					    Pm4ProcessResult::Complete;
					round_progress |= submission.command_execution.MadeProgress();
				}
				progressed |= round_progress;
				complete = submission.command_complete && submission.constant_complete;
				if (complete || !round_progress) {
					break;
				}
			}
			CensoPm4::Mark(CensoPm4::KFlush); // (w18)
			if (progressed) {
				if (complete) {
					m_renderer.GetGpuResources().EndSubmission();
				}
				// (cola1) Marca de GPU al acabar el cull, antes de su envio.
				if (complete && submission.cola1_gpu >= 0) {
					if (m_renderer.GetCommandScheduler().Active())
						Cola1::GpuEnd(submission.cola1_gpu, static_cast<VkCommandBuffer>(m_renderer.GetCommandScheduler().Current().Handle()),
						              0u); // (su indice en el fotograma se pone abajo, en CullDone)
					else
						Cola1::GpuAbandon(submission.cola1_gpu);
					submission.cola1_gpu = -(submission.cola1_gpu + 2); // (hecho: indice codificado para CullDone)
				}
				// (medir-cull) Fin del cull en la GPU (BOTTOM), antes de su envio.
				if (complete && submission.medir_cull == 1) {
					MedirCullMarca(m_renderer.GetCommandScheduler(), MedirCull::MCullFin);
					submission.medir_cull = 3;
				}
				// (A slice stopped at a wait goes to the GPU at once: what it waits for may need it.)
				// (serie1: the culling's lane-1 buffer at once too: the game reads its bits next.)
				// (prisa1, KYTY_CULL_PRISA_AB: en las ventanas B el cull va a la GPU en cuanto acaba de traducirse.)
				const bool prisa = serie1_cull && complete && Serie1::PrisaAb();
				if (prisa) Serie1::PrisaLabel(Serie1::NowNs());
				// (cull-envio, KYTY_CULL_ENVIO: por defecto) el cull, a la GPU al traducirlo: su tick cerrado -> cull-bits copia
				// sus bits por la cola de transferencia esperando solo a el, no a lo grafico que se traduce despues.
				const bool envio = envio_cull && complete && !serie1_lane;
				if (envio) {
					CullBits::g_envio_culls.fetch_add(1, std::memory_order_relaxed);
					if (m_renderer.GetCommandScheduler().DeferWouldHold()) CullBits::g_envio_extra.fetch_add(1, std::memory_order_relaxed);
				}
				// (par-acb-ya, KYTY_PAR_ACB_YA en una ventana de KYTY_CONVAR_AB) modo 4 armado: lo traducido por el camino
				// normal va a la GPU YA (sus etiquetas ya se escribieron al traducir; E1 va apagado en el modo 4).
				const bool ya = complete && ParRender::Armed() && ParAcbYa::On();
				if (ya) ParAcbYa::g_adelantados.fetch_add(1, std::memory_order_relaxed);
				if (complete && !serie1_lane && !envio && !(prisa && Serie1::g_ultimo == 1) && !ya) cp.BufferFlushDeferrable();
				else cp.BufferFlush();
			} else if (complete) {
				m_renderer.GetGpuResources().EndSubmission();
			}
			break;
		}
		case SubmissionType::Compute: {
			const auto      num_dw = static_cast<uint32_t>(submission.commands.size());
			const auto*     buffer = submission.commands.data();
			static uint32_t compute_batch_log_count = 0;
			if (first_slice && num_dw <= 128 && compute_batch_log_count++ < 32) {
				LOGF("compute direct batch: data=0x%016" PRIx64 ", num_dw=%" PRIu32 "\n",
				     reinterpret_cast<uint64_t>(buffer), num_dw);
				for (uint32_t i = 0; i < std::min<uint32_t>(num_dw, 16); i++) {
					LOGF("\t compute[%02" PRIu32 "] = 0x%08" PRIx32 "\n", i, buffer[i]);
				}
			}
			if (first_slice) {
				GraphicsDbgDumpDcb("cc", num_dw, buffer);
			}
			// (envio2, KYTY_ENVIO2) Handed to the ACB thread at its first slice (when it has none): the GPU thread goes
			// on with the other queues and commits it, in this queue's order, when it takes it again (blocked meanwhile;
			// the ACB thread's end wakes it). Mode 2: committed at once. What it did not commit goes on the normal way
			// from where the commit left it (the safe fallback).
			// (envio3, KYTY_ENVIO3) Several in flight (one per compute queue head, Speculation::Full), and continuations:
			// a submission at a WAIT_REG_MEM (where a commit stopped, "wait on memory the CPU writes", or a slice resumed
			// there) has the wait run here - its sweep of CPU writes included, CommandProcessor::WaitRegMem - and the
			// rest handed to the ACB thread again. Not satisfied: the slice waits, as the normal way would.
			bool envio2_progress = false;
			bool envio2_stop     = false; // (the slice ends here: handed, blocked or whole)
			// (corte-acb3, KYTY_CORTE_ACB) Empujada al modo 4 de su cola: lo que su trabajador tradujo se entrega aqui, en su
			// turno (el mismo punto en que se traduciria), con la re-validacion del modo 4 (CommitReady). Lo que no valida, o
			// no esta listo y nadie lo traduce, sigue por la traduccion de siempre desde donde se quedo. Solo espera a un
			// trabajador que la este traduciendo en ese momento (una ACB: ~0.05 ms), como el modo 4 de la cola grafica.
			bool m4c_whole = false;
			if (submission.m4c_pushed && !submission.spec_normal) {
				if (auto* m4c = m_m4c[submission.queue_id].get(); m4c != nullptr) {
					const uint64_t c0 = Speculation::NowNs();
					uint64_t       wn = 0, wns = 0;
					const Speculation::Job job {submission.serial, submission.commands};
					const bool     resumed = m4c->Blocked(submission.serial);
					const auto     outcome = resumed ? m4c->Resume(cp, submission.command_execution)
					                                 : m4c->CommitReady(cp, job, 0, submission.command_execution, submission.spec_end);
					m4c->TakeWaits(wn, wns);
					AcbDiag::NoteCommit(submission.queue_id, submission.serial, static_cast<uint32_t>(outcome), resumed, wns); // (acb-diag (d))
					const uint64_t took = Speculation::NowNs() - c0;
					CorteAcb::Add(CorteAcb::g.wait_ns, wns), CorteAcb::Add(CorteAcb::g.waits, wn);
					if (outcome == Speculation::Outcome::None) {
						CorteAcb::Add(CorteAcb::g.miss_c_ns, took - wns), CorteAcb::Add(CorteAcb::g.miss_c);
					} else {
						CorteAcb::Add(CorteAcb::g.commit_ns, took - wns), CorteAcb::Add(CorteAcb::g.commits);
						if (outcome != Speculation::Outcome::Whole && outcome != Speculation::Outcome::Blocked)
							CorteAcb::Add(CorteAcb::g.partly);
					}
					if (outcome != Speculation::Outcome::Blocked) submission.spec_normal = true;
					submission.spec_end.reset(); // (un solo trozo: la ACB entera)
					if (outcome == Speculation::Outcome::Blocked) {
						cp.BufferFlush(); // (lo entregado antes de la espera va; la ACB espera como en una espera suya)
						complete = false;
						break;
					}
					envio2_progress = outcome != Speculation::Outcome::None;
					m4c_whole       = outcome == Speculation::Outcome::Whole;
				} else {
					submission.spec_normal = true;
				}
			}
			if (m_acb_spec) {
				const uint64_t spec_serial = uint64_t {submission.queue_id} << 48u | submission.serial;
				const bool     envio3      = Envio3::Mode() != 0;
				const auto     hand        = [&](bool continuation) {
					// (nat1) Interruptor en vivo para ventanas de KYTY_CONVAR_AB: si alguna ventana nombra
					// KYTY_TRADUCCION_MT_AB, en las ventanas con 0 no se entrega nada a Acb2 (traduccion de siempre).
					if (!Envio2::AbAllows()) {
						Envio2::Add(Envio2::g_totals.ab_off);
						return false;
					}
					if (!m_acb_spec->Hand(spec_serial, cp, submission.commands, submission.command_execution)) return false;
					submission.envio2_handed = true;
					submission.envio3_cont   = continuation;
					if (continuation) Envio2::Add(Envio3::g_totals.continuations);
					return true;
				};
				if (first_slice) {
					Envio2::Add(Envio2::g_totals.submissions);
					if (hand(false)) {
						Envio2::Add(Envio2::g_totals.handed);
					} else if (Envio2::AbAllows()) {
						// (corte-acb2) Solo es "ocupado" si la ventana lo permitia: una ventana A (interruptor a 0) ya
						// cuenta en ab_off ([nat1] "no entregados por la ventana"); antes sumaba tambien aqui y el log
						// 20261214-033251-232 parecia "Acb2 siempre ocupado" en las ventanas 0-2, que lo tienen apagado.
						Envio2::Add(Envio2::g_totals.fallback[Envio2::Busy]);
					}
				} else if (!submission.envio2_handed && !m_acb_spec->BlockedHanded(spec_serial)) {
					// (A slice resumed the normal way: at a wait, envio3 tries a continuation below.)
					if (!envio3 || !CommandProcessor::AtWait(submission.command_execution))
						Envio2::Add(Envio2::g_totals.fallback[Envio2::NotFirst]);
				}
				for (bool first_round = true;; first_round = false) {
					auto outcome   = Speculation::Outcome::None;
					bool committed = false;
					if (submission.envio2_handed) {
						if (Envio2::Mode() == 1 && first_slice && first_round) {
							// (Mode 1: handed in this slice; committed when the GPU thread takes it again.)
							envio2_stop = true;
							complete                     = false;
							break;
						}
						// (orden-acb) Not translated yet: the graphics queue goes on (nothing it publishes passes this
						// commit: OrdenAcbBarrera); waited for only when the graphics queue reaches such a packet (a
						// barrier) or has nothing it can run.
						if (Envio3::Mode() == 1 && Envio2::Mode() == 1 && !m_orden_barrera && !m_acb_spec->Ready(spec_serial)) {
							bool graphics_runs = false;
							{
								Common::LockGuard lock(m_queue_mutex);
								graphics_runs = !m_queues[0].empty() && !m_queues[0].front().blocked &&
								                CanProcessSubmission(m_queues[0].front());
							}
							if (graphics_runs) {
								Envio2::Add(Envio2::g_totals.saltos);
								envio2_stop = true;
								complete    = false;
								break;
							}
						}
						submission.envio2_handed = false;
						uint64_t waited          = 0;
						const uint64_t ca_t0     = CorteAcb::Wanted() ? Speculation::NowNs() : 0; // (corte-acb)
						outcome   = m_acb_spec->CommitHanded(spec_serial, cp, submission.command_execution, waited);
						committed = true;
						if (ca_t0 != 0) {
							CorteAcb::Add(CorteAcb::g.commit_ns, Speculation::NowNs() - ca_t0 - waited);
							CorteAcb::Add(CorteAcb::g.commits);
							if (waited != 0) CorteAcb::Add(CorteAcb::g.wait_ns, waited), CorteAcb::Add(CorteAcb::g.waits);
						}
						if (waited != 0) {
							Envio2::Add(Envio2::g_totals.forced);
							Envio2::Add(Envio2::g_totals.forced_ns, waited);
							if (m_orden_barrera) Envio2::Add(Envio2::g_totals.forzado_barrera);
						}
						if (m_orden_barrera && !m_acb_spec->Uncommitted()) m_orden_barrera = false; // (orden-acb)
						// (The order check: a queue's submissions committed in their order; its continuations after it.)
						if (submission.serial < m_envio2_last[submission.queue_id] ||
						    (submission.serial == m_envio2_last[submission.queue_id] && !submission.envio3_cont))
							Envio2::Add(Envio2::g_totals.order_errors);
						m_envio2_last[submission.queue_id] = submission.serial;
					} else if (m_acb_spec->BlockedHanded(spec_serial)) {
						const uint64_t ca_t0 = CorteAcb::Wanted() ? Speculation::NowNs() : 0; // (corte-acb)
						outcome   = m_acb_spec->ResumeHanded(spec_serial, cp, submission.command_execution);
						committed = true;
						if (ca_t0 != 0) CorteAcb::Add(CorteAcb::g.commit_ns, Speculation::NowNs() - ca_t0), CorteAcb::Add(CorteAcb::g.commits);
						if (m_orden_barrera && !m_acb_spec->Uncommitted()) m_orden_barrera = false; // (orden-acb)
					}
					if (committed) {
						AcbDiag::NoteCommit(submission.queue_id, submission.serial, static_cast<uint32_t>(outcome), false, 0); // (acb-diag (d), Acb2)
						switch (outcome) {
							case Speculation::Outcome::Whole: Envio2::Add(Envio2::g_totals.whole); break;
							case Speculation::Outcome::Blocked: Envio2::Add(Envio2::g_totals.fallback[Envio2::Blocked]); break;
							case Speculation::Outcome::None: Envio2::Add(Envio2::g_totals.fallback[Envio2::None]); break;
							default: Envio2::Add(Envio2::g_totals.fallback[Envio2::Partly]); break;
						}
					}
					if (outcome == Speculation::Outcome::Blocked) {
						// (What it committed before the wait goes to the GPU; the submission waits as at a wait of its own.)
						cp.BufferFlush();
						envio2_stop = true;
						complete    = false;
						break;
					}
					if (outcome == Speculation::Outcome::Whole) {
						envio2_stop = true;
						complete    = true;
						m_renderer.GetGpuResources().EndSubmission();
						cp.BufferFlushDeferrable();
						break;
					}
					envio2_progress |= outcome == Speculation::Outcome::Partly;
					// (envio3) A continuation: at a wait, after a commit that stopped there or a slice resumed there.
					if (!envio3 || !CommandProcessor::AtWait(submission.command_execution) ||
					    (!committed && first_slice))
						break;
					if (m_acb_spec->Full()) {
						Envio2::Add(Envio3::g_totals.cont_full);
						if (!committed) Envio2::Add(Envio2::g_totals.fallback[Envio2::NotFirst]);
						break;
					}
					uint32_t     dwords = 0;
					const auto*  packet = CommandProcessor::SuspendedPacket(submission.command_execution, dwords);
					Pm4Execution wait;
					if (cp.Process(wait, {packet, dwords}) != Pm4ProcessResult::Complete) {
						// (Not satisfied yet: the slice waits there, as the normal way's would; what was committed goes.)
						Envio2::Add(Envio3::g_totals.cont_unsatisfied);
						if (envio2_progress) cp.BufferFlush();
						envio2_stop = true;
						complete    = false;
						break;
					}
					CommandProcessor::SkipSuspendedPacket(submission.command_execution);
					envio2_progress = true;
					if (!hand(true)) break; // (the rest the normal way, after the wait)
					if (Envio2::Mode() == 1) {
						// (What was committed goes to the GPU now; the rest when the GPU thread takes it again.)
						cp.BufferFlush();
						envio2_stop = true;
						complete    = false;
						break;
					}
				}
			}
			if (envio2_stop) break;
			const uint64_t ca_n0 = CorteAcb::Wanted() ? Speculation::NowNs() : 0; // (corte-acb: la traduccion normal de la ACB)
			complete = m4c_whole || cp.Process(submission.command_execution, submission.commands) ==
			                            Pm4ProcessResult::Complete;
			if (ca_n0 != 0 && !m4c_whole)
				CorteAcb::Add(CorteAcb::g.normal_ns, Speculation::NowNs() - ca_n0), CorteAcb::Add(CorteAcb::g.normals);
			CensoPm4::Mark(CensoPm4::KFlush); // (w18)
			if (submission.command_execution.MadeProgress() || envio2_progress) {
				if (complete) {
					m_renderer.GetGpuResources().EndSubmission();
				}
				// (prisa1, KYTY_CULL_PRISA_AB: en las ventanas B el cull va a la GPU en cuanto acaba de traducirse.)
				const bool prisa = serie1_cull && complete && Serie1::PrisaAb();
				if (prisa) Serie1::PrisaLabel(Serie1::NowNs());
				const bool envio = envio_cull && complete; // (cull-envio)
				if (envio) {
					CullBits::g_envio_culls.fetch_add(1, std::memory_order_relaxed);
					if (m_renderer.GetCommandScheduler().DeferWouldHold()) CullBits::g_envio_extra.fetch_add(1, std::memory_order_relaxed);
				}
				// (par-acb-ya) modo 4 armado: el ACB (la cadena del cull q49) a la GPU YA, en su propio envio.
				const bool ya = complete && ParRender::Armed() && ParAcbYa::On();
				if (ya) ParAcbYa::g_adelantados.fetch_add(1, std::memory_order_relaxed);
				if (complete && !envio && !(prisa && Serie1::g_ultimo == 1) && !ya) cp.BufferFlushDeferrable();
				else cp.BufferFlush();
			} else if (complete) {
				m_renderer.GetGpuResources().EndSubmission();
			}
			break;
		}
		case SubmissionType::FlipPreparation:
			m_renderer.GetGpuResources().EndSubmission();
			CullFlush::OnFrame(); // (cull-flush: KYTY_CULL_FLUSH_MAX per frame)
			if (AntiLag::OwnLowLatencyOn()) { // KYTY_LOWLAT: this frame's last host GPU tick (local/anti-lag.h)
				auto& master = m_renderer.GetCommandScheduler().GetMasterSemaphore();
				AntiLag::OnFrameSubmitted(static_cast<VkDevice>(m_renderer.GetGraphics().device),
				                          static_cast<VkSemaphore>(master.Handle(0)),
				                          master.LanesOn() ? master.LastTick(0) : master.CurrentTick() - 1);
			}
			m_renderer.GetGpuResources().AdvanceFrame();
			m_renderer.GetPipelineCache().PromoteFinished();
			cp.PrepareCpuFlip(submission.flip_request_id);
			break;
		case SubmissionType::FrameBoundary: EXIT("frame boundary already handled\n");
	}
	// (cola1) El trozo, y si el cull acabo: que tenia delante (CPU) y su entrada de GPU con su indice del fotograma.
	if (Cola1::On()) {
		const uint8_t cat = submission.queue_id != 0                         ? Cola1::CAcb
		                    : !cola1_q0                                      ? Cola1::COtro
		                    : submission.cola1_kind == Serie1::Cull          ? Cola1::CCullOtro
		                                                                     : Cola1::CDcb;
		Cola1::SliceEnd(cat, static_cast<uint8_t>(std::min<uint32_t>(submission.queue_id, 255u)), submission.serial,
		                submission.frame_epoch, cola1_cull, complete);
		if (cola1_cull && complete) {
			const uint32_t idx = Cola1::CullDone(submission.serial, submission.frame_epoch, submission.enqueue_ns,
			                                     submission.cola1_waits);
			if (submission.cola1_gpu <= -2) Cola1::SetBucket(-submission.cola1_gpu - 2, idx);
			else if (submission.cola1_gpu >= 0) Cola1::GpuAbandon(submission.cola1_gpu); // (otra ruta: sin marca de fin)
			submission.cola1_gpu = -1;
		}
		Cola1::MaybeReport();
	}
	// (serie1) A culling's label is written (translated): the game's wait for it ends; the GPU thread's gap begins.
	if (serie1_cull && complete) Serie1::NoteLabel(submission.enqueue_ns);
	// (parpadeo8, w21) El tick que contendra este cull (el buffer abierto se cierra con CurrentTick() o uno mayor): el hilo
	// del juego sabe en 0xa1f290 si la GPU ya lo corrio (local/parpadeo8.h). Una lectura atomica y dos escrituras.
	if (serie1_cull && complete) {
		auto& master = m_renderer.GetCommandScheduler().GetMasterSemaphore();
		Parpadeo8::NoteCullLabel(
		    &master, [](const void* m, uint64_t tick) { return static_cast<const MasterSemaphore*>(m)->IsFree(tick); },
		    master.CurrentTick());
	}
	// (cull-anterior) El mismo tick para la captura sin espera de los bits de N-1 (tambien sin serie1: cull-envio clasifica).
	if ((serie1_cull || envio_cull) && complete && CullAnterior::On()) {
		auto& master = m_renderer.GetCommandScheduler().GetMasterSemaphore();
		CullAnterior::NoteCullLabel(
		    &master, [](const void* m, uint64_t tick) { return static_cast<const MasterSemaphore*>(m)->IsFree(tick); },
		    master.CurrentTick());
	}
	Serie1::g_open_cull = false;
	// (KYTY_SPECULATE=4: the state after the graphics queue's submission, for a chain that could not follow it.)
	if (complete && submission.queue_id == 0 && m_ahead.load(std::memory_order_relaxed) != nullptr) {
		const auto done_t0 = Speculation::NowNs();
		m_speculation->Done(submission.serial, cp);
		m_speculation->NoteOutside(Speculation::OutDone, Speculation::NowNs() - done_t0);
		if (submission.par_light) m_speculation->ReportIfDue(); // (par-ligero)
	}
	if (complete && submission.queue_id == 0) Tej::GpuDone(submission.serial, cp); // (tej)
	// (corte-acb3) El estado tras la ACB, para la pasada de estado de su cola cuando no pudo seguirla (o va detras).
	if (complete && submission.queue_id != 0 && submission.type == SubmissionType::Compute)
		if (auto* m4c = M4cEnsure(submission.queue_id); m4c != nullptr) m4c->Done(submission.serial, cp);

	par2_dcb.Done(complete); // (par2)
	if (prep_dcb && complete && PrepMt::g_worker != nullptr) PrepMt::g_worker->End(); // (prep-mt: suelta la DCB)
	return complete;
}

Pm4ProcessResult CommandProcessor::Process(Pm4Execution&             execution,
                                           std::span<const uint32_t> commands) {
	KYTY_PROFILER_BLOCK("CommandProcessor::Process");
	RenderFases::Scope rf_pm4_(RenderFases::Pm4Parse); // (render-fases: incluye los manejadores, se restan al imprimir)
	EXIT_IF(g_current_execution != nullptr);
	EXIT_IF(commands.size() > UINT32_MAX);
	if (execution.m_buffer_stack.empty() && !commands.empty()) {
		execution.m_buffer_stack.push_back({commands});
	}
	execution.m_suspended     = false;
	execution.m_made_progress = false;

	struct ExecutionScope {
		ExecutionScope(CommandProcessor& processor, Pm4Execution& execution)
		    : previous_processor(g_current_processor), previous_execution(g_current_execution) {
			g_current_processor = &processor;
			g_current_execution = &execution;
		}
		~ExecutionScope() {
			g_current_processor = previous_processor;
			g_current_execution = previous_execution;
		}

		CommandProcessor* previous_processor;
		Pm4Execution*     previous_execution;
	} execution_scope(*this, execution);

	struct QueueScope {
		explicit QueueScope(uint64_t queue): previous(LiveCensus::g_queue) { LiveCensus::g_queue = queue; }
		~QueueScope() { LiveCensus::g_queue = previous; }
		uint64_t previous;
	} queue_scope(IsAsyncComputeQueue() ? LiveCensus::QueueAsync : 0);
	LiveCensus::Scope census(LiveCensus::QueueRun, static_cast<uint64_t>(m_interrupt_event_id));
	const Repite::ProcessScope repite_scope(m_state_only); // (repite-medida, KYTY_REPITE_MEDIDA=1; apagado: un static)
	ProcessPm4(execution, 0);
	CensoPm4::Mark(CensoPm4::KSlice); // (w18)
	return execution.m_buffer_stack.empty() ? Pm4ProcessResult::Complete
	                                        : Pm4ProcessResult::Blocked;
}

void CommandProcessor::ProcessIndirectBuffer(std::span<const uint32_t> commands) {
	EXIT_IF(g_current_execution == nullptr);
	if (commands.empty()) {
		return;
	}
	auto&      execution  = *g_current_execution;
	const auto stop_depth = execution.m_buffer_stack.size();
	execution.m_buffer_stack.push_back({commands});
	ProcessPm4(execution, stop_depth);
}

bool CommandProcessor::OrdenAcbBarrera() {
	if (Envio3::Mode() != 1 || Envio2::Mode() != 1) return false;
	if (!g_gpu_thread || g_gpu_state == nullptr || g_current_execution == nullptr || m_state_only) return false;
	// (Not in a translation elsewhere, nor in the commit of a handed one: its holes' labels are its own, in its order.)
	if (Envio2::t_commit_acb || Envio2::t_acb2) return false;
	auto* acb = g_gpu_state->m_acb_spec.get();
	if (Spec::Current() != nullptr) {
		// (nat1) Un efecto visible para la CPU aplicado por otra traduccion (modo 4) con un ACB entregado sin confirmar:
		// orden distinto del de un solo hilo. Debe ser 0 (modo 4 apagado con KYTY_TRADUCCION_MT).
		// (corte-acb: los trabajadores del modo 4 no aplican nada, C4; lo aplica el hueco en el render, OrdenAcbHole.)
		if (acb != nullptr && acb->Uncommitted() && !CorteAcb::Wanted()) Envio2::Add(Envio2::g_totals.order_violations);
		return false;
	}
	if (acb == nullptr || !acb->Uncommitted()) {
		g_gpu_state->m_orden_barrera = false;
		return false;
	}
	g_gpu_state->m_orden_barrera     = true;
	g_gpu_state->m_orden_suspendida = true;
	Envio2::Add(Envio2::g_totals.barreras);
	SuspendPm4();
	return true;
}

bool GuestGpu::OrdenAcbHole(const uint32_t* packet) {
	if (!CorteAcb::Wanted() || Envio3::Mode() != 1 || Envio2::Mode() != 1) return false;
	if (!g_gpu_thread || g_gpu_state == nullptr || Envio2::t_commit_acb || Envio2::t_acb2 || packet == nullptr) return false;
	auto* acb = g_gpu_state->m_acb_spec.get();
	if (acb == nullptr || !acb->Uncommitted()) return false;
	const uint32_t header = packet[0];
	if ((header >> 30u) != 3u) return false;
	bool visible = false;
	switch ((header >> 8u) & 0xffu) {
		case Pm4::IT_EVENT_WRITE_EOP:
		case Pm4::IT_EVENT_WRITE_EOS:
		case Pm4::IT_RELEASE_MEM:
		case Pm4::IT_WRITE_DATA:
		case Pm4::IT_COPY_DATA:
		case Pm4::IT_DMA_DATA: visible = true; break;
		case Pm4::IT_NOP: {
			const auto r = KYTY_PM4_R(header);
			visible      = r == Pm4::R_RELEASE_MEM || r == Pm4::R_WRITE_DATA || r == Pm4::R_DMA_DATA || r == Pm4::R_FLIP;
			break;
		}
		default: break;
	}
	if (!visible) return false;
	g_gpu_state->m_orden_barrera    = true;
	g_gpu_state->m_orden_suspendida = true;
	Envio2::Add(Envio2::g_totals.barreras);
	return true;
}

void CommandProcessor::SuspendPm4() {
	EXIT_IF(g_current_execution == nullptr);
	LiveCounters::Add(LiveCounters::Pm4Suspends);
	g_current_execution->m_suspended = true;
}

// The packets a speculative translation (speculation-state.h) takes: those whose work it records and whose effects
// it notes. At any other it stops, and the command buffer is translated as before.
static bool SpeculationTakes(uint32_t opcode, uint32_t header) {
	switch (opcode) {
		case Pm4::IT_SET_CONTEXT_REG:
		case Pm4::IT_SET_SH_REG:
		case Pm4::IT_SET_UCONFIG_REG:
		case Pm4::IT_SET_UCONFIG_REG_INDEX:
		case Pm4::IT_SET_CONTEXT_REG_INDIRECT:
		case Pm4::IT_SET_SH_REG_INDIRECT:
		case Pm4::IT_SET_UCONFIG_REG_INDIRECT:
		case Pm4::IT_INDEX_TYPE:
		case Pm4::IT_INDEX_BASE:
		case Pm4::IT_INDEX_BUFFER_SIZE:
		case Pm4::IT_NUM_INSTANCES:
		case Pm4::IT_SET_BASE:
		case Pm4::IT_PFP_SYNC_ME:
		case Pm4::IT_CLEAR_STATE:
		case Pm4::IT_EVENT_WRITE:
		case Pm4::IT_EVENT_WRITE_EOP:
		case Pm4::IT_EVENT_WRITE_EOS:
		case Pm4::IT_ACQUIRE_MEM:
		case Pm4::IT_WAIT_REG_MEM:
		case Pm4::IT_WAIT_REG_MEM_64:
		case Pm4::IT_WRITE_DATA:
		case Pm4::IT_DISPATCH_DIRECT:
		case Pm4::IT_DISPATCH_INDIRECT: return true;
		case Pm4::IT_INDIRECT_BUFFER: return KYTY_PM4_LEN(header) == 4u; // (not a branch)
		case Pm4::IT_NOP: {
			const auto r = KYTY_PM4_R(header);
			return r == Pm4::R_ZERO || r == Pm4::R_RELEASE_MEM || r == Pm4::R_ACQUIRE_MEM ||
			       r == Pm4::R_CONTEXT_STATE || r == Pm4::R_DISPATCH_RESET || r == Pm4::R_PUSH_MARKER ||
			       r == Pm4::R_POP_MARKER;
		}
		// Draws only as table draws (TryNativeXprDraws, TryNativeDirectDraw, TryNativeAutoDraw).
		case Pm4::IT_DRAW_INDEX_AUTO: return header == 0xc0012d00u;
		// (huecos1) DRAW_INDIRECT no indexado (AgcDcbDrawIndirect, eboot FUN_00a41ac0 / FUN_00a9af40): por la tabla
		// (TryNativeIndirectDraw, KYTY_INDIRECT_TABLA), como el render; antes "packet 36" (15.0 huecos/fot).
		case Pm4::IT_DRAW_INDIRECT: return header == 0xc0032400u && IndirectTabla::Try();
		case Pm4::IT_DRAW_INDEX_INDIRECT: return header == 0xc0032500u;
		case Pm4::IT_DRAW_INDEX_INDIRECT_MULTI: return header == 0xc0083800u;
		case Pm4::IT_DRAW_INDEX_2: return header == 0xc0042700u;
		case Pm4::IT_DRAW_INDEX_OFFSET_2: return header == 0xc0033500u;
		default: return false;
	}
}

// (sombras26, KYTY_RN_SOMBRAS_CULPABLE=1, solo diagnostico) Cada draw de una cascada de sombras: el rasterizado que la
// lista nativa le dio (registros propios del draw; los demas, la base heredada) frente al que resuelve el emulador ahora
// (HW::Context). Log 20261209-023229-015: en c2 el sesgo de pendiente del emulador es 3,75 veces el nativo (-7,5 / -2).
// Dice que registro difiere, si era propio o heredado, de donde salio (DCB / bloque indirecto) y cuanto vale AHORA esa
// palabra: si ya vale lo del emulador, el juego la escribio despues de que la lista la leyera.
static void RnSombrasRasVerify(const HW::Context& ctx, const uint32_t* packet, uint32_t len) {
	using namespace RenderNativo;
	Rec       r;
	const int got = Lookup(packet, len, r);
	if (got != 1 || r.pass >= MaxPasses || !g_pass_shadow[r.pass]) return;
	uint32_t c = 0xFFu;
	for (const char* p = g_pass_name[r.pass]; *p != '\0'; ++p)
		if (*p >= '0' && *p <= '9') c = static_cast<uint32_t>(*p - '0');
	if (c >= 4) return;
	const auto& mc = ctx.GetModeControl();
	const auto& po = ctx.GetPolyOffset();
	uint32_t    emu[7] {static_cast<uint32_t>(static_cast<uint8_t>(po.neg_num_db_bits)) | (po.db_is_float_fmt ? 1u << 8u : 0u),
	                    std::bit_cast<uint32_t>(po.clamp), std::bit_cast<uint32_t>(po.front_scale), std::bit_cast<uint32_t>(po.front_offset),
	                    std::bit_cast<uint32_t>(po.back_scale), std::bit_cast<uint32_t>(po.back_offset),
	                    (mc.cull_front ? 1u : 0u) | (mc.cull_back ? 2u : 0u) | (mc.face ? 4u : 0u) | (mc.poly_offset_front_enable ? 1u << 11u : 0u) |
	                        (mc.poly_offset_back_enable ? 1u << 12u : 0u)};
	RnSombras::Dyn base {};
	(void)RnSombras::LeerDyn(c, base);
	if (RnSombras::RasDrawOn()) {
		uint32_t cu = 0, fa = 0, be = 0;
		float    bc = 0, bcl = 0, bs = 0;
		(void)RnSombras::LeerDynPrimero(c, cu, fa, be, bc, bcl, bs, &base);
	}
	if (RnSombras::PreDcbOn() && RnSombras::g_pre_base_mask[c].load(std::memory_order_acquire) != 0) { // (sombras27: la de la DCB)
		for (uint32_t i = 0; i < 6; ++i) base.raw_pof[i] = RnSombras::g_pre_base[c][i].load(std::memory_order_relaxed);
		base.raw_modo = RnSombras::g_pre_base[c][6].load(std::memory_order_relaxed);
		base.raw_ok   = 1;
	}
	if (RnSombras::HeredadoOn() && RnSombras::g_her_ok[c].load(std::memory_order_acquire) != 0) { // (sombras28: la del contexto)
		for (uint32_t i = 0; i < 6; ++i) base.raw_pof[i] = RnSombras::g_her[c][i].load(std::memory_order_relaxed);
		base.raw_modo = RnSombras::g_her[c][6].load(std::memory_order_relaxed);
		base.raw_ok   = 1;
	}
	if (base.raw_ok == 0) return; // (aun sin base: arranque)
	constexpr uint32_t kModo = 0x1807u;
	uint32_t nat[7];
	bool     propio[7];
	for (uint32_t i = 0; i < 6; ++i) {
		propio[i] = (r.ras_pof_mask >> i & 1u) != 0;
		nat[i]    = propio[i] ? r.ras_pof[i] : base.raw_pof[i];
	}
	propio[6] = (r.ras_ok & 1u) != 0;
	nat[6]    = propio[6] ? r.ras_modo : base.raw_modo;
	RnSombras::g_ras_vist[c].fetch_add(1, std::memory_order_relaxed);
	bool distinto = false;
	for (uint32_t i = 0; i < 7; ++i) {
		const uint32_t m = i == 0 ? 0x1ffu : i == 6 ? kModo : ~0u;
		if (((nat[i] ^ emu[i]) & m) == 0) continue;
		distinto = true;
		(propio[i] ? RnSombras::g_ras_mal_propio : RnSombras::g_ras_mal_base)[c][i].fetch_add(1, std::memory_order_relaxed);
	}
	const auto pend = [](const uint32_t* x) {
		const bool cf = (x[6] & 1u) != 0, cb = (x[6] & 2u) != 0;
		const bool uf = (x[6] >> 11u & 1u) != 0 && !cf, ub = (x[6] >> 12u & 1u) != 0 && !cb;
		return !uf && !ub ? 0.0f : std::bit_cast<float>(uf ? x[2] : x[4]) / 16.0f;
	};
	const float pn = pend(nat), pe = pend(emu);
	if (pn == pe) return;
	const uint64_t n_mal = RnSombras::g_ras_mal_pend[c].fetch_add(1, std::memory_order_relaxed);
	uint32_t ahora[7] {};
	bool     ahora_emu = false;
	for (uint32_t i = 0; i < 7; ++i)
		if (propio[i] && r.ras_src[i] != nullptr && Lee(reinterpret_cast<uint64_t>(r.ras_src[i]), &ahora[i], 4) && ahora[i] == emu[i] &&
		    ahora[i] != nat[i])
			ahora_emu = true;
	if (ahora_emu) RnSombras::g_ras_ahora_emu[c].fetch_add(1, std::memory_order_relaxed);
	static std::atomic<uint32_t> ejemplos[4] {};
	if (!distinto || n_mal % 20000u != 0u || ejemplos[c].fetch_add(1, std::memory_order_relaxed) >= 12u) return; // (repartidos)
	char t[7][96];
	for (uint32_t i = 0; i < 7; ++i)
		std::snprintf(t[i], sizeof(t[i]), "%s %08x/%08x (%s, ahora %08x)", propio[i] ? "propio" : "base", nat[i], emu[i],
		              r.ras_kind[i] == 1 ? "DCB" : r.ras_kind[i] == 2 ? "indirecto" : "-", ahora[i]);
	std::printf("[rn-sombras-ras] cascada %u paquete %p PGM ES 0x%llx: pendiente nativa %g emulador %g | lista/emulador: fmt %s | clamp %s | "
	            "escala delante %s | offset delante %s | escala detras %s | offset detras %s | modo %s\n",
	            c, static_cast<const void*>(packet), static_cast<unsigned long long>(r.es), static_cast<double>(pn), static_cast<double>(pe),
	            t[0], t[1], t[2], t[3], t[4], t[5], t[6]);
	std::fflush(stdout);
}

// (render-nativo fase 1, KYTY_RENDER_NATIVO; native/rn/render-nativo.h) VERIFICAR: the draw packet `packet` (opcode
// `opcode`, `len` dwords) is about to run with this state; if the game thread's list of its pass has a record for it,
// every field the list set is compared with the emulator's. Nothing is changed.
static void RenderNativoVerify(const HW::Context& ctx, const HW::Shader& sh, uint64_t index_base, uint64_t args_base,
                               uint32_t index_type, const uint32_t* packet, uint32_t len) {
	using namespace RenderNativo;
	static const bool ras_diag = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_CULPABLE"); return v != nullptr && v[0] == '1'; }();
	if (ras_diag) RnSombrasRasVerify(ctx, packet, len); // (sombras26: todos los draws de las cascadas, solo con CULPABLE)
	static thread_local uint32_t muestra = 0; // (1 de cada VerifCada(): el coste de la ventana B)
	if (++muestra < VerifCada()) return;
	muestra = 0;
	Rec        r;
	const int  got = Lookup(packet, len, r);
	if (got == 0) return; // (not a draw of a captured pass)
	if (got == 2) {
		Add(r.pass < MaxPasses ? r.pass : 0, CPerdidos);
		return;
	}
	const uint32_t pass = r.pass;
	// (12-03, log 20261203-193606-127) El puntero de user data del registro ya no esta en su palabra de la DCB: la DCB de
	// este paquete es la de otro fotograma (misma direccion, mismas palabras de draw; el registro es de un fotograma de la
	// ventana B anterior o de K fotogramas despues). Perdido, no DISTINTO (eran los ud_gs/ud_ps de los cambios de ventana).
	{
		const auto viejo = [&](const uint32_t* src, uint32_t set, uint32_t v0) {
			uint32_t w = 0;
			return src != nullptr && (set & 1u) != 0 && Lee(reinterpret_cast<uint64_t>(src), &w, 4) && w != v0;
		};
		if (viejo(r.ud_gs0_src, r.ud_gs_set, r.ud_gs[0]) || viejo(r.ud_ps0_src, r.ud_ps_set, r.ud_ps[0])) {
			Add(pass < MaxPasses ? pass : 0, CPerdidos);
			return;
		}
	}
	bool           diff = false;
	const auto     cmp  = [&](Field f, uint64_t want, uint64_t have, uint32_t slot = 0) {
        if (want == have) return;
        if (!diff || g_diff[pass][f].load(std::memory_order_relaxed) == 0) NoteExample(pass, f, slot, want, have);
        g_diff[pass][f].fetch_add(1, std::memory_order_relaxed);
        diff = true;
	};
	const auto& vs = sh.GetVs();
	const auto& ps = sh.GetPs();
	for (uint32_t f = 0; f < Fields; ++f)
		if ((r.set >> f & 1u) == 0 && f != FPaquete) g_herencia[pass][f].fetch_add(1, std::memory_order_relaxed);
	// (diagnostico 12-03) Un programa distinto: la palabra de la que lo saco la lista, leida AHORA (lo que lee el CP): si ya
	// vale lo del PM4, el juego la cambio despues de capturarla (momento); si sigue valiendo lo de la lista, el CP tomo el
	// programa de otro paquete / estado (orden o atribucion).
	const auto fuente = [&](const uint32_t* src, uint32_t kind, uint64_t lista, uint64_t pm4) {
		const uint32_t k = kind == 1u ? 0u : kind == 2u ? 1u : 2u;
		uint32_t w = 0;
		if (src == nullptr || k == 2u || !Lee(reinterpret_cast<uint64_t>(src), &w, 4)) {
			g_src[2][0].fetch_add(1, std::memory_order_relaxed);
			return;
		}
		const uint64_t ahora = uint64_t {w} << 8u;
		const uint64_t lo40  = 0xFFFFFFFF00ull;
		g_src[k][(ahora & lo40) == (pm4 & lo40) ? 0u : (ahora & lo40) == (lista & lo40) ? 1u : 2u].fetch_add(1, std::memory_order_relaxed);
	};
	// (12-03) Programas: iguales si el CODIGO es el mismo (cada recurso tiene su copia: 0xb8ec80 Shader::Factory).
	const bool es_igual = (r.set >> FEs & 1u) == 0 || SameProgram(r.es, vs.es_regs.data_addr);
	const bool ps_igual = (r.set >> FPs & 1u) == 0 || SameProgram(r.ps, ps.ps_regs.data_addr);
	if (!es_igual) fuente(r.es_src, r.es_kind, r.es, vs.es_regs.data_addr);
	if (!ps_igual) fuente(r.ps_src, r.ps_kind, r.ps, ps.ps_regs.data_addr);
	if (!es_igual) cmp(FEs, r.es, vs.es_regs.data_addr);
	if ((r.set >> FGs & 1u) != 0) cmp(FGs, r.gs, vs.gs_regs.data_addr);
	if (!ps_igual) cmp(FPs, r.ps, ps.ps_regs.data_addr);
	if ((r.set >> FZ & 1u) != 0) cmp(FZ, r.z, ctx.GetDepthRenderTarget().z_write_base_addr);
	if ((r.set >> FRt0 & 1u) != 0) cmp(FRt0, r.rt0, ctx.GetRenderTarget(0).base.addr);
	const uint32_t op = (packet[0] >> 8u) & 0xffu;
	if (op == Pm4::IT_DRAW_INDEX_OFFSET_2 && (r.set >> FIdx & 1u) != 0) cmp(FIdx, r.idx, index_base);
	if ((op == Pm4::IT_DRAW_INDEX_INDIRECT || op == Pm4::IT_DRAW_INDIRECT || op == Pm4::IT_DRAW_INDEX_INDIRECT_MULTI ||
	     op == Pm4::IT_DRAW_INDIRECT_MULTI) &&
	    (r.set >> FArgs & 1u) != 0)
		cmp(FArgs, r.args, args_base);
	for (uint32_t i = 0; i < 32; ++i) {
		if ((r.ud_gs_set >> i & 1u) != 0 && static_cast<int32_t>(i) != vs.start_instance_user_sgpr)
			cmp(FUdGs, r.ud_gs[i], vs.gs_user_sgpr.value[i], i);
		if ((r.ud_ps_set >> i & 1u) != 0) cmp(FUdPs, r.ud_ps[i], ps.ps_user_sgpr.value[i], i);
	}
	// (F2a) The native description's index buffer against the emulator's (base, type 0 = 16 bits / 1 = 32 bits, start, count).
	if (r.desc == DOk && op == Pm4::IT_DRAW_INDEX_OFFSET_2 && len >= 5u) {
		Add(pass, CDescComparados);
		if (r.ibase != index_base || r.index32 != (index_type == 1u ? 1u : 0u) || r.istart != packet[2] || r.icount != packet[3]) {
			Add(pass, CDescMal);
			NoteExample(pass, FIdx, 99, r.ibase + uint64_t {r.istart} * (r.index32 != 0 ? 4u : 2u),
			            index_base + uint64_t {packet[2]} * (index_type == 1u ? 4u : 2u));
		}
	}
	if (RnF3::Verify(ctx, pass, packet)) diff = true; // (F3: color/mezcla/MRT/viewport/depth-stencil, rn-depth-gbuffer-verificar.h)
	Add(pass, CVerificados);
	Add(pass, diff ? CDistintos : CIguales);
	MaybeReport();
}

// The draws of a run after its first packet (TryNativeXprDraws took them with one state): each is compared only when
// nothing but NOPs lies between them (the state is the same); otherwise counted as not comparable.
static void RenderNativoVerifyRun(const HW::Context& ctx, const HW::Shader& sh, uint64_t index_base, uint64_t args_base,
                                  uint32_t index_type, const uint32_t* packet, uint32_t consumed) {
	using namespace RenderNativo;
	uint32_t at    = KYTY_PM4_LEN(packet[0]);
	bool     clean = true;
	while (at < consumed) {
		const uint32_t h = packet[at];
		if (h == 0x80000000u) {
			++at;
			continue;
		}
		if ((h >> 30u) != 3u) break;
		const uint32_t len = KYTY_PM4_LEN(h);
		if (len == 0 || at + len > consumed) break;
		const uint32_t op = (h >> 8u) & 0xffu;
		if (IsDrawOp(op)) {
			if (clean) {
				RenderNativoVerify(ctx, sh, index_base, args_base, index_type, packet + at, len);
			} else {
				Rec r;
				if (Lookup(packet + at, len, r) == 1) Add(r.pass, CTanda);
			}
		} else if (op != Pm4::IT_NOP) {
			clean = false;
		}
		at += len;
	}
}

// The GS user SGPR at an SH register location, -1 for another register.
static int32_t GsUserSgprAt(uint32_t location) {
	const auto id = location - Pm4::SPI_SHADER_USER_DATA_GS_0;
	return id < 32u ? static_cast<int32_t>(id) : -1;
}

// (render1 F0+F1, KYTY_RENDER1=1; local/render1.h) The DRAW_INDEX_INDIRECT packets about to run (5 dwords each,
// `packets` of them from `packet`), paired with the hook's markers; then, every 5 s, the [render1] line. Observes only.
// (F2) Returns how many were paired with a marker of a native pass (p0/p1) and draw depth only; `all`: all of them.
static uint32_t Render1Observe(const HW::Context& ctx, const uint32_t* packet, uint32_t packets, bool& all) {
	const auto& depth = ctx.GetDepthControl();
	bool        color = false;
	const uint32_t mask = ctx.GetRenderTargetMask();
	for (uint32_t slot = 0; slot < 8 && !color; ++slot)
		color = ((mask >> (slot * 4u)) & 0xfu) != 0 && ctx.GetRenderTarget(slot).base.addr != 0;
	const bool depth_only = depth.z_enable && depth.z_write_enable && !color;
	uint32_t   native     = 0;
	all                   = true;
	for (uint32_t i = 0; i < packets; ++i) {
		if (packet[i * 5u] != 0xc0032500u) break;
		const int pass = Render1::ObserveDraw(packet + i * 5u, depth_only);
		if (depth_only && pass >= 0 && Render1::NativePass(static_cast<uint32_t>(pass))) ++native;
		else all = false;
	}
	Render1::MaybeReport(LiveControl::g_flips.load(std::memory_order_relaxed));
	return native;
}

// The rest of a run drawn with the first packet: observed after it (F2: a draw of it not of p0/p1 spoils the batch's
// comparison; the batch has the whole run).
static void Render1ObserveRest(const HW::Context& ctx, RenderExecutor& executor, const uint32_t* packet, uint32_t packets,
                               bool in_spec) {
	// (F3) Paired already, before the run was drawn (TryNativeXprDraws).
	if (Render1::Mode() == 3 && !in_spec && Render1::t_current.rest_observed) return;
	bool       all    = false;
	const auto native = Render1Observe(ctx, packet, packets, all);
	if (Render1::Mode() < 2 || in_spec || !Render1::t_current.native) return;
	if (Render1::Mode() == 3) {
		Render1::t_step_draws += native;
		return;
	}
	Render1::t_step_draws += native;
	if (!all) executor.Render1Taint(Render1::RRunMixed);
}

// (render1 F3) The other draws of a run, by their packets (a run over gancho2's gaps is not 5 dwords a draw), paired
// before the run is drawn: how many are p0/p1 depth draws; `all`: every one.
static uint32_t Render1ObservePackets(const HW::Context& ctx, const uint32_t* const* packets, uint32_t count, bool& all) {
	const auto& depth = ctx.GetDepthControl();
	bool        color = false;
	const uint32_t mask = ctx.GetRenderTargetMask();
	for (uint32_t slot = 0; slot < 8 && !color; ++slot)
		color = ((mask >> (slot * 4u)) & 0xfu) != 0 && ctx.GetRenderTarget(slot).base.addr != 0;
	const bool depth_only = depth.z_enable && depth.z_write_enable && !color;
	uint32_t   native     = 0;
	all                   = true;
	for (uint32_t i = 0; i < count; ++i) {
		const int pass = Render1::ObserveDraw(packets[i], depth_only);
		if (depth_only && pass >= 0 && Render1::NativePass(static_cast<uint32_t>(pass))) ++native;
		else all = false;
	}
	return native;
}

// (render1 F2, KYTY_RENDER1=2) One step of the walk that processes a p0/p1 draw packet (and the run it may start): its
// time, less the native batch's own work, is the normal path's for its draws; a draw the native batch did not take
// spoils the batch's comparison. Ends the step's state (Render1::t_current).
struct Render1Step {
	RenderExecutor* executor = nullptr;
	uint64_t        start    = 0;
	void Start(RenderExecutor& ex) {
		executor                  = &ex;
		Render1::t_native_cycles = 0;
		start                     = __rdtsc();
	}
	~Render1Step() {
		if (executor == nullptr) return;
		const uint64_t cycles = __rdtsc() - start;
		const uint64_t native = Render1::t_native_cycles;
		auto&          c      = Render1::t_current;
		if (Render1::Mode() == 3) {
			// (F3) The step's whole time, drawn natively or the normal way (by window).
			if (c.native) Render1::F3EndStep(cycles, Render1::t_step_draws);
		} else if (c.native) {
			Render1::g_f2.normal_cycles.fetch_add(cycles > native ? cycles - native : 0, std::memory_order_relaxed);
			Render1::g_f2.normal_draws.fetch_add(Render1::t_step_draws, std::memory_order_relaxed);
			if (!c.captured) {
				if (!c.noted) Render1::Note(Render1::RViaNormal, std::max<uint32_t>(1, Render1::t_step_draws));
				executor->Render1Taint(Render1::RViaNormal);
			}
		}
		Render1::t_current       = {};
		Render1::t_native_cycles = 0;
		Render1::t_step_draws    = 0;
	}
};

static bool BlendedDraw(const HW::Context& ctx); // (modo4-mezcla)

#if KYTY_WEAVE_HOOKS // (KYTY_WEAVE)
// (Copiado/adaptado de DevList1454/KytyPS5 weave-base, GPL-2)
// Sin el KYTY_WRITE_GUARD del fork (WriteGuard::GuardedBacking): ninguna tabla se lee por una vista de respaldo.
// (int-traslado-worker) Como el WriteGuard::GuardedBacking del fork: los bytes del juego por la vista del backing, legibles // [MT-WEAVE]
// sea cual sea la proteccion de la pagina (este emulador las deja sin acceso: raiz, ventanas). Antes nullptr: la copia // [MT-WEAVE]
// protegida fallaba sobre esas paginas y el worker estropeaba la parcela (WeaveSpoil): todo a hueco. // [MT-WEAVE]
[[nodiscard]] static inline const void* WeaveGuardedBacking(uint64_t address, uint64_t size) { // [MT-WEAVE]
	return Libs::LibKernel::Memory::TryGetBackingPointer(address, size); // [MT-WEAVE]
} // [MT-WEAVE]
#include "weave-reader.inc"
#include "weave-order.inc"
#include "weave-copies.inc"
#endif

void CommandProcessor::ProcessPm4(Pm4Execution& execution, size_t stop_depth) {
#if KYTY_WEAVE_HOOKS
	// (KYTY_WEAVE=1, DevList1454/KytyPS5 weave-base, GPL-2: queue 0's processor while the weave runs on it, the same loop
	// with its hooks at the draw packets. KYTY_WEAVE=0: always <false>, the loop as it was.)
	if (g_weave_order.turns == this) [[unlikely]]
		return ProcessPm4Loop<true>(execution, stop_depth);
#endif
	ProcessPm4Loop<false>(execution, stop_depth);
}

// (weave) The scout's numbering of queue 0's draw packets (scout.h): the draw packets after the first of `dw` dwords one
// path took at once (the first was noted at the top of the loop). Only while the scout runs (KYTY_WEAVE=1).
static void ScoutSkipSpan(const uint32_t* first, uint32_t dw) {
	uint32_t n = 0;
	for (uint32_t at = 0; at < dw;) {
		const uint32_t h = first[at];
		if (h == 0x80000000u || (h >> 30u) != 3u) {
			++at;
			continue;
		}
		const uint32_t len = KYTY_PM4_LEN(h);
		if (len == 0) break;
		if (at != 0 && Scout::IsDraw((h >> 8u) & 0xffu)) ++n;
		at += len;
	}
	if (n != 0) Scout::SkipDraws(n);
}

template <bool kWeave>
void CommandProcessor::ProcessPm4Loop(Pm4Execution& execution, size_t stop_depth) {
	auto* const spec = Spec::Current();
	// (weave) The scout counts queue 0's draw packets (KYTY_WEAVE=1 only: Running() false otherwise).
	const bool scout_counts = Scout::Running() && !IsAsyncComputeQueue() && spec == nullptr && !m_state_only;
	// A speculation's refused packet suspends the execution there (speculation.cpp goes on past it, or stops).
	const auto refuse = [&](const char* why) {
		Spec::Refuse(why);
		execution.m_suspended = true;
	};
	const bool repite_on = Repite::On(); // (repite-medida, KYTY_REPITE_MEDIDA=1)
	LiveCensus::Pm4Clock pm4_clock; // (render3, KYTY_RENDER_STATS: the walk's time by packet class; nothing otherwise)
	SombrasCascadas::WalkScope sombras_cascadas_scope; // (sombras-lejanas: pauses the cascade's span on the way out)
	const uint32_t       lane_mode = Render5::Mode(Render5::RegLane); // (render5, KYTY_REG_LANE)
	// (regs-rapido, KYTY_REGS_RAPIDO) The indirect register blocks join the lane (mode 1 only, and only while no mode that
	// acts on them between packets is on: par1 unlocked runs, render1=2 batches, port1, path tracing, shadows=2).
	const bool regs_lane = lane_mode == 1 && RegsRapido::Active() && !ParQueues::On() && Render1::Mode() != 2 &&
	                       Port1::Mode() == 0 && !PathTrace::Requested() && DsNativoSombras::Mode() != 2 &&
	                       !NativeRender::WalkOn();
	const int sh_rapido = ShRapido::Mode(); // (sh-rapido, KYTY_SH_RAPIDO; local/sh-rapido.h)
	const auto lane_packet = [&](const uint32_t* commands, uint32_t at, uint32_t total) {
		return RegLanePacket(commands, at, total) || (regs_lane && RegsIndirectPacket(commands, at, total));
	};
	// (otros1, KYTY_OTROS1: with KYTY_RENDER_STATS, the walk's time by packet kind, otros1.h)
	const bool otros1_on = Otros1::Mode() != 0 && LiveCensus::RenderStatsOn();
	// (otros2, KYTY_OTROS2: A, otros2.h) The preamble waits past steps that cannot need it; `pre_skips` steps since it
	// last ran. On any way out of the walk with steps pending, it runs once (the guest commands and write-backs then).
	const uint32_t otros2_mode = Otros2::Active() && spec == nullptr && g_gpu_state != nullptr ? Otros2::Mode() : 0u;
	uint32_t       pre_skips   = 0;
	auto* const    preamble_cache = g_gpu_state != nullptr ? &g_gpu_state->m_renderer.GetBufferCache() : nullptr;
	// (recorrido-rapido, KYTY_RECORRIDO_RAPIDO, local/recorrido-rapido.h) `fast`: this list with A and B; `rare`: some
	// mode the walk checks at every packet is on (all static since start-up); without `fast` always true (as before).
	const bool fast = RecorridoRapido::Active();
	const bool rare = !fast || Render1::Mode() != 0 || Port1::Mode() != 0 || PathTrace::Requested() ||
	                  NativeRender::WalkOn() || F5p1Techo::On() || DsNativoSombras::Mode() != 0 ||
	                  RenderNativo::Active() || // (render-nativo: VERIFICAR at each draw)
	                  RnEnvio::Modo() != 0;     // (rn-envio: tramos de DCB sustituidos por su lista nativa)
	const bool rr_count = RecorridoRapido::Mode() != 0 && Techo::On();
	if (rr_count && fast && !rare) RecorridoRapido::Note(RecorridoRapido::g_taken);
	// (reentrante) Contadores de regs-rapido por hilo: el bloque TLS se busca una vez por lista, no por paquete.
	auto& regs_cells = Reent::Local<RegsRapido::Tag, RegsRapido::NCells>();
	const auto     preamble    = [&] {
        // (w20) Between packets nothing is usually queued: two inline checks instead of two calls (each with its own
        // checks: GPU thread, par queues, juego3, native memory, the semaphore's tick) on every packet. ACB #4 a0ed3e
        // ~10700 packets/f, "preambulo+vuelta" 1026 us/f (measured with [censo-pm4], its marks included).
        if (Juego3::Mode() == 0 && !g_gpu_state->HasPendingCommands() && (preamble_cache == nullptr || !preamble_cache->FeedbackPending())) return;
        // (recorrido-rapido A) Queued but its tick not complete, no guest command: both calls below would do nothing.
        if (rr_count || fast) {
	        const bool idle = Juego3::Mode() == 0 && !g_gpu_state->HasPendingCommands() &&
	                          (preamble_cache == nullptr || !preamble_cache->FeedbackReady());
	        if (rr_count)
		        RecorridoRapido::Note(RecorridoRapido::g_why[idle ? RecorridoRapido::WSaved
		                                                         : Juego3::Mode() != 0 || g_gpu_state->HasPendingCommands()
		                                                               ? RecorridoRapido::WCommands
		                                                               : RecorridoRapido::WReady]);
	        if (fast && idle) return;
        }
        const uint64_t pre0 = otros1_on ? __rdtsc() : 0; // (otros1: the preamble's own time)
        g_gpu_state->ProcessCommands();
        // (KYTY_EAGER_FEEDBACK: completed copy-feedback snapshots written back between packets.)
        g_gpu_state->m_renderer.GetBufferCache().WriteBackCompletedFeedback(true);
        if (otros1_on) {
            Otros1::g_pre_cycles += __rdtsc() - pre0;
            ++Otros1::g_pre_calls;
        }
	};
	struct PreambleAtExit {
		const uint32_t&             skips;
		const decltype(preamble)&   run;
		~PreambleAtExit() {
			if (skips != 0) {
				++Otros2::g_pre_flush;
				run();
			}
		}
	} preamble_at_exit {pre_skips, preamble};
	while (execution.m_buffer_stack.size() > stop_depth) {
		if (CensoSombrasXpr::On()) CensoSombrasXpr::Paso(); // (12-12 censo-xpr: cierra el coste del XPR anterior)
		CensoPm4::Mark(CensoPm4::KPre); // (w18)
		pm4_clock.Next();
		G1::WalkStep(); // (g1 NP1, KYTY_G1_PROBE: a draw packet's walk by stretch; one relaxed load when off)
		if (spec != nullptr && spec->refused != nullptr) return refuse(spec->refused);
		// (otros-rapido, KYTY_OTROS_RAPIDO) Nothing for the preamble to do: it would return at once, so nothing waits
		// and the look-ahead below is not needed (pre_skips back to 0, as after preamble()).
		const bool otros_idle = OtrosRapido::Mode() != 0 && g_gpu_state != nullptr && spec == nullptr && Juego3::Mode() == 0 && !g_gpu_state->HasPendingCommands() &&
		                        (preamble_cache == nullptr || !preamble_cache->FeedbackPending());
		if (OtrosRapido::Mode() != 0 && g_gpu_state != nullptr && spec == nullptr) OtrosRapido::Note(otros_idle); // (KYTY_TECHO only)
		if (otros_idle && OtrosRapido::Active()) {
			pre_skips = 0;
		} else if (g_gpu_state != nullptr && spec == nullptr) { // (a speculation's thread runs no guest commands)
			bool can_wait = false;
			if (otros2_mode != 0 && pre_skips < Otros2::MaxSkips) {
				const auto& next = execution.m_buffer_stack.back();
				if (next.deferred_advance_dw != 0 || next.offset_dw >= next.commands.size()) {
					can_wait = true; // (no packet runs in this step)
				} else {
					const uint32_t header = next.commands[next.offset_dw];
					can_wait              = Otros2::PreambleCanWait(header, RegLaneOpcode((header >> 8u) & 0xffu)) &&
					           (header == 0x80000000u || KYTY_PM4_LEN(header) <= next.commands.size() - next.offset_dw);
				}
			}
			if (can_wait && otros2_mode == 2) {
				// (2) Run anyway; count the steps where it found work that 1 would have postponed.
				using C             = LiveCounters::Id;
				const auto before   = LiveCounters::Value(C::GuestCommands) + LiveCounters::Value(C::EagerWritten) +
				                    LiveCounters::Value(C::EagerStale) + LiveCounters::Value(C::EagerClean) +
				                    LiveCounters::Value(C::EagerRefused);
				preamble();
				const auto after = LiveCounters::Value(C::GuestCommands) + LiveCounters::Value(C::EagerWritten) +
				                   LiveCounters::Value(C::EagerStale) + LiveCounters::Value(C::EagerClean) +
				                   LiveCounters::Value(C::EagerRefused);
				if (after != before) ++Otros2::g_pre_would_postpone;
				++Otros2::g_pre_skipped;
			} else if (can_wait && !(TechoFaltas::TurnoMode() != 0 && TechoFaltas::g_turno_now.load(std::memory_order_relaxed) &&
			                           g_gpu_state->HasPendingCommands())) {
				// (sync2, KYTY_SYNC_TURNO: with a guest command queued the preamble runs, as without OTROS2.)
				++pre_skips;
				++Otros2::g_pre_skipped;
			} else {
				pre_skips = 0;
				preamble();
			}
		}
		G1::WalkMark(G1::WPreamble); // (g1 NP1)
		CensoPm4::Mark(CensoPm4::KWalk); // (w18)
		const auto buffer_index = execution.m_buffer_stack.size() - 1;
		auto&      cursor       = execution.m_buffer_stack[buffer_index];
		EXIT_IF(cursor.offset_dw > cursor.commands.size());
		if (cursor.deferred_advance_dw != 0) {
			EXIT_IF(cursor.deferred_advance_dw > cursor.commands.size() - cursor.offset_dw);
			cursor.offset_dw += cursor.deferred_advance_dw;
			cursor.deferred_advance_dw = 0;
			execution.m_made_progress  = true;
			continue;
		}
		if (cursor.offset_dw == cursor.commands.size()) {
			execution.m_buffer_stack.pop_back();
			continue;
		}

		const auto* const packet        = cursor.commands.data() + cursor.offset_dw;
		const auto        total_dw      = static_cast<uint32_t>(cursor.commands.size());
		const auto        remaining_dw  = total_dw - cursor.offset_dw;
		const auto        packet_header = packet[0];
		const auto        opcode        = (packet_header >> 8u) & 0xffu;
		EXIT_NOT_IMPLEMENTED(remaining_dw > total_dw);
#if KYTY_WEAVE_HOOKS
		// KYTY_WEAVE: at a top-level draw packet, a parcel opened or passed, a part of a worker's strand spliced here
		// (its packets skipped: true), or the packet the GPU thread's own (weave-order.inc).
		if constexpr (kWeave)
			if (buffer_index == 0 && WeaveDrawPacket(opcode) && WeaveAt(execution)) continue;
#endif
		// KYTY_SCOUT (with the weave): queue 0's draws, numbered as the scout numbers them (skipped ones too).
		if (scout_counts && Scout::IsDraw(opcode)) [[unlikely]]
			Scout::NoteDraw(packet);
		if (m_foto_mt != nullptr && m_foto_mt->leer && this != m_foto_mt->cp.get()) FotoMtAnotaRapida(packet, opcode); // (int-weave2-a) [MT-EJECUTA]
		if (m_foto_mt != nullptr) FotoMtAnota(packet, opcode); // [MT-FOTO]
		if (repite_on) Repite::Packet(packet, remaining_dw); // (repite-medida: huellas del trozo; null fuera de la DCB)
		pm4_clock.Class(Pm4ClassOf(opcode));
		pm4_clock.Key(packet_header); // (otros1)
		CensoPm4::Packet(CensoPm4::KeyOf(packet_header)); // (w18)
		if (CensoPm4::t_site == static_cast<int>(CensoPm4::Dcb0::Site) && Pm4ClassOf(opcode) == LiveCensus::Pm4Draw &&
		    CensoPm4::Dcb0::On()) [[unlikely]] // (censo-dcb0, KYTY_CENSO_DCB0=1)
			CensoDcb0Draw();
		G1::WalkDecoded(Pm4ClassOf(opcode) == LiveCensus::Pm4Draw); // (g1 NP1, KYTY_G1_PROBE: one relaxed load when off)
		// (rn-envio, KYTY_RN_ENVIO HIBRIDO; native/rn/rn-envio.h) Un tramo de este DCB que un pase nativo grabo entero en
		// su hilo (AsociarTramo): su lista se ejecuta aqui, en su sitio, y el tramo se salta. Parada en un WAIT_REG_MEM no
		// cumplido: se suspende como el PM4 y se reanuda en este mismo paquete (m_rn_lista). Sin tramos: una carga relajada.
		// (escena-pura =2) Texturas que el hilo del juego pidio para el G-buffer nativo: se resuelven aqui (una carga relajada si no).
		if (rare && spec == nullptr && !m_state_only && EscenaPuraReg::g_servir.load(std::memory_order_relaxed) != 0 &&
		    GuestGpu::IsGpuThread()) {
			EscenaPuraReg::g_servir.store(0, std::memory_order_relaxed);
			m_renderer.GetRenderExecutor().EscenaPuraServir(CurrentBuffer());
		}
		if (rare && spec == nullptr && !m_state_only &&
		    (m_rn_lista != nullptr || RnEnvio::g_tramos_n.load(std::memory_order_relaxed) != 0) && GuestGpu::IsGpuThread()) {
			uint32_t rn_dw = m_rn_dw;
			auto*    rn    = m_rn_lista != nullptr && m_rn_paquete == packet ? m_rn_lista
			                                                                 : RnEnvio::TomarTramo(packet, remaining_dw, &rn_dw);
			// (F2b, KYTY_RN_SOMBRAS) Una cascada de sombras: el hilo de render prepara / valida su parte antes (false: la
			// lista se descarta y el PM4 se traduce como siempre) y compara / devuelve la imagen despues.
			const bool rn_nueva = rn != nullptr && m_rn_lista != rn;
			if (rn_nueva && RnSombras::g_puntos_n.load(std::memory_order_relaxed) != 0 &&
			    !m_renderer.GetRenderExecutor().RnSombrasAntes(CurrentBuffer(), packet)) {
				RnEnvio::Descartar(rn);
				rn = nullptr;
			}
			// (F3b, KYTY_RN_PREPASO) Lo mismo para la profundidad previa (DepthPrePass).
			if (rn != nullptr && rn_nueva && RnPrepaso::g_puntos_n.load(std::memory_order_relaxed) != 0 &&
			    !m_renderer.GetRenderExecutor().RnPrepasoAntes(CurrentBuffer(), packet)) {
				RnEnvio::Descartar(rn);
				rn = nullptr;
			}
			// (escena-pura =2) Una lista del G-buffer nativo: texturas y destinos al dia antes de ejecutarla; si no, el PM4.
			if (rn != nullptr && rn_nueva && EscenaPuraReg::g_n.load(std::memory_order_relaxed) != 0 &&
			    m_renderer.GetRenderExecutor().EscenaPuraAntes(CurrentBuffer(), packet) == 0) {
				RnEnvio::Descartar(rn);
				rn = nullptr;
			}
			if (rn != nullptr) {
				if (!RnEnvio::Enviar(rn)) {
					m_rn_lista                = rn;
					m_rn_paquete              = packet;
					m_rn_dw                   = rn_dw;
					execution.m_made_progress = true; // (lo ejecutado antes de la espera va a la GPU: BufferFlush)
					SuspendPm4();
					return;
				}
				m_rn_lista = nullptr;
				if (RnSombras::g_puntos_n.load(std::memory_order_relaxed) != 0)
					m_renderer.GetRenderExecutor().RnSombrasDespues(CurrentBuffer(), packet); // (F2b)
				if (RnPrepaso::g_puntos_n.load(std::memory_order_relaxed) != 0)
					m_renderer.GetRenderExecutor().RnPrepasoDespues(CurrentBuffer(), packet); // (F3b)
				// (crash10, 12-08, log 20261208-065119-787: Fatal "m_draw_indirect_args_base_addr == 0" en DrawIndirect con
				// SOMBRAS_NATIVAS + MALLA_NATIVA) El tramo sustituido se saltaba ENTERO: su SET_BASE / INDEX_BASE / INDEX_*
				// / NUM_INSTANCES / SET_*_REG no llegaban al CP y el draw indirecto de detras (lista recortada) los heredaba a 0.
				// Ahora se aplican todos los paquetes de estado del tramo (los del carril de registros: sin memoria ni
				// esperas) y solo se saltan los draws y lo demas (como la escena nativa).
				for (uint32_t at = 0; at < rn_dw;) {
					const uint32_t h = packet[at];
					if (h == 0x80000000u || (h >> 30u) != 3u) {
						++at;
						continue;
					}
					const uint32_t len = KYTY_PM4_LEN(h);
					if (len > rn_dw - at) break;
					const uint32_t op = (h >> 8u) & 0xffu;
					if (RegLaneOpcode(op) && g_cp_op_func[op] != nullptr) {
						const uint32_t rest = remaining_dw - at;
						g_cp_op_func[op](*this, h & ~1u, packet + at + 1, rest, rest);
					}
					at += len;
				}
				if (scout_counts) ScoutSkipSpan(packet, rn_dw); // (weave: the span's draws)
				cursor.offset_dw += rn_dw;
				execution.m_made_progress = true;
				continue;
			}
		}
		// (sombras-lejanas, KYTY_SOMBRAS_CASCADAS=1: local/sombras-cascadas.h) the depth target of each draw, for the cascade's
		// span; a dispatch pauses it. Off: one static load.
		if (SombrasCascadas::On() && spec == nullptr && !m_state_only && GuestGpu::IsGpuThread()) {
			const auto pclass = Pm4ClassOf(opcode);
			if (pclass == LiveCensus::Pm4Draw) {
				const auto& db = m_ctx.GetDepthRenderTarget();
				const auto& dv = m_ctx.GetDepthDepthView();
				const auto& sz = m_ctx.GetDepthDepthSizeXY();
				SombrasCascadas::OnDrawPacket(db.z_write_base_addr, dv.slice_start, static_cast<uint32_t>(sz.x_max) + 1u,
				                              static_cast<uint32_t>(sz.y_max) + 1u);
			} else if (pclass == LiveCensus::Pm4Dispatch) {
				SombrasCascadas::OnDispatchPacket();
			}
		}
		// (sombras-xpr-args, KYTY_SOMBRAS_XPR_MEDIR=1: local/sombras-xpr-medir.h) A sample of the cascades' indexed indirect
		// draws: their state now, their arguments copied back when the render pass closes (no wait). Off: one static load.
		if (opcode == Pm4::IT_DRAW_INDEX_INDIRECT && SombrasXprMedir::On() && spec == nullptr && !m_state_only &&
		    GuestGpu::IsGpuThread() && SombrasCascadas::t_state.cur >= 0 && SombrasCascadas::t_state.cur < 4 &&
		    remaining_dw >= 2 && m_draw_indirect_args_base_addr != 0) {
			uint32_t ronda = 0, n = 0;
			if (SombrasXprMedir::Toca(static_cast<uint32_t>(SombrasCascadas::t_state.cur), ronda, n)) {
				SombrasXprMedir::Sample m {};
				m.ronda    = ronda;
				m.cascada  = static_cast<uint32_t>(SombrasCascadas::t_state.cur);
				m.n        = n;
				m.base     = m_draw_indirect_args_base_addr;
				m.offset   = packet[1];
				m.args     = m.base + m.offset;
				m.ib       = m_index_base_addr;
				m.ib_count = m_index_buffer_size;
				m.ib_type  = m_index_type_and_size;
				const auto& vs = m_sh_ctx.GetVs();
				m.s2       = vs.gs_user_sgpr.value[2];
				m.s10      = vs.gs_user_sgpr.value[10];
				m.es       = vs.es_regs.data_addr;
				m.gs       = vs.gs_regs.data_addr;
				auto&          cache    = GetGpuResources().GetBufferCache();
				const uint64_t ib_bytes = uint64_t {m.ib_count} * (m.ib_type == 1 ? 4u : m.ib_type == 2 ? 1u : 2u);
				if (m.ib != 0 && ib_bytes != 0) m.ib_gpu = cache.HasGpuDirtyBytes(m.ib, ib_bytes);
				if ((m.args & 3u) == 0 && GetGpuResources().IsMapped(m.args, 20)) {
					m.args_gpu = cache.HasGpuDirtyBytes(m.args, 20);
					// (The draw obtains this same range right after, whatever path takes it.)
					const auto obtained = cache.ObtainBuffer(m.args, 20, false);
					if (obtained.first != nullptr) {
						m.vk_buffer = reinterpret_cast<uint64_t>(static_cast<VkBuffer>(obtained.first->Handle()));
						m.vk_offset = obtained.second;
						m.tick      = GetScheduler().CurrentTick();
						m.epoch     = cache.UnregisterEpoch();
					}
				}
				SombrasXprMedir::t_pendientes.push_back(m);
			}
		}
		// (12-12 censo-xpr, KYTY_SOMBRAS_XPR_CENSO=1: local/censo-sombras-xpr.h) Solo mide: los XPR de las cascadas por par
		// VS/PS, args CPU/GPU, coste del sello por rango (1 de cada 8) y, desde aqui hasta el siguiente paso, el del emulador.
		// (12-12 sesgo-9c5f, KYTY_SOMBRAS_9C5F=1) Solo LEE el contexto: DB_FMT_CNTL y CLAMP de los draws de una cascada de
		// sombras-puras, los que renderDraw.cpp usa para su sesgo, para que el 9c5f nativo haga la misma cuenta.
		if (SombrasPurasSesgo::On() && spec == nullptr && !m_state_only && Pm4ClassOf(opcode) == LiveCensus::Pm4Draw) {
			const auto& po = m_ctx.GetPolyOffset();
			SombrasPurasSesgo::Anotar(m_ctx.GetDepthRenderTarget().z_read_base_addr, m_ctx.GetDepthDepthView().slice_start, po.neg_num_db_bits,
			                          po.db_is_float_fmt, std::bit_cast<uint32_t>(po.clamp),
			                          m_ctx.GetClipControl().IsZClipEnabled(), m_ctx.GetClipControl().dx_clip_space); // (12-12 zclip-9c5f: el depthClipEnable del emulador)
		}
		if (opcode == Pm4::IT_DRAW_INDEX_INDIRECT && CensoSombrasXpr::On() && spec == nullptr && !m_state_only && GuestGpu::IsGpuThread() &&
		    remaining_dw >= 5) {
			CensoXprPaquete(packet);
		}
		// (postnativo, KYTY_POSTNATIVO con KYTY_TECHO=1) draws / dispatches / user data del tramo PostProcessing del juego.
		if (PostNativo::Mode() != 0 && !m_state_only && spec == nullptr) {
			const auto pclass = Pm4ClassOf(opcode);
			if (pclass == LiveCensus::Pm4Draw || pclass == LiveCensus::Pm4Dispatch) {
				const auto& vs = m_sh_ctx.GetVs();
				PostNativo::Work(opcode, pclass == LiveCensus::Pm4Draw, vs.es_regs.data_addr ^ (vs.gs_regs.data_addr << 1u),
				                 m_sh_ctx.GetPs().ps_regs.data_addr, m_sh_ctx.GetCs().cs_regs.data_addr,
				                 m_ctx.GetRenderTarget(0).base.addr, m_ctx.GetDepthRenderTarget().z_read_base_addr);
			} else if (opcode == Pm4::IT_SET_SH_REG || opcode == Pm4::IT_SET_SH_REG_INDIRECT) {
				PostNativo::ShWrite();
			}
		}
		// (luz-nativa, medida) bytes PM4 de los ambitos de iluminacion abiertos.
		if (PostNativo::Mode() != 0 && !m_state_only && spec == nullptr && packet_header != 0x80000000u &&
		    (packet_header >> 30u) == 3u && KYTY_PM4_LEN(packet_header) <= remaining_dw) {
			const bool memw = opcode == Pm4::IT_WRITE_DATA || opcode == Pm4::IT_EVENT_WRITE_EOP || opcode == Pm4::IT_RELEASE_MEM ||
			                  (opcode == Pm4::IT_NOP && KYTY_PM4_R(packet_header) == Pm4::R_RELEASE_MEM);
			PostNativo::Luz::Packet(packet, KYTY_PM4_LEN(packet_header), opcode, memw, opcode == Pm4::IT_SET_SH_REG);
		}
		if (rare && DsNativoSombras::g_gpu_pending.load(std::memory_order_relaxed) != 0xFFFFFFFFu && DsNativoSombras::Mode() == 2)
			DsNativoSombras::GpuNotePacket(opcode, packet, remaining_dw, m_sh_ctx.GetCs().cs_regs.data_addr); // (F5 pase 2, =2)
		// (otros1, KYTY_OTROS1) The register pairs an indirect block carries (its handler and the draw state observer
		// each read the block).
		if (otros1_on && (opcode == Pm4::IT_SET_CONTEXT_REG_INDIRECT || opcode == Pm4::IT_SET_SH_REG_INDIRECT ||
		                  opcode == Pm4::IT_SET_UCONFIG_REG_INDIRECT) &&
		    remaining_dw >= 5) {
			const uint32_t space = opcode == Pm4::IT_SET_CONTEXT_REG_INDIRECT ? 0u : opcode == Pm4::IT_SET_SH_REG_INDIRECT ? 1u : 2u;
			Otros1::g_pairs[space] += packet[4] & 0x3fffu;
			++Otros1::g_indirect[space];
		}

		if (packet_header == 0x80000000u) {
			cursor.offset_dw++;
			execution.m_made_progress = true;
			continue;
		}
		// (ESCENA NATIVA, KYTY_ESCENA_NATIVA=2/3; native/rn/rn-escena.h, renderer/rnEscena.inc) El tramo GBuffer que el hilo
		// del juego grabo en Vulkan: al llegar a su primer paquete, ANTES + envio de su lista (los draws del tramo se saltan:
		// solo se aplican sus registros, como techo-escena) o, si no se puede, traduccion normal que aprende las recetas.
		if (rare && spec == nullptr && !m_state_only && GuestGpu::IsGpuThread() &&
		    (RnEscena::t_fin != nullptr || RnEscena::g_tramos_n.load(std::memory_order_relaxed) != 0)) {
			if (RnEscena::t_fin != nullptr && packet >= RnEscena::t_fin && packet <= RnEscena::t_fin + 4096)
				m_renderer.GetRenderExecutor().RnEscenaFin();
			if (RnEscena::t_fin == nullptr && RnEscena::g_tramos_n.load(std::memory_order_relaxed) != 0) {
				uint32_t esc_dw = 0;
				if (auto* pase = RnEscena::Tomar(packet, remaining_dw, &esc_dw); pase != nullptr)
					(void)m_renderer.GetRenderExecutor().RnEscenaInicio(CurrentBuffer(), pase,
					                                                    static_cast<int32_t>(m_index_type_and_size));
			}
			if ((packet_header >> 30u) == 3u && Pm4ClassOf(opcode) == LiveCensus::Pm4Draw) {
				if (RnEscena::t_saltar != nullptr && KYTY_PM4_LEN(packet_header) <= remaining_dw) {
					switch (opcode) { // (lo que el draw deja en el procesador fuera de la traduccion, como tej-cose)
						case Pm4::IT_DRAW_INDIRECT:
						case Pm4::IT_DRAW_INDEX_INDIRECT:
						case Pm4::IT_DRAW_INDIRECT_MULTI:
						case Pm4::IT_DRAW_INDEX_INDIRECT_MULTI:
							if (KYTY_PM4_LEN(packet_header) > 3) m_sh_ctx.SetStartInstanceUserSgpr(GsUserSgprAt(packet[3] & 0xffffu));
							break;
						default: m_sh_ctx.SetStartInstanceUserSgpr(-1); break;
					}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
					m_renderer.GetRenderExecutor().NativeXprForgetState();
#endif
					RnEscena::Suma(RnEscena::CDSaltados);
					m_draw_run_skip = 0;
					cursor.offset_dw += KYTY_PM4_LEN(packet_header);
					execution.m_made_progress = true;
					continue;
				}
				RnEscena::t_paquete = RnEscena::t_pase != nullptr ? packet : nullptr;
			}
		}
		// (techo-escena, solo prueba) un draw del pase de escena: ni traducido ni grabado.
		if (TechoEscena::t_skip && spec == nullptr && !m_state_only && Pm4ClassOf(opcode) == LiveCensus::Pm4Draw &&
		    (packet_header >> 30u) == 3u && KYTY_PM4_LEN(packet_header) <= remaining_dw) {
			TechoEscena::g_skipped.fetch_add(1, std::memory_order_relaxed);
			m_draw_run_skip = 0;
			cursor.offset_dw += KYTY_PM4_LEN(packet_header);
			execution.m_made_progress = true;
			continue;
		}
		// (par-verifica, KYTY_PAR_VERIFICA=1, modo 4) La clave PM4 estable de cada draw / dispatch de una traduccion que se
		// verifica (Speculation::Translate pone los seguidores): la misma en el trabajador y en la verificacion.
		if (spec != nullptr && TejRepro::t_acc_cs != nullptr && !m_state_only && (packet_header >> 30u) == 3u) {
			if (const auto cls = Pm4ClassOf(opcode); cls == LiveCensus::Pm4Draw || cls == LiveCensus::Pm4Dispatch) {
				TejRepro::t_key = uint64_t {execution.m_buffer_stack[0].offset_dw} << 32u | cursor.offset_dw;
				TejRepro::t_sub = 0;
			}
		}
		// (tej, KYTY_TEJ F1) Un draw: la sombra corta paquetes de 64 y guarda la foto; el hilo de render compara con ella.
		// Clave = posicion en la DCB raiz << 32 | en el bufer actual (la misma en la copia de la sombra).
		if (Tej::t_side != 0 && !m_state_only && (Tej::t_side == 2 || spec == nullptr) && (packet_header >> 30u) == 3u) {
			if (const auto cls = Pm4ClassOf(opcode); cls == LiveCensus::Pm4Draw) {
				// (tej-cose, KYTY_TEJ=4 paso B) un draw de un paquete que el render ya coso (reprodujo la lista del trabajador
				// en su buffer): no se traduce. Lo que el draw cambia del procesador fuera de la traduccion, igual que aqui
				// abajo: el SGPR de instancia inicial y el fin de un run de draws indirectos.
				const bool sewn = Tej::OnDraw(*this, m_renderer,
				                              uint64_t {execution.m_buffer_stack[0].offset_dw} << 32u | cursor.offset_dw);
				if (sewn && KYTY_PM4_LEN(packet_header) != 0 && KYTY_PM4_LEN(packet_header) <= remaining_dw) {
					switch (opcode) {
						case Pm4::IT_DRAW_INDIRECT:
						case Pm4::IT_DRAW_INDEX_INDIRECT:
						case Pm4::IT_DRAW_INDIRECT_MULTI:
						case Pm4::IT_DRAW_INDEX_INDIRECT_MULTI:
							if (KYTY_PM4_LEN(packet_header) > 3) m_sh_ctx.SetStartInstanceUserSgpr(GsUserSgprAt(packet[3] & 0xffffu));
							break;
						case Pm4::IT_DRAW_INDEX_2:
						case Pm4::IT_DRAW_INDEX_AUTO:
						case Pm4::IT_DRAW_INDEX_OFFSET_2:
						case Pm4::IT_DISPATCH_DRAW_PREAMBLE: m_sh_ctx.SetStartInstanceUserSgpr(-1); break;
						default: break;
					}
					m_draw_run_skip = 0;
					cursor.offset_dw += KYTY_PM4_LEN(packet_header);
					execution.m_made_progress = true;
					continue;
				}
			} else if (cls == LiveCensus::Pm4Dispatch) {
				Tej::OnDispatch(); // (tej F1c: llamadas = draws + dispatches, para el coste por llamada)
			} else if (Tej::t_side == 2 &&
			           (packet_header == Port2::Header || packet_header == DsCensoEscena::MarkHeader ||
			            packet_header == DsNativoSombras::MarkHeader || packet_header == DsNativoPase::Header ||
			            packet_header == DsLinearCopyHook::Header)) {
				// (tej-cose) una marca de gancho del port que el render trata por su cuenta (cascada nativa, salto de estado,
				// pase nativo, copia lineal) y el trabajador no: el paquete que la contiene no se cose.
				Tej::OnHookMark();
			}
		}

		// (prep-mt, KYTY_PREP_MT) El paquete del draw que el render traduce: su resultado preparado se busca por el.
		if (PrepMt::g_mode && !m_state_only && spec == nullptr && Pm4ClassOf(opcode) == LiveCensus::Pm4Draw) PrepMt::t_packet = packet;

		// (render1 F2, KYTY_RENDER1=2) A packet that is not state (nor a draw, decided when paired) ends the native batch
		// first: it is drawn and compared as the pass left the depth.
		if (rare && Render1::Mode() == 2 && spec == nullptr && !m_state_only) {
			auto& executor = m_renderer.GetRenderExecutor();
			if (executor.Render1BatchOpen() &&
			    !Render1::KeepsBatch(opcode, opcode == Pm4::IT_NOP && KYTY_PM4_R(packet_header) == Pm4::R_ZERO &&
			                                     packet_header != DsLinearCopyHook::Header && packet_header != DsNativoPase::Header))
				executor.Render1EndBatch(CurrentBuffer(), Render1::EOther);
		}

		EXIT_NOT_IMPLEMENTED(remaining_dw < 2);

		if (GraphicsRunDebugDumpEnabled()) {
			LOGF("CP packet: offset=0x%05" PRIx32 " cmd_id=0x%08" PRIx32 " op=0x%02" PRIx32
			     " len=%" PRIu32 "\n",
			     total_dw - remaining_dw, packet_header, opcode, KYTY_PM4_LEN(packet_header));
		}

		if ((packet_header & 1u) != 0 && ShouldSkipPredicatedPackets()) {
			auto packet_dw = KYTY_PM4_LEN(packet_header);
#ifdef KYTY_LOCAL_VULKAN_RECORDING
			if (kyty_local_native_xpr_mode.load(std::memory_order_relaxed) != 0 &&
			    (kyty_local_native_xpr_diag.load(std::memory_order_relaxed) & 16u) == 0)
				DrawStateObserver::ObservePacket(opcode, packet, packet_dw, true);
#endif
			EXIT_NOT_IMPLEMENTED(packet_dw == 0 || packet_dw > remaining_dw);
			static std::atomic<uint32_t> skip_log_count {0};
			if (skip_log_count.load(std::memory_order_relaxed) < 2048 && skip_log_count.fetch_add(1, std::memory_order_relaxed) < 2048) {
				LOGF("\t predicated skip: op=0x%02" PRIx32 ", r=0x%02" PRIx32 ", len=%" PRIu32
				     ", packet=0x%016" PRIx64 ", cmd_id=0x%08" PRIx32 "\n",
				     opcode, KYTY_PM4_R(packet_header), packet_dw,
				     reinterpret_cast<uint64_t>(packet), packet_header);
			}
			if (opcode == Pm4::IT_NOP && KYTY_PM4_R(packet_header) == Pm4::R_RELEASE_MEM &&
			    packet_dw >= 7) {
				static std::atomic<uint32_t> log_count {0};
				if (log_count.load(std::memory_order_relaxed) < 128 && log_count.fetch_add(1, std::memory_order_relaxed) < 128) {
					const auto dst = packet[3] | (static_cast<uint64_t>(packet[4]) << 32u);
					const auto val = packet[5] | (static_cast<uint64_t>(packet[6]) << 32u);
					LOGF("\t predicated skip: R_RELEASE_MEM dst=0x%016" PRIx64
					     ", value=0x%016" PRIx64 ", action=0x%08" PRIx32
					     ", gcr/data/int=0x%08" PRIx32 "\n",
					     dst, val, packet[1], packet[2]);
				}
			}
			cursor.offset_dw += packet_dw;
			execution.m_made_progress = true;
			continue;
		}

		// A chunk's end (SetStopAt): before the packet the next begins at.
		if (m_stop_at != nullptr && SamePosition(execution, *m_stop_at)) {
			m_stop_reached        = true;
			execution.m_suspended = true;
			return;
		}
		// (render5) KYTY_REG_LANE (render5.h): this register / index state packet and the lane packets right after it in
		// this buffer (RegLanePacket, up to RegLaneMaxPackets) run here: the walk's checks below do nothing for them
		// outside a speculation, a state pass, a chunked pass or a stop (none here; the hook's header is a NOP, they keep
		// the deferred protections), so only the guest commands and the copy feedback the walk runs between packets wait
		// for the run's end. Each one is observed (draw state observer), counted and handled as the walk does. 2: the
		// same lane with the walk's per-packet work done between its packets, as the walk does it (what is drawn as with
		// 0); the guest commands and feedback write-backs that ran there (what 1 postpones) and any packet a check of the
		// walk would have acted on (a difference) are counted ([render5]).
		if (lane_mode != 0 && spec == nullptr && !m_state_only && m_chunk_every == 0 && m_stop_at == nullptr &&
		    g_gpu_state != nullptr && !GraphicsRunDebugDumpEnabled() &&
		    lane_packet(cursor.commands.data(), cursor.offset_dw, total_dw)) {
#ifdef KYTY_LOCAL_VULKAN_RECORDING
			const bool observe = kyty_local_native_xpr_mode.load(std::memory_order_relaxed) != 0 &&
			                     (kyty_local_native_xpr_diag.load(std::memory_order_relaxed) & 16u) == 0;
#else
			const bool observe = false;
#endif
			const bool verify = lane_mode == 2;
			// (2) The walk's work between two packets, and what it did.
			const auto between = [&] {
				using C                     = LiveCounters::Id;
				const auto commands         = LiveCounters::Value(C::GuestCommands);
				const auto feedback         = LiveCounters::Value(C::EagerWritten) + LiveCounters::Value(C::EagerStale) +
				                      LiveCounters::Value(C::EagerClean) + LiveCounters::Value(C::EagerRefused);
				g_gpu_state->ProcessCommands();
				g_gpu_state->m_renderer.GetBufferCache().WriteBackCompletedFeedback(true);
				Render5::g_lane[Render5::LanePostponed] += LiveCounters::Value(C::GuestCommands) - commands;
				Render5::g_lane[Render5::LaneFeedback] += LiveCounters::Value(C::EagerWritten) +
				                                         LiveCounters::Value(C::EagerStale) +
				                                         LiveCounters::Value(C::EagerClean) +
				                                         LiveCounters::Value(C::EagerRefused) - feedback;
			};
			uint32_t taken = 0;
			{
			// (par1, KYTY_PAR_QUEUES=1) The run's handlers write this processor's registers only (RegLaneBits): made
			// without the queue lock, beside the other translating thread's work (nothing unless on; not with 2, whose
			// walk work between the packets needs it).
			std::optional<ParQueues::UnlockedScope> unlocked;
			if (!verify && ParQueues::On()) unlocked.emplace();
			for (;;) {
				const uint32_t  at     = cursor.offset_dw;
				const uint32_t* lane   = cursor.commands.data() + at;
				const uint32_t  rest   = total_dw - at;
				const uint32_t  header = lane[0];
				const uint32_t  op     = (header >> 8u) & 0xffu;
				if (taken != 0) { // (the run's first packet had the walk's work and class already)
					pm4_clock.Next();
					if (verify) between();
					pm4_clock.Class(Pm4ClassOf(op));
					pm4_clock.Key(header); // (otros1)
					CensoPm4::Packet(CensoPm4::KeyOf(header)); // (w18)
					if (CensoPm4::t_site == static_cast<int>(CensoPm4::Dcb0::Site) && Pm4ClassOf(op) == LiveCensus::Pm4Draw &&
					    CensoPm4::Dcb0::On()) [[unlikely]] // (censo-dcb0)
						CensoDcb0Draw();
				}
				// (regs-rapido) An indirect block after the run's first packet: the preamble first, as the walk runs it
				// before every such packet (never postponed for one: not a lane opcode for otros2 either).
				if (taken != 0 && regs_lane && !RegLaneOpcode(op)) {
					pre_skips = 0;
					preamble();
					EXIT_IF(execution.m_buffer_stack.size() != buffer_index + 1); // (the walk assumes the same)
				}
				if (regs_lane && !RegLaneOpcode(op)) regs_cells.Add(RegsRapido::g_taken.i);
				const auto handler = g_cp_op_func[op];
				if (verify && (!KeepsDeferredProtection(op) || handler == nullptr || header == DsLinearCopyHook::Header))
					++Render5::g_lane[Render5::LaneDifferent];
				if (handler == nullptr) break; // (the walk reports it)
				m_chunk_last_opcode = op;
				LiveCounters::AddPm4(op);
#ifdef KYTY_LOCAL_VULKAN_RECORDING
				if (observe)
					DrawStateObserver::ObservePacket(op, lane, KYTY_PM4_LEN(header) < rest ? KYTY_PM4_LEN(header) : rest, false);
#endif
				m_draw_run_skip           = 0;
				// (sh-rapido) A user data SET_SH_REG: its stores in line (=2: both paths from the same state, compared).
				if (op == Pm4::IT_SET_SH_REG && sh_rapido != 0 && !verify) {
					const uint32_t n     = (header >> 16u) & 0x3fffu;
					const int      stage = ShRapidoStage(lane[1], n);
					if (stage >= 0) {
						++ShRapido::g_hits;
#ifdef KYTY_LOCAL_VULKAN_RECORDING // [MT-WEAVE]
						// ([weave-desconfia]) sh-rapido no pasa por CpOpSetShaderReg: su escritura tambien se anota (si no, el
						// ultimo escritor que se ve es el de otra cola o ninguno). Solo la cola grafica, fuera de una especulacion.
						if (Weave::DesNota() && spec == nullptr && !IsAsyncComputeQueue()) [[unlikely]] // [MT-WEAVE]
							Weave::NotaSh(this, lane[1], n, Weave::Escritor::Directo, reinterpret_cast<uint64_t>(lane), 0); // [MT-WEAVE]
#endif // [MT-WEAVE]
						if (sh_rapido == 2) {
							const HW::Shader before = m_sh_ctx;
							const auto       mark0  = GetUserDataMarker();
							ShRapidoApply(*this, stage, lane[1], lane + 2, n);
							const HW::Shader fast  = m_sh_ctx;
							const auto       mark1 = GetUserDataMarker();
							m_sh_ctx               = before;
							SetUserDataMarker(mark0);
							const uint32_t dw = handler(*this, header & ~1u, lane + 1, rest, total_dw) + 1;
							if (dw != n + 2u || !(m_sh_ctx.GetVs() == fast.GetVs()) || !(m_sh_ctx.GetPs() == fast.GetPs()) ||
							    !(m_sh_ctx.GetCs() == fast.GetCs()) || GetUserDataMarker() != mark1) {
								if (ShRapido::g_diffs++ < 8)
									std::printf("[sh-rapido] DIFERENCIA off=0x%x n=%u etapa=%d\n", lane[1], n, stage);
							}
							if ((ShRapido::g_hits & 1023u) == 0) ShRapido::Report(static_cast<uint64_t>(m_renderer.GetGpu().GetFrameNum()));
						} else if ((ShRapido::g_hits & 1023u) == 0) {
							// (muestra 1/1024) rapido (frio) y luego el normal (caliente, reescribe lo mismo): ahorro por lo bajo.
							// El marcador de antes vuelve para el normal (lo usa como tipo): queda lo del camino normal.
							const auto     mk = GetUserDataMarker();
							const uint64_t t0 = __rdtsc();
							ShRapidoApply(*this, stage, lane[1], lane + 2, n);
							const uint64_t t1 = __rdtsc();
							SetUserDataMarker(mk);
							(void)handler(*this, header & ~1u, lane + 1, rest, total_dw);
							const uint64_t t2 = __rdtsc();
							ShRapido::g_fast_cyc += t1 - t0;
							ShRapido::g_norm_cyc += t2 - t1;
							++ShRapido::g_samples;
							ShRapido::Report(static_cast<uint64_t>(m_renderer.GetGpu().GetFrameNum()));
						} else if (Redundancia::On() && LiveCensus::g_render && Spec::Current() == nullptr) {
							// (redundancia, KYTY_REDUNDANCIA=1: solo cuenta) user data en linea ya escritos
							const bool     red_igual = Redundancia::ShAntes(this, lane[1], lane + 2, n);
							const uint64_t red_t0    = __rdtsc();
							ShRapidoApply(*this, stage, lane[1], lane + 2, n);
							Redundancia::ShDespues(red_igual, __rdtsc() - red_t0);
						} else {
							ShRapidoApply(*this, stage, lane[1], lane + 2, n);
						}
						cursor.offset_dw += n + 2u;
						execution.m_made_progress = true;
						++taken;
						while (taken < RegLaneMaxPackets && cursor.offset_dw < total_dw &&
						       cursor.commands[cursor.offset_dw] == 0x80000000u) {
							pm4_clock.Next();
							pm4_clock.Class(Pm4ClassOf(0));
							pm4_clock.Key(0x80000000u); // (otros1)
							cursor.offset_dw++;
							++taken;
						}
						if (taken >= RegLaneMaxPackets || !lane_packet(cursor.commands.data(), cursor.offset_dw, total_dw)) break;
						continue;
					}
				}
				const uint32_t packet_dw = handler(*this, header & ~1u, lane + 1, rest, total_dw) + 1;
				EXIT_IF(packet_dw > rest);
				if (execution.m_suspended) {
					if (execution.m_buffer_stack.size() > buffer_index + 1)
						execution.m_buffer_stack[buffer_index].deferred_advance_dw = packet_dw;
					return;
				}
				EXIT_IF(execution.m_buffer_stack.size() != buffer_index + 1);
				cursor.offset_dw += packet_dw;
				execution.m_made_progress = true;
				++taken;
				// One-dword NOPs between them, as the walk passes them over.
				while (taken < RegLaneMaxPackets && cursor.offset_dw < total_dw &&
				       cursor.commands[cursor.offset_dw] == 0x80000000u) {
					pm4_clock.Next();
					if (verify) between();
					pm4_clock.Class(Pm4ClassOf(0));
					pm4_clock.Key(0x80000000u); // (otros1)
					cursor.offset_dw++;
					++taken;
				}
				if (taken >= RegLaneMaxPackets || !lane_packet(cursor.commands.data(), cursor.offset_dw, total_dw)) break;
			}
			} // (par1: the queue lock again)
			// (par1) The other thread may have begun its slice meanwhile: the open command buffer, shared, is bound to its
			// processor's registers then (CommandScheduler::Begin); bound to this one's again before any packet records.
			if (ParQueues::On() && !verify) {
				auto& scheduler = GetScheduler();
				if (!scheduler.Active() || &scheduler.Current().GetRegisters() != &m_ctx) BufferInit();
			}
			++Render5::g_lane[Render5::LaneRuns];
			Render5::g_lane[Render5::LanePackets] += taken;
			if (taken != 0) continue;
		}
		// (regs-rapido) An indirect block the lane did not take, by reason.
		if (RegsRapido::Mode() != 0 && spec == nullptr && !m_state_only &&
		    (opcode == Pm4::IT_SET_CONTEXT_REG_INDIRECT || opcode == Pm4::IT_SET_SH_REG_INDIRECT ||
		     opcode == Pm4::IT_SET_UCONFIG_REG_INDIRECT))
			regs_cells.Add(RegsRapido::g_why[!RegsRapido::Active() ? RegsRapido::WOff
			                                   : KYTY_PM4_LEN(packet_header) != 5u ? RegsRapido::WLen
			                                                                       : RegsRapido::WModes].i);
		if (m_foto_mt != nullptr && IsChunkWork(opcode) && m_foto_mt->leer && this != m_foto_mt->cp.get()) { // (int-weave2-a: ruta rapida; un segmento ejecutado se salta) [MT-EJECUTA]
			auto& cur_mt = execution.m_buffer_stack[buffer_index]; // [MT-EJECUTA]
			if (const uint32_t* salto = FotoMtPasoRapido(packet, opcode, cur_mt.commands.data() + cur_mt.commands.size()); salto != nullptr) { // [MT-EJECUTA]
				cur_mt.offset_dw          = static_cast<uint32_t>(salto - cur_mt.commands.data()); // (al paquete de la ultima draw de la parte) [MT-EJECUTA]
				execution.m_made_progress = true; // [MT-EJECUTA]
				continue; // [MT-EJECUTA]
			} // [MT-EJECUTA]
		} // [MT-EJECUTA]
		if (m_foto_mt != nullptr && IsChunkWork(opcode)) FotoMtPaso(packet, opcode); // [MT-FOTO]
		// A state pass's chunk boundary (SetChunking): not within a run of indirect draws, which a translation takes
		// together (the packet runs when the pass resumes, counted again).
		if (m_chunk_every != 0 && m_chunk_shadow && IsChunkWork(opcode)) {
			// (sombras-hilo, KYTY_SOMBRAS_HILO=3) Cut where depth-only changes; only depth-only chunks by size.
			const bool     run = opcode == Pm4::IT_DRAW_INDEX_INDIRECT && m_chunk_last_opcode == Pm4::IT_DRAW_INDEX_INDIRECT;
			const uint32_t cls = Pm4ClassOf(opcode) == LiveCensus::Pm4Draw && m_ctx.GetRenderTargetMask() == 0 &&
			                             m_ctx.GetDepthRenderTarget().z_write_base_addr != 0 &&
			                             m_ctx.GetDepthControl().z_write_enable
			                         ? 1u
			                         : 0u;
			if (m_chunk_work != 0 && !run &&
			    (cls != m_chunk_class || (m_chunk_class == 1 && m_chunk_work >= m_chunk_every))) {
				m_chunk_work          = 0;
				m_at_boundary         = true;
				execution.m_suspended = true;
				return; // (m_chunk_class: still the passed chunk's, ChunkClass)
			}
			if (m_chunk_work == 0) m_chunk_class = cls;
			++m_chunk_work;
		} else if (m_chunk_every != 0 && IsChunkWork(opcode)) {
			// (corte-par) A safe cut point: the chunk ends before it (C1: a chunk never spans one). The packet runs again
			// when the pass resumes; m_cut_next is past it then and m_chunk_work 0, so it is not cut twice.
			if (m_cut_next < m_cuts_n && m_chunk_total >= m_cuts[m_cut_next]) {
				while (m_cut_next < m_cuts_n && m_chunk_total >= m_cuts[m_cut_next]) ++m_cut_next;
				if (m_chunk_work != 0) {
					m_chunk_work          = 0;
					m_at_boundary         = true;
					execution.m_suspended = true;
					return;
				}
			}
			if (m_chunk_work >= m_chunk_every &&
			    !(opcode == Pm4::IT_DRAW_INDEX_INDIRECT && m_chunk_last_opcode == Pm4::IT_DRAW_INDEX_INDIRECT)) {
				m_chunk_work          = 0;
				m_at_boundary         = true;
				execution.m_suspended = true;
				return;
			}
			++m_chunk_work;
			++m_chunk_total; // (corte-par)
		}
		m_chunk_last_opcode = opcode;
		if (spec != nullptr) {
			if (!GuestGpu::IsGpuThread()) Spec::EnterPacket();
			spec->Mark(LocalVulkanRecording::RecordedWrites());
			if (!SpeculationTakes(opcode, packet_header)) {
				// (By opcode in the speculation's report.)
				static const auto names = [] {
					std::array<std::string, 512> all; // (NOPs by their R type after the opcodes)
					for (uint32_t i = 0; i < 256; ++i) all[i] = "packet " + std::to_string(i);
					for (uint32_t i = 0; i < 256; ++i) all[256 + i] = "packet NOP R" + std::to_string(i);
					return all;
				}();
				return refuse(names[opcode == Pm4::IT_NOP ? 256u + (KYTY_PM4_R(packet_header) & 0xffu) : opcode].c_str());
			}
			// (modo4-mezcla, KYTY_MODO4_MEZCLA) Un draw con mezcla de color en algun objetivo activo (transparencias: fuego,
			// niebla, particulas, cristales) no se adelanta: hueco, lo traduce el hilo de render en orden en la entrega.
			// =1 solo cuenta; =2 hueco. Criterio generico de registros (CB_BLEND*_CONTROL.enable), ninguna lista de shaders.
			if (Modo4Mezcla::Mode() != 0 && Pm4ClassOf(opcode) == LiveCensus::Pm4Draw && BlendedDraw(m_ctx)) {
				Modo4Mezcla::g_blend.fetch_add(1, std::memory_order_relaxed);
				if (Modo4Mezcla::Mode() == 2) return refuse("modo4: mezcla (en orden)");
			}
			if (Modo4Mezcla::Mode() != 0 && Pm4ClassOf(opcode) == LiveCensus::Pm4Draw)
				Modo4Mezcla::g_draws.fetch_add(1, std::memory_order_relaxed);
		}
		// The CP writes an indirect draw's start instance into the user SGPR the packet names
		// (START_INST_LOC); every path below translates the draw's shaders for it.
		switch (opcode) {
			case Pm4::IT_DRAW_INDIRECT:
			case Pm4::IT_DRAW_INDEX_INDIRECT:
			case Pm4::IT_DRAW_INDIRECT_MULTI:
			case Pm4::IT_DRAW_INDEX_INDIRECT_MULTI:
				m_sh_ctx.SetStartInstanceUserSgpr(GsUserSgprAt(packet[3] & 0xffffu));
				break;
			case Pm4::IT_DRAW_INDEX_2:
			case Pm4::IT_DRAW_INDEX_AUTO:
			case Pm4::IT_DRAW_INDEX_OFFSET_2:
			case Pm4::IT_DISPATCH_DRAW_PREAMBLE: m_sh_ctx.SetStartInstanceUserSgpr(-1); break;
			default: break;
		}
		// A state pass: what changes the processor's state only (a run of indirect draws ends within its packets).
		if (m_state_only) {
			// (prep-mt) La pasada del trabajador: se para si el render acabo la DCB o en un WAIT_REG_MEM (lo de despues puede
			// leer lo que la CPU escribe antes de la etiqueta); en un draw, la evaluacion de sus tablas.
			if (PrepMt::t_worker) {
				if (PrepMt::g_worker->Cancelled()) {
					PrepMt::WAdd(PrepMt::WCancel);
					execution.m_suspended = true;
					return;
				}
				if (opcode == Pm4::IT_WAIT_REG_MEM || opcode == Pm4::IT_WAIT_REG_MEM_64) {
					PrepMt::WAdd(PrepMt::WWaitStop);
					execution.m_suspended = true;
					return;
				}
				if (Pm4ClassOf(opcode) == LiveCensus::Pm4Draw) {
					PrepMt::WAdd(PrepMt::WDraws);
					RenderExecutor::PrepEvaluate(m_renderer.DefaultRenderExecutor(), m_sh_ctx, packet, *PrepMt::g_worker);
				}
			}
			if (opcode != Pm4::IT_DRAW_INDEX_INDIRECT) m_draw_run_skip = 0;
			// (mt paso 6b) La pasada de la foto aplica tambien los marcadores de user data (NOP 0x6875xxxx, 4/0xd: el tipo // [MT-FOTO]
			// de las user SGPR que se escriben despues; StatePassRuns no los corre). // [MT-FOTO]
			if (m_foto_mt != nullptr && FotoMtMarcador(packet, remaining_dw)) { // [MT-FOTO]
				cursor.offset_dw += KYTY_PM4_LEN(packet_header); // [MT-FOTO]
				execution.m_made_progress = true; // [MT-FOTO]
				continue; // [MT-FOTO]
			} // [MT-FOTO]
			// (log 20261215-203731) Un bloque de registros indirecto lee una tabla en memoria: con escrituras de la propia // [MT-FOTO]
			// DCB pendientes en el registro de la pasada, se lee a traves de el (como la serie, que ya las hizo); si la // [MT-FOTO]
			// tabla la escribio la GPU (la serie la descarga antes) o una escritura de valor desconocido, la pasada para. // [MT-FOTO]
			if (m_foto_mt != nullptr && (opcode == Pm4::IT_SET_SH_REG_INDIRECT || opcode == Pm4::IT_SET_UCONFIG_REG_INDIRECT || // [MT-FOTO]
			                             opcode == Pm4::IT_SET_CONTEXT_REG_INDIRECT)) { // [MT-FOTO]
				const int r = FotoMtIndirecto(packet, remaining_dw, opcode); // [MT-FOTO]
				if (r == 1) { // [MT-FOTO]
					cursor.offset_dw += KYTY_PM4_LEN(packet_header); // [MT-FOTO]
					execution.m_made_progress = true; // [MT-FOTO]
					continue; // [MT-FOTO]
				} // [MT-FOTO]
				if (r == 2) { // [MT-FOTO]
					execution.m_suspended = true; // [MT-FOTO]
					return; // [MT-FOTO]
				} // [MT-FOTO]
			} // [MT-FOTO]
			if (!StatePassRuns(opcode, packet_header)) {
				const auto packet_dw = KYTY_PM4_LEN(packet_header);
				EXIT_NOT_IMPLEMENTED(packet_dw == 0 || packet_dw > remaining_dw);
				cursor.offset_dw += packet_dw;
				execution.m_made_progress = true;
				continue;
			}
		}

		// (port2) KYTY_PORT2 (local/port2.h): a marker the emulator's Agc wrote after a draw / dispatch. Sealed (the state
		// the binder and the game wrote for the next draw, recorded as a flow when that draw was recorded): applied from the
		// flow and its span passed over, the walk lands on the next draw; else (not sealed, a speculation, a state pass, a
		// chunk, a stop, a capture, the record gone) a plain NOP: the span after it is walked as always.
		if (packet_header == Port2::Header && Port2::Mode() != 0 && Port2::IsMarker(packet, remaining_dw)) {
			CensoPm4::Retag(CensoPm4::KNopHook); // (r0)
			const bool can_apply = spec == nullptr && !m_state_only && m_stop_at == nullptr && m_chunk_every == 0 &&
			                       g_gpu_state != nullptr && GuestGpu::IsGpuThread() &&
			                       !ParRender::Armed() && // (par-render)
			                       !GraphicsRunDebugDumpEnabled() && !Render1::On() && Port1::Mode() == 0 &&
			                       !FrameCapture::Active() && !XprCapture::Enabled() &&
			                       RnEscena::t_fin == nullptr; // (escena nativa: el tramo se recorre paquete a paquete)
			cursor.offset_dw += Port2Marker(packet, remaining_dw, can_apply);
			execution.m_made_progress = true;
			continue;
		}

		// (F5 pase 3, KYTY_NATIVO_PASE_ESCENA=2) The scene hook's CENS marks (6 dwords) around one pass call's draws: the
		// translation time between them is the pass's cost ([censo-escena]). Passed over.
		if (packet_header == DsCensoEscena::MarkHeader && DsCensoEscena::IsMark(packet, remaining_dw)) {
			CensoPm4::Retag(CensoPm4::KNopHook); // (r0)
			if (spec == nullptr && !m_state_only && GuestGpu::IsGpuThread()) {
				DsCensoEscena::GpuMark(packet);
				if ((packet[3] & 0xFFu) == DsCensoEscena::Begin) // (sombras-lejanas, KYTY_SOMBRAS_CASCADAS)
					SombrasCascadas::OnBeginMark((packet[3] >> 8u) & 0xFFu, DsCensoEscena::ShadowFirst);
			}
			m_draw_run_skip = 0; // (como las marcas NATV)
			cursor.offset_dw += DsCensoEscena::MarkDwords;
			execution.m_made_progress = true;
			continue;
		}

		// (F5 pase 2, =3 / =1) The shadow hook's NATV marks (6 dwords) around one bucket's draws: the native cascade
		// (renderer/dsSombrasNativas.inc). Passed over; in a speculation or a state pass, nothing else.
		if (packet_header == DsNativoSombras::MarkHeader && DsNativoSombras::IsNatMark(packet, remaining_dw)) {
			CensoPm4::Retag(CensoPm4::KNopHook); // (r0)
			if (spec == nullptr && !m_state_only && GuestGpu::IsGpuThread() &&
			    (DsNativoSombras::Mode() == 1 || DsNativoSombras::Mode() == 3)) {
				CheckBuffer();
				if (DsNativoSombras::NatDiag() && (packet[3] & 0xFFu) == DsNativoSombras::NatBegin)
					DsNativoSombras::NatScanDcb(packet, remaining_dw, packet[4]); // (diagnostico)
				if (DsNativoSombras::Mode() == 1 && DsNativoSombras::NatCascada() && (packet[3] & 0xFFu) == DsNativoSombras::NatBegin)
					DsNativoSombras::NatScanGroup(packet, remaining_dw, (packet[3] >> 8u) & 0xFFu, packet[4]); // (=1 + CASCADA)
				// (T43) Tiempo del hilo de render dentro de cada cubo del sol (de despues de la marca de inicio a antes de la de
				// fin), en los dos tramos del A/B: con TECHO, lo que cuesta el salto (NOP + estado final); sin, los draws del juego.
				static thread_local int64_t cubo_t0 = 0;
				const bool begin = (packet[3] & 0xFFu) == DsNativoSombras::NatBegin;
				if (!begin && cubo_t0 != 0 && DsSombrasAb::Seconds() != 0) {
					DsSombrasAb::g_coste_ns[DsSombrasAb::CCubo].fetch_add(static_cast<uint64_t>(DsSombrasAb::NowNs() - cubo_t0), std::memory_order_relaxed);
					DsSombrasAb::g_coste_n[DsSombrasAb::CCubo].fetch_add(1, std::memory_order_relaxed);
				}
				cubo_t0 = 0;
				m_renderer.GetRenderExecutor().DsNatMark(CurrentBuffer(), packet[3], packet[4]);
				TejCose::g_nat_open = begin; // (tej-cose: dentro de un cubo nativo el render no dibuja como el trabajador)
				if (begin && DsSombrasAb::Seconds() != 0) cubo_t0 = DsSombrasAb::NowNs();
			}
			m_draw_run_skip = 0;
			cursor.offset_dw += DsNativoSombras::MarkDwords;
			execution.m_made_progress = true;
			continue;
		}

		// (F5 pase 2) KYTY_NATIVO_PASE_SOMBRAS=2 (local/ds-nativo-sombras.h): the shadow hook's mark (a 4-dword NOP) before a
		// cascade's draws. Passed over; the next DrawIndex dumps the VS user data once per cascade.
		if (packet_header == DsNativoSombras::MarkHeader && DsNativoSombras::IsMark(packet, remaining_dw)) {
			if (spec == nullptr && !m_state_only && GuestGpu::IsGpuThread()) {
				DsNativoSombras::g_gpu_pending_index = packet[4] | (uint64_t {packet[5]} << 32u);
				DsNativoSombras::g_gpu_pending       = packet[3];
			}
			cursor.offset_dw += DsNativoSombras::MarkDwords;
			execution.m_made_progress = true;
			continue;
		}

		// (F5 pase 1) KYTY_NATIVO_PASE_SSRCLEAR (local/ds-nativo-pase.h): the game's SSRClear texture clear announced the
		// T# its packets after this one clear. 1: cleared natively and those packets passed over; 2: cleared natively and
		// those packets run too (the emulated image is the one shown). Refused, unsealed, a speculation, a state pass or a
		// chunked walk: the announcement alone is passed over and the game's packets run as always.
		if (packet_header == DsNativoPase::Header && DsNativoPase::IsPacket(packet, remaining_dw)) {
			CensoPm4::Retag(CensoPm4::KNopHook); // (r0)
			uint32_t advance = DsNativoPase::PacketDwords;
			if (spec == nullptr && !m_state_only && m_stop_at == nullptr && m_chunk_every == 0 && g_gpu_state != nullptr &&
			    GuestGpu::IsGpuThread() && !ParRender::Armed() && // (par-render)
			    DsNativoPase::IsSealed(packet, remaining_dw)) {
				CheckBuffer();
				if (m_renderer.GetComputeRenderExecutor().DsNativeClear(CurrentBuffer(), packet + DsNativoPase::TSharpWord)) {
					if (DsNativoPase::Mode() == 1) {
						advance += packet[DsNativoPase::SkipWord]; // (up to the dispatch: its EVENT_WRITEs run)
						DsNativoPase::Count(DsNativoPase::Native);
					} else {
						DsNativoPase::Count(DsNativoPase::Verified);
					}
				} else {
					DsNativoPase::Count(DsNativoPase::Refused);
				}
				DsNativoPase::Report();
			}
			m_draw_run_skip = 0;
			cursor.offset_dw += advance;
			execution.m_made_progress = true;
			continue;
		}

		// (render4) KYTY_DS_LINEAR_COPY_HOOK (local/ds-linear-copy-hook.h): the game's linear copy function announced
		// the copy its packets after this one make. Made here from the announcement, those packets are passed over
		// (as a dispatch: the deferred protections stay pending); else the announcement alone is, as if it were not
		// there, and the game's packets run. Never made in a speculation or a state pass, nor where a chunk's end or
		// boundary could lie within the packets passed over, nor with KYTY_SPECULATE at all (its state passes run the
		// game's register packets, and a commit compares the processor's state with theirs).
		if (packet_header == DsLinearCopyHook::Header && DsLinearCopyHook::IsPacket(packet, remaining_dw)) {
			CensoPm4::Retag(CensoPm4::KNopCopy); // (r0)
			uint32_t advance = DsLinearCopyHook::PacketDwords;
			if (spec == nullptr && !m_state_only && m_stop_at == nullptr && m_chunk_every == 0 && g_gpu_state != nullptr &&
			    GuestGpu::IsGpuThread() && !ParRender::Armed() && // (par-render)
			    DsLinearCopyHook::IsSealed(packet, remaining_dw)) {
				const auto     dst    = DsLinearCopyHook::Address(packet, DsLinearCopyHook::DstWord);
				const auto     src    = DsLinearCopyHook::Address(packet, DsLinearCopyHook::SrcWord);
				const uint32_t count  = packet[DsLinearCopyHook::CountWord];
				const uint32_t period = packet[DsLinearCopyHook::PeriodWord];
				const uint32_t span   = packet[DsLinearCopyHook::SpanWord];
				const auto     bytes  = uint64_t {DsLinearCopyHook::PacketDwords + span} * sizeof(uint32_t);
				if (DsLinearCopyHook::Mode() == 2) {
					// (Verify: the dispatch that follows compares its copy with the announcement's.)
					DemonsSouls::ExpectLinearCopy(dst, src, count, period, reinterpret_cast<uint64_t>(packet), bytes);
				} else if (Copia1::On()) {
					// (copia1, local/copia1.h) This announcement and those right after it (only one-dword NOPs between),
					// made in one run, in order; `ends[i]`: the offset past copy i's game packets and the NOPs after them.
					CheckBuffer();
					std::array<RenderExecutor::DsLinearCopyItem, Copia1::MaxRun> items;
					std::array<uint32_t, Copia1::MaxRun> starts {}, ends {};
					uint32_t       n   = 0;
					uint32_t       at  = cursor.offset_dw;
					Copia1::Flush  why = Copia1::Full;
					while (true) {
						const auto* p    = cursor.commands.data() + at;
						const auto  left = total_dw - at;
						if (n != 0) {
							if (left == 0) { why = Copia1::BufferEnd; break; }
							if (!DsLinearCopyHook::IsPacket(p, left)) { why = Copia1::OtherPacket; break; }
							if (!DsLinearCopyHook::IsSealed(p, left)) { why = Copia1::NotSealed; break; }
						}
						const uint32_t sp = p[DsLinearCopyHook::SpanWord];
						items[n]          = {.dst            = DsLinearCopyHook::Address(p, DsLinearCopyHook::DstWord),
						                     .src            = DsLinearCopyHook::Address(p, DsLinearCopyHook::SrcWord),
						                     .count          = p[DsLinearCopyHook::CountWord],
						                     .period         = p[DsLinearCopyHook::PeriodWord],
						                     .commands       = reinterpret_cast<uint64_t>(p),
						                     .commands_bytes = uint64_t {DsLinearCopyHook::PacketDwords + sp} * sizeof(uint32_t)};
						starts[n] = at;
						at += DsLinearCopyHook::PacketDwords + sp;
						while (at < total_dw && cursor.commands[at] == 0x80000000u) ++at;
						ends[n] = at;
						if (++n == Copia1::MaxRun) { why = Copia1::Full; break; }
					}
					const auto t0   = std::chrono::steady_clock::now();
					const auto made = m_renderer.GetComputeRenderExecutor().DsLinearCopyBatch(CurrentBuffer(), items.data(), n);
					const auto ns   = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count();
					for (uint32_t i = 0; i < made; ++i) DsLinearCopyHook::Count(DsLinearCopyHook::Taken);
					if (made < n) {
						// (Copy `made` refused: its announcement alone is passed over, its game's packets run; the
						// announcements after it come to this branch again.)
						DsLinearCopyHook::Count(DsLinearCopyHook::Passed);
						why = Copia1::Refused;
						advance = starts[made] + DsLinearCopyHook::PacketDwords - cursor.offset_dw;
					} else {
						advance = ends[n - 1] - cursor.offset_dw;
					}
					Copia1::NoteRun(made, static_cast<uint64_t>(ns), why);
				} else {
					CheckBuffer();
					if (m_renderer.GetComputeRenderExecutor().DsLinearCopy(CurrentBuffer(), dst, src, count, period,
					                                                       reinterpret_cast<uint64_t>(packet), bytes)) {
						advance += span;
						DsLinearCopyHook::Count(DsLinearCopyHook::Taken);
					} else {
						DsLinearCopyHook::Count(DsLinearCopyHook::Passed);
					}
				}
			}
			if (m_foto_mt != nullptr && this == m_foto_mt->cp.get()) advance = std::max<uint32_t>(advance, static_cast<uint32_t>(FotoMtGanchoOpaco(packet, remaining_dw))); // (16/12 pasada: salta como la serie) [MT-EJECUTA]
			else if (m_foto_mt != nullptr && Mt::Ejecuta::g_activo) Mt::Ejecuta::Gancho(); // (16/12 serie: lo de detras va tras la copia) [MT-EJECUTA]
			m_draw_run_skip = 0;
			cursor.offset_dw += advance;
			execution.m_made_progress = true;
			continue;
		}

		// Only state, draws and dispatches keep the deferred read protections pending: before a label, a memory write,
		// a wait or anything else the pages GPU work writes are protected (PageManager::DeferReadProtection).
		// (r0) The game's user-data markers ('hu') get their own census bucket (CensoPm4::KNopMarker). (R0 MARCAS, which left
		// the deferred protections pending at these NOPs, measured no gain: log PC 2 20261130-214202, +0,09 ms; removed.)
		if (opcode == Pm4::IT_NOP && KYTY_PM4_R(packet_header) == Pm4::R_ZERO && remaining_dw >= 2 &&
		    (packet[1] & 0xffff0000u) == 0x68750000u)
			CensoPm4::Retag(CensoPm4::KNopMarker);
		// (etiq-lote, KYTY_ETIQ_LOTE; local/etiq-lote.h) A label's WRITE_DATA and the WAIT_REG_MEM on it pass over the sync
		// flush: the label goes to the protection worker behind the ranges (the guest sees it only after them).
		bool etiq_skip = false;
		if (!KeepsDeferredProtection(opcode) && (EtiqLote::Modo() != 0 || EtiqPropia::On())) [[unlikely]] {
			t_etiq_known = {};
			t_etiq_write = false; // (a WRITE_DATA's whose handler did not store: nothing was written, nothing deferred)
			if (opcode == Pm4::IT_WRITE_DATA) {
				if (const uint32_t c = (packet_header >> 16u) & 0x3fffu; c == 3 || c == 4) EtiqLote::NotaEtiqueta();
				etiq_skip    = EtiqLoteWriteData(packet, remaining_dw, m_state_only, spec != nullptr);
				t_etiq_write = etiq_skip;
			} else if ((opcode == Pm4::IT_WAIT_REG_MEM || opcode == Pm4::IT_WAIT_REG_MEM_64) && !m_state_only && spec == nullptr) {
				etiq_skip = EtiqLoteWait(packet, remaining_dw, opcode);
				if (etiq_skip) {
					PageManager::NoteSkippedFlush();
					EtiqLote::Nota(EtiqLote::EsperasSabidas);
				}
			}
			if (opcode != Pm4::IT_NOP) t_etiq_last = {}; // (a deferred WRITE_DATA sets it again in its handler)
		}
		if (!KeepsDeferredProtection(opcode) && !etiq_skip) {
			const uint32_t censo_key = CensoPm4::Current(); // (r0: the flush's time apart, then the packet's again)
			// (FLUSH-ASYNC, KYTY_FLUSH_ASYNC=1) Packets that write no memory, wait for nothing and signal nothing: the
			// pending no-access ranges go to a worker (joined before the next flush or protection of this thread).
			if (opcode == Pm4::IT_NOP || opcode == Pm4::IT_EVENT_WRITE || opcode == Pm4::IT_ACQUIRE_MEM ||
			    opcode == Pm4::IT_INDIRECT_BUFFER || opcode == Pm4::IT_INDIRECT_BUFFER_CNST || opcode == Pm4::IT_CONTEXT_CONTROL ||
			    opcode == Pm4::IT_CLEAR_STATE || opcode == Pm4::IT_PFP_SYNC_ME) {
				CensoPm4::Mark(CensoPm4::KProtAsync); // (r0)
				PageManager::FlushDeferredProtectionAsync();
			} else {
				CensoPm4::Mark(CensoPm4::KProtSync); // (r0)
				PageManager::SetLoteSite(0x100u + (opcode & 0xffu)); // (PROT-LOTE v2: which packet waited)
				PageManager::FlushDeferredProtection();
			}
			CensoPm4::Mark(censo_key); // (r0)
		}
		// (f5p1 techo, KYTY_F5P1_TECHO=1; local/f5p1-techo.h) In an ON window, a draw of a verified pass 0/1 range of
		// 0xad8bc0 is passed over (nothing translated, recorded or drawn); everything else runs as always.
		if (rare && F5p1Techo::On() && !m_state_only) {
			if (const uint32_t skip = F5p1Techo::SkipDraw(opcode, packet, remaining_dw, cursor.commands.data(), total_dw)) {
				if (scout_counts) ScoutSkipSpan(packet, skip); // (weave)
				m_draw_run_skip = 0;
				cursor.offset_dw += skip;
				execution.m_made_progress = true;
				continue;
			}
		}
		// (f5b) The pass cut (native/pass-cut.h): KYTY_NATIVE_TECHO passes over the draws / dispatches of the pass of its
		// ceiling window; KYTY_NATIVE_PASSES ..:2 snapshots verified passes (state packets, target copies at the scope
		// marks). One static load per packet when neither is set.
		// (pt1) BB_PATHTRACING's GPU work at the packet after a game scope mark (TLAS build after GBuffer, shadows before
		// RenderLights, reflections before RenderIBL). One static load per packet when off.
		if (rare && PathTrace::Requested() && !m_state_only && spec == nullptr && PathTrace::WorkPending()) PathTrace::RunWork(CurrentBuffer());
		if (rare && NativeRender::WalkOn() && !m_state_only && spec == nullptr) {
			if (NativeRender::GpuWorkPending()) NativeRender::RunGpuWork(CurrentBuffer());
			if (const uint32_t skip =
			        NativeRender::WalkPacketSlow(opcode, packet, remaining_dw, cursor.commands.data(), total_dw)) {
				if (scout_counts) ScoutSkipSpan(packet, skip); // (weave)
				m_draw_run_skip = 0;
				cursor.offset_dw += skip;
				execution.m_made_progress = true;
				continue;
			}
		}
		// (F5 pase 2, =3 / =1; renderer/dsSombrasNativas.inc) Cada draw directo indexado de un cubo de sombras marcado, ANTES
		// de cualquier camino que lo dibuje (tablas, XPR nativo o el handler): con =3, el primero copia la capa emulada; con
		// =1, en un cubo reemplazado, el draw de una entrada que dibuja el nativo se salta entero (solo este paquete: los
		// de estado siguen). Indices como CommandProcessor::DrawIndexOffset / DRAW_INDEX_2.
		if (rare && (opcode == Pm4::IT_DRAW_INDEX_OFFSET_2 || opcode == Pm4::IT_DRAW_INDEX_2) &&
		    (DsNativoSombras::Mode() == 1 || DsNativoSombras::Mode() == 3) && (m_state_only || spec != nullptr || !GuestGpu::IsGpuThread()))
			DsNativoSombras::g_nat_draws_elsewhere[m_state_only ? 0 : spec != nullptr ? 1 : 2].fetch_add(1, std::memory_order_relaxed); // (diagnostico)
		if (rare && (opcode == Pm4::IT_DRAW_INDEX_OFFSET_2 || opcode == Pm4::IT_DRAW_INDEX_2) && !m_state_only && spec == nullptr &&
		    (DsNativoSombras::Mode() == 1 || DsNativoSombras::Mode() == 3) && GuestGpu::IsGpuThread() &&
		    m_renderer.GetRenderExecutor().DsNatWants()) {
			const uint32_t packet_dw = KYTY_PM4_LEN(packet_header);
			if (packet_dw >= 5 && packet_dw <= remaining_dw) {
				const uint64_t isz        = m_index_type_and_size == 0 ? 2 : m_index_type_and_size == 1 ? 4 : 1;
				const bool     offset2    = opcode == Pm4::IT_DRAW_INDEX_OFFSET_2;
				const uint64_t index_addr = offset2 ? m_index_base_addr + uint64_t {packet[2]} * isz
				                                    : (uint64_t {packet[2]} | (uint64_t {packet[3] & 0xFFFFu} << 32u));
				const uint32_t count      = offset2 ? packet[3] : packet[4];
				CheckBuffer();
				DsNativoSombras::g_nat_cur_es = m_sh_ctx.GetVs().es_regs.data_addr; // (diagnostico: el VS de este draw)
				if (m_renderer.GetRenderExecutor().DsNatBeforeDraw(CurrentBuffer(), index_addr, count)) {
					m_draw_run_skip = 0;
					cursor.offset_dw += packet_dw;
					execution.m_made_progress = true;
					continue;
				}
			}
		}
		G1::WalkMark(G1::WChecked); // (g1 NP1: the walk's checks done)
		auto handler = g_cp_op_func[opcode];
		LiveCounters::AddPm4(opcode);
		if (rare && Port1::Mode() != 0) Port1::OnPacket(opcode, packet, std::min(KYTY_PM4_LEN(packet_header), remaining_dw)); // (port1)
		if (rare && RenderNativo::g_table_ready.load(std::memory_order_relaxed) && spec == nullptr && !m_state_only &&
		    RenderNativo::IsDrawOp(opcode)) // (render-nativo: VERIFICAR, the list of the pass against this draw's state)
			RenderNativoVerify(m_ctx, m_sh_ctx, m_index_base_addr, m_draw_indirect_args_base_addr, m_index_type_and_size, packet,
			                   std::min(KYTY_PM4_LEN(packet_header), remaining_dw));
		if (rare && RenderNativo::Active() && spec == nullptr && !m_state_only &&
		    (opcode == Pm4::IT_DISPATCH_DIRECT || opcode == Pm4::IT_DISPATCH_INDIRECT)) {
			// (render-nativo F6, native/rn/rn-compute.h) VERIFICAR: the pass's dispatch record against this state; one of
			// no captured pass goes to the census of the dispatches outside them (F6c, with its handler's time below).
			const auto&    cs  = m_sh_ctx.GetCs();
			const uint32_t len = std::min(KYTY_PM4_LEN(packet_header), remaining_dw);
			if (RenderNativo::VerifyDispatch(packet, len, cs.cs_regs.data_addr, cs.cs_user_sgpr.value, cs.cs_regs.num_thread_x,
			                                 cs.cs_regs.num_thread_y, cs.cs_regs.num_thread_z,
			                                 m_dispatch_indirect_args_base_addr) == 0 &&
			    len >= 5) {
				RenderNativo::CensoFuera(packet, cs.cs_regs.data_addr, IsAsyncComputeQueue(),
				                         m_renderer.GetGpu().GetFrameNum(), [&] {
					                         // The linear copy shader's form, as DemonsSouls::LinearCopyOf's register and
					                         // descriptor checks (without its memory reads): 12 user data = 3 V# (source,
					                         // destination, {count, period}), 64x1x1 threads, group id x only, mode 0x41.
					                         const auto&     regs = cs.cs_regs;
					                         const uint32_t* u    = cs.cs_user_sgpr.value;
					                         return regs.user_sgpr == 12 && packet[4] == 0x41u && regs.num_thread_x == 64 &&
					                                regs.num_thread_y == 1 && regs.num_thread_z == 1 && regs.tgid_x_en &&
					                                !regs.tgid_y_en && !regs.tgid_z_en && regs.tidig_comp_cnt == 0 && !regs.tg_size_en &&
					                                u[3] == 0x00014004u && u[7] == 0x00014004u && u[11] == 0x0004dfacu;
				                         });
				RenderNativo::ReportCenso();
			}
		}
		// (render1) KYTY_RENDER1=1/2: this draw (a run that takes more packets below observes the rest).
		Render1Step render1_step; // (F2: the step of a p0/p1 draw; ends with this iteration)
		if (rare && opcode == Pm4::IT_DRAW_INDEX_INDIRECT && Render1::On() && !m_state_only && packet_header == 0xc0032500u) {
			bool       all    = false;
			const auto native = Render1Observe(m_ctx, packet, 1, all);
			if (Render1::Mode() >= 2 && spec == nullptr) {
				auto& executor     = m_renderer.GetRenderExecutor();
				Render1::t_current = {};
				// (F3) The window this step is drawn in, and its first draw's R.
				Render1::t_current.f3_on = Render1::g_f3_on.load(std::memory_order_relaxed);
				Render1::t_current.r     = native == 1 ? Render1::t_last_r : 0;
				if (native == 1) {
					Render1::t_current.native = true;
					Render1::t_current.args   = m_draw_indirect_args_base_addr + packet[1];
					Render1::t_step_draws     = 1;
					render1_step.Start(executor);
				} else if (Render1::Mode() == 2 && executor.Render1BatchOpen()) {
					executor.Render1EndBatch(CurrentBuffer(), Render1::EDrawOther);
				}
			}
		}
		if (DrawsOrDispatches(opcode)) PrefetchNextDraw(packet, remaining_dw);
		if (XprCapture::Enabled()) {
			if (opcode == Pm4::IT_DRAW_INDEX_INDIRECT) {
				XprCapture::ObserveDraw(m_draw_indirect_args_base_addr + packet[1]);
			} else if (opcode == Pm4::IT_DRAW_INDEX_2 || opcode == Pm4::IT_DRAW_INDEX_AUTO ||
			           opcode == Pm4::IT_DRAW_INDEX_OFFSET_2) {
				XprCapture::ObserveDraw(0);
			}
		}
		// (par-efectos, local/par-render.h) A worker's indirect draw after a dispatch of its DCB, its arguments not written by
		// the GPU yet (that dispatch a hole or in a chunk not handed yet): a hole, the render thread draws it in order.
		if (spec != nullptr && !m_state_only && ParRender::t_primer_dispatch != nullptr && packet > ParRender::t_primer_dispatch &&
		    packet < ParRender::t_dcb_fin &&
		    (opcode == Pm4::IT_DRAW_INDIRECT || opcode == Pm4::IT_DRAW_INDEX_INDIRECT || opcode == Pm4::IT_DRAW_INDIRECT_MULTI ||
		     opcode == Pm4::IT_DRAW_INDEX_INDIRECT_MULTI) &&
		    remaining_dw >= 2 && m_draw_indirect_args_base_addr != 0) {
			ParRender::g_efectos_vistos.fetch_add(1, std::memory_order_relaxed);
			const uint64_t args = m_draw_indirect_args_base_addr + packet[1];
			// (par-efectos 3, local/par-render.h) T: every non-indexed one; C: indexed with arguments a GPU write of its
			// chain not committed yet makes (the cache does not see it: the CPU-read path would read old bytes).
			const bool noidx = opcode == Pm4::IT_DRAW_INDIRECT || opcode == Pm4::IT_DRAW_INDIRECT_MULTI;
			(noidx ? ParRender::g_ef_vistos_noidx : ParRender::g_ef_vistos_idx).fetch_add(1, std::memory_order_relaxed);
			if (noidx && ParRender::EfectosTodos()) {
				ParRender::g_ef_huecos_t.fetch_add(1, std::memory_order_relaxed);
				return refuse("par-efectos T: draw indirecto no indexado tras un dispatch de la DCB");
			}
			{
				const uint64_t asz      = noidx ? sizeof(DrawIndirectArgs) : sizeof(DrawIndexedIndirectArgs);
				const bool     gpu_now  = GetGpuResources().GetBufferCache().HasGpuDirtyBytes(args, asz);
				const bool     en_cadena = !gpu_now && spec->WrittenIntersects(args, asz);
				if (en_cadena) ParRender::g_ef_cadena_vistos.fetch_add(1, std::memory_order_relaxed);
				if (en_cadena && ParRender::EfectosCadena()) {
					ParRender::g_ef_huecos_c.fetch_add(1, std::memory_order_relaxed);
					return refuse("par-efectos C: argumentos de trabajo de la GPU aun sin entregar");
				}
				if (!gpu_now && !(noidx && ParRender::EfectosTodos()) && (en_cadena || ParRender::EscritoGpu(args, asz)))
					ParRender::g_ef_riesgo.fetch_add(1, std::memory_order_relaxed);
			}
			if (ParRender::EscritoGpu(args, sizeof(DrawIndexedIndirectArgs)) && // (par-efectos 2: solo lo que la GPU escribe)
			    !GetGpuResources().GetBufferCache().HasGpuDirtyBytes(args, sizeof(DrawIndexedIndirectArgs))) {
				ParRender::g_efectos_huecos.fetch_add(1, std::memory_order_relaxed);
				return refuse("par-efectos: argumentos de un dispatch anterior de la DCB");
			}
		}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
		// Native XPR draws; on refusal the normal path stores a record, with the
		// reads of its SRT evaluation logged until this packet completes.
		G1::WalkMark(G1::WEntry); // (g1 NP1: the native XPR block begins)
		std::optional<ShaderReadObserver> native_reads;
		struct NativeStoreEnd {
			RenderExecutor* executor = nullptr;
			~NativeStoreEnd() {
				if (executor) executor->NativeXprEndPacket();
			}
		} native_store_end;
		if (const auto native = kyty_local_native_xpr_mode.load(std::memory_order_relaxed);
		    native != 0 && (kyty_local_native_xpr_diag.load(std::memory_order_relaxed) & 16u) == 0) {
			DrawStateObserver::ObservePacket(opcode, packet, std::min(KYTY_PM4_LEN(packet_header), remaining_dw),
			                                 false);
			if (opcode == Pm4::IT_DRAW_INDEX_INDIRECT &&
			    (packet_header != 0xc0032500u || GraphicsRunDebugDumpEnabled()))
				m_renderer.GetRenderExecutor().NativeXprForgetState();
			if (packet_header == 0xc0032500u && !GraphicsRunDebugDumpEnabled()) {
				G1::WalkMark(G1::WObserved); // (g1 NP1: the observer done, the try begins)
				NormalWhy::t_why = NormalWhy::Table; // (vg1: lo cambia decal-safe)
				const auto consumed =
				    TryNativeXprDraws({packet, remaining_dw}, DrawStateObserver::g_shadow.last_clean);
				G1::WalkMark(G1::WTried); // (g1 NP1: the try returned)
				if (consumed) {
					if (Port1::Mode() != 0) Port1::OnRun(packet, std::min(consumed, remaining_dw)); // (port1: the run's other packets)
					if (RenderNativo::g_table_ready.load(std::memory_order_relaxed) && spec == nullptr && !m_state_only)
						RenderNativoVerifyRun(m_ctx, m_sh_ctx, m_index_base_addr, m_draw_indirect_args_base_addr, m_index_type_and_size, packet,
						                      std::min(consumed, remaining_dw)); // (render-nativo: the run's other draws)
					if (Render1::On() && !m_state_only && consumed > 5) Render1ObserveRest(m_ctx, m_renderer.GetRenderExecutor(), packet + 5, consumed / 5u - 1u, spec != nullptr);
					if (scout_counts) ScoutSkipSpan(packet, std::min(consumed, remaining_dw)); // (weave: the run's other draws)
					m_draw_run_skip = 0;
					execution.m_buffer_stack[buffer_index].offset_dw += consumed;
					execution.m_made_progress = true;
					GetScheduler().CompleteDraws(Gancho2::t_last_draws); // (gancho2: gaps make it not consumed / 5)
					CensoSombrasXpr::Tanda(Gancho2::t_last_draws); // (12-12 censo-xpr: draws de la tanda)
					continue;
				}
				if (spec != nullptr) return refuse("draw: tabla");
				auto& executor            = m_renderer.GetRenderExecutor();
				native_store_end.executor = &executor;
				if (auto* log = executor.NativeXprReadLog()) {
					native_reads.emplace(
					    [](void* userdata, uint64_t address, uint64_t size) {
						    static_cast<std::vector<std::pair<uint64_t, uint64_t>>*>(userdata)->emplace_back(
						        address, size);
					    },
					    log);
				}
			} else if (packet_header == 0xc0083800u && !GraphicsRunDebugDumpEnabled()) {
				// Several indexed indirect draws of consecutive arguments, as a run of DRAW_INDEX_INDIRECT.
				G1::WalkMark(G1::WObserved); // (g1 NP1)
				NormalWhy::t_why = NormalWhy::Table; // (vg1: lo cambia decal-safe)
				const auto consumed = TryNativeMultiDraw({packet, remaining_dw});
				G1::WalkMark(G1::WTried); // (g1 NP1)
				if (consumed) {
					execution.m_buffer_stack[buffer_index].offset_dw += consumed;
					execution.m_made_progress = true;
					GetScheduler().CompleteDraws(packet[5]);
					continue;
				}
				if (spec != nullptr) return refuse("draw: tabla");
				auto& executor            = m_renderer.GetRenderExecutor();
				native_store_end.executor = &executor;
				if (auto* log = executor.NativeXprReadLog()) {
					native_reads.emplace(
					    [](void* userdata, uint64_t address, uint64_t size) {
						    static_cast<std::vector<std::pair<uint64_t, uint64_t>>*>(userdata)->emplace_back(
						        address, size);
					    },
					    log);
				}
			} else if (packet_header == 0xc0012d00u && !GraphicsRunDebugDumpEnabled()) {
				// A draw of vertices as a table draw (the normal path stores the pair's state).
				G1::WalkMark(G1::WObserved); // (g1 NP1)
				NormalWhy::t_why = NormalWhy::Table; // (vg1: lo cambia decal-safe)
				const auto consumed = TryNativeAutoDraw({packet, remaining_dw});
				G1::WalkMark(G1::WTried); // (g1 NP1)
				if (consumed) {
					execution.m_buffer_stack[buffer_index].offset_dw += consumed;
					execution.m_made_progress = true;
					GetScheduler().CompleteDraws(1);
					continue;
				}
				if (spec != nullptr) return refuse("draw: tabla");
			} else if (packet_header == 0xc0032400u && IndirectTabla::Try() &&
			           !GraphicsRunDebugDumpEnabled()) {
				// (indirect-tabla, KYTY_INDIRECT_TABLA) Un DRAW_INDIRECT no indexado por la tabla (el normal guarda el par).
				G1::WalkMark(G1::WObserved);
				NormalWhy::t_why = NormalWhy::Table;
				const uint64_t ti_t0    = IndirectTabla::Now();
				const bool     ti_otro  = MedirFases::On() || Techo::On(); // (otro-motivo: solo medida)
				if (ti_otro) Spec::t_ultimo = nullptr;
				const auto     consumed = TryNativeIndirectDraw({packet, remaining_dw});
				G1::WalkMark(G1::WTried);
				if (consumed) {
					auto& ti_c = Reent::Local<IndirectTabla::Tag, IndirectTabla::NCells>(); // (reentrante) por hilo
					ti_c.Add(IndirectTabla::CTable);
					ti_c.Add(IndirectTabla::CTableNs, IndirectTabla::Now() - ti_t0);
					execution.m_buffer_stack[buffer_index].offset_dw += consumed;
					execution.m_made_progress = true;
					GetScheduler().CompleteDraws(1);
					continue;
				}
				if (spec != nullptr) return refuse("draw: indirecto"); // (huecos1: el render lo dibuja)
				IndirectTabla::Add(IndirectTabla::CRefused);
				IndirectTabla::Add(IndirectTabla::CWhy0 +
				                   (IndirectTabla::t_why == IndirectTabla::RNinguno ? IndirectTabla::RTabla : IndirectTabla::t_why));
				if (ti_otro && IndirectTabla::t_why == IndirectTabla::RNinguno) IndirectTabla::NoteOtro(Spec::t_ultimo);
			} else if ((packet_header == 0xc0042700u || packet_header == 0xc0033500u) &&
			           !GraphicsRunDebugDumpEnabled()) {
				// Direct indexed draws from the same records (the normal path stores them).
				G1::WalkMark(G1::WObserved); // (g1 NP1)
				NormalWhy::t_why = NormalWhy::Table; // (vg1: lo cambia decal-safe)
				const auto consumed = TryNativeDirectDraw({packet, remaining_dw});
				G1::WalkMark(G1::WTried); // (g1 NP1)
				if (consumed) {
					execution.m_buffer_stack[buffer_index].offset_dw += consumed;
					execution.m_made_progress = true;
					GetScheduler().CompleteDraws(1);
					continue;
				}
				if (spec != nullptr) return refuse("draw: tabla");
				auto& executor            = m_renderer.GetRenderExecutor();
				native_store_end.executor = &executor;
				if (auto* log = executor.NativeXprReadLog()) {
					native_reads.emplace(
					    [](void* userdata, uint64_t address, uint64_t size) {
						    static_cast<std::vector<std::pair<uint64_t, uint64_t>>*>(userdata)->emplace_back(
						        address, size);
					    },
					    log);
				}
			}
		}
#endif
#if KYTY_WEAVE_HOOKS
		// KYTY_WEAVE: a draw of the open parcel that a handler makes is watched: if it changes the registers, the
		// parcel closes (weave-order.inc).
		if constexpr (kWeave)
			if (g_weave_order.open && WeaveDrawPacket(opcode)) [[unlikely]]
				WeaveYieldBegin(execution);
#endif
		if (opcode != Pm4::IT_DRAW_INDEX_INDIRECT) m_draw_run_skip = 0;
		if (packet_header == 0xc0032500u && !GraphicsRunDebugDumpEnabled()) {
			const uint64_t po_t0    = LiveCensus::g_render && Pm4Ops::On() ? __rdtsc() : 0; // (pm4-ops)
			const auto consumed = TryDrawIndirectRun({packet, remaining_dw});
			if (po_t0 != 0) Pm4Ops::Sumar(consumed ? Pm4Ops::DrawRun : 0x25u, __rdtsc() - po_t0);
			if (consumed) {
				if (Render1::On() && !m_state_only && consumed > 5) Render1ObserveRest(m_ctx, m_renderer.GetRenderExecutor(), packet + 5, consumed / 5u - 1u, spec != nullptr);
				if (scout_counts) ScoutSkipSpan(packet, std::min(consumed, remaining_dw)); // (weave: the run's other draws)
				execution.m_buffer_stack[buffer_index].offset_dw += consumed;
				execution.m_made_progress = true;
				GetScheduler().CompleteDraws(Port2::t_run_draws); // (port2: not consumed / 5 over markers)
#if KYTY_WEAVE_HOOKS
				if constexpr (kWeave)
					if (g_weave_order.yield) [[unlikely]]
						WeaveYieldEnd();
#endif
				continue;
			}
		}

		if (handler == nullptr) {
			const auto offset = total_dw - remaining_dw;
			LOGF("unknown PM4 packet: data=0x%016" PRIx64 ", num_dw=%" PRIu32
			     ", offset=0x%05" PRIx32 ", current=0x%016" PRIx64 "\n",
			     reinterpret_cast<uint64_t>(packet - offset), total_dw, offset,
			     reinterpret_cast<uint64_t>(packet));
			const auto  dump_begin = (offset > 8 ? offset - 8 : 0);
			const auto  dump_end   = std::min<uint32_t>(total_dw, offset + 16);
			auto* const base       = packet - offset;
			for (uint32_t i = dump_begin; i < dump_end; i++) {
				LOGF("\t%05" PRIx32 "%s %08" PRIx32 "\n", i, (i == offset ? ":" : " "), base[i]);
			}
			EXIT("unknown op\n\t%05" PRIx32 ":\n\tcmd_id = %08" PRIx32 "\n",
			     total_dw - remaining_dw, packet_header);
		}

		if (spec != nullptr && (opcode == Pm4::IT_DRAW_INDEX_INDIRECT || opcode == Pm4::IT_DRAW_INDEX_2 || opcode == Pm4::IT_DRAW_INDIRECT ||
		                        opcode == Pm4::IT_DRAW_INDEX_OFFSET_2 || opcode == Pm4::IT_DRAW_INDEX_AUTO))
			return refuse("draw"); // (no table draw took it)
		if (spec == nullptr && NormalWhy::On() &&
		    (opcode == Pm4::IT_DRAW_INDEX_2 || opcode == Pm4::IT_DRAW_INDEX_OFFSET_2 || opcode == Pm4::IT_DRAW_INDEX_AUTO ||
		     opcode == Pm4::IT_DRAW_INDIRECT || opcode == Pm4::IT_DRAW_INDEX_INDIRECT ||
		     opcode == Pm4::IT_DRAW_INDIRECT_MULTI || opcode == Pm4::IT_DRAW_INDEX_INDIRECT_MULTI))
			NormalWhy::Count(opcode, static_cast<uint32_t>(m_ucfg.GetPrimType()), m_ucfg.GetPrimType() == Prospero::PrimitiveType::kTriList, m_index_type_and_size); // (vg1)
		else
			NormalWhy::t_why = NormalWhy::NoTry;
#if KYTY_WEAVE_HOOKS
		// KYTY_WEAVE: a queue-0 top-level DISPATCH_DIRECT tested against the reader's record of it (weave-copies.inc).
		bool weave_copy = false;
		if constexpr (kWeave)
			weave_copy = buffer_index == 0 && opcode == Pm4::IT_DISPATCH_DIRECT && WeaveCopyBefore(execution);
#endif
		uint32_t packet_dw = 0;
		if (spec == nullptr) {
			const uint64_t ti_t0 = opcode == Pm4::IT_DRAW_INDIRECT && IndirectTabla::Mode() != 0 ? IndirectTabla::Now() : 0; // (indirect-tabla)
			const uint64_t rn_t0 = rare && (RenderNativo::t_censo_paquete == packet || RenderNativo::t_rn_paquete == packet) ? __rdtsc() : 0; // (render-nativo F6c/F6d: census, per pass)
			if (rn_t0 != 0 && RenderNativo::t_rn_paquete == packet) RnFases::Empezar(RenderNativo::t_rn_pase, rn_t0); // (F6e)
			const uint64_t po_t0 = LiveCensus::g_render && Pm4Ops::On() ? __rdtsc() : 0; // (pm4-ops)
			packet_dw = handler(*this, packet_header & ~1u, packet + 1, remaining_dw, total_dw) + 1;
			if (po_t0 != 0) Pm4Ops::Sumar(opcode & 0xffu, __rdtsc() - po_t0);
			if (rn_t0 != 0) {
				RnFases::Terminar(); // (render-nativo F6e)
				RenderNativo::CensoTiempo(packet, __rdtsc() - rn_t0);
			}
			if (ti_t0 != 0) {
				IndirectTabla::Add(IndirectTabla::CNormal);
				IndirectTabla::Add(IndirectTabla::CNormalNs, IndirectTabla::Now() - ti_t0);
			}
		} else {
			// What would submit or wait for the GPU refuses the packet.
			try {
				packet_dw = handler(*this, packet_header & ~1u, packet + 1, remaining_dw, total_dw) + 1;
			} catch (const CommandScheduler::RecorderRefusal& refusal) {
				Spec::Refuse(refusal.what);
			}
			if (spec->refused != nullptr) {
				// Refused in an indirect buffer it opened: this level goes on past it.
				if (execution.m_buffer_stack.size() > buffer_index + 1 && packet_dw != 0)
					execution.m_buffer_stack[buffer_index].deferred_advance_dw = packet_dw;
				return refuse(spec->refused);
			}
		}
		EXIT_IF(packet_dw > remaining_dw);
		if (execution.m_suspended) {
			if (execution.m_buffer_stack.size() > buffer_index + 1) {
				execution.m_buffer_stack[buffer_index].deferred_advance_dw = packet_dw;
			}
			return;
		}
		EXIT_IF(execution.m_buffer_stack.size() != buffer_index + 1);
#if KYTY_WEAVE_HOOKS
		if constexpr (kWeave)
			if (weave_copy) WeaveCopyAfter();
#endif
		execution.m_buffer_stack[buffer_index].offset_dw += packet_dw;
		execution.m_made_progress = true;
#if KYTY_WEAVE_HOOKS
		if constexpr (kWeave)
			if (g_weave_order.yield) [[unlikely]]
				WeaveYieldEnd();
#endif
		if (opcode == Pm4::IT_DRAW_INDEX_2 || opcode == Pm4::IT_DRAW_INDEX_OFFSET_2 || opcode == Pm4::IT_DRAW_INDEX_AUTO ||
		    opcode == Pm4::IT_DRAW_INDIRECT || opcode == Pm4::IT_DRAW_INDEX_INDIRECT ||
		    opcode == Pm4::IT_DRAW_INDIRECT_MULTI || opcode == Pm4::IT_DRAW_INDEX_INDIRECT_MULTI)
			GetScheduler().CompleteDraws(1);
	}
	// (render1 F2) The whole command buffer walked: the native batch ends with it (before any submission).
	if (Render1::Mode() == 2 && spec == nullptr && stop_depth == 0 && !m_state_only) {
		auto& executor = m_renderer.GetRenderExecutor();
		if (executor.Render1BatchOpen()) executor.Render1EndBatch(CurrentBuffer(), Render1::EPm4End);
	}
}

void CommandProcessor::SetIndexType(uint32_t index_type_and_size) {
	m_index_type_and_size = index_type_and_size & 0x3u;
}

void CommandProcessor::SetIndexBaseAddress(uint64_t index_base_addr) {
	m_index_base_addr = index_base_addr;
}

void CommandProcessor::SetIndexBufferSize(uint32_t index_buffer_size) {
	m_index_buffer_size = index_buffer_size;
}

void CommandProcessor::SetDrawIndirectArgsBaseAddress(uint64_t draw_indirect_args_base_addr) {
	m_draw_indirect_args_base_addr = draw_indirect_args_base_addr;
}

void CommandProcessor::SetDispatchIndirectArgsBaseAddress(
    uint64_t dispatch_indirect_args_base_addr) {
	m_dispatch_indirect_args_base_addr = dispatch_indirect_args_base_addr;
}

void CommandProcessor::SetNumInstances(uint32_t num_instances) {
	if (num_instances == 0) {
		num_instances = 1;
	}

	m_num_instances = num_instances;
}

void CommandProcessor::SetPredication(uint32_t condition, uint32_t op, uint32_t wait_op,
                                      const volatile void* address, uint32_t count_in_dwords) {
	if (wait_op != 0 && !m_state_only) {
		BufferFlushAndWait();
	}

	(void)count_in_dwords;

	switch (op) {
		case 0x00: {
			m_predicate_skip = false;
		} break;
		case 0x03: {
			EXIT_NOT_IMPLEMENTED(address == nullptr);

			// (KYTY_NATIVE_MEMORY: the predicate GPU work wrote was read back by this read's fault; no fault comes now.)
			// (raiz1, mode protect: the read faults; not here.)
			if (PageManager::NativeWriteWatch() && !PageManager::WatchProtects() && !m_state_only && Spec::Current() == nullptr &&
			    GuestGpu::IsGpuThread())
				(void)Libs::LibKernel::Memory::SyncGpuCleanBacking(reinterpret_cast<uint64_t>(address), sizeof(uint64_t));

			auto value = *reinterpret_cast<const volatile uint64_t*>(address);

			switch (condition) {
				case 0x00: m_predicate_skip = (value != 0); break;
				case 0x01: m_predicate_skip = (value == 0); break;
				default: EXIT("unknown predication condition: 0x%08" PRIx32 "\n", condition);
			}
			static std::atomic<uint32_t> log_count {0};
			if (log_count.load(std::memory_order_relaxed) < 128 && log_count.fetch_add(1, std::memory_order_relaxed) < 128) {
				LOGF("\t bool predication: addr=0x%016" PRIx64 ", value=0x%016" PRIx64
				     ", condition=%" PRIu32 ", skip=%u, wait_op=%" PRIu32 "\n",
				     reinterpret_cast<uint64_t>(address), value, condition,
				     m_predicate_skip ? 1u : 0u, wait_op);
			}
		} break;
		default: EXIT("unknown predication op: 0x%08" PRIx32 "\n", op);
	}
}

bool CommandProcessor::DrawIndex(DrawIndexArgs args) {
	CheckBuffer();
	if (DsNativoSombras::Mode() == 2 && DsNativoSombras::g_gpu_pending.load(std::memory_order_relaxed) != 0xFFFFFFFFu) {
		// (F5 pase 2, =2: registros del VS de la cascada marcada y el estado de la GPU de este draw: viewport, recortes,
		// destino de profundidad y sesgo; solo registros del emulador, nada de memoria del juego en este hilo)
		char        state[512];
		const auto& vp = m_ctx.GetScreenViewport();
		const auto& v0 = vp.viewports[0];
		const auto& db = m_ctx.GetDepthRenderTarget();
		const auto& dv = m_ctx.GetDepthDepthView();
		const auto& sz = m_ctx.GetDepthDepthSizeXY();
		const auto& po = m_ctx.GetPolyOffset();
		if (db.z_write_base_addr != 0) DsNativoSombras::g_shadow_depth.store(db.z_write_base_addr, std::memory_order_relaxed);
		std::snprintf(state, sizeof(state),
		              "vp0 escala=(%g,%g,%g) desplaz=(%g,%g,%g) z=[%g,%g] recorte_vp=(%d,%d)-(%d,%d) pantalla=(%d,%d)-(%d,%d) "
		              "ventana=(%d,%d)-(%d,%d) | prof z_read=%llx z_write=%llx capas=%u..%u tam=%ux%u | sesgo escala=%g desplaz=%g "
		              "clamp=%g",
		              double(v0.xscale), double(v0.yscale), double(v0.zscale), double(v0.xoffset), double(v0.yoffset),
		              double(v0.zoffset), double(v0.zmin), double(v0.zmax), v0.viewport_scissor_left, v0.viewport_scissor_top,
		              v0.viewport_scissor_right, v0.viewport_scissor_bottom, vp.screen_scissor_left, vp.screen_scissor_top,
		              vp.screen_scissor_right, vp.screen_scissor_bottom, vp.window_scissor_left, vp.window_scissor_top,
		              vp.window_scissor_right, vp.window_scissor_bottom, static_cast<unsigned long long>(db.z_read_base_addr),
		              static_cast<unsigned long long>(db.z_write_base_addr), dv.slice_start, dv.slice_max,
		              static_cast<unsigned>(sz.x_max) + 1u, static_cast<unsigned>(sz.y_max) + 1u, double(po.front_scale),
		              double(po.front_offset), double(po.clamp));
		DsNativoSombras::GpuDrawDump(m_sh_ctx.GetVs().es_regs.data_addr, m_sh_ctx.GetVs().ls_regs.data_addr,
		                             m_sh_ctx.GetVs().hs_regs.data_addr, m_sh_ctx.GetVs().gs_regs.data_addr,
		                             m_sh_ctx.GetVs().hs_user_sgpr.value, m_sh_ctx.GetVs().hs_user_sgpr.count,
		                             m_sh_ctx.GetVs().gs_user_sgpr.value, m_sh_ctx.GetVs().gs_user_sgpr.count,
		                             reinterpret_cast<uint64_t>(args.index_addr), state);
	}
	// (F5 pase 2, =3 / =1) DsNatBeforeDraw ya no va aqui: va por paquete en ProcessPm4 (la mayoria de los draws de sombra
	// los hace el camino de tablas / XPR nativo y nunca llegan a esta funcion: log 20261125-024655-421, ~1 de cada 25).

	args.index_type_and_size = m_index_type_and_size;
	if (args.instance_count == 0) {
		args.instance_count = m_num_instances;
	}
	if (args.base_vertex != 0 || args.first_instance != 0) {
		LOGF("\t draw indexed offsets: base_vertex = %" PRId32 ", first_instance = %" PRIu32 "\n",
		     args.base_vertex, args.first_instance);
	}
	return m_renderer.GetRenderExecutor().DrawIndex(m_submit_id, CurrentBuffer(), args);
}

bool CommandProcessor::TryGpuIndirectDraw(uint64_t args, uint32_t count, uint32_t stride, bool indexed) {
	// Reading GPU-written arguments on the CPU waits for the GPU to finish all work queued so
	// far (0.1-0.3 ms). The draw uses them on the GPU instead, as native XPR runs do: an indexed
	// triangle list over the whole index buffer (primitive restart with a custom index scans the
	// indices a draw uses), or a non-indexed draw of a directly drawn type (a triangle strip here).
	using Prospero::PrimitiveType;
	const auto     primitive = m_ucfg.GetPrimType();
	const uint64_t size      = indexed ? sizeof(DrawIndexedIndirectArgs) : sizeof(DrawIndirectArgs);
	if (count == 0 || (args & 3u) != 0 || stride % 4u != 0 || stride < size ||
	    (indexed ? primitive != PrimitiveType::kTriList || m_index_type_and_size > 1 || !m_index_base_addr ||
	                   !m_index_buffer_size
	             : primitive != PrimitiveType::kTriList && primitive != PrimitiveType::kTriStrip &&
	                   primitive != PrimitiveType::kTriFan && primitive != PrimitiveType::kLineList &&
	                   primitive != PrimitiveType::kLineStrip && primitive != PrimitiveType::kPointList))
		return false;
	const uint64_t bytes     = uint64_t {count - 1u} * stride + size;
	auto&          resources = GetGpuResources();
	if (!resources.IsMapped(args, bytes) || !resources.GetBufferCache().HasGpuDirtyBytes(args, bytes) ||
	    resources.GetTextureCache().IsRegionGpuModified(args, bytes))
		return false;
	if (!indexed)
		return DrawIndexAuto({.vertex_count    = 1,
		                      .instance_count  = 1,
		                      .offset_source   = DrawOffsetSource::IndirectArgs,
		                      .gpu_args        = args,
		                      .gpu_args_count  = count,
		                      .gpu_args_stride = stride});
	return DrawIndex({.index_count     = m_index_buffer_size,
	                  .index_addr      = reinterpret_cast<const void*>(m_index_base_addr),
	                  .instance_count  = 1,
	                  .offset_source   = DrawOffsetSource::IndirectArgs,
	                  .gpu_args        = args,
	                  .gpu_args_count  = count,
	                  .gpu_args_stride = stride});
}

void CommandProcessor::DrawIndexOffset(uint32_t index_offset, uint32_t index_count) {
	uint64_t index_size = 0;
	switch (m_index_type_and_size) {
		case 0: index_size = 2; break;
		case 1: index_size = 4; break;
		case 2: index_size = 1; break;
		default: EXIT("unknown index_type_and_size: %u\n", m_index_type_and_size);
	}

	auto* index_addr = reinterpret_cast<const void*>(
	    m_index_base_addr + static_cast<uint64_t>(index_offset) * index_size);

	DrawIndex({.index_count = index_count, .index_addr = index_addr});
}

#ifdef KYTY_LOCAL_VULKAN_RECORDING
// KYTY_DECAL_SAFE (on unless 0; des-candle-1111): a blended draw that tests depth without writing it and is not an
// equal test (decals and mesh decals over the G-buffer: the wax runs and splashes under candle groups, blood, dirt;
// forward translucent meshes) is drawn by the normal path, never from a native XPR record, a table draw or a
// continued table run. Those paths key a draw by its pair, its draw state and its n-th use in the frame and patch only
// its data words; a decal pass draws many small objects of one pair in an order that changes from frame to frame, so a
// record could be replayed for another object or another blend state, and a whole decal came and went on a still
// camera (TAA then showed it half transparent). The normal path evaluates every draw from its registers and memory.
// The G-buffer itself (depth writes or an equal test) and everything without blending keep the fast paths.
static bool DecalSafeOn() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_DECAL_SAFE");
		const bool  set   = value == nullptr || value[0] != '0';
		std::printf("Decal draws: KYTY_DECAL_SAFE=%d: blended draws that test depth without writing it (decals, wax, "
		            "translucent meshes) %s\n",
		            set ? 1 : 0, set ? "take the normal path (no native XPR record, table draw or continued run)"
		                         : "may take the native XPR / table paths (as before)");
		std::fflush(stdout);
		return set;
	}();
	return on;
}

static bool BlendedDraw(const HW::Context& ctx) {
	const uint32_t mask = ctx.GetRenderTargetMask();
	for (uint32_t slot = 0; slot < 8; ++slot) {
		if (((mask >> (slot * 4u)) & 0xfu) == 0) continue;
		const auto& target = ctx.GetRenderTarget(slot);
		if (target.base.addr == 0 || target.info.blend_bypass) continue;
		if (ctx.GetBlendControl(slot).enable) return true;
	}
	return false;
}

static bool DecalLikeDraw(const HW::Context& ctx) {
	const auto& depth = ctx.GetDepthControl();
	if (!depth.z_enable || depth.z_write_enable || depth.zfunc == static_cast<uint8_t>(vk::CompareOp::eEqual) ||
	    depth.zfunc == static_cast<uint8_t>(vk::CompareOp::eAlways))
		return false;
	const uint32_t mask = ctx.GetRenderTargetMask();
	for (uint32_t slot = 0; slot < 8; ++slot) {
		if (((mask >> (slot * 4u)) & 0xfu) == 0) continue;
		const auto& target = ctx.GetRenderTarget(slot);
		if (target.base.addr == 0 || target.info.blend_bypass) continue;
		if (ctx.GetBlendControl(slot).enable) return true;
	}
	return false;
}

// The normal path takes the draw (KYTY_DECAL_SAFE): counted, the first ones and then every power of two printed.
// (decal-tabla, KYTY_DECAL_TABLA, on by default) A decal-like draw goes to the table only instead (`table_only` set:
// the caller holds a DecalTabla::Scope; NativeXprTry evaluates its whole state and never uses a native record).
static bool DecalTakesNormalPath(const HW::Context& ctx, bool* table_only = nullptr) {
	if (table_only != nullptr) *table_only = false;
	if (!DecalSafeOn() || !DecalLikeDraw(ctx)) return false;
	if (table_only != nullptr && DecalTabla::On()) {
		*table_only = true;
		return false;
	}
	NormalWhy::t_why = NormalWhy::Decal; // (vg1)
	static std::atomic<uint64_t> routed {0};
	const uint64_t               n = routed.fetch_add(1, std::memory_order_relaxed) + 1;
	if (n <= 2 || (n & (n - 1)) == 0) {
		const auto& depth = ctx.GetDepthControl();
		std::printf("Decal draws: %llu drawn by the normal path (KYTY_DECAL_SAFE; last: depth func %u, targets mask "
		            "0x%08x, blend CB0 %d; KYTY_DECAL_SAFE=0: as before)\n",
		            static_cast<unsigned long long>(n), static_cast<unsigned>(depth.zfunc), ctx.GetRenderTargetMask(),
		            ctx.GetBlendControl(0).enable ? 1 : 0);
		std::fflush(stdout);
	}
	return true;
}
// (int-weave2-b3, docs §46) Lector: la draw como la serie se la pasaria a NativeXprTry, con las MISMAS condiciones que // [MT-WEAVE]
// TryNativeDirectDraw (DRAW_INDEX_2 / OFFSET_2), TryNativeXprDraws (DRAW_INDEX_INDIRECT, una) y TryNativeMultiDraw (MULTI con // [MT-WEAVE]
// la cuenta en el paquete); un decal (KYTY_DECAL_SAFE) o cualquier otra forma: forma 0 (la hace la serie). Los modos del hilo // [MT-WEAVE]
// de render (captura, escena nativa) los mira la serie al saltar. // [MT-WEAVE]
static void FotoMtWeaveDrawW(const uint32_t* packet, const Mt::Foto::Estado& e, Mt::WeaveKyty::DrawW& dw) { // [MT-WEAVE]
	dw = {}; // [MT-WEAVE]
	if (FrameCapture::Active() || SkipShader::g_any.load(std::memory_order_relaxed) || XprCapture::Enabled() || Render1::On() || // [MT-WEAVE]
	    e.index_type_and_size > 1 || e.ucfg.GetPrimType() != Prospero::PrimitiveType::kTriList || (DecalSafeOn() && DecalLikeDraw(e.ctx))) // [MT-WEAVE]
		return; // [MT-WEAVE]
	const uint64_t element = e.index_type_and_size == 0 ? 2 : 4; // [MT-WEAVE]
	dw.tipo                = static_cast<uint8_t>(e.index_type_and_size); // [MT-WEAVE]
	const uint32_t* q      = packet; // [MT-WEAVE]
	if (q[0] == 0xc0042700u || q[0] == 0xc0033500u) { // [MT-WEAVE] (TryNativeDirectDraw)
		uint64_t address = 0; // [MT-WEAVE]
		uint32_t count   = 0; // [MT-WEAVE]
		if (q[0] == 0xc0042700u) { // [MT-WEAVE]
			address = q[2] | (uint64_t {q[3]} << 32u), count = q[4]; // [MT-WEAVE]
			if (count > q[1] || (q[5] & ~0x20u) != 0) return; // [MT-WEAVE]
		} else { // [MT-WEAVE]
			if (e.index_base_addr == 0) return; // [MT-WEAVE]
			address = e.index_base_addr + uint64_t {q[2]} * element, count = q[3]; // [MT-WEAVE]
			if (count > q[1] || (q[4] & ~0x20u) != 0) return; // [MT-WEAVE]
		} // [MT-WEAVE]
		if (count == 0 || address == 0 || address % element != 0) return; // [MT-WEAVE]
		dw.forma = 1, dw.indices = address, dw.cuenta = count, dw.instancias = e.num_instances, dw.bytes_indices = uint64_t {count} * element; // [MT-WEAVE]
		return; // [MT-WEAVE]
	} // [MT-WEAVE]
	if (e.index_base_addr == 0 || e.index_buffer_size == 0 || e.draw_indirect_args_base_addr == 0) return; // [MT-WEAVE]
	if (q[0] == 0xc0032500u) { // [MT-WEAVE] (TryNativeXprDraws, una sola; la serie junta las seguidas en una llamada: lo mismo en la GPU)
		if ((q[4] & ~0x20u) != 2u) return; // [MT-WEAVE]
		dw.n_args = 1, dw.args[0] = e.draw_indirect_args_base_addr + q[1]; // [MT-WEAVE]
	} else if (q[0] == 0xc0083800u) { // [MT-WEAVE] (TryNativeMultiDraw)
		if (((q[4] >> 30u) & 1u) != 0 || q[5] == 0 || q[5] > 64 || q[8] != sizeof(DrawIndexedIndirectArgs) || (q[9] & ~0x20u) != 2u) return; // [MT-WEAVE]
		dw.n_args = q[5]; // [MT-WEAVE]
		for (uint32_t i = 0; i < dw.n_args; ++i) dw.args[i] = e.draw_indirect_args_base_addr + q[1] + uint64_t {i} * sizeof(DrawIndexedIndirectArgs); // [MT-WEAVE]
	} else { // [MT-WEAVE]
		return; // [MT-WEAVE]
	} // [MT-WEAVE]
	dw.forma = 2, dw.indices = e.index_base_addr, dw.bytes_indices = uint64_t {e.index_buffer_size} * element; // [MT-WEAVE]
} // [MT-WEAVE]

// (int-traslado-worker) Decodificadores de las draws del weave, de DevList1454/KytyPS5-DSW (GPL-2-only),
// graphicsRun.cpp: NativeXprDrawsArgs / NativeMultiDrawArgs / NativeDirectDrawArgs. // [MT-WEAVE]
bool CommandProcessor::NativeXprDrawsArgs(std::span<const uint32_t> packets, NativeDrawArgs& args) const { // [MT-WEAVE]
	static_assert(NativeDrawArgs::MaxDraws == 64); // [MT-WEAVE]
	if (packets.size() < 5 || (packets[4] & ~0x20u) != 2u || m_index_type_and_size > 1 || !m_index_base_addr || // [MT-WEAVE]
	    !m_index_buffer_size || !m_draw_indirect_args_base_addr || // [MT-WEAVE]
	    m_ucfg.GetPrimType() != Prospero::PrimitiveType::kTriList) // [MT-WEAVE]
		return false; // [MT-WEAVE]
	// A run: consecutive packets that differ only in the argument offset draw
	// the same object (no register write between them).
	uint32_t count = 1; // [MT-WEAVE]
	while (count < NativeDrawArgs::MaxDraws && (count + 1u) * 5u <= packets.size()) { // [MT-WEAVE]
		const auto* next = packets.data() + count * 5u; // [MT-WEAVE]
		if (next[0] != 0xc0032500u || next[2] != packets[2] || next[3] != packets[3] || // [MT-WEAVE]
		    next[4] != packets[4]) // [MT-WEAVE]
			break; // [MT-WEAVE]
		++count; // [MT-WEAVE]
	} // [MT-WEAVE]
	for (uint32_t i = 0; i < count; ++i) args.commands[i] = m_draw_indirect_args_base_addr + packets[i * 5u + 1u]; // [MT-WEAVE]
	const uint64_t element = m_index_type_and_size == 0 ? 2 : 4; // [MT-WEAVE]
	args.count             = count; // [MT-WEAVE]
	args.index_base        = m_index_base_addr; // [MT-WEAVE]
	args.index_bytes       = uint64_t {m_index_buffer_size} * element; // [MT-WEAVE]
	args.index_type        = m_index_type_and_size == 0 ? vk::IndexType::eUint16 : vk::IndexType::eUint32; // [MT-WEAVE]
	args.is_direct         = false; // [MT-WEAVE]
	args.dwords            = count * 5u; // [MT-WEAVE]
	return true; // [MT-WEAVE]
} // [MT-WEAVE]

bool CommandProcessor::NativeMultiDrawArgs(std::span<const uint32_t> packet, NativeDrawArgs& args) const { // [MT-WEAVE]
	// What CpOpDrawIndirectMulti takes, of a count the packet holds (not read from memory), the arguments one after
	// another: the draws of as many DRAW_INDEX_INDIRECT (TryNativeXprDraws).
	if (packet.size() < 10 || ((packet[4] >> 30u) & 1u) != 0 || packet[5] == 0 || // [MT-WEAVE]
	    packet[5] > NativeDrawArgs::MaxDraws || packet[8] != sizeof(DrawIndexedIndirectArgs) || // [MT-WEAVE]
	    (packet[9] & ~0x20u) != 2u || m_index_type_and_size > 1 || !m_index_base_addr || !m_index_buffer_size || // [MT-WEAVE]
	    !m_draw_indirect_args_base_addr || m_ucfg.GetPrimType() != Prospero::PrimitiveType::kTriList) // [MT-WEAVE]
		return false; // [MT-WEAVE]
	const uint32_t count = packet[5]; // [MT-WEAVE]
	for (uint32_t i = 0; i < count; ++i) // [MT-WEAVE]
		args.commands[i] = m_draw_indirect_args_base_addr + packet[1] + uint64_t {i} * sizeof(DrawIndexedIndirectArgs); // [MT-WEAVE]
	const uint64_t element = m_index_type_and_size == 0 ? 2 : 4; // [MT-WEAVE]
	args.count             = count; // [MT-WEAVE]
	args.index_base        = m_index_base_addr; // [MT-WEAVE]
	args.index_bytes       = uint64_t {m_index_buffer_size} * element; // [MT-WEAVE]
	args.index_type        = m_index_type_and_size == 0 ? vk::IndexType::eUint16 : vk::IndexType::eUint32; // [MT-WEAVE]
	args.is_direct         = false; // [MT-WEAVE]
	args.dwords            = 10; // [MT-WEAVE]
	return true; // [MT-WEAVE]
} // [MT-WEAVE]

bool CommandProcessor::NativeDirectDrawArgs(std::span<const uint32_t> packet, NativeDrawArgs& args) const { // [MT-WEAVE]
	if (m_index_type_and_size > 1 || m_ucfg.GetPrimType() != Prospero::PrimitiveType::kTriList) return false; // [MT-WEAVE]
	// What CpOpDrawIndex / CpOpDrawIndexOffset accept (anything else takes them).
	const uint64_t element = m_index_type_and_size == 0 ? 2 : 4; // [MT-WEAVE]
	uint64_t       index_address = 0; // [MT-WEAVE]
	uint32_t       index_count = 0, size = 0; // [MT-WEAVE]
	if (packet.size() >= 6 && packet[0] == 0xc0042700u) { // [MT-WEAVE]
		index_address = packet[2] | (uint64_t {packet[3]} << 32u); // [MT-WEAVE]
		index_count   = packet[4]; // [MT-WEAVE]
		size          = 6; // [MT-WEAVE]
		if (index_count > packet[1] || (packet[5] & ~0x20u) != 0) return false; // [MT-WEAVE]
	} else if (packet.size() >= 5 && packet[0] == 0xc0033500u && m_index_base_addr != 0) { // [MT-WEAVE]
		index_address = m_index_base_addr + uint64_t {packet[2]} * element; // [MT-WEAVE]
		index_count   = packet[3]; // [MT-WEAVE]
		size          = 5; // [MT-WEAVE]
		if (index_count > packet[1] || (packet[4] & ~0x20u) != 0) return false; // [MT-WEAVE]
	} else { // [MT-WEAVE]
		return false; // [MT-WEAVE]
	} // [MT-WEAVE]
	// A zero-sized draw draws nothing on the normal path either (it returns first).
	if (index_count == 0 || index_address == 0 || index_address % element != 0) return false; // [MT-WEAVE]
	args.count       = 0; // [MT-WEAVE]
	args.index_base  = index_address; // [MT-WEAVE]
	args.index_bytes = uint64_t {index_count} * element; // [MT-WEAVE]
	args.index_type  = m_index_type_and_size == 0 ? vk::IndexType::eUint16 : vk::IndexType::eUint32; // [MT-WEAVE]
	args.is_direct   = true; // [MT-WEAVE]
	args.direct      = {index_address, index_count, m_num_instances}; // [MT-WEAVE]
	args.dwords      = size; // [MT-WEAVE]
	return true; // [MT-WEAVE]
} // [MT-WEAVE]

#endif // KYTY_LOCAL_VULKAN_RECORDING

// (parpadeo2, KYTY_PARPADEO; local/parpadeo.h) An indexed indirect draw run about to be drawn (`args` its argument
// addresses): what its arguments and indices are at this point. Not a speculation's (the callers check).
void CommandProcessor::ParpadeoNoteDraws(std::span<const uint64_t> args, uint64_t index_bytes, uint32_t path) {
	if (!GetScheduler().Active()) return;
	Parpadeo::OnDraws(GetGpuResources().GetBufferCache(), CurrentBuffer(), GetScheduler(), m_renderer.GetMutex(),
	                  m_draw_indirect_args_base_addr, args, sizeof(DrawIndexedIndirectArgs), m_index_base_addr, index_bytes,
	                  static_cast<Parpadeo::Path>(path));
}

// (12-12 censo-xpr, KYTY_SOMBRAS_XPR_CENSO=1: local/censo-sombras-xpr.h) Un DRAW_INDEX_INDIRECT (hilo de render, sin
// especulacion): si es de una cascada, su par VS/PS, args CPU/GPU, el sello por rango (1 de cada 8 paquetes) y el inicio
// del tramo del emulador. No cambia nada del draw: las lecturas son de la RAM del juego y las fijaciones se sueltan aqui.
void CommandProcessor::CensoXprPaquete(const uint32_t* packet) {
	namespace C = CensoSombrasXpr;
	C::Estado&     e  = C::E();
	C::Paso(); // (lo pendiente del anterior, si el recorrido no paso por el principio del bucle)
	const uint64_t t0 = __rdtsc();
	C::Informe();
	const auto& db = m_ctx.GetDepthRenderTarget();
	const auto& dv = m_ctx.GetDepthDepthView();
	int         c  = C::CascadaDe(db.z_read_base_addr, dv.slice_start);
	if (c < 0) {
		if (C::HayPublicadas() || SombrasCascadas::t_state.cur < 0 || SombrasCascadas::t_state.cur > 3) {
			if (!C::HayPublicadas()) ++e.sin_cascada_pub;
			return;
		}
		c = SombrasCascadas::t_state.cur;
		++e.por_tramo;
	}
	const auto prog_hash = [&](uint64_t addr) -> std::pair<uint64_t, uint32_t> {
		if (addr == 0) return {0, 0};
		auto it = e.prog.find(addr);
		if (it != e.prog.end()) return it->second;
		uint64_t h  = 0;
		uint32_t dw = 0;
		if (!RenderNativo::ProgramHash(addr, h, dw)) h = 1, dw = 0;
		e.prog.emplace(addr, std::make_pair(h, dw));
		return {h, dw};
	};
	const auto& vs   = m_sh_ctx.GetVs();
	const auto  vh   = prog_hash(vs.es_regs.data_addr);
	const auto  ph   = prog_hash(m_sh_ctx.GetPs().ps_regs.data_addr);
	const bool  vgd  = C::VsGd(vh.first);
	const bool  pgd  = ph.first == 0 || SombrasPurasPsGd(ph.first, ph.second);
	const uint64_t k = vh.first ^ (ph.first << 1u | ph.first >> 63u);
	C::Par&        p = e.pares[k];
	if (p.paquetes == 0) e.claves[k] = {vh.first, ph.first}, p.vs_gd = vgd, p.ps_gd = pgd;
	++p.paquetes;
	++e.paq;
	++e.cas_paq[c];
	auto&          cache = GetGpuResources().GetBufferCache();
	const uint64_t args  = m_draw_indirect_args_base_addr + packet[1];
	if (m_draw_indirect_args_base_addr == 0 || (args & 3u) != 0 || !GetGpuResources().IsMapped(args, 20)) {
		++e.args_ilegibles;
	} else if (cache.HasGpuDirtyBytes(args, 20)) {
		++e.args_gpu;
	} else {
		++e.args_cpu;
	}
	if ((++e.muestra & 7u) == 0) { // (sello por rango: args, indices, vertices, instancia)
		uint64_t rb[4] {}, rn[4] {};
		rb[0] = args, rn[0] = 20;
		rb[1] = m_index_base_addr;
		rn[1] = uint64_t {m_index_buffer_size} * (m_index_type_and_size == 1 ? 4u : m_index_type_and_size == 2 ? 1u : 2u);
		const uint64_t lista = (uint64_t {vs.gs_user_sgpr.value[0]} | uint64_t {vs.gs_user_sgpr.value[1]} << 32u) & 0xffffffffffffull;
		uint64_t       l[3] {};
		if (lista != 0 && RenderNativo::Lee(lista, l, sizeof(l))) {
			const auto vsharp = [&](uint64_t at, uint64_t& b, uint64_t& n) {
				uint32_t v[4] {};
				if (at == 0 || !RenderNativo::Lee(at, v, sizeof(v))) return;
				const uint64_t base   = v[0] | uint64_t {v[1] & 0xffffu} << 32u;
				const uint32_t stride = (v[1] >> 16u) & 0x3fffu;
				b = base, n = stride != 0 ? uint64_t {stride} * v[2] : v[2];
			};
			vsharp(l[0] & 0xffffffffffffull ? (l[0] & 0xffffffffffffull) + 0x10 : 0, rb[2], rn[2]);
			vsharp(l[2] & 0xffffffffffffull ? (l[2] & 0xffffffffffffull) + (vh.first == 0xbdce6da36e0d4c87ull ? 0x30 : 0x10) : 0, rb[3], rn[3]);
		}
		++e.sello_n;
		for (int r = 0; r < 4; ++r) {
			if (rb[r] == 0 || rn[r] == 0) {
				++e.sello_falta[r];
				continue;
			}
			uint64_t       buf = 0, off = 0, bda = 0;
			const uint64_t s0  = __rdtsc();
			const bool     ok  = PielPuraResolverCacheBda(rb[r], rn[r], &buf, &off, &bda, true);
			e.sello_t[r] += __rdtsc() - s0;
			if (ok) {
				++e.sello_ok[r];
				if (bda != 0) ++e.sello_bda[r];
				PielSombras::Soltar(buf); // (la fijacion que hizo el resolutor: el censo no se queda nada)
			}
		}
	}
	e.draws_paq = 1;
	const uint64_t t1 = __rdtsc();
	e.censo_t += t1 - t0;
	e.t0 = t1; // (desde aqui hasta el siguiente paso del recorrido: el emulador; Tanda() pone los draws de la tanda)
	// los draws se suman al cerrar (Paso): por par / cascada con los del paquete
	e.pend_par = &p, e.pend_c = c, e.pend_vgd = vgd, e.pend_pgd = pgd;
}

// (censo-dcb0, local/censo-pm4.h Dcb0) The scope of a draw of DCB#0 a150fa: color target 0, depth, VS / PS.
void CommandProcessor::CensoDcb0Draw() {
	CensoPm4::Dcb0::Draw(m_ctx.GetRenderTarget(0).base.addr, m_ctx.GetDepthRenderTarget().z_write_base_addr,
	                     m_sh_ctx.GetVs().es_regs.data_addr, m_sh_ctx.GetPs().ps_regs.data_addr);
}

uint32_t CommandProcessor::TryNativeXprDraws(std::span<const uint32_t> packets, bool clean) {
	LiveCensus::Scope census(LiveCensus::NativeXpr, 0);
	TrustedDepth::ClassClock class_clock(0); // (trust1, KYTY_RENDER_STATS: us per call by class)
	LiveTrace::MarkAfter gpu_mark {[&] { return GetScheduler().Current().RawHandle(); }, LiveTrace::MarkNativeXpr,
	                               m_sh_ctx.GetPs().ps_regs.data_addr};
	LiveCounters::g_last_dispatch_shader = 0;
	SyncStats::g_shader = 0;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	CensoNativo::SScope censo_sombras(CensoNativo::On() && SombrasCascadas::t_state.cur >= 0); // (censo-nativo)
	auto& executor = m_renderer.GetRenderExecutor();
	if (Gancho2::Mode() != 0) Gancho2::Note(Gancho2::RCalls);
	if ((FrameCapture::Active() || SkipShader::g_any.load(std::memory_order_relaxed) || RnEscena::t_pase != nullptr)) { // a recorded frame sees every draw on the normal path
		Spec::Refuse("draw: captura");
		executor.NativeXprForgetState();
		if (Gancho2::Mode() != 0) Gancho2::Note(Gancho2::RExitEarly);
		return 0;
	}
	bool decal_table = false;
	if (DecalTakesNormalPath(m_ctx, &decal_table)) {
		Spec::Refuse("draw: decal");
		executor.NativeXprForgetState();
		if (Gancho2::Mode() != 0) Gancho2::Note(Gancho2::RExitEarly);
		return 0;
	}
	// (decal-tabla) A decal: the table only, its state evaluated (not clean: no continued run), no gap runs.
	const DecalTabla::Scope decal_scope(decal_table);
	if (decal_table) {
		clean = false;
		executor.NativeXprForgetState();
	}
	if (packets.size() < 5 || (packets[4] & ~0x20u) != 2u || m_index_type_and_size > 1 ||
	    !m_index_base_addr || !m_index_buffer_size || !m_draw_indirect_args_base_addr ||
	    m_ucfg.GetPrimType() != Prospero::PrimitiveType::kTriList) {
		// The cached draw-state key covers only draws the native path saw.
		Spec::Refuse("draw: forma");
		executor.NativeXprForgetState();
		if (Gancho2::Mode() != 0) Gancho2::Note(Gancho2::RExitEarly);
		return 0;
	}
	// A run: consecutive packets that differ only in the argument offset draw
	// the same object (no register write between them).
	constexpr uint32_t max_draws = 64;
	uint32_t           count     = 1;
	std::array<uint64_t, max_draws> commands; // the first `count` are written, only they are read
	commands[0]       = m_draw_indirect_args_base_addr + packets[1];
	// (render1 F3) Each draw's packet (the run's other draws are paired before it is drawn).
	std::array<const uint32_t*, max_draws> draw_packets;
	draw_packets[0] = packets.data();
	uint32_t consumed = 5; // dwords the run takes
	uint32_t gap_draws = 0, gap_skipped = 0; // (gancho2, counted when the run is drawn)
	// (gancho2, KYTY_GANCHO2; local/gancho2.h) Also over a gap that rewrites what the registers hold (the game's binder
	// re-emits the user data before every draw, ad8bc0 -> 1d10840): fillers, the game's user-data markers (NOP R_ZERO
	// "hu", ids 0 / 4 / 0xd) and SET_SH_REG packets. A user-data SGPR is compared with the command processor's own
	// (value, the type the write would store - the marker then -, count); another SH register with the draw state
	// observer's shadow. The marker must end as it was. Not in a speculation, a state pass, a stop, a capture.
	using G2         = Gancho2::Reason;
	const auto mode2 = Gancho2::Mode();
	bool       gap_runs = false;
	if (mode2 != 0) {
		G2 off = G2::Reasons;
		if (!Gancho2::Active()) off = G2::ROffWindow;
		else if (Spec::Current() != nullptr) off = G2::ROffSpec;
		else if (m_state_only) off = G2::ROffState;
		else if (m_chunk_every != 0) off = G2::ROffChunk;
		else if (m_stop_at != nullptr) off = G2::ROffStop;
		else if (XprCapture::Enabled()) off = G2::ROffCapture;
		if (off != G2::Reasons) Gancho2::Note(off);
		gap_runs = off == G2::Reasons && !decal_table;
	}
	const auto same_draw = [&](const uint32_t* next) {
		return next[0] == 0xc0032500u && next[2] == packets[2] && next[3] == packets[3] && next[4] == packets[4];
	};
	// The user-data SGPRs of SH register `offset` (null: another register).
	const auto user_sgprs = [&](uint32_t offset, uint32_t& slot) -> const HW::UserSgprInfo* {
		if (offset >= Pm4::SPI_SHADER_USER_DATA_PS_0 && offset < Pm4::SPI_SHADER_USER_DATA_PS_0 + 32u) {
			slot = offset - Pm4::SPI_SHADER_USER_DATA_PS_0;
			return &m_sh_ctx.GetPs().ps_user_sgpr;
		}
		if (offset >= Pm4::SPI_SHADER_USER_DATA_GS_0 && offset < Pm4::SPI_SHADER_USER_DATA_GS_0 + 32u) {
			slot = offset - Pm4::SPI_SHADER_USER_DATA_GS_0;
			return &m_sh_ctx.GetVs().gs_user_sgpr;
		}
		if (offset >= Pm4::SPI_SHADER_USER_DATA_HS_0 && offset < Pm4::SPI_SHADER_USER_DATA_HS_0 + 32u) {
			slot = offset - Pm4::SPI_SHADER_USER_DATA_HS_0;
			return &m_sh_ctx.GetVs().hs_user_sgpr;
		}
		return nullptr;
	};
	G2 end = G2::REndMax;
	// (port2) Runs go on over the empty markers of KYTY_PORT2 (not with render1: its observers count 5 dwords a draw).
	const bool port2_runs = Port2::Mode() != 0 && !Render1::On();
	while (count < max_draws) {
		if (consumed + 5u > packets.size()) {
			end = G2::REndBuffer;
			break;
		}
		const auto* next = packets.data() + consumed;
		// (port2) An empty marker of the emulator's Agc between two draws of the run (a plain NOP): taken with them.
		if (port2_runs && consumed + Port2::MarkerDw + 5u <= packets.size() &&
		    Port2::IsEmptyMarker(next, packets.size() - consumed) && same_draw(next + Port2::MarkerDw)) {
			draw_packets[count] = next + Port2::MarkerDw;
			commands[count++]   = m_draw_indirect_args_base_addr + next[Port2::MarkerDw + 1u];
			consumed += Port2::MarkerDw + 5u;
			continue;
		}
		if (same_draw(next)) {
			draw_packets[count] = next;
			commands[count++]   = m_draw_indirect_args_base_addr + next[1];
			consumed += 5u;
			continue;
		}
		if (!gap_runs) {
			end = G2::Reasons;
			break;
		}
		uint32_t at = consumed, gap_packets = 0;
		auto     marker = m_user_data_marker;
		G2       why    = G2::Reasons; // (Reasons: the gap is a no-op so far)
		while (at < packets.size() && why == G2::Reasons) {
			const uint32_t header = packets[at];
			if (header == 0x80000000u) {
				++at;
				++gap_packets;
				continue;
			}
			const uint32_t op = (header >> 8u) & 0xffu;
			if ((header >> 30u) != 3u || (header & 1u) != 0) break;
			const uint32_t len = KYTY_PM4_LEN(header);
			if (len < 2u || len > packets.size() - at) {
				why = G2::RBadSh;
				break;
			}
			if (op == Pm4::IT_NOP && header != DsLinearCopyHook::Header && KYTY_PM4_R(header) == Pm4::R_ZERO &&
			    (packets[at + 1u] & 0xffff0000u) == 0x68750000u) {
				const uint32_t id = packets[at + 1u] & 0xfffu;
				if (id == 0x4u) marker = HW::UserSgprType::Vsharp;
				else if (id == 0xdu) marker = HW::UserSgprType::Region;
				else if (id != 0x0u) {
					++Gancho2::g_end_packet[512];
					why = G2::REndPacket;
					break;
				}
				at += len;
				++gap_packets;
				continue;
			}
			if (op != Pm4::IT_SET_SH_REG) break;
			const uint32_t offset = packets[at + 1u], values = len - 2u;
			if (values == 0 || offset == Pm4::SH_NOP || offset >= Pm4::SH_NUM || values > Pm4::SH_NUM - offset) {
				why = G2::RBadSh;
				break;
			}
			uint32_t    slot = 0;
			const auto* ud   = user_sgprs(offset, slot);
			if (ud != nullptr) {
				if (slot + values > 32u) {
					why = G2::RBadSh;
					break;
				}
				for (uint32_t i = 0; i < values && why == G2::Reasons; ++i) {
					const uint32_t v = packets[at + 2u + i];
					if (ud->value[slot + i] != v) why = G2::RDiffUdValue;
					else if (ud->type[slot + i] != marker) why = G2::RDiffUdType;
					else if (slot + i + 1u > ud->count) why = G2::RDiffUdCount;
					if (why != G2::Reasons) ++Gancho2::g_diff_offset[offset + i];
				}
				marker = HW::UserSgprType::Unknown; // (the user-data handlers clear it after the packet)
			} else {
				for (uint32_t i = 0; i < values && why == G2::Reasons; ++i)
					if (!DrawStateObserver::ShHolds(offset + i, packets[at + 2u + i])) {
						why = G2::RDiffOther;
						++Gancho2::g_diff_offset[offset + i];
					}
			}
			if (why != G2::Reasons) break;
			at += len;
			++gap_packets;
		}
		if (why == G2::Reasons) {
			if (at + 5u > packets.size()) {
				why = G2::REndBuffer;
			} else if (!same_draw(packets.data() + at)) {
				const uint32_t header = packets[at];
				const uint32_t op     = (header >> 8u) & 0xffu;
				if (at != consumed && op == Pm4::IT_DRAW_INDEX_INDIRECT) {
					why = G2::RNoDraw;
				} else {
					why = G2::REndPacket;
					++Gancho2::g_end_packet[op == Pm4::IT_NOP ? 256u + (KYTY_PM4_R(header) & 0xffu) : op];
				}
			} else if (marker != m_user_data_marker) {
				why = G2::RMarkerEnd;
			}
		}
		if (why == G2::Reasons && mode2 == 2) {
			// (2) The gap through its handlers: the register files and the marker must not change.
			const size_t         sizes[3] = {sizeof(HW::Context), sizeof(HW::Shader), sizeof(HW::UserConfig)};
			uint8_t* const       files[3] = {reinterpret_cast<uint8_t*>(&m_ctx), reinterpret_cast<uint8_t*>(&m_sh_ctx),
			                                 reinterpret_cast<uint8_t*>(&m_ucfg)};
			std::vector<uint8_t> before[3];
			for (int o = 0; o < 3; ++o) before[o].assign(files[o], files[o] + sizes[o]);
			const auto marker_before = m_user_data_marker;
			for (uint32_t g = consumed; g < at;) {
				const uint32_t header = packets[g];
				if (header == 0x80000000u) {
					++g;
					continue;
				}
				const auto rest = static_cast<uint32_t>(packets.size() - g);
				g += g_cp_op_func[(header >> 8u) & 0xffu](*this, header & ~1u, packets.data() + g + 1, rest, rest) + 1u;
			}
			bool same = m_user_data_marker == marker_before;
			for (int o = 0; o < 3; ++o)
				if (std::memcmp(files[o], before[o].data(), sizes[o]) != 0) {
					same = false;
					if (Gancho2::g_discrepancias++ < 8)
						std::printf("[gancho2] DISCREPANCIA gap of %u packets before draw %u: register file %d changed\n",
						            gap_packets, count, o);
				}
			if (!same) {
				for (int o = 0; o < 3; ++o) std::memcpy(files[o], before[o].data(), sizes[o]);
				m_user_data_marker = marker_before;
				why                = G2::RDiscrepancy;
			}
		}
		if (why != G2::Reasons) {
			end = why;
			break;
		}
		draw_packets[count] = packets.data() + at;
		commands[count++]   = m_draw_indirect_args_base_addr + packets[at + 1u];
		consumed            = at + 5u;
		++gap_draws;
		gap_skipped += gap_packets;
	}
	if (end != G2::Reasons && gap_runs) Gancho2::Note(end);
	Gancho2::t_last_draws = count;
	const auto drawn = [&] {
		Gancho2::g_draws += gap_draws;
		Gancho2::g_packets += gap_skipped;
		Gancho2::g_reason[G2::RGapsTaken] += gap_draws;
		censo_sombras.Dibujado(count); // (censo-nativo)
		return consumed;
	};
	CheckBuffer();
	censo_sombras.Emite(); // (censo-nativo: lo de antes, registro de estado; lo de despues, emision)
	const uint64_t element = m_index_type_and_size == 0 ? 2 : 4;
	if (Parpadeo::On() && Spec::Current() == nullptr) // (parpadeo2)
		ParpadeoNoteDraws({commands.data(), count}, uint64_t {m_index_buffer_size} * element, Parpadeo::PathNative);
	// (render1 F3, KYTY_RENDER1=3) A paired p0/p1 depth draw: its run's other draws paired now (in both windows, so the
	// two sides pay the same probe), then, in an "on" window, drawn ONLY the native way when every draw of the run is a
	// p0/p1 depth draw and the native way takes it (render1-native.inc Render1Draw); otherwise the normal path below.
	if (Render1::Mode() == 3 && Render1::t_current.native && Spec::Current() == nullptr && !m_state_only) {
		bool all = true;
		if (count > 1) Render1::t_step_draws += Render1ObservePackets(m_ctx, draw_packets.data() + 1, count - 1, all);
		Render1::t_current.rest_observed = true;
		if (Render1::t_current.f3_on) {
			if (!all) {
				Render1::F3Note(Render1::FRunMixed, count);
				Render1::t_current.f3_noted = true;
			} else if (executor.Render1Draw(CurrentBuffer(), clean, {commands.data(), count}, m_index_base_addr,
			                                uint64_t {m_index_buffer_size} * element,
			                                m_index_type_and_size == 0 ? vk::IndexType::eUint16 : vk::IndexType::eUint32)) {
				return drawn();
			}
		}
	}
	if (clean && executor.TableContinue(CurrentBuffer(), {commands.data(), count}, m_index_base_addr,
	                                    uint64_t {m_index_buffer_size} * element,
	                                    m_index_type_and_size == 0 ? vk::IndexType::eUint16 : vk::IndexType::eUint32,
	                                    nullptr))
		return drawn();
	// On refusal NativeXprTry has asked the normal path to store when that helps.
	if (!executor.NativeXprTry(CurrentBuffer(), clean, {commands.data(), count}, m_index_base_addr,
	                           uint64_t {m_index_buffer_size} * element,
	                           m_index_type_and_size == 0 ? vk::IndexType::eUint16 : vk::IndexType::eUint32)) {
		if (gap_draws != 0) Gancho2::Note(G2::RRefusedRun);
		return 0;
	}
	return drawn();
#else
	(void)packets;
	(void)clean;
	return 0;
#endif
}

uint32_t CommandProcessor::TryNativeMultiDraw(std::span<const uint32_t> packet) {
	LiveCensus::Scope census(LiveCensus::NativeXpr, 0);
	TrustedDepth::ClassClock class_clock(0); // (trust1, KYTY_RENDER_STATS: us per call by class)
	LiveTrace::MarkAfter gpu_mark {[&] { return GetScheduler().Current().RawHandle(); }, LiveTrace::MarkNativeXpr,
	                               m_sh_ctx.GetPs().ps_regs.data_addr};
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	auto&      executor = m_renderer.GetRenderExecutor();
	const auto skip     = [&] {
		executor.NativeXprForgetState();
		return 0u;
	};
	// What CpOpDrawIndirectMulti takes, of a count the packet holds (not read from memory), the arguments one after
	// another: the draws of as many DRAW_INDEX_INDIRECT (TryNativeXprDraws).
	constexpr uint32_t max_draws = 64;
	if ((FrameCapture::Active() || SkipShader::g_any.load(std::memory_order_relaxed) || RnEscena::t_pase != nullptr) || packet.size() < 10 || ((packet[4] >> 30u) & 1u) != 0 || packet[5] == 0 ||
	    packet[5] > max_draws || packet[8] != sizeof(DrawIndexedIndirectArgs) || (packet[9] & ~0x20u) != 2u ||
	    m_index_type_and_size > 1 || !m_index_base_addr || !m_index_buffer_size || !m_draw_indirect_args_base_addr ||
	    m_ucfg.GetPrimType() != Prospero::PrimitiveType::kTriList)
		return skip();
	bool decal_table = false;
	if (DecalTakesNormalPath(m_ctx, &decal_table)) return Spec::Refuse("draw: decal"), skip();
	const DecalTabla::Scope decal_scope(decal_table); // (decal-tabla: the table only, no continued run)
	const uint32_t                  count = packet[5];
	std::array<uint64_t, max_draws> commands; // the first `count` are written, only they are read
	for (uint32_t i = 0; i < count; ++i)
		commands[i] = m_draw_indirect_args_base_addr + packet[1] + uint64_t {i} * sizeof(DrawIndexedIndirectArgs);
	CheckBuffer();
	const uint64_t element    = m_index_type_and_size == 0 ? 2 : 4;
	const auto     index_type = m_index_type_and_size == 0 ? vk::IndexType::eUint16 : vk::IndexType::eUint32;
	if (Parpadeo::On() && Spec::Current() == nullptr) // (parpadeo2)
		ParpadeoNoteDraws({commands.data(), count}, uint64_t {m_index_buffer_size} * element, Parpadeo::PathMulti);
	if (!decal_table && DrawStateObserver::g_shadow.last_clean &&
	    executor.TableContinue(CurrentBuffer(), {commands.data(), count}, m_index_base_addr,
	                           uint64_t {m_index_buffer_size} * element, index_type, nullptr))
		return 10;
	if (!executor.NativeXprTry(CurrentBuffer(), DrawStateObserver::g_shadow.last_clean && !decal_table, {commands.data(), count},
	                           m_index_base_addr, uint64_t {m_index_buffer_size} * element, index_type))
		return 0;
	return 10;
#else
	(void)packet;
	return 0;
#endif
}

uint32_t CommandProcessor::TryNativeDirectDraw(std::span<const uint32_t> packet) {
	LiveCensus::Scope census(LiveCensus::NativeXpr, 1);
	TrustedDepth::ClassClock class_clock(1); // (trust1, KYTY_RENDER_STATS: us per call by class)
	LiveTrace::MarkAfter gpu_mark {[&] { return GetScheduler().Current().RawHandle(); }, LiveTrace::MarkNativeXpr,
	                               m_sh_ctx.GetPs().ps_regs.data_addr};
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	auto& executor = m_renderer.GetRenderExecutor();
	// A draw never tried leaves the cached draw-state key behind: the next clean draw would take it.
	const auto skip = [&] {
		executor.NativeXprForgetState();
		return 0u;
	};
	if ((FrameCapture::Active() || SkipShader::g_any.load(std::memory_order_relaxed) || RnEscena::t_pase != nullptr) || XprCapture::Enabled() || m_index_type_and_size > 1 ||
	    m_ucfg.GetPrimType() != Prospero::PrimitiveType::kTriList)
		return skip();
	bool decal_table = false;
	if (DecalTakesNormalPath(m_ctx, &decal_table)) return Spec::Refuse("draw: decal"), skip();
	const DecalTabla::Scope decal_scope(decal_table); // (decal-tabla: the table only, no continued run)
	// What CpOpDrawIndex / CpOpDrawIndexOffset accept (anything else takes them).
	const uint64_t element = m_index_type_and_size == 0 ? 2 : 4;
	uint64_t       index_address = 0;
	uint32_t       index_count = 0, size = 0;
	if (packet.size() >= 6 && packet[0] == 0xc0042700u) {
		index_address = packet[2] | (uint64_t {packet[3]} << 32u);
		index_count   = packet[4];
		size          = 6;
		if (index_count > packet[1] || (packet[5] & ~0x20u) != 0) return skip();
	} else if (packet.size() >= 5 && packet[0] == 0xc0033500u && m_index_base_addr != 0) {
		index_address = m_index_base_addr + uint64_t {packet[2]} * element;
		index_count   = packet[3];
		size          = 5;
		if (index_count > packet[1] || (packet[4] & ~0x20u) != 0) return skip();
	} else {
		return skip();
	}
	// A zero-sized draw draws nothing on the normal path either (it returns first).
	if (index_count == 0 || index_address == 0 || index_address % element != 0) return skip();
	CheckBuffer();
	const RenderExecutor::NativeXprDirectDraw draw {index_address, index_count, m_num_instances};
	const auto index_type = m_index_type_and_size == 0 ? vk::IndexType::eUint16 : vk::IndexType::eUint32;
	if (!decal_table && DrawStateObserver::g_shadow.last_clean &&
	    executor.TableContinue(CurrentBuffer(), {}, index_address, uint64_t {index_count} * element, index_type, &draw))
		return size;
	if (!executor.NativeXprTry(CurrentBuffer(), DrawStateObserver::g_shadow.last_clean && !decal_table, {}, index_address,
	                           uint64_t {index_count} * element,
	                           m_index_type_and_size == 0 ? vk::IndexType::eUint16 : vk::IndexType::eUint32, &draw))
		return 0;
	return size;
#else
	(void)packet;
	return 0;
#endif
}

uint32_t CommandProcessor::TryNativeAutoDraw(std::span<const uint32_t> packet) {
	LiveCensus::Scope census(LiveCensus::NativeXpr, 2);
	TrustedDepth::ClassClock class_clock(2); // (trust1, KYTY_RENDER_STATS: us per call by class)
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	using Prospero::PrimitiveType;
	// What CpOpDrawIndexAuto accepts and draws (no vertices: nothing), of a type drawn as it is.
	const auto primitive = m_ucfg.GetPrimType();
	if (packet.size() < 3 || packet[0] != 0xc0012d00u || (packet[2] & ~0x22u) != 0 || packet[1] == 0 ||
	    (FrameCapture::Active() || SkipShader::g_any.load(std::memory_order_relaxed) || RnEscena::t_pase != nullptr) || XprCapture::Enabled() ||
	    (primitive != PrimitiveType::kTriList && primitive != PrimitiveType::kTriStrip))
		return 0;
	bool decal_table = false;
	if (DecalTakesNormalPath(m_ctx, &decal_table)) {
		m_renderer.GetRenderExecutor().NativeXprForgetState();
		return 0;
	}
	const DecalTabla::Scope decal_scope(decal_table); // (decal-tabla: the table only; clean is false here already)
	CheckBuffer();
	// KYTY_RENDER_ASPECT: the HUD at its sides of the screen, unstretched (hud-anchor.h); a draw over several of its
	// areas goes the normal way, drawn once for each.
	const auto hud = HudAnchor::Split(HudAnchor::Classify(m_ctx, m_sh_ctx.GetVs(), m_ucfg.GetIndexOffset(), packet[1]));
	if (hud.Several()) return 0u;
	std::optional<HudAnchor::Scope>        anchor;
	std::optional<HudAnchor::StretchScope> widen;
	if (hud.Single()) {
		anchor.emplace(m_ctx, m_sh_ctx.GetPs(), static_cast<uint32_t>(std::countr_zero(hud.areas)), false);
	} else if (hud.marker) {
		anchor.emplace(m_ctx, m_sh_ctx.GetPs(), HudAnchor::MarkerArea, false);
	} else {
		HudAnchor::RestoreMask(m_sh_ctx.GetPs());
		if (HudAnchor::Stretched(m_ctx)) widen.emplace(m_ctx, m_sh_ctx.GetPs());
	}
	const RenderExecutor::NativeXprDirectDraw draw {0, packet[1], m_num_instances, false};
	return m_renderer.GetRenderExecutor().NativeXprTry(CurrentBuffer(), false, {}, 0, 0, vk::IndexType::eUint16, &draw)
	           ? 3u
	           : 0u;
#else
	(void)packet;
	return 0;
#endif
}

// (indirect-tabla, KYTY_INDIRECT_TABLA; local/indirect-tabla.h) DRAW_INDIRECT no indexado por la tabla: lo que acepta
// CpOpDrawIndirect y TryGpuIndirectDraw dibuja en la GPU (argumentos alineados, mapeados, no de una imagen), de un tipo
// que la tabla dibuja tal cual (lista / tira de triangulos, como TryNativeAutoDraw). La tabla emite drawIndirect sobre el
// bufer de los argumentos: cuentas, primer vertice y primera instancia los pone la GPU, como en el camino normal.
uint32_t CommandProcessor::TryNativeIndirectDraw(std::span<const uint32_t> packet) {
	LiveCensus::Scope census(LiveCensus::NativeXpr, 2);
	TrustedDepth::ClassClock class_clock(2);
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	using Prospero::PrimitiveType;
	const auto primitive = m_ucfg.GetPrimType();
	IndirectTabla::t_why = IndirectTabla::RForma;
	if (packet.size() < 5 || packet[0] != 0xc0032400u || (packet[4] & ~0x20u) != 2u || m_draw_indirect_args_base_addr == 0 ||
	    (FrameCapture::Active() || SkipShader::g_any.load(std::memory_order_relaxed) || RnEscena::t_pase != nullptr) || XprCapture::Enabled() ||
	    Render1::On() ||
	    (primitive != PrimitiveType::kTriList && primitive != PrimitiveType::kTriStrip))
		return 0;
	const uint64_t args = m_draw_indirect_args_base_addr + packet[1];
	auto&          resources = GetGpuResources();
	IndirectTabla::t_why = IndirectTabla::RArgs;
	if ((args & 3u) != 0 || !resources.IsMapped(args, sizeof(DrawIndirectArgs)) ||
	    resources.GetTextureCache().IsRegionGpuModified(args, sizeof(DrawIndirectArgs)))
		return 0;
	IndirectTabla::t_why = IndirectTabla::RDecal;
	bool decal_table = false;
	if (DecalTakesNormalPath(m_ctx, &decal_table)) {
		m_renderer.GetRenderExecutor().NativeXprForgetState();
		return 0;
	}
	const DecalTabla::Scope decal_scope(decal_table); // (decal-tabla: the table only; clean is false here already)
	CheckBuffer();
	// KYTY_RENDER_ASPECT: como DrawIndexAuto con los argumentos en la GPU (cuenta 1); varias areas van por el normal.
	const auto hud = HudAnchor::Split(HudAnchor::Classify(m_ctx, m_sh_ctx.GetVs(), m_ucfg.GetIndexOffset(), 1));
	if (hud.Several()) return IndirectTabla::t_why = IndirectTabla::RHud, 0u;
	IndirectTabla::t_why = IndirectTabla::RNinguno; // (TableDraw pone el suyo; si no, "tabla (otro)")
	std::optional<HudAnchor::Scope>        anchor;
	std::optional<HudAnchor::StretchScope> widen;
	if (hud.Single()) {
		anchor.emplace(m_ctx, m_sh_ctx.GetPs(), static_cast<uint32_t>(std::countr_zero(hud.areas)), false);
	} else if (hud.marker) {
		anchor.emplace(m_ctx, m_sh_ctx.GetPs(), HudAnchor::MarkerArea, false);
	} else {
		HudAnchor::RestoreMask(m_sh_ctx.GetPs());
		if (HudAnchor::Stretched(m_ctx)) widen.emplace(m_ctx, m_sh_ctx.GetPs());
	}
	RenderExecutor::NativeXprDirectDraw draw {0, 1, 1, false};
	draw.indirect_args = args;
	return m_renderer.GetRenderExecutor().NativeXprTry(CurrentBuffer(), false, {}, 0, 0, vk::IndexType::eUint16, &draw)
	           ? 5u
	           : 0u;
#else
	(void)packet;
	return 0;
#endif
}

uint32_t CommandProcessor::TryDrawIndirectRun(std::span<const uint32_t> packets) {
	constexpr uint32_t max_draws = 64;
	if ((FrameCapture::Active() || SkipShader::g_any.load(std::memory_order_relaxed) || RnEscena::t_pase != nullptr)) return 0; // one record per draw while a frame is recorded
	if (m_draw_run_skip) {
		--m_draw_run_skip;
		return 0;
	}
	if (packets.size() < 10 || m_index_type_and_size > 1 || !m_index_base_addr ||
	    !m_draw_indirect_args_base_addr ||
	    m_ucfg.GetPrimType() != Prospero::PrimitiveType::kTriList)
		return 0;
	uint32_t count = 1, end = 5;
	// (port2) Each draw's packet: runs go on over the empty markers of KYTY_PORT2 (not with render1, whose observers
	// count 5 dwords a draw).
	std::array<uint32_t, max_draws> at_dw {};
	const bool                      port2_runs = Port2::Mode() != 0 && !Render1::On();
	while (count < max_draws) {
		uint32_t pos = end;
		if (port2_runs && pos + Port2::MarkerDw + 5u <= packets.size() &&
		    Port2::IsEmptyMarker(packets.data() + pos, packets.size() - pos))
			pos += Port2::MarkerDw;
		if (pos + 5u > packets.size()) break;
		const auto* next = packets.data() + pos;
		if (next[0] != 0xc0032500u || next[2] != packets[2] || next[3] != packets[3] ||
		    next[4] != packets[4])
			break;
		at_dw[count++] = pos;
		end            = pos + 5u;
	}
	if (count < 2 || (packets[4] & ~0x20u) != 2u) return 0;
	// A rejected run must not be prepared N, N-1, ... times on fallback.
	m_draw_run_skip                                = count - 1;
	auto&                                resources = GetGpuResources();
	std::array<DrawIndexArgs, max_draws> draws {};
	std::array<uint64_t, max_draws>      argument_addresses {};
	const uint32_t                       element_size = m_index_type_and_size == 0 ? 2 : 4;
	uint32_t                             active = 0, last_instances = 0;
	for (uint32_t i = 0; i < count; ++i) {
		const uint64_t address = m_draw_indirect_args_base_addr + packets[at_dw[i] + 1u];
		argument_addresses[i]  = address;
		if (address < m_draw_indirect_args_base_addr || (address & 3u) ||
		    !resources.IsMapped(address, sizeof(DrawIndexedIndirectArgs)) ||
		    !LibKernel::Memory::SyncGpuCleanBacking(address, sizeof(DrawIndexedIndirectArgs)))
			return 0;
		DrawIndexedIndirectArgs args {};
		std::memcpy(&args, reinterpret_cast<const void*>(address), sizeof(args));
		if (Parpadeo::On() && Spec::Current() == nullptr) // (parpadeo2: the arguments read on the CPU)
			Parpadeo::OnCpuArgs(CurrentBuffer().GetContext().FrameNumber(), m_draw_indirect_args_base_addr, address,
			                    args.index_count_per_instance);
		last_instances         = args.instance_count;
		const uint32_t indices = m_index_buffer_size
		                             ? std::min(args.index_count_per_instance, m_index_buffer_size)
		                             : args.index_count_per_instance;
		if (!indices || !args.instance_count) continue;
		const uint64_t index_address =
		    m_index_base_addr + uint64_t(args.start_index_location) * element_size;
		if (index_address < m_index_base_addr ||
		    !resources.IsMapped(index_address, uint64_t(indices) * element_size))
			return 0;
		draws[active++] = {.index_count         = indices,
		                   .index_addr          = reinterpret_cast<const void*>(index_address),
		                   .instance_count      = args.instance_count,
		                   .index_type_and_size = m_index_type_and_size,
		                   .base_vertex         = static_cast<int32_t>(args.base_vertex_location),
		                   .first_instance      = args.start_instance_location,
		                   .offset_source       = DrawOffsetSource::IndirectArgs};
	}
	if (active < 2) return 0;
	CheckBuffer();
	if (!m_renderer.GetRenderExecutor().TryDrawIndexRun(m_submit_id, CurrentBuffer(),
	                                                    {draws.data(), active},
	                                                    {argument_addresses.data(), count})) {
		return 0;
	}
	m_num_instances = last_instances;
	m_draw_run_skip = 0;
	Port2::t_run_draws = count; // (port2: the caller completes `count` draws)
	return end;
}

// (port2, KYTY_PORT2; local/port2.h) A marker of the emulator's Agc (written after a draw / dispatch; sealed at the next
// one on the same command buffer with the flow of what lies between). Returns the dwords to pass over.
uint32_t CommandProcessor::Port2Marker(const uint32_t* packet, uint32_t remaining_dw, bool can_apply) {
	using Port2::MarkerDw;
	if (packet[Port2::SpanWord] == 0) { // (not sealed: a plain NOP)
		Port2::g_gpu_empty.fetch_add(1, std::memory_order_relaxed);
		return MarkerDw;
	}
	if (!can_apply) {
		Port2::g_gpu_fall[Port2::GOff].fetch_add(1, std::memory_order_relaxed);
		return MarkerDw;
	}
	uint32_t      span = 0;
	Port2::GFall  why  = Port2::GFalls;
	const auto*   rec  = Port2::Find(packet, remaining_dw, span, why);
	if (rec == nullptr) {
		Port2::g_gpu_fall[why].fetch_add(1, std::memory_order_relaxed);
		return MarkerDw;
	}
	const uint32_t* const begin = packet + MarkerDw;
	const auto* const     ops   = reinterpret_cast<const uint32_t*>(rec + 1);
	const uint32_t        words = rec->words;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	const bool observe = kyty_local_native_xpr_mode.load(std::memory_order_relaxed) != 0 &&
	                     (kyty_local_native_xpr_diag.load(std::memory_order_relaxed) & 16u) == 0;
#else
	const bool observe = false;
#endif
	// The flow, in order, with the walk's handlers. `length`: the span dwords the walk would have taken (a handler that
	// takes another length than its header's: the walk goes on from where it would be); `types`: operations by type.
	uint64_t   types[Port2::Types] {};
	const auto apply = [&](bool with_observer, uint32_t& length) {
		length = span;
		for (uint32_t w = 0; w < words;) {
			const uint32_t word = ops[w];
			switch (Port2::KindOf(word)) {
				case Port2::OUd: {
					const uint32_t stage = Port2::UdStage(word), slot = Port2::UdSlot(word), n = Port2::UdCount(word);
					const uint32_t* v      = ops + w + 1;
					const auto      marker = m_user_data_marker;
					switch (stage) {
						case Port2::SPs:
							for (uint32_t i = 0; i < n; ++i) m_sh_ctx.SetPsUserSgpr(slot + i, v[i], marker);
							break;
						case Port2::SGs:
							for (uint32_t i = 0; i < n; ++i) m_sh_ctx.SetGsUserSgpr(slot + i, v[i], marker);
							break;
						case Port2::SHs:
							for (uint32_t i = 0; i < n; ++i) m_sh_ctx.SetHsUserSgpr(slot + i, v[i], marker);
							break;
						default:
							for (uint32_t i = 0; i < n; ++i) m_sh_ctx.SetCsUserSgpr(slot + i, v[i], marker);
							break;
					}
					m_user_data_marker = HW::UserSgprType::Unknown; // (the user-data handlers clear it after the packet)
#ifdef KYTY_LOCAL_VULKAN_RECORDING
					if (with_observer)
						for (uint32_t i = 0; i < n; ++i) DrawStateObserver::WriteRegister(1, Port2::UdBase[stage] + slot + i, v[i]);
#endif
					++types[Port2::TUd];
					w += 1u + n;
					break;
				}
				case Port2::OMk: {
					const uint32_t id = Port2::MkId(word);
					if (id == 0x4u) m_user_data_marker = HW::UserSgprType::Vsharp;
					else if (id == 0xdu) m_user_data_marker = HW::UserSgprType::Region;
					++types[Port2::TMk];
					w += 1u;
					break;
				}
				case Port2::OGen: {
					const uint32_t        len  = Port2::GenLen(word);
					const uint32_t* const copy = ops + w + 1;
					const uint32_t        op   = (copy[0] >> 8u) & 0xffu;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
					if (with_observer) DrawStateObserver::ObservePacket(op, copy, len, false);
#endif
					const uint32_t taken = g_cp_op_func[op](*this, copy[0] & ~1u, copy + 1, len, len) + 1u;
					m_chunk_last_opcode  = op;
					++types[Port2::GenType(word) < Port2::Types ? Port2::GenType(word) : Port2::TSh];
					if (taken != len) {
						length = Port2::OffOf(word) + taken;
						return false;
					}
					w += 1u + len;
					break;
				}
				default: length = 0; return false; // (never written)
			}
		}
		return true;
	};
	m_draw_run_skip = 0; // (as the walk does at any packet that is not an indirect draw)
	if (Port2::Mode() == 2) {
		// Verification: the flow on a copy of the registers, then the span's own PM4 through the handlers; compared field
		// by field, the PM4's state kept.
		struct Snap {
			HW::Context      ctx;
			HW::Shader       sh;
			HW::UserConfig   uc;
			HW::UserSgprType marker = HW::UserSgprType::Unknown;
			uint32_t         index_type = 0, index_size = 0, instances = 0;
			uint64_t         index_base = 0, draw_args = 0, dispatch_args = 0;
		};
		thread_local std::unique_ptr<Snap> before_ptr, flow_ptr;
		if (!before_ptr) before_ptr = std::make_unique<Snap>();
		if (!flow_ptr) flow_ptr = std::make_unique<Snap>();
		Snap&      before = *before_ptr;
		Snap&      flow   = *flow_ptr;
		const auto take   = [&](Snap& s) {
            s.ctx           = m_ctx;
            s.sh            = m_sh_ctx;
            s.uc            = m_ucfg;
            s.marker        = m_user_data_marker;
            s.index_type    = m_index_type_and_size;
            s.index_size    = m_index_buffer_size;
            s.instances     = m_num_instances;
            s.index_base    = m_index_base_addr;
            s.draw_args     = m_draw_indirect_args_base_addr;
            s.dispatch_args = m_dispatch_indirect_args_base_addr;
		};
		take(before);
		uint32_t flow_length = 0;
		(void)apply(false, flow_length);
		take(flow);
		m_ctx                             = before.ctx;
		m_sh_ctx                          = before.sh;
		m_ucfg                            = before.uc;
		m_user_data_marker                = before.marker;
		m_index_type_and_size             = before.index_type;
		m_index_buffer_size               = before.index_size;
		m_num_instances                   = before.instances;
		m_index_base_addr                 = before.index_base;
		m_draw_indirect_args_base_addr    = before.draw_args;
		m_dispatch_indirect_args_base_addr = before.dispatch_args;
		// The span's PM4, as the walk takes it.
		uint32_t at = 0;
		while (at < span) {
			const uint32_t header = begin[at];
			if (header == 0x80000000u) {
				++at;
				continue;
			}
			const uint32_t op   = (header >> 8u) & 0xffu;
			const uint32_t rest = remaining_dw - MarkerDw - at;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
			if (observe) DrawStateObserver::ObservePacket(op, begin + at, std::min(KYTY_PM4_LEN(header), rest), false);
#endif
			EXIT_IF(g_cp_op_func[op] == nullptr);
			at += g_cp_op_func[op](*this, header & ~1u, begin + at + 1, rest, rest) + 1u;
			m_chunk_last_opcode = op;
		}
		// Field by field.
		bool       field[Port2::Fields] {};
		const auto& ps = m_sh_ctx.GetPs();
		const auto& vs = m_sh_ctx.GetVs();
		const auto& cs = m_sh_ctx.GetCs();
		const auto& fps = flow.sh.GetPs();
		const auto& fvs = flow.sh.GetVs();
		const auto& fcs = flow.sh.GetCs();
		field[Port2::VCx]    = !(flow.ctx == m_ctx);
		field[Port2::VUc]    = !(flow.uc == m_ucfg);
		field[Port2::VUdPs]  = !(fps.ps_user_sgpr == ps.ps_user_sgpr);
		field[Port2::VUdGs]  = !(fvs.gs_user_sgpr == vs.gs_user_sgpr);
		field[Port2::VUdHs]  = !(fvs.hs_user_sgpr == vs.hs_user_sgpr);
		field[Port2::VUdCs]  = !(fcs.cs_user_sgpr == cs.cs_user_sgpr);
		field[Port2::VShOther] = !(fps.ps_regs == ps.ps_regs) || !(fvs.es_regs == vs.es_regs) || !(fvs.ls_regs == vs.ls_regs) ||
		                         !(fvs.hs_regs == vs.hs_regs) || !(fvs.gs_regs == vs.gs_regs) ||
		                         fvs.start_instance_user_sgpr != vs.start_instance_user_sgpr || !(fcs.cs_regs == cs.cs_regs);
		if (!(flow.sh == m_sh_ctx) && !field[Port2::VUdPs] && !field[Port2::VUdGs] && !field[Port2::VUdHs] && !field[Port2::VUdCs])
			field[Port2::VShOther] = true;
		field[Port2::VMarker] = flow.marker != m_user_data_marker;
		field[Port2::VIndex]  = flow.index_type != m_index_type_and_size || flow.index_size != m_index_buffer_size ||
		                       flow.instances != m_num_instances || flow.index_base != m_index_base_addr ||
		                       flow.draw_args != m_draw_indirect_args_base_addr ||
		                       flow.dispatch_args != m_dispatch_indirect_args_base_addr;
		field[Port2::VLength] = flow_length != at;
		// The record against the PM4 as it is now (a write into the span after the seal).
		for (uint32_t w = 0; w < words && !field[Port2::VChanged];) {
			const uint32_t word = ops[w], off = Port2::OffOf(word);
			switch (Port2::KindOf(word)) {
				case Port2::OUd: {
					const uint32_t n = Port2::UdCount(word);
					field[Port2::VChanged] = off + 2u + n > span ||
					                         begin[off + 1u] != Port2::UdBase[Port2::UdStage(word)] + Port2::UdSlot(word) ||
					                         std::memcmp(begin + off + 2u, ops + w + 1, 4ull * n) != 0;
					w += 1u + n;
					break;
				}
				case Port2::OMk:
					field[Port2::VChanged] = off + 2u > span || (begin[off + 1u] & 0xfffu) != Port2::MkId(word);
					w += 1u;
					break;
				default: {
					const uint32_t len = Port2::GenLen(word);
					field[Port2::VChanged] = off + len > span || std::memcmp(begin + off, ops + w + 1, 4ull * len) != 0;
					w += 1u + len;
					break;
				}
			}
		}
		bool any = false;
		for (uint32_t f = 0; f < Port2::Fields; ++f)
			if (field[f]) {
				any = true;
				Port2::g_field[f].fetch_add(1, std::memory_order_relaxed);
			}
		Port2::g_verified.fetch_add(1, std::memory_order_relaxed);
		if (any) {
			const auto n = Port2::g_discrepancias.fetch_add(1, std::memory_order_relaxed);
			if (n < 8) {
				std::printf("[port2] DISCREPANCIA %llu: marcador 0x%llx, hueco %u dw, %u paquetes; campos:",
				            static_cast<unsigned long long>(n + 1), static_cast<unsigned long long>(reinterpret_cast<uint64_t>(packet)),
				            span, rec->packets);
				for (uint32_t f = 0; f < Port2::Fields; ++f)
					if (field[f]) std::printf(" %s", Port2::FieldNames[f]);
				// The first user data slot that differs.
				const HW::UserSgprInfo* pairs[4][2] = {{&fps.ps_user_sgpr, &ps.ps_user_sgpr}, {&fvs.gs_user_sgpr, &vs.gs_user_sgpr},
				                                       {&fvs.hs_user_sgpr, &vs.hs_user_sgpr}, {&fcs.cs_user_sgpr, &cs.cs_user_sgpr}};
				for (uint32_t s = 0; s < 4; ++s)
					for (int i = 0; i < HW::UserSgprInfo::SGPRS_MAX; ++i)
						if (pairs[s][0]->value[i] != pairs[s][1]->value[i] || pairs[s][0]->type[i] != pairs[s][1]->type[i]) {
							std::printf(" | etapa %u slot %d: flujo 0x%08x (tipo %d) pm4 0x%08x (tipo %d)", s, i, pairs[s][0]->value[i],
							            static_cast<int>(pairs[s][0]->type[i]), pairs[s][1]->value[i],
							            static_cast<int>(pairs[s][1]->type[i]));
							i = HW::UserSgprInfo::SGPRS_MAX;
							s = 4;
						}
				std::printf("\n");
				std::fflush(stdout);
			}
		}
		Port2::g_gpu_applied.fetch_add(1, std::memory_order_relaxed);
		Port2::g_gpu_packets.fetch_add(rec->packets, std::memory_order_relaxed);
		Port2::g_gpu_dw.fetch_add(span, std::memory_order_relaxed);
		for (uint32_t t = 0; t < Port2::Types; ++t)
			if (types[t] != 0) Port2::g_gpu_type[t].fetch_add(types[t], std::memory_order_relaxed);
		return MarkerDw + at; // (the PM4's own length)
	}
	static thread_local uint32_t tick = 0;
	const bool                   timed = (++tick & 15u) == 0;
	const uint64_t               t0    = timed ? __rdtsc() : 0;
	uint32_t                     length = span;
	if (!apply(observe, length)) {
		Port2::g_gpu_fall[Port2::GLength].fetch_add(1, std::memory_order_relaxed);
		if (length == 0 || length > remaining_dw - MarkerDw) length = span; // (never: register handlers take their header's)
	}
	// The record was written over meanwhile (16 MiB of newer records in the time of this apply: never expected).
	if (rec->abs != (packet[Port2::IdWord] | uint64_t {packet[Port2::IdWord + 1]} << 32u))
		Port2::g_gpu_fall[Port2::GRace].fetch_add(1, std::memory_order_relaxed);
	if (timed) {
		Port2::g_gpu_cycles.fetch_add(__rdtsc() - t0, std::memory_order_relaxed);
		Port2::g_gpu_timed.fetch_add(1, std::memory_order_relaxed);
	}
	types[Port2::TNop] += rec->fillers;
	Port2::g_gpu_applied.fetch_add(1, std::memory_order_relaxed);
	Port2::g_gpu_packets.fetch_add(rec->packets, std::memory_order_relaxed);
	Port2::g_gpu_dw.fetch_add(span, std::memory_order_relaxed);
	for (uint32_t t = 0; t < Port2::Types; ++t)
		if (types[t] != 0) Port2::g_gpu_type[t].fetch_add(types[t], std::memory_order_relaxed);
	return MarkerDw + length;
}

void CommandProcessor::DrawIndirect(uint32_t data_offset, uint32_t draw_initiator, bool indexed) {
	EXIT_NOT_IMPLEMENTED((draw_initiator & ~0x20u) != 2u);
	if (m_draw_indirect_args_base_addr == 0) { // (crash10) sin base: se salta el draw con aviso (antes Fatal)
		static std::atomic<uint32_t> avisos {0};
		if (avisos.fetch_add(1, std::memory_order_relaxed) < 4)
			printf("[crash10] draw indirecto sin SET_BASE (base 0): draw saltado (indexed=%d)\n", indexed ? 1 : 0);
		return;
	}

	const auto* args_addr =
	    reinterpret_cast<const void*>(m_draw_indirect_args_base_addr + data_offset);
	if (Parpadeo::On() && indexed && Spec::Current() == nullptr) { // (parpadeo2)
		const uint64_t at = m_draw_indirect_args_base_addr + data_offset;
		ParpadeoNoteDraws({&at, 1}, uint64_t {m_index_buffer_size} * (m_index_type_and_size == 0 ? 2u : 4u),
		                  Parpadeo::PathNormal);
	}
	if (TryGpuIndirectDraw(m_draw_indirect_args_base_addr + data_offset, 1,
	                       indexed ? sizeof(DrawIndexedIndirectArgs) : sizeof(DrawIndirectArgs), indexed)) {
		if (!indexed && IndirectTabla::Mode() != 0) IndirectTabla::Add(IndirectTabla::CNormalGpu); // (indirect-tabla)
		return;
	}
	if (!Libs::LibKernel::Memory::SyncGpuCleanBacking(
	        m_draw_indirect_args_base_addr + data_offset,
	        indexed ? sizeof(DrawIndexedIndirectArgs) : sizeof(DrawIndirectArgs))) {
		static std::atomic<uint32_t> sync_fallback_logs {0};
		if (sync_fallback_logs.load(std::memory_order_relaxed) < 16 && sync_fallback_logs.fetch_add(1, std::memory_order_relaxed) < 16) {
			LOGF("DrawIndirect: failed to synchronise indirect arguments at 0x%016" PRIx64
			     " (image-owned range, reading guest memory)\n",
			     m_draw_indirect_args_base_addr + data_offset);
		}
	}

	if (!indexed) {
		DrawIndirectArgs args {};
		std::memcpy(&args, args_addr, sizeof(args));
		m_num_instances = args.instance_count;
		DrawIndexAuto({.vertex_count   = args.vertex_count_per_instance,
		               .instance_count = args.instance_count,
		               .first_vertex   = args.start_vertex_location,
		               .first_instance = args.start_instance_location,
		               .offset_source  = DrawOffsetSource::IndirectArgs});
		return;
	}

	DrawIndexedIndirectArgs args {};
	std::memcpy(&args, args_addr, sizeof(args));
	if (Parpadeo::On() && Spec::Current() == nullptr) // (parpadeo2: the arguments read on the CPU)
		Parpadeo::OnCpuArgs(CurrentBuffer().GetContext().FrameNumber(), m_draw_indirect_args_base_addr,
		                    m_draw_indirect_args_base_addr + data_offset, args.index_count_per_instance);

	uint64_t index_size = 0;
	switch (m_index_type_and_size) {
		case 0: index_size = 2; break;
		case 1: index_size = 4; break;
		case 2: index_size = 1; break;
		default: EXIT("unknown index_type_and_size: %u\n", m_index_type_and_size);
	}

	auto* index_addr = reinterpret_cast<const void*>(
	    m_index_base_addr + static_cast<uint64_t>(args.start_index_location) * index_size);

	const uint32_t index_count =
	    (m_index_buffer_size != 0 ? std::min(args.index_count_per_instance, m_index_buffer_size)
	                              : args.index_count_per_instance);
	if (GraphicsRunDebugDumpEnabled() && index_count != args.index_count_per_instance) {
		static std::atomic<uint32_t> log_count {0};
		if (log_count.load(std::memory_order_relaxed) < 64 && log_count.fetch_add(1, std::memory_order_relaxed) < 64) {
			LOGF("\t DrawIndexIndirect: clamped index_count from %" PRIu32 " to %" PRIu32
			     " using INDEX_BUFFER_SIZE\n",
			     args.index_count_per_instance, index_count);
		}
	}

	m_num_instances = args.instance_count;
	DrawIndex({.index_count    = index_count,
	           .index_addr     = index_addr,
	           .instance_count = args.instance_count,
	           .base_vertex    = static_cast<int32_t>(args.base_vertex_location),
	           .first_instance = args.start_instance_location,
	           .offset_source  = DrawOffsetSource::IndirectArgs});
}

void CommandProcessor::DrawIndirectMulti(uint32_t data_offset, uint32_t max_count_or_count,
                                         const volatile uint32_t* count_addr,
                                         uint32_t stride_in_bytes, uint32_t draw_initiator,
                                         bool indexed) {
	EXIT_NOT_IMPLEMENTED((draw_initiator & ~0x20u) != 2u);
	if (m_draw_indirect_args_base_addr == 0) { // (crash10) sin base: se salta el draw con aviso (antes Fatal)
		static std::atomic<uint32_t> avisos {0};
		if (avisos.fetch_add(1, std::memory_order_relaxed) < 4)
			printf("[crash10] draw indirecto sin SET_BASE (base 0): draw saltado (indexed=%d)\n", indexed ? 1 : 0);
		return;
	}

	uint32_t draw_count = max_count_or_count;
	if (count_addr != nullptr) {
		if (!Libs::LibKernel::Memory::SyncGpuCleanBacking(reinterpret_cast<uint64_t>(count_addr),
		                                                  sizeof(uint32_t))) {
			static std::atomic<uint32_t> sync_fallback_logs {0};
			if (sync_fallback_logs.load(std::memory_order_relaxed) < 16 && sync_fallback_logs.fetch_add(1, std::memory_order_relaxed) < 16) {
				LOGF("DrawIndirectMulti: failed to synchronise the draw count at 0x%016" PRIx64
				     " (image-owned range, reading guest memory)\n",
				     reinterpret_cast<uint64_t>(count_addr));
			}
		}
		draw_count = *count_addr;
		if (draw_count > max_count_or_count) {
			draw_count = max_count_or_count;
		}
	}

	if (draw_count == 0) {
		return;
	}

	const auto args_size = indexed ? sizeof(DrawIndexedIndirectArgs) : sizeof(DrawIndirectArgs);
	EXIT_NOT_IMPLEMENTED(stride_in_bytes < args_size);
	if (Parpadeo::On() && indexed && Spec::Current() == nullptr) { // (parpadeo2)
		std::array<uint64_t, 64> at {};
		const uint32_t           n = std::min<uint32_t>(draw_count, 64);
		for (uint32_t i = 0; i < n; ++i) at[i] = m_draw_indirect_args_base_addr + data_offset + uint64_t {i} * stride_in_bytes;
		ParpadeoNoteDraws({at.data(), n}, uint64_t {m_index_buffer_size} * (m_index_type_and_size == 0 ? 2u : 4u),
		                  Parpadeo::PathNormalMulti);
	}
	if (TryGpuIndirectDraw(m_draw_indirect_args_base_addr + data_offset, draw_count, stride_in_bytes, indexed))
		return;
	if (!Libs::LibKernel::Memory::SyncGpuCleanBacking(
	        m_draw_indirect_args_base_addr + data_offset,
	        static_cast<uint64_t>(draw_count - 1u) * stride_in_bytes + args_size)) {
		static std::atomic<uint32_t> sync_fallback_logs {0};
		if (sync_fallback_logs.load(std::memory_order_relaxed) < 16 && sync_fallback_logs.fetch_add(1, std::memory_order_relaxed) < 16) {
			LOGF("DrawIndirectMulti: failed to synchronise indirect arguments at 0x%016" PRIx64
			     " (image-owned range, reading guest memory)\n",
			     m_draw_indirect_args_base_addr + data_offset);
		}
	}

	for (uint32_t i = 0; i < draw_count; i++) {
		const auto args_addr = m_draw_indirect_args_base_addr + data_offset +
		                       static_cast<uint64_t>(i) * stride_in_bytes;

		if (!indexed) {
			auto* args = reinterpret_cast<const DrawIndirectArgs*>(args_addr);
			m_num_instances = args->instance_count;
			DrawIndexAuto({.vertex_count   = args->vertex_count_per_instance,
			               .instance_count = args->instance_count,
			               .first_vertex   = args->start_vertex_location,
			               .first_instance = args->start_instance_location,
			               .offset_source  = DrawOffsetSource::IndirectArgs});
			continue;
		}

		auto* args = reinterpret_cast<const DrawIndexedIndirectArgs*>(args_addr);

		uint64_t index_size = 0;
		switch (m_index_type_and_size) {
			case 0: index_size = 2; break;
			case 1: index_size = 4; break;
			case 2: index_size = 1; break;
			default: EXIT("unknown index_type_and_size: %u\n", m_index_type_and_size);
		}

		auto* index_addr = reinterpret_cast<const void*>(
		    m_index_base_addr + static_cast<uint64_t>(args->start_index_location) * index_size);

		const uint32_t index_count =
		    (m_index_buffer_size != 0
		         ? std::min(args->index_count_per_instance, m_index_buffer_size)
		         : args->index_count_per_instance);
		if (GraphicsRunDebugDumpEnabled() && index_count != args->index_count_per_instance) {
			static std::atomic<uint32_t> log_count {0};
			if (log_count.load(std::memory_order_relaxed) < 64 && log_count.fetch_add(1, std::memory_order_relaxed) < 64) {
				LOGF("\t DrawIndexIndirectMulti: clamped index_count from %" PRIu32 " to %" PRIu32
				     " using INDEX_BUFFER_SIZE\n",
				     args->index_count_per_instance, index_count);
			}
		}

		m_num_instances = args->instance_count;
		DrawIndex({.index_count    = index_count,
		           .index_addr     = index_addr,
		           .instance_count = args->instance_count,
		           .base_vertex    = static_cast<int32_t>(args->base_vertex_location),
		           .first_instance = args->start_instance_location,
		           .offset_source  = DrawOffsetSource::IndirectArgs});
	}
}

void CommandProcessor::DispatchDirect(uint32_t thread_group_x, uint32_t thread_group_y,
                                      uint32_t thread_group_z, uint32_t mode,
                                      uint64_t indirect_args) {
	RnFases::Marca(RnFases::Manejador); // (render-nativo F6e: fases por dispatch, solo medida)
	m_sh_ctx.SetCsWaveSize(Pm4::ComputeWaveSize(mode));
	if (m_foto_mt != nullptr && !m_state_only) FotoMtEfectivo(); // [MT-FOTO]
	if (m_state_only) {
		if (auto* record = Spec::t_record; record != nullptr && indirect_args == 0 && !Tej::t_no_predict) // (tej-enq)
			m_renderer.GetComputeRenderExecutor().PredictDispatch(m_sh_ctx, thread_group_x, thread_group_y, thread_group_z,
			                                                      mode, *record);
		return;
	}

	uint32_t frame_num = 0;
	// uint32_t local_x   = 1;
	// uint32_t local_y   = 1;
	// uint32_t local_z   = 1;

	{
		CheckBuffer();
		frame_num = m_renderer.GetGpu().GetFrameNum();
		VgeoNativo::OnFrame(frame_num); // (w11)
		CensoNativo::OnFrame(frame_num); // (censo-nativo; off: one load)
		IndirectTabla::OnFrame(frame_num); // (indirect-tabla)
		if (GraphicsRunDebugDumpEnabled()) {
			static std::atomic<uint32_t> log_count {0};
			if (log_count.load(std::memory_order_relaxed) < 1024 && log_count.fetch_add(1, std::memory_order_relaxed) < 1024) {
				const auto& cs = m_sh_ctx.GetCs().cs_regs;
				const auto& oa = m_ucfg.GetGdsOaCounter(m_ucfg.GetGdsOaState().GetIndex());
				LOGF("QueuePoint DispatchDirect: frame=%u submit=%" PRIu64
				     " groups=%ux%ux%u local=%ux%ux%u mode=0x%08" PRIx32 " wave=%u cs=0x%016" PRIx64
				     " oa_index=%u oa_enabled=%s oa_addr=0x%04" PRIx32 " oa_space=0x%08" PRIx32
				     "\n",
				     frame_num, m_submit_id, thread_group_x, thread_group_y, thread_group_z,
				     std::max(cs.num_thread_x, 1u), std::max(cs.num_thread_y, 1u),
				     std::max(cs.num_thread_z, 1u), mode, static_cast<uint32_t>(cs.wave_size),
				     cs.data_addr, m_ucfg.GetGdsOaState().GetIndex(),
				     oa.IsCounterEnabled() ? "true" : "false", oa.GetAddressBytes(),
				     oa.GetSpaceAvailable());
			}
		}

		const auto& cs = m_sh_ctx.GetCs().cs_regs;
		// local_x        = std::max(cs.num_thread_x, 1u);
		// local_y        = std::max(cs.num_thread_y, 1u);
		// local_z        = std::max(cs.num_thread_z, 1u);
		if (cs.wave_size == 64u) {
			static std::atomic_bool logged_wave64_shader {false};
			if (!logged_wave64_shader.exchange(true, std::memory_order_relaxed)) {
				LOGF("warning: executing wave64 compute shader cs=0x%016" PRIx64 "\n",
				     cs.data_addr);
				std::printf("warning: executing wave64 compute shader cs=0x%016" PRIx64 "\n",
				            cs.data_addr);
				std::fflush(stdout);
			}
		}

		const uint64_t vgeo_t0 = VgeoNativo::t_in_target ? VgeoNativo::Now() : 0; // (w11b)
		CensoPm4::Mark(CensoPm4::KExec); // (w18)
		RnFases::Marca(RnFases::Cp); // (render-nativo F6e)
		m_renderer.GetComputeRenderExecutor().DispatchDirect(m_submit_id, CurrentBuffer(), thread_group_x,
		                                                     thread_group_y, thread_group_z, mode,
		                                                     indirect_args);
		// (par-verifica, KYTY_PAR_VERIFICA=1, modo 4) El dispatch, con el estado de compute que vio (tej-repro.h t_acc_cs).
		// (pipe0, log 20261214-051938-613: 28 DIF "pipe 0 vs X" op 0x15) Solo si se grabo: un dispatch REHUSADO (hueco o
		// corte buffercache-par, que se traduce otra vez en el segmento siguiente) no grabo nada; antes se apuntaba igual,
		// con el estado del seguidor recien puesto a cero (pipeline 0, push 0) y la misma clave que el bueno.
		if (auto* const acc = TejRepro::t_acc_cs; acc != nullptr && Spec::Current() != nullptr && Spec::Current()->refused == nullptr) {
			using TejRepro::Mix;
			const uint64_t v = Mix(Mix(Mix(Mix(Mix(TejRepro::kBasis, thread_group_x), thread_group_y), thread_group_z), mode),
			                       indirect_args);
			acc->Draw(false, v, v);
			if (acc->dl != nullptr && !acc->dl->empty()) acc->dl->back().indexed = 2;
		}
		if (vgeo_t0 != 0) VgeoNativo::NoteTargetDispatch(cs.data_addr, indirect_args != 0, VgeoNativo::Now() - vgeo_t0);
		CensoPm4::Mark(CensoPm4::KAfter); // (w18)
	}

	/*constexpr uint32_t DispatchInitiatorUseThreadDimensions = 1u << 5u;
	auto               group_count = [](uint32_t threads, uint32_t group_size) {
	    return (threads == 0
	                ? 0u
	                : (threads + std::max(group_size, 1u) - 1u) / std::max(group_size, 1u));
	};

	auto groups_x = thread_group_x;
	auto groups_y = thread_group_y;
	auto groups_z = thread_group_z;
	if ((mode & DispatchInitiatorUseThreadDimensions) != 0) {
	    groups_x = group_count(thread_group_x, local_x);
	    groups_y = group_count(thread_group_y, local_y);
	    groups_z = group_count(thread_group_z, local_z);
	}

	const uint64_t invocations =
	    static_cast<uint64_t>(groups_x) * groups_y * groups_z * local_x * local_y * local_z;
	if (invocations != 0) {
	    BufferFlushAndWait();
	}*/
}

// (compute-puro, KYTY_COMPUTE_PURO=1; renderer/computePuro.inc) Ghidra FUN_00a92f36: el juego emite este CS en un bucle
// por subobjeto (paso 0x170): por cada uno, la tabla ud en COMPUTE_USER_DATA_0/1 (0x1d0cfd0) y un DISPATCH 1x1x1
// (0x1d0a900); entradas comunes de solo lectura y una salida propia por dispatch. Aqui se juntan los seguidos.
uint32_t CommandProcessor::ComputePuroRun(const uint32_t* packet, uint32_t dw, uint32_t mode, ComputePuroSh sh) {
	// (12-11) Cada salida de la puerta se cuenta (linea [compute-puro] ventana: puerta): el log del 20261211-025834-781 no
	// tenia ni una linea periodica, el lote no entraba y no se sabia por que.
	auto& ex = m_renderer.GetComputeRenderExecutor();
	if (std::exchange(m_cpuro_saltar, false)) return ex.ComputePuroPuerta(0u /*GSaltar*/), 0;
	if (Spec::Current() != nullptr) return ex.ComputePuroPuerta(2u /*GEspec*/), 0;
	if (m_state_only || m_chunk_every != 0) return ex.ComputePuroPuerta(1u /*GPasada*/), 0;
	// (12-11, log 20261211-031633-892: el lote no entro nunca en B) Con la especulacion por trozos (KYTY_SPECULATE=4) el
	// camino normal del hilo de render corre SIEMPRE con m_stop_at puesto (graphicsRun.cpp, SetStopAt(spec_end): el
	// principio del trozo siguiente, ya traducido por otro hilo), asi que esta puerta lo echaba todo al emulador. El lote
	// solo tiene que no pasar de esa posicion: si el corte cae dentro de los paquetes que mira, el lote acaba antes.
	if (m_stop_at != nullptr && !m_stop_at->m_buffer_stack.empty()) {
		const auto&     c    = m_stop_at->m_buffer_stack.back();
		const uint32_t* stop = c.commands.data() + c.offset_dw;
		if (stop == packet) return ex.ComputePuroPuerta(1u /*GPasada*/), 0;
		if (stop > packet && stop < packet + dw) dw = static_cast<uint32_t>(stop - packet);
	}
	if (!ex.ComputePuroEs(m_sh_ctx.GetCs().cs_regs.data_addr)) return 0;
	if (m_sh_ctx.GetCs().cs_regs.user_sgpr < 2) return ex.ComputePuroPuerta(9u /*GSgpr*/), 0;
	ex.ComputePuroPuerta(10u /*GEntra*/);
	CheckBuffer();
	m_sh_ctx.SetCsWaveSize(Pm4::ComputeWaveSize(mode));
	const auto ud = [&] {
		const auto& v = m_sh_ctx.GetCs().cs_user_sgpr.value;
		return v[0] | (static_cast<uint64_t>(v[1]) << 32u);
	};
	if (!ex.ComputePuroAnadir(CurrentBuffer(), ud())) {
		ex.ComputePuroLanzar(CurrentBuffer());
		return 0;
	}
	uint32_t pos = KYTY_PM4_LEN(packet[0]);
	while (pos < dw) {
		const uint32_t h   = packet[pos];
		const uint32_t op  = (h >> 8u) & 0xffu;
		const uint32_t len = KYTY_PM4_LEN(h);
		if ((h >> 30u) != 3u || pos + len > dw) {
			ex.ComputePuroCorte(0xffu);
			break;
		}
		if (op == Pm4::IT_SET_SH_REG && len >= 3u && packet[pos + 1] >= Pm4::COMPUTE_USER_DATA_0 &&
		    packet[pos + 1] + (len - 2u) <= Pm4::COMPUTE_USER_DATA_0 + 16u) {
			(void)sh(*this, h & ~1u, packet + pos + 1, dw - pos, dw); // (el manejador normal: el estado queda igual)
			pos += len;
			continue;
		}
		// (12-11, log 20261210-110438-200: lotes de 1, cortados por 0x76 679207 veces) Ghidra FUN_00a92f36: cada vuelta
		// del bucle llama a FUN_009151c0 -> FUN_01d134a0 -> UZbQjYAwwXM (SetComputeShader) con el MISMO shader antes de
		// la tabla ud: un SET_SH_REG de registros de compute (COMPUTE_PGM_*, RSRC, NUM_THREAD, 0x204..0x23f). Se aplica
		// con el manejador normal y, si el estado del CS queda IGUAL, el lote sigue; si cambia, se corta (consumido).
		if (op == Pm4::IT_SET_SH_REG && len >= 3u && packet[pos + 1] >= 0x204u && packet[pos + 1] + (len - 2u) <= Pm4::COMPUTE_USER_DATA_0) {
			const auto antes = m_sh_ctx.GetCs().cs_regs;
			(void)sh(*this, h & ~1u, packet + pos + 1, dw - pos, dw);
			m_sh_ctx.SetCsWaveSize(Pm4::ComputeWaveSize(mode));
			pos += len;
			if (m_sh_ctx.GetCs().cs_regs == antes) {
				ex.ComputePuroCorte(0x1000u); // (cuenta: SetShader igual absorbido)
				continue;
			}
			ex.ComputePuroCorte(op);
			break;
		}
		if (op == Pm4::IT_DISPATCH_DIRECT && len == 5u && packet[pos + 1] == 1u && packet[pos + 2] == 1u &&
		    packet[pos + 3] == 1u && packet[pos + 4] == mode) {
			if (!ex.ComputePuroAnadir(CurrentBuffer(), ud())) {
				m_cpuro_saltar = true; // (este, por el camino normal: el bucle de paquetes lo procesa a continuacion)
				break;
			}
			pos += len;
			continue;
		}
		ex.ComputePuroCorte(op);
		break;
	}
	ex.ComputePuroLanzar(CurrentBuffer());
	return pos;
}

void CommandProcessor::ComputePuroTras() { m_renderer.GetComputeRenderExecutor().ComputePuroTras(CurrentBuffer()); }

void CommandProcessor::DispatchIndirect(uint32_t data_offset, uint32_t mode) {
	EXIT_NOT_IMPLEMENTED(m_dispatch_indirect_args_base_addr == 0);
	DispatchIndirectAddress(m_dispatch_indirect_args_base_addr + data_offset, mode);
}

void CommandProcessor::DispatchIndirectAddress(uint64_t args_addr, uint32_t mode) {
	// (A state pass: its state only.)
	if (m_state_only) return m_sh_ctx.SetCsWaveSize(Pm4::ComputeWaveSize(mode));
	struct DispatchIndirectArgs {
		uint32_t thread_group_x, thread_group_y, thread_group_z;
	};
	EXIT_NOT_IMPLEMENTED(args_addr == 0);
	// (w11, KYTY_NATIVO_VGEO) The PreRenderJob shaders: the GPU reads their GPU-written arguments, never the CPU.
	if ((mode & 0x20u) == 0 && (args_addr & 3u) == 0 && VgeoNativo::Fast(m_sh_ctx.GetCs().cs_regs.data_addr)) {
		VgeoNativo::g_args_skipped.fetch_add(1, std::memory_order_relaxed);
		DispatchDirect(1, 1, 1, mode, args_addr);
		return;
	}
	// Workgroup dimensions are consumed by Vulkan. Only thread-dimension mode
	// needs CPU counts for specialization/conversion; do not download GPU-written
	// arguments solely to pass unused group counts back to the indirect command.
	if ((mode & 0x20u) == 0 && (args_addr & 3u) == 0 &&
	    GetGpuResources().IsMapped(args_addr, sizeof(DispatchIndirectArgs)) &&
	    !GetGpuResources().GetTextureCache().IsRegionGpuModified(args_addr,
	                                                             sizeof(DispatchIndirectArgs))) {
		DispatchDirect(1, 1, 1, mode, args_addr);
		return;
	}
	if (!Libs::LibKernel::Memory::SyncGpuCleanBacking(args_addr, sizeof(DispatchIndirectArgs))) {
		static std::atomic<uint32_t> sync_fallback_logs {0};
		if (sync_fallback_logs.load(std::memory_order_relaxed) < 16 && sync_fallback_logs.fetch_add(1, std::memory_order_relaxed) < 16) {
			LOGF("DispatchIndirect: failed to synchronise indirect arguments at 0x%016" PRIx64
			     " (image-owned range, reading guest memory)\n",
			     args_addr);
		}
	}
	DispatchIndirectArgs args {};
	std::memcpy(&args, reinterpret_cast<const void*>(args_addr), sizeof(args));

	DispatchDirect(args.thread_group_x, args.thread_group_y, args.thread_group_z, mode, args_addr);
}

bool CommandProcessor::DrawIndexAuto(DrawAutoArgs args) {
	CheckBuffer();

	if (args.instance_count == 0) {
		args.instance_count = m_num_instances;
	}
	// KYTY_RENDER_ASPECT: the HUD at its sides of the screen, unstretched (hud-anchor.h).
	const auto hud = HudAnchor::Split(HudAnchor::Classify(m_ctx, m_sh_ctx.GetVs(), m_ucfg.GetIndexOffset(), args.vertex_count));
	if (hud.areas == 0 || hud.Single()) {
		std::optional<HudAnchor::Scope>        anchor;
		std::optional<HudAnchor::StretchScope> widen;
		if (hud.Single()) {
			anchor.emplace(m_ctx, m_sh_ctx.GetPs(), static_cast<uint32_t>(std::countr_zero(hud.areas)), false);
		} else if (hud.marker) {
			anchor.emplace(m_ctx, m_sh_ctx.GetPs(), HudAnchor::MarkerArea, false);
		} else {
			HudAnchor::RestoreMask(m_sh_ctx.GetPs());
			if (HudAnchor::Stretched(m_ctx)) widen.emplace(m_ctx, m_sh_ctx.GetPs());
		}
		return m_renderer.GetRenderExecutor().DrawAuto(m_submit_id, CurrentBuffer(), args);
	}
	HudAnchor::RestoreMask(m_sh_ctx.GetPs());
	bool drawn = true;
	for (uint32_t area = 0; area < 32; ++area) {
		if ((hud.areas & (1u << area)) == 0) continue;
		HudAnchor::Scope anchor(m_ctx, m_sh_ctx.GetPs(), area, true);
		drawn = m_renderer.GetRenderExecutor().DrawAuto(m_submit_id, CurrentBuffer(), args) && drawn;
	}
	if (hud.outside) {
		std::array<HudAnchor::Rect, 32> rects {};
		const auto                      count = HudAnchor::Complement(m_ctx, rects);
		// (The wide output's: widened as the canvas's other draws, the rectangles with them.)
		const bool wide = HudAnchor::Stretched(m_ctx);
		for (uint32_t r = 0; r < count; ++r) {
			std::optional<HudAnchor::StretchScope> widen;
			if (wide) widen.emplace(m_ctx, m_sh_ctx.GetPs());
			HudAnchor::ClipScope clip(m_ctx, wide ? HudAnchor::Widened(rects[r]) : rects[r]);
			drawn = m_renderer.GetRenderExecutor().DrawAuto(m_submit_id, CurrentBuffer(), args) && drawn;
		}
	}
	return drawn;
}

void CommandProcessor::WaitFlipDone(uint32_t video_out_handle, uint32_t display_buffer_index) {
	BufferFlush();

	// (flipserve, chenxiao 2face264) The guest commands queued meanwhile (a game thread's map, unmap or readback waiting
	// for this thread) run while it waits for the flip instead of after it: only work already queued and waited for, the
	// flip itself is not moved. KYTY_SERVE_IN_FLIP_WAITS=0 (or `set serve_in_flip_waits 0`): they wait as before.
	static auto& serve_in_flip_waits = LiveSwitch::Find("serve_in_flip_waits", 1);
	const bool   serve = GuestGpu::IsGpuThread() && serve_in_flip_waits.load(std::memory_order_relaxed) != 0;
	m_renderer.GetVideoOut().WaitFlipDone(static_cast<int>(video_out_handle), static_cast<int>(display_buffer_index),
	                                      serve ? &GuestGpu::CommandsPending : nullptr,
	                                      serve ? &GuestGpu::ServePendingCommands : nullptr);
}

// (parpadeo7) KYTY_PARPADEO7=1 (local/parpadeo7.h): a label written with 1 as data. When it is an XPR culling label of a
// view the game's reads taught (0xa1f290's hook), the chunk bits it hands to the game are read back from now on: one
// command queued for the GPU thread, run between packets (this packet records nothing for it). Only guarded reads of
// the view and its frame table here.
static void PrefetchXprBits(uint64_t label, GpuResourceManager& resources) {
	thread_local std::vector<std::pair<uint64_t, uint64_t>> ranges;
	const auto read = [](uint64_t address, uint64_t* out) {
		return address >= 0x10000 && Common::GuardedCopy(out, reinterpret_cast<const void*>(address), sizeof(*out)) == 0;
	};
	if (!Parpadeo7::MatchLabel(label, read, ranges)) return;
	Parpadeo7::JoinRanges(ranges);
	Parpadeo7::g_c.spans.fetch_add(ranges.size(), std::memory_order_relaxed);
	if (g_gpu_state == nullptr || ranges.empty()) return;
	const int64_t label_ns = Parpadeo7::NowNs();
	(void)g_gpu_state->PostCommand([&resources, spans = ranges, label_ns] { resources.PrefetchGuestReads(spans, label_ns); });
}

// (juego3) KYTY_JUEGO3's ON windows (local/juego3.h): the ranges the learned compute shaders wrote since the last label,
// read back from this label on - the same command parpadeo7 queues (run by the GPU thread between packets, never inside
// this one; the copy right behind the work translated so far, a helper copies the bytes in).
static void Juego3PrefetchAtLabel(GpuResourceManager& resources) {
	thread_local std::vector<std::pair<uint64_t, uint64_t>> ranges;
	if (g_gpu_state == nullptr || !Juego3::TakePending(ranges)) return;
	const int64_t label_ns = Parpadeo7::NowNs();
	(void)g_gpu_state->PostCommand([&resources, spans = ranges, label_ns] { resources.PrefetchGuestReads(spans, label_ns); });
}

// (E2) See WriteAtEndOfPipe. The ranges the game reads after this label (Parpadeo7's learning, 0xa1f290's hook), a
// prefetch command and its mark (t_e2_marca: the label's E1 record waits for it). No ranges: no mark, the label as E1's.
static void E2PrefetchAtLabel(uint64_t label, GpuResourceManager& resources) {
	thread_local std::vector<std::pair<uint64_t, uint64_t>> ranges;
	const auto read = [](uint64_t address, uint64_t* out) {
		return address >= 0x10000 && Common::GuardedCopy(out, reinterpret_cast<const void*>(address), sizeof(*out)) == 0;
	};
	if (g_gpu_state == nullptr || !Parpadeo7::MatchLabel(label, read, ranges) || ranges.empty()) {
		UnificadaBits::Nota(UnificadaBits::SinRangos, 1);
		return;
	}
	Parpadeo7::JoinRanges(ranges);
	g_e2_resources       = &resources;
	const uint64_t marca = UnificadaBits::Pedir();
	const int64_t  ns    = Parpadeo7::NowNs();
	if (!g_gpu_state->PostCommand([&resources, spans = ranges, ns, marca] { resources.PrefetchGuestReads(spans, ns, marca); })) {
		UnificadaBits::Hecha(marca); // (the GPU thread stopping: nothing to wait for)
		return;
	}
	UnificadaBits::Nota(UnificadaBits::Etiquetas, 1);
	UnificadaBits::Nota(UnificadaBits::Rangos, 1, ranges.size());
	t_e2_marca = marca;
}

template <typename T>
void CommandProcessor::WriteAtEndOfPipe(uint32_t cache_policy, uint32_t event_write_dest,
                                        uint32_t eop_event_type, uint32_t cache_action,
                                        uint32_t event_index, uint32_t event_write_source,
                                        void* dst_gpu_addr, T value, uint32_t interrupt_selector,
                                        uint32_t interrupt_context_id) {
	if (m_foto_mt != nullptr) FotoMtEtiqueta(); // (int-tramos: sin acabar la pasada; la linea de abajo no hace nada entonces) [MT-EJECUTA]
	if (m_foto_mt != nullptr) FotoMtTermina(); // (etiqueta/interrupcion: el juego puede reescribir la DCB; la pasada antes acaba) // [MT-FOTO]
	if (!m_state_only && Spec::Current() == nullptr) CullNativo::AntesDeEtiqueta(true); // (paso 2: fin de pipe, contado)
	static_assert(sizeof(T) == sizeof(uint32_t) || sizeof(T) == sizeof(uint64_t));

	CheckBuffer();
	BreakComputeChain();
	// KYTY_NATIVE_MEMORY: the label, the event and the interrupt below tell the game that the work before is done; all it
	// wrote goes to guest memory first (GpuResourceManager::NativeFlushGpuWrites). Nothing otherwise.
	if (!m_state_only) GetGpuResources().NativeFlushGpuWrites();
	// (parpadeo7) Before the label is written: the readbacks are queued ahead of any the game's reads after it ask.
	if (Parpadeo7::On() && !m_state_only && event_write_source == 0x02 && static_cast<uint64_t>(value) == 1 &&
	    Spec::Current() == nullptr)
		PrefetchXprBits(reinterpret_cast<uint64_t>(dst_gpu_addr), GetGpuResources());
	// (juego3) After the work that wrote them, before the game sees the label.
	if (Juego3::FixNow() && !m_state_only && Spec::Current() == nullptr) Juego3PrefetchAtLabel(GetGpuResources());

	if (GraphicsRunDebugDumpEnabled()) {
		const auto bits      = static_cast<unsigned>(sizeof(T) * 8u);
		const auto log_width = static_cast<int>(sizeof(T) * 2u);

		LOGF("CommandProcessor::WriteAtEndOfPipe%u()\n"
		     "\t cache_policy        = 0x%08" PRIx32 "\n"
		     "\t event_write_dest    = 0x%08" PRIx32 "\n"
		     "\t eop_event_type      = 0x%08" PRIx32 "\n"
		     "\t cache_action        = 0x%08" PRIx32 "\n"
		     "\t event_index         = 0x%08" PRIx32 "\n"
		     "\t event_write_source  = 0x%08" PRIx32 "\n"
		     "\t interrupt_selector  = 0x%08" PRIx32 "\n"
		     "\t interrupt_context   = 0x%08" PRIx32 "\n"
		     "\t dst_gpu_addr        = 0x%016" PRIx64 "\n"
		     "\t value               = 0x%0*" PRIx64 "\n",
		     bits, cache_policy, event_write_dest, eop_event_type, cache_action, event_index,
		     event_write_source, interrupt_selector, interrupt_context_id,
		     reinterpret_cast<uint64_t>(dst_gpu_addr), log_width, static_cast<uint64_t>(value));
	}

	EXIT_NOT_IMPLEMENTED(cache_policy != 0x00000000);
	EXIT_NOT_IMPLEMENTED(event_write_dest != 0x00000000);

	bool with_interrupt = false;
	switch (interrupt_selector) {
		case 0x00:
		case 0x03: with_interrupt = false; break;
		case 0x01:
			if (!IsAsyncComputeQueue()) {
				Sync::TriggerEopEventAtEndOfPipe(CurrentBuffer(), m_interrupt_event_id,
				                                 interrupt_context_id);
				return;
			}
			with_interrupt = true;
			break;
		case 0x02: with_interrupt = true; break;
		default: EXIT("unknown interrupt_selector\n");
	}

	// (p7, C5) A data label: written when the GPU has run the work before it (DeferLabelWrite). Its interrupt, if any, is
	// a priority operation queued after it (Sync::TriggerEopEventAtEndOfPipe): the game sees the label first, as before.
	// (E1, KYTY_UNIFICADA_ETIQ) Also without its interrupt (the interrupt, a priority operation, would come first).
	const bool e1_label = UnificadaEtiq::Modo() != 0 && !m_state_only && event_write_source == 0x02 &&
	                      UnificadaEtiq::On() && !with_interrupt;
	if (UnificadaEtiq::Modo() != 0 && !m_state_only && event_write_source == 0x02 && UnificadaEtiq::On() && with_interrupt)
		UnificadaEtiq::Nota(UnificadaEtiq::Inmediatas);
	// (E1) An interrupt's label behind pending E1 labels: those first (the interrupt is not theirs to pass).
	if (with_interrupt && E1Pending() && Spec::Current() == nullptr && GuestGpu::IsGpuThread())
		E1WriteFront(0, true, UnificadaEtiq::ForzadasOrden);
	// (E2, KYTY_UNIFICADA_BITS; local/unificada-bits.h) An XPR label (1 as data) E1 defers: the culling bits it hands to
	// the game read back right behind the culling (one command between submissions, as parpadeo7's) and the label held by
	// E1 until the helper has them in guest memory - the PS5's order: the data, then the label -.
	t_e2_marca = 0;
	if (e1_label && !P7::LabelsAtCompletion() && !Parpadeo7::On() && static_cast<uint64_t>(value) == 1 &&
	    Spec::Current() == nullptr && GuestGpu::IsGpuThread() && UnificadaBits::On())
		E2PrefetchAtLabel(reinterpret_cast<uint64_t>(dst_gpu_addr), GetGpuResources());
	const bool label_at_completion = (P7::LabelsAtCompletion() || e1_label) && !m_state_only && event_write_source == 0x02;
	const auto write_label         = [&](void* dst, const void* src, uint32_t size) {
		// (acb-diag (b)) Cuando se hace visible para la CPU: aqui (inmediata) o al completar (diferida).
		const auto diag = [&](bool deferred) {
			if (!AcbDiag::On() || m_state_only) return;
			uint64_t v = 0;
			std::memcpy(&v, src, size < 8 ? size : 8);
			AcbDiag::NoteLabel(0, reinterpret_cast<uint64_t>(dst), v, deferred, static_cast<uint32_t>(m_interrupt_event_id),
			                   Spec::Current() != nullptr);
		};
		if (label_at_completion) {
			if (e1_label && !P7::LabelsAtCompletion()) {
				if (DeferLabelWrite(GetScheduler(), dst, src, size, true)) return diag(true);
				UnificadaEtiq::Nota(UnificadaEtiq::Inmediatas);
				diag(false);
				WriteGuestMemory(dst, src, size);
				return;
			}
			if (DeferLabelWrite(GetScheduler(), dst, src, size, false, false, &m_renderer.GetMutex())) {
				P7::Add(P7::LabelsDeferred);
				return diag(true);
			}
			P7::Add(P7::LabelsImmediate);
		}
		diag(false);
		WriteGuestMemory(dst, src, size);
	};

	auto write32 = [&](bool with_writeback) {
		auto* dst  = static_cast<uint32_t*>(dst_gpu_addr);
		auto  data = static_cast<uint32_t>(value);
		write_label(dst, &data, sizeof(data));

		if (with_interrupt) {
			if (with_writeback) {
				Sync::WriteAtEndOfPipeWithInterruptWriteBack32(m_submit_id, CurrentBuffer(), dst,
				                                               data, m_interrupt_event_id,
				                                               interrupt_context_id);
			} else {
				Sync::WriteAtEndOfPipeWithInterrupt32(m_submit_id, CurrentBuffer(), dst, data,
				                                      m_interrupt_event_id, interrupt_context_id);
			}
		} else if (with_writeback) {
			Sync::WriteAtEndOfPipeWithWriteBack32(m_submit_id, CurrentBuffer(), dst, data);
		} else {
			Sync::WriteAtEndOfPipe32(m_submit_id, CurrentBuffer(), dst, data);
		}
	};

	switch (event_write_source) {
		case 0x01:
			if constexpr (sizeof(T) == sizeof(uint32_t)) {
				if (eop_event_type == 0x2f && cache_action == 0x00 && event_index == 0x06) {
					auto* dst = static_cast<uint32_t*>(dst_gpu_addr);
					SynchronizeGpu();
					Sync::ReadGds(*m_renderer.GetBufferCache().GetGdsBuffer(), dst, value & 0xffffu,
					              value >> 16u);
					Sync::WriteAtEndOfPipeGds32(m_submit_id, CurrentBuffer(), dst, value & 0xffffu,
					                            value >> 16u);
					if (with_interrupt) {
						m_renderer.TriggerInterrupt(m_interrupt_event_id, interrupt_context_id);
					}
					return;
				}
			} else if (eop_event_type == 0x04 && cache_action == 0x00 && event_index == 0x05) {
				write32(false);
				return;
			}
			break;
		case 0x02:
			if constexpr (sizeof(T) == sizeof(uint32_t)) {
				if (eop_event_type == 0x2f && event_index == 0x06) {
					switch (cache_action) {
						case 0x00: write32(false); return;
						case 0x38: write32(true); return;
						default: break;
					}
				}
			} else {
				auto write64 = [&](bool with_writeback) {
					auto* dst = static_cast<uint64_t*>(dst_gpu_addr);
					write_label(dst, &value, sizeof(value));

					if (with_interrupt) {
						if (with_writeback) {
							Sync::WriteAtEndOfPipeWithInterruptWriteBack64(
							    m_submit_id, CurrentBuffer(), dst, value, m_interrupt_event_id,
							    interrupt_context_id);
						} else {
							Sync::WriteAtEndOfPipeWithInterrupt64(m_submit_id, CurrentBuffer(), dst,
							                                      value, m_interrupt_event_id,
							                                      interrupt_context_id);
						}
					} else if (with_writeback) {
						Sync::WriteAtEndOfPipeWithWriteBack64(m_submit_id, CurrentBuffer(), dst,
						                                      value);
					} else {
						Sync::WriteAtEndOfPipe64(m_submit_id, CurrentBuffer(), dst, value);
					}
				};

				switch (cache_action) {
					case 0x00:
						switch (eop_event_type) {
							case 0x04:
								if (event_index == 0x05) {
									write64(false);
									return;
								}
								break;
							case 0x14:
							case 0x28:
								if (event_index == 0x00) {
									write64(false);
									return;
								}
								break;
							case 0x2b:
							case 0x2d:
							case 0x2f:
							case 0x30:
								if (event_index == 0x00 && !with_interrupt) {
									write64(false);
									return;
								}
								break;
							default: break;
						}
						break;
					case 0x38:
						switch (eop_event_type) {
							case 0x04:
							case 0x14:
							case 0x28:
								if (((eop_event_type == 0x04 || eop_event_type == 0x28) &&
								     event_index == 0x05 && !with_interrupt) ||
								    (event_index == 0x00)) {
									write64(true);
									return;
								}
								break;
							case 0x2b:
							case 0x2d:
								if (event_index == 0x00 && !with_interrupt) {
									write64(true);
									return;
								}
								break;
							case 0x2f:
								if (event_index == 0x06 && !with_interrupt) {
									write64(true);
									return;
								}
								break;
							default: break;
						}
						break;
					case 0x3b:
						if (eop_event_type == 0x04 && event_index == 0x05 && with_interrupt) {
							write64(true);
							return;
						}
						break;
					default: break;
				}
			}
			break;
		case 0x04:
			if constexpr (sizeof(T) == sizeof(uint64_t)) {
				const auto clock = Sync::ReadReferenceClock();
				auto*      dst   = static_cast<uint64_t*>(dst_gpu_addr);
				WriteGuestMemory(dst, &clock, sizeof(clock));
				switch (cache_action) {
					case 0x00:
						if ((eop_event_type == 0x04 && event_index == 0x05) ||
						    (eop_event_type == 0x28 && event_index == 0x00)) {
							if (with_interrupt) {
								Sync::WriteAtEndOfPipeWithInterrupt64(
								    m_submit_id, CurrentBuffer(), dst, clock, m_interrupt_event_id,
								    interrupt_context_id);
							} else {
								Sync::WriteAtEndOfPipeClockCounter(m_submit_id, CurrentBuffer(),
								                                   dst, clock);
							}
							return;
						}
						break;
					case 0x38:
						if ((eop_event_type == 0x04 &&
						     (event_index == 0x00 || event_index == 0x05)) ||
						    (eop_event_type == 0x28 && event_index == 0x00)) {
							if (with_interrupt) {
								Sync::WriteAtEndOfPipeWithInterruptWriteBack64(
								    m_submit_id, CurrentBuffer(), dst, clock, m_interrupt_event_id,
								    interrupt_context_id);
							} else {
								Sync::WriteAtEndOfPipeClockCounterWithWriteBack(
								    m_submit_id, CurrentBuffer(), dst, clock);
							}
							return;
						}
						break;
					default: break;
				}
			}
			break;
		default: break;
	}

	EXIT("unknown event type\n");
}

void CommandProcessor::WriteAtEndOfPipe32(uint32_t cache_policy, uint32_t event_write_dest,
                                          uint32_t eop_event_type, uint32_t cache_action,
                                          uint32_t event_index, uint32_t event_write_source,
                                          void* dst_gpu_addr, uint32_t value,
                                          uint32_t interrupt_selector,
                                          uint32_t interrupt_context_id) {
	WriteAtEndOfPipe(cache_policy, event_write_dest, eop_event_type, cache_action, event_index,
	                 event_write_source, dst_gpu_addr, value, interrupt_selector,
	                 interrupt_context_id);
}

void CommandProcessor::WriteAtEndOfPipe64(uint32_t cache_policy, uint32_t event_write_dest,
                                          uint32_t eop_event_type, uint32_t cache_action,
                                          uint32_t event_index, uint32_t event_write_source,
                                          void* dst_gpu_addr, uint64_t value,
                                          uint32_t interrupt_selector,
                                          uint32_t interrupt_context_id) {
	WriteAtEndOfPipe(cache_policy, event_write_dest, eop_event_type, cache_action, event_index,
	                 event_write_source, dst_gpu_addr, value, interrupt_selector,
	                 interrupt_context_id);
}

void CommandProcessor::EmitGlobalBarrier() {
	CheckBuffer();
	// In a run of guest buffer copies (everything recorded since its barrier is its copies) the
	// barrier waits for the run's end. The run already orders what came before it ahead of its copies, its copies
	// among themselves where they touch the same bytes (CopyRunHandle starts a new run), and its end orders the copies
	// ahead of what follows: through them, what came before too (one chain of dependencies). The game's linear copies
	// (cs_memset32, ~70 at the end of a frame) each followed by a compute partial flush made a run of their own each:
	// ~5 barriers a copy, drains in the GPU's frame tail (Latria turning in place, same process: 69.8 -> 70.8 fps).
	if (CurrentBuffer().InCopyRun()) return;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	{
		// KYTY_GLOBAL_BARRIER_DEDUPE: a barrier orders all earlier work in submission order, so
		// one with nothing recorded since the previous barrier of the same command buffer orders nothing new (draws
		// recorded as packets are work too).
		auto&      last_work = CurrentBuffer().BarrierWork();
		const auto work      = LocalVulkanRecording::RecordedWork();
		if (work == last_work && kyty_local_global_barrier_dedupe.load(std::memory_order_relaxed) != 0) {
			if (P7::Tracking()) P7::Add(P7::GlobalDedupeDrops); // (p7b: counted for the [p7] line)
			return;
		}
		last_work = work + 1; // this barrier's own recorded call
	}
#endif

	CensoPm4::RetagIf(0x46u, CensoPm4::KEvBarrier); // (r0: an EVENT_WRITE that records a barrier, apart in the census)
	// (tej-sinmutex) La sombra graba la barrera en SU buffer (grabador del hilo) sin el RenderMutex: nada compartido.
	std::optional<RenderLockGuard> lock;
	if (TejLag::NoMutex()) TejLag::Note(TejLag::BarFree);
	else lock.emplace(m_renderer.GetMutex());

	vk::MemoryBarrier2 barrier {};
	barrier.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	barrier.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite;
	barrier.dstStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	barrier.dstAccessMask = vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;

	vk::DependencyInfo dependency {};
	dependency.memoryBarrierCount = 1;
	dependency.pMemoryBarriers    = &barrier;
	GetScheduler().EndRendering();
	CurrentBuffer().HandleForFullBarrier().pipelineBarrier2(dependency);
}

void CommandProcessor::TriggerEopEventAtEndOfPipe(uint32_t interrupt_context_id) {
	if (m_foto_mt != nullptr) FotoMtEtiqueta(); // (int-tramos: sin acabar la pasada; la linea de abajo no hace nada entonces) [MT-EJECUTA]
	if (m_foto_mt != nullptr) FotoMtTermina(); // (etiqueta/interrupcion: el juego puede reescribir la DCB; la pasada antes acaba) // [MT-FOTO]
	CheckBuffer();
	// (KYTY_NATIVE_MEMORY: the event tells the game the work before is done: GpuResourceManager::NativeFlushGpuWrites.)
	if (!m_state_only) GetGpuResources().NativeFlushGpuWrites();

	Sync::TriggerEopEventAtEndOfPipe(CurrentBuffer(), m_interrupt_event_id, interrupt_context_id);
}

void CommandProcessor::BreakComputeChain() {
	// Guest synchronization may be implemented without a host command.
	// It still ends the compatibility profile's independent dispatch group.
	if (!GetScheduler().Active()) return;
	std::optional<RenderLockGuard> lock; // (tej-sinmutex: la sombra, su buffer, sin el RenderMutex)
	if (TejLag::NoMutex()) TejLag::Note(TejLag::BarFree);
	else lock.emplace(m_renderer.GetMutex());
	auto& buffer = CurrentBuffer();
	if (buffer.ComputeChainPending()) (void)buffer.Handle();
}

void CommandProcessor::TriggerEvent(uint32_t event_type, uint32_t event_index,
                                    uint64_t event_address) {
	// (A state pass: the occlusion counter a dump moves, nothing written.)
	if (m_state_only) {
		if (event_type == 0x00000039 && event_index == 0x00000001 && event_address != 0)
			m_synthetic_occlusion_counter = (m_synthetic_occlusion_counter + 1u) & ((1ull << 63u) - 1u);
		return;
	}
	if (GraphicsRunDebugDumpEnabled()) {
		LOGF("CommandProcessor::TriggerEvent()\n"
		     "\t event_type  = 0x%08" PRIx32 "\n"
		     "\t event_index = 0x%08" PRIx32 "\n"
		     "\t address     = 0x%016" PRIx64 "\n",
		     event_type, event_index, event_address);
	}

	const auto valid_cache_event_index = event_index == 0x00000000 || event_index == 0x00000007;
	switch (event_type) {
		// CsPartialFlush, GsPartialFlush, PsPartialFlush.
		case 0x00000007:
		case 0x0000000f:
		case 0x00000010: EmitGlobalBarrier(); break;
		// CbDbDataWritebackInvalidate, CbDataWritebackInvalidate.
		case 0x00000016:
		case 0x00000031:
			if (!valid_cache_event_index) {
				EXIT("unknown event type: 0x%08" PRIx32 ", 0x%08" PRIx32 "\n", event_type,
				     event_index);
			}
			EmitGlobalBarrier();
			break;
		// DbDataWritebackInvalidate, DbMetadataWritebackInvalidate, CbMetadataWritebackInvalidate.
		case 0x0000002a:
		case 0x0000002c:
		case 0x0000002e:
			if (!valid_cache_event_index) {
				EXIT("unknown event type: 0x%08" PRIx32 ", 0x%08" PRIx32 "\n", event_type,
				     event_index);
			}
			EmitGlobalBarrier();
			break;
		case 0x0000000d:
		case 0x0000000e:
		case 0x00000012:
		case 0x00000017:
		case 0x00000018:
		case 0x00000019:
		case 0x0000001a:
		case 0x0000001b:
		case 0x00000038:
		case 0x0000003a:
			LOGF("\t temporary: ignoring unsupported event_write type 0x%08" PRIx32
			     ", index 0x%08" PRIx32 "\n",
			     event_type, event_index);
			BreakComputeChain();
			break;
		case 0x00000039: {
			if (event_index != 0x00000001 || event_address == 0 || (event_address & 0x7u) != 0) {
				EXIT("invalid occlusion-counter dump: index=0x%08" PRIx32 ", address=0x%016" PRIx64
				     "\n",
				     event_index, event_address);
			}
			static std::once_flag warning_once;
			std::call_once(warning_once, [] {
				std::printf("Warning: game uses occlusion queries, which are currently treated as "
				            "always visible; GPU usage may be higher and FPS may be lower.\n");
			});

			// Until host occlusion queries are implemented, publish an always-visible result. The
			// PS5 layout contains one interleaved begin/end pair per DB, and bit 63 marks a result
			// ready.
			constexpr uint64_t ready_bit    = 1ull << 63u;
			constexpr uint64_t counter_mask = ready_bit - 1u;
			auto*              results      = reinterpret_cast<uint64_t*>(event_address);
			const auto         value        = ready_bit | m_synthetic_occlusion_counter;
			for (uint32_t db = 0; db < 16u; db++) {
				WriteGuestMemory(results + db * 2u, &value, sizeof(value));
			}
			m_synthetic_occlusion_counter = (m_synthetic_occlusion_counter + 1u) & counter_mask;
			break;
		}
		default:
			EXIT("unknown event type: 0x%08" PRIx32 ", 0x%08" PRIx32 "\n", event_type, event_index);
	}
}

void CommandProcessor::Flip() {
	if (m_foto_mt != nullptr) FotoMtTermina(); // (etiqueta/interrupcion: el juego puede reescribir la DCB; la pasada antes acaba) // [MT-FOTO]
	if (!m_state_only && DsCensoEscena::Mode() != 0) DsCensoEscena::OnFlip(); // (F5 pase 3: [censo-escena] cada 5 s)
	if (!m_state_only) CensoNativo::OnFlip(); // (censo-nativo: [censo-sombras-xpr] cada 5 s; off: one load)
	if (!m_state_only) SombrasCascadas::OnFlip(); // (sombras-lejanas: [sombras-cascadas] cada 300 flips; off: one load)
	if (!m_state_only) CensoSombrasXpr::OnFlip(); // (12-12 censo-xpr: linea cada 30 s; off: one load)
	if (!m_state_only && Spec::Current() == nullptr && Tej::Mode() != 0) Tej::OnRenderFlip(); // (tej F1c: latencia)
	NativeFlipSync(GetGpuResources(), m_state_only);
	RnEnvioGlue::Flip(GetScheduler(), m_state_only); // (rn-envio: fin del fotograma del que envia; apagado: una carga)
	if (!m_state_only) // (f5, KYTY_NATIVE_RENDER=map; f5b: the per-pass ceiling's windows read the GPU thread's times)
		NativeRender::Flip(LiveControl::g_render_idle_ns, LiveCensus::g_kind_cycles[LiveCensus::Submission]);
	if (!m_state_only && PostNativo::Mode() != 0) PostNativo::Flip(); // (postnativo)
	if (!m_state_only) PathTrace::Flip(); // (pt1, BB_PATHTRACING: its frame, calibrations and 5 s line; nothing when off)
	LiveControl::Flip();
	FrameCapture::OnFlip();
	CheckBuffer();
	// (As a CPU flip's preparation does: optimized builds in place, idle shader plans out of memory.)
	m_renderer.GetPipelineCache().PromoteFinished();

	if (GraphicsRunDebugDumpEnabled()) {
		LOGF("CommandProcessor::Flip()\n");
	}

	auto& command = CurrentBuffer();
	HudAnchor::NoteFlip();
	auto request = Sync::PrepareVideoOutFlip(command, m_flip.handle, m_flip.index, m_flip.flip_mode,
	                                         m_flip.flip_arg);
	LiveTrace::Event(LiveTrace::FlipSubmit, request);
	Sync::WriteAtEndOfPipeOnlyFlip(m_submit_id, command, m_flip.handle, m_flip.index,
	                               m_flip.flip_mode, m_flip.flip_arg, request);
	if (MedirCull::On() && !m_state_only) MedirCullMarca(GetScheduler(), MedirCull::MFinPost); // (medir-cull: fin del post/DLSS/UI)
	GetScheduler().Flush();
}

void CommandProcessor::Flip(void* dst_gpu_addr, uint32_t value) {
	if (m_foto_mt != nullptr) FotoMtTermina(); // (etiqueta/interrupcion: el juego puede reescribir la DCB; la pasada antes acaba) // [MT-FOTO]
	if (!m_state_only && Spec::Current() == nullptr && Tej::Mode() != 0) Tej::OnRenderFlip(); // (tej F1c: latencia)
	CheckBuffer();
	NativeFlipSync(GetGpuResources(), m_state_only);
	RnEnvioGlue::Flip(GetScheduler(), m_state_only); // (rn-envio: fin del fotograma del que envia; apagado: una carga)

	if (GraphicsRunDebugDumpEnabled()) {
		LOGF("CommandProcessor::Flip()\n"
		     "\t dst_gpu_addr = 0x%016" PRIx64 "\n"
		     "\t value        = 0x%08" PRIx32 "\n",
		     reinterpret_cast<uint64_t>(dst_gpu_addr), value);
	}

	std::memcpy(dst_gpu_addr, &value, sizeof(value));
	if (Scout::Running()) [[unlikely]] Scout::NoteHostWrite(reinterpret_cast<uint64_t>(dst_gpu_addr), sizeof(value)); // (weave)
	auto& command = CurrentBuffer();
	HudAnchor::NoteFlip();
	auto request = Sync::PrepareVideoOutFlip(command, m_flip.handle, m_flip.index, m_flip.flip_mode,
	                                         m_flip.flip_arg);
	LiveTrace::Event(LiveTrace::FlipSubmit, request);
	Sync::WriteAtEndOfPipeWithFlip32(m_submit_id, command, static_cast<uint32_t*>(dst_gpu_addr),
	                                 value, m_flip.handle, m_flip.index, m_flip.flip_mode,
	                                 m_flip.flip_arg, request);
	if (MedirCull::On() && !m_state_only) MedirCullMarca(GetScheduler(), MedirCull::MFinPost); // (medir-cull: fin del post/DLSS/UI)
	GetScheduler().Flush();
}

void CommandProcessor::FlipWithInterrupt(uint32_t eop_event_type, uint32_t cache_action,
                                         void* dst_gpu_addr, uint32_t value) {
	if (m_foto_mt != nullptr) FotoMtTermina(); // (etiqueta/interrupcion: el juego puede reescribir la DCB; la pasada antes acaba) // [MT-FOTO]
	CheckBuffer();
	NativeFlipSync(GetGpuResources(), m_state_only);
	RnEnvioGlue::Flip(GetScheduler(), m_state_only); // (rn-envio: fin del fotograma del que envia; apagado: una carga)

	if (GraphicsRunDebugDumpEnabled()) {
		LOGF("CommandProcessor::FlipWithInterrupt()\n"
		     "\t eop_event_type      = 0x%08" PRIx32 "\n"
		     "\t cache_action        = 0x%08" PRIx32 "\n"
		     "\t dst_gpu_addr        = 0x%016" PRIx64 "\n"
		     "\t value               = 0x%08" PRIx32 "\n",
		     eop_event_type, cache_action, reinterpret_cast<uint64_t>(dst_gpu_addr), value);
	}

	if (eop_event_type != 0x00000004 || cache_action != 0x00000038) {
		EXIT("unknown event type\n");
	}
	std::memcpy(dst_gpu_addr, &value, sizeof(value));
	if (Scout::Running()) [[unlikely]] Scout::NoteHostWrite(reinterpret_cast<uint64_t>(dst_gpu_addr), sizeof(value)); // (weave)
	auto& command = CurrentBuffer();
	HudAnchor::NoteFlip();
	auto request = Sync::PrepareVideoOutFlip(command, m_flip.handle, m_flip.index, m_flip.flip_mode,
	                                         m_flip.flip_arg);
	LiveTrace::Event(LiveTrace::FlipSubmit, request);
	Sync::WriteAtEndOfPipeWithInterruptWriteBackFlip32(
	    m_submit_id, command, static_cast<uint32_t*>(dst_gpu_addr), value, m_flip.handle,
	    m_flip.index, m_flip.flip_mode, m_flip.flip_arg, request, m_interrupt_event_id);
	if (MedirCull::On() && !m_state_only) MedirCullMarca(GetScheduler(), MedirCull::MFinPost); // (medir-cull: fin del post/DLSS/UI)
	GetScheduler().Flush();
}

void CommandProcessor::PrepareCpuFlip(uint64_t request_id) {
	CheckBuffer();
	NativeFlipSync(GetGpuResources(), m_state_only);
	RnEnvioGlue::Flip(GetScheduler(), m_state_only); // (rn-envio: fin del fotograma del que envia; apagado: una carga)
	if (g_current_processor != nullptr) {
		EXIT("invalid graphics-thread CPU flip preparation\n");
	}
	struct ProcessorScope {
		explicit ProcessorScope(CommandProcessor& processor) { g_current_processor = &processor; }
		~ProcessorScope() { g_current_processor = nullptr; }
	};
	ProcessorScope processor_scope(*this);

	LiveTrace::Event(LiveTrace::FlipSubmit, request_id, 1);
	HudAnchor::NoteFlip();
	m_renderer.GetVideoOut().PrepareFlip(request_id, CurrentBuffer());
	if (MedirCull::On() && !m_state_only) MedirCullMarca(GetScheduler(), MedirCull::MFinPost); // (medir-cull: fin del post/DLSS/UI)
	GetScheduler().Flush();
	m_renderer.GetVideoOut().CompleteFlip(request_id);
}

void CommandProcessor::SynchronizeGpu() {
	GetScheduler().Finish();
}

bool GuestGpu::IsGpuThread() noexcept {
	return g_gpu_thread;
}

static thread_local bool g_speculation_thread = false;

bool GuestGpu::IsTranslatingThread() noexcept {
	return g_gpu_thread || g_speculation_thread;
}

void GuestGpu::SetSpeculationThread(bool speculation) noexcept {
	g_speculation_thread = speculation;
}

void GuestGpu::SetOfflineGpuThread(bool gpu_thread) noexcept {
	g_gpu_thread = gpu_thread;
}


// (prep-mt, KYTY_PREP_MT) El trabajador de la preparacion (src/local/prep-mt.h).
} // namespace Libs::Graphics

void PrepMt::Worker::Begin(Libs::Graphics::RenderContext& r, const Libs::Graphics::CommandProcessor& start,
                           std::span<const uint32_t> commands) {
	using namespace Libs::Graphics;
	const uint64_t t0 = NowNs();
	if (!m_thread.joinable()) {
		m_r    = &r;
		m_pass = std::make_unique<CommandProcessor>(r, 0);
		m_pass->SetStateOnly(true);
		m_shadow = new Speculation(r, Speculation::ShadowTag {}, 6, 1, 1); // (aqui, en el hilo de render, como tej)
		PrepMtNotas::g_on.store(1, std::memory_order_release); // (desde aqui se anotan las escrituras del emulador)
		m_thread = std::thread([this] { Run(); });
	}
	if (m_active) End();
	// (El trabajador esta fuera: End lo espero. Su procesador toma el estado del render al empezar la DCB.)
	m_pass->CopyStateFrom(start, false);
	m_job.commands = commands;
	m_job.cancel.store(0, std::memory_order_release);
	m_job.gen.fetch_add(1, std::memory_order_release);
	m_active = true;
	m_wake.fetch_add(1, std::memory_order_release);
	m_wake.notify_one();
	g_r.c[RBeginNs] += NowNs() - t0;
}

void PrepMt::Worker::End() {
	if (!m_active) return;
	const uint64_t t0 = NowNs();
	m_job.cancel.store(1, std::memory_order_seq_cst);
	if (m_job.busy.load(std::memory_order_seq_cst) != 0) {
		++g_r.c[REndWaits];
		for (uint32_t i = 0; m_job.busy.load(std::memory_order_seq_cst) != 0; ++i) {
			if (i < 2048) _mm_pause();
			else std::this_thread::yield();
		}
	}
	m_active = false;
	g_r.c[REndNs] += NowNs() - t0;
}

void PrepMt::Worker::Run() {
	using namespace Libs::Graphics;
	LocalPlatform::SetThreadName("Kyty.Prep");
	t_worker = true;
	// (Como el lector de tej: ejecutores y ranura propios, la pasada sin predecir dispatches, escrituras a un registro
	// propio que nadie lee.)
	m_shadow->ShadowThreadInit();
	Tej::t_no_predict = true;
	Spec::State record;
	uint64_t    seen_wake = 0, done_gen = 0;
	for (;;) {
		m_wake.wait(seen_wake, std::memory_order_acquire);
		seen_wake = m_wake.load(std::memory_order_acquire);
		// (Dekker con End: dentro, y la DCB sigue dada.)
		m_job.busy.store(1, std::memory_order_seq_cst);
		const uint64_t gen = m_job.gen.load(std::memory_order_acquire);
		if (m_job.cancel.load(std::memory_order_seq_cst) != 0 || gen == done_gen) {
			m_job.busy.store(0, std::memory_order_seq_cst);
			continue;
		}
		done_gen = gen;
		const uint64_t t0 = NowNs();
		WAdd(WJobs);
		for (auto& e: m_job.index) e.store(0, std::memory_order_relaxed);
		m_job.used_slots = 0;
		m_job.used_pool  = 0;
		m_job.ready_gen.store(gen, std::memory_order_release);
		m_pass->SetChunking(0);
		m_pass->SetFlip({});
		record.Clear();
		Spec::t_record = &record;
		Pm4Execution execution;
		(void)m_pass->Process(execution, m_job.commands);
		Spec::t_record = nullptr;
		Spec::LeavePackets();
		WAdd(WPassNs, NowNs() - t0);
		m_job.busy.store(0, std::memory_order_seq_cst);
	}
}

namespace Libs::Graphics {
} // namespace Libs::Graphics
