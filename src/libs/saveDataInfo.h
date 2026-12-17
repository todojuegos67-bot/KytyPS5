#ifndef EMULATOR_SRC_LIBS_SAVEDATAINFO_H_
#define EMULATOR_SRC_LIBS_SAVEDATAINFO_H_

#include <cstdint>
#include <string>
#include <string_view>

namespace Libs::SaveData {

// What the system's save data list shows of a slot: the texts the game last gave it (SaveDataSetParam; empty for a
// slot no session of this emulator has saved since they were kept) and its modification time (0: no such slot).
struct SaveSlotInfo {
	std::string title;
	std::string sub_title;
	std::string detail;
	int64_t     mtime = 0;
};

SaveSlotInfo GetSaveSlotInfo(std::string_view dir_name);

// (ds-pc-port8) The PC port's save-and-quit (F1):
int         MountedSlots();        // the slots the game has mounted now
uint64_t    PlayerProfileMounts(); // successful mounts of a SAVEDATA0PlayerProfile* slot so far (the title reads it, Continue loads it)
std::string TitleId();
// Waits up to `timeout_ms` for no slot mounted and no save file open for writing during `settle_ms`, then refuses every
// new mount and save data memory write (SAVE_DATA_ERROR_BUSY) until the process ends: no save starts after it. True:
// the game was idle; false: the time ran out (new saves refused all the same).
bool        BlockForExit(int timeout_ms, int settle_ms);
// Every slot of this title flushed to disk.
void        FlushAll();
// (bossrush2) The Boss Rush's save sandbox (KYTY_BOSSRUSH=2): on, every save slot the game mounts is a copy in
// _SaveData-bossrush (seeded from the real one) and nothing of the game's saves reaches _SaveData (the game's calls all
// succeed); off, back to _SaveData and the copies deleted. Switched only when no slot is mounted and no save file is
// open (waits up to `timeout_ms`; false: not switched).
bool        SetSandbox(bool on, int timeout_ms);
bool        SandboxActive();
// (trucos-partida) Two saves: _SaveData (clean; the online mode always plays it) and _SaveData-trucos (offline with
// cheats). SaveRoot: the folder in use now. UseCheatSaveAtStart (before the game mounts anything): on and a cheat save
// exists -> it is used; otherwise _SaveData. SwitchToCheatSave: once per session, when no save is in progress (waits up
// to `timeout_ms`, refused during the Boss Rush sandbox): _SaveData copied to _SaveData-trucos (an earlier cheat save is
// moved whole to _SaveData-copias\Trucos-<time>, `archived`) and every later save goes there. False: not switched.
const char* SaveRoot();
bool        CheatSaveActive();
bool        UseCheatSaveAtStart(bool on);
bool        SwitchToCheatSave(int timeout_ms, std::string* archived);
// (rando-partida) The randomizer's own save folder, _SaveData-randomizer (created empty the first time: a new game).
// Before the game mounts anything; on, it wins over the cheats' save and _SaveData is never touched this session.
bool        UseRandoSaveAtStart(bool on);
bool        RandoSaveActive();

} // namespace Libs::SaveData

#endif /* EMULATOR_SRC_LIBS_SAVEDATAINFO_H_ */
