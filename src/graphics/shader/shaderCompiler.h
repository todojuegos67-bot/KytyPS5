#ifndef EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_SHADERCOMPILER_H_
#define EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_SHADERCOMPILER_H_

#include "graphics/shader/shader.h"

#include <span>
#include <vector>

namespace Libs::Graphics {

namespace HW {
class Context;
class UserConfig;
} // namespace HW

struct ShaderParams {
	std::span<const uint32_t> code;
	std::vector<uint32_t>     user_data;
	uint64_t                  hash = 0;
	std::span<const uint32_t> back_code;

	[[nodiscard]] uint64_t Base() const {
		return reinterpret_cast<uint64_t>(code.data());
	}
};

void BuildStageStaticKey(const ShaderVertexInputInfo& input_info, std::vector<uint32_t>& key);
void BuildStageStaticKey(const ShaderPixelInputInfo& input_info, std::vector<uint32_t>& key);
void BuildStageStaticKey(const ShaderComputeInputInfo& input_info, std::vector<uint32_t>& key);

ShaderParams PrepareProgram(const HW::VertexShaderInfo& regs, const HW::Context& context,
                            const HW::UserConfig& user_config, ShaderVertexInputInfo& input_info);
ShaderParams PrepareProgram(
    const HW::PixelShaderInfo& regs, const HW::ShaderRegisters& sh,
    std::span<const Prospero::ColorComponentMapping, 8> target_export_mapping,
    ShaderPixelInputInfo&                               input_info);
ShaderParams PrepareProgram(const HW::ComputeShaderInfo& regs, const HW::ShaderRegisters& sh,
                            ShaderComputeInputInfo& input_info);
// The same into a caller's params (one per draw or dispatch: its user-data vector is reused).
void PrepareProgramInto(const HW::ComputeShaderInfo& regs, const HW::ShaderRegisters& sh,
                        ShaderComputeInputInfo& input_info, ShaderParams& params);
void PrepareProgramInto(const HW::VertexShaderInfo& regs, const HW::Context& context,
                        const HW::UserConfig& user_config, ShaderVertexInputInfo& input_info,
                        ShaderParams& params);
void PrepareProgramInto(const HW::PixelShaderInfo& regs, const HW::ShaderRegisters& sh,
                        std::span<const Prospero::ColorComponentMapping, 8> target_export_mapping,
                        ShaderPixelInputInfo& input_info, ShaderParams& params);
// (mt paso 5-1b, T) Como PrepareProgramInto, sin cerrojo y sin leer memoria que falla: comprueba antes el programa (y su
// mitad GS) en la copia sin cerrojo de los programas registrados. False: no se puede sin el hilo de render (corte).
[[nodiscard]] bool PrepareProgramIntoMt(const HW::VertexShaderInfo& regs, const HW::Context& context,
                                        const HW::UserConfig& user_config, ShaderVertexInputInfo& info, ShaderParams& params);
[[nodiscard]] bool PrepareProgramIntoMt(const HW::PixelShaderInfo& regs, const HW::ShaderRegisters& sh,
                                        std::span<const Prospero::ColorComponentMapping, 8> target_export_mapping,
                                        ShaderPixelInputInfo& ps_info, ShaderParams& params);
[[nodiscard]] bool PrepareProgramIntoMt(const HW::ComputeShaderInfo& regs, const HW::ShaderRegisters& sh,
                                        ShaderComputeInputInfo& info, ShaderParams& params);

} // namespace Libs::Graphics

#endif /* EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_SHADERCOMPILER_H_ */
