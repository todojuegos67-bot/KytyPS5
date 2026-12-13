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

// ---- Imagen: the game's own settings, written to the game folder's commandline.txt before it starts ----
// The game (FUN_039dc500, at start only) applies every `{ Seccion.Campo=valor }` line of <game>/commandline.txt.
// Five levels per row; the "Modo grafico" presets set every row to one level.
constexpr int kLevelCount = 5;
extern const char* const kLevelIds[kLevelCount];    // ultra, alto, medio, bajo, minimo
extern const char* const kLevelNames[kLevelCount];  // Ultra, Alto, Medio, Bajo, Minimo
struct ImageRow {
	const char* key;                  // settings.ini
	const char* label;                // Spanish (wv-i18n translates it)
	const char* tip;                  // <= 110 characters
	const char* fields[2];            // Seccion.Campo (the second: nullptr or the same value written to it too)
	const char* values[kLevelCount];  // as written in commandline.txt (float: with a decimal point; integer: without)
	const char* shown[kLevelCount];   // as shown in the menu
};
extern const ImageRow kImageRows[];
constexpr int         kImageRowCount = 25;

// Graphics modes ("Modo grafico"): every Imagen row at one level plus the 3D resolution (Ultra / PS5 Calidad 4K,
// PS5 Rendimiento 1440p, Optimizado 1080p, PC bajos recursos 720p). They never touch the upscaler, its quality, the
// window size, the FPS cap or frame generation.
struct GraphicsMode {
	const char* id;
	const char* label;
	int         level; // index in kLevelIds
	const char* res3d; // the 3D resolution the mode asks for (kRes3d id: 2160, 1440, 1080, 720)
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
extern const Choice kRes3d[]; // resolucion_3d
extern const int    kRes3dCount;
extern const Choice kInternalRes[]; // resolucion_interna
extern const int    kInternalResCount;
extern const Choice kOutputRes[];
extern const int    kOutputResCount;
extern const Choice kPadTypes[]; // tipo_mando
extern const int    kPadTypeCount;
extern const Choice kVblank[];
extern const int    kVblankCount;
extern const Choice kPercent[];
extern const int    kPercentCount;
extern const Choice kGameLanguages[]; // id = PS5 console language number
extern const int    kGameLanguageCount;
extern const Choice kUpscaleQualities[]; // KYTY_UPSCALE_QUALITY (XeSS / FSR 4)
extern const int    kUpscaleQualityCount;
extern const Choice kYesNo[];
extern const int    kYesNoCount;

struct Settings {
	// [Juego]
	std::string game;                  // carpeta_juego: the folder with eboot.bin (or a .zar)
	std::string game_language = "auto"; // idioma_juego: --console-language (auto: the Windows language)
	std::string menu_language;         // idioma_menu: es, en, pt, fr, it, de, ja, zh, ko, ru, pl (empty / auto: the Windows language)
	bool        skip_launcher = false; // saltar_lanzador: Wolverine.exe goes straight to the game
	std::string launcher_fx   = "alto";  // efectos_lanzador: alto, bajo, apagado (wv-fx.h)
	std::string menu_side     = "derecha"; // posicion_menu: derecha, izquierda, auto (the side away from the subject found in the image)
	bool        skip_intro    = true;  // saltar_intro: the game's boot movie skipped (KYTY_WOLV_SKIP_INTRO, gameSettingsGuard.cpp)
	// [Pantalla]
	bool        fullscreen   = true;     // pantalla_completa: --fullscreen
	std::string window_size  = "1920x1080"; // tamano_ventana: --screen-width / --screen-height
	std::string present_mode = "Mailbox";   // sincronizacion: --present-mode Fifo|Mailbox|Immediate
	bool        hide_cursor  = true;     // ocultar_cursor: --hide-cursor
	bool        ps5_pro      = false;    // modo_ps5_pro: reescaladores por la ruta PS5 Pro del juego (--trinity, Mfsr2)
	// [Graficos]
	std::string graphics_mode = "ps5-calidad"; // modo_grafico (kGraphicsModes) or "personalizado"
	std::string image[kImageRowCount] = {"alto", "alto", "alto", "alto", "alto", "alto", "alto", "alto", "alto", "alto",
	                                     "alto", "alto", "alto", "alto", "alto", "alto", "alto", "alto", "alto", "alto", "alto", "alto", "alto", "alto", "alto"}; // kImageRows[i].key
	std::string res3d         = "2160";  // resolucion_3d ([Imagen]): set by the mode, own row in Personalizado
	bool        raytracing    = true;    // ray_tracing: the game's option 80 (VisualAdvancedRayTracingEnabled)
	std::string output_res    = "auto";  // resolucion_salida: --output-resolution
	std::string internal_res  = "auto";  // resolucion_interna ([Imagen]): the game's display buffers (KYTY_WOLV_DISPLAY_WH); auto = the mode's target
	std::string vblank        = "120";   // vblank: --vblank-frequency
	// [Reescalado]
	std::string upscaler    = "lineal";  // reescalador (kUpscalers)
	std::string upscale_quality = "auto"; // calidad_reescalado: KYTY_UPSCALE_QUALITY
	std::string dlss_preset = "K";         // dlss_preset: --dlss-preset
	std::string sharpness   = "auto";    // nitidez: KYTY_UPSCALE_SHARPNESS
	// [FrameGeneration]
	std::string framegen      = "no";    // framegen (kFrameGenTechs)
	int         framegen_mult = 2;       // framegen_multiplicador: KYTY_FRAMEGEN = mult - 1 (generated frames)
	// [Mandos]
	std::string vibration = "100";       // vibracion: --controller-vibration
	std::string pad_volume = "50";       // volumen_mando: --controller-volume
	std::string pad_type = "auto";       // tipo_mando: auto (SDL_GetGamepadType), playstation, xbox: the buttons shown
	std::string kbm = "1";               // teclado_raton: KYTY_WOLV_KBM (keyboard / mouse play, PC layout)
	std::string mouse_sens = "100";      // sensibilidad_raton: KYTY_WOLV_MOUSE_SENS (20..300 %)
	std::string mouse_invert = "0";      // invertir_raton: KYTY_WOLV_MOUSE_INVERT (vertical axis)
	std::string keymap;                  // teclas: KYTY_WOLV_KEYMAP ("Accion=Tecla;..." over InputDevice::kDefaultMap)
	std::string game_volume = "100";     // volumen_juego: --audio-gain (0..300 %, 100 = 0 dB, slider in steps of 5)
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
// The mode applied to the settings (every Imagen row at its level); ModeOf: the mode the rows match
// ("personalizado" when none).
void        ApplyGraphicsMode(Settings* settings, const std::string& id);
std::string ModeOf(const Settings& settings);
int         LevelIndex(const std::string& id); // -1: unknown

// commandline.txt of the game folder: the Imagen rows as a marked block ("# >>> Wolverine PC (no editar)" ...
// "# <<< Wolverine PC"). Apply: removes an old block, keeps commandline.txt.wolverinepc-orig the first time, writes
// the block. Restore: removes the block, the file exactly as before (deleted if the port created it). Both false
// with a message in *error (read-only file, invalid folder...). RestoreAtExit: the last applied folder, once.
bool ApplyGameCommandLine(const Settings& settings, std::string* error);
std::string GameSettingsSpec(const Settings& settings); // KYTY_GAME_SETTINGS
bool RestoreGameCommandLine(const std::string& game, std::string* error, bool* had_block = nullptr);
void RestoreAtExit();

// wolverine-ajustes.log next to the exe (and stdout): one line per mode / setting change, "antes -> despues".
void SetAjustesLogDir(const std::string& exe_dir);
void LogAjuste(const std::string& line);
// Available on this PC (the NVIDIA-only ones on NVIDIA).
bool UpscalerAvailable(const Upscaler& u, const PcInfo& pc);
// DLSS / FSR 3.1 / FSR 4 / XeSS: launched with --trinity --pssr-upscaler (the game's Mfsr2 call exists only in its Pro path).
// KYTY_WOLV_UPSCALE_PRO=1: the upscalers take the game's Pro (Mfsr2) path with --trinity; otherwise (default) base mode,
// replacing the game's TAA (KYTY_WOLV_UPSCALE_TAA=1).
bool UpscalePro();
void SetUpscalePro(bool on); // opcion del lanzador "Modo PS5 Pro"
bool UpscalerUsesPro(const char* id);
inline bool UpscalerUsesPro(const std::string& id) { return UpscalerUsesPro(id.c_str()); }
// 3D size cap with a real upscaler: in Pro the game's RenderGpuWcLarge heap runs out at 3840x2160 (2560x1440 proven safe).
constexpr int kProMax3dW = 2560;
constexpr int kProMax3dH = 1440;
bool FrameGenAvailable(const FrameGenTech& f, const PcInfo& pc);

} // namespace Port

#endif // EMULATOR_SRC_PORT_WOLV_WV_SETTINGS_H_
