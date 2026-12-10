#ifndef KYTY_COMMON_SYSTEM_INFO_H_
#define KYTY_COMMON_SYSTEM_INFO_H_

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

} // namespace Common

#endif /* KYTY_COMMON_SYSTEM_INFO_H_ */
