#include "loader/demonsSoulsSkipIntro.h"
#include "local/port-live.h"
#include "libs/controller.h"

#include "SDL.h"
#include "common/assert.h"
#include "common/common.h"
#include "common/emulatorConfig.h"
#include "common/logging/log.h"
#include "common/stringUtils.h"
#include "common/threads.h"
#include "kernel/pthread.h"
#include "libs/errno.h"
#include "libs/libs.h"
#include "libs/padData.h"
#include "graphics/presentation/videoOut.h"
#include "loader/demonsSoulsWarp.h"
#include "local/anti-lag.h"
#include "local/retardo-ab.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

namespace Libs::Controller {

LIB_NAME("Pad", "Pad");

constexpr int PAD_ERROR_INVALID_ARG    = -2137915391; /* 0x80920001 */
constexpr int PAD_ERROR_INVALID_HANDLE = -2137915389; /* 0x80920003 */

constexpr uint32_t RUMBLE_DURATION_MS = 0xffff;
constexpr uint32_t RELEASE_FLUSH_MS   = 50;
constexpr uint64_t DROP_REPORT_MS     = 5000;

// The newest unread input state takes an event that changes no button and no touch (GameController::AddState).
// KYTY_PAD_STATE_COALESCE=0: every input event a state of its own, as before.
static bool StateCoalescing() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_PAD_STATE_COALESCE");
		return value == nullptr || std::string_view(value) != "0";
	}();
	return on;
}

struct PadControllerInformation {
	float    touch_pixel_density;
	uint16_t touch_resolution_x;
	uint16_t touch_resolution_y;
	uint8_t  stick_dead_zone_left;
	uint8_t  stick_dead_zone_right;
	uint8_t  connection_type;
	uint8_t  connected_count;
	bool     connected;
	int      device_class;
	uint8_t  reserve[8];
};

struct PadLightBarParam {
	uint8_t r;
	uint8_t g;
	uint8_t b;
	uint8_t reserve;
};

struct PadVibrationParam {
	uint8_t large_motor;
	uint8_t small_motor;
};

struct PadTriggerEffectCommand {
	uint32_t mode;
	uint8_t  reserve[4];
	uint8_t  data[48];
};

struct PadTriggerEffectParam {
	uint8_t                 trigger_mask;
	uint8_t                 reserve[7];
	PadTriggerEffectCommand command[2];
};

static_assert(sizeof(PadTriggerEffectCommand) == 56);
static_assert(sizeof(PadTriggerEffectParam) == 120);

struct DualSenseEffects {
	uint8_t enable_bits;
	uint8_t reserve[9];
	uint8_t right_trigger[11];
	uint8_t left_trigger[11];
};

static_assert(sizeof(DualSenseEffects) == 32);

struct ControllerState {
	struct Touch {
		uint8_t  id   = 0;
		bool     down = false;
		uint16_t x    = 0;
		uint16_t y    = 0;
	};

	uint64_t time                                  = 0;
	uint32_t buttons                               = 0;
	int      axes[static_cast<int>(Axis::AxisMax)] = {128, 128, 128, 128, 0, 0};
	Touch    touch[2];
};

class GameController {
public:
	GameController() = default;

	KYTY_CLASS_NO_COPY(GameController);

	void Connect(int id);
	void Disconnect(int id);
	void Button(int id, uint32_t button, bool down);
	void Axis(int id, Axis axis, int value);
	void RightStick(int id, int x, int y);
	void TouchPad(int id, int finger, bool down, float x, float y);
	void ResetInputState();
	void ReleaseHostPads();
	void GetConnectionInfo(bool* flag, int* count);
	void SetVibration(uint8_t large_motor, uint8_t small_motor);
	void SetLightBar(uint8_t r, uint8_t g, uint8_t b);
	bool SetTriggerEffect(const PadTriggerEffectParam& param);
	int32_t GetTriggerEffectState(bool left);
	void ReadState(ControllerState* state, bool* flag, int* count);
	int  ReadStates(ControllerState* states, int states_num, bool* flag, int* count);

private:
	static constexpr uint32_t STATES_MAX = 64;

	void CheckActive();
	bool Claim(int id, bool significant, bool press = false);
	int  StickDeadZone(int id, Controller::Axis axis, int value);
	void LogActive(const char* why);
	void AddState();
	void CountDroppedState();
	void ReportDroppedStates();

	Common::Mutex    m_mutex;
	std::vector<int> m_connected_ids;
	// pad-dz (23-11): per host pad, the radial dead zone of each stick (0..1 of full travel; 0: none) and the sticks' last
	// raw values (0..255), so that one axis's event is filtered with the other axis of the same stick.
	struct PadInfo {
		int     id       = 0;
		float   dz[2]    = {0.0f, 0.0f};
		int     raw[4]   = {128, 128, 128, 128};
		float   center[4] = {127.5f, 127.5f, 127.5f, 127.5f}; // each stick axis's rest (calibrated on connect)
		bool    dead[4]   = {false, false, false, false};     // an axis resting at an end: not a stick (bad mapping)
		float   outer     = 1.0f; // (pad-outer) the travel that already gives the full range (non-PlayStation pads: 90%)
	};
	std::vector<PadInfo> m_pads;
	uint64_t             m_active_input_ms = 0; // SDL ticks of the player-1 pad's last significant input
	int              m_active_id       = -1;
	bool             m_connected       = false;
	int              m_connected_count = 0;
	ControllerState  m_state;
	ControllerState  m_states[STATES_MAX];
	bool             m_obtained[STATES_MAX] {};
	uint32_t         m_states_num    = 0;
	uint32_t         m_first_state   = 0;
	uint8_t          m_next_touch_id = 1;
	// Every effect the game set, whether or not the host pad could reproduce it:
	// scePadGetTriggerEffectState answers from it (m_trigger_sent keeps the sent one only).
	PadTriggerEffectParam m_state_effect {};
	// Input states dropped from the history before a read took them (AddState): in all, since the last report, and when
	// that was (SDL ticks; none yet: m_dropped_reported).
	uint64_t         m_dropped_states     = 0;
	uint64_t         m_dropped_unreported = 0;
	uint64_t         m_dropped_report_ms  = 0;
	bool             m_dropped_reported   = false;
};

static GameController* g_controller = nullptr;

// pad-rumble (23-11): the motors are set on a thread of their own. SDL_GameControllerRumble on an XInput pad is
// XInputSetState, which waits for the pad: a wireless Xbox 360 pad (the PC receiver) takes milliseconds per call and its
// radio link carries the input too. The haptics-as-rumble path (the audio thread, every buffer whose loudness changed)
// called it under the pad mutex: the game's pad read and the SDL event thread waited on it, and the link flooded with
// motor reports (late or lost presses, stick lag, audio hitches). Now SetVibration only stores the wanted levels; the
// thread sends the newest one, at most every 50 ms to an XInput pad (16 ms to others), never under the pad mutex.
// KYTY_PAD_RUMBLE_THREAD=0: the old direct call.
namespace Rumble {
static std::mutex              g_mutex;
static std::condition_variable g_cv;
static int                     g_pad_id  = -1;   // the player-1 pad (SDL instance id), -1/keyboard: none
static int                     g_large   = 0;
static int                     g_small   = 0;
static uint64_t                g_seq     = 0;    // bumped on every change of the above
static bool                    g_started = false;
static bool                    g_stop    = false;
static std::atomic<bool>       g_running {false};

static bool Enabled() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PAD_RUMBLE_THREAD");
		return v == nullptr || *v != '0';
	}();
	return on;
}

static void Worker() {
	int      sent_pad = -1, sent_large = -1, sent_small = -1;
	uint64_t seen_seq = 0;
	auto     last     = std::chrono::steady_clock::time_point {};
	bool     slow_logged = false;
	for (;;) {
		int pad_id = -1, large = 0, small = 0;
		{
			std::unique_lock<std::mutex> lock(g_mutex);
			g_cv.wait(lock, [&] { return g_stop || g_seq != seen_seq; });
			if (g_stop) break;
			seen_seq = g_seq;
			pad_id   = g_pad_id;
			large    = g_large;
			small    = g_small;
		}
		if (pad_id < 0 || (pad_id == sent_pad && large == sent_large && small == sent_small)) {
			continue;
		}
		bool xinput = false;
		SDL_LockJoysticks();
		auto* pad = SDL_GameControllerFromInstanceID(static_cast<SDL_JoystickID>(pad_id));
		if (pad != nullptr) {
			const auto type = SDL_GameControllerGetType(pad);
			xinput = type == SDL_CONTROLLER_TYPE_XBOX360 || type == SDL_CONTROLLER_TYPE_XBOXONE ||
			         (type != SDL_CONTROLLER_TYPE_PS5 && type != SDL_CONTROLLER_TYPE_PS4 &&
			          SDL_GameControllerGetPlayerIndex(pad) >= 0);
		}
		SDL_UnlockJoysticks();
		if (pad == nullptr) {
			continue;
		}
		// Spacing: the newest levels after the wait (a burst collapses into one report). A stop (0/0) is never held
		// back longer than the spacing either.
		const auto gap  = std::chrono::milliseconds(xinput ? 50 : 16);
		const auto next = last + gap;
		if (const auto now = std::chrono::steady_clock::now(); now < next) {
			std::unique_lock<std::mutex> lock(g_mutex);
			g_cv.wait_until(lock, next, [] { return g_stop; });
			if (g_stop) break;
			seen_seq = g_seq;
			pad_id   = g_pad_id;
			large    = g_large;
			small    = g_small;
			if (pad_id < 0) continue;
		}
		const auto t0 = std::chrono::steady_clock::now();
		SDL_LockJoysticks();
		if (auto* p = SDL_GameControllerFromInstanceID(static_cast<SDL_JoystickID>(pad_id)); p != nullptr) {
			(void)SDL_GameControllerRumble(p, static_cast<uint16_t>(large * 0x101U),
			                               static_cast<uint16_t>(small * 0x101U), RUMBLE_DURATION_MS);
		}
		SDL_UnlockJoysticks();
		last = std::chrono::steady_clock::now();
		const auto ms = std::chrono::duration<double, std::milli>(last - t0).count();
		if (ms > 4.0 && !slow_logged) {
			slow_logged = true;
			std::printf("[pad] vibración lenta en este mando: %.1f ms por envío (inalámbrico); va en su propio hilo, "
			            "espaciada %d ms\n", ms, xinput ? 50 : 16);
			std::fflush(stdout);
		}
		sent_pad   = pad_id;
		sent_large = large;
		sent_small = small;
	}
	g_running.store(false);
}

static void Set(int pad_id, int large, int small) {
	std::lock_guard<std::mutex> lock(g_mutex);
	if (g_stop) return;
	if (!g_started) {
		g_started = true;
		g_running.store(true);
		std::thread(Worker).detach();
	}
	if (g_pad_id == pad_id && g_large == large && g_small == small) return;
	g_pad_id = pad_id;
	g_large  = large;
	g_small  = small;
	g_seq++;
	g_cv.notify_one();
}

// The player-1 pad changed: the motors follow it (the old pad is stopped by its own last levels, 0 in practice).
static void SetPad(int pad_id) {
	std::lock_guard<std::mutex> lock(g_mutex);
	if (!g_started || g_pad_id == pad_id) {
		g_pad_id = pad_id;
		return;
	}
	g_pad_id = pad_id;
	g_seq++;
	g_cv.notify_one();
}

// Before the pads close: the thread ends (waits up to 100 ms for a send in flight).
static void Stop() {
	{
		std::lock_guard<std::mutex> lock(g_mutex);
		g_stop = true;
		g_cv.notify_one();
	}
	for (int i = 0; i < 100 && g_running.load(); i++) {
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}
} // namespace Rumble

// SetScriptedInput's values; `until` (steady clock ns, 0: none) is written last.
struct ScriptedInput {
	std::atomic<int64_t>                until {0};
	std::array<std::atomic<int32_t>, 4> axes {};
	std::atomic<uint32_t>               buttons {0};
};
static ScriptedInput g_scripted;
static std::atomic<RightStickProvider> g_right_stick_provider {nullptr};

// Once per guest read: the mouse's stick (KYTY_KBM) over every state this read returns.
static void ApplyRightStickProvider(ControllerState* states, int num) {
	const auto provider = g_right_stick_provider.load(std::memory_order_acquire);
	int        x        = 128;
	int        y        = 128;
	if (provider == nullptr || !provider(&x, &y)) {
		return;
	}
	for (int i = 0; i < num; i++) {
		states[i].axes[static_cast<int>(Axis::RightX)] = x;
		states[i].axes[static_cast<int>(Axis::RightY)] = y;
	}
}

static int64_t SteadyNanoseconds() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

static void pad_fill_data(PadData* data, const ControllerState& state, bool connected,
                          int connected_count) {
	EXIT_IF(data == nullptr);

	std::memset(data, 0, sizeof(*data));

	data->buttons           = state.buttons;
	data->left_stick_x      = state.axes[static_cast<int>(Axis::LeftX)];
	data->left_stick_y      = state.axes[static_cast<int>(Axis::LeftY)];
	data->right_stick_x     = state.axes[static_cast<int>(Axis::RightX)];
	data->right_stick_y     = state.axes[static_cast<int>(Axis::RightY)];
	data->analog_buttons_l2 = state.axes[static_cast<int>(Axis::TriggerLeft)];
	data->analog_buttons_r2 = state.axes[static_cast<int>(Axis::TriggerRight)];
	data->orientation_w     = 1.0f;
	for (const auto& touch: state.touch) {
		if (touch.down) {
			auto& output = data->touch_data.touch[data->touch_data.touch_num++];
			output.x     = touch.x;
			output.y     = touch.y;
			output.id    = touch.id;
		}
	}
	if (const auto until = g_scripted.until.load(std::memory_order_acquire); until != 0 && SteadyNanoseconds() < until) {
		uint8_t* axes[] = {&data->left_stick_x, &data->left_stick_y, &data->right_stick_x, &data->right_stick_y};
		for (size_t i = 0; i < 4; i++) {
			if (const auto value = g_scripted.axes[i].load(std::memory_order_relaxed); value >= 0) {
				*axes[i] = static_cast<uint8_t>(std::min(value, 255));
			}
		}
		data->buttons |= g_scripted.buttons.load(std::memory_order_relaxed);
	}
	// The player's first button (the world gate in videoOut.cpp starts from it).
	if (connected && data->buttons != 0) Libs::VideoOut::NotePlayerInput();
	// (11-10) KYTY_SKIP_INTRO=1 (the launcher's "Saltar intro"): X pressed for the game while a movie plays in the first
	// 2 minutes (the PlayStation logo), and once early in the first in-engine cinematic (the opening voidwalk) in the
	// first 4 minutes. Not tied to the player's first button (a press during the logo must not cancel the cinematic's).
	{
		static const bool skip = [] {
			const char* v = std::getenv("KYTY_SKIP_INTRO");
			return v != nullptr && std::strcmp(v, "1") == 0;
		}();
		static const int64_t start     = SteadyNanoseconds();
		static int64_t       cine_seen = 0;
		static bool          cine_done = false, movie_logged = false;
		static int64_t       cine_done_at = 0;
		static bool          title_done   = false;
		if (skip) {
			const int64_t now   = SteadyNanoseconds();
			const int64_t up    = now - start;
			const bool    pulse = (now / 100000000) % 4 == 0; // (100 ms down every 400 ms)
			// The one-shot cinematic skip patch (loader/demonsSoulsSkipIntro.cpp) is removed 6 s after the first
			// cinematic is seen, or 4 minutes after boot, so later cinematics play.
			if (Loader::DemonsSoulsSkipIntro::CinematicSkipArmed()) {
				if (cine_seen != 0 && now - cine_seen > 6000000000LL)
					Loader::DemonsSoulsSkipIntro::Disarm("after the opening cinematic");
				else if (up > 240000000000LL)
					Loader::DemonsSoulsSkipIntro::Disarm("4 minutes after boot");
			}
			if (up < 120000000000LL && Libs::VideoOut::MoviePlaying()) {
				(void)pulse; // (11-11) no X pressed for the player: the game patches do the skipping
				if (!movie_logged) {
					movie_logged = true;
					std::printf("[port] intro: skipping the start-up movie (KYTY_SKIP_INTRO)\n");
				}
			} else if (!cine_done && up < 240000000000LL && (cine_seen != 0 || Libs::VideoOut::CinematicPlaying())) {
				// (from its first detection on, timed by the clock: its file reads stop long before it ends)
				if (cine_seen == 0) cine_seen = now;
				// Pressed 1.5 s into the cinematic (it plays by then) for 150 ms, again at 3 s in case the first was early.
				const int64_t in = now - cine_seen;
				(void)in;
				if (in >= 1350000000) {
					cine_done = true;
					cine_done_at = now;
					std::printf("[port] intro: opening cinematic seen (skipped by the game patch, no X pressed)\n");
				}
			}
			// Then once at the title screen ("press a button"): straight to the main menu, 2 s after the cinematic's skip.
			if (cine_done && !title_done && now - cine_done_at > 2000000000LL) {
				if (now - cine_done_at > 2150000000LL) {
					title_done = true;
					std::printf("[port] intro: title screen reached (no X pressed)\n");
				}
			}
			// Black on screen meanwhile: the movie in the first 2 minutes; the first cinematic from its start until 1 s
			// after the presses (it is gone by then; if not, it shows again rather than staying black).
			// (11-11) Only the start-up movie is hidden: the cinematic window also caught the first in-engine
			// cinematic after loading a save (2 s of black and silence after "Continuar"); the game patch ends the
			// opening cinematic by itself, so nothing needs hiding there.
			const bool hide = up < 120000000000LL && Libs::VideoOut::MoviePlaying();
			Libs::VideoOut::SetIntroHidden(hide);
		}
	}
	// (10-22) Only a stick ends a cutscene's hold (a button, X skipping included, keeps it until the player moves).
	if (connected && (std::abs(data->left_stick_x - 128) > 48 || std::abs(data->left_stick_y - 128) > 48 ||
	                  std::abs(data->right_stick_x - 128) > 48 || std::abs(data->right_stick_y - 128) > 48))
		Libs::VideoOut::NotePlayerActivity();
	data->connected              = connected;
	data->timestamp              = state.time;
	data->connected_count        = static_cast<uint8_t>(std::min(connected_count, 255));
	data->device_unique_data_len = 0;
}

static bool trigger_effect_zones(uint8_t* effect, const uint8_t* strengths, uint8_t type,
                                 uint8_t frequency = 0) {
	uint16_t active = 0;
	uint32_t packed = 0;
	for (int i = 0; i < 10; i++) {
		if (strengths[i] > 8) {
			return false;
		}
		if (strengths[i] != 0) {
			active |= static_cast<uint16_t>(1u << i);
			packed |= static_cast<uint32_t>(strengths[i] - 1u) << (3 * i);
		}
	}

	effect[0] = active != 0 && (type != 0x26 || frequency != 0) ? type : 0x05;
	effect[1] = static_cast<uint8_t>(active);
	effect[2] = static_cast<uint8_t>(active >> 8u);
	effect[3] = static_cast<uint8_t>(packed);
	effect[4] = static_cast<uint8_t>(packed >> 8u);
	effect[5] = static_cast<uint8_t>(packed >> 16u);
	effect[6] = static_cast<uint8_t>(packed >> 24u);
	effect[9] = frequency;
	return true;
}

static bool trigger_effect_to_dualsense(const PadTriggerEffectCommand& command, uint8_t* effect) {
	std::memset(effect, 0, 11);
	effect[0] = 0x05;

	uint8_t strengths[10] = {};
	switch (command.mode) {
		case 0: return true;
		case 1:
			if (command.data[0] > 9 || command.data[1] > 8) {
				return false;
			}
			std::fill(strengths + command.data[0], strengths + 10, command.data[1]);
			return trigger_effect_zones(effect, strengths, 0x21);
		case 2: {
			const auto start    = command.data[0];
			const auto end      = command.data[1];
			const auto strength = command.data[2];
			if (start < 2 || start > 7 || end <= start || end > 8 || strength > 8) {
				return false;
			}
			if (strength == 0) {
				return true;
			}
			const uint16_t zones = static_cast<uint16_t>((1u << start) | (1u << end));
			effect[0]            = 0x25;
			effect[1]            = static_cast<uint8_t>(zones);
			effect[2]            = static_cast<uint8_t>(zones >> 8u);
			effect[3]            = strength - 1u;
			return true;
		}
		case 3:
			if (command.data[0] > 9 || command.data[1] > 8) {
				return false;
			}
			std::fill(strengths + command.data[0], strengths + 10, command.data[1]);
			return trigger_effect_zones(effect, strengths, 0x26, command.data[2]);
		case 4: return trigger_effect_zones(effect, command.data, 0x21);
		case 5: {
			const int start          = command.data[0];
			const int end            = command.data[1];
			const int start_strength = command.data[2];
			const int end_strength   = command.data[3];
			if (start > 8 || end <= start || end > 9 || start_strength < 1 || start_strength > 8 ||
			    end_strength < 1 || end_strength > 8) {
				return false;
			}
			for (int i = start; i < 10; i++) {
				const int delta  = (end_strength - start_strength) * (i - start);
				const int length = end - start;
				strengths[i]     = static_cast<uint8_t>(
				    i >= end ? end_strength
				             : start_strength +
				                   (delta + (delta < 0 ? -length / 2 : length / 2)) / length);
			}
			return trigger_effect_zones(effect, strengths, 0x21);
		}
		case 6: return trigger_effect_zones(effect, command.data + 1, 0x26, command.data[0]);
		default: return false;
	}
}

void Initialize() {
	EXIT_IF(g_controller != nullptr);

	g_controller = new GameController;
	g_controller->Connect(HOST_INPUT_CONTROLLER_ID);
}

void Shutdown() {
	EmergencyShutdown();
	delete g_controller;
	g_controller = nullptr;
}

void EmergencyShutdown() {
	if (g_controller != nullptr) {
		g_controller->ReleaseHostPads();
	}
}

// Stick dead zones (pad-dz, 23-11). XInput's recommended ones (XINPUT_GAMEPAD_LEFT/RIGHT_THUMB_DEADZONE 7849/8689 of
// 32767) for XInput pads (Xbox 360 / One / Series, and any pad in an XInput slot), 15% for every other pad that is not a
// PlayStation one (DirectInput pads: 360 clones, generic USB pads, Switch); a DualSense / DualShock keeps its raw sticks.
// The sticks of an old or cheap pad rest well off center, and the game, made for the DualSense, took that rest as a
// push (the character walked to one side by itself). KYTY_PAD_DEADZONE=<percent> (0-50): both sticks of every pad
// (0: none).
// Rest calibration: on connect each stick axis is read; a rest up to 28% off center becomes that axis's center, one
// resting at an end (beyond 75%: a trigger or a combined-trigger axis taken for a stick by a bad mapping) is held at
// center until it ever passes through the middle (then it is a real stick that was held on connect).
static void PadDeadZones(int id, float* dz, float* center, bool* dead, float* outer) {
	dz[0] = dz[1] = 0.0f;
	if (id == HOST_INPUT_CONTROLLER_ID) return;
	auto* pad = SDL_GameControllerFromInstanceID(static_cast<SDL_JoystickID>(id));
	if (pad == nullptr) return;
	const auto type = SDL_GameControllerGetType(pad);
	const bool sony = type == SDL_CONTROLLER_TYPE_PS5 || type == SDL_CONTROLLER_TYPE_PS4 ||
	                  type == SDL_CONTROLLER_TYPE_PS3;
	const bool xinput = type == SDL_CONTROLLER_TYPE_XBOX360 || type == SDL_CONTROLLER_TYPE_XBOXONE ||
	                    (!sony && SDL_GameControllerGetPlayerIndex(pad) >= 0);
	if (const char* v = std::getenv("KYTY_PAD_DEADZONE"); v != nullptr && *v != '\0') {
		const float pct = std::clamp(static_cast<float>(std::atof(v)), 0.0f, 50.0f);
		dz[0] = dz[1] = pct / 100.0f;
	} else if (xinput) {
		dz[0] = 7849.0f / 32767.0f;
		dz[1] = 8689.0f / 32767.0f;
	} else if (!sony) {
		dz[0] = dz[1] = 0.15f;
	}
	if (sony) return;
	// (pad-outer, upstream b6e75dab, issue #236) An Xbox pad's stick pushed all the way reads a little under its full
	// range at some angles: with the dead zone stretched to the very edge the run broke off and the character walked
	// slowly. From KYTY_PAD_DEADZONE_OUTER percent of the travel (90 by default, 60-100) the stick is at full range.
	{
		const char* v = std::getenv("KYTY_PAD_DEADZONE_OUTER");
		*outer = (v != nullptr && *v != '\0' ? static_cast<float>(std::clamp(std::atoi(v), 60, 100)) : 90.0f) / 100.0f;
	}
	SDL_GameControllerUpdate(); // (the pad was just opened: its first report)
	static const SDL_GameControllerAxis axes[4] = {SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY,
	                                               SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY};
	int rest[4] {};
	for (int i = 0; i < 4; i++) {
		rest[i]          = SDL_GameControllerGetAxis(pad, axes[i]);
		const int mag    = std::abs(rest[i]);
		if (mag > 24576) {
			dead[i] = true;
		} else if (mag > 600 && mag <= 9175) {
			center[i] = 127.5f + static_cast<float>(rest[i]) / 257.0f;
		}
	}
	std::printf("[pad] reposo de los sticks (-32768..32767): izq %d,%d der %d,%d%s%s\n", rest[0], rest[1], rest[2],
	            rest[3], (dead[0] || dead[1] || dead[2] || dead[3]) ? " | eje en un extremo: se ignora hasta que pase por el centro" : "",
	            (center[0] != 127.5f || center[1] != 127.5f || center[2] != 127.5f || center[3] != 127.5f)
	                ? " | centro recalibrado" : "");
	std::fflush(stdout);
}

void GameController::Connect(int id) {
	PadInfo info;
	info.id = id;
	PadDeadZones(id, info.dz, info.center, info.dead, &info.outer); // (SDL lookups before the pad mutex)
	if (id != HOST_INPUT_CONTROLLER_ID) {
		std::printf("[pad] zona muerta del mando %d: izq %.0f%%, der %.0f%%\n", id, info.dz[0] * 100.0f,
		            info.dz[1] * 100.0f);
		std::fflush(stdout);
	}

	Common::LockGuard lock(m_mutex);

	m_pads.erase(std::remove_if(m_pads.begin(), m_pads.end(), [id](const PadInfo& p) { return p.id == id; }),
	             m_pads.end());
	m_pads.push_back(info);

	if (std::find(m_connected_ids.begin(), m_connected_ids.end(), id) != m_connected_ids.end()) {
		return;
	}

	m_connected_ids.push_back(id);

	CheckActive();
}

void GameController::Disconnect(int id) {
	Common::LockGuard lock(m_mutex);

	// SDL2 reports every removed joystick as a removed controller, also one that never was one (a wheel, a virtual or
	// unmapped device: "we don't know if this was a game controller"), and a controller that could not be opened was
	// never connected here (issue #49: the game ended when such a device went away).
	const auto it = std::find(m_connected_ids.begin(), m_connected_ids.end(), id);
	// A disconnect for a pad never seen connected (a host pad that dropped while it was being opened)
	// closed the game: it changes nothing here.
	if (it == m_connected_ids.end()) {
		return;
	}

	m_connected_ids.erase(it);
	m_pads.erase(std::remove_if(m_pads.begin(), m_pads.end(), [id](const PadInfo& p) { return p.id == id; }),
	             m_pads.end());

	// The player-1 pad gone (a wireless pad drops for a moment): nothing it held stays held. CheckActive resets the
	// state when another pad takes over; when it was the only pad, release here too.
	if (id == m_active_id) {
		m_state         = {};
		m_states_num    = 0;
		m_first_state   = 0;
		m_next_touch_id = 1;
	}

	CheckActive();
}

void GameController::CheckActive() {
	int  new_active_id = -1;
	bool new_connected = false;

	if (!m_connected_ids.empty()) {
		new_active_id = m_connected_ids[0];
		for (const auto id: m_connected_ids) {
			if (id != HOST_INPUT_CONTROLLER_ID) {
				new_active_id = id;
				break;
			}
		}
		new_connected = true;
	}

	if (m_connected == new_connected && m_active_id == new_active_id) {
		return;
	}
	if (!m_connected && new_connected) {
		m_connected_count++;
	}
	m_active_id     = new_active_id;
	m_connected     = new_connected;
	m_state         = {};
	m_states_num    = 0;
	m_first_state   = 0;
	m_next_touch_id = 1;
	LogActive("connected pads changed");
}

// pad-1024: the player-1 pad, its name and its XInput slot (SDL player index: 0-3 for an XInput pad, whatever slot
// Windows gave it; -1 for a HIDAPI pad such as a DualSense).
void GameController::LogActive(const char* why) {
	Rumble::SetPad(m_active_id == HOST_INPUT_CONTROLLER_ID ? -1 : m_active_id);
	if (m_active_id < 0 || m_active_id == HOST_INPUT_CONTROLLER_ID) {
		std::printf("Pad: player 1 = %s (%s, %d connected)\n",
		            m_active_id == HOST_INPUT_CONTROLLER_ID ? "keyboard" : "none", why,
		            static_cast<int>(m_connected_ids.size()));
	} else {
		auto*       pad   = SDL_GameControllerFromInstanceID(static_cast<SDL_JoystickID>(m_active_id));
		const char* name  = pad != nullptr ? SDL_GameControllerName(pad) : nullptr;
		const int   slot  = pad != nullptr ? SDL_GameControllerGetPlayerIndex(pad) : -1;
		const auto  type  = pad != nullptr ? SDL_GameControllerGetType(pad) : SDL_CONTROLLER_TYPE_UNKNOWN;
		const bool  ps5   = type == SDL_CONTROLLER_TYPE_PS5;
		const char* kind  = type == SDL_CONTROLLER_TYPE_XBOX360   ? "Xbox 360"
		                    : type == SDL_CONTROLLER_TYPE_XBOXONE ? "Xbox One/Series"
		                    : type == SDL_CONTROLLER_TYPE_PS5     ? "DualSense"
		                    : type == SDL_CONTROLLER_TYPE_PS4     ? "DualShock 4"
		                                                          : (name ? name : "desconocido");
		if (slot >= 0 && !ps5) {
			std::printf("[pad] mando: %s (XInput ranura %d)\n", kind, slot + 1);
		} else {
			std::printf("[pad] mando: %s\n", kind);
		}
		if (slot >= 0 && !ps5) {
			std::printf("Pad: player 1 = '%s' (id %d, XInput slot %d) (%s, %d connected)\n", name ? name : "?",
			            m_active_id, slot + 1, why, static_cast<int>(m_connected_ids.size()));
		} else {
			std::printf("Pad: player 1 = '%s' (id %d%s) (%s, %d connected)\n", name ? name : "?", m_active_id,
			            ps5 ? ", DualSense" : "", why, static_cast<int>(m_connected_ids.size()));
		}
	}
	std::fflush(stdout);
}

// pad-1024: last-used pad wins. Windows can put the user's pad in any XInput slot (2-4 while another device, a
// virtual or idle pad, holds slot 1), and a DualSense and an XInput pad can both be connected: the first connected one
// was player 1 for good and the other's input was dropped. Now a press (or a stick/trigger past half) on another
// connected pad makes it player 1; input from the others is ignored, so two pads never mix in one state.
bool GameController::Claim(int id, bool significant, bool press) {
	if (m_active_id == id || id == HOST_INPUT_CONTROLLER_ID) {
		if (significant && id == m_active_id) {
			m_active_input_ms = SDL_GetTicks64();
		}
		return true;
	}
	if (!significant || std::find(m_connected_ids.begin(), m_connected_ids.end(), id) == m_connected_ids.end()) {
		return false;
	}
	// pad-claim (23-11, regression of 11-13's pad-1024): only a button press makes another pad player 1, as before
	// 11-13 for sticks and triggers. Since pad-1024 a stick or trigger past half on any other connected device took
	// player 1 and cleared the state: a second device of the same pad (a DirectInput pad also seen as a virtual XInput
	// one: Steam Input, x360ce, DS4Windows) or one with an axis resting at an end (a combined trigger axis, a bad mapping)
	// took it on every event of that axis: the stick went to one side and the real pad's input was dropped.
	// KYTY_PAD_AXIS_CLAIM=1: sticks and triggers switch the pad again (pad-1024).
	static const bool axis_claim = [] {
		const char* v = std::getenv("KYTY_PAD_AXIS_CLAIM");
		return v != nullptr && *v == '1';
	}();
	if (!press && !axis_claim && m_active_id >= 0 && m_active_id != HOST_INPUT_CONTROLLER_ID) {
		return false;
	}
	m_active_input_ms = SDL_GetTicks64();
	m_active_id     = id;
	m_state         = {};
	m_next_touch_id = 1;
	LogActive("input on it");
	return true;
}

// The history scePadRead returns, oldest unread first: a state per input event. Demon's Souls reads 64 each tick and
// takes the presses and releases of every one, the last as the pad's state (its pad update, eboot 0xb933a0), so a press
// is lost only when it leaves the STATES_MAX states unread. An event that changes no button and no touch (a stick or
// trigger step, a finger moving) updates the newest state instead while no read has taken it (StateCoalescing): every
// press and release keeps a state of its own, and a burst of axis events between two reads (a frame hitch: 5-43 of
// 100 ms or more a session in the logs, one of 18.5 s) no longer pushes an unread press out.
void GameController::AddState() {
	if (m_states_num != 0 && StateCoalescing()) {
		const auto  newest = (m_first_state + m_states_num - 1) % STATES_MAX;
		const auto& last   = m_states[newest];
		if (!m_obtained[newest] && last.buttons == m_state.buttons &&
		    std::equal(std::begin(last.touch), std::end(last.touch), std::begin(m_state.touch),
		               [](const ControllerState::Touch& a, const ControllerState::Touch& b) {
			               return a.down == b.down && a.id == b.id;
		               })) {
			m_states[newest] = m_state;
			return;
		}
	}

	if (m_states_num >= STATES_MAX) {
		if (!m_obtained[m_first_state]) {
			CountDroppedState();
		}
		m_states_num  = STATES_MAX - 1;
		m_first_state = (m_first_state + 1) % STATES_MAX;
	}

	const auto index  = (m_first_state + m_states_num) % STATES_MAX;
	m_states[index]   = m_state;
	m_obtained[index] = false;
	m_states_num++;
}

// A state dropped before a read took it: in the log (stdout) at most every DROP_REPORT_MS, the count since the last line.
void GameController::CountDroppedState() {
	m_dropped_states++;
	m_dropped_unreported++;
	if (const auto now = SDL_GetTicks64(); !m_dropped_reported || now - m_dropped_report_ms >= DROP_REPORT_MS) {
		m_dropped_reported  = true;
		m_dropped_report_ms = now;
		ReportDroppedStates();
	}
}

void GameController::ReportDroppedStates() {
	if (m_dropped_unreported == 0) {
		return;
	}
	std::printf("Pad: %llu input states dropped unread (the %u-state history was full; %llu in all)\n",
	            static_cast<unsigned long long>(m_dropped_unreported), STATES_MAX,
	            static_cast<unsigned long long>(m_dropped_states));
	std::fflush(stdout);
	m_dropped_unreported = 0;
}

void GameController::Button(int id, uint32_t button, bool down) {
	Common::LockGuard lock(m_mutex);

	// The keyboard shares the player-1 pad with the active gamepad.
	if (Claim(id, down, down)) {
		m_state.time = LibKernel::KernelGetProcessTime();

		m_state.buttons = down ? m_state.buttons | button : m_state.buttons & ~button;

		AddState();
	}
}

void GameController::Axis(int id, Controller::Axis axis, int value) {
	Common::LockGuard lock(m_mutex);

	const bool trigger_axis = axis == Controller::Axis::TriggerLeft || axis == Controller::Axis::TriggerRight;
	int        other        = -1; // the stick's other axis, filtered with this one
	if (!trigger_axis && id != HOST_INPUT_CONTROLLER_ID) {
		value = StickDeadZone(id, axis, value);
		other = StickDeadZone(id, static_cast<Controller::Axis>(static_cast<int>(axis) ^ 1), -1);
	}
	if (Claim(id, trigger_axis ? value > 128 : (value < 64 || value > 192))) {
		if (other >= 0) {
			m_state.axes[static_cast<int>(axis) ^ 1] = other;
		}
		m_state.time = LibKernel::KernelGetProcessTime();

		int axis_id = static_cast<int>(axis);

		EXIT_IF(axis_id < 0 || axis_id >= static_cast<int>(Controller::Axis::AxisMax));

		m_state.axes[axis_id] = value;

		uint32_t trigger = 0;
		if (axis == Controller::Axis::TriggerLeft) {
			trigger = PAD_BUTTON_L2;
		} else if (axis == Controller::Axis::TriggerRight) {
			trigger = PAD_BUTTON_R2;
		}
		if (trigger != 0) {
			m_state.buttons = value > 0 ? m_state.buttons | trigger : m_state.buttons & ~trigger;
		}

		AddState();
	}
}

// A host pad's stick axis (0..255 as SDL gave it, center 127.5) through the stick's radial dead zone: inside it, 128
// (centered); outside, the rest of the travel rescaled to the full range, the direction kept. value -1: the axis's
// last raw value (the other axis of a stick whose one axis moved). Pads without a dead zone pass through unchanged.
int GameController::StickDeadZone(int id, Controller::Axis axis, int value) {
	const int a = static_cast<int>(axis);
	if (a < 0 || a > 3) return value;
	PadInfo* info = nullptr;
	for (auto& p: m_pads) {
		if (p.id == id) {
			info = &p;
			break;
		}
	}
	if (info == nullptr) return value;
	if (value >= 0) {
		info->raw[a] = value;
		if (info->dead[a] && value > 96 && value < 160) info->dead[a] = false; // through the middle: a real stick
	}
	const int   stick = a / 2; // LeftX/LeftY = 0/1, RightX/RightY = 2/3
	const float dz    = info->dz[stick];
	const bool  any_dead = info->dead[stick * 2] || info->dead[stick * 2 + 1];
	if (dz <= 0.0f && !any_dead) return value >= 0 ? value : -1;
	const auto axis_of = [info](int i) {
		if (info->dead[i]) return 0.0f;
		const float c = info->center[i];
		const float d = static_cast<float>(info->raw[i]) - c;
		return std::clamp(d / (d < 0.0f ? c : 255.0f - c), -1.0f, 1.0f);
	};
	const float x   = axis_of(stick * 2);
	const float y   = axis_of(stick * 2 + 1);
	const float mag = std::sqrt(x * x + y * y);
	float       out = 0.0f;
	if (mag > dz && mag > 0.0f) {
		const float outer  = std::max(dz + 0.05f, info->outer);
		const float scaled = std::min((mag - dz) / (outer - dz), 1.0f);
		// (pad-snap) An Xbox 360 stick pushed straight forward reads 10-20% sideways (its round gate, a worn stick): the
		// radial dead zone kept that sideways part and the character went forward and to one side. Non-PlayStation
		// pads: within KYTY_PAD_SNAP degrees (default 12, 0 off) of up/down/left/right the small axis is zeroed.
		float nx = x, ny = y;
		if (info->outer < 1.0f) {
			static const float snap = [] {
				const char* v = std::getenv("KYTY_PAD_SNAP");
				const float d = v != nullptr && *v != '\0' ? std::clamp(static_cast<float>(std::atof(v)), 0.0f, 30.0f) : 12.0f;
				return std::tan(d * 3.14159265f / 180.0f);
			}();
			if (std::abs(nx) <= std::abs(ny) * snap) nx = 0.0f;
			else if (std::abs(ny) <= std::abs(nx) * snap) ny = 0.0f;
		}
		const float nmag = std::sqrt(nx * nx + ny * ny);
		out              = nmag > 0.0f ? ((a & 1) == 0 ? nx : ny) / nmag * scaled : 0.0f;
	}
	// KYTY_PAD_LOG=1: each stick event, raw (0-255) and what the game gets, at most 10 lines a second.
	static const bool pad_log = [] {
		const char* v = std::getenv("KYTY_PAD_LOG");
		return v != nullptr && *v == '1';
	}();
	if (pad_log && value >= 0) {
		static uint64_t last_ms = 0;
		if (const auto now = SDL_GetTicks64(); now - last_ms >= 100) {
			last_ms = now;
			std::printf("[pad-log] mando %d stick %s: crudo x=%d y=%d centro %.1f,%.1f -> eje %d = %.3f\n", id,
			            stick == 0 ? "izq" : "der", info->raw[stick * 2], info->raw[stick * 2 + 1],
			            info->center[stick * 2], info->center[stick * 2 + 1], a, out);
			std::fflush(stdout);
		}
	}
	const int v = out < 0.0f ? 128 + static_cast<int>(std::lround(out * 128.0f))
	                         : 128 + static_cast<int>(std::lround(out * 127.0f));
	return std::clamp(v, 0, 255);
}

void GameController::RightStick(int id, int x, int y) {
	Common::LockGuard lock(m_mutex);

	if (m_active_id == id || id == HOST_INPUT_CONTROLLER_ID) {
		m_state.time                                 = LibKernel::KernelGetProcessTime();
		m_state.axes[static_cast<int>(Axis::RightX)] = x;
		m_state.axes[static_cast<int>(Axis::RightY)] = y;
		AddState();
	}
}

void GameController::TouchPad(int id, int finger, bool down, float x, float y) {
	if (finger < 0 || finger >= 2) {
		return;
	}

	Common::LockGuard lock(m_mutex);
	if (m_active_id == id || id == HOST_INPUT_CONTROLLER_ID) {
		auto& touch  = m_state.touch[finger];
		m_state.time = LibKernel::KernelGetProcessTime();
		if (down && !touch.down) {
			touch.id        = m_next_touch_id;
			m_next_touch_id = m_next_touch_id == 127 ? 1 : m_next_touch_id + 1;
		}
		touch.down = down;
		touch.x    = static_cast<uint16_t>(std::clamp(x, 0.0f, 1.0f) * 1920.0f);
		touch.y    = static_cast<uint16_t>(std::clamp(y, 0.0f, 1.0f) * 943.0f);
		if (id == HOST_INPUT_CONTROLLER_ID) {
			m_state.buttons = down ? m_state.buttons | PAD_BUTTON_TOUCH_PAD
			                       : m_state.buttons & ~PAD_BUTTON_TOUCH_PAD;
		}
		AddState();
	}
}

void GameController::ResetInputState() {
	Common::LockGuard lock(m_mutex);
	m_state         = {};
	m_state.time    = LibKernel::KernelGetProcessTime();
	m_states_num    = 0;
	m_first_state   = 0;
	m_next_touch_id = 1;
	AddState();
}

void GameController::ReleaseHostPads() {
	Rumble::Stop();
	Common::LockGuard lock(m_mutex);

	std::vector<SDL_GameController*> pads;
	for (const auto id: m_connected_ids) {
		if (id == HOST_INPUT_CONTROLLER_ID) {
			continue;
		}
		if (auto* pad = SDL_GameControllerFromInstanceID(static_cast<SDL_JoystickID>(id));
		    pad != nullptr) {
			if (SDL_GameControllerGetType(pad) == SDL_CONTROLLER_TYPE_PS5) {
				DualSenseEffects effect {};
				effect.enable_bits     = 0x0c;
				effect.right_trigger[0] = 0x05;
				effect.left_trigger[0]  = 0x05;
				(void)SDL_GameControllerSendEffect(pad, &effect, sizeof(effect));
			}
			(void)SDL_GameControllerRumble(pad, 0, 0, 0);
			(void)SDL_GameControllerSetLED(pad, 0, 0, 0);
			pads.push_back(pad);
		}
	}

	if (!pads.empty()) {
		SDL_Delay(RELEASE_FLUSH_MS);
		for (auto* pad: pads) {
			SDL_GameControllerClose(pad);
		}
	}

	m_connected_ids.clear();
	ReportDroppedStates();
}

void GameController::SetVibration(uint8_t large_motor, uint8_t small_motor) {
	Common::LockGuard lock(m_mutex);

	if (m_active_id == HOST_INPUT_CONTROLLER_ID) {
		return;
	}

	// (No SDL call under the pad mutex: the thread looks the pad up itself.)
	if (Rumble::Enabled()) {
		if (m_active_id >= 0) {
			Rumble::Set(m_active_id, large_motor, small_motor);
		}
		return;
	}

	auto* pad = SDL_GameControllerFromInstanceID(static_cast<SDL_JoystickID>(m_active_id));
	if (pad == nullptr) {
		return;
	}

	const auto large = static_cast<uint16_t>(large_motor * 0x101U);
	const auto small = static_cast<uint16_t>(small_motor * 0x101U);
	if (SDL_GameControllerRumble(pad, large, small, RUMBLE_DURATION_MS) != 0) {
		LOGF("\t rumble failed: %s\n", SDL_GetError());
	}
}

void GameController::SetLightBar(uint8_t r, uint8_t g, uint8_t b) {
	Common::LockGuard lock(m_mutex);
	if (auto* pad = SDL_GameControllerFromInstanceID(static_cast<SDL_JoystickID>(m_active_id));
	    pad != nullptr) {
		(void)SDL_GameControllerSetLED(pad, r, g, b);
	}
}

bool GameController::SetTriggerEffect(const PadTriggerEffectParam& param) {
	if ((param.trigger_mask & ~0x03u) != 0) {
		return false;
	}

	DualSenseEffects effect {};
	if ((param.trigger_mask & 0x01u) != 0) {
		effect.enable_bits |= 0x08;
		if (!trigger_effect_to_dualsense(param.command[0], effect.left_trigger)) {
			return false;
		}
	}
	if ((param.trigger_mask & 0x02u) != 0) {
		effect.enable_bits |= 0x04;
		if (!trigger_effect_to_dualsense(param.command[1], effect.right_trigger)) {
			return false;
		}
	}
	if (effect.enable_bits == 0) {
		return true;
	}

	Common::LockGuard lock(m_mutex);
	// Remember it for scePadGetTriggerEffectState even when no DualSense takes it: a game that polls
	// the state has to see the effect it asked for, not a zero.
	m_state_effect = param;
	auto* pad = SDL_GameControllerFromInstanceID(static_cast<SDL_JoystickID>(m_active_id));
	if (pad != nullptr && SDL_GameControllerGetType(pad) == SDL_CONTROLLER_TYPE_PS5) {
		(void)SDL_GameControllerSendEffect(pad, &effect, sizeof(effect));
	}
	return true;
}

// A trigger's travel, 0..255. An L2/R2 that arrives as a button only (input remapping, pads or
// tools that report the trigger digitally) counts as full travel.
static int TriggerTravel(const ControllerState& state, Axis axis) {
	const auto button = axis == Axis::TriggerLeft ? PAD_BUTTON_L2 : PAD_BUTTON_R2;
	const int  value  = state.axes[static_cast<int>(axis)];
	// An analog press also sets the button, so only a button without any travel is digital.
	return (state.buttons & button) != 0 && value == 0 ? 255 : value;
}

// A real DualSense reports which effect runs and where the trigger is against it. Without that
// report (SDL does not expose it, and other pads have no trigger motors) the state follows from the
// game's effect and the trigger's travel: 0..255 maps to the effect's ten positions 0..9. Games wait
// for the weapon or feedback state before acting on L2/R2 - the state stayed 0 before, so those
// actions only ever half happened (a bow's draw, for one).
static int32_t TriggerEffectState(const PadTriggerEffectCommand& command, int value) {
	const int  pos     = std::clamp(value, 0, 255) * 10 / 256;
	const bool pressed = value >= 8; // below this a trigger counts as released (analog rest noise)

	switch (command.mode) {
		case 1: // feedback: resistance from position data[0], strength data[1]
			return pressed && command.data[1] != 0 && pos >= command.data[0]
			           ? PAD_TRIGGER_STATE_IS_PUSHING
			           : PAD_TRIGGER_STATE_NO_FORCE;
		case 2: // weapon: resistance from data[0], released at data[1]
			if (pos >= command.data[1]) {
				return PAD_TRIGGER_STATE_WEAPON_FULLY_PRESSED;
			}
			return pos >= command.data[0] ? PAD_TRIGGER_STATE_WEAPON_ALMOST_PRESSED
			                              : PAD_TRIGGER_STATE_WEAPON_NOT_PRESSED;
		case 3: // vibration from position data[0], amplitude data[1], frequency data[2]
			return pressed && command.data[1] != 0 && command.data[2] != 0 && pos >= command.data[0]
			           ? PAD_TRIGGER_STATE_VIBRATION_IS_FIRING
			           : PAD_TRIGGER_STATE_VIBRATION_NOT_FIRING;
		case 4: // multiple-position feedback: strength per position
			return pressed && command.data[pos] != 0 ? PAD_TRIGGER_STATE_IS_PUSHING
			                                         : PAD_TRIGGER_STATE_NO_FORCE;
		case 5: // slope feedback from position data[0]
			return pressed && pos >= command.data[0] ? PAD_TRIGGER_STATE_IS_PUSHING
			                                         : PAD_TRIGGER_STATE_NO_FORCE;
		case 6: // multiple-position vibration: frequency data[0], amplitude per position
			return pressed && command.data[0] != 0 && command.data[1 + pos] != 0
			           ? PAD_TRIGGER_STATE_VIBRATION_IS_FIRING
			           : PAD_TRIGGER_STATE_VIBRATION_NOT_FIRING;
		default: return 0;
	}
}

int32_t GameController::GetTriggerEffectState(bool left) {
	Common::LockGuard lock(m_mutex);
	const auto        index = left ? 0 : 1;
	if ((m_state_effect.trigger_mask & (1u << index)) == 0) {
		return 0;
	}
	const auto axis = left ? Axis::TriggerLeft : Axis::TriggerRight;
	return TriggerEffectState(m_state_effect.command[index], TriggerTravel(m_state, axis));
}

void GameController::GetConnectionInfo(bool* flag, int* count) {
	EXIT_IF(flag == nullptr);
	EXIT_IF(count == nullptr);

	Common::LockGuard lock(m_mutex);

	*flag  = m_connected;
	*count = m_connected_count;
}

void GameController::ReadState(ControllerState* state, bool* flag, int* count) {
	EXIT_IF(flag == nullptr);
	EXIT_IF(count == nullptr);
	EXIT_IF(state == nullptr);

	Common::LockGuard lock(m_mutex);

	*flag  = m_connected;
	*count = m_connected_count;
	*state = m_state;
}

int GameController::ReadStates(ControllerState* states, int states_num, bool* flag, int* count) {
	EXIT_IF(flag == nullptr);
	EXIT_IF(count == nullptr);
	EXIT_IF(states == nullptr);
	EXIT_IF(states_num < 1 || states_num > STATES_MAX);

	Common::LockGuard lock(m_mutex);

	*flag  = m_connected;
	*count = m_connected_count;

	int ret_num = 0;

	if (m_connected) {
		if (m_states_num != 0) {
			for (uint32_t i = 0; i < m_states_num; i++) {
				if (ret_num >= states_num) {
					break;
				}
				auto index = (m_first_state + i) % STATES_MAX;
				if (!m_obtained[index]) {
					m_obtained[index] = true;

					states[ret_num++] = m_states[index];
				}
			}
		}
	}

	return ret_num;
}

void Connect(int id) {
	g_controller->Connect(id);
}

void Disconnect(int id) {
	g_controller->Disconnect(id);
}

void SetButton(int id, uint32_t button, bool down) {
	g_controller->Button(id, button, down);
}

void SetAxis(int id, Axis axis, int value) {
	g_controller->Axis(id, axis, value);
}

void SetRightStick(int id, int x, int y) {
	g_controller->RightStick(id, x, y);
}

void SetTouchPad(int id, int finger, bool down, float x, float y) {
	g_controller->TouchPad(id, finger, down, x, y);
}

void SetScriptedInput(int left_x, int left_y, int right_x, int right_y, uint32_t buttons, double seconds) {
	g_scripted.until.store(0, std::memory_order_release);
	const int values[] = {left_x, left_y, right_x, right_y};
	for (size_t i = 0; i < 4; i++) g_scripted.axes[i].store(values[i], std::memory_order_relaxed);
	g_scripted.buttons.store(buttons, std::memory_order_relaxed);
	if (seconds > 0) {
		g_scripted.until.store(SteadyNanoseconds() + static_cast<int64_t>(seconds * 1e9), std::memory_order_release);
	}
}

void SetRightStickProvider(RightStickProvider provider) {
	g_right_stick_provider.store(provider, std::memory_order_release);
}

void ResetInputState() {
	g_controller->ResetInputState();
}

int KYTY_SYSV_ABI PadInit() {
	PRINT_NAME();

	return OK;
}

static bool PadOpenArgsAreValid(int user_id, int type, int index) {
	constexpr int user_id_system     = 0xff;
	constexpr int port_type_standard = 0;
	constexpr int port_type_special  = 2;
	constexpr int port_type_remote   = 16;
	const bool    personal_port =
	    user_id == Config::GetUserId() && (type == port_type_standard || type == port_type_special);
	const bool system_remote_control = user_id == user_id_system && type == port_type_remote;
	return index == 0 && (personal_port || system_remote_control);
}

int KYTY_SYSV_ABI PadOpen(int user_id, int type, int index, const void* param) {
	PRINT_NAME();

	LOGF("\t user_id = %d\n"
	     "\t type    = %d\n"
	     "\t index   = %d\n"
	     "\t param   = 0x%016" PRIx64 "\n",
	     user_id, type, index, reinterpret_cast<uint64_t>(param));

	constexpr int pad_error_invalid_arg = -2137915391; /* 0x80920001 */

	if (!PadOpenArgsAreValid(user_id, type, index)) {
		return pad_error_invalid_arg;
	}

	int handle = 1;

	return handle;
}

int KYTY_SYSV_ABI PadGetHandle(int user_id, int type, int index) {
	PRINT_NAME();

	LOGF("\t user_id = %d\n"
	     "\t type    = %d\n"
	     "\t index   = %d\n",
	     user_id, type, index);

	constexpr int pad_error_device_no_handle = -2137915384; /* 0x80920008 */

	if (!PadOpenArgsAreValid(user_id, type, index)) {
		return pad_error_device_no_handle;
	}

	return 1;
}

int KYTY_SYSV_ABI PadSetMotionSensorState(int handle, bool enable) {
	PRINT_NAME();

	if (handle != 1) {
		return PAD_ERROR_INVALID_HANDLE;
	}

	LOGF("\t enable = %s\n", (enable ? "true" : "false"));

	return OK;
}

int KYTY_SYSV_ABI PadSetAngularVelocityDeadbandState(int handle, bool enable) {
	PRINT_NAME();

	if (handle != 1) {
		return PAD_ERROR_INVALID_HANDLE;
	}

	LOGF("\t enable = %s\n", (enable ? "true" : "false"));

	return OK;
}

int KYTY_SYSV_ABI PadResetOrientation(int handle) {
	PRINT_NAME();

	if (handle != 1) {
		return PAD_ERROR_INVALID_HANDLE;
	}

	return OK;
}

int KYTY_SYSV_ABI PadGetControllerInformation(int handle, PadControllerInformation* info) {
	PRINT_NAME();

	int  connected_count = 0;
	bool connected       = false;

	g_controller->GetConnectionInfo(&connected, &connected_count);

	if (handle != 1) {
		return PAD_ERROR_INVALID_HANDLE;
	}
	if (info == nullptr) {
		return PAD_ERROR_INVALID_ARG;
	}

	std::memset(info, 0, sizeof(*info));

	info->touch_pixel_density   = 44.86f;
	info->touch_resolution_x    = 1920;
	info->touch_resolution_y    = 943;
	info->stick_dead_zone_left  = controller_get_axis(-32768, 32767, 8000) - 128;
	info->stick_dead_zone_right = controller_get_axis(-32768, 32767, 8000) - 128;
	info->connection_type       = 0;
	info->connected_count       = static_cast<uint8_t>(std::min(connected_count, 255));
	info->connected             = connected;
	info->device_class          = 0;

	return OK;
}

int KYTY_SYSV_ABI PadReadState(int handle, PadData* data) {
	PRINT_NAME();
	RetardoAb::OnGameTick(); // (retardo-ab: KYTY_RETARDO=60, retardo en el hilo del juego)
	Loader::DemonsSoulsWarp::RunQueuedCommand(); // (live `gamecmd`: on the game's own thread)
	Libs::Graphics::AntiLag::OnInput("scePadReadState"); // KYTY_ANTILAG: the frame's INPUT mark

	if (handle != 1) {
		return PAD_ERROR_INVALID_HANDLE;
	}
	if (data == nullptr) {
		return PAD_ERROR_INVALID_ARG;
	}

	int             connected_count = 0;
	bool            connected       = false;
	ControllerState state;

	g_controller->ReadState(&state, &connected, &connected_count);
	ApplyRightStickProvider(&state, 1);

	pad_fill_data(data, state, connected, connected_count);

	return OK;
}

int KYTY_SYSV_ABI PadRead(int handle, PadData* data, int num) {
	PRINT_NAME();

	EXIT_NOT_IMPLEMENTED(num < 1 || num > 64);
	Libs::Graphics::AntiLag::OnInput("scePadRead"); // KYTY_ANTILAG: the frame's INPUT mark
	if (handle != 1) {
		return PAD_ERROR_INVALID_HANDLE;
	}
	if (data == nullptr) {
		return PAD_ERROR_INVALID_ARG;
	}

	std::memset(data, 0, sizeof(PadData) * static_cast<size_t>(num));

	int             connected_count = 0;
	bool            connected       = false;
	ControllerState states[64]      = {};

	int ret_num = g_controller->ReadStates(states, num, &connected, &connected_count);

	if (!connected || ret_num == 0) {
		if (connected) {
			g_controller->ReadState(&states[0], &connected, &connected_count);
		}
		ret_num = 1;
	}
	ApplyRightStickProvider(states, ret_num);

	for (int i = 0; i < ret_num; i++) {
		pad_fill_data(&data[i], states[i], connected, connected_count);
	}

	return ret_num;
}

// 10-21: Demon's Souls vibrates through the DualSense's haptics (an audio port), never PadSetVibration: without the
// pad's USB audio endpoint the pad stayed still. The audio's loudness drives the rumble motors instead.
// KYTY_HAPTIC_RUMBLE=0 off; KYTY_HAPTIC_RUMBLE_GAIN (default 4) scales it.
void RumbleFromHaptics(float left, float right) {
	static const float gain = [] {
		const char* v = std::getenv("KYTY_HAPTIC_RUMBLE_GAIN");
		const float g = v != nullptr ? static_cast<float>(std::atof(v)) : 4.0f;
		return g > 0.0f ? g : 4.0f;
	}();
	if (g_controller == nullptr) return;
	const float live_gain = PortLive::rumble_gain.load(std::memory_order_relaxed); // (the PC port's menu)
	const auto  to_motor  = [gain = live_gain > 0.0f ? live_gain : gain](float x) {
		x = x * gain;
		if (x < 0.02f) return 0;                      // noise floor: still
		return static_cast<int>(std::min(x, 1.0f) * 255.0f + 0.5f);
	};
	const int large = to_motor(left);
	const int small = to_motor(right);
	static int  last_large = -1, last_small = -1;
	static auto last_sent  = std::chrono::steady_clock::time_point {};
	const auto  now        = std::chrono::steady_clock::now();
	const bool  changed    = std::abs(large - last_large) > 6 || std::abs(small - last_small) > 6 ||
	                     ((large == 0) != (last_large == 0)) || ((small == 0) != (last_small == 0));
	if (!changed && now - last_sent < std::chrono::milliseconds(100)) return;
	if (!changed && large == 0 && small == 0) return;
	last_large = large;
	last_small = small;
	last_sent  = now;
	static bool logged = false;
	if (!logged && (large != 0 || small != 0)) {
		logged = true;
		std::printf("Pad: haptics played as rumble (no DualSense USB audio endpoint), first levels %d/%d\n", large, small);
		std::fflush(stdout);
	}
	g_controller->SetVibration(static_cast<uint8_t>(large), static_cast<uint8_t>(small));
}

int KYTY_SYSV_ABI PadSetVibration(int handle, const PadVibrationParam* param) {
	PRINT_NAME();

	if (handle != 1) {
		return PAD_ERROR_INVALID_HANDLE;
	}
	if (param == nullptr) {
		return PAD_ERROR_INVALID_ARG;
	}

	LOGF("\t large_motor = %d\n"
	     "\t small_motor = %d\n",
	     static_cast<int>(param->large_motor), static_cast<int>(param->small_motor));

	g_controller->SetVibration(param->large_motor, param->small_motor);

	return OK;
}

int KYTY_SYSV_ABI PadResetLightBar(int handle) {
	PRINT_NAME();

	if (handle != 1) {
		return PAD_ERROR_INVALID_HANDLE;
	}

	return OK;
}

int KYTY_SYSV_ABI PadSetLightBar(int handle, const PadLightBarParam* param) {
	PRINT_NAME();

	if (handle != 1) {
		return PAD_ERROR_INVALID_HANDLE;
	}
	if (param == nullptr) {
		return PAD_ERROR_INVALID_ARG;
	}

	g_controller->SetLightBar(param->r, param->g, param->b);

	return OK;
}

int KYTY_SYSV_ABI PadSetTriggerEffect(int handle, const PadTriggerEffectParam* param) {
	PRINT_NAME();

	if (handle != 1) {
		return PAD_ERROR_INVALID_HANDLE;
	}
	if (param == nullptr) {
		return PAD_ERROR_INVALID_ARG;
	}

	return g_controller->SetTriggerEffect(*param) ? OK : PAD_ERROR_INVALID_ARG;
}

int KYTY_SYSV_ABI PadGetTriggerEffectState(int handle, PadTriggerEffectStateInformation* info) {
	PRINT_NAME();

	if (handle != 1) {
		return PAD_ERROR_INVALID_HANDLE;
	}
	if (info == nullptr) {
		return PAD_ERROR_INVALID_ARG;
	}

	info->state[0] = g_controller->GetTriggerEffectState(true);
	info->state[1] = g_controller->GetTriggerEffectState(false);

	// The first changes, so a log shows whether the game polls this and what it sees (printf: the
	// console's LOGF is silent in the release configuration).
	static int                    reports = 0;
	static std::array<int32_t, 2> last {-1, -1};
	if (reports < 32 && (info->state[0] != last[0] || info->state[1] != last[1])) {
		std::printf("Pad: trigger state %d,%d\n", info->state[0], info->state[1]);
		last[0] = info->state[0];
		last[1] = info->state[1];
		reports++;
	}
	return OK;
}

} // namespace Libs::Controller
