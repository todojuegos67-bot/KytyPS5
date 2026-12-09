#include "kernel/gameSettingsGuard.h"

#include "common/emulatorConfig.h"
#include "common/gameStarted.h"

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

bool IsFloat(const Target& t) { return t.kind == 0x08 || (t.kind != 0x06 && t.kind != 0x02 && t.value.find('.') != std::string::npos); }

std::string Now(const Target& t) {
	char b[64] = "?";
	if (IsFloat(t)) {
		float f = 0;
		if (Get(t.addr, &f)) std::snprintf(b, sizeof(b), "%g", static_cast<double>(f));
	} else {
		uint32_t u = 0;
		if (Get(t.addr, &u)) std::snprintf(b, sizeof(b), t.kind == 0x06 ? "%d" : "%u", t.kind == 0x06 ? static_cast<int>(u) : u);
	}
	return b;
}

bool Matches(const Target& t) {
	if (IsFloat(t)) {
		float f = 0;
		return Get(t.addr, &f) && std::fabs(f - std::strtof(t.value.c_str(), nullptr)) < 1e-4f;
	}
	uint32_t u = 0;
	return Get(t.addr, &u) && u == static_cast<uint32_t>(std::strtoll(t.value.c_str(), nullptr, 10));
}

bool Impose(const Target& t) {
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
		case 61: return "PerfSpecType";
		case 79: return "PowerSaverModeEnabled";
		case 80: return "VisualAdvancedRayTracingEnabled";
		case 81: return "Visual120HzDisplayModeEnabled";
		case 85: return "VisualVRREnabled";
		default: return "opcion";
	}
}

// The game's modes and player options: what the launcher says, every pass.
void ImposeModes(double t, bool enforce, bool snapshot) {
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
			for (auto& x: g_targets) {
				if (!x.resolved && !x.failed) {
					x.resolved = g_crc_ok && Resolve(&x);
					x.failed   = !x.resolved;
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

} // namespace

void SetTargets(const std::string& spec) {
	auto            v = Parse(spec);
	std::lock_guard lock(g_mutex);
	g_targets = std::move(v);
	std::fprintf(stderr, "[ajustes-juego] valores nuevos del menú: %s\n", spec.c_str());
}

void OnModuleLoaded(const char* name, uint64_t base) {
	if (name == nullptr || std::strcmp(name, "eboot.bin") != 0) return;
	const char* spec   = std::getenv("KYTY_GAME_SETTINGS");
	const char* uncap  = std::getenv("KYTY_WOLV_UNCAP");
	const char* player = std::getenv("KYTY_WOLV_PLAYER");
	const bool  any    = (spec != nullptr && *spec != 0) || (uncap != nullptr && uncap[0] == '1') || (player != nullptr && *player != 0);
	if (!any || g_started.exchange(true)) return;
	{
		std::lock_guard lock(g_mutex);
		if (spec != nullptr) g_targets = Parse(spec);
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
