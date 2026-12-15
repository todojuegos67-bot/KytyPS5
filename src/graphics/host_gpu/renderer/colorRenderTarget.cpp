#include "graphics/host_gpu/renderer/colorRenderTarget.h"
#include "graphics/host_gpu/renderer/decodificaColor.h" // (mt paso 5b.2b)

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

namespace Libs::Graphics {

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
void RenderExecutor::ResolveRenderColorTarget(CommandBuffer& buffer, RenderColorInfo& r,
                                              uint32_t         render_target_slice_offset,
                                              uint32_t rt_slot, bool ignore_target_mask,
                                              bool exact_format) {
	KYTY_PROFILER_FUNCTION();
	if (!DecodificaRenderColorTarget(buffer.GetRegisters(), r, render_target_slice_offset, rt_slot, ignore_target_mask)) {
		return; // (mt paso 5b.2b: decodificacion en decodificaColor.cpp)
	}
	auto& texture_cache = m_context.GetTextureCache();
	r.image_id          = texture_cache.FindImage(r.desc, exact_format);
	BindRenderTarget(r.image_id);
}

} // namespace Libs::Graphics
