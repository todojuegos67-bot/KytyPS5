#ifndef EMULATOR_SRC_COMMON_PORTHOOKS_H_
#define EMULATOR_SRC_COMMON_PORTHOOKS_H_

// A PC port's in-game overlay (-DKYTY_WOLV_PORT=ON, src/port-wolv): its options menu and its own shader
// progress panel, drawn by the system overlay. Null in the plain emulator: nothing changes for it.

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
};

inline const Hooks* g_hooks = nullptr;

} // namespace PortHooks

#endif // EMULATOR_SRC_COMMON_PORTHOOKS_H_
