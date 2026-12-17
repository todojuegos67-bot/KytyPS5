// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
// (telemetria1) Anonymous performance summary of each game session, sent to our online server (POST /kyty/telemetria,
// the same host and port as /kyty/ranking) to optimize the port with data from real PCs. ds-telemetria.cpp.
//
// Zero cost while playing: nothing runs during the game. At the game's start one small file is written
// (logs\telemetria\pendiente-<pid>.txt: the log's path and the session's settings); at its end one line is added (how it
// ended). The summary is made afterwards by a separate hidden process ("Demon's Souls.exe" --telemetria, low priority)
// that reads the session's own log ([fps], [pace], [tiron1], [ram], [vram-drv], [vram-emu], SLOW Frame...), sends it
// and deletes the pending file. Started when the game ends (if no other process of ours starts then) and at every start
// (a session left pending by a crash, a kill or an offline server is sent then).
// Off: settings.ini telemetria_rendimiento=0 (the launcher's box) or KYTY_TELEMETRIA=0: nothing is written or sent.
// (telemetria2) Format v=2: the figures also by phase ("fases": carga up to the first world, arranque its first 30 s or
// while the background shader compilation takes over a core, partida the rest; ram.pagino counts only the play), by zone
// ("zonas": the map from "Scene:" and its area from the game's activity, e.g. Boletaria 1-1, with time and hitches) and
// the multiplayer time ("multijugador": co-op / duel sessions, how long, the role; nothing of the other players).
// Privacy: no account name, password, IP, user path or anything personal; only a random id per installation.
#include <filesystem>
#include <istream>
#include <string>

namespace Port {
struct Settings;
namespace Telemetria {

bool Enabled(bool setting); // the box and KYTY_TELEMETRIA (=0: off)

// "Demon's Souls.exe" --telemetria [--esperar <pid>]: the sender process (no window, no log of its own).
bool IsCommand(int argc, char* argv[]);
int  Main(int argc, char* argv[]);

// The game process: its start (log, version, the settings that matter) and its end (how). Each a small file write.
std::string SettingsJson(const Settings& s);
void        NoteStart(const std::filesystem::path& root, const std::string& log, const std::string& version, const std::string& settings_json);
void        NoteEnd(const char* how);
// At every start: the sender for sessions left pending (wait_pid: a game still ending, 0 none). Off: they are deleted.
void StartupCheck(const std::filesystem::path& exe, bool enabled, unsigned long wait_pid);
// At the game's end when no other process of ours starts (no launcher reopened, no restart): the sender, which waits
// for this process to end first. Only after NoteStart.
void SpawnAtEnd(const std::filesystem::path& exe);

// Pure (tested offline on the real logs): the session's summary from its log. how: the end as the game wrote it ("":
// none, the process died). Returns a JSON object (a few KB).
struct SessionInfo {
	std::string id, version, how, settings_json;
	long long   start_epoch = 0, end_epoch = 0;
	// The PC (the sender reads them; the log's are used when empty).
	std::string cpu_model;
	int         cpu_threads = 0;
	long long   ram_total_mib = 0;
};
std::string SummaryFromLog(std::istream& log, const SessionInfo& info);

} // namespace Telemetria
} // namespace Port
