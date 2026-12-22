// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#ifndef EMULATOR_SRC_PORT_DS_SETTINGS_H_
#define EMULATOR_SRC_PORT_DS_SETTINGS_H_

// "Demon's Souls" PC port (-DKYTY_DS_PORT=ON): settings.ini next to the exe, and what it turns into before the
// emulator starts: the environment switches and command-line options that Launcher-souls.ps1 and run-windows.ps1
// passed (the same rules, in the same order; resources/LEEME-PC.txt lists each option).

#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace Port {

struct Choice {
	const char* id;    // the value in settings.ini
	const char* label; // the menu's text (Spanish)
};

// Super resolution (Launcher-souls.ps1 $resModes): upscaler and the ratio of the monitor's height, or the game's own
// scaling of a lower render height.
struct ResMode {
	const char* id;
	const char* label;
	double      value;    // ratio (upscalers) or render height (others)
	const char* upscaler; // "dlss", "xess", "fsr" (FSR 3.1), "fsr4" (AMD FSR 4) or "" (the game's)
	const char* fsr4_preset = nullptr; // (10-28) FSR 4's model (KYTY_FSR4_PRESET): native, quality, balanced, performance, ultraperf, drs
};
extern const ResMode kResModes[];
extern const int     kResModeCount;
extern const Choice  kSharpness[];
// (sim-equipo, 11-29) Pruebas: simular un PC pequeno (sim_cpu / sim_ram de settings.ini).
extern const Choice  kSimCpu[];
extern const int     kSimCpuCount;
extern const Choice  kSimRam[];
extern const int     kSimRamCount;
extern const int     kSharpnessCount;
extern const Choice  kDlssPresets[];
extern const int     kDlssPresetCount;
extern const Choice  kQualities[];
extern const int     kQualityCount;
extern const Choice  kTextureReduce[];
extern const int     kTextureReduceCount;
extern const Choice  kMetrics[];
extern const int     kMetricsCount;
extern const Choice  kLanguages[];
extern const int     kLanguageCount;
// (10-23) Calidad grafica (Launcher-souls.ps1's graphics group): the game's own settings (KYTY_GAME_CONVARS).
extern const Choice  kShadows[];
extern const int     kShadowCount;
extern const char* const kShadowsMuyBajo; // (sombras-muy-bajo) the game convars of Sombras "Muy bajo"
// (sombras-lejanas) "Sombras lejanas" / "Distancia de dibujado lejana": De serie ("", nothing written), Extremo, Ultra,
// Alto, Medio, Bajo. Presets of Calidad general never set them.
extern const Choice  kFarLevels[];
extern const Choice  kShadowFarLevels[];
extern const int     kShadowFarLevelCount;
extern const int     kFarLevelCount;
extern const Choice  kIbl[];         // (10-29) Iluminacion IBL: Mitad, Completa
extern const int     kIblCount;
extern const Choice  kTess[];        // (10-29) Teselado: Bajo, Medio, Alto, Ultra, Extremo
extern const int     kTessCount;
extern const Choice  kDetails[];
extern const int     kDetailCount;
extern const Choice  kReflections[];  // also the object fade's levels
extern const int     kReflectionCount;
extern const Choice  kAaSharp[];
extern const int     kAaSharpCount;
// (10-27) Launcher-souls.ps1: Bordes sombras (KYTY_SHADOW_FILTER 0-3), Sombra rincones (the hardware RT AO's floor and
// strength), Texturas (normales / nitidas / extra nitidas), Anti-Lag.
extern const Choice  kShadowEdges[];
extern const int     kShadowEdgeCount;
extern const Choice  kCornerShadows[];
extern const int     kCornerShadowCount;
extern const Choice  kTextureSharpness[];
extern const int     kTextureSharpnessCount;
extern const Choice  kAntiLagAmd[];   // the AMD frame generation's, on an AMD graphics card
extern const int     kAntiLagAmdCount;
extern const Choice  kAntiLagOther[]; // the AMD frame generation's, on NVIDIA / Intel
extern const int     kAntiLagOtherCount;
extern const Choice  kAntiLagDlssg[]; // NVIDIA frame generation's
extern const Choice  kReflexOwn[];    // (kytyps5) NVIDIA without DLSS-G: Reflex Off / On / Boost
extern const int     kReflexOwnCount;
extern const int     kAntiLagDlssgCount;
// (10-28, ds-torch-1028's launcher) The screen-space RT set (c3e58bd5) and the new passes: their rows' levels.
extern const Choice  kRtReflLevels[];  // Reflejos RT: No, Bajo, Medio, Alto, Ultra, Extremo (KYTY_RT_REFLECTIONS 0-5), Hibrido (6: Alto + KYTY_RT_REFLECTIONS_HYBRID)
extern const int     kRtReflLevelCount;
extern const Choice  kPathTracingLevels[]; // (pt1) Path tracing: No, Bajo, Medio, Alto, Ultra (BB_PATHTRACING + _QUALITY)
extern const int     kPathTracingLevelCount;
extern const Choice  kRtReflSharp[];   // (refl-sharp-1031) Nitidez de reflejos RT: Normal, Alta, Maxima
extern const int     kRtReflSharpCount;
extern const Choice  kMotesLevels[];   // (motes-1031) Particulas volumetricas: No, Sutil, Media, Densa
extern const int     kMotesLevelCount;
extern const Choice  kRtReflWaves[];   // (refl-sharp-1031) Ondas del agua en reflejos: Como ahora, Suaves, Espejo
extern const int     kRtReflWavesCount;
extern const Choice  kRtLightLevels[]; // Luz RT (SSGI): No, Media, Alta, Ultra, Extremo
extern const int     kRtLightLevelCount;
extern const Choice  kSmokeLevels[]; // No, Suave, Antorchas (Humo y particulas)
extern const int     kSmokeLevelCount;
extern const Choice  kRtLevels[];      // No, Bajo, Medio, Alto (Luz volumetrica, Oclusion ambiental, Sombras RT)
extern const int     kRtLevelCount;
extern const Choice  kVolLevels[];     // (rtx1) Luz volumetrica: No, Bajo, Medio, Alto, Ultra
extern const int     kVolLevelCount;
extern const Choice  kRtq2OnOff[];     // (rtq2) Suelo estable: No, Si
extern const int     kRtq2OnOffCount;
extern const Choice  kRtnLevels[];      // (rtq2 b) Reflejos RT nuevos: No, Si, Depuracion
extern const int     kRtnLevelCount;
extern const Choice  kRtx1Levels[];    // (rtx1) Reflejos estables / Sombras mejoradas / Oclusion mejorada: No, Bajo, Medio, Alto, Ultra
extern const int     kRtx1LevelCount;
extern const Choice  kTorchLevels[];   // Luz de antorchas RT: No, Bajo, Medio, Alto, Hibrido (ds-pc-port10: no longer offered)
extern const int     kTorchLevelCount;
// (ds-pc-port10) DLSS 5 (NVIDIA's Neural Rendering, ds-foveated-1029's foveated grid): No, Suave, Medio, Fuerte
// (KYTY_FOVEATED=1, KYTY_FOV_EDGE 0.75 / 0.5 / 0.35), and its file: Oficial (signed by NVIDIA) / No oficial.
extern const Choice  kDlss5Levels[];
extern const int     kDlss5LevelCount;
extern const Choice  kDlss5Files[];
extern const int     kDlss5FileCount;
extern const Choice  kDlss5Strengths[]; // Intensidad DLSS 5: Baja, Media, Alta (KYTY_DLSS_NR_STRENGTH 0.35 / 0.65 / 1)
extern const int     kDlss5StrengthCount;
extern const Choice  kYesNo[];
extern const int     kYesNoCount;
extern const Choice  kButtonIcons[]; // (iconos-xbox) Iconos de botones: Automatico, PlayStation, Xbox, Teclado y raton
extern const int     kButtonIconCount;
extern const Choice  kSoulsModes[];
extern const int     kSoulsModeCount;

// (exfat) A game given as an exFAT image file (.exfat / .img, any case): the console's dump, already decrypted.
inline bool IsGameImage(const std::string& path) {
	const auto dot = path.find_last_of("./\\");
	if (dot == std::string::npos || path[dot] != '.') return false;
	std::string ext = path.substr(dot);
	for (auto& c: ext) c = (c >= 'A' && c <= 'Z') ? static_cast<char>(c + ('a' - 'A')) : c;
	return ext == ".exfat" || ext == ".img";
}

struct Settings {
	// [Juego]
	std::string game;             // the game's folder (eboot.bin), a .zar or an exFAT image (.exfat / .img)
	// (exfat) settings.ini keeps an image in juego_imagen= (carpeta_juego= keeps the folder it had: an empty
	// juego_imagen goes back to it). Loaded, `game` is the image when juego_imagen has one; game_folder the folder.
	std::string game_folder;
	int         language = 3;     // idioma_juego: console language (PS5 numbering; 3 = espanol (Espana), 1 = English (US))
	bool        game_language_set = false; // (idioma_juego / idioma in settings.ini)
	std::string menu_language;    // (10-27b) idioma_menu: es, en, pt, fr, it, de (empty: the Windows UI language at start)
	bool        backup_saves = true;
	bool        continue_f1 = false; // (ds-pc-port8) continuar_f1: JUGAR after F1 (save and quit) continues by itself where F1 left
	std::string button_icons = "auto"; // (iconos-xbox) iconos_botones: auto (el ultimo dispositivo usado), playstation, xbox, teclado
	std::string version_warn_skip; // (version-juego) aviso_version_ignorada: "TITULO VERSION" the player said not to be warned about again
	// [Pantalla]
	bool        fullscreen = true;
	bool        launcher_windowed = false; // (lanzador-ventana) lanzador_ventana: F2 in the launcher (the launcher only; the game keeps pantalla_completa)
	int         width = 2560, height = 1440; // the window's (fullscreen: the desktop's size is used)
	// (10-27c) resolucion: the full screen's output resolution, "escritorio" (the desktop's) or WxH (the monitor switched
	// to that mode while the game runs: KYTY_DISPLAY_MODE).
	std::string resolution = "escritorio";
	bool        hdr = false;
	bool        vsync = false;
	bool        gsync = false;
	bool        unlock_fps = false;
	bool        aspect_fit = false;
	std::string aspect = "16:9";
	float       fps_cap = 0.0f; // KYTY_FPS_CAP with G-Sync and unlocked fps without frame generation (0: auto)
	// [Reescalado]
	std::string res = "nativo";
	std::string sharpness = "auto";
	std::string dlss_preset = "auto";
	// (ds-pc-port10) dlss5: DLSS 5 0 No, 1 Suave, 2 Medio, 3 Fuerte (NVIDIA RTX and the user's own nvngx_dlssnr.dll beside
	// "Demon's Souls.exe"); dlss5_no_oficial: 1 loads an nvngx_dlssnr.dll not signed by NVIDIA (KYTY_DLSS_NR_UNSIGNED=1).
	std::string dlss5 = "0";
	bool        dlss5_unsigned = false;
	std::string dlss5_strength = "alta"; // dlss5_intensidad: baja, media, alta (KYTY_DLSS_NR_STRENGTH 0.35 / 0.65 / 1)
	// [FrameGeneration]
	std::string framegen = "sin-fg";
	// [Rendimiento]
	bool        profile16 = false;  // run-windows -Ram16 (ram16.txt): memory only, and only on a PC of 20 GB of RAM or less
	bool        simulate_ram16 = false; // (10-24) "Simular 16 GB RAM": KYTY_SIMULATE_RAM_MB=16384 (and the 16 GB profile)
	bool        safe_gpu = false;   // KYTY_COMPUTE_CHAIN=0
	std::string quality = "standard";
	std::string texture_reduce = "0";
	bool        simulate_vram8 = false;
	bool        simulate_vram6 = false; // (sim-vram6) simular_vram_6gb: as simulate_vram8 with KYTY_SIMULATE_VRAM_MB=6144
	// (sim-equipo, 11-29) Pruebas: "real" o los hilos de CPU (8/12/16 -> KYTY_SIM_CPUS), GB de RAM (8/16 ->
	// KYTY_SIMULATE_RAM_MB, lastre de RAM bloqueada) (la VRAM: simular_vram_8gb / simular_vram_6gb).
	std::string sim_cpu = "real", sim_ram = "real";
	bool        sim_cpu_vieja = false; // (cpu-vieja) sim_cpu_vieja: KYTY_SIM_CPU_VIEJA=1 (4 nucleos / 8 hilos sin V-Cache, mas lenta)
	// (calidad-general) calidad_general: extremo, ultra, cine, rendimiento (default), optimizado, bajo, muy-bajo: the
	// launcher's general quality list (ApplyQualityPreset). equipo_modesto: graphics of 4 GB and CPUs of 4 cores / 8
	// threads (the 4-core waits, a 4 GB video memory budget, Muy bajo, 30 fps with frame generation x2 fixed).
	std::string calidad = "rendimiento";
	// (modo-ps5) modo_ps5: personalizado, rendimiento (PS5 Rendimiento), calidad (PS5 Calidad). ApplyPs5Mode pone todos los
	// ajustes con los valores de la PS5 en ese modo; Ps5ModeOf da "personalizado" en cuanto
	// cualquier ajuste suelto deja de coincidir (lo que se guarda en settings.ini y lo que muestran los menus).
	std::string ps5_mode = "personalizado";
	// (modo-ps5 3d) resolucion_3d_fija: la 3D fija del modo grafico (Ultra/Calidad 2160, Rendimiento 1440, Optimizado 1080, bajos 720; 0 = la de la calidad del
	// reescalador). El reescalador sigue siendo el del jugador: trabaja de esta 3D a la salida (si es igual, de AA nativo).
	int         render3d = 0;
	bool        equipo_modesto = false;
	[[nodiscard]] bool SimActive() const { return sim_cpu != "real" || sim_ram != "real" || simulate_vram6 || sim_cpu_vieja; }
	bool        all_ccds = false;
	bool        shader_turbo = true; // (ds-pc-port37) carga_shaders_maxima: the in-game shader prefetch and warmup on every CPU thread
	std::string precompile_threads = "preguntar"; // (ds-pc-port13) todos (every CPU thread), relajado, preguntar (ask first)
	bool        antilag = false;     // (before 10-27) KYTY_ANTILAG: now antilag_mode
	std::string antilag_mode = "auto"; // AMD frame generation: auto (amd2 on AMD, normal else), amd2, normal, ultra, no
	std::string antilag_dlssg = "reflex"; // NVIDIA frame generation: reflex, normal, ultra (ours, Reflex off)
	std::string reflex = "off"; // (Traído de kytyps5, GPL-2) NVIDIA without DLSS-G: off, on, boost (KYTY_REFLEX, ours)
	// [Graficos] (10-23, the launcher's "Calidad grafica" and "Modos Souls")
	std::string souls_mode = "ninguno"; // ninguno, ligero (30 x2 AMD), equilibrado (45 x2 AMD), ultra, extremo, low (PC low profile)
	bool        gpu8 = false;        // Optimizacion tarjetas 8 GB (the menu sets the light preset)
	std::string shadows = "maximo";  // Sombras cercanas (clave vieja "sombras"): las 2 cascadas cercanas del sol
	std::string shadows_far = "";    // (sombras-lejanas) Sombras lejanas: "" de serie, extremo, ultra, alto, medio, bajo
	std::string draw_far = "";       // (sombras-lejanas) Distancia de dibujado lejana: los mismos niveles
	std::string detail = "alto";     // ultra, muy-alto, alto (the game's), normal, bajo
	std::string ibl = "";            // iluminacion_ibl: mitad (HalfResX), completa (Full); empty: by the output (4K completa, else mitad)
	std::string tess = "";           // teselado: bajo, medio, alto, ultra, extremo; empty: by the output (4K alto, else medio)
	std::string reflections = "alto"; // ultra, alto (the game's), normal, bajo
	std::string object_fade = "alto";
	std::string aa_sharp = "normal"; // ultra, alto, normal (the game's), bajo, no
	std::string rt_light = "0";      // (10-26: removed from the launcher) KYTY_SSGI, never passed now
	std::string ambient_occlusion = "0"; // (10-26: GTAO removed) never passed now
	// (10-27) Ray tracing (hardware): the launcher's six No / Si rows ($hwTbl). Every Souls mode turns them off.
	// (10-27b, the s25 launcher) Only Reflejos, Sombras sol and Luces antorcha/lamparas (rt_particles) are offered and passed;
	// rt_fog / rt_metal / rt_ao stay in settings.ini but are never passed.
	bool        rt_reflections = false, rt_sun = false, rt_fog = false, rt_particles = false, rt_metal = false, rt_ao = false;
	// (10-28) Antorchas (the launcher's hwlamp4): 0 No, 1 Bajo, 2 Medio, 3 Alto (KYTY_HWRT_LIGHTS level, with the RT particles).
	std::string rt_lamps = "";       // empty: from rt_particles (an older settings.ini: Si = 2)
	std::string motes = "0";         // (motes-1031) particulas_volumetricas: 0 No, 1 Sutil, 2 Media, 3 Densa (KYTY_MOTES)
	std::string godrays = "0";       // Luz volumetrica: 0 No, 1 Bajo, 2 Medio, 3 Alto, 4 Ultra (rtx1) (KYTY_GODRAYS + the hidden RT sun pass)
	// (rtx1) Three options of 4 levels each (0 = exactly as before), ds-settings.cpp BuildLaunch "(rtx1)":
	std::string refl_stable = "0";   // reflejos_estables: the floor's reflection without the moving "wave" (rtrefl1, the game's SSR off, Reflejos RT presence)
	std::string shadow_rtx = "0";    // sombras_mejoradas: torch / candle shadows, contact shadows and sun cascades (no filter: Bordes sombras)
	std::string rt_nuevo = "0";      // (rtq2 b) reflejos_rt_nuevos: 0 no, 1 si (compilacion 1: solo traza), 2 depuracion (KYTY_RTN)
	std::string floor_stable = "0";  // (rtq2) suelo_estable: 0 no, 1 si: the game's IBL reflects along the geometric normal (KYTY_RTQ2_IBL)
	std::string ao_rtx = "0";        // oclusion_mejorada: the game's AO moved relative to its own values + its ambient shadowing range
	bool        pure_game = false;   // Juego original: every visual pass the emulator adds off
	// (10-28, ds-torch-1028) The screen-space RT set and the new passes (none needs hardware RT but Hibrido):
	std::string path_tracing = "0";  // (pt1) path_tracing: 0 No, 1 Bajo, 2 Medio, 3 Alto, 4 Ultra (BB_PATHTRACING=1 + BB_PATHTRACING_QUALITY)
	std::string rt_ss_refl = "0";    // reflejos_rt: Reflejos RT 0-6 (KYTY_RT_REFLECTIONS; 4-5: more presence; 6 Hibrido)
	std::string rt_refl_sharp = "0"; // (refl-sharp-1031) nitidez_reflejos_rt: 0 Normal, 1 Alta, 2 Maxima (KYTY_RT_REFLECTIONS_SHARP)
	std::string rt_refl_waves = "0"; // (refl-sharp-1031) ondas_agua_reflejos: 0 Como ahora, 1 Suaves, 2 Espejo (KYTY_RT_REFLECTIONS_WATER_WAVES)
	std::string rt_ssgi = "0";       // luz_rt_pantalla: Luz RT (SSGI) 0 No, 1 Media, 2 Alta, 3 Ultra, 4 Extremo (KYTY_SSGI)
	std::string ssr = "0";           // (fork-weave-efectos) reflejos_pantalla: Reflejos en pantalla 0 No, 1 Bajo, 2 Medio, 3 Alto (KYTY_SSR)
	std::string rt_shadows = "0";    // sombras_rt: Sombras RT de pantalla 0-3 (KYTY_RT_SHADOWS, strength 0.35 / 0.5 / 0.7)
	std::string ao = "0";            // oclusion_ao: Path tracing 0-3 (KYTY_AO + KYTY_AO_HW, ds-ptao-1029); default No
	std::string smoke = "1";         // humo_particulas: Humo y particulas 0 No, 1 Suave (KYTY_SMOKE, ds-particles-1029; ds-pc-port10: no Antorchas level); default Suave
	std::string torch = "0";         // luz_antorchas: Luz de antorchas RT 0-3, 4 Hibrido (KYTY_TORCH, KYTY_TORCH_HW)
	bool        lens_flare = false;  // destellos_lente: KYTY_TORCH_FLARE
	bool        rt_hw_exp = false;   // rt_experimental: hardware RT (the launcher's rthwexp; KYTY_RT_HW_EXPERIMENTAL=1)
	std::string shadow_edges = "0";  // Bordes sombras: 0 Normal, 1 Alta, 2 Muy alta, 3 Ultra (KYTY_SHADOW_FILTER)
	std::string corner_shadow = "0"; // Sombra rincones: 0 Normal, 1 Alta, 2 Maxima (with Oclusion RT only)
	bool        motion_blur = false, dof = true, vignette = true, bloom = true, eye_adapt = true;
	bool        af16 = false;        // KYTY_FORCE_AF=16
	// Texturas (10-25, the launcher's lodbias, default "nitidas"): 0 normales, 1 nitidas (KYTY_TEXTURE_LOD_BIAS=auto),
	// 2 extra nitidas (log2(ratio) - 1 with an upscaler, -0.5 without; at least -2)
	std::string texture_sharpness = "1";
	// [Mandos] (10-23: Launcher-souls.ps1 "Controles")
	bool        kbm = false;         // KYTY_KBM: keyboard and mouse
	float       kbm_sens = 1.0f;     // KYTY_KBM_SENS
	float       kbm_antidz = 0.15f;  // KYTY_KBM_ANTIDZ
	float       kbm_sens_x = 1.0f;   // (raton2) raton_sens_x: KYTY_CAM1_SENS_X (live)
	float       kbm_sens_y = 1.0f;   // (raton2) raton_sens_y: KYTY_CAM1_SENS_Y (live)
	std::string kbm_map;             // KYTY_KBM_MAP
	std::string pad_map;             // KYTY_PAD_MAP
	std::string pad_deadzone = "auto"; // (pad-dz 23-11) mando_zona_muerta: auto (XInput 24%, otros 15%, PlayStation 0) o 0-50 (KYTY_PAD_DEADZONE)
	bool        pad_force_generic = false; // (pad-dinput 23-11) mando_forzar_generico: KYTY_PAD_FORCE_GENERIC
	std::string game_settings;       // (ds-pc-port37) ajustes_juego: "gs_sun=3;gs_spot=1;..." (the launcher's "Ajustes del juego"; "id=0" = the game's own, an absent id = its GameSetting::def, e.g. gs_spot off)
	int         kbm_camera = 0;  // (step5: 0 = the game's own option; was 10)     // (10-28) cp11_Setting_CameraSpeed with keyboard and mouse (5-15; the launcher's kbmcam2)
	bool        kbm_warp = false;    // (10-28) Camara instantanea (frame warp): KYTY_KBM_WARP
	bool        kbm_calibrate = false; // (10-28) the next start measures the camera into kbm_curve.txt (KYTY_KBM_CALIBRATE), once
	// [Configurador] (10-28)
	bool        configured = false;  // the first-start dialog has been shown
	bool        ram16_boost = false; // (11-13) on by default on every PC: less RAM // Mejoras para equipos de 16 GB de RAM: the 16 GB profile + the RAM flush (PCs of 20 GB or less)
	// (perfopts-1107) Opciones de rendimiento: upstream's opt-in switches (all off = the behaviour before them).
	bool        perf_pm4_regfile = true;    // KYTY_PM4_REGFILE=1 (11-22: always on in code, no box; settings.ini not read)
	bool        perf_upload_lanes = true;   // KYTY_UPLOAD_LANES=2 (21-11 log, upload thread -29%, fewer >50 ms seconds; 11-22: always on, no box)
	bool        perf_upload_help = false;   // KYTY_UPLOAD_HELP=2
	bool        perf_spin_gate = false;     // KYTY_SPIN_GATE=1
	bool        cpu_auto = true;            // (cpu-auto) cpu_optimizacion_auto: Optimizacion de CPU automatica
	bool        perf_eager_feedback = true;  // KYTY_EAGER_FEEDBACK=1 (11-22: always on in code, no box)
	bool        perf_feedback_batch = true;  // KYTY_FEEDBACK_BATCH=1 (11-22: always on in code, no box)
	bool        perf_lane_wide = false;     // KYTY_LANE_LOCAL_WIDE=1
	// [Interfaz]
	std::string metrics = "0"; // KYTY_FPS_HUD 0/1/2
	bool        skip_intro        = false; // (11-10) saltar_intro: the PlayStation logo and the opening cinematic skipped
	bool        launcher_ambience = true; // (des-combo-1108) lanzador_ambiente: fog and ash in the launcher
	bool        launcher_more = false; // (lanzador-flecha) lanzador_mas: the launcher's extra rows above JUGAR unfolded
	bool        start_menu = true; // (10-27b) menu_inicio: the launcher-style menu before the game
	bool        rumble = true;
	float       rumble_gain = 4.0f;
	float       volume = 100.0f; // [volumen-general] volumen_general: 50-300 %, 100 = as the game mixes it
	// [Multijugador] (online5) multijugador=1: the online (messages, stains, ghosts, co-op, invasions) through our server
	// (online-def) On by default for new players (no settings.ini, as the release zip ships): an explicit multijugador=0
	// saved in settings.ini still wins. Server down: the game plays offline as before (ds-main.cpp, ReachableServer).
	bool        multiplayer = true;
	bool        randomizer = false;    // (rando1) randomizer=1: offline, "Trofeos Randomizer" (KYTY_DS_RANDOMIZER)
	bool        randomizer_cross = true;  // (rando20) KYTY_DS_RANDOMIZER_CROSS=1; (rando30) encendido por defecto, clave randomizer_mundos
	int         randomizer_difficulty = 2; // (rando27) randomizer_dificultad: 1 facil, 2 intermedio, 3 dificil (KYTY_DS_RANDOMIZER_DIFICULTAD)
	bool        contrarreloj = false;  // (crono2) contrarreloj=1: with the randomizer, the CONTRARRELOJ 20:00 starts by itself (KYTY_CONTRARRELOJ)
	int         randomizer_seed = 0;   // (rando1) randomizer_semilla: the same seed, the same draw (0: a new one each launch)
	bool        no_cheats = false; // (stats1) sin_trucos=1: "Deshabilitar trucos y mejoras" (F2: no Trucos / Armas y objetos, every cheat forced off)
	// (online-def) The public server by default: "127.0.0.1" made every new player a host (ds-main.cpp started a server on
	// his PC and the game joined it, alone). 127.0.0.1 saved in settings.ini (the owner's PC) keeps its own server.
	std::string online_server = "bloodbornetdj67.duckdns.org"; // = Port::Online::kPublicServer (ds-online.h)
	std::string online_name;                 // the account (F2 / launcher: "Crear cuenta")
	std::string online_password;
	std::string online_password_new; // (cuenta-clave) multijugador_clave_nueva: a new password written with the server down; the server still has online_password (the game logs in with it) until /cuenta/cambiar says OK
	bool        online_pending = false; // (cuenta-auto) multijugador_cuenta_pendiente=1: name + password chosen at JUGAR, not created on the server yet (it did not answer): created in the background
	bool        chat_translate = true; // (chat-tr) chat_traducir: the messages received, in the menu language
	// (voz1) Chat de voz with the players of the same session (co-op / duel). (voz2) 0 off, 1 on (default; the voz1 build's
	// 2, open mic, reads as 1): the others are heard, my microphone is open mic unless silenced (voice_mic).
	int         voice_mode   = 1;   // chat_voz
	bool        voice_mic    = false; // (voz2) chat_voz_micro: 0 my microphone silenced (default, also for the voz1 build's settings), 1 active
	std::string voice_key    = "V"; // chat_voz_tecla: SDL key name that toggles my microphone (pad: the mic button / START + Square)
	int         voice_volume = 100; // chat_voz_volumen: 0-300 % (voz-vol)
	std::string voice_muted;        // chat_voz_silenciados: account names, comma separated
	bool        voice_notice = false; // chat_voz_aviso_visto2: the first-time notice was shown ((voz2) a new key: the voz1 one told push to talk)
	bool        telemetry = true; // (telemetria1) telemetria_rendimiento: the anonymous performance summary of each session to our server (ds-telemetria.h)
	std::string online_friends; // (chat1) multijugador_amigos: account names, comma separated
	// [Avanzado]
	std::string extra; // KEY=VALUE;KEY=VALUE (run-windows -Set; KEY= removes it)
};

std::filesystem::path IniFsPath(const std::string& utf8); // (ini-ruta) a UTF-8 path as a wide filesystem path
bool        LoadSettings(const std::string& path, Settings* settings); // false: no file (the defaults stay)
// (ini-ruta) LoadSettings(target) also reads `locked` (a read-only settings.ini) after it: its keys with a value win.
// Empty: none (ds-main SettingsIniPath sets it).
void        SetSettingsLock(const std::string& target, const std::string& locked);
bool        SaveSettings(const std::string& path, const Settings& settings);
std::string SettingsText(const Settings& settings);                         // (lanzador-recuerda) what SaveSettings writes
bool        SaveSettingsText(const std::string& path, const std::string& text); // (written whole, through a .tmp)
const char* FrameGenLabel(const std::string& id);

using EnvList = std::vector<std::pair<std::string, std::string>>;

struct LaunchPlan {
	EnvList                  env;     // set before the emulator starts (empty value: removed)
	std::vector<std::string> args;    // the emulator's command line after argv[0]
	std::vector<std::string> notes;   // what was adjusted (logged)
	double                   ratio = 0.0;
	int                      vblank = 60;
};

// The PC (ds-main.cpp: the dedicated graphics card first, as Launcher-souls.ps1's Select-BestGpu).
struct PcInfo {
	std::string gpu;        // the graphics card's name
	uint64_t    vram = 0;   // its dedicated memory (bytes)
	std::string cpu;
	int         ram_gb = 0;
	int         screen_h = 0; // the monitor's real height (FSR 900p)
	int         screen_w = 0, refresh_hz = 0; // (10-28) the monitor's width and refresh rate
	int         cpu_cores = 0, cpu_threads = 0; // (10-28)
	bool        nvidia = true, amd = false;
	std::string recommended, expected; // the launcher's graphics card table ($gpuDb)
	bool        unsupported = false;
};
void RecommendFor(PcInfo* pc); // fills recommended / expected / unsupported from `gpu`
// (10-24) Launcher-souls.ps1 Test-LowRam: a PC of 20 GB of RAM or less, or "Simular 16 GB RAM".
bool LowRam(const Settings& settings, const PcInfo& pc);
bool SinDlssFrameGen(const std::string& gpu); // (rev-22) an NVIDIA card known to have no DLSS frame generation (RTX 20 / 30)
// The driver cache key (KYTY_DRIVER_CACHE_KEY) and the translation switches the game and the precompile must share.
// "Bordes sombras" (KYTY_SHADOW_FILTER 1-3) changes the SPIR-V of the lighting shaders at translation: each level has a
// cache of its own (level 0: the one before), so a precompile made at another level is not taken for this one's.
std::string DriverCacheKey(const Settings& settings);
// (ds-pc-port37) "Ajustes del juego", the emulator launcher's (Launcher-souls.ps1 $gameSettings): the engine's own convars,
// each at the game's own value (0) or a level (1-5; on / off ones: 1 No, 2 Si). Their convars go in KYTY_GAME_CONVARS_EXTRA.
struct GameSetting {
	const char* id;
	const char* section;
	bool        onoff;
	const char* name;
	const char* levels[5]; // convars of level 1..5 (on / off: 1 and 2)
	const char* tip;
	int         def = 0;   // level when the id is absent from ajustes_juego (0 = the game's own; gs_spot: 1 No)
};
const GameSetting* GameSettings(size_t* count);
int  GameSettingLevel(const Settings& settings, const char* id);
void SetGameSettingLevel(Settings* settings, const char* id, int level);
void ResetGameSettings(Settings* settings); // "Todo predeterminado": every entry at Predeterminado (explicit 0 where def != 0)
std::string GameSettingsConvars(const Settings& settings);
// (reescalado-vivo 5) La tabla unica de valores por nivel (lanzador y menu del juego): Distancia, Reflejos,
// Desvanecimiento, Nitidez del AA, Detalle, Sombras; y IBL + Teselado (las que van despues).
std::string LevelConvarsMain(const Settings& settings);
// (reescalado-vivo 6) The launcher's 3D for an upscaler's ratio (also the game menu's, live).
double LauncherRatio(const std::string& upscaler, double ratio, int out_h, bool nvidia);
int    LauncherRenderHeight(const std::string& upscaler, double ratio, int out_h, bool nvidia);
std::string LevelConvarsExtra(const Settings& settings, bool cine4k);
std::string ShadowFilterLevel(const Settings& settings); // "" (0) or "1".."3"

// `title_id` from sce_sys/param.json (empty: unknown, the Demon's Souls engine settings still apply: this is its port).
LaunchPlan BuildLaunch(const Settings& settings, const std::string& title_id, const PcInfo& pc = {});

// (10-28) The Configurador: the best settings for this PC from the hardware-tier table (ds-settings.cpp, calibrated
// on an RTX 5080 + Ryzen 9 9950X3D at 4K). Writes only graphics, ray tracing and the RAM option into `settings`;
// returns the explanation lines ("Hemos elegido: ...").
std::vector<std::string> Optimize(const PcInfo& pc, Settings* settings);
// (10-29) The output height (full screen mode / desktop, or the window), and the IBL / tessellation defaults for it
// (4K: completa + alto, else mitad + medio). ResolveQualityAuto fills an empty ibl / tess with them.
int  OutputHeight(const Settings& settings, const PcInfo& pc);
// (cine-auto, 20/12, el usuario) Por que el juego arranca en su modo cinematico (sin tope de 30; la 3D sigue siendo la
// del reescalador: display mode 5, demonsSoulsRenderSize.cpp InstallForcedMode / gameArgs.cpp RenderConfig_PS5_High):
// Modo grafico Extremo o PS5 Calidad, Modo Souls extremo, o salida 4K (salvo los modos de rendimiento: PS5 Rendimiento,
// Optimizado, PC bajos recursos, y los Modos Souls de FG fija). nullptr: modo rendimiento, como siempre.
// KYTY_CINE_AUTO=0 en el entorno: siempre nullptr (siempre rendimiento, como antes del 20/12).
const char* CineAutoReason(const Settings& settings, const PcInfo& pc);
void SetQualityForOutput(Settings* settings, int out_h);
void ResolveQualityAuto(Settings* settings, const PcInfo& pc);
// Ray tracing rows (Reflejos, Antorchas, Luz volumetrica, and since 10-28 Oclusion ambiental (8), Luz de antorchas RT (16),
// Destellos de lente (32), Sombras RT (64)) turned off in the menu are applied live (PortLive::rt_off);
// turning them on, or anything else, needs a restart.
int  LiveRtOff(const Settings& launched, const Settings& now); // the PortLive::rt_off mask
// (The Antorchas level: rt_lamps, or rt_particles of an older settings.ini.)
std::string LampLevel(const Settings& settings);

// Settings whose change needs a restart (everything the menu does not apply live).
bool NeedsRestart(const Settings& launched, const Settings& now);

// The launcher's presets (Set-PresetLight / Max / Ultra / Extreme and Souls equilibrado) on the graphics settings.
void ApplyPreset(Settings* settings, const std::string& preset); // ligero, maximo, equilibrado, ultra, extremo, low
// (calidad-general) The general quality list: every graphics field the port has (the game's own settings it writes
// on the convar line / live, and the emulator's), and the 3D's size through the upscaler the user has. Logged.
extern const Choice kCalidades[];
extern const int    kCalidadCount;
void ApplyQualityPreset(Settings* settings, const std::string& level);
// (modo-ps5) The PS5's own two modes, from the game (FUN_0090a600's display-mode table, renderconfig_ps5_perf / _high):
// Rendimiento = display mode 3 (3D 2560x1440 for a 3840x2160 output, ratio 1.5, the game's TAA upsample, 60 fps, IBL
// HalfResX, tessellation 8 / 0.04 / 12 / 3); Calidad = display mode 4 (3D = output, TAA, 30 fps, IBL Full, tessellation
// 18 / 0.02 / 15 / 3). Both: 2 cascades, the game's own shadows / LOD / reflections / fade / AA, no emulator extras.
extern const Choice kPs5Modes[];
extern const int    kPs5ModeCount;
// Sets every field of that mode (mode "personalizado": only ps5_mode) and logs "[aplicar-resumen]" with the preset and
// every value before -> after. where: who applied it (lanzador, F2, menu del juego), for the log.
void        ApplyPs5Mode(Settings* settings, const std::string& mode, const char* where);
std::string Ps5ModeOf(const Settings& settings);
// (modo-grafico manda) Llamar una vez por fotograma / lectura donde el jugador edita filas: una fila de calidad cambiada
// a mano que ya no casa con el modo lo pasa a Personalizado (reescalador, calidad del reescalado y salida no cuentan).
void Ps5TrackEdits(Settings* settings, const char* where);   // "rendimiento" / "calidad" while every field matches, else "personalizado"
int         Ps5RenderHeight(const std::string& mode, int out_h); // the PS5's 3D height for that mode at this output
// (modo-grafico 3d) La 3D fija del modo: ultra/calidad 2160, rendimiento 1440, optimizado 1080, bajos-recursos 720, otro 0.
int         Ps5Fixed3D(const std::string& mode);
int         ModeMaxOutputHeight(const Settings& s); // (12-10 f) tope de salida del modo (0 = sin tope: Extremo / Calidad / Personalizado)
void        CapModeResolution(Settings* s);         // (12-10 f) baja la resolucion guardada al tope del modo
bool        SoulsOwnResolution(const std::string& souls_mode); // (12-10 f) modo Souls: 1080p por defecto, sin 3D fija
std::string Ps5DefaultResolution(const std::string& mode); // (12-10 e) salida por defecto al elegir el modo en el lanzador
std::string Ps5PickResolution(const std::string& want, const std::vector<std::string>& modes); // la pedida o la mayor disponible
// (modo-grafico pantalla, 12-10) La resolucion base del Modo grafico ("3840x2160", "2560x1440", "1920x1080", "1280x720");
// "" en Personalizado. Lo que muestra la fila Resolucion de pantalla (menu del juego, lanzador, F2) con un modo puesto.
std::string Ps5BaseResolution(const std::string& mode);
std::string Ps5ModeLabel(const std::string& mode); // "" en Personalizado
// La 3D fija en uso a esta salida (0: ninguna). Por encima de la salida se limita a la salida (los reescaladores no
// aceptan una entrada mayor que su salida); *limited dice si se limito.
int         Fixed3DAt(const Settings& settings, int out_h, bool* limited = nullptr);
// El jugador cambio el Reescalado (old_res -> settings->res): reescalador y calidad no tocan la 3D del modo; una altura 3D
// propia (juego-*, ps5-rendimiento) es la 3D a mano (quita la 3D fija: el modo pasa a Personalizado).
void        Res3DChosen(Settings* settings, const std::string& old_res, const char* where);
// (10-26) Choosing any Souls mode: every ray tracing row to No.
void RtAllOff(Settings* settings);
// Souls ligero / equilibrado / PC low profile: frame generation fixed at AMD x2, the game at 30 / 45 / 30.
bool FixedFg(const Settings& settings);
// (menu-22) Los fps reales fijos con FG x2: 30 / 40 / 45 (un Modo Souls de FG fija, o frame_generation=amd-30x2...); 0: sin fijar.
int FgFijaRitmo(const Settings& settings);

// (trucos-online) Cheats and online are mutually exclusive. MarkCheatsUsed: a cheat action succeeded in this process
// (souls set, Nivel personaje applied, something from Armas y objetos; a switch on counts only while it is on); logged once. CheatsUsed: that happened, so
// online cannot be turned on and a launch from this process starts offline (BuildLaunch / ds-main).
void MarkCheatsUsed(const char* what);
bool CheatsUsed();
// (trucos-online) KYTY_TRUCOS_ONLINE=1 (off by default): cheats do not turn the online off; online with cheats plays
// _SaveData-trucos. CheatsBlockOnline: CheatsUsed() unless that switch is on (the old behaviour without it).
bool CheatsOnlineAllowed();
bool CheatsBlockOnline();
// (trucos-partida) Two saves: the clean one (_SaveData, the online mode always plays it) and the cheats' one
// (_SaveData-trucos, offline only). SelectSaveAtStart (ds-main, before the game mounts a save): online or the randomizer
// -> clean; offline -> the cheats' one when port-partida.ini says so and it exists. RequestCheatSave (before every cheat
// action): true when the session already saves in the cheats' save; otherwise starts the switch (a copy of _SaveData,
// on a worker, once the game is not saving) and returns false. CheatSaveState: 0 clean, 1 switching, 2 cheats, 3 failed.
// CheatSaveOffline / SetCheatSaveOffline: port-partida.ini (offline starts use the cheats' save), from the next start.
void SelectSaveAtStart(bool online, bool rando); // (rando-partida) rando: _SaveData-randomizer. (paths relative: the game runs in the port's folder, like libSaveData)
bool RequestCheatSave();
int  CheatSaveState();
bool CheatSaveExists();
bool CheatSaveOffline();
void SetCheatSaveOffline(bool on);

// (rando-online) Randomizer online por salas. Codigo de sala (8 letras, base32 sin I/L/O/U): semilla (20 bits), nivel
// (2), mundos (1), version 1 (rotacion por muerte apagada online) y una suma de 16 bits; lo crea uno y lo escriben los
// demas, asi todos cargan el mismo mundo. RandoSalaKey: la clave que separa en el servidor a los jugadores de esta
// configuracion (KYTY_DS_SALA, libs/network.cpp); nunca 0, bit 31 puesto.
std::string RandoSalaCode(int seed, int difficulty, bool cross);
bool        RandoSalaDecode(const std::string& code, int* seed, int* difficulty, bool* cross);
uint32_t    RandoSalaKey(int seed, int difficulty, bool cross);

} // namespace Port

#endif // EMULATOR_SRC_PORT_DS_SETTINGS_H_
