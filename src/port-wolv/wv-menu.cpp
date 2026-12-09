// Marvel's Wolverine PC port: the launcher before the game and the in-game options menu (F1), both built from the
// same option rows (BuildTabs), so they offer exactly the same settings.
#include "common/portHooks.h"
#include "port-wolv/wv-i18n.h"
#include "port-wolv/wv-port.h"
#include "port-wolv/wv-settings.h"
#include "port-wolv/wv-style.h"

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"
#include "stb_image.h" // the implementation is window.cpp's

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <iterator>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// Frank's frame generation switch (graphics/host_gpu/renderer/fsr3FrameGen.h; declared here to keep FidelityFX's
// headers out of the port).
namespace Libs::Graphics::Fsr3::FrameGen {
bool Active();
bool Toggle();
} // namespace Libs::Graphics::Fsr3::FrameGen

namespace Port {

using I18n::T;

// ---------------------------------------------------------------------------------------------------------------------
// The option rows
// ---------------------------------------------------------------------------------------------------------------------

namespace {

struct Item {
	std::string id;
	std::string label;
	bool        enabled = true;
};

struct Row {
	const char*                             label = "";
	const char*                             tip   = "";
	std::vector<Item>                       items;      // empty: an action row
	std::function<std::string()>            get;
	std::function<void(const std::string&)> set;
	std::function<void()>                   action;     // action rows
	bool                                    enabled = true;
	const char*                             note    = ""; // why it is off (shown dimmed under the label)
};

struct Tab {
	const char*      name;
	std::vector<Row> rows;
};

std::vector<Item> Items(const Choice* c, int n) {
	std::vector<Item> v;
	for (int i = 0; i < n; i++) v.push_back({c[i].id, T(c[i].label), true});
	return v;
}

Row StrRow(const char* label, const char* tip, std::vector<Item> items, std::string* field, std::function<void()> after = {}) {
	Row r;
	r.label = label;
	r.tip   = tip;
	r.items = std::move(items);
	r.get   = [field] { return *field; };
	r.set   = [field, after](const std::string& v) {
        *field = v;
        if (after) after();
	};
	return r;
}

Row BoolRow(const char* label, const char* tip, bool* field, std::function<void()> after = {}) {
	Row r;
	r.label = label;
	r.tip   = tip;
	r.items = Items(kYesNo, kYesNoCount);
	r.get   = [field] { return std::string(*field ? "1" : "0"); };
	r.set   = [field, after](const std::string& v) {
        *field = v == "1";
        if (after) after();
	};
	return r;
}

std::vector<Tab> BuildTabs(Settings& s, const PcInfo& pc) {
	std::vector<Tab> tabs;
	auto             remode = [&s] { s.graphics_mode = ModeOf(s); };

	// Pantalla
	{
		Tab t {T("Pantalla"), {}};
		t.rows.push_back(BoolRow(T("Pantalla completa"), T("Ventana sin bordes a pantalla completa. F11 o Alt+Intro la cambian en el juego."), &s.fullscreen));
		t.rows.push_back(StrRow(T("Tamaño de la ventana"), T("El tamaño en modo ventana."), Items(kWindowSizes, kWindowSizeCount), &s.window_size));
		t.rows.push_back(StrRow(T("Sincronización vertical"), T("Sí: sin cortes de imagen, algo más de retraso. Sin límite: el menor retraso, con cortes."),
		                        Items(kPresentModes, kPresentModeCount), &s.present_mode));
		t.rows.push_back(BoolRow(T("Ocultar el cursor"), T("Oculta el cursor del ratón tras 2 segundos quieto."), &s.hide_cursor));
		tabs.push_back(std::move(t));
	}
	// Graficos
	{
		Tab               t {T("Gráficos"), {}};
		std::vector<Item> modes;
		for (int i = 0; i < kGraphicsModeCount; i++) modes.push_back({kGraphicsModes[i].id, T(kGraphicsModes[i].label), true});
		modes.push_back({"personalizado", T("Personalizado"), false});
		Row mode = StrRow(T("Modo gráfico"), T("Ultra: modo PS5 Pro con reescalador. PS5 Calidad: la PS5 normal en 4K. PC de bajos recursos: el juego cree que la tele es 1080p y va a 60 Hz."),
		                  modes, &s.graphics_mode);
		mode.set = [&s](const std::string& v) { ApplyGraphicsMode(&s, v); };
		t.rows.push_back(mode);
		t.rows.push_back(BoolRow(T("Modo PS5 Pro"), T("El juego usa su modo PS5 Pro (PSSR). Necesario para los reescaladores."), &s.pro_mode, remode));
		t.rows.push_back(StrRow(T("Resolución de salida del juego"), T("La resolución de tele que se le dice al juego."), Items(kOutputRes, kOutputResCount), &s.output_res, remode));
		t.rows.push_back(StrRow(T("Frecuencia de la consola"), T("La frecuencia vblank de la PS5 virtual."), Items(kVblank, kVblankCount), &s.vblank, remode));
		tabs.push_back(std::move(t));
	}
	// Reescalado
	{
		Tab               t {T("Reescalado"), {}};
		std::vector<Item> ups;
		for (int i = 0; i < kUpscalerCount; i++) {
			const bool ok    = UpscalerAvailable(kUpscalers[i], pc);
			std::string name = T(kUpscalers[i].label);
			if (!ok) name += std::string(" (") + T("solo NVIDIA") + ")";
			ups.push_back({kUpscalers[i].id, name, ok});
		}
		Row up     = StrRow(T("Reescalador"), T("Sustituye al PSSR del juego. Solo con el modo PS5 Pro activado."), ups, &s.upscaler);
		up.enabled = s.pro_mode;
		if (!up.enabled) up.note = T("Requiere el Modo PS5 Pro");
		t.rows.push_back(up);
		Row preset     = StrRow(T("Preset de DLSS"), T("El modelo de DLSS. Automático: el del propio DLSS."), Items(kDlssPresets, kDlssPresetCount), &s.dlss_preset);
		preset.enabled = s.pro_mode && s.upscaler == "dlss" && pc.nvidia;
		if (!pc.nvidia) preset.note = T("Solo gráficas NVIDIA");
		else if (!s.pro_mode) preset.note = T("Requiere el Modo PS5 Pro");
		else if (s.upscaler != "dlss") preset.note = T("Solo con el reescalador NVIDIA DLSS");
		t.rows.push_back(preset);
		Row sharp     = StrRow(T("Nitidez"), T("La nitidez del reescalador."), Items(kSharpness, kSharpnessCount), &s.sharpness);
		sharp.enabled = s.pro_mode && FindUpscaler(s.upscaler)->pssr_arg != nullptr;
		if (!s.pro_mode) sharp.note = T("Requiere el Modo PS5 Pro");
		else if (!sharp.enabled) sharp.note = T("Elige un reescalador");
		t.rows.push_back(sharp);
		tabs.push_back(std::move(t));
	}
	// Frame generation
	{
		Tab               t {T("Frame generation"), {}};
		std::vector<Item> techs;
		for (int i = 0; i < kFrameGenTechCount; i++) {
			const bool  ok   = FrameGenAvailable(kFrameGenTechs[i], pc);
			std::string name = T(kFrameGenTechs[i].label);
			if (!ok) name += std::string(" (") + T("solo NVIDIA") + ")";
			techs.push_back({kFrameGenTechs[i].id, name, ok});
		}
		t.rows.push_back(StrRow(T("Tecnología"), T("Genera fotogramas intermedios. En el juego, F8 la enciende y apaga."), techs, &s.framegen));
		const FrameGenTech* fg = FindFrameGen(s.framegen);
		std::vector<Item>   mults;
		for (int m = 2; m <= std::max(2, fg->max_mult); m++) mults.push_back({std::to_string(m), "x" + std::to_string(m), true});
		Row mult;
		mult.label   = T("Multiplicador");
		mult.tip     = T("Fotogramas mostrados por cada fotograma real.");
		mult.items   = mults;
		mult.get     = [&s] { return std::to_string(s.framegen_mult); };
		mult.set     = [&s](const std::string& v) { s.framegen_mult = std::atoi(v.c_str()); };
		mult.enabled = fg->backend != nullptr;
		if (!mult.enabled) mult.note = T("Elige una tecnología primero");
		t.rows.push_back(mult);
		tabs.push_back(std::move(t));
	}
	// Controles
	{
		Tab t {T("Controles"), {}};
		t.rows.push_back(StrRow(T("Vibración del mando"), T("La fuerza de la vibración."), Items(kPercent, kPercentCount), &s.vibration));
		t.rows.push_back(StrRow(T("Volumen del altavoz del mando"), T("El altavoz del DualSense."), Items(kPercent, kPercentCount), &s.pad_volume));
		tabs.push_back(std::move(t));
	}
	// Idioma
	{
		Tab               t {T("Idioma"), {}};
		std::vector<Item> langs;
		for (int i = 0; i < I18n::kMenuLanguageCount; i++) langs.push_back({I18n::kMenuLanguages[i], I18n::kMenuLanguageNames[i], true});
		Row menu = StrRow(T("Idioma del menú"), T("El idioma de este menú."), langs, &s.menu_language, [&s] { I18n::SetLanguage(s.menu_language); });
		menu.get = [&s] { return s.menu_language.empty() ? std::string(I18n::Language()) : s.menu_language; };
		t.rows.push_back(menu);
		t.rows.push_back(StrRow(T("Idioma del juego"), T("El idioma de la consola: textos y voces del juego."), Items(kGameLanguages, kGameLanguageCount), &s.game_language));
		tabs.push_back(std::move(t));
	}
	return tabs;
}

int IndexOf(const Row& r) {
	const std::string v = r.get ? r.get() : std::string();
	for (size_t i = 0; i < r.items.size(); i++)
		if (r.items[i].id == v) return static_cast<int>(i);
	return 0;
}

// The next enabled item (dir -1 / +1), wrapping.
void Step(Row& r, int dir) {
	if (r.items.empty() || !r.enabled) return;
	const int n = static_cast<int>(r.items.size());
	int       i = IndexOf(r);
	for (int k = 0; k < n; k++) {
		i = (i + dir + n) % n;
		if (r.items[i].enabled) {
			r.set(r.items[i].id);
			return;
		}
	}
}

bool IsBool(const Row& r) {
	return r.items.size() == 2 && r.items[0].id == "0" && r.items[1].id == "1";
}

// ---------------------------------------------------------------------------------------------------------------------
// The look shared by the launcher and the F1 menu: fonts, sizes by resolution, animated widgets (all draw lists)
// ---------------------------------------------------------------------------------------------------------------------

std::string WindowsFont(const char* const* names, size_t count) {
#if defined(_WIN32)
	char        dir[MAX_PATH] = {};
	const UINT  n             = GetWindowsDirectoryA(dir, MAX_PATH);
	std::string base          = n > 0 ? std::string(dir) + "\\Fonts\\" : std::string("C:\\Windows\\Fonts\\");
	for (size_t i = 0; i < count; i++) {
		std::error_code ec;
		if (std::filesystem::exists(base + names[i], ec)) return base + names[i];
	}
#endif
	(void)names;
	(void)count;
	return {};
}

namespace Ui {

using Style::Col;
using Style::EaseOut;
using Style::Mix;

struct Fonts {
	ImFont* text  = nullptr; // Segoe UI
	ImFont* semi  = nullptr; // Segoe UI Semibold: labels, buttons
	ImFont* title = nullptr; // Bahnschrift: titles
};

// ImGui 1.92 bakes every size on demand (dynamic atlas): each PushFont / AddText size is rasterized at that exact pixel
// size (and the framebuffer density), so the sizes below stay sharp at 1080p, 1440p and 4K. The base size only matters
// for code that does not pass one.
Fonts LoadFonts(ImGuiIO& io) {
	Fonts             f;
	const std::string text  = WindowsFont(Style::kFontText, std::size(Style::kFontText));
	const std::string semi  = WindowsFont(Style::kFontSemi, std::size(Style::kFontSemi));
	const std::string title = WindowsFont(Style::kFontTitle, std::size(Style::kFontTitle));
	if (!text.empty()) f.text = io.Fonts->AddFontFromFileTTF(text.c_str(), Style::kFontTextSize);
	if (!semi.empty()) f.semi = io.Fonts->AddFontFromFileTTF(semi.c_str(), Style::kFontTextSize);
	if (!title.empty()) f.title = io.Fonts->AddFontFromFileTTF(title.c_str(), Style::kFontTitleSize);
	if (f.semi == nullptr) f.semi = f.text;
	if (f.title == nullptr) f.title = f.semi;
	return f;
}

Fonts g_fonts;
float g_unit  = 1.0f;  // 1 at 1080p
float g_time  = 0.0f;  // seconds
float g_dt    = 1.0f / 60.0f;
float g_alpha = 1.0f;  // the whole screen's fade (multiplies every color)
bool  g_last_focus = false; // the last Toggle / Dropdown has the keyboard / pad focus

float U(float v) {
	return v * g_unit;
}
float Px(float v) { // a font size: whole pixels
	return std::max(8.0f, std::round(v * g_unit));
}
ImFont* F(ImFont* f) {
	return f != nullptr ? f : ImGui::GetFont();
}
ImU32 C(const ImVec4& c, float a = 1.0f) {
	return Col(c, a * g_alpha);
}
ImVec2 TextSize(ImFont* f, float size, const char* t) {
	return F(f)->CalcTextSizeA(size, FLT_MAX, 0.0f, t);
}
void Text(ImDrawList* dl, ImFont* f, float size, ImVec2 at, ImU32 col, const char* t, float wrap = 0.0f) {
	dl->AddText(F(f), size, ImVec2(std::round(at.x), std::round(at.y)), col, t, nullptr, wrap);
}
void ShadowText(ImDrawList* dl, ImFont* f, float size, ImVec2 at, const ImVec4& col, float a, const char* t) {
	const float o = std::max(1.0f, size * 0.06f);
	Text(dl, f, size, ImVec2(at.x + o, at.y + o), C(Style::kBlack, 0.85f * a), t);
	Text(dl, f, size, at, C(col, a), t);
}

// Per-widget animated values (hover, focus, open): they chase their target, frame-rate independent.
std::unordered_map<ImGuiID, float> g_anim;
float Anim(ImGuiID id, float target, float speed = 14.0f) {
	auto [it, fresh] = g_anim.try_emplace(id, target);
	float& v         = it->second;
	if (!fresh) v += (target - v) * (1.0f - std::exp(-speed * g_dt));
	if (std::abs(target - v) < 0.0005f) v = target;
	return v;
}
float Anim(const char* key, float target, float speed = 14.0f) {
	return Anim(ImGui::GetID(key), target, speed);
}

// A down chevron that turns up as `open` goes 0 -> 1.
void Chevron(ImDrawList* dl, ImVec2 c, float r, float open, ImU32 col, float thick) {
	const float a  = open * 3.14159265f;
	auto        rot = [&](float x, float y) { return ImVec2(c.x + x * std::cos(a) - y * std::sin(a), c.y + x * std::sin(a) + y * std::cos(a)); };
	dl->PathLineTo(rot(-r, -r * 0.45f));
	dl->PathLineTo(rot(0.0f, r * 0.45f));
	dl->PathLineTo(rot(r, -r * 0.45f));
	dl->PathStroke(col, 0, thick);
}

void Check(ImDrawList* dl, ImVec2 c, float r, float k, ImU32 col, float thick) {
	if (k <= 0.01f) return;
	const ImVec2 p0 {c.x - r, c.y}, p1 {c.x - r * 0.3f, c.y + r * 0.7f}, p2 {c.x + r, c.y - r * 0.75f};
	const float  k1 = Style::Clamp01(k * 2.0f), k2 = Style::Clamp01(k * 2.0f - 1.0f);
	dl->PathLineTo(p0);
	dl->PathLineTo(ImVec2(Style::Lerp(p0.x, p1.x, k1), Style::Lerp(p0.y, p1.y, k1)));
	if (k2 > 0.0f) dl->PathLineTo(ImVec2(Style::Lerp(p1.x, p2.x, k2), Style::Lerp(p1.y, p2.y, k2)));
	dl->PathStroke(col, 0, thick);
}

// ---- The launcher's widgets (mouse, keyboard and pad through ImGui's navigation) ----

// A big menu button (JUGAR / OPCIONES / SALIR): grows to the left, brightens, a claw slash is drawn over it while
// hovered or focused, a glint runs along its top edge. `enter` 0..1: its entry slide.
bool MenuButton(const char* label, ImVec2 at, ImVec2 size, bool primary, float enter, float* hot_y) {
	const float  slide = (1.0f - EaseOut(enter)) * U(70);
	const float  a     = EaseOut(enter);
	ImGui::SetCursorScreenPos(ImVec2(at.x + slide, at.y));
	const bool   clicked = ImGui::InvisibleButton(label, size);
	const bool   hot     = ImGui::IsItemHovered() || ImGui::IsItemFocused();
	const ImGuiID id     = ImGui::GetItemID();
	const float  h       = Anim(id, hot ? 1.0f : 0.0f, 12.0f);
	const float  press   = Anim(id + 1, ImGui::IsItemActive() ? 1.0f : 0.0f, 25.0f);
	if (hot && hot_y != nullptr) *hot_y = at.y + size.y * 0.5f;
	ImDrawList*  dl = ImGui::GetWindowDrawList();
	const float  grow = h * U(18);
	ImVec2       p0 {at.x + slide - grow, at.y + press * U(2)}, p1 {at.x + slide + size.x, at.y + size.y + press * U(2)};
	const float  cut = U(12);
	if (primary) {
		const ImVec4 top = Mix(Style::kAmber, ImVec4(1.0f, 0.88f, 0.35f, 1.0f), h);
		Style::ChamferFill(dl, p0, p1, cut, C(Style::kAmberDim, a));
		dl->PushClipRect(p0, p1, true);
		dl->AddRectFilledMultiColor(p0, ImVec2(p1.x, (p0.y + p1.y) * 0.5f), C(top, a), C(top, a * 0.85f), C(Style::kAmber, 0.0f), C(Style::kAmber, 0.0f));
		dl->PopClipRect();
	} else {
		Style::ChamferFill(dl, p0, p1, cut, C(Mix(ImVec4(0.06f, 0.062f, 0.07f, 0.78f), ImVec4(0.14f, 0.12f, 0.08f, 0.92f), h), a));
	}
	Style::ChamferStroke(dl, p0, p1, cut, C(Mix(Style::kSteelDark, Style::kAmber, primary ? 1.0f : h), a * (primary ? 0.9f : 0.9f)), std::max(1.0f, U(1.5f)));
	// the red edge on the left, wider when hot
	dl->AddRectFilled(ImVec2(p0.x, p0.y + cut), ImVec2(p0.x + U(4) + h * U(4), p1.y), C(Style::kRed, a));
	// the claw slash
	dl->PushClipRect(p0, p1, true);
	Style::ClawSlash(dl, ImVec2(p1.x - size.x * 0.30f, p0.y - size.y * 0.15f), ImVec2(0.55f, 1.0f), size.y * 1.35f, U(11), U(2.6f), h,
	                 C(primary ? Style::kBlack : Style::kAmber, (primary ? 0.30f : 0.55f) * a));
	dl->PopClipRect();
	if (h > 0.02f) Style::Glint(dl, ImVec2(p0.x + cut, p0.y), ImVec2(p1.x, p0.y), std::fmod(g_time * 0.7f, 1.0f), h * a, std::max(1.0f, U(1.6f)));
	// the label: Bahnschrift, tracked wide
	const float  fs = Px(primary ? 30.0f : 25.0f);
	const ImVec2 ts = TextSize(g_fonts.title, fs, label);
	const ImVec2 tp {p0.x + U(30) + h * U(6), (p0.y + p1.y) * 0.5f - ts.y * 0.5f};
	if (primary) Text(dl, g_fonts.title, fs, tp, C(Style::kBlack, a), label);
	else ShadowText(dl, g_fonts.title, fs, tp, Mix(Style::kText, Style::kAmber, h), a, label);
	return clicked;
}

// A labelled toggle (Sí / No): a steel slot whose amber knob slides; the check is drawn as it turns on.
bool Toggle(Row& r, ImVec2 at, ImVec2 size, float a) {
	const bool on = r.get && r.get() == "1";
	ImGui::SetCursorScreenPos(at);
	ImGui::BeginDisabled(!r.enabled);
	const bool clicked = ImGui::InvisibleButton("##tg", size);
	const bool hot     = r.enabled && (ImGui::IsItemHovered() || ImGui::IsItemFocused());
	g_last_focus       = ImGui::IsItemFocused();
	ImGui::EndDisabled();
	const ImGuiID id = ImGui::GetItemID();
	const float   h  = Anim(id, hot ? 1.0f : 0.0f);
	const float   k  = Anim(id + 1, on ? 1.0f : 0.0f, 16.0f);
	const float   al = a * (r.enabled ? 1.0f : 0.4f);
	ImDrawList*   dl = ImGui::GetWindowDrawList();
	const float   tw = size.y * 1.9f;
	const ImVec2  t0 {at.x + size.x - tw, at.y}, t1 {at.x + size.x, at.y + size.y};
	Style::ChamferFill(dl, t0, t1, U(6), C(Mix(ImVec4(0.09f, 0.09f, 0.10f, 1.0f), ImVec4(0.35f, 0.25f, 0.03f, 1.0f), k), al));
	Style::ChamferStroke(dl, t0, t1, U(6), C(Mix(Style::kSteelDark, Style::kAmber, std::max(h, k * 0.7f)), al), std::max(1.0f, U(1.5f)));
	const float  kn = size.y - U(8);
	const float  kx = Style::Lerp(t0.x + U(4), t1.x - U(4) - kn, EaseOut(k));
	const ImVec2 k0 {kx, t0.y + U(4)}, k1 {kx + kn, t1.y - U(4)};
	Style::ChamferFill(dl, k0, k1, U(4), C(Mix(Style::kSteel, Style::kAmber, k), al));
	Check(dl, ImVec2((k0.x + k1.x) * 0.5f, (k0.y + k1.y) * 0.5f), kn * 0.26f, k, C(Style::kBlack, al), std::max(1.5f, U(2.4f)));
	const char*  txt = T(on ? "Sí" : "No");
	const float  fs  = Px(19);
	const ImVec2 ts  = TextSize(g_fonts.semi, fs, txt);
	Text(dl, g_fonts.semi, fs, ImVec2(t0.x - U(14) - ts.x, at.y + (size.y - ts.y) * 0.5f), C(on ? Style::kAmber : Style::kTextDim, al), txt);
	if (clicked && r.enabled) {
		r.set(on ? "0" : "1");
		return true;
	}
	return false;
}

// A drop-down (every option with several values): the field shows the value and a chevron; clicking it (or Cross /
// Enter on it) unfolds the list from the field down (or up when there is no room), the highlight slides to the hovered
// value, the chosen one carries a check. Unavailable values are dimmed and cannot be picked.
bool Dropdown(Row& r, ImVec2 at, ImVec2 size, float a) {
	bool      changed = false;
	const int cur     = IndexOf(r);
	ImGui::SetCursorScreenPos(at);
	ImGui::BeginDisabled(!r.enabled);
	const bool clicked = ImGui::InvisibleButton("##dd", size);
	const bool hot     = r.enabled && (ImGui::IsItemHovered() || ImGui::IsItemFocused());
	g_last_focus       = ImGui::IsItemFocused();
	ImGui::EndDisabled();
	const ImGuiID id      = ImGui::GetItemID();
	const ImGuiID pop_id  = ImGui::GetID("##ddpop");
	static float  open_t  = 0.0f; // one list open at a time
	if (clicked && r.enabled && !r.items.empty()) {
		ImGui::OpenPopup("##ddpop");
		open_t = g_time;
	}
	const bool  open = ImGui::IsPopupOpen("##ddpop");
	const float h    = Anim(id, hot || open ? 1.0f : 0.0f);
	const float o    = Anim(pop_id, open ? 1.0f : 0.0f, 18.0f);
	const float al   = a * (r.enabled ? 1.0f : 0.4f);
	ImDrawList* dl   = ImGui::GetWindowDrawList();
	const ImVec2 p1 {at.x + size.x, at.y + size.y};
	Style::ChamferFill(dl, at, p1, U(8), C(Mix(ImVec4(0.055f, 0.057f, 0.065f, 0.95f), ImVec4(0.13f, 0.115f, 0.08f, 0.97f), h), al));
	Style::ChamferStroke(dl, at, p1, U(8), C(Mix(Style::kSteelDark, Style::kAmber, h), al), std::max(1.0f, U(1.5f)));
	dl->AddRectFilled(ImVec2(at.x, at.y + U(8)), ImVec2(at.x + U(3), p1.y), C(Mix(Style::kSteelDark, Style::kRed, h), al));
	if (h > 0.02f) Style::Glint(dl, ImVec2(at.x + U(8), p1.y), ImVec2(p1.x - U(8), p1.y), std::fmod(g_time * 0.6f, 1.0f), h * al * 0.8f, std::max(1.0f, U(1.4f)));
	const float  fs = Px(19);
	const char*  v  = r.items.empty() ? "" : r.items[cur].label.c_str();
	const ImVec2 ts = TextSize(g_fonts.semi, fs, v);
	dl->PushClipRect(at, ImVec2(p1.x - U(36), p1.y), true);
	Text(dl, g_fonts.semi, fs, ImVec2(at.x + U(16), at.y + (size.y - ts.y) * 0.5f), C(Mix(Style::kText, ImVec4(1.0f, 0.92f, 0.70f, 1.0f), h), al), v);
	dl->PopClipRect();
	Chevron(dl, ImVec2(p1.x - U(20), at.y + size.y * 0.5f), U(6), o, C(Mix(Style::kTextDim, Style::kAmber, h), al), std::max(1.5f, U(2.2f)));

	// The list
	const float ih    = U(40);
	const float full  = ih * static_cast<float>(r.items.size()) + U(12);
	const float below = ImGui::GetIO().DisplaySize.y - p1.y - U(10);
	const bool  up    = below < full && at.y - U(4) > below;
	const float t     = EaseOut((g_time - open_t) / 0.22f);
	const float hcur  = std::max(1.0f, full * t);
	ImGui::SetNextWindowPos(up ? ImVec2(at.x, at.y - U(4) - hcur) : ImVec2(at.x, p1.y + U(4)));
	ImGui::SetNextWindowSize(ImVec2(size.x, hcur));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
	ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0, 0, 0, 0));
	if (ImGui::BeginPopup("##ddpop", ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings)) {
		ImDrawList*  pdl = ImGui::GetWindowDrawList();
		const ImVec2 w0  = ImGui::GetWindowPos();
		const ImVec2 w1 {w0.x + size.x, w0.y + hcur};
		pdl->AddRectFilled(ImVec2(w0.x + U(6), w0.y + U(8)), ImVec2(w1.x + U(6), w1.y + U(8)), C(Style::kBlack, 0.45f * t)); // shadow
		Style::ChamferFill(pdl, w0, w1, U(8), C(ImVec4(0.05f, 0.052f, 0.06f, 0.98f), t));
		Style::ChamferStroke(pdl, w0, w1, U(8), C(Style::kAmberDim, t), std::max(1.0f, U(1.5f)));
		float        mark_target = -1.0f;
		const ImVec2 list0 {w0.x, up ? w1.y - full + U(6) : w0.y + U(6)};
		for (int i = 0; i < static_cast<int>(r.items.size()); i++) {
			const Item&  it = r.items[i];
			const ImVec2 i0 {list0.x + U(6), list0.y + ih * static_cast<float>(i)};
			ImGui::PushID(i);
			ImGui::SetCursorScreenPos(i0);
			ImGui::BeginDisabled(!it.enabled);
			if (ImGui::InvisibleButton("##it", ImVec2(size.x - U(12), ih)) && it.enabled) {
				r.set(it.id);
				changed = true;
				ImGui::CloseCurrentPopup();
			}
			if (i == cur && ImGui::IsWindowAppearing()) ImGui::SetItemDefaultFocus();
			const bool ih_hot = it.enabled && (ImGui::IsItemHovered() || ImGui::IsItemFocused());
			ImGui::EndDisabled();
			if (ih_hot) mark_target = i0.y;
			ImGui::PopID();
			const float ia = t * Style::Clamp01((g_time - open_t) / 0.22f * static_cast<float>(r.items.size()) - static_cast<float>(i) * 0.6f + 1.0f);
			const ImVec4 tc = !it.enabled ? Style::kDisabled : (i == cur ? Style::kAmber : Style::kText);
			const ImVec2 its = TextSize(g_fonts.semi, Px(18), it.label.c_str());
			Text(pdl, g_fonts.semi, Px(18), ImVec2(i0.x + U(16) + (1.0f - ia) * U(14), i0.y + (ih - its.y) * 0.5f), C(tc, ia), it.label.c_str());
			if (i == cur) Check(pdl, ImVec2(w1.x - U(26), i0.y + ih * 0.5f), U(7), 1.0f, C(Style::kAmber, ia), std::max(1.5f, U(2.2f)));
		}
		// the sliding highlight (behind the texts: drawn on a channel below them is not needed, it is translucent)
		const ImGuiID mk = ImGui::GetID("##mark");
		if (mark_target >= 0.0f) {
			const float y = Anim(mk, mark_target, 22.0f);
			pdl->AddRectFilled(ImVec2(w0.x + U(6), y), ImVec2(w1.x - U(6), y + ih), C(Style::kAmber, 0.13f * t));
			pdl->AddRectFilled(ImVec2(w0.x + U(6), y + U(6)), ImVec2(w0.x + U(9), y + ih - U(6)), C(Style::kRed, t));
		}
		ImGui::EndPopup();
	}
	ImGui::PopStyleColor();
	ImGui::PopStyleVar(4);
	return changed;
}

} // namespace Ui

} // namespace

// ---------------------------------------------------------------------------------------------------------------------
// The launcher
// ---------------------------------------------------------------------------------------------------------------------

namespace {

enum class Screen { Main, Options, Loading, Leaving };

// One options row of the launcher: label (+ a dimmed note when it does not apply), the control on the right.
// Returns true when the value changed.
bool LauncherRow(Row& r, ImVec2 at, float w, float a, const char** tip) {
	using namespace Ui;
	const bool  has_note = !r.enabled && r.note[0] != '\0';
	const float rh       = U(has_note ? 70 : 60);
	ImGui::PushID(r.label);
	ImDrawList* dl    = ImGui::GetWindowDrawList();
	const bool  hover = ImGui::IsMouseHoveringRect(at, ImVec2(at.x + w, at.y + rh));
	// the control first (its focus lights the row)
	const ImVec2 cs {std::min(U(340), w * 0.48f), U(42)};
	const ImVec2 cp {at.x + w - cs.x - U(10), at.y + (rh - cs.y) * 0.5f};
	bool         changed = false;
	// background highlight (drawn under the control: split channels)
	dl->ChannelsSplit(2);
	dl->ChannelsSetCurrent(1);
	if (IsBool(r)) changed = Toggle(r, cp, ImVec2(cs.x, U(36)), a);
	else changed = Dropdown(r, cp, cs, a);
	const bool focus = g_last_focus;
	dl->ChannelsSetCurrent(0);
	const float h = Anim(ImGui::GetID("##row"), hover || focus ? 1.0f : 0.0f, 12.0f);
	if (h > 0.01f) {
		dl->AddRectFilledMultiColor(at, ImVec2(at.x + w, at.y + rh), C(Style::kAmber, 0.10f * h * a), C(Style::kAmber, 0.0f), C(Style::kAmber, 0.0f),
		                            C(Style::kAmber, 0.10f * h * a));
		dl->AddRectFilled(at, ImVec2(at.x + U(3), at.y + rh), C(Style::kRed, h * a));
		// small claw marks next to the label
		Style::ClawSlash(dl, ImVec2(at.x + U(12), at.y + U(10)), ImVec2(0.35f, 1.0f), rh - U(20), U(4), U(1.2f), h, C(Style::kAmber, 0.5f * a));
	}
	dl->AddLine(ImVec2(at.x, at.y + rh), ImVec2(at.x + w, at.y + rh), C(Style::kSteelDark, 0.45f * a), 1.0f);
	dl->ChannelsMerge();
	const float  fs = Px(20);
	const ImVec2 ts = TextSize(g_fonts.semi, fs, r.label);
	const float  ty = has_note ? at.y + rh * 0.5f - ts.y + U(2) : at.y + (rh - ts.y) * 0.5f;
	const float  lx = at.x + U(30) + h * U(4);
	dl->PushClipRect(at, ImVec2(cp.x - U(10), at.y + rh), true);
	Text(dl, g_fonts.semi, fs, ImVec2(lx, ty), C(r.enabled ? Mix(Style::kText, ImVec4(1.0f, 0.93f, 0.75f, 1.0f), h) : Style::kDisabled, a), r.label);
	if (has_note) Text(dl, g_fonts.text, Px(15), ImVec2(lx, ty + ts.y + U(2)), C(Mix(Style::kRed, Style::kAmber, 0.35f), 0.85f * a), r.note);
	dl->PopClipRect();
	if ((hover || focus) && r.tip[0] != '\0') *tip = r.tip;
	ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + rh));
	ImGui::Dummy(ImVec2(w, 0.0f));
	ImGui::PopID();
	return changed;
}

// A small steel button (Elegir carpeta..., VOLVER).
bool SmallButton(const char* label, ImVec2 at, ImVec2 size, float a) {
	using namespace Ui;
	ImGui::SetCursorScreenPos(at);
	const bool  clicked = ImGui::InvisibleButton(label, size);
	const bool  hot     = ImGui::IsItemHovered() || ImGui::IsItemFocused();
	const float h       = Anim(ImGui::GetItemID(), hot ? 1.0f : 0.0f);
	ImDrawList* dl      = ImGui::GetWindowDrawList();
	const ImVec2 p0 {at.x - h * U(4), at.y}, p1 {at.x + size.x + h * U(4), at.y + size.y};
	Style::ChamferFill(dl, p0, p1, U(8), C(Mix(ImVec4(0.08f, 0.08f, 0.09f, 0.95f), Style::kAmber, h), a));
	Style::ChamferStroke(dl, p0, p1, U(8), C(Mix(Style::kSteel, Style::kAmber, h), a), std::max(1.0f, U(1.5f)));
	const float  fs = Px(19);
	const char*  t  = label;
	const char*  hh = std::strstr(label, "##");
	std::string  shown(t, hh != nullptr ? static_cast<size_t>(hh - t) : std::strlen(t));
	const ImVec2 ts = TextSize(g_fonts.title, fs, shown.c_str());
	Text(dl, g_fonts.title, fs, ImVec2((p0.x + p1.x - ts.x) * 0.5f, (p0.y + p1.y - ts.y) * 0.5f), C(Mix(Style::kText, Style::kBlack, h), a), shown.c_str());
	return clicked;
}

} // namespace

bool RunLauncher(const Runtime& rt, Settings* settings) {
	using Style::EaseOut;
	using Style::Mix;
	Settings s = *settings;
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return true; // no window possible: play with the settings as they are
	// 80 % of the desktop, 16:9, centered (F11: full screen).
	int win_w = 1600, win_h = 900;
	{
		SDL_Rect usable {};
		if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &usable) && usable.w > 0 && usable.h > 0) {
			const float k = std::min(usable.w * 0.80f / 1600.0f, usable.h * 0.80f / 900.0f);
			win_w         = std::max(960, static_cast<int>(1600.0f * k));
			win_h         = std::max(540, static_cast<int>(900.0f * k));
		}
	}
	SDL_Window* window = SDL_CreateWindow(Style::kWindowTitle, win_w, win_h, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
	SDL_Renderer* renderer = window != nullptr ? SDL_CreateRenderer(window, nullptr) : nullptr;
	if (renderer == nullptr) {
		if (window != nullptr) SDL_DestroyWindow(window);
		SDL_Quit();
		return true;
	}
	SDL_SetRenderVSync(renderer, 1);
	SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
	SDL_SetWindowMinimumSize(window, 960, 540);

	IMGUI_CHECKVERSION();
	ImGuiContext* ctx = ImGui::CreateContext();
	ImGui::SetCurrentContext(ctx);
	ImGuiIO& io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.LogFilename = nullptr;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
	Style::Apply(ImGui::GetStyle());
	Ui::g_fonts = Ui::LoadFonts(io);
	if (Ui::g_fonts.text != nullptr) io.FontDefault = Ui::g_fonts.text;
	ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
	ImGui_ImplSDLRenderer3_Init(renderer);

	// The optional background image the player puts next to the exe.
	SDL_Texture* bg = nullptr;
	int          bg_w = 0, bg_h = 0;
	{
		const std::string path = rt.exe_dir + Style::kBackgroundImage;
		int               comp = 0;
		if (stbi_uc* px = stbi_load(path.c_str(), &bg_w, &bg_h, &comp, 4)) {
			bg = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, bg_w, bg_h);
			if (bg != nullptr) {
				SDL_UpdateTexture(bg, nullptr, px, bg_w * 4);
				SDL_SetTextureScaleMode(bg, SDL_SCALEMODE_LINEAR);
			}
			stbi_image_free(px);
		}
	}

	bool        play = false, running = true, fullscreen = false;
	Screen      screen = Screen::Main, next = Screen::Main;
	float       enter_t = 0.0f, leave_t = -1.0f, load_t = 0.0f, exit_t = -1.0f;
	int         section = 0;
	float       section_t = 0.0f;
	bool        popup_prev = false;
	std::string notice;
	float       notice_t = 0.0f;
	const Uint64 t0      = SDL_GetPerformanceCounter();
	Uint64       last    = t0;
	const double freq    = static_cast<double>(SDL_GetPerformanceFrequency());
	auto go = [&](Screen to) {
		if (leave_t >= 0.0f || to == screen) return;
		next    = to;
		leave_t = Ui::g_time;
	};
	auto try_play = [&] {
		if (!rt.is_game(s.game) && rt.pick_folder) {
			const std::string f = rt.pick_folder();
			if (!f.empty()) s.game = f;
		}
		if (rt.is_game(s.game)) {
			SaveSettings(rt.ini_path, s);
			go(Screen::Loading);
		} else {
			notice   = T("Elige la carpeta del juego (la que tiene eboot.bin).");
			notice_t = Ui::g_time;
		}
	};

	while (running) {
		SDL_Event e;
		while (SDL_PollEvent(&e)) {
			ImGui_ImplSDL3_ProcessEvent(&e);
			if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) running = false;
			if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && (e.key.key == SDLK_F11 || (e.key.key == SDLK_RETURN && (e.key.mod & SDL_KMOD_ALT) != 0))) {
				fullscreen = !fullscreen;
				SDL_SetWindowFullscreen(window, fullscreen);
			}
		}
		if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) {
			SDL_Delay(30);
			continue;
		}
		const Uint64 now = SDL_GetPerformanceCounter();
		Ui::g_time       = static_cast<float>(std::fmod(static_cast<double>(now - t0) / freq, 36000.0));
		Ui::g_dt         = std::clamp(static_cast<float>(static_cast<double>(now - last) / freq), 1.0f / 1000.0f, 0.1f);
		last             = now;

		ImGui_ImplSDLRenderer3_NewFrame();
		ImGui_ImplSDL3_NewFrame();
		ImGui::NewFrame();

		const ImVec2 size = io.DisplaySize;
		Ui::g_unit        = std::clamp(std::min(size.y / 1080.0f, size.x / 1920.0f), 0.5f, 4.0f);
		Ui::g_alpha       = 1.0f;
		using Ui::U;
		using Ui::Px;
		using Ui::C;

		// ---- screen transitions: the old one fades and slides out (0.18 s), the new one in (0.32 s)
		float screen_a = EaseOut((Ui::g_time - enter_t) / 0.32f);
		if (leave_t >= 0.0f) {
			const float k = (Ui::g_time - leave_t) / 0.18f;
			screen_a      = 1.0f - Style::EaseOut(k);
			if (k >= 1.0f) {
				screen  = next;
				enter_t = Ui::g_time;
				leave_t = -1.0f;
				if (screen == Screen::Loading) load_t = Ui::g_time;
				if (screen == Screen::Options) section_t = Ui::g_time;
				screen_a = 0.0f;
				ImGui::SetWindowFocus(nullptr);
			}
		}
		const float slide = (1.0f - screen_a) * U(46);

		// ---- background
		ImDrawList* bgdl = ImGui::GetBackgroundDrawList();
		if (bg != nullptr) {
			// Cover: the image fills the window, cropped to keep its shape; a very slow push-in (Ken Burns) keeps it alive.
			const float sx = size.x / static_cast<float>(bg_w), sy = size.y / static_cast<float>(bg_h);
			const float k  = std::max(sx, sy) * (1.02f + 0.015f * std::sin(Ui::g_time * 0.08f));
			const float w = bg_w * k, h = bg_h * k;
			bgdl->AddImage(ImTextureRef(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(bg))), ImVec2((size.x - w) * 0.5f, (size.y - h) * 0.5f),
			               ImVec2((size.x + w) * 0.5f, (size.y + h) * 0.5f));
			// The image (fondo-wolverine.jpg) brings its own title on the left: darken only the right, where the menu goes.
			const float dark = screen == Screen::Options ? 0.82f : 0.70f;
			bgdl->AddRectFilledMultiColor(ImVec2(size.x * 0.40f, 0), size, Style::Col(Style::kBlack, 0.0f), Style::Col(Style::kBlack, dark),
			                              Style::Col(Style::kBlack, dark), Style::Col(Style::kBlack, 0.0f));
			bgdl->AddRectFilledMultiColor(ImVec2(0, size.y * 0.75f), size, Style::Col(Style::kBlack, 0.0f), Style::Col(Style::kBlack, 0.0f),
			                              Style::Col(Style::kBlack, 0.6f), Style::Col(Style::kBlack, 0.6f));
		} else {
			Style::DrawBackgroundAnimated(bgdl, ImVec2(0, 0), size, Ui::g_time);
		}
		const float load_k = screen == Screen::Loading ? Style::Clamp01((Ui::g_time - load_t) / 1.2f) : 0.0f;
		Style::Sparks(bgdl, ImVec2(size.x * (bg != nullptr ? 0.45f : 0.0f), 0), size, 1.0f, Ui::g_time, Ui::g_unit,
		              screen == Screen::Loading ? 60 : 30, 55);

		// ---- title (only without a background image: fondo-wolverine.jpg already has it)
		const float margin = size.x * 0.045f;
		if (bg == nullptr) {
			const float  fs = Px(78);
			const float  ty = size.y * 0.10f;
			const float  ta = Style::EaseOut(Ui::g_time / 0.9f);
			Ui::ShadowText(bgdl, Ui::g_fonts.title, fs, ImVec2(margin - (1.0f - ta) * U(30), ty), Style::kAmber, ta, Style::kTitle);
			const ImVec2 ts = Ui::TextSize(Ui::g_fonts.title, fs, Style::kTitle);
			const float  ul = Style::EaseOut((Ui::g_time - 0.3f) / 0.7f);
			bgdl->AddRectFilled(ImVec2(margin, ty + ts.y + U(6)), ImVec2(margin + ts.x * 0.55f * ul, ty + ts.y + U(10)), Style::Col(Style::kRed));
			Style::ClawSlash(bgdl, ImVec2(margin + ts.x * 0.80f, ty - U(10)), ImVec2(0.42f, 1.0f), ts.y * 1.5f, U(16), U(3.5f),
			                 Style::EaseOut((Ui::g_time - 0.6f) / 0.5f), Style::Col(Style::kRed, 0.85f));
			Ui::Text(bgdl, Ui::g_fonts.title, Px(30), ImVec2(margin, ty + ts.y + U(18)), Style::Col(Style::kSteel, ul), Style::kSubtitle);
		}

		const ImGuiWindowFlags panel = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
		                               ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus;
		const bool popup_open = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
		const bool back = !popup_open && !popup_prev &&
		                  (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false));

		Ui::g_alpha = screen_a;
		if (screen == Screen::Main) {
			// The menu column on the right (the dark side of the image)
			const float col_w = std::clamp(size.x * 0.27f, U(360), U(560));
			const float col_x = size.x - margin - col_w + slide;
			const float btn_h = U(66), gap = U(16);
			const float col_y = size.y * 0.42f;
			ImGui::SetNextWindowPos(ImVec2(0, 0));
			ImGui::SetNextWindowSize(size);
			ImGui::Begin("##main", nullptr, panel);
			float hot_y = -1.0f;
			const float st = Ui::g_time - enter_t;
			if (Ui::MenuButton(T("JUGAR"), ImVec2(col_x, col_y), ImVec2(col_w, btn_h * 1.15f), true, (st - 0.00f) / 0.45f, &hot_y)) try_play();
			if (ImGui::IsWindowAppearing()) ImGui::SetItemDefaultFocus();
			if (Ui::MenuButton(T("OPCIONES"), ImVec2(col_x, col_y + btn_h * 1.15f + gap), ImVec2(col_w, btn_h), false, (st - 0.07f) / 0.45f, &hot_y))
				go(Screen::Options);
			if (Ui::MenuButton(T("SALIR"), ImVec2(col_x, col_y + btn_h * 2.15f + gap * 2.0f), ImVec2(col_w, btn_h), false, (st - 0.14f) / 0.45f, &hot_y))
				go(Screen::Leaving);
			// the selector: an amber notch left of the column that slides to the hot button
			ImDrawList* dl = ImGui::GetWindowDrawList();
			const float sy = Ui::Anim("##selector", hot_y >= 0.0f ? hot_y : col_y + btn_h * 0.575f, 16.0f);
			const float sa = Ui::Anim("##selector_a", hot_y >= 0.0f ? 1.0f : 0.0f, 10.0f) * screen_a;
			const float sx = col_x - U(34);
			dl->AddTriangleFilled(ImVec2(sx, sy - U(10)), ImVec2(sx + U(12), sy), ImVec2(sx, sy + U(10)), Style::Col(Style::kAmber, sa));
			dl->AddTriangleFilled(ImVec2(sx - U(10), sy - U(10)), ImVec2(sx + U(2), sy), ImVec2(sx - U(10), sy + U(10)), Style::Col(Style::kRed, sa * 0.8f));
			// the notice (game folder missing), fading after 6 s
			if (!notice.empty()) {
				const float na = screen_a * (1.0f - Style::Clamp01((Ui::g_time - notice_t - 6.0f) / 0.6f));
				Ui::Text(dl, Ui::g_fonts.semi, Px(17), ImVec2(col_x, col_y + btn_h * 3.15f + gap * 3.0f), C(Style::kRed, na), notice.c_str(), col_w);
			}
			// the PC and the game folder, bottom right, in a small steel tag
			{
				const std::string l1 = rt.pc.gpu;
				const std::string l2 = rt.pc.cpu + (rt.pc.ram_gb > 0 ? "  |  " + std::to_string(rt.pc.ram_gb) + " GB RAM" : std::string());
				const bool        ok = rt.is_game(s.game);
				const char*       l3 = ok ? T("Juego encontrado") : T("Carpeta del juego sin elegir");
				const float       fs = Px(15), lh = fs * 1.35f;
				const float       bw = col_w, bh = lh * 3.0f + U(20);
				const ImVec2      b0 {col_x, size.y - U(36) - bh}, b1 {col_x + bw, size.y - U(36)};
				Style::ChamferFill(dl, b0, b1, U(8), C(ImVec4(0.04f, 0.04f, 0.045f, 0.75f)));
				Style::ChamferStroke(dl, b0, b1, U(8), C(Style::kSteelDark), 1.0f);
				dl->PushClipRect(b0, ImVec2(b1.x - U(8), b1.y), true);
				Ui::Text(dl, Ui::g_fonts.text, fs, ImVec2(b0.x + U(14), b0.y + U(10)), C(Style::kText, 0.85f), l1.c_str());
				Ui::Text(dl, Ui::g_fonts.text, fs, ImVec2(b0.x + U(14), b0.y + U(10) + lh), C(Style::kTextDim), l2.c_str());
				dl->AddCircleFilled(ImVec2(b0.x + U(19), b0.y + U(10) + lh * 2.5f), U(4), C(ok ? Style::kAmber : Style::kRed));
				Ui::Text(dl, Ui::g_fonts.semi, fs, ImVec2(b0.x + U(30), b0.y + U(10) + lh * 2.0f), C(ok ? Style::kAmber : Style::kRed), l3);
				dl->PopClipRect();
			}
			ImGui::End();
			if (back) go(Screen::Leaving);
		} else if (screen == Screen::Options) {
			// The options panel: on the right with the image (its dark side), wider without it.
			const float  px0 = bg != nullptr ? size.x * 0.40f : size.x * 0.30f;
			const ImVec2 p0 {px0 + slide, size.y * 0.07f}, p1 {size.x - margin + slide, size.y * 0.93f};
			ImGui::SetNextWindowPos(p0);
			ImGui::SetNextWindowSize(ImVec2(p1.x - p0.x, p1.y - p0.y));
			ImGui::Begin("##options", nullptr, panel);
			ImDrawList* dl = ImGui::GetWindowDrawList();
			Style::SteelPanel(dl, p0, p1, screen_a, Ui::g_unit);
			// header
			const float  hfs = Px(38);
			Ui::ShadowText(dl, Ui::g_fonts.title, hfs, ImVec2(p0.x + U(32), p0.y + U(24)), Style::kAmber, screen_a, T("OPCIONES"));
			const ImVec2 hts = Ui::TextSize(Ui::g_fonts.title, hfs, T("OPCIONES"));
			const float  ul  = Style::EaseOut((Ui::g_time - enter_t - 0.1f) / 0.5f);
			dl->AddRectFilled(ImVec2(p0.x + U(32), p0.y + U(28) + hts.y), ImVec2(p0.x + U(32) + hts.x * ul, p0.y + U(31) + hts.y), C(Style::kRed));
			Style::ClawSlash(dl, ImVec2(p0.x + U(46) + hts.x, p0.y + U(18)), ImVec2(0.4f, 1.0f), hts.y * 1.2f, U(9), U(2.2f),
			                 Style::EaseOut((Ui::g_time - enter_t - 0.3f) / 0.4f), C(Style::kAmber, 0.7f));
			// sections (left) and rows (right)
			std::vector<Tab> tabs = BuildTabs(s, rt.pc);
			const int        nsec = static_cast<int>(tabs.size()) + 1; // + Juego
			const float      top  = p0.y + U(54) + hts.y;
			const float      bot  = p1.y - U(74);
			const float      sw   = std::clamp((p1.x - p0.x) * 0.27f, U(190), U(300));
			const float      sh   = U(50);
			float            sel_y = top;
			for (int i = 0; i < nsec; i++) {
				const char* name = i < nsec - 1 ? tabs[i].name : T("Juego");
				const float y    = top + sh * static_cast<float>(i);
				ImGui::PushID(i);
				ImGui::SetCursorScreenPos(ImVec2(p0.x + U(18), y));
				if (ImGui::InvisibleButton("##sec", ImVec2(sw - U(18), sh)) && section != i) {
					section   = i;
					section_t = Ui::g_time;
				}
				if (i == section && ImGui::IsWindowAppearing()) ImGui::SetItemDefaultFocus();
				const bool  hot = ImGui::IsItemHovered() || ImGui::IsItemFocused();
				const float h   = Ui::Anim(ImGui::GetItemID(), hot ? 1.0f : 0.0f);
				ImGui::PopID();
				if (i == section) sel_y = y;
				const float ea = Style::EaseOut((Ui::g_time - enter_t - 0.04f * i) / 0.3f);
				const ImVec4 tc = i == section ? Style::kAmber : Mix(Style::kTextDim, Style::kText, h);
				const float  fs = Px(20);
				const ImVec2 ts = Ui::TextSize(Ui::g_fonts.semi, fs, name);
				dl->PushClipRect(ImVec2(p0.x, y), ImVec2(p0.x + sw, y + sh), true);
				Ui::Text(dl, Ui::g_fonts.semi, fs, ImVec2(p0.x + U(40) + h * U(6) - (1.0f - ea) * U(20), y + (sh - ts.y) * 0.5f), C(tc, ea), name);
				dl->PopClipRect();
			}
			// the sliding section marker
			{
				const float y = Ui::Anim("##secmark", sel_y, 18.0f);
				dl->AddRectFilledMultiColor(ImVec2(p0.x + U(18), y + U(4)), ImVec2(p0.x + sw, y + sh - U(4)), C(Style::kAmber, 0.20f), C(Style::kAmber, 0.0f),
				                            C(Style::kAmber, 0.0f), C(Style::kAmber, 0.20f));
				dl->AddRectFilled(ImVec2(p0.x + U(18), y + U(8)), ImVec2(p0.x + U(23), y + sh - U(8)), C(Style::kRed));
			}
			dl->AddLine(ImVec2(p0.x + sw + U(8), top), ImVec2(p0.x + sw + U(8), bot), C(Style::kSteelDark, 0.8f), 1.0f);
			// section switch with LB / RB, PageUp / PageDown
			if (!popup_open) {
				if (ImGui::IsKeyPressed(ImGuiKey_GamepadL1, false) || ImGui::IsKeyPressed(ImGuiKey_PageUp, false)) {
					section   = (section + nsec - 1) % nsec;
					section_t = Ui::g_time;
				}
				if (ImGui::IsKeyPressed(ImGuiKey_GamepadR1, false) || ImGui::IsKeyPressed(ImGuiKey_PageDown, false)) {
					section   = (section + 1) % nsec;
					section_t = Ui::g_time;
				}
			}
			// rows: they come in one after another when the section changes
			const char*  tip = nullptr;
			const ImVec2 r0 {p0.x + sw + U(28), top};
			const float  rw = p1.x - U(28) - r0.x;
			ImGui::SetCursorScreenPos(r0);
			ImGui::BeginChild("##rows", ImVec2(rw, bot - top), ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
			{
				float       y  = ImGui::GetCursorScreenPos().y;
				const float x  = ImGui::GetCursorScreenPos().x;
				const float sk = Ui::g_time - section_t;
				if (section < nsec - 1) {
					auto& rows = tabs[section].rows;
					for (int i = 0; i < static_cast<int>(rows.size()); i++) {
						const float ra = screen_a * Style::EaseOut((sk - 0.05f * i) / 0.28f);
						const float ox = (1.0f - ra) * U(28);
						LauncherRow(rows[i], ImVec2(x + ox, y), rw - U(14), ra, &tip);
						y = ImGui::GetCursorScreenPos().y;
					}
				} else {
					// Juego: the game folder and the launcher skip
					const float ra = screen_a * Style::EaseOut(sk / 0.28f);
					ImDrawList* cdl = ImGui::GetWindowDrawList();
					Ui::Text(cdl, Ui::g_fonts.semi, Px(20), ImVec2(x + U(30), y + U(14)), C(Style::kText, ra), T("Carpeta del juego"));
					const bool ok = rt.is_game(s.game);
					Ui::Text(cdl, Ui::g_fonts.text, Px(16), ImVec2(x + U(30), y + U(46)), C(ok ? Style::kTextDim : Style::kRed, ra),
					         s.game.empty() ? T("(sin elegir)") : s.game.c_str(), rw - U(60));
					y += U(46) + Px(16) * 2.6f;
					if (SmallButton(T("Elegir carpeta..."), ImVec2(x + U(30), y), ImVec2(U(240), U(42)), ra) && rt.pick_folder) {
						const std::string f = rt.pick_folder();
						if (!f.empty()) s.game = f;
					}
					if (ImGui::IsItemHovered() || ImGui::IsItemFocused()) tip = T("Carpeta del juego (la que tiene eboot.bin)");
					y += U(62);
					Row skip = BoolRow(T("Ir directo al juego la próxima vez (sin lanzador)"), T("Para volver al lanzador: borra saltar_lanzador en settings.ini."),
					                   &s.skip_launcher);
					LauncherRow(skip, ImVec2(x, y), rw - U(14), ra, &tip);
				}
			}
			ImGui::EndChild();
			// the description of the hovered / focused row, bottom of the panel
			{
				const float ta = Ui::Anim("##tip_a", tip != nullptr ? 1.0f : 0.0f, 10.0f);
				static std::string last_tip;
				if (tip != nullptr) last_tip = tip;
				dl->AddLine(ImVec2(p0.x + U(24), bot + U(8)), ImVec2(p1.x - U(24), bot + U(8)), C(Style::kSteelDark), 1.0f);
				if (!last_tip.empty())
					Ui::Text(dl, Ui::g_fonts.text, Px(16), ImVec2(p0.x + U(32), bot + U(18)), C(Style::kTextDim, ta), last_tip.c_str(), p1.x - p0.x - U(330));
			}
			if (SmallButton(T("GUARDAR Y VOLVER"), ImVec2(p1.x - U(32) - U(270), p1.y - U(58)), ImVec2(U(270), U(42)), screen_a) || back) {
				SaveSettings(rt.ini_path, s);
				go(Screen::Main);
			}
			ImGui::End();
		} else if (screen == Screen::Loading || screen == Screen::Leaving) {
			// JUGAR: the loading bar fills (1.2 s), then the window fades to black and the game starts. SALIR: only the fade.
			ImDrawList* dl = ImGui::GetForegroundDrawList();
			if (screen == Screen::Loading) {
				const float  bw = std::clamp(size.x * 0.30f, U(380), U(620));
				const float  bx = size.x - margin - bw, by = size.y * 0.80f;
				const float  fill = Style::EaseInOut(load_k);
				Ui::ShadowText(dl, Ui::g_fonts.title, Px(28), ImVec2(bx, by - Px(28) - U(16)), Style::kAmber, screen_a, T("CARGANDO"));
				dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw, by + U(6)), C(Style::kSteelDark, 0.9f));
				dl->AddRectFilledMultiColor(ImVec2(bx, by), ImVec2(bx + bw * fill, by + U(6)), C(Style::kRed), C(Style::kAmber), C(Style::kAmber), C(Style::kRed));
				Style::Glint(dl, ImVec2(bx, by + U(3)), ImVec2(bx + bw, by + U(3)), fill, screen_a, U(3));
				Style::Sparks(dl, ImVec2(bx + bw * fill - U(30), by - U(40)), ImVec2(bx + bw * fill + U(30), by + U(10)), screen_a, Ui::g_time, Ui::g_unit * 0.4f, 10, 0);
				if (load_k >= 1.0f && exit_t < 0.0f) exit_t = Ui::g_time;
			} else if (exit_t < 0.0f) {
				exit_t = Ui::g_time;
			}
		}
		popup_prev = popup_open;

		// fade in at start, fade to black on the way out
		{
			float black = 1.0f - Style::EaseOut(Ui::g_time / 0.6f);
			if (exit_t >= 0.0f) {
				const float k = (Ui::g_time - exit_t) / 0.35f;
				black         = std::max(black, Style::Clamp01(k));
				if (k >= 1.0f) {
					play    = screen == Screen::Loading;
					running = false;
				}
			}
			if (black > 0.0f) ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(0, 0), size, Style::Col(ImVec4(0, 0, 0, 1), black));
		}

		ImGui::Render();
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
		SDL_RenderClear(renderer);
		ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
		SDL_RenderPresent(renderer);
	}

	ImGui_ImplSDLRenderer3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext(ctx);
	Ui::g_anim.clear();
	Ui::g_fonts = {};
	if (bg != nullptr) SDL_DestroyTexture(bg);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	*settings = s;
	SaveSettings(rt.ini_path, s);
	return play;
}

// ---------------------------------------------------------------------------------------------------------------------
// The in-game menu (F1, or L3 + R3 on a pad). Drawn only while open or closing (0 cost when closed: Visible() false,
// Draw returns at once). Everything with draw lists in the overlay's own ImGui context; its fonts are added to that
// context's atlas the first time the menu opens.
// ---------------------------------------------------------------------------------------------------------------------

namespace {

std::mutex            g_mutex;
Runtime               g_rt;
Settings              g_settings;
std::atomic<bool>     g_open {false};
std::atomic<uint64_t> g_revision {1};
std::atomic<uint64_t> g_open_ms {0}, g_close_ms {0}; // SDL_GetTicks of the last open / close
int                   g_tab = 0, g_row = 0;
bool                  g_l3 = false, g_r3 = false;
bool                  g_quit_armed = false;
bool                  g_drop = false; // the selected row's drop-down list is open
int                   g_drop_idx = 0;
uint64_t              g_drop_ms = 0, g_tab_ms = 0, g_flash_ms = 0;
std::string           g_flash;
bool                  g_fonts_tried = false;
Ui::Fonts             g_f1_fonts;
std::unordered_map<std::string, float> g_f1_anim; // the F1 menu's own animated values
uint64_t              g_f1_last_ms = 0;

constexpr uint64_t kOpenMs = 220, kCloseMs = 180;

void Touch() {
	g_revision.fetch_add(1, std::memory_order_relaxed);
}

void SetOpen(bool open) {
	if (open == g_open.load()) return;
	(open ? g_open_ms : g_close_ms).store(SDL_GetTicks());
	g_open.store(open);
	g_quit_armed = false;
	g_drop       = false;
	if (open) g_flash.clear();
	Touch();
}

// Rows of the in-game menu: the shared options + the menu's own actions (last tab "Juego").
std::vector<Tab> InGameTabs() {
	std::vector<Tab> tabs = BuildTabs(g_settings, g_rt.pc);
	Tab              game {T("Juego"), {}};
	if (Libs::Graphics::Fsr3::FrameGen::Active()) {
		Row fg;
		fg.label  = T("Frame generation ahora (F8)");
		fg.tip    = T("Enciende o apaga la frame generation al momento.");
		fg.action = [] { Libs::Graphics::Fsr3::FrameGen::Toggle(); };
		game.rows.push_back(fg);
	}
	Row back;
	back.label  = T("Volver al juego");
	back.action = [] { SetOpen(false); };
	game.rows.push_back(back);
	Row quit;
	quit.label  = g_quit_armed ? T("Pulsa otra vez para cerrar (se pierde lo no guardado)") : T("Cerrar el juego");
	quit.action = [] {
		if (!g_quit_armed) {
			g_quit_armed = true;
			return;
		}
#if defined(_WIN32)
		TerminateProcess(GetCurrentProcess(), 0);
#else
		std::_Exit(0);
#endif
	};
	game.rows.push_back(quit);
	tabs.push_back(std::move(game));
	return tabs;
}

enum class Nav { None, Up, Down, Left, Right, TabPrev, TabNext, Accept, Close };

void Saved() {
	SaveSettings(g_rt.ini_path, g_settings);
	g_flash    = T("Guardado. Se aplica al reiniciar el juego.");
	g_flash_ms = SDL_GetTicks();
}

// The next enabled item of a list from `i` (dir -1 / +1), wrapping; `i` itself when none.
int NextEnabled(const Row& r, int i, int dir) {
	const int n = static_cast<int>(r.items.size());
	for (int k = 0, j = i; k < n; k++) {
		j = (j + dir + n) % n;
		if (r.items[j].enabled) return j;
	}
	return i;
}

void Apply(Nav nav) {
	std::vector<Tab> tabs = InGameTabs();
	const int        nt   = static_cast<int>(tabs.size());
	g_tab                 = std::clamp(g_tab, 0, nt - 1);
	auto& rows            = tabs[g_tab].rows;
	const int nr          = static_cast<int>(rows.size());
	g_row                 = std::clamp(g_row, 0, std::max(0, nr - 1));
	if (nav != Nav::Accept) g_quit_armed = false;
	if (g_drop) {
		// the open drop-down: up / down choose, accept sets, back / left / right close it
		Row& r = rows[g_row];
		switch (nav) {
			case Nav::Up: g_drop_idx = NextEnabled(r, g_drop_idx, -1); break;
			case Nav::Down: g_drop_idx = NextEnabled(r, g_drop_idx, 1); break;
			case Nav::Accept:
				if (g_drop_idx >= 0 && g_drop_idx < static_cast<int>(r.items.size()) && r.items[g_drop_idx].enabled) {
					r.set(r.items[g_drop_idx].id);
					Saved();
				}
				g_drop = false;
				break;
			case Nav::Close:
			case Nav::Left:
			case Nav::Right: g_drop = false; break;
			default: break;
		}
		return;
	}
	switch (nav) {
		case Nav::Up: g_row = (g_row + nr - 1) % std::max(1, nr); break;
		case Nav::Down: g_row = (g_row + 1) % std::max(1, nr); break;
		case Nav::TabPrev:
			g_tab    = (g_tab + nt - 1) % nt;
			g_row    = 0;
			g_tab_ms = SDL_GetTicks();
			break;
		case Nav::TabNext:
			g_tab    = (g_tab + 1) % nt;
			g_row    = 0;
			g_tab_ms = SDL_GetTicks();
			break;
		case Nav::Left:
		case Nav::Right:
			if (nr > 0 && !rows[g_row].items.empty() && rows[g_row].enabled) {
				Step(rows[g_row], nav == Nav::Left ? -1 : 1);
				Saved();
			}
			break;
		case Nav::Accept:
			if (nr > 0 && rows[g_row].action) rows[g_row].action();
			else if (nr > 0 && rows[g_row].enabled && !rows[g_row].items.empty()) {
				if (IsBool(rows[g_row])) {
					Step(rows[g_row], 1);
					Saved();
				} else {
					g_drop     = true;
					g_drop_idx = IndexOf(rows[g_row]);
					g_drop_ms  = SDL_GetTicks();
				}
			}
			break;
		case Nav::Close: SetOpen(false); break;
		default: break;
	}
}

bool OnEvent(const SDL_Event& e) {
	std::scoped_lock lock(g_mutex);
	Nav              nav = Nav::None;
	if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_F1) {
		if (!e.key.repeat) SetOpen(!g_open.load());
		return true;
	}
	if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e.type == SDL_EVENT_GAMEPAD_BUTTON_UP) {
		const bool down = e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
		if (e.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_STICK) g_l3 = down;
		if (e.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_STICK) g_r3 = down;
		if (down && g_l3 && g_r3) {
			SetOpen(!g_open.load());
			g_l3 = g_r3 = false;
			return true;
		}
	}
	if (!g_open.load()) return false;
	switch (e.type) {
		case SDL_EVENT_KEY_DOWN:
			switch (e.key.key) {
				case SDLK_UP: case SDLK_W: nav = Nav::Up; break;
				case SDLK_DOWN: case SDLK_S: nav = Nav::Down; break;
				case SDLK_LEFT: case SDLK_A: nav = Nav::Left; break;
				case SDLK_RIGHT: case SDLK_D: nav = Nav::Right; break;
				case SDLK_Q: case SDLK_PAGEUP: nav = Nav::TabPrev; break;
				case SDLK_E: case SDLK_PAGEDOWN: case SDLK_TAB: nav = Nav::TabNext; break;
				case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE: nav = Nav::Accept; break;
				case SDLK_ESCAPE: case SDLK_BACKSPACE: nav = Nav::Close; break;
				default: break;
			}
			break;
		case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
			switch (e.gbutton.button) {
				case SDL_GAMEPAD_BUTTON_DPAD_UP: nav = Nav::Up; break;
				case SDL_GAMEPAD_BUTTON_DPAD_DOWN: nav = Nav::Down; break;
				case SDL_GAMEPAD_BUTTON_DPAD_LEFT: nav = Nav::Left; break;
				case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: nav = Nav::Right; break;
				case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: nav = Nav::TabPrev; break;
				case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: nav = Nav::TabNext; break;
				case SDL_GAMEPAD_BUTTON_SOUTH: nav = Nav::Accept; break;
				case SDL_GAMEPAD_BUTTON_EAST: nav = Nav::Close; break;
				default: break;
			}
			break;
		case SDL_EVENT_KEY_UP:
		case SDL_EVENT_TEXT_INPUT:
		case SDL_EVENT_TEXT_EDITING:
		case SDL_EVENT_GAMEPAD_BUTTON_UP:
		case SDL_EVENT_GAMEPAD_AXIS_MOTION:
		case SDL_EVENT_MOUSE_MOTION:
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
		case SDL_EVENT_MOUSE_WHEEL: return true; // the game gets no input while the menu is open
		default: return false;
	}
	if (nav != Nav::None) {
		Apply(nav);
		Touch();
	}
	return true;
}

bool Closing(uint64_t now) {
	return !g_open.load(std::memory_order_relaxed) && now < g_close_ms.load(std::memory_order_relaxed) + kCloseMs;
}

bool Visible() {
	return g_open.load(std::memory_order_relaxed) || Closing(SDL_GetTicks());
}

// While open (or closing) the picture moves every frame (sparks, slides): a new revision per ~16 ms makes the overlay
// redraw even when the game itself is not presenting. Closed: the plain counter (nothing changes).
uint64_t Revision() {
	const uint64_t r = g_revision.load(std::memory_order_relaxed);
	if (!Visible()) return r;
	return r + (SDL_GetTicks() / 16u) * 2u + 1u;
}

float F1Anim(const std::string& key, float target, float speed, float dt) {
	auto [it, fresh] = g_f1_anim.try_emplace(key, target);
	float& v         = it->second;
	if (!fresh) v += (target - v) * (1.0f - std::exp(-speed * dt));
	if (std::abs(target - v) < 0.0005f) v = target;
	return v;
}

void Draw(float width, float height, bool precompile_panel) {
	if (precompile_panel) Precompile::DrawPanel(width, height);
	const uint64_t now  = SDL_GetTicks();
	const bool     open = g_open.load();
	if (!open && !Closing(now)) return; // closed: nothing at all
	std::scoped_lock lock(g_mutex);
	using Style::EaseOut;
	using Style::Mix;
	if (!g_fonts_tried) {
		// once, the first time the menu opens: the overlay's ImGui (1.92, Vulkan backend with dynamic textures) accepts
		// new fonts at any time
		g_fonts_tried = true;
		g_f1_fonts    = Ui::LoadFonts(ImGui::GetIO());
	}
	const float dt = g_f1_last_ms == 0 ? 1.0f / 60.0f : std::clamp(static_cast<float>(now - g_f1_last_ms) / 1000.0f, 0.001f, 0.1f);
	g_f1_last_ms   = now;
	// The shared widgets' globals, for this context
	Ui::g_fonts = g_f1_fonts;
	Ui::g_unit  = std::clamp(std::min(height / 1080.0f, width / 1920.0f), 0.5f, 4.0f);
	Ui::g_time  = static_cast<float>(now % 36000000u) / 1000.0f;
	Ui::g_dt    = dt;
	const float k = open ? EaseOut(static_cast<float>(now - g_open_ms.load()) / static_cast<float>(kOpenMs))
	                     : 1.0f - EaseOut(static_cast<float>(now - g_close_ms.load()) / static_cast<float>(kCloseMs));
	Ui::g_alpha   = k;
	using Ui::C;
	using Ui::Px;
	using Ui::U;
	const auto anim = [&](const std::string& key, float target, float speed = 14.0f) { return F1Anim(key, target, speed, dt); };

	ImDrawList* dl = ImGui::GetBackgroundDrawList();
	// dim the game, a red vignette at the bottom, sparks
	dl->AddRectFilled(ImVec2(0, 0), ImVec2(width, height), Style::Col(Style::kBlack, 0.72f * k));
	dl->AddRectFilledMultiColor(ImVec2(0, height * 0.7f), ImVec2(width, height), Style::Col(Style::kRed, 0.0f), Style::Col(Style::kRed, 0.0f),
	                            Style::Col(Style::kRed, 0.10f * k), Style::Col(Style::kRed, 0.10f * k));
	Style::Sparks(dl, ImVec2(0, 0), ImVec2(width, height), k * 0.8f, Ui::g_time, Ui::g_unit, 22, 36);

	std::vector<Tab> tabs = InGameTabs();
	g_tab                 = std::clamp(g_tab, 0, static_cast<int>(tabs.size()) - 1);
	auto& rows            = tabs[g_tab].rows;
	g_row                 = std::clamp(g_row, 0, std::max(0, static_cast<int>(rows.size()) - 1));

	// the panel slides up into place while opening
	const float  pw = std::min(width * 0.70f, U(1340)), ph = std::min(height * 0.80f, U(860));
	const float  oy = (1.0f - k) * U(40);
	const ImVec2 p0 {(width - pw) * 0.5f, (height - ph) * 0.5f + oy}, p1 {p0.x + pw, p0.y + ph};
	Style::SteelPanel(dl, p0, p1, k, Ui::g_unit);
	// header
	const float hfs = Px(36);
	Ui::Text(dl, g_f1_fonts.title, Px(16), ImVec2(p0.x + U(36), p0.y + U(22)), C(Style::kSteel), Style::kTitle);
	Ui::ShadowText(dl, g_f1_fonts.title, hfs, ImVec2(p0.x + U(36), p0.y + U(22) + Px(16) + U(4)), Style::kAmber, k, T("OPCIONES"));
	const ImVec2 hts = Ui::TextSize(g_f1_fonts.title, hfs, T("OPCIONES"));
	const float  hy  = p0.y + U(30) + Px(16) + hts.y;
	const float  ul  = open ? EaseOut((static_cast<float>(now - g_open_ms.load()) - 80.0f) / 400.0f) : 1.0f;
	dl->AddRectFilled(ImVec2(p0.x + U(36), hy), ImVec2(p0.x + U(36) + hts.x * ul, hy + U(3)), C(Style::kRed));
	Style::ClawSlash(dl, ImVec2(p0.x + U(52) + hts.x, p0.y + U(30)), ImVec2(0.4f, 1.0f), hts.y * 1.4f, U(9), U(2.2f), ul, C(Style::kAmber, 0.7f));

	// tabs: a row of names; the underline slides to the current one
	const float tfs = Px(19);
	float       tx  = p0.x + U(36);
	const float ty  = hy + U(26);
	float       sel_x = tx, sel_w = 0.0f;
	{
		float total = 0.0f;
		for (auto& t: tabs) total += Ui::TextSize(g_f1_fonts.semi, tfs, t.name).x + U(34);
		const float fit = std::min(1.0f, (pw - U(72)) / std::max(1.0f, total));
		for (int i = 0; i < static_cast<int>(tabs.size()); i++) {
			const float  fs = std::round(tfs * fit);
			const ImVec2 ts = Ui::TextSize(g_f1_fonts.semi, fs, tabs[i].name);
			const bool   cur = i == g_tab;
			Ui::Text(dl, g_f1_fonts.semi, fs, ImVec2(tx, ty), C(cur ? Style::kAmber : Style::kTextDim), tabs[i].name);
			if (cur) {
				sel_x = tx;
				sel_w = ts.x;
			}
			tx += ts.x + U(34) * fit;
		}
	}
	const float ux = anim("tab_x", sel_x, 18.0f), uw = anim("tab_w", sel_w, 18.0f);
	const float tline = ty + tfs * 1.45f;
	dl->AddLine(ImVec2(p0.x + U(36), tline + U(2)), ImVec2(p1.x - U(36), tline + U(2)), C(Style::kSteelDark), 1.0f);
	dl->AddRectFilled(ImVec2(ux, tline), ImVec2(ux + uw, tline + U(4)), C(Style::kAmber));
	Style::Glint(dl, ImVec2(ux, tline + U(2)), ImVec2(ux + uw, tline + U(2)), std::fmod(Ui::g_time * 0.5f, 1.0f), 0.8f * k, U(1.5f));

	// rows (they slide in one after another when the tab changes)
	const float rx = p0.x + U(36), rw = pw - U(72);
	const float rh = U(58);
	float       y  = tline + U(22);
	const float tab_age = static_cast<float>(now - g_tab_ms) / 1000.0f;
	const float sel_target = y + rh * static_cast<float>(g_row);
	const float sy = anim("row_y", sel_target, 20.0f);
	if (!rows.empty()) {
		// the selection: an amber wash with a red edge that slides between rows, claw marks at its start
		dl->AddRectFilledMultiColor(ImVec2(rx, sy), ImVec2(rx + rw, sy + rh), C(Style::kAmber, 0.16f), C(Style::kAmber, 0.02f), C(Style::kAmber, 0.02f),
		                            C(Style::kAmber, 0.16f));
		dl->AddRectFilled(ImVec2(rx, sy), ImVec2(rx + U(4), sy + rh), C(Style::kRed));
		const float claw = anim("row_claw_" + std::to_string(g_tab) + "_" + std::to_string(g_row), 1.0f, 9.0f);
		Style::ClawSlash(dl, ImVec2(rx + U(14), sy + U(10)), ImVec2(0.35f, 1.0f), rh - U(20), U(4), U(1.2f), claw, C(Style::kAmber, 0.55f));
	}
	const float vw = std::min(U(400), rw * 0.44f);
	float drop_y = 0.0f;
	for (int i = 0; i < static_cast<int>(rows.size()); i++) {
		const Row&  r   = rows[i];
		const bool  sel = i == g_row;
		const float ra  = k * EaseOut((tab_age - 0.04f * i) / 0.25f);
		const float ox  = (1.0f - ra) * U(24);
		const bool  has_note = !r.enabled && r.note[0] != '\0';
		const ImVec4 col = !r.enabled ? Style::kDisabled : (sel ? ImVec4(1.0f, 0.93f, 0.75f, 1.0f) : Style::kText);
		const float  fs  = Px(20);
		const ImVec2 ts  = Ui::TextSize(g_f1_fonts.semi, fs, r.label);
		const float  ly  = has_note ? y + rh * 0.5f - ts.y + U(3) : y + (rh - ts.y) * 0.5f;
		dl->PushClipRect(ImVec2(rx, y), ImVec2(r.items.empty() ? rx + rw : rx + rw - vw - U(20), y + rh), true);
		Ui::Text(dl, g_f1_fonts.semi, fs, ImVec2(rx + U(32) + ox + (sel ? U(4) : 0.0f), ly), C(col, ra), r.label);
		if (has_note) Ui::Text(dl, g_f1_fonts.text, Px(15), ImVec2(rx + U(32) + ox, ly + ts.y + U(1)), C(Mix(Style::kRed, Style::kAmber, 0.35f), 0.85f * ra), r.note);
		dl->PopClipRect();
		if (!r.items.empty()) {
			// the value as a drop-down field; on the selected row, arrows say left / right change it
			const ImVec2 f0 {rx + rw - vw - U(8) + ox, y + U(8)}, f1 {rx + rw - U(8) + ox, y + rh - U(8)};
			const float  fa = ra * (r.enabled ? 1.0f : 0.4f);
			Style::ChamferFill(dl, f0, f1, U(7), C(sel ? ImVec4(0.13f, 0.115f, 0.08f, 0.97f) : ImVec4(0.055f, 0.057f, 0.065f, 0.95f), fa));
			Style::ChamferStroke(dl, f0, f1, U(7), C(sel ? Style::kAmber : Style::kSteelDark, fa), std::max(1.0f, U(1.5f)));
			if (IsBool(r)) {
				const bool  on = r.get && r.get() == "1";
				const float kk = anim("bool_" + std::string(r.label), on ? 1.0f : 0.0f, 16.0f);
				const char* t  = T(on ? "Sí" : "No");
				const float bs = (f1.y - f0.y) - U(12);
				const ImVec2 b0 {f1.x - U(10) - bs, f0.y + U(6)};
				Style::ChamferFill(dl, b0, ImVec2(b0.x + bs, b0.y + bs), U(4), C(Mix(Style::kSteelDark, Style::kAmber, kk), fa));
				Ui::Check(dl, ImVec2(b0.x + bs * 0.5f, b0.y + bs * 0.5f), bs * 0.28f, kk, C(Style::kBlack, fa), std::max(1.5f, U(2.2f)));
				Ui::Text(dl, g_f1_fonts.semi, Px(18), ImVec2(f0.x + U(16), (f0.y + f1.y - Px(18) * 1.3f) * 0.5f), C(on ? Style::kAmber : Style::kTextDim, fa), t);
			} else {
				const char* v = r.items[IndexOf(r)].label.c_str();
				dl->PushClipRect(f0, ImVec2(f1.x - U(30), f1.y), true);
				Ui::Text(dl, g_f1_fonts.semi, Px(18), ImVec2(f0.x + U(16), (f0.y + f1.y - Px(18) * 1.3f) * 0.5f), C(sel ? Style::kAmber : Style::kText, fa), v);
				dl->PopClipRect();
				const float o = anim("chev_" + std::string(r.label), sel && g_drop ? 1.0f : 0.0f, 18.0f);
				Ui::Chevron(dl, ImVec2(f1.x - U(16), (f0.y + f1.y) * 0.5f), U(5), o, C(sel ? Style::kAmber : Style::kTextDim, fa), std::max(1.5f, U(2.0f)));
			}
			if (sel && r.enabled && !g_drop) {
				// left / right arrows that breathe
				const float b  = 0.5f + 0.5f * std::sin(Ui::g_time * 5.0f);
				const float cy = (f0.y + f1.y) * 0.5f;
				dl->AddTriangleFilled(ImVec2(f0.x - U(8) - b * U(3), cy), ImVec2(f0.x - U(2) - b * U(3), cy - U(6)), ImVec2(f0.x - U(2) - b * U(3), cy + U(6)),
				                      C(Style::kAmber, ra));
			}
			if (sel) drop_y = f1.y;
		} else if (sel) {
			// an action: a chevron that points right
			const float cx = rx + rw - U(26), cy = y + rh * 0.5f;
			dl->PathLineTo(ImVec2(cx - U(4), cy - U(8)));
			dl->PathLineTo(ImVec2(cx + U(4), cy));
			dl->PathLineTo(ImVec2(cx - U(4), cy + U(8)));
			dl->PathStroke(C(Style::kAmber), 0, std::max(1.5f, U(2.4f)));
		}
		dl->AddLine(ImVec2(rx, y + rh), ImVec2(rx + rw, y + rh), C(Style::kSteelDark, 0.4f * ra), 1.0f);
		y += rh;
	}

	// the open drop-down: unfolds under the selected field, the highlight slides between the values
	if (g_drop && g_row < static_cast<int>(rows.size()) && !rows[g_row].items.empty()) {
		const Row&  r    = rows[g_row];
		const float ih   = U(40);
		const float full = ih * static_cast<float>(r.items.size()) + U(12);
		const float t    = EaseOut(static_cast<float>(now - g_drop_ms) / 200.0f);
		const float hcur = full * t;
		const float x0   = rx + rw - vw - U(8), x1 = rx + rw - U(8);
		float       top  = drop_y + U(4);
		if (top + full > p1.y - U(10)) top = std::max(p0.y + U(10), drop_y - rh - full + U(12)); // no room below: above
		const ImVec2 w0 {x0, top}, w1 {x1, top + hcur};
		dl->AddRectFilled(ImVec2(w0.x + U(6), w0.y + U(8)), ImVec2(w1.x + U(6), w1.y + U(8)), C(Style::kBlack, 0.5f * t));
		Style::ChamferFill(dl, w0, w1, U(8), C(ImVec4(0.05f, 0.052f, 0.06f, 0.98f), t));
		Style::ChamferStroke(dl, w0, w1, U(8), C(Style::kAmberDim, t), std::max(1.0f, U(1.5f)));
		dl->PushClipRect(w0, w1, true);
		const float my = anim("drop_y", top + U(6) + ih * static_cast<float>(g_drop_idx), 22.0f);
		dl->AddRectFilled(ImVec2(x0 + U(6), my), ImVec2(x1 - U(6), my + ih), C(Style::kAmber, 0.16f));
		dl->AddRectFilled(ImVec2(x0 + U(6), my + U(6)), ImVec2(x0 + U(9), my + ih - U(6)), C(Style::kRed));
		const int cur = IndexOf(r);
		for (int i = 0; i < static_cast<int>(r.items.size()); i++) {
			const Item&  it = r.items[i];
			const float  iy = top + U(6) + ih * static_cast<float>(i);
			const ImVec4 tc = !it.enabled ? Style::kDisabled : (i == g_drop_idx ? ImVec4(1.0f, 0.93f, 0.75f, 1.0f) : (i == cur ? Style::kAmber : Style::kText));
			Ui::Text(dl, g_f1_fonts.semi, Px(18), ImVec2(x0 + U(20), iy + (ih - Px(18) * 1.3f) * 0.5f), C(tc, t), it.label.c_str());
			if (i == cur) Ui::Check(dl, ImVec2(x1 - U(26), iy + ih * 0.5f), U(7), 1.0f, C(Style::kAmber, t), std::max(1.5f, U(2.2f)));
		}
		dl->PopClipRect();
	}

	// footer: the selected row's description, the "saved" flash (fades after 2.5 s), the keys
	const float fy = p1.y - U(96);
	dl->AddLine(ImVec2(p0.x + U(36), fy), ImVec2(p1.x - U(36), fy), C(Style::kSteelDark), 1.0f);
	if (!rows.empty() && rows[g_row].tip[0] != '\0')
		Ui::Text(dl, g_f1_fonts.text, Px(17), ImVec2(p0.x + U(36), fy + U(10)), C(Style::kTextDim), rows[g_row].tip, pw - U(72));
	if (!g_flash.empty()) {
		const float age = static_cast<float>(now - g_flash_ms) / 1000.0f;
		const float fa  = Style::Clamp01(age / 0.15f) * (1.0f - Style::Clamp01((age - 2.5f) / 0.5f));
		if (fa > 0.0f) {
			const ImVec2 fs = Ui::TextSize(g_f1_fonts.semi, Px(17), g_flash.c_str());
			Ui::Text(dl, g_f1_fonts.semi, Px(17), ImVec2(p1.x - U(36) - fs.x, p0.y + U(30)), C(Style::kAmber, fa), g_flash.c_str());
		}
	}
	Ui::Text(dl, g_f1_fonts.text, Px(15), ImVec2(p0.x + U(36), p1.y - U(36)), C(Style::kTextDim, 0.85f),
	         g_drop ? T("Arriba / abajo: elegir   Intro / X: aceptar   Esc / Círculo: cerrar la lista")
	                : T("Flechas / cruceta: moverse y cambiar   Q E / L1 R1: pestañas   Intro / X: aceptar   Esc / Círculo / F1: volver"),
	         pw - U(72));
}

const PortHooks::Hooks kHooks {OnEvent, Visible, Revision, Draw, true};

} // namespace

void InstallInGameMenu(const Runtime& runtime, const Settings& launched) {
	{
		std::scoped_lock lock(g_mutex);
		g_rt       = runtime;
		g_settings = launched;
	}
	PortHooks::g_hooks = &kHooks;
}

} // namespace Port
