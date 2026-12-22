// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#include "port/ds-settings.h"

#include "port/ds-tables.h"
#include "port/ds-i18n.h"
#include "port/ds-online.h"
#include "libs/saveDataInfo.h" // (trucos-partida)
#include "local/vram8.h"
#include "local/vram-total.h" // (vram-total)
#include "local/cpu5-hibrido.h" // (cpu5-hibrido)
#include "local/cpu-auto.h"     // (cpu-auto)

#include <algorithm>
#include <atomic>
#include <thread>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <ctime> // (rando1)

namespace Port {

// (17/12) 3D = salida / ratio, nunca por debajo de 1080 lineas si la salida es de 1080 o mas (el camino PS5 Pro del juego
// sale negro por debajo: 1440 / 1.5 = 960).
static long Ds3d(int out_h, double ratio) {
	const long r = std::lround(out_h / ratio);
	// (17/12, el usuario: "no reescala a 1080p") A 1080p de salida como su fork (InstallRenderSize: salida / ratio, minimo
	// 720): FSR/DLSS Calidad desde 720. El suelo de 1080 solo por encima de 1080 (1440 / 1.5 = 960 salia negro).
	// (17/12, el usuario) Como su fork (LeastRenderHeight + InstallRenderSize): entre 360 (salidas por debajo de 4K, y FSR 4)
	// y la salida; 720 de minimo a 4K (2160 / 3 = 720: con FSR 4 da lo mismo).
	const long least = out_h < 2160 ? 360 : 720;
	return r < least ? least : (r > out_h ? out_h : r);
}
// Launcher-souls.ps1 $resModes (the deployed launcher's list, labels as there).
const ResMode kResModes[] = {
    // (10-27) Launcher-souls.ps1 $resModes: its labels; DLSS Calidad 1.333 (10-21: DLSS goes out at 4K inside, the game's
    // PS5 Pro path: it takes 1080 lines or more; 1440 / 1.5 = 960 left the picture black).
    {"nativo", "1440p nativo", 1440, ""},
    {"dlss-dlaa", "DLSS DLAA", 1.0, "dlss"},
    {"dlss-ucalidad", "DLSS U.calidad", 1.3, "dlss"},
    {"dlss-calidad", "DLSS Calidad", 1.5, "dlss"}, // (17/12, el usuario: 4K con DLSS Calidad = 1440p interno; nunca menos de 1080 lineas, Ds3d)
    {"dlss-equilibrado", "DLSS Equilib.", 1.72, "dlss"},
    {"dlss-rendimiento", "DLSS Rendim.", 2.0, "dlss"},
    {"dlss-urendimiento", "DLSS U.rendim.", 3.0, "dlss"}, // (10-28) 2160 / 3 = 720; below 4K BuildLaunch snaps it to 720
    {"xess-aa", "XeSS AA", 1.0, "xess"},
    {"xess-ucalidad-plus", "XeSS U.cal.+", 1.3, "xess"},
    {"xess-ucalidad", "XeSS U.calidad", 1.5, "xess"},
    {"xess-calidad", "XeSS Calidad", 1.7, "xess"},
    {"xess-equilibrado", "XeSS Equilib.", 2.0, "xess"},
    {"xess-rendimiento", "XeSS Rendim.", 2.3, "xess"},
    {"fsr-aa", "FSR AA nativo", 1.0, "fsr"},
    {"fsr-ucalidad", "FSR U.calidad", 1.3, "fsr"},
    {"fsr-calidad", "FSR Calidad", 1.5, "fsr"},
    {"fsr-equilibrado", "FSR Equilib.", 1.72, "fsr"},
    {"fsr-rendimiento", "FSR Rendim.", 2.0, "fsr"},
    {"fsr-900", "FSR 900p (AA)", 1.6, "fsr"},
    // (10-28) AMD FSR 4 (the v07 INT8 model, src/local/fsr4-sr.h; fsr4_shaders next to the exe): its own upscaler, one model
    // per preset (Launcher-souls.ps1 ds-torch-1028). Output at the display's size; the 3D down to 360 lines.
    {"fsr4-aa", "FSR 4 Nativo (AA)", 1.0, "fsr4", "native"},
    {"fsr4-calidad", "FSR 4 Calidad", 1.5, "fsr4", "quality"},
    {"fsr4-equilibrado", "FSR 4 Equilibrado", 1.7, "fsr4", "balanced"},
    {"fsr4-rendimiento", "FSR 4 Rendimiento", 2.0, "fsr4", "performance"},
    {"fsr4-urendimiento", "FSR 4 Ultra rendimiento", 3.0, "fsr4", "ultraperf"},
    {"fsr4-dinamico", "FSR 4 Dinámico", 1.5, "fsr4", "drs"},
    // (10-28) Launcher-souls.ps1's "juego" modes: no upscaler, the game's own upscale from this 3D height (KYTY_RENDER_HEIGHT).
    {"juego-1080", "1080p juego", 1080, ""},
    {"juego-900", "900p juego", 900, ""},
    {"juego-720", "720p juego", 720, ""},
    // (modo-ps5) PS5 Rendimiento's own: no upscaler, the game's TAA upsample from output / 1.5 (display mode 3 of
    // FUN_0090a600: 2560x1440 -> 3840x2160). Here value is that ratio (Ps5RenderHeight), not a height.
    {"ps5-rendimiento", "PS5 Rendimiento (TAA del juego, 3D / 1,5)", 1.5, ""},
};
const int kResModeCount = static_cast<int>(sizeof(kResModes) / sizeof(kResModes[0]));

// (sim-equipo) The test module's choices (Opciones avanzadas > Simular equipo pequeno).
const Choice kSimCpu[]  = {{"real", "CPU: la real"}, {"8", "CPU: 8 hilos (4 nucleos)"}, {"12", "CPU: 12 hilos (6 nucleos)"},
                           {"16", "CPU: 16 hilos (8 nucleos)"}};
const int    kSimCpuCount  = 4;
const Choice kSimRam[]  = {{"real", "RAM: la real"}, {"8", "RAM: 8 GB"}, {"16", "RAM: 16 GB"}};
const int    kSimRamCount  = 3;
const Choice kSharpness[] = {{"auto", "Nitidez: auto"}, {"0", "Nitidez: 0"}, {"0.25", "Nitidez: 25%"}, {"0.5", "Nitidez: 50%"}, {"0.75", "Nitidez: 75%"}, {"1", "Nitidez: 100%"}};
const int    kSharpnessCount = 6;
const Choice kDlssPresets[] = {{"auto", "DLSS auto"}, {"K", "DLSS 4 (K)"}, {"L", "DLSS 4.5 (L)"}, {"M", "DLSS 4.5 (M)"}};
const int    kDlssPresetCount = 4;
const Choice kQualities[] = {{"ultra", "Ultra"}, {"standard", "Máximo"}, {"high", "Alto"}, {"low", "Medio"}, {"optimizado", "Optimizado"}, {"lowest", "Bajo"}}; // draw distance (LOD)
const int    kQualityCount = 6;
const Choice kTextureReduce[] = {{"completo", "Ultra (completas)"}, {"0", "Máximo"}, {"h", "Alto"}, {"1", "Medio"}, {"o", "Optimizado"}, {"2", "Bajo"}};
const int    kTextureReduceCount = 6; // (modo-grafico) "completo": enteras de verdad (KYTY_TEXTURE_REDUCE=0, sin el paso a "h")
const Choice kShadows[] = {{"maximo", "Máximo"}, {"alto", "Alto"}, {"medio", "Medio"}, {"optimizado", "Optimizado"}, {"bajo", "Bajo"}, {"muy-bajo", "Muy bajo"}};
const int    kShadowCount = 6;
// (sombras-muy-bajo) [Ghidra] Sombras "Muy bajo": RenderShadowCascade FUN_00a13e60 calls the VirtualGeometry shadow
// pass FUN_00a57af0 only while cascade < r_virtualGeometryNumShadowCascades (cfg+0xa00), so 0 drops it in every
// cascade (FUN_00a54c10 then culls 0+2 views, mask 0b11, no shadow views). The mesh cascades (FUN_00ab57d0) stay on
// with every split at 5 m: they still clear their map each frame (no stale shadows; r_enableCascadeShadows cfg+0xcd
// is NOT used: with it off CascadedShadows 0xa11220 and FUN_00ab1acb skip the maps and their matrices, which keep
// the last frame's). Spot, ambient (+0x10c) and contact (+0x91) shadows off.
extern const char* const kShadowsMuyBajo =
    "r_virtualGeometryNumShadowCascades=0;sunShadowMaxDistance=5;sunShadowCascadeDistance0=5;sunShadowCascadeDistance1=5;"
    "sunShadowCascadeDistance2=5;sunShadowCascadeDistance3=5;sunShadowLightDistance=1000;r_enableAmbientShadowing=false;"
    "r_enableSpotShadows=false;r_contactShadowsEnabled=false";
// (sombras-lejanas) De serie (empty: nothing written, the game's own) first; then the five levels.
const Choice kFarLevels[] = {{"", "De serie"}, {"extremo", "Extremo"}, {"ultra", "Ultra"}, {"alto", "Alto"}, {"medio", "Medio"}, {"bajo", "Bajo"}};
const int    kFarLevelCount = 6;
// (sombras-lejanas-muy-bajo) Sombras lejanas tiene ademas Muy bajo (el usuario): 30 / 60 m
const Choice kShadowFarLevels[] = {{"", "De serie"}, {"extremo", "Extremo"}, {"ultra", "Ultra"}, {"alto", "Alto"}, {"medio", "Medio"}, {"bajo", "Bajo"}, {"muy-bajo", "Muy bajo"}};
const int    kShadowFarLevelCount = 7;
const Choice kIbl[] = {{"baja", "Baja"}, {"mitad", "Media"}, {"completa", "Alta"}}; // EIBLResolution HalfXY 3, HalfX 1, Full 0
const int    kIblCount = 3;
// (calidad-general) + the PS4 consoles' own (the game's renderconfig_ps4_neo / ps4_base): PS4 Pro 5 / 0.05 / 9 / 3,
// PS4 7 / 0.05 / 11 / 3; "medio" is renderconfig_ps5_perf's, "alto" renderconfig_ps5_high's.
const Choice kTess[] = {{"no", "Apagado"}, {"muy-bajo", "Muy bajo"}, {"bajo", "Bajo"}, {"medio", "Medio"}, {"alto", "Alto"}, {"ultra", "Ultra"}, {"extremo", "Extremo"}};
const int    kTessCount = 7; // (11-30) old ps4pro / ps4 / optimizado read as "bajo"
const Choice kDetails[] = {{"ultra", "Ultra"}, {"muy-alto", "Muy alto (cine)"}, {"alto", "Alto (rendimiento de PS5)"}, {"normal", "Normal"}, {"optimizado", "Optimizado"}, {"bajo", "Bajo"}};
const int    kDetailCount = 6;
const Choice kReflections[] = {{"ultra", "Ultra"}, {"alto", "Alto (de serie)"}, {"normal", "Normal"}, {"optimizado", "Optimizado"}, {"bajo", "Bajo"}};
const int    kReflectionCount = 5;
const Choice kAaSharp[] = {{"ultra", "Ultra"}, {"alto", "Alto"}, {"normal", "Normal (de serie)"}, {"optimizado", "Optimizado"}, {"bajo", "Bajo"}, {"no", "No"}};
const int    kAaSharpCount = 6;
const Choice kShadowEdges[] = {{"0", "Normal"}, {"1", "Alta"}, {"2", "Muy alta"}, {"3", "Ultra"}};
const int    kShadowEdgeCount = 4;
const Choice kCornerShadows[] = {{"0", "Normal"}, {"1", "Alta"}, {"2", "Máxima"}};
const int    kCornerShadowCount = 3;
const Choice kTextureSharpness[] = {{"0", "Texturas: normales"}, {"1", "Texturas: nitidas"}, {"2", "Texturas: extra nitidas"}};
const int    kTextureSharpnessCount = 3;
const Choice kAntiLagAmd[] = {{"amd2", "Anti-Lag 2 (AMD)"}, {"normal", "Anti-Lag"}, {"ultra", "Anti-Lag Ultra"}, {"no", "Anti-Lag: no"}};
const int    kAntiLagAmdCount = 4;
const Choice kAntiLagOther[] = {{"no", "Anti-Lag: no"}, {"normal", "Anti-Lag"}, {"ultra", "Anti-Lag Ultra"}};
const int    kAntiLagOtherCount = 3;
const Choice kAntiLagDlssg[] = {{"reflex", "Reflex (NVIDIA)"}, {"normal", "Anti-Lag"}, {"ultra", "Anti-Lag Ultra"}};
const int    kAntiLagDlssgCount = 3;
const Choice kReflexOwn[] = {{"off", "Reflex: Off"}, {"on", "Reflex: On"}, {"boost", "Reflex: Boost"}};
const int    kReflexOwnCount = 3;
const Choice kRtReflLevels[] = {{"0", "No"}, {"1", "Bajo"}, {"2", "Medio"}, {"3", "Alto"}, {"4", "Ultra"}, {"5", "Extremo"},
                              {"6", "H\xC3\xAD" "brido"}}; // (refl-hybrid-1028) Hibrido = Alto + the hardware fill
const int    kRtReflLevelCount = 7;
// (pt1) Path tracing (BB_PATHTRACING): sombras del sol trazadas por hardware y (pt1e) el relleno de "Reflejos RT" donde su rayo
// de pantalla falla; No = nada cambia.
const Choice kPathTracingLevels[] = {{"0", "No"}, {"1", "Bajo"}, {"2", "Medio"}, {"3", "Alto"}, {"4", "Ultra"}};
const int    kPathTracingLevelCount = 5;
const Choice kRtReflSharp[] = {{"0", "Normal"}, {"1", "Alta"}, {"2", "M\xC3\xA1xima"}}; // (refl-sharp-1031)
const int    kRtReflSharpCount = 3;
const Choice kMotesLevels[] = {{"0", "No"}, {"1", "Sutil"}, {"2", "Media"}, {"3", "Densa"}}; // (motes-1031)
const int    kMotesLevelCount = 4;
const Choice kRtReflWaves[] = {{"0", "Como ahora"}, {"1", "Suaves"}, {"2", "Espejo"}}; // (refl-sharp-1031)
const int    kRtReflWavesCount = 3;
const Choice kRtLightLevels[] = {{"0", "No"}, {"1", "Media"}, {"2", "Alta"}, {"3", "Ultra"}, {"4", "Extremo"}};
const int    kRtLightLevelCount = 5;
const Choice kRtLevels[] = {{"0", "No"}, {"1", "Bajo"}, {"2", "Medio"}, {"3", "Alto"}};
extern const Choice kVolLevels[] = {{"0", "No"}, {"1", "Bajo"}, {"2", "Medio"}, {"3", "Alto"}, {"4", "Ultra"}}; // (rtx1)
extern const int    kVolLevelCount = 5;
const Choice kRtx1Levels[] = {{"0", "No"}, {"1", "Bajo"}, {"2", "Medio"}, {"3", "Alto"}, {"4", "Ultra"}}; // (rtx1)
const int    kRtx1LevelCount = 5;
const Choice kRtq2OnOff[] = {{"0", "No"}, {"1", "Sí"}}; // (rtq2) Suelo estable
const int    kRtq2OnOffCount = 2;
const Choice kRtnLevels[] = {{"0", "No"}, {"1", "Sí"}, {"2", "Depuración"}}; // (rtq2 b)
const int    kRtnLevelCount = 3;
// (ds-particles-1029) No, Suave. (ds-pc-port10) Its "Antorchas" level (the smoke lit by the torch light) is gone with
// the torch light: an old 2 is Suave.
const Choice kSmokeLevels[] = {{"0", "No"}, {"1", "Suave"}};
const int    kSmokeLevelCount = static_cast<int>(sizeof(kSmokeLevels) / sizeof(kSmokeLevels[0]));
const int    kRtLevelCount = 4;
const Choice kTorchLevels[] = {{"0", "No"}, {"1", "Bajo"}, {"2", "Medio"}, {"3", "Alto"}, {"4", "Híbrido"}};
const int    kTorchLevelCount = 5;
const Choice kDlss5Levels[] = {{"0", "No"}, {"1", "Suave"}, {"2", "Medio"}, {"3", "Fuerte"}}; // (ds-pc-port10)
const int    kDlss5LevelCount = 4;
const Choice kDlss5Files[] = {{"0", "Oficial (firmado por NVIDIA)"}, {"1", "No oficial (bajo tu responsabilidad)"}};
const int    kDlss5FileCount = 2;
const Choice kDlss5Strengths[] = {{"baja", "Baja"}, {"media", "Media"}, {"alta", "Alta"}};
const int    kDlss5StrengthCount = 3;
const Choice kYesNo[] = {{"0", "No"}, {"1", "Sí"}};
const int    kYesNoCount = 2;
const Choice kButtonIcons[] = {{"auto", "Autom\xC3\xA1tico (seg\xC3\xBAn el mando)"},
                               {"playstation", "PS5"},
                               {"xbox", "Xbox"},
                               {"teclado", "Teclado y rat\xC3\xB3n"}}; // (tipo-mando) el usuario 17/12: elegir PS5 o Xbox
const int    kButtonIconCount = 4;
const Choice kSoulsModes[] = {{"ninguno", "Personalizado (ningun modo)"},
                              {"ligero", "Modo Souls ligero"},
                              {"ligero-plus", "Modo Souls ligero +"},
                              {"equilibrado", "Modo Souls equilibrado"},
                              {"sin-tirones", "Optimizado 16 GB RAM / 8 GB VRAM"}};
const int    kSoulsModeCount = 5; // (12-10, el usuario) Modo Souls ultra, extremo y PC low profile quitados (LoadSettings los migra)
const Choice kMetrics[] = {{"0", "No"}, {"1", "FPS"}, {"2", "FPS + detalle"}};
const int    kMetricsCount = 3;
const Choice kLanguages[] = {{"3", "Español (Espana)"}, {"20", "Español (Latinoamerica)"}, {"1", "English (US)"},
                             {"18", "English (UK)"},    {"2", "Francais"},                 {"4", "Deutsch"},
                             {"5", "Italiano"},         {"7", "Portugués (Portugal)"},     {"17", "Portugués (Brasil)"},
                             {"0", "Japanese"},         {"11", "Chinese (Simplified)"}};
const int    kLanguageCount = 11;

namespace {

std::string Trim(std::string s) {
	const auto not_space = [](unsigned char c) { return c != ' ' && c != '\t' && c != '\r' && c != '\n'; };
	s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
	s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
	return s;
}

bool Bool(const std::string& v, bool fallback) {
	if (v == "1" || v == "si" || v == "true" || v == "on") return true;
	if (v == "0" || v == "no" || v == "false" || v == "off") return false;
	return fallback;
}

std::string Num(double v) {
	char text[32];
	std::snprintf(text, sizeof(text), "%g", v);
	return text;
}

// The environment as run-windows.ps1's ordered hashtable.
struct Env {
	EnvList list;
	int     Find(const std::string& key) const {
        for (size_t i = 0; i < list.size(); i++)
            if (list[i].first == key) return static_cast<int>(i);
        return -1;
	}
	bool        Has(const std::string& key) const { return Find(key) >= 0; }
	std::string Get(const std::string& key) const { return Has(key) ? list[Find(key)].second : std::string(); }
	void        Set(const std::string& key, const std::string& value) {
        if (const int i = Find(key); i >= 0) list[i].second = value;
        else list.emplace_back(key, value);
	}
	void Remove(const std::string& key) {
		if (const int i = Find(key); i >= 0) list.erase(list.begin() + i);
	}
	void Default(const std::string& key, const std::string& value) {
		if (!Has(key)) Set(key, value);
	}
	void AppendConvars(const std::string& convars) {
		const std::string now = Get("KYTY_GAME_CONVARS");
		if (now.find(convars) != std::string::npos) return;
		Set("KYTY_GAME_CONVARS", now.empty() ? convars : now + ";" + convars);
	}
};

const ResMode* FindRes(const std::string& id) {
	for (int i = 0; i < kResModeCount; i++)
		if (id == kResModes[i].id) return &kResModes[i];
	return &kResModes[0];
}

const Tables::FgMode* FindFg(const std::string& id) {
	for (const auto& mode: Tables::kFgModes)
		if (id == mode.id) return &mode;
	return &Tables::kFgModes[0];
}

} // namespace

const char* FrameGenLabel(const std::string& id) {
	return FindFg(id)->label;
}

// (rtq2) The old ray-tracing options are retired (no menu or launcher row): forced off whatever settings.ini or a preset
// holds. Kept: Suelo estable, Reflejos RT nuevos, Luz volumetrica (godrays), Particulas volumetricas and Reflejos RT
// (reflejos_rt, nitidez, ondas: the user's choice back).
static void RetireOldRt(Settings* s) {
	// (rtback) Luz RT (luz_rt_pantalla) honoured again, as in 9589439. Suelo estable / Reflejos RT nuevos did not exist
	// there: off, so the same settings.ini gives the same RT as 9589439.
	s->floor_stable = s->rt_nuevo = "0";
	s->refl_stable = s->shadow_rtx = s->ao_rtx = "0"; // Reflejos estables, Sombras mejoradas, Oclusion mejorada (rtx1)
	s->path_tracing = "0";
	s->rt_hw_exp = false;   // RT por hardware (experimental) and its rows
	s->rt_reflections = false;
}

// (ini-ruta) settings.ini by a wide path (UTF-8 -> UTF-16): a narrow std::ifstream / std::rename of a UTF-8 path goes
// through the ANSI code page on Windows, so a folder with an accent, an n with tilde or a non-Latin user name never
// opened or wrote it (no settings.ini, the game folder asked again at every start and at "Preparar shaders").
std::filesystem::path IniFsPath(const std::string& utf8) {
	return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(utf8.data()), utf8.size()));
}

// (ini-ruta) A settings.ini the player made read-only (SetSettingsLock): read over the one the launcher writes, its keys
// with a value win. Both UTF-8 paths, empty: none.
static std::string g_lock_target, g_lock_file;

void SetSettingsLock(const std::string& target, const std::string& locked) {
	g_lock_target = target;
	g_lock_file   = locked;
}

// The key=value lines of an ini file into v (a later file's keys replace an earlier one's). false: no file. skip_empty: a
// key with no value is left as v has it (the read-only file: the shipped settings.ini holds "carpeta_juego=", which
// would have forgotten the game folder the launcher saved, and asked for it at every start).
static bool ReadIniValues(const std::string& path, std::map<std::string, std::string>& v, bool skip_empty = false) {
	std::ifstream in(IniFsPath(path), std::ios::binary);
	if (!in) return false;
	std::string line;
	while (std::getline(in, line)) {
		line = Trim(line);
		if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF) line = line.substr(3); // UTF-8 BOM
		if (line.empty() || line[0] == ';' || line[0] == '#' || line[0] == '[') continue;
		const auto eq = line.find('=');
		if (eq == std::string::npos) continue;
		std::string value = Trim(line.substr(eq + 1));
		if (skip_empty && value.empty()) continue;
		v[Trim(line.substr(0, eq))] = std::move(value);
	}
	return true;
}

// (primer-arranque) A settings.ini edited by hand and saved in the ANSI code page (Notepad's "ANSI", older editors): a
// game folder with an accent or a ñ ("D:\\Juegos\\Demón") was not UTF-8, never found, and asked for at every start. Read
// as the code page then (std::filesystem's narrow strings are it on Windows), kept as it is where it is UTF-8 already.
static bool Utf8Valido(const std::string& t) {
	for (size_t i = 0; i < t.size();) {
		const auto c = static_cast<unsigned char>(t[i]);
		const int  n = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 && c >= 0xC2 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 && c <= 0xF4 ? 3 : -1;
		if (n < 0 || i + static_cast<size_t>(n) >= t.size() + (n == 0 ? 1 : 0)) return false;
		for (int k = 1; k <= n; k++)
			if ((static_cast<unsigned char>(t[i + k]) & 0xC0) != 0x80) return false;
		i += static_cast<size_t>(n) + 1;
	}
	return true;
}

static std::string RutaEnUtf8(const std::string& t) {
	if (Utf8Valido(t)) return t;
	try {
		const auto u8 = std::filesystem::path(t).u8string();
		std::printf("[ini] carpeta_juego no estaba en UTF-8 (guardado como ANSI): leida con la pagina de codigos de Windows\n");
		return std::string(u8.begin(), u8.end());
	} catch (...) {
		return t;
	}
}

bool LoadSettings(const std::string& path, Settings* s) {
	std::map<std::string, std::string> v;
	bool                               found = ReadIniValues(path, v);
	// (ini-ruta) The read-only settings.ini next to the exe over the launcher's (%APPDATA%) one: what the player wrote in
	// it is what the game uses, whatever the launcher saved.
	if (!g_lock_file.empty() && path == g_lock_target && ReadIniValues(g_lock_file, v, /*skip_empty=*/true)) found = true;
	if (!found) return false;
	const auto str = [&](const char* k, std::string& out) {
		if (auto it = v.find(k); it != v.end()) out = it->second;
	};
	const auto boo = [&](const char* k, bool& out) {
		if (auto it = v.find(k); it != v.end()) out = Bool(it->second, out);
	};
	const auto num = [&](const char* k, auto& out) {
		if (auto it = v.find(k); it != v.end() && !it->second.empty()) out = static_cast<std::remove_reference_t<decltype(out)>>(std::atof(it->second.c_str()));
	};
	str("carpeta_juego", s->game);
	s->game = RutaEnUtf8(s->game); // (primer-arranque)
	{ // (exfat) The game from an exFAT image: juego_imagen= (empty: the folder, as always).
		std::string image;
		str("juego_imagen", image);
		image = RutaEnUtf8(image);
		s->game_folder = s->game; // (kept while an image is used: an empty juego_imagen goes back to it)
		if (IsGameImage(image)) s->game = image;
		else if (!image.empty()) std::printf("[exfat] juego_imagen=%s ignorada: no es un .exfat ni un .img\n", image.c_str());
	}
	num("idioma", s->language);
	num("idioma_juego", s->language);
	// (ds-pc-port9) The languages follow Windows' unless chosen in the launcher: idioma_interfaz (empty: Windows' UI
	// language, read at each start) and idioma_juego_elegido=1 (else the game's follows the interface's). The older
	// idioma_menu was written with the detected language at every start, so it is not read any more.
	boo("idioma_juego_elegido", s->game_language_set);
	str("idioma_interfaz", s->menu_language);
	if (s->menu_language == "auto") s->menu_language.clear();
	boo("copia_partidas", s->backup_saves);
	str("aviso_version_ignorada", s->version_warn_skip); // (version-juego)
	boo("continuar_f1", s->continue_f1);
	str("iconos_botones", s->button_icons); // (iconos-xbox)
	if (s->button_icons == "ps") s->button_icons = "playstation"; // (tipo-mando)
	if (s->button_icons != "teclado" && s->button_icons != "playstation" && s->button_icons != "xbox") s->button_icons = "auto";
	boo("pantalla_completa", s->fullscreen);
	// (lanzador-ventana) F2 of the launcher has its own key now; bc96edb0 wrote it into pantalla_completa: a file without
	// lanzador_ventana and pantalla_completa=0 is that, so the game goes back to full screen (once: the key is then written).
	if (v.find("lanzador_ventana") == v.end()) {
		if (!s->fullscreen) s->launcher_windowed = true;
		s->fullscreen = true;
	}
	boo("lanzador_ventana", s->launcher_windowed);
	num("ancho", s->width);
	num("alto", s->height);
	str("resoluci\xC3\xB3n", s->resolution); // (lanzador-recuerda) the key older versions wrote (with the accent: never read back)
	str("resolucion", s->resolution);
	str("iluminacion_ibl", s->ibl);
	if (s->ibl != "mitad" && s->ibl != "completa") s->ibl.clear();
	str("teselado", s->tess);
	if (s->tess == "ps4pro" || s->tess == "ps4" || s->tess == "optimizado") s->tess = "bajo"; // (11-30) levels renamed
	if (s->tess != "bajo" && s->tess != "optimizado" && s->tess != "medio" && s->tess != "alto" && s->tess != "ultra" && s->tess != "extremo") s->tess.clear();
	if (s->resolution.empty()) s->resolution = "escritorio";
	boo("hdr", s->hdr);
	boo("vsync", s->vsync);
	boo("gsync", s->gsync);
	boo("fps_desbloqueados", s->unlock_fps);
	boo("ajustar_aspecto", s->aspect_fit);
	str("aspecto", s->aspect);
	num("tope_fps", s->fps_cap);
	str("reescalado", s->res);
	str("nitidez", s->sharpness);
	str("preset_dlss", s->dlss_preset);
	str("dlss5", s->dlss5);
	boo("dlss5_no_oficial", s->dlss5_unsigned);
	str("dlss5_intensidad", s->dlss5_strength);
	if (s->dlss5_strength != "baja" && s->dlss5_strength != "media") s->dlss5_strength = "alta";
	str("frame_generation", s->framegen);
	boo("perfil_16gb", s->profile16);
	if (auto it = v.find("gama_baja"); it != v.end() && Bool(it->second, false)) s->souls_mode = "ligero"; // (before 10-23)
	boo("gpu_seguro", s->safe_gpu);
	str("calidad", s->quality);
	str("reducir_texturas", s->texture_reduce);
	boo("simular_vram_8gb", s->simulate_vram8);
	// (sim-equipo) The test module; the old switch counts as VRAM 8 GB. Bad values: "real".
	str("sim_cpu", s->sim_cpu);
	str("calidad_general", s->calidad);
	str("modo_ps5", s->ps5_mode);     // (modo-ps5) the old key, still read
	str("modo_grafico", s->ps5_mode); // (modo-grafico) the new one wins
	if (auto it = v.find("resolucion_3d_fija"); it != v.end()) { // (modo-ps5 3d) 0, o 720-2160
		const int h = std::atoi(it->second.c_str());
		s->render3d = h >= 720 && h <= 2160 ? h : 0;
	}
	// (12-10 b, el usuario: "que no me lances el ultra en 4k") Un "ultra" guardado es el Ultra que el jugador eligio: ahora
	// Ultra 1440p (antes pasaba a Extremo y arrancaba en 4K).
	if (s->ps5_mode == "ultra") s->ps5_mode = "ultra-1440";
	{
		bool known = false;
		for (int i = 0; i < kPs5ModeCount; i++) known = known || s->ps5_mode == kPs5Modes[i].id;
		if (!known) s->ps5_mode = "personalizado";
	}
	// (12-10 b) La 3D fija la manda el modo, no un resolucion_3d_fija viejo del settings.ini (2160 guardado con Ultra 2160p
	// lanzaba Ultra 1440p / PS5 Rendimiento en 4K).
	// (12-10 c) Optimizado / PC bajos recursos (y Personalizado no) sin 3D fija: un resolucion_3d_fija guardado (1080 / 720
	// de antes) no se fuerza; la resolucion es la del jugador.
	// (12-17, el usuario: "no son 1440p") Personalizado tampoco: heredaba la 3D 1440 de Ultra 1440p y la salida quedaba en 1440.
	if (Ps5Fixed3D(s->ps5_mode) == 0 && s->render3d != 0) {
		std::printf("[modo-ps5] settings.ini: modo %s sin resolucion fija: 3D guardada %d -> 0 (la del jugador)\n", s->ps5_mode.c_str(), s->render3d);
		s->render3d = 0;
	}
	if (const int f = Ps5Fixed3D(s->ps5_mode); f > 0 && s->render3d != f) {
		std::printf("[modo-ps5] settings.ini: modo %s con 3D guardada %d -> %d (la del modo)\n", s->ps5_mode.c_str(), s->render3d, f);
		s->render3d = f;
	}
	boo("equipo_modesto", s->equipo_modesto);
	s->equipo_modesto = false; // ("Equipo modesto" quitado del lanzador: un valor guardado ya no lo enciende)
	str("sim_ram", s->sim_ram);
	if (s->sim_cpu != "8" && s->sim_cpu != "12" && s->sim_cpu != "16") s->sim_cpu = "real";
	if (s->sim_ram != "8" && s->sim_ram != "16") s->sim_ram = "real";
	boo("simular_vram_6gb", s->simulate_vram6); // (sim-vram6)
	if (s->simulate_vram8) s->simulate_vram6 = false; // (8 GB wins: as the release)
	// (sim-equipo) Before Cpu5::Get below: the CPU it counts is the simulated one (sim-cpus.h).
	if (s->sim_cpu != "real") _putenv_s("KYTY_SIM_CPUS", s->sim_cpu.c_str());
	boo("sim_cpu_vieja", s->sim_cpu_vieja); // (cpu-vieja: before Cpu5::Get too)
	if (s->sim_cpu_vieja) _putenv_s("KYTY_SIM_CPU_VIEJA", "1");
	// (11-14) Option back in the launcher (Simular gráfica de 8 GB, pruebas): the file's value counts.
	boo("todos_los_ccd", s->all_ccds);
	boo("carga_shaders_maxima", s->shader_turbo);
	str("precompilar_hilos", s->precompile_threads);
	str("metricas", s->metrics);
	boo("menu_inicio", s->start_menu);
	boo("lanzador_ambiente", s->launcher_ambience);
	boo("lanzador_mas", s->launcher_more); // (lanzador-flecha)
	boo("saltar_intro", s->skip_intro);
	boo("vibracion", s->rumble);
	num("vibracion_fuerza", s->rumble_gain);
	num("volumen_general", s->volume);
	str("extra", s->extra);
	// (sim-cpus) KYTY_SIM_CPUS in extra=: into the process now, before Cpu5::Get below and ds-main's affinity.
	if (const std::string key = "KYTY_SIM_CPUS="; s->extra.find(key) != std::string::npos) {
		const auto at  = s->extra.find(key) + key.size();
		const auto end = s->extra.find(';', at);
		const auto val = Trim(s->extra.substr(at, end == std::string::npos ? std::string::npos : end - at));
		_putenv_s("KYTY_SIM_CPUS", val.c_str());
	}
	if (const std::string key = "KYTY_SIM_CPU_VIEJA="; s->extra.find(key) != std::string::npos) { // (cpu-vieja)
		const auto at  = s->extra.find(key) + key.size();
		const auto end = s->extra.find(';', at);
		const auto val = Trim(s->extra.substr(at, end == std::string::npos ? std::string::npos : end - at));
		_putenv_s("KYTY_SIM_CPU_VIEJA", val.c_str());
	}
	boo("multijugador", s->multiplayer);
	str("multijugador_servidor", s->online_server);
	if (s->online_server.empty()) s->online_server = Port::Online::kPublicServer; // (online-def)
	str("multijugador_cuenta", s->online_name);
	str("multijugador_clave", s->online_password);
	str("multijugador_clave_nueva", s->online_password_new); // (cuenta-clave)
	boo("multijugador_cuenta_pendiente", s->online_pending); // (cuenta-auto)
	str("multijugador_amigos", s->online_friends); // (chat1)
	boo("chat_traducir", s->chat_translate); // (chat-tr)
	num("chat_voz", s->voice_mode); // (voz1)
	s->voice_mode = s->voice_mode == 0 ? 0 : 1; // (voz2) 1 / 2 (push to talk / open mic of the voz1 build): on
	boo("chat_voz_micro", s->voice_mic); // (voz2) absent (a new install, the voz1 build): silenced
	str("chat_voz_tecla", s->voice_key);
	if (s->voice_key.empty()) s->voice_key = "V";
	num("chat_voz_volumen", s->voice_volume);
	s->voice_volume = std::clamp(s->voice_volume, 0, 300); // (voz-vol) 0-300 %
	str("chat_voz_silenciados", s->voice_muted);
	boo("chat_voz_aviso_visto2", s->voice_notice); // (voz2)
	boo("telemetria_rendimiento", s->telemetry); // (telemetria1)
	boo("sin_trucos", s->no_cheats); // (stats1)
	boo("randomizer", s->randomizer); // (rando1)
	// (rando30) Clave nueva "randomizer_mundos" (por defecto 1): la vieja "randomizer_otros_mundos" se guardaba siempre con 0
	// (valor por defecto antiguo) y dejaba MUNDOS en NO para siempre: solo se mezclaban los tipos del propio mapa (en Latria,
	// Valle, Santuario, Mina 1-2 tipos por mapa: casi sin cambio) y nunca salian enemigos de otros mundos. Se ignora.
	boo("randomizer_mundos", s->randomizer_cross); // (rando20) enemigos de otros mundos (KYTY_DS_RANDOMIZER_CROSS)
	num("randomizer_semilla", s->randomizer_seed);
	num("randomizer_dificultad", s->randomizer_difficulty); // (rando27)
	boo("contrarreloj", s->contrarreloj); // (crono2)
	if (s->randomizer_difficulty < 1 || s->randomizer_difficulty > 3) s->randomizer_difficulty = 2;
	boo("antilag", s->antilag);
	// (before 10-27 "antilag" was a box, written 0 by default: the launcher's default, auto, either way)
	str("antilag_modo", s->antilag_mode);
	str("antilag_dlssg", s->antilag_dlssg);
	str("reflex", s->reflex);
	// (paso 1, 17/12) La compilacion e1725ba20 dejo en settings.ini efectos y Reflex encendidos: una vez se vuelven a
	// apagar (sin efectos_v3=1) para ir probandolos de uno en uno.
	if (v.find("efectos_v3") == v.end()) {
		s->reflex = "off";
	}
	if (s->reflex != "on" && s->reflex != "boost") s->reflex = "off";
	boo("simular_ram_16gb", s->simulate_ram16);
	s->simulate_ram16 = false; // (11-12) option removed: always off
	boo("rt_reflejos", s->rt_reflections);
	boo("rt_sombras_sol", s->rt_sun);
	boo("rt_niebla", s->rt_fog);
	boo("rt_particulas", s->rt_particles);
	boo("rt_metal", s->rt_metal);
	boo("rt_oclusion", s->rt_ao);
	str("luz_volumetrica", s->godrays);
	str("particulas_volumetricas", s->motes);
	str("reflejos_estables", s->refl_stable); // (rtx1)
	str("sombras_mejoradas", s->shadow_rtx);  // (rtx1)
	str("oclusion_mejorada", s->ao_rtx);      // (rtx1)
	str("suelo_estable", s->floor_stable);    // (rtq2)
	str("reflejos_rt_nuevos", s->rt_nuevo);   // (rtq2 b)
	boo("juego_original", s->pure_game);
	str("bordes_sombras", s->shadow_edges);
	str("sombra_rincones", s->corner_shadow);
	str("modo_souls", s->souls_mode);
	boo("optimizacion_8gb", s->gpu8);
	str("sombras", s->shadows); // (sombras-lejanas) the old key is Sombras cercanas
	str("sombras_lejanas", s->shadows_far);
	str("distancia_lejana", s->draw_far);
	str("detalle", s->detail);
	str("reflejos", s->reflections);
	str("distancia_objetos", s->object_fade);
	str("nitidez_aa", s->aa_sharp);
	str("luz_rt", s->rt_light);
	str("oclusion_ambiental", s->ambient_occlusion);
	boo("desenfoque_movimiento", s->motion_blur);
	boo("profundidad_campo", s->dof);
	boo("vineteado", s->vignette);
	boo("resplandor", s->bloom);
	boo("adaptacion_ojo", s->eye_adapt);
	boo("filtrado_x16", s->af16);
	str("texturas_nitidas", s->texture_sharpness); // (0 / 1 before 10-27: the same values)
	boo("teclado_raton", s->kbm);
	num("raton_sensibilidad", s->kbm_sens);
	num("raton_antizona", s->kbm_antidz);
	num("raton_sens_x", s->kbm_sens_x); // (raton2)
	num("raton_sens_y", s->kbm_sens_y);
	str("mapa_teclado", s->kbm_map);
	str("mapa_mando", s->pad_map);
	str("mando_zona_muerta", s->pad_deadzone);
	boo("mando_forzar_generico", s->pad_force_generic);
	str("ajustes_juego", s->game_settings);
	str("rt_antorchas", s->rt_lamps);
	num("raton_velocidad_camara_forzada", s->kbm_camera); // (step5: a new key; the old raton_velocidad_camara=10 forced the pad too)
	if (s->kbm_camera != 0) s->kbm_camera = std::clamp(s->kbm_camera, 5, 15); // (lanzador-recuerda) 0 = the game's own: kept
	boo("raton_camara_instantanea", s->kbm_warp);
	boo("raton_calibrar", s->kbm_calibrate);
	boo("configurado", s->configured);
	boo("ahorro_memoria_v3", s->ram16_boost); // (port28) new key: the old one was on by default
	s->ram16_boost = false; // (11-13) options removed: Ahorro de memoria RAM and Modo seguro
	s->safe_gpu    = false;
	{
		// (cpu-pocos-hilos) CPUs de 12 hilos o menos (i5/i3, portatiles): por defecto el render ayuda con las subidas
		// y los hilos de ayuda no giran en vacio. Claves nuevas (_v2): las viejas se guardaban a 0 para todos; quien
		// lo cambie en el lanzador conserva su eleccion.
		// (cpu5-hibrido) Tambien hibridas con <=6 nucleos P (i5-13400F/14400F, 16 hilos); KYTY_HIBRIDO=0: solo hilos.
		const bool pocos = Cpu5::Get().pocos;
		s->perf_upload_help = pocos;
		s->perf_spin_gate   = pocos;
	}
	boo("rend_ayuda_subidas_v2", s->perf_upload_help);
	boo("rend_espera_hilos_v2", s->perf_spin_gate);
	// (cpu-auto) Optimizacion de CPU: automatico (por defecto) fija esas opciones segun la CPU; manual = las del usuario.
	boo("cpu_optimizacion_auto", s->cpu_auto);
	if (s->cpu_auto) CpuAuto::Aplicar(*s);
	// (11-22) rend_registros_pm4, rend_subidas_dos_hilos_v2, rend_feedback_anticipado and rend_feedback_agrupado: always on
	// in code (no boxes); an old value in settings.ini is not read.
	s->perf_pm4_regfile = s->perf_upload_lanes = s->perf_eager_feedback = s->perf_feedback_batch = true;
	boo("rend_shaders_lane_local", s->perf_lane_wide);
	str("reflejos_rt", s->rt_ss_refl);
	str("path_tracing", s->path_tracing); // (pt1)
	if (s->rt_ss_refl == "6") s->rt_ss_refl = "3"; // (rtback, as 9589439) Hibrido gone: its screen-space part, Alto
	str("nitidez_reflejos_rt", s->rt_refl_sharp);
	str("ondas_agua_reflejos", s->rt_refl_waves);
	str("luz_rt_pantalla", s->rt_ssgi);
	str("sombras_rt", s->rt_shadows);
	str("oclusion_ao", s->ao);
	str("humo_particulas", s->smoke);
	str("luz_antorchas", s->torch);
	boo("destellos_lente", s->lens_flare);
	boo("rt_experimental", s->rt_hw_exp);
	// (Out of range: No.)
	const auto clamp_level = [](std::string& v, int max) {
		const int n = std::atoi(v.c_str());
		v           = n >= 0 && n <= max && !v.empty() && std::isdigit(static_cast<unsigned char>(v[0])) != 0 ? std::to_string(n) : "0";
	};
	clamp_level(s->rt_ss_refl, 6);
	clamp_level(s->path_tracing, 4); // (pt1)
	s->path_tracing = "0"; // (rtq1) Path tracing retired: always off (no launcher or menu row; the dormant code stays)
	RetireOldRt(s); // (rtq2)
	clamp_level(s->rt_refl_sharp, 2);
	clamp_level(s->motes, 3);
	clamp_level(s->rt_refl_waves, 2);
	clamp_level(s->rt_ssgi, 4);
	clamp_level(s->rt_shadows, 3);
	clamp_level(s->ao, 3);
	if (s->smoke != "0") s->smoke = "1"; // (ds-pc-port10) default Suave (an old 2, Antorchas, is Suave)
	clamp_level(s->torch, 4);
	clamp_level(s->dlss5, 3);
	// (ds-pc-port9) The Modos Souls are back (Launcher-souls.ps1's): an unknown modo_souls is none.
	// (12-10, el usuario) Modo Souls extremo quitado: pasa al Modo grafico Extremo 2160p. PC low profile quitado: pasa al
	// Optimizado 16 GB RAM / 8 GB VRAM (el mas parecido: FG fija AMD x2, ajustes de 8 GB), con su preset.
	if (s->souls_mode == "ultra") { // (12-10) la casilla Modo Souls ultra es ahora el Modo grafico Ultra 1440p
		s->souls_mode = "ninguno";
		ApplyPs5Mode(s, "ultra-1440", "migracion settings.ini (Modo Souls ultra)");
	} else if (s->souls_mode == "extremo") {
		s->souls_mode = "ninguno";
		ApplyPs5Mode(s, "extremo", "migracion settings.ini (Modo Souls extremo)");
	} else if (s->souls_mode == "low") {
		ApplyPreset(s, "sin-tirones");
		s->souls_mode = "sin-tirones";
		std::printf("[modo-souls] migracion settings.ini: PC low profile -> Optimizado 16 GB RAM / 8 GB VRAM\n");
	}
	{
		bool known = false;
		for (int i = 0; i < kSoulsModeCount; i++) known = known || s->souls_mode == kSoulsModes[i].id;
		if (!known) s->souls_mode = "ninguno";
	}
	// (12-10 f, el usuario: "Souls ligero / Optimizado 16 GB / 8 GB no estan a 1080p, mucho mas arriba") Los modos Souls
	// dejan modo grafico Personalizado, y Personalizado conservaba la resolucion_3d_fija del ultimo modo (2160 de Extremo,
	// 1440 de Ultra): la salida del reescalador subia a esa. En un modo Souls no hay 3D fija: la salida es la del jugador.
	if (SoulsOwnResolution(s->souls_mode) && s->render3d != 0) {
		std::printf("[modo-souls] settings.ini: modo Souls %s: 3D fija guardada %d -> 0 (salida = la resolucion del jugador)\n", s->souls_mode.c_str(), s->render3d);
		s->render3d = 0;
	}
	// (ds-pc-port9) Path tracing, Sombras RT and the 16 GB RAM / 8 GB GPU simulations are gone: always off.
	s->ao             = "0";
	s->rt_shadows     = "0";
	// (ds-pc-port10) Luz de antorchas RT (and its Hibrido, and the torch lens flare) is gone from the port: always off.
	s->torch          = "0";
	s->lens_flare     = false;
	// (ds-pc-port10) and the hardware RT Antorchas (torches, lamps, fire and magic lights) too.
	s->rt_lamps       = "0";
	s->rt_particles   = false;
	// (11-11) the 16 GB RAM / 8 GB GPU simulations are back as Opciones de desarrollador in the launcher.
	CapModeResolution(s); // (12-10 f) una resolucion guardada por encima del tope del modo baja a el
	return true;
}

// (lanzador-recuerda) The file's text (SaveSettings writes it; the launcher compares it to save each change at once).
std::string SettingsText(const Settings& s) {
	std::ostringstream o;
	const auto         b = [](bool x) { return x ? "1" : "0"; };
	o << "; Demon's Souls PC - ajustes. Se cambian en el lanzador (se abre al ejecutar Demon's Souls.exe). En el juego F2 abre el menu.\n"
	  << "; 1 = si, 0 = no. Lo que no se reconoce se ignora; borrar este archivo vuelve a los valores por defecto.\n\n"
	  << "[Juego]\n"
	  << "; Carpeta del juego volcado (la que tiene eboot.bin y sce_sys), o un .zar. Vacia: se pregunta al arrancar.\n"
	  << "carpeta_juego=" << (IsGameImage(s.game) ? s.game_folder : s.game) << "\n"
	  << "; Imagen exFAT del juego (.exfat o .img: el volcado ya descifrado, con eboot.bin y sce_sys dentro). Si tiene una ruta,\n"
	  << "; el juego se carga desde la imagen sin extraerla; vacia: se usa carpeta_juego.\n"
	  << "juego_imagen=" << (IsGameImage(s.game) ? s.game : std::string()) << "\n"
	  << "; Idioma de la consola: 3 español (Espana), 20 español (Latinoamerica), 1 inglés (EE. UU.), 18 inglés (R. U.)\n"
	  << "; Idioma del juego (consola PS5: 3 español, 20 español latino, 1 inglés EE. UU., 18 inglés RU, 2 francés, 4 alemán, 5 italiano, 7 portugués, 17 portugués Brasil, 0 japones, 11 chino simplificado)\n"
	  << "idioma_juego=" << s.language << "\n"
	  << "; 1: idioma_juego elegido en el lanzador; 0: el del juego sigue al de la interfaz\n"
	  << "idioma_juego_elegido=" << b(s.game_language_set) << "\n"
	  << "; Idioma del lanzador y de los textos del port: es, en, pt, fr, it, de (vacio: el de Windows)\n"
	  << "idioma_interfaz=" << s.menu_language << "\n"
	  << "; Copia de seguridad de _SaveData en _SaveData-copias antes de jugar\n"
	  << "copia_partidas=" << b(s.backup_saves) << "\n"
	  << "; JUGAR tras F1 (guardar y salir) continua solo donde lo dejaste\n"
	  << "continuar_f1=" << b(s.continue_f1) << "\n"
	  << "; Iconos de los botones en el juego y en los menus del port: auto (el ultimo dispositivo usado, cambia en partida: teclado y raton, mando Xbox / XInput o DualSense / DualShock), playstation, xbox, teclado\n"
	  << "iconos_botones=" << s.button_icons << "\n"
	  << "; Aviso de version del juego distinta de 01.007.000 que no se vuelve a mostrar (titulo y version; vacio: avisa siempre)\n"
	  << "aviso_version_ignorada=" << s.version_warn_skip << "\n"
	  << "\n"
	  << "[Pantalla]\n"
	  << "; Iluminación IBL: mitad, completa; Teselado: bajo, medio, alto, ultra, extremo (vacio: según la salida, 4K completa + alto, si no mitad + medio)\n"
	  << "iluminacion_ibl=" << s.ibl << "\n"
	  << "teselado=" << s.tess << "\n"
	  << "pantalla_completa=" << b(s.fullscreen) << "\n"
	  << "; Lanzador en ventana (F2 en el lanzador; el juego sigue pantalla_completa)\n"
	  << "lanzador_ventana=" << b(s.launcher_windowed) << "\n"
	  << "; Tamaño de la ventana (sin pantalla completa)\n"
	  << "ancho=" << s.width << "\nalto=" << s.height << "\n"
	  << "; Resolución en pantalla completa: escritorio (la de Windows) o AnchoxAlto, p. ej. 1920x1080 (el monitor cambia a ella)\n"
	  << "resolucion=" << s.resolution << "\n"
	  << "; HDR10: solo si \"Usar HDR\" esta activado en la configuración de pantalla de Windows\n"
	  << "hdr=" << b(s.hdr) << "\n"
	  << "vsync=" << b(s.vsync) << "\n"
	  << "; G-Sync / FreeSync: el reloj del emulador no se ata a los Hz del monitor\n"
	  << "gsync=" << b(s.gsync) << "\n"
	  << "; Experimental: el juego pasa de 60 FPS reales (vídeos y menús siguen a 60)\n"
	  << "fps_desbloqueados=" << b(s.unlock_fps) << "\n"
	  << "; Tope de FPS con G-Sync y FPS desbloqueados sin frame generation (0 = automático, justo bajo el refresco)\n"
	  << "tope_fps=" << Num(s.fps_cap) << "\n"
	  << "; Mantener 16:9 con bandas negras en vez de estirar\n"
	  << "ajustar_aspecto=" << b(s.aspect_fit) << "\n"
	  << "; Aspecto del 3D: 16:9, 21:9, 32:9 o 48:9 (ultrapanoramico; 48:9 = triple monitor)\n"
	  << "aspecto=" << s.aspect << "\n\n"
	  << "[Reescalado]\n"
	  << "; nativo, dlss-dlaa, dlss-ucalidad, dlss-calidad, dlss-equilibrado, dlss-rendimiento,\n"
	  << "; dlss-urendimiento, juego-1080, juego-900, juego-720,\n"
	  << "; xess-aa, xess-ucalidad-plus, xess-ucalidad, xess-calidad, xess-equilibrado, xess-rendimiento,\n"
	  << "; fsr-aa, fsr-ucalidad, fsr-calidad, fsr-equilibrado, fsr-rendimiento (FSR 3.1),\n"
	  << "; fsr4-aa, fsr4-calidad, fsr4-equilibrado, fsr4-rendimiento, fsr4-urendimiento, fsr4-dinámico (AMD FSR 4)\n"
	  << "reescalado=" << s.res << "\n"
	  << "; auto, 0, 0.25, 0.5, 0.75, 1\n"
	  << "nitidez=" << s.sharpness << "\n"
	  << "; auto, K (DLSS 4), L o M (DLSS 4.5)\n"
	  << "preset_dlss=" << s.dlss_preset << "\n"
	  << "; DLSS 5 (Neural Rendering de NVIDIA, solo NVIDIA RTX): 0 no, 1 suave, 2 medio, 3 fuerte (suave / medio / fuerte bajan la\n"
	  << "; resolución en los bordes de la pantalla para ahorrar GPU; el centro siempre a resolución completa). Necesita tu propio\n"
	  << "; nvngx_dlssnr.dll junto a \"Demon's Souls.exe\" (no viene incluido).\n"
	  << "dlss5=" << s.dlss5 << "\n"
	  << "; Archivo DLSS 5: 0 oficial (solo si esta firmado por NVIDIA), 1 no oficial (lo carga aunque no lo este; bajo tu responsabilidad)\n"
	  << "dlss5_no_oficial=" << b(s.dlss5_unsigned) << "\n"
	  << "; Intensidad DLSS 5: baja, media, alta (cuanto se nota el efecto de NVIDIA)\n"
	  << "dlss5_intensidad=" << s.dlss5_strength << "\n\n"
	  << "[FrameGeneration]\n"
	  << "; sin-fg, clasico-60 (60 FPS clásico: 60 fijos con VSync, sin FG), amd-x2, amd-x3, amd-x4, amd-120, amd-dinámico,\n"
	     "; amd-30x2, amd-40x2, amd-45x2 (30 / 40 / 45 reales fijos, el doble en pantalla),\n"
	  << "; dlss-x2, dlss-x3, dlss-x4, dlss-x5, dlss-x6, dlss-120, dlss-dinámico (NVIDIA RTX)\n"
	  << "frame_generation=" << s.framegen << "\n"
	  << "\n"
	  << "[Rendimiento]\n"
	  << "; Optimizacion equipos 16 GB RAM: el perfil de memoria de 16 GB (6 GB fijos en RAM, la precarga espera con\n"
	  << "; menos de 1,5 GB libres). Solo se aplica en PCs de 20 GB de RAM o menos, o con simular_ram_16gb. No cambia los gráficos.\n"
	  << "perfil_16gb=" << b(s.profile16) << "\n"
	  << "; Para gráficas que se cuelgan o dan pantallazo azul (~37% menos FPS)\n"
	  << "gpu_seguro=" << b(s.safe_gpu) << "\n"
	  << "; Pruebas: el juego como en un PC de 16 GB de RAM / con una gráfica de 8 GB\n"
	  << "simular_ram_16gb=" << b(s.simulate_ram16) << "\n"
	  << "simular_vram_8gb=" << b(s.simulate_vram8) << "\n"
	  << "; MODO DE PRUEBA: simular un PC pequeno. real = tu PC; sim_cpu 8/12/16 hilos, sim_ram 8/16 GB; grafica de 6 GB (como simular_vram_8gb)\n"
	  << "sim_cpu=" << s.sim_cpu << "\n"
	  << "; Pruebas: CPU vieja de 4 nucleos / 8 hilos (CCD sin V-Cache, EcoQoS + 70 % del tiempo; KYTY_SIM_CPU_VIEJA_PCT)\n"
	  << "sim_cpu_vieja=" << b(s.sim_cpu_vieja) << "\n"
	  << "calidad_general=" << s.calidad << "\n"
	  << "; Modo PS5: personalizado, rendimiento (PS5 Rendimiento: 3D 1440p fija), calidad (PS5 Calidad: 3D 4K fija); sin tope de FPS\n"
	  << "modo_grafico=" << Ps5ModeOf(s) << "\n"
	  << "; 3D fija de los modos (Extremo/Calidad 2160, Ultra/Rendimiento 1440; Optimizado y bajos recursos: ninguna; 0 = la de la calidad del reescalador)\n"
	  << "resolucion_3d_fija=" << s.render3d << "\n"
	  << "equipo_modesto=" << b(s.equipo_modesto) << "\n"
	  << "sim_ram=" << s.sim_ram << "\n"
	  << "simular_vram_6gb=" << b(s.simulate_vram6) << "\n"
	  << "; Ryzen con dos CCD: 0 = el juego en el CCD con más cache L3 (más rápido); 1 = todos los núcleos\n"
	  << "todos_los_ccd=" << b(s.all_ccds) << "\n"
	  << "; Carga de shaders al máximo: la preparacion de shaders del juego con todos los hilos de la CPU (1) o con pocos (0)\n"
	  << "carga_shaders_maxima=" << b(s.shader_turbo) << "\n"
	  << "; Precompilar shaders: todos = todos los hilos de la CPU (más rápido, el PC va cargado); relajado; preguntar\n"
	  << "precompilar_hilos=" << s.precompile_threads << "\n"
	  << "; Anti-Lag con la frame generation de AMD: auto (Anti-Lag 2 en gráficas AMD, el nuestro en las demas), amd2, normal,\n"
	  << "; ultra, no. En los modos Souls ligero, equilibrado y low profile va siempre el nuestro en Ultra.\n"
	  << "antilag_modo=" << s.antilag_mode << "\n"
	  << "; Con la frame generation de NVIDIA: reflex (recomendado), normal o ultra (el nuestro, con Reflex apagado)\n"
	  << "antilag_dlssg=" << s.antilag_dlssg << "\n"
	  << "; NVIDIA sin DLSS-G ni DLSS: Reflex propio off, on o boost (con DLSS / DLSS-G manda el de NVIDIA)\n"
	  << "reflex=" << s.reflex << "\n"
	  << "efectos_v3=1\n\n"
	  << "[Gráficos]\n"
	  << "; Modos Souls: ninguno; low (PC low profile: 900p con FSR, todo en bajo, 30 reales x2 AMD); ligero (gráficas de 8 GB: 30 reales x2 AMD, ligero + 40 reales x2 AMD, para monitores de más de 60 Hz, FSR Calidad, texturas y sombras medio);\n"
	  << "; equilibrado (45 reales x2 AMD, texturas, distancia y sombras alto); ultra (RTX 5060-5070 Ti, RX 9070);\n"
	  << "; extremo (RTX 5080 / 5090: todo al máximo). Los FPS dependen de tu GPU y tu CPU.\n"
	  << "; Ligero, equilibrado y low mandan sobre frame_generation (AMD x2 fija; el reescalado DLSS si se puede usar).\n"
	  << "modo_souls=" << s.souls_mode << "\n"
	  << "; Optimizacion tarjetas 8 GB: en el menu pone texturas en bajo y distancia y sombras en medio\n"
	  << "optimizacion_8gb=" << b(s.gpu8) << "\n"
	  << "; Texturas: 0 (Máximo), h (Alto), 1 (Medio, mitad), 2 (Bajo, un cuarto)\n"
	  << "reducir_texturas=" << s.texture_reduce << "\n"
	  << "; Distancia de dibujado cercana (detalle de los modelos, LOD): standard (Máximo, el juego tal cual), high (Alto), low (Medio), lowest (Bajo)\n"
	  << "calidad=" << s.quality << "\n"
	  << "; Sombras cercanas (cascadas 0 y 1 del sol): máximo (las del juego, 6,5 / 20 m), alto, medio, optimizado, bajo (sin focos ni ambientales), muy-bajo\n"
	  << "sombras=" << s.shadows << "\n"
	  << "; Sombras lejanas (cascadas 2 y 3 del sol): vacio = de serie (60 / 250 m), extremo, ultra, alto, medio, bajo\n"
	  << "sombras_lejanas=" << s.shadows_far << "\n"
	  << "; Distancia de dibujado lejana (fundido de los objetos lejanos): vacio = de serie, extremo, ultra, alto, medio, bajo\n"
	  << "distancia_lejana=" << s.draw_far << "\n"
	  << "; Detalle del juego: ultra, muy-alto (cine), alto (rendimiento de PS5), normal, bajo (teselado, cascadas, luz)\n"
	  << "detalle=" << s.detail << "\n"
	  << "; Reflejos del juego (SSR): ultra, alto (PS5), normal, bajo\n"
	  << "reflejos=" << s.reflections << "\n"
	  << "; Distancia de los objetos (fundido a lo lejos): ultra, alto (PS5), normal, bajo\n"
	  << "distancia_objetos=" << s.object_fade << "\n"
	  << "; Nitidez del antialiasing del juego: ultra, alto, normal (PS5), bajo, no\n"
	  << "nitidez_aa=" << s.aa_sharp << "\n"
	  << "; Bordes sombras (filtrado de las sombras del juego): 0 normal, 1 alta, 2 muy alta, 3 ultra\n"
	  << "bordes_sombras=" << s.shadow_edges << "\n"
	  << "; Sombra rincones (fuerza de la oclusión de ray tracing; necesita rt_oclusion=1): 0 normal, 1 alta, 2 máxima\n"
	  << "sombra_rincones=" << s.corner_shadow << "\n"
	  << "; Postprocesado del juego (1 = como en PS5, 0 = quitado)\n"
	  << "desenfoque_movimiento=" << b(s.motion_blur) << "\n"
	  << "profundidad_campo=" << b(s.dof) << "\n"
	  << "vineteado=" << b(s.vignette) << "\n"
	  << "resplandor=" << b(s.bloom) << "\n"
	  << "adaptacion_ojo=" << b(s.eye_adapt) << "\n"
	  << "; Filtrado anisotropico x16 (solo superficies de la escena)\n"
	  << "filtrado_x16=" << b(s.af16) << "\n"
	  << "; Texturas: 0 normales, 1 nitidas (con reescalado, el detalle de la resolución final), 2 extra nitidas\n"
	  << "texturas_nitidas=" << s.texture_sharpness << "\n\n"
	  << "[RayTracing]\n"
	  << "; Efectos de pantalla (sin RT por hardware; solo con DLSS, XeSS o FSR):\n"
	  << "; Reflejos RT: 0 no, 1 bajo, 2 medio, 3 alto, 4 ultra, 5 extremo, 6 hibrido (alto + relleno por hardware; GPU con RT)\n"
	  << "reflejos_rt=" << s.rt_ss_refl << "\n"
	  << "; Nitidez de reflejos RT: 0 normal (de serie), 1 alta, 2 máxima (más nitidos, cuesta más GPU)\n"
	  << "nitidez_reflejos_rt=" << s.rt_refl_sharp << "\n"
	  << "; Ondas del agua en reflejos: 0 como ahora, 1 suaves, 2 espejo (solo el rayo del reflejo; el agua se ve igual)\n"
	  << "ondas_agua_reflejos=" << s.rt_refl_waves << "\n"
	  << "; Luz RT (luz rebotada en pantalla): 0 no, 1 media, 2 alta, 3 ultra, 4 extremo\n"
	  << "luz_rt_pantalla=" << s.rt_ssgi << "\n"
	  << "; Sombras RT (sombras del sol de pantalla): 0 no, 1 bajo, 2 medio, 3 alto\n"
	  << "sombras_rt=" << s.rt_shadows << "\n"
	  << "; Path tracing (oclusión y luz indirecta por RT por hardware; sin RT por hardware, oclusión de pantalla): 0 no, 1 bajo, 2 medio, 3 alto\n"
	  << "oclusion_ao=" << s.ao << "\n"
	  << "; Humo y partículas: 0 no, 1 suave (sin cortes duros)\n"
	  << "humo_particulas=" << s.smoke << "\n"
	  << "; RT por hardware (experimental): 1 activa las filas de trazado de rayos por hardware de abajo\n"
	  << "rt_experimental=" << b(s.rt_hw_exp) << "\n"
	  << "; Trazado de rayos por hardware (1 si, 0 no; solo con rt_experimental=1). Elegir un modo Souls los pone todos en 0.\n"
	  << "rt_reflejos=" << b(s.rt_reflections) << "\n"
	  << "rt_sombras_sol=" << b(s.rt_sun) << "\n"
	  << "rt_niebla=" << b(s.rt_fog) << "\n"
	  << "rt_particulas=" << b(s.rt_particles) << "\n"
	  << "rt_metal=" << b(s.rt_metal) << "\n"
	  << "rt_oclusion=" << b(s.rt_ao) << "\n"
	  << "; Luz volumetrica: 0 no, 1 bajo, 2 medio, 3 alto, 4 ultra (volumen a media resolución + niebla del juego más densa; excluye rt_sombras_sol)\n"
	  << "luz_volumetrica=" << s.godrays << "\n"
	  << "; Reflejos estables (suelos sin la onda al mover la cámara): 0 no, 1 bajo, 2 medio, 3 alto, 4 ultra\n"
	  << "reflejos_estables=" << s.refl_stable << "\n"
	  << "; Suelo estable (el reflejo del suelo sigue la superficie, no el relieve: sin onda al mover la cámara; el agua no cambia): 0 no, 1 si\n"
	  << "suelo_estable=" << s.floor_stable << "\n"
	  << "; Reflejos RT nuevos (ray tracing por hardware solo donde el juego refleja): 0 no, 1 si, 2 depuracion (encima al 50 %: verde rayo usado, azul zona del juego sin acierto)\n"
	  << "reflejos_rt_nuevos=" << s.rt_nuevo << "\n"
	  << "; Sombras mejoradas (antorchas y velas, contacto y cascadas del sol): 0 no, 1 bajo, 2 medio, 3 alto, 4 ultra\n"
	  << "sombras_mejoradas=" << s.shadow_rtx << "\n"
	  << "; Oclusión mejorada (oclusión ambiental del juego más marcada y más lejos): 0 no, 1 bajo, 2 medio, 3 alto, 4 ultra\n"
	  << "oclusion_mejorada=" << s.ao_rtx << "\n"
	  << "; Partículas volumetricas (motas de polvo iluminadas por la luz volumetrica): 0 no, 1 sutil, 2 media, 3 densa\n"
	  << "particulas_volumetricas=" << s.motes << "\n"
	  << "; Juego original: 1 apaga todos los efectos visuales que anade el emulador\n"
	  << "juego_original=" << b(s.pure_game) << "\n\n"
	  << "[Mandos]\n"
	  << "; Teclado y ratón (F7 también cambia el ratón a mando en vivo)\n"
	  << "teclado_raton=" << b(s.kbm) << "\n"
	  << "raton_sensibilidad=" << Num(s.kbm_sens) << "\n"
	  << "raton_antizona=" << Num(s.kbm_antidz) << "\n"
	  << "; Cámara nativa (KYTY_CAM1): multiplicador horizontal / vertical. Todo lo de ratón se aplica en directo al guardar\n"
	  << "raton_sens_x=" << Num(s.kbm_sens_x) << "\n"
	  << "raton_sens_y=" << Num(s.kbm_sens_y) << "\n"
	  << "; Teclas: Cross=F;R1=Mouse:Left;... (vacio = las de serie, estilo Souls)\n"
	  << "mapa_teclado=" << s.kbm_map << "\n"
	  << "; Mando remapeado: a=Cross;b=Circle;... (botón fisico de SDL = control de PS5; vacio = normal)\n"
	  << "mapa_mando=" << s.pad_map << "\n"
	  << "; Zona muerta de los sticks: auto (Xbox 24%, otros mandos 15%, PlayStation sin ella) o un porcentaje 0-50\n"
	  << "mando_zona_muerta=" << s.pad_deadzone << "\n"
	  << "; Mando no reconocido o con botones/ejes cambiados: 1 = mapeo generico (orden Xbox 360)\n"
	  << "mando_forzar_generico=" << b(s.pad_force_generic) << "\n"
	  << "; Ajustes del juego (los del lanzador del emulador): gs_sun=3;gs_spot=1;... (gs_x=0 = como viene el juego; sin la clave = su predeterminado, gs_spot apagadas)\n"
	  << "ajustes_juego=" << s.game_settings << "\n"
	  << "; Forzar la velocidad de cámara del juego (0 = la del menu del juego; 5-15 también cambia la del mando)\n"
	  << "raton_velocidad_camara_forzada=" << s.kbm_camera << "\n"
	  << "; Cámara instantanea (frame warp): la imagen gira con el ratón antes de que el juego dibuje\n"
	  << "raton_camara_instantanea=" << b(s.kbm_warp) << "\n"
	  << "; 1: el próximo arranque calibra la cámara del ratón (kbm_curve.txt) y vuelve a 0\n"
	  << "raton_calibrar=" << b(s.kbm_calibrate) << "\n\n"
	  << "[Configurador]\n"
	  << "; 0: el configurador de hardware se muestra al arrancar\n"
	  << "configurado=" << b(s.configured) << "\n"
	  << "; Mejoras para equipos de 16 GB de RAM: perfil de 16 GB (solo en PCs de 20 GB de RAM o menos)\n"
	  << "ahorro_memoria_v3=" << b(s.ram16_boost) << "\n"
	  << "; Opciones de rendimiento (0 = como siempre; 1 = la mejora experimental de KytyPS5 upstream)\n"
	  << "; Siempre activas (sin opción): registros PM4 directos, subidas en dos hilos, copias de la GPU anticipadas y agrupadas\n"
	  << "; El hilo de render ayuda con las subidas si la CPU va cargada (KYTY_UPLOAD_HELP=2)\n"
	  << "rend_ayuda_subidas_v2=" << b(s.perf_upload_help) << "\n"
	  << "; Los hilos de ayuda dejan de esperar activos si la CPU va cargada (KYTY_SPIN_GATE=1)\n"
	  << "rend_espera_hilos_v2=" << b(s.perf_spin_gate) << "\n"
	  << "; Optimizacion de CPU: 1 = automatica segun el procesador (ayuda subidas, espera, precompilar, shaders, CCD); 0 = manual\n"
	  << "cpu_optimizacion_auto=" << b(s.cpu_auto) << "\n"
	  << "; Shaders lane-local ampliados (KYTY_LANE_LOCAL_WIDE; recompila parte de los shaders)\n"
	  << "rend_shaders_lane_local=" << b(s.perf_lane_wide) << "\n\n"
	  << "[Interfaz]\n"
	  << "; Metricas en pantalla: 0 no, 1 FPS, 2 FPS + detalle\n"
	  << "metricas=" << s.metrics << "\n"
	  << "; Lanzador al iniciar: 1 si, 0 el juego arranca directo (F2 > Sistema lo cambia; \"Demon's Souls.exe\" --lanzador lo muestra una vez)\n"
	  << "menu_inicio=" << b(s.start_menu) << "\n"
	  << "; Niebla y ceniza animadas de fondo en el lanzador (0 = la ilustracion fija)\n"
	  << "lanzador_ambiente=" << b(s.launcher_ambience) << "\n"
	  << "; Lanzador: la flecha sobre JUGAR desplegada (saltar intro, Steam, actualizar, carpeta, shaders): 1 si, 0 plegada\n"
	  << "lanzador_mas=" << b(s.launcher_more) << "\n"
	  << "; Saltar el vídeo de PlayStation y la cinematica de inicio (1 si, 0 no)\n"
	  << "saltar_intro=" << b(s.skip_intro) << "\n"
	  << "; Vibracion del mando (el audio haptico del DualSense como vibracion; mandos Xbox, DualSense por Bluetooth)\n"
	  << "vibracion=" << b(s.rumble) << "\n"
	  << "vibracion_fuerza=" << Num(s.rumble_gain) << "\n"
	  << "; Volumen general en % (50-300; 100 = sin cambios; con limitador para que no sature)\n"
	  << "volumen_general=" << Num(s.volume) << "\n\n"
	  << "[Multijugador]\n"
	  << "; 1: online con el servidor propio (mensajes, manchas, fantasmas, cooperativo, invasiones). 0: sin conexión, como siempre\n"
	  << "multijugador=" << b(s.multiplayer) << "\n"
	  << "; Dirección del servidor: 127.0.0.1 si este PC es el servidor; si no, la IP publica del anfitrion\n"
	  << "multijugador_servidor=" << s.online_server << "\n"
	  << "multijugador_cuenta=" << s.online_name << "\n"
	  << "multijugador_clave=" << s.online_password << "\n"
	  << "; Contraseña nueva pendiente: se cambia en el servidor al conectar (hasta entonces se entra con multijugador_clave)\n"
	  << "multijugador_clave_nueva=" << s.online_password_new << "\n"
	  << "; 1: la cuenta se eligio al pulsar JUGAR con el servidor caido; se crea sola en segundo plano al conectar\n"
	  << "multijugador_cuenta_pendiente=" << b(s.online_pending) << "\n"
	  << "; Amigos del chat (nombres de cuenta separados por comas)\n"
	  << "multijugador_amigos=" << s.online_friends << "\n"
	  << "; Traducir chat: 1 los mensajes recibidos se ven en el idioma del menu (Google / MyMemory, gratis)\n"
	  << "chat_traducir=" << b(s.chat_translate) << "\n"
	  << "; Chat de voz con los jugadores de tu sesion (cooperativo / duelo): 0 desactivado (ni se oye ni se habla), 1 activado\n"
	  << "chat_voz=" << s.voice_mode << "\n"
	  << "; Tu micro en el chat de voz (micro abierto): 0 silenciado (no se captura nada), 1 activo. Se cambia en F3 o con la tecla de abajo\n"
	  << "chat_voz_micro=" << b(s.voice_mic) << "\n"
	  << "; Tecla para silenciar / activar tu micro (nombre de tecla de SDL: V, B, Left Alt...). Mando: boton del micro (DualSense) / Compartir (Xbox Series), o START + Cuadrado\n"
	  << "chat_voz_tecla=" << s.voice_key << "\n"
	  << "; Volumen de las voces en % (0-300)\n"
	  << "chat_voz_volumen=" << s.voice_volume << "\n"
	  << "; Jugadores silenciados en el chat de voz (nombres de cuenta separados por comas)\n"
	  << "chat_voz_silenciados=" << s.voice_muted << "\n"
	  << "chat_voz_aviso_visto2=" << b(s.voice_notice) << "\n"
	  << "; Enviar datos de rendimiento (anonimos): 1 al cerrar el juego se manda un resumen (FPS, tirones, CPU, grafica, RAM, VRAM) a nuestro servidor para optimizar el port. Sin nombre, cuenta ni IP. 0: no se envia nada\n"
	  << "telemetria_rendimiento=" << b(s.telemetry) << "\n"
	  << "; Deshabilitar trucos y mejoras: 1 el menu F2 no ofrece trucos, armas, objetos, almas ni nivel, y todos quedan apagados\n"
	  << "sin_trucos=" << b(s.no_cheats) << "\n"
	  << "; Randomizer: 1 partida sin conexión con los Trofeos Randomizer (y los trucos apagados); semilla 0 = una nueva cada vez\n"
	  << "randomizer=" << b(s.randomizer) << "\n"
	  << "randomizer_semilla=" << s.randomizer_seed << "\n"
	  << "; Enemigos de todos los mundos en todos los mundos (1 por defecto)\n"
	  << "randomizer_mundos=" << b(s.randomizer_cross) << "\n"
	  << "; Dificultad del randomizer: 1 fácil (menos copias), 2 intermedio (todas), 3 difícil (todas + Vanguard en el primer patio)\n"
	  << "randomizer_dificultad=" << s.randomizer_difficulty << "\n"
	  << "; Modo Contrarreloj (20:00) del randomizer: empieza solo al cargar el mundo (F6 dos veces tambien lo empieza)\n"
	  << "contrarreloj=" << b(s.contrarreloj) << "\n\n"
	  << "[Avanzado]\n"
	  << "; Interruptores del emulador: KYTY_X=1;KYTY_Y=2 (KYTY_X= lo quita). Solo para pruebas.\n"
	  << "extra=" << s.extra << "\n";
	return o.str();
}

bool SaveSettingsText(const std::string& path, const std::string& text) {
	// (ini-ruta) wide paths; the folder made if missing (the %APPDATA% fallback); a failed rename (antivirus / OneDrive
	// holding the file) falls back to writing it directly.
	const std::filesystem::path dst = IniFsPath(path);
	std::filesystem::path       tmp = dst;
	tmp += L".tmp";
	std::error_code ec;
	if (dst.has_parent_path()) std::filesystem::create_directories(dst.parent_path(), ec);
	{
		std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
		if (!out) return false;
		out << text;
		out.flush();
		if (!out) return false;
	}
	std::filesystem::rename(tmp, dst, ec);
	if (!ec) return true;
	std::filesystem::remove(tmp, ec);
	std::ofstream direct(dst, std::ios::binary | std::ios::trunc);
	if (!direct) return false;
	direct << text;
	direct.flush();
	return static_cast<bool>(direct);
}

bool SaveSettings(const std::string& path, const Settings& s) { return SaveSettingsText(path, SettingsText(s)); }


// (ds-pc-port37) Launcher-souls.ps1's $gameSettings, as it is (names, levels, convars and tips).
const GameSetting kGameSettings[] = {
	{"gs_sun", "Sombras", false, "Sombras del sol", {"r_virtualGeometryNumShadowCascades=1;sunShadowMaxDistance=60;sunShadowCascadeDistance0=60;sunShadowLightDistance=1000", "r_virtualGeometryNumShadowCascades=2;sunShadowMaxDistance=125;sunShadowCascadeDistance0=22;sunShadowCascadeDistance1=125;sunShadowLightDistance=1000", "r_virtualGeometryNumShadowCascades=2;sunShadowMaxDistance=250;sunShadowCascadeDistance0=40;sunShadowCascadeDistance1=250;sunShadowLightDistance=1000", "r_virtualGeometryNumShadowCascades=4;sunShadowMaxDistance=400;sunShadowCascadeDistance0=27;sunShadowCascadeDistance1=61;sunShadowCascadeDistance2=131;sunShadowCascadeDistance3=400;sunShadowLightDistance=1000", "r_virtualGeometryNumShadowCascades=4;sunShadowMaxDistance=1000;sunShadowCascadeDistance0=65;sunShadowCascadeDistance1=142;sunShadowCascadeDistance2=300;sunShadowCascadeDistance3=1000;sunShadowLightDistance=1000"},
	 "Sombras del sol del juego: hasta donde llegan y en cuantas cascadas se reparten. Bajo 60 m (1 cascada), Medio 125 m (2), Alto 250 m (2, el valor de fabrica), Ultra 400 m (4), Extremo 1000 m (4, el máximo del juego). Cuesta GPU y CPU (las sombras son unos 2600 dibujados por frame); Extremo puede costar un 10-15 % de FPS. Manda sobre el desplegable Sombras."},
	{"gs_spot", "Sombras", true, "Sombras de antorchas", {"r_enableSpotShadows=false", "r_enableSpotShadows=true", nullptr, nullptr, nullptr},
	 "Sombras que proyectan antorchas, hogueras y otras luces (unas 7 por escena en 1-1). No: más FPS, pero sin esas sombras. El juego no tiene ajuste de distancia ni de resolución para ellas.",  1},
	{"gs_contact", "Sombras", false, "Sombras de contacto", {"r_contactShadowsEnabled=false", "r_contactShadowsEnabled=true;r_contactShadowsDistance=0.03", "r_contactShadowsEnabled=true;r_contactShadowsDistance=0.06", "r_contactShadowsEnabled=true;r_contactShadowsDistance=0.1", "r_contactShadowsEnabled=true;r_contactShadowsDistance=0.3;r_contactShadowsThickness=0.12;r_contactShadowsSoftness=0.2"},
	 "Sombras de contacto del juego: sombras finas donde los objetos tocan el suelo y las paredes. Bajo: apagadas. Medio, Alto (de fabrica), Ultra y Extremo: alcance 0,03 / 0,06 / 0,10 / 0,30 (Extremo también más gruesas y más definidas). Cuesta poco; con mucho alcance pueden salir halos."},
	{"gs_ambient", "Iluminación", false, "Sombreado ambiental", {"r_enableAmbientShadowing=false", "r_enableAmbientShadowing=true;r_ambientShadowCutoffDistance=50;r_ambientShadowCutoffFadeDistance=10", "r_enableAmbientShadowing=true;r_ambientShadowCutoffDistance=100;r_ambientShadowCutoffFadeDistance=20", "r_enableAmbientShadowing=true;r_ambientShadowCutoffDistance=250;r_ambientShadowCutoffFadeDistance=40", "r_enableAmbientShadowing=true;r_ambientShadowCutoffDistance=1000;r_ambientShadowCutoffFadeDistance=100"},
	 "Sombreado ambiental del juego: oscurece bajo personajes y objetos con la luz del entorno. Bajo: apagado (más FPS). Medio 50 m, Alto 100 m (de fabrica), Ultra 250 m, Extremo 1000 m (el máximo): hasta donde se dibuja. Más distancia = más GPU en zonas abiertas."},
	{"gs_gi", "Iluminación", false, "Iluminación global", {"GIEnableMultiBounce=false;GIUpdateNumIteraions=1;r_iblResolution=HalfResX", "GIEnableMultiBounce=true;GIUpdateNumIteraions=1;r_iblResolution=HalfResX", "GIEnableMultiBounce=true;GIUpdateNumIteraions=1;r_iblResolution=Full", "GIEnableMultiBounce=true;GIUpdateNumIteraions=2;GILightCutoffIntensity=0.0005;r_iblResolution=Full", "GIEnableMultiBounce=true;GIUpdateNumIteraions=4;GILightCutoffIntensity=0.0001;GILightMinSubtendedAngle=3;r_iblResolution=Full"},
	 "Iluminación global del juego (luz que rebota). Bajo: sin rebote multiple y reflejos de entorno a media resolución. Medio: como el modo rendimiento de PS5. Alto: reflejos de entorno completos (modo cine). Ultra y Extremo: 2 o 4 pasadas de actualizacion por frame y cuentan luces más debiles y pequenas. Cuesta GPU (Extremo bastante). El modo del juego puede volver a fijar los reflejos de entorno al cargar."},
	{"gs_dist", "Distancia", false, "Distancia de dibujado", {"r_forceViewportHeightForPixelSizeCalc=480;r_fadeOutInstanceOverDistance=6", "r_forceViewportHeightForPixelSizeCalc=720;r_fadeOutInstanceOverDistance=10", "r_forceViewportHeightForPixelSizeCalc=1080;r_fadeOutInstanceOverDistance=15", "r_forceViewportHeightForPixelSizeCalc=1440;r_fadeOutInstanceOverDistance=35", "r_forceViewportHeightForPixelSizeCalc=2160;r_fadeOutInstanceOverDistance=60"},
	 "Distancia de dibujado: el detalle de los modelos (LOD) se elige como para una imagen de 480 / 720 / 1080 (de fabrica) / 1440 / 2160 lineas, y el fundido de los objetos lejanos pasa a 6 / 10 / 15 / 35 / 60. No cambia la resolución. Bajo y Medio ayudan si va justo el procesador; Ultra y Extremo cuestan CPU y GPU. Manda sobre Distancia y Object Fade."},
	{"gs_ssr", "Efectos", false, "Reflejos del juego (SSR)", {"r_ssrEnableOverrides=true;r_ssrMaxIterations=32;r_ssrMaxRayLength=300;r_ssrCutoffDistance=250", "r_ssrEnableOverrides=true;r_ssrMaxIterations=64;r_ssrMaxRayLength=600;r_ssrCutoffDistance=500", "r_ssrEnableOverrides=true;r_ssrMaxIterations=128;r_ssrMaxRayLength=1000;r_ssrCutoffDistance=1000", "r_ssrEnableOverrides=true;r_ssrMaxIterations=192;r_ssrMaxRayLength=1400;r_ssrCutoffDistance=1500", "r_ssrEnableOverrides=true;r_ssrMaxIterations=256;r_ssrMaxRayLength=1600;r_ssrCutoffDistance=5000"},
	 "Reflejos en pantalla del juego (agua, charcos, suelos mojados). Pasos / largo del rayo / distancia: Bajo 32 / 300 / 250, Medio 64 / 600 / 500, Alto 128 / 1000 / 1000 (de fabrica), Ultra 192 / 1400 / 1500, Extremo 256 / 1600 / 5000 (el máximo). Cuesta GPU, sobre todo con lluvia. Manda sobre Reflections."},
	{"gs_tess", "Efectos", false, "Teselado / relieve", {"r_tessellationDensity=4.0;r_tessellationSmallestEdgeLength=0.08;r_tessellationFadeOutStart=6.0;r_tessellationFadeOutRange=2.0", "r_tessellationDensity=8.0;r_tessellationSmallestEdgeLength=0.04;r_tessellationFadeOutStart=12.0;r_tessellationFadeOutRange=3.0", "r_tessellationDensity=18.0;r_tessellationSmallestEdgeLength=0.02;r_tessellationFadeOutStart=15.0;r_tessellationFadeOutRange=3.0", "r_tessellationDensity=20.0;r_tessellationSmallestEdgeLength=0.015;r_tessellationFadeOutStart=25.0;r_tessellationFadeOutRange=5.0", "r_tessellationDensity=20.0;r_tessellationSmallestEdgeLength=0.01;r_tessellationFadeOutStart=40.0;r_tessellationFadeOutRange=8.0"},
	 "Teselado: relieve de verdad en suelos de piedra, barro y paredes. Bajo: menos relieve y solo de cerca. Medio: modo rendimiento de PS5. Alto: modo cine de PS5. Ultra y Extremo: más denso y hasta 25 / 40 m. Cuesta GPU. Ojo: el juego vuelve a poner el de su modo al cargar su configuración; si no ves cambio, es eso."},
	{"gs_fog", "Efectos", true, "Niebla volumetrica", {"fog_enable=false", "fog_enable=true", nullptr, nullptr, nullptr},
	 "Niebla volumetrica: la bruma iluminada por el sol y las antorchas. No: unos 4-5 % más FPS, pero cambia mucho el aspecto del juego."},
	{"gs_fogden", "Efectos", false, "Densidad de niebla", {"fog_density=0.6", "fog_density=1.0", "fog_density=1.5", "fog_density=2.5", "fog_density=4.0"},
	 "Cuanta niebla hay en el aire (fog_density del juego, 1.0 = como viene). Bajo 0.6, Medio 1.0, Alto 1.5, Ultra 2.5, Extremo 4.0. Más niebla = más ambiente y rayos de luz más visibles. Casi no cuesta."},
	{"gs_fogpart", "Efectos", true, "Niebla con partículas", {"fog_enableParticles=false", "fog_enableParticles=true", nullptr, nullptr, nullptr},
	 "Partículas dentro de la niebla volumetrica (motas y polvo en el aire, sobre todo con luz). Si: más ambiente, cuesta poco. Necesita la niebla volumetrica activa."},
	{"gs_decal", "Efectos", true, "Sangre y suciedad", {"r_projectedDecalEnable=false", "r_projectedDecalEnable=true", nullptr, nullptr, nullptr},
	 "Calcomanias proyectadas: sangre, manchas, suciedad y marcas en el suelo y las paredes. No: casi la mitad de dibujados menos en 1-1 y bastantes más FPS, pero se pierde mucho detalle."},
	{"gs_mblur", "Postprocesado", true, "Desenfoque de movimiento", {"r_motionBlurEnable=false", "r_motionBlurEnable=true", nullptr, nullptr, nullptr},
	 "Desenfoque de movimiento del juego al girar la cámara. No: imagen más nitida en movimiento. Casi no cuesta. Manda sobre la casilla Motion Blur."},
	{"gs_dof", "Postprocesado", true, "Profundidad de campo", {"r_dofEnable=false", "r_dofEnable=true", nullptr, nullptr, nullptr},
	 "Profundidad de campo: desenfoque del fondo en cinematicas y menús. No: todo enfocado; ahorra un poco. Manda sobre la casilla Depth of Field."},
	{"gs_vignette", "Postprocesado", true, "Viñeta (bordes oscuros)", {"r_vignetteEnable=false", "r_vignetteEnable=true", nullptr, nullptr, nullptr},
	 "Viñeta: oscurecimiento de las esquinas de la imagen. No cuesta FPS. Manda sobre la casilla Vignette."},
	{"gs_bloom", "Postprocesado", true, "Bloom (resplandor)", {"r_bloomEnable=false", "r_bloomEnable=true", nullptr, nullptr, nullptr},
	 "Bloom: resplandor alrededor de las luces y las zonas brillantes. Cuesta muy poco. Manda sobre la casilla Bloom."},
	{"gs_eyeadapt", "Postprocesado", true, "Adaptación de la vista", {"r_exposureEyeAdaptEnable=false", "r_exposureEyeAdaptEnable=true", nullptr, nullptr, nullptr},
	 "Adaptación de la vista: la exposición cambia poco a poco al pasar de zonas oscuras a claras. No: exposición fija. No cuesta FPS. Manda sobre la casilla Eye Adaptation."},
	{"gs_aasharp", "Postprocesado", false, "Nitidez del antialiasing", {"r_aaSharpenStrengthStatic=1.2;r_aaSharpenStrengthMotion=1.2;r_aaHistorySharpeningStrength=0.5", "r_aaSharpenStrengthStatic=2.0;r_aaSharpenStrengthMotion=2.0;r_aaHistorySharpeningStrength=0.7", "r_aaSharpenStrengthStatic=2.5;r_aaSharpenStrengthMotion=2.5;r_aaHistorySharpeningStrength=0.8", "r_aaSharpenStrengthStatic=3.5;r_aaSharpenStrengthMotion=3.5;r_aaHistorySharpeningStrength=0.9", "r_aaSharpenStrengthStatic=5.0;r_aaSharpenStrengthMotion=5.0;r_aaHistorySharpeningStrength=1.0"},
	 "Nitidez del antialiasing temporal del juego: Bajo 1,2, Medio 2,0, Alto 2,5 (de fabrica), Ultra 3,5, Extremo 5,0 (la del historial de 0,5 a 1,0). No cuesta FPS; mucha puede marcar bordes y brillos. Manda sobre AA Sharpness."},
	{"gs_texcache", "Memoria", true, "Guardar texturas que no se usan", {"cacheUnusedTextures=false", "cacheUnusedTextures=true", nullptr, nullptr, nullptr},
	 "El juego guarda en la RAM las texturas de zonas por las que ya pasaste, por si vuelves, hasta 8 GB (texturePoolSizeMiBs). Si (de fabrica): vuelve antes a esas zonas. No: las suelta y la RAM sube mucho menos; misma calidad de texturas, alguna puede tardar un poco en cargar al volver. Recomendado No en PCs de 16 GB."},
};

const GameSetting* GameSettings(size_t* count) {
	*count = std::size(kGameSettings);
	return kGameSettings;
}

int GameSettingLevel(const Settings& s, const char* id) {
	const std::string key = std::string(id) + "=";
	size_t at = 0;
	while (at <= s.game_settings.size()) {
		const size_t end  = std::min(s.game_settings.find(';', at), s.game_settings.size());
		const auto   item = s.game_settings.substr(at, end - at);
		at                = end + 1;
		if (item.rfind(key, 0) == 0) return std::clamp(std::atoi(item.c_str() + key.size()), 0, 5);
	}
	// Absent from ajustes_juego: the entry's own default (gs_spot = off). An explicit "=0" is Predeterminado (the game's own).
	for (const auto& g: kGameSettings)
		if (std::strcmp(g.id, id) == 0) return g.def;
	return 0;
}

void SetGameSettingLevel(Settings* s, const char* id, int level) {
	std::string out;
	for (const auto& g: kGameSettings) {
		const int v = std::strcmp(g.id, id) == 0 ? level : GameSettingLevel(*s, g.id);
		// Entries whose default is not 0 are always written, so that "Predeterminado" (0) survives a reload.
		if (v > 0 || g.def != 0) out += (out.empty() ? "" : ";") + std::string(g.id) + "=" + std::to_string(v);
	}
	s->game_settings = out;
}

void ResetGameSettings(Settings* s) {
	std::string out;
	for (const auto& g: kGameSettings)
		if (g.def != 0) out += (out.empty() ? "" : ";") + std::string(g.id) + "=" + std::to_string(g.def); // (11-28) restablecer = el valor por defecto (gs_spot No)
	s->game_settings = out;
}

// (reescalado-vivo 5) LA tabla de valores por nivel: la usan el lanzador (BuildLaunch: KYTY_GAME_CONVARS y
// KYTY_GAME_CONVARS_EXTRA) y el menu del juego en vivo (ds-menu-nativo.inc CvTargets), sin copias: el mismo nivel da el
// mismo valor de cada convar se elija donde se elija. Valores de la release 9912587 (lo nuevo: Distancia Ultra,
// Sombras Muy bajo, Teselado Apagado / Muy bajo, IBL Baja). Orden: lo de despues gana.
// (reescalado-vivo 6) The launcher's 3D for an upscaler's ratio (BuildLaunch -> KYTY_UPSCALE_RATIO -> the game's
// InstallRenderSize: lround(output / ratio)); the game's menu (Calidad del reescalado, Reescalador) asks the same.
// DLSS takes the 3D between half the output and the output, or exactly a third, at least 360 lines (720 at 4K): else
// the nearest valid one below.
double LauncherRatio(const std::string& upscaler, double ratio, int out_h, bool nvidia) {
	if (upscaler != "dlss" || !nvidia || ratio <= 0 || out_h <= 0) return ratio;
	const int  least = out_h < 2160 ? 360 : 720;
	const int  in_h  = static_cast<int>(Ds3d(out_h, ratio));
	const int  half  = (out_h + 1) / 2;
	const int  third = static_cast<int>(std::lround(out_h / 3.0));
	const bool ok    = (in_h >= half && in_h <= out_h && in_h >= least) || (in_h == third && in_h >= least);
	if (ok) return ratio;
	const int pick = (least <= third) ? third : (least >= half ? least : half);
	return std::round(out_h / static_cast<double>(pick) * 10000.0) / 10000.0;
}
int LauncherRenderHeight(const std::string& upscaler, double ratio, int out_h, bool nvidia) {
	const double r = LauncherRatio(upscaler, ratio, out_h, nvidia);
	return r > 0 ? static_cast<int>(std::lround(out_h / r)) : out_h;
}

// (sombras-lejanas) [Ghidra projelf_par1] The sun cascades. CascadedShadows FUN_00a11220 draws 4 cascades every frame
// (RenderShadowCascade FUN_00a13650 -> FUN_00a13e60 for i = 3, 2, 1, 0: lists 0xab57d0 buckets 0/1/3, XPR FUN_00ab6080
// passes i and i+4; only the VirtualGeometry pass FUN_00a57af0 is limited to i < r_virtualGeometryNumShadowCascades
// cfg+0xa00). The ends are computed EVERY FRAME in FUN_009e15c0 (called by the view setup FUN_00ab1acb at 0xab1c80, the
// one gated by r_enableCascadeShadows cfg+0xcd): with k = 1 (below the expected shadow FOV) and M = sunShadowMaxDistance
// (cfg+0xd8), end_i = k * M * sunShadowCascadeDistance_i / sunShadowCascadeDistance3 (cfg+0xdc, 0xe0, 0xe4, 0xe8; the last
// = M), start_{i+1} = end_i - 1 / 2 / 4 m (DAT_024f5e00, DAT_0237e00c); each cascade camera FUN_009e21d0 (x4 from
// 0x9e213a..0x9e2195) sits sunShadowLightDistance (cfg+0xec) back. So the "distances" are ratios of the 4th, not metres:
// the game's own (render-config init FUN_00944bc0: 42 / 250 / 2.6 / 8 / 24 / 100 / 900 at cfg+0xd4..0xec) give the
// cascades 0-6.5, 5.5-20, 18-60 and 56-250 m. The old levels (Max 250, 0 = 40, 1 = 250 with 2 / 3 left at 24 / 100) gave
// 0-100, 99-625, 623-60 (empty, inverted) and 56-250 m. Everything here is read every frame: it applies at once.
// Sombras cercanas (Settings::shadows) sets the ends of cascades 0 and 1, Sombras lejanas those of 2 and 3 (and the
// light distance); written as M = end 3, distance3 = 100 and distance_i = 100 * end_i / end 3 (convar range 0..1000,
// FUN_009260b0 in FUN_00944dc0). Both at the game's values: no sun distance is written (Detalle's are dropped).
std::string SunCascades(const Settings& s, const std::string& line) {
	static const char* const keys[] = {"sunShadowMaxDistance", "sunShadowCascadeDistance0", "sunShadowCascadeDistance1",
	                                   "sunShadowCascadeDistance2", "sunShadowCascadeDistance3", "sunShadowLightDistance"};
	std::string out;
	size_t      at = 0;
	while (at < line.size()) { // (the line without its sun distances)
		const size_t end = std::min(line.find(';', at), line.size());
		const auto   kv  = line.substr(at, end - at);
		at               = end + 1;
		bool sun         = false;
		for (const char* k: keys)
			if (kv.rfind(std::string(k) + "=", 0) == 0) sun = true;
		if (!sun && !kv.empty()) out += (out.empty() ? "" : ";") + kv;
	}
	struct Near { const char* id; float c0, c1; };
	static const Near near_levels[] = {{"alto", 6.0f, 18.0f}, {"medio", 5.0f, 15.0f}, {"optimizado", 4.5f, 13.0f}, {"bajo", 4.0f, 12.0f}};
	struct Far { const char* id; float c2, c3, light; };
	static const Far far_levels[] = {{"extremo", 160.0f, 700.0f, 1000.0f}, {"ultra", 100.0f, 400.0f, 1000.0f}, {"alto", 60.0f, 250.0f, 0.0f},
	                                 {"medio", 45.0f, 160.0f, 0.0f},       {"bajo", 35.0f, 100.0f, 0.0f},
	                                 {"muy-bajo", 30.0f, 60.0f, 0.0f}};
	float c[4]  = {6.5f, 20.0f, 60.0f, 250.0f}; // (the game's)
	float light = 0.0f;
	bool  own   = true;
	for (const auto& n: near_levels)
		if (s.shadows == n.id) { c[0] = n.c0; c[1] = n.c1; own = false; }
	for (const auto& f: far_levels)
		if (s.shadows_far == f.id) { c[2] = f.c2; c[3] = f.c3; light = f.light; own = false; }
	if (own) return out;
	c[2] = std::max(c[2], c[1] * 1.5f);
	c[3] = std::min(1000.0f, std::max(c[3], c[2] * 1.5f));
	char b[256];
	std::snprintf(b, sizeof(b), "sunShadowMaxDistance=%.4g;sunShadowCascadeDistance0=%.4g;sunShadowCascadeDistance1=%.4g;"
	              "sunShadowCascadeDistance2=%.4g;sunShadowCascadeDistance3=100",
	              static_cast<double>(c[3]), static_cast<double>(100.0f * c[0] / c[3]), static_cast<double>(100.0f * c[1] / c[3]),
	              static_cast<double>(100.0f * c[2] / c[3]));
	out += (out.empty() ? "" : ";") + std::string(b);
	if (light > 0.0f) out += ";sunShadowLightDistance=" + std::to_string(static_cast<int>(light));
	return out;
}

std::string LevelConvarsMain(const Settings& s) {
	std::string out;
	const auto  add = [&](const std::string& v) {
		if (!v.empty()) out += (out.empty() ? "" : ";") + v;
	};
	static const std::map<std::string, std::string> quality = {
	    // (reescalado-vivo 4) Como la release 9912587: Maximo ("standard", el de Rendimiento) sin convar = la altura real
	    // (-1); 2880/2160 de a9037ba7 mantenian los modelos detallados mas lejos (mas draws en el hilo de render). Solo
	    // Ultra / Extremo ("ultra") suben de la altura real.
	    {"ultra", "r_forceViewportHeightForPixelSizeCalc=2160"}, {"high", "r_forceViewportHeightForPixelSizeCalc=1080"},
	    {"low", "r_forceViewportHeightForPixelSizeCalc=720"}, {"optimizado", "r_forceViewportHeightForPixelSizeCalc=600"},
	    {"lowest", "r_forceViewportHeightForPixelSizeCalc=480"}};
	if (auto it = quality.find(s.quality); it != quality.end()) add(it->second);
	static const std::map<std::string, std::string> extra = {
		    {"refl_ultra", "r_ssrEnableOverrides=true;r_ssrMaxIterations=192;r_ssrMaxRayLength=1400;r_ssrCutoffDistance=1500"},
		    {"refl_normal", "r_ssrEnableOverrides=true;r_ssrMaxIterations=64;r_ssrMaxRayLength=600;r_ssrCutoffDistance=500"},
		    {"refl_optimizado", "r_ssrEnableOverrides=true;r_ssrMaxIterations=48;r_ssrMaxRayLength=450;r_ssrCutoffDistance=375"},
		    {"refl_bajo", "r_ssrEnableOverrides=true;r_ssrMaxIterations=32;r_ssrMaxRayLength=300;r_ssrCutoffDistance=250"},
		    {"fade_ultra", "r_fadeOutInstanceOverDistance=35"},
		    {"fade_normal", "r_fadeOutInstanceOverDistance=10"},
		    {"fade_optimizado", "r_fadeOutInstanceOverDistance=8"},
		    {"fade_bajo", "r_fadeOutInstanceOverDistance=6"},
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
		              "r_fadeOutInstanceOverDistance=60;r_ssrEnableOverrides=true;r_ssrMaxIterations=256;r_ssrMaxRayLength=1600;"
		              "r_ssrCutoffDistance=5000;r_iblResolution=Full;r_tessellationDensity=20.0;r_tessellationSmallestEdgeLength=0.015;"
		              "r_tessellationFadeOutStart=25.0;r_tessellationFadeOutRange=5.0"},
		    {"muy-alto", "r_virtualGeometryNumShadowCascades=2;sunShadowMaxDistance=250;sunShadowCascadeDistance0=40;sunShadowCascadeDistance1=250;"
		                 "r_iblResolution=Full;r_tessellationDensity=18.0;r_tessellationSmallestEdgeLength=0.02;r_tessellationFadeOutStart=15.0;"
		                 "r_tessellationFadeOutRange=3.0"},
		    {"normal", "r_virtualGeometryNumShadowCascades=2;sunShadowMaxDistance=180;sunShadowCascadeDistance0=30;sunShadowCascadeDistance1=180;"
		               "r_iblResolution=HalfResX;r_tessellationDensity=6.0;r_tessellationSmallestEdgeLength=0.06;r_tessellationFadeOutStart=9.0;"
		               "r_tessellationFadeOutRange=3.0"},
		    {"optimizado", "r_virtualGeometryNumShadowCascades=2;sunShadowMaxDistance=150;sunShadowCascadeDistance0=28;sunShadowCascadeDistance1=150;"
		                   "r_iblResolution=HalfResX;r_tessellationDensity=5.0;r_tessellationSmallestEdgeLength=0.07;r_tessellationFadeOutStart=7.5;"
		                   "r_tessellationFadeOutRange=2.5"},
		    {"bajo", "r_virtualGeometryNumShadowCascades=1;sunShadowMaxDistance=125;sunShadowCascadeDistance0=125;r_iblResolution=HalfResX;"
		             "r_tessellationDensity=4.0;r_tessellationSmallestEdgeLength=0.08;r_tessellationFadeOutStart=6.0;r_tessellationFadeOutRange=2.0"}};
	if (auto it = details.find(s.detail); it != details.end()) add(it->second);
	// (sombras-lejanas) Sombras = Sombras cercanas: its sun distances go through SunCascades below; here only the rest.
	static const std::map<std::string, std::string> shadows = {
		    {"optimizado", "r_enableAmbientShadowing=false"},
		    {"bajo", "r_enableAmbientShadowing=false;r_enableSpotShadows=false"},
		    {"muy-bajo", kShadowsMuyBajo}};
	if (auto it = shadows.find(s.shadows); it != shadows.end()) add(it->second);
	if (s.shadows != "muy-bajo") out = SunCascades(s, out);
	// (sombras-lejanas) Distancia de dibujado lejana: the fade band of distant objects, after Desvanecimiento (it wins).
	static const std::map<std::string, std::string> draw_far = {
		    {"extremo", "r_fadeOutInstanceOverDistance=60"}, {"ultra", "r_fadeOutInstanceOverDistance=35"},
		    {"alto", "r_fadeOutInstanceOverDistance=15"},    {"medio", "r_fadeOutInstanceOverDistance=10"},
		    {"bajo", "r_fadeOutInstanceOverDistance=6"}};
	if (auto it = draw_far.find(s.draw_far); it != draw_far.end()) add(it->second);
	return out;
}

std::string LevelConvarsExtra(const Settings& s, bool cine4k) {
	const std::string ibl  = !s.ibl.empty() ? s.ibl : cine4k ? "completa" : "mitad";
	const std::string tess = !s.tess.empty() ? s.tess : cine4k ? "alto" : "medio";
	// (reescalado-vivo 5) Los niveles de la release con sus valores de la release; r_tessellationEnable=true y
	// r_tessellationDisplacementScale=1.0 en ellos para que al volver en vivo desde Apagado / Muy bajo quede como al
	// lanzar ([Ghidra FUN_0095c140: 0x2f2ad28 -> cfg+0x968, 0x2f2b888 -> cfg+0x978, rango 0..10]).
	static const std::map<std::string, std::string> tess_cv = {
	    {"no", "r_tessellationEnable=false"},
	    {"muy-bajo", "r_tessellationEnable=true;r_tessellationDensity=3.0;r_tessellationSmallestEdgeLength=0.10;r_tessellationFadeOutStart=5.0;r_tessellationFadeOutRange=2.0;r_tessellationDisplacementScale=0.5"},
	    {"bajo", "r_tessellationEnable=true;r_tessellationDensity=4.0;r_tessellationSmallestEdgeLength=0.08;r_tessellationFadeOutStart=6.0;r_tessellationFadeOutRange=2.0;r_tessellationDisplacementScale=1.0"},
	    {"optimizado", "r_tessellationEnable=true;r_tessellationDensity=6.0;r_tessellationSmallestEdgeLength=0.06;r_tessellationFadeOutStart=9.0;r_tessellationFadeOutRange=2.5;r_tessellationDisplacementScale=1.0"},
	    {"medio", "r_tessellationEnable=true;r_tessellationDensity=8.0;r_tessellationSmallestEdgeLength=0.04;r_tessellationFadeOutStart=12.0;r_tessellationFadeOutRange=3.0;r_tessellationDisplacementScale=1.0"},
	    {"alto", "r_tessellationEnable=true;r_tessellationDensity=18.0;r_tessellationSmallestEdgeLength=0.02;r_tessellationFadeOutStart=15.0;r_tessellationFadeOutRange=3.0;r_tessellationDisplacementScale=1.0"},
	    {"ultra", "r_tessellationEnable=true;r_tessellationDensity=20.0;r_tessellationSmallestEdgeLength=0.015;r_tessellationFadeOutStart=25.0;r_tessellationFadeOutRange=5.0;r_tessellationDisplacementScale=1.0"},
	    {"extremo", "r_tessellationEnable=true;r_tessellationDensity=20.0;r_tessellationSmallestEdgeLength=0.01;r_tessellationFadeOutStart=40.0;r_tessellationFadeOutRange=8.0;r_tessellationDisplacementScale=1.0"}};
	std::string x = std::string("r_iblResolution=") + (ibl == "completa" ? "Full" : ibl == "baja" ? "HalfResXAndY" : "HalfResX");
	if (auto it = tess_cv.find(tess); it != tess_cv.end()) x += ";" + it->second;
	return x;
}

std::string GameSettingsConvars(const Settings& s) {
	std::string out;
	for (const auto& g: kGameSettings) {
		const int v = GameSettingLevel(s, g.id);
		if (v > 0 && v <= 5 && g.levels[v - 1] != nullptr) out += (out.empty() ? "" : ";") + std::string(g.levels[v - 1]);
	}
	return out;
}

std::string ShadowFilterLevel(const Settings& s) {
	// (rtx1b) Only "Bordes sombras": rtx1 raised it from Sombras mejoradas and that changed the driver cache key (a cold
	// pipeline cache, PCSS lighting shaders made on the render thread: [L] 20261119-040338, 24 pipelines, 18.2 s, no frame).
	return s.shadow_edges == "1" || s.shadow_edges == "2" || s.shadow_edges == "3" ? s.shadow_edges : std::string();
}

std::string DriverCacheKey(const Settings& s) {
	std::string key = "1f3c29b70e536c8f5a5e812e793b33ac2eb6858b4810ed98ca2a51b9fa5eed97";
	if (const auto level = ShadowFilterLevel(s); !level.empty()) key.replace(key.size() - 2, 2, "f" + level);
	return key;
}

bool LowRam(const Settings& s, const PcInfo& pc) {
	// (10-28) "Mejoras para equipos de 16 GB de RAM" (on by default) on a PC of 20 GB or less, or simulated.
	// (picos3) On by itself on a PC of 20 GB or less: without it a 16 GB PC got no 6 GB kept in RAM (KYTY_RESIDENT_MB) and
	// Windows paged the game's memory out while playing - 100-450 ms frames reading it back (backing_read).
	if (pc.ram_gb > 0 && pc.ram_gb <= 20) return true;
	if (s.sim_ram == "8" || s.sim_ram == "16") return true; // (sim-ram4) the simulated PC gets the launcher's low-RAM profile too (log 20261129-221904: ring 768 MiB, PREFETCH 3072)
	return s.simulate_ram16 || s.ram16_boost; // (port28) usable on any PC (off by default; Optimizar turns it on at 20 GB or less)
}

void RecommendFor(PcInfo* pc) {
	// Launcher-souls.ps1 $gpuDb (10-23): the recommended mode and what to expect (measured on an RTX 5080 and a simulated
	// 8 GB card; the rest an ESTIMATE by relative power: the emulator depends a lot on the CPU too).
	struct Row {
		std::vector<const char*> any;
		const char*              mode;
		const char*              expected;
	};
	static const Row rows[] = {
	    // (pascal-compat) GTX 9xx / 10xx: no fragmentShaderBarycentric, the emulator's fallback (normal interpolation); no DLSS.
	    {{"GTX 9", "GTX 10", "GTX TITAN"}, "Optimizado 16 GB RAM / 8 GB VRAM",
	     "EXPERIMENTAL: sin fragmentShaderBarycentric (respaldo del emulador) ni DLSS (FSR). 900p: ~30 FPS; puede no ir fluido"},
	    {{"RX 4", "RX 5", "VEGA", "RADEON VII"}, "NO COMPATIBLE",
	     "tu gráfica no tiene fragmentShaderBarycentric (hace falta NVIDIA RTX 20 / GTX 16 o AMD RX 6000 o más nuevas)"},
	    {{"RTX 509", "RTX 508", "RTX 409", "RTX 408", "RX 7900 XTX"}, "Extremo 2160p",
	     "4K cine: ~40-50 FPS reales (150-224 en pantalla con FG). 1440p: 60-75 reales"},
	    {{"RTX 507", "RTX 4070 TI", "RTX 4070 SUPER", "RTX 309", "RTX 3080 TI", "RX 907", "RX 7900 XT", "RX 7900 GRE", "RX 6950"},
	     "Ultra 1440p", "1440p: ~50-65 FPS reales (150-224 en pantalla con FG)"},
	    {{"RTX 4070", "RTX 4060 TI 16", "RTX 3080", "RTX 506", "RX 6800", "RX 6900", "RX 7800", "RX 7700", "B580", "B570"},
	     "Modo Souls equilibrado", "1440p: 45 FPS reales fijos (90 en pantalla con AMD x2)"},
	    {{"RTX 4060", "RTX 3070", "RTX 3060", "RTX 207", "RTX 208", "RTX 2060", "RX 66", "RX 7600", "RX 6700", "ARC A7"},
	     "Modo Souls ligero", "1080p: 30 FPS reales fijos (60 en pantalla con AMD x2); 8 GB de VRAM justos"},
	    {{"GTX", "RX 6500", "RX 6400", "ARC A3", "ARC A5", "RADEON(TM) GRAPHICS", "IRIS", "UHD"}, "Optimizado 16 GB RAM / 8 GB VRAM",
	     "900p: 30 FPS reales fijos (60 con AMD x2); puede no ir fluido"},
	};
	std::string up = pc->gpu;
	std::transform(up.begin(), up.end(), up.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
	pc->recommended.clear();
	pc->expected.clear();
	pc->unsupported = false;
	for (const auto& row: rows) {
		bool hit = false;
		for (const char* k: row.any) {
			const auto at = up.find(k);
			if (at == std::string::npos) continue;
			// "RX 4" / "RX 5" / "GTX 9": the old generations only (RX 4xx / 5xx, RX 5x00), not RX 6000+ that also start so.
			const std::string key = k;
			if ((key == "RX 4" || key == "RX 5") && at + key.size() < up.size()) {
				size_t digits = 0;
				for (size_t i = at + key.size() - 1; i < up.size() && std::isdigit(static_cast<unsigned char>(up[i])) != 0; i++) digits++;
				if (digits != 3 && digits != 4) continue;
				if (digits == 4 && key == "RX 4") continue;
			}
			hit = true;
			break;
		}
		if (!hit) continue;
		pc->recommended = row.mode;
		pc->expected    = row.expected;
		pc->unsupported = std::strcmp(row.mode, "NO COMPATIBLE") == 0;
		return;
	}
}

// (trucos-online) ds-settings.h
static std::atomic<bool> g_cheats_used {false};
void MarkCheatsUsed(const char* what) {
	if (!g_cheats_used.exchange(true)) {
		std::printf("[port] trucos: usados en esta sesion (%s): online bloqueado hasta reiniciar sin trucos\n", what != nullptr ? what : "?");
		std::fflush(stdout);
	}
}
bool CheatsUsed() { return g_cheats_used.load(); }
bool CheatsOnlineAllowed() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_TRUCOS_ONLINE");
		return v != nullptr && std::string(v) == "1";
	}();
	return on;
}
bool CheatsBlockOnline() { return CheatsUsed() && !CheatsOnlineAllowed(); }

// (trucos-partida) ds-settings.h
namespace {
const std::string g_save_root;         // "" = the current folder, the port's (libSaveData's paths are relative too)
std::atomic<int> g_cheat_save {0};     // 0 clean, 1 switching, 2 cheats, 3 failed
std::string PartidaFile() { return g_save_root + "_SaveData/port-partida.ini"; }
} // namespace
bool CheatSaveOffline() {
	std::ifstream f(PartidaFile());
	std::string   line;
	while (std::getline(f, line))
		if (line.rfind("partida=", 0) == 0) return line.substr(8, 6) == "trucos";
	return false;
}
void SetCheatSaveOffline(bool on) {
	std::error_code ec;
	std::filesystem::create_directories(g_save_root + "_SaveData", ec);
	const std::string tmp = PartidaFile() + ".tmp";
	{
		std::ofstream f(tmp, std::ios::trunc);
		f << "; Partida de las sesiones sin conexion: trucos = _SaveData-trucos, limpia = _SaveData (la del online)\n"
		  << "partida=" << (on ? "trucos" : "limpia") << "\n";
	}
	std::filesystem::rename(tmp, PartidaFile(), ec);
	std::printf("[trucos] partida sin conexion desde el proximo arranque: %s\n", on ? "con trucos (_SaveData-trucos)" : "limpia (_SaveData)");
	std::fflush(stdout);
}
bool CheatSaveExists() {
	std::error_code ec;
	return std::filesystem::is_directory(g_save_root + "_SaveData-trucos", ec);
}
void SelectSaveAtStart(bool online, bool rando) {
	if (Libs::SaveData::UseRandoSaveAtStart(rando)) { // (rando-partida) its own playthrough, never _SaveData nor _SaveData-trucos
		g_cheat_save = 0;
		return;
	}
	const bool want = online ? CheatsOnlineAllowed() : CheatSaveOffline(); // (trucos-online) switch on: online plays _SaveData-trucos
	if (online && !CheatsOnlineAllowed()) std::printf("[trucos] partida: online: siempre la limpia (_SaveData); nada de _SaveData-trucos\n");
	g_cheat_save = Libs::SaveData::UseCheatSaveAtStart(want) ? 2 : 0;
}
bool RequestCheatSave() {
	if (Libs::SaveData::RandoSaveActive()) return true; // (rando-partida) the randomizer's save is never the online one
	if (Libs::SaveData::CheatSaveActive()) {
		g_cheat_save = 2;
		return true;
	}
	int expected = g_cheat_save.load();
	if (expected == 1 || !g_cheat_save.compare_exchange_strong(expected, 1)) return false;
	std::printf("[trucos] partida: primer truco de la sesion: se pasa a la partida con trucos (_SaveData-trucos)\n");
	std::fflush(stdout);
	std::thread([] {
		std::string archived;
		const bool  ok = Libs::SaveData::SwitchToCheatSave(60000, &archived);
		if (ok) SetCheatSaveOffline(true);
		g_cheat_save = ok ? 2 : 3;
	}).detach();
	return false;
}
int CheatSaveState() { return g_cheat_save.load(); }

// (rando-online) See ds-settings.h.
namespace {
constexpr const char* kSalaAbc = "0123456789ABCDEFGHJKMNPQRSTVWXYZ"; // Crockford base32
uint32_t SalaFnv(const std::string& t) {
	uint32_t h = 2166136261u;
	for (unsigned char c: t) h = (h ^ c) * 16777619u;
	return h;
}
uint32_t SalaPayload(int seed, int difficulty, bool cross) {
	return (static_cast<uint32_t>(seed) & 0xFFFFFu) | (static_cast<uint32_t>(difficulty & 3) << 20) | ((cross ? 1u : 0u) << 22) | (1u << 23);
}
uint32_t SalaSum(uint32_t payload) { return SalaFnv("sala1|" + std::to_string(payload)) & 0xFFFFu; }
} // namespace
std::string RandoSalaCode(int seed, int difficulty, bool cross) {
	const uint32_t p = SalaPayload(seed, difficulty, cross);
	const uint64_t v = (static_cast<uint64_t>(p) << 16) | SalaSum(p);
	std::string    c(8, '0');
	for (int i = 0; i < 8; i++) c[7 - i] = kSalaAbc[(v >> (5 * i)) & 31u];
	return c;
}
bool RandoSalaDecode(const std::string& code, int* seed, int* difficulty, bool* cross) {
	uint64_t v = 0;
	int      n = 0;
	for (char ch: code) {
		char u = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
		if (u == ' ' || u == '-') continue;
		if (u == 'O') u = '0';
		if (u == 'I' || u == 'L') u = '1';
		const char* f = std::strchr(kSalaAbc, u);
		if (u == 0 || f == nullptr) return false;
		v = (v << 5) | static_cast<uint64_t>(f - kSalaAbc);
		if (++n > 8) return false;
	}
	if (n != 8) return false;
	const uint32_t p = static_cast<uint32_t>(v >> 16);
	if ((v & 0xFFFFu) != SalaSum(p) || (p >> 23) != 1u) return false;
	const int s = static_cast<int>(p & 0xFFFFFu), d = static_cast<int>((p >> 20) & 3u);
	if (s < 1 || s > 999999 || d < 1 || d > 3) return false;
	if (seed != nullptr) *seed = s;
	if (difficulty != nullptr) *difficulty = d;
	if (cross != nullptr) *cross = ((p >> 22) & 1u) != 0;
	return true;
}
uint32_t RandoSalaKey(int seed, int difficulty, bool cross) {
	return SalaFnv("rnet1|" + std::to_string(seed) + "|" + std::to_string(difficulty) + "|" + (cross ? "1" : "0") + "|rotar0") | 0x80000000u;
}

// (rev-22) Tarjetas NVIDIA que seguro que no tienen DLSS frame generation: RTX 20 y 30, TITAN, y las profesionales Turing y
// Ampere. Con la duda (nombre desconocido o vacio), false.
bool SinDlssFrameGen(const std::string& gpu) {
	std::string up = gpu;
	for (auto& c: up) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
	if (up.find("TITAN") != std::string::npos || up.find("GTX") != std::string::npos || up.find("QUADRO") != std::string::npos) return true;
	if (up.find(" ADA") != std::string::npos || up.find("BLACKWELL") != std::string::npos) return false; // (RTX 2000 / 3500 Ada)
	const auto at = up.find("RTX ");
	if (at == std::string::npos) return false;
	const std::string model = up.substr(at + 4);
	if (model.size() >= 2 && model[0] == 'A' && std::isdigit(static_cast<unsigned char>(model[1]))) return true; // (RTX A4000)
	const int number = std::atoi(model.c_str());
	return number >= 2000 && number < 4000;
}

LaunchPlan BuildLaunch(const Settings& s_in, const std::string& title_id, const PcInfo& pc) {
	Settings retired = s_in;
	RetireOldRt(&retired); // (rtq2) a preset applied in this session may have set an old RT option
	// (calidad-general) KYTY_PRESET=<extremo..muy-bajo|modesto>: the measurement mode (each preset in the same place,
	// standing still): this launch with that preset, settings.ini untouched.
	if (const char* preset = std::getenv("KYTY_PRESET"); preset != nullptr && *preset != '\0') {
		if (std::strcmp(preset, "modesto") == 0) retired.equipo_modesto = true;
		else ApplyQualityPreset(&retired, preset);
		std::printf("[calidad] KYTY_PRESET=%s: modo de medida (settings.ini sin cambios)\n", preset);
	}
	// (calidad-general) Equipo modesto (4 GB, 4 cores / 8 threads): Muy bajo, 30 fps with frame generation x2 fixed
	// (Modo Souls ligero's: FixedFg, AMD x2 on every GPU), the 4-core waits forced and a 4 GB video memory budget.
	if (retired.equipo_modesto) {
		retired.souls_mode = "ligero";
		ApplyQualityPreset(&retired, "muy-bajo");
	}
	const Settings& s = retired;
	LaunchPlan plan;
	Env        env;
	const bool demons = title_id.empty() || title_id.rfind("PPSA0134", 0) == 0;
	// The frame generation config (config/<mode>.json): the common switches, then the mode's.
	// Souls ligero / equilibrado / PC low profile: AMD x2 whatever frame_generation says, the game flipped at 30 / 45 / 30.
	// (10-23) No DLSS on a graphics card that is not NVIDIA (the launcher does not offer it).
	const bool  fixed_fg = FixedFg(s);
	std::string fg_id    = fixed_fg ? std::string("amd-x2") : s.framegen; // (11-14) ligero + is 40x2 now
	if (!pc.nvidia && fg_id.rfind("dlss", 0) == 0) {
		fg_id = "sin-fg";
		plan.notes.emplace_back("DLSS frame generation needs NVIDIA: without frame generation");
	}
	const auto* fg = FindFg(fg_id);
	for (const auto& p: Tables::kBaseEnv) env.Set(p.key, p.value);
	for (int i = 0; i < fg->env_count && fg->env[i].key != nullptr; i++) env.Set(fg->env[i].key, fg->env[i].value);
	// (modo-60) 60 FPS clasico (frame_generation=clasico-60): sin frame generation, el juego a 60 clavados sobre vblanks de
	// 60 Hz atados al refresco del monitor (2:1 a 120 Hz, 4:1 a 240; con G-Sync cada fotograma al acabar, como mucho uno
	// cada 16,67 ms), VSync, el mismo bufer en pantalla que en la consola (KYTY_DISPLAYED_WAIT) y el mando leido por
	// numero de fotograma (KYTY_PAD_LATE_MS) como en los modos fijos 30x2 / 40x2 / 45x2. Un Modo Souls de FG fija manda.
	const bool clasico60 = !fixed_fg && std::strcmp(fg->id, "clasico-60") == 0;
	// (menu-22) Los fotogramas reales fijos: los del Modo Souls, o el mismo ritmo elegido en Frame generation (0: sin fijar).
	const int  ritmo_fijo = FgFijaRitmo(s);
	const bool with_fg  = std::strcmp(fg->id, "sin-fg") != 0 && !clasico60;
	const bool amd_fg   = std::strncmp(fg->id, "amd", 3) == 0;
	const bool dlss_fg  = std::strncmp(fg->id, "dlss", 4) == 0;
	// (10-22) Unlocked always (the launcher has no box any more), but in the fixed Souls modes.
	const bool unlocked = ritmo_fijo == 0 && !clasico60; // (modo-60) a 60, no desbloqueado
	const bool low_ram  = LowRam(s, pc);

	// Super resolution. (10-23) DLSS upscaling with AMD frame generation works: allowed, in the Souls modes too.
	const ResMode* res      = FindRes(s.res);
	if (!pc.nvidia && std::strcmp(res->upscaler, "dlss") == 0) {
		// (DLSS needs NVIDIA: FSR at the same quality.)
		std::string other = std::string("fsr-") + (std::strcmp(res->id, "dlss-dlaa") == 0 ? "aa" : res->id + 5);
		if (other == "fsr-urendimiento") other = "fsr-rendimiento"; // (FSR 3.1 has no Ultra rendimiento)
		res = FindRes(other);
		if (std::strcmp(res->id, other.c_str()) != 0) res = FindRes("fsr-calidad");
		plan.notes.emplace_back(std::string("DLSS needs NVIDIA: ") + res->label);
	}
	std::string upscaler = res->upscaler;
	double      ratio    = upscaler.empty() ? 0.0 : res->value;
	// (10-27) DLSS in Souls ligero / PC low profile: DLSS outputs 4K inside and only takes 2160 / an exact ratio (1440, 1256,
	// 1080, 720): any DLSS quality there renders at 720 (DLAA at 1080 stays).
	if (upscaler == "dlss" && pc.nvidia && (s.souls_mode == "ligero" || s.souls_mode == "ligero-plus" || s.souls_mode == "low")) {
		const int out_h = OutputHeight(s, pc); // (12-10 f) con el tope del modo (1080): nunca por encima
		if (!(out_h == 1080 && ratio == 1.0)) ratio = std::round(out_h / 720.0 * 10000.0) / 10000.0;
	}
	// (ds-pc-port12, the emulator launcher's Resolve-Res of res-1029) The chosen resolution is the game's output, the upscaler's
	// and the swapchain's; the 3D = output / the upscaler's ratio. DLSS takes the 3D between half the output and the output, or
	// exactly a third (ultra performance), at least 360 lines (720 at 4K): else the nearest valid one below.
	// (modo-grafico 4k, 09/12) Con modo grafico el frame del juego tras su reescalador es 3840x2160 como en la PS5
	// (Rendimiento 1440p -> 4K) sea cual sea la pantalla; la pantalla (screen_h) es la resolucion elegida y el presentador
	// escala ese 4K a ella (downsampling en 1440p). Sin modo: como antes, el frame del juego a la salida elegida.
	const int screen_h  = OutputHeight(s, pc);
	// (modo-grafico final, 09/12) La salida del reescalador es la pantalla elegida (4K por DSR); 3D = modo / ratio.
	// (modo-grafico base, 10/12) Salida del reescalador = la base del modo (2160/1440/1080/720); el presentador la escala a la pantalla. Calidad con pantalla 1440
	// sube a 3840x2160 y el presentador lo baja a la pantalla (DSR interno).
	// (12-10 f) Modo Souls: nunca la 3D fija de un modo grafico (salida = la pantalla elegida, 1080 por defecto).
	// (12-17) Solo un modo con 3D fija (Extremo/Calidad/Ultra/Rendimiento) fija la salida; Personalizado = la resolucion elegida.
	const int res_out_h = demons && s.render3d > 0 && Ps5Fixed3D(s.ps5_mode) > 0 && !SoulsOwnResolution(s.souls_mode) ? std::min(2160, s.render3d) : screen_h;
	if (upscaler == "dlss" && pc.nvidia && ratio > 0) {
		const double asked = ratio;
		ratio              = LauncherRatio(upscaler, ratio, res_out_h, true);
		if (ratio != asked)
			plan.notes.emplace_back("DLSS: the 3D at " + std::to_string(LauncherRenderHeight(upscaler, asked, res_out_h, true)) + " lines");
	}
	if (std::strcmp(res->id, "fsr-900") == 0 && pc.screen_h > 0) ratio = std::max(1.0, std::round(pc.screen_h / 900.0 * 10000.0) / 10000.0);
	// (modo-grafico 3d) Con un modo grafico la 3D es la del modo, no la de la calidad del reescalador: el reescalador del
	// jugador sube de ella a la salida (3D = salida: hace de AA nativo). Por encima de la salida, la salida (ningun
	// reescalador acepta una entrada mayor que su salida; los recursos del juego llegan a 3840x2160).
	bool      fixed_limited = false;
	const int fixed_3d      = SoulsOwnResolution(s.souls_mode) ? 0 : Fixed3DAt(s, res_out_h, &fixed_limited);
	if (fixed_3d > 0) {
		// (modo-grafico final, 09/12) 3D = altura del modo / ratio de la calidad (DLAA/nativo: la del modo); la salida es la
		// pantalla elegida. DLSS: la altura valida mas cercana (LauncherRatio), logueado si cambia.
		if (!upscaler.empty() && ratio > 0) {
			const double want3d = std::max(360.0, fixed_3d / std::max(1.0, res->value));
			const double asked  = std::round(res_out_h / want3d * 10000.0) / 10000.0;
			ratio               = LauncherRatio(upscaler, std::max(1.0, asked), res_out_h, pc.nvidia);
			if (ratio != std::max(1.0, asked))
				std::printf("[modo-ps5] lanzador: 3D %.0f fuera del rango de %s a salida %d -> la mas cercana que admite: %ld\n", want3d, upscaler.c_str(), res_out_h,
				            Ds3d(res_out_h, ratio));
		}
		const int r3 = upscaler.empty() || ratio <= 0 ? fixed_3d : static_cast<int>(Ds3d(res_out_h, ratio));
		// (cine-auto, 20/12) Lo que sale de verdad: la base del modo es la SALIDA; la 3D es la del reescalador (antes decia
		// "3D fija 2160 de 2160" con DLSS Calidad, cuando la 3D era 1440: log 20261220-224253-683).
		plan.notes.emplace_back("modo grafico " + s.ps5_mode + ": salida " + std::to_string(res_out_h) +
		                        (fixed_limited ? " (base del modo por encima de 4K: 2160)" : std::string()) + ", 3D " + std::to_string(r3) +
		                        (upscaler.empty() ? " (TAA del juego)" : " (reescalador " + upscaler + ", " + res->id + ")"));
		std::printf("[modo-ps5] lanzador: modo %s (%s), salida %d, calidad %s ratio %.4g -> 3D %d (pantalla %d, resolucion=%s%s)\n", s.ps5_mode.c_str(),
		            fixed_3d >= 2160 ? "4K" : (std::to_string(fixed_3d) + "p").c_str(), res_out_h, res->id, ratio, r3, screen_h, s.fullscreen ? s.resolution.c_str() : "ventana", fixed_limited ? ", base por encima de 4K: 2160" : "");
		const auto w16 = [](int h) { return static_cast<int>(std::lround(h * 16.0 / 9.0 / 2.0)) * 2; };
		std::printf("[modo-ps5] 3D %dx%d -> reescalador %s -> %dx%d (salida) -> pantalla %dx%d\n", w16(r3), r3,
		            upscaler.empty() ? "TAA del juego" : (upscaler + (r3 >= res_out_h ? " (DLAA/AA nativo)" : "")).c_str(), w16(res_out_h), res_out_h,
		            w16(screen_h), screen_h);
		std::fflush(stdout);
	}

	// Launcher-souls.ps1 Start-Game's -Set switches, in its order.
	EnvList sets;
	if (low_ram) sets.emplace_back("KYTY_LOWRAM", "1"); // (10-24) the emulator's 16 GB limits
	if (s.simulate_ram16) sets.emplace_back("KYTY_SIMULATE_RAM_MB", "16384");
	// (11-11) Souls ligero +: the pad read 4 ms later than ligero's (39 ms before its 30 fps flip slot, the game's ~7 ms
	// of CPU plus margin): about 4 ms less input latency.
	if (ritmo_fijo != 0)
		sets.emplace_back("KYTY_PAD_LATE_MS", ritmo_fijo == 45 ? "29" : ritmo_fijo == 40 ? "33" : "43"); // (11-12) ligero 30x2 (43); (11-14) ligero + 40x2 (33) // (10-25) Anti-Lag+
	// (modo-60) 25 ms: el periodo (16,67) + 8,3 de CPU del juego, el margen de 40x2 (33 = 25 + 8); anti-lag.cpp lo usa con
	// un tope de 16,67 solo con KYTY_MODO60. KYTY_MODO60 vacio fuera de este modo (nada cambia).
	else if (clasico60)
		sets.emplace_back("KYTY_PAD_LATE_MS", "25");
	sets.emplace_back("KYTY_MODO60", clasico60 ? "1" : "");
	if (clasico60) {
		plan.notes.emplace_back("60 FPS clasico: 60 fps fijos, vblank 60 Hz con VSync (o G-Sync), sin frame generation");
		// (a 144 / 165 Hz sin G-Sync ningun ritmo de 60 cae en refrescos enteros: 2 y 3 refrescos alternos)
		if (const int hz = pc.refresh_hz; !s.gsync && hz > 0 && std::abs(hz - 60 * std::max(1, (hz + 30) / 60)) > 1)
			plan.notes.emplace_back("60 FPS clasico: el monitor va a " + std::to_string(hz) +
			                        " Hz (no multiplo de 60) y G-Sync esta apagado: 60 no puede ir clavado en pantalla; activa G-Sync o pon el monitor a 60/120/240 Hz");
	}
	// (des-particles-fg) Souls ligero (30x2) and ligero + (30x3) only: the particle layer's motion vectors for AMD frame
	// generation (particle-mv.cpp): fire, sparks, rain, mist and spells interpolated instead of shown at the real 30.
	// (11-11) Off by default until verified in game (the first build lost the device): KYTY_FG_PARTICLE_MV=1 by hand.
	// if (fixed_fg && (s.souls_mode == "ligero" || s.souls_mode == "ligero-plus")) sets.emplace_back("KYTY_FG_PARTICLE_MV", "1");
	// (10-26) The RAM flush is gone (hitches): none of it, and out of the config too.
	// (11-21) KYTY_STAGING_RING_MB no longer cleared here: it wiped the 128 MiB ring of PCs of 20 GB or less set below
	// (the 16 GB logs showed 768 MiB).
	for (const char* k: {"KYTY_MEMCUT", "KYTY_REBAR_STAGING", "KYTY_RAM_TARGET_MB", "KYTY_RAM_FLUSH_SECONDS",
	                     "KYTY_RAM_FLUSH_MB", "KYTY_RAM_FLUSH_LEVEL"})
		sets.emplace_back(k, "");
	if (s.safe_gpu) sets.emplace_back("KYTY_COMPUTE_CHAIN", "0");
	// (perfopts-1107) Opciones de rendimiento: only set when chosen (off leaves the environment as it was).
	// (11-22) Always on (the user's tests: "Menos trabajo por cada dibujo"); no box any more, an old settings.ini value is ignored.
	sets.emplace_back("KYTY_PM4_REGFILE", "1");
	// (11-21) Once kept off on PCs of 20 GB or less (a 16 GB run at 0.5 GB free ended in a Windows bug check, 0x1A of
	// 11-14); every PC again since: that reboot was the memory (native memory now on).
	// (11-22) Always on (the user's tests: "Enviar texturas con dos hilos"); no box any more, an old settings.ini value is ignored.
	sets.emplace_back("KYTY_UPLOAD_LANES", "2"); // (11-21) every PC again: the reboot was the memory (native memory now on)
	if (s.perf_upload_help) sets.emplace_back("KYTY_UPLOAD_HELP", "2");
	if (s.perf_spin_gate) sets.emplace_back("KYTY_SPIN_GATE", "1");
	// (11-22) Always on: the user's tests (copias anticipadas + agrupadas) gave smoother gameplay; the old boxes no longer turn them off.
	sets.emplace_back("KYTY_EAGER_FEEDBACK", "1");
	sets.emplace_back("KYTY_FEEDBACK_BATCH", "1");
	if (s.perf_lane_wide) sets.emplace_back("KYTY_LANE_LOCAL_WIDE", "1");
	// Anti-Lag (10-24): with the AMD frame generation, AMD's Anti-Lag 2 on an AMD card (default) or ours (2 frames queued, Ultra 1);
	// the fixed Souls modes always ours in Ultra. With NVIDIA's frame generation, Reflex (default) or ours with Reflex off.
	std::string al = s.antilag_mode.empty() || s.antilag_mode == "auto" ? (pc.amd ? "amd2" : "normal") : s.antilag_mode;
	if (ritmo_fijo != 0) al = "ultra";
	const bool amd_al = pc.amd && amd_fg && al == "amd2" && ritmo_fijo == 0;
	const bool own_al = (al == "normal" || al == "ultra") && amd_fg;
	const bool dg_own = dlss_fg && (s.antilag_dlssg == "normal" || s.antilag_dlssg == "ultra");
	if (dg_own) {
		sets.emplace_back("KYTY_DLSSG_REFLEX", "off");
		sets.emplace_back("KYTY_LOWLAT", "1");
		sets.emplace_back("KYTY_LOWLAT_QUEUE", s.antilag_dlssg == "ultra" ? "1" : "2");
	}
	// (Traído de kytyps5, GPL-2) Reflex propio: NVIDIA sin DLSS-G (con DLSS el propio no se activa: anti-lag.cpp).
	if (pc.nvidia && !dlss_fg && s.framegen.rfind("amd", 0) != 0 && (s.reflex == "on" || s.reflex == "boost")) // (17/12) con la FG de AMD manda su Anti-Lag
		sets.emplace_back("KYTY_REFLEX", s.reflex);
	if (own_al) {
		sets.emplace_back("KYTY_LOWLAT", "1");
		sets.emplace_back("KYTY_LOWLAT_QUEUE", al == "ultra" ? "1" : "2");
	}
	// (10-26) GTAO and the screen-space RT (Luz RT, volumetric, RT reflections, RT sun, RT particles) are gone: never passed.
	// Bordes sombras: the game's shadow maps filtered (KYTY_SHADOW_FILTER).
	if (const auto level = ShadowFilterLevel(s); !level.empty()) sets.emplace_back("KYTY_SHADOW_FILTER", level);
	// (10-27b) Ray tracing (hardware), the s25 launcher: only Reflejos, Sombras sol and Luces antorcha/lamparas (No / Si);
	// no hardware volumetric, metal or AO.
	{
		Env hw;
		if (s.rt_reflections) {
			hw.Set("KYTY_HWRT_REFL", "1");
			hw.Set("KYTY_HWRT_REFL_MATERIAL", "1");
		}
		if (s.rt_sun) hw.Set("KYTY_HWRT_SHADOW", "2");
		// (ds-pc-port10) No hardware RT Antorchas in the port (KYTY_HWRT_LIGHTS / _PARTICLES never passed).
		// (10-28, ds-rt1026-restore) Hardware RT only as experimental (rt_experimental): the engine needs KYTY_RT_HW_EXPERIMENTAL=1.
		if (!hw.list.empty() && s.rt_hw_exp) {
			sets.emplace_back("KYTY_RT_HW_EXPERIMENTAL", "1");
			sets.emplace_back("KYTY_HWRT", "1");
			sets.insert(sets.end(), hw.list.begin(), hw.list.end());
		}
	}
	// (10-28, the c3e58bd5 screen-space RT set) Luz RT (SSGI: run-windows -Ssgi 1-3; Extremo = Ultra with more bounce and
	// contact shading) and Reflejos RT (KYTY_RT_REFLECTIONS 1-5; Ultra and up with more presence).
	if (!s.pure_game && s.rt_ssgi != "0" && !s.rt_ssgi.empty()) {
		sets.emplace_back("KYTY_SSGI", std::to_string(std::min(std::atoi(s.rt_ssgi.c_str()), 3)));
		if (s.rt_ssgi == "4") {
			sets.emplace_back("KYTY_SSGI_INTENSITY", "1.6");
			sets.emplace_back("KYTY_SSGI_AO", "0.4");
		}
	}
	if (!s.pure_game && s.rt_ss_refl != "0" && !s.rt_ss_refl.empty()) {
		// (refl-hybrid-1028, Launcher-souls.ps1) Hibrido (6) = Alto (level 3) + the hardware fill (set after the torch below).
		sets.emplace_back("KYTY_RT_REFLECTIONS", s.rt_ss_refl == "6" ? "3" : s.rt_ss_refl);
		if (const int lv = std::atoi(s.rt_ss_refl.c_str()); lv >= 4 && lv <= 5) {
			sets.emplace_back("KYTY_RT_REFLECTIONS_MIN", "0.55");
			sets.emplace_back("KYTY_RT_REFLECTIONS_GUIDE_STRENGTH", "1.3");
		}
		// (refl-sharp-1031) empty (unset) at the defaults: exactly the previous behaviour
		sets.emplace_back("KYTY_RT_REFLECTIONS_SHARP", s.rt_refl_sharp == "0" ? "" : s.rt_refl_sharp);
		sets.emplace_back("KYTY_RT_REFLECTIONS_WATER_WAVES", s.rt_refl_waves == "0" ? "" : s.rt_refl_waves);
	} else {
		sets.emplace_back("KYTY_RT_REFLECTIONS", "");
		sets.emplace_back("KYTY_RT_REFLECTIONS_SHARP", "");
		sets.emplace_back("KYTY_RT_REFLECTIONS_WATER_WAVES", "");
	}
	// (pt1) Path tracing: BB_PATHTRACING=1 + its preset; No (or Juego original): both empty, nothing of it runs.
	{
		static const char* quality[] = {"", "low", "medium", "high", "ultra"};
		const int          level     = s.pure_game ? 0 : std::clamp(std::atoi(s.path_tracing.c_str()), 0, 4);
		sets.emplace_back("BB_PATHTRACING", level > 0 ? "1" : "");
		sets.emplace_back("BB_PATHTRACING_QUALITY", quality[level]);
	}
	sets.emplace_back("KYTY_DLSSG_PRESET", "C");
	sets.emplace_back("KYTY_FG_PACING", "0");        // (10-21) the emulator's frame pacing (stuck at 20 FPS) off
	// (cine60) 60 FPS always: every graphics mode at the 59.94 fps step and flip rate 0 (loader/demonsSoulsRenderSize.cpp
	// InstallSixtyStep), so the game's Cinematic mode no longer sets sceVideoOutSetFlipRate(1) and its cutscene sequencer
	// advances 1/59.94 a frame at 60 flips (correct speed, as the performance mode already did) instead of 1/30 held to
	// 30 by KYTY_CINEMATIC_FLIP_RATE. The performance mode's entries are unchanged (59.94, flip 0). That floor stays as
	// the safety net if the patch finds no known build. KYTY_CINE_LIMIT=1 in the environment: as before (the game's step).
	{
		static const bool cine_limit = [] {
			const char* v = std::getenv("KYTY_CINE_LIMIT");
			return v != nullptr && std::strcmp(v, "1") == 0;
		}();
		sets.emplace_back("KYTY_DS_SIXTY_STEP", cine_limit ? "0" : "1");
		plan.notes.emplace_back(cine_limit ? "cine60: off (KYTY_CINE_LIMIT=1): the game's cutscene step, Cinematic mode cutscenes at 30"
		                                   : "cine60: on: cutscenes and loading at 60 in every graphics mode (KYTY_CINE_LIMIT=1: as before)");
	}
	sets.emplace_back("KYTY_DS_VARIABLE_STEP", "1"); // (10-21) physics at each frame's real time
	// Upscaler sharpness: (10-24) ligero 75 %, (10-24) PC low profile 100 %.
	std::string sharp = s.sharpness == "auto" ? std::string() : s.sharpness;
	if (s.souls_mode == "low") sharp = "1";
	else if (s.souls_mode == "ligero" || s.souls_mode == "ligero-plus") sharp = "0.75";
	if (!sharp.empty()) sets.emplace_back("KYTY_UPSCALE_SHARPNESS", sharp);
	// Traido de todojuegos67-bot/kytyps5 (GPL-2). In the fork KYTY_UPSCALE_SHARPNESS is FSR 4's only: DLSS reads
	// KYTY_DLSS_SHARPNESS (renderSuperResolution.cpp, RCAS) and FSR 3.1 KYTY_FSR_SHARPNESS (fsr-native.cpp, frame-gen.cpp),
	// so "Nitidez" did nothing with them. The same amount (0..1) to both, as our fork's SharpenAmount did for every one.
	if (false && !sharp.empty()) { // (17/12, el usuario: letras con halo) como su fork: la nitidez solo a FSR 4 (KYTY_UPSCALE_SHARPNESS)
		sets.emplace_back("KYTY_DLSS_SHARPNESS", sharp);
		sets.emplace_back("KYTY_FSR_SHARPNESS", sharp);
	}
	if (ritmo_fijo != 0) sets.emplace_back("KYTY_FLIP_FPS", std::to_string(ritmo_fijo)); // (11-12) ligero 30x2; (11-14) ligero + 40x2
	if (unlocked && with_fg) sets.emplace_back("KYTY_FRAMEGEN_BASE", "0");
	if (s.af16) sets.emplace_back("KYTY_FORCE_AF", "16");
	if (s.texture_sharpness == "2") {
		// (10-25) Extra nitidas: log2(render / output) - 1 with an upscaler (NVIDIA's DLSS guide), -0.5 without; at least -2.
		const double lb = std::max(-2.0, ratio > 1.0 ? -std::log2(ratio) - 1.0 : -0.5);
		char         text[32];
		std::snprintf(text, sizeof(text), "%.3f", lb);
		sets.emplace_back("KYTY_TEXTURE_LOD_BIAS", text);
	} else if (s.texture_sharpness == "1") {
		sets.emplace_back("KYTY_TEXTURE_LOD_BIAS", "auto"); // (10-23) per texture: not the fog
	}
	// (fork) The texture bias is the old fork's alone (KYTY_TEXTURE_LOD_BIAS above, per image: not the fog, -0.5 without an
	// upscaler, none with "normales"): DevList's upscaler bias (demonsSoulsRenderSize SetLodBias, the materials' samplers)
	// off, so it is never applied twice and every texturas_nitidas value gives exactly the old fork's samplers.
	sets.emplace_back("KYTY_UPSCALE_LOD_BIAS", "0");
	sets.emplace_back("KYTY_DLSSG_PACE", "grid"); // (10-22 e) reflexfree waited once per shown frame: 14 real
	sets.emplace_back("KYTY_FAULT_STATS", "1");
	sets.emplace_back("KYTY_ALIAS_STATS", "0"); // (10-23) the alias walk of every mapping: hitches on area changes
	if (std::strcmp(fg->id, "amd-x4") == 0) sets.emplace_back("KYTY_VRR_CAP_FPS", "auto"); // (10-29, the launcher) the VRR cap from the monitor
	if (std::strstr(fg->config, "dyn") != nullptr) sets.emplace_back("KYTY_DYN_QUALITY", "0.95"); // (10-22 g) fill the monitor
	if (s.metrics == "1" || s.metrics == "2") sets.emplace_back("KYTY_LATENCY", "1");
	sets.emplace_back("KYTY_DEPTH_ARRAY_LOG", "1");
	sets.emplace_back("KYTY_LOWLAT_PACE_BEFORE_INPUT", "0");
	sets.emplace_back("KYTY_FLIP_QUEUE_LIMIT", "0");
	sets.emplace_back("KYTY_PHASE_PACE", "0");
	if (ritmo_fijo != 0 || clasico60) sets.emplace_back("KYTY_DISPLAYED_WAIT", "1"); // (10-25) one frame queued as on the console: 30 / 45 only; (modo-60) and 60
	// Luz volumetrica (Bajo / Medio / Alto): KYTY_GODRAYS, its sun from the screen-space RT shadow at strength 0 (draws no
	// shadow). KYTY_RT_SUN=0 (vol25): without the cascade mode the volumetric gets the sun every frame (no fog popping).
	// (The engine has no sun-fix yet: Luz volumetrica and Sombras sol stay exclusive, the menu turns the other off.)
	// (10-28, ds-shadow-1028) Sombras RT (screen-space, cshadow.comp; never hardware RT): level 1 / 2 / 3 at strength 0.35 /
	// 0.5 / 0.7, without the cascade mode or the TLAS. With Luz volumetrica and no Sombras RT the pass runs at strength 0.
	// (ds-pc-port9) Path tracing (KYTY_AO + KYTY_AO_HW) and Sombras RT are retired (they looked bad): always off.
	const bool ao_on = false;
	sets.emplace_back("KYTY_AO", "0"); // (ao-1028)
	// (ds-ptao-1029, the launcher's "Path tracing") the hardware scene (TLAS) for the AO's rays; without hardware RT the
	// screen-space AO stays. The other hardware passes off without rt_experimental.
	if (ao_on) {
		sets.emplace_back("KYTY_AO_HW", "1");
		sets.emplace_back("KYTY_RT_HW_EXPERIMENTAL", "1");
		sets.emplace_back("KYTY_HWRT", "1");
		if (!s.rt_hw_exp)
			for (const char* k: {"KYTY_HWRT_REFL", "KYTY_HWRT_SHADOW", "KYTY_HWRT_LIGHTS", "KYTY_HWRT_PARTICLES", "KYTY_HWRT_GI", "KYTY_HWRT_AO",
			                     "KYTY_HWRT_CONTACT", "KYTY_HWRT_SOFTSUN", "KYTY_HWRT_WATER", "KYTY_HWRT_VOLSHADOW", "KYTY_RT_SUN"})
				sets.emplace_back(k, "0");
	}
	const bool godrays = !s.pure_game && (s.godrays == "1" || s.godrays == "2" || s.godrays == "3" || s.godrays == "4"); // (rtx1: 4 Ultra)
	const bool shadows = false; // (ds-pc-port9) Sombras RT retired
	if (godrays) sets.emplace_back("KYTY_GODRAYS", s.godrays);
	// (rtq2 b) Reflejos RT nuevos (rt-nuevo.cpp): the KYTY_HWRT scene (no visual change by itself) + KYTY_RTN. Compilacion 1:
	// 1 on (compilacion 2: composited by the game in its IBL), 2 the same + the debug overlay.
	if (!s.pure_game && (s.rt_nuevo == "1" || s.rt_nuevo == "2")) {
		sets.emplace_back("KYTY_RT_HW_EXPERIMENTAL", "1");
		sets.emplace_back("KYTY_HWRT", "1");
		sets.emplace_back("KYTY_RTN", s.rt_nuevo);
		if (!s.rt_hw_exp) // (the other hardware passes stay off, as with Reflejos RT Hibrido)
			for (const char* k: {"KYTY_HWRT_REFL", "KYTY_HWRT_SHADOW", "KYTY_HWRT_LIGHTS", "KYTY_HWRT_PARTICLES", "KYTY_HWRT_GI", "KYTY_HWRT_AO",
			                     "KYTY_HWRT_CONTACT", "KYTY_HWRT_SOFTSUN", "KYTY_HWRT_WATER", "KYTY_HWRT_VOLSHADOW", "KYTY_RT_SUN"})
				sets.emplace_back(k, "0");
	}
	const bool motes = !s.pure_game && (s.motes == "1" || s.motes == "2" || s.motes == "3"); // (motes-1031)
	sets.emplace_back("KYTY_MOTES", motes ? s.motes : "");
	if (shadows) {
		static const char* strength[] = {"0", "0.35", "0.5", "0.7"};
		sets.emplace_back("KYTY_RT_SHADOWS", s.rt_shadows);
		sets.emplace_back("KYTY_RT_SHADOWS_STRENGTH", strength[std::atoi(s.rt_shadows.c_str())]);
		sets.emplace_back("KYTY_RT_SUN", "0");
		sets.emplace_back("KYTY_HWRT_SHADOW", "0");
	} else if (godrays || motes) { // (motes-1031: the motes' light needs the sun too)
		sets.emplace_back("KYTY_RT_SHADOWS", "1");
		sets.emplace_back("KYTY_RT_SHADOWS_STRENGTH", "0");
		sets.emplace_back("KYTY_RT_SUN", "0");
	} else {
		sets.emplace_back("KYTY_RT_SHADOWS", "");
		sets.emplace_back("KYTY_RT_SHADOWS_STRENGTH", "");
	}
	// (ds-pc-port10) Luz de antorchas RT (screen-space and its Hibrido) and the torch lens flare are gone from the port:
	// always off.
	sets.emplace_back("KYTY_TORCH", "0");
	sets.emplace_back("KYTY_TORCH_HW", "0");
	sets.emplace_back("KYTY_TORCH_FLARE", "0");
	// (refl-hybrid-1028) Reflejos RT Hibrido: the hardware scene (TLAS) only to fill where the screen-space ray misses (the
	// other hardware passes off without rt_experimental), as the launcher.
	if (!s.pure_game && s.rt_ss_refl == "6") {
		sets.emplace_back("KYTY_RT_REFLECTIONS_HYBRID", "1");
		sets.emplace_back("KYTY_RT_HW_EXPERIMENTAL", "1");
		sets.emplace_back("KYTY_HWRT", "1");
		if (!s.rt_hw_exp)
			for (const char* k: {"KYTY_HWRT_REFL", "KYTY_HWRT_SHADOW", "KYTY_HWRT_LIGHTS", "KYTY_HWRT_PARTICLES", "KYTY_HWRT_GI", "KYTY_HWRT_AO",
			                     "KYTY_HWRT_CONTACT", "KYTY_HWRT_SOFTSUN", "KYTY_HWRT_WATER", "KYTY_HWRT_VOLSHADOW", "KYTY_RT_SUN"})
				sets.emplace_back(k, "0");
	}
	// (ds-particles-1029) Humo y particulas: No / Suave / Antorchas (KYTY_SMOKE 0-2).
	sets.emplace_back("KYTY_SMOKE", !s.pure_game && s.smoke != "0" ? "1" : "0");
	// (ds-all-1029) The torch passes skip their work while no light is tracked (the detection keeps running).
	sets.emplace_back("KYTY_TORCH_IDLE", "1");
	// The emulator's distance depth of field (ds-dof-1029) is not in the port: always off.
	sets.emplace_back("KYTY_DOF", "0");
	// (ds-pc-port10, ds-foveated-1029's launcher) DLSS 5: NVIDIA's Neural Rendering after the upscaler on the foveated grid,
	// full resolution in the centre and less towards the edges (KYTY_FOV_EDGE 0.75 / 0.5 / 0.35); No: off. The file:
	// signed by NVIDIA only, or any (KYTY_DLSS_NR_UNSIGNED=1). NVIDIA only; without the user's nvngx_dlssnr.dll the
	// engine logs it and the picture stays the upscaler's.
	{
		static const char* edge[] = {"0.5", "0.75", "0.5", "0.35"};
		const int          level  = pc.nvidia ? std::clamp(std::atoi(s.dlss5.c_str()), 0, 3) : 0;
		if (level > 0) {
			sets.emplace_back("KYTY_FOVEATED", "1");
			sets.emplace_back("KYTY_DLSS_NR_PRESR", "0");
			sets.emplace_back("KYTY_FOV_EDGE", edge[level]);
			sets.emplace_back("KYTY_DLSS_NR_UNSIGNED", s.dlss5_unsigned ? "1" : "0");
			// (ds-pc-port40) Suave / Medio / Fuerte used to change only the foveated grid's edge density (GPU time): the
			// model's look stayed the same at every level and "alta" was the default 1. Now the level is the model's own
			// DLSSNR.Intensity and Intensidad the share of its edit applied (above 1: amplified), so each step is visible.
			static const char* intensity[] = {"1", "0.75", "1.1", "1.5"}; // (port40, as the user saw Intensidad media)
			sets.emplace_back("KYTY_DLSS_NR", "1");
			// (ds-pc-port43) Intensidad alta: the glitches (odd colours) only there. The model's own intensity at most 1 and the
			// edit share a little above media's (1.15): a bit stronger than media, no extrapolated colours. Baja / media as in
			// port42 (media looked right to the user).
			const bool alta = s.dlss5_strength != "baja" && s.dlss5_strength != "media";
			sets.emplace_back("KYTY_DLSS_NR_INTENSITY", alta && std::atof(intensity[level]) > 1.0 ? "1" : intensity[level]);
			// (ds-pc-port43) The share of the model's edit: baja 0.5, media 1 (as port42), alta 1.15 (was 1.5).
			sets.emplace_back("KYTY_DLSS_NR_STRENGTH", s.dlss5_strength == "baja" ? "0.5" : s.dlss5_strength == "media" ? "1" : "1.15");
		} else {
			sets.emplace_back("KYTY_FOVEATED", "0");
			sets.emplace_back("KYTY_DLSS_NR", "0");
			sets.emplace_back("KYTY_DLSS_NR_PRESR", "0");
		}
	}
	// Its vblank: 840 Hz with DLSS frame generation, 900 with AMD dynamic (10-29, the launcher: 60 and 75 fit, 56 does
	// not, so the game is not held at 56 with AMD x4), 360 with the other frame generation, 960 unlocked without, else 60.
	const bool vb900  = std::strcmp(fg->id, "amd-dinamico") == 0;
	const int  vblank = with_fg ? (dlss_fg ? 840 : vb900 ? 900 : 360) : (unlocked ? 960 : 60);
	plan.vblank       = vblank;
	const std::string& quality = s.quality;
	const std::string& texture = s.texture_reduce;

	// run-windows.ps1, in its order.
	if (env.Get("KYTY_RENDER_CPUS").empty() && env.Has("KYTY_RECORDING_CPUS")) env.Set("KYTY_RENDER_CPUS", env.Get("KYTY_RECORDING_CPUS"));
	if (env.Get("KYTY_ASYNC_UPLOAD") == "1") env.Set("KYTY_ASYNC_UPLOAD", "2");
	// (11-11) Always set: "" clears a KYTY_SKIP_INTRO=1 inherited from an earlier run (the restart after an update or the DLSS
	// fresh process kept it, so "Saltar intro" off still skipped).
	env.Set("KYTY_SKIP_INTRO", s.skip_intro ? "1" : "");
	env.Set("KYTY_SKIP_LOGOS", s.skip_intro ? "1" : ""); // (fork) the same option: the game's own skip of its start-up logos
	env.Set("KYTY_BUTTON_ICONS", s.button_icons); // (iconos-xbox) local/iconos-botones.h
	env.Default("KYTY_BUFFER_RECLAIM", "1");
	env.Default("KYTY_DRAW_PACKETS", "1");
	env.Default("KYTY_PARTIAL_IMAGE_DIRTY", "1");
	env.Default("KYTY_PARTIAL_ROW_BANDS", "1");
	env.Default("KYTY_ASYNC_XPR_PIPELINES", "1");
	env.Default("KYTY_NATIVE_XPR_RELOCATE", "1");
	env.Default("KYTY_NATIVE_XPR_STORE_BUDGET", "256");
	env.Default("KYTY_NATIVE_XPR_KEEP_FRAMES", "600");
	env.Default("KYTY_NATIVE_XPR_INSTANCES", "1");
	if (demons) env.Default("KYTY_GAME_CONVARS", "doIndexBufferCulling=false");
	// (11-13) Native-PC memory budget, set in the game's own engine at boot (no memory moved while playing): the
	// texture streaming pool (texturePoolSizeMiBs, "Streaming Pool Total Size MiBs") defaults to 8192 MiB of the
	// PS5's unified memory; on PC the textures live in video memory, so 4096 MiB of guest RAM is the budget.
	// (11-13) texturePoolSizeMiBs left at the game default (the user: textures for the graphics are not touched).
	// (11-13) With a 4 GB texture pool the game needs less than the PS5's 12 GiB allocator budget: the guest store is
	// 12288 MiB (was 13824), so the block the engine maps above 12 GiB and keeps for good (~1.1 GB) no longer exists.
	// Set once at boot; nothing is moved while playing.
	// (11-13) KYTY_GUEST_STORE_MB=12288 removed: later direct allocations (104 MiB, 2 MiB) no longer fit and textures
	// went black at times. The store stays at the PS5 size.
	// Guest memory committed only where the game maps it (at map time, not moved later): not all 13.8 GB at boot.
	// (11-13) KYTY_GUEST_LAZY_COMMIT=1 (off by default) replaces it with the emulator's lazy commit (each 64 KiB committed
	// at its first touch, never decommitted or moved).
	env.Default("KYTY_BACKING_ON_DEMAND", "1");
	// (menu-nativo-defecto, 30/11 el usuario lo probo) el menu de opciones del juego con los ajustes del port, encendido por
	// defecto; extra=KYTY_MENU_NATIVO=0 lo apaga.
	if (demons) env.Default("KYTY_MENU_NATIVO", "1");
	// (sombras-nativas, 07/12) Sombras del sol en nativo ENCENDIDAS por defecto: probadas por el usuario (logs
	// 20261207-071255-462 y 072305-364: las 4 cascadas validadas y sustituyendo, rechazadas 0, sin fallos vistos; control
	// 1 de cada 16-128 que devuelve la cascada al emulador ante cualquier diferencia). KYTY_RN_SOMBRAS=0 las apaga.
	// (07/12 20:12) APAGADAS por defecto otra vez: desde que se encendieron (07:26) los picos se multiplicaron (logs 073919-713
	// 16 % de ventanas con picos -> 103201-776 76 %, 194541-324 >100 %). KYTY_SOMBRAS_NATIVAS=1 vuelve a poner este bloque.
	// (08/12) ENCENDIDAS por defecto otra vez (KYTY_SOMBRAS_NATIVAS=0 las apaga). Los logs no muestran una espera propia
	// de las sombras: en 194541-324 [rn-envio] ESPERAS todas 0.000 ms/fot (lista sin cerrar, WAIT_REG_MEM, reciclado), el
	// "ambito del juego abierto" (~8 ms) es el job del propio juego (apertura->cierre, lo nuestro al cerrar 0.026 ms) y las
	// esperas del juego en 0xa1f290 (cull) son iguales o peores sin ellas (211259/214547/221056, 12 hilos). Lo que si
	// cuesta y se quita: VERIFICAR de render-nativo (solo diagnostico, hilo de render) pasa de 1 de cada 4 draws a 1 de 64.
	// (08/12 c) APAGADAS por defecto otra vez: la mejor partida (013319-986, ed21f8e) iba SIN ellas (no hay ni una linea
	// [rn-sombras-estado]): 12 % ventanas con picos, 195 picos, 10,2 ms; con ellas (025925-814, 032537-732) 17-23 %,
	// 268-589 picos, 11,5-11,7 ms, y errores de geometria de millones de px por cascada. KYTY_SOMBRAS_NATIVAS=1 las enciende.
	// (12-08e) ENCENDIDAS por defecto, sin cmd, junto con las MALLAS NATIVAS (lo pide el usuario: validadas en sus logs
	// 20261208-072242-664 -viaje m02->m01->m06->m01->m02 sin cierres ni sombras raras- y 20261208-074724-840 -calidad,
	// 9,5 ms/f-). KYTY_SOMBRAS_NATIVAS=0 / KYTY_MALLA_NATIVA=0 las apagan. El emulador las lee en un solo sitio
	// (local/nativas-on.h): aqui se deja el valor puesto ("1" o el "0" del usuario) para que lo vea.
	const auto apagada = [&env](const char* k) {
		if (env.Has(k)) return env.Get(k).rfind('0', 0) == 0; // (un extra= del lanzador)
		const char* v = std::getenv(k);
		return v != nullptr && v[0] == '0';
	};
	if (demons) {
		// (sombras-off, 09/12) Sombras nativas APAGADAS por defecto: tras recargar un mundo una cascada podia salir rota
		// (log 20261209-051605-293). Solo con KYTY_SOMBRAS_NATIVAS=1 puesto a mano.
		const char* sn = std::getenv("KYTY_SOMBRAS_NATIVAS");
		const bool sn_on = (env.Has("KYTY_SOMBRAS_NATIVAS") && env.Get("KYTY_SOMBRAS_NATIVAS").rfind('1', 0) == 0) ||
		                   (sn != nullptr && sn[0] == '1');
		env.Default("KYTY_SOMBRAS_NATIVAS", sn_on ? "1" : "0");
		env.Default("KYTY_MALLA_NATIVA", apagada("KYTY_MALLA_NATIVA") ? "0" : "1");
		// (mallas-puras-on, 09/12) Mallas nativas puras ENCENDIDAS por defecto (aprobado por el usuario: logs 054711/061111,
		// VRAM 9,7 frente a 10,3 GB y 0 tirones jugando). KYTY_MALLAS_PURAS=0 las apaga; sin malla nativa no hacen nada.
		env.Default("KYTY_MALLAS_PURAS", (apagada("KYTY_MALLAS_PURAS") || apagada("KYTY_MALLA_NATIVA")) ? "0" : "1");
		// (sombras-puras-on, 10/12) Sombras nativas PURAS (=2 dibujo nativo de las cascadas) y piel pura (=2 skinning con
		// compute propio) ENCENDIDAS por defecto en todos los modos (normal, online, Boss Rush, randomizer): log del usuario
		// 20261210-054430-611, 87,6 % nativo, 0 perdidos. Necesitan las capturas de render-nativo (KYTY_RENDER_NATIVO=1:
		// RnSombras::OnOpen instala los ganchos). KYTY_SOMBRAS_PURAS=0 / KYTY_PIEL_PURA=0 las apagan. Diagnosticos
		// (_VERIFICAR, _DOBLE, SHADER_DUMP) siguen apagados.
		const auto puesta2 = [&env](const char* k) {
			if (env.Has(k)) return env.Get(k).rfind('2', 0) == 0;
			const char* v = std::getenv(k);
			return v != nullptr && v[0] == '2';
		};
		// (12-11 21:55) APAGADAS por defecto: el A/B valido (log 20261211-215231-260, 9 ciclos) dio render +1,55 ms/fot,
		// p99 +1,86, GPU +0,3 ms con nativo: cuestan mas que el emulador. Solo con KYTY_SOMBRAS_PURAS=2 a mano.
		const bool sp_on = puesta2("KYTY_SOMBRAS_PURAS"); // (12-11 12:00) ENCENDIDAS por defecto, LIMPIAS (sin copias; verificacion 0 diferencias y A/B: p99 -1,55 ms, CPU -229 ms/s, GPU/VRAM/RAM iguales, log 20261211-115549). KYTY_SOMBRAS_PURAS=0 las apaga
		env.Default("KYTY_SOMBRAS_PURAS", sp_on ? "2" : "0");
		env.Default("KYTY_PIEL_PURA", puesta2("KYTY_PIEL_PURA") ? "2" : "0"); // (12-11 21:55) apagada por defecto con las sombras // (12-11 12:00) ENCENDIDA por defecto (0 diferencias); =0 la apaga
		if (sp_on && !apagada("KYTY_NATIVO_LIMPIO")) env.Default("KYTY_NATIVO_LIMPIO", "1"); // sin copias propias (obligatorio con lo nativo)
		// (12-11 solo-gancho) Las sombras PURAS NO usan la captura de render-nativo: sus ganchos los pone
		// demonsSoulsCopy.cpp al cargar el eboot (SombrasPuras::Instalar, antes de la primera captura; log 204256 linea 240
		// frente a la 2696) y graban por RnEnvio, que se enciende solo con KYTY_SOMBRAS_PURAS=2 (rn-envio.h LeerModo).
		// La captura (decodificar la DCB de cada cascada en el hilo del juego) y VERIFICAR (buscar cada draw en el render)
		// eran trabajo duplicado: ya no se encienden con PURAS. KYTY_RN_SOLO_GANCHO=0 vuelve a lo de antes.
		if (sp_on && apagada("KYTY_RN_SOLO_GANCHO") && !apagada("KYTY_RENDER_NATIVO")) env.Default("KYTY_RENDER_NATIVO", "1");
	}
	if (demons && !apagada("KYTY_SOMBRAS_NATIVAS") && (env.Has("KYTY_SOMBRAS_NATIVAS") ? env.Get("KYTY_SOMBRAS_NATIVAS").rfind('1', 0) == 0 : false)) {
		env.Default("KYTY_RENDER_NATIVO", "1");
		env.Default("KYTY_RN_ENVIO", "1");
		env.Default("KYTY_RN_SOMBRAS", "1");
		env.Default("KYTY_RN_SOMBRAS_MALLAS_GPU", "2");
		env.Default("KYTY_RN_SOMBRAS_RAS_DRAW", "1");
		env.Default("KYTY_RN_SOMBRAS_RELEER", "1");
		env.Default("KYTY_RN_SOMBRAS_SUSTITUIR", "1");
		env.Default("KYTY_RN_SOMBRAS_CLEAR", "1");
	}
	if (ratio > 0) env.Set("KYTY_UPSCALE_RATIO", Num(ratio));
	// (fork-weave-port, 12-17) The fork's InstallRenderSize (loader/demonsSoulsRenderSize.cpp) never reads
	// KYTY_UPSCALE_RATIO (our port's did): with an upscaler and no KYTY_RENDER_HEIGHT it took AutoHeight (window / 1.5, at
	// least 1080), so log 20261217-033648-538 said "3D 1662" ([modo-arranque]) while the game rendered 1920x1080 (its line
	// 150, DLSS 1920x1080 -> 3840x2160 at 535) and F8 showed 1080. The 3D of the chosen quality now really applied.
	if (demons && !upscaler.empty() && ratio > 0 && res_out_h > 0 && !env.Has("KYTY_RENDER_HEIGHT"))
		env.Set("KYTY_RENDER_HEIGHT", std::to_string(static_cast<int>(Ds3d(res_out_h, ratio))));
	// (ds-pc-port12, res-1029) Without an upscaler the 3D is the output (native; the game's rows at their height, never above it).
	// (reescalado-vivo) Demon's Souls: the game's PS5 Pro path installed even with no upscaler (the family this PC has:
	// DLSS on NVIDIA, FSR 3.1 elsewhere), its TAA from the first frame (KYTY_UPSCALER_INICIO=nativo,
	// demonsSoulsSuperResolution.cpp), so the game's menu turns any upscaler on and off live. The 3D height is set
	// always (the PS5 Pro path's own default is 1512, not the output).
	std::string live_upscaler = upscaler;
	if (upscaler.empty()) {
		// (modo-ps5) PS5 Rendimiento: the game's TAA from the PS5's 3D for this output (out / 1.5, as display mode 3).
		const bool ps5r  = std::strcmp(res->id, "ps5-rendimiento") == 0;
		const bool juego = fixed_3d > 0 ? fixed_3d < res_out_h
		                 : ps5r          ? Ps5RenderHeight("rendimiento", res_out_h) < res_out_h
		                                 : std::strncmp(res->id, "juego-", 6) == 0 && res->value < res_out_h;
		const int  rh    = fixed_3d > 0 ? fixed_3d : ps5r ? Ps5RenderHeight("rendimiento", res_out_h) : juego ? static_cast<int>(res->value) : res_out_h;
		if (ps5r) plan.notes.emplace_back("modo PS5 Rendimiento: TAA del juego, 3D " + std::to_string(rh) + " de " + std::to_string(res_out_h));
		if (juego || rh != 1440 || demons) env.Set("KYTY_RENDER_HEIGHT", std::to_string(rh)); // (-RenderHeight)
		if (demons) {
			live_upscaler = pc.nvidia ? "dlss" : "fsr";
			env.Set("KYTY_UPSCALER_INICIO", "nativo");
		}
	}
	if (demons && !upscaler.empty()) env.Set("KYTY_UPSCALER_INICIO", "reescalador");
	if (demons) {
		// Every upscaler's runtime ready at start (xess-sr.cpp, fsr3-fg.cpp, fsr4-sr.cpp), Streamline on NVIDIA.
		env.Set("KYTY_UPSCALERS_LIVE", "1");
		if (pc.nvidia) env.Set("KYTY_UPSCALER_DLSS_LIVE", "1");
		// (rev-22) Sin DLSS-G en la tarjeta (RTX 20 / 30): sus plugins no se cargan al arrancar para el menu (frame-gen.cpp).
		if (pc.nvidia && SinDlssFrameGen(pc.gpu)) env.Set("KYTY_FG_DLSSG_NO", "1");
	}
	// (ds-pc-port12, Launcher-souls.ps1 of ds-pacefix-1029) The output resolution and the height the upscalers work from.
	if (demons) {
		// (17/12, el usuario: "a 1080p porque es el modo optimizado, pero el HUD y las metricas no pueden verse borrosos") La 3D
		// sale de la resolucion elegida (KYTY_RENDER_HEIGHT = elegida / ratio, arriba), pero con reescalador y pantalla completa
		// en un escritorio mas alto el juego compone su imagen final (HUD, textos) a la altura del escritorio: FSR/DLSS sacan
		// directamente esa altura y no se estira nada (antes 1080 estirado a 1440 = HUD borroso). Nunca 4K: VRAM como a 1080.
		const bool hud_native = s.fullscreen && !upscaler.empty() && pc.screen_h > res_out_h && pc.screen_h <= 2160;
		env.Set("KYTY_OUTPUT_HEIGHT", std::to_string(hud_native ? pc.screen_h : res_out_h));
		env.Set("KYTY_SCREEN_HEIGHT", std::to_string(screen_h));
		// (12-10 h) Un modo con tope (Optimizado 16/8, Souls ligero / sin-tirones / equilibrado, bajos recursos,
		// Optimizado, Ultra, Rendimiento) en pantalla completa con el escritorio por encima del tope: la pantalla cambia a
		// la resolucion del modo, asi el swapchain y el contexto de FSR 3 FG son de verdad 1080 / 1440 (antes salian al
		// escritorio, p. ej. 2560x1440, y el presentador escalaba). KYTY_OUTPUT_SWITCH_DISPLAY=0 a mano lo apaga.
		// (12-11, el usuario) Quitado: no se cambia la resolucion del escritorio. La 3D y la salida del reescalador ya son
		// las del modo; el presentador escala al escritorio. KYTY_OUTPUT_SWITCH_DISPLAY=1 a mano lo vuelve a poner.
		if (false && s.fullscreen && ModeMaxOutputHeight(s) > 0 && !env.Has("KYTY_OUTPUT_SWITCH_DISPLAY")) {
			const char* sw = std::getenv("KYTY_OUTPUT_SWITCH_DISPLAY");
			if (!(sw != nullptr && sw[0] == '0')) env.Set("KYTY_OUTPUT_SWITCH_DISPLAY", "1");
		}
		// (modo-grafico vivo, 10/12) Cambiar modo / calidad en el juego cambia la salida del reescalador al momento
		// (SetOutputSizeLive): encendido por defecto (KYTY_PANTALLA_VIVO=0 a mano lo apaga); con modo, maximo 2160.
		if (const char* pv = std::getenv("KYTY_PANTALLA_VIVO"); !(pv != nullptr && pv[0] == '0') && !env.Has("KYTY_PANTALLA_VIVO")) env.Set("KYTY_PANTALLA_VIVO", "1");
		// (12-10 c) Siempre: un Modo grafico elegido en el juego (Extremo / Calidad 2160) sube la salida en vivo aunque se lanzara sin modo.
		env.Set("KYTY_OUTPUT_MAX_HEIGHT", "2160");
		env.Set("KYTY_DISPLAY_HEIGHT", std::to_string(res_out_h));
		env.Set("KYTY_RES_UPSCALER", upscaler.empty() ? std::string("none") : std::string(res->id));
	}
	env.Remove("KYTY_UPSCALE");
	if (upscaler == "dlss" && s.dlss_preset != "auto" && !s.dlss_preset.empty()) env.Set("KYTY_DLSS_PRESET", s.dlss_preset);
	if (upscaler == "fsr4" && res->fsr4_preset != nullptr) env.Set("KYTY_FSR4_PRESET", res->fsr4_preset); // (run-windows -Fsr4Preset)
	if (!s.aspect.empty() && s.aspect != "16:9") env.Set("KYTY_RENDER_ASPECT", s.aspect);
	// -ForceMode performance (10-25: 4K no longer forces the cinematic mode: it held the game at 30 real).
	// (10-28, the emulator launcher) A 4K output starts the game in Cinematico, the other outputs in Rendimiento.
	bool        cine4k      = false;
	const char* cine_reason = nullptr; // (cine-auto)
	if (demons) {
		int out_h = s.fullscreen && pc.screen_h > 0 ? pc.screen_h : (s.height > 0 ? s.height : 1440);
		if (int w = 0, h = 0; s.fullscreen && std::sscanf(s.resolution.c_str(), "%dx%d", &w, &h) == 2 && h > 0) out_h = h;
		// (10-29, the owner) Always Rendimiento (Cinematico held the cutscenes at 30); the cinematic quality comes from
		// Iluminacion IBL / Teselado (4K defaults: Completa + Alto), first in KYTY_GAME_CONVARS_EXTRA below.
		// (cine-auto, 20/12, el usuario: "cuando ponga modo cinematico o modo extremo deberia ponerse automaticamente en
		// modo cinematico en el menu, al igual que si pongo 4K") El tope de 30 ya no existe: KYTY_DS_SIXTY_STEP (59.94 y
		// flip rate 0 en todos los modos; log 20261220-224253-683: al pasar a Cinematico sceVideoOutSetFlipRate(0) y 47-49
		// fps) y cine60. Con Extremo / PS5 Calidad / Souls extremo / salida 4K el juego arranca en su modo cinematico
		// (marcado en su menu) y, con la ruta del reescalador, su RenderConfig_PS5_High pide display mode 5 como el de
		// rendimiento (gameArgs.cpp): la calidad cinematica del juego con la 3D del reescalador (DLSS Calidad 4K = 1440 ->
		// 2160), nunca el 4K nativo del display mode 4. KYTY_DS_FORCE_MODE_AUTO=1: el cargador vuelve a rendimiento si no
		// puede garantizar eso (sin la ruta del reescalador con 3D por debajo de la salida, o sin el paso de 60).
		// KYTY_CINE_AUTO=0: siempre rendimiento, como antes.
		cine_reason = CineAutoReason(s, pc);
		env.Set("KYTY_DS_FORCE_MODE", cine_reason != nullptr ? "cinematic" : "performance");
		if (cine_reason != nullptr) env.Set("KYTY_DS_FORCE_MODE_AUTO", "1");
		else env.Remove("KYTY_DS_FORCE_MODE_AUTO");
		cine4k = out_h >= 2160;
		// (12-10 b) Una linea con todo lo que sale de verdad: modo, 3D, salida del reescalador, modo del juego y pantalla.
		const int r3d_log = fixed_3d > 0 ? (upscaler.empty() || ratio <= 0 ? fixed_3d : static_cast<int>(Ds3d(res_out_h, ratio)))
		                                 : (upscaler.empty() ? res_out_h : static_cast<int>(std::lround(res_out_h / std::max(1.0, ratio))));
		if (SoulsOwnResolution(s.souls_mode))
			std::printf("[modo-souls] arranque: modo Souls %s | salida (reescalador y pantalla pedida) %d; el swapchain real: linea [swapchain-real] | 3D %d (%s) | resolucion elegida %s\n",
			            s.souls_mode.c_str(), res_out_h, r3d_log, upscaler.empty() ? "TAA del juego" : res->id, s.fullscreen ? s.resolution.c_str() : "ventana");
		const std::string modo_juego =
		    cine_reason != nullptr
		        ? std::string("cinematico sin tope 30 (KYTY_DS_FORCE_MODE=cinematic, motivo: ") + cine_reason +
		              "; 3D " + std::to_string(r3d_log) + (upscaler.empty() ? " con el TAA del juego" : " del reescalador") +
		              ", display mode 5, nunca el 4K nativo del display mode 4; KYTY_CINE_AUTO=0: rendimiento)"
		        : std::string("rendimiento (KYTY_DS_FORCE_MODE=performance") +
		              (std::getenv("KYTY_CINE_AUTO") != nullptr && std::getenv("KYTY_CINE_AUTO")[0] == '0' ? ", KYTY_CINE_AUTO=0" : "") + ")";
		std::printf("[modo-arranque] modo %s | 3D %d | salida del reescalador %d (%s) | modo del juego: %s | pantalla pedida %d (el swapchain real: linea [swapchain-real])\n",
		            s.ps5_mode.c_str(), r3d_log, res_out_h, upscaler.empty() ? "TAA del juego" : upscaler.c_str(), modo_juego.c_str(), screen_h);
		std::fflush(stdout);
	}
	if (demons) { // (reescalado-vivo 5) la tabla unica de niveles (LevelConvarsMain), la misma que el menu del juego
		if (const std::string m = LevelConvarsMain(s); !m.empty()) env.AppendConvars(m);
	}
	if (amd_al) {
		env.Set("KYTY_ANTILAG", "1"); // (run-windows -AntiLag)
		// (Traído de kytyps5) The fork's AMD Anti-Lag 2 (local/anti-lag.h) reads these.
		env.Set("KYTY_LOW_LATENCY", "1");
		env.Set("KYTY_ANTI_LAG", "1");
	}
	if (demons) {
		// run-windows.ps1 $gfxExtra / -PostOff / $detailConvars / -Shadows (10-24: the cascade cuts spread, 75 % log +
		// 25 % linear from 0.5 m, the last one the maximum: else the far away was drawn black).
		const bool far = s.detail == "ultra"; // (10-24) the launcher's Ultra = run-windows' "Lejana"
		std::string post;
		const auto  off = [&](bool on, const char* convar) {
            if (!on) post += (post.empty() ? "" : ";") + std::string(convar);
		};
		off(s.motion_blur, "r_motionBlurEnable=false");
		off(s.dof, "r_dofEnable=false");
		off(s.vignette, "r_vignetteEnable=false");
		off(s.bloom, "r_bloomEnable=false");
		off(s.eye_adapt, "r_exposureEyeAdaptEnable=false");
		if (!post.empty()) env.AppendConvars(post);
		if (far) env.Default("KYTY_RT_SHADOWS_FADE", "250");
		{
			// (10-29) Iluminacion IBL and Teselado: first in KYTY_GAME_CONVARS_EXTRA (applied after KYTY_GAME_CONVARS, so they
			// win over Detalle's own IBL / tessellation values); a user's own extra list after them.
			std::string x = LevelConvarsExtra(s, cine4k); // (reescalado-vivo 5) la tabla unica
			// (ds-pc-port37) The "Ajustes del juego" next (the launcher's order: IBL / tessellation, its game settings, the user's).
			if (const std::string g = GameSettingsConvars(s); !g.empty()) x += ";" + g;
			if (const std::string old = env.Get("KYTY_GAME_CONVARS_EXTRA"); !old.empty()) x += ";" + old;
			env.Set("KYTY_GAME_CONVARS_EXTRA", x);
		}
	}
	// (11-11) "Maximo" runs as "Alto" (one level left out of the >= 2048 textures): whole streamed textures still showed
	// the Nexus floor / candle glitch on cards of 12 GB and more.
	// (modo-grafico) "completo" (Ultra): enteras de verdad, KYTY_TEXTURE_REDUCE=0 sin capar (puede volver el fallo del Nexo).
	{
		const char* tr = texture == "1" || texture == "2" || texture == "o" ? texture.c_str() : texture == "completo" ? "0" : "h";
		env.Set("KYTY_TEXTURE_REDUCE", tr);
		std::printf("[texturas] KYTY_TEXTURE_REDUCE=%s (texturas=%s)\n", tr, texture.c_str());
		std::fflush(stdout);
	}
	env.Default("KYTY_UNMAP_PROTECT_SKIP", "1");
	env.Set("KYTY_DRIVER_CACHE_KEY", DriverCacheKey(s));
	env.Set("KYTY_SHADER_WARMUP_ONLY", "");
	// (10-27b) The shader warmup and prefetch run beside the game's intro and title screen: their progress line stays on
	// screen until they finish ("Preparando shaders X/Y"; the launcher's 6 s hid it).
	env.Set("KYTY_SHADER_WARMUP", "1");
	env.Set("KYTY_SHADER_WARMUP_BACKGROUND", "");
	env.Set("KYTY_SHADER_PREFETCH", "");
	env.Set("KYTY_PREFETCH_RELEASE", "");
	env.Set("KYTY_STATUS_HUD_SECONDS", "6"); // (ds-pc-port37) as the emulator launcher's: shown 6 s, the work goes on behind
	env.Default("KYTY_SHADER_WARMUP_SECONDS", "60");
	env.Default("KYTY_TABLE_STORE_BUDGET", "8");
	// (tirones) Past those 8, more table store requests while the frame's stores took < 1 ms; a pair compiling > 4 frames
	// draws from its native records meanwhile (log 20-12 21:36: a new view of ~2,000 pair states took ~250 frames at
	// 8 a frame, 25-28 ms each). =0: as before.
	// (tirones, log 21-12 00:44) 4 ms, not 1: with 1 ms a new view of ~800 pair states took 6-10 frames of 30-52 ms
	// (table_stores 28-132 a frame, ~8-17 us each, each variant ~5-12 draws the table way from the next frame) while those
	// turned away stored 256 native records a frame (~4.4 ms) the variants replaced; a draw turned away stores none for
	// 8 frames of its pair's wait (KYTY_XPR_TABLE_WAIT_FRAMES). Simulated with the log's numbers: frames over 20 ms in
	// such a burst 9 -> 3, the first frame no higher (50.2 -> 48.9 ms). =1000 and =0: as before.
	env.Default("KYTY_TABLE_STORE_BUDGET_US", "4000");
	env.Default("KYTY_TABLE_DEFER_FRAMES", "4");
	env.Default("KYTY_XPR_TABLE_WAIT_FRAMES", "8");
	env.Default("KYTY_HITCH_LOG_MS", "40");
	if (s.aspect_fit) env.Set("KYTY_PRESENT_ASPECT", "fit");
	env.Default("KYTY_ASYNC_DRAW_PIPELINES", "1");
	// (ds-pc-port47) "Debe funcionar exactamente como en el launcher": every shader default as the emulator's (de604751
	// with its launch.json): KYTY_STATIC_WARMUP, KYTY_SCENE_WARMUP (by map) and the prefetch threads (16, then 8) left to
	// the emulator's own defaults, no shader gate. The warmup on 16 threads, launch.json's KYTY_SHADER_WARMUP_THREADS.
	// (spirv-disk2) The SPIR-V disk store on (was forced off here "as the emulator", whose default is on): without it every
	// start translated the 13,168 programs again (20-24 s of 12 threads at 98%, "0 from the disk store"). Keyed on the
	// translator's sources (hashed at build time) and every switch it reads; KYTY_SPIRV_DISK=0 turns it off.
	env.Default("KYTY_SPIRV_DISK", "1");
	// (fork-weave-port, shcache) Nuestra caché SPIR-V en disco = la del fork (KYTY_PREFETCH_CACHE, <juego>.prefetch en
	// _PipelineCache/static, encendida por defecto): KYTY_SPIRV_DISK=0 la apaga, como antes.
	if (env.Get("KYTY_SPIRV_DISK") == "0") env.Default("KYTY_PREFETCH_CACHE", "0");
	// (velas1) The deferred decals (candle light, blood, dirt) need the pixel interlock or they flicker; it was turned off
	// whenever the static store had been precompiled without it (a clean install: "the static pipeline store was made
	// without it"). On by default except on AMD's Windows driver (issue #355, faces), which keeps its own check.
	if (!pc.amd) env.Default("KYTY_PIXEL_INTERLOCK", "1");
	// (ds-pc-port47) Root cause of the port-only hitches: ds-perf-1031's V-Cache pin (not in the emulator, de604751) set
	// KYTY_RENDER_CPUS to CPUs 2-15 of the 16 the port's process ran on, and every background thread keeps off those
	// (AvoidCpuList): the shader prefetch, warmup and every async pipeline worker squeezed onto CPUs 0-1 (port logs:
	// 8 pipelines made of the static store ending together after 2.28 s, "static store hit" 120-2300 ms; the emulator:
	// none). Off, as the emulator.
	env.Default("KYTY_VCACHE_PIN", "0");
	// (fork-weave-port, shcache) Nuestra puerta de shaders = la espera del fork (KYTY_PREFETCH_WAIT: el juego espera a que
	// todo programa este traducido, con su progreso en pantalla). KYTY_SHADER_GATE=1 la enciende; por defecto apagada, como antes.
	if (env.Get("KYTY_SHADER_GATE") == "1") env.Default("KYTY_PREFETCH_WAIT", "1");
	env.Set("KYTY_SHADER_GATE", "");
	env.Set("KYTY_SCENE_WARMUP", "");
	env.Set("KYTY_STATIC_WARMUP", "");
	env.Set("KYTY_SHADER_PREFETCH_THREADS", "");
	env.Set("KYTY_SHADER_WARMUP_THREADS", std::to_string(std::clamp(SimCpus::Logical(std::thread::hardware_concurrency()), 1u, 64u))); // (sim-cpus2) // (ds-pc-port47: every CPU)
	// (11-13) A hard RAM budget whatever the PC's free RAM: the RAM guard trims the working set (cold pages to the
	// standby list / page file, in quiet windows, a few hundred MiB a second) and runs the release passes when over it.
	// KYTY_RESIDENT_MB is a minimum, not a cap: with 64 GB and no pressure nothing held the 15.7 GB working set down.
	// (11-13) No fast memory moves: the user saw the PC reboot when memory was freed/moved quickly (working-set trims,
	// release passes). The RAM budget and the RAM guard's release passes are off; memory stays where the game put it.
	env.Default("KYTY_RAM_BUDGET_MB", "0");
	// (11-14) RAM guard back on, caches only: under pressure (zone changes) it frees what holds nothing in use (heap free
	// blocks, idle scratch, images unused for 600 flips, idle pipelines). Never the working set nor guest memory
	// (KYTY_RAM_FLUSH_TRIM stays off): no paging, so not the 0x1A of 11-14.
	env.Default("KYTY_RAM_GUARD", "1");
	// (11-14, rama ds-native-1) Memoria nativa: memoria del juego privada con MEM_WRITE_WATCH, sin vista duplicada ni
	// cambios de permisos de página (causa del bug check 0x1A). En [Avanzado] extra, KYTY_NATIVE_MEMORY=0 la apaga.
	// (fork-weave-port, 7bf97709a) Sin valor aquí: manda NativeMemory::Default() (encendida) de src/local/native-memory.h;
	// el "0" heredado de nuestro árbol (allí iba a ~2 fps) la apagaba siempre en el fork.
	// (11-13) The low-RAM profile turns itself on with 20 GiB or less and would enable runtime releases (soft release,
	// RAM diet): off, nothing is freed or moved while playing.
	env.Default("KYTY_SOFT_RELEASE", "0");
	env.Default("KYTY_RAM_DIET", "0");
	// (11-13) Texture offload and GPU-only offload off on every PC: on 20 GiB or less they turned on by themselves,
	// dropped textures' guest bytes from RAM while playing and gave black textures.
	env.Default("KYTY_TEXTURE_OFFLOAD", "0");
	// (paso 1, el usuario 17/12: "deja solo las mallas") solo las mallas nativas encendidas; vigia de RAM, efectos,
	// Reflex y camara instantanea apagados hasta probarlos uno a uno.
	// (17/12) KYTY_MEM_NATIVA encendida otra vez: las 3 partidas con ella desde main (05:44, 05:46, 06:42) se quedaron en
	// negro sin ningun flip; ahora el vigia no hace nada hasta 600 flips del juego (local/mem-nativa.h, Ready).
	// (17/12 07:27) KYTY_MEM_NATIVA apagada DEFINITIVAMENTE: en cuanto el vigia empezo a vigilar (segundo 36) el juego paso
	// de 60-83 fps a congelones de 5 s (log 20261217-072658-730). No se vuelve a encender sin arreglo probado.
	env.Default("KYTY_GPU_ONLY_OFFLOAD", "0");
	// (11-13) PCs of 20 GB or less: the image upload ring (host-visible memory the driver charges to commit) 128 MiB
	// instead of 256, set at creation; per-frame uploads are 6-30 MB. Nothing moved at runtime.
	if ((pc.ram_gb > 0 && pc.ram_gb <= 20) || s.sim_ram == "8" || s.sim_ram == "16") env.Default("KYTY_STAGING_RING_MB", "128"); // (sim-ram4: simulated RAM too)
	// (MH-COPIAS, 12-14) KYTY_MH_COPIAS=1 (APAGADO por defecto; docs/MH-COPIAS.md): "una sola copia de cada dato".
	// Solo enciende eliminaciones ya existentes cuya vuelta atras es segura, sin pisar lo que el jugador ponga a mano:
	//  - KYTY_NATIVO_SIN_DUP=1: borra bufferes de la cache del emulador cuyo rango ya es nativo (malla en su VkBuffer),
	//    sin uso >=120 fotogramas, sin bytes de la GPU ni BDA; si se vuelven a pedir se recrean desde la RAM del juego
	//    (intacta). Ahorro VRAM = lo que diga [nativo-dup] (log 20261214-055251-490: 0 MiB en ese sitio).
	//  - KYTY_STAGING_RING_MB=256: anillo de subida de imagenes 768 -> 256 MiB de RAM visible por la GPU (-512 MiB de
	//    commit/RAM). Con KYTY_SYNC_PRONTO=1 una imagen no espera al anillo lleno; el log de medida dio 61 MB/30 s de subidas
	//    y "anillo lleno 0". El tiron de 622 ms que trajo los 768 MiB (tiron9) fue andando: validar andando con
	//    "[sync-pronto] ... anillo de staging lleno" = 0 antes de encenderlo por defecto. Los PCs de <=20 GB ya usan 128.
	if (const char* mh = std::getenv("KYTY_MH_COPIAS"); (mh != nullptr && mh[0] == '1') ||
	                                                    (env.Has("KYTY_MH_COPIAS") && env.Get("KYTY_MH_COPIAS").rfind('1', 0) == 0)) {
		const bool ring_ours = !env.Has("KYTY_STAGING_RING_MB") && std::getenv("KYTY_STAGING_RING_MB") == nullptr;
		env.Default("KYTY_NATIVO_SIN_DUP", "1");
		if (ring_ours) env.Default("KYTY_STAGING_RING_MB", "256");
		std::printf("[mh-copias] KYTY_MH_COPIAS=1: KYTY_NATIVO_SIN_DUP=%s, KYTY_STAGING_RING_MB=%s (ahorro esperado: RAM %d MiB "
		            "por el anillo, VRAM = linea [nativo-dup])\n",
		            env.Get("KYTY_NATIVO_SIN_DUP").c_str(), env.Get("KYTY_STAGING_RING_MB").c_str(),
		            ring_ours ? 512 : 0);
	}
	// -Ram16 (10-24): "Optimizacion equipos 16 GB RAM" on a PC of 20 GB of RAM or less (or simulated) only.
	if (low_ram) { // (10-27b) on low-RAM PCs only, whatever the old box says
		env.Default("KYTY_RESIDENT_MB", "8192"); // (picos5) 8 GB: with 7 the ~200 MB buffer uploads read paged-out guest memory (backing_read 60-120 ms every few s); (picos4) 7 GB, was 6: the game holds ~8 GB while playing; Windows paged the rest out
		// (ram-carga, 11-27, log 20261127-070611) Once the load ends (3D view and map held 30 s) the 8 GB minimum lowered to
		// 5 GB and the working set trimmed in small steps: 8153 -> 5632 MiB, available 0.2 -> 1.7-2.9 GB, frames as before.
		env.Default("KYTY_RESIDENT_TRAS_CARGA_MB", "5120");
		// (ram-pico, 11-27) The RAM peak during the load comes from the game's texture streaming keeping every mip it has
		// streamed while its pool (texturePoolSizeMiBs, 8192 MiB) has room: log 20261127-102325, [mem-directa] mapped 5.5 ->
		// 11.2 GB in the first 50 s, ws 9.7 GB with 0.4 GB free. Ghidra FUN_00ac9d80 (texture pool update): bVar2 =
		// cacheUnusedTextures (*0x2f695b8, convar registered in FUN_00ad3070 at 0xad46a2, default 1). With 1 the pass that
		// lowers mips (sort 0xacc070 mode 3, then for each texture FUN_00901200 current size vs FUN_009015e0 size at the
		// wanted mip) runs only when the pool is over budget (lVar91 > 0) and stops as soon as it fits; with 0 it runs every
		// update and drops every mip above the one the view wants. Same textures on screen (the wanted mip is kept); what
		// goes is the cache of zones already passed. On PCs of 20 GB or less, unless the user chose it in the launcher
		// (gs_texcache Si/No): cacheUnusedTextures=false.
		if (demons && GameSettingLevel(s, "gs_texcache") == 0) {
			env.AppendConvars("cacheUnusedTextures=false");
			std::printf("[ram-pico] cacheUnusedTextures=false (PC de %d GB de RAM: el juego suelta los mips que no se ven)\n", static_cast<int>(pc.ram_gb));
		}
		env.Default("KYTY_PREFETCH_MIN_AVAIL_MB", "1536");
		// (ram-monton2, 12-02) The emulator's C++ heap (Segment Heap): its free but committed pages decommitted while a
		// loading screen is up (no 3D view: no frame is seen), at most once per load and every 30 s, only with >= 64 MiB
		// free; its numbers in the "[ram]" line. Only memory no block uses (local/ram-monton.h). KYTY_RAM_MONTON=0: off.
		// (heap-pico, 12-02) Not set by default any more: its HeapSummary holds the heap's lock 110-124 ms (every
		// allocating thread waits; log 20261202-075336) to give back at most ~170 MiB (the heap had 1900 committed, 1729
		// in use). KYTY_RAM_MONTON=1 in extra= still runs it.
		// (ram16-t6, 11-23) Start-up compute warm: only the pipelines the game used in earlier sessions. Log 20261123-082215:
		// all 4722 recipes cost +3.9 GB resident (emulator 8.2 GB), the 16 GB PC then played with 150-440 MiB available and
		// all game threads stalled together (321 ms) on Windows' memory manager. KYTY_TIRON6_SEEDS_ONLY=0 turns it off.
		env.Default("KYTY_TIRON6_SEEDS_ONLY", "1");
		env.Default("KYTY_BACKING_FILE", "0");
		// (11-13) The guest copy of GPU-only images is dropped once they are on the card: RAM not held twice.
		env.Default("KYTY_GPU_ONLY_OFFLOAD", "0");
		// (11-13) ...which needs the texture offload on: by default only with 20 GiB of RAM or less, so on a 64 GB PC with
		// the low-RAM profile nothing was dropped (no "Texture offload: on" line, no "Guest RAM by GPU cache" line).
		// (11-13) Texture offload off again: graphical glitches in game (its restores read zeros meanwhile).
		env.Default("KYTY_TEXTURE_OFFLOAD", "0");
	}
	// (fork KytyPS5-DSW) This emulator's upscalers and frame generation are the fork's own: KYTY_UPSCALER=dlss|fsr (no
	// XeSS, no FSR 4 on Windows: FSR instead) and no switching while playing (none chosen: none, the game's TAA). DLSS frame
	// generation is the same KYTY_FRAMEGEN=N; AMD's: the fork's FSR 3 backend (one generated frame per real one).
	// (Traído de todojuegos67-bot/kytyps5) XeSS and FSR 4 are ours again (xess-sr.cpp; FSR 4 by AMD's runtime): kept.
	// (Traído de kytyps5) Sin reescalador: the family stays (KYTY_UPSCALER_INICIO=nativo), the menu switches live.
	if (amd_fg) {
		env.Set("KYTY_FRAMEGEN_BACKEND", "fsr");
		env.Set("KYTY_FRAMEGEN", "1");
	}
	if (!live_upscaler.empty()) env.Set("KYTY_UPSCALER", live_upscaler); // (reescalado-vivo: the family too with none)
	for (const auto& [k, v]: sets) env.Set(k, v);
	// Juego original (the launcher's $pureGame): no visual pass the emulator adds; performance, upscaler, DLSS 5, frame
	// generation and latency the same (11-10: DLSS 5 kept, the user's choice).
	if (s.pure_game) {
		static const char* fx[] = {"KYTY_HWRT", "KYTY_RT_REFLECTIONS", "KYTY_RT_SHADOWS", "KYTY_RT_SUN", "KYTY_RT_PARTICLES", "KYTY_RT_LOCAL",
		                           "KYTY_GODRAYS", "KYTY_SHINE", "KYTY_SPEC_OCCLUSION", "KYTY_GTAO", "KYTY_SSGI", "KYTY_SSR", "KYTY_CONTACT_SHADOWS",
		                           "KYTY_AO", "KYTY_TORCH", "KYTY_DOF", "KYTY_SMOKE"};
		for (auto& [k, v]: env.list)
			for (const char* p: fx)
				if (k.rfind(p, 0) == 0) v.clear();
		for (const char* k: {"KYTY_HWRT", "KYTY_HWRT_REFL", "KYTY_HWRT_SHADOW", "KYTY_HWRT_LIGHTS", "KYTY_HWRT_PARTICLES", "KYTY_RT_REFLECTIONS",
		                     "KYTY_RT_SHADOWS", "KYTY_CONTACT_SHADOWS", "KYTY_RT_SUN", "KYTY_RT_PARTICLES", "KYTY_GODRAYS", "KYTY_SHINE",
		                     "KYTY_SPEC_OCCLUSION", "KYTY_GTAO", "KYTY_SSGI", "KYTY_SSR", "KYTY_HWRT_GI", "KYTY_HWRT_AO", "KYTY_HWRT_CONTACT",
		                     "KYTY_HWRT_SOFTSUN", "KYTY_HWRT_WATER", "KYTY_HWRT_VOLSHADOW", "KYTY_AO", "KYTY_TORCH", "KYTY_TORCH_FLARE",
		                     "KYTY_TORCH_HW", "KYTY_RT_HW_EXPERIMENTAL", "KYTY_SMOKE", "KYTY_DOF"})
			env.Set(k, "0");
	}
	// (online5) [Multijugador]: the online switches (libs/network.cpp, libs/libNet.cpp, loader/gameArgs.cpp). Our server:
	// TCP 31415 (game server + WebAPI), TCP 31413 (accounts), UDP 3758 (P2P relay). Off: offline as before.
	// (trucos-online) Cheats used in this process: the launch is offline (no KYTY_ONLINE / server switches).
	if (s.multiplayer && CheatsBlockOnline()) {
		std::printf("[port] online: desactivado porque hay trucos activos\n");
		std::fflush(stdout);
	} else if (s.multiplayer) { // (rando-online) also with the randomizer: its own "sala" (below), never mixed with others
		// (online10) one server for everyone (DuckDNS; 127.0.0.1 on the owner's PC). (online-def) No probe here (BuildLaunch runs
		// 3-4 times per start, each probe up to ~3 s): the saved address for now; ds-main.cpp puts the server that answers
		// right before the game starts, or plays offline when none does.
		std::string host = s.online_server;
		if (const auto c = host.find(':'); c != std::string::npos) host = host.substr(0, c);
		if (host != "127.0.0.1" && host != "localhost") host = Port::Online::kPublicServer;
		env.Set("KYTY_ONLINE", "1");
		env.Set("KYTY_ONLINE_SERVER", host + ":31415");
		env.Set("KYTY_ONLINE_NAME", s.online_name);
		env.Set("KYTY_ONLINE_PASSWORD", s.online_password);
	}
	// (rando1) The randomizer: offline (above) and its trophies (libs/libNet.cpp); the seed for the enemy draw.
	if (s.randomizer) {
		env.Set("KYTY_DS_RANDOMIZER", "1");
		const long long seed = s.randomizer_seed != 0 ? s.randomizer_seed : static_cast<long long>(std::time(nullptr) % 1000000);
		env.Set("KYTY_DS_RANDOMIZER_SEED", std::to_string(seed));
		if (s.randomizer_cross) env.Set("KYTY_DS_RANDOMIZER_CROSS", "1"); // (rando20) enemigos de otros mundos
		env.Set("KYTY_DS_RANDOMIZER_DIFICULTAD", std::to_string(s.randomizer_difficulty)); // (rando27)
		env.Set("KYTY_CONTRARRELOJ", s.contrarreloj ? "1" : ""); // (crono2)
		// (rando-online) Online: the world must be the same for everyone of the sala. The per-load rotation (seed + this
		// PC's own load counter) differs between players (a phantom loads the host's world at another count), and nothing
		// shared counts loads without touching the server: online it is off (one mix per seed, the same on every PC).
		// KYTY_DS_SALA: the key that keeps this configuration apart on the server (libs/network.cpp).
		if (s.multiplayer && !CheatsBlockOnline()) {
			char key[16];
			std::snprintf(key, sizeof(key), "%08X", RandoSalaKey(static_cast<int>(seed), s.randomizer_difficulty, s.randomizer_cross));
			env.Set("KYTY_DS_RANDOMIZER_ROTAR", "0");
			env.Set("KYTY_DS_SALA", key);
			// (rando-visita) the world itself (seed as the game gets it | difficulty | worlds): a guest takes it live
			env.Set("KYTY_DS_SALA_MUNDO", std::to_string(seed) + "|" + std::to_string(s.randomizer_difficulty) + "|" + (s.randomizer_cross ? "1" : "0"));
			std::printf("[port] randomizer online: sala %s (codigo %s), rotacion por muerte apagada\n", key,
			            RandoSalaCode(static_cast<int>(seed), s.randomizer_difficulty, s.randomizer_cross).c_str());
		} else {
			env.Set("KYTY_DS_RANDOMIZER_ROTAR", "");
			env.Set("KYTY_DS_SALA", "");
			env.Set("KYTY_DS_SALA_MUNDO", ""); // (rando-visita)
		}
		std::printf("[port] randomizer: activo, semilla %lld%s, otros mundos %s (trucos apagados)\n", seed,
		            s.randomizer_seed != 0 ? "" : " (aleatoria)", s.randomizer_cross ? "si" : "no");
	}
	else { // (rando24) Apagado: se quitan los del arranque anterior (el mismo lanzador los dejaba puestos y la mezcla
	       // corria con el randomizer apagado: log 20261127-040741-877, misma semilla 748692 que la partida anterior).
		env.Set("KYTY_DS_RANDOMIZER", "");
		env.Set("KYTY_DS_RANDOMIZER_SEED", "");
		env.Set("KYTY_DS_RANDOMIZER_CROSS", "");
		env.Set("KYTY_DS_RANDOMIZER_DIFICULTAD", "");
		env.Set("KYTY_CONTRARRELOJ", ""); // (crono2)
		env.Set("KYTY_DS_RANDOMIZER_ROTAR", ""); // (rando-online)
		env.Set("KYTY_DS_SALA", "");
		env.Set("KYTY_DS_SALA_MUNDO", ""); // (rando-visita)
	}
	// (11-21) The switches the test folder played with for days (native memory KYTY_RAIZ, the RAM savings RAM16 / RAM17 /
	// RAM2 / RAM_NATIVE_TEX, the hitch fixes TIRON1-13...): on by default for everyone, first; settings.ini extra goes
	// after them and can still change any (KEY=value, KEY= removes it). They were only in that folder's settings.ini.
	{
		static const char* kDefaults = "KYTY_FG_PARTICLE_MV=1;KYTY_OFFLOAD_PAGEOUT=1;KYTY_BIG_WINDOW=1;KYTY_VOLATILE_EXTRA_ALLOCATORS=HeapAllocator,PageAllocator,Bucket;KYTY_FAULT_STATS=0;KYTY_TEXTURE_PROBE=0;KYTY_BUFFER_PROBE=0;KYTY_RESIDENCY_LOG=0;KYTY_RAM_GUARD=1;KYTY_RAM_LINE=1;KYTY_RENDER_STATS=0;KYTY_RAIZ=1;KYTY_DS_FREED_RELEASE=1;KYTY_PM_LOCK_HOLDERS=0;KYTY_REG_LANE=1;KYTY_DRAW_FLAGS=1;KYTY_CENSUS_LIGHT=1;KYTY_RAIZ_SETTLE=1;KYTY_PARPADEO6=1;KYTY_REND1=1;KYTY_RAM16=1;KYTY_RAM17=1;KYTY_CAM1=1;KYTY_RAM_NATIVE_TEX=1;KYTY_RAM2=1;KYTY_TIRON1=1;KYTY_RTREFL_LEJOS=1;KYTY_TIRON6=1;KYTY_TIRON8=1;KYTY_TIRON9=1;KYTY_TIRON10=1;KYTY_TIRON11=1;KYTY_TIRON12=1;KYTY_TIRON13=1;KYTY_RTREFL_MATERIAL=0;KYTY_RTREFL_ONDA=0;KYTY_RAM18_COLD_S=60;KYTY_RAM16_CENSUS_S=0";
		std::stringstream list(kDefaults);
		std::string       pair;
		while (std::getline(list, pair, ';')) {
			pair          = Trim(pair);
			const auto eq = pair.find('=');
			if (eq == std::string::npos || eq == 0) continue;
			env.Set(Trim(pair.substr(0, eq)), Trim(pair.substr(eq + 1)));
		}
		// (amd-cabeza) KYTY_PIXEL_INTERLOCK=1 was in kDefaults for every GPU: on AMD's Windows driver that is the "forced"
		// path of PixelInterlockExtension (vulkanWindow.cpp), which skips its AMD exclusion (issue #355, the face as the
		// missing-texture checker / black; log 20261130-024829-530 on an RX 9060 XT 26.11.2: "Vulkan pixel interlock:
		// on"). chenxiao's fork leaves it off there. NVIDIA / Intel: =1 as before. AMD: unset (extra= can still set it).
		// (fork-negras) KYTY_TEXTURE_OFFLOAD=1 / KYTY_GPU_ONLY_OFFLOAD=1 were here: in the fork (local/texture-offload.h:74)
		// it is off by default because it gives black textures at a distance (#5, #159, #157); log 20261217-025639-586:
		// "Texture offload: on" on a 64 GB RTX 5080 and black textures in Boletaria. Unset: the fork's default (off).
		env.Set("KYTY_TEXTURE_OFFLOAD", "");
		env.Set("KYTY_GPU_ONLY_OFFLOAD", "");
		if (pc.amd) env.Set("KYTY_PIXEL_INTERLOCK", ""); // "" unsets it (SetEnv), also a value left by a previous start
		else env.Set("KYTY_PIXEL_INTERLOCK", "1");
	}
	// (11-23) PCs of more than 20 GB of RAM (a user: up to 31 GB after 15 min; no limit there, KYTY_RAM_BUDGET_MB=0): the
	// census of the game's memory in RAM by allocator ("[ram16-censo]", a background thread, ~6 ms a pass) every 60 s,
	// so their log says which part grows; the "[ram]" / "[ram+]" lines (every 10 s) already run on every PC. Nothing is
	// freed or moved. PCs of 20 GB or less unchanged (census off, as before). extra= below can still change it.
	if (pc.ram_gb > 20) env.Set("KYTY_RAM16_CENSUS_S", "60");
	// (11-23, memoria-nativa) PCs of 20 GB or less: (1) the C++ heap's free blocks (~0.9 GB committed after the shader
	// prefetch) given back ONCE, when the prefetch is done, before the intro (KYTY_MEM1_HEAP_ONCE, ram-guard.cpp; no
	// periodic passes: one froze the game 1.8-2.5 s on 11-17); (2) the censuses that tell where each GB is: the game's
	// memory by allocator every 60 s ("[ram16-censo]", ~6 ms on a background thread) and the streamed textures' zone
	// ("[mem1-vm]", MEM1's, read only). KYTY_MEM1=0 / KYTY_MEM1_HEAP_ONCE=0 / KYTY_RAM16_CENSUS_S=0 in extra= turn them off.
	if (false && pc.ram_gb <= 20) { // (11-26 limpieza) apagado: la release no lo tenia; KYTY_MEM1=1 en extra= lo enciende
		env.Set("KYTY_MEM1", "1");
		// (hp, 11-25) KYTY_MEM1_HEAP_ONCE no longer set: the exe's manifest makes the process heap (malloc/new) the segment
		// heap, which decommits its free pages itself; the pass froze the heap 1.1 s and gave back 46-186 MiB. extra='s
		// KYTY_MEM1_HEAP_ONCE=1 still runs it. KYTY_HEAP_LINEA=1: the "[heap]" line (ram-guard.cpp), =0 in extra= off.
		// KYTY_SCRATCH_SUELTA (soft-release.cpp, on unless =0): idle per-thread scratch buffers freed.
		env.Set("KYTY_HEAP_LINEA", "1");
		env.Set("KYTY_RAM16_CENSUS_S", "60");
		// (mem1 etapa 2) The native offload's store in video memory and the streamed textures' zone (VirtualMemo, which the
		// game's CPU never reads) out of RAM once no emulator window read it for 30 s (local/vram-store.h,
		// graphics/host_gpu/vramStore.cpp). Only with a discrete GPU whose driver budget has 1 GiB or more beyond the caches'
		// budget and its margin (off by itself on 8 GB cards); KYTY_MEM1_STAGE2=0 in extra= turns it off.
		env.Set("KYTY_MEM1_STAGE2", "1");
	}
	// settings.ini [Avanzado] extra: as -Set (KEY= removes it).
	{
		std::stringstream list(s.extra);
		std::string       pair;
		while (std::getline(list, pair, ';')) {
			pair          = Trim(pair);
			const auto eq = pair.find('=');
			if (eq == std::string::npos || eq == 0) continue;
			env.Set(Trim(pair.substr(0, eq)), Trim(pair.substr(eq + 1)));
		}
	}
	// (texpool1) KYTY_DS_TEXTURE_POOL_MB=N in [Avanzado] extra: the game's own texture streaming budget
	// (convar texturePoolSizeMiBs, 8192 by default; eboot+0xac9ea0 only loads a mip that fits and lowers mips when over).
	// extra= splits at ';', so a convar list cannot be given there: this adds the one convar. Off unless set.
	if (demons) {
		// (texpool-vram 11-23) [G] The game's own streaming budget sized to the PC's video memory, as a native PC port
		// ships it: convar texturePoolSizeMiBs (default written at eboot+0xad4abb in FUN_00ad3070, default 0x2000 = 8192 MiB,
		// the PS5's unified memory). The streamed textures (CTexture::SetCurrentStreamingChunk 0x901330: commit 0x7f9f70
		// op 0, memcpy 0x901459, release op 2; CTexture::Create 0x8fe9de streams the base mips) live in VirtualMemo, and
		// log 130426 shows 3.30 GB committed there of which only ~0.6 GB backs a GPU image (2.10 GB never drawn since
		// loaded). Unset: 3072 MiB with 8 GB of video memory or less (or simular_vram_8gb), 4096 MiB above; "0": the
		// game's 8192; N: N MiB.
		std::string pool_mb = env.Get("KYTY_DS_TEXTURE_POOL_MB");
		const int   vram_gb = s.simulate_vram8 ? 8 : s.simulate_vram6 ? 6 : static_cast<int>((pc.vram + (512ull << 20)) >> 30);
		if (false && pool_mb.empty() && vram_gb > 0) pool_mb = vram_gb <= 8 ? "3072" : "4096";
		// (SPILL2, 11-27) Con KYTY_VRAM_RAM_SPILL=1 en tarjetas de 8 GB o menos: pool del juego 2560 MiB. Ghidra 0xac9d80
		// (releido 11-27): presupuesto = pool<<20 - fijo (mgr+0x286048), min con lo libre de su monton (0x80d540); si no cabe,
		// pasada 1 (orden 0xacc070 modo 3) baja SOLO las texturas con mas mip del pedido (FUN_00901200 tamano actual vs
		// FUN_009015e0 tamano al mip deseado) y para en cuanto cabe; la pasada 2 (todo a mip 0) solo si aun falta. Log
		// 20261127-102325 (pool 8192): nativas 2130 MiB (pico 2418), VRAM 6365-6764 sobre el tope 6451 -> el recolector
		// expulsaba y resubia 228-1928 MiB cada 5 s. Asi es el juego quien deja de subir mips lejanos, como un juego de PC.
		// (POOL8b, 11-27) 2560 -> 2048. Log 20261127-110153 (11 min, 2560): proceso 6621 MiB sobre el tope 6451 = nativas 1858
		// (pico 1970) + VMA 3770 (bufferes del juego 1110, imagenes/RT/FSR4/FG 2346, hueco 252) + plain 292 + driver 699; el
		// recolector siguio ACTIVO (10548 expulsadas, re-subidas 12-36/s). Las nativas son lo unico que el juego baja solo
		// (Ghidra 0xac9d80: pasada 1, mips lejanos primero): -512 MiB de pool deja el uso bajo el tope.
		// (VRAM-VACIADO, 12-10) Optimizado 16 GB / 8 GB: log 20261210-222213-168 (8 GB simulados, pool 2048): lo que crece
		// "fuera de las caches" son las texturas nativas del pool del juego (930 -> 1654 MiB, pico 1718) y el driver
		// (598 -> 1078); uso 7410 sobre 6942. Pool 1536: el juego (0xac9d80, pasada 1) baja antes los mips lejanos.
		// (12-11, el usuario) Quitado: el pool 1536 dejaba borrosas las texturas de cerca. Se queda el de siempre;
		// el vaciado periodico (KYTY_VRAM_VACIADO) sigue.
		if (pool_mb.empty() && vram_gb > 0 && vram_gb <= 8) pool_mb = "2048"; // (12-11, el usuario) 2048 como antes en <= 8 GB; las de cerca no se tocan (KYTY_TEX_CERCA) (2048 emborronaba las de cerca; el juego uso 2,1-2,4 GB con 8192, log 20261127-102325)
		// (POOL8) A/B 20261127-104731 (pool 2560, SPILL apagado): >50 ms 3 en 3375 fotogramas; nativas 955-1284 MiB (antes
		// 2130, pico 2418, con 8192). El emulador lo apunta en su log: [texpool] (textureCache.cpp, primer fotograma).
		if (!pool_mb.empty() && pool_mb != "0") env.Set("KYTY_DS_TEXTURE_POOL_MB", pool_mb);
		if (!pool_mb.empty() && pool_mb != "0") {
			env.AppendConvars("texturePoolSizeMiBs=" + pool_mb);
			std::printf("[texpool] pool de texturas del juego %s MiB (texturePoolSizeMiBs, de fabrica 8192) para %d GB de VRAM\n", pool_mb.c_str(), vram_gb);
		}
		// (TEX-CERCA) KYTY_TEX_CERCA=1: cargas de texturas en vuelo 8 -> 16 (textureMaxLoadsInFlight, Ghidra 0xac9f5f lee
		// *0x2f69d98; convar en FUN_00ad3070 0xad5046, de fabrica 8). Las cercanas van primero en la lista (tex-cerca.h).
		if (env.Get("KYTY_TEX_CERCA") == "1") {
			env.AppendConvars("textureMaxLoadsInFlight=16");
			std::printf("[tex-cerca] textureMaxLoadsInFlight=16 (de fabrica 8)\n");
		}
	}
	// (ibl0) KYTY_DS_IBL_TEMPORAL=0 in [Avanzado] extra: the game's IBL / SSR temporal off (convar r_enableIBLTemporal,
	// render config +0x770). [G] RenderIBL FUN_009d66d0 reads it (with r_iblResolution +0x76c) to alternate the half-width
	// columns frame to frame and blend with the previous frame; the frame setup FUN_00a14886 keeps it only with the
	// game's TAA (r_aaMethod +0xaa0 == 1). The doubled reflection while turning: the reflections' own history. Off unless set.
	if (demons && env.Get("KYTY_DS_IBL_TEMPORAL") == "0") env.AppendConvars("r_enableIBLTemporal=false");
	// (ssr0) KYTY_DS_SSR_OFF=1 in [Avanzado] extra: the game's own SSR off (r_ssrEnableOverrides with no ray: cutoff and
	// length ~0, one iteration). Its normal-mapped blobs move as the camera turns (the "wave" on level floors); with our RT
	// reflections on, ours replaces it (needs KYTY_RT_REFLECTIONS_GUIDE=0: the guide is that SSR). Off unless set.
	if (demons && env.Get("KYTY_DS_SSR_OFF") == "1")
		env.AppendConvars("r_ssrEnableOverrides=true;r_ssrMaxIterations=1;r_ssrMaxRayLength=0.01;r_ssrCutoffDistance=0.01");
	// (VRAM-VACIADO, 12-10) Optimizado 16 GB / 8 GB: vaciado periodico de la VRAM (textureCache.cpp); KYTY_VRAM_VACIADO=0 a mano lo apaga.
	// (12-11) Fuera del bloque "!s.pure_game": log 20261211-004505-717 (sin-tirones con juego_original) no tenia ni el
	// vaciado ni r_projectedDecalEnable=false: ese bloque no corria y el vaciado no se encendia nunca. Es memoria, no un
	// efecto: va en cualquier caso.
	// (LEJANAS-8GB, 12-11, el usuario) sin-tirones con 8 GB o menos: las texturas LEJANAS bajan antes, las de cerca nunca.
	// TexStream (tex-stream.h, Ghidra 0xac5b70 FUN_00ac5b70: trozo deseado de cada textura; +0x12 deseado, +0x13 maximo):
	// solo recorta a las de lejania (maximo - deseado) >= 2-3 trozos y a las no muestreadas; las fijadas (tex+0x6c) y las
	// cercanas siguen a todo detalle; el juego suelta los trozos en la pasada 1 de 0xac9d80 (decommit 0x9014f4).
	// Log 20261211-004505-717: [vram] used sobre el presupuesto en 162 de 401 muestras con TEX_STREAM=0.
	// El pool (2048) y KYTY_TEXTURE_REDUCE no cambian. KYTY_TEX_STREAM=0 a mano lo apaga.
	// (12-11, el usuario) Todas estas optimizaciones de memoria en Souls ligero / ligero+ / Optimizado 16/8 y en el modo
	// grafico Optimizado. Tope de 7168 MiB y texturas lejanas solo con grafica de <= 8 GB; el vaciado siempre en esos modos.
	const bool modo_mem = demons && (s.souls_mode == "sin-tirones" || s.souls_mode == "ligero" || s.souls_mode == "ligero-plus" ||
	                                 s.ps5_mode == "optimizado");
	const int  vgb_mem  = s.simulate_vram8 ? 8 : s.simulate_vram6 ? 6 : static_cast<int>((pc.vram + (512ull << 20)) >> 30);
	if (modo_mem && vgb_mem > 0 && vgb_mem <= 8 && !env.Has("KYTY_VRAM_TOPE_MIB")) env.Set("KYTY_VRAM_TOPE_MIB", "7168");
	if (modo_mem && !env.Has("KYTY_TEX_STREAM")) {
		const int   vgb = vgb_mem;
		const char* ts = std::getenv("KYTY_TEX_STREAM");
		if (vgb > 0 && vgb <= 8) env.Set("KYTY_TEX_STREAM", ts != nullptr && ts[0] == '1' ? "1" : "0"); // (12-11) APAGADO por defecto: bajaba tambien las de cerca
	}
	if (modo_mem && !env.Has("KYTY_VRAM_VACIADO")) {
		const char* vv = std::getenv("KYTY_VRAM_VACIADO");
		env.Set("KYTY_VRAM_VACIADO", vv != nullptr && vv[0] == '1' ? "1" : "0"); // (12-11) APAGADO por defecto: soltaba memoria que la GPU aun leia (device lost a295c99)
	}
	// (rtx1) Reflejos estables / Luz volumetrica Ultra / Sombras mejoradas / Oclusion mejorada (0 = nothing, as before).
	// Last of the convars (they win over Detalle / Sombras / Ajustes del juego); a key the user put in [Avanzado] extra wins.
	if (demons && !s.pure_game) {
		const auto lv  = [](const std::string& v) { return std::clamp(std::atoi(v.c_str()), 0, 4); };
		const auto put = [&](const char* k, const std::string& v) {
			if (s.extra.find(std::string(k) + "=") == std::string::npos) env.Set(k, v);
		};
		// (rtx1b) [L] 20261119-040338: "+r_enableSpotShadows=false" came after ours (gs_spot's default in
		// KYTY_GAME_CONVARS_EXTRA, applied after KYTY_GAME_CONVARS): ours go last of the EXTRA list.
		const auto last_cv = [&](const std::string& cv) {
			const std::string old = env.Get("KYTY_GAME_CONVARS_EXTRA");
			env.Set("KYTY_GAME_CONVARS_EXTRA", old.empty() ? cv : old + ";" + cv);
		};
		// (sintirones) Demon's Souls optimizado: the projected decals (blood, dirt) off, last so it wins.
		if (s.souls_mode == "sin-tirones") last_cv("r_projectedDecalEnable=false");
		const auto rt_refl_on = [&] {
			const std::string r = env.Get("KYTY_RT_REFLECTIONS");
			return !r.empty() && r != "0";
		};
		// Reflejos estables. [L] 20261118-114603 (the game's SSR cut, ours "not guided"): "camera vs G-buffer frame (rtrefl1,
		// fix off): neither 92 of 600" = 15 % of the frames reprojected with another frame's camera, the wave of OUR pass;
		// every test ran with that fix off. [L] 20261118-094400 (the video): "game SSR confident 33-36 %, blobby on level
		// floors 7-15 %" = the GAME's SSR, [G/ISA] CS 9fb5cc274b5e4f82 pc 0xc44: kRTT_SSR read with IMAGE_LOAD at (x>>1,
		// y>>1) (half resolution, point, no filter; 640x360 at a 720p render) behind a 16x16 tile mask, along the
		// normal-mapped G-buffer normal. [G] r_ssrMethod (+0x788) is the engine's own switch: SSRPreRender FUN_009d6030
		// and RenderSSR FUN_009d5120 run only at 1 (HiZ), RenderIBL FUN_009d66d0 takes its no-SSR variant at 0 (Off).
		// (rtx1c) No level turns the game's SSR off any more: r_ssrMethod=Off is global and took the water's reflections
		// with it ([L] 20261119-042737 + the user). Nor does any level raise Reflejos RT's strength / sharpness (Ultra 4 +
		// Maxima looked overdone: "shown 74 %" of floor samples). Per surface, the game's SSR on level non-water floors is
		// already replaced at its share by our flat ray while the guide is on (des-refl2 "flat fix"), which stays on here.
		//   1 Bajo:  rtrefl1: our reflections with the camera of the G-buffer's own frame + the parallax history.
		//   2 Medio: + r_ssrSinglePixelStep=true ([G] +0x78c, a flag of SSRRaymarch's constants: the game's march at
		//            every pixel instead of Hi-Z jumps: fewer stair-steps in its reflection, water included).
		//   3 Alto:  + r_ssrPlaneRejectEnable=true ([G] +0x78e: the game's own rejection of hits on the reflecting plane).
		//   4 Ultra: + Reflejos RT on at Alto (3) if they were off (never above what the user chose).
		// (rtq2) Suelo estable: one instruction of the game's IBL (graphics/shader/recompiler/Rtq2Patch.h).
		if (s.floor_stable == "1") put("KYTY_RTQ2_IBL", "1");
		if (const int r = lv(s.refl_stable); r > 0) {
			put("KYTY_RTREFL1", "1");
			if (r >= 2) last_cv("r_ssrSinglePixelStep=true");
			if (r >= 3) last_cv("r_ssrPlaneRejectEnable=true");
			if (r >= 4 && !rt_refl_on()) put("KYTY_RT_REFLECTIONS", "3");
		}
		// Luz volumetrica Ultra: godrays.cpp level 4 (KYTY_GODRAYS=4 above) + the game's froxel fog (Fog FUN_00994310)
		// denser and more forward-scattering, relative to its own values (rtx1-convars.h).
		if (s.godrays == "4") put("KYTY_RTX1_FOG", "4");
		// Sombras mejoradas: the presets of Ajustes del juego (gs_spot / gs_contact / gs_sun), [G] convars of FUN_00944dc0
		// (r_enableSpotShadows +0xf0, r_contactShadows* +0x91..0x9c, sunShadow* +0xd4..0xec); filtering by ShadowFilterLevel.
		//   1: torch / candle shadows on (the port's default had them off: "+r_enableSpotShadows=false" in every log), contact 0.06
		//   2: + contact 0.10, sun 250 m in 2 cascades (the game's factory cut)
		//   3: + contact 0.30 (thicker, softer edge), sun 400 m in 4 cascades
		//   4: + sun 1000 m in 4 cascades (the game's maximum; CPU: ~+10-15 % shadow draws)
		//   (rtx1b) No shadow filter here (that is Bordes sombras: its own pipeline cache, a cold start).
		static const char* shadow_cv[] = {
		    "",
		    "r_enableSpotShadows=true;r_contactShadowsEnabled=true;r_contactShadowsDistance=0.06",
		    "r_enableSpotShadows=true;r_contactShadowsEnabled=true;r_contactShadowsDistance=0.1;r_virtualGeometryNumShadowCascades=2;"
		    "sunShadowMaxDistance=250;sunShadowCascadeDistance0=40;sunShadowCascadeDistance1=250;sunShadowLightDistance=1000",
		    "r_enableSpotShadows=true;r_contactShadowsEnabled=true;r_contactShadowsDistance=0.3;r_contactShadowsThickness=0.12;"
		    "r_contactShadowsSoftness=0.2;r_virtualGeometryNumShadowCascades=4;sunShadowMaxDistance=400;sunShadowCascadeDistance0=27;"
		    "sunShadowCascadeDistance1=61;sunShadowCascadeDistance2=131;sunShadowCascadeDistance3=400;sunShadowLightDistance=1000",
		    "r_enableSpotShadows=true;r_contactShadowsEnabled=true;r_contactShadowsDistance=0.3;r_contactShadowsThickness=0.12;"
		    "r_contactShadowsSoftness=0.2;r_virtualGeometryNumShadowCascades=4;sunShadowMaxDistance=1000;sunShadowCascadeDistance0=65;"
		    "sunShadowCascadeDistance1=142;sunShadowCascadeDistance2=300;sunShadowCascadeDistance3=1000;sunShadowLightDistance=1000"};
		if (const int sh = lv(s.shadow_rtx); sh > 0) last_cv(shadow_cv[sh]);
		// Oclusion mejorada: the game's ambient shadowing range (gs_ambient Alto / Ultra / Ultra / Extremo) + its SSAO
		// (Gtao_Intensity, Hbao_Radius, Hbao_MaxAOLinearDepth) relative to its own values, live (rtx1-convars.h).
		static const char* ao_cv[] = {"", "r_enableAmbientShadowing=true;r_ambientShadowCutoffDistance=100;r_ambientShadowCutoffFadeDistance=20",
		                              "r_enableAmbientShadowing=true;r_ambientShadowCutoffDistance=250;r_ambientShadowCutoffFadeDistance=40",
		                              "r_enableAmbientShadowing=true;r_ambientShadowCutoffDistance=250;r_ambientShadowCutoffFadeDistance=40",
		                              "r_enableAmbientShadowing=true;r_ambientShadowCutoffDistance=1000;r_ambientShadowCutoffFadeDistance=100"};
		if (const int ao = lv(s.ao_rtx); ao > 0) {
			last_cv(ao_cv[ao]);
			put("KYTY_RTX1_AO", std::to_string(ao));
		}
	}
	// (rtx1b) KYTY_RENDERDOC=1 (rdoc1): no hardware RT. [L] 20261119-041214 ends right after "HWRT: VK_KHR_acceleration_structure
	// + VK_KHR_ray_query enabled": the device with those under RenderDoc does not come up. Reflejos RT at most Alto (3), no
	// hardware fill; every KYTY_HWRT* pass off (each has its screen-space or no-pass fallback).
	if (env.Get("KYTY_RENDERDOC") == "1") {
		for (const char* k: {"KYTY_HWRT", "KYTY_RT_HW_EXPERIMENTAL", "KYTY_RT_REFLECTIONS_HYBRID", "KYTY_HWRT_REFL", "KYTY_HWRT_SHADOW",
		                     "KYTY_HWRT_LIGHTS", "KYTY_HWRT_PARTICLES", "KYTY_HWRT_GI", "KYTY_HWRT_AO", "KYTY_HWRT_CONTACT", "KYTY_HWRT_SOFTSUN",
		                     "KYTY_HWRT_WATER", "KYTY_HWRT_VOLSHADOW", "KYTY_AO_HW"})
			env.Set(k, "0");
		if (const std::string r = env.Get("KYTY_RT_REFLECTIONS"); !r.empty() && std::atoi(r.c_str()) > 3) env.Set("KYTY_RT_REFLECTIONS", "3");
		env.Set("BB_PATHTRACING", "");
	}
	// (11-13) The fire and particle blending as before: with KYTY_FG_PARTICLE_MV=1 the native particle vectors always on
	// (a run came up with KYTY_FG_PARTICLE_NATIVE=0 from outside the settings and ghosting around fire); only an explicit
	// KYTY_FG_PARTICLE_NATIVE in [Avanzado] extra changes it.
	if (env.Get("KYTY_FG_PARTICLE_MV") == "1" && s.extra.find("KYTY_FG_PARTICLE_NATIVE") == std::string::npos)
		env.Set("KYTY_FG_PARTICLE_NATIVE", "1");
	// (10-21) KYTY_DS_VARIABLE_STEP=1: the game's physics at each frame's real time (run-windows.ps1).
	if (demons && env.Get("KYTY_DS_VARIABLE_STEP") == "1" && env.Get("KYTY_GAME_CONVARS").find("physicsUseFixedTimestep") == std::string::npos)
		env.AppendConvars("physicsUseFixedTimestep=false;gameDeltaTimeCorrectionTolorance=0.01");
	if ((vblank > 60 || env.Get("KYTY_DS_VARIABLE_STEP") == "1") && demons &&
	    env.Get("KYTY_GAME_CONVARS").find("gameMinDeltaTime") == std::string::npos)
		env.AppendConvars("gameMinDeltaTime=0.004");
	// The launcher's own environment.
	// (sim-equipo) The test module: CPU (sim-cpus.h), RAM (ram-guard.cpp HoldRamBallast, sim-ram6: a fixed ballast of
	// this PC's RAM less that PC's, locked, so Windows, the programs and the game share that RAM and Windows pages) and VRAM (vma.cpp: that card's budget).
	// (sim-equipo2) A key in extra= wins: these come after extra= is applied and cleared it before.
	const auto sim_set = [&](const char* key, const std::string& value) {
		if (s.extra.find(std::string(key) + "=") == std::string::npos) env.Set(key, value);
	};
	env.Set("KYTY_SIMULATE_VRAM_MB", s.simulate_vram8 ? "8192" : s.simulate_vram6 ? "6144" : ""); // (as the release; sim-vram6: 6144)
	uint64_t vram8_gb = 0;
	{
		// (fork-vram) Our caps of video memory per card, on the fork's own texture collector (KYTY_GC_BUDGET_CAP_MB,
		// textureCache.cpp KytyGcLiveBudgetValue): above it the fork frees textures not in use; nothing is cut or reduced.
		// 8 GB -> 6.3 GB, 10 -> 7.5, 12 -> 10, 16 or more -> 14.5 (as our port). Simulated VRAM counts as the card. extra= can change it.
		// (vram8) Solo se apunta aqui; se junta con KYTY_VRAM_TOPE_MIB / KYTY_VRAM_BUDGET_MB mas abajo (Vram8::MergeCapMb).
		vram8_gb = s.simulate_vram8 ? 8 : s.simulate_vram6 ? 6 : (pc.vram + (512ull << 20)) >> 30;
	}
	if (s.equipo_modesto) { // (calidad-general) the 4-core waits (pocas-cpus.h) and a 4 GB budget for the caches
		sim_set("KYTY_ESPERA_DORMIR", "1");
		sim_set("KYTY_VRAM_BUDGET_MB", "3584");
		std::printf("[calidad] equipo modesto: Muy bajo, 30 fps + frame generation x2 fija, esperas de 4 nucleos, VRAM 3584 MiB\n");
	}
	sim_set("KYTY_SIM_CPUS", s.sim_cpu == "real" ? "" : s.sim_cpu);
	sim_set("KYTY_SIM_CPU_VIEJA", s.sim_cpu_vieja ? "1" : ""); // (cpu-vieja)
	sim_set("KYTY_SIMULATE_RAM_MB", s.sim_ram == "8" ? "8192" : s.sim_ram == "16" ? "16384" : "");
	env.Set("KYTY_UNLOCK_30", "0");
	env.Set("KYTY_VSYNC_LOCK", "");
	env.Set("KYTY_FPS_CAP", "");
	env.Set("KYTY_FLIP_WHEN_READY", "");
	if (s.gsync) {
		env.Set("KYTY_VSYNC_LOCK", "0");
		if (unlocked && !with_fg) {
			env.Set("KYTY_FPS_CAP", s.fps_cap > 0 ? Num(s.fps_cap) : "auto");
			env.Set("KYTY_FLIP_WHEN_READY", "1");
		}
	}
	// (fork) Traído de todojuegos67-bot/kytyps5 (GPL-2). El fork no lee nuestras variables de VRR ni de presupuesto de
	// VRAM; aquí se pasan a las suyas: G-Sync/FreeSync -> KYTY_VRR=1 (videoOut del fork: cada frame se presenta al
	// acabar, como mucho uno por refresco); KYTY_VRAM_TOPE_MIB / KYTY_VRAM_BUDGET_MB (8 GB, equipo modesto, extra=)
	// -> KYTY_GC_BUDGET_CAP_MB (el tope del recolector de texturas del fork). Sin ellas, nada cambia.
	env.Set("KYTY_VRR", s.gsync ? "1" : "");
	if (s.extra.find("KYTY_GC_BUDGET_CAP_MB=") == std::string::npos) {
		uint64_t       card   = Vram8::CardCapMb(vram8_gb);
		// (17/12, el usuario: "ese tope esta bien en 4K; en 1440p debe ser mas bajo") Graficas de 16 GB o mas: el tope segun la
		// resolucion elegida. 4K 14,5 GB (el de siempre), 1440p 11 GB (total <= 12 GB), 1080p o menos 9,5 GB. Las de menos memoria, sin cambios.
		if (vram8_gb >= 16 && card > 0) {
			// (vram-total, 20/12, el usuario: "en 4K el juego nunca debe pasar de 13 GB en total") 4K: 13 GB (antes 14,5).
			const uint64_t by_res = res_out_h >= 2160 ? 13312ull : res_out_h >= 1440 ? 11264ull : 9728ull; // 1440p: 11 GB del colector + FG/SR/swapchain = no pasa de 12 GB (el usuario)
			if (by_res < card) card = by_res;
		}
		const uint64_t tope   = std::strtoull(env.Get("KYTY_VRAM_TOPE_MIB").c_str(), nullptr, 10);
		const uint64_t budget = std::strtoull(env.Get("KYTY_VRAM_BUDGET_MB").c_str(), nullptr, 10);
		const uint64_t cap_mb = Vram8::MergeCapMb(card, tope, budget);
		env.Set("KYTY_GC_BUDGET_CAP_MB", cap_mb > 0 ? std::to_string(cap_mb) : "");
		std::printf("[vram8] tope del colector: %llu MiB (tarjeta %llu GB: %llu; TOPE_MIB %llu; BUDGET_MB %llu)\n",
		            static_cast<unsigned long long>(cap_mb), static_cast<unsigned long long>(vram8_gb),
		            static_cast<unsigned long long>(card), static_cast<unsigned long long>(tope),
		            static_cast<unsigned long long>(budget));
	} else {
		std::printf("[vram8] tope del colector desde extra=: %s MiB\n", env.Get("KYTY_GC_BUDGET_CAP_MB").c_str());
	}
	// (vram-total, 20/12) Tope de la VRAM TOTAL de la tarjeta (el juego + Windows + los demas programas): en 4K la tarjeta
	// llego a ~15 GB entre todos y la GPU se puso lenta (44-56 fps, "cuando la grafica llega a 15 GB empieza a ir mal").
	// 4K 13 GB, 1440p 12 GB, 1080p o menos 9,5 GB, y nunca mas que la tarjeta menos max(1 GiB, 1/8) (8 GB -> 7 GB). El emulador resta
	// lo que usan los demas en cada momento (vma.cpp GetTotalCapLimit). Una clave en extra= manda; =0 lo apaga.
	if (s.extra.find("KYTY_VRAM_TOTAL_MIB=") == std::string::npos) {
		const uint64_t total = VramTotal::LauncherTotalCapMb(vram8_gb, static_cast<uint64_t>(res_out_h > 0 ? res_out_h : 0));
		env.Set("KYTY_VRAM_TOTAL_MIB", total > 0 ? std::to_string(total) : "");
		std::printf("[vram-total] tope de la tarjeta entera: %llu MiB (tarjeta %llu GB, salida %dp)\n",
		            static_cast<unsigned long long>(total), static_cast<unsigned long long>(vram8_gb), static_cast<int>(res_out_h));
	}
	// (texpool-auto, 21/12) Con el tope total, el pool de streaming de texturas del propio juego se ajusta en marcha para que
	// el juego quepa en su tope (textureCache.cpp TexPoolAutoPass, local/texpool-auto.h): baja lo que sobra por la pasada 1
	// del streamer (mips por encima de lo que se pide) y nunca por debajo de 4K 3072, 1440p 2560, 1080p 2048 MiB. El de
	// partida (y techo) es el de siempre: 2048 en tarjetas de 8 GB, el del juego (8192) en las demas. extra= manda; =0 apagado.
	if (demons && s.extra.find("KYTY_DS_TEXPOOL_AUTO=") == std::string::npos)
		env.Set("KYTY_DS_TEXPOOL_AUTO", env.Get("KYTY_VRAM_TOTAL_MIB") == "0" ? "" : "1");
	// (10-23) Controls: keyboard and mouse, the pad's remap. (10-25) A little less sensitivity in 30x2 / 45x2.
	env.Set("KYTY_PAD_MAP", s.pad_map);
	env.Set("KYTY_PAD_DEADZONE", s.pad_deadzone.empty() || s.pad_deadzone == "auto" ? "" : s.pad_deadzone);
	env.Set("KYTY_PAD_FORCE_GENERIC", s.pad_force_generic ? "1" : "");
	env.Set("KYTY_KBM", s.kbm ? "1" : "");
	env.Set("KYTY_KBM_MAP", s.kbm ? s.kbm_map : "");
	const float sens = (s.kbm_sens > 0 ? s.kbm_sens : 1.0f) * (fixed_fg ? 0.92f : 1.0f);
	env.Set("KYTY_KBM_SENS", s.kbm ? Num(sens) : "");
	env.Set("KYTY_KBM_ANTIDZ", s.kbm ? Num(s.kbm_antidz >= 0 ? s.kbm_antidz : 0.15f) : "");
	// (raton3) Native mouse camera by default (yaw and pitch written where the game reads the stick, no stick inertia), as Bloodborne; KYTY_CAM1=0 in the environment: as before.
	if (s.kbm) env.Default("KYTY_CAM1", "1");
	// (raton2) Only when not 1, so a KYTY_CAM1_SENS_X / _Y of the environment still wins at 1.
	if (s.kbm && s.kbm_sens_x > 0 && s.kbm_sens_x != 1.0f) env.Set("KYTY_CAM1_SENS_X", Num(s.kbm_sens_x));
	if (s.kbm && s.kbm_sens_y > 0 && s.kbm_sens_y != 1.0f) env.Set("KYTY_CAM1_SENS_Y", Num(s.kbm_sens_y));
	// (10-28) The launcher's: Camara instantanea, Calibrar camara (once) and the mouse's camera speed (a game convar).
	env.Set("KYTY_KBM_WARP", s.kbm && s.kbm_warp ? "1" : "");
	env.Set("KYTY_KBM_CALIBRATE", s.kbm_calibrate ? "1" : "");
	if (s.kbm_calibrate) env.Set("KYTY_KBM", "1");
	// (step5) The mouse no longer changes the pad: cp11_Setting_CameraSpeed overrode the game's own camera speed option
	// for every input (the user's options save had 5; the convar forced 10: the pad's camera twice as fast with the
	// mouse on), and the eboot's turn-ramp patch (KYTY_KBM_NO_RAMP) also changed the pad's full-tilt turns. Both only
	// on request now: raton_velocidad_camara_forzada other than 0 sets the convar; KYTY_KBM_NO_RAMP=1 in the environment keeps
	// the ramp patch. The mouse's own speed is raton_sensibilidad.
	if ((s.kbm || s.kbm_calibrate) && demons && s.kbm_camera > 0)
		env.AppendConvars("cp11_Setting_CameraSpeed=" + std::to_string(std::clamp(s.kbm_camera, 5, 15)));
	if (s.kbm && std::getenv("KYTY_KBM_NO_RAMP") == nullptr) env.Set("KYTY_KBM_NO_RAMP", "0");
	// The port's own: metrics (the launcher started metricas.ps1; here the in-game panel) and rumble.
	env.Set("KYTY_FPS_HUD", ""); // (ds-pc-port37) Metricas: the emulator launcher's metricas.ps1 window (ds-main); F8 still shows the in-game panel
	env.Set("KYTY_HAPTIC_RUMBLE", s.rumble ? "1" : "0");
	env.Set("KYTY_HAPTIC_RUMBLE_GAIN", Num(s.rumble_gain > 0 ? s.rumble_gain : 4.0f));
	env.Set("KYTY_VOLUMEN_GENERAL", Num(s.volume >= 50.0f && s.volume <= 300.0f ? s.volume : 100.0f));
	plan.env   = env.list;
	plan.ratio = ratio;

	// The command line (config/*.json's, then run-windows.ps1's options).
	auto& a = plan.args;
	a       = {"--screen-width", std::to_string(s.width > 0 ? s.width : 2560), "--screen-height",
	           std::to_string(s.height > 0 ? s.height : 1440), "--console-language", std::to_string(s.language),
	           "--shader-validation", "false", "--shader-log-direction", "Silent", "--printf-direction", "Silent",
	           "--vblank-frequency", std::to_string(vblank), "--present-mode", s.vsync || clasico60 ? "Fifo" : "Immediate"}; // (modo-60) siempre VSync
	if (s.fullscreen) a.emplace_back("--fullscreen");
	// (10-27c) The full screen's output resolution (F1 > Pantalla > Resolucion): the monitor in that mode.
	if (int w = 0, h = 0; s.fullscreen && std::sscanf(s.resolution.c_str(), "%dx%d", &w, &h) == 2 && w > 0 && h > 0)
		plan.env.emplace_back("KYTY_DISPLAY_MODE", std::to_string(w) + "x" + std::to_string(h));
	if (s.hdr) a.emplace_back("--hdr");
	a.emplace_back("--redzone");
	a.emplace_back("--game");
	a.push_back(s.game);
	return plan;
}

bool NeedsRestart(const Settings& l, const Settings& n) {
	// Live: sharpness, the fps cap, metrics and rumble.
	return l.game != n.game || l.language != n.language || l.fullscreen != n.fullscreen || l.resolution != n.resolution ||
	       l.width != n.width ||
	       l.height != n.height || l.hdr != n.hdr || l.vsync != n.vsync || l.gsync != n.gsync ||
	       l.unlock_fps != n.unlock_fps || l.aspect_fit != n.aspect_fit || l.aspect != n.aspect || l.res != n.res ||
	       l.dlss_preset != n.dlss_preset || l.framegen != n.framegen || l.souls_mode != n.souls_mode ||
	       l.antilag_mode != n.antilag_mode || l.antilag_dlssg != n.antilag_dlssg || l.reflex != n.reflex || l.shadows != n.shadows ||
	       l.shadows_far != n.shadows_far || l.draw_far != n.draw_far ||
	       l.detail != n.detail || l.reflections != n.reflections || l.object_fade != n.object_fade || l.aa_sharp != n.aa_sharp ||
	       l.shadow_edges != n.shadow_edges || l.corner_shadow != n.corner_shadow || l.rt_reflections != n.rt_reflections ||
	       l.rt_sun != n.rt_sun || l.rt_fog != n.rt_fog || LampLevel(l) != LampLevel(n) || l.rt_metal != n.rt_metal ||
	       l.rt_ao != n.rt_ao || l.godrays != n.godrays || l.motes != n.motes || l.refl_stable != n.refl_stable || l.floor_stable != n.floor_stable || l.rt_nuevo != n.rt_nuevo || l.shadow_rtx != n.shadow_rtx || l.ao_rtx != n.ao_rtx || l.pure_game != n.pure_game || l.motion_blur != n.motion_blur || l.dof != n.dof || l.vignette != n.vignette ||
	       l.bloom != n.bloom || l.eye_adapt != n.eye_adapt || l.af16 != n.af16 || l.texture_sharpness != n.texture_sharpness ||
	       l.kbm != n.kbm || l.kbm_sens != n.kbm_sens || l.kbm_antidz != n.kbm_antidz || l.kbm_map != n.kbm_map ||
	       l.pad_map != n.pad_map || l.game_settings != n.game_settings || l.kbm_camera != n.kbm_camera || l.kbm_warp != n.kbm_warp || l.ram16_boost != n.ram16_boost || l.perf_pm4_regfile != n.perf_pm4_regfile || l.perf_upload_lanes != n.perf_upload_lanes || l.perf_upload_help != n.perf_upload_help || l.perf_spin_gate != n.perf_spin_gate || l.perf_eager_feedback != n.perf_eager_feedback || l.perf_feedback_batch != n.perf_feedback_batch || l.perf_lane_wide != n.perf_lane_wide || l.profile16 != n.profile16 || l.simulate_ram16 != n.simulate_ram16 ||
	       l.safe_gpu != n.safe_gpu || l.quality != n.quality || l.texture_reduce != n.texture_reduce ||
	       l.simulate_vram8 != n.simulate_vram8 || l.sim_cpu != n.sim_cpu || l.sim_cpu_vieja != n.sim_cpu_vieja || l.sim_ram != n.sim_ram || l.simulate_vram6 != n.simulate_vram6 || l.all_ccds != n.all_ccds || l.shader_turbo != n.shader_turbo || l.extra != n.extra ||
	       l.rt_ss_refl != n.rt_ss_refl || l.path_tracing != n.path_tracing || l.rt_refl_sharp != n.rt_refl_sharp || l.rt_refl_waves != n.rt_refl_waves || l.rt_ssgi != n.rt_ssgi || l.rt_shadows != n.rt_shadows || l.ao != n.ao || l.smoke != n.smoke || l.ibl != n.ibl || l.tess != n.tess ||
	       l.torch != n.torch || l.lens_flare != n.lens_flare || l.rt_hw_exp != n.rt_hw_exp || l.dlss5 != n.dlss5 ||
	       l.dlss5_unsigned != n.dlss5_unsigned || l.dlss5_strength != n.dlss5_strength ||
	       (l.sharpness == "auto") != (n.sharpness == "auto");
}

int FgFijaRitmo(const Settings& s) {
	if (FixedFg(s)) return s.souls_mode == "equilibrado" ? 45 : s.souls_mode == "ligero-plus" || s.souls_mode == "sin-tirones" ? 40 : 30;
	return s.framegen == "amd-45x2" ? 45 : s.framegen == "amd-40x2" ? 40 : s.framegen == "amd-30x2" ? 30 : 0;
}

bool FixedFg(const Settings& s) {
	return s.souls_mode == "ligero" || s.souls_mode == "ligero-plus" || s.souls_mode == "equilibrado" || s.souls_mode == "low" ||
	       s.souls_mode == "sin-tirones"; // (11-22) Demon's Souls optimizado: AMD x2 at 40 too
}

void RtAllOff(Settings* s) {
	s->rt_reflections = s->rt_sun = s->rt_fog = s->rt_particles = s->rt_metal = s->rt_ao = false;
	// (10-28) and the screen-space set / new passes (rt_experimental itself stays as chosen)
	s->rt_ss_refl = s->rt_ssgi = s->rt_shadows = s->ao = s->torch = s->godrays = s->rt_lamps = s->motes = "0";
	s->path_tracing = "0"; // (pt1)
	s->refl_stable = s->shadow_rtx = s->ao_rtx = "0"; // (rtx1)
	s->lens_flare = false;
}

// (calidad-general) Each level below the one above it in what costs GPU / CPU. The values are the port's own levels,
// which write the game's convars of the render-config object q[eboot+0x26d22f0] (registrations FUN_009260b0 /
// FUN_00431500 / FUN_00450a20 / FUN_00958700; read every frame: Distancia +0xc54 FUN_00a11940, Teselado +0x994
// FUN_00a2a8a0, SSR +0x798..+0x7a7 FUN_00933d80, AA +0xab0..+0xac8 TemporalAA FUN_009e8800, sun shadow splits by
// CascadedShadows 0xa11220, IBL: the four kRTT_SpecularIBL targets of FUN_00917c30) and the emulator's (textures,
// filtering, LOD bias). The game's own renderconfigs (app0/misc renderconfig_*.txt) differ only in r_iblResolution,
// the tessellation and r_Wants4K: ps5_perf HalfResX 8/0.04/12/3 WantsHigh, ps5_high Full 18/0.02/15/3 WantsSuperHigh,
// ps5_trinity Full 13/0.04/13/3, ps4_base HalfResX 7/0.05/11/3, ps4_neo HalfResX 5/0.05/9/3; all 2 cascades.
// Rendimiento and Cine are the PS5's own modes: Rendimiento = display mode 3 (the 3D at
// 2560x1440 for a 3840x2160 output, ratio 1.5; detail "alto" = the performance config's IBL HalfX and tessellation
// 8 / 0.04 / 12 / 3), Cine = display mode 4 (the 3D at the output's size; "muy-alto" = the cinematic config's IBL Full,
// tessellation 18 / 0.02 / 15 / 3, 2 cascades to 250 m) (FUN_0090a600's mode tables; ds-settings.cpp's detail table).
const Choice kCalidades[] = {{"extremo", "Extremo"}, {"ultra", "Ultra"}, {"cine", "Cine (modo cinematográfico de PS5)"},
                             {"rendimiento", "Rendimiento (modo rendimiento de PS5)"}, {"optimizado", "Optimizado"},
                             {"bajo", "Bajo"}, {"muy-bajo", "Muy bajo"}};
const int    kCalidadCount = 7;

void ApplyQualityPreset(Settings* s, const std::string& level) {
	struct Q {
		const char* id;
		const char* tex;   // texture_reduce
		const char* dist;  // quality (r_forceViewportHeightForPixelSizeCalc)
		const char* sha;   // shadows (sun distance, ambient / spot / contact)
		const char* det;   // detail (cascades, splits, contact, SSR at Ultra)
		const char* refl;  // reflections (SSR iterations / ray / cutoff)
		const char* fade;  // object fade
		const char* aa;    // TAA sharpening
		const char* ibl;   // IBL resolution
		const char* tess;  // tessellation
		bool        af16;
		const char* texsharp;
		double      ratio; // the upscaler's (3D = output / ratio)
		bool        effects;
	};
	static const Q q[] = {
	    // (sombras-muy-bajo) Muy bajo (and Equipo modesto) take Sombras "Muy bajo"; the others keep Maximo.
	    // (Sombras / Detalle: Maximo / Alto in every level, the game's own: their convars - sun distances +0xd8..+0xec,
	    // cascades +0xa00 - have no confirmed per-frame reader, and every renderconfig of the game keeps 2 cascades.)
	    {"extremo", "0", "ultra", "maximo", "ultra", "ultra", "ultra", "ultra", "completa", "extremo", true, "2", 1.0, true}, // (11-30, el usuario) todo al maximo
	    {"ultra", "0", "ultra", "maximo", "alto", "alto", "alto", "ultra", "mitad", "alto", true, "1", 1.0, true}, // (11-30, el usuario) Reflejos y Desvanecimiento Alto (de serie), Nitidez del AA Ultra, IBL Media, Teselado Alto, sin desenfoque de movimiento
	    {"cine", "0", "standard", "maximo", "alto", "alto", "alto", "normal", "completa", "alto", false, "0", 1.0, true},
	    {"rendimiento", "0", "standard", "maximo", "alto", "alto", "alto", "normal", "mitad", "medio", false, "0", 1.5, true},
	    {"optimizado", "o", "optimizado", "optimizado", "optimizado", "optimizado", "optimizado", "optimizado", "mitad", "bajo", false, "0", 1.72, true}, // (11-30, el usuario) todo en Optimizado (IBL Media y Teselado Bajo: no tienen nivel Optimizado)
	    {"bajo", "o", "low", "maximo", "alto", "optimizado", "optimizado", "normal", "mitad", "bajo", false, "0", 2.0, true},
	    {"muy-bajo", "2", "lowest", "muy-bajo", "alto", "bajo", "bajo", "normal", "mitad", "bajo", false, "0", 3.0, false},
	};
	const Q* p = nullptr;
	for (const auto& x: q)
		if (level == x.id) p = &x;
	if (p == nullptr) return;
	s->calidad           = p->id;
	s->texture_reduce    = p->tex;
	s->quality           = p->dist;
	s->shadows           = p->sha;
	s->detail            = p->det;
	s->reflections       = p->refl;
	s->object_fade       = p->fade;
	s->aa_sharp          = p->aa;
	s->ibl               = p->ibl;
	s->tess              = p->tess;
	s->af16              = p->af16;
	s->texture_sharpness = p->texsharp;
	s->bloom = s->vignette = s->eye_adapt = true;
	s->motion_blur = s->dof = p->effects;
	if (level == "ultra") s->vignette = false; // (11-30 / 12-01, el usuario) Ultra: viñeta quitada
	// (12-10, el usuario) en TODOS los presets: filtrado x16 y texturas extra nitidas siempre; desenfoque de movimiento
	// APAGADO por defecto (12-10 d, el usuario: "no lo quiero tildado"; el jugador puede encenderlo a mano)
	s->motion_blur = false, s->af16 = true, s->texture_sharpness = "2";
	if (level == "extremo") s->vignette = false; // (12-01, el usuario) Extremo: viñeta quitada (profundidad de campo y adaptación de la vista puestas, IBL Alta, Teselado Extremo)
	s->game_settings = "gs_spot=1"; // (as every preset: the game's settings at their defaults, torch shadows off)
	// (11-30, el usuario) La calidad general NO toca el reescalador (DLSS/FSR/XeSS) ni su calidad ni la resolucion 3D:
	// eso lo elige el jugador libremente.
	std::printf("[calidad] %s: texturas %s, distancia %s, sombras %s, detalle %s, reflejos %s, desvanecimiento %s, AA %s, IBL %s, "
	            "teselado %s, filtrado x16 %s, texturas nitidas %s, reescalado %s (sin tocar), efectos %s\n",
	            p->id, p->tex, p->dist, p->sha, p->det, p->refl, p->fade, p->aa, p->ibl, p->tess, "si", "2 (extra nitidas)",
	            s->res.c_str(), p->effects ? "todos" : "sin desenfoque ni profundidad de campo");
	std::fflush(stdout);
}

// ---- (modo-ps5) Los dos modos de la PS5 ----
// [Ghidra] FUN_0090a600 (from FUN_009fe5b0, display mode = 3 unless overridden by DAT_02f14878 / DAT_02f14870) sets
// the game's render / output size per display mode: 1 -> 1600x900 / 1920x1080 (DAT_024f9230 / DAT_024f7810, PS4),
// 3 -> 2560x1440 / 3840x2160 (DAT_024f9550 / DAT_024f4830, PS5 performance, the default), 4 -> 3840x2160 / 3840x2160
// (cinematic, native), 5 -> 2688x1512 / 3840x2160 with the PS5 Pro path flag (DAT_024f6470, uStack_2c = 1: not a base
// PS5 mode). app0/misc renderconfig_ps5_perf.txt: cascades 2, IBL HalfResX, tessellation 8 / 0.04 / 12 / 3,
// r_Wants4K WantsHigh (mode 3), TargetFramesPerSecond 60; renderconfig_ps5_high.txt: cascades 2, IBL Full, 18 / 0.02 /
// 15 / 3, WantsSuperHigh (mode 4), 30. Everything else is the render-config's own init (FUN_00944bc0; sun cascades
// 250 / 2.6 / 8 / 24 / 100 / 900 read through CascadedShadows 0xa11220): in the port, every level "de serie".
// (modo-grafico) Modo grafico: Personalizado + 5 modos (las dos de la PS5 y tres del port). Cada uno fija la 3D (Ps5Fixed3D); ninguno toca reescalador,
// salida, FPS, FG ni Modo Souls.
// (modo-grafico base, 10/12) Cada modo muestra su base (la salida del reescalador): 3D = base / ratio de la calidad.
// (12-10, el usuario) Extremo = el Ultra 2160p de antes (id "ultra" guardado -> "extremo"); Ultra 1440p nuevo = el preset
// del Modo Souls ultra con IBL y teselado en Alto, 3D a 1440.
const Choice kPs5Modes[] = {{"personalizado", "Personalizado"}, {"extremo", "Extremo 2160p"}, {"ultra-1440", "Ultra 1440p"}, {"calidad", "PS5 Calidad 2160p"},
                            {"rendimiento", "PS5 Rendimiento 1440p"}, {"optimizado", "Optimizado"}, {"bajos-recursos", "PC bajos recursos"}};
const int    kPs5ModeCount = 7;

int Ps5RenderHeight(const std::string& mode, int out_h) {
	if (out_h <= 0) out_h = 2160;
	// (12-10 b) Los modos con 3D fija (Ultra 1440p, Rendimiento 1440, ...) nunca por encima de la suya.
	if (const int f = Ps5Fixed3D(mode); f > 0) return std::min(out_h, f);
	if (mode != "rendimiento") return out_h; // (Calidad: display mode 4, the 3D at the output's size)
	// 2160 / 1.5 = 1440 (display mode 3); the game's render size takes 720 lines at least (demonsSoulsRenderSize.cpp).
	return std::clamp(static_cast<int>(std::lround(out_h / 1.5)), std::min(720, out_h), out_h);
}

int Ps5Fixed3D(const std::string& mode) {
	// (modo-grafico 3d, el usuario) Ultra 4K (nunca por debajo de PS5 Calidad), Calidad 4K, Rendimiento 1440, Optimizado 1080,
	// PC bajos recursos 720. Los recursos del juego estan hechos para 3840x2160 (MaxRenderHeight): 2160 es el techo.
	return mode == "extremo" || mode == "calidad" ? 2160 : mode == "rendimiento" || mode == "ultra-1440" ? 1440 : 0;
	// (12-10 c, el usuario) Optimizado y PC bajos recursos NO tocan la resolucion (3D 0: la elige el jugador en el lanzador o en el menu).
}

std::string Ps5ModeLabel(const std::string& mode) { // (modo-grafico manda) el nombre del modo para overlay / metricas
	for (int i = 1; i < kPs5ModeCount; i++)
		if (mode == kPs5Modes[i].id) return kPs5Modes[i].label;
	return {};
}

bool SoulsOwnResolution(const std::string& souls_mode) {
	return souls_mode == "ligero" || souls_mode == "ligero-plus" || souls_mode == "equilibrado" || souls_mode == "sin-tirones" || souls_mode == "low";
}

std::string Ps5DefaultResolution(const std::string& mode) {
	// (12-10 e, el usuario) Resolucion de salida que pone el lanzador AL ELEGIR el modo (despues el jugador la cambia y se respeta)
	if (mode == "extremo" || mode == "calidad") return "3840x2160";
	if (mode == "ultra-1440" || mode == "rendimiento") return "2560x1440";
	if (mode == "optimizado") return "2560x1440"; // (12-10 f, el usuario) Optimizado 1440p
	if (mode == "bajos-recursos") return "1920x1080";
	if (mode == "souls:equilibrado") return "2560x1440"; // (12-10 g) Souls equilibrado 1440p
	if (mode.rfind("souls:", 0) == 0 && SoulsOwnResolution(mode.substr(6))) return "1920x1080"; // (12-10 f) Souls ligero / Optimizado 16 GB / 8 GB
	return {};
}

std::string Ps5PickResolution(const std::string& want, const std::vector<std::string>& modes) {
	// La pedida si la pantalla la ofrece (DSR/VSR incluidos); si no, la mayor 16:9 disponible por debajo; si no hay
	// ninguna por debajo, la mayor disponible. Lista vacia (sin datos del monitor): la pedida.
	int ww = 0, wh = 0;
	if (want.empty() || modes.empty() || std::sscanf(want.c_str(), "%dx%d", &ww, &wh) != 2) return want;
	std::string below, any;
	int         bh = 0, ah = 0;
	for (const auto& m: modes) {
		int w = 0, h = 0;
		if (std::sscanf(m.c_str(), "%dx%d", &w, &h) != 2) continue;
		if (w == ww && h == wh) return want;
		if (w * 9 != h * 16) continue;
		if (h <= wh && h > bh) bh = h, below = m;
		if (h > ah) ah = h, any = m;
	}
	return !below.empty() ? below : !any.empty() ? any : want;
}

std::string Ps5BaseResolution(const std::string& mode) {
	switch (Ps5Fixed3D(mode)) {
		case 2160: return "3840x2160";
		case 1440: return "2560x1440";
		case 1080: return "1920x1080";
		case 720: return "1280x720";
		default: return {};
	}
}

int Fixed3DAt(const Settings& s, int out_h, bool* limited) {
	if (limited != nullptr) *limited = false;
	if (s.render3d <= 0) return 0;
	// (modo-grafico 4k, 09/12) Sin recortar a la salida de pantalla: con modo grafico el frame del juego tras su
	// reescalador es siempre 3840x2160 (ModeGameOutputHeight), asi que la 3D del modo (720-2160) nunca pasa de el.
	// (modo-grafico base, 10/12) La base del modo es SIEMPRE la suya (nunca recortada a la pantalla); como mucho 2160.
	(void)out_h;
	const int cap = 2160;
	if (s.render3d > cap) {
		if (limited != nullptr) *limited = true;
		return cap;
	}
	return s.render3d;
}

void Res3DChosen(Settings* s, const std::string& old_res, const char* where) {
	if (s->res == old_res || s->render3d <= 0) return;
	// La calidad del reescalador NO cambia la 3D del modo (el reescalador solo sube de la 3D a la salida); elegir una altura
	// 3D propia (los modos "juego-*" sin reescalador, "ps5-rendimiento") es la 3D a mano: el modo pasa a Personalizado.
	const bool by_hand = std::strncmp(s->res.c_str(), "juego-", 6) == 0 || s->res == "ps5-rendimiento";
	if (by_hand) {
		std::printf("[modo-ps5] %s: reescalado %s -> %s = 3D a mano: 3D fija %d -> 0 (modo grafico -> Personalizado)\n", where,
		            old_res.c_str(), s->res.c_str(), s->render3d);
		s->render3d = 0;
	} else {
		std::printf("[modo-ps5] %s: reescalador %s -> %s; la 3D del modo (%dp) se queda, el reescalador sube de ella a la salida\n", where,
		            old_res.c_str(), s->res.c_str(), s->render3d);
	}
	std::fflush(stdout);
}

namespace {
// The fields each mode sets: one table for ApplyPs5Mode and for Ps5ModeOf (what is set is what is compared). Ids of
// kTextureReduce, kShadows, kShadowFarLevels, kQualities, kFarLevels, kDetails, kReflections (also the fade's), kIbl, kTess.
struct Ps5Values {
	const char* id;
	const char* tex, *shadows, *shadows_far, *quality, *draw_far, *detail, *reflections, *ibl, *tess, *fade;
	bool        blur_dof; // desenfoque de movimiento y profundidad de campo (bloom, vineta y adaptacion siempre encendidos)
	bool        ultra;    // Ultra: ademas filtrado x16 y texturas nitidas ("1": por textura, sin la niebla; "2" afila tambien la niebla)
	bool        ps5;      // PS5 Calidad / Rendimiento: ademas lo de la PS5 (AA, filtrado y los extras sin equivalente apagados)
};
constexpr Ps5Values kPs5[] = {
    {"extremo", "completo", "maximo", "extremo", "ultra", "ultra", "ultra", "ultra", "completa", "extremo", "ultra", true, true, false},
    // (12-10, el usuario) Ultra 1440p = el preset del Modo Souls ultra (ApplyPreset "ultra": texturas Maximo, distancia
    // standard, sombras maximo, detalle muy alto, reflejos y desvanecimiento alto; alli IBL "mitad" y teselado "medio")
    // con IBL y teselado en Alto. Sin tocar reescalador ni resolucion de pantalla.
    {"ultra-1440", "0", "maximo", "", "ultra", "ultra", "muy-alto", "alto", "completa", "alto", "alto", true, true, false},
    {"calidad", "0", "maximo", "", "ultra", "ultra", "muy-alto", "alto", "completa", "alto", "alto", true, false, true},
    {"rendimiento", "0", "maximo", "", "ultra", "ultra", "alto", "alto", "mitad", "medio", "alto", true, false, true},
    // (12-11, el usuario) Optimizado = los ajustes de Souls ligero / Optimizado 16/8 (su captura): texturas Maximo, sombras
    // cercanas y lejanas Medio, distancia cercana Alto, lejana Ultra, detalle y reflejos Optimizado, IBL Media, teselado Bajo.
    {"optimizado", "1", "medio", "alto", "ultra", "ultra", "optimizado", "optimizado", "mitad", "bajo", "normal", true, false, false},
    {"bajos-recursos", "1", "bajo", "bajo", "low", "ultra", "bajo", "bajo", "baja", "no", "bajo", false, false, false},
};
const Ps5Values* Ps5Find(const std::string& id) {
	for (const auto& p: kPs5)
		if (id == p.id) return &p;
	return nullptr;
}
bool Ps5Matches(const Settings& s, const Ps5Values& p) {
	const auto z = [](const std::string& v) { return v.empty() || v == "0"; };
	const bool base = s.ibl == p.ibl && s.tess == p.tess && s.texture_reduce == p.tex && s.quality == p.quality && s.shadows == p.shadows &&
	                  s.shadows_far == p.shadows_far && s.draw_far == p.draw_far && s.detail == p.detail && s.reflections == p.reflections &&
	                  s.object_fade == p.fade && s.dof == p.blur_dof && s.vignette && s.bloom && s.eye_adapt &&
	                  s.af16 && s.texture_sharpness == "2"; // (12-10, el usuario) en todos los modos: x16, extra nitidas (el desenfoque lo elige el jugador)
	if (!base) return false;
	if (p.ultra) return s.aa_sharp == "alto";
	if (!p.ps5) return true;
	return s.aa_sharp == "normal" && !s.rt_reflections && z(s.rt_ss_refl) && !s.rt_particles &&
	       z(s.rt_lamps) && z(s.godrays) && z(s.ao) && z(s.torch) && !s.lens_flare; // (modo-ps5 2) solo lo que el menu apaga al momento (LiveRtOff)
}
} // namespace

// (modo-grafico manda, 12-10) Log 20261210-015554-218: lanzador "modo calidad (4K)" y en el juego Personalizado (overlay y
// menu): Ps5Matches fallaba por un valor que el jugador no toco (IBL/teselado resueltos por la salida 1440, reescalador...).
// Ahora el modo elegido (modo_grafico) manda: Ps5ModeOf lo devuelve tal cual; solo pasa a Personalizado cuando el jugador
// cambia una fila de calidad grafica y ya no casa con el modo (Ps5TrackEdits). Reescalador / calidad / salida: libres.
std::string Ps5ModeOf(const Settings& s) {
	const Ps5Values* p = Ps5Find(s.ps5_mode);
	return p != nullptr ? std::string(p->id) : std::string("personalizado");
}

namespace {
std::string Ps5QualitySig(const Settings& s) {
	std::string g;
	for (const std::string* v: {&s.ibl, &s.tess, &s.texture_reduce, &s.quality, &s.shadows, &s.shadows_far, &s.draw_far, &s.detail,
	                            &s.reflections, &s.object_fade, &s.texture_sharpness, &s.aa_sharp, &s.rt_ss_refl, &s.rt_lamps, &s.godrays,
	                            &s.ao, &s.torch})
		g += *v + "|";
	for (const bool b: {s.dof, s.vignette, s.bloom, s.eye_adapt, s.af16, s.rt_reflections, s.rt_particles, s.lens_flare})
		g += b ? '1' : '0';
	return g;
}
} // namespace

void Ps5TrackEdits(Settings* s, const char* where) {
	struct Seen {
		const Settings* who;
		std::string     mode, sig;
	};
	static std::vector<Seen> seen;
	const std::string        sig = Ps5QualitySig(*s);
	Seen*                    e   = nullptr;
	for (auto& x: seen)
		if (x.who == s) e = &x;
	if (e == nullptr) {
		seen.push_back({s, s->ps5_mode, sig});
		return;
	}
	if (e->mode == s->ps5_mode && e->sig != sig && Ps5Find(s->ps5_mode) != nullptr && !Ps5Matches(*s, *Ps5Find(s->ps5_mode))) {
		std::printf("[modo-ps5] %s: fila de calidad grafica cambiada a mano: modo %s -> personalizado\n", where, s->ps5_mode.c_str());
		std::fflush(stdout);
		s->ps5_mode = "personalizado";
		s->render3d = 0; // (12-17) sin la 3D/salida del modo anterior: salida = la resolucion elegida
	}
	e->mode = s->ps5_mode, e->sig = sig;
}

void ApplyPs5Mode(Settings* s, const std::string& mode, const char* where) {
	const std::string before = SettingsText(*s);
	const std::string was    = Ps5ModeOf(*s);
	const int         r3d_was = s->render3d;
	s->ps5_mode              = mode;
	if (const Ps5Values* p = Ps5Find(mode); p != nullptr) {
		// (reescalado del jugador) el modo grafico no toca reescalador, 3D, salida, FPS, FG ni Modo Souls
		s->texture_reduce = p->tex;
		s->shadows        = p->shadows;
		s->shadows_far    = p->shadows_far;
		s->quality        = p->quality;
		s->draw_far       = p->draw_far;
		s->detail         = p->detail;
		s->reflections    = p->reflections;
		s->ibl            = p->ibl;
		s->tess           = p->tess;
		s->object_fade    = p->fade;
		s->dof         = p->blur_dof;
		// (12-10, el usuario) en TODOS los modos: filtrado x16 y texturas extra nitidas siempre; desenfoque APAGADO (12-10 d)
		s->motion_blur = false, s->af16 = true, s->texture_sharpness = "2";
		s->vignette = s->bloom = s->eye_adapt = true;
		if (p->ultra) s->aa_sharp = "alto"; // (Nitidez AA "alto": "ultra" da halos en bordes)
		if (p->ps5) {
			s->aa_sharp          = "normal"; // de serie (the game's TAA sharpening)
			// (modo-ps5 2) sin equivalente en la PS5 y apagados al momento (PortLive::rt_off, LiveRtOff): solo en los modos PS5;
			// en Ultra, Optimizado y PC bajos recursos los extras se quedan como los tenga el jugador.
			s->rt_reflections = s->rt_particles = s->lens_flare = false;
			s->rt_ss_refl = s->rt_lamps = s->godrays = s->ao = s->torch = "0";
		}
		s->render3d = Ps5Fixed3D(mode); // (modo-grafico 3d) la 3D fija del modo; el reescalador sigue siendo el del jugador
	} else {
		s->render3d = 0; // (12-17) Personalizado: nada de la 3D fija del modo anterior
	}
	const auto kv = [](const std::string& text) {
		std::map<std::string, std::string> m;
		std::istringstream                 in(text);
		for (std::string l; std::getline(in, l);)
			if (!l.empty() && l[0] != ';' && l[0] != '[')
				if (const auto eq = l.find('='); eq != std::string::npos) m[l.substr(0, eq)] = l.substr(eq + 1);
		return m;
	};
	const auto  a = kv(before), b = kv(SettingsText(*s));
	std::string diff;
	for (const auto& [k, val]: b)
		if (const auto it = a.find(k); it == a.end() || it->second != val) diff += " " + k + ": " + (it == a.end() ? "-" : it->second) + " -> " + val + ";";
	const auto r3d = [](int h) { return h > 0 ? std::to_string(h) + "p fija" : std::string("la de la calidad del reescalador"); };
	std::printf("[aplicar-resumen] preset modo grafico %s -> %s (%s); 3D %s -> %s; reescalador del jugador (sin cambio), sin tope de FPS; "
	            "valores antes -> despues:%s\n", was.c_str(), mode.c_str(), where, r3d(r3d_was).c_str(), r3d(s->render3d).c_str(),
	            diff.empty() ? " ninguno" : diff.c_str());
	// (modo-ps5 3) Lo elegido tiene que quedar elegido: Ps5ModeOf vuelve a casar con el modo, o el menu lo pintaria Personalizado.
	const std::string now = Ps5ModeOf(*s);
	std::printf("[modo-ps5] %s: elegido %s -> Ps5ModeOf=%s (%s); detalle=%s reflejos=%s sombras=%s distancia=%s ibl=%s teselado=%s\n", where,
	            mode.c_str(), now.c_str(), now == mode ? "ok, se queda elegido" : "NO casa: se veria Personalizado", s->detail.c_str(),
	            s->reflections.c_str(), s->shadows.c_str(), s->quality.c_str(), s->ibl.c_str(), s->tess.c_str());
	if (Ps5Find(mode) != nullptr && s->souls_mode != "ninguno")
		std::printf("[modo-ps5] conflicto: Modo Souls %s puesto; los graficos son los del modo PS5 %s (manda sobre los del Modo Souls), "
		            "FPS y frame generation siguen siendo los del Modo Souls\n", s->souls_mode.c_str(), mode.c_str());
	std::fflush(stdout);
}

void ApplyPreset(Settings* s, const std::string& preset) {
	// Launcher-souls.ps1 (10-27): Set-PresetMax / Light / Ultra / Extreme / LowProfile and Souls equilibrado's handler.
	const auto max = [&]() {
		s->texture_reduce = "0";
		s->quality        = "standard";
		s->shadows        = "maximo";
		s->detail         = "alto";
		s->aa_sharp       = "normal";
		s->object_fade    = "alto";
		s->reflections    = "alto";
	};
	const auto post_on = [&]() { s->motion_blur = false, s->dof = s->vignette = s->bloom = s->eye_adapt = true; };
	s->rt_light          = "0"; // (10-26) gone
	s->ambient_occlusion = "0";
	s->game_settings = "gs_spot=1"; // (11-28) en todos los modos: ajustes del juego predeterminados, sombras de antorchas No
	if (preset == "ligero" || preset == "ligero-plus") {
		// Set-PresetLight; FSR Calidad recommended (10-25); sharpness 75 %.
		// (11-12) the user's screenshot: Texturas Medio, Distancia Alto, Sombras Alto, Detalle Alto (PS5 performance),
		// Filtrado x16, Texturas extra nitidas, Reflejos / Desvanecimiento Normal, Nitidez del AA Alto.
		// (11-12) the user's second screenshot: Texturas Medio, Distancia Maximo, Sombras Medio, Detalle Normal, x16,
		// extra sharp, Reflejos / Desvanecimiento Normal, AA Alto; motion blur off, DoF / bloom / vignette / eye adaptation on.
		s->texture_reduce    = "1";
		s->quality           = "high"; // (11-12) fourth screenshot: Distancia Alto, Detalle Normal, Desvanecimiento Normal,
		s->shadows           = "medio";  // Texturas nitidas, AA Normal (de serie), Teselado Bajo
		s->detail            = "normal";
		s->af16              = true;
		s->texture_sharpness = "1";
		s->aa_sharp          = "normal";
		s->object_fade       = "normal";
		s->reflections       = "normal";
		s->motion_blur = false;
		s->dof = s->bloom = s->vignette = s->eye_adapt = true;
		s->res            = "fsr4-calidad"; // (11-11) FSR 4 Calidad by default (was FSR 3.1 Calidad)
		s->pure_game      = false;          // (rtq2) no preset turns on Juego original (it turned Suelo estable / RT nuevos off)
		s->sharpness      = "0.75";
		s->fullscreen     = true;           // (11-12) 1080p by default in Souls ligero / ligero +
		s->resolution     = "1920x1080";
	} else if (preset == "equilibrado") {
		// (10-25) The user's capture: DLSS Calidad (K), sharpness 100 %, textures Maximo, distance and shadows Alto, Detail
		// High, Reflections / Object Fade High, AA Sharpness High, x16, extra sharp textures, all the post-processing.
		max();
		s->quality           = "high";
		s->shadows           = "alto";
		s->aa_sharp          = "alto";
		s->af16              = true;
		s->texture_sharpness = "2";
		post_on();
		s->sharpness = "1";
		s->res       = "fsr4-calidad"; // (11-11) FSR 4 Calidad (was DLSS Calidad K) and Juego original
		s->dlss_preset = "K";
		s->pure_game = false; // (rtq2) no preset turns on Juego original
	} else if (preset == "ultra") {
		max();
		s->res = "fsr4-calidad"; // (11-11) FSR 4 Calidad by default, and Juego original
		s->pure_game = false; // (rtq2) no preset turns on Juego original
		s->detail   = "muy-alto";
		s->aa_sharp = "ultra"; // (10-23) costs nothing
	} else if (preset == "extremo") {
		max();
		s->detail      = "ultra";
		s->reflections = "ultra";
		s->object_fade = "ultra";
		s->aa_sharp    = "ultra";
		s->af16        = true;
		if (s->texture_sharpness == "0") s->texture_sharpness = "1";
	} else if (preset == "sin-tirones") {
		// (sintirones) Ultra-like image with what loads the render thread trimmed: the projected decals off (convar in ApplyEnv:
		// ~4860 of ~11000 draws a frame at 1-1, measured 45 -> 60 fps there), object fade / reflections Normal (fewer far
		// objects and passes), tessellation Bajo (below), no motion blur; textures, shadows and distance kept high.
		max();
		s->shadows     = "alto";
		s->detail      = "alto";
		s->object_fade = "normal";
		s->reflections = "normal";
		s->af16        = true;
		post_on();
		s->motion_blur = false;
		// (11-22) 1080p with FSR 4 Calidad by default (changeable by hand afterwards).
		s->res        = "fsr4-calidad";
		s->fullscreen = true;
		s->resolution = "1920x1080";
		// (11-22) The user's own settings for this mode: Juego original on, extra sharp textures, Teselado Medio (below).
		s->texture_sharpness = "2";
		s->pure_game   = true;
		// (11-22 04:34) The user's screenshot of the mode: Texturas Medio, Distancia Alto (the rest as above).
		s->texture_reduce = "1";
		s->quality        = "high";
		// (11-22) and his in-game settings, sharpness and smoke (his settings.ini of 11-22 04:00).
		s->sharpness     = "0.75";
		s->game_settings = "gs_spot=1"; // (11-28) todo predeterminado menos sombras de antorchas No, en todos los modos
		s->smoke         = "1";
	} else if (preset == "low") {
		// Set-PresetLowProfile: 900p-ish with FSR Calidad, everything low; what costs nearly nothing at its best.
		s->texture_reduce    = "2";
		s->quality           = "high";
		s->shadows           = "medio";
		s->detail            = "bajo";
		s->reflections       = "bajo";
		s->object_fade       = "bajo";
		s->aa_sharp          = "bajo";
		s->af16              = true;
		if (s->texture_sharpness == "0") s->texture_sharpness = "1";
		post_on();
		s->res       = "fsr-calidad";
		s->sharpness = "1";
	} else {
		max();
	}
	// (11-12) Ultra and Extremo: 1440p by default (changeable by hand afterwards).
	// (12-10 f/g, el usuario) Souls ligero / Optimizado 16 GB / 8 GB 1080p, Souls equilibrado 1440p, por defecto; sin 3D fija de modo grafico.
	if (SoulsOwnResolution(preset)) {
		s->fullscreen = true;
		s->resolution = preset == "equilibrado" ? "2560x1440" : "1920x1080";
		s->render3d   = 0;
	}
	// (12-10, el usuario) Souls ligero / equilibrado / Optimizado 16 GB / 8 GB: Distancia de dibujado lejana Ultra (fundido 35):
	// con la baja los objetos lejanos aparecian/desaparecian en el fundido (el parpadeo). Manda sobre Desvanecimiento.
	if (preset == "ligero" || preset == "ligero-plus" || preset == "equilibrado" || preset == "sin-tirones") s->draw_far = "ultra";
	// (12-11, el usuario) Toda la distancia de dibujado en Ultra en todos los presets menos PC bajos recursos.
	if (preset == "ligero" || preset == "ligero-plus" || preset == "equilibrado" || preset == "sin-tirones" || preset == "ultra") s->quality = "ultra";
	if (preset == "ultra" || preset == "extremo") {
		s->fullscreen = true;
		s->resolution = "2560x1440";
	}
	// (11-12) IBL and tessellation: Extremo at Alto + Completa; every other mode at the PS5 performance mode (mitad + medio).
	if (preset == "extremo") {
		s->ibl  = "completa";
		s->tess = "alto";
	} else {
		s->ibl  = "mitad";
		s->tess = (preset == "ligero" || preset == "ligero-plus") ? "bajo" : "medio"; // (11-22) sin-tirones: Medio, the user's choice // (11-12) ligero / + : Teselado Bajo
	}
	// (10-28, the emulator launcher's rule) Every mode / preset: every RT effect No (Reflejos RT, Luz RT, Luz volumetrica,
	// Oclusion ambiental, Luz de antorchas RT, Destellos de lente, Sombras RT and the hardware rows); enabled by hand after.
	RtAllOff(s);
	// (11-26, el usuario) Souls ligero, ligero + y Optimizado: los ajustes de su lanzador de hoy (settings.ini 11-26 00:02),
	// 1080p con FSR 4 Calidad por defecto.
	if (preset == "ligero" || preset == "ligero-plus" || preset == "sin-tirones") {
		s->fullscreen        = true;
		s->resolution        = "1920x1080";
		s->res               = "fsr4-calidad";
		s->sharpness         = "0.75";
		s->ibl               = "mitad";
		s->tess              = "bajo"; // (12-11, captura del usuario) Teselado Bajo
		s->texture_reduce    = "1"; // (12-11 08:28, el usuario) Medio siempre en Souls ligero / ligero+ / Optimizado 16 GB-8 GB ("en medio se veia bien")
		s->quality           = "ultra"; // (12-11, el usuario) distancia de dibujado cercana en Ultra (todos los modos menos PC bajos recursos)
		s->shadows           = "medio"; // (12-11) Sombras cercanas Medio
		s->shadows_far       = "alto"; // (12-11, el usuario) Sombras lejanas Alto (Medio: bandas de cascada en la muralla)
		s->draw_far          = "ultra"; // (12-10) Distancia lejana Ultra
		s->detail            = "optimizado";
		s->reflections       = "optimizado";
		s->object_fade       = "normal";
		s->aa_sharp          = "optimizado";
		s->shadow_edges      = "0";
		s->corner_shadow     = "0";
		s->motion_blur       = false;
		s->dof = s->vignette = s->bloom = s->eye_adapt = true;
		s->af16              = true;
		s->texture_sharpness = "2";
		s->pure_game         = true;
		s->smoke             = "1";
		s->game_settings     = "gs_spot=1"; // (11-28) todo predeterminado menos sombras de antorchas No, en todos los modos
	}
}


int ModeMaxOutputHeight(const Settings& s) {
	// (17/12, el usuario: "tiene que elegir la que le pones siempre; uso DSR") Sin tope: la resolucion elegida manda
	// siempre (pantalla y salida del reescalador), en todos los modos. Los modos solo ponen su resolucion al elegirlos.
	if (true) return 0;
	// (12-10 f, el usuario: "lo UNICO que va a 4K es Extremo y PS5 Calidad") Tope de salida de cada modo: nada (resolucion
	// guardada, escritorio 4K / DSR, KYTY_OUTPUT_MAX_HEIGHT, logica Souls / DLSS) los sube; por debajo, la del jugador.
	if (s.souls_mode == "equilibrado") return 1440; // (12-10 g, el usuario) Souls equilibrado 1440p
	if (SoulsOwnResolution(s.souls_mode)) return 1080;
	if (s.ps5_mode == "bajos-recursos") return 1080;
	if (s.ps5_mode == "optimizado" || s.ps5_mode == "ultra-1440" || s.ps5_mode == "rendimiento") return 1440;
	return 0;
}

void CapModeResolution(Settings* s) {
	const int cap = ModeMaxOutputHeight(*s);
	if (cap <= 0) return;
	const std::string to = cap == 1080 ? "1920x1080" : "2560x1440";
	int w = 0, h = 0;
	if (s->fullscreen && (std::sscanf(s->resolution.c_str(), "%dx%d", &w, &h) != 2 || h > cap)) {
		std::printf("[modo-resolucion] modo %s: resolucion %s por encima del tope del modo -> %s\n",
		            SoulsOwnResolution(s->souls_mode) ? ("souls " + s->souls_mode).c_str() : s->ps5_mode.c_str(), s->resolution.c_str(), to.c_str());
		s->resolution = to;
	}
	if (s->height > cap) s->width = cap == 1080 ? 1920 : 2560, s->height = cap;
}

int OutputHeight(const Settings& s, const PcInfo& pc) {
	int out_h = s.fullscreen && pc.screen_h > 0 ? pc.screen_h : (s.height > 0 ? s.height : 1440);
	if (int w = 0, h = 0; s.fullscreen && std::sscanf(s.resolution.c_str(), "%dx%d", &w, &h) == 2 && h > 0) out_h = h;
	if (const int cap = ModeMaxOutputHeight(s); cap > 0) out_h = std::min(out_h, cap); // (12-10 f)
	return out_h;
}

const char* CineAutoReason(const Settings& s, const PcInfo& pc) {
	if (const char* v = std::getenv("KYTY_CINE_AUTO"); v != nullptr && v[0] == '0') return nullptr;
	const std::string mode = Ps5ModeOf(s);
	if (mode == "extremo") return "Modo grafico Extremo";
	if (mode == "calidad") return "Modo grafico PS5 Calidad (cinematografico)";
	if (s.souls_mode == "extremo") return "Modo Souls extremo";
	// Los modos pensados para rendimiento se quedan en el modo rendimiento del juego aunque la salida sea 4K.
	if (mode == "rendimiento" || mode == "optimizado" || mode == "bajos-recursos" || FixedFg(s) || SoulsOwnResolution(s.souls_mode))
		return nullptr;
	if (OutputHeight(s, pc) >= 2160) return "salida 4K (2160p)";
	return nullptr;
}

void SetQualityForOutput(Settings* s, int out_h) {
	s->ibl  = out_h >= 2160 ? "completa" : "mitad";
	s->tess = out_h >= 2160 ? "alto" : "medio";
}

void ResolveQualityAuto(Settings* s, const PcInfo& pc) {
	const int out_h = OutputHeight(*s, pc);
	if (s->ibl.empty()) s->ibl = out_h >= 2160 ? "completa" : "mitad";
	if (s->tess.empty()) s->tess = out_h >= 2160 ? "alto" : "medio";
}

std::string LampLevel(const Settings& s) {
	if (s.rt_lamps == "0" || s.rt_lamps == "1" || s.rt_lamps == "2" || s.rt_lamps == "3") return s.rt_lamps;
	return s.rt_particles ? "2" : "0";
}

int LiveRtOff(const Settings& l, const Settings& n) {
	int        mask = 0;
	const auto on   = [](const std::string& v) { return !v.empty() && v != "0"; };
	// (10-28) The RT reflections pass is the screen-space Reflejos RT and the hardware one (rt_experimental) together.
	const auto refl = [&](const Settings& x) { return !x.pure_game && (on(x.rt_ss_refl) || (x.rt_reflections && x.rt_hw_exp)); };
	const auto lamp = [&](const Settings& x) { return !x.pure_game && x.rt_hw_exp && LampLevel(x) != "0"; };
	if (refl(l) && !refl(n)) mask |= 1;
	if (lamp(l) && !lamp(n)) mask |= 2;
	if (on(l.godrays) && (!on(n.godrays) || n.pure_game)) mask |= 4;
	if (on(l.ao) && (!on(n.ao) || n.pure_game)) mask |= 8;
	if (on(l.torch) && (!on(n.torch) || n.pure_game)) mask |= 16;
	if (l.lens_flare && (!n.lens_flare || n.pure_game)) mask |= 32;
	// Sombras RT: the sun pass also gives Luz volumetrica its sun, and holds the hardware sun: off live only when neither stays.
	const bool sun_hw = l.rt_sun && l.rt_hw_exp;
	if (on(l.rt_shadows) && (!on(n.rt_shadows) || n.pure_game) && !sun_hw && (!on(l.godrays) || (mask & 4) != 0)) mask |= 64;
	return l.pure_game ? 0 : mask;
}

// ---- (10-28) The Configurador's hardware-tier table ----
//
// Calibration (the owner's logs, RTX 5080 16 GB + Ryzen 9 9950X3D + 64 GB, 4K output, everything at its maximum, Detalle
// Ultra / Muy alto): the [fps] lines' mean frame time (median of each session):
//   DLSS 1/3 (0.92 Mpx rendered), no RT: 13.2 ms;   DLSS 1/2 (2.07 Mpx), no RT: 10.3-13.8 ms;
//   DLSS 1/1.333 (4.67 Mpx), no RT: 17.8 ms;          DLSS 1/3 + RT reflections: 13.5-17.2 ms;
//   DLSS 1/1.333 + RT reflections: 17.3-26 ms;         + Antorchas: +2-3 ms GPU (HWRTLIGHTS 1.3-5.1 ms);
//   Luz volumetrica 0.07-0.19 ms (GODRAYS), RT reflections pass 0.4 ms at 1/3 and 1.3-1.9 ms at 1/1.333 (+0.3 ms BLAS
//   build, +~2 ms on the render thread), VRAM 6-7 GB without RT, 10-12 GB with it.
// Fitted: frame ms = cpu_base + gpu_ms_per_mpx * Mpx (+ RT costs). For the 5080 + 9950X3D: cpu_base 9.5 ms (below ~1 Mpx
// the game is CPU bound at 11-13 ms), 1.9 ms per rendered megapixel; RT reflections 2.5 ms + 0.3 ms/Mpx; Antorchas 2.5 ms;
// Luz volumetrica 0.2 ms. The target is a mean of 14.5 ms or less (~69 FPS mean: 60 or more in the heavier places).
// Other graphics cards: gpu_ms_per_mpx scaled by 100 / their raster score (the 5080 = 100), the RT costs by
// 100 / (score * rt factor); other CPUs: cpu_base * 100 / their score.
namespace {

struct GpuTier {
	const char* key;   // upper-case substring of the name
	int         score; // raster vs the RTX 5080 = 100
	double      rt;    // ray tracing factor (RTX 40/50 = 1)
};

const GpuTier kGpuTiers[] = {
    // NVIDIA RTX 50
    {"RTX 5090", 140, 1.0}, {"RTX 5080", 100, 1.0}, {"RTX 5070 TI", 85, 1.0}, {"RTX 5070", 68, 1.0}, {"RTX 5060 TI", 48, 1.0}, {"RTX 5060", 38, 1.0},
    {"RTX 5050", 28, 1.0},
    // RTX 40
    {"RTX 4090", 125, 1.0}, {"RTX 4080 SUPER", 92, 1.0}, {"RTX 4080", 90, 1.0}, {"RTX 4070 TI SUPER", 78, 1.0}, {"RTX 4070 TI", 72, 1.0},
    {"RTX 4070 SUPER", 65, 1.0}, {"RTX 4070", 55, 1.0}, {"RTX 4060 TI", 40, 1.0}, {"RTX 4060", 32, 1.0}, {"RTX 4050", 24, 1.0},
    // RTX 30
    {"RTX 3090 TI", 70, 0.8}, {"RTX 3090", 62, 0.8}, {"RTX 3080 TI", 60, 0.8}, {"RTX 3080", 55, 0.8}, {"RTX 3070 TI", 45, 0.8},
    {"RTX 3070", 42, 0.8}, {"RTX 3060 TI", 36, 0.8}, {"RTX 3060", 28, 0.8}, {"RTX 3050", 15, 0.8},
    // RTX 20
    {"RTX 2080 TI", 40, 0.6}, {"RTX 2080 SUPER", 33, 0.6}, {"RTX 2080", 31, 0.6}, {"RTX 2070 SUPER", 29, 0.6}, {"RTX 2070", 26, 0.6},
    {"RTX 2060 SUPER", 24, 0.6}, {"RTX 2060", 20, 0.6}, {"GTX 16", 14, 0.0},
    // AMD RX 9000 / 7000 / 6000
    {"RX 9070 XT", 85, 0.8}, {"RX 9070", 75, 0.8}, {"RX 9060 XT", 42, 0.8}, {"RX 9060", 36, 0.8},
    {"RX 7900 XTX", 95, 0.55}, {"RX 7900 XT", 82, 0.55}, {"RX 7900 GRE", 68, 0.55}, {"RX 7800 XT", 60, 0.55}, {"RX 7700 XT", 50, 0.55},
    {"RX 7700", 46, 0.55}, {"RX 7600 XT", 32, 0.55}, {"RX 7600", 30, 0.55},
    {"RX 6950 XT", 62, 0.4}, {"RX 6900 XT", 58, 0.4}, {"RX 6800 XT", 55, 0.4}, {"RX 6800", 48, 0.4}, {"RX 6750 XT", 40, 0.4},
    {"RX 6700 XT", 38, 0.4}, {"RX 6700", 35, 0.4}, {"RX 6650 XT", 30, 0.4}, {"RX 6600 XT", 29, 0.4}, {"RX 6600", 25, 0.4},
    {"RX 6500", 12, 0.3}, {"RX 6400", 9, 0.3},
    // Intel Arc
    {"B580", 33, 0.6}, {"B570", 28, 0.6}, {"A770", 28, 0.6}, {"A750", 25, 0.6}, {"A580", 20, 0.6}, {"A380", 8, 0.5}, {"A310", 6, 0.5},
};

std::string Upper(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
	return s;
}

// Raster score (5080 = 100) and RT factor; unknown cards by their video memory.
void GpuScore(const PcInfo& pc, int* score, double* rt, std::string* how) {
	const std::string up = Upper(pc.gpu);
	for (const auto& g: kGpuTiers) {
		if (up.find(g.key) != std::string::npos) {
			*score = g.score;
			*rt    = g.rt;
			*how   = g.key;
			return;
		}
	}
	const int gb = static_cast<int>((pc.vram + (512ull << 20)) >> 30);
	*rt          = up.find("RTX") != std::string::npos ? 0.6 : 0.4;
	*score       = gb >= 16 ? 50 : gb >= 12 ? 35 : gb >= 8 ? 22 : 10;
	*how         = "VRAM " + std::to_string(gb) + " GB";
}

// CPU score (Ryzen 9 9950X3D = 100): the emulator's frame is mostly the CPU below ~1 Mpx.
int CpuScore(const PcInfo& pc, std::string* cls) {
	const std::string up = Upper(pc.cpu);
	const auto has = [&](const char* k) { return up.find(k) != std::string::npos; };
	int score = 0;
	if (has("X3D") && (has(" 9") || has(" 7"))) score = 100, *cls = "Ryzen X3D (7000 / 9000)";
	else if (has("X3D")) score = 85, *cls = "Ryzen X3D (5000)";
	else if (has("RYZEN") && (has(" 9 9") || has(" 7 9") || has(" 5 9") || has(" 9 7") || has(" 7 7") || has(" 5 7"))) score = 88, *cls = "Ryzen 7000 / 9000";
	else if (has("ULTRA") || has("I9-14") || has("I7-14") || has("I9-13") || has("I7-13")) score = 88, *cls = "Intel 13.a / 14.a gen. / Core Ultra";
	else if (has("RYZEN") && (has(" 5 5") || has(" 7 5") || has(" 9 5"))) score = 75, *cls = "Ryzen 5000";
	else if (has("I5-14") || has("I5-13") || has("-12")) score = 75, *cls = "Intel 12.a-14.a gen.";
	else if (has("RYZEN") && (has(" 3") || has(" 5 3") || has(" 7 3") || has(" 9 3"))) score = 60, *cls = "Ryzen 3000";
	else if (has("-11") || has("-10")) score = 60, *cls = "Intel 10.a / 11.a gen.";
	else score = 55, *cls = "otro";
	if (pc.cpu_cores > 0 && pc.cpu_cores < 6) score = score * 8 / 10;
	return score;
}

char g_fmt[64];
const char* F1(double v) {
	std::snprintf(g_fmt, sizeof(g_fmt), "%.0f", v);
	return g_fmt;
}

} // namespace

std::vector<std::string> Optimize(const PcInfo& pc, Settings* s) {
	std::vector<std::string> why;
	int         gpu = 0;
	double      rtf = 0;
	std::string gpu_how, cpu_how;
	GpuScore(pc, &gpu, &rtf, &gpu_how);
	const int    cpu   = CpuScore(pc, &cpu_how);
	const int    vram  = static_cast<int>((pc.vram + (512ull << 20)) >> 30);
	const double base  = 9.5 * 100.0 / std::max(cpu, 20);
	const double k     = 1.9 * 100.0 / std::max(gpu, 4);
	const double rtk   = rtf > 0 ? 100.0 / (std::max(gpu, 4) * rtf) : 1e9;
	const double target = 14.5;
	// The output: the chosen full-screen resolution, else the monitor's (else 1440p).
	int out_w = pc.screen_w > 0 ? pc.screen_w : 2560, out_h = pc.screen_h > 0 ? pc.screen_h : 1440;
	if (int w = 0, h = 0; s->fullscreen && std::sscanf(s->resolution.c_str(), "%dx%d", &w, &h) == 2 && w > 0 && h > 0) out_w = w, out_h = h;
	const double out_mpx = out_w * static_cast<double>(out_h) / 1e6;
	const char*  up_kind = pc.nvidia ? "dlss" : (Upper(pc.gpu).find("ARC") != std::string::npos ? "xess" : "fsr");

	// The upscaler mode: the best image (lowest ratio, from native AA) whose frame fits without ray tracing.
	std::vector<const ResMode*> modes;
	for (int i = 0; i < kResModeCount; i++)
		if (std::strcmp(kResModes[i].upscaler, up_kind) == 0 && std::strcmp(kResModes[i].id, "fsr-900") != 0) modes.push_back(&kResModes[i]);
	std::sort(modes.begin(), modes.end(), [](const ResMode* a, const ResMode* b) { return a->value < b->value; });
	const ResMode* pick = modes.empty() ? &kResModes[0] : modes.back();
	double         ms   = 0;
	for (const ResMode* m: modes) {
		const double mpx = out_mpx / (m->value * m->value);
		ms               = base + k * mpx;
		if (ms <= target) {
			pick = m;
			break;
		}
	}
	const double mpx = out_mpx / (pick->value * pick->value);
	ms               = base + k * mpx;
	// Too slow even at the lowest: the game's own detail down (~15 % of the GPU each step).
	double detail_scale = 1.0;
	std::string detail  = gpu >= 80 ? "ultra" : gpu >= 55 ? "muy-alto" : gpu >= 30 ? "alto" : gpu >= 18 ? "normal" : "bajo";
	if (ms > target && detail != "bajo") {
		detail       = gpu >= 30 ? "normal" : "bajo";
		detail_scale = 0.75;
		ms           = base + k * mpx * detail_scale;
	}
	s->souls_mode = "ninguno";
	s->res        = pick->id;
	s->dlss_preset = pc.nvidia ? "K" : s->dlss_preset;
	s->sharpness   = pick->value >= 1.7 ? "0.5" : "0.25";
	s->detail      = detail;
	// Video memory: textures (6-7 GB used without RT at 4K on the 5080, 10-12 GB with it).
	s->texture_reduce = vram >= 12 ? "0" : vram >= 10 ? "h" : vram >= 8 ? "1" : "2";
	s->reflections    = gpu >= 80 ? "ultra" : gpu >= 30 ? "alto" : "normal";
	s->object_fade    = gpu >= 80 ? "ultra" : gpu >= 30 ? "alto" : "normal";
	s->aa_sharp       = "ultra"; // (free)
	s->shadows        = gpu >= 40 ? "maximo" : gpu >= 25 ? "alto" : "medio";
	s->shadow_edges   = gpu >= 30 ? "1" : "0"; // (Alta: almost free)
	s->quality        = cpu >= 85 ? "standard" : cpu >= 70 ? "high" : "low"; // draw distance: the CPU
	s->af16           = gpu >= 18;
	s->texture_sharpness = "1";
	s->dof = s->vignette = s->bloom = s->eye_adapt = true;
	s->motion_blur = false; // (12-10 d) desenfoque apagado por defecto
	s->pure_game = false;
	// The RAM (16 GB or less: the launcher's 16 GB profile; textures and distance at most Alto).
	s->ram16_boost = false; // (11-13) option removed
	if (s->ram16_boost) {
		if (s->texture_reduce == "0") s->texture_reduce = "h";
		if (s->quality == "standard") s->quality = "high";
	}
	// Ray tracing: what still fits, in this order: reflections, Luz volumetrica, Antorchas.
	RtAllOff(s);
	s->rt_lamps = "0";
	s->godrays  = "0";
	// (10-28, the emulator launcher's rule) The Configurador's tiers leave every RT effect at No: the user turns them on by hand.
	(void)rtk;
	// (i18n) The lines in the menu language: each template translated whole (I18n::T), then filled in.
	const auto label = [](const Choice* items, int count, const std::string& id) {
		for (int i = 0; i < count; i++)
			if (id == items[i].id) return I18n::T(items[i].label);
		return I18n::T(items[0].label);
	};
	const auto fmt = [](const char* es, auto... args) {
		char buf[512];
		std::snprintf(buf, sizeof(buf), I18n::T(es), args...);
		return std::string(buf);
	};
	why.push_back(fmt("Gráfica: %s (potencia %d de 100; RTX 5080 = 100). Procesador: %s (%d de 100).", I18n::T(gpu_how.c_str()), gpu,
	                  I18n::T(cpu_how.c_str()), cpu));
	why.push_back(fmt("Reescalado: %s a %dx%d (el 3D a %dx%d).", I18n::T(pick->label), out_w, out_h, static_cast<int>(out_w / pick->value),
	                  static_cast<int>(out_h / pick->value)));
	why.push_back(fmt("Detalle %s, texturas %s (%d GB de VRAM), sombras %s, distancia %s (según el procesador), filtrado x16 %s.",
	                  label(kDetails, kDetailCount, s->detail), label(kTextureReduce, kTextureReduceCount, s->texture_reduce), static_cast<int>(vram),
	                  label(kShadows, kShadowCount, s->shadows), label(kQualities, kQualityCount, s->quality), I18n::T(s->af16 ? "sí" : "no")));
	std::string rt = I18n::T("Ray tracing: ");
	if (!s->rt_reflections && s->godrays == "0" && s->rt_lamps == "0" && s->rt_shadows == "0" && s->torch == "0" && !s->lens_flare &&
	    s->rt_ss_refl == "0")
		rt += I18n::T("desactivado (no cabe a 60 FPS en este equipo).");
	else {
		if (s->rt_ss_refl != "0") rt += std::string(I18n::T("reflejos RT bajos")) + "; ";
		if (s->rt_shadows != "0") rt += std::string(I18n::T("sombras RT bajas")) + "; ";
		if (s->rt_reflections) rt += std::string(I18n::T("reflejos RT por hardware")) + "; ";
		if (s->godrays != "0") rt += std::string(I18n::T(s->godrays == "2" ? "luz volumétrica media" : "luz volumétrica baja")) + "; ";
		rt.resize(rt.size() - 2);
		rt += ".";
	}
	why.push_back(rt);
	if (s->ram16_boost) why.push_back(fmt("RAM %d GB: activadas las mejoras para equipos de 16 GB (perfil de memoria); texturas y distancia como mucho en Alto.", static_cast<int>(pc.ram_gb)));
	else why.push_back(fmt("RAM %d GB: no hacen falta las mejoras para equipos de 16 GB.", static_cast<int>(pc.ram_gb)));
	const double fps = 1000.0 / ms;
	std::string  exp = fmt("Esperado: unos %s FPS de media", F1(fps));
	if (pc.refresh_hz >= 100 && fps < pc.refresh_hz * 0.9) exp += fmt(" (tu monitor va a %d Hz: la frame generation de Gráficos puede llenarlo)", static_cast<int>(pc.refresh_hz));
	if (base > target) exp += I18n::T(". Tu procesador limita: por debajo de 60 FPS en las zonas pesadas aunque bajes gráficos");
	why.push_back(exp + I18n::T(". Es una estimación: puedes cambiar cualquier opción en F1."));
	return why;
}

} // namespace Port

// (cpu5-hibrido) La deteccion de la topologia, la ultima (windows.h).
#define CPU5_HIBRIDO_IMPL
#include "local/cpu5-hibrido.h"
#define CPUAUTO_IMPL
#include "local/cpu-auto.h"
