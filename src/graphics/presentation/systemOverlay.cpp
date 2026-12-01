#include "local/port-live.h"
#include "graphics/presentation/systemOverlay.h"
#include "libs/trophy-cup.h"

#include "SDL.h"
#include "common/assert.h"
#include "common/stringUtils.h"
#include "gpu_blit_shaders/gpu_imgui_hdr_spv.h"
#include "graphics/host_gpu/graphicContext.h"
#include "imgui.h"
#include "imgui_internal.h" // (souls-ui) ShadeVertsLinearColorGradientKeepAlpha: the trophy banner's metal letters
#include "imgui_impl_vulkan.h"
#include "libs/controller.h"
#include "libs/dialog.h"
#include "libs/ime.h"
#include "libs/imeDialog.h"

#include <algorithm>
#include <cfloat>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <climits>
#include <memory>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace Libs::Graphics {

namespace {

namespace CoreIme   = Libs::Ime;
namespace DialogIme = Libs::Dialog::ImeDialog;
namespace ErrorDialog = Libs::Dialog::ErrorDialog;
namespace SaveDialog  = Libs::Dialog::SaveDataDialog;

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

enum class OverlayKind : uint8_t { None, Ime, Error, SaveList };

struct OverlaySession {
	OverlayKind kind       = OverlayKind::None;
	uint64_t    generation = 0;

	bool operator==(const OverlaySession&) const = default;
};

struct OverlaySnapshot {
	OverlaySession            session;
	Ime::HostSnapshot         ime;
	ErrorDialog::HostSnapshot error;
	SaveDialog::HostSnapshot  save;
};

bool GetOverlaySnapshot(OverlaySnapshot* snapshot) {
	if (ErrorDialog::GetHostSnapshot(&snapshot->error)) {
		snapshot->session = {OverlayKind::Error, snapshot->error.generation};
		return true;
	}
	if (SaveDialog::GetHostSnapshot(&snapshot->save)) {
		snapshot->session = {OverlayKind::SaveList, snapshot->save.generation};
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
	if (SDL_PushEvent(&event) > 0) {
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
	if (snapshot.session.kind == OverlayKind::Error || snapshot.session.kind == OverlayKind::SaveList) {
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
		if (g_missing_visibility_wakeups != 0 || SDL_PushEvent(&event) <= 0) {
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
	if ((modifiers & KMOD_LCTRL) != 0) status |= 0x00000100;
	if ((modifiers & KMOD_LSHIFT) != 0) status |= 0x00000200;
	if ((modifiers & KMOD_LALT) != 0) status |= 0x00000400;
	if ((modifiers & KMOD_LGUI) != 0) status |= 0x00000800;
	if ((modifiers & KMOD_RCTRL) != 0) status |= 0x00001000;
	if ((modifiers & KMOD_RSHIFT) != 0) status |= 0x00002000;
	if ((modifiers & KMOD_RALT) != 0) status |= 0x00004000;
	if ((modifiers & KMOD_RGUI) != 0) status |= 0x00008000;
	if ((modifiers & KMOD_NUM) != 0) status |= 0x00010000;
	if ((modifiers & KMOD_CAPS) != 0) status |= 0x00020000;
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
		case SDL_CONTROLLER_BUTTON_A: return ImGuiKey_GamepadFaceDown;
		case SDL_CONTROLLER_BUTTON_B: return ImGuiKey_GamepadFaceRight;
		case SDL_CONTROLLER_BUTTON_X: return ImGuiKey_GamepadFaceLeft;
		case SDL_CONTROLLER_BUTTON_Y: return ImGuiKey_GamepadFaceUp;
		case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return ImGuiKey_GamepadDpadLeft;
		case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return ImGuiKey_GamepadDpadRight;
		case SDL_CONTROLLER_BUTTON_DPAD_UP: return ImGuiKey_GamepadDpadUp;
		case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return ImGuiKey_GamepadDpadDown;
		default: return ImGuiKey_None;
	}
}

PFN_vkVoidFunction LoadVulkanFunction(const char* name, void* user_data) {
	auto& graphics = *static_cast<GraphicContext*>(user_data);
	return graphics.instance.getProcAddr(name);
}

// (up1120, upstream 5b2af6f) A font file mapped read-only, for the atlas to read in place (ImFontConfig::
// FontDataOwnedByAtlas false; ImGui only reads a font's data). The atlas loads glyphs as they are drawn, so only the pages
// of the tables and glyphs used are read in, and they are the file's (clean pages the system drops and reads again), where
// AddFontFromFileTTF kept a heap copy of each whole file for as long as the overlay lived (~20 MiB for msyh.ttc).
// Null data: not mapped (the caller reads it as before).
class MappedFontFile {
public:
	explicit MappedFontFile(const std::string& path) {
#ifdef _WIN32
		HANDLE file = ::CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
		                            FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE) {
			return;
		}
		LARGE_INTEGER size {};
		if (::GetFileSizeEx(file, &size) != 0 && size.QuadPart > 0 && size.QuadPart <= INT_MAX) {
			if (HANDLE mapping = ::CreateFileMappingA(file, nullptr, PAGE_READONLY, 0, 0, nullptr); mapping != nullptr) {
				m_data = ::MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
				::CloseHandle(mapping); // (the view keeps the mapping)
				m_size = m_data != nullptr ? static_cast<size_t>(size.QuadPart) : 0;
			}
		}
		::CloseHandle(file);
#else
		const int file = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
		if (file < 0) {
			return;
		}
		struct stat info {};
		if (::fstat(file, &info) == 0 && info.st_size > 0 && info.st_size <= INT_MAX) {
			void* data = ::mmap(nullptr, static_cast<size_t>(info.st_size), PROT_READ, MAP_PRIVATE, file, 0);
			if (data != MAP_FAILED) {
				m_data = data;
				m_size = static_cast<size_t>(info.st_size);
			}
		}
		::close(file); // (the mapping keeps the file)
#endif
	}
	~MappedFontFile() {
		if (m_data == nullptr) {
			return;
		}
#ifdef _WIN32
		::UnmapViewOfFile(m_data);
#else
		::munmap(m_data, m_size);
#endif
	}
	MappedFontFile(const MappedFontFile&)            = delete;
	MappedFontFile& operator=(const MappedFontFile&) = delete;

	[[nodiscard]] void* Data() const { return m_data; }
	[[nodiscard]] int   Size() const { return static_cast<int>(m_size); }

private:
	void*  m_data = nullptr;
	size_t m_size = 0;
};

void CheckVulkanResult(VkResult result) {
	EXIT_IF(result != VK_SUCCESS);
}

} // namespace

void InitializeSystemOverlayInput() {
	const Uint32 type = SDL_RegisterEvents(1);
	EXIT_IF(type == static_cast<Uint32>(-1));
	{
		std::scoped_lock lock(g_visibility_mutex);
		g_input_lifecycle_active = true;
		g_visibility_event.store(type, std::memory_order_release);
	}
	CoreIme::SetVisibilityCallback(OnCoreVisibilityChanged);
	DialogIme::SetVisibilityCallback(OnDialogVisibilityChanged);
	ErrorDialog::SetVisibilityCallback(RefreshVisibility);
	SaveDialog::SetVisibilityCallback(RefreshVisibility);
	RefreshVisibility();
}

void ShutdownSystemOverlayInput() {
	CoreIme::SetVisibilityCallback(nullptr);
	DialogIme::SetVisibilityCallback(nullptr);
	ErrorDialog::SetVisibilityCallback(nullptr);
	SaveDialog::SetVisibilityCallback(nullptr);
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
	if (SDL_IsTextInputActive() == SDL_TRUE) {
		SDL_StopTextInput();
	}
}

SystemOverlayVisualState GetSystemOverlayVisualState() noexcept {
	const auto core   = CoreIme::GetVisualState();
	const auto dialog = DialogIme::GetVisualState();
	const auto error  = ErrorDialog::GetVisualState();
	const auto save   = SaveDialog::GetVisualState();
	// (The PC port's options menu, src/port: none in the emulator.)
	const auto* port        = PortLive::g_hooks;
	const bool  port_active = port != nullptr && port->wants_overlay != nullptr && port->wants_overlay();
	const auto  port_rev    = port != nullptr && port->revision != nullptr ? port->revision() : 0ull;
	const bool port_menu = port != nullptr && (port->menu_active != nullptr ? port->menu_active() : port_active);
	const bool others    = core.active || dialog.active || error.active || save.active;
	const auto others_rev = core.revision + dialog.revision + error.revision + save.revision;
	return {others || port_active, others_rev + port_rev, others || port_menu, others_rev + (port_menu ? port_rev : 0)};
}

bool ProcessSystemOverlayInput(const SDL_Event& event) {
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
			SDL_StartTextInput();
		} else if (SDL_IsTextInputActive() == SDL_TRUE) {
			SDL_StopTextInput();
		}
		return true;
	}
	if (event.type == SDL_CONTROLLERDEVICEREMOVED) {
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
	const bool     controller_event = event.type == SDL_CONTROLLERBUTTONDOWN ||
	                                  event.type == SDL_CONTROLLERBUTTONUP ||
	                                  event.type == SDL_CONTROLLERAXISMOTION;
	if (controller_event && !g_input_controller) {
		return false;
	}
	const bool keyboard_event = event.type == SDL_TEXTINPUT || event.type == SDL_TEXTEDITING ||
	                            event.type == SDL_KEYDOWN || event.type == SDL_KEYUP;
	if (keyboard_event && !g_input_keyboard) {
		return false;
	}
	if (keyboard_event && session.kind == OverlayKind::SaveList) {
		// The keys the game's pad has (arrows, J cross, L circle) and Enter / Escape, as the pad's buttons.
		if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) {
			int button = -1;
			switch (event.key.keysym.sym) {
				case SDLK_UP:
				case SDLK_w: button = SDL_CONTROLLER_BUTTON_DPAD_UP; break;
				case SDLK_DOWN:
				case SDLK_s: button = SDL_CONTROLLER_BUTTON_DPAD_DOWN; break;
				case SDLK_RETURN:
				case SDLK_KP_ENTER:
				case SDLK_j: button = SDL_CONTROLLER_BUTTON_A; break;
				case SDLK_ESCAPE:
				case SDLK_l: button = SDL_CONTROLLER_BUTTON_B; break;
				default: break;
			}
			if (button >= 0 && event.key.repeat == 0)
				QueueInput({InputKind::Button, session, button, event.type == SDL_KEYDOWN ? 1.0f : 0.0f, 0.0f});
		}
		return true;
	}
	if (keyboard_event && session.kind == OverlayKind::Error) {
		if (event.type == SDL_KEYDOWN && event.key.repeat == 0 &&
		    (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER)) {
			ErrorDialog::HostAccept(generation);
		}
		return true;
	}
	switch (event.type) {
		case SDL_TEXTINPUT: {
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
		case SDL_TEXTEDITING: return true;
		case SDL_KEYDOWN: {
			g_last_external_keycode = static_cast<uint16_t>(event.key.keysym.scancode);
			g_last_external_status =
			    ExternalKeyStatus(static_cast<SDL_Keymod>(event.key.keysym.mod), false);
			auto action = Ime::ExternalAction::Text;
			bool queue  = true;
			if (event.key.keysym.sym == SDLK_BACKSPACE) {
				action = Ime::ExternalAction::Backspace;
			} else if (event.key.keysym.sym == SDLK_LEFT) {
				action = Ime::ExternalAction::MoveLeft;
			} else if (event.key.keysym.sym == SDLK_RIGHT) {
				action = Ime::ExternalAction::MoveRight;
			} else if (event.key.keysym.sym == SDLK_ESCAPE) {
				action = Ime::ExternalAction::Cancel;
			} else if (event.key.keysym.sym == SDLK_RETURN ||
			           event.key.keysym.sym == SDLK_KP_ENTER) {
				action =
				    g_input_multiline ? Ime::ExternalAction::Newline : Ime::ExternalAction::Accept;
			} else if (event.key.keysym.sym == SDLK_TAB) {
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
		case SDL_KEYUP: return true;
		case SDL_CONTROLLERBUTTONDOWN:
		case SDL_CONTROLLERBUTTONUP:
			QueueInput({InputKind::Button, session, event.cbutton.button,
			            event.type == SDL_CONTROLLERBUTTONDOWN ? 1.0f : 0.0f, 0.0f});
			return true;
		case SDL_CONTROLLERAXISMOTION:
			QueueInput({InputKind::Axis, session, event.caxis.axis,
			            static_cast<float>(event.caxis.value), 0.0f});
			return true;
		case SDL_MOUSEMOTION:
			QueueInput({InputKind::MousePosition, session, 0, static_cast<float>(event.motion.x),
			            static_cast<float>(event.motion.y)});
			return true;
		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEBUTTONUP:
			QueueInput({InputKind::MousePosition, session, 0, static_cast<float>(event.button.x),
			            static_cast<float>(event.button.y)});
			QueueInput({InputKind::MouseButton, session, event.button.button,
			            event.type == SDL_MOUSEBUTTONDOWN ? 1.0f : 0.0f, 0.0f});
			return true;
		case SDL_MOUSEWHEEL:
			QueueInput({InputKind::MouseWheel, session, 0, static_cast<float>(event.wheel.x),
			            static_cast<float>(event.wheel.y)});
			return true;
		default: return false;
	}
}

struct SystemOverlay::Impl {
	explicit Impl(GraphicContext& context): graphics(context) {}

	~Impl() {
		ReleaseVulkan();
		if (imgui_context != nullptr) {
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
		// The default font first (dialogs); the panels' where Windows has it.
		io.Fonts->AddFontDefault();
#ifdef _WIN32
		const char* windows = std::getenv("WINDIR");
		const auto  fonts   = std::string(windows != nullptr ? windows : "C:\\Windows") + "\\Fonts\\";
		const auto  exists  = [](const std::string& path) {
			FILE* file = std::fopen(path.c_str(), "rb");
			if (file != nullptr) std::fclose(file);
			return file != nullptr;
		};
		if (exists(fonts + "segoeuib.ttf")) {
			hud_font = AddFontFile(fonts + "segoeuib.ttf", ImFontConfig());
		}
		// (ds-pc-port41) Consolas Bold for the PC port's Metricas panel (metricas.ps1's face); found by name there.
		if (exists(fonts + "consolab.ttf")) {
			(void)AddFontFile(fonts + "consolab.ttf", ImFontConfig());
		}
		// (souls-ui) The soulslike overlays' faces, added here at start (never while playing): Cinzel (OFL,
		// LICENSES/Cinzel-OFL.txt) from the exe's resources for the titles and banners ("Cinzel": the port's
		// FindFont("Cinzel") finds it, so its Cinzel() no longer adds one in the middle of a game), and Windows' own
		// Palatino Linotype Bold (else Georgia Bold) for names and text. Rasterized at each size drawn (ImGui 1.92).
		if (HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(3), MAKEINTRESOURCEW(10)); res != nullptr) {
			if (HGLOBAL mem = LoadResource(nullptr, res); mem != nullptr) {
				void*       data = LockResource(mem);
				const DWORD size = SizeofResource(nullptr, res);
				if (data != nullptr && size > 0) {
					ImFontConfig cfg;
					cfg.FontDataOwnedByAtlas = false; // (the resource stays mapped for the process' life)
					cfg.OversampleH = cfg.OversampleV = 1;
					cfg.PixelSnapH                    = true;
					cfg.RasterizerMultiply            = 1.08f;
					std::snprintf(cfg.Name, sizeof(cfg.Name), "%s", "Cinzel");
					display_font = io.Fonts->AddFontFromMemoryTTF(data, static_cast<int>(size), 32.0f, &cfg);
				}
			}
		}
		for (const char* face: {"palab.ttf", "georgiab.ttf"}) {
			if (!exists(fonts + face)) continue;
			ImFontConfig cfg;
			cfg.RasterizerMultiply = 1.1f;
			serif_font             = AddFontFile(fonts + face, cfg);
			if (serif_font != nullptr) break;
		}
		// The dialogs draw the game's own texts (save names and their detail, messages), which are not
		// ASCII: the system's CJK face where Windows has one, with the ranges those texts use. Plain
		// "?" for every character is what the default font, which only holds ASCII, drew before.
		for (const char* face: {"msyh.ttc", "msyhbd.ttc", "simhei.ttf", "simsun.ttc"}) {
			if (!exists(fonts + face)) {
				continue;
			}
			dialog_font = AddFontFile(fonts + face, ImFontConfig(), io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
			if (dialog_font != nullptr) {
				break;
			}
		}
#endif
		ImGui::StyleColorsDark();
		auto& style          = ImGui::GetStyle();
		style.WindowRounding = 10.0f;
		style.FrameRounding  = 6.0f;
		style.ItemSpacing    = {8.0f, 8.0f};
	}

	// (up1120, upstream 5b2af6f) A font file at 32 px, read in place (MappedFontFile, kept until the context is
	// destroyed), else read whole as AddFontFromFileTTF does; named after the file as AddFontFromFileTTF names it.
	ImFont* AddFontFile(const std::string& path, ImFontConfig config, const ImWchar* ranges = nullptr) {
		auto& io = ImGui::GetIO();
		if (config.Name[0] == '\0') {
			const size_t slash = path.find_last_of("/\\");
			std::snprintf(config.Name, sizeof(config.Name), "%s",
			              path.c_str() + (slash == std::string::npos ? 0 : slash + 1));
		}
		auto file = std::make_unique<MappedFontFile>(path);
		if (file->Data() == nullptr) {
			return io.Fonts->AddFontFromFileTTF(path.c_str(), 32.0f, &config, ranges);
		}
		config.FontDataOwnedByAtlas = false;
		ImFont* font = io.Fonts->AddFontFromMemoryTTF(file->Data(), file->Size(), 32.0f, &config, ranges);
		if (font != nullptr) {
			font_files.push_back(std::move(file));
		}
		return font;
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
		if (IsHdrSwapchainFormat(format)) {
			// An HDR10 swapchain: the panels' sRGB colors are drawn as PQ.
			info.CustomShaderFragCreateInfo.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
			info.CustomShaderFragCreateInfo.codeSize = sizeof(GPU_IMGUI_HDR_SPV);
			info.CustomShaderFragCreateInfo.pCode    = GPU_IMGUI_HDR_SPV;
		}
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
					if (session.kind == OverlayKind::SaveList && down && event.id == SDL_CONTROLLER_BUTTON_B) {
						SaveDialog::HostCancel(session.generation);
					}
					if (session.kind == OverlayKind::Ime && down) {
						if (event.id == SDL_CONTROLLER_BUTTON_B) {
							Ime::HostCancel(session.generation);
						} else if (event.id == SDL_CONTROLLER_BUTTON_Y) {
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
					if (event.id == SDL_CONTROLLER_AXIS_LEFTX) {
						io.AddKeyAnalogEvent(ImGuiKey_GamepadLStickLeft, value < -0.25f,
						                     std::max(-value, 0.0f));
						io.AddKeyAnalogEvent(ImGuiKey_GamepadLStickRight, value > 0.25f,
						                     std::max(value, 0.0f));
					} else if (event.id == SDL_CONTROLLER_AXIS_LEFTY) {
						io.AddKeyAnalogEvent(ImGuiKey_GamepadLStickUp, value < -0.25f,
						                     std::max(-value, 0.0f));
						io.AddKeyAnalogEvent(ImGuiKey_GamepadLStickDown, value > 0.25f,
						                     std::max(value, 0.0f));
					} else if (event.id == SDL_CONTROLLER_AXIS_RIGHTX) {
						right_stick.x = std::abs(value) > 0.2f ? value : 0.0f;
					} else if (event.id == SDL_CONTROLLER_AXIS_RIGHTY) {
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

	void DrawError(const ErrorDialog::HostSnapshot& snapshot, vk::Extent2D extent) {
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
		ImGui::PushFont(dialog_font, 20.0f * scale);
		constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		                                   ImGuiWindowFlags_NoSavedSettings |
		                                   ImGuiWindowFlags_AlwaysAutoResize;
		ImGui::Begin("##SystemError", nullptr, flags);
		ImGui::TextUnformatted("Error");
		ImGui::Separator();
		const auto error_code = static_cast<uint32_t>(snapshot.error_code);
		ImGui::TextWrapped("%s", error_code == 0x80550006u
		                             ? "You are not signed in to PlayStation Network."
		                             : "An error has occurred.");
		ImGui::TextDisabled("Error code: 0x%08X", error_code);
		const float button_width = std::min(140.0f * scale, ImGui::GetContentRegionAvail().x);
		ImGui::SetCursorPosX((ImGui::GetWindowSize().x - button_width) * 0.5f);
		const bool accepted = ImGui::Button("OK", {button_width, 44.0f * scale});
		if (focus_pending) {
			ImGui::SetItemDefaultFocus();
			focus_pending = false;
		}
		ImGui::End();
		ImGui::PopFont();
		ImGui::PopStyleVar(2);
		if (accepted) {
			ErrorDialog::HostAccept(snapshot.generation);
		}
	}

	// The system's save data list (a game's Load Game): one button per save, the game's texts for it and its date.
	void DrawSaveList(const SaveDialog::HostSnapshot& snapshot, vk::Extent2D extent) {
		const ImVec2 display(static_cast<float>(extent.width), static_cast<float>(extent.height));
		const float  scale = std::max(std::min(display.x / 1280.0f, display.y / 720.0f), 0.5f);
		ImGui::GetBackgroundDrawList()->AddRectFilled({0.0f, 0.0f}, display, IM_COL32(0, 0, 0, 160));
		ImGui::SetNextWindowPos({display.x * 0.5f, display.y * 0.5f}, ImGuiCond_Always, {0.5f, 0.5f});
		ImGui::SetNextWindowSize({std::max(std::min(720.0f * scale, display.x - 32.0f), 1.0f), 0.0f}, ImGuiCond_Always);
		if (focus_pending) {
			ImGui::SetNextWindowFocus();
		}
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {24.0f * scale, 20.0f * scale});
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {12.0f * scale, 10.0f * scale});
		ImGui::PushFont(dialog_font, 20.0f * scale);
		constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize;
		ImGui::Begin("##SaveDataList", nullptr, flags);
		ImGui::TextUnformatted(snapshot.disp_type == 3 ? "Delete" : (snapshot.disp_type == 1 ? "Save" : "Load"));
		ImGui::Separator();
		ImGui::BeginChild("##Saves", {0.0f, std::min(display.y * 0.6f, 96.0f * scale * static_cast<float>(snapshot.entries.size()))});
		std::optional<size_t> chosen;
		ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, {0.0f, 0.5f});
		for (size_t i = 0; i < snapshot.entries.size(); i++) {
			const auto& entry = snapshot.entries[i];
			std::string label = entry.title;
			if (!entry.detail.empty()) label += "\n" + entry.detail;
			if (!entry.date.empty()) label += "\n" + entry.date;
			label += "##" + entry.dir_name;
			if (ImGui::Button(label.c_str(), {ImGui::GetContentRegionAvail().x, 0.0f})) chosen = i;
			if (focus_pending && i == snapshot.focus) {
				ImGui::SetItemDefaultFocus();
				ImGui::SetKeyboardFocusHere(-1);
			}
		}
		ImGui::PopStyleVar();
		ImGui::EndChild();
		const float button_width = std::min(140.0f * scale, ImGui::GetContentRegionAvail().x);
		ImGui::SetCursorPosX((ImGui::GetWindowSize().x - button_width) * 0.5f);
		const bool canceled = ImGui::Button("Cancel", {button_width, 40.0f * scale});
		ImGui::TextDisabled("Cross / Enter: choose    Circle / Escape: back    Up / Down (W / S): move");
		focus_pending = false;
		ImGui::End();
		ImGui::PopFont();
		ImGui::PopStyleVar(2);
		if (chosen) {
			SaveDialog::HostSelect(snapshot.generation, *chosen);
		} else if (canceled) {
			SaveDialog::HostCancel(snapshot.generation);
		}
	}

	// KYTY_FPS_HUD: the frame-time graph (the frames green, hitches red; the render thread's busy part of each
	// orange; lines at 60 and 30 fps) and the detailed panel's rows with the processor's cores as bars.
	void DrawPerf(const SystemOverlayPerf& perf, float unit) {
		const ImU32 green = IM_COL32(118, 186, 0, 255), red = IM_COL32(235, 64, 52, 255),
		            orange = IM_COL32(255, 160, 40, 110), grid = IM_COL32(255, 255, 255, 60),
		            dim = IM_COL32(255, 255, 255, 150);
		auto*       draw  = ImGui::GetWindowDrawList();
		const float width = 420.0f * unit;
		if (!perf.frame_ms.empty()) {
			const float height = 100.0f * unit;
			ImGui::Dummy({0.0f, 8.0f * unit});
			ImGui::PushFont(hud_font, 16.0f * unit);
			ImGui::TextColored({1.0f, 1.0f, 1.0f, 0.75f}, "%s", perf.graph_note.c_str());
			ImGui::PopFont();
			ImGui::Dummy({0.0f, 3.0f * unit});
			const ImVec2 origin = ImGui::GetCursorScreenPos();
			ImGui::Dummy({width, height});
			draw->AddRectFilled(origin, {origin.x + width, origin.y + height}, IM_COL32(0, 0, 0, 110), 4.0f * unit);
			// 0 to 40 ms (longer frames reach the top): the 60 fps line 42% of the way up, the 30 fps one 83%.
			constexpr float top = 40.0f;
			const auto      y   = [&](float ms) { return origin.y + height - std::min(ms / top, 1.0f) * height; };
			const auto  n = perf.frame_ms.size();
			const auto  x = [&](size_t i) {
                return origin.x + (n > 1 ? width * static_cast<float>(i) / static_cast<float>(n - 1) : 0.0f);
			};
			const float step = n > 1 ? width / static_cast<float>(n - 1) : width;
			for (size_t i = 0; i < perf.busy_ms.size() && i < n; ++i)
				draw->AddRectFilled({x(i) - step * 0.5f, y(perf.busy_ms[i])}, {x(i) + step * 0.5f, origin.y + height}, orange);
			ImGui::PushFont(hud_font, 13.0f * unit);
			for (const auto& [ms, label]: {std::pair {1000.0f / 60.0f, "60"}, std::pair {1000.0f / 30.0f, "30"}}) {
				if (ms >= top) continue;
				draw->AddLine({origin.x, y(ms)}, {origin.x + width, y(ms)}, grid, 1.0f * unit);
				draw->AddText({origin.x + 4.0f * unit, y(ms) - 15.0f * unit}, dim, label);
			}
			ImGui::PopFont();
			for (size_t i = 1; i < n; ++i) {
				// (A frame half again as long as the one before it, and over 20 ms: a hitch.)
				const bool hitch = perf.frame_ms[i] > 20.0f && perf.frame_ms[i] > perf.frame_ms[i - 1] * 1.5f;
				draw->AddLine({x(i - 1), y(perf.frame_ms[i - 1])}, {x(i), y(perf.frame_ms[i])}, hitch ? red : green,
				              (hitch ? 2.0f : 1.5f) * unit);
			}
		}
		if (perf.rows.empty()) return;
		ImGui::Dummy({0.0f, 8.0f * unit});
		ImGui::PushFont(hud_font, 17.0f * unit);
		const float value_x = 64.0f * unit;
		for (const auto& row: perf.rows) {
			const float left = ImGui::GetCursorPosX();
			ImGui::TextColored({0.62f, 0.78f, 1.0f, 1.0f}, "%s", row.label.c_str());
			ImGui::SameLine(left + value_x);
			ImGui::TextUnformatted(row.value.c_str());
			if (row.label == "CPU" && !perf.core_load.empty()) {
				// The cores as bars, a hybrid processor's performance cores brighter.
				const float  bar_height = 26.0f * unit, gap = 2.0f * unit;
				const auto   count      = static_cast<float>(perf.core_load.size());
				const float  bar_width  = std::min(14.0f * unit, (width - value_x - gap * (count - 1.0f)) / count);
				ImGui::SetCursorPosX(left + value_x);
				const ImVec2 origin = ImGui::GetCursorScreenPos();
				ImGui::Dummy({count * (bar_width + gap), bar_height + 4.0f * unit});
				for (size_t i = 0; i < perf.core_load.size(); ++i) {
					const bool  fast = i < perf.core_fast.size() && perf.core_fast[i] != 0;
					const float x0   = origin.x + static_cast<float>(i) * (bar_width + gap);
					draw->AddRectFilled({x0, origin.y}, {x0 + bar_width, origin.y + bar_height}, IM_COL32(255, 255, 255, 40));
					draw->AddRectFilled({x0, origin.y + bar_height * (1.0f - std::clamp(perf.core_load[i], 0.0f, 1.0f))},
					                    {x0 + bar_width, origin.y + bar_height},
					                    fast ? IM_COL32(110, 170, 255, 255) : IM_COL32(60, 200, 190, 255));
				}
				if (!perf.core_note.empty()) {
					ImGui::SetCursorPosX(left + value_x);
					ImGui::PushFont(hud_font, 15.0f * unit);
					ImGui::TextColored({1.0f, 1.0f, 1.0f, 0.75f}, "%s", perf.core_note.c_str());
					ImGui::PopFont();
				}
			}
		}
		ImGui::PopFont();
	}

	// (souls-ui) The trophy, soulslike. First the banner across the screen (above its middle), as the games' "DEMON VANQUISHED":
	// a dark band fading in (soft at its four edges), TROFEO OBTENIDO in Cinzel capitals in the grade's metal (top light
	// to deep metal), a soft glow and a brief flash, the letter spacing opening slowly, a gold rule with rhombi growing
	// from the centre, the trophy's name under it, a faint light sweeping across and a few embers rising; it fades out.
	// Then the card at the top right (where the PS5's goes): dark stone, a bone hairline and a gold one inside, rhombi in
	// the corners, the icon in a frame of the grade's metal, a light running once along its top and bottom edges, the
	// grade and "Trofeo obtenido" in Cinzel, the name and the description in Palatino. All by real time (t: steady
	// clock), fixed font sizes (nothing re-rasterized while it moves), draw lists only. The save sync's short toasts
	// (< 4 s): the card alone. Returns the area drawn this frame (x0, y0, x1, y1), for frame generation's static rect.
	static uint32_t NextCodepoint(const char*& p) {
		const auto c = static_cast<unsigned char>(*p);
		const int  n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
		uint32_t   v = n == 1 ? c : n == 2 ? (c & 0x1fu) : n == 3 ? (c & 0x0fu) : (c & 0x07u);
		for (int i = 1; i < n && p[i] != 0; i++) v = (v << 6u) | (static_cast<unsigned char>(p[i]) & 0x3fu);
		for (int i = 0; i < n && *p != 0; i++) p++;
		return v;
	}
	static std::string UpperLatin(const std::string& s) { // ASCII and Latin-1 letters (á -> Á)
		std::string o;
		for (size_t i = 0; i < s.size(); i++) {
			const auto c = static_cast<unsigned char>(s[i]);
			if (c >= 'a' && c <= 'z') o += static_cast<char>(c - 32);
			else if (c == 0xC3 && i + 1 < s.size() && static_cast<unsigned char>(s[i + 1]) >= 0xA0 && static_cast<unsigned char>(s[i + 1]) <= 0xBE &&
			         static_cast<unsigned char>(s[i + 1]) != 0xB7)
				o += static_cast<char>(0xC3), o += static_cast<char>(static_cast<unsigned char>(s[++i]) - 0x20);
			else o += static_cast<char>(c);
		}
		return o;
	}
	// Text letter by letter with extra spacing (whole pixels); dl == nullptr: only measured.
	static float Tracked(ImDrawList* dl, ImFont* f, float size, ImVec2 at, ImU32 col, const std::string& t, float tracking) {
		float x = std::round(at.x);
		for (const char* p = t.c_str(); *p != 0;) {
			const char* q = p;
			(void)NextCodepoint(q);
			if (dl != nullptr) dl->AddText(f, size, {x, std::round(at.y)}, col, p, q);
			x += f->CalcTextSizeA(size, FLT_MAX, 0.0f, p, q).x + tracking;
			p = q;
		}
		return x - std::round(at.x) - tracking;
	}
	static ImU32 Rgba(const int* c, float a) {
		return IM_COL32(c[0], c[1], c[2], static_cast<int>(255.0f * std::clamp(a, 0.0f, 1.0f) + 0.5f));
	}
	static float Smooth(float e0, float e1, float x) {
		const float k = std::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
		return k * k * (3.0f - 2.0f * k);
	}
	// A rhombus (filled or outlined).
	static void Rhomb(ImDrawList* dl, ImVec2 c, float r, ImU32 col, bool filled = true) {
		const ImVec2 p[4] = {{c.x, c.y - r}, {c.x + r, c.y}, {c.x, c.y + r}, {c.x - r, c.y}};
		if (filled) dl->AddConvexPolyFilled(p, 4, col);
		else dl->AddPolyline(p, 4, col, ImDrawFlags_Closed, 1.0f);
	}
	// A thin gold rule fading out at both ends, a rhombus in the middle and two small ones beside it.
	static void Rule(ImDrawList* dl, float x0, float x1, float y, float alpha, float unit) {
		static const int gold[3] = {170, 146, 98}, hi[3] = {222, 198, 142};
		if (x1 - x0 < 4.0f) return;
		y             = std::round(y) + 0.5f;
		const float c = std::round((x0 + x1) * 0.5f), t = std::max(1.0f, std::round(unit)), g = std::min(18.0f * unit, (x1 - x0) * 0.3f);
		dl->AddRectFilledMultiColor({x0, y - t * 0.5f}, {c - g, y + t * 0.5f}, Rgba(gold, 0), Rgba(gold, alpha * 0.85f), Rgba(gold, alpha * 0.85f), Rgba(gold, 0));
		dl->AddRectFilledMultiColor({c + g, y - t * 0.5f}, {x1, y + t * 0.5f}, Rgba(gold, alpha * 0.85f), Rgba(gold, 0), Rgba(gold, 0), Rgba(gold, alpha * 0.85f));
		Rhomb(dl, {c, y}, 6.0f * unit, Rgba(hi, alpha));
		Rhomb(dl, {c, y}, 10.0f * unit, Rgba(gold, alpha * 0.7f), false);
		Rhomb(dl, {c - g + 3.0f * unit, y}, 2.5f * unit, Rgba(gold, alpha));
		Rhomb(dl, {c + g - 3.0f * unit, y}, 2.5f * unit, Rgba(gold, alpha));
	}

	ImVec4 DrawTrophy(const Libs::Trophy::Toast& toast, float t, const vk::Rect2D& region, float unit) {
		// The grade's metal: light (top of the letters) and deep (bottom). 1 platinum, 2 gold, 3 silver, 4 bronze.
		static const int kLight[5][3] = {{236, 226, 206}, {236, 244, 255}, {255, 236, 178}, {244, 246, 250}, {246, 206, 166}};
		static const int kDeep[5][3]  = {{170, 146, 98}, {150, 172, 204}, {196, 146, 64}, {150, 154, 164}, {158, 94, 52}};
		static const int kBone[3] = {226, 219, 202}, kBoneDim[3] = {150, 145, 133}, kGold[3] = {170, 146, 98}, kGoldHi[3] = {222, 198, 142};
		const int        g        = toast.grade >= 1 && toast.grade <= 4 ? toast.grade : 0;
		// (The names in Japanese, Chinese, Korean: the CJK face; Greek / Cyrillic: Palatino; Latin: Cinzel + Palatino.)
		bool wide = false, cjk = false;
		for (const std::string* str: {&toast.name, &toast.label, &toast.detail, &toast.grade_text})
			for (const char* p = str->c_str(); *p != 0;) {
				const uint32_t cp = NextCodepoint(p);
				wide              = wide || (cp >= 0x250 && cp < 0x2000) || cp >= 0x2E80;
				cjk               = cjk || cp >= 0x2E80;
			}
		ImFont* base  = hud_font != nullptr ? hud_font : ImGui::GetFont();
		ImFont* text  = cjk && dialog_font != nullptr ? dialog_font : serif_font != nullptr ? serif_font : base;
		ImFont* title = !wide && display_font != nullptr ? display_font : text;
		auto*   draw  = ImGui::GetForegroundDrawList();
		const float rx = static_cast<float>(region.offset.x), ry = static_cast<float>(region.offset.y);
		const float W = static_cast<float>(region.extent.width), H = static_cast<float>(region.extent.height);
		ImVec4      out {0, 0, 0, 0};
		const auto  add = [&](float x0, float y0, float x1, float y1) {
            if (out.z <= out.x) out = {x0, y0, x1, y1};
            else out = {std::min(out.x, x0), std::min(out.y, y0), std::max(out.z, x1), std::max(out.w, y1)};
		};
		const bool  banner    = toast.seconds >= 4.0f;
		const float kBanner   = 3.3f;
		const float card_from = banner ? kBanner - 0.45f : 0.0f;

		// ---- The banner.
		if (banner && t < kBanner) {
			const float a  = Smooth(0.0f, 0.7f, t) * (1.0f - Smooth(kBanner - 0.9f, kBanner, t));
			// (Above the middle: the game's own "DEMONIO DERROTADO" / "HAS MUERTO" band, often at the same moment, is at the middle.)
			const float cx = std::round(rx + W * 0.5f), cy = std::round(ry + H * 0.30f);
			const std::string label = wide ? toast.label : UpperLatin(toast.label);
			const float       ts    = std::round(58.0f * unit), ns = std::round(27.0f * unit);
			const float       open  = 1.0f - std::pow(1.0f - std::clamp(t / kBanner, 0.0f, 1.0f), 2.0f);
			const float       tr    = std::round(ts * (wide ? 0.02f : 0.10f + 0.07f * open));
			const float       tw    = Tracked(nullptr, title, ts, {0, 0}, 0, label, tr);
			const float       bw    = std::min(W, std::max(tw, 520.0f * unit) + 520.0f * unit), bh = std::round(86.0f * unit);
			const float       bx0 = cx - bw * 0.5f, bx1 = cx + bw * 0.5f, fade = bw * 0.28f;
			// The band: black, soft at the top and bottom and at both ends.
			const ImU32 k0 = IM_COL32(0, 0, 0, 0), k1 = IM_COL32(0, 0, 0, static_cast<int>(165 * a));
			for (int half = 0; half < 2; half++) {
				const float y0 = half == 0 ? cy - bh : cy, y1 = half == 0 ? cy : cy + bh;
				const ImU32 top = half == 0 ? k0 : k1, bot = half == 0 ? k1 : k0;
				draw->AddRectFilledMultiColor({bx0, y0}, {bx0 + fade, y1}, k0, half == 0 ? k0 : k1, half == 0 ? k1 : k0, k0);
				draw->AddRectFilledMultiColor({bx0 + fade, y0}, {bx1 - fade, y1}, top, top, bot, bot);
				draw->AddRectFilledMultiColor({bx1 - fade, y0}, {bx1, y1}, half == 0 ? k0 : k1, k0, k0, half == 0 ? k1 : k0);
			}
			// A faint light sweeping across the band once.
			if (const float p = std::clamp((t - 0.35f) / 1.6f, 0.0f, 1.0f); p > 0.0f && p < 1.0f) {
				const float x = cx - tw * 0.7f + p * tw * 1.4f, sw = 70.0f * unit, sl = sw * 0.6f, k = a * std::sin(p * 3.14159f) * 0.10f;
				const float y0 = cy - bh * 0.7f, y1 = cy + bh * 0.7f;
				draw->AddQuadFilled({x - sw, y0}, {x, y0}, {x - sl, y1}, {x - sw - sl, y1}, Rgba(kGoldHi, k * 0.5f));
				draw->AddQuadFilled({x, y0}, {x + sw, y0}, {x + sw - sl, y1}, {x - sl, y1}, Rgba(kGoldHi, k));
			}
			// Embers rising through the band (a fixed cycle per ember: no state).
			for (int i = 0; i < 26; i++) {
				const uint32_t hsh = static_cast<uint32_t>(i + 1) * 2654435761u;
				const float    r0 = static_cast<float>(hsh & 0xffffu) / 65535.0f, r1 = static_cast<float>(hsh >> 16u) / 65535.0f;
				const float    ph = std::fmod(r1 + t * (0.18f + 0.22f * r0), 1.0f);
				const float    ex = bx0 + fade * 0.5f + (bw - fade) * r0 + std::sin(t * (0.6f + r1) + static_cast<float>(i)) * 14.0f * unit;
				const float    ey = cy + bh * (1.0f - ph * 2.2f);
				const float    k  = a * std::sin(ph * 3.14159f) * (0.55f + 0.45f * std::sin(t * (6.0f + 4.0f * r1) + static_cast<float>(i)));
				const float    er = (0.9f + 1.4f * r1) * unit;
				const bool     soul = (i % 3) == 0;
				const ImU32    hue  = soul ? IM_COL32(196, 216, 255, static_cast<int>(40 * k)) : IM_COL32(255, 172, 92, static_cast<int>(40 * k));
				draw->AddCircleFilled({ex, ey}, er * 3.2f, hue, 10);
				draw->AddCircleFilled({ex, ey}, er, soul ? IM_COL32(220, 232, 255, static_cast<int>(230 * k)) : IM_COL32(255, 236, 200, static_cast<int>(230 * k)), 8);
			}
			// The title: dark halo, the metal's glow, then the letters shaded light -> deep, a brief flash at the start.
			const float  tx = std::round(cx - tw * 0.5f), ty = std::round(cy - ts * 0.78f);
			const float  flash = std::exp(-t * 3.5f) * Smooth(0.0f, 0.25f, t);
			for (int d = 0; d < 8; d++) {
				const float an = static_cast<float>(d) * 0.785398f;
				Tracked(draw, title, ts, {tx + std::cos(an) * 5.0f * unit, ty + std::sin(an) * 5.0f * unit}, Rgba(kDeep[g], a * (0.06f + 0.10f * flash)), label, tr);
			}
			Tracked(draw, title, ts, {tx + 2.0f * unit, ty + 3.0f * unit}, IM_COL32(0, 0, 0, static_cast<int>(200 * a)), label, tr);
			const int v0 = draw->VtxBuffer.Size;
			Tracked(draw, title, ts, {tx, ty}, IM_COL32(255, 255, 255, static_cast<int>(255 * a)), label, tr);
			ImGui::ShadeVertsLinearColorGradientKeepAlpha(draw, v0, draw->VtxBuffer.Size, {tx, ty + ts * 0.15f}, {tx, ty + ts * 1.0f}, Rgba(kLight[g], 1.0f),
			                                              Rgba(kDeep[g], 1.0f));
			if (flash > 0.02f) Tracked(draw, title, ts, {tx, ty}, IM_COL32(255, 250, 235, static_cast<int>(120 * a * flash)), label, tr);
			// The rule, growing from the centre, and the trophy's name under it.
			const float grow = 1.0f - std::pow(1.0f - std::clamp((t - 0.15f) / 0.9f, 0.0f, 1.0f), 3.0f);
			const float half = (tw * 0.5f + 90.0f * unit) * grow, ly = cy + ts * 0.42f;
			Rule(draw, cx - half, cx + half, ly, a, unit);
			const float  wrap = std::min(W * 0.8f, 1100.0f * unit);
			const ImVec2 nsz  = text->CalcTextSizeA(ns, FLT_MAX, wrap, toast.name.c_str());
			const float  na   = a * Smooth(0.35f, 0.9f, t);
			const ImVec2 np {std::round(cx - nsz.x * 0.5f), std::round(ly + 14.0f * unit)};
			draw->AddText(text, ns, {np.x + 2.0f, np.y + 2.0f}, IM_COL32(0, 0, 0, static_cast<int>(210 * na)), toast.name.c_str(), nullptr, wrap);
			draw->AddText(text, ns, np, Rgba(kBone, na), toast.name.c_str(), nullptr, wrap);
			add(bx0, cy - bh * 1.3f, bx1, cy + bh);
		}

		// ---- The card, top right.
		const float tc = t - card_from;
		if (tc < 0.0f) return out;
		const float span = toast.seconds - card_from;
		const float pin = std::clamp(tc / 0.5f, 0.0f, 1.0f), pout = std::clamp((tc - (span - 0.5f)) / 0.5f, 0.0f, 1.0f);
		const float q = 1.0f - pin, ein = 1.0f - q * q * q * q * q, eout = pout * pout * pout;
		const float alpha = std::min(1.0f, pin * 1.8f) * (1.0f - eout);
		if (alpha <= 0.0f) return out;
		const float big = std::round(24.0f * unit), small = std::round(15.0f * unit), desc = std::round(17.0f * unit);
		const float icon = std::round(64.0f * unit), pad = std::round(14.0f * unit);
		const std::string top = wide ? (toast.grade_text.empty() ? toast.label : toast.grade_text + "  \xc2\xb7  " + toast.label)
		                             : UpperLatin(toast.grade_text.empty() ? toast.label : toast.grade_text + "  \xc2\xb7  " + toast.label);
		const float top_tr = wide ? 0.0f : std::round(small * 0.14f);
		const float text_w = std::max(text->CalcTextSizeA(big, FLT_MAX, 0.0f, toast.name.c_str()).x, Tracked(nullptr, title, small, {0, 0}, 0, top, top_tr));
		const float detail_w = std::min(text->CalcTextSizeA(desc, FLT_MAX, 0.0f, toast.detail.c_str()).x, 520.0f * unit);
		const float w = std::min(pad * 3.0f + icon + std::max(text_w, detail_w) + 16.0f * unit, W * 0.45f);
		const float h = icon + pad * 2.0f + (toast.detail.empty() ? 0.0f : desc + 6.0f * unit);
		const float margin = 28.0f * unit;
		const float x1_end = rx + W - margin;
		const float travel = w + margin + 24.0f * unit;
		const float x1 = std::round(x1_end + (1.0f - ein) * travel * 0.55f + eout * travel), x0 = x1 - std::round(w);
		const float y0 = std::round(ry + 20.0f * unit), y1 = y0 + std::round(h);
		const float th = std::max(1.0f, std::round(unit));
		// A soft shadow, then the stone (semi-transparent ink), the bone hairline and the gold one inside, rhombi.
		for (int k = 5; k >= 1; k--) {
			const float e = static_cast<float>(k) * 3.0f * unit;
			draw->AddRectFilled({x0 - e, y0 - e + 5.0f * unit}, {x1 + e, y1 + e + 5.0f * unit}, IM_COL32(0, 0, 0, static_cast<int>(18 * alpha)), e);
		}
		draw->AddRectFilledMultiColor({x0, y0}, {x1, y1}, IM_COL32(24, 26, 33, static_cast<int>(228 * alpha)), IM_COL32(24, 26, 33, static_cast<int>(228 * alpha)),
		                              IM_COL32(8, 9, 12, static_cast<int>(238 * alpha)), IM_COL32(8, 9, 12, static_cast<int>(238 * alpha)));
		draw->AddRectFilledMultiColor({x0, y0}, {x1, y0 + h * 0.5f}, Rgba(kDeep[g], alpha * 0.10f), Rgba(kDeep[g], alpha * 0.10f), Rgba(kDeep[g], 0), Rgba(kDeep[g], 0));
		draw->AddRect({x0, y0}, {x1, y1}, Rgba(kBoneDim, alpha * 0.60f), 0, 0, th);
		draw->AddRect({x0 + 4 * th, y0 + 4 * th}, {x1 - 4 * th, y1 - 4 * th}, Rgba(kGold, alpha * 0.40f), 0, 0, th);
		for (int k = 0; k < 4; k++) Rhomb(draw, {k & 1 ? x1 : x0, k & 2 ? y1 : y0}, 5.0f * unit, Rgba(kGoldHi, alpha * 0.95f));
		// The light running once along the top edge (left -> right) and the bottom one (right -> left).
		if (const float p = std::clamp((tc - 0.25f) / 1.1f, 0.0f, 1.0f); p > 0.0f && p < 1.0f) {
			const float k = alpha * std::sin(p * 3.14159f), len = 90.0f * unit;
			for (int e = 0; e < 2; e++) {
				const float yy = e == 0 ? y0 : y1, xc = e == 0 ? x0 + (x1 - x0) * p : x1 - (x1 - x0) * p;
				const float a0 = std::max(x0, xc - len), a1 = std::min(x1, xc + len);
				draw->AddRectFilledMultiColor({a0, yy - 2.5f * th}, {xc, yy + 2.5f * th}, Rgba(kGoldHi, 0), Rgba(kGoldHi, k * 0.25f), Rgba(kGoldHi, k * 0.25f), Rgba(kGoldHi, 0));
				draw->AddRectFilledMultiColor({xc, yy - 2.5f * th}, {a1, yy + 2.5f * th}, Rgba(kGoldHi, k * 0.25f), Rgba(kGoldHi, 0), Rgba(kGoldHi, 0), Rgba(kGoldHi, k * 0.25f));
				draw->AddRectFilledMultiColor({a0, yy - 0.5f * th}, {xc, yy + 0.5f * th}, Rgba(kLight[g], 0), Rgba(kLight[g], k), Rgba(kLight[g], k), Rgba(kLight[g], 0));
				draw->AddRectFilledMultiColor({xc, yy - 0.5f * th}, {a1, yy + 0.5f * th}, Rgba(kLight[g], k), Rgba(kLight[g], 0), Rgba(kLight[g], 0), Rgba(kLight[g], k));
			}
		}
		// The icon: the trophy's own (48x48 cells from the package), else a cup in the grade's colour; a metal frame.
		const float ix = x0 + pad + 2.0f * unit, iy = y0 + pad, is = icon;
		draw->AddRectFilled({ix - 4.0f * unit, iy - 4.0f * unit}, {ix + is + 4.0f * unit, iy + is + 4.0f * unit}, IM_COL32(6, 6, 8, static_cast<int>(230 * alpha)));
		if (!toast.icon.empty() && toast.icon_w > 0 && toast.icon_h > 0 &&
		    toast.icon.size() >= static_cast<size_t>(toast.icon_w) * static_cast<size_t>(toast.icon_h)) {
			const float cw = is / static_cast<float>(toast.icon_w), ch = is / static_cast<float>(toast.icon_h);
			for (int y = 0; y < toast.icon_h; y++) {
				for (int x = 0; x < toast.icon_w; x++) {
					const uint32_t c  = toast.icon[static_cast<size_t>(y) * toast.icon_w + x];
					const int      ca = static_cast<int>((c >> 24u) & 0xffu);
					if (ca == 0) continue;
					const ImU32 col = (c & 0x00ffffffu) | (static_cast<ImU32>(static_cast<float>(ca) * alpha) << 24u);
					const float px = ix + static_cast<float>(x) * cw, py = iy + static_cast<float>(y) * ch;
					draw->AddRectFilled({px, py}, {px + cw + 0.35f, py + ch + 0.35f}, col); // (a hair of overlap: no seams)
				}
			}
		} else {
			draw->AddRectFilled({ix, iy}, {ix + is, iy + is}, IM_COL32(20, 22, 28, static_cast<int>(255 * alpha)));
			Libs::Trophy::DrawCup(draw, ix + is * 0.1f, iy + is * 0.08f, is * 0.8f, g >= 1 ? Libs::Trophy::CupColor(g, alpha) : Rgba(kGoldHi, alpha), alpha);
		}
		draw->AddRect({ix - 2.0f * unit, iy - 2.0f * unit}, {ix + is + 2.0f * unit, iy + is + 2.0f * unit}, Rgba(kLight[g], alpha * 0.85f), 0, 0, th);
		draw->AddRect({ix - 5.0f * unit, iy - 5.0f * unit}, {ix + is + 5.0f * unit, iy + is + 5.0f * unit}, Rgba(kDeep[g], alpha * 0.70f), 0, 0, th);
		Rhomb(draw, {ix + is * 0.5f, iy - 5.0f * unit}, 3.5f * unit, Rgba(kLight[g], alpha));
		Rhomb(draw, {ix + is * 0.5f, iy + is + 5.0f * unit}, 3.5f * unit, Rgba(kLight[g], alpha));
		// The text, on whole pixels: the grade and "Trofeo obtenido" in tracked Cinzel, the name, the description.
		const float  tx = std::round(ix + is + pad + 4.0f * unit), ty = std::round(iy + 3.0f * unit);
		const ImVec4 clip {x0, y0, x1 - pad, y1};
		draw->PushClipRect({clip.x, clip.y}, {clip.z, clip.w}, true);
		Tracked(draw, title, small, {tx + 1.0f, ty + 1.0f}, IM_COL32(0, 0, 0, static_cast<int>(200 * alpha)), top, top_tr);
		Tracked(draw, title, small, {tx, ty}, Rgba(kLight[g], alpha), top, top_tr);
		const float ny = std::round(ty + small + 8.0f * unit);
		draw->AddText(text, big, {tx + 1.0f, ny + 2.0f}, IM_COL32(0, 0, 0, static_cast<int>(200 * alpha)), toast.name.c_str());
		draw->AddText(text, big, {tx, ny}, Rgba(kBone, alpha), toast.name.c_str());
		if (!toast.detail.empty()) draw->AddText(text, desc, {tx, std::round(ny + big + 8.0f * unit)}, Rgba(kBoneDim, alpha * 1.15f), toast.detail.c_str());
		draw->PopClipRect();
		add(x0 - 6.0f * unit, y0 - 6.0f * unit, x1 + 6.0f * unit, y1 + 12.0f * unit);
		return out;
	}

	// Top right of the game image, below the game's own corner icon: the frame rate (KYTY_FPS_HUD)
	// and under it the progress line.
	void DrawHud(SystemOverlayHud& hud) {
		const auto  region = hud.region;
		const float unit   = std::max(static_cast<float>(region.extent.height) / 1080.0f, 0.5f);
		if (!hud.markers.empty()) {
			// (KYTY_RTLS_DEBUG: the local lights found and the shadow projections' apexes)
			auto* draw = ImGui::GetForegroundDrawList();
			for (const auto& m: hud.markers) {
				const ImU32 color = static_cast<ImU32>(m.rgba);
				if (m.shape == 0) {
					draw->AddCircle({m.x, m.y}, m.radius, color, 0, 2.0f * unit);
					draw->AddCircleFilled({m.x, m.y}, 2.5f * unit, color);
				} else if (m.shape == 1) {
					draw->AddLine({m.x - m.radius, m.y - m.radius}, {m.x + m.radius, m.y + m.radius}, color, 2.0f * unit);
					draw->AddLine({m.x - m.radius, m.y + m.radius}, {m.x + m.radius, m.y - m.radius}, color, 2.0f * unit);
				}
				if (!m.label.empty()) {
					const ImVec2 at = m.shape == 2 ? ImVec2 {m.x, m.y} : ImVec2 {m.x + std::min(m.radius, 12.0f * unit) + 3.0f * unit, m.y - 7.0f * unit};
					const ImVec2 size = ImGui::CalcTextSize(m.label.c_str());
					draw->AddRectFilled({at.x - 2.0f, at.y - 1.0f}, {at.x + size.x + 2.0f, at.y + size.y + 1.0f}, IM_COL32(0, 0, 0, 140));
					draw->AddText(at, color, m.label.c_str());
				}
			}
		}
		const float right  = static_cast<float>(region.offset.x) + static_cast<float>(region.extent.width) - 28.0f * unit;
		float       top    = static_cast<float>(region.offset.y) + static_cast<float>(region.extent.height) * 0.10f;
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {16.0f * unit, 8.0f * unit});
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f * unit);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0.0f, 0.0f});
		constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize |
		                                   ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav |
		                                   ImGuiWindowFlags_NoFocusOnAppearing;
		ImVec2 low {right, top}, high {right, top};
		const auto panel = [&](const char* name, const auto& contents) {
			ImGui::SetNextWindowPos({right, top}, ImGuiCond_Always, {1.0f, 0.0f});
			ImGui::SetNextWindowBgAlpha(0.45f);
			ImGui::Begin(name, nullptr, flags);
			contents();
			const auto position = ImGui::GetWindowPos();
			const auto size     = ImGui::GetWindowSize();
			ImGui::End();
			low  = {std::min(low.x, position.x), std::min(low.y, position.y)};
			high = {std::max(high.x, position.x + size.x), std::max(high.y, position.y + size.y)};
			top  = position.y + size.y + 8.0f * unit;
		};
		if (!hud.title.empty()) {
			panel("##FpsHud", [&] {
				ImGui::PushFont(hud_font, 46.0f * unit);
				// (The PC port: green with NVIDIA frame generation, red with AMD's, white without.)
				const int    vendor = PortLive::g_hooks != nullptr ? PortLive::fg_vendor.load(std::memory_order_relaxed) : -1;
				const ImVec4 big    = vendor == 1 ? ImVec4 {0.46f, 0.73f, 0.0f, 1.0f}
				                      : vendor == 2 ? ImVec4 {0.93f, 0.11f, 0.14f, 1.0f}
				                      : vendor == 0 ? ImVec4 {1.0f, 1.0f, 1.0f, 1.0f}
				                                    : ImVec4 {0.46f, 0.73f, 0.0f, 1.0f};
				ImGui::TextColored(big, "%s", hud.title.c_str());
				ImGui::PopFont();
				if (!hud.detail.empty()) {
					ImGui::PushFont(hud_font, 21.0f * unit);
					ImGui::TextUnformatted(hud.detail.c_str());
					ImGui::PopFont();
				}
				// (The PC port: the frame generation mode and its multiplier now.)
				if (const char* fg = PortLive::fg_label.load(std::memory_order_relaxed); fg != nullptr) {
					const int    measured = PortLive::fg_measured.load(std::memory_order_relaxed);
					const int    now   = measured > 0 ? measured : PortLive::fg_now.load(std::memory_order_relaxed);
					const ImVec4 color = PortLive::fg_vendor.load(std::memory_order_relaxed) == 1 ? ImVec4 {0.46f, 0.73f, 0.0f, 1.0f}
					                                                                               : ImVec4 {0.93f, 0.11f, 0.14f, 1.0f};
					ImGui::PushFont(hud_font, 21.0f * unit);
					if (PortLive::fg_plain.load(std::memory_order_relaxed)) ImGui::TextColored(color, "%s", fg);
					else if (now > 1) ImGui::TextColored(color, "FG %s (%s x%d)", fg, PortLive::fg_now_word.load(std::memory_order_relaxed), now);
					else ImGui::TextColored(color, "FG %s", fg);
					ImGui::PopFont();
				}
				if (const char* gfx = PortLive::gfx_line.load(std::memory_order_relaxed); gfx != nullptr) {
					ImGui::PushFont(hud_font, 21.0f * unit);
					ImGui::TextUnformatted(gfx);
					ImGui::PopFont();
				}
				DrawPerf(hud.perf, unit);
			});
		}
		if (!hud.status.empty()) {
			panel("##StatusHud", [&] {
				ImGui::PushFont(hud_font, 21.0f * unit);
				ImGui::TextUnformatted(hud.status.c_str());
				const float width = std::max(ImGui::GetItemRectSize().x, 260.0f * unit);
				ImGui::PopFont();
				ImGui::Dummy({0.0f, 6.0f * unit});
				ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4 {0.46f, 0.73f, 0.0f, 1.0f});
				ImGui::ProgressBar(hud.status_fraction, {width, 6.0f * unit}, "");
				ImGui::PopStyleColor();
			});
		}
		if (!hud.notice.empty()) {
			panel("##NoticeHud", [&] {
				ImGui::PushFont(hud_font, 21.0f * unit);
				ImGui::TextUnformatted(hud.notice.c_str());
				ImGui::PopFont();
			});
		}
		ImGui::PopStyleVar(4);
		if (hud.trophy != nullptr) {
			const auto r = DrawTrophy(*hud.trophy, hud.trophy_seconds, region, unit);
			if (r.z > r.x) {
				if (high.x <= low.x || high.y <= low.y) {
					low = {r.x, r.y}, high = {r.z, r.w};
				} else {
					low  = {std::min(low.x, r.x), std::min(low.y, r.y)};
					high = {std::max(high.x, r.z), std::max(high.y, r.w)};
				}
			}
		}
		hud.drawn = {{static_cast<int32_t>(low.x), static_cast<int32_t>(low.y)},
		             {static_cast<uint32_t>(std::max(high.x - low.x, 0.0f)),
		              static_cast<uint32_t>(std::max(high.y - low.y, 0.0f))}};
	}

	bool PrepareFrame(vk::Extent2D frame_extent, vk::Format format, uint32_t image_count,
	                  SystemOverlayHud* hud) {
		OverlaySnapshot snapshot;
		bool            dialog = GetOverlaySnapshot(&snapshot);
		const auto*     port   = PortLive::g_hooks;
		const bool port_menu   = port != nullptr && port->draw != nullptr && port->wants_overlay != nullptr && port->wants_overlay();
		if (!dialog && hud == nullptr && !port_menu) {
			return false;
		}
		const auto prepared_session = snapshot.session;
		EnsureVulkan(format, image_count);
		if (dialog && session != snapshot.session) {
			session       = snapshot.session;
			focus_pending = true;
			shift         = (snapshot.ime.option & Ime::OPTION_NO_AUTO_CAPITALIZE) == 0;
			symbol_mode   = false;
			panel_offset  = {};
			right_stick   = {};
			auto& io      = ImGui::GetIO();
			io.ClearEventsQueue();
			io.ClearInputKeys();
			io.ClearInputMouse();
		}
		if (dialog) {
			DrainInput(snapshot.session);
		}

		auto& io       = ImGui::GetIO();
		io.DisplaySize = {static_cast<float>(frame_extent.width),
		                  static_cast<float>(frame_extent.height)};
		const auto now = std::chrono::steady_clock::now();
		io.DeltaTime   = last_frame == std::chrono::steady_clock::time_point {}
		                     ? 1.0f / 60.0f
		                     : std::clamp(std::chrono::duration<float>(now - last_frame).count(),
		                                  1.0f / 1000.0f, 0.1f);
		last_frame     = now;
		ImGui_ImplVulkan_NewFrame();
		ImGui::NewFrame();
		if (dialog && (!GetOverlaySnapshot(&snapshot) || snapshot.session != prepared_session)) {
			if (hud == nullptr && !port_menu) {
				ImGui::EndFrame();
				return false;
			}
			dialog = false;
		}
		if (dialog) {
			if (snapshot.session.kind == OverlayKind::Error) {
				DrawError(snapshot.error, frame_extent);
			} else if (snapshot.session.kind == OverlayKind::SaveList) {
				DrawSaveList(snapshot.save, frame_extent);
			} else {
				DrawIme(snapshot.ime, frame_extent);
			}
		}
		if (hud != nullptr) {
			DrawHud(*hud);
		}
		if (port_menu) {
			port->draw(static_cast<float>(frame_extent.width), static_cast<float>(frame_extent.height));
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
	ImFont*                               hud_font           = nullptr; // null: the default font
	ImFont*                               dialog_font        = nullptr; // null: the default font
	ImFont*                               display_font       = nullptr; // (souls-ui) Cinzel; null: hud_font
	ImFont*                               serif_font         = nullptr; // (souls-ui) Palatino / Georgia Bold; null: hud_font
	bool                                  vulkan_initialized = false;
	bool                                  shift              = false;
	bool                                  symbol_mode        = false;
	bool                                  focus_pending      = true;
	float                                 ui_scale           = 1.0f;
	float                                 button_height      = 42.0f;
	ImVec2                                panel_offset {};
	ImVec2                                right_stick {};
	OverlaySession                        session;
	vk::Extent2D                          extent {};
	std::chrono::steady_clock::time_point last_frame;
	// (up1120) The files AddFontFile mapped: the atlas reads them until ~Impl's DestroyContext; the members go after it.
	std::vector<std::unique_ptr<MappedFontFile>> font_files;
};

SystemOverlay::SystemOverlay(GraphicContext& graphics): m_impl(std::make_unique<Impl>(graphics)) {}

SystemOverlay::~SystemOverlay() = default;

bool SystemOverlay::PrepareFrame(vk::Extent2D extent, vk::Format format, uint32_t image_count,
                                 SystemOverlayHud* hud) {
	return m_impl->PrepareFrame(extent, format, image_count, hud);
}

void SystemOverlay::Record(vk::CommandBuffer command, vk::ImageView target) {
	m_impl->Record(command, target);
}

void SystemOverlay::ReleaseVulkan() {
	m_impl->ReleaseVulkan();
}

} // namespace Libs::Graphics
