#ifndef EMULATOR_INCLUDE_EMULATOR_GRAPHICS_GUEST_GPU_COLOR_EXPORT_H_
#define EMULATOR_INCLUDE_EMULATOR_GRAPHICS_GUEST_GPU_COLOR_EXPORT_H_

#include <cstdint>
#include <cstdlib>

// Colour export rules of RDNA (gfx10+) that the translation must follow. Pure functions, shared by
// the SPIR-V emitter, the pipeline key and tools/colorexport-sim (the simulation that checks them).
namespace Libs::Graphics::Prospero {

// SPI_SHADER_COL_FORMAT value of an MRT.
enum : uint32_t {
	kColFormatZero    = 0,
	kColFormat32R     = 1,
	kColFormat32GR    = 2,
	kColFormat32AR    = 3,
	kColFormatFp16    = 4,
	kColFormatUnorm16 = 5,
	kColFormatSnorm16 = 6,
	kColFormatUint16  = 7,
	kColFormatSint16  = 8,
	kColFormat32Abgr  = 9,
};

// Which export dword feeds logical component `component` (0 = R .. 3 = A) of an uncompressed MRT
// export, or -1 when the component is not exported (the default 0 / 1 then stands).
// SPI_SHADER_32_AR on gfx10+ takes R and A from the first two dwords (the shader exports them with
// en = 0x3, A in the second VGPR); 32_R and 32_GR carry only R / RG, so a missing component keeps
// its default (0, alpha 1.0) also as the blend source alpha; the others take component n from dword n.
constexpr int ExportDwordForComponent(uint32_t col_format, uint32_t en, uint32_t component) {
	if (component >= 4u) {
		return -1;
	}
	switch (col_format) {
		case kColFormatZero: return -1;
		// Only the components the format carries; EN bits beyond them export nothing.
		case kColFormat32R: return component == 0u && (en & 1u) != 0u ? 0 : -1;
		case kColFormat32GR:
			return component < 2u && ((en >> component) & 1u) != 0u ? static_cast<int>(component) : -1;
		case kColFormat32AR:
			if (component == 0u) {
				return (en & 1u) != 0u ? 0 : -1;
			}
			return component == 3u && (en & 2u) != 0u ? 1 : -1;
		default:
			return ((en >> component) & 1u) != 0u ? static_cast<int>(component) : -1;
	}
}

// CB_TARGET_MASK and CB_SHADER_MASK nibbles of one MRT: the colour block writes a component only
// when both enable it. KYTY_CB_SHADER_MASK=0 goes back to the target mask alone.
inline bool HonorCbShaderMask() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_CB_SHADER_MASK");
		return value == nullptr || value[0] != '0';
	}();
	return on;
}

constexpr uint32_t EffectiveMrtWriteMask(uint32_t target_nibble, uint32_t shader_nibble,
                                         bool honor_shader_mask) {
	return (target_nibble & (honor_shader_mask ? shader_nibble : 0xfu)) & 0xfu;
}

} // namespace Libs::Graphics::Prospero

#endif
