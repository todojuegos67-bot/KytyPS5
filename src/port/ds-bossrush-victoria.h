#ifndef EMULATOR_SRC_PORT_DS_BOSSRUSH_VICTORIA_H_
#define EMULATOR_SRC_PORT_DS_BOSSRUSH_VICTORIA_H_

// (br-victoria 22/12) Boss Rush: when a fight is WON and how the rush LEAVES it. Pure logic (no game reads, no clock, no
// threads): ds-bossrush.inc Tick feeds it 4 times a second; tests/BossRushVictoriaTests.cpp runs the same code.
//
// What the game's own scripts do (dvdroot/script/m0A_0B_00_00.lua, read for the 17 bosses): the boss's defeated flag is
// written in ONE place of all the scripts, the handler of OnCharacterDead(<flag>, <boss entity>). In 15 bosses the handler
// writes it always. Two have a condition:
//  - Maneater (5251): both dead (5250 and 5253), and then 1 s later.
//  - Fool's Idol (5123, m04_00_00_00.lua OnEvent_5123_call): ONLY if flag 390 is on = the prisoner who worships her (entity
//    500, c2070_0008, upstairs) is dead. With him alive she dies on the screen, the flag is never written and the script
//    waits (2034 NetRegionCondition) for the player to LEAVE the room to bring her back: the church stays empty for ever.
//    Boss Rush goes straight to her fog, so he was always alive (the user's flags: 390 = 0). See kLocal / PrepWorld.
//
// The rule: (a) the flag from 0 to 1 in THIS fight; with the boss's body not dead yet, only after kConfirmMs in a row; or
// (b) the boss's body (all its entities, seen alive in this fight, read present with HP 0) dead for kBodyMs without the flag.
// The false victories the old checks were for stay out: a flag of another rush or of a save just loaded is not a 0 -> 1
// of this fight (Arm; Load below), and an entity that is merely not there (map unloaded) is not a dead body.

#include <cstdint>

namespace DsBossVictoria {

constexpr int64_t kConfirmMs = 1000;  // the flag at 1 with the boss's body not dead: this long in a row
constexpr int64_t kBodyMs    = 6000;  // the body dead without the flag: this long in a row (Maneater's flag comes 1 s after)
constexpr int64_t kLoadMs    = 1200;  // the player's place not readable this long: a level load, the base is lost
constexpr int64_t kBrokenMs  = 10000; // after a load the flag is at 1 and there is no boss: the fight cannot go on

struct Ent {
	bool used    = false;
	bool present = false; // in the game's entity table
	int  hp      = -1;    // -1 not readable
};
struct FightIn {
	int64_t ms         = 0;
	int     flag       = -1; // -1 not readable
	Ent     e[2];
	bool    here        = false; // the player's place readable, in the boss's world
	bool    player_dead = false;
};
enum class Verdict { None, Flag, FlagConfirmed, Body, Broken };

class Fight {
public:
	// The fight begins: TravelWorker read the flag at 0 after the load and the boss alive in its arena.
	void Arm(int64_t ms) {
		*this = Fight {};
		m_on = m_base = true;
		m_t0 = ms;
		m_alive[0] = m_alive[1] = true; // (seen by TravelWorker: it may die before Tick's first look)
	}
	void    Disarm() { m_on = false; }
	bool    On() const { return m_on; }
	int64_t FlagAt() const { return m_flag_ms; }  // ms of the 0 -> 1 (-1 none)
	int64_t BodyAt() const { return m_body_ms; }  // ms since the body is dead (-1 no)
	int64_t Start() const { return m_t0; }
	bool    LoadSeen() const { return m_loads > 0; }

	Verdict Step(const FightIn& in) {
		if (!m_on) return Verdict::None;
		if (!in.here) { // a load or a place not readable: nothing is decided on such a read
			if (m_away < 0) m_away = in.ms;
			if (in.ms - m_away >= kLoadMs && !m_loading) {
				m_loading = true;
				m_base    = false; // the flags may come from a save now: a 1 is no longer "from 0 to 1"
				m_loads++;
				for (auto& s: m_dead) s = false;
				for (auto& s: m_alive) s = false;
				m_flag_ms = m_body_ms = m_broken = -1;
			}
			return Verdict::None;
		}
		m_away    = -1;
		m_loading = false;
		// The bodies: dead = read present with HP 0 after having been read alive in this fight (kept when the game removes
		// it afterwards); alive again (a revival): not dead.
		int used = 0, dead = 0;
		for (int i = 0; i < 2; i++) {
			if (!in.e[i].used) continue;
			used++;
			if (in.e[i].present && in.e[i].hp > 0) m_alive[i] = true, m_dead[i] = false;
			else if (in.e[i].present && in.e[i].hp == 0 && m_alive[i]) m_dead[i] = true;
			if (m_dead[i]) dead++;
		}
		const bool body = used > 0 && dead == used;
		if (!body) m_body_ms = -1;
		else if (m_body_ms < 0) m_body_ms = in.ms;

		if (in.flag == 0) {
			m_base    = true;
			m_flag_ms = m_broken = -1;
		} else if (in.flag == 1 && m_base) {
			if (m_flag_ms < 0) m_flag_ms = in.ms;
			m_broken = -1;
			if (body) return Done(Verdict::Flag);
			if (in.ms - m_flag_ms >= kConfirmMs) return Done(Verdict::FlagConfirmed);
			return Verdict::None;
		} else if (in.flag == 1) { // no base: after a load. Never a victory by the flag
			bool alive = false;
			for (int i = 0; i < 2; i++) alive = alive || (in.e[i].used && in.e[i].present && in.e[i].hp > 0);
			if (alive || body || in.player_dead) m_broken = -1;
			else if (m_broken < 0) m_broken = in.ms;
			else if (in.ms - m_broken >= kBrokenMs) return Done(Verdict::Broken);
		}
		if (body && !in.player_dead && in.ms - m_body_ms >= kBodyMs) return Done(Verdict::Body);
		return Verdict::None;
	}

private:
	Verdict Done(Verdict v) {
		m_on = false;
		return v;
	}
	bool    m_on = false, m_base = false, m_loading = false;
	int     m_loads = 0;
	int64_t m_t0 = 0, m_away = -1, m_flag_ms = -1, m_body_ms = -1, m_broken = -1;
	bool    m_alive[2] {}, m_dead[2] {};
};

// ---- Where the game keeps an event flag (Ghidra 01.007.000: IsCompleteEvent FUN_002a7550 / SetEventFlag FUN_002a7400 read and
// write bits[flag >> 3] for flag < 0x4680; the map change FUN_002a7230 swaps two windows of it with the worlds' copies). ----
constexpr uint32_t LoadedAt(uint32_t flag) { return flag >> 3u; }
// The byte of world w's (1..8) own copy of a flag that lives in a window; 0: a global flag (no copy; the bosses' are these).
constexpr uint32_t CopyAt(int w, uint32_t flag) {
	const uint32_t i = flag >> 3u, k = static_cast<uint32_t>(w) - 1u;
	return i < 400u ? 0x8d0u + 400u * k + i : i >= 0x400u && i < 0x600u ? 0x2b1cu + 0x200u * k + (i - 0x400u) : 0u;
}

// ---- The way out once the victory is accepted: it ALWAYS leaves (the next boss or the way back). ----
constexpr int64_t kSeeMs    = 8500;  // the game's banner seen (g_BPActiveTextEffectDisplayTime)
constexpr int64_t kSteadyMs = 1500;  // the souls unchanged this long
constexpr int64_t kTopMs    = 15000; // whatever the souls do
constexpr int64_t kCineMs   = 60000; // a cinematic of the game (Fool's Idol 410) is let end, this long at most
constexpr int64_t kDeadMs   = 25000; // the player dead meanwhile: the death's own way back has this long
constexpr int64_t kRetryMs  = 3000;  // an order not seen to start: given again
constexpr int     kNextMax  = 2;     // tries of the next boss before the way back
constexpr int     kEndMax   = 3;     // tries of the way back before the safe one (copy restored, the game closes)

struct ExitIn {
	int64_t ms          = 0;
	int     souls       = -1;
	bool    cine        = false; // a cinematic of the game playing
	bool    player_dead = false;
	bool    queued      = false; // another boss waits in this rush
	bool    left        = false; // the order was taken: travelling, or the way back running
	bool    ending      = false; // (Allant) anything of the game's ending seen
};
enum class Order { None, Next, End, EndLost, Safe };

class Exit {
public:
	void Start(int64_t ms, bool last_boss) {
		*this  = Exit {};
		m_on   = true;
		m_t0   = ms;
		m_last = last_boss;
	}
	void        Stop() { m_on = false; }
	bool        On() const { return m_on; }
	int64_t     Start() const { return m_t0; }
	int         Tries() const { return m_tries; }
	const char* Why() const { return m_why; }

	Order Step(const ExitIn& in) {
		if (!m_on) return Order::None;
		if (in.left) { // taken
			m_on = false;
			return Order::None;
		}
		const int64_t dt = in.ms - m_t0;
		if (in.souls != m_souls) m_souls = in.souls, m_souls_ms = in.ms;
		if (in.player_dead) {
			if (m_dead_ms < 0) m_dead_ms = in.ms;
		} else {
			m_dead_ms = -1;
		}
		if (m_ordered >= 0) { // given and not taken yet
			if (in.ms - m_ordered < kRetryMs) return Order::None;
			m_why = "la orden anterior no arranco";
			return Give(in);
		}
		if (in.ending) {
			m_why = "algo del final del juego a la vista: vuelta inmediata";
			return Give(in);
		}
		if (m_dead_ms >= 0) { // the player died after his kill: the death's own way back, never a travel with him dead
			if (in.ms - m_dead_ms < kDeadMs) return Order::None;
			m_why = "el jugador murio tras la victoria y su vuelta no salio";
			return Give(in);
		}
		if (m_last) { // (Allant) nothing of his to wait for: neither souls nor cinematics
			if (!in.cine && dt < kSeeMs) return Order::None;
			m_why = in.cine ? "cinematica tras el ultimo jefe: vuelta inmediata" : "ultimo jefe";
			return Give(in);
		}
		const bool steady = in.ms - m_souls_ms >= kSteadyMs;
		if (!((dt >= kSeeMs && steady) || dt >= kTopMs)) return Order::None;
		if (in.cine && dt < kCineMs) return Order::None;
		m_why = in.cine ? "cinematica sin acabar: tope" : steady ? "letrero y almas vistos" : "almas aun cambiando: tope 15 s";
		return Give(in);
	}

private:
	Order Give(const ExitIn& in) {
		m_ordered = in.ms;
		m_tries++;
		if (in.queued && !in.player_dead && !in.ending && !m_last && m_next < kNextMax) {
			m_next++;
			return Order::Next;
		}
		if (m_end >= kEndMax) return Order::Safe;
		m_end++;
		return in.player_dead ? Order::EndLost : Order::End;
	}
	bool        m_on = false, m_last = false;
	int64_t     m_t0 = 0, m_souls_ms = 0, m_dead_ms = -1, m_ordered = -1;
	int         m_souls = -2, m_tries = 0, m_next = 0, m_end = 0;
	const char* m_why = "";
};

} // namespace DsBossVictoria

#endif // EMULATOR_SRC_PORT_DS_BOSSRUSH_VICTORIA_H_
