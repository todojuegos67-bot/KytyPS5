#pragma once
#include <atomic>
namespace Weave { inline std::atomic<bool> g_on{true}; inline bool Enabled() noexcept { return g_on.load(std::memory_order_relaxed); } }
