#include "loader/gameArgs.h"

#include "common/emulatorConfig.h"
#include "common/file.h"
#include "graphics/host_gpu/renderer/demonsSouls.h"
#include "loader/demonsSoulsSuperResolution.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace Loader::GameArgs {
namespace {

// (21/12) KYTY_CINE_TARGET60 (default 1): the cinematic preset's TargetFramesPerSecond read as 60.
bool CineSixtyTarget() {
	const char* v = std::getenv("KYTY_CINE_TARGET60");
	return v == nullptr || v[0] != '0';
}


// One "+name=value" line per console variable: Demon's Souls' defaults, then those of KYTY_GAME_CONVARS (';' or ','
// between entries), whose names replace the defaults'. The default: no XPR index-buffer culling, a GPU pass that culls
// every object's triangles (~2800 compute dispatches a frame at Boletaria 1-1) before drawing them; the PC GPU draws
// them all instead, the image unchanged (Boletaria 1-1 standing 34.30 -> 36.48 fps; doIndexBufferCulling=true: back).
// sound_enableAmbisonics=false: the game's own mix for speakers. Left alone it gives a console's system a fifth-order ambisonics
// scene to render, of which the emulator plays the first order (libAudio2.cpp): music and ambience close to mono (left and right
// correlate 0.74 in the Nexus and 0.93 at Latria, here 0.27 and 0.42; issue #294) and speech 7 dB lower against the ambience.
// The third-order voice files play here too, and the frames cost the same (=true: back).
// Above a 60 Hz vblank also gameMinDeltaTime=0.004 (as run_ds.sh gives it): the game steps by at least a frame of its
// target rate each frame, so every frame past 60 fps played it that much faster (whatever started the emulator).
// KYTY_SKIP_LOGOS=1: the game's own cp11_debug_skipSplashScreens=true, no start-up logos (Sony Interactive Entertainment
// presents, PlayStation Studios, Bluepoint: ~16 s that no button skips; issue #263). The opening cinematic still plays.
// A test switch only: the launchers no longer offer it, as a player with it on crashed twice after ~50 minutes and
// played over two hours without it (issue #266; in the game's code it only keeps the logo movie from starting).
bool SkipLogos() {
	const char* value = std::getenv("KYTY_SKIP_LOGOS");
	return value != nullptr && value[0] == '1';
}

// Traído de todojuegos67-bot/kytyps5 (GPL-2). (10-25) Teclado y ratón: la velocidad de cámara del juego
// (cp11_Setting_CameraSpeed) subida a KYTY_KBM_CAM_MIN (10 por defecto; 0 deja la del lanzador) con KYTY_KBM=1.
struct CamSpeed {
	int  speed  = 0;
	int  asked  = 0;
	bool raised = false;
};
const CamSpeed& Cam() {
	static const CamSpeed c = [] {
		CamSpeed    r;
		std::string list;
		for (const char* name: {"KYTY_GAME_CONVARS", "KYTY_GAME_CONVARS_EXTRA"})
			if (const char* v = std::getenv(name); v != nullptr) list += std::string(v) + ";";
		const std::string key = "cp11_Setting_CameraSpeed=";
		for (size_t at = list.find(key); at != std::string::npos; at = list.find(key, at + 1))
			r.asked = std::atoi(list.c_str() + at + key.size());
		r.speed = r.asked;
		auto is1 = [](const char* name) {
			const char* v = std::getenv(name);
			return v != nullptr && v[0] == '1' && v[1] == '\0';
		};
		if (is1("KYTY_KBM") || is1("KYTY_KBM_CALIBRATE")) {
			const char* v     = std::getenv("KYTY_KBM_CAM_MIN");
			const int   floor = std::clamp(v != nullptr && *v != '\0' ? std::atoi(v) : 10, 0, 15);
			if (floor > 0 && r.speed < floor) r.speed = floor, r.raised = true;
		}
		if (r.raised) {
			std::printf("Game convars: keyboard and mouse: camera speed %d (asked %d; KYTY_KBM_CAM_MIN, 0 keeps it)\n", r.speed, r.asked);
			std::fflush(stdout);
		}
		return r;
	}();
	return c;
}

const std::string& ExtraLines() {
	static const std::string lines = [] {
		std::vector<std::pair<std::string, std::string>> entries; // (name, "name=value")
		const auto add = [&](const std::string& list) {
			for (size_t at = 0; at < list.size();) {
				auto end = list.find_first_of(";,", at);
				if (end == std::string::npos) end = list.size();
				const auto first = list.find_first_not_of(' ', at);
				const auto last  = list.find_last_not_of(' ', end - 1);
				if (first != std::string::npos && first < end && last >= first) {
					auto       entry = list.substr(first, last - first + 1);
					const auto name  = entry.substr(0, entry.find('='));
					std::erase_if(entries, [&](const auto& held) { return held.first == name; });
					entries.emplace_back(name, std::move(entry));
				}
				at = end + 1;
			}
		};
		const char* value = std::getenv("KYTY_GAME_CONVARS"); // (0: none, not even the defaults)
		if (value != nullptr && std::string_view(value) == "0") return std::string();
		if (Libs::Graphics::DemonsSouls::IsSupportedGame()) {
			add("doIndexBufferCulling=false");
			add("sound_enableAmbisonics=false");
			if (Config::GetVblankFrequency() > 60) add("gameMinDeltaTime=0.004");
			if (SkipLogos()) add("cp11_debug_skipSplashScreens=true");
		}
		if (value != nullptr) add(value);
		// (17/12, el usuario: "Sombras de antorchas: No" y salian) Como su fork: KYTY_GAME_CONVARS_EXTRA despues del de lanzador
		// (Ajustes del juego gs_*, IBL, teselado, Sombras mejoradas...). Este fork no lo leia: todos esos ajustes se ignoraban.
		if (const char* extra = std::getenv("KYTY_GAME_CONVARS_EXTRA"); extra != nullptr && *extra != '\0') {
			add(extra);
			std::printf("Game convars: KYTY_GAME_CONVARS_EXTRA=%s (after the launcher's)\n", extra);
			std::fflush(stdout);
		}
		if (Cam().raised) add("cp11_Setting_CameraSpeed=" + std::to_string(Cam().speed)); // (teclado y ratón)
		std::string out;
		for (const auto& [name, entry]: entries) out += "+" + entry + "\n";
		// Traído de todojuegos67-bot/kytyps5 (GPL-2). (online2/online3) KYTY_ONLINE=1: el servidor propio del online
		// (Ghidra, eboot 01.007.000): ds_domainserver (convar eboot+0x282db08) lleva getServerState (eboot+0x663e40) a
		// "<url>/dsmaster/ss"; cp11_summoning_sandbox (eboot+0x282ddd8) no vacío; cp11_addServer (eboot+0x14555d0) mete
		// la entrada en la lista de servidores, y cp11_determineServerPings (eboot+0x1455560) lanza la pasada de ping que
		// la selecciona. Sin estas líneas el paso de red del menú (eboot+0x79e410) no tiene servidor: el juego nunca
		// crea su cliente HTTP (Http2Init/Http2CreateTemplate) ni pide /ping, /dsmaster/ss ni /dsgame/* (sin
		// invocaciones, mensajes ni fantasmas), aunque el login y el relay de voz/ping sí funcionen.
		if (const char* on = std::getenv("KYTY_ONLINE"); on != nullptr && on[0] == '1') {
			const char* s      = std::getenv("KYTY_ONLINE_SERVER");
			std::string server = (s != nullptr && s[0] != '\0') ? s : "127.0.0.1:8090";
			if (server.find_first_of("+-= ") != std::string::npos) {
				std::printf("Game convars: KYTY_ONLINE_SERVER=%s has '+', '-', '=' or a space; use an IP:port. Using 127.0.0.1:8090\n",
				            server.c_str());
				server = "127.0.0.1:8090";
			}
			const std::string url = "http://" + server;
			out += "+ds_domainserver=" + url + "\n";
			out += "+cp11_summoning_sandbox=kyty\n";
			for (const char* language: {"Global", "English", "Spanish"})
				out += std::string("+cp11_addServer All ") + language + " KytyOnline kyty " + url + "/ping " + url + "\n";
			out += "+cp11_determineServerPings\n";
			std::printf("Game convars: online (KYTY_ONLINE=1): server %s\n", url.c_str());
			std::fflush(stdout);
		}
		return out;
	}();
	return lines;
}

enum class Kind { None, Args, PerfConfig, HighConfig };

} // namespace

bool HighConfigToTrinity() {
	if (!DemonsSoulsSuperResolution::Active()) return false;
	const char* v = std::getenv("KYTY_CINE_SR");
	return !(v != nullptr && v[0] == '0');
}

namespace {

// The engine opens them as "$/packagecmdlineargs.txt" and "$/misc/renderconfig_ps5_perf.txt" (lower case): the
// names are compared without case.
Kind KindOf(const std::filesystem::path& real) {
	auto name = real.filename().string();
	for (auto& c: name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	if (name == "packagecmdlineargs.txt" && !ExtraLines().empty()) return Kind::Args;
	if (name == "renderconfig_ps5_perf.txt" && DemonsSoulsSuperResolution::Active()) return Kind::PerfConfig;
	if (name == "renderconfig_ps5_high.txt" && HighConfigToTrinity()) return Kind::HighConfig;
	return Kind::None;
}

std::string Contents(const std::filesystem::path& real, Kind kind) {
	std::string  text;
	Common::File in;
	if (in.Open(real, Common::File::Mode::Read)) { // (also a game archive's member)
		text.resize(static_cast<size_t>(in.Size()));
		uint32_t read = 0;
		in.Read(text.data(), static_cast<uint32_t>(text.size()), &read);
		text.resize(read);
	}
	if (!text.empty() && text.back() != '\n') text += '\n';
	if (kind == Kind::Args) return text + ExtraLines();
	// The performance mode's display mode: 5 (the PS5 Pro's: 2688x1512 and super resolution), the rest of it kept.
	// (cine-auto, 20/12) The cinematic mode's (RenderConfig_PS5_High, preset 2) too: its own WantsSuperHigh was display
	// mode 4, the 3D at the output's 3840x2160 with no upscaler (log 20261220-224253-683: DLSS Calidad 2560x1440 -> 4K
	// became 4K native on choosing Cinematic in the game's menu, VRAM 12.0 -> 14.3 GB, 47 fps). At 5 it keeps the rest of
	// its preset (IBL Full, tessellation 18 / 0.02 / 15 / 3) and renders the upscaler's 3D. [Ghidra] FUN_0003d610 reads
	// every RenderConfig_PS5_*.txt once at boot into its preset; FUN_00041db0 applies one on a mode change.
	std::string out;
	bool        replaced = false;
	for (size_t at = 0; at < text.size();) {
		const auto end  = text.find('\n', at);
		const auto line = text.substr(at, end - at + 1);
		if (line.find("r_Wants4K") != std::string::npos) {
			static std::atomic<bool> high_logged {false};
			if (kind == Kind::HighConfig && !high_logged.exchange(true)) {
				std::string shown = line;
				while (!shown.empty() && (shown.back() == '\n' || shown.back() == '\r')) shown.pop_back();
				std::printf("Game args: RenderConfig_PS5_High: \"%s\" -> \"+r_Wants4K = WantsTrinity\"\n", shown.c_str());
			}
			out += "+r_Wants4K = WantsTrinity\n";
			replaced = true;
		} else if (kind == Kind::HighConfig && line.find("TargetFramesPerSecond") != std::string::npos && CineSixtyTarget()) {
			// (21/12) The cinematic preset's TargetFramesPerSecond = 30: the only line still different from the performance
			// preset the game used before (IBL / tessellation already come from the launcher's convars, display mode 5 both).
			// The game runs at 60 (KYTY_DS_SIXTY_STEP), so its 30 target is wrong for anything timed by it; the owner saw the
			// image "como borroso, como un filtro" once the cinematic mode was the default. KYTY_CINE_TARGET60=0 keeps the 30.
			std::printf("Game args: RenderConfig_PS5_High: TargetFramesPerSecond 30 -> 60 (KYTY_CINE_TARGET60)\n");
			out += "+TargetFramesPerSecond = 60\n";
		} else {
			out += line;
		}
		if (end == std::string::npos) break;
		at = end + 1;
	}
	return replaced ? out : out + "+r_Wants4K = WantsTrinity\n";
}

} // namespace

int KbmCameraSpeed() { return Cam().speed; }       // Traído de todojuegos67-bot/kytyps5 (GPL-2)
bool KbmCameraSpeedRaised() { return Cam().raised; }

std::filesystem::path RedirectRead(const std::filesystem::path& real) {
	const auto kind = KindOf(real);
	if (kind == Kind::None) return {};
	static std::mutex mutex;
	std::lock_guard   lock(mutex);
	// The copy goes next to the temporary files; one that cannot be written leaves the file as it is.
	std::error_code error;
	const auto      copy = std::filesystem::temp_directory_path(error) /
	                  (kind == Kind::Args         ? "kyty-PackageCmdLineArgs.txt"
	                   : kind == Kind::HighConfig ? "kyty-RenderConfig_PS5_High.txt"
	                                              : "kyty-RenderConfig_PS5_Perf.txt");
	if (error) return {};
	const auto    text = Contents(real, kind);
	std::ofstream out(copy, std::ios::binary | std::ios::trunc);
	out.write(text.data(), static_cast<std::streamsize>(text.size()));
	out.close();
	if (!out) return {};
	if (kind == Kind::Args) {
		std::printf("Game args: %s read with\n%s", real.string().c_str(), ExtraLines().c_str());
	} else {
		std::printf("Game args: %s read with r_Wants4K = WantsTrinity%s\n", real.string().c_str(),
		            kind == Kind::HighConfig ? " (cine-auto: the cinematic mode with the upscaler's 3D; KYTY_CINE_SR=0: its display mode 4)" : "");
	}
	std::fflush(stdout);
	return copy;
}

std::optional<uint64_t> RedirectedSize(const std::filesystem::path& real) {
	const auto kind = KindOf(real);
	if (kind == Kind::None) return std::nullopt;
	return Contents(real, kind).size();
}

} // namespace Loader::GameArgs
