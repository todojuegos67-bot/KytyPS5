// Marvel's Wolverine PC port: settings.ini and the launch (wv-settings.h).
#include "port-wolv/wv-settings.h"

#include <cstdio>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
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
    {"KYTY_WOLV_RES3D_EXACT", "1"}, // Resolucion 3D exacta: tabla DRS reescrita con el WxH pedido (res3dGuard.cpp)
    {"KYTY_READY_PANEL_SECONDS", "6"}, // "Shaders listos" goes away 6 s after the precompile ends
    // GPU hang (ErrorDeviceLost, build 965edcf, wolverine-1.log): the first unfinished tick held the material draws of mesh
    // shader c8202066634a4c62; of their pixel shaders only 35bc2895dbbfa229 has an unbounded loop (noise octaves,
    // "for (i = 0; i < u32(material_cb[s31 * 16 + 0x184]); i++)"): a bad float there loops ~4e9 times per pixel -> TDR.
    // The loop guard caps that shader's loop-exit decisions per invocation (legit runs: <= 32 light bits + a few
    // octaves) and logs "[loop-guard] shader 35bc2895dbbfa229 tripped" if it ever happens. KYTY_WOLV_LOOP_GUARD=0 removes it.
};
// The shaders guarded when KYTY_WOLV_LOOP_GUARD=1 (KYTY_LOOP_GUARD_HASHES / KYTY_LOOP_GUARD_LIMIT, LoopGuard.h).
// a27bb60b3a21db3c / 1ca15ea9516b599e (CS, BVH, devlost-4c4d2dd): their only loop walks a tree to the root,
// "do { i = (parent[i] >> 3) & 0x7ffffff; depth++; } while (i != 0)" (buffer_load_dword idxen + v_bfe_u32 3,27 +
// s_branch back). A tree built from bad keys has a cycle -> endless loop -> TDR. Legit depth: Morton-key LBVH
// (380b6ffba703cef1, 96-bit keys) stays < ~200 levels; 4096 never trips on a valid tree.
// 7e7bc09f4cadad5d (CS, prefijo por bloques con decoupled look-back, wolverine.log 1c7fc84 escena nocturna): el
// indice de bloque sale de buffer_atomic_add en el contador (off 0) que pone a 0 4e71522e8bee1279 junto a las
// banderas (idxen offset:16); cada bloque espera "while (flag[b-64+lane] == 0)" con buffer_load glc dlc y s_branch
// atras sin limite. Si una bandera no se escribe nunca (fuera del rango ligado -> lectura 0, o no limpiada) la ola
// gira para siempre -> TDR. Con el tope sale con lo leido (prefijo de ese fotograma incorrecto, sin cuelgue).
// Legitimo: la espera a un predecesor son cientos de sondeos; 16384 no salta en partida normal.
// Topes (12/12, TDR c101800 con a27bb60b ya saltando): el tope es por invocacion, pero cada vuelta es una carga
// dependiente; 4096 x todos los hilos x 11 dispatches + 16384 sondeos en el look-back suman segundos -> TDR igual.
// Cadena = constructor BVH de PSR (libreria de ray tracing de Sony, eboot: psr_single_pass_scan_uint32,
// psr_morton_build_qbvh_hierarchy_*, psr_collapse_to_qbvh_*; pases RayTracingUpdate 0x3ee7640 /
// RayTracingLateBVHRefit 0x3ee8280). 380b6ffb es Karras con claves de 96 bits: en un arbol valido el prefijo comun
// crece estrictamente hacia abajo -> profundidad <= 97, asi que 128 no salta nunca con datos buenos.
// 380b6ffb: 3 busquedas (exponencial + 2 binarias) <= ~32 vueltas cada una; la exponencial no termina si s22
// desborda a 0 (cuenta basura) -> 256. 7e7bc09f: espera legitima = trabajo de un bloque anterior (cientos) -> 1024.
static const char* const kLoopGuardHashes =
    "35bc2895dbbfa229,a27bb60b3a21db3c,1ca15ea9516b599e,7e7bc09f4cadad5d,380b6ffba703cef1";
static const char* const kLoopGuardLimit = "65536/35bc2895dbbfa229:256/a27bb60b3a21db3c:128/1ca15ea9516b599e:128/"
                                           "7e7bc09f4cadad5d:1024/380b6ffba703cef1:256";
// KYTY_WOLV_SKIP_LBVH_CHAIN=1 (apagado por defecto): no ejecuta la cadena del BVH (limpieza, scan, sort, LBVH,
// colapso). El ray tracing (reflejos/sombras/RTAO) traza contra lo que quede en ese bufer (arbol del fotograma
// anterior o vacio): reflejos RT ausentes o desfasados, sin cuelgue por recorrer un arbol roto.
static const char* const kLbvhChain =
    "4e71522e8bee1279,7e7bc09f4cadad5d,fb5ee753d43f3f0b,380b6ffba703cef1,a27bb60b3a21db3c,1ca15ea9516b599e";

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
// The FSR one also sets Frank v0.5.1's own switch (KYTY_FSR3_FG=1: on at start; toggled in game from the F1 menu, "Juego" tab; F8 is the metrics panel). "No": KYTY_FSR3_FG=0.
const FrameGenTech kFrameGenTechs[] = {
    {"no", "Desactivada", nullptr, 0, false},
    {"dlss", "NVIDIA DLSS Frame Generation", "dlssg", 6, true},
    {"fsr", "AMD FSR Frame Generation", "fsr3", 4, false},
};
const int kFrameGenTechCount = static_cast<int>(sizeof(kFrameGenTechs) / sizeof(kFrameGenTechs[0]));
static const char* const kEnvFgBackend = "KYTY_FRAMEGEN_BACKEND";
static const char* const kEnvFgCount   = "KYTY_FRAMEGEN";
static const char* const kEnvSharpness = "KYTY_UPSCALE_SHARPNESS";

// ---- Imagen (commandline.txt of the game folder) ----
// Source (Ghidra, eboot PPSA03671 v01.001.005; /home/claude/wolv/INFORME-AJUSTES.md, all_defaults.txt):
//  - FUN_0397cba0 reads <game>/commandline.txt; FUN_039dc500 (at start only) applies each `{ Seccion.Campo=valor }`
//    through FUN_03a147b0 (section and field looked up by CRC32).
//  - Defaults from the setter FUN_043f4710. Rows 1, 2 and 9 have the game's own Fidelity / Performance values
//    (ImpostorHQDistScaleFidelity 1 / ...Performance 0.5, HibernateInstRadiusFactor 140 / ...60Hz 100,
//    LocalLightSSSPerfModeOffset "Perf mode will subtract 0.25"): Alto = Fidelity, Medio = Performance.
//  - The other rows: Alto and Medio = the game's default value; Ultra, Bajo and Minimo are our proposal.
//  - Types (all_defaults.txt): 08 float (written with a decimal point), 06 int32 / 02 uint32 (whole numbers):
//    GeometryStreamingBudget uint32, ModelGeomLodStreamInstPercent and MaxInstDestructableShadowCast int32, the rest float.
// Levels:             Ultra      Alto (PS5 Calidad)  Medio (PS5 Rendimiento)  Bajo (Optimizado)  Minimo (modo Bajo)
static const char* const kRtQualityImpostor[kLevelCount] = {"1024.0", "1024.0", "768.0", "512.0", "384.0"};
const char* const kLevelIds[kLevelCount]   = {"ultra", "alto", "medio", "bajo", "minimo"};
const char* const kLevelNames[kLevelCount] = {"Ultra", "Alto", "Medio", "Bajo", "Mínimo"};
const ImageRow    kImageRows[kImageRowCount] = {
    {"dist_modelos_lejanos", "Distancia de modelos lejanos", "Hasta dónde se ven en alta calidad los modelos lejanos. Más alto: más detalle a lo lejos.",
     {"Render.ImpostorHQDistScaleFidelity", "Render.ImpostorHQDistScalePerformance"},
     {"1.5", "1.0", "0.5", "0.4", "0.25"}, {"x1.5", "x1", "x0.5", "x0.4", "x0.25"}},
    {"radio_objetos", "Radio de objetos visibles", "Radio alrededor de la cámara en el que se dibujan objetos. Más alto: más objetos, más CPU.",
     {"Render.HibernateInstRadiusFactor", "Render.HibernateInstRadiusFactor60Hz"},
     {"180.0", "140.0", "100.0", "85.0", "60.0"}, {"180", "140", "100", "85", "60"}},
    {"distancia_dibujado", "Distancia de dibujado", "Distancia máxima de los objetos cercanos. Más baja: más FPS si el procesador va justo.",
     {"Render.HibernateInstDrawDistance", nullptr},
     {"2048.0", "1536.0", "1536.0", "1280.0", "1024.0"}, {"2048", "1536", "1536", "1280", "1024"}},
    {"distancia_lejana", "Distancia de dibujado lejana", "Distancia máxima de los objetos lejanos. Más baja: menos objetos a lo lejos, más FPS.",
     {"Render.HibernateInstLongDrawDistance", nullptr},
     {"6144.0", "5120.0", "5120.0", "4096.0", "3072.0"}, {"6144", "5120", "5120", "4096", "3072"}},
    {"memoria_geometria", "Memoria de geometría", "Memoria para cargar modelos detallados. Más: menos cambios de detalle a la vista, más RAM.",
     {"Render.GeometryStreamingBudget", nullptr},
     {"536870912", "369098752", "369098752", "369098752", "268435456"}, {"512 MB", "352 MB", "352 MB", "352 MB", "256 MB"}},
    {"detalle_geometria", "Detalle de geometría cargado", "Cuánto detalle de los modelos se carga. Más alto: más nítido de cerca, más memoria.",
     {"Render.ModelGeomLodStreamInstPercent", nullptr},
     {"75", "50", "50", "45", "35"}, {"75 %", "50 %", "50 %", "45 %", "35 %"}},
    {"desvanecido_objetos", "Desvanecido de objetos", "Distancia a la que los objetos pequeños se desvanecen. Más alto: aparecen menos de golpe.",
     {"Render.ModelAutoFadeReferenceDistance", nullptr},
     {"400.0", "320.0", "320.0", "280.0", "220.0"}, {"400", "320", "320", "280", "220"}},
    {"desvanecido_personajes", "Desvanecido de personajes", "Distancia a la que los personajes lejanos se desvanecen. Más alto: se ven más lejos.",
     {"Render.ModelCharacterAutoFadeDistance", nullptr},
     {"260.0", "200.0", "200.0", "170.0", "130.0"}, {"260", "200", "200", "170", "130"}},
    {"sombras_contacto", "Sombras de contacto de luces", "Sombras finas de las luces cercanas. Más bajo: menos alcance, más FPS en la GPU.",
     {"Render.LocalLightSSSPerfModeOffset", nullptr},
     {"0.0", "0.0", "-0.25", "-0.35", "-0.5"}, {"0", "0", "-0.25", "-0.35", "-0.5"}},
    {"sombras_rompibles", "Sombras de objetos rompibles", "Cuántos objetos rompibles proyectan sombra a la vez. Más bajo: más FPS en peleas.",
     {"Render.MaxInstDestructableShadowCast", nullptr},
     {"32", "16", "16", "12", "8"}, {"32", "16", "16", "12", "8"}},
    {"alcance_rt_objetos", "Alcance RT de objetos", "Hasta dónde entran los objetos en el ray tracing del juego. Más alto: más reflejos, más GPU.",
     {"RayTracingSettings.ModelRadiusScale", nullptr},
     {"450.0", "300.0", "300.0", "300.0", "300.0"}, {"450", "300", "300", "300", "300"}}, // min = game's 300: lower leaves objects out of the BVH (dark patches)
    {"alcance_rt_escenario", "Alcance RT del escenario", "Hasta dónde entra el escenario en el ray tracing del juego. Más alto: más detalle, más GPU.",
     {"RayTracingSettings.HibernateRadiusScale", nullptr},
     {"750.0", "500.0", "500.0", "500.0", "500.0"}, {"750", "500", "500", "500", "500"}}, // min = game's 500 (same reason)
    // Calidad del ray tracing: RayTracingSettings.GlossThreshold (game 0.44; surfaces less glossy than it get no RT reflection
    // ray: higher = fewer traced pixels) + ImpostorBVHStreamDist (game 1024: distant impostors kept in the BVH) from the
    // table kRtQualityImpostor (GameSettingsSpec). Never below the BVH minimums (ModelRadiusScale 300 / Hibernate 500).
    {"calidad_rt", "Calidad del ray tracing", "Cuántas superficies y cuánta distancia traza el RT del juego. Más bajo: menos coste de RT, más FPS.",
     {"RayTracingSettings.GlossThreshold", nullptr},
     {"0.40", "0.44", "0.50", "0.58", "0.68"}, {"Ultra", "Alto", "Medio", "Bajo", "Mínimo"}},
    // ---- PerfSpec: the values the game itself changes between Fidelity and Performance ----
    // configs/system/system_PerfSpecs.config (asset 0x813f05645a095881, d/0/config +10238940, 628 bytes, DAT1 51bbb8a5):
    //  kPS5_30 (Fidelity) sets nothing (every field at its default), kPS5_60 (Performance) only GeometryLodScaleMultiplier=0.75.
    // Defaults (Ghidra FUN_02aadb00, per-field reset of the PerfSpec type): every multiplier 1.0, CsmLodCountBias 0, clouds on.
    // FUN_02407440 copies the chosen spec to: 0x0beab5a8 Geometry / 0x0beab5ac General LOD (read by ~35 render sites, live),
    // PlayerSettings 0x0a917ea8 +0x118 Csm bias, +0x11c shadow dist, +0x120 vol. fog, +0x130/+0x134/+0x138 weather; FUN_024058a0
    // (hook 0x0bdfa5b8, called by the atmosphere blend FUN_03ebe330) multiplies the atmosphere settings by them.
    // "PerfSpec.X" is not a commandline.txt section: kernel/gameSettingsGuard.cpp writes these addresses directly.
    // Alto = Fidelity, Medio = Performance (the game's values); Ultra, Bajo, Minimo: our proposal.
    {"lod_geometria", "Nivel de detalle de geometría", "Distancia a la que los modelos bajan de detalle. Lo que cambia el juego entre sus modos.",
     {"PerfSpec.GeometryLodScaleMultiplier", nullptr},
     {"1.5", "1.0", "0.75", "0.65", "0.5"}, {"x1.5", "x1", "x0.75", "x0.65", "x0.5"}},
    {"lod_general", "Nivel de detalle general", "Detalle a distancia de todo lo que no es geometría (efectos, vegetación...). Más alto: más GPU.",
     {"PerfSpec.GeneralLodScaleMultiplier", nullptr},
     {"1.5", "1.0", "1.0", "0.85", "0.6"}, {"x1.5", "x1", "x1", "x0.85", "x0.6"}},
    {"cascadas_sombras", "Cascadas de sombras", "Cascadas de sombras del sol que se quitan. 0: todas (máximo del juego). Más: más FPS.",
     {"PerfSpec.CsmLodCountBias", nullptr},
     {"0", "0", "0", "1", "2"}, {"-0", "-0", "-0", "-1", "-2"}},
    {"distancia_sombras", "Distancia de sombras", "Hasta dónde se dibujan las sombras. Más alto: sombras más lejos, más GPU.",
     {"PerfSpec.ShadowDrawDistMultiplier", nullptr},
     {"1.5", "1.0", "1.0", "0.85", "0.6"}, {"x1.5", "x1", "x1", "x0.85", "x0.6"}},
    {"niebla_volumetrica", "Distancia de niebla volumétrica", "Alcance de la niebla y los haces de luz. Más alto: más profundidad, más GPU.",
     {"PerfSpec.VolumetricFarDistanceMultiplier", nullptr},
     {"1.5", "1.0", "1.0", "0.85", "0.6"}, {"x1.5", "x1", "x1", "x0.85", "x0.6"}},
    {"salpicaduras_lluvia", "Salpicaduras de lluvia", "Distancia de las salpicaduras sobre superficies mojadas. Más alto: más efectos.",
     {"PerfSpec.WeatherVFXSplashRangeMultiplier", nullptr},
     {"1.5", "1.0", "1.0", "0.85", "0.6"}, {"x1.5", "x1", "x1", "x0.85", "x0.6"}},
    {"distancia_clima", "Distancia de partículas de clima", "Hasta dónde se ven lluvia y nieve. Más alto: clima más lejos, más GPU.",
     {"PerfSpec.WeatherParticlesMaxDrawDistanceMultiplier", nullptr},
     {"1.5", "1.0", "1.0", "0.85", "0.6"}, {"x1.5", "x1", "x1", "x0.85", "x0.6"}},
    {"densidad_clima", "Densidad de partículas de clima", "Cantidad de gotas y copos. Más alto: lluvia y nieve más densas, más GPU.",
     {"PerfSpec.WeatherParticlesDensityMultiplier", nullptr},
     {"1.25", "1.0", "1.0", "0.85", "0.5"}, {"x1.25", "x1", "x1", "x0.85", "x0.5"}},
    // ---- Texturas / materiales y otros costes (Optimizado / Bajo) ----
    // No commandline field sets texture resolution, mip bias or a texture budget (render_schema.txt: only
    // Render.TextureStreamingEnabled; -reducedtextureheap is an argv switch, FUN_03bd8a30 -> DAT_0bf6c1f1/DAT_0ae11a99,
    // effect not confirmed: not used). The texture-driven material detail is MaterialLodSettings (type at 0x0bf71210,
    // +0x0 TessellationDist float 10, +0x4 DisplacementDist float 20): distance up to which the material height maps are
    // tessellated / displaced. Lower = fewer pixels with displacement; only a distance, nothing goes black.
    {"detalle_materiales", "Detalle de materiales", "Distancia con relieve en suelos y paredes (texturas con desplazamiento). Más bajo: más FPS.",
     {"MaterialLodSettings.DisplacementDist", nullptr},
     {"30.0", "20.0", "20.0", "14.0", "10.0"}, {"30", "20", "20", "14", "10"}},
    {"teselado", "Teselado de materiales", "Distancia con teselado de superficies. Más bajo: menos geometría generada, más FPS en la GPU.",
     {"MaterialLodSettings.TessellationDist", nullptr},
     {"15.0", "10.0", "10.0", "7.0", "5.0"}, {"15", "10", "10", "7", "5"}},
    // RayTracingSettings +0x1c SkinningBaseDistance float 56: distance up to which skinned characters are re-skinned into
    // the BVH every frame (Late Skinning pass, 2.1 ms in [pass-cost]). Only characters; the BVH minimums
    // (ModelRadiusScale 300 / HibernateRadiusScale 500) are untouched.
    {"rt_personajes", "RT de personajes", "Hasta dónde los personajes animados entran en el ray tracing. Más bajo: menos coste de animación, más FPS.",
     {"RayTracingSettings.SkinningBaseDistance", nullptr},
     {"72.0", "56.0", "56.0", "44.0", "36.0"}, {"72", "56", "56", "44", "36"}},
    // Render.VFXLightingSamples int32 6: lighting samples of the particle effects (never 0).
    {"luz_efectos", "Iluminación de efectos", "Muestras de luz de las partículas (humo, chispas). Más bajo: más FPS en peleas.",
     {"Render.VFXLightingSamples", nullptr},
     {"8", "6", "6", "4", "3"}, {"8", "6", "6", "4", "3"}},
};

const GraphicsMode kGraphicsModes[] = {
    {"ultra", "Ultra", 0, "2160"},
    {"ps5-calidad", "PS5 Calidad", 1, "2160"},
    {"ps5-rendimiento", "PS5 Rendimiento", 2, "1440"},
    // Optimizado / Bajo (recreated): level Bajo / Minimo of every row (values below PS5 Rendimiento only where safe:
    // RT reach never below 300/500, LOD/shadows/fog/materials lower) + 1080p / 720p.
    {"optimizado", "Optimizado", 3, "1080"},
    {"bajo", "Bajo", 4, "720"},
};
const int kGraphicsModeCount = static_cast<int>(sizeof(kGraphicsModes) / sizeof(kGraphicsModes[0]));

const Choice kUpscaleQualities[] = {{"auto", "Automática"}, {"native", "Nativa (AA)"}, {"quality", "Calidad"}, {"balanced", "Equilibrada"},
                                    {"performance", "Rendimiento"}, {"ultraperf", "Ultra rendimiento"}};
const int    kUpscaleQualityCount = 6;

// Solo los modelos Transformer K, L y M (sl::DLSSPreset ePresetK=11, ePresetL=12, ePresetM=13; --dlss-preset letra-'A'+1).
const Choice kDlssPresets[] = {{"K", "K"}, {"L", "L"}, {"M", "M"}};
const int    kDlssPresetCount = 3;
const Choice kSharpness[] = {{"auto", "Automática"}, {"0", "0"}, {"0.25", "25 %"}, {"0.5", "50 %"}, {"0.75", "75 %"}, {"1", "100 %"}};
const int    kSharpnessCount = 6;
const Choice kPresentModes[] = {{"Mailbox", "No (recomendado)"}, {"Fifo", "Sí"}, {"Immediate", "Sin límite (tearing)"}};
const int    kPresentModeCount = 3;
const Choice kWindowSizes[] = {{"1280x720", "1280 x 720"}, {"1600x900", "1600 x 900"}, {"1920x1080", "1920 x 1080"}, {"2560x1440", "2560 x 1440"}, {"3840x2160", "3840 x 2160"}};
const int    kWindowSizeCount = 5;
const Choice kRes3d[]     = {{"2160", "4K (3840 x 2160)"}, {"1440", "1440p (2560 x 1440)"}, {"1080", "1080p (1920 x 1080)"}, {"720", "720p (1280 x 720)"}};
const int    kRes3dCount = 4;
const Choice kInternalRes[] = {{"auto", "Automática"}, {"720", "720p (1280 x 720)"}, {"1080", "1080p (1920 x 1080)"}, {"1440", "1440p (2560 x 1440)"}, {"2160", "4K (3840 x 2160)"}};
const int    kInternalResCount = 5;
const Choice kOutputRes[] = {{"auto", "Automática"}, {"2160", "4K (2160p)"}, {"1080", "1080p"}};
const int    kOutputResCount = 3;
const Choice kPadTypes[] = {{"auto", "Automático"}, {"playstation", "PlayStation"}, {"xbox", "Xbox"}, {"teclado", "Teclado"}};
const int    kPadTypeCount = 4;
const Choice kVblank[] = {{"120", "120 Hz"}, {"60", "60 Hz"}};
const int    kVblankCount = 2;
const Choice kPercent[] = {{"0", "0 %"}, {"25", "25 %"}, {"50", "50 %"}, {"75", "75 %"}, {"100", "100 %"}};
const int    kPercentCount = 5;
const Choice kGameLanguages[] = {{"auto", "Automático (idioma de Windows)"}, {"3", "Español (España)"}, {"20", "Español (Latinoamérica)"}, {"1", "English (US)"}, {"18", "English (UK)"},
                                 {"2", "Français"}, {"4", "Deutsch"}, {"5", "Italiano"}, {"17", "Português (Brasil)"}, {"7", "Português (Portugal)"}};
const int    kGameLanguageCount = 10;

// idioma_juego=auto (the default): the console language that matches the player's Windows language.
std::string ConsoleLanguageFromWindows() {
#if defined(_WIN32)
	const LANGID id = GetUserDefaultUILanguage();
	switch (PRIMARYLANGID(id)) {
		case LANG_SPANISH: return SUBLANGID(id) == SUBLANG_SPANISH || SUBLANGID(id) == SUBLANG_SPANISH_MODERN ? "3" : "20";
		case LANG_ENGLISH: return SUBLANGID(id) == SUBLANG_ENGLISH_US ? "1" : "18";
		case LANG_FRENCH: return SUBLANGID(id) == SUBLANG_FRENCH_CANADIAN ? "22" : "2";
		case LANG_GERMAN: return "4";
		case LANG_ITALIAN: return "5";
		case LANG_DUTCH: return "6";
		case LANG_PORTUGUESE: return SUBLANGID(id) == SUBLANG_PORTUGUESE_BRAZILIAN ? "17" : "7";
		case LANG_RUSSIAN: return "8";
		case LANG_KOREAN: return "9";
		case LANG_CHINESE: return SUBLANGID(id) == SUBLANG_CHINESE_SIMPLIFIED ? "11" : "10";
		case LANG_JAPANESE: return "0";
		case LANG_POLISH: return "16";
		case LANG_TURKISH: return "19";
		case LANG_ARABIC: return "21";
		default: return "1";
	}
#else
	return "1";
#endif
}
const Choice kYesNo[] = {{"0", "No"}, {"1", "Sí"}};
const int    kYesNoCount = 2;

// KYTY_WOLV_RT_OFF_ALL: 3 (default) = Ray tracing = No for real: the four RT enables of the game (+0x3d0 RTAO, +0x421 RT
// reflections, +0x44e blended RT reflections, +0x464 RT lighting pass of ApplyLighting) at 0 -> no BVH/TLAS, no RT pass, no
// RT heap; the game's own non-RT paths (SSR 0x3d18650, SSAO/XeGTAO, shadow maps, probes 0x30/0x38) render the image.
// RayTracingSettings.DisableModelInstances* are NOT written (they were the only other change of the old black level 2).
// 1 = old safe set (only RT reflections -> SSR and RTAO -> SSAO; BVH and the rest of RT stay), 2 = old aggressive level
// (with DisableModelInstances*: black 3D image in the user's logs), 0 = only the game's option 80.
static int RtOffLevel() {
	const char* e = std::getenv("KYTY_WOLV_RT_OFF_ALL");
	return e == nullptr || *e == 0 ? 1 : e[0] == '0' ? 0 : e[0] == '1' ? 1 : e[0] == '2' ? 2 : e[0] == '4' ? 4 : 3;
}
static bool RtOffAll() { return RtOffLevel() != 0; }

// Test switch for the black 3D image (every mode but Ultra): KYTY_WOLV_ULTRA_ROWS = "todo" or row keys separated by commas
// (e.g. memoria_geometria,detalle_geometria) -> those rows take the Ultra value whatever the mode (memory and commandline.txt).
static int RowLevel(const Settings& s, int i) {
	int lv = LevelIndex(s.image[i]);
	if (lv < 0) lv = 1;
	const char* e = std::getenv("KYTY_WOLV_ULTRA_ROWS");
	if (e != nullptr && *e != 0) {
		const std::string list = std::string(",") + e + ",", key = std::string(",") + kImageRows[i].key + ",";
		if (list == ",todo," || list.find(key) != std::string::npos) lv = 0;
	}
	return lv;
}

// The Imagen rows as "Seccion.Campo=valor;..." (KYTY_GAME_SETTINGS): the emulator writes them into the game's memory
// and keeps them there (kernel/gameSettingsGuard.cpp), whatever the game's modes or PerfSpecs set.
std::string GameSettingsSpec(const Settings& s) {
	std::string out;
	for (int i = 0; i < kImageRowCount; i++) {
		const int lv = RowLevel(s, i);
		for (const char* f: kImageRows[i].fields)
			if (f != nullptr) out += std::string(out.empty() ? "" : ";") + f + "=" + kImageRows[i].values[lv];
		if (std::string(kImageRows[i].key) == "calidad_rt")
			out += std::string(";RayTracingSettings.ImpostorBVHStreamDist=") + kRtQualityImpostor[lv];
	}
	// Ray tracing = No takes the game's whole RT out (KYTY_WOLV_RT_OFF_ALL, default 3; 0 = only option 80 as before):
	// "RT.ApagarTodo" = the RT enables of the game's global view settings (kernel/gameSettingsGuard.cpp, Ghidra notes
	// there: no BVH/TLAS, no RT reflections/shadows/AO/GI dispatch; SSR, SSAO and shadow maps of the game instead) and the
	// RayTracingSettings switches that keep the models out of the BVH.
	if (RtOffAll()) {
		const bool  agg = RtOffLevel() == 2 && !s.raytracing;
		// Level 3: every RT enable at 0 like level 2 (no BVH/TLAS, no RT pass) but the models stay in the BVH config
		// (DisableModelInstances* untouched): isolates the black image of level 2.
		const char* v   = s.raytracing ? "0" : agg ? "2" : RtOffLevel() == 4 ? "4" : RtOffLevel() == 3 ? "3" : "1";
		out += std::string(out.empty() ? "" : ";") + "RT.ApagarTodo=" + v;
		// Models out of the BVH only in the aggressive level (with level 1 the game's own value, 0).
		if (RtOffLevel() == 2) {
			const char* m = agg ? "1" : "0"; // back to 0 when RT is turned on from the menu
			out += std::string(";RayTracingSettings.DisableModelInstancesBase=") + m + ";RayTracingSettings.DisableModelInstances=" + m;
		}
	}
	return out;
}

LaunchPlan BuildLaunch(const Settings& s, const PcInfo& pc, const std::string& exe_dir) {
	LaunchPlan p;
	auto arg = [&](const std::string& a) { p.args.push_back(a); };
	auto env = [&](const std::string& k, const std::string& v) { p.env.emplace_back(k, v); };

	env("KYTY_GAME_SETTINGS", GameSettingsSpec(s));
	// Saltar intro: the boot movie (movies/BootSequence/BootSequence.movie: logos and notices) ends as soon as it starts,
	// through the game's own skip (kernel/gameSettingsGuard.cpp, Ghidra notes there). KYTY_WOLV_SKIP_INTRO set before
	// starting wins over settings.ini.
	{
		const char* e    = std::getenv("KYTY_WOLV_SKIP_INTRO");
		const bool  skip = e != nullptr && *e != 0 ? e[0] != '0' : s.skip_intro;
		env("KYTY_WOLV_SKIP_INTRO", skip ? "1" : "0");
		p.notes.push_back(skip ? "Intro saltada (video de arranque del juego)" : "Intro del juego completa (saltar_intro=0)");
	}
	env("KYTY_WOLV_RT_OFF_ALL", std::to_string(RtOffLevel())); // with ray_tracing=0: the game's whole RT off (gameSettingsGuard.cpp)
	if (!s.raytracing)
		p.notes.push_back(RtOffLevel() == 4 ? "Ray tracing No (nivel 4 de prueba, KYTY_WOLV_RT_OFF_ALL=4): sin BVH ni pases RT por +0x3f3; luces locales del juego conservadas"
		                 : RtOffLevel() == 3 ? "Ray tracing No (completo, KYTY_WOLV_RT_OFF_ALL=3): sin BVH ni pases RT; SSR, SSAO, mapas de sombras y sondas del juego"
		                 : RtOffLevel() == 2 ? "Ray tracing apagado AGRESIVO (KYTY_WOLV_RT_OFF_ALL=2): sin BVH ni pases RT"
		                 : RtOffAll() ? "Ray tracing No parcial (KYTY_WOLV_RT_OFF_ALL=1): reflejos RT -> SSR y RTAO -> SSAO (resto del RT del juego intacto)"
		                             : "Ray tracing: solo la opcion 80 del juego (KYTY_WOLV_RT_OFF_ALL=0)");
	// The game's own modes off: the launcher decides (kernel/gameSettingsGuard.cpp, Ghidra notes there).
	// FPS unlocked in every mode: the game's frame pacer to mode 0 (no 30/40/60 cap, no GPU wait) and its flip rate
	// ignored (videoOut.cpp). KYTY_WOLV_UNCAP=0 set before starting goes back to the game's caps.
	{
		const char* u = std::getenv("KYTY_WOLV_UNCAP");
		const bool  uncap = u == nullptr || u[0] != '0';
		env("KYTY_WOLV_UNCAP", uncap ? "1" : "0");
		p.notes.push_back(uncap ? "FPS desbloqueados (sin tope del juego ni del emulador)" : "FPS con los topes del juego (KYTY_WOLV_UNCAP=0)");
	}
	// Player options of the game (index in its table 0x09a46580): 61 PerfSpecType = Fidelity (1, the base values) or
	// Performance (2) by the launcher's mode; 79 PowerSaver, 81 120 Hz, 85 VRR off (their fps/resolution changes are the
	// launcher's); 80 AdvancedRayTracing (PS5 Pro option) = modo PS5 Pro; 12 Audio3DEnabled (the menu's experimental
	// 3D audio) always off: a new game puts the profile defaults back (on), the guard puts it back to 0 every 200 ms.
	{
		const bool perf = s.graphics_mode == "ps5-rendimiento" || s.graphics_mode == "optimizado" || s.graphics_mode == "bajo";
		env("KYTY_WOLV_PLAYER", std::string("51=0;61=") + (perf ? "2" : "1") + ";79=0;80=" + (s.raytracing ? "1" : "0") + ";81=0;85=0");
	}
	arg("--game");
	arg(s.game);
	arg("--console-language");
	const std::string console_language =
	    (s.game_language.empty() || s.game_language == "auto") ? ConsoleLanguageFromWindows() : s.game_language;
	arg(console_language);
	for (const char* a: kFixedArgs) arg(a);
	if (pc.amd_cpu) arg("--amd-cpu");
	arg("--skip-shaders");
	if (const char* c = std::getenv("KYTY_WOLV_SKIP_LBVH_CHAIN"); c != nullptr && c[0] == '1') {
		arg(std::string(kSkipShaders) + "," + kLbvhChain);
	} else {
		arg(kSkipShaders);
	}
	for (const auto& [k, v]: kFixedEnv) env(k, v);
	// Hilos del juego esperando a la GPU: un readback del juego cuya ventana de 4 MiB tiene un writer aun en marcha
	// (aunque no escriba la pagina leida) se descargaba en la cola principal, detras de TODO lo grabado (logs 10/12:
	// rt-off 9.462 de 27.895 readbacks, rt-on 18.167 de 118.520; narrow=0/0). Con rangos exactos la parte de la ventana
	// que ningun write pendiente toca se copia por la cola de copia y el hilo del juego no espera al fotograma entero
	// (Frank g450s: 60-66 % de esas esperas eran de un writer que no escribe la pagina). Un write a la pagina leida se
	// espera como antes. Validacion: [exact-wait] cada 5 s y narrow=X/Y en [copy-readback]. KYTY_EXACT_WRITE_RANGES=0 lo quita.
	if (std::getenv("KYTY_EXACT_WRITE_RANGES") == nullptr) env("KYTY_EXACT_WRITE_RANGES", "1");
	{
		const char* guard = std::getenv("KYTY_WOLV_LOOP_GUARD");
		if ((guard == nullptr || guard[0] != '0') && std::getenv("KYTY_LOOP_GUARD_HASHES") == nullptr) {
			env("KYTY_LOOP_GUARD_HASHES", kLoopGuardHashes);
			env("KYTY_LOOP_GUARD_LIMIT", kLoopGuardLimit);
		}
	}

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
	// Resolucion 3D -> the TV resolution the game is told (VideoOutGetOutputStatus, FUN_03f60e40 reads it every frame
	// into its video-out state +0x60). That is the only input the game takes for its render / PSSR size: the
	// `-framebuffer` switch (FUN_03bd8a30 -> DAT_0beab444) is written but read nowhere, and its config has no
	// resolution / DRS field (all_defaults.txt). 4K / 1440p -> 2160p TV, 1080p / 720p -> 1080p TV.
	// resolucion_salida (Pantalla) set by hand still wins.
	// (lanzador-ds) "Resolución de salida del juego" row removed: the output always follows Resolución (an old
	// resolucion_salida in settings.ini is ignored, it could contradict it).
	const std::string tv = (s.res3d == "1080" || s.res3d == "720") ? "1080" : "2160";
	arg("--output-resolution");
	arg(tv);
	{
		// The graphics mode sets the TARGET resolution (Ultra / PS5 Calidad 4K, PS5 Rendimiento 1440p, Optimizado 1080p,
		// PC bajos recursos 720p); the chosen upscaler draws below it by its quality, as any PC game
		// (4K + Calidad -> 2560x1440 drawn, then up to 4K; only Nativa/DLAA draws at the target itself).
		int tw = 3840, th = 2160;
		if (s.res3d == "1440") { tw = 2560; th = 1440; }
		else if (s.res3d == "1080") { tw = 1920; th = 1080; }
		else if (s.res3d == "720") { tw = 1280; th = 720; }
		const Upscaler* up_for_res = FindUpscaler(s.upscaler);
		if (!UpscalerAvailable(*up_for_res, pc)) up_for_res = FindUpscaler("lineal");
		const bool      upscaling  = UpscalerUsesPro(up_for_res->id);
		double          factor     = 1.0;
		if (upscaling) {
			const std::string& q = s.upscale_quality;
			factor = q == "native" ? 1.0 : q == "balanced" ? 0.58 : q == "performance" ? 0.5 : q == "ultraperf" ? 1.0 / 3.0 : 2.0 / 3.0;
		}
		int rw = static_cast<int>(tw * factor + 0.5), rh = static_cast<int>(th * factor + 0.5);
		// Real upscalers need the game's Pro path (Ghidra: FUN_03ec4100 only makes the Mfsr2 context when 0xad13be5 = 1,
		// set from sceKernelGetOperationMode == 3). In Pro the heap RenderGpuWcLarge (0xbeb0830) runs out with the 3D at
		// 3840x2160 ("Coherent PPR Backend Large" NULL at 0x382e42c -> ud2 0x382e8fd); 2560x1440 is proven safe.
		// Base mode (default; the upscaler takes the game's TAA, KYTY_WOLV_UPSCALE_TAA) has no such limit: only the Pro
		// route (KYTY_WOLV_UPSCALE_PRO=1) keeps it.
		if (upscaling && UpscalePro() && (rw > kProMax3dW || rh > kProMax3dH)) {
			const double k = std::min(kProMax3dW / static_cast<double>(rw), kProMax3dH / static_cast<double>(rh));
			rw = static_cast<int>(rw * k + 0.5);
			rh = static_cast<int>(rh * k + 0.5);
			p.notes.push_back(std::string("[pro] reescalador ") + up_for_res->id + ": 3D limitada a " + std::to_string(rw) + "x" +
			                  std::to_string(rh) + " para no agotar RenderGpuWcLarge");
		}
		env("KYTY_WOLV_RES3D_WH", std::to_string(rw) + "x" + std::to_string(rh)); // kernel/res3dGuard: fixes the game's DRS level
		// renderPssr: the upscaler's output is the target (not the game's display size, 1080p or 4K only), then
		// scaled into the game's output so its HUD, drawn afterwards at the display size, stays sharp.
		env("KYTY_WOLV_TARGET_WH", std::to_string(tw) + "x" + std::to_string(th));
		// Resolucion interna del juego: the size of the game's display buffers (eboot FUN_03b0d1c0 hard-codes 3840x2160;
		// videoOut rewrites it in its display state before the HUD / post-process targets are made). auto = the target.
		{
			int dw = tw, dh = th;
			if (s.internal_res == "720") { dw = 1280; dh = 720; }
			else if (s.internal_res == "1080") { dw = 1920; dh = 1080; }
			else if (s.internal_res == "1440") { dw = 2560; dh = 1440; }
			else if (s.internal_res == "2160") { dw = 3840; dh = 2160; }
			env("KYTY_WOLV_DISPLAY_WH", std::to_string(dw) + "x" + std::to_string(dh));
			p.notes.push_back("resolucion interna del juego (efectos/HUD) " + std::to_string(dw) + "x" + std::to_string(dh) +
			                  (s.internal_res == "auto" ? " (automatica = objetivo)" : ""));
		}
		p.notes.push_back("objetivo " + std::to_string(tw) + "x" + std::to_string(th) + " (modo) -> dibuja " + std::to_string(rw) + "x" +
		                  std::to_string(rh) + " (" + up_for_res->id + " " + (upscaling ? s.upscale_quality : std::string("sin reescalado")) +
		                  ") -> reescalador " + std::to_string(tw) + "x" + std::to_string(th) + " -> tele dicha al juego " + tv + "p");
	}
	// Mandos: vibracion scales the rumble and the DualSense haptics (controller.cpp GetSettingScale), volumen_mando the
	// DualSense speaker. Before 12-10 neither reached the emulator.
	{
		const auto pct = [](const std::string& v, int def) {
			const int n = std::atoi(v.c_str());
			return std::to_string(v.empty() ? def : std::clamp(n, 0, 100));
		};
		arg("--controller-vibration");
		arg(pct(s.vibration, 100));
		arg("--controller-volume");
		arg(pct(s.pad_volume, 50));
		// Volumen del juego: gain on the game's main audio ports with a soft limiter (audio.cpp MainGain).
		arg("--audio-gain");
		arg(std::to_string(s.game_volume.empty() ? 150 : std::clamp(std::atoi(s.game_volume.c_str()), 100, 300)));
	}
	env("KYTY_WOLV_PAD_TYPE", s.pad_type);
	// (kbm) keyboard / mouse play (hostInput.cpp): on / off, mouse speed, vertical invert, the user's keys.
	env("KYTY_WOLV_KBM", s.kbm == "0" ? "0" : "1");
	env("KYTY_WOLV_MOUSE_SENS", s.mouse_sens);
	env("KYTY_WOLV_MOUSE_INVERT", s.mouse_invert == "1" ? "1" : "0");
	env("KYTY_WOLV_KEYMAP", s.keymap); // Tipo de mando (port menus; the game's own icons: see wv-menu.cpp)
	arg("--vblank-frequency");
	arg(s.vblank == "60" ? "60" : "120");

	// Reescalado (PS5 Pro mode only: the upscalers take the game's PSSR call)
	const Upscaler* up = FindUpscaler(s.upscaler);
	if (!UpscalerAvailable(*up, pc)) {
		p.notes.push_back(std::string("reescalador ") + up->id + " no disponible en esta grafica: PSSR lineal");
		up = FindUpscaler("lineal");
	}
	// Only a real upscaler (DLSS / FSR 3.1 / FSR 4 / XeSS) runs the game in its Pro path; nativo / lineal: base mode.
	if (UpscalerUsesPro(up->id)) {
		// User's decision (12-10): Pro mode gives the upscalers trouble and runs worse. The upscalers run with the game
		// in PS5 base mode (no --trinity, GetOperationMode 2, 0xad13be5 = 0) and replace its own TAA dispatch
		// (FUN_03ec6e00; renderPssr.cpp TryTaaUpscale, log [taa-upscale]). KYTY_WOLV_UPSCALE_PRO=1: the old Mfsr2 route.
		if (UpscalePro()) {
			p.notes.push_back(std::string("reescalador ") + up->id + ": ruta Mfsr2 del juego (--trinity --pssr-upscaler " + up->pssr_arg + ")");
			arg("--trinity");
		} else {
			p.notes.push_back(std::string("reescalador ") + up->id + ": modo PS5 base, sustituye el TAA del juego (KYTY_WOLV_UPSCALE_TAA=1 --pssr-upscaler " +
			                  up->pssr_arg + ")");
			env("KYTY_WOLV_UPSCALE_TAA", "1");
		}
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
		if (std::strcmp(up->id, "dlss") == 0) {
			arg("--dlss-preset");
			arg(s.dlss_preset);
		}
		if (s.sharpness != "auto") env(kEnvSharpness, s.sharpness);
		if (s.upscale_quality != "auto")
			env("KYTY_UPSCALE_QUALITY", s.upscale_quality);
	} else {
		p.notes.push_back(std::string("reescalador ") + up->id + ": modo base, salida propia del juego (sin --trinity)");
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
		// In the TAA route (base mode, KYTY_WOLV_UPSCALE_TAA) it takes the TAA's depth and motion with any upscaler
		// (DLSS + FSR FG as before); only the Mfsr2 route (--trinity) still needs the FSR 3.1 upscaler.
		if (std::strcmp(fg->id, "fsr") == 0 && std::strcmp(up->id, "fsr") != 0)
			p.notes.push_back(std::string("frame generation FSR con ") + up->id + ": alimentada desde el TAA del juego (profundidad + movimiento)");
	}

	// Streamline (DLSS / DLSS frame generation) + third-party overlays that hook Vulkan (RivaTuner/RTSS layer,
	// capture hooks such as we-graphics-hook64.dll) crash inside vkCreateDevice (log 2026-12-10: the crash was in
	// we-graphics-hook64.dll called from RTSSVkLayer64.dll under sl.interposer.dll). With Streamline the port turns
	// the implicit Vulkan layers off for its own process only (KYTY_KEEP_VK_LAYERS=1 keeps them).
	const bool uses_streamline = std::strcmp(up->id, "dlss") == 0 || (fg->backend != nullptr && std::strcmp(fg->backend, "dlssg") == 0);
	const char* keep_layers    = std::getenv("KYTY_KEEP_VK_LAYERS");
	if (uses_streamline && !(keep_layers != nullptr && keep_layers[0] == '1')) {
		env("VK_LOADER_LAYERS_DISABLE", "~implicit~");
		env("DISABLE_RTSS_LAYER", "1");
		p.notes.push_back("DLSS (Streamline): capas Vulkan de terceros (RivaTuner, capturadores) desactivadas para este juego");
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
int LevelIndex(const std::string& id) {
	for (int i = 0; i < kLevelCount; i++)
		if (id == kLevelIds[i]) return i;
	return -1;
}
void ApplyGraphicsMode(Settings* s, const std::string& id) {
	const GraphicsMode* m = FindGraphicsMode(id);
	if (m == nullptr) {
		s->graphics_mode = "personalizado";
		return;
	}
	s->graphics_mode = m->id;
	for (auto& v: s->image) v = kLevelIds[m->level];
	s->res3d = m->res3d;
}
std::string ModeOf(const Settings& s) {
	for (const auto& m: kGraphicsModes) {
		bool all = true;
		for (const auto& v: s.image) all = all && v == kLevelIds[m.level];
		if (all && s.res3d == m.res3d) return m.id;
	}
	return "personalizado";
}
bool UpscalePro() {
	const char* v = std::getenv("KYTY_WOLV_UPSCALE_PRO");
	return v != nullptr && v[0] == '1';
}
bool UpscalerUsesPro(const char* id) {
	return id != nullptr && (std::strcmp(id, "dlss") == 0 || std::strcmp(id, "fsr") == 0 || std::strcmp(id, "fsr4") == 0 ||
	                         std::strcmp(id, "xess") == 0);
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
	str("efectos_lanzador", &s->launcher_fx);
	str("posicion_menu", &s->menu_side);
	// saltar_intro: before intro v2 the skip did not work (wrong game object), so a saved 0 from then is not trusted:
	// without the marker saltar_intro_v=2 the default (1) is kept.
	if (v.count("saltar_intro_v") != 0 && v["saltar_intro_v"] == "2") boolean("saltar_intro", &s->skip_intro);
	boolean("pantalla_completa", &s->fullscreen);
	str("tamano_ventana", &s->window_size);
	str("sincronizacion", &s->present_mode);
	boolean("ocultar_cursor", &s->hide_cursor);
	str("modo_grafico", &s->graphics_mode);
	if (s->graphics_mode == "bajos-recursos") s->graphics_mode = "bajo"; // old name
	if (s->graphics_mode == "ultra" || s->graphics_mode == "ps5-calidad" || s->graphics_mode == "ps5-rendimiento" ||
	    s->graphics_mode == "optimizado" || s->graphics_mode == "bajo")
		ApplyGraphicsMode(s, s->graphics_mode); // (the rows below, when saved, win)
	for (int i = 0; i < kImageRowCount; i++) {
		std::string lv;
		str(kImageRows[i].key, &lv);
		if (LevelIndex(lv) >= 0) s->image[i] = lv;
	}
	{
		std::string r;
		str("resolucion_3d", &r);
		if (r == "2160" || r == "1440" || r == "1080" || r == "720") s->res3d = r;
	}
	if (s->graphics_mode != "personalizado" && FindGraphicsMode(s->graphics_mode) == nullptr) s->graphics_mode = "personalizado";
	if (s->graphics_mode != ModeOf(*s)) s->graphics_mode = ModeOf(*s);
	// modo_ps5_pro (old settings.ini): ignored, the upscaler decides.
	boolean("ray_tracing", &s->raytracing);
	str("resolucion_salida", &s->output_res);
	str("resolucion_interna", &s->internal_res);
	if (s->internal_res != "720" && s->internal_res != "1080" && s->internal_res != "1440" && s->internal_res != "2160") s->internal_res = "auto";
	str("vblank", &s->vblank);
	str("reescalador", &s->upscaler);
	str("calidad_reescalado", &s->upscale_quality);
	str("dlss_preset", &s->dlss_preset);
	if (s->dlss_preset != "K" && s->dlss_preset != "L" && s->dlss_preset != "M") s->dlss_preset = "K"; // viejo (auto, A-J): K
	str("nitidez", &s->sharpness);
	str("framegen", &s->framegen);
	std::string mult;
	str("framegen_multiplicador", &mult);
	if (!mult.empty()) s->framegen_mult = std::atoi(mult.c_str());
	str("vibracion", &s->vibration);
	str("volumen_mando", &s->pad_volume);
	str("tipo_mando", &s->pad_type);
	if (s->pad_type != "playstation" && s->pad_type != "xbox" && s->pad_type != "teclado") s->pad_type = "auto";
	str("teclado_raton", &s->kbm);
	str("sensibilidad_raton", &s->mouse_sens);
	{
		const int v = s->mouse_sens.empty() ? 100 : std::clamp(std::atoi(s->mouse_sens.c_str()), 20, 300);
		s->mouse_sens = std::to_string(v - v % 10);
	}
	str("invertir_raton", &s->mouse_invert);
	str("teclas", &s->keymap);
	str("volumen_juego", &s->game_volume);
	{
		const int v = s->game_volume.empty() ? 150 : std::clamp(std::atoi(s->game_volume.c_str()), 100, 300);
		s->game_volume = std::to_string(v - v % 5);
	}
	str("extra", &s->extra);
	str("argumentos_extra", &s->extra_args);
	return true;
}

bool SaveSettings(const std::string& path, const Settings& s) {
	std::ostringstream o;
	auto b = [](bool x) { return x ? "1" : "0"; };
	o << "; Marvel's Wolverine PC - ajustes (Wolverine.exe los lee al arrancar)\n";
	o << "[Juego]\ncarpeta_juego=" << s.game << "\nidioma_juego=" << s.game_language << "\nidioma_menu=" << s.menu_language
	  << "\nsaltar_lanzador=" << b(s.skip_launcher) << "\nefectos_lanzador=" << s.launcher_fx << "\nposicion_menu=" << s.menu_side << "\nsaltar_intro=" << b(s.skip_intro) << "\nsaltar_intro_v=2\n";
	o << "[Pantalla]\npantalla_completa=" << b(s.fullscreen) << "\ntamano_ventana=" << s.window_size
	  << "\nsincronizacion=" << s.present_mode << "\nocultar_cursor=" << b(s.hide_cursor) << "\n";
	o << "[Graficos]\nmodo_grafico=" << s.graphics_mode << "\nray_tracing=" << b(s.raytracing) << "\nresolucion_salida=" << s.output_res
	  << "\nvblank=" << s.vblank << "\n";
	o << "[Imagen]\n";
	o << "resolucion_3d=" << s.res3d << "\n";
	o << "resolucion_interna=" << s.internal_res << "\n";
	for (int i = 0; i < kImageRowCount; i++) o << kImageRows[i].key << "=" << s.image[i] << "\n";
	o << "[Reescalado]\nreescalador=" << s.upscaler << "\ncalidad_reescalado=" << s.upscale_quality << "\ndlss_preset=" << s.dlss_preset << "\nnitidez=" << s.sharpness << "\n";
	o << "[FrameGeneration]\nframegen=" << s.framegen << "\nframegen_multiplicador=" << s.framegen_mult << "\n";
	o << "[Mandos]\nvibracion=" << s.vibration << "\nvolumen_mando=" << s.pad_volume << "\ntipo_mando=" << s.pad_type << "\nvolumen_juego=" << s.game_volume
	  << "\nteclado_raton=" << s.kbm << "\nsensibilidad_raton=" << s.mouse_sens << "\ninvertir_raton=" << s.mouse_invert
	  << "\nteclas=" << s.keymap << "\n";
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

// ---- commandline.txt of the game folder ----

namespace {

constexpr const char* kBlockBegin = "# >>> Wolverine PC (no editar)";
constexpr const char* kBlockEnd   = "# <<< Wolverine PC";
constexpr const char* kTagSep     = " (salto)"; // the port added a line break before the block
constexpr const char* kTagNew     = " (nuevo)"; // the port created commandline.txt

std::filesystem::path U8(const std::string& p) {
	return std::filesystem::path(reinterpret_cast<const char8_t*>(p.c_str()));
}

bool ReadAll(const std::filesystem::path& p, std::string* out) {
	std::ifstream in(p, std::ios::binary);
	if (!in) return false;
	std::ostringstream o;
	o << in.rdbuf();
	*out = o.str();
	return true;
}

bool WriteAll(const std::filesystem::path& p, const std::string& data, std::string* error) {
	std::error_code ec;
	const auto      st = std::filesystem::status(p, ec);
	if (!ec && std::filesystem::exists(st) && (st.permissions() & std::filesystem::perms::owner_write) == std::filesystem::perms::none) {
		*error = "archivo de solo lectura|" + std::string(reinterpret_cast<const char*>(p.u8string().c_str()));
		return false;
	}
	std::ofstream out(p, std::ios::binary | std::ios::trunc);
	if (out) out << data;
	if (!out) {
		*error = "no se pudo escribir (¿solo lectura o sin permiso?)|" + std::string(reinterpret_cast<const char*>(p.u8string().c_str()));
		return false;
	}
	return true;
}

// Splits text into what is outside the port's block (*base) and whether a block was there; *created: the block says
// the port created the file.
bool StripBlock(const std::string& text, std::string* base, bool* created) {
	*created     = false;
	const auto b = text.find(kBlockBegin);
	if (b == std::string::npos) {
		*base = text;
		return false;
	}
	const auto e = text.find(kBlockEnd, b);
	size_t     end = text.size();
	std::string tag;
	if (e != std::string::npos) {
		const auto nl = text.find('\n', e);
		end           = nl == std::string::npos ? text.size() : nl + 1;
		tag           = text.substr(e, end - e);
	}
	size_t start = b;
	if (tag.find(kTagSep) != std::string::npos) {
		if (start >= 2 && text.compare(start - 2, 2, "\r\n") == 0) start -= 2;
		else if (start >= 1 && text[start - 1] == '\n') start -= 1;
	}
	*created = tag.find(kTagNew) != std::string::npos;
	*base    = text.substr(0, start) + text.substr(end);
	return true;
}

std::string g_applied_game;
std::string g_log_path;

} // namespace

bool ApplyGameCommandLine(const Settings& s, std::string* error) {
	std::error_code ec;
	const auto      dir = U8(s.game);
	if (s.game.empty() || !std::filesystem::is_directory(dir, ec)) {
		*error = "la carpeta del juego no es válida (o es un .zar)|" + s.game;
		return false;
	}
	const auto  file = dir / "commandline.txt";
	const auto  orig = dir / "commandline.txt.wolverinepc-orig";
	std::string cur, base;
	bool        existed = ReadAll(file, &cur);
	bool        created = false;
	if (existed && StripBlock(cur, &base, &created) && created && base.empty()) existed = false; // an old block of ours
	if (!existed) base.clear();
	if (existed && !std::filesystem::exists(orig, ec)) {
		std::string err;
		if (!WriteAll(orig, base, &err)) {
			*error = err;
			return false;
		}
	}
	const bool  sep = !base.empty() && base.back() != '\n';
	std::string block = sep ? "\r\n" : "";
	block += std::string(kBlockBegin) + "\r\n";
	for (int i = 0; i < kImageRowCount; i++) {
		const ImageRow& r  = kImageRows[i];
		const int       lv = RowLevel(s, i);
		for (const char* f: r.fields)
			if (f != nullptr && std::strncmp(f, "PerfSpec.", 9) != 0 && // PerfSpec.*: only in memory (gameSettingsGuard)
			    !(std::getenv("KYTY_WOLV_GAME_SETTINGS") != nullptr && std::getenv("KYTY_WOLV_GAME_SETTINGS")[0] == '0'))
				block += std::string("{ ") + f + "=" + r.values[lv] + " }\r\n";
	}
	block += std::string(kBlockEnd) + (!existed ? kTagNew : (sep ? kTagSep : "")) + "\r\n";
	if (!WriteAll(file, base + block, error)) return false;
	g_applied_game = s.game;
	LogAjuste("commandline.txt: ajustes de Imagen escritos en " + std::string(reinterpret_cast<const char*>(file.u8string().c_str())) + " (modo " +
	          ModeOf(s) + ")");
	return true;
}

bool RestoreGameCommandLine(const std::string& game, std::string* error, bool* had_block) {
	if (had_block != nullptr) *had_block = false;
	std::error_code ec;
	const auto      dir = U8(game);
	if (game.empty() || !std::filesystem::is_directory(dir, ec)) return true; // nothing of ours there
	const auto  file = dir / "commandline.txt";
	std::string cur, base;
	bool        created = false;
	if (!ReadAll(file, &cur) || !StripBlock(cur, &base, &created)) return true;
	if (had_block != nullptr) *had_block = true;
	if (created && base.empty()) {
		std::filesystem::remove(file, ec);
		if (ec) {
			*error = "no se pudo borrar|" + std::string(reinterpret_cast<const char*>(file.u8string().c_str())) + " (" + ec.message() + ")";
			return false;
		}
	} else if (!WriteAll(file, base, error)) {
		return false;
	}
	LogAjuste("commandline.txt: restaurado como el original en " + game);
	return true;
}

void RestoreAtExit() {
	static std::mutex m;
	std::scoped_lock  lock(m);
	if (g_applied_game.empty()) return;
	std::string err;
	if (!RestoreGameCommandLine(g_applied_game, &err)) LogAjuste("commandline.txt: NO se pudo restaurar: " + err);
	g_applied_game.clear();
}

void SetAjustesLogDir(const std::string& exe_dir) {
	g_log_path = exe_dir + "wolverine-ajustes.log";
}

void LogAjuste(const std::string& text) {
	std::string line = text;
	if (const auto bar = line.find('|'); bar != std::string::npos) line.replace(bar, 1, ": ");
	std::printf("[ajustes] %s\n", line.c_str());
	std::fflush(stdout);
	if (g_log_path.empty()) return;
	std::ofstream out(U8(g_log_path), std::ios::binary | std::ios::app);
	if (!out) return;
	char       stamp[32] = "";
	const auto t         = std::time(nullptr);
	std::tm    tm {};
#if defined(_WIN32)
	const bool ok = localtime_s(&tm, &t) == 0;
#else
	const bool ok = localtime_r(&t, &tm) != nullptr;
#endif
	if (ok) std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &tm);
	out << stamp << "  " << line << "\r\n";
}

} // namespace Port
