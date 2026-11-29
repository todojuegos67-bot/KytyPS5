#pragma once
// (pipe-commit) Counters of vma.cpp's vkCreate*Pipelines / vkDestroyPipeline wrappers (KYTY_MEMORY_TAGS=1), printed in
// "[ram-commit]": live pipelines, calls, time inside and the emulator's private commit that grew during them.
#include <atomic>
#include <cstdint>
namespace PipeCommit {
inline std::atomic<bool>     g_on {false};
inline std::atomic<int64_t>  g_live {0};
inline std::atomic<uint64_t> g_calls {0}, g_us {0}, g_grown {0}, g_destroyed {0}, g_freed {0};
} // namespace PipeCommit
