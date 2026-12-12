#ifndef EMULATOR_SRC_COMMON_PORTHOOKS_H_
#define EMULATOR_SRC_COMMON_PORTHOOKS_H_

// A PC port's in-game overlay (-DKYTY_WOLV_PORT=ON, src/port-wolv): its options menu and its own shader
// progress panel, drawn by the system overlay. Null in the plain emulator: nothing changes for it.

#include <atomic>
#include <cstdint>

union SDL_Event;

namespace PortHooks {

struct Hooks {
	// Window thread, before the emulator handles the event: true when the port took it (the game skips it).
	bool (*event)(const SDL_Event& event) = nullptr;
	// The port's overlay must be drawn (its menu is open).
	bool (*visible)() = nullptr;
	// Changes whenever the port's overlay picture does.
	uint64_t (*revision)() = nullptr;
	// Present thread, between ImGui::NewFrame and ImGui::Render of the system overlay's context.
	// precompile_panel: the startup shader progress would show now.
	void (*draw)(float width, float height, bool precompile_panel) = nullptr;
	// The port draws the shader progress itself (the emulator's own panel is not drawn).
	bool replaces_precompile_panel = false;
	// The port switches frame generation from its own menu: Frank's "F8 turns it on/off" note is not drawn.
	bool replaces_frame_gen_hint = false;
	// (kbm) The port's menu takes the mouse and keyboard now (F1 open): the window frees the mouse and shows the cursor.
	// Panels that only draw over the game (metrics, profiler) are visible() but do not take the input. Null = visible().
	bool (*takes_input)() = nullptr;
};

// The game's last PSSR request (command processor, CpOpPssr): its render size, width << 16 | height, and how many
// there were. Two relaxed stores per PSSR call; the port's metrics panel (F8) reads them once a second.
inline std::atomic<uint32_t> g_pssr_size {0};
inline std::atomic<uint64_t> g_pssr_count {0};
// The upscaler's real output size (width << 16 | height): the graphics mode's target image when it is below the game's
// output (renderPssr TargetImage), else the game's output. One relaxed store per upscale; F8 "Resol." middle size.
inline std::atomic<uint32_t> g_upscaled_size {0};

inline const Hooks* g_hooks = nullptr;
// (iconos-xbox) The game's button icons as Xbox ones (padIcons.cpp): -1 unknown (plain emulator: never), 0 PlayStation,
// 1 Xbox. The port's menu sets it from Tipo de mando and the pad in use; the texture cache reads it on each bind.
inline std::atomic<int> g_pad_xbox {-1};

} // namespace PortHooks

#endif // EMULATOR_SRC_COMMON_PORTHOOKS_H_
