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
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <iterator>
#include <mutex>
#include <string>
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
		t.rows.push_back(up);
		Row preset     = StrRow(T("Preset de DLSS"), T("El modelo de DLSS. Automático: el del propio DLSS."), Items(kDlssPresets, kDlssPresetCount), &s.dlss_preset);
		preset.enabled = s.pro_mode && s.upscaler == "dlss" && pc.nvidia;
		t.rows.push_back(preset);
		Row sharp     = StrRow(T("Nitidez"), T("La nitidez del reescalador."), Items(kSharpness, kSharpnessCount), &s.sharpness);
		sharp.enabled = s.pro_mode && FindUpscaler(s.upscaler)->pssr_arg != nullptr;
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

// The launcher's row: label on the left, a combo on the right.
void LauncherRow(Row& r, float label_w) {
	ImGui::PushID(r.label);
	ImGui::BeginDisabled(!r.enabled);
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted(r.label);
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && r.tip[0] != '\0') ImGui::SetTooltip("%s", r.tip);
	ImGui::SameLine(label_w);
	ImGui::SetNextItemWidth(-1.0f);
	const int cur = IndexOf(r);
	if (ImGui::BeginCombo("##v", r.items.empty() ? "" : r.items[cur].label.c_str())) {
		for (size_t i = 0; i < r.items.size(); i++) {
			const bool sel = static_cast<int>(i) == cur;
			if (ImGui::Selectable(r.items[i].label.c_str(), sel, r.items[i].enabled ? 0 : ImGuiSelectableFlags_Disabled)) r.set(r.items[i].id);
			if (sel) ImGui::SetItemDefaultFocus();
		}
		ImGui::EndCombo();
	}
	ImGui::EndDisabled();
	ImGui::PopID();
}

std::string g_title_font_path, g_text_font_path;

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

} // namespace

// ---------------------------------------------------------------------------------------------------------------------
// The launcher
// ---------------------------------------------------------------------------------------------------------------------

bool RunLauncher(const Runtime& rt, Settings* settings) {
	Settings s = *settings;
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return true; // no window possible: play with the settings as they are
	SDL_Window* window = SDL_CreateWindow(Style::kWindowTitle, 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
	SDL_Renderer* renderer = window != nullptr ? SDL_CreateRenderer(window, nullptr) : nullptr;
	if (renderer == nullptr) {
		if (window != nullptr) SDL_DestroyWindow(window);
		SDL_Quit();
		return true;
	}
	SDL_SetRenderVSync(renderer, 1);
	SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

	IMGUI_CHECKVERSION();
	ImGuiContext* ctx = ImGui::CreateContext();
	ImGui::SetCurrentContext(ctx);
	ImGuiIO& io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
	Style::Apply(ImGui::GetStyle());
	g_text_font_path  = WindowsFont(Style::kFontText, std::size(Style::kFontText));
	g_title_font_path = WindowsFont(Style::kFontTitle, std::size(Style::kFontTitle));
	ImFont* text_font  = g_text_font_path.empty() ? nullptr : io.Fonts->AddFontFromFileTTF(g_text_font_path.c_str(), Style::kFontTextSize);
	ImFont* title_font = g_title_font_path.empty() ? nullptr : io.Fonts->AddFontFromFileTTF(g_title_font_path.c_str(), Style::kFontTitleSize);
	if (text_font != nullptr) io.FontDefault = text_font;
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
			if (bg != nullptr) SDL_UpdateTexture(bg, nullptr, px, bg_w * 4);
			stbi_image_free(px);
		}
	}

	bool        play = false, running = true, options = false;
	std::string notice;
	while (running) {
		SDL_Event e;
		while (SDL_PollEvent(&e)) {
			ImGui_ImplSDL3_ProcessEvent(&e);
			if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) running = false;
		}
		if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) {
			SDL_Delay(30);
			continue;
		}
		ImGui_ImplSDLRenderer3_NewFrame();
		ImGui_ImplSDL3_NewFrame();
		ImGui::NewFrame();

		const ImVec2 size = io.DisplaySize;
		ImDrawList*  bgdl = ImGui::GetBackgroundDrawList();
		if (bg != nullptr) {
			// Cover: the image fills the window, cropped to keep its shape.
			const float sx = size.x / static_cast<float>(bg_w), sy = size.y / static_cast<float>(bg_h);
			const float k  = std::max(sx, sy);
			const float w = bg_w * k, h = bg_h * k;
			bgdl->AddImage(ImTextureRef(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(bg))), ImVec2((size.x - w) * 0.5f, (size.y - h) * 0.5f),
			               ImVec2((size.x + w) * 0.5f, (size.y + h) * 0.5f));
			// The image (fondo-wolverine.jpg) brings its own title on the left: darken only the right, where the menu goes.
			bgdl->AddRectFilledMultiColor(ImVec2(size.x * 0.5f, 0), size, Style::Col(Style::kBlack, 0.0f), Style::Col(Style::kBlack, 0.70f),
			                              Style::Col(Style::kBlack, 0.70f), Style::Col(Style::kBlack, 0.0f));
		} else {
			Style::DrawBackground(bgdl, ImVec2(0, 0), size);
		}

		// Title (only without a background image: fondo-wolverine.jpg already has it)
		const float margin = size.x * 0.05f;
		if (bg == nullptr) {
		if (title_font != nullptr) ImGui::PushFont(title_font, Style::kFontTitleSize);
		bgdl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(margin, size.y * 0.09f), Style::Col(Style::kAmber), Style::kTitle);
		const float title_h = ImGui::GetFontSize();
		if (title_font != nullptr) ImGui::PopFont();
		bgdl->AddRectFilled(ImVec2(margin, size.y * 0.09f + title_h + 6.0f), ImVec2(margin + size.x * 0.22f, size.y * 0.09f + title_h + 9.0f),
		                    Style::Col(Style::kRed));
		bgdl->AddText(ImVec2(margin, size.y * 0.09f + title_h + 16.0f), Style::Col(Style::kSteel), Style::kSubtitle);
		}
		// With the image the menu sits on the right (the dark side), away from the character and the title.
		const float panel_w = std::max(300.0f, size.x * 0.26f);
		const float main_x  = bg != nullptr ? size.x - margin - panel_w : margin;

		const ImGuiWindowFlags panel = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings;
		if (!options) {
			ImGui::SetNextWindowPos(ImVec2(main_x, size.y * 0.42f));
			ImGui::SetNextWindowSize(ImVec2(panel_w, 0.0f));
			ImGui::SetNextWindowBgAlpha(0.0f);
			ImGui::Begin("##main", nullptr, panel | ImGuiWindowFlags_NoBackground);
			const ImVec2 bsize(-1.0f, 52.0f);
			ImGui::PushStyleColor(ImGuiCol_Button, Style::kAmber);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.85f, 0.3f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_Text, Style::kBlack);
			if (ImGui::Button(T("JUGAR"), bsize)) {
				if (!rt.is_game(s.game) && rt.pick_folder) {
					const std::string f = rt.pick_folder();
					if (!f.empty()) s.game = f;
				}
				if (rt.is_game(s.game)) {
					play    = true;
					running = false;
				} else {
					notice = T("Elige la carpeta del juego (la que tiene eboot.bin).");
				}
			}
			ImGui::PopStyleColor(3);
			ImGui::SetItemDefaultFocus();
			if (ImGui::Button(T("OPCIONES"), bsize)) options = true;
			if (ImGui::Button(T("SALIR"), bsize)) running = false;
			if (!notice.empty()) {
				ImGui::PushStyleColor(ImGuiCol_Text, Style::kRed);
				ImGui::TextWrapped("%s", notice.c_str());
				ImGui::PopStyleColor();
			}
			ImGui::End();
			// The PC, bottom right
			std::string info = rt.pc.gpu + "  |  " + rt.pc.cpu;
			bgdl->AddText(ImVec2(main_x, size.y - 34.0f), Style::Col(Style::kTextDim), info.c_str());
		} else {
			ImGui::SetNextWindowPos(ImVec2(margin, size.y * 0.30f));
			ImGui::SetNextWindowSize(ImVec2(size.x - margin * 2.0f, size.y * 0.62f));
			ImGui::Begin("##options", nullptr, panel);
			std::vector<Tab> tabs = BuildTabs(s, rt.pc);
			if (ImGui::BeginTabBar("##tabs")) {
				for (auto& t: tabs) {
					if (ImGui::BeginTabItem(t.name)) {
						ImGui::Spacing();
						const float label_w = ImGui::GetContentRegionAvail().x * 0.42f;
						for (auto& r: t.rows) LauncherRow(r, label_w);
						ImGui::EndTabItem();
					}
				}
				if (ImGui::BeginTabItem(T("Juego"))) {
					ImGui::Spacing();
					ImGui::TextUnformatted(T("Carpeta del juego"));
					ImGui::PushStyleColor(ImGuiCol_Text, rt.is_game(s.game) ? Style::kText : Style::kRed);
					ImGui::TextWrapped("%s", s.game.empty() ? T("(sin elegir)") : s.game.c_str());
					ImGui::PopStyleColor();
					if (ImGui::Button(T("Elegir carpeta...")) && rt.pick_folder) {
						const std::string f = rt.pick_folder();
						if (!f.empty()) s.game = f;
					}
					ImGui::Spacing();
					ImGui::Checkbox(T("Ir directo al juego la próxima vez (sin lanzador)"), &s.skip_launcher);
					ImGui::TextDisabled("%s", T("Para volver al lanzador: borra saltar_lanzador en settings.ini."));
					ImGui::EndTabItem();
				}
				ImGui::EndTabBar();
			}
			ImGui::Separator();
			if (ImGui::Button(T("GUARDAR Y VOLVER"), ImVec2(260.0f, 44.0f)) || ImGui::IsKeyPressed(ImGuiKey_Escape) ||
			    ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight)) {
				SaveSettings(rt.ini_path, s);
				options = false;
			}
			ImGui::End();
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
	if (bg != nullptr) SDL_DestroyTexture(bg);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	*settings = s;
	SaveSettings(rt.ini_path, s);
	return play;
}

// ---------------------------------------------------------------------------------------------------------------------
// The in-game menu (F1, or L3 + R3 on a pad)
// ---------------------------------------------------------------------------------------------------------------------

namespace {

std::mutex            g_mutex;
Runtime               g_rt;
Settings              g_settings;
std::atomic<bool>     g_open {false};
std::atomic<uint64_t> g_revision {1};
int                   g_tab = 0, g_row = 0;
bool                  g_l3 = false, g_r3 = false;
bool                  g_quit_armed = false;
std::string           g_flash;

void Touch() {
	g_revision.fetch_add(1, std::memory_order_relaxed);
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
	back.action = [] { g_open.store(false); };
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

void Apply(Nav nav) {
	std::vector<Tab> tabs = InGameTabs();
	const int        nt   = static_cast<int>(tabs.size());
	g_tab                 = std::clamp(g_tab, 0, nt - 1);
	auto& rows            = tabs[g_tab].rows;
	const int nr          = static_cast<int>(rows.size());
	g_row                 = std::clamp(g_row, 0, std::max(0, nr - 1));
	if (nav != Nav::Accept) g_quit_armed = false;
	switch (nav) {
		case Nav::Up: g_row = (g_row + nr - 1) % std::max(1, nr); break;
		case Nav::Down: g_row = (g_row + 1) % std::max(1, nr); break;
		case Nav::TabPrev: g_tab = (g_tab + nt - 1) % nt; g_row = 0; break;
		case Nav::TabNext: g_tab = (g_tab + 1) % nt; g_row = 0; break;
		case Nav::Left:
		case Nav::Right:
			if (nr > 0 && !rows[g_row].items.empty()) {
				Step(rows[g_row], nav == Nav::Left ? -1 : 1);
				SaveSettings(g_rt.ini_path, g_settings);
				g_flash = T("Guardado. Se aplica al reiniciar el juego.");
			}
			break;
		case Nav::Accept:
			if (nr > 0 && rows[g_row].action) rows[g_row].action();
			else if (nr > 0) Step(rows[g_row], 1), SaveSettings(g_rt.ini_path, g_settings), g_flash = T("Guardado. Se aplica al reiniciar el juego.");
			break;
		case Nav::Close: g_open.store(false); break;
		default: break;
	}
}

bool OnEvent(const SDL_Event& e) {
	std::scoped_lock lock(g_mutex);
	Nav              nav = Nav::None;
	if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_F1) {
		if (!e.key.repeat) {
			g_open.store(!g_open.load());
			g_quit_armed = false;
			g_flash.clear();
			Touch();
		}
		return true;
	}
	if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e.type == SDL_EVENT_GAMEPAD_BUTTON_UP) {
		const bool down = e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
		if (e.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_STICK) g_l3 = down;
		if (e.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_STICK) g_r3 = down;
		if (down && g_l3 && g_r3) {
			g_open.store(!g_open.load());
			g_l3 = g_r3 = false;
			Touch();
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

bool Visible() {
	return g_open.load(std::memory_order_relaxed);
}

uint64_t Revision() {
	return g_revision.load(std::memory_order_relaxed);
}

void Draw(float width, float height, bool precompile_panel) {
	if (precompile_panel) Precompile::DrawPanel(width, height);
	if (!g_open.load()) return;
	std::scoped_lock lock(g_mutex);
	const float      scale = std::max(1.0f, height / 1080.0f) * 1.35f;
	ImDrawList*      dl    = ImGui::GetBackgroundDrawList();
	dl->AddRectFilled(ImVec2(0, 0), ImVec2(width, height), Style::Col(Style::kBlack, 0.70f));
	Style::DrawClaws(dl, ImVec2(width * 0.70f, height * 0.08f), ImVec2(0.42f, 1.0f), height * 0.70f, width * 0.04f, width * 0.004f,
	                 Style::Col(Style::kAmber, 0.12f));

	std::vector<Tab> tabs = InGameTabs();
	g_tab                 = std::clamp(g_tab, 0, static_cast<int>(tabs.size()) - 1);
	auto& rows            = tabs[g_tab].rows;
	g_row                 = std::clamp(g_row, 0, std::max(0, static_cast<int>(rows.size()) - 1));

	const ImVec2 pos(width * 0.12f, height * 0.12f), size(width * 0.76f, height * 0.76f);
	ImGui::SetNextWindowPos(pos);
	ImGui::SetNextWindowSize(size);
	ImGui::PushStyleColor(ImGuiCol_WindowBg, Style::kPanel);
	ImGui::PushStyleColor(ImGuiCol_Border, Style::kAmberDim);
	ImGui::Begin("##wv-f1", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
	ImGui::SetWindowFontScale(scale);
	ImGui::TextColored(Style::kAmber, "%s", Style::kTitle);
	ImGui::SameLine();
	ImGui::TextColored(Style::kTextDim, "  %s", T("OPCIONES"));
	ImDrawList* wdl = ImGui::GetWindowDrawList();
	ImVec2      c   = ImGui::GetCursorScreenPos();
	wdl->AddRectFilled(c, ImVec2(c.x + size.x * 0.25f, c.y + 3.0f), Style::Col(Style::kRed));
	ImGui::Dummy(ImVec2(1, 8));
	// Tabs
	for (int i = 0; i < static_cast<int>(tabs.size()); i++) {
		if (i > 0) ImGui::SameLine();
		ImGui::TextColored(i == g_tab ? Style::kAmber : Style::kTextDim, i == g_tab ? "[ %s ]" : "  %s  ", tabs[i].name);
	}
	ImGui::Separator();
	ImGui::Spacing();
	const float label_x = ImGui::GetCursorPosX();
	const float value_x = label_x + size.x * 0.45f;
	for (int i = 0; i < static_cast<int>(rows.size()); i++) {
		const Row&  r   = rows[i];
		const bool  sel = i == g_row;
		const ImVec4 col = !r.enabled ? Style::kDisabled : (sel ? Style::kAmber : Style::kText);
		if (sel) {
			const ImVec2 p = ImGui::GetCursorScreenPos();
			wdl->AddRectFilled(ImVec2(p.x - 8.0f, p.y - 2.0f), ImVec2(p.x + size.x * 0.92f, p.y + ImGui::GetTextLineHeight() + 2.0f),
			                   Style::Col(Style::kAmberDim, 0.25f));
			wdl->AddRectFilled(ImVec2(p.x - 8.0f, p.y - 2.0f), ImVec2(p.x - 4.0f, p.y + ImGui::GetTextLineHeight() + 2.0f), Style::Col(Style::kRed));
		}
		ImGui::TextColored(col, "%s", r.label);
		if (!r.items.empty()) {
			ImGui::SameLine(value_x);
			ImGui::TextColored(col, "<  %s  >", r.items[IndexOf(r)].label.c_str());
		}
	}
	ImGui::Spacing();
	ImGui::Separator();
	if (!rows.empty() && rows[g_row].tip[0] != '\0') {
		ImGui::PushTextWrapPos(size.x * 0.95f);
		ImGui::TextColored(Style::kTextDim, "%s", rows[g_row].tip);
		ImGui::PopTextWrapPos();
	}
	if (!g_flash.empty()) ImGui::TextColored(Style::kAmber, "%s", g_flash.c_str());
	ImGui::SetCursorPosY(size.y - ImGui::GetTextLineHeightWithSpacing() * 1.6f);
	ImGui::TextColored(Style::kTextDim, "%s", T("Flechas / cruceta: moverse y cambiar   Q E / L1 R1: pestañas   Intro / X: aceptar   Esc / Círculo / F1: volver"));
	ImGui::End();
	ImGui::PopStyleColor(2);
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
