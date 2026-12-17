// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#ifndef EMULATOR_SRC_PORT_DS_BOSSRUSH_H_
#define EMULATOR_SRC_PORT_DS_BOSSRUSH_H_

// (bossrush1) "Demon's Souls" PC port, Boss Rush (KYTY_BOSSRUSH=1, off by default): the files' side.
//
// How the game's progress is kept untouched: a SANDBOX of the save, not an undo of each change.
//   Entering: _SaveData is copied whole to _SaveData-copias\BossRush-<date-time> (a .tmp folder renamed when complete)
//   and _SaveData\port-bossrush.ini is written with estado=activo (the copy, the title, the hash of each character's
//   USR-DATA in it). Whatever the game saves during the rush (boss flags, world / character tendency, the place, the
//   form, a bloodstain, souls lost) is only in the live files.
//   Leaving (won, died, abandoned): the game's saves are blocked (Libs::SaveData::BlockForExit, the F1 path), every
//   save slot folder of the title (the characters SAVEDATA0PlayerProfile* and the rest; each .kyty-param) is put back from the copy (copied beside as .bossrush-tmp,
//   then swapped by renames), each USR-DATA is checked byte for byte (FNV-1a 32) against the copy, estado=restaurado,
//   and the game closes. The next JUGAR loads the save exactly as it was when the rush began.
//   A crash, Alt+F4 or the game's own "quit" during the rush: estado is still activo, so the next start
//   (RecoverAtStart, before the emulator opens any save) restores the copy first.
// (bossrush2) KYTY_BOSSRUSH=2 keeps all of this as the safety net but normally does not close the game: the way back is
// in memory (ds-bossrush.inc: the game's own cp11_gameSave / cp11_gameLoad) and the game's saves during the rush go to
// _SaveData-bossrush (Libs::SaveData::SetSandbox), thrown away; only if the way back cannot be checked, the path above.
// Only what the rush gave is kept: the bosses defeated in it are written here (derrotados=) and the game gives their
// rewards after the restore (ds-bossrush.inc), then the file is renamed port-bossrush.ini.hecho.

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace Port::BossRushFiles {

struct Marker {
	std::string           estado;     // "activo" | "restaurado" ("" none)
	std::string           copia;      // the backup folder (UTF-8, absolute)
	std::string           titulo;     // PPSA01341
	std::vector<uint32_t> derrotados; // boss flags defeated in the rush (rewards owed)
	std::vector<int>      niveles;    // their reward tier, same order
	bool                  dados = false; // rewards given after the restore
	int                   diferencias = -1; // flag bits that differed after the return (-1 not checked yet)
	std::string           vivo = "_SaveData"; // (rando-partida) the save folder the rush copied (_SaveData, -trucos, -randomizer)
};

std::filesystem::path MarkerFile(const std::filesystem::path& root); // <root>\_SaveData\port-bossrush.ini
bool Read(const std::filesystem::path& root, Marker* m);
bool Write(const std::filesystem::path& root, const Marker& m);

// The copy of _SaveData and the marker (estado=activo). flags: the game's event-flag area at entry (kept as
// banderas.bin in the copy, compared after the return). false: nothing written (err says why).
bool Begin(const std::filesystem::path& root, const std::string& title, const std::vector<uint8_t>& flags, std::string* where,
           std::string* err);
// A boss defeated in the rush (its reward owed): appended to the marker.
bool AddDefeated(const std::filesystem::path& root, uint32_t flag, int tier);
// The characters' saves put back from the copy and checked; estado=restaurado. The game must not be saving (call it
// after BlockForExit, or before the emulator starts).
bool RestoreNow(const std::filesystem::path& root, std::string* err);
// The flags kept at entry (empty: none).
std::vector<uint8_t> EntryFlags(const Marker& m);
// Before the emulator starts (ds-main.cpp, JUGAR): a rush left active (crash, quit) is restored now. Logged [bossrush].
void RecoverAtStart(const std::filesystem::path& root);
// Rewards given: the marker becomes port-bossrush.ini.hecho.
void Finish(const std::filesystem::path& root);

// (bossrush-lista) The bosses COMPLETED in the Boss Rush (defeated inside a rush, ds-bossrush.inc Tick "JEFE DERROTADO"),
// for the list's green / red marks, its percentage and the gold trophy. Kept across saves and sessions, one per
// installation, outside the game's save: <root>\_SaveData\port-bossrush-completados.ini ("completados=4096,4224,...",
// the bosses' defeated flags). A plain file at the top of _SaveData: the rush's restore (RestoreNow) only puts back the
// save slot FOLDERS of the title, so it is never undone by the way back. Written whole to .tmp, then renamed over.
std::filesystem::path CompletedFile(const std::filesystem::path& root);
std::vector<uint32_t> ReadCompleted(const std::filesystem::path& root);
// flag added (once). *added: true when it was not there yet. false: not written.
bool AddCompleted(const std::filesystem::path& root, uint32_t flag, bool* added);

} // namespace Port::BossRushFiles

#endif // EMULATOR_SRC_PORT_DS_BOSSRUSH_H_
