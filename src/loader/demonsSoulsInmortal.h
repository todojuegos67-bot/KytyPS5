#pragma once

namespace Loader {
struct Program;
// (inmortal1) Read-only diagnostic: logs which "no damage" flag stops a hit from lowering an enemy's HP
// (demonsSoulsInmortal.cpp). Always on, no behavior change.
namespace DemonsSoulsInmortal {
void Install(Program* program);

// (nivel1) Enemies killed by THIS player (the online level): every hit goes through the hook at 0x32cf8a (apply hit,
// FUN_0032cf20: rdi = the hit chr, rsi = the attacker ChrIns, rdx = the hit), so a hit by the local player (*(*(0x27cf378)
// +0x258)) on a living enemy is remembered; PollKills (any thread, guarded reads) reports each of those whose HP
// (chr+0x710) reached 0, once. max_hp = chr+0x718, id = chr+0xac.
struct Kill {
	unsigned long long chr;
	int                max_hp;
	int                id;
};
int PollKills(Kill* out, int max); // the kills since the last call
// (regalo2) Milliseconds since the local player last hit a living enemy (~0: never in this run). The online level's
// zone-boss flags count only right after a fight (a flag that turns 1 while a save loads is no kill).
unsigned long long MsSinceLastHit();
} // namespace DemonsSoulsInmortal
} // namespace Loader
