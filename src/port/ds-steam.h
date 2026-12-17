// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#ifndef EMULATOR_SRC_PORT_DS_STEAM_H_
#define EMULATOR_SRC_PORT_DS_STEAM_H_

// "Demon's Souls" PC port (10-27c): "Anadir a Steam": a non-Steam shortcut to "Demon's Souls.exe" in every Steam user's
// userdata\<id>\config\shortcuts.vdf (appended; skipped where one to the same exe exists), its icon (the exe's, written
// next to it as "Demon's Souls.ico") and its artwork in config\grid (made from fondo-souls.jpg).

#include <filesystem>
#include <string>
#include <vector>

namespace Port::Steam {

// Spanish text of what was done (or why not); true when at least one Steam user has the shortcut now.
// (ds-pc-port37) The launcher's button: runs Anadir-a-Steam.cmd beside the exe (the script players use, which works) in
// its own window. False (report says why) when it is not there or does not start: then AddToSteam below.
bool RunAddToSteamScript(const std::filesystem::path& exe, std::string* report);
bool AddToSteam(const std::filesystem::path& exe, std::string* report);

// (steam-boton) The launcher's top "Añadir a Steam" button: Anadir-a-Steam.ps1 beside the exe (the same script as
// Anadir-a-Steam.cmd) run hidden (powershell -NoProfile -ExecutionPolicy Bypass -File), its output read to say what it did.
enum class ScriptResult { Added, AddedRestarted, AlreadyThere, NoSteam, NoUsers, Missing, Failed };
// `detail`: the script's last line when it failed (or why it could not start).
ScriptResult RunAddToSteamPs1(const std::filesystem::path& exe, std::string* detail);
// steam.exe's own icon, taken from the user's Steam install (HKCU\Software\Valve\Steam SteamPath / SteamExe),
// size x size straight RGBA. False when Steam is not installed (the button then goes without it).
bool SteamIconRgba(int size, std::vector<unsigned char>* rgba);

} // namespace Port::Steam

#endif // EMULATOR_SRC_PORT_DS_STEAM_H_
