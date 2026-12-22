// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (bossrush1) BOSS RUSH (KYTY_BOSSRUSH, off by default). Included by ds-menu.cpp after ds-invocar.inc.
//   KYTY_BOSSRUSH=1: the sandbox (ds-bossrush.h): copy of the save on entering, the bosses defeated during the rush
//     rewarded, the save put back exactly as it was on leaving (won, died, abandoned; a crash: at the next start).
//     No travel: the player fights a boss that is still alive in its save, where it is.
//   KYTY_BOSSRUSH=2 (bossrush2, EXPERIMENTAL until tested): travel to any boss (defeated or not), and back WITHOUT closing
//     the game, to the exact place (map, position, facing), as many times as wanted. How (Ghidra, eboot 01.007.000):
//     - Entering: the game's own debug save "+cp11_gameSave /temp0/kytybossrush.sav" (handler FUN_002ecf10 ->
//       GameMan::BP_SaveGameData FUN_002ed330 -> the save object's serializer, vtable 0x2570ca0 +0x30 FUN_00894920 /
//       +0x60 FUN_0002de30: the same data the game's own saves hold: event flags, character, inventory, tendencies,
//       bloodstain, map and position), plus the _SaveData copy and marker of =1 (the safety net), and the save sandbox
//       (Libs::SaveData::SetSandbox: every save the game makes during the rush goes to _SaveData-bossrush and is thrown away).
//     - (brvivo) During the rush the player dies for real (the death and the game's "HAS MUERTO" are seen; see Tick): the
//       way back starts 3.5 s after the game's death event, before its reload, and waits for the game's respawn under
//       the fog (WaitAlive) before cp11_gameLoad. (Until brvivo the "no dead" bit, ChrIns byte +0x580 |= 0x10 read by
//       FUN_00325890, kept HP at 1 and HP 1 was the defeat: no death was seen.)
//     - Back (won, defeat, abandoned): "+cp11_gameLoad /temp0/kytybossrush.sav" (FUN_002ed0c0: file read FUN_0082e850,
//       the save object's loader vtable +0x38 FUN_00894d60 -> +0x58 FUN_00027550, THE SAME loader Continue uses: event
//       flags reset FUN_002a6dc0 + FUN_002a7ad0, PlayerGameData *(*(0x27e6948)+0x10) stats / souls +0x80 / form +0x94 /
//       inventory, tendencies *(GDM+0x48)+0x10..+0x50, bloodstain *(GDM+0x38); MAPUID -> FUN_002f0fd0 and the saved
//       position -> FUN_002ed970 / FUN_002ed9a0), then FUN_002ed6f0: "+cp11_loadLevel W L forceReload=true
//       unlockArchstones=false" of that map with the saved position kept (WorldMap *(0x27bf378) +0xbb0 / +0xbc0, +0xbe0).
//       Then it is CHECKED against what was read at entry (map uid, event flags, souls, form; tendencies, bloodstain and
//       the item count logged); only if it matches: the rewards, the marker done, the sandbox off (the game's next save
//       writes the restored save). If anything does not match: the safe path of =1 (the copy put back, the game closes).
// Opening (br-atajo 08/12): F3 (keyboard) without the online list; with the online F3 list: its "Boss Rush" row (Enter /
// Cross on it); pad, anywhere: Select (Back / Create / View) or the touch pad held + R3, both held for 1 s. Before: B
// alone or R3 alone with the F3 list, and Back + Square: R3 is the game's lock-on, so locking on to an enemy opened the
// panel and the next Cross (attack / confirm) went into it. Select / the touch pad still reach the game (window.cpp
// select-tp: the touch-pad press, the toolbelt); only the R3 pressed while one of them is held is ours (no lock-on), and
// the game never uses touch pad + R3 together. Up / Down choose, Enter / Cross accept (twice
// to confirm entering; only in a panel the player opened himself, and not in its first 300 ms), Esc / F3 / Circle close.
// Ghidra (eboot 01.007.000):
//  - event flags: bits = *(0x27bf328) (getter FUN_002edd40); IsCompleteEvent (Lua proxy 0x213ab0) -> FUN_002a7550:
//    flag < 0x4680 -> bit (flag & 7) of bits[flag >> 3]: a global area of 0x8d0 bytes. SetEventFlag (Lua proxy
//    0x216d10, registered by FUN_002455c0 at 0x24d96b) -> FUN_002a7460(bits, block 1..8, flag < 0xc80, on): the
//    current block's bits at bits[flag >> 3], the other blocks' at bits + 0x8d0 + 400 * (block - 1). The entry
//    snapshot keeps 0x8d0 + 8 * 400 bytes (all of it).
//  - the boss-defeated flags: the game's activity table (trophy.cpp kRandoBosses, 0x6561a0); the 1-x / 4-x Lua
//    OnCharacterDead(4096, 800, ...) gives the same numbers.
//  - player: ChrInsMan q[0x27cf378] -> chr q[+0x258]; HP chr+0x710, max HP chr+0x718; characters: count +0x24,
//    array q[+0x18]; warp request ChrCtrl(chr+0x38) +0x100 position, +0x110 angles, +0xfc = 1 (demonsSoulsWarp.cpp).
//  - session state *(0x282aa30)+0x74: 3 host, 6 guest (ds-invocar.inc salir1): the rush is refused / ended there.
//  - travel (=2 only): the engine command "+cp11_loadLevel W L forceReload=true unlockArchstones=false" (GameMan's own
//    archstone travel string at 0x2411fd8 / the command's usage text at 0x24eb66f, FUN_0079a0c0; forceReload parsed
//    by FUN_007995b0), run through 0x81a990 (Loader::DemonsSoulsWarp::QueueCommand).
// Per frame: Tick reads 4 times a second only while a rush is active or a return is pending; Draw draws only while
// something of it is on screen. Nothing in the render.
#include "port/ds-bossrush-victoria.h" // (br-victoria) when a fight is won and how the rush leaves it (pure logic)
#include "local/ds-gong.h" // (brcuenta) the countdown's strike (mixed into the game's main audio port)
namespace BossRush {
namespace Inv = Loader::DemonsSoulsInventory;
namespace BR  = Port::BossRushFiles;
namespace fs  = std::filesystem;
std::string U8Path(const fs::path& p) {
	const auto s = p.u8string();
	return std::string(s.begin(), s.end());
}

constexpr uint64_t kEb        = 0x900000000ull;
constexpr size_t   kFlagBytes = 0x8d0 + 8 * 400; // FUN_002a7550's area + FUN_002a7460's per-block areas

// The bosses, the game's order. tier: the reward's level (kGifts tiers: 1 rings / catalysts / talismans, 2 weapons,
// shields and armour, 3 rare weapons and armour, spells, miracles, rare rings, 4 unique rings, rare unique weapons,
// the Old King's set, pure stones), by the fight's difficulty. world / level: the list's world (0: no travel); the travel
// itself is kArenas (brpos1: the game's archstone warp into the arena, the boss by its event entity).
struct Boss {
	const char* name; // I18n key
	uint32_t    flag;
	int         tier, world, level;
};
constexpr Boss kBosses[] = {
	{"Falange", 4096, 1, 1, 1},           {"Caballero de la Torre", 4224, 2, 1, 2}, {"Penetrador", 4360, 3, 1, 3},
	{"Falso Rey", 4480, 4, 1, 4},         {"Araña Acorazada", 6174, 2, 2, 1},       {"Acechador de Fuego", 6272, 3, 2, 2},
	{"Dios Dragón", 6400, 2, 2, 3},       {"Ídolo Necio", 5123, 1, 3, 1},           {"Devorahombres", 5251, 4, 3, 2},
	{"Viejo Monje", 5380, 3, 3, 3},       {"Juez", 4756, 2, 4, 1},                  {"Viejo Héroe", 4895, 2, 4, 2},
	{"Rey de las Tormentas", 4992, 2, 4, 3}, {"Monstruo Sanguijuela", 5650, 2, 5, 1}, {"Coloso Sucio", 5770, 1, 5, 2},
	{"Doncella Astraea", 5889, 3, 5, 3},  {"Rey Allant", 16952, 4, 0, 0},
};
constexpr int kBossCount = static_cast<int>(sizeof(kBosses) / sizeof(kBosses[0]));
const char*   TierText(int t) {
    switch (t) {
        case 1: return "Anillo, catalizador o talismán";
        case 2: return "Arma, escudo o armadura";
        case 3: return "Magia, milagro, anillo o arma rara";
        default: return "Objeto único (anillo, arma rara, piedra pura)";
    }
}

int Mode() {
	static const int m = [] {
		// (bossrush3) On by default (=2: travel to any boss and back without closing; a row in the F3 list).
		// KYTY_BOSSRUSH=0 turns it off, =1 the old way (sandbox; the game closes to come back).
		const char* v = std::getenv("KYTY_BOSSRUSH");
		const int   m = v == nullptr || v[0] == '\0' ? 2 : v[0] == '2' ? 2 : v[0] == '1' ? 1 : 0;
		std::printf("[bossrush] modo %d%s\n", m, m == 0 ? " (apagado: KYTY_BOSSRUSH=0)" : " (abrir: fila Boss Rush de la lista F3 [F3 o Select/panel tactil + R3 1 s]; sin lista online, F3 o Select+R3 1 s abren este panel; R3 y B solos ya NO abren)");
		std::fflush(stdout);
		return m;
	}();
	return m;
}
bool Enabled() { return Mode() != 0; }
// (br-victoria 22/12) KYTY_BOSSRUSH_VICTORIA=0: the rule and the way out of before (the flag AND the boss's one entity dead
// AND the player in the arena, one try of the way out). Default: ds-bossrush-victoria.h.
bool Victoria() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_BOSSRUSH_VICTORIA");
		const bool  b = !(v != nullptr && v[0] == '0');
		std::printf("[bossrush] victoria: %s\n", b ? "bandera del jefe de 0 a 1 en este combate, o su cuerpo muerto 6 s sin bandera; la salida siempre se completa (por defecto)"
		                                          : "regla antigua (KYTY_BOSSRUSH_VICTORIA=0)");
		std::fflush(stdout);
		return b;
	}();
	return on;
}

enum class Phase { Off, Entering, Active, Leaving, Return, Returning }; // (bossrush2) Returning: =2's way back in memory
std::mutex                g_m;
std::atomic<Phase>        g_phase {Phase::Off};
std::atomic<bool>         g_panel {false};
std::atomic<bool>         g_panel_user {false}; // (br-atajo) the panel was opened by the player (F3 / the F3 row / Select+R3)
std::atomic<long long>    g_panel_at {0};       // (br-atajo) steady ms of that opening: Enter / Cross ignored for 300 ms
std::atomic<long long>    g_combo_at {0};       // (br-atajo) steady ms when Back + R3 were both down (0: not held)
std::atomic<int>          g_combo_pad {-1};     // its pad (SDL instance id)
std::atomic<bool>         g_back_down {false}, g_r3_down {false}, g_r3_eaten {false};
long long SteadyMs() { return static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }
int                       g_sel     = 0;
int                       g_confirm = -1; // the row waiting for a second Enter
std::string               g_status;       // the panel's last line (Spanish key or a plain text)
std::string               g_leave_text;   // the leaving overlay
std::deque<int>           g_queue;        // =2: the bosses still to fight (kBosses index)
int                       g_current = -1; // =2: the one travelled to
int                       g_won     = 0;  // bosses defeated in this rush
bool                      g_mismatch = false; // the return's flags differ: offer the copy back
std::chrono::steady_clock::time_point g_victory_at {};
std::atomic<int>          g_rush_id {0}; // (brpos1) one per Enter
// (bossrush-lista) The bosses completed in the Boss Rush (BR::ReadCompleted, read once) and the gold trophy's state
// (-1 not known yet, 0 not earned, 1 earned; read / given on a worker thread: never the trophy mutex in the overlay).
std::vector<uint32_t> g_done;
bool                  g_done_read = false;
std::atomic<int>      g_trophy_have {-1};
std::atomic<bool>     g_trophy_busy {false};
// (bossrush-niebla) The fog screen over the travel: the boss chosen (-1 all in order), its opacity now (0: none).
std::atomic<int>      g_fog_boss {-1};
std::atomic<float>    g_fog_alpha {0.0f};
// (brmuerte) the death watcher's call (DeathStep: our fog now) and the way back after a death ("HAS PERDIDO" /
// "Volviendo a tu mundo" on the fog)
std::atomic<bool>     g_death_go {false};
std::atomic<bool>     g_leave_lost {false};
std::atomic<long long> g_won_at {0};     // (br-victoria) steady ms of the last victory (0 none): the log's times
std::atomic<bool>     g_allant_in {false}; // (br-allant2) this rush was in the Nexus below: his flags and the ending watched

std::filesystem::path Root() { return PortRoot(); }
std::filesystem::path WalkFile() { return Root() / "bossrush-paseo.txt"; } // (brlucha)

uint64_t Rd64(uint64_t a) {
	uint64_t v = 0;
	return Libs::LibKernel::Memory::NativeGuardedRead(&v, reinterpret_cast<const void*>(a), 8) ? v : 0;
}
int32_t Rd32s(uint64_t a) {
	int32_t v = 0;
	return Libs::LibKernel::Memory::NativeGuardedRead(&v, reinterpret_cast<const void*>(a), 4) ? v : -1;
}
bool ReadFlags(std::vector<uint8_t>* out, uint64_t* ptr = nullptr) {
	const uint64_t bits = Rd64(RandoTrofeos::kFlagsPtr);
	if (ptr != nullptr) *ptr = bits;
	if (bits < 0x10000) return false;
	out->resize(kFlagBytes);
	return Libs::LibKernel::Memory::NativeGuardedRead(out->data(), reinterpret_cast<const void*>(bits), kFlagBytes);
}
int Bit(const std::vector<uint8_t>& a, uint32_t f) { return f / 8 < a.size() ? (a[f >> 3u] >> (f & 7u)) & 1 : -1; }
int NetState() {
	const uint64_t net = Rd64(kEb + 0x282aa30);
	return net != 0 ? Rd32s(net + 0x74) : 0;
}
uint64_t PlayerChr() {
	const uint64_t man = Rd64(kEb + 0x27cf378);
	return man != 0 ? Rd64(man + 0x258) : 0;
}

void Say(const std::string& s) { // (g_m held)
	g_status = s;
	std::printf("[bossrush] %s\n", s.c_str());
	std::fflush(stdout);
	Bump();
}
void Notice(const std::string& text, char kind) {
	std::lock_guard lock(Regalo::g_m);
	Regalo::g_notices.push_back({text, kind, std::chrono::steady_clock::now()});
	Bump();
}
bool Active() {
	const Phase p = g_phase.load();
	return p == Phase::Entering || p == Phase::Active || p == Phase::Leaving || p == Phase::Returning;
}
bool Carded() { const Phase p = g_phase.load(); return p == Phase::Leaving || p == Phase::Returning; } // the centre card
bool FogShown(); // (bossrush-niebla) below
std::atomic<float> g_panel_fade {0.0f}; // (bossrush-ui) the panel still fading out after closing
bool Visible() { return Enabled() && (g_panel.load() || g_panel_fade.load() > 0.001f || Carded() || Regalo::Showing() || FogShown()); }

// Why entering is refused now ("" allowed).
std::string Refusal() {
	if (!Inv::Ready() || PlayerChr() == 0) return "Entra en la partida primero.";
	const int st = NetState();
	if (st == 3 || st == 6) return "No disponible en una sesión online con otros jugadores.";
	if (Invocar::InTutorial()) return "No disponible en el tutorial.";
	if (Resume::SaveAndQuitActive()) return "El juego se está cerrando.";
	return "";
}

// ---- (bossrush2) =2: the state kept at entry and checked after the way back ----
// The game's own cp11_gameSave / cp11_gameLoad file (_TempData\<title>). (brsave1) No '-' in it: the engine's command
// tokenizer (FUN_008163e0, called by FUN_00815990 for each "+name args") ends a token at a '-' or '+' followed by
// anything but a digit or '.' (so "-option" and "-1.5" parse) and writes a 0 there: "/temp0/kyty-bossrush.sav" became the
// arguments "/temp0/kyty" and "bossrush.sav", and cp11_gameSave (FUN_002ecf10, argument "file" or the 1st positional
// one, FUN_00815f80) wrote _TempData\<title>\kyty (+ kyty.txt) while the file waited for here never came.
constexpr const char* kSnapGuest = "/temp0/kytybossrush.sav";
constexpr size_t      kFlagMain  = 0x8d0 + 0xc80;               // FUN_002a7ad0: global 0x8d0 + the 8 blocks' 400 B
struct State {
	bool                 ok = false;
	uint32_t             map = 0;      // map uid 0xAABB0000 (FUN_001f7a40: *(0x27df318) +8 list, +0x60 index, entry +0x228)
	float                xyz[3] {}, yaw = 0;
	bool                 place = false;
	std::vector<uint8_t> flags, flags2; // flag object 0..0x1550 and 0x2b1c..0x3b1c (both loaded from the save)
	int32_t              souls = -1, form = -1, items = -1; // pgd +0x80, +0x94 (0 body), inventory count pgd+0x130+0x128
	int32_t              level = -1; // (br-banderas-logicas) soul level pgd+0x90 (ds-menu stats1)
	int                  area  = 0;  // (br-banderas-logicas) the world whose flags are in the windows: byte bits+0x3cd3 (1..8)
	uint8_t              tend[0x40] {}; // *(GDM+0x48) +0x10..+0x50: character (BW, LR) + 7 worlds (BW, LR)
	uint8_t              blood[0x24] {}; // *(GDM+0x38): bloodstain (map, position, angle, souls)
	int32_t              clear[4] {-1, -1, -1, -1}; // (br-allant2) GDM +0x68 / +0x6c endings seen, +0x70 clear count (New Game+), +0x74 clear state
	int                  nodead = -1;    // the player's own "no dead" bit (ChrIns byte +0x580 & 0x10) before the rush
};
State                g_entry;
std::atomic<bool>    g_nodead_posted {false};
std::atomic<bool>    g_traveling {false}; // a travel's level load in progress (no defeat read then)
std::atomic<int>     g_rewards_done {0};

std::filesystem::path SnapHost() { return Libs::LibKernel::FileSystem::GetRealFilename(kSnapGuest); }
bool Gr(uint64_t a, void* out, size_t n) { return Libs::LibKernel::Memory::NativeGuardedRead(out, reinterpret_cast<const void*>(a), n); }
uint32_t MapUid() {
	const uint64_t g = Rd64(kEb + 0x27df318), list = g ? Rd64(g + 8) : 0;
	const int32_t  idx = g ? Rd32s(g + 0x60) : -1, n = list ? Rd32s(list + 0x10) : 0;
	if (list == 0 || idx < 0 || idx >= n) return 0;
	const uint64_t e = Rd64(list + 0x18 + 8u * static_cast<uint64_t>(idx));
	return e ? static_cast<uint32_t>(Rd32s(e + 0x228)) : 0;
}
bool ReadState(State* st) {
	*st              = State {};
	const uint64_t gdm = Rd64(kEb + 0x27e6948), pgd = gdm ? Rd64(gdm + 0x10) : 0, bits = Rd64(RandoTrofeos::kFlagsPtr);
	const uint64_t tend = gdm ? Rd64(gdm + 0x48) : 0, blood = gdm ? Rd64(gdm + 0x38) : 0;
	if (pgd == 0 || bits < 0x10000 || tend == 0 || blood == 0) return false;
	st->flags.resize(kFlagMain);
	st->flags2.resize(0x1000);
	st->ok = Gr(bits, st->flags.data(), kFlagMain) && Gr(bits + 0x2b1c, st->flags2.data(), 0x1000) && Gr(pgd + 0x80, &st->souls, 4) &&
	         Gr(pgd + 0x94, &st->form, 4) && Gr(pgd + 0x130 + 0x128, &st->items, 4) && Gr(tend + 0x10, st->tend, sizeof(st->tend)) &&
	         Gr(blood, st->blood, sizeof(st->blood));
	st->map   = MapUid();
	st->place = Loader::DemonsSoulsWarp::PlayerPlace(st->xyz, &st->yaw);
	if (!Gr(pgd + 0x90, &st->level, 4)) st->level = -1;
	if (!Gr(gdm + 0x68, st->clear, sizeof(st->clear))) std::fill(std::begin(st->clear), std::end(st->clear), -1);
	uint8_t area = 0; // (br-banderas-logicas) +0x3cd0 = map uid of the windows (-1 right after a save load: no window)
	st->area = Gr(bits + 0x3cd3, &area, 1) && area >= 1 && area <= 8 ? area : 0;
	uint8_t cb = 0;
	if (const uint64_t chr = PlayerChr(); chr != 0 && Gr(chr + 0x580, &cb, 1)) st->nodead = cb & 0x10;
	return st->ok && st->map != 0;
}
int DiffBits(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
	int d = 0;
	for (size_t i = 0; i < std::min(a.size(), b.size()); i++) d += std::popcount(static_cast<uint8_t>(a[i] ^ b[i]));
	return d;
}
// (br-banderas-logicas 12-08) The event flags as the game MEANS them, not where it keeps them. GHIDRA (eboot 01.007.000):
//  - SetEventFlag FUN_002a7460(bits, block, flag < 0xc80): block == byte bits+0x3cd3 (top byte of the map uid at +0x3cd0,
//    i.e. the WORLD 1..8: 1 Nexo, 2 Boletaria...) -> bits[flag >> 3] (window 1, bytes 0..399), otherwise the world's own copy
//    bits + 0x8d0 + 400 * (block - 1) + (flag >> 3).
//  - FUN_002a7230 (map change, called by FUN_001f7960 @0x1f79b6 before FUN_002a7950 stores the new uid at +0x3cd0): if
//    +0x3cd0 != -1 the windows go back to the old world's copies (bytes 0..399 -> 0x8d0 + 400 * (w - 1), and bytes
//    0x400..0x5ff -> 0x2b1c + 0x200 * (w - 1): a SECOND window of 0x200 B), both windows are cleared and the new world's
//    copies are loaded into them.
//  - save FUN_002a7980: flushes the windows into the current world's copies before writing (so the save's copies are exact);
//    load FUN_002a7ad0: bytes 0..0x8cf, the 8 copies (0xc80), the 8 second copies (0x1000), and +0x3ccc/+0x3cd0 = 0/-1 (so
//    the loadLevel after cp11_gameLoad does NOT flush the old window: every world comes from the save).
// So comparing raw bytes between "in Boletaria" (entry) and "in the Nexus" (after the way back) compares Boletaria's
// windows with the Nexus' windows (log 20261208-081312: 158 bits, 59 in window 1 and most of the 99 others in window 2,
// bytes 0x400..0x5ff, which the old check took for global progress): the way back was refused every time and the game was
// closed. Here every world's flags are taken from its window if it is the loaded world, from its copies otherwise; the
// global flags are bytes 400..0x3ff and 0x600..0x8cf (bosses 4096+, 4000/4047 death, 16700, NPC, doors...).
constexpr size_t kWin1 = 400, kWin2 = 0x200, kWin2At = 0x400, kCopy1 = 0x8d0;
bool   GlobalByte(size_t i) { return (i >= kWin1 && i < kWin2At) || (i >= kWin2At + kWin2 && i < kCopy1); }
uint8_t LogicalW1(const State& s, int w, size_t j) { return w == s.area ? s.flags[j] : s.flags[kCopy1 + kWin1 * (w - 1) + j]; }
uint8_t LogicalW2(const State& s, int w, size_t j) { return w == s.area ? s.flags[kWin2At + j] : s.flags2[kWin2 * (w - 1) + j]; }
struct FlagDiff {
	int      world = 0;  // 0 global, else 1..8
	int      win   = 0;  // 0 global, 1 first window (flags 0..3199 of the world), 2 second window (bytes 0x400..0x5ff)
	uint32_t byte  = 0;  // global: byte of bits; win 1/2: byte inside the window
	uint8_t  mask  = 0;  // bits that differ
	uint8_t  want  = 0;  // their values at entry
	uint32_t Flag(int k) const { return (win == 2 ? kWin2At + byte : byte) * 8u + static_cast<uint32_t>(k); }
};
// Both states need their world (1..8); false: not comparable (the caller keeps the raw check).
bool LogicalDiffs(const State& e, const State& n, std::vector<FlagDiff>* out) {
	out->clear();
	if (e.area < 1 || e.area > 8 || n.area < 1 || n.area > 8 || e.flags.size() < kFlagMain || n.flags.size() < kFlagMain ||
	    e.flags2.size() < 8 * kWin2 || n.flags2.size() < 8 * kWin2)
		return false;
	for (size_t i = 0; i < kCopy1; i++)
		if (GlobalByte(i) && e.flags[i] != n.flags[i]) out->push_back({0, 0, static_cast<uint32_t>(i), static_cast<uint8_t>(e.flags[i] ^ n.flags[i]), e.flags[i]});
	for (int w = 1; w <= 8; w++) {
		for (size_t j = 0; j < kWin1; j++) {
			const uint8_t a = LogicalW1(e, w, j), b = LogicalW1(n, w, j);
			if (a != b) out->push_back({w, 1, static_cast<uint32_t>(j), static_cast<uint8_t>(a ^ b), a});
		}
		for (size_t j = 0; j < kWin2; j++) {
			const uint8_t a = LogicalW2(e, w, j), b = LogicalW2(n, w, j);
			if (a != b) out->push_back({w, 2, static_cast<uint32_t>(j), static_cast<uint8_t>(a ^ b), a});
		}
	}
	for (auto& d: *out) d.want &= d.mask;
	return true;
}
int FlagDiffBits(const std::vector<FlagDiff>& v) {
	int n = 0;
	for (const auto& d: v) n += std::popcount(d.mask);
	return n;
}
std::string ListDiffs(const std::vector<FlagDiff>& v, int max_n) {
	std::string out;
	int         n = 0;
	for (const auto& d: v)
		for (int k = 0; k < 8; k++)
			if ((d.mask >> k) & 1) {
				if (n++ >= max_n) continue;
				out += d.world == 0 ? " " : " m" + std::to_string(d.world) + (d.win == 2 ? "b:" : ":");
				out += std::to_string(d.Flag(k)) + ":" + std::to_string((d.want >> k) & 1) + "->" + std::to_string(((d.want >> k) & 1) ^ 1); // entrada->ahora
			}
	return n > max_n ? out + " ... (" + std::to_string(n) + ")" : out;
}
// The flags of entry put back where the game keeps them NOW (game thread): world w's copy, and also its window if w is
// the loaded world (as ApplyLocal). Returns the bits written, -1 failed.
int RestoreFlags(const std::vector<FlagDiff>& v) {
	using namespace std::chrono_literals;
	if (v.empty()) return 0;
	struct Out {
		std::atomic<int> done {0};
		int              n = 0;
	};
	auto out = std::make_shared<Out>();
	if (!Inv::Post([out, v] {
		    const uint64_t bits = Rd64(RandoTrofeos::kFlagsPtr);
		    uint8_t        cur  = 0;
		    if (bits < 0x10000 || !Gr(bits + 0x3cd3, &cur, 1)) {
			    out->done = -1;
			    return;
		    }
		    const auto put = [](uint64_t a, uint8_t mask, uint8_t want) {
			    auto* p = reinterpret_cast<volatile uint8_t*>(a);
			    *p      = static_cast<uint8_t>((*p & ~mask) | want);
		    };
		    for (const auto& d: v) {
			    if (d.world == 0) {
				    put(bits + d.byte, d.mask, d.want);
			    } else if (d.win == 1) {
				    put(bits + kCopy1 + kWin1 * (d.world - 1u) + d.byte, d.mask, d.want);
				    if (d.world == cur) put(bits + d.byte, d.mask, d.want);
			    } else {
				    put(bits + 0x2b1c + kWin2 * (d.world - 1u) + d.byte, d.mask, d.want);
				    if (d.world == cur) put(bits + kWin2At + d.byte, d.mask, d.want);
			    }
			    out->n += std::popcount(d.mask);
		    }
		    out->done = 1;
	    }))
		return -1;
	for (int i = 0; i < 100 && out->done.load() == 0; i++) std::this_thread::sleep_for(20ms);
	return out->done.load() == 1 ? out->n : -1;
}
// The character's own "no dead" bit (FUN_00325890: HP kept at 1), set on the game thread (a level load clears it).
void PostNoDead() {
	if (g_nodead_posted.exchange(true)) return;
	if (!Inv::Post([] {
		    const uint64_t chr = PlayerChr();
		    if (chr != 0) *reinterpret_cast<volatile uint32_t*>(chr + 0x580) = *reinterpret_cast<volatile uint32_t*>(chr + 0x580) | 0x10u;
		    g_nodead_posted = false;
	    }))
		g_nodead_posted = false;
}
// The game's own debug save of the state now (cp11_gameSave), waited for (the file written and settled).
// (brsave1) Ghidra (01.007.000): FUN_002ecf10 (cp11_gameSave_command) takes the path as it is (FUN_0082df60 ->
// FUN_0082d720: '\\' -> '/', lower case, no prefix for "/temp0/..."), BP_SaveGameData FUN_002ed330 refuses ("Cannot save
// player when no player exists or the player is not in their own world!") unless ChrInsMan *(0x27cf378) and its player
// +0x258 exist and WorldMap *(0x27bf378) +0xb9a is set (FUN_002f2280(1) after a load, FUN_002f2120 clears it), then the
// serializer (*(0x278e338) vtable +0x30 FUN_00894920) must give 1, then FUN_0082ead0 -> FUN_0082ff00(path, 2) ->
// sceKernelOpen(path, O_WRONLY|O_CREAT|O_TRUNC, 0777) writes it, synchronously, inside the command (FUN_0081a990
// returns 0 ok / 3 failed). Each step's outcome is logged, so a failure says which one.
bool SnapshotNow(std::string* err) {
	using namespace std::chrono_literals;
	std::error_code ec;
	const auto      host = SnapHost();
	const auto      abs  = fs::absolute(host, ec);
	fs::remove(host, ec);
	{
		fs::path txt = host;
		txt += ".txt";
		fs::remove(txt, ec);
	}
	// The game's own gates (BP_SaveGameData), read before asking.
	const uint64_t chrman = Rd64(kEb + 0x27cf378), player = chrman ? Rd64(chrman + 0x258) : 0, wmap = Rd64(kEb + 0x27bf378);
	uint8_t        own    = 0;
	const bool     own_ok = wmap != 0 && Gr(wmap + 0xb9a, &own, 1);
	std::printf("[bossrush] cp11_gameSave: fichero %s (en el PC: %s); el juego: jugador %s, mundo propio (WorldMap+0xb9a) %s\n", kSnapGuest,
	            U8Path(abs.empty() ? host : abs).c_str(), player ? "si" : "NO", own_ok ? (own ? "si" : "NO") : "no leido");
	std::fflush(stdout);
	if (player == 0 || (own_ok && own == 0)) {
		*err = player == 0 ? "el juego no tiene jugador ahora (no guarda)" : "el juego no permite guardar ahora (no estás en tu propio mundo)";
		return false;
	}
	const uint64_t runs = Loader::DemonsSoulsWarp::CommandsRun();
	if (!Loader::DemonsSoulsWarp::QueueCommand(std::string("+cp11_gameSave ") + kSnapGuest)) {
		*err = "cp11_gameSave no disponible en esta versión";
		return false;
	}
	const auto t0  = std::chrono::steady_clock::now();
	const auto ms  = [&] { return static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count()); };
	bool       ran = false;
	int        res = -2;
	uintmax_t  last = 0;
	for (int i = 0; i < 80; i++) { // 8 s
		std::this_thread::sleep_for(100ms);
		if (!ran && Loader::DemonsSoulsWarp::CommandsRun() != runs) {
			ran = true;
			res = Loader::DemonsSoulsWarp::LastCommandResult();
			std::printf("[bossrush] cp11_gameSave ejecutado por el juego a los %lld ms: resultado %d (0 bien, 3 fallo del juego)\n", ms(), res);
			std::fflush(stdout);
			if (res != 0) break; // (the handler ran and failed: no file will come)
		}
		const bool      there = fs::exists(host, ec);
		const uintmax_t size  = there ? fs::file_size(host, ec) : 0;
		if (size > 1024 && size == last) {
			std::printf("[bossrush] estado guardado por el juego (cp11_gameSave): %s, %ju bytes, %lld ms\n", U8Path(host).c_str(), size, ms());
			std::fflush(stdout);
			return true;
		}
		last = size;
	}
	// Why not: what is in the folder (a file under another name says the argument was cut).
	const bool      there = fs::exists(host, ec);
	const uintmax_t size  = there ? fs::file_size(host, ec) : 0;
	std::string     seen;
	for (const auto& e: fs::directory_iterator(host.parent_path(), ec)) {
		if (seen.size() > 300) break;
		std::error_code ec2;
		seen += " " + U8Path(e.path().filename()) + "(" + std::to_string(e.is_regular_file(ec2) ? e.file_size(ec2) : 0) + ")";
	}
	std::printf("[bossrush] cp11_gameSave SIN fichero tras %lld ms: comando %s (resultado %d), %s existe %s (%ju bytes); en %s:%s\n", ms(),
	            ran ? "ejecutado" : "NO ejecutado (el juego no leyo la cola)", res, U8Path(host).c_str(), there ? "si" : "no", size,
	            U8Path(host.parent_path()).c_str(), seen.empty() ? " (vacio o no existe)" : seen.c_str());
	std::fflush(stdout);
	if (!ran) *err = "el juego no ejecutó cp11_gameSave en 8 s";
	else if (res != 0) *err = "el juego rechazó guardar (cp11_gameSave resultado " + std::to_string(res) + ")";
	else *err = "el juego no guardó su estado (cp11_gameSave: " + U8Path(host) + ")";
	return false;
}

// ---- (bossrush-allant) King Allant's travel (br-allant2 22/12: ON by default; KYTY_BOSSRUSH_ALLANT=0 leaves him out) ----
// Ghidra (eboot 01.007.000) and the game's own m01.luabnd (m01_00_00_00.lua, Bluepoint's port of the PS3 script):
//  - The boss: the activity table (FUN_006561a0, record 0x282d890 "Allant", flag at +0x38 = 16952, boss bit +0x20 = 1,
//    area +0x24 = 1: the Nexus) is the 17th boss; every other boss record (+0x20 = 1) already has its travel. The fight
//    is in the Nexus map itself (m01_00_00_00, MAPUID 0x01000000), far below the stone pillar: the MSB's
//    c4000_0015 (event entity 821, "the demon that guards the Demon's Soul") at 10.05 -588.12 -265.62.
//  - The game's way there: OnEvent_42_2 (the keystone 1140 at the top, offered only once flag 40 "the jump down to the
//    last boss" is set and 70 "last boss dead" is not) runs proxy:WarpNextStage(1, 0, 0, 0, 2101): the Lua proxy
//    FUN_00216300 -> FUN_002f0fd0(MAPUID 0x01000000) (WorldMap *(0x27bf378) +0xc), FUN_002ed9b0(2101) (the init-pos
//    event, +0x90; +0x94 the last one, read by GetLastPlayerInitPosEventId FUN_002f1080), FUN_002f1110(1) (+0x8: the
//    stage change). 2101 = MSB c0000_0024 at 8.89 -578.61 -109.11, the bottom of the stone pillar (2100 the top,
//    2102 "inside the Old One", used only after the boss is dead). cp11_loadLevel cannot reach it: FUN_01471e30(0, 1)
//    gives the Nexus with no init pos (-1, the top).
//  - The flags the map's Initialize reads (Nexus block-local, < 0xc80: the current block's bits at bits[flag >> 3]
//    (FUN_002a7550 / FUN_002a7400, Lua SetEventFlag proxy FUN_00216ca0), the other blocks' at bits + 0x8d0 +
//    400 * (block - 1), the current block at bits + 0x3cd3 (FUN_002a7460)): 40 false -> the boss is invalidated
//    (InvalidCharactor 821) and the way down has no collision; 39 false with the 5 areas cleared -> the release
//    cutscene; 60 -> the Old One's cutscene; 70 true -> the boss dead. 61 (fog), 72 / 73 (voices), 422 (the fight's
//    start, region 2061: EnableLogic 821, the boss bar) are reset by the script itself while 70 is false.
//  - So: (1) the Nexus loaded the usual way (cp11_loadLevel 0 1) if the player is not there; (2) on the game thread,
//    in the Nexus: 39, 40, 60 on, 70 / 62 / 61 / 422 / 72 / 73 off, in the current area and in the Nexus block's own
//    copy; (3) the game's WarpNextStage(1, 0, 0, 0, 2101) (FUN_00216300 itself, with the guards cp11_loadLevel uses:
//    PlayerGameData and the player's ChrIns present); (4) the boss found by its event entity 821 (ChrInsMan
//    *(0x27cf378): sorted {id, index} pairs at +0x200, count +0x1f8, ChrIns array +0x18, size +0x20: FUN_00350930,
//    the lookup FUN_001f8f60 makes for ids < 10000) and the player put 10 m from it. The way back is the usual one
//    (cp11_gameLoad: all the flag areas, the Nexus block's copy included, come back from the save).
constexpr uint32_t kAllantFlag   = 16952;
constexpr uint32_t kNexusUid     = 0x01000000;
constexpr int32_t  kAllantEntity = 821;
bool AllantTravel() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_BOSSRUSH_ALLANT");
		const bool  b = !(v != nullptr && v[0] == '0'); // (br-allant2) on by default
		std::printf("[bossrush] viaje al Rey Allant: %s\n", b ? "ENCENDIDO (por defecto; KYTY_BOSSRUSH_ALLANT=0 lo quita)" : "apagado (KYTY_BOSSRUSH_ALLANT=0)");
		std::fflush(stdout);
		return b;
	}();
	return on;
}
// (br-allant2) The game's ending can not start from the Boss Rush. From the scripts (m01_00_00_00.lua, all the calls of the
// 60 scripts) and Ghidra (01.007.000):
//  - 821 dead -> OnEvent_70: flags 70 and 16952, nothing else happens by itself. The ending is a chain the player walks:
//    talk to him (9054) -> 450 -> stand by the corpse (region 2082) -> OnEvent_71 (cinematic "the heroine prays") ->
//    OnEvent_71_RemoFinish registers 80 (the Maiden killed) and 81 (the action at region 2010, the boss's own door). Only
//    OnEvent_80 / OnEvent_81_2 call SetClearState + AddClearCount (FUN_00445370: GDM +0x68 / +0x6c, +0x70 = New Game+) and
//    RequestEnding; flags 9998 / 9997 restart those cinematics at the next load of the Nexus.
//  - OnEvent_71 returns at once if flag 71 is on. So: 71 (and 80 / 81 / 9997 / 9998) OFF before the load (with 71 on,
//    Initialize registers 80 / 81 itself: a save that had seen that cinematic would offer the ending at the boss's door),
//    and 71 ON once loaded: the chain is closed by the game's own check and 80 / 81 are never registered.
//  - Watched anyway 4 times a second (EndingSeen) and compared after the way back (State::clear): the save loader
//    (FUN_00027550) puts GDM +0x68..+0x74 back from the file; different: the safe path (the copy, the game closes).
constexpr uint32_t kEndingFlags[] = {80, 81, 9997, 9998};
constexpr uint32_t kAllantOwn[]   = {39, 40, 60, 70, 71, 80, 81, 141, 9997, 9998}; // AllantGo's and the ending's (the way back)
bool NexusFlagNow(uint32_t f, int* out) { // the Nexus loaded: its flags are in the windows (FUN_002a7230)
	const uint64_t bits = Rd64(RandoTrofeos::kFlagsPtr);
	uint8_t        b    = 0;
	if (bits < 0x10000 || !Gr(bits + (f >> 3u), &b, 1)) return false;
	*out = (b >> (f & 7u)) & 1;
	return true;
}
const char* EndingSeen() { // nullptr: nothing of the ending
	if (MapUid() == kNexusUid)
		for (const uint32_t f: kEndingFlags)
			if (int v = 0; NexusFlagNow(f, &v) && v == 1) return "bandera del final puesta (80/81/9997/9998)";
	const uint64_t gdm = Rd64(kEb + 0x27e6948);
	int32_t        c[4] {};
	if (gdm != 0 && g_entry.clear[2] >= 0 && Gr(gdm + 0x68, c, sizeof(c)) && std::memcmp(c, g_entry.clear, sizeof(c)) != 0) return "cuenta de finales / New Game+ cambiada";
	return nullptr;
}
bool CanTravel(const Boss& b) { return b.world != 0 || (b.flag == kAllantFlag && AllantTravel()); }

// ---- (bossrush-lista) Completed in the Boss Rush: the list's green / red, its percentage, the gold trophy ----
// "Completed" = defeated INSIDE a rush (Tick's "JEFE DERROTADO"), kept in _SaveData\port-bossrush-completados.ini
// (ds-bossrush.h, outside the game's save). Only the bosses with a travel count (CanTravel): all 17 (br-allant2); with
// KYTY_BOSSRUSH_ALLANT=0 King Allant has no way there, so he is listed "(sin viaje)" and left out of the percentage and
// the trophy (16). The file only adds: what was completed before stays, and a trophy already earned too.
const std::vector<uint32_t>& Done() { // (g_m held)
	if (!g_done_read) {
		g_done_read = true;
		g_done      = BR::ReadCompleted(Root());
		std::printf("[bossrush] completados leidos: %zu jefe(s) (%s)\n", g_done.size(), U8Path(BR::CompletedFile(Root())).c_str());
		std::fflush(stdout);
	}
	return g_done;
}
bool IsDone(uint32_t flag) { // (g_m held)
	const auto& d = Done();
	return std::find(d.begin(), d.end(), flag) != d.end();
}
void Progress(int* done, int* total) { // (g_m held) the bosses with a travel, and those of them completed
	*done = *total = 0;
	for (const auto& b: kBosses) {
		if (!CanTravel(b)) continue;
		(*total)++;
		if (IsDone(b.flag)) (*done)++;
	}
}
void MarkCompleted(const Boss& b) { // (g_m held)
	(void)Done();
	bool       added = false;
	const bool ok    = BR::AddCompleted(Root(), b.flag, &added);
	if (ok && added) g_done.push_back(b.flag);
	int d = 0, t = 0;
	Progress(&d, &t);
	std::printf("[bossrush] COMPLETADO en el Boss Rush: %s (bandera %u)%s - %d/%d jefes (%d %%)\n", b.name, b.flag,
	            !ok ? " - NO se pudo escribir port-bossrush-completados.ini" : added ? "" : " (ya lo estaba)", d, t, t > 0 ? d * 100 / t : 0);
	std::fflush(stdout);
}
// The gold trophy: given when every boss with a travel is completed (Libs::Trophy::Unlock: once, its popup, F2 > Ver
// trofeos); else only whether it is earned is read. A worker thread (the trophy module may read its package). g_m NOT held.
void CheckTrophy() {
	int d = 0, t = 0;
	{
		std::lock_guard lock(g_m);
		Progress(&d, &t);
	}
	if (g_trophy_busy.exchange(true)) return;
	std::thread([d, t] {
		if (t > 0 && d >= t) {
			int        plat = -1;
			const bool now  = Libs::Trophy::Unlock(Libs::Trophy::kBossRushTrophyId, &plat);
			g_trophy_have   = 1;
			std::printf("[bossrush] TROFEO Boss Rush (oro): %s (%d/%d jefes completados)\n", now ? "CONSEGUIDO" : "ya lo tenias", d, t);
			std::fflush(stdout);
		} else {
			g_trophy_have = Libs::Trophy::IsUnlocked(Libs::Trophy::kBossRushTrophyId) ? 1 : 0;
		}
		g_trophy_busy = false;
		Bump();
	}).detach();
}
// The character with this event entity id (FUN_00350930's table), 0 none.
uint64_t ChrByEntity(int32_t id) {
	const uint64_t man = Rd64(kEb + 0x27cf378);
	if (man == 0) return 0;
	const int32_t  n = Rd32s(man + 0x1f8), size = Rd32s(man + 0x20);
	const uint64_t pairs = Rd64(man + 0x200), arr = Rd64(man + 0x18);
	for (int32_t i = 0; i < n && i < 8192 && pairs != 0 && arr != 0; i++) {
		int32_t e[2] {};
		if (!Libs::LibKernel::Memory::NativeGuardedRead(e, reinterpret_cast<const void*>(pairs + 8u * static_cast<uint64_t>(i)), 8)) return 0;
		if (e[0] == id) return static_cast<uint32_t>(e[1]) < static_cast<uint32_t>(size) ? Rd64(arr + 8u * static_cast<uint64_t>(static_cast<uint32_t>(e[1]))) : 0;
	}
	return 0;
}
// A level load seen through: the player's place unreadable, then readable again (false: nothing happened in 10 s or
// no end in 60 s).
bool WaitLoad() {
	using namespace std::chrono_literals;
	float xyz[3] {}, yaw = 0;
	bool  gone = false;
	for (int i = 0; i < 600; i++) {
		const bool here = Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw);
		if (!here) gone = true;
		if (gone && here) return true;
		if (i == 100 && !gone) return false;
		std::this_thread::sleep_for(100ms);
	}
	return false;
}
// Steps (1) to (3) above; true once the player stands in the lower Nexus. Logged.
bool AllantGo() {
	using namespace std::chrono_literals;
	g_allant_in = true;
	if (MapUid() != kNexusUid) {
		const char* cmd = "+cp11_loadLevel 0 1 forceReload=true unlockArchstones=false";
		std::printf("[bossrush] Rey Allant: primero al Nexo (%s)\n", cmd);
		std::fflush(stdout);
		if (!Loader::DemonsSoulsWarp::QueueCommand(cmd) || !WaitLoad()) return false;
		std::this_thread::sleep_for(3s);
	}
	if (MapUid() != kNexusUid) {
		std::printf("[bossrush] Rey Allant: no estoy en el Nexo (mapa 0x%08x)\n", MapUid());
		return false;
	}
	static constexpr uint8_t kWarpNextStage[12] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x56, 0x53, 0x48, 0x83, 0xec, 0x10, 0x4c};
	auto done = std::make_shared<std::atomic<int>>(0), block = std::make_shared<std::atomic<int>>(-1); // (outlive a late job)
	Inv::Post([done, block] {
		const uint64_t bits = Rd64(RandoTrofeos::kFlagsPtr), gdm = Rd64(kEb + 0x27e6948), man = Rd64(kEb + 0x27cf378);
		uint8_t        code[sizeof(kWarpNextStage)] {}, b = 0;
		if (bits < 0x10000 || gdm == 0 || Rd64(gdm + 0x10) == 0 || man == 0 || Rd64(man + 0x258) == 0 || MapUid() != kNexusUid ||
		    !Gr(kEb + 0x216300, code, sizeof(code)) || std::memcmp(code, kWarpNextStage, sizeof(code)) != 0 || !Gr(bits + 0x3cd3, &b, 1)) {
			*done = -1;
			return;
		}
		*block = b;
		const auto put = [bits, b](uint32_t f, bool on) {
			for (int area = 0; area < 2; area++) {
				if (area == 1 && (b < 1 || b > 8)) break;
				auto* p = reinterpret_cast<volatile uint8_t*>(bits + (area == 0 ? 0 : 0x8d0 + 400u * (b - 1u)) + (f >> 3u));
				*p      = static_cast<uint8_t>(on ? (*p | (1u << (f & 7u))) : (*p & ~(1u << (f & 7u))));
			}
		};
		for (const uint32_t f: {39u, 40u, 60u}) put(f, true);
		for (const uint32_t f: {70u, 62u, 61u, 422u, 72u, 73u}) put(f, false);
		for (const uint32_t f: {71u, 80u, 81u, 450u}) put(f, false); // (br-allant2) the ending's chain, as for a boss never reached
		for (const uint32_t f: {9997u, 9998u}) // (the second window and its copy)
			for (const uint32_t at: {DsBossVictoria::LoadedAt(f), DsBossVictoria::CopyAt(1, f)}) {
				auto* p = reinterpret_cast<volatile uint8_t*>(bits + at);
				*p      = static_cast<uint8_t>(*p & ~(1u << (f & 7u)));
			}
		using WarpNextStage = uint64_t(KYTY_SYSV_ABI*)(uint64_t proxy, int area, int block, int x, int y, int init_pos);
		reinterpret_cast<WarpNextStage>(kEb + 0x216300)(0, 1, 0, 0, 0, 2101); // (the proxy argument is not read)
		*done = 1;
	});
	for (int i = 0; i < 50 && done->load() == 0; i++) std::this_thread::sleep_for(100ms);
	std::printf("[bossrush] Rey Allant: banderas del Nexo (bloque %d) 39/40/60 a 1, 70/62/61/422/72/73 y las del final 71/80/81/450/9997/9998 a 0 y WarpNextStage(1,0,0,0,2101): %s\n",
	            block->load(), done->load() == 1 ? "hecho" : "FALLO");
	std::fflush(stdout);
	if (done->load() != 1 || !WaitLoad()) return false;
	std::this_thread::sleep_for(2s);
	float xyz[3] {}, yaw = 0;
	const bool here = Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw);
	std::printf("[bossrush] Rey Allant: en el mapa 0x%08x, jugador en %.1f %.1f %.1f (abajo del pilar: y < -500)\n", MapUid(), xyz[0], xyz[1], xyz[2]);
	std::fflush(stdout);
	if (!here || MapUid() != kNexusUid || xyz[1] >= -500.0f) return false;
	// (br-allant2) The lock on the ending: flag 71 on now that Initialize ran with it off (OnEvent_71 returns). Not read back:
	// no fight (the caller goes home).
	auto lock71 = std::make_shared<std::atomic<int>>(0);
	Inv::Post([lock71] {
		const uint64_t bits = Rd64(RandoTrofeos::kFlagsPtr);
		uint8_t        b    = 0;
		if (bits < 0x10000 || MapUid() != kNexusUid || !Gr(bits + 0x3cd3, &b, 1) || b != 1) {
			*lock71 = -1;
			return;
		}
		constexpr uint8_t m = 1u << (71u & 7u);
		for (const uint32_t at: {DsBossVictoria::LoadedAt(71), DsBossVictoria::CopyAt(1, 71)}) {
			auto* p = reinterpret_cast<volatile uint8_t*>(bits + at);
			*p      = static_cast<uint8_t>(*p | m);
		}
		*lock71 = 1;
	});
	for (int i = 0; i < 50 && lock71->load() == 0; i++) std::this_thread::sleep_for(100ms);
	int        v71    = -1;
	const char* seen  = EndingSeen();
	const bool locked = lock71->load() == 1 && NexusFlagNow(71, &v71) && v71 == 1 && seen == nullptr;
	std::printf("[bossrush] Rey Allant: final del juego CERRADO (bandera 71 a 1 tras cargar, leida %d; 80/81/9997/9998 y New Game+: %s): %s\n", v71,
	            seen ? seen : "sin tocar", locked ? "hecho" : "FALLO: no hay combate, vuelta a casa");
	std::fflush(stdout);
	return locked;
}

// ---- Travel (=2) ----
// (brpos1) Each boss is reached with the game's own archstone warp to a player start INSIDE its arena, and found by its
// event entity, never by its strength. Ghidra (eboot 01.007.000) and the game's own scripts / maps:
//  - The warp: the Lua proxy WarpNextStage FUN_00216300(proxy, area, block, x, y, init_pos): MAPUID = area << 24 |
//    block << 16 | x << 8 | y -> FUN_002f0fd0 (WorldMap *(0x27bf378) +0xc), FUN_002ed9b0(init_pos) (+0x90), FUN_002f1110(1)
//    (+0x8: the stage change the game makes on its next frames), PlayerGameData *(*(0x27e6948)+0x10) +0x94 refreshed.
//    It is what the archstones run (global_event.lua BP_WarpToSelectedSlot: proxy:WarpNextStage(mArea, mSection, 0, 0,
//    mEventId) from the table gBPWarpSpots, called in any area). The boss of a sub-area is followed by the archstone of
//    the next one, and that archstone's player start (MSB part type 4, model c0000, event entity 99x) stands in the boss's
//    own arena (it is where the stone appears when the boss dies): e.g. m02_00_00_00.msb c0000_0006 (entity 998) at
//    17.50 30.46 5.90, 9 m from the Phalanx core c5001_0000 (entity 800) at 17.50 30.46 -3.21. Every pair below comes
//    from the MSBs (dvdroot/map/mapstudio/m0A_0B_00_00.msb) and gBPWarpSpots (same area / section / entity).
//  - The boss entities: the maps' Lua proxy:OnCharacterDead(<defeated flag>, <entity>, ...) (m0A_0B_00_00.lua): the
//    entity whose death sets the flag. Maneater: two (807 and 817; 5251 once both are dead, m04_01_00_00.lua).
//  - cp11_loadLevel W L (the old way) gives the init pos -1: the sub-area's own start (1-1: c0000_0001, 163 m from the
//    Phalanx), and Boletaria's 4 MSBs are one scene (all its strong characters are loaded at once): the old "strongest
//    character" was a random one (vida 6102 en 84.3 72.7 140.8 for both Phalanx and Tower Knight).
//  - The character by event entity: ChrByEntity (FUN_00350930's table, see AllantGo). HP chr+0x710 (0: dead).
struct Arena {
	int     area, sect;    // WarpNextStage's area / block (the MSB m0A_0B)
	int32_t spawn;         // the player start's event entity (init_pos)
	int32_t ent, ent2;     // the boss's event entities (-1 none)
	float   sp[3], bp[3];  // the player start and the boss in the MSB
	const char* msb;
};
constexpr Arena kArenas[] = {
	{2, 0, 998, 800, -1, {17.50f, 30.46f, 5.90f}, {17.50f, 30.46f, -3.21f}, "m02_00_00_00"},        // Falange
	{2, 1, 997, 801, -1, {17.25f, 48.58f, 455.50f}, {15.57f, 48.16f, 440.00f}, "m02_01_00_00"},     // Caballero de la Torre
	{2, 2, 996, 802, -1, {-110.75f, 90.24f, 734.50f}, {-114.00f, 90.50f, 731.76f}, "m02_02_00_00"}, // Penetrador
	{2, 3, 995, 821, -1, {-7.00f, 210.30f, 953.50f}, {-11.00f, 210.30f, 950.00f}, "m02_03_00_00"},  // Falso Rey
	{6, 0, 998, 810, -1, {176.60f, 0.00f, 108.38f}, {177.00f, 0.00f, 124.00f}, "m06_00_00_00"},     // Araña Acorazada
	{6, 1, 997, 811, -1, {139.53f, -83.00f, -81.45f}, {138.61f, -83.45f, -74.78f}, "m06_01_00_00"}, // Acechador de Fuego
	{6, 2, 996, 825, -1, {129.79f, -104.36f, -230.99f}, {130.73f, -161.95f, -275.38f}, "m06_02_00_00"}, // Dios Dragón
	{4, 0, 998, 806, -1, {252.00f, 68.27f, -91.00f}, {241.32f, -8.33f, -90.71f}, "m04_00_00_00"},   // Ídolo Necio (brsync: block 0, see below)
	{4, 1, 997, 807, 817, {555.50f, 159.09f, -159.91f}, {505.50f, 158.66f, -160.00f}, "m04_01_00_00"}, // Devorahombres
	{4, 2, 996, 828, -1, {585.19f, 205.34f, -163.01f}, {580.00f, 205.44f, -160.00f}, "m04_02_00_00"}, // Viejo Monje
	{3, 1, 997, 804, -1, {-6.20f, 80.05f, -463.92f}, {-7.13f, 80.81f, -461.00f}, "m03_01_00_00"},   // Juez
	{3, 2, 996, 805, -1, {-5.62f, 5.43f, -435.22f}, {-5.01f, 5.43f, -430.82f}, "m03_02_00_00"},     // Viejo Héroe
	{3, 3, 995, 822, -1, {-122.51f, -3.86f, -495.53f}, {-120.75f, 140.00f, -689.11f}, "m03_03_00_00"}, // Rey de las Tormentas
	{5, 0, 998, 808, -1, {16.30f, -1.69f, -45.00f}, {5.98f, -1.23f, -26.47f}, "m05_00_00_00"},      // Monstruo Sanguijuela
	{5, 1, 997, 809, -1, {96.70f, -28.93f, -462.06f}, {97.44f, -28.60f, -435.93f}, "m05_01_00_00"}, // Coloso Sucio
	{5, 2, 996, 824, -1, {228.00f, -70.80f, -461.00f}, {230.10f, -69.90f, -459.43f}, "m05_02_00_00"}, // Doncella Astraea
	{1, 0, 2101, 821, -1, {8.89f, -578.61f, -109.11f}, {10.05f, -588.12f, -265.62f}, "m01_00_00_00"}, // Rey Allant (AllantGo)
};
static_assert(sizeof(kArenas) / sizeof(kArenas[0]) == sizeof(kBosses) / sizeof(kBosses[0]), "one arena per boss");
// (brsync) Every row's area / block is its MSB's m0A_0B: the boss, its fog door (kFog) and its start are in that MSB, so
// the MAPUID the game reads after the warp (MapUid) is the boss's own section. The Fool's Idol had (4, 1, 998): 998 is
// the archstone of 4-2 (global_event.lua gBPWarpSpots[11] = {4, 1, 998}), a start that stands in m04_00_00_00.msb
// (c0000_0001, 252.00 68.27 -91.00, 77 m above the arena: the top of the Idol's area), so the game loaded the right world
// with the section of 4-2 (log: "mapa 0x04010000"). Ghidra (01.007.000): the warp's level load FUN_00781f50 picks the
// files from the AREA alone (areas < 8: "map:/m%02d_00_00_00/m%02d_00_00_00.arealoadlist"; one scene per world, the log's
// "Scene: m04_00_00_00" for the Idol, the Maneater and the Old Monk alike) and the start is found by its event entity
// (FUN_002ed9b0: WorldMap +0x90; FUN_002ed960 read by FUN_00781f50 / FUN_007823d0), never by the block: (4, 0, 998) is
// the same load and the same place, with the Idol's section 0x04000000. The arena itself is reached at its fog door
// (PutAtFog): no player start of m04_00 stands inside it (999 is the 4-1 start, 245 m away).
constexpr int Digit2(const char* s) { return (s[0] - '0') * 10 + (s[1] - '0'); }
constexpr bool ArenasMatchMsb() {
	for (const auto& a: kArenas)
		if (a.msb[0] != 'm' || Digit2(a.msb + 1) != a.area || Digit2(a.msb + 4) != a.sect) return false;
	return true;
}
static_assert(ArenasMatchMsb(), "kArenas: area / block must be the MSB's m0A_0B");
// (brvivo) A boss defeated in the save must start its fight as if it never was. The maps' Lua (m0A_0B_00_00.lua /
// _eventboss.lua, the game's own luabnd) reads, in Initialize_* (run on every load of the map: FUN_002a6890 queues
// "Initialize_%hS" and "EventBoss_Initialize_%hS"), the boss's defeated flag (global, cleared by TravelWorker) and a
// few flags of the map's own block (< 0xc80: FUN_002a7460 writes the current block's at bits[flag >> 3] when block ==
// byte bits+0x3cd3, else its copy at bits + 0x8d0 + 400 * (block - 1); cp11_gameLoad's FUN_002a7ad0 reloads both
// areas and that byte from the save). Every boss's logic is off at load (EnableLogic(<boss>, false)) and turned on by
// its fight-start event. Where that event depends on an intro cutscene flag that the script does NOT reset itself
// while the boss lives (SingleReset), a cutscene already seen (flag 1, always the case once the boss was killed)
// changes the start to "region entered + the fog's ANIMEID_WALK_LONG ended" (OnChrAnimEnd), which never comes when the
// player arrives inside the arena: the boss stays idle. With the flag 0 the start is the cutscene's end, the state of
// a boss never reached (Tower Knight / Penetrator / False King, 5498d4f: they fought). The table (flag, value "never
// reached"): Tower Knight m02_01 584 (OnEvent_585 via REMO_FINISH of 584); Penetrator m02_02 1036 (OnEvent_1037);
// False King m02_03 1540, 1545 (OnEvent_1572 via REMO_FINISH of 1545); Leechmonger m05_00 162 (OnEvent_163, 163 reset
// by the script); Flamelurker m06_01 522 (OnEvent_523). The others need nothing: Judge 641, Old Hero 4897, Maneater
// 525, Dirty Colossus 537, Astraea 1033, Armor Spider 113 start on a region alone; Storm King 1541, Fool's Idol 382,
// Dragon God 6410 / 6411 are SingleReset by their script; Old Monk (m04_02, 1030 / ForceSummon) is left as it is.
struct LocalFlag {
	uint32_t flag;
	bool     on;
};
struct LocalSet {
	int       boss; // kBosses index
	LocalFlag f[2];
	int       n;
};
constexpr LocalSet kLocal[] = {
	{1, {{584, false}}, 1},                  // Caballero de la Torre (m02_01)
	{2, {{1036, false}}, 1},                 // Penetrador (m02_02)
	{3, {{1540, false}, {1545, false}}, 2},  // Falso Rey (m02_03)
	{13, {{162, false}}, 1},                 // Monstruo Sanguijuela (m05_00)
	{5, {{522, false}}, 1},                  // Acechador de Fuego (m06_01)
	// (br-idolo 22/12) Fool's Idol (m04_00): the prisoner who brings her back (entity 500) dead, by the two flags his own death
	// writes (RevivalEnchanterDead_390: 390 and 391). With 390 off her defeated flag 5123 is NEVER written (OnEvent_5123_call)
	// and the church stays empty waiting for the player to leave it. Initialize then takes him out (InvalidCharactor 500) and
	// her souls count. Written before the travel (PrepWorld: one load only); only in the rush's flags, given back on the way home.
	{7, {{390, true}, {391, true}}, 2},      // Ídolo Necio (m04_00)
};
constexpr int kIdol = 7;
// (brvivo) Phalanx: its core and its 38 hoplites (c5001 + Jr 860..897, m02_00_00_00_eventboss.lua) are made at load by
// BossInit_Phalanx -> BossInit_Phalanx3: ForceSetOmissionLevel(800 and each Jr, true, -1) (LuaFunc_NoOmission: not
// updated, not drawn) and EnableLogic false. Only PhalanxStandBy turns them on (SetDoesUpdateByPhalanx(true),
// ForceSetOmissionLevel(.., 0), SetAlwaysDrawForEvent, the Jr's logic), and only OnEvent_110 calls it: the fog door's
// action (OnPlayerActionInRegionAttribute(110, region 2895, HELPID_GO_TO_IN)). Then crossing into region 2887 (box
// 37 x 62 x 1.5 at 17.0 30.1 -9.0, the arena floor) runs OnEvent_114: PhalanxEventStart (EnableLogic 800), the boss bar
// (SetBossGauge 800), BGM. The archstone start 998 (17.5 30.46 5.9) is inside 2887 and behind the boss: the core was
// there (entity 800, HP 1150/1150, 5498d4f's log) but never stood by: "no aparece". So the Phalanx is reached at its fog:
// after the warp to 998 (the map loaded, Initialize run with 4096 = 0), the player is put at the fog door, inside region
// 2895 (box 5.5 x 1.2 x 1.4 at 17.50 30.10 -42.10, MSB m02_00_00_00), facing the arena (+z, yaw 0: the MSB start 998
// rotY 175 faces -z): the game's own "go through the fog" prompt, its own walk in, its own start.
// (brini) EVERY boss the same way: at its fog door, and the game's own "go through the fog" action fired for the player
// (CrossFog below), so the fight starts as in the game (the walk through the fog, the intro cutscene if its flag is 0,
// the start region crossed "just in", EnableLogic, the boss bar, the music). Why: each map's Initialize turns the boss's
// logic off (EnableLogic(<boss>, false)) and only its start event turns it on, and that event is "region JUST entered"
// (Armor Spider 113: OnRegionJustIn 2887; Tower Knight 585: OnRegionJustIn 2886 + OnChrAnimEnd WALK_LONG, or the
// cutscene 584 via OnRegionJustIn 2898) or the fog's own walk: the archstone starts 99x are INSIDE those regions, so
// nothing was ever "just entered" and the boss stood idle with its back turned until hit (build 317e9a6: Tower Knight
// "ACTIVO a los 74.1 s (se movio 0.0 m...)", Armor Spider 13.5 s, both only after a hit).
// The doors, from the maps' own scripts (m0A_0B_00_00.lua / m04_00_00_00_eventboss.lua, Initialize_*: under
// IsCompleteEvent(<defeated flag>) == false, SingleReset(N), OnPlayerActionInRegionAttribute(N, <region>, "OnEvent_N",
// HELPID_GO_TO_IN, ...); N+1 OnPlayerActionInRegion once someone passed) and their MSBs (dvdroot/map/mapstudio,
// POINT_PARAM_ST: +0x14 position, +0x40 the shape (box width x / depth z / height y), +0x48 the event entity). The
// handler turns the player to the point <region> - 4 (TurnCharactor 2891 / 2890 / 2889 / 2888, a cylinder in the
// arena), then the fog's walk (LuaCallStart 4014: ANIMEID_WALK_LONG, the fog's collision off meanwhile).
// boss: region (box, its size), the turn point.
// (brfalso) Reviewed for the 17 against the MSBs (POINT_PARAM_ST, PARTS_PARAM_ST) and the scripts: every region, turn
// point (TurnCharactor(.., region - 4) in each OnEvent_N handler), the fog wall object (o25x1 / o65x1 / o45x1 / ...,
// entity 1993..1999, the one the handler's SetColiEnable turns off) and the start 99x match. The stand point was
// "0.2 m outside the box centre, 0.3 m above the box's bottom"; two things were wrong with it:
//  - The height: the box's bottom is not the floor. Araña (box -0.50, wall 0.00: the log's player at 0.18), Dragon God
//    (-91.00 / -90.45), Astraea (-53.14 / -52.60) and Allant (-589.00 / -588.39) put the player UNDER the floor. Now
//    floor = the fog wall's height (its object or its SFX point; Judge's object is 1.8 m up its wall: its SFX point
//    89.90), never under the box's bottom, and the player 0.3 m above it.
//  - The side: False King (m02_03) has an ELEVATOR behind its door: wall o2541_3000 (1996) at -11.00 207.30 1000.00,
//    region 2892 z 999.74 .. 1000.94, and outside it region 2651 "エレベータ降る　誰もいないか監視します" (elevator
//    descends, watch that nobody is there) at z 1004.21, the elevator windows at y 200.5 / 190.5 / 170.5. The host's
//    Initialize puts the elevator DOWN (SetEventFlag 1630 / 1631 false, PlayLoopAnimation(1620, 0)): the side outside the
//    wall is an empty shaft. The player at z 1000.54 (outside the wall) was pushed out by the wall's collision and fell
//    (log 20261203-012908: y 178.8 / 153.1 / 184.1 at z 1002..1004, then dead). So the False King's crossing starts on
//    the arena side: z 999.25 (step +1.09), between the wall (1000.00) and the cutscene region 2896 (z 997..999, "ボス
//    ポリ劇　発動領域"), on the floor of the door (207.30: wall, its SFX point and the turn point 2888). OnEvent_1570
//    does not check where the player is (only 1631, the elevator moving, and SYSTEM_ID_IGNORE); its walk to 2888
//    (997.00) enters 2896 just in (OnEvent_1540: the cutscene with 1540 / 1545 = 0, kLocal) and 2884 (the arena, z
//    918..998: OnEvent_1572_EnterRegion when 1545 = 1).
struct FogDoor {
	int   boss;
	int   region;
	float box[3], dims[3]; // the region (bottom centre; width x / depth z / height y)
	float to[3];           // the handler's turn point (region - 4): the player faces it
	float floor;           // (brfalso) the floor at the door: the fog wall's height in the MSB (its object / SFX point), never under the box
	float step;            // (brfalso) where to stand along the walk (box centre -> turn point), metres: < 0 outside the wall
};
constexpr FogDoor kFog[] = {
	{0, 2895, {17.50f, 30.10f, -42.10f}, {5.5f, 1.2f, 1.4f}, {17.50f, 30.10f, -35.00f}, 30.10f, -0.20f},        // Falange m02_00, OnEvent_110
	{1, 2894, {16.00f, 47.98f, 422.25f}, {4.0f, 1.1f, 2.0f}, {16.00f, 47.98f, 427.00f}, 48.00f, -0.20f},        // Caballero de la Torre m02_01, 582
	{2, 2893, {-125.55f, 89.70f, 702.05f}, {8.9f, 1.8f, 2.0f}, {-110.00f, 90.00f, 742.00f}, 89.70f, -0.20f},    // Penetrador m02_02, 1034
	{3, 2892, {-10.85f, 207.00f, 1000.34f}, {2.2f, 1.2f, 1.0f}, {-11.00f, 207.30f, 997.00f}, 207.30f, 1.09f},   // Falso Rey m02_03, 1570
	{4, 2895, {177.00f, -0.50f, 171.00f}, {8.0f, 1.0f, 2.0f}, {177.00f, -0.50f, 167.00f}, 0.00f, -0.20f},      // Araña Acorazada m06_00, 111
	{5, 2894, {139.08f, -83.50f, -46.93f}, {30.0f, 1.0f, 2.0f}, {139.08f, -83.50f, -50.45f}, -83.28f, -0.20f},   // Acechador de Fuego m06_01, 520
	{6, 2893, {139.10f, -91.00f, -176.01f}, {9.0f, 2.0f, 2.0f}, {139.39f, -90.44f, -178.75f}, -90.45f, -0.20f},  // Dios Dragón m06_02, 1050
	{7, 2895, {187.72f, -9.00f, -90.75f}, {6.0f, 1.0f, 2.0f}, {193.00f, -9.00f, -90.75f}, -8.96f, -0.20f},      // Ídolo Necio m04_00, 380
	{8, 2894, {457.90f, 153.79f, -159.90f}, {2.0f, 3.0f, 3.0f}, {460.41f, 154.04f, -159.88f}, 154.18f, -0.20f},  // Devorahombres m04_01, 523
	{9, 2893, {571.00f, 205.00f, -160.10f}, {2.0f, 2.0f, 2.0f}, {575.64f, 205.34f, -160.00f}, 205.32f, -0.20f},  // Viejo Monje m04_02, 1031
	{10, 2894, {-5.57f, 89.90f, -445.41f}, {3.3f, 1.0f, 1.0f}, {-5.22f, 89.99f, -450.56f}, 89.90f, -0.20f},     // Juez m03_01, 594
	{11, 2893, {-5.00f, 5.20f, -389.00f}, {1.5f, 1.0f, 1.75f}, {-5.00f, 4.30f, -392.20f}, 5.38f, -0.20f},      // Viejo Héroe m03_02, 1190
	{12, 2892, {-5.29f, 6.50f, -455.46f}, {5.0f, 1.0f, 1.0f}, {-5.12f, 6.75f, -459.60f}, 6.74f, -0.20f},       // Rey de las Tormentas m03_03, 1542
	{13, 2895, {1.25f, 14.75f, 2.05f}, {3.2f, 1.0f, 2.0f}, {1.78f, 14.93f, -2.19f}, 14.76f, -0.20f},            // Monstruo Sanguijuela m05_00, 160
	{14, 2894, {98.52f, -22.22f, -397.31f}, {4.5f, 1.0f, 2.2f}, {96.73f, -23.74f, -402.86f}, -22.22f, -0.20f},   // Coloso Sucio m05_01, 533
	{15, 2893, {124.82f, -53.14f, -475.56f}, {8.0f, 1.5f, 2.0f}, {130.88f, -52.70f, -475.69f}, -52.60f, -0.20f}, // Doncella Astraea m05_02, 1031
	{16, 2895, {9.15f, -589.00f, -248.60f}, {2.5f, 0.8f, 2.0f}, {9.15f, -588.00f, -251.00f}, -588.39f, -0.20f},   // Rey Allant m01_00, 61
};
static_assert(kBosses[kBossCount - 1].flag == kAllantFlag, "King Allant is the last boss");
static_assert(kArenas[7].ent == 806, "kIdol is the Fool's Idol");
static_assert(sizeof(kFog) / sizeof(kFog[0]) == sizeof(kBosses) / sizeof(kBosses[0]), "one fog door per boss");
const FogDoor* FogOf(int b) {
	for (const auto& d: kFog)
		if (d.boss == b) return &d;
	return nullptr;
}
const LocalSet* LocalOf(int b) {
	if (b == kIdol && !Victoria()) return nullptr; // (KYTY_BOSSRUSH_VICTORIA=0: as before)
	for (const auto& s: kLocal)
		if (s.boss == b) return &s;
	return nullptr;
}
float Dist3(const float* a, const float* b) {
	const float dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
	return std::sqrt(dx * dx + dy * dy + dz * dz);
}
// The fight being watched (TravelWorker arms it once the boss stands alive in its arena and its flag reads 0).
std::atomic<int>  g_fight {-1};          // kBosses index, -1 none
std::atomic<bool> g_fight_seen0 {false}; // Tick read the flag at 0 after arming (the base)
std::atomic<int>  g_fight_gen {0};       // (br-victoria) one more each time TravelWorker arms a fight
bool              g_chain = false;       // (g_m) "all in order" chosen: the next boss after a victory
// The boss's state now: 1 dead (every entity HP 0 or gone), 0 alive, -1 unreadable. *pos: the first entity's place.
int BossState(int b, float* pos, int32_t* hp_out) {
	const Arena& a = kArenas[b];
	int          dead = 0, n = 0;
	for (const int32_t id: {a.ent, a.ent2}) {
		if (id < 0) continue;
		n++;
		const uint64_t c = ChrByEntity(id);
		if (c == 0) { dead++; continue; } // (removed by its death event)
		const int32_t hp = Rd32s(c + 0x710);
		if (id == a.ent) {
			if (hp_out != nullptr) *hp_out = hp;
			const uint64_t ctrl = Rd64(c + 0x38), body = ctrl ? Rd64(ctrl + 0x20) : 0;
			if (pos != nullptr && body != 0) Gr(body + 0x20, pos, 12);
		}
		if (hp == 0) dead++;
		else if (hp < 0) return -1;
	}
	return n > 0 && dead == n ? 1 : 0;
}
// The player in the boss's arena: within (start-to-boss + 100 m) of the boss's place in the MSB, in the boss's area.
bool InArena(int b, float* d_out) {
	const Arena& a = kArenas[b];
	float        xyz[3] {}, yaw = 0;
	if (!Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw) || (MapUid() >> 24u) != static_cast<uint32_t>(a.area)) return false;
	const float d = Dist3(xyz, a.bp);
	if (d_out != nullptr) *d_out = d;
	const FogDoor* f = FogOf(b); // (brini) the fight is entered from its fog door (Astraea's is 106 m from her)
	return d <= std::max(Dist3(a.sp, a.bp), f != nullptr ? Dist3(f->box, a.bp) : 0.0f) + 100.0f;
}
// The game's archstone warp (FUN_00216300) on the game thread, with the guards it needs (as AllantGo). false: not run.
bool GameWarp(int area, int sect, int32_t spawn) {
	using namespace std::chrono_literals;
	static constexpr uint8_t kWarpNextStage[12] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x56, 0x53, 0x48, 0x83, 0xec, 0x10, 0x4c};
	auto done = std::make_shared<std::atomic<int>>(0); // (outlives a late job)
	if (!Inv::Post([done, area, sect, spawn] {
		    const uint64_t gdm = Rd64(kEb + 0x27e6948), man = Rd64(kEb + 0x27cf378);
		    uint8_t        code[sizeof(kWarpNextStage)] {};
		    if (gdm == 0 || Rd64(gdm + 0x10) == 0 || man == 0 || Rd64(man + 0x258) == 0 || !Gr(kEb + 0x216300, code, sizeof(code)) ||
		        std::memcmp(code, kWarpNextStage, sizeof(code)) != 0) {
			    *done = -1;
			    return;
		    }
		    using WarpNextStage = uint64_t(KYTY_SYSV_ABI*)(uint64_t proxy, int area, int block, int x, int y, int init_pos);
		    reinterpret_cast<WarpNextStage>(kEb + 0x216300)(0, area, sect, 0, 0, spawn); // (the proxy argument is not read)
		    *done = 1;
	    }))
		return false;
	for (int i = 0; i < 50 && done->load() == 0; i++) std::this_thread::sleep_for(100ms);
	return done->load() == 1;
}
// (br-victoria) The same, asked again if the game did not take it (its thread not ready, no player yet), 3 times 1.5 s apart.
bool GameWarpRetry(int area, int sect, int32_t spawn) {
	using namespace std::chrono_literals;
	for (int i = 1;; i++) {
		const auto t0 = std::chrono::steady_clock::now();
		if (GameWarp(area, sect, spawn)) return true;
		const bool late = std::chrono::steady_clock::now() - t0 > 4s; // (the job still queued: it may run yet, never asked twice)
		if (!Victoria() || i >= 3 || late || g_phase.load() != Phase::Active) return false;
		std::printf("[bossrush] viaje (WarpNextStage %d,%d,%d) no aceptado por el juego: reintento %d de 3\n", area, sect, spawn, i + 1);
		std::fflush(stdout);
		std::this_thread::sleep_for(1500ms);
	}
}
// After the warp: the player standing at the arena's start (area right, alive, within 25 m of it, height steady for
// 1.5 s: on the collision). "" ok, else why.
std::string WaitArena(int b) {
	using namespace std::chrono_literals;
	const Arena& a = kArenas[b];
	float        last_y = 0, xyz[3] {}, yaw = 0;
	int          steady = 0;
	bool         gone   = false;
	for (int i = 0; i < 90 * 4; i++) { // 90 s
		std::this_thread::sleep_for(250ms);
		const uint64_t chr  = PlayerChr();
		const bool     here = chr != 0 && Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw);
		if (!here) gone = true;
		const bool at = here && Rd32s(chr + 0x710) > 0 && (MapUid() >> 24u) == static_cast<uint32_t>(a.area) && Dist3(xyz, a.sp) < 25.0f;
		steady        = at && std::fabs(xyz[1] - last_y) < 0.25f ? steady + 1 : 0;
		last_y        = xyz[1];
		if (steady >= 6) return "";
		if (i == 60 && !gone && !at) {
			char s[96];
			std::snprintf(s, sizeof(s), "el juego no cargó la arena en 15 s (mapa 0x%08x)", MapUid());
			return s;
		}
	}
	char s[160];
	std::snprintf(s, sizeof(s), "el jugador no llegó al punto %d de la arena (mapa 0x%08x, jugador en %.1f %.1f %.1f, a %.1f m del punto)", a.spawn,
	              MapUid(), xyz[0], xyz[1], xyz[2], Dist3(xyz, a.sp));
	return s;
}
// (brvivo) kLocal on the game thread, in the map now loaded (the boss's own block): each flag in the current block's
// bits AND in that block's copy (as AllantGo). Logged before -> after. Returns 1 changed, 0 already so, -1 failed.
int ApplyLocal(int b) {
	using namespace std::chrono_literals;
	const LocalSet* s = LocalOf(b);
	if (s == nullptr) return 0;
	struct Out {
		std::atomic<int> done {0};
		int              block = -1, before[2] {-1, -1}, after[2] {-1, -1};
	};
	auto out = std::make_shared<Out>(); // (outlives a late job)
	Inv::Post([out, s] {
		const uint64_t bits = Rd64(RandoTrofeos::kFlagsPtr);
		uint8_t        blk  = 0;
		if (bits < 0x10000 || !Gr(bits + 0x3cd3, &blk, 1) || blk < 1 || blk > 8) {
			out->block = blk;
			out->done  = -1;
			return;
		}
		out->block = blk;
		for (int i = 0; i < s->n; i++) {
			const uint32_t f = s->f[i].flag;
			auto*          p = reinterpret_cast<volatile uint8_t*>(bits + (f >> 3u));
			auto*          c = reinterpret_cast<volatile uint8_t*>(bits + 0x8d0 + 400u * (blk - 1u) + (f >> 3u));
			const uint8_t  m = static_cast<uint8_t>(1u << (f & 7u));
			out->before[i]   = (*p & m) ? 1 : 0;
			*p               = static_cast<uint8_t>(s->f[i].on ? (*p | m) : (*p & ~m));
			*c               = static_cast<uint8_t>(s->f[i].on ? (*c | m) : (*c & ~m));
			out->after[i]    = (*p & m) ? 1 : 0;
		}
		out->done = 1;
	});
	for (int i = 0; i < 50 && out->done.load() == 0; i++) std::this_thread::sleep_for(100ms);
	std::string list;
	bool        changed = false;
	for (int i = 0; i < s->n; i++) {
		char t[64];
		std::snprintf(t, sizeof(t), "%s%u: %d -> %d", i ? ", " : "", s->f[i].flag, out->before[i], out->after[i]);
		list += t;
		changed |= out->before[i] != out->after[i];
	}
	std::printf("[bossrush] %s: banderas locales del bloque %d (mapa 0x%08x) [%s]: %s\n", kBosses[b].name, out->block, MapUid(), list.c_str(),
	            out->done.load() != 1 ? "FALLO (bloque no leido)" : changed ? "cambiadas: se recarga la arena para que el guion las lea" : "ya estaban bien");
	std::fflush(stdout);
	return out->done.load() != 1 ? -1 : changed ? 1 : 0;
}
// (br-idolo) kLocal written BEFORE the travel, in the copy of the boss's world (bits + 0x8d0 + 400 * (world - 1); also in
// the window if that world is the one loaded): FUN_002a7230 brings that copy to the window on the map change, before
// Initialize_* runs. So the arena is right with its first load (ApplyLocal then only checks it). false: not written (then
// ApplyLocal writes it there and the arena is loaded again, as the others).
bool PrepWorld(int b) {
	const LocalSet* s = LocalOf(b);
	const int       w = kArenas[b].area;
	if (s == nullptr || w < 1 || w > 8) return false;
	struct Out {
		std::atomic<int> done {0};
		int              cur = -1, before[2] {-1, -1};
	};
	auto out = std::make_shared<Out>(); // (outlives a late job)
	if (!Inv::Post([out, s, w] {
		    const uint64_t bits = Rd64(RandoTrofeos::kFlagsPtr);
		    uint8_t        cur  = 0;
		    if (bits < 0x10000 || !Gr(bits + 0x3cd3, &cur, 1)) {
			    out->done = -1;
			    return;
		    }
		    out->cur = cur;
		    for (int i = 0; i < s->n; i++) {
			    const uint32_t f = s->f[i].flag;
			    const uint8_t  m = static_cast<uint8_t>(1u << (f & 7u));
			    const auto     put = [&](uint64_t a) {
				    auto* p = reinterpret_cast<volatile uint8_t*>(a);
				    if (out->before[i] < 0) out->before[i] = (*p & m) ? 1 : 0;
				    *p = static_cast<uint8_t>(s->f[i].on ? (*p | m) : (*p & ~m));
			    };
			    if (cur == w) put(bits + DsBossVictoria::LoadedAt(f));
			    put(bits + DsBossVictoria::CopyAt(w, f));
		    }
		    out->done = 1;
	    }))
		return false;
	using namespace std::chrono_literals;
	for (int i = 0; i < 50 && out->done.load() == 0; i++) std::this_thread::sleep_for(100ms);
	const bool  ok = out->done.load() == 1;
	std::string list;
	for (int i = 0; ok && i < s->n; i++) list += " " + std::to_string(s->f[i].flag) + ": " + std::to_string(out->before[i]) + " -> " + (s->f[i].on ? "1" : "0");
	std::printf("[bossrush] %s: banderas del mundo %d antes del viaje:%s (mundo cargado %d)%s\n", kBosses[b].name, w, ok ? list.c_str() : " FALLO", out->cur,
	            b == kIdol ? "; el preso que la revive (entidad 500), muerto: su muerte acaba el combate" : "");
	std::fflush(stdout);
	return ok;
}
// (brvivo) The player put at the boss's fog door (kFog), the game's warp request (as demonsSoulsWarp.cpp WarpPlayer).
// true: standing at the door, on its floor, still. Logged.
// (brini) Every boss: the box's centre moved along the walk (step: -0.2 m, outside the wall; False King +1.09, see
// kFog), (brfalso) 0.3 m above the door's floor (kFog floor), facing the turn point (yaw = atan2(dx, dz): yaw 0 faces +z).
void FogStand(const FogDoor& d, float at[3], float* yaw) {
	float dx = d.to[0] - d.box[0], dz = d.to[2] - d.box[2];
	const float n = std::sqrt(dx * dx + dz * dz);
	if (n > 0.01f) dx /= n, dz /= n;
	else dx = 0, dz = 1;
	at[0] = d.box[0] + dx * d.step;
	at[1] = std::max(d.floor, d.box[1]) + 0.3f;
	at[2] = d.box[2] + dz * d.step;
	*yaw  = std::atan2(dx, dz);
}
// (brfalso) The game's warp request for the player (ChrCtrl +0x100 position, +0x110 angles, +0xfc = 1), on the game
// thread. Ghidra (01.007.000) FUN_00385000 "ChrCtrl::Apply Warp" / FUN_00385970: +0xfc == 1 -> FUN_000e3ab0(body,
// +0x100), the angles from +0x110 into body +0x10, and, with +0xfd == 0 (our uint16 write), the movement at ChrCtrl
// +0x170..+0x18f zeroed: a player put back while falling does not keep the fall's speed; then +0xfc = 0.
// Returns the ChrCtrl written (0: no player / body), in *ctrl once the job ran (done 1 / -1).
struct WarpReq {
	std::atomic<int> done {0};
	uint64_t         ctrl = 0;
};
std::shared_ptr<WarpReq> PostWarp(const float at[3], float face, bool* posted) {
	auto out = std::make_shared<WarpReq>(); // (outlives a late job)
	*posted  = Inv::Post([out, at0 = at[0], at1 = at[1], at2 = at[2], face] {
		const uint64_t chr = PlayerChr(), ctrl = chr ? Rd64(chr + 0x38) : 0, body = ctrl ? Rd64(ctrl + 0x20) : 0;
		float          ang[4] {};
		if (body == 0 || !Libs::LibKernel::Memory::NativeGuardedRead(ang, reinterpret_cast<const void*>(body + 0x10), 16)) {
			out->done = -1;
			return;
		}
		ang[1]             = face;
		const float pos[4] = {at0, at1, at2, 1.0f};
		auto*       req    = reinterpret_cast<uint8_t*>(ctrl);
		std::memcpy(req + 0x100, pos, sizeof(pos));
		std::memcpy(req + 0x110, ang, sizeof(ang));
		std::atomic_signal_fence(std::memory_order_seq_cst);
		*reinterpret_cast<volatile uint16_t*>(req + 0xfc) = 1;
		out->ctrl = ctrl;
		out->done = 1;
	});
	return out;
}
// (brfalso) The game ready for a placement: its thread runs our jobs at once (3 in a row within 300 ms) and the player's
// body is there with no warp pending (+0xfc 0). Fool's Idol (log 20261203-012908): the first request "NO ejecutada en
// 1 s" right after the arrival (the load still running the game thread's frames late); the second was applied.
bool WaitGameReady(int b) {
	using namespace std::chrono_literals;
	const auto t0   = std::chrono::steady_clock::now();
	int        good = 0, tries = 0;
	for (; tries < 100 && good < 3; tries++) { // ~20 s
		auto       ok     = std::make_shared<std::atomic<int>>(0);
		const bool posted = Inv::Post([ok] {
			const uint64_t chr = PlayerChr(), ctrl = chr ? Rd64(chr + 0x38) : 0, body = ctrl ? Rd64(ctrl + 0x20) : 0;
			uint8_t        fc  = 1;
			*ok                = body != 0 && Gr(ctrl + 0xfc, &fc, 1) && fc == 0 ? 1 : -1;
		});
		for (int i = 0; posted && i < 6 && ok->load() == 0; i++) std::this_thread::sleep_for(50ms);
		good = ok->load() == 1 ? good + 1 : 0;
		if (good < 3) std::this_thread::sleep_for(100ms);
	}
	std::printf("[bossrush] %s: juego listo para colocar al jugador: %s a los %lld ms (%d sondeo(s) del hilo del juego)\n", kBosses[b].name,
	            good >= 3 ? "SI" : "NO (se intenta igual)",
	            static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count()), tries);
	std::fflush(stdout);
	return good >= 3;
}
// (brfalso) After a request: applied (+0xfc back to 0), and the player there and STILL for 0.5 s (horizontal <= 1 m,
// height within 1 m of the one asked, |dy| < 3 cm per 50 ms, 10 samples in a row). Falling (1.2 m under the height asked)
// ends the watch at once ("CAE"), so the next request comes while he is still near. 1 still there, 0 not, -1 falling.
int WatchPlaced(const WarpReq& req, const float at[3], float* xyz, long long* consumed, long long t0ms,
                const std::chrono::steady_clock::time_point& t0) {
	using namespace std::chrono_literals;
	const auto ms = [&] { return t0ms + static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count()); };
	int        steady = 0;
	float      last_y = 0, yaw = 0;
	for (int i = 0; i < 60 && steady < 10; i++) { // 3 s
		std::this_thread::sleep_for(50ms);
		uint8_t fc = 1;
		if (*consumed < 0 && req.ctrl != 0 && Gr(req.ctrl + 0xfc, &fc, 1) && fc == 0) *consumed = ms();
		if (*consumed < 0 || !Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw)) continue;
		if (xyz[1] < at[1] - 1.2f) return -1;
		const bool in = std::hypot(xyz[0] - at[0], xyz[2] - at[2]) <= 1.0f && std::fabs(xyz[1] - at[1]) <= 1.0f;
		steady        = in && std::fabs(xyz[1] - last_y) < 0.03f ? steady + 1 : 0;
		last_y        = xyz[1];
	}
	return steady >= 10 ? 1 : 0;
}
// (brvivo) (brsync) the request is applied by the ChrCtrl's own step (above); a request not applied is either never
// written (no player / body yet) or overwritten by a later placement of the arrival (the Old Monk's log: the player
// left on the MSB start 996). Hence: the game ready first, then written, watched, and asked again: up to 4 attempts.
bool PutAtFog(int b) {
	using namespace std::chrono_literals;
	const FogDoor* d = FogOf(b);
	if (d == nullptr) return true;
	const FogDoor door = *d;
	float         at[3] {}, face = 0;
	FogStand(door, at, &face);
	WaitGameReady(b);
	float xyz[3] {}, yaw = 0;
	int   res = 0, attempt = 0;
	for (attempt = 1; attempt <= 4 && res != 1; attempt++) {
		const auto t0     = std::chrono::steady_clock::now();
		bool       posted = false;
		const auto req    = PostWarp(at, face, &posted);
		for (int i = 0; posted && i < 100 && req->done.load() == 0; i++) std::this_thread::sleep_for(50ms); // 5 s
		long long consumed = -1;
		res                = req->done.load() == 1 ? WatchPlaced(*req, at, xyz, &consumed, 0, t0) : 0;
		Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw);
		std::printf("[bossrush] %s: puesto en la niebla, intento %d: peticion de warp (ChrCtrl +0x100/+0x110/+0xfc) %s, %s; pedido %.2f %.2f %.2f, jugador en %.2f %.2f %.2f: %s\n",
		            kBosses[b].name, attempt,
		            !posted ? "NO enviada (hilo del juego no listo)" : req->done.load() == 1 ? "escrita" : req->done.load() < 0 ? "NO escrita (sin jugador o cuerpo)" : "NO ejecutada en 5 s",
		            consumed >= 0 ? ("aplicada por el juego a los " + std::to_string(consumed) + " ms").c_str() : "NO aplicada (+0xfc sigue en 1)", at[0], at[1], at[2],
		            xyz[0], xyz[1], xyz[2],
		            res == 1 ? "QUIETO en el suelo 0.5 s" : res < 0 ? "CAE (por debajo de lo pedido): se pone otra vez" : "FUERA o sin asentarse: se pide otra vez");
		std::fflush(stdout);
	}
	std::printf("[bossrush] %s: puerta de niebla (region %d, %.1f x %.1f x %.1f en %.2f %.2f %.2f, suelo %.2f): jugador en %.2f %.2f %.2f giro %.2f (mirando al punto %d: %.2f), %s (%d intento(s))\n",
	            kBosses[b].name, door.region, door.dims[0], door.dims[1], door.dims[2], door.box[0], door.box[1], door.box[2], door.floor, xyz[0], xyz[1], xyz[2], yaw,
	            door.region - 4, face, res == 1 ? "EN LA PUERTA, quieto" : "NO colocado (red de seguridad)", attempt - 1);
	std::fflush(stdout);
	return res == 1;
}
// (brini) The boss's logic switch: EnableLogic (Lua proxy 0x216bf0 -> FUN_001fa530 -> FUN_00331700(chr, on)) writes bit 0
// of ChrCtrl (ChrIns +0x38) +0xf0. 1 on, 0 off, -1 unreadable.
int BossLogic(int b) {
	const uint64_t c = ChrByEntity(kArenas[b].ent), ctrl = c ? Rd64(c + 0x38) : 0;
	uint8_t        v = 0;
	return ctrl != 0 && Gr(ctrl + 0xf0, &v, 1) ? (v & 1) : -1;
}
// (brini) The game's own "go through the fog" for the player, natively, on the game thread. Ghidra (eboot 01.007.000):
//  - OnPlayerActionInRegion(Attribute) (Lua proxy 0x27b3000 / 0x2125a0) does two things: FUN_001f8850 -> FUN_0020dac0
//    makes the region-action event object (vtable 0x257c700, +0x10 the event id, +0x14 the kind 2, +0x20 10000 the
//    player, +0x24 the region) in the event manager *(0x27b27a0), and FUN_002abf20(proxy + 0x30, 2, "OnEvent_N", ...)
//    adds the Lua handler record {kind 2, id N, 10000, region} (+0x18 its name, a std::string: data +0x20, inline when
//    the capacity +0x38 < 16, length +0x30) to the proxy's list (proxy+0x30: +0x10 the list's head, nodes {next, prev,
//    record}).
//  - Each frame the event object's update (vtable +0x10, FUN_0027fd80) checks the player in the region, the attribute
//    and the prompt (the "cross" action, DsUIObjAction) and then fires it: FUN_0021f120(proxy, 2, N, 10000, region) ->
//    FUN_002ac180(proxy + 0x30, ...) finds the records equal to {2, N, 10000, region} and calls their Lua function
//    (OnEvent_N: TurnCharactor to region - 4, the fog's walk, ...). The event object's own "fire" (vtable +0x30,
//    FUN_00280360) is that same call with proxy = *(*(0x27b27a0) + 8).
// So: the record looked up in the proxy's list (kind 2, the player, the door's region: the id is whichever the map's
// script registered, N or N+1) and FUN_0021f120 called with it, as the game does when you press the action button
// there. false: not registered (nothing fired). Logged: the id, its handler, how many were called.
struct FogFire {
	std::atomic<int>      done {0};
	int                   id = -1, found = 0, called = -1;
	char                  name[48] {};
	std::vector<uint64_t> walk_before; // (brsync) the player's OnChrAnimEnd(WALK_LONG) records already there before the fire
};
// (brsync) The fog's walk, as the maps' scripts make it (m06_00_00_00.lua OnEvent_112_2, the same in every fog handler):
// LuaCallStart(4014) -> global_event.lua OnEvent_4014 -> Luafunc_PlaySynchroAnimation(ANIMEID_WALK_LONG = 7416,
// event_define.lua), and in the same Lua call OnChrAnimEnd(N, 10000, ANIMEID_WALK_LONG, "OnEvent_N_3", once). Ghidra
// (01.007.000): the Lua proxy OnChrAnimEnd (FUN_00213860 -> FUN_00213580) adds (FUN_002abf20) the handler record
// {+0 kind 0x11, +4 N, +8 the chr 10000, +0xc the anim 7416} at the TAIL of the proxy's list (proxy+0x30: +0x10 its head;
// nodes {+0 next, +8 prev, +0x10 the record}) and makes the event object (FUN_001f8a60 -> FUN_0020eba0 -> FUN_00277660,
// vtable 0x257c478). Its update (vtable +0x10, FUN_002776e0), for a character, calls FUN_00334440(chr) each frame: "an
// event animation is playing" (the ChrCtrl +0x18 animation player's vtable +0x40 on the handles chr+0x128 / +0x130), and
// fires OnEvent_N_3 (FUN_0021f120(proxy, 0x11, N, 10000, 7416)) on the frame it goes from 1 to 0: that frame is the end
// of the walk, the game's own. So: the walk's start = the frame its record appears (it is added with the animation's
// start), its end = the frame FUN_00334440(player) falls to 0 after it, both read on the game thread every frame.
constexpr int32_t kWalkLong = 7416;
bool IsWalkRecord(uint64_t r) {
	int32_t k[4] {};
	return r != 0 && Gr(r, k, sizeof(k)) && k[0] == 0x11 && k[2] == 10000 && k[3] == kWalkLong;
}
void FogFireJob(const std::shared_ptr<FogFire>& out, int region, bool fire) {
	static constexpr uint8_t kFire[12] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54};
	const uint64_t man = Rd64(kEb + 0x27b27a0), proxy = man ? Rd64(man + 8) : 0, head = proxy ? Rd64(proxy + 0x30 + 0x10) : 0;
	uint8_t        code[sizeof(kFire)] {};
	if (head == 0 || PlayerChr() == 0 || !Gr(kEb + 0x21f120, code, sizeof(code)) || std::memcmp(code, kFire, sizeof(code)) != 0) {
		out->done = -1;
		return;
	}
	uint64_t node = Rd64(head);
	for (int i = 0; node != 0 && node != head && i < 50000; i++, node = Rd64(node)) {
		const uint64_t r = Rd64(node + 0x10);
		if (IsWalkRecord(r)) out->walk_before.push_back(r);
		int32_t k[4] {};
		if (r == 0 || !Gr(r, k, sizeof(k)) || k[0] != 2 || k[2] != 10000 || k[3] != region) continue;
		out->found++;
		if (out->id >= 0 && k[1] >= out->id) continue;
		out->id             = k[1];
		const uint64_t cap  = Rd64(r + 0x38), len = Rd64(r + 0x30), str = cap < 0x10 ? r + 0x20 : Rd64(r + 0x20);
		std::memset(out->name, 0, sizeof(out->name));
		if (str != 0) Gr(str, out->name, std::min<uint64_t>(len, sizeof(out->name) - 1));
	}
	if (fire && out->id >= 0) {
		using FireEvent = int32_t(KYTY_SYSV_ABI*)(uint64_t proxy, int32_t kind, int32_t id, int32_t chr, int32_t region);
		out->called     = reinterpret_cast<FireEvent>(kEb + 0x21f120)(proxy, 2, out->id, 10000, region);
	}
	out->done = 1;
}
// (brcam) After the fog (and Allant's 10 m fallback): the player turned to the boss and the camera put BEHIND him,
// looking at the boss, as the game itself does after a warp. Ghidra (eboot 01.007.000):
//  - the camera table *(0x27a6a40): FUN_00175120(k) = *(table + 8 + k * 8); k = 3 is the player's camera manager
//    (BP_SetFreeCameraParameters' Lua proxy FUN_0021a1f0 -> FUN_00182da0 / 0x182dd0 write its +0x60's +0x2eb/+0x2fc).
//    mgr+0x60 = the follow camera cd (ChrExFollowCam, loader/demonsSoulsCamera.cpp), mgr+0x68 the aim camera.
//  - its step FUN_00181b00(mgr, chr, ..): mgr+0x80 == 1 (a reset request) -> cd+0x12c = 1, aim+0x120 = 1.
//  - cd+0x12c == 1 (FUN_0018c590 / FUN_001926a0, the follow camera's frame): with cd+0x12d == 1 the angles are taken
//    from cd+0x138 {pitch, yaw} (cd+0x130/0x134 = them, 0x26c/0x140 too, 0x12d cleared), else pitch 0 and the yaw of the
//    player's facing (cd+0x80/0x88); no smoothing that frame (FUN_0018f0d0), so the camera is put there at once; then
//    FUN_00190c80 clears 0x12c. Yaw = atan2(v.x, v.z) of the look (FUN_00182ea0), the player's convention.
//  - the game's own use of exactly that: FUN_00796150 at 0x7963a0 (after a warp with an initial angle): movw
//    [cd+0x12c] = 0x0101; [cd+0x138] = pitch; [cd+0x13c] = yaw (and 0x796385: mgr+0x80 = 1, the plain reset).
//  - CamReset (Lua, FUN_001fad10) and ResetCamAngle (FUN_00209dc0) were read too: the first re-warps the player in
//    place, the second only zeroes the chr input's stick (+0x50/+0x58): neither sets the camera's angle.
// So, on the game thread: the player's warp request in place with the yaw to the boss (ChrCtrl +0x100/+0x110/+0xfc, as
// PutAtFog) if he does not face it, and cd+0x138 = {0 (the game's reset pitch), yaw}, cd+0x12d = 1, cd+0x12c = 1.
// (brsync) After the fog this is done ON THE FRAME the walk ends (CrossFog's watcher, FaceWrite), the zero itself; then
// read back 0.4 s later (the angles, the camera's look from cd+0x100 to cd+0xd0, whether it stands behind the player)
// while the fog already dissolves. A frame of another camera mode can drop the reset (FUN_00190c80 clears 0x12c every
// frame): tried again up to 2 more times, and a 0x12d left set is cleared (a later aim -> follow switch would otherwise
// take these angles). Lock-on not forced: the game's ForceChangeTarget (FUN_000f2450) only changes an AI's target (its
// input kind 6), not the player's lock.
float WrapPi(float a) {
	while (a > 3.14159265f) a -= 6.2831853f;
	while (a < -3.14159265f) a += 6.2831853f;
	return a;
}
// (brespalda) The body's yaw (body +0x10 [1], what PlayerPlace reads) is NOT where the character faces: Ghidra
// FUN_00329fd0 -> FUN_00388e50, the chr's forward vector, is MINUS the Z column of ChrCtrl's matrix (+0x98/+0xa8/
// +0xb8 negated), so he faces atan2 = yaw + pi; and TurnCharactor (FUN_001fe390) writes "atan2(to the point) + pi"
// (DAT_0237edb8 = 3.14159). Seen in every log: the game's walk through the fog always ends with the body yaw at the
// walk's direction + 180 (Araña -0.4 walking to -180, Penetrador -160.4 walking to +19.6), and our turn to "yaw = the
// boss's direction" left the character with his BACK to the boss and his face to the camera.
constexpr float kPi = 3.14159265f;
float BodyYaw(float facing) { return WrapPi(facing + kPi); } // the yaw to write for a character facing `facing`
float Facing(float body_yaw) { return WrapPi(body_yaw + kPi); } // where a body with that yaw faces
uint64_t FollowCam() {
	const uint64_t tab = Rd64(kEb + 0x27a6a40), mgr = tab >= 0x10000 ? Rd64(tab + 8 + 3 * 8) : 0;
	return mgr >= 0x10000 ? Rd64(mgr + 0x60) : 0;
}
struct FaceOut {
	int      done = 0, turned = 0; // done: 1 written, -1 no camera
	int      busy = 0;             // (brespalda) 1: a warp of the game's own pending (ChrCtrl +0xfc) or an event animation playing: body not touched
	float    pitch0 = 0, yaw0 = 0;
	uint64_t cd = 0;
};
// (brespalda) The game's own way to put a character somewhere facing somewhere: ChrCtrl::Warp_forEvent, FUN_0038ad10
// (ctrl, pos[4], ang[4], interp, keep_speed) (Ghidra 01.007.000: the log string "ChrCtrl::Warp_forEvent"; it sets
// ctrl+0xfc = 1, chr+0x111 |= 2, +0x100 the position, +0x110 the angles, +0xfd keep-speed), the one the Lua's Warp
// (FUN_00216190 -> FUN_001f9a80) and TurnCharactor (FUN_00218090 -> FUN_001fe390, a small turn) call; the next frame
// FUN_00385970 ("ChrCtrl::Apply Warp") puts the angles into body +0x10. Our old raw writes of the same fields lacked
// the chr+0x111 bit and, worse, were written over a warp of the game's own still pending: Penetrador (log
// 20261203-083713) OnEvent_1036_RemoStart (the intro cutscene, region 2897 entered during the walk) runs
// StopLoopAnimation (the walk cut at 2.0 m) and Warp(LOCAL_PLAYER, 2920): its point (m02_02 legacy_instances.cgpr,
// added by the remake) -122.75 90.00 707.97 rotY 200 (= -160: the body's -2.800, "mira AL REVES").
constexpr uint8_t kWarpForEvent[24] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54,
                                       0x53, 0x48, 0x83, 0xec, 0x18, 0xc6, 0x87, 0xfc, 0x00, 0x00, 0x00, 0x01};
bool WarpForEvent(uint64_t ctrl, const float* pos3, float yaw) {
	static int ok = -1;
	if (ok < 0) {
		uint8_t code[sizeof(kWarpForEvent)] {};
		ok = Gr(kEb + 0x38ad10, code, sizeof(code)) && std::memcmp(code, kWarpForEvent, sizeof(code)) == 0 ? 1 : 0;
	}
	if (ok != 1 || ctrl == 0) return false;
	alignas(16) float pos[4] = {pos3[0], pos3[1], pos3[2], 1.0f};
	alignas(16) float ang[4] = {0.0f, yaw, 0.0f, 0.0f};
	using Warp = void(KYTY_SYSV_ABI*)(uint64_t ctrl, const float* pos, const float* ang, int interp, int keep_speed);
	reinterpret_cast<Warp>(kEb + 0x38ad10)(ctrl, pos, ang, 0, 0);
	return true;
}
// Game thread: the player turned to `face` (if turn and he does not face it) and the follow camera reset to it.
// at: where to put him meanwhile (null: where he is).
void FaceWrite(float face, bool turn, FaceOut* out, const float* at = nullptr) {
	const uint64_t chr = PlayerChr(), ctrl = chr ? Rd64(chr + 0x38) : 0, body = ctrl ? Rd64(ctrl + 0x20) : 0;
	float          ang[4] {}, pos[4] {};
	uint8_t        pending = 0;
	if (turn && body != 0 && Gr(ctrl + 0xfc, &pending, 1) && pending != 0) out->busy = 1; // (brespalda) the game's own warp first
	else if (turn && body != 0 && Libs::LibKernel::Memory::NativeGuardedRead(ang, reinterpret_cast<const void*>(body + 0x10), 16) &&
	         Libs::LibKernel::Memory::NativeGuardedRead(pos, reinterpret_cast<const void*>(body + 0x20), 16) &&
	         (std::fabs(WrapPi(BodyYaw(face) - ang[1])) > 0.349f || at != nullptr)) { // (brquieto) already facing it within 20 deg (the game's walk leaves him so): no turn written at all
		if (at != nullptr) std::memcpy(pos, at, 3 * sizeof(float));
		if (!WarpForEvent(ctrl, pos, BodyYaw(face))) { // (fallback: the same fields by hand)
			ang[0] = 0, ang[1] = BodyYaw(face), ang[2] = 0, ang[3] = 0;
			pos[3]    = 1.0f;
			auto* req = reinterpret_cast<uint8_t*>(ctrl);
			std::memcpy(req + 0x100, pos, sizeof(pos));
			std::memcpy(req + 0x110, ang, sizeof(ang));
			std::atomic_signal_fence(std::memory_order_seq_cst);
			*reinterpret_cast<volatile uint16_t*>(req + 0xfc) = 1;
		}
		out->turned = 1;
	}
	const uint64_t cd = FollowCam();
	float          a[2] {};
	if (cd < 0x10000 || !Gr(cd + 0x130, a, sizeof(a))) {
		out->done = -1;
		return;
	}
	out->cd             = cd;
	out->pitch0         = a[0];
	out->yaw0           = a[1];
	const float want[2] = {0.0f, face};
	std::memcpy(reinterpret_cast<uint8_t*>(cd + 0x138), want, sizeof(want));
	std::atomic_signal_fence(std::memory_order_seq_cst);
	*reinterpret_cast<volatile uint16_t*>(cd + 0x12c) = 0x0101; // (the game's own movw at 0x7963a0)
	out->done = 1;
}
// The yaw from the player to the boss now (false: not readable or on top of him).
bool FaceAngle(int b, float* face) {
	float   bpos[3] {}, me[3] {}, pyaw = 0;
	int32_t hp = -1;
	if (BossState(b, bpos, &hp) != 0 || !Loader::DemonsSoulsWarp::PlayerPlace(me, &pyaw)) return false;
	const float dx = bpos[0] - me[0], dz = bpos[2] - me[2];
	if (std::hypot(dx, dz) < 0.5f) return false;
	*face = std::atan2(dx, dz);
	return true;
}
// Travel thread. first: the write already made on the game thread (the walk's last frame), or null: made here.
// (brespalda) The user's rule for every boss: after the crossing the character faces the boss with the camera behind
// him (his back seen), never the camera facing him. Checked here on every boss: body yaw vs the boss (and vs the camera's
// yaw cd+0x134) within 20 deg, else the body turned again with the game's Warp_forEvent, never while a warp of the
// game's own is pending (+0xfc) nor while an event animation plays (FUN_00334440: the walk, the cutscene's turn), for up
// to ~10 s (the Penetrador's intro cutscene, its Warp to 2920 at -160 deg); given up if the player moves on his own.
// After the fog (first != null): left less than kSep m past the door's centre (the walk cut short: Penetrador 2.0 m,
// the cutscene's StopLoopAnimation) he is put kSep m in along the walk (door -> its turn point), as if he walked in.
void FaceBoss(int b, const char* when, const FaceOut* first = nullptr) {
	using namespace std::chrono_literals;
	float   bpos[3] {}, me[3] {}, pyaw = 0;
	int32_t hp = -1;
	if (BossState(b, bpos, &hp) != 0 || !Loader::DemonsSoulsWarp::PlayerPlace(me, &pyaw)) {
		std::printf("[bossrush] %s: mirar al jefe (%s): NO (jefe o jugador no legibles)\n", kBosses[b].name, when);
		std::fflush(stdout);
		return;
	}
	constexpr float kTol = 0.349f; // 20 deg
	constexpr float kSep = 3.5f;   // m past the door's centre (Araña's own walk: 3.48)
	constexpr int   kTries = 20;
	float pyaw1 = pyaw, cp = 0, cy = 0, look = 0, face = 0, last[3] {me[0], me[1], me[2]};
	bool  behind = false, pushed = false, own_move = false;
	int   tries = 0, turned = 0, busy = 0;
	float cyaw0 = 0, cpitch0 = 0;
	const FogDoor* door = first != nullptr ? FogOf(b) : nullptr;
	float          dir[2] {0, 1};
	if (door != nullptr) {
		const float dx = door->to[0] - door->box[0], dz = door->to[2] - door->box[2], n = std::hypot(dx, dz);
		if (n > 0.01f) dir[0] = dx / n, dir[1] = dz / n;
	}
	uint8_t     code[16] {};
	static constexpr uint8_t kAnimPlaying[16] = {0x55, 0x48, 0x89, 0xe5, 0x53, 0x50, 0x48, 0x8b, 0x47, 0x38, 0x48, 0x89, 0xfb, 0x48, 0x8b, 0x78};
	const bool  anim_ok = Gr(kEb + 0x334440, code, sizeof(code)) && std::memcmp(code, kAnimPlaying, sizeof(code)) == 0;
	for (tries = 1; tries <= kTries; tries++) {
		{
			const float dx = bpos[0] - me[0], dz = bpos[2] - me[2];
			if (std::hypot(dx, dz) < 0.5f) return;
			face = std::atan2(dx, dz);
		}
		float at[3] {};
		bool  push = false;
		if (door != nullptr && !pushed && b == 2) {
			// (brarena) Penetrador: the arena's "boss logic ON" region 2885 (MSB m02_02 "ボスロジックON", box 22 x 45.5 x 1.8
			// at -116.39 89.81 725.20 rotY 20) starts 22.75 m before its centre: the walk cut by the intro cutscene
			// (OnEvent_1036_RemoStart's StopLoopAnimation) leaves him at 703.9, 0.16 m OUTSIDE it (logs 083713 /
			// 090300: the boss walked out to him). The game itself then warps him to 2920 (Warp(LOCAL_PLAYER, 2920),
			// legacy_instances.cgpr: -122.75 90.00 707.97, 4.4 m inside 2885, in the cutscene region 2897): put there.
			constexpr float k2920[3] = {-122.75f, 90.00f, 707.97f};
			if (std::hypot(me[0] - k2920[0], me[2] - k2920[2]) > 1.0f) at[0] = k2920[0], at[1] = k2920[1] + 0.05f, at[2] = k2920[2], push = true;
		} else if (door != nullptr && !pushed) {
			const float past = (me[0] - door->box[0]) * dir[0] + (me[2] - door->box[2]) * dir[1];
			if (past > 1.0f && past < kSep - 0.5f) { // (crossed the wall, the walk cut short: at most 2.5 m more, along the game's own walk)
				const float side = (me[0] - door->box[0]) * dir[1] - (me[2] - door->box[2]) * dir[0];
				at[0] = door->box[0] + dir[0] * kSep + dir[1] * side, at[1] = me[1] + 0.05f, at[2] = door->box[2] + dir[1] * kSep - dir[0] * side;
				push  = true;
			}
		}
		auto out = std::make_shared<std::pair<std::atomic<int>, FaceOut>>(); // (outlives a late job)
		if (tries == 1 && first != nullptr && first->done == 1) {
			out->second = *first;
			out->first  = 1;
		} else {
			Inv::Post([out, face, push, at, anim_ok] {
				const uint64_t chr = PlayerChr();
				using AnimPlaying  = bool(KYTY_SYSV_ABI*)(uint64_t chr);
				if (anim_ok && chr != 0 && reinterpret_cast<AnimPlaying>(kEb + 0x334440)(chr)) out->second.busy = 1; // (an event animation: not now)
				else FaceWrite(face, true, &out->second, push ? at : nullptr);
				out->first = out->second.busy != 0 || out->second.done == 1 ? 1 : -1;
			});
			for (int i = 0; i < 30 && out->first.load() == 0; i++) std::this_thread::sleep_for(100ms);
		}
		if (tries == 1) cyaw0 = out->second.yaw0, cpitch0 = out->second.pitch0;
		turned += out->second.turned;
		busy += out->second.busy;
		if (push && out->second.turned != 0 && out->second.busy == 0) pushed = true;
		if (out->first.load() != 1) {
			std::printf("[bossrush] %s: mirar al jefe (%s): camara del jugador NO encontrada (tabla 0x27a6a40[3]+0x60)\n", kBosses[b].name, when);
			std::fflush(stdout);
			return;
		}
		std::this_thread::sleep_for(400ms);
		float a[2] {}, piv[4] {}, cam[4] {};
		uint8_t pend = 0;
		Loader::DemonsSoulsWarp::PlayerPlace(me, &pyaw1);
		BossState(b, bpos, &hp);
		const float dx = bpos[0] - me[0], dz = bpos[2] - me[2];
		face             = std::atan2(dx, dz);
		const uint64_t cd = FollowCam();
		behind            = false;
		if (cd >= 0x10000 && Gr(cd + 0x130, a, sizeof(a)) && Gr(cd + 0xd0, piv, sizeof(piv)) && Gr(cd + 0x100, cam, sizeof(cam))) {
			cp = a[0], cy = a[1];
			look   = std::atan2(piv[0] - cam[0], piv[2] - cam[2]);
			behind = (me[0] - cam[0]) * dx + (me[2] - cam[2]) * dz > 0.0f && std::fabs(WrapPi(look - face)) < 0.52f; // 30 deg
		}
		if (cd >= 0x10000) Gr(cd + 0x12d, &pend, 1);
		const bool body_ok = std::fabs(WrapPi(Facing(pyaw1) - face)) < kTol && std::fabs(WrapPi(Facing(pyaw1) - cy)) < kTol;
		if (behind && body_ok) break; // camera behind AND the player facing the boss (his back to the camera)
		// the player moving on his own (not our push, no event animation): his control, left to him
		if (out->second.busy == 0 && !(push && out->second.turned != 0) && std::hypot(me[0] - last[0], me[2] - last[2]) > 0.5f) {
			own_move = true;
			break;
		}
		std::memcpy(last, me, sizeof(last));
		if (pend == 1 && cd >= 0x10000) { // (not consumed: a frame of another mode) cleared before a retry / giving up
			Inv::Post([cd] { *reinterpret_cast<volatile uint8_t*>(cd + 0x12d) = 0; });
			std::this_thread::sleep_for(100ms);
		}
	}
	constexpr float kDeg  = 57.29578f;
	const float     dbody = std::fabs(WrapPi(Facing(pyaw1) - face)) * kDeg, dcam = std::fabs(WrapPi(Facing(pyaw1) - cy)) * kDeg;
	std::printf("[bossrush] %s: mirar al jefe (%s): angulo al jefe %.1f; personaje (hacia donde mira: giro del cuerpo + 180) %.1f -> %.1f (%s); camara (FUN_0018c590, cd+0x12c/0x12d/0x138) giro %.1f -> %.1f, "
	            "inclinacion %.1f -> %.1f, mira hacia %.1f: %s; personaje-jefe %.0f grados, personaje-camara %.0f grados: %s (intento %d, %d giro(s) con "
	            "ChrCtrl::Warp_forEvent FUN_0038ad10, %d espera(s) por warp/animacion del juego%s%s%s)\n",
	            kBosses[b].name, when, face * kDeg, Facing(pyaw) * kDeg, Facing(pyaw1) * kDeg,
	            dbody < 20.0f ? (turned == 0 ? "ya miraba" : "girado") : "NO quedo mirando al jefe", cyaw0 * kDeg, cy * kDeg, cpitch0 * kDeg, cp * kDeg,
	            look * kDeg, behind ? "DETRAS del personaje, mirando al jefe" : "NO quedo detras", dbody, dcam,
	            dbody < 20.0f && dcam < 20.0f && behind ? "DE ESPALDAS A LA CAMARA, de cara al jefe" : "MAL (se le ve de frente o de lado)", std::min(tries, kTries), turned, busy,
	            first != nullptr && first->done == 1 ? "; el 1o en el fotograma del fin del paseo" : "", pushed ? (b == 2 ? "; puesto en el punto 2920 del juego (dentro de la region de combate 2885)" : "; metido 3.5 m desde la puerta (paseo cortado)") : "",
	            own_move ? "; el jugador ya se movia solo: se le deja" : "");
	std::fflush(stdout);
}
// (brcuenta) The countdown over the fog crossing: 3 · 2 · 1 · "¡LUCHA!" (Draw / DrawCountdown), its zero on the end of
// the walk through the fog. (brsync) Its times are the game's own frames (CrossFog's watcher below): the numbers start
// on the walk's first frame and are spread over the walk's length (the same animation every time: the last one
// measured in this session, kWalkFirst at first), the "1" held if the walk lasts longer, the zero on the walk's last
// frame, and on that same frame the player turned to the boss and the camera put behind him (FaceWrite); our fog
// dissolves from the zero (Draw), not when the travel's thread finishes. Times: Anim::Now() (steady seconds). t0 0: none.
std::atomic<double> g_cd_t0 {0.0}, g_cd_end {0.0}, g_cd_done {0.0};
// (brlucha) no 3-2-1 any more: only "¡LUCHA!", on the game frame 1 s before the walk's predicted end (its start + the
// walk's length measured on the last crossing), or on the end itself if it comes sooner. 0: not yet.
std::atomic<double> g_cd_lucha {0.0};
// (brabre) our fog opens WHILE the player crosses the game's fog: from his first 0.15 m walked (g_cd_move), once the
// follow camera already stands behind him looking at the boss (written on the walk's start, read back on the game
// frames: g_cd_open = the frame it opens), dissolving in kOpenWalk s, before he is out of the game's fog. The walk's end
// (g_cd_done) stays the zero for the rest. g_cd_fire: the fire's frame (the log's base). 0: not yet / not this way.
std::atomic<double> g_cd_open {0.0}, g_cd_move {0.0}, g_cd_fire {0.0}, g_cd_full {0.0}; // g_cd_full: our fog fully open (Draw)
constexpr double    kOpenWalk = 0.8; // s: our fog's dissolving when it opens over the walk (1.4 s otherwise)
constexpr double    kLuchaLead = 1.0; // s before entering the arena
// (brcine) A cinematic of the game's own (a boss's intro: Viejo Monje on arrival, Penetrador's OnEvent_1036_RemoStart
// during the walk, Tower Knight 584, False King 1540 / 1545...) is never covered by our fog nor by "¡LUCHA!". Log
// 20261203-112607: the Old Monk's intro played on arrival under our fog (PutAtFog's warp never applied, "+0xfc sigue
// en 1", the safety net and 20 tries of FaceBoss all during it; the fog lifted ~17 s later, at the cutscene's end) and
// the Penetrador's "¡LUCHA!" was drawn 4 ms after its intro began. Ghidra (eboot 01.007.000), only READ:
//  - the cutscene ("Remo") manager: RemoManStep, ctor FUN_007af480 (vtable 0x25ab598; its BPE twin FUN_007b0c80), puts
//    itself in the global *(0x2e9d300); RequestRemo / RequestRemoPlus (Lua proxies 0x21ac70 / 0x21acc0 -> FUN_002041b0
//    -> FUN_007afc70 = the manager's vtable +0x38) start a cutscene.
//  - FUN_007afd90 = "return mgr ? mgr->+0x140 : 0" (bytes below): the console command cp11_playCutscene (FUN_007aede0)
//    refuses with "The cutscene failed to start. Please end the currently playing cutscene first." when it is set, the
//    boss bar (FUN_004da780, "HUD_Boss") is hidden while it is set, and FUN_0009f250 = it || IsPlayMovie (FUN_00486dc0).
// So *(*(0x2e9d300) + 0x140) != 0 = a cutscene of the game is playing. 1 / 0, -1 not this eboot (bytes differ).
int CinePlaying() {
	static int ok = -1;
	if (ok < 0) {
		static constexpr uint8_t kRemoPlaying[20] = {0x48, 0x8b, 0x05, 0x69, 0xd5, 0x6e, 0x02, 0x48, 0x85, 0xc0,
		                                             0x74, 0x08, 0x0f, 0xb6, 0x80, 0x40, 0x01, 0x00, 0x00, 0xc3};
		uint8_t code[sizeof(kRemoPlaying)] {};
		ok = Gr(kEb + 0x7afd90, code, sizeof(code)) && std::memcmp(code, kRemoPlaying, sizeof(code)) == 0 ? 1 : 0;
		std::printf("[bossrush] cinematicas del juego: %s\n", ok == 1 ? "se leen (RemoMan *(0x2e9d300) +0x140, FUN_007afd90): nuestra niebla y ¡LUCHA! no las tapan"
		                                                              : "NO se leen (FUN_007afd90 distinto: otro eboot)");
		std::fflush(stdout);
	}
	if (ok != 1) return -1;
	const uint64_t man = Rd64(kEb + 0x2e9d300);
	uint8_t        v   = 0;
	if (man < 0x10000) return 0;
	return Gr(man + 0x140, &v, 1) ? (v != 0 ? 1 : 0) : -1;
}
// (brcine) Draw: g_cine_open the frame our fog opened for a cinematic in this travel (it stays open); g_cine_hold set
// while one plays during the travel / "¡LUCHA!" (nothing drawn), released kCineCtrl s after its end (g_cine_clear: then
// "¡LUCHA!" comes, never under the cinematic). 0: none.
std::atomic<double> g_cine_open {0.0}, g_cine_clear {0.0};
std::atomic<bool>   g_cine_hold {false};
constexpr double    kCineCtrl = 0.6; // s after the cinematic's end: the game's fade back and the player's control
std::atomic<int>    g_cd_boss {-1};
constexpr double    kWalkFirst = 2.8;        // s: ANIMEID_WALK_LONG before one is measured (Devorahombres / Rey Allant 2800 ms, log 20261203-071038)
constexpr double    kMoveFirst = 2.7;        // s: from the first 0.15 m moved to the walk's end, before one is measured
double              g_walk_est = kWalkFirst; // (the travel's thread only) the walk's length, s (no boss known)
// (brlucha2) the walk measured PER BOSS, kept between sessions: <port>/bossrush-paseo.txt, one line per boss: its flag,
// the walk's length in ms (from its start: the OnChrAnimEnd record / movement) and the ms from the player's first
// 0.15 m moved to the end (the physical start: the same for every crossing of the same door, turn or no turn). Log
// 20261203-071038: one value for all (the last walk, another boss's) put "¡LUCHA!" 1300 / 0 / 2753 ms before the entry:
// the walks are 2800 (Devorahombres), 1782 (Astraea) and 3537 ms (Rey Allant, its turn first).
struct WalkTimes {
	double total = 0, move = 0; // s; 0 none
};
std::map<uint32_t, WalkTimes> g_walks; // (the travel's thread only)
std::filesystem::path WalkFile();
void LoadWalk() {
	static bool done = false;
	if (done) return;
	done = true;
	std::ifstream in(WalkFile());
	std::string   line;
	while (std::getline(in, line)) {
		std::istringstream ls(line);
		uint32_t           flag = 0;
		double             total = 0, move = 0;
		if (!(ls >> flag >> total >> move)) continue; // (the old single-number file: dropped)
		if (total >= 500.0 && total <= 8000.0 && move >= 300.0 && move <= 8000.0) g_walks[flag] = {total / 1000.0, move / 1000.0};
	}
}
void SaveWalk(uint32_t flag, double total, double move) {
	g_walks[flag] = {total, move};
	std::ofstream out(WalkFile(), std::ios::trunc);
	for (const auto& [f, w]: g_walks)
		if (out) out << f << " " << static_cast<int>(w.total * 1000.0 + 0.5) << " " << static_cast<int>(w.move * 1000.0 + 0.5) << "\n";
}
// The watcher: a job on the game thread every frame (it posts itself again) from the fire until the walk's end.
struct FogWatch {
	std::atomic<int>      state {0}; // 0 waiting for the walk, 1 walking, 2 ended, 3 given up (15 s), -1 not runnable
	std::vector<uint64_t> before;    // the walk records there before the fire
	int                   b = -1;
	double                fire = 0, start = 0, end = 0, est = kWalkFirst;
	double                move_start = -1, est_move = kMoveFirst; // (brlucha2) the first 0.15 m moved; its walk to the end
	bool                  known = false;                          // (brlucha2) this boss's walk measured before
	bool                  by_record = false, by_anim = false, anim_ok = false, seen_playing = false;
	bool                  pre_anim = false, turn_skipped = false; // (brallant) an event animation played / ended before the player moved 0.5 m: the turn, not the walk
	int32_t               rec_id = -1, rec_anim = -1;
	float                 p0[3] {}, last[3] {};
	bool                  have_p0 = false;
	double                still_since = -1;
	int                   frames = 0;
	FaceOut               face;
	bool                  faced = false;
	// (brabre) the camera put behind the player at the walk's start, before our fog opens
	FaceOut               cam;
	int                   cam_state = 0, cam_writes = 0, cam_frames = 0; // 0 not yet, 1 written, 2 behind (read back), -1 not done
	float                 cam_face = 0, cam_yaw0 = 0, cam_look = 0;
	double                cam_ok = -1, open = -1;
};
// (brabre) Game thread, each walk frame: the follow camera reset to the boss (FaceWrite without the turn: the player is
// in the game's walk) and read back (cd+0x134 its yaw, cd+0x100 -> cd+0xd0 where it looks) until it stands so; a
// reset dropped (cd+0x12c cleared by a frame of another camera mode, FUN_00190c80) is written again, up to 5 times.
void CamBehind(FogWatch* w, double now) {
	if (w->cam_state == 2 || w->cam_state < 0) return;
	if (w->cam_state == 0) {
		float face = 0;
		if (!FaceAngle(w->b, &face)) {
			w->cam_state = -1;
			return;
		}
		w->cam_face = face;
		FaceWrite(face, false, &w->cam);
		w->cam_yaw0   = w->cam.yaw0;
		w->cam_state  = w->cam.done == 1 ? 1 : -1;
		w->cam_writes = 1;
		w->cam_frames = 0;
		return;
	}
	w->cam_frames++;
	const uint64_t cd = w->cam.cd;
	float          a[2] {}, piv[4] {}, cam[4] {};
	if (Gr(cd + 0x130, a, sizeof(a)) && Gr(cd + 0xd0, piv, sizeof(piv)) && Gr(cd + 0x100, cam, sizeof(cam))) {
		const float look = std::atan2(piv[0] - cam[0], piv[2] - cam[2]);
		if (std::fabs(WrapPi(a[1] - w->cam_face)) < 0.10f && std::fabs(WrapPi(look - w->cam_face)) < 0.35f) {
			w->cam_state = 2, w->cam_ok = now, w->cam_look = look;
			return;
		}
	}
	uint8_t pend = 1;
	Gr(cd + 0x12c, &pend, 1);
	if (w->cam_frames >= 30 || (pend == 0 && w->cam_frames >= 3 && w->cam_writes >= 5)) {
		w->cam_state                                      = -1; // (our fog then opens on the walk's end, as before)
		*reinterpret_cast<volatile uint8_t*>(cd + 0x12d) = 0;  // (no reset left pending for a later mode switch)
	} else if (pend == 0 && w->cam_frames >= 3) {
		FaceWrite(w->cam_face, false, &w->cam);
		w->cam_writes++;
		w->cam_frames = 0;
	}
}
void FogWatchStep(const std::shared_ptr<FogWatch>& w) {
	const double now = Anim::Now();
	w->frames++;
	const uint64_t chr = PlayerChr(), ctrl = chr ? Rd64(chr + 0x38) : 0, body = ctrl ? Rd64(ctrl + 0x20) : 0;
	float          p[3] {};
	const bool     here = body != 0 && Gr(body + 0x20, p, sizeof(p));
	if (here && !w->have_p0) std::memcpy(w->p0, p, sizeof(p)), std::memcpy(w->last, p, sizeof(p)), w->have_p0 = true;
	if (here && w->have_p0 && w->move_start < 0.0 && std::hypot(p[0] - w->p0[0], p[2] - w->p0[2]) > 0.15f) w->move_start = now, g_cd_move = now; // (brlucha2)
	using AnimPlaying = bool(KYTY_SYSV_ABI*)(uint64_t chr);
	const int playing = w->anim_ok && chr != 0 ? (reinterpret_cast<AnimPlaying>(kEb + 0x334440)(chr) ? 1 : 0) : -1;
	if (w->state.load() == 0) {
		// the walk's record: among the last nodes of the proxy's list (added at its tail), one not there before the fire
		const uint64_t man = Rd64(kEb + 0x27b27a0), proxy = man ? Rd64(man + 8) : 0, head = proxy ? Rd64(proxy + 0x30 + 0x10) : 0;
		uint64_t       node = head ? Rd64(head + 8) : 0;
		for (int i = 0; node != 0 && node != head && i < 32; i++, node = Rd64(node + 8)) {
			const uint64_t r = Rd64(node + 0x10);
			if (!IsWalkRecord(r) || std::find(w->before.begin(), w->before.end(), r) != w->before.end()) continue;
			int32_t k[4] {};
			Gr(r, k, sizeof(k));
			w->rec_id = k[1], w->rec_anim = k[3], w->by_record = true;
			break;
		}
		// (fallback, a door without the record: the player moved 0.15 m from where he stood when the fog was fired)
		const bool moved = here && w->have_p0 && std::hypot(p[0] - w->p0[0], p[2] - w->p0[2]) > 0.15f;
		if (w->by_record || moved) {
			w->start = now;
			g_cd_boss  = w->b;
			g_cd_done  = 0.0;
			g_cd_lucha = 0.0;
			g_cd_open  = 0.0;
			g_cd_full  = 0.0;
			g_cd_end  = now + w->est;
			g_cd_t0   = now;
			w->state  = 1;
			CamBehind(w.get(), now); // (brabre) the camera behind him while our fog still covers the screen
		}
	} else if (w->state.load() == 1) {
		// (brallant) The walk is "seen playing" only once the player has moved 0.5 m from where the fog was fired. King
		// Allant's script (m01_00_00_00.lua OnEvent_61_1) registers OnChrAnimEnd(61, 10000, ANIMEID_WALK_LONG) TOGETHER
		// with OnTurnCharactorEnd (the other maps do it in _2, after LuaCallStart(4014)): the record is there from the fire
		// and FUN_00334440 (any event animation: slots chr+0x128 / +0x130) goes 1 -> 0 at the end of the TURN (749 ms, log
		// 20261203-054651), which was taken as the walk's end: FaceWrite's warp request on that frame, the player left at
		// the door (z -248.4, region 2061 starts at -249), OnEvent_61_3 (ResetThink 821) and OnEvent_422 never ran.
		const float walked = here && w->have_p0 ? std::hypot(p[0] - w->p0[0], p[2] - w->p0[2]) : 0.0f;
		if (playing == 1 && walked >= 0.5f) w->seen_playing = true;
		if (playing == 1 && walked < 0.5f) w->pre_anim = true;
		if (playing == 0 && w->pre_anim && !w->seen_playing) w->turn_skipped = true;
		const bool still = here && std::hypot(p[0] - w->last[0], p[2] - w->last[2]) < 0.01f;
		if (!still) w->still_since = -1;
		else if (w->still_since < 0) w->still_since = now;
		bool over = false;
		if (w->seen_playing && playing == 0) over = true, w->by_anim = true; // (the game's own OnChrAnimEnd test)
		else if ((!w->anim_ok || (!w->seen_playing && now - w->start > 1.0)) && w->still_since >= 0 && now - w->still_since >= 0.15 &&
		         std::hypot(p[0] - w->p0[0], p[2] - w->p0[2]) > 0.5f)
			over = true; // (fallback: stopped 0.15 s after walking)
		if (over) {
			w->end = now;
			float face = 0;
			if (FaceAngle(w->b, &face)) FaceWrite(face, true, &w->face), w->faced = true; // (brcam) on the zero's own frame
			if (g_cd_lucha.load() == 0.0) g_cd_lucha = now; // (brlucha) the walk ended sooner than predicted
			g_cd_done = now; // the zero: the player inside and turned; our fog's dissolving starts on it (Draw)
			w->state  = 2;
		} else {
			// (brabre) our fog opens once he walks (first 0.15 m) with the camera already behind him
			CamBehind(w.get(), now);
			if (w->open < 0.0 && w->cam_state == 2 && w->move_start > 0.0) w->open = now, g_cd_open = now;
			// (brlucha2) 1 s before the end: this boss's walk from the first 0.15 m moved (its own door, measured before)
			if (g_cd_lucha.load() == 0.0 && w->move_start > 0.0 && now >= w->move_start + w->est_move - kLuchaLead) g_cd_lucha = now;
			if (now > g_cd_end.load() - 0.10) g_cd_end = now + 0.25; // (still walking at the estimated end)
		}
	}
	if (here) std::memcpy(w->last, p, sizeof(p));
	if (w->state.load() <= 1 && now - w->fire > 15.0) w->state = 3;
	if (w->state.load() <= 1 && !Inv::Post([w] { FogWatchStep(w); })) w->state = 3;
}
// The fog crossed for the player, and watched until the walk ends (the Boss Rush's fog still over the screen: the
// travel is still running). true: the game's crossing ran (the player walked in). *face: the turn / camera write made on
// the walk's last frame. Logged with its times.
bool CrossFog(int b, FaceOut* face) {
	using namespace std::chrono_literals;
	const FogDoor* d = FogOf(b);
	if (d == nullptr) return false;
	static constexpr uint8_t kAnimPlaying[16] = {0x55, 0x48, 0x89, 0xe5, 0x53, 0x50, 0x48, 0x8b, 0x47, 0x38, 0x48, 0x89, 0xfb, 0x48, 0x8b, 0x78};
	uint8_t                  code[sizeof(kAnimPlaying)] {};
	const bool               anim_ok = Gr(kEb + 0x334440, code, sizeof(code)) && std::memcmp(code, kAnimPlaying, sizeof(code)) == 0;
	const auto               t0      = std::chrono::steady_clock::now();
	const auto sec = [&] { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count() / 1000.0; };
	// The record may come a little after the player (Old Monk's door is registered by DoorRegist, a LuaCall): 5 s.
	std::shared_ptr<FogFire> out;
	auto                     w = std::make_shared<FogWatch>();
	w->b       = b;
	LoadWalk();
	if (const auto it = g_walks.find(kBosses[b].flag); it != g_walks.end()) w->est = it->second.total, w->est_move = it->second.move, w->known = true;
	else w->est = g_walk_est;
	w->anim_ok = anim_ok;
	for (int i = 0; i < 10; i++) {
		out = std::make_shared<FogFire>(); // (outlives a late job)
		const int region = d->region;
		// the fire and, in the same game-thread job, the watcher's first step (its frame count starts on the fire's frame)
		if (!Inv::Post([out, region, w] {
			    FogFireJob(out, region, true);
			    if (out->done.load() == 1 && out->id >= 0 && out->called > 0) {
				    w->before = out->walk_before;
				    w->fire   = Anim::Now();
				    g_cd_fire = w->fire; // (brabre)
				    FogWatchStep(w);
			    }
		    }))
			out->done = -1;
		for (int k = 0; k < 30 && out->done.load() == 0; k++) std::this_thread::sleep_for(100ms);
		if (out->done.load() != 1 || out->id >= 0) break;
		std::this_thread::sleep_for(400ms);
	}
	std::printf("[bossrush] %s: atravesar la niebla (accion del juego, region %d): %s; evento %d \"%s\" (%d registrado(s)), FUN_0021f120 llamo %d funcion(es) a los %.1f s; IA del jefe %d\n",
	            kBosses[b].name, d->region,
	            out->done.load() != 1 ? "FALLO (juego no listo o bytes distintos)" : out->id < 0 ? "NO registrada por el guion del mapa" : "disparada", out->id,
	            out->name, out->found, out->called, sec(), BossLogic(b));
	std::fflush(stdout);
	if (out->done.load() != 1 || out->id < 0 || out->called <= 0) return false;
	for (int i = 0; i < 170 && w->state.load() <= 1; i++) std::this_thread::sleep_for(100ms); // (the watcher gives up at 15 s)
	const int st = w->state.load();
	if (st == 2 && w->faced) *face = w->face;
	if (st != 2) { // no walk seen (no countdown) / no end in 15 s (the zero now)
		if (st == 3 && w->start > 0.0) {
			if (g_cd_lucha.load() == 0.0) g_cd_lucha = Anim::Now();
			g_cd_done = Anim::Now();
		}
		else g_cd_t0 = 0.0;
	}
	const double walk = st == 2 ? w->end - w->start : 0.0;
	std::printf("[bossrush] %s: paseo por la niebla (fotogramas del juego, %d leidos): inicio a +%.0f ms del disparo (%s), duracion prevista %.0f ms; "
	            "fin real a +%.0f ms (%s): paseo %.0f ms, desfase previsto-real %+.0f ms; CERO = ese fotograma; mirar al jefe %s; jugador a %.1f m del jefe en el MSB; IA del jefe %d\n",
	            kBosses[b].name, w->frames, w->start > 0.0 ? (w->start - w->fire) * 1000.0 : -1.0,
	            w->by_record ? ("registro OnChrAnimEnd " + std::to_string(w->rec_id) + ", animacion " + std::to_string(w->rec_anim)).c_str()
	                         : w->start > 0.0 ? "por movimiento: sin registro del paseo" : "NO empezo",
	            w->est * 1000.0, st == 2 ? (w->end - w->fire) * 1000.0 : -1.0,
	            st == 2 ? (w->by_anim ? "animacion de evento terminada, FUN_00334440 de 1 a 0 (el OnChrAnimEnd del juego)" : "quieto 0.15 s (sin lectura de la animacion)")
	                    : st == 3 ? "SIN fin en 15 s" : "watcher no ejecutado",
	            walk * 1000.0, (w->est - walk) * 1000.0, w->faced ? "en ese mismo fotograma" : "NO hecho en el fotograma (se hace ahora)",
	            [&] { float me[3] {}, y = 0; return Loader::DemonsSoulsWarp::PlayerPlace(me, &y) ? Dist3(me, kArenas[b].bp) : -1.0f; }(), BossLogic(b));
	if (st == 2)
		std::printf("[bossrush] %s: LUCHA puesto a %.0f ms del fin real del paseo (objetivo %.0f ms, error %+.0f ms); andar desde el 1er 0.15 m: previsto %.0f ms "
		            "(%s), real %.0f ms (empezo a +%.0f ms del inicio del paseo); paseo previsto %.0f ms, real %.0f ms\n", kBosses[b].name,
		            (w->end - g_cd_lucha.load()) * 1000.0, kLuchaLead * 1000.0, (w->end - g_cd_lucha.load() - kLuchaLead) * 1000.0, w->est_move * 1000.0,
		            w->known ? "medido de este jefe" : "SIN medida de este jefe: valor por defecto; la proxima vez el suyo",
		            w->move_start > 0.0 ? (w->end - w->move_start) * 1000.0 : -1.0, w->move_start > 0.0 ? (w->move_start - w->start) * 1000.0 : -1.0,
		            w->est * 1000.0, walk * 1000.0);
	{ // (brabre) the opening over the walk, all in ms from the fire (-1: none)
		const double full = g_cd_full.load();
		const auto   ms   = [&](double t) { return t > 0.0 ? (t - w->fire) * 1000.0 : -1.0; };
		std::printf("[bossrush] %s: apertura de nuestra niebla (ms desde el disparo): disparo 0, inicio del paseo %+.0f, 1er 0.15 m andado %+.0f, camara detras %+.0f (%s, %d escritura(s), "
		            "giro %.1f -> %.1f), INICIO DE APERTURA %+.0f, APERTURA COMPLETA %s, FIN DEL PASEO %+.0f; %s\n",
		            kBosses[b].name, ms(w->start), ms(w->move_start), ms(w->cam_ok),
		            w->cam_state == 2 ? "leida en la camara" : w->cam_state < 0 ? "NO quedo: se abre en el fin del paseo, como antes" : "sin confirmar", w->cam_writes,
		            w->cam_yaw0 * 57.29578f, w->cam_face * 57.29578f, ms(w->open > 0.0 ? w->open : (st == 2 ? w->end : -1.0)),
		            full > 0.0 && w->open > 0.0 ? (std::to_string(static_cast<int>(ms(full))) + (full <= w->end || st != 2 ? " (antes del fin del paseo)" : " (DESPUES del fin del paseo)")).c_str()
		                                        : (w->open > 0.0 ? ("prevista +" + std::to_string(static_cast<int>(ms(w->open) + kOpenWalk * 1000.0))).c_str() : "en el CERO (+1400 ms)"),
		            ms(st == 2 ? w->end : -1.0),
		            w->open > 0.0 ? "se ve al personaje atravesar la niebla del jefe" : "nuestra niebla se abrio en el CERO (fin del paseo)");
	}
	if (w->turn_skipped)
		std::printf("[bossrush] %s: giro previo NO tomado como fin del paseo (su OnChrAnimEnd se registra con el giro; fin = animacion terminada tras andar >= 0.5 m); andado %.1f m desde la puerta\n",
		            kBosses[b].name, std::hypot(w->last[0] - w->p0[0], w->last[2] - w->p0[2]));
	std::fflush(stdout);
	if (kBosses[b].flag == kAllantFlag) { // (brallant) the fight's own start: OnEvent_422 = OnRegionIn(422, 10000, 2061) (MSB box 20 x 24 x 10 at 9 -589 -261)
		float me[3] {}, y = 0;
		const bool ok = Loader::DemonsSoulsWarp::PlayerPlace(me, &y);
		const bool in = ok && std::fabs(me[0] - 9.0f) <= 10.0f && std::fabs(me[2] + 261.0f) <= 12.0f && me[1] >= -589.5f && me[1] <= -579.0f;
		std::printf("[bossrush] Rey Allant: tras el paseo jugador en %.2f %.2f %.2f: %s de la region 2061 (z -273..-249; OnEvent_422 del juego: EnableLogic 821, barra 4000, musica M29); IA del jefe %d\n",
		            me[0], me[1], me[2], !ok ? "?" : in ? "DENTRO" : "FUERA", BossLogic(b));
	}
	if (st == 2 && w->by_anim && w->move_start > 0.0 && w->end > w->move_start) // (brlucha2) this boss's own walk, for its next crossing
		SaveWalk(kBosses[b].flag, std::clamp(walk, 0.5, 8.0), std::clamp(w->end - w->move_start, 0.3, 8.0));
	return w->start > 0.0;
}
// (brfalso) The safety net when the player could not be put at the fog door (or fell): back at the arena's start 99x
// (the point WaitArena saw him standing on), facing the boss, and the boss's logic ON, never left falling.
// EnableLogic natively: Ghidra (01.007.000) FUN_00331700(chr, on) is all of it: ChrCtrl (chr +0x38) +0xf0 =
// (+0xf0 & 0xfe) | on (the Lua proxy FUN_001fa530 finds the chr by entity, FUN_00350930, and calls it). Returns true
// once standing there.
bool SafeAtStart(int b) {
	using namespace std::chrono_literals;
	const Arena& ar = kArenas[b];
	float        bpos[3] {};
	int32_t      hp = -1;
	BossState(b, bpos, &hp);
	if (hp < 0) std::memcpy(bpos, ar.bp, sizeof(bpos));
	const float face  = std::atan2(bpos[0] - ar.sp[0], bpos[2] - ar.sp[2]);
	const float at[3] = {ar.sp[0], ar.sp[1] + 0.3f, ar.sp[2]};
	float       xyz[3] {}, yaw = 0;
	int         res = 0, attempt = 0;
	for (attempt = 1; attempt <= 3 && res != 1; attempt++) {
		const auto t0     = std::chrono::steady_clock::now();
		bool       posted = false;
		const auto req    = PostWarp(at, BodyYaw(face), &posted); // (brespalda) facing the boss: body yaw + 180
		for (int i = 0; posted && i < 100 && req->done.load() == 0; i++) std::this_thread::sleep_for(50ms);
		long long consumed = -1;
		res                = req->done.load() == 1 ? WatchPlaced(*req, at, xyz, &consumed, 0, t0) : 0;
	}
	auto ai = std::make_shared<std::atomic<int>>(0);
	Inv::Post([ai, ent = ar.ent, ent2 = ar.ent2] {
		int n = 0;
		for (const int32_t id: {ent, ent2}) {
			const uint64_t c = id >= 0 ? ChrByEntity(id) : 0, ctrl = c ? Rd64(c + 0x38) : 0;
			if (ctrl == 0) continue;
			auto* f = reinterpret_cast<volatile uint8_t*>(ctrl + 0xf0);
			*f      = static_cast<uint8_t>(*f | 1u); // (FUN_00331700(chr, 1))
			n++;
		}
		*ai = n > 0 ? 1 : -1;
	});
	for (int i = 0; i < 50 && ai->load() == 0; i++) std::this_thread::sleep_for(100ms);
	Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw);
	std::printf("[bossrush] %s: RED DE SEGURIDAD: jugador al punto %d de la arena (%.2f %.2f %.2f): %s en %.2f %.2f %.2f (%d intento(s)); IA del jefe encendida (FUN_00331700): %s, ahora %d\n",
	            kBosses[b].name, ar.spawn, ar.sp[0], ar.sp[1], ar.sp[2], res == 1 ? "QUIETO" : "NO asentado", xyz[0], xyz[1], xyz[2], attempt - 1,
	            ai->load() == 1 ? "SI" : "NO", BossLogic(b));
	std::fflush(stdout);
	FaceBoss(b, "red de seguridad");
	return res == 1;
}
// (brdentro) After the game's walk through the fog: is the player INSIDE the arena? Penetrador (log 20261203-075854,
// MSB m02_02: region 2893 "ボス進入領域" box at -125.55 89.70 702.05, its wall o2531 (1997) at -124.65 702.66 rotY 20,
// the turn point 2889 "PC目標ポイント" -110 90 742, the boss 802 at -114.0 731.8): the user saw him "out of the stage".
// Measured along the walk (the door's box centre -> its turn point): past the box's far side (half its smaller size)
// and nearer the boss than the box centre = DENTRO; else FUERA and the safety net (SafeAtStart: the arena's start 99x,
// facing the boss, its logic on). Logged for every boss, with where he faces.
bool InsideAfterWalk(int b) {
	const FogDoor* d = FogOf(b);
	if (d == nullptr) return true;
	float me[3] {}, yaw = 0, bpos[3] {};
	int32_t hp = -1;
	if (!Loader::DemonsSoulsWarp::PlayerPlace(me, &yaw)) {
		std::printf("[bossrush] %s: tras el paseo: ? (jugador no legible)\n", kBosses[b].name);
		std::fflush(stdout);
		return true;
	}
	if (BossState(b, bpos, &hp) != 0) std::memcpy(bpos, kArenas[b].bp, sizeof(bpos));
	float dx = d->to[0] - d->box[0], dz = d->to[2] - d->box[2];
	const float n = std::sqrt(dx * dx + dz * dz);
	if (n > 0.01f) dx /= n, dz /= n;
	else dx = 0, dz = 1;
	const float past    = (me[0] - d->box[0]) * dx + (me[2] - d->box[2]) * dz;
	const float limit   = 0.5f * std::min(d->dims[0], d->dims[1]);
	const float me_boss = std::hypot(bpos[0] - me[0], bpos[2] - me[2]), door_boss = std::hypot(bpos[0] - d->box[0], bpos[2] - d->box[2]);
	bool        in      = past >= limit && me_boss < door_boss;
	const char* arena   = "";
	if (b == 2) { // (brarena) Penetrador: inside the boss-logic region 2885 (box 22 x 45.5 x 1.8 at -116.39 89.81 725.20, rotY 20)?
		const float r = 20.0f / 57.29578f, ex = me[0] + 116.39f, ez = me[2] - 725.20f;
		const float lx = ex * std::cos(r) - ez * std::sin(r), lz = ex * std::sin(r) + ez * std::cos(r), ly = me[1] - 89.81f;
		const bool  in2885 = std::fabs(lx) <= 11.0f && std::fabs(lz) <= 22.75f && ly >= -0.5f && ly <= 1.8f;
		arena = in2885 ? "; region de combate 2885: DENTRO" : "; region de combate 2885: FUERA";
		in    = in && in2885;
	}
	const float face    = std::atan2(bpos[0] - me[0], bpos[2] - me[2]);
	const float off     = std::fabs(WrapPi(Facing(yaw) - face)); // (brespalda) where he faces = body yaw + 180
	constexpr float kDeg = 57.29578f;
	float           ang[4] {}; // (the body's whole angle vector: whether the walk left it in another form than {0, yaw, 0})
	{
		const uint64_t chr = PlayerChr(), ctrl = chr ? Rd64(chr + 0x38) : 0, body = ctrl ? Rd64(ctrl + 0x20) : 0;
		if (body != 0) Gr(body + 0x10, ang, sizeof(ang));
	}
	std::printf("[bossrush] %s: tras el paseo: %s (jugador en %.2f %.2f %.2f: %.2f m mas alla del centro de la puerta hacia la arena, limite %.2f; a %.1f m del jefe, la puerta a %.1f m); "
	            "mira %s (personaje mira hacia %.1f, al jefe %.1f; angulos del cuerpo +0x10: %.3f %.3f %.3f %.3f)%s\n",
	            kBosses[b].name, in ? "DENTRO" : "FUERA", me[0], me[1], me[2], past, limit, me_boss, door_boss,
	            off < 0.35f ? "al jefe" : off > 2.5f ? "AL REVES (de espaldas al jefe)" : "de lado", Facing(yaw) * kDeg, face * kDeg, ang[0], ang[1], ang[2], ang[3], in ? arena : ": red de seguridad (punto de inicio de la arena)");
	std::fflush(stdout);
	return in;
}
void End(const char* why);
void TravelFail(const Boss& boss, const std::string& why) { // (g_m NOT held) the fog lifts, the reason shown, back home
	std::printf("[bossrush] %s: NO se pudo llegar al jefe: %s; vuelta a donde estabas\n", boss.name, why.c_str());
	std::fflush(stdout);
	g_fight = -1;
	{
		std::lock_guard lock(g_m);
		Say(std::string(I18n::T("No se pudo llegar al jefe: ")) + why);
	}
	Notice(std::string(I18n::T("No se pudo llegar al jefe: ")) + why, 'W');
	End("No se pudo llegar al jefe.");
}
// (brcine) Travel thread: a cinematic of the game playing (CinePlaying) is left alone, nothing written meanwhile (no
// warp, no turn, no camera): wait for its end (the user leaving the rush stops it; 5 min at most), then for the player's
// control: on the game thread, no event animation of his (FUN_00334440, as CrossFog) and no warp of the game's own
// pending (ChrCtrl +0xfc), twice 100 ms apart, 5 s at most. Logged. true: a cinematic was there.
bool WaitCine(int b, const char* when) {
	using namespace std::chrono_literals;
	if (CinePlaying() != 1) return false;
	const double t0 = Anim::Now();
	std::printf("[bossrush] %s: CINEMATICA del juego en curso (%s; RemoMan *(0x2e9d300)+0x140 = 1): nuestra niebla abierta, nada escrito hasta que acabe; IA del jefe %d\n",
	            kBosses[b].name, when, BossLogic(b));
	std::fflush(stdout);
	while (CinePlaying() == 1 && g_phase.load() == Phase::Active && Anim::Now() - t0 < 300.0) std::this_thread::sleep_for(50ms);
	const double end = Anim::Now();
	static constexpr uint8_t kAnimPlaying[16] = {0x55, 0x48, 0x89, 0xe5, 0x53, 0x50, 0x48, 0x8b, 0x47, 0x38, 0x48, 0x89, 0xfb, 0x48, 0x8b, 0x78};
	uint8_t                  code[sizeof(kAnimPlaying)] {};
	const bool               anim_ok = Gr(kEb + 0x334440, code, sizeof(code)) && std::memcmp(code, kAnimPlaying, sizeof(code)) == 0;
	int                      good = 0, polls = 0;
	for (; polls < 50 && good < 2 && g_phase.load() == Phase::Active; polls++) {
		auto r = std::make_shared<std::atomic<int>>(0); // (outlives a late job)
		Inv::Post([r, anim_ok] {
			using AnimPlaying  = bool(KYTY_SYSV_ABI*)(uint64_t chr);
			const uint64_t chr = PlayerChr(), ctrl = chr ? Rd64(chr + 0x38) : 0;
			uint8_t        pending = 1;
			const bool     anim    = anim_ok && chr != 0 && reinterpret_cast<AnimPlaying>(kEb + 0x334440)(chr);
			*r = ctrl != 0 && Gr(ctrl + 0xfc, &pending, 1) && pending == 0 && !anim ? 1 : -1;
		});
		for (int i = 0; i < 20 && r->load() == 0; i++) std::this_thread::sleep_for(10ms);
		good = r->load() == 1 ? good + 1 : 0;
		std::this_thread::sleep_for(100ms);
	}
	float me[3] {}, yaw = 0, bpos[3] {};
	int32_t hp = -1;
	Loader::DemonsSoulsWarp::PlayerPlace(me, &yaw);
	BossState(b, bpos, &hp);
	std::printf("[bossrush] %s: CINEMATICA terminada a los %.1f s (%s); control del jugador %s a +%.0f ms de su fin (sin animacion de evento ni warp pendiente%s); jugador en %.2f %.2f %.2f a %.1f m del jefe; IA del jefe %d\n",
	            kBosses[b].name, end - t0, CinePlaying() == 1 ? "NO: sigue (5 min o fuera del Boss Rush)" : "RemoMan+0x140 a 0", good >= 2 ? "SI" : "NO confirmado",
	            (Anim::Now() - end) * 1000.0, anim_ok ? "" : "; FUN_00334440 distinto: solo el warp", me[0], me[1], me[2], Dist3(me, bpos), BossLogic(b));
	std::fflush(stdout);
	return true;
}
void TravelWorker(int b) {
	using namespace std::chrono_literals;
	struct Flag {
		Flag() { g_traveling = true; }
		~Flag() { g_traveling = false; }
	} traveling; // (bossrush2) no defeat read while the level loads
	const Boss&  boss = kBosses[b];
	const Arena& ar   = kArenas[b];
	g_fight           = -1;
	g_cd_t0           = 0.0;
	g_cd_done         = 0.0;
	g_cd_lucha        = 0.0;
	g_cd_open         = 0.0; // (brabre)
	g_cd_move         = 0.0;
	g_cd_fire         = 0.0;
	g_cd_full         = 0.0;
	g_cine_open       = 0.0; // (brcine)
	g_cine_clear      = 0.0;
	g_cine_hold       = false;
	DsGong::Prepare(); // (brcuenta) the countdown's strikes synthesised here (~0.1 s, this thread), not when they sound
	// 1. The boss's defeated flag to 0 (game thread), read back until it IS 0 (the base of the victory).
	auto cleared = std::make_shared<std::atomic<int>>(0);
	Inv::Post([cleared, f = boss.flag] {
		const uint64_t bits = Rd64(RandoTrofeos::kFlagsPtr);
		if (bits < 0x10000) { *cleared = -1; return; }
		auto* p  = reinterpret_cast<volatile uint8_t*>(bits + (f >> 3u));
		*p       = static_cast<uint8_t>(*p & ~(1u << (f & 7u)));
		if (Victoria()) // (br-victoria) global_event.lua BlockClear2 leaves 4000 / 4047 on after a kill until SoloBlockClear (8 s, in
			for (const uint32_t d: {4000u, 4047u}) { // soul form 11 s): left on, the next death shows no "HAS MUERTO" (OnEvent_4000 returns)
				auto* q = reinterpret_cast<volatile uint8_t*>(bits + (d >> 3u));
				*q      = static_cast<uint8_t>(*q & ~(1u << (d & 7u)));
			}
		*cleared = 1;
	});
	int bit = -1;
	for (int i = 0; i < 50; i++) {
		std::this_thread::sleep_for(100ms);
		std::vector<uint8_t> f;
		bit = cleared->load() == 1 && ReadFlags(&f) ? Bit(f, boss.flag) : -1;
		if (bit == 0) break;
	}
	const bool allant = boss.flag == kAllantFlag; // (bossrush-allant) the Nexus below the stone pillar, see AllantGo
	std::printf("[bossrush] viaje a %s: bandera %u a 0 (%s, leida de vuelta: %d); destino %s, WarpNextStage(%d,%d,0,0,%d) del juego, punto %.1f %.1f %.1f; jefe entidad %d%s\n",
	            boss.name, boss.flag, cleared->load() == 1 ? "hecho" : "FALLO", bit, ar.msb, ar.area, ar.sect, ar.spawn, ar.sp[0], ar.sp[1], ar.sp[2], ar.ent,
	            ar.ent2 >= 0 ? (std::string(" y ") + std::to_string(ar.ent2)).c_str() : "");
	std::fflush(stdout);
	if (bit != 0) return TravelFail(boss, "la bandera del jefe no se pudo poner a 0");
	BossRushSoltar::Pedir(); // (BOSSRUSH-SOLTAR) la marca del mundo que se deja: lo no usado desde aqui se suelta al llegar
	// 2. The game's own warp to the arena's start, and the player standing there.
	if (allant) {
		if (!AllantGo()) return TravelFail(boss, "el viaje al Nexo de abajo no terminó");
	} else {
		if (b == kIdol) PrepWorld(b); // (br-idolo)
		if (!GameWarpRetry(ar.area, ar.sect, ar.spawn)) return TravelFail(boss, "el juego no aceptó el viaje (WarpNextStage)");
		if (const std::string w = WaitArena(b); !w.empty()) return TravelFail(boss, w);
		// (brvivo) The map's own block flags as for a boss never reached; if any changed, the arena loaded again (the
		// same warp) so that Initialize_* reads them.
		if (ApplyLocal(b) == 1) {
			if (!GameWarp(ar.area, ar.sect, ar.spawn)) return TravelFail(boss, "el juego no aceptó el viaje (WarpNextStage, segunda carga)");
			const bool reloaded = WaitLoad(); // (the player already stands at the start: wait for the load itself first)
			std::printf("[bossrush] %s: segunda carga de la arena %s\n", boss.name, reloaded ? "hecha" : "NO vista en 10 s");
			std::fflush(stdout);
			if (const std::string w = WaitArena(b); !w.empty()) return TravelFail(boss, w);
			ApplyLocal(b); // (read back: "ya estaban bien")
		}
	}
	// 3. The boss, by its entity, alive (the map's characters may come a little after the player).
	float   bpos[3] {}, me[3] {}, yaw = 0;
	int32_t hp = -1;
	int     st = -1;
	for (int i = 0; i < 60; i++) {
		st = BossState(b, bpos, &hp);
		if (st == 0 && hp > 0) break;
		std::this_thread::sleep_for(250ms);
	}
	Loader::DemonsSoulsWarp::PlayerPlace(me, &yaw);
	const uint64_t c  = ChrByEntity(ar.ent);
	const int32_t  mx = c ? Rd32s(c + 0x718) : -1;
	std::printf("[bossrush] %s: mapa 0x%08x; entidad %d %s, vida %d/%d en %.1f %.1f %.1f; jugador en %.1f %.1f %.1f (a %.1f m del punto %d, a %.1f m del jefe)\n",
	            boss.name, MapUid(), ar.ent, c ? "encontrada" : "NO encontrada", hp, mx, bpos[0], bpos[1], bpos[2], me[0], me[1], me[2], Dist3(me, ar.sp),
	            ar.spawn, c ? Dist3(me, bpos) : -1.0f);
	BossRushSoltar::Llegado(); // (BOSSRUSH-SOLTAR) mundo nuevo cargado y dibujando: el render suelta el anterior
	::CullNativoReiniciarMundo("Boss Rush: llegada a la arena (mundo nuevo)"); // (12-08 recarga)
	std::fflush(stdout);
	if (st != 0 || hp <= 0) return TravelFail(boss, c ? "el jefe ya está muerto en la arena" : "el jefe no está en la arena (entidad " + std::to_string(ar.ent) + ")");
	// (brini) Every boss: at its fog door, the game's own crossing fired (CrossFog), under the Boss Rush's fog.
	bool crossed = false;
	bool safety = false; // (brfalso) the player left at the start 99x with the boss on (SafeAtStart)
	// (brcine) the boss's intro cinematic already playing on arrival (Viejo Monje): it IS the fight's start, the game's
	// own; nothing put at the fog nor crossed (our fog opens over it, Draw), "¡LUCHA!" once it ends and the player has the
	// control, the boss's logic turned on only if the game left it off.
	bool cine_arrival = false;
	for (int i = 0; i < 5 && !cine_arrival; i++) {
		cine_arrival = CinePlaying() == 1;
		if (!cine_arrival) std::this_thread::sleep_for(100ms);
	}
	const auto after_cine = [&] { // (brcine) the fight's start was the game's cinematic: its logic, then "¡LUCHA!"
		for (int i = 0; i < 20 && BossLogic(b) == 0; i++) std::this_thread::sleep_for(100ms);
		const int before = BossLogic(b);
		if (before == 0) {
			auto ai = std::make_shared<std::atomic<int>>(0);
			Inv::Post([ai, ent = ar.ent, ent2 = ar.ent2] {
				int n = 0;
				for (const int32_t id: {ent, ent2}) {
					const uint64_t ch = id >= 0 ? ChrByEntity(id) : 0, ctrl = ch ? Rd64(ch + 0x38) : 0;
					if (ctrl == 0) continue;
					auto* f = reinterpret_cast<volatile uint8_t*>(ctrl + 0xf0);
					*f      = static_cast<uint8_t>(*f | 1u); // (FUN_00331700(chr, 1))
					n++;
				}
				*ai = n > 0 ? 1 : -1;
			});
			for (int i = 0; i < 50 && ai->load() == 0; i++) std::this_thread::sleep_for(100ms);
		}
		const double now = Anim::Now(); // "¡LUCHA!" now (DrawCountdown; held by g_cine_hold until kCineCtrl after the end)
		g_cd_boss  = b;
		g_cd_lucha = now;
		g_cd_done  = now;
		g_cd_t0    = now;
		std::printf("[bossrush] %s: tras la cinematica: sin niebla del jefe que cruzar (la presentacion es su inicio); IA del jefe %d%s; LUCHA ahora\n",
		            boss.name, BossLogic(b), before == 0 ? " (estaba apagada: encendida, FUN_00331700)" : " (la puso el juego)");
		std::fflush(stdout);
		safety = true; // (no "cross the fog" in the status line)
	};
	if (cine_arrival) {
		WaitCine(b, "al llegar a la arena: la presentacion del jefe");
		after_cine();
	} else if (FogOf(b) != nullptr) {
		const bool at = PutAtFog(b);
		std::this_thread::sleep_for(300ms);
		FaceOut faced;
		crossed = at && CrossFog(b, &faced);
		if (crossed) {
			WaitCine(b, "durante el paseo por la niebla");  // (brcine) its intro cut the walk (Penetrador 1036, Falso Rey 1540...)
			FaceBoss(b, "tras cruzar la niebla", &faced); // (brcam) (brsync) its first write on the walk's last frame
			if (!InsideAfterWalk(b)) SafeAtStart(b);      // (brdentro) left outside the door: the safety net
		}
		else if (!at && WaitCine(b, "al colocar en la niebla")) after_cine(); // (brcine) it began meanwhile (the warp is not applied during it)
		else if (!at && !allant) safety = true, SafeAtStart(b); // (Allant: his own 10 m placement below)
	}
	if (allant && !crossed && !safety) { // (brcine: not after a cinematic) (bossrush-allant) the lower Nexus is long: the player put 10 m from him, facing him (the warp request)
		float dx = me[0] - bpos[0], dz = me[2] - bpos[2];
		const float d = std::sqrt(dx * dx + dz * dz);
		if (d > 0.1f) dx /= d, dz /= d;
		else dx = 0, dz = 1;
		const float to[3] = {bpos[0] + dx * 10.0f, bpos[1] + 0.5f, bpos[2] + dz * 10.0f};
		const float face  = std::atan2(-dx, -dz);
		Inv::Post([to, face] {
			const uint64_t chr = PlayerChr(), ctrl = chr ? Rd64(chr + 0x38) : 0, body = ctrl ? Rd64(ctrl + 0x20) : 0;
			float          ang[4] {};
			if (body == 0 || !Libs::LibKernel::Memory::NativeGuardedRead(ang, reinterpret_cast<const void*>(body + 0x10), 16)) return;
			ang[1]             = BodyYaw(face); // (brespalda) facing him
			const float pos[4] = {to[0], to[1], to[2], 1.0f};
			auto*       request = reinterpret_cast<uint8_t*>(ctrl);
			std::memcpy(request + 0x100, pos, sizeof(pos));
			std::memcpy(request + 0x110, ang, sizeof(ang));
			std::atomic_signal_fence(std::memory_order_seq_cst);
			*reinterpret_cast<volatile uint16_t*>(request + 0xfc) = 1;
		});
		std::this_thread::sleep_for(1s);
		FaceBoss(b, "Allant a 10 m"); // (brcam)
	}
	// 4. The flag still 0 after the load (the base), then the fight watched by Tick.
	{
		std::vector<uint8_t> f;
		bit = ReadFlags(&f) ? Bit(f, boss.flag) : -1;
	}
	if (bit != 0) return TravelFail(boss, "la bandera del jefe volvió a 1 al cargar (" + std::to_string(bit) + ")");
	g_fight_seen0 = false;
	g_fight       = b;
	g_fight_gen++;
	if (Victoria())
		std::printf("[bossrush] %s: combate vigilado (victoria = bandera %u de 0 a 1, leida a 0 tras cargar; o entidad %d%s muerta %lld s sin bandera)\n", boss.name, boss.flag,
		            ar.ent, ar.ent2 >= 0 ? (" y " + std::to_string(ar.ent2)).c_str() : "", static_cast<long long>(DsBossVictoria::kBodyMs / 1000));
	else
		std::printf("[bossrush] %s: combate vigilado (victoria = bandera %u de 0 a 1 + entidad %d muerta + jugador en la arena)\n", boss.name, boss.flag, ar.ent);
	if (const long long won = g_won_at.exchange(0); won > 0)
		std::printf("[bossrush] tiempos: de la victoria anterior al combate siguiente %.1f s\n", static_cast<double>(SteadyMs() - won) / 1000.0);
	std::fflush(stdout);
	std::lock_guard lock(g_m);
	Say(std::string(I18n::T("Lucha contra: ")) + I18n::T(boss.name) + (!crossed && !safety && !allant && FogOf(b) != nullptr ? std::string(" · ") + I18n::T("Atraviesa la niebla para empezar") : std::string()));
	// (brjuez) The Judge (Adjudicator, m03_01_00_00_eventboss.lua BossInit_Sinpansya) takes HP damage only on its head (event
	// body 4748 "Ragdoll_Head01", rates 1.0 / 1.0): the belly (4740, CreateEventBodyPlus 423.7 HP, rates 1 / 0.0) only knocks
	// it down when emptied (OnEvent_4740 -> SetEventCommand(804, 300)), the limbs and the fat (4746 / 4747, rate 0.0,
	// AddEventParts_Ignore) repel. The game's own design (log 20261203-024408: every hit on it damage 0), said on screen.
	if (b == 10) Notice(std::string(I18n::T("Juez")) + ": " + I18n::T("solo le hace daño el pájaro de la cabeza; golpea la espada del vientre para derribarlo"), 'W');
}
void TravelNext() { // (g_m held)
	if (g_queue.empty()) return;
	g_current = g_queue.front();
	g_queue.pop_front();
	if (Victoria()) g_traveling = true; // (br-victoria) from the order itself, not from the thread's first line
	std::thread(TravelWorker, g_current).detach();
}

// ---- Entering / leaving ----
void Enter(int boss) { // boss: -1 the sandbox only (=1) or all defeated in order (=2); else one (=2)
	const std::string why = Refusal();
	std::lock_guard   lock(g_m);
	if (!why.empty()) {
		Say(I18n::T(why.c_str()));
		return;
	}
	if (g_phase.load() != Phase::Off) return;
	g_phase = Phase::Entering;
	g_queue.clear();
	g_current = -1;
	g_won     = 0;
	g_chain   = boss < 0; // (brpos1) one boss chosen: only that one; the next only with "all in order"
	g_fight   = -1;
	g_cd_t0    = 0.0; // (brsync) no zero of an earlier rush (Draw opens the fog on it)
	g_cd_done  = 0.0;
	g_cd_lucha = 0.0;
	g_cd_open  = 0.0; // (brabre)
	g_cd_move  = 0.0;
	g_cd_fire  = 0.0;
	g_cd_full  = 0.0;
	g_cine_open  = 0.0; // (brcine)
	g_cine_clear = 0.0;
	g_cine_hold  = false;
	g_rush_id++;          // (brpos1) Tick's flag snapshot of an earlier rush is not this one's base
	g_leave_lost = false; // (brmuerte) the way back's words: "HAS PERDIDO" only after a death
	g_death_go   = false;
	g_won_at     = 0;
	g_allant_in  = false;
	Say(I18n::T("Copia de seguridad de tu partida..."));
	std::thread([boss] {
		using namespace std::chrono_literals;
		// (bossrush2) =2: first the game's own save of the state now (what the way back loads) and what is checked after.
		if (Mode() == 2) {
			std::string err2;
			State       st;
			if (!ReadState(&st)) err2 = "no se puede leer el estado de la partida";
			else if (!SnapshotNow(&err2)) st.ok = false;
			if (!st.ok || !err2.empty()) {
				std::lock_guard lock(g_m);
				g_phase = Phase::Off;
				Say(std::string(I18n::T("No se pudo entrar: ")) + err2);
				return;
			}
			ReadState(&st); // (again, right after the game's save: the state the way back must give)
			g_entry = st;
			std::printf("[bossrush] entrada: mapa 0x%08x, lugar %s %.2f %.2f %.2f giro %.2f, almas %d, forma %d, objetos %d, nivel %d, mundo de las banderas %d\n", st.map,
			            st.place ? "leido" : "NO leido", st.xyz[0], st.xyz[1], st.xyz[2], st.yaw, st.souls, st.form, st.items, st.level, st.area);
			std::fflush(stdout);
		}
		// The game idle for 0.8 s (no slot mounted, no save file open), then the copy (Begin refuses a torn one).
		std::string where, err = "el juego no dejó de guardar en 15 s";
		bool        ok = false;
		for (int i = 0; i < 150 && !ok; i++) {
			if (Libs::SaveData::MountedSlots() == 0 && Libs::LibKernel::FileSystem::OpenSaveWrites() == 0) {
				std::this_thread::sleep_for(800ms);
				if (Libs::SaveData::MountedSlots() != 0 || Libs::LibKernel::FileSystem::OpenSaveWrites() != 0) continue;
				Libs::SaveData::FlushAll();
				std::vector<uint8_t> flags;
				if (!ReadFlags(&flags)) {
					err = "no se pueden leer las banderas del juego";
					break;
				}
				ok = BR::Begin(Root(), Libs::SaveData::TitleId(), flags, &where, &err);
				if (!ok && err.find("prueba otra vez") == std::string::npos) break;
			} else {
				std::this_thread::sleep_for(100ms);
			}
		}
		// (bossrush2) =2: the game's saves into the sandbox from now on (the copy above is the real save as it is now).
		if (ok && Mode() == 2 && !Libs::SaveData::SetSandbox(true, 15000)) {
			ok  = false;
			err = "el juego no dejó de guardar en 15 s";
			BR::Finish(Root()); // (nothing changed: the marker closed)
		}
		std::lock_guard lock(g_m);
		if (!ok) {
			g_phase = Phase::Off;
			Say(std::string(I18n::T("No se pudo entrar: ")) + err);
			return;
		}
		g_phase = Phase::Active;
		g_panel = false;
		if (Mode() == 2 && boss >= 0) g_queue.push_back(boss);
		if (Mode() == 2 && boss < 0) {
			std::vector<uint8_t> f;
			ReadFlags(&f);
			for (int i = 0; i < kBossCount; i++)
				if (CanTravel(kBosses[i]) && Bit(f, kBosses[i].flag) == 1) g_queue.push_back(i);
			// (br-allant2) King Allant always closes the whole rush (defeated or not in this save)
			if (!g_queue.empty() && AllantTravel() && g_queue.back() != kBossCount - 1) g_queue.push_back(kBossCount - 1);
			std::string list;
			for (const int i: g_queue) list += std::string(list.empty() ? "" : ", ") + kBosses[i].name;
			std::printf("[bossrush] todos en orden: %zu combate(s): %s\n", g_queue.size(), list.c_str());
			std::fflush(stdout);
		}
		const char* in = Mode() == 2 ? "Boss Rush: dentro. Al terminar vuelves a donde estabas, sin cerrar el juego."
		                             : "Boss Rush: dentro. Tu partida está a salvo en la copia.";
		Say(I18n::T(in));
		Notice(I18n::T(in), 'W');
		if (Mode() == 2 && g_queue.empty() && Victoria()) { // (br-victoria) no boss defeated in this save: nothing to fight, home again
			std::printf("[bossrush] ningun jefe que luchar en esta partida: vuelta a donde estabas\n");
			std::fflush(stdout);
			std::thread([] {
				std::this_thread::sleep_for(500ms);
				End("Boss Rush abandonado."); // (takes g_m)
			}).detach();
			return;
		}
		if (Mode() == 2) TravelNext();
	}).detach();
}

void Leave(const char* why) { // why: Spanish key
	Phase expected = Phase::Active;
	if (!g_phase.compare_exchange_strong(expected, Phase::Leaving)) return;
	{
		std::lock_guard lock(g_m);
		g_panel      = false;
		g_leave_text = I18n::T("Restaurando tu partida...");
		std::printf("[bossrush] salida: %s (%d jefe(s) derrotado(s))\n", why, g_won);
		std::fflush(stdout);
	}
	std::thread([why] {
		using namespace std::chrono_literals;
		Libs::SaveData::BlockForExit(12000, 800); // (the F1 path: no save starts after it)
		Libs::SaveData::FlushAll();
		std::string err;
		const bool  ok = BR::RestoreNow(Root(), &err);
		{
			std::lock_guard lock(g_m);
			g_leave_text = std::string(I18n::T(why)) + "\n" +
			               (ok ? I18n::T("Partida restaurada. El juego se cierra: pulsa JUGAR para recibir tus recompensas.")
			                   : std::string(I18n::T("AVISO: no se pudo restaurar ahora; se hará al arrancar. ")) + err);
		}
		Bump();
		std::this_thread::sleep_for(ok ? 4s : 8s);
		RequestQuit(); // (estado=activo if it failed: RecoverAtStart restores it before the next start)
	}).detach();
}

// (br-sin-recarga-muerte 12-08) GHIDRA: el Lua de muerte (global_event.lua SoloPlayDeath_2) llama a WarpNextStageKick, cuya
// funcion nativa es FUN_00219c80 (registrada en FUN_002455c0 @0x256a58: lea 0x219c80 -> 0x27b4e98, nombre "WarpNextStageKick"
// @0x2494bad): FUN_002f1110(1) (pide la recarga del mapa), y el ChrIns del jugador (+0x94 = FUN_00329b70 del evento 10000,
// FUN_00431830 sobre +0x130). Log 20261208-032537: nuestra cp11_gameLoad salio a +6192 ms de la vida 0 y el Kick del juego a
// +6211 ms: DOS cargas de mundo encima (la de muerte + la nuestra). Mientras dura la muerte en el Boss Rush, la entrada de
// FUN_00219c80 pasa a "xor eax,eax ; ret" (31 c0 c3): la carga de muerte no se pide y la nuestra (cp11_gameLoad, que repone
// vida, forma, banderas, mancha de sangre: "comprobacion") es la UNICA. Se quita al acabar la vuelta (bien o mal).
std::atomic<bool> g_kick_bloq {false};
bool KickBlock(bool on) {
	static const uint8_t kOld[8] = {0x55, 0x48, 0x89, 0xe5, 0x53, 0x50, 0xbf, 0x01};
	static const uint8_t kNew[8] = {0x31, 0xc0, 0xc3, 0xe5, 0x53, 0x50, 0xbf, 0x01};
	auto*   p   = reinterpret_cast<volatile long long*>(kEb + 0x219c80);
	uint8_t cur[8] {};
	if (!Libs::LibKernel::Memory::NativeGuardedRead(cur, reinterpret_cast<const void*>(kEb + 0x219c80), 8)) return false;
	const uint8_t* from = on ? kOld : kNew;
	const uint8_t* to   = on ? kNew : kOld;
	if (std::memcmp(cur, to, 8) == 0) return g_kick_bloq = on, true;
	if (std::memcmp(cur, from, 8) != 0) {
		std::printf("[bossrush] recarga de muerte del juego: bytes distintos en FUN_00219c80: sin cambio\n");
		std::fflush(stdout);
		return false;
	}
	DWORD prev = 0;
	if (VirtualProtect(const_cast<long long*>(p), 8, PAGE_EXECUTE_READWRITE, &prev) == 0) return false;
	long long o = 0, n = 0;
	std::memcpy(&o, from, 8);
	std::memcpy(&n, to, 8);
	const bool ok = InterlockedCompareExchange64(p, n, o) == o;
	VirtualProtect(const_cast<long long*>(p), 8, prev, &prev);
	FlushInstructionCache(GetCurrentProcess(), const_cast<long long*>(p), 8);
	if (ok) g_kick_bloq = on;
	std::printf("[bossrush] recarga de muerte del juego (WarpNextStageKick, FUN_00219c80): %s\n",
	            !ok ? "NO cambiado" : on ? "ANULADA (muerte -> una sola carga, la nuestra)" : "devuelta a la normal");
	std::fflush(stdout);
	return ok;
}

// (br-nexo 12-08) Al MORIR o al MATAR al jefe (fin del Boss Rush): la UNICA carga (cp11_gameLoad) lleva al NEXO, no al
// sitio de la partida guardada. GHIDRA (eboot 01.007.000): cp11_gameLoad = FUN_002ed0c0: lee el fichero (FUN_0082e850),
// el cargador de la partida (*(0x278e338) vtable +0x38: banderas, almas, forma, inventario, tendencias, mancha de sangre,
// MAPUID -> WorldMap *(0x27bf378) +0xc, posicion guardada +0xbb0/+0xbc0 con +0xbd0 = 1 (FUN_002ed970), +0xbe0
// (FUN_002ed9a0)), y luego FUN_002ed6f0: FUN_01471ba0(MAPUID>>24, (MAPUID>>16)&0xff, -1, WorldMap+0x30, &W, &L) ->
// "+cp11_loadLevel W L forceReload=true unlockArchstones=false" (FUN_0081a990), y tras el comando vuelve a poner
// +0xbb0/+0xbc0, +0xbd0 = 1, +0xbe0 = 1 (la posicion guardada) y +0x90 = el init pos guardado (r12d, leido antes).
// La colocacion del jugador al cargar (FUN_00795384): si +0xbe0 (FUN_002f1ad0) -> la posicion guardada (FUN_002ed940);
// si no -> el punto de inicio del mapa por +0x90 (FUN_003ec1b0). FUN_01471ba0(1, 0) da W 0 L 1: el Nexo (lo mismo que
// "cp11_loadLevel 0 1" de AllantGo, init pos -1: la llegada normal al Nexo, arriba).
// Por eso, SOLO mientras dura la vuelta, 5 cambios dentro de FUN_002ed6f0 (todo lo demas de la carga queda igual):
//  0x2ed74a  bextr eax,edi,esi; shr edi,0x18 (c4 e2 78 f7 f7 c1 ef 18) -> xor esi,esi; mov edi,1; nop: area 1, bloque 0
//  0x2ed765  jne (75 20) -> nop nop: copia siempre +0xbb0/+0xbc0 (memoria valida; luego no se usa)
//  0x2ed787  mov r12d,[rax+0x90] (44 8b a0 90 00 00 00) -> mov r12d,-1; nop: +0x90 = -1 (punto de inicio por defecto)
//  0x2ed87f  jne (75 2e) -> nop nop, y 0x2ed8a1 / 0x2ed8a8 movb $1 -> movb $0: +0xbd0 = 0 y +0xbe0 = 0 (sin posicion guardada)
// FUN_002ed6f0 solo lo llaman cp11_gameLoad (0x2ed1d0) y otras dos cargas de partida (0x69e2c, 0x2ed6a0), que no corren
// mientras dura nuestra vuelta; se devuelve a lo original al acabar la carga (bien o mal).
struct NexoBytes {
	uint64_t    addr;
	uint8_t     n;
	uint8_t     old_[8], new_[8];
};
constexpr NexoBytes kNexoPatch[] = {
	{0x2ed74a, 8, {0xc4, 0xe2, 0x78, 0xf7, 0xf7, 0xc1, 0xef, 0x18}, {0x31, 0xf6, 0xbf, 0x01, 0x00, 0x00, 0x00, 0x90}},
	{0x2ed765, 2, {0x75, 0x20}, {0x90, 0x90}},
	{0x2ed787, 7, {0x44, 0x8b, 0xa0, 0x90, 0x00, 0x00, 0x00}, {0x41, 0xbc, 0xff, 0xff, 0xff, 0xff, 0x90}},
	{0x2ed87f, 2, {0x75, 0x2e}, {0x90, 0x90}},
	{0x2ed8a1, 7, {0xc6, 0x81, 0xd0, 0x0b, 0x00, 0x00, 0x01}, {0xc6, 0x81, 0xd0, 0x0b, 0x00, 0x00, 0x00}},
	{0x2ed8a8, 7, {0xc6, 0x81, 0xe0, 0x0b, 0x00, 0x00, 0x01}, {0xc6, 0x81, 0xe0, 0x0b, 0x00, 0x00, 0x00}},
};
std::atomic<bool> g_nexo_on {false};
bool NexoPatch(bool on) {
	for (const auto& b: kNexoPatch) { // all of them as expected (either side) before touching anything
		uint8_t cur[8] {};
		if (!Libs::LibKernel::Memory::NativeGuardedRead(cur, reinterpret_cast<const void*>(kEb + b.addr), b.n) ||
		    (std::memcmp(cur, on ? b.old_ : b.new_, b.n) != 0 && std::memcmp(cur, on ? b.new_ : b.old_, b.n) != 0)) {
			std::printf("[bossrush] vuelta al Nexo: bytes distintos en FUN_002ed6f0 (0x%llx): sin cambio\n", static_cast<unsigned long long>(b.addr));
			std::fflush(stdout);
			return false;
		}
	}
	if (on) g_nexo_on = true; // (a half-done patch is still undone after the load: each row accepts either side)
	for (const auto& b: kNexoPatch) {
		auto* p    = reinterpret_cast<uint8_t*>(kEb + b.addr);
		DWORD prev = 0;
		if (VirtualProtect(p, b.n, PAGE_EXECUTE_READWRITE, &prev) == 0) return false;
		std::memcpy(p, on ? b.new_ : b.old_, b.n);
		VirtualProtect(p, b.n, prev, &prev);
		FlushInstructionCache(GetCurrentProcess(), p, b.n);
	}
	g_nexo_on = on;
	std::printf("[bossrush] vuelta al Nexo (FUN_002ed6f0 de cp11_gameLoad): %s\n", on ? "PUESTA (la carga va al Nexo, punto de inicio normal)" : "devuelta a la normal");
	std::fflush(stdout);
	return true;
}
// KYTY_BOSSRUSH_NEXO=0 deja la vuelta de antes (al sitio de la partida guardada). Por defecto: al Nexo.
bool NexoOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_BOSSRUSH_NEXO");
		const bool  b = !(v != nullptr && v[0] == '0');
		std::printf("[bossrush] al morir / al matar al jefe: %s\n", b ? "al NEXO con una sola carga (por defecto; KYTY_BOSSRUSH_NEXO=0 lo quita)" : "a donde estabas (KYTY_BOSSRUSH_NEXO=0)");
		std::fflush(stdout);
		return b;
	}();
	return on;
}
std::atomic<bool> g_back_nexo {false}; // this way back goes to the Nexus (set by Return)

// (br1carga) KYTY_BOSSRUSH_UNA_CARGA=1: the way back after a death with one load (ReturnWorker).
bool UnaCarga() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_BOSSRUSH_UNA_CARGA");
		const bool  b = !(v != nullptr && v[0] == '0'); // (04/12) por defecto
		std::printf("[bossrush] vuelta tras morir: %s\n", b ? "UNA carga (por defecto; KYTY_BOSSRUSH_UNA_CARGA=0 deja dos)" : "dos cargas como antes (KYTY_BOSSRUSH_UNA_CARGA=0)");
		std::fflush(stdout);
		return b;
	}();
	return on;
}
// ---- (bossrush2) =2: back to the place of entry, in memory, without closing the game ----
void GiveRewards(BR::Marker m);
// The player in the world and alive (HP > 0, place readable) for 3 s in a row; false after `seconds`.
bool WaitAlive(int seconds) {
	using namespace std::chrono_literals;
	int ok = 0;
	for (int i = 0; i < seconds * 4; i++) {
		float xyz[3] {}, yaw = 0;
		const uint64_t chr = PlayerChr();
		ok = (chr != 0 && Rd32s(chr + 0x710) > 0 && Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw)) ? ok + 1 : 0;
		if (ok >= 12) return true;
		std::this_thread::sleep_for(250ms);
	}
	return false;
}
// (br-victoria) The way back of a player who dies after his kill, before the load: with one load per death (UnaCarga) the
// game's own reload is stopped and ours goes at once, as a death's; without it, WaitAlive (the game's respawn).
bool WaitAliveOrDead(int seconds) {
	using namespace std::chrono_literals;
	int ok = 0, dead = 0;
	for (int i = 0; i < seconds * 4; i++) {
		float          xyz[3] {}, yaw = 0;
		const uint64_t chr  = PlayerChr();
		const bool     here = chr != 0 && Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw);
		const int32_t  hp   = here ? Rd32s(chr + 0x710) : -1;
		ok   = hp > 0 ? ok + 1 : 0;
		dead = hp == 0 && Rd32s(chr + 0x718) > 1 ? dead + 1 : 0;
		if (ok >= 12) return true;
		if (dead == 2 && UnaCarga()) KickBlock(true);
		if (dead >= 8 && g_kick_bloq.load()) {
			std::printf("[bossrush] vuelta: el jugador ha muerto antes de la carga: una sola carga, la nuestra\n");
			std::fflush(stdout);
			return true;
		}
		std::this_thread::sleep_for(250ms);
	}
	return false;
}
// (brvuelta) Our fog on the way back opens with the game's own entry into the world, not before. Ghidra / the game's
// scripts (global_event.lua, every map): after a load the engine calls InGameStart, the start of play once the
// loading screen goes: proxy:PlayAnimation(10000, 6100) (the arrival / revival motion, with its sound) and
// AliveMotion_ShowWorldTendencyHud 0.5 s later. An event animation of the player is what FUN_00334440 reads (chr +0x38
// +0x18 -> vtable +0x40 on the slots chr +0x128 / +0x130, as the walk through the fog): its 0 -> 1 after the load
// (the player gone, then back) is that frame. Log 20261203-071038: our fog opened at "de vuelta" (3 s alive after the
// load + the checks), before the game's own fog had gone ("se termina antes y queda cutre").
std::atomic<double> g_back_open {0.0};  // the game's entry frame (Anim::Now); 0: not yet
std::atomic<double> g_back_opened {0.0}; // our fog's first dissolving frame (Draw)
std::atomic<int>    g_back_watch {0};    // 1 watching
struct BackTimes {
	double queued = 0, gone = 0, back = 0, entry = 0, off = 0;
	bool   anim_ok = false;
};
BackTimes g_back_t; // (the watcher's thread; read after it ends)
void BackWatch() { // its own thread: one game-thread read a frame (Inv::Post) from the cp11_gameLoad until the entry
	using namespace std::chrono_literals;
	static constexpr uint8_t kAnimPlaying[16] = {0x55, 0x48, 0x89, 0xe5, 0x53, 0x50, 0x48, 0x8b, 0x47, 0x38, 0x48, 0x89, 0xfb, 0x48, 0x8b, 0x78};
	uint8_t                  code[sizeof(kAnimPlaying)] {};
	g_back_t         = {};
	g_back_t.queued  = Anim::Now();
	g_back_t.anim_ok = Gr(kEb + 0x334440, code, sizeof(code)) && std::memcmp(code, kAnimPlaying, sizeof(code)) == 0;
	bool gone = false, back = false;
	while (g_back_watch.load() == 1 && Anim::Now() - g_back_t.queued < 120.0) {
		struct Read {
			std::atomic<int> done {0};
			bool             here = false;
			int              playing = -1;
			double           at = 0;
		};
		auto       r       = std::make_shared<Read>();
		const bool anim_ok = g_back_t.anim_ok;
		if (!Inv::Post([r, anim_ok] {
			    r->at = Anim::Now();
			    const uint64_t chr = PlayerChr();
			    float          xyz[3] {}, yaw = 0;
			    r->here = chr != 0 && Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw);
			    using AnimPlaying = bool(KYTY_SYSV_ABI*)(uint64_t chr);
			    r->playing = anim_ok && r->here ? (reinterpret_cast<AnimPlaying>(kEb + 0x334440)(chr) ? 1 : 0) : -1;
			    r->done    = 1;
		    })) {
			std::this_thread::sleep_for(5ms); // (the game thread not ready: loading)
			continue;
		}
		for (int k = 0; k < 400 && r->done.load() == 0 && g_back_watch.load() == 1; k++) std::this_thread::sleep_for(1ms);
		if (r->done.load() == 0) continue;
		if (!r->here && !gone) gone = true, g_back_t.gone = r->at;
		if (gone && r->here && !back) back = true, g_back_t.back = r->at;
		if (back && r->playing == 1) { // InGameStart's arrival motion: the game's fade-in
			g_back_t.entry = r->at;
			g_back_open    = r->at;
			break;
		}
		if (back && !g_back_t.anim_ok && r->at - g_back_t.back >= 3.0) { // (no reading: as before)
			g_back_open = r->at;
			break;
		}
	}
	g_back_watch = 0;
}
void Leave(const char* why);
void ReturnWorker(std::string why) {
	using namespace std::chrono_literals;
	const auto fail = [&](const std::string& what) { // the safe path: the copy put back and the game closed
		g_back_watch = 0; // (brvuelta)
		if (g_kick_bloq.load()) KickBlock(false); // (br-sin-recarga-muerte)
		if (g_nexo_on.load()) NexoPatch(false);   // (br-nexo)
		std::printf("[bossrush] la vuelta en memoria NO es fiable (%s): via segura (copia restaurada y el juego se cierra)\n", what.c_str());
		std::fflush(stdout);
		g_phase = Phase::Active;
		Leave("No se pudo volver en memoria: se restaura tu partida desde la copia.");
	};
	// 1. A death that was not stopped: the game's own respawn first (the load must not cut its death sequence).
	// (br1carga) KYTY_BOSSRUSH_UNA_CARGA=1 (off by default): after a death, no wait for the game's own respawn reload
	// (SoloPlayDeath_2 WarpNextStageKick, a full map load under our fog): cp11_gameLoad at once, its loadLevel
	// forceReload is then the only load (logs 20261204-072128: two loading screens per death, 10403 and 10686).
	// The checks after the load (comprobacion) stay: anything not matching takes the safe path as before.
	if (UnaCarga() && g_leave_lost.load()) {
		// (br-sin-recarga-muerte) Comprobacion: ninguna otra carga en curso (el jugador en el mundo, la del juego anulada).
		float pxyz[3] {}, pyaw = 0;
		const bool en_mundo = Loader::DemonsSoulsWarp::PlayerPlace(pxyz, &pyaw);
		std::printf("[bossrush] muerte -> vuelta directa: UNA sola carga (la nuestra); recarga de muerte del juego %s; otra carga en curso: %s\n",
		            g_kick_bloq.load() ? "anulada" : "NO anulada (AVISO)", en_mundo ? "no" : "SI (el jugador no esta en el mundo: se espera a que termine)");
		std::fflush(stdout);
		if (!en_mundo && !WaitAlive(90)) return fail("otra carga en curso y el jugador no volvio en 90 s");
	} else if (!(Victoria() ? WaitAliveOrDead(90) : WaitAlive(90))) return fail("el jugador no volvio a estar vivo en 90 s");
	// 2. The game's own load of the state of entry, then its reload of that map at the saved place.
	{
		std::error_code ec;
		const auto      host = SnapHost();
		const bool      there = fs::exists(host, ec);
		std::printf("[bossrush] vuelta: fichero del juego %s %s (%ju bytes)\n", U8Path(host).c_str(), there ? "existe" : "NO existe",
		            there ? fs::file_size(host, ec) : uintmax_t {0});
		std::fflush(stdout);
	}
	uint64_t runs = Loader::DemonsSoulsWarp::CommandsRun(); // (brsave1)
	g_back_open = 0.0, g_back_opened = 0.0; // (brvuelta)
	g_back_watch = 1;
	std::thread(BackWatch).detach();
	// (br-nexo) the one load goes to the Nexus (death / boss killed); if the bytes are not the expected ones: the old way back
	const bool nexo = g_back_nexo.load() && NexoPatch(true);
	if (g_back_nexo.load()) {
		std::printf("[bossrush] %s\n", !nexo ? "vuelta al Nexo NO puesta (bytes distintos): vuelta a donde estabas"
		                               : g_leave_lost.load() ? "muerte -> Nexo directo (una sola carga)" : "jefe muerto -> Nexo directo (una sola carga)");
		std::fflush(stdout);
	}
	// (br-victoria) Asked again (3 times) only when the game RAN the command and refused it or loaded nothing in 15 s: a
	// command still waiting for the game is never given twice (that would be two loads).
	bool gone = false, back = false;
	for (int intento = 1; !back; intento++) {
		if (!Loader::DemonsSoulsWarp::QueueCommand(std::string("+cp11_gameLoad ") + kSnapGuest)) return g_back_watch = 0, fail("cp11_gameLoad no disponible");
		std::printf("[bossrush] vuelta (%s): +cp11_gameLoad %s%s\n", why.c_str(), kSnapGuest, intento > 1 ? (" (intento " + std::to_string(intento) + " de 3)").c_str() : "");
		std::fflush(stdout);
		bool        ran = false;
		int         ran_i = 0;
		std::string bad;
		for (int i = 0; i < 900 && !back; i++) { // 90 s
			if (!ran && Loader::DemonsSoulsWarp::CommandsRun() != runs) {
				ran           = true;
				ran_i         = i;
				const int res = Loader::DemonsSoulsWarp::LastCommandResult();
				std::printf("[bossrush] cp11_gameLoad ejecutado por el juego: resultado %d (0 bien, 3 fallo del juego)\n", res);
				std::fflush(stdout);
				if (res != 0) {
					bad = "cp11_gameLoad rechazado por el juego (resultado " + std::to_string(res) + ")";
					break;
				}
			}
			float xyz[3] {}, yaw = 0;
			const bool here = Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw);
			if (!here) gone = true;
			if (gone && here) back = true;
			if (!Victoria() && i == 150 && !gone) break; // (15 s and no load started: the command did nothing)
			if (Victoria() && !gone && (ran ? i - ran_i >= 150 : i >= 600)) break;
			std::this_thread::sleep_for(100ms);
		}
		if (back) break;
		if (bad.empty()) bad = gone ? "la carga no termino en 90 s" : "cp11_gameLoad no cargo nada";
		if (!Victoria() || !ran || gone || intento >= 3) return fail(bad);
		std::printf("[bossrush] vuelta: %s: se pide otra vez en 2 s\n", bad.c_str());
		std::fflush(stdout);
		std::this_thread::sleep_for(2s);
		runs = Loader::DemonsSoulsWarp::CommandsRun();
	}
	if (!WaitAlive(30)) return fail("el jugador no aparecio tras la carga");
	if (g_kick_bloq.load()) KickBlock(false); // (br-sin-recarga-muerte) la carga ya termino: el juego vuelve a lo normal
	if (g_nexo_on.load()) NexoPatch(false);   // (br-nexo) la carga ya termino
	::CullNativoReiniciarMundo("Boss Rush: vuelta cargada (cp11_gameLoad terminado)"); // (12-08 recarga)
	if (UnaCarga() && g_leave_lost.load()) {
		std::printf("[bossrush] vuelta: una sola carga: jugador vivo tras cp11_gameLoad (si sale otra pantalla de carga despues, la recarga de muerte del juego no se anulo)\n");
		std::fflush(stdout);
	}
	// 3. Checked against the entry.
	State now;
	if (!ReadState(&now)) return fail("no se puede leer el estado tras la carga");
	const State& e        = g_entry;
	const int    d_flags  = DiffBits(e.flags, now.flags), d_flags2 = DiffBits(e.flags2, now.flags2);
	int          d_boss   = 0;
	for (const auto& b: kBosses) d_boss += Bit(e.flags, b.flag) != Bit(now.flags, b.flag);
	const bool   same_t   = std::memcmp(e.tend, now.tend, sizeof(e.tend)) == 0;
	const bool   same_b   = std::memcmp(e.blood, now.blood, sizeof(e.blood)) == 0;
	const float  dx = now.xyz[0] - e.xyz[0], dy = now.xyz[1] - e.xyz[1], dz = now.xyz[2] - e.xyz[2];
	const float  dist = std::sqrt(dx * dx + dy * dy + dz * dz);
	std::printf("[bossrush] comprobacion: mapa 0x%08x/0x%08x, banderas distintas %d (jefes %d, zona 0x2b1c: %d), almas %d/%d, forma %d/%d, nivel %d/%d, "
	            "objetos %d/%d, tendencias %s, mancha de sangre %s, lugar a %.2f m\n",
	            now.map, e.map, d_flags, d_boss, d_flags2, now.souls, e.souls, now.form, e.form, now.level, e.level, now.items, e.items, same_t ? "iguales" : "DISTINTAS",
	            same_b ? "igual" : "DISTINTA", e.place && now.place ? dist : -1.0f);
	std::fflush(stdout);
	if (d_flags != 0 || d_flags2 != 0) { // (brsync) which ones (bit number = event flag below 0x8d0 * 8; zona: from 0x2b1c)
		const auto list = [](const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
			std::string out;
			int         n = 0;
			for (size_t i = 0; i < std::min(a.size(), b.size()); i++)
				for (int k = 0; k < 8; k++)
					if (((a[i] ^ b[i]) >> k) & 1) {
						if (n++ < 24) out += " " + std::to_string(i * 8 + k) + ":" + std::to_string((a[i] >> k) & 1) + "->" + std::to_string((b[i] >> k) & 1);
					}
			return n > 24 ? out + " ..." : out;
		};
		std::printf("[bossrush] comprobacion: banderas distintas (bit: entrada->ahora):%s; zona 0x2b1c:%s\n", list(e.flags, now.flags).c_str(), list(e.flags2, now.flags2).c_str());
		std::fflush(stdout);
	}
	if (nexo) {
		std::printf("[bossrush] vuelta al Nexo: mapa 0x%08x (%s), jugador en %.1f %.1f %.1f, vida %d\n", now.map, now.map == kNexusUid ? "el Nexo" : "NO es el Nexo",
		            now.xyz[0], now.xyz[1], now.xyz[2], PlayerChr() ? Rd32s(PlayerChr() + 0x710) : -1);
		std::fflush(stdout);
		if (now.map != kNexusUid) return fail("la vuelta al Nexo cargo otro mapa");
	} else if (now.map != e.map) return fail("otro mapa");
	// (br-banderas-logicas 12-08) Compared as the game means them (LogicalDiffs, above): world by world (window if loaded,
	// copy otherwise) + the global bytes. Then, by who may change them after cp11_gameLoad (every flag comes from the save
	// made at entry, FUN_002a7ad0):
	//  - the world just loaded (the Nexus, or the place of entry): its own arrival events (InGameStart, NPC, the Nexus'
	//    scripts) run on the fresh load: the game's, left as they are (logged);
	//  - the Boss Rush's own flags (bosses' defeat flags, the travel's 4360-style reset, death 4000/4047/16700) and the
	//    local flags of every OTHER world (the travel's ApplyLocal, the arena's events, a fight in another world): put back
	//    to the entry values in memory, where the game keeps them now (RestoreFlags), and read again;
	//  - other global flags: the game's own after the load (arrival in the Nexus): left, logged.
	// The game is closed (safe path) only for real damage that cannot be put back: a boss' defeat flag still wrong after
	// putting it back, souls, form (body/soul), soul level or the inventory count different.
	std::vector<FlagDiff> diffs;
	if (LogicalDiffs(e, now, &diffs)) {
		std::vector<FlagDiff> fix, keep_world, keep_global;
		for (const auto& d: diffs) {
			if (d.world == 0) {
				uint8_t rush = 0; // the Boss Rush's own global bits in this byte
				for (int k = 0; k < 8; k++) {
					const uint32_t f   = d.byte * 8u + static_cast<uint32_t>(k);
					bool           own = f == 4000 || f == 4047 || f == 16700;
					for (const auto& bb: kBosses) own = own || bb.flag == f;
					if (own) rush |= static_cast<uint8_t>(1u << k);
				}
				FlagDiff a = d, o = d;
				a.mask &= rush, a.want &= rush;
				o.mask &= static_cast<uint8_t>(~rush), o.want &= static_cast<uint8_t>(~rush);
				if (a.mask != 0) fix.push_back(a);
				if (o.mask != 0) keep_global.push_back(o);
			} else if (d.world == now.area) {
				FlagDiff a = d, o = d; // (br-allant2) the Nexus's own flags of the last boss and the ending: never left as the rush had them
				uint8_t  own = 0;
				if (g_allant_in.load() && d.world == 1)
					for (int k = 0; k < 8; k++)
						for (const uint32_t f: kAllantOwn) own |= d.Flag(k) == f ? static_cast<uint8_t>(1u << k) : uint8_t {0};
				a.mask &= own, a.want &= own;
				o.mask &= static_cast<uint8_t>(~own), o.want &= static_cast<uint8_t>(~own);
				if (a.mask != 0) fix.push_back(a);
				if (o.mask != 0) keep_world.push_back(o);
			} else {
				fix.push_back(d);
			}
		}
		std::printf("[bossrush] comprobacion por mundos (ventana del mundo cargado, copia de los demas; mundo de entrada %d, ahora %d): %d bandera(s) "
		            "distinta(s): %d del mundo recien cargado (sus propios eventos al llegar: se dejan), %d global(es) del juego tras la carga (se "
		            "dejan), %d del Boss Rush o de otros mundos (se REPONEN a las de entrada)\n",
		            e.area, now.area, FlagDiffBits(diffs), FlagDiffBits(keep_world), FlagDiffBits(keep_global), FlagDiffBits(fix));
		if (!keep_world.empty()) std::printf("[bossrush]   mundo cargado (entrada->ahora):%s\n", ListDiffs(keep_world, 48).c_str());
		if (!keep_global.empty()) std::printf("[bossrush]   globales (entrada->ahora):%s\n", ListDiffs(keep_global, 64).c_str());
		if (!fix.empty()) std::printf("[bossrush]   se reponen (entrada->ahora):%s\n", ListDiffs(fix, 64).c_str());
		std::fflush(stdout);
		if (!fix.empty()) {
			const int put = RestoreFlags(fix);
			State     again;
			std::vector<FlagDiff> left;
			int       left_n = -1;
			if (put >= 0 && ReadState(&again) && LogicalDiffs(e, again, &left)) {
				left_n = 0;
				for (const auto& d: left)
					for (const auto& f: fix)
						if (d.world == f.world && d.win == f.win && d.byte == f.byte) left_n += std::popcount(static_cast<uint8_t>(d.mask & f.mask));
				now.flags = again.flags, now.flags2 = again.flags2;
			}
			std::printf("[bossrush] banderas repuestas en memoria: %d bit(s) escritos; siguen distintas tras releer: %d\n", put, left_n);
			std::fflush(stdout);
			if (g_allant_in.load() && left_n != 0) return fail("banderas del Rey Allant sin reponer"); // (br-allant2)
		}
		d_boss = 0;
		for (const auto& b: kBosses) d_boss += Bit(e.flags, b.flag) != Bit(now.flags, b.flag);
		if (d_boss != 0) return fail("banderas de jefes derrotados distintas y no se pudieron reponer");
	} else {
		// (no world readable: the old raw check) bytes 0..399 are the loaded world's window: left out when going to the Nexus
		int d_cmp = d_flags;
		if (nexo) {
			int d_win = 0;
			for (size_t i = 0; i < std::min<size_t>(kWin1, std::min(e.flags.size(), now.flags.size())); i++)
				d_win += std::popcount(static_cast<uint8_t>(e.flags[i] ^ now.flags[i]));
			d_cmp = d_flags - d_win;
		}
		std::printf("[bossrush] comprobacion: mundo no leido (entrada %d, ahora %d): comparacion en bruto, %d distinta(s)\n", e.area, now.area, d_cmp);
		std::fflush(stdout);
		if (d_boss != 0 || d_cmp > 16) return fail("banderas de evento distintas");
	}
	if (e.clear[2] >= 0 && std::memcmp(now.clear, e.clear, sizeof(e.clear)) != 0) // (br-allant2) endings / New Game+: the entry's or nothing
		return fail("la cuenta de finales / New Game+ no es la de la entrada");
	if (g_allant_in.load()) {
		// (br-allant2) OnEvent_70: BP_SetLastPlayerInitPosEventId(2102) (WorldMap *(0x27bf378) +0x94, FUN_002f1090), saved with the
		// game (FUN_0002de30): "start inside the Old One". The load writes it again (FUN_002ed9b0, FUN_002ed6f0 @0x2ed8c1); checked.
		auto pos = std::make_shared<std::atomic<int>>(0);
		Inv::Post([pos, nexo] {
			const uint64_t wm = Rd64(kEb + 0x27bf378);
			const int32_t  v  = wm != 0 ? Rd32s(wm + 0x94) : -1;
			if (nexo && (v == 2101 || v == 2102)) *reinterpret_cast<volatile int32_t*>(wm + 0x94) = -1;
			*pos = v == 0 ? 1 : v;
		});
		for (int i = 0; i < 50 && pos->load() == 0; i++) std::this_thread::sleep_for(100ms);
		std::printf("[bossrush] Rey Allant: final y New Game+ como a la entrada (finales %d/%d, vuelta %d, estado %d); punto de inicio guardado %d%s\n", now.clear[0], now.clear[1],
		            now.clear[2], now.clear[3], pos->load(), nexo && (pos->load() == 2101 || pos->load() == 2102) ? " (era el de abajo: quitado)" : "");
		std::fflush(stdout);
	}
	if (now.souls != e.souls || now.form != e.form) return fail("almas o forma distintas");
	if (now.level != e.level || now.items != e.items) return fail("nivel u objetos distintos");
	// 4. The exact place (the saved one is the place of the game's save at entry): the game's own warp request if > 3 m off.
	if (!nexo && e.place && now.place && dist > 3.0f) { // (br-nexo: in the Nexus, its own start)
		const State at = e;
		Inv::Post([at] {
			const uint64_t chr = PlayerChr(), ctrl = chr ? Rd64(chr + 0x38) : 0, body = ctrl ? Rd64(ctrl + 0x20) : 0;
			float          ang[4] {};
			if (body == 0 || !Libs::LibKernel::Memory::NativeGuardedRead(ang, reinterpret_cast<const void*>(body + 0x10), 16)) return;
			ang[1]             = at.yaw;
			const float pos[4] = {at.xyz[0], at.xyz[1], at.xyz[2], 1.0f};
			auto*       req    = reinterpret_cast<uint8_t*>(ctrl);
			std::memcpy(req + 0x100, pos, sizeof(pos));
			std::memcpy(req + 0x110, ang, sizeof(ang));
			std::atomic_signal_fence(std::memory_order_seq_cst);
			*reinterpret_cast<volatile uint16_t*>(req + 0xfc) = 1;
		});
		std::printf("[bossrush] lugar a %.2f m del de entrada: puesto en %.2f %.2f %.2f (peticion de warp del juego)\n", dist, at.xyz[0], at.xyz[1], at.xyz[2]);
		std::fflush(stdout);
		std::this_thread::sleep_for(1s);
	}
	if (e.nodead == 0) // (a level load clears it; cleared again in case this one kept the character)
		Inv::Post([] {
			const uint64_t chr = PlayerChr();
			if (chr != 0) *reinterpret_cast<volatile uint32_t*>(chr + 0x580) = *reinterpret_cast<volatile uint32_t*>(chr + 0x580) & ~0x10u;
		});
	// 5. The rewards (the marker closed by GiveRewards), then the sandbox off: the game's next save is the restored one.
	BR::Marker m;
	if (BR::Read(Root(), &m) && !m.derrotados.empty()) {
		m.diferencias  = 0; // (GiveRewards closes the marker: .hecho)
		g_rewards_done = 0;
		const bool posted = Inv::Post([m] {
			GiveRewards(m);
			g_rewards_done = 1;
		});
		for (int i = 0; posted && i < 100 && g_rewards_done.load() == 0; i++) std::this_thread::sleep_for(100ms);
		if (g_rewards_done.load() == 0) { // (the marker must not stay "activo" once the saves are real again: the next start
			                              // would put the copy of entry back over what is played after)
			std::printf("[bossrush] AVISO: las recompensas no se dieron en 10 s; la marca se cierra igualmente\n");
			std::fflush(stdout);
			BR::Finish(Root());
		}
	} else {
		BR::Finish(Root());
	}
	const bool real = Libs::SaveData::SetSandbox(false, 30000);
	std::error_code ec;
	fs::remove(SnapHost(), ec);
	fs::path txt = SnapHost();
	txt += ".txt";
	fs::remove(txt, ec);
	std::printf("[bossrush] de vuelta %s sin cerrar el juego (%s)%s\n", nexo ? "en el Nexo" : "donde estabas", why.c_str(), real ? "" : "; AVISO: los guardados siguen desviados hasta que el juego deje de guardar");
	if (const long long won = g_won_at.exchange(0); won > 0) std::printf("[bossrush] tiempos: de la victoria a estar de vuelta %.1f s\n", static_cast<double>(SteadyMs() - won) / 1000.0);
	std::fflush(stdout);
	{
		std::lock_guard lock(g_m);
		g_phase = Phase::Off;
		g_back_t.off = Anim::Now(); // (brvuelta)
		g_queue.clear();
		g_current = -1;
		Say(std::string(I18n::T(why.c_str())) + " " + I18n::T(nexo ? "De vuelta en el Nexo; tu partida, como antes." : "De vuelta donde estabas; tu partida, como antes."));
	}
	std::thread([] { // (brvuelta) the times of the way back, once our fog has opened (or 15 s)
		using namespace std::chrono_literals;
		for (int i = 0; i < 150 && g_back_opened.load() == 0.0; i++) std::this_thread::sleep_for(100ms);
		const BackTimes& t  = g_back_t;
		const auto       ms = [&](double v) { return v > 0.0 ? (v - t.queued) * 1000.0 : -1.0; };
		const double     ours = g_back_opened.load(), real = t.entry;
		std::printf("[bossrush] vuelta: niebla (ms desde el cp11_gameLoad): jugador fuera %+.0f, fin de carga (jugador de vuelta) %+.0f, entrada REAL del juego "
		            "(InGameStart: animacion de llegada 6100 con su sonido, FUN_00334440 0->1 = inicio de la disolucion de su niebla) %+.0f%s, "
		            "comprobacion hecha (\"de vuelta\") %+.0f, NUESTRA niebla empieza a abrirse %+.0f; desfase nuestra - real %s\n",
		            ms(t.gone), ms(t.back), ms(real), t.anim_ok ? "" : " (SIN lectura de la animacion: bytes distintos; 3 s tras la carga)", ms(t.off), ms(ours),
		            ours > 0.0 && real > 0.0 ? (std::to_string(static_cast<int>(std::lround((ours - real) * 1000.0))) + " ms").c_str() : "? (sin una de las dos)");
		std::fflush(stdout);
	}).detach();
	Notice(std::string(I18n::T(why.c_str())) + " · " + I18n::T(nexo ? "De vuelta en el Nexo; tu partida, como antes." : "De vuelta donde estabas; tu partida, como antes."), 'W');
	if (!real) std::thread([] { while (!Libs::SaveData::SetSandbox(false, 60000)) {} }).detach();
}
void Return(const char* why) { // =2 only (why: Spanish key)
	Phase expected = Phase::Active;
	if (g_phase.load() == Phase::Active) g_back_open = 0.0, g_back_opened = 0.0; // (brvuelta) before the phase: Draw holds the fog until this return's own entry
	if (!g_phase.compare_exchange_strong(expected, Phase::Returning)) return;
	{
		std::lock_guard lock(g_m);
		g_panel        = false;
		g_victory_at   = {};
		g_fight        = -1; // (brpos1) no victory read on the way back
		g_back_nexo    = NexoOn() && (g_leave_lost.load() || std::strcmp(why, "¡Boss Rush completado!") == 0 || std::strcmp(why, "Has muerto en el Boss Rush.") == 0); // (br-nexo)
		g_leave_text   = std::string(I18n::T(why)) + "\n" + I18n::T(g_back_nexo.load() ? "Volviendo al Nexo..." : "Volviendo a donde estabas...");
		std::printf("[bossrush] vuelta: %s (%d jefe(s) derrotado(s))\n", why, g_won);
		std::fflush(stdout);
	}
	Bump();
	std::thread(ReturnWorker, std::string(why)).detach();
}
void End(const char* why) { // the end of a rush: =2 back in memory, =1 the copy and the game closed
	if (Mode() == 2) Return(why);
	else Leave(why);
}

// ---- After the return (the next start) ----
void GiveRewards(BR::Marker m) { // game thread
	static std::mt19937 rng {std::random_device {}()};
	int souls_before = 0, souls_after = 0;
	for (size_t i = 0; i < m.derrotados.size(); i++) {
		const int tier = m.niveles[i];
		Inv::AddSoulsNow(1000, &souls_before, &souls_after);
		const GiftItem* pick = nullptr;
		for (int t = tier; t <= 4 && pick == nullptr; t++) { // the tier, else a higher one: an item the player does not have
			std::vector<const GiftItem*> c;
			for (const auto& g: kGifts) {
				if (g.tier != t || (g.kind == 'G' && t < 4) || (!g.unique && g.kind != 'G')) continue;
				const int held = Inv::HeldNow(Regalo::KindOf(g.kind), g.id, g.unique);
				if (held == 0) c.push_back(&g);
			}
			if (!c.empty()) pick = c[std::uniform_int_distribution<size_t>(0, c.size() - 1)(rng)];
		}
		std::string boss = "?";
		for (const auto& b: kBosses)
			if (b.flag == m.derrotados[i]) boss = I18n::T(b.name);
		std::string line = std::string("Boss Rush (") + boss + "): +1000 " + I18n::T("almas");
		if (pick != nullptr && Inv::GiveNow(Regalo::KindOf(pick->kind), pick->id, pick->quantity)) {
			std::string name;
			if (!Inv::NameNow(Regalo::KindOf(pick->kind), pick->id, &name)) name = pick->en;
			line += " + " + name;
			std::printf("[bossrush] recompensa %s: 1000 almas (%d -> %d) + %s (nivel %d)\n", boss.c_str(), souls_before, souls_after,
			            Regalo::Key(*pick).c_str(), pick->tier);
		} else {
			std::printf("[bossrush] recompensa %s: 1000 almas (%d -> %d); ya tienes todos los objetos del nivel %d y superiores\n", boss.c_str(),
			            souls_before, souls_after, tier);
		}
		Notice(line, pick ? pick->kind : 'G');
	}
	m.dados = true;
	BR::Write(Root(), m);
	BR::Finish(Root()); // (br-aviso-una-vez) closed even with differing flags: the warning was already shown once
	std::fflush(stdout);
}

void TickReturn() {
	using Clock = std::chrono::steady_clock;
	static bool              loaded = false, done = false;
	static BR::Marker        m;
	static uint64_t          ptr_seen = 0;
	static Clock::time_point stable {};
	if (done) return;
	if (!loaded) {
		loaded = true;
		if (BR::Read(Root(), &m) && m.estado == "activo") { // (RecoverAtStart could not restore it: offered here)
			done = true;
			{
				std::lock_guard lock(g_m);
				g_mismatch = true; // (f3-solo) the panel is NOT opened by itself (it took the pad while playing): a toast
				Say(I18n::T("AVISO: la partida sigue siendo la del Boss Rush (no se pudo restaurar al arrancar). Restaura la copia."));
			}
			std::printf("[bossrush] panel NO abierto solo: aviso no modal (abrelo con F3 / Select+R3 1 s)\n");
			std::fflush(stdout);
			std::lock_guard tl(ChatUi::g_cm); // (outside g_m)
			ChatUi::Toast("Boss Rush", I18n::T("AVISO: la partida sigue siendo la del Boss Rush (no se pudo restaurar al arrancar). Restaura la copia."), false);
			return;
		}
		if (m.estado != "restaurado") {
			done = true;
			return;
		}
		g_phase = Phase::Return;
		std::printf("[bossrush] vuelta del Boss Rush: %zu recompensa(s) pendiente(s); se comprueban las banderas al cargar la partida\n", m.derrotados.size());
		std::fflush(stdout);
	}
	std::vector<uint8_t> now;
	uint64_t             ptr = 0;
	if (!Inv::Ready() || PlayerChr() == 0 || !ReadFlags(&now, &ptr)) {
		ptr_seen = 0;
		return;
	}
	if (ptr != ptr_seen) ptr_seen = ptr, stable = Clock::now();
	if (Clock::now() - stable < std::chrono::seconds(15)) return; // (the save settled)
	done = true;
	const auto before = BR::EntryFlags(m);
	int        diff   = 0;
	for (size_t i = 0; i < std::min<size_t>(0x8d0, std::min(before.size(), now.size())); i++) diff += std::popcount(static_cast<uint8_t>(before[i] ^ now[i]));
	m.diferencias = before.empty() ? 0 : diff;
	std::printf("[bossrush] banderas de evento tras volver: %d distinta(s) de las de la entrada (%s)\n", diff, before.empty() ? "sin copia de banderas" : "0x8d0 bytes");
	std::fflush(stdout);
	{
		std::lock_guard lock(g_m);
		g_phase = Phase::Off;
		if (diff > 0) {
			g_mismatch = true; // (f3-solo) the panel is NOT opened by itself: a toast (the panel shows it when opened)
			Say(I18n::T("AVISO: las banderas de la partida no coinciden con las de antes del Boss Rush. Puedes restaurar la copia."));
			std::printf("[bossrush] panel NO abierto solo: aviso no modal (abrelo con F3 / Select+R3 1 s)\n");
		}
	}
	if (diff > 0) { // (f3-solo) the toast, outside g_m
		std::lock_guard tl(ChatUi::g_cm);
		ChatUi::Toast("Boss Rush", I18n::T("AVISO: las banderas de la partida no coinciden con las de antes del Boss Rush. Puedes restaurar la copia."), false);
	}
	if (!m.dados && !m.derrotados.empty()) {
		const BR::Marker copy = m;
		Inv::Post([copy] { GiveRewards(copy); });
	} else {
		// (br-aviso-una-vez 06/12) Before: with diff > 0 the marker stayed "restaurado" forever, so EVERY start said
		// "vuelta del Boss Rush" and opened the Boss Rush panel by itself. Now the warning is shown once and the
		// marker is closed (the backup copy stays in _SaveData-copias for a manual restore).
		BR::Write(Root(), m);
		BR::Finish(Root());
		if (diff > 0) std::printf("[bossrush] aviso de banderas mostrado una vez; marca cerrada (la copia sigue en _SaveData-copias)\n");
	}
}

// ---- The rush (overlay thread, 4 times a second) ----
// ---- (brmuerte) The death in the rush: our fog only when the player's body has faded out, before the game's own ----
// Ghidra (eboot 01.007.000):
//  - The character's draw alpha: the ChrIns update FUN_003292c0 (vtable) advances chr+0x648 (alpha 0..1) by chr+0x64c
//    (its rate x dt, ChrFadeIn 0x3380e0 / ChrFadeOut 0x338130 set them; the Lua proxy:ChrFadeOut binding is FUN_0021cf20,
//    entity 10000 = *(0x27cf378)+0x258 = PlayerChr) and writes the model's alpha, *(chr+0x30)+0xf4 = +0x648 x +0x644 x
//    +0x650. chr+0x650 is set to 1.0 each frame (FUN_00317e70) and multiplied by the character's fading slots
//    (FUN_00317fd0 cases 0x11 / 0x12, FUN_0031c9c0, FUN_0031cb60: the "dead slot" alpha, timer -1.5/s, gated by
//    cp11_render_enableDeadSlotDrawAlpha @ 0x27c3608, "Enable SoulDeadSlotDrawAlpha"). So model+0xf4 is the body as it
//    is drawn: the corpse fading out is that value falling to 0.
//  - The game's own fog: global_event.lua OnEvent_4000 (OnCharacterDead 99999) -> SoloPlayDeath (flag 4047 / 16700 to 1)
//    -> OnKeyTime2 SoloPlayDeath_1 at 4.0 s -> SoloPlayDeath_2: WarpNextStageKick (the reload and its fade) and, in the
//    same call, SetEventFlag(4000, false): flag 4000 going 1 -> 0 is the frame of the game's fade.
// The watcher: a job on the game thread every frame from HP 0 (Tick) until the game's fade (20 s at most), reading only.
// Our fog is called (g_death_go, Tick on the render thread, the next frame) on the frame the body's alpha reaches 0; if
// no fade is seen, so as to be opaque on the game's own fade frame (event + 4.0 s - the fog's 0.45 s in).
constexpr double  kDeathKick = 4.0;     // s: SoloPlayDeath -> SoloPlayDeath_1 (WarpNextStageKick)
constexpr double  kFogIn     = 0.45;    // s: our fog from 0 to opaque (Draw)
struct DeathWatch {
	int         rush = -1, frames = 0, last_ev = -1, last_4000 = -1;
	double      hp0 = 0, ev = 0, fade0 = 0, gone = 0, ours = 0, kick = 0, unload = 0;
	float       a_max = -1, a_min = 2, a_ours = -1;
	const char* why  = nullptr;
	bool        done = false;
};
float DrawAlpha(uint64_t chr) { // the player's model alpha as drawn (-1 unreadable)
	const uint64_t model = chr != 0 ? Rd64(chr + 0x30) : 0;
	float          a     = -1.0f;
	if (model == 0 || !Gr(model + 0xf4, &a, sizeof(a)) || !(a >= 0.0f && a <= 4.0f)) return -1.0f;
	return a;
}
int FlagBit(uint64_t bits, uint32_t id) {
	uint8_t b = 0;
	return bits >= 0x10000 && Gr(bits + (id >> 3u), &b, 1) ? (b >> (id & 7u)) & 1 : -1;
}
void DeathReport(const std::shared_ptr<DeathWatch>& w, const char* end) {
	const auto ms = [&](double t) { return t > 0.0 ? (t - w->hp0) * 1000.0 : -1.0; };
	std::printf("[bossrush] muerte (fotogramas del juego, %d leidos; ms desde la vida 0): evento de muerte %+.0f; cadaver: empieza a desvanecerse %+.0f, desvanecido %+.0f "
	            "(alfa de dibujado max %.2f min %.2f); NUESTRA niebla %+.0f (%s; alfa del cuerpo entonces %.2f), opaca %+.0f; niebla REAL del juego (bandera 4000 de 1 a 0, "
	            "WarpNextStageKick) %+.0f; lugar del jugador perdido %+.0f; desfase nuestra opaca - real %+.0f ms; fin: %s\n",
	            w->frames, ms(w->ev), ms(w->fade0), ms(w->gone), w->a_max, w->a_min > 1.5f ? -1.0f : w->a_min, ms(w->ours), w->why ? w->why : "no llamada", w->a_ours,
	            w->ours > 0.0 ? ms(w->ours + kFogIn) : -1.0, ms(w->kick), ms(w->unload),
	            w->ours > 0.0 && w->kick > 0.0 ? (w->ours + kFogIn - w->kick) * 1000.0 : 0.0, end);
	std::fflush(stdout);
}
void DeathStep(const std::shared_ptr<DeathWatch>& w) {
	const double now = Anim::Now();
	w->frames++;
	const uint64_t chr   = PlayerChr();
	float          pxyz[3] {}, pyaw = 0;
	const bool     place = chr != 0 && Loader::DemonsSoulsWarp::PlayerPlace(pxyz, &pyaw);
	const uint64_t bits  = Rd64(RandoTrofeos::kFlagsPtr);
	const int      f4047 = FlagBit(bits, 4047), f16700 = FlagBit(bits, 16700), f4000 = FlagBit(bits, 4000);
	const int      ev    = f4047 < 0 || f16700 < 0 ? -1 : f4047 | (f16700 << 1);
	if (ev >= 0 && w->last_ev >= 0 && (ev & ~w->last_ev) != 0 && w->ev == 0.0) w->ev = now; // 4047 or 16700 from 0 to 1
	if (ev >= 0) w->last_ev = ev;
	if (f4000 == 0 && w->last_4000 == 1 && w->kick == 0.0) w->kick = now; // SoloPlayDeath_2: the game's fade
	if (f4000 >= 0) w->last_4000 = f4000;
	if (!place && w->unload == 0.0) w->unload = now;
	const float a = DrawAlpha(chr);
	if (a >= 0.0f && w->unload == 0.0) {
		w->a_max = std::max(w->a_max, a);
		w->a_min = std::min(w->a_min, a);
		if (w->fade0 == 0.0 && w->a_max >= 0.5f && a < 0.98f * w->a_max) w->fade0 = now;
		if (w->gone == 0.0 && w->fade0 > 0.0 && a <= 0.02f) w->gone = now;
	}
	const bool alive = chr != 0 && Rd32s(chr + 0x710) > 0;
	if (w->ours == 0.0) {
		if (w->gone > 0.0) w->why = "cadaver desvanecido: alfa de dibujado del cuerpo a 0";
		else if (w->kick > 0.0 || !place) w->why = "la niebla del juego ya empezaba (sin desvanecido visto)";
		else if (w->ev > 0.0 && now >= w->ev + kDeathKick - kFogIn) w->why = "sin desvanecido: opaca en el fotograma de la recarga (evento + 4.0 s - 0.45 s)";
		else if (w->ev == 0.0 && now - w->hp0 >= 6.0) w->why = "6 s sin evento de muerte del juego";
		if (w->why != nullptr) {
			w->ours   = now;
			w->a_ours = a;
			g_death_go = true;
		}
	}
	const char* end = nullptr;
	if (g_rush_id.load() != w->rush) end = "otro Boss Rush";
	else if (w->ours == 0.0 && alive && g_phase.load() == Phase::Active) end = "el jugador vuelve a estar vivo (sin niebla)";
	else if (w->kick > 0.0 && w->unload > 0.0) end = "niebla real y recarga vistas";
	else if (now - w->hp0 > 20.0) end = "20 s";
	if (end == nullptr && !Inv::Post([w] { DeathStep(w); })) end = "juego no listo";
	if (end != nullptr && !w->done) {
		w->done = true;
		DeathReport(w, end);
	}
}
bool DeathWatchStart() { // (Tick, render thread) true: the watcher runs
	auto w  = std::make_shared<DeathWatch>();
	w->rush = g_rush_id.load();
	w->hp0  = Anim::Now();
	return Inv::Post([w] { DeathStep(w); });
}

void Toggle(const char* how); // (br-atajo) below, with the panel's keys
void Tick() {
	if (!Enabled()) return;
	using Clock = std::chrono::steady_clock;
	{ // (br-atajo) Select/Create + R3 held 1 s (OnEvent keeps the state): open / close the panel once per hold
		long long at = g_combo_at.load();
		if (at > 0 && SteadyMs() - at >= 1000 && g_combo_at.compare_exchange_strong(at, -1) && !Carded()) {
			// (f3-solo) the pad's way to the F3 list too (as the F3 key): online, the list (Boss Rush is its row); offline,
			// or with this panel already open, this panel (as before)
			if (Invocar::Enabled() && !g_panel.load()) {
				Invocar::PadToggle(g_combo_pad.load());
			} else {
				Invocar::g_panel = false;
				Toggle("mando: Select/panel tactil + R3 mantenidos 1 s");
			}
		}
	}
	// (brmuerte) the watcher's call (any frame, not 4 times a second): our fog over the faded corpse
	if (g_death_go.exchange(false) && g_phase.load() == Phase::Active && Mode() == 2) {
		g_leave_lost = true;
		End("Has caído en el Boss Rush.");
		return;
	}
	static Clock::time_point last {};
	const auto               now = Clock::now();
	if (now - last < std::chrono::milliseconds(250)) return;
	last = now;
	TickReturn();
	if (g_phase.load() != Phase::Active) return;
	static std::vector<uint8_t> prev;
	static uint64_t             prev_ptr = 0;
	static int                  dead     = 0;
	std::vector<uint8_t>        f;
	uint64_t                    ptr = 0;
	const uint64_t              chr = PlayerChr();
	// (brvivo) =2: the player really dies now (no "no dead" bit any more): the death and the game's own "HAS MUERTO" are
	// seen, and the way back starts just before the game's own reload. The game's global_event.lua (all maps):
	// OnCharacterDead(99999, 10000, "OnEvent_4000") -> SetEventFlag(16700, 1), BP_ShowTextEffect(TEXT_TYPE_Dead)
	// ("HUD_EventMessage_YouDied") at once, SoloPlayDeath at 0 s: SetEventFlag(4047, 1), OnKeyTime2
	// BP_ForceEndTextEffect at 3.8 s and SoloPlayDeath_1 at 4.0 s -> SoloPlayDeath_2: SetDefaultMapUid(archstone),
	// WarpNextStageKick (the reload), SetChrTypeDataGreyNext (soul form), UpDateBloodMark (bloodstain). So: the game's
	// death event seen by its flag 4047 (or 16700) going 0 -> 1. (brmuerte) Our fog of the way back only when the corpse
	// has faded out (DeathWatch above, every game frame), before the game's own fade; without that watcher, opaque on the
	// reload's frame (event + 4.0 s - 0.45 s), 4 s after HP 0 without the event, at once if the place is already gone. The game's reload then runs under the fog, and ReturnWorker waits for it (WaitAlive) before
	// cp11_gameLoad, which puts back the souls, the form, the bloodstain, the tendencies and the flags (checked:
	// "comprobacion"). Every save of the game meanwhile goes to the sandbox.
	static Clock::time_point death_at {}, event_at {};
	static int               death_rush = -1, last_ev = -1;
	static bool              watched    = false; // (brmuerte) this death's frame watcher runs (DeathStep calls our fog)
	if (death_rush != g_rush_id.load()) death_rush = g_rush_id.load(), death_at = {}, event_at = {}, last_ev = -1, watched = false;
	if (Mode() == 2) {
		float          pxyz[3] {}, pyaw = 0;
		const bool     place = chr != 0 && Loader::DemonsSoulsWarp::PlayerPlace(pxyz, &pyaw);
		const uint64_t fbits = Rd64(RandoTrofeos::kFlagsPtr);
		uint8_t        fb1 = 0, fb2 = 0;
		const int      ev = fbits >= 0x10000 && Gr(fbits + (4047u >> 3u), &fb1, 1) && Gr(fbits + (16700u >> 3u), &fb2, 1)
		                        ? ((fb1 >> (4047u & 7u)) & 1) | (((fb2 >> (16700u & 7u)) & 1) << 1)
		                        : -1;
		const bool     ev_up = ev >= 0 && last_ev >= 0 && (ev & ~last_ev) != 0; // 4047 or 16700 from 0 to 1
		if (ev >= 0) last_ev = ev;
		const auto ms_since = [&](Clock::time_point t) { return static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(now - t).count()); };
		if (g_traveling.load()) {
			death_at = event_at = {};
			watched  = false;
		} else {
			if (death_at == Clock::time_point {} && chr != 0 && Rd32s(chr + 0x710) <= 0 && Rd32s(chr + 0x718) > 1) {
				death_at = now;
				if (UnaCarga()) KickBlock(true); // (br-sin-recarga-muerte) la carga de muerte del juego no se pide
				watched  = DeathWatchStart(); // (brmuerte) our fog when the corpse has faded out (DeathStep, every game frame)
				std::printf("[bossrush] muerte: vida 0 (se deja ver la muerte, \"HAS MUERTO\" y el cadaver desvaneciendose; %s)\n",
				            watched ? "nuestra niebla cuando el cuerpo se desvanezca, antes de la niebla del juego" : "AVISO: vigilancia por fotograma no disponible: por tiempo");
				std::fflush(stdout);
			}
			if (watched && death_at != Clock::time_point {} && chr != 0 && Rd32s(chr + 0x710) > 0 && place) {
				death_at = event_at = {}, watched = false; // (alive again)
				if (g_kick_bloq.load()) KickBlock(false); // (br-sin-recarga-muerte)
			}
			if (ev_up && event_at == Clock::time_point {} && death_at != Clock::time_point {}) { // (only with HP 0: 4047 is also
				                                                                                    // set by other reloads, e.g. the archstone)
				event_at = now;
				std::printf("[bossrush] muerte: evento de muerte del juego (bandera 4047/16700 a 1) a los %lld ms de la vida 0\n", ms_since(death_at));
				std::fflush(stdout);
			}
			if (death_at != Clock::time_point {} && !watched) { // (only without the frame watcher: the old times)
				const bool reload = !place; // (the game's reload already began)
				const bool by_ev  = event_at != Clock::time_point {} && ms_since(event_at) >= static_cast<long long>((kDeathKick - kFogIn) * 1000.0); // (opaque at the reload)
				const bool by_hp  = event_at == Clock::time_point {} && ms_since(death_at) >= 4000;
				if (reload || by_ev || by_hp) {
					std::printf("[bossrush] muerte: vuelta a los %lld ms de la vida 0 (%s)\n", ms_since(death_at),
					            reload ? "el juego ya empezaba a recargar" : by_ev ? "3.55 s tras el evento de muerte: opaca en la recarga del juego" : "4 s, sin evento visto");
					std::fflush(stdout);
					death_at = event_at = {};
					g_leave_lost = true;
					End("Has caído en el Boss Rush.");
					return;
				}
			}
		}
	} else {
		if (g_traveling.load()) dead = 0;
		else if (chr != 0) dead = Rd32s(chr + 0x710) <= 0 && Rd32s(chr + 0x718) > 1 ? dead + 1 : 0;
		if (dead >= 2) { // (twice in a row, 0.5 s)
			dead = 0;
			End("Has muerto en el Boss Rush.");
			return;
		}
	}
	if (const int st = NetState(); st == 3 || st == 6) {
		Leave("Sesión online: el Boss Rush termina.");
		return;
	}
	// (br-victoria) The way out of a won fight, before anything that may return (flags not readable...): the next boss or the
	// way back is ordered until it is seen to start (ds-bossrush-victoria.h Exit), whatever the souls, a cinematic or a dialog do.
	static DsBossVictoria::Fight lucha;
	static DsBossVictoria::Exit  salida;
	static int                   vt_rush = -1, vt_gen = 0, vt_won = -1, vt_souls = -1;
	static bool                  vt_told = false;
	const long long              vms   = SteadyMs();
	const bool                   pdead = chr != 0 && Rd32s(chr + 0x710) == 0 && Rd32s(chr + 0x718) > 1;
	if (vt_rush != g_rush_id.load()) { // a new rush: nothing of the earlier one
		vt_rush = g_rush_id.load();
		lucha.Disarm();
		salida.Stop();
	}
	const char* fin = Mode() == 2 && g_allant_in.load() && !g_traveling.load() ? EndingSeen() : nullptr; // (br-allant2)
	if (fin != nullptr && !salida.On()) { // (never seen possible: the lock on flag 71) home at once, nothing kept
		std::printf("[bossrush] Rey Allant: AVISO, %s sin victoria contada: se corta y se vuelve ya (la partida se repone)\n", fin);
		std::fflush(stdout);
		g_fight = -1;
		End("Boss Rush abandonado.");
		return;
	}
	if (Mode() == 2 && salida.On()) {
		DsBossVictoria::ExitIn in;
		const uint64_t         gdm = Rd64(kEb + 0x27e6948), pgd = gdm ? Rd64(gdm + 0x10) : 0;
		in.ms          = vms;
		in.souls       = pgd ? Rd32s(pgd + 0x80) : -1;
		in.cine        = CinePlaying() == 1;
		in.player_dead = pdead;
		in.left        = g_traveling.load();
		in.ending      = fin != nullptr;
		{
			std::lock_guard lock(g_m);
			in.queued = g_chain && !g_queue.empty();
		}
		if (in.souls != vt_souls) {
			if (vt_souls >= 0 && in.souls > vt_souls)
				std::printf("[bossrush] victoria: almas %d -> %d (+%d) a los %lld ms\n", vt_souls, in.souls, in.souls - vt_souls, vms - static_cast<long long>(salida.Start()));
			vt_souls = in.souls;
		}
		using Order   = DsBossVictoria::Order;
		const Order o = salida.Step(in);
		if (o != Order::None) {
			const char* name = vt_won >= 0 ? kBosses[vt_won].name : "?";
			std::printf("[bossrush] victoria: %s, a los %lld ms: %s (orden %d: %s%s%s)\n", name, vms - static_cast<long long>(salida.Start()),
			            o == Order::Next ? "niebla y al siguiente jefe" : o == Order::Safe ? "via segura (copia y cierre): la vuelta no arranca" : "niebla y vuelta al Nexo",
			            salida.Tries(), salida.Why(), in.cine ? "; cinematica en curso" : "", fin != nullptr ? "; final del juego" : "");
			std::fflush(stdout);
			if (o == Order::Next) {
				std::lock_guard lock(g_m);
				TravelNext();
			} else if (o == Order::Safe) {
				Leave("No se pudo volver en memoria: se restaura tu partida desde la copia.");
				return;
			} else {
				if (o == Order::EndLost) g_leave_lost = true;
				End(o == Order::EndLost ? "Has caído en el Boss Rush." : "¡Boss Rush completado!"); // (End takes g_m itself)
				return;
			}
		}
	}
	if (!ReadFlags(&f, &ptr)) return;
	int changed = 0;
	if (ptr == prev_ptr && prev.size() == f.size())
		for (size_t i = 0; i < 0x8d0; i++) changed += std::popcount(static_cast<uint8_t>(prev[i] ^ f[i]));
	bool completed_now = false; // (bossrush-lista)
	// (brpos1) A victory is ONLY the boss of this fight dying with the player in its arena. The rush of 7db2879 compared
	// the flags with a snapshot kept from the EARLIER rush (prev is static: at the end of the first rush Phalanx's flag
	// was 0, cleared for its travel; the second rush's entry, after cp11_gameLoad, had it at 1 again): "JEFE DERROTADO:
	// Falange" the moment the second rush began, without a fight.
	const auto victory = [&](const Boss& b) {
		std::lock_guard lock(g_m);
		g_won++;
		const bool saved = BR::AddDefeated(Root(), b.flag, b.tier);
		std::printf("[bossrush] JEFE DERROTADO: %s (bandera %u, nivel %d)%s\n", b.name, b.flag, b.tier, saved ? "" : " - NO apuntado en la marca");
		MarkCompleted(b); // (bossrush-lista) completed in the Boss Rush (the list's green, the trophy below)
		completed_now = true;
		Say(std::string(I18n::T("Jefe derrotado: ")) + I18n::T(b.name));
		Notice(std::string(I18n::T("Jefe derrotado: ")) + I18n::T(b.name) + " · " + I18n::T("1000 almas y un objeto al volver"), 'W');
		if (Mode() == 2 && !Victoria()) g_victory_at = now; // (brvivo) the next boss or the way back only after the victory is seen (below)
	};
	static int rush_seen = -1, told = -1;
	if (rush_seen != g_rush_id.load()) { // a new rush: no base yet
		rush_seen = g_rush_id.load();
		prev.clear();
		prev_ptr = 0;
		told     = -1;
	}
	if (Mode() == 2) {
		// =2: the fight armed by TravelWorker (the boss found alive in its arena, its flag read back at 0 after the load).
		const int  fb   = g_fight.load();
		// (brvivo) Whether the boss came alive: its first move (> 0.5 m) or its first damage, and the player's own
		// distance then; "quieto" if neither in 90 s (the fight did not start).
		static int               act_fight = -1, act_rush = -1;
		static bool              act_told  = false, ai_told = false; // (brini) ai_told: the boss's logic seen on
		static float             act_p0[3] {};
		static int32_t           act_hp0   = -1;
		static Clock::time_point act_t0 {};
		if (fb >= 0 && !g_traveling.load()) {
			if (act_fight != fb || act_rush != g_rush_id.load()) {
				act_fight = fb, act_rush = g_rush_id.load(), act_told = false, ai_told = false, act_t0 = now, act_hp0 = -1;
				BossState(fb, act_p0, &act_hp0);
			}
			// (brini) The boss's own logic (EnableLogic: ChrCtrl +0xf0 bit 0, see BossLogic): on by its start event, without
			// a hit (vida igual) when the fight began by itself.
			if (act_fight == fb && !ai_told) {
				const int  ai   = BossLogic(fb);
				const auto secs = std::chrono::duration_cast<std::chrono::milliseconds>(now - act_t0).count() / 1000.0;
				int32_t    hp   = -1;
				float      p[3] {};
				BossState(fb, p, &hp);
				if (ai == 1 || secs >= 90.0) {
					ai_told = true;
					std::printf("[bossrush] %s: IA del jefe %s a los %.1f s de vigilar (EnableLogic, ChrCtrl+0xf0 bit 0 = %d), vida %d/%d (%s)\n", kBosses[fb].name,
					            ai == 1 ? "ENCENDIDA" : "APAGADA", secs, ai, hp, act_hp0, hp >= 0 && act_hp0 > 0 && hp < act_hp0 ? "ya con daño" : "sin daño");
					std::fflush(stdout);
				}
			}
			if (act_fight == fb && !act_told) {
				float   p[3] {}, me[3] {}, yaw = 0;
				int32_t hp    = -1;
				BossState(fb, p, &hp);
				const float moved = Dist3(p, act_p0);
				const auto  secs  = std::chrono::duration_cast<std::chrono::milliseconds>(now - act_t0).count() / 1000.0;
				Loader::DemonsSoulsWarp::PlayerPlace(me, &yaw);
				if (moved > 0.5f || (act_hp0 > 0 && hp >= 0 && hp < act_hp0)) {
					act_told = true;
					std::printf("[bossrush] %s: jefe ACTIVO a los %.1f s (se movio %.1f m, vida %d/%d; jugador a %.1f m de el, en %.1f %.1f %.1f)\n", kBosses[fb].name,
					            secs, moved, hp, act_hp0, Dist3(me, p), me[0], me[1], me[2]);
					std::fflush(stdout);
				} else if (secs >= 90.0) {
					act_told = true;
					std::printf("[bossrush] %s: jefe QUIETO tras 90 s (vida %d/%d, sin moverse; jugador a %.1f m de el, en %.1f %.1f %.1f)\n", kBosses[fb].name, hp,
					            act_hp0, Dist3(me, p), me[0], me[1], me[2]);
					std::fflush(stdout);
				}
			}
			// (brjuez) Does the boss take damage: the player's hits on it (the [inmortal] hook at 0x32cf8a, after FUN_0032d090
			// computed the damage), how many lowered its HP, and the boss's event bodies (the map script's CreateEventBody /
			// CreateEventBodyPlus: the event manager *(0x27b27a0) +0x110, 20 slots; body +0x0 max HP, +0x4 HP, +0x10 event id,
			// +0x14 entity, +0x110 rate to the body, +0x118 rate to the chr's HP, +0x11d / +0x11e off; FUN_00204950 ->
			// FUN_0028f8a0 (the hit part hit+0xf0 among the body's parts) -> FUN_0028fb00: body HP -= dmg * rate, the chr gets
			// dmg * rate * rate2). Said at the first hit and then every 5 s while the count changes.
			if (act_fight == fb) {
				static int               dm_fight = -1, dm_rush = -1, dm_hits = 0;
				static Clock::time_point dm_last {};
				if (dm_fight != fb || dm_rush != g_rush_id.load()) dm_fight = fb, dm_rush = g_rush_id.load(), dm_hits = 0, dm_last = {};
				const uint64_t                        bchr = ChrByEntity(kArenas[fb].ent);
				Loader::DemonsSoulsInmortal::HitStat  hs {};
				if (bchr != 0 && Loader::DemonsSoulsInmortal::PlayerHitsOn(bchr, &hs) && hs.hits != dm_hits &&
				    (dm_hits == 0 || now - dm_last >= std::chrono::seconds(5))) {
					dm_hits = hs.hits, dm_last = now;
					float   p[3] {};
					int32_t hp = -1;
					BossState(fb, p, &hp);
					std::string bodies;
					if (const uint64_t mgr = Rd64(kEb + 0x27b27a0); mgr != 0)
						for (int i = 0; i < 20; i++) {
							const uint64_t body = Rd64(mgr + 0x110 + 8u * static_cast<uint64_t>(i));
							float          v[2] {}, r[3] {};
							uint8_t        off[2] {};
							if (body == 0 || Rd32s(body + 0x14) != kArenas[fb].ent || !Gr(body, v, sizeof(v)) || !Gr(body + 0x110, r, sizeof(r)) ||
							    !Gr(body + 0x11d, off, sizeof(off)))
								continue;
							char t[160];
							std::snprintf(t, sizeof(t), "%s%d: vida %.0f/%.0f, al cuerpo x%.2f, a la vida del jefe x%.2f%s", bodies.empty() ? "" : "; ",
							              Rd32s(body + 0x10), v[1], v[0], r[0], r[2], off[0] || off[1] ? " (APAGADO)" : "");
							bodies += t;
						}
					std::printf("[bossrush] %s: DAÑO AL JEFE: golpes del jugador %d, con daño %d (%d puntos), sin daño %d (ultima parte sin daño %d); vida %d/%d%s%s%s\n",
					            kBosses[fb].name, hs.hits, hs.with_damage, hs.damage_sum, hs.zero, hs.last_zero_part, hp, act_hp0,
					            hs.with_damage > 0 ? " -> RECIBE DAÑO" : " -> sin daño todavia", bodies.empty() ? "" : "; cuerpos de evento: ", bodies.c_str());
					std::fflush(stdout);
				}
			}
		}
		if (Victoria()) { // (br-victoria) ds-bossrush-victoria.h Fight
			if (fb < 0) lucha.Disarm();
			if (fb >= 0 && !g_traveling.load()) {
				const Boss&  b  = kBosses[fb];
				const Arena& ar = kArenas[fb];
				if (vt_gen != g_fight_gen.load()) vt_gen = g_fight_gen.load(), vt_told = false, lucha.Arm(vms);
				DsBossVictoria::FightIn in;
				float                   xyz[3] {}, yaw = 0, bpos[3] {}, d = -1;
				in.ms          = vms;
				in.flag        = Bit(f, b.flag);
				in.here        = chr != 0 && Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw) && (MapUid() >> 24u) == static_cast<uint32_t>(ar.area);
				in.player_dead = pdead;
				int k = 0;
				for (const int32_t id: {ar.ent, ar.ent2}) {
					auto& e = in.e[k++];
					if (id < 0) continue;
					const uint64_t c = ChrByEntity(id);
					e.used    = true;
					e.present = c != 0;
					e.hp      = c != 0 ? Rd32s(c + 0x710) : -1;
				}
				const auto v    = lucha.Step(in);
				const auto body = [&] { // the boss's entities now, for the log
					std::string t;
					int         i = 0;
					for (const int32_t id: {ar.ent, ar.ent2}) {
						const auto& e = in.e[i++];
						if (!e.used) continue;
						t += (t.empty() ? "entidad " : ", entidad ") + std::to_string(id) + (!e.present ? " ya no esta" : e.hp == 0 ? " muerta (vida 0)" : " VIVA o no leida (vida " + std::to_string(e.hp) + ")");
					}
					return t;
				};
				if (lucha.FlagAt() >= 0 && !vt_told && v == DsBossVictoria::Verdict::None) {
					vt_told = true;
					std::printf("[bossrush] %s: bandera %u de 0 a 1 con el cuerpo aun sin morir (%s): se confirma en %.1f s\n", b.name, b.flag, body().c_str(),
					            static_cast<double>(DsBossVictoria::kConfirmMs) / 1000.0);
					std::fflush(stdout);
				}
				if (v == DsBossVictoria::Verdict::Broken) {
					std::printf("[bossrush] %s: el juego recargo el mundo en mitad del combate y el jefe ya no esta (bandera %u a 1 sin combate): NO cuenta; vuelta a casa\n", b.name, b.flag);
					std::fflush(stdout);
					g_fight = -1;
					End("Boss Rush abandonado.");
					return;
				}
				if (v != DsBossVictoria::Verdict::None) {
					int32_t    hp     = -1;
					const int  st     = BossState(fb, bpos, &hp);
					const bool in_old = InArena(fb, &d);
					const auto ago    = [&](int64_t t) { return t >= 0 ? static_cast<double>(vms - t) / 1000.0 : -1.0; };
					std::printf("[bossrush] VICTORIA contra %s a los %.1f s de combate: %s. Bandera %u = %d (puesta hace %.1f s); %s (cuerpo muerto hace %.1f s); jugador %s a %.1f m del "
					            "sitio del jefe, en %.1f %.1f %.1f, mapa 0x%08x; la regla antigua: %s\n",
					            b.name, static_cast<double>(vms - lucha.Start()) / 1000.0,
					            v == DsBossVictoria::Verdict::Flag            ? "bandera del jefe de 0 a 1"
					            : v == DsBossVictoria::Verdict::FlagConfirmed ? "bandera del jefe de 0 a 1, confirmada 1 s"
					                                                          : "cuerpo muerto 6 s SIN bandera del juego",
					            b.flag, in.flag, ago(lucha.FlagAt()), body().c_str(), ago(lucha.BodyAt()), pdead ? "MUERTO a la vez (cuenta la victoria; la vuelta es la de la muerte)" : "vivo", d,
					            xyz[0], xyz[1], xyz[2], MapUid(), in.flag == 1 && st == 1 && in_old ? "tambien la contaba" : "NO la contaba (se quedaba aqui)");
					std::fflush(stdout);
					g_fight  = -1;
					vt_won   = fb;
					vt_souls = -1;
					g_won_at = vms;
					salida.Start(vms, b.flag == kAllantFlag);
					victory(b);
				}
			}
		} else if (fb >= 0 && !g_traveling.load()) {
			const Boss& b   = kBosses[fb];
			const int   bit = Bit(f, b.flag);
			if (bit == 0) g_fight_seen0 = true; // the base: 0 seen by Tick itself
			else if (bit == 1 && g_fight_seen0.load()) {
				float   bpos[3] {}, d = -1;
				int32_t hp    = -1;
				const int  st = BossState(fb, bpos, &hp);
				const bool in = InArena(fb, &d);
				if (st == 1 && in) {
					std::printf("[bossrush] %s: bandera %u de 0 a 1, entidad %d muerta (vida %d), jugador en la arena (a %.1f m del jefe)\n", b.name, b.flag,
					            kArenas[fb].ent, hp, d);
					g_fight = -1;
					told    = -1;
					victory(b);
				} else if (told != fb) {
					told = fb;
					std::printf("[bossrush] %s: bandera %u a 1 pero %s: NO cuenta como victoria\n", b.name, b.flag,
					            st != 1 ? "el jefe sigue vivo" : "el jugador no está en la arena");
				}
			}
		}
	} else if (ptr == prev_ptr && prev.size() == f.size() && changed <= 64) { // =1: a boss alive in the save, where it is
		for (int i = 0; i < kBossCount; i++) {
			const Boss& b = kBosses[i];
			if (Bit(prev, b.flag) != 0 || Bit(f, b.flag) != 1) continue;
			if (BossState(i, nullptr, nullptr) != 1) { // (the flag alone is not a victory)
				std::printf("[bossrush] %s: bandera %u a 1 pero el jefe (entidad %d) no está muerto: NO cuenta\n", b.name, b.flag, kArenas[i].ent);
				continue;
			}
			victory(b);
		}
	}
	prev     = std::move(f);
	prev_ptr = ptr;
	if (completed_now) CheckTrophy(); // (bossrush-lista) the gold trophy when the last one is done
	// (brvivo) After a victory: the boss's death, the game's banner and the souls seen before the next boss or the way
	// back. The maps' Lua (e.g. m02_00_00_00.lua OnEvent_4096, the same in every boss map): the defeated flag at the
	// boss's death, OnEvent_<flag>_3 at 4.0 s -> OnShowKillDemonDialog -> BP_ShowTextEffect(TEXT_TYPE_KillDemon)
	// ("HUD_EventMessage_DemonVanquished", g_BPActiveTextEffectDisplayTime 3 s): the banner from ~4 s to ~7.5 s. So: at
	// least 8.5 s after the victory and the souls (PlayerGameData +0x80) unchanged for 1.5 s; 15 s at most.
	static int               souls_last = -1;
	static Clock::time_point souls_since {};
	if (Mode() == 2 && g_victory_at != Clock::time_point {}) {
		const uint64_t gdm = Rd64(kEb + 0x27e6948), pgd = gdm ? Rd64(gdm + 0x10) : 0;
		const int32_t  souls = pgd ? Rd32s(pgd + 0x80) : -1;
		if (souls != souls_last) {
			if (souls_last >= 0 && souls > souls_last)
				std::printf("[bossrush] victoria: almas %d -> %d (+%d) a los %lld ms\n", souls_last, souls, souls - souls_last,
				            static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(now - g_victory_at).count()));
			souls_last  = souls;
			souls_since = now;
		}
		const auto ms     = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_victory_at).count();
		const bool steady = now - souls_since >= std::chrono::milliseconds(1500);
		if ((ms >= 8500 && steady) || ms >= 15000) {
			g_victory_at = {};
			souls_last   = -1;
			bool next = false;
			{
				std::lock_guard lock(g_m);
				next = g_chain && !g_queue.empty();
				std::printf("[bossrush] victoria: %s a los %lld ms (letrero y almas vistos%s)\n", next ? "al siguiente jefe" : "vuelta", static_cast<long long>(ms),
				            steady ? "" : "; almas aun cambiando: tope 15 s");
				std::fflush(stdout);
				if (next) TravelNext();
			}
			if (!next) End("¡Boss Rush completado!"); // (End takes g_m itself)
		}
	} else if (Mode() != 2 && g_victory_at != Clock::time_point {} && now - g_victory_at > std::chrono::seconds(8)) {
		g_victory_at = {};
		End("¡Boss Rush completado!");
	}
}

// ---- The panel ----
struct Row {
	int         action; // 0 enter (all / sandbox), 1 enter one boss, 2 abandon, 3 restore the copy, -1 info only
	int         boss;
	std::string text;
	bool        dim;
	int         dead = -1; // (bossrush-lista) the boss's defeated flag in the save now (-1 unknown)
};
std::vector<Row> Rows() { // (g_m held)
	std::vector<Row> r;
	std::vector<uint8_t> f;
	const bool           have = ReadFlags(&f);
	const Phase          p    = g_phase.load();
	if (g_mismatch) r.push_back({3, -1, I18n::T("Restaurar la copia de antes del Boss Rush"), false});
	if (p == Phase::Active) r.push_back({2, -1, I18n::T(Mode() == 2 ? "Abandonar (volver a donde estabas)" : "Abandonar el Boss Rush (volver como estabas)"), false});
	if (p == Phase::Off) {
		if (Mode() == 1) r.push_back({0, -1, I18n::T("Entrar: lucha contra un jefe que aún esté vivo en tu partida"), false});
		else r.push_back({0, -1, I18n::T("Todos los jefes derrotados, en orden"), false});
	}
	for (int i = 0; i < kBossCount; i++) {
		const auto& b    = kBosses[i];
		const int   dead = have ? Bit(f, b.flag) : -1;
		std::string t    = std::string(I18n::T(b.name)) + "  ·  " + I18n::T(TierText(b.tier));
		const bool  can  = Mode() == 2 && p == Phase::Off && dead >= 0 && CanTravel(b); // (bossrush2) defeated or not; (bossrush-allant) Allant unless KYTY_BOSSRUSH_ALLANT=0
		if (Mode() == 2 && dead == 0) t += std::string("  ") + I18n::T("(aún no derrotado)");
		if (Mode() == 2 && !CanTravel(b)) t += std::string("  ") + I18n::T("(sin viaje)");
		r.push_back({can ? 1 : -1, i, t, !can && Mode() == 2});
		r.back().dead = dead;
	}
	return r;
}
// Enter / Cross on a row: the first press asks, the second does it (g_m NOT held).
bool Confirmed(int index, const char* ask) {
	std::lock_guard lock(g_m);
	if (g_confirm != index) {
		g_confirm = index;
		Say(I18n::T(ask));
		return false;
	}
	g_confirm = -1;
	return true;
}
void Choose(const Row& row, int index) {
	if (row.action == 0 || row.action == 1) {
		const char* ask = Mode() == 2 ? "Al terminar (ganes, caigas o abandones) vuelves a donde estás, sin cerrar el juego; tu partida no cambia. Intro / Cruz otra vez para entrar."
		                              : "Se hará una copia de tu partida; al salir se restaura y el juego se cierra. Intro / Cruz otra vez para entrar.";
		if (Confirmed(index, ask)) {
			g_fog_boss = row.action == 1 ? row.boss : -1; // (bossrush-niebla) the name on the fog
			Enter(row.action == 1 ? row.boss : -1);
		}
	} else if (row.action == 2) {
		if (Confirmed(index, "Intro / Cruz otra vez para abandonar (tu partida vuelve a como estaba).")) End("Boss Rush abandonado.");
	} else if (row.action == 3) {
		if (!Confirmed(index, "Intro / Cruz otra vez: se restaura la copia y el juego se cierra.")) return;
		BR::Marker m;
		if (BR::Read(Root(), &m)) { // back to activo: Leave's path (block saves, restore, close); the rewards given again after
			{
				std::lock_guard lock(g_m);
				g_mismatch = false;
			}
			m.estado      = "activo";
			m.dados       = false;
			m.diferencias = -1;
			BR::Write(Root(), m);
			g_phase = Phase::Active;
			Leave("Restaurando la copia de antes del Boss Rush.");
		}
	}
}
void Key(int dir, char act) {
	std::vector<Row> rows;
	{
		std::lock_guard lock(g_m);
		rows = Rows();
		const int n = static_cast<int>(rows.size());
		if (dir != 0 && n > 0) {
			for (int k = 0; k < n; k++) { // skip the info rows
				g_sel = (g_sel + n + dir) % n;
				if (rows[static_cast<size_t>(g_sel)].action >= 0) break;
			}
			g_confirm = -1;
		}
		if (act == 'c') g_panel = false, g_panel_user = false, g_confirm = -1;
		if (act == 'e' && (!g_panel_user.load() || SteadyMs() - g_panel_at.load() < 300)) { // (br-atajo) not opened by the player / just opened
			std::printf("[bossrush] Intro/Cruz ignorado: %s\n", g_panel_user.load() ? "panel recien abierto (300 ms)" : "panel no abierto por el jugador (Circulo / Esc lo cierra)");
			std::fflush(stdout);
			Bump();
			return;
		}
		if (act != 'e' || g_sel < 0 || g_sel >= n || rows[static_cast<size_t>(g_sel)].action < 0) {
			Bump();
			return;
		}
	}
	Choose(rows[static_cast<size_t>(g_sel)], g_sel);
	Bump();
}
void Toggle(const char* how) {
	g_panel = !g_panel.load();
	g_panel_user = g_panel.load();
	g_panel_at   = SteadyMs();
	{
		std::lock_guard lock(g_m);
		g_confirm = -1;
		g_sel     = 0;
		std::printf("[bossrush] panel %s (%s)\n", g_panel.load() ? "abierto" : "cerrado", how);
		std::fflush(stdout);
	}
	Bump();
	if (g_panel.load()) CheckTrophy(); // (bossrush-lista) the trophy's state for the panel (given now if it was owed)
}

// Window thread. true: ours (the game does not get it).
bool OnEvent(const SDL_Event& e) {
	if (!Enabled()) return false;
	if (Carded() && (e.type == SDL_KEYDOWN || e.type == SDL_CONTROLLERBUTTONDOWN)) return true; // (closing / on the way back)
	const bool online_list = Invocar::Enabled();
	if (e.type == SDL_KEYDOWN) {
		const auto k = e.key.keysym.sym;
		if (!g_panel.load()) {
			if (k == SDLK_F3 && !online_list && e.key.repeat == 0) return Toggle("F3"), true;
			if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && online_list && e.key.repeat == 0 && Invocar::BossRowSelected()) // (bossrush3)
				return Invocar::g_panel = false, Toggle("fila Boss Rush de la lista F3, Intro"), true;
			return false;
		}
		switch (k) {
			case SDLK_UP: Key(-1, 0); return true;
			case SDLK_DOWN: Key(+1, 0); return true;
			case SDLK_RETURN:
			case SDLK_KP_ENTER:
				if (e.key.repeat == 0) Key(0, 'e');
				return true;
			case SDLK_ESCAPE:
			case SDLK_F3:
				if (e.key.repeat == 0) Key(0, 'c');
				return true;
			default: return false;
		}
	}
	// (br-atajo) Select (Back / Create / View) or the touch pad + R3, both held: Tick opens / closes at 1 s. The R3
	// pressed with the modifier held is ours (the game does not lock on), its release too; the modifier still goes to
	// the game (select-tp: its touch-pad press).
	if ((e.type == SDL_CONTROLLERBUTTONDOWN || e.type == SDL_CONTROLLERBUTTONUP) &&
	    (e.cbutton.button == SDL_CONTROLLER_BUTTON_BACK || e.cbutton.button == SDL_CONTROLLER_BUTTON_TOUCHPAD ||
	     e.cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK)) {
		const bool down = e.type == SDL_CONTROLLERBUTTONDOWN;
		const bool r3   = e.cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK;
		(r3 ? g_r3_down : g_back_down) = down;
		bool eat = false;
		if (r3 && down && g_back_down.load()) g_r3_eaten = true, eat = true;
		if (r3 && !down && g_r3_eaten.exchange(false)) eat = true;
		if (g_back_down.load() && g_r3_down.load() && g_r3_eaten.load()) {
			if (g_combo_at.load() == 0) g_combo_at = SteadyMs(), g_combo_pad = static_cast<int>(e.cbutton.which);
		} else {
			g_combo_at = 0;
		}
		if (eat) return true;
		if (!r3) return false; // the modifier: the game's (touch pad)
	}
	if (e.type == SDL_CONTROLLERBUTTONDOWN) {
		const auto b = e.cbutton.button;
		if (!g_panel.load()) {
			if (b == SDL_CONTROLLER_BUTTON_A && online_list && Invocar::BossRowSelected()) return Invocar::g_panel = false, Toggle("fila Boss Rush de la lista F3, Cruz"), true; // (bossrush3)
			return false;
		}
		switch (b) {
			case SDL_CONTROLLER_BUTTON_DPAD_UP: Key(-1, 0); return true;
			case SDL_CONTROLLER_BUTTON_DPAD_DOWN: Key(+1, 0); return true;
			case SDL_CONTROLLER_BUTTON_A: Key(0, 'e'); return true;
			case SDL_CONTROLLER_BUTTON_B: Key(0, 'c'); return true;
			case SDL_CONTROLLER_BUTTON_X:
			case SDL_CONTROLLER_BUTTON_Y:
			case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
			case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return true;
			default: return false;
		}
	}
	if (e.type == SDL_CONTROLLERBUTTONUP && g_panel.load()) {
		const auto b = e.cbutton.button;
		return b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_B || b == SDL_CONTROLLER_BUTTON_X || b == SDL_CONTROLLER_BUTTON_Y ||
		       b == SDL_CONTROLLER_BUTTON_DPAD_UP || b == SDL_CONTROLLER_BUTTON_DPAD_DOWN;
	}
	return false;
}

// ---- (bossrush-niebla) The fog screen: the travel to the arena and the way back under a Demon's Souls fog wall ----
// Shown from the confirmed choice (Phase::Entering) through the game's state save, the level load and the warp
// (g_traveling, TravelWorker) until the player stands in the arena (TravelWorker done + 1 s for the warp request the
// game applies on its next frame), and on the way back (Leaving / Returning) until the phase is Off again. It only READS
// the phases: the entry / return logic is not changed. A failed travel: the fog dissolves and the reason is shown
// (a notice). Drawn with ImGui only (ds-niebla.h: the fog-gate's white fog and the large title; nothing in the render).
bool FogTarget(bool* back) {
	const Phase p = g_phase.load();
	*back         = p == Phase::Leaving || p == Phase::Returning;
	if (*back) return true;
	if (Mode() != 2) return false;
	return p == Phase::Entering || (p == Phase::Active && g_traveling.load());
}
bool FogShown() {
	bool back = false;
	return g_fog_alpha.load() > 0.001f || FogTarget(&back);
}
const char* WorldName(int w) {
	switch (w) {
		case 1: return "Palacio de Boletaria";
		case 2: return "Mina de Piedra";
		case 3: return "Torre de Latria";
		case 4: return "Santuario de las Tormentas";
		case 5: return "Valle de la Corrupción";
		default: return "Nexo";
	}
}
void DrawFog(float width, float height, float unit, float a, float tm, float since, bool back, float words = 1.0f) { // (g_m held)
	auto* dl = ImGui::GetForegroundDrawList();
	using DsStyle::C;
	// (bossrush-niebla2) the white fog of crossing a fog gate (ds-niebla.h): on the way out (a falling) it opens from
	// the centre, as when you step through it; the words leave faster than the fog
	static float prev_a = 0.0f, open = 0.0f;
	open   = a < prev_a - 1e-5f ? std::max(open, 1.0f - a) : (a > prev_a + 1e-5f ? 0.0f : open);
	prev_a = a;
	DsNiebla::Wall(dl, width, height, unit, a, open, tm);
	// (brlucha) words: 0..1, the title fading out under "¡LUCHA!" (no cut)
	const float ta = a * (1.0f - DsNiebla::Smooth(0.0f, 0.45f, open)) * words;
	if (ta <= 0.002f) return;
	// the words: "ACCEDIENDO A LA ARENA" / "VOLVIENDO" large (Cinzel), "BOSS RUSH" above, the boss's name (or where
	// you return) under them, the progress line low
	const float       cy    = std::round(height * 0.45f);
	const bool        lost  = back && g_leave_lost.load(); // (brmuerte) the way back after a death
	const std::string title = SoulsUi::Caps(I18n::T(lost ? "Has perdido" : back ? "Volviendo" : "Accediendo a la arena"));
	const std::string head  = SoulsUi::Caps("Boss Rush");
	const auto        tt    = DsNiebla::Title(dl, SoulsUi::TitleFor(title), SoulsUi::TitleFor(head), width, cy, unit, ta, tm, since, title, head,
	                                          SoulsUi::Script(title) == 0);
	a                       = ta * DsNiebla::Smooth(0.7f, 1.5f, since);
	std::string name;
	if (lost) {
		name = I18n::T("Volviendo a tu mundo");
	} else if (back) {
		name = g_leave_text;
	} else {
		const int b = g_current >= 0 ? g_current : g_fog_boss.load();
		name        = b >= 0 && b < kBossCount ? std::string(I18n::T(kBosses[b].name)) : std::string(I18n::T("Todos los jefes derrotados, en orden"));
	}
	// (bossrush-niebla3) the boss's name in the title's blazing gold, smaller, over its own veil; the way back's text
	// (it may be long: wrapped) the same in the text face
	if (back && !lost) {
		DsNiebla::Name(dl, SoulsUi::TextFor(name), std::round(30 * unit), width * 0.5f, std::round(tt.y1 + 30 * unit), name, a, tm, since - 0.7f, 0.0f,
		               std::round(900 * unit), unit);
	} else {
		const std::string cn = SoulsUi::Caps(name);
		const float       ns = std::round(44 * unit);
		DsNiebla::Name(dl, SoulsUi::TitleFor(cn), ns, width * 0.5f, std::round(tt.y1 + 30 * unit), cn, a, tm, since - 0.7f,
		               SoulsUi::Script(cn) == 0 ? std::round(ns * 0.10f) : 0.0f, 0.0f, unit);
	}
	if (!back && !g_status.empty()) { // what the entry / the travel is doing now (and why, if it failed)
		ImFont*     sf = SoulsUi::TextFor(g_status);
		const float ss = std::round(19 * unit);
		const float nw = std::round(900 * unit);
		const float sx = sf->CalcTextSizeA(ss, FLT_MAX, nw, g_status.c_str()).x;
		const ImVec2 at {std::round(width * 0.5f - sx * 0.5f), std::round(height * 0.80f)}; // (dark ink on the white fog)
		dl->AddText(sf, ss, {at.x + 1, at.y + 1}, C({255, 255, 255}, a * 0.6f), g_status.c_str(), nullptr, nw);
		dl->AddText(sf, ss, at, C({40, 42, 52}, a * 0.92f), g_status.c_str(), nullptr, nw);
	}
}

// ---- (bossrush-ui) The panel: the cinematic list of every boss (ds-bossrush-ui.h draws it; here only its data) ----
// Every boss in the game's order under its world: completed (green) / not completed (red) / no travel (grey, King Allant
// without his travel: not counted), the percentage, one notch per boss, the gold trophy's line; the chosen row opens to its
// details. vis: 0..1 (the opening / closing zoom and fade). Reads only what Rows / Progress / IsDone already give.
bool LatinText(const std::string& s) { return SoulsUi::Script(s) == 0; }
void DrawPanel(float width, float height, float unit, float vis, bool opened_now) { // (g_m held)
	static DsBossRushUi::State st;
	const Phase                p    = g_phase.load();
	const auto                 rows = Rows();
	DsBossRushUi::View         v;
	Progress(&v.done, &v.total);
	v.sel    = g_sel;
	v.trophy = g_trophy_have.load();
	for (int w = 0; w < 6; w++) v.world_name[w] = I18n::T(WorldName(w));
	for (const auto& b: kBosses)
		if (CanTravel(b)) {
			const int w = std::clamp(b.world, 0, 5);
			v.world_total[w]++;
			v.world_done[w] += IsDone(b.flag) ? 1 : 0;
		}
	for (size_t k = 0; k < rows.size(); k++) {
		const Row&         r = rows[k];
		DsBossRushUi::Row o;
		o.selectable = r.action >= 0;
		o.confirm    = static_cast<int>(k) == g_confirm;
		if (r.boss < 0) {
			o.kind = 0;
			o.icon = r.action == 2 ? 1 : r.action == 3 ? 2 : 0;
			o.name = r.text;
		} else {
			const Boss& b    = kBosses[r.boss];
			const bool  trav = CanTravel(b);
			o.kind           = 1;
			o.name           = I18n::T(b.name);
			o.world          = b.world;
			o.tier           = b.tier;
			o.tier_text      = I18n::T(TierText(b.tier));
			o.status         = IsDone(b.flag) ? 2 : trav ? 1 : 0;
			if (Mode() == 2 && r.dead == 0 && trav) o.note = I18n::T("(aún no derrotado)");
		}
		v.rows.push_back(std::move(o));
	}
	v.title = SoulsUi::Caps("Boss Rush");
	v.sub   = Mode() == 2 ? I18n::T("Cada jefe: 1000 almas y un objeto. Al terminar vuelves a donde estabas. (Experimental)")
	                      : I18n::T("Cada jefe: 1000 almas y un objeto. Tu partida se restaura al salir.");
	if (p == Phase::Active) v.sub = std::string(I18n::T("En el Boss Rush · jefes derrotados: ")) + std::to_string(g_won);
	v.count_label = I18n::T("jefes completados");
	v.trophy_text = I18n::T(v.trophy == 1 ? "Trofeo «Boss Rush» (oro): conseguido" : "Trofeo «Boss Rush» (oro): completa todos los jefes");
	v.ring_label  = I18n::T("Completado");
	v.tag_done    = I18n::T("Completado");
	v.tag_todo    = I18n::T("Sin completar");
	v.tag_none    = I18n::T("(sin viaje)");
	v.reward      = I18n::T("Premio");
	v.souls       = std::string("+1000 ") + I18n::T("almas");
	v.enter       = I18n::T("Intro / Cruz (A): entrar");
	v.confirm     = I18n::T("(otra vez para confirmar)");
	v.not_counted = std::string(I18n::T("(sin viaje)")) + " · " + I18n::T("no cuenta para el porcentaje");
	v.help        = I18n::T("Arriba / Abajo elegir · Intro / Cruz (A) aceptar · Esc / F3 / Círculo (B) cerrar");
	v.status      = g_status;
	const DsBossRushUi::Fonts fonts {&SoulsUi::TextFor, &SoulsUi::TitleFor, &SoulsUi::Caps, &LatinText, SoulsUi::Display()};
	DsBossRushUi::Draw(ImGui::GetForegroundDrawList(), st, v, fonts, width, height, unit, Anim::Now(), vis, opened_now);
}

// The panel (top left) and the fog over the travel / the way back (full screen).
// (brlucha) "¡LUCHA!" over the fog crossing (g_cd_*, CrossFog's watcher): no 3 · 2 · 1 any more, only the word, on the
// game frame 1 s before the player enters the arena (g_cd_lucha), with the strong bell (local/ds-gong.h). It comes in
// out of a flare of light (zoom 1.25 -> 1 eased, alpha in 0.3 s, a white bloom behind it and a horizontal light streak
// that decay), in the fog title's blazing gold (DsNiebla::BlazeText) while the fog's own title fades out under it
// (Draw: no cut), and fades out with the fog 1.1..1.8 s after the zero (the walk's real end). The boss's name small under
// it. Returns true while it is on screen.
bool DrawCountdown(float width, float height, float unit, float tm, double now) { // (g_m held)
	static double t0_seen = 0.0, shown_at = 0.0, zero_at = 0.0;
	const double  t0 = g_cd_t0.load();
	if (t0 <= 0.0) {
		t0_seen = 0.0;
		return false;
	}
	if (t0 != t0_seen) t0_seen = t0, shown_at = 0.0, zero_at = 0.0;
	if (g_cine_hold.load()) { // (brcine) a cinematic of the game playing (or just ended): nothing over it
		shown_at = 0.0, zero_at = 0.0;
		return false;
	}
	double       lucha = g_cd_lucha.load(), done = g_cd_done.load();
	const double clear = g_cine_clear.load(); // (brcine) a cinematic since: "¡LUCHA!" from its end
	if (lucha <= 0.0 && done <= 0.0) return false; // (the fog's title meanwhile)
	if (clear > 0.0) {
		if (lucha > 0.0) lucha = std::max(lucha, clear);
		if (done > 0.0) done = std::max(done, clear);
	}
	if (shown_at == 0.0) {
		shown_at        = now;
		const bool rung = DsGong::Strike(true);
		std::printf("[bossrush] LUCHA dibujado a los %.2f s del inicio del paseo, a %+.0f ms de su fotograma del juego (campana %s)\n", now - t0,
		            (now - (lucha > 0.0 ? lucha : done)) * 1000.0, rung ? "fuerte" : "NO: sonido no preparado");
		std::fflush(stdout);
	}
	if (done > 0.0 && zero_at == 0.0) {
		zero_at = now;
		std::printf("[bossrush] LUCHA: fin real del paseo (CERO) dibujado a %+.0f ms de su fotograma; LUCHA llevaba %.0f ms en pantalla\n", (now - done) * 1000.0,
		            (now - shown_at) * 1000.0);
		std::fflush(stdout);
	}
	const double after = zero_at > 0.0 ? now - zero_at : 0.0;
	if (after > 1.8) {
		g_cd_t0 = 0.0;
		return false;
	}
	auto*             dl   = ImGui::GetForegroundDrawList();
	const float       life = static_cast<float>(now - shown_at);
	const std::string text = SoulsUi::Caps(I18n::T("¡Lucha!"));
	ImFont*           f    = SoulsUi::TitleFor(text);
	const float       ts   = std::round(150.0f * unit);
	const float       cx = width * 0.5f, cy = std::round(height * 0.42f);
	const ImVec2      sz = f->CalcTextSizeA(ts, FLT_MAX, 0.0f, text.c_str());
	const float       in  = DsNiebla::Ease(std::clamp(life / 0.30f, 0.0f, 1.0f));
	const float       out = 1.0f - DsNiebla::Smooth(1.1f, 1.8f, static_cast<float>(after));
	const float       a   = std::clamp(in * out, 0.0f, 1.0f);
	if (a <= 0.002f) return true;
	// the flare it comes out of: a white bloom and a streak of light across, decaying in ~0.6 s
	const float flare = std::exp(-life * 4.0f) * DsNiebla::Smooth(0.0f, 0.06f, life) * out;
	if (flare > 0.01f) {
		DsNiebla::VeilGlow(dl, {cx, cy}, sz.x * 0.5f + ts * 1.6f, ts * 1.1f, flare * 0.85f);
		const float sw = width * (0.25f + 0.55f * DsNiebla::Ease(std::min(1.0f, life / 0.5f))), sh = std::max(2.0f, ts * 0.05f);
		const ImU32 c0 = DsStyle::C({255, 244, 214}, 0.0f), c1 = DsStyle::C({255, 244, 214}, flare);
		dl->AddRectFilledMultiColor({cx - sw, cy - sh}, {cx, cy + sh}, c0, c1, c1, c0);
		dl->AddRectFilledMultiColor({cx, cy - sh}, {cx + sw, cy + sh}, c1, c0, c0, c1);
	}
	DsNiebla::Veil(dl, {cx, cy}, sz.x * 0.5f + ts * 0.9f, ts * 0.85f, a * 0.9f);
	const int    v0 = dl->VtxBuffer.Size;
	const ImVec2 at {std::round(cx - sz.x * 0.5f), std::round(cy - ts * 0.55f)};
	DsNiebla::BlazeText(dl, f, ts, at, text.c_str(), 0.0f, 0.0f, sz.x, a, tm, 1.0f + life); // (its flash at since 1: on arrival)
	const float zoom = 1.0f + 0.25f * (1.0f - in) + 0.02f * DsStyle::Breath(tm, 2.6f);     // (the beat of its glow)
	for (int v = v0; v < dl->VtxBuffer.Size; v++) {
		ImVec2& q = dl->VtxBuffer[v].pos;
		q.x       = cx + (q.x - cx) * zoom;
		q.y       = cy + (q.y - cy) * zoom;
	}
	DsNiebla::BlazeEmbers(dl, at.x - ts * 0.2f, at.y, sz.x + ts * 0.4f, ts, a, tm, 40, unit * 1.3f);
	// the boss's name, small, under it (the fog's own name line)
	const int b = g_cd_boss.load();
	if (b >= 0 && b < kBossCount) {
		const std::string cn = SoulsUi::Caps(I18n::T(kBosses[b].name));
		const float       ns = std::round(34 * unit);
		DsNiebla::Name(dl, SoulsUi::TitleFor(cn), ns, cx, std::round(cy + ts * 0.75f), cn, a * DsNiebla::Smooth(0.1f, 0.5f, life), tm, 1.0f,
		               SoulsUi::Script(cn) == 0 ? std::round(ns * 0.10f) : 0.0f, 0.0f, unit);
	}
	return true;
}
void Draw(float width, float height) {
	if (!Enabled()) return;
	const Phase  p    = g_phase.load();
	const float  unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	const double now  = Anim::Now();
	const float  tm   = static_cast<float>(now);
	// (bossrush-niebla) the fog: in 0.45 s, out (dissolving) in 1.4 s; held 1 s after a travel ends (the warp request
	// is applied by the game on its next frames) and 2 s after entering (the travel's thread starting)
	static double fog_last = 0.0, fog_since = 0.0, hold_until = 0.0;
	static Phase  last_p   = Phase::Off;
	static bool   last_trav = false, fog_was = false, fog_back = false;
	const bool    trav     = g_traveling.load();
	if (p == Phase::Active && last_p == Phase::Entering && Mode() == 2) hold_until = now + 2.0;
	if (last_trav && !trav) hold_until = now + (g_cd_done.load() > 0.0 ? 0.2 : 1.0); // (brcuenta) after the crossing the player
	                                                                                    // already stands (camera set): the fog opens on "¡LUCHA!"
	last_p    = p;
	last_trav = trav;
	bool       back   = false;
	// (brsync) the zero (the walk's last frame, CrossFog's watcher) opens the fog at once: "¡LUCHA!", the strong bell and
	// the dissolving start together, with the player already inside and turned (not when the travel's thread ends)
	const double cd_done   = g_cd_done.load();
	// (brabre) or earlier: on the walk's first 0.15 m with the camera already behind him (CrossFog's watcher): the
	// player is seen crossing the game's fog, our fog gone (kOpenWalk) before he is out of it
	const double cd_open   = g_cd_open.load();
	// (brcine) a cinematic of the game during the travel or "¡LUCHA!": our fog opens at once over it (and stays open), and
	// "¡LUCHA!" is held until kCineCtrl s after its end (DrawCountdown)
	static double cine_off_since = 0.0;
	const int     cine           = p == Phase::Active && (trav || g_cd_t0.load() > 0.0 || g_cine_hold.load()) ? CinePlaying() : 0;
	if (cine == 1) {
		cine_off_since = 0.0;
		if (!g_cine_hold.exchange(true)) {
			std::printf("[bossrush] CINEMATICA del juego empieza (RemoMan+0x140 = 1)%s: ¡LUCHA! retenido hasta que acabe\n",
			            trav && g_cine_open.load() == 0.0 ? ": nuestra niebla se abre" : "");
			std::fflush(stdout);
		}
		if (trav && g_cine_open.load() == 0.0) g_cine_open = now;
	} else if (g_cine_hold.load()) {
		if (cine_off_since == 0.0) cine_off_since = now;
		if (now - cine_off_since >= kCineCtrl || p != Phase::Active) {
			g_cine_hold  = false;
			g_cine_clear = now;
			std::printf("[bossrush] CINEMATICA del juego terminada (RemoMan+0x140 = 0 hace %.0f ms): ¡LUCHA! permitido\n", (now - cine_off_since) * 1000.0);
			std::fflush(stdout);
		}
	}
	const bool   cine_open = p == Phase::Active && g_cine_open.load() > 0.0;
	const bool   walk_open = (p == Phase::Active && cd_open > 0.0 && now >= cd_open) || cine_open;
	const bool   zero_open = walk_open || (p == Phase::Active && cd_done > 0.0 && now >= cd_done);
	// (brvuelta revertido 03/12 07:49: el usuario lo prefiere como antes: la niebla de vuelta se abre al estar de vuelta)
	const double back_open = g_back_open.load();
	const bool   target    = !zero_open && (FogTarget(&back) || (p == Phase::Active && now < hold_until));
	const float dt    = static_cast<float>(std::clamp(now - fog_last, 0.0, 0.1));
	fog_last          = now;
	float a           = g_fog_alpha.load();
	a                 = std::clamp(a + (target ? dt / 0.45f : -dt / static_cast<float>(walk_open ? kOpenWalk : 1.4)), 0.0f, 1.0f);
	static bool full_logged = false; // (brabre) our fog fully open over the walk: when, for CrossFog's log
	if (!walk_open) full_logged = false;
	else if (!full_logged && a <= 0.0f) {
		full_logged = true;
		g_cd_full   = now;
		const double fire = g_cd_fire.load(), mv = g_cd_move.load();
		std::printf("[bossrush] niebla: APERTURA COMPLETA a +%.0f ms del disparo (%.0f ms desde el inicio de apertura; 1er 0.15 m andado a +%.0f ms; %s)\n", (now - fire) * 1000.0,
		            (now - cd_open) * 1000.0, mv > 0.0 ? (mv - fire) * 1000.0 : -1.0,
		            cd_done > 0.0 ? ("fin del paseo a +" + std::to_string(static_cast<int>((cd_done - fire) * 1000.0)) + " ms: completa " +
		                             (now <= cd_done ? "ANTES" : "DESPUES") + " del fin")
		                                .c_str()
		                          : "paseo aun en marcha: completa ANTES del fin");
		std::fflush(stdout);
	}
	g_fog_alpha       = a;
	if (target && !fog_was) {
		fog_since = now;
		fog_back  = back;
		std::printf("[bossrush] niebla: %s\n", back ? "vuelta" : "accediendo a la arena");
		std::fflush(stdout);
	}
	if (target) fog_back = back;
	std::lock_guard lock(g_m);
	if (!target && fog_was && cine_open) { // (brcine)
		std::printf("[bossrush] niebla: se abre por una CINEMATICA del juego (%+.0f ms desde que empezo); se disuelve en %.0f ms\n", (now - g_cine_open.load()) * 1000.0,
		            kOpenWalk * 1000.0);
		std::fflush(stdout);
	} else if (!target && fog_was && walk_open) { // (brabre)
		const double fire = g_cd_fire.load();
		std::printf("[bossrush] niebla: INICIO DE APERTURA a +%.0f ms del disparo, %+.0f ms de su fotograma (andando por la niebla del jefe, camara detras); se disuelve en %.0f ms\n",
		            (now - fire) * 1000.0, (now - cd_open) * 1000.0, kOpenWalk * 1000.0);
		std::fflush(stdout);
	} else if (!target && fog_was && zero_open) { // (brsync)
		std::printf("[bossrush] niebla: se disuelve en el CERO, a %+.0f ms del fin real del paseo (fotograma del juego)\n", (now - cd_done) * 1000.0);
		std::fflush(stdout);
	} else if (!target && fog_was && fog_back && g_back_opened.load() == 0.0 && back_open > 0.0) { // (brvuelta)
		g_back_opened = now;
		std::printf("[bossrush] niebla: vuelta: se disuelve con la entrada del juego (InGameStart), a %+.0f ms de su fotograma\n", (now - back_open) * 1000.0);
		std::fflush(stdout);
	} else if (!target && fog_was) { // dissolving: why, if the travel failed (the panel is closed by then)
		if (fog_back && g_back_opened.load() == 0.0) g_back_opened = now; // (brvuelta: without the game's signal)
		std::printf("[bossrush] niebla: fuera (%s)\n", g_status.c_str());
		std::fflush(stdout);
		const std::string fight = I18n::T("Lucha contra: ");
		if (p == Phase::Active && !g_status.empty() && g_status.compare(0, fight.size(), fight) != 0 &&
		    g_status != I18n::T("Boss Rush: dentro. Al terminar vuelves a donde estabas, sin cerrar el juego."))
			Notice(g_status, 'W');
	}
	fog_was = target;
	// (bossrush-ui) the panel opens in 0.3 s and closes in 0.2 s (zoom + fade): drawn until it has faded out
	static bool   panel_was = false;
	static float  panel_vis = 0.0f;
	static double panel_last = 0.0;
	const bool    panel      = g_panel.load();
	const float   pdt        = static_cast<float>(std::clamp(now - panel_last, 0.0, 0.1));
	panel_last               = now;
	panel_vis                = std::clamp(panel_vis + (panel ? pdt / 0.30f : -pdt / 0.20f), 0.0f, 1.0f);
	if (panel && !panel_was) panel_vis = std::min(panel_vis, 0.02f);
	g_panel_fade = panel ? 0.0f : panel_vis;
	if (panel || panel_vis > 0.001f) DrawPanel(width, height, unit, panel_vis, panel && !panel_was);
	panel_was = panel;
	// (brlucha) "¡LUCHA!" in the title's place: the title fades out in 0.3 s as it comes (no cut)
	const bool   count = !fog_back && g_cd_t0.load() > 0.0;
	const double lucha = count ? (g_cd_lucha.load() > 0.0 ? g_cd_lucha.load() : g_cd_done.load()) : 0.0;
	const float  words = lucha > 0.0 ? 1.0f - DsNiebla::Smooth(0.0f, 0.3f, static_cast<float>(now - lucha)) : 1.0f;
	if (a > 0.001f) {
		const float k = target ? SoulsUi::Ease(a) : a * a * (3.0f - 2.0f * a);
		DrawFog(width, height, unit, k, tm, static_cast<float>(now - fog_since), fog_back, words);
	}
	const bool counting = count && DrawCountdown(width, height, unit, tm, now);
	if (panel || panel_vis > 0.001f || a > 0.001f || counting) Bump();
}

} // namespace BossRush
