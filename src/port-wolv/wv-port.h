#ifndef EMULATOR_SRC_PORT_WOLV_WV_PORT_H_
#define EMULATOR_SRC_PORT_WOLV_WV_PORT_H_

// Marvel's Wolverine PC port (-DKYTY_WOLV_PORT=ON): what its main (wv-main.cpp) hands the menus (wv-menu.cpp).

#include "port-wolv/wv-settings.h"

#include <functional>
#include <string>

namespace Port {

struct Runtime {
	std::string exe_dir;  // UTF-8, with a trailing separator
	std::string ini_path; // settings.ini
	PcInfo      pc;
	std::function<bool(const std::string&)> is_game;     // a folder with eboot.bin, or a .zar
	std::function<std::string()>            pick_folder; // the Windows folder picker ("" cancelled)
};

// The launcher window before the game (JUGAR / Opciones / Salir). `settings` gets what was chosen (saved).
// False: Salir.
bool RunLauncher(const Runtime& runtime, Settings* settings);

// The in-game F1 menu and the shader progress panel (PortHooks::g_hooks).
void InstallInGameMenu(const Runtime& runtime, const Settings& launched);

} // namespace Port

namespace Port::Precompile {
// The loading screen's shader progress bar (drawn by the F1 menu's overlay hook, wv-precompile.cpp).
void DrawPanel(float width, float height);
} // namespace Port::Precompile

#endif // EMULATOR_SRC_PORT_WOLV_WV_PORT_H_
