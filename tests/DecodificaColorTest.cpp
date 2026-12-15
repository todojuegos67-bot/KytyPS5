// (kyty-base-multihilo, paso 5b.2b) Igualdad de la decodificacion de un render target de color: decodificaColor.cpp (la
// ruta nueva, que usan ResolveRenderColorTarget y el traductor) frente a la COPIA LITERAL del cuerpo anterior de
// ResolveRenderColorTarget (09b4158ca) hasta FindImage (la M, que se queda donde estaba; en la copia: solo `return;` ->
// `return false;` y el final sin FindImage/BindRenderTarget), sobre muchos registros sinteticos (formatos, tipos, orden de
// canales, tileado, mips, capas, muestras, DCC, mascaras, slots). Control: un campo cambiado a proposito.
// Se enlaza con decodificaColor.cpp, tests/DecodificaColorApoyo.cpp y las unidades reales guest_gpu/tile.cpp,
// guest_gpu/gpu_format.cpp, renderer/image/textureCommon.cpp y host_gpu/vulkanCommon.cpp (-DFMT_HEADER_ONLY).
//   ./a.out 300000 <semilla>
#include "graphics/host_gpu/renderer/decodificaColor.h"


#include "common/assert.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "graphics/guest_gpu/gpu_defs.h"
#include "graphics/guest_gpu/gpu_format.h"
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/guest_gpu/tile.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/debug.h"
#include "graphics/host_gpu/renderer/image/textureCommon.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/vulkanCommon.h"

#include <algorithm>
#include <array>
#include <atomic>

#include <cstdio>
#include <cstring>
#include <csetjmp>
#include <random>

namespace viejo {
using namespace Libs::Graphics;
static std::atomic<uint32_t> g_render_color_log_count = 0;

static bool DccAlphaOnMsb(const HW::ColorInfo& info) {
	switch (info.format) {
		case Prospero::ChannelLayout::k10_10_10_2:
		case Prospero::ChannelLayout::k10_10_10_2Float:
		case Prospero::ChannelLayout::k5_5_5_1: return true;
		case Prospero::ChannelLayout::k2_10_10_10:
		case Prospero::ChannelLayout::k1_5_5_5: return false;
		default: break;
	}
	const auto components =
	    Prospero::ResolveRenderTargetFormat(info.format, info.channel_type).components;
	if (components == 1) {
		return info.channel_order != Prospero::ChannelOrder::kStandard;
	}
	return components == 3 || info.channel_order == Prospero::ChannelOrder::kStandard ||
	       info.channel_order == Prospero::ChannelOrder::kAlt;
}

bool Decod(const HW::Context& hw, RenderColorInfo& r, uint32_t render_target_slice_offset, uint32_t rt_slot,
           bool ignore_target_mask) {
	const auto& rt      = hw.GetRenderTarget(rt_slot);
	auto        mask    = render_target_mask_slot(hw.GetRenderTargetMask(), rt_slot);
	if (ignore_target_mask && rt.base.addr != 0 && mask == 0) {
		mask = 0x0f;
	}

	r             = {};
	r.target_slot = rt_slot;

	// (CB_COLOR_INFO.FORMAT COLOR_INVALID disables the target, as on the console: once the game's pause menu, opened
	// after several world switches, drew with an address and a write mask left in such a slot.)
	if (rt.base.addr == 0 || mask == 0 || rt.info.format == Prospero::ChannelLayout::kInvalid) {
		if (graphics_debug_dump_enabled()) {
			static std::atomic_uint log_count = 0;
			const auto              log_id    = log_count.fetch_add(1, std::memory_order_relaxed);
			if (log_id < 128) {
				LOGF("RenderColorTarget: no color output slot=%" PRIu32 " base=0x%010" PRIx64
				     " slot_mask=0x%01" PRIx32 " target_mask=0x%08" PRIx32
				     " rt_slice_offset=%" PRIu32 "\n",
				     rt_slot, rt.base.addr, mask, hw.GetRenderTargetMask(),
				     render_target_slice_offset);
			}
		}

		return false;
	}
	const auto samples = render_sample_count(rt.attrib.num_fragments);
	if (samples == 0 || rt.attrib.num_samples != rt.attrib.num_fragments) {
		EXIT("unsupported render-target sample configuration: samples=%u fragments=%u\n",
		     rt.attrib.num_samples, rt.attrib.num_fragments);
	}
	const uint32_t levels = rt.attrib2.num_mip_levels + 1u;
	if (levels == 0 || levels > 16 || rt.view.current_mip_level >= levels) {
		EXIT("unsupported render-target mip range: current=%u levels=%u\n",
		     rt.view.current_mip_level, levels);
	}
	static constexpr std::array image_types {Prospero::ImageType::kColor1D,
	                                         Prospero::ImageType::kColor2D,
	                                         Prospero::ImageType::kColor3D};
	if (rt.attrib3.dimension >= image_types.size()) {
		EXIT("unsupported render-target dimension: %u\n", rt.attrib3.dimension);
	}
	const auto image_type = image_types[rt.attrib3.dimension];
	const bool is_1d      = image_type == Prospero::ImageType::kColor1D;
	const bool volume     = image_type == Prospero::ImageType::kColor3D;
	if (is_1d && rt.attrib2.height != 0) {
		EXIT("1D render target has nonzero height: %u\n", rt.attrib2.height);
	}
	if (!volume && rt.attrib3.depth != 0) {
		EXIT("non-3D render target has nonzero depth: %u\n", rt.attrib3.depth);
	}
	if (is_1d && samples != 1) {
		EXIT("multisampled 1D render targets are unsupported\n");
	}
	if (volume && samples != 1) {
		EXIT("multisampled 3D render targets are unsupported\n");
	}
	const uint32_t depth = volume ? rt.attrib3.depth + 1u : 1u;
	// For volumes, CB_COLOR_VIEW bounds exported slices; ATTRIB3 defines storage depth.
	// The host attachment contains only the selected slices that exist in this mip.
	const uint32_t last_layer = volume
	                                ? std::min(rt.view.last_array_slice_index,
	                                           std::max(depth >> rt.view.current_mip_level, 1u) - 1u)
	                                : rt.view.last_array_slice_index;
	const auto view = ResolveTargetViewInfo(
	    rt.view.base_array_slice_index, last_layer, render_target_slice_offset);
	switch (view.type) {
		case TargetViewType::Image2D:
		case TargetViewType::Image2DArray: break;
		case TargetViewType::Unsupported:
			EXIT("invalid render-target view: base=%u last=%u draw_offset=%u\n",
			     rt.view.base_array_slice_index, rt.view.last_array_slice_index,
			     render_target_slice_offset);
	}
	if (graphics_debug_dump_enabled()) {
		static std::atomic_uint log_count = 0;
		const auto              log_id    = log_count.fetch_add(1, std::memory_order_relaxed);
		if (log_id < 128) {
			LOGF("RenderColorTarget: inspect slot=%" PRIu32 " base=0x%010" PRIx64
			     " mask=0x%01" PRIx32 " attrib2_width=%" PRIu32 " attrib2_height=%" PRIu32
			     " attrib3_tile=0x%08" PRIx32 " attrib3_dim=0x%08" PRIx32 " fmt=0x%08" PRIx32
			     " nfmt=0x%08" PRIx32 " order=0x%08" PRIx32 "\n",
			     rt_slot, rt.base.addr, mask, rt.attrib2.width, rt.attrib2.height,
			     static_cast<uint32_t>(rt.attrib3.tile_mode), rt.attrib3.dimension,
			     static_cast<uint32_t>(rt.info.format), static_cast<uint32_t>(rt.info.channel_type),
			     static_cast<uint32_t>(rt.info.channel_order));
		}
	}

	// Color-control state selects the color-buffer operation and logical blend operation.
	// The normal copy operation is a regular color write, not an attachment clear.
	// Nonlinear clear values are still stored as normalized components.
	// Fast color clears are metadata driven and must be handled explicitly when
	// that metadata path is implemented; render-pass load must preserve contents.
	uint32_t   width  = 0;
	uint32_t   height = 0;
	uint32_t   pitch  = 0;
	uint64_t   size   = 0;
	bool       tile   = false;
	const bool     standard4    = rt.attrib3.tile_mode == Prospero::TileMode::kStandard4KB;
	const bool     standard64   = rt.attrib3.tile_mode == Prospero::TileMode::kStandard64KB;
	const bool     depth_tile   = rt.attrib3.tile_mode == Prospero::TileMode::kDepth;
	const bool     texture_tile = standard4 || standard64 || depth_tile;

	switch (rt.attrib3.tile_mode) {
		case Prospero::TileMode::kLinear:
		case Prospero::TileMode::kStandard4KB:
		case Prospero::TileMode::kStandard64KB:
		case Prospero::TileMode::kDepth:
		case Prospero::TileMode::kRenderTarget:
			tile = !RenderIsColorTileModeLinear(rt.attrib3.tile_mode);
			break;
		default: EXIT("unknown tile mode: %u\n", static_cast<uint32_t>(rt.attrib3.tile_mode));
	}
	if (!tile && levels > 1) {
		EXIT("linear mipmapped render targets are unsupported\n");
	}
	if (samples > 1 && (!tile || levels != 1)) {
		EXIT("multisampled render targets require a single-mip tiled surface\n");
	}
	if (texture_tile && samples != 1) {
		EXIT("texture-tiled color render targets do not support multisampling\n");
	}

	width  = rt.attrib2.width + 1;
	height = rt.attrib2.height + 1;
	const auto target_format =
	    TextureGetRenderTargetFormat(rt.info.format, rt.info.channel_type, rt.info.channel_order);
	const auto bytes_per_element = target_format.bytes_per_element;
	if (bytes_per_element == 0) {
		EXIT("render-target format has no valid element size\n");
	}
	const auto transfer_format = ImageOps::RenderTargetTransferFormat(bytes_per_element);
	TileTextureBlockLayout texture_tile_layout {};
	if (texture_tile &&
	    (!TileGetTextureBlockLayout(transfer_format, rt.attrib3.tile_mode, volume,
	                                texture_tile_layout) ||
	     (rt.base.addr & (texture_tile_layout.block.block_size - 1u)) != 0 ||
	     rt.info.fmask_compression_enable || rt.info.fmask_data_compression_disable ||
	     rt.info.fmask_one_frag_mode || rt.info.cmask_fast_clear_enable ||
	     rt.info.dcc_compression_enable || rt.cmask.addr != 0 || rt.fmask.addr != 0 ||
	     rt.dcc_addr.addr != 0 || rt.dcc.data_write_on_dcc_clear_to_reg)) {
		EXIT("unsupported texture-tiled render target: addr=0x%016" PRIx64 " tile=%u"
		     " dimension=%u depth=%u levels=%u layer=%u/%u samples=%u fragments=%u bpe=%u"
		     " cmask=0x%016" PRIx64 " fmask=0x%016" PRIx64 " dcc=0x%016" PRIx64 "\n",
		     rt.base.addr, static_cast<uint32_t>(rt.attrib3.tile_mode), rt.attrib3.dimension,
		     rt.attrib3.depth, levels, view.base_layer, view.image_layers, rt.attrib.num_samples,
		     rt.attrib.num_fragments, bytes_per_element, rt.cmask.addr, rt.fmask.addr,
		     rt.dcc_addr.addr);
	}
	if ((standard64 || depth_tile) &&
	    (rt.attrib3.dimension != 1 || rt.attrib3.depth != 0 ||
	     (depth_tile && (view.base_layer != 0 || view.image_layers != 1)))) {
		EXIT("unsupported 64KB texture-tiled render-target view: dimension=%u depth=%u"
		     " layer=%u/%u\n",
		     rt.attrib3.dimension, rt.attrib3.depth, view.base_layer, view.image_layers);
	}
	// PPSA28068: the linear EULA target and its sampled view must share the padded pitch.
	if (!tile || volume || texture_tile) {
		pitch = TileGetTexturePitch(transfer_format, width, rt.attrib3.tile_mode);
	} else {
		pitch = TileGetRenderTargetPitch(width, bytes_per_element, rt.attrib.num_fragments);
	}
	if (pitch == 0) {
		EXIT("unsupported render-target pitch: width=%u bytes=%u\n", width, bytes_per_element);
	}

	TileSizeOffset    mip_sizes[16] {};
	TilePaddedSize    mip_padded[16] {};
	TileSurfaceLayout volume_layout {};
	uint64_t          backing_size = 0;
	if (volume) {
		const TileSurfaceDescription description {transfer_format,
		                                          rt.attrib3.tile_mode,
		                                          TileSurfaceDimension::Dim3D,
		                                          width,
		                                          height,
		                                          depth,
		                                          levels,
		                                          1};
		if (!tile || !TileGetTiledTextureLayout(description, volume_layout)) {
			EXIT("unsupported 3D render-target layout: %ux%ux%u levels=%u tile=%u\n", width, height,
			     depth, levels, static_cast<uint32_t>(rt.attrib3.tile_mode));
		}
		size         = volume_layout.block_slice_size;
		backing_size = volume_layout.total_size;
	} else if (tile) {
		TileSizeAlign layout {};
		bool          valid_layout = false;
		if (texture_tile) {
			TileGetTextureSize(transfer_format, width, height, levels, rt.attrib3.tile_mode,
			                   &layout, mip_sizes, mip_padded);
			valid_layout = layout.size != 0 && layout.align == texture_tile_layout.block.block_size;
		} else {
			valid_layout =
			    levels == 1 ? TileGetRenderTargetSize(width, height, pitch, bytes_per_element,
			                                          layout, rt.attrib.num_fragments)
			                : TileGetRenderTargetMipLayout(width, height, pitch, bytes_per_element,
			                                               levels, layout, mip_sizes, mip_padded);
		}
		if (!valid_layout) {
			EXIT("unsupported render-target layout: %ux%u pitch=%u bytes=%u levels=%u\n", width,
			     height, pitch, bytes_per_element, levels);
		}
		size = layout.size;
		EXIT_IF(size > UINT32_MAX);
		if (levels == 1) {
			mip_sizes[0]  = {static_cast<uint32_t>(size), 0, 0, 0, 0, 0};
			mip_padded[0] = {pitch, height};
		}
	} else {
		size = static_cast<uint64_t>(pitch) * height * bytes_per_element * samples;
		if (size > UINT32_MAX) {
			EXIT("linear render-target slice exceeds the supported layout size\n");
		}
		mip_sizes[0]  = {static_cast<uint32_t>(size), 0, 0, 0, 0, 0};
		mip_padded[0] = {pitch, height};
	}
	if (size == 0 || (!volume && size > UINT64_MAX / view.image_layers)) {
		EXIT("render-target memory footprint is invalid\n");
	}
	if (!volume) {
		backing_size = size * view.image_layers;
	}
	if (backing_size == 0) {
		EXIT("render-target backing is empty\n");
	}
	if (!GuestRange {rt.base.addr, backing_size}.Valid()) {
		EXIT("render-target backing range is invalid\n");
	}

	const vk::Extent2D view_extent = {std::max(width >> rt.view.current_mip_level, 1u),
	                                  std::max(height >> rt.view.current_mip_level, 1u)};

	auto decision_log_id = g_render_color_log_count.fetch_add(1);
	if (decision_log_id < 128) {
		LOGF("RenderColorTarget: slot=%" PRIu32 " addr=0x%010" PRIx64 " size=0x%016" PRIx64
		     " extent=%ux%ux%u view_mip=%u view_extent=%ux%u levels=%u pitch=%u"
		     " fmt=0x%08" PRIx32 " nfmt=0x%08" PRIx32 " order=0x%08" PRIx32 " samples=%u tile=%s\n",
		     rt_slot, rt.base.addr, backing_size, width, height, depth, rt.view.current_mip_level,
		     view_extent.width, view_extent.height, levels, pitch,
		     static_cast<uint32_t>(rt.info.format), static_cast<uint32_t>(rt.info.channel_type),
		     static_cast<uint32_t>(rt.info.channel_order), samples, tile ? "tiled" : "linear");
	}

	TextureCache::ImageDesc desc {};
	desc.type              = TextureCache::BindingType::RenderTarget;
	desc.info.data         = {rt.base.addr, backing_size};
	desc.info.pixel_format = target_format.format;
	desc.info.guest_format = transfer_format;
	desc.info.type         = image_type;
	desc.info.extent       = {width, height, depth};
	desc.info.resources    = {levels, volume ? 1u : view.image_layers};
	desc.info.pitch        = pitch;
	desc.info.bytes_per_block = bytes_per_element;
	desc.info.samples         = samples;
	desc.info.tile_mode       = rt.attrib3.tile_mode;
	const bool has_dcc        = rt.info.dcc_compression_enable && rt.dcc_addr.addr != 0;
	if (has_dcc) {
		TileSizeAlign metadata_size {};
		(void)TileGetDccSize(width, height, volume ? depth : view.image_layers, bytes_per_element,
		                     levels, rt.attrib3.tile_mode, metadata_size, rt.attrib.num_fragments);
		desc.info.metadata.kind                     = ImageMetadataKind::Dcc;
		desc.info.metadata.range                    = {rt.dcc_addr.addr, metadata_size.size};
		desc.info.metadata.dcc_clear_word           = rt.clear_word0.word0;
		desc.info.metadata.dcc_clear_register_valid = true;
		desc.info.metadata.dcc_alpha_msb            = DccAlphaOnMsb(rt.info);
	}
	for (uint32_t level = 0; level < levels; level++) {
		if (volume) {
			const auto& mip             = volume_layout.mips[level];
			desc.info.mip_layout[level] = {
			    mip.offset,
			    mip.size,
			    mip.padded_width,
			    mip.padded_height,
			};
			continue;
		}
		const auto level_offset =
		    mip_sizes[level].src_size != 0 ? mip_sizes[level].src_offset : mip_sizes[level].offset;
		const auto level_size =
		    static_cast<uint64_t>(mip_sizes[level].src_size != 0 ? mip_sizes[level].src_size
		                                                         : mip_sizes[level].size) *
		    view.image_layers;
		desc.info.mip_layout[level] = {
		    level_offset,
		    level_size,
		    mip_padded[level].width,
		    mip_padded[level].height,
		};
	}
	desc.view_info.format = target_format.format;
	if (is_1d) {
		desc.view_info.type =
		    view.layer_count == 1 ? vk::ImageViewType::e1D : vk::ImageViewType::e1DArray;
	} else {
		desc.view_info.type =
		    view.layer_count == 1 ? vk::ImageViewType::e2D : vk::ImageViewType::e2DArray;
	}
	desc.view_info.aspect      = vk::ImageAspectFlagBits::eColor;
	desc.view_info.base_level  = rt.view.current_mip_level;
	desc.view_info.level_count = 1;
	desc.view_info.base_layer  = view.base_layer;
	desc.view_info.layer_count = view.layer_count;
	desc.view_info.usage       = vk::ImageUsageFlagBits::eColorAttachment;
	r.desc                     = std::move(desc);
	r.guest_mip_level          = rt.view.current_mip_level;
	r.guest_array_layer        = view.base_layer;
	r.export_mapping           = target_format.export_mapping;
	return true;
}
} // namespace viejo

extern std::jmp_buf* g_salida;
extern std::string   g_texto;

using namespace Libs::Graphics;

namespace {
struct Res {
	bool        fatal = false, salida = false;
	std::string texto;
	RenderColorInfo r;
};
// (Sin objetos con destructor vivos entre setjmp y la salida: el resultado vive fuera.)
template <class F>
void Corre(F&& f, Res& out) {
	std::jmp_buf jb;
	g_salida = &jb;
	if (setjmp(jb) == 0) {
		out.salida = f(out.r);
	} else {
		out.fatal = true;
		out.texto = g_texto;
	}
	g_salida = nullptr;
}
bool IgualInfo(const ImageInfo& a, const ImageInfo& b) { // (campo a campo: sin bytes de relleno)
	const auto gr = [](const GuestRange& x, const GuestRange& y) { return x.address == y.address && x.size == y.size; };
	return gr(a.data, b.data) && gr(a.stencil, b.stencil) && a.metadata == b.metadata &&
	       a.htile_clear_mask == b.htile_clear_mask && a.pixel_format == b.pixel_format && a.guest_format == b.guest_format &&
	       a.type == b.type && a.extent == b.extent && a.resources == b.resources && a.pitch == b.pitch &&
	       a.bytes_per_block == b.bytes_per_block && a.samples == b.samples && a.tile_mode == b.tile_mode &&
	       a.bgra16 == b.bgra16 && a.mip_layout == b.mip_layout;
}
bool Igual(const RenderColorInfo& a, const RenderColorInfo& b) {
	return a.target_slot == b.target_slot && a.guest_mip_level == b.guest_mip_level &&
	       a.guest_array_layer == b.guest_array_layer && a.export_mapping.packed == b.export_mapping.packed &&
	       a.image_id == b.image_id && IgualInfo(a.desc.info, b.desc.info) && a.desc.view_info == b.desc.view_info &&
	       a.desc.type == b.desc.type;
}
const uint32_t kLayouts[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 18, 19, 31, 34, 35, 36, 37, 38, 39, 40, 41};
const uint32_t kTypes[]   = {0, 1, 4, 5, 6, 7};
const uint32_t kTiles[]   = {0x00, 0x01, 0x05, 0x09, 0x11, 0x18, 0x1b, 0x1b, 0x1b, 0x1b, 0x1b, 0x00};
} // namespace

int main(int argc, char** argv) {
	const uint64_t casos   = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200000;
	const uint64_t semilla = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	uint64_t dif = 0, dif_control = 0, decodificados = 0, fatales = 0, vacios = 0;
	for (int control = 0; control < 2; ++control) {
		std::mt19937_64 r(semilla);
		for (uint64_t caso = 0; caso < casos; ++caso) {
			static HW::Context ctx; // (grande: uno; cada caso lo rellena entero)
			ctx = HW::Context {};
			const uint32_t slot = static_cast<uint32_t>(r() % 8);
			ctx.SetRenderTargetMask(static_cast<uint32_t>(r()));
			HW::ColorBase base;
			base.addr = (r() % 6 == 0) ? 0 : ((r() % (uint64_t {1} << 36)) & ~uint64_t {0xffff});
			ctx.SetColorBase(slot, base);
			HW::ColorView view;
			view.base_array_slice_index = static_cast<uint32_t>(r() % 4);
			view.last_array_slice_index = view.base_array_slice_index + static_cast<uint32_t>(r() % 3);
			view.current_mip_level      = 0; // (se ajusta tras los mips)
			ctx.SetColorView(slot, view);
			HW::ColorInfo info;
			info.format        = static_cast<Prospero::ChannelLayout>(kLayouts[r() % std::size(kLayouts)]);
			info.channel_type  = static_cast<Prospero::ChannelType>(kTypes[r() % std::size(kTypes)]);
			info.channel_order = static_cast<Prospero::ChannelOrder>(r() % 4);
			info.dcc_compression_enable = (r() % 3) == 0;
			info.cmask_fast_clear_enable = (r() % 10) == 0;
			ctx.SetColorInfo(slot, info);
			HW::ColorAttrib at;
			at.num_fragments = (r() % 4) == 0 ? static_cast<uint32_t>(r() % 4) : 0;
			at.num_samples   = (r() % 16) == 0 ? static_cast<uint32_t>(r() % 4) : at.num_fragments;
			ctx.SetColorAttrib(slot, at);
			HW::ColorAttrib2 at2;
			at2.width          = static_cast<uint32_t>(r() % 4096);
			at2.height         = static_cast<uint32_t>(r() % 2160);
			at2.num_mip_levels = (r() % 4) == 0 ? static_cast<uint32_t>(r() % 6) : 0;
			ctx.SetColorAttrib2(slot, at2);
			HW::ColorAttrib3 at3;
			at3.tile_mode = static_cast<Prospero::TileMode>(kTiles[r() % std::size(kTiles)]);
			at3.dimension = (r() % 12) == 0 ? static_cast<uint32_t>(r() % 3) : 1;
			if (at3.dimension == 0) at2.height = 0;
			at3.depth     = at3.dimension == 2 ? static_cast<uint32_t>(r() % 8) : 0;
			ctx.SetColorAttrib3(slot, at3);
			ctx.SetColorAttrib2(slot, at2);
			view.current_mip_level = (r() % 16) == 0 ? static_cast<uint32_t>(r() % 3) : static_cast<uint32_t>(r() % (at2.num_mip_levels + 1));
			if ((r() % 8) != 0) view.last_array_slice_index = view.base_array_slice_index; // (casi siempre una capa)
			ctx.SetColorView(slot, view);
			HW::ColorClearWord0 cw;
			cw.word0 = static_cast<uint32_t>(r());
			ctx.SetColorClearWord0(slot, cw);
			HW::ColorDccAddr da;
			da.addr = (r() % 2) ? ((r() % (uint64_t {1} << 36)) & ~uint64_t {0xff}) : 0;
			ctx.SetColorDccAddr(slot, da);
			const uint32_t offset = (r() % 4) == 0 ? static_cast<uint32_t>(r() % 3) : 0;
			const bool     ignore = (r() % 5) == 0;
			Res a, b;
			Corre([&](RenderColorInfo& o) { return viejo::Decod(ctx, o, offset, slot, ignore); }, a);
			Corre([&](RenderColorInfo& o) { return DecodificaRenderColorTarget(ctx, o, offset, slot, ignore); }, b);
			if (control == 1 && b.salida && !b.fatal) b.r.desc.info.pitch ^= 1u; // (control: un campo cambiado)
			const bool igual = a.fatal == b.fatal && a.texto == b.texto && a.salida == b.salida && (a.fatal || Igual(a.r, b.r));
			if (control == 0) {
				if (a.fatal) ++fatales;
				else if (a.salida) ++decodificados;
				else ++vacios;
			}
			if (getenv("TEXTOS") && a.fatal && control == 0) std::printf("F %s", a.texto.c_str());
			if (!igual && control == 0 && dif < 3) std::printf("dif: fatal %d/%d salida %d/%d texto [%s] / [%s] r %d\n", a.fatal, b.fatal, a.salida, b.salida, a.texto.c_str(), b.texto.c_str(), Igual(a.r, b.r) ? 1 : 0);
			if (!igual) ++(control == 0 ? dif : dif_control);
		}
	}
	std::printf("[decodifica-color] semilla %llu: %llu casos (decodificados %llu, sin salida %llu, salida fatal igual en las "
	            "dos %llu): DIFERENCIAS %llu; control (campo cambiado): %llu -> %s\n",
	            (unsigned long long)semilla, (unsigned long long)casos, (unsigned long long)decodificados,
	            (unsigned long long)vacios, (unsigned long long)fatales, (unsigned long long)dif,
	            (unsigned long long)dif_control, dif_control != 0 ? "DETECTADO" : "NO DETECTADO");
	const bool ok = dif == 0 && dif_control != 0;
	std::printf(ok ? "RESULTADO: OK\n" : "RESULTADO: FALLO\n");
	return ok ? 0 : 1;
}
