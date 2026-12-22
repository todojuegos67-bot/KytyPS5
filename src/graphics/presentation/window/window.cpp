#include "graphics/presentation/window.h"

#include "SDL.h"
#include "SDL_error.h"
#include "SDL_events.h"
#include "SDL_filesystem.h"
#include "SDL_gamecontroller.h"
#include "SDL_hints.h"
#include "SDL_joystick.h"
#include "SDL_keyboard.h"
#include "SDL_keycode.h"
#include "SDL_mouse.h"
#include "SDL_pixels.h"
#include "SDL_rwops.h"
#include "SDL_stdinc.h"
#include "SDL_surface.h"
#include "SDL_syswm.h"
#include "SDL_thread.h"
#include "SDL_touch.h"
#include "SDL_video.h"
#include "SDL_vulkan.h"
#include "common/assert.h"
#include "local/port-live.h" // // Traído de todojuegos67-bot/kytyps5 (GPL-2)
#include "common/common.h"
#include "common/emulatorConfig.h"
#include "common/file.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "common/stringUtils.h"
#include "common/systemInfo.h"
#include "common/threads.h"
#include "common/timer.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/render.h"
#include "loader/demonsSoulsWarp.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/vulkanCommon.h"
#include "graphics/presentation/presenter.h"
#include "graphics/presentation/renderDoc.h"
#include "frame-gen.h"
#include "local-platform.h"
#include "perf-overlay.h"
#include "startup-progress.h"
#include "graphics/presentation/systemOverlay.h"
#include "graphics/presentation/window/hostInput.h"
#include "graphics/presentation/window/startupProgress.h"
#include "graphics/presentation/window/windowInternal.h"
#include "frame-gen.h"
#include "kytyGitVersion.h"
#include "libs/controller.h"
#include "local/iconos-botones.h" // Traído de todojuegos67-bot/kytyps5 (GPL-2): el tipo de mando para los iconos
#include "loader/systemContent.h"

#include <unordered_map>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fmt/format.h>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>
#include <vulkan/vk_platform.h>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_SIMD
#include "stb_image.h"

// IWYU pragma: no_include <intrin.h>

#define KYTY_ENABLE_DEBUG_PRINTF
#define KYTY_DBG_INPUT

namespace Libs::Graphics {

struct EventKeyboard {
	bool     down;
	bool     up;
	bool     pressed;
	bool     released;
	bool     repeat;
	int      scan_code;
	int      key_code;
	uint16_t mod;
	double   timestamp_seconds;
};

static uint32_t ControllerButtonToPadButton(int button) {
	switch (button) {
		case SDL_CONTROLLER_BUTTON_A: return Controller::PAD_BUTTON_CROSS;
		case SDL_CONTROLLER_BUTTON_B: return Controller::PAD_BUTTON_CIRCLE;
		case SDL_CONTROLLER_BUTTON_X: return Controller::PAD_BUTTON_SQUARE;
		case SDL_CONTROLLER_BUTTON_Y: return Controller::PAD_BUTTON_TRIANGLE;
		case SDL_CONTROLLER_BUTTON_START: return Controller::PAD_BUTTON_OPTIONS;
		case SDL_CONTROLLER_BUTTON_LEFTSTICK: return Controller::PAD_BUTTON_L3;
		case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return Controller::PAD_BUTTON_R3;
		case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return Controller::PAD_BUTTON_L1;
		case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return Controller::PAD_BUTTON_R1;
		case SDL_CONTROLLER_BUTTON_DPAD_UP: return Controller::PAD_BUTTON_UP;
		case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return Controller::PAD_BUTTON_DOWN;
		case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return Controller::PAD_BUTTON_LEFT;
		case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return Controller::PAD_BUTTON_RIGHT;
		case SDL_CONTROLLER_BUTTON_TOUCHPAD: return Controller::PAD_BUTTON_TOUCH_PAD;
		default: return 0;
	}
}

static Controller::Axis ControllerAxisFromSdl(int axis_id) {
	switch (axis_id) {
		case SDL_CONTROLLER_AXIS_LEFTX: return Controller::Axis::LeftX;
		case SDL_CONTROLLER_AXIS_LEFTY: return Controller::Axis::LeftY;
		case SDL_CONTROLLER_AXIS_RIGHTX: return Controller::Axis::RightX;
		case SDL_CONTROLLER_AXIS_RIGHTY: return Controller::Axis::RightY;
		case SDL_CONTROLLER_AXIS_TRIGGERLEFT: return Controller::Axis::TriggerLeft;
		case SDL_CONTROLLER_AXIS_TRIGGERRIGHT: return Controller::Axis::TriggerRight;
		default: return Controller::Axis::AxisMax;
	}
}

static bool ControllerAxisIsTrigger(int axis_id) {
	return axis_id == SDL_CONTROLLER_AXIS_TRIGGERLEFT ||
	       axis_id == SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
}

static int ControllerAxisValueFromSdl(int axis_id, int axis_value) {
	return ControllerAxisIsTrigger(axis_id)
	           ? Controller::controller_get_axis(0, SDL_JOYSTICK_AXIS_MAX, axis_value)
	           : Controller::controller_get_axis(SDL_JOYSTICK_AXIS_MIN, SDL_JOYSTICK_AXIS_MAX,
	                                             axis_value);
}

// The sticks of a pad other than a PlayStation one, whose sticks rest a few percent off centre (more as they wear): a
// round dead zone of KYTY_PAD_DEADZONE percent of the range (12 by default, 0 none), the rest stretched to the full
// range, which the stick reaches at KYTY_PAD_DEADZONE_OUTER percent of it (90 by default). On an Xbox pad the character
// kept walking slowly after a run let go (issue #236); with the dead zone stretched to the edge alone, a stick pushed all
// the way (a little under its full range at some angles) lost the run more easily. PlayStation pads are passed as they
// are, to the game's own dead zone as on a PS5; so is the Steam Deck build's pad (Steam Input has one).
static int PadDeadZonePercent() {
	static const int percent = [] {
#if defined(KYTY_STEAM_DECK)
		const int fallback = 0;
#else
		const int fallback = 12;
#endif
		const char* value = std::getenv("KYTY_PAD_DEADZONE");
		return value != nullptr && *value != '\0' ? std::clamp(std::atoi(value), 0, 50) : fallback;
	}();
	return percent;
}

static int PadOuterPercent() {
	static const int percent = [] {
		const char* value = std::getenv("KYTY_PAD_DEADZONE_OUTER");
		return value != nullptr && *value != '\0' ? std::clamp(std::atoi(value), 60, 100) : 90;
	}();
	return percent;
}

// Traído de todojuegos67-bot/kytyps5 (GPL-2). pad-dz (23-11): a dead zone per stick and per pad, fused with the
// fork's round one above. Without KYTY_PAD_DEADZONE: XInput pads (Xbox 360 / One / Series, any pad in an XInput slot)
// get XInput's recommended ones (XINPUT_GAMEPAD_LEFT/RIGHT_THUMB_DEADZONE 7849/8689 of 32767), any other non-PlayStation
// pad (DirectInput: 360 clones, generic USB, Switch) 15%; KYTY_PAD_DEADZONE=<percent> sets both sticks of every pad.
// Rest calibration on the first read of each pad: a stick axis resting up to 28% off centre has that rest as its centre;
// one resting at an end (beyond 75%: a trigger taken for a stick by a bad mapping) is held at centre until it ever passes
// the middle. Logged once per pad as [mando].
struct PadStickCal {
	double dz[2]     = {0.0, 0.0};
	double center[4] = {0.0, 0.0, 0.0, 0.0};
	bool   dead[4]   = {false, false, false, false};
};

static PadStickCal& PadStickCalFor(int id, SDL_GameController* pad, bool* fresh) {
	static std::unordered_map<int, PadStickCal> cals; // (the SDL event thread only)
	auto it = cals.find(id);
	*fresh  = it == cals.end();
	if (!*fresh) return it->second;
	PadStickCal c;
	const auto  type   = SDL_GameControllerGetType(pad);
	const bool  xinput = type == SDL_CONTROLLER_TYPE_XBOX360 || type == SDL_CONTROLLER_TYPE_XBOXONE ||
	                    SDL_GameControllerGetPlayerIndex(pad) >= 0;
	const char* env    = std::getenv("KYTY_PAD_DEADZONE");
	if (env != nullptr && *env != '\0') {
		c.dz[0] = c.dz[1] = PadDeadZonePercent() / 100.0;
	} else if (PadDeadZonePercent() == 0) {
		c.dz[0] = c.dz[1] = 0.0; // (Steam Deck build: Steam Input has its own)
	} else if (xinput) {
		c.dz[0] = 7849.0 / 32767.0;
		c.dz[1] = 8689.0 / 32767.0;
	} else {
		c.dz[0] = c.dz[1] = 0.15;
	}
	static const SDL_GameControllerAxis axes[4] = {SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY,
	                                               SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY};
	int rest[4] {};
	for (int i = 0; i < 4; i++) {
		rest[i]       = SDL_GameControllerGetAxis(pad, axes[i]);
		const int mag = std::abs(rest[i]);
		if (mag > 24576) {
			c.dead[i] = true;
		} else if (mag > 600 && mag <= 9175) {
			c.center[i] = rest[i];
		}
	}
	const char* name = SDL_GameControllerName(pad);
	std::printf("[mando] %s: zona muerta izq %.0f%%, der %.0f%%, exterior %d%% | reposo izq %d,%d der %d,%d%s\n",
	            name != nullptr ? name : "mando", c.dz[0] * 100.0, c.dz[1] * 100.0, PadOuterPercent(), rest[0], rest[1],
	            rest[2], rest[3],
	            (c.dead[0] || c.dead[1] || c.dead[2] || c.dead[3]) ? " | eje en un extremo: ignorado hasta pasar por el centro"
	            : (c.center[0] != 0 || c.center[1] != 0 || c.center[2] != 0 || c.center[3] != 0) ? " | centro recalibrado"
	                                                                                             : "");
	std::fflush(stdout);
	return cals.emplace(id, c).first->second;
}

// The stick of `axis_id` with the dead zone, both its axes set (PadStickCal, PadOuterPercent); false: as it is.
static bool SetStickWithDeadZone(int id, int axis_id) {
	if (ControllerAxisIsTrigger(axis_id)) return false;
	auto* pad = SDL_GameControllerFromInstanceID(id);
	if (pad == nullptr) return false;
	const auto type = SDL_GameControllerGetType(pad);
	if (type == SDL_CONTROLLER_TYPE_PS3 || type == SDL_CONTROLLER_TYPE_PS4 || type == SDL_CONTROLLER_TYPE_PS5) return false;
	bool  fresh = false;
	auto& cal   = PadStickCalFor(id, pad, &fresh);
	const bool left   = axis_id == SDL_CONTROLLER_AXIS_LEFTX || axis_id == SDL_CONTROLLER_AXIS_LEFTY;
	const int  ix     = left ? 0 : 2;
	const auto axis_x = left ? SDL_CONTROLLER_AXIS_LEFTX : SDL_CONTROLLER_AXIS_RIGHTX;
	const auto axis_y = left ? SDL_CONTROLLER_AXIS_LEFTY : SDL_CONTROLLER_AXIS_RIGHTY;
	double     raw[2] = {static_cast<double>(SDL_GameControllerGetAxis(pad, axis_x)),
	                     static_cast<double>(SDL_GameControllerGetAxis(pad, axis_y))};
	for (int k = 0; k < 2; k++) {
		if (cal.dead[ix + k] && std::abs(raw[k]) < 8192.0) cal.dead[ix + k] = false; // (passed the middle: a real stick)
		raw[k] = cal.dead[ix + k] ? 0.0 : raw[k] - cal.center[ix + k];
	}
	const double dead = cal.dz[left ? 0 : 1];
	if (dead <= 0.0 && cal.center[ix] == 0 && cal.center[ix + 1] == 0 && !cal.dead[ix] && !cal.dead[ix + 1]) return false;
	double x = raw[0], y = raw[1];
	// (pad-snap, traído de todojuegos67-bot/kytyps5, GPL-2) An Xbox 360 stick pushed straight forward reads 10-20%
	// sideways (its round gate, a worn stick): within KYTY_PAD_SNAP degrees (default 12, 0 off) of up/down/left/right
	// the small axis is zeroed, so the character goes straight.
	{
		static const double snap = [] {
			const char*  v = std::getenv("KYTY_PAD_SNAP");
			const double d = v != nullptr && *v != '\0' ? std::clamp(std::atof(v), 0.0, 30.0) : 12.0;
			return std::tan(d * 3.14159265358979 / 180.0);
		}();
		if (std::abs(x) <= std::abs(y) * snap) x = 0.0;
		else if (std::abs(y) <= std::abs(x) * snap) y = 0.0;
	}
	const double radius = std::sqrt(x * x + y * y) / SDL_JOYSTICK_AXIS_MAX;
	const double outer  = std::max(dead + 0.05, PadOuterPercent() / 100.0);
	const double scale  = radius <= dead || radius <= 0.0 ? 0.0 : std::min(1.0, (radius - dead) / (outer - dead)) / radius;
	const auto   value  = [&](double v) {
        return static_cast<int>(std::clamp(std::lround(v * scale), long {SDL_JOYSTICK_AXIS_MIN}, long {SDL_JOYSTICK_AXIS_MAX}));
	};
	Controller::SetAxis(id, ControllerAxisFromSdl(axis_x), ControllerAxisValueFromSdl(axis_x, value(x)));
	Controller::SetAxis(id, ControllerAxisFromSdl(axis_y), ControllerAxisValueFromSdl(axis_y, value(y)));
	// KYTY_PAD_LOG=1: each stick event, raw and what the game gets, at most 10 lines a second.
	static const bool pad_log = [] {
		const char* v = std::getenv("KYTY_PAD_LOG");
		return v != nullptr && *v == '1';
	}();
	if (pad_log) {
		static uint64_t last_ms = 0;
		if (const auto now = SDL_GetTicks64(); now - last_ms >= 100) {
			last_ms = now;
			std::printf("[pad-log] mando %d stick %s: crudo %d,%d centro %.0f,%.0f -> %d,%d\n", id, left ? "izq" : "der",
			            SDL_GameControllerGetAxis(pad, axis_x), SDL_GameControllerGetAxis(pad, axis_y), cal.center[ix],
			            cal.center[ix + 1], value(x), value(y));
			std::fflush(stdout);
		}
	}
	return true;
}

struct EventMouse {
	bool   down;
	bool   up;
	bool   left;
	bool   middle;
	bool   right;
	bool   x1;
	bool   x2;
	bool   touch;
	bool   pressed;
	bool   released;
	int    num_of_clicks;
	bool   wheel;
	int    x;
	int    y;
	bool   motion;
	int    motion_x;
	int    motion_y;
	double timestamp_seconds;
};

struct EventFinger {
	bool   down;
	bool   up;
	bool   motion;
	int    touch_id;
	int    finger_id;
	float  x;
	float  y;
	float  dx;
	float  dy;
	float  pressure;
	double timestamp_seconds;
};

struct EventController {
	int    id;
	int    button;
	int    axis_id;
	int    axis_value;
	bool   down;
	bool   up;
	bool   added;
	bool   removed;
	bool   remapped;
	bool   axis;
	bool   pressed;
	bool   released;
	double timestamp_seconds;
	// A press: how long its event waited in SDL's queue for this thread, ms (Controller::SetButton's input timing).
	uint32_t queued_ms;
};

enum class DisplayOrientation {
	Unknown,   /* The display orientation can't be determined */
	Landscape, /* The display is in landscape mode, with the right side up, relative to portrait
	              mode */
	LandscapeFlipped, /* The display is in landscape mode, with the left side up, relative to
	                     portrait mode */
	Portrait,         /* The display is in portrait mode */
	PortraitFlipped,  /* The display is in portrait mode, upside down */

	DisplayEventOrientation = 0xF0
};

struct EventDisplay {
	DisplayOrientation orientation;
};

constexpr uint32_t KYTY_SDL_BUTTON_LMASK  = SDL_BUTTON_LMASK;  // NOLINT(hicpp-signed-bitwise)
constexpr uint32_t KYTY_SDL_BUTTON_MMASK  = SDL_BUTTON_MMASK;  // NOLINT(hicpp-signed-bitwise)
constexpr uint32_t KYTY_SDL_BUTTON_RMASK  = SDL_BUTTON_RMASK;  // NOLINT(hicpp-signed-bitwise)
constexpr uint32_t KYTY_SDL_BUTTON_X1MASK = SDL_BUTTON_X1MASK; // NOLINT(hicpp-signed-bitwise)
constexpr uint32_t KYTY_SDL_BUTTON_X2MASK = SDL_BUTTON_X2MASK; // NOLINT(hicpp-signed-bitwise)

namespace {

std::unique_ptr<WindowContext> g_window;
std::atomic<uint32_t>          g_output_width {0}, g_output_height {0}; // WindowOutputSize

} // namespace

constexpr const char* KYTY_SDL_WINDOW_CAPTION = "Game";
constexpr int KYTY_SDL_WINDOWPOS_CENTERED = SDL_WINDOWPOS_CENTERED; /*NOLINT(hicpp-signed-bitwise)*/

static void SetPause(WindowLoopState& game, bool flag) {
	LOGF("Pause: %s\n", flag ? "true" : "false");

	game.paused.store(flag, std::memory_order_release);
}

static void GameEventQuit(WindowLoopState& game) {
	LOGF("Event: quit\n");

	game.need_exit = true;
}

static void GameEventTerminate(WindowLoopState& game) {
	LOGF("Event: terminate\n");

	game.need_exit = true;
}

static void ToggleDesktopFullscreen() {
	if (g_window == nullptr || g_window->window == nullptr) {
		return;
	}

	const auto flags = static_cast<uint32_t>(SDL_GetWindowFlags(g_window->window));
	const bool fullscreen =
	    (flags & static_cast<uint32_t>(SDL_WINDOW_FULLSCREEN_DESKTOP)) != 0u;
	const auto mode =
	    fullscreen ? 0u : static_cast<uint32_t>(SDL_WINDOW_FULLSCREEN_DESKTOP);
	FrameGen::WindowChanging(true);
	if (SDL_SetWindowFullscreen(g_window->window, mode) != 0) {
		LOGF("Toggle fullscreen failed: %s\n", SDL_GetError());
	} else if (g_window->presenter != nullptr) {
		// (A full screen of the window's own size changes nothing a present reports; FSR's frame generation swapchain
		// then kept presenting to the window it had: the picture froze, issue #174.)
		g_window->presenter->RequestSwapchainRecreate();
	}
	FrameGen::WindowChanging(false);
}

static void GameEventKeyboard(WindowLoopState& game, const EventKeyboard& key) {
	static SDL_Keycode fullscreen_key = SDLK_UNKNOWN;

#ifdef KYTY_DBG_INPUT
	LOGF("Key: time = %.04f, %s%s, %s%s, %s, scan = %d, key = %d, mod = %04" PRIx16 "\n",
	     key.timestamp_seconds, (key.down ? "down" : ""), (key.up ? "up" : ""),
	     (key.pressed ? "pressed" : ""), (key.released ? "released" : ""),
	     (key.repeat ? "repeat" : ""), key.scan_code, key.key_code, key.mod);
#endif

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS || KYTY_PLATFORM == KYTY_PLATFORM_LINUX
	if (key.down) {
		switch (key.key_code) {
			// Space pauses and resumes, unless the keymap gives it to the game or the default keys do not count (the Steam
			// Deck build: Steam's desktop layout sends Space for one of the Deck's buttons, and a press of it left the game
			// paused, its picture frozen, 10-28); the Pause key always does.
			case SDLK_SPACE:
				// (Traído de todojuegos67-bot/kytyps5, GPL-2) KYTY_KBM: Space is a game key (roll), not pause.
				if (!HostInputKbmEnabled() && !HostInputMapsKey(SDLK_SPACE) && HostInputDefaultKeysUsed())
					SetPause(game, !game.paused.load(std::memory_order_acquire));
				break;
			case SDLK_PAUSE: SetPause(game, !game.paused.load(std::memory_order_acquire)); break;
			// F8: the emulator's overlay off, the frame rate, detailed, off... (it starts as the launcher's Overlay).
			case SDLK_F8:
				if (!key.repeat) {
					PerfOverlay::CycleLevel();
				}
				break;
			case SDLK_F11:
				if (!key.repeat) {
					ToggleDesktopFullscreen();
				}
				break;
			case SDLK_RETURN:
			case SDLK_KP_ENTER:
				if (!key.repeat && (key.mod & KMOD_ALT) != 0) {
					ToggleDesktopFullscreen();
					fullscreen_key = key.key_code;
				}
				break;
			default: break;
		}
	}

#endif

	const bool fullscreen_key_event =
	    fullscreen_key != SDLK_UNKNOWN && key.key_code == fullscreen_key;
	if (fullscreen_key_event && key.up) {
		fullscreen_key = SDLK_UNKNOWN;
	}
	if ((key.down || key.up) && !key.repeat && !fullscreen_key_event) {
		HostInputKey(key.key_code, key.down);
	}
}

static void GameEventMouse([[maybe_unused]] const EventMouse& mb) {
	// Traído de todojuegos67-bot/kytyps5 (GPL-2). KYTY_KBM (o F7): the motion goes to the mouse camera (not logged).
	if (mb.motion && !mb.touch && HostInputMouseMotion(mb.motion_x, mb.motion_y)) return;
#ifdef KYTY_DBG_INPUT
	if (mb.wheel) {
		LOGF("Mouse wheel: time = %.04f, %s[%d, %d]\n", mb.timestamp_seconds,
		     (mb.touch ? "touch, " : ""), mb.x, mb.y);
	} else if (mb.motion) {
		LOGF("Mouse motion: time = %.04f, %s%s%s%s%s%s, [%d, %d], (%d, %d)\n", mb.timestamp_seconds,
		     (mb.left ? "left" : ""), (mb.middle ? "middle" : ""), (mb.right ? "right" : ""),
		     (mb.x1 ? "x1" : ""), (mb.x2 ? "x2" : ""), (mb.touch ? "_touch" : ""), mb.x, mb.y,
		     mb.motion_x, mb.motion_y);
	} else {
		LOGF("Mouse click: time = %.04f, %d, %s%s%s%s%s%s, %s%s, %s%s, [%d, %d]\n",
		     mb.timestamp_seconds, mb.num_of_clicks, (mb.left ? "left" : ""),
		     (mb.middle ? "middle" : ""), (mb.right ? "right" : ""), (mb.x1 ? "x1" : ""),
		     (mb.x2 ? "x2" : ""), (mb.touch ? "_touch" : ""), (mb.down ? "down" : ""),
		     (mb.up ? "up" : ""), (mb.pressed ? "pressed" : ""), (mb.released ? "released" : ""),
		     mb.x, mb.y);
	}
#endif

	if (mb.down || mb.up) {
		uint8_t mouse_button = 0;
		if (mb.left) {
			mouse_button = SDL_BUTTON_LEFT;
		} else if (mb.middle) {
			mouse_button = SDL_BUTTON_MIDDLE;
		} else if (mb.right) {
			mouse_button = SDL_BUTTON_RIGHT;
		} else if (mb.x1) {
			mouse_button = SDL_BUTTON_X1;
		} else if (mb.x2) {
			mouse_button = SDL_BUTTON_X2;
		}

		HostInputMouseButton(mouse_button, mb.down);
	}
}

static void GameEventFinger([[maybe_unused]] const EventFinger& f) {
#ifdef KYTY_DBG_INPUT
	if (f.motion) {
		LOGF("Finger motion: time = %.04f, %d, %d, (x,y) = [%f, %f], (dx,dy) = [%f, %f], pressure "
		     "= %f\n",
		     f.timestamp_seconds, f.touch_id, f.finger_id, f.x, f.y, f.dx, f.dy, f.pressure);
	} else {
		LOGF("Finger press: time = %.04f, %d, %d, %s%s, (x,y) = [%f, %f], (dx,dy) = [%f, %f], "
		     "pressure = %f\n",
		     f.timestamp_seconds, f.touch_id, f.finger_id, (f.down ? "down" : ""),
		     (f.up ? "up" : ""), f.x, f.y, f.dx, f.dy, f.pressure);
	}
#endif
}

// The PS button (an Xbox pad's Guide button) held for two seconds quits, as Close Game on the PS5's home screen (issue
// #203: pads and Steam Big Picture had no way out): the game has no use for it, and a short press does nothing. With
// KYTY_PAD_QUIT=backstart (or both) so do Back and Start held together (an Xbox pad's View and Menu, a PlayStation pad's
// Create and Options), for a pad whose Guide button Steam or Windows' Game Bar takes; not by default, since some pads
// switch their own mode (XInput, Switch) on that hold. off: neither. A pad that leaves cancels its holds.
static SDL_TimerID g_quit_hold = 0, g_quit_combo = 0;

static uint32_t QuitAfterHold(uint32_t /*interval*/, void* what) {
	LOGF("Controller: %s held for 2 s, quitting\n", static_cast<const char*>(what));
	SDL_Event quit {};
	quit.type = SDL_QUIT;
	(void)SDL_PushEvent(&quit);
	return 0;
}

static bool PadQuits(bool combo) {
	static const std::string_view mode = [] {
		const char* value = std::getenv("KYTY_PAD_QUIT");
		return std::string_view(value != nullptr ? value : "guide");
	}();
	return combo ? mode == "backstart" || mode == "both" : mode != "off" && mode != "backstart";
}

static void CancelQuitHolds() {
	for (auto* timer: {&g_quit_hold, &g_quit_combo}) {
		if (*timer != 0) (void)SDL_RemoveTimer(*timer);
		*timer = 0;
	}
}

// Traído de todojuegos67-bot/kytyps5 (GPL-2): el mapa de botones del mando (Mapear mando, KYTY_PAD_MAP), en vivo.
// KYTY_PAD_MAP (opt-in; unset: the table above): "a=Cross;b=Circle;lefttrigger=L2;back=TouchPad;...". The left side
// is SDL's gamecontroller name (a b x y back guide start leftstick rightstick leftshoulder rightshoulder dpup dpdown
// dpleft dpright misc1 paddle1..4 touchpad, and lefttrigger/righttrigger); the right side the PS5 control (Cross
// Circle Square Triangle L1 R1 L2 R2 L3 R3 Options TouchPad Up Down Left Right) or None. Unlisted inputs keep theirs.
struct PadRemap {
	bool     active = false;
	uint32_t button[SDL_CONTROLLER_BUTTON_MAX] {};
	uint32_t trigger[2] {Controller::PAD_BUTTON_L2, Controller::PAD_BUTTON_R2};
	bool     trigger_down[2] {};
};

static uint32_t PadTargetFromName(std::string_view name, bool* ok) {
	static constexpr std::pair<std::string_view, uint32_t> names[] = {
	    {"Cross", Controller::PAD_BUTTON_CROSS},       {"Circle", Controller::PAD_BUTTON_CIRCLE},
	    {"Square", Controller::PAD_BUTTON_SQUARE},     {"Triangle", Controller::PAD_BUTTON_TRIANGLE},
	    {"L1", Controller::PAD_BUTTON_L1},             {"R1", Controller::PAD_BUTTON_R1},
	    {"L2", Controller::PAD_BUTTON_L2},             {"R2", Controller::PAD_BUTTON_R2},
	    {"L3", Controller::PAD_BUTTON_L3},             {"R3", Controller::PAD_BUTTON_R3},
	    {"Options", Controller::PAD_BUTTON_OPTIONS},   {"TouchPad", Controller::PAD_BUTTON_TOUCH_PAD},
	    {"Up", Controller::PAD_BUTTON_UP},             {"Down", Controller::PAD_BUTTON_DOWN},
	    {"Left", Controller::PAD_BUTTON_LEFT},         {"Right", Controller::PAD_BUTTON_RIGHT},
	    {"None", 0},
	};
	for (const auto& [n, v]: names) {
		if (n == name) {
			*ok = true;
			return v;
		}
	}
	*ok = false;
	return 0;
}

static PadRemap BuildPadRemap(const char* text) {
	PadRemap r;
	for (int i = 0; i < SDL_CONTROLLER_BUTTON_MAX; i++) r.button[i] = ControllerButtonToPadButton(i);
	if (text == nullptr || *text == '\0') return r;
	r.active              = true;
	std::string_view list = text;
	while (!list.empty()) {
		const auto end   = list.find(';');
		const auto entry = list.substr(0, end);
		list             = end == std::string_view::npos ? std::string_view {} : list.substr(end + 1);
		const auto eq    = entry.find('=');
		if (eq == std::string_view::npos) continue;
		const std::string source(entry.substr(0, eq));
		bool              ok     = false;
		const uint32_t    target = PadTargetFromName(entry.substr(eq + 1), &ok);
		if (!ok) {
			LOGF("KYTY_PAD_MAP: unknown target in '%s'\n", std::string(entry).c_str());
		} else if (source == "lefttrigger" || source == "righttrigger") {
			r.trigger[source == "lefttrigger" ? 0 : 1] = target;
		} else if (const auto b = SDL_GameControllerGetButtonFromString(source.c_str());
		           b != SDL_CONTROLLER_BUTTON_INVALID) {
			r.button[b] = target;
		} else {
			LOGF("KYTY_PAD_MAP: unknown input in '%s'\n", std::string(entry).c_str());
		}
	}
	LOGF("KYTY_PAD_MAP: %s\n", text);
	return r;
}

// (remap-f2) The F2 menu's "Mapear mando" changes the map live (HostPadMapSetLive, present thread): the window thread
// (the only one that reads the map) takes the new text at its next pad event.
static std::mutex        g_pad_live_mutex;
static std::string       g_pad_live_text;
static std::atomic<bool> g_pad_live_pending {false};

void HostPadMapSetLive(const char* map) {
	std::scoped_lock lock(g_pad_live_mutex);
	g_pad_live_text = map != nullptr ? map : "";
	g_pad_live_pending.store(true, std::memory_order_release);
}

static PadRemap& GetPadRemap() {
	static PadRemap remap = BuildPadRemap(std::getenv("KYTY_PAD_MAP"));
	if (g_pad_live_pending.exchange(false, std::memory_order_acquire)) {
		std::string text;
		{
			std::scoped_lock lock(g_pad_live_mutex);
			text = g_pad_live_text;
		}
		remap = BuildPadRemap(text.c_str());
		if (!remap.active) LOGF("KYTY_PAD_MAP: (default buttons)\n");
	}
	return remap;
}

// A remapped press: L2/R2 as a full trigger pull (the game reads the analog value too).
static void PadRemapPress(int id, uint32_t target, bool down) {
	if (target == Controller::PAD_BUTTON_L2) {
		Controller::SetAxis(id, Controller::Axis::TriggerLeft, down ? 255 : 0);
	} else if (target == Controller::PAD_BUTTON_R2) {
		Controller::SetAxis(id, Controller::Axis::TriggerRight, down ? 255 : 0);
	} else if (target != 0) {
		Controller::SetButton(id, target, down);
	}
}

// A pad at a device index opened once and connected (a pad mapped late is opened by GenericJoystickAdded; its
// "controller added", if one still comes, finds it open).
static void OpenPadAt(int index) {
	{ // Traído de todojuegos67-bot/kytyps5 (GPL-2). (iconos-xbox) The last pad seen: PlayStation's (DualSense / DualShock) or another (XInput, Xbox...).
		const auto type = SDL_GameControllerTypeForIndex(index);
		if (type != SDL_CONTROLLER_TYPE_UNKNOWN || SDL_IsGameController(index) == SDL_TRUE)
			ButtonIcons::g_pad_kind = SDL_JoystickGetDeviceVendor(index) == 0x054C || type == SDL_CONTROLLER_TYPE_PS3 || type == SDL_CONTROLLER_TYPE_PS4 || type == SDL_CONTROLLER_TYPE_PS5
			                              ? ButtonIcons::kPs
			                              : ButtonIcons::kXbox;
	}
	const SDL_JoystickID instance = SDL_JoystickGetDeviceInstanceID(index);
	if (instance >= 0 && SDL_GameControllerFromInstanceID(instance) != nullptr) {
		Controller::Connect(instance);
		return;
	}
	if (auto* pad = SDL_GameControllerOpen(index); pad != nullptr) {
		const int id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad));
		Controller::Connect(id);
		// (pad-dz) The sticks' rest read now, at rest (the pad just opened: its first report); PlayStation pads untouched.
		const auto type = SDL_GameControllerGetType(pad);
		if (type != SDL_CONTROLLER_TYPE_PS3 && type != SDL_CONTROLLER_TYPE_PS4 && type != SDL_CONTROLLER_TYPE_PS5) {
			SDL_GameControllerUpdate();
			bool fresh = false;
			(void)PadStickCalFor(id, pad, &fresh);
		}
	} else {
		LOGF("Controller %d could not be opened: %s\n", index, SDL_GetError());
		std::printf("[pad] el mando %d no se pudo abrir: %s\n", index, SDL_GetError());
		std::fflush(stdout);
	}
}

static void GameEventController([[maybe_unused]] const EventController& f) {
	// (A new mapping for a connected controller, e.g. from Steam: its buttons arrive mapped from then on.)
	if (f.remapped) {
		return;
	}

	if (f.removed) CancelQuitHolds();
	if (f.button == SDL_CONTROLLER_BUTTON_GUIDE && (f.down || f.up) && PadQuits(false)) {
		if (f.down && g_quit_hold == 0)
			g_quit_hold = SDL_AddTimer(2000, QuitAfterHold, const_cast<char*>("the PS button"));
		if (f.up && g_quit_hold != 0) {
			(void)SDL_RemoveTimer(g_quit_hold);
			g_quit_hold = 0;
		}
	}
	if ((f.button == SDL_CONTROLLER_BUTTON_BACK || f.button == SDL_CONTROLLER_BUTTON_START) && (f.down || f.up) &&
	    PadQuits(true)) {
		auto*      pad  = SDL_GameControllerFromInstanceID(f.id);
		const bool both = f.down && pad != nullptr && SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_BACK) != 0 &&
		                  SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_START) != 0;
		if (both && g_quit_combo == 0)
			g_quit_combo = SDL_AddTimer(2000, QuitAfterHold, const_cast<char*>("Back and Start"));
		if (f.up && g_quit_combo != 0) {
			(void)SDL_RemoveTimer(g_quit_combo);
			g_quit_combo = 0;
		}
	}

#ifdef KYTY_DBG_INPUT
	if (f.added || f.removed) {
		LOGF("Controller %s: %d, time = %.04f\n", (f.added ? "added" : "removed"), f.id,
		     f.timestamp_seconds);
	} else if (f.axis) {
		LOGF("Controller axis: %d, axis = %d, value = %d, time = %.04f\n", f.id, f.axis_id,
		     f.axis_value, f.timestamp_seconds);
	} else {
		LOGF("Controller button: "
		     "%d, %s%s, %s%s, button = %d, time = %.04f\n",
		     f.id, (f.down ? "down" : ""), (f.up ? "up" : ""), (f.pressed ? "pressed" : ""),
		     (f.released ? "released" : ""), f.button, f.timestamp_seconds);
	}
#endif

	if (f.added) {
		// (One that cannot be opened, e.g. gone again by now, stays out: its removal is then ignored too.)
		OpenPadAt(f.id);
	}

	if (f.removed) {
		Controller::Disconnect(f.id);
		SDL_GameControllerClose(SDL_GameControllerFromInstanceID(f.id));
	}

	// (remap-back) With a map, a pad without a touch pad keeps its View / Back as the touch pad (back=None or TouchPad).
	const bool remap_buttons = (f.down || f.up) && GetPadRemap().active &&
	                           !(f.button == SDL_CONTROLLER_BUTTON_BACK &&
	                             (GetPadRemap().button[SDL_CONTROLLER_BUTTON_BACK] == 0 ||
	                              GetPadRemap().button[SDL_CONTROLLER_BUTTON_BACK] == Controller::PAD_BUTTON_TOUCH_PAD) &&
	                             [&f] {
		                             auto* pad = SDL_GameControllerFromInstanceID(static_cast<SDL_JoystickID>(f.id));
		                             return pad != nullptr && SDL_GameControllerGetNumTouchpads(pad) == 0;
	                             }());
	if (remap_buttons) {
		if (f.button >= 0 && f.button < SDL_CONTROLLER_BUTTON_MAX) PadRemapPress(f.id, GetPadRemap().button[f.button], f.down);
	} else if (f.down || f.up) {
		auto button = ControllerButtonToPadButton(f.button);
		// A pad without a touchpad (an Xbox pad's View, others' Back or Select) presses it with that button (issue #197:
		// otherwise the game's touchpad menu was out of reach); a PlayStation pad's Create button stays the system's.
		// (With a finger on the pad, as a DualSense's click comes: its touch before the click is down, lifted after it is
		// up; issue #328. The finger is on the left half, where the keyboard's Backspace presses: Demon's Souls opens the
		// half's menu, the Toolbelt on the left by default, and a click at the exact middle opens nothing: issue #332.)
		constexpr float touch_x = 0.25f;
		bool            touch   = false;
		// (select-tp, traído de todojuegos67-bot/kytyps5, GPL-2) KYTY_SELECT_TOUCHPAD=0 (mando_select_touchpad=0): off.
		static const bool select_touchpad = [] {
			const char* v = std::getenv("KYTY_SELECT_TOUCHPAD");
			return v == nullptr || *v != '0';
		}();
		if (f.button == SDL_CONTROLLER_BUTTON_BACK && select_touchpad) {
			auto*      pad  = SDL_GameControllerFromInstanceID(f.id);
			const auto type = SDL_GameControllerGetType(pad);
			if (type != SDL_CONTROLLER_TYPE_PS4 && type != SDL_CONTROLLER_TYPE_PS5) {
				button = Controller::PAD_BUTTON_TOUCH_PAD;
				touch  = true;
				static bool logged = false;
				if (f.down && !logged) {
					logged           = true;
					const char* name = pad != nullptr ? SDL_GameControllerName(pad) : nullptr;
					std::printf("Pad: %s's View/Back button pressed the touch pad's left half (type %d)\n",
					            name != nullptr ? name : "a pad", static_cast<int>(type));
				}
			}
		}
		if (touch && f.down) Controller::SetTouchPad(f.id, 0, true, touch_x, 0.5f);
		if (button != 0) {
			Controller::SetButton(f.id, button, f.down, f.queued_ms);
		}
		if (touch && f.up) Controller::SetTouchPad(f.id, 0, false, touch_x, 0.5f);
	}

	if (f.axis && GetPadRemap().active && ControllerAxisIsTrigger(f.axis_id) &&
	    GetPadRemap().trigger[f.axis_id == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? 0 : 1] !=
	        (f.axis_id == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? Controller::PAD_BUTTON_L2 : Controller::PAD_BUTTON_R2)) {
		// A trigger on another control: a press past 30%, released below 20%.
		auto&      remap = GetPadRemap();
		const int  side  = f.axis_id == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? 0 : 1;
		const int  value = ControllerAxisValueFromSdl(f.axis_id, f.axis_value);
		const bool down  = remap.trigger_down[side] ? value > 51 : value > 76;
		if (down != remap.trigger_down[side]) {
			remap.trigger_down[side] = down;
			PadRemapPress(f.id, remap.trigger[side], down);
		}
	} else if (f.axis) {
		const auto axis = ControllerAxisFromSdl(f.axis_id);
		if (axis != Controller::Axis::AxisMax && !SetStickWithDeadZone(f.id, f.axis_id)) {
			Controller::SetAxis(f.id, axis,
			                    ControllerAxisValueFromSdl(f.axis_id, f.axis_value));
		}
	}
}

// Traído de todojuegos67-bot/kytyps5 (GPL-2).
// pad-dinput (23-11): a joystick SDL has no game-controller mapping for (a DirectInput pad: 360 clones, generic USB
// pads, an old receiver in DInput mode) never became a controller: the game did not see it at all, and a wrong mapping
// from the database showed up as "the direction goes to one side". Every joystick that appears is logged with its
// DirectInput shape (axes, buttons, hats, each axis's rest), and an unmapped one gets a mapping built from that shape:
// - buttons in the 360 DirectInput order (A B X Y LB RB Back Start LS RS Guide), the d-pad from hat 0;
// - left stick a0/a1;
// - an axis resting at an end (beyond 75%) is a trigger (the first two: L2, R2);
// - 5 axes with none at an end: the 360 DirectInput layout, a2 the combined triggers (+a2 L2, -a2 R2), a3/a4 the right
//   stick;
// - otherwise the next two centered axes are the right stick, and one more centered axis with no trigger found is the
//   combined triggers.
// KYTY_PAD_DINPUT_AUTO=0: no automatic mapping (log only).
static void GenericJoystickAdded(int index) {
	SDL_Joystick* js = SDL_JoystickOpen(index);
	if (js == nullptr) {
		std::printf("[pad] joystick %d no se pudo abrir: %s\n", index, SDL_GetError());
		std::fflush(stdout);
		return;
	}
	SDL_JoystickUpdate(); // (its first report: the rest values)
	char guid[64] {};
	SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(js), guid, sizeof(guid));
	const char* name_raw = SDL_JoystickName(js);
	std::string name     = name_raw != nullptr ? name_raw : "Mando";
	for (auto& c: name) {
		if (c == ',') c = ' ';
	}
	const int  axes      = SDL_JoystickNumAxes(js);
	const int  buttons   = SDL_JoystickNumButtons(js);
	const int  hats      = SDL_JoystickNumHats(js);
	const bool mapped    = SDL_IsGameController(index) == SDL_TRUE;
	// The backend SDL reads it through: SDL2 writes it in the GUID's byte 14 ('x' XInput, 'h' HIDAPI, 'r' RawInput,
	// 'w' Windows.Gaming.Input, 'v' virtual, 's' Steam); none: DirectInput (or the platform's own driver).
	const Uint8 driver   = SDL_JoystickGetGUID(js).data[14];
	const char* backend  = driver == 'x' ? "XInput" : driver == 'h' ? "HIDAPI" : driver == 'r' ? "RawInput"
	                     : driver == 'w' ? "WGI" : driver == 'v' ? "virtual" : driver == 's' ? "Steam" : "DirectInput";
	std::vector<int> rest(static_cast<size_t>(std::max(axes, 0)));
	std::string      rest_text;
	for (int i = 0; i < axes; i++) {
		Sint16 v = 0;
		if (SDL_JoystickGetAxisInitialState(js, i, &v) != SDL_TRUE) {
			v = SDL_JoystickGetAxis(js, i);
		}
		rest[static_cast<size_t>(i)] = v;
		rest_text += " a" + std::to_string(i) + "=" + std::to_string(v);
	}
	std::printf("[pad] mando: %s (%s, GUID %s, ejes %d, botones %d, hats %d), %s\n", name.c_str(), backend, guid, axes,
	            buttons, hats, mapped ? "con mapeo de SDL" : "sin mapeo de SDL");
	std::printf("[pad]   reposo de los ejes:%s\n", rest_text.c_str());
	std::fflush(stdout);

	static const bool auto_map = [] {
		const char* v = std::getenv("KYTY_PAD_DINPUT_AUTO");
		return v == nullptr || *v != '0';
	}();
	// mando_forzar_generico (KYTY_PAD_FORCE_GENERIC=1): the shape's mapping replaces SDL's for every non-PlayStation pad
	// (an escape when the database's mapping of a pad is wrong).
	static const bool force_generic = [] {
		const char* v = std::getenv("KYTY_PAD_FORCE_GENERIC");
		return v != nullptr && *v == '1';
	}();
	const auto type   = SDL_GameControllerTypeForIndex(index);
	const bool sony   = type == SDL_CONTROLLER_TYPE_PS3 || type == SDL_CONTROLLER_TYPE_PS4 || type == SDL_CONTROLLER_TYPE_PS5;
	const bool remap  = mapped && force_generic && !sony;
	if ((mapped && !remap) || !auto_map || axes < 2 || buttons < 4) {
		SDL_JoystickClose(js);
		if (!mapped) {
			std::printf("[pad]   sin mapeo automatico (%s)\n", !auto_map ? "KYTY_PAD_DINPUT_AUTO=0" : "pocos ejes o botones");
			std::fflush(stdout);
		}
		return;
	}

	std::string map = std::string(guid) + "," + name + ",";
	static const char* const button_names[] = {"a", "b", "x", "y", "leftshoulder", "rightshoulder", "back", "start",
	                                           "leftstick", "rightstick", "guide"};
	for (int i = 0; i < buttons && i < 11; i++) {
		map += std::string(button_names[i]) + ":b" + std::to_string(i) + ",";
	}
	if (hats > 0) {
		map += "dpup:h0.1,dpright:h0.2,dpdown:h0.4,dpleft:h0.8,";
	}
	map += "leftx:a0,lefty:a1,";
	std::vector<int> ends;
	std::vector<int> centers;
	for (int i = 2; i < axes; i++) {
		(std::abs(rest[static_cast<size_t>(i)]) > 24576 ? ends : centers).push_back(i);
	}
	if (axes == 5 && ends.empty()) {
		map += "lefttrigger:+a2,righttrigger:-a2,rightx:a3,righty:a4,";
	} else {
		size_t used = 0;
		if (centers.size() >= 2) {
			map += "rightx:a" + std::to_string(centers[0]) + ",righty:a" + std::to_string(centers[1]) + ",";
			used = 2;
		}
		if (ends.size() >= 2) {
			map += "lefttrigger:a" + std::to_string(ends[0]) + ",righttrigger:a" + std::to_string(ends[1]) + ",";
		} else if (ends.size() == 1) {
			map += "lefttrigger:a" + std::to_string(ends[0]) + ",";
		} else if (centers.size() > used) {
			map += "lefttrigger:+a" + std::to_string(centers[used]) + ",righttrigger:-a" +
			       std::to_string(centers[used]) + ",";
		}
	}
	SDL_JoystickClose(js);

	if (SDL_GameControllerAddMapping(map.c_str()) < 0) {
		std::printf("[pad]   mapeo automatico rechazado: %s\n", SDL_GetError());
		std::fflush(stdout);
		return;
	}
	std::printf("[pad]   mapeo %s: %s\n", remap ? "generico forzado" : "automatico", map.c_str());
	std::fflush(stdout);
	// (A mapping added for a joystick already present sends no "controller added": it is opened here. A replaced
	// mapping reaches an open pad as "remapped", and its "controller added" is still queued.)
	if (!mapped) {
		OpenPadAt(index);
	}
}

static void GameEventLowMemory() {
	LOGF("Event: low_memory\n");
}

static void GameEventWillEnterBackground(WindowLoopState& game) {
	LOGF("Event: will_enter_background\n");

	SetPause(game, true);
}

static void GameEventDidEnterBackground() {
	LOGF("Event: did_enter_background\n");
}

static void GameEventWillEnterForeground() {
	LOGF("Event: will_enter_foreground\n");
}

static void GameEventDidEnterForeground(WindowLoopState& game) {
	LOGF("Event: did_enter_foreground\n");

	SetPause(game, false);
}

void WindowContext::Resize(uint32_t new_width, uint32_t new_height) {
	EXIT_IF(new_width == 0 || new_height == 0);
	Common::LockGuard lock(mutex);
	graphic_ctx.screen_width  = new_width;
	graphic_ctx.screen_height = new_height;
}

void WindowContext::ProcessWindowEvent(const SDL_WindowEvent& event) {
	const auto& window_event = event;
	switch (window_event.event) {
		case SDL_WINDOWEVENT_SHOWN:
			LOGF("Window %" PRIu32 " shown\n", window_event.windowID);
			break;

		case SDL_WINDOWEVENT_HIDDEN:
			LOGF("Window %" PRIu32 " hidden\n", window_event.windowID);
			break;

		case SDL_WINDOWEVENT_EXPOSED:
			LOGF("Window %" PRIu32 " exposed\n", window_event.windowID);
			break;

		case SDL_WINDOWEVENT_MOVED:
			LOGF("Window %" PRIu32 " moved to %" PRId32 ",%" PRId32 "\n", window_event.windowID,
			     window_event.data1, window_event.data2);
			break;

		case SDL_WINDOWEVENT_RESIZED:
			LOGF("Window %" PRIu32 " resized to %" PRId32 "x%" PRId32 "\n", window_event.windowID,
			     window_event.data1, window_event.data2);

			LOGF("m: %d\n", static_cast<int>(SDL_ThreadID()));
			Resize(window_event.data1, window_event.data2);

			break;

		case SDL_WINDOWEVENT_SIZE_CHANGED:
			LOGF("Window %" PRIu32 " size changed to %" PRId32 "x%" PRId32 "\n",
			     window_event.windowID, window_event.data1, window_event.data2);

			LOGF("m: %d\n", static_cast<int>(SDL_ThreadID()));
			Resize(window_event.data1, window_event.data2);

			break;

		case SDL_WINDOWEVENT_MINIMIZED:
			LOGF("Window %" PRIu32 " minimized\n", window_event.windowID);
			break;
		case SDL_WINDOWEVENT_MAXIMIZED:
			LOGF("Window %" PRIu32 " maximized\n", window_event.windowID);
			break;
		case SDL_WINDOWEVENT_RESTORED:
			LOGF("Window %" PRIu32 " restored\n", window_event.windowID);
			break;
		case SDL_WINDOWEVENT_ENTER:
			LOGF("Mouse entered window %" PRIu32 "\n", window_event.windowID);
			break;
		case SDL_WINDOWEVENT_LEAVE:
			LOGF("Mouse left window %" PRIu32 "\n", window_event.windowID);
			break;
		case SDL_WINDOWEVENT_FOCUS_GAINED:
			LOGF("Window %" PRIu32 " gained keyboard focus\n", window_event.windowID);
			HostInputFocus(true); // Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_KBM captures the mouse
			break;
		case SDL_WINDOWEVENT_FOCUS_LOST:
			LOGF("Window %" PRIu32 " lost keyboard focus\n", window_event.windowID);
			HostInputFocus(false); // and releases it (the held keys let go)
			break;
		case SDL_WINDOWEVENT_CLOSE:
			LOGF("Window %" PRIu32 " closed\n", window_event.windowID);
			break;
		default:
			LOGF("Window %" PRIu32 " got unknown event %" PRIu8 "\n", window_event.windowID,
			     window_event.event);
			break;
	}
}

void WindowContext::ProcessDisplayEvent(const SDL_DisplayEvent& display) {
	bool sdl = false;

	switch (display.event) {
		case SDL_DISPLAYEVENT_ORIENTATION: sdl = true; [[fallthrough]];
		case static_cast<Uint8>(DisplayOrientation::DisplayEventOrientation): {
			LOGF("Display %" PRIu32 "[%s] changed orientation to %d - ", display.display,
			     sdl ? "SDL" : "Kyty", static_cast<int>(display.data1));

			switch (display.data1) {
				case SDL_ORIENTATION_UNKNOWN: LOGF("UNKNOWN\n"); break;
				case SDL_ORIENTATION_LANDSCAPE: LOGF("LANDSCAPE\n"); break;
				case SDL_ORIENTATION_LANDSCAPE_FLIPPED: LOGF("LANDSCAPE_FLIPPED\n"); break;
				case SDL_ORIENTATION_PORTRAIT: LOGF("PORTRAIT\n"); break;
				case SDL_ORIENTATION_PORTRAIT_FLIPPED: LOGF("PORTRAIT_FLIPPED\n"); break;
				default: LOGF("???\n");
			}

			break;
		}
		default:
			LOGF("Display %" PRIu32 " got unknown event 0x%" PRIx8 "\n", display.display,
			     display.event);
			break;
	}
}

// Traído de todojuegos67-bot/kytyps5 (GPL-2). (iconos-teclado) The last device used, for "Iconos de botones: Automatico":
// the keyboard or the mouse (with the port's keyboard and mouse on, KYTY_KBM=1) or a pad (a button, or a stick / trigger
// well past its dead zone). The mouse moving counts past 40 counts within 300 ms (a nudge of the desk does not switch).
static void NoteInputDevice(const SDL_Event* e) {
	static const bool kbm = ButtonIcons::KbmOn();
	const auto        pad = [](SDL_JoystickID which) {
		auto*      gc   = SDL_GameControllerFromInstanceID(which);
		const auto type = gc != nullptr ? SDL_GameControllerGetType(gc) : SDL_CONTROLLER_TYPE_UNKNOWN;
		const bool sony = gc != nullptr && SDL_GameControllerGetVendor(gc) == 0x054C; // Sony: DS3/DS4/DualSense/Edge
		ButtonIcons::NoteDevice(sony || type == SDL_CONTROLLER_TYPE_PS3 || type == SDL_CONTROLLER_TYPE_PS4 || type == SDL_CONTROLLER_TYPE_PS5
		                            ? ButtonIcons::kPs
		                            : ButtonIcons::kXbox);
	};
	switch (e->type) {
		case SDL_KEYDOWN:
			if (kbm && e->key.repeat == 0) ButtonIcons::NoteDevice(ButtonIcons::kKbm);
			break;
		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEWHEEL:
			if (kbm) ButtonIcons::NoteDevice(ButtonIcons::kKbm);
			break;
		case SDL_MOUSEMOTION: {
			if (!kbm || ButtonIcons::g_device.load(std::memory_order_relaxed) == ButtonIcons::kKbm) break;
			static int    acc   = 0;
			static Uint32 since = 0;
			if (e->motion.timestamp - since > 300) acc = 0, since = e->motion.timestamp;
			acc += std::abs(e->motion.xrel) + std::abs(e->motion.yrel);
			if (acc > 40) acc = 0, ButtonIcons::NoteDevice(ButtonIcons::kKbm);
			break;
		}
		case SDL_CONTROLLERBUTTONDOWN: pad(e->cbutton.which); break;
		case SDL_CONTROLLERAXISMOTION:
			if (std::abs(static_cast<int>(e->caxis.value)) > 16000) pad(e->caxis.which);
			break;
		default: break;
	}
}

void WindowContext::ProcessEvent(double time_s) {
	auto& game  = loop;
	auto* event = &game.event;
	NoteInputDevice(event); // (iconos-teclado)
	EXIT_IF(SDL_GetEventState(SDL_DISPLAYEVENT) != SDL_ENABLE);
	// Traído de todojuegos67-bot/kytyps5 (GPL-2): the PC port's options menu takes its events first (none without the port).
	if (PortLive::g_hooks != nullptr && PortLive::g_hooks->event != nullptr && PortLive::g_hooks->event(*event)) {
		return;
	}
	if ((event->type == SDL_KEYDOWN || event->type == SDL_KEYUP) &&
	    event->key.keysym.sym == SDLK_F7) {
		if (event->type == SDL_KEYDOWN && event->key.repeat == 0) {
			HostInputToggleMouseToJoystick();
		}
		return;
	}
	if (ProcessSystemOverlayInput(*event)) {
		return;
	}

	switch (event->type) {
		case SDL_QUIT: GameEventQuit(game); break;

		case SDL_APP_TERMINATING: GameEventTerminate(game); break;

		case SDL_APP_LOWMEMORY: GameEventLowMemory(); break;

		case SDL_APP_WILLENTERBACKGROUND: GameEventWillEnterBackground(game); break;

		case SDL_APP_DIDENTERBACKGROUND: GameEventDidEnterBackground(); break;

		case SDL_APP_WILLENTERFOREGROUND: GameEventWillEnterForeground(); break;

		case SDL_APP_DIDENTERFOREGROUND: GameEventDidEnterForeground(game); break;

		case SDL_KEYDOWN:
		case SDL_KEYUP: {
			EventKeyboard key {};

			key.down              = (event->type == SDL_KEYDOWN);
			key.up                = (event->type == SDL_KEYUP);
			key.pressed           = (event->key.state == SDL_PRESSED);
			key.released          = (event->key.state == SDL_RELEASED);
			key.repeat            = (event->key.repeat != 0u);
			key.scan_code         = event->key.keysym.scancode;
			key.key_code          = event->key.keysym.sym;
			key.mod               = event->key.keysym.mod;
			key.timestamp_seconds = time_s;

			GameEventKeyboard(game, key);

			break;
		}

		case SDL_WINDOWEVENT: ProcessWindowEvent(event->window); break;

		case SDL_DISPLAYEVENT: ProcessDisplayEvent(event->display); break;

		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEBUTTONUP: {
			EventMouse mb {};

			mb.down              = (event->button.type == SDL_MOUSEBUTTONDOWN);
			mb.up                = (event->button.type == SDL_MOUSEBUTTONUP);
			mb.left              = (event->button.button == SDL_BUTTON_LEFT);
			mb.middle            = (event->button.button == SDL_BUTTON_MIDDLE);
			mb.right             = (event->button.button == SDL_BUTTON_RIGHT);
			mb.x1                = (event->button.button == SDL_BUTTON_X1);
			mb.x2                = (event->button.button == SDL_BUTTON_X2);
			mb.touch             = (event->button.which == SDL_TOUCH_MOUSEID);
			mb.pressed           = (event->button.state == SDL_PRESSED);
			mb.released          = (event->button.state == SDL_RELEASED);
			mb.num_of_clicks     = event->button.clicks;
			mb.wheel             = false;
			mb.x                 = event->button.x;
			mb.y                 = event->button.y;
			mb.motion            = false;
			mb.motion_x          = 0;
			mb.motion_y          = 0;
			mb.timestamp_seconds = time_s;

			GameEventMouse(mb);

			break;
		}

		case SDL_MOUSEWHEEL: {
			EventMouse mb {};

			mb.down              = false;
			mb.up                = false;
			mb.left              = false;
			mb.middle            = false;
			mb.right             = false;
			mb.x1                = false;
			mb.x2                = false;
			mb.touch             = (event->wheel.which == SDL_TOUCH_MOUSEID);
			mb.pressed           = false;
			mb.released          = false;
			mb.num_of_clicks     = 0;
			mb.wheel             = true;
			mb.x                 = event->wheel.x;
			mb.y                 = event->wheel.y;
			mb.motion            = false;
			mb.motion_x          = 0;
			mb.motion_y          = 0;
			mb.timestamp_seconds = time_s;

			GameEventMouse(mb);
			// (Notches away from the user count as up whatever the system's scroll direction.)
			if (event->wheel.which != SDL_TOUCH_MOUSEID)
				HostInputMouseWheel(event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -event->wheel.y : event->wheel.y);

			break;
		}

		case SDL_MOUSEMOTION: {
			EventMouse mb {};

			mb.down              = false;
			mb.up                = false;
			mb.left              = ((event->motion.state & KYTY_SDL_BUTTON_LMASK) != 0u);
			mb.middle            = ((event->motion.state & KYTY_SDL_BUTTON_MMASK) != 0u);
			mb.right             = ((event->motion.state & KYTY_SDL_BUTTON_RMASK) != 0u);
			mb.x1                = ((event->motion.state & KYTY_SDL_BUTTON_X1MASK) != 0u);
			mb.x2                = ((event->motion.state & KYTY_SDL_BUTTON_X2MASK) != 0u);
			mb.touch             = (event->motion.which == SDL_TOUCH_MOUSEID);
			mb.pressed           = false;
			mb.released          = false;
			mb.num_of_clicks     = 0;
			mb.wheel             = false;
			mb.x                 = event->motion.x;
			mb.y                 = event->motion.y;
			mb.motion            = true;
			mb.motion_x          = event->motion.xrel;
			mb.motion_y          = event->motion.yrel;
			mb.timestamp_seconds = time_s;

			GameEventMouse(mb);

			break;
		}

		case SDL_FINGERMOTION:
		case SDL_FINGERDOWN:
		case SDL_FINGERUP: {
			EventFinger f {};

			f.down              = (event->tfinger.type == SDL_FINGERDOWN);
			f.up                = (event->tfinger.type == SDL_FINGERUP);
			f.motion            = (event->tfinger.type == SDL_FINGERMOTION);
			f.finger_id         = static_cast<int>(event->tfinger.fingerId);
			f.touch_id          = static_cast<int>(event->tfinger.touchId);
			f.x                 = event->tfinger.x;
			f.y                 = event->tfinger.y;
			f.dx                = event->tfinger.dx;
			f.dy                = event->tfinger.dy;
			f.pressure          = event->tfinger.pressure;
			f.timestamp_seconds = time_s;

			GameEventFinger(f);

			break;
		}

		case SDL_CONTROLLERAXISMOTION: {
			EventController c {};

			c.id                = event->caxis.which;
			c.button            = SDL_CONTROLLER_BUTTON_INVALID;
			c.axis_id           = event->caxis.axis;
			c.axis_value        = event->caxis.value;
			c.down              = false;
			c.up                = false;
			c.added             = false;
			c.removed           = false;
			c.remapped          = false;
			c.axis              = true;
			c.pressed           = false;
			c.released          = false;
			c.timestamp_seconds = time_s;

			GameEventController(c);

			break;
		}

		case SDL_CONTROLLERBUTTONDOWN:
		case SDL_CONTROLLERBUTTONUP: {
			EventController c {};

			c.id                = event->cbutton.which;
			c.button            = event->cbutton.button;
			c.axis_id           = SDL_CONTROLLER_AXIS_INVALID;
			c.axis_value        = 0;
			c.down              = (event->cbutton.type == SDL_CONTROLLERBUTTONDOWN);
			c.up                = (event->cbutton.type == SDL_CONTROLLERBUTTONUP);
			c.added             = false;
			c.removed           = false;
			c.remapped          = false;
			c.axis              = false;
			c.pressed           = (event->cbutton.state == SDL_PRESSED);
			c.released          = (event->cbutton.state == SDL_RELEASED);
			c.timestamp_seconds = time_s;
			c.queued_ms         = c.down ? SDL_GetTicks() - event->cbutton.timestamp : 0;

			GameEventController(c);

			break;
		}

		case SDL_CONTROLLERTOUCHPADDOWN:
		case SDL_CONTROLLERTOUCHPADMOTION:
		case SDL_CONTROLLERTOUCHPADUP:
			if (event->ctouchpad.touchpad == 0) {
				Controller::SetTouchPad(event->ctouchpad.which, event->ctouchpad.finger,
				                        event->ctouchpad.type != SDL_CONTROLLERTOUCHPADUP,
				                        event->ctouchpad.x, event->ctouchpad.y);
			}
			break;

		case SDL_JOYDEVICEADDED:
			GenericJoystickAdded(event->jdevice.which);
			break;

		case SDL_CONTROLLERDEVICEADDED:
		case SDL_CONTROLLERDEVICEREMOVED:
		case SDL_CONTROLLERDEVICEREMAPPED: {
			EventController c {};

			c.id                = event->cdevice.which;
			c.button            = SDL_CONTROLLER_BUTTON_INVALID;
			c.axis_id           = SDL_CONTROLLER_AXIS_INVALID;
			c.axis_value        = 0;
			c.down              = false;
			c.up                = false;
			c.added             = (event->cdevice.type == SDL_CONTROLLERDEVICEADDED);
			c.removed           = (event->cdevice.type == SDL_CONTROLLERDEVICEREMOVED);
			c.remapped          = (event->cdevice.type == SDL_CONTROLLERDEVICEREMAPPED);
			c.axis              = false;
			c.pressed           = false;
			c.released          = false;
			c.timestamp_seconds = time_s;

			GameEventController(c);

			break;
		}
	}
}

void WindowContext::RunOnMainThread(std::function<void()> task) {
	if (Common::Thread::IsMainThread()) {
		task();
		return;
	}

	uint64_t ticket = 0;
	{
		Common::LockGuard lock(main_task_mutex);
		main_tasks.push_back(std::move(task));
		ticket = ++main_tasks_queued;
	}

	// Wake the main loop in case it is blocked in SDL_WaitEvent.
	SDL_Event event {};
	event.type = SDL_USEREVENT;
	SDL_PushEvent(&event);

	Common::LockGuard lock(main_task_mutex);
	while (main_tasks_run < ticket) {
		main_task_done.Wait(&main_task_mutex);
	}
}

void WindowContext::PostToMainThread(std::function<void()> task) {
	if (Common::Thread::IsMainThread()) {
		task();
		return;
	}
	{
		Common::LockGuard lock(main_task_mutex);
		main_tasks.push_back(std::move(task));
		++main_tasks_queued;
	}
	SDL_Event event {};
	event.type = SDL_USEREVENT;
	SDL_PushEvent(&event);
}

void WindowContext::DrainMainThreadTasks() {
	std::vector<std::function<void()>> tasks;
	{
		Common::LockGuard lock(main_task_mutex);
		tasks.swap(main_tasks);
	}
	if (tasks.empty()) {
		return;
	}
	for (auto& task: tasks) {
		task();
	}
	Common::LockGuard lock(main_task_mutex);
	main_tasks_run += tasks.size();
	main_task_done.SignalAll();
}

void WindowContext::Run() {
	Common::Timer timer;
	timer.Start();

	loop.event     = {};
	loop.need_exit = false;
	loop.paused.store(false, std::memory_order_release);

	while (!loop.need_exit) {
		DrainMainThreadTasks();
		if (loop.paused.load(std::memory_order_acquire)) {
			if (!timer.IsPaused()) {
				timer.Pause();
			}
		} else if (timer.IsPaused()) {
			timer.Resume();
		}

		if (!HostInputWaitEvent(&loop.event)) {
			continue;
		}
		ProcessEvent(timer.GetTimeS());
	}
}

// (Traído de todojuegos67-bot/kytyps5, GPL-2) KYTY_SCREEN_HEIGHT: the screen the player chose in the launcher (else
// KYTY_OUTPUT_HEIGHT, the game's frame). The display mode of that height at the desktop's aspect (or 16:9), at the
// desktop's refresh rate when the display has it at that size; false with none or the desktop already at that height.
static int ScreenHeightWanted() {
	for (const char* name: {"KYTY_SCREEN_HEIGHT", "KYTY_OUTPUT_HEIGHT"}) {
		if (const char* v = std::getenv(name); v != nullptr && *v != '\0') {
			const int h = std::atoi(v);
			if (h >= 360 && h <= 4320) return h;
		}
	}
	return 0;
}
static bool OutputDisplayMode(int display, SDL_DisplayMode& out) {
	const auto      height = ScreenHeightWanted();
	SDL_DisplayMode desktop {};
	if (height == 0 || SDL_GetDesktopDisplayMode(display, &desktop) != 0 || desktop.h <= 0 || desktop.h == height) return false;
	const double aspect = static_cast<double>(desktop.w) / desktop.h;
	int          best   = -1;
	for (int i = 0; i < SDL_GetNumDisplayModes(display); ++i) {
		SDL_DisplayMode mode {};
		if (SDL_GetDisplayMode(display, i, &mode) != 0 || mode.h != height) continue;
		const double mode_aspect = static_cast<double>(mode.w) / mode.h;
		const bool   same_shape  = std::fabs(mode_aspect / aspect - 1.0) < 0.02;
		if (!same_shape && mode.w != height * 16 / 9) continue;
		const int score = (same_shape ? 1 << 20 : 0) + (mode.refresh_rate == desktop.refresh_rate ? 1 << 19 : 0) +
		                  std::min(mode.refresh_rate, 1 << 17) + (mode.format == desktop.format ? 1 << 18 : 0);
		if (score > best) {
			best = score;
			out  = mode;
		}
	}
	return best >= 0;
}

// (Traído de todojuegos67-bot/kytyps5, GPL-2) Full screen at the launcher's screen: a screen above the desktop's
// (3840x2160 through NVIDIA DSR / AMD VSR on a 1440p desktop) is switched to (KYTY_OUTPUT_SWITCH_DISPLAY=0: never); below
// it only with KYTY_OUTPUT_SWITCH_DISPLAY=1 (default: the desktop's resolution, the presenter scales). Else
// KYTY_DISPLAY_MODE=WxH (F1 > Pantalla > Resolucion): full screen in that mode.
static void FullscreenDisplayMode(WindowContext& context) {
	if (!Config::FullscreenEnabled()) return;
	const char* sw             = std::getenv("KYTY_OUTPUT_SWITCH_DISPLAY");
	const bool  switch_display = sw != nullptr && sw[0] == '1';
	const bool  never          = sw != nullptr && sw[0] == '0';
	const int   display        = std::max(0, SDL_GetWindowDisplayIndex(context.window));
	if (const int wanted_h = ScreenHeightWanted(); wanted_h != 0) {
		SDL_DisplayMode mode {}, desktop {};
		SDL_GetDesktopDisplayMode(display, &desktop);
		const bool up = wanted_h > desktop.h && !never;
		if ((switch_display || up) && OutputDisplayMode(display, mode)) {
			SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
			if (SDL_SetWindowDisplayMode(context.window, &mode) == 0 &&
			    SDL_SetWindowFullscreen(context.window, static_cast<uint32_t>(SDL_WINDOW_FULLSCREEN)) == 0) {
				context.graphic_ctx.screen_width  = static_cast<uint32_t>(mode.w);
				context.graphic_ctx.screen_height = static_cast<uint32_t>(mode.h);
				std::printf("Resolution: full screen at %dx%d, %d Hz (the display switched from the desktop's %dx%d for the "
				            "screen chosen, %d)\n", mode.w, mode.h, mode.refresh_rate, desktop.w, desktop.h, wanted_h);
			} else {
				std::printf("Resolution: the display could not switch to %dx%d (%s): full screen at the desktop's %dx%d\n",
				            mode.w, mode.h, SDL_GetError(), desktop.w, desktop.h);
				SDL_SetWindowFullscreen(context.window, static_cast<uint32_t>(SDL_WINDOW_FULLSCREEN_DESKTOP));
			}
			std::fflush(stdout);
			return;
		}
		std::printf("Resolution: screen %d: %s; full screen at the desktop's %dx%d (the presenter scales the game's frames)\n",
		            wanted_h,
		            desktop.h == wanted_h  ? "the desktop is at that height"
		            : wanted_h < desktop.h ? "below the desktop (KYTY_OUTPUT_SWITCH_DISPLAY=1 switches)"
		                                   : "the display offers no mode of that height (DSR/VSR off?)",
		            desktop.w, desktop.h);
		std::fflush(stdout);
		// (17/12, como el fork del usuario: alli KYTY_DISPLAY_MODE era el "else" de este bloque) con la salida elegida,
		// por debajo del escritorio NUNCA se cambia el monitor: KYTY_DISPLAY_MODE no se mira (cambiaba el monitor a 1080 a
		// 240 Hz sobre un escritorio 1440: escritorio, HUD y metricas estirados). Por encima (DSR 4K) ya cambio arriba.
		return;
	}
	if (const char* mode = std::getenv("KYTY_DISPLAY_MODE"); mode != nullptr) {
		int w = 0, h = 0;
		if (std::sscanf(mode, "%dx%d", &w, &h) == 2 && w > 0 && h > 0) {
			SDL_DisplayMode want {}, got {};
			want.w = w;
			want.h = h;
			SDL_DisplayMode desktop {};
			SDL_GetDesktopDisplayMode(display, &desktop);
			if (desktop.w == w && desktop.h == h) return; // (the desktop's: nothing to switch)
			if (SDL_GetClosestDisplayMode(display, &want, &got) != nullptr && SDL_SetWindowDisplayMode(context.window, &got) == 0 &&
			    SDL_SetWindowFullscreen(context.window, static_cast<uint32_t>(SDL_WINDOW_FULLSCREEN)) == 0) {
				context.graphic_ctx.screen_width  = static_cast<uint32_t>(got.w);
				context.graphic_ctx.screen_height = static_cast<uint32_t>(got.h);
				std::printf("Display: full screen at %dx%d %d Hz (asked %dx%d, KYTY_DISPLAY_MODE)\n", got.w, got.h, got.refresh_rate, w, h);
			} else {
				std::printf("Display: no %dx%d mode (%s): the desktop's\n", w, h, SDL_GetError());
			}
			std::fflush(stdout);
		}
	}
}

static void WindowCreate(WindowContext& context) {
	EXIT_IF(context.window != nullptr);
	EXIT_IF(context.graphic_ctx.screen_width == 0);
	EXIT_IF(context.graphic_ctx.screen_height == 0);

	int width  = static_cast<int>(context.graphic_ctx.screen_width);
	int height = static_cast<int>(context.graphic_ctx.screen_height);

	SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS4_RUMBLE, "1");
	SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5_RUMBLE, "1");
	// Nintendo-layout pads (Switch Pro, Joy-Cons, 8BitDo in Switch mode, GameCube) by position: the bottom button Cross and
	// the right one Circle, where the game's PlayStation glyphs put them. SDL 2 reported them by label (A, on the right,
	// was Cross; issue #262). SDL_GAMECONTROLLER_USE_BUTTON_LABELS=1 in the environment keeps the labels (the environment
	// wins over a hint).
	SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	SDL_SetHint(SDL_HINT_WINDOWS_DPI_SCALING, "0");
	// Pixel-exact windows and swapchains on scaled displays: without per-monitor awareness a
	// 200% desktop gets a half-size swapchain that the compositor stretches back (blurry).
	SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
#endif

	// (The timers: the PS button's hold to quit, QuitAfterHold.)
	// Traído de todojuegos67-bot/kytyps5 (GPL-2).
	// pad-db (23-11): gamecontrollerdb.txt next to the exe (the SDL community's mapping database), if present, is read
	// at init, so pads already plugged in come up mapped. KYTY_PAD_DB=<path>: another file.
	{
		std::string db;
		if (const char* v = std::getenv("KYTY_PAD_DB"); v != nullptr && *v != '\0') {
			db = v;
		} else if (char* base = SDL_GetBasePath(); base != nullptr) {
			db = std::string(base) + "gamecontrollerdb.txt";
			SDL_free(base);
		}
		if (!db.empty()) {
			if (SDL_RWops* f = SDL_RWFromFile(db.c_str(), "rb"); f != nullptr) {
				SDL_RWclose(f);
				SDL_SetHint(SDL_HINT_GAMECONTROLLERCONFIG_FILE, db.c_str());
				std::printf("[pad] base de mapeos de mandos: %s\n", db.c_str());
			} else {
				std::printf("[pad] sin gamecontrollerdb.txt junto al exe: mapeos de SDL incluidos + mapeo automatico\n");
			}
			std::fflush(stdout);
		}
	}

	{ // [mando] al arrancar: qué hace la entrada del mando (traído de todojuegos67-bot/kytyps5, GPL-2)
		const auto env = [](const char* n, const char* def) {
			const char* v = std::getenv(n);
			return v != nullptr && *v != '\0' ? v : def;
		};
		std::printf("[mando] zona muerta %s (exterior %s%%), snap %s grados, DirectInput automatico %s, generico forzado %s, "
		            "Select=touchpad %s, vibracion en hilo %s, vibracion %s (fuerza %s), ultimo mando usado = jugador 1 %s\n",
		            env("KYTY_PAD_DEADZONE", "auto (XInput 24/26%, otros 15%, PlayStation sin tocar)"),
		            env("KYTY_PAD_DEADZONE_OUTER", "90"), env("KYTY_PAD_SNAP", "12"),
		            *env("KYTY_PAD_DINPUT_AUTO", "1") == '0' ? "no" : "si", *env("KYTY_PAD_FORCE_GENERIC", "0") == '1' ? "si" : "no",
		            *env("KYTY_SELECT_TOUCHPAD", "1") == '0' ? "no" : "si", *env("KYTY_PAD_RUMBLE_THREAD", "1") == '0' ? "no" : "si",
		            *env("KYTY_HAPTIC_RUMBLE", "1") == '0' ? "no" : "si", env("KYTY_HAPTIC_RUMBLE_GAIN", "4"),
		            *env("KYTY_PAD_CLAIM", "1") == '0' ? "no" : "si");
		std::fflush(stdout);
	}
	if (SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER) < 0) {
		EXIT("%s\n", SDL_GetError());
	}
	HostInputInit();
	InitializeSystemOverlayInput();

	// A window larger than the screen it opens on (2560x1440 on a 1080p or 1440p one) would hang
	// off it, title bar included: the same shape scaled into the usable area, 5% of its height
	// left for the title bar.
	if (SDL_Rect usable {}; !Config::FullscreenEnabled() && SDL_GetDisplayUsableBounds(0, &usable) == 0) {
		const double scale = std::min(usable.w / static_cast<double>(width), usable.h * 0.95 / height);
		if (scale < 1.0) {
			width                             = static_cast<int>(width * scale) & ~1;
			height                            = static_cast<int>(height * scale) & ~1;
			context.graphic_ctx.screen_width  = static_cast<uint32_t>(width);
			context.graphic_ctx.screen_height = static_cast<uint32_t>(height);
		}
	}

	LOGF("WindowCreate(): width = %d, height = %d\n", width, height);

	uint32_t window_flags = WindowContext::InitialWindowFlags(Config::FullscreenEnabled());
#if defined(__APPLE__)
	// SDL loads Vulkan while creating a Vulkan window, so select the bundled
	// MoltenVK loader before calling SDL_CreateWindow. Keep an explicit user
	// override, and fall back to SDL's normal loader search when no bundle is present.
	if (std::getenv("SDL_VULKAN_LIBRARY") == nullptr) {
		if (char* base_path = SDL_GetBasePath(); base_path != nullptr) {
			const std::string base_path_str = base_path;
			SDL_free(base_path);
			std::string moltenvk_path = base_path_str + "libMoltenVK.dylib";
			if (!Common::File::IsFileExisting(moltenvk_path)) {
				moltenvk_path = base_path_str + "../Frameworks/libMoltenVK.dylib";
			}
			if (Common::File::IsFileExisting(moltenvk_path) &&
			    SDL_setenv("SDL_VULKAN_LIBRARY", moltenvk_path.c_str(), 0) == 0) {
				LOGF("Vulkan loader: %s\n", moltenvk_path.c_str());
			}
		}
	}

	// macOS 26 window chrome (CoreUI asset decode, SwiftUI titlebar) has been observed
	// throwing NSExceptions under Rosetta during the first CATransaction commit. A
	// borderless window skips that machinery entirely.
	if (std::getenv("KYTY_BORDERLESS") != nullptr) {
		window_flags |= static_cast<uint32_t>(SDL_WINDOW_BORDERLESS);
	}
#endif
#if defined(_WIN32) || defined(__linux__)
	// KYTY_FRAMEGEN: Streamline must be initialized before SDL loads Vulkan with the window, and
	// then becomes that loader (the instance and device are created through it). Linux: KYTY_UPSCALER=dlss loads
	// the NGX bridge (libkyty_dlss.so) here, before the instance it adds extensions to.
	Libs::Graphics::FrameGen::Initialize();
#endif
	context.window = SDL_CreateWindow(KYTY_SDL_WINDOW_CAPTION, KYTY_SDL_WINDOWPOS_CENTERED,
	                                  KYTY_SDL_WINDOWPOS_CENTERED, width, height, window_flags);

	if (context.window == nullptr) {
		EXIT("%s\n", SDL_GetError());
	}
	FullscreenDisplayMode(context); // (KYTY_SCREEN_HEIGHT / KYTY_OUTPUT_SWITCH_DISPLAY / KYTY_DISPLAY_MODE)

	// Resizable, so the title bar's maximize button is enabled: Windows greys it out for a
	// fixed-size window. Only the presented image follows the window - the guest keeps rendering
	// at its own resolution, the swapchain takes the new client size and the present blit scales
	// the frame into it (KYTY_PRESENT_ASPECT=fit keeps the aspect ratio instead of stretching).
	SDL_SetWindowResizable(context.window, SDL_TRUE);
	context.UpdateIcon();
	if (PortLive::g_hooks != nullptr && PortLive::g_hooks->window_created != nullptr) {
		PortLive::g_hooks->window_created(context.window); // // Traído de todojuegos67-bot/kytyps5 (GPL-2): the PC port's own icon
	}
	// SDL2 starts text input with the video subsystem, which keeps the IME attached to the
	// window: with a Japanese/Chinese IME on, letter keys (the default Cross, WASD...) never
	// reach the game. The system overlay starts text input itself while it needs it.
	SDL_StopTextInput();
}

uint32_t WindowContext::InitialWindowFlags(bool fullscreen) noexcept {
	// SDL_WINDOW_RESIZABLE is what makes the maximize button usable on Windows; the size the
	// window opens at still comes from --screen-width/--screen-height.
	auto flags = static_cast<uint32_t>(SDL_WINDOW_VULKAN) |
	             static_cast<uint32_t>(SDL_WINDOW_RESIZABLE);
	if (fullscreen) {
		flags |= static_cast<uint32_t>(SDL_WINDOW_FULLSCREEN_DESKTOP);
	}
	return flags;
}

Presenter& WindowInit(uint32_t width, uint32_t height) {
	EXIT_NOT_IMPLEMENTED(!Common::Thread::IsMainThread());
	EXIT_IF(g_window != nullptr);

	auto window = std::make_unique<WindowContext>();

	window->graphic_ctx.screen_width  = width;
	window->graphic_ctx.screen_height = height;

	WindowCreate(*window);
	// The pipeline cache's start-up work (warmup) runs in CreateVulkan: its progress in the window.
	StartupProgressShow(window->window);
	window->CreateVulkan();
	StartupProgressHide();
	// The size the game is shown at: the display's in full screen (the window may not have it yet), else the window's
	// drawable size (its swapchain's). Demon's Souls' render size follows it (loader/demonsSoulsRenderSize.h).
	int output_width = 0, output_height = 0;
	if (Config::FullscreenEnabled()) {
		SDL_DisplayMode mode {};
		if (SDL_GetDesktopDisplayMode(std::max(SDL_GetWindowDisplayIndex(window->window), 0), &mode) == 0) {
			output_width  = mode.w;
			output_height = mode.h;
		}
	}
	if (output_width <= 0 || output_height <= 0) SDL_Vulkan_GetDrawableSize(window->window, &output_width, &output_height);
	g_output_width.store(static_cast<uint32_t>(std::max(output_width, 0)), std::memory_order_relaxed);
	g_output_height.store(static_cast<uint32_t>(std::max(output_height, 0)), std::memory_order_relaxed);
	auto& presenter = *window->presenter;
	g_window        = std::move(window);
	return presenter;
}

void WindowOutputSize(uint32_t* width, uint32_t* height) {
	*width  = g_output_width.load(std::memory_order_relaxed);
	*height = g_output_height.load(std::memory_order_relaxed);
}

void WindowRun() {
	KYTY_PROFILER_THREAD("Thread_Window");
	EXIT_IF(g_window == nullptr);

	g_window->Run();
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	// The focus back to the window that had it before the game (KYTY_RETURN_FOCUS), before the caches are saved.
	if (SDL_SysWMinfo info {}; g_window->window != nullptr) {
		SDL_VERSION(&info.version);
		if (SDL_GetWindowWMInfo(g_window->window, &info) == SDL_TRUE && info.subsystem == SDL_SYSWM_WINDOWS)
			LocalPlatform::ReturnFocus(info.info.win.window);
	}
#endif
	g_window->render_context->GetPipelineCache().StopWarmup();
	g_window->render_context->GetPipelineCache().ReportSession();
	g_window->render_context->GetPipelineCache().Save();
}

void WindowHoldForShaderPrefetch() {
	if (!PipelineCache::PrefetchWaitEnabled() || g_window == nullptr || g_window->render_context == nullptr) return;
	auto* context = g_window.get();
	// The start-up screen again (startupProgress.cpp paints on the main thread only): posted to the main loop, never
	// waited for, so the window keeps handling its messages and the hold needs nothing from it.
	context->PostToMainThread([context] { StartupProgressShow(context->window); });
	context->render_context->GetPipelineCache().HoldForShaderPrefetch([context](const PipelineCache::PrefetchProgress& progress) {
		const char* text  = progress.label != nullptr ? progress.label : "Preparing shaders";
		const auto  done  = static_cast<uint64_t>(progress.done);
		const auto  total = static_cast<uint64_t>(progress.total);
		context->PostToMainThread([text, done, total] { StartupProgress::Report(text, done, total); });
	});
	context->PostToMainThread([] { StartupProgressHide(); });
}

// Traído de todojuegos67-bot/kytyps5 (GPL-2): the PC port's menu (F2 and its screen rows).
void WindowToggleFullscreen() {
	ToggleDesktopFullscreen();
}

bool WindowRequestSize(uint32_t width, uint32_t height) {
	if (g_window == nullptr || g_window->window == nullptr || width == 0 || height == 0) return false;
	const auto flags = static_cast<uint32_t>(SDL_GetWindowFlags(g_window->window));
	if ((flags & static_cast<uint32_t>(SDL_WINDOW_FULLSCREEN_DESKTOP)) != 0u || (flags & static_cast<uint32_t>(SDL_WINDOW_FULLSCREEN)) != 0u)
		return false;
	g_window->PostToMainThread([width, height] {
		if (g_window == nullptr || g_window->window == nullptr) return;
		SDL_RestoreWindow(g_window->window);
		SDL_SetWindowSize(g_window->window, static_cast<int>(width), static_cast<int>(height));
	});
	return true;
}

// (menu-22) Pantalla completa (siempre a la resolucion del escritorio de Windows, que nunca se cambia desde aqui) o ventana.
// Si se arranco en un modo DSR / VSR del monitor, vuelve al del escritorio.
bool WindowRequestFullscreen(bool on) {
	if (g_window == nullptr || g_window->window == nullptr) return false;
	const auto now    = static_cast<uint32_t>(SDL_GetWindowFlags(g_window->window)) & static_cast<uint32_t>(SDL_WINDOW_FULLSCREEN_DESKTOP);
	const auto wanted = on ? static_cast<uint32_t>(SDL_WINDOW_FULLSCREEN_DESKTOP) : 0u;
	if (now == wanted) return true;
	g_window->PostToMainThread([wanted] {
		if (g_window == nullptr || g_window->window == nullptr) return;
		FrameGen::WindowChanging(true);
		if (SDL_SetWindowFullscreen(g_window->window, wanted) != 0) {
			std::printf("[ajuste] pantalla completa: %s\n", SDL_GetError());
			std::fflush(stdout);
		} else if (g_window->presenter != nullptr) {
			g_window->presenter->RequestSwapchainRecreate();
		}
		FrameGen::WindowChanging(false);
	});
	return true;
}

void WindowShutdown() {
	if (g_window != nullptr) {
		Controller::EmergencyShutdown();
		g_window.reset();
	}
}

static int WindowIconRead(void* user, char* data, int size) {
	auto*    src        = static_cast<Common::File*>(user);
	uint32_t bytes_read = 0;
	src->Read(data, static_cast<uint32_t>(size), &bytes_read);
	return static_cast<int>(bytes_read);
}

static void WindowIconSkip(void* user, int n) {
	auto*          src      = static_cast<Common::File*>(user);
	const uint64_t position = src->Tell();

	if (n >= 0) {
		src->Seek(position + static_cast<uint64_t>(n));
	} else {
		const uint64_t distance = static_cast<uint64_t>(-static_cast<int64_t>(n));
		EXIT_IF(distance > position);
		src->Seek(position - distance);
	}
}

static int WindowIconEof(void* user) {
	auto* src = static_cast<Common::File*>(user);
	return src->IsEOF() ? 1 : 0;
}

struct WindowIcon {
	SDL_Surface* surface = nullptr;
	void*        pixels  = nullptr;

	~WindowIcon() {
		SDL_FreeSurface(surface);
		stbi_image_free(pixels);
	}
};

static void WindowLoadPngIcon(const std::string& path, WindowIcon* icon) {
	Common::File f;
	if (!f.Open(Common::PathFromUtf8(path), Common::File::Mode::Read)) { // (UTF-8: SystemContentGetIconPath)
		EXIT("Can't open icon file %s\n", path.c_str());
	}

	int width  = 0;
	int height = 0;

	stbi_io_callbacks cb {};
	cb.read = WindowIconRead;
	cb.skip = WindowIconSkip;
	cb.eof  = WindowIconEof;

	icon->pixels = stbi_load_from_callbacks(&cb, &f, &width, &height, nullptr, 4);
	f.Close();

	EXIT_IF(icon->pixels == nullptr);

	icon->surface = SDL_CreateRGBSurfaceWithFormatFrom(icon->pixels, width, height, 32, width * 4,
	                                                   SDL_PIXELFORMAT_RGBA32);
	EXIT_NOT_IMPLEMENTED(icon->surface == nullptr);
}

void WindowContext::UpdateIcon() {
	static WindowIcon icon;
	static bool       icon_loaded = false;

	if (!icon_loaded) {
		std::string icon_path;
		if (Loader::SystemContentGetIconPath(&icon_path)) {
			WindowLoadPngIcon(icon_path, &icon);
		}
		icon_loaded = true;
	}

	if (icon.surface != nullptr) {
		SDL_SetWindowIcon(window, icon.surface);
	}
}

void WindowContext::UpdateTitle(uint32_t presented, const char* generator) {
	static char title[128];
	static char title_id[12];
	static char app_ver[12];
	static bool has_title = Loader::SystemContentParamSfoGetString("TITLE", title, sizeof(title));
	static bool has_title_id =
	    Loader::SystemContentParamSfoGetString("TITLE_ID", title_id, sizeof(title_id));
	static bool has_app_ver =
	    Loader::SystemContentParamSfoGetString("APP_VER", app_ver, sizeof(app_ver));
	static const std::string processor_name = Common::GetSystemInfo().ProcessorName;
	static uint64_t fps_start   = Common::Timer::QueryPerformanceCounter();
	static uint64_t frame_num   = 0;
	static uint64_t fps_frames  = 0;
	static uint64_t fps_shown   = 0; // images shown, generated ones included
	static double   current_fps = 0.0;
	static double   shown_fps   = 0.0;

#if KYTY_BUILD == KYTY_BUILD_DEBUG
	static constexpr auto build_type = "Debug";
#elif KYTY_BUILD == KYTY_BUILD_RELEASE
	static constexpr auto build_type = "Release";
#else
	static constexpr auto build_type = "Unknown";
#endif

	const auto now       = Common::Timer::QueryPerformanceCounter();
	const auto frequency = Common::Timer::QueryPerformanceFrequency();
	frame_num++;
	fps_frames++;
	fps_shown += presented;
	if (now - fps_start >= frequency) {
		current_fps = static_cast<double>(fps_frames) * static_cast<double>(frequency) /
		              static_cast<double>(now - fps_start);
		shown_fps   = static_cast<double>(fps_shown) * static_cast<double>(frequency) / static_cast<double>(now - fps_start);
		fps_start   = now;
		fps_frames  = 0;
		fps_shown   = 0;
	}

	// Twice a second at most, and never waiting for the main thread (PostToMainThread): the title is set while the
	// present thread goes on.
	static uint64_t title_at = 0;
	if (now - title_at < frequency / 2 || title_posted.exchange(true, std::memory_order_acq_rel)) {
		return;
	}
	title_at = now;
	const auto* device_name = graphic_ctx.GetPhysicalDeviceProperties().deviceName.data();
	auto text = fmt::format(
	    "[{} | {}] {}{}{}{}{}{}[{}] [{}], frame: {}, fps: {:.0f}", KYTY_BUILD_LABEL, build_type,
	    (has_title ? title : ""), (has_title ? ", " : ""), (has_title_id ? title_id : ""),
	    (has_title_id ? ", " : ""), (has_app_ver ? app_ver : ""), (has_app_ver ? " " : ""),
	    device_name, processor_name, frame_num, current_fps);
	// (The game's frame rate first, the rate shown with the generated frames after it.)
	if (generator != nullptr && shown_fps > current_fps + 0.5) {
		text += fmt::format(" ({}: {:.0f})", generator, shown_fps);
	}
	if (const auto waypoints = Loader::DemonsSoulsWarp::RecordedWaypoints(); waypoints != 0) {
		text += fmt::format(", waypoints: {}", waypoints);
	}

	if (PortLive::g_hooks != nullptr && PortLive::g_hooks->title != nullptr) text = PortLive::g_hooks->title(); // // Traído de todojuegos67-bot/kytyps5 (GPL-2)
	PostToMainThread([this, text = std::move(text)] {
		SDL_SetWindowTitle(window, text.c_str());
		title_posted.store(false, std::memory_order_release);
	});
}

} // namespace Libs::Graphics
