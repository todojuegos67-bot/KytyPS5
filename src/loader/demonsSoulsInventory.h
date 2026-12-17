// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace Loader {
struct Program;
// (trucos3) F2 > Trucos > Inventario: items and spells added BY THE GAME'S OWN CODE on the GAME'S THREAD
// (demonsSoulsInventory.cpp). The menu queues; a detour on a per-frame call of the game thread runs the queue.
namespace DemonsSoulsInventory {
enum class Kind : int { Weapon = 0, Armor = 1, Ring = 2, Goods = 3, Magic = 4, Souls = 5 };
void Install(Program* program);
// True when the detour is in and ran in the last minute (a game was in play): only then Add is offered.
bool Ready();
// Queued for the game thread; false when not Ready or the queue is full. The result shows in Last().
bool Add(Kind kind, int id, int quantity);
// The last result, for the menu: 0 none yet, 1 added, -1 refused by the game (unknown id / no player data).
int  Last(int* id);
// (trucos8) Counts the results the game thread gave (each added / refused request): a change means a new Last().
int  ResultSeq();
// (trucos4) The cheat switches, written ON THE GAME THREAD each frame (the port thread's writes to the eboot's data were
// refused: "[port] trucos: write refused at eboot+0x27cbd50", log 20261120-032627). `vaddr` is an eboot vaddr; the byte
// is kept at `value` while `on`; turned off it is written 0 once. Logged with the prefix [trucos].
void SetFlag(uint64_t vaddr, bool on);
// The soul count set on the game thread (same checks as cp11_setSouls 0x4529c0); the result in Last() (id = souls).
bool SetSouls(int souls);
// (trucos4) Names from the game's own text tables (in memory, the player's language): the item list of a category is
// built on the game thread by asking the game's text lookup 0x6d1660 for "<Category>Name_<id>" over an id range, a
// budget a frame. ScanStart begins (or restarts) it; Scan gives the progress 0..100 (-1 not started); List the ids found
// with their names (UTF-8), ids with the same name as the previous one left out (weapon upgrades).
void ScanStart(Kind kind);
int  Scan(Kind kind);
std::vector<std::pair<int, std::string>> List(Kind kind);
// (trucos21) "Sin limite de peso": on the game thread each frame, the equipment weight class forced to Light (the
// debug convar "Override Equipment Weight Class": int at eboot+0x27c1268, 5 = no override, 0 = Light; read by
// 0x3011f0 for the roll / speed class) and the item-burden limit (float at *(pgd+0x130+0x250)+0x604, the one
// AddItem 0x432be0 compares with) held at 1e9; off: 5 written back and the limit restored.
void SetNoWeight(bool on);
// (stats1) F2 > Trucos > Nivel personaje: the 8 attributes set ON THE GAME THREAD the way the game's own level-up does
// (0x4ab750, the level-up screen's "apply one stat": base pgd+0x40+8*i and current pgd+0x44+8*i += delta; Intelligence
// -> 0x435810(pgd+0x130, int) magic slots, Faith -> 0x435870(pgd+0x130, faith) miracle slots; then the game's own
// recalculation 0x4aba00 (max HP / MP / stamina from Vitality / Intelligence / Endurance, 0x300100 / 0x300180 /
// 0x3001a0, the character's values and the current ones kept in range); soul level pgd+0x90 += delta).
// Order: Vitalidad, Intelecto, Aguante, Fuerza, Destreza, Magia, Fe, Suerte (the game's index 0..7). Each 1..99.
// Refused (nothing written) unless, at the moment it runs: player data and character exist and every attribute (base,
// current and requested) is 1..99. (stats4) The stored soul level pgd+0x90 is moved by the same deltas the attributes
// move (before + sum(deltas), as 0x4ab8b5 does); the old "level == sum - 80" gate was wrong (0x3007a0 is a derived/UI
// helper, not the stored level) and rejected real saves, so it was removed. StatsResult: 0 none yet, 1 applied,
// -1 refused (no player / character), -2 refused (an attribute out of 1..99).
bool SetStats(const int attributes[8]);
int  StatsResult(int* seq);
// (stats1) "Deshabilitar trucos y mejoras": while locked every cheat request (Add, SetSouls, SetStats) is refused and
// anything already queued is dropped on the game thread.
void SetLocked(bool locked);
bool Locked();
// (menu-nativo) A job run ON THE GAME THREAD at its next frame step (the same detour; nothing new is patched): the
// in-game options menu calls the game's own convar setters there. False when not Ready or the queue is full.
bool Post(std::function<void()> job);
// Hook installed (false: the game's bytes differ or no cave).
bool Installed();
// (regalo1) ONLINE rewards (the F3 round's cup, the gifts for the online points): NOT cheats. Called ONLY on the game
// thread (from a Post job); they ignore the cheat lock (online launches lock the cheats) and never MarkCheatsUsed.
//   GiveNow: the same AddItem 0x432be0 / LearnMagic path as Add (with the item-burden retry); false when refused.
//   AddSoulsNow: pgd+0x80 += add (capped at 999999999, as cp11_setSouls); before/after for the log.
//   HeldNow: how many the player has: the inventory (pgd+0x130: count +0x128, entries *(+0x130), 0x20 each: +0 type,
//   +4 id, +8 quantity, +0x14 in use), the storage box (*(pgd+0x5e0): entries +0x14 + 0x18*i, i <= *(+0xc014), word0 =
//   type | id, quantity (+8) | (+9 & 3) << 8; FUN_00463c90) and, for Magic, the learned list (*(pgd+0x5d0): +0x10
//   count, +0x18 + 0x10*i the ids; FUN_0044c8d0). family: a weapon counts with any of its upgrades (id / 100 equal).
//   -1: no player data.
bool GiveNow(Kind kind, int id, int quantity);
bool AddSoulsNow(int add, int* before, int* after);
int  HeldNow(Kind kind, int id, bool family);
// The item's name from the game's own text table (the player's language), game thread; false when it has none.
bool NameNow(Kind kind, int id, std::string* out);
} // namespace DemonsSoulsInventory
} // namespace Loader
