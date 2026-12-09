#include "graphics/host_gpu/renderer/upscaler/upscaleOptions.h"

#include <algorithm>
#include <cstdlib>
#include <string>

namespace Libs::Graphics::UpscaleOptions {
namespace {

std::string Env(const char* name) {
	const char* value = std::getenv(name);
	std::string text  = value != nullptr ? value : "";
	std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return text;
}

} // namespace

int Quality() {
	static const int quality = [] {
		const auto v = Env("KYTY_UPSCALE_QUALITY");
		if (v == "native" || v == "dlaa" || v == "aa") return 0;
		if (v == "quality") return 1;
		if (v == "balanced") return 2;
		if (v == "performance") return 3;
		if (v == "ultraperf" || v == "ultraperformance" || v == "ultra_performance") return 4;
		return -1;
	}();
	return quality;
}

float Sharpness() {
	static const float amount = [] {
		const char* value = std::getenv("KYTY_UPSCALE_SHARPNESS");
		return value != nullptr && *value != '\0' ? std::clamp(static_cast<float>(std::atof(value)), 0.0f, 1.0f) : 0.0f;
	}();
	return amount;
}

FrameGenBackend Backend() {
	static const FrameGenBackend backend = [] {
		const char* value = std::getenv("KYTY_FRAMEGEN");
		if (value == nullptr || std::atoi(value) <= 0) return FrameGenBackend::None;
		const auto v = Env("KYTY_FRAMEGEN_BACKEND");
		return v == "dlssg" || v == "dlss" ? FrameGenBackend::Dlssg : FrameGenBackend::Fsr;
	}();
	return backend;
}

int Generated() {
	static const int generated = [] {
		const char* value = std::getenv("KYTY_FRAMEGEN");
		const int   n     = value != nullptr ? std::atoi(value) : 0;
		switch (Backend()) {
			case FrameGenBackend::Dlssg: return std::clamp(n, 1, 5);
			case FrameGenBackend::Fsr: return std::clamp(n, 1, 3); // the FidelityFX swapchain's (patched) maximum
			default: return 0;
		}
	}();
	return generated;
}

} // namespace Libs::Graphics::UpscaleOptions
