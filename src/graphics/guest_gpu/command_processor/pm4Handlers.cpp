#include "common/assert.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "common/stringUtils.h"
#include "graphics/guest_gpu/command_processor/commandProcessor.h"
#include "graphics/guest_gpu/command_processor/pm4Dispatch.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/presentation/videoOut.h"
#include "graphics/presentation/window.h"
#include "graphics/shader/shader.h"
#include "kernel/memory.h"
#include "libs/agc.h"
#include "libs/errno.h"
#include "live-census.h"
#include "live-counters.h"
#include "local/medir-lotes.h" // (medir-lotes, KYTY_MEDIR_LOTES)
#include "native/native-render.h" // (f5, KYTY_NATIVE_RENDER)
#include "native/g1-probe.h" // (g1, KYTY_G1_PROBE / KYTY_G1_STATE)
#include "draw-state-observer.h" // (g1: the observer's generation, native/state-cache.inc)
#include <xxhash.h> // (g1)
#include "otros2.h" // (otros2)
#include "local/repite-medida.h" // (repite-medida, KYTY_REPITE_MEDIDA=1)
#include "local/redundancia.h" // (redundancia, KYTY_REDUNDANCIA)
#include "speculation-state.h"
#include "common/guardedCopy.h" // (GuardTable, copiado/adaptado de DevList1454/KytyPS5 weave-base) // [MT-WEAVE]

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <type_traits>
#include <vector>

#define KYTY_HW_CTX_PARSER_ARGS                                                                    \
	[[maybe_unused]] CommandProcessor &cp, uint32_t cmd_id, [[maybe_unused]] uint32_t cmd_offset,  \
	    const uint32_t *buffer, [[maybe_unused]] uint32_t dw
#define KYTY_HW_UC_PARSER_ARGS                                                                     \
	[[maybe_unused]] CommandProcessor &cp, uint32_t cmd_id, [[maybe_unused]] uint32_t cmd_offset,  \
	    const uint32_t *buffer, [[maybe_unused]] uint32_t dw
#define KYTY_HW_SH_PARSER_ARGS                                                                     \
	[[maybe_unused]] CommandProcessor &cp, uint32_t cmd_id, [[maybe_unused]] uint32_t cmd_offset,  \
	    const uint32_t *buffer, [[maybe_unused]] uint32_t dw

#define KYTY_HW_CTX_PARSER(f) uint32_t f(KYTY_HW_CTX_PARSER_ARGS)
#define KYTY_HW_UC_PARSER(f)  uint32_t f(KYTY_HW_UC_PARSER_ARGS)
#define KYTY_HW_SH_PARSER(f)  uint32_t f(KYTY_HW_SH_PARSER_ARGS)

#define KYTY_HW_CTX_INDIRECT_ARGS                                                                  \
	CommandProcessor &cp, [[maybe_unused]] uint32_t cmd_offset, uint32_t value
#define KYTY_HW_UC_INDIRECT_ARGS                                                                   \
	CommandProcessor &cp, [[maybe_unused]] uint32_t cmd_offset, uint32_t value
#define KYTY_HW_SH_INDIRECT_ARGS                                                                   \
	CommandProcessor &cp, [[maybe_unused]] uint32_t cmd_offset, uint32_t value

#define KYTY_CP_OP_PARSER_ARGS                                                                     \
	[[maybe_unused]] CommandProcessor &cp, [[maybe_unused]] uint32_t cmd_id,                       \
	    [[maybe_unused]] const uint32_t *buffer, [[maybe_unused]] uint32_t dw,                     \
	    [[maybe_unused]] uint32_t num_dw
#define KYTY_CP_OP_PARSER(f) uint32_t f(KYTY_CP_OP_PARSER_ARGS)

// (sombras26) registros PA_SU_POLY_OFFSET_* que llegan en un SET_CONTEXT_REG que empieza en DB_ALPHA_TO_MASK (fuera de
// los namespaces: lo lee dsSombrasNativas.inc). KYTY_POF_TRAS_ALPHA=0: se tiran como antes (solo se cuentan).
std::atomic<uint64_t> g_kyty_pof_tras_alpha {0};
// (sombras29, KYTY_RN_SOMBRAS_CULPABLE=1) quien escribio por ultima vez PA_SU_POLY_OFFSET_* (0..5) / PA_SU_SC_MODE_CNTL (6):
// [0] direccion (palabra del SET_CONTEXT_REG en la DCB, o el bloque de SET_CONTEXT_REG_INDIRECT), [1] tipo (1 directo,
// 2 indirecto) | envio << 8, [2] valor. Lo imprime dsSombrasNativas.inc en el punto de inicio de cada cascada.
std::atomic<uint64_t> g_kyty_ras_quien[7][3] {};
std::atomic<uint64_t> g_kyty_ras_envio {0};
static thread_local uint64_t t_ras_src = 0, t_ras_kind = 0;
[[nodiscard]] static bool RasQuienOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_CULPABLE"); return v != nullptr && v[0] == '1'; }();
	return on;
}
static void RasQuien(uint32_t i, uint32_t value) {
	if (!RasQuienOn() || i >= 7) return;
	g_kyty_ras_quien[i][0].store(t_ras_src, std::memory_order_relaxed);
	g_kyty_ras_quien[i][1].store(t_ras_kind | g_kyty_ras_envio.load(std::memory_order_relaxed) << 8u, std::memory_order_relaxed);
	g_kyty_ras_quien[i][2].store(value, std::memory_order_relaxed);
}
[[nodiscard]] static bool PofTrasAlphaOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_POF_TRAS_ALPHA"); return v == nullptr || v[0] != '0'; }();
	return on;
}

namespace Libs::Graphics {

namespace {

constexpr uint32_t GcrGl2MetadataInvalidate = 1u << 1u;
constexpr uint32_t GcrGl0VectorInvalidate   = 1u << 2u;
constexpr uint32_t GcrGl1Invalidate         = 1u << 3u;
constexpr uint32_t GcrGl2Unshared           = 1u << 4u;
constexpr uint32_t GcrGl2Invalidate         = 1u << 8u;
constexpr uint32_t GcrGl2Writeback          = 1u << 9u;
constexpr uint32_t GcrOrder012              = 1u << 10u;
constexpr uint32_t GcrOrder210              = 2u << 10u;
constexpr uint32_t GcrKnownMask             = GcrGl2MetadataInvalidate | GcrGl0VectorInvalidate |
                                              GcrGl1Invalidate | GcrGl2Unshared | GcrGl2Invalidate |
                                              GcrGl2Writeback | GcrOrder012 | GcrOrder210;
constexpr uint32_t RegisterSelectorMask     = 0x70000000u;

constexpr uint32_t NormalizeRegisterOffset(uint32_t raw_offset) {
	return raw_offset & ~RegisterSelectorMask;
}

// Indirect register tables and indirect command buffers can be written by the GPU (GPU-driven
// rendering writes per-draw data in compute passes). Like the indirect draw arguments, bring
// GPU-written bytes back before the command processor reads guest memory; without it a table
// read before its first download is all zeros (an "unknown register 0" crash at startup).
// False when a speculative translation refused it (speculation-state.h): the packet applies nothing.
[[nodiscard]] bool SyncCommandMemory(uint64_t address, uint64_t bytes, const char* what) {
#ifdef KYTY_LOCAL_VULKAN_RECORDING // [MT-WEAVE]
	// Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2), pm4Handlers.cpp SyncCommandMemory: nada se sincroniza
	// fuera del hilo de la GPU. El lector y los workers del weave leen la tabla en la copia comprobada de GuardTable; la
	// descarga de la GPU y los contadores son del hilo de la GPU. (KYTY_WEAVE apagado: OffGpuThread false, identico.)
	if (Weave::OffGpuThread()) return true; // [MT-WEAVE]
#endif // [MT-WEAVE]
	LiveCounters::Add(LiveCounters::IndirectTables);
	LiveCensus::Scope census(LiveCensus::CommandSync, 0, 0);
	if (!Libs::LibKernel::Memory::SyncGpuCleanBacking(address, bytes)) {
		static std::atomic<uint32_t> logs {0};
		if (logs.fetch_add(1, std::memory_order_relaxed) < 16) {
			LOGF("%s: failed to synchronise 0x%016" PRIx64 " (+%" PRIu64
			     " bytes; image-owned range, reading guest memory)\n",
			     what, address, bytes);
		}
	}
	const auto* spec = Spec::Current();
	return spec == nullptr || spec->refused == nullptr;
}

// Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2), pm4Handlers.cpp GuardTable. Fuera del hilo de la GPU (el
// lector y los workers del weave), una tabla de registros SET_*_REG_INDIRECT leida UNA vez en una copia comprobada, y
// el manejador aplica los pares de esa copia, no la memoria del juego en vivo (que el juego o la GPU pueden reescribir
// entre la lectura del lector y la del hilo de la GPU). La copia ya hecha por el worker para el observador
// (t_indirect_table_copy, con su clave: paquete, tabla, pares) se toma sin copiar otra vez. La copia se comprueba como
// tabla de su banco (`bank`: 0 contexto, 1 SH, 2 uconfig): una entrada fuera del banco = no es una tabla, no se aplica
// nada de ella (los registros del lector quedan distintos y el hilo de la GPU lo ve al comparar). Adaptacion: este
// emulador no tiene el WriteGuard::GuardedBacking del fork; se lee primero por la vista del backing (sin faltas, como el
// worker en weave-reader.inc) y si no, con Common::GuardedCopy. En el hilo de la GPU y con KYTY_WEAVE apagado no hace
// nada (identico).
[[nodiscard]] bool GuardTable(uint32_t*& table, uint32_t pairs, uint32_t bank, const uint32_t* packet) { // [MT-WEAVE]
#ifdef KYTY_LOCAL_VULKAN_RECORDING // [MT-WEAVE]
	if (!Weave::OffGpuThread()) return true; // [MT-WEAVE]
	thread_local std::vector<uint32_t> copy; // [MT-WEAVE]
	uint32_t*                          words = nullptr; // [MT-WEAVE]
	auto&      early = t_indirect_table_copy; // [MT-WEAVE]
	const bool keyed = early.packet == packet && early.table == reinterpret_cast<uint64_t>(table) && early.pairs == pairs; // [MT-WEAVE]
	if (keyed && early.shared) { // [MT-WEAVE]
		early.packet = nullptr; // [MT-WEAVE]
		words        = early.words.data(); // [MT-WEAVE]
	} else { // [MT-WEAVE]
		copy.resize(size_t {pairs} * 2u); // [MT-WEAVE]
		words = copy.data(); // [MT-WEAVE]
		const uint64_t address = reinterpret_cast<uint64_t>(table); // [MT-WEAVE]
		if (!Libs::LibKernel::Memory::TryReadBackingWorker(address, words, uint64_t {pairs} * 8u) && // [MT-WEAVE]
		    Common::GuardedCopy(words, table, uint64_t {pairs} * 8u) != 0) { // [MT-WEAVE]
			if (Spec::Current() != nullptr) Spec::Refuse("GPU-written guest memory"); // [MT-WEAVE]
			return false; // [MT-WEAVE]
		} // [MT-WEAVE]
		if (keyed) { // [MT-WEAVE]
			early.packet = nullptr; // [MT-WEAVE]
			if (std::memcmp(words, early.words.data(), uint64_t {pairs} * 8u) != 0) { // [MT-WEAVE]
				DrawStateObserver::Invalidate(); // [MT-WEAVE]
				LiveCounters::Add(LiveCounters::SpecIndirectTableChanged); // [MT-WEAVE]
			} // [MT-WEAVE]
		} // [MT-WEAVE]
	} // [MT-WEAVE]
	if (const uint32_t i = RegisterTableFirstPastBank(words, pairs, bank); i != pairs) { // [MT-WEAVE]
		static std::atomic<uint32_t> reports {0}; // [MT-WEAVE]
		if (reports.fetch_add(1, std::memory_order_relaxed) < 8) // [MT-WEAVE]
			std::printf("[weave] una tabla de registros en 0x%016llx no se aplica fuera del hilo de la GPU: la entrada %u de %u " // [MT-WEAVE]
			            "nombra el registro 0x%08x, fuera de su banco (%s)\n", // [MT-WEAVE]
			            static_cast<unsigned long long>(reinterpret_cast<uint64_t>(table)), i, pairs, words[size_t {i} * 2u], // [MT-WEAVE]
			            bank == 0 ? "contexto" : bank == 1 ? "sh" : "uconfig"); // [MT-WEAVE]
		if (Spec::Current() != nullptr) Spec::Refuse("indirect register table of other data"); // [MT-WEAVE]
		return false; // [MT-WEAVE]
	} // [MT-WEAVE]
	table = words; // [MT-WEAVE]
#else // [MT-WEAVE]
	(void)table, (void)pairs, (void)bank, (void)packet; // [MT-WEAVE]
#endif // [MT-WEAVE]
	return true; // [MT-WEAVE]
} // [MT-WEAVE]

// An entry of an indirect register table the emulator cannot apply: report the table once in a
// while and skip the entry (the hardware ignores writes to unused register slots).
void ReportIndirectRegister(const char* bank, uint64_t address, uint32_t count, uint32_t index,
                            uint32_t raw_offset, uint32_t value) {
	static std::atomic<uint32_t> reports {0};
	if (reports.fetch_add(1, std::memory_order_relaxed) >= 8) {
		return;
	}
	std::printf("warning: skipping indirect %s register table entry %u/%u at 0x%016" PRIx64
	            ": offset=0x%08x value=0x%08x\n",
	            bank, index, count, address, raw_offset, value);
	const auto* table = reinterpret_cast<const uint32_t*>(address);
	for (uint32_t j = 0; j < count && j < 16; j++) {
		std::printf("\t%s_indirect[%u] offset=0x%08x value=0x%08x\n", bank, j, table[j * 2],
		            table[j * 2 + 1]);
	}
	std::fflush(stdout);
}

bool ReleaseMemGcrNeedsBarrier(uint32_t eop_event_type, uint32_t gcr_cntl) {
	return eop_event_type != 0x28u ||
	       (gcr_cntl & (GcrGl2MetadataInvalidate | GcrGl0VectorInvalidate | GcrGl1Invalidate |
	                    GcrGl2Invalidate | GcrGl2Writeback)) != 0;
}

uint32_t ReleaseMemCacheActionFromGcr(uint32_t gcr_cntl) {
	return ((gcr_cntl & GcrGl2Writeback) != 0 ? 0x38u : 0x00u);
}

void LogUnknownReleaseMemGcr(uint32_t gcr_cntl) {
	const uint32_t unknown = (gcr_cntl & ~GcrKnownMask);
	if (unknown != 0) {
		LOGF("\t warning: release_mem uses unknown GCR bits: 0x%04" PRIx32 "\n", unknown);
	}
}

} // namespace

static HW::BlendControl DecodeBlendControl(uint32_t value) {
	HW::BlendControl r {};

	r.color_srcblend       = KYTY_PM4_GET(value, CB_BLEND0_CONTROL, COLOR_SRCBLEND);
	r.color_comb_fcn       = KYTY_PM4_GET(value, CB_BLEND0_CONTROL, COLOR_COMB_FCN);
	r.color_destblend      = KYTY_PM4_GET(value, CB_BLEND0_CONTROL, COLOR_DESTBLEND);
	r.alpha_srcblend       = KYTY_PM4_GET(value, CB_BLEND0_CONTROL, ALPHA_SRCBLEND);
	r.alpha_comb_fcn       = KYTY_PM4_GET(value, CB_BLEND0_CONTROL, ALPHA_COMB_FCN);
	r.alpha_destblend      = KYTY_PM4_GET(value, CB_BLEND0_CONTROL, ALPHA_DESTBLEND);
	r.separate_alpha_blend = KYTY_PM4_GET(value, CB_BLEND0_CONTROL, SEPARATE_ALPHA_BLEND) != 0;
	r.enable               = KYTY_PM4_GET(value, CB_BLEND0_CONTROL, ENABLE) != 0;

	return r;
}

static HW::ClipControl DecodeClipControl(uint32_t value) {
	HW::ClipControl r {};

	r.user_clip_planes          = KYTY_PM4_GET(value, PA_CL_CLIP_CNTL, UCP_ENA);
	r.user_clip_plane_mode      = KYTY_PM4_GET(value, PA_CL_CLIP_CNTL, PS_UCP_MODE);
	r.dx_clip_space             = KYTY_PM4_GET(value, PA_CL_CLIP_CNTL, DX_CLIP_SPACE_DEF) != 0;
	r.vertex_kill_any           = KYTY_PM4_GET(value, PA_CL_CLIP_CNTL, VTX_KILL_OR) != 0;
	r.min_z_clip_disable        = KYTY_PM4_GET(value, PA_CL_CLIP_CNTL, ZCLIP_NEAR_DISABLE) != 0;
	r.max_z_clip_disable        = KYTY_PM4_GET(value, PA_CL_CLIP_CNTL, ZCLIP_FAR_DISABLE) != 0;
	r.user_clip_plane_negate_y  = KYTY_PM4_GET(value, PA_CL_CLIP_CNTL, PS_UCP_Y_SCALE_NEG) != 0;
	r.clip_disable              = KYTY_PM4_GET(value, PA_CL_CLIP_CNTL, CLIP_DISABLE) != 0;
	r.user_clip_plane_cull_only = KYTY_PM4_GET(value, PA_CL_CLIP_CNTL, UCP_CULL_ONLY_ENA) != 0;
	r.cull_on_clipping_error_disable =
	    KYTY_PM4_GET(value, PA_CL_CLIP_CNTL, DIS_CLIP_ERR_DETECT) != 0;
	r.linear_attribute_clip_enable =
	    KYTY_PM4_GET(value, PA_CL_CLIP_CNTL, DX_LINEAR_ATTR_CLIP_ENA) != 0;
	r.force_viewport_index_from_vs_enable =
	    KYTY_PM4_GET(value, PA_CL_CLIP_CNTL, VTE_VPORT_PROVOKE_DISABLE) != 0;

	return r;
}

static HW::ColorControl DecodeColorControl(uint32_t value) {
	HW::ColorControl r {};
	r.mode = KYTY_PM4_GET(value, CB_COLOR_CONTROL, MODE);
	r.op   = KYTY_PM4_GET(value, CB_COLOR_CONTROL, ROP3);
	return r;
}

static HW::DepthControl DecodeDepthControl(uint32_t value) {
	HW::DepthControl r {};

	r.stencil_enable      = KYTY_PM4_GET(value, DB_DEPTH_CONTROL, STENCIL_ENABLE) != 0;
	r.z_enable            = KYTY_PM4_GET(value, DB_DEPTH_CONTROL, Z_ENABLE) != 0;
	r.z_write_enable      = KYTY_PM4_GET(value, DB_DEPTH_CONTROL, Z_WRITE_ENABLE) != 0;
	r.depth_bounds_enable = KYTY_PM4_GET(value, DB_DEPTH_CONTROL, DEPTH_BOUNDS_ENABLE) != 0;
	r.zfunc               = KYTY_PM4_GET(value, DB_DEPTH_CONTROL, ZFUNC);
	r.backface_enable     = KYTY_PM4_GET(value, DB_DEPTH_CONTROL, BACKFACE_ENABLE) != 0;
	r.stencilfunc         = KYTY_PM4_GET(value, DB_DEPTH_CONTROL, STENCILFUNC);
	r.stencilfunc_bf      = KYTY_PM4_GET(value, DB_DEPTH_CONTROL, STENCILFUNC_BF);

	return r;
}

static HW::ModeControl DecodeModeControl(uint32_t value) {
	HW::ModeControl r {};

	r.cull_front           = KYTY_PM4_GET(value, PA_SU_SC_MODE_CNTL, CULL_FRONT) != 0;
	r.cull_back            = KYTY_PM4_GET(value, PA_SU_SC_MODE_CNTL, CULL_BACK) != 0;
	r.face                 = KYTY_PM4_GET(value, PA_SU_SC_MODE_CNTL, FACE) != 0;
	r.poly_mode            = KYTY_PM4_GET(value, PA_SU_SC_MODE_CNTL, POLY_MODE);
	r.polymode_front_ptype = KYTY_PM4_GET(value, PA_SU_SC_MODE_CNTL, POLYMODE_FRONT_PTYPE);
	r.polymode_back_ptype  = KYTY_PM4_GET(value, PA_SU_SC_MODE_CNTL, POLYMODE_BACK_PTYPE);
	r.poly_offset_front_enable =
	    KYTY_PM4_GET(value, PA_SU_SC_MODE_CNTL, POLY_OFFSET_FRONT_ENABLE) != 0;
	r.poly_offset_back_enable =
	    KYTY_PM4_GET(value, PA_SU_SC_MODE_CNTL, POLY_OFFSET_BACK_ENABLE) != 0;
	r.vtx_window_offset_enable =
	    KYTY_PM4_GET(value, PA_SU_SC_MODE_CNTL, VTX_WINDOW_OFFSET_ENABLE) != 0;
	r.provoking_vtx_last = KYTY_PM4_GET(value, PA_SU_SC_MODE_CNTL, PROVOKING_VTX_LAST) != 0;
	r.persp_corr_dis     = KYTY_PM4_GET(value, PA_SU_SC_MODE_CNTL, PERSP_CORR_DIS) != 0;

	return r;
}

static HW::RenderControl DecodeRenderControl(uint32_t value) {
	HW::RenderControl r {};

	r.depth_clear_enable   = KYTY_PM4_GET(value, DB_RENDER_CONTROL, DEPTH_CLEAR_ENABLE) != 0;
	r.stencil_clear_enable = KYTY_PM4_GET(value, DB_RENDER_CONTROL, STENCIL_CLEAR_ENABLE) != 0;
	r.resummarize_enable   = KYTY_PM4_GET(value, DB_RENDER_CONTROL, RESUMMARIZE_ENABLE) != 0;
	r.stencil_compress_disable =
	    KYTY_PM4_GET(value, DB_RENDER_CONTROL, STENCIL_COMPRESS_DISABLE) != 0;
	r.depth_compress_disable = KYTY_PM4_GET(value, DB_RENDER_CONTROL, DEPTH_COMPRESS_DISABLE) != 0;
	r.copy_depth_to_color = KYTY_PM4_GET(value, DB_RENDER_CONTROL, COPY_DEPTH_TO_COLOR) != 0;
	r.copy_stencil_to_color =
	    KYTY_PM4_GET(value, DB_RENDER_CONTROL, COPY_STENCIL_TO_COLOR) != 0;
	r.copy_centroid          = KYTY_PM4_GET(value, DB_RENDER_CONTROL, COPY_CENTROID) != 0;
	r.copy_sample            = KYTY_PM4_GET(value, DB_RENDER_CONTROL, COPY_SAMPLE);
	// (crash9) COPY_DEPTH/STENCIL_TO_COLOR: the next draw copies the depth/stencil surface into color target 0;
	// RenderExecutor::DepthToColorCopy does it (log 20261208-062953-502: Boss Rush, viaje a m02_02, fatal aqui).

	return r;
}

static HW::ScanModeControl DecodeScanModeControl(uint32_t value) {
	HW::ScanModeControl r {};

	r.msaa_enable          = KYTY_PM4_GET(value, PA_SC_MODE_CNTL_0, MSAA_ENABLE) != 0;
	r.vport_scissor_enable = KYTY_PM4_GET(value, PA_SC_MODE_CNTL_0, VPORT_SCISSOR_ENABLE) != 0;
	r.line_stipple_enable  = KYTY_PM4_GET(value, PA_SC_MODE_CNTL_0, LINE_STIPPLE_ENABLE) != 0;

	return r;
}

static HW::StencilControl DecodeStencilControl(uint32_t value) {
	HW::StencilControl r {};

	r.stencil_fail     = KYTY_PM4_GET(value, DB_STENCIL_CONTROL, STENCILFAIL);
	r.stencil_zpass    = KYTY_PM4_GET(value, DB_STENCIL_CONTROL, STENCILZPASS);
	r.stencil_zfail    = KYTY_PM4_GET(value, DB_STENCIL_CONTROL, STENCILZFAIL);
	r.stencil_fail_bf  = KYTY_PM4_GET(value, DB_STENCIL_CONTROL, STENCILFAIL_BF);
	r.stencil_zpass_bf = KYTY_PM4_GET(value, DB_STENCIL_CONTROL, STENCILZPASS_BF);
	r.stencil_zfail_bf = KYTY_PM4_GET(value, DB_STENCIL_CONTROL, STENCILZFAIL_BF);

	return r;
}

// (render-nativo F3, native/rn/rn-depth-gbuffer-verificar.h) Los decodificadores de arriba, para VERIFICAR la lista
// nativa con exactamente la misma decodificacion que el camino PM4 (solo lectura; nada los llama si esta apagado).
namespace RnDec {
HW::BlendControl   Blend(uint32_t value) { return DecodeBlendControl(value); }
HW::DepthControl   Depth(uint32_t value) { return DecodeDepthControl(value); }
HW::StencilControl Stencil(uint32_t value) { return DecodeStencilControl(value); }
HW::ModeControl    Mode(uint32_t value) { return DecodeModeControl(value); }
HW::ColorControl   Color(uint32_t value) { return DecodeColorControl(value); }
HW::ColorInfo      Info(uint32_t value) { // (= HwCtxSetColorInfo y su version indirecta)
	HW::ColorInfo r;
	r.format        = static_cast<Prospero::ChannelLayout>(KYTY_PM4_GET(value, CB_COLOR0_INFO, FORMAT));
	r.channel_type  = static_cast<Prospero::ChannelType>(KYTY_PM4_GET(value, CB_COLOR0_INFO, NUMBER_TYPE));
	r.channel_order = static_cast<Prospero::ChannelOrder>(KYTY_PM4_GET(value, CB_COLOR0_INFO, COMP_SWAP));
	r.cmask_fast_clear_enable        = KYTY_PM4_GET(value, CB_COLOR0_INFO, FAST_CLEAR) != 0;
	r.fmask_compression_enable       = KYTY_PM4_GET(value, CB_COLOR0_INFO, COMPRESSION) != 0;
	r.blend_clamp                    = KYTY_PM4_GET(value, CB_COLOR0_INFO, BLEND_CLAMP) != 0;
	r.blend_bypass                   = KYTY_PM4_GET(value, CB_COLOR0_INFO, BLEND_BYPASS) != 0;
	r.round_mode                     = KYTY_PM4_GET(value, CB_COLOR0_INFO, ROUND_MODE) != 0;
	r.fmask_data_compression_disable = KYTY_PM4_GET(value, CB_COLOR0_INFO, FMASK_COMPRESSION_DISABLE) != 0;
	r.fmask_one_frag_mode            = KYTY_PM4_GET(value, CB_COLOR0_INFO, FMASK_COMPRESS_1FRAG_ONLY) != 0;
	r.dcc_compression_enable         = KYTY_PM4_GET(value, CB_COLOR0_INFO, DCC_ENABLE) != 0;
	return r;
}
} // namespace RnDec

static HW::AaConfig ParseAaConfig(uint32_t value) {
	HW::AaConfig r;

	r.msaa_num_samples      = KYTY_PM4_GET(value, PA_SC_AA_CONFIG, MSAA_NUM_SAMPLES);
	r.aa_mask_centroid_dtmn = KYTY_PM4_GET(value, PA_SC_AA_CONFIG, AA_MASK_CENTROID_DTMN) != 0;
	r.max_sample_dist       = KYTY_PM4_GET(value, PA_SC_AA_CONFIG, MAX_SAMPLE_DIST);
	r.msaa_exposed_samples  = KYTY_PM4_GET(value, PA_SC_AA_CONFIG, MSAA_EXPOSED_SAMPLES);

	return r;
}

KYTY_HW_CTX_PARSER(HwCtxSetAaConfig) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::PA_SC_AA_CONFIG);

	cp.GetCtx().SetAaConfig(ParseAaConfig(buffer[0]));

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetAaSampleControl) {
	if (cmd_id == 0xc0016900 && cmd_offset >= Pm4::PA_SC_AA_SAMPLE_LOCS_PIXEL_X0Y0_0 &&
	    cmd_offset < Pm4::PA_SC_AA_SAMPLE_LOCS_PIXEL_X0Y0_0 + 16) {
		auto r = cp.GetCtx().GetAaSampleControl();
		r.locations[cmd_offset - Pm4::PA_SC_AA_SAMPLE_LOCS_PIXEL_X0Y0_0] = buffer[0];
		cp.GetCtx().SetAaSampleControl(r);
		return 1;
	}

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0106900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::PA_SC_AA_SAMPLE_LOCS_PIXEL_X0Y0_0);

	uint32_t count = 1;

	if (dw >= 20 && buffer[16] == 0xc0026900 && buffer[17] == Pm4::PA_SC_CENTROID_PRIORITY_0) {
		count = 20;

		HW::AaSampleControl r;

		memcpy(r.locations, buffer, static_cast<size_t>(16) * 4);

		r.centroid_priority =
		    static_cast<uint64_t>(buffer[18]) | (static_cast<uint64_t>(buffer[19]) << 32u);

		cp.GetCtx().SetAaSampleControl(r);
	} else {
		KYTY_NOT_IMPLEMENTED;
	}

	return count;
}

KYTY_HW_CTX_PARSER(HwCtxSetCentroidPriority) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;
	auto r          = cp.GetCtx().GetAaSampleControl();

	for (uint32_t i = 0; i < num_values; i++) {
		auto offset = cmd_offset + i;
		switch (offset) {
			case Pm4::PA_SC_CENTROID_PRIORITY_0:
				r.centroid_priority = (r.centroid_priority & 0xffffffff00000000ull) | buffer[i];
				break;
			case Pm4::PA_SC_CENTROID_PRIORITY_1:
				r.centroid_priority = (r.centroid_priority & 0x00000000ffffffffull) |
				                      (static_cast<uint64_t>(buffer[i]) << 32u);
				break;
			default: break;
		}
	}

	cp.GetCtx().SetAaSampleControl(r);

	return num_values;
}

static void HwCtxIgnoreAaMaskRegister([[maybe_unused]] uint32_t cmd_offset,
                                      [[maybe_unused]] uint32_t value) {}

static void HwCtxIgnoreAlphaToMaskRegister([[maybe_unused]] uint32_t value) {}

static void HwCtxIgnoreDisabledUserClipPlane(CommandProcessor& cp, uint32_t value) {
	EXIT_NOT_IMPLEMENTED(value != 0 || cp.GetCtx().GetClipControl().user_clip_planes != 0);
}

static void HwCtxIgnoreDrawPayloadControl([[maybe_unused]] uint32_t value) {}

static void HwCtxIgnoreObjprimIdControl([[maybe_unused]] uint32_t value) {}

static void HwCtxIgnorePrimitiveIdReset([[maybe_unused]] uint32_t value) {}

static void HwCtxIgnoreVtxControl([[maybe_unused]] uint32_t value) {}

static void HwCtxSetDepthBoundsRegister(CommandProcessor& cp, uint32_t cmd_offset, uint32_t value) {
	auto& ctx    = cp.GetCtx();
	auto  fvalue = *reinterpret_cast<const float*>(&value);

	switch (cmd_offset) {
		case Pm4::DB_DEPTH_BOUNDS_MIN: ctx.SetDepthBoundsMin(fvalue); break;
		case Pm4::DB_DEPTH_BOUNDS_MAX: ctx.SetDepthBoundsMax(fvalue); break;
		default: EXIT("unknown depth bounds register: 0x%08" PRIx32 "\n", cmd_offset);
	}
}

static void HwCtxSetDepthMetadataRegister(CommandProcessor& cp, uint32_t cmd_offset,
                                         uint32_t value) {
	if (cmd_offset == Pm4::DB_RENDER_OVERRIDE) {
		HW::DepthRenderOverride control;
		control.force_z_valid       = (value & 0x20000000u) != 0;
		control.force_z_dirty       = (value & 0x08000000u) != 0;
		control.force_stencil_valid = (value & 0x40000000u) != 0;
		control.force_stencil_dirty = (value & 0x10000000u) != 0;
		cp.GetCtx().SetDepthRenderOverride(control);
	}
}

static void HwCtxIgnoreFovWindow([[maybe_unused]] uint32_t value) {}

static void HwCtxIgnoreFsrRegister([[maybe_unused]] uint32_t cmd_offset,
                                   [[maybe_unused]] uint32_t value) {}

static void HwCtxIgnoreScanModeControl1([[maybe_unused]] uint32_t value) {}

static void HwCtxIgnorePaScExtendedControl([[maybe_unused]] uint32_t cmd_offset,
                                           [[maybe_unused]] uint32_t value) {}

static void HwCtxIgnoreCbDccControl([[maybe_unused]] uint32_t value) {}

static void HwCtxIgnorePointState([[maybe_unused]] uint32_t cmd_offset,
                                  [[maybe_unused]] uint32_t value) {}

static void HwCtxIgnoreBorderColorTableAddr([[maybe_unused]] uint32_t cmd_offset,
                                            [[maybe_unused]] uint32_t value) {}

static void HwCtxIgnoreSpiTmpringSize(uint32_t value) {
	static std::atomic<uint32_t> log_count {0};
	if (log_count.fetch_add(1, std::memory_order_relaxed) < 4) {
		LOGF("\t temporary: accepting SPI_TMPRING_SIZE = 0x%08" PRIx32 "\n", value);
	}
}

KYTY_HW_CTX_PARSER(HwCtxSetSpiTmpringSize) {
	auto reg_num = (cmd_id >> 16u) & 0x3fffu;

	EXIT_NOT_IMPLEMENTED(reg_num != 1);

	HwCtxIgnoreSpiTmpringSize(buffer[0]);

	return 1;
}

static bool HwCtxIsFakeRegister(uint32_t cmd_offset) {
	switch (cmd_offset) {
		case Pm4::CX_NOP: return true;
		default: return false;
	}
}

// (Copiado de DevList1454/KytyPS5-DSW, GPL-2; lo usa el lector del weave, weave-reader.inc. Solo lectura: nada del
// camino normal la llama, KYTY_WEAVE=0 identico.)
uint32_t RegisterTableFirstPastBank(const uint32_t* words, uint32_t pairs, uint32_t bank) {
	for (uint32_t i = 0; i < pairs; ++i) {
		const uint32_t raw = words[size_t {i} * 2u];
		if (raw == 0xffffffffu) continue;
		const uint32_t offset = NormalizeRegisterOffset(raw);
		const bool     known  = bank == 0   ? offset < Pm4::CX_NUM || HwCtxIsFakeRegister(offset)
		                        : bank == 1 ? offset < Pm4::SH_NUM || offset == Pm4::SH_NOP
		                                    : offset < Pm4::UC_NUM || offset == Pm4::UC_NOP;
		if (!known) return i;
	}
	return pairs;
}

static void HwCtxIgnoreFakeRegister([[maybe_unused]] uint32_t cmd_offset,
                                    [[maybe_unused]] uint32_t value) {}

static bool HwCtxTrySetFakeRegister(uint32_t cmd_offset, uint32_t value) {
	if (!HwCtxIsFakeRegister(cmd_offset)) {
		return false;
	}

	if (cmd_offset != Pm4::CX_NOP) {
		HwCtxIgnoreFakeRegister(cmd_offset, value);
	}

	return true;
}

KYTY_HW_CTX_PARSER(HwCtxSetDepthBounds) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxSetDepthBoundsRegister(cp, cmd_offset + i, buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetDepthMetadataRegisters) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxSetDepthMetadataRegister(cp, cmd_offset + i, buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetBorderColorTableAddr) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxIgnoreBorderColorTableAddr(cmd_offset + i, buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetPaScExtendedControl) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxIgnorePaScExtendedControl(cmd_offset + i, buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetCbDccControl) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxIgnoreCbDccControl(buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetPointState) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxIgnorePointState(cmd_offset + i, buffer[i]);
	}

	return num_values;
}

static void HwCtxSetPolyOffsetRegister(CommandProcessor& cp, uint32_t cmd_offset, uint32_t value);

KYTY_HW_CTX_PARSER(HwCtxSetAlphaToMask) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		if (cmd_offset + i == Pm4::DB_ALPHA_TO_MASK) {
			cp.GetCtx().SetAlphaToMask(buffer[i]);
		} else if (cmd_offset + i >= Pm4::PA_SU_POLY_OFFSET_DB_FMT_CNTL && cmd_offset + i <= Pm4::PA_SU_POLY_OFFSET_BACK_OFFSET &&
		           PofTrasAlphaOn()) {
			// (sombras26) Un SET_CONTEXT_REG que empieza en DB_ALPHA_TO_MASK (0x2DC) y sigue por PA_SU_POLY_OFFSET_* (0x2DE..0x2E3):
			// la GPU pone todos los registros del paquete; antes los de sesgo se tiraban aqui (el sesgo seguia con el valor
			// anterior). La lista nativa (render-nativo.h, IT_SET_CONTEXT_REG) si los aplica: c2 salia con otra pendiente.
			HwCtxSetPolyOffsetRegister(cp, cmd_offset + i, buffer[i]);
			g_kyty_pof_tras_alpha.fetch_add(1, std::memory_order_relaxed);
		} else {
			if (cmd_offset + i >= Pm4::PA_SU_POLY_OFFSET_DB_FMT_CNTL && cmd_offset + i <= Pm4::PA_SU_POLY_OFFSET_BACK_OFFSET)
				g_kyty_pof_tras_alpha.fetch_add(1, std::memory_order_relaxed);
			HwCtxIgnoreAlphaToMaskRegister(buffer[i]);
		}
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetDrawPayloadControl) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxIgnoreDrawPayloadControl(buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetObjprimIdControl) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxIgnoreObjprimIdControl(buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetPrimitiveIdReset) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxIgnorePrimitiveIdReset(buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetVtxControl) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxIgnoreVtxControl(buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetFovWindow) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxIgnoreFovWindow(buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetScanModeControl1) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxIgnoreScanModeControl1(buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetAaMask) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxIgnoreAaMaskRegister(cmd_offset + i, buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetBlendControl) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);

	uint32_t param = (cmd_offset - Pm4::CB_BLEND0_CONTROL) / 1;

	cp.GetCtx().SetBlendControl(param, DecodeBlendControl(buffer[0]));

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetClipControl) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::PA_CL_CLIP_CNTL);

	cp.GetCtx().SetClipControl(DecodeClipControl(buffer[0]));

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetColorControl) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::CB_COLOR_CONTROL);

	cp.GetCtx().SetColorControl(DecodeColorControl(buffer[0]));

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetColorInfo) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0016900);

	uint32_t param = (cmd_offset - Pm4::CB_COLOR0_INFO) / 15;

	HW::ColorInfo r;
	r.format =
	    static_cast<Prospero::ChannelLayout>(KYTY_PM4_GET(buffer[0], CB_COLOR0_INFO, FORMAT));
	r.channel_type =
	    static_cast<Prospero::ChannelType>(KYTY_PM4_GET(buffer[0], CB_COLOR0_INFO, NUMBER_TYPE));
	r.channel_order =
	    static_cast<Prospero::ChannelOrder>(KYTY_PM4_GET(buffer[0], CB_COLOR0_INFO, COMP_SWAP));
	r.cmask_fast_clear_enable  = KYTY_PM4_GET(buffer[0], CB_COLOR0_INFO, FAST_CLEAR) != 0;
	r.fmask_compression_enable = KYTY_PM4_GET(buffer[0], CB_COLOR0_INFO, COMPRESSION) != 0;
	r.blend_clamp              = KYTY_PM4_GET(buffer[0], CB_COLOR0_INFO, BLEND_CLAMP) != 0;
	r.blend_bypass             = KYTY_PM4_GET(buffer[0], CB_COLOR0_INFO, BLEND_BYPASS) != 0;
	r.round_mode               = KYTY_PM4_GET(buffer[0], CB_COLOR0_INFO, ROUND_MODE) != 0;
	r.fmask_data_compression_disable =
	    KYTY_PM4_GET(buffer[0], CB_COLOR0_INFO, FMASK_COMPRESSION_DISABLE) != 0;
	r.fmask_one_frag_mode = KYTY_PM4_GET(buffer[0], CB_COLOR0_INFO, FMASK_COMPRESS_1FRAG_ONLY) != 0;
	r.dcc_compression_enable = KYTY_PM4_GET(buffer[0], CB_COLOR0_INFO, DCC_ENABLE) != 0;

	cp.GetCtx().SetColorInfo(param, r);

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetDepthClear) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::DB_DEPTH_CLEAR);

	cp.GetCtx().SetDepthClearValue(*reinterpret_cast<const float*>(buffer));

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetDepthControl) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::DB_DEPTH_CONTROL);

	cp.GetCtx().SetDepthControl(DecodeDepthControl(buffer[0]));

	return 1;
}

static void HwCtxSetDepthShadingRateEncodingRegister(CommandProcessor& cp, uint32_t value) {
	const auto shading_rate_encoding =
	    KYTY_PM4_GET(value, DB_SHADING_RATE_ENCODING, SHADING_RATE_ENCODING);
	EXIT_NOT_IMPLEMENTED(shading_rate_encoding > 2u);

	auto& ctx                       = cp.GetCtx();
	auto  target                    = ctx.GetDepthRenderTarget();
	target.shading_rate_encoding    = static_cast<uint8_t>(shading_rate_encoding);
	ctx.SetDepthRenderTarget(target);
}

static HW::EqaaControl ParseEqaaControl(uint32_t value) {
	HW::EqaaControl r;

	r.max_anchor_samples         = KYTY_PM4_GET(value, DB_EQAA, MAX_ANCHOR_SAMPLES);
	r.ps_iter_samples            = KYTY_PM4_GET(value, DB_EQAA, PS_ITER_SAMPLES);
	r.mask_export_num_samples    = KYTY_PM4_GET(value, DB_EQAA, MASK_EXPORT_NUM_SAMPLES);
	r.alpha_to_mask_num_samples  = KYTY_PM4_GET(value, DB_EQAA, ALPHA_TO_MASK_NUM_SAMPLES);
	r.high_quality_intersections = KYTY_PM4_GET(value, DB_EQAA, HIGH_QUALITY_INTERSECTIONS) != 0;
	r.incoherent_eqaa_reads      = KYTY_PM4_GET(value, DB_EQAA, INCOHERENT_EQAA_READS) != 0;
	r.interpolate_comp_z         = KYTY_PM4_GET(value, DB_EQAA, INTERPOLATE_COMP_Z) != 0;
	r.static_anchor_associations = KYTY_PM4_GET(value, DB_EQAA, STATIC_ANCHOR_ASSOCIATIONS) != 0;

	return r;
}

KYTY_HW_CTX_PARSER(HwCtxSetEqaaControl) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::DB_EQAA);

	cp.GetCtx().SetEqaaControl(ParseEqaaControl(buffer[0]));

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetGenericScissor) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;
	EXIT_NOT_IMPLEMENTED(num_values == 0);
	EXIT_NOT_IMPLEMENTED(cmd_offset < Pm4::PA_SC_GENERIC_SCISSOR_TL);
	EXIT_NOT_IMPLEMENTED(cmd_offset + num_values - 1u > Pm4::PA_SC_GENERIC_SCISSOR_BR);

	for (uint32_t i = 0; i < num_values; i++) {
		g_hw_ctx_indirect_func[(cmd_offset + i) & (Pm4::CX_NUM - 1)](cp, cmd_offset + i, buffer[i]);
	}

	return num_values;
}

static int ParseScissorCoord15(uint32_t value) {
	return static_cast<int16_t>(static_cast<uint16_t>(value & 0x7fffu));
}

KYTY_HW_CTX_PARSER(HwCtxSetViewportScissor) {
	auto reg_num = (cmd_id >> 16u) & 0x3fffu;
	EXIT_NOT_IMPLEMENTED(reg_num == 0);
	EXIT_NOT_IMPLEMENTED(cmd_offset < Pm4::PA_SC_VPORT_SCISSOR_0_TL);
	EXIT_NOT_IMPLEMENTED(cmd_offset + reg_num - 1u > Pm4::PA_SC_VPORT_SCISSOR_15_BR);

	for (uint32_t i = 0; i < reg_num; i++) {
		const auto reg      = cmd_offset + i;
		const auto viewport = (reg - Pm4::PA_SC_VPORT_SCISSOR_0_TL) / 2u;
		const auto value    = buffer[i];

		EXIT_NOT_IMPLEMENTED(viewport >= 16);
		if (((reg - Pm4::PA_SC_VPORT_SCISSOR_0_TL) % 2u) == 0) {
			const int  left                  = ParseScissorCoord15(value);
			const int  top                   = ParseScissorCoord15(value >> 16u);
			const bool window_offset_disable = (value & 0x80000000u) != 0;
			cp.GetCtx().SetViewportScissorTL(viewport, left, top, !window_offset_disable);
		} else {
			const int right  = ParseScissorCoord15(value);
			const int bottom = ParseScissorCoord15(value >> 16u);
			cp.GetCtx().SetViewportScissorBR(viewport, right, bottom);
		}
	}

	return reg_num;
}

static void HwCtxSetClipRectRegister(CommandProcessor& cp, uint32_t cmd_offset, uint32_t value) {
	auto& ctx = cp.GetCtx();
	if (cmd_offset == Pm4::PA_SC_CLIPRECT_RULE) {
		ctx.SetClipRectRule(static_cast<uint16_t>(value & 0xffffu));
		return;
	}

	if (cmd_offset >= Pm4::PA_SC_CLIPRECT_0_TL && cmd_offset < Pm4::PA_SC_CLIPRECT_0_TL + 8u) {
		const uint32_t rect_id = (cmd_offset - Pm4::PA_SC_CLIPRECT_0_TL) / 2u;
		if (((cmd_offset - Pm4::PA_SC_CLIPRECT_0_TL) & 1u) == 0) {
			const int  left                  = ParseScissorCoord15(value);
			const int  top                   = ParseScissorCoord15(value >> 16u);
			const bool window_offset_disable = (value & 0x80000000u) != 0;
			ctx.SetClipRectTL(rect_id, left, top, !window_offset_disable);
		} else {
			const int right  = ParseScissorCoord15(value);
			const int bottom = ParseScissorCoord15(value >> 16u);
			ctx.SetClipRectBR(rect_id, right, bottom);
		}
		return;
	}

	EXIT("unknown clip-rect register: 0x%08" PRIx32 "\n", cmd_offset);
}

KYTY_HW_CTX_PARSER(HwCtxSetClipRect) {
	const auto value_count = (cmd_id >> 16u) & 0x3fffu;
	EXIT_NOT_IMPLEMENTED(value_count == 0);
	EXIT_NOT_IMPLEMENTED(cmd_offset < Pm4::PA_SC_CLIPRECT_RULE);
	EXIT_NOT_IMPLEMENTED(cmd_offset + value_count > Pm4::PA_SC_CLIPRECT_0_TL + 8u);

	for (uint32_t i = 0; i < value_count; i++) {
		HwCtxSetClipRectRegister(cp, cmd_offset + i, buffer[i]);
	}

	return value_count;
}

KYTY_HW_CTX_PARSER(HwCtxSetHardwareScreenOffset) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::PA_SU_HARDWARE_SCREEN_OFFSET);

	// uint32_t x = static_cast<uint16_t>(buffer[0] & 0xffffu);
	// uint32_t y = static_cast<uint16_t>((buffer[0] >> 16u) & 0xffffu);

	uint32_t x = KYTY_PM4_GET(buffer[0], PA_SU_HARDWARE_SCREEN_OFFSET, HW_SCREEN_OFFSET_X);
	uint32_t y = KYTY_PM4_GET(buffer[0], PA_SU_HARDWARE_SCREEN_OFFSET, HW_SCREEN_OFFSET_Y);

	cp.GetCtx().SetHardwareScreenOffset(x, y);

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetWindowOffset) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::PA_SC_WINDOW_OFFSET);

	int offset_x = static_cast<int16_t>(
	    static_cast<uint16_t>(KYTY_PM4_GET(buffer[0], PA_SC_WINDOW_OFFSET, WINDOW_X)));
	int offset_y = static_cast<int16_t>(
	    static_cast<uint16_t>(KYTY_PM4_GET(buffer[0], PA_SC_WINDOW_OFFSET, WINDOW_Y)));

	cp.GetCtx().SetWindowOffset(offset_x, offset_y);

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetWindowScissor) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;
	EXIT_NOT_IMPLEMENTED(num_values == 0);
	EXIT_NOT_IMPLEMENTED(cmd_offset < Pm4::PA_SC_WINDOW_SCISSOR_TL);
	EXIT_NOT_IMPLEMENTED(cmd_offset + num_values - 1u > Pm4::PA_SC_WINDOW_SCISSOR_BR);

	for (uint32_t i = 0; i < num_values; i++) {
		g_hw_ctx_indirect_func[(cmd_offset + i) & (Pm4::CX_NUM - 1)](cp, cmd_offset + i, buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetLineControl) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::PA_SU_LINE_CNTL);

	auto line_width = KYTY_PM4_GET(buffer[0], PA_SU_LINE_CNTL, WIDTH);

	if (line_width == 8) {
		cp.GetCtx().SetLineWidth(1.0f);
	} else {
		cp.GetCtx().SetLineWidth(static_cast<float>(line_width) / 8.0f);
	}

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetModeControl) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::PA_SU_SC_MODE_CNTL);

	cp.GetCtx().SetModeControl(DecodeModeControl(buffer[0]));
	RasQuien(6, buffer[0]);

	return 1;
}

static void HwCtxSetPolyOffsetRegister(CommandProcessor& cp, uint32_t cmd_offset, uint32_t value) {
	HW::PolyOffset offset = cp.GetCtx().GetPolyOffset();

	switch (cmd_offset) {
		case Pm4::PA_SU_POLY_OFFSET_DB_FMT_CNTL: {
			const auto neg_bits =
			    KYTY_PM4_GET(value, PA_SU_POLY_OFFSET_DB_FMT_CNTL, NEG_NUM_DB_BITS);
			offset.neg_num_db_bits = std::bit_cast<int8_t>(static_cast<uint8_t>(neg_bits));
			offset.db_is_float_fmt =
			    KYTY_PM4_GET(value, PA_SU_POLY_OFFSET_DB_FMT_CNTL, DB_IS_FLOAT_FMT) != 0;
			break;
		}
		case Pm4::PA_SU_POLY_OFFSET_CLAMP: offset.clamp = std::bit_cast<float>(value); break;
		case Pm4::PA_SU_POLY_OFFSET_FRONT_SCALE:
			offset.front_scale = std::bit_cast<float>(value);
			break;
		case Pm4::PA_SU_POLY_OFFSET_FRONT_OFFSET:
			offset.front_offset = std::bit_cast<float>(value);
			break;
		case Pm4::PA_SU_POLY_OFFSET_BACK_SCALE:
			offset.back_scale = std::bit_cast<float>(value);
			break;
		case Pm4::PA_SU_POLY_OFFSET_BACK_OFFSET:
			offset.back_offset = std::bit_cast<float>(value);
			break;
		default:
			EXIT("unknown polygon offset context register 0x%03" PRIx32 " = 0x%08" PRIx32 "\n",
			     cmd_offset, value);
	}

	cp.GetCtx().SetPolyOffset(offset);
	if (cmd_offset >= Pm4::PA_SU_POLY_OFFSET_DB_FMT_CNTL && cmd_offset <= Pm4::PA_SU_POLY_OFFSET_BACK_OFFSET)
		RasQuien(cmd_offset - Pm4::PA_SU_POLY_OFFSET_DB_FMT_CNTL, value);
}

KYTY_HW_CTX_PARSER(HwCtxSetPolyOffsetRegisters) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwCtxSetPolyOffsetRegister(cp, cmd_offset + i, buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetPsInput) {
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::SPI_PS_INPUT_CNTL_0);

	uint32_t count = (cmd_id >> 16u) & 0x3fffu;

	EXIT_NOT_IMPLEMENTED(count == 0);
	EXIT_NOT_IMPLEMENTED(count > 32);

	for (uint32_t i = 0; i < count; i++) {
		cp.GetCtx().SetPsInputSettings(i, buffer[i]);
	}

	return count;
}
KYTY_HW_CTX_PARSER(HwCtxSetRenderControl) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::DB_RENDER_CONTROL);

	cp.GetCtx().SetRenderControl(DecodeRenderControl(buffer[0]));

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetRenderTargetMask) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::CB_TARGET_MASK);

	cp.GetCtx().SetRenderTargetMask(*buffer);

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetScanModeControl) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::PA_SC_MODE_CNTL_0);

	cp.GetCtx().SetScanModeControl(DecodeScanModeControl(buffer[0]));

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetScreenScissor) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;
	EXIT_NOT_IMPLEMENTED(num_values == 0);
	EXIT_NOT_IMPLEMENTED(cmd_offset < Pm4::PA_SC_SCREEN_SCISSOR_TL);
	EXIT_NOT_IMPLEMENTED(cmd_offset + num_values - 1u > Pm4::PA_SC_SCREEN_SCISSOR_BR);

	for (uint32_t i = 0; i < num_values; i++) {
		g_hw_ctx_indirect_func[(cmd_offset + i) & (Pm4::CX_NUM - 1)](cp, cmd_offset + i, buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetShaderStages) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::VGT_SHADER_STAGES_EN);

	cp.GetCtx().SetShaderStages(buffer[0]);

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetStencilClear) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::DB_STENCIL_CLEAR);

	cp.GetCtx().SetStencilClearValue(KYTY_PM4_GET(buffer[0], DB_STENCIL_CLEAR, CLEAR));

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetStencilControl) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::DB_STENCIL_CONTROL);

	cp.GetCtx().SetStencilControl(DecodeStencilControl(buffer[0]));

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetStencilInfo) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::DB_STENCIL_INFO);

	cp.GetCtx().SetDepthStencilInfo(HW::DepthStencilInfo::Decode(buffer[0]));

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetStencilMask) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;
	EXIT_NOT_IMPLEMENTED(num_values == 0);
	EXIT_NOT_IMPLEMENTED(cmd_offset < Pm4::DB_STENCILREFMASK);
	EXIT_NOT_IMPLEMENTED(cmd_offset + num_values - 1u > Pm4::DB_STENCILREFMASK_BF);

	for (uint32_t i = 0; i < num_values; i++) {
		g_hw_ctx_indirect_func[(cmd_offset + i) & (Pm4::CX_NUM - 1)](cp, cmd_offset + i, buffer[i]);
	}

	return num_values;
}

KYTY_HW_CTX_PARSER(HwCtxSetViewportScaleOffset) {
	auto reg_num = (cmd_id >> 16u) & 0x3fffu;
	EXIT_NOT_IMPLEMENTED(reg_num == 0);
	EXIT_NOT_IMPLEMENTED(cmd_offset < Pm4::PA_CL_VPORT_XSCALE);
	EXIT_NOT_IMPLEMENTED(cmd_offset + reg_num - 1u > Pm4::PA_CL_VPORT_ZOFFSET_15);

	for (uint32_t i = 0; i < reg_num; i++) {
		const auto reg      = cmd_offset + i;
		const auto viewport = (reg - Pm4::PA_CL_VPORT_XSCALE) / 6u;
		const auto field    = (reg - Pm4::PA_CL_VPORT_XSCALE) % 6u;
		const auto value    = *reinterpret_cast<const float*>(buffer + i);

		EXIT_NOT_IMPLEMENTED(viewport >= 16);
		switch (field) {
			case 0: cp.GetCtx().SetViewportXScale(viewport, value); break;
			case 1: cp.GetCtx().SetViewportXOffset(viewport, value); break;
			case 2: cp.GetCtx().SetViewportYScale(viewport, value); break;
			case 3: cp.GetCtx().SetViewportYOffset(viewport, value); break;
			case 4: cp.GetCtx().SetViewportZScale(viewport, value); break;
			case 5: cp.GetCtx().SetViewportZOffset(viewport, value); break;
			default: EXIT("invalid viewport scale/offset field\n");
		}
	}

	return reg_num;
}

KYTY_HW_CTX_PARSER(HwCtxSetViewportTransformControl) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0016900);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::PA_CL_VTE_CNTL);

	cp.GetCtx().SetViewportTransformControl(*buffer);

	return 1;
}

KYTY_HW_CTX_PARSER(HwCtxSetViewportZ) {
	auto reg_num = (cmd_id >> 16u) & 0x3fffu;
	EXIT_NOT_IMPLEMENTED(reg_num == 0);
	EXIT_NOT_IMPLEMENTED(cmd_offset < Pm4::PA_SC_VPORT_ZMIN_0);
	EXIT_NOT_IMPLEMENTED(cmd_offset + reg_num - 1u > Pm4::PA_SC_VPORT_ZMAX_15);

	for (uint32_t i = 0; i < reg_num; i++) {
		const auto reg      = cmd_offset + i;
		const auto viewport = (reg - Pm4::PA_SC_VPORT_ZMIN_0) / 2u;
		const auto value    = *reinterpret_cast<const float*>(buffer + i);

		EXIT_NOT_IMPLEMENTED(viewport >= 16);
		if (((reg - Pm4::PA_SC_VPORT_ZMIN_0) % 2u) == 0) {
			cp.GetCtx().SetViewportZMin(viewport, value);
		} else {
			cp.GetCtx().SetViewportZMax(viewport, value);
		}
	}

	return reg_num;
}

static void HwShIgnoreComputeRegister([[maybe_unused]] uint32_t cmd_offset,
                                      [[maybe_unused]] uint32_t value) {}
static void HwShIgnoreShaderRegister([[maybe_unused]] uint32_t cmd_offset,
                                     [[maybe_unused]] uint32_t value) {}

KYTY_HW_SH_PARSER(HwShSetRegisters) {
	const auto reg_num = (cmd_id >> 16u) & 0x3fffu;
	EXIT_NOT_IMPLEMENTED(reg_num == 0);

	for (uint32_t i = 0; i < reg_num; i++) {
		const auto offset = cmd_offset + i;
		EXIT_NOT_IMPLEMENTED(offset >= Pm4::SH_NUM || g_hw_sh_indirect_func[offset] == nullptr);
		g_hw_sh_indirect_func[offset](cp, offset, buffer[i]);
	}

	return reg_num;
}

static void HwShSetCsRegister(CommandProcessor& cp, uint32_t cmd_offset, uint32_t value) {
	auto cs_regs = cp.GetShCtx().GetCs().cs_regs;

	switch (cmd_offset) {
		case Pm4::COMPUTE_PGM_LO:
			cs_regs.data_addr &= 0xFFFFFF00000000FFull;
			cs_regs.data_addr |= static_cast<uint64_t>(value) << 8u;
			break;
		case Pm4::COMPUTE_PGM_HI:
			cs_regs.data_addr &= 0xFFFF00FFFFFFFFFFull;
			cs_regs.data_addr |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
			break;
		case Pm4::COMPUTE_PGM_RSRC1:
			cs_regs.vgprs =
			    (value >> Pm4::COMPUTE_PGM_RSRC1_VGPRS_SHIFT) & Pm4::COMPUTE_PGM_RSRC1_VGPRS_MASK;
			cs_regs.priority = (value >> Pm4::COMPUTE_PGM_RSRC1_PRIORITY_SHIFT) &
			                   Pm4::COMPUTE_PGM_RSRC1_PRIORITY_MASK;
			cs_regs.float_mode    = (value >> Pm4::COMPUTE_PGM_RSRC1_FLOAT_MODE_SHIFT) &
			                        Pm4::COMPUTE_PGM_RSRC1_FLOAT_MODE_MASK;
			cs_regs.dx10_clamp    = ((value >> Pm4::COMPUTE_PGM_RSRC1_DX10_CLAMP_SHIFT) &
			                         Pm4::COMPUTE_PGM_RSRC1_DX10_CLAMP_MASK) != 0u;
			cs_regs.debug_mode    = ((value >> Pm4::COMPUTE_PGM_RSRC1_DEBUG_MODE_SHIFT) &
			                         Pm4::COMPUTE_PGM_RSRC1_DEBUG_MODE_MASK) != 0u;
			cs_regs.ieee_mode     = ((value >> Pm4::COMPUTE_PGM_RSRC1_IEEE_MODE_SHIFT) &
			                         Pm4::COMPUTE_PGM_RSRC1_IEEE_MODE_MASK) != 0u;
			cs_regs.fp16_overflow = ((value >> Pm4::COMPUTE_PGM_RSRC1_FP16_OVFL_SHIFT) &
			                         Pm4::COMPUTE_PGM_RSRC1_FP16_OVFL_MASK) != 0u;
			cs_regs.threadgroup_configuration = ((value >> Pm4::COMPUTE_PGM_RSRC1_WGP_MODE_SHIFT) &
			                                     Pm4::COMPUTE_PGM_RSRC1_WGP_MODE_MASK) != 0u;
			cs_regs.require_forward_progress =
			    ((value >> Pm4::COMPUTE_PGM_RSRC1_FWD_PROGRESS_SHIFT) &
			     Pm4::COMPUTE_PGM_RSRC1_FWD_PROGRESS_MASK) != 0u;
			break;
		case Pm4::COMPUTE_PGM_RSRC2:
			cs_regs.scratch_en     = ((value >> Pm4::COMPUTE_PGM_RSRC2_SCRATCH_EN_SHIFT) &
			                          Pm4::COMPUTE_PGM_RSRC2_SCRATCH_EN_MASK) != 0u;
			cs_regs.user_sgpr      = (value >> Pm4::COMPUTE_PGM_RSRC2_USER_SGPR_SHIFT) &
			                         Pm4::COMPUTE_PGM_RSRC2_USER_SGPR_MASK;
			cs_regs.tgid_x_en      = ((value >> Pm4::COMPUTE_PGM_RSRC2_TGID_X_EN_SHIFT) &
			                          Pm4::COMPUTE_PGM_RSRC2_TGID_X_EN_MASK) != 0u;
			cs_regs.tgid_y_en      = ((value >> Pm4::COMPUTE_PGM_RSRC2_TGID_Y_EN_SHIFT) &
			                          Pm4::COMPUTE_PGM_RSRC2_TGID_Y_EN_MASK) != 0u;
			cs_regs.tgid_z_en      = ((value >> Pm4::COMPUTE_PGM_RSRC2_TGID_Z_EN_SHIFT) &
			                          Pm4::COMPUTE_PGM_RSRC2_TGID_Z_EN_MASK) != 0u;
			cs_regs.tg_size_en     = ((value >> Pm4::COMPUTE_PGM_RSRC2_TG_SIZE_EN_SHIFT) &
			                          Pm4::COMPUTE_PGM_RSRC2_TG_SIZE_EN_MASK) != 0u;
			cs_regs.tidig_comp_cnt = (value >> Pm4::COMPUTE_PGM_RSRC2_TIDIG_COMP_CNT_SHIFT) &
			                         Pm4::COMPUTE_PGM_RSRC2_TIDIG_COMP_CNT_MASK;
			cs_regs.lds_size       = (value >> Pm4::COMPUTE_PGM_RSRC2_LDS_SIZE_SHIFT) &
			                         Pm4::COMPUTE_PGM_RSRC2_LDS_SIZE_MASK;
			break;
		case Pm4::COMPUTE_PGM_RSRC3:
			cs_regs.shared_vgprs =
			    (value >> Pm4::COMPUTE_PGM_RSRC3_SHARED_VGPRS_SHIFT) &
			    Pm4::COMPUTE_PGM_RSRC3_SHARED_VGPRS_MASK;
			break;
		case Pm4::COMPUTE_NUM_THREAD_X: cs_regs.num_thread_x = value; break;
		case Pm4::COMPUTE_NUM_THREAD_Y: cs_regs.num_thread_y = value; break;
		case Pm4::COMPUTE_NUM_THREAD_Z: cs_regs.num_thread_z = value; break;
		case Pm4::COMPUTE_START_X:
		case Pm4::COMPUTE_START_Y:
		case Pm4::COMPUTE_START_Z:
		case Pm4::COMPUTE_RESOURCE_LIMITS:
		case Pm4::COMPUTE_TMPRING_SIZE:
		case Pm4::COMPUTE_PACE_ID: HwShIgnoreComputeRegister(cmd_offset, value); break;
		default:
			EXIT("unsupported compute SH register 0x%08" PRIx32 " = 0x%08" PRIx32 "\n", cmd_offset,
			     value);
	}

	cp.GetShCtx().SetCsShader(cs_regs);
}

KYTY_HW_SH_PARSER(HwShSetCsRegisters) {
	auto reg_num = (cmd_id >> 16u) & 0x3fffu;
	EXIT_NOT_IMPLEMENTED(reg_num == 0);

	for (uint32_t i = 0; i < reg_num; i++) {
		HwShSetCsRegister(cp, cmd_offset + i, buffer[i]);
	}

	return reg_num;
}

static uint32_t UserSgprWriteNum(uint32_t slot, uint32_t reg_num, uint32_t capacity,
                                 const char* stage) {
	EXIT_IF(stage == nullptr);
	EXIT_NOT_IMPLEMENTED(capacity > HW::UserSgprInfo::SGPRS_MAX || slot >= capacity ||
	                     reg_num > capacity - slot);

	return reg_num;
}

KYTY_HW_SH_PARSER(HwShSetCsUserSgpr) {
	EXIT_NOT_IMPLEMENTED(
	    !(cmd_offset >= Pm4::COMPUTE_USER_DATA_0 && cmd_offset <= Pm4::COMPUTE_USER_DATA_15));

	uint32_t slot = (cmd_offset - Pm4::COMPUTE_USER_DATA_0) / 1;

	auto reg_num   = (cmd_id >> 16u) & 0x3fffu;
	auto write_num = UserSgprWriteNum(slot, reg_num, 16u, "cs");

	for (uint32_t i = 0; i < write_num; i++) {
		cp.GetShCtx().SetCsUserSgpr(slot + i, buffer[i], cp.GetUserDataMarker());
	}
	cp.SetUserDataMarker(HW::UserSgprType::Unknown);

	return reg_num;
}

KYTY_HW_SH_PARSER(HwShSetPsUserSgpr) {
	EXIT_NOT_IMPLEMENTED(!(cmd_offset >= Pm4::SPI_SHADER_USER_DATA_PS_0 &&
	                       cmd_offset <= Pm4::SPI_SHADER_USER_DATA_PS_31));

	uint32_t slot = (cmd_offset - Pm4::SPI_SHADER_USER_DATA_PS_0) / 1;

	auto reg_num   = (cmd_id >> 16u) & 0x3fffu;
	auto write_num = UserSgprWriteNum(slot, reg_num, 32u, "ps");

	for (uint32_t i = 0; i < write_num; i++) {
		cp.GetShCtx().SetPsUserSgpr(slot + i, buffer[i], cp.GetUserDataMarker());
	}
	cp.SetUserDataMarker(HW::UserSgprType::Unknown);

	return reg_num;
}

KYTY_HW_SH_PARSER(HwShSetGsUserSgpr) {
	EXIT_NOT_IMPLEMENTED(!(cmd_offset >= Pm4::SPI_SHADER_USER_DATA_GS_0 &&
	                       cmd_offset <= Pm4::SPI_SHADER_USER_DATA_GS_31));

	uint32_t slot = (cmd_offset - Pm4::SPI_SHADER_USER_DATA_GS_0) / 1;

	auto reg_num   = (cmd_id >> 16u) & 0x3fffu;
	auto write_num = UserSgprWriteNum(slot, reg_num, 32u, "gs");

	for (uint32_t i = 0; i < write_num; i++) {
		cp.GetShCtx().SetGsUserSgpr(slot + i, buffer[i], cp.GetUserDataMarker());
	}
	cp.SetUserDataMarker(HW::UserSgprType::Unknown);

	return reg_num;
}

KYTY_HW_SH_PARSER(HwShSetHsUserSgpr) {
	EXIT_NOT_IMPLEMENTED(!(cmd_offset >= Pm4::SPI_SHADER_USER_DATA_HS_0 &&
	                       cmd_offset <= Pm4::SPI_SHADER_USER_DATA_HS_31));

	uint32_t slot = (cmd_offset - Pm4::SPI_SHADER_USER_DATA_HS_0) / 1;

	auto reg_num   = (cmd_id >> 16u) & 0x3fffu;
	auto write_num = UserSgprWriteNum(slot, reg_num, 32u, "hs");

	for (uint32_t i = 0; i < write_num; i++) {
		cp.GetShCtx().SetHsUserSgpr(slot + i, buffer[i], cp.GetUserDataMarker());
	}
	cp.SetUserDataMarker(HW::UserSgprType::Unknown);

	return reg_num;
}

static bool HwShIsUserAccumulatorRange(uint32_t first, uint32_t count, uint32_t base) {
	return first >= base && first - base < 4u && count <= 4u - (first - base);
}

static void HwShIgnoreUserAccumulatorRegister([[maybe_unused]] uint32_t cmd_offset,
                                               uint32_t value) {
	EXIT_NOT_IMPLEMENTED((value & ~0x7fu) != 0);
}

KYTY_HW_SH_PARSER(HwShIgnoreUserAccumulator) {
	const auto reg_num = (cmd_id >> 16u) & 0x3fffu;
	const bool valid_range =
	    HwShIsUserAccumulatorRange(cmd_offset, reg_num, Pm4::SPI_SHADER_USER_ACCUM_PS_0) ||
	    HwShIsUserAccumulatorRange(cmd_offset, reg_num, Pm4::SPI_SHADER_USER_ACCUM_ESGS_0) ||
	    HwShIsUserAccumulatorRange(cmd_offset, reg_num, Pm4::SPI_SHADER_USER_ACCUM_LSHS_0) ||
	    HwShIsUserAccumulatorRange(cmd_offset, reg_num, Pm4::COMPUTE_USER_ACCUM_0);
	EXIT_NOT_IMPLEMENTED(reg_num == 0 || !valid_range);

	for (uint32_t i = 0; i < reg_num; i++) {
		HwShIgnoreUserAccumulatorRegister(cmd_offset + i, buffer[i]);
	}

	return reg_num;
}

KYTY_HW_UC_PARSER(HwUcSetPrimitiveType) {
	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0017900 && cmd_id != 0xC0017A00);
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::VGT_PRIMITIVE_TYPE);

	uint32_t prim_type = KYTY_PM4_GET(buffer[0], VGT_PRIMITIVE_TYPE, PRIM_TYPE);

	cp.GetUcfg().SetPrimitiveType(static_cast<Prospero::PrimitiveType>(prim_type));

	return 1;
}

KYTY_HW_UC_PARSER(HwUcSetIndexType) {
	EXIT_NOT_IMPLEMENTED(dw < KYTY_PM4_LEN(cmd_id));
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::VGT_INDEX_TYPE);
	cp.SetIndexType(buffer[0] & 0x3u);

	return 1;
}

KYTY_HW_UC_PARSER(HwUcSetObjectId) {
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::VGT_OBJECT_ID);
	cp.GetUcfg().SetObjectId(buffer[0]);

	return 1;
}

static void HwUcIgnoreTextureGradientFactors([[maybe_unused]] uint32_t value) {}

KYTY_HW_UC_PARSER(HwUcSetTextureGradientFactors) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;
	EXIT_NOT_IMPLEMENTED(num_values == 0 || cmd_offset < Pm4::TEXTURE_GRADIENT_FACTORS ||
	                     cmd_offset + num_values - 1u > Pm4::TEXTURE_GRADIENT_CONTROL);

	for (uint32_t i = 0; i < num_values; i++) {
		HwUcIgnoreTextureGradientFactors(buffer[i]);
	}

	return num_values;
}

static void HwUcIgnoreIaMultiVgtParam([[maybe_unused]] uint32_t value) {}

KYTY_HW_UC_PARSER(HwUcSetIaMultiVgtParam) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwUcIgnoreIaMultiVgtParam(buffer[i]);
	}

	return num_values;
}

KYTY_HW_UC_PARSER(HwUcSetMultiPrimIbReset) {
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::GE_MULTI_PRIM_IB_RESET_EN);
	cp.GetUcfg().SetPrimitiveResetControl(buffer[0]);
	return 1;
}

static void HwUcIgnoreBorderColorTableAddr([[maybe_unused]] uint32_t cmd_offset,
                                           [[maybe_unused]] uint32_t value) {}

KYTY_HW_UC_PARSER(HwUcSetBorderColorTableAddr) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;
	EXIT_NOT_IMPLEMENTED(num_values == 0 || cmd_offset < Pm4::TA_CS_BC_BASE_ADDR ||
	                     cmd_offset + num_values - 1u > Pm4::TA_CS_BC_BASE_ADDR_HI);

	for (uint32_t i = 0; i < num_values; i++) {
		HwUcIgnoreBorderColorTableAddr(cmd_offset + i, buffer[i]);
	}

	return num_values;
}

KYTY_HW_UC_PARSER(HwUcSetGeIndexOffset) {
	EXIT_NOT_IMPLEMENTED(cmd_offset != Pm4::GE_INDX_OFFSET);
	cp.GetUcfg().SetIndexOffset(buffer[0]);

	return 1;
}

static void HwUcSetGdsOaRegister(CommandProcessor& cp, uint32_t cmd_offset, uint32_t value) {
	auto& ucfg = cp.GetUcfg();

	switch (cmd_offset) {
		case Pm4::GDS_OA_CNTL: ucfg.SetGdsOaCntl(value); break;
		case Pm4::GDS_OA_COUNTER: ucfg.SetGdsOaCounter(value); break;
		case Pm4::GDS_OA_ADDRESS: ucfg.SetGdsOaAddress(value); break;
		default: EXIT("unknown GDS OA register: 0x%08" PRIx32 "\n", cmd_offset);
	}

	const auto                   index = ucfg.GetGdsOaState().GetIndex();
	const auto&                  oa    = ucfg.GetGdsOaCounter(index);
	static std::atomic<uint32_t> log_count {0};
	if (oa.IsCounterEnabled() && log_count.fetch_add(1, std::memory_order_relaxed) < 128) {
		LOGF("GDS_OA: index=%u address_bytes=0x%04" PRIx32 " space=0x%08" PRIx32
		     " crawler=%u crawler_id=%u "
		     "alloc_crawler=%s raw_cntl=0x%08" PRIx32 " raw_counter=0x%08" PRIx32
		     " raw_address=0x%08" PRIx32 "\n",
		     index, oa.GetAddressBytes(), oa.GetSpaceAvailable(), oa.GetCrawlerType(),
		     oa.GetCrawlerId(), oa.IsAllocationCrawlerDisabled() ? "disabled" : "enabled",
		     ucfg.GetGdsOaState().cntl, oa.counter, oa.address);
	}
}

KYTY_HW_UC_PARSER(HwUcSetGdsOaRegisters) {
	auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;

	for (uint32_t i = 0; i < num_values; i++) {
		HwUcSetGdsOaRegister(cp, cmd_offset + i, buffer[i]);
	}

	return num_values;
}

KYTY_CP_OP_PARSER(CpOpAcquireMem) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0055800 && cmd_id != 0xc0061050);
	cp.BreakComputeChain();
	return (cmd_id == 0xc0061050 ? 7 : 6);
}

KYTY_CP_OP_PARSER(CpOpDispatchDirect) {
	MedirLotes::Break(); // (medir-lotes, KYTY_MEDIR_LOTES: corta el lote de draws; una carga si apagado)
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(((cmd_id >> 8u) & 0xffu) != Pm4::IT_DISPATCH_DIRECT);
	// (10-24) A longer DISPATCH_DIRECT (extra trailing dwords, seen once with DLSS + FSR 3 FG in Boletaria) closed the
	// emulator: the first four dwords are the same; the rest is skipped. Shorter ones are still unsupported.
	EXIT_NOT_IMPLEMENTED(KYTY_PM4_LEN(cmd_id) < 5u);
	if (KYTY_PM4_LEN(cmd_id) != 5u) {
		static int logged = 0;
		if (logged < 4) {
			++logged;
			std::printf("PM4: DISPATCH_DIRECT with %u dwords (expected 5): the extra ones skipped\n", static_cast<unsigned>(KYTY_PM4_LEN(cmd_id)));
			std::fflush(stdout);
		}
	}

	uint32_t thread_group_x = buffer[0];
	uint32_t thread_group_y = buffer[1];
	uint32_t thread_group_z = buffer[2];
	uint32_t mode           = buffer[3];

	// (compute-puro, KYTY_COMPUTE_PURO=1) El CS de argumentos indirectos y los suyos que siguen, en un lote nativo.
	static const bool cpuro = [] {
		const char* v = std::getenv("KYTY_COMPUTE_PURO");
		const char* a = std::getenv("KYTY_COMPUTE_PURO_AB");
		return (v != nullptr && v[0] == '1') || (a != nullptr && a[0] == '1');
	}();
	if (cpuro && thread_group_x == 1 && thread_group_y == 1 && thread_group_z == 1 && KYTY_PM4_LEN(cmd_id) == 5u) {
		const uint32_t usados = cp.ComputePuroRun(buffer - 1, dw, mode, &CpOpSetShaderReg);
		if (usados != 0) return usados - 1;
	}

	cp.DispatchDirect(thread_group_x, thread_group_y, thread_group_z, mode);
	if (cpuro) cp.ComputePuroTras();

	return KYTY_PM4_LEN(cmd_id) - 1;
}

KYTY_CP_OP_PARSER(CpOpDispatchIndirect) {
	MedirLotes::Break(); // (medir-lotes, KYTY_MEDIR_LOTES: corta el lote de draws; una carga si apagado)
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0011600 && cmd_id != 0xc0021600);

	if (cmd_id == 0xc0021600) {
		const auto args_addr = buffer[0] | (static_cast<uint64_t>(buffer[1]) << 32u);
		cp.DispatchIndirectAddress(args_addr, buffer[2]);
		return 3;
	}

	uint32_t data_offset = buffer[0];
	uint32_t mode        = buffer[1];

	cp.DispatchIndirect(data_offset, mode);

	return 2;
}

KYTY_CP_OP_PARSER(CpOpGetLodStats) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0038e00);

	const auto buffer_size = buffer[0];
	auto*      dst         = reinterpret_cast<void*>((buffer[1] & 0xffffffc0u) |
	                                                 (static_cast<uint64_t>(buffer[2]) << 32u));

	if (dst != nullptr && buffer_size != 0) {
		if (buffer_size == 0x840) {
			cp.ReportLodStats(dst, buffer_size, (buffer[3] & ((1u << 19) | (1u << 18))) != 0);
			return 4;
		}
		memset(dst, 0, buffer_size);
		// Hack?
		if (buffer_size >= sizeof(uint32_t)) {
			auto* label = static_cast<uint32_t*>(dst);
			*label      = 1;
		}
	}

	return 4;
}

KYTY_CP_OP_PARSER(CpOpDispatchReset) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0001024);

	cp.Reset();

	return 1;
}

KYTY_CP_OP_PARSER(CpOpPfpSyncMe) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0004200);

	return 1;
}

KYTY_CP_OP_PARSER(CpOpRewind) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0005900);
	EXIT_NOT_IMPLEMENTED((buffer[0] & ~0x81000000u) != 0);

	cp.WaitForRewind((buffer[0] & 0x80000000u) != 0);

	return 1;
}

KYTY_CP_OP_PARSER(CpOpSetPredication) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(((cmd_id >> 8u) & 0xffu) != Pm4::IT_SET_PREDICATION);

	auto payload_dw = KYTY_PM4_LEN(cmd_id) - 1u;

	EXIT_NOT_IMPLEMENTED(payload_dw < 2);

	uint32_t           flags                  = 0;
	uint64_t           address_value          = 0;
	constexpr uint32_t predication_flags_mask = 0x00071100u;
	if (payload_dw >= 3 && (buffer[0] & ~predication_flags_mask) == 0 && buffer[2] <= 0x0000ffffu) {
		flags         = buffer[0];
		address_value = (static_cast<uint64_t>(buffer[2]) << 32u) | (buffer[1] & 0xfffffff0u);
	} else {
		flags = buffer[1];
		address_value =
		    (buffer[0] & 0xfffffff0u) | (static_cast<uint64_t>(buffer[1] & 0xffu) << 32u);
	}

	auto  condition       = (flags >> 8u) & 0x1u;
	auto  wait_op         = (flags >> 12u) & 0x1u;
	auto  op              = (flags >> 16u) & 0x7u;
	auto* address         = reinterpret_cast<const volatile void*>(address_value);
	auto  count_in_dwords = 0u;

	cp.SetPredication(condition, op, wait_op, address, count_in_dwords);

	return payload_dw;
}

KYTY_CP_OP_PARSER(CpOpCondExec) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(((cmd_id >> 8u) & 0xffu) != Pm4::IT_COND_EXEC);

	auto payload_dw = KYTY_PM4_LEN(cmd_id) - 1u;

	EXIT_NOT_IMPLEMENTED(payload_dw < 4);

	auto addr       = (static_cast<uint64_t>(buffer[1]) << 32u) | (buffer[0] & 0xfffffffcu);
	auto control    = buffer[0] & 0x3u;
	auto exec_count = buffer[3] & 0x3fffu;

	EXIT_NOT_IMPLEMENTED(control != 0);
	EXIT_NOT_IMPLEMENTED(buffer[2] != 0);
	EXIT_NOT_IMPLEMENTED(addr == 0);
	EXIT_NOT_IMPLEMENTED(payload_dw + exec_count >= dw);

	if (!Libs::LibKernel::Memory::SyncGpuCleanBacking(addr, sizeof(uint32_t))) {
		static std::atomic<uint32_t> sync_fallback_logs {0};
		if (sync_fallback_logs.fetch_add(1, std::memory_order_relaxed) < 16) {
			LOGF("CondExec: failed to synchronise the predicate at 0x%016" PRIx64
			     " (image-owned range, reading guest memory)\n",
			     addr);
		}
	}
	if (*reinterpret_cast<const volatile uint32_t*>(addr) == 0) {
		return payload_dw + exec_count;
	}

	return payload_dw;
}

KYTY_CP_OP_PARSER(CpOpBranch) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(((cmd_id >> 8u) & 0xffu) != Pm4::IT_INDIRECT_BUFFER);

	auto payload_dw = KYTY_PM4_LEN(cmd_id) - 1u;

	EXIT_NOT_IMPLEMENTED(payload_dw != 13);

	auto* compare_addr = reinterpret_cast<const volatile uint64_t*>(
	    (buffer[1] & 0xfffffff8u) | (static_cast<uint64_t>(buffer[2]) << 32u));
	uint64_t mask        = buffer[3] | (static_cast<uint64_t>(buffer[4]) << 32u);
	uint64_t reference   = buffer[5] | (static_cast<uint64_t>(buffer[6]) << 32u);
	uint32_t mode        = buffer[0] & 0x3u;
	uint32_t function    = (buffer[0] >> 8u) & 0x7u;
	auto*    then_buffer = reinterpret_cast<const uint32_t*>(
	    (buffer[7] & 0xfffffffcu) | (static_cast<uint64_t>(buffer[8]) << 32u));
	uint32_t then_num_dw = buffer[9] & 0xfffffu;
	auto*    else_buffer = reinterpret_cast<const uint32_t*>(
	    (buffer[10] & 0xfffffffcu) | (static_cast<uint64_t>(buffer[11]) << 32u));
	uint32_t else_num_dw = buffer[12] & 0xfffffu;

	EXIT_NOT_IMPLEMENTED(compare_addr == nullptr);
	EXIT_NOT_IMPLEMENTED(mode != 1 && mode != 2);
	EXIT_NOT_IMPLEMENTED(function > 6);
	EXIT_NOT_IMPLEMENTED(then_buffer == nullptr || then_num_dw == 0);

	// (modo4-verifica, 12-14) A speculation's branch read memory directly: not its own pending label writes, nor checked at
	// the commit. Now as COND_EXEC: a clean read (noted, its bytes kept and hashed again at the commit), else refused.
	if (Spec::Current() != nullptr) {
		(void)Libs::LibKernel::Memory::SyncGpuCleanBacking(reinterpret_cast<uint64_t>(compare_addr), sizeof(uint64_t));
		if (Spec::Current()->refused != nullptr) return payload_dw;
	}
	const bool take_then = TestWaitRegMemValue(*compare_addr, reference, mask, function);
	LOGF("\t branch: take=%u then=0x%016" PRIx64 "/%" PRIu32 " else=0x%016" PRIx64 "/%" PRIu32 "\n",
	     take_then ? 1u : 0u, reinterpret_cast<uint64_t>(then_buffer), then_num_dw,
	     reinterpret_cast<uint64_t>(else_buffer), else_num_dw);

	if (take_then) {
		cp.ProcessIndirectBuffer({then_buffer, then_num_dw});
	} else if (mode == 2 && else_num_dw != 0) {
		EXIT_NOT_IMPLEMENTED(else_buffer == nullptr);
		cp.ProcessIndirectBuffer({else_buffer, else_num_dw});
	}

	return payload_dw;
}

static uint8_t CopyDataDstToDma(uint32_t dst) {
	switch (dst) {
		case 2:
		case 4:
		case 5: return 3;
		case 3:
		case 6:
		case 7: return 1;
		default: break;
	}

	EXIT("unsupported copyData destination selector 0x%02" PRIx32 "\n", dst);
}

static uint8_t CopyDataSrcToDma(uint32_t src) {
	switch (src) {
		case 2:
		case 4:
		case 5: return 3;
		case 3:
		case 6:
		case 7: return 1;
		case 5 << 1:
		case (5 << 1) | 1: return 2;
		default: break;
	}

	EXIT("unsupported copyData source selector 0x%02" PRIx32 "\n", src);
}

KYTY_CP_OP_PARSER(CpOpCopyData) {
	if (cp.OrdenAcbBarrera()) return 0; // (orden-acb: se repite tras confirmar el ACB)
	MedirLotes::Break(); // (medir-lotes, KYTY_MEDIR_LOTES: corta el lote de draws; una carga si apagado)
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != KYTY_PM4(6, Pm4::IT_COPY_DATA, 0u));

	const uint32_t control             = buffer[0];
	const uint32_t src_sel             = ((control & 0xfu) << 1u) | ((control >> 30u) & 0x1u);
	const uint32_t dst_sel             = ((control >> 8u) & 0xfu) << 1u;
	const uint8_t  src_cache           = static_cast<uint8_t>((control >> 13u) & 0x3u);
	const uint8_t  dst_cache           = static_cast<uint8_t>((control >> 25u) & 0x3u);
	const uint8_t  write_confirm       = static_cast<uint8_t>((control >> 20u) & 0x1u);
	const uint32_t num_bytes           = ((control >> 16u) & 0x1u) != 0 ? 8u : 4u;
	const uint64_t src                 = buffer[1] | (static_cast<uint64_t>(buffer[2]) << 32u);
	const uint64_t dst                 = buffer[3] | (static_cast<uint64_t>(buffer[4]) << 32u);
	uint32_t       reference_clock_dst = 0;
	switch (src_sel) {
		case 9u: reference_clock_dst = 2u; break;
		case 18u: reference_clock_dst = 4u; break;
		default: break;
	}
	if (reference_clock_dst != 0) {
		if (dst_sel != reference_clock_dst || dst == 0 || (dst & (num_bytes - 1u)) != 0) {
			EXIT("unsupported reference-clock copyData, src_sel=0x%02" PRIx32
			     " dst_sel=0x%02" PRIx32 " dst=0x%016" PRIx64 " size=%u\n",
			     src_sel, dst_sel, dst, num_bytes);
		}
		cp.WriteReferenceClock(dst, num_bytes);
		return 5;
	}
	const auto dma_src = CopyDataSrcToDma(src_sel);
	if (dma_src == 2 && num_bytes == 8) {
		EXIT("unsupported 64-bit immediate copyData\n");
	}

	cp.DmaData(0, CopyDataDstToDma(dst_sel), dst_cache, dst, dma_src, src_cache, src, num_bytes, 1,
	           write_confirm, 1);

	return 5;
}

KYTY_CP_OP_PARSER(CpOpDmaData) {
	if (cp.OrdenAcbBarrera()) return 0; // (orden-acb: se repite tras confirmar el ACB)
	MedirLotes::Break(); // (medir-lotes, KYTY_MEDIR_LOTES: corta el lote de draws; una carga si apagado)
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != KYTY_PM4(7, Pm4::IT_DMA_DATA, 0u));

	const uint32_t control  = buffer[0];
	const uint32_t control2 = buffer[5];
	const uint64_t src      = buffer[1] | (static_cast<uint64_t>(buffer[2]) << 32u);
	const uint64_t dst      = buffer[3] | (static_cast<uint64_t>(buffer[4]) << 32u);

	if (control == 0x60000000 && dst == 0x0003022c && (control2 >> 21u) == 0x141u) {
		return 6;
	}

	const uint8_t engine           = static_cast<uint8_t>(control & 0x1u);
	const uint8_t src_cache_policy = static_cast<uint8_t>((control >> 13u) & 0x3u);
	const uint8_t dst_sel          = static_cast<uint8_t>(
	    ((control >> 20u) & 0x3u) | ((control2 >> 25u) & 0x4u) | ((control2 >> 26u) & 0x8u));
	const uint8_t dst_cache_policy = static_cast<uint8_t>((control >> 25u) & 0x3u);
	const uint8_t src_sel          = static_cast<uint8_t>(
	    ((control >> 29u) & 0x3u) | ((control2 >> 24u) & 0x4u) | ((control2 >> 25u) & 0x8u));
	const uint8_t  block_engine  = static_cast<uint8_t>((control >> 31u) & 0x1u);
	const uint8_t  wait_previous = static_cast<uint8_t>((control2 >> 30u) & 0x1u);
	const uint8_t  write_confirm = static_cast<uint8_t>((control2 >> 31u) & 0x1u);
	const uint32_t num_bytes     = control2 & 0x03ffffffu;

	cp.DmaData(engine, dst_sel, dst_cache_policy, dst, src_sel, src_cache_policy, src, num_bytes,
	           wait_previous, write_confirm, block_engine);

	return 6;
}

KYTY_CP_OP_PARSER(CpOpDrawIndex) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0073a00 && cmd_id != 0xc0042700);

	if (cmd_id == 0xc0073a00) {
		uint32_t index_count = buffer[0];
		auto*    index_addr =
		    reinterpret_cast<void*>(buffer[1] | (static_cast<uint64_t>(buffer[2]) << 32u));
		uint32_t max_instance_count = buffer[3];
		uint32_t instance_count     = buffer[6];
		uint32_t flags              = buffer[7];

		EXIT_NOT_IMPLEMENTED(instance_count > max_instance_count);
		EXIT_NOT_IMPLEMENTED((flags & ~0xa0u) != 0);

		cp.DrawIndex({.index_count    = index_count,
		              .index_addr     = index_addr,
		              .instance_count = instance_count});

		return 8;
	}

	if (cmd_id == 0xc0042700) {
		uint32_t max_index_count = buffer[0];
		auto*    index_addr =
		    reinterpret_cast<void*>(buffer[1] | (static_cast<uint64_t>(buffer[2]) << 32u));
		uint32_t index_count = buffer[3];
		uint32_t flags       = buffer[4];

		EXIT_NOT_IMPLEMENTED(index_count > max_index_count);
		EXIT_NOT_IMPLEMENTED((flags & ~0x20u) != 0);

		cp.DrawIndex({.index_count = index_count, .index_addr = index_addr});

		return 5;
	}

	return 1;
}

KYTY_CP_OP_PARSER(CpOpDrawIndirect) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0032400 && cmd_id != 0xc0032500);

	const auto data_offset    = buffer[0];
	const auto draw_initiator = buffer[3];
	const bool indexed        = (cmd_id == 0xc0032500);

	cp.DrawIndirect(data_offset, draw_initiator, indexed);

	return 4;
}

KYTY_CP_OP_PARSER(CpOpDrawIndirectMulti) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0082c00 && cmd_id != 0xc0083800);

	const auto data_offset        = buffer[0];
	const auto count_indirect     = (buffer[3] >> 30u) & 0x1u;
	const auto max_count_or_count = buffer[4];
	auto*      count_addr         = reinterpret_cast<const volatile uint32_t*>(
	    buffer[5] | (static_cast<uint64_t>(buffer[6]) << 32u));
	const auto stride_in_bytes = buffer[7];
	const auto draw_initiator  = buffer[8];
	const bool indexed         = (cmd_id == 0xc0083800);

	if (count_indirect == 0) {
		count_addr = nullptr;
	}

	cp.DrawIndirectMulti(data_offset, max_count_or_count, count_addr, stride_in_bytes,
	                     draw_initiator, indexed);

	return 9;
}

KYTY_CP_OP_PARSER(CpOpDrawIndexOffset) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0033500);

	uint32_t max_index_size = buffer[0];
	uint32_t index_offset   = buffer[1];
	uint32_t index_count    = buffer[2];
	uint32_t flags          = buffer[3];

	EXIT_NOT_IMPLEMENTED(index_count > max_index_size);
	EXIT_NOT_IMPLEMENTED((flags & ~0x20u) != 0);

	cp.DrawIndexOffset(index_offset, index_count);

	return 4;
}

KYTY_CP_OP_PARSER(CpOpDrawIndexAuto) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0012d00);

	uint32_t index_count = buffer[0];
	uint32_t flags       = buffer[1];

	EXIT_NOT_IMPLEMENTED((flags & ~0x22u) != 0);

	cp.DrawIndexAuto({.vertex_count = index_count});

	return 2;
}

KYTY_CP_OP_PARSER(CpOpClearState) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0001200);
	EXIT_NOT_IMPLEMENTED((buffer[0] & ~0xfu) != 0);

	cp.ApplyContextStateOperation(ContextStateOperation::Clear);

	return 1;
}

KYTY_CP_OP_PARSER(CpOpContextState) {
	KYTY_PROFILER_FUNCTION();

	const auto packet_size_dw = KYTY_PM4_LEN(cmd_id);
	EXIT_NOT_IMPLEMENTED(KYTY_PM4_R(cmd_id) != Pm4::R_CONTEXT_STATE);
	EXIT_NOT_IMPLEMENTED(packet_size_dw != 3u && packet_size_dw != 5u);
	EXIT_NOT_IMPLEMENTED(buffer[0] > static_cast<uint32_t>(ContextStateOperation::PushClear));

	cp.ApplyContextStateOperation(static_cast<ContextStateOperation>(buffer[0]));

	return packet_size_dw - 1u;
}

KYTY_CP_OP_PARSER(CpOpDumpConstRam) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0038300);

	auto  offset = buffer[0];
	auto  dw_num = buffer[1];
	auto* dst = reinterpret_cast<uint32_t*>(buffer[2] | (static_cast<uint64_t>(buffer[3]) << 32u));

	EXIT_NOT_IMPLEMENTED(dw_num >= 0x3000);
	EXIT_NOT_IMPLEMENTED(offset > 0xbffc);
	EXIT_NOT_IMPLEMENTED((offset & 0x3u) != 0);

	cp.DumpConstRam(dst, offset, dw_num);

	return 4;
}

KYTY_CP_OP_PARSER(CpOpEventWrite) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(((cmd_id >> 8u) & 0xffu) != Pm4::IT_EVENT_WRITE);

	const auto packet_size_dw = KYTY_PM4_LEN(cmd_id);
	uint32_t   event_index    = (buffer[0] >> 8u) & 0x7u;
	uint32_t   event_type     = (buffer[0]) & 0x3fu;
	uint64_t   event_address  = 0;

	if (event_type == 0x39u) {
		EXIT_NOT_IMPLEMENTED(packet_size_dw != 4u);
		event_address = buffer[1] | (static_cast<uint64_t>(buffer[2]) << 32u);
	}

	// (otros2: op46 by event type, measured only)
	const bool     timed = Otros2::Mode() != 0 && Otros2::g_timed.load(std::memory_order_relaxed);
	const uint64_t t0    = timed ? __rdtsc() : 0;
	cp.TriggerEvent(event_type, event_index, event_address);
	if (timed) {
		Otros2::g_event_cycles[event_type] += __rdtsc() - t0;
		++Otros2::g_event_count[event_type];
	}

	return packet_size_dw - 1u;
}

KYTY_CP_OP_PARSER(CpOpEventWriteEop) {
	if (cp.OrdenAcbBarrera()) return 0; // (orden-acb: se repite tras confirmar el ACB)
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0044700);

	uint32_t cache_policy       = (buffer[0] >> 25u) & 0x3u;
	uint32_t event_write_dest   = ((buffer[0] >> 23u) & 0x10u) | ((buffer[2] >> 16u) & 0x01u);
	uint32_t eop_event_type     = (buffer[0]) & 0x3fu;
	uint32_t cache_action       = (buffer[0] >> 12u) & 0x3fu;
	uint32_t event_index        = (buffer[0] >> 8u) & 0x7u;
	uint32_t event_write_source = ((buffer[2] >> 29u) & 0x7u);
	uint32_t interrupt_selector = (buffer[2] >> 24u) & 0x7u;
	auto*    dst_gpu_addr =
	    reinterpret_cast<void*>(buffer[1] | (static_cast<uint64_t>(buffer[2] & 0xffffu) << 32u));
	uint64_t value = (buffer[3] | (static_cast<uint64_t>(buffer[4]) << 32u));

	cp.WriteAtEndOfPipe64(cache_policy, event_write_dest, eop_event_type, cache_action, event_index,
	                      event_write_source, dst_gpu_addr, value, interrupt_selector);

	return 5;
}

KYTY_CP_OP_PARSER(CpOpEventWriteEos) {
	if (cp.OrdenAcbBarrera()) return 0; // (orden-acb: se repite tras confirmar el ACB)
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0034802);

	uint32_t cache_policy       = (buffer[0] >> 25u) & 0x3u;
	uint32_t event_write_dest   = 0;
	uint32_t eop_event_type     = (buffer[0]) & 0x3fu;
	uint32_t cache_action       = (buffer[0] >> 12u) & 0x3fu;
	uint32_t event_index        = (buffer[0] >> 8u) & 0x7u;
	uint32_t event_write_source = ((buffer[2] >> 29u) & 0x7u);
	uint32_t interrupt_selector = (buffer[2] >> 24u) & 0x7u;

	auto* dst_gpu_addr =
	    reinterpret_cast<void*>(buffer[1] | (static_cast<uint64_t>(buffer[2] & 0xffffu) << 32u));
	uint32_t value = buffer[3];

	cp.WriteAtEndOfPipe32(cache_policy, event_write_dest, eop_event_type, cache_action, event_index,
	                      event_write_source, dst_gpu_addr, value, interrupt_selector);

	return 4;
}

KYTY_CP_OP_PARSER(CpOpFlip) {
	if (cp.OrdenAcbBarrera()) return 0; // (orden-acb: se repite tras confirmar el ACB)
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc004105c);

	CommandProcessor::FlipInfo f;

	f.handle    = static_cast<int>(buffer[0]);
	f.index     = static_cast<int>(buffer[1]);
	f.flip_mode = static_cast<int>(buffer[2]);
	f.flip_arg  = static_cast<int64_t>(buffer[3] | (static_cast<uint64_t>(buffer[4]) << 32u));

	cp.SetFlip(f);
	cp.Flip();
	return 5;
}

KYTY_CP_OP_PARSER(CpOpSuperResolution) {
	KYTY_PROFILER_FUNCTION();

	const auto body = KYTY_PM4_LEN(cmd_id) - 1;
	cp.SuperResolution(buffer, body);
	return body;
}

KYTY_CP_OP_PARSER(CpOpIncrementCeCounter) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0008400);
	EXIT_NOT_IMPLEMENTED(buffer[0] != 1);

	cp.IncrementCe();

	return 1;
}

KYTY_CP_OP_PARSER(CpOpIncrementDeCounter) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0008500);
	EXIT_NOT_IMPLEMENTED(buffer[0] != 0);

	cp.IncrementDe();

	return 1;
}

KYTY_CP_OP_PARSER(CpOpIndexType) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0002A00);

	cp.SetIndexType(buffer[0]);

	return 1;
}

KYTY_CP_OP_PARSER(CpOpIndexBufferSize) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0001300);

	cp.SetIndexBufferSize(buffer[0]);

	return 1;
}

KYTY_CP_OP_PARSER(CpOpIndexBase) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0012600);

	auto index_base_addr = buffer[0] | (static_cast<uint64_t>(buffer[1]) << 32u);

	cp.SetIndexBaseAddress(index_base_addr);

	return 2;
}

KYTY_CP_OP_PARSER(CpOpSetBase) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(((cmd_id >> 8u) & 0xffu) != Pm4::IT_SET_BASE);
	EXIT_NOT_IMPLEMENTED(KYTY_PM4_LEN(cmd_id) != 4u);

	auto base_index = buffer[0] & 0xfu;
	auto base_addr  = (buffer[1] & ~0x7ull) | (static_cast<uint64_t>(buffer[2] & 0xffffu) << 32u);
	// libSceAgc::setBaseIndirectArgs encodes Gnmp::ShaderType in PM4 header bit 1.
	auto shader_type = (cmd_id >> 1u) & 0x3u;

	EXIT_NOT_IMPLEMENTED(base_index != 1u);
	EXIT_NOT_IMPLEMENTED(shader_type > 1u);

#ifdef KYTY_LOCAL_VULKAN_RECORDING // [MT-WEAVE]
	if (Weave::Active()) [[unlikely]] { // ([weave-desconfia] args) donde puso cada hilo su ultimo SET_BASE // [MT-WEAVE]
		if (Weave::t_thread == Weave::Thread::Reader) // [MT-WEAVE]
			Weave::t_set_base_at = Weave::t_lector_at; // [MT-WEAVE]
		else if (Weave::t_thread == Weave::Thread::None) // [MT-WEAVE]
			Weave::t_set_base_at = reinterpret_cast<uint64_t>(buffer - 1); // [MT-WEAVE]
	} // [MT-WEAVE]
#endif // [MT-WEAVE]
	if (shader_type == 0u) {
		cp.SetDrawIndirectArgsBaseAddress(base_addr);
	} else {
		cp.SetDispatchIndirectArgsBaseAddress(base_addr);
	}

	return 3;
}

KYTY_CP_OP_PARSER(CpOpIndirectBuffer) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(((cmd_id >> 8u) & 0xffu) != Pm4::IT_INDIRECT_BUFFER);

	if (KYTY_PM4_LEN(cmd_id) == 14u) {
		return CpOpBranch(cp, cmd_id, buffer, dw, num_dw);
	}

	EXIT_NOT_IMPLEMENTED(KYTY_PM4_LEN(cmd_id) != 4u);

	const uint32_t control = buffer[2];

	const uint32_t control_flags = control & 0x0fe00000u;
	if (control_flags != 0x0f200000u) {
		LOGF("\t temporary: accepting PS5 indirect buffer control flags = 0x%08" PRIx32 "\n",
		     control_flags);
	}

	auto* indirect_buffer =
	    reinterpret_cast<const uint32_t*>(buffer[0] | (static_cast<uint64_t>(buffer[1]) << 32u));
	uint32_t                     indirect_num_dw = control & 0xfffffu;
	static std::atomic<uint32_t> indirect_log_count {0};
	if (indirect_log_count.fetch_add(1) < 128) {
		LOGF("\t indirect buffer: addr=0x%016" PRIx64 ", num_dw=%" PRIu32 ", control=0x%08" PRIx32
		     "\n",
		     reinterpret_cast<uint64_t>(indirect_buffer), indirect_num_dw, control);
	}

	if (indirect_num_dw == 0) {
		return 3;
	}
	if (indirect_buffer == nullptr) {
		EXIT("indirect command buffer has null address, num_dw = %" PRIu32
		     ", control = 0x%08" PRIx32 "\n",
		     indirect_num_dw, buffer[2]);
	}

	if (!SyncCommandMemory(reinterpret_cast<uint64_t>(indirect_buffer),
	                       uint64_t {indirect_num_dw} * sizeof(uint32_t), "IndirectBuffer"))
		return 3;
	GraphicsDbgDumpDcb("ci", indirect_num_dw, indirect_buffer);

	cp.ProcessIndirectBuffer({indirect_buffer, indirect_num_dw});

	return 3;
}

// KYTY_PM4_REGFILE (live 0..2, default 0; re-notes agent/tasks/20261103-PM4-REGFILE.md; the studio's census and plan,
// docs/kyty-facts/PM4-REGFILE-PLAN.md): the indirect register tables (SET_*_REG_INDIRECT, ~252,100 values a frame at 1-1)
// call a handler per value; 70 % of the values go to handlers that store the value into one context field (raw) or do
// nothing (ign). The register file is the HW context already (no dirty bits), so 1 replaces those calls by the store
// itself (or nothing), through a per-offset descriptor; the other handlers (dec, rmw, side, sgpr) are still called.
// 2 = verify: the calls run, and each raw value's field must hold the value after its call (pm4_regfile_mismatch: 0).
// Which handler is which is proved, not trusted: the candidates are the studio's ign / raw classes (its classifier,
// pm4-regfile-classifier-20261103), and at the first packet with the switch on each candidate's own handler runs on the
// command processor's contexts from four base states (the live one, all zeros, all ones, a non-uniform fill) with two
// complementary values: a raw one must change exactly the one aligned dword it
// stores, to the value, in every run, an ign one nothing, and neither any byte of the command processor outside the
// contexts; any other demotes it to its call (named in the engage line's report). The contexts are restored after.
extern "C" {
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_pm4_regfile {0};
}

namespace Pm4Regfile {
namespace {

enum Kind : uint8_t { Call = 0, Ign = 1, Raw = 2 };
enum Object : uint8_t { CtxObject = 0, ShObject = 1, UcObject = 2 };
struct Desc {
	uint32_t byte_off = 0;
	uint8_t  kind     = Call;
	uint8_t  object   = CtxObject;
};
Desc g_cx[Pm4::CX_NUM];
Desc g_sh[Pm4::SH_NUM];
Desc g_uc[Pm4::UC_NUM];
bool g_ready = false; // (the GPU thread's: the descriptors are built once, at the first packet with the switch on)

static_assert(std::is_trivially_copyable_v<HW::Context> && std::is_trivially_copyable_v<HW::Shader> &&
              std::is_trivially_copyable_v<HW::UserConfig>);

// The candidates: the studio's classifier's ign and raw rows (the rest stays a call whatever the probe says).
void MarkCandidates() {
	auto set = [](Desc* table, uint32_t size, uint32_t first, uint32_t last, uint32_t step, uint8_t kind) {
		for (uint32_t off = first; off <= last && off < size; off += step) table[off].kind = kind;
	};
	auto cx = [&](uint8_t kind, std::initializer_list<uint32_t> regs) {
		for (uint32_t r: regs) set(g_cx, Pm4::CX_NUM, r, r, 1, kind);
	};
	auto sh = [&](uint8_t kind, std::initializer_list<uint32_t> regs) {
		for (uint32_t r: regs) set(g_sh, Pm4::SH_NUM, r, r, 1, kind);
	};
	auto uc = [&](uint8_t kind, std::initializer_list<uint32_t> regs) {
		for (uint32_t r: regs) set(g_uc, Pm4::UC_NUM, r, r, 1, kind);
	};
	set(g_cx, Pm4::CX_NUM, Pm4::SPI_PS_INPUT_CNTL_0, Pm4::SPI_PS_INPUT_CNTL_31, 1, Raw);
	set(g_cx, Pm4::CX_NUM, Pm4::CB_COLOR0_CLEAR_WORD0, Pm4::CB_COLOR7_CLEAR_WORD0, 15, Raw);
	set(g_cx, Pm4::CX_NUM, Pm4::CB_COLOR0_CLEAR_WORD1, Pm4::CB_COLOR7_CLEAR_WORD1, 15, Raw);
	set(g_cx, Pm4::CX_NUM, Pm4::PA_CL_VPORT_XSCALE, Pm4::PA_CL_VPORT_XSCALE_15, 6, Raw);
	set(g_cx, Pm4::CX_NUM, Pm4::PA_CL_VPORT_XOFFSET, Pm4::PA_CL_VPORT_XOFFSET_15, 6, Raw);
	set(g_cx, Pm4::CX_NUM, Pm4::PA_CL_VPORT_YSCALE, Pm4::PA_CL_VPORT_YSCALE_15, 6, Raw);
	set(g_cx, Pm4::CX_NUM, Pm4::PA_CL_VPORT_YOFFSET, Pm4::PA_CL_VPORT_YOFFSET_15, 6, Raw);
	set(g_cx, Pm4::CX_NUM, Pm4::PA_CL_VPORT_ZSCALE, Pm4::PA_CL_VPORT_ZSCALE_15, 6, Raw);
	set(g_cx, Pm4::CX_NUM, Pm4::PA_CL_VPORT_ZOFFSET, Pm4::PA_CL_VPORT_ZOFFSET_15, 6, Raw);
	set(g_cx, Pm4::CX_NUM, Pm4::PA_SC_VPORT_ZMIN_0, Pm4::PA_SC_VPORT_ZMIN_15, 2, Raw);
	set(g_cx, Pm4::CX_NUM, Pm4::PA_SC_VPORT_ZMAX_0, Pm4::PA_SC_VPORT_ZMAX_15, 2, Raw);
	cx(Raw, {Pm4::SPI_VS_OUT_CONFIG, Pm4::SPI_SHADER_POS_FORMAT, Pm4::SPI_SHADER_IDX_FORMAT, Pm4::PA_CL_VS_OUT_CNTL,
	         Pm4::GE_NGG_SUBGRP_CNTL, Pm4::VGT_GS_INSTANCE_CNT, Pm4::VGT_GS_ONCHIP_CNTL, Pm4::VGT_HOS_MAX_TESS_LEVEL,
	         Pm4::VGT_HOS_MIN_TESS_LEVEL, Pm4::GE_MAX_OUTPUT_PER_SUBGROUP, Pm4::VGT_ESGS_RING_ITEMSIZE,
	         Pm4::VGT_GS_MAX_VERT_OUT, Pm4::VGT_PRIMITIVEID_EN, Pm4::VGT_REUSE_OFF, Pm4::VGT_MULTI_PRIM_IB_RESET_INDX,
	         Pm4::VGT_TESS_DISTRIBUTION, Pm4::VGT_SHADER_STAGES_EN, Pm4::VGT_LS_HS_CONFIG, Pm4::VGT_GS_OUT_PRIM_TYPE,
	         Pm4::VGT_TF_PARAM, Pm4::SPI_SHADER_Z_FORMAT, Pm4::SPI_PS_INPUT_ENA, Pm4::SPI_PS_INPUT_ADDR,
	         Pm4::SPI_PS_IN_CONTROL, Pm4::SPI_BARYC_CNTL, Pm4::CB_SHADER_MASK, Pm4::PA_SC_SHADER_CONTROL,
	         Pm4::CB_TARGET_MASK, Pm4::PA_CL_VTE_CNTL, Pm4::DB_DEPTH_CLEAR});
	set(g_cx, Pm4::CX_NUM, Pm4::DB_SRESULTS_COMPARE_STATE0, Pm4::DB_SRESULTS_COMPARE_STATE1, 1, Ign);
	cx(Ign, {Pm4::TA_BC_BASE_ADDR, Pm4::TA_BC_BASE_ADDR_HI, Pm4::PA_SU_POINT_SIZE, Pm4::PA_SU_POINT_MINMAX,
	         Pm4::CB_DCC_CONTROL, Pm4::VGT_DRAW_PAYLOAD_CNTL, Pm4::VGT_PRIMITIVEID_RESET, Pm4::PA_CL_OBJPRIM_ID_CNTL,
	         Pm4::PA_SC_FOV_WINDOW_LR, Pm4::PA_SC_FOV_WINDOW_TB, Pm4::PA_SC_FSR_ENABLE, Pm4::FSR_RECURSIONS0,
	         Pm4::FSR_RECURSIONS1, Pm4::PA_SC_AA_MASK_X0Y0_X1Y0, Pm4::PA_SC_AA_MASK_X0Y1_X1Y1,
	         Pm4::PS_SHADER_SAMPLE_EXCLUSION_MASK, Pm4::PA_SU_VTX_CNTL, Pm4::PA_SC_BINNER_CNTL_0,
	         Pm4::PA_SC_BINNER_CNTL_1, Pm4::PA_SC_CONSERVATIVE_RASTERIZATION_CNTL, Pm4::DB_ALPHA_TO_MASK,
	         Pm4::DB_COUNT_CONTROL, Pm4::DB_RENDER_OVERRIDE2, Pm4::DB_DFSM_CONTROL, Pm4::DB_RMI_L2_CACHE_CONTROL,
	         Pm4::CB_RMI_GL2_CACHE_CONTROL});
	sh(Ign, {Pm4::SPI_SHADER_PACE_ID_PS, Pm4::SPI_GRAPHICS_SHADER_CONTROL_PS, Pm4::SPI_SHADER_PACE_ID_GS,
	         Pm4::SPI_SHADER_PGM_RSRC4_GS, Pm4::SPI_GRAPHICS_SHADER_CONTROL_GS, Pm4::SPI_SHADER_PGM_CHKSUM_HS,
	         Pm4::SPI_SHADER_PGM_RSRC4_HS, Pm4::SPI_GRAPHICS_SHADER_CONTROL_HS});
	// (Not empty here, unlike the classifier's table: SetHsUserDataAddress merges one 32-bit half of the 64-bit address, one
	// dword: a raw candidate, which the proof accepts or keeps as a call.)
	sh(Raw, {Pm4::SPI_SHADER_USER_DATA_ADDR_LO_HS, Pm4::SPI_SHADER_USER_DATA_ADDR_HI_HS});
	uc(Raw, {Pm4::VGT_OBJECT_ID, Pm4::GE_INDX_OFFSET, Pm4::GE_MULTI_PRIM_IB_RESET_EN});
	uc(Ign, {Pm4::TEXTURE_GRADIENT_FACTORS, Pm4::TEXTURE_GRADIENT_CONTROL, Pm4::IA_MULTI_VGT_PARAM,
	         Pm4::TA_CS_BC_BASE_ADDR, Pm4::TA_CS_BC_BASE_ADDR_HI, Pm4::UC_PARAMETER_OVERSUBSCRIPTION});
}

struct Probe {
	uint8_t*             object[3];
	size_t               size[3];
	std::vector<uint8_t> live[3], after[3];
	// The command processor's own bytes outside the three contexts: a candidate must not change them either.
	const uint8_t*       cp_bytes = nullptr;
	size_t               cp_size  = 0;
	std::vector<uint8_t> cp_before;
};

// Whether [begin, end) of the command processor lies in one of the contexts.
[[nodiscard]] bool InContexts(const Probe& p, size_t i) {
	for (int o = 0; o < 3; ++o) {
		const auto start = static_cast<size_t>(p.object[o] - p.cp_bytes);
		if (i >= start && i < start + p.size[o]) return true;
	}
	return false;
}

// One candidate's handler from each base state with each value: its kind and field, or Call.
template <class Func>
Desc ProveOne(CommandProcessor& cp, Probe& p, Func func, uint32_t off, uint8_t claimed) {
	constexpr uint32_t values[2] = {0xa5c30f1eu, 0x5a3cf0e1u};
	Desc found {};
	bool have = false;
	for (int base = 0; base < 4; ++base) {
		for (uint32_t value: values) {
			for (int o = 0; o < 3; ++o) {
				if (base == 0) std::memcpy(p.object[o], p.live[o].data(), p.size[o]);
				else if (base == 3)
					for (size_t i = 0; i < p.size[o]; ++i) p.object[o][i] = static_cast<uint8_t>(i * 0x9du + 0x5bu);
				else std::memset(p.object[o], base == 1 ? 0x00 : 0xff, p.size[o]);
				std::memcpy(p.after[o].data(), p.object[o], p.size[o]);
			}
			std::memcpy(p.cp_before.data(), p.cp_bytes, p.cp_size);
			func(cp, off, value);
			for (size_t i = 0; i < p.cp_size; ++i)
				if (p.cp_bytes[i] != p.cp_before[i] && !InContexts(p, i)) return {};
			int    changed_object = -1;
			size_t first = SIZE_MAX, last = 0;
			for (int o = 0; o < 3; ++o) {
				if (std::memcmp(p.object[o], p.after[o].data(), p.size[o]) == 0) continue;
				for (size_t i = 0; i < p.size[o]; ++i) {
					if (p.object[o][i] == p.after[o][i]) continue;
					if (changed_object != -1 && changed_object != o) return {};
					changed_object = o;
					first          = std::min(first, i);
					last           = std::max(last, i);
				}
			}
			if (claimed == Ign) {
				if (changed_object != -1) return {};
				continue;
			}
			// (Raw: the bytes that changed lie in one aligned dword, which now holds the value. A byte the value shares
			// with the base does not change: the other value and the other bases see it. A run that changes nothing
			// rejects it: a store of only some values, or only in some states, is no raw store; the bases other than the
			// live one never hold either value, so only that one could, about once in 2^32: the register then stays a call.)
			if (changed_object == -1) return {};
			const auto window = static_cast<uint32_t>(first & ~size_t {3});
			if (last >= window + 4u || window + 4u > p.size[changed_object] ||
			    std::memcmp(p.object[changed_object] + window, &value, 4) != 0)
				return {};
			if (have && (found.object != changed_object || found.byte_off != window)) return {};
			found = {window, Raw, static_cast<uint8_t>(changed_object)};
			have  = true;
		}
	}
	if (claimed == Ign) return {0, Ign, CtxObject};
	return have ? found : Desc {};
}

void Build(CommandProcessor& cp, uint32_t mode) {
	MarkCandidates();
	Probe p {};
	p.object[CtxObject] = reinterpret_cast<uint8_t*>(&cp.GetCtx());
	p.object[ShObject]  = reinterpret_cast<uint8_t*>(&cp.GetShCtx());
	p.object[UcObject]  = reinterpret_cast<uint8_t*>(&cp.GetUcfg());
	p.size[CtxObject]   = sizeof(HW::Context);
	p.size[ShObject]    = sizeof(HW::Shader);
	p.size[UcObject]    = sizeof(HW::UserConfig);
	for (int o = 0; o < 3; ++o) {
		p.live[o].assign(p.object[o], p.object[o] + p.size[o]);
		p.after[o].resize(p.size[o]);
	}
	p.cp_bytes = reinterpret_cast<const uint8_t*>(&cp);
	p.cp_size  = sizeof(CommandProcessor);
	p.cp_before.resize(p.cp_size);
	uint32_t raw = 0, ign = 0, demoted = 0, candidates = 0;
	char     report[512] = {};
	size_t   used        = 0;
	auto     prove       = [&](const char* space, Desc* table, uint32_t count, auto* funcs) {
		for (uint32_t off = 0; off < count; ++off) {
			const uint8_t claimed = table[off].kind;
			if (claimed == Call) continue;
			candidates++;
			table[off] = funcs[off] != nullptr ? ProveOne(cp, p, funcs[off], off, claimed) : Desc {};
			if (table[off].kind == Raw) raw++;
			else if (table[off].kind == Ign) ign++;
			else {
				demoted++;
				if (used + 16 < sizeof(report))
					used += static_cast<size_t>(std::snprintf(report + used, sizeof(report) - used, " %s:0x%x", space, off));
			}
		}
	};
	prove("cx", g_cx, Pm4::CX_NUM, g_hw_ctx_indirect_func);
	prove("sh", g_sh, Pm4::SH_NUM, g_hw_sh_indirect_func);
	prove("uc", g_uc, Pm4::UC_NUM, g_hw_uc_indirect_func);
	for (int o = 0; o < 3; ++o) std::memcpy(p.object[o], p.live[o].data(), p.size[o]);
	std::printf("PM4 regfile: on (KYTY_PM4_REGFILE=%u: %u raw and %u ign registers of %u candidates, %u kept as calls%s%s)\n",
	            mode, raw, ign, candidates, demoted, demoted != 0 ? ":" : "", report);
	std::fflush(stdout);
	g_ready = true;
}

// Per packet (the GPU thread): the switch, read once, and the descriptors built at its first use.
[[nodiscard]] inline uint32_t Mode(CommandProcessor& cp) {
	const uint32_t mode = kyty_local_pm4_regfile.load(std::memory_order_relaxed);
	if (mode != 0 && !g_ready) Build(cp, mode);
	return mode;
}

// The value at `off` (its descriptor `d`, not Call): stored (or nothing) in mode 1; called and checked in mode 2.
template <class Func>
inline void Apply(CommandProcessor& cp, uint8_t* const* base, const Desc& d, uint32_t mode, Func func, uint32_t off,
                  uint32_t value, uint32_t& mismatches) {
	if (mode == 1) {
		if (d.kind == Raw) std::memcpy(base[d.object] + d.byte_off, &value, 4);
		return;
	}
	func(cp, off, value);
	if (d.kind == Raw && std::memcmp(base[d.object] + d.byte_off, &value, 4) != 0) mismatches++;
}

inline void Count(uint32_t fast, uint32_t mismatches) {
	if (fast != 0) LiveCounters::Add(LiveCounters::Pm4RegfileFast, fast);
	if (mismatches != 0) LiveCounters::Add(LiveCounters::Pm4RegfileMismatch, mismatches);
}

} // namespace
} // namespace Pm4Regfile

// (otros2, KYTY_OTROS2: B, otros2.h) SET_CONTEXT_REG_INDIRECT decisions per block address (each walking thread its own).
namespace Otros2Memo {
struct Op {
	uint8_t  kind;   // 0 a regfile raw store (object, byte offset `at`), 1 a handler call (register `at`)
	uint8_t  object;
	uint32_t at;
	uint32_t value;
};
struct Entry {
	uint64_t             address = 0;
	uint32_t             pairs   = 0;
	uint32_t             rf_mode = ~0u;
	uint32_t             rf_fast = 0;
	std::vector<uint8_t> bytes;
	std::vector<Op>      ops;
};
inline constexpr uint64_t                      Entries = 1024;
inline thread_local std::array<Entry, Entries> t_memo;
} // namespace Otros2Memo

#include "native/state-cache.inc" // (g1, KYTY_G1_PROBE / KYTY_G1_STATE: the indirect blocks' probe and state delta)

KYTY_CP_OP_PARSER(CpOpIndirectCxRegs) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(((cmd_id >> 8u) & 0xffu) != Pm4::IT_SET_CONTEXT_REG_INDIRECT);
	EXIT_NOT_IMPLEMENTED(KYTY_PM4_LEN(cmd_id) != 5u);

	auto* indirect_buffer =
	    reinterpret_cast<uint32_t*>((static_cast<uint64_t>(buffer[0]) & 0xfffffffcu) |
	                                (static_cast<uint64_t>(buffer[1]) << 32u));
	uint32_t indirect_num_dw = buffer[3] & 0x3fffu;

	if (indirect_num_dw == 0) {
		return KYTY_PM4_LEN(cmd_id) - 1u;
	}
	if (indirect_buffer == nullptr) {
		EXIT("indirect CX registers have null address, num_regs = %" PRIu32 "\n", indirect_num_dw);
	}
	const auto indirect_address = reinterpret_cast<uint64_t>(indirect_buffer);
	t_ras_src = indirect_address, t_ras_kind = 2; // (sombras29: el bloque)
	G1State::Block g1_block(0u, cp, indirect_num_dw); // (g1, KYTY_G1_PROBE / KYTY_G1_STATE; native/state-cache.inc)
	const bool     g1_applies = SyncCommandMemory(indirect_address, uint64_t {indirect_num_dw} * 8u, "IndirectCxRegs");
	// (Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): fuera del hilo de la GPU, los pares de la copia
	// comprobada, GuardTable; en el hilo de la GPU y con KYTY_WEAVE apagado no cambia nada.)
	if (g1_applies && !GuardTable(indirect_buffer, indirect_num_dw, 0u, buffer - 1)) return KYTY_PM4_LEN(cmd_id) - 1u; // [MT-WEAVE]
	if (Repite::On() && g1_applies) // (repite-medida, KYTY_REPITE_MEDIDA=1: su contenido en la huella del trozo)
		Repite::Table(false, indirect_buffer, indirect_num_dw, [](uint32_t o) { return NormalizeRegisterOffset(o); });
	if (g1_block.Synced(indirect_buffer, g1_applies) || !g1_applies) return KYTY_PM4_LEN(cmd_id) - 1u;
	// (KYTY_PM4_REGFILE: the switch read once a packet; proven raw / ign offsets skip their calls.)
	const uint32_t rf_mode = Pm4Regfile::Mode(cp);
	uint8_t* const rf_base[3] = {reinterpret_cast<uint8_t*>(&cp.GetCtx()), reinterpret_cast<uint8_t*>(&cp.GetShCtx()),
	                             reinterpret_cast<uint8_t*>(&cp.GetUcfg())};
	uint32_t       rf_fast = 0, rf_mismatches = 0;
	// (otros2, KYTY_OTROS2: B, otros2.h) The loop below, `compile` (when given) collecting its decisions.
	const auto normal = [&](std::vector<Otros2Memo::Op>* compile) {
		const uint32_t* pairs = indirect_buffer;
		for (uint32_t i = 0; i < indirect_num_dw; i++, pairs += 2) {
			// Keep the encoded offset for packet control values, and use the normalized offset
			// only for register dispatch.
			auto raw_cmd_offset = pairs[0];
			auto cmd_offset     = NormalizeRegisterOffset(raw_cmd_offset);
			auto value          = pairs[1];

			if (HwCtxTrySetFakeRegister(cmd_offset, value)) {
				continue;
			}

			// The sentinel is an encoded descriptor value and must be checked before normalization.
			if (raw_cmd_offset == 0xffffffffu) {
				static bool logged = false;
				if (!logged) {
					LOGF("\t temporary: skipping indirect CX sentinel pair offset = 0xffffffff, value "
					     "= 0x%08" PRIx32 "\n",
					     value);
					logged = true;
				}
				continue;
			}

			if (cmd_offset >= Pm4::CX_NUM) {
				static std::atomic<uint32_t> log_count {0};
				if (log_count.fetch_add(1, std::memory_order_relaxed) < 16) {
					LOGF("\t temporary: skipping unknown indirect CX extended offset = 0x%08" PRIx32
					     ", value = 0x%08" PRIx32 "\n",
					     cmd_offset, value);
				}
				continue;
			}

			auto pfunc = g_hw_ctx_indirect_func[cmd_offset & (Pm4::CX_NUM - 1)];

			if (pfunc == nullptr) {
				ReportIndirectRegister("cx", indirect_address, indirect_num_dw, i, raw_cmd_offset, value);
				continue;
			}

			if (rf_mode != 0) {
				if (const auto& d = Pm4Regfile::g_cx[cmd_offset & (Pm4::CX_NUM - 1)]; d.kind != Pm4Regfile::Call) {
					rf_fast++;
					if (compile != nullptr && d.kind == Pm4Regfile::Raw)
						compile->push_back({0, static_cast<uint8_t>(d.object), d.byte_off, value});
					Pm4Regfile::Apply(cp, rf_base, d, rf_mode, pfunc, cmd_offset, value, rf_mismatches);
					continue;
				}
			}
			if (compile != nullptr) compile->push_back({1, 0, cmd_offset & (Pm4::CX_NUM - 1), value});
			pfunc(cp, cmd_offset, value);
		}
	};
	const uint32_t memo_mode = rf_mode != 2 && Otros2::Active() && Otros2::MemoOn() ? Otros2::Mode() : 0u; // (11-21: B off by default)
	if (memo_mode == 0) {
		normal(nullptr);
	} else {
		const bool     timed = Otros2::g_timed.load(std::memory_order_relaxed);
		const uint64_t t0    = timed ? __rdtsc() : 0;
		auto&          e     = Otros2Memo::t_memo[(indirect_address >> 3u) % Otros2Memo::Entries];
		const size_t   bytes = size_t {indirect_num_dw} * 8u;
		if (e.address == indirect_address && e.pairs == indirect_num_dw && e.rf_mode == rf_mode &&
		    std::memcmp(e.bytes.data(), indirect_buffer, bytes) == 0) {
			const auto replay = [&] {
				for (const auto& op: e.ops) {
					if (op.kind == 0) std::memcpy(rf_base[op.object] + op.at, &op.value, 4);
					else g_hw_ctx_indirect_func[op.at](cp, op.at, op.value);
				}
				rf_fast += e.rf_fast;
			};
			if (memo_mode == 2) {
				// (2) The replay's registers against the normal loop's, from the same start.
				const size_t         sizes[3] = {sizeof(HW::Context), sizeof(HW::Shader), sizeof(HW::UserConfig)};
				std::vector<uint8_t> before[3], replayed[3];
				for (int o = 0; o < 3; ++o) before[o].assign(rf_base[o], rf_base[o] + sizes[o]);
				replay();
				for (int o = 0; o < 3; ++o) {
					replayed[o].assign(rf_base[o], rf_base[o] + sizes[o]);
					std::memcpy(rf_base[o], before[o].data(), sizes[o]);
				}
				rf_fast = 0;
				normal(nullptr);
				for (int o = 0; o < 3; ++o) {
					if (std::memcmp(rf_base[o], replayed[o].data(), sizes[o]) == 0) continue;
					if (Otros2::g_discrepancias++ < 8)
						std::printf("[otros2] DISCREPANCIA cx_indirect 0x%016llx pairs=%u object=%d\n",
						            static_cast<unsigned long long>(indirect_address), indirect_num_dw, o);
				}
			} else {
				replay();
			}
			++Otros2::g_memo_hit;
			if (timed) Otros2::g_hit_cycles += __rdtsc() - t0;
		} else {
			e.ops.clear();
			normal(&e.ops);
			e.address = indirect_address;
			e.pairs   = indirect_num_dw;
			e.rf_mode = rf_mode;
			e.rf_fast = rf_fast;
			e.bytes.assign(reinterpret_cast<const uint8_t*>(indirect_buffer),
			               reinterpret_cast<const uint8_t*>(indirect_buffer) + bytes);
			++Otros2::g_memo_miss;
			if (timed) Otros2::g_miss_cycles += __rdtsc() - t0;
		}
	}
	Pm4Regfile::Count(rf_fast, rf_mismatches);

	return KYTY_PM4_LEN(cmd_id) - 1u;
}

KYTY_CP_OP_PARSER(CpOpIndirectShRegs) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(((cmd_id >> 8u) & 0xffu) != Pm4::IT_SET_SH_REG_INDIRECT);
	EXIT_NOT_IMPLEMENTED(KYTY_PM4_LEN(cmd_id) != 5u);

	auto* indirect_buffer =
	    reinterpret_cast<uint32_t*>((static_cast<uint64_t>(buffer[0]) & 0xfffffffcu) |
	                                (static_cast<uint64_t>(buffer[1]) << 32u));
	uint32_t indirect_num_dw = buffer[3] & 0x3fffu;

	if (indirect_num_dw == 0) {
		return KYTY_PM4_LEN(cmd_id) - 1u;
	}
	if (indirect_buffer == nullptr) {
		EXIT("indirect SH registers have null address, num_regs = %" PRIu32 "\n", indirect_num_dw);
	}
	const auto indirect_address = reinterpret_cast<uint64_t>(indirect_buffer);
	G1State::Block g1_block(1u, cp, indirect_num_dw); // (g1, KYTY_G1_PROBE / KYTY_G1_STATE; native/state-cache.inc)
	const bool     g1_applies = SyncCommandMemory(indirect_address, uint64_t {indirect_num_dw} * 8u, "IndirectShRegs");
	// (Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): fuera del hilo de la GPU, los pares de la copia
	// comprobada, GuardTable; en el hilo de la GPU y con KYTY_WEAVE apagado no cambia nada.)
	if (g1_applies && !GuardTable(indirect_buffer, indirect_num_dw, 1u, buffer - 1)) return KYTY_PM4_LEN(cmd_id) - 1u; // [MT-WEAVE]
#ifdef KYTY_LOCAL_VULKAN_RECORDING // [MT-WEAVE]
	if (g1_applies && Weave::DesNota() && !cp.IsAsyncComputeQueue() && Spec::Current() == nullptr) [[unlikely]] { // (solo la cola grafica) // ([weave-desconfia]) el ultimo escritor de cada registro SH // [MT-WEAVE]
		for (uint32_t i = 0; i < indirect_num_dw; ++i) { // [MT-WEAVE]
			const uint32_t o = NormalizeRegisterOffset(indirect_buffer[size_t {i} * 2u]); // [MT-WEAVE]
			if (indirect_buffer[size_t {i} * 2u] != 0xffffffffu && o < Pm4::SH_NUM) // [MT-WEAVE]
				Weave::NotaSh(&cp, o, 1, Weave::Escritor::TablaSh, reinterpret_cast<uint64_t>(buffer - 1), indirect_address); // [MT-WEAVE]
		} // [MT-WEAVE]
	} // [MT-WEAVE]
#endif // [MT-WEAVE]
	if (Repite::On() && g1_applies) // (repite-medida, KYTY_REPITE_MEDIDA=1: su contenido en la huella del trozo)
		Repite::Table(true, indirect_buffer, indirect_num_dw, [](uint32_t o) { return NormalizeRegisterOffset(o); });
	if (g1_block.Synced(indirect_buffer, g1_applies) || !g1_applies) return KYTY_PM4_LEN(cmd_id) - 1u;
	// (KYTY_PM4_REGFILE: the switch read once a packet; proven raw / ign offsets skip their calls.)
	const uint32_t rf_mode = Pm4Regfile::Mode(cp);
	uint8_t* const rf_base[3] = {reinterpret_cast<uint8_t*>(&cp.GetCtx()), reinterpret_cast<uint8_t*>(&cp.GetShCtx()),
	                             reinterpret_cast<uint8_t*>(&cp.GetUcfg())};
	uint32_t       rf_fast = 0, rf_mismatches = 0;

	for (uint32_t i = 0; i < indirect_num_dw; i++, indirect_buffer += 2) {
		auto raw_cmd_offset = indirect_buffer[0];
		auto cmd_offset     = NormalizeRegisterOffset(raw_cmd_offset);
		auto value          = indirect_buffer[1];

		// Not sure if this is correct
		if (cmd_offset == Pm4::SH_NOP || raw_cmd_offset == 0xffffffffu) {
			continue;
		}

		if (cmd_offset >= Pm4::SH_NUM || g_hw_sh_indirect_func[cmd_offset] == nullptr) {
			ReportIndirectRegister("sh", indirect_address, indirect_num_dw, i, raw_cmd_offset, value);
			continue;
		}

		if (rf_mode != 0) {
			if (const auto& d = Pm4Regfile::g_sh[cmd_offset]; d.kind != Pm4Regfile::Call) {
				rf_fast++;
				Pm4Regfile::Apply(cp, rf_base, d, rf_mode, g_hw_sh_indirect_func[cmd_offset], cmd_offset, value,
				                  rf_mismatches);
				continue;
			}
		}
		g_hw_sh_indirect_func[cmd_offset](cp, cmd_offset, value);
	}
	Pm4Regfile::Count(rf_fast, rf_mismatches);

	return KYTY_PM4_LEN(cmd_id) - 1u;
}

KYTY_CP_OP_PARSER(CpOpIndirectUcRegs) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(((cmd_id >> 8u) & 0xffu) != Pm4::IT_SET_UCONFIG_REG_INDIRECT);
	EXIT_NOT_IMPLEMENTED(KYTY_PM4_LEN(cmd_id) != 5u);

	auto* indirect_buffer =
	    reinterpret_cast<uint32_t*>((static_cast<uint64_t>(buffer[0]) & 0xfffffffcu) |
	                                (static_cast<uint64_t>(buffer[1]) << 32u));
	uint32_t indirect_num_dw = buffer[3] & 0x3fffu;

	if (indirect_num_dw == 0) {
		return KYTY_PM4_LEN(cmd_id) - 1u;
	}
	if (indirect_buffer == nullptr) {
		EXIT("indirect UC registers have null address, num_regs = %" PRIu32 "\n", indirect_num_dw);
	}
	const auto indirect_address = reinterpret_cast<uint64_t>(indirect_buffer);
	G1State::Block g1_block(2u, cp, indirect_num_dw); // (g1, KYTY_G1_PROBE / KYTY_G1_STATE; native/state-cache.inc)
	const bool     g1_applies = SyncCommandMemory(indirect_address, uint64_t {indirect_num_dw} * 8u, "IndirectUcRegs");
	// (Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): fuera del hilo de la GPU, los pares de la copia
	// comprobada, GuardTable; en el hilo de la GPU y con KYTY_WEAVE apagado no cambia nada.)
	if (g1_applies && !GuardTable(indirect_buffer, indirect_num_dw, 2u, buffer - 1)) return KYTY_PM4_LEN(cmd_id) - 1u; // [MT-WEAVE]
	if (Repite::On() && g1_applies) // (repite-medida, KYTY_REPITE_MEDIDA=1: su contenido en la huella del trozo)
		Repite::Table(false, indirect_buffer, indirect_num_dw, [](uint32_t o) { return NormalizeRegisterOffset(o); });
	if (g1_block.Synced(indirect_buffer, g1_applies) || !g1_applies) return KYTY_PM4_LEN(cmd_id) - 1u;
	// (KYTY_PM4_REGFILE: the switch read once a packet; proven raw / ign offsets skip their calls.)
	const uint32_t rf_mode = Pm4Regfile::Mode(cp);
	uint8_t* const rf_base[3] = {reinterpret_cast<uint8_t*>(&cp.GetCtx()), reinterpret_cast<uint8_t*>(&cp.GetShCtx()),
	                             reinterpret_cast<uint8_t*>(&cp.GetUcfg())};
	uint32_t       rf_fast = 0, rf_mismatches = 0;
	for (uint32_t i = 0; i < indirect_num_dw; i++, indirect_buffer += 2) {
		auto raw_cmd_offset = indirect_buffer[0];
		auto cmd_offset     = NormalizeRegisterOffset(raw_cmd_offset);
		auto value          = indirect_buffer[1];

		// Not sure if this is correct
		// if (raw_cmd_offset != cmd_offset) {
		// 	LOGF_COLOR(Log::Color::Red,
		// 	           "\t temporary: normalized indirect UC register offset 0x%08" PRIx32
		// 	           " -> 0x%08" PRIx32 "\n",
		// 	           raw_cmd_offset, cmd_offset);
		// }
		if (cmd_offset == Pm4::UC_NOP) {
			continue;
		}
		if (cmd_offset >= Pm4::UC_NUM || g_hw_uc_indirect_func[cmd_offset] == nullptr) {
			ReportIndirectRegister("uc", indirect_address, indirect_num_dw, i, raw_cmd_offset, value);
			continue;
		}
		if (rf_mode != 0) {
			if (const auto& d = Pm4Regfile::g_uc[cmd_offset]; d.kind != Pm4Regfile::Call) {
				rf_fast++;
				Pm4Regfile::Apply(cp, rf_base, d, rf_mode, g_hw_uc_indirect_func[cmd_offset], cmd_offset, value,
				                  rf_mismatches);
				continue;
			}
		}
		g_hw_uc_indirect_func[cmd_offset](cp, cmd_offset, value);
	}
	Pm4Regfile::Count(rf_fast, rf_mismatches);

	return KYTY_PM4_LEN(cmd_id) - 1u;
}

KYTY_CP_OP_PARSER(CpOpMarker) {
	KYTY_PROFILER_FUNCTION();

	// EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0001000);

	uint32_t id     = buffer[0] & 0xfffu;
	uint32_t len_dw = ((cmd_id >> 16u) & 0x3fffu);

	switch (id) {
		case 0x0: break;
		case 0x4: cp.SetUserDataMarker(HW::UserSgprType::Vsharp); break;
		case 0xd: cp.SetUserDataMarker(HW::UserSgprType::Region); break;
		case 0x777: {
			cp.Flip();
			break;
		}
		case 0x778: {
			auto* addr =
			    reinterpret_cast<void*>(buffer[1] | (static_cast<uint64_t>(buffer[2]) << 32u));
			uint32_t value = buffer[3];
			cp.Flip(addr, value);
			break;
		}
		case 0x781: {
			auto* addr =
			    reinterpret_cast<void*>(buffer[1] | (static_cast<uint64_t>(buffer[2]) << 32u));
			uint32_t value          = buffer[3];
			uint32_t eop_event_type = buffer[4];
			uint32_t cache_action   = buffer[5];
			cp.FlipWithInterrupt(eop_event_type, cache_action, addr, value);
			break;
		}
		default: EXIT("unknown marker at %05" PRIx32 ": 0x%" PRIx32 "\n", num_dw - dw, id);
	}

	return len_dw + 1;
}

KYTY_CP_OP_PARSER(CpOpNop) {
	KYTY_PROFILER_FUNCTION();

	auto r = KYTY_PM4_R(cmd_id);

	if (r == Pm4::R_ZERO) {
		if ((buffer[0] & 0xffff0000u) == 0x68750000u) {
			return CpOpMarker(cp, cmd_id, buffer, dw, num_dw);
		}
		return KYTY_PM4_LEN(cmd_id) - 1;
	}

	// (orden-acb) Kyty's own RELEASE_MEM / WRITE_DATA / DMA_DATA / FLIP: as the PM4 ones.
	if ((r == Pm4::R_RELEASE_MEM || r == Pm4::R_WRITE_DATA || r == Pm4::R_DMA_DATA || r == Pm4::R_FLIP) && cp.OrdenAcbBarrera())
		return 0;
	auto cp_op = g_cp_op_custom_func[r];

	if (cp_op != nullptr) {
		return cp_op(cp, cmd_id, buffer, dw, num_dw);
	}

	EXIT("unknown custom code at 0x%05" PRIx32 ": 0x%02" PRIx32 "\n", num_dw - dw, r);

	return 0;
}

KYTY_CP_OP_PARSER(CpOpNumInstances) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0002f00);

	cp.SetNumInstances(buffer[0]);

	return 1;
}

KYTY_CP_OP_PARSER(CpOpPopMarker) {
	KYTY_PROFILER_FUNCTION();

	auto dw_num = (cmd_id >> 16u) & 0x3fffu;

	static std::atomic<uint32_t> pop_marker_log_count {0};
	if (pop_marker_log_count.fetch_add(1) < 64) {
		LOGF("Pop marker\n");
	}

	return dw_num + 1;
}

KYTY_CP_OP_PARSER(CpOpPushMarker) {
	KYTY_PROFILER_FUNCTION();

	auto dw_num = (cmd_id >> 16u) & 0x3fffu;

	const char* str = reinterpret_cast<const char*>(buffer);

	static std::atomic<uint32_t> push_marker_log_count {0};
	if (push_marker_log_count.fetch_add(1) < 128) {
		LOGF("Push marker: %s\n", str);
	}

	return dw_num + 1;
}

KYTY_CP_OP_PARSER(CpOpReleaseMem) {
	if (cp.OrdenAcbBarrera()) return 0; // (orden-acb: se repite tras confirmar el ACB)
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0061060);

	uint32_t cache_policy       = (buffer[0] >> 25u) & 0x3u;
	uint32_t eop_event_type     = buffer[0] & 0x3fu;
	uint32_t event_index        = (buffer[0] >> 8u) & 0x7u;
	uint32_t gcr_cntl           = (buffer[0] >> 12u) & 0xfffu;
	uint32_t release_dst        = (buffer[1] >> 16u) & 0x3u;
	uint32_t event_write_dest   = 0;
	uint32_t data_sel           = (buffer[1] >> 29u) & 0x7u;
	uint32_t interrupt_selector = (buffer[1] >> 24u) & 0x7u;
	auto*    dst_gpu_addr =
	    reinterpret_cast<void*>(buffer[2] | (static_cast<uint64_t>(buffer[3]) << 32u));
	uint64_t value                = buffer[4] | (static_cast<uint64_t>(buffer[5]) << 32u);
	uint32_t interrupt_context_id = buffer[6] & 0x07ffffffu;

	constexpr uint32_t ReleaseMemDstMemory = 0;
	constexpr uint32_t ReleaseMemDstTcL2   = 1;
	EXIT_NOT_IMPLEMENTED(release_dst != ReleaseMemDstMemory && release_dst != ReleaseMemDstTcL2);
	EXIT_NOT_IMPLEMENTED(data_sel != 0 && data_sel != 1 && data_sel != 2 && data_sel != 3 &&
	                     data_sel != 5);

	LogUnknownReleaseMemGcr(gcr_cntl);

	const bool gl2_writeback = ((gcr_cntl & GcrGl2Writeback) != 0);

	auto trigger_interrupt = [&]() {
		bool queued = false;
		switch (interrupt_selector) {
			case 0x00:
			case 0x03: break;
			case 0x01:
			case 0x02:
			case 0x04:
				cp.TriggerEopEventAtEndOfPipe(interrupt_context_id);
				queued = true;
				break;
			default: EXIT("unknown release_mem interrupt selector\n");
		}
		if (queued) {
			cp.BufferFlush();
		}
	};

	if (data_sel == 0 || interrupt_selector == 4) {
		if (eop_event_type != 0x28 || gcr_cntl != 0) {
			cp.EmitGlobalBarrier();
		}

		trigger_interrupt();

		return 7;
	}

	if (release_dst == ReleaseMemDstMemory && dst_gpu_addr == nullptr) {
		if (eop_event_type != 0x28 || gcr_cntl != 0) {
			cp.EmitGlobalBarrier();
		}

		trigger_interrupt();

		return 7;
	}

	if (ReleaseMemGcrNeedsBarrier(eop_event_type, gcr_cntl)) {
		cp.EmitGlobalBarrier();
	}

	auto cache_action = ReleaseMemCacheActionFromGcr(gcr_cntl);
	cache_policy      = 0;

	if (data_sel == 1) {
		eop_event_type    = 0x2f;
		event_index       = 6;
		auto event_source = 2u;

		cp.WriteAtEndOfPipe32(cache_policy, event_write_dest, eop_event_type, cache_action,
		                      event_index, event_source, dst_gpu_addr, static_cast<uint32_t>(value),
		                      interrupt_selector, interrupt_context_id);
		// (The label is written now; an interrupt is signalled when the GPU is done: only then is the flush urgent.)
		if (interrupt_selector == 0x00 || interrupt_selector == 0x03) cp.BufferFlushDeferrable();
		else cp.BufferFlush();

		return 7;
	}

	if (data_sel == 5) {
		if (gl2_writeback) {
			cache_action = 0;
		}

		eop_event_type    = 0x2f;
		event_index       = 6;
		auto event_source = 1u;

		cp.WriteAtEndOfPipe32(cache_policy, event_write_dest, eop_event_type, cache_action,
		                      event_index, event_source, dst_gpu_addr, static_cast<uint32_t>(value),
		                      interrupt_selector, interrupt_context_id);
		if (interrupt_selector == 0x01) {
			cp.BufferFlush();
		}

		return 7;
	}

	const bool keep_native_event_index =
	    (eop_event_type == 0x04 && cache_action == 0x00) ||
	    (eop_event_type == 0x2f && event_index == 0x06 && cache_action == 0x38);

	if (data_sel == 2) {
		if (!keep_native_event_index) {
			event_index = 0;
		}
	} else {
		EXIT_IF(data_sel != 3);
		NativeRender::TimestampPacket(buffer - 1, reinterpret_cast<uint64_t>(dst_gpu_addr)); // (f5: scope marks)
		if (!keep_native_event_index) {
			event_index = 0;
		}
		data_sel = 4;
	}

	cp.WriteAtEndOfPipe64(cache_policy, event_write_dest, eop_event_type, cache_action, event_index,
	                      data_sel, dst_gpu_addr, value, interrupt_selector, interrupt_context_id);

	return 7;
}

KYTY_CP_OP_PARSER(CpOpSetContextReg) {
	KYTY_PROFILER_FUNCTION();

	auto cmd_offset = NormalizeRegisterOffset(buffer[0]);
	t_ras_src = reinterpret_cast<uint64_t>(buffer), t_ras_kind = 1; // (sombras29: el paquete)

	if (HwCtxTrySetFakeRegister(cmd_offset, buffer[1])) {
		return 2;
	}

	if (cmd_offset >= Pm4::CX_NUM) {
		EXIT("unknown extended context register\n\t%05" PRIx32 ":\n\tcmd_id = %08" PRIx32
		     "\n\tcmd_offset = %08" PRIx32 "\n\tvalue = %08" PRIx32 "\n",
		     num_dw - dw, cmd_id, cmd_offset, buffer[1]);
	}

	auto pfunc = g_hw_ctx_func[cmd_offset & (Pm4::CX_NUM - 1)];

	if (pfunc == nullptr) {
		auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;
		bool handled    = true;
		for (uint32_t i = 0; i < num_values; i++) {
			if (cmd_offset + i >= Pm4::CX_NUM ||
			    g_hw_ctx_indirect_func[(cmd_offset + i) & (Pm4::CX_NUM - 1)] == nullptr) {
				handled = false;
				break;
			}
		}
		if (handled) {
			for (uint32_t i = 0; i < num_values; i++) {
				g_hw_ctx_indirect_func[(cmd_offset + i) & (Pm4::CX_NUM - 1)](cp, cmd_offset + i,
				                                                             buffer[1 + i]);
			}
			return num_values + 1u;
		}
		EXIT("unknown context register\n\t%05" PRIx32 ":\n\tcmd_id = %08" PRIx32
		     "\n\tcmd_offset = %08" PRIx32 "\n",
		     num_dw - dw, cmd_id, cmd_offset);
	}

	auto s = pfunc(cp, cmd_id, cmd_offset, buffer + 1, dw);

	EXIT_IF(s == 0);

	return s + 1;
}

static uint32_t CpOpSetShaderRegCuerpo(CommandProcessor& cp, uint32_t cmd_id, const uint32_t* buffer, [[maybe_unused]] uint32_t dw, [[maybe_unused]] uint32_t num_dw,
                                       hw_sh_parser_func_t pfunc, uint32_t cmd_offset);

KYTY_CP_OP_PARSER(CpOpSetShaderReg) {
	KYTY_PROFILER_FUNCTION();

	auto cmd_offset = buffer[0];
	if (cmd_offset == Pm4::SH_NOP) {
		return 2;
	}

	EXIT_NOT_IMPLEMENTED(cmd_offset >= Pm4::SH_NUM);

	auto pfunc = g_hw_sh_func[cmd_offset];
#ifdef KYTY_LOCAL_VULKAN_RECORDING // [MT-WEAVE]
	static_assert(Pm4::SH_NUM == Weave::EscritorShRegs); // [MT-WEAVE]
	if (Weave::DesNota() && !cp.IsAsyncComputeQueue() && Spec::Current() == nullptr) [[unlikely]] // ([weave-desconfia]) ultimo escritor SH, solo la cola grafica // [MT-WEAVE]
		Weave::NotaSh(&cp, cmd_offset, KYTY_PM4_LEN(cmd_id) - 2u, Weave::Escritor::Directo, reinterpret_cast<uint64_t>(buffer - 1), 0); // [MT-WEAVE]
#endif // [MT-WEAVE]

	// (redundancia, KYTY_REDUNDANCIA=1: solo cuenta) valores ya escritos y tiempo de su manejador
	if (Redundancia::On() && LiveCensus::g_render && Spec::Current() == nullptr) {
		const bool     igual = Redundancia::ShAntes(&cp, cmd_offset, buffer + 1, KYTY_PM4_LEN(cmd_id) - 2u);
		const uint64_t t0    = __rdtsc();
		const uint32_t r     = CpOpSetShaderRegCuerpo(cp, cmd_id, buffer, dw, num_dw, pfunc, cmd_offset);
		Redundancia::ShDespues(igual, __rdtsc() - t0);
		return r;
	}
	return CpOpSetShaderRegCuerpo(cp, cmd_id, buffer, dw, num_dw, pfunc, cmd_offset);
}

static uint32_t CpOpSetShaderRegCuerpo(CommandProcessor& cp, uint32_t cmd_id, const uint32_t* buffer, [[maybe_unused]] uint32_t dw, [[maybe_unused]] uint32_t num_dw,
                                       hw_sh_parser_func_t pfunc, uint32_t cmd_offset) {
	if (pfunc == nullptr) {
		auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;
		bool handled    = num_values != 0;
		for (uint32_t i = 0; i < num_values; i++) {
			if (cmd_offset + i >= Pm4::SH_NUM || g_hw_sh_indirect_func[cmd_offset + i] == nullptr) {
				handled = false;
				break;
			}
		}
		if (handled) {
			for (uint32_t i = 0; i < num_values; i++) {
				g_hw_sh_indirect_func[cmd_offset + i](cp, cmd_offset + i, buffer[1 + i]);
			}
			return num_values + 1u;
		}
		EXIT("unknown shader register\n\t%05" PRIx32 ":\n\tcmd_id = %08" PRIx32
		     "\n\tcmd_offset = %08" PRIx32 "\n",
		     num_dw - dw, cmd_id, cmd_offset);
	}

	auto s = pfunc(cp, cmd_id, cmd_offset, buffer + 1, dw);
	EXIT_IF(s == 0);
	return s + 1;
}

KYTY_CP_OP_PARSER(CpOpSetUconfigReg) {
	KYTY_PROFILER_FUNCTION();

	if (Gen5::AgcIsInternalDataPacket(cmd_id, buffer)) {
		return KYTY_PM4_LEN(cmd_id) - 1u;
	}

	auto raw_cmd_offset = buffer[0];
	auto cmd_offset     = NormalizeRegisterOffset(raw_cmd_offset);

	if (((cmd_id >> 8u) & 0xffu) == Pm4::IT_SET_UCONFIG_REG_INDEX) {
		cmd_offset = raw_cmd_offset & 0x0fffffffu;
	}

	// if (raw_cmd_offset != cmd_offset) {
	// 	LOGF_COLOR(Log::Color::Red,
	// 	           "\t temporary: normalized UC register offset 0x%08" PRIx32 " -> 0x%08" PRIx32
	// 	           "\n",
	// 	           raw_cmd_offset, cmd_offset);
	// }
	if (cmd_offset == Pm4::UC_NOP) {
		return KYTY_PM4_LEN(cmd_id) - 1u;
	}
	if (cmd_offset >= Pm4::UC_NUM) {
		EXIT("unsupported UC register offset 0x%08" PRIx32 " (raw 0x%08" PRIx32
		     "), cmd_id = 0x%08" PRIx32 "\n",
		     cmd_offset, raw_cmd_offset, cmd_id);
	}

	auto pfunc = g_hw_uc_func[cmd_offset & (Pm4::UC_NUM - 1)];

	if (pfunc == nullptr) {
		auto num_values = KYTY_PM4_LEN(cmd_id) - 2u;
		bool handled    = true;
		for (uint32_t i = 0; i < num_values; i++) {
			if (cmd_offset + i >= Pm4::UC_NUM ||
			    g_hw_uc_indirect_func[(cmd_offset + i) & (Pm4::UC_NUM - 1)] == nullptr) {
				handled = false;
				break;
			}
		}
		if (handled) {
			for (uint32_t i = 0; i < num_values; i++) {
				g_hw_uc_indirect_func[(cmd_offset + i) & (Pm4::UC_NUM - 1)](cp, cmd_offset + i,
				                                                            buffer[1 + i]);
			}
			return num_values + 1u;
		}
		EXIT("unknown user config register\n\t%05" PRIx32 ":\n\tcmd_id = %08" PRIx32
		     "\n\tcmd_offset = %08" PRIx32 "\n",
		     num_dw - dw, cmd_id, cmd_offset);
	}

	auto s = pfunc(cp, cmd_id, cmd_offset, buffer + 1, dw);
	EXIT_IF(s == 0);
	return s + 1;
}

KYTY_CP_OP_PARSER(CpOpWaitFlipDone) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xc0051018);

	auto video_out_handle     = buffer[0];
	auto display_buffer_index = buffer[1];

	cp.WaitFlipDone(video_out_handle, display_buffer_index);

	return 6;
}

template <typename T>
static T CpOpWaitRegMemReadValue(const uint32_t* buffer) {
	static_assert(sizeof(T) == sizeof(uint32_t) || sizeof(T) == sizeof(uint64_t));

	if constexpr (sizeof(T) == sizeof(uint32_t)) {
		return buffer[0];
	} else {
		return buffer[0] | (static_cast<uint64_t>(buffer[1]) << 32u);
	}
}

template <typename T>
static uint32_t CpOpWaitRegMemWaitOp(uint32_t control) {
	static_assert(sizeof(T) == sizeof(uint32_t) || sizeof(T) == sizeof(uint64_t));

	if constexpr (sizeof(T) == sizeof(uint32_t)) {
		return ((control >> 8u) & 0x3u) | ((control >> 4u) & 0xcu);
	} else {
		return ((control >> 8u) & 0x1u) | ((control >> 5u) & 0x6u);
	}
}

template <typename T>
static uint32_t CpOpWaitRegMemSized(CommandProcessor& cp, uint32_t cmd_id, const uint32_t* buffer) {
	static_assert(sizeof(T) == sizeof(uint32_t) || sizeof(T) == sizeof(uint64_t));

	constexpr auto value_dw = static_cast<uint32_t>(sizeof(T) / sizeof(uint32_t));
	constexpr auto payload_dw = 4u + value_dw * 2u;
	constexpr auto packet_dw  = payload_dw + 1u;
	constexpr auto opcode =
	    (sizeof(T) == sizeof(uint32_t) ? Pm4::IT_WAIT_REG_MEM : Pm4::IT_WAIT_REG_MEM_64);

	EXIT_NOT_IMPLEMENTED(((cmd_id >> 8u) & 0xffu) != opcode || KYTY_PM4_R(cmd_id) != 0u);
	EXIT_NOT_IMPLEMENTED(KYTY_PM4_LEN(cmd_id) != packet_dw);

	constexpr auto address_align_mask = (sizeof(T) == sizeof(uint32_t) ? 0x3u : 0x7u);
	auto  ctrl = buffer[0];
	auto* addr = reinterpret_cast<const T*>((buffer[1] & ~address_align_mask) |
	                                        (static_cast<uint64_t>(buffer[2] & 0x3ffffu) << 32u));
	auto  ref  = CpOpWaitRegMemReadValue<T>(buffer + 3u);
	auto  mask = CpOpWaitRegMemReadValue<T>(buffer + 3u + value_dw);
	auto  poll = buffer[3u + value_dw * 2u];

	EXIT_NOT_IMPLEMENTED((ctrl & 0x10u) == 0);

	cp.WaitRegMem(ctrl & 0x7u, addr, ref, mask, poll, CpOpWaitRegMemWaitOp<T>(ctrl));

	return payload_dw;
}

KYTY_CP_OP_PARSER(CpOpWaitRegMem32) {
	KYTY_PROFILER_FUNCTION();

	return CpOpWaitRegMemSized<uint32_t>(cp, cmd_id, buffer);
}

KYTY_CP_OP_PARSER(CpOpWaitRegMem64) {
	KYTY_PROFILER_FUNCTION();

	return CpOpWaitRegMemSized<uint64_t>(cp, cmd_id, buffer);
}

KYTY_CP_OP_PARSER(CpOpWaitOnCeCounter) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0008600);
	EXIT_NOT_IMPLEMENTED(buffer[0] != 1);

	cp.WaitCe();

	return 1;
}

KYTY_CP_OP_PARSER(CpOpWaitOnDeCounterDiff) {
	KYTY_PROFILER_FUNCTION();

	EXIT_NOT_IMPLEMENTED(cmd_id != 0xC0008800);

	cp.WaitDeDiff(buffer[0]);

	return 1;
}

KYTY_CP_OP_PARSER(CpOpWriteConstRam) {
	KYTY_PROFILER_FUNCTION();

	auto dw_num = (cmd_id >> 16u) & 0x3fffu;
	auto offset = buffer[0];

	EXIT_NOT_IMPLEMENTED(dw_num >= 0x3000);
	EXIT_NOT_IMPLEMENTED(offset > 0xbffc);
	EXIT_NOT_IMPLEMENTED((offset & 0x3u) != 0);

	cp.WriteConstRam(offset, buffer + 1, dw_num);

	return 1 + dw_num;
}

KYTY_CP_OP_PARSER(CpOpWriteData) {
	if (cp.OrdenAcbBarrera()) return 0; // (orden-acb: se repite tras confirmar el ACB)
	KYTY_PROFILER_FUNCTION();

	auto op = (cmd_id >> 8u) & 0xffu;

	EXIT_NOT_IMPLEMENTED(op != Pm4::IT_WRITE_DATA);

	auto dw_num = (cmd_id >> 16u) & 0x3fffu;

	auto  write_control = buffer[0];
	auto* dst = reinterpret_cast<uint32_t*>(buffer[1] | (static_cast<uint64_t>(buffer[2]) << 32u));

	cp.WriteData(dst, buffer + 3, dw_num - 2, write_control);

	return 1 + dw_num;
}

void GraphicsInitJmpTablesCxIndirect() {
	for (auto& func: g_hw_ctx_indirect_func) {
		func = nullptr;
	}

	for (auto cmd_offset = Pm4::SPI_PS_INPUT_CNTL_0; cmd_offset <= Pm4::SPI_PS_INPUT_CNTL_31;
	     cmd_offset++) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t slot = cmd_offset - Pm4::SPI_PS_INPUT_CNTL_0;
			cp.GetCtx().SetPsInputSettings(slot, value);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_BASE; cmd_offset <= Pm4::CB_COLOR7_BASE;
	     cmd_offset += 15) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t slot = (cmd_offset - Pm4::CB_COLOR0_BASE) / 15;
			auto     base = cp.GetCtx().GetRenderTarget(slot).base;
			base.addr &= 0xFFFFFF00000000FFull;
			base.addr |= static_cast<uint64_t>(value) << 8u;
			cp.GetCtx().SetColorBase(slot, base);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_BASE_EXT; cmd_offset <= Pm4::CB_COLOR7_BASE_EXT;
	     cmd_offset++) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t slot = (cmd_offset - Pm4::CB_COLOR0_BASE_EXT);
			auto     base = cp.GetCtx().GetRenderTarget(slot).base;
			base.addr &= 0xFFFF00FFFFFFFFFFull;
			base.addr |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
			cp.GetCtx().SetColorBase(slot, base);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_VIEW; cmd_offset <= Pm4::CB_COLOR7_VIEW;
	     cmd_offset += 15) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t      slot = (cmd_offset - Pm4::CB_COLOR0_VIEW) / 15;
			HW::ColorView view;
			view.base_array_slice_index = KYTY_PM4_GET(value, CB_COLOR0_VIEW, SLICE_START);
			view.last_array_slice_index = KYTY_PM4_GET(value, CB_COLOR0_VIEW, SLICE_MAX);
			view.current_mip_level      = KYTY_PM4_GET(value, CB_COLOR0_VIEW, MIP_LEVEL);
			cp.GetCtx().SetColorView(slot, view);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_INFO; cmd_offset <= Pm4::CB_COLOR7_INFO;
	     cmd_offset += 15) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t      slot = (cmd_offset - Pm4::CB_COLOR0_INFO) / 15;
			HW::ColorInfo info;
			info.format =
			    static_cast<Prospero::ChannelLayout>(KYTY_PM4_GET(value, CB_COLOR0_INFO, FORMAT));
			info.channel_type = static_cast<Prospero::ChannelType>(
			    KYTY_PM4_GET(value, CB_COLOR0_INFO, NUMBER_TYPE));
			info.channel_order =
			    static_cast<Prospero::ChannelOrder>(KYTY_PM4_GET(value, CB_COLOR0_INFO, COMP_SWAP));
			info.cmask_fast_clear_enable  = KYTY_PM4_GET(value, CB_COLOR0_INFO, FAST_CLEAR) != 0;
			info.fmask_compression_enable = KYTY_PM4_GET(value, CB_COLOR0_INFO, COMPRESSION) != 0;
			info.blend_clamp              = KYTY_PM4_GET(value, CB_COLOR0_INFO, BLEND_CLAMP) != 0;
			info.blend_bypass             = KYTY_PM4_GET(value, CB_COLOR0_INFO, BLEND_BYPASS) != 0;
			info.round_mode               = KYTY_PM4_GET(value, CB_COLOR0_INFO, ROUND_MODE) != 0;
			info.fmask_data_compression_disable =
			    KYTY_PM4_GET(value, CB_COLOR0_INFO, FMASK_COMPRESSION_DISABLE) != 0;
			info.fmask_one_frag_mode =
			    KYTY_PM4_GET(value, CB_COLOR0_INFO, FMASK_COMPRESS_1FRAG_ONLY) != 0;
			info.dcc_compression_enable = KYTY_PM4_GET(value, CB_COLOR0_INFO, DCC_ENABLE) != 0;
			cp.GetCtx().SetColorInfo(slot, info);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_ATTRIB; cmd_offset <= Pm4::CB_COLOR7_ATTRIB;
	     cmd_offset += 15) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t        slot = (cmd_offset - Pm4::CB_COLOR0_ATTRIB) / 15;
			HW::ColorAttrib attrib;
			attrib.force_dest_alpha_to_one =
			    KYTY_PM4_GET(value, CB_COLOR0_ATTRIB, FORCE_DST_ALPHA_1) != 0;
			attrib.num_samples   = KYTY_PM4_GET(value, CB_COLOR0_ATTRIB, NUM_SAMPLES);
			attrib.num_fragments = KYTY_PM4_GET(value, CB_COLOR0_ATTRIB, NUM_FRAGMENTS);
			cp.GetCtx().SetColorAttrib(slot, attrib);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_DCC_CONTROL; cmd_offset <= Pm4::CB_COLOR7_DCC_CONTROL;
	     cmd_offset += 15) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t            slot = (cmd_offset - Pm4::CB_COLOR0_DCC_CONTROL) / 15;
			HW::ColorDccControl dcc;
			dcc.overwrite_combiner_disable =
			    KYTY_PM4_GET(value, CB_COLOR0_DCC_CONTROL, OVERWRITE_COMBINER_DISABLE) != 0;
			dcc.dcc_clear_key_enable =
			    KYTY_PM4_GET(value, CB_COLOR0_DCC_CONTROL, KEY_CLEAR_ENABLE) != 0;
			dcc.max_uncompressed_block_size =
			    KYTY_PM4_GET(value, CB_COLOR0_DCC_CONTROL, MAX_UNCOMPRESSED_BLOCK_SIZE);
			dcc.max_compressed_block_size =
			    KYTY_PM4_GET(value, CB_COLOR0_DCC_CONTROL, MAX_COMPRESSED_BLOCK_SIZE);
			dcc.color_transform = KYTY_PM4_GET(value, CB_COLOR0_DCC_CONTROL, COLOR_TRANSFORM);
			dcc.data_write_on_dcc_clear_to_reg =
			    KYTY_PM4_GET(value, CB_COLOR0_DCC_CONTROL, ENABLE_CONSTANT_ENCODE_REG_WRITE) != 0;
			const bool independent_64b =
			    KYTY_PM4_GET(value, CB_COLOR0_DCC_CONTROL, INDEPENDENT_64B_BLOCKS) != 0;
			const bool independent_128b =
			    KYTY_PM4_GET(value, CB_COLOR0_DCC_CONTROL, INDEPENDENT_128B_BLOCKS) != 0;
			EXIT_NOT_IMPLEMENTED(independent_64b && independent_128b);
			dcc.independent_block_size =
			    independent_64b
			        ? HW::ColorDccControl::IndependentBlockSize::Bytes64
			        : independent_128b ? HW::ColorDccControl::IndependentBlockSize::Bytes128
			                           : HW::ColorDccControl::IndependentBlockSize::Disabled;
			cp.GetCtx().SetColorDccControl(slot, dcc);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_CMASK; cmd_offset <= Pm4::CB_COLOR7_CMASK;
	     cmd_offset += 15) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t slot = (cmd_offset - Pm4::CB_COLOR0_CMASK) / 15;
			auto     base = cp.GetCtx().GetRenderTarget(slot).cmask;
			base.addr &= 0xFFFFFF00000000FFull;
			base.addr |= static_cast<uint64_t>(value) << 8u;
			cp.GetCtx().SetColorCmask(slot, base);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_CMASK_BASE_EXT;
	     cmd_offset <= Pm4::CB_COLOR7_CMASK_BASE_EXT; cmd_offset++) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t slot = (cmd_offset - Pm4::CB_COLOR0_CMASK_BASE_EXT);
			auto     base = cp.GetCtx().GetRenderTarget(slot).cmask;
			base.addr &= 0xFFFF00FFFFFFFFFFull;
			base.addr |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
			cp.GetCtx().SetColorCmask(slot, base);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_FMASK; cmd_offset <= Pm4::CB_COLOR7_FMASK;
	     cmd_offset += 15) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t slot = (cmd_offset - Pm4::CB_COLOR0_FMASK) / 15;
			auto     base = cp.GetCtx().GetRenderTarget(slot).fmask;
			base.addr &= 0xFFFFFF00000000FFull;
			base.addr |= static_cast<uint64_t>(value) << 8u;
			cp.GetCtx().SetColorFmask(slot, base);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_FMASK_BASE_EXT;
	     cmd_offset <= Pm4::CB_COLOR7_FMASK_BASE_EXT; cmd_offset++) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t slot = (cmd_offset - Pm4::CB_COLOR0_FMASK_BASE_EXT);
			auto     base = cp.GetCtx().GetRenderTarget(slot).fmask;
			base.addr &= 0xFFFF00FFFFFFFFFFull;
			base.addr |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
			cp.GetCtx().SetColorFmask(slot, base);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_CLEAR_WORD0; cmd_offset <= Pm4::CB_COLOR7_CLEAR_WORD0;
	     cmd_offset += 15) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			HW::ColorClearWord0 clear_word0;
			clear_word0.word0 = value;
			uint32_t slot     = (cmd_offset - Pm4::CB_COLOR0_CLEAR_WORD0) / 15;
			cp.GetCtx().SetColorClearWord0(slot, clear_word0);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_CLEAR_WORD1; cmd_offset <= Pm4::CB_COLOR7_CLEAR_WORD1;
	     cmd_offset += 15) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			HW::ColorClearWord1 clear_word1;
			clear_word1.word1 = value;
			uint32_t slot     = (cmd_offset - Pm4::CB_COLOR0_CLEAR_WORD1) / 15;
			cp.GetCtx().SetColorClearWord1(slot, clear_word1);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_DCC_BASE; cmd_offset <= Pm4::CB_COLOR7_DCC_BASE;
	     cmd_offset += 15) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t slot = (cmd_offset - Pm4::CB_COLOR0_DCC_BASE) / 15;
			auto     base = cp.GetCtx().GetRenderTarget(slot).dcc_addr;
			base.addr &= 0xFFFFFF00000000FFull;
			base.addr |= static_cast<uint64_t>(value) << 8u;
			cp.GetCtx().SetColorDccAddr(slot, base);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_DCC_BASE_EXT; cmd_offset <= Pm4::CB_COLOR7_DCC_BASE_EXT;
	     cmd_offset++) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t slot = (cmd_offset - Pm4::CB_COLOR0_DCC_BASE_EXT);
			auto     base = cp.GetCtx().GetRenderTarget(slot).dcc_addr;
			base.addr &= 0xFFFF00FFFFFFFFFFull;
			base.addr |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
			cp.GetCtx().SetColorDccAddr(slot, base);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_ATTRIB2; cmd_offset <= Pm4::CB_COLOR7_ATTRIB2;
	     cmd_offset++) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t         slot = (cmd_offset - Pm4::CB_COLOR0_ATTRIB2);
			HW::ColorAttrib2 attrib2;
			attrib2.height         = KYTY_PM4_GET(value, CB_COLOR0_ATTRIB2, MIP0_HEIGHT);
			attrib2.width          = KYTY_PM4_GET(value, CB_COLOR0_ATTRIB2, MIP0_WIDTH);
			attrib2.num_mip_levels = KYTY_PM4_GET(value, CB_COLOR0_ATTRIB2, MAX_MIP);
			cp.GetCtx().SetColorAttrib2(slot, attrib2);
		};
	}

	for (auto cmd_offset = Pm4::CB_COLOR0_ATTRIB3; cmd_offset <= Pm4::CB_COLOR7_ATTRIB3;
	     cmd_offset++) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t         slot = (cmd_offset - Pm4::CB_COLOR0_ATTRIB3);
			HW::ColorAttrib3 attrib3;
			attrib3.depth     = KYTY_PM4_GET(value, CB_COLOR0_ATTRIB3, MIP0_DEPTH);
			attrib3.tile_mode = static_cast<Prospero::TileMode>(
			    KYTY_PM4_GET(value, CB_COLOR0_ATTRIB3, COLOR_SW_MODE));
			attrib3.dimension = KYTY_PM4_GET(value, CB_COLOR0_ATTRIB3, RESOURCE_TYPE);
			const bool cmask_pipe_aligned =
			    KYTY_PM4_GET(value, CB_COLOR0_ATTRIB3, CMASK_PIPE_ALIGNED) != 0;
			const bool dcc_pipe_aligned =
			    KYTY_PM4_GET(value, CB_COLOR0_ATTRIB3, DCC_PIPE_ALIGNED) != 0;
			EXIT_NOT_IMPLEMENTED(cmask_pipe_aligned != dcc_pipe_aligned);
			attrib3.metadata_pipe_aligned = cmask_pipe_aligned;
			attrib3.write_vrs_rate_hint_to_cmask =
			    KYTY_PM4_GET(value, CB_COLOR0_ATTRIB3, WRITE_VRS_RATE_HINT_TO_CMASK) != 0;
			cp.GetCtx().SetColorAttrib3(slot, attrib3);
		};
	}

	for (auto cmd_offset = Pm4::PA_CL_VPORT_XSCALE; cmd_offset <= Pm4::PA_CL_VPORT_XSCALE_15;
	     cmd_offset += 6) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			cp.GetCtx().SetViewportXScale((cmd_offset - Pm4::PA_CL_VPORT_XSCALE) / 6,
			                              *reinterpret_cast<const float*>(&value));
		};
	}

	for (auto cmd_offset = Pm4::PA_CL_VPORT_XOFFSET; cmd_offset <= Pm4::PA_CL_VPORT_XOFFSET_15;
	     cmd_offset += 6) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			cp.GetCtx().SetViewportXOffset((cmd_offset - Pm4::PA_CL_VPORT_XOFFSET) / 6,
			                               *reinterpret_cast<const float*>(&value));
		};
	}

	for (auto cmd_offset = Pm4::PA_CL_VPORT_YSCALE; cmd_offset <= Pm4::PA_CL_VPORT_YSCALE_15;
	     cmd_offset += 6) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			cp.GetCtx().SetViewportYScale((cmd_offset - Pm4::PA_CL_VPORT_YSCALE) / 6,
			                              *reinterpret_cast<const float*>(&value));
		};
	}

	for (auto cmd_offset = Pm4::PA_CL_VPORT_YOFFSET; cmd_offset <= Pm4::PA_CL_VPORT_YOFFSET_15;
	     cmd_offset += 6) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			cp.GetCtx().SetViewportYOffset((cmd_offset - Pm4::PA_CL_VPORT_YOFFSET) / 6,
			                               *reinterpret_cast<const float*>(&value));
		};
	}

	for (auto cmd_offset = Pm4::PA_CL_VPORT_ZSCALE; cmd_offset <= Pm4::PA_CL_VPORT_ZSCALE_15;
	     cmd_offset += 6) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			cp.GetCtx().SetViewportZScale((cmd_offset - Pm4::PA_CL_VPORT_ZSCALE) / 6,
			                              *reinterpret_cast<const float*>(&value));
		};
	}

	for (auto cmd_offset = Pm4::PA_CL_VPORT_ZOFFSET; cmd_offset <= Pm4::PA_CL_VPORT_ZOFFSET_15;
	     cmd_offset += 6) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			cp.GetCtx().SetViewportZOffset((cmd_offset - Pm4::PA_CL_VPORT_ZOFFSET) / 6,
			                               *reinterpret_cast<const float*>(&value));
		};
	}

	for (auto cmd_offset = Pm4::PA_CL_UCP_0_X; cmd_offset <= Pm4::PA_CL_UCP_5_W; cmd_offset++) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			HwCtxIgnoreDisabledUserClipPlane(cp, value);
		};
	}

	for (auto cmd_offset = Pm4::PA_SC_VPORT_SCISSOR_0_TL;
	     cmd_offset <= Pm4::PA_SC_VPORT_SCISSOR_15_TL; cmd_offset += 2) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			int left = static_cast<int16_t>(
			    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_VPORT_SCISSOR_0_TL, TL_X)));
			int top = static_cast<int16_t>(
			    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_VPORT_SCISSOR_0_TL, TL_Y)));
			bool window_offset_disable =
			    KYTY_PM4_GET(value, PA_SC_VPORT_SCISSOR_0_TL, WINDOW_OFFSET_DISABLE) != 0;
			cp.GetCtx().SetViewportScissorTL((cmd_offset - Pm4::PA_SC_VPORT_SCISSOR_0_TL) / 2, left,
			                                 top, !window_offset_disable);
		};
	}

	for (auto cmd_offset = Pm4::PA_SC_VPORT_SCISSOR_0_BR;
	     cmd_offset <= Pm4::PA_SC_VPORT_SCISSOR_15_BR; cmd_offset += 2) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			int right = static_cast<int16_t>(
			    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_VPORT_SCISSOR_0_BR, BR_X)));
			int bottom = static_cast<int16_t>(
			    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_VPORT_SCISSOR_0_BR, BR_Y)));
			cp.GetCtx().SetViewportScissorBR((cmd_offset - Pm4::PA_SC_VPORT_SCISSOR_0_BR) / 2,
			                                 right, bottom);
		};
	}

	for (auto cmd_offset = Pm4::PA_SC_VPORT_ZMIN_0; cmd_offset <= Pm4::PA_SC_VPORT_ZMIN_15;
	     cmd_offset += 2) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			cp.GetCtx().SetViewportZMin((cmd_offset - Pm4::PA_SC_VPORT_ZMIN_0) / 2,
			                            *reinterpret_cast<const float*>(&value));
		};
	}

	for (auto cmd_offset = Pm4::PA_SC_VPORT_ZMAX_0; cmd_offset <= Pm4::PA_SC_VPORT_ZMAX_15;
	     cmd_offset += 2) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			cp.GetCtx().SetViewportZMax((cmd_offset - Pm4::PA_SC_VPORT_ZMAX_0) / 2,
			                            *reinterpret_cast<const float*>(&value));
		};
	}

	g_hw_ctx_indirect_func[Pm4::PA_CL_GB_VERT_CLIP_ADJ] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto vp = cp.GetCtx().GetScreenViewport();
		cp.GetCtx().SetGuardBands(vp.guard_band_horz_clip, *reinterpret_cast<const float*>(&value),
		                          vp.guard_band_horz_discard, vp.guard_band_vert_discard);
	};

	g_hw_ctx_indirect_func[Pm4::PA_CL_GB_VERT_DISC_ADJ] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto vp = cp.GetCtx().GetScreenViewport();
		cp.GetCtx().SetGuardBands(vp.guard_band_horz_clip, vp.guard_band_vert_clip,
		                          vp.guard_band_horz_discard,
		                          *reinterpret_cast<const float*>(&value));
	};

	g_hw_ctx_indirect_func[Pm4::PA_CL_GB_HORZ_CLIP_ADJ] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto vp = cp.GetCtx().GetScreenViewport();
		cp.GetCtx().SetGuardBands(*reinterpret_cast<const float*>(&value), vp.guard_band_vert_clip,
		                          vp.guard_band_horz_discard, vp.guard_band_vert_discard);
	};

	g_hw_ctx_indirect_func[Pm4::PA_CL_GB_HORZ_DISC_ADJ] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto vp = cp.GetCtx().GetScreenViewport();
		cp.GetCtx().SetGuardBands(vp.guard_band_horz_clip, vp.guard_band_vert_clip,
		                          *reinterpret_cast<const float*>(&value),
		                          vp.guard_band_vert_discard);
	};

	for (auto cmd_offset = Pm4::CB_BLEND_RED; cmd_offset <= Pm4::CB_BLEND_ALPHA; cmd_offset++) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			auto color = cp.GetCtx().GetBlendColor();
			auto f     = *reinterpret_cast<const float*>(&value);
			switch (cmd_offset) {
				case Pm4::CB_BLEND_RED: color.red = f; break;
				case Pm4::CB_BLEND_GREEN: color.green = f; break;
				case Pm4::CB_BLEND_BLUE: color.blue = f; break;
				case Pm4::CB_BLEND_ALPHA: color.alpha = f; break;
				default: break;
			}
			cp.GetCtx().SetBlendColor(color);
		};
	}
	g_hw_ctx_indirect_func[Pm4::CB_DCC_CONTROL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreCbDccControl(value);
	};
	g_hw_ctx_indirect_func[Pm4::DB_COUNT_CONTROL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetDepthMetadataRegister(cp, cmd_offset, value);
	};
	for (auto cmd_offset = Pm4::DB_SRESULTS_COMPARE_STATE0;
	     cmd_offset <= Pm4::DB_SRESULTS_COMPARE_STATE1; cmd_offset++) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			HwCtxSetDepthMetadataRegister(cp, cmd_offset, value);
		};
	}
	g_hw_ctx_indirect_func[Pm4::DB_RENDER_OVERRIDE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetDepthMetadataRegister(cp, cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::DB_RENDER_OVERRIDE2] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetDepthMetadataRegister(cp, cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::DB_DFSM_CONTROL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetDepthMetadataRegister(cp, cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::DB_RMI_L2_CACHE_CONTROL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetDepthMetadataRegister(cp, cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::CB_RMI_GL2_CACHE_CONTROL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetDepthMetadataRegister(cp, cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::TA_BC_BASE_ADDR] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreBorderColorTableAddr(cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::TA_BC_BASE_ADDR_HI] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreBorderColorTableAddr(cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SU_POINT_SIZE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnorePointState(cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SU_POINT_MINMAX] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnorePointState(cmd_offset, value);
	};

	g_hw_ctx_indirect_func[Pm4::SPI_VS_OUT_CONFIG] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetVsOutConfig(value);
	};

	g_hw_ctx_indirect_func[Pm4::SPI_SHADER_POS_FORMAT] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetShaderPosFormat(value);
	};
	g_hw_ctx_indirect_func[Pm4::SPI_SHADER_IDX_FORMAT] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetShaderIdxFormat(value);
	};
	g_hw_ctx_indirect_func[Pm4::SPI_TMPRING_SIZE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreSpiTmpringSize(value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_CL_VS_OUT_CNTL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetClVsOutCntl(value);
	};
	g_hw_ctx_indirect_func[Pm4::GE_NGG_SUBGRP_CNTL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetNggSubgrpCntl(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_GS_INSTANCE_CNT] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetGsInstanceCnt(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_GS_ONCHIP_CNTL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetGsOnchipCntl(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_HOS_MAX_TESS_LEVEL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetHosMaxTessLevel(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_HOS_MIN_TESS_LEVEL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetHosMinTessLevel(value);
	};

	g_hw_ctx_indirect_func[Pm4::GE_MAX_OUTPUT_PER_SUBGROUP] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetMaxOutputPerSubgroup(value);
	};

	g_hw_ctx_indirect_func[Pm4::VGT_ESGS_RING_ITEMSIZE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetEsgsRingItemsize(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_GS_MAX_VERT_OUT] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetGsMaxVertOut(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_PRIMITIVEID_EN] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetPrimitiveIdEn(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_REUSE_OFF] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetReuseOff(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_MULTI_PRIM_IB_RESET_INDX] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetPrimitiveResetIndex(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_TESS_DISTRIBUTION] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetTessDistribution(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_SHADER_STAGES_EN] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetShaderStages(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_LS_HS_CONFIG] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetLsHsConfig(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_GS_OUT_PRIM_TYPE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetGsOutPrimType(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_TF_PARAM] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetTfParam(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_DRAW_PAYLOAD_CNTL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreDrawPayloadControl(value);
	};
	g_hw_ctx_indirect_func[Pm4::VGT_PRIMITIVEID_RESET] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnorePrimitiveIdReset(value);
	};
	g_hw_ctx_indirect_func[Pm4::SPI_SHADER_Z_FORMAT] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetShaderZFormat(value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_CL_OBJPRIM_ID_CNTL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreObjprimIdControl(value);
	};

	for (auto cmd_offset = Pm4::PA_SC_CLIPRECT_RULE; cmd_offset < Pm4::PA_SC_CLIPRECT_0_TL + 8u;
	     cmd_offset++) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			HwCtxSetClipRectRegister(cp, cmd_offset, value);
		};
	}

	g_hw_ctx_indirect_func[Pm4::SPI_SHADER_COL_FORMAT] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		for (uint32_t i = 0; i < 8; i++) {
			cp.GetCtx().SetTargetOutputMode(i, (value >> (i * 4)) & 0xFu);
		}
	};

	g_hw_ctx_indirect_func[Pm4::SPI_PS_INPUT_ENA] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetPsInputEna(value);
	};
	g_hw_ctx_indirect_func[Pm4::SPI_PS_INPUT_ADDR] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetPsInputAddr(value);
	};
	g_hw_ctx_indirect_func[Pm4::SPI_PS_IN_CONTROL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetPsInControl(value);
	};
	g_hw_ctx_indirect_func[Pm4::SPI_BARYC_CNTL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetBarycCntl(value);
	};

	g_hw_ctx_indirect_func[Pm4::DB_SHADER_CONTROL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HW::DepthShaderControl db_shader_control {};
		db_shader_control.other_bits = value & 0xFFFF908Eu;
		db_shader_control.conservative_z_export_value =
		    KYTY_PM4_GET(value, DB_SHADER_CONTROL, CONSERVATIVE_Z_EXPORT);
		db_shader_control.shader_z_behavior = KYTY_PM4_GET(value, DB_SHADER_CONTROL, Z_ORDER);
		db_shader_control.shader_kill_enable =
		    KYTY_PM4_GET(value, DB_SHADER_CONTROL, KILL_ENABLE) != 0;
		db_shader_control.shader_z_export_enable =
		    KYTY_PM4_GET(value, DB_SHADER_CONTROL, Z_EXPORT_ENABLE) != 0;
		db_shader_control.shader_mask_export_enable =
		    KYTY_PM4_GET(value, DB_SHADER_CONTROL, MASK_EXPORT_ENABLE) != 0;
		db_shader_control.shader_dual_export_enable =
		    KYTY_PM4_GET(value, DB_SHADER_CONTROL, DUAL_EXPORT_ENABLE) != 0;
		db_shader_control.shader_execute_on_noop =
		    KYTY_PM4_GET(value, DB_SHADER_CONTROL, EXEC_ON_NOOP) != 0;
		db_shader_control.alpha_to_mask_disable =
		    KYTY_PM4_GET(value, DB_SHADER_CONTROL, ALPHA_TO_MASK_DISABLE) != 0;
		cp.GetCtx().SetDepthShaderControl(db_shader_control);
	};

	g_hw_ctx_indirect_func[Pm4::CB_SHADER_MASK] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetShaderMask(value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SC_SHADER_CONTROL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetScShaderControl(value);
	};
	g_hw_ctx_indirect_func[Pm4::CB_TARGET_MASK] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetRenderTargetMask(value);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SC_SCREEN_SCISSOR_TL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		const auto& vp   = cp.GetCtx().GetScreenViewport();
		int         left = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_SCREEN_SCISSOR_TL, TL_X)));
		int top = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_SCREEN_SCISSOR_TL, TL_Y)));
		cp.GetCtx().SetScreenScissor(left, top, vp.screen_scissor_right, vp.screen_scissor_bottom);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SC_SCREEN_SCISSOR_BR] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		const auto& vp    = cp.GetCtx().GetScreenViewport();
		int         right = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_SCREEN_SCISSOR_BR, BR_X)));
		int bottom = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_SCREEN_SCISSOR_BR, BR_Y)));
		cp.GetCtx().SetScreenScissor(vp.screen_scissor_left, vp.screen_scissor_top, right, bottom);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SC_GENERIC_SCISSOR_TL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		const auto& vp   = cp.GetCtx().GetScreenViewport();
		int         left = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_GENERIC_SCISSOR_TL, TL_X)));
		int top = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_GENERIC_SCISSOR_TL, TL_Y)));
		bool window_offset_disable =
		    KYTY_PM4_GET(value, PA_SC_GENERIC_SCISSOR_TL, WINDOW_OFFSET_DISABLE) != 0;
		cp.GetCtx().SetGenericScissor(left, top, vp.generic_scissor_right,
		                              vp.generic_scissor_bottom, !window_offset_disable);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SC_GENERIC_SCISSOR_BR] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		const auto& vp    = cp.GetCtx().GetScreenViewport();
		int         right = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_GENERIC_SCISSOR_BR, BR_X)));
		int bottom = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_GENERIC_SCISSOR_BR, BR_Y)));
		cp.GetCtx().SetGenericScissor(vp.generic_scissor_left, vp.generic_scissor_top, right,
		                              bottom, vp.generic_scissor_window_offset_enable);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SU_HARDWARE_SCREEN_OFFSET] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		uint32_t x = KYTY_PM4_GET(value, PA_SU_HARDWARE_SCREEN_OFFSET, HW_SCREEN_OFFSET_X);
		uint32_t y = KYTY_PM4_GET(value, PA_SU_HARDWARE_SCREEN_OFFSET, HW_SCREEN_OFFSET_Y);
		cp.GetCtx().SetHardwareScreenOffset(x, y);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SC_WINDOW_OFFSET] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		int offset_x = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_WINDOW_OFFSET, WINDOW_X)));
		int offset_y = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_WINDOW_OFFSET, WINDOW_Y)));

		cp.GetCtx().SetWindowOffset(offset_x, offset_y);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SC_WINDOW_SCISSOR_TL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		const auto& vp   = cp.GetCtx().GetScreenViewport();
		int         left = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_WINDOW_SCISSOR_TL, TL_X)));
		int top = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_WINDOW_SCISSOR_TL, TL_Y)));
		bool window_offset_disable =
		    KYTY_PM4_GET(value, PA_SC_WINDOW_SCISSOR_TL, WINDOW_OFFSET_DISABLE) != 0;
		cp.GetCtx().SetWindowScissor(left, top, vp.window_scissor_right, vp.window_scissor_bottom,
		                             !window_offset_disable);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SC_WINDOW_SCISSOR_BR] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		const auto& vp    = cp.GetCtx().GetScreenViewport();
		int         right = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_WINDOW_SCISSOR_BR, BR_X)));
		int bottom = static_cast<int16_t>(
		    static_cast<uint16_t>(KYTY_PM4_GET(value, PA_SC_WINDOW_SCISSOR_BR, BR_Y)));
		cp.GetCtx().SetWindowScissor(vp.window_scissor_left, vp.window_scissor_top, right, bottom,
		                             vp.window_scissor_window_offset_enable);
	};

	for (uint32_t slot = 0; slot < 8; slot++) {
		g_hw_ctx_indirect_func[Pm4::CB_BLEND0_CONTROL + slot] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			uint32_t param = cmd_offset - Pm4::CB_BLEND0_CONTROL;
			cp.GetCtx().SetBlendControl(param, DecodeBlendControl(value));
		};
	}

	g_hw_ctx_indirect_func[Pm4::PA_SU_SC_MODE_CNTL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetModeControl(DecodeModeControl(value));
		RasQuien(6, value);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SU_POLY_OFFSET_DB_FMT_CNTL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetPolyOffsetRegister(cp, cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SU_POLY_OFFSET_CLAMP] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetPolyOffsetRegister(cp, cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SU_POLY_OFFSET_FRONT_SCALE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetPolyOffsetRegister(cp, cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SU_POLY_OFFSET_FRONT_OFFSET] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetPolyOffsetRegister(cp, cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SU_POLY_OFFSET_BACK_SCALE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetPolyOffsetRegister(cp, cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SU_POLY_OFFSET_BACK_OFFSET] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetPolyOffsetRegister(cp, cmd_offset, value);
	};

	g_hw_ctx_indirect_func[Pm4::DB_Z_INFO] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetDepthZInfo(HW::DepthZInfo::Decode(value));
	};

	g_hw_ctx_indirect_func[Pm4::DB_DEPTH_BOUNDS_MIN] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetDepthBoundsRegister(cp, cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::DB_DEPTH_BOUNDS_MAX] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetDepthBoundsRegister(cp, cmd_offset, value);
	};

	g_hw_ctx_indirect_func[Pm4::DB_STENCIL_INFO] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetDepthStencilInfo(HW::DepthStencilInfo::Decode(value));
	};

	g_hw_ctx_indirect_func[Pm4::DB_Z_READ_BASE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto base = cp.GetCtx().GetDepthRenderTarget().z_read_base_addr;
		base &= 0xFFFFFF00000000FFull;
		base |= static_cast<uint64_t>(value) << 8u;
		cp.GetCtx().SetDepthZReadBase(base);
	};

	g_hw_ctx_indirect_func[Pm4::DB_Z_READ_BASE_HI] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto base = cp.GetCtx().GetDepthRenderTarget().z_read_base_addr;
		base &= 0xFFFF00FFFFFFFFFFull;
		base |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
		cp.GetCtx().SetDepthZReadBase(base);
	};

	g_hw_ctx_indirect_func[Pm4::DB_STENCIL_READ_BASE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto base = cp.GetCtx().GetDepthRenderTarget().stencil_read_base_addr;
		base &= 0xFFFFFF00000000FFull;
		base |= static_cast<uint64_t>(value) << 8u;
		cp.GetCtx().SetDepthStencilReadBase(base);
	};

	g_hw_ctx_indirect_func[Pm4::DB_STENCIL_READ_BASE_HI] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto base = cp.GetCtx().GetDepthRenderTarget().stencil_read_base_addr;
		base &= 0xFFFF00FFFFFFFFFFull;
		base |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
		cp.GetCtx().SetDepthStencilReadBase(base);
	};

	g_hw_ctx_indirect_func[Pm4::DB_Z_WRITE_BASE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto base = cp.GetCtx().GetDepthRenderTarget().z_write_base_addr;
		base &= 0xFFFFFF00000000FFull;
		base |= static_cast<uint64_t>(value) << 8u;
		cp.GetCtx().SetDepthZWriteBase(base);
	};

	g_hw_ctx_indirect_func[Pm4::DB_Z_WRITE_BASE_HI] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto base = cp.GetCtx().GetDepthRenderTarget().z_write_base_addr;
		base &= 0xFFFF00FFFFFFFFFFull;
		base |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
		cp.GetCtx().SetDepthZWriteBase(base);
	};

	g_hw_ctx_indirect_func[Pm4::DB_STENCIL_WRITE_BASE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto base = cp.GetCtx().GetDepthRenderTarget().stencil_write_base_addr;
		base &= 0xFFFFFF00000000FFull;
		base |= static_cast<uint64_t>(value) << 8u;
		cp.GetCtx().SetDepthStencilWriteBase(base);
	};

	g_hw_ctx_indirect_func[Pm4::DB_STENCIL_WRITE_BASE_HI] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto base = cp.GetCtx().GetDepthRenderTarget().stencil_write_base_addr;
		base &= 0xFFFF00FFFFFFFFFFull;
		base |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
		cp.GetCtx().SetDepthStencilWriteBase(base);
	};

	g_hw_ctx_indirect_func[Pm4::DB_HTILE_DATA_BASE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto base = cp.GetCtx().GetDepthRenderTarget().htile_data_base_addr;
		base &= 0xFFFFFF00000000FFull;
		base |= static_cast<uint64_t>(value) << 8u;
		cp.GetCtx().SetDepthHTileDataBase(base);
	};

	g_hw_ctx_indirect_func[Pm4::DB_HTILE_DATA_BASE_HI] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto base = cp.GetCtx().GetDepthRenderTarget().htile_data_base_addr;
		base &= 0xFFFF00FFFFFFFFFFull;
		base |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
		cp.GetCtx().SetDepthHTileDataBase(base);
	};

	g_hw_ctx_indirect_func[Pm4::DB_SHADING_RATE_ENCODING] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxSetDepthShadingRateEncodingRegister(cp, value);
	};

	g_hw_ctx_indirect_func[Pm4::DB_DEPTH_VIEW] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HW::DepthDepthView r;
		r.slice_start           = KYTY_PM4_GET(value, DB_DEPTH_VIEW, SLICE_START) +
		                          (KYTY_PM4_GET(value, DB_DEPTH_VIEW, SLICE_START_HI) << 11u);
		r.slice_max             = KYTY_PM4_GET(value, DB_DEPTH_VIEW, SLICE_MAX) +
		                          (KYTY_PM4_GET(value, DB_DEPTH_VIEW, SLICE_MAX_HI) << 11u);
		r.depth_write_disable   = KYTY_PM4_GET(value, DB_DEPTH_VIEW, Z_READ_ONLY) != 0;
		r.stencil_write_disable = KYTY_PM4_GET(value, DB_DEPTH_VIEW, STENCIL_READ_ONLY) != 0;
		r.current_mip_level     = KYTY_PM4_GET(value, DB_DEPTH_VIEW, MIPID);
		cp.GetCtx().SetDepthDepthView(r);
	};

	g_hw_ctx_indirect_func[Pm4::DB_DEPTH_SIZE_XY] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HW::DepthDepthSizeXY r;
		r.x_max = KYTY_PM4_GET(value, DB_DEPTH_SIZE_XY, X_MAX);
		r.y_max = KYTY_PM4_GET(value, DB_DEPTH_SIZE_XY, Y_MAX);
		r.valid = true;
		cp.GetCtx().SetDepthDepthSizeXY(r);
	};
	g_hw_ctx_indirect_func[Pm4::DB_DEPTH_CLEAR] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetDepthClearValue(*reinterpret_cast<const float*>(&value));
	};
	g_hw_ctx_indirect_func[Pm4::DB_STENCIL_CLEAR] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetStencilClearValue(KYTY_PM4_GET(value, DB_STENCIL_CLEAR, CLEAR));
	};

	g_hw_ctx_indirect_func[Pm4::DB_STENCIL_CONTROL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetStencilControl(DecodeStencilControl(value));
	};

	g_hw_ctx_indirect_func[Pm4::DB_RENDER_CONTROL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetRenderControl(DecodeRenderControl(value));
	};

	g_hw_ctx_indirect_func[Pm4::DB_STENCILREFMASK] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto r              = cp.GetCtx().GetStencilMask();
		r.stencil_testval   = KYTY_PM4_GET(value, DB_STENCILREFMASK, STENCILTESTVAL);
		r.stencil_mask      = KYTY_PM4_GET(value, DB_STENCILREFMASK, STENCILMASK);
		r.stencil_writemask = KYTY_PM4_GET(value, DB_STENCILREFMASK, STENCILWRITEMASK);
		r.stencil_opval     = KYTY_PM4_GET(value, DB_STENCILREFMASK, STENCILOPVAL);
		cp.GetCtx().SetStencilMask(r);
	};

	g_hw_ctx_indirect_func[Pm4::DB_STENCILREFMASK_BF] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto r                 = cp.GetCtx().GetStencilMask();
		r.stencil_testval_bf   = KYTY_PM4_GET(value, DB_STENCILREFMASK_BF, STENCILTESTVAL_BF);
		r.stencil_mask_bf      = KYTY_PM4_GET(value, DB_STENCILREFMASK_BF, STENCILMASK_BF);
		r.stencil_writemask_bf = KYTY_PM4_GET(value, DB_STENCILREFMASK_BF, STENCILWRITEMASK_BF);
		r.stencil_opval_bf     = KYTY_PM4_GET(value, DB_STENCILREFMASK_BF, STENCILOPVAL_BF);
		cp.GetCtx().SetStencilMask(r);
	};

	g_hw_ctx_indirect_func[Pm4::PA_CL_CLIP_CNTL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetClipControl(DecodeClipControl(value));
	};

	g_hw_ctx_indirect_func[Pm4::PA_SU_LINE_CNTL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto line_width = KYTY_PM4_GET(value, PA_SU_LINE_CNTL, WIDTH);
		cp.GetCtx().SetLineWidth(line_width == 8 ? 1.0f : static_cast<float>(line_width) / 8.0f);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SC_FOV_WINDOW_LR] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreFovWindow(value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SC_FOV_WINDOW_TB] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreFovWindow(value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SC_FSR_ENABLE] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreFsrRegister(cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::FSR_RECURSIONS0] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreFsrRegister(cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::FSR_RECURSIONS1] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreFsrRegister(cmd_offset, value);
	};

	g_hw_ctx_indirect_func[Pm4::PA_CL_VTE_CNTL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetViewportTransformControl(value);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SC_MODE_CNTL_0] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetScanModeControl(DecodeScanModeControl(value));
	};
	g_hw_ctx_indirect_func[Pm4::PA_SC_MODE_CNTL_1] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreScanModeControl1(value);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SC_AA_CONFIG] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetAaConfig(ParseAaConfig(value));
	};

	for (auto cmd_offset = Pm4::PA_SC_AA_SAMPLE_LOCS_PIXEL_X0Y0_0;
	     cmd_offset < Pm4::PA_SC_AA_SAMPLE_LOCS_PIXEL_X0Y0_0 + 16; cmd_offset++) {
		g_hw_ctx_indirect_func[cmd_offset] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
			auto r = cp.GetCtx().GetAaSampleControl();
			r.locations[cmd_offset - Pm4::PA_SC_AA_SAMPLE_LOCS_PIXEL_X0Y0_0] = value;
			cp.GetCtx().SetAaSampleControl(r);
		};
	}

	g_hw_ctx_indirect_func[Pm4::PA_SC_CENTROID_PRIORITY_0] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto r              = cp.GetCtx().GetAaSampleControl();
		r.centroid_priority = (r.centroid_priority & 0xffffffff00000000ull) | value;
		cp.GetCtx().SetAaSampleControl(r);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SC_CENTROID_PRIORITY_1] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		auto r = cp.GetCtx().GetAaSampleControl();
		r.centroid_priority =
		    (r.centroid_priority & 0x00000000ffffffffull) | (static_cast<uint64_t>(value) << 32u);
		cp.GetCtx().SetAaSampleControl(r);
	};

	g_hw_ctx_indirect_func[Pm4::PA_SC_AA_MASK_X0Y0_X1Y0] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreAaMaskRegister(cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SC_AA_MASK_X0Y1_X1Y1] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreAaMaskRegister(cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SU_VTX_CNTL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreVtxControl(value);
	};
	g_hw_ctx_indirect_func[Pm4::PS_SHADER_SAMPLE_EXCLUSION_MASK] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnoreAaMaskRegister(cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SC_BINNER_CNTL_0] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnorePaScExtendedControl(cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SC_BINNER_CNTL_1] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		HwCtxIgnorePaScExtendedControl(cmd_offset, value);
	};
	g_hw_ctx_indirect_func[Pm4::PA_SC_CONSERVATIVE_RASTERIZATION_CNTL] =
	    [](KYTY_HW_CTX_INDIRECT_ARGS) { HwCtxIgnorePaScExtendedControl(cmd_offset, value); };
	g_hw_ctx_indirect_func[Pm4::DB_ALPHA_TO_MASK] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetAlphaToMask(value);
	};
	g_hw_ctx_indirect_func[Pm4::CB_COLOR_CONTROL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetColorControl(DecodeColorControl(value));
	};

	g_hw_ctx_indirect_func[Pm4::DB_DEPTH_CONTROL] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetDepthControl(DecodeDepthControl(value));
	};

	g_hw_ctx_indirect_func[Pm4::DB_EQAA] = [](KYTY_HW_CTX_INDIRECT_ARGS) {
		cp.GetCtx().SetEqaaControl(ParseEqaaControl(value));
	};
}

void GraphicsInitJmpTablesShIndirect() {
	for (auto& func: g_hw_sh_indirect_func) {
		func = nullptr;
	}

	g_hw_sh_indirect_func[Pm4::COMPUTE_PGM_LO] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_PGM_HI] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_PGM_RSRC1] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_PGM_RSRC2] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_START_X] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_START_Y] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_START_Z] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_NUM_THREAD_X] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_NUM_THREAD_Y] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_NUM_THREAD_Z] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_RESOURCE_LIMITS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_TMPRING_SIZE] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_PGM_RSRC3] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::COMPUTE_PACE_ID] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShSetCsRegister(cp, cmd_offset, value);
	};

	for (uint32_t slot = 0; slot < 16; slot++) {
		g_hw_sh_indirect_func[Pm4::COMPUTE_USER_DATA_0 + slot] = [](KYTY_HW_SH_INDIRECT_ARGS) {
			auto sgpr = cmd_offset - Pm4::COMPUTE_USER_DATA_0;
			cp.GetShCtx().SetCsUserSgpr(sgpr, value, cp.GetUserDataMarker());
			cp.SetUserDataMarker(HW::UserSgprType::Unknown);
		};
	}
	for (uint32_t slot = 0; slot < 4; slot++) {
		g_hw_sh_indirect_func[Pm4::COMPUTE_USER_ACCUM_0 + slot] = [](KYTY_HW_SH_INDIRECT_ARGS) {
			HwShIgnoreUserAccumulatorRegister(cmd_offset, value);
		};
	}
	for (uint32_t slot = 0; slot < 32; slot++) {
		g_hw_sh_indirect_func[Pm4::SPI_SHADER_USER_DATA_PS_0 + slot] =
		    [](KYTY_HW_SH_INDIRECT_ARGS) {
			    auto sgpr = cmd_offset - Pm4::SPI_SHADER_USER_DATA_PS_0;
			    cp.GetShCtx().SetPsUserSgpr(sgpr, value, cp.GetUserDataMarker());
			    cp.SetUserDataMarker(HW::UserSgprType::Unknown);
		    };
		g_hw_sh_indirect_func[Pm4::SPI_SHADER_USER_DATA_GS_0 + slot] =
		    [](KYTY_HW_SH_INDIRECT_ARGS) {
			    auto sgpr = cmd_offset - Pm4::SPI_SHADER_USER_DATA_GS_0;
			    cp.GetShCtx().SetGsUserSgpr(sgpr, value, cp.GetUserDataMarker());
			    cp.SetUserDataMarker(HW::UserSgprType::Unknown);
		    };
		g_hw_sh_indirect_func[Pm4::SPI_SHADER_USER_DATA_HS_0 + slot] =
		    [](KYTY_HW_SH_INDIRECT_ARGS) {
			    auto sgpr = cmd_offset - Pm4::SPI_SHADER_USER_DATA_HS_0;
			    cp.GetShCtx().SetHsUserSgpr(sgpr, value, cp.GetUserDataMarker());
			    cp.SetUserDataMarker(HW::UserSgprType::Unknown);
		    };
	}
	for (uint32_t slot = 0; slot < 4; slot++) {
		g_hw_sh_indirect_func[Pm4::SPI_SHADER_USER_ACCUM_PS_0 + slot] =
		    [](KYTY_HW_SH_INDIRECT_ARGS) {
			    HwShIgnoreUserAccumulatorRegister(cmd_offset, value);
		    };
		g_hw_sh_indirect_func[Pm4::SPI_SHADER_USER_ACCUM_ESGS_0 + slot] =
		    [](KYTY_HW_SH_INDIRECT_ARGS) {
			    HwShIgnoreUserAccumulatorRegister(cmd_offset, value);
		    };
		g_hw_sh_indirect_func[Pm4::SPI_SHADER_USER_ACCUM_LSHS_0 + slot] =
		    [](KYTY_HW_SH_INDIRECT_ARGS) {
			    HwShIgnoreUserAccumulatorRegister(cmd_offset, value);
		    };
	}
	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PACE_ID_PS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShIgnoreShaderRegister(cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::SPI_GRAPHICS_SHADER_CONTROL_PS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShIgnoreShaderRegister(cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PACE_ID_GS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShIgnoreShaderRegister(cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_RSRC4_GS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShIgnoreShaderRegister(cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::SPI_GRAPHICS_SHADER_CONTROL_GS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShIgnoreShaderRegister(cmd_offset, value);
	};
	for (uint32_t offset = Pm4::SPI_SHADER_USER_DATA_ADDR_LO_GS;
	     offset <= Pm4::SPI_SHADER_USER_DATA_ADDR_HI_GS; offset++) {
		g_hw_sh_indirect_func[offset] = [](KYTY_HW_SH_INDIRECT_ARGS) {
			cp.GetShCtx().SetGsUserDataAddress(cmd_offset - Pm4::SPI_SHADER_USER_DATA_ADDR_LO_GS,
			                                   value);
		};
	}
	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_CHKSUM_HS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShIgnoreShaderRegister(cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_RSRC4_HS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShIgnoreShaderRegister(cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::SPI_GRAPHICS_SHADER_CONTROL_HS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShIgnoreShaderRegister(cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::SPI_SHADER_USER_DATA_ADDR_LO_HS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShIgnoreShaderRegister(cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::SPI_SHADER_USER_DATA_ADDR_HI_HS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HwShIgnoreShaderRegister(cmd_offset, value);
	};
	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_LO_HS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		auto base = cp.GetShCtx().GetVs().hs_regs.data_addr;
		base &= 0xFFFFFF00000000FFull;
		base |= static_cast<uint64_t>(value) << 8u;
		cp.GetShCtx().SetHsShaderBase(base);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_HI_HS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		auto base = cp.GetShCtx().GetVs().hs_regs.data_addr;
		base &= 0xFFFF00FFFFFFFFFFull;
		base |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
		cp.GetShCtx().SetHsShaderBase(base);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_RSRC1_HS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HW::HsShaderResource1 r1;
		r1.vgprs      = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_HS, VGPRS);
		r1.priority   = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_HS, PRIORITY);
		r1.float_mode = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_HS, FLOAT_MODE);
		r1.dx10_clamp = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_HS, DX10_CLAMP) != 0;
		r1.debug_mode = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_HS, DEBUG_MODE) != 0;
		r1.ieee_mode  = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_HS, IEEE_MODE) != 0;
		r1.require_forward_progress =
		    KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_HS, FWD_PROGRESS) != 0;
		r1.threadgroup_configuration = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_HS, WGP_MODE) != 0;
		r1.ls_vgpr_component_count = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_HS, LS_VGPR_COMP_CNT);
		r1.fp16_overflow           = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_HS, FP16_OVFL) != 0;
		cp.GetShCtx().SetHsShaderResource1(r1);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_RSRC2_HS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HW::HsShaderResource2 r2;
		r2.scratch_en   = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_HS, SCRATCH_EN) != 0;
		r2.user_sgpr    = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_HS, USER_SGPR) +
		                  (KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_HS, USER_SGPR_MSB) << 5u);
		r2.lds_size     = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_HS, LDS_SIZE);
		r2.shared_vgprs = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_HS, SHARED_VGPR_CNT);
		cp.GetShCtx().SetHsShaderResource2(r2);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_LO_LS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		auto base = cp.GetShCtx().GetVs().ls_regs.data_addr;
		base &= 0xFFFFFF00000000FFull;
		base |= static_cast<uint64_t>(value) << 8u;
		cp.GetShCtx().SetLsShaderBase(base);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_HI_LS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		auto base = cp.GetShCtx().GetVs().ls_regs.data_addr;
		base &= 0xFFFF00FFFFFFFFFFull;
		base |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
		cp.GetShCtx().SetLsShaderBase(base);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_LO_ES] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		auto base = cp.GetShCtx().GetVs().es_regs.data_addr;
		base &= 0xFFFFFF00000000FFull;
		base |= static_cast<uint64_t>(value) << 8u;
		cp.GetShCtx().SetEsShaderBase(base);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_HI_ES] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		auto base = cp.GetShCtx().GetVs().es_regs.data_addr;
		base &= 0xFFFF00FFFFFFFFFFull;
		base |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
		cp.GetShCtx().SetEsShaderBase(base);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_LO_GS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		auto base = cp.GetShCtx().GetVs().gs_regs.data_addr;
		base &= 0xFFFFFF00000000FFull;
		base |= static_cast<uint64_t>(value) << 8u;
		cp.GetShCtx().SetGsShaderBase(base);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_HI_GS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		auto base = cp.GetShCtx().GetVs().gs_regs.data_addr;
		base &= 0xFFFF00FFFFFFFFFFull;
		base |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
		cp.GetShCtx().SetGsShaderBase(base);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_RSRC1_GS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HW::GsShaderResource1 r1;
		r1.vgprs           = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_GS, VGPRS);
		r1.priority        = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_GS, PRIORITY);
		r1.float_mode      = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_GS, FLOAT_MODE);
		r1.dx10_clamp      = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_GS, DX10_CLAMP) != 0;
		r1.debug_mode      = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_GS, DEBUG_MODE) != 0;
		r1.ieee_mode       = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_GS, IEEE_MODE) != 0;
		r1.cu_group_enable = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_GS, CU_GROUP_ENABLE) != 0;
		r1.require_forward_progress =
		    KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_GS, FWD_PROGRESS) != 0;
		r1.threadgroup_configuration = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_GS, WGP_MODE) != 0;
		r1.gs_vgpr_component_count = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_GS, GS_VGPR_COMP_CNT);
		r1.fp16_overflow           = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_GS, FP16_OVFL) != 0;
		cp.GetShCtx().SetGsShaderResource1(r1);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_RSRC2_GS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HW::GsShaderResource2 r2;
		r2.scratch_en = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_GS, SCRATCH_EN) != 0;
		r2.user_sgpr  = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_GS, USER_SGPR) +
		                (KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_GS, USER_SGPR_MSB) << 5u);
		r2.es_vgpr_component_count = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_GS, ES_VGPR_COMP_CNT);
		r2.offchip_lds             = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_GS, OC_LDS_EN) != 0;
		r2.lds_size                = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_GS, LDS_SIZE);
		r2.shared_vgprs            = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_GS, SHARED_VGPR_CNT);
		cp.GetShCtx().SetGsShaderResource2(r2);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_LO_PS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		auto base = cp.GetShCtx().GetPs().ps_regs.data_addr;
		base &= 0xFFFFFF00000000FFull;
		base |= static_cast<uint64_t>(value) << 8u;
		cp.GetShCtx().SetPsShaderBase(base);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_HI_PS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		auto base = cp.GetShCtx().GetPs().ps_regs.data_addr;
		base &= 0xFFFF00FFFFFFFFFFull;
		base |= (static_cast<uint64_t>(value) & 0xffu) << 40u;
		cp.GetShCtx().SetPsShaderBase(base);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_RSRC1_PS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HW::PsShaderResource1 r1;
		r1.vgprs            = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_PS, VGPRS);
		r1.priority         = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_PS, PRIORITY);
		r1.float_mode       = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_PS, FLOAT_MODE);
		r1.dx10_clamp       = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_PS, DX10_CLAMP) != 0;
		r1.debug_mode       = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_PS, DEBUG_MODE) != 0;
		r1.ieee_mode        = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_PS, IEEE_MODE) != 0;
		r1.cu_group_disable = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_PS, CU_GROUP_DISABLE) != 0;
		r1.require_forward_progress =
		    KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_PS, FWD_PROGRESS) != 0;
		r1.fp16_overflow = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC1_PS, FP16_OVFL) != 0;
		cp.GetShCtx().SetPsShaderResource1(r1);
	};

	g_hw_sh_indirect_func[Pm4::SPI_SHADER_PGM_RSRC2_PS] = [](KYTY_HW_SH_INDIRECT_ARGS) {
		HW::PsShaderResource2 r2;
		r2.scratch_en     = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_PS, SCRATCH_EN);
		r2.user_sgpr      = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_PS, USER_SGPR) +
		                    (KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_PS, USER_SGPR_MSB) << 5u);
		r2.wave_cnt_en    = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_PS, WAVE_CNT_EN);
		r2.extra_lds_size = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_PS, EXTRA_LDS_SIZE);
		r2.raster_ordered_shading =
		    KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_PS, RASTER_ORDERED_SHADING);
		r2.shared_vgprs = KYTY_PM4_GET(value, SPI_SHADER_PGM_RSRC2_PS, SHARED_VGPR_CNT);
		cp.GetShCtx().SetPsShaderResource2(r2);
	};
}

void GraphicsInitJmpTablesUcIndirect() {
	for (auto& func: g_hw_uc_indirect_func) {
		func = nullptr;
	}

	g_hw_uc_indirect_func[Pm4::GE_CNTL] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		HW::GeControl r;
		r.primitive_group_size = KYTY_PM4_GET(value, GE_CNTL, PRIM_GRP_SIZE);
		r.vertex_group_size    = KYTY_PM4_GET(value, GE_CNTL, VERT_GRP_SIZE);
		cp.GetUcfg().SetGeControl(r);
	};
	g_hw_uc_indirect_func[Pm4::UC_PARAMETER_OVERSUBSCRIPTION] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		(void)cp;
		(void)cmd_offset;
		(void)value;
	};
	g_hw_uc_indirect_func[Pm4::GE_USER_VGPR_EN] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		HW::GeUserVgprEn r;
		r.vgpr1 = KYTY_PM4_GET(value, GE_USER_VGPR_EN, EN_USER_VGPR1) != 0;
		r.vgpr2 = KYTY_PM4_GET(value, GE_USER_VGPR_EN, EN_USER_VGPR2) != 0;
		r.vgpr3 = KYTY_PM4_GET(value, GE_USER_VGPR_EN, EN_USER_VGPR3) != 0;
		cp.GetUcfg().SetGeUserVgprEn(r);
	};

	g_hw_uc_indirect_func[Pm4::VGT_PRIMITIVE_TYPE] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		uint32_t prim_type = KYTY_PM4_GET(value, VGT_PRIMITIVE_TYPE, PRIM_TYPE);
		cp.GetUcfg().SetPrimitiveType(static_cast<Prospero::PrimitiveType>(prim_type));
	};
	g_hw_uc_indirect_func[Pm4::VGT_INDEX_TYPE] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		cp.SetIndexType(value & 0x3u);
	};
	g_hw_uc_indirect_func[Pm4::VGT_OBJECT_ID] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		cp.GetUcfg().SetObjectId(value);
	};
	g_hw_uc_indirect_func[Pm4::TEXTURE_GRADIENT_FACTORS] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		HwUcIgnoreTextureGradientFactors(value);
	};
	g_hw_uc_indirect_func[Pm4::TEXTURE_GRADIENT_CONTROL] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		HwUcIgnoreTextureGradientFactors(value);
	};
	g_hw_uc_indirect_func[Pm4::IA_MULTI_VGT_PARAM] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		HwUcIgnoreIaMultiVgtParam(value);
	};
	g_hw_uc_indirect_func[Pm4::GE_MULTI_PRIM_IB_RESET_EN] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		cp.GetUcfg().SetPrimitiveResetControl(value);
	};
	g_hw_uc_indirect_func[Pm4::TA_CS_BC_BASE_ADDR] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		HwUcIgnoreBorderColorTableAddr(cmd_offset, value);
	};
	g_hw_uc_indirect_func[Pm4::TA_CS_BC_BASE_ADDR_HI] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		HwUcIgnoreBorderColorTableAddr(cmd_offset, value);
	};

	g_hw_uc_indirect_func[Pm4::GE_INDX_OFFSET] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		cp.GetUcfg().SetIndexOffset(value);
	};
	g_hw_uc_indirect_func[Pm4::GDS_OA_CNTL] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		HwUcSetGdsOaRegister(cp, cmd_offset, value);
	};
	g_hw_uc_indirect_func[Pm4::GDS_OA_COUNTER] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		HwUcSetGdsOaRegister(cp, cmd_offset, value);
	};
	g_hw_uc_indirect_func[Pm4::GDS_OA_ADDRESS] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		HwUcSetGdsOaRegister(cp, cmd_offset, value);
	};

	g_hw_uc_indirect_func[Pm4::GE_STEREO_CNTL] = [](KYTY_HW_UC_INDIRECT_ARGS) {
		static std::atomic<uint32_t> log_count {0};
		if (log_count.fetch_add(1) < 16) {
			LOGF("warning: ignoring indirect uc reg GE_STEREO_CNTL at 0x%" PRIx32
			     ", value = 0x%08" PRIx32 "\n",
			     cmd_offset, value);
		}
	};
}

} // namespace Libs::Graphics
