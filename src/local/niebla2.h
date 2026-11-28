#pragma once
// KYTY_NIEBLA_FIX2 (default 0; =1 or KYTY_TECHO=1: the [niebla2] line, only measures, changes nothing).
// The fog's froxel volumes (eboot FUN_009168e0 -> FUN_008ffed0(w,h,72,..,fmt 1) "kRTT_FogScatter0/1/Raymarch", slots
// 0x28/0x29/0x2a; sizes from FUN_009954e0: (W+11)/12 x (H+11)/12 x 72, dispatch (n+7)>>3 groups of 8): at a 3D of
// 1280x720 107x60x72, 14x8x9 groups = 112 threads in X for 107 texels (5 threads past the edge) and 64 for 60 in Y
// (4 past). On the PS5 an image store past the edge is dropped by the hardware; on Vulkan only with robustImageAccess
// and only if the host image has the guest's width. The line says per 5 s: guest dims, host image dims, format,
// groups x threads, threads past the edge in X/Y/Z, and whether the device drops them (robustImageAccess).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

namespace Kyty::Niebla2 {
inline int Mode() {
	static const int mode = [] {
		const char* e = std::getenv("KYTY_NIEBLA_FIX2");
		const char* t = std::getenv("KYTY_TECHO");
		if (e != nullptr && std::strcmp(e, "0") != 0) return 1;
		return (t != nullptr && std::strcmp(t, "1") == 0) ? 1 : 0;
	}();
	return mode;
}
inline std::atomic<int> g_robust_image {-1}; // set by vulkanWindow.cpp (features13.robustImageAccess)

// The dispatch being prepared (renderCompute.cpp sets it right before its bindings are resolved).
struct Dispatch {
	uint32_t groups[3] {};
	uint32_t threads[3] {};
	bool     valid = false;
};
inline thread_local Dispatch t_dispatch {};
inline void NoteDispatch(uint32_t gx, uint32_t gy, uint32_t gz, uint32_t tx, uint32_t ty, uint32_t tz) {
	if (Mode() == 0) return;
	t_dispatch = {{gx, gy, gz}, {tx, ty, tz}, true};
}
inline void EndDispatch() { t_dispatch.valid = false; }

// One bound volume of the fog (depth 72) in a compute dispatch.
inline void NoteVolume(uint32_t gw, uint32_t gh, uint32_t gd, uint32_t hw, uint32_t hh, uint32_t hd, uint32_t format,
                       bool storage) {
	if (Mode() == 0 || gd != 72) return;
	static std::mutex m;
	static uint64_t   binds = 0, stores = 0, past_x = 0, past_y = 0, past_z = 0, host_wider = 0;
	static uint32_t   last[8] {};
	static auto       next = std::chrono::steady_clock::now() + std::chrono::seconds(5);
	std::lock_guard   lock(m);
	binds++;
	if (storage && t_dispatch.valid) {
		stores++;
		const uint64_t tx = uint64_t(t_dispatch.groups[0]) * t_dispatch.threads[0];
		const uint64_t ty = uint64_t(t_dispatch.groups[1]) * t_dispatch.threads[1];
		const uint64_t tz = uint64_t(t_dispatch.groups[2]) * t_dispatch.threads[2];
		if (tx > gw) past_x += (tx - gw) * ty * tz;
		if (ty > gh) past_y += (ty - gh) * tx * tz;
		if (tz > gd) past_z += (tz - gd) * tx * ty;
		last[0] = t_dispatch.groups[0]; last[1] = t_dispatch.groups[1]; last[2] = t_dispatch.groups[2];
		last[3] = t_dispatch.threads[0]; last[4] = t_dispatch.threads[1]; last[5] = t_dispatch.threads[2];
	}
	if (hw != gw || hh != gh || hd != gd) host_wider++;
	const auto now = std::chrono::steady_clock::now();
	if (now < next) return;
	next = now + std::chrono::seconds(5);
	std::printf("[niebla2] volumen guest %ux%ux%u host %ux%ux%u formato %u; enlaces %llu (escritura %llu); grupos "
	            "%ux%ux%u x hilos %ux%ux%u; hilos fuera de rango X %llu Y %llu Z %llu; host distinto del guest %llu; "
	            "robustImageAccess %d (1: el dispositivo descarta esas escrituras como la PS5)\n",
	            gw, gh, gd, hw, hh, hd, format, (unsigned long long)binds, (unsigned long long)stores, last[0], last[1],
	            last[2], last[3], last[4], last[5], (unsigned long long)past_x, (unsigned long long)past_y,
	            (unsigned long long)past_z, (unsigned long long)host_wider, g_robust_image.load());
	std::fflush(stdout);
	binds = stores = past_x = past_y = past_z = host_wider = 0;
}
} // namespace Kyty::Niebla2
