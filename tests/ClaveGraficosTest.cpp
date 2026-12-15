// (kyty-base-multihilo, paso 5b.2a) Igualdad de la clave del pipeline de graficos: claveGraficos.cpp (la ruta nueva, que
// usan CreateGraphicsPipelineImpl y el traductor) frente a una COPIA LITERAL del bloque anterior de
// CreateGraphicsPipelineImpl (0ce840570) y de su ResolvePolygonMode, sobre muchas entradas sinteticas de las estructuras
// reales (RenderColorInfo, RenderDepthInfo, HW::Context, ShaderVertexInputInfo, ShaderPixelInputInfo). Control: un campo
// cambiado a proposito en la ruta nueva tiene que salir como diferencia.
// Se enlaza solo con claveGraficos.cpp (y tests/ClaveGraficosApoyo.cpp: las 3 funciones pequenas que usan las dos rutas).
// Compilar (las mismas -I del emulador; fmt solo cabeceras):
//   clang++ -std=c++20 -O1 -DNOMINMAX -DFMT_HEADER_ONLY -I src -I src/local -I <3rdparty>/fmt/include ... \
//     tests/ClaveGraficosTest.cpp tests/ClaveGraficosApoyo.cpp src/graphics/host_gpu/renderer/pipeline/claveGraficos.cpp
//   ./a.out 300000 <semilla>
#include "graphics/host_gpu/renderer/pipeline/claveGraficos.h"

#include "common/assert.h"
#include "common/logging/log.h"
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/host_gpu/renderer/colorRenderTarget.h"
#include "graphics/host_gpu/renderer/debug.h"
#include "graphics/host_gpu/renderer/depthRenderTarget.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/renderTarget.h"

#include <atomic>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

namespace viejo {
using namespace Libs::Graphics;
using Libs::Graphics::ImageViewOps::DepthAspectMask;
namespace ImageViewOps = Libs::Graphics::ImageViewOps;

vk::PolygonMode ResolvePolygonMode(const HW::ModeControl& mode, bool cull_front, bool cull_back) {
	// CxPrimitiveSetup::PolygonMode disables both per-face modes when it is zero.
	if (mode.poly_mode == 0) {
		return vk::PolygonMode::eFill;
	}
	EXIT_NOT_IMPLEMENTED(mode.poly_mode != 1);
	if (cull_front && cull_back) {
		return vk::PolygonMode::eFill;
	}
	if (!cull_front && !cull_back && mode.polymode_front_ptype != mode.polymode_back_ptype) {
		EXIT("Pipeline: different polygon modes for two visible faces are unsupported\n");
	}
	// Vulkan has one polygon mode. A culled face does not constrain that mode.
	const auto polygon_mode = cull_front ? mode.polymode_back_ptype : mode.polymode_front_ptype;
	switch (polygon_mode) {
		case 0: return vk::PolygonMode::ePoint;
		case 1: return vk::PolygonMode::eLine;
		case 2: return vk::PolygonMode::eFill;
		default: EXIT("Pipeline: invalid polygon mode %u\n", polygon_mode);
	}
}

struct FakeGraphics {
	vk::PhysicalDeviceProperties props {};
	bool                         sample_rate_shading_enabled = false;
	[[nodiscard]] const vk::PhysicalDeviceProperties& GetPhysicalDeviceProperties() const { return props; }
};
struct FakeCommand {
	const HW::Context* c = nullptr;
	[[nodiscard]] const HW::Context& GetRegisters() const { return *c; }
};
using GraphicsPipelineKey = ClaveGraficos;

// La firma y las primeras lineas de CreateGraphicsPipelineImpl; luego el bloque, literal.
ClaveGraficos Clave(std::span<const RenderColorInfo> colors, const RenderDepthInfo& depth,
                    const ShaderVertexInputInfo& vs_input_info, FakeCommand& command,
                    const ShaderPixelInputInfo* ps_input_info, vk::PrimitiveTopology topology,
                    bool primitive_restart_enable, const ShaderProgram& vertex_program,
                    const ShaderProgram& pixel_program, bool native_bindings, FakeGraphics& m_graphics) {
	const bool ps_active = ps_input_info != nullptr;
	const auto color_count = static_cast<uint32_t>(colors.size());

	// (cache-mt) The key is built before m_mutex (it reads only the command's registers and the inputs), so a hit
	// can be found without it; m_mutex and PromoteOptimized come right after, before any lookup, as before.
	auto& ctx = command.GetRegisters();

	const HW::ModeControl& mc = ctx.GetModeControl();

	const auto vs_id = vertex_program.id;
	const auto ps_id = ps_active ? pixel_program.id : 0;

	GraphicsPipelineKey key {};
	key.vs_shader_id            = vs_id;
	key.ps_shader_id            = ps_id;
	key.native_bindings         = native_bindings;
	auto& static_params         = key.static_params;
	auto& rendering             = key.rendering;
	rendering.color_count       = color_count;
	uint32_t attachment_samples = 0;
	for (uint32_t i = 0; i < color_count; i++) {
		EXIT_IF(!colors[i].image_id || colors[i].desc.view_info.format == vk::Format::eUndefined);
		static_params.color_mask[i] = colors[i].export_mapping.ApplyMask(
		    render_target_mask_slot(ctx.GetRenderTargetMask(), colors[i].target_slot));
		rendering.color_formats[i] = colors[i].desc.view_info.format;
		if (attachment_samples == 0) {
			attachment_samples = colors[i].desc.info.samples;
		} else if (attachment_samples != colors[i].desc.info.samples) {
			EXIT("mixed color attachment sample counts are unsupported: %u and %u\n",
			     attachment_samples, colors[i].desc.info.samples);
		}
	}
	const bool with_depth =
	    depth.desc.view_info.format != vk::Format::eUndefined && static_cast<bool>(depth.image_id);
	if (with_depth) {
		const auto aspects       = ImageViewOps::DepthAspectMask(depth.desc.view_info.format);
		rendering.depth_format   = aspects & vk::ImageAspectFlagBits::eDepth
		                               ? depth.desc.view_info.format
		                               : vk::Format::eUndefined;
		rendering.stencil_format = aspects & vk::ImageAspectFlagBits::eStencil
		                               ? depth.desc.view_info.format
		                               : vk::Format::eUndefined;
		if (attachment_samples == 0) {
			attachment_samples = depth.desc.info.samples;
		} else if (attachment_samples != depth.desc.info.samples) {
			EXIT("mixed color/depth sample counts are unsupported: %u and %u\n", attachment_samples,
			     depth.desc.info.samples);
		}
	}
	if (color_count == 0 && !with_depth) {
		attachment_samples = render_sample_count(ctx.GetAaConfig().msaa_num_samples);
		EXIT_IF(!static_cast<bool>(
		    m_graphics.GetPhysicalDeviceProperties().limits.framebufferNoAttachmentsSampleCounts &
		    vulkan_sample_count(attachment_samples)));
	}
	EXIT_IF(attachment_samples == 0 ||
	        vulkan_sample_count(attachment_samples) == vk::SampleCountFlagBits {});

	if (ps_active && depth.depth_test_enable && ps_input_info->ps_execute_on_noop) {
		static std::atomic<uint32_t> log_count {0};
		if (log_count.fetch_add(1, std::memory_order_relaxed) < 16) {
			LOGF("Pipeline: temporary: accepting EXEC_ON_NOOP with depth test enabled\n");
		}
	}

	const auto& clip_control               = ctx.GetClipControl();
	static_params.negative_one_to_one      = !clip_control.dx_clip_space;
	static_params.depth_clip_enable        = clip_control.IsZClipEnabled();
	static_params.topology                 = topology;
	static_params.primitive_restart_enable = primitive_restart_enable;
	static_params.samples                  = attachment_samples;
	static_params.sample_shading_enable =
	    ps_active && attachment_samples > 1 && ps_input_info->ps_sample_shading;
	if (static_params.sample_shading_enable && !m_graphics.sample_rate_shading_enabled) {
		EXIT("Pipeline: sample-rate shading is required but unsupported by the host\n");
	}
	static_params.depth_bounds_test_enable = depth.depth_bounds_test_enable;
	static_params.depth_min_bounds         = depth.depth_min_bounds;
	static_params.depth_max_bounds         = depth.depth_max_bounds;
	static_params.stencil_test_enable      = depth.stencil_test_enable;
	static_params.stencil_front            = depth.stencil_static_front;
	static_params.stencil_back             = depth.stencil_static_back;
	const bool rect_list     = topology == vk::PrimitiveTopology::ePatchList;
	static_params.cull_back  = !rect_list && mc.cull_back;
	static_params.cull_front = !rect_list && mc.cull_front;
	static_params.face       = mc.face;
	static_params.provoking_vtx_last = mc.provoking_vtx_last;
	static_params.polygon_mode =
	    ResolvePolygonMode(mc, static_params.cull_front, static_params.cull_back);

	for (uint32_t i = 0; i < color_count; i++) {
		const auto& rt                        = ctx.GetRenderTarget(colors[i].target_slot);
		const auto& bc                        = ctx.GetBlendControl(colors[i].target_slot);
		static_params.color_srcblend[i]       = bc.color_srcblend;
		static_params.color_comb_fcn[i]       = bc.color_comb_fcn;
		static_params.color_destblend[i]      = bc.color_destblend;
		static_params.alpha_srcblend[i]       = bc.alpha_srcblend;
		static_params.alpha_comb_fcn[i]       = bc.alpha_comb_fcn;
		static_params.alpha_destblend[i]      = bc.alpha_destblend;
		static_params.separate_alpha_blend[i] = bc.separate_alpha_blend;
		static_params.blend_enable[i]         = bc.enable;
		static_params.blend_bypass[i]         = rt.info.blend_bypass;
	}
	if (vs_input_info.stage.program->stage != ShaderType::Mesh) {
		EXIT_IF(vs_input_info.buffers_num < 0 ||
		        vs_input_info.buffers_num > ShaderVertexInputInfo::RES_MAX ||
		        vs_input_info.resources_num < 0 ||
		        vs_input_info.resources_num > ShaderVertexInputInfo::RES_MAX);
		key.vertex_input.binding_count   = static_cast<uint8_t>(vs_input_info.buffers_num);
		key.vertex_input.attribute_count = static_cast<uint8_t>(vs_input_info.resources_num);
		uint32_t attributes_num          = 0;
		for (int binding = 0; binding < vs_input_info.buffers_num; binding++) {
			const auto& buffer = vs_input_info.buffers[binding];
			EXIT_IF(buffer.attr_num < 0 || buffer.attr_num > ShaderVertexInputBuffer::ATTR_MAX);
			attributes_num += static_cast<uint32_t>(buffer.attr_num);
			EXIT_IF(attributes_num > static_cast<uint32_t>(vs_input_info.resources_num));
			key.vertex_input.bindings[binding] = {.stride   = buffer.stride,
			                                      .instance = buffer.fetch_index != 0};
			for (int attribute = 0; attribute < buffer.attr_num; attribute++) {
				const auto index = buffer.attr_indices[attribute];
				EXIT_IF(index < 0 || index >= vs_input_info.resources_num);
				key.vertex_input.attributes[index] = {
				    .offset  = buffer.attr_offsets[attribute],
				    .binding = static_cast<uint8_t>(binding),
				};
			}
		}
		EXIT_IF(attributes_num != static_cast<uint32_t>(vs_input_info.resources_num));
	}

	return key;
}
} // namespace viejo

using namespace Libs::Graphics;

namespace {
const vk::Format kColor[] = {vk::Format::eR8G8B8A8Unorm, vk::Format::eB8G8R8A8Srgb, vk::Format::eR16G16B16A16Sfloat,
                             vk::Format::eR32Uint, vk::Format::eB10G11R11UfloatPack32, vk::Format::eR8Unorm};
const vk::Format kDepth[] = {vk::Format::eD16Unorm, vk::Format::eD32Sfloat, vk::Format::eD24UnormS8Uint,
                             vk::Format::eD32SfloatS8Uint, vk::Format::eD16UnormS8Uint};
} // namespace

int main(int argc, char** argv) {
	const uint64_t casos = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200000;
	uint64_t       dif = 0, dif_control = 0, dif_control2 = 0, con_prof = 0, sin_nada = 0;
	ShaderRecompiler::IR::CompiledShaderInfo prog_vs, prog_mesh;
	prog_vs.stage   = ShaderType::Vertex;
	prog_mesh.stage = ShaderType::Mesh;
	for (int control = 0; control < 3; ++control) { // 0: igualdad; 1: un campo cambiado; 2: profundidad sin imagen dada por buena
		std::mt19937_64 r(argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 12345);
		for (uint64_t caso = 0; caso < casos; ++caso) {
			HW::Context ctx;
			const uint32_t samples = 1u << (r() % 4);
			HW::AaConfig aa;
			aa.msaa_num_samples = static_cast<uint8_t>(r() % 4);
			ctx.SetAaConfig(aa);
			ctx.SetRenderTargetMask(static_cast<uint32_t>(r()));
			HW::ModeControl mc;
			mc.cull_front = r() & 1, mc.cull_back = r() & 1, mc.face = r() & 1, mc.provoking_vtx_last = r() & 1;
			mc.poly_mode = static_cast<uint8_t>(r() % 2);
			mc.polymode_front_ptype = static_cast<uint8_t>(r() % 3);
			mc.polymode_back_ptype  = (r() % 2) ? mc.polymode_front_ptype : static_cast<uint8_t>(r() % 3);
			const auto topo = static_cast<vk::PrimitiveTopology>(r() % 11);
			// (Dos modos distintos con las dos caras visibles es EXIT en las dos rutas: solo si alguna cara se descarta;
			// con ePatchList (rect list) no se descarta ninguna.)
			if (mc.poly_mode == 1 && ((!mc.cull_front && !mc.cull_back) || topo == vk::PrimitiveTopology::ePatchList))
				mc.polymode_back_ptype = mc.polymode_front_ptype;
			ctx.SetModeControl(mc);
			HW::ClipControl cc;
			cc.dx_clip_space = r() & 1, cc.min_z_clip_disable = r() & 1, cc.max_z_clip_disable = r() & 1;
			ctx.SetClipControl(cc);
			const uint32_t ncol = static_cast<uint32_t>(r() % (RENDER_COLOR_ATTACHMENTS_MAX + 1));
			std::vector<RenderColorInfo> colors(ncol);
			for (uint32_t i = 0; i < ncol; ++i) {
				auto& c                  = colors[i];
				c.desc.view_info.format  = kColor[r() % 6];
				c.desc.info.samples      = samples;
				c.target_slot            = static_cast<uint32_t>(r() % 8);
				c.export_mapping.packed  = static_cast<uint8_t>(r());
				c.image_id               = ImageId(static_cast<uint32_t>(r() % 1000));
				HW::BlendControl bc;
				bc.color_srcblend = static_cast<uint8_t>(r() % 20), bc.color_comb_fcn = static_cast<uint8_t>(r() % 5);
				bc.color_destblend = static_cast<uint8_t>(r() % 20), bc.alpha_srcblend = static_cast<uint8_t>(r() % 20);
				bc.alpha_comb_fcn = static_cast<uint8_t>(r() % 5), bc.alpha_destblend = static_cast<uint8_t>(r() % 20);
				bc.separate_alpha_blend = r() & 1, bc.enable = r() & 1;
				ctx.SetBlendControl(c.target_slot, bc);
				HW::ColorInfo ci;
				ci.blend_bypass = r() & 1;
				ctx.SetColorInfo(c.target_slot, ci);
			}
			RenderDepthInfo depth;
			const bool hay_prof = (r() % 3) != 0;
			if (hay_prof) {
				depth.desc.view_info.format = kDepth[r() % 5];
				depth.desc.info.samples     = ncol != 0 ? samples : 1u << (r() % 4);
				depth.image_id              = ImageId(static_cast<uint32_t>(r() % 1000));
			} else if (r() & 1) {
				depth.desc.view_info.format = kDepth[r() % 5]; // (formato sin imagen: sin profundidad)
				depth.desc.info.samples     = ncol != 0 ? samples : 1;
			}
			depth.depth_test_enable        = r() & 1;
			depth.depth_bounds_test_enable = r() & 1;
			depth.depth_min_bounds         = static_cast<float>(r() % 100) / 100.0f;
			depth.depth_max_bounds         = static_cast<float>(r() % 100) / 100.0f;
			depth.stencil_test_enable      = r() & 1;
			depth.stencil_static_front.compareOp = static_cast<vk::CompareOp>(r() % 8);
			depth.stencil_static_back.passOp     = static_cast<vk::StencilOp>(r() % 8);
			ShaderVertexInputInfo vs;
			const bool mesh = (r() % 8) == 0;
			vs.stage.program = mesh ? &prog_mesh : &prog_vs;
			vs.buffers_num   = static_cast<int>(r() % 4);
			int atributos    = 0;
			for (int b = 0; b < vs.buffers_num; ++b) {
				auto& buf      = vs.buffers[b];
				buf.stride     = static_cast<uint32_t>(r() % 64);
				buf.fetch_index = static_cast<uint32_t>(r() % 2);
				buf.attr_num   = static_cast<int>(r() % 3);
				for (int a = 0; a < buf.attr_num; ++a) {
					buf.attr_indices[a] = atributos + a;
					buf.attr_offsets[a] = static_cast<uint32_t>(r() % 32);
				}
				atributos += buf.attr_num;
			}
			vs.resources_num = atributos;
			ShaderPixelInputInfo ps;
			ps.ps_sample_shading  = r() & 1;
			ps.ps_execute_on_noop = r() & 1;
			const bool ps_on      = (r() % 4) != 0;
			const bool restart    = r() & 1;
			ShaderProgram vp {.id = 1 + r() % 100, .module = reinterpret_cast<VkShaderModule>(uintptr_t {1})};
			ShaderProgram pp {.id = 1 + r() % 100, .module = reinterpret_cast<VkShaderModule>(uintptr_t {1})};
			const bool    native = r() & 1;
			// Limites: con 0 color y 0 profundidad hace falta que acepte las muestras del registro (si no, EXIT).
			viejo::FakeGraphics g;
			g.props.limits.framebufferNoAttachmentsSampleCounts = vk::SampleCountFlagBits::e1 | vk::SampleCountFlagBits::e2 |
			                                                      vk::SampleCountFlagBits::e4 | vk::SampleCountFlagBits::e8;
			g.sample_rate_shading_enabled = true;
			if (control == 0 && hay_prof) ++con_prof;
			if (control == 0 && ncol == 0 && !hay_prof) ++sin_nada;
			viejo::FakeCommand cmd {&ctx};
			const ClaveGraficos a = viejo::Clave(colors, depth, vs, cmd, ps_on ? &ps : nullptr, topo, restart, vp, pp, native, g);
			ClaveGraficos b;
			ConstruyeClaveGraficos(b, colors, depth, control == 2 ? depth.desc.view_info.format != vk::Format::eUndefined : static_cast<bool>(depth.image_id), ctx, vs, ps_on ? &ps : nullptr, topo,
			                       restart, vp.id, ps_on ? pp.id : 0, native,
			                       ClaveGraficosLimites {g.props.limits.framebufferNoAttachmentsSampleCounts,
			                                             g.sample_rate_shading_enabled});
			if (control == 1 && ncol > 0) b.static_params.color_mask[0] ^= 1u; // (control: un campo cambiado)
			const bool igual = a == b && std::memcmp(&a.static_params, &b.static_params, sizeof(a.static_params)) == 0;
			if (!igual) ++(control == 0 ? dif : control == 1 ? dif_control : dif_control2);
		}
	}
	std::printf("[clave-graficos] %llu casos (con profundidad %llu, sin adjuntos %llu): DIFERENCIAS %llu; control (campo "
	            "cambiado a proposito): %llu diferencias -> %s; control (profundidad sin imagen dada por buena): %llu -> %s\n",
	            (unsigned long long)casos, (unsigned long long)con_prof, (unsigned long long)sin_nada,
	            (unsigned long long)dif, (unsigned long long)dif_control, dif_control != 0 ? "DETECTADO" : "NO DETECTADO",
	            (unsigned long long)dif_control2, dif_control2 != 0 ? "DETECTADO" : "NO DETECTADO");
	const bool ok = dif == 0 && dif_control != 0 && dif_control2 != 0;
	std::printf(ok ? "RESULTADO: OK\n" : "RESULTADO: FALLO\n");
	return ok ? 0 : 1;
}
