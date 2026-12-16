#include "graphics/guest_gpu/mt/prohibidoGrabar.h" // (mt PROHIBIDO GRABAR)
#include "graphics/guest_gpu/mt/ejecuta.h" // (mt 3c-b, KYTY_MT_EJECUTA) [MT-EJECUTA]
#include "graphics/guest_gpu/mt/firmaKyty.h" // (hito 6: verificador) [MT-EJECUTA]
#include "local/prep-mt.h" // (prep-mt, KYTY_PREP_MT)
#include "local/dispatch-camino.h"
#include "graphics/guest_gpu/mt/tablaPolitica.h" // [MT-WEAVE]
#include "graphics/guest_gpu/mt/purgaDinamico.h" // [MT-WEAVE]
#include "local/huecos.h" // (huecos: table-xpr.inc / native-xpr.inc)
#include "local/bloques-nativo.h" // (bloques-nativo: table-xpr.inc, KYTY_BLOQUES_NATIVO_AB)
#include "local/decal-tabla.h" // (decal-tabla: native-xpr.inc)
#include "local/tabla-gemela.h" // (tabla-gemela, KYTY_TABLA_GEMELA: table-xpr.inc, native-xpr.inc)
#include "local/medir-fases.h" // (medir-fases, KYTY_MEDIR_FASES: table-xpr.inc)
#include "local/medir-lotes.h" // (medir-lotes, KYTY_MEDIR_LOTES: table-xpr.inc)
#include "local/tabla-ligera.h" // (tabla-ligera, KYTY_TABLA_LIGERA: table-xpr.inc)
#include "local/tej-coser-sonda.h" // (tej-coser)
#include "local/tej-gancho.h" // (tej-corte: ganchos solo-render etiquetados y aprendidos)
#include "local/tej-gen.h" // (tej-huecos: table-xpr.inc / native-xpr.inc)
#include "local/indirect-tabla.h" // (indirect-tabla: table-xpr.inc)
#include "local/bda-repite.h" // (bda-repite, KYTY_TECHO: solo mide; table-xpr.inc)
#include "local/repite-medida.h" // (repite-medida, KYTY_REPITE_MEDIDA=1)
#include "local/reuso-memo.h" // (reuso-memo: table-xpr.inc, KYTY_MEMO_DISPATCH)
#include "local/envio1.h" // (envio1: table-xpr.inc)
#include "local/ds-nativo-sombras.h" // (F5 pase 2, =3/=1: el estado dinamico de los draws de la cascada marcada)
#include "malla-nativa.h"         // (ESCENA NATIVA 12-08e4: el VkBuffer de MALLA-NATIVA, como ObtainBuffer)
#include "graphics/shader/recompiler/ir/passes/LinearSrt.h" // (ESCENA NATIVA 12-08e11: el plan de la SRT en el grabador)
#include "native/rn/rn-sombras.h" // (RENDER-NATIVO F2b: el estado dinamico de la cascada para las listas del hilo del juego)
#include "native/rn/rn-prepaso.h" // (RENDER-NATIVO F3b: lo mismo para la profundidad previa, por variante)
#include "native/rn/rn-escena.h"     // (ESCENA NATIVA, KYTY_ESCENA_NATIVA=2/3: rnEscena.inc)
#include "native/rn/rn-envio.h"      // (ESCENA NATIVA: listas, anillo y envio)
#include "native/rn/render-nativo.h" // (ESCENA NATIVA: RenderNativo::Lee en el hilo del juego)
#include "local/cache-mt.h"          // (ESCENA NATIVA: los aciertos *Mt)
#include "graphics/host_gpu/renderer/pipeline/descriptorsMt.h" // (ESCENA NATIVA: descriptores en el hilo del juego)
#include "graphics/shader/recompiler/ir/passes/SrtWalker.h"     // (ESCENA NATIVA: la traza de la SRT)
#include <deque>
#include <tuple>
#include <unordered_map>
#include "local/f0-measure.h" // (f0: table-xpr.inc, KYTY_F0)
#include "local/trad1.h" // (trad1: table-xpr.inc, KYTY_TRAD1)
#include "local/trad1-prueba.h" // (trad1-prueba: table-xpr.inc, KYTY_TRAD1_PRUEBA)
#include "local/bloques-rapido.h" // (bloques-rapido: table-xpr.inc, KYTY_BLOQUES_RAPIDO)
#include "local/bloques-chk.h" // (bloques-chk: table-xpr.inc, KYTY_BLOQUES_CHK)
#include "local/bloques-sub.h" // (bloques-sub: table-xpr.inc, KYTY_BLOQUES_SUB)
#include "local/bloques-fmt.h" // (bloques-fmt: table-xpr.inc, KYTY_BLOQUES_FMT)
#include "local/bloques-esp.h" // (bloques-esp: table-xpr.inc, KYTY_BLOQUES_ESP)
#include "local/corte-anillo.h" // (corte-anillo: table-xpr.inc, copias del anillo de los trabajadores)
#include "local/live-control.h" // (trad1b: LiveControl::g_flips, the [trad1] line's frames)
#include "local/skip-shader.h"
#include "local/hwrt-scene.h"
#include "local/pathtrace.h" // (pt1: table-xpr.inc, native-xpr.inc, render1-native.inc)
#include "local/rt-water.h"
#include "weave-parcel.h"                 // (traslado del weave, DSW GPL-2: weave-worker.inc / weave-turn.inc)
#include "graphics/guest_gpu/scout.h"    // (traslado del weave)
#include "local/sync-stats.h"
#include "graphics/host_gpu/renderer/renderDraw.h"
#include "graphics/host_gpu/renderer/rangosVertices.h" // (mt paso 5-1)
#include "graphics/host_gpu/renderer/observacionDraw.h" // (mt paso 5-1b)
#include "graphics/host_gpu/renderer/topologiaDraw.h"   // (mt paso 5-1b)
#include "graphics/guest_gpu/mt/grabacionKyty.h"       // (mt paso 5-2: ResuelveDinamicoMt)
#include "native/native-render.h" // (f5b: verified passes' targets, KYTY_NATIVE_PASSES)
#include "live-trace-gpu.h"

#include "common/assert.h"
#include "common/common.h"
#include "common/file.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "common/stringUtils.h"
#include "common/threads.h"
#include "graphics/guest_gpu/gpu_defs.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/guest_gpu/tile.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/colorRenderTarget.h"
#include "graphics/host_gpu/renderer/debug.h"
#include "graphics/host_gpu/renderer/demonsSouls.h"
#include "graphics/host_gpu/renderer/depthRenderTarget.h"
#include "graphics/host_gpu/renderer/cache/shadowPoolTrace.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"
#include "graphics/host_gpu/renderer/pipeline/shaderReadObserver.h"
#include "graphics/host_gpu/renderer/pipeline/shaderResourceBarrier.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/vulkanCommon.h"
#include "graphics/shader/recompiler/BufferFormat.h"
#include "graphics/shader/recompiler/ir/ShaderIR.h"
#include "graphics/shader/recompiler/ir/passes/BindingLayout.h"
#include "graphics/shader/recompiler/ir/passes/ResourceMaterialization.h"
#include "graphics/shader/shader.h"
#include "graphics/shader/shaderCompiler.h"
#include "kernel/eventQueue.h"
#include "kernel/memory.h"
#include "kernel/pthread.h"
#include "libs/errno.h"
#include "live-census.h"
#include "trusted-depth.h" // (trust1: table-xpr.inc)
#include "render1.h" // (render1 F2: native-xpr.inc, table-xpr.inc, render1-native.inc)
#include "port-r.h" // (port-r, KYTY_PORT_R=2: table-xpr.inc compares the draws of eboot+0xab57d0)
#include "p7-compat.h" // (p7, KYTY_P7: C1 in table-xpr.inc)
#include "gpu_tiler_shaders/render1_cmp_spv.h" // (render1 F2: render1-native.inc)
#include "live-counters.h"
#include "device-fault.h"
#include "frame-capture.h"
#include "frame-gen.h"
#include "native-preparation-state.h"
#include "slow-log.h"
#include "xpr-capture.h"
#include "speculation-state.h"
#include "draw-state-observer.h"
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-draw-packet.h"
#include "vulkan-recording.h"
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <xxhash.h>
#include "native/rn/rn-fases.h" // (render-nativo F6e: fases por dispatch en TableDispatch, solo medida)
#include "local/censo-nativo.h" // (censo-nativo, KYTY_CENSO_NATIVO=1: [censo-vgeo], solo mide)
#include "local/ab-interruptores.h" // (render-nativo F6g: KYTY_BLOQUES_JUNTOS_AB)

// (arranque-ligero 2) pipelineCache.cpp: the graphics pipelines made before play.

// (SOMBRA-CAIDA) ver la llamada en el enlace de la profundidad. Coste con la variable sin poner: un bool estatico.
static void SombraCaidaDraw(uint64_t addr, uint32_t layer, uint32_t w, uint32_t h, bool clear) {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_SOMBRA_CAIDA");
		const bool  r = v != nullptr && v[0] == '1';
		std::printf("[sombra-caida] %s (KYTY_SOMBRA_CAIDA=1 lo enciende: avisa del fotograma en que una cascada/sombra "
		            "pierde mas de la mitad de sus draws)\n", r ? "encendido" : "apagado");
		std::fflush(stdout);
		return r;
	}();
	if (!on || w != h || w < 1024) return;
	struct E {
		uint32_t n = 0, clears = 0;
		double   media = 0.0;
		uint32_t vistos = 0;
	};
	static std::mutex                        mu;
	static std::unordered_map<uint64_t, E>   mapa;
	static uint64_t                          flip_actual = 0;
	static uint32_t                          avisos      = 0;
	static const auto                        t0          = std::chrono::steady_clock::now();
	const uint64_t flip = LiveControl::g_flips.load(std::memory_order_relaxed);
	std::scoped_lock lk {mu};
	if (flip != flip_actual) {
		const bool seguido = flip == flip_actual + 1;
		for (auto& [k, e]: mapa) {
			if (seguido && e.vistos >= 30 && e.media >= 20.0 && e.n < e.media * 0.5 && avisos < 400) {
				avisos++;
				const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
				std::printf("[sombra-caida] flip %llu (t=%.3f s desde el primer draw de sombra): 0x%llx capa %u: %u draws "
				            "(media %.1f), limpiezas %u\n",
				            static_cast<unsigned long long>(flip_actual), ms / 1000.0, static_cast<unsigned long long>(k >> 12u),
				            static_cast<uint32_t>(k & 0xfffu), e.n, e.media, e.clears);
				std::fflush(stdout);
			}
			if (seguido) {
				e.media = e.vistos == 0 ? e.n : e.media * 0.9 + e.n * 0.1;
				e.vistos++;
			}
			e.n = 0;
			e.clears = 0;
		}
		flip_actual = flip;
	}
	auto& e = mapa[(addr << 12u) | (layer & 0xfffu)];
	e.n++;
	if (clear) e.clears++;
}

extern std::atomic<uint64_t> g_kyty_ligero_precreados;

namespace Libs::Graphics {

extern "C" {
// 0: a draw run reads no buffer range that any image overlaps; 1: sampled
// images whose contents still come from the CPU may overlap its read ranges.
volatile std::atomic_uint32_t kyty_local_draw_run_ranges_mode {0};
// KYTY_DRAW_PACKETS: the ordinary DrawIndex/DrawAuto draws are recorded as packets too (their
// debug phases are CPU-side notes only), instead of ~20 separately recorded Vulkan calls each.
volatile std::atomic_uint32_t kyty_local_draw_packets_mode {0};
}

// Draw state in reusable preparation storage when that switch is on.
class NativeDrawState {
	const bool                                enabled = NativePreparationScratchEnabled();
	NativePreparationScratch<DrawRenderState> storage {enabled};

public:
	NativeDrawState() {
		if (!enabled) {
			return;
		}
		auto& state      = storage.Get();
		state.depth_info = {};
		// ResolveRenderColorTarget resets each active slot before every path,
		// including slot zero for depth-only draws. Remaining array slots are
		// never read beyond color_count.
		if (!kyty_local_preparation_trim_mode.load(std::memory_order_relaxed)) {
			std::fill(std::begin(state.color_info), std::end(state.color_info), RenderColorInfo {});
		}
		state.color_count = 0;
		state.ps_active   = true;
		state.programs    = {};
	}
	DrawRenderState& Get() { return storage.Get(); }
};

int32_t ResolveVertexOffset(uint32_t index_offset, const ShaderVertexInputInfo& vs_input_info) {
	if (index_offset != 0 || !vs_input_info.fetch_embedded) {
		return static_cast<int32_t>(index_offset);
	}

	EXIT_IF(!vs_input_info.stage);
	const auto& program   = *vs_input_info.stage.program;
	const auto& resources = vs_input_info.stage.resources;
	if (program.info.vertex_offset_sgpr >= static_cast<int32_t>(program.user_data_base)) {
		const auto index =
		    static_cast<uint32_t>(program.info.vertex_offset_sgpr) - program.user_data_base;
		if (index < resources.user_data.size()) {
			return static_cast<int32_t>(resources.user_data[index]);
		}
	}

	return 0;
}

uint32_t ResolveInstanceOffset(const ShaderVertexInputInfo& vs_input_info) {
	if (!vs_input_info.fetch_embedded) {
		return 0;
	}

	EXIT_IF(!vs_input_info.stage);
	const auto& program   = *vs_input_info.stage.program;
	const auto& resources = vs_input_info.stage.resources;
	if (program.info.instance_offset_sgpr >= static_cast<int32_t>(program.user_data_base)) {
		const auto index =
		    static_cast<uint32_t>(program.info.instance_offset_sgpr) - program.user_data_base;
		if (index < resources.user_data.size()) {
			return resources.user_data[index];
		}
	}

	return 0;
}

static std::atomic<uint32_t> g_draw_state_log_count   = 0;
static std::atomic<uint32_t> g_draw_input_log_count   = 0;
static std::atomic<uint32_t> g_mrt_state_log_count    = 0;

static std::atomic<uint32_t> g_framebuffer_skip_log_count = 0;

static float ConvertPolygonOffsetConstantFactor(float guest_factor, const HW::PolyOffset& offset,
                                                vk::Format host_depth_format) {
	if (offset.db_is_float_fmt) {
		return guest_factor;
	}

	int host_depth_bits = 0;
	switch (host_depth_format) {
		case vk::Format::eD16Unorm:
		case vk::Format::eD16UnormS8Uint: host_depth_bits = 16; break;
		case vk::Format::eD24UnormS8Uint: host_depth_bits = 24; break;
		case vk::Format::eD32Sfloat:
		case vk::Format::eD32SfloatS8Uint: {
			// KYTY_SHADOW_FIX (on unless 0): a fixed-point guest depth (D16 shadow pools, kept as D32F on the host) got
			// its bias unscaled. Guest: units of 2^neg_num_db_bits; a float host: units of 2^(exponent - 23), ~2^-24 for
			// depths in [0.5, 1), so the bias was ~256x too small (shadow acne: dark blocks flickering on walls near
			// lights). Scaled for exponent -1: never more than the guest's bias, smaller only for depths under 0.5.
			static const bool fix = [] {
				const char* env = std::getenv("KYTY_SHADOW_FIX");
				return env == nullptr || env[0] != '0';
			}();
			if (!fix) return guest_factor;
			static std::atomic<bool> logged {false};
			if (guest_factor != 0.0f && !logged.exchange(true, std::memory_order_relaxed)) {
				std::printf("[shadow] KYTY_SHADOW_FIX: fixed-point depth bias on a float host target scaled: guest %g "
				            "(2^%d units) -> host %g\n",
				            static_cast<double>(guest_factor), static_cast<int>(offset.neg_num_db_bits),
				            static_cast<double>(std::ldexp(guest_factor, 24 + offset.neg_num_db_bits)));
				std::fflush(stdout);
			}
			return std::ldexp(guest_factor, 24 + offset.neg_num_db_bits);
		}
		default:
			// A fixed-point guest bias cannot be represented exactly by a floating-point host
			// attachment without VK_EXT_depth_bias_control.
			return guest_factor;
	}
	return std::ldexp(guest_factor, host_depth_bits + offset.neg_num_db_bits);
}

static const char* RenderColorTypeName(const RenderColorInfo& color) {
	return color.image_id ? "RenderTexture" : "NoColorOutput";
}

static void LogFramebufferSkip(const char* draw_name, const RenderColorInfo& color,
                               const RenderDepthInfo& depth, const CommandBuffer& buffer,
                               uint32_t index_count, uint32_t flags) {
	const auto& ctx  = buffer.GetRegisters();
	const auto& ucfg = buffer.GetUserConfig();
	if (!graphics_debug_dump_enabled()) {
		return;
	}

	auto log_id = g_framebuffer_skip_log_count.fetch_add(1, std::memory_order_relaxed);
	if (log_id >= 128) {
		return;
	}

	LOGF(
	    "DrawFramebufferSkip[%u]: %s color=%s color_addr=0x%010" PRIx64 " color_size=0x%016" PRIx64
	    " color_image=%s depth_format=%s depth_image=%s depth_vaddr_num=%d target_mask=0x%08" PRIx32
	    " prim=%u index_count=%u flags=0x%08" PRIx32 "\n",
	    log_id, draw_name, RenderColorTypeName(color), color.desc.info.data.address,
	    color.desc.info.data.size, color.image_id ? "yes" : "no",
	    vk::to_string(depth.desc.view_info.format).c_str(), depth.image_id ? "yes" : "no",
	    static_cast<int>(!depth.desc.info.data.Empty()) +
	        static_cast<int>(depth.desc.info.HasStencil()),
	    ctx.GetRenderTargetMask(), static_cast<uint32_t>(ucfg.GetPrimType()), index_count, flags);
}

static void LogMrtState(const char* draw_name, const CommandBuffer& buffer,
                        const ShaderPixelInputInfo& ps_input_info) {
	const auto& ctx            = buffer.GetRegisters();
	const auto& sh_regs        = ctx.GetShaderRegisters();
	const auto  rt_mask        = ctx.GetRenderTargetMask();
	const auto  cb_shader_mask = sh_regs.m_cbShaderMask;
	const auto& bc0            = ctx.GetBlendControl(0);

	auto log_id = g_mrt_state_log_count.fetch_add(1);
	if (log_id >= 32) {
		return;
	}

	LOGF("MrtState[%u]: %s rt_mask=0x%08" PRIx32 " cb_shader_mask=0x%08" PRIx32
	     " blend0=%s src=%u dst=%u alpha_src=%u alpha_dst=%u sep_alpha=%s\n",
	     log_id, draw_name, rt_mask, cb_shader_mask, bc0.enable ? "true" : "false",
	     bc0.color_srcblend, bc0.color_destblend, bc0.alpha_srcblend, bc0.alpha_destblend,
	     bc0.separate_alpha_blend ? "true" : "false");

	for (uint32_t i = 0; i < 8; i++) {
		const auto& rt  = ctx.GetRenderTarget(i);
		const auto& bc  = ctx.GetBlendControl(i);
		const auto  ctm = (rt_mask >> (i * 4u)) & 0x0fu;
		const auto  csm = (cb_shader_mask >> (i * 4u)) & 0x0fu;

		if (rt.base.addr == 0 && ps_input_info.target_output_mode[i] == 0 && ctm == 0 && csm == 0 &&
		    !bc.enable) {
			continue;
		}

		LOGF("MrtState[%u]: slot=%u addr=0x%010" PRIx64
		     " target_mask=0x%x shader_mask=0x%x out_mode=%u"
		     " fmt=0x%08" PRIx32 " nfmt=0x%08" PRIx32 " order=0x%08" PRIx32
		     " width=%u height=%u tile=%u"
		     " blend=%s src=%u dst=%u alpha_src=%u alpha_dst=%u\n",
		     log_id, i, rt.base.addr, ctm, csm, ps_input_info.target_output_mode[i],
		     static_cast<uint32_t>(rt.info.format), static_cast<uint32_t>(rt.info.channel_type),
		     static_cast<uint32_t>(rt.info.channel_order), rt.attrib2.width + 1,
		     rt.attrib2.height + 1, static_cast<uint32_t>(rt.attrib3.tile_mode),
		     bc.enable ? "true" : "false", bc.color_srcblend, bc.color_destblend, bc.alpha_srcblend,
		     bc.alpha_destblend);
	}
}

static void LogDrawTargetState(const char* draw_name, const RenderColorInfo& color,
                               const RenderDepthInfo& depth, const CommandBuffer& buffer,
                               const ShaderPixelInputInfo& ps_input_info, uint32_t index_count,
                               uint32_t flags) {
	const auto& ctx  = buffer.GetRegisters();
	const auto& ucfg = buffer.GetUserConfig();
	if (!color.image_id) {
		return;
	}

	auto log_id = g_draw_state_log_count.fetch_add(1);
	if (log_id >= 192) {
		return;
	}

	const auto& cc             = ctx.GetColorControl();
	const auto& bc             = ctx.GetBlendControl(color.target_slot);
	const auto& dc             = ctx.GetDepthControl();
	const auto& vp             = ctx.GetScreenViewport();
	const auto& vp0            = vp.viewports[0];
	const auto& ps_resources   = ps_input_info.stage.program->info;
	const auto  sampled_images = std::count_if(
	    ps_resources.images.begin(), ps_resources.images.end(), [](const auto& image) {
		    return image.resource_class == ShaderRecompiler::IR::ImageResourceClass::Sampled;
	    });

	const auto extent = color.Extent();
	const auto sc     = calc_final_scissor(vp, ctx.GetScanModeControl(), extent, 0);

	LOGF(
	    "DrawTargetState[%u]: frame=%d %s target=%s addr=0x%010" PRIx64
	    " extent=%ux%u prim=%u index_count=%u flags=0x%08" PRIx32 " color_mask=0x%08" PRIx32
	    " cc_mode=%u cc_op=0x%02x"
	    " blend=%s src=%u dst=%u comb=%u ps_tex=%d sampled=%d storage=%d ps_kill=%s target_mode0=%u"
	    " depth_test=%s depth_write=%s depth_func=%u depth_clear=%s viewport=(%.1f,%.1f %.1fx%.1f) "
	    "scissor=(%d,%d)-(%d,%d)\n",
	    log_id, buffer.GetContext().FrameNumber(), draw_name, RenderColorTypeName(color),
	    color.desc.info.data.address, extent.width, extent.height,
	    static_cast<uint32_t>(ucfg.GetPrimType()), index_count, flags, ctx.GetRenderTargetMask(),
	    cc.mode, cc.op,
	    bc.enable ? "true" : "false", bc.color_srcblend, bc.color_destblend, bc.color_comb_fcn,
	    static_cast<int>(ps_resources.images.size()), static_cast<int>(sampled_images),
	    static_cast<int>(ps_resources.images.size() - sampled_images),
	    ps_input_info.ps_pixel_kill_enable ? "true" : "false", ps_input_info.target_output_mode[0],
	    dc.z_enable ? "true" : "false", dc.z_write_enable ? "true" : "false", dc.zfunc,
	    depth.depth_clear_enable ? "true" : "false", vp0.xoffset - vp0.xscale,
	    vp0.yoffset - vp0.yscale, vp0.xscale * 2.0f, vp0.yscale * 2.0f, sc.left, sc.top, sc.right,
	    sc.bottom);

	LogMrtState(draw_name, buffer, ps_input_info);
}

static void LogDrawInputState(const CommandBuffer& buffer, const RenderColorInfo& color,
                              const ShaderVertexInputInfo& vs_input_info,
                              uint32_t index_type_and_size, uint32_t index_count,
                              const void* index_addr) {
	auto log_id = g_draw_input_log_count.fetch_add(1);
	if (log_id >= 64) {
		return;
	}

	LOGF("DrawInputState[%u]: frame=%d target=%s addr=0x%010" PRIx64
	     " index_type=%u index_count=%u index_addr=0x%016" PRIx64
	     " vs_resources=%d vs_buffers=%d\n",
	     log_id, buffer.GetContext().FrameNumber(), RenderColorTypeName(color),
	     color.desc.info.data.address, index_type_and_size, index_count,
	     reinterpret_cast<uint64_t>(index_addr), vs_input_info.resources_num,
	     vs_input_info.buffers_num);

	for (int bi = 0; bi < vs_input_info.buffers_num; bi++) {
		const auto& b = vs_input_info.buffers[bi];
		LOGF("DrawInputState[%u]: vb[%d] addr=0x%010" PRIx64
		     " stride=%u records=%u fetch_index=%u attr_num=%d\n",
		     log_id, bi, b.addr, b.stride, b.num_records, b.fetch_index, b.attr_num);

		const auto* bytes = reinterpret_cast<const uint8_t*>(b.addr);
		if (bytes != nullptr && b.stride != 0) {
			const uint32_t records = std::min<uint32_t>(b.num_records, 4u);
			for (uint32_t rec = 0; rec < records; rec++) {
				const auto* rec_bytes = bytes + static_cast<uint64_t>(rec) * b.stride;
				const auto  dword_num = std::min<uint32_t>(b.stride / 4u, 12u);
				uint32_t    raw[12]   = {};
				float       flt[12]   = {};
				for (uint32_t i = 0; i < dword_num; i++) {
					std::memcpy(&raw[i], rec_bytes + i * 4u, sizeof(raw[i]));
					std::memcpy(&flt[i], rec_bytes + i * 4u, sizeof(flt[i]));
				}
				LOGF("DrawInputState[%u]: vb[%d].rec[%u] stride=%u dwords=%u raw=%08" PRIx32
				     " %08" PRIx32 " %08" PRIx32 " %08" PRIx32 " %08" PRIx32 " %08" PRIx32
				     " %08" PRIx32 " %08" PRIx32 " %08" PRIx32
				     " f=(%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f)\n",
				     log_id, bi, rec, b.stride, dword_num, raw[0], raw[1], raw[2], raw[3], raw[4],
				     raw[5], raw[6], raw[7], raw[8], flt[0], flt[1], flt[2], flt[3], flt[4], flt[5],
				     flt[6], flt[7], flt[8]);

				for (int ai = 0; ai < b.attr_num; ai++) {
					const auto  res_index = b.attr_indices[ai];
					const auto& r         = vs_input_info.resources[res_index];
					const auto& rd        = vs_input_info.resources_dst[res_index];
					const auto  offset    = b.attr_offsets[ai];
					if (offset + 4u <= b.stride &&
					    r.Format() == Prospero::BufferFormat::k8_8_8_8UNorm) {
						uint32_t packed = 0;
						std::memcpy(&packed, rec_bytes + offset, sizeof(packed));
						const auto r8 = (packed >> 0u) & 0xffu;
						const auto g8 = (packed >> 8u) & 0xffu;
						const auto b8 = (packed >> 16u) & 0xffu;
						const auto a8 = (packed >> 24u) & 0xffu;
						LOGF("DrawInputState[%u]: vb[%d].rec[%u].attr[%d] dst=v%d fmt=56 "
						     "rgba8=%02" PRIx32 "%02" PRIx32 "%02" PRIx32 "%02" PRIx32
						     " rgba=(%.3f,%.3f,%.3f,%.3f)\n",
						     log_id, bi, rec, ai, rd.register_start, r8, g8, b8, a8,
						     static_cast<double>(r8) / 255.0, static_cast<double>(g8) / 255.0,
						     static_cast<double>(b8) / 255.0, static_cast<double>(a8) / 255.0);
					}
				}
			}
		}

		for (int ai = 0; ai < b.attr_num; ai++) {
			const auto  res_index = b.attr_indices[ai];
			const auto& r         = vs_input_info.resources[res_index];
			const auto& rd        = vs_input_info.resources_dst[res_index];
			LOGF("DrawInputState[%u]: attr[%d] res=%d offset=%u dst=v%d regs=%d fetch_index=%u "
			     "sharp=%08" PRIx32 " %08" PRIx32 " %08" PRIx32 " %08" PRIx32 "\n",
			     log_id, ai, res_index, b.attr_offsets[ai], rd.register_start, rd.registers_num,
			     rd.fetch_index, r.fields[0], r.fields[1], r.fields[2], r.fields[3]);
		}
	}
}

// A draw's dynamic state as Vulkan values (SetGraphicsDynamicParamsImpl): what it records, computed once.
struct ResolvedDynamicState {
	static constexpr uint32_t ViewportSlots = std::size(HW::ScreenViewport {}.viewports);
	uint32_t                                viewport_count = 0;
	std::array<vk::Viewport, ViewportSlots> viewports {};
	std::array<vk::Rect2D, ViewportSlots>   scissors {};
	float                                   line_width = 1.0f;
	std::array<float, 4>                    blend_constants {};
	vk::Bool32                              depth_test = VK_FALSE, depth_write = VK_FALSE;
	vk::CompareOp                           depth_compare = vk::CompareOp::eNever;
	vk::Bool32                              depth_bias_enable = VK_FALSE;
	float                                   bias_constant = 0.0f, bias_clamp = 0.0f, bias_slope = 0.0f;
	bool                                    stencil = false;
	PipelineStencilDynamicState             stencil_front {}, stencil_back {};
	uint32_t                                color_count = 0;
	std::array<vk::Bool32, RENDER_COLOR_ATTACHMENTS_MAX> color_write {};
};

// `Publica` (mt paso 5-2): false solo desde un traductor (ResuelveDinamicoMt): calcula lo mismo sin publicar el estado
// de las cascadas nativas (DsNativoSombras / RnSombras / RnPrepaso), que es un efecto del hilo de render.
template<typename Buffer, typename Color, typename Depth, bool Publica = true>
static ResolvedDynamicState ResolveGraphicsDynamicParams(const Buffer& buffer, bool indexed_viewports,
                                                         const Color* colors, uint32_t color_count,
                                                         const Depth& depth) {
	EXIT_IF(colors == nullptr);
	ResolvedDynamicState out {};
	const auto& ctx = buffer.GetRegisters();

	const auto&  vp = ctx.GetScreenViewport();
	vk::Extent2D framebuffer_extent {};
	if (color_count > 0 && colors[0].image_id) {
		framebuffer_extent = colors[0].Extent();
	} else if (depth.image_id) {
		framebuffer_extent = {depth.desc.info.extent.width, depth.desc.info.extent.height};
	} else {
		const auto& limits = buffer.GetGraphics().GetPhysicalDeviceProperties().limits;
		framebuffer_extent = {limits.maxFramebufferWidth, limits.maxFramebufferHeight};
	}

	constexpr uint32_t viewport_slots = ResolvedDynamicState::ViewportSlots;
	auto&              viewports      = out.viewports;
	auto&              scissors       = out.scissors;
	const uint32_t     viewport_count = indexed_viewports ? viewport_slots : 1;
	out.viewport_count                = viewport_count;
	for (uint32_t i = 0; i < viewport_count; i++) {
		const auto& guest    = vp.viewports[i];
		auto&       viewport = viewports[i];
		if (ctx.GetClipControl().clip_disable) {
			const auto& limits = buffer.GetGraphics().GetPhysicalDeviceProperties().limits;
			viewport.width  = static_cast<float>(std::min(limits.maxViewportDimensions[0], 16384u));
			viewport.height = static_cast<float>(std::min(limits.maxViewportDimensions[1], 16384u));
		} else {
			viewport.x      = guest.xoffset - guest.xscale;
			viewport.y      = guest.yoffset - guest.yscale;
			viewport.width  = guest.xscale * 2.0f;
			viewport.height = guest.yscale * 2.0f;
		}
		viewport.minDepth =
		    guest.zoffset - (ctx.GetClipControl().dx_clip_space ? 0.0f : guest.zscale);
		viewport.maxDepth = guest.zscale + guest.zoffset;

		const auto final_scissor =
		    calc_final_scissor(vp, ctx.GetScanModeControl(), framebuffer_extent, i);
		auto& scissor  = scissors[i];
		scissor.offset = {final_scissor.left, final_scissor.top};
		scissor.extent = {static_cast<uint32_t>(final_scissor.right - final_scissor.left),
		                  static_cast<uint32_t>(final_scissor.bottom - final_scissor.top)};
		if (viewport.width == 0.0f) {
			// Keep empty slots at their guest index; Vulkan requires a positive viewport width.
			viewport.width = 1.0f;
			scissor.extent = {0, 0};
		}
	}
	float line_width = ctx.GetLineWidth();
	if (line_width != 1.0f) {
		// (mt, revision M1) Tambien la llama un traductor (ResuelveDinamicoMt): bandera atomica, el aviso una sola vez.
		static std::atomic<bool> logged {false};
		if (!logged.exchange(true, std::memory_order_relaxed)) {
			LOGF("Render: temporary: clamping Vulkan line width %f to 1.0 because wideLines is "
			     "not enabled\n",
			     line_width);
		}
		line_width = 1.0f;
	}
	out.line_width          = line_width;
	const auto& blend       = ctx.GetBlendColor();
	out.blend_constants     = {blend.red, blend.green, blend.blue, blend.alpha};
	out.depth_test          = depth.depth_test_enable ? VK_TRUE : VK_FALSE;
	out.depth_write         = depth.depth_write_enable ? VK_TRUE : VK_FALSE;
	out.depth_compare       = depth.depth_compare_op;

	const auto& mode              = ctx.GetModeControl();
	const auto& poly_offset       = ctx.GetPolyOffset();
	const bool  use_front         = mode.poly_offset_front_enable && !mode.cull_front;
	const bool  use_back          = mode.poly_offset_back_enable && !mode.cull_back;
	const bool  depth_bias_enable = use_front || use_back;
	out.depth_bias_enable         = depth_bias_enable ? VK_TRUE : VK_FALSE;
	if (depth_bias_enable) {
		// Vulkan has one bias for both faces. Prefer a visible front face when both are enabled.
		const float guest_constant_factor =
		    use_front ? poly_offset.front_offset : poly_offset.back_offset;
		out.bias_constant = ConvertPolygonOffsetConstantFactor(guest_constant_factor, poly_offset,
		                                                       depth.desc.view_info.format);
		out.bias_clamp    = poly_offset.clamp;
		out.bias_slope    = (use_front ? poly_offset.front_scale : poly_offset.back_scale) / 16.0f;
	}

	out.stencil = depth.stencil_test_enable;
	if (out.stencil) {
		out.stencil_front = depth.stencil_dynamic_front;
		out.stencil_back  = depth.stencil_dynamic_back;
	}

	// Color-control operation selects special color-buffer paths, not the normal component write
	// mask. Attachment availability therefore follows the target write mask, and CB_SHADER_MASK: a target the pixel
	// shader exports nothing to is not written (render_target_write_mask_slot). Kept out of the pipelines' static
	// color mask, so their keys and the precompiled caches do not depend on it.
	out.color_count = color_count;
	for (uint32_t i = 0; i < color_count; i++) {
		out.color_write[i] = render_target_write_mask_slot(ctx, colors[i].target_slot) != 0
		                         ? VK_TRUE
		                         : VK_FALSE;
	}
	if constexpr (Publica) {
	// (F5 pase 2, =3/=1; renderer/dsSombrasNativas.inc) Un draw de un cubo de sombras marcado: su estado, para el dibujo
	// nativo de esa cascada (el viewport 0: la capa la elige DB_DEPTH_VIEW, no un indice de viewport).
	if (const uint32_t pass = DsNativoSombras::g_nat_dyn_target.load(std::memory_order_relaxed); pass < 4u) {
		auto&       d = DsNativoSombras::g_nat_dyn_pass[pass];
		const auto& v = out.viewports[0];
		const auto& c = out.scissors[0];
		d.vp[0] = v.x, d.vp[1] = v.y, d.vp[2] = v.width, d.vp[3] = v.height, d.vp[4] = v.minDepth, d.vp[5] = v.maxDepth;
		d.sc[0] = c.offset.x, d.sc[1] = c.offset.y;
		d.sc[2] = static_cast<int32_t>(c.extent.width), d.sc[3] = static_cast<int32_t>(c.extent.height);
		d.depth_test    = out.depth_test;
		d.depth_write   = out.depth_write;
		d.depth_compare = static_cast<uint32_t>(out.depth_compare);
		d.bias_enable   = out.depth_bias_enable;
		d.bias_constant = out.bias_constant, d.bias_clamp = out.bias_clamp, d.bias_slope = out.bias_slope;
		DsNativoSombras::g_nat_dyn_mask.fetch_or(1u << pass, std::memory_order_release);
	}
	// (RENDER-NATIVO F2b, KYTY_RN_SOMBRAS; native/rn/rn-sombras.h) Lo mismo para la cascada que rn-sombras sigue ahora: lo
	// leen los hilos del juego al grabar su lista de Vulkan (del fotograma anterior: es estable por cascada).
	if (const uint32_t c = RnSombras::g_dyn_target.load(std::memory_order_relaxed); c < 4u) {
		const auto& v = out.viewports[0];
		const auto& s = out.scissors[0];
		const float   vp[6] {v.x, v.y, v.width, v.height, v.minDepth, v.maxDepth};
		const int32_t sc[4] {s.offset.x, s.offset.y, static_cast<int32_t>(s.extent.width), static_cast<int32_t>(s.extent.height)};
		// (12-07n) crudos de modo y POLY_OFFSET (la base para mezclar los registros sueltos de cada draw nativo)
		const uint32_t raw_modo = (mode.cull_front ? 1u : 0u) | (mode.cull_back ? 2u : 0u) | (mode.face ? 4u : 0u) |
		                          (mode.poly_offset_front_enable ? 1u << 11u : 0u) | (mode.poly_offset_back_enable ? 1u << 12u : 0u);
		const uint32_t raw_pof[6] {static_cast<uint32_t>(static_cast<uint8_t>(poly_offset.neg_num_db_bits)) | (poly_offset.db_is_float_fmt ? 1u << 8u : 0u),
		                           std::bit_cast<uint32_t>(poly_offset.clamp), std::bit_cast<uint32_t>(poly_offset.front_scale),
		                           std::bit_cast<uint32_t>(poly_offset.front_offset), std::bit_cast<uint32_t>(poly_offset.back_scale),
		                           std::bit_cast<uint32_t>(poly_offset.back_offset)};
		RnSombras::PublicarDyn(c, vp, sc, out.depth_test, out.depth_write, static_cast<uint32_t>(out.depth_compare),
		                       out.depth_bias_enable, out.bias_constant, out.bias_clamp, out.bias_slope,
		                       ctx.GetClipControl().IsZClipEnabled() ? 1u : 0u, raw_modo, raw_pof);
		{ // (12-07l) diagnostico del sesgo: draws del emulador de la cascada sin recorte en Z (PA_CL_CLIP_CNTL ZCLIP_*_DISABLE:
		  // el pipeline nativo SI recorta) y cambios de sesgo entre draws seguidos (el nativo usa la base heredada)
			const auto& cc = ctx.GetClipControl();
			RnSombras::g_diag_draws[c].fetch_add(1, std::memory_order_relaxed);
			if (!cc.IsZClipEnabled()) RnSombras::g_diag_sin_zclip[c].fetch_add(1, std::memory_order_relaxed);
			if (cc.clip_disable) RnSombras::g_diag_sin_clip[c].fetch_add(1, std::memory_order_relaxed);
			const uint64_t b = (uint64_t {std::bit_cast<uint32_t>(out.bias_constant)} << 32u) ^ std::bit_cast<uint32_t>(out.bias_slope) ^
			                   (uint64_t {out.depth_bias_enable} << 63u);
			if (RnSombras::g_diag_bias_ult[c].exchange(b, std::memory_order_relaxed) != b) RnSombras::g_diag_bias_cambios[c].fetch_add(1, std::memory_order_relaxed);
		}
		if (RnSombras::RasDrawOn()) // (12-07c) el estado heredado: el del primer draw tras el punto de inicio
			RnSombras::PublicarDynPrimero(c, (mode.cull_front ? uint32_t {VK_CULL_MODE_FRONT_BIT} : 0u) | (mode.cull_back ? uint32_t {VK_CULL_MODE_BACK_BIT} : 0u),
			                              mode.face ? uint32_t {VK_FRONT_FACE_CLOCKWISE} : uint32_t {VK_FRONT_FACE_COUNTER_CLOCKWISE},
			                              out.depth_bias_enable, out.bias_constant, out.bias_clamp, out.bias_slope, raw_modo, raw_pof);
	}
	// (RENDER-NATIVO F3b, KYTY_RN_PREPASO; native/rn/rn-prepaso.h) Lo mismo para la profundidad previa en curso, por variante
	// (la clave de DB_DEPTH_CONTROL / PA_SU_SC_MODE_CNTL que decide este estado: la misma que calcula el hilo del juego).
	if constexpr (requires { ctx.GetDepthControl(); ctx.GetModeControl(); }) // (la variante LocalDrawRecording no los tiene: ahi no aplica)
	if (const uint32_t s = RnPrepaso::g_dyn_target.load(std::memory_order_relaxed); s < RnPrepaso::Slots) {
		const auto&    dc = ctx.GetDepthControl();
		const auto&    mc = ctx.GetModeControl();
		const auto&    v  = out.viewports[0];
		const auto&    c  = out.scissors[0];
		RnPrepaso::Dyn d {};
		d.vp[0] = v.x, d.vp[1] = v.y, d.vp[2] = v.width, d.vp[3] = v.height, d.vp[4] = v.minDepth, d.vp[5] = v.maxDepth;
		d.sc[0] = c.offset.x, d.sc[1] = c.offset.y;
		d.sc[2] = static_cast<int32_t>(c.extent.width), d.sc[3] = static_cast<int32_t>(c.extent.height);
		d.depth_test = out.depth_test, d.depth_write = out.depth_write, d.depth_compare = static_cast<uint32_t>(out.depth_compare);
		d.bias_enable = out.depth_bias_enable, d.bias_constant = out.bias_constant, d.bias_clamp = out.bias_clamp, d.bias_slope = out.bias_slope;
		d.cull = (mc.cull_front ? uint32_t {VK_CULL_MODE_FRONT_BIT} : 0u) | (mc.cull_back ? uint32_t {VK_CULL_MODE_BACK_BIT} : 0u);
		d.face = mc.face ? uint32_t {VK_FRONT_FACE_CLOCKWISE} : uint32_t {VK_FRONT_FACE_COUNTER_CLOCKWISE};
		RnPrepaso::PublicarDyn(s, RnPrepaso::Clave(dc.stencil_enable, dc.z_enable, dc.z_write_enable, dc.zfunc, mc.cull_front,
		                                           mc.cull_back, mc.face, mc.poly_offset_front_enable, mc.poly_offset_back_enable),
		                       d);
	}
	} // (Publica)
	return out;
}

// Records `state`. With `held` (what this command buffer holds: what an earlier call with `held` recorded, nothing
// else recorded dynamic state since), only the values that differ, and `held` becomes `state`. (Dynamic state stays
// set until it is set again; bit-equal floats only.)
template<typename Dispatch>
static void EmitGraphicsDynamicParams(vk::CommandBuffer vk_buffer, const ResolvedDynamicState& state,
                                      ResolvedDynamicState* held, const Dispatch& dispatch) {
	const auto same = [](const auto& a, const auto& b) { return std::memcmp(&a, &b, sizeof(a)) == 0; };
	const bool all  = held == nullptr;
	const auto count = state.viewport_count;
	if (all || held->viewport_count != count ||
	    std::memcmp(held->viewports.data(), state.viewports.data(), count * sizeof(vk::Viewport)) != 0)
		vk_buffer.setViewportWithCount(count, state.viewports.data(), dispatch);
	if (all || held->viewport_count != count ||
	    std::memcmp(held->scissors.data(), state.scissors.data(), count * sizeof(vk::Rect2D)) != 0)
		vk_buffer.setScissorWithCount(count, state.scissors.data(), dispatch);
	if (all || !same(held->line_width, state.line_width)) vk_buffer.setLineWidth(state.line_width, dispatch);
	if (all || !same(held->blend_constants, state.blend_constants))
		vk_buffer.setBlendConstants(state.blend_constants.data(), dispatch);
	if (all || held->depth_test != state.depth_test) vk_buffer.setDepthTestEnable(state.depth_test, dispatch);
	if (all || held->depth_write != state.depth_write) vk_buffer.setDepthWriteEnable(state.depth_write, dispatch);
	if (all || held->depth_compare != state.depth_compare) vk_buffer.setDepthCompareOp(state.depth_compare, dispatch);
	if (all || held->depth_bias_enable != state.depth_bias_enable)
		vk_buffer.setDepthBiasEnable(state.depth_bias_enable, dispatch);
	// (The bias and the stencil values are recorded only where they apply: the held ones are the last recorded.)
	if (state.depth_bias_enable &&
	    (all || !held->depth_bias_enable || !same(held->bias_constant, state.bias_constant) ||
	     !same(held->bias_clamp, state.bias_clamp) || !same(held->bias_slope, state.bias_slope)))
		vk_buffer.setDepthBias(state.bias_constant, state.bias_clamp, state.bias_slope, dispatch);
	if (state.stencil) {
		const bool known = !all && held->stencil;
		const auto face  = [&](vk::StencilFaceFlagBits bits, const PipelineStencilDynamicState& value,
		                      const PipelineStencilDynamicState& before) {
			if (!known || before.compareMask != value.compareMask)
				vk_buffer.setStencilCompareMask(bits, value.compareMask, dispatch);
			if (!known || before.writeMask != value.writeMask) vk_buffer.setStencilWriteMask(bits, value.writeMask, dispatch);
			if (!known || before.reference != value.reference) vk_buffer.setStencilReference(bits, value.reference, dispatch);
		};
		face(vk::StencilFaceFlagBits::eFront, state.stencil_front, all ? state.stencil_front : held->stencil_front);
		face(vk::StencilFaceFlagBits::eBack, state.stencil_back, all ? state.stencil_back : held->stencil_back);
	}
#if defined(__APPLE__)
	// MoltenVK has no VK_EXT_color_write_enable; the pipeline is created without the
	// eColorWriteEnableEXT dynamic state and relies on the static colorWriteMask instead.
#else
	if (state.color_count != 0 &&
	    (all || held->color_count != state.color_count ||
	     std::memcmp(held->color_write.data(), state.color_write.data(), state.color_count * sizeof(vk::Bool32)) != 0))
		vk_buffer.setColorWriteEnableEXT(state.color_count, state.color_write.data(), dispatch);
#endif
	if (held == nullptr) return;
	// What the buffer holds now: the values recorded, the earlier ones of what this state does not record.
	const auto before = *held;
	*held             = state;
	if (!state.depth_bias_enable) {
		held->bias_constant = before.bias_constant;
		held->bias_clamp    = before.bias_clamp;
		held->bias_slope    = before.bias_slope;
		// (The bias values are known only once a state with the bias enabled recorded them.)
		held->depth_bias_enable = VK_FALSE;
	}
	if (!state.stencil) {
		held->stencil       = before.stencil;
		held->stencil_front = before.stencil_front;
		held->stencil_back  = before.stencil_back;
	}
	if (state.color_count == 0) {
		held->color_count = before.color_count;
		held->color_write = before.color_write;
	}
}

template<typename Buffer, typename Color, typename Depth, typename Dispatch>
static void SetGraphicsDynamicParamsImpl(const Buffer& buffer, vk::CommandBuffer vk_buffer,
                                         bool indexed_viewports, const Color* colors,
                                         uint32_t color_count, const Depth& depth,
                                         const Dispatch& dispatch) {
	KYTY_PROFILER_FUNCTION();
	EmitGraphicsDynamicParams(vk_buffer, ResolveGraphicsDynamicParams(buffer, indexed_viewports, colors, color_count, depth),
	                          nullptr, dispatch);
}

static bool UsesIndexedViewports(const ShaderVertexInputInfo& input) {
	const auto& outputs = input.stage.program->info.outputs;
	return std::any_of(outputs.begin(), outputs.end(), [](const auto& output) {
		return output.kind == ShaderRecompiler::IR::StageOutputKind::ViewportIndex;
	});
}

void RenderExecutor::CommitGraphicsState(CommandBuffer& buffer, const ShaderVertexInputInfo& input,
                                         const RenderColorInfo* colors, uint32_t color_count,
                                         const RenderDepthInfo& depth, vk::Pipeline pipeline,
                                         vk::ImageAspectFlags feedback_aspects) {
	const auto vk_buffer = buffer.Handle();
	// The direct path binds the pipeline, the dynamic state and (just before, in
	// CommitIndexBuffer) the index buffer: a native XPR draw after it must bind its own again.
	buffer.InvalidateGraphicsState();
	SetGraphicsDynamicParamsImpl(buffer, vk_buffer, UsesIndexedViewports(input), colors,
	                             color_count, depth, VULKAN_HPP_DEFAULT_DISPATCHER);
	if (m_context.GetGraphics().attachment_feedback_loop_enabled) {
		vk_buffer.setAttachmentFeedbackLoopEnableEXT(feedback_aspects);
	}
	vk_buffer.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline);
}

#ifdef KYTY_LOCAL_VULKAN_RECORDING
namespace LocalDrawRecording {
static void Replay(std::span<const LocalVulkanRecording::Segment> segments,
                   const vk::detail::DispatchLoaderDynamic& dispatch) {
    const auto& draw = *static_cast<const Draw*>(segments[0].data);
    const auto command = draw.command;
    const auto vertex_count = static_cast<uint32_t>(segments[1].size / sizeof(vk::Buffer));
    if (vertex_count)
        command.bindVertexBuffers(0, vertex_count,
            static_cast<const vk::Buffer*>(segments[1].data),
            static_cast<const vk::DeviceSize*>(segments[2].data), dispatch);
    if (draw.index_buffer)
        command.bindIndexBuffer(draw.index_buffer, draw.index_offset, draw.index_type, dispatch);

    // Reuse is valid only within the same recording generation and pipeline.
    // The queue invalidates the generation on command-buffer lifetime APIs and
    // raw dynamic-state/pipeline commands. Padding differences only cause a miss.
    struct Cache {
        uint64_t epoch = UINT64_MAX;
        vk::CommandBuffer command;
        vk::Pipeline pipeline;
        DynamicState state;
    };
    static thread_local Cache cache;
    const auto epoch = LocalVulkanRecording::StateEpoch();
    const bool reuse = epoch != UINT64_MAX && cache.epoch == epoch &&
        cache.command == command && cache.pipeline == draw.pipeline &&
        std::memcmp(&cache.state, &draw.state, sizeof(DynamicState)) == 0;
    if (!reuse) {
        const auto& state = draw.state;
        SetGraphicsDynamicParamsImpl(state.buffer, command, state.indexed_viewports,
                                      state.colors, state.color_count, state.depth, dispatch);
        if (state.feedback_enabled)
            command.setAttachmentFeedbackLoopEnableEXT(state.feedback_aspects, dispatch);
        command.bindPipeline(vk::PipelineBindPoint::eGraphics, draw.pipeline, dispatch);
        cache = {epoch, command, draw.pipeline, state};
    }

    const auto* commands = static_cast<const vk::DrawIndexedIndirectCommand*>(segments[3].data);
    for (size_t i = 0; i < segments[3].size / sizeof(*commands); ++i) {
        const auto& item = commands[i];
        if (draw.indexed)
            command.drawIndexed(item.indexCount, item.instanceCount, item.firstIndex,
                                item.vertexOffset, item.firstInstance, dispatch);
        else command.draw(item.indexCount, item.instanceCount, item.firstIndex,
                          item.firstInstance, dispatch);
    }
}
void Record(const Draw& draw, std::span<const vk::Buffer> vertex_buffers,
            std::span<const vk::DeviceSize> vertex_offsets,
            std::span<const vk::DrawIndexedIndirectCommand> commands) {
    static_assert(std::is_trivially_copyable_v<Draw>);
    EXIT_IF(vertex_buffers.size() != vertex_offsets.size());
    for (auto buffer : vertex_buffers) EXIT_IF(!buffer);
    const LocalVulkanRecording::Segment segments[] {
        {&draw, sizeof(draw)}, {vertex_buffers.data(), vertex_buffers.size_bytes()},
        {vertex_offsets.data(), vertex_offsets.size_bytes()},
        {commands.data(), commands.size_bytes()}
    };
    // (tej-coser, KYTY_TEJ=3) La sonda ve los draws de la ruta de paquetes como vkCmdDraw/vkCmdDrawIndexed directos
    // (Replay los llama con el dispatcher original, que la sonda no ve): mismos Id y escalares que el generador.
    if (TejCoser::t_on)
        for (const auto& item : commands) {
            if (draw.indexed)
                TejCoser::Call(TejCoser::Id("vkCmdDrawIndexed"), TejCoser::CDraw,
                    {static_cast<uint64_t>(item.indexCount), static_cast<uint64_t>(item.instanceCount),
                     static_cast<uint64_t>(item.firstIndex), static_cast<uint64_t>(item.vertexOffset),
                     static_cast<uint64_t>(item.firstInstance)});
            else
                TejCoser::Call(TejCoser::Id("vkCmdDraw"), TejCoser::CDraw,
                    {static_cast<uint64_t>(item.indexCount), static_cast<uint64_t>(item.instanceCount),
                     static_cast<uint64_t>(item.firstIndex), static_cast<uint64_t>(item.firstInstance)});
        }
    // (tej-repro, KYTY_TEJ=3) Replay solo graba por el dispatcher que recibe: reproducible en sombra.
    static const bool tej_allowed = (LocalVulkanRecording::TejAllow(Replay), true);
    (void)tej_allowed;
    if (!LocalVulkanRecording::EnqueuePacket(Replay, segments))
        LocalVulkanRecording::ReplayInline(Replay, segments);
}
static DynamicState Capture(const CommandBuffer& buffer, const ShaderVertexInputInfo& input,
                            const RenderColorInfo* colors, uint32_t color_count,
                            const RenderDepthInfo& depth, bool feedback,
                            vk::ImageAspectFlags aspects) {
    DynamicState state {};
    const auto& ctx = buffer.GetRegisters();
    state.buffer.registers = {ctx.GetScreenViewport(), ctx.GetClipControl(),
        ctx.GetScanModeControl(), ctx.GetModeControl(), ctx.GetPolyOffset(),
        ctx.GetBlendColor(), ctx.GetLineWidth(), ctx.GetRenderTargetMask(),
        ctx.GetShaderRegisters().m_cbShaderMask};
    const auto& limits = buffer.GetGraphics().GetPhysicalDeviceProperties().limits;
    state.buffer.graphics.properties.limits = {limits.maxFramebufferWidth, limits.maxFramebufferHeight,
        {limits.maxViewportDimensions[0], limits.maxViewportDimensions[1]}};
    state.color_count = color_count;
    for (uint32_t i = 0; i < color_count; ++i)
        state.colors[i] = {colors[i].Extent(), colors[i].target_slot, bool(colors[i].image_id)};
    state.depth.desc.info.extent = {depth.desc.info.extent.width, depth.desc.info.extent.height};
    state.depth.desc.view_info.format = depth.desc.view_info.format;
    state.depth.stencil_dynamic_front = depth.stencil_dynamic_front;
    state.depth.stencil_dynamic_back = depth.stencil_dynamic_back;
    state.depth.depth_compare_op = depth.depth_compare_op;
    state.depth.image_id = bool(depth.image_id);
    state.depth.depth_test_enable = depth.depth_test_enable;
    state.depth.depth_write_enable = depth.depth_write_enable;
    state.depth.stencil_test_enable = depth.stencil_test_enable;
    state.indexed_viewports = UsesIndexedViewports(input);
    state.feedback_enabled = feedback;
    state.feedback_aspects = aspects;
    return state;
}
} // namespace LocalDrawRecording
#endif

static bool DrawHasValidVertexShader(const HW::Shader& sh_ctx) {

	const auto& vs = sh_ctx.GetVs();
	return ShaderAddressValid(vs.es_regs.data_addr);
}

static bool PixelShaderHasDepthOrCoverageSideEffects(const HW::ShaderRegisters& sh_regs) {
	const auto& db = sh_regs.db_shader_control;
	return db.shader_kill_enable || db.shader_z_export_enable || db.shader_mask_export_enable ||
	       db.shader_dual_export_enable || db.shader_execute_on_noop;
}

RenderState RenderExecutor::AcquireRenderTargets(CommandBuffer& buffer, RenderColorInfo* colors,
                                                 uint32_t color_count, RenderDepthInfo& depth,
                                                 const std::optional<PreparedBindings>& pixel, MtUsosDraw* usos) {
	EXIT_IF(colors == nullptr || color_count > RENDER_COLOR_ATTACHMENTS_MAX);
	auto&       cache = m_context.GetTextureCache();
	RenderState state {};
	state.width                 = std::numeric_limits<uint32_t>::max();
	state.height                = std::numeric_limits<uint32_t>::max();
	state.num_layers            = std::numeric_limits<uint32_t>::max();
	state.num_color_attachments = color_count;
	uint32_t attachment_samples = 0;
	for (uint32_t i = 0; i < color_count; i++) {
		auto& target = colors[i];
		EXIT_IF(!target.image_id);
		const auto old_image = cache.m_slot_images.try_get(target.image_id);
		if (old_image == nullptr || (!old_image->registered && !old_image->info.data.Empty()) ||
		    old_image->binding.needs_rebind) {
			if (old_image != nullptr) {
				old_image->binding = {};
			}
			// (Asked again as at first: the lookup moved the view into the image it found then, a larger one.)
			target.desc.view_info.base_level = target.guest_mip_level;
			target.desc.view_info.base_layer = target.guest_array_layer;
			target.image_id                  = cache.FindImage(target.desc);
			BindRenderTarget(target.image_id);
		}
		const auto image_view = cache.FindRenderTarget(target.image_id, target.desc);
		auto&      image      = cache.GetImage(target.image_id);
		NativeRender::NoteTarget(target.image_id.index, target.image_id.generation, target.desc.view_info.base_level,
		                         target.desc.view_info.base_layer, false); // (f5b: a verified pass's target)
		SetVulkanObjectNameF(m_context.GetGraphics().device, image.backing.image,
		                     "Kyty.MRT{}.Image[guest=0x{:016x} size=0x{:x} format={}]",
		                     target.target_slot, image.info.data.address, image.info.data.size,
		                     static_cast<uint32_t>(image.info.pixel_format));
		SetVulkanObjectNameF(m_context.GetGraphics().device, image_view,
		                     "Kyty.MRT{}.View[guest=0x{:016x} mip={} layer={}+{}]",
		                     target.target_slot, image.info.data.address,
		                     target.desc.view_info.base_level, target.desc.view_info.base_layer,
		                     target.desc.view_info.layer_count);
		EXIT_IF(image.backing.samples != target.desc.info.samples || image_view == nullptr);
		if (attachment_samples == 0) {
			attachment_samples = target.desc.info.samples;
		} else if (attachment_samples != target.desc.info.samples) {
			EXIT("mixed color attachment sample counts are unsupported: %u and %u\n",
			     attachment_samples, target.desc.info.samples);
		}
		const auto& view   = target.desc.view_info;
		const auto  layout = image.binding.is_bound ? vk::ImageLayout::eGeneral
		                                            : vk::ImageLayout::eColorAttachmentOptimal;
		image.binding.attachment_layout = layout;
		image.binding.attachment_access =
		    vk::AccessFlagBits2::eColorAttachmentRead | vk::AccessFlagBits2::eColorAttachmentWrite;
		if (usos != nullptr) // (mt materializa: el uso real para I-b, antes de su Transit)
			usos->Apunta(target.image_id, ImageSubresourceRange {view.base_level, view.level_count, view.base_layer,
			                                                    view.layer_count},
			             layout, image.binding.attachment_access, false);
		image.Transit(layout, image.binding.attachment_access,
		              ImageSubresourceRange {view.base_level, view.level_count, view.base_layer,
		                                     view.layer_count},
		              buffer.Handle());
		const auto extent       = target.Extent();
		state.width             = std::min(state.width, extent.width);
		state.height            = std::min(state.height, extent.height);
		state.num_layers        = std::min(state.num_layers, view.layer_count);
		auto& attachment        = state.color_attachments[i];
		attachment.image_view   = image_view;
		attachment.image_layout = layout;
	}
	if (depth.image_id) {
		const auto owner = cache.m_slot_images.try_get(depth.image_id);
		if (owner == nullptr || !owner->registered || owner->binding.needs_rebind) {
			EXIT("depth target changed after render-state discovery\n");
		}
		const auto  image_view = cache.FindDepthTarget(depth.image_id, depth.desc);
		NativeRender::NoteTarget(depth.image_id.index, depth.image_id.generation, depth.desc.view_info.base_level,
		                         depth.desc.view_info.base_layer, true); // (f5b: a verified pass's target)
		const auto& metadata   = depth.desc.info.metadata;
		const Spec::ClearOriginScope clear_origin(2); // (spec5)
		if (metadata.kind == ImageMetadataKind::Htile && depth.depth_clear_enable &&
		    !cache.ClearMeta(metadata.range.address)) {
			EXIT("failed to acquire HTile metadata for a depth clear\n");
		}
		uint32_t   htile_fill       = 0;
		bool       htile_fill_known = false;
		const bool meta_cleared =
		    metadata.kind == ImageMetadataKind::Htile &&
		    cache.IsMetaCleared(metadata.range.address, depth.desc.view_info.base_layer,
		                        &htile_fill, &htile_fill_known);
		const bool stencil_compressed = depth.desc.info.metadata.stencil_compressed;
		const bool depth_uniform =
		    meta_cleared && htile_fill_known && !htile_fill_clears_depth(htile_fill) &&
		    htile_fill_depth_uniform(htile_fill, stencil_compressed);
		const bool depth_meta_clear =
		    meta_cleared &&
		    (!htile_fill_known || htile_fill_clears_depth(htile_fill) || depth_uniform);
		depth.stencil_meta_clear_enable = meta_cleared && htile_fill_known && stencil_compressed &&
		                                  htile_fill_clears_stencil(htile_fill);
		if (depth_uniform) {
			depth.depth_clear_value = htile_fill_depth_value(htile_fill, stencil_compressed);
		}
		depth.depth_load_clear_enable = depth.depth_clear_enable || depth_meta_clear;
		if (meta_cleared &&
		    !cache.TouchMeta(metadata.range.address, depth.desc.view_info.base_layer, false)) {
			EXIT("failed to consume HTile clear state\n");
		}
		auto& image = cache.GetImage(depth.image_id);
		SetVulkanObjectNameF(m_context.GetGraphics().device, image.backing.image,
		                     "Kyty.DepthTarget.Image[guest=0x{:016x} size=0x{:x} format={}]",
		                     image.info.data.address, image.info.data.size,
		                     static_cast<uint32_t>(image.info.pixel_format));
		SetVulkanObjectNameF(m_context.GetGraphics().device, image_view,
		                     "Kyty.DepthTarget.View[guest=0x{:016x} layer={}+{}]",
		                     image.info.data.address, depth.desc.view_info.base_layer,
		                     depth.desc.view_info.layer_count);
		EXIT_IF(image_view == nullptr || image.backing.samples != depth.desc.info.samples);
		if (attachment_samples == 0) {
			attachment_samples = depth.desc.info.samples;
		} else if (attachment_samples != depth.desc.info.samples) {
			EXIT("mixed color/depth sample counts are unsupported: %u and %u\n", attachment_samples,
			     depth.desc.info.samples);
		}
		const bool feedback = depth.depth_write_enable && pixel &&
		    std::ranges::any_of(pixel->images, [&](const TextureBinding& binding) {
			    if (binding.image_id != depth.image_id ||
			        binding.desc.type != TextureCache::BindingType::Texture) {
				    return false;
			    }
			    const auto native =
			        std::ranges::find(image.views, binding.image_view, &CachedImageView::view);
			    EXIT_IF(native == image.views.end());
			    const auto& sampled = native->info;
			    const auto& target = depth.desc.view_info;
			    return (sampled.aspect & vk::ImageAspectFlagBits::eDepth) &&
			           ImageRangeOverlaps(sampled.base_level, sampled.level_count,
			                              target.base_level, target.level_count) &&
			           ImageRangeOverlaps(sampled.base_layer, sampled.layer_count,
			                              target.base_layer, target.layer_count);
		    });
		if (feedback && !m_context.GetGraphics().attachment_feedback_loop_enabled) {
			EXIT("depth attachment feedback loop is not supported by the host\n");
		}
		auto layout = feedback ? vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT
		                       : depth_attachment_layout(depth);
		auto writable = depth.AttachmentWriteAspects() & vk::ImageAspectFlagBits::eStencil;
		if (depth.depth_write_enable) {
			writable |= vk::ImageAspectFlagBits::eDepth;
		} else if (depth.depth_load_clear_enable && DepthClearStoreFix()) {
			// (KYTY_SPOT_FIX6: the load clear writes the depth; a read-only layout stored nothing, depthRenderTarget.h.)
			writable |= vk::ImageAspectFlagBits::eDepth;
			static std::atomic<uint32_t> cleared {0};
			const uint32_t               n = cleared.fetch_add(1, std::memory_order_relaxed) + 1;
			if (n <= 4 || (n & (n - 1)) == 0) {
				std::printf("Depth clears: %u cleared by a draw that writes no depth, stored (was dropped; last 0x%llx "
				            "layer %u+%u %ux%u; KYTY_SPOT_FIX6=0: as before)\n",
				            n, static_cast<unsigned long long>(image.info.data.address), depth.desc.view_info.base_layer,
				            depth.desc.view_info.layer_count, depth.desc.info.extent.width, depth.desc.info.extent.height);
				std::fflush(stdout);
			}
		}
		// (SOMBRA-CAIDA, KYTY_SOMBRA_CAIDA=1, apagado por defecto: solo mide) Draws por fotograma en cada objetivo de
		// profundidad cuadrado >= 1024 (cascadas del sol / sombras de focos), por direccion y capa. Un fotograma en el que
		// uno cae a menos de la mitad de su media (o a 0) sale como [sombra-caida] con el flip y la hora: el siguiente
		// video con un parpadeo de sombra de un fotograma se cruza con esta linea.
		SombraCaidaDraw(image.info.data.address, depth.desc.view_info.base_layer, depth.desc.info.extent.width,
		                depth.desc.info.extent.height, depth.depth_clear_enable || depth_meta_clear);
		if (image.info.resources.layers >= 6) {
			ShadowPoolTrace::DepthBind(ShadowPoolTrace::Find(image.info.data.address, image.info.resources.layers,
			                                                 image.info.extent.width, image.info.extent.height),
			                           depth.desc.view_info.base_layer, depth.desc.view_info.layer_count,
			                           depth.depth_clear_enable, depth_meta_clear, depth.depth_write_enable);
		}
		const auto pixel_writable = feedback ? writable & ~vk::ImageAspectFlagBits::eDepth : writable;
		if (static_cast<bool>(image.binding.pixel_sampled_aspects & pixel_writable) ||
		    static_cast<bool>(image.binding.other_sampled_aspects & writable)) {
			layout = vk::ImageLayout::eGeneral;
		}
		// The attachment store writes even when guest depth/stencil tests do not.
		auto access = vk::AccessFlagBits2::eDepthStencilAttachmentRead |
		              vk::AccessFlagBits2::eDepthStencilAttachmentWrite;
		// A target shaders sampled in this layout keeps the shader reads in its access while no aspect they sample
		// is written as an attachment (no hazard between the two uses): draws alternating between them (the decal
		// pass: a stencil mark, then a decal sampling depth) need no barrier, nor a render pass break, each.
		if (const auto& current = image.backing.state;
		    image.backing.subresource_states.empty() && current.layout == layout &&
		    static_cast<bool>(current.access_mask & vk::AccessFlagBits2::eShaderRead) &&
		    !static_cast<bool>((image.binding.pixel_sampled_aspects | image.binding.other_sampled_aspects) & writable)) {
			access |= vk::AccessFlagBits2::eShaderRead;
		}
		image.binding.attachment_layout = layout;
		image.binding.attachment_access = access;
		const auto& view                = depth.desc.view_info;
		if (usos != nullptr) // (mt materializa: el uso real para I-b, antes de su Transit)
			usos->Apunta(depth.image_id, ImageSubresourceRange {view.base_level, view.level_count, view.base_layer,
			                                                   view.layer_count},
			             layout, access, true);
		image.Transit(layout, access,
		              ImageSubresourceRange {view.base_level, view.level_count, view.base_layer,
		                                     view.layer_count},
		              buffer.Handle());
		state.width               = std::min(state.width, depth.desc.info.extent.width);
		state.height              = std::min(state.height, depth.desc.info.extent.height);
		state.num_layers          = std::min(state.num_layers, view.layer_count);
		const auto aspects        = ImageViewOps::DepthAspectMask(depth.desc.view_info.format);
		auto&      attachment     = state.depth_stencil_attachment;
		attachment.image_view     = image_view;
		attachment.image_layout   = layout;
		attachment.clear_value[0] = std::bit_cast<uint32_t>(depth.depth_clear_value);
		attachment.clear_value[1] = depth.stencil_clear_value;
		attachment.has_depth      = static_cast<bool>(aspects & vk::ImageAspectFlagBits::eDepth);
		attachment.depth_clear    = depth.depth_load_clear_enable;
		attachment.has_stencil    = static_cast<bool>(aspects & vk::ImageAspectFlagBits::eStencil);
		attachment.stencil_clear  = depth.stencil_clear_enable || depth.stencil_meta_clear_enable;
	}
	if (color_count == 0 && !depth.image_id) {
		const auto& limits = buffer.GetGraphics().GetPhysicalDeviceProperties().limits;
		state.width        = limits.maxFramebufferWidth;
		state.height       = limits.maxFramebufferHeight;
	} else if (attachment_samples == 0 ||
	           vulkan_sample_count(attachment_samples) == vk::SampleCountFlagBits {}) {
		EXIT("render state has no valid attachments\n");
	}
	if (state.num_layers == std::numeric_limits<uint32_t>::max()) {
		state.num_layers = 1;
	}
	EXIT_IF(state.width == 0 || state.height == 0 || state.num_layers == 0 ||
	        state.width == std::numeric_limits<uint32_t>::max() ||
	        state.height == std::numeric_limits<uint32_t>::max());
	return state;
}

static bool DrawHasActivePixelShader(const CommandBuffer& buffer) {
	const auto& ctx              = buffer.GetRegisters();
	const auto& sh_regs          = ctx.GetShaderRegisters();
	const bool  has_color_output = (ctx.GetRenderTargetMask() & sh_regs.m_cbShaderMask) != 0;
	return ShaderAddressValid(buffer.GetShaders().GetPs().ps_regs.data_addr) &&
	       (has_color_output || PixelShaderHasDepthOrCoverageSideEffects(sh_regs));
}

enum class CbColorMode : uint8_t {
	Disable            = 0,
	Normal             = 1,
	EliminateFastClear = 2,
	Resolve            = 3,
	FmaskDecompress    = 5,
	DccDecompress      = 6,
};

static bool ConsumeMetadataColorOperation(const CommandBuffer& buffer) {
	const auto& ctx  = buffer.GetRegisters();
	const auto  mode = ctx.GetColorControl().mode;
	// These special modes run color-buffer metadata or decompression operations. The shader is a
	// vehicle for that operation, and its exported color must not be applied as a normal draw.
	// Kyty stores expanded Vulkan images rather than compressed guest surfaces, so no equivalent
	// hardware pass is emitted. Tracked DCC clear state is materialized on attachment bind;
	// future CMask/FMask support can consume its state through the same TextureCache path.
	return mode == static_cast<uint8_t>(CbColorMode::EliminateFastClear) ||
	       mode == static_cast<uint8_t>(CbColorMode::FmaskDecompress) ||
	       mode == static_cast<uint8_t>(CbColorMode::DccDecompress);
}

struct PreparedIndexBuffer {
	vk::Buffer     buffer = nullptr;
	vk::DeviceSize offset = 0;
	vk::IndexType  type   = vk::IndexType::eUint16;
};

struct VertexBufferRange {
	uint64_t                     base_address  = 0;
	uint64_t                     requested_end = 0;
	uint64_t                     acquired_end  = 0;
	std::pair<Buffer*, uint64_t> binding;

	[[nodiscard]] uint64_t RequestedSize() const { return requested_end - base_address; }
};

struct PreparedVertexBuffers {
	static constexpr uint32_t MaxBuffers = ShaderVertexInputInfo::RES_MAX;

	std::array<vk::Buffer, MaxBuffers>     buffers {};
	std::array<vk::DeviceSize, MaxBuffers> offsets {};
	uint32_t                               count = 0;
};

static PreparedVertexBuffers AcquireVertexBuffers(CommandBuffer&               buffer,
                                                  const ShaderVertexInputInfo& vs_input_info) {
	EXIT_IF(vs_input_info.buffers_num < 0 ||
	        vs_input_info.buffers_num > ShaderVertexInputInfo::RES_MAX);

	// (mt paso 5-1) Recogida, orden y union de rangos en rangosVertices.h (los usa tambien el traductor).
	std::array<RangoVertices, ShaderVertexInputInfo::RES_MAX> planned {};
	const uint32_t merged_count = PlanificaRangosVertices(vs_input_info, planned);
	std::array<VertexBufferRange, ShaderVertexInputInfo::RES_MAX> merged_ranges {};
	for (uint32_t i = 0; i < merged_count; i++) merged_ranges[i] = {planned[i].base_address, planned[i].requested_end};

	auto& cache = buffer.GetContext().GetBufferCache();
	for (uint32_t i = 0; i < merged_count; i++) {
		auto& range = merged_ranges[i];
		// PPSA20298
		const auto size =
		    Libs::LibKernel::Memory::ClampRangeSize(range.base_address, range.RequestedSize());
		if (size == 0) { // unmapped: its slots bind the null buffer (below)
			range.acquired_end = range.requested_end;
			range.binding      = {nullptr, 0};
			continue;
		}
		range.acquired_end = range.base_address + size;
		range.binding      = cache.ObtainBuffer(range.base_address, size, false);
		if (range.binding.first == nullptr && ::Libs::Graphics::Mt::Prohibido::Activo()) continue; // (mt §24, pg5: ObtainBuffer pidio grabar)
		SetVulkanObjectNameF(
		    buffer.GetContext().GetGraphics().device, range.binding.first->Handle(),
		    "Kyty.VertexBufferRange[guest=0x{:016x} size=0x{:x}]", range.base_address, size);
	}

	// Rebuild slot bindings, offsetting non-empty slots into their acquired merged range.
	PreparedVertexBuffers prepared;
	prepared.count         = static_cast<uint32_t>(vs_input_info.buffers_num);
	vk::Buffer null_buffer = nullptr;
	for (int i = 0; i < vs_input_info.buffers_num; i++) {
		const auto& vertex = vs_input_info.buffers[i];
		const auto  size   = VertexBufferDescriptorSize(vertex, vs_input_info);
		if (size == 0) {
			if (null_buffer == nullptr) {
				null_buffer = cache.GetBuffer(NULL_BUFFER_ID).Handle();
			}
			prepared.buffers[i] = null_buffer;
			prepared.offsets[i] = 0;
			continue;
		}

		const auto range = std::find_if(merged_ranges.begin(), merged_ranges.begin() + merged_count,
		                                [&](const VertexBufferRange& value) {
			                                return vertex.addr >= value.base_address &&
			                                       vertex.addr < value.acquired_end;
		                                });
		if (range == merged_ranges.begin() + merged_count) {
			EXIT("vertex buffer address is outside the acquired range: addr=0x%016" PRIx64 "\n",
			     vertex.addr);
		}
		if (range->binding.first == nullptr) {
			if (null_buffer == nullptr) {
				null_buffer = cache.GetBuffer(NULL_BUFFER_ID).Handle();
			}
			prepared.buffers[i] = null_buffer;
			prepared.offsets[i] = 0;
			continue;
		}

		prepared.buffers[i] = range->binding.first->Handle();
		prepared.offsets[i] = range->binding.second + vertex.addr - range->base_address;
		SetVulkanObjectNameF(
		    buffer.GetContext().GetGraphics().device, prepared.buffers[i],
		    "Kyty.VertexBuffer[slot={} guest=0x{:016x} size=0x{:x} stride={} records={}]", i,
		    vertex.addr, size, vertex.stride, vertex.num_records);
	}

	return prepared;
}

static void SetDrawDebugPhase(CommandBuffer& buffer, uint64_t submit_id, const DrawCallInfo& draw,
                              uint32_t phase) {
	buffer.SetDebugInfo(static_cast<uint32_t>(draw.debug_op), submit_id, phase, draw.index_count, 0,
	                    draw.instance_count, draw.first_instance);
}

// (GetDrawTopology / ResolvePrimitiveRestart: en topologiaDraw.h, mt paso 5-1b)

bool RenderExecutor::PrepareDrawRenderState(CommandBuffer& buffer, const DrawCallInfo& draw,
                                            uint32_t            render_target_slice_offset,
                                            bool log_setup_phases, DrawRenderState& state) {
	auto& ctx = buffer.GetRegisters();

	if (ResolveColorTargets(buffer, render_target_slice_offset)) {
		return false;
	}
	if (log_setup_phases) {
		LogDrawPhase(draw.name, "ResolveRenderColorTarget");
	}
	for (uint32_t slot = 0; slot < RENDER_COLOR_ATTACHMENTS_MAX; slot++) {
		if (slot == 0 || (render_target_mask_slot(ctx.GetRenderTargetMask(), slot) != 0 &&
		                  ctx.GetRenderTarget(slot).base.addr != 0)) {
			ResolveRenderColorTarget(buffer, state.color_info[state.color_count],
			                         render_target_slice_offset, slot);
			if (state.color_info[state.color_count].image_id) {
				state.color_count++;
			}
		}
	}
	if (log_setup_phases) {
		LogDrawPhase(draw.name, "ResolveRenderDepthTarget");
	}
	ResolveRenderDepthTarget(buffer, state.depth_info);

	state.ps_active       = DrawHasActivePixelShader(buffer);
	if (state.color_count == 0 && !state.depth_info.image_id && !state.ps_active) {
		LogFramebufferSkip(draw.name, state.color_info[0], state.depth_info, buffer,
		                   draw.index_count, 0);
		return false;
	}

	return true;
}

// False when a program's resource tables did not evaluate: the draw is skipped.
static bool RefreshShaders(CommandBuffer& buffer, const DrawCallInfo& draw, bool log_phases,
                           DrawRenderState& state) {
	auto& ctx    = buffer.GetRegisters();
	auto& sh_ctx = buffer.GetShaders();

	const auto& vertex_shader_info = sh_ctx.GetVs();
	const auto& pixel_shader_info  = sh_ctx.GetPs();
	const auto& shader_regs        = ctx.GetShaderRegisters();

	state.programs      = {};
	ResetNativeStageInput(state.ps_input_info);
	std::array<Prospero::ColorComponentMapping, RENDER_COLOR_ATTACHMENTS_MAX>
	    target_export_mapping {};
	for (uint32_t i = 0; i < state.color_count; i++) {
		target_export_mapping[state.color_info[i].target_slot] = state.color_info[i].export_mapping;
	}
	auto& pipeline_cache = buffer.GetContext().GetPipelineCache();
	if (log_phases) {
		LogDrawPhase(draw.name, "GetGraphicsPrograms");
	}
	(void)PipelineCache::TakeMaterializationFailure();
	state.programs = pipeline_cache.GetGraphicsPrograms(
	    vertex_shader_info, pixel_shader_info, shader_regs, ctx, buffer.GetUserConfig(),
	    target_export_mapping, state.ps_active, state.vs_input_info, state.ps_input_info);
	if (state.ps_active && state.ps_input_info.ps_alpha_to_mask != 0u) {
		ShaderAlphaToMaskNoteDraw();
	}
	return !PipelineCache::TakeMaterializationFailure();
}

static PreparedIndexBuffer PrepareIndexBuffer(CommandBuffer&               buffer,
                                              const DrawIndexBufferSource& source) {
	PreparedIndexBuffer prepared;
	if (source.size == 0) {
		return prepared;
	}
	prepared.type = source.type;
	if (source.host_data != nullptr) {
		auto& stream = buffer.GetContext().GetBufferCache().GetUtilityBuffer(MemoryUsage::Stream);
		prepared.offset = stream.Copy(source.host_data, source.size, 16);
		if (::Libs::Graphics::Mt::Prohibido::Activo()) return prepared; // (mt §24, pg4: Copy pidio grabar y dio 0; el valor no se usa)
		prepared.buffer = stream.Handle();
	} else {
		auto [buffer_ptr, offset] =
		    buffer.GetContext().GetBufferCache().ObtainBuffer(source.address, source.size, false);
		if (buffer_ptr == nullptr && ::Libs::Graphics::Mt::Prohibido::Activo()) return prepared; // (mt §24, pg5: ObtainBuffer pidio grabar)
		prepared.buffer = buffer_ptr->Handle();
		prepared.offset = offset;
	}
	if (source.host_data != nullptr) {
		SetVulkanObjectNameF(buffer.GetContext().GetGraphics().device, prepared.buffer,
		                     "Kyty.IndexBuffer[guest=transient size=0x{:x} type={}]", source.size,
		                     static_cast<uint32_t>(source.type));
	} else {
		SetVulkanObjectNameF(buffer.GetContext().GetGraphics().device, prepared.buffer,
		                     "Kyty.IndexBuffer[guest=0x{:016x} size=0x{:x} type={}]",
		                     source.address, source.size, static_cast<uint32_t>(source.type));
	}
	return prepared;
}

static void CommitVertexBuffers(vk::CommandBuffer            vk_buffer,
                                const PreparedVertexBuffers& prepared) {
	for (uint32_t i = 0; i < prepared.count; i++) {
		EXIT_IF(prepared.buffers[i] == nullptr);
	}
	if (prepared.count != 0) {
		vk_buffer.bindVertexBuffers(0, prepared.count, prepared.buffers.data(),
		                            prepared.offsets.data());
	}
}

static void CommitIndexBuffer(vk::CommandBuffer vk_buffer, const PreparedIndexBuffer& prepared) {
	if (prepared.buffer == nullptr) {
		return;
	}
	vk_buffer.bindIndexBuffer(prepared.buffer, prepared.offset, prepared.type);
}

static void LogDrawStateIfNeeded(const CommandBuffer& buffer, const DrawCallInfo& draw,
                                 const DrawRenderState& state, bool always_log,
                                 bool force_legacy_rect_log, uint32_t index_type_and_size,
                                 const void* index_addr) {
	if (!graphics_debug_dump_enabled()) {
		return;
	}

	if (!always_log && !force_legacy_rect_log) {
		return;
	}

	if (state.ps_active) {
		LogDrawTargetState(draw.name, state.color_info[0], state.depth_info, buffer,
		                   state.ps_input_info, draw.index_count, 0);
	}
	LogDrawInputState(buffer, state.color_info[0], state.vs_input_info, index_type_and_size,
	                  draw.index_count, index_addr);
}

static void EmitDrawPrimitives(const HW::UserConfig& ucfg, vk::CommandBuffer vk_buffer,
                               const ShaderVertexInputInfo& vs_input_info, const DrawCallInfo& draw,
                               const DrawEmitInfo& emit) {
	switch (ucfg.GetPrimType()) {
		case Prospero::PrimitiveType::kPointList:
		case Prospero::PrimitiveType::kLineList:
		case Prospero::PrimitiveType::kLineStrip:
		case Prospero::PrimitiveType::kTriList:
		case Prospero::PrimitiveType::kTriFan:
		case Prospero::PrimitiveType::kTriStrip:
		case Prospero::PrimitiveType::kRectList:
			if (emit.indexed) {
				vk_buffer.drawIndexed(draw.index_count, draw.instance_count, 0, emit.vertex_offset,
				                      emit.first_instance);
			} else {
				vk_buffer.draw(draw.index_count, draw.instance_count, emit.first_vertex,
				               emit.first_instance);
			}
			break;
		case Prospero::PrimitiveType::kRectListLegacy:
			if (emit.indexed) {
				EXIT("unknown primitive type: %u\n", static_cast<uint32_t>(ucfg.GetPrimType()));
			}
			// Sarah
			EXIT_NOT_IMPLEMENTED(!(draw.index_count == 3 && vs_input_info.buffers_num == 0));
			vk_buffer.draw(4, draw.instance_count, emit.first_vertex, emit.first_instance);
			break;
		case Prospero::PrimitiveType::kQuadListLegacy:
			EXIT_NOT_IMPLEMENTED((draw.index_count & 0x3u) != 0);
			for (uint32_t i = 0; i < draw.index_count; i += 4) {
				if (emit.indexed) {
					vk_buffer.drawIndexed(4, draw.instance_count, i, emit.vertex_offset,
					                      emit.first_instance);
				} else {
					vk_buffer.draw(4, draw.instance_count, i + emit.first_vertex,
					               emit.first_instance);
				}
			}
			break;
		default: EXIT("unknown primitive type: %u\n", static_cast<uint32_t>(ucfg.GetPrimType()));
	}
}

// Live `capture`: the draw's shaders, targets, textures and fixed-function state.
static void CaptureFrameDraw(CommandBuffer& buffer, const DrawCallInfo& draw,
                             const DrawRenderState& state, const PreparedBindings& vertex,
                             const std::optional<PreparedBindings>& pixel) {
	auto& call     = FrameCapture::g_call;
	call.prepared  = true;
	call.count     = draw.index_count;
	call.instances = draw.instance_count;
	if (state.vs_input_info.stage.program != nullptr) {
		call.vs = state.vs_input_info.stage.program->shader_hash;
	}
	if (state.ps_active && state.ps_input_info.stage.program != nullptr) {
		call.ps = state.ps_input_info.stage.program->shader_hash;
	}
	auto& shaders   = buffer.GetShaders();
	call.vs_address = shaders.GetVs().gs_regs.data_addr;
	call.ps_address = shaders.GetPs().ps_regs.data_addr;

	const auto& hw       = buffer.GetRegisters();
	const auto& screen   = hw.GetScreenViewport();
	const auto& viewport = screen.viewports[0];
	call.viewport[0]     = viewport.xscale;
	call.viewport[1]     = viewport.xoffset;
	call.viewport[2]     = viewport.yscale;
	call.viewport[3]     = viewport.yoffset;
	call.viewport[4]     = viewport.zscale;
	call.viewport[5]     = viewport.zoffset;
	call.scissor[0]      = screen.screen_scissor_left;
	call.scissor[1]      = screen.screen_scissor_top;
	call.scissor[2]      = screen.screen_scissor_right;
	call.scissor[3]      = screen.screen_scissor_bottom;
	call.target_mask     = hw.GetRenderTargetMask();
	call.blend_mask      = 0;
	for (uint32_t slot = 0; slot < 8; ++slot) {
		if (hw.GetBlendControl(slot).enable) call.blend_mask |= 1u << slot;
	}
	const auto& blend0 = hw.GetBlendControl(0);
	call.blend0        = blend0.color_srcblend | (uint32_t {blend0.color_destblend} << 8u) |
	              (uint32_t {blend0.color_comb_fcn} << 16u);
	const auto& depth = hw.GetDepthControl();
	call.z_enable     = depth.z_enable ? 1 : 0;
	call.z_write      = depth.z_write_enable ? 1 : 0;
	call.z_func       = depth.zfunc;

	for (uint32_t i = 0; i < state.color_count; ++i) {
		call.images.push_back(FrameCapture::FromInfo(state.color_info[i].desc.info,
		                                             FrameCapture::ColorTarget,
		                                             FrameCapture::StagePs, i));
	}
	if (state.depth_info.image_id) {
		call.images.push_back(FrameCapture::FromInfo(state.depth_info.desc.info,
		                                             FrameCapture::DepthTarget,
		                                             FrameCapture::StagePs, 0));
	}
	const auto textures = [&](const PreparedBindings& prepared, uint8_t stage) {
		const auto* program = prepared.runtime != nullptr ? prepared.runtime->program : nullptr;
		for (uint32_t i = 0; i < prepared.images.size(); ++i) {
			auto image = FrameCapture::FromInfo(prepared.images[i].desc.info, FrameCapture::Texture,
			                                    stage, i);
			if (program != nullptr && i < program->info.images.size()) {
				const auto& resource = program->info.images[i];
				image.storage =
				    resource.resource_class == ShaderRecompiler::IR::ImageResourceClass::Storage;
				image.written = resource.written ? 1 : 0;
			}
			call.images.push_back(image);
		}
	};
	textures(vertex, FrameCapture::StageVs);
	if (pixel) {
		textures(*pixel, FrameCapture::StagePs);
	}
	if (FrameCapture::WantsData(call.vs) || FrameCapture::WantsData(call.ps)) {
		const auto constants = [](const PreparedBindings& prepared, const std::string& stage) {
			if (prepared.runtime != nullptr) {
				FrameCapture::AddWords(stage + ".user", 0, prepared.runtime->resources.user_data);
				FrameCapture::AddWords(stage + ".srt", 0, prepared.runtime->resources.flattened_srt);
			}
			for (uint32_t i = 0; i < prepared.buffer_sources.size(); ++i) {
				FrameCapture::AddGuest(stage + ".buf" + std::to_string(i),
				                       prepared.buffer_sources[i].address,
				                       prepared.buffer_sources[i].size);
			}
		};
		constants(vertex, "vs");
		if (pixel) {
			constants(*pixel, "ps");
		}
	}
}

// KYTY_ASYNC_DRAW_PIPELINES=1: a draw whose pipeline no cache holds has it compiled on a worker
// (TryCreateGraphicsPipeline) instead of stopping the frame for the driver compile (100 ms to
// seconds on NVIDIA when a new area or effect appears). The draw waits at most
// KYTY_ASYNC_DRAW_WAIT_MS (default 3) and is skipped otherwise: the object shows up a few frames
// later instead of a stutter. Off by default.
static bool AsyncDrawPipelines() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_ASYNC_DRAW_PIPELINES");
		return value != nullptr && *value != '\0' && std::string_view(value) != "0";
	}();
	return enabled;
}
static std::chrono::microseconds AsyncDrawWait() {
	static const std::chrono::microseconds wait = [] {
		const char* value = std::getenv("KYTY_ASYNC_DRAW_WAIT_MS");
		const double ms   = value != nullptr && *value != '\0' ? std::atof(value) : 3.0;
		return std::chrono::microseconds(static_cast<int64_t>(std::clamp(ms, 0.0, 1000.0) * 1000.0));
	}();
	return wait;
}
// KYTY_ASYNC_DRAW_SYNC_SMALL=0: full-screen passes too go to the worker (default: they block).
static bool AsyncDrawSyncSmall() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_ASYNC_DRAW_SYNC_SMALL");
		return value == nullptr || std::string_view(value) != "0";
	}();
	return enabled;
}
static std::atomic<uint64_t> g_async_draws_skipped {0};
// KYTY_BIND_NOSPIN (ON by default since picos7; =0 turns it off): the render thread stops spinning on pipelines that are still compiling.
// Log 20261124-120220-003: in every frame with a pipeline on the worker (53 of 206 slow frames) the draw spent the
// whole KYTY_ASYNC_DRAW_WAIT_MS budget (async_draw_wait_us = 3000 in all of them) and still skipped draws
// (async_draw_skips 1-1069): a driver compile takes 100 ms or more, a 3 ms spin almost never sees it finish. That
// spin is timed inside draw.bindings (3 of its ~5 ms in those frames). With it on, once a wait ran out without the
// pipeline, no draw waits again until the last requested compile has finished (the same draws are skipped a frame or two,
// as they already were). The [bind] line: wait ms per frame, waits avoided and the ready-pipeline hit rate.
static bool BindNoSpin() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_BIND_NOSPIN");
		// (llegada-plana, KYTY_LLEGADA_PLANA=1, apagado por defecto) Lo enciende tambien: logs 20261203-094151 (Penetrador,
		// 70 fotogramas lentos con 168 ms de giro, casi todos los 3 ms enteros sin que acabe la compilacion) y
		// 105318 / 112607 (35 y 25 fotogramas). El draw ya se saltaba en esos fotogramas: solo se quita el giro.
		const char* plana = std::getenv("KYTY_LLEGADA_PLANA");
		const bool  by_plana = plana != nullptr && plana[0] == '1';
		// (picos7, log 20261207-190214-711, Boss Rush 12 CPUs) ENCENDIDO por defecto; KYTY_BIND_NOSPIN=0 lo apaga. Las
		// esperas agotadas (async_draw_wait_us=3000/3370) acabaron siempre con el draw saltado igual (async_draw_skips
		// 14-18): 3 ms de giro perdidos en fotogramas de 45-53 ms. Las esperas que si acabaron (334-905 us) siguen igual.
		const bool  off = value != nullptr && std::string_view(value) == "0";
		const bool  on  = by_plana || !off;
		std::printf("[bind] KYTY_BIND_NOSPIN=%s: %s%s\n", on ? "1" : "0",
		            on ? "ON (no spin on compiling pipelines)" : "off", by_plana ? " (por KYTY_LLEGADA_PLANA=1)" : "");
		return on;
	}();
	return enabled;
}
static bool                  g_bind_spin_blocked = false; // a wait ran out; cleared when nothing is pending
static uint64_t              g_bind_stat_frame = 0, g_bind_stat_frames = 0, g_bind_wait_us = 0, g_bind_avoided = 0;
static uint64_t              g_bind_tries = 0, g_bind_ready = 0;
static void BindStatsFrame(uint64_t frame) {
	if (frame == g_bind_stat_frame) return;
	g_bind_stat_frame = frame;
	if (++g_bind_stat_frames < 300) return;
	const double f = static_cast<double>(g_bind_stat_frames);
	std::printf("[bind] %s: espera de pipelines %.2f ms/frame, esperas evitadas %.1f/frame, pipeline listo %.1f%% (%llu de %llu)\n",
	            BindNoSpin() ? "NOSPIN" : "normal", static_cast<double>(g_bind_wait_us) / 1000.0 / f,
	            static_cast<double>(g_bind_avoided) / f,
	            g_bind_tries ? 100.0 * static_cast<double>(g_bind_ready) / static_cast<double>(g_bind_tries) : 100.0,
	            static_cast<unsigned long long>(g_bind_ready), static_cast<unsigned long long>(g_bind_tries));
	g_bind_stat_frames = g_bind_wait_us = g_bind_avoided = g_bind_tries = g_bind_ready = 0;
}

#include "graphics/host_gpu/renderer/rnEscena.inc" // (ESCENA NATIVA, KYTY_ESCENA_NATIVA=2/3: recetas, grabador, ANTES)

// (mt paso 5-1b) Los ganchos de observacion de una draw (grupo 1: FrameGen/SSR/sombras/sol RT/camara/agua), sacados sin
// cambios de ExecutePreparedDraw. El camino de siempre los llama aqui con el estado de la draw, en el mismo sitio que antes;
// el orquestador, en la materializacion, en el orden del juego y antes de ejecutar el segmento, con lo que capturo el
// traductor (programas y recursos ya comparados en M) y los ids ya materializados. Ninguna funcion de FrameGen cambia.
void ObservaDraw(const ObservacionDraw& o) {
	const uint32_t color_count = static_cast<uint32_t>(o.colors.size());
	if (o.vs->program != nullptr) FrameGen::NoteShader(o.vs->program->shader_hash, 'v');
	if (o.ps_active && o.ps->program != nullptr)
		FrameGen::NoteShader(o.ps->program->shader_hash, 'p');
	if (o.ps_active && o.ps->program != nullptr && FrameGen::RtWaterIsWaterPs(o.ps->program->shader_hash))
		FrameGen::RtWaterNoteNormalDraw(); // (KYTY_HWRT_WATER: a water draw the table path did not take: not captured)
	if (FrameGen::ContactShadowsWanted() && o.vs->program != nullptr) {
		const auto& info   = (*o.depth).desc.info;
		const bool  target = (*o.depth).image_id && color_count == 0 && info.resources.layers >= 4 &&
		                    info.extent.width == info.extent.height && info.extent.width >= 512;
		FrameGen::OnShadowDraw(o.vs->program->shader_hash, o.vs->resources.flattened_srt,
		                       target);
		// (KYTY_RT_SUN: a sun cascade's draw: its layer and light matrix)
		if (target && FrameGen::RtSunWanted())
			FrameGen::OnSunCascadeDraw(o.vs->program->shader_hash, o.vs->resources.flattened_srt,
			                           (*o.depth).desc.view_info.base_layer, info.data.address);
	}
	if (FrameGen::SsrWanted() && o.vs->program != nullptr) {
		// (KYTY_SSR, read only: the camera for its up direction, and the G-buffer draws' color targets.)
		const uint64_t vs_hash = o.vs->program->shader_hash;
		FrameGen::OnSsrDraw(vs_hash, o.vs->resources.flattened_srt);
		if (FrameGen::IsGbufferVertexShader(vs_hash) && color_count > 0) {
			std::array<FrameGen::SsrTarget, RENDER_COLOR_ATTACHMENTS_MAX> targets {};
			uint32_t                                                     n = 0;
			for (uint32_t i = 0; i < color_count && i < RENDER_COLOR_ATTACHMENTS_MAX; ++i) {
				const auto& color = o.colors[i];
				auto&       t     = targets[n++];
				const auto  ext   = color.Extent();
				t.id      = color.image_id;
				t.address = color.desc.info.data.address;
				t.width   = ext.width;
				t.height  = ext.height;
				t.view    = color.desc.view_info;
			}
			FrameGen::OnSsrGbuffer(vs_hash,
			                       o.ps_active && o.ps->program != nullptr
			                           ? o.ps->program->shader_hash
			                           : 0,
			                       std::span<const FrameGen::SsrTarget>(targets.data(), n));
		}
	}
	if (HwScene::Active() && o.vs->program != nullptr) // (KYTY_HWRT: the camera)
		HwScene::NoteCamera(o.vs->program->shader_hash, o.vs->resources.flattened_srt);
	if (FrameGen::Capturing() && o.vs->program != nullptr) {
		FrameGen::OnDraw(o.vs->program->shader_hash,
		                 o.vs->resources.flattened_srt);
	}
}

// (mt materializa, docs §23) La primera mitad de ExecutePreparedDraw, sin cambiar la logica (tests/MaterializaSplitCheck.py): termina cuando la draw
// no se graba (m.termina con el resultado de ExecutePreparedDraw); si no, deja en m lo que GrabaDraw usa.
struct DrawMaterializada {
	bool                                                     termina   = false;
	bool                                                     resultado = true;
	bool                                                     mesh_active = false;
	uint32_t                                                 mesh_groups = 0;
	std::optional<NativePreparationScratch<RenderExecutor::GraphicsBindings>> binding_storage;
	PipelineCache::Pipeline*                                 pipeline = nullptr;
	PreparedVertexBuffers                                    vertex_bindings;
	PreparedIndexBuffer                                      index_binding;
	std::pair<Buffer*, uint64_t>                             gpu_args {};
	RenderState                                              rendering {};
	int                                                      flip_slot   = -1;
	bool                                                     record_draw = false;
	void Termina(bool r) {
		termina   = true;
		resultado = r;
	}
};

bool RenderExecutor::ExecutePreparedDraw(uint64_t submit_id, CommandBuffer& buffer,
                                         const DrawCallInfo& draw, DrawRenderState& state,
                                         vk::PrimitiveTopology topology, const DrawEmitInfo& emit,
                                         const DrawIndexBufferSource& index_source,
                                         bool primitive_restart_enable, bool log_pipeline_phase,
                                         bool set_bind_debug, bool set_auto_debug) {
	LiveCounters::ScopedUs timed(LiveCounters::DrawUs);
	DrawMaterializada      m;
	MaterializaDraw(submit_id, buffer, draw, state, topology, emit, index_source, primitive_restart_enable,
	                log_pipeline_phase, set_bind_debug, set_auto_debug, m, nullptr);
	if (m.termina) {
		return m.resultado;
	}
	// (mt 3c-b, docs §31) Draw de un segmento de T: sin GrabaDraw; los ganchos de despues de la draw, en su sitio. Lo que // [MT-EJECUTA]
	// solo la serie graba (flip, direct_run, escrituras de shader, verify/store de NativeXpr) la graba igual (violacion). // [MT-EJECUTA]
	// (hito 6) La draw ya va en un secundario EJECUTADO (EjecutaSegmento en su primera draw): nunca se graba otra vez. Aqui, en su // [MT-EJECUTA]
	// sitio y con su estado real: el verificador (firma de T == firma de lo materializado), los Transit de texturas de // [MT-EJECUTA]
	// CommitBindings (anotan; la prevalidacion probo que no ponen barrera) y los ganchos de despues de la draw, en orden. // [MT-EJECUTA]
	if (Mt::Ejecuta::g_activo && Mt::Ejecuta::SaltaEjecutada(m.flip_slot >= 0 || !emit.direct_run.empty() || MtModosXpr() || // [MT-EJECUTA]
	                                                         HasShaderBufferWrites(state.vs_input_info.stage) || // [MT-EJECUTA]
	                                                         (state.ps_active && HasShaderBufferWrites(state.ps_input_info.stage)))) { // [MT-EJECUTA]
		auto& t = Mt::Ejecuta::t; // [MT-EJECUTA]
		if (t.con_firma) { // (KYTY_MT_VERIFICA=1: sin el, cero coste) [MT-EJECUTA]
			t.con_firma = false, ++t.c.verificadas; // [MT-EJECUTA]
			const auto fs = Mt::FirmaKyty::Firma(m.pipeline, m.vertex_bindings.count, m.vertex_bindings.buffers.data(), m.vertex_bindings.offsets.data(), // [MT-EJECUTA]
			                                     emit.indexed, m.index_binding.buffer, m.index_binding.offset, m.index_binding.type, m.rendering); // [MT-EJECUTA]
			if (const int parte = Mt::EjecutaSeg::Compara(t.firma, fs); parte >= 0 && t.c.diferencias++ == 0) // [MT-EJECUTA]
				std::snprintf(Mt::Ejecuta::g_primera_dif, sizeof Mt::Ejecuta::g_primera_dif, "draw %p, parte %s (T 0x%016llx serie 0x%016llx)", // [MT-EJECUTA]
				              static_cast<const void*>(t.paquete), Mt::EjecutaSeg::NombreParte(static_cast<uint32_t>(parte)), // [MT-EJECUTA]
				              static_cast<unsigned long long>(t.firma[static_cast<size_t>(parte)]), static_cast<unsigned long long>(fs[static_cast<size_t>(parte)])); // [MT-EJECUTA]
		} // [MT-EJECUTA]
		auto&                            bindings = m.binding_storage->Get(); // [MT-EJECUTA]
		std::array<PreparedBindings*, 2> etapas {&bindings.vertex, bindings.pixel ? &*bindings.pixel : nullptr}; // [MT-EJECUTA]
		TransitaTexturasCommit(buffer.Handle(), vk::PipelineBindPoint::eGraphics, std::span {etapas.data(), bindings.pixel ? 2u : 1u}, true); // [MT-EJECUTA]
		return MtEjecutaGanchos(buffer, state, topology, primitive_restart_enable, m), true; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	GrabaDraw(submit_id, buffer, draw, state, topology, emit, index_source, primitive_restart_enable, set_bind_debug,
	          set_auto_debug, m);
	return true;
}
// (mt 3c-b) Los ganchos que GrabaDraw hace tras grabar la draw y que el diseno deja al hilo de render, en el mismo orden: // [MT-EJECUTA]
// FrameGen::AfterDraw y TableStore (con flip_slot < 0: aqui siempre; NativeXprVerify/Store fuerzan la serie). // [MT-EJECUTA]
void RenderExecutor::MtEjecutaGanchos(CommandBuffer& buffer, const DrawRenderState& state, vk::PrimitiveTopology topology, // [MT-EJECUTA]
                                      bool primitive_restart_enable, DrawMaterializada& m) { // [MT-EJECUTA]
	if (FrameGen::Capturing()) { // [MT-EJECUTA]
		const TejGancho::Who who("port: FrameGen AfterDraw (copia HUD-less)", buffer, true); // [MT-EJECUTA]
		FrameGen::AfterDraw(buffer); // [MT-EJECUTA]
	} // [MT-EJECUTA]
#ifdef KYTY_LOCAL_VULKAN_RECORDING // [MT-EJECUTA]
	const TejGancho::Who who_store("port: NativeXprVerify/TableStore/NativeXprStore (tras el draw)", buffer, true); // [MT-EJECUTA]
	if (m_table_xpr && m.flip_slot < 0) // [MT-EJECUTA]
		TableStore(buffer, state, topology, primitive_restart_enable, m.rendering, !m.mesh_active && m.vertex_bindings.count == 0); // [MT-EJECUTA]
#else // [MT-EJECUTA]
	(void)state, (void)topology, (void)primitive_restart_enable, (void)m; // [MT-EJECUTA]
#endif // [MT-EJECUTA]
} // [MT-EJECUTA]

void RenderExecutor::MaterializaDraw(uint64_t submit_id, CommandBuffer& buffer, const DrawCallInfo& draw,
                                     DrawRenderState& state, vk::PrimitiveTopology topology,
                                     const DrawEmitInfo& emit, const DrawIndexBufferSource& index_source,
                                     bool primitive_restart_enable, bool log_pipeline_phase, bool set_bind_debug,
                                     bool set_auto_debug, DrawMaterializada& m, MtUsosDraw* usos) {
	if (RnEscena::g_ex.load(std::memory_order_relaxed) == nullptr && RnEscena::Modo() >= 2) [[unlikely]]
		RnEscenaIniciar(); // (ESCENA NATIVA: el grabador, una vez)
	auto& ucfg = buffer.GetUserConfig();
	m.mesh_active          = state.vs_input_info.stage.program->stage == ShaderType::Mesh;
	const bool mesh_active = m.mesh_active;
	uint32_t&  mesh_groups = m.mesh_groups;
	if (mesh_active) {
		const auto& mesh = state.vs_input_info.mesh;
		if (primitive_restart_enable || mesh.primitives_per_group == 0) {
			EXIT("unsupported mesh draw: primitive=%u indexed=%u restart=%u\n",
			     static_cast<uint32_t>(ucfg.GetPrimType()), emit.indexed, primitive_restart_enable);
		}
		const auto primitives = mesh.InputPrimitiveCount(draw.index_count);
		if (primitives == 0 || draw.instance_count == 0) {
			m.Termina(true);
			return;
		}
		mesh_groups        = (primitives - 1u) / mesh.primitives_per_group + 1u;
		const auto& limits = m_context.GetGraphics().mesh_shader_properties;
		if (mesh_groups > limits.maxMeshWorkGroupCount[0] ||
		    draw.instance_count > limits.maxMeshWorkGroupCount[1] ||
		    static_cast<uint64_t>(mesh_groups) * draw.instance_count >
		        limits.maxMeshWorkGroupTotalCount) {
			EXIT("mesh draw exceeds host workgroup limits: %ux%u\n", mesh_groups,
			     draw.instance_count);
		}
	}

	if (mesh_active && emit.indexed) {
		// Register the original guest indices for shader reads; PrepareGraphicsBindings
		// synchronizes registered BDA ranges before any draw commands are committed.
		(void)m_context.GetBufferCache().FindBuffer(
		    index_source.address, static_cast<uint64_t>(draw.index_count) *
		                              index_source.guest_element_size);
	}
	LogDrawPhase(draw.name, "PrepareBindings");
	m.binding_storage.emplace(kyty_local_binding_scratch_mode.load(std::memory_order_relaxed) != 0);
	auto& bindings = m.binding_storage->Get();
	PrepareGraphicsBindingsInto(state.vs_input_info.stage, state.ps_input_info.stage,
	                            state.ps_active, bindings);
	if (FrameCapture::Active()) {
		CaptureFrameDraw(buffer, draw, state, bindings.vertex, bindings.pixel);
	}
	ObservaDraw({&state.vs_input_info.stage, state.ps_active, &state.ps_input_info.stage,
	             std::span<const RenderColorInfo> {state.color_info, state.color_count}, &state.depth_info}); // (mt 5-1b)
	if (XprCapture::g_state.pending) {
		CaptureXprTargets(state, bindings);
	}
	if (!emit.direct_run.empty()) {
		const auto safe_images = [&](const PreparedBindings& prepared) {
			for (size_t index = 0; index < prepared.images.size(); ++index) {
				const auto& texture = prepared.images[index];
				const auto& source = texture.desc.info.data;
				// Null descriptors resolve to a host-owned dummy image, with no
				// guest backing that an earlier draw could overwrite.
				if (source.Empty() && DecodeNativeDescriptor<ShaderTextureResource>(
				        prepared.runtime->resources.images[index]).IsNull()) continue;
				if (!source.Valid()) { return false; }
				// Attachment backing was proved unique before preparing shaders.
				// Read-only textures may alias each other, but cannot alias any
				// attachment through a different guest virtual address.
				const auto overlaps = [&](ImageId id, const ImageInfo& target) {
					if (!id) return false;
					if (texture.image_id == id) return true;
					for (const auto range : {target.data, target.stencil, target.metadata.range})
						if (!range.Empty() && ImageRangeOverlaps(source, range)) return true;
					return false;
				};
				if (overlaps(state.depth_info.image_id, state.depth_info.desc.info)) return false;
				for (uint32_t i = 0; i < state.color_count; ++i)
					if (overlaps(state.color_info[i].image_id, state.color_info[i].desc.info)) return false;
			}
			return true;
		};
		if (!safe_images(bindings.vertex) || (bindings.pixel && !safe_images(*bindings.pixel))) {
			m.Termina(false);
			return;
		}
	}
	// KYTY_ASYNC_DRAW_PIPELINES: the pipeline before anything is recorded, so a draw whose pipeline
	// is still compiling can be dropped (nothing of it reached the command buffer yet).
	// (bindings-desglose) draw.bindings was the descriptors plus the pipeline lookup and its wait: the lookup and
	// the compile request are draw.pipe_try, the spin on a compiling pipeline draw.pipe_wait (SLOW Frame line).
	LiveCensus::MarkDrawPhase(9);
	PipelineCache::Pipeline* async_pipeline = nullptr;
	// Full-screen passes (a triangle or a quad: fog, lighting, post effects) keep the blocking compile:
	// skipping one leaves its render target stale for later passes (visible glitches), and they are
	// few pipelines. Geometry (many pipelines, the stutters) goes to the worker.
	// KYTY_ASYNC_DRAW_SYNC_SMALL=0: a full-screen pass goes to the worker too when every target it writes was
	// written by the GPU before (skipping it then holds the target's last contents, a frame or so of ghosting, not
	// garbage): its pipelines compiled 100-800 ms each on the render thread, unoptimized, at a new effect's first
	// use (1-1 to the boss, 10-10). A pass onto a target never written keeps the blocking compile.
	const bool full_screen = emit.gpu_args == 0 && emit.direct_run.empty() && draw.index_count <= 6 &&
	                         draw.instance_count <= 1;
	const auto targets_written = [&] {
		auto& textures = m_context.GetTextureCache();
		for (uint32_t i = 0; i < state.color_count; ++i) {
			const auto* image = state.color_info[i].image_id ? textures.m_slot_images.try_get(state.color_info[i].image_id) : nullptr;
			if (image == nullptr || !image->IsGpuModified()) return false;
		}
		if (state.depth_info.image_id) {
			const auto* image = textures.m_slot_images.try_get(state.depth_info.image_id);
			if (image == nullptr || !image->IsGpuModified()) return false;
		}
		return true;
	};
	const bool full_screen_pass = full_screen && (AsyncDrawSyncSmall() || !targets_written());
	// KYTY_ASYNC_SHADOW_SYNC (on unless 0): a depth-only draw into a layered depth array (the spot-shadow pool
	// 1024x1024x80, the sun cascades) keeps the blocking compile. The game renders a static light's layer once and
	// samples it for many frames after: an occluder dropped while its pipeline compiled (or was made again after an
	// idle eviction, KYTY_RAM_DIET / KYTY_PIPELINE_EVICT_SECONDS) stays missing from that layer until the game
	// re-renders it - sharp lit floor patches under the Boletaria hall lamps that come and go as the lights' layers
	// are reassigned. Depth-only pipelines compile in a few ms.
	const bool shadow_layer_pass = [&] {
		static const bool on = [] {
			const char* value = std::getenv("KYTY_ASYNC_SHADOW_SYNC");
			return value == nullptr || value[0] != '0';
		}();
		return on && state.color_count == 0 && state.depth_info.image_id &&
		       state.depth_info.desc.info.resources.layers >= 2 && state.depth_info.desc.info.IsDepth();
	}();
	if (shadow_layer_pass && AsyncDrawPipelines()) {
		static std::atomic<uint64_t> shadow_sync {0};
		const auto n = shadow_sync.fetch_add(1, std::memory_order_relaxed) + 1;
		if ((n & (n - 1)) == 0 && n >= 1024 && n <= (uint64_t {1} << 20)) {
			std::printf("Async draw pipelines: %llu shadow-layer draws kept the blocking compile (KYTY_ASYNC_SHADOW_SYNC=0: "
			            "skipped while compiling)\n",
			            static_cast<unsigned long long>(n));
		}
	}
	if (AsyncDrawPipelines() && !full_screen_pass && !shadow_layer_pass) {
		auto& cache    = m_context.GetPipelineCache();
		const auto try_create = [&] {
			return cache.TryCreateGraphicsPipeline(std::span {state.color_info, state.color_count}, state.depth_info,
			                                       state.vs_input_info, buffer,
			                                       state.ps_active ? &state.ps_input_info : nullptr, topology,
			                                       primitive_restart_enable, state.programs.vertex,
			                                       state.programs.pixel, false);
		};
		async_pipeline = try_create();
		BindStatsFrame(m_context.FrameNumber());
		++g_bind_tries;
		if (async_pipeline != nullptr) ++g_bind_ready;
		if (g_bind_spin_blocked) {
			const auto& pending = cache.PipelineWaiting(); // (the last requested compile; true once it finished)
			if (pending == nullptr || pending->load(std::memory_order_acquire)) g_bind_spin_blocked = false;
		}
		// The wait is a budget per frame, not per draw: a draw waited up to 3 ms each, and a view with dozens of
		// objects whose pipelines were compiling spent 20-100 ms a frame spinning here (the same places every
		// run: draw.bindings in the slow frames, the render thread busy and the GPU idle).
		static uint64_t                  wait_frame = 0;
		static std::chrono::microseconds waited {0};
		if (const auto frame = m_context.FrameNumber(); frame != wait_frame) {
			wait_frame = frame;
			waited     = std::chrono::microseconds {0};
		}
		if (async_pipeline == nullptr && waited < AsyncDrawWait() && BindNoSpin() && g_bind_spin_blocked) {
			++g_bind_avoided;
		} else if (async_pipeline == nullptr && waited < AsyncDrawWait()) {
			LiveCensus::MarkDrawPhase(10);
			const auto waiting  = cache.PipelineWaiting();
			const auto start    = std::chrono::steady_clock::now();
			const auto deadline = start + (AsyncDrawWait() - waited);
			while (waiting != nullptr && !waiting->load(std::memory_order_acquire) &&
			       std::chrono::steady_clock::now() < deadline) {
				std::this_thread::yield();
			}
			const auto spent = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start);
			waited += spent;
			LiveCounters::Add(LiveCounters::AsyncDrawWaitUs, static_cast<uint64_t>(spent.count()));
			g_bind_wait_us += static_cast<uint64_t>(spent.count());
			LiveCensus::MarkDrawPhase(9);
			async_pipeline = try_create();
			if (async_pipeline == nullptr) g_bind_spin_blocked = true;
		}
		// (arranque-ligero 2, KYTY_ARRANQUE_LIGERO=2) Never skipped: the draw falls to the blocking compile below (a few
		// ms once). A skipped draw left the fog and effects of a new world missing or popping for a few frames.
		static const bool ligero_sin_saltos = [] {
			const char* value = std::getenv("KYTY_ARRANQUE_LIGERO");
			return value != nullptr && value[0] == '2';
		}();
		if (async_pipeline == nullptr && ligero_sin_saltos) {
			// (The worker already has it: waited for, not compiled twice. Bounded: past 2 s, the blocking compile.)
			LiveCensus::MarkDrawPhase(10);
			const auto waiting  = cache.PipelineWaiting();
			const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
			while (waiting != nullptr && !waiting->load(std::memory_order_acquire) &&
			       std::chrono::steady_clock::now() < deadline) {
				std::this_thread::yield();
			}
			async_pipeline = try_create();
			static std::atomic<uint64_t> avoided {0};
			const auto n = avoided.fetch_add(1, std::memory_order_relaxed) + 1;
			if ((n & (n - 1)) == 0) {
				std::printf("[arranque-ligero] precreados %llu criticos, saltos evitados %llu\n",
				            static_cast<unsigned long long>(g_kyty_ligero_precreados.load(std::memory_order_relaxed)),
				            static_cast<unsigned long long>(n));
			}
		} else if (async_pipeline == nullptr) {
			LiveCounters::Add(LiveCounters::AsyncDrawSkips);
			const auto skipped = g_async_draws_skipped.fetch_add(1, std::memory_order_relaxed) + 1;
			if ((skipped & (skipped - 1)) == 0) {
				std::printf("Async draw pipelines: %llu draws skipped while their pipelines compile\n",
				            static_cast<unsigned long long>(skipped));
			}
			m.Termina(true);
			return;
		}
	}
	auto& vertex_bindings = m.vertex_bindings;
	auto& index_binding   = m.index_binding;
	auto& gpu_args        = m.gpu_args;
	auto&    buffer_cache = m_context.GetBufferCache();
	uint64_t unregistered = buffer_cache.UnregisterEpoch();
	const auto acquire_buffers = [&] {
		if (!mesh_active) {
			LogDrawPhase(draw.name, "PrepareVertexBuffers");
			vertex_bindings = AcquireVertexBuffers(buffer, state.vs_input_info);
			index_binding   = PrepareIndexBuffer(buffer, index_source);
		}
		if (emit.gpu_args != 0) {
			const uint64_t size = emit.indexed ? sizeof(vk::DrawIndexedIndirectCommand) : sizeof(vk::DrawIndirectCommand);
			gpu_args = buffer_cache.ObtainBuffer(
			    emit.gpu_args, uint64_t {emit.gpu_args_count - 1u} * emit.gpu_args_stride + size, false);
			EXIT_IF(!::Libs::Graphics::Mt::Prohibido::Activo() && gpu_args.first == nullptr); // (mt §24, pg5: nulo si pidio grabar)
		}
	};
	acquire_buffers();
	if (!emit.direct_run.empty() &&
	    (m_context.GetGpuResources().MappingEpoch() != emit.run_mapping_epoch ||
	     m_context.GetGpuResources().PreparationAliasEpoch() != emit.run_alias_epoch)) {
		m.Termina(false);
		return;
	}
	m.rendering = AcquireRenderTargets(buffer, state.color_info, state.color_count, state.depth_info,
	                                   bindings.pixel, usos);
	// (The vertex, index and argument buffers and the targets' refreshes can join a buffer resolved before them into a new
	// one, which then no longer owns its bytes: the bindings and these buffers resolved again until nothing was
	// unregistered meanwhile, as PrepareGraphicsBindingsInto.)
	for (uint32_t attempt = 0; attempt < 4 && buffer_cache.UnregisterEpoch() != unregistered; ++attempt) {
		static std::atomic<uint32_t> reports {0};
		if (reports.fetch_add(1, std::memory_order_relaxed) < 16)
			std::printf("Bindings: a buffer was unregistered while a draw's buffers and targets were made (VS 0x%016llx), "
			            "resolved again\n",
			            static_cast<unsigned long long>(bindings.vertex.runtime->program->shader_hash));
		unregistered = buffer_cache.UnregisterEpoch();
		RebindBuffers(bindings.vertex);
		if (bindings.pixel) {
			RebindBuffers(*bindings.pixel);
		}
		acquire_buffers();
	}

	if (log_pipeline_phase) {
		LogDrawPhase(draw.name, "CreatePipeline");
	}
	auto& pipeline = async_pipeline != nullptr
	                     ? *async_pipeline
	                     : m_context.GetPipelineCache().CreateGraphicsPipeline(
	                           std::span {state.color_info, state.color_count}, state.depth_info,
	                           state.vs_input_info, buffer, state.ps_active ? &state.ps_input_info : nullptr,
	                           topology, primitive_restart_enable, state.programs.vertex, state.programs.pixel);
	m.pipeline = &pipeline;

	// Resource preparation above may synchronously finish and restart the scheduler. From this
	// point onward, every operation targets the current command buffer and cannot touch guest
	// memory.
	// Frame generation: the draws into each target counted, and the game's final composite into the flip image found
	// (it is recorded directly: FrameGen::BeforeFlipDraw draws it once more first, without the HUD).
	int& flip_slot = m.flip_slot;
	if (FrameGen::Capturing()) {
		std::array<ImageId, RENDER_COLOR_ATTACHMENTS_MAX> targets {};
		for (uint32_t i = 0; i < state.color_count; ++i) targets[i] = state.color_info[i].image_id;
		if (state.color_count > 0) FrameGen::NoteDraw(targets[0]);
		if (!mesh_active && bindings.pixel.has_value())
			flip_slot = FrameGen::FlipSlot(std::span {targets.data(), state.color_count});
	}
	bool& record_draw = m.record_draw;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	const auto primitive = ucfg.GetPrimType();
	record_draw = flip_slot < 0 && LocalVulkanRecording::PacketsEnabled() && !mesh_active && emit.gpu_args == 0 &&
	    ((!set_bind_debug && !set_auto_debug) ||
	     kyty_local_draw_packets_mode.load(std::memory_order_relaxed) != 0) &&
	    (primitive == Prospero::PrimitiveType::kPointList ||
	     primitive == Prospero::PrimitiveType::kLineList ||
	     primitive == Prospero::PrimitiveType::kLineStrip ||
	     primitive == Prospero::PrimitiveType::kTriList ||
	     primitive == Prospero::PrimitiveType::kTriFan ||
	     primitive == Prospero::PrimitiveType::kTriStrip ||
	     primitive == Prospero::PrimitiveType::kRectList);
#endif
	if (flip_slot >= 0) record_draw = false;
	(void)submit_id;
	(void)set_bind_debug;
	(void)set_auto_debug;
}

void RenderExecutor::GrabaDraw(uint64_t submit_id, CommandBuffer& buffer, const DrawCallInfo& draw,
                               DrawRenderState& state, vk::PrimitiveTopology topology, const DrawEmitInfo& emit,
                               const DrawIndexBufferSource& index_source, bool primitive_restart_enable,
                               bool set_bind_debug, bool set_auto_debug, DrawMaterializada& m) {
	auto&          ucfg            = buffer.GetUserConfig();
	const bool     mesh_active     = m.mesh_active;
	const uint32_t mesh_groups     = m.mesh_groups;
	auto&          bindings        = m.binding_storage->Get();
	auto&          pipeline        = *m.pipeline;
	auto&          vertex_bindings = m.vertex_bindings;
	auto&          index_binding   = m.index_binding;
	auto&          gpu_args        = m.gpu_args;
	const auto&    rendering       = m.rendering;
	const int      flip_slot       = m.flip_slot;
	const bool     record_draw     = m.record_draw;
	(void)topology;
	(void)primitive_restart_enable;
	// Upscaling (KYTY_UPSCALE): the game's 3D image upscaled before the composite's descriptors are written.
	if (flip_slot >= 0 && bindings.pixel.has_value())
	{
		const TejGancho::Who who("port: FrameGen UpscaleComposite", buffer, true);
		FrameGen::UpscaleComposite(buffer, rendering, std::span<TextureBinding> {bindings.pixel->images});
	}
	auto vk_buffer = buffer.Handle();
	if (set_bind_debug) {
		SetDrawDebugPhase(buffer, submit_id, draw, 0x100u);
	}
	if (set_auto_debug) {
		SetDrawDebugPhase(buffer, submit_id, draw, 0x200u);
	}
	if (!mesh_active && !record_draw) {
		CommitVertexBuffers(vk_buffer, vertex_bindings);
	}
	if (bindings.pixel.has_value()) {
		if (set_auto_debug) {
			SetDrawDebugPhase(buffer, submit_id, draw, 0x300u);
		}
	}
	std::array<PreparedBindings*, 2> descriptor_stages {&bindings.vertex, nullptr};
	const size_t                     descriptor_stage_count = bindings.pixel.has_value() ? 2u : 1u;
	if (bindings.pixel) {
		descriptor_stages[1] = &*bindings.pixel;
	}
	CommitBindings(buffer, vk::PipelineBindPoint::eGraphics, pipeline,
	               std::span {descriptor_stages.data(), descriptor_stage_count});
	if (mesh_active) {
		const uint32_t draw_data[] {
		    draw.index_count,
		    emit.indexed ? static_cast<uint32_t>(emit.vertex_offset) : emit.first_vertex,
		    emit.first_instance, index_source.guest_element_size,
		    static_cast<uint32_t>(index_source.address),
		    static_cast<uint32_t>(index_source.address >> 32u)};
		static_assert(std::size(draw_data) == ShaderRecompiler::IR::PushData::MeshDrawDwordCount);
		vk_buffer.pushConstants(pipeline.pipeline_layout,
		                        vk::ShaderStageFlagBits::eMeshEXT |
		                            vk::ShaderStageFlagBits::eFragment,
		                        0, sizeof(draw_data), draw_data);
	} else if (!record_draw) {
		CommitIndexBuffer(vk_buffer, index_binding);
	}

	const auto feedback_aspects = rendering.depth_stencil_attachment.image_layout ==
	                                      vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT
	                                  ? vk::ImageAspectFlags {vk::ImageAspectFlagBits::eDepth}
	                                  : vk::ImageAspectFlags {};
	if (!record_draw) {
		LiveCounters::Add(LiveCounters::DirectDraws);
		if (mesh_active) LiveCounters::Add(LiveCounters::MeshDraws);
		CommitGraphicsState(buffer, state.vs_input_info, state.color_info, state.color_count,
		                    state.depth_info, BindPipelineHandle(pipeline), feedback_aspects);
	} else {
		buffer.InvalidateGraphicsState();
	}

	// (ESCENA NATIVA, KYTY_ESCENA_NATIVA=2/3) Un draw del tramo GBuffer que se traduce: su receta (y, con =3, la comparacion
	// con lo que grabo el hilo del juego). Fuera del tramo: una carga thread_local.
	if (RnEscena::t_paquete != nullptr && RnEscena::t_pase != nullptr) [[unlikely]] {
		RnEscenaDraw esc {};
		esc.draw         = &draw;
		esc.state        = &state;
		esc.emit         = &emit;
		esc.index_source = &index_source;
		esc.pipeline     = &pipeline;
		esc.vk_pipe      = BindPipelineHandle(pipeline);
		esc.rendering    = &rendering;
		esc.bindings     = &bindings;
		esc.vertex       = &vertex_bindings;
		esc.index        = &index_binding;
		if (gpu_args.first != nullptr) esc.args_buf = gpu_args.first->Handle(), esc.args_off = gpu_args.second;
		esc.feedback     = feedback_aspects;
		esc.mesh         = mesh_active;
		esc.flip         = flip_slot >= 0;
		RnEscenaDrawHecho(buffer, esc);
	}
	LogDrawPhase(draw.name, "BeginRendering");
	if (set_auto_debug) {
		SetDrawDebugPhase(buffer, submit_id, draw, 0x400u);
	}
	const auto emit_draw = [&] {
		if (mesh_active) {
			vk_buffer.drawMeshTasksEXT(mesh_groups, draw.instance_count, 1);
		} else if (emit.gpu_args != 0 && emit.indexed) {
			vk_buffer.drawIndexedIndirect(gpu_args.first->Handle(), gpu_args.second, emit.gpu_args_count,
			                              emit.gpu_args_stride);
		} else if (emit.gpu_args != 0) {
			vk_buffer.drawIndirect(gpu_args.first->Handle(), gpu_args.second, emit.gpu_args_count,
			                       emit.gpu_args_stride);
		} else if (!emit.direct_run.empty()) {
			for (const auto& item: emit.direct_run) {
				vk_buffer.drawIndexed(item.indexCount, item.instanceCount, item.firstIndex,
				                      item.vertexOffset, item.firstInstance);
			}
		} else {
			EmitDrawPrimitives(ucfg, vk_buffer, state.vs_input_info, draw, emit);
		}
	};
	if (flip_slot >= 0) {
		const TejGancho::Who who("port: FrameGen BeforeFlipDraw (HUD-less)", buffer, true);
		FrameGen::BeforeFlipDraw(buffer, rendering, state.color_info[flip_slot].image_id, static_cast<uint32_t>(flip_slot),
		                         std::span<const TextureBinding> {bindings.pixel->images}, emit_draw);
	}
	// (rtparticles) KYTY_RT_PARTICLES: the scene color copied before the frame's first blended draw into it (the particle
	// pass); its census. Before the pass begins (it may end the one in progress and resume it).
	if (FrameGen::RtParticlesWanted() && flip_slot < 0 && !record_draw && state.color_count > 0 && state.color_info[0].image_id &&
	    rendering.num_color_attachments > 0) {
		const auto&          hw = buffer.GetRegisters();
		const auto&          bc = hw.GetBlendControl(state.color_info[0].target_slot);
		const auto&          dc = hw.GetDepthControl();
		const auto&          ci = state.color_info[0];
		FrameGen::SceneDraw  sd;
		sd.target      = ci.image_id;
		sd.address     = ci.desc.info.data.address;
		sd.width       = ci.Extent().width;
		sd.height      = ci.Extent().height;
		sd.format      = static_cast<int32_t>(ci.desc.view_info.format);
		sd.vs          = state.vs_input_info.stage.program != nullptr ? state.vs_input_info.stage.program->shader_hash : 0;
		sd.ps          = state.ps_active && state.ps_input_info.stage.program != nullptr ? state.ps_input_info.stage.program->shader_hash : 0;
		sd.blend       = bc.enable;
		sd.src_blend   = static_cast<uint8_t>(bc.color_srcblend);
		sd.dst_blend   = static_cast<uint8_t>(bc.color_destblend);
		sd.comb        = static_cast<uint8_t>(bc.color_comb_fcn);
		sd.depth_test  = state.depth_info.image_id && dc.z_enable;
		sd.depth_write = state.depth_info.image_id && dc.z_write_enable;
		sd.indirect    = emit.gpu_args != 0 || !emit.direct_run.empty();
		sd.instances   = draw.instance_count;
		sd.index_count = draw.index_count;
		const TejGancho::Who who("port: FrameGen BeforeSceneDraw (RT particulas)", buffer, true);
		FrameGen::BeforeSceneDraw(buffer, m_context.GetTextureCache(), rendering, rendering.color_attachments[0].image_layout, sd);
	}
	// (des-particles-native) KYTY_FG_PARTICLE_NATIVE: a particle-translucent draw's simulated particles for frame
	// generation's vectors (particle-mv.cpp). Its VS (a64d43c72c1c5c87 / b6761454c17bea3c) reads s[8:9] = a table: the
	// view-projection rows at 0x00..0x3f, V#s at 0xd8 (emitters), 0xe8 (sorted list, slot at +4) and 0xf8 (records);
	// the particle is s10 + the instance id.
	if (FrameGen::ParticleNativeWanted() && flip_slot < 0 && !record_draw && state.vs_input_info.stage.program != nullptr &&
	    FrameGen::ParticleNativeVs(state.vs_input_info.stage.program->shader_hash) && rendering.num_color_attachments > 0) {
		const auto& prog = *state.vs_input_info.stage.program;
		const auto& ud   = state.vs_input_info.stage.resources.user_data;
		const auto  sgpr = [&](uint32_t reg, uint32_t& out) {
			if (reg < prog.user_data_base || reg - prog.user_data_base >= ud.size()) return false;
			out = ud[reg - prog.user_data_base];
			return true;
		};
		uint32_t lo = 0, hi = 0, s10 = 0;
		if (sgpr(8, lo) && sgpr(9, hi)) {
			const uint64_t table = (uint64_t {hi} << 32 | lo) & 0x0000ffffffffffffull;
			if (table != 0) {
				const auto* t     = reinterpret_cast<const uint32_t*>(table);
				auto&       cache = m_context.GetBufferCache();
				struct Vs {
					uint64_t base;
					uint32_t stride, count;
				};
				const auto vsharp = [&](uint32_t off) {
					const uint32_t* v = t + off / 4;
					return Vs {(uint64_t {v[1] & 0xffffu} << 32 | v[0]), (v[1] >> 16) & 0x3fffu, v[2]};
				};
				const auto obtain = [&](uint64_t address, uint64_t size) {
					FrameGen::ParticleNativeSrc src;
					if (address == 0 || size == 0) return src;
					// Only a buffer already registered over the range (the draw's own): nothing created or merged here.
					auto id = cache.RegisteredBuffer(address, size);
					// (11-12) The game allocates the full V# range but registers (uses) less of it: the largest registered
					// prefix, halving down to 4 KiB (the rest of the records lie past what was ever written).
					for (uint64_t part = size / 2; !id && part >= 4096; part /= 2) {
						id = cache.RegisteredBuffer(address, part);
						if (id) size = part;
					}
					if (!id) return src;
					auto& b = cache.GetBuffer(id);
					src.buffer = b.Handle(), src.offset = b.Offset(address), src.size = size;
					return src;
				};
				const Vs                      em = vsharp(0xd8), so = vsharp(0xe8), re = vsharp(0xf8);
				FrameGen::ParticleNativeDraw nd;
				nd.vs          = prog.shader_hash;
				nd.rec_address = re.base;
				nd.rec_stride = re.stride, nd.rec_count = re.count, nd.sort_stride = so.stride, nd.sort_count = so.count;
				nd.emit_stride = em.stride, nd.emit_count = em.count;
				const uint64_t limit = 64ull << 20;
				if (re.stride != 0 && so.stride != 0 && uint64_t {re.stride} * re.count <= limit && uint64_t {so.stride} * so.count <= limit) {
					nd.rec  = obtain(re.base, uint64_t {re.stride} * re.count);
					nd.sort = obtain(so.base, uint64_t {so.stride} * so.count);
					if (em.stride != 0 && uint64_t {em.stride} * em.count <= limit) nd.emit = obtain(em.base, uint64_t {em.stride} * em.count);
					for (int r = 0; r < 4; ++r)
						for (int c = 0; c < 4; ++c) std::memcpy(&nd.vp[r * 4 + c], t + r * 4 + c, 4);
					nd.indirect = emit.gpu_args != 0;
					if (nd.indirect) {
						nd.args = obtain(emit.gpu_args, emit.indexed ? 20 : 16);
						// The instance offset SGPR is s10: the arguments' first instance, else the user data.
						nd.base_from_args           = prog.info.instance_offset_sgpr == 10;
						nd.args_first_instance_word = emit.indexed ? 4 : 3;
					} else {
						nd.instance_count = draw.instance_count;
					}
					if (!nd.base_from_args) {
						if (prog.info.instance_offset_sgpr == 10) nd.base_instance = emit.first_instance;
						else if (sgpr(10, s10)) nd.base_instance = s10;
					}
					const TejGancho::Who who("port: FrameGen ParticleNativeCapture", buffer, true);
					FrameGen::ParticleNativeCapture(buffer, rendering, nd);
				}
			}
		}
	}
	{
		const TejGancho::Who who("draw: BeginRendering del draw (cambio de RT/estado)", buffer, false);
		m_context.GetCommandScheduler().BeginRendering(rendering);
	}
	if (!record_draw) {
		if (set_auto_debug) {
			SetDrawDebugPhase(buffer, submit_id, draw, 0x500u);
		}
		emit_draw();
	}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	else {
		LocalDrawRecording::Draw packet {};
		packet.state = LocalDrawRecording::Capture(
		    buffer, state.vs_input_info, state.color_info, state.color_count, state.depth_info,
		    m_context.GetGraphics().attachment_feedback_loop_enabled, feedback_aspects);
		packet.command = vk_buffer;
		packet.pipeline = BindPipelineHandle(pipeline);
		packet.index_buffer = index_binding.buffer;
		packet.index_offset = index_binding.offset;
		packet.index_type = index_binding.type;
		packet.indexed = emit.indexed;
		const vk::DrawIndexedIndirectCommand command {draw.index_count, draw.instance_count,
		    emit.indexed ? 0u : emit.first_vertex, emit.vertex_offset, emit.first_instance};
		LocalDrawRecording::Record(packet, {vertex_bindings.buffers.data(), vertex_bindings.count},
		    {vertex_bindings.offsets.data(), vertex_bindings.count},
		    emit.direct_run.empty() ? std::span {&command, 1} : emit.direct_run);
	}
#endif
	// Frame generation's HUD-less image, when the composite above did not give it: the flip image after its first draw.
	if (FrameGen::Capturing()) {
		const TejGancho::Who who("port: FrameGen AfterDraw (copia HUD-less)", buffer, true);
		FrameGen::AfterDraw(buffer);
	}

	if (set_auto_debug) {
		SetDrawDebugPhase(buffer, submit_id, draw, 0x600u);
	}
	vk::PipelineStageFlags shader_write_stages = {};
	if (HasShaderBufferWrites(state.vs_input_info.stage)) {
		shader_write_stages |= mesh_active ? vk::PipelineStageFlagBits::eMeshShaderEXT
		                                   : vk::PipelineStageFlagBits::eVertexShader;
	}
	if (state.ps_active && HasShaderBufferWrites(state.ps_input_info.stage)) {
		shader_write_stages |= vk::PipelineStageFlagBits::eFragmentShader;
	}
	if (shader_write_stages) {
		const TejGancho::Who who("draw: barrera de escrituras de shader", buffer, false);
		m_context.GetCommandScheduler().EndRendering();
		ShaderWriteBarrier(vk_buffer, shader_write_stages);
	}
	LogDrawPhase(draw.name, "DrawComplete");
	if (set_auto_debug) {
		SetDrawDebugPhase(buffer, submit_id, draw, 0x700u);
	}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	// After the draw is recorded: storing may clean buffer owners (copies) and so
	// may end rendering or restart the scheduler.
	const TejGancho::Who who_store("port: NativeXprVerify/TableStore/NativeXprStore (tras el draw)", buffer, true);
	if (m_native_xpr_verify.record != nullptr)
		NativeXprVerify(buffer, state, rendering, std::span {descriptor_stages.data(), descriptor_stage_count}, emit);
	// (A table draw of vertices too: TableStore stores what a table try asked for.)
	if (m_table_xpr && flip_slot < 0)
		TableStore(buffer, state, topology, primitive_restart_enable, rendering, !mesh_active && vertex_bindings.count == 0);
	if (m_native_xpr_store) {
		m_native_xpr_store = false;
		if (flip_slot < 0 && !mesh_active && emit.indexed && vertex_bindings.count == 0)
			NativeXprStore(buffer, state, topology, primitive_restart_enable, rendering,
			               std::span {descriptor_stages.data(), descriptor_stage_count}, emit);
		else
			LiveCounters::Add(LiveCounters::XprRefuseDraw);
	}
#endif
}

#ifdef KYTY_LOCAL_VULKAN_RECORDING
// (<windows.h> defines MemoryBarrier; the records use vk::MemoryBarrier.)
#ifdef MemoryBarrier
#undef MemoryBarrier
#endif
#include "native-xpr.inc"
#include "local/render-desglose.h" // (render-desglose)
#include <optional>
extern "C" volatile std::atomic<uint32_t> kyty_local_draw_read_after_write; // [MT-WEAVE] (image.cpp; el worker del weave lo lee en table-xpr.inc)
#include "table-xpr.inc"
#if defined(KYTY_LOCAL_VULKAN_RECORDING) // (traslado del weave, DevList1454/KytyPS5-DSW, GPL-2: siempre compilado; se enciende con KYTY_WEAVE=1)
// (weave-draw.inc, the table path's worker instantiation, comes with table-xpr.inc.)
// (KYTY_DRAW_READ_AFTER_WRITE, image.cpp: the turn reads it as the table path does.)
extern "C" volatile std::atomic<uint32_t> kyty_local_draw_read_after_write;
#include "weave-worker.inc"
#include "weave-turn.inc"
#endif
#include "prep-mt.inc" // (prep-mt: el trabajador evalua las tablas de los draws por adelantado)
#include "render1-native.inc" // (render1 F2, KYTY_RENDER1=2)
#endif
#ifndef KYTY_LOCAL_VULKAN_RECORDING
// (prep-mt: without the table path there is nothing to prepare)
void RenderExecutor::PrepEvaluate(RenderExecutor& /*owner*/, const HW::Shader& /*sh*/, const uint32_t* /*packet*/,
                                  PrepMt::Worker& /*worker*/) {}
// (render1 F2: without the native paths there is no batch)
bool RenderExecutor::Render1BatchOpen() const noexcept { return false; }
void RenderExecutor::Render1EndBatch(CommandBuffer& /*buffer*/, uint32_t /*why*/) {}
void RenderExecutor::Render1Taint(uint32_t /*reason*/) {}
bool RenderExecutor::Render1Draw(CommandBuffer& /*buffer*/, bool /*clean*/, std::span<const uint64_t> /*commands*/,
                                 uint64_t /*index_base*/, uint64_t /*index_bytes*/, vk::IndexType /*index_type*/) {
	return false;
}
#endif

bool BuildDrawIndexRun(std::span<const DrawIndexArgs> draws, DrawIndexRun& run) {
	if (draws.size() < 2 || draws.size() > DrawIndexRun::MaxDraws) return false;
	const auto index_type = draws[0].index_type_and_size;
	if (index_type > 1) return false;
	const uint32_t element_size = index_type == 0 ? 2 : 4;
	uint64_t       begin = UINT64_MAX, end = 0;
	for (const auto& item: draws) {
		const auto address = reinterpret_cast<uint64_t>(item.index_addr);
		if (item.index_type_and_size != index_type ||
		    item.offset_source != DrawOffsetSource::IndirectArgs || !item.index_count ||
		    !item.instance_count || item.render_target_slice_offset || !address ||
		    address % element_size ||
		    address > UINT64_MAX - uint64_t(item.index_count) * element_size)
			return false;
		begin = std::min(begin, address);
		end   = std::max(end, address + uint64_t(item.index_count) * element_size);
	}
	// Avoid widening scattered tiny index ranges into a large upload.
	if (end - begin > 16u * 1024u * 1024u) return false;
	DrawIndexRun next;
	for (size_t i = 0; i < draws.size(); ++i) {
		const auto& item = draws[i];
		next.commands[i] = {
		    item.index_count, item.instance_count,
		    static_cast<uint32_t>((reinterpret_cast<uint64_t>(item.index_addr) - begin) /
		                          element_size),
		    item.base_vertex, item.first_instance};
	}
	next.indices.address = begin;
	next.indices.size    = end - begin;
	next.indices.type    = index_type == 0 ? vk::IndexType::eUint16 : vk::IndexType::eUint32;
	next.indices.guest_element_size = element_size;
	run                             = next;
	return true;
}
// A draw run reads `range` as a buffer only when its guest backing is unique,
// no render target of the run aliases it and no image overlaps it, except, with
// `sampled_overlaps`, sampled images whose contents still come from the CPU:
// nothing in the run writes those.
bool RenderExecutor::ReadOnlyDrawBufferRangeSafe(GuestRange range, const DrawRenderState& state,
                                                 bool sampled_overlaps) {
	if (!range.address || !range.size) {
		return true;
	}
	if (!range.Valid() || !LibKernel::Memory::IsUniqueGuestBackingRange(range.address, range.size)) {
		return false;
	}
	auto& textures = m_context.GetTextureCache();
	if (sampled_overlaps ? textures.ClassifyReadOnlyBufferOverlap(range.address, range.size) ==
	                           TextureCache::ReadOnlyBufferOverlap::Unsafe
	                     : textures.HasTrackedDataOverlap(range.address, range.size)) {
		return false;
	}
	const auto overlaps = [&](ImageId id, const ImageInfo& image) {
		if (!id) {
			return false;
		}
		for (const auto target: {image.data, image.stencil, image.metadata.range}) {
			if (!target.Empty() && ImageRangeOverlaps(range, target)) {
				return true;
			}
		}
		return false;
	};
	if (overlaps(state.depth_info.image_id, state.depth_info.desc.info)) {
		return false;
	}
	for (uint32_t i = 0; i < state.color_count; ++i) {
		if (overlaps(state.color_info[i].image_id, state.color_info[i].desc.info)) {
			return false;
		}
	}
	return true;
}

bool RenderExecutor::TryDrawIndexRun(uint64_t submit_id, CommandBuffer& buffer,
                                     std::span<const DrawIndexArgs> draws,
                                     std::span<const uint64_t>      argument_addresses) {
	if (draws.size() < 2 || draws.size() > 64 || argument_addresses.size() < draws.size() ||
	    argument_addresses.size() > 64 || buffer.IsInvalid() ||
	    buffer.GetUserConfig().GetPrimType() != Prospero::PrimitiveType::kTriList ||
	    buffer.GetRegisters().GetColorControl().mode > 1 ||
	    buffer.GetRegisters().GetClipControl().clip_disable ||
	    buffer.GetRegisters().GetRenderControl().copy_depth_to_color ||
	    buffer.GetRegisters().GetRenderControl().copy_stencil_to_color ||
	    !DrawHasValidVertexShader(buffer.GetShaders()))
		return false;
	DrawIndexRun run;
	if (!BuildDrawIndexRun(draws, run) || ResolvePrimitiveRestart(buffer.GetUserConfig(), buffer.GetRegisters(), run.indices))
		return false;
	if (!m_context.GetGpuResources().IsMapped(run.indices.address, run.indices.size)) return false;
	m_context.GetCommandScheduler().PopPendingOperations();
	// (11-26 tex) Tambien aqui: casi todos los draws del juego van por esta ruta de tandas y no por DrawIndex; sin esto
	// las colas de KYTY_TEX_NATIVA (creacion, urgente, trozos) no se vaciaban nunca (log 20261126-124455: encoladas 1715,
	// resueltas 0; el log de tex-nativa salio una sola vez = una sola llamada).
	TexAnticipadaDrain();
	LiveTrace::MarkAfter gpu_mark {[&] { return m_context.GetCommandScheduler().Current().RawHandle(); },
	                               LiveTrace::MarkDraw, buffer.GetShaders().GetPs().ps_regs.data_addr};
	RenderLockGuard lock(m_context.GetMutex());
	const auto        mapping_epoch = m_context.GetGpuResources().MappingEpoch();
	const auto        alias_epoch   = m_context.GetGpuResources().PreparationAliasEpoch();
	if (!alias_epoch) return false;
	const DrawCallInfo draw {"DrawIndexRun", CommandBufferDebugOp::DrawIndex, draws[0].index_count,
	                         draws[0].instance_count, draws[0].first_instance};
	NativeDrawState state_storage;
	auto& state = state_storage.Get();
	if (!PrepareDrawRenderState(buffer, draw, 0, false, state)) {
		ResetBindings();
		return false;
	}
	// Stencil tests/writes remain ordered by the original individual draws.
	// Only explicit per-draw clears require a boundary here.
	if (state.depth_info.depth_clear_enable || state.depth_info.stencil_clear_enable) {
		ResetBindings();
		return false;
	}
	const auto unique_target = [](ImageId id, const ImageInfo& info) {
		if (!id) return true;
		for (const auto range: {info.data, info.stencil, info.metadata.range})
			if (!range.Empty() && (!range.Valid() || !LibKernel::Memory::IsUniqueGuestBackingRange(
			                                             range.address, range.size)))
				return false;
		return true;
	};
	bool targets_unique = unique_target(state.depth_info.image_id, state.depth_info.desc.info);
	for (uint32_t i = 0; i < state.color_count; ++i)
		targets_unique &=
		    unique_target(state.color_info[i].image_id, state.color_info[i].desc.info);
	if (!targets_unique) {
		ResetBindings();
		return false;
	}
	const auto overlaps_target = [&](GuestRange source) {
		const auto overlaps = [&](ImageId id, const ImageInfo& target) {
			if (!id) return false;
			for (const auto range: {target.data, target.stencil, target.metadata.range})
				if (!range.Empty() && ImageRangeOverlaps(source, range)) return true;
			return false;
		};
		if (overlaps(state.depth_info.image_id, state.depth_info.desc.info)) return true;
		for (uint32_t i = 0; i < state.color_count; ++i)
			if (overlaps(state.color_info[i].image_id, state.color_info[i].desc.info)) return true;
		return false;
	};
	for (const auto address: argument_addresses) {
		if (!GuestRange {address, 20}.Valid() || overlaps_target({address, 20})) {
			ResetBindings();
			return false;
		}
	}
	bool reads_safe   = true;
	auto observe_read = [&](uint64_t address, uint64_t size) {
		if (!GuestRange {address, size}.Valid() || overlaps_target({address, size}))
			reads_safe = false;
	};
	{
		ShaderReadObserver observer(
		    [](void* userdata, uint64_t address, uint64_t size) {
			    (*static_cast<decltype(observe_read)*>(userdata))(address, size);
		    },
		    &observe_read);
		reads_safe = RefreshShaders(buffer, draw, false, state) && reads_safe;
	}
	if (!reads_safe) {
		ResetBindings();
		return false;
	}
	const auto read_only = [](const ShaderStageRuntime& stage) {
		const auto& p = *stage.program;
		return !p.info.uses_dma &&
		       std::ranges::none_of(
		           p.info.images,
		           [](const auto& image) { return image.written || image.atomic; }) &&
		       !HasShaderBufferWrites(stage) &&
		       std::ranges::none_of(p.bindings.descriptors, [](const auto& binding) {
			       return binding.kind == ShaderRecompiler::IR::DescriptorBindingKind::Gds;
		       });
	};
	if (state.vs_input_info.stage.program->stage != ShaderType::Vertex ||
	    state.vs_input_info.buffers_num || state.vs_input_info.resources_num ||
	    !read_only(state.vs_input_info.stage) ||
	    (state.ps_active && !read_only(state.ps_input_info.stage))) {
		ResetBindings();
		return false;
	}
	// Exclude buffer/attachment feedback through either virtual or physical
	// aliases. Ordinary attachment depth/stencil ordering stays on Vulkan.
	const bool sampled_overlaps =
	    kyty_local_draw_run_ranges_mode.load(std::memory_order_relaxed) != 0;
	const auto safe_range = [&](uint64_t address, uint64_t size) {
		return ReadOnlyDrawBufferRangeSafe({address, size}, state, sampled_overlaps);
	};
	const auto safe_buffers = [&](const ShaderStageRuntime& stage) {
		for (const auto& value: stage.resources.buffers) {
			const auto descriptor = DecodeNativeDescriptor<ShaderBufferResource>(value);
			const auto requested =
			    uint64_t(descriptor.NumRecords()) * std::max<uint16_t>(1, descriptor.Stride());
			const auto address = descriptor.Base48();
			if (address && requested &&
			    !safe_range(address, LibKernel::Memory::ClampRangeSize(address, requested)))
				return false;
		}
		return true;
	};
	if (!safe_range(run.indices.address, run.indices.size) ||
	    !safe_buffers(state.vs_input_info.stage) ||
	    (state.ps_active && !safe_buffers(state.ps_input_info.stage))) {
		ResetBindings();
		return false;
	}
	DrawEmitInfo emit {};
	emit.indexed           = true;
	emit.direct_run        = {run.commands.data(), draws.size()};
	emit.run_mapping_epoch = mapping_epoch;
	emit.run_alias_epoch   = alias_epoch;
	const bool issued =
	    ExecutePreparedDraw(submit_id, buffer, draw, state, vk::PrimitiveTopology::eTriangleList,
	                        emit, run.indices, false, false, false, false);
	ResetBindings();
	return issued;
}

// XPR capture for the offline replay tests (xpr-capture.h). Starts a pending
// capture once RefreshShaders has set up the draw's shaders; CaptureXprTargets
// completes and writes it when the bindings and render targets are resolved.
void RenderExecutor::CaptureXprDraw(CommandBuffer& buffer, const DrawRenderState& state,
                                    const DrawIndexArgs& args) {
	auto& ctx    = buffer.GetRegisters();
	auto& sh_ctx = buffer.GetShaders();
	auto  pending = std::make_unique<XprCapture::PendingDraw>();
	auto& d       = *pending;
	d.draw = {args.index_count, args.instance_count, static_cast<uint32_t>(args.base_vertex),
	          args.first_instance, args.index_type_and_size};
	const auto stage_buffers = [](XprCapture::StageCapture& capture) {
		for (const auto& value: capture.resources.buffers) {
			const auto descriptor = DecodeNativeDescriptor<ShaderBufferResource>(value);
			const auto address    = descriptor.Base48();
			const auto stride     = descriptor.Stride();
			const auto requested  = stride != 0 ? uint64_t(stride) * descriptor.NumRecords()
			                                    : uint64_t(descriptor.NumRecords());
			const auto size = address == 0 || requested == 0
			                      ? 0
			                      : Libs::LibKernel::Memory::ClampRangeSize(address, requested);
			capture.buffers.emplace_back(address, size <= (64ull << 20u) ? size : 0);
		}
	};
	{
		ShaderVertexInputInfo info;
		ResetNativeVertexInput(info);
		const auto params = PrepareProgram(sh_ctx.GetVs(), ctx, buffer.GetUserConfig(), info);
		auto& r = d.vertex.record;
		r.stage = state.vs_input_info.stage.program->stage;
		r.hash  = params.hash;
		r.user_data_count = static_cast<uint32_t>(params.user_data.size());
		r.code.assign(params.code.begin(), params.code.end());
		r.back_code.assign(params.back_code.begin(), params.back_code.end());
		r.vertex = info;
		BuildStageStaticKey(info, r.static_key);
		d.vertex.user_data    = params.user_data;
		d.vertex.code_address = params.Base();
		d.vertex.push_start   = state.vs_input_info.stage.program->bindings.push_data_start_dword;
		d.vertex.resources    = state.vs_input_info.stage.resources;
		stage_buffers(d.vertex);
	}
	d.has_pixel = state.ps_active && state.ps_input_info.stage.program != nullptr;
	if (d.has_pixel) {
		std::array<Prospero::ColorComponentMapping, RENDER_COLOR_ATTACHMENTS_MAX> mapping {};
		for (uint32_t i = 0; i < state.color_count; i++)
			mapping[state.color_info[i].target_slot] = state.color_info[i].export_mapping;
		ShaderPixelInputInfo info;
		ResetNativeStageInput(info);
		const auto params = PrepareProgram(sh_ctx.GetPs(), ctx.GetShaderRegisters(), mapping, info);
		auto& r = d.pixel.record;
		r.stage = ShaderType::Pixel;
		r.hash  = params.hash;
		r.user_data_count = static_cast<uint32_t>(params.user_data.size());
		r.code.assign(params.code.begin(), params.code.end());
		r.pixel = info;
		BuildStageStaticKey(info, r.static_key);
		d.pixel.user_data    = params.user_data;
		d.pixel.code_address = params.Base();
		d.pixel.push_start   = state.ps_input_info.stage.program->bindings.push_data_start_dword;
		d.pixel.resources    = state.ps_input_info.stage.resources;
		stage_buffers(d.pixel);
	}
	const auto block = [](std::vector<uint32_t>& out, const auto& value) {
		out.resize((sizeof(value) + 3) / 4);
		std::memcpy(out.data(), &value, sizeof(value));
	};
	block(d.context, ctx);
	block(d.shaders, sh_ctx);
	block(d.user_config, buffer.GetUserConfig());
	// Shader map entries and the guest memory they point to.
	const auto& vs = sh_ctx.GetVs();
	for (const auto address: {vs.es_regs.data_addr, vs.gs_regs.data_addr, sh_ctx.GetPs().ps_regs.data_addr}) {
		ShaderMappedData data {};
		if (address == 0 || !ShaderLookupMappedData(address, &data) ||
		    std::ranges::any_of(d.entries, [&](const auto& e) { return e.address == address; }))
			continue;
		XprCapture::ShaderEntry entry;
		entry.address         = address;
		entry.type            = static_cast<uint32_t>(data.type);
		entry.code_size       = data.code_size_bytes;
		entry.scratch         = data.scratch_size_dwords;
		entry.semantics_count = data.num_input_semantics;
		entry.semantics       = reinterpret_cast<uint64_t>(data.input_semantics);
		entry.user_data       = reinterpret_cast<uint64_t>(data.user_data);
		d.entries.push_back(entry);
		uint64_t window = data.code_size_bytes;
		const auto* code = reinterpret_cast<const uint32_t*>(address);
		if (code[0] == 0xBEEB03FFu) window = std::max<uint64_t>(window, (uint64_t(code[1]) + 1) * 8 + 32);
		d.exact.emplace_back(address, window);
		if (data.input_semantics != nullptr && data.num_input_semantics != 0)
			d.exact.emplace_back(entry.semantics, uint64_t(data.num_input_semantics) * sizeof(ShaderSemantic));
		if (data.user_data != nullptr) {
			d.exact.emplace_back(entry.user_data, sizeof(ShaderUserData));
			const auto& ud = *data.user_data;
			if (ud.direct_resource_offset != nullptr && ud.direct_resource_count != 0)
				d.exact.emplace_back(reinterpret_cast<uint64_t>(ud.direct_resource_offset),
				                     uint64_t(ud.direct_resource_count) * sizeof(uint16_t));
			for (uint32_t i = 0; i < 4; ++i)
				if (ud.sharp_resource_offset[i] != nullptr && ud.sharp_resource_count[i] != 0)
					d.exact.emplace_back(reinterpret_cast<uint64_t>(ud.sharp_resource_offset[i]),
					                     uint64_t(ud.sharp_resource_count[i]) * sizeof(ShaderSharp));
		}
	}
	d.reads = std::move(XprCapture::g_state.reads);
	XprCapture::g_state.pending = std::move(pending);
}

void RenderExecutor::CaptureXprTargets(const DrawRenderState& state,
                                       const GraphicsBindings& bindings) {
	auto pending = std::move(XprCapture::g_state.pending);
	if (!pending) return;
	auto&      d   = *pending;
	using Kind     = XprCapture::FillKind;
	const auto add = [&](std::vector<XprCapture::Fill>& out, const GuestRange& range, Kind kind,
	                     uint32_t value = 0) {
		if (!range.Empty()) out.push_back({range.address, range.size, kind, value});
	};
	for (const auto* prepared: {&bindings.vertex, bindings.pixel ? &*bindings.pixel : nullptr}) {
		if (prepared == nullptr) continue;
		for (const auto& image: prepared->images) {
			add(d.fills, image.desc.info.data, Kind::Texture);
			add(d.fills, image.desc.info.stencil, Kind::Texture);
			add(d.fills, image.desc.info.metadata.range, Kind::Metadata);
		}
	}
	for (uint32_t i = 0; i < state.color_count; ++i) {
		const auto& info = state.color_info[i].desc.info;
		add(d.fills, info.data, Kind::ColorTarget);
		add(d.fills, info.metadata.range, Kind::Metadata);
		add(d.targets, info.data, Kind::ColorTarget);
	}
	if (state.depth_info.image_id) {
		const auto& info = state.depth_info.desc.info;
		const auto  op   = state.depth_info.depth_compare_op;
		const bool  far_is_one = op == vk::CompareOp::eLess || op == vk::CompareOp::eLessOrEqual;
		const bool  d16 = info.pixel_format == vk::Format::eD16Unorm || info.pixel_format == vk::Format::eD16UnormS8Uint;
		const uint32_t far_word = !far_is_one ? 0u : d16 ? 0xffffffffu : 0x3f800000u;
		add(d.fills, info.data, Kind::DepthTarget, far_word);
		add(d.fills, info.stencil, Kind::Stencil);
		add(d.fills, info.metadata.range, Kind::Metadata);
		add(d.targets, info.data, Kind::DepthTarget, far_word);
	}
	XprCapture::WriteDraw(d);
	XprCapture::Written();
}

bool RenderExecutor::DrawIndex(uint64_t submit_id, CommandBuffer& buffer,
                               const DrawIndexArgs& args) {
	XprCapture::g_state.pending.reset(); // a capture never spans two draws
	KYTY_PROFILER_FUNCTION();
	FrameCapture::Scope frame_capture("DrawIndex", false);
	if (FrameCapture::Active()) {
		FrameCapture::g_call.index       = reinterpret_cast<uint64_t>(args.index_addr);
		FrameCapture::g_call.index_size  = args.index_type_and_size;
		FrameCapture::g_call.base_vertex = args.base_vertex;
		FrameCapture::g_call.indirect    = args.gpu_args;
	}

	EXIT_IF(buffer.IsInvalid());
	EXIT_IF(args.offset_source == DrawOffsetSource::DrawState && args.first_instance != 0);
	m_context.GetCommandScheduler().PopPendingOperations();
	TexAnticipadaDrain(); // (etapa1, KYTY_TEX_ANTICIPADA) texturas creadas por el juego, antes de su primer draw
	auto& ucfg   = buffer.GetUserConfig();
	auto& sh_ctx = buffer.GetShaders();
	LiveCensus::Scope census(LiveCensus::Draw, sh_ctx.GetVs().gs_regs.data_addr, sh_ctx.GetPs().ps_regs.data_addr);
	LiveCensus::DrawPhases census_phases(sh_ctx.GetPs().ps_regs.data_addr);
	LiveTrace::MarkAfter gpu_mark {[&] { return m_context.GetCommandScheduler().Current().RawHandle(); },
	                               LiveTrace::MarkDraw, sh_ctx.GetPs().ps_regs.data_addr};
	LiveCounters::g_last_dispatch_shader = 0;
	SyncStats::g_shader = 0;

	buffer.SetDebugInfo(static_cast<uint32_t>(CommandBufferDebugOp::DrawIndex), submit_id,
	                    args.index_count, 0, 1, args.instance_count,
	                    reinterpret_cast<uint64_t>(args.index_addr));

	RenderLockGuard lock(m_context.GetMutex());
	{
		// KYTY_PAINT (skip-shader.h): draws left out to find which pass draws an artifact; live `skipcs` probe.
		const auto& paint_ctx    = buffer.GetRegisters();
		const auto& paint_target = paint_ctx.GetRenderTarget(0);
		const bool  paint_color  = (paint_ctx.GetRenderTargetMask() & 0xfu) != 0 && paint_target.base.addr != 0;
		if (SkipShader::Paint::SkipDraw(sh_ctx.GetPs().ps_regs.data_addr, paint_color, paint_target.attrib2.width + 1u,
		                                paint_target.attrib2.height + 1u, static_cast<uint32_t>(paint_target.info.format),
		                                static_cast<uint32_t>(paint_target.info.channel_type),
		                                paint_ctx.GetBlendControl(0).enable, paint_ctx.GetDepthControl().z_enable,
		                                paint_ctx.GetDepthControl().z_write_enable,
		                                (paint_ctx.GetShaderRegisters().m_dbAlphaToMask & 1u) != 0u &&
		                                    !paint_ctx.GetShaderRegisters().db_shader_control.alpha_to_mask_disable,
		                                paint_ctx.GetShaderRegisters().db_shader_control.shader_kill_enable) ||
		    SkipShader::Skipped(sh_ctx.GetPs().ps_regs.data_addr))
			return true;
	}
	if (args.index_count == 0 || args.instance_count == 0) {
		return true;
	}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	if (LiveCounters::g_dispatch_keys_on.load(std::memory_order_relaxed)) {
		// Local diagnostic: was this object (the native XPR key: shader addresses and user data)
		// drawn last frame too? What a native record for direct draws could reuse.
		static std::unordered_set<uint64_t> previous, current;
		static uint32_t                     keys_frame = 0;
		const auto                          frame      = static_cast<uint32_t>(m_context.FrameNumber());
		if (frame != keys_frame) {
			previous.swap(current);
			current.clear();
			keys_frame = frame;
		}
		thread_local std::vector<uint32_t> key;
		NativeXprKey(buffer, key);
		const auto hash = XXH3_64bits(key.data(), key.size() * sizeof(uint32_t));
		current.insert(hash);
		LiveCounters::Add(previous.contains(hash) ? LiveCounters::DrawKeySame : LiveCounters::DrawKeyNew);
	}
#endif

	if (ConsumeMetadataColorOperation(buffer) || DepthToColorCopy(buffer) || DepthStencilCopy(buffer)) {
		if (FrameCapture::Active()) FrameCapture::g_call.consumed = "metadata_or_depth_copy";
		ResetBindings();
		return true;
	}

	if (!DrawHasValidVertexShader(sh_ctx)) {
		return true;
	}

	if (graphics_debug_dump_enabled()) {
		sh_print("GraphicsRenderDrawIndex():Shader:", sh_ctx);
		uc_print("GraphicsRenderDrawIndex():UserConfig:", ucfg);
		hw_print(buffer);

		LOGF("GraphicsRenderDrawIndex():Parameters:\n"
		     "\t index_type_and_size = 0x%08" PRIx32 "\n"
		     "\t index_count         = 0x%08" PRIx32 "\n"
		     "\t index_addr          = 0x%016" PRIx64 "\n"
		     "\t instance_count      = 0x%08" PRIx32 "\n"
		     "\t base_vertex         = 0x%08" PRIx32 "\n"
		     "\t first_instance      = 0x%08" PRIx32 "\n",
		     args.index_type_and_size, args.index_count,
		     reinterpret_cast<uint64_t>(args.index_addr), args.instance_count,
		     static_cast<uint32_t>(args.base_vertex), args.first_instance);
	}

	uc_check(ucfg);

	hw_check(buffer);

	vk::PrimitiveTopology topology = vk::PrimitiveTopology::ePointList;
	if (!GetDrawTopology(ucfg, false, topology)) {
		return true;
	}

	DrawIndexBufferSource index_source {};
	index_source.address = reinterpret_cast<uint64_t>(args.index_addr);
	switch (static_cast<Prospero::IndexType>(args.index_type_and_size)) {
		case Prospero::IndexType::kIndex16:
			index_source.type               = vk::IndexType::eUint16;
			index_source.guest_element_size = 2;
			break;
		case Prospero::IndexType::kIndex32:
			index_source.type               = vk::IndexType::eUint32;
			index_source.guest_element_size = 4;
			break;
		case Prospero::IndexType::kIndex8:
			index_source.guest_element_size = 1;
			break;
		default: EXIT("unknown index_type_and_size: %u\n", args.index_type_and_size);
	}
	index_source.size = static_cast<uint64_t>(args.index_count) * index_source.guest_element_size;
	const bool primitive_restart = ResolvePrimitiveRestart(buffer.GetUserConfig(), buffer.GetRegisters(), index_source);

	std::vector<uint16_t> expanded_indices;
	if (index_source.guest_element_size == 1) {
		EXIT_NOT_IMPLEMENTED(args.index_addr == nullptr);
		const auto* src = static_cast<const uint8_t*>(args.index_addr);
		expanded_indices.resize(args.index_count);
		for (uint32_t i = 0; i < args.index_count; i++) {
			expanded_indices[i] = primitive_restart && src[i] == 0xffu ? 0xffffu : src[i];
		}
		index_source.host_data = expanded_indices.data();
		index_source.size      = expanded_indices.size() * sizeof(uint16_t);
	}

	const DrawCallInfo draw {"DrawIndex", CommandBufferDebugOp::DrawIndex, args.index_count,
	                        args.instance_count, args.first_instance};
	NativeDrawState state_storage;
	auto& state = state_storage.Get();
	if (!PrepareDrawRenderState(buffer, draw, args.render_target_slice_offset, true,
	                            state)) {
		ResetBindings();
		return true;
	}
	if (args.gpu_args != 0 && state.vs_input_info.stage.program != nullptr &&
	    state.vs_input_info.stage.program->stage == ShaderType::Mesh) {
		// A mesh draw sizes its task grid from the counts.
		ResetBindings();
		return false;
	}

	bool programs_ok = false;
	if (XprCapture::Enabled() && XprCapture::g_state.current_xpr &&
	    XprCapture::g_state.capture_this) {
		auto& reads = XprCapture::g_state.reads;
		reads.clear();
		auto observe = [&](uint64_t address, uint64_t size) { reads.emplace_back(address, size); };
		{
			ShaderReadObserver observer(
			    [](void* userdata, uint64_t address, uint64_t size) {
				    (*static_cast<decltype(observe)*>(userdata))(address, size);
			    },
			    &observe);
			programs_ok = RefreshShaders(buffer, draw, true, state);
		}
		if (programs_ok) CaptureXprDraw(buffer, state, args);
	} else {
		programs_ok = RefreshShaders(buffer, draw, true, state);
	}
	if (!programs_ok) {
		ResetBindings();
		return true;
	}
	// A mesh draw sizes its task grid from the counts. (The draw's own program: before RefreshShaders the state held
	// the previous draw's, or none in a fresh state.)
	if (args.gpu_args != 0 && state.vs_input_info.stage.program->stage == ShaderType::Mesh) {
		ResetBindings();
		return false;
	}

	LogDrawStateIfNeeded(buffer, draw, state, true, false, args.index_type_and_size,
	                     args.index_addr);

	const bool indirect = args.offset_source == DrawOffsetSource::IndirectArgs;
	const auto vertex_offset =
	    indirect
	        ? args.base_vertex
	        : ResolveVertexOffset(ucfg.GetIndexOffset(), state.vs_input_info) + args.base_vertex;

	DrawEmitInfo emit {};
	emit.indexed       = true;
	emit.state_offsets = !indirect && args.base_vertex == 0;
	emit.vertex_offset = vertex_offset;
	emit.first_instance =
	    indirect ? args.first_instance : ResolveInstanceOffset(state.vs_input_info);

	emit.gpu_args        = args.gpu_args;
	emit.gpu_args_count  = args.gpu_args_count;
	emit.gpu_args_stride = args.gpu_args_stride;

	ExecutePreparedDraw(submit_id, buffer, draw, state, topology, emit, index_source,
	                    primitive_restart, true, true, false);
	ResetBindings();
	return true;
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
bool RenderExecutor::DrawAuto(uint64_t submit_id, CommandBuffer& buffer, const DrawAutoArgs& args) {
	KYTY_PROFILER_FUNCTION();
	FrameCapture::Scope frame_capture("DrawAuto", false);

	EXIT_IF(buffer.IsInvalid());
	EXIT_IF(args.offset_source == DrawOffsetSource::DrawState && args.first_instance != 0);
	m_context.GetCommandScheduler().PopPendingOperations();
	TexAnticipadaDrain(); // (11-26 tex) como en DrawIndex y TryDrawIndexRun
	auto& ucfg   = buffer.GetUserConfig();
	auto& sh_ctx = buffer.GetShaders();
	LiveTrace::MarkAfter gpu_mark {[&] { return m_context.GetCommandScheduler().Current().RawHandle(); },
	                               LiveTrace::MarkDraw, sh_ctx.GetPs().ps_regs.data_addr};

	buffer.SetDebugInfo(static_cast<uint32_t>(CommandBufferDebugOp::DrawIndexAuto), submit_id,
	                    args.vertex_count, 0, args.first_vertex, args.instance_count,
	                    args.first_instance);

	RenderLockGuard lock(m_context.GetMutex());
	{
		// KYTY_PAINT (skip-shader.h): draws left out to find which pass draws an artifact; live `skipcs` probe.
		const auto& paint_ctx    = buffer.GetRegisters();
		const auto& paint_target = paint_ctx.GetRenderTarget(0);
		const bool  paint_color  = (paint_ctx.GetRenderTargetMask() & 0xfu) != 0 && paint_target.base.addr != 0;
		if (SkipShader::Paint::SkipDraw(sh_ctx.GetPs().ps_regs.data_addr, paint_color, paint_target.attrib2.width + 1u,
		                                paint_target.attrib2.height + 1u, static_cast<uint32_t>(paint_target.info.format),
		                                static_cast<uint32_t>(paint_target.info.channel_type),
		                                paint_ctx.GetBlendControl(0).enable, paint_ctx.GetDepthControl().z_enable,
		                                paint_ctx.GetDepthControl().z_write_enable,
		                                (paint_ctx.GetShaderRegisters().m_dbAlphaToMask & 1u) != 0u &&
		                                    !paint_ctx.GetShaderRegisters().db_shader_control.alpha_to_mask_disable,
		                                paint_ctx.GetShaderRegisters().db_shader_control.shader_kill_enable) ||
		    SkipShader::Skipped(sh_ctx.GetPs().ps_regs.data_addr))
			return true;
	}
	if (args.vertex_count == 0 || args.instance_count == 0) {
		return true;
	}

	if (ConsumeMetadataColorOperation(buffer) || DepthToColorCopy(buffer) || DepthStencilCopy(buffer)) {
		if (FrameCapture::Active()) FrameCapture::g_call.consumed = "metadata_or_depth_copy";
		ResetBindings();
		return true;
	}

	if (!DrawHasValidVertexShader(sh_ctx)) {
		return true;
	}

	if (graphics_debug_dump_enabled()) {
		sh_print("GraphicsRenderDrawIndexAuto():Shader:", sh_ctx);
		uc_print("GraphicsRenderDrawIndexAuto():UserConfig:", ucfg);
		hw_print(buffer);

		LOGF("GraphicsRenderDrawIndexAuto():Parameters:\n"
		     "\t vertex_count        = 0x%08" PRIx32 "\n"
		     "\t instance_count      = 0x%08" PRIx32 "\n"
		     "\t first_vertex        = 0x%08" PRIx32 "\n"
		     "\t first_instance      = 0x%08" PRIx32 "\n",
		     args.vertex_count, args.instance_count, args.first_vertex, args.first_instance);
	}

	uc_check(ucfg);

	hw_check(buffer);

	const DrawCallInfo draw {"DrawIndexAuto", CommandBufferDebugOp::DrawIndexAuto,
	                         args.vertex_count, args.instance_count, args.first_instance};

	NativeDrawState state_storage;
	auto& state = state_storage.Get();
	if (!PrepareDrawRenderState(buffer, draw, args.render_target_slice_offset, false,
	                            state)) {
		ResetBindings();
		return true;
	}

	vk::PrimitiveTopology topology = vk::PrimitiveTopology::ePointList;
	if (!GetDrawTopology(ucfg, true, topology)) {
		ResetBindings();
		return true;
	}
	if (!RefreshShaders(buffer, draw, false, state)) {
		ResetBindings();
		return true;
	}
	if (args.gpu_args != 0 && state.vs_input_info.stage.program != nullptr &&
	    state.vs_input_info.stage.program->stage == ShaderType::Mesh) {
		ResetBindings();
		return false;
	}

	const bool rect_list = topology == vk::PrimitiveTopology::ePatchList;
	if (rect_list && state.vs_input_info.buffers_num == 0 &&
	    state.vs_input_info.stage.program->param_export_mask == 0 &&
	    state.ps_input_info.input_num != 0) {
		if (graphics_debug_dump_enabled()) {
			LOGF("DrawIndexAuto: skipping rect-list draw with no VS param exports and PS inputs: "
			     "ps_inputs=%u ps=0x%016" PRIx64 " es=0x%016" PRIx64 " gs=0x%016" PRIx64 "\n",
			     state.ps_input_info.input_num, sh_ctx.GetPs().ps_regs.data_addr,
			     sh_ctx.GetVs().es_regs.data_addr, sh_ctx.GetVs().gs_regs.data_addr);
		}
		ResetBindings();
		return true;
	}

	LogDrawStateIfNeeded(buffer, draw, state, false,
	                     ucfg.GetPrimType() == Prospero::PrimitiveType::kRectListLegacy, 0,
	                     nullptr);

	const bool indirect = args.offset_source == DrawOffsetSource::IndirectArgs;
	const auto vertex_offset =
	    indirect ? static_cast<int32_t>(args.first_vertex)
	             : ResolveVertexOffset(ucfg.GetIndexOffset(), state.vs_input_info) +
	                   static_cast<int32_t>(args.first_vertex);
	DrawEmitInfo emit {};
	emit.first_vertex = static_cast<uint32_t>(vertex_offset);
	emit.first_instance =
	    indirect ? args.first_instance : ResolveInstanceOffset(state.vs_input_info);

	emit.gpu_args        = args.gpu_args;
	emit.gpu_args_count  = args.gpu_args_count;
	emit.gpu_args_stride = args.gpu_args_stride;

	DrawIndexBufferSource index_source {};
	ExecutePreparedDraw(submit_id, buffer, draw, state, topology, emit, index_source, false, false,
	                    false, true);
	ResetBindings();
	return true;
}

bool RenderExecutor::ResolveColorTargets(CommandBuffer& buffer, uint32_t render_target_slice_offset) {
	const auto& hw = buffer.GetRegisters();
	if (hw.GetColorControl().mode != 3) {
		return false;
	}

	const auto& src_rt = hw.GetRenderTarget(0);
	const auto& dst_rt = hw.GetRenderTarget(1);
	if (src_rt.base.addr == 0 || dst_rt.base.addr == 0) {
		return false;
	}

	RenderColorInfo src {};
	RenderColorInfo dst {};
	ResolveRenderColorTarget(buffer, src, render_target_slice_offset, 0, true, true);
	ResolveRenderColorTarget(buffer, dst, render_target_slice_offset, 1, true, true);
	if (!src.image_id || !dst.image_id) {
		return false;
	}
	if (src.desc.info.data.address == dst.desc.info.data.address &&
	    src.guest_mip_level == dst.guest_mip_level &&
	    src.guest_array_layer == dst.guest_array_layer) {
		return true;
	}

	auto& cache = m_context.GetTextureCache();
	cache.MarkGpuWritten(dst.image_id);
	auto& source      = cache.GetImage(src.image_id);
	auto& destination = cache.GetImage(dst.image_id);
	destination.Resolve(source, {src.guest_mip_level, 1, src.guest_array_layer, 1},
	                    {dst.guest_mip_level, 1, dst.guest_array_layer, 1});
	return true;
}

// (mt paso 5-2, mt/grabacionKyty.h) El estado dinamico de una draw desde un traductor: ResolveGraphicsDynamicParams sin
// publicar nada, con los destinos del plan T (sin ImageId aun: solo cuenta si hay imagen). false: una cascada nativa
// esta activa (su publicacion es del hilo de render: la draw corta; la M lo vuelve a mirar con PublicacionDinamicaActiva).
namespace Mt::GrabacionKyty {
bool PublicacionDinamicaActiva() noexcept {
	return DsNativoSombras::g_nat_dyn_target.load(std::memory_order_relaxed) < 4u ||
	       RnSombras::g_dyn_target.load(std::memory_order_relaxed) < 4u ||
	       RnPrepaso::g_dyn_target.load(std::memory_order_relaxed) < RnPrepaso::Slots;
}

bool ResuelveDinamicoMt(const HW::Context& regs, const GraphicContext& graphics, const ShaderVertexInputInfo& vs,
                        const RenderColorInfo* colors, uint32_t color_count, const RenderDepthInfo& depth, bool con_prof,
                        Grabacion::EstadoDinamico& out) {
	static_assert(ResolvedDynamicState::ViewportSlots == Grabacion::RanurasViewport);
	static_assert(sizeof(ResolvedDynamicState::color_write) == sizeof(Grabacion::EstadoDinamico::color_write));
	if (PublicacionDinamicaActiva() || color_count > RENDER_COLOR_ATTACHMENTS_MAX) return false;
	struct BufferMt {
		const HW::Context&    regs;
		const GraphicContext& graphics;
		[[nodiscard]] const HW::Context&    GetRegisters() const noexcept { return regs; }
		[[nodiscard]] const GraphicContext& GetGraphics() const noexcept { return graphics; }
	};
	// (Solo se mira si hay imagen: el id lo pone la M. Un id cualquiera valido en las copias.)
	std::array<RenderColorInfo, RENDER_COLOR_ATTACHMENTS_MAX + 1> c {};
	for (uint32_t i = 0; i < color_count; ++i) {
		c[i]          = colors[i];
		c[i].image_id = ImageId {0u};
	}
	RenderDepthInfo d = depth;
	d.image_id        = con_prof ? ImageId {0u} : ImageId {};
	const auto s = ResolveGraphicsDynamicParams<BufferMt, RenderColorInfo, RenderDepthInfo, false>(
	    BufferMt {regs, graphics}, UsesIndexedViewports(vs), c.data(), color_count, d);
	out.viewport_count    = s.viewport_count;
	out.viewports         = s.viewports;
	out.scissors          = s.scissors;
	out.line_width        = s.line_width;
	out.blend_constants   = s.blend_constants;
	out.depth_test        = s.depth_test;
	out.depth_write       = s.depth_write;
	out.depth_compare     = s.depth_compare;
	out.depth_bias_enable = s.depth_bias_enable;
	out.bias_constant     = s.bias_constant;
	out.bias_clamp        = s.bias_clamp;
	out.bias_slope        = s.bias_slope;
	out.stencil           = s.stencil;
	out.stencil_front     = s.stencil_front;
	out.stencil_back      = s.stencil_back;
	out.color_count       = s.color_count;
	out.color_write       = s.color_write;
	return true;
}
} // namespace Mt::GrabacionKyty

} // namespace Libs::Graphics
