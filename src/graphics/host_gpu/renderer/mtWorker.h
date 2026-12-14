#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_MTWORKER_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_MTWORKER_H_

// KYTY_MT tranche B3 (docs/WOLV-MT-PLAN.md): per-worker state. A translation worker thread sets
// t_index (0 .. Count()-1) for its life; then RenderContext::GetRenderExecutor and the pipeline
// cache's program lookups use that worker's own executor and program cache (made at start-up,
// KYTY_MT=3 with KYTY_MT_THREADS=N). Every other thread has t_index -1 and uses the shared ones,
// as always. With KYTY_MT_THREADS unset nothing is made.

#include <algorithm>
#include <cstdlib>

namespace Libs::Graphics::MtWorker {

inline thread_local int t_index = -1;

[[nodiscard]] inline int Count() noexcept {
	static const int count = [] {
		const char* mt = std::getenv("KYTY_MT");
		const char* n  = std::getenv("KYTY_MT_THREADS");
		if (mt == nullptr || mt[0] < '3' || mt[0] > '9' || n == nullptr) {
			return 0;
		}
		return std::clamp(std::atoi(n), 0, 16);
	}();
	return count;
}

[[nodiscard]] inline int Index() noexcept {
	return t_index;
}

} // namespace Libs::Graphics::MtWorker

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_MTWORKER_H_
