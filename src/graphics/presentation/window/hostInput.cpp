#include "graphics/presentation/window/hostInput.h"

#include <SDL3/SDL.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "common/assert.h"
#include "common/emulatorConfig.h"
#include "common/inputDevice.h"
#include "common/portHooks.h"
#include "common/logging/log.h"
#include "libs/controller.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <chrono>
#include <cstdio>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace Libs::Graphics {

namespace {

struct ControlInfo {
	std::string_view name;
	uint32_t         button   = 0;
	Controller::Axis axis     = Controller::Axis::AxisMax;
	bool             positive = false;
	float            touch_x  = 0.0f;

	Controller::Setting setting {};
};

static constexpr std::array CONTROL_INFO = {
    ControlInfo {"L3", Controller::PAD_BUTTON_L3},
    ControlInfo {"R3", Controller::PAD_BUTTON_R3},
    ControlInfo {"Options", Controller::PAD_BUTTON_OPTIONS},
    ControlInfo {"Up", Controller::PAD_BUTTON_UP},
    ControlInfo {"Right", Controller::PAD_BUTTON_RIGHT},
    ControlInfo {"Down", Controller::PAD_BUTTON_DOWN},
    ControlInfo {"Left", Controller::PAD_BUTTON_LEFT},
    ControlInfo {"L2", Controller::PAD_BUTTON_L2},
    ControlInfo {"R2", Controller::PAD_BUTTON_R2},
    ControlInfo {"L1", Controller::PAD_BUTTON_L1},
    ControlInfo {"R1", Controller::PAD_BUTTON_R1},
    ControlInfo {"Triangle", Controller::PAD_BUTTON_TRIANGLE},
    ControlInfo {"Circle", Controller::PAD_BUTTON_CIRCLE},
    ControlInfo {"Cross", Controller::PAD_BUTTON_CROSS},
    ControlInfo {"Square", Controller::PAD_BUTTON_SQUARE},
    ControlInfo {"TouchPad", Controller::PAD_BUTTON_TOUCH_PAD, Controller::Axis::AxisMax, false,
                 0.25f},
    ControlInfo {"TouchPadRight", Controller::PAD_BUTTON_TOUCH_PAD, Controller::Axis::AxisMax,
                 false, 0.75f},
    ControlInfo {"LeftStickLeft", 0, Controller::Axis::LeftX, false},
    ControlInfo {"LeftStickRight", 0, Controller::Axis::LeftX, true},
    ControlInfo {"LeftStickUp", 0, Controller::Axis::LeftY, false},
    ControlInfo {"LeftStickDown", 0, Controller::Axis::LeftY, true},
    ControlInfo {"RightStickLeft", 0, Controller::Axis::RightX, false},
    ControlInfo {"RightStickRight", 0, Controller::Axis::RightX, true},
    ControlInfo {"RightStickUp", 0, Controller::Axis::RightY, false},
    ControlInfo {"RightStickDown", 0, Controller::Axis::RightY, true},
    ControlInfo {.name = "SpeakerVolume", .setting = Controller::Setting::SpeakerVolume},
    ControlInfo {.name = "VibrationIntensity", .setting = Controller::Setting::VibrationIntensity},
    ControlInfo {.name    = "TriggerEffectIntensity",
                 .setting = Controller::Setting::TriggerEffectIntensity},
};

constexpr std::size_t INVALID_CONTROL = CONTROL_INFO.size();

struct Binding {
	SDL_Keycode key          = SDLK_UNKNOWN;
	uint8_t     mouse_button = 0;
	std::size_t control      = INVALID_CONTROL;
};

constexpr int              MOUSE_POLL_INTERVAL_MS = 33;
constexpr std::string_view MOUSE_SENSITIVITY      = "MouseSensitivity=";

struct MouseJoystickState {
	bool     enabled   = false;
	bool     output    = false;
	uint64_t next_poll = 0;
};

MouseJoystickState g_mouse;
SDL_Window*        g_mouse_window   = nullptr;

#ifdef _WIN32
UINT g_diagnostic_key_message = 0;

bool SDLCALL DiagnosticInputMessage(void* userdata, MSG* message) {
	auto* window = static_cast<SDL_Window*>(userdata);
	const auto hwnd = static_cast<HWND>(SDL_GetPointerProperty(
	    SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
	if (message->message != g_diagnostic_key_message || message->hwnd != hwnd) {
		return true;
	}
	if (message->lParam != 0 && message->lParam != 1) {
		return false;
	}
	SDL_Event event {};
	event.type = message->lParam != 0 ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
	event.key.windowID = SDL_GetWindowID(window);
	event.key.key = static_cast<SDL_Keycode>(message->wParam);
	event.key.scancode = SDL_GetScancodeFromKey(event.key.key, nullptr);
	event.key.down = message->lParam != 0;
	SDL_PushEvent(&event);
	return false;
}
#endif


std::size_t ControlFromName(std::string_view name) {
	const auto info = std::find_if(CONTROL_INFO.begin(), CONTROL_INFO.end(),
	                               [name](const auto& item) { return item.name == name; });
	return static_cast<std::size_t>(std::distance(CONTROL_INFO.begin(), info));
}

SDL_Keycode NormalizeKey(SDL_Keycode key) {
	switch (key) {
		case SDLK_RSHIFT: return SDLK_LSHIFT;
		case SDLK_RCTRL: return SDLK_LCTRL;
		case SDLK_RALT: return SDLK_LALT;
		case SDLK_RGUI: return SDLK_LGUI;
		default: return key;
	}
}

uint8_t MouseButtonFromName(std::string_view name) {
	static constexpr std::array buttons = {
	    std::pair {std::string_view("Mouse:Left"), uint8_t {SDL_BUTTON_LEFT}},
	    std::pair {std::string_view("Mouse:Middle"), uint8_t {SDL_BUTTON_MIDDLE}},
	    std::pair {std::string_view("Mouse:Right"), uint8_t {SDL_BUTTON_RIGHT}},
	    std::pair {std::string_view("Mouse:X1"), uint8_t {SDL_BUTTON_X1}},
	    std::pair {std::string_view("Mouse:X2"), uint8_t {SDL_BUTTON_X2}},
	};

	const auto button = std::find_if(buttons.begin(), buttons.end(),
	                                 [name](const auto& item) { return item.first == name; });
	return button != buttons.end() ? button->second : 0;
}

bool Conflicts(const Binding& first, const Binding& second) {
	return first.control == second.control ||
	       (first.key != SDLK_UNKNOWN && first.key == second.key) ||
	       (first.mouse_button != 0 && first.mouse_button == second.mouse_button);
}

class InputMap {
public:
	InputMap() {
		for (const auto& value: Config::GetKeymap()) {
			const std::string_view entry = value;
			if (entry.starts_with(MOUSE_SENSITIVITY)) {
				const float sensitivity =
				    std::strtof(value.c_str() + MOUSE_SENSITIVITY.size(), nullptr);
				m_mouse_sensitivity =
				    std::clamp(std::isfinite(sensitivity) ? sensitivity : 1.0f, 0.1f, 5.0f);
				continue;
			}
			const auto split = entry.find('=');

			Binding binding;
			if (split != std::string_view::npos) {
				binding.control       = ControlFromName(entry.substr(0, split));
				const auto host_input = entry.substr(split + 1);
				binding.mouse_button  = MouseButtonFromName(host_input);
				if (binding.mouse_button == 0) {
					binding.key = NormalizeKey(SDL_GetKeyFromName(std::string(host_input).c_str()));
				}
			}

			const bool reserved = binding.key == SDLK_ESCAPE || binding.key == SDLK_F1 ||
			                      binding.key == SDLK_F7 || binding.key == SDLK_F11;
			if (binding.control == INVALID_CONTROL || reserved ||
			    (binding.key == SDLK_UNKNOWN && binding.mouse_button == 0)) {
				EXIT("Invalid input mapping: %s\n", value.c_str());
			}
			Add(binding);
		}
	}
	[[nodiscard]] bool  Custom() const { return m_size != 0; }
	[[nodiscard]] float MouseSensitivity() const { return m_mouse_sensitivity; }

	[[nodiscard]] std::size_t FindKey(int key_code) const {
		key_code = NormalizeKey(static_cast<SDL_Keycode>(key_code));
		const auto binding =
		    std::find_if(m_bindings.begin(), m_bindings.begin() + m_size,
		                 [key_code](const auto& item) { return item.key == key_code; });
		return binding != m_bindings.begin() + m_size ? binding->control : INVALID_CONTROL;
	}

	[[nodiscard]] std::size_t FindMouseButton(uint8_t mouse_button) const {
		const auto binding = std::find_if(
		    m_bindings.begin(), m_bindings.begin() + m_size,
		    [mouse_button](const auto& item) { return item.mouse_button == mouse_button; });
		return binding != m_bindings.begin() + m_size ? binding->control : INVALID_CONTROL;
	}

private:
	void Add(const Binding& binding) {
		for (std::size_t index = 0; index < m_size;) {
			if (Conflicts(m_bindings[index], binding)) {
				m_bindings[index] = m_bindings[--m_size];
			} else {
				index++;
			}
		}
		EXIT_IF(m_size >= m_bindings.size());
		m_bindings[m_size++] = binding;
	}

	std::array<Binding, CONTROL_INFO.size()> m_bindings {};
	std::size_t                              m_size              = 0;
	float                                    m_mouse_sensitivity = 1.0f;
};

const InputMap& GetInputMap() {
	static const InputMap map;
	return map;
}

void SetButton(uint32_t button, bool down) {
	if (button == Controller::PAD_BUTTON_L2) {
		Controller::SetAxis(Controller::HOST_INPUT_CONTROLLER_ID, Controller::Axis::TriggerLeft,
		                    down ? 255 : 0);
	} else if (button == Controller::PAD_BUTTON_R2) {
		Controller::SetAxis(Controller::HOST_INPUT_CONTROLLER_ID, Controller::Axis::TriggerRight,
		                    down ? 255 : 0);
	} else if (button != 0) {
		Controller::SetButton(Controller::HOST_INPUT_CONTROLLER_ID, button, down);
	}
}

void SetTouchPad(float x, bool down) {
	Controller::SetTouchPad(Controller::HOST_INPUT_CONTROLLER_ID, 0, down, x, 0.5f);
}

uint32_t DefaultKeyboardButton(int key_code) {
	switch (NormalizeKey(static_cast<SDL_Keycode>(key_code))) {
		case SDLK_UP: return Controller::PAD_BUTTON_UP;
		case SDLK_LEFT: return Controller::PAD_BUTTON_LEFT;
		case SDLK_DOWN: return Controller::PAD_BUTTON_DOWN;
		case SDLK_RIGHT: return Controller::PAD_BUTTON_RIGHT;
		case SDLK_J: return Controller::PAD_BUTTON_CROSS;
		case SDLK_I: return Controller::PAD_BUTTON_TRIANGLE;
		case SDLK_K: return Controller::PAD_BUTTON_SQUARE;
		case SDLK_L: return Controller::PAD_BUTTON_CIRCLE;
		case SDLK_Q: return Controller::PAD_BUTTON_L1;
		case SDLK_E: return Controller::PAD_BUTTON_R1;
		case SDLK_Z: return Controller::PAD_BUTTON_L2;
		case SDLK_C: return Controller::PAD_BUTTON_R2;
		case SDLK_LSHIFT: return Controller::PAD_BUTTON_L3;
		case SDLK_LCTRL: return Controller::PAD_BUTTON_R3;
		case SDLK_RETURN:
		case SDLK_RETURN2: return Controller::PAD_BUTTON_OPTIONS;
		default: return 0;
	}
}

struct StickKeys {
	bool left  = false;
	bool right = false;
	bool up    = false;
	bool down  = false;
};

void SetStickAxis(Controller::Axis axis, bool negative, bool positive) {
	int value = 128;
	if (negative && !positive) {
		value = 0;
	} else if (positive && !negative) {
		value = 255;
	}
	Controller::SetAxis(Controller::HOST_INPUT_CONTROLLER_ID, axis, value);
}

void CycleSettingOnPress(Controller::Setting setting, bool down) {
	if (down) {
		Controller::CycleSetting(setting);
	}
}

void SetControl(std::size_t control, bool down) {
	if (control == INVALID_CONTROL) {
		return;
	}

	const auto& info = CONTROL_INFO[control];
	if (info.button == Controller::PAD_BUTTON_TOUCH_PAD) {
		SetTouchPad(info.touch_x, down);
		return;
	}
	if (info.button != 0) {
		SetButton(info.button, down);
		return;
	}
	if (info.axis == Controller::Axis::AxisMax) {
		CycleSettingOnPress(info.setting, down);
		return;
	}

	struct AxisKeys {
		bool negative = false;
		bool positive = false;
	};
	static std::array<AxisKeys, 4> axes;

	const auto axis = static_cast<std::size_t>(info.axis);
	EXIT_IF(axis >= axes.size());
	if (info.positive) {
		axes[axis].positive = down;
	} else {
		axes[axis].negative = down;
	}
	SetStickAxis(info.axis, axes[axis].negative, axes[axis].positive);
}

void DefaultKeyboardInput(int key_code, bool down) {
	static StickKeys left;
	static StickKeys right;

	switch (NormalizeKey(static_cast<SDL_Keycode>(key_code))) {
		case SDLK_BACKSPACE: SetTouchPad(0.25f, down); return;
		case SDLK_TAB: SetTouchPad(0.75f, down); return;
		case SDLK_1: CycleSettingOnPress(Controller::Setting::SpeakerVolume, down); return;
		case SDLK_2: CycleSettingOnPress(Controller::Setting::VibrationIntensity, down); return;
		case SDLK_3: CycleSettingOnPress(Controller::Setting::TriggerEffectIntensity, down); return;
		case SDLK_A:
			left.left = down;
			SetStickAxis(Controller::Axis::LeftX, left.left, left.right);
			return;
		case SDLK_D:
			left.right = down;
			SetStickAxis(Controller::Axis::LeftX, left.left, left.right);
			return;
		case SDLK_W:
			left.up = down;
			SetStickAxis(Controller::Axis::LeftY, left.up, left.down);
			return;
		case SDLK_S:
			left.down = down;
			SetStickAxis(Controller::Axis::LeftY, left.up, left.down);
			return;
		case SDLK_F:
			right.left = down;
			SetStickAxis(Controller::Axis::RightX, right.left, right.right);
			return;
		case SDLK_H:
			right.right = down;
			SetStickAxis(Controller::Axis::RightX, right.left, right.right);
			return;
		case SDLK_T:
			right.up = down;
			SetStickAxis(Controller::Axis::RightY, right.up, right.down);
			return;
		case SDLK_G:
			right.down = down;
			SetStickAxis(Controller::Axis::RightY, right.up, right.down);
			return;
		default: SetButton(DefaultKeyboardButton(key_code), down); return;
	}
}

// KYTY_AUTO_INPUT="<seconds>:<button>[*<count>],...": scripted pad presses for unattended test
// runs (getting from the title screen into a save without anyone at the keyboard). Seconds count
// from the first input poll; each press holds the button 150 ms, repeated presses 600 ms apart.
// Buttons: cross, circle, square, triangle, up, down, left, right, options, l1, r1.
void StartAutoInput() {
	static bool started = false;
	if (started) {
		return;
	}
	started            = true;
	const char* script = std::getenv("KYTY_AUTO_INPUT");
	if (script == nullptr || script[0] == '\0') {
		return;
	}
	struct Press {
		double   at;
		uint32_t button;
		int      count;
	};
	std::vector<Press> presses;
	std::string        text(script);
	size_t             at = 0;
	while (at < text.size()) {
		const auto end   = text.find(',', at);
		const auto item  = text.substr(at, end == std::string::npos ? std::string::npos : end - at);
		const auto colon = item.find(':');
		if (colon != std::string::npos) {
			std::string name  = item.substr(colon + 1);
			int         count = 1;
			if (const auto star = name.find('*'); star != std::string::npos) {
				count = std::max(1, std::atoi(name.c_str() + star + 1));
				name  = name.substr(0, star);
			}
			uint32_t button = 0;
			if (name == "cross") button = Controller::PAD_BUTTON_CROSS;
			if (name == "circle") button = Controller::PAD_BUTTON_CIRCLE;
			if (name == "square") button = Controller::PAD_BUTTON_SQUARE;
			if (name == "triangle") button = Controller::PAD_BUTTON_TRIANGLE;
			if (name == "up") button = Controller::PAD_BUTTON_UP;
			if (name == "down") button = Controller::PAD_BUTTON_DOWN;
			if (name == "left") button = Controller::PAD_BUTTON_LEFT;
			if (name == "right") button = Controller::PAD_BUTTON_RIGHT;
			if (name == "options") button = Controller::PAD_BUTTON_OPTIONS;
			if (name == "l1") button = Controller::PAD_BUTTON_L1;
			if (name == "r1") button = Controller::PAD_BUTTON_R1;
			if (button != 0) {
				presses.push_back({std::atof(item.substr(0, colon).c_str()), button, count});
			}
		}
		if (end == std::string::npos) break;
		at = end + 1;
	}
	std::thread([presses = std::move(presses)] {
		const auto start = std::chrono::steady_clock::now();
		for (const auto& press: presses) {
			std::this_thread::sleep_until(start + std::chrono::milliseconds(
			                                          static_cast<int64_t>(press.at * 1000.0)));
			for (int i = 0; i < press.count; i++) {
				std::fprintf(stderr, "[auto-input] %.1f s: button 0x%x\n", press.at, press.button);
				SetButton(press.button, true);
				std::this_thread::sleep_for(std::chrono::milliseconds(150));
				SetButton(press.button, false);
				std::this_thread::sleep_for(std::chrono::milliseconds(450));
			}
		}
	}).detach();
}

void MouseToJoystick(float delta_x, float delta_y) {
	const double distance = std::hypot(delta_x, delta_y);
	const double scale =
	    std::clamp(distance * GetInputMap().MouseSensitivity() + 16.0, 64.0, 128.0) / distance;
	const auto map_axis = [scale](float delta) {
		return std::clamp(128 + static_cast<int>(std::lround(delta * scale)), 0, 255);
	};
	Controller::SetRightStick(Controller::HOST_INPUT_CONTROLLER_ID, map_axis(delta_x),
	                          map_axis(delta_y));
}

void CenterMouseStick() {
	if (!g_mouse.output) {
		return;
	}
	Controller::SetRightStick(Controller::HOST_INPUT_CONTROLLER_ID, 128, 128);
	g_mouse.output = false;
}

bool SetRelativeMouseMode(bool enabled) {
	if (SDL_SetWindowRelativeMouseMode(g_mouse_window, enabled)) {
		return true;
	}
	LOGF("Mouse-to-joystick relative mode failed: %s\n", SDL_GetError());
	return false;
}

int PollMouse(uint64_t now_ms) {
	if (now_ms < g_mouse.next_poll) {
		return static_cast<int>(g_mouse.next_poll - now_ms);
	}
	g_mouse.next_poll = now_ms + MOUSE_POLL_INTERVAL_MS;

	float delta_x = 0;
	float delta_y = 0;
	SDL_GetRelativeMouseState(&delta_x, &delta_y);
	if (delta_x == 0 && delta_y == 0) {
		CenterMouseStick();
	} else {
		MouseToJoystick(delta_x, delta_y);
		g_mouse.output = true;
	}
	return MOUSE_POLL_INTERVAL_MS;
}

// ---------------------------------------------------------------------------------------------------------------------
// (kbm) Keyboard and mouse play, PC action-game layout (KYTY_WOLV_KBM, on by default; =0 = the emulator's old keys).
// Keys and mouse buttons press the virtual pad's buttons; WASD is the left stick; the mouse turns the camera through the
// right stick: linear in the mouse speed (no acceleration curve), an anti-deadzone so the slowest movement already
// turns, sampled every 4 ms. The mouse is captured while playing and freed while a port menu / panel (F1, F8, F10) is
// shown or the window loses focus. The map is InputDevice::g_map ("Action=Key;..."), changed live by the F1 menu.
// ---------------------------------------------------------------------------------------------------------------------

constexpr uint8_t KBM_WHEEL_UP   = 200; // pseudo mouse buttons for the wheel
constexpr uint8_t KBM_WHEEL_DOWN = 201;

// The default layout (Action=Key). Also the list the menu shows, in this order.
constexpr std::string_view KBM_DEFAULT_MAP = InputDevice::kDefaultMap;

bool KbmOn() {
	static const bool env = [] {
		const char* v = std::getenv("KYTY_WOLV_KBM");
		return v == nullptr || v[0] != '0';
	}();
	return env && InputDevice::g_kbm_enabled.load(std::memory_order_relaxed);
}

struct KbmBinding {
	SDL_Keycode key   = SDLK_UNKNOWN;
	uint8_t     mouse = 0;
	std::size_t control = INVALID_CONTROL;
};

uint8_t KbmMouseFromName(std::string_view n) {
	if (n == "Mouse:WheelUp") return KBM_WHEEL_UP;
	if (n == "Mouse:WheelDown") return KBM_WHEEL_DOWN;
	return MouseButtonFromName(n);
}

// A key name of the map -> keycode. SDL_GetKeyFromName("W") gives 'W' (0x57) and only lowers it to SDLK_W (0x77) when
// the current keymap has 'W' as shift+key; when it does not (keymap not built yet, other layouts) the binding never
// matched the key events (SDLK_W): WASD did nothing while Space / Escape / mouse worked. Single ASCII letters are
// lowered here directly; the rest goes through SDL.
SDL_Keycode KbmKeyFromName(std::string_view host) {
	if (host.size() == 1 && host[0] >= 'A' && host[0] <= 'Z') return static_cast<SDL_Keycode>(host[0] - 'A' + 'a');
	if (host.size() == 1 && host[0] >= 'a' && host[0] <= 'z') return static_cast<SDL_Keycode>(host[0]);
	return NormalizeKey(SDL_GetKeyFromName(std::string(host).c_str()));
}

void KbmParse(std::string_view text, std::vector<KbmBinding>* out) {
	while (!text.empty()) {
		const auto end   = text.find(';');
		const auto entry = text.substr(0, end);
		text             = end == std::string_view::npos ? std::string_view() : text.substr(end + 1);
		const auto eq    = entry.find('=');
		if (eq == std::string_view::npos) continue;
		KbmBinding b;
		b.control = ControlFromName(entry.substr(0, eq));
		const auto host = entry.substr(eq + 1);
		b.mouse = KbmMouseFromName(host);
		if (b.mouse == 0) b.key = KbmKeyFromName(host);
		if (b.control == INVALID_CONTROL || (b.key == SDLK_UNKNOWN && b.mouse == 0)) continue;
		if (b.key == SDLK_F1 || b.key == SDLK_F7 || b.key == SDLK_F8 || b.key == SDLK_F10 || b.key == SDLK_F11) continue;
		// A key / button given again in the user's map replaces the default one.
		std::erase_if(*out, [&b](const KbmBinding& o) {
			return (b.key != SDLK_UNKNOWN && o.key == b.key) || (b.mouse != 0 && o.mouse == b.mouse);
		});
		out->push_back(b);
	}
}

const std::vector<KbmBinding>& KbmMap() {
	static std::vector<KbmBinding> map;
	static uint32_t                rev = ~0u;
	const uint32_t                 now = InputDevice::g_map_rev.load(std::memory_order_acquire);
	if (now != rev) {
		rev = now;
		map.clear();
		const std::string user = InputDevice::GetMap();
		KbmParse(KBM_DEFAULT_MAP, &map);
		if (!user.empty()) {
			// A user action replaces every default binding of that action, then its own keys are added.
			std::vector<KbmBinding> mine;
			KbmParse(user, &mine);
			for (const auto& m: mine) {
				std::erase_if(map, [&m](const KbmBinding& o) { return o.control == m.control; });
			}
			for (const auto& m: mine) {
				std::erase_if(map, [&m](const KbmBinding& o) {
					return (m.key != SDLK_UNKNOWN && o.key == m.key) || (m.mouse != 0 && o.mouse == m.mouse);
				});
				map.push_back(m);
			}
		}
	}
	return map;
}

bool KbmPress(SDL_Keycode key, uint8_t mouse, bool down) {
	bool any = false;
	key      = NormalizeKey(key);
	for (const auto& b: KbmMap()) {
		if ((key != SDLK_UNKNOWN && b.key == key) || (mouse != 0 && b.mouse == mouse)) {
			SetControl(b.control, down);
			any = true;
		}
	}
	// [teclado] the first 24 key presses: name, keycode and the action it reached (data for "the keyboard does nothing").
	static int logged = 0;
	if (down && mouse == 0 && logged < 24) {
		logged++;
		std::string acts;
		for (const auto& b: KbmMap()) {
			if (b.key == key && b.control < CONTROL_INFO.size()) acts += std::string(CONTROL_INFO[b.control].name) + " ";
		}
		std::printf("[teclado] tecla=%s codigo=0x%x -> %s\n", SDL_GetKeyName(key), static_cast<unsigned>(key),
		            acts.empty() ? "sin accion" : acts.c_str());
		std::fflush(stdout);
	}
	return any;
}

// Mouse -> right stick. Accumulates the raw relative motion; each 4 ms sample turns it into a stick deflection.
struct KbmMouse {
	bool     captured = false;
	float    acc_x = 0, acc_y = 0;
	uint64_t last_ns = 0;
	bool     output  = false;
	uint64_t wheel_release_at[2] {0, 0};
};
KbmMouse g_kbm;

constexpr int KBM_SAMPLE_MS = 4;

// [mouse] diagnostics: one line every 2 s while there is keyboard / mouse activity (or the capture is refused).
struct KbmStats {
	uint64_t next_ms = 0;
	uint32_t motion = 0, motion_nz = 0, keys = 0, keys_raw = 0, stick_out = 0;
	float    last_sx = 0, last_sy = 0;
	uint64_t calls0 = 0, writes0 = 0;
};
KbmStats g_kst;

void KbmStatsTick(uint64_t now_ms, bool want) {
	if (now_ms < g_kst.next_ms) return;
	const bool any = g_kst.motion != 0 || g_kst.keys != 0 || g_kst.keys_raw != 0;
	if (g_kst.next_ms != 0 && any) {
		const uint64_t c = InputDevice::g_post_calls.load(std::memory_order_relaxed);
		const uint64_t w = InputDevice::g_post_writes.load(std::memory_order_relaxed);
		std::printf("[mouse] modo=%s pico=%.2f (1.00 = stick a tope) capturado=%s quiere=%s eventos/s=%u (con movimiento %u) teclas/s=%u (recibidas %u) dispositivo=%d (3=teclado) "
		            "stick virtual/s=%u ultimo=(%.2f,%.2f) gancho=%s llamadas/s=%llu escrituras/s=%llu\n",
		            InputDevice::PostDzActive() ? "nativo (tras la zona muerta, sin techo del stick)" : "stick virtual",
		            InputDevice::g_post_peak.exchange(0.0f, std::memory_order_relaxed), g_kbm.captured ? "si" : "no", want ? "si" : "no", g_kst.motion / 2, g_kst.motion_nz / 2, g_kst.keys / 2, g_kst.keys_raw / 2,
		            InputDevice::Active(), g_kst.stick_out / 2, g_kst.last_sx, g_kst.last_sy,
		            InputDevice::PostDzActive() ? "activo" : "no", static_cast<unsigned long long>((c - g_kst.calls0) / 2),
		            static_cast<unsigned long long>((w - g_kst.writes0) / 2));
		std::fflush(stdout);
	}
	g_kst.calls0  = InputDevice::g_post_calls.load(std::memory_order_relaxed);
	g_kst.writes0 = InputDevice::g_post_writes.load(std::memory_order_relaxed);
	g_kst.motion = g_kst.motion_nz = g_kst.keys = g_kst.keys_raw = g_kst.stick_out = 0;
	g_kst.next_ms = now_ms + 2000;
}

float KbmEnvF(const char* name, float def) {
	const char* v = std::getenv(name);
	if (v == nullptr || v[0] == '\0') return def;
	const float f = std::strtof(v, nullptr);
	return std::isfinite(f) ? f : def;
}

void KbmStick(float sx, float sy) {
	const auto axis = [](float v) { return std::clamp(128 + static_cast<int>(std::lround(v * 127.0f)), 0, 255); };
	Controller::SetRightStick(Controller::HOST_INPUT_CONTROLLER_ID, axis(sx), axis(sy));
}

// Called every KBM_SAMPLE_MS while captured.
// The mouse speed is measured over the time since the previous sample that had motion (Windows / SDL deliver the motion
// in bursts, ~one event per frame: a 4 ms window alone would see "no motion" two samples out of three and centre the
// stick between them, so the game, reading once per frame, mostly saw a centred stick). The deflection is held until
// KYTY_WOLV_MOUSE_HOLD_MS (default 40 ms) pass without motion.
// Anti-dead-zone, from the game's code (Ghidra, eboot): the right stick goes through FUN_03c49e90 / FUN_03c4a090 (called
// from FUN_03c4a3f0, the stick conversion at the call 0x03b0bcd6); they zero the stick while |x| AND |y| are both under
// the per-pad dead zone at pad+0x94 (0x0adf8030 + pad*0xf0, clamped to 0.30 by the constant at 0x077e75a0) and then
// remap the rest with the inner value at +0x9c. So the deflection's larger axis must start above 0.30: the default
// anti-dead-zone is 0.33 on the larger axis (KYTY_WOLV_MOUSE_ANTIDZ changes it), linear from there (no acceleration).
void KbmSample(uint64_t now_ns) {
	static const float    gain    = KbmEnvF("KYTY_WOLV_MOUSE_GAIN", 0.0045f); // stick per count/ms (x10 x sensitivity)
	static const float    antidz  = std::clamp(KbmEnvF("KYTY_WOLV_MOUSE_ANTIDZ", 0.33f), 0.0f, 0.7f);
	static const uint64_t hold_ns = static_cast<uint64_t>(std::clamp(KbmEnvF("KYTY_WOLV_MOUSE_HOLD_MS", 40.0f), 4.0f, 200.0f) * 1e6f);
	static uint64_t       last_motion_ns = 0;
	g_kbm.last_ns = now_ns;
	float dx = g_kbm.acc_x, dy = g_kbm.acc_y;
	g_kbm.acc_x = g_kbm.acc_y = 0;
	if (InputDevice::PostDzActive()) {
		// KYTY_WOLV_MOUSE_POSTDZ: the game's hook writes the mouse after its dead zone (wolvMouseHook.cpp); the virtual
		// stick stays centred (the old path below is the fallback when the hook is not installed).
		if (g_kbm.output) {
			KbmStick(0, 0);
			g_kbm.output = false;
		}
		return;
	}
	if (dx == 0 && dy == 0) {
		if (g_kbm.output && now_ns >= last_motion_ns + hold_ns) {
			KbmStick(0, 0);
			g_kbm.output = false;
		}
		return;
	}
	const float dt_ms = last_motion_ns == 0 || now_ns >= last_motion_ns + hold_ns
	                        ? static_cast<float>(KBM_SAMPLE_MS) * 2.0f
	                        : std::clamp(static_cast<float>(now_ns - last_motion_ns) / 1e6f, 1.0f, 40.0f);
	last_motion_ns = now_ns;
	if (InputDevice::g_mouse_invert_y.load(std::memory_order_relaxed)) dy = -dy;
	const float sens = std::clamp(InputDevice::g_mouse_sens.load(std::memory_order_relaxed), 0.1f, 5.0f);
	// Speed in counts per ms -> deflection, linear; the anti-dead-zone lifts the larger axis over the game's dead zone.
	float       sx = dx / dt_ms * gain * sens * 10.0f;
	float       sy = dy / dt_ms * gain * sens * 10.0f;
	const float m  = std::max(std::abs(sx), std::abs(sy));
	if (m > 0) {
		const float out = std::min(1.0f, antidz + (1.0f - antidz) * std::min(m, 1.0f));
		sx              = std::clamp(sx / m * out, -1.0f, 1.0f);
		sy              = std::clamp(sy / m * out, -1.0f, 1.0f);
	}
	KbmStick(sx, sy);
	g_kbm.output = true;
	g_kst.stick_out++;
	g_kst.last_sx = sx;
	g_kst.last_sy = sy;
}

// The port's own menu (F1) is open: the mouse and cursor belong to it. The F8 metrics panel and the F10 profiler only
// draw over the game and do not take the mouse (before, they released the capture: the camera stopped while measuring).
bool PortMenuTakesInput() {
	const auto* h = PortHooks::g_hooks;
	if (h == nullptr) return false;
	if (h->takes_input != nullptr) return h->takes_input();
	return h->visible != nullptr && h->visible();
}

bool KbmWantCapture(SDL_Window* window) {
	if (!KbmOn() || window == nullptr) return false;
	if (InputDevice::g_rebinding.load(std::memory_order_relaxed)) return false;
	if (SDL_GetKeyboardFocus() != window) return false;
	if (PortMenuTakesInput()) return false;
	return true;
}

void KbmSetCapture(SDL_Window* window, bool on) {
	if (on == g_kbm.captured) return;
	if (SDL_SetWindowRelativeMouseMode(window, on)) {
		g_kbm.captured = on;
		InputDevice::g_mouse_captured.store(on, std::memory_order_relaxed);
		InputDevice::g_post_dx.store(0.0f, std::memory_order_relaxed);
		InputDevice::g_post_dy.store(0.0f, std::memory_order_relaxed);
		g_kbm.acc_x = g_kbm.acc_y = 0;
		g_kbm.last_ns = 0;
		if (!on && g_kbm.output) {
			KbmStick(0, 0);
			g_kbm.output = false;
		}
		LOGF("(kbm) mouse %s\n", on ? "captured" : "released");
		std::printf("[mouse] modo=%s pico=%.2f (1.00 = stick a tope) capturado=%s\n", on ? "si" : "no");
		std::fflush(stdout);
	} else {
		static int fails = 0;
		if (fails++ < 5) std::printf("[mouse] no se pudo %s el raton: %s\n", on ? "capturar" : "soltar", SDL_GetError());
	}
}

// Cursor policy: hidden whenever the game is being played; shown only while a port menu/overlay (F1, rebinding)
// is open or the window has no focus. Re-checked on every loop, so alt-tab, F2 and menu close fix it at once.
bool PortMenuOpen() {
	if (InputDevice::g_rebinding.load(std::memory_order_relaxed)) return true;
	return PortMenuTakesInput();
}

void ApplyCursorPolicy(bool force) {
	if (g_mouse_window == nullptr) return;
	const bool want = PortMenuOpen() || SDL_GetKeyboardFocus() != g_mouse_window;
	if (!force && SDL_CursorVisible() == want) return;
	if (want) {
		SDL_ShowCursor();
	} else {
		SDL_HideCursor();
	}
}

bool IsCursorResetEvent(const SDL_Event& e) {
	switch (e.type) {
		case SDL_EVENT_WINDOW_FOCUS_GAINED:
		case SDL_EVENT_WINDOW_FOCUS_LOST:
		case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
		case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
		case SDL_EVENT_WINDOW_MOUSE_ENTER:
		case SDL_EVENT_WINDOW_RESIZED:
		case SDL_EVENT_WINDOW_SHOWN:
		case SDL_EVENT_WINDOW_RESTORED:
		case SDL_EVENT_WINDOW_DISPLAY_CHANGED: return true;
		default: return false;
	}
}

} // namespace

void HostInputInit(SDL_Window* window) {
	GetInputMap();
	g_mouse_window = window;
	// (kbm) The launcher's choices (wv-settings.cpp); the port's F1 menu changes them live afterwards.
	if (const char* v = std::getenv("KYTY_WOLV_MOUSE_SENS"); v != nullptr && v[0] != '\0') {
		InputDevice::g_mouse_sens = std::clamp(static_cast<float>(std::atof(v)) / 100.0f, 0.1f, 5.0f);
	}
	if (const char* v = std::getenv("KYTY_WOLV_MOUSE_INVERT"); v != nullptr) InputDevice::g_mouse_invert_y = v[0] == '1';
	if (const char* v = std::getenv("KYTY_WOLV_KEYMAP"); v != nullptr) InputDevice::SetMap(v);
	LOGF("(kbm) keyboard/mouse %s\n", KbmOn() ? "on (WASD, mouse camera)" : "off (KYTY_WOLV_KBM=0)");
	StartAutoInput();
	ApplyCursorPolicy(true);
#ifdef _WIN32
	// Opt-in local automation follows the normal key mapping without stealing focus.
	const char* diagnostic_input = std::getenv("KYTY_DIAGNOSTIC_INPUT");
	if (diagnostic_input != nullptr && std::string_view(diagnostic_input) == "1") {
		g_diagnostic_key_message = RegisterWindowMessageW(L"Kyty.Diagnostic.Key");
		if (g_diagnostic_key_message != 0) {
			SDL_SetWindowsMessageHook(DiagnosticInputMessage, window);
		}
	}
#endif
}

void HostInputShutdown() {
#ifdef _WIN32
	if (g_diagnostic_key_message != 0) {
		SDL_SetWindowsMessageHook(nullptr, nullptr);
		g_diagnostic_key_message = 0;
	}
#endif
	if (g_mouse.enabled) {
		SetRelativeMouseMode(false);
		CenterMouseStick();
		g_mouse = {};
	}
	g_mouse_window   = nullptr;
	SDL_ShowCursor();
}

void HostInputKey(int key_code, bool down) {
	if (InputDevice::g_rebinding.load(std::memory_order_relaxed)) return;
	if (KbmOn()) {
		if (down) InputDevice::SetActive(InputDevice::kKeyboard);
		if (down) g_kst.keys++;
		KbmPress(static_cast<SDL_Keycode>(key_code), 0, down);
		return;
	}
	const auto& map = GetInputMap();
	if (map.Custom()) {
		SetControl(map.FindKey(key_code), down);
	} else {
		DefaultKeyboardInput(key_code, down);
	}
}

void HostInputMouseButton(uint8_t mouse_button, bool down) {
	if (InputDevice::g_rebinding.load(std::memory_order_relaxed)) return;
	if (KbmOn()) {
		// Clicks reach the game only while the mouse is captured (a click on a freed cursor is for the menus).
		if (down && !g_kbm.captured) return;
		if (down) InputDevice::SetActive(InputDevice::kKeyboard);
		KbmPress(SDLK_UNKNOWN, mouse_button, down);
		return;
	}
	const auto& map = GetInputMap();
	if (map.Custom() && mouse_button != 0) {
		SetControl(map.FindMouseButton(mouse_button), down);
	}
}

void HostInputToggleMouseToJoystick() {
	if (g_mouse.enabled) {
		SetRelativeMouseMode(false);
		CenterMouseStick();
		g_mouse = {};
		LOGF("Mouse to right stick: disabled\n");
		return;
	}

	if (!SetRelativeMouseMode(true)) {
		return;
	}
	g_mouse.enabled = true;
	LOGF("Mouse to right stick: enabled (F7 to release)\n");
}

bool HostInputMouseWheel(int y) {
	if (!KbmOn() || !g_kbm.captured || y == 0) return false;
	InputDevice::SetActive(InputDevice::kKeyboard);
	const uint8_t b = y > 0 ? KBM_WHEEL_UP : KBM_WHEEL_DOWN;
	if (KbmPress(SDLK_UNKNOWN, b, true)) g_kbm.wheel_release_at[y > 0 ? 0 : 1] = SDL_GetTicks() + 80; // a 80 ms tap
	return true;
}

void HostInputMouseMotion(float dx, float dy) {
	if (KbmOn()) {
		g_kst.motion++;
		if (dx != 0 || dy != 0) g_kst.motion_nz++;
	}
	if (!KbmOn() || !g_kbm.captured) return;
	if (dx != 0 || dy != 0) InputDevice::SetActive(InputDevice::kKeyboard);
	g_kbm.acc_x += dx;
	g_kbm.acc_y += dy;
	if (InputDevice::g_postdz_on.load(std::memory_order_relaxed)) {
		InputDevice::AddPost(InputDevice::g_post_dx, dx);
		InputDevice::AddPost(InputDevice::g_post_dy, dy);
	}
}

static bool HostInputWaitEventImpl(SDL_Event* event);

bool HostInputWaitEvent(SDL_Event* event) {
	ApplyCursorPolicy(false);
	const bool has_event = HostInputWaitEventImpl(event);
	if (has_event && event->type == SDL_EVENT_KEY_DOWN && event->key.repeat == 0) g_kst.keys_raw++; // [mouse] diagnostics
	ApplyCursorPolicy(has_event && IsCursorResetEvent(*event));
	return has_event;
}

static bool HostInputWaitEventImpl(SDL_Event* event) {
	if (KbmOn() || g_kbm.captured) {
		const bool want = KbmWantCapture(g_mouse_window) && !g_mouse.enabled;
		KbmSetCapture(g_mouse_window, want);
		KbmStatsTick(SDL_GetTicks(), want);
		int        timeout = -1;
		const auto now     = SDL_GetTicks();
		for (int i = 0; i < 2; i++) {
			if (g_kbm.wheel_release_at[i] != 0) {
				if (now >= g_kbm.wheel_release_at[i]) {
					KbmPress(SDLK_UNKNOWN, i == 0 ? KBM_WHEEL_UP : KBM_WHEEL_DOWN, false);
					g_kbm.wheel_release_at[i] = 0;
				} else {
					timeout = timeout < 0 ? static_cast<int>(g_kbm.wheel_release_at[i] - now)
					                      : std::min(timeout, static_cast<int>(g_kbm.wheel_release_at[i] - now));
				}
			}
		}
		if (g_kbm.captured) {
			const uint64_t ns = SDL_GetTicksNS();
			if (g_kbm.last_ns == 0 || ns >= g_kbm.last_ns + KBM_SAMPLE_MS * 1000000ull) KbmSample(ns);
			timeout = timeout < 0 ? KBM_SAMPLE_MS : std::min(timeout, KBM_SAMPLE_MS);
		} else {
			// Menus open: a 250 ms check is enough to take the mouse back when they close.
			timeout = timeout < 0 ? 250 : std::min(timeout, 250);
		}
		if (!g_mouse.enabled) {
			return SDL_WaitEventTimeout(event, timeout);
		}
	}
	int timeout = -1;
	if (!g_mouse.enabled || SDL_GetKeyboardFocus() != g_mouse_window) {
		g_mouse.next_poll = 0;
		CenterMouseStick();
	} else {
		if (g_mouse.next_poll == 0) {
			SDL_GetRelativeMouseState(nullptr, nullptr);
			g_mouse.next_poll = SDL_GetTicks() + MOUSE_POLL_INTERVAL_MS;
		}
		timeout = PollMouse(SDL_GetTicks());
	}

	// Port menus can open without an event reaching here: wake up to re-check the cursor.
	timeout = timeout < 0 ? 250 : std::min(timeout, 250);
	const bool has_event = SDL_WaitEventTimeout(event, timeout);

	if (has_event && event->type == SDL_EVENT_WINDOW_FOCUS_LOST &&
	    event->window.windowID == SDL_GetWindowID(g_mouse_window)) {
		g_mouse.next_poll = 0;
		CenterMouseStick();
	}
	return has_event;
}

} // namespace Libs::Graphics
