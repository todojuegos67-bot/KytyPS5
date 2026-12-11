#ifndef EMULATOR_SRC_COMMON_PROCONFIG_H_
#define EMULATOR_SRC_COMMON_PROCONFIG_H_

#include <cstdint>
#include <filesystem>

// PS5 Pro mode and its upscalers (--trinity, --pssr-upscaler, --dlss-folder, --dlss-preset, --fsr-folder).
// Kept apart from emulatorConfig.h, which the shader cache's source version hashes: these options
// change no shader translation, so they must not re-key the cache.
namespace Config {

// FSR is FSR 3.1 (built-in, or AMD's DLLs with --fsr-folder); XeSS is Intel XeSS SR (libxess.dll); FSR4 is AMD FSR 4
// (INT8 model in fsr4_shaders/). See graphics/host_gpu/renderer/upscaler/upscaleOptions.h.
enum class PssrUpscaler { Linear, DLSS, FSR, XeSS, FSR4 };

struct ProOptions {
	bool                  pro_enabled   = false;
	PssrUpscaler          pssr_upscaler = PssrUpscaler::Linear;
	std::filesystem::path dlss_folder;
	uint32_t              dlss_preset   = 11; // K (11), L (12), M (13): GetDlssPreset
	std::filesystem::path fsr_folder;
};

// The command line fills it before the emulator starts; read-only afterwards.
ProOptions& MutableProOptions();

bool                         Ps5ProEnabled();
// Wolverine base mode (KYTY_WOLV_UPSCALE_TAA=1, no --trinity): the chosen upscaler replaces the game's own TAA
// dispatch (renderPssr.cpp, TryTaaUpscale). UpscalersEnabled(): Pro mode or this one.
bool                         TaaUpscaleEnabled();
bool                         UpscalersEnabled();
PssrUpscaler                 GetPssrUpscaler();
const std::filesystem::path& GetDlssFolder();
uint32_t                     GetDlssPreset();
const std::filesystem::path& GetFsrFolder();

} // namespace Config

#endif // EMULATOR_SRC_COMMON_PROCONFIG_H_
