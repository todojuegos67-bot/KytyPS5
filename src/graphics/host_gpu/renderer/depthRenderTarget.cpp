#include "graphics/host_gpu/renderer/depthRenderTarget.h"
#include "graphics/host_gpu/renderer/decodificaProfundidad.h" // (mt paso 5b.2b)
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

namespace Libs::Graphics {

void RenderExecutor::ResolveRenderDepthTarget(CommandBuffer& buffer, RenderDepthInfo& r) {
	KYTY_PROFILER_FUNCTION();
	if (!DecodificaRenderDepthTarget(buffer.GetGraphics(), buffer.GetRegisters(), r)) {
		return; // (mt paso 5b.2b: decodificacion en decodificaProfundidad.cpp)
	}
	auto& cache = m_context.GetTextureCache();
	r.image_id = cache.FindImage(r.desc);
	BindRenderTarget(r.image_id);
	// (F5 pase 2, B1) Para DsShadowCopyLayer: la imagen que usa de verdad este draw como profundidad.
	m_ds_last_depth_id   = r.image_id;
	m_ds_last_depth_addr = buffer.GetRegisters().GetDepthRenderTarget().z_write_base_addr;
	++m_ds_last_depth_seq;
}

bool RenderExecutor::DepthStencilCopy(CommandBuffer& buffer) {
	const auto& hw       = buffer.GetRegisters();
	const auto& z        = hw.GetDepthRenderTarget();
	const auto& override = hw.GetDepthRenderOverride();
	if (hw.GetColorControl().mode != 0) {
		return false;
	}
	const bool depth_copy = override.force_z_dirty && override.force_z_valid &&
	                        z.z_info.format != Prospero::DepthFormat::kInvalid &&
	                        z.z_read_base_addr != 0 && z.z_write_base_addr != 0 &&
	                        z.z_read_base_addr != z.z_write_base_addr;
	const bool stencil_copy = override.force_stencil_dirty && override.force_stencil_valid &&
	                          z.stencil_info.format != Prospero::StencilFormat::kInvalid &&
	                          z.stencil_read_base_addr != 0 && z.stencil_write_base_addr != 0 &&
	                          z.stencil_read_base_addr != z.stencil_write_base_addr;
	if (!depth_copy && !stencil_copy) {
		return false;
	}

	auto  read_desc  = MakeDepthTargetDesc(buffer.GetGraphics(), z);
	auto  write_desc = MakeDepthTargetDesc(buffer.GetGraphics(), z, true);
	auto& cache      = m_context.GetTextureCache();
	const auto read_id = cache.FindImage(read_desc);
	BindRenderTarget(read_id);
	const auto write_id = cache.FindImage(write_desc);
	BindRenderTarget(write_id);
	cache.UpdateImage(read_id);
	cache.UpdateImage(write_id);
	cache.MarkGpuWritten(write_id);
	auto& source      = cache.GetImage(read_id);
	auto& destination = cache.GetImage(write_id);
	EXIT_IF(read_id == write_id || source.backing.format != destination.backing.format);

	auto& scheduler = m_context.GetCommandScheduler();
	scheduler.EndRendering();
	const auto command = scheduler.Current().Handle();
	const ImageSubresourceRange range {read_desc.view_info.base_level, 1,
	                                  read_desc.view_info.base_layer,
	                                  read_desc.view_info.layer_count};
	source.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead,
	               range, command);
	destination.Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite,
	                    range, command);
	std::array<vk::ImageCopy, 2> regions {};
	uint32_t                   count = 0;
	for (const auto aspect: {vk::ImageAspectFlagBits::eDepth, vk::ImageAspectFlagBits::eStencil}) {
		if ((aspect == vk::ImageAspectFlagBits::eDepth && !depth_copy) ||
		    (aspect == vk::ImageAspectFlagBits::eStencil && !stencil_copy)) {
			continue;
		}
		auto& region = regions[count++];
		region.srcSubresource = {aspect, range.base_level, range.base_layer,
		                         range.layer_count};
		region.dstSubresource = region.srcSubresource;
		region.extent = write_desc.info.extent;
	}
	command.copyImage(source.backing.image, vk::ImageLayout::eTransferSrcOptimal,
	                  destination.backing.image, vk::ImageLayout::eTransferDstOptimal,
	                  count, regions.data());
	return true;
}

// (crash9) DB_RENDER_CONTROL.COPY_DEPTH_TO_COLOR / COPY_STENCIL_TO_COLOR: on the console the DB reads the bound depth
// (or stencil) surface and writes it, instead of the pixel shader's export, into color target 0 over the draw's
// pixels (AMD's "depth to color copy", used to get a plain, decompressed copy of the depth as a texture). The game
// draws a full-target rect for it, so here it is the whole-surface copy of the depth image into the color image:
// D32 -> R32 (same 4 bytes, through the device-local utility buffer: a depth aspect cannot be copied straight into a
// color image) or D16 -> R16 (CopyD16). Anything else (stencil, MSAA, other sizes or formats) skips the draw with one
// warning: never a fatal error. True: the draw was consumed.
bool RenderExecutor::DepthToColorCopy(CommandBuffer& buffer) {
	const auto& hw = buffer.GetRegisters();
	const auto& rc = hw.GetRenderControl();
	if (!rc.copy_depth_to_color && !rc.copy_stencil_to_color) {
		return false;
	}
	static std::atomic<uint32_t> s_done {0};
	static std::atomic<uint32_t> s_skipped {0};
	const auto skip = [&](const char* why) {
		const auto n = s_skipped.fetch_add(1, std::memory_order_relaxed);
		if (n < 4) {
			std::printf("[copia-prof-color] draw saltado (%s): depth=%d stencil=%d centroid=%d sample=%u (aviso %u de 4)\n",
			            why, rc.copy_depth_to_color ? 1 : 0, rc.copy_stencil_to_color ? 1 : 0,
			            rc.copy_centroid ? 1 : 0, static_cast<unsigned>(rc.copy_sample), n + 1);
			std::fflush(stdout);
		}
		return true;
	};
	const auto& z = hw.GetDepthRenderTarget();
	if (rc.copy_stencil_to_color) {
		return skip("copia de stencil a color no soportada");
	}
	if (z.z_info.format == Prospero::DepthFormat::kInvalid || z.z_read_base_addr == 0) {
		return skip("sin superficie de profundidad");
	}
	RenderColorInfo color {};
	ResolveRenderColorTarget(buffer, color, 0, 0, true, true);
	if (!color.image_id) {
		return skip("sin destino de color");
	}
	auto       read_desc = MakeDepthTargetDesc(buffer.GetGraphics(), z);
	auto&      cache     = m_context.GetTextureCache();
	const auto depth_id  = cache.FindImage(read_desc, false, true);
	if (!depth_id) {
		return skip("profundidad no encontrada");
	}
	BindRenderTarget(depth_id);
	cache.UpdateImage(depth_id);
	cache.UpdateImage(color.image_id);
	auto& depth = cache.GetImage(depth_id);
	auto& dest  = cache.GetImage(color.image_id);
	if (depth_id == color.image_id || dest.info.IsDepth() || !depth.info.IsDepth()) {
		return skip("destino no es de color");
	}
	if (depth.backing.samples != 1 || dest.backing.samples != 1) {
		return skip("MSAA");
	}
	if (depth.info.extent != dest.info.extent || depth.info.resources.layers != dest.info.resources.layers) {
		return skip("tamanos distintos");
	}
	const auto transfer = DepthAspectTransferBytes(depth.backing.format);
	const bool d16 = depth.info.bytes_per_block == 2 && dest.info.bytes_per_block == 2 && transfer == 4 &&
	                 depth.info.resources.levels == 1 && dest.info.resources.levels == 1;
	const bool same = !dest.info.IsBlock() && transfer != 0 && transfer == dest.info.bytes_per_block;
	if (!d16 && !same) {
		return skip("formatos de distinto tamano");
	}
	cache.MarkGpuWritten(color.image_id);
	m_context.GetCommandScheduler().EndRendering();
	cache.CopyImage(color.image_id, depth_id);
	if (s_done.fetch_add(1, std::memory_order_relaxed) == 0) {
		std::printf("[copia-prof-color] copia de profundidad a color hecha en la GPU: %ux%u, %u capas, formato vk %d -> %d (%s); "
		            "primera vez, sin mas avisos\n",
		            depth.info.extent.width, depth.info.extent.height, depth.info.resources.layers,
		            static_cast<int>(depth.backing.format), static_cast<int>(dest.backing.format), d16 ? "D16->R16" : "por bufer");
		std::fflush(stdout);
	}
	return true;
}

vk::ImageAspectFlags RenderDepthInfo::AttachmentWriteAspects() const {
	const auto format = desc.view_info.format;
	if (format == vk::Format::eUndefined) {
		return {};
	}

	const auto           available = ImageViewOps::DepthAspectMask(format);
	vk::ImageAspectFlags writes {};
	if ((available & vk::ImageAspectFlagBits::eDepth) &&
	    (depth_load_clear_enable || depth_write_enable)) {
		writes |= vk::ImageAspectFlagBits::eDepth;
	}
	if (!(available & vk::ImageAspectFlagBits::eStencil)) {
		return writes;
	}

	const auto face_writes = [&](const PipelineStencilStaticState&  state,
	                             const PipelineStencilDynamicState& dynamic) {
		if (dynamic.writeMask == 0) {
			return false;
		}
		bool can_pass = state.compareOp != vk::CompareOp::eNever;
		bool can_fail = state.compareOp != vk::CompareOp::eAlways;
		if (dynamic.compareMask == 0) {
			switch (state.compareOp) {
				case vk::CompareOp::eEqual:
				case vk::CompareOp::eLessOrEqual:
				case vk::CompareOp::eGreaterOrEqual:
				case vk::CompareOp::eAlways:
					can_pass = true;
					can_fail = false;
					break;
				case vk::CompareOp::eNever:
				case vk::CompareOp::eLess:
				case vk::CompareOp::eGreater:
				case vk::CompareOp::eNotEqual:
					can_pass = false;
					can_fail = true;
					break;
				default: break;
			}
		}
		const bool depth_pass = !depth_test_enable || depth_compare_op != vk::CompareOp::eNever;
		const bool depth_fail = depth_test_enable && depth_compare_op != vk::CompareOp::eAlways;
		return (can_fail && state.failOp != vk::StencilOp::eKeep) ||
		       (can_pass && depth_pass && state.passOp != vk::StencilOp::eKeep) ||
		       (can_pass && depth_fail && state.depthFailOp != vk::StencilOp::eKeep);
	};
	if (stencil_clear_enable || stencil_meta_clear_enable ||
	    (stencil_test_enable && (face_writes(stencil_static_front, stencil_dynamic_front) ||
	                             face_writes(stencil_static_back, stencil_dynamic_back)))) {
		writes |= vk::ImageAspectFlagBits::eStencil;
	}
	return writes;
}

} // namespace Libs::Graphics
