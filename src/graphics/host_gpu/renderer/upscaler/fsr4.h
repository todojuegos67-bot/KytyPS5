#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_FSR4_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_FSR4_H_

// AMD FSR 4 super resolution on the PSSR path (--pssr-upscaler fsr4). The model is AMD's source-v07 INT8 / DOT4
// network (MIT, fsr4_shaders/LICENSE-FSR4-v07.txt), precompiled SPIR-V in fsr4_shaders/ next to the emulator (CMake
// copies it there): per preset a pre pass, 12 network passes and a post pass (1080 and 2160 variants), its weights and
// a shader_manifest.json each module is checked against. Our own runtime records the passes, then RCAS. Needs
// shaderIntegerDotProduct, shaderInt8 / shaderInt16 / shaderFloat16 and computeDerivativeGroupLinear: without any of
// them Ready() is false and PSSR scales linearly. Inputs: the PSSR call's color, depth, motion vectors (times
// motion_scale), jitter and exposure.
//
// KYTY_FSR4_PRESET = native | quality | balanced | performance | ultraperf | drs | auto (default: --upscale-quality,
//   else auto = AMD's choice by the ratio).
// KYTY_FSR4_DIR = <dir> : the assets' folder (default fsr4_shaders next to the emulator).
// KYTY_FSR4_SHARPNESS / KYTY_UPSCALE_SHARPNESS = <0..1> : RCAS (default 0.3; 0 off).
// KYTY_FSR4_DEPTH_INVERT = 0 : a reversed depth left as it is (default: flipped for the model).
#include "graphics/guest_gpu/pssr.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/upscaler/dlss.h"

#include <vector>

namespace Libs::Graphics::Fsr4 {

// --trinity --pssr-upscaler fsr4.
[[nodiscard]] bool Wanted();
// Device creation (with Wanted): the compute shader derivatives extension, when the device has it.
void AddDeviceExtensions(const std::vector<vk::ExtensionProperties>& available, std::vector<const char*>& extensions);
// Device creation: the features the model needs, turned on where the device has them (in the caller's structs), and
// the derivatives feature chained before `next`; returns the new head of the chain.
void* ChainDeviceFeatures(vk::PhysicalDevice physical_device, const std::vector<const char*>& extensions,
                          vk::PhysicalDeviceVulkan12Features& features12, vk::PhysicalDeviceVulkan13Features& features13,
                          vk::PhysicalDeviceFeatures& features, void* next);
// The device has what the model needs and the assets match their manifests (checked once, logged).
[[nodiscard]] bool Ready();
[[nodiscard]] float       Sharpness();
[[nodiscard]] const char* Name();

// Inputs and output in GENERAL. false: nothing written (the caller scales linearly).
bool Upscale(GraphicContext& graphics, vk::CommandBuffer command, const Pssr::Request& request, const Dlss::Inputs& inputs,
             bool reset);
void Shutdown(GraphicContext& graphics);

} // namespace Libs::Graphics::Fsr4

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_UPSCALER_FSR4_H_
