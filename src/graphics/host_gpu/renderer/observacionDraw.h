#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_OBSERVACIONDRAW_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_OBSERVACIONDRAW_H_
// (kyty-base-multihilo, paso 5-1b) Lo que leen los ganchos de observacion de una draw (renderDraw.cpp ObservaDraw): las
// dos etapas (programa y recursos), si hay pixel shader activo, los destinos de color y el de profundidad. Sin copias:
// referencias a lo que ya tiene quien llama (el camino de siempre: DrawRenderState; el orquestador: lo capturado por el
// traductor, que vive hasta ejecutar el segmento).
#include "graphics/host_gpu/renderer/colorRenderTarget.h"
#include "graphics/host_gpu/renderer/depthRenderTarget.h"
#include "graphics/shader/shader.h"

#include <span>

namespace Libs::Graphics {

struct ObservacionDraw {
	const ShaderStageRuntime*        vs        = nullptr;
	bool                             ps_active = false;
	const ShaderStageRuntime*        ps        = nullptr;
	std::span<const RenderColorInfo> colors;
	const RenderDepthInfo*           depth = nullptr;
};

// Hilo de render (camino de siempre o materializacion del orquestador).
void ObservaDraw(const ObservacionDraw& o);

} // namespace Libs::Graphics

#endif
