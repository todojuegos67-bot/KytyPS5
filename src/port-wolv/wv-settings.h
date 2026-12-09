#ifndef EMULATOR_SRC_PORT_WOLV_WV_SETTINGS_H_
#define EMULATOR_SRC_PORT_WOLV_WV_SETTINGS_H_

// Marvel's Wolverine PC port (-DKYTY_WOLV_PORT=ON): settings.ini next to Wolverine.exe and what it turns into
// before the emulator starts (command line options and environment switches of KytyPS5-Frank).
//
// Every launcher option -> emulator argument / variable lives in ONE place: the tables at the top of
// wv-settings.cpp (kUpscalers, kFrameGenTechs, kGraphicsModes, ...) and BuildLaunch right below them.

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace Port {

struct Choice {
	const char* id;    // the value in settings.ini
	const char* label; // the menu text (Spanish; wv-i18n translates it)
};

// Upscaler (needs Frank's PS5 Pro mode, --trinity: the game's PSSR call gives the inputs).
struct Upscaler {
	const char* id;        // settings.ini reescalador
	const char* label;
	const char* pssr_arg;  // --pssr-upscaler <value> (nullptr: no --trinity, the game's own output)
	bool        nvidia_only;
	const char* folder;    // subfolder next to Wolverine.exe passed as --dlss-folder / --fsr-folder (nullptr: none)
	const char* folder_arg;
};
extern const Upscaler kUpscalers[];
extern const int      kUpscalerCount;

// Frame generation technology and multiplier.
struct FrameGenTech {
	const char* id;          // settings.ini framegen
	const char* label;
	const char* backend;     // KYTY_FRAMEGEN_BACKEND (nullptr: frame generation off)
	int         max_mult;    // x2 .. x<max_mult>
	bool        nvidia_only;
};
extern const FrameGenTech kFrameGenTechs[];
extern const int          kFrameGenTechCount;

// Graphics modes: only presets that map to real Frank options (see wv-settings.cpp).
struct GraphicsMode {
	const char* id;
	const char* label;
	bool        pro;            // PS5 Pro mode (--trinity)
	const char* output_res;     // --output-resolution
	int         vblank;         // --vblank-frequency
};
extern const GraphicsMode kGraphicsModes[];
extern const int          kGraphicsModeCount;

extern const Choice kDlssPresets[];
extern const int    kDlssPresetCount;
extern const Choice kSharpness[];
extern const int    kSharpnessCount;
extern const Choice kPresentModes[];
extern const int    kPresentModeCount;
extern const Choice kWindowSizes[];
extern const int    kWindowSizeCount;
extern const Choice kOutputRes[];
extern const int    kOutputResCount;
extern const Choice kVblank[];
extern const int    kVblankCount;
extern const Choice kPercent[];
extern const int    kPercentCount;
extern const Choice kGameLanguages[]; // id = PS5 console language number
extern const int    kGameLanguageCount;
extern const Choice kYesNo[];
extern const int    kYesNoCount;

struct Settings {
	// [Juego]
	std::string game;                  // carpeta_juego: the folder with eboot.bin (or a .zar)
	std::string game_language = "3";   // idioma_juego: --console-language (3 = Espanol)
	std::string menu_language;         // idioma_menu: es, en (empty: the Windows language)
	bool        skip_launcher = false; // saltar_lanzador: Wolverine.exe goes straight to the game
	// [Pantalla]
	bool        fullscreen   = true;     // pantalla_completa: --fullscreen
	std::string window_size  = "1920x1080"; // tamano_ventana: --screen-width / --screen-height
	std::string present_mode = "Mailbox";   // sincronizacion: --present-mode Fifo|Mailbox|Immediate
	bool        hide_cursor  = true;     // ocultar_cursor: --hide-cursor
	// [Graficos]
	std::string graphics_mode = "ps5-calidad"; // modo_grafico (kGraphicsModes) or "personalizado"
	bool        pro_mode      = false;   // modo_ps5_pro: --trinity
	std::string output_res    = "auto";  // resolucion_salida: --output-resolution
	std::string vblank        = "120";   // vblank: --vblank-frequency
	// [Reescalado]
	std::string upscaler    = "lineal";  // reescalador (kUpscalers)
	std::string dlss_preset = "auto";    // dlss_preset: --dlss-preset
	std::string sharpness   = "auto";    // nitidez: KYTY_UPSCALE_SHARPNESS
	// [FrameGeneration]
	std::string framegen      = "no";    // framegen (kFrameGenTechs)
	int         framegen_mult = 2;       // framegen_multiplicador: KYTY_FRAMEGEN = mult - 1 (generated frames)
	// [Mandos]
	std::string vibration = "100";       // vibracion: --controller-vibration
	std::string pad_volume = "50";       // volumen_mando: --controller-volume
	// [Avanzado]
	std::string extra;                   // KEY=VALUE;KEY=VALUE environment switches
	std::string extra_args;              // more emulator arguments, separated by spaces
};

bool LoadSettings(const std::string& path, Settings* settings); // false: no file (defaults stay)
bool SaveSettings(const std::string& path, const Settings& settings);

// The PC (wv-main.cpp fills it).
struct PcInfo {
	std::string gpu;
	uint64_t    vram    = 0;
	bool        nvidia  = false, amd_gpu = false, intel_gpu = false;
	std::string cpu;
	bool        amd_cpu = false;   // --amd-cpu
	int         threads = 0;
	int         ram_gb  = 0;
};

using EnvList = std::vector<std::pair<std::string, std::string>>;

struct LaunchPlan {
	EnvList                  env;   // set before the emulator starts
	std::vector<std::string> args;  // the emulator's command line after argv[0]
	std::vector<std::string> notes; // what was adjusted (logged)
};

// The launch: the fixed Wolverine arguments + the settings. exe_dir: with a trailing separator.
LaunchPlan BuildLaunch(const Settings& settings, const PcInfo& pc, const std::string& exe_dir);

// Lookups (the first entry when unknown).
const Upscaler*     FindUpscaler(const std::string& id);
const FrameGenTech* FindFrameGen(const std::string& id);
const GraphicsMode* FindGraphicsMode(const std::string& id); // nullptr: personalizado
// The mode applied to the settings; ModeOf: the mode the settings match ("personalizado" when none).
void        ApplyGraphicsMode(Settings* settings, const std::string& id);
std::string ModeOf(const Settings& settings);
// Available on this PC (the NVIDIA-only ones on NVIDIA).
bool UpscalerAvailable(const Upscaler& u, const PcInfo& pc);
bool FrameGenAvailable(const FrameGenTech& f, const PcInfo& pc);

} // namespace Port

#endif // EMULATOR_SRC_PORT_WOLV_WV_SETTINGS_H_
