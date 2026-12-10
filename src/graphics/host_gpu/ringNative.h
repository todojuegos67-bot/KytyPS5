#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RINGNATIVE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RINGNATIVE_H_

#include "common/common.h"

#include <cstdint>

// KYTY_WOLV_RING_NATIVE (Wolverine; 1 = on by default, 0 = off): the game's per-frame GPU memory
// (Ghidra: the ring allocator FUN_03f0aac0 - head [0], GPU tail [1] read through vtable+0x38,
// capacity [2], 48-bit base at +0x20; it waits for the GPU in FUN_03f0a8c0 when full - and the
// linear allocator FUN_03f103e0 (_DAT_0be80080) carve it) lives at guest 0x12c0000000 (~70 MB):
// [fault-pcs] medir-avisos: ~80 % of all write faults (game+3dc951d skinning matrices,
// 3ee18a1, 3d46c30, 3f10583, memcpy 1000f4xx).
// Native: the guest mapping of that range is device-local, host-visible, coherent Vulkan memory
// (resizable BAR) placed at its guest address (VK_EXT_map_memory_placed). The game's stores go
// straight to video memory; the GPU reads it in place through one buffer bound to that memory.
// Nothing protects, watches, uploads or copies the range (no page tracker, no write faults).
// Ordering is the console's: the game writes, then submits; it reuses a part of the ring only
// after the GPU tail (its label) passed it.
// Without the extension, a device-local host-visible coherent type, or if the driver refuses the
// placement, the mapping stays a normal view (as before) and [ring-native] says why.
// KYTY_WOLV_RING_NATIVE_RANGE=<hex begin>-<hex end> (default 12c0000000-12c8000000): a guest mapping
// that lies inside it goes native.
// (Before: importing this range as host memory - KYTY_HOST_ZONE_RANGES - cut its faults but the GPU
// then read it over PCIe: 29.8 -> 21.6 fps. Here the bytes are in video memory.)
namespace Libs::Graphics {

struct GraphicContext;

namespace RingNative {

[[nodiscard]] bool Enabled() noexcept;
// Inside the configured range.
[[nodiscard]] bool Wanted(uint64_t vaddr, uint64_t size) noexcept;
// Called once the Vulkan device exists (VK_EXT_map_memory_placed state already in `graphics`).
void SetGraphics(GraphicContext* graphics) noexcept;

// [vaddr, +size) is a Windows placeholder of exactly that size. On success it holds placed video
// memory with the bytes `init` (size bytes, may be null = zero) and the function returns true; on
// failure the placeholder is back as it was.
bool MapPlaced(uint64_t vaddr, uint64_t size, const uint8_t* init) noexcept;
// The placed mapping at exactly [vaddr, +size) goes; its bytes are copied to `out` (size bytes, may
// be null) first and the range is a placeholder again. The memory is kept until the GPU is done
// (it is freed at the next placement or at exit).
bool UnmapPlaced(uint64_t vaddr, uint64_t size, uint8_t* out) noexcept;

struct Placement {
	uint64_t vaddr      = 0;
	uint64_t size       = 0;
	void*    memory     = nullptr; // VkDeviceMemory
	uint64_t generation = 0;
};
// The live placement holding [vaddr, +size), if any.
bool Find(uint64_t vaddr, uint64_t size, Placement* out) noexcept;
// Changes with every placement / unmap (the buffer cache refreshes its zones).
[[nodiscard]] uint64_t Generation() noexcept;

// GPU thread, once per frame: [ring-native] every 5 s.
void Report() noexcept;

} // namespace RingNative
} // namespace Libs::Graphics

#endif
