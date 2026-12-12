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
#include <string_view>
#include <vector>

namespace InputDevice {

enum Device : int {
	kNone     = 0,
	kPadPs    = 1, // DualSense / DualShock
	kPadXbox  = 2, // any other pad (Xbox layout)
	kKeyboard = 3, // keyboard and mouse
};

inline std::atomic<int>      g_active {kNone};
inline std::atomic<uint64_t> g_changes {0}; // bumps on every change of g_active (icon caches)

inline std::atomic<int>      g_last_pad {kNone}; // the last pad actually used (kPadPs / kPadXbox), kNone if none yet

inline void SetActive(int d) {
	if (d == kPadPs || d == kPadXbox) g_last_pad.store(d, std::memory_order_relaxed);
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

// (kbm) Mouse camera after the game's dead zone (KYTY_WOLV_MOUSE_POSTDZ, src/libs/wolvMouseHook.cpp): the hook on the
// game's right-stick conversion is installed (g_postdz_on), the window has the mouse captured (g_mouse_captured) and
// the raw relative motion not yet taken by the hook (g_post_dx / g_post_dy, in mouse counts).
inline std::atomic<float> g_post_peak {0.0f}; // [mouse] largest value written by the hook since the last line
inline std::atomic<bool>  g_postdz_on {false};
inline std::atomic<bool>  g_mouse_captured {false};
inline std::atomic<float> g_post_dx {0.0f};
inline std::atomic<float> g_post_dy {0.0f};
// Diagnostics ([mouse] lines): hook calls for the player's pad and hook writes.
inline std::atomic<uint64_t> g_post_calls {0};
inline std::atomic<uint64_t> g_post_writes {0};
inline void AddPost(std::atomic<float>& a, float v) {
	float cur = a.load(std::memory_order_relaxed);
	while (!a.compare_exchange_weak(cur, cur + v, std::memory_order_relaxed)) {
	}
}
// The post-dead-zone path drives the camera now (keyboard/mouse active, mouse captured, hook in place).
[[nodiscard]] inline bool PostDzActive() {
	return g_postdz_on.load(std::memory_order_relaxed) && g_mouse_captured.load(std::memory_order_relaxed) &&
	       g_kbm_enabled.load(std::memory_order_relaxed) && !g_rebinding.load(std::memory_order_relaxed) &&
	       Active() == kKeyboard;
}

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

// The key an action has now (user map over the defaults, as hostInput.cpp's KbmMap builds it): its SDL key name or
// Mouse:..., the first one that is not the wheel when the action has several; "" when none. For the button icons.
inline std::string KeyFor(std::string_view action, const std::string& user) {
	struct B {
		std::string_view action, key;
	};
	auto parse = [](std::string_view text, std::vector<B>* out) {
		while (!text.empty()) {
			const auto end   = text.find(';');
			const auto entry = text.substr(0, end);
			text             = end == std::string_view::npos ? std::string_view() : text.substr(end + 1);
			const auto eq    = entry.find('=');
			if (eq == std::string_view::npos || eq + 1 >= entry.size()) continue;
			out->push_back({entry.substr(0, eq), entry.substr(eq + 1)});
		}
	};
	std::vector<B> map, mine;
	parse(kDefaultMap, &map);
	parse(user, &mine);
	for (const auto& m: mine) std::erase_if(map, [&m](const B& o) { return o.action == m.action; });
	for (const auto& m: mine) {
		std::erase_if(map, [&m](const B& o) { return o.key == m.key; });
		map.push_back(m);
	}
	std::string_view wheel;
	for (const auto& b: map) {
		if (b.action != action) continue;
		if (b.key.starts_with("Mouse:Wheel")) {
			if (wheel.empty()) wheel = b.key;
			continue;
		}
		return std::string(b.key);
	}
	return std::string(wheel);
}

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
