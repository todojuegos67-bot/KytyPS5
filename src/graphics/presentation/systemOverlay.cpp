#include "graphics/presentation/systemOverlay.h"

#include "common/gameStarted.h"
#include "common/portHooks.h"
#include "graphics/host_gpu/renderer/fsr3FrameGen.h"

#include <SDL3/SDL.h>

#include "common/assert.h"
#include "common/logging/log.h"
#include "common/stringUtils.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/pipeline/shaderPrecompileProgress.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_vulkan.h"
#include "libs/controller.h"
#include "libs/dialog.h"
#include "libs/ime.h"
#include "libs/imeDialog.h"
#include "stb_image.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Libs::Graphics {

namespace {

namespace CoreIme      = Libs::Ime;
namespace DialogIme    = Libs::Dialog::ImeDialog;
namespace SystemDialog = Libs::Dialog::SystemDialog;

namespace Ime {

using Type           = ImeCommon::Type;
using EnterLabel     = ImeCommon::EnterLabel;
using Alignment      = ImeCommon::Alignment;
using ExternalAction = ImeCommon::ExternalAction;
using ExternalInput  = ImeCommon::ExternalInput;
using HostSnapshot   = ImeCommon::HostSnapshot;

constexpr uint32_t OPTION_MULTILINE            = ImeCommon::OPTION_MULTILINE;
constexpr uint32_t OPTION_NO_AUTO_CAPITALIZE   = ImeCommon::OPTION_NO_AUTO_CAPITALIZE;
constexpr uint32_t OPTION_PASSWORD             = ImeCommon::OPTION_PASSWORD;
constexpr uint32_t OPTION_FIXED_POSITION       = ImeCommon::OPTION_FIXED_POSITION;
constexpr uint32_t OPTION_DISABLE_POSITION_ADJ = ImeCommon::OPTION_DISABLE_POSITION_ADJUST;
constexpr uint32_t OPTION_USE_OVER_2K          = ImeCommon::OPTION_USE_OVER_2K;
constexpr uint32_t DISABLE_DEVICE_CONTROLLER   = ImeCommon::DISABLE_DEVICE_CONTROLLER;
constexpr uint32_t DISABLE_DEVICE_EXT_KEYBOARD = ImeCommon::DISABLE_DEVICE_EXT_KEYBOARD;
constexpr uint64_t CORE_GENERATION_BIT         = uint64_t {1} << 63;

uint64_t PackCoreGeneration(uint64_t generation) {
	return generation | CORE_GENERATION_BIT;
}

bool IsCoreGeneration(uint64_t generation) {
	return (generation & CORE_GENERATION_BIT) != 0;
}

uint64_t UnpackGeneration(uint64_t generation) {
	return generation & ~CORE_GENERATION_BIT;
}

bool GetHostSnapshot(HostSnapshot* snapshot) {
	if (snapshot == nullptr) {
		return false;
	}
	if (CoreIme::GetHostSnapshot(snapshot)) {
		snapshot->generation = PackCoreGeneration(snapshot->generation);
		return true;
	}
	return DialogIme::GetHostSnapshot(snapshot);
}

bool HostInsertText(uint64_t generation, std::u16string_view text) {
	return IsCoreGeneration(generation)
	           ? CoreIme::HostInsertText(UnpackGeneration(generation), text)
	           : DialogIme::HostInsertText(generation, text);
}

bool HostBackspace(uint64_t generation) {
	return IsCoreGeneration(generation) ? CoreIme::HostBackspace(UnpackGeneration(generation))
	                                    : DialogIme::HostBackspace(generation);
}

bool HostAccept(uint64_t generation) {
	return IsCoreGeneration(generation) ? CoreIme::HostAccept(UnpackGeneration(generation))
	                                    : DialogIme::HostAccept(generation);
}

bool HostCancel(uint64_t generation) {
	return IsCoreGeneration(generation) ? CoreIme::HostCancel(UnpackGeneration(generation))
	                                    : DialogIme::HostCancel(generation);
}

bool HostQueueExternalInput(uint64_t generation, ExternalInput input) {
	return IsCoreGeneration(generation)
	           ? CoreIme::HostQueueExternalInput(UnpackGeneration(generation), std::move(input))
	           : DialogIme::HostQueueExternalInput(generation, std::move(input));
}

} // namespace Ime

enum class OverlayKind : uint8_t { None, Ime, Dialog };

struct OverlaySession {
	OverlayKind kind       = OverlayKind::None;
	uint64_t    generation = 0;

	bool operator==(const OverlaySession&) const = default;
};

struct OverlaySnapshot {
	OverlaySession             session;
	Ime::HostSnapshot          ime;
	SystemDialog::HostSnapshot dialog;
};

bool GetOverlaySnapshot(OverlaySnapshot* snapshot) {
	if (SystemDialog::GetHostSnapshot(&snapshot->dialog)) {
		snapshot->session = {OverlayKind::Dialog, snapshot->dialog.generation};
		return true;
	}
	if (Ime::GetHostSnapshot(&snapshot->ime)) {
		snapshot->session = {OverlayKind::Ime, snapshot->ime.generation};
		return true;
	}
	snapshot->session = {};
	return false;
}

constexpr size_t INPUT_QUEUE_CAPACITY = 128;

enum class InputKind : uint8_t {
	Button,
	Axis,
	MousePosition,
	MouseButton,
	MouseWheel,
	ResetController
};

struct InputEvent {
	InputKind      kind;
	OverlaySession session;
	int            id;
	float          x;
	float          y;
};

struct VisibilityUpdate {
	OverlaySession session;
	bool           visible;
	bool           capture_controller;
	bool           capture_keyboard;
	bool           text_input;
	bool           multiline;
};

std::atomic<Uint32>          g_visibility_event {static_cast<Uint32>(-1)};
std::mutex                   g_visibility_mutex;
std::mutex                   g_input_mutex;
std::deque<InputEvent>       g_input_events;
std::deque<VisibilityUpdate> g_visibility_updates;
size_t                       g_missing_visibility_wakeups = 0;
bool                         g_input_reset_requested      = false;
uint16_t                     g_last_external_keycode      = 0;
uint32_t                     g_last_external_status       = 0;
OverlaySession               g_input_session;
bool                         g_input_active               = false;
bool                         g_input_controller           = false;
bool                         g_input_keyboard             = false;
bool                         g_input_multiline            = false;
bool                         g_input_lifecycle_active     = false;
bool                         g_controller_captured        = false;
OverlaySession               g_session;
SDL_Window*                  g_input_window               = nullptr;
struct TrophyNotification {
	std::string            name;
	int32_t                grade;
	std::vector<std::byte> icon_png;
};
std::mutex                     g_trophy_notification_mutex;
std::deque<TrophyNotification> g_trophy_notifications;
std::atomic<bool>              g_trophy_notification_active {false};
// v0.5 FG: the frame generation hint (ShowFrameGenerationHint), until this steady-clock time (ms).
std::atomic<int64_t>           g_fg_hint_until_ms {0};
std::atomic<bool>              g_fg_hint_on {false};

void ClearInputEvents() {
	std::scoped_lock lock(g_input_mutex);
	g_input_events.clear();
	g_input_reset_requested = false;
}

void QueueInput(InputEvent event) {
	std::scoped_lock lock(g_input_mutex);
	const bool       replaceable =
	    event.kind == InputKind::Axis || event.kind == InputKind::MousePosition;
	if (replaceable && !g_input_events.empty()) {
		auto& last = g_input_events.back();
		if (last.session == event.session && last.kind == event.kind && last.id == event.id) {
			last = event;
			return;
		}
	}
	if (g_input_events.size() == INPUT_QUEUE_CAPACITY) {
		g_input_events.clear();
		g_input_reset_requested = true;
	}
	g_input_events.push_back(event);
}

void RetryVisibilityWakeup() {
	const Uint32 type = g_visibility_event.load(std::memory_order_acquire);
	if (type == static_cast<Uint32>(-1)) {
		return;
	}
	std::scoped_lock lock(g_input_mutex);
	if (g_missing_visibility_wakeups == 0) {
		return;
	}
	SDL_Event event {};
	event.type = type;
	if (SDL_PushEvent(&event)) {
		g_missing_visibility_wakeups--;
	}
}

void RefreshVisibility() {
	std::scoped_lock visibility_lock(g_visibility_mutex);
	if (!g_input_lifecycle_active) {
		return;
	}
	OverlaySnapshot snapshot;
	const bool      visible = GetOverlaySnapshot(&snapshot);
	if (snapshot.session == g_session) {
		return;
	}
	g_session               = snapshot.session;
	bool capture_controller = false;
	bool capture_keyboard   = false;
	bool text_input         = false;
	bool multiline          = false;
	if (snapshot.session.kind == OverlayKind::Dialog) {
		capture_controller = true;
		capture_keyboard   = true;
	} else if (snapshot.session.kind == OverlayKind::Ime) {
		capture_controller = (snapshot.ime.disable_device & Ime::DISABLE_DEVICE_CONTROLLER) == 0;
		capture_keyboard   = (snapshot.ime.disable_device & Ime::DISABLE_DEVICE_EXT_KEYBOARD) == 0;
		text_input         = capture_keyboard;
		multiline          = (snapshot.ime.option & Ime::OPTION_MULTILINE) != 0;
	}
	const bool was_controller = std::exchange(g_controller_captured, capture_controller);
	if (capture_controller || was_controller) {
		Controller::ResetInputState();
	}
	const Uint32 type = g_visibility_event.load(std::memory_order_acquire);
	if (type != static_cast<Uint32>(-1)) {
		SDL_Event event {};
		event.type = type;
		std::scoped_lock input_lock(g_input_mutex);
		g_visibility_updates.push_back({snapshot.session, visible, capture_controller,
		                                capture_keyboard, text_input, multiline});
		if (g_missing_visibility_wakeups != 0 || !SDL_PushEvent(&event)) {
			g_missing_visibility_wakeups++;
		}
	}
}

void OnCoreVisibilityChanged(bool, uint64_t) {
	RefreshVisibility();
}

void OnDialogVisibilityChanged(bool, uint64_t) {
	RefreshVisibility();
}

uint32_t ExternalKeyStatus(SDL_Keymod modifiers, bool character_valid) {
	uint32_t status = 0x00000001 | (character_valid ? 0x00000002 : 0);
	if ((modifiers & SDL_KMOD_LCTRL) != 0) status |= 0x00000100;
	if ((modifiers & SDL_KMOD_LSHIFT) != 0) status |= 0x00000200;
	if ((modifiers & SDL_KMOD_LALT) != 0) status |= 0x00000400;
	if ((modifiers & SDL_KMOD_LGUI) != 0) status |= 0x00000800;
	if ((modifiers & SDL_KMOD_RCTRL) != 0) status |= 0x00001000;
	if ((modifiers & SDL_KMOD_RSHIFT) != 0) status |= 0x00002000;
	if ((modifiers & SDL_KMOD_RALT) != 0) status |= 0x00004000;
	if ((modifiers & SDL_KMOD_RGUI) != 0) status |= 0x00008000;
	if ((modifiers & SDL_KMOD_NUM) != 0) status |= 0x00010000;
	if ((modifiers & SDL_KMOD_CAPS) != 0) status |= 0x00020000;
	return status;
}

Ime::ExternalInput MakeExternalInput(Ime::ExternalAction action, uint16_t keycode,
                                     uint32_t status) {
	Ime::ExternalInput input {};
	input.key.keycode = keycode;
	input.key.status  = status;
	input.key.type    = 4;
	input.action      = action;
	return input;
}

std::u16string Utf8ToUtf16(std::string_view text) {
	std::u16string result;
	result.reserve(text.size());
	for (size_t i = 0; i < text.size();) {
		const auto first     = static_cast<uint8_t>(text[i++]);
		uint32_t   codepoint = 0;
		uint32_t   remaining = 0;
		if (first < 0x80) {
			codepoint = first;
		} else if ((first & 0xe0) == 0xc0) {
			codepoint = first & 0x1f;
			remaining = 1;
		} else if ((first & 0xf0) == 0xe0) {
			codepoint = first & 0x0f;
			remaining = 2;
		} else if ((first & 0xf8) == 0xf0) {
			codepoint = first & 0x07;
			remaining = 3;
		} else {
			continue;
		}
		if (i + remaining > text.size()) {
			break;
		}
		bool valid = true;
		for (uint32_t j = 0; j < remaining; j++) {
			const auto next = static_cast<uint8_t>(text[i++]);
			if ((next & 0xc0) != 0x80) {
				valid = false;
				break;
			}
			codepoint = (codepoint << 6) | (next & 0x3f);
		}
		if (!valid || codepoint > 0x10ffff || (codepoint >= 0xd800 && codepoint <= 0xdfff)) {
			continue;
		}
		if (codepoint <= 0xffff) {
			result.push_back(static_cast<char16_t>(codepoint));
		} else {
			codepoint -= 0x10000;
			result.push_back(static_cast<char16_t>(0xd800 + (codepoint >> 10)));
			result.push_back(static_cast<char16_t>(0xdc00 + (codepoint & 0x3ff)));
		}
	}
	return result;
}

std::string VisibleText(const Ime::HostSnapshot& snapshot, size_t max_units) {
	const size_t cursor        = std::min<size_t>(snapshot.cursor, snapshot.text.size());
	const size_t payload_units = max_units > 4 ? max_units - 4 : 1;
	size_t       begin         = cursor > payload_units / 2 ? cursor - payload_units / 2 : 0;
	size_t       end           = std::min(snapshot.text.size(), begin + payload_units);
	if (end == snapshot.text.size() && end - begin < payload_units) {
		begin = end > payload_units ? end - payload_units : 0;
	}
	if (begin > 0 && snapshot.text[begin] >= 0xdc00 && snapshot.text[begin] <= 0xdfff) {
		begin--;
	}
	if (end < snapshot.text.size() && end > begin && snapshot.text[end - 1] >= 0xd800 &&
	    snapshot.text[end - 1] <= 0xdbff) {
		end--;
	}

	std::u16string visible;
	if (begin != 0) {
		visible.push_back(u'\u2026');
	}
	const size_t caret = visible.size() + cursor - begin;
	if ((snapshot.option & Ime::OPTION_PASSWORD) != 0) {
		visible.append(end - begin, u'*');
	} else {
		visible.append(snapshot.text, begin, end - begin);
		std::replace(visible.begin(), visible.end(), u'\n', u'\u21b5');
		std::replace(visible.begin(), visible.end(), u'\r', u'\u21b5');
	}
	visible.insert(std::min(caret, visible.size()), 1, u'|');
	if (end != snapshot.text.size()) {
		visible.push_back(u'\u2026');
	}
	return Common::Utf16ToUtf8(visible.c_str());
}

const char* EnterLabel(Ime::EnterLabel label) {
	switch (label) {
		case Ime::EnterLabel::Send: return "Send";
		case Ime::EnterLabel::Search: return "Search";
		case Ime::EnterLabel::Go: return "Go";
		default: return "Done";
	}
}

float AlignmentPivot(Ime::Alignment alignment) {
	switch (alignment) {
		case Ime::Alignment::Start: return 0.0f;
		case Ime::Alignment::End: return 1.0f;
		default: return 0.5f;
	}
}

ImGuiKey ControllerButtonToKey(int button) {
	switch (button) {
		case SDL_GAMEPAD_BUTTON_SOUTH: return ImGuiKey_GamepadFaceDown;
		case SDL_GAMEPAD_BUTTON_EAST: return ImGuiKey_GamepadFaceRight;
		case SDL_GAMEPAD_BUTTON_WEST: return ImGuiKey_GamepadFaceLeft;
		case SDL_GAMEPAD_BUTTON_NORTH: return ImGuiKey_GamepadFaceUp;
		case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return ImGuiKey_GamepadDpadLeft;
		case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return ImGuiKey_GamepadDpadRight;
		case SDL_GAMEPAD_BUTTON_DPAD_UP: return ImGuiKey_GamepadDpadUp;
		case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return ImGuiKey_GamepadDpadDown;
		default: return ImGuiKey_None;
	}
}

PFN_vkVoidFunction LoadVulkanFunction(const char* name, void* user_data) {
	auto& graphics = *static_cast<GraphicContext*>(user_data);
	return graphics.instance.getProcAddr(name);
}

void CheckVulkanResult(VkResult result) {
	EXIT_IF(result != VK_SUCCESS);
}

} // namespace

void InitializeSystemOverlayInput(SDL_Window* window) {
	EXIT_IF(window == nullptr);
	const Uint32 type = SDL_RegisterEvents(1);
	EXIT_IF(type == static_cast<Uint32>(-1));
	g_input_window = window;
	{
		std::scoped_lock lock(g_visibility_mutex);
		g_input_lifecycle_active = true;
		g_visibility_event.store(type, std::memory_order_release);
	}
	CoreIme::SetVisibilityCallback(OnCoreVisibilityChanged);
	DialogIme::SetVisibilityCallback(OnDialogVisibilityChanged);
	SystemDialog::SetVisibilityCallback(RefreshVisibility);
	RefreshVisibility();
}

void ShutdownSystemOverlayInput() {
	CoreIme::SetVisibilityCallback(nullptr);
	DialogIme::SetVisibilityCallback(nullptr);
	SystemDialog::SetVisibilityCallback(nullptr);
	{
		std::scoped_lock lock(g_visibility_mutex);
		g_input_lifecycle_active = false;
		g_session                = {};
		if (std::exchange(g_controller_captured, false)) {
			Controller::ResetInputState();
		}
		g_visibility_event.store(static_cast<Uint32>(-1), std::memory_order_release);
	}
	ClearInputEvents();
	{
		std::scoped_lock lock(g_input_mutex);
		g_visibility_updates.clear();
		g_missing_visibility_wakeups = 0;
	}
	g_input_active     = false;
	g_input_session    = {};
	g_input_controller = false;
	g_input_keyboard   = false;
	g_input_multiline  = false;
	if (g_input_window != nullptr && SDL_TextInputActive(g_input_window)) {
		SDL_StopTextInput(g_input_window);
	}
	g_input_window = nullptr;
}

// The startup shader precompile panel (plan 4.12): shown while it runs, then with the count.

// After the replay it stays for the whole session with the ledger's count (Mac, 10-25 14:07).
static int ReadyPanelSeconds() {
	static const int limit = [] {
		const char* value = std::getenv("KYTY_READY_PANEL_SECONDS");
		return value != nullptr ? std::atoi(value) : 30;
	}();
	return limit;
}

// Whether `since` (set on the first call) is less than the panel limit ago.
[[maybe_unused]] static bool WithinPanelLimit(std::atomic<int64_t>& since_ms) {
	const int limit = ReadyPanelSeconds();
	if (limit < 0) {
		return true;
	}
	const int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(
	                        std::chrono::steady_clock::now().time_since_epoch())
	                        .count();
	int64_t since = since_ms.load(std::memory_order_relaxed);
	if (since == 0) {
		since_ms.compare_exchange_strong(since, now);
		since = since_ms.load(std::memory_order_relaxed);
	}
	return now - since < static_cast<int64_t>(limit) * 1000;
}

static int64_t SteadyNowMs() {
	return std::chrono::duration_cast<std::chrono::milliseconds>(
	           std::chrono::steady_clock::now().time_since_epoch())
	    .count();
}

void ShowFrameGenerationHint(bool on, int seconds) {
	g_fg_hint_on.store(on, std::memory_order_relaxed);
	g_fg_hint_until_ms.store(SteadyNowMs() + static_cast<int64_t>(seconds) * 1000, std::memory_order_release);
}

// The frame generation hint is up: after a press of F8, or for 10 s once the startup preparation is
// done (the title screen), when frame generation can run.
static bool FrameGenHintVisible() {
	if (PortHooks::g_hooks != nullptr && PortHooks::g_hooks->replaces_frame_gen_hint) {
		return false; // the port's F1 menu switches it (its F8 is the metrics panel)
	}
	if (!Fsr3::FrameGen::Active()) {
		return false;
	}
	// On the title screen (the startup preparation done, no save loaded or new game started yet) it
	// stays; after that only for a few seconds after each F8.
	if (GetShaderPrecompileProgress().startup_wait_done.load(std::memory_order_acquire) &&
	    !Common::GameStarted::Started()) {
		g_fg_hint_on.store(Fsr3::FrameGen::Enabled(), std::memory_order_relaxed);
		return true;
	}
	return SteadyNowMs() < g_fg_hint_until_ms.load(std::memory_order_acquire);
}

static bool PrecompilePanelVisible() {
	const auto& progress = GetShaderPrecompileProgress();
	// v438q (Mac 11-16: the box stayed in gameplay after a skip): after a skip the background
	// progress shows for KYTY_READY_PANEL_SECONDS too, then hides for the session.
	if (progress.skipped.load(std::memory_order_acquire)) {
		// v0.5 FG (Mac 11-24): until the player loads a save or starts a new game.
		return !Common::GameStarted::Started();
	}
	if (progress.active.load(std::memory_order_acquire)) {
		return true;
	}
	if (!(progress.ledger_known.load(std::memory_order_acquire) && progress.SecondsSinceFinish() >= 0.0 &&
	      progress.ledger_total.load(std::memory_order_relaxed) != 0u)) {
		return false;
	}
	if (progress.gpl_warm_active.load(std::memory_order_acquire) ||
	    progress.pipelines_active.load(std::memory_order_acquire) ||
	    !progress.startup_wait_done.load(std::memory_order_acquire)) {
		return true;
	}
	// v438g (Mac 11-15: "only in the title, not the gameplay"): the "Shaders ready" summary stays
	// for KYTY_READY_PANEL_SECONDS (default 30) after the startup wait, then hides for the session
	// (-1: always shown, 0: never).
	// v0.5 FG (Mac 11-24: "stay all the way until the player loads a save or starts a new game"):
	// the summary stays on the title screen until then (Common::GameStarted).
	// Wolverine port: KYTY_READY_PANEL_SECONDS=n hides "Shaders ready" n seconds after it finished (the game's
	// "started" signal never comes in Wolverine, so the box stayed for the whole session).
	static const double ready_seconds = [] {
		const char* v = std::getenv("KYTY_READY_PANEL_SECONDS");
		return (v != nullptr && v[0] != '\0') ? std::atof(v) : -1.0;
	}();
	if (ready_seconds >= 0.0 && progress.SecondsSinceFinish() >= ready_seconds) {
		return false;
	}
	return !Common::GameStarted::Started();
}

SystemOverlayVisualState GetSystemOverlayVisualState() noexcept {
	const auto core   = CoreIme::GetVisualState();
	const auto dialog = DialogIme::GetVisualState();
	const auto system = SystemDialog::GetVisualState();
	const bool trophy_active = g_trophy_notification_active.load(std::memory_order_acquire);
	const bool precompile    = PrecompilePanelVisible();
	const bool fg_hint       = FrameGenHintVisible();
	const auto& progress     = GetShaderPrecompileProgress();
	const bool  compiling    = precompile && (progress.active.load(std::memory_order_relaxed) ||
	                                          progress.pipelines_active.load(std::memory_order_relaxed) ||
	                                          progress.gpl_warm_active.load(std::memory_order_relaxed));
	const auto* port      = PortHooks::g_hooks;
	const bool  port_menu = port != nullptr && port->visible != nullptr && port->visible();
	const uint64_t port_revision =
	    port != nullptr && port->revision != nullptr ? (port->revision() << 32u) : 0u;
	return {core.active || dialog.active || system.active || trophy_active || precompile || fg_hint || port_menu,
	        port_revision + core.revision + dialog.revision + system.revision + (trophy_active ? 1u : 0u) +
	            (fg_hint ? 0x04000000u + (g_fg_hint_on.load(std::memory_order_relaxed) ? 0x08000000u : 0u) : 0u) +
	            static_cast<uint32_t>(progress.skip_state.load(std::memory_order_relaxed)) * 0x01000000u +
	            (progress.skip_offered.load(std::memory_order_relaxed) ? 0x02000000u : 0u) +
	            (precompile ? 1u + progress.done.load(std::memory_order_relaxed) +
	                              progress.import_done.load(std::memory_order_relaxed) / 256u +
	                              progress.ledger_total.load(std::memory_order_relaxed) +
	                              progress.pipelines_done.load(std::memory_order_relaxed) +
	                              progress.gpl_warm_done.load(std::memory_order_relaxed) +
	                              (progress.gpl_warm_active.load(std::memory_order_relaxed) ? 0x40000000u : 0u) +
	                              (progress.pipelines_finished.load(std::memory_order_relaxed) ? 0x20000000u : 0u) +
	                              (progress.active.load(std::memory_order_relaxed) ? 0u : 0x10000000u)
	                        : 0u),
	        core.active || dialog.active || system.active || trophy_active || compiling};
}

bool ProcessSystemOverlayInput(const SDL_Event& event) {
	if (PortHooks::g_hooks != nullptr && PortHooks::g_hooks->event != nullptr && PortHooks::g_hooks->event(event)) {
		return true;
	}
	RetryVisibilityWakeup();
	if (event.type == g_visibility_event.load(std::memory_order_acquire)) {
		VisibilityUpdate update {};
		{
			std::scoped_lock lock(g_input_mutex);
			if (g_visibility_updates.empty()) {
				return true;
			}
			update = g_visibility_updates.front();
			g_visibility_updates.pop_front();
		}
		ClearInputEvents();
		g_last_external_keycode = 0;
		g_last_external_status  = 0;
		g_input_session         = update.session;
		g_input_active          = update.visible;
		g_input_controller      = update.capture_controller;
		g_input_keyboard        = update.capture_keyboard;
		g_input_multiline       = update.multiline;
		if (update.text_input) {
			SDL_StartTextInput(g_input_window);
		} else if (SDL_TextInputActive(g_input_window)) {
			SDL_StopTextInput(g_input_window);
		}
		return true;
	}
	if (event.type == SDL_EVENT_GAMEPAD_REMOVED) {
		if (g_input_active && g_input_controller) {
			QueueInput({InputKind::ResetController, g_input_session, 0, 0.0f, 0.0f});
		}
		return false;
	}
	if (!g_input_active) {
		return false;
	}

	const auto     session          = g_input_session;
	const uint64_t generation       = session.generation;
	const bool     controller_event = event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
	                                  event.type == SDL_EVENT_GAMEPAD_BUTTON_UP ||
	                                  event.type == SDL_EVENT_GAMEPAD_AXIS_MOTION;
	if (controller_event && !g_input_controller) {
		return false;
	}
	const bool keyboard_event = event.type == SDL_EVENT_TEXT_INPUT || event.type == SDL_EVENT_TEXT_EDITING ||
	                            event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP;
	if (keyboard_event && !g_input_keyboard) {
		return false;
	}
	if (keyboard_event && session.kind == OverlayKind::Dialog) {
		if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat &&
		    (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER ||
		     event.key.key == SDLK_ESCAPE)) {
			SystemDialog::HostClose(generation);
		}
		return true;
	}
	switch (event.type) {
		case SDL_EVENT_TEXT_INPUT: {
			const auto text = Utf8ToUtf16(event.text.text);
			if (!text.empty()) {
				auto input = MakeExternalInput(Ime::ExternalAction::Text, g_last_external_keycode,
				                               g_last_external_status | 0x00000002);
				input.key.character = text.front();
				input.text          = text;
				Ime::HostQueueExternalInput(generation, std::move(input));
			}
			return true;
		}
		case SDL_EVENT_TEXT_EDITING: return true;
		case SDL_EVENT_KEY_DOWN: {
			g_last_external_keycode = static_cast<uint16_t>(event.key.scancode);
			g_last_external_status  = ExternalKeyStatus(event.key.mod, false);
			auto action = Ime::ExternalAction::Text;
			bool queue  = true;
			if (event.key.key == SDLK_BACKSPACE) {
				action = Ime::ExternalAction::Backspace;
			} else if (event.key.key == SDLK_LEFT) {
				action = Ime::ExternalAction::MoveLeft;
			} else if (event.key.key == SDLK_RIGHT) {
				action = Ime::ExternalAction::MoveRight;
			} else if (event.key.key == SDLK_ESCAPE) {
				action = Ime::ExternalAction::Cancel;
			} else if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) {
				action =
				    g_input_multiline ? Ime::ExternalAction::Newline : Ime::ExternalAction::Accept;
			} else if (event.key.key == SDLK_TAB) {
				action = Ime::ExternalAction::None;
			} else {
				queue = false;
			}
			if (queue) {
				Ime::HostQueueExternalInput(
				    generation,
				    MakeExternalInput(action, g_last_external_keycode, g_last_external_status));
			}
			return true;
		}
		case SDL_EVENT_KEY_UP: return true;
		case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
		case SDL_EVENT_GAMEPAD_BUTTON_UP:
			QueueInput({InputKind::Button, session, event.gbutton.button,
			            event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ? 1.0f : 0.0f, 0.0f});
			return true;
		case SDL_EVENT_GAMEPAD_AXIS_MOTION:
			QueueInput({InputKind::Axis, session, event.gaxis.axis,
			            static_cast<float>(event.gaxis.value), 0.0f});
			return true;
		case SDL_EVENT_MOUSE_MOTION:
			QueueInput({InputKind::MousePosition, session, 0, static_cast<float>(event.motion.x),
			            static_cast<float>(event.motion.y)});
			return true;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
			QueueInput({InputKind::MousePosition, session, 0, static_cast<float>(event.button.x),
			            static_cast<float>(event.button.y)});
			QueueInput({InputKind::MouseButton, session, event.button.button,
			            event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? 1.0f : 0.0f, 0.0f});
			return true;
		case SDL_EVENT_MOUSE_WHEEL:
			QueueInput({InputKind::MouseWheel, session, 0, static_cast<float>(event.wheel.x),
			            static_cast<float>(event.wheel.y)});
			return true;
		default: return false;
	}
}

void NotifyTrophyUnlocked(std::string_view name, int32_t grade,
                          std::span<const std::byte> icon_png) {
	std::scoped_lock lock(g_trophy_notification_mutex);
	g_trophy_notifications.push_back(
	    {std::string(name), grade, std::vector<std::byte>(icon_png.begin(), icon_png.end())});
	g_trophy_notification_active.store(true, std::memory_order_release);
}

struct SystemOverlay::Impl {
	using Clock = std::chrono::steady_clock;

	explicit Impl(GraphicContext& context): graphics(context) {}

	~Impl() {
		SDL_DestroyAudioStream(trophy_sound_stream);
		SDL_free(trophy_sound_data);
		if (trophy_sound_initialized) {
			SDL_QuitSubSystem(SDL_INIT_AUDIO);
		}
		ReleaseVulkan();
		if (imgui_context != nullptr) {
			ImGui::SetCurrentContext(imgui_context);
			if (trophy_notification_image) {
				ImGui::UnregisterUserTexture(trophy_notification_image.get());
			}
			for (const auto& texture: retired_trophy_images) {
				ImGui::UnregisterUserTexture(texture.get());
			}
			ImGui::DestroyContext(imgui_context);
		}
	}

	void EnsureContext() {
		if (imgui_context != nullptr) {
			ImGui::SetCurrentContext(imgui_context);
			return;
		}
		IMGUI_CHECKVERSION();
		imgui_context = ImGui::CreateContext();
		ImGui::SetCurrentContext(imgui_context);
		auto& io       = ImGui::GetIO();
		io.IniFilename = nullptr;
		io.LogFilename = nullptr;
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
		io.ConfigNavCursorVisibleAlways = true;
		io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
		io.BackendPlatformName = "Kyty system overlay input";
		ImGui::StyleColorsDark();
		auto& style          = ImGui::GetStyle();
		style.WindowRounding = 10.0f;
		style.FrameRounding  = 6.0f;
		style.ItemSpacing    = {8.0f, 8.0f};
	}

	void PlayTrophySound() {
		if (!trophy_sound_attempted) {
			trophy_sound_attempted   = true;
			trophy_sound_initialized = SDL_InitSubSystem(SDL_INIT_AUDIO);
			if (!trophy_sound_initialized) {
				LOGF("[Trophy] could not initialize audio: %s\n", SDL_GetError());
				return;
			}
			const char* base_path = SDL_GetBasePath();
			if (base_path == nullptr) {
				LOGF("[Trophy] could not locate sound: %s\n", SDL_GetError());
				return;
			}
			const std::string path = std::string(base_path) + "assets/sounds/trophy-unlock.wav";
			SDL_AudioSpec     spec {};
			if (!SDL_LoadWAV(path.c_str(), &spec, &trophy_sound_data, &trophy_sound_size)) {
				LOGF("[Trophy] could not load %s: %s\n", path.c_str(), SDL_GetError());
				return;
			}
			if (trophy_sound_size > static_cast<uint32_t>(std::numeric_limits<int>::max())) {
				LOGF("[Trophy] sound is too large: %s\n", path.c_str());
				return;
			}
			trophy_sound_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
			                                                &spec, nullptr, nullptr);
			if (trophy_sound_stream == nullptr) {
				LOGF("[Trophy] could not open audio stream: %s\n", SDL_GetError());
				return;
			}
		}
		if (trophy_sound_stream != nullptr &&
		    (!SDL_PutAudioStreamData(trophy_sound_stream, trophy_sound_data,
		                             static_cast<int>(trophy_sound_size)) ||
		     !SDL_ResumeAudioStreamDevice(trophy_sound_stream))) {
			LOGF("[Trophy] could not play sound: %s\n", SDL_GetError());
		}
	}

	std::unique_ptr<ImTextureData> LoadTrophyIcon(std::span<const std::byte> encoded) {
		if (encoded.empty() ||
		    encoded.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
			return nullptr;
		}

		const auto* data   = reinterpret_cast<const stbi_uc*>(encoded.data());
		const int   size   = static_cast<int>(encoded.size());
		int         width  = 0;
		int         height = 0;
		if (!stbi_info_from_memory(data, size, &width, &height, nullptr) || width <= 0 ||
		    height <= 0 || width > 512 || height > 512) {
			LOGF("[Trophy] invalid icon or dimensions exceed 512x512\n");
			return nullptr;
		}
		auto* pixels = stbi_load_from_memory(data, size, &width, &height, nullptr, 4);
		if (pixels == nullptr) {
			LOGF("[Trophy] could not decode trophy icon: %s\n", stbi_failure_reason());
			return nullptr;
		}

		auto texture = std::make_unique<ImTextureData>();
		texture->Create(ImTextureFormat_RGBA32, width, height);
		std::memcpy(texture->Pixels, pixels,
		            static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4);
		texture->UseColors = true;
		stbi_image_free(pixels);
		ImGui::RegisterUserTexture(texture.get());
		return texture;
	}

	void EnsureVulkan(vk::Format format, uint32_t image_count) {
		EnsureContext();
		if (vulkan_initialized) {
			return;
		}
		EXIT_IF(image_count < 2);
		EXIT_IF(!ImGui_ImplVulkan_LoadFunctions(VK_API_VERSION_1_3, LoadVulkanFunction, &graphics));

		const VkFormat            color_format = static_cast<VkFormat>(format);
		ImGui_ImplVulkan_InitInfo info {};
		info.ApiVersion                   = VK_API_VERSION_1_3;
		info.Instance                     = static_cast<VkInstance>(graphics.instance);
		info.PhysicalDevice               = static_cast<VkPhysicalDevice>(graphics.physical_device);
		info.Device                       = static_cast<VkDevice>(graphics.device);
		info.QueueFamily                  = graphics.queue_family;
		info.Queue                        = static_cast<VkQueue>(graphics.queue);
		info.DescriptorPoolSize           = IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE;
		info.MinImageCount                = image_count;
		info.ImageCount                   = image_count;
		info.UseDynamicRendering          = true;
		info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
		info.PipelineInfoMain.PipelineRenderingCreateInfo.sType =
		    VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
		info.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount    = 1;
		info.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &color_format;
		info.CheckVkResultFn = CheckVulkanResult;
		EXIT_IF(!ImGui_ImplVulkan_Init(&info));
		vulkan_initialized = true;
	}

	void DrainInput(OverlaySession session) {
		std::deque<InputEvent> events;
		bool                   reset = false;
		{
			std::scoped_lock lock(g_input_mutex);
			events.swap(g_input_events);
			reset                   = g_input_reset_requested;
			g_input_reset_requested = false;
		}
		auto& io = ImGui::GetIO();
		if (reset) {
			io.ClearEventsQueue();
			io.ClearInputKeys();
			io.ClearInputMouse();
			right_stick = {};
		}
		for (const auto& event: events) {
			if (event.session != session) {
				continue;
			}
			switch (event.kind) {
				case InputKind::Button: {
					const bool down = event.x != 0.0f;
					if (session.kind == OverlayKind::Ime && down) {
						if (event.id == SDL_GAMEPAD_BUTTON_EAST) {
							Ime::HostCancel(session.generation);
						} else if (event.id == SDL_GAMEPAD_BUTTON_NORTH) {
							Ime::HostBackspace(session.generation);
						}
					}
					const ImGuiKey key = ControllerButtonToKey(event.id);
					if (key != ImGuiKey_None) {
						io.AddKeyEvent(key, down);
					}
					break;
				}
				case InputKind::Axis: {
					const float value = event.x / (event.x < 0.0f ? 32768.0f : 32767.0f);
					if (event.id == SDL_GAMEPAD_AXIS_LEFTX) {
						io.AddKeyAnalogEvent(ImGuiKey_GamepadLStickLeft, value < -0.25f,
						                     std::max(-value, 0.0f));
						io.AddKeyAnalogEvent(ImGuiKey_GamepadLStickRight, value > 0.25f,
						                     std::max(value, 0.0f));
					} else if (event.id == SDL_GAMEPAD_AXIS_LEFTY) {
						io.AddKeyAnalogEvent(ImGuiKey_GamepadLStickUp, value < -0.25f,
						                     std::max(-value, 0.0f));
						io.AddKeyAnalogEvent(ImGuiKey_GamepadLStickDown, value > 0.25f,
						                     std::max(value, 0.0f));
					} else if (event.id == SDL_GAMEPAD_AXIS_RIGHTX) {
						right_stick.x = std::abs(value) > 0.2f ? value : 0.0f;
					} else if (event.id == SDL_GAMEPAD_AXIS_RIGHTY) {
						right_stick.y = std::abs(value) > 0.2f ? value : 0.0f;
					}
					break;
				}
				case InputKind::MousePosition: io.AddMousePosEvent(event.x, event.y); break;
				case InputKind::MouseButton: {
					int button = -1;
					if (event.id == SDL_BUTTON_LEFT) button = 0;
					if (event.id == SDL_BUTTON_RIGHT) button = 1;
					if (event.id == SDL_BUTTON_MIDDLE) button = 2;
					if (button >= 0) io.AddMouseButtonEvent(button, event.x != 0.0f);
					break;
				}
				case InputKind::MouseWheel: io.AddMouseWheelEvent(event.x, event.y); break;
				case InputKind::ResetController:
					io.ClearEventsQueue();
					io.ClearInputKeys();
					right_stick = {};
					break;
			}
		}
	}

	void KeyButton(std::string_view label, char16_t value, uint64_t generation, float width,
	               bool default_focus) {
		const bool pressed = ImGui::Button(label.data(), {width, button_height});
		if (default_focus) {
			ImGui::SetItemDefaultFocus();
		}
		if (pressed) {
			Ime::HostInsertText(generation, std::u16string_view(&value, 1));
		}
	}

	void DrawKeyRows(const Ime::HostSnapshot& snapshot, float width) {
		static constexpr std::array<std::string_view, 4> lower   = {"1234567890", "qwertyuiop",
		                                                            "asdfghjkl", "zxcvbnm"};
		static constexpr std::array<std::string_view, 4> upper   = {"1234567890", "QWERTYUIOP",
		                                                            "ASDFGHJKL", "ZXCVBNM"};
		static constexpr std::array<std::string_view, 3> symbols = {"1234567890", "!@#$%^&*()",
		                                                            "-_=+/:?."};
		static constexpr std::array<std::string_view, 4> number  = {"123", "456", "789", "-0."};

		std::span<const std::string_view> rows;
		if (snapshot.type == Ime::Type::Number) {
			rows = number;
		} else if (symbol_mode) {
			rows = symbols;
		} else {
			rows = shift ? std::span<const std::string_view>(upper)
			             : std::span<const std::string_view>(lower);
		}
		bool   first     = focus_pending;
		size_t row_index = 0;
		for (const auto row: rows) {
			const float key_width =
			    std::min(56.0f * ui_scale, (width - 8.0f * (row.size() - 1)) / row.size());
			const float row_width = key_width * row.size() + 8.0f * (row.size() - 1);
			ImGui::SetCursorPosX((width - row_width) * 0.5f);
			ImGui::PushID(static_cast<int>(row_index++));
			for (size_t i = 0; i < row.size(); i++) {
				ImGui::PushID(static_cast<int>(i));
				const char label[2] = {row[i], '\0'};
				KeyButton(label, static_cast<char16_t>(row[i]), snapshot.generation, key_width,
				          first);
				first = false;
				ImGui::PopID();
				if (i + 1 < row.size()) ImGui::SameLine();
			}
			ImGui::PopID();
		}
		focus_pending = false;
	}

	void DrawIme(const Ime::HostSnapshot& snapshot, vk::Extent2D extent) {
		const ImVec2 display(static_cast<float>(extent.width), static_cast<float>(extent.height));
		const bool   over_2k          = (snapshot.option & Ime::OPTION_USE_OVER_2K) != 0;
		const float  reference_width  = over_2k ? 3840.0f : 1920.0f;
		const float  reference_height = over_2k ? 2160.0f : 1080.0f;
		const float  scale_x          = display.x / reference_width;
		const float  scale_y          = display.y / reference_height;
		const float  width            = static_cast<float>(snapshot.panel_width) * scale_x;
		const float  height           = static_cast<float>(snapshot.panel_height) * scale_y;
		ui_scale                      = std::min(scale_x, scale_y) * (over_2k ? 2.0f : 1.0f);
		button_height                 = std::max(28.0f, 42.0f * ui_scale);

		const ImVec2 pivot {AlignmentPivot(snapshot.horizontal_alignment),
		                    AlignmentPivot(snapshot.vertical_alignment)};
		if ((snapshot.option & Ime::OPTION_FIXED_POSITION) == 0) {
			const float movement = 600.0f * ImGui::GetIO().DeltaTime;
			panel_offset.x += right_stick.x * movement;
			panel_offset.y += right_stick.y * movement;
		}
		const ImVec2 base_position {snapshot.posx * scale_x - pivot.x * width,
		                            snapshot.posy * scale_y - pivot.y * height};
		ImVec2       position {base_position.x + panel_offset.x, base_position.y + panel_offset.y};
		if ((snapshot.option & Ime::OPTION_DISABLE_POSITION_ADJ) == 0) {
			position.x   = std::clamp(position.x, 0.0f, std::max(display.x - width, 0.0f));
			position.y   = std::clamp(position.y, 0.0f, std::max(display.y - height, 0.0f));
			panel_offset = {position.x - base_position.x, position.y - base_position.y};
		}
		ImGui::SetNextWindowPos(position, ImGuiCond_Always);
		ImGui::SetNextWindowSize({width, height}, ImGuiCond_Always);
		constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		                                   ImGuiWindowFlags_NoSavedSettings;
		ImGui::Begin("##Ime", nullptr, flags);

		const std::u16string title = snapshot.title.empty() ? u"Enter text" : snapshot.title;
		if (!snapshot.key_panel_visible) {
			std::string compact     = Common::Utf16ToUtf8(title.c_str()) + ": ";
			const float glyph_width = std::max(ImGui::CalcTextSize("M").x, 1.0f);
			const float text_width =
			    std::max(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(compact.c_str()).x,
			             glyph_width);
			const size_t visible_units =
			    std::max<size_t>(6, static_cast<size_t>(text_width / glyph_width));
			compact += snapshot.text.empty() && !snapshot.placeholder.empty()
			               ? Common::Utf16ToUtf8(snapshot.placeholder.c_str())
			               : VisibleText(snapshot, visible_units);
			ImGui::TextUnformatted(compact.c_str());
			const float compact_height = std::min(button_height, 28.0f * ui_scale);
			if (ImGui::Button("Cancel", {90.0f * ui_scale, compact_height})) {
				Ime::HostCancel(snapshot.generation);
			}
			ImGui::SameLine();
			if (ImGui::Button(EnterLabel(snapshot.enter_label),
			                  {90.0f * ui_scale, compact_height})) {
				Ime::HostAccept(snapshot.generation);
			}
			ImGui::End();
			return;
		}

		ImGui::TextUnformatted(Common::Utf16ToUtf8(title.c_str()).c_str());
		ImGui::Separator();
		const float text_height = std::max(
		    32.0f, ((snapshot.option & Ime::OPTION_MULTILINE) != 0 ? 80.0f : 48.0f) * ui_scale);
		ImGui::BeginChild("##ImeText", {0.0f, text_height}, true);
		if (snapshot.text.empty() && !snapshot.placeholder.empty()) {
			ImGui::TextDisabled("%s", Common::Utf16ToUtf8(snapshot.placeholder.c_str()).c_str());
		} else {
			const float  glyph_width = std::max(ImGui::CalcTextSize("M").x, 1.0f);
			const size_t columns     = std::max<size_t>(
			    8, static_cast<size_t>(ImGui::GetContentRegionAvail().x / glyph_width));
			const size_t lines =
			    std::max<size_t>(1, static_cast<size_t>(ImGui::GetContentRegionAvail().y /
			                                            ImGui::GetTextLineHeightWithSpacing()));
			const auto text = VisibleText(snapshot, columns * lines);
			ImGui::TextWrapped("%s", text.c_str());
		}
		ImGui::EndChild();
		ImGui::TextDisabled("%zu / %u", snapshot.text.size(), snapshot.max_text_length);
		ImGui::Separator();

		const float content_width = ImGui::GetContentRegionAvail().x;
		DrawKeyRows(snapshot, content_width);
		if (snapshot.type != Ime::Type::Number) {
			if (ImGui::Button(shift ? "Lower" : "Shift", {84.0f * ui_scale, button_height})) {
				shift = !shift;
			}
			ImGui::SameLine();
			if (ImGui::Button(symbol_mode ? "ABC" : "Symbols", {84.0f * ui_scale, button_height})) {
				symbol_mode = !symbol_mode;
			}
			ImGui::SameLine();
			if (ImGui::Button("Space", {120.0f * ui_scale, button_height})) {
				Ime::HostInsertText(snapshot.generation, u" ");
			}
			ImGui::SameLine();
		}
		const float action_width = snapshot.type == Ime::Type::Number
		                               ? std::max((content_width - 16.0f) / 3.0f, 48.0f)
		                               : 100.0f * ui_scale;
		if (ImGui::Button("Backspace", {action_width, button_height})) {
			Ime::HostBackspace(snapshot.generation);
		}
		ImGui::SameLine();
		if ((snapshot.option & Ime::OPTION_MULTILINE) != 0) {
			if (ImGui::Button("Newline", {action_width, button_height})) {
				Ime::HostInsertText(snapshot.generation, u"\n");
			}
			ImGui::SameLine();
		}
		if (ImGui::Button("Cancel", {action_width, button_height})) {
			Ime::HostCancel(snapshot.generation);
		}
		ImGui::SameLine();
		if (ImGui::Button(EnterLabel(snapshot.enter_label), {action_width, button_height})) {
			Ime::HostAccept(snapshot.generation);
		}
		ImGui::End();
	}

	void DrawDialog(const SystemDialog::HostSnapshot& snapshot, vk::Extent2D extent) {
		const ImVec2 display(static_cast<float>(extent.width), static_cast<float>(extent.height));
		const float  scale = std::max(std::min(display.x / 1280.0f, display.y / 720.0f), 0.5f);
		ImGui::GetBackgroundDrawList()->AddRectFilled({0.0f, 0.0f}, display,
		                                              IM_COL32(0, 0, 0, 160));
		ImGui::SetNextWindowPos({display.x * 0.5f, display.y * 0.5f}, ImGuiCond_Always,
		                        {0.5f, 0.5f});
		ImGui::SetNextWindowSize(
		    {std::max(std::min(620.0f * scale, display.x - 32.0f), 1.0f), 0.0f}, ImGuiCond_Always);
		if (focus_pending) {
			ImGui::SetNextWindowFocus();
		}
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {24.0f * scale, 24.0f * scale});
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {12.0f * scale, 16.0f * scale});
		ImGui::PushFont(nullptr, 20.0f * scale);
		constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		                                   ImGuiWindowFlags_NoSavedSettings |
		                                   ImGuiWindowFlags_AlwaysAutoResize;
		const bool                 signin = snapshot.kind == SystemDialog::Kind::Signin;
		ImGui::Begin("##SystemDialog", nullptr, flags);
		ImGui::TextUnformatted(signin ? "Sign in to PlayStation Network" : "Error");
		ImGui::Separator();
		const auto error_code = static_cast<uint32_t>(snapshot.error_code);
		ImGui::TextWrapped("%s", signin ? "PlayStation Network sign-in is unavailable."
		                         : error_code == 0x80550006u
		                             ? "You are not signed in to PlayStation Network."
		                             : "An error has occurred.");
		if (!signin) {
			ImGui::TextDisabled("Error code: 0x%08X", error_code);
		}
		const float button_width = std::min(140.0f * scale, ImGui::GetContentRegionAvail().x);
		ImGui::SetCursorPosX((ImGui::GetWindowSize().x - button_width) * 0.5f);
		const bool accepted =
		    ImGui::Button(signin ? "Cancel" : "OK", {button_width, 44.0f * scale}) ||
		    (signin && ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false));
		if (focus_pending) {
			ImGui::SetItemDefaultFocus();
			focus_pending = false;
		}
		ImGui::End();
		ImGui::PopFont();
		ImGui::PopStyleVar(2);
		if (accepted) {
			SystemDialog::HostClose(snapshot.generation);
		}
	}

	void DrawTrophyNotification(vk::Extent2D frame_extent, Clock::time_point now) {
		std::erase_if(retired_trophy_images, [](const auto& texture) {
			if (texture->Status != ImTextureStatus_Destroyed) {
				return false;
			}
			ImGui::UnregisterUserTexture(texture.get());
			return true;
		});
		constexpr float TOAST_LIFETIME = 5.0f;
		if (trophy_notification &&
		    std::chrono::duration<float>(now - trophy_notification_born).count() >=
		        TOAST_LIFETIME) {
			trophy_notification.reset();
			if (trophy_notification_image) {
				// Keep the texture registered until the backend retires in-flight frames.
				trophy_notification_image->WantDestroyNextFrame = true;
				retired_trophy_images.push_back(std::move(trophy_notification_image));
			}
		}
		if (!trophy_notification) {
			{
				std::scoped_lock lock(g_trophy_notification_mutex);
				if (g_trophy_notifications.empty()) {
					g_trophy_notification_active.store(!retired_trophy_images.empty(),
					                                   std::memory_order_release);
					return;
				}
				trophy_notification = std::move(g_trophy_notifications.front());
				g_trophy_notifications.pop_front();
			}
			trophy_notification_born  = now;
			trophy_notification_image = LoadTrophyIcon(trophy_notification->icon_png);
			PlayTrophySound();
		}
		const float age = std::chrono::duration<float>(now - trophy_notification_born).count();
		const float screen_scale =
		    std::clamp(std::min(static_cast<float>(frame_extent.width) / 1920.0f,
		                        static_cast<float>(frame_extent.height) / 1080.0f),
		               0.65f, 1.25f);
		const float width = std::max(
		    0.0f, std::min(440.0f * screen_scale, static_cast<float>(frame_extent.width) - 32.0f));
		const float  height   = 104.0f * screen_scale;
		const float  fade_in  = std::clamp(age / 0.22f, 0.0f, 1.0f);
		const float  fade_out = std::clamp((TOAST_LIFETIME - age) / 0.4f, 0.0f, 1.0f);
		const float  alpha    = std::min(fade_in, fade_out);
		const float  slide    = (1.0f - fade_in) * (width + 24.0f);
		const ImVec2 top_left {static_cast<float>(frame_extent.width) - 24.0f - width + slide,
		                       32.0f};
		const ImVec2 bottom_right {top_left.x + width, top_left.y + height};
		auto*        draw = ImGui::GetForegroundDrawList();
		draw->AddRectFilled({top_left.x + 5.0f, top_left.y + 6.0f},
		                    {bottom_right.x + 5.0f, bottom_right.y + 6.0f},
		                    IM_COL32(0, 0, 0, static_cast<int>(95.0f * alpha)), 10.0f);
		draw->AddRectFilled(top_left, bottom_right,
		                    IM_COL32(18, 21, 29, static_cast<int>(242.0f * alpha)), 10.0f);
		draw->AddRect(top_left, bottom_right,
		              IM_COL32(190, 154, 78, static_cast<int>(200.0f * alpha)), 10.0f,
		              ImDrawFlags_RoundCornersAll, 1.5f);

		if (trophy_notification_image != nullptr) {
			constexpr float ICON_SIZE = 88.0f;
			const ImVec2    icon_min {top_left.x + 8.0f * screen_scale,
			                          top_left.y + (height - ICON_SIZE * screen_scale) * 0.5f};
			const ImVec2    icon_max {icon_min.x + ICON_SIZE * screen_scale,
			                          icon_min.y + ICON_SIZE * screen_scale};
			draw->AddImage(trophy_notification_image->GetTexRef(), icon_min, icon_max, {0, 0},
			               {1, 1}, IM_COL32(255, 255, 255, static_cast<int>(255.0f * alpha)));
		}

		const ImVec2 text_position {top_left.x +
		                                (trophy_notification_image ? 112.0f : 18.0f) * screen_scale,
		                            top_left.y + 18.0f * screen_scale};
		draw->PushClipRect(top_left, {bottom_right.x - 12.0f * screen_scale, bottom_right.y}, true);
		draw->AddText(nullptr, 13.0f * screen_scale, text_position,
		              IM_COL32(232, 203, 139, static_cast<int>(255.0f * alpha)), "Trophy earned");
		draw->AddText(nullptr, 21.0f * screen_scale,
		              {text_position.x, text_position.y + 22.0f * screen_scale},
		              IM_COL32(255, 255, 255, static_cast<int>(255.0f * alpha)),
		              trophy_notification->name.c_str());
		constexpr std::array GRADE_LABELS {"Platinum", "Gold", "Silver", "Bronze"};
		constexpr std::array GRADE_COLORS {
		    IM_COL32(161, 225, 245, 255), IM_COL32(255, 207, 82, 255), IM_COL32(211, 220, 232, 255),
		    IM_COL32(211, 142, 91, 255)};
		const int grade = trophy_notification->grade;
		if (grade > 0 && grade <= static_cast<int>(GRADE_LABELS.size())) {
			draw->AddText(nullptr, 13.0f * screen_scale,
			              {text_position.x, text_position.y + 50.0f * screen_scale},
			              ImGui::GetColorU32(GRADE_COLORS[grade - 1], alpha),
			              GRADE_LABELS[grade - 1]);
		}
		draw->PopClipRect();
	}

	// "Compiling shaders" with a bar and N / M at the bottom left, then "Shaders ready".
	// v0.5 FG: bottom left, right of the shader panel when it is up (Mac 11-24: on the right it covered
	// the game's options), "Frame generation: OFF  -  F8 turns it on".
	void DrawFrameGenHint(vk::Extent2D frame_extent, bool beside_precompile) {
		const bool  on    = g_fg_hint_on.load(std::memory_order_relaxed);
		const float scale = std::clamp(std::min(static_cast<float>(frame_extent.width) / 1920.0f,
		                                        static_cast<float>(frame_extent.height) / 1080.0f),
		                               0.65f, 1.5f);
		const float margin = 28.0f * scale;
		// The shader panel's width (DrawPrecompilePanel) and a gap.
		const float panel  = std::min(360.0f * scale, static_cast<float>(frame_extent.width) - 2.0f * margin);
		const float x      = beside_precompile ? margin + panel + 12.0f * scale : margin;
		ImGui::SetNextWindowPos({x, static_cast<float>(frame_extent.height) - margin}, ImGuiCond_Always,
		                        {0.0f, 1.0f});
		ImGui::SetNextWindowBgAlpha(0.72f);
		constexpr ImGuiWindowFlags flags =
		    ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav |
		    ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoSavedSettings |
		    ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_AlwaysAutoResize;
		ImGui::Begin("##FrameGenHint", nullptr, flags);
		ImGui::SetWindowFontScale(1.15f * scale);
		ImGui::TextUnformatted(on ? "Frame generation: ON" : "Frame generation: OFF");
		ImGui::TextUnformatted(on ? "F8 turns it off" : "F8 turns it on");
		ImGui::End();
	}

	void DrawPrecompilePanel(vk::Extent2D frame_extent) {
		const auto&    progress = GetShaderPrecompileProgress();
		const bool     running  = progress.active.load(std::memory_order_acquire);
		const uint32_t total    = std::max(progress.total.load(std::memory_order_relaxed), 1u);
		const uint32_t done     = std::min(progress.done.load(std::memory_order_relaxed), total);
		const float    scale =
		    std::clamp(std::min(static_cast<float>(frame_extent.width) / 1920.0f,
		                        static_cast<float>(frame_extent.height) / 1080.0f),
		               0.65f, 1.5f);
		const float margin = 28.0f * scale;
		const float width  = std::min(360.0f * scale, static_cast<float>(frame_extent.width) - 2.0f * margin);
		ImGui::SetNextWindowPos({margin, static_cast<float>(frame_extent.height) - margin},
		                        ImGuiCond_Always, {0.0f, 1.0f});
		ImGui::SetNextWindowSize({width, 0.0f}, ImGuiCond_Always);
		ImGui::SetNextWindowBgAlpha(0.72f);
		constexpr ImGuiWindowFlags flags =
		    ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav |
		    ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoSavedSettings |
		    ImGuiWindowFlags_NoBringToFrontOnFocus;
		ImGui::Begin("##ShaderPrecompile", nullptr, flags);
		ImGui::SetWindowFontScale(1.15f * scale);
		if (progress.importing.load(std::memory_order_acquire)) {
			// The one-time import of the disk cache's keys (plan 4.13).
			const uint32_t files = std::max(progress.import_total.load(std::memory_order_relaxed), 1u);
			const uint32_t read  = std::min(progress.import_done.load(std::memory_order_relaxed), files);
			ImGui::TextUnformatted("Preparing shaders: reading the cache");
			char overlay[48];
			std::snprintf(overlay, sizeof(overlay), "%u / %u", read, files);
			ImGui::ProgressBar(static_cast<float>(read) / static_cast<float>(files), {-1.0f, 0.0f},
			                   overlay);
		} else if (running) {
			ImGui::TextUnformatted(progress.skipped.load(std::memory_order_relaxed)
			                           ? "Preparing shaders in the background"
			                           : "Compiling shaders");
			char overlay[48];
			std::snprintf(overlay, sizeof(overlay), "%u / %u", done, total);
			ImGui::ProgressBar(static_cast<float>(done) / static_cast<float>(total),
			                   {-1.0f, 0.0f}, overlay);
		} else if (progress.pipelines_active.load(std::memory_order_acquire)) {
			// The graphics pipelines of every recipe recorded before (pipelineRecipe.h).
			const uint32_t pipes = std::max(progress.pipelines_total.load(std::memory_order_relaxed), 1u);
			const uint32_t made  = std::min(progress.pipelines_done.load(std::memory_order_relaxed), pipes);
			ImGui::TextUnformatted("Compiling pipelines");
			char overlay[48];
			std::snprintf(overlay, sizeof(overlay), "%u / %u", made, pipes);
			ImGui::ProgressBar(static_cast<float>(made) / static_cast<float>(pipes), {-1.0f, 0.0f},
			                   overlay);
		} else if (progress.gpl_warm_active.load(std::memory_order_acquire)) {
			// The pipeline libraries of the shader list's permutations (step D4).
			const uint32_t all  = std::max(progress.gpl_warm_total.load(std::memory_order_relaxed), 1u);
			const uint32_t made = std::min(progress.gpl_warm_done.load(std::memory_order_relaxed), all);
			ImGui::TextUnformatted(progress.skipped.load(std::memory_order_relaxed)
			                           ? "Preparing pipelines in the background"
			                           : "Preparing pipelines");
			char overlay[48];
			std::snprintf(overlay, sizeof(overlay), "%u / %u", made, all);
			ImGui::ProgressBar(static_cast<float>(made) / static_cast<float>(all), {-1.0f, 0.0f}, overlay);
		} else if (progress.gpl_preload_active.load(std::memory_order_acquire) &&
		           !progress.startup_wait_done.load(std::memory_order_relaxed)) {
			// The libraries of the shaders used in earlier sessions (GplPreloadStart).
			const uint32_t all  = std::max(progress.gpl_preload_total.load(std::memory_order_relaxed), 1u);
			const uint32_t made = std::min(progress.gpl_preload_done.load(std::memory_order_relaxed), all);
			ImGui::TextUnformatted("Preparing pipelines");
			char overlay[48];
			std::snprintf(overlay, sizeof(overlay), "%u / %u", made, all);
			ImGui::ProgressBar(static_cast<float>(made) / static_cast<float>(all), {-1.0f, 0.0f}, overlay);
		} else {
			const auto shaders = progress.ledger_total.load(std::memory_order_relaxed);
			const auto base    = progress.ledger_base.load(std::memory_order_relaxed);
			char       text[96];
			std::snprintf(text, sizeof(text), "Shaders ready: %u (+%u new)", shaders,
			              shaders > base ? shaders - base : 0u);
			ImGui::TextUnformatted(text);
			// The recipes rebuilt at startup plus the ones first built this session.
			const auto pipes_new = progress.pipelines_new.load(std::memory_order_relaxed);
			if (progress.pipelines_finished.load(std::memory_order_acquire) &&
			    (progress.pipelines_total.load(std::memory_order_relaxed) != 0u || pipes_new != 0u)) {
				std::snprintf(text, sizeof(text), "Pipelines ready: %u (+%u new)",
				              progress.pipelines_built.load(std::memory_order_relaxed) + pipes_new, pipes_new);
				ImGui::TextUnformatted(text);
			}
		}
		const bool offered = progress.skip_offered.load(std::memory_order_acquire) &&
		                     !progress.startup_wait_done.load(std::memory_order_acquire);
		const int  skip    = progress.skip_state.load(std::memory_order_acquire);
		if (offered && skip == 0) {
			ImGui::TextDisabled("Press Esc or Cross to skip and play now");
		}
		ImGui::End();
		if (offered && skip == 1) {
			// v438i: the confirmation (window.cpp takes Y/Enter and N/Esc).
			const float box = std::min(620.0f * scale, static_cast<float>(frame_extent.width) - 2.0f * margin);
			ImGui::SetNextWindowPos({static_cast<float>(frame_extent.width) * 0.5f,
			                         static_cast<float>(frame_extent.height) * 0.5f},
			                        ImGuiCond_Always, {0.5f, 0.5f});
			ImGui::SetNextWindowSize({box, 0.0f}, ImGuiCond_Always);
			ImGui::SetNextWindowBgAlpha(0.92f);
			ImGui::Begin("##SkipPrecompile", nullptr, flags);
			ImGui::SetWindowFontScale(1.25f * scale);
			ImGui::TextUnformatted("Skip preparing shaders?");
			ImGui::Spacing();
			ImGui::PushTextWrapPos(0.0f);
			ImGui::TextUnformatted(
			    "The game starts now and the rest is prepared in the background while you play. "
			    "Until it finishes, the game may stutter whenever something new appears.");
			ImGui::PopTextWrapPos();
			ImGui::Spacing();
			ImGui::TextUnformatted("Y / Circle: skip and play now        N / Square: keep preparing");
			ImGui::End();
		}
	}

	bool PrepareFrame(vk::Extent2D frame_extent, vk::Format format, uint32_t image_count) {
		OverlaySnapshot snapshot;
		const bool      has_overlay = GetOverlaySnapshot(&snapshot);
		const auto now = Clock::now();
		const bool precompile_panel = PrecompilePanelVisible();
		const bool fg_hint          = FrameGenHintVisible();
		const auto* port      = PortHooks::g_hooks;
		const bool  port_menu = port != nullptr && port->visible != nullptr && port->visible();
		if (!has_overlay && !g_trophy_notification_active.load(std::memory_order_acquire) &&
		    !precompile_panel && !fg_hint && !port_menu) {
			return false;
		}
		const auto prepared_session = snapshot.session;
		EnsureVulkan(format, image_count);
		if (session != snapshot.session) {
			session       = snapshot.session;
			focus_pending = true;
			shift         = session.kind == OverlayKind::Ime &&
			                (snapshot.ime.option & Ime::OPTION_NO_AUTO_CAPITALIZE) == 0;
			symbol_mode   = false;
			panel_offset  = {};
			right_stick   = {};
			auto& io      = ImGui::GetIO();
			io.ClearEventsQueue();
			io.ClearInputKeys();
			io.ClearInputMouse();
		}
		DrainInput(snapshot.session);

		auto& io       = ImGui::GetIO();
		io.DisplaySize = {static_cast<float>(frame_extent.width),
		                  static_cast<float>(frame_extent.height)};
		io.DeltaTime   = last_frame == std::chrono::steady_clock::time_point {}
		                     ? 1.0f / 60.0f
		                     : std::clamp(std::chrono::duration<float>(now - last_frame).count(),
		                                  1.0f / 1000.0f, 0.1f);
		last_frame     = now;
		ImGui_ImplVulkan_NewFrame();
		ImGui::NewFrame();
		GetOverlaySnapshot(&snapshot);
		if (snapshot.session != prepared_session) {
			ImGui::EndFrame();
			return false;
		}
		if (has_overlay) {
			if (snapshot.session.kind == OverlayKind::Dialog) {
				DrawDialog(snapshot.dialog, frame_extent);
			} else {
				DrawIme(snapshot.ime, frame_extent);
			}
		}
		DrawTrophyNotification(frame_extent, now);
		if (precompile_panel && (port == nullptr || !port->replaces_precompile_panel)) {
			DrawPrecompilePanel(frame_extent);
		}
		if (port != nullptr && port->draw != nullptr) {
			port->draw(static_cast<float>(frame_extent.width), static_cast<float>(frame_extent.height),
			           precompile_panel);
		}
		if (fg_hint) {
			DrawFrameGenHint(frame_extent, precompile_panel);
		}
		ImGui::Render();
		extent = frame_extent;
		return true;
	}

	void Record(vk::CommandBuffer command, vk::ImageView target) {
		vk::RenderingAttachmentInfo color {};
		color.sType       = vk::StructureType::eRenderingAttachmentInfo;
		color.imageView   = target;
		color.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
		color.loadOp      = vk::AttachmentLoadOp::eLoad;
		color.storeOp     = vk::AttachmentStoreOp::eStore;
		vk::RenderingInfo rendering {};
		rendering.sType                = vk::StructureType::eRenderingInfo;
		rendering.renderArea.extent    = extent;
		rendering.layerCount           = 1;
		rendering.colorAttachmentCount = 1;
		rendering.pColorAttachments    = &color;
		command.beginRendering(rendering);
		{
			Common::LockGuard queue_lock(graphics.queue_mutex);
			ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(),
			                                static_cast<VkCommandBuffer>(command));
		}
		command.endRendering();
	}

	void ReleaseVulkan() {
		if (!vulkan_initialized) {
			return;
		}
		ImGui::SetCurrentContext(imgui_context);
		ImGui_ImplVulkan_Shutdown();
		vulkan_initialized = false;
	}

	GraphicContext&                       graphics;
	ImGuiContext*                         imgui_context      = nullptr;
	bool                                  vulkan_initialized = false;
	bool                                  shift              = false;
	bool                                  symbol_mode        = false;
	bool                                  focus_pending      = true;
	float                                 ui_scale           = 1.0f;
	float                                 button_height      = 42.0f;
	ImVec2                                panel_offset {};
	ImVec2                                right_stick {};
	OverlaySession                              session;
	std::unique_ptr<ImTextureData>              trophy_notification_image;
	std::optional<TrophyNotification>           trophy_notification;
	Clock::time_point                           trophy_notification_born;
	std::vector<std::unique_ptr<ImTextureData>> retired_trophy_images;
	SDL_AudioStream*                            trophy_sound_stream      = nullptr;
	uint8_t*                                    trophy_sound_data        = nullptr;
	uint32_t                                    trophy_sound_size        = 0;
	bool                                        trophy_sound_attempted   = false;
	bool                                        trophy_sound_initialized = false;
	vk::Extent2D                                extent {};
	std::chrono::steady_clock::time_point       last_frame;
};

SystemOverlay::SystemOverlay(GraphicContext& graphics): m_impl(std::make_unique<Impl>(graphics)) {}

SystemOverlay::~SystemOverlay() = default;

bool SystemOverlay::PrepareFrame(vk::Extent2D extent, vk::Format format, uint32_t image_count) {
	return m_impl->PrepareFrame(extent, format, image_count);
}

void SystemOverlay::Record(vk::CommandBuffer command, vk::ImageView target) {
	m_impl->Record(command, target);
}

void SystemOverlay::ReleaseVulkan() {
	m_impl->ReleaseVulkan();
}

} // namespace Libs::Graphics
