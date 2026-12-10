#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_RTCOST_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_RTCOST_H_

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <mutex>
#include <span>
#include <unordered_set>

// KYTY_RT_COST (on by default; =0 off): what the game's ray tracing costs per frame. The RT passes
// are the dispatches of compute shaders whose SPIR-V has the native BVH intersection
// (image_bvh_intersect_ray -> the "bvh_intersect" function, spirvEmitterBvh.cpp) and the
// ray-tracing pipelines of callable splits. For them only: the GPU thread's recording time
// (DispatchDirectRecord, CPU) and a timestamp pair around the dispatch/trace (GPU, read back
// without waiting). Every 5 s: "[rt-cost]" with per-frame averages and the costliest RT shaders.
// Nothing is added to any other dispatch.
namespace Libs::Graphics::RtCost {

inline bool Enabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_RT_COST");
		return value == nullptr || value[0] != '0';
	}();
	return enabled;
}

// Running totals (never reset) for the port's live profiler panel (F10 in Wolverine).
inline std::atomic<uint64_t> g_total_cpu_ns {0}, g_total_gpu_ns {0}, g_total_passes {0};

namespace Detail {
inline std::mutex                   g_bvh_mutex;
inline std::unordered_set<uint64_t> g_bvh_hashes;
} // namespace Detail

// Called where a program's SPIR-V is made into a module (fresh or from the disk cache).
inline void NoteSpirv(uint64_t shader_hash, std::span<const uint32_t> spirv) {
	if (!Enabled() || spirv.empty()) {
		return;
	}
	static constexpr char Name[] = "bvh_intersect";
	const auto*           bytes  = reinterpret_cast<const char*>(spirv.data());
	const size_t          size   = spirv.size() * sizeof(uint32_t);
	const size_t          length = sizeof(Name) - 1u;
	for (size_t i = 0; i + length <= size; i += 4u) { // OpName strings start on a word
		if (std::memcmp(bytes + i, Name, length) == 0) {
			std::lock_guard lock(Detail::g_bvh_mutex);
			Detail::g_bvh_hashes.insert(shader_hash);
			return;
		}
	}
}

inline bool UsesBvh(uint64_t shader_hash) {
	std::lock_guard lock(Detail::g_bvh_mutex);
	return Detail::g_bvh_hashes.contains(shader_hash);
}

} // namespace Libs::Graphics::RtCost

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_RTCOST_H_
