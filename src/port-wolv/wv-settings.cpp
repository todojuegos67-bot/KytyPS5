// Marvel's Wolverine PC port: settings.ini and the launch (wv-settings.h).
#include "port-wolv/wv-settings.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

namespace Port {

// =====================================================================================================================
// THE MAPPING: every launcher / F1 option -> KytyPS5-Frank argument or variable. Adjust names here only.
// =====================================================================================================================

// Fixed arguments of Marvel's Wolverine (PPSA03671 v01.001.005), always passed.
static const char* const kFixedArgs[] = {"--bindless", "--redzone", "--tessellation", "--readback-linear-images", "true"};
static const char* const kSkipShaders = "bad108e74fb72e9f,4e7f2c6bb9b158a1,8bfd230b9cd875a2,c4df2a00067e0666,dc76e1223a9bf673,e6d76d24f59f8015";
static const std::pair<const char*, const char*> kFixedEnv[] = {
    {"KYTY_LABELS_AFTER_GPU", "1"},
    {"KYTY_PIPELINE_CACHE_ANY_REVISION", "1"},
};

// Reescalador -> --trinity --pssr-upscaler <v> (+ --dlss-folder / --fsr-folder <exe>\<folder>).
// "XeSS" and "FSR4" are the values the wolv-upscalers branch adds to Config::PssrUpscaler.
const Upscaler kUpscalers[] = {
    {"nativo", "Sin reescalador (salida del juego)", nullptr, false, nullptr, nullptr},
    {"lineal", "PSSR lineal", "Linear", false, nullptr, nullptr},
    {"dlss", "NVIDIA DLSS", "DLSS", true, "dlss", "--dlss-folder"},
    {"fsr", "AMD FSR 3.1", "FSR", false, nullptr, nullptr},
    {"fsr4", "AMD FSR 4", "FSR4", false, "fsr", "--fsr-folder"},
    {"xess", "Intel XeSS", "XeSS", false, nullptr, nullptr},
};
const int kUpscalerCount = static_cast<int>(sizeof(kUpscalers) / sizeof(kUpscalers[0]));

// Frame generation -> KYTY_FRAMEGEN_BACKEND=<backend>, KYTY_FRAMEGEN=<multiplier - 1> (generated frames per real one).
// The FSR one also sets Frank v0.5.1's own switch (KYTY_FSR3_FG=1: on at start; F8 toggles it in game). "No": KYTY_FSR3_FG=0.
const FrameGenTech kFrameGenTechs[] = {
    {"no", "Desactivada", nullptr, 0, false},
    {"dlss", "NVIDIA DLSS Frame Generation", "dlssg", 6, true},
    {"fsr", "AMD FSR Frame Generation", "fsr3", 4, false},
};
const int kFrameGenTechCount = static_cast<int>(sizeof(kFrameGenTechs) / sizeof(kFrameGenTechs[0]));
static const char* const kEnvFgBackend = "KYTY_FRAMEGEN_BACKEND";
static const char* const kEnvFgCount   = "KYTY_FRAMEGEN";
static const char* const kEnvSharpness = "KYTY_UPSCALE_SHARPNESS";

// Graphics modes. Frank v0.5.1 has no per-effect quality settings: a mode can only set PS5 Pro mode (--trinity), the
// output resolution the game is told (--output-resolution) and the vblank (--vblank-frequency). So only three modes:
//   Ultra (PS5 Pro)   : --trinity, 2160, 120 Hz (the game's Pro path + the chosen upscaler)
//   PS5 Calidad       : base PS5, 2160, 120 Hz (Frank's defaults)
//   PC bajos recursos : base PS5, 1080, 60 Hz (the game is told a 1080p TV)
// "PS5 Rendimiento" and "Optimizado" have nothing real behind them in Frank (the game's own fidelity / performance
// choice is in its own menu), so they are not offered.
const GraphicsMode kGraphicsModes[] = {
    {"ultra", "Ultra (modo PS5 Pro)", true, "2160", 120},
    {"ps5-calidad", "PS5 Calidad", false, "2160", 120},
    {"bajos-recursos", "PC de bajos recursos", false, "1080", 60},
};
const int kGraphicsModeCount = static_cast<int>(sizeof(kGraphicsModes) / sizeof(kGraphicsModes[0]));

const Choice kDlssPresets[] = {{"auto", "Automático"}, {"E", "E (CNN)"}, {"F", "F (CNN)"}, {"J", "J (Transformer)"}, {"K", "K (Transformer)"}};
const int    kDlssPresetCount = 5;
const Choice kSharpness[] = {{"auto", "Automática"}, {"0", "0"}, {"0.25", "25 %"}, {"0.5", "50 %"}, {"0.75", "75 %"}, {"1", "100 %"}};
const int    kSharpnessCount = 6;
const Choice kPresentModes[] = {{"Mailbox", "No (recomendado)"}, {"Fifo", "Sí"}, {"Immediate", "Sin límite (tearing)"}};
const int    kPresentModeCount = 3;
const Choice kWindowSizes[] = {{"1280x720", "1280 x 720"}, {"1600x900", "1600 x 900"}, {"1920x1080", "1920 x 1080"}, {"2560x1440", "2560 x 1440"}, {"3840x2160", "3840 x 2160"}};
const int    kWindowSizeCount = 5;
const Choice kOutputRes[] = {{"auto", "Automática"}, {"2160", "4K (2160p)"}, {"1080", "1080p"}};
const int    kOutputResCount = 3;
const Choice kVblank[] = {{"120", "120 Hz"}, {"60", "60 Hz"}};
const int    kVblankCount = 2;
const Choice kPercent[] = {{"0", "0 %"}, {"25", "25 %"}, {"50", "50 %"}, {"75", "75 %"}, {"100", "100 %"}};
const int    kPercentCount = 5;
const Choice kGameLanguages[] = {{"3", "Español (España)"}, {"20", "Español (Latinoamérica)"}, {"1", "English (US)"}, {"18", "English (UK)"},
                                 {"2", "Français"}, {"4", "Deutsch"}, {"5", "Italiano"}, {"17", "Português (Brasil)"}, {"7", "Português (Portugal)"}};
const int    kGameLanguageCount = 9;
const Choice kYesNo[] = {{"0", "No"}, {"1", "Sí"}};
const int    kYesNoCount = 2;

LaunchPlan BuildLaunch(const Settings& s, const PcInfo& pc, const std::string& exe_dir) {
	LaunchPlan p;
	auto arg = [&](const std::string& a) { p.args.push_back(a); };
	auto env = [&](const std::string& k, const std::string& v) { p.env.emplace_back(k, v); };

	arg("--game");
	arg(s.game);
	arg("--console-language");
	arg(s.game_language.empty() ? "3" : s.game_language);
	for (const char* a: kFixedArgs) arg(a);
	if (pc.amd_cpu) arg("--amd-cpu");
	arg("--skip-shaders");
	arg(kSkipShaders);
	for (const auto& [k, v]: kFixedEnv) env(k, v);

	// Pantalla
	if (s.fullscreen) arg("--fullscreen");
	int w = 1920, h = 1080;
	if (std::sscanf(s.window_size.c_str(), "%dx%d", &w, &h) != 2 || w <= 0 || h <= 0) {
		w = 1920;
		h = 1080;
	}
	arg("--screen-width");
	arg(std::to_string(w));
	arg("--screen-height");
	arg(std::to_string(h));
	arg("--present-mode");
	arg(s.present_mode == "Fifo" || s.present_mode == "Immediate" ? s.present_mode : "Mailbox");
	if (s.hide_cursor) arg("--hide-cursor");

	// Graficos
	if (s.output_res == "1080" || s.output_res == "2160") {
		arg("--output-resolution");
		arg(s.output_res);
	}
	arg("--vblank-frequency");
	arg(s.vblank == "60" ? "60" : "120");

	// Reescalado (PS5 Pro mode only: the upscalers take the game's PSSR call)
	const Upscaler* up = FindUpscaler(s.upscaler);
	if (!UpscalerAvailable(*up, pc)) {
		p.notes.push_back(std::string("reescalador ") + up->id + " no disponible en esta grafica: PSSR lineal");
		up = FindUpscaler("lineal");
	}
	if (s.pro_mode && up->pssr_arg != nullptr) {
		arg("--trinity");
		arg("--pssr-upscaler");
		arg(up->pssr_arg);
		if (up->folder != nullptr) {
			// DLSS's DLLs: dlss\ if it has nvngx_dlss.dll, else streamline\ (where they come with DLSS frame generation).
			std::string folder = exe_dir + up->folder;
			if (std::strcmp(up->id, "dlss") == 0 && !std::filesystem::exists(folder + "\\nvngx_dlss.dll") &&
			    std::filesystem::exists(exe_dir + "streamline\\nvngx_dlss.dll"))
				folder = exe_dir + "streamline";
			arg(up->folder_arg);
			arg(folder);
		}
		if (std::strcmp(up->id, "dlss") == 0 && s.dlss_preset.size() == 1) {
			arg("--dlss-preset");
			arg(s.dlss_preset);
		}
		if (s.sharpness != "auto") env(kEnvSharpness, s.sharpness);
	} else if (s.pro_mode) {
		arg("--trinity"); // Pro mode with the game's own output
	}

	// Frame generation
	const FrameGenTech* fg = FindFrameGen(s.framegen);
	if (!FrameGenAvailable(*fg, pc)) {
		p.notes.push_back(std::string("frame generation ") + fg->id + " no disponible en esta grafica: desactivada");
		fg = FindFrameGen("no");
	}
	if (fg->backend == nullptr) {
		env("KYTY_FSR3_FG", "0");
	} else {
		int mult = s.framegen_mult < 2 ? 2 : (s.framegen_mult > fg->max_mult ? fg->max_mult : s.framegen_mult);
		env(kEnvFgBackend, fg->backend);
		env(kEnvFgCount, std::to_string(mult - 1));
		if (std::strcmp(fg->id, "fsr") == 0) env("KYTY_FSR3_FG", "1");
		// Frank's FSR frame generation runs inside its FSR 3.1 upscaler (the PSSR call): with another upscaler it stays off.
		if (std::strcmp(fg->id, "fsr") == 0 && !(s.pro_mode && std::strcmp(up->id, "fsr") == 0))
			p.notes.push_back("frame generation FSR: solo funciona con el reescalador FSR 3.1 y el modo PS5 Pro");
	}

	// Avanzado
	std::stringstream extra(s.extra);
	std::string       item;
	while (std::getline(extra, item, ';')) {
		const auto eq = item.find('=');
		if (eq != std::string::npos && eq > 0) env(item.substr(0, eq), item.substr(eq + 1));
	}
	std::stringstream more(s.extra_args);
	while (more >> item) arg(item);
	return p;
}

// =====================================================================================================================

const Upscaler* FindUpscaler(const std::string& id) {
	for (const auto& u: kUpscalers)
		if (id == u.id) return &u;
	return &kUpscalers[1];
}
const FrameGenTech* FindFrameGen(const std::string& id) {
	for (const auto& f: kFrameGenTechs)
		if (id == f.id) return &f;
	return &kFrameGenTechs[0];
}
const GraphicsMode* FindGraphicsMode(const std::string& id) {
	for (const auto& m: kGraphicsModes)
		if (id == m.id) return &m;
	return nullptr;
}
void ApplyGraphicsMode(Settings* s, const std::string& id) {
	const GraphicsMode* m = FindGraphicsMode(id);
	if (m == nullptr) {
		s->graphics_mode = "personalizado";
		return;
	}
	s->graphics_mode = m->id;
	s->pro_mode      = m->pro;
	s->output_res    = m->output_res;
	s->vblank        = std::to_string(m->vblank);
}
std::string ModeOf(const Settings& s) {
	for (const auto& m: kGraphicsModes)
		if (s.pro_mode == m.pro && s.output_res == m.output_res && s.vblank == std::to_string(m.vblank)) return m.id;
	return "personalizado";
}
bool UpscalerAvailable(const Upscaler& u, const PcInfo& pc) {
	return !u.nvidia_only || pc.nvidia;
}
bool FrameGenAvailable(const FrameGenTech& f, const PcInfo& pc) {
	return !f.nvidia_only || pc.nvidia;
}

// ---- settings.ini ----

static std::string Trim(const std::string& v) {
	const auto a = v.find_first_not_of(" \t\r\n");
	if (a == std::string::npos) return {};
	const auto b = v.find_last_not_of(" \t\r\n");
	return v.substr(a, b - a + 1);
}

static std::ifstream OpenIn(const std::string& path) {
	return std::ifstream(std::filesystem::path(reinterpret_cast<const char8_t*>((path).c_str())));
}

bool LoadSettings(const std::string& path, Settings* s) {
	std::ifstream in = OpenIn(path);
	if (!in) return false;
	std::map<std::string, std::string> v;
	std::string                        line;
	while (std::getline(in, line)) {
		if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF) line = line.substr(3);
		line = Trim(line);
		if (line.empty() || line[0] == ';' || line[0] == '#' || line[0] == '[') continue;
		const auto eq = line.find('=');
		if (eq == std::string::npos) continue;
		v[Trim(line.substr(0, eq))] = Trim(line.substr(eq + 1));
	}
	auto str = [&](const char* k, std::string* out) {
		auto it = v.find(k);
		if (it != v.end()) *out = it->second;
	};
	auto boolean = [&](const char* k, bool* out) {
		auto it = v.find(k);
		if (it != v.end()) *out = it->second == "1" || it->second == "si" || it->second == "true";
	};
	str("carpeta_juego", &s->game);
	str("idioma_juego", &s->game_language);
	str("idioma_menu", &s->menu_language);
	boolean("saltar_lanzador", &s->skip_launcher);
	boolean("pantalla_completa", &s->fullscreen);
	str("tamano_ventana", &s->window_size);
	str("sincronizacion", &s->present_mode);
	boolean("ocultar_cursor", &s->hide_cursor);
	str("modo_grafico", &s->graphics_mode);
	boolean("modo_ps5_pro", &s->pro_mode);
	str("resolucion_salida", &s->output_res);
	str("vblank", &s->vblank);
	str("reescalador", &s->upscaler);
	str("dlss_preset", &s->dlss_preset);
	str("nitidez", &s->sharpness);
	str("framegen", &s->framegen);
	std::string mult;
	str("framegen_multiplicador", &mult);
	if (!mult.empty()) s->framegen_mult = std::atoi(mult.c_str());
	str("vibracion", &s->vibration);
	str("volumen_mando", &s->pad_volume);
	str("extra", &s->extra);
	str("argumentos_extra", &s->extra_args);
	return true;
}

bool SaveSettings(const std::string& path, const Settings& s) {
	std::ostringstream o;
	auto b = [](bool x) { return x ? "1" : "0"; };
	o << "; Marvel's Wolverine PC - ajustes (Wolverine.exe los lee al arrancar)\n";
	o << "[Juego]\ncarpeta_juego=" << s.game << "\nidioma_juego=" << s.game_language << "\nidioma_menu=" << s.menu_language
	  << "\nsaltar_lanzador=" << b(s.skip_launcher) << "\n";
	o << "[Pantalla]\npantalla_completa=" << b(s.fullscreen) << "\ntamano_ventana=" << s.window_size
	  << "\nsincronizacion=" << s.present_mode << "\nocultar_cursor=" << b(s.hide_cursor) << "\n";
	o << "[Graficos]\nmodo_grafico=" << s.graphics_mode << "\nmodo_ps5_pro=" << b(s.pro_mode) << "\nresolucion_salida=" << s.output_res
	  << "\nvblank=" << s.vblank << "\n";
	o << "[Reescalado]\nreescalador=" << s.upscaler << "\ndlss_preset=" << s.dlss_preset << "\nnitidez=" << s.sharpness << "\n";
	o << "[FrameGeneration]\nframegen=" << s.framegen << "\nframegen_multiplicador=" << s.framegen_mult << "\n";
	o << "[Mandos]\nvibracion=" << s.vibration << "\nvolumen_mando=" << s.pad_volume << "\n";
	o << "[Avanzado]\nextra=" << s.extra << "\nargumentos_extra=" << s.extra_args << "\n";
	const auto target = std::filesystem::path(reinterpret_cast<const char8_t*>((path).c_str()));
	auto       tmp    = target;
	tmp += ".tmp";
	{
		std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
		if (!out) return false;
		out << o.str();
		if (!out) return false;
	}
	std::error_code ec;
	std::filesystem::rename(tmp, target, ec);
	return !ec;
}

} // namespace Port
