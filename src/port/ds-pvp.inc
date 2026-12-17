// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (pvp1) F3 > "Sala PVP": the host against everybody, up to 6 players (the host + 5 red phantoms), in a scenario chosen
// at random by the server among the zones the host can reach. Server side, limits and Ghidra: ds-online-core.inc
// (SalaPvp). Nothing of the game is patched:
//  - the travel: the game's own archstone warp WarpNextStage FUN_00216300 on the game thread (BossRush::GameWarp, the
//    one Boss Rush uses) to the world's first archstone spot (global_event.lua gBPWarpSpots, mEventId 999);
//  - the reds: the duel's path (invisible red sign signType 1, touched by the host's emulator: FUN_003fa0c0);
//  - the deaths: HP chr+0x710 (the duel's "duelo_muerte");
//  - the prize: the game's AddItem 0x432be0 (DemonsSoulsInventory::GiveNow) and souls pgd+0x80 (Regalo, as the cup).
// The zones the host can reach: Boletaria (1-1) always; the other four worlds once the Phalanx is dead (flag 4096,
// BossRush::kBosses[0]: the Nexus opens the other archstones then).
// Included by ds-menu.cpp after ds-bossrush.inc. Logs [pvp].
namespace Cadena { void QueueBotDead(const std::string& name); void QueueSiteBroken(const char* why); void Start(); extern std::atomic<bool> g_active, g_travel; extern float g_fog; } // (cadena1) ds-cadena.inc
#include "local/pvp-bots.h" // (pvp-bots8) the bots' specs (maps, parts, entities, spots)
// (tendencia1) The port's modes (Bot aleatorio, Contrarreloj, Sala PVP) play inside the player's own save: a death in
// body form there moved the world / character tendency to black, and so the normal game changed (4-1: Satsuki la Negra,
// hidden by the lua unless IsSuccessQWC(30120) - black tendency of world area 3 - showed up). Now the tendency is kept
// at the mode's start and put back exactly when it ends (won, died, abandoned, back to the Nexus). KYTY_MODOS_TENDENCIA=0 off.
// Ghidra / disassembly (eboot 01.007.000): the tendency object = *(GDM+0x48), GDM = *(eboot+0x27e6948) (the getter
// FUN_00445c60, called by the save loader FUN_00027550 at 0x276af). Its setters (0x461840 area): character tendency
// "mov [rdi+0x10], rax" (BW float +0x10, LR float +0x14), world k "mov [rdi+rax*8+0x10], rcx" with k = byte [rdx+3]
// (the world area: 2 = Boletaria m02, 3 = Shrine m03; QWC 20300 / 30120); the deltas "vaddps / clamp, [rdi+rcx*8+0x48]";
// the copies of +0x18..+0x50 into +0x88.. and +0xc8.. (+0x114 the "kept" byte) and back. All of +0x10..+0x118 is floats
// and that byte: it is kept and put back whole (on the game thread), then read back to check.
// Not covered: closing the game DURING a mode (the snapshot lives in memory only). Boss Rush has its own whole restore.
namespace Tendencia {
constexpr uint64_t    kOff = 0x10, kLen = 0x108; // +0x10 .. +0x118
std::mutex            g_tm;
bool                  g_have = false, g_pending = false;
int                   g_users = 0;
uint8_t               g_snap[kLen] {};
uint32_t              g_last_map = 0;
std::chrono::steady_clock::time_point g_stable_since {};
bool On() {
	static const bool on = [] { const char* v = std::getenv("KYTY_MODOS_TENDENCIA"); return v == nullptr || v[0] != '0'; }();
	return on;
}
uint64_t Obj() {
	const uint64_t gdm = BossRush::Rd64(BossRush::kEb + 0x27e6948);
	return gdm ? BossRush::Rd64(gdm + 0x48) : 0;
}
std::string Text(const uint8_t* b) { // character BW/LR, then worlds m01..m05 (BW)
	float f[16] {};
	std::memcpy(f, b, sizeof(f));
	char t[256];
	std::snprintf(t, sizeof(t), "mundo1 %.1f, mundo2 %.1f, mundo3 %.1f, mundo4 %.1f, mundo5 %.1f (m01..m05, blanco/negro), personaje %.1f / %.1f", f[2], f[4],
	              f[6], f[8], f[10], f[0], f[1]);
	return t;
}
// A mode starts (any thread). A mode inside another keeps the first snapshot.
void Guardar(const char* modo) {
	if (!On()) return;
	std::lock_guard lock(g_tm);
	g_users++;
	g_pending = false;
	if (g_have) {
		std::printf("[tendencia] %s: se conserva la guardada al empezar el modo anterior\n", modo);
		std::fflush(stdout);
		return;
	}
	const uint64_t o = Obj();
	if (Invocar::g_net_state.load() != 0 || o == 0 || !Libs::LibKernel::Memory::NativeGuardedRead(g_snap, reinterpret_cast<const void*>(o + kOff), kLen)) {
		std::printf("[tendencia] %s: NO guardada (sin datos del juego o en sesion online)\n", modo);
		std::fflush(stdout);
		return;
	}
	g_have = true;
	std::printf("[tendencia] guardada (%s): %s\n", modo, Text(g_snap).c_str());
	std::fflush(stdout);
}
// A mode ends (any thread): put back by Tick once the player stands alive in his own world for 4 s.
void Devolver(const char* modo) {
	if (!On()) return;
	std::lock_guard lock(g_tm);
	if (g_users > 0) g_users--;
	if (g_users == 0 && g_have) {
		g_pending      = true;
		g_stable_since = std::chrono::steady_clock::now();
		std::printf("[tendencia] %s termina: se devuelve cuando estes vivo y quieto en tu mundo\n", modo);
		std::fflush(stdout);
	}
}
// Every frame (overlay thread).
void Tick() {
	if (!On()) return;
	std::lock_guard lock(g_tm);
	{ // (modos-aislados1) on each arrival at 4-1 (m03_01, MapUid 0x03010000): what decides Satsuki la Negra there
		static uint32_t seen = 0;
		static auto     since = std::chrono::steady_clock::now();
		const uint32_t  mp    = BossRush::MapUid();
		if (mp != seen) seen = mp, since = std::chrono::steady_clock::now();
		static uint32_t told = 0;
		if (mp == 0x03010000u && told != mp && std::chrono::steady_clock::now() - since > std::chrono::seconds(5)) {
			told = mp;
			const uint64_t o = Obj(), bits = BossRush::Rd64(RandoTrofeos::kFlagsPtr);
			float    w3 = 0, gl = 0;
			uint8_t  b = 0, applied = 0;
			const bool okw = o != 0 && Libs::LibKernel::Memory::NativeGuardedRead(&w3, reinterpret_cast<const void*>(o + 0x10 + 3 * 8), 4) &&
			                 Libs::LibKernel::Memory::NativeGuardedRead(&gl, reinterpret_cast<const void*>(o + 0x110), 4) &&
			                 Libs::LibKernel::Memory::NativeGuardedRead(&applied, reinterpret_cast<const void*>(o + 0x115), 1);
			const bool okf = bits >= 0x10000 && Libs::LibKernel::Memory::NativeGuardedRead(&b, reinterpret_cast<const void*>(bits + (711u >> 3u)), 1);
			std::printf("[modos-aislados] 4-1: tendencia del mundo 3 %s%.1f, servidor aplicado %d (tasa %.3f), bandera 711 %d; cadena %s, bots del modo %s, online %d\n",
			            okw ? "" : "(sin leer) ", w3, applied, gl, okf ? (b >> (711u & 7u)) & 1 : -1, Cadena::g_active.load() ? "ACTIVA" : "no",
			            PvpBots::g_run.load() ? "ACTIVOS" : "no", Invocar::g_net_state.load());
			std::fflush(stdout);
		}
		if (mp != 0x03010000u) told = 0;
	}
	if (!g_have) return;
	const auto     now = std::chrono::steady_clock::now();
	const uint32_t map = BossRush::MapUid();
	// back at the title (no map for 20 s): another character may be loaded next; the snapshot is dropped
	static auto zero_since = now;
	if (map != 0 && map != 0xFFFFFFFFu) zero_since = now;
	if (now - zero_since > std::chrono::seconds(20)) {
		g_have = false, g_pending = false, g_users = 0;
		std::printf("[tendencia] descartada: 20 s sin mapa (vuelta al titulo); no se toca nada\n");
		std::fflush(stdout);
		return;
	}
	if (!g_pending) return;
	const uint64_t man = BossRush::Rd64(BossRush::kEb + 0x27cf378), me = man ? BossRush::Rd64(man + 0x258) : 0;
	const bool     ok  = me != 0 && BossRush::Rd32s(me + 0x710) > 0 && map == g_last_map && map != 0 && Invocar::g_net_state.load() == 0;
	g_last_map         = map;
	if (!ok) {
		g_stable_since = now;
		return;
	}
	if (now - g_stable_since < std::chrono::seconds(4)) return;
	std::vector<uint8_t> snap(g_snap, g_snap + kLen);
	if (!Loader::DemonsSoulsInventory::Post([snap] {
		    const uint64_t o = Obj();
		    if (o == 0) {
			    std::printf("[tendencia] devuelta: FALLO (sin objeto de tendencia)\n");
			    std::fflush(stdout);
			    return;
		    }
		    uint8_t before[kLen] {}, after[kLen] {};
		    Libs::LibKernel::Memory::NativeGuardedRead(before, reinterpret_cast<const void*>(o + kOff), kLen);
		    std::memcpy(reinterpret_cast<void*>(o + kOff), snap.data(), kLen);
		    const bool same = Libs::LibKernel::Memory::NativeGuardedRead(after, reinterpret_cast<const void*>(o + kOff), kLen) &&
		                      std::memcmp(after, snap.data(), kLen) == 0;
		    std::printf("[tendencia] antes de devolver: %s\n", Text(before).c_str());
		    std::printf("[tendencia] devuelta: %s (%s)\n", Text(after).c_str(), same ? "comprobado" : "NO coincide");
		    std::fflush(stdout);
	    }))
		return; // the game thread cannot take it now: next frame
	g_have = false, g_pending = false;
}
} // namespace Tendencia

namespace Pvp {
namespace Inv = Loader::DemonsSoulsInventory;
using PS      = Port::Online::InvokeState::Pvp;

std::mutex                            m;
PS                                    g_st;                 // the last state from the server
std::chrono::steady_clock::time_point g_st_at {};           // when it came (the clock runs between answers)
bool                                  g_traveling = false;  // host: the warp to the scenario runs
std::string                           g_travel_for;         // host: the sala already taken to its scenario (zone name)
int                                   g_last_kills = 0;     // for the prize's glow
std::chrono::steady_clock::time_point g_kill_at {};
std::chrono::steady_clock::time_point g_hud_at {};          // when the round's HUD appeared
bool                                  g_hud_on = false;
std::deque<PS>                        g_results;            // rounds ended, shown one after the other
std::chrono::steady_clock::time_point g_res_at {};
bool                                  g_res_on = false;
// (pvp2) The prize of a winner, by the round's kills (the tier) and its best streak (kills in a row without dying: the
// quantity of the grass x2 each, at most x16, from the server). Ids from the game's own item table (ds-regalos-tabla.inc,
// read from gameparam.parambnd): stones of the normal path, pure stones (tier 4 'G' 2003..2050) and weapons the
// player does NOT have (Inv::HeldNow: inventory + storage box, any upgrade of it), of the gifts' tiers 2 (common), 3
// (rare) and 4 (rare unique: no demon-soul weapons, the table leaves those out). No arrows, catalysts, talismans or
// shields (an "arma").
struct Premio {
	int stone, stone_qty; // 0 none; -1 a random pure stone
	int weapon_tier;      // 0 none
};
constexpr Premio kPremios[6] = {
    {0, 0, 0},       // 0 kills (the host standing): only souls and grass
    {2000, 2, 0},    // 1: Shard of Hardstone x2
    {2001, 2, 0},    // 2: Large Hardstone Shard x2
    {2002, 2, 2},    // 3: Chunk of Hardstone x2 + a common weapon not owned
    {-1, 1, 3},      // 4: a pure stone + a rare weapon not owned
    {-1, 2, 4},      // 5 (all five reds): two pure stones + a rare unique weapon not owned
};
struct Owed {
	char kind; // 'G' goods, 'W' a weapon to pick (id = its tier), 'S' souls (only a card)
	int  id, qty, rarity; // rarity 0 common, 1 rare, 2 legendary (the card's border)
};
std::vector<Owed>                     g_items_owed;         // prize items not given yet
bool                                  g_item_busy = false;
std::chrono::steady_clock::time_point g_item_retry {};
constexpr float                       kResLen = 11.0f;      // the final screen, seconds
// (pvp-bots7) The bot in the sala (local/pvp-bots.h: KYTY_PVP_BOTS=1, 1-1's black phantom, entity 231).
bool BotsAvailable() { return PvpBots::Available(); } // (pvp-bots14) on by default; KYTY_PVP_BOTS=0 off
std::atomic<bool>                     g_bots_on {false};      // the tab's "Bots: Sí / No" (only meaningful with KYTY_PVP_BOTS=1)
std::atomic<bool>                     g_bot_ready {false};   // placed, activated and its HP set (the bar may show)
std::atomic<int64_t>                  g_bot_ready_ms {0};
std::atomic<int>                      g_bot_max {0};         // the HP given to it (a player's)
std::atomic<bool>                     g_bot_kill {false};    // its death, to send (op "pvp_bot_baja")
std::atomic<bool>                     g_bot_round {false};   // a round with the bot runs (host)
// (pvp-bots8) The bot of the map the player is in (local/pvp-bots.h kSpecs), or null.
const PvpBots::Spec* BotSpec() {
	const uint32_t uid = BossRush::MapUid();
	return PvpBots::SpecFor(static_cast<int>(uid >> 24u), static_cast<int>((uid >> 16u) & 0xffu));
}
int BotEnt() { const auto* s = BotSpec(); return s ? s->ent : -1; }
int64_t NowMs() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
// The bot on / off with the game's own functions by its entity (Ghidra: the script table FUN_002455c0, each function
// stored in its descriptor before the registering CALL): SetDisable 0x219240 -> FUN_00202070, SetDisableBackread_forEvent
// 0x21bb90 -> FUN_00207870, SetDrawEnable 0x216080 -> FUN_001f8b60, SetColiEnable 0x216100 -> FUN_001f9490, EnableLogic
// 0x216bf0 -> FUN_001fa530; man = *(0x27b27a0). On: also its HP made a player's: the local player's max HP
// (chr+0x718) +-10 %, written to the bot's chr +0x718 (max) and +0x710 (current). Game thread.
void BotSet(bool on) {
	const int ent = BotEnt();
	if (ent < 0) return;
	Loader::DemonsSoulsInventory::Post([on, ent] {
		using F = uint64_t(KYTY_SYSV_ABI*)(uint64_t man, int id, int b);
		constexpr uint64_t E   = BossRush::kEb;
		const uint64_t     man = BossRush::Rd64(E + 0x27b27a0);
		if (man == 0) return;
		const struct {
			uint64_t    fn;
			int         b;
			const char* name;
		} calls[] = {{0x202070, on ? 0 : 1, "SetDisable"}, {0x207870, on ? 0 : 1, "SetDisableBackread_forEvent"}, {0x1f8b60, on ? 1 : 0, "SetDrawEnable"},
		             {0x1f9490, on ? 1 : 0, "SetColiEnable"}, {0x1fa530, on ? 1 : 0, "EnableLogic"}};
		for (const auto& cl: calls) reinterpret_cast<F>(E + cl.fn)(man, ent, cl.b);
		const uint64_t c = BossRush::ChrByEntity(ent), cm = BossRush::Rd64(BossRush::Rd64(E + 0x27cf378) + 0x258);
		(void)cm; // (pvp-bots9) its own HP kept (the user: "la vida déjala como estaba")
		std::printf("[pvp-bot] bot %s (SetDisable / Backread / Draw / Coli / Logic): chr %s, vida %d/%d\n", on ? "ACTIVADO" : "RETIRADO", c ? "presente" : "NO",
		            c ? BossRush::Rd32s(c + 0x710) : -1, c ? BossRush::Rd32s(c + 0x718) : -1);
		std::fflush(stdout);
		if (on && c != 0) g_bot_ready = true, g_bot_ready_ms = NowMs();
		if (!on) g_bot_ready = false;
	});
}
// (pvp-sitio2) Only the bot's AI on / off: the game's EnableLogic FUN_001fa530(man, entity, on) (script table, as
// BotSet). Off: drawn, with collision, standing, but no thinking (no attack) - the entrance hold.
std::atomic<bool> g_bot_hold {false};
void BotLogic(bool on) {
	const int ent = BotEnt();
	if (ent < 0) return;
	Loader::DemonsSoulsInventory::Post([on, ent] {
		using F = uint64_t(KYTY_SYSV_ABI*)(uint64_t man, int id, int b);
		const uint64_t man = BossRush::Rd64(BossRush::kEb + 0x27b27a0);
		if (man != 0) reinterpret_cast<F>(BossRush::kEb + 0x1fa530)(man, ent, on ? 1 : 0);
	});
}
// (pvp2) The cards: one per prize given, 3.2 s each, in a queue.
struct Card {
	std::string name;
	int         qty;
	char        kind;
	int         rarity;
};
std::deque<Card>                      g_cards;
std::chrono::steady_clock::time_point g_card_at {};
bool                                  g_card_on = false;
int                                   g_last_streak = 0;
std::chrono::steady_clock::time_point g_streak_at {};
constexpr float                       kCardLen = 3.2f;

// The zones the host can reach, as the server's mask (bit i = ds-online-core.inc kZonasPvp[i]).
int ZoneMask() {
	std::vector<uint8_t> f;
	const bool           phalanx = BossRush::ReadFlags(&f) && BossRush::Bit(f, BossRush::kBosses[0].flag) == 1;
	return phalanx ? 31 : 1;
}

// The list's rows in the "Sala PVP" tab (Invocar::g_m held by the caller; m taken here).
size_t RowCount() {
	std::lock_guard lock(m);
	return 2 + (g_st.mine ? 0 : g_st.rooms.size()); // (cadena2) row 1: "Bot aleatorio"
}
std::string RowText(size_t i) {
	std::lock_guard lock(m);
	if (i == 0) {
		if (!g_st.known) return I18n::T("Sala PVP: el servidor no la tiene todavía (actualízalo)");
		if (!g_st.mine) return I18n::T("Crear sala PVP (escenario al azar)");
		if (g_st.i_host) {
			if (!g_st.open) return std::string(I18n::T("Viajando al escenario: ")) + g_st.zone + "...";
			return std::string(I18n::T("Cerrar mi sala")) + " · " + g_st.zone + " · " + std::to_string(g_st.total) + "/" + std::to_string(g_st.max);
		}
		return std::string(I18n::T("Estás en la sala de ")) + g_st.host + " · " + g_st.zone;
	}
	if (i == 1) // (cadena2) the random bot (a chain of them)
		return !BotsAvailable() ? std::string(I18n::T("Bot aleatorio: desactivado"))
		                        : std::string(I18n::T(Cadena::g_active.load() ? "Bot aleatorio: en marcha (F6 abandona)" : "Bot aleatorio (premios crecientes)"));
	if (i - 2 >= g_st.rooms.size()) return "";
	const auto& r = g_st.rooms[i - 2];
	return std::string(I18n::T("Sala de ")) + r.host + " · " + r.zone + " · " + std::to_string(r.players) + "/" + std::to_string(r.max) + " · " +
	       I18n::T(r.running ? "en curso" : "abierta");
}
bool RowFull(size_t i) {
	std::lock_guard lock(m);
	return i >= 2 && i - 2 < g_st.rooms.size() && g_st.rooms[i - 2].players >= g_st.rooms[i - 2].max;
}
// Enter on a row (Invocar::g_m held: Invocar::Queue).
void Choose(size_t i) {
	PS st;
	{
		std::lock_guard lock(m);
		st = g_st;
	}
	if (i == 1) { // (cadena2) the random bot: from anywhere, with or without the server
		if (!BotsAvailable() || Cadena::g_active.load()) return;
		if (Invocar::g_net_state.load() != 0) {
			Invocar::g_error = I18n::T("Bot aleatorio: no se puede en una sesion online (vuelve a tu mundo o despide a los invitados)");
			return;
		}
		Invocar::g_panel = false;
		Cadena::Start();
		return;
	}
	if (!st.known) return;
	if (i == 0) {
		if (!st.mine) {
			if (Invocar::g_net_state.load() != 0) {
				Invocar::g_error = I18n::T("Para crear una sala PVP no puedes estar en una sesión (vuelve a tu mundo o despide a los invitados)");
				return;
			}
			const int mask = BotsAvailable() && g_bots_on.load() ? 1 : ZoneMask(); // (pvp-bots7) with the bot: Boletaria 1-1 (where it is)
			Invocar::Queue("pvp_crear", std::to_string(mask), false);
			std::printf("[pvp] crear sala (zonas posibles: mascara %d)\n", mask);
		} else if (st.i_host) {
			Invocar::Queue("pvp_cerrar", "", false);
			std::printf("[pvp] cerrar mi sala\n");
		}
	} else if (i - 2 < st.rooms.size() && !st.mine) {
		if (Invocar::g_net_state.load() != 0) {
			Invocar::g_error = I18n::T("Para entrar en una sala PVP no puedes estar en una sesión");
			return;
		}
		Invocar::Queue("pvp_entrar", st.rooms[i - 2].host, false);
		Invocar::g_panel = false;
		std::printf("[pvp] pedir entrar en la sala de %s\n", st.rooms[i - 2].host.c_str());
	}
	std::fflush(stdout);
}

// (pvp-sitio2) Log: the bot "far away" / "lost" / "not there". Cause (code reading): the bot's spot was a fixed point
// stored per site (s.bot), applied only when the bot was > 10 m from it and at most 3 times; if the player's own warp
// went elsewhere (refused while a game warp was pending, or the floor moved him) the bot was put at the stored spot,
// far from where the player really is, and once its AI walked away (back toward its MSB home, the archstone spot) it was
// never brought back. Now: the spot is computed from the player's REAL position (PvpBots::NearSpot, 4.5 m), the game's
// Warp_forEvent 0x38ad10 on the bot's ChrCtrl, BotSet (activated), and 2 s later the real distance and height are
// checked: 3..6.5 m and |dy| < 1.5 m = on the player's floor (the game's physics put it there: same floor, so the
// same navigation area within 4.5 m); else the next of 9 directions; all 9 bad -> another site of the list (own
// thread). While fighting: > 14 m from the player for 8 s = "te ha perdido": placed again (up to 6 per combat).
void SitioAbierto();
void PlaceNear(uint64_t c, const std::string& name, const PvpBots::Spec* spec, int hp) {
	using clk = std::chrono::steady_clock;
	static uint64_t   cur_c = 0;
	static int        gen = -1, k = 0, replaced = 0, state = 0; // state 0: to place, 1: checking, 2: placed
	static clk::time_point at {}, far_since {};
	static float      want[3] {};
	static bool       lost = false, moving_site = false;
	const int         g = PvpBots::g_open_gen.load();
	static int        moves = 0; // site changes for this bot (at most 3)
	if (c != cur_c) moves = 0;
	if (c != cur_c || g != gen) cur_c = c, gen = g, k = 0, replaced = 0, state = 0, lost = false, at = clk::now();
	if (moving_site) return;
	const uint64_t ctrl = BossRush::Rd64(c + 0x38), body = ctrl ? BossRush::Rd64(ctrl + 0x20) : 0;
	float          pos[3] {}, me[3] {}, myaw = 0;
	if (body == 0 || !BossRush::Gr(body + 0x20, pos, 12) || !Loader::DemonsSoulsWarp::PlayerPlace(me, &myaw)) return;
	const float dist = std::sqrt((pos[0] - me[0]) * (pos[0] - me[0]) + (pos[2] - me[2]) * (pos[2] - me[2])), dy = pos[1] - me[1];
	const int   osi  = PvpBots::g_open_site.load();
	const PvpBots::OpenSite* os = osi >= 0 && osi < PvpBots::kOpenSiteCount && std::strcmp(PvpBots::kOpenSites[osi].map, spec->map) == 0 ? &PvpBots::kOpenSites[osi] : nullptr;
	if (state == 0) {
		if (clk::now() - at < std::chrono::milliseconds(800)) return; // the player settled after his warp / the load
		uint8_t pend = 1;
		if (ctrl == 0 || !BossRush::Gr(ctrl + 0xfc, &pend, 1) || pend != 0) return; // a game warp pending on the bot
		if (k >= PvpBots::kNearDirs) {
			if (moves >= 3 || os == nullptr) { // no (more) list sites: keep the last direction, logged
				std::printf("[pvp-sitio] %s: ningun punto valido a 4.5 m de ti (9 direcciones), se queda a %.1f m\n", name.c_str(), dist);
				std::fflush(stdout);
				state = 2;
				return;
			}
			std::printf("[pvp-sitio] %s: ningun punto valido a 4.5 m de ti en el sitio %d (9 direcciones): otro sitio de la lista\n", name.c_str(), osi);
			std::fflush(stdout);
			moving_site = true;
			moves++;
			std::thread([] { SitioAbierto(); moving_site = false; }).detach();
			return;
		}
		// the player's facing: forward = minus the ChrCtrl Z column (BossRush::BodyYaw is +pi), so his yaw toward is myaw + pi
		const float fy = myaw + 3.14159265f;
		PvpBots::NearSpot(me, fy, os, k, want);
		const float face = std::atan2(me[0] - want[0], me[2] - want[2]); // the bot faces the player
		Inv::Post([ctrl, face, wx = want[0], wy = want[1], wz = want[2]] {
			const float sp[3] = {wx, wy, wz};
			BossRush::WarpForEvent(ctrl, sp, BossRush::BodyYaw(face));
		});
		BotSet(true);
		BotLogic(false); // (posted after BotSet: the game thread runs them in order) quiet until the entrance ends
		g_bot_hold = true;
		state = 1, at = clk::now();
		std::printf("[pvp-sitio] %s: aparece a 4.5 m de ti (direccion %d/9) en %.1f %.1f %.1f, tu en %.1f %.1f %.1f\n", name.c_str(), k + 1, want[0], want[1], want[2], me[0], me[1],
		            me[2]);
		std::fflush(stdout);
		return;
	}
	if (state == 1) {
		static bool said0 = false;
		const auto  el    = clk::now() - at;
		if (el >= std::chrono::milliseconds(300) && !said0) {
			said0 = true;
			std::printf("[pvp-sitio] %s: al aparecer, distancia real %.1f m (dy %.1f)\n", name.c_str(), dist, dy);
			std::fflush(stdout);
		}
		if (el < std::chrono::seconds(2)) return;
		said0 = false;
		const bool good = dist >= 3.0f && dist <= 6.5f && std::fabs(dy) < 1.5f;
		std::printf("[pvp-sitio] %s: 2 s despues, distancia real %.1f m, dy %.1f: %s\n", name.c_str(), dist, dy, good ? "VALIDO (aparecio)" : "NO valido, otra direccion");
		std::fflush(stdout);
		if (good) state = 2, lost = false, at = clk::now();
		else k++, state = 0, at = clk::now() - std::chrono::seconds(1);
		return;
	}
	if (g_bot_hold.load()) { // the entrance: the chain's fog gone (or none: the sala), then 2 s more, then its AI
		static clk::time_point clear {};
		static bool            was_clear = false;
		const bool             fog = Cadena::g_travel.load() || Cadena::g_fog > 0.001f;
		if (fog || !was_clear) {
			was_clear = !fog;
			clear     = clk::now();
			return;
		}
		if (clk::now() - clear < std::chrono::seconds(2)) return;
		was_clear = false;
		g_bot_hold = false;
		BotLogic(true);
		std::printf("[pvp-sitio] %s: entrada terminada (niebla fuera + 2 s): IA ACTIVADA a %.1f m de ti\n", name.c_str(), dist);
		std::fflush(stdout);
		return;
	}
	if (hp <= 0) return;
	if (dist > 14.0f || std::fabs(dy) > 4.0f) {
		if (!lost) lost = true, far_since = clk::now();
		else if (clk::now() - far_since > std::chrono::seconds(8)) {
			lost = false;
			if (replaced < 6) {
				replaced++;
				std::printf("[pvp-sitio] %s te ha perdido (%.1f m, dy %.1f, mas de 8 s): se coloca otra vez a 4.5 m (%d/6)\n", name.c_str(), dist, dy, replaced);
				k = 0, state = 0, at = clk::now() - std::chrono::seconds(1);
			} else
				std::printf("[pvp-sitio] %s te ha perdido (%.1f m) y ya se recoloco 6 veces\n", name.c_str(), dist);
			std::fflush(stdout);
		}
	} else
		lost = false;
}

// (pvp-sitio1) After the archstone warp (map loaded): the player moved to an open site of this map at random (local/
// pvp-bots.h kOpenSites, from the MSBs) and the bot 4.5 m from him, both facing each other. Own thread (waits).
// Ghidra 01.007.000: the map scripts' Warp(entity, point) FUN_00216190 -> FUN_001f9a80 takes the LOCAL PLAYER (entity
// 10000) as *(ChrInsMan *(0x27cf378) + 600) - BossRush::PlayerChr's +0x258 - and calls ChrCtrl::Warp_forEvent
// FUN_0038ad10(*(chr+0x38), pos, ang, 0, keep) then sets chr +0x57e |= 4; the same two steps here, on the game thread,
// only when no warp of the game's own is pending (ctrl +0xfc). The body moves next frame by the game's ChrCtrl update
// (FUN_00385000 -> FUN_000e3ab0(body, +0x100)): its physics / floor are the game's. The follow camera turned to the bot
// (BossRush::FaceWrite, the game's own movw at 0x7963a0). KYTY_PVP_SITIO_ABIERTO=0: nothing (the old spots).
void SitioAbierto() {
	using namespace std::chrono_literals;
	PvpBots::g_open_site = -1;
	const PvpBots::Spec* spec = BotSpec();
	if (!PvpBots::SitioAbiertoOn() || spec == nullptr) return;
	const uint64_t seed = PvpBots::Reseed(); // (pvp-sitio2) logged with the site
	const int      i    = PvpBots::PickOpenSite(spec->map);
	std::printf("[pvp-sitio] semilla %016llx: sitio %d de %s\n", static_cast<unsigned long long>(seed), i, spec->map);
	if (i < 0) {
		std::printf("[pvp-sitio] %s (%s): sin sitio abierto en los datos, el bot junto a la llegada (como antes)\n", spec->world, spec->map);
		std::fflush(stdout);
		return;
	}
	const auto& s = PvpBots::kOpenSites[i];
	float       me[3] {}, yaw = 0;
	for (int t = 0; t < 100 && !Loader::DemonsSoulsWarp::PlayerPlace(me, &yaw); t++) std::this_thread::sleep_for(100ms);
	const float face = std::atan2(s.bot[0] - s.player[0], s.bot[2] - s.player[2]); // the player faces the bot
	auto        done = std::make_shared<std::atomic<int>>(0);
	for (int t = 0; t < 20 && done->load() != 1; t++) {
		done->store(0);
		Inv::Post([done, face, px = s.player[0], py = s.player[1] + 0.2f, pz = s.player[2]] {
			const uint64_t chr = BossRush::PlayerChr(), ctrl = chr ? BossRush::Rd64(chr + 0x38) : 0;
			uint8_t        pending = 1;
			if (ctrl == 0 || !BossRush::Gr(ctrl + 0xfc, &pending, 1) || pending != 0) return done->store(2);
			const float p[3] = {px, py, pz};
			if (!BossRush::WarpForEvent(ctrl, p, BossRush::BodyYaw(face))) return done->store(3);
			*reinterpret_cast<volatile uint8_t*>(chr + 0x57e) |= 4u; // (as FUN_001f9a80)
			BossRush::FaceOut fo;
			BossRush::FaceWrite(face, false, &fo);
			done->store(1);
		});
		for (int w = 0; w < 30 && done->load() == 0; w++) std::this_thread::sleep_for(100ms);
		if (done->load() == 3) break;
		if (done->load() != 1) std::this_thread::sleep_for(500ms);
	}
	if (done->load() != 1) {
		std::printf("[pvp-sitio] %s: no se pudo mover al jugador (%s), el bot junto a la llegada (como antes)\n", spec->world,
		            done->load() == 3 ? "Warp_forEvent 0x38ad10 con bytes distintos" : "warp del juego pendiente / sin personaje");
		std::fflush(stdout);
		return;
	}
	PvpBots::g_open_site = i;
	PvpBots::g_open_gen.fetch_add(1); // (pvp-sitio2) PlaceNear puts the bot 4.5 m from where the player really is
	std::this_thread::sleep_for(1500ms);
	float now[3] {};
	const bool  ok = Loader::DemonsSoulsWarp::PlayerPlace(now, &yaw);
	const float dx = s.bot[0] - s.player[0], dz = s.bot[2] - s.player[2];
	const float moved = ok ? std::sqrt((now[0] - s.player[0]) * (now[0] - s.player[0]) + (now[2] - s.player[2]) * (now[2] - s.player[2])) : -1.0f;
	std::printf("[pvp-sitio] %s: sitio abierto %d (%s, parte %s): jugador de %.1f %.1f %.1f a %.1f %.1f %.1f (ahora %.1f %.1f %.1f, a %.1f m del sitio), bot a %.1f %.1f %.1f, "
	            "distancia %.1f m, mirandose\n",
	            spec->world, i, s.map, s.part, me[0], me[1], me[2], s.player[0], s.player[1], s.player[2], now[0], now[1], now[2], moved, s.bot[0], s.bot[1], s.bot[2],
	            std::sqrt(dx * dx + dz * dz));
	std::fflush(stdout);
}

// Host: the travel to the scenario, then the sala opens (or closes if the travel failed). Own thread.
void Travel(int area, int sect, int spawn, std::string zone) {
	using namespace std::chrono_literals;
	std::printf("[pvp] viaje al escenario %s: WarpNextStage(%d,%d,0,0,%d) del juego\n", zone.c_str(), area, sect, spawn);
	std::fflush(stdout);
	PvpBots::g_target = -1; // (pvp-bots11) the sala's bot: the map's first spot (1-1), not a chain's
	bool ok = Inv::Ready() && BossRush::GameWarp(area, sect, spawn) && BossRush::WaitLoad();
	if (ok) std::this_thread::sleep_for(3s); // standing there (as Boss Rush after a load)
	ok = ok && (BossRush::MapUid() >> 24u) == static_cast<uint32_t>(area);
	if (ok && BotsAvailable() && g_bots_on.load()) SitioAbierto(); // (pvp-sitio1) the sala with the bot
	std::printf("[pvp] viaje al escenario %s: %s (mapa 0x%08x)\n", zone.c_str(), ok ? "hecho, la sala se abre" : "FALLO, la sala se cierra", BossRush::MapUid());
	std::fflush(stdout);
	{
		std::lock_guard lock(Invocar::g_m);
		Invocar::Queue("pvp_abrir", ok ? "1" : "0", false);
	}
	std::lock_guard lock(m);
	g_traveling = false;
}

// The prize items on the game thread (retried while the game cannot take them). m held.
// Game thread: a weapon of the tier the player has not got (inventory, storage, any upgrade). 0: none left.
int PickWeapon(int tier) {
	std::vector<int> ids;
	for (const auto& g: kGifts)
		if (g.tier == tier && g.kind == 'W' && g.unique && g.id < 150000 && !(g.id >= 90000 && g.id < 100000) && Inv::HeldNow(Inv::Kind::Weapon, g.id, true) == 0)
			ids.push_back(g.id);
	if (ids.empty() && tier > 2) return PickWeapon(tier - 1); // all of them owned: one of the tier below
	if (ids.empty()) return 0;
	auto& rng = PvpBots::Rng(); // (pvp-sitio2) MinGW random_device alone is deterministic
	return ids[std::uniform_int_distribution<size_t>(0, ids.size() - 1)(rng)];
}
void GiveItems() {
	const auto now = std::chrono::steady_clock::now();
	if (g_items_owed.empty() || g_item_busy || now < g_item_retry || !Inv::Ready()) return;
	const Owed o = g_items_owed.front();
	g_item_busy  = Inv::Post([o] {
        Owed        it = o;
        std::string name;
        bool        ok = true;
        if (it.kind == 'W') {
	        it.id = PickWeapon(o.id);
	        ok    = it.id != 0 && Inv::GiveNow(Inv::Kind::Weapon, it.id, 1);
	        if (it.id == 0) std::printf("[pvp] premio: ya tienes todas las armas de ese nivel, sin arma\n");
        } else if (it.kind == 'G') {
	        ok = Inv::GiveNow(Inv::Kind::Goods, it.id, it.qty);
        }
        if (ok && it.kind != 'S' && !Inv::NameNow(it.kind == 'W' ? Inv::Kind::Weapon : Inv::Kind::Goods, it.id, &name)) name = "#" + std::to_string(it.id);
        if (it.kind == 'S') name = I18n::T("Almas");
        std::printf("[pvp] premio: %c %d x%d %s\n", it.kind, it.id, it.qty, ok ? "dado" : "rechazado por el juego, se reintenta");
        std::fflush(stdout);
        std::lock_guard lock(m);
        g_item_busy = false;
        if (ok || (it.kind == 'W' && it.id == 0)) {
	        if (!g_items_owed.empty()) g_items_owed.erase(g_items_owed.begin());
	        if (ok) g_cards.push_back({name, it.qty, it.kind == 'S' ? 'S' : it.kind == 'W' ? 'W' : 'G', it.rarity});
        } else {
	        g_item_retry = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        }
    });
}
// The whole prize of a winner (m held).
void OwePrize(int kills, int souls, int grass, int grass_qty) {
	const Premio& p = kPremios[std::clamp(kills, 0, 5)];
	if (souls > 0) g_items_owed.push_back({'S', 0, souls, 0});
	if (grass > 0 && grass_qty > 0) g_items_owed.push_back({'G', grass, grass_qty, grass_qty >= 8 ? 1 : 0});
	if (p.stone != 0) {
		int id = p.stone;
		if (id < 0) { // a pure stone, at random
			std::vector<int> pure;
			for (const auto& g: kGifts)
				if (g.tier == 4 && g.kind == 'G' && g.id >= 2003 && g.id <= 2050) pure.push_back(g.id);
			auto& rng = PvpBots::Rng(); // (pvp-sitio2) MinGW random_device alone is deterministic
			id = pure.empty() ? 2003 : pure[std::uniform_int_distribution<size_t>(0, pure.size() - 1)(rng)];
		}
		g_items_owed.push_back({'G', id, p.stone_qty, p.stone < 0 ? 2 : 1});
	}
	if (p.weapon_tier > 0) g_items_owed.push_back({'W', p.weapon_tier, 1, p.weapon_tier >= 4 ? 2 : p.weapon_tier == 3 ? 2 : 1});
}

// The Invocar worker, after each answer (Invocar::g_m held). me: my account name.
void OnState(const PS& in, const std::string& me) {
	std::unique_lock lock(m);
	const bool had = g_st.mine;
	PS         st  = in;
	PS         res;
	if (st.result) {
		res          = st;
		st.result    = false;
		st.ranking.clear();
	}
	if (!st.known) st.known = g_st.known; // an answer of an error: keep what was known
	g_st    = st;
	g_st_at = std::chrono::steady_clock::now();
	if (!had && st.mine) Tendencia::Guardar("Sala PVP"); // (tendencia1)
	if (had && !st.mine) Tendencia::Devolver("Sala PVP");
	if (!had && st.mine) std::printf("[pvp] en la sala de %s (%s)%s\n", st.host.c_str(), st.zone.c_str(), st.i_host ? ", soy el anfitrion" : "");
	if (st.mine && st.kills > g_last_kills) {
		g_kill_at = g_st_at;
		std::printf("[pvp] baja: llevas %d (premio x%d)\n", st.kills, st.qty);
	}
	g_last_kills = st.mine ? st.kills : 0;
	if (st.mine && st.streak > g_last_streak) g_streak_at = g_st_at; // (pvp2) the streak's glow
	g_last_streak = st.mine ? st.streak : 0;
	// host: the travel to the scenario (once per sala), the reds to bring
	if (st.mine && st.i_host && !st.open && !g_traveling && g_travel_for != st.zone + "|" + st.host) {
		g_travel_for = st.zone + "|" + st.host;
		g_traveling  = true;
		std::thread(Travel, st.area, st.sect, st.spawn, st.zone).detach();
	}
	if (!st.mine) g_travel_for.clear();
	// (pvp-bots7) host with the bot: on when the sala opens (it waits in 1-1 for the round), its death a kill, off at the end
	const bool bot_round = PvpBots::On() && g_bots_on.load() && st.mine && st.i_host && st.open;
	if (bot_round && !g_bot_round) BotSet(true), std::printf("[pvp-bot] la sala empieza: bot activado\n");
	if (!bot_round && g_bot_round) BotSet(false), std::printf("[pvp-bot] la sala acaba: bot retirado\n");
	g_bot_round = bot_round;
	if (g_bot_kill.exchange(false) && bot_round) {
		Invocar::Queue("pvp_bot_baja", "", false);
		std::printf("[pvp-bot] su muerte cuenta como baja tuya (racha y premios)\n");
	}
	for (const auto& acc: st.bring) {
		Invocar::g_to_summon.emplace_back(acc, std::chrono::steady_clock::now() + std::chrono::seconds(90));
		Invocar::g_need_spot = true;
		Invocar::g_in_duel   = true; // my death counts (op "duelo_muerte")
		std::printf("[pvp] esperando la senal roja de %s para traerlo a la sala\n", acc.c_str());
	}
	if (res.result) {
		bool host_me = false;
		for (const auto& r: res.ranking) {
			std::printf("[pvp] resultado (%s, %s): %s %d bajas%s\n", res.res_zone.c_str(), res.res_why.c_str(), r.name.c_str(), r.kills,
			            r.winner ? " GANA" : "");
			if (r.name == me && r.winner) {
				OwePrize(r.kills, r.souls, r.item_id, r.qty); // (pvp2) grass, stones, weapon and a card for each
				if (r.souls > 0) {
					std::lock_guard rl(Regalo::g_m);
					Regalo::g_souls_owed += r.souls;
					Regalo::TryNow();
				}
			}
			host_me = host_me || (r.name == me && r.host);
		}
		if (!res.ranking.empty()) g_results.push_back(res);
		if (host_me && Invocar::g_net_state.load() == 3) { // the round is over: the reds go home (the game's own way)
			Invocar::g_leave = true;
			std::printf("[pvp] ronda terminada: se despide a los fantasmas rojos\n");
		}
	}
	GiveItems();
	std::fflush(stdout);
}

bool Showing() {
	std::lock_guard lock(m);
	const bool bots = PvpBots::On(); // (pvp-bots14) its bar: only during a Bot aleatorio run
	return (g_st.mine && (g_st.running || g_st.i_host)) || !g_results.empty() || g_hud_on || !g_cards.empty() || g_card_on || (bots && BotEnt() >= 0 && BossRush::ChrByEntity(BotEnt()) != 0);
}

// A number with a soft glow (the prize when it grows).
void Glow(ImDrawList* dl, ImFont* f, float size, ImVec2 at, const std::string& t, float k, float a) {
	if (k > 0.01f)
		for (int d = 0; d < 8; d++) {
			const float an = static_cast<float>(d) * 0.785398f, r = size * 0.12f * (1.0f + k);
			dl->AddText(f, size, {at.x + std::cos(an) * r, at.y + std::sin(an) * r}, DsStyle::C(SoulsUi::kGoldLight, a * 0.18f * k), t.c_str());
		}
	SoulsUi::Ink(dl, f, size, at, DsStyle::C(k > 0.01f ? SoulsUi::kGoldLight : DsStyle::kBone, a), t);
}

// The round's counter (top centre) and the final screen.
void Draw(float width, float height) {
	std::lock_guard lock(m);
	const auto  now  = std::chrono::steady_clock::now();
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	const float tm   = static_cast<float>(Anim::Now());
	auto*       dl   = ImGui::GetForegroundDrawList();
	ImFont*     f    = SoulsUi::Text();
	// ---- (pvp2) the prize cards, one after another (right side, centred in height)
	if (!g_card_on && !g_cards.empty()) g_card_on = true, g_card_at = now;
	if (g_card_on) {
		const float ct = std::chrono::duration<float>(now - g_card_at).count();
		if (ct > kCardLen) {
			g_card_on = false;
			g_cards.pop_front();
		} else {
			const Card&        c    = g_cards.front();
			const DsStyle::Rgb rim  = c.rarity >= 2 ? DsStyle::Rgb {255, 196, 92} : c.rarity == 1 ? DsStyle::Rgb {150, 180, 255} : DsStyle::kBoneDim;
			const float        a    = SoulsUi::Smooth(0.0f, 0.35f, ct) * (1.0f - SoulsUi::Smooth(kCardLen - 0.5f, kCardLen, ct));
			const float        flip = SoulsUi::Ease(ct / 0.6f); // it turns in: its width opens like a card turned over
			const float        cw = std::round(300 * unit), ch = std::round(400 * unit);
			const float        cx = std::round(width - 60 * unit - cw * 0.5f), cy = std::round(height * 0.5f);
			const float        hw = std::max(2.0f, cw * 0.5f * flip);
			const ImVec2       c0 {cx - hw, cy - ch * 0.5f}, c1 {cx + hw, cy + ch * 0.5f};
			const float        shine = std::exp(-std::max(0.0f, ct - 0.5f) * 2.5f);
			for (int k = 4; k >= 1; k--) dl->AddRectFilled({c0.x - k * 5 * unit, c0.y - k * 5 * unit}, {c1.x + k * 5 * unit, c1.y + k * 5 * unit}, DsStyle::C(rim, a * 0.04f * (1.0f + shine)), 10 * unit);
			dl->AddRectFilledMultiColor(c0, c1, DsStyle::C({28, 28, 34}, a * 0.95f), DsStyle::C({28, 28, 34}, a * 0.95f), DsStyle::C(DsStyle::kInk, a * 0.97f), DsStyle::C(DsStyle::kInk, a * 0.97f));
			dl->AddRect(c0, c1, DsStyle::C(rim, a), 0, 0, std::max(1.0f, 2 * unit));
			dl->AddRect({c0.x + 7 * unit, c0.y + 7 * unit}, {c1.x - 7 * unit, c1.y - 7 * unit}, DsStyle::C(DsStyle::kGold, a * 0.45f), 0, 0, std::max(1.0f, unit));
			for (int q = 0; q < 4; q++) DsStyle::Rhombus(dl, {q & 1 ? c1.x : c0.x, q & 2 ? c1.y : c0.y}, 6 * unit, DsStyle::C(rim, a));
			if (flip > 0.85f) {
				const float  ia = a * SoulsUi::Smooth(0.85f, 1.0f, flip);
				const ImVec2 ic {cx, c0.y + ch * 0.36f};
				for (int k = 3; k >= 1; k--) dl->AddCircleFilled(ic, 34 * unit * (0.7f + 0.35f * k), DsStyle::C(rim, ia * 0.05f * (1.0f + 2.0f * shine)), 32);
				DsStyle::Medallion(dl, SoulsUi::IconFor(c.kind), ic, 46 * unit, ia, 0.6f + 0.4f * shine, tm, c.kind == 'S' ? 1.0f : 0.0f);
				const std::string kind = SoulsUi::Caps(I18n::T(c.rarity >= 2 ? "Legendario" : c.rarity == 1 ? "Raro" : "Común"));
				ImFont*           kf   = SoulsUi::TitleFor(kind);
				const float       ks   = std::round(14 * unit);
				const float       kw   = SoulsUi::Heading(nullptr, kf, ks, {0, 0}, kind, 1, std::round(ks * 0.2f));
				SoulsUi::Heading(dl, kf, ks, {std::round(cx - kw * 0.5f), c0.y + 22 * unit}, kind, ia, std::round(ks * 0.2f), DsStyle::Rgb {255, 240, 210}, rim);
				const std::string nm = c.name;
				ImFont*           nf = SoulsUi::TextFor(nm);
				const float       ns = std::round(22 * unit);
				const ImVec2      nz = nf->CalcTextSizeA(ns, FLT_MAX, cw - 40 * unit, nm.c_str());
				SoulsUi::Ink(dl, nf, ns, {std::round(cx - std::min(nz.x, cw - 40 * unit) * 0.5f), c0.y + ch * 0.62f}, DsStyle::C(SoulsUi::kGoldLight, ia), nm, cw - 40 * unit);
				const std::string q = "x " + std::to_string(c.qty);
				const ImVec2      qz = f->CalcTextSizeA(ns, FLT_MAX, 0, q.c_str());
				SoulsUi::Ink(dl, f, ns, {std::round(cx - qz.x * 0.5f), c1.y - 50 * unit}, DsStyle::C(DsStyle::kBone, ia), q);
				if (shine > 0.05f) dl->AddRectFilled(c0, c1, DsStyle::C({255, 245, 220}, a * 0.25f * shine)); // it lights up as it lands
				SoulsUi::Ash(dl, c0, c1, ia * 0.8f, tm, c.rarity >= 2 ? 18 : 8, unit);
			}
		}
	}
	// ---- the counter
	const bool  hud  = g_st.mine && (g_st.running || g_st.i_host) && g_results.empty();
	if (hud && !g_hud_on) g_hud_on = true, g_hud_at = now;
	if (!hud && g_hud_on) g_hud_on = false;
	if (g_hud_on) {
		const float since = std::chrono::duration<float>(now - g_hud_at).count();
		const float a     = SoulsUi::Smooth(0.0f, 0.5f, since);
		const float drop  = (1.0f - SoulsUi::Ease(since / 0.5f)) * 30 * unit;
		const float el    = std::chrono::duration<float>(now - g_st_at).count();
		const int   left  = g_st.running ? std::max(0, g_st.left - static_cast<int>(el)) : g_st.left;
		// (hud-br) compact, bottom-right, semi-transparent; its size from the text (CalcTextSize)
		const float  pad = std::round(12 * unit), bs = std::round(16 * unit), hs = std::round(15 * unit), lh = std::round(bs * 1.3f);
		const float  ia  = a * SoulsUi::kHudInk;
		const std::string head = SoulsUi::Caps(I18n::T("Sala PVP")) + "  ·  " + g_st.zone;
		char tt[16];
		std::snprintf(tt, sizeof(tt), "%d:%02d", left / 60, left % 60);
		const std::string tstr = g_st.running ? std::string(tt) : std::string("--:--");
		const bool  hurry = g_st.running && left <= 10;
		const float pulse = hurry ? 0.5f + 0.5f * std::sin(tm * 6.2832f) : 0.0f;
		const float ts    = std::round(32 * unit);
		ImFont*     df    = SoulsUi::Display();
		const std::string l1 = g_st.running ? std::string(I18n::T("Jugadores en pie: ")) + std::to_string(g_st.alive) + "/" + std::to_string(g_st.max)
		                                    : std::string(I18n::T("Esperando jugadores: ")) + std::to_string(g_st.total) + "/" + std::to_string(g_st.max);
		const std::string kl = std::string(I18n::T("Tus bajas: ")) + std::to_string(g_st.kills);
		const std::string st = std::string(I18n::T("Racha")) + " x" + std::to_string(g_st.streak) + "  (" + I18n::T("mejor") + " x" + std::to_string(g_st.best) + ")";
		std::string tr;
		{
			const Premio& pr = kPremios[std::clamp(g_st.kills, 0, 5)];
			tr = I18n::T("Tramo: ");
			tr += pr.weapon_tier >= 4 ? I18n::T("arma rara única + piedras puras") : pr.weapon_tier == 3 ? I18n::T("arma rara + piedra pura")
			    : pr.weapon_tier == 2 ? I18n::T("arma común + piedras") : pr.stone != 0 ? I18n::T("piedras de mejora") : I18n::T("solo almas y hierba");
		}
		// the prize: "+ N x <item>" only when the server already said which item (it was "+ 1 x " with no name)
		std::string prize = I18n::T("Premio: 200 almas");
		if (g_st.qty > 0 && !g_st.item.empty()) prize += std::string(" + ") + std::to_string(g_st.qty) + " x " + I18n::T(g_st.item.c_str());
		auto tw = [&](const std::string& t, float sz) { return f->CalcTextSizeA(sz, FLT_MAX, 0, t.c_str()).x; };
		const float  hw   = SoulsUi::Heading(nullptr, SoulsUi::TitleFor(head), hs, {0, 0}, head, 1, std::round(hs * 0.10f));
		const ImVec2 tsz  = df->CalcTextSizeA(ts, FLT_MAX, 0, "00:00");
		const float  gap  = std::round(16 * unit);
		const float  left_w = std::max({tw(l1, bs), tw(kl, bs) + gap + tw(st, bs), tw(tr, bs * 0.85f), tw(prize, bs)});
		const float  w = std::round(pad * 2 + std::max(hw, left_w + gap + tsz.x));
		const float  h = std::round(pad * 2 + hs + 6 * unit + lh * 4);
		ImVec2       p0 = SoulsUi::CornerSlot(width, height, w, h, unit);
		p0.y            = std::round(p0.y + drop);
		const ImVec2 p1 {p0.x + w, p0.y + h};
		SoulsUi::Panel(dl, p0, p1, unit * 0.7f, a * SoulsUi::kHudPanel, tm, since);
		SoulsUi::Heading(dl, SoulsUi::TitleFor(head), hs, {p0.x + pad, p0.y + pad}, head, ia, std::round(hs * 0.10f));
		const float  tsc = 1.0f + 0.08f * pulse;
		const ImVec2 tz  = df->CalcTextSizeA(std::round(ts * tsc), FLT_MAX, 0, tstr.c_str());
		const ImVec2 tat {std::round(p1.x - pad - tz.x), std::round(p0.y + pad + hs + 6 * unit + (lh * 4 - tz.y) * 0.5f)};
		if (hurry) dl->AddCircleFilled({tat.x + tz.x * 0.5f, tat.y + tz.y * 0.5f}, tz.x * 0.75f, DsStyle::C(SoulsUi::kBlood, a * 0.18f * pulse), 32);
		SoulsUi::Ink(dl, df, std::round(ts * tsc), tat, hurry ? DsStyle::C(SoulsUi::kBloodHi, ia) : DsStyle::C(DsStyle::kBone, ia), tstr);
		float y = p0.y + pad + hs + 6 * unit;
		SoulsUi::Ink(dl, f, bs, {p0.x + pad, y}, DsStyle::C(DsStyle::kBone, ia), l1);
		y += lh;
		SoulsUi::Ink(dl, f, bs, {p0.x + pad, y}, DsStyle::C(DsStyle::kBone, ia), kl);
		{ // (pvp2) the streak: kills in a row without dying, a glow when it grows
			const float sg = g_streak_at.time_since_epoch().count() != 0 ? std::exp(-std::chrono::duration<float>(now - g_streak_at).count() * 1.2f) : 0.0f;
			Glow(dl, f, bs, {std::round(p0.x + pad + tw(kl, bs) + gap), y}, st, sg, ia);
		}
		y += lh;
		SoulsUi::Ink(dl, f, bs * 0.85f, {p0.x + pad, y + bs * 0.08f}, DsStyle::C(DsStyle::kBoneDim, ia), tr);
		y += lh;
		const float glow = std::exp(-std::chrono::duration<float>(now - g_kill_at).count() * 1.2f);
		Glow(dl, f, bs, {p0.x + pad, y}, prize, g_kill_at.time_since_epoch().count() != 0 ? glow : 0.0f, ia);
	}
	// ---- (pvp3) the other players' health, soulslike bars stacked above the counter (bottom-right). Ghidra: the net players' ChrIns list
	// *(0x27cf378)+0x220 .. +0x228 (FUN_0034e6d0 walks it by the net index +0x824; SetTeamType FUN_002072b0 uses it for
	// ids >= 10001), the local player *(0x27cf378)+0x258; HP chr+0x710, max HP chr+0x718 (Boss Rush). Read only.
	if (g_hud_on && g_st.running) {
		static std::map<uint64_t, float> lag; // the pale trail behind the red (the damage just taken)
		const uint64_t man = BossRush::Rd64(BossRush::kEb + 0x27cf378);
		const uint64_t me  = man ? BossRush::Rd64(man + 0x258) : 0;
		const uint64_t b0  = man ? BossRush::Rd64(man + 0x220) : 0, b1 = man ? BossRush::Rd64(man + 0x228) : 0;
		const float    bw = std::round(300 * unit), bh = std::round(8 * unit), row = std::round(30 * unit);
		struct Bar { uint64_t c; int hp, mx; };
		std::vector<Bar> bars;
		for (uint64_t q = b0; b0 != 0 && q < b1 && bars.size() < 8; q += 8) {
			const uint64_t c = BossRush::Rd64(q);
			if (c == 0 || c == me) continue;
			const int hp = BossRush::Rd32s(c + 0x710), mx = BossRush::Rd32s(c + 0x718);
			if (mx <= 0 || mx > 100000 || hp < 0) continue;
			bars.push_back({c, hp, mx});
		}
		if (!bars.empty()) {
			const ImVec2 at = SoulsUi::CornerSlot(width, height, bw, row * static_cast<float>(bars.size()), unit);
			float        y  = std::round(at.y + 18 * unit);
			int          k  = 0;
			for (const Bar& b : bars) {
				const float fr = std::clamp(static_cast<float>(b.hp) / static_cast<float>(b.mx), 0.0f, 1.0f);
				float&      lg = lag[b.c];
				lg             = lg < fr ? fr : std::max(fr, lg - 0.4f * ImGui::GetIO().DeltaTime);
				const ImVec2 p0 {at.x, y}, p1 {p0.x + bw, y + bh};
				const std::string label = std::string(I18n::T("Rival ")) + std::to_string(k + 1) + (b.hp == 0 ? std::string("  ") + I18n::T("(caído)") : std::string());
				SoulsUi::Ink(dl, f, std::round(14 * unit), {p0.x, y - 17 * unit}, DsStyle::C(DsStyle::kBone, SoulsUi::kHudInk), label);
				dl->AddRectFilled({p0.x - 2 * unit, p0.y - 2 * unit}, {p1.x + 2 * unit, p1.y + 2 * unit}, IM_COL32(0, 0, 0, 115));
				dl->AddRectFilled(p0, {p0.x + bw * lg, p1.y}, DsStyle::C({230, 200, 150}, 0.6f));
				dl->AddRectFilledMultiColor(p0, {p0.x + bw * fr, p1.y}, DsStyle::C(SoulsUi::kBloodHi, 0.85f), DsStyle::C(SoulsUi::kBloodHi, 0.85f), DsStyle::C(SoulsUi::kBlood, 0.85f), DsStyle::C(SoulsUi::kBlood, 0.85f));
				dl->AddRect({p0.x - 2 * unit, p0.y - 2 * unit}, {p1.x + 2 * unit, p1.y + 2 * unit}, DsStyle::C(DsStyle::kGold, 0.3f), 0, 0, std::max(1.0f, unit));
				y += row;
				k++;
			}
		}
	}
	// ---- (pvp-bots1) KYTY_PVP_BOTS=1: the bot's bar (local/pvp-bots.h: entity 231 in 1-1), its random name, while it
	// lives near: FUN_00350930's entity table (BossRush::ChrByEntity), HP chr+0x710 / max chr+0x718.
	const bool bots = PvpBots::On(); // (pvp-bots14) only during a Bot aleatorio run: in normal play the game's own phantom is untouched
	{ // (pvp-bots14) run over: the damage scaling hook forgets the bot's chr (it never matches a normal enemy)
		static bool was = false;
		if (was && !bots) Loader::DemonsSoulsInmortal::SetBotScale(0, 1.0f);
		was = bots;
	}
	if (bots) {
		static std::string name;
		static int         last_hp = -1;
		const PvpBots::Spec* spec = BotSpec(); // (pvp-bots8) the bot of this map
		const uint64_t     c       = spec ? BossRush::ChrByEntity(spec->ent) : 0;
		const int          hp = c ? BossRush::Rd32s(c + 0x710) : -1, mx = c ? BossRush::Rd32s(c + 0x718) : 0;
		{ // (pvp-bots2) said while she is not there (every 10 s, 12 times): the map may not be 1-1 yet
			static auto said = std::chrono::steady_clock::now();
			static int  n    = 0;
			if (c == 0 && spec != nullptr && n < 12 && std::chrono::steady_clock::now() - said > std::chrono::seconds(10)) {
				said = std::chrono::steady_clock::now(), n++;
				std::printf("[pvp-bot] la entidad %d (el bot de %s) no existe ahora en ChrInsMan (mapa 0x%08x)\n", spec->ent, spec->world, BossRush::MapUid());
				std::fflush(stdout);
			}
		}
		{ // (pvp-bots13) the site's chr absent 40 s with the player in the world: another site
			static auto since = std::chrono::steady_clock::now();
			float       pp[3] {}, py = 0;
			if (c != 0 || spec == nullptr || !Loader::DemonsSoulsWarp::PlayerPlace(pp, &py)) since = std::chrono::steady_clock::now();
			else if (std::chrono::steady_clock::now() - since > std::chrono::seconds(40)) {
				since = std::chrono::steady_clock::now();
				std::printf("[pvp-bot] la entidad %d (%s) sigue sin existir tras 40 s: sitio roto\n", spec->ent, spec->world);
				Cadena::QueueSiteBroken("el bot no existe (40 s)");
			}
		}
		{ // (pvp-bots7) another bot (a new load): everything again
			static uint64_t prev = 0;
			if (c != prev) {
				if (prev != 0 || c == 0) name.clear(), last_hp = -1, g_bot_ready = false;
				prev = c;
			}
		}
		if (c != 0 && name.empty()) {
			name = PvpBots::EpicName(PvpBots::g_sex.load() == 1);
			std::printf("[pvp-bot] en el juego: %s (entidad %d, %s), vida %d/%d\n", name.c_str(), spec->ent, spec->world, hp, mx);
			std::fflush(stdout);
		}
		{ // (pvp-bots12) stronger with each victory, as the damage it TAKES / Strength() (inmortal hook 0x32cf8a, before
		  // 0x32d630 subtracts hit+0x16c). Log 20261204-050414-974: rewriting +0x718/+0x710 (pvp-bots10) made it
		  // unkillable: Ghidra FUN_00336c50 (SetMaxHp: +0x718 = max(v,1), +0x710 = min(+0x710, max)) is called again by
		  // the game, so +0x718 went back to 1698 and every frame +0x710 was scaled up by 1851/1698 and clamped: any hit
		  // of < ~9 % was healed (1698/1698 the whole fight). Its HP is now the game's own, never written.
			static uint64_t scaled_c = 0;
			const float k = PvpBots::Strength();
			if (c != scaled_c) {
				scaled_c = c;
				Loader::DemonsSoulsInmortal::SetBotScale(c, k > 1.001f ? 1.0f / k : 1.0f);
				if (c != 0) std::printf("[pvp-bot] fuerza x%.2f: dano recibido x%.3f (vida del juego %d/%d intacta)\n", k, k > 1.001f ? 1.0f / k : 1.0f, hp, mx), std::fflush(stdout);
			}
		}
		{ // (pvp-bots12) every change of its HP (after each hit, a heal, a reload)
			static int seen = -2;
			if (c == 0) seen = -2;
			else if (hp != seen) {
				if (seen != -2) std::printf("[pvp-bot] %s: vida %d -> %d / %d\n", name.c_str(), seen, hp, mx), std::fflush(stdout);
				seen = hp;
			}
		}
		if (c != 0 && hp != last_hp && (hp == 0 || last_hp == -1)) {
			if (hp == 0) {
				std::printf("[pvp-bot] %s ha caido\n", name.c_str()), std::fflush(stdout);
				if (g_bot_round) g_bot_kill = true; // (pvp-bots7) sent with the next answer
				Cadena::QueueBotDead(name); // (cadena2) a victory, handled by Cadena::Tick (Pvp::m is held here)
			}
			last_hp = hp;
		}
		// (pvp-bots3) Log 20261204-015645-135: she exists (1876/1876) but is not seen at the archstone. Where she really is,
		// every 5 s: her physics body (ChrIns +0x38 ChrCtrl, +0x20 body, position +0x20, angles +0x10: demonsSoulsWarp.cpp,
		// the player's layout), her chr type (+0xa4), the distance to the spot and to the player. Away from the spot
		// (> 3 m) she is put there with the game's own warp request on HER ChrCtrl (+0x100 position, +0x110 angles, +0xfc
		// = 1, applied by the game next frame: the same request the port uses for the player), facing the player, on the
		// game thread; up to 3 times.
		if (c != 0 && hp > 0) {
			static auto last = std::chrono::steady_clock::now() - std::chrono::seconds(10);
			static int  warps = 0;
			if (!g_bot_ready.load() && warps >= 3) warps = 0; // (pvp-bots7) a new load: placed again
			static int gen = 0;
			if (const int g = PvpBots::g_open_gen.load(); g != gen) gen = g, warps = 0, last = std::chrono::steady_clock::now() - std::chrono::seconds(10); // (pvp-sitio1) a new open site: placed there now
			if (PvpBots::SitioAbiertoOn()) PlaceNear(c, name, spec, hp); // (pvp-sitio2) always 4.5 m from the player, checked
			if (std::chrono::steady_clock::now() - last > std::chrono::seconds(5)) {
				last = std::chrono::steady_clock::now();
				const uint64_t ctrl = BossRush::Rd64(c + 0x38), body = ctrl ? BossRush::Rd64(ctrl + 0x20) : 0;
				float          pos[3] {}, me[3] {}, myaw = 0;
				const bool     have = body != 0 && BossRush::Gr(body + 0x20, pos, 12);
				const bool     mine = Loader::DemonsSoulsWarp::PlayerPlace(me, &myaw);
				const int      osi  = PvpBots::g_open_site.load(); // (pvp-sitio1) the open site's bot spot, if one is in use
				const PvpBots::OpenSite* os = osi >= 0 && osi < PvpBots::kOpenSiteCount && std::strcmp(PvpBots::kOpenSites[osi].map, spec->map) == 0 ? &PvpBots::kOpenSites[osi] : nullptr;
				const float    spot[3] = {os ? os->bot[0] : spec->pos[0], os ? os->bot[1] + 0.2f : spec->pos[1], os ? os->bot[2] : spec->pos[2]};
				const float    d = have ? std::sqrt((pos[0] - spot[0]) * (pos[0] - spot[0]) + (pos[1] - spot[1]) * (pos[1] - spot[1]) + (pos[2] - spot[2]) * (pos[2] - spot[2])) : -1.0f;
				const float    dp = have && mine ? std::sqrt((pos[0] - me[0]) * (pos[0] - me[0]) + (pos[2] - me[2]) * (pos[2] - me[2])) : -1.0f;
				std::printf("[pvp-bot] %s: posicion %.1f %.1f %.1f, a %.1f m del sitio y %.1f m de ti, vida %d/%d, tipo chr %d, mapa 0x%08x\n", name.c_str(), pos[0], pos[1],
				            pos[2], d, dp, hp, mx, BossRush::Rd32s(c + 0xa4), BossRush::MapUid());
				{ // (pvp-bots12) Log 20261204-050414-974, Latria 3-1 (entity 550): warped and "ACTIVADO" during the loading
				  // screen (before "viaje ... hecho"), then the map's own init left it disabled: 0.4 0.1 -4.2 for 3 minutes, not
				  // drawn, no gravity, HP untouched. Bots of 1-1/1-2 only worked because a later warp re-ran BotSet after the
				  // load. So: after activation it is checked every 5 s; it counts as alive once it moved > 0.3 m or lost HP,
				  // else the game's functions are applied again (BotSet), up to 8 times. Each check is logged, with the
				  // player's height next to the spot's (the arrival floor).
					static uint64_t chk_c = 0;
					static float    lp[3] {};
					static int      tries = 0;
					static bool     ok    = false;
					if (chk_c != c) chk_c = c, ok = false, tries = 0, lp[0] = lp[1] = lp[2] = 1e9f;
					if (have && g_bot_ready.load() && !ok && !g_bot_hold.load()) { // (pvp-sitio2) not during the entrance hold
						const float mv = std::sqrt((pos[0] - lp[0]) * (pos[0] - lp[0]) + (pos[1] - lp[1]) * (pos[1] - lp[1]) + (pos[2] - lp[2]) * (pos[2] - lp[2]));
						const bool  first = lp[0] > 1e8f;
						if (!first && (mv > 0.3f || hp < mx)) {
							ok = true;
							std::printf("[pvp-bot] comprobacion: %s VIVO (se movio %.1f m, vida %d/%d, tipo chr %d)\n", name.c_str(), mv, hp, mx, BossRush::Rd32s(c + 0xa4));
						} else if (!first && tries >= 8) { // (pvp-bots13) still QUIETO after 8 retries: this site is broken for the session
							ok = true;
							std::printf("[pvp-bot] comprobacion: %s sigue QUIETO tras 8 intentos: sitio roto, otro mundo\n", name.c_str());
							Cadena::QueueSiteBroken("bot quieto tras 8 intentos");
						} else if (!first && tries < 8) {
							tries++;
							BotSet(true);
							std::printf("[pvp-bot] comprobacion: %s QUIETO (%.2f m en 5 s, y %.1f, tu y %.1f, sitio y %.1f): funciones del juego otra vez (%d/8)\n", name.c_str(), mv,
							            pos[1], mine ? me[1] : -999.0f, spot[1], tries);
						}
						lp[0] = pos[0], lp[1] = pos[1], lp[2] = pos[2];
					}
				}
				if (!PvpBots::SitioAbiertoOn() && have && mine && (d > 10.0f || !g_bot_ready.load()) && warps < 3) { // (pvp-sitio2) off: the old way; on: PlaceNear below // (pvp-bots12) only with the player in the world (Latria: done in the loading screen, then undone by the map init); 10 m: it walks; at 4 m it was warped and reactivated 3 times // (pvp-bots8) also when placed but not yet activated
					warps++;
					// (pvp-bots4) Ghidra 01.007.000: the game's own ChrCtrl::Warp_forEvent FUN_0038ad10 (ctrl, pos, ang, interp,
					// keep_speed), the one the map scripts' Warp(entity, point) uses for ANY character (Lua Warp FUN_00216190 ->
					// FUN_001f9a80; TurnCharactor FUN_00218090 -> FUN_001fe390); it sets ctrl +0xfc = 1, chr +0x111 |= 2, the
					// position +0x100 and the angles +0x110, and ChrCtrl's update FUN_00385000 ("ChrCtrl::Apply Warp", run for
					// every ChrCtrl: param_2[1] the chr, param_2[4] its body) moves the body (FUN_000e3ab0(body, +0x100)) and
					// clears +0xfc. Facing: forward = minus the Z column of the ChrCtrl matrix (FUN_00329fd0 -> FUN_00388e50), so
					// the body yaw to write is atan2(dx, dz) toward the player + pi (BossRush::BodyYaw), about Y (angles[1]).
					const float face = os ? std::atan2(os->player[0] - spot[0], os->player[2] - spot[2]) : mine ? std::atan2(me[0] - spot[0], me[2] - spot[2]) : 0.0f; // (pvp-sitio1) facing the player's site
					Inv::Post([ctrl, face, sx = spot[0], sy = spot[1], sz = spot[2]] {
						const float sp[3] = {sx, sy, sz};
						const bool  ok    = BossRush::WarpForEvent(ctrl, sp, BossRush::BodyYaw(face));
						std::printf("[pvp-bot] Warp_forEvent 0x38ad10 del juego: %s\n", ok ? "llamado" : "NO (bytes distintos)");
						std::fflush(stdout);
					});
					BotSet(true); // (pvp-bots6/7) activated with the game's functions, its HP a player's (BotSet)
					std::printf("[pvp-bot] %s lejos del sitio: peticion de warp del juego junto a la llegada, mirando hacia ti (intento %d/3)\n", name.c_str(), warps);
				}
				std::fflush(stdout);
			}
		}
		// (pvp-bots7) the bar and the name only once the player is in the world with control and the bot stands placed and
		// activated (g_bot_ready, 1.5 s after), fading in, with "<name> ha aparecido en tu mundo" as an invader's notice.
		float in_a = 0.0f;
		{
			float pp[3] {}, py = 0;
			const bool    placed = g_bot_ready.load() && Loader::DemonsSoulsWarp::PlayerPlace(pp, &py);
			const int64_t since  = NowMs() - g_bot_ready_ms.load();
			in_a                 = placed ? std::clamp((static_cast<float>(since) - 1500.0f) / 1200.0f, 0.0f, 1.0f) : 0.0f;
			if (placed && since > 1500 && since < 7500) {
				const float       na = std::min(std::clamp((static_cast<float>(since) - 1500.0f) / 800.0f, 0.0f, 1.0f), std::clamp((7500.0f - static_cast<float>(since)) / 1000.0f, 0.0f, 1.0f));
				const std::string tx = name + " " + I18n::T("ha aparecido en tu mundo");
				ImFont*           nf = SoulsUi::TextFor(tx);
				const float       ns = std::round(30 * unit);
				const ImVec2      nz = nf->CalcTextSizeA(ns, FLT_MAX, 0, tx.c_str());
				SoulsUi::Band(dl, width * 0.5f, std::round(height * 0.30f), std::min(width, nz.x + 400 * unit), std::round(40 * unit), na * 0.7f, {24, 4, 4});
				SoulsUi::Ink(dl, nf, ns, {std::round(width * 0.5f - nz.x * 0.5f), std::round(height * 0.30f - nz.y * 0.5f)}, DsStyle::C(SoulsUi::kBloodHi, na), tx);
			}
		}
		if (c != 0 && mx > 0 && mx < 100000 && hp > 0 && in_a > 0.0f) {
			const float bw = std::round(560 * unit), bh = std::round(11 * unit);
			const ImVec2 p0 {std::round(width * 0.5f - bw * 0.5f), std::round(height * 0.86f)}, p1 {p0.x + bw, p0.y + bh};
			static float lag = 1.0f;
			const float  fr  = std::clamp(static_cast<float>(hp) / static_cast<float>(mx), 0.0f, 1.0f);
			lag              = lag < fr ? fr : std::max(fr, lag - 0.4f * ImGui::GetIO().DeltaTime);
			SoulsUi::Ink(dl, SoulsUi::TextFor(name), std::round(20 * unit), {p0.x, p0.y - 26 * unit}, DsStyle::C(DsStyle::kBone, 0.95f * in_a), name);
			dl->AddRectFilled({p0.x - 2 * unit, p0.y - 2 * unit}, {p1.x + 2 * unit, p1.y + 2 * unit}, IM_COL32(0, 0, 0, static_cast<int>(200 * in_a)));
			dl->AddRectFilled(p0, {p0.x + bw * lag, p1.y}, DsStyle::C({230, 200, 150}, 0.75f * in_a));
			dl->AddRectFilledMultiColor(p0, {p0.x + bw * fr, p1.y}, DsStyle::C(SoulsUi::kBloodHi, in_a), DsStyle::C(SoulsUi::kBloodHi, in_a), DsStyle::C(SoulsUi::kBlood, in_a), DsStyle::C(SoulsUi::kBlood, in_a));
			dl->AddRect({p0.x - 2 * unit, p0.y - 2 * unit}, {p1.x + 2 * unit, p1.y + 2 * unit}, DsStyle::C(DsStyle::kGold, 0.6f * in_a), 0, 0, std::max(1.0f, unit));
		}
	}
	// ---- the final screen: everybody of the sala, the same result (the server's)
	if (!g_res_on && !g_results.empty()) g_res_on = true, g_res_at = now;
	if (!g_res_on) return;
	const float t = std::chrono::duration<float>(now - g_res_at).count();
	if (t > kResLen) {
		g_res_on = false;
		g_results.pop_front();
		return;
	}
	const PS&   r  = g_results.front();
	const float a  = SoulsUi::Smooth(0.0f, 0.7f, t) * (1.0f - SoulsUi::Smooth(kResLen - 0.9f, kResLen, t));
	bool        won = false;
	for (const auto& e: r.ranking) won = won || (e.name == g_saved.online_name && e.winner);
	DsStyle::Vignette(dl, {0, 0}, {width, height}, a * 0.6f);
	const float cx = std::round(width * 0.5f), cy = std::round(height * 0.26f);
	const std::string title = SoulsUi::Caps(I18n::T(won ? "VICTORIA ALCANZADA" : "HAS CAÍDO"));
	const float       grow  = 0.94f + 0.06f * SoulsUi::Ease(t / 1.6f);
	const float       ts    = std::round(70 * unit * grow);
	SoulsUi::Band(dl, cx, cy, std::min(width, 1500 * unit), std::round(96 * unit), a * 0.82f, won ? DsStyle::Rgb {10, 8, 2} : DsStyle::Rgb {24, 4, 4});
	SoulsUi::BannerTitle(dl, SoulsUi::TitleFor(title), ts, cx, cy - ts * 0.55f, title, a * SoulsUi::Smooth(0.2f, 1.0f, t), t, SoulsUi::Ease(t / kResLen),
	                     won ? SoulsUi::kGoldLight : SoulsUi::kBloodHi, won ? DsStyle::kGold : SoulsUi::kBlood);
	if (won) SoulsUi::Ash(dl, {cx - 500 * unit, cy - 120 * unit}, {cx + 500 * unit, cy + 80 * unit}, a, tm, 40, unit);
	// the ranking
	const float row = std::round(40 * unit), pw = std::round(1000 * unit);
	const float ph  = std::round(110 * unit + row * static_cast<float>(r.ranking.size()));
	const float pa  = a * SoulsUi::Smooth(1.0f, 1.8f, t);
	const ImVec2 p0 {cx - pw * 0.5f, std::round(cy + 110 * unit + (1.0f - SoulsUi::Ease((t - 1.0f) / 0.8f)) * 24 * unit)}, p1 {p0.x + pw, p0.y + ph};
	SoulsUi::Panel(dl, p0, p1, unit, pa, tm, t - 1.0f);
	const float pad = 24 * unit, bs = std::round(20 * unit);
	const std::string sub = r.res_zone + "  ·  " + I18n::T(r.res_why.c_str());
	SoulsUi::Ink(dl, SoulsUi::TextFor(sub), bs * 0.85f, {p0.x + pad, p0.y + pad}, DsStyle::C(DsStyle::kBoneDim, pa), sub);
	float y = p0.y + pad + 34 * unit;
	SoulsUi::Ink(dl, f, bs * 0.8f, {p0.x + pad, y}, DsStyle::C(DsStyle::kGold, pa * 0.9f), I18n::T("Puesto    Jugador"));
	SoulsUi::Ink(dl, f, bs * 0.8f, {p0.x + pad + 360 * unit, y}, DsStyle::C(DsStyle::kGold, pa * 0.9f), I18n::T("Bajas (racha)"));
	SoulsUi::Ink(dl, f, bs * 0.8f, {p0.x + pad + 450 * unit, y}, DsStyle::C(DsStyle::kGold, pa * 0.9f), I18n::T("Premio"));
	y += bs * 1.4f;
	for (size_t i = 0; i < r.ranking.size(); i++) {
		const auto& e  = r.ranking[i];
		const float ra = pa * SoulsUi::Smooth(1.6f + 0.25f * static_cast<float>(i), 2.1f + 0.25f * static_cast<float>(i), t); // one after another
		if (e.winner) {
			DsStyle::CandlePlate(dl, {p0.x + pad * 0.5f, y - 5 * unit}, {p1.x - pad * 0.5f, y + row - 9 * unit}, 1.0f, 1.0f, ra, tm, unit);
			DsStyle::Rhombus(dl, {p0.x + pad + 6 * unit, y + bs * 0.55f}, 5 * unit, DsStyle::C(DsStyle::kGoldHi, ra));
		}
		const ImU32 col = e.winner ? DsStyle::C(SoulsUi::kGoldLight, ra) : DsStyle::C(DsStyle::kBone, ra * 0.85f);
		const std::string who = std::to_string(i + 1) + ".   " + e.name + (e.host ? std::string(" ") + I18n::T("(anfitrión)") : std::string());
		SoulsUi::Ink(dl, SoulsUi::TextFor(who), bs, {p0.x + pad + 18 * unit, y}, col, who);
		SoulsUi::Ink(dl, f, bs, {p0.x + pad + 370 * unit, y}, col, std::to_string(e.kills) + " (x" + std::to_string(e.best) + ")");
		std::string pz = e.winner ? std::to_string(e.souls) + " " + I18n::T("almas") + (e.qty > 0 && !e.item.empty() ? std::string(" + ") + std::to_string(e.qty) + " x " + I18n::T(e.item.c_str()) : std::string()) : std::string("—");
		if (e.winner) { // (pvp2) the tier's extras
			const Premio& pr = kPremios[std::clamp(e.kills, 0, 5)];
			if (pr.stone != 0) pz += std::string(" + ") + I18n::T(pr.stone < 0 ? "piedra pura" : "piedras");
			if (pr.weapon_tier > 0) pz += std::string(" + ") + I18n::T(pr.weapon_tier >= 3 ? "arma rara" : "arma");
		}
		SoulsUi::Ink(dl, SoulsUi::TextFor(pz), bs * 0.9f, {p0.x + pad + 450 * unit, y + bs * 0.05f}, col, pz);
		y += row;
	}
}
} // namespace Pvp
