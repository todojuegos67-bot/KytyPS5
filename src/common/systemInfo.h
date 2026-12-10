#ifndef KYTY_COMMON_SYSTEM_INFO_H_
#define KYTY_COMMON_SYSTEM_INFO_H_

#include <cstdint>
#include <string>

namespace Common {

struct SystemInfo {
	std::string ProcessorName;
};

[[nodiscard]] SystemInfo GetSystemInfo();

// [mem-census]: the process's RAM (private bytes, working set, page faults per second since the last
// call), the system's commit and load, whether memory is under pressure, and the video memory DXGI
// says this process uses (local and non-local, against their budgets). Empty off Windows.
[[nodiscard]] std::string DescribeProcessMemory();
// [ram-census]: the process's committed memory by kind (VirtualQuery walk; call off the render thread).
// guest_lo/guest_hi: the guest's reserved range; private there is guest memory, outside it the emulator's.
[[nodiscard]] std::string DescribeHostRam(uint64_t guest_lo, uint64_t guest_hi);

// [ram-owners] ledger: who owns the big private allocations the census finds.
// RamNoteDeviceMemory: every live VkDeviceMemory (VMA callbacks), by heap (device_local or not); the
// census pairs an untagged private allocation with a device memory object of the same size (64 KB
// granularity, up to 2 MB of driver rounding) = the driver's system-memory echo of that object.
// RamNoteRange: a pointer the emulator holds (a mapped VMA allocation), tagged with what it is.
void RamNoteDeviceMemory(uint64_t handle, uint64_t size, bool device_local, bool alive);
void RamNoteRange(const void* ptr, uint64_t size, const char* tag, bool alive);

} // namespace Common

#endif /* KYTY_COMMON_SYSTEM_INFO_H_ */
