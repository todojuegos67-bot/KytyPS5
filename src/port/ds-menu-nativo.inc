// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (menu-nativo) KYTY_MENU_NATIVO=1: the port's options panel shown over the game's OWN pause / options menu, in the look of
// the game (Cinzel titles, the brass rules and the dark plate of the remake's menus), driven by the pad or the keyboard.
// Included once by ds-menu.cpp, inside its anonymous namespace, after ApplyLive / NeedsRestartLive / SaveChanged.
//
// Why a panel and not new entries in the game's list [Ghidra, eboot 01.007.000]: the game's Options list is data
// (UIBehaviorSettingsItemConfig objects of its .cgpr UI scripts, parsed by FUN_00fa4a00 with hashed property ids), and
// each item is bound to a setting the game code knows (CBEUISetting_bool / CIEUISetting_int / CFEUISetting_float). New
// items would need new UI data in the game's packages (not in the eboot, not shipped with the port) AND new code-side
// bindings: a patch of the game. The panel reads the game's state, never changes its code.
//
// When the game's menu is open [Ghidra]: UIManager* = q[eboot+0x329b050] (the argument of every UIManager call, e.g.
// FUN_00debde0 -> PrintSceneState FUN_00de5030); bool UIManager::HasOpenMenus() const = FUN_00de2750 returns the byte at
// +0x848 (read under the lock at +0x838). Read here with NativeGuardedRead every 250 ms; null / unreadable = closed.
// (menu-nativo2) The scene on top [Ghidra, PrintSceneState FUN_00de5030, "Active Menu Stack Scenes (Top First)"]: the
// active menu stack is the vector [mgr+0x1260, mgr+0x1268) of 0x18-byte entries, top = the last; entry+0 points to the
// scene, whose name is the C string at scene+4 (printed "%s (Priority: %d)" from a copy of its first 0x14 bytes). The
// names are UI data (.cgpr), not eboot strings (only the front end's FE_MainMenu_Settings / FE_NewProfileSettings are):
// the pause menu's Options scene is taken as the top scene whose name has "setting" / "option" (any case), or exactly
// KYTY_MENU_NATIVO_ESCENA. Every change of the top scene is logged, to confirm the name with one play.
// With that scene on top our section is drawn beside the game's list WITHOUT taking input (the game's menu keeps the pad);
// L3 / F4 gives it the focus (then the game gets no input), Circle / Esc gives the focus back to the game's list.
//
// Game settings changed live [Ghidra, registrations FUN_00944dc0 / 0095c140 / 00920080 / 0094c570:
// FUN_00450a20(convar, name, *(0x26d22f0) + off)]: the render-config object q[eboot+0x26d22f0] (as rtx1-convars.h, whose
// Plausible() check is reused), bool slots r_enableSpotShadows +0xf0, r_contactShadowsEnabled +0x91, fog_enable +0x8e0,
// r_bloomEnable +0xa50, r_vignetteEnable +0xa70. A value chosen here is written again whenever the game puts its own back
// (an area load), and kept in settings.ini (ajustes_juego, the launcher's "Ajustes del juego") for the next start.
// Every row chosen is saved in settings.ini at APLICAR (the launcher's keys, "[menu-nativo] guardado en settings.ini:")
// and the rows come up at the next start with settings.ini's values (S's saved-profile values set to them).

namespace MenuNativo {

constexpr uint64_t kEboot        = 0x900000000ull;
constexpr uint64_t kUiManagerPtr = kEboot + 0x329b050ull; // [G] the UIManager singleton
constexpr uint32_t kHasOpenMenus = 0x848;                 // [G] FUN_00de2750
constexpr uint32_t kStackBegin   = 0x1260, kStackEnd = 0x1268, kStackEntry = 0x18, kSceneName = 4; // [G] FUN_00de5030

bool Enabled() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MENU_NATIVO");
		const bool  e = v != nullptr && std::strcmp(v, "panel") == 0; // (menu-nativo-ui: =1 is the native entries now)
		if (e) {
			std::printf("[menu-nativo] activo: panel del port sobre el menu del juego (F4 / L3 con el menu del juego abierto)\n");
			std::fflush(stdout);
		}
		return e;
	}();
	return on;
}

std::atomic<bool> g_game_menu {false}; // UIManager::HasOpenMenus
std::atomic<bool> g_shown {false};     // the panel has the focus
std::atomic<int>  g_widget_sync {0};   // (modo-grafico) pending tries of WidgetSync (the Options page just opened)
std::atomic<bool> g_options {false};   // (menu-nativo2) the game's Options scene is on top of its menu stack
std::string       g_top_name;          // (Tick's thread only)
std::mutex        g_in_mutex;
std::deque<int>   g_in; // 1 up, 2 down, 3 left, 4 right, 5 accept, 6 close
int               g_row = 0;
std::string       g_note;

bool Shown() { return Enabled() && g_shown.load(std::memory_order_relaxed); }
bool Visible() { return Enabled() && (g_shown.load(std::memory_order_relaxed) || g_options.load(std::memory_order_relaxed)); }

bool IsOptionsName(const std::string& name) {
	static const std::string forced = [] {
		const char* v = std::getenv("KYTY_MENU_NATIVO_ESCENA");
		return std::string(v != nullptr ? v : "");
	}();
	if (!forced.empty()) return name == forced;
	std::string l = name;
	for (auto& c: l) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return l.find("setting") != std::string::npos || l.find("option") != std::string::npos;
}

// The top scene's name ("" when the stack is empty or unreadable), and the stack depth.
std::string TopScene(uint64_t mgr, int* depth, uint64_t* scene_out) {
	*depth = 0, *scene_out = 0;
	uint64_t b = 0, e = 0, scene = 0;
	if (!Libs::LibKernel::Memory::NativeGuardedRead(&b, reinterpret_cast<const void*>(mgr + kStackBegin), 8) ||
	    !Libs::LibKernel::Memory::NativeGuardedRead(&e, reinterpret_cast<const void*>(mgr + kStackEnd), 8) || e <= b ||
	    (e - b) % kStackEntry != 0 || (e - b) / kStackEntry > 64)
		return {};
	*depth = static_cast<int>((e - b) / kStackEntry);
	if (!Libs::LibKernel::Memory::NativeGuardedRead(&scene, reinterpret_cast<const void*>(e - kStackEntry), 8) || scene < 0x10000) return {};
	*scene_out = scene;
	char raw[64] {};
	if (!Libs::LibKernel::Memory::NativeGuardedRead(raw, reinterpret_cast<const void*>(scene + kSceneName), sizeof(raw) - 1)) return {};
	std::string name;
	for (char c: raw) {
		if (c == '\0') break;
		if (static_cast<unsigned char>(c) < 0x20 || static_cast<unsigned char>(c) > 0x7e) return "?";
		name += c;
	}
	return name;
}

void Show(bool on) {
	if (g_shown.exchange(on) == on) return;
	if (!g_open.load()) PortLive::menu_open.store(on, std::memory_order_relaxed); // (F1's SetOpen owns it when F1 is open)
	{
		std::scoped_lock lock(g_in_mutex);
		g_in.clear();
	}
	g_note.clear();
	std::printf("[menu-nativo] panel %s\n", on ? "abierto" : "cerrado");
	std::fflush(stdout);
	Bump();
}

// ---- The game's bool convars (live) ----
struct GameBool {
	const char* label;
	const char* gs_id;   // the ajustes_juego entry
	uint32_t    off;     // slot in the render-config object
	int         on_level, off_level; // ajustes_juego levels for Si / No
	int         want = -1;           // -1: the game's own; 0 / 1: chosen here (written again when the game resets it)
	int         now  = -1;           // last value read from the game
};
GameBool g_bools[] = {
    {"Niebla volumétrica", "gs_fog", 0x8e0, 2, 1},
    {"Sombras de antorchas", "gs_spot", 0xf0, 2, 1},
    {"Sombras de contacto", "gs_contact", 0x91, 0, 1}, // (Si: the game's own distance, level 0)
    {"Bloom (resplandor)", "gs_bloom", 0xa50, 2, 1},
    {"Viñeta", "gs_vignette", 0xa70, 2, 1},
    // (menu-nativo-ui) [Ghidra] read every frame through cfg = [pass+0x68]: r_motionBlurEnable +0xa88 in PrepareMotionBlur
    // (FUN_009e71c0 / FUN_009e7b80), r_exposureEyeAdaptEnable +0xb00 in FUN_009e5570, r_dofEnable +0xc08 in
    // FUN_00933d80; bloom +0xa50 in FUN_009ee9f0, vignette +0xa70 in FUN_009e6520 (registrations FUN_00450a20).
    {"Desenfoque de movimiento", "gs_mblur", 0xa88, 2, 1},
    {"Adaptación de la vista", "gs_eyeadapt", 0xb00, 2, 1},
    {"Profundidad de campo", "gs_dof", 0xc08, 2, 1},
};
uint64_t g_config = 0;
bool     g_config_bad_said = false, g_write_fail_said = false;
uint64_t g_writes = 0;

void InitWants() {
	static bool done = false;
	if (done) return;
	done = true;
	// What settings.ini chose at launch is what the convar line already applied; only a change made here is enforced.
	for (auto& b: g_bools) b.want = -1;
}

bool WriteByte(uint64_t at, uint8_t v) {
	const bool native = Libs::LibKernel::Memory::NativeMemoryEnabled();
	const bool ok     = native ? Libs::LibKernel::Memory::NativeOffloadWrite(at, &v, 1) : Libs::LibKernel::Memory::TryWriteCpuBacking(at, &v, 1);
	if (ok) ++g_writes;
	else if (!g_write_fail_said) {
		g_write_fail_said = true;
		std::printf("[menu-nativo] no se pudo escribir en el objeto de ajustes del juego (0x%llx): se aplica al reiniciar\n",
		            static_cast<unsigned long long>(at));
		std::fflush(stdout);
	}
	return ok;
}

void TickConvars() {
	uint64_t cfg = 0;
	if (!Libs::LibKernel::Memory::NativeGuardedRead(&cfg, reinterpret_cast<const void*>(Libs::Graphics::FrameGen::Rtx1::Detail::ConfigPointer), 8) ||
	    cfg < 0x10000) {
		g_config = 0;
		return;
	}
	static std::array<uint8_t, 0xc10> block {}; // (Plausible checks the first 0xc00; r_dofEnable is at +0xc08)
	if (!Libs::LibKernel::Memory::NativeGuardedRead(block.data(), reinterpret_cast<const void*>(cfg), block.size()) ||
	    !Libs::Graphics::FrameGen::Rtx1::Detail::Plausible(block.data()) || block[0xa50] > 1 || block[0xa70] > 1) {
		if (!g_config_bad_said) {
			g_config_bad_said = true;
			std::printf("[menu-nativo] el objeto de ajustes del juego (0x%llx) no parece el esperado: ajustes del juego solo al reiniciar\n",
			            static_cast<unsigned long long>(cfg));
			std::fflush(stdout);
		}
		g_config = 0;
		return;
	}
	g_config = cfg;
	for (auto& b: g_bools) {
		b.now = block[b.off];
		if (b.want >= 0 && b.now != b.want && WriteByte(cfg + b.off, static_cast<uint8_t>(b.want))) {
			std::printf("[menu-nativo] %s = %s (+0x%x)\n", b.label, b.want ? "si" : "no", b.off);
			std::fflush(stdout);
			b.now = b.want;
		}
	}
}

void NativeTick(); // (menu-nativo-ui, below)
// Presented(): every 250 ms the game's menu state, every 500 ms the convars (only once the panel has been used).
void Tick() {
	NativeTick();
	if (!Enabled()) return;
	static auto next = std::chrono::steady_clock::now();
	static int  n    = 0;
	const auto  now  = std::chrono::steady_clock::now();
	if (now < next) return;
	next = now + std::chrono::milliseconds(250);
	uint64_t mgr = 0;
	uint8_t  open = 0;
	const bool ok = Libs::LibKernel::Memory::NativeGuardedRead(&mgr, reinterpret_cast<const void*>(kUiManagerPtr), 8) && mgr >= 0x10000 &&
	                Libs::LibKernel::Memory::NativeGuardedRead(&open, reinterpret_cast<const void*>(mgr + kHasOpenMenus), 1);
	const bool menu = ok && open == 1;
	int        depth = 0;
	uint64_t   scene = 0;
	const std::string top = ok ? TopScene(mgr, &depth, &scene) : std::string();
	if (top != g_top_name) {
		g_top_name = top;
		std::printf("[menu-nativo] escena superior del menu: '%s' (escena 0x%llx, pila %d)%s\n", top.c_str(),
		            static_cast<unsigned long long>(scene), depth, IsOptionsName(top) ? " = Opciones: seccion del port" : "");
		std::fflush(stdout);
	}
	const bool options = menu && !top.empty() && IsOptionsName(top);
	if (g_options.exchange(options) != options) {
		if (!options) Show(false); // (the game left Options: the focus goes back with it)
		if (options) g_widget_sync.store(8); // (modo-grafico) al abrir Opciones: los widgets a lo guardado (8 intentos de 250 ms)
		Bump();
	}
	if (g_game_menu.exchange(menu) != menu) {
		std::printf("[menu-nativo] menu del juego %s (UIManager 0x%llx +0x848 = %u)\n", menu ? "abierto" : "cerrado",
		            static_cast<unsigned long long>(mgr), static_cast<unsigned>(open));
		std::fflush(stdout);
		Bump();
	}
	InitWants();
	if ((++n & 1) == 0 || g_shown.load()) TickConvars();
}

// ---- Input (window thread): only while the game's menu or the panel is up ----
bool OnEvent(const SDL_Event& e) {
	if (!Enabled() || g_open.load()) return false;
	const bool shown = g_shown.load();
	const auto push  = [](int a) {
		std::scoped_lock lock(g_in_mutex);
		g_in.push_back(a);
		Bump();
	};
	if (e.type == SDL_KEYDOWN) {
		const auto k = e.key.keysym.sym;
		if (k == SDLK_F4) { // (teclas-f2) F4 (was F3, now the online list's); L3 on the pad
			if (e.key.repeat == 0 && (shown || g_options.load())) Show(!shown);
			return shown || g_options.load();
		}
		if (!shown) return false;
		if (k == SDLK_F1) { // F1: the port's full menu instead
			Show(false);
			return false;
		}
		switch (k) {
			case SDLK_UP: push(1); break;
			case SDLK_DOWN: push(2); break;
			case SDLK_LEFT: push(3); break;
			case SDLK_RIGHT: push(4); break;
			case SDLK_RETURN:
			case SDLK_SPACE: push(5); break;
			case SDLK_ESCAPE:
			case SDLK_BACKSPACE: push(6); break;
			default: break;
		}
		return true;
	}
	if (e.type == SDL_CONTROLLERBUTTONDOWN) {
		if (e.cbutton.button == SDL_CONTROLLER_BUTTON_LEFTSTICK && (shown || g_options.load())) {
			Show(!shown);
			return true;
		}
		if (!shown) return false;
		switch (e.cbutton.button) {
			case SDL_CONTROLLER_BUTTON_DPAD_UP: push(1); break;
			case SDL_CONTROLLER_BUTTON_DPAD_DOWN: push(2); break;
			case SDL_CONTROLLER_BUTTON_DPAD_LEFT: push(3); break;
			case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: push(4); break;
			case SDL_CONTROLLER_BUTTON_A: push(5); break;
			case SDL_CONTROLLER_BUTTON_B: push(6); break;
			default: break;
		}
		return true;
	}
	if (!shown) return false;
	switch (e.type) { // the game gets nothing else while the panel is shown
		case SDL_KEYUP:
		case SDL_TEXTINPUT:
		case SDL_CONTROLLERAXISMOTION:
		case SDL_MOUSEMOTION:
		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEWHEEL: return e.type != SDL_KEYUP;
		default: return false;
	}
}

// ---- The rows (present thread, on g_edit) ----
struct Opt {
	std::string id, label;
};
struct Row {
	std::string      label, tip;
	std::vector<Opt> opts;
	int              cur  = 0;
	int              kind = 0; // 0 resolution, 1 upscaler, 2 DLSS model, 3 sharpness, 4 frame generation, 5 multiplier, 6 fps cap, 7+ game bool
	bool             live = false;
};

std::string FgDe(const Settings& s); // (menu-22) abajo
std::vector<Row> BuildRows(const Settings& s) {
	std::vector<Row> rows;
	const auto       find = [](const std::vector<Opt>& o, const std::string& id) {
        for (size_t i = 0; i < o.size(); i++)
            if (o[i].id == id) return static_cast<int>(i);
        return 0;
	};
	{
		Row r {I18n::T("Resolución"), I18n::T("Se aplica al reiniciar el juego.")};
		std::vector<std::string> ids, labels;
		ResolutionChoices(s, &ids, &labels);
		for (size_t i = 0; i < ids.size(); i++) r.opts.push_back({ids[i], labels[i]});
		r.cur  = find(r.opts, s.fullscreen ? s.resolution : std::to_string(s.width) + "x" + std::to_string(s.height));
		r.kind = 0;
		rows.push_back(std::move(r));
	}
	{
		Row r {I18n::T("Reescalado"), I18n::T("DLSS, XeSS, FSR 3.1, FSR 4 y su calidad. Se aplica al reiniciar el juego.")};
		const int out_h = OutputHeight(s, g_rt.pc);
		for (int i = 0; i < kResModeCount; i++) {
			if (!g_rt.pc.nvidia && std::strcmp(kResModes[i].upscaler, "dlss") == 0) continue;
			if (std::strcmp(kResModes[i].upscaler, "fsr4") == 0 && out_h / kResModes[i].value < 359 && s.res != kResModes[i].id) continue;
			r.opts.push_back({kResModes[i].id, I18n::T(kResModes[i].label)});
		}
		r.cur  = find(r.opts, s.res);
		r.kind = 1;
		rows.push_back(std::move(r));
	}
	if (g_rt.pc.nvidia && s.res.rfind("dlss", 0) == 0) {
		Row r {I18n::T("Modelo DLSS"), I18n::T("auto, K = DLSS 4, L y M = DLSS 4.5. Al momento.")};
		for (int i = 0; i < kDlssPresetCount; i++) r.opts.push_back({kDlssPresets[i].id, I18n::T(kDlssPresets[i].label)});
		r.cur  = find(r.opts, s.dlss_preset);
		r.kind = 2;
		rows.push_back(std::move(r));
	}
	{
		Row r {I18n::T("Nitidez"), I18n::T("Nitidez del reescalado. Al momento (salvo pasar de o a auto).")};
		for (int i = 0; i < kSharpnessCount; i++) r.opts.push_back({kSharpness[i].id, I18n::T(kSharpness[i].label)});
		r.cur  = find(r.opts, s.sharpness);
		r.kind = 3;
		r.live = true;
		rows.push_back(std::move(r));
	}
	{
		Row r {I18n::T("Frame generation"), I18n::T("AMD: todas las gráficas. DLSS: NVIDIA RTX 40/50. Se aplica al reiniciar el juego.")};
		if (FixedFg(s) && !Ajuste::EnVivo()) r.opts.push_back({s.framegen, I18n::T("Fija (Modo Souls): AMD x2")});
		else
			for (const char* id: {"sin-fg", "clasico-60", "amd-x2", "amd-x3", "amd-x4", "amd-dinamico", "amd-30x2", "amd-40x2", "amd-45x2", "dlss-x2", "dlss-x3", "dlss-x4", "dlss-dinamico"}) // (modo-60)
				if (g_rt.pc.nvidia || std::strncmp(id, "dlss", 4) != 0) r.opts.push_back({id, I18n::T(FrameGenLabel(id))});
		r.cur  = find(r.opts, Ajuste::EnVivo() ? FgDe(s) : s.framegen); // (menu-22: un Modo Souls de FG fija, su ritmo)
		r.kind = 4;
		rows.push_back(std::move(r));
	}
	if (const int max_gen = FixedFg(g_rt.launched) || Ajuste::EnVivo() ? 0 : FixedDlssGenerated(g_rt.launched.framegen); max_gen > 1 && s.framegen == g_rt.launched.framegen) {
		Row r {I18n::T("Multiplicador FG"), I18n::T("Frames generados por cada frame real. Al momento.")};
		for (int g = 1; g <= max_gen; g++) r.opts.push_back({std::to_string(g), "x" + std::to_string(g + 1)});
		if (g_fg_live == 0) g_fg_live = max_gen;
		r.cur  = std::clamp(g_fg_live - 1, 0, max_gen - 1);
		r.kind = 5;
		r.live = true;
		rows.push_back(std::move(r));
	}
	{
		Row r {I18n::T("Límite de FPS"), I18n::T("Con G-Sync / FPS desbloqueados. Al momento.")};
		for (const char* v: {"0", "30", "40", "45", "60", "90", "120", "144"})
			r.opts.push_back({v, std::strcmp(v, "0") == 0 ? std::string(I18n::T("Auto")) : std::string(v)});
		r.cur  = find(r.opts, std::to_string(static_cast<int>(s.fps_cap)));
		r.kind = 6;
		r.live = true;
		rows.push_back(std::move(r));
	}
	for (size_t i = 0; i < std::size(g_bools); i++) {
		const auto& b = g_bools[i];
		Row r {I18n::T(b.label), I18n::T(g_config != 0 ? "Ajuste interno del juego. Al momento." : "Ajuste interno del juego. Se aplica al reiniciar.")};
		r.opts = {{"0", I18n::T("No")}, {"1", I18n::T("Sí")}};
		int v  = b.want >= 0 ? b.want : b.now;
		if (v < 0) { // not read yet: what settings.ini says
			const int lvl = GameSettingLevel(s, b.gs_id);
			v             = lvl == b.off_level ? 0 : 1;
		}
		r.cur  = v ? 1 : 0;
		r.kind = 7 + static_cast<int>(i);
		r.live = g_config != 0;
		rows.push_back(std::move(r));
	}
	return rows;
}

void Change(const Row& r, int dir) {
	if (r.opts.empty()) return;
	const int n   = static_cast<int>(r.opts.size());
	const int c   = (r.cur + dir + n) % n;
	const auto& id = r.opts[static_cast<size_t>(c)].id;
	Settings& s   = g_edit;
	switch (r.kind) {
		case 0:
			if (Ajuste::EnVivo()) SalirDeModo3D(&s); // (menu-22)
			if (s.fullscreen) s.resolution = id;
			else if (int w = 0, h = 0; std::sscanf(id.c_str(), "%dx%d", &w, &h) == 2) s.width = w, s.height = h;
			break;
		case 1: {
			const std::string was = s.res;
			s.res                 = id;
			Res3DChosen(&s, was, "menu del port"); // (modo-grafico 3d)
			break;
		}
		case 2:
			s.dlss_preset = id;
			Libs::Graphics::FrameGen::SetDlssPresetLive(id.c_str()); // (reescalado-vivo 3) al momento
			std::printf("[reescalado-vivo] Modelo DLSS %s (menu del port): al momento\n", id.c_str());
			std::fflush(stdout);
			break;
		case 3: s.sharpness = id; break;
		case 4:
			if (FixedFg(s)) {
				if (!Ajuste::EnVivo()) return;
				SalirDeFgFija(&s, id); // (menu-22)
				break;
			}
			s.framegen = id;
			break;
		case 5:
			g_fg_live             = std::atoi(id.c_str());
			PortLive::fg_generate = g_fg_live;
			return; // (session only, as F1's slider)
		case 6: s.fps_cap = static_cast<float>(std::atof(id.c_str())); break;
		default: {
			auto& b = g_bools[static_cast<size_t>(r.kind - 7)];
			b.want  = c;
			SetGameSettingLevel(&s, b.gs_id, c ? b.on_level : b.off_level);
			if (g_config != 0 && WriteByte(g_config + b.off, static_cast<uint8_t>(c))) b.now = c;
			std::printf("[menu-nativo] %s -> %s (%s)\n", b.label, c ? "si" : "no", g_config != 0 ? "en vivo" : "al reiniciar");
			std::fflush(stdout);
			break;
		}
	}
	ApplyLive(s);
	(void)Ajuste::Aplicar("panel del menu del juego"); // (menu-22)
	SaveChanged(true);
	Settings n2      = s;
	n2.game_settings = g_rt.launched.game_settings; // (the game's switches above are live)
	g_note           = NeedsRestartLive(g_rt.launched, n2) ? I18n::T("Guardado. Algunos cambios se aplican al reiniciar el juego.")
	                                                       : I18n::T("Guardado y aplicado.");
}

// ---- Drawing (present thread) ----
void Draw(float W, float H) {
	const float unit = std::max(std::min(W / 1920.0f, H / 1080.0f), 0.5f);
	const bool focus = g_shown.load();
	if (!focus && !g_options.load()) return;
	std::vector<Row> rows = BuildRows(g_edit);
	if (rows.empty()) return;
	if (focus) {
		std::deque<int> in;
		{
			std::scoped_lock lock(g_in_mutex);
			in.swap(g_in);
		}
		for (int a: in) {
			const int n = static_cast<int>(rows.size());
			g_row       = std::clamp(g_row, 0, n - 1);
			if (a == 1) g_row = (g_row + n - 1) % n;
			else if (a == 2) g_row = (g_row + 1) % n;
			else if (a == 3 || a == 4 || a == 5) {
				Change(rows[static_cast<size_t>(g_row)], a == 3 ? -1 : 1);
				rows = BuildRows(g_edit);
			} else if (a == 6) {
				Show(false);
				return;
			}
		}
		g_row = std::clamp(g_row, 0, static_cast<int>(rows.size()) - 1);
	}
	ImGui::GetIO().MouseDrawCursor = false;
	ImDrawList* dl = ImGui::GetForegroundDrawList();
	// (menu-nativo2) A section of the game's Options screen, on its right (the game's list stays on the left): the remake's
	// plate (black band, brass rules, Cinzel captions); dimmed while the game's list has the focus.
	const float pw = std::min(760.0f * unit, W * 0.42f), row_h = 46.0f * unit;
	const float ph = 150.0f * unit + row_h * static_cast<float>(rows.size()) + 90.0f * unit;
	const ImVec2 p0 {W - pw - 60.0f * unit, std::max(24.0f, (H - ph) * 0.5f)}, p1 {p0.x + pw, p0.y + ph};
	dl->AddRectFilled(p0, p1, focus ? IM_COL32(6, 6, 7, 232) : IM_COL32(6, 6, 7, 170));
	const ImU32 brass = ImGui::GetColorU32(kGold), brass0 = ImGui::GetColorU32(ImVec4 {0.87f, 0.77f, 0.55f, 0.0f});
	const auto  rule  = [&](float y) {
        dl->AddRectFilledMultiColor({p0.x, y}, {p0.x + pw * 0.5f, y + std::max(1.0f, unit)}, brass0, brass, brass, brass0);
        dl->AddRectFilledMultiColor({p0.x + pw * 0.5f, y}, {p1.x, y + std::max(1.0f, unit)}, brass, brass0, brass0, brass);
	};
	ImFont* title = PadMap::Cinzel();
	ImFont* body  = PadMap::Body();
	const char* tt  = I18n::T("OPCIONES DEL PORT");
	const float tsz = 34.0f * unit;
	const ImVec2 ts = title->CalcTextSizeA(tsz, FLT_MAX, 0.0f, tt);
	dl->AddText(title, tsz, {p0.x + (pw - ts.x) * 0.5f, p0.y + 34 * unit}, brass, tt);
	rule(p0.y + 100 * unit);
	float y = p0.y + 124 * unit;
	for (size_t i = 0; i < rows.size(); i++) {
		const Row& r   = rows[i];
		const bool sel = focus && static_cast<int>(i) == g_row;
		if (sel) {
			dl->AddRectFilledMultiColor({p0.x + 30 * unit, y}, {p1.x - 30 * unit, y + row_h - 6 * unit}, IM_COL32(120, 100, 60, 0),
			                            IM_COL32(120, 100, 60, 90), IM_COL32(120, 100, 60, 90), IM_COL32(120, 100, 60, 0));
		}
		const ImU32 col = sel ? IM_COL32(240, 228, 200, 255) : focus ? IM_COL32(190, 180, 160, 255) : IM_COL32(150, 142, 126, 220);
		dl->AddText(title, 22.0f * unit, {p0.x + 40 * unit, y + 10 * unit}, col, r.label.c_str());
		const std::string v  = r.opts.empty() ? std::string() : std::string(sel ? "<  " : "") + r.opts[static_cast<size_t>(r.cur)].label + (sel ? "  >" : "");
		const ImVec2      vs = body->CalcTextSizeA(21.0f * unit, FLT_MAX, 0.0f, v.c_str());
		dl->AddText(body, 21.0f * unit, {p1.x - 40 * unit - vs.x, y + 11 * unit}, sel ? brass : col, v.c_str());
		y += row_h;
	}
	rule(y + 8 * unit);
	const std::string tip = !focus ? std::string() : g_note.empty() ? rows[static_cast<size_t>(g_row)].tip : g_note;
	if (!tip.empty()) dl->AddText(body, 18.0f * unit, {p0.x + 40 * unit, y + 24 * unit}, IM_COL32(170, 160, 140, 255), tip.c_str());
	const char* keys = focus ? I18n::T("Arriba / Abajo: elegir  ·  Izq. / Der.: cambiar  ·  Círculo / Esc: volver a las opciones del juego")
	                         : I18n::T("L3 / F4: ajustar las opciones del port");
	dl->AddText(body, 18.0f * unit, {p0.x + 40 * unit, y + 54 * unit}, focus ? IM_COL32(130, 122, 105, 255) : brass, keys);
	if (focus) Bump(); // (the overlay is redrawn while the panel has the focus)
}

// ---- (menu-nativo-ui) KYTY_MENU_NATIVO=1: the rows as NATIVE entries of the game's Options > Display page ----
// local/menu-nativo-ui.h serves the game a uistartmenu.cgpr with our entries cloned from its own (FilmGrain / VisualMode)
// and ui.<lang>.ctxt with their texts; here the values the player picks are read from the game's settings object S
// (q[eboot+0x2f87a20]) and applied: saved to settings.ini, and live where the port already can.
bool Native() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MENU_NATIVO");
		return v != nullptr && std::strcmp(v, "1") == 0;
	}();
	return on;
}

struct NRow {
	const char*   id;
	const char*   es;      // caption (Spanish; English through I18n)
	const char*   tip;
	const Choice* choices; // null: on / off
	int           count;
	std::string Settings::*str = nullptr;
	bool Settings::*flag       = nullptr;
	int           live_bool    = -1; // g_bools index written live
	char          live         = 0;  // (menu-nativo-ui) 'c': render-config convars (CvApply), 'e': the emulator (EmuApply)
	int           last         = -1; // the value last seen in S (-1: not yet)
	int           pending      = -1; // a value chosen in the menu, applied at "Aplicar cambios"
	bool          absent       = false; // (reescalado-vivo 4) not in S at a read since S was found
};
// (pantalla 1) The player's request: "La Resolución 3D es el reescalado; lo que quiero es la RESOLUCIÓN DE PANTALLA".
// The 3D comes ONLY from Calidad del reescalado (the launcher's LauncherRenderHeight over the output); the row
// Resolución 3D and Calidad's "Personalizada" are gone. Resolución de pantalla = the launcher's "Resolución" (settings.ini
// resolution= / width x height, ResolutionChoices: the monitor's modes), the output the game, the swapchain and the
// presenter are made at (KYTY_OUTPUT_HEIGHT). Not live: the output size is put into the game's code at start
// (demonsSoulsRenderSize.cpp InstallOutputSize: SuperResolution::InitContext's 3840x2160 and the video settings' fixed
// pair, patterns found once) and the window / swapchain is made at it (window.cpp OutputDisplayMode). (menu-simple,
// 11-30, el usuario) The row is shown LOCKED at the one in use (a single choice) and changed in the launcher; the live
// output change (DemonsSoulsRenderSize::SetOutputSizeLive) is not used. Its choice is built at InstallNative.
std::vector<std::string> g_screen_ids, g_screen_labels;
std::vector<Choice>      g_screen_choices;
std::string              g_screen_pending; // (the resolution saved for the next start, "" none)
// (menu-nativo-ui) Calidad del reescalado: the upscaler's ratio (the launcher's presets), i.e. the 3D at the display's
// height over it, through the same live render size change (XeSS remakes its context when the render size changes,
// xess-sr.cpp; FSR 4 its depth target, fsr4-sr.cpp; DLSS takes the sizes every frame through Streamline).
// (pantalla 1) Calidad alone sets the 3D (no "Personalizada": a saved index 6 is clamped to the last choice).
const Choice kSrQuality[] = {{"1.0", "Nativa (AA)"}, {"1.3", "Ultra calidad"}, {"1.5", "Calidad"}, {"1.72", "Equilibrado"},
                             {"2.0", "Rendimiento"}, {"3.0", "Ultra rendimiento"}};
uint32_t SrDisplayHeight();
bool VivoTamano() { return Ajuste::EnVivo() && Loader::DemonsSoulsRenderSize::LiveSize(); } // (menu-22)
// (modo-grafico final, 09/12) With a graphics mode: 3D = the mode's height / the chosen quality's ratio (DLAA / native:
// the mode's), the upscaler always from it to the output (the chosen screen, 4K by DSR). DLSS: the nearest height
// NGX takes at that output (LauncherRenderHeight). No mode: `fallback`.
uint32_t ModeRender3D(const std::string& up, double ratio, uint32_t fallback);
uint32_t SrDisplayHeight() {
	// (menu-22) La altura de la que salen las calidades: la resolucion elegida, como en BuildLaunch (el juego puede componer
	// el HUD a la del escritorio, mas alta).
	if (VivoTamano()) return static_cast<uint32_t>(g_edit.render3d > 0 && Ps5Fixed3D(g_edit.ps5_mode) > 0 && !SoulsOwnResolution(g_edit.souls_mode)
	                                                   ? std::min(2160, g_edit.render3d) : OutputHeight(g_edit, g_rt.pc));
	// (pantalla-vivo) the game's frame after its upscaler when the launcher set it (and as the menu changed it live)
	if (const uint32_t g = Loader::DemonsSoulsRenderSize::GameOutputHeight(); g != 0) return g;
	const uint32_t d = Loader::DemonsSoulsRenderSize::g_lod_display_height.load();
	return d != 0 ? d : 2160u;
}
// (reescalado-vivo) Reescalador: live. Every upscaler is made ready at start (KYTY_UPSCALERS_LIVE, ds-settings.cpp; DLSS's
// Streamline on NVIDIA) and the game's PS5 Pro path is always installed: the change takes the new upscaler at the next
// upscale with a history reset (frame-gen.cpp SetUpscalerLive); "Sin reescalador" is the game's own TAA from its next
// render job (demonsSoulsSuperResolution.cpp SetGameUpscaler). Also saved in settings.ini for the next start.
const Choice kUpscalers[] = {{"dlss", "DLSS"}, {"fsr4", "FSR 4"}, {"fsr", "FSR 3.1"}, {"xess", "XeSS"}, {"nativo", "Sin reescalador"}};
// (overlay-vivo) Lo aplicado en el menu del juego (g_edit, tras APLICAR) para el overlay de metricas; nullptr sin menu nativo
// o antes del primer APLICAR (entonces manda lo del lanzador).
bool g_live_applied = false;
const Settings* LiveSettings() { return Native() && g_live_applied ? &g_edit : nullptr; }
int UpscalerKindOf(const std::string& family) {
	return family == "dlss" ? 1 : family == "xess" ? 2 : family == "fsr" ? 3 : family == "fsr4" ? 4 : 0;
}
std::string ResFamily(const std::string& res) {
	const std::string f = res.substr(0, res.find('-'));
	return f == "dlss" || f == "fsr4" || f == "fsr" || f == "xess" ? f : std::string("nativo");
}
uint32_t ModeRender3D(const std::string& up, double ratio, uint32_t fallback) {
	if (g_edit.render3d <= 0) return fallback;
	const int target = std::min(2160, g_edit.render3d);
	const int out    = static_cast<int>(SrDisplayHeight());
	const double r   = up.empty() || up == "nativo" || ratio < 1.0 ? 1.0 : ratio;
	// (modo-grafico final) 3D = modo / ratio; DLSS: la altura valida mas cercana a esta salida (logueado si cambia)
	const int want = static_cast<int>(std::lround(target / r / 2.0)) * 2;
	int       h    = want;
	if (up == "dlss" && out > 0 && h > 0) h = LauncherRenderHeight("dlss", static_cast<double>(out) / h, out, true);
	if (h != want) std::printf("[modo-ps5] 3D %d fuera del rango de DLSS a salida %d -> %d\n", want, out, h);
	return static_cast<uint32_t>(std::max(360, std::min(out > 0 ? out : 2160, h)));
}
// DLSS (Streamline) and a live 3D size: log 20261130-010116-240 (856x480 in no DLSS mode's range, 29-83 ms frames).
// (reescalado-vivo) Now live with DLSS too: Calidad del reescalado asks frame-gen.cpp for NGX's optimal render size of
// that quality's mode at its output (DlssLiveRenderSize), SetRenderHeightLive makes the game rebuild its targets at it,
// frame-gen.cpp sets DLSS's options once for the new size with a 2-frame history reset. The jitter DLSS gets is the
// game's NDC offset times the render size of that frame; the texture LOD bias follows g_lod_render_height.
bool DlssSession() { // (reescalado-vivo) the upscaler in use now (the menu can change it), not the one at start
	return Libs::Graphics::FrameGen::UpscalerKind() == 1 && Loader::DemonsSoulsSuperResolution::GameUpscalerOn();
}
// (reescalado-vivo 3) Frame generation en el menu del juego, como la lanza el lanzador (ds-settings.cpp BuildLaunch): la
// que se lanzo se apaga / enciende al momento (DLSS-G: modo eOff con sus recursos; FSR 3 FG: frameGenerationEnabled;
// frame-gen.cpp SetFrameGenUserOff) y su multiplicador DLSS x2..x4 al momento (PortLive::fg_generate, hasta lo lanzado);
// sin FG lanzada, encenderla queda para el proximo inicio (su swapchain y su contexto se crean al arrancar). Equipo
// modesto / Modo Souls (FixedFg): x2 fija, la fila sin mas opcion.
const Choice kFgFija[]  = {{"fija", "x2 (fija: Equipo modesto)"}};
const Choice kFgDlss[]  = {{"0", "Apagada"}, {"1", "DLSS x2"}, {"2", "DLSS x3"}, {"3", "DLSS x4"}};
const Choice kFgOnOff[] = {{"0", "Apagada"}, {"1", "Encendida"}};
// (reescalado-vivo 4) Sin FG lanzada: el tipo y modo para el proximo inicio (framegen= de settings.ini, las claves del lanzador).
// (menu-simple, 11-30, el usuario) Sin FG lanzada no se puede encender al momento (la swapchain de DLSS-G / el contexto de
// AMD se crean al arrancar): la fila se ve BLOQUEADA en "Apagada" (una sola opcion); se elige en el lanzador.
const Choice kFgNueva[] = {{"sin-fg", "Apagada"}};
// (modo-60) Lanzado con 60 FPS clasico (sin FG; vblank 60 desde el arranque): la fila lo muestra, fija (se cambia en el
// lanzador o en el menu F1, al reiniciar).
// (menu-22) Todas, al momento, se lanzara como se lanzara (Ajuste::Aplicar). Las de DLSS solo en NVIDIA.
const Choice kFgVivo[] = {{"sin-fg", "Apagada (FPS desbloqueados)"}, {"clasico-60", "60 FPS cl\xC3\xA1sico"}, {"amd-x2", "AMD x2"}, {"amd-x3", "AMD x3"},
                          {"amd-x4", "AMD x4"}, {"amd-dinamico", "AMD din\xC3\xA1mica (x2-x4)"}, {"amd-30x2", "AMD 30x2"}, {"amd-40x2", "AMD 40x2"},
                          {"amd-45x2", "AMD 45x2"}, {"dlss-x2", "DLSS x2"}, {"dlss-x3", "DLSS x3"}, {"dlss-x4", "DLSS x4"}, {"dlss-dinamico", "DLSS din\xC3\xA1mica (x2-x4)"}};
constexpr int kFgVivoAmd = 9; // (sin las de DLSS)
std::string FgDe(const Settings& s) { return FixedFg(s) ? "amd-" + std::to_string(FgFijaRitmo(s)) + "x2" : s.framegen.empty() ? std::string("sin-fg") : s.framegen; }
const Choice kFg60[] = {{"clasico-60", "60 FPS cl\xC3\xA1sico"}};
std::string FgLaunched() { // (lo que BuildLaunch lanzo de verdad)
	const Settings& l = g_rt.launched;
	if (FixedFg(l) || l.equipo_modesto) return "amd-x2";
	if (!g_rt.pc.nvidia && l.framegen.rfind("dlss", 0) == 0) return "sin-fg";
	return l.framegen.empty() ? std::string("sin-fg") : l.framegen;
}
bool FgFija() { return FixedFg(g_rt.launched) || g_rt.launched.equipo_modesto; }
// (boton-aplicar) [Ghidra] A real "press X" button cannot reach the port without a patch: the Options entries that are
// pressed (DisplayAdjust, HelpMenu, ColorblindOptions) are Selectables that emit "ItemSelected" and send, through their
// cgpr event list, a message to SettingsCP11 (FUN_0159d510: ShowDisplayAdjustments -> event 0x2796f29 -> FUN_000b4de0 opens
// the brightness scene; SaveProfile, Cache / Restore / CommitDisplaySettings) or to a Scene (PushScene / PushAsMessageBox).
// No message of any UI cgpr reaches SettingsItemConfig or a data source; S (all the port reads) is written only on
// ItemValue (FUN_00fa5e60) and ItemResetToDefault (FUN_00fa62b0), and the reset of a key that is not the game's own
// (FUN_00effe10, default branch) reports "unchanged" (no S write). So APLICAR stays a row moved left / right.
// (boton-aplicar 2) With the game patched (local/menu-aplicar.h, KYTY_MENU_NATIVO=1): APLICAR is a copy of DisplayAdjust
// whose message is kApplyMsg; the hook at SettingsCP11's handler FUN_0159d510 counts it (g_apply_presses) and NativeTick
// applies. If the hook is not in, the row above stays.
const Choice kAplicar[] = {{"0", "APLICAR"}, {"1", "APLICAR"}}; // (reescalado-vivo 7) cualquier movimiento = aplicar
int g_res_measure = 0; // frames left to time after a render size change (NativeTick)
std::chrono::steady_clock::time_point g_res_last {};
double g_res_worst = 0.0;
NRow g_nrows[] = {
    {"APLICAR", "< APLICAR CAMBIOS > (pulsa izquierda/derecha)", "Pulsa izquierda o derecha aquí: aplica de una vez los cambios de esta pestaña, en el orden del lanzador.", kAplicar, 2, nullptr, nullptr, -1, 'a'},
    // (modo-ps5) First after APLICAR, so the rows applied after it (the player's own changes) win: then Personalizado.
    {"MODOPS5", "Modo gráfico", "Extremo y PS5 Calidad: 4K. Ultra y Rendimiento: 1440p. Optimizado y bajos recursos: tu resolución. Con APLICAR CAMBIOS.", kPs5Modes, kPs5ModeCount, &Settings::ps5_mode, nullptr, -1, 'v'},
    {"PANTALLA", "Resolución de pantalla", "Resolución de salida en uso. Se cambia en el lanzador del juego (aquí solo se ve).", nullptr, 0, nullptr, nullptr, -1, 's'},
    {"REESCALADOR", "Reescalador", "DLSS (NVIDIA RTX), FSR 4, FSR 3.1, XeSS o sin reescalador (TAA del juego). Al momento. SOLO GPU: con el procesador al límite casi no sube FPS.", kUpscalers, 5, nullptr, nullptr, -1, 'u'},
    {"MODELODLSS", "Modelo DLSS", "auto, K = DLSS 4, L y M = DLSS 4.5 (solo con DLSS). Al momento. SOLO IMAGEN (GPU): no sube FPS.", kDlssPresets, kDlssPresetCount, &Settings::dlss_preset, nullptr, -1, 'p'},
    {"FRAMEGEN", "Frame generation", "Enciende o apaga la generación de fotogramas y su multiplicador, al momento. Si el juego arrancó sin ella, se elige en el lanzador.", kFgOnOff, 2, nullptr, nullptr, -1, 'g'},
    {"SRCALIDAD", "Calidad del reescalado", "Cuánto reescala DLSS, FSR o XeSS (la resolución 3D sobre la de pantalla). Al momento. SOLO GPU: con el procesador al límite casi no sube FPS.", kSrQuality, 6, nullptr, nullptr, -1, 'q'},
    {"TEXTURAS", "Texturas", "Tamaño de las texturas. Al momento (las de la zona se rehacen poco a poco). SOLO IMAGEN / memoria de vídeo: no sube FPS.", kTextureReduce, kTextureReduceCount, &Settings::texture_reduce, nullptr, -1, 'e'},
    {"SOMBRAS", "Sombras cercanas", "Cascadas cercanas del sol. Máximo: 6,5 y 20 m; Bajo: 4 y 12 m, sin focos ni ambiente; Muy bajo: casi sin sombras. Al momento.", kShadows, kShadowCount, &Settings::shadows, nullptr, -1, 'c'},
    {"SOMBRASLEJ", "Sombras lejanas", "Alcance de las sombras lejanas del sol. De serie y Alto 60/250 m, Extremo 160/700, Ultra 100/400, Medio 45/160, Bajo 35/100, Muy bajo 30/60.", kShadowFarLevels, kShadowFarLevelCount, &Settings::shadows_far, nullptr, -1, 'c'},
    {"DISTANCIA", "Distancia de dibujado cercana", "Detalle de los modelos (LOD): a menos nivel pasan antes a versiones simples. SUBE FPS si el procesador va justo. Al momento.", kQualities, kQualityCount, &Settings::quality, nullptr, -1, 'c'},
    {"DISTANCIALEJ", "Distancia de dibujado lejana", "Fundido de objetos lejanos. De serie y Alto 15 m, Extremo 60, Ultra 35, Medio 10, Bajo 6 (más FPS). Al momento. Manda sobre Desvanecimiento.", kFarLevels, kFarLevelCount, &Settings::draw_far, nullptr, -1, 'c'},
    {"DETALLE", "Detalle", "SUBE FPS. Al momento: cascadas de sombra, iluminación de entorno y relieve. El alcance de las sombras va en Sombras cercanas y lejanas.", kDetails, kDetailCount, &Settings::detail, nullptr, -1, 'c'},
    {"REFLEJOS", "Reflejos", "Reflejos del propio juego. Al momento. SOLO IMAGEN (GPU): no sube FPS si el procesador va al límite.", kReflections, kReflectionCount, &Settings::reflections, nullptr, -1, 'c'},
    {"IBL", "Iluminación IBL", "Resolución de la iluminación de entorno. Al momento. SOLO IMAGEN (GPU): no sube FPS si el procesador va al límite.", kIbl, kIblCount, &Settings::ibl, nullptr, -1, 'c'},
    {"TESELADO", "Teselado", "Relieve por teselado de suelos y muros. Al momento. SOLO IMAGEN (GPU): no sube FPS si el procesador va al límite.", kTess, kTessCount, &Settings::tess, nullptr, -1, 'c'},
    {"DESVANECER", "Desvanecimiento", "Distancia a la que se desvanecen los objetos. Al momento. SUBE FPS: más corta, menos objetos lejanos que dibujar.", kReflections, kReflectionCount, &Settings::object_fade, nullptr, -1, 'c'},
    {"FILTRADO16", "Filtrado x16", "Filtrado anisotrópico x16. Al momento. SOLO IMAGEN (GPU): no sube FPS.", nullptr, 0, nullptr, &Settings::af16, -1, 'e'},
    {"TEXNITIDAS", "Nitidez de texturas", "Texturas nítidas con reescalado. Al momento. SOLO IMAGEN (GPU): no sube FPS.", kTextureSharpness, kTextureSharpnessCount, &Settings::texture_sharpness, nullptr, -1, 'e'},
    {"NITIDEZAA", "Nitidez del AA", "Nitidez del antialiasing del juego. Al momento. SOLO IMAGEN: no cambia los FPS.", kAaSharp, kAaSharpCount, &Settings::aa_sharp, nullptr, -1, 'c'},
    {"DESENFOQUE", "Desenfoque de movimiento", "Desenfoque al mover la cámara. Al momento. SOLO IMAGEN (GPU): no sube FPS.", nullptr, 0, nullptr, &Settings::motion_blur, 5},
    {"BLOOM", "Bloom", "Resplandor alrededor de las luces. Al momento. SOLO IMAGEN (GPU): no sube FPS.", nullptr, 0, nullptr, &Settings::bloom, 3},
    {"PROFUNDIDAD", "Profundidad de campo", "Desenfoque de lo lejano en escenas. Al momento. SOLO IMAGEN (GPU): no sube FPS.", nullptr, 0, nullptr, &Settings::dof, 7},
    {"VINETA", "Viñeta", "Bordes oscuros de la imagen. Al momento. SOLO IMAGEN (GPU): no sube FPS.", nullptr, 0, nullptr, &Settings::vignette, 4},
    {"ADAPTACION", "Adaptación de la vista", "La exposición se adapta a la luz. Al momento. SOLO IMAGEN (GPU): no sube FPS.", nullptr, 0, nullptr, &Settings::eye_adapt, 6},
};

// ---- (menu-nativo-ui) The game's own render settings behind Sombras, Detalle, Reflejos, Desvanecimiento, Nitidez del AA,
// Distancia, Iluminación IBL and Teselado, written live in the render-config object q[eboot+0x26d22f0] with the values
// ds-settings.cpp's BuildLaunch puts on the convar line (same order: reflections / fade / AA, then Detalle, then Sombras,
// then IBL / tessellation). Slots [Ghidra: registrations FUN_009260b0 (float), FUN_00431500 (int), FUN_00450a20 (bool),
// FUN_00958700 (enum; EIBLResolution table FUN_00950960: Full 0, HalfX 1, HalfY 2, HalfXY 3), in FUN_00944dc0 /
// FUN_0095c140 / FUN_00920080 / FUN_0094c570 / FUN_00973c70; readers through cfg = [pass+0x68], e.g.
// r_forceViewportHeightForPixelSizeCalc in FUN_00a11940, r_tessellationFadeOutStart in FUN_00a2a8a0].
// (boton-aplicar) [Ghidra, every read of [pass+0x68]+off in the eboot] Read per render pass, so live: +0xa00 cascades
// (FUN_00a13e60 at 0xa13fe2 skips the pass whose index >= it; FUN_00a54c10 at 0xa54c41 sets that many cascade cameras),
// +0xec sunShadowLightDistance (FUN_009e21d0 at 0x9e22e2), +0x91 contact (FUN_009dffe0), +0xf0 spot (0xa0b2e9, 0xa0c1ed,
// 0xa10e46), +0x10c ambient (0x9cf314, 0x9d15af), +0x76c IBL (0x9d2ba9..), +0xc54 LOD height (FUN_00a11940 at 0xa11aae),
// +0xc6c fade (FUN_00a1f600 at 0xa1f6c5), +0x968/+0x994/+0x998 tessellation (FUN_00a2a8a0). +0xd8 sunShadowMaxDistance and
// +0xdc..+0xe8 the cascade distances: no reader through [pass+0x68] nor through q[eboot+0x26d22f0] (553 uses), nor
// indexed: not proven live, so the menu says "al cargar otra zona o al reiniciar" for the range in metres.
// (sombras-lejanas) They ARE read every frame, through the view: FUN_009e15c0 (from FUN_00ab1acb at 0xab1c80) reads
// [param_2+0x68]+0xd8 and +0xdc..+0xe8 for the 4 cascade ends (ds-settings.cpp SunCascades); the fixed line below now holds
// the game's own values (render-config init FUN_00944bc0: 250 / 2.6 / 8 / 24 / 100 / 900).
// Nothing is written until one of these rows changes in the game's menu; then the whole set is kept (written again
// when the game puts its own values back at an area load).
struct Cv {
	const char* name;
	uint16_t    off;
	char        type; // f float, i int, b bool
};
constexpr Cv kCvs[] = {
    {"r_virtualGeometryNumShadowCascades", 0xa00, 'i'}, {"sunShadowMaxDistance", 0xd8, 'f'},
    {"sunShadowCascadeDistance0", 0xdc, 'f'},           {"sunShadowCascadeDistance1", 0xe0, 'f'},
    {"sunShadowCascadeDistance2", 0xe4, 'f'},           {"sunShadowCascadeDistance3", 0xe8, 'f'},
    {"sunShadowLightDistance", 0xec, 'f'},              {"r_contactShadowsEnabled", 0x91, 'b'},
    {"r_fadeOutInstanceOverDistance", 0xc6c, 'f'},      {"r_ssrEnableOverrides", 0x798, 'b'},
    {"r_ssrMaxIterations", 0x79c, 'i'},                 {"r_ssrCutoffDistance", 0x7a0, 'f'},
    {"r_ssrMaxRayLength", 0x7a4, 'f'},                  {"r_iblResolution", 0x76c, 'i'},
    {"r_tessellationDensity", 0x988, 'f'},              {"r_tessellationSmallestEdgeLength", 0x990, 'f'},
    {"r_tessellationFadeOutStart", 0x994, 'f'},         {"r_tessellationFadeOutRange", 0x998, 'f'},
    {"r_enableAmbientShadowing", 0x10c, 'b'},           {"r_enableSpotShadows", 0xf0, 'b'},
    {"r_forceViewportHeightForPixelSizeCalc", 0xc54, 'i'}, {"r_aaSharpenStrengthStatic", 0xab0, 'f'},
    {"r_aaSharpenStrengthMotion", 0xab4, 'f'},          {"r_aaHistorySharpeningStrength", 0xac8, 'f'},
    {"r_tessellationEnable", 0x968, 'b'},               {"r_tessellationDisplacementScale", 0x978, 'f'},
};
constexpr uint32_t kCvBlock = 0xc80; // (r_fadeOutInstanceOverDistance +0xc6c is the last)

// (pantalla 1, "bajo las sombras, las vuelvo a poner arriba, desaparecen y nunca más regresan") Log 20261130-060315-726:
// Muy bajo wrote cascades 0, sunShadow* 5 (+0xd8..+0xe8), contact / ambient off; Máximo ("las del juego") puts nothing
// of its own, so only what the old fixed line had came back (cascades 2, 250 / 40 / 250): sunShadowCascadeDistance2 / 3
// stayed at 5, and that line was not even the game's (the first APLICAR of the session already wrote
// sunShadowCascadeDistance0=40 / 1=250 and r_forceViewportHeightForPixelSizeCalc=-1 over different values).
// [Ghidra] Each convar's registration gives its range, not a default: FUN_00431500(0x2f2dfb8, "r_virtualGeometry
// NumShadowCascades", cfg+0xa00, min 0, max 4) in FUN_0095c140; FUN_009260b0(0x2f1d380..0x2f1d880, "sunShadowMax /
// CascadeDistance0..3 / LightDistance", cfg+0xd8..+0xec, min 0, max 0x447a0000 = 1000.0) in FUN_00944dc0; the values are
// the render-config object's (renderconfig_ps5_*.txt sets only cascades=2, IBL and tessellation). The cascades are read
// every frame (FUN_00a54c10: [pass+0x68]+0xa00, "uVar5 + 2" cascade cameras), so 0 -> 2 is taken at once (inside 0..4).
// So the game's own values are READ: every slot of kCvs once, at the first read of the render-config object (before the
// port writes anything; CvApply waits for it). A slot the launch line did not set (CvLayers of the launched settings)
// holds the game's own value; one it set takes the fixed line below (else the value at start, logged). That base is
// under EVERY level, so each level writes every convar any level touches: going up or down ends in exactly the state of
// the levels chosen, whatever the one before.
std::array<uint8_t, kCvBlock> g_boot {};
bool                          g_boot_ok = false;

std::string SlotText(const Cv& c, const uint8_t* block) {
	if (c.type == 'b') return block[c.off] != 0 ? "true" : "false";
	if (c.type == 'i') {
		int32_t v = 0;
		std::memcpy(&v, block + c.off, 4);
		return std::to_string(v);
	}
	float f = 0.0f;
	std::memcpy(&f, block + c.off, 4);
	char b[32];
	std::snprintf(b, sizeof(b), "%.9g", static_cast<double>(f));
	return b;
}

void CvAddLine(std::map<std::string, std::string>* t, const std::string& line) { // "a=1;b=2"
	size_t at = 0;
	while (at < line.size()) {
		const size_t end = std::min(line.find(';', at), line.size());
		const auto   kv  = line.substr(at, end - at);
		if (const auto eq = kv.find('='); eq != std::string::npos) (*t)[kv.substr(0, eq)] = kv.substr(eq + 1);
		at = end + 1;
	}
}

// What the levels of `s` put (the launcher's own table, ds-settings.cpp LevelConvarsMain / LevelConvarsExtra /
// GameSettingsConvars, in its order: what comes later wins).
std::map<std::string, std::string> CvLayers(const Settings& s) {
	std::map<std::string, std::string> t;
	CvAddLine(&t, LevelConvarsMain(s));
	CvAddLine(&t, LevelConvarsExtra(s, SrDisplayHeight() >= 2160));
	CvAddLine(&t, GameSettingsConvars(s));
	return t;
}

// Once, before any write of the port: the render-config object as the game (and the launch line) left it.
void TakeBootSnapshot() {
	if (g_boot_ok) return;
	uint64_t cfg = 0;
	if (!Libs::LibKernel::Memory::NativeGuardedRead(&cfg, reinterpret_cast<const void*>(Libs::Graphics::FrameGen::Rtx1::Detail::ConfigPointer), 8) ||
	    cfg < 0x10000 || !Libs::LibKernel::Memory::NativeGuardedRead(g_boot.data(), reinterpret_cast<const void*>(cfg), g_boot.size()) ||
	    !Libs::Graphics::FrameGen::Rtx1::Detail::Plausible(g_boot.data()))
		return;
	g_boot_ok         = true;
	const auto launch = CvLayers(g_rt.launched);
	std::string own, set;
	for (const auto& c: kCvs) (launch.count(c.name) != 0 ? set : own) += std::string(" ") + c.name + "=" + SlotText(c, g_boot.data());
	std::printf("[menu-nativo] valores del juego leidos al arrancar (objeto 0x%llx, antes de escribir nada): de fabrica:%s | puestos por el "
	            "lanzador:%s\n",
	            static_cast<unsigned long long>(cfg), own.empty() ? " -" : own.c_str(), set.empty() ? " -" : set.c_str());
	std::fflush(stdout);
}

std::map<std::string, std::string> CvTargets(const Settings& s) {
	std::map<std::string, std::string> t;
	// The fixed values for a slot the launch line set (the game's own value is then not readable): the release's
	// "de serie" levels (ds-settings.cpp kGameSettings notes).
	std::map<std::string, std::string> fixed;
	CvAddLine(&fixed, "r_ssrEnableOverrides=false;r_fadeOutInstanceOverDistance=15;r_aaSharpenStrengthStatic=2.5;r_aaSharpenStrengthMotion=2.5;"
	                  "r_aaHistorySharpeningStrength=0.8;r_virtualGeometryNumShadowCascades=2;sunShadowMaxDistance=250;sunShadowCascadeDistance0=2.6;"
	                  "sunShadowCascadeDistance1=8;sunShadowCascadeDistance2=24;sunShadowCascadeDistance3=100;sunShadowLightDistance=900;"
	                  "r_contactShadowsEnabled=true;r_enableAmbientShadowing=true;r_forceViewportHeightForPixelSizeCalc=-1;"
	                  "r_enableSpotShadows=true;r_tessellationEnable=true;r_tessellationDisplacementScale=1.0");
	static std::set<std::string> told;
	if (g_boot_ok) {
		const auto launch = CvLayers(g_rt.launched);
		for (const auto& c: kCvs) {
			if (launch.count(c.name) == 0) {
				t[c.name] = SlotText(c, g_boot.data()); // (the game's own)
			} else if (const auto f = fixed.find(c.name); f != fixed.end()) {
				t[c.name] = f->second;
			} else {
				t[c.name] = SlotText(c, g_boot.data()); // (no value of the game known: the one at start)
				if (told.insert(c.name).second) {
					std::printf("[menu-nativo] %s: el lanzador lo puso al arrancar y no hay valor de fabrica conocido; base = el del arranque (%s)\n",
					            c.name, t[c.name].c_str());
					std::fflush(stdout);
				}
			}
		}
	} else {
		t = fixed;
	}
	for (const auto& [k, v]: CvLayers(s)) t[k] = v;
	// (the slot is the enum: EIBLResolution Full 0, HalfResX 1, HalfResY 2, HalfResXAndY 3 [Ghidra FUN_00950960]; a base
	// read from the slot is already its number)
	if (auto it = t.find("r_iblResolution"); it != t.end() && !it->second.empty() && (it->second[0] < '0' || it->second[0] > '9'))
		it->second = it->second == "Full" ? "0" : it->second == "HalfResY" ? "2" : it->second == "HalfResXAndY" ? "3" : "1";
	return t;
}

bool g_cv_active = false; // a convar row changed in the game's menu this session
bool g_cv_dirty  = false; // a convar row changed since the last CvApply (for its log line)

// [Ghidra] The game's own convar setters, as its console / renderconfig_*.txt lines run them. Each convar is a static
// object registered in FUN_00944dc0 / 0095c140 / 00920080 / 0094c570 / 00973c70 (ctor(obj, name, cfg + off, ...)):
// bool FUN_00450a20 (vtable 0x2580720), int FUN_00431500 (0x2581d58), float FUN_009260b0 (0x2571778), enum
// FUN_00958700 (0x25b1848, r_iblResolution). FUN_0000c360 (called by every ctor, args rdi obj, rsi name, rdx cfg+off,
// disassembly at 0x454a95) stores the value's address at obj+0x60: the convar's value IS the render-config slot.
// The setters (the vtable's "add" slots FUN_0000bcd0 / 000b64c0 / 0000c150 / 0094ffd0 end in them):
//   bool  FUN_0000bd30(obj, u8* value, u8* want):    clamp (+0x6a/+0x69/+0x6b), *value = want, then under the lock
//         +0xe0 every change callback of the list [+0x70, +0x78) (0x40-byte entries) with (owner, obj, value, &want, &old);
//   int   FUN_000b6520(obj, i32*, i32*), float FUN_0000c1b0(obj, f32*, f32*), enum FUN_009502f0(obj, u32*, u32*): the same
//         with the range +0x6c..+0x74 (when +0x70 == 1), the lock +0xf0 and the callbacks [+0x80, +0x88).
// So calling them ON THE GAME THREAD (Loader::DemonsSoulsInventory::Post, its per-frame detour) is exactly what the game
// does for "+name value": the slot changes and the game's own reactions run. The readers then see the new value on
// their next frame (cfg = [pass+0x68]: FUN_00a11940, FUN_00a2a8a0, FUN_00933d80, FUN_009e8800, FUN_00a1f600,
// FUN_009dffe0, FUN_009f4330). Before a call the object is checked (vtable and obj+0x60 == cfg+off); if it is not what
// Ghidra shows, or the game thread is not running, the slot is written directly as before.
struct CvNative {
	const char* name;
	uint32_t    obj, vtable, setter;
};
constexpr CvNative kCvNative[] = {
    {"r_virtualGeometryNumShadowCascades", 0x2f2dfb8, 0x2581d58, 0xb6520},
    {"sunShadowMaxDistance", 0x2f1d380, 0x2571778, 0xc1b0},
    {"sunShadowCascadeDistance0", 0x2f1d480, 0x2571778, 0xc1b0},
    {"sunShadowCascadeDistance1", 0x2f1d580, 0x2571778, 0xc1b0},
    {"sunShadowCascadeDistance2", 0x2f1d680, 0x2571778, 0xc1b0},
    {"sunShadowCascadeDistance3", 0x2f1d780, 0x2571778, 0xc1b0},
    {"sunShadowLightDistance", 0x2f1d880, 0x2571778, 0xc1b0},
    {"r_contactShadowsEnabled", 0x2f1c300, 0x2580720, 0xbd30},
    {"r_fadeOutInstanceOverDistance", 0x2f30200, 0x2571778, 0xc1b0},
    {"r_ssrEnableOverrides", 0x2f1fd18, 0x2580720, 0xbd30},
    {"r_ssrMaxIterations", 0x2f20008, 0x2581d58, 0xb6520},
    {"r_ssrCutoffDistance", 0x2f1ff08, 0x2571778, 0xc1b0},
    {"r_ssrMaxRayLength", 0x2f1fe08, 0x2571778, 0xc1b0},
    {"r_iblResolution", 0x2f1f848, 0x25b1848, 0x9502f0},
    {"r_tessellationDensity", 0x2f2bb88, 0x2571778, 0xc1b0},
    {"r_tessellationSmallestEdgeLength", 0x2f2bd88, 0x2571778, 0xc1b0},
    {"r_tessellationFadeOutStart", 0x2f2be88, 0x2571778, 0xc1b0},
    {"r_tessellationFadeOutRange", 0x2f2bf88, 0x2571778, 0xc1b0},
    {"r_enableAmbientShadowing", 0x2f1a470, 0x2580720, 0xbd30},
    {"r_enableSpotShadows", 0x2f1a190, 0x2580720, 0xbd30},
    {"r_forceViewportHeightForPixelSizeCalc", 0x2f2fa30, 0x2581d58, 0xb6520},
    {"r_aaSharpenStrengthStatic", 0x2f0dab8, 0x2571778, 0xc1b0},
    {"r_aaSharpenStrengthMotion", 0x2f0dbb8, 0x2571778, 0xc1b0},
    {"r_aaHistorySharpeningStrength", 0x2f0e0b8, 0x2571778, 0xc1b0},
    // (11-30) [Ghidra FUN_0095c140: FUN_00450a20(0x2f2ad28, .., cfg+0x968), FUN_009260b0(0x2f2b888, .., cfg+0x978);
    // both read every frame by FUN_00a2a8a0 (+0x968 gates the pass, +0x978 -> the displacement constant)]
    {"r_tessellationEnable", 0x2f2ad28, 0x2580720, 0xbd30},
    {"r_tessellationDisplacementScale", 0x2f2b888, 0x2571778, 0xc1b0},
};
using CvSetter = void(KYTY_SYSV_ABI*)(uint64_t, void*, const void*);

const CvNative* NativeOf(const char* name) {
	for (const auto& n: kCvNative)
		if (std::strcmp(n.name, name) == 0) return &n;
	return nullptr;
}

// The object as Ghidra shows it: its vtable and its value's address (read with guarded reads; no write).
bool NativeOk(const CvNative& n, uint64_t cfg, uint16_t off) {
	uint64_t vt = 0, at = 0;
	return Libs::LibKernel::Memory::NativeGuardedRead(&vt, reinterpret_cast<const void*>(kEboot + n.obj), 8) &&
	       Libs::LibKernel::Memory::NativeGuardedRead(&at, reinterpret_cast<const void*>(kEboot + n.obj + 0x60), 8) &&
	       vt == kEboot + n.vtable && at == cfg + off;
}

struct CvJob {
	const CvNative* n;
	uint64_t        cfg;
	uint16_t        off;
	uint8_t         bytes[4];
	uint32_t        size;
	std::string     text;
};
std::atomic<bool> g_cv_posted {false}; // a batch waits for the game thread (not posted twice)

// Present thread (NativeTick, every 250 ms once active): every slot to its target; the game's reset is set again.
void CvApply(bool log_all) {
	if (!g_cv_active || !g_boot_ok || g_cv_posted.load()) return; // (pantalla 1: never before the game's values are read)
	uint64_t cfg = 0;
	if (!Libs::LibKernel::Memory::NativeGuardedRead(&cfg, reinterpret_cast<const void*>(Libs::Graphics::FrameGen::Rtx1::Detail::ConfigPointer), 8) ||
	    cfg < 0x10000)
		return;
	static std::array<uint8_t, kCvBlock> block {};
	if (!Libs::LibKernel::Memory::NativeGuardedRead(block.data(), reinterpret_cast<const void*>(cfg), block.size()) ||
	    !Libs::Graphics::FrameGen::Rtx1::Detail::Plausible(block.data()))
		return;
	const auto t = CvTargets(g_edit);
	std::vector<CvJob> jobs;
	std::string        direct;
	for (const auto& c: kCvs) {
		const auto it = t.find(c.name);
		if (it == t.end()) continue;
		if (c.off == 0xc54 && Lod3dReal::On()) { // (lod-3d) el nivel de Distancia lo escala y lo escribe local/lod-3d-real.h
			Lod3dReal::SetRequested(std::atoi(it->second.c_str()));
			continue;
		}
		CvJob j {};
		j.size = 4;
		if (c.type == 'b') {
			j.bytes[0] = it->second == "true" || it->second == "1" ? 1 : 0;
			j.size     = 1;
		} else if (c.type == 'i') {
			const int32_t v = std::atoi(it->second.c_str());
			std::memcpy(j.bytes, &v, 4);
		} else {
			const float v = static_cast<float>(std::atof(it->second.c_str()));
			std::memcpy(j.bytes, &v, 4);
		}
		const CvNative* n = NativeOf(c.name);
		// (reescalado-vivo 4) [Ghidra FUN_000b6520 (int) / FUN_0000c1b0 (float), los setters del juego] si obj+0x70 == 1 el
		// valor se recorta a [obj+0x6c, obj+0x74] (con obj+0x1c bit 0: da la vuelta). Se pide ya dentro del rango, y se
		// compara con lo recortado: 2880 por encima del maximo se reaplicaba en cada pasada (log 040151: 844 veces).
		if (n != nullptr && c.type != 'b' && NativeOk(*n, cfg, c.off)) {
			uint8_t  ranged = 0, flags = 0;
			uint32_t lo = 0, hi = 0;
			const auto* o = reinterpret_cast<const uint8_t*>(kEboot + n->obj);
			if (Libs::LibKernel::Memory::NativeGuardedRead(&ranged, o + 0x70, 1) && ranged == 1 &&
			    Libs::LibKernel::Memory::NativeGuardedRead(&flags, o + 0x1c, 1) &&
			    Libs::LibKernel::Memory::NativeGuardedRead(&lo, o + 0x6c, 4) && Libs::LibKernel::Memory::NativeGuardedRead(&hi, o + 0x74, 4)) {
				bool clipped = false;
				if (c.type == 'i') {
					int32_t v = 0, a = 0, b = 0;
					std::memcpy(&v, j.bytes, 4), std::memcpy(&a, &lo, 4), std::memcpy(&b, &hi, 4);
					const int32_t w = v < a ? a : v > b ? b : v;
					clipped = w != v, std::memcpy(j.bytes, &w, 4);
				} else {
					float v = 0, a = 0, b = 0;
					std::memcpy(&v, j.bytes, 4), std::memcpy(&a, &lo, 4), std::memcpy(&b, &hi, 4);
					const float w = v < a ? a : v > b ? b : v;
					clipped = w != v, std::memcpy(j.bytes, &w, 4);
				}
				static std::set<std::string> told;
				if (clipped && told.insert(c.name).second) {
					std::printf("[menu-nativo] %s=%s fuera del rango del juego (obj 0x%x: +0x6c..+0x74%s): se pide dentro del rango\n",
					            c.name, it->second.c_str(), n->obj, (flags & 1) != 0 ? ", da la vuelta" : "");
					std::fflush(stdout);
				}
			}
		}
		if (std::memcmp(block.data() + c.off, j.bytes, j.size) == 0) continue;
		if (n != nullptr && NativeOk(*n, cfg, c.off)) {
			j.n = n, j.cfg = cfg, j.off = c.off, j.text = std::string(c.name) + "=" + it->second;
			jobs.push_back(std::move(j));
			continue;
		}
		// (Not the object Ghidra shows: the slot written directly, as before.)
		bool ok = WriteByte(cfg + c.off, j.bytes[0]);
		for (uint32_t k = 1; ok && k < j.size; k++) ok = WriteByte(cfg + c.off + k, j.bytes[k]);
		if (ok) direct += std::string(" ") + c.name + "=" + it->second;
	}
	if (!direct.empty()) {
		std::printf("[menu-nativo] ajustes del juego escritos directamente (sin el setter del juego):%s\n", direct.c_str());
		std::fflush(stdout);
	}
	if (jobs.empty()) {
		if (log_all && direct.empty() && g_cv_dirty) {
			std::printf("[menu-nativo] ajustes del juego: ya tienen los valores elegidos\n");
			std::fflush(stdout);
		}
		g_cv_dirty = false;
		return;
	}
	g_cv_dirty = false;
	g_cv_posted = true;
	auto shared = std::make_shared<std::vector<CvJob>>(std::move(jobs));
	const bool posted = Loader::DemonsSoulsInventory::Post([shared] {
		// (Game thread.) The game's own setter of each convar; the slot read back after it.
		std::string done;
		for (auto& j: *shared) {
			reinterpret_cast<CvSetter>(kEboot + j.n->setter)(kEboot + j.n->obj, reinterpret_cast<void*>(j.cfg + j.off), j.bytes);
			uint8_t now[4] {};
			std::memcpy(now, reinterpret_cast<const void*>(j.cfg + j.off), j.size);
			done += " " + j.text + (std::memcmp(now, j.bytes, j.size) == 0 ? "" : " (el juego lo limito)");
		}
		std::printf("[menu-nativo] setters del juego en su hilo (como \"+nombre valor\"):%s\n", done.c_str());
		std::fflush(stdout);
		g_cv_posted = false;
	});
	if (!posted) { // (no game thread right now: tried again on the next tick)
		g_cv_posted = false;
		static bool said = false;
		if (!said) {
			said = true;
			std::printf("[menu-nativo] el hilo del juego no corre ahora: los ajustes se aplican en cuanto vuelva\n");
			std::fflush(stdout);
		}
	}
}


// The emulator's rows (Filtrado x16, Nitidez de texturas): live through PortLive (renderer/cache/samplerCache.cpp).
void EmuApply(const Settings& s) {
	PortLive::MarcarAplicarVram(); // (pace15) [aplicar-vram] antes / 10 s despues
	PortLive::force_af  = s.af16 ? 16.0f : 0.0f;
	PortLive::tex_sharp = s.texture_sharpness == "2" ? 2 : s.texture_sharpness == "1" ? 1 : 0;
	// (Maximo runs as Alto, as BuildLaunch's KYTY_TEXTURE_REDUCE: 0 -> h)
	const std::string& t = s.texture_reduce;
	PortLive::tex_reduce = t == "completo" ? 0 : t == "1" ? 2 : t == "o" ? 3 : t == "2" ? 4 : 1; // (modo-grafico) completo: enteras
	std::printf("[menu-nativo] emulador en vivo: filtrado anisotropico %s (PortLive::force_af=%.0f), nitidez de texturas %d "
	            "(PortLive::tex_sharp), texturas %s (PortLive::tex_reduce=%d: niveles quitados de las grandes BC; nativas: vista)\n",
	            s.af16 ? "x16" : "del juego", static_cast<double>(PortLive::force_af.load()), PortLive::tex_sharp.load(), t.c_str(),
	            PortLive::tex_reduce.load());
	std::fflush(stdout);
}

// (menu-aplicar 3) The 3D height a choice of Calidad del reescalado gives, as the apply below makes it: the launcher's
// height for that ratio and upscaler (LauncherRenderHeight) at the output in use.
int ChoiceHeight(const NRow& r, int i, const Settings& s) {
	if (r.live != 'q' || i < 0 || i >= r.count) return -1;
	return LauncherRenderHeight(ResFamily(s.res), std::atof(r.choices[i].id), static_cast<int>(SrDisplayHeight()), g_rt.pc.nvidia);
}
// (pantalla 1) The launcher's value of Resolución de pantalla (ResolutionChoices' ids).
std::string ScreenValue(const Settings& s) { return s.fullscreen ? s.resolution : std::to_string(s.width) + "x" + std::to_string(s.height); }
// (pantalla-vivo 2) KYTY_PANTALLA_VIVO=1: Resolucion de pantalla en vivo (DemonsSoulsRenderSize::SetOutputSizeLive).
bool PantallaVivo() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PANTALLA_VIVO");
		return v != nullptr && std::strcmp(v, "1") == 0;
	}();
	return on;
}
// The height of a Resolucion de pantalla id ("escritorio": the monitor's; "WxH"); 0 unknown.
uint32_t ScreenHeightOf(const std::string& id) {
	if (id == "escritorio") return g_rt.pc.screen_h > 0 ? static_cast<uint32_t>(g_rt.pc.screen_h) : 0u;
	int w = 0, h = 0;
	return std::sscanf(id.c_str(), "%dx%d", &w, &h) == 2 && h > 0 ? static_cast<uint32_t>(h) : 0u;
}

int NIndex(const NRow& r, const Settings& s) {
	if (r.choices == nullptr) return r.flag != nullptr && (s.*(r.flag)) ? 1 : 0;
	if (r.live == 'u') { // (Reescalador: the family settings.ini has)
		const std::string f = ResFamily(s.res);
		for (int i = 0; i < r.count; i++)
			if (f == r.choices[i].id) return i;
		return r.count - 1;
	}
	if (r.live == 'a') return 0; // (Aplicar)
	if (r.live == 'v') { // (modo-ps5) the mode every setting matches now, else Personalizado
		const std::string m = Ps5ModeOf(s);
		for (int i = 0; i < r.count; i++)
			if (m == r.choices[i].id) return i;
		return 0;
	}
	if (r.live == 'g') { // (Frame generation: lo que corre ahora)
		if (r.choices == kFgVivo) { // (menu-22)
			const std::string fg = FgDe(s);
			for (int i = 0; i < r.count; i++)
				if (fg == r.choices[i].id) return i;
			return 0;
		}
		if (r.choices == kFgFija || r.choices == kFg60) return 0; // (modo-60)
		if (r.choices == kFgNueva) {
			for (int i = 0; i < r.count; i++)
				if (s.framegen == r.choices[i].id) return i;
			return 0;
		}
		if (Libs::Graphics::FrameGen::FrameGenUserOff()) return 0;
		if (r.choices == kFgDlss) return std::clamp(g_fg_live > 0 ? g_fg_live : FixedDlssGenerated(FgLaunched()), 1, r.count - 1);
		return 1;
	}
	if (r.live == 's') { // (pantalla 1) Resolución de pantalla: settings.ini's
		if (VivoTamano()) { // (menu-22: la elegida, o la base del Modo grafico)
			const std::string base = Ps5BaseResolution(Ps5ModeOf(s)), v = s.render3d > 0 && !base.empty() ? base : ScreenValue(s);
			for (int i = 0; i < r.count; i++)
				if (v == r.choices[i].id) return i;
			return 0;
		}
		// (12-10 c, el usuario: "solo pone en las metricas que si pero no es verdad") La fila muestra la salida REAL del juego
		// (la de uso ahora), nunca la base de un modo elegido sin aplicar.
		if (const uint32_t gh = Loader::DemonsSoulsRenderSize::GameOutputHeight(); gh != 0 && &s == &g_edit) {
			const std::string real = std::to_string(Loader::DemonsSoulsRenderSize::GameOutputWidth()) + "x" + std::to_string(gh);
			for (int i = 0; i < r.count; i++)
				if (real == r.choices[i].id) return i;
		}
		const std::string v = ScreenValue(s);
		for (int i = 0; i < r.count; i++)
			if (v == r.choices[i].id) return i;
		return 0;
	}
	if (r.str == nullptr && VivoTamano()) { // (menu-22) Calidad: la guardada, por su ratio
		double ratio = 1.0;
		for (int i = 0; i < kResModeCount; i++)
			if (s.res == kResModes[i].id && kResModes[i].upscaler[0] != '\0') ratio = kResModes[i].value;
		int best = 0;
		for (int i = 0; i < r.count; i++)
			if (std::fabs(std::atof(r.choices[i].id) - ratio) < std::fabs(std::atof(r.choices[best].id) - ratio)) best = i;
		return best;
	}
	if (r.str == nullptr) { // (Calidad del reescalado: the preset whose launcher height is the one in effect, the nearest)
		const int now  = static_cast<int>(Loader::DemonsSoulsRenderSize::RenderHeightNow());
		int       best = 0;
		for (int i = 0; i < r.count; i++)
			if (std::abs(ChoiceHeight(r, i, s) - now) < std::abs(ChoiceHeight(r, best, s) - now)) best = i;
		return best;
	}
	const std::string& v = s.*(r.str);
	for (int i = 0; i < r.count; i++)
		if (v == r.choices[i].id) return i;
	return 0;
}

// InstallMenu: the rows (captions in Spanish and English) before the game reads its UI files.
void InstallNative() {
	if (!Native()) return;
	ResolveQualityAuto(&g_edit, g_rt.pc); // (ibl / tess "" -> by the output, as the menus show them)
	const std::string              lang = I18n::Language();
	std::vector<MenuNativoUi::Row> rows;
	const char* upscaler = std::getenv("KYTY_UPSCALER");
	const bool  sr       = upscaler != nullptr && *upscaler != '\0';
	{ // (pantalla 1) Resolución de pantalla: the launcher's list (ResolutionChoices: Escritorio + the monitor's modes)
		ResolutionChoices(g_edit, &g_screen_ids, &g_screen_labels);
		g_screen_choices.clear();
		for (size_t i = 0; i < g_screen_ids.size(); i++) g_screen_choices.push_back({g_screen_ids[i].c_str(), g_screen_labels[i].c_str()});
		// (pantalla-vivo 2) KYTY_PANTALLA_VIVO=1: la lista de la pantalla en vivo, de 360 a la altura del arranque (lo que el
		// juego hizo UNA vez al arrancar es de ese tamano: [Ghidra] FUN_00bd0eb0 / FUN_00dedb80 piden FUN_0090ab90 en sus
		// constructores y nadie los rehace). Sin el: BLOQUEADA en la que esta en uso (se cambia en el lanzador).
		const std::string in_use = ScreenValue(g_rt.launched);
		// (menu-22) En vivo, arriba y abajo: la lista entera, y 1080 / 1440 / 4K aunque el monitor no las ofrezca (por encima del
		// escritorio el presentador la reduce: mas nitido, sin cambiar la resolucion de Windows).
		if (AjusteVivo::Vivo() && Loader::DemonsSoulsRenderSize::LiveSizeWanted())
			for (const char* z: {"1920x1080", "2560x1440", "3840x2160"})
				if (std::find(g_screen_ids.begin(), g_screen_ids.end(), z) == g_screen_ids.end())
					g_screen_ids.emplace_back(z), g_screen_labels.push_back(ResLabel(z));
		if (PantallaVivo()) {
			std::vector<std::string> ids, labels;
			const uint32_t           boot = AjusteVivo::Vivo() && Loader::DemonsSoulsRenderSize::LiveSizeWanted()
			                                    ? 2160u : Loader::DemonsSoulsRenderSize::BootOutputHeight();
			for (size_t i = 0; i < g_screen_ids.size(); i++) {
				const uint32_t h = ScreenHeightOf(g_screen_ids[i]);
				if (g_screen_ids[i] == in_use || (h >= 360 && h <= boot)) ids.push_back(g_screen_ids[i]), labels.push_back(g_screen_labels[i]);
			}
			g_screen_ids = ids, g_screen_labels = labels;
			g_screen_choices.clear();
			for (size_t i = 0; i < g_screen_ids.size(); i++) g_screen_choices.push_back({g_screen_ids[i].c_str(), g_screen_labels[i].c_str()});
			for (auto& r: g_nrows)
				if (r.live == 's') r.choices = g_screen_choices.empty() ? nullptr : g_screen_choices.data(), r.count = static_cast<int>(g_screen_choices.size());
			if (AjusteVivo::Vivo() && Loader::DemonsSoulsRenderSize::LiveSizeWanted()) // (menu-22)
				for (auto& r: g_nrows)
					if (r.live == 's') r.tip = "Elige la resolución al momento, hacia arriba o hacia abajo. No cambia la resolución de Windows.";
			std::printf("[pantalla-vivo] Resolucion de pantalla: EN VIVO (KYTY_PANTALLA_VIVO=1), %zu opciones de 360 a %u (el maximo: la pantalla con pantalla-vivo 3, si no la del arranque), en uso %s\n",
			            g_screen_choices.size(), boot, in_use.c_str());
		} else {
			std::string label = in_use;
			for (size_t i = 0; i < g_screen_ids.size(); i++)
				if (g_screen_ids[i] == in_use) label = g_screen_labels[i];
			g_screen_ids    = {in_use}; // (the one choice; the vectors are not touched again, so the c_str stay valid)
			g_screen_labels = {label};
			g_screen_choices.assign(1, Choice {g_screen_ids[0].c_str(), g_screen_labels[0].c_str()});
			for (auto& r: g_nrows)
				if (r.live == 's') r.choices = g_screen_choices.empty() ? nullptr : g_screen_choices.data(), r.count = g_screen_choices.empty() ? 0 : 1;
			std::printf("[menu-nativo] Resolucion de pantalla: BLOQUEADA en la que esta en uso (%s; se cambia en el lanzador; "
			            "KYTY_PANTALLA_VIVO=1 la cambia en vivo hasta la del arranque)\n", in_use.c_str());
		}
		{ // (modo-grafico pantalla, 12-10) las bases de los Modos graficos en la lista (se muestran con el modo; no se aplican)
			for (const char* m: {"calidad", "rendimiento"}) {
				const std::string base = Ps5BaseResolution(m);
				if (std::find(g_screen_ids.begin(), g_screen_ids.end(), base) == g_screen_ids.end())
					g_screen_ids.push_back(base), g_screen_labels.push_back(ResLabel(base));
			}
			g_screen_choices.clear();
			for (size_t i = 0; i < g_screen_ids.size(); i++) g_screen_choices.push_back({g_screen_ids[i].c_str(), g_screen_labels[i].c_str()});
			for (auto& r: g_nrows)
				if (r.live == 's') r.choices = g_screen_choices.data(), r.count = static_cast<int>(g_screen_choices.size());
		}
		std::fflush(stdout);
	}
	for (auto& r: g_nrows) { // (reescalado-vivo 3) las opciones de Frame generation segun lo lanzado
		if (r.live != 'g') continue;
		const std::string fg = FgLaunched();
		const int         dl = FixedDlssGenerated(fg);
		if (AjusteVivo::Vivo()) { // (menu-22) todas, al momento
			r.choices = kFgVivo;
			r.count   = g_rt.pc.nvidia ? static_cast<int>(std::size(kFgVivo)) : kFgVivoAmd;
			r.tip     = "Enciende, cambia o apaga la generación de fotogramas al momento. Apagada: FPS desbloqueados. 60 FPS clásico y 30x2 / 40x2 / 45x2: ritmo fijo.";
			std::printf("[ajuste] FG al arrancar: %s; %d opciones en el menu, al momento\n", fg.c_str(), r.count);
			std::fflush(stdout);
			continue;
		}
		if (FgFija()) r.choices = kFgFija, r.count = 1;
		else if (fg == "clasico-60") r.choices = kFg60, r.count = 1; // (modo-60)
		else if (fg == "sin-fg") r.choices = kFgNueva, r.count = 1;
		else if (dl > 0) r.choices = kFgDlss, r.count = 1 + std::min(dl, 3);
		else r.choices = kFgOnOff, r.count = 2;
		std::printf("[reescalado-vivo] FG al arrancar: framegen=%s de settings.ini, lanzada %s -> %d opciones en el menu%s\n",
		            g_rt.launched.framegen.c_str(), fg.c_str(), r.count,
		            FgFija() ? " (fija por Equipo modesto / Modo Souls: no se puede quitar)"
		            : fg == "sin-fg" ? " (bloqueada: sin FG al arrancar no se enciende al momento; se elige en el lanzador)"
		            : fg == "clasico-60" ? " (60 FPS clasico: fija; se cambia en el lanzador o en F1, al reiniciar)"
		                             : " (al momento: encender / apagar y multiplicador hasta el lanzado)");
		std::fflush(stdout);
	}
	for (const auto& r: g_nrows) {
		if (r.live == 'q' && !sr) continue;                     // (no upscaler: Calidad not offered)
		if (r.live == 's' && r.choices == nullptr) continue;     // (no resolution list)
		if (r.live == 'p' && !g_rt.pc.nvidia) continue;          // (Modelo DLSS: solo NVIDIA)
		MenuNativoUi::Row x;
		x.id      = r.id;
		x.is_bool = false; // (log 20261130-002341-971: on / off entries never reached S; every entry is a choice list now)
		x.def     = NIndex(r, g_edit);
		I18n::SetLanguage("es");
		x.es     = I18n::T(r.es);
		x.tip_es = I18n::T(r.tip);
		std::vector<std::string> es_opts;
		// (pantalla 1) The resolutions' labels are already translated by ResolutionChoices (ResLabel): not looked up again.
		const auto label = [&](int i) { return r.live == 's' ? r.choices[i].label : I18n::T(r.choices[i].label); };
		for (int i = 0; i < r.count; i++) es_opts.emplace_back(label(i));
		I18n::SetLanguage("en");
		x.en     = I18n::T(r.es);
		x.tip_en = I18n::T(r.tip);
		std::vector<std::string> en_opts;
		for (int i = 0; i < r.count; i++) en_opts.emplace_back(label(i));
		if (r.live != 's') { // (menu-nativo-cabe, 12-10) solo el nombre corto: sin la coletilla " (...)" (no cabe), salvo si repetiria otro
			const auto shorten = [](std::vector<std::string>& v) {
				std::vector<std::string> c = v;
				for (auto& s: c)
					if (const size_t p = s.find(" ("); p != std::string::npos && p > 0 && s.back() == ')') s.resize(p);
				for (size_t a = 0; a < c.size(); a++)
					if (c[a] != v[a] && std::count(c.begin(), c.end(), c[a]) > 1) return; // (p. ej. DLSS 4.5 (L) / (M))
				v = std::move(c);
			};
			shorten(es_opts);
			shorten(en_opts);
		}
		for (int i = 0; i < r.count; i++) x.opts.emplace_back(es_opts[static_cast<size_t>(i)], en_opts[static_cast<size_t>(i)]);
		if (r.choices == nullptr) x.opts = {{"No", "Off"}, {"Sí", "On"}};
		// (menu-tab, reescalado-vivo 9) REESCALADO (0): Resolucion de pantalla, Reescalador, Modelo DLSS, Frame generation, Calidad;
		// AJUSTES (1): Texturas .. Desvanecimiento; EFECTOS (2): filtrado, nitidez y efectos. "Aplicar cambios" arriba en las tres.
		static const char* const kUpscale[] = {"PANTALLA", "REESCALADOR", "MODELODLSS", "FRAMEGEN", "SRCALIDAD"};
		static const char* const kEffects[] = {"FILTRADO16", "TEXNITIDAS", "NITIDEZAA", "DESENFOQUE", "BLOOM", "PROFUNDIDAD", "VINETA", "ADAPTACION"};
		x.tab = 1;
		for (const char* e: kUpscale)
			if (std::strcmp(r.id, e) == 0) x.tab = 0;
		for (const char* e: kEffects)
			if (std::strcmp(r.id, e) == 0) x.tab = 2;
		if (std::strcmp(r.id, "APLICAR") == 0) {
			x.button = true; // (boton-aplicar 2) a pressed entry if the hook is in (MenuNativoUi::AsButton), else this row
			for (int t = 0; t < 3; t++) {
				MenuNativoUi::Row twin = x;
				twin.tab               = t;
				rows.push_back(std::move(twin));
			}
			continue;
		}
		rows.push_back(std::move(x));
	}
	// (by tab in the list given to the file builder; each tab takes its own, in this order)
	std::stable_sort(rows.begin(), rows.end(), [](const MenuNativoUi::Row& a, const MenuNativoUi::Row& b) { return a.tab < b.tab; });
	I18n::SetLanguage(lang);
	MenuNativoUi::SetRows(std::move(rows));
	std::printf("[menu-nativo] activo: %zu ajustes del port en las pestanas AJUSTES y EFECTOS de Opciones del juego\n", std::size(g_nrows));
	std::fflush(stdout);
}

// ---- (menu-aplicar 3) What APLICAR did, on screen for a few seconds (the overlay; present thread) ----
// Log 20261130-053402-446: the 3D did change (1080 -> 720 -> 900 -> 1108 -> 720, "DLSS 1968x1108 -> 1280x720") but the
// player saw no change, and rows whose value was already in use were applied without a word (IBL, DESVANECER,
// SRCALIDAD 1.0, RES3D 1080, FRAMEGEN sin-fg). Every press now says what changed, from what to what.
std::mutex                            g_notice_mutex;
std::string                           g_notice_title;
std::vector<std::string>              g_notice_lines;
std::chrono::steady_clock::time_point g_notice_at {};
constexpr double                      kNoticeSeconds = 7.0;

void Notice(const std::string& title, const std::vector<std::string>& lines) {
	std::lock_guard lock(g_notice_mutex);
	g_notice_title = title;
	g_notice_lines = lines;
	if (g_notice_lines.size() > 12) g_notice_lines.resize(12);
	g_notice_at = std::chrono::steady_clock::now();
}
double NoticeAge() { // (seconds since the notice, or -1 when none is up; g_notice_mutex held)
	if (g_notice_title.empty()) return -1.0;
	const double age = std::chrono::duration<double>(std::chrono::steady_clock::now() - g_notice_at).count();
	return age < kNoticeSeconds ? age : -1.0;
}
bool NoticeActive() {
	std::lock_guard lock(g_notice_mutex);
	return NoticeAge() >= 0.0;
}
void DrawNotice(float width, float height) {
	std::string              title;
	std::vector<std::string> lines;
	double                   age = -1.0;
	{
		std::lock_guard lock(g_notice_mutex);
		age = NoticeAge();
		if (age < 0.0) return;
		title = g_notice_title;
		lines = g_notice_lines;
	}
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	ImFont*     f    = g_font_semi != nullptr ? g_font_semi : ImGui::GetFont();
	const float ts = std::round(30 * unit), bs = std::round(25 * unit), pad = std::round(22 * unit), gap = std::round(8 * unit);
	const float a  = std::min(std::clamp(static_cast<float>(age) / 0.3f, 0.0f, 1.0f),
	                          std::clamp((static_cast<float>(kNoticeSeconds) - static_cast<float>(age)) / 0.6f, 0.0f, 1.0f));
	float       w  = f->CalcTextSizeA(ts, FLT_MAX, 0.0f, title.c_str()).x;
	float       h  = ts;
	for (const auto& l: lines) {
		w = std::max(w, f->CalcTextSizeA(bs, FLT_MAX, 0.0f, l.c_str()).x);
		h += gap + bs;
	}
	w += pad * 2, h += pad * 2;
	auto*        dl = ImGui::GetForegroundDrawList();
	const ImVec2 p0 {std::round((width - w) * 0.5f), std::round(70 * unit)}, p1 {p0.x + w, p0.y + h};
	dl->AddRectFilled(p0, p1, IM_COL32(16, 15, 19, static_cast<int>(235 * a)), 10 * unit);
	dl->AddRect(p0, p1, IM_COL32(222, 196, 140, static_cast<int>(220 * a)), 10 * unit, 0, std::max(1.0f, 1.6f * unit));
	float y = p0.y + pad;
	dl->AddText(f, ts, {p0.x + pad, y}, IM_COL32(236, 206, 140, static_cast<int>(255 * a)), title.c_str());
	y += ts;
	for (const auto& l: lines) {
		y += gap;
		dl->AddText(f, bs, {p0.x + pad, y}, IM_COL32(236, 230, 218, static_cast<int>(250 * a)), l.c_str());
		y += bs;
	}
	Bump(); // (redrawn while it is up)
}

// (menu-aplicar 3) A row's value written into the game's settings object S, so its Options row shows it. [Ghidra
// FUN_00c241f0, CIEUISetting_int's evaluation (ApplyProperties FUN_00c24340, "CIEUISetting_int.cpp"): S =
// *(ctx+0xa155f0); it walks S's int vector [S+0x40, S+0x48) of 12-byte {key, sub, value} entries and returns the value of
// the one whose key and sub match, else the row's default] - the row's value is read from S, so writing the entry is
// what the row shows (at its next evaluation: the page drawn again / the row moved over). Only an entry already in S is
// written (the game adds one at the row's first change; S's vector is never grown here). Data only, no code of the game.
uint32_t RowKey(const char* id) {
	MenuNativoUi::Row probe;
	probe.id      = id;
	probe.is_bool = false;
	return MenuNativoUi::FnvUpper(MenuNativoUi::StoreKey(probe));
}

bool WriteRowInSOnly(const char* id, int value) {
	const uint64_t                   s = MenuNativoUi::Store();
	std::vector<MenuNativoUi::Entry> ti;
	if (s == 0 || !MenuNativoUi::Table(s, 0x40, &ti)) return false;
	const uint32_t key = RowKey(id);
	uint64_t       be[3] {};
	if (!Libs::LibKernel::Memory::NativeGuardedRead(be, reinterpret_cast<const void*>(s + 0x40), 24)) return false;
	const auto put = [](uint64_t at, const void* d, uint64_t n) {
		return Libs::LibKernel::Memory::NativeMemoryEnabled() ? Libs::LibKernel::Memory::NativeOffloadWrite(at, d, n)
		                                                      : Libs::LibKernel::Memory::TryWriteCpuBacking(at, d, n);
	};
	// (modo-grafico) [Ghidra] The row's read FUN_00c241f0 matches {key, sub}: sub = FUN_00dd4680() = 0xffffffff (returns -1)
	// unless the UISetting_int has a SubKey evaluator (CIEUISetting_int::ApplyProperties FUN_00c24340: 0x709828bc ->
	// +0x18); the port's rows carry none (class id 0). The game writes its entries with that same sub (FUN_00fa5e60 ->
	// FUN_000562a0(S, key, value, {FUN_00dd4680(), 0})). Before, the port appended sub 0: never matched, so the row kept
	// showing its DefaultValue. Every entry of the key is written now, with sub 0xffffffff.
	bool found = false, ok = true;
	for (size_t i = 0; i < ti.size(); i++) {
		if (ti[i].key != key) continue;
		found                = true;
		const uint32_t e[2] {0xffffffffu, static_cast<uint32_t>(value)};
		if (ti[i].sub == e[0] && static_cast<int>(ti[i].value) == value) continue;
		ok = put(be[0] + i * 12 + 4, e, 8) && ok;
	}
	if (found) return ok;
	// The row is not in S yet (the game adds an entry only at the player's first change of it). [Ghidra FUN_00bd0120: S+0x50
	// is the vector's capacity] The entry is appended in place while there is room, value first, then the end pointer.
	if (be[1] < be[0] || be[1] + 12 > be[2] || (be[1] - be[0]) % 12 != 0) return false;
	const uint32_t e[3] {key, 0xffffffffu, static_cast<uint32_t>(value)};
	const uint64_t end = be[1] + 12;
	return put(be[1], e, 12) && put(s + 0x48, &end, 8);
}

// (modo-grafico) The value each row of the game's Options page SHOWS. [Ghidra, eboot 01.007.000]
// CCPLdrUIBehaviorIntegerDataSource (ApplyProperties FUN_00fc9310: entries at desc+0xa0, 0x78 bytes each) is the widget's
// data. Its runtime object (vtable 0x25ef948, second vtable 0x25efa80 at +0xe0; destructor FUN_00fc9a60) has desc at
// +0x110 and its OWN value list at [+0x118, +0x120), capacity +0x128: 8-byte {u32 key, i32 value}.
//  - GetValue FUN_00fc9dd0 (query 0x329dfe8, handler FUN_00fc9fc0; GetText FUN_00fc9b30 for the option's text, asked by
//    SettingsItemConfig FUN_00fa53a0): the value of that list for the key FIRST; only if the key is not there, the
//    UISetting_int (FUN_00c241f0: S, else DefaultValue). So a row the player has moved once shows its list value and never
//    S again: writing S did not change what was seen (MODOPS5 "2 filas cambiadas" with nothing changing on screen).
//  - SetValue FUN_00fca030 (event 0x2791b56, the player's left / right): the value clamped to [min, max] is written in
//    place in that list, or appended when it differs from the current one.
//  - FUN_00fca3f0 (event 0x329c188, back to defaults) rewrites the list's values in place and sends nothing: the page
//    reads them again when it draws (GetText per draw), so a value written in that list is what is drawn next.
// Here: as FUN_00fca030 does, the value written in place in the list (no allocation; a key not in it: S, read then). Found through the world: the vector of worlds [eboot+0x2f09eb0, +0x2f09eb8) (FUN_008d6ad0 pushes each), the
// one whose +0xa155f0 is S; its GameObject map (FUN_008d8e40: tree at +0x204070, root +0x204080, nodes {child, child,
// .., GUID at +0x20, object at +0x40}); each object's message dispatcher *(obj+0x228) (FUN_00e0ca40: buckets
// *(D+0x6810), count *(u32*)(D+0x6818), entries {id, handlers begin, end, .., next at +0x338}, handlers 0x60 bytes
// holding the component's pointer (FUN_00fca4e0 registers {component, method})). Data only: no code of the game runs.
namespace Widget {
constexpr uint64_t kEb = 0x900000000ull, kVt = kEb + 0x25ef948ull, kVt2 = kEb + 0x25efa80ull;
constexpr uint64_t kWorldsBegin = kEb + 0x2f09eb0ull;

bool R(uint64_t at, void* out, uint64_t n) {
	return at >= 0x10000 && Libs::LibKernel::Memory::NativeGuardedRead(out, reinterpret_cast<const void*>(at), n);
}
uint64_t Q(uint64_t at) {
	uint64_t v = 0;
	return R(at, &v, 8) ? v : 0;
}
bool IsDataSource(uint64_t p) {
	return p >= 0x10000 && (p & 7) == 0 && Q(p) == kVt && Q(p + 0xe0) == kVt2;
}

std::vector<uint64_t> g_found; // the data sources of the last scan

// Every IntegerDataSource of the world of S.
std::vector<uint64_t> Scan() {
	std::vector<uint64_t> out;
	const uint64_t        s = MenuNativoUi::Store();
	if (s == 0) return out;
	uint64_t wv[2] {};
	if (!R(kWorldsBegin, wv, 16) || wv[1] < wv[0] || (wv[1] - wv[0]) / 8 > 64) return out;
	uint64_t world = 0;
	for (uint64_t a = wv[0]; a < wv[1]; a += 8)
		if (const uint64_t w = Q(a); w != 0 && Q(w + 0xa155f0) == s) world = w;
	if (world == 0) return out;
	const uint64_t header = world + 0x204070;
	std::unordered_set<uint64_t> dispatchers, seen;
	std::vector<uint64_t>        stack {Q(world + 0x204080)};
	size_t                       nodes = 0;
	while (!stack.empty() && nodes < 400000) {
		const uint64_t n = stack.back();
		stack.pop_back();
		if (n < 0x10000 || n == header || !seen.insert(n).second) continue;
		uint64_t f[9] {};
		if (!R(n, f, sizeof(f))) continue;
		nodes++;
		stack.push_back(f[0]);
		stack.push_back(f[1]);
		const uint64_t obj = f[8];
		if (IsDataSource(obj)) out.push_back(obj);
		if (const uint64_t d = Q(obj + 0x228); d >= 0x10000) dispatchers.insert(d);
	}
	std::unordered_set<uint64_t> got(out.begin(), out.end());
	for (const uint64_t d: dispatchers) {
		if (dispatchers.size() > 4096) break;
		const uint64_t b = Q(d + 0x6810);
		uint32_t       n = 0;
		if (b < 0x10000 || !R(d + 0x6818, &n, 4) || n == 0 || n > (1u << 16)) continue;
		std::vector<uint64_t> buckets(n);
		if (!R(b, buckets.data(), n * 8ull)) continue;
		for (uint64_t e: buckets) {
			for (int chain = 0; e >= 0x10000 && chain < 256; chain++) {
				uint64_t he[3] {};
				if (!R(e, he, sizeof(he))) break;
				if (he[2] > he[1] && (he[2] - he[1]) / 0x60 <= 4096) {
					std::vector<uint64_t> h((he[2] - he[1]) / 8);
					if (R(he[1], h.data(), h.size() * 8))
						for (uint64_t q: h)
							if (got.count(q) == 0 && IsDataSource(q)) got.insert(q), out.push_back(q);
				}
				e = Q(e + 0x67 * 8);
			}
		}
	}
	return out;
}

// The value the widgets show for the key, from their own list (-1: not in any list, the row shows S / DefaultValue).
int Shown(uint32_t key) {
	for (const uint64_t ds: g_found) {
		uint64_t v[2] {};
		if (!IsDataSource(ds) || !R(ds + 0x118, v, 16) || v[1] < v[0] || (v[1] - v[0]) / 8 > 4096) continue;
		std::vector<uint32_t> l((v[1] - v[0]) / 4);
		if (!l.empty() && R(v[0], l.data(), l.size() * 4))
			for (size_t i = 0; i + 1 < l.size(); i += 2)
				if (l[i] == key) return static_cast<int>(l[i + 1]);
	}
	return -1;
}

// The value written in place in every widget list that has the key (as FUN_00fca030). A row not in any list shows S
// (FUN_00c241f0), written by WriteRowInS. Returns the lists written.
int Write(uint32_t key, int value) {
	const auto put = [](uint64_t at, const void* d, uint64_t n) {
		return Libs::LibKernel::Memory::NativeMemoryEnabled() ? Libs::LibKernel::Memory::NativeOffloadWrite(at, d, n)
		                                                      : Libs::LibKernel::Memory::TryWriteCpuBacking(at, d, n);
	};
	int written = 0;
	for (const uint64_t ds: g_found) {
		uint64_t v[2] {};
		if (!IsDataSource(ds) || !R(ds + 0x118, v, 16) || v[1] < v[0] || (v[1] - v[0]) / 8 > 4096) continue;
		std::vector<uint32_t> l((v[1] - v[0]) / 4);
		if (!l.empty() && !R(v[0], l.data(), l.size() * 4)) continue;
		for (size_t i = 0; i + 1 < l.size(); i += 2)
			if (l[i] == key) {
				const int32_t x = value;
				if (static_cast<int>(l[i + 1]) == value || put(v[0] + i * 4 + 4, &x, 4)) written++;
			}
	}
	return written;
}

// (modo-grafico filas, 09/12) Log 20261209-220012-713: "MODELODLSS ?->?(!)": 20 rows in no widget list and not in S (its
// int vector full: no room to append in place), so they kept showing their DefaultValue. As SetValue FUN_00fca030 does
// (append when the key is not in the list), the entry {key, value} is appended in place to the list of the port page's
// data source(s) - those whose list already holds a key of the port's rows - while its capacity (+0x128) has room. No
// allocation (data only). Returns the lists appended to.
int Append(uint32_t key, int value, const std::vector<uint32_t>& page_keys) {
	const auto put = [](uint64_t at, const void* d, uint64_t n) {
		return Libs::LibKernel::Memory::NativeMemoryEnabled() ? Libs::LibKernel::Memory::NativeOffloadWrite(at, d, n)
		                                                      : Libs::LibKernel::Memory::TryWriteCpuBacking(at, d, n);
	};
	int done = 0;
	for (const uint64_t ds: g_found) {
		uint64_t v[3] {};
		if (!IsDataSource(ds) || !R(ds + 0x118, v, 24) || v[1] < v[0] || v[2] < v[1] || (v[1] - v[0]) % 8 != 0 || (v[1] - v[0]) / 8 > 4096) continue;
		std::vector<uint32_t> l((v[1] - v[0]) / 4);
		if (l.empty() || !R(v[0], l.data(), l.size() * 4)) continue;
		bool page = false, has = false;
		for (size_t i = 0; i + 1 < l.size(); i += 2) {
			if (l[i] == key) has = true;
			for (const uint32_t k: page_keys)
				if (l[i] == k) page = true;
		}
		if (!page || has || v[1] + 8 > v[2]) continue;
		const uint32_t e[2] {key, static_cast<uint32_t>(value)};
		const uint64_t end = v[1] + 8;
		if (put(v[1], e, 8) && put(ds + 0x120, &end, 8)) done++;
	}
	return done;
}
} // namespace Widget

// (modo-grafico) What a row shows: its widget list's value, else S's entry {key, 0xffffffff}, else -1 (DefaultValue).
int ShownValue(const char* id) {
	const uint32_t key = RowKey(id);
	if (const int w = Widget::Shown(key); w >= 0) return w;
	std::vector<MenuNativoUi::Entry> ti;
	if (const uint64_t s = MenuNativoUi::Store(); s != 0 && MenuNativoUi::Table(s, 0x40, &ti))
		for (const auto& e: ti)
			if (e.key == key && e.sub == 0xffffffffu) return static_cast<int>(e.value);
	return -1;
}

// (modo-grafico) A row set to value where it is SEEN: S (read when the row is not in its widget's list) and the widget's
// own list (Widget::Write, read first). True when either took it.
bool WriteRowInS(const char* id, int value) {
	const bool in_s = WriteRowInSOnly(id, value);
	if (Widget::Write(RowKey(id), value) > 0 || in_s) return true;
	// (modo-grafico filas, 09/12) In no list and S full: appended to the port page's widget list, as the game's SetValue.
	std::vector<uint32_t> keys;
	for (const auto& o: g_nrows) keys.push_back(RowKey(o.id));
	return Widget::Append(RowKey(id), value, keys) > 0;
}

// (modo-grafico) The data sources of the page, found again (the page's objects are made when it opens).
void RescanWidgets() {
	Widget::g_found = Widget::Scan();
}

// (modo-grafico) Options just opened: every row shows what is saved (g_edit / settings.ini), or its pending value.
bool WidgetSync() {
	RescanWidgets();
	if (Widget::g_found.empty()) return false;
	std::string line;
	int         fixed = 0;
	for (auto& o: g_nrows) {
		if (o.live == 'a' || (o.choices == nullptr && o.flag == nullptr)) continue;
		const int want = o.pending >= 0 ? o.pending : NIndex(o, g_edit);
		const int was  = ShownValue(o.id);
		if (was == want) continue;
		if (WriteRowInS(o.id, want)) o.last = want;
		fixed++;
		line += " " + std::string(o.id) + " " + std::to_string(was) + "->" + std::to_string(ShownValue(o.id)) + ";";
	}
	std::printf("[menu-nativo] Opciones abiertas: %zu widgets de valor (IntegerDataSource); %d filas puestas a lo guardado:%s\n",
	            Widget::g_found.size(), fixed, line.empty() ? " ninguna (ya casaban)" : line.c_str());
	std::fflush(stdout);
	return true;
}

// (modo-ps5 5) Al elegir PS5 Rendimiento / Calidad las demas filas pasan en ese momento (S escrito, mismo fotograma) a los
// valores del modo y quedan pendientes como si el jugador las hubiera movido; APLICAR aplica el modo (y ellas, ya en uso, se
// saltan). Personalizado: las filas vuelven a lo que hay en uso, sin pendientes.
// (modo-grafico base, 10/12) Lo que dibujara el juego con el modo y la calidad PENDIENTES (o en uso), antes de APLICAR:
// "base 2160p -> dibuja 1440p (DLSS Calidad)", en el aviso del menu y en el log; al mover cualquiera de las dos filas.
void PreviewModeMath() {
	Settings v = g_edit;
	for (auto& o: g_nrows) {
		if (o.pending < 0 || o.choices == nullptr || o.pending >= o.count) continue;
		if (o.live == 'v') ApplyPs5Mode(&v, o.choices[o.pending].id, "menu del juego (cuenta)");
	}
	std::string up    = ResFamily(v.res);
	double      ratio = 1.0;
	for (int i = 0; i < kResModeCount; i++)
		if (v.res == kResModes[i].id && kResModes[i].upscaler[0] != '\0') ratio = kResModes[i].value;
	std::string qname;
	for (auto& o: g_nrows) {
		if (o.pending < 0 || o.choices == nullptr || o.pending >= o.count) continue;
		if (std::strcmp(o.id, "REESCALADOR") == 0) up = o.choices[o.pending].id;
		if (std::strcmp(o.id, "SRCALIDAD") == 0) ratio = std::atof(o.choices[o.pending].id), qname = I18n::T(o.choices[o.pending].label);
	}
	if (qname.empty())
		for (const auto& c: kSrQuality)
			if (std::fabs(std::atof(c.id) - ratio) < 0.01) qname = I18n::T(c.label);
	const bool native = up.empty() || up == "nativo" || up == "none" || up == "0";
	if (native) ratio = 1.0;
	std::string upn = up;
	for (auto& ch: upn) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
	const std::string qtext = native ? std::string("TAA del juego") : upn + " " + qname;
	std::string line;
	if (v.render3d > 0) {
		const int base = std::min(2160, v.render3d);
		const int h    = static_cast<int>(std::lround(base / std::max(1.0, ratio) / 2.0)) * 2;
		line = "base " + std::to_string(base) + "p -> dibuja " + std::to_string(h) + "p (" + qtext + ")";
	} else {
		line = std::string("Personalizado: 3D = salida / calidad (") + qtext + ")";
	}
	std::printf("[modo-ps5] cuenta (antes de APLICAR): %s\n", line.c_str());
	std::fflush(stdout);
	Notice(I18n::T("Modo gr\xC3\xA1" "fico"), {line});
}

void PreviewPs5Rows(const NRow& self, const std::string& mode) {
	Settings view = g_edit;
	const bool ps5 = mode != "personalizado";
	if (ps5) {
		view.ps5_mode = mode;
		ApplyPs5Mode(&view, mode, "menu del juego (vista previa, se aplica con APLICAR)");
	}
	RescanWidgets();
	int         moved = 0, unwritten = 0;
	std::string shown;
	for (auto& o: g_nrows) {
		if (&o == &self || o.live == 'a' || o.live == 's' || o.live == 'q' || o.live == 'v' || (o.choices == nullptr && o.flag == nullptr)) continue;
		const int want = NIndex(o, ps5 ? view : g_edit);
		const int used = NIndex(o, g_edit);
		if (!ps5 && o.pending < 0) continue; // (Personalizado: solo se deshace lo que puso la vista previa)
		const int before = ShownValue(o.id);
		if (WriteRowInS(o.id, want)) o.last = want;
		else unwritten++;
		const int after = ShownValue(o.id);
		o.pending = ps5 && want != used ? want : -1;
		if (want != used) moved++;
		const auto lab = [&](int v) { return v < 0 ? std::string("?") : o.choices != nullptr && v < o.count ? std::string(o.choices[v].id) : std::to_string(v); };
		shown += " " + std::string(o.id) + " " + lab(before) + "->" + lab(after) + (after == want ? "" : "(!)") + ";";
	}
	NRow* o = nullptr;
	for (auto& x: g_nrows)
		if (x.live == 's') o = &x;
	if (o != nullptr && o->choices != nullptr) { // (modo-grafico pantalla) la base del modo, al momento
		const int want = NIndex(*o, g_edit); // (12-10 c) la salida real, no la base del modo sin aplicar
		if (WriteRowInS(o->id, want)) o->last = want;
		o->pending = -1;
		shown += " " + std::string(o->id) + " -> " + o->choices[want].id + ";";
	}
	std::printf("[menu-nativo] MODOGRAFICO %s: mostrado antes->despues (widget, %zu fuentes):%s\n", mode.c_str(), Widget::g_found.size(), shown.c_str());
	std::printf("[menu-nativo] MODOPS5 %s: %d filas cambiadas al momento en el menu%s%s\n", mode.c_str(), moved,
	            ps5 ? " (pendientes: el juego las usa al pulsar APLICAR CAMBIOS)" : " (vuelven a lo que hay en uso)",
	            unwritten != 0 ? (", " + std::to_string(unwritten) + " sin escribir en S").c_str() : "");
	std::fflush(stdout);
}

NRow* RowOf(char live) {
	for (auto& r: g_nrows)
		if (r.live == live) return &r;
	return nullptr;
}

// (menu-aplicar 3) Is choice v of row r what is in use now? Calidad: by the 3D height it gives against the one in effect
// (the nearest choice is not enough: 1080 chosen with 1108 in use is a change); the rest: NIndex.
bool InUse(const NRow& r, int v) {
	if (r.live == 'q' && !VivoTamano()) {
		const int h = ChoiceHeight(r, v, g_edit);
		return h > 0 && static_cast<uint32_t>(h) == Loader::DemonsSoulsRenderSize::RenderHeightNow();
	}
	return v == NIndex(r, g_edit);
}

// (menu-aplicar 3) The row Calidad del reescalado set to the 3D in effect (S and r.last, so the write is not taken for the
// player's change): the preset whose launcher height is the one in use (after Reescalador moved it, e.g. DLSS's size).
void SyncQualityRow() {
	NRow* r = RowOf('q');
	if (r == nullptr || r->choices == nullptr) return;
	const int  v  = NIndex(*r, g_edit);
	const bool ok = WriteRowInS(r->id, v);
	if (ok) r->last = v;
	std::printf("[menu-nativo] fila %s puesta en %s (lo que hay en uso)%s\n", r->id, r->choices[v].id,
	            ok ? "" : ": NO escrita (la fila aun no esta en S: el juego la crea al cambiarla por primera vez)");
	std::fflush(stdout);
}

std::string UpscalerName() {
	if (!Loader::DemonsSoulsSuperResolution::GameUpscalerOn()) return I18n::T("TAA del juego");
	static const char* const names[] {"TAA del juego", "DLSS", "XeSS", "FSR 3.1", "FSR 4"};
	const int k = Libs::Graphics::FrameGen::UpscalerKind();
	return k >= 0 && k <= 4 ? I18n::T(names[k]) : "?";
}
std::string SizeText(uint32_t w, uint32_t h) { return std::to_string(w) + "x" + std::to_string(h); }
std::string OutputText() {
	const uint32_t h = SrDisplayHeight();
	const uint32_t w = Loader::DemonsSoulsRenderSize::GameOutputWidth() != 0 ? Loader::DemonsSoulsRenderSize::GameOutputWidth()
	                                                                         : static_cast<uint32_t>(std::lround(h * 16.0 / 9.0));
	return SizeText(w, h);
}

// (menu-22) Las filas del reescalado y la FG, a lo que hay aplicado (tras aplicar, o si algo no se pudo y volvio atras).
void FilasEnUso() {
	if (!Native()) return;
	for (auto& r: g_nrows) {
		if (std::strchr("sugqpv", r.live) == nullptr || r.live == 0 || r.choices == nullptr) continue;
		const int v = NIndex(r, g_edit);
		if (WriteRowInS(r.id, v)) r.last = v;
		r.pending = -1;
	}
}

// (menu-22) Una fila de las que aplica Ajuste::Aplicar: solo se cambia el ajuste; el plan entero se aplica despues, de una vez.
bool VivoFila(const NRow& r, int v) {
	const std::string id = r.choices != nullptr ? r.choices[v].id : "";
	if (r.live == 'g' && r.choices == kFgVivo) {
		if (FixedFg(g_edit)) SalirDeFgFija(&g_edit, id);
		else g_edit.framegen = id;
		return true;
	}
	if (!VivoTamano()) return false;
	if (r.live == 's') {
		SalirDeModo3D(&g_edit);
		if (g_edit.fullscreen) g_edit.resolution = id;
		else if (int w = 0, h = 0; std::sscanf(id.c_str(), "%dx%d", &w, &h) == 2) g_edit.width = w, g_edit.height = h;
		return true;
	}
	if (r.live == 'u' || r.live == 'q') {
		const std::string was   = g_edit.res;
		const std::string want  = r.live == 'u' ? id : ResFamily(g_edit.res);
		double            ratio = r.live == 'q' ? std::atof(id.c_str()) : 1.5;
		if (r.live == 'u')
			for (int i = 0; i < kResModeCount; i++)
				if (g_edit.res == kResModes[i].id && kResModes[i].upscaler[0] != '\0') ratio = kResModes[i].value;
		if (want == "nativo") {
			if (r.live == 'u') g_edit.res = "nativo";
		} else {
			double best = 1e9;
			for (int i = 0; i < kResModeCount; i++)
				if (want == kResModes[i].upscaler && std::strstr(kResModes[i].id, "dinamico") == nullptr && std::strcmp(kResModes[i].id, "fsr-900") != 0)
					if (const double d = std::fabs(kResModes[i].value - ratio); d < best) best = d, g_edit.res = kResModes[i].id;
		}
		if (r.live == 'u') Res3DChosen(&g_edit, was, "menu del juego");
		return true;
	}
	return false;
}

// Present thread, every 250 ms: the values in the game's settings object S; a change is applied and saved.
void NativeTick() {
	if (!Native()) return;
	if (g_res_measure > 0) { // (the frames after a render size change: the slowest one, logged)
		const auto t = std::chrono::steady_clock::now();
		g_res_worst  = std::max(g_res_worst, std::chrono::duration<double, std::milli>(t - g_res_last).count());
		g_res_last   = t;
		if (--g_res_measure == 0) {
			std::printf("[menu-nativo] resolucion 3D: fotograma mas lento tras el cambio %.1f ms (8 fotogramas)\n", g_res_worst);
			std::fflush(stdout);
		}
	}
	static auto next = std::chrono::steady_clock::now();
	const auto  now  = std::chrono::steady_clock::now();
	if (now < next) return;
	next                 = now + std::chrono::milliseconds(250);
	static bool    said_none = false, dumped = false;
	const uint64_t s         = MenuNativoUi::Store();
	if (s == 0) {
		if (!said_none) {
			said_none = true;
			std::printf("[menu-nativo] aun no hay objeto de ajustes del juego (q[eboot+0x2f87a20])\n");
			std::fflush(stdout);
		}
		return;
	}
	if (const int left = g_widget_sync.load(); left > 0) // (modo-grafico) Options just opened: the rows to what is saved
		g_widget_sync.store(WidgetSync() ? 0 : left - 1);
	TakeBootSnapshot(); // (pantalla 1) the game's own convar values, once the game runs (S exists), before the port writes any
	std::vector<MenuNativoUi::Entry> tb, tf, ti;
	if (!MenuNativoUi::Table(s, 0x18, &tb) || !MenuNativoUi::Table(s, 0x40, &ti) || !MenuNativoUi::Table(s, 0x90, &tf)) {
		static bool said = false;
		if (!said) {
			said = true;
			std::printf("[menu-nativo] las tablas del objeto de ajustes 0x%llx no se leen\n", static_cast<unsigned long long>(s));
			std::fflush(stdout);
		}
		return;
	}
	const auto find = [](const std::vector<MenuNativoUi::Entry>& t, uint32_t key, uint32_t* v) {
		for (const auto& e: t)
			if (e.key == key) {
				*v = e.value;
				return true;
			}
		return false;
	};
	// (log 20261130-002341-971: "Aplicar cambios" never reached S, so nothing applied) Every change is applied as soon
	// as its value moves in S, as the game's own entries are.
	// (reescalado-vivo 7) Los cambios quedan pendientes hasta "Aplicar" (fila APLICAR): todos juntos, en el orden de
	// g_nrows (Reescalador, Modelo DLSS, FG, Calidad / Resolucion 3D, luego el resto), como al lanzar.
	bool        changed_any = false, apply_now = false;
	std::string line;
	// (pantalla 1, "el reescalado va retrasado siempre") [Ghidra FUN_00fa5e60, SettingsItemConfig's ItemValue] a row's
	// new value reaches S through S's MessageQueue (FUN_000562a0, bpe::MessageQueue::PushMessage, when config+0xc0 == 1)
	// - drained by the game later, not at once - or under S+0x5d0's lock (config+0xc1); the X on APLICAR reaches the port
	// at once (the hook's count). A press read in the same tick as (or before) the last change's arrival in S applied
	// the value before it. Now the press is read first and applied at the NEXT tick (250 ms later), after S has been
	// scanned again: what is applied is what the row shows when X was pressed.
	static bool apply_due = false;
	{
		static uint32_t seen = 0;
		const uint32_t  now_presses = MenuNativoUi::g_apply_presses.load(std::memory_order_relaxed);
		if (apply_due) {
			apply_due = false;
			apply_now = true;
		}
		if (now_presses != seen) {
			seen      = now_presses;
			apply_due = true;
			std::printf("[menu-nativo] boton APLICAR pulsado (se aplica en la siguiente lectura de S, con lo que muestran las filas)\n");
			std::fflush(stdout);
		}
	}
	// (reescalado-vivo 4) S cargando el perfil guardado (decenas de entradas de golpe: 19 -> 142 en el log 040151) no
	// es un cambio del jugador; uno a uno (+1 por cambio) si.
	static size_t prev_total = 0;
	const size_t  total      = tb.size() + ti.size() + tf.size();
	const bool    bulk       = prev_total == 0 || total > prev_total + 4;
	prev_total               = total;
	for (auto& r: g_nrows) {
		MenuNativoUi::Row probe;
		probe.id               = r.id;
		probe.is_bool          = false;
		const uint32_t key     = MenuNativoUi::FnvUpper(MenuNativoUi::StoreKey(probe));
		uint32_t       raw     = 0;
		int            v       = -1;
		const char*    where   = "-";
		if (probe.is_bool && find(tb, key, &raw)) {
			v     = (raw & 0xff) != 0 ? 1 : 0;
			where = "bool";
		} else if (!probe.is_bool && find(ti, key, &raw)) {
			v     = static_cast<int>(raw);
			where = "int";
		} else if (!probe.is_bool && find(tf, key, &raw)) {
			float f = 0.0f;
			std::memcpy(&f, &raw, 4);
			v     = static_cast<int>(f + 0.5f);
			where = "f";
		}
		char b[64];
		std::snprintf(b, sizeof(b), " %s=%d(%s)", r.id, v, where);
		line += b;
		if (v < 0) {
			r.absent = true;
			continue;
		}
		if (r.choices != nullptr) v = std::clamp(v, 0, r.count - 1);
		// (reescalado-vivo 4) [Ghidra: S = q[eboot+0x2f87a20], tablas +0x18 bool / +0x40 int / +0x90 float] S guarda una
		// entrada de una lista de Opciones solo cuando el jugador la cambia por primera vez (log 040151: S 142 -> 143 -> 144
		// entradas int al cambiar FILTRADO16 / NITIDEZAA; SRCALIDAD=4 aparecio sin "elegido"). Antes, el primer valor
		// visto se tomaba por el de partida y ese primer cambio se perdia en TODAS las filas del port. Ahora: una fila
		// que no estaba en S y aparece con un valor distinto del que tiene el port es un cambio.
		if (r.last < 0) {
			const int had = NIndex(r, g_edit);
			std::printf("[menu-nativo] fila %s: encontrada en S (%s) con %d%s\n", r.id, where, v,
			            r.absent && !bulk && v != had ? " -> cambio del jugador" : " (valor de partida)");
			std::fflush(stdout);
			if (r.absent && !bulk && v != had) {
				r.last = had;
			} else if (v != had && r.live != 'a' && (r.choices != nullptr || r.flag != nullptr)) {
				// (menu-recuerda, 11-30) The row's value in S is the game's saved profile's (S keeps an Options entry once
				// it was changed, and the profile keeps it), not what is in use: what settings.ini started the game with
				// (APLICAR saves every row there). The row is set to that, so the menu comes up with the remembered values.
				const bool ok = WriteRowInS(r.id, had);
				std::printf("[menu-nativo] fila %s: en S %d (perfil guardado del juego) -> %d (settings.ini, lo que esta en uso)%s\n", r.id, v, had,
				            ok ? "" : ": NO escrita");
				std::fflush(stdout);
				if (ok) v = had;
			}
		}
		// A change is a value that moves while the game runs (the first value seen is the one the entry was built with,
		// settings.ini's, or the game's own saved profile's: not applied).
		if (r.last < 0 || v == r.last) {
			r.last = v;
			continue;
		}
		r.last = v;
		if (r.live == 'a') { // "Aplicar": cualquier movimiento de su valor (en la siguiente lectura, como el boton)
			apply_due = true;
			continue;
		}
		// (menu-aplicar 3) Pending = only what differs from what is in use (log 053402: "APLICAR: SRCALIDAD=1.3" with 1.3
		// in use, IBL=completa / DESVANECER=ultra back to their value: listed, then skipped without a word).
		const char* name = r.choices == nullptr ? (v != 0 ? "si" : "no") : r.choices[v].id;
		if (InUse(r, v)) {
			r.pending = -1;
			std::printf("[menu-nativo] %s: %s elegido = el que ya esta en uso; nada pendiente\n", r.id, name);
			std::fflush(stdout);
			continue;
		}
		r.pending = v;
		if (r.live == 'v') PreviewPs5Rows(r, r.choices[v].id);
		if (r.live == 'v' || r.live == 'q' || r.live == 'u') PreviewModeMath(); // (modo-grafico base) la cuenta antes de APLICAR
		// (modo-ps5 4) Modo PS5: pendiente como las demas filas; se aplica (y reescribe las filas) al pulsar APLICAR CAMBIOS
		std::printf("[menu-nativo] %s: %s elegido%s\n", r.id, name, r.live == 'v' ? " (pendiente: se aplica con APLICAR CAMBIOS)" : "");
		std::fflush(stdout);
	}
	if (apply_now) {
		std::string list;
		for (const auto& r: g_nrows)
			if (r.pending >= 0 && r.choices != nullptr) list += std::string(" ") + r.id + "=" + r.choices[r.pending].id;
		std::printf("[menu-nativo] APLICAR:%s\n", list.empty() ? " nada pendiente" : list.c_str());
		std::fflush(stdout);
	}
	const std::string        apply_before = apply_now ? SettingsText(g_edit) : std::string(); // (reescalado-vivo 10)
	const std::string        up_before    = apply_now ? UpscalerName() : std::string();
	std::vector<std::string> notes; // (menu-aplicar 3) the notice on screen
	const uint32_t           res_before_w = Loader::DemonsSoulsRenderSize::RenderWidthNow(), res_before_h = Loader::DemonsSoulsRenderSize::RenderHeightNow();
	bool                     res_changed = false;
	std::string              up_name; // (the upscaler just chosen: UpscalerKind() takes it at the next upscale)
	for (auto& r: g_nrows) {
		if (!apply_now || r.pending < 0) continue;
		const int v = r.pending;
		r.pending   = -1;
		if (InUse(r, v)) { // (in use by now, e.g. through another row applied before it)
			std::printf("[menu-nativo] %s=%s: ya en uso, sin cambio\n", r.id, r.choices == nullptr ? (v != 0 ? "si" : "no") : r.choices[v].id);
			std::fflush(stdout);
			continue;
		}
		if (Ajuste::EnVivo() && r.choices != nullptr && VivoFila(r, v)) { // (menu-22) se aplica abajo, todo junto
			notes.push_back(I18n::T(r.es) + std::string(": ") + (r.live == 's' ? r.choices[v].label : I18n::T(r.choices[v].label)));
			changed_any = true;
			if (r.live != 'g') res_changed = true;
			if (r.live == 'u') up_name = I18n::T(r.choices[v].label);
			std::printf("[menu-nativo] %s -> %s (en vivo)\n", r.id, r.choices[v].id);
			std::fflush(stdout);
			continue;
		}
		if (r.live == 's' && !PantallaVivo()) { // (menu-simple, 11-30) Resolución de pantalla: bloqueada (se cambia en el lanzador)
			std::printf("[menu-nativo] PANTALLA: bloqueada (se cambia en el lanzador; KYTY_PANTALLA_VIVO=1 en vivo); nada aplicado\n");
			std::fflush(stdout);
			continue;
		}
		if (r.live == 's') { // (pantalla-vivo 2) en vivo, de 360 a la altura del arranque
			namespace RS = Loader::DemonsSoulsRenderSize;
			const uint32_t h      = ScreenHeightOf(r.choices[v].id);
			const uint32_t ow     = RS::GameOutputWidth(), oh = RS::GameOutputHeight();
			const uint32_t r3d    = RS::RenderHeightNow();
			const uint64_t vram0  = GestorMem::Uso(GestorMem::Vram);
			const char*    why    = h != 0 ? RS::SetOutputSizeLive(h) : "altura desconocida";
			bool           ok     = why == nullptr;
			// The game rebuilds its frame targets only on a mode change (renderer+0x3c): SetRenderHeightLive makes it stale,
			// with the 3D kept at the same ratio of the new output (the Calidad in use).
			uint32_t hh = 0;
			if (ok && oh != 0 && RS::GameOutputHeight() != oh) {
				hh = static_cast<uint32_t>(std::lround(static_cast<double>(r3d) * RS::GameOutputHeight() / oh / 2.0)) * 2u;
				ok = RS::SetRenderHeightLive(hh, 0);
				if (ok) g_res_measure = 8, g_res_worst = 0.0, g_res_last = std::chrono::steady_clock::now(), res_changed = true;
			}
			if (ok && !g_rt.launched.fullscreen) (void)Libs::Graphics::WindowRequestSize(RS::GameOutputWidth(), RS::GameOutputHeight());
			if (ok && !g_rt.launched.fullscreen) g_edit.width = static_cast<int>(RS::GameOutputWidth()), g_edit.height = static_cast<int>(RS::GameOutputHeight());
			else if (ok) g_edit.resolution = r.choices[v].id;
			std::printf("[pantalla-vivo] PANTALLA %s: salida %ux%u -> %ux%u, 3D %u -> %u, %s; recreado: render targets del juego en su "
			            "sitio (FUN_0090a600 -> FUN_0090c430 -> FUN_00917c30/FUN_009168e0), contexto del reescalador (g_output_live), "
			            "%s; VRAM antes %llu MiB (despues: linea [reescalado-vivo] del recolector, canal 1)\n",
			            r.choices[v].id, ow, oh, RS::GameOutputWidth(), RS::GameOutputHeight(), r3d, hh != 0 ? hh : r3d,
			            ok ? "aplicado" : (why != nullptr ? why : "NO aplicado"),
			            g_rt.launched.fullscreen ? "swapchain sigue a la pantalla (el presentador escala)" : "ventana y swapchain al tamano nuevo",
			            static_cast<unsigned long long>(vram0 / (1024ull * 1024ull)));
			std::fflush(stdout);
			if (!ok) notes.push_back(I18n::T(r.es) + std::string(": ") + I18n::T("NO aplicado"));
			else notes.push_back(I18n::T(r.es) + std::string(": ") + r.choices[v].label);
			continue;
		}
		if (r.choices != nullptr) notes.push_back(I18n::T(r.es) + std::string(": ") + I18n::T(r.choices[v].label));
		else notes.push_back(I18n::T(r.es) + std::string(": ") + (v != 0 ? I18n::T("Sí") : I18n::T("No")));
		if (r.live == 'u') { // (Reescalador: the same quality in the new family; the next start)
			const std::string want = r.choices[v].id;
			double            ratio = 1.5;
			for (int i = 0; i < kResModeCount; i++)
				if (g_edit.res == kResModes[i].id && kResModes[i].upscaler[0] != '\0') ratio = kResModes[i].value;
			const std::string res_was = g_edit.res; // (modo-grafico 3d)
			if (want == "nativo") {
				g_edit.res = "nativo";
			} else {
				double best = 1e9;
				for (int i = 0; i < kResModeCount; i++)
					if (want == kResModes[i].upscaler && std::strstr(kResModes[i].id, "dinamico") == nullptr) {
						const double d = std::fabs(kResModes[i].value - ratio);
						if (d < best) best = d, g_edit.res = kResModes[i].id;
					}
			}
			Res3DChosen(&g_edit, res_was, "menu del juego");
			changed_any = true;
			// (reescalado-vivo) Live: "Sin reescalador" = the game's TAA from its next render job; an upscaler = the PS5 Pro
			// path's upscaler on again and that upscaler from the next upscale (history reset). DLSS: the 3D at NGX's
			// optimal size for the quality in use (another upscaler's size, e.g. 854x480, can be in no DLSS mode's range).
			const int  kind     = UpscalerKindOf(want);
			const bool game_on  = kind != 0;
			const bool path_ok  = Loader::DemonsSoulsSuperResolution::SetGameUpscaler(game_on);
			if (path_ok) res_changed = true, up_name = I18n::T(r.choices[v].label); // (menu-aplicar 3) the notice's line
			else notes.back() += I18n::T(" (NO aplicado)");
			if (kind != 0) Libs::Graphics::FrameGen::SetUpscalerLive(kind);
			uint32_t   size_note = 0;
			if (kind == 1 && path_ok) {
				uint32_t       w = 0, hh = 0;
				// (reescalado-vivo 6) The launcher's 3D for that ratio (ds-settings.cpp LauncherRenderHeight), not NGX's table.
				hh = static_cast<uint32_t>(LauncherRenderHeight("dlss", std::max(1.0, ratio), static_cast<int>(SrDisplayHeight()), true));
				hh = ModeRender3D("dlss", ratio, hh); // (modo-grafico final) modo / ratio
				std::printf("[reescalado-vivo] DLSS como el lanzador: ratio %.2f, salida %u -> 3D %u\n", std::max(1.0, ratio), SrDisplayHeight(), hh);
				// (pantalla 1) NGX's width for that height (856x480 was outside ultra performance's range: no DLSS).
				if (uint32_t dw = 0, dh = 0; Libs::Graphics::FrameGen::DlssLiveRenderSize(std::max(1.0, ratio), &dw, &dh, Loader::DemonsSoulsRenderSize::GameOutputWidth(),
				                                                                         Loader::DemonsSoulsRenderSize::GameOutputHeight()) && dh == hh) w = dw;
				if (hh != 0 && Loader::DemonsSoulsRenderSize::SetRenderHeightLive(hh, w)) {
					size_note = hh;
					g_res_measure = 8, g_res_worst = 0.0, g_res_last = std::chrono::steady_clock::now();
				}
			} else if (path_ok) {
				// (reescalado-vivo 10) FSR / XeSS: the launcher's 3D for the preset just saved (g_edit.res), as at start; before,
				// the 3D stayed where it was (e.g. 1440 from "nativo": XeSS at ratio 1 while settings.ini said Calidad).
				// Sin reescalador: the output's height (the TAA of the game at a reduced 3D was a blurry image).
				double r2 = 1.0;
				for (int i = 0; i < kResModeCount; i++)
					if (g_edit.res == kResModes[i].id && kResModes[i].upscaler[0] != '\0') r2 = kResModes[i].value;
				const uint32_t hh0 = kind == 0 ? SrDisplayHeight()
				                               : static_cast<uint32_t>(LauncherRenderHeight(want, std::max(1.0, r2), static_cast<int>(SrDisplayHeight()), g_rt.pc.nvidia));
				const uint32_t hh  = ModeRender3D(kind == 0 ? std::string() : want, kind == 0 ? 1.0 : r2, hh0); // (modo-grafico final)
				if (hh != 0 && hh != Loader::DemonsSoulsRenderSize::RenderHeightNow() && Loader::DemonsSoulsRenderSize::SetRenderHeightLive(hh, 0)) {
					size_note = hh;
					g_res_measure = 8, g_res_worst = 0.0, g_res_last = std::chrono::steady_clock::now();
				}
			}
			std::printf("[reescalado-vivo] REESCALADOR %s: %s%s (guardado tambien para el proximo inicio, res=%s)\n", want.c_str(),
			            !path_ok ? "NO aplicado: la ruta del reescalador del juego no esta instalada (sin la comparacion de altura)"
			            : kind == 0 ? "TAA del juego desde su proximo trabajo de render (como sin reescalador en el lanzador)"
			                        : "ruta PS5 Pro del juego con ese reescalador desde la proxima llamada, historia reiniciada",
			            size_note != 0 ? (", 3D a " + std::to_string(size_note) + (kind == 1 ? " (tamano optimo de DLSS)" : " (la salida)")).c_str() : "", g_edit.res.c_str());
			std::fflush(stdout);
			continue;
		}
		if (r.live == 'v') { // (modo-ps5) every setting of the PS5's mode, live where the port can
			const std::string mode = r.choices[v].id;
			ApplyPs5Mode(&g_edit, mode, "menu del juego");
			changed_any = true;
			if (mode != "personalizado") {
				g_cv_active = g_cv_dirty = true; // the game's render convars (detail, IBL, tessellation, shadows, LOD...)
				EmuApply(g_edit);                // filtering, texture sharpness, texture size
				for (auto& o: g_nrows)           // the game's post-processing switches
					if (o.live_bool >= 0 && o.flag != nullptr) g_bools[static_cast<size_t>(o.live_bool)].want = g_edit.*(o.flag) ? 1 : 0;
				// (reescalado del jugador) ni reescalador, ni 3D, ni frame generation, ni tope de FPS, ni Modo Souls: los del jugador.
				PortLive::rt_off = LiveRtOff(g_rt.launched, g_edit); // (modo-ps5 2) RT sin equivalente en PS5: apagado al momento
				// The other rows of the menu show the new values (S written, not taken for the player's change).
				for (auto& o: g_nrows) {
					// (a row the player also moved in this press keeps its pending value: applied after this one, it wins)
					if (&o == &r || o.pending >= 0 || o.live == 'a' || o.live == 's' || o.live == 'q' || (o.choices == nullptr && o.flag == nullptr)) continue;
					const int  want = NIndex(o, g_edit);
					const bool ok   = WriteRowInS(o.id, want);
					if (ok) o.last = want;
				}
				if (!VivoTamano()) { // (modo-grafico 4k, 09/12) la 3D fija del modo, en vivo, sin recortarla a la pantalla: el frame del juego tras su
					// reescalador sube a 3840x2160 (como el lanzador) si el arranque lo permite (SetOutputSizeLive llega hasta
					// la altura del arranque); si no, en el proximo inicio (el lanzador ya lo pone a 2160 con modo).
					namespace RS = Loader::DemonsSoulsRenderSize;
					// (modo-grafico base, 10/12) salida del reescalador = la base del modo, al momento
					// (SetOutputSizeLive; KYTY_PANTALLA_VIVO=1 por defecto desde el lanzador, maximo 2160 con modo).
					const char*    why_out = "";
					const uint32_t scr     = RS::g_swapchain_height.load();
					const uint32_t tgt     = static_cast<uint32_t>(std::min(2160, g_edit.render3d));
					const uint32_t out0    = SrDisplayHeight();
					if (g_edit.render3d > 0 && tgt != out0) {
						why_out = RS::SetOutputSizeLive(tgt);
						std::printf("[reescalado-vivo] salida del reescalador %u -> %u (modo %s, pantalla %u): %s\n", out0, tgt, mode.c_str(), scr,
						            why_out == nullptr ? "aplicada" : why_out);
					}
					bool           lim = false;
					const uint32_t out = SrDisplayHeight();
					const int      f   = Fixed3DAt(g_edit, static_cast<int>(out), &lim);
					const std::string fam0 = ResFamily(g_edit.res);
					double         rq  = 1.0;
					for (int i = 0; i < kResModeCount; i++)
						if (g_edit.res == kResModes[i].id && kResModes[i].upscaler[0] != '\0') rq = kResModes[i].value;
					uint32_t       hh  = f > 0 ? ModeRender3D(fam0 == "nativo" ? std::string() : fam0, rq, 0) : 0, w = 0;
					const uint32_t r0  = Loader::DemonsSoulsRenderSize::RenderHeightNow();
					if (hh != 0 && DlssSession()) {
						if (uint32_t dw = 0, dh = 0; Libs::Graphics::FrameGen::DlssLiveRenderSize(static_cast<double>(out) / hh, &dw, &dh, Loader::DemonsSoulsRenderSize::GameOutputWidth(),
						                                                                          Loader::DemonsSoulsRenderSize::GameOutputHeight()) && dh == hh) w = dw;
					}
					const bool ok = hh != 0 && (hh != r0 || why_out == nullptr) && Loader::DemonsSoulsRenderSize::SetRenderHeightLive(hh, w);
					if (ok) g_res_measure = 8, g_res_worst = 0.0, g_res_last = std::chrono::steady_clock::now(), res_changed = true;
					std::printf("[reescalado-vivo] MODOPS5 %s: base %d, salida %u -> %u, 3D %u -> %u%s (%s)\n", mode.c_str(), g_edit.render3d, out0, out, r0, hh,
					            lim ? ": por encima de 4K, a 2160" : "", hh == 0 ? "el modo no fija 3D" : ok ? "aplicada" : hh == r0 ? "ya en uso" : "NO aplicada");
					if (hh != 0) {
						const auto sh = static_cast<int>(RS::g_swapchain_height.load());
						const std::string fam = ResFamily(g_edit.res);
						std::printf("[modo-ps5] 3D %ux%u -> reescalador %s -> %ux%u (salida) -> pantalla %dx%d\n",
						            static_cast<uint32_t>(std::lround(hh * 16.0 / 9.0 / 2.0)) * 2u, hh,
						            fam == "nativo" ? "TAA del juego" : (fam + (hh >= out ? " (DLAA/AA nativo)" : "")).c_str(),
						            static_cast<uint32_t>(std::lround(out * 16.0 / 9.0 / 2.0)) * 2u, out,
						            static_cast<int>(std::lround(sh * 16.0 / 9.0 / 2.0)) * 2, sh);
					}
				}
				if (VivoTamano()) res_changed = true; // (menu-22: la salida y la 3D del modo las pone Ajuste::Aplicar)
				else { // (12-10 c) lo REAL tras el cambio, leido del renderizador (no del modo); la fila Pantalla a la salida real
					namespace RS = Loader::DemonsSoulsRenderSize;
					const uint32_t ow = RS::GameOutputWidth(), oh = SrDisplayHeight();
					if (g_edit.render3d > 0 && ow != 0 && RS::GameOutputHeight() != 0) {
						if (g_rt.launched.fullscreen) g_edit.resolution = std::to_string(ow) + "x" + std::to_string(RS::GameOutputHeight());
						else g_edit.width = static_cast<int>(ow), g_edit.height = static_cast<int>(RS::GameOutputHeight());
					}
					if (NRow* ps = RowOf('s'); ps != nullptr && ps->choices != nullptr) {
						const int want = NIndex(*ps, g_edit);
						if (WriteRowInS(ps->id, want)) ps->last = want;
						ps->pending = -1;
					}
					std::printf("[modo-vivo] modo %s -> 3D real %ux%u, salida reescalador %ux%u%s\n", mode.c_str(), RS::RenderWidthNow(), RS::RenderHeightNow(), ow, oh,
					            g_edit.render3d > 0 ? "" : " (este modo no toca la resolucion: la del jugador)");
				}
				std::printf("[menu-nativo] MODOPS5 %s: convars, efectos, 3D del modo y filas con APLICAR (rt_off=%d); reescalador, FG, tope de FPS y Modo Souls los del "
				            "jugador; reinicio: nada\n", mode.c_str(), PortLive::rt_off.load());
			} else {
				std::printf("[menu-nativo] MODOPS5 personalizado: los ajustes se quedan como estan\n");
			}
			std::fflush(stdout);
			continue;
		}
		if (r.live == 'p') { // (reescalado-vivo 3) Modelo DLSS: al momento con DLSS (frame-gen.cpp rehace sus opciones)
			g_edit.dlss_preset = r.choices[v].id;
			Libs::Graphics::FrameGen::SetDlssPresetLive(r.choices[v].id);
			changed_any = true;
			std::printf("[reescalado-vivo] MODELODLSS %s: %s (guardado tambien para el proximo inicio)\n", r.choices[v].id,
			            DlssSession() ? "DLSS rehace sus opciones en la proxima llamada, historia reiniciada"
			                          : "se usara cuando el reescalador sea DLSS");
			std::fflush(stdout);
			continue;
		}
		if (r.live == 'g') { // (reescalado-vivo 3) Frame generation
			const std::string id = r.choices[v].id;
			if (r.choices == kFgFija) {
				std::printf("[reescalado-vivo] FRAMEGEN: fija x2 (Equipo modesto / Modo Souls), sin cambios\n");
			} else if (r.choices == kFg60) { // (modo-60)
				std::printf("[reescalado-vivo] FRAMEGEN: 60 FPS clasico (se cambia en el lanzador o en F1, al reiniciar); sin cambios\n");
			} else if (r.choices == kFgNueva) {
				std::printf("[reescalado-vivo] FRAMEGEN: bloqueada (no se lanzo con FG: se elige en el lanzador); nada aplicado\n");
			} else {
				const int gen = std::atoi(id.c_str());
				Libs::Graphics::FrameGen::SetFrameGenUserOff(gen == 0);
				if (gen > 0 && r.choices == kFgDlss) {
					g_fg_live             = gen;
					PortLive::fg_generate = gen;
				}
				// (reescalado-vivo 4) Tambien para el proximo inicio, con la clave del lanzador (framegen=).
				g_edit.framegen = gen == 0 ? std::string("sin-fg") : r.choices == kFgDlss ? "dlss-x" + std::to_string(gen + 1) : FgLaunched();
				changed_any     = true;
				std::printf("[reescalado-vivo] FRAMEGEN %s: %s (lanzada %s; al momento, sus recursos se quedan; framegen=%s guardado para el proximo inicio)\n", id.c_str(),
				            gen == 0 ? "apagada" : r.choices == kFgDlss ? ("DLSS x" + std::to_string(gen + 1)).c_str() : "encendida",
				            FgLaunched().c_str(), g_edit.framegen.c_str());
			}
			std::fflush(stdout);
			continue;
		}
		if (r.live == 'q') { // (Calidad del reescalado: the 3D, live; and the preset of that ratio for the next start)
			{ // (kept for the next start: the same upscaler's preset of that ratio, as the launcher's)
				// (menu-recuerda, 11-30) The nearest ratio of the family: an exact match (+-0.01) lost 1.5 with DLSS (its
				// Calidad is 1.333), 1.72 with XeSS / FSR 4 (1.7) and 3.0 with XeSS: applied live, never saved.
				const std::string up   = ResFamily(g_edit.res);
				const double      want = std::atof(r.choices[v].id);
				double            best = 1e9;
				for (int i = 0; i < kResModeCount; i++)
					if (up != "nativo" && kResModes[i].upscaler[0] != '\0' && up == kResModes[i].upscaler &&
					    std::strstr(kResModes[i].id, "dinamico") == nullptr && std::strcmp(kResModes[i].id, "fsr-900") != 0 &&
					    std::fabs(kResModes[i].value - want) < best) {
						best        = std::fabs(kResModes[i].value - want);
						g_edit.res  = kResModes[i].id;
						changed_any = true;
					}
			}
			// (reescalado-vivo 6) The 3D the launcher gives for that ratio and this upscaler (LauncherRenderHeight:
			// lround(output / ratio), DLSS's valid heights), the width by the game's aspect.
			const std::string up       = ResFamily(g_edit.res);
			const double      ratio    = std::atof(r.choices[v].id);
			const uint32_t    before_h = Loader::DemonsSoulsRenderSize::RenderHeightNow();
			uint32_t          w = 0, hh = static_cast<uint32_t>(LauncherRenderHeight(up, ratio, static_cast<int>(SrDisplayHeight()), g_rt.pc.nvidia));
			// (modo-grafico 3d) Con un modo puesto la calidad del reescalador no cambia la 3D: manda la del modo.
			if (g_edit.render3d > 0) {
				hh = ModeRender3D(up, ratio, hh); // (modo-grafico final) modo / ratio
				std::printf("[modo-ps5] SRCALIDAD con modo %s: %d / ratio %.4g -> 3D %u\n", g_edit.ps5_mode.c_str(), g_edit.render3d, ratio, hh);
			}
			std::printf("[reescalado-vivo] SRCALIDAD %s como el lanzador (%s): salida %u -> 3D %u\n", r.choices[v].id, up.c_str(), SrDisplayHeight(), hh);
			// (pantalla 1, log 20261130-060315-726) Ultra rendimiento with DLSS: 3D 480 of 1440, the game's aspect gave
			// 856x480, outside NGX's range for ultra performance ("outside what DLSS takes in this mode": the image
			// stretched without DLSS until the next change - the "delayed" upscaling). With DLSS the width is NGX's
			// optimal one for that height (DlssLiveRenderSize, frame-gen.cpp) when its height is the launcher's.
			if (DlssSession()) {
				uint32_t dw = 0, dh = 0;
				if (Libs::Graphics::FrameGen::DlssLiveRenderSize(ratio, &dw, &dh, Loader::DemonsSoulsRenderSize::GameOutputWidth(),
				                                                   Loader::DemonsSoulsRenderSize::GameOutputHeight()) && dh == hh && dw != 0) w = dw;
			}
			const auto t0 = std::chrono::steady_clock::now();
			const bool ok = Loader::DemonsSoulsRenderSize::SetRenderHeightLive(hh, w);
			std::printf("[reescalado-vivo] %s %s: altura %u -> %u%s, %s (%.2f ms; LOD bias sigue a la altura nueva, jitter del "
			            "juego en NDC por el tamano nuevo)\n",
			            r.id, r.choices[v].id, before_h, hh, w != 0 ? (" (ancho de NGX " + std::to_string(w) + ")").c_str() : "",
			            ok ? "aplicado" : "NO aplicado", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
			std::fflush(stdout);
			if (ok) {
				g_res_measure = 8, g_res_worst = 0.0, g_res_last = std::chrono::steady_clock::now();
				res_changed   = true;
			} else {
				notes.back() += I18n::T(" (NO aplicado)");
			}
			continue;
		}
		if (r.choices == nullptr && r.flag == nullptr) continue;
		if (r.choices == nullptr) g_edit.*(r.flag) = v != 0;
		else g_edit.*(r.str) = r.choices[v].id;
		if (r.live_bool >= 0) g_bools[static_cast<size_t>(r.live_bool)].want = v;
		if (r.live == 'c') g_cv_active = g_cv_dirty = true;
		if (r.live == 'e') EmuApply(g_edit);
		changed_any = true;
		std::printf("[menu-nativo] %s -> %s (%s)\n", r.id, r.choices == nullptr ? (v != 0 ? "si" : "no") : r.choices[v].id,
		            r.live_bool >= 0 || r.live != 0 ? "al momento" : "guardado; al reiniciar");
		std::fflush(stdout);
	}
	if (apply_now && Ajuste::EnVivo()) { // (menu-22) resolucion, reescalador, FG, ritmo: el plan entero, de una vez
		if (changed_any) {
			Ps5TrackEdits(&g_edit, "menu del juego");
			(void)Ajuste::Aplicar("menu del juego", &notes);
		}
		FilasEnUso();
	}
	if (apply_now) { // (menu-aplicar 3) the rows of the 3D show what is in use; the notice says what was done
		if (res_changed && !VivoTamano()) SyncQualityRow();
		if (NRow* m = RowOf('v'); m != nullptr && m->pending < 0) { // (modo-ps5 2) Modo PS5 = Ps5ModeOf: Personalizado si algo difiere
			const int want = NIndex(*m, g_edit);
			if (WriteRowInS(m->id, want)) m->last = want;
		}
		// (pantalla 1) Always first: Pantalla WxH, 3D WxH and the upscaler (in use now; the next start's when the screen
		// resolution was changed), then what this press changed.
		if (notes.empty()) notes.push_back(I18n::T("Nada que aplicar: lo elegido ya está en uso."));
		std::vector<std::string> head;
		const std::string up = !up_name.empty() ? up_name : UpscalerName();
		const std::string d3 = SizeText(Loader::DemonsSoulsRenderSize::RenderWidthNow(), Loader::DemonsSoulsRenderSize::RenderHeightNow());
		head.push_back(I18n::T("Pantalla") + std::string(": ") + OutputText());
		head.push_back(I18n::T("3D") + std::string(": ") + (res_changed ? SizeText(res_before_w, res_before_h) + " -> " : std::string()) + d3);
		head.push_back(I18n::T("Reescalador") + std::string(": ") + up);
		if (!g_screen_pending.empty()) { // (the next start: the launcher's output and its 3D for the Calidad in use)
			const int out_h = OutputHeight(g_edit, g_rt.pc);
			int       out_w = 0, hh = 0;
			if (std::sscanf(g_screen_pending.c_str(), "%dx%d", &out_w, &hh) != 2) out_w = g_rt.pc.screen_w;
			if (out_w <= 0) out_w = static_cast<int>(std::lround(out_h * 16.0 / 9.0));
			double ratio = 1.0;
			for (int i = 0; i < kResModeCount; i++)
				if (g_edit.res == kResModes[i].id && kResModes[i].upscaler[0] != '\0') ratio = kResModes[i].value;
			const std::string fam  = ResFamily(g_edit.res);
			const int         h3d  = fam == "nativo" ? out_h : LauncherRenderHeight(fam, ratio, out_h, g_rt.pc.nvidia);
			const auto        size = Loader::DemonsSoulsRenderSize::RenderSizeFor(static_cast<uint32_t>(std::max(h3d, 0)));
			head[0] += "  ->  " + SizeText(static_cast<uint32_t>(out_w), static_cast<uint32_t>(out_h));
			head[1] += "  ->  " + (size.height != 0 ? SizeText(size.width, size.height) : std::to_string(h3d) + "p");
			head.push_back(I18n::T("Resolución de pantalla: se aplica al reiniciar"));
		}
		for (const auto& l: head) std::printf("[menu-nativo] en pantalla: %s\n", l.c_str());
		{ // (reescalado-vivo 10) Una linea por APLICAR: que cambio de verdad, todos los ajustes antes -> despues.
			const auto kv = [](const std::string& text) {
				std::map<std::string, std::string> m;
				std::istringstream                 in(text);
				for (std::string l; std::getline(in, l);)
					if (!l.empty() && l[0] != ';' && l[0] != '[')
						if (const auto eq = l.find('='); eq != std::string::npos) m[l.substr(0, eq)] = l.substr(eq + 1);
				return m;
			};
			const auto  a = kv(apply_before), b = kv(SettingsText(g_edit));
			std::string diff;
			for (const auto& [k, val]: b)
				if (const auto it = a.find(k); it == a.end() || it->second != val) diff += " " + k + ": " + (it == a.end() ? "-" : it->second) + " -> " + val + ";";
			// (fuga-reescalado, log 20261210-012219-459: "salida 0x0; ratio 0.000") Sin salida puesta por el lanzador
			// GameOutput* es 0: la de la pantalla (SrDisplayHeight / OutputText), como el aviso. Solo el log; no era fuga.
			const uint32_t oh = SrDisplayHeight();
			const uint32_t ow = Loader::DemonsSoulsRenderSize::GameOutputWidth() != 0 ? Loader::DemonsSoulsRenderSize::GameOutputWidth()
			                                                                          : static_cast<uint32_t>(std::lround(oh * 16.0 / 9.0));
			const uint32_t nw = Loader::DemonsSoulsRenderSize::RenderWidthNow(), nh = Loader::DemonsSoulsRenderSize::RenderHeightNow();
			std::printf("[aplicar-resumen] modo PS5 %s; reescalador %s -> %s; 3D %ux%u -> %ux%u; salida %ux%u; ratio %.3f; recursos recreados: %s; "
			            "LOD de modelos: sin cambio (el del arranque); reinicio: %s; ajustes cambiados:%s\n",
			            Ps5ModeOf(g_edit).c_str(), up_before.c_str(), up.c_str(), res_before_w, res_before_h, nw, nh, ow, oh, nh != 0 ? static_cast<double>(oh) / nh : 0.0,
			            res_changed ? "si (render targets del juego en el proximo fotograma, historia del reescalador reiniciada)" : "no",
			            g_screen_pending.empty() ? "nada" : "resolucion de pantalla", diff.empty() ? " ninguno" : diff.c_str());
			std::fflush(stdout);
		}
		notes.insert(notes.begin(), head.begin(), head.end());
		Notice(I18n::T("Cambios aplicados"), notes);
		std::printf("[menu-nativo] aviso en pantalla (%d s): %zu linea(s)\n", static_cast<int>(kNoticeSeconds), notes.size());
		std::fflush(stdout);
	}
	Ps5TrackEdits(&g_edit, "menu del juego");
	if (apply_now) g_live_applied = true; // (overlay-vivo) // (modo-grafico manda) solo una fila de calidad cambiada a mano lo saca del modo
	CvApply(changed_any);
	for (const auto& b: g_bools) // (a live switch the game resets at an area load is written again)
		if (b.want >= 0) {
			TickConvars();
			break;
		}
	if (changed_any) {
		ApplyLive(g_edit);
		// (menu-recuerda, 11-30) What APLICAR writes to settings.ini (the launcher's keys), said in the log.
		const auto keys = [](const std::string& text) {
			std::map<std::string, std::string> m;
			std::istringstream                 in(text);
			for (std::string l; std::getline(in, l);)
				if (!l.empty() && l[0] != ';' && l[0] != '[')
					if (const auto eq = l.find('='); eq != std::string::npos) m[l.substr(0, eq)] = l.substr(eq + 1);
			return m;
		};
		const auto  was = keys(SettingsText(g_saved)), is = keys(SettingsText(g_edit));
		std::string list;
		for (const auto& [k, val]: is)
			if (const auto it = was.find(k); it == was.end() || it->second != val) list += " " + k + "=" + val;
		SaveChanged(true);
		const bool saved = SettingsText(g_saved) == SettingsText(g_edit);
		std::printf("[menu-nativo] guardado en settings.ini:%s%s\n", list.empty() ? " (nada nuevo: ya estaba)" : list.c_str(),
		            saved ? "" : " -- NO GUARDADO (settings.ini no se pudo escribir)");
		std::fflush(stdout);
	}
	static std::string last_line;
	// (menufix 12-17) Tambien cuando cambia el tamano de S (perfil de Opciones cargado: 20 -> 96/143 entradas), para ver en
	// el log si el juego llega a cargar su perfil y si las filas del port entran en S al cambiarlas en el menu.
	line += " [" + std::to_string(tb.size()) + "/" + std::to_string(tf.size()) + "/" + std::to_string(ti.size()) + "]";
	if (!dumped || line != last_line) { // (validation of the first test: S's tables and our keys)
		std::printf("[menu-nativo] S 0x%llx: bool %zu, f %zu, int %zu entradas; las del port:%s\n", static_cast<unsigned long long>(s),
		            tb.size(), tf.size(), ti.size(), line.c_str());
		if (!dumped) {
			std::string keys;
			for (const auto* t: {&tb, &tf, &ti}) {
				keys += " |";
				for (const auto& e: *t) {
					char b[32];
					std::snprintf(b, sizeof(b), " %08x=%x", e.key, e.value);
					keys += b;
				}
			}
			std::printf("[menu-nativo] S tablas (bool +0x18 | float +0x90 | int +0x40):%s\n", keys.c_str());
		}
		std::fflush(stdout);
		dumped    = true;
		last_line = line;
	}
}

} // namespace MenuNativo

