#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_XESS_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_XESS_H_

// Intel XeSS super resolution on the PSSR path (--pssr-upscaler xess), through the XeSS SDK's libxess.dll next to the
// emulator (loaded at run time), Vulkan backend: any GPU with DP4a. Its inputs are the PSSR call's (renderPssr.cpp).
// Built with the SDK's headers only when CMake finds them (KYTY_XESS_SDK, default _Build/deps/xess: inc/xess/xess_vk.h);
// without them Ready() is false and PSSR scales linearly.
#include "graphics/guest_gpu/pssr.h"
#include "graphics/host_gpu/renderer/upscaler/dlss.h"
#include "graphics/host_gpu/vulkanCommon.h"

#include <vector>

namespace Libs::Graphics::Xess {

// --trinity --pssr-upscaler xess.
[[nodiscard]] bool Wanted();
// Device creation: the extensions XeSS asks for (VK_EXT_mutable_descriptor_type), when the device has them.
void AddDeviceExtensions(vk::Instance instance, vk::PhysicalDevice physical_device,
                         const std::vector<vk::ExtensionProperties>& available, std::vector<const char*>& extensions);
// Device creation: its features chained before `next`; returns the new head of the chain.
void* ChainDeviceFeatures(const std::vector<const char*>& extensions, void* next);
void  OnDevice(vk::Instance instance, vk::PhysicalDevice physical_device, vk::Device device);
[[nodiscard]] bool Ready();

// Inputs and output in GENERAL (as renderPssr leaves them). false: nothing written (the caller scales linearly).
bool Upscale(vk::CommandBuffer command, const Pssr::Request& request, const Dlss::Inputs& inputs, bool reset);
// Before the device goes (or when another upscaler takes over): destroys the context.
void Shutdown();

} // namespace Libs::Graphics::Xess

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_XESS_H_
