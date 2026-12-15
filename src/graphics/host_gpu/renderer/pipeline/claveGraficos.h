#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PIPELINE_CLAVEGRAFICOS_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PIPELINE_CLAVEGRAFICOS_H_
// (kyty-base-multihilo, paso 5b.2a) La clave del pipeline de graficos, en su propia unidad (docs/DISENO-MULTIHILO.md §18).
// Es el bloque de PipelineCache::CreateGraphicsPipelineImpl tal cual, sin `image_id`: quien llama dice si hay imagen de
// profundidad (`depth_con_imagen`) y comprueba las de color. Asi la puede construir tambien un traductor (con lo que le da
// el sondeo: formatos, muestras, slots) y buscarla sin cerrojo. Con KYTY_MT=0 la ruta de siempre llama a esto con
// `bool(depth.image_id)` tras sus comprobaciones: misma clave (tests/ClaveGraficosTest.cpp: contra la copia literal del
// bloque anterior).
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"

#include <span>

namespace Libs::Graphics {

// Lo que la clave lee del dispositivo (antes m_graphics).
struct ClaveGraficosLimites {
	vk::SampleCountFlags no_attachments_sample_counts {}; // limits.framebufferNoAttachmentsSampleCounts
	bool                 sample_rate_shading = false;     // GraphicContext::sample_rate_shading_enabled
};

[[nodiscard]] vk::PolygonMode ResolvePolygonMode(const HW::ModeControl& mode, bool cull_front, bool cull_back);

// Llena `key` (la deja como `{}` primero). Mismas salidas fatales que antes, salvo la de image_id (la hace quien llama).
void ConstruyeClaveGraficos(ClaveGraficos& key, std::span<const RenderColorInfo> colors, const RenderDepthInfo& depth,
                            bool depth_con_imagen, const HW::Context& ctx, const ShaderVertexInputInfo& vs_input_info,
                            const ShaderPixelInputInfo* ps_input_info, vk::PrimitiveTopology topology,
                            bool primitive_restart_enable, uint64_t vs_id, uint64_t ps_id, bool native_bindings,
                            const ClaveGraficosLimites& limites);

} // namespace Libs::Graphics

#endif
