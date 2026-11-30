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
// L3 / F3 gives it the focus (then the game gets no input), Circle / Esc gives the focus back to the game's list.
//
// Game settings changed live [Ghidra, registrations FUN_00944dc0 / 0095c140 / 00920080 / 0094c570:
// FUN_00450a20(convar, name, *(0x26d22f0) + off)]: the render-config object q[eboot+0x26d22f0] (as rtx1-convars.h, whose
// Plausible() check is reused), bool slots r_enableSpotShadows +0xf0, r_contactShadowsEnabled +0x91, fog_enable +0x8e0,
// r_bloomEnable +0xa50, r_vignetteEnable +0xa70. A value chosen here is written again whenever the game puts its own back
// (an area load), and kept in settings.ini (ajustes_juego, the launcher's "Ajustes del juego") for the next start.
// Resolution, upscaler, DLSS model and frame generation mode: saved, applied at the next start (the port has no swapchain /
// render-target rebuild); sharpness, fps cap and the fixed DLSS-G multiplier: live (ApplyLive / PortLive).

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
			std::printf("[menu-nativo] activo: panel del port sobre el menu del juego (F3 / L3 con el menu del juego abierto)\n");
			std::fflush(stdout);
		}
		return e;
	}();
	return on;
}

std::atomic<bool> g_game_menu {false}; // UIManager::HasOpenMenus
std::atomic<bool> g_shown {false};     // the panel has the focus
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
		if (k == SDLK_F3) {
			if (e.key.repeat == 0 && (shown || g_options.load())) Show(!shown);
			return shown || g_options.load();
		}
		if (!shown) return false;
		if (k == SDLK_F1 || k == SDLK_F2) { // F1 / F2: the port's full menu instead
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
		if (FixedFg(s)) r.opts.push_back({s.framegen, I18n::T("Fija (Modo Souls): AMD x2")});
		else
			for (const char* id: {"sin-fg", "amd-x2", "amd-x3", "amd-x4", "amd-dinamico", "dlss-x2", "dlss-x3", "dlss-x4", "dlss-dinamico"})
				if (g_rt.pc.nvidia || std::strncmp(id, "dlss", 4) != 0) r.opts.push_back({id, I18n::T(FrameGenLabel(id))});
		r.cur  = find(r.opts, s.framegen);
		r.kind = 4;
		rows.push_back(std::move(r));
	}
	if (const int max_gen = FixedFg(g_rt.launched) ? 0 : FixedDlssGenerated(g_rt.launched.framegen); max_gen > 1 && s.framegen == g_rt.launched.framegen) {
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
			if (s.fullscreen) s.resolution = id;
			else if (int w = 0, h = 0; std::sscanf(id.c_str(), "%dx%d", &w, &h) == 2) s.width = w, s.height = h;
			break;
		case 1: s.res = id; break;
		case 2:
			s.dlss_preset = id;
			Libs::Graphics::FrameGen::SetDlssPresetLive(id.c_str()); // (reescalado-vivo 3) al momento
			std::printf("[reescalado-vivo] Modelo DLSS %s (menu del port): al momento\n", id.c_str());
			std::fflush(stdout);
			break;
		case 3: s.sharpness = id; break;
		case 4:
			if (FixedFg(s)) return;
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
	                         : I18n::T("L3 / F3: ajustar las opciones del port");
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
// (menu-nativo-ui) Resolución 3D: the game's own render target rebuild (Loader::DemonsSoulsRenderSize::SetRenderHeightLive).
const Choice kRes3d[] = {{"720", "720p"}, {"900", "900p"}, {"1080", "1080p"}, {"1260", "1260p"}, {"1440", "1440p"},
                         {"1620", "1620p"}, {"1800", "1800p"}, {"2160", "2160p"}};
// (menu-nativo-ui) Calidad del reescalado: the upscaler's ratio (the launcher's presets), i.e. the 3D at the display's
// height over it, through the same live render size change (XeSS remakes its context when the render size changes,
// xess-sr.cpp; FSR 4 its depth target, fsr4-sr.cpp; DLSS takes the sizes every frame through Streamline).
const Choice kSrQuality[] = {{"1.0", "Nativa (AA)"}, {"1.3", "Ultra calidad"}, {"1.5", "Calidad"}, {"1.72", "Equilibrado"},
                             {"2.0", "Rendimiento"}, {"3.0", "Ultra rendimiento"}};
uint32_t SrDisplayHeight() {
	const uint32_t d = Loader::DemonsSoulsRenderSize::g_lod_display_height;
	return d != 0 ? d : 2160u;
}
// (reescalado-vivo) Reescalador: live. Every upscaler is made ready at start (KYTY_UPSCALERS_LIVE, ds-settings.cpp; DLSS's
// Streamline on NVIDIA) and the game's PS5 Pro path is always installed: the change takes the new upscaler at the next
// upscale with a history reset (frame-gen.cpp SetUpscalerLive); "Sin reescalador" is the game's own TAA from its next
// render job (demonsSoulsSuperResolution.cpp SetGameUpscaler). Also saved in settings.ini for the next start.
const Choice kUpscalers[] = {{"dlss", "DLSS"}, {"fsr4", "FSR 4"}, {"fsr", "FSR 3.1"}, {"xess", "XeSS"}, {"nativo", "Sin reescalador"}};
int UpscalerKindOf(const std::string& family) {
	return family == "dlss" ? 1 : family == "xess" ? 2 : family == "fsr" ? 3 : family == "fsr4" ? 4 : 0;
}
std::string ResFamily(const std::string& res) {
	const std::string f = res.substr(0, res.find('-'));
	return f == "dlss" || f == "fsr4" || f == "fsr" || f == "xess" ? f : std::string("nativo");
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
const Choice kFgNueva[] = {{"sin-fg", "Apagada"}, {"amd-x2", "AMD x2 (al reiniciar)"}, {"dlss-x2", "DLSS x2 (al reiniciar)"},
                           {"dlss-x3", "DLSS x3 (al reiniciar)"}, {"dlss-x4", "DLSS x4 (al reiniciar)"}};
std::string FgLaunched() { // (lo que BuildLaunch lanzo de verdad)
	const Settings& l = g_rt.launched;
	if (FixedFg(l) || l.equipo_modesto) return "amd-x2";
	if (!g_rt.pc.nvidia && l.framegen.rfind("dlss", 0) == 0) return "sin-fg";
	return l.framegen.empty() ? std::string("sin-fg") : l.framegen;
}
bool FgFija() { return FixedFg(g_rt.launched) || g_rt.launched.equipo_modesto; }
int g_res_measure = 0; // frames left to time after a render size change (NativeTick)
std::chrono::steady_clock::time_point g_res_last {};
double g_res_worst = 0.0;
NRow g_nrows[] = {
    {"REESCALADOR", "Reescalador", "DLSS (NVIDIA RTX), FSR 4, FSR 3.1, XeSS o sin reescalador (TAA del juego). Al momento.", kUpscalers, 5, nullptr, nullptr, -1, 'u'},
    {"MODELODLSS", "Modelo DLSS", "auto, K = DLSS 4, L y M = DLSS 4.5 (solo con DLSS). Al momento (DLSS se rehace, un fotograma).", kDlssPresets, kDlssPresetCount, &Settings::dlss_preset, nullptr, -1, 'p'},
    {"FRAMEGEN", "Frame generation", "Apagar / encender la generación de fotogramas y su multiplicador. Al momento (la que se lanzó).", kFgOnOff, 2, nullptr, nullptr, -1, 'g'},
    {"SRCALIDAD", "Calidad del reescalado", "Cuánto reescala DLSS, FSR o XeSS: menos calidad, más FPS. Al momento (un fotograma más lento).", kSrQuality, 6, nullptr, nullptr, -1, 'q'},
    {"RES3D", "Resolución 3D", "Altura a la que se dibuja el 3D (el reescalado la sube a tu pantalla). Al momento (un fotograma más lento).", kRes3d, 8, nullptr, nullptr, -1, 'r'},
    {"TEXTURAS", "Texturas", "Tamaño de las texturas. Al momento (las de la zona se rehacen poco a poco).", kTextureReduce, kTextureReduceCount, &Settings::texture_reduce, nullptr, -1, 'e'},
    {"SOMBRAS", "Sombras", "Calidad y alcance de las sombras. Al momento.", kShadows, kShadowCount, &Settings::shadows, nullptr, -1, 'c'},
    {"DISTANCIA", "Distancia", "Distancia de dibujado. Al momento.", kQualities, kQualityCount, &Settings::quality, nullptr, -1, 'c'},
    {"DETALLE", "Detalle", "Detalle del juego. Al momento.", kDetails, kDetailCount, &Settings::detail, nullptr, -1, 'c'},
    {"REFLEJOS", "Reflejos", "Reflejos del propio juego. Al momento.", kReflections, kReflectionCount, &Settings::reflections, nullptr, -1, 'c'},
    {"IBL", "Iluminación IBL", "Resolución de la iluminación de entorno. Al momento.", kIbl, kIblCount, &Settings::ibl, nullptr, -1, 'c'},
    {"TESELADO", "Teselado", "Relieve por teselado. Al momento.", kTess, kTessCount, &Settings::tess, nullptr, -1, 'c'},
    {"DESVANECER", "Desvanecimiento", "Distancia a la que se desvanecen los objetos. Al momento.", kReflections, kReflectionCount, &Settings::object_fade, nullptr, -1, 'c'},
    {"FILTRADO16", "Filtrado x16", "Filtrado anisotrópico x16. Al momento.", nullptr, 0, nullptr, &Settings::af16, -1, 'e'},
    {"TEXNITIDAS", "Nitidez de texturas", "Texturas nítidas con reescalado. Al momento.", kTextureSharpness, kTextureSharpnessCount, &Settings::texture_sharpness, nullptr, -1, 'e'},
    {"NITIDEZAA", "Nitidez del AA", "Nitidez del antialiasing del juego. Al momento.", kAaSharp, kAaSharpCount, &Settings::aa_sharp, nullptr, -1, 'c'},
    {"DESENFOQUE", "Desenfoque de movimiento", "Desenfoque al mover la cámara. Al momento.", nullptr, 0, nullptr, &Settings::motion_blur, 5},
    {"BLOOM", "Bloom", "Resplandor alrededor de las luces. Al momento.", nullptr, 0, nullptr, &Settings::bloom, 3},
    {"PROFUNDIDAD", "Profundidad de campo", "Desenfoque de lo lejano en escenas. Al momento.", nullptr, 0, nullptr, &Settings::dof, 7},
    {"VINETA", "Viñeta", "Bordes oscuros de la imagen. Al momento.", nullptr, 0, nullptr, &Settings::vignette, 4},
    {"ADAPTACION", "Adaptación de la vista", "La exposición se adapta a la luz. Al momento.", nullptr, 0, nullptr, &Settings::eye_adapt, 6},
};

// ---- (menu-nativo-ui) The game's own render settings behind Sombras, Detalle, Reflejos, Desvanecimiento, Nitidez del AA,
// Distancia, Iluminación IBL and Teselado, written live in the render-config object q[eboot+0x26d22f0] with the values
// ds-settings.cpp's BuildLaunch puts on the convar line (same order: reflections / fade / AA, then Detalle, then Sombras,
// then IBL / tessellation). Slots [Ghidra: registrations FUN_009260b0 (float), FUN_00431500 (int), FUN_00450a20 (bool),
// FUN_00958700 (enum; EIBLResolution table FUN_00950960: Full 0, HalfX 1, HalfY 2, HalfXY 3), in FUN_00944dc0 /
// FUN_0095c140 / FUN_00920080 / FUN_0094c570 / FUN_00973c70; readers through cfg = [pass+0x68], e.g.
// r_forceViewportHeightForPixelSizeCalc in FUN_00a11940, r_tessellationFadeOutStart in FUN_00a2a8a0].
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

std::map<std::string, std::string> CvTargets(const Settings& s) {
	std::map<std::string, std::string> t;
	const auto add = [&](const std::string& line) { // "a=1;b=2"
		size_t at = 0;
		while (at < line.size()) {
			const size_t end = std::min(line.find(';', at), line.size());
			const auto   kv  = line.substr(at, end - at);
			if (const auto eq = kv.find('='); eq != std::string::npos) t[kv.substr(0, eq)] = kv.substr(eq + 1);
			at = end + 1;
		}
	};
	// The game's own values ("de serie" levels; the factory ones in ds-settings.cpp's kGameSettings notes).
	add("r_ssrEnableOverrides=false;r_fadeOutInstanceOverDistance=15;r_aaSharpenStrengthStatic=2.5;r_aaSharpenStrengthMotion=2.5;"
	    "r_aaHistorySharpeningStrength=0.8;r_virtualGeometryNumShadowCascades=2;sunShadowMaxDistance=250;sunShadowCascadeDistance0=40;"
	    "sunShadowCascadeDistance1=250;r_contactShadowsEnabled=true;r_enableAmbientShadowing=true;r_forceViewportHeightForPixelSizeCalc=-1");
	// (11-30) [Ghidra FUN_00a11940, every frame] +0xc54 is the height in the LOD pixel-size factor (view+0x14); -1 = the
	// real 3D height. Values far from it so each level changes the LOD clearly (the old 1080..480 sat next to it).
	// (reescalado-vivo 4) Los mismos valores que el lanzador (ds-settings.cpp BuildLaunch, como la release 9912587):
	// Maximo = -1 (la altura real, el valor de fabrica de arriba), solo Ultra la sube.
	static const std::map<std::string, std::string> quality = {{"ultra", "r_forceViewportHeightForPixelSizeCalc=2160"},
	                                                           {"standard", "r_forceViewportHeightForPixelSizeCalc=-1"},
	                                                           {"high", "r_forceViewportHeightForPixelSizeCalc=1080"},
	                                                           {"low", "r_forceViewportHeightForPixelSizeCalc=720"},
	                                                           {"optimizado", "r_forceViewportHeightForPixelSizeCalc=600"},
	                                                           {"lowest", "r_forceViewportHeightForPixelSizeCalc=480"}};
	if (auto it = quality.find(s.quality); it != quality.end()) add(it->second);
	static const std::map<std::string, std::string> extra = {
	    {"refl_ultra", "r_ssrEnableOverrides=true;r_ssrMaxIterations=192;r_ssrMaxRayLength=1400;r_ssrCutoffDistance=1500"},
	    {"refl_normal", "r_ssrEnableOverrides=true;r_ssrMaxIterations=64;r_ssrMaxRayLength=600;r_ssrCutoffDistance=500"},
	    {"refl_optimizado", "r_ssrEnableOverrides=true;r_ssrMaxIterations=48;r_ssrMaxRayLength=450;r_ssrCutoffDistance=375"},
	    {"refl_bajo", "r_ssrEnableOverrides=true;r_ssrMaxIterations=32;r_ssrMaxRayLength=300;r_ssrCutoffDistance=250"},
	    {"fade_ultra", "r_fadeOutInstanceOverDistance=35"}, {"fade_normal", "r_fadeOutInstanceOverDistance=10"},
	    {"fade_optimizado", "r_fadeOutInstanceOverDistance=8"}, {"fade_bajo", "r_fadeOutInstanceOverDistance=6"},
	    {"aa_ultra", "r_aaSharpenStrengthStatic=5;r_aaSharpenStrengthMotion=5;r_aaHistorySharpeningStrength=1.0"},
	    {"aa_alto", "r_aaSharpenStrengthStatic=3.5;r_aaSharpenStrengthMotion=3.5;r_aaHistorySharpeningStrength=0.9"},
	    {"aa_optimizado", "r_aaSharpenStrengthStatic=1.6;r_aaSharpenStrengthMotion=1.6;r_aaHistorySharpeningStrength=0.6"},
	    {"aa_bajo", "r_aaSharpenStrengthStatic=1.2;r_aaSharpenStrengthMotion=1.2;r_aaHistorySharpeningStrength=0.5"},
	    {"aa_no", "r_aaSharpenStrengthStatic=0;r_aaSharpenStrengthMotion=0;r_aaHistorySharpeningStrength=0"}};
	for (const std::string& k: {"refl_" + s.reflections, "fade_" + s.object_fade, "aa_" + s.aa_sharp})
		if (auto it = extra.find(k); it != extra.end()) add(it->second);
	static const std::map<std::string, std::string> details = {
	    {"ultra", "r_virtualGeometryNumShadowCascades=4;sunShadowMaxDistance=1000;sunShadowCascadeDistance0=65;sunShadowCascadeDistance1=142;"
	              "sunShadowCascadeDistance2=300;sunShadowCascadeDistance3=1000;sunShadowLightDistance=1000;r_contactShadowsEnabled=true;"
	              "r_fadeOutInstanceOverDistance=60;r_ssrEnableOverrides=true;r_ssrMaxIterations=256;r_ssrMaxRayLength=1600;r_ssrCutoffDistance=5000"},
	    {"muy-alto", "r_virtualGeometryNumShadowCascades=2;sunShadowMaxDistance=250;sunShadowCascadeDistance0=40;sunShadowCascadeDistance1=250"},
	    {"alto", "r_virtualGeometryNumShadowCascades=2;sunShadowMaxDistance=200;sunShadowCascadeDistance0=35;sunShadowCascadeDistance1=200"},
	    {"normal", "r_virtualGeometryNumShadowCascades=2;sunShadowMaxDistance=180;sunShadowCascadeDistance0=30;sunShadowCascadeDistance1=180"},
	    {"optimizado", "r_virtualGeometryNumShadowCascades=2;sunShadowMaxDistance=150;sunShadowCascadeDistance0=28;sunShadowCascadeDistance1=150"},
	    {"bajo", "r_virtualGeometryNumShadowCascades=1;sunShadowMaxDistance=125;sunShadowCascadeDistance0=125"}};
	if (auto it = details.find(s.detail); it != details.end()) add(it->second);
	static const std::map<std::string, std::string> shadows = {
	    {"alto", "sunShadowMaxDistance=190;sunShadowLightDistance=1000"},
	    {"medio", "sunShadowMaxDistance=125;sunShadowLightDistance=1000"},
	    {"optimizado", "sunShadowMaxDistance=90;sunShadowLightDistance=1000;r_enableAmbientShadowing=false"},
	    {"bajo", "r_virtualGeometryNumShadowCascades=1;sunShadowMaxDistance=15;sunShadowCascadeDistance0=15;sunShadowLightDistance=1000;"
	              "r_enableAmbientShadowing=false;r_enableSpotShadows=false;r_contactShadowsEnabled=false"},
	    {"muy-bajo", kShadowsMuyBajo}}; // (sombras-muy-bajo) ds-settings.cpp
	if (auto it = shadows.find(s.shadows); it != shadows.end()) add(it->second);
	else t["r_enableSpotShadows"] = GameSettingLevel(s, "gs_spot") == 1 ? "false" : "true"; // (Ajustes del juego's choice)
	if (s.shadows != "bajo" && s.shadows != "muy-bajo" && t.count("r_enableSpotShadows") == 0) t["r_enableSpotShadows"] = GameSettingLevel(s, "gs_spot") == 1 ? "false" : "true";
	static const std::map<std::string, std::string> tess = {
	    {"no", "r_tessellationEnable=false"},
	    {"muy-bajo", "r_tessellationEnable=true;r_tessellationDensity=3.0;r_tessellationSmallestEdgeLength=0.10;r_tessellationFadeOutStart=5.0;r_tessellationFadeOutRange=2.0;r_tessellationDisplacementScale=0.5"},
	    {"bajo", "r_tessellationEnable=true;r_tessellationDensity=5.0;r_tessellationSmallestEdgeLength=0.06;r_tessellationFadeOutStart=8.0;r_tessellationFadeOutRange=2.5;r_tessellationDisplacementScale=0.75"},
	    {"medio", "r_tessellationEnable=true;r_tessellationDensity=8.0;r_tessellationSmallestEdgeLength=0.04;r_tessellationFadeOutStart=12.0;r_tessellationFadeOutRange=3.0;r_tessellationDisplacementScale=1.0"},
	    {"alto", "r_tessellationEnable=true;r_tessellationDensity=18.0;r_tessellationSmallestEdgeLength=0.02;r_tessellationFadeOutStart=15.0;r_tessellationFadeOutRange=3.0;r_tessellationDisplacementScale=1.0"},
	    {"ultra", "r_tessellationEnable=true;r_tessellationDensity=20.0;r_tessellationSmallestEdgeLength=0.015;r_tessellationFadeOutStart=25.0;r_tessellationFadeOutRange=5.0;r_tessellationDisplacementScale=1.15"},
	    {"extremo", "r_tessellationEnable=true;r_tessellationDensity=20.0;r_tessellationSmallestEdgeLength=0.01;r_tessellationFadeOutStart=40.0;r_tessellationFadeOutRange=8.0;r_tessellationDisplacementScale=1.3"},
	    {"ps4pro", "r_tessellationEnable=true;r_tessellationDensity=5.0;r_tessellationSmallestEdgeLength=0.06;r_tessellationFadeOutStart=8.0;r_tessellationFadeOutRange=2.5;r_tessellationDisplacementScale=0.75"},
	    {"ps4", "r_tessellationEnable=true;r_tessellationDensity=5.0;r_tessellationSmallestEdgeLength=0.06;r_tessellationFadeOutStart=8.0;r_tessellationFadeOutRange=2.5;r_tessellationDisplacementScale=0.75"},
	    {"optimizado", "r_tessellationEnable=true;r_tessellationDensity=5.0;r_tessellationSmallestEdgeLength=0.06;r_tessellationFadeOutStart=8.0;r_tessellationFadeOutRange=2.5;r_tessellationDisplacementScale=0.75"}};
	// [Ghidra] CascadedShadows (0xa11220) renders all 4 cascades every frame (loop 0..3, RenderShadowCascade
	// FUN_00a13650 -> FUN_00a13e60; r_virtualGeometryNumShadowCascades +0xa00 only gates FUN_00a57af0). What a cascade
	// draws is what its culling finds inside its split: the splits past the cascade count and past sunShadowMaxDistance
	// are pinned to that distance, so those cascades cover nothing and draw (almost) nothing, in the game's pass and in
	// the native one (which replays what the game emits for each cascade, gancho 0xab57d0).
	{
		const int   n   = std::clamp(std::atoi(t.count("r_virtualGeometryNumShadowCascades") ? t["r_virtualGeometryNumShadowCascades"].c_str() : "2"), 0, 4); // (0: Muy bajo)
		const float max_d = static_cast<float>(std::atof(t.count("sunShadowMaxDistance") ? t["sunShadowMaxDistance"].c_str() : "250"));
		for (int k = 0; k < 4; k++) {
			const std::string key = "sunShadowCascadeDistance" + std::to_string(k);
			const float       v   = t.count(key) ? static_cast<float>(std::atof(t[key].c_str())) : max_d;
			if (k >= n - 1 || v > max_d) t[key] = std::to_string(k >= n - 1 ? max_d : v);
		}
	}
	t["r_iblResolution"] = s.ibl == "completa" ? "0" : s.ibl == "baja" ? "3" : "1"; // (EIBLResolution: Full 0, HalfX 1, HalfXY 3)
	if (auto it = tess.find(s.tess); it != tess.end()) add(it->second);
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
	if (!g_cv_active || g_cv_posted.load()) return;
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
	PortLive::force_af  = s.af16 ? 16.0f : 0.0f;
	PortLive::tex_sharp = s.texture_sharpness == "2" ? 2 : s.texture_sharpness == "1" ? 1 : 0;
	// (Maximo runs as Alto, as BuildLaunch's KYTY_TEXTURE_REDUCE: 0 -> h)
	const std::string& t = s.texture_reduce;
	PortLive::tex_reduce = t == "1" ? 2 : t == "o" ? 3 : t == "2" ? 4 : 1;
	std::printf("[menu-nativo] emulador en vivo: filtrado anisotropico %s (PortLive::force_af=%.0f), nitidez de texturas %d "
	            "(PortLive::tex_sharp), texturas %s (PortLive::tex_reduce=%d: niveles quitados de las grandes BC; nativas: vista)\n",
	            s.af16 ? "x16" : "del juego", static_cast<double>(PortLive::force_af.load()), PortLive::tex_sharp.load(), t.c_str(),
	            PortLive::tex_reduce.load());
	std::fflush(stdout);
}

int NIndex(const NRow& r, const Settings& s) {
	if (r.choices == nullptr) return r.flag != nullptr && (s.*(r.flag)) ? 1 : 0;
	if (r.live == 'u') { // (Reescalador: the family settings.ini has)
		const std::string f = ResFamily(s.res);
		for (int i = 0; i < r.count; i++)
			if (f == r.choices[i].id) return i;
		return r.count - 1;
	}
	if (r.live == 'g') { // (Frame generation: lo que corre ahora)
		if (r.choices == kFgFija) return 0;
		if (r.choices == kFgNueva) {
			for (int i = 0; i < r.count; i++)
				if (s.framegen == r.choices[i].id) return i;
			return 0;
		}
		if (Libs::Graphics::FrameGen::FrameGenUserOff()) return 0;
		if (r.choices == kFgDlss) return std::clamp(g_fg_live > 0 ? g_fg_live : FixedDlssGenerated(FgLaunched()), 1, r.count - 1);
		return 1;
	}
	if (r.str == nullptr) { // (Resolución 3D / Calidad del reescalado: the height in effect, the nearest choice)
		const int  now   = static_cast<int>(Loader::DemonsSoulsRenderSize::RenderHeightNow());
		const auto h_of  = [&](int i) {
            return r.live == 'q' ? static_cast<int>(std::lround(SrDisplayHeight() / std::atof(r.choices[i].id))) : std::atoi(r.choices[i].id);
		};
		int best = 0;
		for (int i = 0; i < r.count; i++)
			if (std::abs(h_of(i) - now) < std::abs(h_of(best) - now)) best = i;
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
	for (auto& r: g_nrows) { // (reescalado-vivo 3) las opciones de Frame generation segun lo lanzado
		if (r.live != 'g') continue;
		const std::string fg = FgLaunched();
		const int         dl = FixedDlssGenerated(fg);
		if (FgFija()) r.choices = kFgFija, r.count = 1;
		else if (fg == "sin-fg") r.choices = kFgNueva, r.count = g_rt.pc.nvidia ? 5 : 2;
		else if (dl > 0) r.choices = kFgDlss, r.count = 1 + std::min(dl, 3);
		else r.choices = kFgOnOff, r.count = 2;
		std::printf("[reescalado-vivo] FG al arrancar: framegen=%s de settings.ini, lanzada %s -> %d opciones en el menu%s\n",
		            g_rt.launched.framegen.c_str(), fg.c_str(), r.count,
		            FgFija() ? " (fija por Equipo modesto / Modo Souls: no se puede quitar)" : "");
		std::fflush(stdout);
	}
	for (const auto& r: g_nrows) {
		if ((r.live == 'r' || r.live == 'q') && !sr) continue; // (no upscaler: Resolución 3D / Calidad not offered)
		if (r.live == 'p' && !g_rt.pc.nvidia) continue;          // (Modelo DLSS: solo NVIDIA)
		MenuNativoUi::Row x;
		x.id      = r.id;
		x.is_bool = false; // (log 20261130-002341-971: on / off entries never reached S; every entry is a choice list now)
		x.def     = NIndex(r, g_edit);
		I18n::SetLanguage("es");
		x.es     = I18n::T(r.es);
		x.tip_es = I18n::T(r.tip);
		std::vector<std::string> es_opts;
		for (int i = 0; i < r.count; i++) es_opts.emplace_back(I18n::T(r.choices[i].label));
		I18n::SetLanguage("en");
		x.en     = I18n::T(r.es);
		x.tip_en = I18n::T(r.tip);
		for (int i = 0; i < r.count; i++) x.opts.emplace_back(es_opts[static_cast<size_t>(i)], I18n::T(r.choices[i].label));
		if (r.choices == nullptr) x.opts = {{"No", "Off"}, {"Sí", "On"}};
		// (menu-tab) AJUSTES: up to Desvanecimiento; EFECTOS: filtering, sharpness and the effects; "Aplicar cambios" in both.
		static const char* const kEffects[] = {"FILTRADO16", "TEXNITIDAS", "NITIDEZAA", "DESENFOQUE", "BLOOM", "PROFUNDIDAD", "VINETA", "ADAPTACION"};
		for (const char* e: kEffects)
			if (std::strcmp(r.id, e) == 0) x.tab = 1;
		if (std::strcmp(r.id, "APLICAR") == 0) {
			MenuNativoUi::Row twin = x;
			twin.tab               = 1;
			rows.push_back(x);
			rows.push_back(std::move(twin));
			continue;
		}
		rows.push_back(std::move(x));
	}
	// (EFECTOS after AJUSTES in the list given to the file builder; each tab takes its own, in this order)
	std::stable_sort(rows.begin(), rows.end(), [](const MenuNativoUi::Row& a, const MenuNativoUi::Row& b) { return a.tab < b.tab; });
	I18n::SetLanguage(lang);
	MenuNativoUi::SetRows(std::move(rows));
	std::printf("[menu-nativo] activo: %zu ajustes del port en las pestanas AJUSTES y EFECTOS de Opciones del juego\n", std::size(g_nrows));
	std::fflush(stdout);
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
	bool        changed_any = false, apply_now = true;
	std::string line;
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
			if (r.absent && !bulk && v != had) r.last = had;
		}
		// A change is a value that moves while the game runs (the first value seen is the one the entry was built with,
		// settings.ini's, or the game's own saved profile's: not applied).
		if (r.last < 0 || v == r.last) {
			r.last = v;
			continue;
		}
		r.last = v;
		if (r.flag == nullptr && r.choices == nullptr) { // "Aplicar cambios"
			apply_now = true;
			continue;
		}
		r.pending = v;
		std::printf("[menu-nativo] %s: %s elegido\n", r.id,
		            r.choices == nullptr ? (v != 0 ? "si" : "no") : r.choices[v].id);
		std::fflush(stdout);
	}
	for (auto& r: g_nrows) {
		if (!apply_now || r.pending < 0) continue;
		const int v = r.pending;
		r.pending   = -1;
		if (v == NIndex(r, g_edit)) continue;
		if (r.live == 'u') { // (Reescalador: the same quality in the new family; the next start)
			const std::string want = r.choices[v].id;
			double            ratio = 1.5;
			for (int i = 0; i < kResModeCount; i++)
				if (g_edit.res == kResModes[i].id && kResModes[i].upscaler[0] != '\0') ratio = kResModes[i].value;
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
			changed_any = true;
			// (reescalado-vivo) Live: "Sin reescalador" = the game's TAA from its next render job; an upscaler = the PS5 Pro
			// path's upscaler on again and that upscaler from the next upscale (history reset). DLSS: the 3D at NGX's
			// optimal size for the quality in use (another upscaler's size, e.g. 854x480, can be in no DLSS mode's range).
			const int  kind     = UpscalerKindOf(want);
			const bool game_on  = kind != 0;
			const bool path_ok  = Loader::DemonsSoulsSuperResolution::SetGameUpscaler(game_on);
			if (kind != 0) Libs::Graphics::FrameGen::SetUpscalerLive(kind);
			uint32_t   size_note = 0;
			if (kind == 1 && path_ok) {
				const uint32_t now_h = Loader::DemonsSoulsRenderSize::RenderHeightNow();
				const double   ratio_now = now_h != 0 ? static_cast<double>(SrDisplayHeight()) / now_h : 1.0;
				uint32_t       w = 0, hh = 0;
				if (Libs::Graphics::FrameGen::DlssLiveRenderSize(std::max(1.0, ratio_now), &w, &hh) && hh != 0 &&
				    Loader::DemonsSoulsRenderSize::SetRenderHeightLive(hh, w)) {
					size_note = hh;
					g_res_measure = 8, g_res_worst = 0.0, g_res_last = std::chrono::steady_clock::now();
				}
			} else if (kind != 0 && path_ok && Loader::DemonsSoulsRenderSize::RenderHeightNow() > SrDisplayHeight()) {
				// (a 3D above the output, which the TAA took: no upscaler takes it; the output's own height, with AA)
				if (Loader::DemonsSoulsRenderSize::SetRenderHeightLive(SrDisplayHeight(), 0)) {
					size_note = SrDisplayHeight();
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
			} else if (r.choices == kFgNueva) {
				g_edit.framegen = id;
				changed_any     = true;
				std::printf("[reescalado-vivo] FRAMEGEN %s: no se lanzo con FG; guardado para el proximo inicio (framegen=%s)\n",
				            id.c_str(), g_edit.framegen.c_str());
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
		if (r.live == 'r' || r.live == 'q') { // (Resolución 3D / Calidad del reescalado: no settings.ini key; this session)
			const uint32_t h = r.live == 'q' ? static_cast<uint32_t>(std::lround(SrDisplayHeight() / std::atof(r.choices[v].id)))
			                                 : static_cast<uint32_t>(std::atoi(r.choices[v].id));
			if (r.live == 'q') { // (kept for the next start: the same upscaler's preset of that ratio, as the launcher's)
				const std::string up = g_edit.res.substr(0, g_edit.res.find('-'));
				for (int i = 0; i < kResModeCount; i++)
					if (std::string(kResModes[i].id).rfind(up + "-", 0) == 0 && std::fabs(kResModes[i].value - std::atof(r.choices[v].id)) < 0.01) {
						g_edit.res  = kResModes[i].id;
						changed_any = true;
					}
			}
			// (reescalado-vivo) DLSS: the size NGX's optimal settings give for that quality's mode at its output (each
			// mode takes its own range: 856x480 from 1440 was in none), not the aspect's rounding; Resolución 3D with DLSS:
			// the height asked, its width as the aspect gives (frame-gen.cpp picks the mode whose range takes it).
			uint32_t       w = 0, hh = h;
			const uint32_t before_h = Loader::DemonsSoulsRenderSize::RenderHeightNow();
			// (reescalado-vivo, log 20261130-022427-152) Resolución 3D above the upscaler's output: DLSS takes no input
			// larger than its output (3200x1800 and 3840x2160 for a 2560x1440 output were refused: stretched), nor do
			// FSR / XeSS upscale down; with an upscaler on, the 3D at most the output (DLSS: its DLAA size). The game's
			// TAA (Sin reescalador) takes any height (its copy to the output scales it down).
			const bool upscaler_on = Loader::DemonsSoulsSuperResolution::GameUpscalerOn();
			if (r.live == 'r' && upscaler_on && hh > SrDisplayHeight()) {
				std::printf("[reescalado-vivo] RES3D %u: por encima de la salida %u, el reescalador no la toma; 3D a %u (nativa con AA)\n",
				            hh, SrDisplayHeight(), SrDisplayHeight());
				hh = SrDisplayHeight();
				if (DlssSession() && !Libs::Graphics::FrameGen::DlssLiveRenderSize(1.0, &w, &hh)) w = 0, hh = SrDisplayHeight();
			}
			if (DlssSession() && r.live == 'q' &&
			    !Libs::Graphics::FrameGen::DlssLiveRenderSize(std::atof(r.choices[v].id), &w, &hh)) {
				w = 0, hh = h;
			}
			const auto t0 = std::chrono::steady_clock::now();
			const bool ok = Loader::DemonsSoulsRenderSize::SetRenderHeightLive(hh, w);
			std::printf("[reescalado-vivo] %s %s: altura %u -> %u%s, %s (%.2f ms; LOD bias sigue a la altura nueva, jitter del "
			            "juego en NDC por el tamano nuevo)\n",
			            r.id, r.choices[v].id, before_h, hh, w != 0 ? " (tamano optimo de DLSS)" : "", ok ? "aplicado" : "NO aplicado",
			            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
			std::fflush(stdout);
			if (ok) {
				g_res_measure = 8, g_res_worst = 0.0, g_res_last = std::chrono::steady_clock::now();
			}
			continue;
		}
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
	CvApply(changed_any);
	for (const auto& b: g_bools) // (a live switch the game resets at an area load is written again)
		if (b.want >= 0) {
			TickConvars();
			break;
		}
	if (changed_any) {
		ApplyLive(g_edit);
		SaveChanged(true);
	}
	static std::string last_line;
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

