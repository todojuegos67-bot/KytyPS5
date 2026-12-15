#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_REGIONDEFINITIONS_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_REGIONDEFINITIONS_H_

#include "common/bitArray.h"
#include "common/common.h"
#include "kernel/memory.h"

#include <atomic>
#include <compare>

namespace Libs::Graphics {

constexpr uint64_t TRACKER_PAGE_SIZE    = 4ull * 1024ull;
constexpr uint64_t TRACKER_REGION_SIZE  = 4ull * 1024ull * 1024ull;
constexpr uint64_t TRACKER_ADDRESS_SIZE = 1ull << 44u;
constexpr uint64_t LOWER_ADDRESS_SIZE   = 1ull << 40u;
constexpr size_t   TRACKER_REGION_PAGES = TRACKER_REGION_SIZE / TRACKER_PAGE_SIZE;

struct GuestRange {
	uint64_t address = 0;
	uint64_t size    = 0;

	[[nodiscard]] constexpr bool Empty() const noexcept { return address == 0 && size == 0; }
	[[nodiscard]] constexpr bool Valid() const noexcept {
		if (address == 0 || size == 0) return false;
		if (address < LOWER_ADDRESS_SIZE) return size <= LOWER_ADDRESS_SIZE - address;
		constexpr auto base = LibKernel::Memory::kExtendedMemoryBase;
		constexpr auto length = LibKernel::Memory::kExtendedMemorySize;
		return address >= base && address - base < length && size <= length - (address - base);
	}
	[[nodiscard]] constexpr bool     ValidOrEmpty() const noexcept { return Empty() || Valid(); }
	[[nodiscard]] constexpr uint64_t End() const noexcept { return address + size; }
	auto                             operator<=>(const GuestRange&) const = default;
};

enum class DirtySource { Cpu, Gpu };
using RegionBits = Common::BitArray<TRACKER_REGION_PAGES>;

// Page-protection calls of the tracker (VirtualProtect on Windows), for the [hot-pages] line.
inline std::atomic<uint64_t> g_tracker_protect_calls {0};

// KYTY_PROTECT_REPEAT_GRANULE_KB ([protect-origen], RenderContext::HandleFault): CPU write faults
// handled with one page, faults widened to the whole granule because the granule already faulted
// in an earlier frame (a buffer the game rewrites every frame), and the extra pages those widened
// faults made writable at once (each one a fault and a host call less if the game writes it).
inline std::atomic<uint64_t> g_fault_single {0};
inline std::atomic<uint64_t> g_fault_widened {0};
inline std::atomic<uint64_t> g_fault_widened_pages {0};
// [protect-origen] write faults by region: the game's per-frame ring (KYTY_WOLV_RING_NATIVE_RANGE),
// a granule widened by the repeat check, anything else.
inline std::atomic<uint64_t> g_fault_ring {0};
inline std::atomic<uint64_t> g_fault_repeat {0};
inline std::atomic<uint64_t> g_fault_other {0};
static_assert(sizeof(RegionBits) == TRACKER_REGION_PAGES / 8);

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_REGIONDEFINITIONS_H_
