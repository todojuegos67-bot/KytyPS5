#include "SDL.h"
#include "SDL_error.h"
#include "SDL_events.h"
#include "SDL_gamecontroller.h"
#include "SDL_hints.h"
#include "SDL_joystick.h"
#include "SDL_keyboard.h"
#include "SDL_keycode.h"
#include "SDL_mouse.h"
#include "SDL_pixels.h"
#include "SDL_rwops.h"
#include "SDL_stdinc.h"
#include "SDL_surface.h"
#include "SDL_thread.h"
#include "SDL_touch.h"
#include "SDL_video.h"
#include "SDL_vulkan.h"
#include "common/assert.h"
#include "common/common.h"
#include "common/emulatorConfig.h"
#include "common/file.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "common/stringUtils.h"
#include "common/threads.h"
#include "common/timer.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/pipeline/moduleStore.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "local/anti-lag.h"
#include "local/xess-sr.h" // Traído de todojuegos67-bot/kytyps5 (GPL-2)
#include "local/live-switch.h"
#include "local/weave.h"
#include "local/fsr4-linux.h"
#include "local/rt-dispositivo.h" // (fork-weave-rt) KYTY_HWRT
#include "local/fsr4-sr.h" // (fork) nuestro FSR 4, traído de todojuegos67-bot/kytyps5 (GPL-2)
#include "graphics/host_gpu/vulkanCommon.h"
#include "graphics/presentation/presenter.h"
#include "graphics/presentation/systemOverlay.h"
#include "graphics/presentation/videoOut.h"
#include "graphics/presentation/window.h"
#include "graphics/presentation/window/windowInternal.h"
#include "graphics/shader/recompiler/ShaderRecompiler.h"
#include "graphics/shader/recompiler/backend/spirv/SpirvEmitter.h"
#include "graphics/shader/recompiler/frontend/translate/Translate.h"
#include "kernel/memory.h"
#include "libs/controller.h"
#include "loader/systemContent.h"
#include "frame-gen.h"
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-recording.h"
#endif
#include "device-fault.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <fmt/format.h>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <string>
#include <string_view>
#include <vector>
#include <vulkan/vk_platform.h>

// IWYU pragma: no_include <intrin.h>

#define KYTY_ENABLE_DEBUG_PRINTF
#define KYTY_DBG_INPUT

namespace Libs::Graphics {

struct VulkanExtensions {
	bool enable_validation_layers = false;

	std::vector<const char*>             required_extensions;
	std::vector<vk::ExtensionProperties> available_extensions;
	std::vector<const char*>             required_layers;
	std::vector<vk::LayerProperties>     available_layers;
};

vk::PhysicalDeviceVulkan12Features WindowContext::RequiredVulkan12Features() noexcept {
	vk::PhysicalDeviceVulkan12Features features {};
	features.sType                     = vk::StructureType::ePhysicalDeviceVulkan12Features;
	features.samplerMirrorClampToEdge  = VK_TRUE;
	features.timelineSemaphore         = VK_TRUE;
	features.shaderOutputLayer         = VK_TRUE;
	features.shaderOutputViewportIndex = VK_TRUE;
	features.bufferDeviceAddress       = VK_TRUE;
	features.shaderBufferInt64Atomics  = VK_TRUE;
	features.hostQueryReset            = VK_TRUE; // local diagnostic GPU marks
	return features;
}

vk::PhysicalDeviceVulkan13Features WindowContext::RequiredVulkan13Features() noexcept {
	vk::PhysicalDeviceVulkan13Features features {};
	features.sType            = vk::StructureType::ePhysicalDeviceVulkan13Features;
	features.dynamicRendering = VK_TRUE;
	features.synchronization2 = VK_TRUE;
	return features;
}

static bool HasExtension(const std::vector<vk::ExtensionProperties>& extensions, const char* name) {
	return std::any_of(extensions.begin(), extensions.end(),
	                   [name](const auto& ext) { return strcmp(ext.extensionName, name) == 0; });
}

static bool HasExtension(const std::vector<const char*>& extensions, const char* name) {
	return std::any_of(extensions.begin(), extensions.end(),
	                   [name](const char* ext) { return strcmp(ext, name) == 0; });
}

// VK_EXT_extended_dynamic_state on RADV only (PR #370; VulkanCreateDevice enables its feature with it): RADV needs it for
// its PS epilogs' cache. Elsewhere it does nothing for the renderer, which uses the Vulkan 1.3 core dynamic states, and a
// driver's global pipeline key may take the extensions enabled: the static pipeline stores players made with the other
// drivers stay valid.
static void RadvEpilogCacheExtension(vk::PhysicalDevice physical_device, const std::vector<vk::ExtensionProperties>& available,
                                     std::vector<const char*>& extensions) {
	if (!HasExtension(available, VK_EXT_EXTENDED_DYNAMIC_STATE_EXTENSION_NAME)) return;
	vk::PhysicalDeviceDriverProperties driver {};
	vk::PhysicalDeviceProperties2      properties {};
	properties.pNext = &driver;
	physical_device.getProperties2(&properties);
	if (driver.driverID == vk::DriverId::eMesaRadv) extensions.push_back(VK_EXT_EXTENDED_DYNAMIC_STATE_EXTENSION_NAME);
}

#if defined(_WIN32)
// KYTY_FULLSCREEN_EXCLUSIVE=0|1 (GraphicContext::full_screen_exclusive): -1 when unset.
static int FullscreenExclusiveRequest() {
	static const int request = [] {
		const char* value = std::getenv("KYTY_FULLSCREEN_EXCLUSIVE");
		// (Traído de todojuegos67-bot/kytyps5, GPL-2.) KYTY_EXCLUSIVE_FULLSCREEN=1 (exclusiva controlada por la aplicacion,
		// Swapchain::Create) la necesita permitida.
		if (value == nullptr || *value == '\0') {
			const char* app = std::getenv("KYTY_EXCLUSIVE_FULLSCREEN");
			return app != nullptr && *app == '1' ? 1 : -1;
		}
		return value[0] == '0' ? 0 : 1;
	}();
	return request;
}
#endif

// VK_KHR_pipeline_binary for the static precompile's pipelines (pipelineBinaries.h), with maintenance5
// for the pipeline creation flags it needs. KYTY_PIPELINE_BINARIES=0: the static pipeline cache instead.
// Without the binaries, maintenance5 alone where the driver has it: pipelines take their SPIR-V inline,
// so the shader modules are kept as SPIR-V instead of driver objects (ModuleStore: a driver without the
// binaries, e.g. NVIDIA 566 on a laptop, otherwise holds a copy of every module's SPIR-V in its heap,
// 1.5-2 GB of RAM). KYTY_MODULE_STORE=0: driver objects.
static void AddPipelineBinaryExtensions(const std::vector<vk::ExtensionProperties>& available,
                                        std::vector<const char*>&                   extensions) {
	const char* setting      = std::getenv("KYTY_PIPELINE_BINARIES");
	const char* store        = std::getenv("KYTY_MODULE_STORE");
	const bool  maintenance5 = HasExtension(available, VK_KHR_MAINTENANCE_5_EXTENSION_NAME);
	if ((setting == nullptr || std::string_view(setting) != "0") &&
	    HasExtension(available, VK_KHR_PIPELINE_BINARY_EXTENSION_NAME) && maintenance5) {
		extensions.push_back(VK_KHR_MAINTENANCE_5_EXTENSION_NAME);
		extensions.push_back(VK_KHR_PIPELINE_BINARY_EXTENSION_NAME);
	} else if (maintenance5 && (store == nullptr || std::string_view(store) != "0")) {
		extensions.push_back(VK_KHR_MAINTENANCE_5_EXTENSION_NAME);
	}
}

// VK_KHR_maintenance7 for the weave's secondaries, only where the weave will run (Weave::Predicted: the device is made
// before the switches are read) and KYTY_WEAVE_SECONDARIES reads 1 (0 when unset, its base value): elsewhere the device is
// upstream's, and the live switch weave_secondaries does nothing.
static void AddSecondaryExtensions(const std::vector<vk::ExtensionProperties>& available,
                                   std::vector<const char*>&                   extensions) {
	const char*   set   = std::getenv("KYTY_WEAVE_SECONDARIES");
	const int64_t value = set != nullptr && *set != '\0' ? std::strtoll(set, nullptr, 10)
	                                                      : LiveSwitch::BaseValueOf("weave_secondaries");
	if (value != 1 || !Weave::Predicted()) return;
	if (HasExtension(available, VK_KHR_MAINTENANCE_7_EXTENSION_NAME))
		extensions.push_back(VK_KHR_MAINTENANCE_7_EXTENSION_NAME);
	else
		std::printf("Vulkan maintenance7 (KYTY_WEAVE_SECONDARIES): not offered by this device; the weave's strands replay\n");
}

// VK_NV_copy_memory_indirect for the upload prologues' copies (one command for a submission's, by device address).
// KYTY_COPY_INDIRECT=0: a copy command per buffer.
static void AddCopyMemoryIndirectExtension(const std::vector<vk::ExtensionProperties>& available,
                                           std::vector<const char*>&                   extensions) {
	const char* setting = std::getenv("KYTY_COPY_INDIRECT");
	if ((setting == nullptr || std::string_view(setting) != "0") &&
	    HasExtension(available, VK_NV_COPY_MEMORY_INDIRECT_EXTENSION_NAME))
		extensions.push_back(VK_NV_COPY_MEMORY_INDIRECT_EXTENSION_NAME);
}

// AMD's Windows driver with its older shader compiler (driver info "AMD proprietary shader compiler": the GCN cards'
// (Vega, Polaris), and RDNA2's too, an RX 6800 with 26.10.1 in issue #80; an RX 9070 XT's says "LLPC") refused every
// pipeline whose pixel shader reads VK_KHR_fragment_shader_barycentric's BaryCoordKHR without a per-vertex input
// (ErrorUnknown, with or without optimization; an RX Vega 56 with 26.5.2, issue #305: the picture's post-processing
// among them, a black screen), although it reports the feature. Its VK_AMD_shader_explicit_vertex_parameter gives the
// same I/J (TranslatorFeatureAmdBarycentrics): enabled, and `graphics` told, where both are there. Returns whether.
static bool AmdExplicitVertexBarycentrics(vk::PhysicalDevice physical_device, const std::vector<vk::ExtensionProperties>& available,
                                          std::vector<const char*>& extensions, GraphicContext& graphics) {
	graphics.amd_explicit_vertex_barycentrics = false;
	if (!HasExtension(available, VK_AMD_SHADER_EXPLICIT_VERTEX_PARAMETER_EXTENSION_NAME)) return false;
	vk::PhysicalDeviceDriverProperties driver {};
	vk::PhysicalDeviceProperties2      properties {};
	properties.pNext = &driver;
	physical_device.getProperties2(&properties);
	if (properties.properties.vendorID != 0x1002u || driver.driverID != vk::DriverId::eAmdProprietary ||
	    std::string_view(driver.driverInfo.data()).find("AMD proprietary shader compiler") == std::string_view::npos)
		return false;
	if (!HasExtension(extensions, VK_AMD_SHADER_EXPLICIT_VERTEX_PARAMETER_EXTENSION_NAME))
		extensions.push_back(VK_AMD_SHADER_EXPLICIT_VERTEX_PARAMETER_EXTENSION_NAME);
	graphics.amd_explicit_vertex_barycentrics = true;
	return true;
}

// VK_EXT_fragment_shader_interlock where the GPU has its pixel-ordered interlock and reads storage images without a
// format (both enabled by VulkanCreateDevice): the deferred decals' read and write of the G-buffer ordered per pixel
// (TranslatorFeaturePixelInterlock, issues #315 and #341). Not on AMD's Windows driver by default: it has the interlock
// (25.20.42.14 and 26.11.1 with an RX 9070 / 9070 XT), but with it the player character's face showed the game's
// missing-texture checker (green, magenta dots, red diagonals) on an RX 9070 with 26.11.1, and KYTY_PIXEL_INTERLOCK=0
// gave the face back (issue #355; the same translation is right on an RTX 5090). The emulator (`emulator`) only where
// its static pipeline store's translation may use it: none, or one a precompile made with it. A store made before keeps
// the old translation (TranslatorFeaturesWithNextPrecompile), and the device it was made for: a driver's global
// pipeline key may take the extensions enabled (NVIDIA's did not, 11-17). The precompile program enables it wherever the
// emulator would, and stamps its store. KYTY_PIXEL_INTERLOCK=1 enables it whatever the store and driver; =0 neither the
// extension nor the translation (the Steam Deck build: only with =1, not measured there). Returns whether.
static bool PixelInterlockExtension(vk::PhysicalDevice physical_device, const std::vector<vk::ExtensionProperties>& available,
                                    std::vector<const char*>& extensions, GraphicContext& graphics, bool emulator) {
	graphics.fragment_shader_pixel_interlock = false;
	const char* value  = std::getenv("KYTY_PIXEL_INTERLOCK");
	const bool  forced = value != nullptr && std::string_view(value) == "1";
	const auto  off    = [](const char* why) {
		std::printf("Vulkan pixel interlock: off (%s)\n", why);
		return false;
	};
#if defined(KYTY_STEAM_DECK)
	if (!forced) return off("the Steam Deck build: KYTY_PIXEL_INTERLOCK=1 enables it");
#endif
	if (value != nullptr && std::string_view(value) == "0") return off("KYTY_PIXEL_INTERLOCK=0");
	if (!HasExtension(available, VK_EXT_FRAGMENT_SHADER_INTERLOCK_EXTENSION_NAME))
		return off("the driver has no VK_EXT_fragment_shader_interlock");
	vk::PhysicalDeviceFragmentShaderInterlockFeaturesEXT interlock {};
	vk::PhysicalDeviceFeatures2                          features {};
	features.pNext = &interlock;
	physical_device.getFeatures2(&features);
	if (interlock.fragmentShaderPixelInterlock != VK_TRUE || features.features.shaderStorageImageReadWithoutFormat != VK_TRUE)
		return off("the GPU lacks the pixel interlock or storage image reads without a format");
	if (!forced) {
		vk::PhysicalDeviceDriverProperties driver {};
		vk::PhysicalDeviceProperties2      properties {};
		properties.pNext = &driver;
		physical_device.getProperties2(&properties);
		if (driver.driverID == vk::DriverId::eAmdProprietary)
			return off("AMD's Windows driver: characters' faces come out wrong with it, issue #355; KYTY_PIXEL_INTERLOCK=1 "
			           "enables it");
	}
	namespace Translate = ShaderRecompiler::Frontend;
	if (emulator && !forced && (PipelineCache::StaticStoreFeatures() & Translate::TranslatorFeaturePixelInterlock) == 0)
		return off("the static pipeline store was made without it: the next precompile brings it, or KYTY_PIXEL_INTERLOCK=1");
	if (!HasExtension(extensions, VK_EXT_FRAGMENT_SHADER_INTERLOCK_EXTENSION_NAME))
		extensions.push_back(VK_EXT_FRAGMENT_SHADER_INTERLOCK_EXTENSION_NAME);
	graphics.fragment_shader_pixel_interlock = true;
	std::printf("Vulkan pixel interlock: on (the deferred decals ordered per pixel)\n");
	return true;
}

// The translation features without the pixel interlock where its extension is not enabled (PixelInterlockExtension).
static uint32_t PixelInterlockFeatureMask(const GraphicContext& graphics) {
	return graphics.fragment_shader_pixel_interlock ? ~0u : ~ShaderRecompiler::Frontend::TranslatorFeaturePixelInterlock;
}

// The device's pixel interlock and storage image reads without a format, where PixelInterlockExtension enabled the
// extension (both supported there).
static void ChainPixelInterlock(const GraphicContext& graphics, vk::DeviceCreateInfo& create_info,
                                vk::PhysicalDeviceFragmentShaderInterlockFeaturesEXT& interlock,
                                vk::PhysicalDeviceFeatures& device_features) {
	if (!graphics.fragment_shader_pixel_interlock) return;
	interlock.fragmentShaderPixelInterlock              = VK_TRUE;
	interlock.pNext                                     = const_cast<void*>(create_info.pNext);
	create_info.pNext                                   = &interlock;
	device_features.shaderStorageImageReadWithoutFormat = VK_TRUE;
}

// VK_EXT_device_address_binding_report beside VK_EXT_device_fault (issue #314): a debug messenger told each GPU address
// range the driver binds and unbinds (DeviceFault::BindingCallback), so a fault report names the memory bound at the
// faulting address, also an image's or a freed block's, which the buffer registry does not hold. One record a bind and
// one an unbind, nothing a draw. By default on Linux' RADV only, whose global pipeline key does not take the
// extensions enabled; KYTY_FAULT_BINDINGS=1 enables it on other drivers that have it, =0 nowhere. The messenger is made
// here, before the device, so the bindings the device makes at its creation are told too. Returns whether.
static bool AddressBindingReport(vk::PhysicalDevice                          physical_device,
                                 const std::vector<vk::ExtensionProperties>& available,
                                 std::vector<const char*>& extensions, GraphicContext& graphics) {
	graphics.address_binding_report = false;
	const char* value               = std::getenv("KYTY_FAULT_BINDINGS");
	const bool  forced              = value != nullptr && std::string_view(value) == "1";
	const auto  off                 = [](const char* why) {
		std::printf("Device fault: address binding report off (%s)\n", why);
		return false;
	};
	if (value != nullptr && std::string_view(value) == "0") return off("KYTY_FAULT_BINDINGS=0");
	if (!HasExtension(extensions, VK_EXT_DEVICE_FAULT_EXTENSION_NAME)) return off("no VK_EXT_device_fault");
	vk::PhysicalDeviceDriverProperties driver {};
	vk::PhysicalDeviceProperties2      properties {};
	properties.pNext = &driver;
	physical_device.getProperties2(&properties);
	if (!forced && driver.driverID != vk::DriverId::eMesaRadv) return off("not RADV: KYTY_FAULT_BINDINGS=1 enables it");
	if (!HasExtension(available, VK_EXT_DEVICE_ADDRESS_BINDING_REPORT_EXTENSION_NAME))
		return off("the driver has no VK_EXT_device_address_binding_report");
	vk::PhysicalDeviceAddressBindingReportFeaturesEXT report {};
	vk::PhysicalDeviceFeatures2                       features {};
	features.pNext = &report;
	physical_device.getFeatures2(&features);
	if (report.reportAddressBinding != VK_TRUE) return off("the GPU does not report address bindings");
	if (VULKAN_HPP_DEFAULT_DISPATCHER.vkCreateDebugUtilsMessengerEXT == nullptr) return off("no VK_EXT_debug_utils");
	vk::DebugUtilsMessengerCreateInfoEXT create_info {};
	create_info.messageSeverity =
	    vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose | vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo |
	    vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError;
	create_info.messageType = vk::DebugUtilsMessageTypeFlagBitsEXT::eDeviceAddressBinding;
	create_info.pfnUserCallback =
	    reinterpret_cast<vk::PFN_DebugUtilsMessengerCallbackEXT>(&DeviceFault::BindingCallback);
	if (graphics.binding_messenger == nullptr &&
	    graphics.instance.createDebugUtilsMessengerEXT(&create_info, nullptr, &graphics.binding_messenger) !=
	        vk::Result::eSuccess) {
		graphics.binding_messenger = nullptr;
		return off("the debug messenger was not made");
	}
	if (!HasExtension(extensions, VK_EXT_DEVICE_ADDRESS_BINDING_REPORT_EXTENSION_NAME))
		extensions.push_back(VK_EXT_DEVICE_ADDRESS_BINDING_REPORT_EXTENSION_NAME);
	graphics.address_binding_report = true;
	DeviceFault::g_bindings.on.store(true, std::memory_order_release);
	std::printf("Device fault: address binding report on (a fault names the memory bound at its address)\n");
	return true;
}

static bool HasLayer(const std::vector<vk::LayerProperties>& layers, const char* name) {
	return std::any_of(layers.begin(), layers.end(),
	                   [name](const auto& layer) { return strcmp(layer.layerName, name) == 0; });
}

static void GetSurfaceCapabilities(vk::PhysicalDevice physical_device, vk::SurfaceKHR surface,
                                   SurfaceCapabilities& r) {
	RequireVulkanSuccess(physical_device.getSurfaceCapabilitiesKHR(surface, &r.capabilities),
	                     "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");

	r.formats = EnumerateVulkan<vk::SurfaceFormatKHR>( // @suppress("Ambiguous problem")
	    "vkGetPhysicalDeviceSurfaceFormatsKHR", [&](uint32_t* count, vk::SurfaceFormatKHR* values) {
		    return physical_device.getSurfaceFormatsKHR(surface, count, values);
	    });
	EXIT_NOT_IMPLEMENTED(r.formats.empty());

	r.present_modes = EnumerateVulkan<vk::PresentModeKHR>( // @suppress("Ambiguous problem")
	    "vkGetPhysicalDeviceSurfacePresentModesKHR",
	    [&](uint32_t* count, vk::PresentModeKHR* values) {
		    return physical_device.getSurfacePresentModesKHR(surface, count, values);
	    });
	EXIT_NOT_IMPLEMENTED(r.present_modes.empty());
}

static bool CheckFormat(vk::PhysicalDevice device, vk::Format format, bool tile,
                        vk::FormatFeatureFlags features) {
	vk::FormatProperties format_props {};
	device.getFormatProperties(format, &format_props);

	const auto supported_features =
	    (tile ? format_props.optimalTilingFeatures : format_props.linearTilingFeatures);
	return (supported_features & features) == features;
}

static uint32_t VulkanFindQueueFamily(vk::PhysicalDevice device, vk::SurfaceKHR surface) {
	EXIT_IF(device == nullptr);
	EXIT_IF(surface == nullptr);

	uint32_t queue_family_count = 0;
	device.getQueueFamilyProperties(&queue_family_count, nullptr);
	std::vector<vk::QueueFamilyProperties> queue_families(queue_family_count);
	device.getQueueFamilyProperties(&queue_family_count, queue_families.data());

	const auto required = vk::QueueFlagBits::eGraphics | vk::QueueFlagBits::eCompute;
	for (uint32_t family = 0; family < queue_family_count; family++) {
		const auto& properties             = queue_families[family];
		vk::Bool32  presentation_supported = VK_FALSE;
		RequireVulkanSuccess(device.getSurfaceSupportKHR(family, surface, &presentation_supported),
		                     "vkGetPhysicalDeviceSurfaceSupportKHR");

		LOGF("\tqueue family: %s [count = %u], [present = %s]\n",
		     vk::to_string(properties.queueFlags).c_str(), properties.queueCount,
		     (presentation_supported == VK_TRUE ? "true" : "false"));
		if (properties.queueCount != 0 && (properties.queueFlags & required) == required &&
		    presentation_supported == VK_TRUE) {
			LOGF("\tselected universal queue family %u\n", family);
			return family;
		}
	}
	return static_cast<uint32_t>(-1);
}

// The GPU asked for: --gpu (the emulator's command line), else KYTY_GPU (the emulator and the precompile program alike;
// run-windows.ps1 and precompile-windows.ps1 -Gpu): a device's index in Vulkan's list, or a part of its name ("4090").
// Empty: automatic, the first discrete GPU in Vulkan's order, which on Windows follows its graphics settings (issue #132).
static std::string RequestedGpu(int32_t config_index) {
	if (config_index >= 0) return std::to_string(config_index);
	const char* value = std::getenv("KYTY_GPU");
	return value != nullptr ? value : "";
}

static std::string Lowercase(std::string text) {
	std::transform(text.begin(), text.end(), text.begin(),
	               [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); });
	return text;
}

// The devices a request leaves (all of them without one, or when it names none), each listed with its index (list). A
// number below the device count is an index, anything else a part of the name ("4090" in "NVIDIA GeForce RTX 4090").
static std::vector<vk::PhysicalDevice> GpusAsked(const std::vector<vk::PhysicalDevice>& devices, const std::string& request,
                                                 bool list) {
	const bool digits   = !request.empty() && std::all_of(request.begin(), request.end(), [](char c) { return c >= '0' && c <= '9'; });
	const bool by_index = digits && request.size() < 4 && std::strtoul(request.c_str(), nullptr, 10) < devices.size();
	std::vector<vk::PhysicalDevice> kept;
	for (size_t i = 0; i < devices.size(); ++i) {
		vk::PhysicalDeviceProperties properties {};
		devices[i].getProperties(&properties);
		const auto type = properties.deviceType;
		if (list)
			std::printf("Vulkan GPU %zu: %s (%s)\n", i, properties.deviceName.data(),
			            type == vk::PhysicalDeviceType::eDiscreteGpu     ? "discrete"
			            : type == vk::PhysicalDeviceType::eIntegratedGpu ? "integrated"
			                                                             : "other");
		const bool match = request.empty() ||
		                   (by_index ? std::strtoul(request.c_str(), nullptr, 10) == i
		                             : Lowercase(properties.deviceName.data()).find(Lowercase(request)) != std::string::npos);
		if (match) kept.push_back(devices[i]);
	}
	if (kept.empty() && !devices.empty()) {
		std::printf("Vulkan GPU \"%s\" (--gpu or KYTY_GPU): no such GPU; chosen automatically\n", request.c_str());
		return devices;
	}
	return kept;
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
static void VulkanFindPhysicalDevice(vk::Instance instance, vk::SurfaceKHR surface,
                                     const std::vector<const char*>& device_extensions,
                                     SurfaceCapabilities&            out_capabilities,
                                     vk::PhysicalDevice& out_device, uint32_t& out_queue_family,
                                     bool asked = true) {
	EXIT_IF(instance == nullptr);
	EXIT_IF(surface == nullptr);

	auto devices = EnumerateVulkan<vk::PhysicalDevice>(
	    "vkEnumeratePhysicalDevices", [&](uint32_t* count, vk::PhysicalDevice* values) {
		    return instance.enumeratePhysicalDevices(count, values);
	    });
	EXIT_NOT_IMPLEMENTED(devices.empty());

	// (asked false: the automatic choice, after the GPU asked for could not run the emulator.)
	const auto request = asked ? RequestedGpu(Config::GetGpuIndex()) : std::string();
	const auto count   = devices.size();
	devices            = GpusAsked(devices, request, asked);

	vk::PhysicalDevice  best_device       = nullptr;
	uint32_t            best_queue_family = static_cast<uint32_t>(-1);
	bool                best_discrete     = false;
	SurfaceCapabilities best_capabilities;

	for (const auto& device: devices) {
		bool skip_device = false;

		vk::PhysicalDeviceProperties device_properties {};
		device.getProperties(&device_properties);

		LOGF("Vulkan device: %s\n", device_properties.deviceName.data());
		if (device_properties.apiVersion < VULKAN_TARGET_API_VERSION) {
			LOGF("Vulkan %u.%u is required, but device supports only %u.%u.%u\n",
			     VK_VERSION_MAJOR(VULKAN_TARGET_API_VERSION),
			     VK_VERSION_MINOR(VULKAN_TARGET_API_VERSION),
			     VK_VERSION_MAJOR(device_properties.apiVersion),
			     VK_VERSION_MINOR(device_properties.apiVersion),
			     VK_VERSION_PATCH(device_properties.apiVersion));
			continue;
		}

		vk::PhysicalDeviceFeatures2 device_features2 {};

		vk::PhysicalDeviceVulkan13Features features13 {};
		features13.sType = vk::StructureType::ePhysicalDeviceVulkan13Features;
		features13.pNext = nullptr;

		vk::PhysicalDeviceColorWriteEnableFeaturesEXT color_write_ext {};
		color_write_ext.sType = vk::StructureType::ePhysicalDeviceColorWriteEnableFeaturesEXT;
		color_write_ext.pNext = nullptr;

		vk::PhysicalDeviceDepthClipEnableFeaturesEXT depth_clip_enable {};
		depth_clip_enable.sType = vk::StructureType::ePhysicalDeviceDepthClipEnableFeaturesEXT;
		depth_clip_enable.pNext = &color_write_ext;

		vk::PhysicalDeviceDepthClipControlFeaturesEXT depth_clip_control {};
		depth_clip_control.sType = vk::StructureType::ePhysicalDeviceDepthClipControlFeaturesEXT;
		depth_clip_control.pNext = &depth_clip_enable;

		vk::PhysicalDeviceVulkan12Features features12 {};
		features12.sType = vk::StructureType::ePhysicalDeviceVulkan12Features;
		features12.pNext = &depth_clip_control;
		features13.pNext = &features12;

		device_features2.sType = vk::StructureType::ePhysicalDeviceFeatures2;
		device_features2.pNext = &features13;

		device.getFeatures2(&device_features2);
		const auto required_features12 = WindowContext::RequiredVulkan12Features();
		const auto required_features13 = WindowContext::RequiredVulkan13Features();

		const auto queue_family = VulkanFindQueueFamily(device, surface);
		if (queue_family == static_cast<uint32_t>(-1)) {
			LOGF("No universal graphics, compute, and presentation queue\n");
			skip_device = true;
		}

		if (color_write_ext.colorWriteEnable != VK_TRUE) {
			LOGF("colorWriteEnable is not supported\n");
#if !defined(__APPLE__)
			skip_device = true;
#endif
		}

		if (depth_clip_control.depthClipControl != VK_TRUE) {
			LOGF("depthClipControl is not supported\n");
			skip_device = true;
		}
		if (depth_clip_enable.depthClipEnable != VK_TRUE) {
			LOGF("depthClipEnable is not supported\n");
#if !defined(__APPLE__)
			skip_device = true;
#endif
		}

		if (required_features12.samplerMirrorClampToEdge == VK_TRUE &&
		    features12.samplerMirrorClampToEdge != VK_TRUE) {
			LOGF("samplerMirrorClampToEdge is not supported\n");
			skip_device = true;
		}
		if (required_features12.timelineSemaphore == VK_TRUE &&
		    features12.timelineSemaphore != VK_TRUE) {
			LOGF("timelineSemaphore is not supported\n");
			skip_device = true;
		}
		if (required_features12.shaderOutputLayer == VK_TRUE &&
		    features12.shaderOutputLayer != VK_TRUE) {
			LOGF("shaderOutputLayer is not supported\n");
			skip_device = true;
		}
		if (required_features12.shaderOutputViewportIndex == VK_TRUE &&
		    features12.shaderOutputViewportIndex != VK_TRUE) {
			LOGF("shaderOutputViewportIndex is not supported\n");
			skip_device = true;
		}
		if (required_features12.bufferDeviceAddress == VK_TRUE &&
		    features12.bufferDeviceAddress != VK_TRUE) {
			LOGF("bufferDeviceAddress is not supported\n");
			skip_device = true;
		}
		if (required_features12.shaderBufferInt64Atomics == VK_TRUE &&
		    features12.shaderBufferInt64Atomics != VK_TRUE) {
			LOGF("shaderBufferInt64Atomics is not supported\n");
			skip_device = true;
		}
		if (features13.robustImageAccess != VK_TRUE) {
			LOGF("robustImageAccess is not supported\n");
			skip_device = true;
		}
		if (required_features13.dynamicRendering == VK_TRUE &&
		    features13.dynamicRendering != VK_TRUE) {
			LOGF("dynamicRendering is not supported\n");
			skip_device = true;
		}
		if (required_features13.synchronization2 == VK_TRUE &&
		    features13.synchronization2 != VK_TRUE) {
			LOGF("synchronization2 is not supported\n");
			skip_device = true;
		}
		if (device_features2.features.sampleRateShading != VK_TRUE) {
			LOGF("sampleRateShading is not supported\n");
			skip_device = true;
		}
		if (device_features2.features.depthBiasClamp != VK_TRUE) {
			LOGF("depthBiasClamp is not supported\n");
			skip_device = true;
		}
		if (device_features2.features.shaderClipDistance != VK_TRUE) {
			LOGF("shaderClipDistance is not supported\n");
			skip_device = true;
		}
		if (device_features2.features.shaderCullDistance != VK_TRUE) {
			LOGF("shaderCullDistance is not supported\n");
			skip_device = true;
		}
		if (device_features2.features.largePoints != VK_TRUE) {
			LOGF("largePoints is not supported\n");
			skip_device = true;
		}
		if (device_features2.features.multiViewport != VK_TRUE) {
			LOGF("multiViewport is not supported\n");
			skip_device = true;
		}
		if (device_features2.features.fillModeNonSolid != VK_TRUE) {
			LOGF("fillModeNonSolid is not supported\n");
			skip_device = true;
		}
		if (device_features2.features.fragmentStoresAndAtomics != VK_TRUE) {
			LOGF("fragmentStoresAndAtomics is not supported\n");
			skip_device = true;
		}

		if (device_features2.features.samplerAnisotropy != VK_TRUE) {
			LOGF("samplerAnisotropy is not supported\n");
			skip_device = true;
		}
		if (device_features2.features.robustBufferAccess != VK_TRUE) {
			LOGF("robustBufferAccess is not supported\n");
			skip_device = true;
		}
		if (device_features2.features.depthBounds != VK_TRUE) {
			LOGF("depthBounds is not supported\n");
#if !defined(__APPLE__)
			skip_device = true;
#endif
		}
		if (device_features2.features.shaderStorageImageWriteWithoutFormat != VK_TRUE) {
			LOGF("shaderStorageImageWriteWithoutFormat is not supported\n");
			skip_device = true;
		}

		if (device_features2.features.shaderImageGatherExtended != VK_TRUE) {
			LOGF("shaderImageGatherExtended is not supported\n");
			skip_device = true;
		}

		if (device_features2.features.independentBlend != VK_TRUE) {
			LOGF("independentBlend is not supported\n");
			skip_device = true;
		}
		if (device_features2.features.tessellationShader != VK_TRUE) {
			LOGF("tessellationShader is not supported\n");
			skip_device = true;
		}

		if (!skip_device) {
			auto available_extensions = EnumerateVulkan<vk::ExtensionProperties>(
			    "vkEnumerateDeviceExtensionProperties",
			    [&](uint32_t* count, vk::ExtensionProperties* values) {
				    return device.enumerateDeviceExtensionProperties(nullptr, count, values);
			    });
			EXIT_NOT_IMPLEMENTED(available_extensions.empty());

			for (const char* ext: device_extensions) {
				if (!HasExtension(available_extensions, ext)) {
					skip_device = true;
					break;
				}
			}

			if (skip_device) {
				for (const auto& ext: available_extensions) {
					LOGF("Vulkan available extension: %s, version = %u\n", ext.extensionName.data(),
					     ext.specVersion);
				}
			}
		}

		SurfaceCapabilities candidate_capabilities;
		if (!skip_device) {
			GetSurfaceCapabilities(device, surface, candidate_capabilities);

			if (!(candidate_capabilities.capabilities.supportedUsageFlags &
			      vk::ImageUsageFlagBits::eTransferDst)) {
				LOGF("Surface cannot be destination of blit\n");
				skip_device = true;
			}
		}

		if (!skip_device && !CheckFormat(device, vk::Format::eD32Sfloat, true,
		                                 vk::FormatFeatureFlagBits::eDepthStencilAttachment)) {
			LOGF("Format vk::Format::eD32Sfloat cannot be used as depth buffer\n");
			skip_device = true;
		}

		if (!skip_device && !CheckFormat(device, vk::Format::eD32SfloatS8Uint, true,
		                                 vk::FormatFeatureFlagBits::eDepthStencilAttachment)) {
			LOGF("Format vk::Format::eD32SfloatS8Uint cannot be used as depth buffer\n");
			skip_device = true;
		}

		if (!skip_device && !CheckFormat(device, vk::Format::eD16Unorm, true,
		                                 vk::FormatFeatureFlagBits::eDepthStencilAttachment)) {
			LOGF("Format vk::Format::eD16Unorm cannot be used as depth buffer\n");
			skip_device = true;
		}

		if (!skip_device && !CheckFormat(device, vk::Format::eBc3SrgbBlock, true,
		                                 vk::FormatFeatureFlagBits::eSampledImage |
		                                     vk::FormatFeatureFlagBits::eTransferDst)) {
			LOGF("Format vk::Format::eBc3SrgbBlock cannot be used as texture\n");
			skip_device = true;
		}

		if (!skip_device && !CheckFormat(device, vk::Format::eR8G8B8A8Srgb, true,
		                                 vk::FormatFeatureFlagBits::eSampledImage |
		                                     vk::FormatFeatureFlagBits::eTransferDst)) {
			LOGF("Format vk::Format::eR8G8B8A8Srgb cannot be used as texture\n");
			skip_device = true;
		}

		if (!skip_device && !CheckFormat(device, vk::Format::eR8Unorm, true,
		                                 vk::FormatFeatureFlagBits::eSampledImage |
		                                     vk::FormatFeatureFlagBits::eTransferDst)) {
			LOGF("Format vk::Format::eR8Unorm cannot be used as texture\n");
			skip_device = true;
		}

		if (!skip_device && !CheckFormat(device, vk::Format::eR8G8Unorm, true,
		                                 vk::FormatFeatureFlagBits::eSampledImage |
		                                     vk::FormatFeatureFlagBits::eTransferDst)) {
			LOGF("Format vk::Format::eR8G8Unorm cannot be used as texture\n");
			skip_device = true;
		}

		if (!skip_device && !CheckFormat(device, vk::Format::eR8G8B8A8Srgb, true,
		                                 vk::FormatFeatureFlagBits::eStorageImage |
		                                     vk::FormatFeatureFlagBits::eTransferDst)) {
			LOGF("Format vk::Format::eR8G8B8A8Srgb cannot be used as texture\n");

			if (!skip_device && !CheckFormat(device, vk::Format::eR8G8B8A8Unorm, true,
			                                 vk::FormatFeatureFlagBits::eStorageImage |
			                                     vk::FormatFeatureFlagBits::eTransferDst)) {
				LOGF("Format vk::Format::eR8G8B8A8Unorm cannot be used as texture\n");
				skip_device = true;
			}
		}

		if (!skip_device && !CheckFormat(device, vk::Format::eB8G8R8A8Srgb, true,
		                                 vk::FormatFeatureFlagBits::eStorageImage |
		                                     vk::FormatFeatureFlagBits::eTransferDst)) {
			LOGF("Format vk::Format::eB8G8R8A8Srgb cannot be used as texture\n");

			if (!skip_device && !CheckFormat(device, vk::Format::eB8G8R8A8Unorm, true,
			                                 vk::FormatFeatureFlagBits::eStorageImage |
			                                     vk::FormatFeatureFlagBits::eTransferDst)) {
				LOGF("Format vk::Format::eB8G8R8A8Unorm cannot be used as texture\n");
				skip_device = true;
			}
		}

		if (!skip_device && device_properties.limits.maxSamplerAnisotropy < 16.0f) {
			LOGF("maxSamplerAnisotropy < 16.0f");
			skip_device = true;
		}

		if (skip_device) {
			continue;
		}

		// The first discrete GPU, else the first other one (the last discrete GPU before: with two, the one Windows'
		// graphics settings did not prefer, and not the precompile program's, CreateHeadlessGraphicContext).
		const bool discrete = device_properties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu;
		if (best_device == nullptr || (discrete && !best_discrete)) {
			best_device       = device;
			best_queue_family = queue_family;
			best_discrete     = discrete;
			best_capabilities = std::move(candidate_capabilities);
		}
	}

	if (best_device == nullptr && devices.size() != count) {
		std::printf("Vulkan GPU \"%s\" lacks what the emulator needs; chosen automatically\n", request.c_str());
		VulkanFindPhysicalDevice(instance, surface, device_extensions, out_capabilities, out_device, out_queue_family, false);
		return;
	}
	out_device       = best_device;
	out_queue_family = best_queue_family;
	if (best_device != nullptr) {
		out_capabilities = std::move(best_capabilities);
		// (With the driver and its version: issue reports rarely name them, and some faults are one driver's.)
		vk::PhysicalDeviceDriverProperties driver {};
		vk::PhysicalDeviceProperties2      properties {};
		properties.pNext = &driver;
		best_device.getProperties2(&properties);
		std::printf("Vulkan GPU in use: %s (driver: %s %s)\n", properties.properties.deviceName.data(), driver.driverName.data(),
		            driver.driverInfo.data());
	}
}

static void VulkanInitSubgroupSizeControl(vk::PhysicalDevice physical_device,
                                          GraphicContext&    graphics) {
	EXIT_IF(physical_device == nullptr);

	vk::PhysicalDeviceSubgroupSizeControlProperties subgroup_size_control {};
	subgroup_size_control.sType = vk::StructureType::ePhysicalDeviceSubgroupSizeControlProperties;
	subgroup_size_control.pNext = nullptr;

	vk::PhysicalDeviceVulkan11Properties properties11 {};
	properties11.sType = vk::StructureType::ePhysicalDeviceVulkan11Properties;
	properties11.pNext = &subgroup_size_control;

	vk::PhysicalDeviceProperties2 properties2 {};
	properties2.sType = vk::StructureType::ePhysicalDeviceProperties2;
	properties2.pNext = &properties11;

	physical_device.getProperties2(&properties2);

	vk::PhysicalDeviceVulkan13Features features13 {};
	features13.sType = vk::StructureType::ePhysicalDeviceVulkan13Features;
	features13.pNext = nullptr;

	vk::PhysicalDeviceFeatures2 features2 {};
	features2.sType = vk::StructureType::ePhysicalDeviceFeatures2;
	features2.pNext = &features13;

	physical_device.getFeatures2(&features2);

	constexpr auto reductions = vk::SubgroupFeatureFlagBits::eBasic |
	                            vk::SubgroupFeatureFlagBits::eVote |
	                            vk::SubgroupFeatureFlagBits::eArithmetic;
	graphics.fragment_subgroup_reduction =
	    bool(properties11.subgroupSupportedStages & vk::ShaderStageFlagBits::eFragment) &&
	    (properties11.subgroupSupportedOperations & reductions) == reductions;
	// (Quad operations in the fragment stage come with the quad feature: quadOperationsInAllStages is about the others.)
	const bool fragment_quad =
	    bool(properties11.subgroupSupportedStages & vk::ShaderStageFlagBits::eFragment) &&
	    bool(properties11.subgroupSupportedOperations & vk::SubgroupFeatureFlagBits::eQuad);
	ShaderRecompiler::Spirv::SetPixelQuadOperations(fragment_quad);
	if (!fragment_quad) {
		std::printf("Vulkan subgroups: no quad operations in pixel shaders; their DPP quad moves as shuffles\n");
	}
	graphics.subgroup_size                 = properties11.subgroupSize;
	graphics.min_subgroup_size             = subgroup_size_control.minSubgroupSize;
	graphics.max_subgroup_size             = subgroup_size_control.maxSubgroupSize;
	graphics.required_subgroup_size_stages = subgroup_size_control.requiredSubgroupSizeStages;
	graphics.compute_subgroup_size_control_enabled =
	    features13.subgroupSizeControl == VK_TRUE &&
	    (graphics.required_subgroup_size_stages & vk::ShaderStageFlagBits::eCompute) &&
	    subgroup_size_control.minSubgroupSize <= 64 &&
	    subgroup_size_control.maxSubgroupSize >= 64;

	// Wave64 compute programs on 64-lane subgroups where the driver is known to compile them: AMD RDNA3 and later (an
	// RX 7800 XT ran them). An RX 6700 XT (RDNA2, Adrenalin 26.8.1) crashed inside the driver creating the ~21st compute
	// pipeline at start-up (an access violation at address 1, with or without optimization; the SPIR-V validates);
	// other GPUs run them emulated on 32-lane subgroups, the path NVIDIA GPUs always take (no 64-lane subgroups there).
	// KYTY_COMPUTE_WAVE64=0 or 1 chooses (1 only where the GPU allows 64-lane compute subgroups).
	const auto& device_properties = properties2.properties;
	const auto  id                = device_properties.deviceID;
	const bool  amd_rdna3_or_later =
	    device_properties.vendorID == 0x1002u &&
	    ((id >= 0x7440u && id <= 0x75ffu) || id == 0x15bfu || id == 0x15c8u || id == 0x150eu || id == 0x1586u ||
	     id == 0x1114u);
	// The Steam Deck's GPU (Van Gogh, RDNA2; the OLED model's too) with Linux' RADV runs them too: 23% less GPU time in
	// the game's compute programs at 1-1 (the Windows driver's RDNA2 crash above is AMD's compiler, not RADV's).
	const bool steam_deck_radv = device_properties.vendorID == 0x1002u && (id == 0x163fu || id == 0x1435u) &&
	                             std::string_view(device_properties.deviceName.data()).find("RADV") != std::string_view::npos;
	// And a GPU whose compute subgroups are 64 lanes and nothing else (GCN: RX 400/500, Vega): emulated, a wave is one
	// program's 32 invocations of two lanes each, a whole subgroup only where subgroups have 32 lanes; on 64, two waves of
	// a workgroup share one subgroup, their ballots and EXEC masks mixed (issue #305: an RX Vega 56's opening movie, its
	// right half garbage; with KYTY_COMPUTE_WAVE64=1 it played right, AMD's older compiler refusing none of them).
	const bool compute_64_lanes_only = graphics.min_subgroup_size > 32u;
	const char* setting = std::getenv("KYTY_COMPUTE_WAVE64");
	const bool  wanted  = setting != nullptr && *setting != '\0' ? std::string_view(setting) != "0"
	                                                             : amd_rdna3_or_later || steam_deck_radv || compute_64_lanes_only;
	graphics.compute_wave64_native = graphics.compute_subgroup_size_control_enabled && wanted;
	graphics.steam_deck_radv       = steam_deck_radv;
	std::printf("Vulkan compute wave64: %s (%s, device 0x%04x:0x%04x)\n",
	            graphics.SupportsComputeWave64() ? "native" : "emulated on 32-lane subgroups",
	            setting != nullptr && *setting != '\0' ? "KYTY_COMPUTE_WAVE64"
	            : amd_rdna3_or_later                    ? "AMD RDNA3 or later"
	            : steam_deck_radv                       ? "Steam Deck GPU with RADV"
	            : compute_64_lanes_only                 ? "64-lane compute subgroups only"
	                                                    : "default",
	            device_properties.vendorID, id);
	// The cooperative halves (ShaderRecompiler::Frontend::TranslatorFeatures) only on NVIDIA GPUs, where they were
	// tested: an RX 6800 XT (RDNA2, its wave64 compute emulated on 32-lane subgroups as NVIDIA's; Adrenalin 26.8.1) drew
	// black squares across the scene with them, compiled by the game or precompiled alike (issue #64). Elsewhere those
	// programs translate as before them, and a store made with them stays in use for the rest.
	// AMD GPUs always load a table mode slot where the shader reads it, whatever the store was made with: 4 table mode
	// compute shaders at the Vanguard read 1049-1078 slots, which loaded at the entry reset an RX 9070 XT and an RX 9060
	// XT (RDNA4, Linux RADV: page faults or a ring timeout) at their first dispatches; with them loaded at use, or those
	// 4 on the normal path, the fight passed (issue #51). A store made without it is out of date there (precompile
	// again); until then its table mode pipelines are compiled at their first use.
	// Float min/max as host instructions only on AMD GPUs (Translate::TranslatorFeatureNativeFloatMinMax).
	namespace Translate = ShaderRecompiler::Frontend;
	const bool amd      = device_properties.vendorID == 0x1002u;
	uint32_t   features = amd ? Translate::TranslatorFeatures
	                          : Translate::TranslatorFeatures & ~Translate::TranslatorFeatureNativeFloatMinMax;
	// The AMD barycentrics only with AMD's older compiler, its extension enabled (AmdExplicitVertexBarycentrics), and
	// whatever the store was made with: the KHR ones' pipelines are refused there (issue #305).
	if (!graphics.amd_explicit_vertex_barycentrics) features &= ~Translate::TranslatorFeatureAmdBarycentrics;
	// The pixel interlock only where its extension is enabled (PixelInterlockExtension).
	features &= PixelInterlockFeatureMask(graphics);
	// (amd-negro / amd-piel; traido de todojuegos67-bot/kytyps5, GPL-2) Saturate / clamp as NClamp (NaN -> 0, GCN's DX10
	// clamp) on AMD GPUs and required there (a store made without it offers a precompile; until then those pipelines are
	// compiled at first use). Never on NVIDIA or Intel: their device features do not have it. KYTY_SATURATE_NAN0=0 off.
	if (!amd) features &= ~Translate::TranslatorFeatureSaturateNanZero;
	const uint32_t amd_required =
	    Translate::TranslatorFeatureTableSlotsAtUse | Translate::TranslatorFeatureSaturateNanZero |
	    (graphics.amd_explicit_vertex_barycentrics ? Translate::TranslatorFeatureAmdBarycentrics : 0u);
	if (device_properties.vendorID != 0x10deu) {
		Translate::SetTranslatorDeviceFeatures(features & ~Translate::TranslatorFeatureCooperativeHalves,
		                                       amd ? amd_required : 0u);
		std::printf("Cooperative halves: off on this GPU (tested on NVIDIA GPUs; KYTY_LANE_LOCAL_COOP=1 forces them)%s%s\n",
		            amd ? "; table mode slots loaded at use, float min/max native" : "",
		            graphics.amd_explicit_vertex_barycentrics
		                ? "; pixel shaders' barycentrics without per-vertex inputs from VK_AMD_shader_explicit_vertex_parameter "
		                  "(AMD's older compiler)"
		                : "");
	} else {
		Translate::SetTranslatorDeviceFeatures(features);
	}
	std::fflush(stdout);

	graphics.fragment_wave64_requirable =
	    features13.subgroupSizeControl == VK_TRUE &&
	    (graphics.required_subgroup_size_stages & vk::ShaderStageFlagBits::eFragment) &&
	    subgroup_size_control.minSubgroupSize <= 64 && subgroup_size_control.maxSubgroupSize >= 64;
	// (p7 C3/C4; traido de todojuegos67-bot/kytyps5, GPL-2: the flicker AMD (RDNA4: RX 9070) and Intel Arc users saw and
	// NVIDIA users did not.) Decided once here; applied when pipelines are created (shaders.cpp). Never on NVIDIA.
	//   C3 compute: where a pipeline cannot require 64 lanes but the GPU may pick fewer than 32 (Intel: 8/16/32), every
	//      translated compute program requires 32, what its wave64 emulation is written for. KYTY_P7_C3=0 off.
	//   C4 pixel shaders: AMD (32-64 lanes) 64, what a wave64 pixel shader's translation assumes (lane 63, 64-bit
	//      ballots: the mosaics of issue #24); Intel (8-32) 32. Only where the sizes vary and a pipeline can require a
	//      fragment size. KYTY_P7_C4=0 off. KYTY_P7=0 both off, KYTY_P7=1 both on any GPU.
	{
		const auto env_level = [](const char* name, int fallback) {
			const char* v = std::getenv(name);
			return v == nullptr || v[0] == '\0' ? fallback : (v[0] == '0' ? 0 : 1);
		};
		const uint32_t vendor     = properties2.properties.vendorID;
		const bool     not_nvidia = vendor != 0x10deu;
		const char*    mode       = std::getenv("KYTY_P7");
		const int      base       = mode != nullptr && mode[0] == '0' ? 0 : mode != nullptr && mode[0] == '1' ? 2 : 1;
		const int      c3         = env_level("KYTY_P7_C3", base == 0 ? 0 : 1);
		const int      c4         = env_level("KYTY_P7_C4", base == 0 ? 0 : (base == 2 || not_nvidia) ? 1 : 0);
		const uint32_t low        = subgroup_size_control.minSubgroupSize;
		const uint32_t high       = subgroup_size_control.maxSubgroupSize;
		const auto     stages     = static_cast<vk::ShaderStageFlags::MaskType>(subgroup_size_control.requiredSubgroupSizeStages);
		const bool     control    = features13.subgroupSizeControl == VK_TRUE;
		const bool     compute_ok = control && (stages & static_cast<vk::ShaderStageFlags::MaskType>(vk::ShaderStageFlagBits::eCompute)) != 0;
		const bool     frag_ok    = control && (stages & static_cast<vk::ShaderStageFlags::MaskType>(vk::ShaderStageFlagBits::eFragment)) != 0;
		graphics.p7_compute_required  = 0;
		graphics.p7_fragment_required = 0;
		if (c3 != 0 && compute_ok && !(low <= 64u && high >= 64u) && low != 0 && low < 32u && high >= 32u)
			graphics.p7_compute_required = 32;
		if (c4 != 0 && frag_ok && low != high)
			graphics.p7_fragment_required = low <= 64u && high >= 64u ? 64u : (low <= 32u && high >= 32u ? 32u : 0u);
		std::printf("[p7] GPU 0x%04x: subgrupos %u-%u, etapas 0x%x; compute exige %u, pixel shaders exigen %u (0 = como antes)\n",
		            vendor, low, high, static_cast<uint32_t>(stages), graphics.p7_compute_required,
		            graphics.p7_fragment_required);
	}
	// (Each GPU's subgroup sizes in the log: which stages a pipeline can require one for, e.g. AMD's pixel shaders.)
	std::printf("Vulkan subgroups: %u lanes by default, %u-%u, required sizes for stages 0x%x\n", graphics.subgroup_size,
	            graphics.min_subgroup_size, graphics.max_subgroup_size,
	            static_cast<vk::ShaderStageFlags::MaskType>(graphics.required_subgroup_size_stages));
	std::fflush(stdout);

	LOGF("Vulkan subgroup: default=%u min=%u max=%u stages=0x%08x size_control=%s wave64=%s\n",
	     graphics.subgroup_size, graphics.min_subgroup_size, graphics.max_subgroup_size,
	     static_cast<vk::ShaderStageFlags::MaskType>(graphics.required_subgroup_size_stages),
	     graphics.compute_subgroup_size_control_enabled ? "true" : "false",
	     graphics.SupportsComputeWave64() ? "true" : "false");
}

// (fork) vkCreateDevice with a structured-exception guard (Windows): a third-party layer's fault becomes a failure the
// caller can retry, not the game closing. Returns false only on such an exception.
#if defined(_WIN32) && defined(_MSC_VER)
#include <excpt.h>
static int CreateDeviceRaw(VkPhysicalDevice physical_device, const VkDeviceCreateInfo* info, VkDevice* device, VkResult* result) {
	__try {
		*result = VULKAN_HPP_DEFAULT_DISPATCHER.vkCreateDevice(physical_device, info, nullptr, device);
		return 1;
	} __except (GetExceptionCode() == 0xC0000005UL /* access violation */ ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
		return 0;
	}
}
#endif
static bool CreateDeviceGuarded(vk::PhysicalDevice physical_device, const vk::DeviceCreateInfo& info, vk::Device& device,
                                vk::Result& result) {
#if defined(_WIN32) && defined(_MSC_VER)
	VkDevice raw = VK_NULL_HANDLE;
	VkResult r   = VK_ERROR_INITIALIZATION_FAILED;
	if (CreateDeviceRaw(static_cast<VkPhysicalDevice>(physical_device), reinterpret_cast<const VkDeviceCreateInfo*>(&info), &raw, &r) == 0)
		return false;
	result = static_cast<vk::Result>(r);
	device = vk::Device(raw);
	return true;
#else
	result = physical_device.createDevice(&info, nullptr, &device);
	return true;
#endif
}

static vk::Device VulkanCreateDevice(vk::PhysicalDevice physical_device, const VulkanExtensions& r,
                                     uint32_t                        queue_family,
                                     const std::vector<const char*>& device_extensions,
                                     GraphicContext& graphics, vk::SurfaceKHR surface = nullptr) {
	EXIT_IF(physical_device == nullptr);
	EXIT_IF(queue_family == static_cast<uint32_t>(-1));

	const float               queue_priorities[3] = {1.0f, 1.0f, 1.0f};
	vk::DeviceQueueCreateInfo queue_create_info {};
	queue_create_info.sType            = vk::StructureType::eDeviceQueueCreateInfo;
	queue_create_info.queueFamilyIndex = queue_family;
	queue_create_info.queueCount       = 1;
	queue_create_info.pQueuePriorities = queue_priorities;

	// KYTY_READBACK_QUEUE: also a queue of a transfer-only family (the copy engine).
	std::array<vk::DeviceQueueCreateInfo, 3> queue_create_infos {queue_create_info, queue_create_info, queue_create_info};
	uint32_t                                 queue_create_count = 1;
	graphics.readback_family                                    = static_cast<uint32_t>(-1);
	graphics.fsr_compute_family                                 = static_cast<uint32_t>(-1);
	graphics.fsr_present_family                                 = static_cast<uint32_t>(-1);
	bool fsr_queues                                             = false;
#if defined(_WIN32)
	// A second graphics-family queue for presents (GraphicContext::present_queue).
	{
		uint32_t family_count = 0;
		physical_device.getQueueFamilyProperties(&family_count, nullptr);
		std::vector<vk::QueueFamilyProperties> families(family_count);
		physical_device.getQueueFamilyProperties(&family_count, families.data());
		if (queue_family < family_count && families[queue_family].queueCount >= 2) {
			queue_create_infos[0].queueCount = 2;
			graphics.present_queue_created   = true;
		}
		// KYTY_FRAMEGEN_BACKEND=fsr: queues of FSR's swapchain of its own. A third graphics-family queue (its presents)
		// and two of a compute-only family (async compute, image acquires); with fewer graphics queues (an Intel Arc has
		// one, issue #170) its presents on a third queue of that compute family, which must then be able to present (AMD
		// allows a compute present queue the engine does not use, and the engine's own queue as the game queue:
		// VkFrameInterpolationInfoFFX). KYTY_FSR_COMPUTE_PRESENT=1: that layout on any GPU, with one graphics queue (a
		// test).
		// (menu-22) Tambien si solo esta preparada para encenderse desde el menu (FsrPreparada): colas sin nada dentro.
		if (Libs::Graphics::FrameGen::FsrPreparada()) {
			static const bool compute_present_forced = [] {
				const char* value = std::getenv("KYTY_FSR_COMPUTE_PRESENT");
				return value != nullptr && value[0] == '1';
			}();
			if (compute_present_forced) {
				queue_create_infos[0].queueCount = 1;
				graphics.present_queue_created   = false;
			}
			const bool graphics_present =
			    !compute_present_forced && graphics.present_queue_created && families[queue_family].queueCount >= 3;
			const uint32_t needed = graphics_present ? 2 : 3;
			for (uint32_t family = 0; family < family_count; ++family) {
				const auto flags = families[family].queueFlags;
				if (family == queue_family || families[family].queueCount < needed || !(flags & vk::QueueFlagBits::eCompute) ||
				    (flags & vk::QueueFlagBits::eGraphics))
					continue;
				vk::Bool32 presents = VK_FALSE;
				if (!graphics_present &&
				    (surface == nullptr || physical_device.getSurfaceSupportKHR(family, surface, &presents) != vk::Result::eSuccess ||
				     presents == VK_FALSE))
					continue;
				if (graphics_present) queue_create_infos[0].queueCount = 3;
				queue_create_infos[queue_create_count].queueFamilyIndex = family;
				queue_create_infos[queue_create_count].queueCount       = needed;
				++queue_create_count;
				graphics.fsr_compute_family = family;
				graphics.fsr_present_family = graphics_present ? queue_family : family;
				fsr_queues                  = true;
				break;
			}
			if (!fsr_queues) {
				std::printf("Frame generation: FSR needs three graphics queues and a compute family of two queues, or a compute "
				            "family of three that can present: off\n");
			} else if (!graphics_present) {
				std::printf("Frame generation: FSR's presents on compute family %u (its own queue there; issue #170)\n",
				            graphics.fsr_compute_family);
			}
		}
	}
#endif
	(void)fsr_queues;
	// (KYTY_READBACK_QUEUE=0: no transfer queue, as the switch's mode; performance-switches.h.) Not on an Intel GPU unless
	// it is set: an Arc B580 (driver 8801) stopped finishing that queue's copies after a while in 1-2 and 3-1, then the
	// graphics queue too, the game frozen; with the copies on the graphics queue an hour played clean (issue #255).
	const char* readback = std::getenv("KYTY_READBACK_QUEUE");
	const bool  intel    = physical_device.getProperties().vendorID == 0x8086u;
	if (readback == nullptr || *readback == '\0') {
		if (intel) std::printf("Readback copies: on the graphics queue (an Intel GPU; KYTY_READBACK_QUEUE=1: the copy queue, issue #255)\n");
	}
	if (readback != nullptr && *readback != '\0' ? std::strcmp(readback, "0") != 0 : !intel) {
		uint32_t family_count = 0;
		physical_device.getQueueFamilyProperties(&family_count, nullptr);
		std::vector<vk::QueueFamilyProperties> families(family_count);
		physical_device.getQueueFamilyProperties(&family_count, families.data());
		const vk::QueueFlags transfer_only = vk::QueueFlagBits::eTransfer | vk::QueueFlagBits::eSparseBinding;
		for (uint32_t family = 0; family < family_count; ++family) {
			const auto flags = families[family].queueFlags;
			if (family != queue_family && families[family].queueCount != 0 &&
			    (flags & vk::QueueFlagBits::eTransfer) && (flags & ~transfer_only) == vk::QueueFlags {}) {
				graphics.readback_family                                = family;
				queue_create_infos[queue_create_count].queueFamilyIndex = family;
				queue_create_infos[queue_create_count].queueCount       = 1;
				++queue_create_count;
				LOGF("\treadback queue family %u\n", family);
				break;
			}
		}
	}

	vk::PhysicalDeviceColorWriteEnableFeaturesEXT color_write_ext {};
	color_write_ext.sType = vk::StructureType::ePhysicalDeviceColorWriteEnableFeaturesEXT;
	color_write_ext.pNext = nullptr;
	color_write_ext.colorWriteEnable = VK_TRUE;

	vk::PhysicalDeviceDepthClipEnableFeaturesEXT depth_clip_enable {};
	depth_clip_enable.sType = vk::StructureType::ePhysicalDeviceDepthClipEnableFeaturesEXT;
	depth_clip_enable.pNext = &color_write_ext;
	depth_clip_enable.depthClipEnable = VK_TRUE;

	vk::PhysicalDeviceDepthClipControlFeaturesEXT depth_clip_control {};
	depth_clip_control.sType = vk::StructureType::ePhysicalDeviceDepthClipControlFeaturesEXT;
	// MoltenVK lacks VK_EXT_depth_clip_enable and VK_EXT_color_write_enable, so drop those
	// feature structs from the chain on macOS (the renderer falls back to default depth
	// clipping and static color-write masks).
#if defined(__APPLE__)
	depth_clip_control.pNext = nullptr;
#else
	depth_clip_control.pNext = &depth_clip_enable;
#endif
	depth_clip_control.depthClipControl = VK_TRUE;

	// Indirect draws' start instance reaches the shaders as gl_BaseInstance.
	vk::PhysicalDeviceShaderDrawParametersFeatures draw_parameters {};
	draw_parameters.pNext                = &depth_clip_control;
	draw_parameters.shaderDrawParameters = VK_TRUE;

	auto features12  = WindowContext::RequiredVulkan12Features();
	features12.pNext = &draw_parameters;

	vk::PhysicalDeviceVulkan13Features supported_features13 {};
	supported_features13.sType = vk::StructureType::ePhysicalDeviceVulkan13Features;

	vk::PhysicalDeviceVulkan12Features supported_features12 {};
	supported_features12.sType = vk::StructureType::ePhysicalDeviceVulkan12Features;
	supported_features12.pNext = nullptr;
	supported_features13.pNext = &supported_features12;

	const auto robustness2_ext_enabled =
	    HasExtension(device_extensions, VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);

	vk::PhysicalDeviceRobustness2FeaturesEXT supported_robustness2 {};
	supported_robustness2.sType = vk::StructureType::ePhysicalDeviceRobustness2FeaturesEXT;
	supported_robustness2.pNext = nullptr;
	if (robustness2_ext_enabled) {
		supported_features12.pNext = &supported_robustness2;
	}

	const bool mesh_extension = HasExtension(device_extensions, VK_EXT_MESH_SHADER_EXTENSION_NAME);
	vk::PhysicalDeviceMeshShaderFeaturesEXT supported_mesh {};
	supported_mesh.pNext = &supported_features13;
	vk::PhysicalDeviceFeatures2 supported_features2 {};
	supported_features2.sType = vk::StructureType::ePhysicalDeviceFeatures2;
	supported_features2.pNext = mesh_extension ? static_cast<void*>(&supported_mesh)
	                                           : static_cast<void*>(&supported_features13);
	const bool feedback_extensions =
	    HasExtension(device_extensions, VK_EXT_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_EXTENSION_NAME) &&
	    HasExtension(device_extensions, VK_EXT_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_EXTENSION_NAME);
	vk::PhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT feedback_layout {};
	vk::PhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT feedback_dynamic {};
	if (feedback_extensions) {
		feedback_dynamic.pNext = supported_features2.pNext;
		feedback_layout.pNext  = &feedback_dynamic;
		supported_features2.pNext = &feedback_layout;
	}
	const bool provoking_extension =
	    HasExtension(device_extensions, VK_EXT_PROVOKING_VERTEX_EXTENSION_NAME);
	vk::PhysicalDeviceProvokingVertexFeaturesEXT provoking_vertex {};
	if (provoking_extension) {
		provoking_vertex.pNext = supported_features2.pNext;
		supported_features2.pNext = &provoking_vertex;
	}
	vk::PhysicalDeviceShaderDrawParametersFeatures supported_draw_parameters {};
	supported_draw_parameters.pNext = supported_features2.pNext;
	supported_features2.pNext       = &supported_draw_parameters;
	const bool binary_extensions       = HasExtension(device_extensions, VK_KHR_PIPELINE_BINARY_EXTENSION_NAME);
	const bool maintenance5_extension  = HasExtension(device_extensions, VK_KHR_MAINTENANCE_5_EXTENSION_NAME);
	vk::PhysicalDevicePipelineBinaryFeaturesKHR supported_binaries {};
	vk::PhysicalDeviceMaintenance5FeaturesKHR   supported_maintenance5 {};
	if (maintenance5_extension) {
		supported_maintenance5.pNext = supported_features2.pNext;
		supported_features2.pNext    = &supported_maintenance5;
	}
	const bool maintenance7_extension = HasExtension(device_extensions, VK_KHR_MAINTENANCE_7_EXTENSION_NAME);
	vk::PhysicalDeviceMaintenance7FeaturesKHR supported_maintenance7 {};
	if (maintenance7_extension) {
		supported_maintenance7.pNext = supported_features2.pNext;
		supported_features2.pNext    = &supported_maintenance7;
	}
	if (binary_extensions) {
		supported_binaries.pNext  = supported_features2.pNext;
		supported_features2.pNext = &supported_binaries;
	}
	const bool copy_indirect_extension = HasExtension(device_extensions, VK_NV_COPY_MEMORY_INDIRECT_EXTENSION_NAME);
	vk::PhysicalDeviceCopyMemoryIndirectFeaturesNV supported_copy_indirect {};
	if (copy_indirect_extension) {
		supported_copy_indirect.pNext = supported_features2.pNext;
		supported_features2.pNext     = &supported_copy_indirect;
	}
	const bool executable_extension = HasExtension(device_extensions, VK_KHR_PIPELINE_EXECUTABLE_PROPERTIES_EXTENSION_NAME);
	vk::PhysicalDevicePipelineExecutablePropertiesFeaturesKHR supported_executables {};
	if (executable_extension) {
		supported_executables.pNext = supported_features2.pNext;
		supported_features2.pNext   = &supported_executables;
	}
	const bool barycentric_extension =
	    HasExtension(device_extensions, VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME);
	vk::PhysicalDeviceFragmentShaderBarycentricFeaturesKHR fragment_barycentric {};
	if (barycentric_extension) {
		fragment_barycentric.pNext = supported_features2.pNext;
		supported_features2.pNext  = &fragment_barycentric;
	}
	// KYTY_FSR4=1: what AMD's FSR 4 shaders need beyond the emulator's own (ffx-vk-linux's probe enables the same): compute
	// shader derivatives, AMD's coherent memory where advertised; float16 and int8 arithmetic, the integer dot product and
	// storage images read without a format come from the core structures queried above. Only then, so that the device of
	// everyone else stays as it was (a device's features may enter its pipeline keys).
	const bool fsr4_device = Fsr4Linux::Requested();
	const bool derivatives_extension =
	    fsr4_device && HasExtension(device_extensions, "VK_KHR_compute_shader_derivatives");
	const bool coherent_extension = fsr4_device && HasExtension(device_extensions, "VK_AMD_device_coherent_memory");
	vk::PhysicalDeviceComputeShaderDerivativesFeaturesKHR supported_derivatives {};
	vk::PhysicalDeviceCoherentMemoryFeaturesAMD           supported_coherent {};
	if (derivatives_extension) {
		supported_derivatives.pNext = supported_features2.pNext;
		supported_features2.pNext   = &supported_derivatives;
	}
	if (coherent_extension) {
		supported_coherent.pNext  = supported_features2.pNext;
		supported_features2.pNext = &supported_coherent;
	}
	physical_device.getFeatures2(&supported_features2);
	graphics.copy_memory_indirect_enabled = copy_indirect_extension && supported_copy_indirect.indirectCopy;
	graphics.pipeline_statistics_enabled  = executable_extension && supported_executables.pipelineExecutableInfo;
	LOGF("Vulkan indirect memory copies: %s\n", graphics.copy_memory_indirect_enabled ? "true" : "false");
	graphics.maintenance5_enabled      = maintenance5_extension && supported_maintenance5.maintenance5;
	graphics.pipeline_binaries_enabled = binary_extensions && supported_binaries.pipelineBinaries && graphics.maintenance5_enabled;
	// (With maintenance5, with or without the binaries, pipelines take SPIR-V inline.)
	ModuleStore::Enable(graphics.maintenance5_enabled);
	graphics.maintenance7_enabled = maintenance7_extension && supported_maintenance7.maintenance7;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	LocalVulkanRecording::SetSecondaryDevice(graphics.maintenance7_enabled);
#endif
	if (maintenance7_extension)
		std::printf("Vulkan maintenance7 (KYTY_WEAVE_SECONDARIES): %s\n", graphics.maintenance7_enabled ? "on" : "off");
	graphics.provoking_vertex_last_enabled = provoking_extension && provoking_vertex.provokingVertexLast;
	// No fragment shader barycentrics on this GPU (NVIDIA before Turing, Polaris and RDNA 1 on RADV, older drivers): continue without
	// them, and pixel shaders needing them fail at pipeline creation (issue #149). That is 4,550 of Demon's Souls' 4,583: the
	// PS5 compiler's shaders read each vertex's packed raw values and interpolate by themselves, so plain interpolated inputs
	// cannot stand in for them (tried: colourless characters and textures in blocks; issue #305).
	const bool barycentric_supported =
	    barycentric_extension && fragment_barycentric.fragmentShaderBarycentric == VK_TRUE;
	if (!barycentric_supported) {
		std::printf("Vulkan: this GPU has no fragment shader barycentrics (VK_KHR_fragment_shader_barycentric): nearly every "
		            "pixel shader of Demon's Souls needs them, and their pipelines will fail\n");
	}
	graphics.attachment_feedback_loop_enabled =
	    feedback_extensions && feedback_layout.attachmentFeedbackLoopLayout &&
	    feedback_dynamic.attachmentFeedbackLoopDynamicState;
	LOGF("Vulkan depth feedback support: %s\n",
	     graphics.attachment_feedback_loop_enabled ? "true" : "false");
	graphics.mesh_shader_enabled = mesh_extension && supported_mesh.meshShader;
	if (graphics.mesh_shader_enabled) {
		vk::PhysicalDeviceProperties2 properties {};
		properties.pNext = &graphics.mesh_shader_properties;
		physical_device.getProperties2(&properties);
		LOGF("Vulkan MeshEXT: invocations=%u vertices=%u primitives=%u shared=%u\n",
		     graphics.mesh_shader_properties.maxMeshWorkGroupInvocations,
		     graphics.mesh_shader_properties.maxMeshOutputVertices,
		     graphics.mesh_shader_properties.maxMeshOutputPrimitives,
		     graphics.mesh_shader_properties.maxMeshSharedMemorySize);
	}
	const auto required_features12 = WindowContext::RequiredVulkan12Features();
	const auto required_features13 = WindowContext::RequiredVulkan13Features();
	EXIT_NOT_IMPLEMENTED(required_features12.samplerMirrorClampToEdge == VK_TRUE &&
	                     supported_features12.samplerMirrorClampToEdge != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(required_features12.timelineSemaphore == VK_TRUE &&
	                     supported_features12.timelineSemaphore != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(required_features13.dynamicRendering == VK_TRUE &&
	                     supported_features13.dynamicRendering != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(required_features13.synchronization2 == VK_TRUE &&
	                     supported_features13.synchronization2 != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.sampleRateShading != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.depthBiasClamp != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.shaderClipDistance != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.shaderCullDistance != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.largePoints != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.multiViewport != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.fillModeNonSolid != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.shaderInt64 != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.vertexPipelineStoresAndAtomics != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.drawIndirectFirstInstance != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.multiDrawIndirect != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_draw_parameters.shaderDrawParameters != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(required_features12.shaderOutputLayer == VK_TRUE &&
	                     supported_features12.shaderOutputLayer != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(required_features12.shaderOutputViewportIndex == VK_TRUE &&
	                     supported_features12.shaderOutputViewportIndex != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(required_features12.bufferDeviceAddress == VK_TRUE &&
	                     supported_features12.bufferDeviceAddress != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(required_features12.shaderBufferInt64Atomics == VK_TRUE &&
	                     supported_features12.shaderBufferInt64Atomics != VK_TRUE);
	vk::PhysicalDeviceFeatures device_features {};
	device_features.fragmentStoresAndAtomics = VK_TRUE;
	device_features.samplerAnisotropy        = VK_TRUE;
	device_features.robustBufferAccess       = VK_TRUE;
#if !defined(__APPLE__)
	device_features.depthBounds = VK_TRUE; // unsupported by MoltenVK
#endif
	device_features.shaderStorageImageWriteWithoutFormat = VK_TRUE;
	device_features.shaderImageGatherExtended            = VK_TRUE;
	device_features.independentBlend                     = VK_TRUE;
	device_features.tessellationShader                   = VK_TRUE;
	device_features.sampleRateShading                    = VK_TRUE;
	device_features.depthBiasClamp                       = VK_TRUE;
	device_features.shaderClipDistance                   = VK_TRUE;
	device_features.shaderCullDistance                   = VK_TRUE;
	device_features.largePoints                          = VK_TRUE;
	device_features.multiViewport                        = VK_TRUE;
	device_features.fillModeNonSolid                      = VK_TRUE;
	device_features.vertexPipelineStoresAndAtomics       = VK_TRUE;
	device_features.drawIndirectFirstInstance            = VK_TRUE;
	device_features.multiDrawIndirect                    = VK_TRUE; // (indirect draws of several argument sets)
	graphics.sample_rate_shading_enabled                 = true;
	device_features.shaderInt64 = VK_TRUE;
	// Sparse binding and residency stay enabled where the sparse BDA table could use them (nothing uses them since it
	// went): the pipeline binary stores users already have were made on such devices, and a device's features may
	// enter its pipeline keys.
	{
		vk::PhysicalDeviceProperties properties {};
		physical_device.getProperties(&properties);
		uint32_t family_count = 0;
		physical_device.getQueueFamilyProperties(&family_count, nullptr);
		std::vector<vk::QueueFamilyProperties> families(family_count);
		physical_device.getQueueFamilyProperties(&family_count, families.data());
		if (supported_features2.features.sparseBinding == VK_TRUE &&
		    supported_features2.features.sparseResidencyBuffer == VK_TRUE &&
		    properties.sparseProperties.residencyNonResidentStrict == VK_TRUE && queue_family < family_count &&
		    static_cast<bool>(families[queue_family].queueFlags & vk::QueueFlagBits::eSparseBinding)) {
			device_features.sparseBinding         = VK_TRUE;
			device_features.sparseResidencyBuffer = VK_TRUE;
		}
	}

	vk::PhysicalDeviceRobustness2FeaturesEXT robustness2 {};
	robustness2.sType = vk::StructureType::ePhysicalDeviceRobustness2FeaturesEXT;
	// (Barycentrics stay out on GPUs without them: requesting an unsupported feature fails device creation.)
	if (barycentric_supported) {
		fragment_barycentric.sType =
		    vk::StructureType::ePhysicalDeviceFragmentShaderBarycentricFeaturesKHR;
		fragment_barycentric.pNext                     = &features12;
		fragment_barycentric.fragmentShaderBarycentric = VK_TRUE;
		robustness2.pNext                              = &fragment_barycentric;
	} else {
		robustness2.pNext = &features12;
	}
	if (robustness2_ext_enabled) {
		robustness2.robustBufferAccess2 = supported_robustness2.robustBufferAccess2;
		robustness2.robustImageAccess2  = supported_robustness2.robustImageAccess2;
		robustness2.nullDescriptor      = supported_robustness2.nullDescriptor;
	}
	// Byte-exact device bounds make the shaders' own storage buffer checks redundant
	// (ShaderRecompiler::SetDeviceStorageBufferBounds). KYTY_ROBUST_BUFFERS=0 keeps them.
	bool device_buffer_bounds = false;
	if (robustness2.robustBufferAccess2 == VK_TRUE) {
		vk::PhysicalDeviceRobustness2PropertiesEXT robustness2_properties {};
		vk::PhysicalDeviceProperties2              properties {};
		properties.pNext = &robustness2_properties;
		physical_device.getProperties2(&properties);
		const char* setting  = std::getenv("KYTY_ROBUST_BUFFERS");
		device_buffer_bounds = robustness2_properties.robustStorageBufferAccessSizeAlignment == 1 &&
		                       !(setting != nullptr && std::string_view(setting) == "0");
	}
	ShaderRecompiler::SetDeviceStorageBufferBounds(device_buffer_bounds);
	LOGF("Vulkan storage buffer bounds: %s\n", device_buffer_bounds ? "device" : "shader");

	// (p7: also where a pipeline requires a size only for C3/C4 - Intel, where 64 lanes are not possible.)
	const bool subgroup_size_control_enabled =
	    (graphics.compute_subgroup_size_control_enabled || graphics.p7_compute_required != 0 ||
	     graphics.p7_fragment_required != 0) &&
	    supported_features13.subgroupSizeControl == VK_TRUE;
	if (!subgroup_size_control_enabled) {
		graphics.p7_compute_required  = 0;
		graphics.p7_fragment_required = 0;
	}

	auto features13 = required_features13;
	// (Without robustness2 the chain still takes the barycentrics where the GPU has them: robustness2.pNext's head.)
	features13.pNext = robustness2_ext_enabled ? static_cast<void*>(&robustness2) : robustness2.pNext;
	features13.robustImageAccess   = supported_features13.robustImageAccess;
	features13.subgroupSizeControl = subgroup_size_control_enabled ? VK_TRUE : VK_FALSE;
	features13.pipelineCreationCacheControl = supported_features13.pipelineCreationCacheControl;
	// KYTY_FSR4=1: the arithmetic and image access FSR 4's shaders declare, each only where the GPU has it (the RX 6000
	// series does: RADV on RDNA 2).
	if (fsr4_device) {
		features12.shaderFloat16 = supported_features12.shaderFloat16;
		features12.shaderInt8    = supported_features12.shaderInt8;
		features13.shaderIntegerDotProduct = supported_features13.shaderIntegerDotProduct;
		device_features.shaderStorageImageReadWithoutFormat = supported_features2.features.shaderStorageImageReadWithoutFormat;
		std::printf("Vulkan: FSR 4 device features: float16 %u, int8 %u, integer dot product %u, storage image read without "
		            "format %u, compute shader derivatives %u, coherent memory %u\n",
		            supported_features12.shaderFloat16, supported_features12.shaderInt8,
		            supported_features13.shaderIntegerDotProduct,
		            supported_features2.features.shaderStorageImageReadWithoutFormat,
		            derivatives_extension && (supported_derivatives.computeDerivativeGroupQuads ||
		                                      supported_derivatives.computeDerivativeGroupLinear),
		            coherent_extension && supported_coherent.deviceCoherentMemory);
	}
	graphics.pipeline_cache_control_enabled = features13.pipelineCreationCacheControl == VK_TRUE;

	LOGF("Vulkan robustness: robustImageAccess=%s robustImageAccess2=%s\n",
	     features13.robustImageAccess == VK_TRUE ? "true" : "false",
	     robustness2_ext_enabled && robustness2.robustImageAccess2 == VK_TRUE ? "true" : "false");

	vk::DeviceCreateInfo create_info {};
	vk::PhysicalDeviceMeshShaderFeaturesEXT mesh_features {};
	mesh_features.pNext                 = &features13;
	mesh_features.meshShader            = graphics.mesh_shader_enabled;
	create_info.sType                   = vk::StructureType::eDeviceCreateInfo;
	feedback_dynamic.pNext =
	    mesh_extension ? static_cast<void*>(&mesh_features) : static_cast<void*>(&features13);
	create_info.pNext = graphics.attachment_feedback_loop_enabled
	                        ? static_cast<void*>(&feedback_layout)
	                        : feedback_dynamic.pNext;
	if (graphics.provoking_vertex_last_enabled) {
		provoking_vertex.pNext = const_cast<void*>(create_info.pNext);
		provoking_vertex.transformFeedbackPreservesProvokingVertex = VK_FALSE;
		create_info.pNext = &provoking_vertex;
	}
	vk::PhysicalDevicePresentIdFeaturesKHR present_id {};
	if (HasExtension(device_extensions, VK_KHR_PRESENT_ID_EXTENSION_NAME)) {
		present_id.presentId = VK_TRUE;
		present_id.pNext     = const_cast<void*>(create_info.pNext);
		create_info.pNext    = &present_id;
	}
	vk::PhysicalDevicePipelineBinaryFeaturesKHR     binaries {};
	vk::PhysicalDeviceMaintenance5FeaturesKHR       maintenance5 {};
	vk::DevicePipelineBinaryInternalCacheControlKHR internal_cache {};
	if (graphics.maintenance5_enabled) {
		maintenance5.maintenance5 = VK_TRUE;
		maintenance5.pNext        = const_cast<void*>(create_info.pNext);
		create_info.pNext         = &maintenance5;
	}
	vk::PhysicalDeviceMaintenance7FeaturesKHR maintenance7 {};
	if (graphics.maintenance7_enabled) {
		maintenance7.maintenance7 = VK_TRUE;
		maintenance7.pNext        = const_cast<void*>(create_info.pNext);
		create_info.pNext         = &maintenance7;
	}
	if (graphics.pipeline_binaries_enabled) {
		binaries.pipelineBinaries = VK_TRUE;
		binaries.pNext            = const_cast<void*>(create_info.pNext);
		create_info.pNext         = &binaries;
		vk::PhysicalDevicePipelineBinaryPropertiesKHR binary_properties {};
		vk::PhysicalDeviceProperties2                 properties {};
		properties.pNext = &binary_properties;
		physical_device.getProperties2(&properties);
		std::printf("Vulkan pipeline binaries: internal cache %u (control %u, preferred %u, precompiled %u), compressed %u\n",
		            binary_properties.pipelineBinaryInternalCache, binary_properties.pipelineBinaryInternalCacheControl,
		            binary_properties.pipelineBinaryPrefersInternalCache,
		            binary_properties.pipelineBinaryPrecompiledInternalCache, binary_properties.pipelineBinaryCompressedData);
		if (!graphics.pipeline_binary_internal_cache && binary_properties.pipelineBinaryInternalCacheControl) {
			internal_cache.disableInternalCache = VK_TRUE;
			internal_cache.pNext                = create_info.pNext;
			create_info.pNext                   = &internal_cache;
		}
	}
	vk::PhysicalDeviceCopyMemoryIndirectFeaturesNV copy_indirect {};
	if (graphics.copy_memory_indirect_enabled) {
		copy_indirect.indirectCopy = VK_TRUE;
		copy_indirect.pNext        = const_cast<void*>(create_info.pNext);
		create_info.pNext          = &copy_indirect;
	}
	vk::PhysicalDevicePipelineExecutablePropertiesFeaturesKHR executables {};
	if (graphics.pipeline_statistics_enabled) {
		executables.pipelineExecutableInfo = VK_TRUE;
		executables.pNext                  = const_cast<void*>(create_info.pNext);
		create_info.pNext                  = &executables;
	}
	vk::PhysicalDeviceMemoryPriorityFeaturesEXT memory_priority {};
	if (graphics.memory_priority_enabled) {
		memory_priority.memoryPriority = VK_TRUE;
		memory_priority.pNext          = const_cast<void*>(create_info.pNext);
		create_info.pNext              = &memory_priority;
	}
	vk::PhysicalDeviceFaultFeaturesEXT fault_features {};
	const bool fault_extension = HasExtension(device_extensions, VK_EXT_DEVICE_FAULT_EXTENSION_NAME);
	if (fault_extension) {
		fault_features.deviceFault = VK_TRUE;
		fault_features.pNext       = const_cast<void*>(create_info.pNext);
		create_info.pNext          = &fault_features;
	}
	vk::PhysicalDeviceComputeShaderDerivativesFeaturesKHR derivatives {};
	if (derivatives_extension) {
		derivatives.computeDerivativeGroupQuads  = supported_derivatives.computeDerivativeGroupQuads;
		derivatives.computeDerivativeGroupLinear = supported_derivatives.computeDerivativeGroupLinear;
		derivatives.pNext                        = const_cast<void*>(create_info.pNext);
		create_info.pNext                        = &derivatives;
	}
	vk::PhysicalDeviceCoherentMemoryFeaturesAMD coherent {};
	if (coherent_extension && supported_coherent.deviceCoherentMemory) {
		coherent.deviceCoherentMemory = VK_TRUE;
		coherent.pNext                = const_cast<void*>(create_info.pNext);
		create_info.pNext             = &coherent;
	}
	vk::PhysicalDeviceFragmentShaderInterlockFeaturesEXT pixel_interlock {};
	ChainPixelInterlock(graphics, create_info, pixel_interlock, device_features);
	vk::PhysicalDeviceAddressBindingReportFeaturesEXT binding_report {};
	if (graphics.address_binding_report) {
		binding_report.reportAddressBinding = VK_TRUE;
		binding_report.pNext                = const_cast<void*>(create_info.pNext);
		create_info.pNext                   = &binding_report;
	}
	// RADV (Mesa 26.3 and later) gives a pixel shader that writes depth a PS epilog when the depth
	// test is dynamic, but makes the epilogs' cache only with this EXT feature on. With the Vulkan
	// 1.3 core dynamic states alone (all the renderer uses), the first such draw crashed in the
	// driver, in every mode (a null hash function in radv_shader_part_cache_get). Upstream KytyPS5
	// enables it for the same reason (#1906). Both device creations add the extension, on RADV only
	// (RadvEpilogCacheExtension).
	vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT extended_dynamic_state {};
	if (HasExtension(device_extensions, VK_EXT_EXTENDED_DYNAMIC_STATE_EXTENSION_NAME)) {
		extended_dynamic_state.extendedDynamicState = VK_TRUE;
		extended_dynamic_state.pNext                = const_cast<void*>(create_info.pNext);
		create_info.pNext                           = &extended_dynamic_state;
	}
	create_info.flags                   = {};
	create_info.pQueueCreateInfos       = queue_create_infos.data();
	create_info.queueCreateInfoCount    = queue_create_count;
	create_info.enabledExtensionCount   = static_cast<uint32_t>(device_extensions.size());
	create_info.ppEnabledExtensionNames = device_extensions.data();
	create_info.pEnabledFeatures        = &device_features;

	vk::Device device = nullptr;

	VkPhysicalDeviceAntiLagFeaturesAMD anti_lag {};
	AntiLag::ChainFeature(physical_device, device_extensions, create_info, anti_lag);
	create_info.pNext = Libs::Graphics::Xess::ChainDeviceFeatures(device_extensions, const_cast<void*>(create_info.pNext)); // (Traído de kytyps5: XeSS)
	// (fork) Nuestro FSR 4: the INT8/DOT4 model's features where the device has them (local/fsr4-sr.h); KYTY_FSR4=1's
	// (Linux, AMD's DLLs) already chains the derivatives struct itself.
	create_info.pNext = RtDispositivo::EncadenarFeatures(physical_device, device_extensions, const_cast<void*>(create_info.pNext)); // (fork-weave-rt)
	const void* chain_without_fsr4 = create_info.pNext;
	if (!Fsr4Linux::Requested())
		create_info.pNext = Libs::Graphics::Fsr4::ChainDeviceFeatures(physical_device, device_extensions, features12, features13,
		                                                              device_features, const_cast<void*>(create_info.pNext));
	// (Frame generation's device creation reserves host address space below 1 TiB: the range kept free for it, issue #45.)
	LibKernel::Memory::ReleaseFrameGenAddressHole();
	vk::Result result = vk::Result::eErrorInitializationFailed;
	if (!CreateDeviceGuarded(physical_device, create_info, device, result)) {
		// (fork) A third-party Vulkan layer (RTSS, OBS/Wallpaper Engine's capture hook) faulted inside vkCreateDevice
		// with nuestro FSR 4's additions (VK_KHR/NV_compute_shader_derivatives + its feature struct, the integer dot
		// product extension): once more without them; FSR 4 off, FSR 3.1 instead of closing the game.
		std::printf("vkCreateDevice: exception inside a Vulkan layer/driver; again without FSR 4's extensions\n");
		std::fflush(stdout);
		Libs::Graphics::Fsr4::DisableDevice();
		static std::vector<const char*> retry_extensions;
		retry_extensions.clear();
		for (const char* e: device_extensions)
			if (std::strcmp(e, VK_KHR_COMPUTE_SHADER_DERIVATIVES_EXTENSION_NAME) != 0 &&
			    std::strcmp(e, VK_NV_COMPUTE_SHADER_DERIVATIVES_EXTENSION_NAME) != 0 &&
			    std::strcmp(e, VK_KHR_SHADER_INTEGER_DOT_PRODUCT_EXTENSION_NAME) != 0)
				retry_extensions.push_back(e);
		create_info.pNext                   = chain_without_fsr4;
		create_info.enabledExtensionCount   = static_cast<uint32_t>(retry_extensions.size());
		create_info.ppEnabledExtensionNames = retry_extensions.data();
		device                              = nullptr;
		if (!CreateDeviceGuarded(physical_device, create_info, device, result)) result = vk::Result::eErrorInitializationFailed;
	}
	RtDispositivo::Informar(result == vk::Result::eSuccess); // (fork-weave-rt) [rt] solo con KYTY_HWRT=1
	if (result != vk::Result::eSuccess) {
		LOGF("vkCreateDevice failed: %s\n", vk::to_string(result).c_str());
		std::printf("vkCreateDevice failed: %s (%u extensions)\n", vk::to_string(result).c_str(),
		            create_info.enabledExtensionCount);
		for (uint32_t i = 0; i < create_info.enabledExtensionCount; ++i)
			std::printf("  extension %s\n", create_info.ppEnabledExtensionNames[i]);
		std::fflush(stdout);
		return nullptr;
	}
	if (fault_extension) DeviceFault::Enable(device, VULKAN_HPP_DEFAULT_DISPATCHER.vkGetDeviceProcAddr);

	return device;
}

static void VulkanGetExtensions(SDL_Window* window, VulkanExtensions& r) {
	EXIT_IF(window == nullptr);

	uint32_t required_extensions_count = 0;

	auto sdl_result = SDL_Vulkan_GetInstanceExtensions(window, &required_extensions_count, nullptr);

	EXIT_NOT_IMPLEMENTED(sdl_result == SDL_FALSE);
	EXIT_NOT_IMPLEMENTED(required_extensions_count == 0);

	r.required_extensions =
	    std::vector<const char*>(required_extensions_count); // @suppress("Ambiguous problem")
	std::memset(r.required_extensions.data(), 0,
	            sizeof(const char*) * r.required_extensions.size());

	sdl_result = SDL_Vulkan_GetInstanceExtensions(window, &required_extensions_count,
	                                              r.required_extensions.data());

	EXIT_NOT_IMPLEMENTED(sdl_result == SDL_FALSE);
	EXIT_NOT_IMPLEMENTED(required_extensions_count == 0);
	EXIT_NOT_IMPLEMENTED(required_extensions_count != r.required_extensions.size());

	r.available_extensions =
	    EnumerateVulkan<vk::ExtensionProperties>( // @suppress("Ambiguous problem")
	        "vkEnumerateInstanceExtensionProperties",
	        [](uint32_t* count, vk::ExtensionProperties* values) {
		        return vk::enumerateInstanceExtensionProperties(nullptr, count, values);
	        });

	r.enable_validation_layers = Config::VulkanValidationEnabled() || Config::SyncValidationEnabled();
	// HDR10 surface formats (VK_COLOR_SPACE_HDR10_ST2084_EXT) are listed only with this extension.
	if (Config::HdrEnabled() &&
	    HasExtension(r.available_extensions, VK_EXT_SWAPCHAIN_COLOR_SPACE_EXTENSION_NAME) &&
	    !HasExtension(r.required_extensions, VK_EXT_SWAPCHAIN_COLOR_SPACE_EXTENSION_NAME)) {
		r.required_extensions.push_back(VK_EXT_SWAPCHAIN_COLOR_SPACE_EXTENSION_NAME);
	}

#if defined(_WIN32)
	// KYTY_FULLSCREEN_EXCLUSIVE (issue #166): VK_EXT_full_screen_exclusive needs this instance extension. (Unset too:
	// an AMD GPU, known only after the instance, keeps out of exclusive fullscreen by default.)
	if (HasExtension(r.available_extensions, VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME) &&
	    !HasExtension(r.required_extensions, VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME)) {
		r.required_extensions.push_back(VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME);
	}
#endif

	if (HasExtension(r.available_extensions, VK_EXT_DEBUG_UTILS_EXTENSION_NAME)) {
		r.required_extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	} else {
		r.enable_validation_layers = false;
	}

	for (const char* ext: r.required_extensions) {
		LOGF("Vulkan required extension: %s\n", ext);
	}

	for (const auto& ext: r.available_extensions) {
		LOGF("Vulkan available extension: %s, version = %u\n", ext.extensionName.data(),
		     ext.specVersion);
	}

	r.available_layers = EnumerateVulkan<vk::LayerProperties>( // @suppress("Ambiguous problem")
	    "vkEnumerateInstanceLayerProperties", [](uint32_t* count, vk::LayerProperties* values) {
		    return vk::enumerateInstanceLayerProperties(count, values);
	    });

	for (const auto& l: r.available_layers) {
		LOGF("Vulkan available layer: %s, specVersion = %u, implVersion = %u, %s\n",
		     l.layerName.data(), l.specVersion, l.implementationVersion, l.description.data());
	}

	r.required_layers = {"VK_LAYER_KHRONOS_validation"};

	if (r.enable_validation_layers) {
		for (const char* l: r.required_layers) {
			if (!HasLayer(r.available_layers, l)) {
				LOGF("no validation layer: %s\n", l);
				r.enable_validation_layers = false;
				break;
			}
		}
	}

	if (r.enable_validation_layers) {
		auto available_extensions = EnumerateVulkan<vk::ExtensionProperties>(
		    "vkEnumerateInstanceExtensionProperties",
		    [](uint32_t* count, vk::ExtensionProperties* values) {
			    return vk::enumerateInstanceExtensionProperties("VK_LAYER_KHRONOS_validation",
			                                                    count, values);
		    });

		for (const auto& ext: available_extensions) {
			LOGF("VK_LAYER_KHRONOS_validation available extension: %s, version = %u\n",
			     ext.extensionName.data(), ext.specVersion);
		}

		if (HasExtension(available_extensions, VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME)) {
			r.required_extensions.push_back(VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME);
		} else {
			r.enable_validation_layers = false;
		}
	}
}

static VKAPI_ATTR vk::Bool32 VKAPI_CALL VulkanDebugMessengerCallback(
    vk::DebugUtilsMessageSeverityFlagBitsEXT      message_severity,
    vk::DebugUtilsMessageTypeFlagsEXT             message_types,
    const vk::DebugUtilsMessengerCallbackDataEXT* callback_data, void* /*user_data*/) {
	EXIT_IF(callback_data == nullptr);
	EXIT_IF(callback_data->pMessage == nullptr);

	const char*     severity_str   = nullptr;
	fmt::text_style severity_style = Log::Color::Default;
	bool            skip           = false;
	bool            error          = false;
	bool            debug_printf   = false;
	switch (message_severity) {
		case vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose:
			severity_str   = "V";
			severity_style = Log::Color::BrightWhite;
			skip           = true;
			break;
		case vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo:
			if ((message_types & vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation) &&
			    Config::SpirvDebugPrintfEnabled() && callback_data->pMessageIdName != nullptr &&
			    strcmp(callback_data->pMessageIdName, "UNASSIGNED-DEBUG-PRINTF") == 0) {
				debug_printf   = true;
				severity_style = Log::Color::BrightYellow;
				skip           = true;
			} else {
				severity_str   = "I";
				severity_style = Log::Color::Default;
				skip           = true;
			}
			break;
		case vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning:
			severity_str   = "W";
			severity_style = Log::Color::Red;
			break;
		case vk::DebugUtilsMessageSeverityFlagBitsEXT::eError:
			severity_str   = "E";
			severity_style = Log::Color::BrightRed;
			// Only validation errors are fatal; GENERAL-type errors can come
			// from unrelated loader/layer issues (e.g. a broken overlay).
			error = static_cast<bool>(message_types &
			                          vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
			break;
		default: severity_str = "?";
	}

	if (error && Config::SyncValidationEnabled()) {
		// (KYTY_VULKAN_SYNCVAL: logged, not fatal: 5 messages of a kind - the id and the message's first 240 characters
		// with the digits left out, so the same hazard on another handle or command is not a new kind - and 20000 in
		// all; the layer's own limit of 10 an id is off, KYTY_VULKAN_SYNCVAL sets VK_KHRONOS_VALIDATION_ENABLE_MESSAGE_LIMIT.)
		static std::mutex                                logged_mutex;
		static std::unordered_map<std::string, uint32_t> logged;
		static uint32_t                                  total = 0;
		const std::string id = callback_data->pMessageIdName != nullptr ? callback_data->pMessageIdName : "?";
		std::string       kind = id + ':';
		for (const char* at = callback_data->pMessage; *at != '\0' && kind.size() < id.size() + 240; ++at)
			if (*at < '0' || *at > '9') kind += *at;
		std::lock_guard lock(logged_mutex);
		if (const auto count = ++logged[kind]; count <= 5 && ++total <= 20000) {
			std::printf("SYNCVAL %s #%u (kinds %zu): %s\n", id.c_str(), count, logged.size(), callback_data->pMessage);
			std::fflush(stdout);
		}
		return VK_FALSE;
	}
	if (error) {
		EXIT_COLOR(severity_style, "[Vulkan][%s][%u]: %s\n", severity_str,
		           static_cast<uint32_t>(message_types), callback_data->pMessage);
	}

	if (!skip) {
		LOGF_COLOR(severity_style, "[Vulkan][%s][%u]: %s\n", severity_str,
		           static_cast<uint32_t>(message_types), callback_data->pMessage);
	}

	if (debug_printf) {
		auto strs = Common::Split(std::string(callback_data->pMessage), '|');
		if (!strs.empty()) {
			LOGF_COLOR(severity_style, "%s\n", strs[strs.size() - 1].c_str());
		}
	}

	return VK_FALSE;
}

static VKAPI_ATTR vk::Result VKAPI_CALL VulkanCreateDebugUtilsMessengerEXT(
    vk::Instance instance, const vk::DebugUtilsMessengerCreateInfoEXT* create_info,
    const vk::AllocationCallbacks* allocator, vk::DebugUtilsMessengerEXT* messenger) {
	EXIT_IF(instance == nullptr);

	if (auto func = VULKAN_HPP_DEFAULT_DISPATCHER.vkCreateDebugUtilsMessengerEXT; func != nullptr) {
		return instance.createDebugUtilsMessengerEXT(create_info, allocator, messenger);
	}
	return vk::Result::eErrorExtensionNotPresent;
}

static void VulkanCheckInstanceVersion() {
	uint32_t version = VK_API_VERSION_1_0;

	if (VULKAN_HPP_DEFAULT_DISPATCHER.vkEnumerateInstanceVersion != nullptr) {
		auto result = vk::enumerateInstanceVersion(&version);
		if (result != vk::Result::eSuccess) {
			EXIT("Could not query Vulkan loader version: %s\n", vk::to_string(result).c_str());
		}
	}

	LOGF("Vulkan loader version: %u.%u.%u\n", VK_VERSION_MAJOR(version), VK_VERSION_MINOR(version),
	     VK_VERSION_PATCH(version));
	if (version < VULKAN_TARGET_API_VERSION) {
		EXIT("Vulkan %u.%u is required, but loader supports only %u.%u.%u\n",
		     VK_VERSION_MAJOR(VULKAN_TARGET_API_VERSION),
		     VK_VERSION_MINOR(VULKAN_TARGET_API_VERSION), VK_VERSION_MAJOR(version),
		     VK_VERSION_MINOR(version), VK_VERSION_PATCH(version));
	}
}

void WindowContext::CreateVulkan() {
	EXIT_IF(window == nullptr);
	EXIT_IF(graphic_ctx.instance != nullptr);
	EXIT_IF(graphic_ctx.physical_device != nullptr);
	EXIT_IF(graphic_ctx.device != nullptr);
	EXIT_IF(surface != nullptr);

	auto get_instance_proc_addr =
	    reinterpret_cast<PFN_vkGetInstanceProcAddr>(SDL_Vulkan_GetVkGetInstanceProcAddr());
	if (get_instance_proc_addr == nullptr) {
		EXIT("Could not load Vulkan: %s\n", SDL_GetError());
	}
	VULKAN_HPP_DEFAULT_DISPATCHER.init(get_instance_proc_addr);

	VulkanExtensions r;
	VulkanGetExtensions(window, r);
	VulkanCheckInstanceVersion();

	vk::ApplicationInfo app_info {};
	app_info.sType              = vk::StructureType::eApplicationInfo;
	app_info.pNext              = nullptr;
	app_info.pApplicationName   = "Kyty";
	app_info.applicationVersion = 1;
	app_info.pEngineName        = "Kyty";
	app_info.engineVersion      = 1;
	app_info.apiVersion         = VULKAN_TARGET_API_VERSION; // NOLINT

	if (Config::SpirvDebugPrintfEnabled() && Config::GpuAssistedValidationEnabled()) {
		EXIT("--spirv-debug-printf and --gpu-assisted-validation are mutually exclusive\n");
	}

	vk::ValidationFeatureEnableEXT enabled_features[4]    = {};
	uint32_t                       enabled_features_count = 0;
	// KYTY_VULKAN_SYNCVAL: synchronization validation; alone (without --vulkan-validation) the other checks are off.
	vk::ValidationFeatureDisableEXT disabled_features[5]    = {};
	uint32_t                        disabled_features_count = 0;
	if (Config::SyncValidationEnabled()) {
		// (Read by the layer when the instance is made: every hazard reaches the callback, which limits them itself.)
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		_putenv_s("VK_KHRONOS_VALIDATION_ENABLE_MESSAGE_LIMIT", "false");
		_putenv_s("VK_KHRONOS_VALIDATION_SYNCVAL_MESSAGE_EXTRA_PROPERTIES", "true");
#else
		setenv("VK_KHRONOS_VALIDATION_ENABLE_MESSAGE_LIMIT", "false", 1);
		setenv("VK_KHRONOS_VALIDATION_SYNCVAL_MESSAGE_EXTRA_PROPERTIES", "true", 1);
#endif
		enabled_features[enabled_features_count++] = vk::ValidationFeatureEnableEXT::eSynchronizationValidation;
		if (!Config::VulkanValidationEnabled()) {
			for (const auto feature: {vk::ValidationFeatureDisableEXT::eCoreChecks, vk::ValidationFeatureDisableEXT::eThreadSafety,
			                          vk::ValidationFeatureDisableEXT::eApiParameters,
			                          vk::ValidationFeatureDisableEXT::eObjectLifetimes, vk::ValidationFeatureDisableEXT::eShaders})
				disabled_features[disabled_features_count++] = feature;
		}
		std::printf("Vulkan synchronization validation is enabled (KYTY_VULKAN_SYNCVAL): hazards are logged as SYNCVAL lines\n");
		std::fflush(stdout);
	}
#ifdef KYTY_ENABLE_BEST_PRACTICES
	enabled_features[enabled_features_count++] = vk::ValidationFeatureEnableEXT::eBestPractices;
#endif
#ifdef KYTY_ENABLE_DEBUG_PRINTF
	if (Config::SpirvDebugPrintfEnabled()) {
		enabled_features[enabled_features_count++] = vk::ValidationFeatureEnableEXT::eDebugPrintf;
	}
#endif
	if (Config::GpuAssistedValidationEnabled()) {
		enabled_features[enabled_features_count++] = vk::ValidationFeatureEnableEXT::eGpuAssisted;
		LOGF("Vulkan GPU-assisted validation is enabled; expect a large slowdown\n");
		std::printf("Vulkan GPU-assisted validation is enabled; expect a large slowdown\n");
		std::fflush(stdout);
	}

	vk::ValidationFeaturesEXT validation_features {};
	validation_features.sType                          = vk::StructureType::eValidationFeaturesEXT;
	validation_features.pNext                          = nullptr;
	validation_features.enabledValidationFeatureCount  = enabled_features_count;
	validation_features.pEnabledValidationFeatures     = enabled_features;
	validation_features.disabledValidationFeatureCount = disabled_features_count;
	validation_features.pDisabledValidationFeatures    = disabled_features_count != 0 ? disabled_features : nullptr;

	vk::DebugUtilsMessengerCreateInfoEXT dbg_create_info {};
	dbg_create_info.sType           = vk::StructureType::eDebugUtilsMessengerCreateInfoEXT;
	dbg_create_info.pNext           = &validation_features;
	dbg_create_info.flags           = {};
	dbg_create_info.messageSeverity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose |
	                                  vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo |
	                                  vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
	                                  vk::DebugUtilsMessageSeverityFlagBitsEXT::eError;
	dbg_create_info.messageType     = vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
	                                  vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation |
	                                  vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance;
	dbg_create_info.pfnUserCallback = VulkanDebugMessengerCallback;
	dbg_create_info.pUserData       = nullptr;

	vk::InstanceCreateInfo inst_info {};
	inst_info.sType                   = vk::StructureType::eInstanceCreateInfo;
	inst_info.pNext                   = (r.enable_validation_layers ? &dbg_create_info : nullptr);
	inst_info.flags                   = {};
#if defined(__APPLE__)
	// MoltenVK requires VK_KHR_portability_enumeration + flag to surface
	// portability devices. Without this, enumeratePhysicalDevices hides the
	// MoltenVK adapter on some driver versions.
	if (HasExtension(r.available_extensions, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME)) {
		if (!HasExtension(r.required_extensions, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME)) {
			r.required_extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
		}
		inst_info.flags |= vk::InstanceCreateFlagBits::eEnumeratePortabilityKHR;
		LOGF("Vulkan instance: enabled %s\n", VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
	}
#endif
	inst_info.pApplicationInfo        = &app_info;
	// Linux DLSS (KYTY_UPSCALER=dlss): the instance extensions NVIDIA's NGX needs.
	FrameGen::AddInstanceExtensions(r.available_extensions, r.required_extensions);
	inst_info.enabledExtensionCount   = static_cast<uint32_t>(r.required_extensions.size());
	inst_info.ppEnabledExtensionNames = r.required_extensions.data();
	inst_info.enabledLayerCount =
	    (r.enable_validation_layers ? static_cast<uint32_t>(r.required_layers.size()) : 0);
	inst_info.ppEnabledLayerNames =
	    (r.enable_validation_layers ? r.required_layers.data() : nullptr);

	AntiLag::BeforeInstance(); // (Mesa's anti-lag layer is implicit: an environment variable before the instance)
	const vk::Result result = vk::createInstance(&inst_info, nullptr, &graphic_ctx.instance);
	switch (result) {
		case vk::Result::eSuccess: break;
		case vk::Result::eErrorIncompatibleDriver:
			EXIT("Unable to find a compatible Vulkan Driver");
		default: EXIT("Could not create a Vulkan instance (for unknown reasons)");
	}
	VULKAN_HPP_DEFAULT_DISPATCHER.init(graphic_ctx.instance);

	if (r.enable_validation_layers) {
		dbg_create_info.pNext = nullptr;
		if (VulkanCreateDebugUtilsMessengerEXT(graphic_ctx.instance, &dbg_create_info, nullptr,
		                                       &graphic_ctx.debug_messenger) !=
		    vk::Result::eSuccess) {
			EXIT("Could not create debug messenger");
		}
	}

	vk::SurfaceKHR::CType native_surface = VK_NULL_HANDLE;
	if (SDL_Vulkan_CreateSurface(window, static_cast<vk::Instance::CType>(graphic_ctx.instance),
	                             &native_surface) == SDL_FALSE) {
		EXIT("Could not create a Vulkan surface");
	}
	surface = native_surface;

	std::vector<const char*> device_extensions = {
	    VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_EXT_DEPTH_CLIP_CONTROL_EXTENSION_NAME,
	    VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME, "VK_KHR_maintenance1"};

#if defined(__APPLE__)
	// MoltenVK lacks VK_EXT_depth_clip_enable and VK_EXT_color_write_enable; the renderer
	// falls back to default depth clipping and static color-write masks on macOS. It also
	// requires VK_KHR_portability_subset per the Vulkan portability spec.
	device_extensions.push_back("VK_KHR_portability_subset");
#else
	device_extensions.push_back(VK_EXT_DEPTH_CLIP_ENABLE_EXTENSION_NAME);
	device_extensions.push_back(VK_EXT_COLOR_WRITE_ENABLE_EXTENSION_NAME);
#endif

#ifdef KYTY_ENABLE_DEBUG_PRINTF
	if (Config::SpirvDebugPrintfEnabled()) {
		device_extensions.push_back(VK_KHR_SHADER_NON_SEMANTIC_INFO_EXTENSION_NAME);
	}
#endif

	uint32_t queue_family = static_cast<uint32_t>(-1);

	VulkanFindPhysicalDevice(graphic_ctx.instance, surface, device_extensions, surface_capabilities,
	                         graphic_ctx.physical_device, queue_family);

	if (graphic_ctx.physical_device == nullptr) {
		EXIT("Could not find suitable device: no Vulkan GPU has what the emulator needs (the log's lines above name what "
		     "each one lacks; NVIDIA cards need a GeForce GTX 16 or RTX 20 series or newer)");
	}

	vk::PhysicalDevicePushDescriptorProperties push_descriptor_properties {};
	vk::PhysicalDeviceProperties2              physical_device_properties {};
	push_descriptor_properties.sType = vk::StructureType::ePhysicalDevicePushDescriptorProperties;
	push_descriptor_properties.pNext = nullptr;
	physical_device_properties.sType = vk::StructureType::ePhysicalDeviceProperties2;
	physical_device_properties.pNext = &push_descriptor_properties;
	graphic_ctx.physical_device.getProperties2(&physical_device_properties);
	graphic_ctx.physical_device_properties = physical_device_properties.properties;
	graphic_ctx.max_push_descriptors       = push_descriptor_properties.maxPushDescriptors;
	graphic_ctx.physical_device.getMemoryProperties(&graphic_ctx.physical_device_memory_properties);
	const auto& device_properties = graphic_ctx.GetPhysicalDeviceProperties();

	LOGF("Select device: %s\n", device_properties.deviceName.data());

	const vk::PhysicalDeviceImageFormatInfo2 block_texel_view_info {
	    .format = vk::Format::eBc1RgbaUnormBlock,
	    .type = vk::ImageType::e2D,
	    .tiling = vk::ImageTiling::eOptimal,
	    .usage = vk::ImageUsageFlagBits::eSampled,
	    .flags = vk::ImageCreateFlagBits::eBlockTexelViewCompatible,
	};
	const auto block_texel_view_props =
	    graphic_ctx.physical_device.getImageFormatProperties2(block_texel_view_info);
	graphic_ctx.supports_block_texel_view = block_texel_view_props.result == vk::Result::eSuccess;
	LOGF("Block Texel View support: %s\n", graphic_ctx.supports_block_texel_view ? "Yes" : "No");

	bool checkpoints = false;
	{
		auto available_extensions = EnumerateVulkan<vk::ExtensionProperties>(
		    "vkEnumerateDeviceExtensionProperties",
		    [&](uint32_t* count, vk::ExtensionProperties* values) {
			    return graphic_ctx.physical_device.enumerateDeviceExtensionProperties(
			        nullptr, count, values);
		    });

		if (HasExtension(available_extensions, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME)) {
			device_extensions.push_back(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
			graphic_ctx.memory_budget_ext_enabled = true;
		}
		// KYTY_SIMULATE_VRAM_MB: the start-up ballast keeps its video memory over the game's (priorities).
		if (const char* simulate = std::getenv("KYTY_SIMULATE_VRAM_MB");
		    simulate != nullptr && std::strtoull(simulate, nullptr, 10) > 0 &&
		    HasExtension(available_extensions, VK_EXT_MEMORY_PRIORITY_EXTENSION_NAME)) {
			device_extensions.push_back(VK_EXT_MEMORY_PRIORITY_EXTENSION_NAME);
			graphic_ctx.memory_priority_enabled = true;
		}
		for (const auto* extension: {VK_EXT_ROBUSTNESS_2_EXTENSION_NAME,
		                             VK_EXT_PROVOKING_VERTEX_EXTENSION_NAME,
		                             VK_EXT_MESH_SHADER_EXTENSION_NAME,
		                             VK_EXT_DEPTH_RANGE_UNRESTRICTED_EXTENSION_NAME,
		                             VK_EXT_DEVICE_FAULT_EXTENSION_NAME,
		                             VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME}) {
			if (HasExtension(available_extensions, extension)) {
				device_extensions.push_back(extension);
			}
		}
		// (RADV's PS epilogs: VulkanCreateDevice.)
		RadvEpilogCacheExtension(graphic_ctx.physical_device, available_extensions, device_extensions);
		(void)AmdExplicitVertexBarycentrics(graphic_ctx.physical_device, available_extensions, device_extensions, graphic_ctx);
		(void)PixelInterlockExtension(graphic_ctx.physical_device, available_extensions, device_extensions, graphic_ctx, true);
		(void)AddressBindingReport(graphic_ctx.physical_device, available_extensions, device_extensions, graphic_ctx);
		// KYTY_GPU_CHECKPOINTS (diagnostic): the pipelines a GPU hang or fault ran (device-fault.h).
		if (DeviceFault::CheckpointsRequested() &&
		    HasExtension(available_extensions, VK_NV_DEVICE_DIAGNOSTIC_CHECKPOINTS_EXTENSION_NAME)) {
			device_extensions.push_back(VK_NV_DEVICE_DIAGNOSTIC_CHECKPOINTS_EXTENSION_NAME);
			checkpoints = true;
		}
		if (HasExtension(available_extensions, VK_EXT_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_EXTENSION_NAME) &&
		    HasExtension(available_extensions, VK_EXT_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_EXTENSION_NAME)) {
			device_extensions.push_back(VK_EXT_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_EXTENSION_NAME);
			device_extensions.push_back(VK_EXT_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_EXTENSION_NAME);
		}
		// KYTY_FRAMEGEN: Streamline enables VK_NV_low_latency2 (Reflex) without the present-id
		// extension it requires; current drivers then refuse the device.
		if ((FrameGen::Requested() || FrameGen::DlssgPreparada()) && HasExtension(available_extensions, VK_KHR_PRESENT_ID_EXTENSION_NAME)) {
			device_extensions.push_back(VK_KHR_PRESENT_ID_EXTENSION_NAME);
		}
		// KYTY_FRAMEGEN_BACKEND=fsr: FidelityFX's Vulkan backend calls the functions of the extensions the GPU offers, not
		// of those the device enabled (its GPU breadcrumbs: vkGetBufferMemoryRequirements2KHR, vkCmdWriteBufferMarker2AMD;
		// without them a call through a null pointer as its frame generation context was made).
		if (FrameGen::FsrPreparada()) {
			for (const auto* extension: {VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME, VK_KHR_DEDICATED_ALLOCATION_EXTENSION_NAME,
			                             VK_AMD_BUFFER_MARKER_EXTENSION_NAME, VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME}) {
				if (HasExtension(available_extensions, extension) && !HasExtension(device_extensions, extension)) {
					device_extensions.push_back(extension);
				}
			}
		}
		AddPipelineBinaryExtensions(available_extensions, device_extensions);
		AddSecondaryExtensions(available_extensions, device_extensions);
		AddCopyMemoryIndirectExtension(available_extensions, device_extensions);
		AntiLag::AddDeviceExtension(available_extensions, device_extensions); // (KYTY_LOW_LATENCY)
		RtDispositivo::AnadirExtensiones(available_extensions, device_extensions); // (fork-weave-rt) solo con KYTY_HWRT=1
		// (Traído de kytyps5, GPL-2) KYTY_REFLEX: NVIDIA Reflex propio sin DLSS-G (VK_NV_low_latency2 + VK_KHR_present_id).
		AntiLag::ReflexAddDeviceExtensions(graphic_ctx.physical_device, available_extensions, device_extensions);
		// KYTY_FSR4=1 (Linux): the extensions AMD's FSR 4 shaders and Vulkan backend use (fsr4-linux.h).
		Fsr4Linux::AddDeviceExtensions(available_extensions, device_extensions);
		// (fork) Nuestro FSR 4 (KYTY_UPSCALER=fsr4, or every upscaler live): compute derivatives, integer dot product.
		if (!Fsr4Linux::Requested()) Libs::Graphics::Fsr4::AddDeviceExtensions(available_extensions, device_extensions);
		// KYTY_PIPELINE_STATS=<hash,...> (diagnostic): the driver's statistics of those compute programs' pipelines
		// (registers, spills, waves per SIMD: PIPESTATS lines, CreatePipelineInternal).
		if (std::getenv("KYTY_PIPELINE_STATS") != nullptr &&
		    HasExtension(available_extensions, VK_KHR_PIPELINE_EXECUTABLE_PROPERTIES_EXTENSION_NAME))
			device_extensions.push_back(VK_KHR_PIPELINE_EXECUTABLE_PROPERTIES_EXTENSION_NAME);
#if defined(_WIN32)
		// KYTY_FULLSCREEN_EXCLUSIVE (issue #166: on an RX 9060 XT fullscreen ran ~8% slower than a window until a Game Bar
		// capture took it off the driver's own path; with exclusive fullscreen disallowed it ran at the window's fps): the
		// swapchain then tells the driver whether exclusive fullscreen may be used (Swapchain::Create). Unset on an AMD
		// GPU: disallowed; =1 allows it.
		const int  asked      = FullscreenExclusiveRequest();
		const bool by_default = asked < 0 && device_properties.vendorID == 0x1002u;
		if (const int request = by_default ? 0 : asked;
		    request >= 0 && HasExtension(available_extensions, "VK_EXT_full_screen_exclusive") &&
		    HasExtension(r.required_extensions, VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME)) {
			device_extensions.push_back("VK_EXT_full_screen_exclusive");
			graphic_ctx.full_screen_exclusive         = request;
			graphic_ctx.full_screen_exclusive_default = by_default;
			if (by_default) {
				std::printf("Fullscreen: exclusive fullscreen disallowed (AMD GPU; KYTY_FULLSCREEN_EXCLUSIVE=1 allows it)\n");
			} else {
				std::printf("Fullscreen: exclusive fullscreen %s (KYTY_FULLSCREEN_EXCLUSIVE=%d)\n",
				            request == 0 ? "disallowed" : "allowed", request);
			}
		} else if (asked >= 0) {
			std::printf("Fullscreen: KYTY_FULLSCREEN_EXCLUSIVE ignored: the driver lacks VK_EXT_full_screen_exclusive\n");
		}
#endif
		// Linux DLSS (KYTY_UPSCALER=dlss): the device extensions NVIDIA's NGX needs.
		FrameGen::AddDeviceExtensions(graphic_ctx.instance, graphic_ctx.physical_device, available_extensions,
		                              device_extensions);
		// (Traído de todojuegos67-bot/kytyps5 GPL-2) Intel XeSS (KYTY_UPSCALER=xess, or every upscaler ready live): the
		// device extensions libxess.dll asks for, when it is next to the exe.
		Libs::Graphics::Xess::AddDeviceExtensions(graphic_ctx.instance, graphic_ctx.physical_device, available_extensions,
		                                          device_extensions);
	}

	VulkanInitSubgroupSizeControl(graphic_ctx.physical_device, graphic_ctx);
	// The pipelines it makes from the static precompile's binaries would stay in the driver's own cache
	// too; what it compiles goes to the local driver cache anyway. KYTY_PIPELINE_BINARY_INTERNAL_CACHE=1
	// keeps it.
	const char* internal_cache                 = std::getenv("KYTY_PIPELINE_BINARY_INTERNAL_CACHE");
	graphic_ctx.pipeline_binary_internal_cache = internal_cache != nullptr && std::string_view(internal_cache) == "1";

	// (Streamline's own answer whether DLSS-G can run here, asked before the device: the refusal below gives it.)
	const std::string frame_gen_problem = FrameGen::SupportProblem(graphic_ctx.physical_device);
	graphic_ctx.device = VulkanCreateDevice(graphic_ctx.physical_device, r, queue_family,
	                                        device_extensions, graphic_ctx, surface);
	if (graphic_ctx.device == nullptr) {
		// (Issue #32: an RTX 5080 whose driver refused the device Streamline asked for; the game runs without it.)
		if (FrameGen::Requested()) {
			EXIT("Could not create the Vulkan device with DLSS frame generation (NVIDIA Streamline)%s%s: start without "
			     "frame generation (launcher: Frame generation -> Off). KYTY_FRAMEGEN_VERBOSE=1 logs why the driver "
			     "refused it.%s\n",
			     frame_gen_problem.empty() ? "" : ": ", frame_gen_problem.c_str(), FrameGen::RefusedDeviceAdvice().c_str());
		}
		if (FrameGen::PreparadaSinLanzar()) { // (menu-22: el proximo arranque no la prepara)
			FrameGen::NotaDispositivoRechazado();
			EXIT("El driver no creo el dispositivo de Vulkan con DLSS frame generation preparada para el menu%s%s. Vuelve a "
			     "abrir el juego: arrancara sin prepararla (fg-en-vivo-dlssg-no.txt)\n",
			     frame_gen_problem.empty() ? "" : ": ", frame_gen_problem.c_str());
		}
		EXIT("Could not create device");
	}
	VULKAN_HPP_DEFAULT_DISPATCHER.init(graphic_ctx.device);
	AntiLag::OnDevice(graphic_ctx.device);
	Libs::Graphics::Xess::OnDevice(graphic_ctx.instance, graphic_ctx.physical_device, graphic_ctx.device); // (Traído de kytyps5: XeSS)
	FrameGen::BypassCommandHooks(graphic_ctx.device);
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	LocalVulkanRecording::Install();
#endif
	// Every pipeline bind is noted for a device loss's report (device-fault.h).
	if (checkpoints) DeviceFault::EnableCheckpoints(graphic_ctx.device, VULKAN_HPP_DEFAULT_DISPATCHER.vkGetDeviceProcAddr);
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	{
		auto bind = LocalVulkanRecording::DirectDispatch().vkCmdBindPipeline;
		DeviceFault::InstallBindHook(&bind);
		(void)LocalVulkanRecording::ReplaceBindPipeline(reinterpret_cast<void*>(bind));
	}
#else
	DeviceFault::InstallBindHook(&VULKAN_HPP_DEFAULT_DISPATCHER.vkCmdBindPipeline);
#endif
	graphic_ctx.queue_family = queue_family;
	graphic_ctx.device.getQueue(queue_family, 0, &graphic_ctx.queue);
	EXIT_IF(graphic_ctx.queue == nullptr);
	DeviceFault::NoteQueue(graphic_ctx.queue, "graphics");
	if (graphic_ctx.present_queue_created) {
		graphic_ctx.device.getQueue(queue_family, 1, &graphic_ctx.present_queue);
		LOGF("\tpresent queue: family %u index 1\n", queue_family);
	}
	if (graphic_ctx.readback_family != static_cast<uint32_t>(-1)) {
		graphic_ctx.device.getQueue(graphic_ctx.readback_family, 0, &graphic_ctx.readback_queue);
		EXIT_IF(graphic_ctx.readback_queue == nullptr);
		DeviceFault::NoteQueue(graphic_ctx.readback_queue, "readback");
	}
	if (graphic_ctx.fsr_compute_family != static_cast<uint32_t>(-1)) {
		graphic_ctx.device.getQueue(graphic_ctx.fsr_present_family, 2, &graphic_ctx.fsr_present_queue);
		graphic_ctx.device.getQueue(graphic_ctx.fsr_compute_family, 0, &graphic_ctx.fsr_compute_queue);
		graphic_ctx.device.getQueue(graphic_ctx.fsr_compute_family, 1, &graphic_ctx.fsr_acquire_queue);
		LOGF("\tFSR queues: present family %u index 2, compute and acquire family %u\n", graphic_ctx.fsr_present_family,
		     graphic_ctx.fsr_compute_family);
	}
	Libs::Graphics::FrameGen::OnDevice(graphic_ctx.instance, graphic_ctx.physical_device, graphic_ctx.device);
	Libs::Graphics::FrameGen::OnFsrQueues(graphic_ctx);

	if (!graphic_ctx.CreateAllocator()) {
		EXIT("Could not create Vulkan memory allocator");
	}

	render_context = std::make_unique<RenderContext>(graphic_ctx);
	LibKernel::Memory::InstallGpuResources(&render_context->GetGpuResources());
	presenter = std::make_unique<Presenter>(*this);
}

// Offline tools (xpr_replay_tests): the device CreateVulkan builds - same
// extensions, features and allocator - without a window, surface or swapchain.
bool CreateHeadlessGraphicContext(GraphicContext& graphic_ctx) {
	EXIT_IF(graphic_ctx.instance != nullptr || graphic_ctx.device != nullptr);
	static vk::detail::DynamicLoader loader;
	const auto get_instance_proc_addr =
	    loader.getProcAddress<PFN_vkGetInstanceProcAddr>("vkGetInstanceProcAddr");
	if (get_instance_proc_addr == nullptr) return false;
	VULKAN_HPP_DEFAULT_DISPATCHER.init(get_instance_proc_addr);
	VulkanCheckInstanceVersion();

	vk::ApplicationInfo app_info {};
	app_info.sType            = vk::StructureType::eApplicationInfo;
	app_info.pApplicationName = "Kyty offline";
	app_info.pEngineName      = "Kyty";
	app_info.apiVersion       = VULKAN_TARGET_API_VERSION; // NOLINT
	vk::InstanceCreateInfo inst_info {};
	inst_info.sType            = vk::StructureType::eInstanceCreateInfo;
	inst_info.pApplicationInfo = &app_info;
	if (vk::createInstance(&inst_info, nullptr, &graphic_ctx.instance) != vk::Result::eSuccess)
		return false;
	VULKAN_HPP_DEFAULT_DISPATCHER.init(graphic_ctx.instance);

	std::vector<const char*> device_extensions = {
	    VK_EXT_DEPTH_CLIP_CONTROL_EXTENSION_NAME, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME,
	    "VK_KHR_maintenance1"};
#if !defined(__APPLE__)
	device_extensions.push_back(VK_EXT_DEPTH_CLIP_ENABLE_EXTENSION_NAME);
	device_extensions.push_back(VK_EXT_COLOR_WRITE_ENABLE_EXTENSION_NAME);
#endif
	// The first device with the target API and a graphics+compute queue, preferring discrete (as the emulator's choice,
	// VulkanFindPhysicalDevice, KYTY_GPU too).
	const auto all = EnumerateVulkan<vk::PhysicalDevice>(
	    "vkEnumeratePhysicalDevices", [&](uint32_t* count, vk::PhysicalDevice* values) {
		    return graphic_ctx.instance.enumeratePhysicalDevices(count, values);
	    });
	const auto devices = GpusAsked(all, RequestedGpu(-1), false);
	uint32_t queue_family = static_cast<uint32_t>(-1);
	for (const bool discrete_only: {true, false}) {
		for (const auto& device: devices) {
			vk::PhysicalDeviceProperties properties {};
			device.getProperties(&properties);
			if (properties.apiVersion < VULKAN_TARGET_API_VERSION ||
			    (discrete_only && properties.deviceType != vk::PhysicalDeviceType::eDiscreteGpu))
				continue;
			const auto families = device.getQueueFamilyProperties();
			for (uint32_t i = 0; i < families.size(); ++i) {
				if ((families[i].queueFlags & vk::QueueFlagBits::eGraphics) &&
				    (families[i].queueFlags & vk::QueueFlagBits::eCompute)) {
					graphic_ctx.physical_device = device;
					queue_family                = i;
					break;
				}
			}
			if (graphic_ctx.physical_device) break;
		}
		if (graphic_ctx.physical_device) break;
	}
	if (!graphic_ctx.physical_device) return false;

	vk::PhysicalDevicePushDescriptorProperties push_descriptor_properties {};
	vk::PhysicalDeviceProperties2              physical_device_properties {};
	push_descriptor_properties.sType = vk::StructureType::ePhysicalDevicePushDescriptorProperties;
	physical_device_properties.sType = vk::StructureType::ePhysicalDeviceProperties2;
	physical_device_properties.pNext = &push_descriptor_properties;
	graphic_ctx.physical_device.getProperties2(&physical_device_properties);
	graphic_ctx.physical_device_properties = physical_device_properties.properties;
	// (With more than one GPU: the one compiled for.)
	if (all.size() > 1) std::printf("Vulkan GPU in use: %s\n", physical_device_properties.properties.deviceName.data());
	graphic_ctx.max_push_descriptors       = push_descriptor_properties.maxPushDescriptors;
	graphic_ctx.physical_device.getMemoryProperties(&graphic_ctx.physical_device_memory_properties);
	const vk::PhysicalDeviceImageFormatInfo2 block_texel_view_info {
	    .format = vk::Format::eBc1RgbaUnormBlock,
	    .type   = vk::ImageType::e2D,
	    .tiling = vk::ImageTiling::eOptimal,
	    .usage  = vk::ImageUsageFlagBits::eSampled,
	    .flags  = vk::ImageCreateFlagBits::eBlockTexelViewCompatible,
	};
	graphic_ctx.supports_block_texel_view =
	    graphic_ctx.physical_device.getImageFormatProperties2(block_texel_view_info).result ==
	    vk::Result::eSuccess;
	{
		auto available_extensions = EnumerateVulkan<vk::ExtensionProperties>(
		    "vkEnumerateDeviceExtensionProperties",
		    [&](uint32_t* count, vk::ExtensionProperties* values) {
			    return graphic_ctx.physical_device.enumerateDeviceExtensionProperties(nullptr, count,
			                                                                          values);
		    });
		if (HasExtension(available_extensions, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME)) {
			device_extensions.push_back(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
			graphic_ctx.memory_budget_ext_enabled = true;
		}
		// KYTY_SIMULATE_VRAM_MB: the start-up ballast keeps its video memory over the game's (priorities).
		if (const char* simulate = std::getenv("KYTY_SIMULATE_VRAM_MB");
		    simulate != nullptr && std::strtoull(simulate, nullptr, 10) > 0 &&
		    HasExtension(available_extensions, VK_EXT_MEMORY_PRIORITY_EXTENSION_NAME)) {
			device_extensions.push_back(VK_EXT_MEMORY_PRIORITY_EXTENSION_NAME);
			graphic_ctx.memory_priority_enabled = true;
		}
		for (const auto* extension: {VK_EXT_ROBUSTNESS_2_EXTENSION_NAME,
		                             VK_EXT_PROVOKING_VERTEX_EXTENSION_NAME,
		                             VK_EXT_MESH_SHADER_EXTENSION_NAME,
		                             VK_EXT_DEPTH_RANGE_UNRESTRICTED_EXTENSION_NAME,
		                             VK_EXT_DEVICE_FAULT_EXTENSION_NAME}) {
			if (HasExtension(available_extensions, extension)) device_extensions.push_back(extension);
		}
		// (RADV's PS epilogs: VulkanCreateDevice.)
		RadvEpilogCacheExtension(graphic_ctx.physical_device, available_extensions, device_extensions);
		if (HasExtension(available_extensions, VK_EXT_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_EXTENSION_NAME) &&
		    HasExtension(available_extensions,
		                 VK_EXT_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_EXTENSION_NAME)) {
			device_extensions.push_back(VK_EXT_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_EXTENSION_NAME);
			device_extensions.push_back(VK_EXT_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_EXTENSION_NAME);
		}
		AddPipelineBinaryExtensions(available_extensions, device_extensions);
		AddSecondaryExtensions(available_extensions, device_extensions);
		AddCopyMemoryIndirectExtension(available_extensions, device_extensions);
		if (HasExtension(available_extensions, VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME)) {
			device_extensions.push_back(VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME);
		}
		(void)AmdExplicitVertexBarycentrics(graphic_ctx.physical_device, available_extensions, device_extensions, graphic_ctx);
		(void)PixelInterlockExtension(graphic_ctx.physical_device, available_extensions, device_extensions, graphic_ctx, false);
	}
	VulkanInitSubgroupSizeControl(graphic_ctx.physical_device, graphic_ctx);
	const VulkanExtensions no_layers {};
	graphic_ctx.device = VulkanCreateDevice(graphic_ctx.physical_device, no_layers, queue_family,
	                                        device_extensions, graphic_ctx);
	if (graphic_ctx.device == nullptr) return false;
	VULKAN_HPP_DEFAULT_DISPATCHER.init(graphic_ctx.device);
	FrameGen::BypassCommandHooks(graphic_ctx.device);
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	LocalVulkanRecording::Install();
#endif
	graphic_ctx.queue_family = queue_family;
	graphic_ctx.device.getQueue(queue_family, 0, &graphic_ctx.queue);
	if (graphic_ctx.readback_family != static_cast<uint32_t>(-1))
		graphic_ctx.device.getQueue(graphic_ctx.readback_family, 0, &graphic_ctx.readback_queue);
	return graphic_ctx.queue != nullptr && graphic_ctx.CreateAllocator();
}

void WindowContext::RefreshSurfaceCapabilities() {
	EXIT_IF(graphic_ctx.physical_device == nullptr || surface == nullptr);
	GetSurfaceCapabilities(graphic_ctx.physical_device, surface, surface_capabilities);
}

void WindowContext::RecreateSurface() {
	EXIT_IF(window == nullptr || graphic_ctx.instance == nullptr);
	if (surface != nullptr) {
		graphic_ctx.instance.destroySurfaceKHR(surface, nullptr);
		surface = nullptr;
	}
	vk::SurfaceKHR::CType native_surface = VK_NULL_HANDLE;
	if (SDL_Vulkan_CreateSurface(window, static_cast<vk::Instance::CType>(graphic_ctx.instance),
	                             &native_surface) == SDL_FALSE) {
		EXIT("Could not recreate the Vulkan surface: %s\n", SDL_GetError());
	}
	surface = native_surface;
}

WindowContext::~WindowContext() {
	ShutdownSystemOverlayInput();
	presenter.reset();
	LibKernel::Memory::InstallGpuResources(nullptr);
	render_context.reset();

	if (graphic_ctx.device != nullptr) {
		RequireVulkanSuccess(graphic_ctx.device.waitIdle(), "wait for Vulkan device shutdown");
		graphic_ctx.DestroyAllocator();
		graphic_ctx.device.destroy(nullptr);
		graphic_ctx.device         = nullptr;
		graphic_ctx.queue          = nullptr;
		graphic_ctx.readback_queue = nullptr;
	}
	if (surface != nullptr) {
		graphic_ctx.instance.destroySurfaceKHR(surface, nullptr);
		surface = nullptr;
	}
	if (graphic_ctx.debug_messenger != nullptr) {
		graphic_ctx.instance.destroyDebugUtilsMessengerEXT(graphic_ctx.debug_messenger, nullptr);
		graphic_ctx.debug_messenger = nullptr;
	}
	if (graphic_ctx.binding_messenger != nullptr) {
		graphic_ctx.instance.destroyDebugUtilsMessengerEXT(graphic_ctx.binding_messenger, nullptr);
		graphic_ctx.binding_messenger = nullptr;
	}
	if (graphic_ctx.instance != nullptr) {
		graphic_ctx.instance.destroy(nullptr);
		graphic_ctx.instance        = nullptr;
		graphic_ctx.physical_device = nullptr;
	}
	if (window != nullptr) {
		SDL_DestroyWindow(window);
		window = nullptr;
	}
	SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
}

} // namespace Libs::Graphics
