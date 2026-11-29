#pragma once
// (cmd-mem) How many Vulkan command pools / command buffers the emulator holds, for the "[ram-commit]" line: the driver
// keeps each command buffer's memory (write-combined system memory on NVIDIA) at its peak size across resets without
// RELEASE_RESOURCES, outside VMA. Log 20261129-185006-530: ~10 GB of the emulator's commit in 64 MiB PAGE_READWRITE|
// PAGE_WRITECOMBINE blocks out of RAM, not in VMA (host-visible 432-464 MiB, plain 140 MiB). Counts only, no change.
#include <atomic>
#include <cstdint>

namespace CmdMem {
inline std::atomic<int64_t> g_pools {0}, g_buffers {0}, g_main_buffers {0};
} // namespace CmdMem
