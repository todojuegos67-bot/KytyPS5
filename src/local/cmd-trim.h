#pragma once
// (cmd-trim) KYTY_CMD_TRIM: the driver memory a speculation result's command pool keeps (NVIDIA: write-combined system
// memory, outside VMA, kept at the buffers' peak across resets). 0 (default) off; 1 on; 2 A/B by the 5 s window
// (odd windows B = on), counted in the "[ram-commit]" line.
// On: when a retired result is taken again for a translation (Speculation::Translate, on the thread that will record
// with it, before anything is recorded) and its pool was not released in the last 5 s, vkResetCommandPool(
// RELEASE_RESOURCES), only if every buffer of the pool is free: none open (open == SIZE_MAX), none recorded and not
// submitted (no UINT64_MAX tick, recorded empty), each submitted one's tick done on the GPU (IsFree; pending ticks
// never are), and the recording stream of this thread drained (LocalVulkanRecording::Drain: its deferred replays and
// discard resets into those buffers done) when the result was the GPU thread's and we are on it; a result last used on
// another kind of thread is left alone. A result in `free` is retired before every translation going on began (the
// Horizon check): no other thread holds it.
// (Destroying results over a cap is not done: a retired Result still owns ring/pending state released through
// ResolvePending, and freeing it outside the shutdown path is not proven safe.)
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>

namespace CmdTrim {

inline int Mode() {
	static const int m = [] {
		const char* v = std::getenv("KYTY_CMD_TRIM");
		const int   x = v != nullptr ? std::atoi(v) : 0;
		return x == 1 || x == 2 ? x : 0;
	}();
	return m;
}
inline uint64_t NowMs() {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}
inline bool WindowB() { return ((NowMs() / 5000) & 1u) != 0; }
inline bool On() {
	const int m = Mode();
	return m == 1 || (m == 2 && WindowB());
}
constexpr uint64_t EveryMs  = 5000;
inline std::atomic<uint64_t> g_trims {0}, g_skipped {0};

} // namespace CmdTrim
