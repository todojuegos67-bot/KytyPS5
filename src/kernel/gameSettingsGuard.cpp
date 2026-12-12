#include "kernel/gameSettingsGuard.h"

#include "common/emulatorConfig.h"
#include "common/gameStarted.h"
#include "libs/controller.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace Kernel::GameSettingsGuard {

namespace {

constexpr uint64_t kRegCount  = 0x0addbf20; // u32 sections
constexpr uint64_t kRegArray  = 0x0addbf28; // u64 -> 16-byte entries sorted by crc
constexpr uint64_t kRegClosed = 0x0adcbf18; // u8 = 1 once every section is registered (INFORME-AJUSTES.md)
constexpr uint64_t kCrcTable  = 0x07e1e0d0; // 256 x u32

struct Target {
	std::string name;  // Seccion.Campo
	std::string value; // as written
	uint64_t    addr = 0;
	uint8_t     kind = 0;
	bool        resolved = false, failed = false, logged_fail = false;
	uint32_t    corrections = 0;
};

// ---- The game's own modes (Ghidra, eboot PPSA03671 v01.001.005, image base 0) ----
// Frame pacer: renderer object &DAT_0bea3d48 (FUN_03f221df -> FUN_03f84590(&DAT_0bea3d48, ...)).
//  +0x729c (0x0beaafe4) requested frame mode, +0x72a0 (0x0beaafe8) effective mode (FUN_03f2f310: the requested one, or
//  4/6/8 from the table 0x08167b34 when the TV has no 120 Hz), +0x72a4 (0x0beaafec) this frame's mode (FUN_03f39280
//  copies 0x0beaafe8 into it every frame). Target rate per mode: float at 0x9b7c068 + mode*0x10:
//  0 none, 1 VRR (display rate), 2 120, 3 90, 4 60, 5 40, 6 30, 7 24, 8 20, 9 75, 10 144, 11 240.
//  FUN_03f84590: `if (mode == 0) goto end` -> mode 0 skips the whole pacer: no GPU wait-until-time packet, swap
//  interval DAT_0beab014 = 0 -> Present(rate 0) (FUN_03f85320 -> FUN_03f611d0 -> sceVideoOutSetFlipRate).
//  The game picks the mode in FUN_02407440 (PlayerSettings apply): PerfSpecType 1 (Fidelity) -> 6 (30) or 5 (40 with
//  Visual120HzDisplayModeEnabled), 2 (Performance) -> 4 (60), then FUN_03f2f310(&DAT_0bea3d48, mode).
// PlayerSettings: static object 0x0a917ea8 (vtable 0x09110570, set at 0x02409f91); +0x20 -> values, 12 bytes per
//  option {float slot0, float slot1, u8 slot} (the game reads values + i*12 + slot*4: FUN_02407440 +0x2dc/+0x2e4 =
//  option 61, FUN_02408120 +0x3cc/+0x3d4 = option 81); +0x2c option count. Option names: table 0x09a46580 (index i).
//  61 PerfSpecType, 79 PowerSaverModeEnabled, 80 VisualAdvancedRayTracingEnabled, 81 Visual120HzDisplayModeEnabled,
//  85 VisualVRREnabled. Current PerfSpec: DAT_0bf74ed0 (read at run time by ~25 sites, `cmp ..,2` = Performance),
//  copy DAT_0ae1030c. 120 Hz option as applied: DAT_0beab4f8 / DAT_0beab4f9 (FUN_02408120).
constexpr uint64_t kFrameModeReq = 0x0beaafe4, kFrameModeEff = 0x0beaafe8, kFrameModeCur = 0x0beaafec;
constexpr uint64_t kPlayerSettings = 0x0a917ea8, kPlayerSettingsVtbl = 0x09110570;
constexpr uint64_t kPerfSpecCur = 0x0bf74ed0, kPerfSpecCopy = 0x0ae1030c, k120HzApplied = 0x0beab4f8;
const char* const  kModeNames[] = {"sin tope", "VRR", "120 fps", "90 fps", "60 fps", "40 fps", "30 fps", "24 fps", "20 fps", "75 fps", "144 fps", "240 fps"};

struct PlayerTarget {
	int      index = 0;
	float    value = 0;
	uint32_t corrections = 0;
};
std::vector<PlayerTarget> g_player;      // KYTY_WOLV_PLAYER="61=1;79=0;..."
bool                      g_uncap = false; // KYTY_WOLV_UNCAP=1
uint32_t                  g_mode_fixes = 0;

std::mutex          g_mutex;
std::vector<Target> g_targets;
std::atomic<bool>   g_started {false};
uint64_t            g_base = 0;

bool Read(uint64_t a, void* out, size_t n) {
#if defined(_WIN32)
	SIZE_T got = 0;
	return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(a), out, n, &got) != 0 && got == n;
#else
	std::memcpy(out, reinterpret_cast<const void*>(a), n);
	return true;
#endif
}
bool Write(uint64_t a, const void* in, size_t n) {
#if defined(_WIN32)
	SIZE_T put = 0;
	return WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(a), in, n, &put) != 0 && put == n;
#else
	std::memcpy(reinterpret_cast<void*>(a), in, n);
	return true;
#endif
}
template <class T> bool Get(uint64_t a, T* v) { return Read(a, v, sizeof(T)); }

uint32_t g_crc[256];
bool     g_crc_ok = false;
uint32_t Crc(const std::string& s) {
	uint32_t c = 0xedb88320u; // FUN_03a147b0: uVar14 = 0xedb88320; c = c >> 8 ^ T[(c ^ b) & 0xff]
	for (unsigned char b: s) c = (c >> 8) ^ g_crc[(c ^ b) & 0xffu];
	return c;
}

std::vector<Target> Parse(const std::string& spec) {
	std::vector<Target> v;
	size_t              i = 0;
	while (i < spec.size()) {
		size_t j = spec.find(';', i);
		if (j == std::string::npos) j = spec.size();
		std::string item = spec.substr(i, j - i);
		size_t      eq   = item.find('=');
		if (eq != std::string::npos && eq > 0) {
			Target t;
			t.name  = item.substr(0, eq);
			t.value = item.substr(eq + 1);
			v.push_back(t);
		}
		i = j + 1;
	}
	return v;
}

// "PerfSpec.X": the PerfSpec values the game applies (Ghidra, eboot PPSA03671 v01.001.005).
//  configs/system/system_PerfSpecs.config: kPS5_30 (Fidelity) = defaults, kPS5_60 (Performance) = GeometryLod 0.75.
//  PerfSpec type (schema crc 0x7981b10, types 0x7981b4c, offsets 0x7981bc0; defaults FUN_02aadb00): +0x8 Spec,
//  +0xc GeometryLod, +0x10 GeneralLod, +0x14 CsmLodCountBias (int), +0x18 ShadowDrawDist, +0x1c VolumetricFar,
//  +0x20 WeatherSplash, +0x24 WeatherMaxDrawDist, +0x28 WeatherDensity, +0x2c..0x2f clouds (bool), +0x30/+0x34 env probe.
//  FUN_02407440 (PlayerSettings apply) copies the spec of DAT_0bf74ed0 to the addresses below; the LOD pair is read by the
//  renderer every frame (vmulss [0x0beab5a8/ac], ~35 sites), the rest by FUN_024058a0 (hook 0x0bdfa5b8) that the
//  atmosphere blend FUN_03ebe330 calls: CSM count -= bias (if count > bias + 1), shadow / fog / weather *= multiplier.
struct PerfSpecField {
	const char* name;
	uint64_t    addr;
	uint8_t     kind;
};
constexpr PerfSpecField kPerfSpecFields[] = {
    {"GeometryLodScaleMultiplier", 0x0beab5a8, 0x08},
    {"GeneralLodScaleMultiplier", 0x0beab5ac, 0x08},
    {"CsmLodCountBias", 0x0a917ea8 + 0x118, 0x06},
    {"ShadowDrawDistMultiplier", 0x0a917ea8 + 0x11c, 0x08},
    {"VolumetricFarDistanceMultiplier", 0x0a917ea8 + 0x120, 0x08},
    {"WeatherVFXSplashRangeMultiplier", 0x0a917ea8 + 0x130, 0x08},
    {"WeatherParticlesMaxDrawDistanceMultiplier", 0x0a917ea8 + 0x134, 0x08},
    {"WeatherParticlesDensityMultiplier", 0x0a917ea8 + 0x138, 0x08},
};

uint8_t BoolValue(const std::string& v);

// ---- Ray tracing off, whole (KYTY_WOLV_RT_OFF_ALL; target "RT.ApagarTodo=1" in KYTY_GAME_SETTINGS) ----
// Ghidra (eboot PPSA03671 v01.001.005, image base 0). The game's RT is not a config field: there is no enable in
// RayTracingSettings/RTAOSettings (only budgets/distances) and the RaytracingEnabled/EnableSSR/EnableRayTracing names
// are editor viewport schemas. It is the global view settings 0x0beab428 (0x6a0 bytes, built by the static initializer
// FUN_03f332c0 -> FUN_03f32de0, which sets the RT enables to 1). Every scene submit FUN_03fb02b0 copies it into the frame
// packet (memcpy 0x6a0 at 0x3fb1711) -> FUN_03f13e20 memcpy 0x1360 into the render copy 0x0bea2940 (same offsets).
// When a view brings its own settings (view+0x2bd8) the global is saved to 0x0bec3ac8 and the RT enables (+0x3d0,
// +0x421, +0x44e, +0x464, +0x501) are put back from that copy every frame (0x3fb0451..0x3fb0493): so they are also
// written there. "Does the scene need ray tracing" (game 0x0251b9fe, 0x02541207, 0x03a41268, 0x03b2816f; render
// 0x03effb82, 0x03cdda92, 0x03ee37f1, 0x04113f56 ...): !(+0x3f3) && !(+0x0e5) && (+0x421 | +0x464 | +0x44e | +0x3d0):
// false -> no BVH/instances for the models, RayTracingUpdate (FUN_03ee7640) does not mark the TLAS ready (0x0bea339e),
// and the RT jobs (render job table 0x0be9f900: RayTracingSetResources 0x3ee71e0, RayTracingReflections 0x3ee8390,
// RayTracingUpdate 0x3ee7640, RayTracingLateBVHRefit 0x3ee8280, RayTracingFinal 0x3ee89b0, RtShadow 0x3d23a20,
// GenerateRTAO 0x3cdda70, BlendedRayTracing 0x3d18700) return at their first test. Substitutes of the game itself:
// ScreenSpaceReflection (0x3d18650) only skips SSR when RT reflections run (+0x421 and TLAS ready), else it does SSR;
// AO falls to the SSAO/XeGTAO jobs; shadows stay on shadow maps (RtShadow skips while +0x3ef != 0, the constructor
// default). +0x0e5 is reset to 0 by the game on every PlayerSettings apply (FUN_02407440, 0x2407925): kept by the loop.
// Ghidra, all readers (objdump of the eboot text, rip-relative refs; 10/12/2026 after the black-screen report):
//  +0x0e5 (0x0beab50d): 21 refs. Written only by PlayerSettings apply (0x2407925, = 0). Read only as the first two terms
//    of the "scene needs RT" test (0x251ba0b, 0x2541207, 0x3a41271/591/831, 0x3b2817c, 0x3cdda9f, 0x3ce5452,
//    0x3d1b1bb/5ef, 0x3d2a622, 0x3ee37fe/3f99, 0x3effb8f, 0x3f0655f, 0x3fb094a, 0x4113f5f, 0x46b2831), plus 0x3cc4131/
//    0x3cc416d (sky/probe pick 0x30/0x38 vs 0x2a40/0x2a48: same branch as with the four enables at 0). Render copy
//    0x0bea2a25: 22 refs, the same test. +0x3f3 (0x0beab81b): 20 refs, always beside +0x0e5 in that test.
//    -> both only force the test false, which the four enables at 0 already do: redundant, and +0x0e5 is fought by
//    the game on every settings apply. NOT written any more (logged only).
//  +0x3d0 (0xbeab7f8), +0x421 (0xbeab849), +0x44e (0xbeab876, 28 refs), +0x464 (0xbeab88c, 26 refs): the OR terms of
//    that test -> at 0 the test is false everywhere: no BVH/TLAS, RT jobs return, SSR/SSAO/shadow maps. Kept.
//  +0x501 (0xbeab929): NOT part of the test. Only reader 0x3cfec59 compares it with a cached copy [obj+0x599] and on a
//    change re-marks a 1M-entry table (a full rebuild of some instance cache); writers 0x3efa3eb/0x3f4509d/0x3fb0493.
//    Meaning not proven -> NOT written any more (logged only).
//  +0x3ef (render copy 0xbea2d2f, one reader 0x3d23bcb RtShadow): constructor default already 1 -> not written.
struct RtField {
	uint16_t    off;
	uint8_t     value;  // value when RT is off
	bool        backup; // also in the saved copy 0x0bec3ac8
	const char* name;
	bool        write = true; // false: only logged (Ghidra: redundant or not proven safe)
	uint8_t     levels = 0x1e; // bit n: written at KYTY_WOLV_RT_OFF_ALL = n (1 safe, 2 aggressive, 3 complete, 4 kill switch)
};
constexpr uint64_t kViewSettings = 0x0beab428, kViewSettingsSaved = 0x0bec3ac8;
constexpr RtField  kRtFields[] = {
    {0x0e5, 1, false, "SinRayTracing (vista +0x0e5, solo lectura)", false},
    {0x3f3, 1, true, "SinRayTracing2 (+0x3f3, solo nivel 4)", true, 0x10},
    {0x3d0, 0, true, "RTAO (+0x3d0; GenerateRTAO 0x3cdda70)"},
    {0x421, 0, true, "ReflejosRT (+0x421; SSR 0x3d18650 en su lugar)"},
    {0x44e, 0, true, "EfectoRT +0x44e (niveles 2-3)", true, 0x0c},
    {0x464, 0, true, "EfectoRT +0x464 (niveles 2-3)", true, 0x0c},
    {0x501, 0, true, "+0x501 (no es RT probado, solo lectura)", false},
    {0x3ef, 1, false, "SombrasRT apagadas (+0x3ef, solo lectura)", false},
};
constexpr size_t kRtCount = sizeof(kRtFields) / sizeof(kRtFields[0]);
// Black 3D image with level "everything" (user logs negro-rtoff-1440 / negro-d55418f, both RT.ApagarTodo=1; RT on with
// the same FSR4/1440p = image OK): the only bytes that really changed were +0x421 1->0, +0x44e 1->0 (+0x3d0, +0x464
// were already 0 in Performance) and RayTracingSettings.DisableModelInstances*. +0x44e (render copy 0xbea2d8e, 8 readers:
// 0x3b2876d, 0x3d173bc, 0x3edbb00/bd3d, 0x3eff3df/faf9, 0x41437f6, 0x4145eae) gates, together with +0x421, the RT
// lighting jobs of FUN_03d17380 / FUN_03edbaa0 / FUN_03efe300 / FUN_04142a90 (needs TLAS ready 0x0bea339e) and an
// extra constant of FUN_03b27ed0 (0x77e5bd4): no game fallback found for it (the PS5 never runs without RT).
// 10/12 Ghidra: all 8 render readers of +0x44e test (+0x44e | +0x421) [render copy 0xbea2d8e | 0xbea2d61], then
// !+0x0e5 (0xbea2a25) and !0x9b7c258[+0x58]: +0x44e is a second RT-reflection enable (blended/gloss surfaces next to
// SSR 0x3d18650 / BlendedRayTracing 0x3d18700), not GI. Sky/probe pick 0x3cc4131: +0x0e5/+0x3f3 give exactly the same
// branch as the four enables at 0 (0x30/0x38, no TLAS); the 0x2a40/0x2a48 set is chosen by +0x261 bit 0 (0xbeab689),
// not by RT: there is no hidden "probes instead of RT" path. Level 3 = level 2 without DisableModelInstances* (A/B).
// 11/12 Ghidra (Ray tracing = No for real, level 3 now the default): every reader of the four enables has its own non-RT
// branch, none leaves a lighting term at 0: Fog FUN_03b27ed0 (0x3b2876d) only puts cb[3] = 1.0 (RT) / 0 (no RT);
// WeatherGSplash 0x41437f6/0x4145eae put flag bit1 = FUN_03ee8430() (RT bound) in cb[7] -> 0 = raster path;
// FillLightLookup FUN_03edbaa0 (0x3edbb00) adds the RT light count [rdi+0x38] only with RT; FUN_03efe300 (LocalToneMap
// 0x3edb6e2 / GBufferObjectIdUpdate 0x3effa5b) reads the RT list 0xbdfafa0 only while 0xbea339c = 1, a flag set and
// cleared inside the RT-reflection sub-pass FUN_03d17380 (0x3d17819 / 0x3d1846d), else the scene bounds [0xbea3050];
// the RT block of ApplyLighting FUN_03d1b010 needs render +0x464 (0xbea2da4, 0 already in Performance). Ambient light:
// the probe/sky pick of 0x3cc4116..0x3cc422a uses offsets 0x30/0x38 with RT on AND off (0x2a40/0x2a48 only with +0x261
// bit 0); only the local flag [rbp-0xc38] (RT bound) changes -> no RT GI that replaces the probes, the diffuse ambient
// is the same. The only other change of the black level 2 was RayTracingSettings.DisableModelInstances*: level 3 does
// not write them.
// Level 1 (old Ray tracing = No): only RT reflections +0x421 (the game's SSR 0x3d18650 takes over) and RTAO
// +0x3d0 (SSAO); +0x44e/+0x464 and the BVH stay as the game has them. Level 2 = the old "everything" (black image).
// 11/12 Ghidra (black image of levels 2/3): +0x464 is already 0 in Performance, so level 3 vs level 1 = only +0x44e.
// +0x44e is not only an OR term: alone (behind +0x3f1 0xbeab819, NOT +0x3f3/+0x0e5) it gates the game's local-light list
// 0xbdfaf80/0xbdfaf88/0xbdfaf8c/0xbdfafa0: per-frame reset/build 0x3f11bf4, per-light add FUN_03ed8450 (0x3ed847f,
// called for lights with type&3==1 from 0x3eda010), list walk FUN_03ed9640 (0x3ed966c, from 0x3d76aa8), lighting mode
// passed to FUN_03edb4f0 (0x3ee4424: 1 = no list, 3 = list), and 0x3d2a841. With +0x44e = 0 the local lights never
// reach the lighting -> only sky/fog lit (the user's night jungle capture). Level 4 keeps +0x44e/+0x464 as the game has
// them and kills RT with +0x3f3 (0xbeab81b, render 0xbea2d33): its only readers are the "scene needs RT" test (20 refs:
// 0x251b9fe ... 0x46b2820, no BVH/TLAS, RT jobs return) and the RT jobs' own early-outs (21 render refs: 0x3d173af,
// 0x3d1867c, 0x3edbaf3, 0x3ee83c4, 0x41437e9 ...); no writer in the code (only static init/memcpy) -> the game never
// fights it. +0x3d0/+0x421 at 0 as level 1 (SSR/SSAO).
int      g_rt_off = -1; // -1 not asked, 0 back to the game's values, 1 RT = No (safe set), 2 aggressive, 3 = 2 without DisableModelInstances
uint8_t  g_rt_orig[kRtCount][2] {};
bool     g_rt_saved = false;
uint32_t g_rt_fixes = 0;

// "RT.ApagarTodo=1/0" is not a section of the game: taken out of the targets.
// Test switches (one .cmd, no rebuild): KYTY_WOLV_PERFSPEC=0 drops the PerfSpec.* writes, KYTY_WOLV_GAME_SETTINGS=0
// drops every other game setting (Render.*, RayTracingSettings.* ...); RT.ApagarTodo stays (KYTY_WOLV_RT_OFF_ALL).
bool EnvOff(const char* n) {
	const char* e = std::getenv(n);
	return e != nullptr && e[0] == '0';
}
void TakeRt(std::vector<Target>* v) {
	const bool no_perf = EnvOff("KYTY_WOLV_PERFSPEC"), no_game = EnvOff("KYTY_WOLV_GAME_SETTINGS");
	size_t     dropped = 0;
	for (auto it = v->begin(); it != v->end();) {
		const bool perf = it->name.rfind("PerfSpec.", 0) == 0;
		if (it->name != "RT.ApagarTodo" && ((perf && no_perf) || (!perf && no_game))) {
			it = v->erase(it);
			dropped++;
			continue;
		}
		// RT reach below the game's value (RayTracingSettings defaults FUN_043f87e0: +0x4 HibernateRadiusScale 500,
		// +0xc ModelRadiusScale 300, setters 0x43f88d0/0x43f88f0) takes scenery/objects out of the BVH: RT rays then
		// miss geometry that the raster image shows -> dark/odd patches (user log rt-sombras: 200/300). Raised to the
		// game's value; KYTY_WOLV_RT_RADIUS_MIN=0 keeps the lower value (A/B test).
		if (!EnvOff("KYTY_WOLV_RT_RADIUS_MIN")) {
			const double min = it->name == "RayTracingSettings.ModelRadiusScale" ? 300.0 : it->name == "RayTracingSettings.HibernateRadiusScale" ? 500.0 : 0.0;
			if (min > 0.0 && std::atof(it->value.c_str()) < min) {
				std::fprintf(stderr, "[rt] alcance %s=%s por debajo del valor del juego: subido a %.0f (KYTY_WOLV_RT_RADIUS_MIN=0 lo deja)\n",
				             it->name.c_str(), it->value.c_str(), min);
				char b[32];
				std::snprintf(b, sizeof(b), "%.1f", min);
				it->value = b;
			}
		}
		if (it->name == "RT.ApagarTodo") {
			g_rt_off = it->value == "4" ? 4 : it->value == "3" ? 3 : it->value == "2" ? 2 : BoolValue(it->value);
			it       = v->erase(it);
		} else {
			++it;
		}
	}
	if (no_perf || no_game)
		std::fprintf(stderr, "[ajustes-juego] interruptores de prueba: PerfSpec %s, ajustes del juego %s (%zu quitados)\n",
		             no_perf ? "NO (KYTY_WOLV_PERFSPEC=0)" : "si", no_game ? "NO (KYTY_WOLV_GAME_SETTINGS=0)" : "si", dropped);
}

void ImposeRt(double t, bool enforce, bool snapshot) {
	if (g_rt_off < 0) return;
	const uint64_t g = g_base + kViewSettings, b = g_base + kViewSettingsSaved;
	if (!g_rt_saved) {
		for (size_t i = 0; i < kRtCount; i++) {
			Get(g + kRtFields[i].off, &g_rt_orig[i][0]);
			Get(b + kRtFields[i].off, &g_rt_orig[i][1]);
		}
		g_rt_saved = true;
	}
	std::string changed, all;
	for (size_t i = 0; i < kRtCount; i++) {
		const auto&   f    = kRtFields[i];
		uint8_t       now  = 0;
		if (!Get(g + f.off, &now)) continue;
		const bool    mine = f.write && (g_rt_off == 0 || (f.levels >> g_rt_off & 1));
		const uint8_t want = !mine ? now : g_rt_off >= 1 ? f.value : g_rt_orig[i][0];
		char item[128];
		std::snprintf(item, sizeof(item), "%s%s=%u", all.empty() ? "" : "; ", f.name, want);
		all += item;
		if (now != want && enforce) {
			Write(g + f.off, &want, 1);
			std::snprintf(item, sizeof(item), "%s%s=%u (era %u)", changed.empty() ? "" : "; ", f.name, want, now);
			changed += item;
		}
		if (f.backup && mine && enforce) {
			const uint8_t wb  = g_rt_off >= 1 ? f.value : g_rt_orig[i][1];
			uint8_t       nb  = 0;
			if (Get(b + f.off, &nb) && nb != wb) Write(b + f.off, &wb, 1);
		}
	}
	if (snapshot) {
		// The game's own test (0x3effb82...): !(+0x3f3) && !(+0x0e5) && (+0x421 | +0x464 | +0x44e | +0x3d0).
		uint8_t v[6] {};
		const uint16_t o[6] = {0x3f3, 0x0e5, 0x421, 0x464, 0x44e, 0x3d0};
		for (int k = 0; k < 6; k++) Get(g + o[k], &v[k]);
		const bool needs = !v[0] && !v[1] && (v[2] | v[3] | v[4] | v[5]);
		std::fprintf(stderr, "[rt] prueba del juego \"la escena necesita RT\" = %s (+0x3f3=%u +0x0e5=%u +0x421=%u +0x464=%u +0x44e=%u +0x3d0=%u)\n",
		             needs ? "si" : "no", v[0], v[1], v[2], v[3], v[4], v[5]);
	}
	if (snapshot)
		std::fprintf(stderr, "[rt] %s: %s (t=%.0f)\n",
		             g_rt_off == 4   ? "apagado nivel 4 (KYTY_WOLV_RT_OFF_ALL=4: +0x3f3=1 sin BVH/TLAS ni pases RT; +0x44e/+0x464 del juego para la lista de luces; +0x421/+0x3d0 a 0 -> SSR/SSAO)"
		             : g_rt_off == 3 ? "apagado COMPLETO (KYTY_WOLV_RT_OFF_ALL=3, por defecto: +0x421 +0x44e +0x464 +0x3d0 a 0 -> sin BVH/TLAS ni pases RT; SSR/SSAO/mapas de sombras/sondas del juego; DisableModelInstances sin tocar)"
		             : g_rt_off == 2 ? "apagado AGRESIVO (KYTY_WOLV_RT_OFF_ALL=2: +0x421 +0x44e +0x464 +0x3d0 y sin instancias BVH)"
		             : g_rt_off == 1 ? "apagado seguro (KYTY_WOLV_RT_OFF_ALL=1: reflejos RT +0x421 -> SSR, RTAO +0x3d0 -> SSAO; resto del juego)"
		                             : "encendido (valores del juego)", all.c_str(), t);
	if (!changed.empty() && (g_rt_fixes++ < 20 || (g_rt_fixes & 1023) == 0))
		std::fprintf(stderr, "[rt] t=%.1f %s: %s (vez %u)\n", t, g_rt_off >= 1 ? "apagado" : "devuelto al juego", changed.c_str(), g_rt_fixes);
	if (g_rt_off == 0 && changed.empty()) g_rt_off = -1; // back to the game's values: stop touching them
}

// Section and field through the game's own tables (as FUN_03a147b0 does).
bool Resolve(Target* t) {
	const size_t dot = t->name.find('.');
	if (dot == std::string::npos) return false;
	if (t->name.compare(0, dot, "PerfSpec") == 0) {
		for (const auto& f: kPerfSpecFields)
			if (t->name.compare(dot + 1, std::string::npos, f.name) == 0) {
				t->addr = g_base + f.addr;
				t->kind = f.kind;
				return true;
			}
		return false;
	}
	uint32_t count = 0;
	uint64_t arr   = 0;
	if (!Get(g_base + kRegCount, &count) || !Get(g_base + kRegArray, &arr) || count == 0 || arr == 0) return false;
	const uint32_t sc    = Crc(t->name.substr(0, dot));
	const uint32_t fc    = Crc(t->name.substr(dot + 1));
	uint64_t       entry = 0;
	for (uint32_t k = 0; k < count && k < 4096; k++) {
		uint32_t c = 0;
		if (!Get(arr + k * 16ull, &c)) return false;
		if (c == sc) {
			Get(arr + k * 16ull + 8, &entry);
			break;
		}
	}
	uint64_t inst = 0, type = 0, crcs = 0, kinds = 0, offs = 0;
	uint16_t n = 0;
	if (entry == 0 || !Get(entry + 8, &inst) || !Get(entry + 0x10, &type) || inst == 0 || type == 0) return false;
	if (!Get(type + 0x18, &n) || !Get(type + 0x58, &crcs) || !Get(type + 0x68, &kinds) || !Get(type + 0x88, &offs)) return false;
	for (uint16_t k = 0; k < n; k++) {
		uint32_t c = 0;
		if (!Get(crcs + k * 4ull, &c)) return false;
		if (c != fc) continue;
		uint32_t off = 0;
		if (!Get(offs + k * 4ull, &off) || !Get(kinds + k, &t->kind)) return false;
		t->addr = inst + off;
		return true;
	}
	return false;
}

bool IsFloat(const Target& t) { return t.kind == 0x08 || (t.kind != 0x06 && t.kind != 0x02 && t.kind != 0x0f && t.value.find('.') != std::string::npos); }
bool IsBool(const Target& t) { return t.kind == 0x0f; } // one byte in the game's structs: never write 4 (it would clear the next fields)
uint8_t BoolValue(const std::string& v) { return (v == "true" || v == "si" || std::strtoll(v.c_str(), nullptr, 10) != 0) ? 1 : 0; }

std::string Now(const Target& t) {
	char b[64] = "?";
	if (IsBool(t)) {
		uint8_t u = 0;
		if (Get(t.addr, &u)) std::snprintf(b, sizeof(b), "%u", u);
	} else if (IsFloat(t)) {
		float f = 0;
		if (Get(t.addr, &f)) std::snprintf(b, sizeof(b), "%g", static_cast<double>(f));
	} else {
		uint32_t u = 0;
		if (Get(t.addr, &u)) std::snprintf(b, sizeof(b), t.kind == 0x06 ? "%d" : "%u", t.kind == 0x06 ? static_cast<int>(u) : u);
	}
	return b;
}

bool Matches(const Target& t) {
	if (IsBool(t)) {
		uint8_t u = 0;
		return Get(t.addr, &u) && u == BoolValue(t.value);
	}
	if (IsFloat(t)) {
		float f = 0;
		return Get(t.addr, &f) && std::fabs(f - std::strtof(t.value.c_str(), nullptr)) < 1e-4f;
	}
	uint32_t u = 0;
	return Get(t.addr, &u) && u == static_cast<uint32_t>(std::strtoll(t.value.c_str(), nullptr, 10));
}

bool Impose(const Target& t) {
	if (IsBool(t)) {
		const uint8_t u = BoolValue(t.value);
		return Write(t.addr, &u, 1);
	}
	if (IsFloat(t)) {
		const float f = std::strtof(t.value.c_str(), nullptr);
		return Write(t.addr, &f, 4);
	}
	const auto u = static_cast<uint32_t>(std::strtoll(t.value.c_str(), nullptr, 10));
	return Write(t.addr, &u, 4);
}

const char* ModeName(uint32_t m) { return m < sizeof(kModeNames) / sizeof(kModeNames[0]) ? kModeNames[m] : "?"; }

const char* PlayerName(int i) {
	switch (i) {
		case 12: return "Audio3DEnabled";
		case 51: return "ControllerSpeakerMode";
		case 61: return "PerfSpecType";
		case 79: return "PowerSaverModeEnabled";
		case 80: return "VisualAdvancedRayTracingEnabled";
		case 81: return "Visual120HzDisplayModeEnabled";
		case 85: return "VisualVRREnabled";
		default: return "opcion";
	}
}

// ---- Game clock: real time instead of a locked step (Ghidra, eboot PPSA03671 v01.001.005, image base 0) ----
// Clock object 0x0bee5ee8 (FUN_040992f0 init, called at 0x3cc5e55 with EngineSettings.UseLockedTimeStep 0x0bf698d0
// (forced to 1 on PS5 by FUN_00e1e1bf) -> clock +0x71, TimeSmoothing 0x0bf698d4 -> +0x74, and the locked step
// FUN_03cc6710(&0x0bea3d48) = 1 / target rate of the frame mode (table 0x9b7c068: 60 fps -> 1/60 s) -> +0x78).
// Per frame FUN_03a1d6f0 (via FUN_04099420): with +0x71 == 1 the step is max(locked, min(real, locked)) = exactly
// 1/60 s per game frame, whatever the real time; with +0x71 == 0 it is the real TSC time clamped to [1/120, 1/15] s.
// With the pacer off (mode 0, KYTY_WOLV_UNCAP) the game no longer holds 60 fps, so a locked step runs the world at
// fps/60 speed: 63-83 fps with frame generation -> 1.05-1.4x ("todo va deprisa"), 45 fps -> 0.75x, and an uneven
// step per shown frame (judder that frame generation cannot smooth). KYTY_WOLV_REAL_DT=0 keeps the locked step.
constexpr uint64_t kClockLocked = 0x0bee5ee8 + 0x71, kClockLockedDt = 0x0bee5ee8 + 0x78;
uint32_t           g_clock_fixes = 0;

void ImposeRealClock(double t, bool enforce) {
	static const bool on = [] {
		const char* e = std::getenv("KYTY_WOLV_REAL_DT");
		return e == nullptr || e[0] != '0';
	}();
	static bool told = false;
	if (!told) {
		told = true;
		std::fprintf(stderr, "[reloj] tiempo del juego: %s\n",
		             on ? "real (KYTY_WOLV_REAL_DT=1: paso bloqueado del juego quitado con FPS desbloqueados)"
		                : "paso bloqueado del juego (KYTY_WOLV_REAL_DT=0)");
	}
	if (!on || !enforce) return;
	uint8_t locked = 0;
	double  step   = 0.0;
	if (!Get(g_base + kClockLocked, &locked) || !Get(g_base + kClockLockedDt, &step)) return;
	if (locked == 0 || !(step > 0.0)) return; // not built yet, or already real time
	const uint8_t zero = 0;
	const bool    w    = Write(g_base + kClockLocked, &zero, 1);
	if (g_clock_fixes++ < 8 || (g_clock_fixes & 1023) == 0)
		std::fprintf(stderr,
		             "[reloj] t=%.1f el juego avanzaba %.2f ms fijos por fotograma (%.0f fps) aunque el fotograma real dure otra cosa: "
		             "-> tiempo real (reloj 0x0bee5f59 1 -> 0)%s (vez %u)\n",
		             t, step * 1000.0, 1.0 / step, w ? "" : " FALLO", g_clock_fixes);
}

// The game's modes and player options: what the launcher says, every pass.
void ImposeModes(double t, bool enforce, bool snapshot) {
	if (g_uncap) ImposeRealClock(t, enforce);
	if (g_uncap) {
		uint32_t req = 0, eff = 0, cur = 0;
		if (Get(g_base + kFrameModeReq, &req) && Get(g_base + kFrameModeEff, &eff) && Get(g_base + kFrameModeCur, &cur)) {
			if (snapshot)
				std::fprintf(stderr, "[fps] t=%.0f modo de fotograma del juego: pedido %u (%s), efectivo %u, este fotograma %u\n", t, req,
				             ModeName(req), eff, cur);
			if ((req | eff | cur) != 0 && enforce) {
				const uint32_t zero = 0;
				const bool     w    = Write(g_base + kFrameModeReq, &zero, 4) && Write(g_base + kFrameModeEff, &zero, 4) &&
				               Write(g_base + kFrameModeCur, &zero, 4);
				if (g_mode_fixes++ < 20 || (g_mode_fixes & 1023) == 0) {
					const char* fe   = std::getenv("KYTY_FLIP_IMMEDIATE");
					const bool  fi   = fe == nullptr || fe[0] != '0';
					const auto  pm   = Config::GetPresentMode();
					const char* pms  = pm == Config::PresentMode::Fifo ? "Fifo (tope = refresco del monitor)"
					                   : pm == Config::PresentMode::Immediate ? "Immediate" : "Mailbox";
					std::fprintf(stderr,
					             "[fps] t=%.1f tope del juego: modo %u (%s) -> 0 (sin tope: sin espera de GPU ni flip rate)%s; "
					             "tope del emulador: %s (flip rate del juego ignorado; vblank %u Hz; presentacion %s) (vez %u)\n",
					             t, eff != 0 ? eff : req, ModeName(eff != 0 ? eff : req), w ? "" : " FALLO",
					             fi ? "ninguno (flips inmediatos)" : "el vblank (KYTY_FLIP_IMMEDIATE=0)", Config::GetVblankFrequency(), pms,
					             g_mode_fixes);
				}
			}
		}
	}
	if (g_player.empty()) return;
	uint64_t vtbl = 0, values = 0;
	int32_t  count = 0;
	if (!Get(g_base + kPlayerSettings, &vtbl) || vtbl != g_base + kPlayerSettingsVtbl) return; // not built yet
	if (!Get(g_base + kPlayerSettings + 0x20, &values) || !Get(g_base + kPlayerSettings + 0x2c, &count) || values == 0) return;
	for (auto& p: g_player) {
		if (p.index < 0 || p.index >= count) continue;
		const uint64_t opt  = values + static_cast<uint64_t>(p.index) * 12u;
		uint8_t        slot = 0;
		float          now  = 0;
		if (!Get(opt + 8, &slot) || slot > 1 || !Get(opt + slot * 4u, &now)) continue;
		if (snapshot)
			std::fprintf(stderr, "[ajustes-juego] t=%.0f opcion del jugador %d %s = %g (pedido %g)\n", t, p.index, PlayerName(p.index),
			             static_cast<double>(now), static_cast<double>(p.value));
		if (now == p.value || !enforce) continue;
		const bool w = Write(opt + slot * 4u, &p.value, 4);
		if (p.corrections++ < 20 || (p.corrections & 1023) == 0)
			std::fprintf(stderr, "[ajustes-juego] t=%.1f opcion del jugador %d %s: el juego tenia %g, impuesto %g%s (vez %u)\n", t, p.index,
			             PlayerName(p.index), static_cast<double>(now), static_cast<double>(p.value), w ? "" : " FALLO", p.corrections);
	}
	// What the game already applied from them (it re-reads these at run time).
	for (const auto& p: g_player) {
		if (p.index == 61 && (p.value == 1.0f || p.value == 2.0f)) {
			const auto v   = static_cast<uint32_t>(p.value);
			uint32_t   cur = 0;
			if (Get(g_base + kPerfSpecCur, &cur) && cur != v && enforce) {
				Write(g_base + kPerfSpecCur, &v, 4);
				Write(g_base + kPerfSpecCopy, &v, 4);
				std::fprintf(stderr, "[ajustes-juego] t=%.1f PerfSpec en uso: el juego tenia %u, impuesto %u (%s)\n", t, cur, v,
				             v == 1 ? "Fidelity, valores base" : "Performance");
			}
		}
		if (p.index == 81) {
			const uint8_t v = p.value != 0.0f ? 1 : 0;
			uint8_t       cur[2] {};
			if (Read(g_base + k120HzApplied, cur, 2) && (cur[0] != v || cur[1] != v) && enforce) {
				const uint8_t w[2] = {v, v};
				Write(g_base + k120HzApplied, w, 2);
			}
		}
	}
}

// ---- Vigilante de opciones del jugador (KYTY_WOLV_OPTIONS_LOG, 1 por defecto) ----
// Cada 200 ms compara TODAS las opciones de PlayerSettings (+0x20 valores de 12 bytes, +0x2c recuento; nombres en la
// tabla de punteros 0x09a46580, 156 entradas con nombre y luego "NONE") con su valor anterior y escribe los cambios:
// sirve para saber que id cambia el menu de opciones del juego.
std::vector<float> g_opt_prev;
std::vector<std::string> g_opt_names;
int g_opt_log = -1;

std::string OptName(int i) {
	if (i < static_cast<int>(g_opt_names.size()) && !g_opt_names[i].empty()) return g_opt_names[i];
	std::string n;
	uint64_t    p = 0;
	if (Get(g_base + 0x09a46580 + static_cast<uint64_t>(i) * 8u, &p) && p != 0) {
		char b[96] {};
		if (Read(p, b, sizeof(b) - 1)) n = b;
	}
	if (n.empty()) n = "?";
	if (i >= static_cast<int>(g_opt_names.size())) g_opt_names.resize(i + 1);
	g_opt_names[i] = n;
	return n;
}

void WatchOptions(double t) {
	if (g_opt_log < 0) g_opt_log = EnvOff("KYTY_WOLV_OPTIONS_LOG") ? 0 : 1;
	if (g_opt_log == 0) return;
	uint64_t vtbl = 0, values = 0;
	int32_t  count = 0;
	if (!Get(g_base + kPlayerSettings, &vtbl) || vtbl != g_base + kPlayerSettingsVtbl) return;
	if (!Get(g_base + kPlayerSettings + 0x20, &values) || !Get(g_base + kPlayerSettings + 0x2c, &count) || values == 0 || count <= 0 ||
	    count > 1024)
		return;
	std::vector<uint8_t> raw(static_cast<size_t>(count) * 12u);
	if (!Read(values, raw.data(), raw.size())) return;
	const bool first = g_opt_prev.empty();
	if (first) g_opt_prev.assign(count, 0.0f);
	if (static_cast<int>(g_opt_prev.size()) < count) g_opt_prev.resize(count, 0.0f);
	for (int i = 0; i < count; i++) {
		const uint8_t* o    = raw.data() + static_cast<size_t>(i) * 12u;
		const uint8_t  slot = o[8] > 1 ? 0 : o[8];
		float          v    = 0;
		std::memcpy(&v, o + slot * 4u, 4);
		if (first)
			std::fprintf(stderr, "[opciones-juego] inicial %d %s=%g\n", i, OptName(i).c_str(), static_cast<double>(v));
		else if (std::memcmp(&v, &g_opt_prev[i], 4) != 0)
			std::fprintf(stderr, "[opciones-juego] t=%.1f opcion %d %s: %g -> %g\n", t, i, OptName(i).c_str(), static_cast<double>(g_opt_prev[i]),
			             static_cast<double>(v));
		g_opt_prev[i] = v;
	}
}

void Loop() {
	const bool enforce = []() {
		const char* e = std::getenv("KYTY_GAME_SETTINGS_GUARD");
		return e == nullptr || std::strcmp(e, "0") != 0;
	}();
	const auto start = std::chrono::steady_clock::now();
	auto       secs  = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(); };
	// Wait for the registry to close (the commandline.txt blocks are applied right after), then 2 s more.
	for (;;) {
		uint8_t  closed = 0;
		uint32_t count  = 0;
		if (Get(g_base + kRegClosed, &closed) && Get(g_base + kRegCount, &count) && closed == 1 && count > 0) break;
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}
	std::this_thread::sleep_for(std::chrono::seconds(2));
	g_crc_ok = Read(g_base + kCrcTable, g_crc, sizeof(g_crc));
	std::fprintf(stderr, "[ajustes-juego] t=%.1f tabla de secciones lista (crc %s); %s\n", secs(), g_crc_ok ? "ok" : "NO",
	             enforce ? "el lanzador manda: se imponen sus valores" : "solo comprobar (KYTY_GAME_SETTINGS_GUARD=0)");
	bool   first = true, was_started = false;
	double next_report[] = {20.0, 60.0};
	int    report        = 0;
	double started_at    = -1;
	for (;;) {
		const double t = secs();
		bool         snapshot = first;
		if (report < 2 && t >= next_report[report]) {
			snapshot = true;
			report++;
		}
		const bool st = Common::GameStarted::Started();
		if (st && !was_started) started_at = t;
		was_started = st;
		if (started_at >= 0 && t >= started_at + 5) {
			snapshot   = true;
			started_at = -1;
		}
		{
			std::lock_guard lock(g_mutex);
			ImposeModes(t, enforce, snapshot);
			WatchOptions(t);
			ImposeRt(t, enforce, snapshot);
			for (auto& x: g_targets) {
				if (!x.resolved && !x.failed) {
					x.resolved = g_crc_ok && Resolve(&x);
					x.failed   = !x.resolved;
					if (x.resolved && x.name.rfind("RayTracingSettings.", 0) == 0)
						std::fprintf(stderr, "[rt] campo %s en 0x%llx (juego +0x%llx)\n", x.name.c_str(), (unsigned long long)x.addr,
						             (unsigned long long)(x.addr - g_base));
				}
				if (x.failed) {
					if (!x.logged_fail) std::fprintf(stderr, "[ajustes-juego] %s: NO encontrado en las tablas del juego\n", x.name.c_str());
					x.logged_fail = true;
					continue;
				}
				const bool ok = Matches(x);
				if (snapshot)
					std::fprintf(stderr, "[ajustes-juego] t=%.0f%s %s = %s (pedido %s)%s\n", t, first ? " inicial (tras commandline.txt)" : "", x.name.c_str(),
					             Now(x).c_str(), x.value.c_str(), ok ? "" : " NO COINCIDE");
				if (!ok && enforce) {
					const std::string was = Now(x);
					const bool        w   = Impose(x);
					if (x.corrections++ < 20 || (x.corrections & 1023) == 0)
						std::fprintf(stderr, "[ajustes-juego] t=%.1f %s: el juego tenía %s, impuesto %s%s (vez %u)\n", t, x.name.c_str(), was.c_str(),
						             x.value.c_str(), w && Matches(x) ? "" : " FALLO", x.corrections);
				}
			}
		}
		first = false;
		std::this_thread::sleep_for(std::chrono::milliseconds(200));
	}
}


// ---- Saltar intro (KYTY_WOLV_SKIP_INTRO=1; launcher "Saltar intro", default yes) ----
// Ghidra, eboot PPSA03671 v01.001.005 (image base 0):
//  The boot movie mode is the static object 0x09d251d8 (vtable 0x09105828, built at 0x00e22f56; ModeFullscreenMovie,
//  string 0x075c8423). Its slot +0x88 (FUN_0229f560) returns "movies/BootSequence/BootSequence.movie" (0x076e963f):
//  the only movie this mode plays (logos and startup notices); the story cinematics go through Cinematic2 /
//  FullScreenMovieAction, not through this object.
//  OnEnter FUN_0229f920 shows the "MENU_BTN_SKIP" prompt (0x076484d1) of the prompt system 0x0a1aa208 with the callback
//  pair {FUN_0229fd10, this} at 0x0a1aa510 / 0x0a1aa518 and clears this+0xd. FUN_0229fd10 = the player's skip:
//  `mov byte [rdi+0xd],1`. Update FUN_0229fea0: this+0xd set -> movie entity state (+0x170) = 2 -> stops the prompt
//  (FUN_0383b580) and asks the next mode (_DAT_09d251b0 = 4). Current mode: _DAT_09d251a8.
//  FIX (v2): FUN_0229f920 is NOT in the vtable of 0x09d251d8. That vtable (0x09105828) ends at 0x091058b0; the one at
//  0x091058c8 (OnEnter +0x20 = FUN_0229f920, OnExit FUN_0229fd20, Update +0x38 = FUN_0229fea0) belongs to the mode object
//  0x09d25608 (vtable stored at 0x00e23058). So `this` of the skip pair and the skip byte is 0x09d25608 (+0xd = 0x09d25615);
//  the old check compared pair[1] with 0x09d251d8 and never matched. Update clears +0xd after handling it (0x0229ffb2).
//  So the emulator does what the skip button does: while that callback pair is the live one, this+0xd = 1 (once per
//  run, only before the first mode change; no game code touched).
//  v3 (log of ab013b9: never "en marcha"): FUN_0229f920 is the only writer of the pair 0x0a1aa510 and of MENU_BTN_SKIP,
//  and it never runs during the logos: 0x09d25608 (vtable 0x091058c8) is the in-game movie mode (its Update FUN_0229fea0
//  works on the local player entity 0x0a18a600 / entity table 0x0b0b7c20), not the boot movie. The boot movie is
//  0x09d251d8 (vtable 0x09105828): generic Update FUN_04904f40 = state machine on byte this+0x14 (1..5, set by
//  FUN_04b8cc60), state 2 queues the movie path (slot +0x88 FUN_0229f560 -> BootSequence.movie) into the fullscreen movie
//  player 0x0c140218 (busy flag 0x0c140248 = 1, path 0x0c140258); it has no skip pair of its own.
//  v4 (log of 73906d6: "estado 3 -> 4 ... saltado" but the user still sees both logos): Cross+Options does nothing for
//  this movie and boot state 4 is NOT "movie done". Ghidra:
//  - Boot Update FUN_04904f40 (jump table 0x08e11cf8 on this+0x14): 1 = queue the movie (slot +0x88 -> player queue,
//    0x04905329) -> 2; 2 = wait this+0x8 ready, slot +0x68 -> 3; 3 = slot +0x70 ok -> slot +0x78 -> 4 (0x0490530e);
//    4 = slot +0x80 FUN_0229f420 (profile/system check, not the movie) -> 0x04905133 -> FUN_04b8cc60(6) = final;
//    5 = wait player idle (0x0c140248 == 0) -> final 6. The boot object never looks at the movie end.
//  - Fullscreen player 0x0c140218, update FUN_049049e0 (called first by every boot Update), state dword +0x30
//    (0x0c140248, it is the player state, not a busy flag; jump table 0x08e11cd4): 1 open file -> 2 load -> 3 create movie
//    entity FUN_03e0b650 (index word +0x34 = 0x0c14024c) -> 5 wait entity ready -> 6 PLAYING; state 6 (0x04904c7d)
//    ends when the movie entity byte [*(0x0b0b7c20) + idx*0x1a0 + 0x170] is 7 (Bink stream ended) or 2 (stopped) -> 7
//    release (FUN_03e09bf0, buffer free) -> 8 next queued movie (ring +0x48, count +0xc8) or 9 -> 0 idle.
//  - The game's own movie skip FUN_0229fea0 does exactly `mov byte [r15+rbx+0x170],2` (0x0229ff4d) on that table.
//  So the cut: while the player plays BootSequence (state 6, path BootSequence, entity valid, before any game), write 2
//  to the entity byte +0x170 once per movie, as the game's skip does; the player then releases it and goes idle by
//  itself. "saltado" only when the player is idle (state 0) and the boot object reached its final state (6) or left.
//  No button press any more.
constexpr uint64_t kIntroMode = 0x09d25608, kIntroCbPair = 0x0a1aa510;
constexpr uint64_t kModeCur = 0x09d251a8, kModeReq = 0x09d251b0;
constexpr uint64_t kBootObj = 0x09d251d8, kBootVtbl = 0x09105828, kMoviePlayerState = 0x0c140248,
                   kMoviePlayerEnt = 0x0c14024c, kMoviePlayerPath = 0x0c140258, kMovieEntTable = 0x0b0b7c20;

void IntroLoop() {
	const auto start = std::chrono::steady_clock::now();
	auto       secs  = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(); };
	std::fprintf(stderr, "[intro] hilo de saltar intro en marcha (juego en 0x%llx)\n", (unsigned long long)g_base);
	double   next_dump = 0, movie_at = -1, cut_at = -1;
	uint32_t cuts = 0, precuts = 0;
	uint16_t cut_ent = 0xffff;
	int32_t  last_ps = -1;
	uint8_t  last_state = 0;
	// v6 (user log of 0624187: logos gone but the title "Pulsa X" background stays black, music only). Ghidra:
	//  - FUN_03e0b650(sys 0x0b0b7bd8, path, ..., p4, p5, p6, p7, p8, p9) creates a Bink entity (BinkOpen 0x00dfa8b0, handle at
	//    entity +0x58; +0x190 = frames - fps/2 "almost done", +0x194 = frames - 10) and stores flags +0x19c =
	//    p7<<1 | (p4==0) | p8<<3 | p9<<4. The entity update at 0x03e0df82: FrameNum == Frames -> flag bit1 set ? state 4
	//    (hold/loop) : state 2 (stopped). The fullscreen player opens BootSequence with p7 = 0 (0x04904c06 / 0x04904e59):
	//    BootSequence never loops, so the title background is not its tail. Looping movies are created elsewhere with p7 = 1
	//    (0x03b6dec6, UI/material movies) on the same system 0x0b0b7bd8 (slot bitmask sys+0x50).
	//  - The 1 -> 8 pre-cut skips the whole first use of that movie system (file request state 1, buffer state 2, first
	//    FUN_03e0b650 with its init FUN_03e0c740); the normal boot always goes through it before the title. Not provable
	//    statically that the title background depends on it, so the default goes back to the cut the game's own skip uses
	//    (entity +0x170 = 2, 0x0229ff4d) as soon as the entity exists (player state 5, before PLAYING 6: no frame shown);
	//    the pre-cut stays optional (KYTY_WOLV_SKIP_INTRO_PRECUT=1). The log lists every live movie entity for 60 s (state,
	//    flags, frame/frames, fps) to see which entity draws the title background.
	const char* pce       = std::getenv("KYTY_WOLV_SKIP_INTRO_PRECUT");
	const bool  precut_on = pce == nullptr || pce[0] != '0'; // default ON: the state-5 cut does not stick (the game rewrites the entity state; log 80364d4 showed the video playing 860 frames)
	std::fprintf(stderr, "[intro] modo: %s\n", precut_on ? "precorte 1->8 (KYTY_WOLV_SKIP_INTRO_PRECUT=1)" : "corte de la entidad al crearse (estado 5)");
	double next_ents = 0;
	bool   done      = false; // after "saltado" keep listing the movie entities until t = 60 s (title background)
	for (;;) {
		const double t = secs();
		uint64_t pair[2] {}, vt = 0, path = 0, table = 0;
		int32_t  mode = -1, req = -1, ps = 0;
		uint16_t ent = 0xffff;
		uint8_t  state = 0, skipb = 0, ent_st = 0xff;
		const bool rd = Read(g_base + kIntroCbPair, pair, sizeof(pair));
		Get(g_base + kModeCur, &mode);
		Get(g_base + kModeReq, &req);
		Get(g_base + kBootObj, &vt);
		Get(g_base + kBootObj + 0x14, &state);
		Get(g_base + kMoviePlayerState, &ps);
		Get(g_base + kMoviePlayerEnt, &ent);
		Get(g_base + kMoviePlayerPath, &path);
		Get(g_base + kMovieEntTable, &table);
		Get(g_base + kIntroMode + 0xd, &skipb);
		const uint64_t ent_addr = (table > 0x10000 && ent != 0xffff) ? table + uint64_t(ent) * 0x1a0 + 0x170 : 0;
		if (ent_addr != 0) Get(ent_addr, &ent_st);
		char name[64] {};
		if (path > 0x10000) Read(path, name, sizeof(name) - 1);
		const bool boot_obj = vt == g_base + kBootVtbl;
		if (t >= next_ents && t < 60 && table > 0x10000) {
			next_ents = t + 1.0;
			uint32_t mask = 0;
			Get(g_base + kMovieEntTable - 0x48 + 0x50, &mask); // system 0x0b0b7bd8 +0x50 = slot bitmask
			for (uint32_t i = 0; i < 8; i++) {
				if ((mask & (1u << i)) == 0) continue;
				const uint64_t e = table + uint64_t(i) * 0x1a0;
				uint8_t        st = 0, fl = 0;
				uint64_t       bink = 0;
				uint32_t       bk[7] {};
				Get(e + 0x170, &st);
				Get(e + 0x19c, &fl);
				Get(e + 0x58, &bink);
				if (bink > 0x10000) Read(bink, bk, sizeof(bk));
				std::fprintf(stderr, "[intro] t=%.1f entidad %u: estado %u flags 0x%02x (bucle %s) %ux%u fotograma %u/%u fps %u/%u\n", t, i,
				             st, fl, (fl & 2) ? "si" : "no", bk[0], bk[1], bk[3], bk[2], bk[5], bk[6]);
			}
		}
		const bool is_boot  = std::strstr(name, "BootSequence") != nullptr;
		if (t >= next_dump && t < 60) {
			next_dump = t + 1.0;
			std::fprintf(stderr,
			             "[intro] t=%.1f lectura %s par {0x%llx, 0x%llx} modo %d pedido %d | arranque: vtable %s estado %u | "
			             "reproductor estado %d entidad %u (estado entidad %u) \"%s\" | byte salto %u | cortes %u\n",
			             t, rd ? "ok" : "FALLO", (unsigned long long)pair[0], (unsigned long long)pair[1], mode, req,
			             boot_obj ? "ok" : "no", state, ps, ent, ent_st, name, skipb, cuts);
		}
		// v5 pre-cut (Ghidra): the boot Update queues the movie at 0x04905329: if the player is idle (state 0/8) it writes the
		// path 0x0c140258 and state 1 directly (0x04905348), else it pushes into the ring +0x48 (count 0x0c1402e0) and state 8
		// (0x04904c40) pops it into +0x40 and sets state 1. State 1 (0x04904a08) is the first thing that touches resources
		// (path hash, file request via [obj+0x20]->vtbl+0x30 at 0x04904dbd -> state 2). Before it runs nothing is reserved: no
		// file, no buffer (+0x28 is allocated in state 2 at 0x04904bbb), no movie entity (FUN_03e0b650 in state 3/4). State 8
		// with an empty ring goes 9 (0x04904dd0) -> 0 idle (0x04904bdd) without touching entity or buffer. So: atomically
		// 1 -> 8 for BootSequence; if the game thread already ran state 1 the exchange fails (state is 2) and the v4 cut below
		// (entity byte +0x170 = 2) remains as the fallback, now also in state 5 (entity created, before PLAYING 6).
		if (precut_on && ps == 1 && is_boot && !Common::GameStarted::Started() && precuts < 8) {
#if defined(_WIN32)
			const LONG prev =
			    InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(g_base + kMoviePlayerState), 8, 1);
#else
			const int32_t prev = __sync_val_compare_and_swap(reinterpret_cast<volatile int32_t*>(g_base + kMoviePlayerState), 1, 8);
#endif
			if (prev == 1) {
				precuts++;
				if (cut_at < 0) cut_at = t;
				if (movie_at < 0) movie_at = t;
				std::fprintf(stderr,
				             "[intro] t=%.2f precorte: reproductor estado 1 -> 8 con \"%s\" antes de abrir el archivo (sin entidad, "
				             "sin bufer, 0 fotogramas); arranque estado %u\n",
				             t, name, state);
				continue;
			}
			std::fprintf(stderr, "[intro] t=%.2f precorte tarde: el juego ya paso el estado 1 (ahora %d), queda el corte de respaldo\n",
			             t, (int)prev);
		}
		if (movie_at < 0 && boot_obj && ps != 0 && is_boot && !Common::GameStarted::Started()) {
			movie_at = t;
			std::fprintf(stderr, "[intro] t=%.1f video de arranque en cola (%s): arranque estado %u, reproductor estado %d\n", t, name,
			             state, ps);
		}
		if (done && t >= 60) return;
		if (movie_at >= 0 && !done) {
			if (ps != last_ps || state != last_state) {
				std::fprintf(stderr, "[intro] t=%.1f arranque estado %u, reproductor estado %d, entidad %u estado %u \"%s\"\n", t, state, ps,
				             ent, ent_st, name);
				last_ps    = ps;
				last_state = state;
			}
			// Cut: player state 6 (playing), BootSequence, entity still playing (not 2 = stopped / 7 = ended), once per entity.
			if ((ps == 5 || ps == 6) && is_boot && ent_addr != 0 && ent_st != 2 && ent_st != 7 &&
			    !Common::GameStarted::Started() && cuts < 8) {
				const uint8_t two = 2;
				const bool    ok  = Write(ent_addr, &two, 1);
				cuts++;
				cut_ent = ent;
				cut_at  = t;
				std::fprintf(stderr,
				             "[intro] t=%.1f corte de respaldo (reproductor estado %d): entidad de video %u [0x%llx] estado %u -> 2 (como el salto del juego 0x0229ff4d) %s\n", t, ps,
				             ent, (unsigned long long)ent_addr, ent_st, ok ? "escrito" : "FALLO al escribir");
			}
			const bool idle = ps == 0;
			const uint32_t all = cuts + precuts;
			if (all > 0 && idle && (state == 6 || !boot_obj)) {
				std::fprintf(stderr,
				             "[intro] saltado: reproductor libre y arranque en estado final %u (%.1f s tras el corte, %u precorte(s) sin "
				             "fotogramas, %u corte(s) de respaldo)\n",
				             state, t - cut_at, precuts, cuts);
				done = true;
				continue;
			}
			if (all > 0 && t - cut_at > 15) {
				std::fprintf(stderr, "[intro] tras el corte el reproductor no quedo libre en 15 s (reproductor %d, arranque %u): se deja seguir\n",
				             ps, state);
				return;
			}
			if (all == 0 && (idle || !boot_obj) && t - movie_at > 2) {
				std::fprintf(stderr, "[intro] el video de arranque acabo solo sin corte (reproductor %d, arranque %u)\n", ps, state);
				return;
			}
			if (t - movie_at > 120) {
				std::fprintf(stderr, "[intro] el video de arranque sigue a los 120 s (reproductor %d, %u cortes): se deja seguir\n", ps, cuts);
				return;
			}
		}
		if (movie_at < 0 && t > 600) {
			std::fprintf(stderr, "[intro] el video de arranque no aparecio en 10 min: nada que saltar\n");
			return;
		}
		// State 1 lives one game frame: while the boot object is live and no game started, poll without sleeping (yield) so
		// the 1 -> 8 exchange lands before the game thread runs state 1; bounded to the first 60 s.
		if (!done && boot_obj && !Common::GameStarted::Started() && t < 60)
			std::this_thread::yield();
		else
			std::this_thread::sleep_for(std::chrono::milliseconds(movie_at >= 0 ? 16 : 50));
	}
}

void StartIntroSkip() {
	const char* e = std::getenv("KYTY_WOLV_SKIP_INTRO");
	const bool  on = e != nullptr && e[0] == '1';
	std::fprintf(stderr, "[intro] saltar intro: %s\n", on ? "si (KYTY_WOLV_SKIP_INTRO=1)" : "no");
	if (on) std::thread(IntroLoop).detach();
}

} // namespace

void SetTargets(const std::string& spec) {
	auto            v = Parse(spec);
	std::lock_guard lock(g_mutex);
	TakeRt(&v);
	g_targets = std::move(v);
	std::fprintf(stderr, "[ajustes-juego] valores nuevos del menú: %s\n", spec.c_str());
}


namespace {
// ---- [tex-stream] (KYTY_WOLV_TEXSTREAM_LOG=0: off) ----
// Ghidra, eboot PPSA03671 v01.001.005 (image base 0): the late per-frame streaming job 0x04096c60 computes its budget
// at 0x04096ce7..0x04096d3a: a = (float)clock[0x0bee5f98] * f32[0x0bee5c10]; b = (float)i32[0x0bee5c20] *
// f32[0x0bee5c18]; budget = b < 0.085f (0x077e7154) ? 100.0f (0x077e7b64) : max(a, a / b). Init 0x040979d6..0x04097a42:
// 0x0bee5c10 = {10.0f, 0}, 0x0bee5c18 = {0.025f, 60.0f} (double at 0x07812c80), 0x0bee5c20 = 0. 0x0bee5c20 is written
// at 0x0409439c, 0x0bee5c38 at 0x0409489f, 0x0bee5c3c at 0x040948f0/0x04094aeb, 0x0bee5e58 (elements walked over
// 0x0bee5e18) at 0x04084cea. Read only, never written: the renderer marks a load frame (>= 8000 dispatches) and this
// thread logs the values every ~16 ms for 5 s, one line each time one of them changes.
std::atomic<int64_t> g_ts_until {0};
int64_t NowMs() {
	return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
void TexStreamLoop() {
	const auto start = std::chrono::steady_clock::now();
	struct V {
		float    c10 = 0, c14 = 0, c18 = 0, c1c = 0;
		int32_t  c20 = 0, c38 = 0, c3c = 0, e58 = 0;
		double   clock = 0;
		bool operator==(const V& o) const {
			return c10 == o.c10 && c14 == o.c14 && c18 == o.c18 && c1c == o.c1c && c20 == o.c20 && c38 == o.c38 &&
			       c3c == o.c3c && e58 == o.e58;
		}
	};
	V        last {};
	bool     have = false;
	uint32_t lines = 0, same = 0;
	for (;;) {
		const int64_t until = g_ts_until.load(std::memory_order_relaxed);
		if (until == 0 || NowMs() > until || g_base == 0) {
			if (have && same > 0)
				std::fprintf(stderr, "[tex-stream] fin de ventana (%u muestras sin cambios al final)\n", same);
			have  = false;
			same  = 0;
			lines = 0;
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
			continue;
		}
		V v;
		Get(g_base + 0x0bee5c10, &v.c10);
		Get(g_base + 0x0bee5c14, &v.c14);
		Get(g_base + 0x0bee5c18, &v.c18);
		Get(g_base + 0x0bee5c1c, &v.c1c);
		Get(g_base + 0x0bee5c20, &v.c20);
		Get(g_base + 0x0bee5c38, &v.c38);
		Get(g_base + 0x0bee5c3c, &v.c3c);
		Get(g_base + 0x0bee5e58, &v.e58);
		Get(g_base + 0x0bee5f98, &v.clock);
		if (have && v == last) {
			same++;
		} else if (lines < 600) {
			const float a = static_cast<float>(v.clock) * v.c10, b = static_cast<float>(v.c20) * v.c18;
			const float budget = b < 0.085f ? 100.0f : (a > a / b ? a : a / b);
			std::fprintf(stderr,
			             "[tex-stream] t=%.2f c10=%g c14=%g c18=%g c1c=%g c20=%d c38=%d c3c=%d e58=%d reloj=%.5f "
			             "presupuesto=%.3f (a=%.3f b=%.3f) igual x%u\n",
			             std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(), v.c10, v.c14,
			             v.c18, v.c1c, v.c20, v.c38, v.c3c, v.e58, v.clock, budget, a, b, same);
			lines++;
			same = 0;
		}
		last = v;
		have = true;
		std::this_thread::sleep_for(std::chrono::milliseconds(16));
	}
}

} // namespace

void NoteLoadFrame() {
	g_ts_until.store(NowMs() + 5000, std::memory_order_relaxed);
}

void OnModuleLoaded(const char* name, uint64_t base) {
	if (name == nullptr || std::strcmp(name, "eboot.bin") != 0) return;
	{
		static std::atomic<bool> intro {false};
		if (!intro.exchange(true)) {
			g_base = base;
			StartIntroSkip();
			const char* ts = std::getenv("KYTY_WOLV_TEXSTREAM_LOG");
			if (ts == nullptr || ts[0] != '0') std::thread(TexStreamLoop).detach();
		}
	}
	const char* spec   = std::getenv("KYTY_GAME_SETTINGS");
	const char* uncap  = std::getenv("KYTY_WOLV_UNCAP");
	const char* player = std::getenv("KYTY_WOLV_PLAYER");
	const bool  any    = (spec != nullptr && *spec != 0) || (uncap != nullptr && uncap[0] == '1') || (player != nullptr && *player != 0);
	if (!any || g_started.exchange(true)) return;
	{
		std::lock_guard lock(g_mutex);
		if (spec != nullptr) g_targets = Parse(spec);
		TakeRt(&g_targets);
		g_uncap = uncap != nullptr && uncap[0] == '1';
		if (player != nullptr)
			for (const auto& x: Parse(player)) {
				PlayerTarget p;
				p.index = std::atoi(x.name.c_str());
				p.value = std::strtof(x.value.c_str(), nullptr);
				g_player.push_back(p);
			}
	}
	std::fprintf(stderr, "[fps] FPS desbloqueados: %s\n", g_uncap ? "si (KYTY_WOLV_UNCAP=1)" : "no (KYTY_WOLV_UNCAP=0: topes del juego)");
	g_base = base;
	std::thread(Loop).detach();
}

} // namespace Kernel::GameSettingsGuard
