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

} // namespace Common

#endif /* KYTY_COMMON_SYSTEM_INFO_H_ */
