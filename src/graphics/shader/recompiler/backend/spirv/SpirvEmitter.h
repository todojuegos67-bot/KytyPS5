#ifndef EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_RECOMPILER_SPIRVEMITTER_H_
#define EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_RECOMPILER_SPIRVEMITTER_H_

#include "common/common.h"
#include "common/stringUtils.h"
#include "graphics/shader/recompiler/ir/ShaderIR.h"

#include <vector>

namespace Libs::Graphics::ShaderRecompiler::Spirv {

void AnalyzeProgramRequirements(IR::Program& program);

std::vector<uint32_t> EmitProgram(const IR::Program& program,
                                  ShaderStageInputInfo input_info);

// Whether the GPU has subgroup quad operations in pixel shaders (default: yes), set with the device before anything is
// translated: DPP quad_perm moves in pixel shaders read by them, or by shuffles without them.
void SetPixelQuadOperations(bool supported);
[[nodiscard]] bool PixelQuadOperations(); // (ram-23: the prefetch cache's key)

// The emitter's per-thread scratch (its last programs' definitions, the builder's pooled sections) back to the heap.
void ReleaseThreadScratch();

} // namespace Libs::Graphics::ShaderRecompiler::Spirv

#endif /* EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_RECOMPILER_SPIRVEMITTER_H_ */
