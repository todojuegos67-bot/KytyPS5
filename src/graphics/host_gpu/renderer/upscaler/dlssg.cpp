#include "graphics/host_gpu/renderer/upscaler/dlssg.h"
#include "common/loadCurtain.h"

#include "common/logging/log.h"
#include "common/proConfig.h"
#include "graphics/host_gpu/renderer/upscaler/ownImage.h"
#include "graphics/host_gpu/renderer/upscaler/upscaleOptions.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <type_traits>
#include <vector>

#if defined(_WIN32) && defined(KYTY_FRAMEGEN_STREAMLINE)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef min
#undef max
#include <sl.h>
#include <sl_consts.h>
#include <sl_dlss.h>
#include <sl_dlss_g.h>
#include <sl_pcl.h>
#include <sl_reflex.h>
#endif

namespace Libs::Graphics::Dlssg {

#if defined(_WIN32) && defined(KYTY_FRAMEGEN_STREAMLINE)
namespace {

// Streamline entry points (sl.interposer.dll, loaded at run time) and feature functions.
struct Api {
	PFun_slInit*               init                 = nullptr;
	PFun_slShutdown*           shutdown             = nullptr;
	PFun_slIsFeatureSupported* is_feature_supported = nullptr;
	PFun_slIsFeatureLoaded*    is_feature_loaded    = nullptr;
	PFun_slGetFeatureFunction* get_feature_function = nullptr;
	PFun_slGetNewFrameToken*   get_new_frame_token  = nullptr;
	PFun_slSetConstants*       set_constants        = nullptr;
	PFun_slSetTagForFrame*     set_tag_for_frame    = nullptr;
	PFun_slDLSSGSetOptions*    dlssg_set_options    = nullptr;
	PFun_slDLSSGGetState*      dlssg_get_state      = nullptr;
	PFun_slReflexSetOptions*   reflex_set_options   = nullptr;
	PFun_slReflexSleep*        reflex_sleep         = nullptr;
	PFun_slPCLSetMarker*       pcl_set_marker       = nullptr;
	// DLSS super resolution (--pssr-upscaler DLSS), the same Streamline instance.
	PFun_slEvaluateFeature*         evaluate                  = nullptr;
	PFun_slDLSSSetOptions*          dlss_set_options          = nullptr;
	PFun_slDLSSGetOptimalSettings*  dlss_get_optimal_settings = nullptr;
};
Api  g_api;
bool g_loaded = false; // slInit done
bool g_active = false; // the device supports DLSS-G
bool g_fg_wanted = false; // KYTY_FRAMEGEN_BACKEND=dlssg
bool g_sr_wanted = false; // --trinity --pssr-upscaler DLSS
bool g_sr_ready  = false; // the device supports DLSS super resolution through Streamline
int  g_generate = 0;   // generated frames per real one

// PSSR's depth and motion, copied per frame (a ring: the present reads the latest while the next frame's are made).
struct Slot {
	uint64_t           id = 0;
	Upscaler::OwnImage depth, motion;
	vk::Extent2D       render {};
	float              jitter[2] {};
	float              mv_scale[2] {};
	bool               reverse_depth = true;
	bool               reset         = false;
};
std::mutex            g_mutex;
std::array<Slot, 3>   g_slots;
uint64_t              g_prepared = 0;   // the newest prepared id
uint64_t              g_presented = 0;  // the id the last present used
sl::FrameToken*       g_token = nullptr;
uint32_t              g_frame_index = 0;
bool                  g_options_set = false;
int                   g_mode_set = -1;
uint32_t              g_run_with = 0, g_run_without = 0;
vk::Extent2D          g_options_backbuffer {};
vk::Extent2D          g_options_render {};
vk::Format            g_options_format = vk::Format::eUndefined;
uint64_t              g_presents = 0;

void LogMessage(sl::LogType type, const char* message) {
	LOGF("Streamline[%d]: %s", static_cast<int>(type), message);
	static const bool verbose = std::getenv("KYTY_FRAMEGEN_VERBOSE") != nullptr;
	if (type == sl::LogType::eError || verbose) {
		std::printf("Streamline %s: %s", type == sl::LogType::eError ? "error" : "log", message);
		std::fflush(stdout);
	}
}

template <typename F>
bool FeatureFunction(sl::Feature feature, const char* name, F*& function) {
	void* pointer = nullptr;
	if (g_api.get_feature_function(feature, name, pointer) != sl::Result::eOk || pointer == nullptr) {
		LOGF("DLSS-G: %s is unavailable\n", name);
		return false;
	}
	function = reinterpret_cast<F*>(pointer);
	return true;
}

sl::Resource Tag(const Upscaler::OwnImage& image) {
	sl::Resource resource(sl::ResourceType::eTex2d, static_cast<VkImage>(image.image), nullptr,
	                      static_cast<VkImageView>(image.view),
	                      static_cast<uint32_t>(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL));
	resource.width        = image.extent.width;
	resource.height       = image.extent.height;
	resource.nativeFormat = static_cast<uint32_t>(image.format);
	resource.mipLevels    = 1;
	resource.arrayLayers  = 1;
	resource.flags        = 0;
	resource.usage        = static_cast<uint32_t>(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
	return resource;
}

sl::Constants MakeConstants(const Slot* slot) {
	sl::Constants constants {};
	sl::float4x4  identity;
	for (uint32_t i = 0; i < 4; ++i) {
		identity[i] = sl::float4(i == 0 ? 1.0f : 0.0f, i == 1 ? 1.0f : 0.0f, i == 2 ? 1.0f : 0.0f, i == 3 ? 1.0f : 0.0f);
	}
	// TODO(camera de Wolverine: localizar con Ghidra): the game's view / projection (and the previous frame's) go here
	// (cameraViewToClip, clipToCameraView, clipToPrevClip, prevClipToClip, cameraPos/Up/Right/Fwd, near, far, FOV).
	// Until then Streamline's minimum: identity matrices with the camera's motion in the vectors.
	constants.cameraViewToClip    = identity;
	constants.clipToCameraView    = identity;
	constants.clipToLensClip      = identity;
	constants.clipToPrevClip      = identity;
	constants.prevClipToClip      = identity;
	constants.cameraPinholeOffset = sl::float2(0.0f, 0.0f);
	constants.cameraPos           = sl::float3(0.0f, 0.0f, 0.0f);
	constants.cameraUp            = sl::float3(0.0f, 1.0f, 0.0f);
	constants.cameraRight         = sl::float3(1.0f, 0.0f, 0.0f);
	constants.cameraFwd           = sl::float3(0.0f, 0.0f, 1.0f);
	constants.cameraNear          = 0.1f;
	constants.cameraFar           = 10000.0f;
	constants.cameraFOV           = 1.0471976f; // 60 degrees, the same stand-in as Frank's FSR 3 FG
	constants.cameraAspectRatio   = slot != nullptr && slot->render.height != 0
	                                    ? static_cast<float>(slot->render.width) / static_cast<float>(slot->render.height)
	                                    : 16.0f / 9.0f;
	constants.motionVectorsInvalidValue = sl::INVALID_FLOAT;
	constants.depthInverted = slot == nullptr || slot->reverse_depth ? sl::Boolean::eTrue : sl::Boolean::eFalse;
	constants.cameraMotionIncluded   = sl::Boolean::eTrue;
	constants.motionVectors3D        = sl::Boolean::eFalse;
	constants.orthographicProjection = sl::Boolean::eFalse;
	constants.motionVectorsDilated   = sl::Boolean::eFalse;
	constants.motionVectorsJittered  = sl::Boolean::eFalse;
	constants.reset                  = slot == nullptr || slot->reset ? sl::Boolean::eTrue : sl::Boolean::eFalse;
	if (slot != nullptr && slot->render.width != 0 && slot->render.height != 0) {
		// PSSR: vectors * motion_scale = render pixels to the previous frame (DLSS's direction); Streamline wants
		// them normalized to the render size.
		constants.mvecScale    = sl::float2(slot->mv_scale[0] / static_cast<float>(slot->render.width),
		                                    slot->mv_scale[1] / static_cast<float>(slot->render.height));
		constants.jitterOffset = sl::float2(slot->jitter[0], slot->jitter[1]);
	} else {
		constants.mvecScale    = sl::float2(1.0f, 1.0f);
		constants.jitterOffset = sl::float2(0.0f, 0.0f);
	}
	return constants;
}

} // namespace

void Init() {
	// One Streamline for both: DLSS-G (KYTY_FRAMEGEN_BACKEND=dlssg) and DLSS super resolution (--trinity
	// --pssr-upscaler DLSS, which no longer goes through Frank's direct NGX: see dlss.cpp).
	g_fg_wanted = UpscaleOptions::Backend() == UpscaleOptions::FrameGenBackend::Dlssg;
	g_sr_wanted = Config::UpscalersEnabled() && Config::GetPssrUpscaler() == Config::PssrUpscaler::DLSS;
	if (!g_fg_wanted && !g_sr_wanted) return;
	g_generate = g_fg_wanted ? UpscaleOptions::Generated() : 0;
	// NVIDIA's Streamline runtime, which no release ships (the user's own copy, the SDK's bin\x64): KYTY_STREAMLINE_DIR
	// (--streamline-dir), else a "streamline" folder next to the emulator, else the SDK unpacked beside the build
	// (_Build\deps\streamline\sdk). A folder may be the SDK's own (its bin\x64 is taken).
	std::vector<std::filesystem::path> candidates;
	wchar_t                            exe[MAX_PATH] {};
	GetModuleFileNameW(nullptr, exe, MAX_PATH);
	const auto exe_dir = std::filesystem::path(exe).parent_path();
	if (const wchar_t* env = _wgetenv(L"KYTY_STREAMLINE_DIR"); env != nullptr && *env != L'\0') {
		candidates.emplace_back(env);
	} else {
		candidates.push_back(exe_dir / "streamline");
		candidates.push_back(exe_dir.parent_path() / "deps" / "streamline" / "sdk");
	}
	std::filesystem::path dir;
	for (const auto& candidate: candidates) {
		for (const auto& folder: {candidate, candidate / "bin" / "x64"}) {
			std::error_code error;
			if (dir.empty() && std::filesystem::exists(folder / "sl.interposer.dll", error)) dir = folder;
		}
	}
	std::printf("[dlss] 1/6 Init: SR=%d FG=%d, carpeta Streamline=%s\n", g_sr_wanted ? 1 : 0, g_fg_wanted ? 1 : 0,
	            dir.empty() ? "(no encontrada)" : dir.string().c_str());
	for (const char* name: {"vulkan-1.dll", "dxgi.dll", "d3d11.dll", "d3d12.dll", "nvapi64.dll", "nvoglv64.dll", "RTSSVkLayer64.dll",
	                        "we-graphics-hook64.dll", "RTSSHooks64.dll", "sl.interposer.dll"}) {
		// Demon's Souls: Streamline must be the first graphics in its process (the launcher relaunches the game).
		if (GetModuleHandleA(name) != nullptr) std::printf("[dlss] AVISO: %s ya estaba cargado antes de Streamline\n", name);
	}
	std::fflush(stdout);
	if (dir.empty()) {
		std::printf("Streamline: NVIDIA's Streamline runtime (sl.interposer.dll) was not found (--streamline-dir): %s\n",
		            g_sr_wanted ? "DLSS off (PSSR scales linearly), DLSS-G off" : "frame generation off");
		std::fflush(stdout);
		return;
	}
	const auto interposer = dir / "sl.interposer.dll";
	HMODULE    module     = LoadLibraryW(interposer.c_str());
	std::printf("[dlss] 2/6 LoadLibrary sl.interposer.dll: %s (error %lu)\n", module != nullptr ? "ok" : "FALLO",
	            module != nullptr ? 0ul : GetLastError());
	std::fflush(stdout);
	if (module == nullptr) {
		std::printf("Streamline: cannot load %s: DLSS and DLSS-G off (PSSR scales linearly)\n", interposer.string().c_str());
		std::fflush(stdout);
		return;
	}
	const auto load = [&](auto& function, const char* name) {
		function = reinterpret_cast<std::remove_reference_t<decltype(function)>>(reinterpret_cast<void*>(GetProcAddress(module, name)));
		return function != nullptr;
	};
	if (!load(g_api.init, "slInit") || !load(g_api.shutdown, "slShutdown") ||
	    !load(g_api.is_feature_supported, "slIsFeatureSupported") || !load(g_api.is_feature_loaded, "slIsFeatureLoaded") ||
	    !load(g_api.get_feature_function, "slGetFeatureFunction") ||
	    !load(g_api.get_new_frame_token, "slGetNewFrameToken") || !load(g_api.set_constants, "slSetConstants") ||
	    !load(g_api.set_tag_for_frame, "slSetTagForFrame") || !load(g_api.evaluate, "slEvaluateFeature")) {
		std::printf("Streamline: sl.interposer.dll lacks an entry point: DLSS and DLSS-G off (PSSR scales linearly)\n");
		std::fflush(stdout);
		return;
	}
	static const std::wstring    plugin_dir = dir.wstring();
	static const wchar_t*        plugin_paths[] {plugin_dir.c_str()};
	// The features asked for: DLSS (super resolution) and/or DLSS-G with Reflex and PCL (as Demon's Souls' frame-gen.cpp).
	static std::vector<sl::Feature> features;
	features.clear();
	// The frame generation set (DLSS-G, Reflex, PCL) is loaded whenever Streamline is, even for DLSS super resolution
	// alone (DLSS-G then stays off: OnDevice returns before enabling it). Demon's Souls' frame-gen.cpp found it: "with
	// only the DLSS plugin the emulator closed as the Vulkan device was made (logs 005353, 013603), with the frame
	// generation set it ran" - the same 0xC0000005 inside vkCreateDevice seen here with DLSS alone (RTX 5080).
	features.push_back(sl::kFeatureDLSS_G);
	features.push_back(sl::kFeatureReflex);
	features.push_back(sl::kFeaturePCL);
	// KYTY_FRAMEGEN_FEATURES=dlssg,reflex,pcl (Demon's Souls' diagnostic subset of the frame generation set).
	if (const char* list = std::getenv("KYTY_FRAMEGEN_FEATURES"); list != nullptr) {
		const std::string text = list;
		features.clear();
		if (text.find("dlssg") != std::string::npos) features.push_back(sl::kFeatureDLSS_G);
		if (text.find("reflex") != std::string::npos) features.push_back(sl::kFeatureReflex);
		if (text.find("pcl") != std::string::npos) features.push_back(sl::kFeaturePCL);
	}
	if (g_sr_wanted) features.push_back(sl::kFeatureDLSS);
	std::printf("[dlss] 3/6 slInit: %u plugins pedidos\n", static_cast<unsigned>(features.size()));
	std::fflush(stdout);
	sl::Preferences preferences {};
	preferences.showConsole        = false;
	preferences.logLevel           = std::getenv("KYTY_FRAMEGEN_VERBOSE") ? sl::LogLevel::eVerbose : sl::LogLevel::eDefault;
	preferences.pathsToPlugins     = plugin_paths;
	preferences.numPathsToPlugins  = 1;
	preferences.pathToLogsAndData  = nullptr;
	preferences.logMessageCallback = LogMessage;
	// The emulator records thousands of commands a frame: Streamline's command-list state tracking is not needed.
	preferences.flags = sl::PreferenceFlags::eDisableCLStateTracking | sl::PreferenceFlags::eUseFrameBasedResourceTagging;
	preferences.featuresToLoad    = features.data();
	preferences.numFeaturesToLoad = static_cast<uint32_t>(features.size());
	preferences.engine            = sl::EngineType::eCustom;
	preferences.engineVersion     = "1.0";
	preferences.projectId         = "6a3f1d5e-4b7c-4f2a-9d8e-1c2b3a4d5e6f";
	preferences.renderAPI         = sl::RenderAPI::eVulkan;
	if (const auto result = g_api.init(preferences, sl::kSDKVersion); result != sl::Result::eOk) {
		std::printf("[dlss] FALLO slInit (%d)\n", static_cast<int>(result));
		std::printf("Streamline: slInit failed (%d): DLSS and DLSS-G off (PSSR scales linearly)\n", static_cast<int>(result));
		std::fflush(stdout);
		return;
	}
	// SDL loads the interposer as the Vulkan loader: every instance/device/swapchain call then goes through Streamline,
	// which adds what DLSS-G needs.
	SetEnvironmentVariableW(L"SDL_VULKAN_LIBRARY", interposer.c_str());
	_putenv_s("SDL_VULKAN_LIBRARY", interposer.string().c_str());
	std::printf("Streamline: slInit ok, plugins:%s; Vulkan loader for SDL = %s\n",
	            g_sr_wanted ? " dlssg reflex pcl dlss" : " dlssg reflex pcl", interposer.string().c_str());
	g_loaded = true;
	std::printf("[dlss] 4/6 slInit ok; SDL_VULKAN_LIBRARY = sl.interposer.dll (siguiente: ventana, vkCreateInstance/vkCreateDevice)\n");
	std::printf("Streamline loaded from %s:%s%s\n", dir.string().c_str(), g_sr_wanted ? " DLSS super resolution" : "",
	            g_fg_wanted ? (" DLSS-G x" + std::to_string(g_generate + 1)).c_str() : "");
	std::fflush(stdout);
}

bool Requested() {
	return g_loaded && g_fg_wanted;
}

void OnDevice(GraphicContext& graphics) {
	if (!g_loaded) return;
	std::printf("[dlss] 5/6 OnDevice: dispositivo Vulkan creado bajo Streamline\n");
	std::fflush(stdout);
	sl::AdapterInfo adapter {};
	adapter.vkPhysicalDevice = static_cast<VkPhysicalDevice>(graphics.physical_device);
	if (g_sr_wanted) {
		bool dlss_loaded = false;
		if (g_api.is_feature_supported(sl::kFeatureDLSS, adapter) == sl::Result::eOk &&
		    g_api.is_feature_loaded(sl::kFeatureDLSS, dlss_loaded) == sl::Result::eOk && dlss_loaded &&
		    FeatureFunction(sl::kFeatureDLSS, "slDLSSSetOptions", g_api.dlss_set_options)) {
			FeatureFunction(sl::kFeatureDLSS, "slDLSSGetOptimalSettings", g_api.dlss_get_optimal_settings);
			g_sr_ready = true;
			std::printf("[dlss] 6/6 DLSS SR listo\n");
			std::printf("DLSS: super resolution through Streamline ready (PSSR's inputs)\n");
		} else {
			std::printf("[dlss] FALLO 6/6: DLSS SR no disponible en este dispositivo\n");
			std::printf("DLSS: super resolution is not supported on this device through Streamline: PSSR scales linearly\n");
		}
		std::fflush(stdout);
	}
	if (!g_fg_wanted) return;
	bool loaded = false;
	if (g_api.is_feature_supported(sl::kFeatureDLSS_G, adapter) != sl::Result::eOk ||
	    g_api.is_feature_loaded(sl::kFeatureDLSS_G, loaded) != sl::Result::eOk || !loaded) {
		std::printf("DLSS-G: not supported on this device: frame generation off\n");
		std::fflush(stdout);
		return;
	}
	if (!FeatureFunction(sl::kFeatureDLSS_G, "slDLSSGSetOptions", g_api.dlssg_set_options) ||
	    !FeatureFunction(sl::kFeatureDLSS_G, "slDLSSGGetState", g_api.dlssg_get_state) ||
	    !FeatureFunction(sl::kFeatureReflex, "slReflexSetOptions", g_api.reflex_set_options) ||
	    !FeatureFunction(sl::kFeaturePCL, "slPCLSetMarker", g_api.pcl_set_marker)) {
		std::printf("DLSS-G: a Streamline function is missing: frame generation off\n");
		std::fflush(stdout);
		return;
	}
	// Reflex active, as DLSS-G requires (without its sleep the pacer held presents; KYTY_DLSSG_REFLEX=off|low|boost).
	FeatureFunction(sl::kFeatureReflex, "slReflexSleep", g_api.reflex_sleep);
	sl::ReflexOptions reflex {};
	reflex.mode = sl::ReflexMode::eLowLatency;
	if (const char* mode = std::getenv("KYTY_DLSSG_REFLEX"); mode != nullptr) {
		if (std::string(mode) == "off") reflex.mode = sl::ReflexMode::eOff;
		if (std::string(mode) == "boost") reflex.mode = sl::ReflexMode::eLowLatencyWithBoost;
	}
	if (const auto result = g_api.reflex_set_options(reflex); result != sl::Result::eOk) {
		LOGF("DLSS-G: slReflexSetOptions failed (%d)\n", static_cast<int>(result));
	}
	g_active = true;
	std::printf("DLSS-G: ready, x%d (camera: motion vectors only, see dlssg.h)\n", g_generate + 1);
	std::fflush(stdout);
}

bool Active() {
	return g_active;
}

bool SrReady() {
	return g_sr_ready;
}

namespace {

// --upscale-quality (KYTY_UPSCALE_QUALITY) to Streamline's mode; auto (and a mode whose render range does not hold the
// game's PSSR size) by the ratio, as Demon's Souls (NGX refuses ultra quality: 1.3x goes to quality).
sl::DLSSMode SrMode(vk::Extent2D render, vk::Extent2D output) {
	const double ratio = render.height != 0 ? static_cast<double>(output.height) / render.height : 1.0;
	const sl::DLSSMode by_ratio = ratio < 1.05  ? sl::DLSSMode::eDLAA
	                              : ratio < 1.6  ? sl::DLSSMode::eMaxQuality
	                              : ratio < 1.85 ? sl::DLSSMode::eBalanced
	                              : ratio < 2.5  ? sl::DLSSMode::eMaxPerformance
	                                             : sl::DLSSMode::eUltraPerformance;
	sl::DLSSMode wanted = by_ratio;
	switch (UpscaleOptions::Quality()) {
		case 0: wanted = sl::DLSSMode::eDLAA; break;
		case 1: wanted = sl::DLSSMode::eMaxQuality; break;
		case 2: wanted = sl::DLSSMode::eBalanced; break;
		case 3: wanted = sl::DLSSMode::eMaxPerformance; break;
		case 4: wanted = sl::DLSSMode::eUltraPerformance; break;
		default: return by_ratio;
	}
	if (wanted == by_ratio) return wanted;
	bool fits = false;
	if (wanted == sl::DLSSMode::eDLAA) {
		fits = render == output;
	} else if (g_api.dlss_get_optimal_settings != nullptr) {
		sl::DLSSOptions probe {};
		probe.mode         = wanted;
		probe.outputWidth  = output.width;
		probe.outputHeight = output.height;
		sl::DLSSOptimalSettings settings {};
		fits = g_api.dlss_get_optimal_settings(probe, settings) == sl::Result::eOk && settings.renderWidthMin != 0 &&
		       render.width >= settings.renderWidthMin && render.width <= settings.renderWidthMax &&
		       render.height >= settings.renderHeightMin && render.height <= settings.renderHeightMax;
	}
	if (!fits) {
		static bool told = false;
		if (!told) {
			told = true;
			std::printf("DLSS: the chosen quality mode does not take the game's render size %ux%u (to %ux%u): the mode "
			            "follows the ratio\n", render.width, render.height, output.width, output.height);
			std::fflush(stdout);
		}
		return by_ratio;
	}
	return wanted;
}

sl::Resource SrResource(const Dlss::Resource& r, bool output) {
	sl::Resource resource(sl::ResourceType::eTex2d, r.image, nullptr, r.view, static_cast<uint32_t>(VK_IMAGE_LAYOUT_GENERAL));
	resource.width        = r.width;
	resource.height       = r.height;
	resource.nativeFormat = static_cast<uint32_t>(r.format);
	resource.mipLevels    = 1;
	resource.arrayLayers  = 1;
	resource.flags        = 0;
	resource.usage        = static_cast<uint32_t>(output ? (VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
	                                                     : VK_IMAGE_USAGE_SAMPLED_BIT);
	return resource;
}

} // namespace

bool SrUpscale(vk::CommandBuffer command, const Pssr::Request& request, const Dlss::Inputs& inputs, bool reset) {
	if (!g_sr_ready || inputs.depth.image == VK_NULL_HANDLE || inputs.motion.image == VK_NULL_HANDLE ||
	    inputs.color.image == VK_NULL_HANDLE || inputs.output.image == VK_NULL_HANDLE || request.width == 0 ||
	    request.height == 0) {
		return false;
	}
	// Viewport 1 (DLSS-G has 0), as Demon's Souls.
	const sl::ViewportHandle viewport {1u};
	const vk::Extent2D       render {request.width, request.height};
	const vk::Extent2D       output {inputs.output.width, inputs.output.height};
	const bool               auto_exposure = (request.flags & Pssr::kAutoExposure) != 0 || inputs.exposure == nullptr;
	const float              pre_exposure  = request.pre_exposure > 0.0f ? request.pre_exposure : 1.0f;
	static vk::Extent2D      set_render {}, set_output {};
	static bool              set_auto     = false;
	static float             set_exposure = 0.0f;
	static int               fresh        = 0;
	bool                     size_changed = set_render != render || set_output != output;
	if (size_changed || set_auto != auto_exposure || set_exposure != pre_exposure) {
		sl::DLSSOptions options {};
		options.mode            = SrMode(render, output);
		options.outputWidth     = output.width;
		options.outputHeight    = output.height;
		options.colorBuffersHDR = sl::Boolean::eTrue;
		options.useAutoExposure = auto_exposure ? sl::Boolean::eTrue : sl::Boolean::eFalse;
		options.preExposure     = pre_exposure;
		// --dlss-preset <K|L|M> (main.cpp: letter - 'A' + 1 = sl::DLSSPreset ePresetK 11 / ePresetL 12 / ePresetM 13); otro valor: K.
		const uint32_t preset_value = Config::GetDlssPreset();
		const auto     preset       = static_cast<sl::DLSSPreset>(preset_value);
		static std::atomic<bool> preset_logged {false};
		if (!preset_logged.exchange(true)) {
			std::printf("DLSS: modelo %c\n", static_cast<char>('A' + preset_value - 1));
			std::fflush(stdout);
		}
		options.dlaaPreset = options.qualityPreset = options.balancedPreset = options.performancePreset =
		    options.ultraPerformancePreset = options.ultraQualityPreset = preset;
		if (const auto result = g_api.dlss_set_options(viewport, options); result != sl::Result::eOk) {
			std::printf("DLSS: slDLSSSetOptions failed (%d): off, PSSR scales linearly\n", static_cast<int>(result));
			std::fflush(stdout);
			g_sr_ready = false;
			return false;
		}
		if (size_changed) {
			// A new size: the history is another image (Streamline's guidance: reset), two frames as in Demon's Souls.
			fresh = 2;
			std::printf("DLSS: %ux%u -> %ux%u, mode %u, preset %u, %s exposure (Streamline)\n", render.width, render.height,
			            output.width, output.height, static_cast<uint32_t>(options.mode), static_cast<uint32_t>(preset),
			            auto_exposure ? "auto" : "game's");
			std::fflush(stdout);
		}
		set_render   = render;
		set_output   = output;
		set_auto     = auto_exposure;
		set_exposure = pre_exposure;
	}
	static uint32_t index = 0;
	++index;
	sl::FrameToken* token = nullptr;
	if (g_api.get_new_frame_token(token, &index) != sl::Result::eOk || token == nullptr) return false;
	// PSSR's camera: its jitter (render pixels) and motion_scale (vectors * scale = render pixels to the previous frame,
	// NGX's MV.Scale in Frank's dlss.cpp), normalized to the render size for Streamline; reverse depth from its flags.
	Slot slot {};
	slot.render        = render;
	slot.jitter[0]     = request.jitter[0];
	slot.jitter[1]     = request.jitter[1];
	slot.mv_scale[0]   = request.motion_scale[0];
	slot.mv_scale[1]   = request.motion_scale[1];
	slot.reverse_depth = (request.flags & Pssr::kReverseDepth) != 0;
	slot.reset         = reset || fresh > 0;
	if (fresh > 0) --fresh;
	const sl::Constants constants = MakeConstants(&slot);
	if (g_api.set_constants(constants, *token, viewport) != sl::Result::eOk) return false;
	auto in_color  = SrResource(inputs.color, false);
	auto in_depth  = SrResource(inputs.depth, false);
	auto in_motion = SrResource(inputs.motion, false);
	auto out_color = SrResource(inputs.output, true);
	sl::Resource exposure {};
	// sl::Extent is {top, left, width, height}: PSSR's render rectangle in its inputs.
	const sl::Extent render_extent {request.y, request.x, render.width, render.height};
	const sl::Extent output_extent {0, 0, output.width, output.height};
	std::vector<sl::ResourceTag> tags {
	    sl::ResourceTag(&in_color, sl::kBufferTypeScalingInputColor, sl::ResourceLifecycle::eValidUntilEvaluate, &render_extent),
	    sl::ResourceTag(&in_depth, sl::kBufferTypeDepth, sl::ResourceLifecycle::eValidUntilEvaluate, &render_extent),
	    sl::ResourceTag(&in_motion, sl::kBufferTypeMotionVectors, sl::ResourceLifecycle::eValidUntilEvaluate, &render_extent),
	    sl::ResourceTag(&out_color, sl::kBufferTypeScalingOutputColor, sl::ResourceLifecycle::eValidUntilEvaluate, &output_extent),
	};
	if (!auto_exposure) {
		exposure = SrResource(*inputs.exposure, false);
		tags.emplace_back(&exposure, sl::kBufferTypeExposure, sl::ResourceLifecycle::eValidUntilEvaluate, nullptr);
	}
	auto* cmd = reinterpret_cast<sl::CommandBuffer*>(static_cast<VkCommandBuffer>(command));
	if (g_api.set_tag_for_frame(*token, viewport, tags.data(), static_cast<uint32_t>(tags.size()), cmd) != sl::Result::eOk) {
		return false;
	}
	const sl::BaseStructure* evaluate_inputs[] {&viewport};
	static uint32_t          failures = 0;
	if (const auto result = g_api.evaluate(sl::kFeatureDLSS, *token, evaluate_inputs, 1, cmd); result != sl::Result::eOk) {
		if (failures < 4) {
			std::printf("DLSS: slEvaluateFeature failed (%d)\n", static_cast<int>(result));
			std::fflush(stdout);
		}
		// Each failed evaluate tries to create NGX's feature again (slow): off after 30 in a row.
		if (++failures >= 30) {
			std::printf("DLSS: keeps failing: off, PSSR scales linearly\n");
			std::fflush(stdout);
			g_sr_ready = false;
		}
		return false;
	}
	failures = 0;
	return true;
}

void Prepare(GraphicContext& graphics, vk::CommandBuffer command, const Pssr::Request& request, const Dlss::Inputs& inputs,
             bool reset) {
	if (!g_active || inputs.depth.image == VK_NULL_HANDLE || inputs.motion.image == VK_NULL_HANDLE) return;
	std::lock_guard lock(g_mutex);
	const uint64_t id   = g_prepared + 1;
	Slot&          slot = g_slots[id % g_slots.size()];
	const vk::Extent2D render {request.width, request.height};
	const auto depth_format  = static_cast<vk::Format>(inputs.depth.format);
	const auto motion_format = static_cast<vk::Format>(inputs.motion.format);
	const auto usage = vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst;
	if (slot.depth.image == nullptr || slot.depth.extent != render || slot.depth.format != depth_format) {
		if (slot.depth.image != nullptr) (void)graphics.device.waitIdle();
		if (!Upscaler::CreateOwnImage(graphics, slot.depth, render, depth_format, usage, vk::ImageAspectFlagBits::eDepth)) return;
	}
	if (slot.motion.image == nullptr || slot.motion.extent != render || slot.motion.format != motion_format) {
		if (slot.motion.image != nullptr) (void)graphics.device.waitIdle();
		if (!Upscaler::CreateOwnImage(graphics, slot.motion, render, motion_format, usage)) return;
	}
	Upscaler::FullBarrier(command);
	Upscaler::TransitionOwnImage(command, slot.depth, vk::ImageLayout::eTransferDstOptimal);
	Upscaler::TransitionOwnImage(command, slot.motion, vk::ImageLayout::eTransferDstOptimal);
	vk::ImageCopy region {};
	region.srcOffset      = vk::Offset3D {static_cast<int32_t>(request.x), static_cast<int32_t>(request.y), 0};
	region.extent         = vk::Extent3D {render.width, render.height, 1};
	region.srcSubresource = {vk::ImageAspectFlagBits::eDepth, inputs.depth.range.baseMipLevel, inputs.depth.range.baseArrayLayer, 1};
	region.dstSubresource = {vk::ImageAspectFlagBits::eDepth, 0, 0, 1};
	command.copyImage(vk::Image(inputs.depth.image), vk::ImageLayout::eGeneral, slot.depth.image,
	                  vk::ImageLayout::eTransferDstOptimal, 1, &region);
	region.srcSubresource = {vk::ImageAspectFlagBits::eColor, inputs.motion.range.baseMipLevel, inputs.motion.range.baseArrayLayer, 1};
	region.dstSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	command.copyImage(vk::Image(inputs.motion.image), vk::ImageLayout::eGeneral, slot.motion.image,
	                  vk::ImageLayout::eTransferDstOptimal, 1, &region);
	Upscaler::TransitionOwnImage(command, slot.depth, vk::ImageLayout::eShaderReadOnlyOptimal);
	Upscaler::TransitionOwnImage(command, slot.motion, vk::ImageLayout::eShaderReadOnlyOptimal);
	slot.id            = id;
	slot.render        = render;
	slot.jitter[0]     = request.jitter[0];
	slot.jitter[1]     = request.jitter[1];
	slot.mv_scale[0]   = request.motion_scale[0];
	slot.mv_scale[1]   = request.motion_scale[1];
	slot.reverse_depth = (request.flags & Pssr::kReverseDepth) != 0;
	slot.reset         = reset;
	g_prepared         = id;
}

static std::atomic<bool> g_reset_next {false};
void ResetNext() {
	g_reset_next.store(true);
}

void BeforePresent(vk::Extent2D backbuffer, vk::Format format, uint32_t image_count, vk::Rect2D game_rect,
                   vk::Image hudless, vk::ImageView hudless_view) {
	if (!g_active) return;
	std::lock_guard lock(g_mutex);
	const sl::ViewportHandle viewport {0};
	// A new prepared frame (not one already shown: a repeat gets no generation).
	const Slot* slot = nullptr;
	// KYTY_LOAD_CURTAIN: con la imagen de carga retenida ningun fotograma preparado es el mostrado.
	if (g_prepared != 0 && g_prepared != g_presented && !(Common::LoadCurtain::Enabled() && Common::LoadCurtain::Holding())) {
		Slot& latest = g_slots[g_prepared % g_slots.size()];
		if (latest.id == g_prepared) {
			latest.reset |= g_reset_next.exchange(false);
			slot = &latest;
		}
	}
	const bool usable = slot != nullptr;
	// On after 10 presents in a row with PSSR's inputs, off after 30 without (menus, movies, loading).
	g_run_with    = usable ? g_run_with + 1 : 0;
	g_run_without = usable ? 0 : g_run_without + 1;
	const bool mode_on = g_mode_set == 1 ? g_run_without < 30 : g_run_with >= 10;
	if (!g_options_set || g_mode_set != (mode_on ? 1 : 0) || g_options_format != format || g_options_backbuffer != backbuffer ||
	    (usable && g_options_render != slot->render)) {
		sl::DLSSGOptions options {};
		options.mode                = mode_on ? sl::DLSSGMode::eOn : sl::DLSSGMode::eOff;
		options.flags               = sl::DLSSGFlags::eRetainResourcesWhenOff;
		options.numFramesToGenerate = static_cast<uint32_t>(g_generate);
		options.numBackBuffers      = image_count;
		options.colorWidth          = backbuffer.width;
		options.colorHeight         = backbuffer.height;
		options.colorBufferFormat   = static_cast<uint32_t>(format);
		if (usable) {
			options.mvecDepthWidth    = slot->render.width;
			options.mvecDepthHeight   = slot->render.height;
			options.mvecBufferFormat  = static_cast<uint32_t>(slot->motion.format);
			options.depthBufferFormat = static_cast<uint32_t>(slot->depth.format);
			g_options_render          = slot->render;
		}
		if (g_mode_set != (mode_on ? 1 : 0)) {
			std::printf("DLSS-G: %s\n", mode_on ? "on (PSSR frames)" : "off (no PSSR frame: menu, loading or movie)");
			std::fflush(stdout);
		}
		if (const auto result = g_api.dlssg_set_options(viewport, options); result != sl::Result::eOk) {
			LOGF("DLSS-G: slDLSSGSetOptions failed (%d)\n", static_cast<int>(result));
		}
		g_mode_set           = mode_on ? 1 : 0;
		g_options_set        = true;
		g_options_backbuffer = backbuffer;
		g_options_format     = format;
	}
	++g_frame_index;
	if (g_api.get_new_frame_token(g_token, &g_frame_index) != sl::Result::eOk || g_token == nullptr) {
		g_token = nullptr;
		return;
	}
	auto& token = *g_token;
	if (g_api.reflex_sleep != nullptr) g_api.reflex_sleep(token);
	g_api.pcl_set_marker(sl::PCLMarker::eSimulationStart, token);
	g_api.pcl_set_marker(sl::PCLMarker::eSimulationEnd, token);
	g_api.pcl_set_marker(sl::PCLMarker::eRenderSubmitStart, token);
	const sl::Constants constants = MakeConstants(slot);
	if (const auto result = g_api.set_constants(constants, token, viewport); result != sl::Result::eOk) {
		static uint32_t failures = 0;
		if (failures++ < 8) LOGF("DLSS-G: slSetConstants failed (%d)\n", static_cast<int>(result));
	}
	if (usable) {
		sl::Resource     depth  = Tag(slot->depth);
		sl::Resource     motion = Tag(slot->motion);
		const sl::Extent full {0, 0, slot->render.width, slot->render.height};
		const sl::Extent game {static_cast<uint32_t>(game_rect.offset.y), static_cast<uint32_t>(game_rect.offset.x),
		                       game_rect.extent.width, game_rect.extent.height};
		const bool partial = game_rect.offset.x != 0 || game_rect.offset.y != 0 || game_rect.extent.width != backbuffer.width ||
		                     game_rect.extent.height != backbuffer.height;
		std::vector<sl::ResourceTag> tags {
		    sl::ResourceTag(&depth, sl::kBufferTypeDepth, sl::ResourceLifecycle::eValidUntilPresent, &full),
		    sl::ResourceTag(&motion, sl::kBufferTypeMotionVectors, sl::ResourceLifecycle::eValidUntilPresent, &full),
		};
		if (partial) tags.emplace_back(nullptr, sl::kBufferTypeBackbuffer, sl::ResourceLifecycle::eValidUntilPresent, &game);
		// The HUD-less backbuffer (WolverineHudless) when the game's UI merge gave one: the HUD is then not interpolated.
		sl::Resource hudless_res(sl::ResourceType::eTex2d, static_cast<VkImage>(hudless), nullptr,
		                         static_cast<VkImageView>(hudless_view),
		                         static_cast<uint32_t>(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL));
		hudless_res.width        = backbuffer.width;
		hudless_res.height       = backbuffer.height;
		hudless_res.nativeFormat = static_cast<uint32_t>(format);
		hudless_res.mipLevels    = 1;
		hudless_res.arrayLayers  = 1;
		hudless_res.usage        = static_cast<uint32_t>(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
		const sl::Extent whole {0, 0, backbuffer.width, backbuffer.height};
		tags.emplace_back(hudless ? &hudless_res : nullptr, sl::kBufferTypeHUDLessColor,
		                  sl::ResourceLifecycle::eValidUntilPresent, hudless ? &whole : nullptr);
		if (const auto result = g_api.set_tag_for_frame(token, viewport, tags.data(), static_cast<uint32_t>(tags.size()), nullptr);
		    result != sl::Result::eOk) {
			static uint32_t failures = 0;
			if (failures++ < 8) LOGF("DLSS-G: slSetTagForFrame failed (%d)\n", static_cast<int>(result));
		}
		g_presented = slot->id;
	} else {
		sl::ResourceTag tags[] {
		    sl::ResourceTag(nullptr, sl::kBufferTypeDepth, sl::ResourceLifecycle::eValidUntilPresent),
		    sl::ResourceTag(nullptr, sl::kBufferTypeMotionVectors, sl::ResourceLifecycle::eValidUntilPresent),
		};
		g_api.set_tag_for_frame(token, viewport, tags, static_cast<uint32_t>(std::size(tags)), nullptr);
	}
	g_api.pcl_set_marker(sl::PCLMarker::eRenderSubmitEnd, token);
	g_api.pcl_set_marker(sl::PCLMarker::ePresentStart, token);
}

void AfterPresent() {
	if (!g_active || g_token == nullptr) return;
	g_api.pcl_set_marker(sl::PCLMarker::ePresentEnd, *g_token);
	if (++g_presents % 600 != 1) return;
	sl::DLSSGState state {};
	if (g_api.dlssg_get_state(sl::ViewportHandle {0}, state, nullptr) == sl::Result::eOk) {
		std::printf("DLSS-G: status %u, %u frames presented per real frame, GPU allows up to %u generated\n",
		            static_cast<uint32_t>(state.status), state.numFramesActuallyPresented, state.numFramesToGenerateMax);
		std::fflush(stdout);
		if (state.numFramesToGenerateMax != 0 && static_cast<uint32_t>(g_generate) > state.numFramesToGenerateMax) {
			std::lock_guard lock(g_mutex);
			g_generate    = static_cast<int>(state.numFramesToGenerateMax);
			g_options_set = false; // send numFramesToGenerate again
			std::printf("DLSS-G: capped to x%d by the GPU\n", g_generate + 1);
		}
	}
}

void Shutdown(GraphicContext& graphics) {
	if (!g_loaded) return;
	if (graphics.device != nullptr) (void)graphics.device.waitIdle();
	std::lock_guard lock(g_mutex);
	for (auto& slot: g_slots) {
		Upscaler::DestroyOwnImage(graphics, slot.depth);
		Upscaler::DestroyOwnImage(graphics, slot.motion);
	}
	g_active   = false;
	g_sr_ready = false;
}

#else

void Init() {
	if (UpscaleOptions::Backend() == UpscaleOptions::FrameGenBackend::Dlssg) {
		std::printf("DLSS-G: this build has no Streamline support (KYTY_STREAMLINE_SDK): frame generation off\n");
		std::fflush(stdout);
	}
	if (Config::UpscalersEnabled() && Config::GetPssrUpscaler() == Config::PssrUpscaler::DLSS) {
		std::printf("DLSS: this build has no Streamline support (KYTY_STREAMLINE_SDK): PSSR scales linearly\n");
		std::fflush(stdout);
	}
}
bool Requested() {
	return false;
}
void OnDevice(GraphicContext&) {}
bool Active() {
	return false;
}
bool SrReady() {
	return false;
}
bool SrUpscale(vk::CommandBuffer, const Pssr::Request&, const Dlss::Inputs&, bool) {
	return false;
}
void Prepare(GraphicContext&, vk::CommandBuffer, const Pssr::Request&, const Dlss::Inputs&, bool) {}
void BeforePresent(vk::Extent2D, vk::Format, uint32_t, vk::Rect2D, vk::Image, vk::ImageView) {}
void AfterPresent() {}
void ResetNext() {}
void Shutdown(GraphicContext&) {}

#endif

} // namespace Libs::Graphics::Dlssg
