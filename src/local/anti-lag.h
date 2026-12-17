#ifndef EMULATOR_SRC_LOCAL_ANTI_LAG_H_
#define EMULATOR_SRC_LOCAL_ANTI_LAG_H_
// AMD Anti-Lag (VK_AMD_anti_lag: AMD's driver, or Mesa's VK_LAYER_MESA_anti_lag on RADV), with KYTY_LOW_LATENCY=1 and
// KYTY_ANTI_LAG=1. The driver delays the start of a frame, its input, so that the frame reaches the
// display with less waiting in between. The input mark is the guest flip on the GPU thread (KYTY_ANTI_LAG_INPUT=pad: the
// guest's first pad read after a flip), the present mark the present of the frame that flip made.
// Mesa's layer (26.2) breaks a vkQueueSubmit with timeline values once it adds its timestamps (after the first input
// mark), so the emulator's submissions go through QueueSubmit below. KYTY_LOW_LATENCY=1 alone keeps the one-frame flip
// queue (videoOut.cpp), on any GPU.
#include "graphics/host_gpu/vulkanCommon.h"

#include <cstdint>
#include <vector>

namespace Libs::Graphics::AntiLag {

// KYTY_LOW_LATENCY=1 and KYTY_ANTI_LAG=1.
[[nodiscard]] bool Requested();
// Before the Vulkan instance: Mesa's layer is an implicit one that an environment variable turns on.
void BeforeInstance();
// The device extension, when the GPU (or the layer) offers it.
void AddDeviceExtension(const std::vector<vk::ExtensionProperties>& available, std::vector<const char*>& extensions);
// Device creation: its feature chained into `create_info` (`storage` keeps it alive until the device is made).
void ChainFeature(vk::PhysicalDevice physical_device, const std::vector<const char*>& extensions,
                  vk::DeviceCreateInfo& create_info, VkPhysicalDeviceAntiLagFeaturesAMD& storage);
void OnDevice(vk::Device device);
[[nodiscard]] bool Enabled();

// A guest thread reads the pad (the input mark of a new frame after a flip; the driver may sleep here).
void Input();
// GPU thread, at a guest flip: the frame that flip shows (0: none marked).
[[nodiscard]] uint64_t Flip();
// Present thread, before the present of the frame Flip numbered.
void Present(uint64_t frame);

// The emulator's queue submissions (one VkSubmitInfo, its timeline values chained): `submit`, or `submit2` while
// Anti-Lag is on. Mesa's layer (26.2, anti_lag_QueueSubmit) appends its own timeline semaphore to a vkQueueSubmit's
// signals but copies the chained VkTimelineSemaphoreSubmitInfo values one slot too far (to &semaphore_values[1]): the
// emulator's timeline was signaled with 0 and the layer's with the emulator's tick, the waits on that tick never
// finished and the device was lost (deferred vkQueueSubmit -4 a few frames after the first input mark). Its
// vkQueueSubmit2 path appends a whole VkSemaphoreSubmitInfo.
[[nodiscard]] VkResult QueueSubmit(VkQueue queue, const VkSubmitInfo& info, PFN_vkQueueSubmit submit,
                                   PFN_vkQueueSubmit2 submit2);

// (Traído de todojuegos67-bot/kytyps5, GPL-2) Our port's pacing at the controller read, fed by videoOut at each released
// guest flip: `cap_ms` the frame's configured flip limit (0: none: a menu, movie, cinematic, unlocked frame), `pending`
// the flips still queued behind it.
//  KYTY_PAD_LATE_MS=L: the read waits until L ms before its frame's flip slot (under a 20-45 ms limit only).
//  KYTY_FLIP_QUEUE_LIMIT=1 (KYTY_LOWLAT_PACE_BEFORE_INPUT not 0): the read waits until no older flip is queued (under a
//  limit), before the sample, not after.
//  KYTY_LATENCY=1: [lat] once a second, the first controller read of a frame -> the present of that frame.
void OnFlipReleased(double cap_ms, int pending);
// (fork-weave-souls) KYTY_PAD_LATE_MS: each flip the game reserves (videoOut FlipQueue::Reserve), so the read of a frame is
// placed against its own slot, once per frame (our port's frame index).
void OnFlipReserved();
// ([modo-fijo]) The pad-late sleeps (count, total ms in `ms`) since the last call.
uint32_t TakePadLateSleeps(double& ms);
[[nodiscard]] bool LatencyOn();

// (Traído de todojuegos67-bot/kytyps5, GPL-2) NVIDIA Reflex propio, sin DLSS-G: KYTY_REFLEX=1 (On) o 2 (Boost), apagado por
// defecto. VK_NV_low_latency2 + VK_KHR_present_id, solo si el dispositivo ofrece ambas y la característica presentId; el
// swapchain del fork se crea con VkSwapchainLatencyCreateInfoNV y vkSetLatencySleepModeNV; vkLatencySleepNV en la primera
// lectura del mando tras un flip (hilo del juego, espera como mucho 50 ms), marcadores SIMULATION_START / INPUT_SAMPLE
// ahí, SIMULATION_END / RENDERSUBMIT_START en el flip, RENDERSUBMIT_END / PRESENT_START / PRESENT_END alrededor del
// present, cuyo VkPresentIdKHR es el número del fotograma. Con la FG de FSR: en su swapchain real solo si la DLL parcheada
// da kytyFfxGetRealSwapchainVK (si no, apagado para ese swapchain). Nunca con Streamline haciendo DLSS / DLSS-G (manda
// su Reflex). Cualquier fallo: se apaga solo y lo dice ([reflex] en el log).
[[nodiscard]] bool ReflexRequested();
void ReflexAddDeviceExtensions(vk::PhysicalDevice physical_device, const std::vector<vk::ExtensionProperties>& available,
                               std::vector<const char*>& extensions);
[[nodiscard]] bool ReflexActive();
// Swapchain creation: VkSwapchainLatencyCreateInfoNV chained before `next` (`fsr`: the FSR frame generation one).
[[nodiscard]] void* ReflexChainSwapchain(void* next, bool fsr);
// The swapchain just made (sleep mode set) or about to be destroyed (VK_NULL_HANDLE).
void ReflexOnSwapchain(VkSwapchainKHR swapchain, bool fsr);
// The present's VkPresentIdKHR for the frame Flip numbered (0: none; strictly increasing), and its PRESENT_END.
[[nodiscard]] uint64_t ReflexPresentId(uint64_t frame);
void                   ReflexAfterPresent(uint64_t frame);

} // namespace Libs::Graphics::AntiLag

#endif // EMULATOR_SRC_LOCAL_ANTI_LAG_H_
