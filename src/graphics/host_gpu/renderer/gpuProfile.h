#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_GPUPROFILE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_GPUPROFILE_H_

#include <cstdint>
#include <cstdlib>

// KYTY_GPU_PROFILE=1 (off by default): GPU time by pass, by shader and by barrier bubble, from
// timestamps around every group of draws/dispatches/emulator ops (gpuProfileCore.h for the split).
// Every 5 s:
//   [gpu-profile] ... GPU busy X ms/f = work W + emulator ops O + bubbles B + cmdbuf tails T (check)
//   [gpu-profile] passes: <pass>=ms(groups/f) ...            (top 20)
//   [gpu-profile] shaders: <ps|cs|replay|op>:<hash>=ms(groups/f) ...   (top 30)
//   [gpu-profile] bubbles: <kind>@<file:line>=ms(n/f) ...     (top 20)
// The hooks are the innermost layer of the dispatch table (under barrier sink/merge), so they see
// the commands exactly as the driver gets them. Measuring changes the timing a little: a
// BOTTOM_OF_PIPE stamp after each group waits for it to drain (consecutive groups no longer overlap).
// Off: Enabled() is a static bool, nothing is installed and nothing else changes.
namespace Libs::Graphics::GpuProfile {

inline bool Enabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_GPU_PROFILE");
		return value != nullptr && value[0] == '1';
	}();
	return enabled;
}

struct Label {
	uint64_t pass   = 0; // PassCost marker key (0: none)
	uint64_t shader = 0; // PassCost::Key style: kind << 61 | hash (0: none)
};

// The GPU thread, while it prepares a draw/dispatch (PassCost::CpuScope): the label of the work it
// records now. CommandRecorder carries it to the recording thread (SetCommandLabel).
void  SetNextLabel(const Label& label) noexcept;
Label NextLabel() noexcept;
void  SetCommandLabel(const Label& label) noexcept;

// vulkanWindow.cpp, after the dispatcher is initialised and before every other hook layer.
void Install(void* device, float timestamp_period_ns, bool host_query_reset);

} // namespace Libs::Graphics::GpuProfile

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_GPUPROFILE_H_
