// The Demon's Souls PC port's in-place update (src/port/ds-update.cpp): copy, exclusions, settings.ini merge, backups,
// rollback, restore and the .old clean-up, on a temporary folder. Plain std::filesystem: runs on Linux too:
//   g++ -std=c++20 -Isrc tests/PortUpdateTests.cpp src/port/ds-update.cpp src/port/ds-settings.cpp -o port_update_tests
// Also BuildLaunch's environment against Launcher-souls.ps1 (10-27): the ray tracing rows ($hwTbl), the 16 GB profile.
#include "port/ds-settings.h"
#include "port/ds-update.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>

namespace fs = std::filesystem;
using namespace Port::Update;

namespace {

int failures = 0;

#define CHECK(cond)                                                                                                                        \
	do {                                                                                                                                   \
		if (!(cond)) {                                                                                                                     \
			std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                                    \
			failures++;                                                                                                                    \
		}                                                                                                                                  \
	} while (0)

void Put(const fs::path& p, const std::string& text) {
	fs::create_directories(p.parent_path());
	std::ofstream(p, std::ios::binary | std::ios::trunc) << text;
}

std::string Get(const fs::path& p) {
	std::ifstream in(p, std::ios::binary);
	return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

const char* kUserIni = "[Juego]\ncarpeta_juego=D:\\DS\nidioma=1\n\n[Graficos]\nmodo_souls=ultra\nsombras=bajo\n";
const char* kNewIni  = "[Juego]\ncarpeta_juego=\nidioma=3\n\n[Graficos]\nmodo_souls=ninguno\n; Sombras\nsombras=maximo\n"
                       "; Ray tracing: reflejos\nrt_reflejos=0\n\n[Actualizacion]\n; nueva\nnueva_clave=7\n";

// The installed port: v1 files plus everything that is the user's.
void MakeInstalled(const fs::path& root) {
	fs::remove_all(root);
	Put(root / kExeName, "exe v1");
	Put(root / "kyty_shader_precompile.exe", "pre v1");
	Put(root / "amd_fidelityfx_vk.dll", "ffx v1");
	Put(root / "libxess.dll", "xess v1");
	Put(root / "streamline" / "sl.interposer.dll", "sl v1");
	Put(root / "tools" / "local" / "static-precompile" / "pass-states.json", "states v1");
	Put(root / "LEEME.txt", "leeme v1");
	Put(root / "settings.ini", kUserIni);
	Put(root / "_PipelineCache" / "cache.bin", "my cache");
	Put(root / "_PipelineCache" / "LEEME.txt", "cache leeme");
	Put(root / "_SaveData" / "slot0", "my save");
	Put(root / "seeds-PPSA01341_01.007.000.seeds", "my seeds");
	Put(root / "seeds-PPSA01341_01.007.000.seeds.program", "stamp");
	Put(root / "logs" / "a.out.log", "log");
	Put(root / "kbm_curve.txt", "curve");
	Put(root / "Juego" / "eboot.bin", "the game");
}

// A release as the CI zips it: "Demon's Souls PC\..." with its own _PipelineCache\LEEME.txt and settings.ini.
fs::path MakeRelease(const fs::path& dir, const std::string& v) {
	fs::remove_all(dir);
	const fs::path r = dir / "Demon's Souls PC";
	Put(r / kExeName, "exe " + v);
	Put(r / "kyty_shader_precompile.exe", "pre " + v);
	Put(r / "amd_fidelityfx_vk.dll", "ffx " + v);
	Put(r / "libxess.dll", "xess " + v);
	Put(r / "nuevo.dll", "new " + v);
	Put(r / "streamline" / "sl.interposer.dll", "sl " + v);
	Put(r / "tools" / "local" / "static-precompile" / "pass-states.json", "states " + v);
	Put(r / "LEEME.txt", "leeme " + v);
	Put(r / "settings.ini", kNewIni);
	Put(r / "_PipelineCache" / "LEEME.txt", "shipped cache leeme");
	Put(r / "_SaveData" / "slot0", "shipped save");
	Put(r / "x.seeds", "shipped seeds");
	return dir;
}

void UserDataKept(const fs::path& root) {
	CHECK(Get(root / "_PipelineCache" / "cache.bin") == "my cache");
	CHECK(Get(root / "_PipelineCache" / "LEEME.txt") == "cache leeme");
	CHECK(Get(root / "_SaveData" / "slot0") == "my save");
	CHECK(Get(root / "seeds-PPSA01341_01.007.000.seeds") == "my seeds");
	CHECK(Get(root / "seeds-PPSA01341_01.007.000.seeds.program") == "stamp");
	CHECK(Get(root / "kbm_curve.txt") == "curve");
	CHECK(Get(root / "Juego" / "eboot.bin") == "the game");
	CHECK(!fs::exists(root / "x.seeds"));
}

void TestExcluded() {
	CHECK(IsExcluded("_PipelineCache/a"));
	CHECK(IsExcluded("_pipelinecache"));
	CHECK(IsExcluded("_SaveData/x/y"));
	CHECK(IsExcluded("_backup_update/v1/Demon's Souls.exe"));
	CHECK(IsExcluded("settings.ini"));
	CHECK(IsExcluded("a.seeds"));
	CHECK(IsExcluded("a.seeds.program"));
	CHECK(IsExcluded("Demon's Souls.exe.old"));
	CHECK(IsExcluded("../x.dll"));
	CHECK(IsExcluded("Juego/eboot.bin", "Juego"));
	CHECK(!IsExcluded("Juego2/eboot.bin", "Juego"));
	CHECK(!IsExcluded(kExeName));
	CHECK(!IsExcluded("streamline/sl.interposer.dll"));
	CHECK(!IsExcluded("tools/local/static-precompile/pass-states.json"));
}

void TestMerge() {
	const std::string m = MergeIni(kUserIni, kNewIni);
	CHECK(m.find("carpeta_juego=D:\\DS") != std::string::npos);
	CHECK(m.find("idioma=1") != std::string::npos);
	CHECK(m.find("idioma=3") == std::string::npos);
	CHECK(m.find("sombras=bajo") != std::string::npos);
	CHECK(m.find("sombras=maximo") == std::string::npos);
	CHECK(m.find("modo_souls=ultra") != std::string::npos);
	// New keys in their sections, with their comments.
	const auto graf = m.find("[Graficos]"), rt = m.find("rt_reflejos=0"), sec = m.find("[Actualizacion]");
	CHECK(rt != std::string::npos && rt > graf && rt < sec);
	CHECK(m.find("; Ray tracing: reflejos\nrt_reflejos=0") != std::string::npos);
	CHECK(m.find("[Actualizacion]\n; nueva\nnueva_clave=7") != std::string::npos);
	CHECK(MergeIni(m, kNewIni) == m); // (nothing more the second time)
}

// (cache-shaders) The release notes' mark.
void TestShaderCacheMark() {
	CHECK(ShaderCacheMark("Novedades...\n\n[cache-shaders: 4be8d71ff841]") == "4be8d71ff841");
	CHECK(ShaderCacheMark("[cache-shaders:abc-1.2_x] y mas") == "abc-1.2_x");
	CHECK(ShaderCacheMark("sin marca").empty());
	CHECK(ShaderCacheMark("[cache-shaders: ]").empty());
	CHECK(ShaderCacheMark("[cache-shaders: abc").empty());
	CHECK(ShaderCacheMark("[cache-shaders: a b]").empty());
}

void TestInstall(const fs::path& base) {
	const fs::path root = base / "port";
	MakeInstalled(root);
	const fs::path rel = FindReleaseRoot(MakeRelease(base / "rel2", "v2"));
	CHECK(!rel.empty());
	Options o;
	o.game_rel = "Juego";
	const Result r = Install(root, rel, "v1", "v2", o);
	CHECK(r.ok);
	CHECK(r.version == "v2");
	CHECK(r.backup == "v1");
	CHECK(Get(root / kExeName) == "exe v2");
	CHECK(Get(root / "amd_fidelityfx_vk.dll") == "ffx v2");
	CHECK(Get(root / "nuevo.dll") == "new v2");
	CHECK(Get(root / "streamline" / "sl.interposer.dll") == "sl v2");
	CHECK(Get(root / "tools" / "local" / "static-precompile" / "pass-states.json") == "states v2");
	UserDataKept(root);
	// settings.ini: the user's values, the new keys added.
	const std::string ini = Get(root / "settings.ini");
	CHECK(ini.find("idioma=1") != std::string::npos && ini.find("rt_reflejos=0") != std::string::npos && ini.find("nueva_clave=7") != std::string::npos);
	// The backup: the old engine, its version.
	const fs::path b = root / kBackupDir / "v1";
	CHECK(Get(b / kExeName) == "exe v1");
	CHECK(Get(b / "libxess.dll") == "xess v1");
	CHECK(Get(b / "streamline" / "sl.interposer.dll") == "sl v1");
	CHECK(Get(b / ".version") == "v1");
	CHECK(!fs::exists(b / "_SaveData"));
	CHECK(!fs::exists(b / "settings.ini"));
	// (Not in use here: the .old files were deleted at once.)
	CHECK(!fs::exists(root / (std::string(kExeName) + ".old")));
}

void TestRollback(const fs::path& base) {
	const fs::path root = base / "port";
	MakeInstalled(root);
	const fs::path rel = FindReleaseRoot(MakeRelease(base / "rel2", "v2"));
	Options        o;
	o.fail_on      = "streamline/sl.interposer.dll"; // after the exe and the DLLs of the folder were replaced
	const Result r = Install(root, rel, "v1", "v2", o);
	CHECK(!r.ok);
	CHECK(r.error.find("deshecho") != std::string::npos);
	CHECK(Get(root / kExeName) == "exe v1");
	CHECK(Get(root / "amd_fidelityfx_vk.dll") == "ffx v1");
	CHECK(Get(root / "kyty_shader_precompile.exe") == "pre v1");
	CHECK(Get(root / "streamline" / "sl.interposer.dll") == "sl v1");
	CHECK(!fs::exists(root / "nuevo.dll"));
	CHECK(Get(root / "settings.ini") == kUserIni);
	CHECK(!fs::exists(root / kBackupDir / "v1"));
	CHECK(!fs::exists(root / (std::string(kExeName) + ".old")));
	UserDataKept(root);
	// A release without the exe: nothing changes.
	const fs::path bad = base / "bad";
	fs::remove_all(bad);
	Put(bad / "x.dll", "x");
	const Result r2 = Install(root, bad, "v1", "v9");
	CHECK(!r2.ok);
	CHECK(Get(root / kExeName) == "exe v1");
	CHECK(FindReleaseRoot(bad).empty());
}

void TestKeepTwoAndRestore(const fs::path& base) {
	const fs::path root = base / "port";
	MakeInstalled(root);
	std::string cur = "v1";
	for (int v = 2; v <= 4; v++) {
		const std::string nv  = "v" + std::to_string(v);
		const fs::path    rel = FindReleaseRoot(MakeRelease(base / ("rel" + std::to_string(v)), nv));
		const Result      r   = Install(root, rel, cur, nv);
		CHECK(r.ok);
		cur = nv;
		std::this_thread::sleep_for(std::chrono::milliseconds(20)); // (distinct times)
	}
	auto list = ListBackups(root);
	CHECK(list.size() == 2);
	CHECK(list.size() == 2 && list[0].version == "v3" && list[1].version == "v2");
	CHECK(!fs::exists(root / kBackupDir / "v1"));
	CHECK(Get(root / kExeName) == "exe v4");
	// Back to v2: the current one (v4) is backed up first; v2 stays; v3 (the oldest other) goes.
	const Result r = Restore(root, "v2", cur);
	CHECK(r.ok);
	CHECK(r.version == "v2");
	CHECK(Get(root / kExeName) == "exe v2");
	CHECK(Get(root / "amd_fidelityfx_vk.dll") == "ffx v2");
	CHECK(Get(root / kBackupDir / "v4" / kExeName) == "exe v4");
	list = ListBackups(root);
	CHECK(list.size() == 2);
	CHECK(fs::exists(root / kBackupDir / "v2" / kExeName));
	CHECK(!fs::exists(root / kBackupDir / "v3"));
	UserDataKept(root);
	CHECK(Get(root / "settings.ini").find("idioma=1") != std::string::npos);
	// And undo it (back to v4).
	const Result r2 = Restore(root, "v4", "v2");
	CHECK(r2.ok && Get(root / kExeName) == "exe v4");
	CHECK(!Restore(root, "../x", "v4").ok);
	CHECK(!Restore(root, "nada", "v4").ok);
	// No backups at all.
	fs::remove_all(root / kBackupDir);
	CHECK(ListBackups(root).empty());
}

void TestOldFiles(const fs::path& base) {
	const fs::path root = base / "port";
	MakeInstalled(root);
	Put(root / (std::string(kExeName) + ".old"), "running exe");
	Put(root / "libxess.dll.old2", "x");
	Put(root / "streamline" / "sl.interposer.dll.old", "x");
	Put(root / "_SaveData" / "keep.old", "user");
	Put(root / "bold.txt", "not an .old");
	CHECK(RemoveOldFiles(root) == 3);
	CHECK(!fs::exists(root / (std::string(kExeName) + ".old")));
	CHECK(!fs::exists(root / "libxess.dll.old2"));
	CHECK(fs::exists(root / "_SaveData" / "keep.old"));
	CHECK(fs::exists(root / "bold.txt"));
	CHECK(Get(root / kExeName) == "exe v1");
}

std::string EnvOf(const Port::LaunchPlan& plan, const std::string& key, bool* has = nullptr) {
	for (const auto& [k, v]: plan.env)
		if (k == key) {
			if (has != nullptr) *has = true;
			return v;
		}
	if (has != nullptr) *has = false;
	return {};
}

void TestLaunch() {
	Port::PcInfo pc;
	pc.gpu    = "NVIDIA GeForce RTX 5080";
	pc.ram_gb = 32;
	Port::Settings s;
	// Defaults: no ray tracing, no GTAO / SSGI, no RAM flush, no 16 GB profile on 32 GB.
	auto p = Port::BuildLaunch(s, "PPSA01341", pc);
	bool has = false;
	EnvOf(p, "KYTY_HWRT", &has);
	CHECK(!has);
	EnvOf(p, "KYTY_GTAO", &has);
	CHECK(!has);
	EnvOf(p, "KYTY_SSGI", &has);
	CHECK(!has);
	CHECK(EnvOf(p, "KYTY_RAM_FLUSH_SECONDS").empty());
	EnvOf(p, "KYTY_LOWRAM", &has);
	CHECK(!has);
	EnvOf(p, "KYTY_RESIDENT_MB", &has);
	CHECK(!has);
	CHECK(EnvOf(p, "KYTY_TEXTURE_LOD_BIAS") == "auto"); // (default "nitidas")
	CHECK(EnvOf(p, "KYTY_ALIAS_STATS") == "0");
	CHECK(EnvOf(p, "KYTY_DS_FORCE_MODE") == "performance");
	// The 16 GB profile on a 32 GB PC: nothing; simulated: the launcher's -Ram16 with 1536.
	s.profile16 = true;
	p           = Port::BuildLaunch(s, "PPSA01341", pc);
	EnvOf(p, "KYTY_RESIDENT_MB", &has);
	CHECK(!has);
	s.simulate_ram16 = true;
	p                = Port::BuildLaunch(s, "PPSA01341", pc);
	CHECK(EnvOf(p, "KYTY_LOWRAM") == "1");
	CHECK(EnvOf(p, "KYTY_SIMULATE_RAM_MB") == "16384");
	CHECK(EnvOf(p, "KYTY_RESIDENT_MB") == "6144");
	CHECK(EnvOf(p, "KYTY_PREFETCH_MIN_AVAIL_MB") == "1536");
	s.simulate_ram16 = false;
	pc.ram_gb        = 16;
	p                = Port::BuildLaunch(s, "PPSA01341", pc);
	CHECK(EnvOf(p, "KYTY_PREFETCH_MIN_AVAIL_MB") == "1536");
	pc.ram_gb = 32;
	// (10-27b) Ray tracing rows of the s25 launcher: Reflejos, Sombras sol, Luces antorcha/lamparas; Luz volumetrica; Juego original.
	Port::Settings r;
	r.rt_fog = r.rt_metal = r.rt_ao = true; // (kept in settings.ini, never passed)
	p                     = Port::BuildLaunch(r, "PPSA01341", pc);
	EnvOf(p, "KYTY_HWRT_VOLUMETRIC", &has);
	CHECK(!has);
	r.rt_sun = r.rt_particles = r.rt_reflections = true;
	p                                            = Port::BuildLaunch(r, "PPSA01341", pc);
	EnvOf(p, "KYTY_HWRT", &has);
	CHECK(!has); // (10-28: hardware RT only with rt_experimental)
	r.rt_hw_exp = true;
	p           = Port::BuildLaunch(r, "PPSA01341", pc);
	CHECK(EnvOf(p, "KYTY_RT_HW_EXPERIMENTAL") == "1");
	CHECK(EnvOf(p, "KYTY_HWRT") == "1" && EnvOf(p, "KYTY_HWRT_SHADOW") == "2" && EnvOf(p, "KYTY_HWRT_REFL_MATERIAL") == "1");
	EnvOf(p, "KYTY_HWRT_LIGHTS", &has);
	CHECK(!has); // (ds-pc-port10) no hardware RT Antorchas
	Port::Settings g;
	g.godrays = "3";
	p         = Port::BuildLaunch(g, "PPSA01341", pc);
	CHECK(EnvOf(p, "KYTY_GODRAYS") == "3" && EnvOf(p, "KYTY_RT_SHADOWS") == "1" && EnvOf(p, "KYTY_RT_SHADOWS_STRENGTH") == "0" &&
	      EnvOf(p, "KYTY_RT_SUN") == "0");
	g.pure_game = g.rt_reflections = true;
	p                              = Port::BuildLaunch(g, "PPSA01341", pc);
	CHECK(EnvOf(p, "KYTY_GODRAYS") == "0" && EnvOf(p, "KYTY_HWRT") == "0" && EnvOf(p, "KYTY_HWRT_REFL") == "0" && EnvOf(p, "KYTY_SSGI") == "0");
	CHECK(EnvOf(p, "KYTY_STATUS_HUD_SECONDS") == "0" && EnvOf(p, "KYTY_SHADER_WARMUP") == "1");
	{
		// (10-28) ds-torch-1028: the screen-space set, AO, torch light / flare / Hibrido, Sombras RT, FSR 4.
		Port::Settings n;
		p = Port::BuildLaunch(n, "PPSA01341", pc);
		CHECK(EnvOf(p, "KYTY_AO") == "0");
		CHECK(EnvOf(p, "KYTY_TORCH") == "0" && EnvOf(p, "KYTY_TORCH_FLARE") == "0" && EnvOf(p, "KYTY_TORCH_HW") == "0");
		CHECK(EnvOf(p, "KYTY_FOVEATED") == "0" && EnvOf(p, "KYTY_DLSS_NR") == "0"); // (ds-pc-port10) DLSS 5 No
		n.rt_ss_refl = "4";
		n.rt_ssgi    = "4";
		n.rt_shadows = "2";
		n.ao         = "1";
		n.torch      = "4";
		n.lens_flare = true;
		n.godrays    = "2";
		p            = Port::BuildLaunch(n, "PPSA01341", pc);
		CHECK(EnvOf(p, "KYTY_RT_REFLECTIONS") == "4" && EnvOf(p, "KYTY_RT_REFLECTIONS_MIN") == "0.55");
		CHECK(EnvOf(p, "KYTY_SSGI") == "3" && EnvOf(p, "KYTY_SSGI_INTENSITY") == "1.6");
		// (ds-pc-port9) Path tracing and Sombras RT always off; (ds-pc-port10) the torch light, Hibrido and flare too.
		CHECK(EnvOf(p, "KYTY_RT_SHADOWS") == "1" && EnvOf(p, "KYTY_RT_SHADOWS_STRENGTH") == "0");
		CHECK(EnvOf(p, "KYTY_GODRAYS") == "2" && EnvOf(p, "KYTY_AO") == "0");
		CHECK(EnvOf(p, "KYTY_TORCH") == "0" && EnvOf(p, "KYTY_TORCH_HW") == "0" && EnvOf(p, "KYTY_TORCH_FLARE") == "0");
		{
			Port::Settings d5;
			d5.dlss5 = "3", d5.dlss5_unsigned = true, d5.dlss5_strength = "media";
			p = Port::BuildLaunch(d5, "PPSA01341", pc);
			CHECK(EnvOf(p, "KYTY_FOVEATED") == "1" && EnvOf(p, "KYTY_FOV_EDGE") == "0.35" && EnvOf(p, "KYTY_DLSS_NR_UNSIGNED") == "1" &&
			      EnvOf(p, "KYTY_DLSS_NR_STRENGTH") == "0.65");
			p = Port::BuildLaunch(n, "PPSA01341", pc);
		}
		Port::Settings live = n;
		live.ao = "0", live.torch = "0", live.lens_flare = false, live.rt_shadows = "0";
		CHECK(Port::LiveRtOff(n, live) == (8 | 16 | 32)); // (Sombras RT stays: Luz volumetrica needs the sun pass)
		live.godrays = "0";
		CHECK(Port::LiveRtOff(n, live) == (4 | 8 | 16 | 32 | 64));
		n.pure_game = true;
		p           = Port::BuildLaunch(n, "PPSA01341", pc);
		CHECK(EnvOf(p, "KYTY_AO") == "0" && EnvOf(p, "KYTY_TORCH") == "0" && EnvOf(p, "KYTY_TORCH_FLARE") == "0" &&
		      EnvOf(p, "KYTY_RT_REFLECTIONS") == "0" && EnvOf(p, "KYTY_TORCH_HW") == "0");
		Port::Settings f;
		f.res = "fsr4-rendimiento";
		p     = Port::BuildLaunch(f, "PPSA01341", pc);
		CHECK(EnvOf(p, "KYTY_UPSCALER") == "fsr4" && EnvOf(p, "KYTY_FSR4_PRESET") == "performance" && p.ratio == 2.0);
		// The Configurador: never AO, Luz RT or Hibrido; no hardware RT without rt_experimental.
		Port::PcInfo big = pc;
		big.cpu          = "AMD Ryzen 9 9950X3D";
		big.vram         = 16ull << 30;
		big.screen_w = 1920, big.screen_h = 1080;
		Port::Settings o;
		Port::Optimize(big, &o);
		CHECK(o.ao == "0" && o.rt_ssgi == "0" && o.torch != "4" && !o.rt_reflections && o.rt_lamps == "0");
	}
	Port::Settings a;
	a.shadows = "medio";
	p         = Port::BuildLaunch(a, "PPSA01341", pc);
	CHECK(EnvOf(p, "KYTY_GAME_CONVARS").find("sunShadowMaxDistance=125;sunShadowLightDistance=1000") != std::string::npos);
	{
		Port::Settings d;
		d.souls_mode = "ligero";
		d.res        = "dlss-calidad";
		d.fullscreen = false;
		d.height     = 1440;
		CHECK(Port::BuildLaunch(d, "PPSA01341", pc).ratio == 2.0); // (DLSS in Souls ligero: 720 input)
	}
	a.shadow_edges = "3";
	p              = Port::BuildLaunch(a, "PPSA01341", pc);
	CHECK(EnvOf(p, "KYTY_SHADOW_FILTER") == "3");
	// Every Souls mode: ray tracing off, and the fixed ones AMD x2 with our Anti-Lag in Ultra.
	for (const char* mode: {"ligero", "equilibrado", "ultra", "extremo", "low"}) {
		Port::Settings x = a;
		x.rt_reflections = x.rt_sun = x.rt_fog = x.rt_particles = x.rt_metal = true;
		x.souls_mode     = mode;
		Port::ApplyPreset(&x, mode);
		CHECK(!x.rt_reflections && !x.rt_sun && !x.rt_fog && !x.rt_particles && !x.rt_metal && !x.rt_ao);
		p = Port::BuildLaunch(x, "PPSA01341", pc);
		EnvOf(p, "KYTY_HWRT", &has);
		CHECK(!has);
		if (Port::FixedFg(x)) {
			CHECK(EnvOf(p, "KYTY_FSR3_FG") == "1" && EnvOf(p, "KYTY_LOWLAT_QUEUE") == "1");
			CHECK(EnvOf(p, "KYTY_FLIP_FPS") == (std::string(mode) == "equilibrado" ? "45" : "30"));
		}
	}
	// (12-10 e) La resolucion pedida o, sin ella (4K sin DSR), la mayor 16:9 por debajo
	CHECK(Port::Ps5PickResolution("3840x2160", {"1920x1080", "2560x1440", "3840x2160"}) == "3840x2160");
	CHECK(Port::Ps5PickResolution("3840x2160", {"1280x720", "1920x1080", "2560x1440", "3440x1440"}) == "2560x1440");
	CHECK(Port::Ps5PickResolution("1920x1080", {"1280x720", "2560x1440"}) == "1280x720");
	CHECK(Port::Ps5PickResolution("1920x1080", {}) == "1920x1080");
	CHECK(Port::Ps5DefaultResolution("personalizado").empty());
	CHECK(!Port::Settings {}.motion_blur);
	// (12-10 b) Cada Modo grafico: 3D y salida del reescalador, con pantalla 1440 y con DSR 4K; Ultra 1440p y PS5 Rendimiento
	// nunca a 2160, aunque el settings.ini traiga una 3D vieja de 2160.
	for (const char* scr: {"2560x1440", "3840x2160"}) {
		struct M { const char* id; int h; };
		for (const M m: {M {"extremo", 2160}, M {"ultra-1440", 1440}, M {"calidad", 2160}, M {"rendimiento", 1440}, M {"optimizado", 0},
		                 M {"bajos-recursos", 0}}) {
			Port::Settings x = s;
			x.fullscreen = true, x.resolution = scr, x.res = "nativo", x.souls_mode = "ninguno";
			x.render3d = 2160;
			Port::ApplyPs5Mode(&x, m.id, "test");
			CHECK(x.render3d == m.h);
			CHECK(Port::Ps5Fixed3D(m.id) == m.h);
			CHECK(!x.motion_blur && x.af16 && x.texture_sharpness == "2"); // (12-10 d) desenfoque apagado en todos los modos
			CHECK(Port::Ps5ModeOf(x) == m.id);
			x.motion_blur = true; // el jugador lo enciende: se respeta y el modo sigue siendo el mismo
			CHECK(Port::Ps5ModeOf(x) == m.id);
			// (12-10 e) resolucion por defecto al elegir el modo en el lanzador; ApplyPs5Mode no toca la salida
			CHECK(x.resolution == scr);
			CHECK(Port::Ps5DefaultResolution(m.id) == (m.h == 2160 ? "3840x2160" : m.h == 1440 || std::string(m.id) == "optimizado" ? "2560x1440" : "1920x1080"));
			// (12-10 c) Optimizado / PC bajos recursos: sin resolucion propia (3D 0, salida = la pantalla del jugador), sin cifra en el nombre
			// (12-10 f) tope: Optimizado 1440, PC bajos recursos 1080 (pantalla 4K / DSR no los sube)
			const int want = m.h != 0 ? m.h : std::string(m.id) == "bajos-recursos" ? 1080 : 1440;
			CHECK(Port::Ps5RenderHeight(m.id, 2160) == (m.h != 0 ? m.h : 2160));
			if (m.h == 0) CHECK(Port::Ps5BaseResolution(m.id).empty() && Port::Ps5ModeLabel(m.id).find("0p") == std::string::npos);
			p = Port::BuildLaunch(x, "PPSA01341", pc);
			CHECK(EnvOf(p, "KYTY_OUTPUT_HEIGHT") == std::to_string(want));
			CHECK(EnvOf(p, "KYTY_DISPLAY_HEIGHT") == std::to_string(want));
			CHECK(EnvOf(p, "KYTY_OUTPUT_MAX_HEIGHT") == "2160");
			CHECK(EnvOf(p, "KYTY_DS_FORCE_MODE") == "performance");
			EnvOf(p, "KYTY_RENDER_HEIGHT", &has);
			if (has) CHECK(std::atoi(EnvOf(p, "KYTY_RENDER_HEIGHT").c_str()) <= want);
		}
	}
	// (12-10 f/g, el usuario) Tabla de salida por modo: 4K solo Extremo / PS5 Calidad; 1440 Ultra, Rendimiento, Optimizado y
	// Souls equilibrado; 1080 PC bajos recursos, Souls ligero y Optimizado 16 GB / 8 GB. Con una 3D fija vieja (2160 de
	// Extremo), pantalla 4K / DSR y resolucion guardada 3840x2160: nada los sube. Una mas baja elegida se respeta.
	{
		struct S { const char* id; int h; };
		for (const S m: {S {"ligero", 1080}, S {"sin-tirones", 1080}, S {"equilibrado", 1440}}) {
			CHECK(Port::Ps5DefaultResolution(std::string("souls:") + m.id) == (m.h == 1080 ? "1920x1080" : "2560x1440"));
			for (const char* up: {"dlss-calidad", "fsr4-calidad", "nativo"}) {
				Port::Settings x = s;
				x.render3d = 2160, x.ps5_mode = "extremo";
				Port::ApplyPreset(&x, m.id);
				x.souls_mode = m.id, x.ps5_mode = "personalizado", x.res = up;
				CHECK(x.render3d == 0 && x.fullscreen && x.resolution == (m.h == 1080 ? "1920x1080" : "2560x1440"));
				Port::PcInfo big = pc;
				big.nvidia = true, big.screen_h = 2160;
				for (int stale: {0, 2160}) {
					x.render3d = stale;
					Port::Settings y = x;
					y.resolution = "3840x2160"; // guardada arriba: el tope la baja
					Port::CapModeResolution(&y);
					CHECK(y.resolution == x.resolution);
					for (const Port::Settings* z: {&x, &y}) {
						p = Port::BuildLaunch(*z, "PPSA01341", big);
						CHECK(EnvOf(p, "KYTY_OUTPUT_HEIGHT") == std::to_string(m.h));
						CHECK(EnvOf(p, "KYTY_DISPLAY_HEIGHT") == std::to_string(m.h));
						CHECK(EnvOf(p, "KYTY_SCREEN_HEIGHT") == std::to_string(m.h));
						EnvOf(p, "KYTY_RENDER_HEIGHT", &has);
						if (has) CHECK(std::atoi(EnvOf(p, "KYTY_RENDER_HEIGHT").c_str()) <= m.h);
					}
				}
				x.resolution = "1280x720"; // el jugador la baja: se respeta
				p = Port::BuildLaunch(x, "PPSA01341", big);
				CHECK(EnvOf(p, "KYTY_OUTPUT_HEIGHT") == "720");
			}
		}
		const std::string path = (std::filesystem::temp_directory_path() / "kyty-modo-f.ini").string();
		{
			std::ofstream f(path);
			f << "[x]\nmodo_souls=ligero\nmodo_grafico=personalizado\nresolucion_3d_fija=2160\npantalla_completa=1\nresolucion=3840x2160\n";
		}
		Port::Settings y;
		CHECK(Port::LoadSettings(path, &y));
		CHECK(y.souls_mode == "ligero" && y.render3d == 0);
		if (y.fullscreen) CHECK(y.resolution == "1920x1080");
		std::filesystem::remove(path);
	}
	// (12-10 c) settings.ini viejo: Optimizado con 1080 / PC bajos recursos con 720 guardados -> 3D 0 (no se fuerza)
	for (const char* m: {"optimizado", "bajos-recursos"}) {
		const std::string path = (std::filesystem::temp_directory_path() / "kyty-modo-c.ini").string();
		{
			std::ofstream f(path);
			f << "[x]\nmodo_grafico=" << m << "\nresolucion_3d_fija=" << (std::string(m) == "optimizado" ? 1080 : 720) << "\n";
		}
		Port::Settings y;
		CHECK(Port::LoadSettings(path, &y));
		CHECK(y.ps5_mode == m && y.render3d == 0);
		std::filesystem::remove(path);
	}
	// (12-10, el usuario) Souls ligero / equilibrado / Optimizado 16 GB / 8 GB, Optimizado y PC bajos recursos: Distancia de
	// dibujado lejana Ultra; el fundido que llega al juego (el ultimo r_fadeOutInstanceOverDistance) es 35.
	{
		const auto last_fade = [](const Port::Settings& z) {
			const std::string c = Port::LevelConvarsMain(z);
			const auto        at = c.rfind("r_fadeOutInstanceOverDistance=");
			return at == std::string::npos ? std::string() : c.substr(at + 30, c.find(';', at) == std::string::npos ? std::string::npos : c.find(';', at) - at - 30);
		};
		for (const char* m: {"ligero", "ligero-plus", "equilibrado", "sin-tirones"}) {
			Port::Settings z;
			Port::ApplyPreset(&z, m);
			CHECK(z.draw_far == "ultra");
			CHECK(last_fade(z) == "35");
		}
		for (const char* m: {"optimizado", "bajos-recursos"}) {
			Port::Settings z;
			Port::ApplyPs5Mode(&z, m, "test");
			CHECK(z.draw_far == "ultra");
			CHECK(last_fade(z) == "35");
		}
		Port::Settings z; // el jugador la cambia a mano despues: se respeta
		Port::ApplyPreset(&z, "ligero");
		z.draw_far = "medio";
		CHECK(last_fade(z) == "10");
	}
	// No DLSS on an AMD card.
	Port::PcInfo amd;
	amd.gpu    = "AMD Radeon RX 9070 XT";
	amd.nvidia = false;
	amd.amd    = true;
	Port::Settings d;
	d.res      = "dlss-calidad";
	d.framegen = "dlss-x3";
	p          = Port::BuildLaunch(d, "PPSA01341", amd);
	CHECK(EnvOf(p, "KYTY_UPSCALER") == "fsr");
	EnvOf(p, "KYTY_FRAMEGEN", &has);
	CHECK(!has);
	d.framegen = "amd-x2";
	p          = Port::BuildLaunch(d, "PPSA01341", amd);
	CHECK(EnvOf(p, "KYTY_ANTILAG") == "1"); // (auto: Anti-Lag 2 on AMD)
	// TU EQUIPO's table.
	Port::PcInfo t;
	t.gpu = "NVIDIA GeForce RTX 5080";
	Port::RecommendFor(&t);
	CHECK(t.recommended == "Extremo 2160p");
	t.gpu = "AMD Radeon RX 6600";
	Port::RecommendFor(&t);
	CHECK(t.recommended == "Modo Souls ligero");
	t.gpu = "AMD Radeon RX 580";
	Port::RecommendFor(&t);
	CHECK(t.unsupported);
	t.gpu = "AMD Radeon RX 5700 XT";
	Port::RecommendFor(&t);
	CHECK(t.unsupported);
	t.gpu = "NVIDIA GeForce GTX 1660";
	Port::RecommendFor(&t);
	CHECK(t.recommended == "Modo Souls PC low profile");
}

} // namespace

int main() {
	TestLaunch();
	const fs::path base = fs::temp_directory_path() / ("ds-update-tests-" + std::to_string(std::rand()));
	TestExcluded();
	TestMerge();
	TestShaderCacheMark();
	TestInstall(base);
	TestRollback(base);
	TestKeepTwoAndRestore(base);
	TestOldFiles(base);
	fs::remove_all(base);
	std::printf("%s (%d failures)\n", failures == 0 ? "PASS" : "FAILED", failures);
	return failures == 0 ? 0 : 1;
}
