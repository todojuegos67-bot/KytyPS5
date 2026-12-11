#ifndef EMULATOR_SRC_COMMON_INPUTDEVICE_H_
#define EMULATOR_SRC_COMMON_INPUTDEVICE_H_

// (kbm) The device the player is using now and the keyboard / mouse play settings, shared by the window's input
// (graphics/presentation/window/hostInput.cpp, window.cpp) and a PC port's menus and button icons (src/port-wolv).
// Header-only (inline globals): no link dependency between the two sides.
//
// Active device: the last input decides (a pad button / a stick pushed past half, or a key / mouse click / mouse move
// while the mouse is captured). The button icons follow it live: PlayStation pad -> PlayStation icons, any other pad ->
// Xbox icons, keyboard / mouse -> keyboard icons (KYTY_WOLV_PAD_TYPE=teclado forces them, like playstation / xbox).

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>

namespace InputDevice {

enum Device : int {
	kNone     = 0,
	kPadPs    = 1, // DualSense / DualShock
	kPadXbox  = 2, // any other pad (Xbox layout)
	kKeyboard = 3, // keyboard and mouse
};

inline std::atomic<int>      g_active {kNone};
inline std::atomic<uint64_t> g_changes {0}; // bumps on every change of g_active (icon caches)

inline void SetActive(int d) {
	if (g_active.exchange(d, std::memory_order_relaxed) != d) {
		g_changes.fetch_add(1, std::memory_order_relaxed);
	}
}
[[nodiscard]] inline int Active() { return g_active.load(std::memory_order_relaxed); }

// Keyboard / mouse play (KYTY_WOLV_KBM, on by default; the port's menu changes these live).
inline std::atomic<bool>  g_kbm_enabled {true};
inline std::atomic<float> g_mouse_sens {1.0f};   // camera speed factor (0.1 .. 5)
inline std::atomic<bool>  g_mouse_invert_y {false};
// The port's menu is taking keys to rebind one action: the game gets no keyboard / mouse input meanwhile.
inline std::atomic<bool>  g_rebinding {false};

// The key map, "Action=Key;Action=Key;..." (Action: Cross, Square, ..., LeftStickUp...; Key: an SDL key name or
// Mouse:Left/Right/Middle/X1/X2/WheelUp/WheelDown). Empty = the defaults. g_map_rev bumps on each change.
inline std::mutex            g_map_mutex;
inline std::string           g_map;
inline std::atomic<uint32_t> g_map_rev {0};

// The default PC layout (hostInput.cpp starts from it; the menu shows it). Up / Down also on the wheel.
inline constexpr const char* kDefaultMap =
    "LeftStickUp=W;LeftStickDown=S;LeftStickLeft=A;LeftStickRight=D;Cross=Space;Circle=Left Ctrl;Square=Mouse:Left;"
    "Triangle=Mouse:Right;L1=Q;R1=E;L2=Mouse:Middle;R2=R;L3=Left Shift;R3=V;Up=1;Right=2;Down=3;Left=4;Options=Escape;"
    "TouchPad=Tab;Up=Mouse:WheelUp;Down=Mouse:WheelDown";

inline void SetMap(const std::string& map) {
	std::scoped_lock lock(g_map_mutex);
	if (g_map == map) return;
	g_map = map;
	g_map_rev.fetch_add(1, std::memory_order_release);
}
inline std::string GetMap() {
	std::scoped_lock lock(g_map_mutex);
	return g_map;
}

} // namespace InputDevice

#endif // EMULATOR_SRC_COMMON_INPUTDEVICE_H_
