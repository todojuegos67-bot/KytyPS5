#include "local/niebla2.h"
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
#include "ram-native-tex.h" // (ram1b: KYTY_RAM_NATIVE_TEX)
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
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h" // (up1118: StaticStoreFeatures)
#include "graphics/shader/recompiler/ir/passes/ShaderInfoCollection.h" // (pascal-compat)
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/vulkanCommon.h"
#include "graphics/presentation/presenter.h"
#include "graphics/presentation/systemOverlay.h"
#include "graphics/presentation/videoOut.h"
#include "graphics/presentation/window.h"
#include "graphics/presentation/window/windowInternal.h"
#if defined(_WIN32)
#include "local/monton-censo-vk.h" // (monton-censo: KYTY_MONTON_CENSO=1, the driver's host memory by scope)
#else
namespace MontonCenso {
inline const VkAllocationCallbacks* VkCallbacks() { return nullptr; }
} // namespace MontonCenso
#endif
#include "graphics/shader/recompiler/ShaderRecompiler.h"
#include "graphics/shader/recompiler/frontend/translate/Translate.h"
#include "kernel/memory.h"
#include "libs/controller.h"
#include "loader/systemContent.h"
#include "local-platform.h"
#include "frame-gen.h"
#include "local/xess-sr.h"
#include "local/fsr4-sr.h"
#include "local/dlss-nr.h"
#include "local/fsr3-fg.h"
#include "local/anti-lag.h"
#include "local/serie1.h" // (serie1: KYTY_SERIE1)
#include "local/p7-compat.h" // (p7, KYTY_P7)
#include "local/amd-negro.h"
#include "local/hwrt-scene.h"
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-recording.h"
#endif
#include "device-fault.h"

#include <algorithm>
#include <array>
#include <atomic>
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
#include "local/tiron7.h" // (tiron7)
#include "local/gpu-pm4.h" // (gpu-pm4)
#include "local/medir-cull.h" // (medir-cull, KYTY_MEDIR_CULL=1: VK_KHR/EXT_calibrated_timestamps)
#include "local/tej-coser-sonda.h" // (tej-coser: maintenance7 con KYTY_TEJ=3)
#include "local/frame-nativo2.h" // (FRAME-NATIVO2: its imports need VK_EXT_external_memory_host)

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

// VK_NV_copy_memory_indirect for the upload prologues' copies (one command for a submission's, by device address).
// KYTY_COPY_INDIRECT=0: a copy command per buffer.
static void AddCopyMemoryIndirectExtension(const std::vector<vk::ExtensionProperties>& available,
                                           std::vector<const char*>&                   extensions) {
	const char* setting = std::getenv("KYTY_COPY_INDIRECT");
	if ((setting == nullptr || std::string_view(setting) != "0") &&
	    HasExtension(available, VK_NV_COPY_MEMORY_INDIRECT_EXTENSION_NAME))
		extensions.push_back(VK_NV_COPY_MEMORY_INDIRECT_EXTENSION_NAME);
}

// (tiron7, KYTY_TIRON7=1) VK_EXT_external_memory_host: large texture uploads read guest memory on the GPU (local/tiron7.h).
static void AddTiron7Extension(const std::vector<vk::ExtensionProperties>& available, std::vector<const char*>& extensions) {
	const char* unified = std::getenv("KYTY_UNIFICADA"); // (unificada: its start-up import probe, BufferCache)
	// (FRAME-NATIVO2 v3) Its arena imports need the extension too: without it every try stopped silently
	// (log 20261124-100322-504: 92 tries, 0 fails, 0 imports).
	if (!Tiron7::ImportOn() && !(unified != nullptr && unified[0] == '1') && !FrameNativo2::Wanted()) return;
	const bool has = HasExtension(available, VK_EXT_EXTERNAL_MEMORY_HOST_EXTENSION_NAME);
	if (has && !HasExtension(extensions, VK_EXT_EXTERNAL_MEMORY_HOST_EXTENSION_NAME))
		extensions.push_back(VK_EXT_EXTERNAL_MEMORY_HOST_EXTENSION_NAME);
	Tiron7::g_extension.store(has, std::memory_order_relaxed);
	std::printf("[tiron7] KYTY_TIRON7=1: VK_EXT_external_memory_host %s (texturas grandes leidas por la GPU desde la memoria del "
	            "juego, sin copia ni espera en el hilo de render)\n", has ? "activada" : "NO disponible: como antes");
	std::fflush(stdout);
}

// (gpu-pm4, KYTY_GPU_PM4=1) Etiquetas escritas por la GPU: VK_EXT_external_memory_host, solo NVIDIA y AMD. Si falta, el
// camino de la CPU de siempre (local/gpu-pm4.h).
static void AddGpuPm4Extension(vk::PhysicalDevice physical_device, const std::vector<vk::ExtensionProperties>& available,
                               std::vector<const char*>& extensions) {
	if (!GpuPm4::Wanted()) return;
	const uint32_t vendor = physical_device.getProperties().vendorID;
	const bool     vendor_ok = vendor == 0x10deu || vendor == 0x1002u;
	const bool     has       = HasExtension(available, VK_EXT_EXTERNAL_MEMORY_HOST_EXTENSION_NAME);
	if (vendor_ok && has && !HasExtension(extensions, VK_EXT_EXTERNAL_MEMORY_HOST_EXTENSION_NAME))
		extensions.push_back(VK_EXT_EXTERNAL_MEMORY_HOST_EXTENSION_NAME);
	GpuPm4::g_ready.store(vendor_ok && has, std::memory_order_relaxed);
	std::printf("[gpu-pm4] KYTY_GPU_PM4=1: fabricante 0x%04x %s, VK_EXT_external_memory_host %s -> %s\n", vendor,
	            vendor_ok ? "(NVIDIA/AMD)" : "(no soportado)", has ? "si" : "no",
	            vendor_ok && has ? "etiquetas de fin de GPU escritas por la GPU" : "camino de la CPU, como antes");
	std::fflush(stdout);
}

// (medir-cull) SOLO con KYTY_MEDIR_CULL=1: VK_KHR_calibrated_timestamps (o la EXT) si el dispositivo da el dominio DEVICE, para
// pasar las marcas de tiempo de la GPU al reloj de la CPU (local/medir-cull.h). Sin la variable no se pide nada.
static void AddMedirCullExtension(vk::PhysicalDevice physical_device, const std::vector<vk::ExtensionProperties>& available,
                                  std::vector<const char*>& extensions) {
	if (!MedirCull::On()) return;
	const bool khr = HasExtension(available, VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME);
	const bool ext = !khr && HasExtension(available, VK_EXT_CALIBRATED_TIMESTAMPS_EXTENSION_NAME);
	bool       device_domain = false;
	if (khr || ext) {
		const auto& d     = VULKAN_HPP_DEFAULT_DISPATCHER;
		const auto  query = d.vkGetPhysicalDeviceCalibrateableTimeDomainsKHR != nullptr
		                        ? d.vkGetPhysicalDeviceCalibrateableTimeDomainsKHR
		                        : reinterpret_cast<PFN_vkGetPhysicalDeviceCalibrateableTimeDomainsKHR>(
		                              d.vkGetPhysicalDeviceCalibrateableTimeDomainsEXT);
		uint32_t n = 0;
		if (query != nullptr && query(static_cast<VkPhysicalDevice>(physical_device), &n, nullptr) == VK_SUCCESS && n != 0) {
			std::vector<VkTimeDomainKHR> domains(n);
			if (query(static_cast<VkPhysicalDevice>(physical_device), &n, domains.data()) == VK_SUCCESS)
				for (uint32_t i = 0; i < n; ++i) device_domain |= domains[i] == VK_TIME_DOMAIN_DEVICE_KHR;
		}
	}
	const char* name = khr ? VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME : VK_EXT_CALIBRATED_TIMESTAMPS_EXTENSION_NAME;
	if (device_domain && !HasExtension(extensions, name)) extensions.push_back(name);
	MedirCull::g_ext_cal.store(device_domain ? (khr ? 1 : 2) : 0, std::memory_order_relaxed);
	std::printf("[medir-cull] %s\n", device_domain ? (khr ? "VK_KHR_calibrated_timestamps activada (dominio DEVICE)"
	                                                       : "VK_EXT_calibrated_timestamps activada (dominio DEVICE)")
	                                               : "sin calibrated_timestamps con dominio DEVICE: calibracion por consulta");
	std::fflush(stdout);
}

extern "C" volatile std::atomic<uint32_t> kyty_local_draw_read_after_write; // (velas-amd, image.cpp)

// (up1118, upstream 8fd86d4) VK_EXT_fragment_shader_interlock where the GPU has its pixel-ordered interlock and reads
// storage images without a format (both enabled by VulkanCreateDevice): the deferred decals' read and write of the
// G-buffer ordered per pixel (TranslatorFeaturePixelInterlock, upstream issues #315 and #341). Not AMD's Windows driver,
// which has no interlock. The emulator (`emulator`) only where its static pipeline store's translation may use it: none,
// or one a precompile made with it; a store made before keeps the old translation. KYTY_PIXEL_INTERLOCK=1 enables it
// whatever the store; =0 neither the extension nor the translation. Returns whether.
static bool PixelInterlockChoice(vk::PhysicalDevice physical_device, const std::vector<vk::ExtensionProperties>& available,
                                 std::vector<const char*>& extensions, GraphicContext& graphics, bool emulator) {
	graphics.fragment_shader_pixel_interlock = false;
	const char* value  = std::getenv("KYTY_PIXEL_INTERLOCK");
	const bool  forced = value != nullptr && std::string_view(value) == "1";
	const auto  off    = [](const char* why) {
		std::printf("Vulkan pixel interlock: off (%s)\n", why);
		return false;
	};
	if (value != nullptr && std::string_view(value) == "0") return off("KYTY_PIXEL_INTERLOCK=0");
	if (!HasExtension(available, VK_EXT_FRAGMENT_SHADER_INTERLOCK_EXTENSION_NAME))
		return off("the driver has no VK_EXT_fragment_shader_interlock");
	vk::PhysicalDeviceFragmentShaderInterlockFeaturesEXT interlock {};
	vk::PhysicalDeviceFeatures2                          features {};
	features.pNext = &interlock;
	physical_device.getFeatures2(&features);
	if (interlock.fragmentShaderPixelInterlock != VK_TRUE || features.features.shaderStorageImageReadWithoutFormat != VK_TRUE)
		return off("the GPU lacks the pixel interlock or storage image reads without a format");
	// (up1120, upstream c9beef1, issue #355) Not on AMD's Windows driver unless KYTY_PIXEL_INTERLOCK=1 (characters' faces
	// as the missing-texture checker on an RX 9070). NVIDIA, Intel and RADV unchanged.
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

// (velas-amd) PixelInterlockChoice, then the deferred decals' order without the interlock: KYTY_DRAW_READ_AFTER_WRITE
// (image.cpp) where it is off on AMD's Windows driver (issue #355: the interlock breaks the faces there; without it the
// decals flicker: the candles' wax, blood, dirt). A barrier between the draws that read the image they write: the order
// the interlock gave, by the spec, on any driver. =1 on any GPU without the interlock, =0 never (as before).
static bool PixelInterlockExtension(vk::PhysicalDevice physical_device, const std::vector<vk::ExtensionProperties>& available,
                                    std::vector<const char*>& extensions, GraphicContext& graphics, bool emulator) {
	const bool  on    = PixelInterlockChoice(physical_device, available, extensions, graphics, emulator);
	const char* value = std::getenv("KYTY_DRAW_READ_AFTER_WRITE");
	bool        amd   = false;
	{
		vk::PhysicalDeviceDriverProperties driver {};
		vk::PhysicalDeviceProperties2      properties {};
		properties.pNext = &driver;
		physical_device.getProperties2(&properties);
		amd = driver.driverID == vk::DriverId::eAmdProprietary;
	}
	const bool set   = value != nullptr && value[0] != '\0';
	const bool wants = set ? value[0] == '1' : amd;
	const bool raw   = !on && wants;
	kyty_local_draw_read_after_write.store(raw ? 1u : 0u, std::memory_order_relaxed);
	std::printf("[velas-amd] decal order without the pixel interlock (KYTY_DRAW_READ_AFTER_WRITE): %s\n",
	            raw   ? (set ? "on (KYTY_DRAW_READ_AFTER_WRITE=1)" : "on (AMD's Windows driver: a barrier between decals)")
	            : on  ? "off (the pixel interlock orders them)"
	            : set ? "off (KYTY_DRAW_READ_AFTER_WRITE=0)"
	                  : "off (not AMD's Windows driver: KYTY_DRAW_READ_AFTER_WRITE=1 enables it)");
	std::fflush(stdout);
	return on;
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

// (tej-coser, KYTY_TEJ=3 etapa 1) VK_KHR_maintenance7 (renderingContentsInline: draws propios del render y comandos
// secundarios en la misma instancia de rendering) SOLO con KYTY_TEJ=3 y si el driver lo anuncia; sin el, KYTY_TEJ=3
// se degrada a 2 (Tej::Mode). Etapa 1: se activa la extension y su caracteristica, nada la usa todavia (sin cambio de imagen).
static void AddTejCoserExtension(vk::PhysicalDevice physical_device, const std::vector<vk::ExtensionProperties>& available,
                                 std::vector<const char*>& extensions) {
	if (!TejCoser::Wanted()) return;
	bool        ok  = false;
	const char* why = "el driver no anuncia VK_KHR_maintenance7";
#ifdef VK_KHR_maintenance7
	if (HasExtension(available, VK_KHR_MAINTENANCE_7_EXTENSION_NAME)) {
		VkPhysicalDeviceMaintenance7FeaturesKHR m7 {};
		m7.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_7_FEATURES_KHR;
		vk::PhysicalDeviceFeatures2 features {};
		features.pNext = &m7;
		physical_device.getFeatures2(&features);
		if (m7.maintenance7 == VK_TRUE) {
			if (!HasExtension(extensions, VK_KHR_MAINTENANCE_7_EXTENSION_NAME)) extensions.push_back(VK_KHR_MAINTENANCE_7_EXTENSION_NAME);
			ok = true;
		} else {
			why = "VK_KHR_maintenance7 anunciada pero maintenance7 = 0";
		}
	}
#else
	why = "cabeceras Vulkan sin VK_KHR_maintenance7 (compilacion)";
#endif
	TejCoser::g_m7.store(ok, std::memory_order_relaxed);
	std::printf("[tej] F2 coser: VK_KHR_maintenance7 %s%s%s\n", ok ? "ACTIVADA (renderingContentsInline)" : "NO (",
	            ok ? "" : why, ok ? "" : "): KYTY_TEJ=3 queda como 2");
	std::fflush(stdout);
}
#ifdef VK_KHR_maintenance7
static void ChainTejCoser(vk::DeviceCreateInfo& create_info, VkPhysicalDeviceMaintenance7FeaturesKHR& m7) {
	if (!TejCoser::g_m7.load(std::memory_order_relaxed)) return;
	m7.sType          = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_7_FEATURES_KHR;
	m7.maintenance7   = VK_TRUE;
	m7.pNext          = const_cast<void*>(create_info.pNext);
	create_info.pNext = &m7;
}
#endif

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

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
static void VulkanFindPhysicalDevice(vk::Instance instance, vk::SurfaceKHR surface,
                                     const std::vector<const char*>& device_extensions,
                                     SurfaceCapabilities&            out_capabilities,
                                     vk::PhysicalDevice& out_device, uint32_t& out_queue_family) {
	EXIT_IF(instance == nullptr);
	EXIT_IF(surface == nullptr);

	auto devices = EnumerateVulkan<vk::PhysicalDevice>(
	    "vkEnumeratePhysicalDevices", [&](uint32_t* count, vk::PhysicalDevice* values) {
		    return instance.enumeratePhysicalDevices(count, values);
	    });
	EXIT_NOT_IMPLEMENTED(devices.empty());

	if (Config::GetGpuIndex() >= 0) {
		if (static_cast<size_t>(Config::GetGpuIndex()) < devices.size()) {
			devices = {devices[Config::GetGpuIndex()]};
		} else {
			LOGF("Vulkan GPU index %d is unavailable; selecting automatically\n",
			     Config::GetGpuIndex());
		}
	}

	vk::PhysicalDevice  best_device       = nullptr;
	uint32_t            best_queue_family = static_cast<uint32_t>(-1);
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
#if defined(__APPLE__)
		features12.pNext = &depth_clip_control;
#else
		vk::PhysicalDeviceFragmentShaderBarycentricFeaturesKHR fragment_barycentric {};
		fragment_barycentric.sType =
		    vk::StructureType::ePhysicalDeviceFragmentShaderBarycentricFeaturesKHR;
		fragment_barycentric.pNext = &depth_clip_control;
		features12.pNext           = &fragment_barycentric;
#endif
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
#if !defined(__APPLE__)
		if (fragment_barycentric.fragmentShaderBarycentric != VK_TRUE) {
			// (Pascal - GTX 10xx -, RDNA 1 and older drivers: started without it, as KytyPS5 890393fb; only pixel
			// shaders with per-vertex inputs need it, and they fail alone.)
			LOGF("fragmentShaderBarycentric is not supported (continuing without it)\n");
		}
#endif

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

		if (best_device == nullptr ||
		    device_properties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu) {
			best_device       = device;
			best_queue_family = queue_family;
			best_capabilities = std::move(candidate_capabilities);
		}
	}

	out_device       = best_device;
	out_queue_family = best_queue_family;
	if (best_device != nullptr) {
		out_capabilities = std::move(best_capabilities);
	}
}

static void VulkanInitSubgroupSizeControl(vk::PhysicalDevice physical_device,
                                          GraphicContext&    graphics) {
	EXIT_IF(physical_device == nullptr);

	// (p7: the driver's name and version for the "[p7] GPU" line.)
	vk::PhysicalDeviceVulkan12Properties properties12 {};
	properties12.sType = vk::StructureType::ePhysicalDeviceVulkan12Properties;
	properties12.pNext = nullptr;

	vk::PhysicalDeviceSubgroupSizeControlProperties subgroup_size_control {};
	subgroup_size_control.sType = vk::StructureType::ePhysicalDeviceSubgroupSizeControlProperties;
	subgroup_size_control.pNext = &properties12;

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
	const char* setting = std::getenv("KYTY_COMPUTE_WAVE64");
	const bool  wanted  = setting != nullptr && *setting != '\0' ? std::string_view(setting) != "0" : amd_rdna3_or_later;
	graphics.compute_wave64_native = graphics.compute_subgroup_size_control_enabled && wanted;
	std::printf("Vulkan compute wave64: %s (%s, device 0x%04x:0x%04x)\n",
	            graphics.SupportsComputeWave64() ? "native" : "emulated on 32-lane subgroups",
	            setting != nullptr && *setting != '\0' ? "KYTY_COMPUTE_WAVE64"
	            : amd_rdna3_or_later                    ? "AMD RDNA3 or later"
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
	const bool     amd      = device_properties.vendorID == 0x1002u;
	// (up1118) The pixel interlock only where its extension is enabled (PixelInterlockExtension).
	const uint32_t features = (amd ? Translate::TranslatorFeatures
	                               : Translate::TranslatorFeatures & ~Translate::TranslatorFeatureNativeFloatMinMax) &
	                          PixelInterlockFeatureMask(graphics);
	if (device_properties.vendorID != 0x10deu) {
		// (amd-piel, 29/11) saturate / clamp modifier as NClamp (NaN -> 0, GCN's DX10 clamp, exact for the guest; same
		// result as FClamp for every non-NaN value) ON by default on AMD (cara negra en RX 9060 XT: FClamp(NaN) is
		// undefined in SPIR-V and AMD's driver propagates it). Required there, so a store made without it recompiles
		// those pipelines at first use. Intel stays as before; NVIDIA path below unchanged. KYTY_SATURATE_NAN0=0 turns it off.
		const uint32_t sat = amd ? Translate::TranslatorFeatureSaturateNanZero : 0u;
		Translate::SetTranslatorDeviceFeatures(
		    (features & ~Translate::TranslatorFeatureCooperativeHalves & ~Translate::TranslatorFeatureSaturateNanZero) | sat,
		    (amd ? Translate::TranslatorFeatureTableSlotsAtUse : 0u) | sat);
		std::printf("Cooperative halves: off on this GPU (tested on NVIDIA GPUs; KYTY_LANE_LOCAL_COOP=1 forces them)%s\n",
		            amd ? "; table mode slots loaded at use, float min/max native" : "");
	} else {
		// (amd-negro) NVIDIA: saturate as before (FClamp, whose NaN already gives 0 there); KYTY_SATURATE_NAN0=1 forces it.
		Translate::SetTranslatorDeviceFeatures(features & ~Translate::TranslatorFeatureSaturateNanZero);
	}
	AmdNegroStartLog(device_properties.vendorID, device_properties.deviceID, device_properties.driverVersion,
	                 device_properties.deviceName.data(), properties12.driverName.data(), properties12.driverInfo.data(),
	                 (Translate::TranslatorFeatureSet() & Translate::TranslatorFeatureSaturateNanZero) != 0);
	std::fflush(stdout);

	// (p7, local/p7-compat.h) The vendor, driver and subgroup properties in the log, and the decision per cause (C3/C4:
	// the subgroup sizes pipelines require; the device enables subgroupSizeControl / computeFullSubgroups for them).
	{
		P7::SubgroupCaps caps;
		caps.vendor_id            = device_properties.vendorID;
		caps.device_id            = device_properties.deviceID;
		caps.api_version          = device_properties.apiVersion;
		caps.driver_version       = device_properties.driverVersion;
		caps.default_size         = properties11.subgroupSize;
		caps.size_low             = subgroup_size_control.minSubgroupSize;
		caps.size_high            = subgroup_size_control.maxSubgroupSize;
		caps.supported_stages     = static_cast<uint32_t>(static_cast<vk::ShaderStageFlags::MaskType>(properties11.subgroupSupportedStages));
		caps.supported_operations = static_cast<uint32_t>(static_cast<vk::SubgroupFeatureFlags::MaskType>(properties11.subgroupSupportedOperations));
		caps.required_stages      = static_cast<uint32_t>(static_cast<vk::ShaderStageFlags::MaskType>(subgroup_size_control.requiredSubgroupSizeStages));
		caps.size_control         = features13.subgroupSizeControl == VK_TRUE;
		caps.full_subgroups       = features13.computeFullSubgroups == VK_TRUE;
		caps.quad_all_stages      = properties11.subgroupQuadOperationsInAllStages == VK_TRUE;
		std::snprintf(caps.name, sizeof(caps.name), "%s", device_properties.deviceName.data());
		std::snprintf(caps.driver_name, sizeof(caps.driver_name), "%s", properties12.driverName.data());
		std::snprintf(caps.driver_info, sizeof(caps.driver_info), "%s", properties12.driverInfo.data());
		P7::Decide(caps);
	}

	graphics.fragment_wave64_requirable =
	    features13.subgroupSizeControl == VK_TRUE &&
	    (graphics.required_subgroup_size_stages & vk::ShaderStageFlagBits::eFragment) &&
	    subgroup_size_control.minSubgroupSize <= 64 && subgroup_size_control.maxSubgroupSize >= 64;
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

// KYTY_FSR3_FG: the frame generation swapchain's queues (src/local/fsr3-fg.h), fetched after the device.
static Libs::Graphics::Fsr3::QueuePlan g_fsr3_plan;

static vk::Device VulkanCreateDevice(vk::PhysicalDevice physical_device, const VulkanExtensions& r,
                                     uint32_t                        queue_family,
                                     const std::vector<const char*>& device_extensions,
                                     GraphicContext&                 graphics) {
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
	graphics.readback_free_created                              = false;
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
		// KYTY_ASYNC_COMPUTE: a third graphics-family queue for the game's compute queues (lane-sync.h).
		// (serie1) KYTY_SERIE1=1: the same queue, for the XPR culling's command buffer (local/serie1.h).
		const char* async      = std::getenv("KYTY_ASYNC_COMPUTE");
		const bool  wants_lane = (async != nullptr && (*async == '1' || *async == '2')) || Serie1::WantsLanes();
		if (wants_lane && graphics.present_queue_created && families[queue_family].queueCount >= 3) {
			queue_create_infos[0].queueCount = 3;
			graphics.compute_queue_created   = true;
		} else if (wants_lane) {
			std::printf("Async compute: the graphics queue family has fewer than 3 queues: off%s\n",
			            Serie1::WantsLanes() ? " ([serie1] KYTY_SERIE1=1 solo mide: no hay segunda cola)" : "");
		}
	}
#endif
	if (const char* readback = std::getenv("KYTY_READBACK_QUEUE");
	    readback != nullptr && readback[0] != '\0' && std::strcmp(readback, "0") != 0) {
		uint32_t family_count = 0;
		physical_device.getQueueFamilyProperties(&family_count, nullptr);
		std::vector<vk::QueueFamilyProperties> families(family_count);
		physical_device.getQueueFamilyProperties(&family_count, families.data());
		const vk::QueueFlags transfer_only = vk::QueueFlagBits::eTransfer | vk::QueueFlagBits::eSparseBinding;
		for (uint32_t family = 0; family < family_count; ++family) {
			const auto flags = families[family].queueFlags;
			if (family != queue_family && families[family].queueCount != 0 &&
			    (flags & vk::QueueFlagBits::eTransfer) && (flags & ~transfer_only) == vk::QueueFlags {}) {
				graphics.readback_family                         = family;
				queue_create_infos[1].queueFamilyIndex           = family;
				queue_create_count                               = 2;
				LOGF("\treadback queue family %u\n", family);
				const char* libre = std::getenv("KYTY_RB_LIBRE");
				graphics.readback_free_created = families[family].queueCount >= 2 && !(libre != nullptr && std::strcmp(libre, "0") == 0);
				if (graphics.readback_free_created) queue_create_infos[1].queueCount = 2;
				std::printf("[rb-libre] %s (KYTY_RB_LIBRE=0 lo apaga): segunda cola de transferencia, familia %u (%u colas)\n",
				            graphics.readback_free_created ? "ENCENDIDO" : "apagado", family, families[family].queueCount);
				break;
			}
		}
	}

#if defined(_WIN32)
	g_fsr3_plan = {};
	if (Libs::Graphics::Fsr3::Requested() &&
	    Libs::Graphics::Fsr3::PlanQueues(physical_device, queue_family, queue_create_infos[0].queueCount, g_fsr3_plan)) {
		queue_create_infos[0].queueCount                   = g_fsr3_plan.graphics_index + 1;
		queue_create_infos[queue_create_count].queueFamilyIndex = g_fsr3_plan.compute_family;
		queue_create_infos[queue_create_count].queueCount       = g_fsr3_plan.compute_count;
		++queue_create_count;
	}
#endif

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

#if !defined(__APPLE__)
	vk::PhysicalDeviceFragmentShaderBarycentricFeaturesKHR supported_fragment_barycentric {};
	supported_fragment_barycentric.sType =
	    vk::StructureType::ePhysicalDeviceFragmentShaderBarycentricFeaturesKHR;
	supported_fragment_barycentric.pNext = nullptr;
	supported_features12.pNext           = &supported_fragment_barycentric;
#endif

	const auto robustness2_ext_enabled =
	    HasExtension(device_extensions, VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);

	vk::PhysicalDeviceRobustness2FeaturesEXT supported_robustness2 {};
	supported_robustness2.sType = vk::StructureType::ePhysicalDeviceRobustness2FeaturesEXT;
	supported_robustness2.pNext = nullptr;
	if (robustness2_ext_enabled) {
#if defined(__APPLE__)
		supported_features12.pNext = &supported_robustness2;
#else
		supported_fragment_barycentric.pNext = &supported_robustness2;
#endif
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
	physical_device.getFeatures2(&supported_features2);
	graphics.copy_memory_indirect_enabled = copy_indirect_extension && supported_copy_indirect.indirectCopy;
	LOGF("Vulkan indirect memory copies: %s\n", graphics.copy_memory_indirect_enabled ? "true" : "false");
	graphics.maintenance5_enabled      = maintenance5_extension && supported_maintenance5.maintenance5;
	graphics.pipeline_binaries_enabled = binary_extensions && supported_binaries.pipelineBinaries && graphics.maintenance5_enabled;
	// (With maintenance5, with or without the binaries, pipelines take SPIR-V inline.)
	ModuleStore::Enable(graphics.maintenance5_enabled);
	graphics.provoking_vertex_last_enabled = provoking_extension && provoking_vertex.provokingVertexLast;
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
#if !defined(__APPLE__)
	const bool barycentric_supported =
	    HasExtension(device_extensions, VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME) &&
	    supported_fragment_barycentric.fragmentShaderBarycentric == VK_TRUE;
	if (!barycentric_supported) {
		LOGF("WARNING: this GPU has no fragmentShaderBarycentric (GTX 10xx, RDNA 1): a few effects may be missing or "
		     "wrong.\n");
		std::printf("WARNING: this GPU has no fragmentShaderBarycentric (GTX 10xx, RDNA 1): a few effects may be "
		            "missing or wrong.\n");
	}
	// (pascal-compat) Pixel shaders without per-vertex inputs or gl_BaryCoord when the device lacks them (no
	// SPV_KHR_fragment_shader_barycentric in a module the device cannot run); with the feature nothing changes.
	ShaderRecompiler::IR::SetDeviceFragmentBarycentric(barycentric_supported);
#else
	[[maybe_unused]] const bool barycentric_supported = true;
#endif
	{
		// (pascal-compat) One line: the optional features this GPU lacks and what the emulator does instead.
		const auto available = EnumerateVulkan<vk::ExtensionProperties>(
		    "vkEnumerateDeviceExtensionProperties", [&](uint32_t* count, vk::ExtensionProperties* values) {
			    return physical_device.enumerateDeviceExtensionProperties(nullptr, count, values);
		    });
		vk::PhysicalDeviceProperties  props {};
		physical_device.getProperties(&props);
		vk::PhysicalDeviceMemoryProperties memory {};
		physical_device.getMemoryProperties(&memory);
		uint64_t local_heap = 0;
		for (uint32_t i = 0; i < memory.memoryHeapCount; i++)
			if (memory.memoryHeaps[i].flags & vk::MemoryHeapFlagBits::eDeviceLocal)
				local_heap = std::max<uint64_t>(local_heap, memory.memoryHeaps[i].size);
		std::string missing;
		std::string fallback;
		const auto  add = [&](bool lacks, const char* what, const char* instead) {
			if (!lacks) return;
			missing += missing.empty() ? what : std::string(", ") + what;
			fallback += fallback.empty() ? instead : std::string("; ") + instead;
		};
		add(!barycentric_supported, "fragmentShaderBarycentric", "interpolacion normal (P10/P20 = 0)");
		add(!HasExtension(available, VK_EXT_MESH_SHADER_EXTENSION_NAME), "VK_EXT_mesh_shader", "vertex shaders");
		add(!HasExtension(available, VK_NV_COPY_MEMORY_INDIRECT_EXTENSION_NAME), "VK_NV_copy_memory_indirect", "copias normales");
		add(!HasExtension(available, VK_KHR_PIPELINE_BINARY_EXTENSION_NAME), "VK_KHR_pipeline_binary", "cache de pipelines del driver");
		add(!HasExtension(available, VK_EXT_MEMORY_PRIORITY_EXTENSION_NAME), "VK_EXT_memory_priority", "sin prioridades de VRAM");
		add(!HasExtension(available, VK_NV_LOW_LATENCY_2_EXTENSION_NAME), "VK_NV_low_latency2", "sin Reflex (limitador propio)");
		add(!HasExtension(available, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME), "VK_EXT_memory_budget", "VRAM estimada por el heap");
		const bool small_heap = local_heap != 0 && local_heap <= (85ull << 30) / 10;
		if (small_heap) {
			missing += missing.empty() ? "VRAM <= 8,5 GB" : ", VRAM <= 8,5 GB";
			fallback += fallback.empty() ? "modo VRAM 8 GB" : "; modo VRAM 8 GB";
		}
		if (missing.empty()) {
			LOGF("[compat] GPU %s: completa (nada que suplir)\n", props.deviceName.data());
			std::printf("[compat] GPU %s: completa (nada que suplir)\n", props.deviceName.data());
		} else {
			LOGF("[compat] GPU %s (%llu MiB): faltan %s -> respaldo %s\n", props.deviceName.data(),
			     static_cast<unsigned long long>(local_heap >> 20), missing.c_str(), fallback.c_str());
			std::printf("[compat] GPU %s (%llu MiB): faltan %s -> respaldo %s\n", props.deviceName.data(),
			            static_cast<unsigned long long>(local_heap >> 20), missing.c_str(), fallback.c_str());
		}
	}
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
	// Sparse residency buffers whose pages without memory read zero, bound on the graphics queue (the BDA page table).
	{
		vk::PhysicalDeviceProperties properties {};
		physical_device.getProperties(&properties);
		uint32_t family_count = 0;
		physical_device.getQueueFamilyProperties(&family_count, nullptr);
		std::vector<vk::QueueFamilyProperties> families(family_count);
		physical_device.getQueueFamilyProperties(&family_count, families.data());
		graphics.sparse_residency_buffers =
		    supported_features2.features.sparseBinding == VK_TRUE &&
		    supported_features2.features.sparseResidencyBuffer == VK_TRUE &&
		    properties.sparseProperties.residencyNonResidentStrict == VK_TRUE && queue_family < family_count &&
		    static_cast<bool>(families[queue_family].queueFlags & vk::QueueFlagBits::eSparseBinding);
		if (graphics.sparse_residency_buffers) {
			device_features.sparseBinding         = VK_TRUE;
			device_features.sparseResidencyBuffer = VK_TRUE;
		}
		// (ram1b) KYTY_RAM_NATIVE_TEX=1|2 (ram-native-tex.h): sparse residency 2D images for the game's texture arrays
		// (renderer/image/sparseImage.cpp). Off: nothing enabled, as before.
		if (RamNativeTex::On()) {
			graphics.sparse_residency_images =
			    supported_features2.features.sparseBinding == VK_TRUE &&
			    supported_features2.features.sparseResidencyImage2D == VK_TRUE && queue_family < family_count &&
			    static_cast<bool>(families[queue_family].queueFlags & vk::QueueFlagBits::eSparseBinding);
			if (graphics.sparse_residency_images) {
				device_features.sparseBinding          = VK_TRUE;
				device_features.sparseResidencyImage2D = VK_TRUE;
			}
			std::printf("[rnt] dispositivo: imagenes dispersas 2D %s (sparseBinding %d, sparseResidencyImage2D %d, cola grafica con "
			            "sparse %d, lectura de capas sin ligar a cero %d)\n",
			            graphics.sparse_residency_images ? "SI" : "NO (arrays densos como siempre)",
			            supported_features2.features.sparseBinding == VK_TRUE ? 1 : 0,
			            supported_features2.features.sparseResidencyImage2D == VK_TRUE ? 1 : 0,
			            queue_family < family_count && static_cast<bool>(families[queue_family].queueFlags & vk::QueueFlagBits::eSparseBinding) ? 1 : 0,
			            properties.sparseProperties.residencyNonResidentStrict == VK_TRUE ? 1 : 0);
			std::fflush(stdout);
		}
	}

	vk::PhysicalDeviceRobustness2FeaturesEXT robustness2 {};
	robustness2.sType = vk::StructureType::ePhysicalDeviceRobustness2FeaturesEXT;
#if defined(__APPLE__)
	robustness2.pNext = &features12;
#else
	vk::PhysicalDeviceFragmentShaderBarycentricFeaturesKHR fragment_barycentric {};
	fragment_barycentric.sType =
	    vk::StructureType::ePhysicalDeviceFragmentShaderBarycentricFeaturesKHR;
	fragment_barycentric.pNext                     = &features12;
	fragment_barycentric.fragmentShaderBarycentric = VK_TRUE;
	robustness2.pNext = barycentric_supported ? static_cast<void*>(&fragment_barycentric) : static_cast<void*>(&features12);
#endif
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

	// (p7) Also where a pipeline requires a size only for KYTY_P7's C3/C4 (Intel: 64 lanes are not possible there).
	const bool subgroup_size_control_enabled =
	    (graphics.compute_subgroup_size_control_enabled || P7::S().needs_size_control) &&
	    supported_features13.subgroupSizeControl == VK_TRUE;

	auto features13 = required_features13;
#if defined(__APPLE__)
	features13.pNext = robustness2_ext_enabled ? static_cast<void*>(&robustness2)
	                                           : static_cast<void*>(&features12);
#else
	features13.pNext = robustness2_ext_enabled ? static_cast<void*>(&robustness2)
	                   : barycentric_supported ? static_cast<void*>(&fragment_barycentric)
	                                           : static_cast<void*>(&features12);
#endif
	features13.robustImageAccess   = supported_features13.robustImageAccess;
	features13.subgroupSizeControl = subgroup_size_control_enabled ? VK_TRUE : VK_FALSE;
	if (P7::S().needs_size_control && !subgroup_size_control_enabled) {
		std::printf("[p7] AVISO: subgroupSizeControl no se pudo activar: C3/C4 no exigen tamano\n");
		std::fflush(stdout);
	}
	features13.pipelineCreationCacheControl = supported_features13.pipelineCreationCacheControl;
	graphics.pipeline_cache_control_enabled = features13.pipelineCreationCacheControl == VK_TRUE;

	Kyty::Niebla2::g_robust_image.store(features13.robustImageAccess == VK_TRUE ? 1 : 0); // ([niebla2])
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
	vk::PhysicalDeviceMemoryPriorityFeaturesEXT memory_priority {};
	if (graphics.memory_priority_enabled) {
		memory_priority.memoryPriority = VK_TRUE;
		memory_priority.pNext          = const_cast<void*>(create_info.pNext);
		create_info.pNext              = &memory_priority;
	}
	vk::PhysicalDevicePipelineExecutablePropertiesFeaturesKHR executable_features {};
	if (graphics.pipeline_statistics_enabled) {
		executable_features.pipelineExecutableInfo = VK_TRUE;
		executable_features.pNext                  = const_cast<void*>(create_info.pNext);
		create_info.pNext                          = &executable_features;
	}
	vk::PhysicalDeviceFaultFeaturesEXT fault_features {};
	const bool fault_extension = HasExtension(device_extensions, VK_EXT_DEVICE_FAULT_EXTENSION_NAME);
	if (fault_extension) {
		fault_features.deviceFault = VK_TRUE;
		fault_features.pNext       = const_cast<void*>(create_info.pNext);
		create_info.pNext          = &fault_features;
	}
	const bool anti_lag_extension = HasExtension(device_extensions, Libs::Graphics::AntiLag::ExtensionName());
	const bool reflex_extension   = HasExtension(device_extensions, VK_NV_LOW_LATENCY_2_EXTENSION_NAME) &&
	                                HasExtension(device_extensions, VK_KHR_PRESENT_ID_EXTENSION_NAME);
	create_info.pNext = Libs::Graphics::AntiLag::ChainDeviceFeatures(anti_lag_extension, const_cast<void*>(create_info.pNext));
	// XeSS (KYTY_UPSCALE=xess): its mutableDescriptorType feature, with its extension.
	create_info.pNext = Libs::Graphics::Xess::ChainDeviceFeatures(device_extensions, const_cast<void*>(create_info.pNext));
	// KYTY_HWRT=1: the acceleration structure and ray query features, when the device has them (local/hwrt-scene.h).
	create_info.pNext = Libs::Graphics::HwScene::ChainDeviceFeatures(physical_device, device_extensions, const_cast<void*>(create_info.pNext));
	// KYTY_UPSCALER=fsr4: the INT8/DOT4 model's features (integer dot product, int8/int16/float16, compute derivatives),
	// where the device has them (local/fsr4-sr.h; nothing changed without it).
	create_info.pNext = Libs::Graphics::Fsr4::ChainDeviceFeatures(physical_device, device_extensions, features12, features13,
	                                                              device_features, const_cast<void*>(create_info.pNext));
	// (up1118) The pixel interlock and storage reads without a format, where PixelInterlockExtension enabled it.
	vk::PhysicalDeviceFragmentShaderInterlockFeaturesEXT pixel_interlock {};
	ChainPixelInterlock(graphics, create_info, pixel_interlock, device_features);
#ifdef VK_KHR_maintenance7
	VkPhysicalDeviceMaintenance7FeaturesKHR tej_m7 {}; // (tej-coser)
	ChainTejCoser(create_info, tej_m7);
#endif
	create_info.flags                   = {};
	create_info.pQueueCreateInfos       = queue_create_infos.data();
	create_info.queueCreateInfoCount    = queue_create_count;
	create_info.enabledExtensionCount   = static_cast<uint32_t>(device_extensions.size());
	create_info.ppEnabledExtensionNames = device_extensions.data();
	create_info.pEnabledFeatures        = &device_features;

	vk::Device device = nullptr;

	// (Frame generation's device creation reserves host address space below 1 TiB: the range kept free for it, issue #45.)
	LibKernel::Memory::ReleaseFrameGenAddressHole();
	// KYTY_FRAMEGEN_VMMAP=1: the host address space from 4 GiB to 4 TiB before and after the device creation (what the
	// driver reserves for it, issue #45).
	static const bool vmmap = [] {
		const char* value = std::getenv("KYTY_FRAMEGEN_VMMAP");
		return value != nullptr && *value == '1';
	}();
	if (vmmap) LocalPlatform::LogAddressSpace("before vkCreateDevice", uint64_t {1} << 32u, uint64_t {1} << 42u);
	// (monton-censo) KYTY_MONTON_CENSO=1: the driver's host memory counted by scope (its callbacks; nullptr otherwise).
	auto result = physical_device.createDevice(&create_info, reinterpret_cast<const vk::AllocationCallbacks*>(MontonCenso::VkCallbacks()), &device);
	if (vmmap) LocalPlatform::LogAddressSpace("after vkCreateDevice", uint64_t {1} << 32u, uint64_t {1} << 42u);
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
	Libs::Graphics::AntiLag::OnDevice(device, VULKAN_HPP_DEFAULT_DISPATCHER.vkGetDeviceProcAddr, anti_lag_extension,
	                                  reflex_extension);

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

	// KYTY_EXCLUSIVE_FULLSCREEN: the surface's capabilities asked with the exclusive full screen info chained
	// (vkGetPhysicalDeviceSurfaceCapabilities2KHR, swapchain.cpp).
	if (ExclusiveFullscreen::Requested() && HasExtension(r.available_extensions, VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME) &&
	    !HasExtension(r.required_extensions, VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME)) {
		r.required_extensions.push_back(VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME);
	}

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
	// (p7) KYTY_VULKAN_SYNCVAL=1 without the layer (the Vulkan SDK) or its extensions: said in the log, not silent.
	const auto syncval_missing = [&](const char* what) {
		if (!Config::SyncValidationEnabled()) return;
		std::printf("[p7-syncval] KYTY_VULKAN_SYNCVAL=1 pero %s: la validacion de sincronizacion NO esta activa (instala el "
		            "Vulkan SDK de LunarG y vuelve a lanzar)\n",
		            what);
		std::fflush(stdout);
	};
	if (!r.enable_validation_layers && (Config::VulkanValidationEnabled() || Config::SyncValidationEnabled()))
		syncval_missing(HasExtension(r.available_extensions, VK_EXT_DEBUG_UTILS_EXTENSION_NAME)
		                    ? "falta la capa VK_LAYER_KHRONOS_validation"
		                    : "falta VK_EXT_debug_utils");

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
			if (Config::SyncValidationEnabled()) {
				std::printf("[p7-syncval] capa VK_LAYER_KHRONOS_validation encontrada: validacion de sincronizacion activa "
				            "(lenta; resumen [p7-syncval] cada 30 s y al salir)\n");
				std::fflush(stdout);
			}
		} else {
			r.enable_validation_layers = false;
			syncval_missing("la capa no tiene VK_EXT_validation_features");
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
		P7::SyncvalNote(callback_data->pMessageIdName, callback_data->pMessage); // (p7: every one counted, the summary)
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
	inst_info.enabledExtensionCount   = static_cast<uint32_t>(r.required_extensions.size());
	inst_info.ppEnabledExtensionNames = r.required_extensions.data();
	inst_info.enabledLayerCount =
	    (r.enable_validation_layers ? static_cast<uint32_t>(r.required_layers.size()) : 0);
	inst_info.ppEnabledLayerNames =
	    (r.enable_validation_layers ? r.required_layers.data() : nullptr);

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
		EXIT("Could not find suitable device");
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
		// KYTY_PIPELINE_STATS=1 (a survey): each pipeline made again with the driver's statistics (shaders.cpp).
		if (const char* stats = std::getenv("KYTY_PIPELINE_STATS");
		    stats != nullptr && *stats == '1' &&
		    HasExtension(available_extensions, VK_KHR_PIPELINE_EXECUTABLE_PROPERTIES_EXTENSION_NAME)) {
			device_extensions.push_back(VK_KHR_PIPELINE_EXECUTABLE_PROPERTIES_EXTENSION_NAME);
			graphic_ctx.pipeline_statistics_enabled = true;
		}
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
		// (DLSS super resolution alone too: Streamline enables Reflex's extension whichever plugins it loads; the
		// device without present-id closed the emulator as it was made.)
		if (FrameGen::StreamlineLoaded() && HasExtension(available_extensions, VK_KHR_PRESENT_ID_EXTENSION_NAME)) {
			device_extensions.push_back(VK_KHR_PRESENT_ID_EXTENSION_NAME);
		}
		// KYTY_EXCLUSIVE_FULLSCREEN=1: classic exclusive full screen (swapchain.cpp).
		if (ExclusiveFullscreen::Requested()) {
			surface_capabilities2_ext = HasExtension(r.required_extensions, VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME);
			if (HasExtension(available_extensions, "VK_EXT_full_screen_exclusive")) {
				device_extensions.push_back("VK_EXT_full_screen_exclusive");
				full_screen_exclusive_ext = true;
			} else {
				std::printf("Exclusive fullscreen: not supported (the device has no VK_EXT_full_screen_exclusive): borderless "
				            "full screen\n");
				std::fflush(stdout);
			}
		}
		// KYTY_FSR3_FG: the FidelityFX backend calls vkGetBufferMemoryRequirements2KHR (the extension's name,
		// null on a device without the extension even though the function is core). FSR 3.1 upscaling alone
		// (KYTY_UPSCALER=fsr, KYTY_UPSCALE=fsr) uses the same backend: without the extensions its context creation called a
		// null pointer (10-23, FSR SR without frame generation).
		if (Libs::Graphics::Fsr3::Requested() || Libs::Graphics::Fsr3::SrPathWanted() || Libs::Graphics::Fsr3::UpscaleWanted()) {
			for (const char* name: {VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME, VK_KHR_DEDICATED_ALLOCATION_EXTENSION_NAME}) {
				if (HasExtension(available_extensions, name) && !HasExtension(device_extensions, name))
					device_extensions.push_back(name);
			}
		}
		// KYTY_UPSCALE=xess: what XeSS's Vulkan backend asks for (VK_EXT_mutable_descriptor_type).
		if (Libs::Graphics::Xess::Wanted() || Libs::Graphics::Xess::SrPathWanted())
			Libs::Graphics::Xess::AddDeviceExtensions(graphic_ctx.instance, graphic_ctx.physical_device, available_extensions,
			                                          device_extensions);
		// KYTY_UPSCALER=fsr4: VK_KHR_compute_shader_derivatives (or the NV one) for the FSR 4 model (local/fsr4-sr.h).
		Libs::Graphics::Fsr4::AddDeviceExtensions(available_extensions, device_extensions);
		// KYTY_DLSS_NR / KYTY_FOVEATED: the vendor extensions NGX's Vulkan path loads the NR model through (local/dlss-nr.h).
		Libs::Graphics::FrameGen::DlssNrAddDeviceExtensions(available_extensions, device_extensions);
		AddPipelineBinaryExtensions(available_extensions, device_extensions);
		AddCopyMemoryIndirectExtension(available_extensions, device_extensions);
		AddTiron7Extension(available_extensions, device_extensions); // (tiron7)
		AddGpuPm4Extension(graphic_ctx.physical_device, available_extensions, device_extensions); // (gpu-pm4)
		AddMedirCullExtension(graphic_ctx.physical_device, available_extensions, device_extensions); // (medir-cull)
		AddTejCoserExtension(graphic_ctx.physical_device, available_extensions, device_extensions); // (tej-coser)
		(void)PixelInterlockExtension(graphic_ctx.physical_device, available_extensions, device_extensions, graphic_ctx, true); // (up1118)
		// KYTY_HWRT=1: acceleration structures and ray queries (local/hwrt-scene.h; nothing asked for without it).
		Libs::Graphics::HwScene::AddDeviceExtensions(available_extensions, device_extensions);
		// KYTY_ANTILAG=1: AMD Anti-Lag 2 where the device has it (local/anti-lag.h).
		if (Libs::Graphics::AntiLag::Requested() && HasExtension(available_extensions, Libs::Graphics::AntiLag::ExtensionName()))
			device_extensions.push_back(Libs::Graphics::AntiLag::ExtensionName());
		// KYTY_ANTILAG=1 on NVIDIA without Streamline (whose Reflex is then active): VK_NV_low_latency2 and the
		// present-id extension it needs.
		if ((Libs::Graphics::AntiLag::Requested() || Libs::Graphics::AntiLag::AutoReflex()) && !FrameGen::StreamlineLoaded() &&
		    HasExtension(available_extensions, VK_NV_LOW_LATENCY_2_EXTENSION_NAME) &&
		    HasExtension(available_extensions, VK_KHR_PRESENT_ID_EXTENSION_NAME)) {
			device_extensions.push_back(VK_NV_LOW_LATENCY_2_EXTENSION_NAME);
			if (!HasExtension(device_extensions, VK_KHR_PRESENT_ID_EXTENSION_NAME))
				device_extensions.push_back(VK_KHR_PRESENT_ID_EXTENSION_NAME);
		}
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
	                                        device_extensions, graphic_ctx);
	if (graphic_ctx.device == nullptr) {
		// (Issue #32: an RTX 5080 whose driver refused the device Streamline asked for; the game runs without it.)
		if (FrameGen::StreamlineLoaded()) {
			EXIT("Could not create the Vulkan device with DLSS frame generation (NVIDIA Streamline)%s%s: start without "
			     "frame generation (launcher: Frame generation -> Off). KYTY_FRAMEGEN_VERBOSE=1 logs why the driver "
			     "refused it.%s\n",
			     frame_gen_problem.empty() ? "" : ": ", frame_gen_problem.c_str(), FrameGen::RefusedDeviceAdvice().c_str());
		}
		EXIT("Could not create device");
	}
	VULKAN_HPP_DEFAULT_DISPATCHER.init(graphic_ctx.device);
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
	if (graphic_ctx.compute_queue_created) {
		graphic_ctx.device.getQueue(queue_family, 2, &graphic_ctx.compute_queue);
		LOGF("\tcompute queue: family %u index 2\n", queue_family);
	}
	if (graphic_ctx.readback_family != static_cast<uint32_t>(-1)) {
		graphic_ctx.device.getQueue(graphic_ctx.readback_family, 0, &graphic_ctx.readback_queue);
		EXIT_IF(graphic_ctx.readback_queue == nullptr);
		DeviceFault::NoteQueue(graphic_ctx.readback_queue, "readback");
		if (graphic_ctx.readback_free_created) {
			graphic_ctx.device.getQueue(graphic_ctx.readback_family, 1, &graphic_ctx.readback_queue_free);
			if (graphic_ctx.readback_queue_free != nullptr) DeviceFault::NoteQueue(graphic_ctx.readback_queue_free, "readback-libre");
		}
	}
	Libs::Graphics::Fsr3::OnDevice(graphic_ctx, g_fsr3_plan);
	Libs::Graphics::FrameGen::OnDevice(graphic_ctx.instance, graphic_ctx.physical_device, graphic_ctx.device);
	Libs::Graphics::Xess::OnDevice(graphic_ctx.instance, graphic_ctx.physical_device, graphic_ctx.device);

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
	// The first device with the target API and a graphics+compute queue, preferring discrete.
	auto devices = EnumerateVulkan<vk::PhysicalDevice>(
	    "vkEnumeratePhysicalDevices", [&](uint32_t* count, vk::PhysicalDevice* values) {
		    return graphic_ctx.instance.enumeratePhysicalDevices(count, values);
	    });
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
		if (HasExtension(available_extensions, VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME)) {
			device_extensions.push_back(VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME);
		}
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
		if (HasExtension(available_extensions, VK_EXT_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_EXTENSION_NAME) &&
		    HasExtension(available_extensions,
		                 VK_EXT_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_EXTENSION_NAME)) {
			device_extensions.push_back(VK_EXT_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_EXTENSION_NAME);
			device_extensions.push_back(VK_EXT_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_EXTENSION_NAME);
		}
		AddPipelineBinaryExtensions(available_extensions, device_extensions);
		AddCopyMemoryIndirectExtension(available_extensions, device_extensions);
		AddTiron7Extension(available_extensions, device_extensions); // (tiron7)
		AddGpuPm4Extension(graphic_ctx.physical_device, available_extensions, device_extensions); // (gpu-pm4)
		AddMedirCullExtension(graphic_ctx.physical_device, available_extensions, device_extensions); // (medir-cull)
		AddTejCoserExtension(graphic_ctx.physical_device, available_extensions, device_extensions); // (tej-coser)
		(void)PixelInterlockExtension(graphic_ctx.physical_device, available_extensions, device_extensions, graphic_ctx, false); // (up1118)
		// KYTY_HWRT=1: acceleration structures and ray queries (local/hwrt-scene.h; nothing asked for without it).
		Libs::Graphics::HwScene::AddDeviceExtensions(available_extensions, device_extensions);
		// KYTY_ANTILAG=1: AMD Anti-Lag 2 where the device has it (local/anti-lag.h).
		if (Libs::Graphics::AntiLag::Requested() && HasExtension(available_extensions, Libs::Graphics::AntiLag::ExtensionName()))
			device_extensions.push_back(Libs::Graphics::AntiLag::ExtensionName());
		// KYTY_ANTILAG=1 on NVIDIA without Streamline (whose Reflex is then active): VK_NV_low_latency2 and the
		// present-id extension it needs.
		if ((Libs::Graphics::AntiLag::Requested() || Libs::Graphics::AntiLag::AutoReflex()) && !FrameGen::StreamlineLoaded() &&
		    HasExtension(available_extensions, VK_NV_LOW_LATENCY_2_EXTENSION_NAME) &&
		    HasExtension(available_extensions, VK_KHR_PRESENT_ID_EXTENSION_NAME)) {
			device_extensions.push_back(VK_NV_LOW_LATENCY_2_EXTENSION_NAME);
			if (!HasExtension(device_extensions, VK_KHR_PRESENT_ID_EXTENSION_NAME))
				device_extensions.push_back(VK_KHR_PRESENT_ID_EXTENSION_NAME);
		}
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
	if (graphic_ctx.readback_family != static_cast<uint32_t>(-1) && graphic_ctx.readback_free_created)
		graphic_ctx.device.getQueue(graphic_ctx.readback_family, 1, &graphic_ctx.readback_queue_free);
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
		graphic_ctx.device.destroy(reinterpret_cast<const vk::AllocationCallbacks*>(MontonCenso::VkCallbacks())); // (monton-censo: as created)
		graphic_ctx.device         = nullptr;
		graphic_ctx.queue          = nullptr;
		graphic_ctx.readback_queue = nullptr;
		graphic_ctx.readback_queue_free = nullptr;
	}
	if (surface != nullptr) {
		graphic_ctx.instance.destroySurfaceKHR(surface, nullptr);
		surface = nullptr;
	}
	if (graphic_ctx.debug_messenger != nullptr) {
		graphic_ctx.instance.destroyDebugUtilsMessengerEXT(graphic_ctx.debug_messenger, nullptr);
		graphic_ctx.debug_messenger = nullptr;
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
