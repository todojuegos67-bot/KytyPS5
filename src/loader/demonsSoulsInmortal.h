// Traído de todojuegos67-bot/kytyps5 (GPL-2)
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
// (brjuez) The local player's hits on one ChrIns (the Boss Rush's "does the boss take damage" line), counted in the same
// hook (0x32cf8a: FUN_0032d090 already computed the damage hit+0x16c, FUN_00204950 applied the event bodies' rates by the
// hit part hit+0xf0; r8 != 0: HP not subtracted). Up to 16 chrs, the oldest replaced. false: no hit by the player yet.
struct HitStat {
	int hits;        // the player's hits that reached the apply-hit
	int with_damage; // damage >= 1 and r8 == 0 (HP subtracted)
	int zero;        // damage < 1 (an event body with rate 0 / a part that repels) or r8 != 0
	int damage_sum;  // the damage of with_damage
	int last_part;   // hit+0xf0 of the last hit
	int last_zero_part;
};
bool PlayerHitsOn(unsigned long long chr, HitStat* out);
// (pvp-bots12) The random bot (0: none): each hit on it is logged (damage, HP before/after, chr type, the no-damage
// flags 0x32d630 checks) and its damage hit+0x16c multiplied by damage_mul (>= 1 left) before 0x32d630 subtracts it.
// Its HP is never written: SetMaxHp FUN_00336c50 (max = v, HP clamped to it) is called again by the game.
void SetBotScale(unsigned long long chr, float damage_mul);
// (marcador1) The "enemy without hitbox / invincible" marker (F5 or Select / touch pad + L3 held 1 s, ds-menu.cpp): one
// [enemigo-marcado] line with the time and one per character within 15 m of the player (HP, the flags DecideDamage
// 0x3c3230 checks, the collision ChrCtrl+0xf8 / body ChrCtrl+0x28, AI, what the player's weapon did to it). Read only,
// on its own thread; a short notice on screen. KYTY_MARCADOR=0 turns it (and the [enemigo-sin-hitbox] watcher) off.
void Marcar(const char* how);
} // namespace DemonsSoulsInmortal
} // namespace Loader
