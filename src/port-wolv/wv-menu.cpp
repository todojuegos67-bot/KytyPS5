// Marvel's Wolverine PC port: the launcher before the game and the in-game options menu (F1), both built from the
// same option rows (BuildTabs), so they offer exactly the same settings.
#include "kernel/gameSettingsGuard.h"
#include "common/floorStats.h"
#include "graphics/host_gpu/renderer/rtCost.h"
#include "common/emulatorConfig.h"
#include "libs/controller.h"
#include "common/portHooks.h"
#include "common/inputDevice.h"
#include "port-wolv/wv-i18n.h"
#include "port-wolv/wv-port.h"
#include "port-wolv/wv-shaderprep.h"
#include "port-wolv/wv-settings.h"
#include "port-wolv/wv-style.h"
#include "port-wolv/wv-fx.h"

#include "imgui.h"
#include "imgui_internal.h" // SetKeyOwner: a row keeps left / right while it has the focus
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"
#include "imgui_impl_sdlgpu3.h"
#include "port-wolv/wv-gpu-fx.h"
#include "stb_image.h" // the implementation is window.cpp's

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cfloat>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <dxgi1_4.h>
#include <psapi.h>
#endif
#include "graphics/host_gpu/renderer/blackBox.h"

// Frank's frame generation switch (graphics/host_gpu/renderer/fsr3FrameGen.h; declared here to keep FidelityFX's
// headers out of the port).
namespace Libs::VideoOut {
uint32_t WolvContentCrop(); // videoOut.cpp: the game's display size (Resolución interna del juego), 0 = 3840x2160
} // namespace Libs::VideoOut

namespace Libs::Graphics::Fsr3::FrameGen {
bool Active();
bool Enabled();
bool Toggle();
uint64_t Presents();
} // namespace Libs::Graphics::Fsr3::FrameGen
// DLSS Frame Generation runs (graphics/host_gpu/renderer/upscaler/dlssg.h).
namespace Libs::Graphics::Dlssg {
bool Active();
} // namespace Libs::Graphics::Dlssg

namespace Port {

using I18n::T;

// ---------------------------------------------------------------------------------------------------------------------

// ---------------------------------------------------------------------------------------------------------------------
// The option rows (the launcher and the F1 menu build the same ones)
// ---------------------------------------------------------------------------------------------------------------------

namespace {

namespace Ui {
bool HasGlyphsFor(const char* utf8); // below: whether the loaded fonts draw that text (a language's own name)
} // namespace Ui

// (mandos-tipo) Tipo de mando: 0 Automático (the pad in use, SDL_GetGamepadType), 1 PlayStation, 2 Xbox. The launcher's
// and the F1 menu's button hints follow it. g_pad_seen: the last pad used (1 PlayStation, 2 any other = Xbox layout).
std::atomic<int> g_pad_forced {0};
std::atomic<int> g_pad_seen {0};
bool PadIsXbox();
// (iconos-xbox) The game's own icons are replaced ONLY when an Xbox / compatible pad is detected (or Tipo de mando =
// Xbox). A PlayStation pad, no pad yet, or Tipo de mando = PlayStation: the game's icons untouched. In caliente.
bool GameIconsXbox() {
	const int f = g_pad_forced.load();
	if (f == 2) return true;
	if (f == 1) return false;
	const int a = InputDevice::Active();
	if (a == InputDevice::kPadXbox) return true;
	if (a == InputDevice::kPadPs) return false;
	return g_pad_seen.load() == 2; // keyboard / nothing: the last pad actually seen, never a guess
}
void SyncPadXbox() {
	// 1 / 0 forced by Tipo de mando; 2 = Automático: padIcons decides live from the pad in use (InputDevice).
	const int f = g_pad_forced.load();
	// 3 = Teclado forced: keyboard / mouse keys in the game's icons (padIcons WantSet).
	PortHooks::g_pad_xbox.store(f == 2 ? 1 : f == 1 ? 0 : f == 3 ? 3 : 2, std::memory_order_relaxed);
	(void)GameIconsXbox;
}
void ApplyPadType(const Settings& s) {
	g_pad_forced = s.pad_type == "playstation" ? 1 : s.pad_type == "xbox" ? 2 : s.pad_type == "teclado" ? 3 : 0;
	SyncPadXbox();
}
int PadKindOf(SDL_GamepadType type) {
	return type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5 ? 1 : 2;
}
// (kbm) Keyboard icons: forced by Tipo de mando = Teclado, or Automático and the keyboard / mouse touched last.
[[maybe_unused]] bool UsingKeyboard() {
	const int f = g_pad_forced.load();
	if (f != 0) return f == 3;
	return InputDevice::Active() == InputDevice::kKeyboard;
}
// The layout to show for a pad: the forced one, else the one in use, else Xbox (a PC's usual pad).
bool PadIsXbox() {
	const int f = g_pad_forced.load();
	if (f == 1 || f == 2) return f == 2;
	const int a = InputDevice::Active(); // (kbm) the device in use, live
	if (a == InputDevice::kPadPs || a == InputDevice::kPadXbox) return a == InputDevice::kPadXbox;
	return g_pad_seen.load() != 1;
}

// (kbm) Keyboard / mouse: the settings into the shared state hostInput.cpp reads (live in the game).
void ApplyKbm(const Settings& s) {
	InputDevice::g_kbm_enabled  = s.kbm != "0";
	InputDevice::g_mouse_sens   = std::clamp(static_cast<float>(std::atoi(s.mouse_sens.c_str())) / 100.0f, 0.1f, 5.0f);
	InputDevice::g_mouse_invert_y = s.mouse_invert == "1";
	InputDevice::SetMap(s.keymap);
}

// The rebindable actions (pad control names of hostInput.cpp) and the menu's labels.
struct KbmAction {
	const char* control;
	const char* label;
};
const KbmAction kKbmActions[] = {
    {"LeftStickUp", "Avanzar"}, {"LeftStickDown", "Retroceder"}, {"LeftStickLeft", "Izquierda"}, {"LeftStickRight", "Derecha"},
    {"Cross", "Cruz (A)"}, {"Circle", "Círculo (B)"}, {"Square", "Cuadrado (X)"}, {"Triangle", "Triángulo (Y)"},
    {"L1", "L1 (LB)"}, {"R1", "R1 (RB)"}, {"L2", "L2 (LT)"}, {"R2", "R2 (RT)"}, {"L3", "L3 (pulsar stick izq.)"},
    {"R3", "R3 (pulsar stick der.)"}, {"Up", "Cruceta arriba"}, {"Right", "Cruceta derecha"}, {"Down", "Cruceta abajo"},
    {"Left", "Cruceta izquierda"}, {"Options", "Options (Menú)"}, {"TouchPad", "Panel táctil (Vista)"},
};
constexpr int kKbmActionCount = static_cast<int>(sizeof(kKbmActions) / sizeof(kKbmActions[0]));

// The keys of one action: the user's (s.keymap) if any, else the defaults; "Mouse:Left" shown as "Ratón izq.".
std::string KbmKeysOf(const std::string& keymap, const char* control) {
	const auto collect = [control](std::string_view map) {
		std::string out;
		while (!map.empty()) {
			const auto end = map.find(';');
			const auto e   = map.substr(0, end);
			map            = end == std::string_view::npos ? std::string_view() : map.substr(end + 1);
			const auto eq  = e.find('=');
			if (eq == std::string_view::npos || e.substr(0, eq) != control) continue;
			std::string k(e.substr(eq + 1));
			if (k == "Mouse:Left") k = T("Ratón izq.");
			else if (k == "Mouse:Right") k = T("Ratón der.");
			else if (k == "Mouse:Middle") k = T("Rueda (clic)");
			else if (k == "Mouse:WheelUp") k = T("Rueda arriba");
			else if (k == "Mouse:WheelDown") k = T("Rueda abajo");
			else if (k == "Mouse:X1") k = T("Ratón 4");
			else if (k == "Mouse:X2") k = T("Ratón 5");
			out += (out.empty() ? "" : " / ") + k;
		}
		return out;
	};
	std::string mine = collect(keymap);
	return mine.empty() ? collect(InputDevice::kDefaultMap) : mine;
}

// Sets one action to one key in s.keymap (the other actions keep theirs; a key taken by another user entry moves).
void KbmBind(std::string* keymap, const char* control, const std::string& key) {
	std::string      out;
	std::string_view map = *keymap;
	while (!map.empty()) {
		const auto end = map.find(';');
		const auto e   = map.substr(0, end);
		map            = end == std::string_view::npos ? std::string_view() : map.substr(end + 1);
		const auto eq  = e.find('=');
		if (eq == std::string_view::npos || e.substr(0, eq) == control || e.substr(eq + 1) == key) continue;
		out += std::string(e) + ";";
	}
	out += std::string(control) + "=" + key;
	*keymap = out;
}

int g_rebind = -1; // the action waiting for a key (index in kKbmActions), -1 none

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
	bool                                    restart = false; // F1: "se aplica al reiniciar el juego" under the label
	bool                                    brand   = false; // values in the makers' colours (DLSS / XeSS / FSR)
	std::string                             value;           // action rows: the text shown on the right
	bool                                    slider  = false; // a slider over ordered items: no wrap, drag with the mouse
};

struct Tab {
	const char*      name;
	std::vector<Row> rows;
	int              icon = 5; // SectionIcon: 0 Imagen, 1 Calidad gráfica, 3 Pantalla, 4 Controles, 5 Sistema, 6 Juego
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

// A slider row (generic): `field` holds a number from lo to hi in steps of `step`, shown as "<n> <unit>". Left / right
// (keys, d-pad, stick) move one step without wrapping; the mouse drags the knob (launcher and F1).
Row SliderRow(const char* label, const char* tip, std::string* field, int lo, int hi, int step, const char* unit, std::function<void()> after = {}) {
	std::vector<Item> items;
	for (int v = lo; v <= hi; v += step) items.push_back({std::to_string(v), std::to_string(v) + " " + unit, true});
	Row r    = StrRow(label, tip, std::move(items), field, std::move(after));
	r.slider = true;
	return r;
}

// Slider: the item at fraction f (0..1) of the track; true when the value changed.
bool SliderSetFraction(Row& r, float f) {
	if (!r.slider || r.items.empty() || !r.enabled) return false;
	const int n   = static_cast<int>(r.items.size());
	const int idx = std::clamp(static_cast<int>(std::lround(std::clamp(f, 0.0f, 1.0f) * static_cast<float>(n - 1))), 0, n - 1);
	if (r.items[idx].id == r.get()) return false;
	r.set(r.items[idx].id);
	return true;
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

int IndexOf(const Row& r) {
	const std::string v = r.get ? r.get() : std::string();
	for (size_t i = 0; i < r.items.size(); i++)
		if (r.items[i].id == v) return static_cast<int>(i);
	return 0;
}

std::string ItemLabel(const Row& r, const std::string& id) {
	for (const auto& it: r.items)
		if (it.id == id) return it.label;
	return id;
}

// Actions of the launcher's Ajustes (nullptr in the game).
struct LauncherActions {
	std::function<void()> pick_folder;
	std::function<void()> reset;
	std::function<void()> precompile; // Precompilar shaders (wv-shaderprep.h)
	std::string           folder_text;
};

// `in_game`: the F1 menu (Imagen rows say they apply at the next start; no folder / reset rows).
std::vector<Tab> BuildTabs(Settings& s, const PcInfo& pc, bool in_game, const LauncherActions* la = nullptr) {
	std::vector<Tab> tabs;

	// (lanzador-ds) The Demon's Souls launcher's structure: Imagen (Resolución on top, then the upscaler and the frame
	// generation, then the screen), Calidad gráfica (the mode and the game's rows), Controles, Sistema. "Resolución" is the
	// only resolution row: the old "Resolución 3D" (target of the 3D and of the output, KYTY_WOLV_RES3D_WH /
	// KYTY_WOLV_TARGET_WH, res3dGuard) under a clear name; the output told to the game follows it (BuildLaunch).
	{
		Tab t {T("Imagen"), {}, 0};
		Row res = StrRow(T("Resolución"), T("La resolución del juego: la del 3D y la de salida. Con un reescalador, el 3D se dibuja por debajo y se sube a esta."),
		                 Items(kRes3d, kRes3dCount), &s.res3d, [&s] { s.graphics_mode = ModeOf(s); });
		res.restart = in_game;
		t.rows.push_back(res);
		std::vector<Item> ups;
		for (int i = 0; i < kUpscalerCount; i++) {
			const bool  ok   = UpscalerAvailable(kUpscalers[i], pc);
			std::string name = T(kUpscalers[i].label);
			if (!ok) name += std::string(" (") + T("solo NVIDIA") + ")";
			ups.push_back({kUpscalers[i].id, name, ok});
		}
		Row up   = StrRow(T("Reescalador"), T("Sustituye al reescalador del juego."), ups, &s.upscaler);
		up.brand = true;
		t.rows.push_back(up);
		const bool q_ok = UpscalerUsesPro(s.upscaler);
		Row q = StrRow(T("Calidad del reescalado"), T("Resolución a la que dibuja el juego bajo la elegida. Rendimiento: más FPS, menos nitidez."),
		               Items(kUpscaleQualities, kUpscaleQualityCount), &s.upscale_quality);
		q.enabled = q_ok;
		if (!q_ok) q.note = T("Elige un reescalador");
		t.rows.push_back(q);
		Row preset     = StrRow(T("Preset de DLSS"), T("Modelo de DLSS: K, L o M."), Items(kDlssPresets, kDlssPresetCount), &s.dlss_preset);
		preset.enabled = s.upscaler == "dlss" && pc.nvidia;
		if (!pc.nvidia) preset.note = T("Solo gráficas NVIDIA");
		else if (s.upscaler != "dlss") preset.note = T("Solo con el reescalador NVIDIA DLSS");
		t.rows.push_back(preset);
		Row sharp     = StrRow(T("Nitidez"), T("La nitidez del reescalador."), Items(kSharpness, kSharpnessCount), &s.sharpness);
		sharp.enabled = q_ok;
		if (!sharp.enabled) sharp.note = T("Elige un reescalador");
		t.rows.push_back(sharp);
		std::vector<Item> techs;
		for (int i = 0; i < kFrameGenTechCount; i++) {
			const bool  ok   = FrameGenAvailable(kFrameGenTechs[i], pc);
			std::string name = T(kFrameGenTechs[i].label);
			if (!ok) name += std::string(" (") + T("solo NVIDIA") + ")";
			techs.push_back({kFrameGenTechs[i].id, name, ok});
		}
		Row tech   = StrRow(T("Frame generation"), T("Genera fotogramas intermedios. En el juego, el menú F1 la enciende y apaga."), techs, &s.framegen);
		tech.brand = true;
		t.rows.push_back(tech);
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
		t.rows.push_back(BoolRow(T("Pantalla completa"), T("Ventana sin bordes a pantalla completa. F11 o Alt+Intro la cambian en el juego. Teclas: F1 menú, F8 métricas, F10 perfilador."), &s.fullscreen));
		t.rows.push_back(StrRow(T("Resolución de la ventana"), T("El tamaño en modo ventana."), Items(kWindowSizes, kWindowSizeCount), &s.window_size));
		t.rows.push_back(StrRow(T("Sincronización vertical"), T("Sí: sin cortes de imagen, algo más de retraso. Sin límite: el menor retraso, con cortes."),
		                        Items(kPresentModes, kPresentModeCount), &s.present_mode));
		t.rows.push_back(BoolRow(T("Ocultar el cursor"), T("Oculta el cursor del ratón tras 2 segundos quieto."), &s.hide_cursor));
		t.rows.push_back(BoolRow(T("Modo PS5 Pro"), T("Modo PS5 Pro del juego (PSSR), para los reescaladores. Aviso: puede cerrar el juego al arrancar."), &s.ps5_pro, [&s] { SetUpscalePro(s.ps5_pro); }));
		tabs.push_back(std::move(t));
	}
	// Calidad gráfica: the graphics mode, ray tracing and the game's own settings (commandline.txt)
	{
		Tab               t {T("Calidad gráfica"), {}, 1};
		std::vector<Item> modes;
		for (int i = 0; i < kGraphicsModeCount; i++) modes.push_back({kGraphicsModes[i].id, T(kGraphicsModes[i].label), true});
		modes.push_back({"personalizado", T("Personalizado"), false});
		Row mode = StrRow(T("Modo gráfico"), T("Pone las filas de calidad y la resolución de una vez. No toca el reescalador, FPS ni frame generation."), modes,
		                  &s.graphics_mode);
		mode.set     = [&s](const std::string& v) { ApplyGraphicsMode(&s, v); };
		mode.get     = [&s] { return ModeOf(s); };
		mode.restart = in_game;
		t.rows.push_back(mode);
		Row rt = BoolRow(T("Ray tracing"), T("Ray tracing del juego. No: lo quita entero (reflejos, sombras, AO y BVH); usa SSR y sombras normales."), &s.raytracing);
		rt.restart = in_game;
		t.rows.push_back(rt);
		for (int i = 0; i < kImageRowCount; i++) {
			std::vector<Item> lv;
			for (int k = 0; k < kLevelCount; k++)
				lv.push_back({kLevelIds[k], std::string(T(kLevelNames[k])) + "  \xC2\xB7  " + kImageRows[i].shown[k], true});
			Row r     = StrRow(T(kImageRows[i].label), T(kImageRows[i].tip), lv, &s.image[i], [&s] { s.graphics_mode = ModeOf(s); });
			r.restart = in_game;
			t.rows.push_back(r);
		}
		tabs.push_back(std::move(t));
	}
	// Controles
	{
		Tab t {T("Controles"), {}, 4};
		Row pad = StrRow(T("Tipo de mando"), T("Los botones que se muestran. Automático: los del mando conectado (Xbox o PlayStation)."), Items(kPadTypes, kPadTypeCount),
		                 &s.pad_type, [&s] { ApplyPadType(s); });
		t.rows.push_back(pad);
		// (kbm) keyboard / mouse
		t.rows.push_back(StrRow(T("Teclado y ratón"), T("Jugar con teclado y ratón (WASD y ratón para la cámara). El último que toques, mando o teclado, manda."),
		                        Items(kYesNo, kYesNoCount), &s.kbm, [&s] { ApplyKbm(s); }));
		t.rows.push_back(SliderRow(T("Sensibilidad del ratón"), T("Velocidad de la cámara con el ratón. Sin aceleración."), &s.mouse_sens, 20, 300, 10, "%",
		                           [&s] { ApplyKbm(s); }));
		t.rows.push_back(StrRow(T("Invertir ratón vertical"), T("Mover el ratón hacia arriba mira hacia abajo."), Items(kYesNo, kYesNoCount), &s.mouse_invert,
		                        [&s] { ApplyKbm(s); }));
		for (int i = 0; in_game && i < kKbmActionCount; i++) { // rebinding: F1 menu in the game
			Row r;
			r.label  = T(kKbmActions[i].label);
			r.tip    = T("Intro / clic: pulsa la tecla o botón del ratón nuevo. Esc: cancelar.");
			r.value  = g_rebind == i ? std::string(T("Pulsa una tecla...")) : KbmKeysOf(s.keymap, kKbmActions[i].control);
			r.action = [i] {
				g_rebind                 = i;
				InputDevice::g_rebinding = true;
			};
			t.rows.push_back(r);
		}
		{
			Row r;
			r.label  = T("Restablecer teclas");
			r.tip    = T("Vuelve a las teclas por defecto.");
			r.action = [&s] {
				s.keymap.clear();
				ApplyKbm(s);
			};
			t.rows.push_back(r);
		}
		t.rows.push_back(StrRow(T("Vibración del mando"), T("La fuerza de la vibración. Select (o Tab) = panel táctil."), Items(kPercent, kPercentCount), &s.vibration));
		t.rows.push_back(StrRow(T("Volumen del altavoz del mando"), T("El altavoz del DualSense."), Items(kPercent, kPercentCount), &s.pad_volume));
		t.rows.push_back(SliderRow(T("Volumen del juego"), T("Sube el sonido del juego por encima del máximo, con limitador para que no distorsione."), &s.game_volume, 0, 300, 5, "%"));
		tabs.push_back(std::move(t));
	}
	// Sistema
	{
		Tab t {T("Sistema"), {}, 5};
		if (la != nullptr && la->pick_folder) {
			Row f;
			f.label  = T("Carpeta del juego");
			f.tip    = T("La carpeta con eboot.bin. Pide confirmación antes de cambiarla.");
			f.action = la->pick_folder;
			f.value  = la->folder_text;
			t.rows.push_back(f);
		}
		t.rows.push_back(StrRow(T("Idioma del juego"), T("El idioma de la consola: textos y voces del juego."), Items(kGameLanguages, kGameLanguageCount), &s.game_language));
		std::vector<Item> langs;
		langs.push_back({"auto", T("Automático (idioma de Windows)"), true});
		for (int i = 0; i < I18n::kMenuLanguageCount; i++)
			langs.push_back({I18n::kMenuLanguages[i], Ui::HasGlyphsFor(I18n::kMenuLanguageNames[i]) ? I18n::kMenuLanguageNames[i] : I18n::kMenuLanguageLatin[i], true});
		Row menu = StrRow(T("Idioma del menú"), T("El idioma de este menú."), langs, &s.menu_language, [&s] { I18n::SetLanguageAuto(s.menu_language); });
		menu.get = [&s] { return s.menu_language.empty() ? std::string("auto") : s.menu_language; };
		t.rows.push_back(menu);
		if (la != nullptr && la->precompile) {
			Row r;
			r.label  = T("Precompilar shaders");
			r.tip    = T("Prepara los shaders del juego para tu tarjeta gráfica y su driver (sin tirones al jugar). Se hace solo al abrir el lanzador si hay algo nuevo; con esto, otra vez. Puedes jugar mientras: al pulsar JUGAR se guarda lo hecho y el juego termina el resto en su pantalla de carga.");
			r.action = la->precompile;
			t.rows.push_back(r);
		}
		if (la != nullptr) {
			static const Choice kFx[] = {{"alto", "Alto"}, {"bajo", "Bajo"}, {"apagado", "Apagado"}};
			t.rows.push_back(StrRow(T("Efectos del lanzador"), T("Humo, brasas, polvo en la luz y el fondo animado. Bajo: menos capas y partículas. Apagado: imagen quieta."), Items(kFx, 3), &s.launcher_fx));
			static const Choice kSide[] = {{"derecha", "Derecha"}, {"izquierda", "Izquierda"}, {"auto", "Automático"}};
			t.rows.push_back(StrRow(T("Posición del menú"), T("Lado del menú y del panel de opciones. Auto: el lado contrario al personaje del fondo."), Items(kSide, 3), &s.menu_side));
		}
		t.rows.push_back(BoolRow(T("Saltar el lanzador"), T("Wolverine.exe va directo al juego. Para volver: saltar_lanzador=0 en settings.ini."), &s.skip_launcher));
		{
			Row r     = BoolRow(T("Saltar intro"), T("Sin los vídeos de logos y avisos del arranque: directo al menú principal."), &s.skip_intro);
			r.restart = in_game;
			t.rows.push_back(r);
		}
		t.rows.push_back(StrRow(T("Frecuencia de la consola"), T("La frecuencia vblank de la PS5 virtual."), Items(kVblank, kVblankCount), &s.vblank));
		if (la != nullptr && la->reset) {
			Row r;
			r.label  = T("Restablecer ajustes");
			r.tip    = T("Todo como recién instalado, salvo la carpeta del juego y el idioma del menú. Pide confirmación.");
			r.action = la->reset;
			t.rows.push_back(r);
		}
		tabs.push_back(std::move(t));
	}
	(void)in_game;

	// Every change: one line in wolverine-ajustes.log (and stdout), "seccion > fila: antes -> despues".
	for (auto& t: tabs) {
		for (auto& r: t.rows) {
			if (!r.set) continue;
			auto        inner = r.set;
			const Row   view  = r; // its get and items (the settings outlive the frame)
			std::string where = std::string(t.name) + " > " + r.label;
			r.set             = [inner, view, where](const std::string& v) {
                const std::string before = view.get();
                inner(v);
                const std::string after = view.get();
                if (before != after) LogAjuste(where + ": " + ItemLabel(view, before) + " -> " + ItemLabel(view, after));
			};
		}
	}
	return tabs;
}

// The next enabled item (dir -1 / +1), wrapping.
void Step(Row& r, int dir) {
	if (r.items.empty() || !r.enabled) return;
	const int n = static_cast<int>(r.items.size());
	int       i = IndexOf(r);
	if (r.slider) {
		const int j = std::clamp(i + dir, 0, n - 1);
		if (j != i && r.items[j].enabled) r.set(r.items[j].id);
		return;
	}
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
	ImFont*     text  = nullptr; // Segoe UI
	ImFont*     semi  = nullptr; // Segoe UI Semibold: labels, buttons
	ImFont*     title = nullptr; // Bahnschrift: titles
	std::string cjk;             // the CJK language whose Windows font is merged into the three (ja / zh / ko), if any
};

// Japanese, Chinese and Korean need a Windows CJK font, merged into the three fonts as a fallback for the glyphs they
// lack (Segoe UI and Bahnschrift already cover Latin, Polish and Cyrillic). Only the active language's font is loaded,
// once per process (one buffer shared by the three fonts and both ImGui contexts), and ImGui 1.92 bakes only the glyphs
// drawn, at the sizes drawn: no 20 000-glyph atlas.
const char* const* CjkFontFiles(const std::string& lang, size_t* count) {
	static const char* const ja[] = {"YuGothM.ttc", "YuGothR.ttc", "meiryo.ttc", "msgothic.ttc"};
	static const char* const zh[] = {"msyh.ttc", "msyh.ttf", "simhei.ttf", "simsun.ttc"};
	static const char* const ko[] = {"malgun.ttf", "gulim.ttc"};
	if (lang == "ja") return *count = std::size(ja), ja;
	if (lang == "zh") return *count = std::size(zh), zh;
	if (lang == "ko") return *count = std::size(ko), ko;
	*count = 0;
	return nullptr;
}

// Merges the active CJK language's Windows font into `dst` (once per font and language). `*done`: the language done.
void MergeCjkInto(ImGuiIO& io, ImFont* dst, std::string* done) {
	const std::string lang = I18n::Language();
	if (dst == nullptr || !I18n::IsCjk(lang.c_str()) || *done == lang) return;
	*done = lang; // tried: a missing font is not looked for again
	static std::unordered_map<std::string, std::vector<char>> loaded; // lang -> the font file, kept for the atlases' lifetime
	auto it = loaded.find(lang);
	if (it == loaded.end()) {
		size_t             n     = 0;
		const char* const* files = CjkFontFiles(lang, &n);
		const std::string  path  = WindowsFont(files, n);
		std::vector<char>  bytes;
		if (!path.empty()) {
			std::ifstream in(std::filesystem::u8path(path), std::ios::binary);
			bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
		}
		it = loaded.emplace(lang, std::move(bytes)).first;
	}
	if (it->second.empty()) return;
	ImFontConfig cfg;
	cfg.MergeMode            = true;
	cfg.DstFont              = dst;
	cfg.FontDataOwnedByAtlas = false;
	cfg.Flags |= ImFontFlags_NoLoadError;
	io.Fonts->AddFontFromMemoryTTF(it->second.data(), static_cast<int>(it->second.size()), 0.0f, &cfg);
}

void MergeCjk(ImGuiIO& io, Fonts* f) {
	const std::string lang = I18n::Language();
	if (!I18n::IsCjk(lang.c_str()) || f->cjk == lang) return;
	std::string d1 = f->cjk, d2 = f->cjk, d3 = f->cjk;
	MergeCjkInto(io, f->text, &d1);
	if (f->semi != f->text) MergeCjkInto(io, f->semi, &d2);
	if (f->title != f->semi && f->title != f->text) MergeCjkInto(io, f->title, &d3);
	f->cjk = lang;
}

// Whether the current fonts can draw `utf8`'s first letter (a language's own name in the menu-language list).
bool HasGlyphsFor(const char* utf8);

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
	MergeCjk(io, &f);
	return f;
}

Fonts g_fonts;

bool HasGlyphsFor(const char* utf8) {
	unsigned int c = 0;
	ImTextCharFromUtf8(&c, utf8, nullptr);
	if (c < 0x2E80u) return true; // Latin, Cyrillic: Segoe UI
	ImFont* f = g_fonts.text != nullptr ? g_fonts.text : ImGui::GetFont();
	return f != nullptr && f->IsGlyphInFont(static_cast<ImWchar>(c));
}
float g_unit  = 1.0f;  // 1 at 1080p
float g_time  = 0.0f;  // seconds
float g_dt    = 1.0f / 60.0f;
float g_alpha = 1.0f;  // the whole screen's fade (multiplies every color)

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

// ---- Curves (the Demon's Souls launcher's: EaseOut cubic for focus and values, EaseOutQuint for entries and lists,
// EaseIn for exits, Ease (smoothstep) for slow fades) ----
float EaseOutQuint(float t) {
	t             = Style::Clamp01(t);
	const float u = 1.0f - t;
	return 1.0f - u * u * u * u * u;
}
float EaseIn(float t) {
	t = Style::Clamp01(t);
	return t * t * t;
}
float Ease(float t) {
	t = Style::Clamp01(t);
	return t * t * (3.0f - 2.0f * t);
}

// The makers' colours in the upscaler / frame generation lists: NVIDIA / DLSS green, Intel / XeSS blue, AMD / FSR red,
// the game's own output grey.
ImVec4 BrandColor(const std::string& text, const ImVec4& other) {
	const auto has = [&](const char* k) { return text.find(k) != std::string::npos; };
	if (has("NVIDIA") || has("DLSS")) return {0.46f, 0.73f, 0.0f, 1.0f};
	if (has("Intel") || has("XeSS")) return {0.27f, 0.63f, 1.0f, 1.0f};
	if (has("AMD") || has("FSR")) return {0.93f, 0.27f, 0.27f, 1.0f};
	if (has("juego") || has("game") || has("jogo") || has("jeu") || has("gioco") || has("Spiel") || has("ゲーム") || has("游戏") || has("게임") || has("игры") || has("gry")) return {0.70f, 0.70f, 0.70f, 1.0f};
	return other;
}

// ---- The button glyphs of the last device used (keyboard / mouse, Xbox pad, PlayStation pad) ----
enum class Device { Keyboard, Xbox, PlayStation };
Device g_device = Device::Keyboard;
enum class Btn { Accept, Back, SecPrev, SecNext, Change };

float KeyCap(ImDrawList* dl, ImVec2 at, float h, const char* text, float a) {
	const float  fs = std::round(h * 0.52f);
	const ImVec2 ts = TextSize(g_fonts.semi, fs, text);
	const float  w  = std::max(h, ts.x + h * 0.6f);
	Style::ChamferFill(dl, at, ImVec2(at.x + w, at.y + h), h * 0.18f, C(ImVec4(0.09f, 0.09f, 0.10f, 0.95f), a));
	Style::ChamferStroke(dl, at, ImVec2(at.x + w, at.y + h), h * 0.18f, C(Style::kSteel, a), std::max(1.0f, U(1.2f)));
	Text(dl, g_fonts.semi, fs, ImVec2(at.x + (w - ts.x) * 0.5f, at.y + (h - ts.y) * 0.5f), C(Style::kText, a), text);
	return w;
}

// Draws the glyph with its left edge at `at` (h tall); returns its width.
float Glyph(ImDrawList* dl, Btn b, ImVec2 at, float h, float a) {
	const float  r = h * 0.5f;
	const ImVec2 c {at.x + r, at.y + r};
	const float  th = std::max(1.5f, h * 0.09f);
	if (b == Btn::Change) {
		// left / right: two small caps (keyboard) or the D-pad's sides (pads)
		if (g_device == Device::Keyboard) {
			float w = KeyCap(dl, at, h, " ", a);
			dl->AddTriangleFilled(ImVec2(at.x + w * 0.32f, c.y), ImVec2(at.x + w * 0.62f, c.y - h * 0.2f), ImVec2(at.x + w * 0.62f, c.y + h * 0.2f), C(Style::kAmber, a));
			const float x = at.x + w + U(4);
			const float w2 = KeyCap(dl, ImVec2(x, at.y), h, " ", a);
			dl->AddTriangleFilled(ImVec2(x + w2 * 0.68f, c.y), ImVec2(x + w2 * 0.38f, c.y - h * 0.2f), ImVec2(x + w2 * 0.38f, c.y + h * 0.2f), C(Style::kAmber, a));
			return w + U(4) + w2;
		}
		const float s = h * 0.30f;
		dl->AddRectFilled(ImVec2(c.x - s * 0.5f, at.y), ImVec2(c.x + s * 0.5f, at.y + h), C(Style::kSteel, a), U(2));
		dl->AddRectFilled(ImVec2(at.x, c.y - s * 0.5f), ImVec2(at.x + h, c.y + s * 0.5f), C(Style::kSteel, a), U(2));
		dl->AddRectFilled(ImVec2(at.x, c.y - s * 0.5f), ImVec2(at.x + s, c.y + s * 0.5f), C(Style::kAmber, a), U(2));
		dl->AddRectFilled(ImVec2(at.x + h - s, c.y - s * 0.5f), ImVec2(at.x + h, c.y + s * 0.5f), C(Style::kAmber, a), U(2));
		return h;
	}
	if (g_device == Device::Keyboard) {
		const char* t = b == Btn::Accept ? T("Intro") : b == Btn::Back ? "Esc" : b == Btn::SecPrev ? "Q" : "E";
		return KeyCap(dl, at, h, t, a);
	}
	if (b == Btn::SecPrev || b == Btn::SecNext) {
		const char* t = g_device == Device::Xbox ? (b == Btn::SecPrev ? "LB" : "RB") : (b == Btn::SecPrev ? "L1" : "R1");
		const float fs = std::round(h * 0.50f);
		const ImVec2 ts = TextSize(g_fonts.semi, fs, t);
		const float  w  = ts.x + h * 0.7f;
		dl->AddRectFilled(at, ImVec2(at.x + w, at.y + h), C(ImVec4(0.10f, 0.10f, 0.11f, 0.95f), a), h * 0.45f);
		dl->AddRect(at, ImVec2(at.x + w, at.y + h), C(Style::kSteel, a), h * 0.45f, 0, std::max(1.0f, U(1.2f)));
		Text(dl, g_fonts.semi, fs, ImVec2(at.x + (w - ts.x) * 0.5f, at.y + (h - ts.y) * 0.5f), C(Style::kText, a), t);
		return w;
	}
	dl->AddCircleFilled(c, r, C(ImVec4(0.08f, 0.08f, 0.09f, 0.95f), a), 24);
	if (g_device == Device::Xbox) {
		const ImVec4 col = b == Btn::Accept ? ImVec4(0.40f, 0.75f, 0.25f, 1.0f) : ImVec4(0.90f, 0.25f, 0.22f, 1.0f);
		dl->AddCircle(c, r - th * 0.5f, C(col, a), 24, th);
		const char*  t  = b == Btn::Accept ? "A" : "B";
		const float  fs = std::round(h * 0.58f);
		const ImVec2 ts = TextSize(g_fonts.semi, fs, t);
		Text(dl, g_fonts.semi, fs, ImVec2(c.x - ts.x * 0.5f, c.y - ts.y * 0.5f), C(col, a), t);
	} else {
		dl->AddCircle(c, r - th * 0.5f, C(Style::kSteel, a), 24, th);
		const float s = r * 0.42f;
		if (b == Btn::Accept) {
			const ImU32 col = C(ImVec4(0.50f, 0.65f, 1.0f, 1.0f), a);
			dl->AddLine(ImVec2(c.x - s, c.y - s), ImVec2(c.x + s, c.y + s), col, th);
			dl->AddLine(ImVec2(c.x + s, c.y - s), ImVec2(c.x - s, c.y + s), col, th);
		} else {
			dl->AddCircle(c, s, C(ImVec4(1.0f, 0.40f, 0.42f, 1.0f), a), 20, th);
		}
	}
	return h;
}

// A hint (glyph + text) from x; returns the next x.
float Hint(ImDrawList* dl, std::initializer_list<Btn> btns, const char* text, ImVec2 at, float a) {
	const float h = U(26);
	float       x = at.x;
	for (Btn b: btns) x += Glyph(dl, b, ImVec2(x, at.y), h, a) + U(4);
	const float  fs = Px(16);
	const ImVec2 ts = TextSize(g_fonts.text, fs, text);
	Text(dl, g_fonts.text, fs, ImVec2(x + U(4), at.y + (h - ts.y) * 0.5f), C(Style::kTextDim, a), text);
	return x + U(4) + ts.x + U(26);
}

// ---- A section's icon (code-drawn, nothing from the game) ----
void SectionIcon(ImDrawList* dl, int i, ImVec2 c, float s, ImU32 col) {
	const float t = std::max(1.2f, s * 0.09f), h = s * 0.5f;
	switch (i) {
		case 0: // Imagen: a frame with a mountain
			dl->AddRect(ImVec2(c.x - h, c.y - h * 0.75f), ImVec2(c.x + h, c.y + h * 0.75f), col, U(2), 0, t);
			dl->AddTriangleFilled(ImVec2(c.x - h * 0.7f, c.y + h * 0.55f), ImVec2(c.x - h * 0.1f, c.y - h * 0.25f), ImVec2(c.x + h * 0.5f, c.y + h * 0.55f), col);
			dl->AddCircleFilled(ImVec2(c.x + h * 0.45f, c.y - h * 0.35f), h * 0.16f, col);
			break;
		case 1: // Reescalado: a small square growing into a big one
			dl->AddRect(ImVec2(c.x - h, c.y - h), ImVec2(c.x + h, c.y + h), col, U(2), 0, t);
			dl->AddRectFilled(ImVec2(c.x - h * 0.75f, c.y + h * 0.05f), ImVec2(c.x - h * 0.05f, c.y + h * 0.75f), col);
			dl->AddLine(ImVec2(c.x + h * 0.05f, c.y - h * 0.05f), ImVec2(c.x + h * 0.65f, c.y - h * 0.65f), col, t);
			dl->AddTriangleFilled(ImVec2(c.x + h * 0.75f, c.y - h * 0.75f), ImVec2(c.x + h * 0.25f, c.y - h * 0.7f), ImVec2(c.x + h * 0.7f, c.y - h * 0.25f), col);
			break;
		case 2: // Frame generation: frames one behind the other
			for (int k = 2; k >= 0; k--) {
				const float o = (k - 1) * h * 0.35f;
				dl->AddRectFilled(ImVec2(c.x - h * 0.6f + o, c.y - h * 0.6f - o), ImVec2(c.x + h * 0.6f + o, c.y + h * 0.6f - o), IM_COL32(12, 12, 14, 255));
				dl->AddRect(ImVec2(c.x - h * 0.6f + o, c.y - h * 0.6f - o), ImVec2(c.x + h * 0.6f + o, c.y + h * 0.6f - o), col, U(1.5f), 0, t);
			}
			break;
		case 3: // Pantalla: a monitor
			dl->AddRect(ImVec2(c.x - h, c.y - h * 0.7f), ImVec2(c.x + h, c.y + h * 0.4f), col, U(2), 0, t);
			dl->AddLine(ImVec2(c.x, c.y + h * 0.4f), ImVec2(c.x, c.y + h * 0.75f), col, t);
			dl->AddLine(ImVec2(c.x - h * 0.45f, c.y + h * 0.8f), ImVec2(c.x + h * 0.45f, c.y + h * 0.8f), col, t);
			break;
		case 4: // Mandos: a pad
			dl->AddRect(ImVec2(c.x - h, c.y - h * 0.5f), ImVec2(c.x + h, c.y + h * 0.55f), col, h * 0.45f, 0, t);
			dl->AddLine(ImVec2(c.x - h * 0.6f, c.y), ImVec2(c.x - h * 0.2f, c.y), col, t);
			dl->AddLine(ImVec2(c.x - h * 0.4f, c.y - h * 0.2f), ImVec2(c.x - h * 0.4f, c.y + h * 0.2f), col, t);
			dl->AddCircleFilled(ImVec2(c.x + h * 0.45f, c.y - h * 0.08f), h * 0.12f, col);
			dl->AddCircleFilled(ImVec2(c.x + h * 0.25f, c.y + h * 0.15f), h * 0.12f, col);
			break;
		default: // Ajustes: a gear
			for (int k = 0; k < 8; k++) {
				const float an = k * 3.14159265f / 4.0f;
				dl->AddLine(ImVec2(c.x + std::cos(an) * h * 0.55f, c.y + std::sin(an) * h * 0.55f), ImVec2(c.x + std::cos(an) * h * 0.95f, c.y + std::sin(an) * h * 0.95f), col,
				            t * 1.6f);
			}
			dl->AddCircle(c, h * 0.6f, col, 20, t);
			dl->AddCircle(c, h * 0.22f, col, 12, t);
			break;
	}
}

// ---- The drop-down list of a row: unfolds from the value (down, or up without room; EaseOutQuint), the highlight
// slides to the hovered / focused value, the chosen one carries a check; brand: the makers' colours. ----
float g_list_t = 0.0f; // when the open list opened (one at a time)

bool ListPopup(Row& r, ImVec2 at, ImVec2 size, float a) {
	bool         changed = false;
	const int    cur     = IndexOf(r);
	const ImVec2 p1 {at.x + size.x, at.y + size.y};
	const float  ih    = U(40);
	const float  full  = ih * static_cast<float>(r.items.size()) + U(12);
	const float  below = ImGui::GetIO().DisplaySize.y - p1.y - U(10);
	const bool   up    = below < full && at.y - U(4) > below;
	const float  room  = std::max(ih + U(12), up ? at.y - U(14) : below);
	const float  shown = std::min(full, room);
	const float  t     = EaseOutQuint((g_time - g_list_t) / 0.26f);
	const float  hcur  = std::max(1.0f, shown * t);
	ImGui::SetNextWindowPos(up ? ImVec2(at.x, at.y - U(4) - hcur) : ImVec2(at.x, p1.y + U(4)));
	ImGui::SetNextWindowSize(ImVec2(size.x, hcur));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
	ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0, 0, 0, 0));
	if (ImGui::BeginPopup("##ddpop", ImGuiWindowFlags_NoSavedSettings | (full > shown ? ImGuiWindowFlags_None : ImGuiWindowFlags_NoScrollbar))) {
		ImDrawList*  pdl = ImGui::GetWindowDrawList();
		const ImVec2 w0  = ImGui::GetWindowPos();
		const ImVec2 w1 {w0.x + size.x, w0.y + hcur};
		pdl->PushClipRectFullScreen();
		pdl->AddRectFilled(ImVec2(w0.x + U(6), w0.y + U(8)), ImVec2(w1.x + U(6), w1.y + U(8)), C(Style::kBlack, 0.45f * t)); // shadow
		Style::ChamferFill(pdl, w0, w1, U(8), C(ImVec4(0.05f, 0.052f, 0.06f, 0.98f), t));
		Style::ChamferStroke(pdl, w0, w1, U(8), C(Style::kAmberDim, t), std::max(1.0f, U(1.5f)));
		pdl->PopClipRect();
		float        mark_target = -1.0f;
		const float  sy          = ImGui::GetScrollY();
		const ImVec2 list0 {w0.x, w0.y + U(6) - sy};
		for (int i = 0; i < static_cast<int>(r.items.size()); i++) {
			const Item&  it = r.items[i];
			const ImVec2 i0 {list0.x + U(6), list0.y + ih * static_cast<float>(i)};
			ImGui::PushID(i);
			ImGui::SetCursorScreenPos(i0);
			ImGui::BeginDisabled(!it.enabled);
			if (ImGui::InvisibleButton("##it", ImVec2(size.x - U(12) - (full > shown ? ImGui::GetStyle().ScrollbarSize : 0.0f), ih)) && it.enabled) {
				if (i != cur) {
					r.set(it.id);
					changed = true;
				}
				ImGui::CloseCurrentPopup();
			}
			if (i == cur && ImGui::IsWindowAppearing()) {
				ImGui::SetItemDefaultFocus();
				ImGui::SetScrollHereY(0.5f);
			}
			const bool ih_hot = it.enabled && (ImGui::IsItemHovered() || ImGui::IsItemFocused());
			ImGui::EndDisabled();
			if (ih_hot) mark_target = i0.y;
			ImGui::PopID();
			const float  ia = t * Style::Clamp01((g_time - g_list_t) / 0.26f * static_cast<float>(r.items.size()) - static_cast<float>(i) * 0.6f + 1.0f);
			const ImVec4 base = r.brand ? BrandColor(it.label, Style::kText) : Style::kText;
			const ImVec4 tc   = !it.enabled ? Style::kDisabled : (i == cur ? (r.brand ? base : Style::kAmber) : base);
			const ImVec2 its  = TextSize(g_fonts.semi, Px(18), it.label.c_str());
			Text(pdl, g_fonts.semi, Px(18), ImVec2(i0.x + U(16) + (1.0f - ia) * U(14), i0.y + (ih - its.y) * 0.5f), C(tc, ia), it.label.c_str());
			if (i == cur) Check(pdl, ImVec2(w1.x - U(26), i0.y + ih * 0.5f), U(7), 1.0f, C(Style::kAmber, ia), std::max(1.5f, U(2.2f)));
		}
		if (mark_target >= 0.0f) {
			const float y = Anim(ImGui::GetID("##mark"), mark_target, 22.0f);
			pdl->AddRectFilled(ImVec2(w0.x + U(6), y), ImVec2(w1.x - U(6), y + ih), C(Style::kAmber, 0.13f * t));
			pdl->AddRectFilled(ImVec2(w0.x + U(6), y + U(6)), ImVec2(w0.x + U(9), y + ih - U(6)), C(Style::kRed, t));
		}
		ImGui::SetCursorScreenPos(ImVec2(list0.x, list0.y + full - U(6)));
		ImGui::Dummy(ImVec2(1, 0));
		ImGui::EndPopup();
	}
	ImGui::PopStyleColor();
	ImGui::PopStyleVar(4);
	return changed;
}

// ---- A row (the Demon's Souls launcher's LChoice / SelectorRow): the name on the left, on the right the value between
// two arrows. Left / right (keys, D-pad, a click on an arrow) change it; a click / Cross / Enter opens the list (Sí / No
// rows flip). The focus underline grows from the centre (EaseOut), a changed value slides in from its side (180 ms).
// Returns true when the value changed. *hot: hovered or focused (the help box shows it). ----
struct RowAnim {
	int   last = -1;
	float t    = -10.0f;
	int   dir  = 0;
};
std::unordered_map<ImGuiID, RowAnim> g_row_anim;

bool ValueRow(Row& r, ImVec2 at, float w, float a, bool focus_me, bool* hot) {
	const bool has_note = !r.enabled && r.note[0] != '\0';
	const float rh      = U(has_note ? 68 : 56);
	ImGui::PushID(r.label);
	ImGui::SetCursorScreenPos(at);
	if (focus_me) ImGui::SetKeyboardFocusHere();
	ImGui::BeginDisabled(!r.enabled);
	const bool    clicked = ImGui::InvisibleButton("##row", ImVec2(w, rh));
	const ImGuiID id      = ImGui::GetItemID();
	const bool    focused = r.enabled && ImGui::IsItemFocused();
	const bool    hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
	ImGui::EndDisabled();
	*hot = focused || hovered;
	const float  vw = std::min(U(360), w * 0.46f);
	const ImVec2 v0 {at.x + w - vw - U(12), at.y + U(8)}, v1 {at.x + w - U(12), at.y + rh - U(8)};
	const bool   list_row = !r.items.empty() && !IsBool(r) && !r.slider;
	// slider: the track in the value box, the number on its right
	const float  sl0 = v0.x + U(18), sl1 = v1.x - U(84);
	int          step     = 0;
	bool         changed  = false;
	if (focused && !r.items.empty()) {
		for (ImGuiKey k: {ImGuiKey_LeftArrow, ImGuiKey_RightArrow, ImGuiKey_GamepadDpadLeft, ImGuiKey_GamepadDpadRight, ImGuiKey_GamepadLStickLeft,
		                  ImGuiKey_GamepadLStickRight})
			ImGui::SetKeyOwner(k, id);
		if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadLeft) || ImGui::IsKeyPressed(ImGuiKey_GamepadLStickLeft)) step = -1;
		if (ImGui::IsKeyPressed(ImGuiKey_RightArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadRight) || ImGui::IsKeyPressed(ImGuiKey_GamepadLStickRight)) step = +1;
	}
	bool slider_drag = false;
	if (r.slider && r.enabled && ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
		const ImVec2 mp = ImGui::GetIO().MousePos;
		static ImGuiID grabbed = 0;
		if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) grabbed = mp.x >= v0.x && mp.x <= v1.x ? id : 0;
		if (grabbed == id) {
			slider_drag = true;
			if (SliderSetFraction(r, (mp.x - sl0) / std::max(1.0f, sl1 - sl0))) changed = true;
		}
	}
	if (clicked && r.enabled && r.slider) {
		// a click outside the track: nothing (the keys / pad move it)
	} else if (clicked && r.enabled) {
		const float mx = ImGui::GetIO().MousePos.x;
		const bool  by_mouse = ImGui::IsMouseReleased(ImGuiMouseButton_Left);
		if (r.action) r.action();
		else if (by_mouse && !r.items.empty() && mx >= v0.x && mx < v0.x + U(34)) step = -1;
		else if (by_mouse && !r.items.empty() && mx > v1.x - U(34) && mx <= v1.x) step = +1;
		else if (IsBool(r)) step = +1;
		else if (list_row && r.items.size() > 1) {
			ImGui::OpenPopup("##ddpop");
			g_list_t = g_time;
		}
	}
	if (step != 0 && r.enabled) {
		const std::string before = r.get();
		Step(r, step);
		changed = r.get() != before;
	}

	ImDrawList* dl = ImGui::GetWindowDrawList();
	const bool  open = ImGui::IsPopupOpen("##ddpop");
	const float h    = Anim(id, *hot || open ? 1.0f : 0.0f, 12.0f);
	const float fv   = EaseOut(h);
	const float al   = a * (r.enabled ? 1.0f : 0.45f);
	if (h > 0.01f) {
		dl->AddRectFilledMultiColor(at, ImVec2(at.x + w, at.y + rh), C(Style::kAmber, 0.10f * h * a), C(Style::kAmber, 0.0f), C(Style::kAmber, 0.0f),
		                            C(Style::kAmber, 0.10f * h * a));
		dl->AddRectFilled(at, ImVec2(at.x + U(3), at.y + rh), C(Style::kRed, h * a));
		// the underline grows from the centre, a bright point at its middle
		const float cx = at.x + w * 0.5f, hw = w * 0.5f * fv, by = at.y + rh;
		dl->AddRectFilledMultiColor(ImVec2(cx - hw, by - U(2)), ImVec2(cx, by), C(Style::kAmber, 0.0f), C(Style::kAmber, a), C(Style::kAmber, a), C(Style::kAmber, 0.0f));
		dl->AddRectFilledMultiColor(ImVec2(cx, by - U(2)), ImVec2(cx + hw, by), C(Style::kAmber, a), C(Style::kAmber, 0.0f), C(Style::kAmber, 0.0f), C(Style::kAmber, a));
		dl->AddCircleFilled(ImVec2(cx, by - U(1)), U(2.5f) * fv, C(ImVec4(1.0f, 0.95f, 0.75f, 1.0f), a * fv), 10);
		// (menus-anim) a slow light sweeping across the selected row (every 2.6 s), same amber
		const float sweep = std::fmod(g_time, 2.6f) / 1.1f;
		if (sweep < 1.0f) {
			const float sx = at.x + (w + U(160)) * EaseOut(sweep) - U(80), sw = U(80);
			dl->PushClipRect(at, ImVec2(at.x + w, at.y + rh), true);
			dl->AddRectFilledMultiColor(ImVec2(sx - sw, at.y), ImVec2(sx, at.y + rh), C(Style::kAmber, 0.0f), C(Style::kAmber, 0.07f * h * a),
			                            C(Style::kAmber, 0.07f * h * a), C(Style::kAmber, 0.0f));
			dl->AddRectFilledMultiColor(ImVec2(sx, at.y), ImVec2(sx + sw, at.y + rh), C(Style::kAmber, 0.07f * h * a), C(Style::kAmber, 0.0f),
			                            C(Style::kAmber, 0.0f), C(Style::kAmber, 0.07f * h * a));
			dl->PopClipRect();
		}
	} else {
		dl->AddLine(ImVec2(at.x, at.y + rh), ImVec2(at.x + w, at.y + rh), C(Style::kSteelDark, 0.45f * a), 1.0f);
	}
	// the name (shrunk down to 72 % when a language makes it longer than its room, then clipped)
	{
		const float  room = v0.x - U(16) - (at.x + U(24));
		const float  fs0  = Px(20);
		const float  tw   = TextSize(g_fonts.semi, fs0, r.label).x;
		const float  fs   = tw > room && room > 0 ? std::round(fs0 * std::max(0.72f, room / tw)) : fs0;
		const ImVec2 ts   = TextSize(g_fonts.semi, fs, r.label);
		const bool   sub  = has_note || r.restart;
		const float  ty   = sub ? at.y + rh * 0.5f - ts.y + U(3) : at.y + (rh - ts.y) * 0.5f;
		const float  lx   = at.x + U(24) + h * U(4);
		dl->PushClipRect(at, ImVec2(v0.x - U(12), at.y + rh), true);
		Text(dl, g_fonts.semi, fs, ImVec2(lx, ty), C(r.enabled ? Mix(Style::kText, ImVec4(1.0f, 0.93f, 0.75f, 1.0f), h) : Style::kDisabled, a), r.label);
		if (has_note) Text(dl, g_fonts.text, Px(14), ImVec2(lx, ty + ts.y + U(1)), C(Mix(Style::kRed, Style::kAmber, 0.35f), 0.9f * a), r.note);
		else if (r.restart) Text(dl, g_fonts.text, Px(14), ImVec2(lx, ty + ts.y + U(1)), C(Style::kSteel, 0.9f * a), T("Se aplica al reiniciar el juego"));
		dl->PopClipRect();
	}
	// the value box
	Style::ChamferFill(dl, v0, v1, U(7), C(Mix(ImVec4(0.055f, 0.057f, 0.065f, 0.90f), ImVec4(0.13f, 0.115f, 0.08f, 0.95f), h), al));
	Style::ChamferStroke(dl, v0, v1, U(7), C(Mix(Style::kSteelDark, Style::kAmber, h), al), std::max(1.0f, U(1.3f)));
	if (r.action) {
		dl->PushClipRect(v0, ImVec2(v1.x - U(30), v1.y), true);
		const float  fs = Px(16);
		const ImVec2 ts = TextSize(g_fonts.text, fs, r.value.c_str());
		Text(dl, g_fonts.text, fs, ImVec2(std::min(v0.x + U(14), v1.x - U(34) - ts.x), (v0.y + v1.y - ts.y) * 0.5f), C(Style::kTextDim, al), r.value.c_str());
		dl->PopClipRect();
		const float cx = v1.x - U(16), cy = (v0.y + v1.y) * 0.5f;
		dl->PathLineTo(ImVec2(cx - U(4), cy - U(7)));
		dl->PathLineTo(ImVec2(cx + U(3), cy));
		dl->PathLineTo(ImVec2(cx - U(4), cy + U(7)));
		dl->PathStroke(C(Mix(Style::kTextDim, Style::kAmber, h), al), 0, std::max(1.5f, U(2.2f)));
	} else if (r.slider && !r.items.empty()) {
		const int   cur  = IndexOf(r);
		const int   n    = static_cast<int>(r.items.size());
		const float frac = n > 1 ? static_cast<float>(cur) / static_cast<float>(n - 1) : 0.0f;
		const float fk   = Anim(id ^ 0x51D3u, frac, 18.0f);
		const float cy   = (v0.y + v1.y) * 0.5f;
		const float kx   = sl0 + (sl1 - sl0) * fk;
		dl->AddRectFilled(ImVec2(sl0, cy - U(2)), ImVec2(sl1, cy + U(2)), C(Style::kSteelDark, al), U(2));
		dl->AddRectFilledMultiColor(ImVec2(sl0, cy - U(2)), ImVec2(kx, cy + U(2)), C(Style::kRed, al), C(Style::kAmber, al), C(Style::kAmber, al), C(Style::kRed, al));
		const float b = focused || slider_drag ? (0.5f + 0.5f * std::sin(g_time * 5.0f)) * U(1.5f) : 0.0f;
		dl->AddCircleFilled(ImVec2(kx, cy), U(8) + h * U(2) + b, C(Mix(Style::kText, Style::kAmber, h), al), 20);
		dl->AddCircle(ImVec2(kx, cy), U(8) + h * U(2) + b, C(Style::kBlack, 0.6f * al), 20, std::max(1.0f, U(1.2f)));
		const std::string& text = r.items[cur].label;
		const float        fs   = Px(18);
		const ImVec2       ts   = TextSize(g_fonts.semi, fs, text.c_str());
		Text(dl, g_fonts.semi, fs, ImVec2(v1.x - U(14) - ts.x, cy - ts.y * 0.5f), C(Mix(Style::kText, Style::kAmber, h), al), text.c_str());
	} else if (!r.items.empty()) {
		const int cur = IndexOf(r);
		RowAnim&  ra  = g_row_anim[id];
		if (ra.last != cur) {
			if (ra.last >= 0) {
				ra.dir = cur > ra.last ? 1 : -1;
				ra.t   = g_time;
			}
			ra.last = cur;
		}
		const float  vk    = EaseOut((g_time - ra.t) / 0.18f);
		const float  shift = (1.0f - vk) * U(18) * static_cast<float>(ra.dir);
		std::string  text  = IsBool(r) ? std::string(T(cur == 1 ? "Sí" : "No")) : r.items[cur].label;
		const ImVec4 base  = r.brand ? BrandColor(text, Mix(Style::kText, Style::kAmber, h)) : (IsBool(r) && cur == 1 ? Style::kAmber : Mix(Style::kText, Style::kAmber, h));
		const float  fs    = Px(18);
		dl->PushClipRect(ImVec2(v0.x + U(30), v0.y), ImVec2(v1.x - U(30), v1.y), true);
		const ImVec2 ts = TextSize(g_fonts.semi, fs, text.c_str());
		Text(dl, g_fonts.semi, fs, ImVec2((v0.x + v1.x - ts.x) * 0.5f + shift, (v0.y + v1.y - ts.y) * 0.5f), C(base, al * (0.25f + 0.75f * vk)), text.c_str());
		dl->PopClipRect();
		// the arrows (they breathe while the row has the focus)
		const float b  = focused ? (0.5f + 0.5f * std::sin(g_time * 5.0f)) * U(2) : 0.0f;
		const float cy = (v0.y + v1.y) * 0.5f, s = U(6);
		const ImU32 ac = C(Mix(Style::kSteel, Style::kAmber, h), al);
		dl->AddTriangleFilled(ImVec2(v0.x + U(10) - b, cy), ImVec2(v0.x + U(10) + s - b, cy - s), ImVec2(v0.x + U(10) + s - b, cy + s), ac);
		dl->AddTriangleFilled(ImVec2(v1.x - U(10) + b, cy), ImVec2(v1.x - U(10) - s + b, cy - s), ImVec2(v1.x - U(10) - s + b, cy + s), ac);
		if (list_row && ListPopup(r, v0, ImVec2(v1.x - v0.x, v1.y - v0.y), a)) changed = true;
	}
	ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + rh));
	ImGui::Dummy(ImVec2(w, 0.0f));
	ImGui::PopID();
	return changed;
}

} // namespace Ui

} // namespace

// ---------------------------------------------------------------------------------------------------------------------
// The launcher
// ---------------------------------------------------------------------------------------------------------------------

namespace {

enum class Screen { Main, Options, Loading, Leaving };

// A small steel button (Elegir carpeta..., VOLVER, the modals' buttons). Text after "##" is only the id.
bool SmallButton(const char* label, ImVec2 at, ImVec2 size, float a, bool primary = false) {
	using namespace Ui;
	ImGui::SetCursorScreenPos(at);
	const bool  clicked = ImGui::InvisibleButton(label, size);
	const bool  hot     = ImGui::IsItemHovered() || ImGui::IsItemFocused();
	const float h       = Anim(ImGui::GetItemID(), hot ? 1.0f : 0.0f);
	ImDrawList* dl      = ImGui::GetWindowDrawList();
	const ImVec2 p0 {at.x - h * U(4), at.y}, p1 {at.x + size.x + h * U(4), at.y + size.y};
	const ImVec4 fill = primary ? Mix(Style::kAmberDim, Style::kAmber, h) : Mix(ImVec4(0.08f, 0.08f, 0.09f, 0.95f), Style::kAmber, h);
	Style::ChamferFill(dl, p0, p1, U(8), C(fill, a));
	Style::ChamferStroke(dl, p0, p1, U(8), C(Mix(primary ? Style::kAmber : Style::kSteel, Style::kAmber, h), a), std::max(1.0f, U(1.5f)));
	dl->AddRectFilled(ImVec2(p0.x, p0.y + U(8)), ImVec2(p0.x + U(3) + h * U(2), p1.y), C(Style::kRed, a));
	const float  fs = Px(19);
	const char*  hh = std::strstr(label, "##");
	std::string  shown(label, hh != nullptr ? static_cast<size_t>(hh - label) : std::strlen(label));
	const ImVec2 ts = TextSize(g_fonts.title, fs, shown.c_str());
	Text(dl, g_fonts.title, fs, ImVec2((p0.x + p1.x - ts.x) * 0.5f, (p0.y + p1.y - ts.y) * 0.5f), C(primary ? Style::kBlack : Mix(Style::kText, Style::kBlack, h), a),
	     shown.c_str());
	return clicked;
}

// ---- Modals: warnings and confirmations (BeginPopupModal). Keyboard / pad: the focus starts on Cancelar (on Aceptar
// when there is only one button); Esc / Circle / B cancel. ----
struct Modal {
	bool                  want = false;
	std::string           title, text, ok, cancel;
	std::function<void()> on_ok;
	float                 t = 0.0f;
};
Modal g_modal;

void Ask(const std::string& title, const std::string& text, const std::string& ok, const std::string& cancel, std::function<void()> on_ok) {
	g_modal.want   = true;
	g_modal.title  = title;
	g_modal.text   = text;
	g_modal.ok     = ok;
	g_modal.cancel = cancel;
	g_modal.on_ok  = std::move(on_ok);
}

void DrawModal(ImVec2 display) {
	using namespace Ui;
	if (g_modal.want && !ImGui::IsPopupOpen("##modal")) {
		ImGui::OpenPopup("##modal");
		g_modal.want = false;
		g_modal.t    = g_time;
	}
	if (!ImGui::IsPopupOpen("##modal")) return;
	const float k    = EaseOutQuint((g_time - g_modal.t) / 0.28f);
	const float mw   = std::min(display.x * 0.86f, U(760));
	const float wrap = mw - U(64);
	const float tfs = Px(30), bfs = Px(18);
	const float th   = F(g_fonts.title)->CalcTextSizeA(tfs, FLT_MAX, wrap, g_modal.title.c_str()).y;
	const float bh   = F(g_fonts.text)->CalcTextSizeA(bfs, FLT_MAX, wrap, g_modal.text.c_str()).y;
	const float mh   = U(30) + th + U(16) + bh + U(28) + U(46) + U(28);
	ImGui::SetNextWindowPos(ImVec2((display.x - mw) * 0.5f, (display.y - mh) * 0.5f + (1.0f - k) * U(30)));
	ImGui::SetNextWindowSize(ImVec2(mw, mh));
	ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0, 0, 0, 0));
	ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4(0, 0, 0, 0.62f * k));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 0.0f);
	int answer = 0;
	if (ImGui::BeginPopupModal("##modal", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings)) {
		const float  pa = g_alpha;
		g_alpha         = k;
		ImDrawList*  dl = ImGui::GetWindowDrawList();
		const ImVec2 p0 = ImGui::GetWindowPos(), p1 {p0.x + mw, p0.y + mh};
		Style::SteelPanel(dl, p0, p1, k, g_unit);
		dl->AddRectFilled(ImVec2(p0.x + U(12), p0.y), ImVec2(p1.x - U(12), p0.y + U(3)), C(Style::kRed));
		Style::ClawSlash(dl, ImVec2(p1.x - U(70), p0.y + U(14)), ImVec2(0.4f, 1.0f), U(46), U(8), U(2.0f), EaseOut((g_time - g_modal.t - 0.1f) / 0.4f),
		                 C(Style::kAmber, 0.6f));
		Text(dl, g_fonts.title, tfs, ImVec2(p0.x + U(32), p0.y + U(26)), C(Style::kAmber), g_modal.title.c_str(), wrap);
		Text(dl, g_fonts.text, bfs, ImVec2(p0.x + U(32), p0.y + U(26) + th + U(16)), C(Style::kText), g_modal.text.c_str(), wrap);
		const ImVec2 bs {U(250), U(46)};
		const float  by = p1.y - U(28) - bs.y;
		const bool   two = !g_modal.cancel.empty();
		const float  ox  = two ? p1.x - U(32) - bs.x * 2.0f - U(16) : p1.x - U(32) - bs.x;
		if (SmallButton((g_modal.ok + "##m_ok").c_str(), ImVec2(ox, by), bs, k, true)) answer = 1;
		if (!two && ImGui::IsWindowAppearing()) ImGui::SetItemDefaultFocus();
		if (two) {
			if (SmallButton((g_modal.cancel + "##m_cancel").c_str(), ImVec2(ox + bs.x + U(16), by), bs, k)) answer = -1;
			if (ImGui::IsWindowAppearing()) ImGui::SetItemDefaultFocus();
		}
		if (!ImGui::IsWindowAppearing() && (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false))) answer = -1;
		if (answer != 0) ImGui::CloseCurrentPopup();
		g_alpha = pa;
		ImGui::EndPopup();
	}
	ImGui::PopStyleVar(2);
	ImGui::PopStyleColor(2);
	if (answer == 1 && g_modal.on_ok) {
		auto f        = std::move(g_modal.on_ok);
		g_modal.on_ok = {};
		f();
	} else if (answer != 0) {
		g_modal.on_ok = {};
	}
}

// "frase|detalle" (wv-settings' errors): the phrase translated, the detail as is.
std::string ErrText(const std::string& e) {
	const auto bar = e.find('|');
	if (bar == std::string::npos) return T(e.c_str());
	return std::string(T(e.substr(0, bar).c_str())) + ":\n" + e.substr(bar + 1);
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
	// (lanzador-f2) It opens full screen (borderless, the desktop's mode); F2 (or F11 / Alt+Intro) switches to the window
	// above (80 % of the desktop, centered) and back.
	SDL_Window* window = SDL_CreateWindow(Style::kWindowTitle, win_w, win_h, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_FULLSCREEN);
	if (!window) { SDL_Quit(); return true; }
	Fx::GpuScene storm;
	int bg_w = 0, bg_h = 0, channels = 0;
	auto* pixels = stbi_load((rt.exe_dir + Style::kBackgroundImage).c_str(), &bg_w, &bg_h, &channels, 4);
	auto* gpu = pixels ? SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, "vulkan") : nullptr;
	const bool claimed = gpu && SDL_ClaimWindowForGPUDevice(gpu, window);
	auto release_gpu = [&]() {
		if (!gpu) return;
		SDL_WaitForGPUIdle(gpu);
		storm.Destroy();
		if (claimed) SDL_ReleaseWindowFromGPUDevice(gpu, window);
		SDL_DestroyGPUDevice(gpu);
		gpu = nullptr;
	};
	if (!claimed || !storm.Init(gpu, window, pixels, bg_w, bg_h)) release_gpu();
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
	SDL_Renderer* renderer = nullptr;
	SDL_Texture* bg = nullptr;
	Fx::Scene fx;
	if (gpu) {
		ImGui_ImplSDLGPU3_InitInfo info{};
		info.Device = gpu;
		info.ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(gpu, window);
		if (!ImGui_ImplSDL3_InitForSDLGPU(window)) release_gpu();
		else if (!ImGui_ImplSDLGPU3_Init(&info)) {
			ImGui_ImplSDL3_Shutdown();
			release_gpu();
		}
	}
	if (!gpu) {
		renderer = SDL_CreateRenderer(window, nullptr);
		if (!renderer) {
			stbi_image_free(pixels);
			ImGui::DestroyContext(ctx);
			SDL_DestroyWindow(window);
			SDL_Quit();
			return true;
		}
		SDL_SetRenderVSync(renderer, 1);
		ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
		ImGui_ImplSDLRenderer3_Init(renderer);
		if (pixels) bg = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, bg_w, bg_h);
		if (bg) {
			SDL_UpdateTexture(bg, nullptr, pixels, bg_w * 4);
			SDL_SetTextureScaleMode(bg, SDL_SCALEMODE_LINEAR);
		}
		fx.Init(renderer, pixels, bg_w, bg_h);
	}
	stbi_image_free(pixels);
	// (lanzador-fx) the panels go on the side away from the subject (found in the image; by default the subject is on
	// the right and the panels on the left)
	// (lanzador-lado) posicion_menu: right by default (fondo-wolverine.jpg: the character in the middle, the title top
	// left); auto = the side away from the subject found in the image. Read every frame (the row changes it live).
	auto panel_left_now = [&]() { return s.menu_side == "izquierda" || (s.menu_side == "auto" && fx.a.subject_right); };
	bool        play = false, running = true, fullscreen = true;
	float       mode_t = -10.0f; // (lanzador-f2) when F2 last switched (the top banner flashes)
	ApplyPadType(s);
	ApplyKbm(s);
	Screen      screen = Screen::Main, next = Screen::Main;
	float       enter_t = 0.0f, leave_t = -1.0f, load_t = 0.0f, exit_t = -1.0f;
	int         section = 0, section_dir = 1;
	float       section_t = 0.0f;
	bool        focus_first = false;
	bool        popup_prev = false;
	std::string help_title, help_text;
	float       help_t = -10.0f;
	std::string flash;
	float       flash_t = -10.0f;
	const Uint64 t0      = SDL_GetPerformanceCounter();
	Uint64       last    = t0;
	const double freq    = static_cast<double>(SDL_GetPerformanceFrequency());
	auto go = [&](Screen to) {
		if (leave_t >= 0.0f || to == screen) return;
		next    = to;
		leave_t = Ui::g_time;
	};
	// Every change is saved at once (no Aplicar button).
	auto save = [&] {
		if (SaveSettings(rt.ini_path, s)) {
			flash   = T("Guardado en settings.ini");
			flash_t = Ui::g_time;
		} else {
			LogAjuste("settings.ini: NO se pudo guardar en " + rt.ini_path);
			Ask(T("No se pudo guardar"), std::string(T("No se pudo escribir settings.ini (¿carpeta de solo lectura?):")) + "\n" + rt.ini_path, T("Aceptar"), "", {});
		}
	};
	bool play_when_ready = false;
	auto choose_folder = [&] {
		if (!rt.pick_folder) return;
		const std::string f = rt.pick_folder();
		if (f.empty()) return;
		if (!rt.is_game(f)) {
			LogAjuste("Ajustes > Carpeta del juego: rechazada (sin eboot.bin): " + f);
			Ask(T("Carpeta no válida"), std::string(T("Esa carpeta no tiene eboot.bin. Elige la carpeta del juego.")) + "\n" + f, T("Aceptar"), "", {});
			return;
		}
		LogAjuste("Ajustes > Carpeta del juego: " + (s.game.empty() ? std::string("(ninguna)") : s.game) + " -> " + f);
		if (s.game == f) return;
		if (ShaderPrep::State().running) {
			Ask(T("Precompilando shaders"), T("Detén la precompilación antes de cambiar de carpeta."), T("Aceptar"), "", {});
			return;
		}
		play_when_ready = false;
		s.game = f;
		save();
		ShaderPrep::Init(rt.exe_dir, s.game);
	};
	LauncherActions la;
	la.pick_folder = [&] {
		Ask(T("Cambiar la carpeta del juego"),
		    std::string(T("¿Elegir otra carpeta del juego? La actual:")) + "\n" + (s.game.empty() ? std::string(T("(sin elegir)")) : s.game),
		    T("Elegir carpeta..."), T("Cancelar"), [&] { choose_folder(); });
	};
	la.reset = [&] {
		Ask(T("Restablecer ajustes"), T("Todos los ajustes vuelven a los de serie, salvo la carpeta del juego y el idioma del menú."), T("Restablecer"),
		    T("Cancelar"), [&] {
			    Settings d;
			    d.game          = s.game;
			    d.menu_language = s.menu_language;
			    LogAjuste("Ajustes > Restablecer ajustes: modo " + ModeOf(s) + " -> " + ModeOf(d) + ", todo a los valores de serie");
			    s = d;
			    save();
		    });
	};
	la.precompile = [&] {
		if (!rt.is_game(s.game)) {
			Ask(T("Falta la carpeta del juego"), T("Elige la carpeta del juego (la que tiene eboot.bin)."), T("Elegir carpeta..."), T("Cancelar"),
			    [&] { choose_folder(); });
			return;
		}
		ShaderPrep::Start(s.game);
		LogAjuste("Ajustes > Precompilar shaders: iniciado");
	};
	ShaderPrep::Init(rt.exe_dir, rt.is_game(s.game) ? s.game : std::string());
	auto try_play = [&] {
		if (!rt.is_game(s.game)) {
			Ask(T("Falta la carpeta del juego"), T("Elige la carpeta del juego (la que tiene eboot.bin)."), T("Elegir carpeta..."), T("Cancelar"),
			    [&] { choose_folder(); });
			return;
		}
		save();
		if (ShaderPrep::State().running) {
			play_when_ready = true;
			return;
		}
		std::string err;
		if (!ApplyGameCommandLine(s, &err)) {
			LogAjuste("commandline.txt: NO se pudo escribir: " + err);
			Ask(T("No se pudo escribir commandline.txt"), std::string(T("Los ajustes de Imagen no se aplicarán en esta partida.")) + "\n" + ErrText(err),
			    T("Jugar igualmente"), T("Cancelar"), [&] { go(Screen::Loading); });
			return;
		}
		go(Screen::Loading);
	};

	while (running) {
		const auto frame_start = SDL_GetTicksNS();
		SDL_Event e;
		while (SDL_PollEvent(&e)) {
			ImGui_ImplSDL3_ProcessEvent(&e);
			if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) running = false;
			if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && (e.key.key == SDLK_F2 || e.key.key == SDLK_F11 || (e.key.key == SDLK_RETURN && (e.key.mod & SDL_KMOD_ALT) != 0))) {
				fullscreen = !fullscreen;
				SDL_SetWindowFullscreen(window, fullscreen);
				if (!fullscreen) SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
				mode_t = Ui::g_time;
			}
			if (e.type == SDL_EVENT_GAMEPAD_ADDED) g_pad_seen = PadKindOf(SDL_GetGamepadTypeForID(e.gdevice.which)); SyncPadXbox();
			// the last device used: its button glyphs in the hints
			if (e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) Ui::g_device = Ui::Device::Keyboard;
			if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION && std::abs(e.gaxis.value) > 16000)) {
				const SDL_JoystickID which = e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ? e.gbutton.which : e.gaxis.which;
				g_pad_seen   = PadKindOf(SDL_GetGamepadTypeForID(which)); SyncPadXbox();
				Ui::g_device = PadIsXbox() ? Ui::Device::Xbox : Ui::Device::PlayStation;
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

		Ui::MergeCjk(io, &Ui::g_fonts); // the menu language may have just changed to ja / zh / ko
		if (gpu) ImGui_ImplSDLGPU3_NewFrame();
		else ImGui_ImplSDLRenderer3_NewFrame();
		ImGui_ImplSDL3_NewFrame();
		ImGui::NewFrame();

		const ImVec2 size = io.DisplaySize;
		Ui::g_unit        = std::clamp(std::min(size.y / 1080.0f, size.x / 1920.0f), 0.5f, 4.0f);
		Ui::g_alpha       = 1.0f;
		if (Ui::g_device != Ui::Device::Keyboard) Ui::g_device = PadIsXbox() ? Ui::Device::Xbox : Ui::Device::PlayStation; // Tipo de mando at once
		using Ui::U;
		using Ui::Px;
		using Ui::C;

		// ---- screen transitions: the old one leaves (EaseIn, 0.18 s), the new one enters (EaseOutQuint, 0.36 s)
		float screen_a = Ui::EaseOutQuint((Ui::g_time - enter_t) / 0.36f);
		if (leave_t >= 0.0f) {
			const float k = (Ui::g_time - leave_t) / 0.18f;
			screen_a      = 1.0f - Ui::EaseIn(k);
			if (k >= 1.0f) {
				screen  = next;
				enter_t = Ui::g_time;
				leave_t = -1.0f;
				if (screen == Screen::Loading) load_t = Ui::g_time;
				if (screen == Screen::Options) {
					section_t   = Ui::g_time;
					focus_first = true;
				}
				screen_a = 0.0f;
				ImGui::SetWindowFocus(nullptr);
			}
		}
		const float slide = (1.0f - screen_a) * U(46);

		// ---- background: the image whole in height (its title on the left stays in view), darkened only on the right
		ImDrawList* bgdl = ImGui::GetBackgroundDrawList();
		const int   fx_level = s.launcher_fx == "apagado" ? 0 : (s.launcher_fx == "bajo" ? 1 : 2);
		const float load_k   = screen == Screen::Loading ? Style::Clamp01((Ui::g_time - load_t) / 1.2f) : 0.0f;
		// the options panel's width and where the free side is (the subject is moved there, eased)
		const bool  panel_left = panel_left_now();
		auto        margin_x   = [](ImVec2 sz) { return sz.x * 0.035f; };
		// options panel: ~34 % of the width (its rows scroll inside), never under a readable minimum, never over 42 %
		const float opt_pw  = std::min(std::max(size.x * 0.34f, U(600)), size.x * 0.42f);
		const float main_cw = std::clamp(size.x * 0.22f, U(320), U(460)); // the main menu's column
		const float opt_on  = Ui::Anim("##bgshift", screen == Screen::Options ? 1.0f : 0.0f, 3.2f);
		if (gpu || bg != nullptr) {
			// (lanzador-fondo) the image ALWAYS covers the whole screen ('cover': scale = max(W/iw, H/ih)), never a
			// black border. The character with its claws spans ~8-56 % of the image width (fondo-wolverine.jpg); if
			// the menu column / options panel would reach it, the image slides left (overscaled a little so it still
			// covers). No darkening over the image: only a soft gradient under the column/panel.
			const float subj_r = 0.56f, gap = U(24);
			const float cover  = std::max(size.x / bg_w, size.y / bg_h);
			struct Fit { float k, ox, oy; };
			auto fit = [&](float block_w) -> Fit {
				float k = cover;
				float ox;
				if (!panel_left) {
					const float limit = size.x - margin_x(size) - block_w - gap; // the subject's right edge stays left of this
					k = std::max(k, (size.x - limit) / ((1.0f - subj_r) * bg_w));
					k = std::min(k, cover * 1.25f);
					const float w = bg_w * k;
					ox = std::clamp(std::min((size.x - w) * 0.5f, limit - subj_r * w), size.x - w, 0.0f);
				} else {
					ox = (size.x - bg_w * k) * 0.5f;
				}
				const float oy = (size.y - bg_h * k) * 0.5f;
				return {k, ox, oy};
			};
			const Fit   fm = fit(main_cw), fo = fit(opt_pw);
			const float e  = Style::EaseInOut(opt_on);
			const float k0 = fm.k + (fo.k - fm.k) * e, ox0 = fm.ox + (fo.ox - fm.ox) * e, oy0 = fm.oy + (fo.oy - fm.oy) * e;
			// very slow breathing zoom (0..+0.7 %) about the screen centre: factor >= 1, so it never uncovers an edge
			const float br = 1.0f + 0.0035f * (1.0f + std::sin(Ui::g_time * 0.08f));
			const float cx = size.x * 0.5f, cy = size.y * 0.5f;
			const float ox = cx + (ox0 - cx) * br, oy = cy + (oy0 - cy) * br;
			const float w = bg_w * k0 * br, h = bg_h * k0 * br;
			bgdl->AddRectFilled(ImVec2(0, 0), size, IM_COL32_BLACK); // never visible (the image covers it)
			if (gpu) {
				const ImVec2 lo(ox, oy), hi(ox + w, oy + h);
				storm.SetImageRect(lo, hi, size);
				const float scale = std::min(1.0f, (fx_level == 1 ? 1280.f : 2560.f) / std::max(size.x, 1.f));
				if (storm.Resize(int(size.x * scale), int(size.y * scale))) {
					bgdl->AddImage((ImTextureID)(intptr_t)storm.Texture(), ImVec2(0,0), size);
					if (fx_level) storm.DrawSurfaceDrops(bgdl, lo, hi, Ui::g_time, fx_level);
				}
			} else {
				fx.DrawImage(bgdl, bg, ImVec2(ox, oy), ImVec2(ox + w, oy + h), Ui::g_time, Ui::g_unit, fx_level);
				fx.DrawSmoke(bgdl, size, false, 1.0f);
			}
			// legibility: a soft gradient only under the column / panel (alpha 0 -> 0.55), the centre untouched
			const float blk = margin_x(size) + main_cw + (opt_pw - main_cw) * e;
			const float gw  = U(120);
			const ImU32 c0 = IM_COL32(0, 0, 0, 0), c1 = Style::Col(Style::kBlack, 0.55f);
			if (panel_left) {
				bgdl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(blk + gw, size.y), c1, c0, c0, c1);
			} else {
				bgdl->AddRectFilledMultiColor(ImVec2(size.x - blk - gw, 0), size, c0, c1, c1, c0);
			}
		} else {
			Style::DrawBackgroundAnimated(bgdl, ImVec2(0, 0), size, Ui::g_time);
			fx.t = Ui::g_time; fx.unit = Ui::g_unit; fx.level = fx_level;
			fx.DrawSmoke(bgdl, size, false, 1.0f);
		}
		if (fx_level == 0 && !gpu && bg == nullptr) Style::Sparks(bgdl, ImVec2(0, 0), size, 1.0f, Ui::g_time, Ui::g_unit, 30, 55);
		if (!gpu) fx.DrawFront(bgdl, size, Ui::g_dt, screen == Screen::Loading ? 1.0f : 0.9f);

		// ---- title (only without the image: fondo-wolverine.jpg already has it)
		const float margin = size.x * 0.035f;
		if (!gpu && bg == nullptr) {
			const float  fs = Px(78);
			const float  ty = size.y * 0.10f;
			const float  ta = EaseOut(Ui::g_time / 0.9f);
			Ui::ShadowText(bgdl, Ui::g_fonts.title, fs, ImVec2(margin - (1.0f - ta) * U(30), ty), Style::kAmber, ta, Style::kTitle);
			const ImVec2 ts = Ui::TextSize(Ui::g_fonts.title, fs, Style::kTitle);
			const float  ul = EaseOut((Ui::g_time - 0.3f) / 0.7f);
			bgdl->AddRectFilled(ImVec2(margin, ty + ts.y + U(6)), ImVec2(margin + ts.x * 0.55f * ul, ty + ts.y + U(10)), Style::Col(Style::kRed));
			Style::ClawSlash(bgdl, ImVec2(margin + ts.x * 0.80f, ty - U(10)), ImVec2(0.42f, 1.0f), ts.y * 1.5f, U(16), U(3.5f),
			                 EaseOut((Ui::g_time - 0.6f) / 0.5f), Style::Col(Style::kRed, 0.85f));
			Ui::Text(bgdl, Ui::g_fonts.title, Px(30), ImVec2(margin, ty + ts.y + U(18)), Style::Col(Style::kSteel, ul), Style::kSubtitle);
		}

		const ImGuiWindowFlags panel = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
		                               ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus;
		const bool popup_open = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel) || g_modal.want;
		const bool back = !popup_open && !popup_prev &&
		                  (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false));

		Ui::g_alpha = screen_a;
		if (screen == Screen::Main) {
			// The menu column on the right (the dark side of the image)
			const float col_w = main_cw;
			const float col_x = panel_left ? margin - slide : size.x - margin - col_w + slide;
			const float btn_h = U(66), gap = U(16);
			const float col_y = size.y * 0.42f;
			ImGui::SetNextWindowPos(ImVec2(0, 0));
			ImGui::SetNextWindowSize(size);
			ImGui::Begin("##main", nullptr, panel);
			float       hot_y = -1.0f;
			const float st    = Ui::g_time - enter_t;
			const auto prep = ShaderPrep::State();
			if (play_when_ready && !prep.running && leave_t < 0.f) {
				play_when_ready = false;
				if (prep.ready) try_play();
			}
			const char* play_label = play_when_ready ? T("CANCELAR INICIO") : T("JUGAR");
			if (Ui::MenuButton(play_label, ImVec2(col_x, col_y), ImVec2(col_w, btn_h * 1.15f), true, (st - 0.00f) / 0.45f, &hot_y)) {
				if (play_when_ready) play_when_ready = false;
				else if (leave_t < 0.f) try_play();
			}
			if (ImGui::IsWindowAppearing()) ImGui::SetItemDefaultFocus();
			if (Ui::MenuButton(T("OPCIONES"), ImVec2(col_x, col_y + btn_h * 1.15f + gap), ImVec2(col_w, btn_h), false, (st - 0.07f) / 0.45f, &hot_y))
				go(Screen::Options);
			if (Ui::MenuButton(T("SALIR"), ImVec2(col_x, col_y + btn_h * 2.15f + gap * 2.0f), ImVec2(col_w, btn_h), false, (st - 0.14f) / 0.45f, &hot_y))
				go(Screen::Leaving);
			ImDrawList* dl = ImGui::GetWindowDrawList();
			const float sy = Ui::Anim("##selector", hot_y >= 0.0f ? hot_y : col_y + btn_h * 0.575f, 16.0f);
			const float sa = Ui::Anim("##selector_a", hot_y >= 0.0f ? 1.0f : 0.0f, 10.0f) * screen_a;
			const float sx = col_x - U(34);
			// (lanzador-fx) hover: a warm additive glow behind the button under the selector, breathing slightly
			if (fx_level > 0 && fx.glow != nullptr && sa > 0.01f)
				Fx::Scene::Streak(dl, fx.glow, ImVec2(col_x + col_w * 0.5f, sy), ImVec2(1, 0), col_w * 0.62f, btn_h * 0.9f,
				                  Fx::Col(1.0f, 0.55f, 0.2f, sa * (0.20f + 0.05f * std::sin(Ui::g_time * 3.0f))));
			dl->AddTriangleFilled(ImVec2(sx, sy - U(10)), ImVec2(sx + U(12), sy), ImVec2(sx, sy + U(10)), Style::Col(Style::kAmber, sa));
			dl->AddTriangleFilled(ImVec2(sx - U(10), sy - U(10)), ImVec2(sx + U(2), sy), ImVec2(sx - U(10), sy + U(10)), Style::Col(Style::kRed, sa * 0.8f));
			// the mode and the hints under the buttons
			{
				const float hy = col_y + btn_h * 3.15f + gap * 3.0f;
				const std::string mode = std::string(T("Modo gráfico")) + ": " +
				                         (FindGraphicsMode(ModeOf(s)) != nullptr ? T(FindGraphicsMode(ModeOf(s))->label) : T("Personalizado"));
				Ui::Text(dl, Ui::g_fonts.semi, Px(17), ImVec2(col_x, hy), C(Style::kAmber, 0.9f), mode.c_str());
				float x = col_x;
				x       = Ui::Hint(dl, {Ui::Btn::Accept}, T("Elegir"), ImVec2(x, hy + U(34)), screen_a);
				Ui::Hint(dl, {Ui::Btn::Back}, T("Salir"), ImVec2(x, hy + U(34)), screen_a);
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
			// the shaders' precompile (wv-shaderprep.h), above the PC tag: its state, its bar and its button
			{
				const auto  v  = ShaderPrep::State();
				const float fs = Px(15), lh = fs * 1.35f;
				const float bh = lh + U(52);
				const float tag_h = lh * 3.0f + U(20);
				const ImVec2 b0 {col_x, size.y - U(36) - tag_h - U(12) - bh}, b1 {col_x + col_w, size.y - U(36) - tag_h - U(12)};
				Style::ChamferFill(dl, b0, b1, U(8), C(ImVec4(0.04f, 0.04f, 0.045f, 0.75f)));
				Style::ChamferStroke(dl, b0, b1, U(8), C(Style::kSteelDark), 1.0f);
				char line[160];
				if (v.running) {
					static const char* const kPhase[] = {"", "Leyendo el juego", "Shaders", "Pipelines", "Librerías"};
					std::snprintf(line, sizeof(line), T("Precompilando shaders (%d de 4, %s): %u de %u"), v.phase < 1 ? 1 : v.phase,
					              T(kPhase[v.phase < 1 || v.phase > 4 ? 1 : v.phase]), v.done, v.total);
				} else {
					std::snprintf(line, sizeof(line), "%s",
					              v.ready ? T("Shaders listos") : v.stopped ? T("Precompilación detenida: lo hecho se guarda") : T("Shaders sin precompilar"));
				}
				const bool good = v.ready && !v.running;
				dl->PushClipRect(b0, ImVec2(b1.x - U(8), b1.y), true);
				Ui::Text(dl, Ui::g_fonts.semi, fs, ImVec2(b0.x + U(14), b0.y + U(10)), C(good ? Style::kAmber : Style::kText, 0.9f), line);
				dl->PopClipRect();
				const float by = b0.y + U(10) + lh + U(10);
				const float bw = col_w - U(14) * 2 - U(150) - U(10);
				// (barra-verde) green, eased toward the real value, with its percentage
				const float fill = Ui::Anim("##prepfill", v.running ? v.progress : (good ? 1.0f : 0.0f), 5.0f);
				const float pw   = bw - U(52);
				dl->AddRectFilled(ImVec2(b0.x + U(14), by + U(9)), ImVec2(b0.x + U(14) + pw, by + U(17)), C(Style::kSteelDark, 0.9f), U(2));
				dl->AddRectFilledMultiColor(ImVec2(b0.x + U(14), by + U(9)), ImVec2(b0.x + U(14) + pw * fill, by + U(17)), C(ImVec4(0.09f, 0.47f, 0.20f, 1.0f)),
				                            C(ImVec4(0.35f, 0.87f, 0.44f, 1.0f)), C(ImVec4(0.35f, 0.87f, 0.44f, 1.0f)), C(ImVec4(0.09f, 0.47f, 0.20f, 1.0f)));
				if (v.running) Style::Glint(dl, ImVec2(b0.x + U(14), by + U(13)), ImVec2(b0.x + U(14) + pw * fill, by + U(13)), std::fmod(Ui::g_time * 0.6f, 1.0f), screen_a, U(2));
				char pct[16];
				std::snprintf(pct, sizeof(pct), "%d %%", static_cast<int>(fill * 100.0f + 0.5f));
				Ui::Text(dl, Ui::g_fonts.semi, fs, ImVec2(b0.x + U(14) + pw + U(8), by + U(4)), C(ImVec4(0.35f, 0.87f, 0.44f, 1.0f)), pct);
				const char* label = v.running ? T("Detener") : T("Precompilar");
				if (SmallButton((std::string(label) + "##shaderprep").c_str(), ImVec2(b1.x - U(14) - U(150), by), ImVec2(U(150), U(28)), screen_a)) {
					if (v.running) {
						play_when_ready = false;
						ShaderPrep::RequestStop();
						LogAjuste("Precompilar shaders: detenido");
					} else {
						la.precompile();
					}
				}
			}
			ImGui::End();
			if (back) go(Screen::Leaving);
		} else if (screen == Screen::Options) {
			// The panel on the right (the image's title and character on the left stay in view): sections on its left,
			// rows on its right, the help box at the bottom.
			const float  pw = opt_pw;
			const float  px0 = panel_left ? margin - slide : size.x - margin - pw + slide;
			const ImVec2 p0 {px0, size.y * 0.05f}, p1 {px0 + pw, size.y * 0.95f};
			ImGui::SetNextWindowPos(p0);
			ImGui::SetNextWindowSize(ImVec2(p1.x - p0.x, p1.y - p0.y));
			ImGui::Begin("##options", nullptr, panel);
			ImDrawList* dl = ImGui::GetWindowDrawList();
			Style::SteelPanel(dl, p0, p1, screen_a, Ui::g_unit);
			// header
			const float  hfs = Px(36);
			Ui::ShadowText(dl, Ui::g_fonts.title, hfs, ImVec2(p0.x + U(32), p0.y + U(22)), Style::kAmber, screen_a, T("OPCIONES"));
			const ImVec2 hts = Ui::TextSize(Ui::g_fonts.title, hfs, T("OPCIONES"));
			const float  ul  = EaseOut((Ui::g_time - enter_t - 0.1f) / 0.5f);
			dl->AddRectFilled(ImVec2(p0.x + U(32), p0.y + U(26) + hts.y), ImVec2(p0.x + U(32) + hts.x * ul, p0.y + U(29) + hts.y), C(Style::kRed));
			Style::ClawSlash(dl, ImVec2(p0.x + U(46) + hts.x, p0.y + U(16)), ImVec2(0.4f, 1.0f), hts.y * 1.2f, U(9), U(2.2f),
			                 EaseOut((Ui::g_time - enter_t - 0.3f) / 0.4f), C(Style::kAmber, 0.7f));
			{ // "Guardado en settings.ini", fading after 2 s
				const float age = Ui::g_time - flash_t;
				const float fa  = Ui::Ease(age / 0.15f) * (1.0f - Ui::Ease((age - 2.0f) / 0.5f)) * screen_a;
				if (fa > 0.0f && !flash.empty()) {
					const ImVec2 fs = Ui::TextSize(Ui::g_fonts.semi, Px(16), flash.c_str());
					Ui::Text(dl, Ui::g_fonts.semi, Px(16), ImVec2(p1.x - U(32) - fs.x, p0.y + U(34)), C(Style::kAmber, fa), flash.c_str());
				}
			}
			la.folder_text = s.game.empty() ? std::string(T("(sin elegir)")) : s.game;
			std::vector<Tab> tabs = BuildTabs(s, rt.pc, false, &la);
			const int        nsec = static_cast<int>(tabs.size());
			section               = std::clamp(section, 0, nsec - 1);
			const float top  = p0.y + U(50) + hts.y;
			const float help_h = U(104);
			const float foot = p1.y - U(62);
			const float bot  = foot - help_h - U(14);
			const float sw   = std::clamp((p1.x - p0.x) * 0.25f, U(200), U(270));
			const float sh   = U(52);
			auto change_section = [&](int to, bool by_keys) {
				if (to == section) return;
				section_dir = to > section ? 1 : -1;
				section     = to;
				section_t   = Ui::g_time;
				focus_first = by_keys;
			};
			// sections (left): the mouse clicks them, LB / RB, L1 / R1, Q / E, PageUp / PageDown switch them
			float sel_y = top;
			ImGui::PushItemFlag(ImGuiItemFlags_NoNav, true);
			for (int i = 0; i < nsec; i++) {
				const char* name = tabs[i].name;
				const float y    = top + sh * static_cast<float>(i);
				ImGui::PushID(i);
				ImGui::SetCursorScreenPos(ImVec2(p0.x + U(18), y));
				if (ImGui::InvisibleButton("##sec", ImVec2(sw - U(18), sh))) change_section(i, false);
				const bool  hot = ImGui::IsItemHovered();
				const float h   = Ui::Anim(ImGui::GetItemID(), hot ? 1.0f : 0.0f);
				ImGui::PopID();
				if (i == section) sel_y = y;
				const float  ea = Ui::EaseOutQuint((Ui::g_time - enter_t - 0.04f * i) / 0.36f);
				const ImVec4 tc = i == section ? Style::kAmber : Mix(Style::kTextDim, Style::kText, h);
				const float  fs = Px(19);
				const float  ix = p0.x + U(46) + h * U(5) - (1.0f - ea) * U(20);
				Ui::SectionIcon(dl, tabs[i].icon, ImVec2(ix, y + sh * 0.5f), U(20), C(tc, ea));
				dl->PushClipRect(ImVec2(p0.x, y), ImVec2(p0.x + sw, y + sh), true);
				const ImVec2 ts = Ui::TextSize(Ui::g_fonts.semi, fs, name);
				Ui::Text(dl, Ui::g_fonts.semi, fs, ImVec2(ix + U(24), y + (sh - ts.y) * 0.5f), C(tc, ea), name);
				dl->PopClipRect();
			}
			ImGui::PopItemFlag();
			{ // the section marker slides (EaseOut through Anim)
				const float y = Ui::Anim("##secmark", sel_y, 18.0f);
				dl->AddRectFilledMultiColor(ImVec2(p0.x + U(18), y + U(4)), ImVec2(p0.x + sw, y + sh - U(4)), C(Style::kAmber, 0.20f), C(Style::kAmber, 0.0f),
				                            C(Style::kAmber, 0.0f), C(Style::kAmber, 0.20f));
				dl->AddRectFilled(ImVec2(p0.x + U(18), y + U(8)), ImVec2(p0.x + U(23), y + sh - U(8)), C(Style::kRed));
			}
			dl->AddLine(ImVec2(p0.x + sw + U(8), top), ImVec2(p0.x + sw + U(8), bot), C(Style::kSteelDark, 0.8f), 1.0f);
			if (!popup_open) {
				if (ImGui::IsKeyPressed(ImGuiKey_GamepadL1, false) || ImGui::IsKeyPressed(ImGuiKey_PageUp, false) || ImGui::IsKeyPressed(ImGuiKey_Q, false))
					change_section((section + nsec - 1) % nsec, true);
				if (ImGui::IsKeyPressed(ImGuiKey_GamepadR1, false) || ImGui::IsKeyPressed(ImGuiKey_PageDown, false) || ImGui::IsKeyPressed(ImGuiKey_E, false))
					change_section((section + 1) % nsec, true);
			}
			// rows (right): they come in one after another from the side of the new section (EaseOutQuint)
			const ImVec2 r0 {p0.x + sw + U(24), top};
			const float  rw = p1.x - U(24) - r0.x;
			ImGui::SetCursorScreenPos(r0);
			bool        changed = false;
			const Row*  hot_row = nullptr;
			ImGui::BeginChild("##rows", ImVec2(rw, bot - top), ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoBackground);
			{
				float       y  = ImGui::GetCursorScreenPos().y;
				const float x  = ImGui::GetCursorScreenPos().x;
				const float sk = Ui::g_time - section_t;
				const float cw = ImGui::GetContentRegionAvail().x;
				auto&       rows = tabs[section].rows;
				bool        want_focus = focus_first && !popup_open;
				float       glide_y = -1e9f, glide_h = 0.0f;
				for (int i = 0; i < static_cast<int>(rows.size()); i++) {
					const float ra = screen_a * Ui::EaseOutQuint((sk - 0.035f * i) / 0.32f);
					const float ox = (1.0f - ra) * U(36) * static_cast<float>(section_dir);
					bool        hot = false;
					const bool  me  = want_focus && rows[i].enabled;
					if (me) want_focus = false;
					const float row_y = y;
					if (Ui::ValueRow(rows[i], ImVec2(x + ox, y), cw - U(4), ra, me, &hot)) changed = true;
					if (hot) hot_row = &rows[i];
					y = ImGui::GetCursorScreenPos().y;
					if (hot) {
						glide_y = row_y;
						glide_h = y - row_y;
					}
				}
				// (menus-anim) the selection marker glides from row to row (and follows the scroll): a red edge and a soft amber
				// glow behind the focused / hovered row, eased (Anim) so it slides instead of jumping.
				if (glide_y > -1e8f) {
					const float gy = Ui::Anim("##glide_y", glide_y, 20.0f), gh = Ui::Anim("##glide_h", glide_h, 20.0f);
					const float ga = Ui::Anim("##glide_a", 1.0f, 10.0f) * screen_a;
					ImDrawList* cdl = ImGui::GetWindowDrawList();
					cdl->AddRectFilled(ImVec2(x - U(6), gy + U(6)), ImVec2(x - U(2), gy + gh - U(6)), C(Style::kAmber, ga), U(2));
					cdl->AddRectFilledMultiColor(ImVec2(x - U(2), gy), ImVec2(x + U(60), gy + gh), C(Style::kAmber, 0.08f * ga), C(Style::kAmber, 0.0f),
					                             C(Style::kAmber, 0.0f), C(Style::kAmber, 0.08f * ga));
				} else {
					Ui::Anim("##glide_a", 0.0f, 10.0f);
				}
				focus_first = false;
			}
			ImGui::EndChild();
			if (changed) save();
			// the help box: the title and the explanation of the row under the mouse / with the focus (eased in)
			{
				if (hot_row != nullptr && (help_title != hot_row->label || help_text != hot_row->tip)) {
					help_title = hot_row->label;
					help_text  = hot_row->tip;
					help_t     = Ui::g_time;
				}
				const ImVec2 b0 {p0.x + U(24), bot + U(8)}, b1 {p1.x - U(24), bot + U(8) + help_h};
				Style::ChamferFill(dl, b0, b1, U(8), C(ImVec4(0.03f, 0.03f, 0.035f, 0.80f)));
				Style::ChamferStroke(dl, b0, b1, U(8), C(Style::kSteelDark), 1.0f);
				dl->AddRectFilled(ImVec2(b0.x, b0.y + U(8)), ImVec2(b0.x + U(3), b1.y - U(8)), C(Style::kAmber, 0.8f));
				const float ha = Ui::EaseOut((Ui::g_time - help_t) / 0.22f);
				const float oy = (1.0f - ha) * U(8);
				if (help_title.empty()) {
					Ui::Text(dl, Ui::g_fonts.text, Px(16), ImVec2(b0.x + U(20), b0.y + U(16)), C(Style::kTextDim), T("Pasa por una fila para ver qué hace."));
				} else {
					Ui::Text(dl, Ui::g_fonts.semi, Px(19), ImVec2(b0.x + U(20), b0.y + U(12) + oy), C(Style::kAmber, ha), help_title.c_str());
					Ui::Text(dl, Ui::g_fonts.text, Px(16), ImVec2(b0.x + U(20), b0.y + U(44) + oy), C(Style::kText, ha), help_text.c_str(), b1.x - b0.x - U(40));
				}
			}
			// the footer: the buttons of the device in use, VOLVER
			{
				float x = p0.x + U(28);
				const float y = foot + U(18);
				x = Ui::Hint(dl, {Ui::Btn::Change}, T("Cambiar"), ImVec2(x, y), screen_a);
				x = Ui::Hint(dl, {Ui::Btn::Accept}, T("Lista"), ImVec2(x, y), screen_a);
				Ui::Hint(dl, {Ui::Btn::SecPrev, Ui::Btn::SecNext}, T("Sección"), ImVec2(x, y), screen_a);
				// no "Volver" hint here: the VOLVER button on the right already says it (the hint ran under the button)
			}
			if (SmallButton(T("VOLVER"), ImVec2(p1.x - U(32) - U(220), foot + U(10)), ImVec2(U(220), U(42)), screen_a) || back) go(Screen::Main);
			ImGui::End();
		} else if (screen == Screen::Loading || screen == Screen::Leaving) {
			// JUGAR: the loading bar fills (1.2 s), then the window fades to black and the game starts. SALIR: only the fade.
			ImDrawList* dl = ImGui::GetForegroundDrawList();
			if (screen == Screen::Loading) {
				const float bw = std::clamp(size.x * 0.30f, U(380), U(620));
				const float bx = size.x - margin - bw, by = size.y * 0.80f;
				const float fill = Style::EaseInOut(load_k);
				Ui::ShadowText(dl, Ui::g_fonts.title, Px(28), ImVec2(bx, by - Px(28) - U(16)), Style::kAmber, screen_a, T("CARGANDO"));
				dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw, by + U(6)), C(Style::kSteelDark, 0.9f));
				const ImVec4 gd(0.09f, 0.47f, 0.20f, 1.0f), gl(0.35f, 0.87f, 0.44f, 1.0f); // (barra-verde)
				dl->AddRectFilledMultiColor(ImVec2(bx, by), ImVec2(bx + bw * fill, by + U(6)), C(gd), C(gl), C(gl), C(gd));
				char pct[16];
				std::snprintf(pct, sizeof(pct), "%d %%", static_cast<int>(fill * 100.0f + 0.5f));
				const ImVec2 psz = Ui::TextSize(Ui::g_fonts.semi, Px(20), pct);
				Ui::Text(dl, Ui::g_fonts.semi, Px(20), ImVec2(bx + bw - psz.x, by - psz.y - U(10)), C(gl, screen_a), pct);
				Style::Glint(dl, ImVec2(bx, by + U(3)), ImVec2(bx + bw, by + U(3)), fill, screen_a, U(3));
				Style::Sparks(dl, ImVec2(bx + bw * fill - U(30), by - U(40)), ImVec2(bx + bw * fill + U(30), by + U(10)), screen_a, Ui::g_time, Ui::g_unit * 0.4f, 10, 0);
				if (load_k >= 1.0f && exit_t < 0.0f) exit_t = Ui::g_time;
			} else if (exit_t < 0.0f) {
				exit_t = Ui::g_time;
			}
		}
		Ui::g_alpha = 1.0f;
		{ // (lanzador-f2) the F2 shortcut, top centre: a small steel tag; it glows for a moment after each switch
			ImDrawList*       dl   = ImGui::GetForegroundDrawList();
			const char*       what = fullscreen ? T("Modo ventana") : T("Pantalla completa");
			const float       fs   = Px(15);
			const ImVec2      ks   = Ui::TextSize(Ui::g_fonts.semi, fs, "F2");
			const ImVec2      ts   = Ui::TextSize(Ui::g_fonts.text, fs, what);
			const float       w    = ks.x + ts.x + U(48), h = U(30);
			const float       in   = EaseOut((Ui::g_time - 0.4f) / 0.6f);
			const float       glow = 1.0f - Style::Clamp01((Ui::g_time - mode_t) / 1.2f);
			const ImVec2      b0 {(size.x - w) * 0.5f, U(12) - (1.0f - in) * U(40)}, b1 {b0.x + w, b0.y + h};
			Style::ChamferFill(dl, b0, b1, U(6), Style::Col(ImVec4(0.04f, 0.04f, 0.045f, 0.80f), in));
			Style::ChamferStroke(dl, b0, b1, U(6), Style::Col(Mix(Style::kSteelDark, Style::kAmber, glow), in), 1.0f + glow);
			const ImVec2 k0 {b0.x + U(10), b0.y + U(5)}, k1 {k0.x + ks.x + U(12), b1.y - U(5)};
			dl->AddRectFilled(k0, k1, Style::Col(Style::kAmber, in), U(3));
			Ui::Text(dl, Ui::g_fonts.semi, fs, ImVec2(k0.x + U(6), b0.y + (h - ks.y) * 0.5f), Style::Col(Style::kBlack, in), "F2");
			Ui::Text(dl, Ui::g_fonts.text, fs, ImVec2(k1.x + U(10), b0.y + (h - ts.y) * 0.5f), Style::Col(Style::kText, in), what);
		}
		DrawModal(size);
		popup_prev = popup_open;

		// fade in at start, fade to black on the way out
		{
			float black = 1.0f - EaseOut(Ui::g_time / 0.6f);
			if (exit_t >= 0.0f) {
				const float k = (Ui::g_time - exit_t) / 0.35f;
				black         = std::max(black, Ui::EaseIn(k));
				if (k >= 1.0f) {
					play    = screen == Screen::Loading;
					running = false;
				}
			}
			if (black > 0.0f) ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(0, 0), size, Style::Col(ImVec4(0, 0, 0, 1), black));
		}

		ImGui::Render();
		if (gpu) {
			auto* cmd = SDL_AcquireGPUCommandBuffer(gpu);
			SDL_GPUTexture* target = nullptr;
			if (!cmd || !SDL_WaitAndAcquireGPUSwapchainTexture(cmd, window, &target, nullptr, nullptr)) {
				if (cmd) SDL_CancelGPUCommandBuffer(cmd);
				break;
			}
			if (target && storm.Texture()) {
				storm.Render(cmd, Ui::g_time, fx_level);
				auto* data = ImGui::GetDrawData();
				ImGui_ImplSDLGPU3_PrepareDrawData(data, cmd);
				SDL_GPUColorTargetInfo color{};
				color.texture = target;
				color.load_op = SDL_GPU_LOADOP_CLEAR;
				color.store_op = SDL_GPU_STOREOP_STORE;
				if (auto* pass = SDL_BeginGPURenderPass(cmd, &color, 1, nullptr)) {
					ImGui_ImplSDLGPU3_RenderDrawData(data, cmd, pass);
					SDL_EndGPURenderPass(pass);
				}
			}
			if (!SDL_SubmitGPUCommandBuffer(cmd)) break;
			const auto elapsed = SDL_GetTicksNS() - frame_start;
			if (elapsed < 16666667) SDL_DelayPrecise(16666667 - elapsed);
		} else {
			SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			SDL_RenderClear(renderer);
			ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
			SDL_RenderPresent(renderer);
		}
	}

	// JUGAR or SALIR: the precompile saves what it made and quits (asked at JUGAR, here at the latest); the game must not
	// open its caches while it still writes them. Killed after 60 s (what it saved before is kept).
	ShaderPrep::Stop(60000);
	if (gpu) {
		SDL_WaitForGPUIdle(gpu);
		ImGui_ImplSDLGPU3_Shutdown();
	} else ImGui_ImplSDLRenderer3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext(ctx);
	Ui::g_anim.clear();
	Ui::g_row_anim.clear();
	Ui::g_fonts = {};
	g_modal     = {};
	fx.Destroy();
	if (bg != nullptr) SDL_DestroyTexture(bg);
	if (renderer) SDL_DestroyRenderer(renderer);
	release_gpu();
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
Settings              g_launched; // as this run was launched (the metrics panel shows it; g_settings is the next run's)
std::atomic<bool>     g_open {false};
std::atomic<uint64_t> g_revision {1};
std::atomic<uint64_t> g_open_ms {0}, g_close_ms {0}; // SDL_GetTicks of the last open / close
int                   g_tab = 0, g_row = 0;
bool                  g_l3 = false, g_r3 = false;
bool                  g_quit_armed = false;
bool                  g_drop = false; // the selected row's drop-down list is open
int                   g_drop_idx = 0;
uint64_t              g_drop_ms = 0, g_tab_ms = 0, g_flash_ms = 0;
// F1 sliders drawn last frame (window fractions) for the mouse; g_slider_drag: the row being dragged (-1 none).
struct SliderHit {
	int   tab, row;
	float x0, t0, t1, y0, y1;
};
std::vector<SliderHit> g_slider_hits;
int                    g_slider_drag = -1;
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

// ---- Métricas (F8): a panel at the top centre, over the game. The same rows, colours, sizes and 60 s frametime graph
// as the metrics panel of the user's other port (Consolas Bold 15 / 16 / 34 / 10 px x S, S = screen height / 1080,
// 1..2.5; no background). Sources, all of them this process's own or the driver's:
//   FPS / Frame / 1 % bajo / graph: the time between the overlay's draws (one per game flip presented, Present()),
//   FPS shown with frame generation: Frank's FSR swapchain presents (Fsr3::FrameGen::Presents) or real x multiplier
//   (DLSS-G); GPU % / temperature / clock / VRAM: NVML (nvml.dll, what nvidia-smi reads), else DXGI's video memory
//   (QueryVideoMemoryInfo, this process); CPU %: GetSystemTimes; CPU clock: "% Processor Performance" (pdh.dll) x the
//   registry's ~MHz; RAM / commit: GlobalMemoryStatusEx; internal resolution: the game's last PSSR request
//   (PortHooks::g_pssr_size), output: the swapchain; upscaler / quality / DLSS preset / frame generation: settings.
// Closed: nothing at all (no thread until the first F8, the sampler sleeps, Draw returns at once).
namespace MetricsPanel {
const char* T_(const char* es) {
	return I18n::T(es);
}
struct MRow {
	std::string name, value;
	ImU32       color;
};
constexpr ImU32 kGreen = IM_COL32(50, 205, 50, 255), kRed = IM_COL32(255, 0, 0, 255), kBlue = IM_COL32(0, 191, 255, 255),
                kOrange = IM_COL32(255, 165, 0, 255), kWhite = IM_COL32(255, 255, 255, 255), kKhaki = IM_COL32(240, 230, 140, 255),
                kGold = IM_COL32(255, 215, 0, 255), kName = IM_COL32(150, 150, 150, 255);
std::mutex          g_pmutex;
std::vector<MRow>   g_rows;
std::string         g_fps_text;
ImU32               g_fps_color = kWhite;
std::vector<double> g_ft, g_ft_max;
std::atomic<bool>   g_shown {false}, g_started {false};
std::atomic<int>    g_out_w {0}, g_out_h {0};
// The draws' times (present thread), taken by the sampler once a second.
std::mutex          g_frames_mutex;
std::vector<double> g_frame_ms;
std::chrono::steady_clock::time_point g_last_draw {};
ImFont*             g_font = nullptr;
bool                g_font_tried = false;

ImU32 UseColor(double used, double total) {
	if (total <= 0) return kOrange;
	const double f = used / total;
	return f < 0.70 ? kGreen : f < 0.85 ? kGold : f < 0.95 ? kOrange : kRed;
}
std::string Fmt(const char* f, ...) {
	char    text[256];
	va_list args;
	va_start(args, f);
	std::vsnprintf(text, sizeof(text), f, args);
	va_end(args);
	return text;
}

#if defined(_WIN32)
struct Nvml {
	bool  ok  = false;
	void* dev = nullptr;
	int (*util)(void*, unsigned int*)            = nullptr; // nvmlDeviceGetUtilizationRates (gpu, memory)
	int (*temp)(void*, int, unsigned int*)       = nullptr;
	int (*clock)(void*, int, unsigned int*)      = nullptr;
	int (*mem)(void*, unsigned long long*)       = nullptr; // nvmlDeviceGetMemoryInfo (total, free, used)
	void Init() {
		HMODULE m = LoadLibraryW(L"nvml.dll");
		if (m == nullptr) {
			wchar_t sys[MAX_PATH] = {};
			GetSystemDirectoryW(sys, MAX_PATH);
			m = LoadLibraryW((std::wstring(sys) + L"\\nvml.dll").c_str());
		}
		if (m == nullptr) return;
		auto init = reinterpret_cast<int (*)()>(reinterpret_cast<void*>(GetProcAddress(m, "nvmlInit_v2")));
		auto get  = reinterpret_cast<int (*)(unsigned int, void**)>(reinterpret_cast<void*>(GetProcAddress(m, "nvmlDeviceGetHandleByIndex_v2")));
		util      = reinterpret_cast<int (*)(void*, unsigned int*)>(reinterpret_cast<void*>(GetProcAddress(m, "nvmlDeviceGetUtilizationRates")));
		temp      = reinterpret_cast<int (*)(void*, int, unsigned int*)>(reinterpret_cast<void*>(GetProcAddress(m, "nvmlDeviceGetTemperature")));
		clock     = reinterpret_cast<int (*)(void*, int, unsigned int*)>(reinterpret_cast<void*>(GetProcAddress(m, "nvmlDeviceGetClockInfo")));
		mem       = reinterpret_cast<int (*)(void*, unsigned long long*)>(reinterpret_cast<void*>(GetProcAddress(m, "nvmlDeviceGetMemoryInfo")));
		ok = init != nullptr && get != nullptr && util != nullptr && temp != nullptr && mem != nullptr && init() == 0 && get(0, &dev) == 0;
	}
};
// The adapter with the most dedicated memory (as the launcher picks it): this process's video memory use.
struct Dxgi {
	IDXGIAdapter3* adapter = nullptr;
	uint64_t       total   = 0;
	void Init() {
		IDXGIFactory1* factory = nullptr;
		if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory)))) return;
		IDXGIAdapter1* a = nullptr;
		for (UINT i = 0; factory->EnumAdapters1(i, &a) != DXGI_ERROR_NOT_FOUND; i++) {
			DXGI_ADAPTER_DESC1 d {};
			IDXGIAdapter3*     a3 = nullptr;
			if (SUCCEEDED(a->GetDesc1(&d)) && (d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0 && d.DedicatedVideoMemory > total &&
			    SUCCEEDED(a->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&a3)))) {
				if (adapter != nullptr) adapter->Release();
				adapter = a3;
				total   = d.DedicatedVideoMemory;
			}
			a->Release();
		}
		factory->Release();
	}
	uint64_t Used() const {
		DXGI_QUERY_VIDEO_MEMORY_INFO info {};
		if (adapter == nullptr || FAILED(adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info))) return 0;
		return info.CurrentUsage;
	}
};
// "\Processor Information(_Total)\% Processor Performance" (pdh.dll by name) x the processor's ~MHz.
struct CpuPerf {
	void* query   = nullptr;
	void* counter = nullptr;
	long (*collect)(void*)                                      = nullptr;
	long (*value)(void*, unsigned long, unsigned long*, void*) = nullptr;
	int max_mhz = 0;
	void Init() {
		HKEY key = nullptr;
		if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_READ, &key) == ERROR_SUCCESS) {
			DWORD mhz = 0, size = sizeof(mhz);
			if (RegQueryValueExW(key, L"~MHz", nullptr, nullptr, reinterpret_cast<BYTE*>(&mhz), &size) == ERROR_SUCCESS) max_mhz = static_cast<int>(mhz);
			RegCloseKey(key);
		}
		HMODULE m = LoadLibraryW(L"pdh.dll");
		if (m == nullptr) return;
		auto open = reinterpret_cast<long (*)(const wchar_t*, uintptr_t, void**)>(reinterpret_cast<void*>(GetProcAddress(m, "PdhOpenQueryW")));
		auto add  = reinterpret_cast<long (*)(void*, const wchar_t*, uintptr_t, void**)>(reinterpret_cast<void*>(GetProcAddress(m, "PdhAddEnglishCounterW")));
		collect   = reinterpret_cast<long (*)(void*)>(reinterpret_cast<void*>(GetProcAddress(m, "PdhCollectQueryData")));
		value     = reinterpret_cast<long (*)(void*, unsigned long, unsigned long*, void*)>(reinterpret_cast<void*>(GetProcAddress(m, "PdhGetFormattedCounterValue")));
		if (open == nullptr || add == nullptr || collect == nullptr || value == nullptr) return;
		if (open(nullptr, 0, &query) != 0) return;
		if (add(query, L"\\Processor Information(_Total)\\% Processor Performance", 0, &counter) != 0) counter = nullptr;
		if (counter != nullptr) collect(query);
	}
	int Mhz() {
		if (counter == nullptr || max_mhz <= 0) return 0;
		struct {
			unsigned long status;
			double        value;
		} v {};
		collect(query);
		if (value(counter, 0x200 /* PDH_FMT_DOUBLE */, nullptr, &v) != 0) return 0;
		return static_cast<int>(std::lround(v.value * max_mhz / 100.0));
	}
};
#endif

template <class Entry>
const char* LabelOf(const Entry* list, int count, const std::string& id) {
	for (int i = 0; i < count; i++)
		if (id == list[i].id) return T_(list[i].label);
	return nullptr;
}

struct SamplerState {
	uint64_t presents = 0;
	std::chrono::steady_clock::time_point at {};
	uint64_t pssr = 0;
	uint64_t idle0 = 0, total0 = 0;
	std::vector<double> ft, ftm;
};

void Sample(SamplerState& st, const Settings& s, const PcInfo& pc
#if defined(_WIN32)
            , Nvml& nv, Dxgi& dx, CpuPerf& cpu
#endif
) {
	std::vector<MRow> rows;
#if defined(_WIN32)
	if (nv.ok) {
		unsigned int       u[2] = {}, t = 0, clk = 0;
		unsigned long long m[3] = {};
		nv.util(nv.dev, u);
		nv.temp(nv.dev, 0, &t);
		if (nv.clock != nullptr) nv.clock(nv.dev, 0 /* graphics */, &clk);
		nv.mem(nv.dev, m);
		const double used = static_cast<double>(m[2] >> 20), total = static_cast<double>(m[0] >> 20);
		rows.push_back({"GPU", Fmt("%3u %%   %u C", u[0], t), kOrange});
		if (clk > 0) rows.push_back({"GPU reloj", Fmt("%4u MHz", clk), kOrange});
		rows.push_back({"VRAM", Fmt("%.1f / %.0f GB", used / 1024.0, total / 1024.0), UseColor(used, total)});
	} else {
		rows.push_back({"GPU", T_("(sin nvidia-smi)"), kOrange});
		if (dx.adapter != nullptr) {
			const double used = static_cast<double>(dx.Used() >> 20), total = static_cast<double>(dx.total >> 20);
			rows.push_back({"VRAM", Fmt("%.1f / %.0f GB", used / 1024.0, total / 1024.0), UseColor(used, total)});
		}
	}
	{
		FILETIME fi, fk, fu;
		if (GetSystemTimes(&fi, &fk, &fu)) {
			const auto     q    = [](FILETIME f) { return (static_cast<uint64_t>(f.dwHighDateTime) << 32) | f.dwLowDateTime; };
			const uint64_t idle = q(fi), total = q(fk) + q(fu);
			const double   busy = st.total0 != 0 && total > st.total0 ? 100.0 * (1.0 - static_cast<double>(idle - st.idle0) / static_cast<double>(total - st.total0)) : 0.0;
			st.idle0 = idle, st.total0 = total;
			rows.push_back({"CPU", Fmt("%3d %%", static_cast<int>(std::lround(std::clamp(busy, 0.0, 100.0)))), kOrange});
		}
		if (const int mhz = cpu.Mhz(); mhz > 0) rows.push_back({"CPU reloj", Fmt("%4d MHz", mhz), kOrange});
		MEMORYSTATUSEX ms {};
		ms.dwLength = sizeof(ms);
		if (GlobalMemoryStatusEx(&ms)) {
			const double gb    = 1024.0 * 1024.0 * 1024.0;
			const double used  = static_cast<double>(ms.ullTotalPhys - ms.ullAvailPhys) / gb;
			const double total = static_cast<double>(ms.ullTotalPhys) / gb;
			rows.push_back({"RAM", Fmt("%.1f / %.0f GB", used, total), UseColor(used, total)});
			const double climit = static_cast<double>(ms.ullTotalPageFile) / gb;
			const double cused  = std::max(0.0, climit - static_cast<double>(ms.ullAvailPageFile) / gb);
			if (climit > 0) rows.push_back({"Commit", Fmt("%.1f / %.0f GB", cused, climit), cused / climit > 0.90 ? kRed : UseColor(cused, climit)});
		}
	}
#endif
	(void)pc;
	// The frames drawn since the last sample.
	std::vector<double> frames;
	{
		std::scoped_lock lock(g_frames_mutex);
		frames.swap(g_frame_ms);
	}
	const auto   now     = std::chrono::steady_clock::now();
	const double elapsed = st.at == std::chrono::steady_clock::time_point {} ? 1.0 : std::chrono::duration<double>(now - st.at).count();
	st.at                = now;
	double mean = 0, max = 0, low1 = 0, real = 0;
	if (!frames.empty()) {
		double sum = 0;
		for (double ms: frames) sum += ms, max = std::max(max, ms);
		mean = sum / static_cast<double>(frames.size());
		real = mean > 0 ? 1000.0 / mean : 0.0;
		// 1 % low: the rate of the slowest 1 % of this second's frames (at least the slowest one).
		std::vector<double> sorted = frames;
		std::sort(sorted.begin(), sorted.end(), std::greater<>());
		const size_t n = std::max<size_t>(1, sorted.size() / 100);
		double       slow = 0;
		for (size_t i = 0; i < n; i++) slow += sorted[i];
		low1 = slow > 0 ? 1000.0 * static_cast<double>(n) / slow : 0.0;
		st.ft.push_back(mean), st.ftm.push_back(max);
		while (st.ft.size() > 60) st.ft.erase(st.ft.begin()), st.ftm.erase(st.ftm.begin());
	}
	if (mean > 0) {
		rows.push_back({"Frame", Fmt("%.1f ms", mean), kOrange});
	}
	// Escala / Resol. / Modelo: the launched upscaler and the game's own render size (its last PSSR request).
	{
		const char*    dot   = " \xC2\xB7 ";
		const char*    arrow = "\xE2\x86\x92";
		const uint64_t pssr  = PortHooks::g_pssr_count.load(std::memory_order_relaxed);
		const bool     live  = pssr != st.pssr;
		st.pssr              = pssr;
		const uint32_t size  = PortHooks::g_pssr_size.load(std::memory_order_relaxed);
		const int      in_w = static_cast<int>(size >> 16u), in_h = static_cast<int>(size & 0xffffu);
		const int      out_w = g_out_w.load(), out_h = g_out_h.load();
		const bool     pro   = UpscalerUsesPro(s.upscaler);
		std::string    rk    = pro ? s.upscaler : std::string("nativo");
		const char*    name  = LabelOf(kUpscalers, kUpscalerCount, rk);
		const ImU32    col   = rk == "dlss" ? kGreen : rk == "fsr" || rk == "fsr4" ? kRed : rk == "xess" ? kBlue : kOrange;
		std::string    mode;
		if (pro && rk != "lineal") {
			const char* q = LabelOf(kUpscaleQualities, kUpscaleQualityCount, s.upscale_quality);
			if (q != nullptr) mode = q;
		}
		rows.push_back({"Escala", mode.empty() ? std::string(name != nullptr ? name : rk.c_str()) : std::string(name != nullptr ? name : rk.c_str()) + dot + mode, col});
		const uint32_t up    = PortHooks::g_upscaled_size.load(std::memory_order_relaxed);
		const int      up_w = static_cast<int>(up >> 16u), up_h = static_cast<int>(up & 0xffffu);
		if (pro && live && in_h > 0 && out_h > 0 && up_h > 0)
			// dibuja -> reescalador -> pantalla (the graphics mode's target can sit between the two).
			rows.push_back({"Resol.", Fmt("%dx%d %s %dx%d %s %dx%d", in_w, in_h, arrow, up_w, up_h, arrow, out_w, out_h), col});
		else if (pro && live && in_h > 0 && out_h > 0)
			rows.push_back({"Resol.", Fmt("%dx%d %s %dx%d (x%.3g)", in_w, in_h, arrow, out_w, out_h, out_h / static_cast<double>(in_h)), col});
		else if (out_h > 0)
			rows.push_back({"Resol.", Fmt("%s %dx%d", arrow, out_w, out_h), col});
		{
			// Resolución interna del juego: the size of its display state (effects, HUD, composition; videoOut).
			const uint32_t crop = Libs::VideoOut::WolvContentCrop();
			rows.push_back({"Interna", crop != 0 ? Fmt("%ux%u", crop >> 16u, crop & 0xffffu) : std::string("3840x2160"), kKhaki});
		}
		if (pro && rk == "dlss") {
			const char* p = LabelOf(kDlssPresets, kDlssPresetCount, s.dlss_preset);
			rows.push_back({"Modelo", p != nullptr ? p : s.dlss_preset, col});
		}
	}
	// Frame generation: the launched technique and whether it runs now.
	const bool  fsr_fg  = Libs::Graphics::Fsr3::FrameGen::Active();
	const bool  dlss_fg = Libs::Graphics::Dlssg::Active();
	const bool  fg_on   = (fsr_fg && Libs::Graphics::Fsr3::FrameGen::Enabled()) || dlss_fg;
	const bool  fg_nv   = dlss_fg;
	const ImU32 fg_col  = fg_nv ? kGreen : kRed;
	const uint64_t presents = Libs::Graphics::Fsr3::FrameGen::Presents();
	double shown = real;
	int    mult  = 0;
	if (fg_on && real > 0) {
		if (fsr_fg && !dlss_fg && st.presents != 0 && presents > st.presents) shown = static_cast<double>(presents - st.presents) / elapsed;
		else shown = real * std::max(2, s.framegen_mult);
		mult = static_cast<int>(std::lround(shown / real));
	}
	st.presents = presents;
	if (fsr_fg || dlss_fg || s.framegen != "no") {
		const char* label = LabelOf(kFrameGenTechs, kFrameGenTechCount, s.framegen);
		if (fg_on) {
			rows.push_back({"FG", std::string(label != nullptr ? label : s.framegen.c_str()), fg_col});
			if (mult > 1) rows.push_back({"FG ahora", Fmt("x%d", mult), fg_col});
		} else rows.push_back({"FG", T_("Apagada (menú F1)"), kKhaki});
	}
	{
		const char* gm = LabelOf(kGraphicsModes, kGraphicsModeCount, s.graphics_mode);
		rows.push_back({"", gm != nullptr ? std::string(gm) : std::string(T_("Personalizado")), kKhaki});
	}
	std::scoped_lock lock(g_pmutex);
	g_rows      = std::move(rows);
	g_fps_text  = shown > 0 ? (fg_on && real > 0 ? Fmt(T_("FPS %.0f  (real %.0f)"), shown, real) : Fmt("FPS %.0f", shown)) : std::string();
	g_fps_color = fg_on ? (fg_nv ? kGreen : kRed) : kWhite;
	g_ft = st.ft, g_ft_max = st.ftm;
}

void Start(const Settings& s, const PcInfo& pc) {
	if (g_started.exchange(true)) return;
	std::thread([s, pc] {
		SamplerState st;
#if defined(_WIN32)
		Nvml    nv;
		Dxgi    dx;
		CpuPerf cpu;
		nv.Init();
		if (!nv.ok) dx.Init();
		cpu.Init();
#endif
		for (;;) {
			if (g_shown.load(std::memory_order_relaxed)) {
				Sample(st, s, pc
#if defined(_WIN32)
				       , nv, dx, cpu
#endif
				);
			} else st.at = {}, st.presents = 0;
			std::this_thread::sleep_for(std::chrono::seconds(1));
		}
	}).detach();
}

bool Shown() {
	return g_shown.load(std::memory_order_relaxed);
}

void Toggle(const Settings& s, const PcInfo& pc) {
	const bool on = !g_shown.load();
	if (on) {
		std::scoped_lock lock(g_frames_mutex);
		g_frame_ms.clear();
		g_last_draw = {};
	}
	g_shown = on;
	if (on) Start(s, pc);
}

// Present thread, every overlay draw (one per game flip presented while the panel is shown): its interval.
void CountFrame(float width, float height) {
	g_out_w.store(static_cast<int>(width), std::memory_order_relaxed);
	g_out_h.store(static_cast<int>(height), std::memory_order_relaxed);
	const auto       now = std::chrono::steady_clock::now();
	std::scoped_lock lock(g_frames_mutex);
	if (g_last_draw != std::chrono::steady_clock::time_point {}) {
		const double ms = std::chrono::duration<double, std::milli>(now - g_last_draw).count();
		if (ms < 2000.0 && g_frame_ms.size() < 4096) g_frame_ms.push_back(ms); // a pause (menu, loading) is no frame
	}
	g_last_draw = now;
}

// Top-centre, 10 px x S from the top.
void Draw(float width, float height) {
	if (!g_shown.load(std::memory_order_relaxed)) return;
	CountFrame(width, height);
	if (!g_font_tried) {
		g_font_tried         = true;
		const char* names[]  = {"consolab.ttf", "consola.ttf"};
		const std::string fp = WindowsFont(names, std::size(names));
		if (!fp.empty()) g_font = ImGui::GetIO().Fonts->AddFontFromFileTTF(fp.c_str(), 15.0f);
	}
	const float S = std::clamp(height / 1080.0f, 1.0f, 2.5f);
	static std::string font_cjk;
	Ui::MergeCjkInto(ImGui::GetIO(), g_font, &font_cjk); // the labels in Japanese / Chinese / Korean
	ImFont*     f = g_font != nullptr ? g_font : ImGui::GetFont();
	std::vector<MRow>   rows;
	std::string         fps;
	ImU32               fps_col;
	std::vector<double> ft, ftm;
	{
		std::scoped_lock lock(g_pmutex);
		rows = g_rows, fps = g_fps_text, fps_col = g_fps_color, ft = g_ft, ftm = g_ft_max;
	}
	if (rows.empty()) rows.push_back({"", T_("Cargando..."), kOrange});
	const float row_px = std::round(15 * S), title_px = std::round(16 * S), fps_px = std::round(34 * S), small_px = std::round(10 * S);
	const float pad = std::round(8 * S), row_h = std::ceil(row_px * 1.12f), title_h = std::ceil(title_px * 1.4f), fps_h = fps.empty() ? 0.0f : std::ceil(fps_px * 1.1f);
	float       name_w = std::round(90 * S), val_w = std::round(230 * S), wide_w = 0;
	for (const auto& r: rows) {
		const float w = f->CalcTextSizeA(row_px, FLT_MAX, 0, r.value.c_str()).x;
		if (!r.name.empty()) {
			name_w = std::max(name_w, f->CalcTextSizeA(row_px, FLT_MAX, 0, T_(r.name.c_str())).x + std::round(10 * S));
			val_w  = std::max(val_w, w);
		} else wide_w = std::max(wide_w, w);
	}
	const float W       = std::min(std::max(name_w + val_w, wide_w) + 2 * pad, width * 0.4f);
	const float graph_h = std::round(90 * S);
	const float x0 = std::floor((width - W) * 0.5f), y0 = std::round(10 * S);
	auto*       dl    = ImGui::GetForegroundDrawList();
	const char* title = "MARVEL'S WOLVERINE";
	const float tw    = f->CalcTextSizeA(title_px, FLT_MAX, 0, title).x;
	dl->AddText(f, title_px, {std::floor(x0 + (W - tw) * 0.5f), y0 + pad}, kWhite, title);
	float        y = y0 + pad + title_h;
	const ImVec4 clip {x0, y0, x0 + W, y0 + 4000};
	for (const auto& r: rows) {
		if (!r.name.empty()) {
			dl->AddText(f, row_px, {x0 + pad, y}, kName, T_(r.name.c_str()), nullptr, 0, &clip);
			dl->AddText(f, row_px, {x0 + pad + name_w, y}, r.color, r.value.c_str(), nullptr, 0, &clip);
		} else dl->AddText(f, row_px, {x0 + pad, y}, r.color, r.value.c_str(), nullptr, 0, &clip);
		y += row_h;
	}
	if (!fps.empty()) {
		dl->AddText(f, fps_px, {x0 + pad, y}, fps_col, fps.c_str());
		y += fps_h;
	}
	y += pad;
	// The frametime graph: 40 ms at the top, 8.3 / 16.7 / 33.3 lines, the peaks (orange) and the mean (green).
	const float gy = y, gw = W, top = 40.0f;
	for (float ms: {8.3f, 16.7f, 33.3f}) {
		const float ly = gy + graph_h - ms / top * graph_h;
		dl->AddLine({x0, ly}, {x0 + gw, ly}, IM_COL32(60, 60, 60, 255));
	}
	dl->AddText(f, small_px, {x0, gy}, IM_COL32(128, 128, 128, 255), T_("frametime (ms)  40   verde media, naranja picos"));
	dl->AddText(f, small_px, {x0, gy + graph_h - 16.7f / top * graph_h - small_px}, IM_COL32(128, 128, 128, 255), "16.7");
	const auto line = [&](const std::vector<double>& list, ImU32 col) {
		if (list.size() < 2) return;
		const float step = gw / 59.0f, xs = x0 + gw - static_cast<float>(list.size() - 1) * step;
		for (size_t i = 1; i < list.size(); i++) {
			const float y1 = gy + graph_h - std::min(static_cast<float>(list[i - 1]), top) / top * graph_h;
			const float y2 = gy + graph_h - std::min(static_cast<float>(list[i]), top) / top * graph_h;
			dl->AddLine({xs + static_cast<float>(i - 1) * step, y1}, {xs + static_cast<float>(i) * step, y2}, col, 2.0f * S);
		}
	};
	line(ftm, IM_COL32(255, 150, 40, 255));
	line(ft, IM_COL32(0, 255, 0, 255));
}
} // namespace MetricsPanel

// ---- F10: the live profiler (the Demon's Souls port's F8 "Metricas" + the emulator's own counters, drawn in Wolverine's
// style). What it reads is what the log already keeps: Common::FloorStats (the [floor] line: GPU thread proc / empty /
// blocked, rec-thread, the GPU's busy time with KYTY_GPU_TIME, waits, draws / dispatches), RtCost's running totals (the
// [rt-cost] passes) and the process's RAM / page faults (the [mem-census] source). A sampler thread runs only while the
// panel is shown (4 times a second, deltas of counters that are kept anyway); closed, the cost is one relaxed load per
// overlay draw. Per frame = per flip the game asked for (FlipQueue::Reserve), so the numbers match the log's ms/f.
namespace ProfPanel {
using Clock = std::chrono::steady_clock;
constexpr int   kHist = 240; // 60 s at 4 samples a second
struct Line {
	std::string name, value;
	ImU32       color;
};
std::mutex         g_pm;
std::vector<Line>  g_lines;
std::vector<float> g_h_game, g_h_gput, g_h_rec, g_h_gpu; // ms per frame, oldest first
std::atomic<bool>  g_shown {false}, g_started {false};

std::string Fmt(const char* f, ...) {
	char    text[256];
	va_list args;
	va_start(args, f);
	std::vsnprintf(text, sizeof(text), f, args);
	va_end(args);
	return text;
}
void Push(std::vector<float>& h, float v) {
	if (h.size() >= kHist) h.erase(h.begin());
	h.push_back(v);
}
ImU32 MsColor(double ms) {
	return ms < 12.0 ? IM_COL32(50, 205, 50, 255) : ms < 16.7 ? IM_COL32(255, 215, 0, 255) : ms < 33.3 ? IM_COL32(255, 165, 0, 255) : IM_COL32(255, 60, 40, 255);
}

void Sampler() {
	auto& c = Common::FloorStats::Get();
	enum { kFlips, kGpu, kProc, kEmpty, kBlocked, kCmd, kRec, kDrain, kGwait, kRing, kPwait, kPsync, kRbGpu, kRbGame, kSync,
	       kAmmWait, kExpand, kCompMs, kDraws, kDisp, kCb, kHeld, kRtCpu, kRtGpu, kRtN, kN };
	const auto read = [&](uint64_t* v) {
		const std::atomic<uint64_t>* f[] = {&c.flip_requests, &c.gpu_busy_ns, &c.thread_process_ns, &c.thread_empty_ns, &c.thread_blocked_ns,
		                                    &c.thread_command_ns, &c.record_busy_ns, &c.record_drain_ns, &c.gpu_wait_ns, &c.ring_wait_ns,
		                                    &c.pipe_wait_ns, &c.pipe_sync_ns, &c.readback_gpu_ns, &c.readback_game_ns, &c.sync_ns,
		                                    &c.amm_wait_ns, &c.expand_ns, &c.compile_ns, &c.draws, &c.dispatches, &c.cmd_buffers,
		                                    &c.flip_held, &Libs::Graphics::RtCost::g_total_cpu_ns, &Libs::Graphics::RtCost::g_total_gpu_ns,
		                                    &Libs::Graphics::RtCost::g_total_passes};
		static_assert(std::size(f) == kN);
		for (int i = 0; i < kN; i++) v[i] = f[i]->load(std::memory_order_relaxed);
	};
	uint64_t   before[kN] {};
	bool       have = false;
	Clock::time_point at {};
	uint64_t   faults_before = 0;
	for (;;) {
		std::this_thread::sleep_for(std::chrono::milliseconds(250));
		if (!g_shown.load(std::memory_order_relaxed)) {
			have = false;
			continue;
		}
		uint64_t v[kN], d[kN];
		read(v);
		const auto now = Clock::now();
		for (int i = 0; i < kN; i++) d[i] = v[i] - before[i], before[i] = v[i];
		const double secs = std::chrono::duration<double>(now - at).count();
		at = now;
		uint64_t faults = 0;
		double   ws_mb = 0, priv_mb = 0, ram_used = 0, ram_total = 0;
#if defined(_WIN32)
		PROCESS_MEMORY_COUNTERS_EX pmc {};
		if (K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc)) != 0) {
			faults = pmc.PageFaultCount, ws_mb = pmc.WorkingSetSize / 1048576.0, priv_mb = pmc.PrivateUsage / 1048576.0;
		}
		MEMORYSTATUSEX ms {};
		ms.dwLength = sizeof(ms);
		if (GlobalMemoryStatusEx(&ms) != 0) ram_total = ms.ullTotalPhys / 1073741824.0, ram_used = (ms.ullTotalPhys - ms.ullAvailPhys) / 1073741824.0;
#endif
		const uint64_t dfaults = faults - faults_before;
		faults_before          = faults;
		if (!have) {
			have = true;
			continue;
		}
		const double fr  = d[kFlips] != 0 ? static_cast<double>(d[kFlips]) : 0.0;
		const auto   pf  = [&](int i) { return fr > 0 ? static_cast<double>(d[i]) * 1e-6 / fr : 0.0; }; // ns -> ms per frame
		const auto   nf  = [&](int i) { return fr > 0 ? static_cast<double>(d[i]) / fr : 0.0; };
		const double game = fr > 0 ? secs * 1000.0 / fr : 0.0;
		const double gput = pf(kProc), rec = pf(kRec), gpu = pf(kGpu);
		std::vector<Line> L;
		const ImU32 name = IM_COL32(150, 150, 150, 255), white = IM_COL32(235, 235, 235, 255), dim = IM_COL32(160, 165, 170, 255);
		L.push_back({"Juego", fr > 0 ? Fmt("%.2f ms/f  (%.0f fps)", game, fr / secs) : std::string(I18n::T("sin fotogramas")), MsColor(game)});
		L.push_back({"Hilo GPU", Fmt("%.2f ms/f  vacio %.2f  bloq %.2f", gput, pf(kEmpty), pf(kBlocked)), MsColor(gput)});
		// The GPU thread's top phases (all inside proc): the four biggest.
		struct Ph { const char* n; double ms; };
		Ph ph[] = {{"gpu-wait", pf(kGwait)}, {"drain", pf(kDrain)}, {"pipe-wait", pf(kPwait)}, {"pipe-sync", pf(kPsync)},
		           {"readback", pf(kRbGpu)}, {"syncwalk", pf(kSync)}, {"ring", pf(kRing)}, {"expand", pf(kExpand)}, {"cmd", pf(kCmd)}};
		std::sort(std::begin(ph), std::end(ph), [](const Ph& a, const Ph& b) { return a.ms > b.ms; });
		std::string top;
		for (int i = 0; i < 4; i++) if (ph[i].ms >= 0.01) top += Fmt("%s%s %.2f", top.empty() ? "" : "  ", ph[i].n, ph[i].ms);
		L.push_back({"  fases", top.empty() ? std::string("-") : top, dim});
		L.push_back({"Rec-thread", Fmt("%.2f ms/f", rec), MsColor(rec)});
		L.push_back({"GPU", d[kGpu] != 0 ? Fmt("%.2f ms/f", gpu) : std::string("n/d (KYTY_GPU_TIME=1)"), d[kGpu] != 0 ? MsColor(gpu) : dim});
		if (d[kRtN] != 0) L.push_back({"RT", Fmt("%.1f pases/f  CPU %.2f  GPU %.2f ms/f", nf(kRtN), pf(kRtCpu), pf(kRtGpu)), white});
		L.push_back({"Esperas", Fmt("juego-readback %.2f  amm %.2f  retenidos %.1f/f", pf(kRbGame), pf(kAmmWait), nf(kHeld)), white});
		L.push_back({"Trabajo", Fmt("draws %.0f  dispatch %.0f  cb %.0f /f", nf(kDraws), nf(kDisp), nf(kCb)), white});
		if (d[kCompMs] != 0) L.push_back({"Shaders", Fmt("%.0f ms compilando", d[kCompMs] * 1e-6), IM_COL32(255, 165, 0, 255)});
		L.push_back({"RAM", Fmt("proc %.0f MB (privada %.0f)  sistema %.1f/%.1f GB", ws_mb, priv_mb, ram_used, ram_total), white});
		L.push_back({"Fallos pag.", Fmt("%.0f/s", secs > 0 ? dfaults / secs : 0.0), dfaults / std::max(secs, 0.001) > 20000 ? IM_COL32(255, 165, 0, 255) : white});
		(void)name;
		std::scoped_lock lock(g_pm);
		g_lines = std::move(L);
		if (fr > 0) Push(g_h_game, static_cast<float>(game)), Push(g_h_gput, static_cast<float>(gput)), Push(g_h_rec, static_cast<float>(rec)),
		            Push(g_h_gpu, static_cast<float>(gpu));
	}
}

bool Shown() {
	return g_shown.load(std::memory_order_relaxed);
}
void Toggle() {
	const bool on = !g_shown.load();
	if (on) {
		std::scoped_lock lock(g_pm);
		g_lines.clear(), g_h_game.clear(), g_h_gput.clear(), g_h_rec.clear(), g_h_gpu.clear();
	}
	g_shown = on;
	if (on && !g_started.exchange(true)) std::thread(Sampler).detach();
}

void Draw(float width, float height) {
	if (!g_shown.load(std::memory_order_relaxed)) return;
	std::vector<Line>  L;
	std::vector<float> hg, ht, hr, hp;
	{
		std::scoped_lock lock(g_pm);
		L = g_lines, hg = g_h_game, ht = g_h_gput, hr = g_h_rec, hp = g_h_gpu;
	}
	if (L.empty()) L.push_back({"", I18n::T("Cargando..."), IM_COL32(255, 165, 0, 255)});
	const float S = std::clamp(height / 1080.0f, 1.0f, 2.5f);
	static std::string font_cjk;
	Ui::MergeCjkInto(ImGui::GetIO(), ImGui::GetFont(), &font_cjk); // the labels in Japanese / Chinese / Korean
	ImFont*     f = ImGui::GetFont();
	const float px = std::round(15 * S), title_px = std::round(17 * S), small_px = std::round(11 * S), pad = std::round(10 * S);
	const float row_h = std::ceil(px * 1.2f), name_w = std::round(96 * S);
	float       val_w = std::round(300 * S);
	for (const auto& l: L) val_w = std::max(val_w, f->CalcTextSizeA(px, FLT_MAX, 0, l.value.c_str()).x);
	const float W = std::min(name_w + val_w + 2 * pad, width * 0.45f), graph_h = std::round(110 * S);
	const float x0 = std::round(14 * S), y0 = std::round(14 * S);
	const float H  = pad + title_px * 1.5f + row_h * static_cast<float>(L.size()) + pad + graph_h + small_px * 1.6f + pad;
	auto*       dl = ImGui::GetForegroundDrawList();
	dl->AddRectFilled({x0, y0}, {x0 + W, y0 + H}, Style::Col(Style::kPanel), 6 * S);
	dl->AddRectFilled({x0, y0}, {x0 + 4 * S, y0 + H}, Style::Col(Style::kAmber), 6 * S, ImDrawFlags_RoundCornersLeft);
	dl->AddRect({x0, y0}, {x0 + W, y0 + H}, Style::Col(Style::kSteelDark), 6 * S);
	float y = y0 + pad;
	dl->AddText(f, title_px, {x0 + pad + 4 * S, y}, Style::Col(Style::kAmber), I18n::T("PERFILADOR (F10)"));
	y += title_px * 1.5f;
	const ImVec4 clip {x0, y0, x0 + W - pad * 0.5f, y0 + H};
	for (const auto& l: L) {
		dl->AddText(f, px, {x0 + pad + 4 * S, y}, Style::Col(Style::kTextDim), I18n::T(l.name.c_str()), nullptr, 0, &clip);
		dl->AddText(f, px, {x0 + pad + 4 * S + name_w, y}, l.color, l.value.c_str(), nullptr, 0, &clip);
		y += row_h;
	}
	y += pad * 0.5f;
	// The graph: ms per frame of the last 60 s, 40 ms at the top, 8.3 / 16.7 / 33.3 lines.
	const float gx = x0 + pad + 4 * S, gw = W - 2 * pad - 4 * S, gy = y, top = 40.0f;
	dl->AddRectFilled({gx, gy}, {gx + gw, gy + graph_h}, Style::Col(Style::kBlack, 0.6f));
	for (float ms: {8.3f, 16.7f, 33.3f}) {
		const float ly = gy + graph_h - ms / top * graph_h;
		dl->AddLine({gx, ly}, {gx + gw, ly}, IM_COL32(70, 70, 70, 255));
		dl->AddText(f, small_px, {gx + 2, ly - small_px}, IM_COL32(120, 120, 120, 255), Fmt("%.1f", ms).c_str());
	}
	const auto line = [&](const std::vector<float>& h, ImU32 col) {
		if (h.size() < 2) return;
		const float step = gw / static_cast<float>(kHist - 1), xs = gx + gw - static_cast<float>(h.size() - 1) * step;
		for (size_t i = 1; i < h.size(); i++) {
			const float y1 = gy + graph_h - std::min(h[i - 1], top) / top * graph_h, y2 = gy + graph_h - std::min(h[i], top) / top * graph_h;
			dl->AddLine({xs + static_cast<float>(i - 1) * step, y1}, {xs + static_cast<float>(i) * step, y2}, col, 1.6f * S);
		}
	};
	const ImU32 cg = IM_COL32(235, 235, 235, 255), ct = Style::Col(Style::kAmber), cr = IM_COL32(0, 191, 255, 255), cp = IM_COL32(220, 60, 50, 255);
	line(hp, cp), line(hr, cr), line(ht, ct), line(hg, cg);
	y = gy + graph_h + small_px * 0.3f;
	float lx = gx;
	for (auto [t, col]: {std::pair {I18n::T("Juego"), cg}, {I18n::T("Hilo GPU"), ct}, {"Rec-thread", cr}, {"GPU", cp}}) {
		dl->AddRectFilled({lx, y + small_px * 0.3f}, {lx + small_px * 0.8f, y + small_px}, col);
		dl->AddText(f, small_px, {lx + small_px, y}, IM_COL32(170, 170, 170, 255), t);
		lx += small_px + f->CalcTextSizeA(small_px, FLT_MAX, 0, t).x + small_px;
	}
}
} // namespace ProfPanel

// Rows of the in-game menu: the shared options + the menu's own actions (last tab "Juego").
std::vector<Tab> InGameTabs() {
	std::vector<Tab> tabs = BuildTabs(g_settings, g_rt.pc, true);
	Tab              game {T("Juego"), {}, 6};
	if (Libs::Graphics::Fsr3::FrameGen::Active()) {
		Row fg;
		fg.label  = T("Frame generation ahora");
		fg.tip    = T("Enciende o apaga la frame generation al momento.");
		fg.action = [] { Libs::Graphics::Fsr3::FrameGen::Toggle(); };
		game.rows.push_back(fg);
	}
	Row metrics;
	metrics.label  = T("Métricas (F8)");
	metrics.tip    = T("Muestra u oculta el panel de métricas: FPS, frametime, CPU, GPU, RAM, VRAM y resolución.");
	metrics.action = [] { MetricsPanel::Toggle(g_launched, g_rt.pc); };
	game.rows.push_back(metrics);
	Row prof;
	prof.label  = T("Perfilador (F10)");
	prof.tip    = T("Muestra u oculta el perfilador: ms por fotograma del juego, del hilo GPU (y sus fases), del rec-thread y de la GPU, esperas, RAM y una gráfica.");
	prof.action = [] { ProfPanel::Toggle(); };
	game.rows.push_back(prof);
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
		RestoreAtExit(); // commandline.txt as the original before the process goes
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
	ApplyKbm(g_settings);
	::Kernel::GameSettingsGuard::SetTargets(GameSettingsSpec(g_settings)); // Imagen: into the game's memory now
	// Mandos: vibration and pad speaker at once (the rumble / haptics read the config on every buffer).
	Config::SetControllerVibrationIntensity(static_cast<uint32_t>(std::clamp(std::atoi(g_settings.vibration.c_str()), 0, 100)));
	Config::SetControllerSpeakerVolume(static_cast<uint32_t>(std::clamp(std::atoi(g_settings.pad_volume.c_str()), 0, 100)));
	Config::SetAudioGainPercent(static_cast<uint32_t>(std::clamp(std::atoi(g_settings.game_volume.c_str()), 0, 300))); // audio.cpp reads it every buffer
	Libs::Controller::ReapplyVibration();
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
			else if (nr > 0 && rows[g_row].enabled && !rows[g_row].items.empty() && !rows[g_row].slider) {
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
	// (kbm) Rebinding: the next key / mouse button / wheel step becomes the action's key; Esc cancels.
	if (g_rebind >= 0 && g_open.load()) {
		std::string key;
		bool        done = false;
		if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
			done = true;
			const SDL_Keycode k = e.key.key;
			if (k != SDLK_ESCAPE && k != SDLK_F1 && k != SDLK_F7 && k != SDLK_F8 && k != SDLK_F10 && k != SDLK_F11) key = SDL_GetKeyName(k);
		} else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
			done = true;
			switch (e.button.button) {
				case SDL_BUTTON_LEFT: key = "Mouse:Left"; break;
				case SDL_BUTTON_RIGHT: key = "Mouse:Right"; break;
				case SDL_BUTTON_MIDDLE: key = "Mouse:Middle"; break;
				case SDL_BUTTON_X1: key = "Mouse:X1"; break;
				case SDL_BUTTON_X2: key = "Mouse:X2"; break;
				default: break;
			}
		} else if (e.type == SDL_EVENT_MOUSE_WHEEL && e.wheel.y != 0) {
			done = true;
			key  = (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.y : e.wheel.y) > 0 ? "Mouse:WheelUp" : "Mouse:WheelDown";
		}
		if (e.type == SDL_EVENT_KEY_UP || e.type == SDL_EVENT_MOUSE_BUTTON_UP || e.type == SDL_EVENT_MOUSE_MOTION) return true;
		if (done) {
			if (!key.empty()) {
				KbmBind(&g_settings.keymap, kKbmActions[g_rebind].control, key);
				SaveSettings(g_rt.ini_path, g_settings);
				ApplyKbm(g_settings);
			}
			g_rebind                 = -1;
			InputDevice::g_rebinding = false;
			Touch();
			return true;
		}
	}
	if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_F1) {
		if (!e.key.repeat) SetOpen(!g_open.load());
		return true;
	}
	// F8: the metrics panel (Frank's F8, frame generation on / off, is in this menu's "Juego" tab instead).
	if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_F8) {
		if (!e.key.repeat) MetricsPanel::Toggle(g_launched, g_rt.pc);
		Touch();
		return true;
	}
	if (e.type == SDL_EVENT_KEY_UP && e.key.key == SDLK_F8) return true;
	// F10: the live profiler (ProfPanel); on the pad, L3 + R3 held is the menu, so the pad toggles it from F1 > Juego.
	if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_F10) {
		// KYTY_CAJA_NEGRA=1: F10 es "lo acabo de ver" (vuelca la caja negra), no el perfilador.
		if (::Libs::Graphics::BlackBox::On()) {
			if (!e.key.repeat) ::Libs::Graphics::BlackBox::RequestDump();
			return true;
		}
		if (!e.key.repeat) ProfPanel::Toggle();
		Touch();
		return true;
	}
	if (e.type == SDL_EVENT_KEY_UP && e.key.key == SDLK_F10) return true;
	if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e.type == SDL_EVENT_GAMEPAD_BUTTON_UP) {
		const bool down = e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
		if (down) g_pad_seen = PadKindOf(SDL_GetGamepadTypeForID(e.gbutton.which)); SyncPadXbox(); // (mandos-tipo) the F1 hints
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
		case SDL_EVENT_MOUSE_BUTTON_UP: {
			// sliders: click on the field and drag (left button)
			const bool down = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT;
			const bool up   = e.type == SDL_EVENT_MOUSE_BUTTON_UP && e.button.button == SDL_BUTTON_LEFT;
			if (up) {
				if (g_slider_drag >= 0) Saved();
				g_slider_drag = -1;
				return true;
			}
			if (!down && !(e.type == SDL_EVENT_MOUSE_MOTION && g_slider_drag >= 0)) return true;
			int ww = 0, wh = 0;
			SDL_Window* win = SDL_GetWindowFromID(e.type == SDL_EVENT_MOUSE_MOTION ? e.motion.windowID : e.button.windowID);
			if (win == nullptr || !SDL_GetWindowSize(win, &ww, &wh) || ww <= 0 || wh <= 0) return true;
			const float fx = (e.type == SDL_EVENT_MOUSE_MOTION ? e.motion.x : e.button.x) / static_cast<float>(ww);
			const float fy = (e.type == SDL_EVENT_MOUSE_MOTION ? e.motion.y : e.button.y) / static_cast<float>(wh);
			for (const auto& hit: g_slider_hits) {
				if (hit.tab != g_tab) continue;
				const bool on = fx >= hit.x0 && fy >= hit.y0 && fy < hit.y1;
				if (down ? !on : hit.row != g_slider_drag) continue;
				std::vector<Tab> tabs = InGameTabs();
				if (g_tab >= static_cast<int>(tabs.size()) || hit.row >= static_cast<int>(tabs[g_tab].rows.size())) break;
				if (down) {
					g_slider_drag = hit.row;
					g_row         = hit.row;
					g_drop        = false;
				}
				if (SliderSetFraction(tabs[g_tab].rows[hit.row], (fx - hit.t0) / std::max(0.0001f, hit.t1 - hit.t0)))
					Config::SetAudioGainPercent(static_cast<uint32_t>(std::clamp(std::atoi(g_settings.game_volume.c_str()), 0, 300))); // heard while dragging; saved on release
				Touch();
				break;
			}
			return true;
		}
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

bool MenuVisible() {
	return g_open.load(std::memory_order_relaxed) || Closing(SDL_GetTicks());
}

// The menu, or the metrics panel alone (the overlay then draws over every game frame; it does not re-present).
bool Visible() {
	return MenuVisible() || MetricsPanel::Shown() || ProfPanel::Shown();
}

// While open (or closing) the picture moves every frame (sparks, slides): a new revision per ~16 ms makes the overlay
// redraw even when the game itself is not presenting. Closed: the plain counter (nothing changes).
// [dlss] plan B notice: shown until this tick (Draw sets it at its first call; Revision redraws meanwhile).
static std::atomic<uint64_t> g_no_dlss_notice_until {
    std::getenv("KYTY_WOLV_SIN_DLSS") != nullptr ? ~uint64_t {0} / 2u : 0u};

uint64_t Revision() {
	const uint64_t r = g_revision.load(std::memory_order_relaxed);
	// [dlss] plan B notice (Draw): redrawn once a second for its 21 s so it appears and goes away.
	if (!MenuVisible() && g_no_dlss_notice_until.load(std::memory_order_relaxed) + 1000u > SDL_GetTicks())
		return r + (SDL_GetTicks() / 1000u) * 2u + 1u;
	if (!MenuVisible()) return r; // the metrics panel alone: redrawn with the game's own frames, no extra presents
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
	MetricsPanel::Draw(width, height);
	ProfPanel::Draw(width, height);
	{
		// [dlss] plan B (wv-main.cpp --sin-dlss): the first 20 s of the game, why DLSS is not on in this run.
		static const bool     no_dlss = std::getenv("KYTY_WOLV_SIN_DLSS") != nullptr;
		static const uint64_t since   = SDL_GetTicks();
		static const bool     armed   = no_dlss && (g_no_dlss_notice_until.store(since + 20000u), true);
		(void)armed;
		if (no_dlss && SDL_GetTicks() - since < 20000u) {
			ImDrawList* dl   = ImGui::GetForegroundDrawList();
			const float px   = std::max(18.0f, height / 45.0f);
			const char* line = T("DLSS no se pudo iniciar (el driver rechazó el dispositivo Vulkan con Streamline). "
			                     "Esta partida usa FSR 4 / PSSR lineal. Detalles en wolverine.log ([dlss]).");
			if (I18n::IsCjk(I18n::Language()) && !g_fonts_tried) { // the notice needs the CJK font too
				g_fonts_tried = true;
				g_f1_fonts    = Ui::LoadFonts(ImGui::GetIO());
			}
			ImFont*      nf = g_f1_fonts.text != nullptr ? g_f1_fonts.text : ImGui::GetFont();
			const ImVec2 at(px, px);
			const ImVec2 sz = nf->CalcTextSizeA(px, width - 2.0f * px, width - 2.0f * px, line);
			dl->AddRectFilled(ImVec2(at.x - 10.0f, at.y - 8.0f), ImVec2(at.x + sz.x + 10.0f, at.y + sz.y + 8.0f),
			                  IM_COL32(20, 0, 0, 210), 6.0f);
			dl->AddText(nf, px, at, IM_COL32(255, 190, 60, 255), line, nullptr, width - 2.0f * px);
		}
	}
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
	Ui::MergeCjk(ImGui::GetIO(), &g_f1_fonts);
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
	g_slider_hits.clear();
	for (int i = 0; i < static_cast<int>(rows.size()); i++) {
		const Row&  r   = rows[i];
		const bool  sel = i == g_row;
		const float ra  = k * EaseOut((tab_age - 0.04f * i) / 0.25f);
		const float ox  = (1.0f - ra) * U(24);
		const bool  has_note = (!r.enabled && r.note[0] != '\0') || r.restart;
		const char* note_text = !r.enabled && r.note[0] != '\0' ? r.note : T("Se aplica al reiniciar el juego");
		const ImVec4 col = !r.enabled ? Style::kDisabled : (sel ? ImVec4(1.0f, 0.93f, 0.75f, 1.0f) : Style::kText);
		const float  fs  = Px(20);
		const ImVec2 ts  = Ui::TextSize(g_f1_fonts.semi, fs, r.label);
		const float  ly  = has_note ? y + rh * 0.5f - ts.y + U(3) : y + (rh - ts.y) * 0.5f;
		dl->PushClipRect(ImVec2(rx, y), ImVec2(r.items.empty() ? rx + rw : rx + rw - vw - U(20), y + rh), true);
		Ui::Text(dl, g_f1_fonts.semi, fs, ImVec2(rx + U(32) + ox + (sel ? U(4) : 0.0f), ly), C(col, ra), r.label);
		if (has_note) Ui::Text(dl, g_f1_fonts.text, Px(15), ImVec2(rx + U(32) + ox, ly + ts.y + U(1)), C(r.restart && r.enabled ? Style::kSteel : Mix(Style::kRed, Style::kAmber, 0.35f), 0.85f * ra), note_text);
		dl->PopClipRect();
		if (!r.items.empty()) {
			// the value as a drop-down field; on the selected row, arrows say left / right change it
			const ImVec2 f0 {rx + rw - vw - U(8) + ox, y + U(8)}, f1 {rx + rw - U(8) + ox, y + rh - U(8)};
			const float  fa = ra * (r.enabled ? 1.0f : 0.4f);
			Style::ChamferFill(dl, f0, f1, U(7), C(sel ? ImVec4(0.13f, 0.115f, 0.08f, 0.97f) : ImVec4(0.055f, 0.057f, 0.065f, 0.95f), fa));
			Style::ChamferStroke(dl, f0, f1, U(7), C(sel ? Style::kAmber : Style::kSteelDark, fa), std::max(1.0f, U(1.5f)));
			if (r.slider) {
				const int   n    = static_cast<int>(r.items.size());
				const int   cur  = IndexOf(r);
				const float t0   = f0.x + U(18), t1 = f1.x - U(88), cy = (f0.y + f1.y) * 0.5f;
				const float fk   = anim("slider_" + std::string(r.label), n > 1 ? static_cast<float>(cur) / static_cast<float>(n - 1) : 0.0f, 18.0f);
				const float kx   = t0 + (t1 - t0) * fk;
				dl->AddRectFilled(ImVec2(t0, cy - U(2)), ImVec2(t1, cy + U(2)), C(Style::kSteelDark, fa), U(2));
				dl->AddRectFilledMultiColor(ImVec2(t0, cy - U(2)), ImVec2(kx, cy + U(2)), C(Style::kRed, fa), C(Style::kAmber, fa), C(Style::kAmber, fa), C(Style::kRed, fa));
				const float bb = sel ? (0.5f + 0.5f * std::sin(Ui::g_time * 5.0f)) * U(1.5f) : 0.0f;
				dl->AddCircleFilled(ImVec2(kx, cy), U(8) + (sel ? U(2) : 0.0f) + bb, C(sel ? Style::kAmber : Style::kText, fa), 20);
				const char*  v  = r.items[cur].label.c_str();
				const ImVec2 vs = Ui::TextSize(g_f1_fonts.semi, Px(18), v);
				Ui::Text(dl, g_f1_fonts.semi, Px(18), ImVec2(f1.x - U(14) - vs.x, cy - vs.y * 0.5f), C(sel ? Style::kAmber : Style::kText, fa), v);
				// the mouse drags it (OnEvent): the track in window fractions
				g_slider_hits.push_back({g_tab, i, (f0.x) / width, (t0) / width, (t1) / width, y / height, (y + rh) / height});
			} else if (IsBool(r)) {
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
	         PadIsXbox() ? (g_drop ? T("Arriba / abajo: elegir   Intro / A: aceptar   Esc / B: cerrar la lista")
	                               : T("Flechas / cruceta: moverse y cambiar   Q E / LB RB: pestañas   Intro / A: aceptar   Esc / B / F1: volver"))
	         : g_drop ? T("Arriba / abajo: elegir   Intro / X: aceptar   Esc / Círculo: cerrar la lista")
	                  : T("Flechas / cruceta: moverse y cambiar   Q E / L1 R1: pestañas   Intro / X: aceptar   Esc / Círculo / F1: volver"),
	         pw - U(72));
}

// (iconos-xbox) Every window event (pad, keyboard, mouse: InputDevice::Active changes with them) re-syncs the game's
// own icons before the port's handler runs.
bool OnEventSync(const SDL_Event& e) {
	const bool taken = OnEvent(e);
	SyncPadXbox();
	return taken;
}
const PortHooks::Hooks kHooks {OnEventSync, Visible, Revision, Draw, true, true, MenuVisible};

} // namespace

void InstallInGameMenu(const Runtime& runtime, const Settings& launched) {
	{
		std::scoped_lock lock(g_mutex);
		g_rt       = runtime;
		g_settings = launched;
		ApplyPadType(launched);
		ApplyKbm(launched);
		g_launched = launched;
	}
	PortHooks::g_hooks = &kHooks;
}

} // namespace Port
