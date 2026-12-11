#include "local/pathtrace.h" // (pt1: F9)
#include "local/rtq.h"       // (rtq1: F10)
#include "local/rtq2-probe.h" // (rtq2: F12, KYTY_RTQ2_PROBE)
#include "local/onda-dump.h"   // (onda4: F12, KYTY_ONDA_DUMP)
#include "local/rt-reflections.h" // (rpost1: F10)
#include "local/port-live.h"
#include "local/skip-shader.h"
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
#include "SDL_thread.h"
#include "SDL_touch.h"
#include "SDL_video.h"
#include "SDL_vulkan.h"
#include "common/assert.h"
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
#include "loader/demonsSoulsRenderSize.h"
#include "loader/demonsSoulsWarp.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/vulkanCommon.h"
#include "graphics/presentation/presenter.h"
#include "graphics/presentation/renderDoc.h"
#include "blackbox.h"
#include "debug-snapshot.h"
#include "perf-overlay.h"
#include "graphics/presentation/systemOverlay.h"
#include "graphics/presentation/window/hostInput.h"
#include "graphics/presentation/window/startupProgress.h"
#include "local/iconos-botones.h" // (iconos-xbox) el tipo del mando para "Iconos de botones: Automatico"
#include <cstdlib>
#include <string>
#include <string_view>
#include <atomic>
#include <mutex>
#include "graphics/presentation/window/windowInternal.h"
#include "frame-gen.h"
#include "kytyGitVersion.h"
#include "libs/controller.h"
#include "loader/systemContent.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fmt/format.h>
#include <memory>
#include <string>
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

} // namespace

constexpr const char* KYTY_SDL_WINDOW_CAPTION = "Game";
constexpr int KYTY_SDL_WINDOWPOS_CENTERED = SDL_WINDOWPOS_CENTERED; /*NOLINT(hicpp-signed-bitwise)*/

static void SetPause(WindowLoopState& game, bool flag) {
	LOGF("Pause: %s\n", flag ? "true" : "false");

	game.paused.store(flag, std::memory_order_release);
	Blackbox::g_paused.store(flag, std::memory_order_relaxed);
}

static void GameEventQuit(WindowLoopState& game) {
	LOGF("Event: quit\n");

	Blackbox::g_quitting.store(true, std::memory_order_relaxed);
	game.need_exit = true;
}

static void GameEventTerminate(WindowLoopState& game) {
	LOGF("Event: terminate\n");

	Blackbox::g_quitting.store(true, std::memory_order_relaxed);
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
	if (SDL_SetWindowFullscreen(g_window->window, mode) != 0) {
		LOGF("Toggle fullscreen failed: %s\n", SDL_GetError());
		return;
	}
	// (upstream chenxiao07 0de15f44, issue #174) The swapchain made again before the next present: a full screen of the
	// window's own size changes nothing a present reports, and FSR's frame generation swapchain froze the picture.
	if (g_window->presenter != nullptr) g_window->presenter->RequestSwapchainRecreate();
	if (fullscreen) {
		// (teclas-f2) Out of full screen the window came back at the size it was created with, the desktop's: it
		// covered the screen as before ("F11 no hace nada"). A framed window at 2/3 of the desktop, centred, instead.
		const int       display = std::max(0, SDL_GetWindowDisplayIndex(g_window->window));
		SDL_DisplayMode desktop {};
		SDL_GetDesktopDisplayMode(display, &desktop);
		SDL_SetWindowBordered(g_window->window, SDL_TRUE);
		SDL_RestoreWindow(g_window->window);
		if (desktop.w > 0 && desktop.h > 0) {
			SDL_SetWindowSize(g_window->window, desktop.w * 2 / 3, desktop.h * 2 / 3);
			SDL_SetWindowPosition(g_window->window, static_cast<int>(SDL_WINDOWPOS_CENTERED_DISPLAY(display)),
			                      static_cast<int>(SDL_WINDOWPOS_CENTERED_DISPLAY(display)));
		}
	}
	std::printf("[pantalla] %s\n", fullscreen ? "modo ventana" : "pantalla completa");
	std::fflush(stdout);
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
			case SDLK_SPACE:
				// KYTY_KBM: Space is a game key (roll), not pause.
				if (!HostInputKbmEnabled()) SetPause(game, !game.paused.load(std::memory_order_acquire));
				break;
			// (rtq1) F10 with KYTY_RTQ: the ray-traced effects' debug view on / off (rtq.h).
			case SDLK_F10:
				// (rpost1) KYTY_REFL_POST: F10 the reflection's light after the upscaler ON / OFF (same place, A/B by eye).
				if (Libs::Graphics::FrameGen::RtReflPostWanted() && !key.repeat) {
					const bool v = Libs::Graphics::FrameGen::RtReflPostToggle();
					std::printf("RT reflections: post-upscale %s (F10)\n", v ? "ON" : "OFF");
					std::fflush(stdout);
					Loader::DemonsSoulsWarp::ShowNotice(v ? "Reflejos tras el reescalado: ON (F10)" : "Reflejos tras el reescalado: OFF (F10)", 3);
				} else if (Rtq::Wanted() && !key.repeat) {
					const bool v = !Rtq::debug_view.load(std::memory_order_relaxed);
					Rtq::debug_view.store(v, std::memory_order_relaxed);
					Loader::DemonsSoulsWarp::ShowNotice(v ? "RTQ: vista de depuracion ON (F10)" : "RTQ: vista de depuracion OFF (F10)", 2);
				}
				break;
			// F9: a debug snapshot of the picture shown (src/local/debug-snapshot.h), the game paused; F9 again resumes.
			case SDLK_F9:
				// (pt1) BB_PATHTRACING=1: F9 turns the path tracing on / off (A/B); the snapshot keeps F9 otherwise.
				if (Libs::Graphics::PathTrace::Requested()) {
					if (!key.repeat) {
						Libs::Graphics::PathTrace::ToggleLive();
						Loader::DemonsSoulsWarp::ShowNotice("Path tracing: F9 (ver [pt] en el log)", 2);
					}
					break;
				}
				if (!key.repeat) {
					if (!game.paused.load(std::memory_order_acquire)) {
						const auto folder = DebugSnapshot::Take(g_window != nullptr ? g_window->window : nullptr);
						SetPause(game, true);
						Loader::DemonsSoulsWarp::ShowNotice(folder.empty() ? "Snapshot failed; paused (F9 resumes)"
						                                                   : "Paused: snapshot " + folder + " (F9 resumes)",
						                                    5);
					} else {
						SetPause(game, false);
					}
				}
				break;
			// F8: the emulator's overlay off, the frame rate, detailed, off... (it starts as the launcher's Overlay).
			case SDLK_F8:
				if (!key.repeat) {
					PerfOverlay::CycleLevel();
				}
				break;
			// (rtq2) F12 with KYTY_RTQ2_PROBE=1: one whole frame recorded (rtq2-probe.h).
			case SDLK_F12:
				// (onda4) with KYTY_ONDA_DUMP=1: a sequence of images (onda-dump.h) and the first frame's call list instead.
				if (!key.repeat && OndaDump::Wanted()) OndaDump::Arm();
				else if (!key.repeat && Rtq2Probe::Wanted()) Rtq2Probe::Trigger();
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
	// KYTY_KBM: motion and wheel go to the mouse stick (and are not logged: a 1000 Hz mouse would flood the log).
	if (mb.motion && HostInputMouseMotion(mb.motion_x, mb.motion_y)) return;
	if (mb.wheel && HostInputMouseWheel(mb.y)) return;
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

// A pad at a device index opened once and connected (a pad mapped late is opened by GenericJoystickAdded; its
// "controller added", if one still comes, finds it open).
static void OpenPadAt(int index) {
	{ // (iconos-xbox) The last pad seen: PlayStation's (DualSense / DualShock) or another (XInput, Xbox...).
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
		Controller::Connect(SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)));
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

	// (remap-back) A saved 'Mapear mando' map always lists back=None (its default there), so with any map the View / Back
	// button of a pad without a touch pad (Xbox 360 / One / Series) did nothing: no touch pad at all (messages,
	// gestures). On such a pad, back=None or back=TouchPad is the touch-pad press below, as without a map. A pad with a
	// touch pad (DualSense, DualShock 4) keeps its map as it is.
	const bool back_as_touch = (f.down || f.up) && f.button == SDL_CONTROLLER_BUTTON_BACK && GetPadRemap().active &&
	                           (GetPadRemap().button[SDL_CONTROLLER_BUTTON_BACK] == 0 ||
	                            GetPadRemap().button[SDL_CONTROLLER_BUTTON_BACK] == Controller::PAD_BUTTON_TOUCH_PAD) &&
	                           [&f] {
		                           auto* pad = SDL_GameControllerFromInstanceID(static_cast<SDL_JoystickID>(f.id));
		                           return pad != nullptr && SDL_GameControllerGetNumTouchpads(pad) == 0;
	                           }();
	if ((f.down || f.up) && GetPadRemap().active && !back_as_touch) {
		if (f.button >= 0 && f.button < SDL_CONTROLLER_BUTTON_MAX) {
			PadRemapPress(f.id, GetPadRemap().button[f.button], f.down);
		}
	} else if ((f.down || f.up) && f.button == SDL_CONTROLLER_BUTTON_BACK && [] {
		           // (select-tp) Select/View/Back acts as the PS5 touchpad press (the game's toolbelt: messages,
		           // gestures) on any pad; a touch on the left half, as Backspace on the keyboard. KYTY_SELECT_TOUCHPAD=0: off.
		           static const bool on = [] {
			           const char* v = std::getenv("KYTY_SELECT_TOUCHPAD");
			           return v == nullptr || *v != '0';
		           }();
		           return on;
	           }()) {
		Controller::SetTouchPad(f.id, 0, f.down, 0.25f, 0.5f);
		Controller::SetButton(f.id, Controller::PAD_BUTTON_TOUCH_PAD, f.down);
	} else if (f.down || f.up) {
		const auto button = ControllerButtonToPadButton(f.button);
		if (button != 0) {
			Controller::SetButton(f.id, button, f.down);
		}
	}

	if (f.axis && GetPadRemap().active && ControllerAxisIsTrigger(f.axis_id)) {
		auto&      remap    = GetPadRemap();
		const int  side     = f.axis_id == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? 0 : 1;
		const auto natural  = side == 0 ? Controller::PAD_BUTTON_L2 : Controller::PAD_BUTTON_R2;
		const auto target   = remap.trigger[side];
		if (target == natural) {
			Controller::SetAxis(f.id, ControllerAxisFromSdl(f.axis_id), ControllerAxisValueFromSdl(f.axis_id, f.axis_value));
		} else {
			// A trigger on another control: a press past 30%, released below 20%.
			const int  value = ControllerAxisValueFromSdl(f.axis_id, f.axis_value);
			const bool down  = remap.trigger_down[side] ? value > 51 : value > 76;
			if (down != remap.trigger_down[side]) {
				remap.trigger_down[side] = down;
				PadRemapPress(f.id, target, down);
			}
		}
	} else if (f.axis) {
		const auto axis = ControllerAxisFromSdl(f.axis_id);
		if (axis != Controller::Axis::AxisMax) {
			Controller::SetAxis(f.id, axis,
			                    ControllerAxisValueFromSdl(f.axis_id, f.axis_value));
		}
	}
}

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
			ExclusiveFullscreen::g_wanted.store(false);
			Blackbox::g_minimized.store(true, std::memory_order_relaxed);
			LOGF("Window %" PRIu32 " minimized\n", window_event.windowID);
			break;
		case SDL_WINDOWEVENT_MAXIMIZED:
			Blackbox::g_minimized.store(false, std::memory_order_relaxed);
			LOGF("Window %" PRIu32 " maximized\n", window_event.windowID);
			break;
		case SDL_WINDOWEVENT_RESTORED:
			if ((SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS) != 0) ExclusiveFullscreen::g_wanted.store(true);
			Blackbox::g_minimized.store(false, std::memory_order_relaxed);
			LOGF("Window %" PRIu32 " restored\n", window_event.windowID);
			break;
		case SDL_WINDOWEVENT_ENTER:
			LOGF("Mouse entered window %" PRIu32 "\n", window_event.windowID);
			break;
		case SDL_WINDOWEVENT_LEAVE:
			LOGF("Mouse left window %" PRIu32 "\n", window_event.windowID);
			break;
		case SDL_WINDOWEVENT_FOCUS_GAINED:
			ExclusiveFullscreen::g_wanted.store(true);
			LOGF("Window %" PRIu32 " gained keyboard focus\n", window_event.windowID);
			HostInputFocus(true);
			break;
		case SDL_WINDOWEVENT_FOCUS_LOST:
			ExclusiveFullscreen::g_wanted.store(false);
			LOGF("Window %" PRIu32 " lost keyboard focus\n", window_event.windowID);
			HostInputFocus(false);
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

// (iconos-teclado) The last device used, for "Iconos de botones: Automatico": the keyboard or the mouse (with the port's
// keyboard and mouse on, KYTY_KBM=1) or a pad (a button, or a stick / trigger well past its dead zone). The mouse moving
// counts past 40 counts within 300 ms (a nudge of the desk does not switch).
static void NoteInputDevice(const SDL_Event* e) {
	static const bool kbm = ButtonIcons::KbmOn();
	const auto        pad = [](SDL_JoystickID which) {
        auto*      gc   = SDL_GameControllerFromInstanceID(which);
        const auto  type = gc != nullptr ? SDL_GameControllerGetType(gc) : SDL_CONTROLLER_TYPE_UNKNOWN;
        const bool  sony = gc != nullptr && SDL_GameControllerGetVendor(gc) == 0x054C; // (mando-ps) Sony: DS3/DS4/DualSense/Edge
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
	if (SkipShader::Paint::g_live.load(std::memory_order_relaxed) && (event->type == SDL_KEYDOWN || event->type == SDL_KEYUP)) {
		// KYTY_PAINT_LIVE (skip-shader.h): F6..F10 choose what is left out (their usual uses are off while it is on).
		const SDL_Keycode k = event->key.keysym.sym;
		if (k >= SDLK_F6 && k <= SDLK_F10) {
			if (event->type == SDL_KEYDOWN && event->key.repeat == 0) {
				const std::string label = SkipShader::Paint::Live::Key(6 + static_cast<int>(k - SDLK_F6));
				if (!label.empty()) {
					LOGF("[paint-live] now leaving out: %s\n", label.c_str());
					Loader::DemonsSoulsWarp::ShowNotice("PAINT LIVE: " + label, 3600);
				}
			}
			return;
		}
	}
	// (rdoc1) KYTY_RENDERDOC=1: F12 captures one frame with RenderDoc (renderDoc.cpp); F12 had no other use. Before the
	// port's menu so it cannot take it; without KYTY_RENDERDOC the key goes on as before.
	if (event->type == SDL_KEYDOWN && event->key.keysym.sym == SDLK_F12 && Libs::Graphics::RenderDocAvailable()) {
		if (event->key.repeat == 0) {
			Libs::Graphics::RenderDocRequestCapture(); // (no on-screen notice: it would be drawn into the captured frame)
		}
		return;
	}
	if (PortLive::g_hooks != nullptr && PortLive::g_hooks->event != nullptr && PortLive::g_hooks->event(*event)) {
		return; // (the PC port's options menu)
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

		case SDL_AUDIODEVICEADDED:
		case SDL_AUDIODEVICEREMOVED:
			// ([audiodev], always) A Windows output device added, lost or reset: a sound gap after the emulator.
			std::printf("[audiodev] dispositivo de audio %s (salida %d, id %u) a los %.1f s\n",
			            event->type == SDL_AUDIODEVICEADDED ? "anadido" : "perdido/quitado", event->adevice.iscapture ? 0 : 1,
			            static_cast<unsigned>(event->adevice.which), static_cast<double>(SDL_GetTicks64()) / 1000.0);
			std::fflush(stdout);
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

// KYTY_OUTPUT_HEIGHT (the launcher's "Resolución", loader/demonsSoulsRenderSize.h): full screen at that resolution.
// The display mode of that height at the desktop's aspect (16:9: 1280x720, 1920x1080, 2560x1440, 3840x2160), at the
// desktop's refresh rate when the display has it at that size (else its highest), so the swapchain is made at it and
// the display (or the GPU's scaler) fills the panel with it. False with no such mode (4K on a 1440 monitor without DSR
// or VSR) or the desktop already at that height: the desktop's own size, as before.
// (modo-grafico 4k, 09/12) KYTY_SCREEN_HEIGHT: the screen the player chose in the launcher (the game's frame,
// KYTY_OUTPUT_HEIGHT, is 2160 with a graphics mode whatever the screen). Unset: KYTY_OUTPUT_HEIGHT as before.
static int ScreenHeightWanted() {
	if (const char* v = std::getenv("KYTY_SCREEN_HEIGHT"); v != nullptr && *v != '\0') {
		const int h = std::atoi(v);
		if (h >= 360 && h <= 4320) return h;
	}
	return static_cast<int>(Loader::DemonsSoulsRenderSize::RequestedOutputHeight());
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
		// (The desktop's aspect within 2 %, or 16:9 itself: the 3D is 16:9 unless KYTY_RENDER_ASPECT.)
		const bool shape = std::fabs(mode_aspect / aspect - 1.0) < 0.02 ||
		                   mode.w == static_cast<int>(Loader::DemonsSoulsRenderSize::RequestedOutputWidth());
		if (!shape) continue;
		// The desktop's aspect first, then its refresh rate, then the highest.
		const int score = (std::fabs(mode_aspect / aspect - 1.0) < 0.02 ? 1 << 20 : 0) +
		                  (mode.refresh_rate == desktop.refresh_rate ? 1 << 19 : 0) + std::min(mode.refresh_rate, 1 << 18) +
		                  (mode.format == desktop.format ? 1 << 18 : 0);
		if (score > best) {
			best = score;
			out  = mode;
		}
	}
	return best >= 0;
}

static void WindowCreate(WindowContext& context) {
	EXIT_IF(context.window != nullptr);
	EXIT_IF(context.graphic_ctx.screen_width == 0);
	EXIT_IF(context.graphic_ctx.screen_height == 0);

	int width  = static_cast<int>(context.graphic_ctx.screen_width);
	int height = static_cast<int>(context.graphic_ctx.screen_height);

	SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS4_RUMBLE, "1");
	SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5_RUMBLE, "1");
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	SDL_SetHint(SDL_HINT_WINDOWS_DPI_SCALING, "0");
	// Pixel-exact windows and swapchains on scaled displays: without per-monitor awareness a
	// 200% desktop gets a half-size swapchain that the compositor stretches back (blurry).
	SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
#endif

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

	if (SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0) {
		EXIT("%s\n", SDL_GetError());
	}
	HostInputInit();
	InitializeSystemOverlayInput();

	// A window larger than the screen it opens on (2560x1440 on a 1080p or 1440p one) would hang
	// off it, title bar included: the same shape scaled into the usable area, 5% of its height
	// left for the title bar.
	// KYTY_EXCLUSIVE_FULLSCREEN=1: the window opens full screen (a borderless popup over the whole monitor at its
	// current mode); the swapchain then takes the display exclusively.
	const bool fullscreen = Config::FullscreenEnabled() || ExclusiveFullscreen::Requested();
	if (SDL_Rect usable {}; !fullscreen && SDL_GetDisplayUsableBounds(0, &usable) == 0) {
		const double scale = std::min(usable.w / static_cast<double>(width), usable.h * 0.95 / height);
		if (scale < 1.0) {
			width                             = static_cast<int>(width * scale) & ~1;
			height                            = static_cast<int>(height * scale) & ~1;
			context.graphic_ctx.screen_width  = static_cast<uint32_t>(width);
			context.graphic_ctx.screen_height = static_cast<uint32_t>(height);
		}
	}

	LOGF("WindowCreate(): width = %d, height = %d\n", width, height);

	uint32_t window_flags = WindowContext::InitialWindowFlags(fullscreen);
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
#if defined(_WIN32)
	// KYTY_FRAMEGEN: Streamline must be initialized before SDL loads Vulkan with the window, and
	// then becomes that loader (the instance and device are created through it).
	Libs::Graphics::FrameGen::Initialize();
#endif
	context.window = SDL_CreateWindow(KYTY_SDL_WINDOW_CAPTION, KYTY_SDL_WINDOWPOS_CENTERED,
	                                  KYTY_SDL_WINDOWPOS_CENTERED, width, height, window_flags);

	if (context.window == nullptr) {
		EXIT("%s\n", SDL_GetError());
	}

	// KYTY_OUTPUT_HEIGHT: full screen at the chosen resolution (OutputDisplayMode); the swapchain is then made at it.
	// (11-21) The display is no longer switched to a lower resolution (the desktop and the loading picture came out
	// enlarged): full screen at the desktop's resolution and the presenter scales the game's frames to it.
	// KYTY_OUTPUT_SWITCH_DISPLAY=1 switches it as before.
	const bool switch_display = [] { const char* v = std::getenv("KYTY_OUTPUT_SWITCH_DISPLAY"); return v != nullptr && v[0] == '1'; }(); // (11-22) default off: full screen at the desktop's native resolution, the presenter scales the game to it (no desktop resolution change). =1 switches the display as before (smaller swapchain, less VRAM).
	if (fullscreen && Loader::DemonsSoulsRenderSize::RequestedOutputHeight() != 0) {
		const int       display = std::max(0, SDL_GetWindowDisplayIndex(context.window));
		SDL_DisplayMode mode {}, desktop {};
		SDL_GetDesktopDisplayMode(display, &desktop);
		// (modo-grafico 4k, 09/12) A screen above the desktop's (3840x2160 through NVIDIA DSR / AMD VSR on a 1440p
		// desktop) is switched to by default, as any PC game does: the swapchain is then really 3840x2160. Below the
		// desktop's, only with KYTY_OUTPUT_SWITCH_DISPLAY=1 (11-21: the desktop came out enlarged).
		const int  wanted_h = ScreenHeightWanted();
		const bool up       = wanted_h > desktop.h && !(std::getenv("KYTY_OUTPUT_SWITCH_DISPLAY") != nullptr &&
		                                         std::getenv("KYTY_OUTPUT_SWITCH_DISPLAY")[0] == '0');
		if ((switch_display || up) && OutputDisplayMode(display, mode)) {
			// (Not minimized when another window - the metrics overlay, the launcher - takes the focus: the display
			// stays at that mode with the game behind it, as with the desktop's full screen.)
			SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
			if (SDL_SetWindowDisplayMode(context.window, &mode) == 0 &&
			    SDL_SetWindowFullscreen(context.window, static_cast<uint32_t>(SDL_WINDOW_FULLSCREEN)) == 0) {
				context.graphic_ctx.screen_width  = static_cast<uint32_t>(mode.w);
				context.graphic_ctx.screen_height = static_cast<uint32_t>(mode.h);
				std::printf("Resolution: full screen at %dx%d, %d Hz (the display switched from the desktop's %dx%d for "
				            "the screen chosen, %d; the swapchain is made at it)\n",
				            mode.w, mode.h, mode.refresh_rate, desktop.w, desktop.h, wanted_h);
			} else {
				std::printf("Resolution: the display could not switch to %dx%d (%s): full screen at the desktop's %dx%d\n",
				            mode.w, mode.h, SDL_GetError(), desktop.w, desktop.h);
				SDL_SetWindowFullscreen(context.window, static_cast<uint32_t>(SDL_WINDOW_FULLSCREEN_DESKTOP));
			}
		} else {
			std::printf("Resolution: screen %d (game frame %u): %s; full screen at the desktop's %dx%d (the presenter scales "
			            "the game's frames to it)\n",
			            wanted_h, Loader::DemonsSoulsRenderSize::RequestedOutputHeight(),
			            desktop.h == wanted_h ? "the desktop is at that height"
			            : wanted_h < desktop.h ? "below the desktop (KYTY_OUTPUT_SWITCH_DISPLAY=1 switches)"
			                                   : "the display offers no mode of that height (DSR/VSR off?)",
			            desktop.w, desktop.h);
			// (modo-grafico, 09/12) The modes above the desktop the display offers (NVIDIA DSR / AMD VSR): the launcher's
			// "Resolución" must be one of them for the game to switch the display to it (settings.ini resolucion=).
			std::string above;
			for (int i = 0; i < SDL_GetNumDisplayModes(display); ++i) {
				SDL_DisplayMode m {};
				if (SDL_GetDisplayMode(display, i, &m) == 0 && m.h > desktop.h && above.find(std::to_string(m.w) + "x" + std::to_string(m.h) + " ") == std::string::npos)
					above += std::to_string(m.w) + "x" + std::to_string(m.h) + " ";
			}
			std::printf("Resolution: modes above the desktop (DSR/VSR): %s\n", above.empty() ? "none" : above.c_str());
		}
		std::fflush(stdout);
	} else if (const char* mode = std::getenv("KYTY_DISPLAY_MODE"); mode != nullptr && fullscreen) {

		int w = 0, h = 0;
		if (std::sscanf(mode, "%dx%d", &w, &h) == 2 && w > 0 && h > 0) {
			SDL_DisplayMode want {}, got {};
			want.w = w;
			want.h = h;
			const int display = std::max(0, SDL_GetWindowDisplayIndex(context.window));
			if (SDL_GetClosestDisplayMode(display, &want, &got) != nullptr && SDL_SetWindowDisplayMode(context.window, &got) == 0 &&
			    SDL_SetWindowFullscreen(context.window, SDL_WINDOW_FULLSCREEN) == 0) {
				context.graphic_ctx.screen_width  = static_cast<uint32_t>(got.w);
				context.graphic_ctx.screen_height = static_cast<uint32_t>(got.h);
				std::printf("Display: full screen at %dx%d %d Hz (asked %dx%d)\n", got.w, got.h, got.refresh_rate, w, h);
			} else {
				std::printf("Display: no %dx%d mode (%s): the desktop's\n", w, h, SDL_GetError());
			}
			std::fflush(stdout);
		}
	}

	// Resizable, so the title bar's maximize button is enabled: Windows greys it out for a
	// fixed-size window. Only the presented image follows the window - the guest keeps rendering
	// at its own resolution, the swapchain takes the new client size and the present blit scales
	// the frame into it (KYTY_PRESENT_ASPECT=fit keeps the aspect ratio instead of stretching).
	SDL_SetWindowResizable(context.window, SDL_TRUE);
	context.UpdateIcon();
	if (PortLive::g_hooks != nullptr && PortLive::g_hooks->window_created != nullptr) {
		PortLive::g_hooks->window_created(context.window); // (the PC port: its own icon)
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
	auto& presenter = *window->presenter;
	g_window        = std::move(window);
	return presenter;
}

void WindowRun() {
	KYTY_PROFILER_THREAD("Thread_Window");
	EXIT_IF(g_window == nullptr);

	g_window->Run();
	g_window->render_context->GetPipelineCache().StopWarmup();
	g_window->render_context->GetPipelineCache().ReportSession();
	g_window->render_context->GetPipelineCache().Save();
}

// (pantalla-vivo) The menu's Resolucion de pantalla in a window: the window's client size, on the window's thread (the
// swapchain then follows the client size, as when the player resizes it). Full screen (desktop or exclusive): false,
// the swapchain stays the display's and the presenter scales the game's frame to it.
// (teclas-f2) F2 in the game (the port's menu, window thread): full screen <-> window, as F11 / Alt+Enter.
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
		SDL_RestoreWindow(g_window->window); // (from maximized)
		SDL_SetWindowSize(g_window->window, static_cast<int>(width), static_cast<int>(height));
		int w = 0, h = 0;
		SDL_GetWindowSize(g_window->window, &w, &h);
		std::printf("[menu-nativo] PANTALLA: ventana a %ux%u (pedido %ux%u; la swapchain sigue al tamano de la ventana)\n",
		            static_cast<uint32_t>(w), static_cast<uint32_t>(h), width, height);
		std::fflush(stdout);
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

void WindowContext::UpdateTitle() {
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
	static double   current_fps = 0.0;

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
	if (now - fps_start >= frequency) {
		current_fps = static_cast<double>(fps_frames) * static_cast<double>(frequency) /
		              static_cast<double>(now - fps_start);
		fps_start   = now;
		fps_frames  = 0;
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
	if (const auto waypoints = Loader::DemonsSoulsWarp::RecordedWaypoints(); waypoints != 0) {
		text += fmt::format(", waypoints: {}", waypoints);
	}

	if (PortLive::g_hooks != nullptr && PortLive::g_hooks->title != nullptr) text = PortLive::g_hooks->title();
	PostToMainThread([this, text = std::move(text)] {
		SDL_SetWindowTitle(window, text.c_str());
		title_posted.store(false, std::memory_order_release);
	});
}

} // namespace Libs::Graphics
