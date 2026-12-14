#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_MASTERSEMAPHORE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_MASTERSEMAPHORE_H_

#include "common/common.h"
#include "graphics/host_gpu/vulkanCommon.h"

#include <atomic>

namespace Libs::Graphics {

struct GraphicContext;

// KYTY_MT tranche B4b-2 step 1 (docs/WOLV-MT-PLAN.md section 13): ticks reserved per slice. A
// worker recorder fences with a pending tick (Base and up, one per slice, Reserve) that no GPU
// completion reaches; when its owner submits it in order (CommandScheduler::SubmitRecorded) the real
// tick is published here (Publish) and every IsFree / Wait / WaitFor resolves the pending value to
// it. A value below Base is a real tick and is returned as it is: with KYTY_MT off no pending tick
// exists, so every check is the old one (one unlikely compare).
namespace PendingTicks {
inline constexpr uint64_t Base = uint64_t {1} << 62u;
inline constexpr size_t   Ring = 4096; // slices in flight at most; an overwritten entry is long submitted
struct Entry {
	std::atomic<uint64_t> pending {0};
	std::atomic<uint64_t> real {0};
};
inline Entry                 g_ring[Ring];
inline std::atomic<uint64_t> g_next {0};
inline std::atomic<uint64_t> g_published {0}, g_resolved {0}, g_unresolved_waits {0};
[[nodiscard]] inline uint64_t Reserve() noexcept {
	return Base + g_next.fetch_add(1, std::memory_order_relaxed) + 1;
}
inline void Publish(uint64_t pending, uint64_t real) noexcept {
	auto& e = g_ring[(pending - Base) % Ring];
	e.pending.store(0, std::memory_order_release);
	e.real.store(real, std::memory_order_release);
	e.pending.store(pending, std::memory_order_release);
	g_published.fetch_add(1, std::memory_order_relaxed);
}
// The real tick of a pending one; the pending value itself while not submitted (never free);
// 1 (free) when its entry was reused by a later slice (submitted long ago).
[[nodiscard]] inline uint64_t Resolve(uint64_t tick) noexcept {
	if (tick < Base) [[likely]] {
		return tick;
	}
	auto&          e  = g_ring[(tick - Base) % Ring];
	const uint64_t p1 = e.pending.load(std::memory_order_acquire);
	const uint64_t r  = e.real.load(std::memory_order_acquire);
	const uint64_t p2 = e.pending.load(std::memory_order_acquire);
	if (p1 == tick && p2 == tick) {
		g_resolved.fetch_add(1, std::memory_order_relaxed);
		return r;
	}
	if (p1 > tick && p2 > tick) {
		return 1;
	}
	return tick;
}
} // namespace PendingTicks

class MasterSemaphore {
public:
	explicit MasterSemaphore(GraphicContext& graphics);
	~MasterSemaphore();
	KYTY_CLASS_NO_COPY(MasterSemaphore);

	[[nodiscard]] uint64_t CurrentTick() const noexcept {
		return m_current_tick.load(std::memory_order_acquire);
	}
	[[nodiscard]] uint64_t KnownGpuTick() const noexcept {
		return m_gpu_tick.load(std::memory_order_acquire);
	}
	[[nodiscard]] bool     IsFree(uint64_t tick) const noexcept {
		if (tick >= PendingTicks::Base) [[unlikely]] {
			tick = PendingTicks::Resolve(tick); // (unsubmitted: stays >= Base, never free)
		}
		return KnownGpuTick() >= tick;
	}
	[[nodiscard]] uint64_t NextTick() noexcept {
		return m_current_tick.fetch_add(1, std::memory_order_release);
	}
	[[nodiscard]] vk::Semaphore Handle() const noexcept { return m_semaphore; }

	// (KYTY_MT) A real tick as it is; a pending one once its slice is submitted (waits until then).
	[[nodiscard]] static uint64_t ResolveForWait(uint64_t tick);

	void Refresh();
	void Wait(uint64_t tick);
	// Waits at most timeout_ns for the GPU to reach tick; true when it has.
	bool WaitFor(uint64_t tick, uint64_t timeout_ns);

private:
	GraphicContext&       m_graphics;
	vk::Semaphore         m_semaphore = nullptr;
	std::atomic<uint64_t> m_gpu_tick {0};
	std::atomic<uint64_t> m_current_tick {1};
};

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_MASTERSEMAPHORE_H_
