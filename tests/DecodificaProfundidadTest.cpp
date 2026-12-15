// (kyty-base-multihilo, paso 5b.2b) Igualdad de la decodificacion del destino de profundidad: decodificaProfundidad.cpp
// (la ruta nueva, que usan ResolveRenderDepthTarget y el traductor) frente a la COPIA LITERAL de sus ayudantes y del cuerpo
// anterior de ResolveRenderDepthTarget (bd93830e9) hasta FindImage (en la copia: `return;` -> `return false;`; los
// ayudantes reciben un CommandBuffer de prueba con GetGraphics/GetRegisters). Registros sinteticos (formatos de
// profundidad y stencil, muestras, vistas, tamanos, HTile, render control, depth/stencil control, mascaras, valores) y
// soporte de formatos del dispositivo variado (la cache de GraphicContext rellenada: sin Vulkan). Salidas fatales
// recuperables (tests/DecodificaColorApoyo.cpp). Control: un campo cambiado a proposito.
#include "common/abi.h"
#include "common/common.h"
#include "common/threads.h"
#include "graphics/host_gpu/vulkanCommon.h" // (antes del truco: sus cabeceras quedan como siempre)
#include <vk_mem_alloc.h>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>
#define private public // (solo el test: rellenar la cache de formatos de GraphicContext)
#include "graphics/host_gpu/graphicContext.h"
#undef private
#include "graphics/host_gpu/renderer/decodificaProfundidad.h"

#include "graphics/host_gpu/renderer/colorRenderTarget.h"
#include "graphics/host_gpu/renderer/cache/textureCache.h"

#include "common/assert.h"
#include "common/common.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "common/stringUtils.h"
#include "common/threads.h"
#include "graphics/guest_gpu/gpu_defs.h"
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/guest_gpu/tile.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/debug.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/image/textureCommon.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/vulkanCommon.h"

#include <algorithm>
#include <atomic>
#include <cmath>

#include <cstdarg>
#include <cstdio>
#include <limits>

#include <csetjmp>
#include <cstring>
#include <random>
#include <string>

namespace viejo {
using namespace Libs::Graphics;
struct CommandBuffer { // (de prueba: lo que usan los ayudantes y el cuerpo)
	GraphicContext* g  = nullptr;
	HW::Context*    hw = nullptr;
	[[nodiscard]] GraphicContext& GetGraphics() const noexcept { return *g; }
	[[nodiscard]] HW::Context&    GetRegisters() const noexcept { return *hw; }
};

[[noreturn]] static void DepthFatal(const char* format, ...) {
	std::fputs("Depth target fatal: ", stderr);
	va_list args;
	va_start(args, format);
	std::vfprintf(stderr, format, args);
	va_end(args);
	std::fputc('\n', stderr);
	std::fflush(stderr);
	EXIT("unsupported render state; details were printed above\n");
}

static vk::StencilOp ConvertStencilOp(uint8_t value, uint8_t write_mask, uint8_t op_value) {
	if (write_mask == 0) {
		return vk::StencilOp::eKeep;
	}
	switch (static_cast<Prospero::StencilOp>(value)) {
		case Prospero::StencilOp::kKeep: return vk::StencilOp::eKeep;
		case Prospero::StencilOp::kZero: return vk::StencilOp::eZero;
		case Prospero::StencilOp::kReplaceTest:
		case Prospero::StencilOp::kReplaceOp: return vk::StencilOp::eReplace;
		case Prospero::StencilOp::kAddClamp: return vk::StencilOp::eIncrementAndClamp;
		case Prospero::StencilOp::kSubClamp: return vk::StencilOp::eDecrementAndClamp;
		case Prospero::StencilOp::kInvert: return vk::StencilOp::eInvert;
		case Prospero::StencilOp::kAddWrap: return vk::StencilOp::eIncrementAndWrap;
		case Prospero::StencilOp::kSubWrap: return vk::StencilOp::eDecrementAndWrap;
		case Prospero::StencilOp::kXor:
			if ((write_mask & op_value) == 0) {
				return vk::StencilOp::eKeep;
			}
			if ((write_mask & ~op_value) != 0) {
				DepthFatal("unsupported stencil XOR operands: write mask=0x%02" PRIx8
				           ", operation value=0x%02" PRIx8,
				           write_mask, op_value);
			}
			return vk::StencilOp::eInvert;
		default: DepthFatal("unsupported stencil operation: 0x%02" PRIx8, value);
	}
}

static bool UsesStencilOpValue(uint8_t fail, uint8_t pass, uint8_t depth_fail) {
	constexpr auto replace_op = static_cast<uint8_t>(Prospero::StencilOp::kReplaceOp);
	return fail == replace_op || pass == replace_op || depth_fail == replace_op;
}

[[nodiscard]] static vk::Format ResolveHostDepthAttachmentFormat(const CommandBuffer&     buffer,
                                                                 const DepthFormatPolicy& policy,
                                                                 bool     has_stencil,
                                                                 uint32_t samples) {
	auto&      graphics         = buffer.GetGraphics();
	const auto required_samples = vulkan_sample_count(samples);
	const auto supports         = [&](vk::Format format) {
		vk::ImageFormatProperties properties {};
		return format != vk::Format::eUndefined &&
		       graphics.GetImageFormatProperties(
		           format, vk::ImageType::e2D, vk::ImageTiling::eOptimal, DepthTargetImageUsage(),
		           vk::ImageCreateFlags {}, &properties) == vk::Result::eSuccess &&
		       static_cast<bool>(properties.sampleCounts & required_samples);
	};
	if (!has_stencil) {
		return supports(policy.depth_attachment_format) ? policy.depth_attachment_format
		                                                : vk::Format::eUndefined;
	}
	for (const auto format: policy.stencil_attachment_formats) {
		if (supports(format)) {
			return format;
		}
	}
	return vk::Format::eUndefined;
}

static TextureCache::ImageDesc MakeDepthTargetDesc(const CommandBuffer& buffer,
                                                  const HW::DepthRenderTarget& z,
                                                  bool write_buffer = false) {
	const bool has_stencil = z.stencil_info.format != Prospero::StencilFormat::kInvalid;
	const auto depth_address = write_buffer ? z.z_write_base_addr : z.z_read_base_addr;
	const auto stencil_address =
	    write_buffer ? z.stencil_write_base_addr : z.stencil_read_base_addr;
	if (!z.z_info.HasValidTextureCompatibility() ||
	    !z.stencil_info.HasValidTextureCompatibility()) {
		DepthFatal("invalid PS5 depth texture-compatibility encoding");
	}
	const bool has_htile = z.z_info.htile_acceleration;
	const bool unsupported_shading_rate_encoding =
	    z.shading_rate_encoding > 1 || (z.shading_rate_encoding != 0 && !has_htile);
	const auto samples   = render_sample_count(z.z_info.num_samples);
	if (samples == 0) {
		DepthFatal("unsupported depth fragment count: %u", z.z_info.num_samples);
	}
	const bool htile_stencil_compat = depth_htile_stencil_acceleration_compatible(
	    has_stencil, has_htile, z.stencil_info.htile_stencil_disabled);
	const auto view = ResolveTargetViewInfo(z.depth_view.slice_start, z.depth_view.slice_max);
	switch (view.type) {
		case TargetViewType::Image2D:
		case TargetViewType::Image2DArray: break;
		case TargetViewType::Unsupported:
			DepthFatal("invalid depth view: base=%u last=%u", z.depth_view.slice_start,
			           z.depth_view.slice_max);
	}
	if (z.z_info.expclear_enabled || z.stencil_info.expclear_enabled ||
	    z.z_info.partially_resident ||
	    z.stencil_info.partially_resident || z.z_info.max_mip_level != 0 ||
	    z.depth_view.current_mip_level != 0 || unsupported_shading_rate_encoding ||
	    depth_address == 0 || (depth_address & 0xffffu) != 0) {
		DepthFatal("unsupported depth register state");
	}
	if (has_stencil) {
		if (z.stencil_info.format != Prospero::StencilFormat::k8UInt || !htile_stencil_compat ||
		    stencil_address == 0 || (stencil_address & 0xffffu) != 0) {
			DepthFatal("unsupported stencil attachment state");
		}
	} else if (z.stencil_read_base_addr != 0 || z.stencil_write_base_addr != 0) {
		DepthFatal("stencil state without an active stencil attachment");
	}
	if (has_htile) {
		if (z.htile_data_base_addr == 0 || (z.htile_data_base_addr & 0x7fffu) != 0) {
			DepthFatal("invalid HTile metadata address");
		}
		if (z.depth_view.slice_max >= 32) {
			DepthFatal("HTile clear tracking supports at most 32 slices");
		}
	}
	if (!z.size.valid) {
		DepthFatal("missing depth extent");
	}
	const uint32_t width  = static_cast<uint32_t>(z.size.x_max) + 1u;
	const uint32_t height = static_cast<uint32_t>(z.size.y_max) + 1u;
	if (width > 16384 || height > 16384) {
		DepthFatal("invalid depth extent");
	}
	const auto* policy = FindDepthFormatPolicy(z.z_info.format);
	if (policy == nullptr) {
		DepthFatal("unsupported depth/stencil format pair");
	}
	const auto ideal_format = DepthAttachmentFormat(*policy, has_stencil);
	const auto format = ResolveHostDepthAttachmentFormat(buffer, *policy, has_stencil, samples);
	if (format == vk::Format::eUndefined) {
		DepthFatal("no host depth/stencil format supports required usage for %s",
		           vk::to_string(ideal_format).c_str());
	}
	const auto     guest_format = policy->guest_format;
	const uint32_t bytes        = policy->bytes_per_element;
	const auto     pitch        = TileGetDepthPitch(width, bytes, z.z_info.num_samples);
	TileSizeAlign depth_size {};
	TileSizeAlign stencil_size {};
	TileSizeAlign htile_size {};
	if (!TileGetDepthSize(width, height, 0, z.z_info.format, z.stencil_info.format, has_htile,
	                      stencil_size, htile_size, depth_size, z.z_info.num_samples) ||
	    depth_size.align != 65536 || depth_size.size == 0 ||
	    (has_stencil != (stencil_size.align == 65536 && stencil_size.size != 0)) ||
	    (has_htile != (htile_size.align == 32768 && htile_size.size != 0))) {
		DepthFatal("unsupported depth/stencil/HTile footprint");
	}
	if (depth_size.size > UINT64_MAX / view.image_layers ||
	    stencil_size.size > UINT64_MAX / view.image_layers ||
	    htile_size.size > UINT64_MAX / view.image_layers) {
		DepthFatal("layered depth footprint overflow");
	}
	const auto depth_backing_size   = depth_size.size * view.image_layers;
	const auto stencil_backing_size = stencil_size.size * view.image_layers;
	const auto htile_backing_size   = htile_size.size * view.image_layers;
	if (!GuestRange {depth_address, depth_backing_size}.Valid() ||
	    (has_stencil && !GuestRange {stencil_address, stencil_backing_size}.Valid()) ||
	    (has_htile && !GuestRange {z.htile_data_base_addr, htile_backing_size}.Valid())) {
		DepthFatal("layered depth backing range is invalid");
	}
	TextureCache::ImageDesc desc {};
	desc.type                 = TextureCache::BindingType::DepthTarget;
	desc.info.data            = {depth_address, depth_backing_size};
	desc.info.stencil =
	    has_stencil ? GuestRange {stencil_address, stencil_backing_size} : GuestRange {};
	desc.info.pixel_format    = format;
	desc.info.guest_format    = guest_format;
	desc.info.type            = Prospero::ImageType::kColor2D;
	desc.info.extent          = {width, height, 1};
	desc.info.resources       = {1, view.image_layers};
	desc.info.pitch           = pitch;
	desc.info.bytes_per_block = bytes;
	desc.info.samples         = samples;
	desc.info.tile_mode       = Prospero::TileMode::kDepth;
	desc.info.mip_layout[0]   = {0, depth_backing_size, pitch, height};
	desc.info.metadata.range =
	    has_htile ? GuestRange {z.htile_data_base_addr, htile_backing_size} : GuestRange {};
	desc.info.metadata.kind   = has_htile ? ImageMetadataKind::Htile : ImageMetadataKind::None;
	desc.info.metadata.stencil_compressed =
	    has_stencil && has_htile && !z.stencil_info.htile_stencil_disabled;
	desc.view_info.format = format;
	desc.view_info.type =
	    view.layer_count == 1 ? vk::ImageViewType::e2D : vk::ImageViewType::e2DArray;
	desc.view_info.aspect      = ImageViewOps::DepthAspectMask(format);
	desc.view_info.base_level  = 0;
	desc.view_info.level_count = 1;
	desc.view_info.base_layer  = view.base_layer;
	desc.view_info.layer_count = view.layer_count;
	desc.view_info.usage       = vk::ImageUsageFlagBits::eDepthStencilAttachment;
	return desc;
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
bool Decod(CommandBuffer& buffer, RenderDepthInfo& r) {
	KYTY_PROFILER_FUNCTION();
	const auto& hw          = buffer.GetRegisters();
	const auto& z           = hw.GetDepthRenderTarget();
	const auto& rc          = hw.GetRenderControl();
	const auto& dc          = hw.GetDepthControl();
	const auto& sc          = hw.GetStencilControl();
	const auto& sm          = hw.GetStencilMask();
	const bool  has_stencil = z.stencil_info.format != Prospero::StencilFormat::kInvalid;
	const bool depth_active = dc.z_enable || dc.depth_bounds_enable ||
	                          rc.depth_clear_enable || rc.copy_depth_to_color;
	const bool stencil_active =
	    has_stencil && (dc.stencil_enable || rc.stencil_clear_enable || rc.copy_stencil_to_color);
	if (!depth_active && !stencil_active) {
		return false;
	}
	const bool attachment_unbound =
	    z.z_info.format == Prospero::DepthFormat::kInvalid &&
	    z.stencil_info.format == Prospero::StencilFormat::kInvalid && z.z_info.num_samples == 0 &&
	    z.z_info.texture_compatibility == Prospero::TextureCompatiblePlaneCompression::kDisable &&
	    !z.z_info.expclear_enabled && !z.z_info.partially_resident && z.z_info.max_mip_level == 0 &&
	    z.stencil_info.texture_compatibility == Prospero::TextureCompatibleStencil::kDisable &&
	    !z.stencil_info.expclear_enabled && !z.stencil_info.partially_resident &&
	    z.depth_view.slice_start == 0 && z.depth_view.slice_max == 0 &&
	    z.depth_view.current_mip_level == 0 && !z.depth_view.depth_write_disable &&
	    !z.depth_view.stencil_write_disable && z.z_read_base_addr == 0 && z.z_write_base_addr == 0 &&
	    z.stencil_read_base_addr == 0 && z.stencil_write_base_addr == 0 &&
	    z.htile_data_base_addr == 0 &&
	    // DB_DEPTH_SIZE_XY is independent state and may remain programmed after the attachment
	    // formats and addresses are unbound. A zero encoding is the valid 1x1 value, so its
	    // presence alone must not manufacture a depth attachment.
	    !z.z_info.htile_acceleration && z.shading_rate_encoding == 0 && z.size.x_max == 0 &&
	    z.size.y_max == 0;
	if (attachment_unbound) {
		static std::atomic_bool logged = false;
		if (!logged.exchange(true, std::memory_order_relaxed)) {
			LOGF("DepthTarget: ignoring enabled depth/stencil state without a bound attachment\n");
		}
		return false;
	}
	if (rc.copy_depth_to_color || rc.copy_stencil_to_color) {
		// (crash9) Never as an attachment: DepthToColorCopy consumes these draws before this point.
		static std::atomic_bool logged = false;
		if (!logged.exchange(true, std::memory_order_relaxed)) {
			std::printf("[copia-prof-color] draw con COPY_DEPTH/STENCIL_TO_COLOR fuera de la copia: sin profundidad (aviso unico)\n");
		}
		return false;
	}
	if (dc.zfunc > static_cast<uint8_t>(vk::CompareOp::eAlways) ||
	    (!z.depth_view.depth_write_disable && z.z_write_base_addr != z.z_read_base_addr) ||
	    (has_stencil && !z.depth_view.stencil_write_disable &&
	     z.stencil_write_base_addr != z.stencil_read_base_addr)) {
		DepthFatal("unsupported depth register state");
	}
	r.desc = MakeDepthTargetDesc(buffer, z);
	r.depth_clear_enable      = rc.depth_clear_enable;
	r.depth_load_clear_enable = r.depth_clear_enable;
	r.depth_clear_value       = hw.GetDepthClearValue();
	r.depth_test_enable       = dc.z_enable;
	r.depth_write_enable      = r.depth_test_enable && dc.z_write_enable &&
	                            !z.depth_view.depth_write_disable && !r.depth_clear_enable;
	r.depth_compare_op        = static_cast<vk::CompareOp>(dc.zfunc);

	r.depth_bounds_test_enable = dc.depth_bounds_enable;
	r.depth_min_bounds         = hw.GetDepthBoundsMin();
	r.depth_max_bounds         = hw.GetDepthBoundsMax();

	r.stencil_clear_enable =
	    has_stencil && rc.stencil_clear_enable && !z.depth_view.stencil_write_disable;
	r.stencil_clear_value       = hw.GetStencilClearValue();
	r.stencil_meta_clear_enable = false;
	r.stencil_test_enable = has_stencil && dc.stencil_enable;
	if (r.stencil_test_enable) {
		const bool stencil_ops_disabled =
		    rc.stencil_clear_enable || z.depth_view.stencil_write_disable;
		const uint8_t front_write_mask = stencil_ops_disabled ? 0 : sm.stencil_writemask;
		const uint8_t back_write_mask  = stencil_ops_disabled ? 0 : sm.stencil_writemask_bf;
		if (dc.stencilfunc > static_cast<uint8_t>(vk::CompareOp::eAlways) ||
		    (dc.backface_enable &&
		     dc.stencilfunc_bf > static_cast<uint8_t>(vk::CompareOp::eAlways)) ||
		    (front_write_mask != 0 &&
		     UsesStencilOpValue(sc.stencil_fail, sc.stencil_zpass, sc.stencil_zfail) &&
		     sm.stencil_opval != sm.stencil_testval) ||
		    (dc.backface_enable && back_write_mask != 0 &&
		     UsesStencilOpValue(sc.stencil_fail_bf, sc.stencil_zpass_bf, sc.stencil_zfail_bf) &&
		     sm.stencil_opval_bf != sm.stencil_testval_bf)) {
			DepthFatal("unsupported stencil compare or replacement state");
		}
		r.stencil_static_front = {
		    ConvertStencilOp(sc.stencil_fail, front_write_mask, sm.stencil_opval),
		    ConvertStencilOp(sc.stencil_zpass, front_write_mask, sm.stencil_opval),
		    ConvertStencilOp(sc.stencil_zfail, front_write_mask, sm.stencil_opval),
		    static_cast<vk::CompareOp>(dc.stencilfunc)};
		r.stencil_dynamic_front = {sm.stencil_mask, front_write_mask, sm.stencil_testval};
		if (dc.backface_enable) {
			r.stencil_static_back = {
			    ConvertStencilOp(sc.stencil_fail_bf, back_write_mask, sm.stencil_opval_bf),
			    ConvertStencilOp(sc.stencil_zpass_bf, back_write_mask, sm.stencil_opval_bf),
			    ConvertStencilOp(sc.stencil_zfail_bf, back_write_mask, sm.stencil_opval_bf),
			    static_cast<vk::CompareOp>(dc.stencilfunc_bf)};
			r.stencil_dynamic_back = {sm.stencil_mask_bf, back_write_mask, sm.stencil_testval_bf};
		} else {
			r.stencil_static_back  = r.stencil_static_front;
			r.stencil_dynamic_back = r.stencil_dynamic_front;
		}
	}
	return true;
}
} // namespace viejo

extern std::jmp_buf* g_salida;
extern std::string   g_texto;

using namespace Libs::Graphics;

namespace {
struct Res {
	bool            fatal = false, salida = false;
	std::string     texto;
	RenderDepthInfo r;
};
// DepthFatal escribe el detalle en stderr: se captura (open_memstream) y entra en el texto que se compara.
char*  g_buf   = nullptr;
size_t g_buf_n = 0;
template <class F>
void Corre(F&& f, Res& out) {
	FILE* const viejo_err = stderr;
	stderr                = open_memstream(&g_buf, &g_buf_n);
	std::jmp_buf jb;
	g_salida = &jb;
	if (setjmp(jb) == 0) out.salida = f(out.r);
	else out.fatal = true;
	g_salida = nullptr;
	std::fclose(stderr);
	stderr = viejo_err;
	if (out.fatal) out.texto = std::string(g_buf != nullptr ? g_buf : "") + "|" + g_texto;
	std::free(g_buf);
	g_buf = nullptr;
}
bool IgualInfo(const ImageInfo& a, const ImageInfo& b) {
	const auto gr = [](const GuestRange& x, const GuestRange& y) { return x.address == y.address && x.size == y.size; };
	return gr(a.data, b.data) && gr(a.stencil, b.stencil) && a.metadata == b.metadata &&
	       a.htile_clear_mask == b.htile_clear_mask && a.pixel_format == b.pixel_format && a.guest_format == b.guest_format &&
	       a.type == b.type && a.extent == b.extent && a.resources == b.resources && a.pitch == b.pitch &&
	       a.bytes_per_block == b.bytes_per_block && a.samples == b.samples && a.tile_mode == b.tile_mode &&
	       a.bgra16 == b.bgra16 && a.mip_layout == b.mip_layout;
}
bool St(const PipelineStencilStaticState& a, const PipelineStencilStaticState& b) {
	return a.failOp == b.failOp && a.passOp == b.passOp && a.depthFailOp == b.depthFailOp && a.compareOp == b.compareOp;
}
bool Dy(const PipelineStencilDynamicState& a, const PipelineStencilDynamicState& b) {
	return a.compareMask == b.compareMask && a.writeMask == b.writeMask && a.reference == b.reference;
}
bool Igual(const RenderDepthInfo& a, const RenderDepthInfo& b) {
	return IgualInfo(a.desc.info, b.desc.info) && a.desc.view_info == b.desc.view_info && a.desc.type == b.desc.type &&
	       a.depth_clear_enable == b.depth_clear_enable && a.depth_load_clear_enable == b.depth_load_clear_enable &&
	       a.depth_clear_value == b.depth_clear_value && a.depth_test_enable == b.depth_test_enable &&
	       a.depth_write_enable == b.depth_write_enable && a.depth_compare_op == b.depth_compare_op &&
	       a.depth_bounds_test_enable == b.depth_bounds_test_enable && a.depth_min_bounds == b.depth_min_bounds &&
	       a.depth_max_bounds == b.depth_max_bounds && a.stencil_clear_enable == b.stencil_clear_enable &&
	       a.stencil_meta_clear_enable == b.stencil_meta_clear_enable && a.stencil_clear_value == b.stencil_clear_value &&
	       a.stencil_test_enable == b.stencil_test_enable && St(a.stencil_static_front, b.stencil_static_front) &&
	       St(a.stencil_static_back, b.stencil_static_back) && Dy(a.stencil_dynamic_front, b.stencil_dynamic_front) &&
	       Dy(a.stencil_dynamic_back, b.stencil_dynamic_back) && a.image_id == b.image_id;
}
// La cache de formatos de GraphicContext, rellenada (lo que diria el dispositivo), para no llamar a Vulkan.
void Formatos(GraphicContext& g, std::mt19937_64& r) {
	g.m_image_format_properties.clear();
	g.m_formatos_mt_n.store(0); // (la tabla sin cerrojo: a veces le falta alguno)
	for (const auto f: {vk::Format::eD16Unorm, vk::Format::eD32Sfloat, vk::Format::eD16UnormS8Uint, vk::Format::eD24UnormS8Uint,
	                    vk::Format::eD32SfloatS8Uint}) {
		vk::ImageFormatProperties p {};
		p.sampleCounts = static_cast<vk::SampleCountFlags>(static_cast<uint32_t>((r() % 8) == 0 ? r() % 16 : 0xf));
		const vk::Result res = (r() % 16) == 0 ? vk::Result::eErrorFormatNotSupported : vk::Result::eSuccess;
		g.m_image_format_properties[{f, vk::ImageType::e2D, vk::ImageTiling::eOptimal, DepthTargetImageUsage(),
		                             vk::ImageCreateFlags {}}] = {res, p};
		if ((r() % 6) != 0) {
			const uint32_t n = g.m_formatos_mt_n.load();
			g.m_formatos_mt[n] = {f, vk::ImageType::e2D, vk::ImageTiling::eOptimal, DepthTargetImageUsage(),
			                      vk::ImageCreateFlags {}, res, p};
			g.m_formatos_mt_n.store(n + 1);
		}
	}
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t casos   = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200000;
	const uint64_t semilla = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	uint64_t       dif = 0, dif_control = 0, decod = 0, fatales = 0, vacios = 0, cortes_mt = 0, dif_mt = 0;
	static GraphicContext g;
	for (int control = 0; control < 2; ++control) {
		std::mt19937_64 r(semilla);
		for (uint64_t caso = 0; caso < casos; ++caso) {
			static HW::Context ctx;
			ctx = HW::Context {};
			Formatos(g, r);
			HW::DepthRenderTarget z;
			const uint32_t fmts[] = {0, 1, 3, 1, 3, 2};
			z.z_info.format      = static_cast<Prospero::DepthFormat>(fmts[r() % 6]);
			z.z_info.num_samples = (r() % 4) == 0 ? static_cast<uint32_t>(r() % 4) : 0;
			z.z_info.texture_compatibility = (r() % 3) == 0 ? Prospero::TextureCompatiblePlaneCompression::kEnable
			                                                : Prospero::TextureCompatiblePlaneCompression::kDisable;
			z.z_info.htile_acceleration = (r() % 2) != 0;
			z.z_info.max_mip_level      = (r() % 6) == 0 ? static_cast<uint8_t>(r() % 3) : 0;
			z.stencil_info.format       = (r() % 3) == 0 ? Prospero::StencilFormat::k8UInt : Prospero::StencilFormat::kInvalid;
			z.stencil_info.texture_compatibility = (r() % 4) == 0 ? Prospero::TextureCompatibleStencil::kEnable
			                                                      : Prospero::TextureCompatibleStencil::kDisable;
			z.depth_view.slice_start = (r() % 4) == 0 ? static_cast<uint32_t>(r() % 4) : 0;
			z.depth_view.slice_max   = z.depth_view.slice_start + ((r() % 4) == 0 ? static_cast<uint32_t>(r() % 3) : 0);
			z.depth_view.current_mip_level     = (r() % 8) == 0 ? static_cast<uint8_t>(r() % 2) : 0;
			z.depth_view.depth_write_disable   = (r() % 4) == 0;
			z.depth_view.stencil_write_disable = (r() % 4) == 0;
			z.size.x_max = static_cast<uint16_t>(r() % 4096);
			z.size.y_max = static_cast<uint16_t>(r() % 2160);
			z.size.valid = (r() % 8) != 0;
			const uint64_t base = (r() % 8 == 0) ? 0 : ((r() % (uint64_t {1} << 36)) & ~uint64_t {0xffff});
			z.z_read_base_addr  = base;
			z.z_write_base_addr = (r() % 16) == 0 ? base + 0x10000 : base;
			const uint64_t sb   = (r() % 2) ? ((r() % (uint64_t {1} << 36)) & ~uint64_t {0xffff}) : 0;
			z.stencil_read_base_addr  = sb;
			z.stencil_write_base_addr = (r() % 16) == 0 ? sb + 0x10000 : sb;
			z.htile_data_base_addr    = (r() % 2) ? ((r() % (uint64_t {1} << 36)) & ~uint64_t {0xff}) : 0;
			ctx.SetDepthRenderTarget(z);
			HW::RenderControl rc;
			rc.depth_clear_enable    = (r() % 4) == 0;
			rc.stencil_clear_enable  = (r() % 6) == 0;
			rc.copy_depth_to_color   = (r() % 32) == 0;
			rc.copy_stencil_to_color = (r() % 64) == 0;
			ctx.SetRenderControl(rc);
			HW::DepthControl dc;
			dc.z_enable = (r() % 4) != 0, dc.z_write_enable = (r() % 2) != 0, dc.depth_bounds_enable = (r() % 6) == 0;
			dc.stencil_enable = (r() % 3) == 0, dc.backface_enable = (r() % 2) != 0;
			dc.zfunc = static_cast<uint8_t>(r() % 9), dc.stencilfunc = static_cast<uint8_t>(r() % 9);
			dc.stencilfunc_bf = static_cast<uint8_t>(r() % 9);
			ctx.SetDepthControl(dc);
			HW::StencilControl sc;
			sc.stencil_fail = static_cast<uint8_t>(r() % 12), sc.stencil_zpass = static_cast<uint8_t>(r() % 12);
			sc.stencil_zfail = static_cast<uint8_t>(r() % 12), sc.stencil_fail_bf = static_cast<uint8_t>(r() % 12);
			sc.stencil_zpass_bf = static_cast<uint8_t>(r() % 12), sc.stencil_zfail_bf = static_cast<uint8_t>(r() % 12);
			ctx.SetStencilControl(sc);
			HW::StencilMask sm;
			sm.stencil_testval = static_cast<uint8_t>(r()), sm.stencil_mask = static_cast<uint8_t>(r());
			sm.stencil_writemask = static_cast<uint8_t>((r() % 3) == 0 ? 0 : r()), sm.stencil_opval = sm.stencil_testval;
			if ((r() % 8) == 0) sm.stencil_opval = static_cast<uint8_t>(r());
			sm.stencil_testval_bf = static_cast<uint8_t>(r()), sm.stencil_mask_bf = static_cast<uint8_t>(r());
			sm.stencil_writemask_bf = static_cast<uint8_t>(r()), sm.stencil_opval_bf = sm.stencil_testval_bf;
			ctx.SetStencilMask(sm);
			ctx.SetDepthClearValue(static_cast<float>(r() % 1000) / 1000.0f);
			ctx.SetStencilClearValue(static_cast<uint8_t>(r()));
			ctx.SetDepthBoundsMin(static_cast<float>(r() % 100) / 100.0f);
			ctx.SetDepthBoundsMax(static_cast<float>(r() % 100) / 100.0f);
			viejo::CommandBuffer cb {&g, &ctx};
			Res a, b;
			Corre([&](RenderDepthInfo& o) { return viejo::Decod(cb, o); }, a);
			Corre([&](RenderDepthInfo& o) { return DecodificaRenderDepthTarget(g, ctx, o); }, b);
			// (T) sin cerrojo: si no corta (falta un formato en la tabla), igual que la copia literal.
			Res  c;
			bool corte = false;
			Corre([&](RenderDepthInfo& o) { return DecodificaRenderDepthTargetMt(g, ctx, o, corte); }, c);
			if (control == 0) {
				if (corte) ++cortes_mt;
				else if (!(a.fatal == c.fatal && a.texto == c.texto && a.salida == c.salida && (a.fatal || Igual(a.r, c.r))))
					++dif_mt;
			}
			if (control == 1 && b.salida && !b.fatal) b.r.desc.info.pitch ^= 1u; // (control: un campo cambiado)
			const bool igual = a.fatal == b.fatal && a.texto == b.texto && a.salida == b.salida && (a.fatal || Igual(a.r, b.r));
			if (control == 0) {
				if (a.fatal) ++fatales;
				else if (a.salida) ++decod;
				else ++vacios;
			}
			if (!igual && control == 0 && dif < 3)
				std::printf("dif: fatal %d/%d salida %d/%d [%s] [%s]\n", a.fatal, b.fatal, a.salida, b.salida, a.texto.c_str(),
				            b.texto.c_str());
			if (!igual) ++(control == 0 ? dif : dif_control);
		}
	}
	std::printf("[decodifica-profundidad] semilla %llu: %llu casos (decodificados %llu, sin profundidad %llu, salida fatal "
	            "igual en las dos %llu): DIFERENCIAS %llu; control (campo cambiado): %llu -> %s\n",
	            (unsigned long long)semilla, (unsigned long long)casos, (unsigned long long)decod, (unsigned long long)vacios,
	            (unsigned long long)fatales, (unsigned long long)dif, (unsigned long long)dif_control,
	            dif_control != 0 ? "DETECTADO" : "NO DETECTADO");
	std::printf("[decodifica-profundidad] T sin cerrojo: cortes por formato sin publicar %llu, DIFERENCIAS %llu\n",
	            (unsigned long long)cortes_mt, (unsigned long long)dif_mt);
	const bool ok = dif == 0 && dif_control != 0 && dif_mt == 0 && cortes_mt != 0;
	std::printf(ok ? "RESULTADO: OK\n" : "RESULTADO: FALLO\n");
	return ok ? 0 : 1;
}
