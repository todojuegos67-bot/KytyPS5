#pragma once
// (convar-ab) KYTY_CONVAR_AB (apagado por defecto): mide en el MISMO sitio, quieto, que convar del juego (o interruptor del
// emulador) cuesta el render. Valor: ventanas separadas por '|'; en cada ventana, elementos separados por ',':
//   nombre:valor      convar del juego ("+nombre valor" a la consola del motor, en el hilo del juego, como gamecmd)
//   KYTY_NOMBRE=valor interruptor del emulador (local/ab-interruptores.h; 0 en las ventanas que no lo ponen)
//   base              la ventana es una base (referencia); sin ninguna, la base es la ventana 0
// (render-ab) Como se mide, para que una prueba sirva aunque el jugador tarde en colocarse:
// - El ciclo empieza cuando la vista 3D lleva KYTY_CONVAR_AB_INICIO s seguidos en pantalla (30; cargas, menus y videos no
//   cuentan) y cada ventana dura KYTY_CONVAR_AB_SEG s (10), en ciclo.
// - Los primeros KYTY_CONVAR_AB_ASIENTO s de cada ventana (2, y hasta que el juego recibio todas sus ordenes) no cuentan.
// - Por ventana: linea "[convar-ab] ventana W ciclo C": cpu del hilo de render por fotograma (el "cpu" de [fps]), ocupado
//   (fotograma menos espera de trabajo), su p99 y maximo (los tirones del render, con o sin limite de fps), fotograma
//   maximo y cuantos pasan de 33 ms, y draws / dispatches de tabla por fotograma (con KYTY_MEDIR_FASES=1): si los draws
//   de las bases cambian mas de un 5 % la escena se movio y esa comparacion no vale (se marca).
// - Al cerrar cada ciclo, RESUMEN: cada ventana contra las bases que la rodean (la anterior y la siguiente en el orden),
//   ciclo a ciclo y de media: lo que gana en ms de cpu y si sube el p99 / maximo del ocupado (regla: ningun tiron nuevo).
// [medir-fases] y [sombras-cascadas] dan tambien una linea por ventana. Al salir no se restaura nada: el juego vuelve a leer
// settings.ini en el siguiente arranque. No toca los ajustes del port.
// Ejemplo: KYTY_CONVAR_AB=base,sunShadowMaxDistance:100|r_forceViewportHeightForPixelSizeCalc:720|base,...
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <string>
#include <vector>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

#include "loader/demonsSoulsWarp.h"
#include "local/ab-interruptores.h"
#include "local/ab-mem-gpu.h"
#include "local/blackbox.h"
#include "local/cull-bits.h"
#include "local/local-platform.h"
#include "local/medir-fases.h"
#include "kernel/memory.h"

namespace ConvarAb {

constexpr int Windows = 32; // (lados de medir-fases 3..18; 12-12: 16 cortaba la ventana 17 sin avisar, p. ej. KYTY_SIN_PERFIL_GPU_AB=1)
constexpr int Cycles  = 32;
constexpr int Bins    = 256; // ocupado en pasos de 0,25 ms hasta 64 ms

struct Switch {
	std::atomic<int>* slot  = nullptr;
	int               value = 0;
	std::string       name;
};
// (convar-bool, 12-12) Convars booleanas del juego (eboot 01.007.000, Ghidra/escaneo: lea objeto / mov edx,id /
// add rdx,[0x26d22f0] / lea nombre / call 0x450a20): byte de valor = *(0x9026d22f0) + id. Sirven para que cada ventana
// que NO nombra una convar que otra ventana si toca la devuelva al valor que tenia el juego al empezar el ciclo
// (KYTY_CONVAR_AB_RESTAURAR=0 lo apaga): asi las bases son "base" a secas y nunca llevan un valor supuesto.
struct BoolConvar {
	const char* name;
	uint32_t    id;
};
inline constexpr BoolConvar kBoolConvars[] = {
{"r_allowTrinityFeaturesOnBaseKit",0x90}, {"r_contactShadowsEnabled",0x91}, {"rLD_mEnable",0xa0}, {"rLD_mLock_SelectActive",0xa1},
{"rLD_mLock_Clear",0xa2}, {"rLD_mLock_PrintActive",0xa3}, {"rLD_mLock_LockCamera",0xa4}, {"rLD_mLock_UseLockedCamera",0xa5},
{"rLD_mSF_PrintActive",0xa6}, {"rLD_mSF_Spot",0xa7}, {"rLD_mSF_Point",0xa8}, {"rLD_mSF_GI",0xa9},
{"rLD_mSF_UseNameFilter",0xaa}, {"rLD_mDF_LockedItem2DText",0xbc}, {"rLD_mDF_SelectedItem2DText",0xbd}, {"rLD_mDF_3DText",0xbe},
{"r_ShowMaxShadowFOVSoFar",0xcc}, {"r_enableCascadeShadows",0xcd}, {"r_EnableOptimizedFrustumCulling",0xce}, {"r_EnableShadowFadeout",0xcf},
{"sunShadowPrintDebugInfo",0xd0}, {"sunShadowDebugDrawCascades",0xd1}, {"r_enableSpotShadows",0xf0}, {"r_ErrorIfExceedingShadowCastingSpotLights",0xf1},
{"r_enableSkyOverride",0xf8}, {"r_enableAmbientShadowing",0x10c}, {"r_enableAmbientShadowingOcclusionCull",0x10d}, {"r_enableAmbientShadowingReflectionOcclusion",0x10e},
{"r_enableAmbientShadowingLocalLightSource",0x10f}, {"r_showAmbientOccluders",0x110}, {"r_ambientShadowingUseGBuffer",0x135}, {"subsurfaceEnable",0x140},
{"r_enableIBL",0x768}, {"r_iblDebugPixel",0x769}, {"r_enableIBLTemporal",0x770}, {"r_enableIBLOcclusion",0x771},
{"r_enableIBLDebug",0x772}, {"r_debugDrawIBLLocal",0x774}, {"r_debugDrawIBLDistant",0x775}, {"r_debugDrawSuperShinyMode",0x780},
{"r_ssrSinglePixelStep",0x78c}, {"r_ssrRoughnessConeEnable",0x78d}, {"r_ssrPlaneRejectEnable",0x78e}, {"r_ssrDebugRay",0x78f},
{"r_ssrEnableOverrides",0x798}, {"GIEnable",0x7ac}, {"GIEnableAsync",0x7b8}, {"GIShowCameraCellLocator",0x7bc},
{"GIShowImposters",0x7bd}, {"GIShowListeners",0x7be}, {"GIShowCaptureView",0x7bf}, {"GICaptureSkyEveryFrame",0x7c0},
{"GIEnablePixelDebug",0x7c1}, {"GIEnableRender",0x7e8}, {"ShowOnlyGI",0x7e9}, {"GIEnableUpdates",0x7ec},
{"GIEnableMultiBounce",0x7f8}, {"GIEnableSky",0x7f9}, {"GIEnableSun",0x7fa}, {"GIEnableLights",0x7fb},
{"GIEnableBakeOnlyLights",0x7fc}, {"GIEnableEmissivePrim",0x7fd}, {"GIEnableProbeBlending",0x7fe}, {"GIEnableAreasOfInterest",0x7ff},
{"GIEnableBackgroundAOI",0x800}, {"GIEnableDefaultCameraAOI",0x801}, {"GIEnableLightCutoff",0x818}, {"GIEnableLightMinAngle",0x819},
{"wind_overrideEnable",0x830}, {"r_windSimEnable",0x85c}, {"r_windSimAsync",0x85d}, {"r_windSimShowStats",0x85e},
{"r_windSimShowSim",0x85f}, {"r_windSimShowEmitters",0x860}, {"r_windSimShowFlowFields",0x861}, {"showParticle",0x870},
{"showParticleGroup_Normal",0x871}, {"showParticleGroup_UltraLowRes",0x872}, {"showParticleGroup_BelowWater",0x873}, {"showParticleGroup_Distortion",0x876},
{"showParticleGroup_MotionBlur",0x877}, {"showParticleGroup_Fog",0x878}, {"showParticleGroup_WaterDisplace",0x879}, {"showParticleGroup_WaterDisplaceMicro",0x87a},
{"showParticleGroup_GroundDisplace",0x87b}, {"showParticleGroup_RainDisplace",0x87c}, {"showParticleGroup_ScreenOverlay",0x87d}, {"showParticleModels",0x882},
{"showParticle_Wireframe",0x888}, {"showParticle_Overdraw",0x889}, {"showParticle_Lighting",0x88a}, {"showParticle_Displacement",0x88b},
{"showParticle_Errors",0x88c}, {"showParticle_Name",0x88d}, {"showParticle_InstanceIdx",0x88e}, {"showParticle_Transform",0x88f},
{"showParticle_Count",0x890}, {"showParticle_Range",0x891}, {"showParticle_Age",0x892}, {"showParticle_Lod",0x893},
{"showParticle_Loop",0x894}, {"showParticle_TimeGroup",0x895}, {"filterParticle_ActiveLod",0x89c}, {"filterParticle_Ancient",0x89d},
{"filterParticle_AncientInactive",0x89e}, {"filterParticle_EmitFromSkinnedMesh",0x89f}, {"particleEnableAsyncCompute",0x8b8}, {"showParticle_BasicStats",0x8dc},
{"fog_enable",0x8e0}, {"fog_enableAsyncCompute",0x8e1}, {"fog_enableDitherXY",0x8e2}, {"fog_enableDitherZ",0x8e3},
{"fog_enableParticles",0x8e4}, {"fog_apply",0x8e5}, {"fogAudit_enable",0x918}, {"fogAudit_sun",0x919},
{"fogAudit_dir",0x91a}, {"fogAudit_point",0x91b}, {"fogAudit_spot",0x91c}, {"fogAudit_volume",0x91d},
{"fogAudit_shadow",0x91e}, {"fogAudit_gobo",0x91f}, {"fogAudit_enableVisualizer",0x920}, {"r_waterEnableGeo",0x928},
{"r_waterEnableSim",0x929}, {"r_waterEnableAsyncCompute",0x92a}, {"r_waterEnableCameraSnap",0x92b}, {"r_waterShowStats",0x92c},
{"r_waterReset",0x92d}, {"r_waterEnableDebugWetAmount",0x92e}, {"r_waterEnableDebugDirtyAmount",0x92f}, {"r_tessellationEnable",0x968},
{"r_tessellationEnableAsyncCompute",0x969}, {"r_tessellationEnableObjectOcclusion",0x96c}, {"r_tessellationEnableTriangleOcclusion",0x96d}, {"r_tessellationEnableBackfaceCulling",0x96e},
{"r_tessellationForceMinDisplacement",0x96f}, {"r_tessellationForceMinTessellation",0x970}, {"r_tessellationShowVertexSharing",0x971}, {"r_tessellationShowOnlyTessellatedObjects",0x972},
{"r_tessellationShowOnlyTessellatedObjectsInRange",0x973}, {"r_EnableRainBlockers",0x99c}, {"r_furEnable",0x9a4}, {"r_furEnableUndercoat",0x9a5},
{"r_furEnableOvercoat",0x9a6}, {"r_furEnableOcclusion",0x9a7}, {"r_furShowPlayerCapsule",0x9a8}, {"r_furInteractiveDebug",0x9b0},
{"r_furSimulateWhilePaused",0x9b1}, {"r_enableVirtualGeometry",0x9e0}, {"r_virtualGeometryWarnInactive",0x9e1}, {"r_showVirtualGeometrySoundEmitters",0x9f4},
{"r_debugVirtualGeometrySoundEmitters",0x9f5}, {"r_enableVirtualGeometryOcclusion",0x9f6}, {"r_virtualGeometryDisplacement_Enable",0xa08}, {"r_virtualGeometryDisplacement_ShowDisplacers",0xa09},
{"r_virtualGeometryDisplacement_ShowTexture",0xa0a}, {"anim_enableSkinning",0xa20}, {"anim_enableBlendshapes",0xa21}, {"anim_enableFollicles",0xa22},
{"Ssao_DoTemporalBlur",0xa28}, {"Ssao_UseDirectionalAO",0xa29}, {"Ssao_UseReflectionAO",0xa2a}, {"r_bloomEnable",0xa50},
{"r_bloomOverrideEnable",0xa58}, {"r_vignetteEnable",0xa70}, {"r_vignetteOverrideEnable",0xa74}, {"r_motionBlurEnable",0xa88},
{"r_aaEnableTemporalProjectMatrixJitter",0xaa8}, {"r_aaEnableTemporalDitherBuffer",0xaa9}, {"r_exposureEnable",0xae0}, {"r_exposureInstant",0xae1},
{"r_exposureEyeAdaptEnable",0xb00}, {"r_exposureOverride",0xb0c}, {"r_ignorePostBlendModeRenderSettings",0xb94}, {"r_renderSettingsDisableColorGrade",0xba0},
{"r_colorGradeUseDefaultSettings",0xbb0}, {"r_colorGradeOverrideEnable",0xbb1}, {"r_dofEnable",0xc08}, {"r_dofShowValues",0xc09},
{"r_dofOverrideEnable",0xc0c}, {"filmGrain_enable",0xc28}, {"filmGrain_enableOverride",0xc2c}, {"filmGrain_animate",0xc2d},
{"lensDebris_enable",0xc38}, {"ShowPostGradient",0xc40}, {"r_skirtEnable",0xc44}, {"r_EnableTwoPassSkirtRendering",0xc45},
{"r_projectedDecalEnable",0xc46}, {"r_decalEnableSortOrderError",0xc47}, {"r_forceShadowLOD",0xc5c}, {"r_pixelSizeOverrideEnable",0xc5d},
{"r_ModelFadeOutOverrideEnable",0xc64}, {"r_tempBool0",0xc7c}, {"r_tempBool1",0xc7d}, {"r_DoRenderDocCapture",0xc90},
{"profileEnableGpu",0xc94}, {"profileOutputMeshStats",0xc95}, {"profileGatherIndexCount",0xc96}, {"groupCulling",0xc9c},
{"threadedCulling",0xc9d}, {"threadedRendering",0xc9e}, {"threadedSumbit",0xc9f}, {"enableAsyncCompute",0xca0},
{"cullZeroIndexIndirectCalls",0xca8}, {"useSunShadowIndices",0xca9}, {"doIndexBufferCulling",0xcaa}, {"doSunShadowIndexBufferCulling",0xcab},
{"forceUseLastIndexBufferCullingResults",0xcac}, {"r_gpuPickingPrintResults",0xccc}, {"r_gpuPicking_AddRemoveDebugCullGUID",0xccd}, {"r_gpuPicking_ClearAllDebugCullGUID",0xcce},
{"enableForceClear",0xcd0}, {"enableRandomClearColor",0xcd1}, {"enableOccluderRandomClearColor",0xcd2}, {"enableOccluderRandomClearColorForceSingleColor",0xcd3},
{"disableDynamicGeometry",0xcd4}, {"renderOnlyDefaultMaterials",0xcd5}, {"renderOnlySunShadowGroupCascade0",0xcd6}, {"renderOnlySunShadowGroupCascade1",0xcd7},
{"renderOnlySunShadowGroupCascade2",0xcd8}, {"renderOnlySunShadowGroupCascade3",0xcd9}, {"renderOnlySpotShadowGroupDefault",0xcdb}, {"renderOnlySpotShadowGroupDynamic",0xcdc},
{"renderOnlySpotShadowGroupCustomA",0xcdd}, {"renderOnlySpotShadowGroupCustomB",0xcde}, {"renderOnlySpotShadowGroupMainPlayer",0xcdf}, {"r_EnableRandomDebugFlashFeature",0xce0},
{"r_showMainFOVY",0xce1}, {"r_disableXPRRendering",0xce2}, {"r_EnableToolOcclusionMaterial",0xce3}, {"r_ShowCoplanarGeometry",0xce4},
{"r_ShowBoundingVolumes",0xce5}, {"r_ForceGpuWaitForPrevFrame",0xce6}, };
constexpr uint64_t kConvarTablePointer = 0x900000000ull + 0x26d22f0ull; // eboot 01.007.000

struct Window {
	std::vector<std::string> cmds;
	std::vector<Switch>      switches;
	std::string              text;
	bool                     base = false;
};
struct Rec { // una ventana en un ciclo
	uint32_t frames = 0, over33 = 0;
	double   cpu = 0, busy = 0, busy_p99 = 0, busy_max = 0, frame_max = 0, draws = 0, dispatches = 0;
	double   proc = 0; // (aparcar1) CPU de todo el proceso, ms por segundo de la ventana
	double   frame = 0, frame_p99 = 0; // (modesto1) fotograma medio y su p99 (flip a flip)
};
struct State {
	std::vector<Window>                   windows;
	std::vector<std::atomic<int>*>        all_switches;
	int                                   seg = 10, asiento = 2, inicio = 30;
	bool                                  started = false;
	std::vector<std::string>              cv_names;    // (convar-bool) convares booleanas nombradas en alguna ventana
	std::vector<uint32_t>                 cv_ids;
	std::vector<int>                      cv_saved;    // valor del juego al empezar (-1: no leido)
	bool                                  cv_captured = false;
	bool                                  cv_restore  = true;
	std::vector<std::string>              pending;     // ordenes de la ventana en curso (restauraciones + las suyas)
	std::chrono::steady_clock::time_point t0 {}, window_start {}, last_flip {};
	int                                   current = -1, cycle = 0;
	size_t                                next    = 0; // la siguiente orden de la ventana actual
	uint32_t                              flips   = 0;
	bool                                  counting = false;
	// acumulado de la ventana en curso (solo fotogramas contados)
	uint32_t frames = 0, over33 = 0;
	double   cpu = 0, busy = 0, busy_max = 0, frame_max = 0;
	double   frame_sum = 0;          // (modesto1)
	uint32_t hist[Bins] {};
	uint32_t frame_hist[Bins] {};    // (modesto1) fotograma en pasos de 0,25 ms
	uint64_t calls0[MedirFases::Kinds] {};
	double   proc0 = 0; // (aparcar1) ProcessCpuMs al empezar a contar
	uint64_t gpu0_f = 0, gpu0_busy = 0, gpu0_g[AbMemGpu::Grupos] {}; // (12-11) GPU acumulada al empezar a contar
	std::chrono::steady_clock::time_point count_start {};
	uint64_t last_cycles = 0;
	int64_t  last_idle   = 0;
	Rec      rec[Windows][Cycles] {};
	bool     have[Windows][Cycles] {};
	// TSC -> ns (de CurrentThreadCycles, que en Windows cuenta en ticks del TSC)
	uint64_t                              tsc0 = 0;
	std::chrono::steady_clock::time_point clk0 {};
};
inline State g_state; // (hilo de render solo)

inline int EnvInt(const char* name, int def, int lo, int hi) {
	const char* v = std::getenv(name);
	if (v == nullptr || *v == '\0') return def;
	return std::clamp(std::atoi(v), lo, hi);
}

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CONVAR_AB");
		// (rend-peq) KYTY_REND_PEQ_AB=1 sin KYTY_CONVAR_AB: base contra KYTY_REND_PEQ=1, ventanas de 5 s.
		const char* rp = std::getenv("KYTY_REND_PEQ_AB");
		const bool  rend_peq_ab = (v == nullptr || *v == '\0') && rp != nullptr && *rp == '1';
		if (rend_peq_ab) v = "base|KYTY_REND_PEQ=1";
		if (v == nullptr || *v == '\0') return false;
		auto&       s = g_state;
		std::string text(v);
		size_t      at = 0;
		s.seg     = EnvInt("KYTY_CONVAR_AB_SEG", rend_peq_ab ? 5 : 10, 4, 120);
		s.asiento = EnvInt("KYTY_CONVAR_AB_ASIENTO", 2, 0, s.seg - 2);
		s.inicio  = EnvInt("KYTY_CONVAR_AB_INICIO", 30, 0, 600);
		s.cv_restore = EnvInt("KYTY_CONVAR_AB_RESTAURAR", 1, 0, 1) == 1;
		while (at <= text.size() && static_cast<int>(s.windows.size()) < Windows) {
			const size_t      end = std::min(text.find('|', at), text.size());
			Window            w;
			const std::string window = text.substr(at, end - at);
			w.text                   = window;
			for (size_t a = 0; a <= window.size();) {
				const size_t b    = std::min(window.find(',', a), window.size());
				std::string  item = window.substr(a, b - a);
				a                 = b + 1;
				while (!item.empty() && item.front() == ' ') item.erase(item.begin());
				while (!item.empty() && item.back() == ' ') item.pop_back();
				if (item.empty()) continue;
				if (item == "base") {
					w.base = true;
				} else if (const size_t e = item.find('='); item.rfind("KYTY_", 0) == 0 && e != std::string::npos) {
					Switch sw;
					sw.slot  = AbInterruptores::Register(item.data(), e);
					sw.value = std::atoi(item.c_str() + e + 1);
					sw.name  = item.substr(0, e);
					if (sw.slot != nullptr) {
						w.switches.push_back(sw);
						if (std::find(s.all_switches.begin(), s.all_switches.end(), sw.slot) == s.all_switches.end())
							s.all_switches.push_back(sw.slot);
					}
				} else if (const size_t c = item.find(':'); c != std::string::npos && c > 0) {
					w.cmds.push_back("+" + item.substr(0, c) + " " + item.substr(c + 1));
					const std::string nm = item.substr(0, c);
					for (const auto& bc: kBoolConvars)
						if (nm == bc.name && std::find(s.cv_names.begin(), s.cv_names.end(), nm) == s.cv_names.end()) {
							s.cv_names.push_back(nm);
							s.cv_ids.push_back(bc.id);
							s.cv_saved.push_back(-1);
						}
				}
			}
			if (!w.cmds.empty() || !w.switches.empty() || w.base) s.windows.push_back(std::move(w));
			at = end + 1;
		}
		if (at <= text.size())
			std::printf("[convar-ab] AVISO: mas de %d ventanas; lo que sigue a la ventana %d NO se usa: \"%s\"\n", Windows, Windows - 1,
			            text.substr(at).c_str());
		if (std::none_of(s.windows.begin(), s.windows.end(), [](const Window& w) { return w.base; }) && !s.windows.empty())
			s.windows[0].base = true;
		AbInterruptores::g_ready.store(true, std::memory_order_release);
		std::printf("[convar-ab] KYTY_CONVAR_AB: %zu ventanas de %d s en ciclo (las %d primeras de cada una no cuentan); empieza "
		            "tras %d s seguidos de vista 3D\n",
		            s.windows.size(), s.seg, s.asiento, s.inicio);
		for (size_t i = 0; i < s.windows.size(); ++i) {
			std::printf("[convar-ab]  ventana %zu%s:", i, s.windows[i].base ? " (BASE)" : "");
			for (const auto& c: s.windows[i].cmds) std::printf(" \"%s\"", c.c_str());
			for (const auto& sw: s.windows[i].switches)
				std::printf(" %s=%d", sw.name.c_str(), sw.value);
			std::printf("\n");
		}
		std::fflush(stdout);
		return s.windows.size() >= 2;
	}();
	return on;
}

inline double Percentile(const uint32_t* hist, uint32_t total, double q) {
	if (total == 0) return 0.0;
	const auto want = static_cast<uint32_t>(std::ceil(q * total));
	uint32_t   sum  = 0;
	for (int i = 0; i < Bins; ++i) {
		sum += hist[i];
		if (sum >= want) return (i + 1) * 0.25;
	}
	return Bins * 0.25;
}

// (convar-bool) Lee una vez, antes de la primera orden, el valor que el juego tiene en cada convar booleana nombrada.
inline void CaptureBools() {
	auto& s = g_state;
	if (s.cv_captured || s.cv_names.empty()) return;
	s.cv_captured  = true;
	uint64_t table = 0;
	if (!Libs::LibKernel::Memory::NativeGuardedRead(&table, reinterpret_cast<const void*>(kConvarTablePointer), sizeof(table)) ||
	    table == 0) {
		std::printf("[convar-ab] convar-bool: no se pudo leer la tabla de convars (otra version?): sin restauracion\n");
		return;
	}
	for (size_t i = 0; i < s.cv_names.size(); ++i) {
		uint8_t v = 0xff;
		if (Libs::LibKernel::Memory::NativeGuardedRead(&v, reinterpret_cast<const void*>(table + s.cv_ids[i]), 1) && v <= 1)
			s.cv_saved[i] = v;
		std::printf("[convar-ab] convar-bool: valor del juego %s = %s\n", s.cv_names[i].c_str(),
		            s.cv_saved[i] < 0 ? "?? (no se restaura)" : (s.cv_saved[i] != 0 ? "true" : "false"));
	}
	std::fflush(stdout);
}

// Cierra la ventana en curso: su linea y su registro.
inline void CloseWindow() {
	auto& s = g_state;
	if (!s.counting || s.current < 0 || s.frames == 0) return;
	const double n = s.frames;
	Rec          r;
	r.frames    = s.frames;
	r.over33    = s.over33;
	r.cpu       = s.cpu / n;
	r.busy      = s.busy / n;
	r.busy_p99  = Percentile(s.hist, s.frames, 0.99);
	r.busy_max  = s.busy_max;
	r.frame_max = s.frame_max;
	r.frame     = s.frame_sum / n;                                    // (modesto1)
	r.frame_p99 = Percentile(s.frame_hist, s.frames, 0.99);          // (modesto1)
	r.draws      = static_cast<double>(MedirFases::g_calls_total[MedirFases::KDraw].load(std::memory_order_relaxed) - s.calls0[0]) *
	               MedirFases::Sample / n;
	r.dispatches = static_cast<double>(MedirFases::g_calls_total[MedirFases::KDispatch].load(std::memory_order_relaxed) - s.calls0[1]) *
	               MedirFases::Sample / n;
	{ // (aparcar1) CPU del proceso entero en la ventana (render + juego + ayudantes + shaders de fondo)
		const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - s.count_start).count();
		r.proc            = secs > 0.5 ? (LocalPlatform::ProcessCpuMs() - s.proc0) / secs : 0.0;
	}
	const int c = s.cycle % Cycles;
	s.rec[s.current][c]  = r;
	s.have[s.current][c] = true;
	std::printf("[convar-ab] ventana %d ciclo %d%s: %u fot, cpu %.2f ms/fot, ocupado %.2f ms (p99 %.2f, max %.2f), fotograma max "
	            "%.1f ms, >33 ms %u; fotograma medio %.2f ms (p99 %.2f); draws %.0f/fot dispatches %.0f/fot; proceso %.0f ms CPU/s\n",
	            s.current, s.cycle, s.windows[static_cast<size_t>(s.current)].base ? " (BASE)" : "", r.frames, r.cpu, r.busy, r.busy_p99,
	            r.busy_max, r.frame_max, r.over33, r.frame, r.frame_p99, r.draws, r.dispatches, r.proc);
	{ // (12-11) GPU (gpu-tiempo, KYTY_TECHO=1) y memoria de la misma ventana
		const uint64_t gf = AbMemGpu::g_gpu_frames.load(std::memory_order_relaxed) - s.gpu0_f;
		uint64_t       ram = 0, vram = 0;
		if (const auto m = AbMemGpu::g_muestra.load(std::memory_order_acquire); m != nullptr) m(&ram, &vram);
		std::printf("[ab-mem-gpu] ventana %d ciclo %d%s: RAM privada %llu MiB, VRAM en uso %llu MiB | ", s.current, s.cycle,
		            s.windows[static_cast<size_t>(s.current)].base ? " (BASE)" : "", static_cast<unsigned long long>(ram),
		            static_cast<unsigned long long>(vram));
		if (gf == 0) {
			std::printf("GPU sin dato (KYTY_TECHO=1)\n");
		} else {
			const double fd = static_cast<double>(gf);
			std::printf("GPU ocupada %.3f ms/fot (%llu fot)", static_cast<double>(AbMemGpu::g_gpu_busy_us.load() - s.gpu0_busy) / 1000.0 / fd,
			            static_cast<unsigned long long>(gf));
			const int ng = AbMemGpu::g_ngrupos.load(std::memory_order_relaxed);
			// (gpu-ligera) Sin el sitio de cada DCB (KYTY_GPU_PASES=1 / KYTY_CENSO_DCB=1) todo es "emulador": no imprimir
			// pases a 0.000 como si fueran medida.
			uint64_t con_sitio = 0;
			for (int g = 0; g + 1 < ng; ++g) con_sitio += AbMemGpu::g_gpu_grupo_us[g].load() - s.gpu0_g[g];
			if (con_sitio == 0)
				std::printf("; por pase: sin dato (KYTY_GPU_PASES=1)");
			else
				for (int g = 0; g < ng && AbMemGpu::g_nombres != nullptr; ++g)
					std::printf("; %s %.3f", AbMemGpu::g_nombres[g],
					            static_cast<double>(AbMemGpu::g_gpu_grupo_us[g].load() - s.gpu0_g[g]) / 1000.0 / fd);
			std::printf("\n");
		}
	}
	std::fflush(stdout);
}

// RESUMEN al cerrar un ciclo: cada ventana contra sus bases vecinas (anterior y siguiente en el orden), ciclo a ciclo.
inline void Summary() {
	auto&     s  = g_state;
	const int nw = static_cast<int>(s.windows.size());
	const int nc = std::min(s.cycle + 1, Cycles);
	std::printf("[convar-ab] RESUMEN tras %d ciclo(s) (cada ventana frente a sus bases vecinas del mismo ciclo; - = gana)\n", nc);
	for (int w = 0; w < nw; ++w) {
		if (s.windows[static_cast<size_t>(w)].base) continue;
		double sum_d = 0, sum_p99 = 0, sum_max = 0, sum_cpu = 0, sum_ref = 0, sum_proc = 0, sum_fr = 0, sum_frp99 = 0;
		int    used = 0, moved = 0;
		char   per[512];
		int    at = 0;
		per[0]    = '\0';
		for (int c = 0; c < nc; ++c) {
			if (!s.have[w][c]) continue;
			// base anterior y siguiente (en el orden del ciclo; la siguiente puede ser del ciclo de despues)
			const Rec* refs[2] {};
			for (int k = 1; k < nw && refs[0] == nullptr; ++k) {
				int wi = w - k, ci = c;
				if (wi < 0) wi += nw, --ci;
				if (ci < 0) break;
				if (s.windows[static_cast<size_t>(wi)].base) refs[0] = s.have[wi][ci] ? &s.rec[wi][ci] : nullptr;
				if (s.windows[static_cast<size_t>(wi)].base) break;
			}
			for (int k = 1; k < nw && refs[1] == nullptr; ++k) {
				int wi = w + k, ci = c;
				if (wi >= nw) wi -= nw, ++ci;
				if (ci >= nc) break;
				if (s.windows[static_cast<size_t>(wi)].base) refs[1] = s.have[wi][ci] ? &s.rec[wi][ci] : nullptr;
				if (s.windows[static_cast<size_t>(wi)].base) break;
			}
			double ref_cpu = 0, ref_p99 = 0, ref_max = 0, ref_draws = 0, ref_proc = 0, ref_fr = 0, ref_frp99 = 0;
			int    nref = 0;
			for (const Rec* r: refs)
				if (r != nullptr)
					ref_cpu += r->cpu, ref_p99 += r->busy_p99, ref_max += r->busy_max, ref_draws += r->draws, ref_proc += r->proc,
					    ref_fr += r->frame, ref_frp99 += r->frame_p99, ++nref;
			if (nref == 0) continue;
			ref_cpu /= nref, ref_p99 /= nref, ref_max /= nref, ref_draws /= nref, ref_proc /= nref, ref_fr /= nref, ref_frp99 /= nref;
			// escena movida: las dos bases difieren en draws mas de un 5 %
			const bool bad = nref == 2 && refs[0]->draws > 0 && std::fabs(refs[0]->draws - refs[1]->draws) > 0.05 * refs[0]->draws;
			const Rec& r   = s.rec[w][c];
			if (at < static_cast<int>(sizeof(per)))
				at += std::snprintf(per + at, sizeof(per) - static_cast<size_t>(at), " %+.2f%s", r.cpu - ref_cpu, bad ? "(movido)" : "");
			if (bad) {
				++moved;
				continue;
			}
			sum_d += r.cpu - ref_cpu;
			sum_p99 += r.busy_p99 - ref_p99;
			sum_max += r.busy_max - ref_max;
			sum_cpu += r.cpu;
			sum_ref += ref_cpu;
			sum_proc += r.proc - ref_proc;
			sum_fr += r.frame - ref_fr;          // (modesto1)
			sum_frp99 += r.frame_p99 - ref_frp99; // (modesto1)
			++used;
		}
		if (used == 0) {
			std::printf("[convar-ab]  ventana %d: sin datos validos (ciclos:%s) | %s\n", w, per, s.windows[static_cast<size_t>(w)].text.c_str());
			continue;
		}
		std::printf("[convar-ab]  ventana %d: cpu %+.2f ms/fot (%.2f frente a %.2f; por ciclo:%s), ocupado p99 %+.2f max %+.2f ms, "
		            "fotograma medio %+.2f ms p99 %+.2f ms, CPU del proceso %+.0f ms/s (%d ciclos validos, %d con la escena movida) | %s\n",
		            w, sum_d / used, sum_cpu / used, sum_ref / used, per, sum_p99 / used, sum_max / used, sum_fr / used, sum_frp99 / used,
		            sum_proc / used, used, moved, s.windows[static_cast<size_t>(w)].text.c_str());
	}
	std::fflush(stdout);
}

// Cada flip, hilo de render. `idle_ns`: espera acumulada del hilo de render por trabajo del juego (LiveControl). Apagado: una carga.
inline void OnFlip(int64_t idle_ns) {
	if (!On()) return;
	auto&      s   = g_state;
	const auto now = std::chrono::steady_clock::now();
	const bool scene = Blackbox::g_scene_frame.load(std::memory_order_relaxed) == 1 && !Blackbox::g_paused.load(std::memory_order_relaxed);
	const uint64_t cycles = LocalPlatform::CurrentThreadCycles();
	if (s.tsc0 == 0) s.tsc0 = __rdtsc(), s.clk0 = now;
	const double frame_ms = s.last_flip == std::chrono::steady_clock::time_point {}
	                            ? 0.0
	                            : std::chrono::duration<double, std::milli>(now - s.last_flip).count();
	const double idle_ms = s.last_idle != 0 ? static_cast<double>(idle_ns - s.last_idle) / 1e6 : 0.0;
	const uint64_t tsc   = __rdtsc();
	const double   ns_tick = tsc > s.tsc0 ? std::chrono::duration<double, std::nano>(now - s.clk0).count() / static_cast<double>(tsc - s.tsc0) : 0.0;
	const double   cpu_ms  = s.last_cycles != 0 && cycles > s.last_cycles ? static_cast<double>(cycles - s.last_cycles) * ns_tick / 1e6 : 0.0;
	s.last_flip   = now;
	s.last_idle   = idle_ns;
	s.last_cycles = cycles;

	if (!s.started) {
		const int64_t since = Blackbox::g_scene_frame_since.load(std::memory_order_relaxed);
		if (!scene || since == 0 || Blackbox::NowNs() - since < static_cast<int64_t>(s.inicio) * 1'000'000'000ll) return;
		s.started = true;
		s.t0      = now;
		std::printf("[convar-ab] empieza el ciclo (%d s seguidos de vista 3D)\n", s.inicio);
		std::fflush(stdout);
	}
	const auto secs   = std::chrono::duration_cast<std::chrono::seconds>(now - s.t0).count();
	const auto nw     = static_cast<long long>(s.windows.size());
	const int  want   = static_cast<int>((secs / s.seg) % nw);
	const int  cycle  = static_cast<int>(secs / s.seg / nw);
	if (want != s.current) {
		CloseWindow();
		if (s.current == static_cast<int>(nw) - 1) Summary();
		s.current  = want;
		s.cycle    = cycle;
		s.next     = 0;
		s.flips    = 0;
		s.counting = false;
		s.window_start = now;
		const auto& w  = s.windows[static_cast<size_t>(want)];
		CaptureBools();
		s.pending.clear();
		if (s.cv_restore)
			for (size_t i = 0; i < s.cv_names.size(); ++i) {
				if (s.cv_saved[i] < 0) continue;
				const std::string pre = "+" + s.cv_names[i] + " ";
				if (std::none_of(w.cmds.begin(), w.cmds.end(), [&](const std::string& c) { return c.rfind(pre, 0) == 0; }))
					s.pending.push_back(pre + (s.cv_saved[i] != 0 ? "true" : "false"));
			}
		s.pending.insert(s.pending.end(), w.cmds.begin(), w.cmds.end());
		for (auto* slot: s.all_switches) {
			int v = 0;
			for (const auto& sw: w.switches)
				if (sw.slot == slot) v = sw.value;
			slot->store(v, std::memory_order_relaxed);
		}
		CullBits::g_base_window.store(w.base, std::memory_order_relaxed); // (cull-bits: A = las bases)
		MedirFases::g_bda_side.store(MedirFases::Asiento, std::memory_order_relaxed);
		std::printf("[convar-ab] ventana %d (segundo %lld, ciclo %d)%s\n", want, static_cast<long long>(secs), cycle, w.base ? " BASE" : "");
		std::fflush(stdout);
	}
	const auto& cmds = s.pending;
	if (s.next < cmds.size()) {
		if ((s.flips++ % 3u) == 0) {
			const bool ok = Loader::DemonsSoulsWarp::QueueCommand(cmds[s.next]);
			if (!ok) std::printf("[convar-ab]  orden \"%s\" NO se pudo (otra version del juego)\n", cmds[s.next].c_str());
			++s.next;
		}
		return;
	}
	if (!s.counting) {
		if (now - s.window_start < std::chrono::seconds(s.asiento)) return;
		s.counting = true;
		s.frames = s.over33 = 0;
		s.cpu = s.busy = s.busy_max = s.frame_max = 0;
		s.frame_sum = 0; // (modesto1)
		std::fill(std::begin(s.hist), std::end(s.hist), 0u);
		std::fill(std::begin(s.frame_hist), std::end(s.frame_hist), 0u);
		s.calls0[0] = MedirFases::g_calls_total[MedirFases::KDraw].load(std::memory_order_relaxed);
		s.calls0[1] = MedirFases::g_calls_total[MedirFases::KDispatch].load(std::memory_order_relaxed);
		s.proc0       = LocalPlatform::ProcessCpuMs(); // (aparcar1)
		s.gpu0_f      = AbMemGpu::g_gpu_frames.load(std::memory_order_relaxed);
		s.gpu0_busy   = AbMemGpu::g_gpu_busy_us.load(std::memory_order_relaxed);
		for (int g = 0; g < AbMemGpu::Grupos; ++g) s.gpu0_g[g] = AbMemGpu::g_gpu_grupo_us[g].load(std::memory_order_relaxed);
		s.count_start = now;
		MedirFases::g_bda_side.store(3 + s.current, std::memory_order_relaxed);
		return; // (este fotograma empezo en el asiento)
	}
	if (!scene || frame_ms <= 0.0 || frame_ms > 1000.0) return;
	const double busy = std::max(0.0, frame_ms - idle_ms);
	++s.frames;
	CullBits::NoteFrame(); // (cull-bits: the [cull-bits] line's frames per side)
	s.cpu += cpu_ms;
	s.busy += busy;
	s.busy_max  = std::max(s.busy_max, busy);
	s.frame_max = std::max(s.frame_max, frame_ms);
	if (frame_ms > 33.4) ++s.over33;
	++s.hist[std::min(Bins - 1, static_cast<int>(busy / 0.25))];
	s.frame_sum += frame_ms;                                                // (modesto1)
	++s.frame_hist[std::min(Bins - 1, static_cast<int>(frame_ms / 0.25))]; // (modesto1)
}

} // namespace ConvarAb
