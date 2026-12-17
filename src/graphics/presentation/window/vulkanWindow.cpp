#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#include "common/assert.h"
#include "common/common.h"
#include "common/emulatorConfig.h"
#include "common/file.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "common/stringUtils.h"
#include "common/threads.h"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef min
#undef max
#undef CreateWindow
#endif
#include "common/timer.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineStats.h"
#include "graphics/host_gpu/aftermath.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/addressBindings.h"
#include "graphics/host_gpu/renderer/barrierMerge.h"
#include "graphics/host_gpu/renderer/barrierSink.h"
#include "graphics/host_gpu/renderer/barrierSkip.h"
#include "graphics/host_gpu/renderer/gpuProfile.h"
#include "graphics/host_gpu/renderer/barrierStats.h"
#include "graphics/host_gpu/renderer/staleHooks.h"
#include "graphics/host_gpu/renderer/fsr3FrameGen.h"
#include "graphics/host_gpu/renderer/upscaler/dlss.h"
#include "graphics/host_gpu/renderer/upscaler/fsr.h"
#include "graphics/host_gpu/renderer/upscaler/dlssg.h"
#include "graphics/host_gpu/renderer/upscaler/fsr4.h"
#include "graphics/host_gpu/renderer/upscaler/sharpen.h"
#include "graphics/host_gpu/renderer/upscaler/xess.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/vulkanCommon.h"
#include "graphics/presentation/presenter.h"
#include "graphics/presentation/systemOverlay.h"
#include "graphics/presentation/videoOut.h"
#include "graphics/presentation/window.h"
#include "graphics/presentation/window/windowInternal.h"
#include "graphics/shader/recompiler/backend/spirv/SpirvEmitter.h"
#include "graphics/shader/recompiler/ir/passes/BindingLayout.h"
#include "kernel/memory.h"
#include "libs/controller.h"
#include "loader/systemContent.h"

#include <algorithm>
#include <cinttypes>
#include <array>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <fmt/format.h>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include <vulkan/vk_platform.h>

#include "graphics/host_gpu/renderer/passCost.h"
#include "graphics/host_gpu/renderer/pickShader.h"
#include "graphics/host_gpu/ringNative.h"
#include "local/vulkan-recording.h"
#include "local/weave.h"

// IWYU pragma: no_include <intrin.h>

#define KYTY_ENABLE_DEBUG_PRINTF

namespace Libs::Graphics {

struct VulkanExtensions {
	bool enable_validation_layers = false;

	std::vector<const char*>             required_extensions;
	std::vector<vk::ExtensionProperties> available_extensions;
	std::vector<const char*>             required_layers;
	std::vector<vk::LayerProperties>     available_layers;
};

vk::PhysicalDeviceVulkan11Features WindowContext::RequiredVulkan11Features() noexcept {
	vk::PhysicalDeviceVulkan11Features features {};
	features.storageBuffer16BitAccess = VK_TRUE;
	return features;
}

vk::PhysicalDeviceVulkan12Features WindowContext::RequiredVulkan12Features() noexcept {
	vk::PhysicalDeviceVulkan12Features features {};
	features.samplerMirrorClampToEdge  = VK_TRUE;
	features.timelineSemaphore         = VK_TRUE;
	features.shaderOutputLayer         = VK_TRUE;
	features.shaderOutputViewportIndex = VK_TRUE;
	features.bufferDeviceAddress       = VK_TRUE;
	features.shaderBufferInt64Atomics  = VK_TRUE;
	features.storageBuffer8BitAccess   = VK_TRUE;
	features.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
	return features;
}

vk::PhysicalDeviceVulkan13Features WindowContext::RequiredVulkan13Features() noexcept {
	vk::PhysicalDeviceVulkan13Features features {};
	features.dynamicRendering = VK_TRUE;
	features.synchronization2 = VK_TRUE;
	return features;
}

// Whether Streamline's interposer is the Vulkan loader (for the instance/device step log).
static bool StreamlineLoaderLoaded() {
#ifdef _WIN32
	return GetModuleHandleA("sl.interposer.dll") != nullptr;
#else
	return false;
#endif
}

// [dlss] vkCreateDevice refused under Streamline: the instance and the window's surface already belong to
// sl.interposer.dll, so the device cannot be made again without it in this process. Never hang: the port's exe is
// started again with --directo --sin-dlss (wv-main.cpp: this run's upscaler DLSS -> FSR 4 / lineal, DLSS frame
// generation -> off, settings.ini untouched, notice on screen) and this process ends at once. Without the port's
// relaunch (KYTY_WOLV_DLSS_FALLBACK=0) it ends with the error box as before.
static void StreamlineDeviceFallback() {
	std::fprintf(stderr, "[dlss] 5/6 FALLO: vkCreateDevice rechazado bajo Streamline (sl.interposer.dll). Causa habitual: "
	                     "espacio de direcciones bajo 1 TiB que NGX/flujo optico reservan, o el driver. Plan B: el juego se "
	                     "relanza SIN Streamline (FSR 4 o PSSR lineal) con aviso en pantalla\n");
	std::fflush(stderr);
	std::printf("[dlss] 5/6 FALLO vkCreateDevice con Streamline: relanzando sin DLSS\n");
	std::fflush(stdout);
#ifdef _WIN32
	const char* sw = std::getenv("KYTY_WOLV_DLSS_FALLBACK");
	if (sw != nullptr && sw[0] == '0') return;
	if (std::getenv("KYTY_WOLV_SIN_DLSS") != nullptr) return; // already the fallback run: no loop
	if (std::getenv("KYTY_WOLV_PORT_EXE") == nullptr) return;  // not the port's Wolverine.exe (its own arguments)
	wchar_t exe[MAX_PATH] {};
	if (GetModuleFileNameW(nullptr, exe, MAX_PATH) == 0) return;
	std::wstring dir = exe;
	if (const auto slash = dir.find_last_of(L"\\/"); slash != std::wstring::npos) dir.resize(slash);
	std::wstring        command = L"\"" + std::wstring(exe) + L"\" --directo --sin-dlss";
	STARTUPINFOW        si {};
	PROCESS_INFORMATION pi {};
	si.cb = sizeof(si);
	if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, dir.c_str(), &si, &pi)) {
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		std::fprintf(stderr, "[dlss] plan B: proceso nuevo sin Streamline lanzado; este termina (codigo 3)\n");
		std::fflush(stderr);
		Sleep(400); // the port's log pipe copies the last lines
		TerminateProcess(GetCurrentProcess(), 3);
	}
	std::fprintf(stderr, "[dlss] plan B: CreateProcess fallo (%lu)\n", GetLastError());
	std::fflush(stderr);
#endif
}

static bool HasExtension(const std::vector<vk::ExtensionProperties>& extensions, const char* name) {
	return std::any_of(extensions.begin(), extensions.end(),
	                   [name](const auto& ext) { return strcmp(ext.extensionName, name) == 0; });
}

static bool HasExtension(const std::vector<const char*>& extensions, const char* name) {
	return std::any_of(extensions.begin(), extensions.end(),
	                   [name](const char* ext) { return strcmp(ext, name) == 0; });
}

static bool HasLayer(const std::vector<vk::LayerProperties>& layers, const char* name) {
	return std::any_of(layers.begin(), layers.end(),
	                   [name](const auto& layer) { return strcmp(layer.layerName, name) == 0; });
}

// A candidate device whose driver cannot answer for the surface (the integrated GPU of a
// hybrid laptop in a session it cannot present to) is not an error, only not a candidate.
static bool TryGetSurfaceCapabilities(vk::PhysicalDevice physical_device, vk::SurfaceKHR surface,
                                      SurfaceCapabilities& r) {
	const auto result = physical_device.getSurfaceCapabilitiesKHR(surface, &r.capabilities);
	if (result != vk::Result::eSuccess) {
		LOGF("vkGetPhysicalDeviceSurfaceCapabilitiesKHR failed: %s (%d)\n",
		     vk::to_string(result).c_str(), static_cast<int>(result));
		return false;
	}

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
	return true;
}

static void GetSurfaceCapabilities(vk::PhysicalDevice physical_device, vk::SurfaceKHR surface,
                                   SurfaceCapabilities& r) {
	if (!TryGetSurfaceCapabilities(physical_device, surface, r)) {
		EXIT("vkGetPhysicalDeviceSurfaceCapabilitiesKHR failed\n");
	}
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

// On failure out_device is null and out_rejections says why each device was skipped.
// NOLINTNEXTLINE(readability-function-cognitive-complexity)
static void VulkanFindPhysicalDevice(vk::Instance instance, vk::SurfaceKHR surface,
                                     const std::vector<const char*>& device_extensions,
                                     SurfaceCapabilities&            out_capabilities,
                                     vk::PhysicalDevice& out_device, uint32_t& out_queue_family,
                                     std::string& out_rejections) {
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

		const auto reject = [&](const std::string& reason) {
			LOGF("%s\n", reason.c_str());
			out_rejections +=
			    skip_device ? "; " : fmt::format("\n  {}: ", device_properties.deviceName.data());
			out_rejections += reason;
			skip_device = true;
		};

		LOGF("Vulkan device: %s\n", device_properties.deviceName.data());
		if (device_properties.apiVersion < VULKAN_TARGET_API_VERSION) {
			reject(fmt::format("Vulkan {}.{} is required, but device supports only {}.{}.{}",
			                   VK_VERSION_MAJOR(VULKAN_TARGET_API_VERSION),
			                   VK_VERSION_MINOR(VULKAN_TARGET_API_VERSION),
			                   VK_VERSION_MAJOR(device_properties.apiVersion),
			                   VK_VERSION_MINOR(device_properties.apiVersion),
			                   VK_VERSION_PATCH(device_properties.apiVersion)));
			continue;
		}

		vk::PhysicalDeviceFeatures2 device_features2 {};

		vk::PhysicalDeviceVulkan13Features features13 {};

		vk::PhysicalDeviceColorWriteEnableFeaturesEXT color_write_ext {};
		vk::PhysicalDeviceImageViewMinLodFeaturesEXT  image_view_min_lod {};
		color_write_ext.pNext = &image_view_min_lod;

		vk::PhysicalDeviceDepthClipEnableFeaturesEXT depth_clip_enable {};
		depth_clip_enable.pNext = &color_write_ext;

		vk::PhysicalDeviceDepthClipControlFeaturesEXT depth_clip_control {};
		depth_clip_control.pNext = &depth_clip_enable;

		vk::PhysicalDeviceVulkan12Features features12 {};
		vk::PhysicalDeviceVulkan11Features features11 {};
#if defined(__APPLE__)
		features12.pNext = &depth_clip_control;
#else
		vk::PhysicalDeviceFragmentShaderBarycentricFeaturesKHR fragment_barycentric {};
		fragment_barycentric.pNext = &depth_clip_control;
		features12.pNext           = &fragment_barycentric;
#endif
		features11.pNext       = features12.pNext;
		features12.pNext       = &features11;
		features13.pNext       = &features12;
		device_features2.pNext = &features13;

		device.getFeatures2(&device_features2);
		const auto required_features12 = WindowContext::RequiredVulkan12Features();
		const auto required_features13 = WindowContext::RequiredVulkan13Features();

		const auto queue_family = VulkanFindQueueFamily(device, surface);
		if (queue_family == static_cast<uint32_t>(-1)) {
			reject("No universal graphics, compute, and presentation queue");
		}

		const auto check_feature = [&](vk::Bool32 supported, const char* name,
		                               vk::Bool32 required = VK_TRUE) {
			if (required == VK_TRUE && supported != VK_TRUE) {
				reject(fmt::format("{} is not supported", name));
			}
		};

#if defined(__APPLE__)
		if (color_write_ext.colorWriteEnable != VK_TRUE) {
			LOGF("colorWriteEnable is not supported\n");
		}
#else
		check_feature(color_write_ext.colorWriteEnable, "colorWriteEnable");
#endif
		check_feature(image_view_min_lod.minLod, "image view minLod");

		check_feature(depth_clip_control.depthClipControl, "depthClipControl");
#if defined(__APPLE__)
		if (depth_clip_enable.depthClipEnable != VK_TRUE) {
			LOGF("depthClipEnable is not supported\n");
		}
#else
		check_feature(depth_clip_enable.depthClipEnable, "depthClipEnable");
#endif
#if !defined(__APPLE__)
		check_feature(device_features2.features.depthClamp, "depthClamp");
#endif

		check_feature(features12.samplerMirrorClampToEdge, "samplerMirrorClampToEdge",
		              required_features12.samplerMirrorClampToEdge);
		check_feature(features11.storageBuffer16BitAccess, "storageBuffer16BitAccess",
		              WindowContext::RequiredVulkan11Features().storageBuffer16BitAccess);
		check_feature(features12.storageBuffer8BitAccess, "storageBuffer8BitAccess",
		              required_features12.storageBuffer8BitAccess);
		check_feature(features12.timelineSemaphore, "timelineSemaphore",
		              required_features12.timelineSemaphore);
		check_feature(features12.shaderOutputLayer, "shaderOutputLayer",
		              required_features12.shaderOutputLayer);
		check_feature(features12.shaderOutputViewportIndex, "shaderOutputViewportIndex",
		              required_features12.shaderOutputViewportIndex);
		check_feature(features12.bufferDeviceAddress, "bufferDeviceAddress",
		              required_features12.bufferDeviceAddress);
		check_feature(features12.shaderBufferInt64Atomics, "shaderBufferInt64Atomics",
		              required_features12.shaderBufferInt64Atomics);
		check_feature(features12.shaderSampledImageArrayNonUniformIndexing,
		              "shaderSampledImageArrayNonUniformIndexing",
		              required_features12.shaderSampledImageArrayNonUniformIndexing);
		check_feature(features13.robustImageAccess, "robustImageAccess");
		check_feature(features13.dynamicRendering, "dynamicRendering",
		              required_features13.dynamicRendering);
		check_feature(features13.synchronization2, "synchronization2",
		              required_features13.synchronization2);
		check_feature(device_features2.features.sampleRateShading, "sampleRateShading");
		check_feature(device_features2.features.depthBiasClamp, "depthBiasClamp");
		check_feature(device_features2.features.shaderClipDistance, "shaderClipDistance");
		check_feature(device_features2.features.shaderCullDistance, "shaderCullDistance");
		check_feature(device_features2.features.largePoints, "largePoints");
		check_feature(device_features2.features.multiViewport, "multiViewport");
		check_feature(device_features2.features.fillModeNonSolid, "fillModeNonSolid");
		check_feature(device_features2.features.fragmentStoresAndAtomics,
		              "fragmentStoresAndAtomics");

		check_feature(device_features2.features.samplerAnisotropy, "samplerAnisotropy");
		check_feature(device_features2.features.robustBufferAccess, "robustBufferAccess");
#if defined(__APPLE__)
		if (device_features2.features.depthBounds != VK_TRUE) {
			LOGF("depthBounds is not supported\n");
		}
#else
		check_feature(device_features2.features.depthBounds, "depthBounds");
#endif
		check_feature(device_features2.features.shaderStorageImageWriteWithoutFormat,
		              "shaderStorageImageWriteWithoutFormat");

		check_feature(device_features2.features.shaderImageGatherExtended,
		              "shaderImageGatherExtended");

		check_feature(device_features2.features.independentBlend, "independentBlend");
		check_feature(device_features2.features.tessellationShader, "tessellationShader");

		if (!skip_device) {
			auto available_extensions = EnumerateVulkan<vk::ExtensionProperties>(
			    "vkEnumerateDeviceExtensionProperties",
			    [&](uint32_t* count, vk::ExtensionProperties* values) {
				    return device.enumerateDeviceExtensionProperties(nullptr, count, values);
			    });
			EXIT_NOT_IMPLEMENTED(available_extensions.empty());

			for (const char* ext: device_extensions) {
				if (!HasExtension(available_extensions, ext)) {
					reject(fmt::format("{} is not supported", ext));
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
		if (!skip_device && !TryGetSurfaceCapabilities(device, surface, candidate_capabilities)) {
			LOGF("Surface capabilities unavailable, skipping device\n");
			skip_device = true;
		}
		if (!skip_device) {
			if (!(candidate_capabilities.capabilities.supportedUsageFlags &
			      vk::ImageUsageFlagBits::eTransferDst)) {
				reject("Surface cannot be destination of blit");
			}
		}

		const auto check_format = [&](vk::Format format, vk::FormatFeatureFlags features,
		                              const char* usage) {
			if (!skip_device && !CheckFormat(device, format, true, features)) {
				reject(fmt::format("Format vk::Format::e{} cannot be used as {}",
				                   vk::to_string(format), usage));
			}
		};

		const auto depth_features = vk::FormatFeatureFlagBits::eDepthStencilAttachment;
		const auto texture_features =
		    vk::FormatFeatureFlagBits::eSampledImage | vk::FormatFeatureFlagBits::eTransferDst;
		const auto storage_features =
		    vk::FormatFeatureFlagBits::eStorageImage | vk::FormatFeatureFlagBits::eTransferDst;

		check_format(vk::Format::eD32Sfloat, depth_features, "depth buffer");
		check_format(vk::Format::eD32SfloatS8Uint, depth_features, "depth buffer");
		check_format(vk::Format::eD16Unorm, depth_features, "depth buffer");
		check_format(vk::Format::eBc3SrgbBlock, texture_features, "texture");
		check_format(vk::Format::eR8G8B8A8Srgb, texture_features, "texture");
		check_format(vk::Format::eR8Unorm, texture_features, "texture");
		check_format(vk::Format::eR8G8Unorm, texture_features, "texture");

		if (!skip_device &&
		    !CheckFormat(device, vk::Format::eR8G8B8A8Srgb, true, storage_features)) {
			LOGF("Format vk::Format::eR8G8B8A8Srgb cannot be used as storage image\n");
			check_format(vk::Format::eR8G8B8A8Unorm, storage_features, "storage image");
		}

		if (!skip_device &&
		    !CheckFormat(device, vk::Format::eB8G8R8A8Srgb, true, storage_features)) {
			LOGF("Format vk::Format::eB8G8R8A8Srgb cannot be used as storage image\n");
			check_format(vk::Format::eB8G8R8A8Unorm, storage_features, "storage image");
		}

		if (!skip_device && device_properties.limits.maxSamplerAnisotropy < 16.0f) {
			reject("maxSamplerAnisotropy < 16.0f");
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

static vk::Device VulkanCreateDevice(GraphicContext& graphics,
	                                 const std::vector<const char*>& device_extensions, vk::SurfaceKHR surface) {
	// Aftermath must be enabled before the device exists (KYTY_AFTERMATH_DLL, opt-in).
	Aftermath::Initialize();
	const auto physical_device = graphics.physical_device;
	const auto queue_family    = graphics.queue_family;
	EXIT_IF(physical_device == nullptr);
	EXIT_IF(queue_family == static_cast<uint32_t>(-1));

	// A second queue of the same family, when there is one, copies readbacks whose GPU writers
	// have finished without waiting behind the graphics queue (BufferCache, copy-queue
	// readbacks; KYTY_COPY_QUEUE_READBACK=0 keeps one queue).
	const auto  families            = physical_device.getQueueFamilyProperties();
	const char* copy_queue_switch   = std::getenv("KYTY_COPY_QUEUE_READBACK");
	const bool  want_copy_queue     = copy_queue_switch == nullptr || copy_queue_switch[0] != '0';
	const float queue_priorities[2] = {1.0f, 1.0f};
	vk::DeviceQueueCreateInfo queue_create_info {};
	queue_create_info.queueFamilyIndex = queue_family;
	queue_create_info.queueCount =
	    want_copy_queue && queue_family < families.size() && families[queue_family].queueCount >= 2
	        ? 2u
	        : 1u;
	queue_create_info.pQueuePriorities = queue_priorities;
	graphics.queue_count               = queue_create_info.queueCount;

	// KYTY_DMA_READBACK (default on since v311, =0 off): one queue of a family with transfer but
	// neither graphics nor compute (the copy engines) for copy-queue readbacks. m125 A/B: 33.1 fps
	// with it, 28.3 without (+17 %; the game threads wait for readbacks).
	std::array<vk::DeviceQueueCreateInfo, 2> queue_create_infos {queue_create_info, {}};
	uint32_t                                 queue_create_count = 1;
	if (const char* dma = std::getenv("KYTY_DMA_READBACK"); dma == nullptr || dma[0] != '0') {
		for (uint32_t family = 0; family < families.size(); family++) {
			const auto flags = families[family].queueFlags;
			if (family != queue_family && families[family].queueCount >= 1 &&
			    (flags & vk::QueueFlagBits::eTransfer) &&
			    !(flags & (vk::QueueFlagBits::eGraphics | vk::QueueFlagBits::eCompute))) {
				graphics.transfer_family                  = family;
				queue_create_infos[1].queueFamilyIndex    = family;
				queue_create_infos[1].queueCount          = 1;
				queue_create_infos[1].pQueuePriorities    = queue_priorities;
				queue_create_count                        = 2;
				break;
			}
		}
		std::printf("DMA readback: transfer-only queue family %d\n",
		            static_cast<int>(graphics.transfer_family));
	}

	vk::PhysicalDeviceColorWriteEnableFeaturesEXT color_write_ext {};
	color_write_ext.colorWriteEnable = VK_TRUE;

	vk::PhysicalDeviceDepthClipEnableFeaturesEXT depth_clip_enable {};
	depth_clip_enable.pNext = &color_write_ext;
	depth_clip_enable.depthClipEnable = VK_TRUE;

	vk::PhysicalDeviceDepthClipControlFeaturesEXT depth_clip_control {};
	vk::PhysicalDeviceImageViewMinLodFeaturesEXT  image_view_min_lod {};
	image_view_min_lod.minLod = VK_TRUE;
	depth_clip_control.pNext  = &image_view_min_lod;
	// MoltenVK lacks VK_EXT_depth_clip_enable and VK_EXT_color_write_enable, so drop those
	// feature structs from the chain on macOS (the renderer falls back to default depth
	// clipping and static color-write masks).
#if !defined(__APPLE__)
	image_view_min_lod.pNext = &depth_clip_enable;
#endif
	depth_clip_control.depthClipControl = VK_TRUE;

	const bool workgroup_layout_extension =
	    HasExtension(device_extensions, VK_KHR_WORKGROUP_MEMORY_EXPLICIT_LAYOUT_EXTENSION_NAME);
	vk::PhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR supported_workgroup_layout {};
	vk::PhysicalDeviceVulkan12Features supported_features12 {};
	supported_features12.pNext = workgroup_layout_extension ? &supported_workgroup_layout : nullptr;
	vk::PhysicalDeviceVulkan13Features supported_features13 {};
	supported_features13.pNext = &supported_features12;

	const auto robustness2_ext_enabled =
	    HasExtension(device_extensions, VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);

	vk::PhysicalDeviceRobustness2FeaturesEXT supported_robustness2 {};
	if (robustness2_ext_enabled) {
		supported_robustness2.pNext = supported_features13.pNext;
		supported_features13.pNext = &supported_robustness2;
	}

	const bool mesh_extension = HasExtension(device_extensions, VK_EXT_MESH_SHADER_EXTENSION_NAME);
	vk::PhysicalDeviceMeshShaderFeaturesEXT supported_mesh {};
	supported_mesh.pNext = &supported_features13;
	vk::PhysicalDeviceFeatures2 supported_features2 {};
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
	const bool gpl_extension =
	    HasExtension(device_extensions, VK_EXT_GRAPHICS_PIPELINE_LIBRARY_EXTENSION_NAME);
	vk::PhysicalDeviceGraphicsPipelineLibraryFeaturesEXT gpl_features {};
	const bool pipeline_robustness_extension =
	    HasExtension(device_extensions, VK_EXT_PIPELINE_ROBUSTNESS_EXTENSION_NAME);
	const bool eds3_extension = HasExtension(device_extensions, VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME);
	vk::PhysicalDeviceExtendedDynamicState3FeaturesEXT eds3_features {};
	if (eds3_extension) {
		eds3_features.pNext       = supported_features2.pNext;
		supported_features2.pNext = &eds3_features;
	}
	vk::PhysicalDevicePipelineRobustnessFeaturesEXT pipeline_robustness_features {};
	if (pipeline_robustness_extension) {
		pipeline_robustness_features.pNext = supported_features2.pNext;
		supported_features2.pNext          = &pipeline_robustness_features;
	}
	if (gpl_extension) {
		gpl_features.pNext        = supported_features2.pNext;
		supported_features2.pNext = &gpl_features;
	}
	const bool provoking_extension =
	    HasExtension(device_extensions, VK_EXT_PROVOKING_VERTEX_EXTENSION_NAME);
	vk::PhysicalDeviceProvokingVertexFeaturesEXT provoking_vertex {};
	if (provoking_extension) {
		provoking_vertex.pNext = supported_features2.pNext;
		supported_features2.pNext = &provoking_vertex;
	}
	const bool maintenance8_extension =
	    HasExtension(device_extensions, VK_KHR_MAINTENANCE_8_EXTENSION_NAME);
	vk::PhysicalDeviceMaintenance8FeaturesKHR maintenance8 {};
	if (maintenance8_extension) {
		maintenance8.pNext = supported_features2.pNext;
		supported_features2.pNext = &maintenance8;
	}
	const bool image_atomic_int64_extension =
	    HasExtension(device_extensions, VK_EXT_SHADER_IMAGE_ATOMIC_INT64_EXTENSION_NAME);
	vk::PhysicalDeviceShaderImageAtomicInt64FeaturesEXT image_atomic_int64 {};
	if (image_atomic_int64_extension) {
		image_atomic_int64.pNext = supported_features2.pNext;
		supported_features2.pNext = &image_atomic_int64;
	}
	const bool interlock_extension =
	    HasExtension(device_extensions, VK_EXT_FRAGMENT_SHADER_INTERLOCK_EXTENSION_NAME);
	vk::PhysicalDeviceFragmentShaderInterlockFeaturesEXT supported_interlock {};
	if (interlock_extension) {
		supported_interlock.pNext = supported_features2.pNext;
		supported_features2.pNext = &supported_interlock;
	}
#if !defined(__APPLE__)
	// Upstream 890393fb (#1590): VK_KHR_fragment_shader_barycentric is optional, so GPUs without it
	// (Pascal / GTX 10xx, RDNA 1, older drivers) still start; only shaders with per-vertex or
	// barycentric inputs need it, and those fail at pipeline creation instead.
	const bool barycentric_extension =
	    HasExtension(device_extensions, VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME);
	vk::PhysicalDeviceFragmentShaderBarycentricFeaturesKHR supported_barycentric {};
	if (barycentric_extension) {
		supported_barycentric.pNext = supported_features2.pNext;
		supported_features2.pNext   = &supported_barycentric;
	}
#endif
	physical_device.getFeatures2(&supported_features2);
#if !defined(__APPLE__)
	const bool barycentric_supported =
	    barycentric_extension && supported_barycentric.fragmentShaderBarycentric == VK_TRUE;
	if (!barycentric_supported) {
		Log::WriteToConsoleAndLog(
		    "WARNING: Your GPU is not fully supported (fragmentShaderBarycentric is unavailable). "
		    "Some games may render incorrectly or crash.\n");
	}
#endif
	graphics.shader_image_int64_atomics_enabled = image_atomic_int64.shaderImageInt64Atomics;
	// Ordered critical sections for the guest's primitive-ordered pixel shaders (POPS).
	const bool pixel_interlock =
	    interlock_extension && supported_interlock.fragmentShaderPixelInterlock == VK_TRUE;

	auto features12 = WindowContext::RequiredVulkan12Features();
	features12.shaderSharedInt64Atomics = supported_features12.shaderSharedInt64Atomics;
	if ((Config::ProfilerEnabled() || PassCost::Enabled() || PickShader::Enabled() || GpuProfile::Enabled()) && supported_features12.hostQueryReset == VK_TRUE) {
		// The host GPU timeline (and KYTY_PASS_COST) resets its timestamp queries from the host.
		features12.hostQueryReset         = VK_TRUE;
		graphics.host_query_reset_enabled = true;
	}
	vk::PhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR workgroup_layout {};
	workgroup_layout.workgroupMemoryExplicitLayout =
	    supported_workgroup_layout.workgroupMemoryExplicitLayout;
	workgroup_layout.pNext = &depth_clip_control;
	features12.pNext = workgroup_layout_extension ? static_cast<void*>(&workgroup_layout)
	                                             : static_cast<void*>(&depth_clip_control);
	auto features11 = WindowContext::RequiredVulkan11Features();
	features11.pNext = features12.pNext;
	features12.pNext = &features11;
	if (!features12.shaderSharedInt64Atomics || !workgroup_layout.workgroupMemoryExplicitLayout) {
		Log::WriteToConsoleAndLog(fmt::format(
		    "WARNING: Native 64-bit LDS atomics are unavailable: shaderSharedInt64Atomics={}, "
		    "workgroupMemoryExplicitLayout={}. Continuing with the selected Vulkan device.\n",
		    features12.shaderSharedInt64Atomics != VK_FALSE,
		    workgroup_layout.workgroupMemoryExplicitLayout != VK_FALSE));
	}
	graphics.mesh_shader_enabled = mesh_extension && supported_mesh.meshShader;
	graphics.bindless_enabled =
	    supported_features12.runtimeDescriptorArray == VK_TRUE &&
	    supported_features12.shaderSampledImageArrayNonUniformIndexing == VK_TRUE &&
	    supported_features12.descriptorBindingPartiallyBound == VK_TRUE &&
	    supported_features12.descriptorBindingSampledImageUpdateAfterBind == VK_TRUE &&
	    supported_features12.descriptorBindingUpdateUnusedWhilePending == VK_TRUE;
	if (graphics.bindless_enabled) {
		features12.runtimeDescriptorArray                       = VK_TRUE;
		features12.shaderSampledImageArrayNonUniformIndexing    = VK_TRUE;
		features12.descriptorBindingPartiallyBound              = VK_TRUE;
		features12.descriptorBindingSampledImageUpdateAfterBind = VK_TRUE;
		features12.descriptorBindingUpdateUnusedWhilePending    = VK_TRUE;
	}
	// v442: a callable split's fixed set layout (IR/RtCallable.h, BindingLayout::rt_fixed) has
	// partially bound bindings. The feature is on with bindless images; without them it is enabled
	// only when callable splits were asked for (KYTY_RT_CALLABLES added the extension).
	if (features12.descriptorBindingPartiallyBound != VK_TRUE &&
	    supported_features12.descriptorBindingPartiallyBound == VK_TRUE &&
	    HasExtension(device_extensions, VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)) {
		features12.descriptorBindingPartiallyBound = VK_TRUE;
	}
	graphics.partially_bound_enabled = features12.descriptorBindingPartiallyBound == VK_TRUE;
	ShaderRecompiler::IR::SetRtFixedLayoutSupported(graphics.partially_bound_enabled);
	graphics.bindless_storage_enabled =
	    graphics.bindless_enabled &&
	    supported_features12.shaderStorageImageArrayNonUniformIndexing == VK_TRUE &&
	    supported_features12.descriptorBindingStorageImageUpdateAfterBind == VK_TRUE &&
	    supported_features2.features.shaderStorageImageReadWithoutFormat == VK_TRUE;
	if (graphics.bindless_storage_enabled) {
		features12.shaderStorageImageArrayNonUniformIndexing    = VK_TRUE;
		features12.descriptorBindingStorageImageUpdateAfterBind = VK_TRUE;
	}

	vk::PhysicalDeviceSubgroupSizeControlProperties subgroup_size_control {};

	vk::PhysicalDeviceVulkan12Properties properties12 {};
	properties12.pNext = &subgroup_size_control;
	vk::PhysicalDeviceVulkan11Properties properties11 {};
	properties11.pNext = &properties12;

	// The float-control limits are read from VkPhysicalDeviceVulkan12Properties: chaining
	// VkPhysicalDeviceFloatControlsProperties as well is invalid (VUID-VkPhysicalDeviceProperties2-pNext),
	// and the NVIDIA driver then left that struct zeroed, so DenormFlushToZero was never used.
	vk::PhysicalDeviceRobustness2PropertiesEXT robustness2_properties {};
	robustness2_properties.pNext = &properties11;
	vk::PhysicalDeviceProperties2 properties2 {};
	properties2.pNext = robustness2_ext_enabled ? static_cast<void*>(&robustness2_properties)
	                                            : static_cast<void*>(&properties11);

	if (graphics.mesh_shader_enabled) {
		subgroup_size_control.pNext = &graphics.mesh_shader_properties;
	}
	physical_device.getProperties2(&properties2);

	// SPIR-V DenormFlushToZero for 32-bit floats, set alone (the 64-bit behaviour is left).
	{
		const bool ftz32 = properties12.shaderDenormFlushToZeroFloat32 == VK_TRUE &&
		                   properties12.denormBehaviorIndependence !=
		                       vk::ShaderFloatControlsIndependence::eNone;
		ShaderRecompiler::Spirv::SetDenormFlushToZero32(ftz32);
		LOGF("Vulkan FP32 denormal flush-to-zero mode: %s\n", ftz32 ? "supported" : "unsupported");
		std::fprintf(stderr,
		             "[gpu] float controls: FP32 denormal flush-to-zero %s (ftz16=%d ftz32=%d "
		             "ftz64=%d independence=%s)\n",
		             ftz32 ? "in hardware" : "in software",
		             properties12.shaderDenormFlushToZeroFloat16 == VK_TRUE ? 1 : 0,
		             properties12.shaderDenormFlushToZeroFloat32 == VK_TRUE ? 1 : 0,
		             properties12.shaderDenormFlushToZeroFloat64 == VK_TRUE ? 1 : 0,
		             vk::to_string(properties12.denormBehaviorIndependence).c_str());
	}

	graphics.bindless_max_sampled_images =
	    graphics.bindless_enabled ? properties12.maxDescriptorSetUpdateAfterBindSampledImages : 0u;
	graphics.bindless_max_samplers =
	    graphics.bindless_enabled
	        ? std::min(properties12.maxDescriptorSetUpdateAfterBindSamplers,
	                   properties12.maxPerStageDescriptorUpdateAfterBindSamplers)
	        : 0u;
	graphics.bindless_max_storage_images =
	    graphics.bindless_storage_enabled
	        ? std::min(properties12.maxDescriptorSetUpdateAfterBindStorageImages,
	                   properties12.maxPerStageDescriptorUpdateAfterBindStorageImages)
	        : 0u;
	LOGF("Vulkan bindless images: %s (update-after-bind sampled images %u, storage images %s %u)\n",
	     graphics.bindless_enabled ? "enabled" : "unsupported",
	     graphics.bindless_max_sampled_images,
	     graphics.bindless_storage_enabled ? "enabled" : "unsupported",
	     graphics.bindless_max_storage_images);
	graphics.subgroup_size                 = properties11.subgroupSize;
	graphics.min_subgroup_size             = subgroup_size_control.minSubgroupSize;
	graphics.max_subgroup_size             = subgroup_size_control.maxSubgroupSize;
	graphics.required_subgroup_size_stages = subgroup_size_control.requiredSubgroupSizeStages;
	graphics.compute_subgroup_size_control_enabled =
	    supported_features13.subgroupSizeControl == VK_TRUE &&
	    (graphics.required_subgroup_size_stages & vk::ShaderStageFlagBits::eCompute) &&
	    subgroup_size_control.minSubgroupSize <= 64 &&
	    subgroup_size_control.maxSubgroupSize >= 64;
	graphics.subgroup_size_control_enabled =
	    graphics.compute_subgroup_size_control_enabled ||
	    (supported_features13.subgroupSizeControl == VK_TRUE &&
	     subgroup_size_control.minSubgroupSize < subgroup_size_control.maxSubgroupSize);

	LOGF("Vulkan subgroup: default=%u min=%u max=%u stages=0x%08x size_control=%s wave64=%s\n",
	     graphics.subgroup_size, graphics.min_subgroup_size, graphics.max_subgroup_size,
	     static_cast<vk::ShaderStageFlags::MaskType>(graphics.required_subgroup_size_stages),
	     graphics.compute_subgroup_size_control_enabled ? "true" : "false",
	     graphics.SupportsComputeWave64() ? "true" : "false");
	graphics.provoking_vertex_last_enabled = provoking_extension && provoking_vertex.provokingVertexLast;
	graphics.graphics_pipeline_library_enabled = gpl_extension && gpl_features.graphicsPipelineLibrary;
	graphics.pipeline_robustness_enabled =
	    pipeline_robustness_extension && pipeline_robustness_features.pipelineRobustness;
	// KYTY_GPL_EDS3=0: these stay static pipeline state.
	const char* eds3_env = std::getenv("KYTY_GPL_EDS3");
	graphics.eds3_raster_enabled = eds3_extension && !(eds3_env != nullptr && eds3_env[0] == '0') &&
	                               eds3_features.extendedDynamicState3DepthClipEnable &&
	                               eds3_features.extendedDynamicState3DepthClipNegativeOneToOne &&
	                               eds3_features.extendedDynamicState3PolygonMode;
	std::printf("Vulkan graphics pipeline library: %s\n",
	     graphics.graphics_pipeline_library_enabled ? "true" : "false");
	// KYTY_NO_FEEDBACK=1: attachments sampled while bound stay in the general layout (bisect).
	const char* no_feedback = std::getenv("KYTY_NO_FEEDBACK");
	graphics.attachment_feedback_loop_enabled =
	    feedback_extensions && feedback_layout.attachmentFeedbackLoopLayout &&
	    feedback_dynamic.attachmentFeedbackLoopDynamicState &&
	    !(no_feedback != nullptr && no_feedback[0] == '1');
	graphics.depth_color_copy_enabled = maintenance8_extension && maintenance8.maintenance8;
	LOGF("Vulkan depth/color copy support: %s\n",
	     graphics.depth_color_copy_enabled ? "true" : "false");
	LOGF("Vulkan depth feedback support: %s\n",
	     graphics.attachment_feedback_loop_enabled ? "true" : "false");
	if (graphics.mesh_shader_enabled) {
		LOGF("Vulkan MeshEXT: invocations=%u vertices=%u primitives=%u shared=%u\n",
		     graphics.mesh_shader_properties.maxMeshWorkGroupInvocations,
		     graphics.mesh_shader_properties.maxMeshOutputVertices,
		     graphics.mesh_shader_properties.maxMeshOutputPrimitives,
		     graphics.mesh_shader_properties.maxMeshSharedMemorySize);
	}
	// VulkanFindPhysicalDevice already checked the required creation features. These
	// requirements are specific to this creation path and are not part of device selection.
	EXIT_NOT_IMPLEMENTED(supported_features2.features.shaderInt64 != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.vertexPipelineStoresAndAtomics != VK_TRUE);
	EXIT_NOT_IMPLEMENTED(supported_features2.features.dualSrcBlend != VK_TRUE);
	vk::PhysicalDeviceFeatures device_features {};
	device_features.fragmentStoresAndAtomics = VK_TRUE;
	// Bindless storage images read under POPS (BindlessStorage2D) load without a declared format.
	device_features.shaderStorageImageReadWithoutFormat =
	    supported_features2.features.shaderStorageImageReadWithoutFormat;
	// KYTY_DRAW_STATS (drawStats.h): per-draw pipeline statistics queries.
	if (std::getenv("KYTY_DRAW_STATS") != nullptr) {
		device_features.pipelineStatisticsQuery = supported_features2.features.pipelineStatisticsQuery;
	}
	// Occlusion queries (occlusionQueries.h) count every passing sample, as the PS5 DB does with
	// PERFECT_ZPASS_COUNTS.
	device_features.occlusionQueryPrecise = supported_features2.features.occlusionQueryPrecise;
	graphics.occlusion_query_precise = supported_features2.features.occlusionQueryPrecise == VK_TRUE;
	device_features.samplerAnisotropy        = VK_TRUE;
	device_features.robustBufferAccess       = VK_TRUE;
	// v438zr (KYTY_TEX_SPARSE=1|2): sparse residency for block-compressed textures. Asked of the
	// device only with the switch, and only when it has both features and the render queue family
	// can bind sparse memory (the binds go through the render queue, under its mutex).
	// v438zy (Mac 11-17, "make it default"): with KYTY_TEX_SPARSE unset, NVIDIA GPUs use
	// KYTY_TEX_SPARSE_NVIDIA (Frank default 2: mac6 play, hitches 31.6 -> 4.5 per minute, device
	// memory flat). Other vendors stay off (untested there).
	{
		const char* emulate     = std::getenv("KYTY_EMULATE_NON_NVIDIA");
		const bool  nvidia      = physical_device.getProperties().vendorID == 0x10deu &&
		                          !(emulate != nullptr && emulate[0] == '1');
		const char* nv_default  = std::getenv("KYTY_TEX_SPARSE_NVIDIA");
		const bool  nv_set      = nv_default != nullptr && (nv_default[0] == '1' || nv_default[0] == '2');
		SetTexSparseDefault(nvidia && nv_set ? static_cast<uint32_t>(nv_default[0] - '0') : 0u);
	}
	if (TexSparseMode() != 0) {
		bool     sparse_queue = false;
		uint32_t family_count = 0;
		physical_device.getQueueFamilyProperties(&family_count, nullptr);
		std::vector<vk::QueueFamilyProperties> families(family_count);
		physical_device.getQueueFamilyProperties(&family_count, families.data());
		sparse_queue = graphics.queue_family < family_count &&
		               static_cast<bool>(families[graphics.queue_family].queueFlags & vk::QueueFlagBits::eSparseBinding);
		graphics.sparse_images = sparse_queue && supported_features2.features.sparseBinding == VK_TRUE &&
		                         supported_features2.features.sparseResidencyImage2D == VK_TRUE;
		if (graphics.sparse_images) {
			device_features.sparseBinding          = VK_TRUE;
			device_features.sparseResidencyImage2D = VK_TRUE;
		}
		std::fprintf(stderr, "[tex-sparse] KYTY_TEX_SPARSE=%u: sparse textures %s\n", TexSparseMode(),
		             graphics.sparse_images ? "on" : "not possible on this device (as before)");
	}
	// KYTY_BDA_TABLE_SPARSE (default on; =0 as before): the guest address table (768 MB) as a sparse
	// residency buffer with memory only for the parts a buffer's entries are written to. Needs the
	// render queue to bind sparse memory and unbound parts to read as zero (residencyNonResidentStrict),
	// which is what a cleared table holds.
	if (BdaTableSparseWanted()) {
		bool     sparse_queue = false;
		uint32_t family_count = 0;
		physical_device.getQueueFamilyProperties(&family_count, nullptr);
		std::vector<vk::QueueFamilyProperties> families(family_count);
		physical_device.getQueueFamilyProperties(&family_count, families.data());
		sparse_queue = graphics.queue_family < family_count &&
		               static_cast<bool>(families[graphics.queue_family].queueFlags & vk::QueueFlagBits::eSparseBinding);
		const bool strict = properties2.properties.sparseProperties.residencyNonResidentStrict == VK_TRUE;
		graphics.sparse_buffers = sparse_queue && strict && supported_features2.features.sparseBinding == VK_TRUE &&
		                          supported_features2.features.sparseResidencyBuffer == VK_TRUE;
		if (graphics.sparse_buffers) {
			device_features.sparseBinding         = VK_TRUE;
			device_features.sparseResidencyBuffer = VK_TRUE;
		} else {
			std::fprintf(stderr,
			             "[bda-table] sparse: not possible on this device (sparseBinding=%d sparseResidencyBuffer=%d "
			             "residencyNonResidentStrict=%d queue=%d): the whole table, as before\n",
			             supported_features2.features.sparseBinding ? 1 : 0,
			             supported_features2.features.sparseResidencyBuffer ? 1 : 0, strict ? 1 : 0, sparse_queue ? 1 : 0);
		}
	}
#if !defined(__APPLE__)
	device_features.depthBounds = VK_TRUE; // unsupported by MoltenVK
	device_features.depthClamp  = VK_TRUE;
#endif
	device_features.shaderStorageImageWriteWithoutFormat = VK_TRUE;
	device_features.shaderImageGatherExtended            = VK_TRUE;
	// Optional: IMAGE_SAMPLE*_CL clamps become the MinLod image operand.
	const bool shader_resource_min_lod =
	    supported_features2.features.shaderResourceMinLod == VK_TRUE;
	device_features.shaderResourceMinLod = shader_resource_min_lod ? VK_TRUE : VK_FALSE;
	ShaderRecompiler::Spirv::SetHostImageFeatures(
	    {.min_lod              = shader_resource_min_lod,
	     .pixel_interlock      = pixel_interlock,
	     .max_sampler_lod_bias = properties2.properties.limits.maxSamplerLodBias});
	LOGF("Vulkan fragmentShaderPixelInterlock (POPS): %s\n", pixel_interlock ? "true" : "false");
	std::fprintf(stderr, "[device] fragmentShaderPixelInterlock=%d (extension %d)\n",
	             pixel_interlock ? 1 : 0, interlock_extension ? 1 : 0);
	// v438zq [sparse-caps]: what this device offers for images that have memory only for some of
	// their levels (sparse residency). Read only: nothing is enabled or created. A streamed
	// texture's descriptor names the whole chain and keeps the levels the game has not loaded out
	// of reach with its minimum LOD; the host image has memory for all of them (3,975 of 5,404 MB
	// in F1, 11-17). Leaving those levels without memory is exact only if the image keeps its size
	// and level count (the sampler's LOD clamps, explicit LODs and size queries all count levels
	// from the view's base), which sparse residency does and a smaller image does not. Views bound
	// to texel fetches would keep every level: a fetch is not clamped, and what an unbound level
	// returns (zeros with residencyNonResidentStrict) is not always what a zero-filled compressed
	// level decodes to.
	{
		const auto& f = supported_features2.features;
		const auto& p = properties2.properties.sparseProperties;
		bool        sparse_queue = false;
		{
			uint32_t count = 0;
			physical_device.getQueueFamilyProperties(&count, nullptr);
			std::vector<vk::QueueFamilyProperties> families(count);
			physical_device.getQueueFamilyProperties(&count, families.data());
			sparse_queue = graphics.queue_family < count &&
			               static_cast<bool>(families[graphics.queue_family].queueFlags & vk::QueueFlagBits::eSparseBinding);
		}
		std::fprintf(stderr,
		             "[sparse-caps] sparseBinding=%d sparseResidencyImage2D=%d sparseResidencyImage3D=%d "
		             "sparseResidencyAliased=%d | residencyNonResidentStrict=%d residencyAlignedMipSize=%d "
		             "residencyStandard2DBlockShape=%d | the render queue family can bind sparse memory: %d | "
		             "sparseAddressSpaceSize %llu GB\n",
		             f.sparseBinding ? 1 : 0, f.sparseResidencyImage2D ? 1 : 0, f.sparseResidencyImage3D ? 1 : 0,
		             f.sparseResidencyAliased ? 1 : 0, p.residencyNonResidentStrict ? 1 : 0,
		             p.residencyAlignedMipSize ? 1 : 0, p.residencyStandard2DBlockShape ? 1 : 0, sparse_queue ? 1 : 0,
		             static_cast<unsigned long long>(properties2.properties.limits.sparseAddressSpaceSize >> 30u));
		static constexpr vk::Format formats[] = {
		    vk::Format::eBc1RgbaUnormBlock, vk::Format::eBc1RgbaSrgbBlock, vk::Format::eBc3UnormBlock,
		    vk::Format::eBc3SrgbBlock,      vk::Format::eBc4UnormBlock,    vk::Format::eBc5UnormBlock,
		    vk::Format::eBc5SnormBlock,     vk::Format::eBc6HUfloatBlock,  vk::Format::eBc7UnormBlock,
		    vk::Format::eBc7SrgbBlock,      vk::Format::eR8G8B8A8Unorm,    vk::Format::eR8G8B8A8Srgb,
		    vk::Format::eR8Unorm,           vk::Format::eR8G8Unorm,        vk::Format::eR16G16B16A16Sfloat,
		};
		std::string text;
		for (const auto format: formats) {
			uint32_t count = 0;
			const auto usage = vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst |
			                   vk::ImageUsageFlagBits::eTransferSrc;
			physical_device.getSparseImageFormatProperties(format, vk::ImageType::e2D, vk::SampleCountFlagBits::e1, usage,
			                                               vk::ImageTiling::eOptimal, &count, nullptr);
			std::vector<vk::SparseImageFormatProperties> list(count);
			if (count != 0) {
				physical_device.getSparseImageFormatProperties(format, vk::ImageType::e2D, vk::SampleCountFlagBits::e1,
				                                               usage, vk::ImageTiling::eOptimal, &count, list.data());
			}
			if (count == 0) {
				text += fmt::format(" | {}: no", vk::to_string(format));
			} else {
				text += fmt::format(" | {}: {}x{} texels a block, flags {}", vk::to_string(format),
				                    list[0].imageGranularity.width, list[0].imageGranularity.height,
				                    vk::to_string(list[0].flags));
			}
		}
		std::fprintf(stderr, "[sparse-caps] 2D sampled images by format%s\n", text.c_str());
	}
	LOGF("Vulkan shaderResourceMinLod (IMAGE_SAMPLE*_CL): %s\n",
	     shader_resource_min_lod ? "true" : "false");
	device_features.independentBlend                     = VK_TRUE;
	device_features.dualSrcBlend                         = VK_TRUE;
	device_features.tessellationShader                   = VK_TRUE;
	device_features.sampleRateShading                    = VK_TRUE;
	device_features.depthBiasClamp                       = VK_TRUE;
	device_features.shaderClipDistance                   = VK_TRUE;
	device_features.shaderCullDistance                   = VK_TRUE;
	device_features.largePoints                          = VK_TRUE;
	device_features.multiViewport                        = VK_TRUE;
	device_features.fillModeNonSolid                      = VK_TRUE;
	device_features.vertexPipelineStoresAndAtomics       = VK_TRUE;
	graphics.sample_rate_shading_enabled                 = true;
	device_features.shaderInt64 = VK_TRUE;
	device_features.shaderFloat64 =
	    supported_features2.features.shaderFloat64 &&
	    properties12.shaderSignedZeroInfNanPreserveFloat64;
	// if (device_features.shaderFloat64 && !properties12.shaderDenormPreserveFloat64) {
	// 	Log::WriteToConsoleAndLog(
	// 	    "WARNING: Vulkan device does not guarantee FP64 denormal preservation; "
	// 	    "continuing with native FP64 arithmetic. Very small values may be flushed to zero.\n");
	// }

	vk::PhysicalDeviceRobustness2FeaturesEXT robustness2 {};
#if defined(__APPLE__)
	robustness2.pNext = &features12;
#else
	vk::PhysicalDeviceFragmentShaderBarycentricFeaturesKHR fragment_barycentric {};
	void* const after_robustness2 =
	    barycentric_supported ? static_cast<void*>(&fragment_barycentric) : static_cast<void*>(&features12);
	if (barycentric_supported) {
		fragment_barycentric.pNext                     = &features12;
		fragment_barycentric.fragmentShaderBarycentric = VK_TRUE;
	}
	robustness2.pNext = after_robustness2;
#endif
	if (robustness2_ext_enabled) {
		robustness2.robustBufferAccess2 = supported_robustness2.robustBufferAccess2;
		robustness2.robustImageAccess2  = supported_robustness2.robustImageAccess2;
		robustness2.nullDescriptor      = supported_robustness2.nullDescriptor;
	}

	auto features13 = WindowContext::RequiredVulkan13Features();
#if defined(__APPLE__)
	features13.pNext = robustness2_ext_enabled ? static_cast<void*>(&robustness2)
	                                           : static_cast<void*>(&features12);
#else
	features13.pNext = robustness2_ext_enabled ? static_cast<void*>(&robustness2) : after_robustness2;
#endif
	features13.robustImageAccess   = supported_features13.robustImageAccess;
	features13.subgroupSizeControl = graphics.subgroup_size_control_enabled ? VK_TRUE : VK_FALSE;

	LOGF("Vulkan robustness: robustImageAccess=%s robustImageAccess2=%s\n",
	     features13.robustImageAccess == VK_TRUE ? "true" : "false",
	     robustness2_ext_enabled && robustness2.robustImageAccess2 == VK_TRUE ? "true" : "false");

	vk::DeviceCreateInfo create_info {};
	vk::PhysicalDeviceMeshShaderFeaturesEXT mesh_features {};
	mesh_features.pNext                 = &features13;
	mesh_features.meshShader            = graphics.mesh_shader_enabled;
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
	vk::PhysicalDeviceFragmentShaderInterlockFeaturesEXT interlock_features {};
	if (pixel_interlock) {
		interlock_features.fragmentShaderPixelInterlock = VK_TRUE;
		interlock_features.pNext = const_cast<void*>(create_info.pNext);
		create_info.pNext        = &interlock_features;
	}
	vk::PhysicalDeviceGraphicsPipelineLibraryFeaturesEXT gpl_enable {};
	if (graphics.graphics_pipeline_library_enabled) {
		gpl_enable.graphicsPipelineLibrary = VK_TRUE;
		gpl_enable.pNext                   = const_cast<void*>(create_info.pNext);
		create_info.pNext                  = &gpl_enable;
	}
	vk::PhysicalDeviceExtendedDynamicState3FeaturesEXT eds3_enable {};
	if (graphics.eds3_raster_enabled) {
		eds3_enable.extendedDynamicState3DepthClipEnable          = VK_TRUE;
		eds3_enable.extendedDynamicState3DepthClipNegativeOneToOne = VK_TRUE;
		eds3_enable.extendedDynamicState3PolygonMode              = VK_TRUE;
		eds3_enable.pNext = const_cast<void*>(create_info.pNext);
		create_info.pNext = &eds3_enable;
	}
	std::printf("Vulkan extended dynamic state 3 (raster): %s\n", graphics.eds3_raster_enabled ? "true" : "false");
	vk::PhysicalDevicePipelineRobustnessFeaturesEXT pipeline_robustness_enable {};
	if (graphics.pipeline_robustness_enabled) {
		pipeline_robustness_enable.pipelineRobustness = VK_TRUE;
		pipeline_robustness_enable.pNext              = const_cast<void*>(create_info.pNext);
		create_info.pNext                             = &pipeline_robustness_enable;
	}
	std::printf("Vulkan pipeline robustness: %s\n", graphics.pipeline_robustness_enabled ? "true" : "false");
	VkPhysicalDeviceMapMemoryPlacedFeaturesEXT placed_enable {};
	placed_enable.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAP_MEMORY_PLACED_FEATURES_EXT;
	if (graphics.map_memory_placed_ext) {
		VkPhysicalDeviceMapMemoryPlacedFeaturesEXT supported_placed {};
		supported_placed.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAP_MEMORY_PLACED_FEATURES_EXT;
		vk::PhysicalDeviceFeatures2 placed_query {};
		placed_query.pNext = &supported_placed;
		physical_device.getFeatures2(&placed_query);
		VkPhysicalDeviceMapMemoryPlacedPropertiesEXT placed_props {};
		placed_props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAP_MEMORY_PLACED_PROPERTIES_EXT;
		vk::PhysicalDeviceProperties2 placed_props2 {};
		placed_props2.pNext = &placed_props;
		physical_device.getProperties2(&placed_props2);
		if (supported_placed.memoryMapPlaced == VK_TRUE) {
			placed_enable.memoryMapPlaced  = VK_TRUE;
			placed_enable.pNext            = const_cast<void*>(create_info.pNext);
			create_info.pNext              = &placed_enable;
			graphics.map_memory_placed_enabled       = true;
			graphics.min_placed_memory_map_alignment = placed_props.minPlacedMemoryMapAlignment;
		}
	}
	if (graphics.shader_image_int64_atomics_enabled) {
		image_atomic_int64.pNext = const_cast<void*>(create_info.pNext);
		image_atomic_int64.sparseImageInt64Atomics = VK_FALSE;
		create_info.pNext = &image_atomic_int64;
	}
	// Shader debug info, resource tracking and shader error reporting cost driver compile and
	// CPU time. Aftermath needs them; KYTY_NV_DIAGNOSTICS=1 enables them without it.
	const char* nv_diagnostics_value = std::getenv("KYTY_NV_DIAGNOSTICS");
	const bool  nv_diagnostics       = std::getenv("KYTY_AFTERMATH_DLL") != nullptr ||
	                            (nv_diagnostics_value != nullptr && nv_diagnostics_value[0] == '1');
	vk::DeviceDiagnosticsConfigCreateInfoNV       diagnostics_config {};
	vk::PhysicalDeviceDiagnosticsConfigFeaturesNV diagnostics_features {};
	// v440 (KYTY_RT_CALLABLES): the ray-tracing pipeline, when its extensions were added.
	vk::PhysicalDeviceRayTracingPipelineFeaturesKHR ray_tracing_enable {};
	if (HasExtension(device_extensions, VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)) {
		vk::PhysicalDeviceRayTracingPipelineFeaturesKHR supported_rt {};
		vk::PhysicalDeviceFeatures2                     rt_query {};
		rt_query.pNext = &supported_rt;
		physical_device.getFeatures2(&rt_query);
		if (supported_rt.rayTracingPipeline) {
			vk::PhysicalDeviceRayTracingPipelinePropertiesKHR rt_properties {};
			vk::PhysicalDeviceProperties2                     rt_properties2 {};
			rt_properties2.pNext = &rt_properties;
			physical_device.getProperties2(&rt_properties2);
			ray_tracing_enable.rayTracingPipeline = VK_TRUE;
			ray_tracing_enable.rayTracingPipelineTraceRaysIndirect = supported_rt.rayTracingPipelineTraceRaysIndirect;
			graphics.rt_trace_indirect_enabled = supported_rt.rayTracingPipelineTraceRaysIndirect == VK_TRUE;
			ray_tracing_enable.pNext              = const_cast<void*>(create_info.pNext);
			create_info.pNext                     = &ray_tracing_enable;
			graphics.ray_tracing_pipeline_enabled = true;
			graphics.rt_group_handle_size         = rt_properties.shaderGroupHandleSize;
			graphics.rt_group_handle_alignment    = rt_properties.shaderGroupHandleAlignment;
			graphics.rt_group_base_alignment      = rt_properties.shaderGroupBaseAlignment;
			graphics.rt_max_group_stride          = rt_properties.maxShaderGroupStride;
			graphics.rt_pipeline_library_enabled  = HasExtension(device_extensions, VK_KHR_PIPELINE_LIBRARY_EXTENSION_NAME);
		}
		std::fprintf(stderr, "[rt-callables] ray-tracing pipeline: %s%s (handle %u, align %u, base align %u)\n",
		             graphics.ray_tracing_pipeline_enabled ? "enabled" : "not supported",
		             graphics.rt_trace_indirect_enabled ? ", indirect launch" : "",
		             graphics.rt_group_handle_size, graphics.rt_group_handle_alignment,
		             graphics.rt_group_base_alignment);
	}
	// KYTY_RT_NATIVE: acceleration structure + ray query features (extensions added above).
	vk::PhysicalDeviceAccelerationStructureFeaturesKHR rt_native_as {};
	vk::PhysicalDeviceRayQueryFeaturesKHR              rt_native_rq {};
	if (HasExtension(device_extensions, VK_KHR_RAY_QUERY_EXTENSION_NAME) &&
	    HasExtension(device_extensions, VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)) {
		vk::PhysicalDeviceAccelerationStructureFeaturesKHR supported_as {};
		vk::PhysicalDeviceRayQueryFeaturesKHR              supported_rq {};
		vk::PhysicalDeviceFeatures2                        q {};
		supported_rq.pNext = &supported_as;
		q.pNext            = &supported_rq;
		physical_device.getFeatures2(&q);
		if (supported_as.accelerationStructure && supported_rq.rayQuery) {
			rt_native_as.accelerationStructure = VK_TRUE;
			rt_native_rq.rayQuery              = VK_TRUE;
			// The pipeline feature struct above may already enable accelerationStructure via the
			// KYTY_RT_CALLABLES path only through extensions, never this struct: no duplicate.
			rt_native_rq.pNext    = &rt_native_as;
			rt_native_as.pNext    = const_cast<void*>(create_info.pNext);
			create_info.pNext     = &rt_native_rq;
			graphics.rt_native_enabled = true;
		}
		std::fprintf(stderr, "[rt-native] device features accelerationStructure=%d rayQuery=%d -> %s\n",
		             int(supported_as.accelerationStructure), int(supported_rq.rayQuery),
		             graphics.rt_native_enabled ? "enabled" : "off");
	}
	// v441a: maximal reconvergence for the ray-tracing modules (spirvEmitterRt.cpp).
	vk::PhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR uniform_control_flow_enable {};
	vk::PhysicalDeviceShaderMaximalReconvergenceFeaturesKHR        maximal_reconvergence_enable {};
	if (graphics.ray_tracing_pipeline_enabled &&
	    HasExtension(device_extensions, VK_KHR_SHADER_MAXIMAL_RECONVERGENCE_EXTENSION_NAME)) {
		vk::PhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR supported_ucf {};
		vk::PhysicalDeviceShaderMaximalReconvergenceFeaturesKHR        supported_mr {};
		supported_ucf.pNext = &supported_mr;
		vk::PhysicalDeviceFeatures2 query {};
		query.pNext = &supported_ucf;
		physical_device.getFeatures2(&query);
		if (supported_ucf.shaderSubgroupUniformControlFlow && supported_mr.shaderMaximalReconvergence) {
			uniform_control_flow_enable.shaderSubgroupUniformControlFlow = VK_TRUE;
			maximal_reconvergence_enable.shaderMaximalReconvergence    = VK_TRUE;
			uniform_control_flow_enable.pNext  = &maximal_reconvergence_enable;
			maximal_reconvergence_enable.pNext = const_cast<void*>(create_info.pNext);
			create_info.pNext                  = &uniform_control_flow_enable;
			ShaderRecompiler::Spirv::SetRtMaximalReconvergence(true);
		}
		std::fprintf(stderr, "[rt-callables] maximal reconvergence: %s\n",
		             supported_mr.shaderMaximalReconvergence ? "on" : "not supported");
	}
	if (nv_diagnostics &&
	    HasExtension(device_extensions, VK_NV_DEVICE_DIAGNOSTICS_CONFIG_EXTENSION_NAME)) {
		vk::PhysicalDeviceDiagnosticsConfigFeaturesNV supported_diagnostics {};
		vk::PhysicalDeviceFeatures2                   diagnostics_query {};
		diagnostics_query.pNext = &supported_diagnostics;
		physical_device.getFeatures2(&diagnostics_query);
		if (supported_diagnostics.diagnosticsConfig) {
			diagnostics_config.flags =
			    vk::DeviceDiagnosticsConfigFlagBitsNV::eEnableShaderDebugInfo |
			    vk::DeviceDiagnosticsConfigFlagBitsNV::eEnableResourceTracking |
			    vk::DeviceDiagnosticsConfigFlagBitsNV::eEnableShaderErrorReporting;
			diagnostics_features.diagnosticsConfig = VK_TRUE;
			diagnostics_features.pNext             = const_cast<void*>(create_info.pNext);
			diagnostics_config.pNext               = &diagnostics_features;
			create_info.pNext                      = &diagnostics_config;
		}
	}
	LOGF("Vulkan NV diagnostics config: %s\n",
	     diagnostics_features.diagnosticsConfig == VK_TRUE ? "enabled" : "disabled");
	// S_MEMREALTIME lowers to OpReadClockKHR at device scope; without it the guest's
	// timed spin-waits never terminate.
	vk::PhysicalDeviceShaderClockFeaturesKHR shader_clock {};
	if (HasExtension(device_extensions, VK_KHR_SHADER_CLOCK_EXTENSION_NAME)) {
		vk::PhysicalDeviceShaderClockFeaturesKHR supported_clock {};
		vk::PhysicalDeviceFeatures2              clock_query {};
		clock_query.pNext = &supported_clock;
		physical_device.getFeatures2(&clock_query);
		if (supported_clock.shaderDeviceClock) {
			shader_clock.shaderDeviceClock       = VK_TRUE;
			shader_clock.pNext                   = const_cast<void*>(create_info.pNext);
			create_info.pNext                    = &shader_clock;
			graphics.shader_device_clock_enabled = true;
		}
	}
	if (graphics.shader_device_clock_enabled) {
		// Vulkan does not report the device clock's rate. On NVIDIA it counts nanoseconds and on
		// AMD it is the 100 MHz reference clock, in both cases the rate of timestamp queries, so
		// take that rate and the shift that brings it nearest the guest's 100 MHz.
		const double period_ns = properties2.properties.limits.timestampPeriod;
		const double rate_hz   = period_ns > 0.0 ? 1e9 / period_ns : 1e9;
		uint32_t     shift     = 0;
		while (shift < 8 && rate_hz / static_cast<double>(1u << (shift + 1)) >= 100e6 / 1.5) {
			shift++;
		}
		ShaderRecompiler::Spirv::SetDeviceClockShift(shift);
		LOGF("Vulkan shader device clock: timestamp period %.3f ns, S_MEMREALTIME shift %u\n",
		     period_ns, shift);
	}
	// Storage buffers bounds-checked by the device to the byte, with null descriptors for empty
	// bindings (SetRobustBufferAccess, upstream ee034be4): plain loads and stores skip the
	// shader's own check. A coarser alignment would round the range past the guest's last byte.
	{
		// v438zs, KYTY_EMULATE_NON_NVIDIA=1: the two choices below that follow the device are
		// made as on a card that is not NVIDIA's with a storage-buffer bounds alignment over 1
		// (AMD: 4): the shaders check storage buffer bounds themselves, and coherent loads get
		// their acquire barrier. A public user's AMD card lost the device at the first dispatch of
		// compute shader 06544f382c6b0850 on the title screen (v0.4, 11-17); these are paths an
		// NVIDIA card never runs, and this lets them run here. The shader cache keys on both, so
		// the shaders used are translated again under their own key; the normal cache is untouched.
		// Not emulated: the FP32 flush-to-zero execution mode (the device has to support it) and
		// the driver itself.
		static const bool emulate_non_nvidia = [] {
			const char* value = std::getenv("KYTY_EMULATE_NON_NVIDIA");
			return value != nullptr && value[0] == '1';
		}();
		if (emulate_non_nvidia) {
			std::fprintf(stderr, "[gpu] KYTY_EMULATE_NON_NVIDIA: shader bounds checks and coherent-load acquire "
			                     "barriers, as on a card without byte-exact device bounds\n");
		}
		const bool robust = !emulate_non_nvidia && robustness2_ext_enabled &&
		                    supported_robustness2.robustBufferAccess2 == VK_TRUE &&
		                    supported_robustness2.nullDescriptor == VK_TRUE &&
		                    robustness2_properties.robustStorageBufferAccessSizeAlignment == 1u;
		ShaderRecompiler::Spirv::SetRobustBufferAccess(robust);
		std::fprintf(stderr, "[gpu] storage buffer bounds: %s (robustStorageBufferAccessSizeAlignment=%llu)\n",
		             ShaderRecompiler::Spirv::GetRobustBufferAccess() ? "device (robustBufferAccess2)"
		                                                              : "shader checks",
		             static_cast<unsigned long long>(
		                 robustness2_properties.robustStorageBufferAccessSizeAlignment));
	}
	// NVIDIA reloads coherent loads without a barrier; AMD's drivers need one (SpirvEmitter.h).
	{
		const char* emulate = std::getenv("KYTY_EMULATE_NON_NVIDIA"); // see the bounds choice above
		ShaderRecompiler::Spirv::SetCoherentLoadAcquire((emulate != nullptr && emulate[0] == '1') ||
		                                                properties2.properties.vendorID != 0x10deu);
	}
	LOGF("Vulkan coherent loads: acquire barrier %s\n",
	     ShaderRecompiler::Spirv::GetCoherentLoadAcquire() ? "on" : "off");
	vk::PhysicalDevicePipelineExecutablePropertiesFeaturesKHR pipeline_executable {};
	if (HasExtension(device_extensions, VK_KHR_PIPELINE_EXECUTABLE_PROPERTIES_EXTENSION_NAME)) {
		vk::PhysicalDevicePipelineExecutablePropertiesFeaturesKHR supported_executable {};
		vk::PhysicalDeviceFeatures2                               executable_query {};
		executable_query.pNext = &supported_executable;
		physical_device.getFeatures2(&executable_query);
		if (supported_executable.pipelineExecutableInfo) {
			pipeline_executable.pipelineExecutableInfo = VK_TRUE;
			pipeline_executable.pNext = const_cast<void*>(create_info.pNext);
			create_info.pNext         = &pipeline_executable;
			PipelineStats::SetDeviceEnabled(true);
			std::fprintf(stderr, "[pipe-stats] pipeline executable statistics enabled\n");
		}
	}
	vk::PhysicalDeviceAddressBindingReportFeaturesEXT address_binding {};
	if (graphics.address_binding_report_enabled) {
		address_binding.reportAddressBinding = VK_TRUE;
		address_binding.pNext                = const_cast<void*>(create_info.pNext);
		create_info.pNext                    = &address_binding;
		LOGF("Vulkan address binding report: enabled\n");
		std::fprintf(stderr, "[addr-map] VK_EXT_device_address_binding_report enabled\n");
	}
	vk::PhysicalDeviceFaultFeaturesEXT device_fault {};
	if (HasExtension(device_extensions, VK_EXT_DEVICE_FAULT_EXTENSION_NAME)) {
		vk::PhysicalDeviceFaultFeaturesEXT supported_fault {};
		vk::PhysicalDeviceFeatures2        fault_query {};
		fault_query.pNext = &supported_fault;
		physical_device.getFeatures2(&fault_query);
		if (supported_fault.deviceFault) {
			device_fault.deviceFault      = VK_TRUE;
			device_fault.pNext            = const_cast<void*>(create_info.pNext);
			create_info.pNext             = &device_fault;
			graphics.device_fault_enabled = true;
		}
	}
	if (graphics.depth_color_copy_enabled) {
		maintenance8.pNext = const_cast<void*>(create_info.pNext);
		create_info.pNext = &maintenance8;
	}
	// Frame generation's swapchain presents and acquires on queues of its own (KYTY_FSR3_FG=1).
	std::vector<vk::DeviceQueueCreateInfo> queue_infos(queue_create_infos.begin(),
	                                                   queue_create_infos.begin() + queue_create_count);
	Fsr3::FrameGen::AddQueues(graphics.physical_device, surface, queue_infos);
	create_info.pQueueCreateInfos       = queue_infos.data();
	create_info.queueCreateInfoCount    = static_cast<uint32_t>(queue_infos.size());
	create_info.enabledExtensionCount   = static_cast<uint32_t>(device_extensions.size());
	create_info.ppEnabledExtensionNames = device_extensions.data();
	// --pssr-upscaler fsr4 / xess: their features (int8/int16/float16, integer dot product, compute derivatives,
	// mutable descriptors), turned on only where the device has them and only when that upscaler is chosen.
	create_info.pNext = Fsr4::ChainDeviceFeatures(physical_device, device_extensions, features12, features13,
	                                              device_features, const_cast<void*>(create_info.pNext));
	create_info.pNext = Xess::ChainDeviceFeatures(device_extensions, const_cast<void*>(create_info.pNext));
	// (Streamline: the present-id extension added for Reflex's VK_NV_low_latency2 with its feature on, as Demon's Souls.)
	vk::PhysicalDevicePresentIdFeaturesKHR present_id_enable {};
	if (HasExtension(device_extensions, VK_KHR_PRESENT_ID_EXTENSION_NAME)) {
		present_id_enable.presentId = VK_TRUE;
		present_id_enable.pNext     = const_cast<void*>(create_info.pNext);
		create_info.pNext           = &present_id_enable;
	}
	create_info.pEnabledFeatures        = &device_features;

	// v438w: the device's configuration, on stderr in every log. The driver neither serves nor
	// replaces a pipeline-cache entry written by a device of another configuration (v437q), so two
	// runs on one folder that differ here undo each other's warm-up; the diagnostic inputs below
	// get cache files and a warmed record of their own.
	{
		std::vector<std::string> names(device_extensions.begin(), device_extensions.end());
		std::sort(names.begin(), names.end());
		uint64_t hash = 1469598103934665603ull;
		for (const auto& name: names) {
			for (const char c: name) {
				hash = (hash ^ static_cast<uint8_t>(c)) * 1099511628211ull;
			}
			hash = (hash ^ 0xffu) * 1099511628211ull;
		}
		graphics.diagnostic_device_bits = (graphics.diagnostic_checkpoints_enabled ? 1u : 0u) |
		                                  (diagnostics_features.diagnosticsConfig == VK_TRUE ? 2u : 0u) |
		                                  (device_features.pipelineStatisticsQuery == VK_TRUE ? 4u : 0u);
		std::fprintf(stderr, "[device] configuration: %zu extensions (hash %016llx), diagnostic bits 0x%x (1 NV checkpoints, "
		                     "2 NV diagnostics config, 4 pipeline statistics)\n",
		             names.size(), static_cast<unsigned long long>(hash), graphics.diagnostic_device_bits);
		std::fflush(stderr);
	}

	vk::Device device = nullptr;

	// Step log (stderr, flushed): if the driver or Streamline's interposer closes the process inside vkCreateDevice,
	// the last lines name the loader, every extension and the pNext chain's structures in order.
	{
		const bool loader = StreamlineLoaderLoaded();
		std::fprintf(stderr, "[device] vkCreateDevice: loader %s, %u queue infos, %u extensions:\n",
		             loader ? "sl.interposer.dll (Streamline)" : "vulkan-1.dll", create_info.queueCreateInfoCount,
		             create_info.enabledExtensionCount);
		for (uint32_t i = 0; i < create_info.enabledExtensionCount; i++) {
			std::fprintf(stderr, "[device]   ext %s\n", create_info.ppEnabledExtensionNames[i]);
		}
		int index = 0;
		for (const auto* next = static_cast<const VkBaseInStructure*>(create_info.pNext); next != nullptr; next = next->pNext) {
			std::fprintf(stderr, "[device]   pNext[%d] %s (%d)\n", index++,
			             vk::to_string(static_cast<vk::StructureType>(next->sType)).c_str(), static_cast<int>(next->sType));
		}
		std::fprintf(stderr, "[device] vkCreateDevice: calling\n");
		std::fflush(stderr);
	}
	// [dlss] The address space NGX / optical flow reserve below 1 TiB as the device is made (memoryAddressSpace.inc).
	if (StreamlineLoaderLoaded()) LibKernel::Memory::ReleaseFrameGenAddressHole();
	auto result = physical_device.createDevice(&create_info, nullptr, &device);
	std::fprintf(stderr, "[device] vkCreateDevice: returned %s\n", vk::to_string(result).c_str());
	std::fflush(stderr);
	if (result != vk::Result::eSuccess) {
		LOGF("vkCreateDevice failed: %s\n", vk::to_string(result).c_str());
		return nullptr;
	}

	return device;
}

static void VulkanGetExtensions(VulkanExtensions& r) {
	uint32_t required_extensions_count = 0;

	const char* const* extensions = SDL_Vulkan_GetInstanceExtensions(&required_extensions_count);
	EXIT_NOT_IMPLEMENTED(extensions == nullptr);
	EXIT_NOT_IMPLEMENTED(required_extensions_count == 0);
	r.required_extensions.assign(extensions, extensions + required_extensions_count);

	r.available_extensions =
	    EnumerateVulkan<vk::ExtensionProperties>( // @suppress("Ambiguous problem")
	        "vkEnumerateInstanceExtensionProperties",
	        [](uint32_t* count, vk::ExtensionProperties* values) {
		        return vk::enumerateInstanceExtensionProperties(nullptr, count, values);
	        });

	r.enable_validation_layers = Config::VulkanValidationEnabled();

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

// With --vulkan-validation-fatal false, each message ID is logged at most this many times.
static bool ShouldLogValidationMessage(const char* message_id) {
	constexpr uint32_t                               MaxPerMessage = 8;
	static std::mutex                                mutex;
	static std::unordered_map<std::string, uint32_t> counts;
	std::lock_guard                                  lock(mutex);
	const auto count = ++counts[message_id != nullptr ? message_id : ""];
	if (count == MaxPerMessage + 1) {
		LOGF("[Vulkan]: further '%s' messages are not logged\n",
		     message_id != nullptr ? message_id : "");
	}
	return count <= MaxPerMessage;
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

	if (error && Config::VulkanValidationFatal()) {
		EXIT_COLOR(severity_style, "[Vulkan][%s][%u]: %s\n", severity_str,
		           static_cast<uint32_t>(message_types), callback_data->pMessage);
	}

	if (!skip && (!error || ShouldLogValidationMessage(callback_data->pMessageIdName))) {
		LOGF_COLOR(severity_style, "[Vulkan][%s][%u]: %s\n", severity_str,
		           static_cast<uint32_t>(message_types), callback_data->pMessage);
		if (error) {
			std::printf("[Vulkan][%s]: %s\n", severity_str, callback_data->pMessage);
			std::fflush(stdout);
		}
	}

	if (debug_printf) {
		auto strs = Common::Split(std::string(callback_data->pMessage), '|');
		if (!strs.empty()) {
			LOGF_COLOR(severity_style, "%s\n", strs[strs.size() - 1].c_str());
		}
	}

	return VK_FALSE;
}

static bool AddressBindingReportRequested() {
	const char* value = std::getenv("KYTY_ADDRESS_BINDING_REPORT");
	return value != nullptr && value[0] == '1';
}

// Logs VK_EXT_device_address_binding_report events: one line per bound or unbound range.
static VKAPI_ATTR vk::Bool32 VKAPI_CALL VulkanAddressBindingCallback(
    vk::DebugUtilsMessageSeverityFlagBitsEXT /*message_severity*/,
    vk::DebugUtilsMessageTypeFlagsEXT             message_types,
    const vk::DebugUtilsMessengerCallbackDataEXT* callback_data, void* /*user_data*/) {
	if (callback_data == nullptr ||
	    !(message_types & vk::DebugUtilsMessageTypeFlagBitsEXT::eDeviceAddressBinding)) {
		return VK_FALSE;
	}
	const auto* next = static_cast<const vk::BaseInStructure*>(callback_data->pNext);
	while (next != nullptr &&
	       next->sType != vk::StructureType::eDeviceAddressBindingCallbackDataEXT) {
		next = next->pNext;
	}
	if (next == nullptr) {
		return VK_FALSE;
	}
	const auto* binding  = reinterpret_cast<const vk::DeviceAddressBindingCallbackDataEXT*>(next);
	const auto  type     = callback_data->objectCount != 0
	                           ? vk::to_string(callback_data->pObjects[0].objectType)
	                           : std::string("?");
	const auto  handle   = callback_data->objectCount != 0 ? callback_data->pObjects[0].objectHandle
	                                                       : 0ull;
	AddressBindings::Note(binding->bindingType == vk::DeviceAddressBindingTypeEXT::eBind,
	                      callback_data->objectCount != 0
	                          ? static_cast<int32_t>(callback_data->pObjects[0].objectType)
	                          : 0,
	                      handle, static_cast<uint64_t>(binding->baseAddress),
	                      static_cast<uint64_t>(binding->size),
	                      static_cast<bool>(binding->flags &
	                                        vk::DeviceAddressBindingFlagBitsEXT::eInternalObject));
	// KYTY_ADDRESS_BINDING_LOG=1: every event as a log line too (large).
	static const bool log_events = std::getenv("KYTY_ADDRESS_BINDING_LOG") != nullptr;
	if (!log_events) {
		return VK_FALSE;
	}
	LOGF("ADDRBIND %s type=%s handle=0x%016" PRIx64 " addr=0x%016" PRIx64 " size=0x%" PRIx64
	     " end=0x%016" PRIx64 "%s\n",
	     binding->bindingType == vk::DeviceAddressBindingTypeEXT::eBind ? "bind" : "unbind",
	     type.c_str(), handle, static_cast<uint64_t>(binding->baseAddress),
	     static_cast<uint64_t>(binding->size),
	     static_cast<uint64_t>(binding->baseAddress + binding->size),
	     (binding->flags & vk::DeviceAddressBindingFlagBitsEXT::eInternalObject) ? " internal"
	                                                                           : "");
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

	const auto step = [](const char* text) {
		std::fprintf(stderr, "[init] %s\n", text);
		std::fflush(stderr);
	};
	step("SDL_Vulkan_GetVkGetInstanceProcAddr: calling");
	auto get_instance_proc_addr =
	    reinterpret_cast<PFN_vkGetInstanceProcAddr>(SDL_Vulkan_GetVkGetInstanceProcAddr());
	if (get_instance_proc_addr == nullptr) {
		EXIT("Could not load Vulkan: %s\n", SDL_GetError());
	}
	step(StreamlineLoaderLoaded() ? "vkGetInstanceProcAddr: returned (sl.interposer.dll loaded)"
	                              : "vkGetInstanceProcAddr: returned (vulkan-1.dll)");
	VULKAN_HPP_DEFAULT_DISPATCHER.init(get_instance_proc_addr);
	step("Vulkan dispatcher: ready; Dlss::Load / Fsr::Load: calling");

	Dlss::Load();
	Fsr::Load();

	step("SDL_Vulkan_GetInstanceExtensions + vkEnumerateInstanceExtensionProperties: calling");
	VulkanExtensions r;
	VulkanGetExtensions(r);
	step("instance extensions: returned; vkEnumerateInstanceVersion: calling");
	Dlss::AppendExtensions(r.required_extensions, r.available_extensions, false);
	VulkanCheckInstanceVersion();
	step("vkEnumerateInstanceVersion: returned");

	vk::ApplicationInfo app_info {};
	app_info.pApplicationName   = "Kyty";
	app_info.applicationVersion = 1;
	app_info.pEngineName        = "Kyty";
	app_info.engineVersion      = 1;
	app_info.apiVersion         = VULKAN_TARGET_API_VERSION; // NOLINT

	if (Config::SpirvDebugPrintfEnabled() && Config::GpuAssistedValidationEnabled()) {
		EXIT("--spirv-debug-printf and --gpu-assisted-validation are mutually exclusive\n");
	}

	vk::ValidationFeatureEnableEXT enabled_features[3]    = {};
	uint32_t                       enabled_features_count = 0;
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
	validation_features.enabledValidationFeatureCount  = enabled_features_count;
	validation_features.pEnabledValidationFeatures     = enabled_features;

	vk::DebugUtilsMessengerCreateInfoEXT dbg_create_info {};
	dbg_create_info.pNext           = &validation_features;
	dbg_create_info.messageSeverity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose |
	                                  vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo |
	                                  vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
	                                  vk::DebugUtilsMessageSeverityFlagBitsEXT::eError;
	dbg_create_info.messageType     = vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
	                                  vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation |
	                                  vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance;
	dbg_create_info.pfnUserCallback = VulkanDebugMessengerCallback;

	vk::InstanceCreateInfo inst_info {};
	inst_info.pNext                   = (r.enable_validation_layers ? &dbg_create_info : nullptr);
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

	{
		std::fprintf(stderr, "[instance] vkCreateInstance: loader %s, %u extensions, %u layers:\n",
		             StreamlineLoaderLoaded() ? "sl.interposer.dll (Streamline)" : "vulkan-1.dll",
		             inst_info.enabledExtensionCount, inst_info.enabledLayerCount);
		for (uint32_t i = 0; i < inst_info.enabledExtensionCount; i++) {
			std::fprintf(stderr, "[instance]   ext %s\n", inst_info.ppEnabledExtensionNames[i]);
		}
		for (uint32_t i = 0; i < inst_info.enabledLayerCount; i++) {
			std::fprintf(stderr, "[instance]   layer %s\n", inst_info.ppEnabledLayerNames[i]);
		}
		for (const auto* next = static_cast<const VkBaseInStructure*>(inst_info.pNext); next != nullptr; next = next->pNext) {
			std::fprintf(stderr, "[instance]   pNext %s\n", vk::to_string(static_cast<vk::StructureType>(next->sType)).c_str());
		}
		std::fflush(stderr);
	}
	const vk::Result result = vk::createInstance(&inst_info, nullptr, &graphic_ctx.instance);
	std::fprintf(stderr, "[instance] vkCreateInstance: returned %s\n", vk::to_string(result).c_str());
	std::fflush(stderr);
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
	if (AddressBindingReportRequested() &&
	    HasExtension(r.required_extensions, VK_EXT_DEBUG_UTILS_EXTENSION_NAME)) {
		vk::DebugUtilsMessengerCreateInfoEXT binding_create_info {};
		binding_create_info.messageSeverity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo |
		                                      vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose;
		binding_create_info.messageType =
		    vk::DebugUtilsMessageTypeFlagBitsEXT::eDeviceAddressBinding;
		binding_create_info.pfnUserCallback = VulkanAddressBindingCallback;
		if (VulkanCreateDebugUtilsMessengerEXT(graphic_ctx.instance, &binding_create_info, nullptr,
		                                       &graphic_ctx.address_binding_messenger) !=
		    vk::Result::eSuccess) {
			EXIT("Could not create address binding messenger");
		}
		LOGF("Vulkan address binding report: messenger created\n");
	}

	vk::SurfaceKHR::CType native_surface = VK_NULL_HANDLE;
	if (!SDL_Vulkan_CreateSurface(window, static_cast<vk::Instance::CType>(graphic_ctx.instance),
	                              nullptr, &native_surface)) {
		EXIT("Could not create a Vulkan surface");
	}
	surface = native_surface;

	std::vector<const char*> device_extensions = {
	    VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_EXT_DEPTH_CLIP_CONTROL_EXTENSION_NAME,
	    VK_EXT_IMAGE_VIEW_MIN_LOD_EXTENSION_NAME, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME,
	    "VK_KHR_maintenance1"};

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

	std::string rejected_devices;
	VulkanFindPhysicalDevice(graphic_ctx.instance, surface, device_extensions, surface_capabilities,
	                         graphic_ctx.physical_device, graphic_ctx.queue_family,
	                         rejected_devices);

	if (graphic_ctx.physical_device == nullptr) {
		EXIT("Could not find suitable device:%s", rejected_devices.c_str());
	}

	vk::PhysicalDevicePushDescriptorProperties push_descriptor_properties {};
	vk::PhysicalDeviceProperties2              physical_device_properties {};
	physical_device_properties.pNext = &push_descriptor_properties;
	graphic_ctx.physical_device.getProperties2(&physical_device_properties);
	graphic_ctx.physical_device_properties = physical_device_properties.properties;
	graphic_ctx.max_push_descriptors       = push_descriptor_properties.maxPushDescriptors;
	graphic_ctx.physical_device.getMemoryProperties(&graphic_ctx.physical_device_memory_properties);
	const auto& device_properties = graphic_ctx.GetPhysicalDeviceProperties();

	LOGF("Select device: %s\n", device_properties.deviceName.data());
	// The budgets the shader data and the push-descriptor path depend on (zero-compile plan).
	std::fprintf(stderr, "[device-limits] maxPushConstantsSize=%u maxPushDescriptors=%u maxBoundDescriptorSets=%u\n",
	             device_properties.limits.maxPushConstantsSize, graphic_ctx.max_push_descriptors,
	             device_properties.limits.maxBoundDescriptorSets);
	// ShaderRecompiler::IR::PushData (NativePushConstantSize) is 256 bytes since v426.
	if (device_properties.limits.maxPushConstantsSize < 256u) {
		EXIT("The GPU allows %u bytes of push constants; this build needs 256\n",
		     device_properties.limits.maxPushConstantsSize);
	}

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
		// Shared guest memory (guest RAM imported as GPU-visible buffers, so the GPU's writes land
		// where the game reads them): VK_EXT_external_memory_host.
		if (HasExtension(available_extensions, VK_EXT_EXTERNAL_MEMORY_HOST_EXTENSION_NAME)) {
			device_extensions.push_back(VK_EXT_EXTERNAL_MEMORY_HOST_EXTENSION_NAME);
			graphic_ctx.external_memory_host_enabled = true;
		}
		// KYTY_WOLV_RING_NATIVE: the game's per-frame GPU memory placed in video memory at its guest
		// address (graphics/host_gpu/ringNative.h).
		if (RingNative::Enabled() && HasExtension(available_extensions, VK_EXT_MAP_MEMORY_PLACED_EXTENSION_NAME) &&
		    HasExtension(available_extensions, VK_KHR_MAP_MEMORY_2_EXTENSION_NAME)) {
			device_extensions.push_back(VK_KHR_MAP_MEMORY_2_EXTENSION_NAME);
			device_extensions.push_back(VK_EXT_MAP_MEMORY_PLACED_EXTENSION_NAME);
			graphic_ctx.map_memory_placed_ext = true;
		}
		// A checkpoint is recorded before every draw and dispatch to name the work a lost device was
		// running. KYTY_NV_CHECKPOINTS=0 leaves them out (they may keep the GPU from overlapping
		// back-to-back dispatches).
		static const bool checkpoints = [] {
			const char* value = std::getenv("KYTY_NV_CHECKPOINTS");
			return value == nullptr || value[0] != '0';
		}();
		if (checkpoints &&
		    HasExtension(available_extensions, VK_NV_DEVICE_DIAGNOSTIC_CHECKPOINTS_EXTENSION_NAME)) {
			device_extensions.push_back(VK_NV_DEVICE_DIAGNOSTIC_CHECKPOINTS_EXTENSION_NAME);
			graphic_ctx.diagnostic_checkpoints_enabled = true;
		}
		if (HasExtension(available_extensions, VK_EXT_DEVICE_FAULT_EXTENSION_NAME)) {
			device_extensions.push_back(VK_EXT_DEVICE_FAULT_EXTENSION_NAME);
		}
		if (graphic_ctx.address_binding_messenger != nullptr &&
		    HasExtension(available_extensions,
		                 VK_EXT_DEVICE_ADDRESS_BINDING_REPORT_EXTENSION_NAME)) {
			device_extensions.push_back(VK_EXT_DEVICE_ADDRESS_BINDING_REPORT_EXTENSION_NAME);
			graphic_ctx.address_binding_report_enabled = true;
		}
		if (HasExtension(available_extensions, VK_KHR_SHADER_CLOCK_EXTENSION_NAME)) {
			device_extensions.push_back(VK_KHR_SHADER_CLOCK_EXTENSION_NAME);
		}
		// KYTY_PIPE_STATS (diagnostics): the driver's compile statistics per pipeline.
		if (PipelineStats::Requested() &&
		    HasExtension(available_extensions,
		                 VK_KHR_PIPELINE_EXECUTABLE_PROPERTIES_EXTENSION_NAME)) {
			device_extensions.push_back(VK_KHR_PIPELINE_EXECUTABLE_PROPERTIES_EXTENSION_NAME);
		}
		// --profile: the host GPU timeline reads the GPU clock to line it up with Tracy's.
		if (Config::ProfilerEnabled()) {
			for (const auto* extension: {VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME,
			                             VK_EXT_CALIBRATED_TIMESTAMPS_EXTENSION_NAME}) {
				if (HasExtension(available_extensions, extension)) {
					device_extensions.push_back(extension);
					graphic_ctx.calibrated_timestamps_enabled = true;
					break;
				}
			}
		}
		// Under Streamline's interposer (--pssr-upscaler DLSS / DLSS-G) the device is made as Demon's Souls makes it
		// (origin/tj/tirones-gpu vulkanWindow.cpp), which never enables VK_NV_device_diagnostics_config: left out there.
		if (!StreamlineLoaderLoaded() && HasExtension(available_extensions, VK_NV_DEVICE_DIAGNOSTICS_CONFIG_EXTENSION_NAME)) {
			device_extensions.push_back(VK_NV_DEVICE_DIAGNOSTICS_CONFIG_EXTENSION_NAME);
		}
		// Streamline enables VK_NV_low_latency2 (Reflex) whichever plugins it loads, without the present-id extension it
		// requires: the driver then closes the process inside vkCreateDevice (0xC0000005, RTX 5080, wolverine-2.log after
		// "[device] vkCreateDevice: calling"). Demon's Souls' fix, the same: "DLSS super resolution alone too ... the device
		// without present-id closed the emulator as it was made" - VK_KHR_present_id and its presentId feature.
		if (StreamlineLoaderLoaded() && HasExtension(available_extensions, VK_KHR_PRESENT_ID_EXTENSION_NAME) &&
		    !HasExtension(device_extensions, VK_KHR_PRESENT_ID_EXTENSION_NAME)) {
			device_extensions.push_back(VK_KHR_PRESENT_ID_EXTENSION_NAME);
		}
		for (const auto* extension: {VK_EXT_ROBUSTNESS_2_EXTENSION_NAME,
		                             VK_KHR_MAINTENANCE_8_EXTENSION_NAME,
		                             VK_EXT_SHADER_IMAGE_ATOMIC_INT64_EXTENSION_NAME,
		                             VK_EXT_PROVOKING_VERTEX_EXTENSION_NAME,
		                             VK_EXT_MESH_SHADER_EXTENSION_NAME,
		                             VK_KHR_WORKGROUP_MEMORY_EXPLICIT_LAYOUT_EXTENSION_NAME,
		                             VK_EXT_DEPTH_RANGE_UNRESTRICTED_EXTENSION_NAME,
		                             VK_EXT_FRAGMENT_SHADER_INTERLOCK_EXTENSION_NAME,
		                             VK_KHR_FRAGMENT_SHADER_BARYCENTRIC_EXTENSION_NAME}) {
			if (HasExtension(available_extensions, extension)) {
				device_extensions.push_back(extension);
			}
		}
		// v440: KYTY_RT_CALLABLES=<hash,...> (ray-tracing shaders on the ray-tracing pipeline):
		// only when asked for.
		if (const char* rt = std::getenv("KYTY_RT_CALLABLES");
		    rt != nullptr && rt[0] != '\0' && rt[0] != '0' &&
		    HasExtension(available_extensions, VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME) &&
		    HasExtension(available_extensions, VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME) &&
		    HasExtension(available_extensions, VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)) {
			device_extensions.push_back(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME);
			device_extensions.push_back(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME);
			device_extensions.push_back(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);
		}
		// KYTY_RT_NATIVE=1: hardware ray tracing (RT cores) through acceleration structures and
		// ray queries. Fase 1 of the native path: only the device side; with it off nothing changes.
		if (const char* rn = std::getenv("KYTY_RT_NATIVE");
		    rn != nullptr && rn[0] == '1') {
			const bool ok = HasExtension(available_extensions, VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME) &&
			                HasExtension(available_extensions, VK_KHR_RAY_QUERY_EXTENSION_NAME) &&
			                HasExtension(available_extensions, VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);
			if (ok) {
				for (const char* e: {VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
				                     VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME,
				                     VK_KHR_RAY_QUERY_EXTENSION_NAME}) {
					if (!HasExtension(device_extensions, e)) {
						device_extensions.push_back(e);
					}
				}
			}
			std::fprintf(stderr, "[rt-native] extensions acceleration_structure+ray_query: %s\n",
			             ok ? "available, requested" : "not available, emulated BVH kept");
		}
		// v441a: ...with maximal reconvergence (guest wave code after a callable call assumes the
		// lanes are back together). v443g: off unless KYTY_RT_RECONVERGE=1. With it, NVIDIA's driver
		// (RTX 5090 Laptop) left lanes inside a callable without a loop until the device was lost
		// (g443e/g443g); with it off the same traces ran a whole session (g443f).
		if (const char* rc = std::getenv("KYTY_RT_RECONVERGE");
		    rc != nullptr && rc[0] == '1' &&
		    HasExtension(device_extensions, VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME) &&
		    HasExtension(available_extensions, VK_KHR_SHADER_SUBGROUP_UNIFORM_CONTROL_FLOW_EXTENSION_NAME) &&
		    HasExtension(available_extensions, VK_KHR_SHADER_MAXIMAL_RECONVERGENCE_EXTENSION_NAME)) {
			device_extensions.push_back(VK_KHR_SHADER_SUBGROUP_UNIFORM_CONTROL_FLOW_EXTENSION_NAME);
			device_extensions.push_back(VK_KHR_SHADER_MAXIMAL_RECONVERGENCE_EXTENSION_NAME);
		}
		// ...and the callable splits' modules as pipeline libraries (each compiled once).
		if (HasExtension(device_extensions, VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME) &&
		    HasExtension(available_extensions, VK_KHR_PIPELINE_LIBRARY_EXTENSION_NAME) &&
		    !HasExtension(device_extensions, VK_KHR_PIPELINE_LIBRARY_EXTENSION_NAME)) {
			device_extensions.push_back(VK_KHR_PIPELINE_LIBRARY_EXTENSION_NAME);
		}
		// KYTY_GPL=1 (zero-compile plan, graphics pipeline libraries): only when asked for.
		if (const char* gpl = std::getenv("KYTY_GPL");
		    gpl != nullptr && gpl[0] == '1' &&
		    HasExtension(available_extensions, VK_KHR_PIPELINE_LIBRARY_EXTENSION_NAME) &&
		    HasExtension(available_extensions, VK_EXT_GRAPHICS_PIPELINE_LIBRARY_EXTENSION_NAME)) {
			if (!HasExtension(device_extensions, VK_KHR_PIPELINE_LIBRARY_EXTENSION_NAME)) {
				device_extensions.push_back(VK_KHR_PIPELINE_LIBRARY_EXTENSION_NAME);
			}
			device_extensions.push_back(VK_EXT_GRAPHICS_PIPELINE_LIBRARY_EXTENSION_NAME);
			if (HasExtension(available_extensions, VK_EXT_PIPELINE_ROBUSTNESS_EXTENSION_NAME)) {
				device_extensions.push_back(VK_EXT_PIPELINE_ROBUSTNESS_EXTENSION_NAME);
			}
			if (HasExtension(available_extensions, VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME)) {
				device_extensions.push_back(VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME);
			}
		}
		if (HasExtension(available_extensions, VK_EXT_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_EXTENSION_NAME) &&
		    HasExtension(available_extensions, VK_EXT_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_EXTENSION_NAME)) {
			device_extensions.push_back(VK_EXT_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_EXTENSION_NAME);
			device_extensions.push_back(VK_EXT_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_EXTENSION_NAME);
		}
		// The device extensions DLSS asks for (none unless a DLSS model was loaded).
		Dlss::AppendExtensions(device_extensions, available_extensions, true);
		// --pssr-upscaler xess / fsr4: what XeSS and the FSR 4 model ask of the device (nothing otherwise).
		Xess::AddDeviceExtensions(graphic_ctx.instance, graphic_ctx.physical_device, available_extensions,
		                          device_extensions);
		Fsr4::AddDeviceExtensions(available_extensions, device_extensions);
	}

	graphic_ctx.device = VulkanCreateDevice(graphic_ctx, device_extensions, surface);
	if (graphic_ctx.device == nullptr && StreamlineLoaderLoaded()) StreamlineDeviceFallback();
	if (graphic_ctx.device == nullptr) {
		EXIT("Could not create device");
	}
	VULKAN_HPP_DEFAULT_DISPATCHER.init(graphic_ctx.device);
	RingNative::SetGraphics(&graphic_ctx);
	graphic_ctx.device.getQueue(graphic_ctx.queue_family, 0, &graphic_ctx.queue);
	EXIT_IF(graphic_ctx.queue == nullptr);
	// Before the barrier and stale hooks: frame generation's swapchain copies the driver's own pointers,
	// so its command buffers stay out of the hooks' per-command-buffer state.
	Fsr3::FrameGen::Start(graphic_ctx);
	// KYTY_GPU_PROFILE: the innermost hook layer (the sink and merge wrap it), so it sees what the driver gets.
	GpuProfile::Install(static_cast<VkDevice>(graphic_ctx.device),
	                    graphic_ctx.physical_device_properties.limits.timestampPeriod, graphic_ctx.host_query_reset_enabled);
	if (BarrierSkip::Enabled()) {
		// KYTY_BARRIER_SKIP: the sink sees each command first (outermost), so a held guest flush and the
		// dispatch verdicts are read on the call that carries them, before the merge layer coalesces.
		InstallBarrierMerge();
		InstallBarrierSink();
	} else {
		InstallBarrierSink();
		InstallBarrierMerge();
	}
	InstallBarrierStats();
	InstallStaleHooks(graphic_ctx.device);
	// wolv-weave-b (KYTY_WEAVE): the per-thread Vulkan recording (local/vulkan-recording.h), the outermost layer: a
	// worker's recorded calls reach the hooks above only when replayed, on the real command buffer. Without the weave
	// nothing is installed.
	if (Weave::Enabled()) LocalVulkanRecording::Install();
	if (graphic_ctx.queue_count >= 2) {
		graphic_ctx.device.getQueue(graphic_ctx.queue_family, 1, &graphic_ctx.readback_queue);
	}
	if (graphic_ctx.transfer_family != static_cast<uint32_t>(-1)) {
		graphic_ctx.device.getQueue(graphic_ctx.transfer_family, 0, &graphic_ctx.transfer_queue);
	}
	Dlss::Init(graphic_ctx, VULKAN_HPP_DEFAULT_DISPATCHER.vkGetInstanceProcAddr,
	           VULKAN_HPP_DEFAULT_DISPATCHER.vkGetDeviceProcAddr);
	Fsr::Init(graphic_ctx, VULKAN_HPP_DEFAULT_DISPATCHER.vkGetDeviceProcAddr);

	if (!graphic_ctx.CreateAllocator()) {
		EXIT("Could not create Vulkan memory allocator");
	}

	Xess::OnDevice(graphic_ctx.instance, graphic_ctx.physical_device, graphic_ctx.device);
	Dlssg::OnDevice(graphic_ctx);

	render_context = std::make_unique<RenderContext>(graphic_ctx);
	LibKernel::Memory::InstallGpuResources(render_context.get());
	presenter = std::make_unique<Presenter>(*this);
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
	if (!SDL_Vulkan_CreateSurface(window, static_cast<vk::Instance::CType>(graphic_ctx.instance),
	                              nullptr, &native_surface)) {
		EXIT("Could not recreate the Vulkan surface: %s\n", SDL_GetError());
	}
	surface = native_surface;
}

WindowContext::~WindowContext() {
	ShutdownSystemOverlayInput();
	presenter.reset();
	LibKernel::Memory::InstallGpuResources(nullptr);
	render_context.reset();
	Fsr::Shutdown();
	Dlss::Shutdown();
	Xess::Shutdown();
	Fsr4::Shutdown(graphic_ctx);
	Sharpen::Shutdown(graphic_ctx);
	Dlssg::Shutdown(graphic_ctx);

	if (graphic_ctx.device != nullptr) {
		RequireVulkanSuccess(graphic_ctx.device.waitIdle(), "wait for Vulkan device shutdown");
		graphic_ctx.DestroyAllocator();
		graphic_ctx.device.destroy(nullptr);
		graphic_ctx.device = nullptr;
		graphic_ctx.queue  = nullptr;
	}
	if (surface != nullptr) {
		graphic_ctx.instance.destroySurfaceKHR(surface, nullptr);
		surface = nullptr;
	}
	if (graphic_ctx.address_binding_messenger != nullptr) {
		graphic_ctx.instance.destroyDebugUtilsMessengerEXT(graphic_ctx.address_binding_messenger,
		                                                   nullptr);
		graphic_ctx.address_binding_messenger = nullptr;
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
	SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD);
}

} // namespace Libs::Graphics
