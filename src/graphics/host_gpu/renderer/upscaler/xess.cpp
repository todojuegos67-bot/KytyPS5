#include "graphics/host_gpu/renderer/upscaler/xess.h"

#include "common/proConfig.h"
#include "graphics/host_gpu/renderer/upscaler/upscaleOptions.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <type_traits>

#if defined(_WIN32) && defined(KYTY_XESS)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef min
#undef max
#include <xess/xess.h>
#include <xess/xess_vk.h>
#endif

namespace Libs::Graphics::Xess {

bool Wanted() {
	static const bool wanted = Config::UpscalersEnabled() && Config::GetPssrUpscaler() == Config::PssrUpscaler::XeSS;
	return wanted;
}

#if defined(_WIN32) && defined(KYTY_XESS)
namespace {

// libxess.dll's functions, loaded at run time (the emulator starts without it).
struct Api {
	decltype(&xessVKGetRequiredDeviceExtensions) get_device_extensions = nullptr;
	decltype(&xessVKCreateContext)               create_context        = nullptr;
	decltype(&xessVKInit)                        init                  = nullptr;
	decltype(&xessVKExecute)                     execute               = nullptr;
	decltype(&xessSetVelocityScale)              set_velocity_scale    = nullptr;
	decltype(&xessDestroyContext)                destroy_context       = nullptr;
	decltype(&xessGetVersion)                    get_version           = nullptr;
};
Api                   g_api;
VkInstance            g_instance = VK_NULL_HANDLE;
VkPhysicalDevice      g_physical = VK_NULL_HANDLE;
VkDevice              g_device   = VK_NULL_HANDLE;
xess_context_handle_t g_context  = nullptr;
uint32_t              g_out_w = 0, g_out_h = 0, g_max_w = 0, g_max_h = 0;
float                 g_scale[2] {};
bool                  g_failed = false;
uint32_t              g_errors = 0;
VkPhysicalDeviceMutableDescriptorTypeFeaturesEXT g_mutable {};

bool Load() {
	static const bool loaded = [] {
		if (!Wanted()) return false;
		wchar_t exe[MAX_PATH] {};
		GetModuleFileNameW(nullptr, exe, MAX_PATH);
		std::wstring dir(exe);
		dir = dir.substr(0, dir.find_last_of(L"\\/") + 1);
		HMODULE dll = LoadLibraryW((dir + L"libxess.dll").c_str());
		if (dll == nullptr) {
			std::printf("XeSS: libxess.dll not found next to the emulator: PSSR scales linearly\n");
			std::fflush(stdout);
			return false;
		}
		const auto load = [&](auto& function, const char* name) {
			function = reinterpret_cast<std::remove_reference_t<decltype(function)>>(
			    reinterpret_cast<void*>(GetProcAddress(dll, name)));
			return function != nullptr;
		};
		if (!load(g_api.get_device_extensions, "xessVKGetRequiredDeviceExtensions") ||
		    !load(g_api.create_context, "xessVKCreateContext") || !load(g_api.init, "xessVKInit") ||
		    !load(g_api.execute, "xessVKExecute") || !load(g_api.set_velocity_scale, "xessSetVelocityScale") ||
		    !load(g_api.destroy_context, "xessDestroyContext") || !load(g_api.get_version, "xessGetVersion")) {
			std::printf("XeSS: libxess.dll lacks a Vulkan entry point: PSSR scales linearly\n");
			std::fflush(stdout);
			return false;
		}
		xess_version_t version {};
		g_api.get_version(&version);
		std::printf("XeSS: libxess.dll %u.%u.%u loaded\n", version.major, version.minor, version.patch);
		std::fflush(stdout);
		return true;
	}();
	return loaded;
}

xess_quality_settings_t QualityFor(double ratio) {
	switch (UpscaleOptions::Quality()) {
		case 0: return XESS_QUALITY_SETTING_AA;
		case 1: return XESS_QUALITY_SETTING_QUALITY;
		case 2: return XESS_QUALITY_SETTING_BALANCED;
		case 3: return XESS_QUALITY_SETTING_PERFORMANCE;
		case 4: return XESS_QUALITY_SETTING_ULTRA_PERFORMANCE;
		default: break;
	}
	// XeSS 1.3+ scaling: AA 1x, ultra quality plus 1.3x, ultra quality 1.5x, quality 1.7x, balanced 2x,
	// performance 2.3x, ultra performance 3x.
	if (ratio < 1.15) return XESS_QUALITY_SETTING_AA;
	if (ratio < 1.4) return XESS_QUALITY_SETTING_ULTRA_QUALITY_PLUS;
	if (ratio < 1.6) return XESS_QUALITY_SETTING_ULTRA_QUALITY;
	if (ratio < 1.85) return XESS_QUALITY_SETTING_QUALITY;
	if (ratio < 2.15) return XESS_QUALITY_SETTING_BALANCED;
	if (ratio < 2.65) return XESS_QUALITY_SETTING_PERFORMANCE;
	return XESS_QUALITY_SETTING_ULTRA_PERFORMANCE;
}

xess_vk_image_view_info ViewInfo(const Dlss::Resource& r) {
	xess_vk_image_view_info info {};
	info.imageView        = r.view;
	info.image            = r.image;
	info.subresourceRange = r.range;
	info.format           = r.format;
	info.width            = r.width;
	info.height           = r.height;
	return info;
}

void DestroyContext() {
	if (g_context != nullptr) {
		g_api.destroy_context(g_context);
		g_context = nullptr;
	}
	g_out_w = g_out_h = g_max_w = g_max_h = 0;
}

} // namespace

void AddDeviceExtensions(vk::Instance instance, vk::PhysicalDevice physical_device,
                         const std::vector<vk::ExtensionProperties>& available, std::vector<const char*>& extensions) {
	if (!Load()) return;
	uint32_t           count = 0;
	const char* const* names = nullptr;
	if (g_api.get_device_extensions(static_cast<VkInstance>(instance), static_cast<VkPhysicalDevice>(physical_device),
	                                &count, &names) != XESS_RESULT_SUCCESS) {
		std::printf("XeSS: this GPU or driver is not supported: PSSR scales linearly\n");
		std::fflush(stdout);
		g_failed = true;
		return;
	}
	for (uint32_t i = 0; i < count; ++i) {
		const bool has = std::any_of(available.begin(), available.end(),
		                             [&](const auto& e) { return std::strcmp(e.extensionName, names[i]) == 0; });
		const bool added = std::any_of(extensions.begin(), extensions.end(),
		                               [&](const char* e) { return std::strcmp(e, names[i]) == 0; });
		if (!has) {
			std::printf("XeSS: the device lacks %s: PSSR scales linearly\n", names[i]);
			std::fflush(stdout);
			g_failed = true;
			return;
		}
		if (!added) extensions.push_back(names[i]);
	}
}

void* ChainDeviceFeatures(const std::vector<const char*>& extensions, void* next) {
	if (g_failed || !Load()) return next;
	const bool mutable_ext = std::any_of(extensions.begin(), extensions.end(), [](const char* e) {
		return std::strcmp(e, VK_EXT_MUTABLE_DESCRIPTOR_TYPE_EXTENSION_NAME) == 0;
	});
	if (!mutable_ext) return next;
	g_mutable                       = {};
	g_mutable.sType                 = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MUTABLE_DESCRIPTOR_TYPE_FEATURES_EXT;
	g_mutable.mutableDescriptorType = VK_TRUE;
	g_mutable.pNext                 = next;
	return &g_mutable;
}

void OnDevice(vk::Instance instance, vk::PhysicalDevice physical_device, vk::Device device) {
	if (g_failed || !Load()) return;
	g_instance = static_cast<VkInstance>(instance);
	g_physical = static_cast<VkPhysicalDevice>(physical_device);
	g_device   = static_cast<VkDevice>(device);
}

bool Ready() {
	return !g_failed && Load() && g_device != VK_NULL_HANDLE;
}

bool Upscale(vk::CommandBuffer command, const Pssr::Request& request, const Dlss::Inputs& inputs, bool reset) {
	if (!Ready()) return false;
	const uint32_t out_w = inputs.output.width, out_h = inputs.output.height;
	// The game's dynamic resolution moves the render size inside the input image: a context made for the input
	// image's size takes every render size up to it.
	const uint32_t max_w = inputs.color.width, max_h = inputs.color.height;
	if (g_context == nullptr || g_out_w != out_w || g_out_h != out_h || max_w > g_max_w || max_h > g_max_h) {
		if (g_context != nullptr) {
			vk::Device(g_device).waitIdle(); // (a size change)
			DestroyContext();
		}
		if (g_api.create_context(g_instance, g_physical, g_device, &g_context) != XESS_RESULT_SUCCESS) {
			std::printf("XeSS: context not created: PSSR scales linearly\n");
			std::fflush(stdout);
			g_failed = true;
			return false;
		}
		xess_vk_init_params_t init {};
		init.outputResolution = {out_w, out_h};
		init.qualitySetting   = QualityFor(static_cast<double>(out_h) / std::max(request.height, 1u));
		init.initFlags        = XESS_INIT_FLAG_ENABLE_AUTOEXPOSURE;
		if ((request.flags & Pssr::kReverseDepth) != 0) init.initFlags |= XESS_INIT_FLAG_INVERTED_DEPTH;
		if (const auto result = g_api.init(g_context, &init); result != XESS_RESULT_SUCCESS) {
			std::printf("XeSS: init failed (%d): PSSR scales linearly\n", static_cast<int>(result));
			std::fflush(stdout);
			DestroyContext();
			g_failed = true;
			return false;
		}
		g_out_w = out_w;
		g_out_h = out_h;
		g_max_w = max_w;
		g_max_h = max_h;
		g_scale[0] = g_scale[1] = 0.0f;
		reset = true;
		std::printf("XeSS: %ux%u (up to %ux%u) -> %ux%u, quality %d\n", request.width, request.height, max_w, max_h, out_w,
		            out_h, static_cast<int>(init.qualitySetting));
		std::fflush(stdout);
	}
	// PSSR's vectors times motion_scale are render pixels to the previous frame, as XeSS takes them (DLSS's convention).
	if (request.motion_scale[0] != g_scale[0] || request.motion_scale[1] != g_scale[1]) {
		g_scale[0] = request.motion_scale[0];
		g_scale[1] = request.motion_scale[1];
		static const float sign = [] {
			const char* value = std::getenv("KYTY_SR_MV_SIGN");
			return value != nullptr && std::atof(value) < 0 ? -1.0f : 1.0f;
		}();
		g_api.set_velocity_scale(g_context, sign * g_scale[0], sign * g_scale[1]);
	}
	static const float jitter_sign = [] {
		const char* value = std::getenv("KYTY_XESS_JITTER_SIGN");
		return value != nullptr && std::atof(value) < 0 ? -1.0f : 1.0f;
	}();
	xess_vk_execute_params_t exec {};
	exec.colorTexture          = ViewInfo(inputs.color);
	exec.velocityTexture       = ViewInfo(inputs.motion);
	exec.depthTexture          = ViewInfo(inputs.depth);
	exec.outputTexture         = ViewInfo(inputs.output);
	exec.jitterOffsetX         = jitter_sign * request.jitter[0];
	exec.jitterOffsetY         = jitter_sign * request.jitter[1];
	exec.exposureScale         = 1.0f;
	exec.resetHistory          = reset ? 1u : 0u;
	exec.inputWidth            = request.width;
	exec.inputHeight           = request.height;
	exec.inputColorBase        = {request.x, request.y};
	exec.inputMotionVectorBase = {request.x, request.y};
	exec.inputDepthBase        = {request.x, request.y};
	if (const auto result = g_api.execute(g_context, static_cast<VkCommandBuffer>(command), &exec);
	    result != XESS_RESULT_SUCCESS) {
		if (g_errors++ < 4) {
			std::printf("XeSS: execute failed (%d)\n", static_cast<int>(result));
			std::fflush(stdout);
		}
		return false;
	}
	return true;
}

void Shutdown() {
	if (g_context != nullptr && g_device != VK_NULL_HANDLE) vk::Device(g_device).waitIdle();
	DestroyContext();
}

#else

void AddDeviceExtensions(vk::Instance, vk::PhysicalDevice, const std::vector<vk::ExtensionProperties>&,
                         std::vector<const char*>&) {}
void* ChainDeviceFeatures(const std::vector<const char*>&, void* next) {
	return next;
}
void OnDevice(vk::Instance, vk::PhysicalDevice, vk::Device) {}
bool Ready() {
	return false;
}
bool Upscale(vk::CommandBuffer, const Pssr::Request&, const Dlss::Inputs&, bool) {
	return false;
}
void Shutdown() {}

#endif

} // namespace Libs::Graphics::Xess
