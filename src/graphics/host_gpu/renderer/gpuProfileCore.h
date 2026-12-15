#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_GPUPROFILECORE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_GPUPROFILECORE_H_

// KYTY_GPU_PROFILE (gpuProfile.h): how the GPU time of a command buffer is split, without the
// Vulkan side, so that tools/wolverine/gpu_profile_sim.cpp can check it with simulated timestamps.
//
// A command buffer has a start stamp B (TOP_OF_PIPE after vkBeginCommandBuffer), an end stamp Z
// (BOTTOM_OF_PIPE before vkEndCommandBuffer) and a list of items in recording order: a group of
// draws/dispatches/emulator ops with one label, opened by a TOP_OF_PIPE stamp S and closed by a
// BOTTOM_OF_PIPE stamp E. Between two items there is a gap (the barriers, render pass begins and
// binds recorded in between): its reason is the item's `gap`.
//
// Sweep walks the items with a cursor that only moves forward, starting at max(B, end of the
// previous command buffer). Each piece of time is given once:
//   gap  = [cursor, S) -> bubbles[gap]   (the GPU had finished everything before and had not
//                                         started this item: barrier/drain/ramp/render pass load)
//   work = [cursor, E) -> work[label]    (E is BOTTOM_OF_PIPE: everything before it is done)
//   tail = [cursor, Z) -> tail           (after the last item: stores, end-of-buffer barriers)
// so work + bubbles + tail == Z - max(B, previous end), the command buffer's share of the union
// of all command buffers ("GPU busy" in [gpu-time]); overlap with the previous command buffer and
// stamps out of order (an S before the previous E: the item overlapped the one before) are
// clamped away, never counted twice. All values are timestamp ticks.

#include <algorithm>
#include <cstdint>
#include <vector>

namespace Libs::Graphics::GpuProfile {

struct Item {
	uint64_t s     = 0; // TOP_OF_PIPE before the first command of the group
	uint64_t e     = 0; // BOTTOM_OF_PIPE after the last command of the group
	uint32_t label = 0; // index of the (pass, shader) label
	uint32_t gap   = 0; // reason of the gap before it (barrier site, render pass begin, none)
};

struct Trace {
	uint64_t          begin = 0, end = 0; // B and Z
	std::vector<Item> items;
};

struct SweepResult {
	uint64_t busy = 0; // ticks this command buffer adds to the union
	uint64_t idle = 0; // ticks between the previous end and B (the GPU had nothing queued)
	uint64_t tail = 0;
};

// on_work(label, ticks), on_gap(gap, ticks): called only with ticks > 0.
// last_end: the end of the union so far (0: none yet); updated.
template <typename OnWork, typename OnGap>
SweepResult Sweep(const Trace& t, uint64_t& last_end, OnWork&& on_work, OnGap&& on_gap) {
	SweepResult r;
	if (t.end <= t.begin) return r;
	if (last_end != 0 && t.begin > last_end) r.idle = t.begin - last_end;
	const uint64_t start = std::max(t.begin, last_end);
	if (t.end <= start) return r; // inside the previous command buffers' time: nothing new
	uint64_t cursor = start;
	for (const auto& it: t.items) {
		const uint64_t s = std::min(it.s, t.end);
		const uint64_t e = std::min(it.e, t.end);
		if (s > cursor) {
			on_gap(it.gap, s - cursor);
			cursor = s;
		}
		if (e > cursor) {
			on_work(it.label, e - cursor);
			cursor = e;
		}
	}
	r.tail = t.end - cursor;
	r.busy = t.end - start;
	last_end = t.end;
	return r;
}

} // namespace Libs::Graphics::GpuProfile

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_GPUPROFILECORE_H_
