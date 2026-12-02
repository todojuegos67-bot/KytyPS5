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
// Opening: F3 (keyboard) without the online list; with the online F3 list open: B (keyboard) or R3 (pad; Square is voz1's mute);
// offline pad: Back (Create) held + Square. Up / Down choose, Enter / Cross accept (twice to confirm entering),
// Esc / F3 / Circle close.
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
		std::printf("[bossrush] modo %d%s\n", m, m == 0 ? " (apagado: KYTY_BOSSRUSH=0)" : " (fila Boss Rush en la lista F3; tecla B / mando R3)");
		std::fflush(stdout);
		return m;
	}();
	return m;
}
bool Enabled() { return Mode() != 0; }

enum class Phase { Off, Entering, Active, Leaving, Return, Returning }; // (bossrush2) Returning: =2's way back in memory
std::mutex                g_m;
std::atomic<Phase>        g_phase {Phase::Off};
std::atomic<bool>         g_panel {false};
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

std::filesystem::path Root() { return PortRoot(); }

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
bool Visible() { return Enabled() && (g_panel.load() || Carded() || Regalo::Showing() || FogShown()); }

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
	uint8_t              tend[0x40] {}; // *(GDM+0x48) +0x10..+0x50: character (BW, LR) + 7 worlds (BW, LR)
	uint8_t              blood[0x24] {}; // *(GDM+0x38): bloodstain (map, position, angle, souls)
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
	uint8_t cb = 0;
	if (const uint64_t chr = PlayerChr(); chr != 0 && Gr(chr + 0x580, &cb, 1)) st->nodead = cb & 0x10;
	return st->ok && st->map != 0;
}
int DiffBits(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
	int d = 0;
	for (size_t i = 0; i < std::min(a.size(), b.size()); i++) d += std::popcount(static_cast<uint8_t>(a[i] ^ b[i]));
	return d;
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

// ---- (bossrush-allant) King Allant's travel (KYTY_BOSSRUSH_ALLANT=1, off by default: not tried in the game yet) ----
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
		const bool  b = v != nullptr && v[0] == '1';
		std::printf("[bossrush] viaje al Rey Allant: %s\n", b ? "ENCENDIDO (KYTY_BOSSRUSH_ALLANT=1, experimental)" : "apagado (KYTY_BOSSRUSH_ALLANT=1 lo enciende)");
		std::fflush(stdout);
		return b;
	}();
	return on;
}
bool CanTravel(const Boss& b) { return b.world != 0 || (b.flag == kAllantFlag && AllantTravel()); }

// ---- (bossrush-lista) Completed in the Boss Rush: the list's green / red, its percentage, the gold trophy ----
// "Completed" = defeated INSIDE a rush (Tick's "JEFE DERROTADO"), kept in _SaveData\port-bossrush-completados.ini
// (ds-bossrush.h, outside the game's save). Only the bosses with a travel count (CanTravel): King Allant without
// KYTY_BOSSRUSH_ALLANT=1 has no way there, so he is listed "(sin viaje)" but left out of the percentage and the trophy
// (else the trophy could never be earned); with the switch on he counts like the rest.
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
		using WarpNextStage = uint64_t(KYTY_SYSV_ABI*)(uint64_t proxy, int area, int block, int x, int y, int init_pos);
		reinterpret_cast<WarpNextStage>(kEb + 0x216300)(0, 1, 0, 0, 0, 2101); // (the proxy argument is not read)
		*done = 1;
	});
	for (int i = 0; i < 50 && done->load() == 0; i++) std::this_thread::sleep_for(100ms);
	std::printf("[bossrush] Rey Allant: banderas del Nexo (bloque %d) 39/40/60 a 1, 70/62/61/422/72/73 a 0 y WarpNextStage(1,0,0,0,2101): %s\n",
	            block->load(), done->load() == 1 ? "hecho" : "FALLO");
	std::fflush(stdout);
	if (done->load() != 1 || !WaitLoad()) return false;
	std::this_thread::sleep_for(2s);
	float xyz[3] {}, yaw = 0;
	const bool here = Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw);
	std::printf("[bossrush] Rey Allant: en el mapa 0x%08x, jugador en %.1f %.1f %.1f (abajo del pilar: y < -500)\n", MapUid(), xyz[0], xyz[1], xyz[2]);
	std::fflush(stdout);
	return here && MapUid() == kNexusUid && xyz[1] < -500.0f;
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
	{4, 1, 998, 806, -1, {252.00f, 68.27f, -91.00f}, {241.32f, -8.33f, -90.71f}, "m04_00_00_00"},   // Ídolo Necio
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
};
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
struct FogDoor {
	int   boss;
	int   region;
	float at[3], yaw;
	float box[3], dims[3]; // the region (bottom centre, width x / depth z / height y), for the log's check
};
constexpr FogDoor kFog[] = {
	{0, 2895, {17.50f, 30.30f, -42.30f}, 0.0f, {17.50f, 30.10f, -42.10f}, {5.5f, 1.2f, 1.4f}}, // Falange
};
const FogDoor* FogOf(int b) {
	for (const auto& d: kFog)
		if (d.boss == b) return &d;
	return nullptr;
}
const LocalSet* LocalOf(int b) {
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
	return d <= Dist3(a.sp, a.bp) + 100.0f;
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
// (brvivo) The player put at the boss's fog door (kFog), the game's warp request (as demonsSoulsWarp.cpp WarpPlayer).
// true: standing inside the fog's region. Logged.
bool PutAtFog(int b) {
	using namespace std::chrono_literals;
	const FogDoor* d = FogOf(b);
	if (d == nullptr) return true;
	const FogDoor door = *d;
	Inv::Post([door] {
		const uint64_t chr = PlayerChr(), ctrl = chr ? Rd64(chr + 0x38) : 0, body = ctrl ? Rd64(ctrl + 0x20) : 0;
		float          ang[4] {};
		if (body == 0 || !Libs::LibKernel::Memory::NativeGuardedRead(ang, reinterpret_cast<const void*>(body + 0x10), 16)) return;
		ang[1]             = door.yaw;
		const float pos[4] = {door.at[0], door.at[1], door.at[2], 1.0f};
		auto*       req    = reinterpret_cast<uint8_t*>(ctrl);
		std::memcpy(req + 0x100, pos, sizeof(pos));
		std::memcpy(req + 0x110, ang, sizeof(ang));
		std::atomic_signal_fence(std::memory_order_seq_cst);
		*reinterpret_cast<volatile uint16_t*>(req + 0xfc) = 1;
	});
	float xyz[3] {}, yaw = 0;
	bool  in = false;
	for (int i = 0; i < 12 && !in; i++) { // 3 s
		std::this_thread::sleep_for(250ms);
		if (!Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw)) continue;
		in = std::fabs(xyz[0] - door.box[0]) <= door.dims[0] * 0.5f + 0.3f && std::fabs(xyz[2] - door.box[2]) <= door.dims[1] * 0.5f + 0.3f &&
		     xyz[1] >= door.box[1] - 0.5f && xyz[1] <= door.box[1] + door.dims[2] + 0.5f;
	}
	std::printf("[bossrush] %s: puesto en la puerta de niebla (region %d): jugador en %.2f %.2f %.2f giro %.2f, %s\n", kBosses[b].name, door.region, xyz[0],
	            xyz[1], xyz[2], yaw, in ? "DENTRO de la region: el juego ofrece atravesar la niebla" : "FUERA de la region");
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
void TravelWorker(int b) {
	using namespace std::chrono_literals;
	struct Flag {
		Flag() { g_traveling = true; }
		~Flag() { g_traveling = false; }
	} traveling; // (bossrush2) no defeat read while the level loads
	const Boss&  boss = kBosses[b];
	const Arena& ar   = kArenas[b];
	g_fight           = -1;
	// 1. The boss's defeated flag to 0 (game thread), read back until it IS 0 (the base of the victory).
	auto cleared = std::make_shared<std::atomic<int>>(0);
	Inv::Post([cleared, f = boss.flag] {
		const uint64_t bits = Rd64(RandoTrofeos::kFlagsPtr);
		if (bits < 0x10000) { *cleared = -1; return; }
		auto* p  = reinterpret_cast<volatile uint8_t*>(bits + (f >> 3u));
		*p       = static_cast<uint8_t>(*p & ~(1u << (f & 7u)));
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
	// 2. The game's own warp to the arena's start, and the player standing there.
	if (allant) {
		if (!AllantGo()) return TravelFail(boss, "el viaje al Nexo de abajo no terminó");
	} else {
		if (!GameWarp(ar.area, ar.sect, ar.spawn)) return TravelFail(boss, "el juego no aceptó el viaje (WarpNextStage)");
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
	std::fflush(stdout);
	if (st != 0 || hp <= 0) return TravelFail(boss, c ? "el jefe ya está muerto en la arena" : "el jefe no está en la arena (entidad " + std::to_string(ar.ent) + ")");
	if (!allant && FogOf(b) != nullptr) PutAtFog(b); // (brvivo) the Phalanx: its own fog door (see kFog)
	if (allant) { // (bossrush-allant) the lower Nexus is long: the player put 10 m from him, facing him (the warp request)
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
			ang[1]             = face;
			const float pos[4] = {to[0], to[1], to[2], 1.0f};
			auto*       request = reinterpret_cast<uint8_t*>(ctrl);
			std::memcpy(request + 0x100, pos, sizeof(pos));
			std::memcpy(request + 0x110, ang, sizeof(ang));
			std::atomic_signal_fence(std::memory_order_seq_cst);
			*reinterpret_cast<volatile uint16_t*>(request + 0xfc) = 1;
		});
		std::this_thread::sleep_for(1s);
	}
	// 4. The flag still 0 after the load (the base), then the fight watched by Tick.
	{
		std::vector<uint8_t> f;
		bit = ReadFlags(&f) ? Bit(f, boss.flag) : -1;
	}
	if (bit != 0) return TravelFail(boss, "la bandera del jefe volvió a 1 al cargar (" + std::to_string(bit) + ")");
	g_fight_seen0 = false;
	g_fight       = b;
	std::printf("[bossrush] %s: combate vigilado (victoria = bandera %u de 0 a 1 + entidad %d muerta + jugador en la arena)\n", boss.name, boss.flag, ar.ent);
	std::fflush(stdout);
	std::lock_guard lock(g_m);
	Say(std::string(I18n::T("Lucha contra: ")) + I18n::T(boss.name) + (FogOf(b) != nullptr ? std::string(" · ") + I18n::T("Atraviesa la niebla para empezar") : std::string()));
}
void TravelNext() { // (g_m held)
	if (g_queue.empty()) return;
	g_current = g_queue.front();
	g_queue.pop_front();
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
	g_rush_id++;          // (brpos1) Tick's flag snapshot of an earlier rush is not this one's base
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
			std::printf("[bossrush] entrada: mapa 0x%08x, lugar %s %.2f %.2f %.2f giro %.2f, almas %d, forma %d, objetos %d\n", st.map,
			            st.place ? "leido" : "NO leido", st.xyz[0], st.xyz[1], st.xyz[2], st.yaw, st.souls, st.form, st.items);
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
		}
		const char* in = Mode() == 2 ? "Boss Rush: dentro. Al terminar vuelves a donde estabas, sin cerrar el juego."
		                             : "Boss Rush: dentro. Tu partida está a salvo en la copia.";
		Say(I18n::T(in));
		Notice(I18n::T(in), 'W');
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
void Leave(const char* why);
void ReturnWorker(std::string why) {
	using namespace std::chrono_literals;
	const auto fail = [&](const std::string& what) { // the safe path: the copy put back and the game closed
		std::printf("[bossrush] la vuelta en memoria NO es fiable (%s): via segura (copia restaurada y el juego se cierra)\n", what.c_str());
		std::fflush(stdout);
		g_phase = Phase::Active;
		Leave("No se pudo volver en memoria: se restaura tu partida desde la copia.");
	};
	// 1. A death that was not stopped: the game's own respawn first (the load must not cut its death sequence).
	if (!WaitAlive(90)) return fail("el jugador no volvio a estar vivo en 90 s");
	// 2. The game's own load of the state of entry, then its reload of that map at the saved place.
	{
		std::error_code ec;
		const auto      host = SnapHost();
		const bool      there = fs::exists(host, ec);
		std::printf("[bossrush] vuelta: fichero del juego %s %s (%ju bytes)\n", U8Path(host).c_str(), there ? "existe" : "NO existe",
		            there ? fs::file_size(host, ec) : uintmax_t {0});
		std::fflush(stdout);
	}
	const uint64_t runs = Loader::DemonsSoulsWarp::CommandsRun(); // (brsave1)
	if (!Loader::DemonsSoulsWarp::QueueCommand(std::string("+cp11_gameLoad ") + kSnapGuest)) return fail("cp11_gameLoad no disponible");
	std::printf("[bossrush] vuelta (%s): +cp11_gameLoad %s\n", why.c_str(), kSnapGuest);
	std::fflush(stdout);
	bool gone = false, back = false, ran = false;
	for (int i = 0; i < 900 && !back; i++) { // 90 s
		if (!ran && Loader::DemonsSoulsWarp::CommandsRun() != runs) {
			ran           = true;
			const int res = Loader::DemonsSoulsWarp::LastCommandResult();
			std::printf("[bossrush] cp11_gameLoad ejecutado por el juego: resultado %d (0 bien, 3 fallo del juego)\n", res);
			std::fflush(stdout);
			if (res != 0) return fail("cp11_gameLoad rechazado por el juego (resultado " + std::to_string(res) + ")");
		}
		float xyz[3] {}, yaw = 0;
		const bool here = Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw);
		if (!here) gone = true;
		if (gone && here) back = true;
		if (i == 150 && !gone) break; // (15 s and no load started: the command did nothing)
		std::this_thread::sleep_for(100ms);
	}
	if (!back) return fail(gone ? "la carga no termino en 90 s" : "cp11_gameLoad no cargo nada");
	if (!WaitAlive(30)) return fail("el jugador no aparecio tras la carga");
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
	std::printf("[bossrush] comprobacion: mapa 0x%08x/0x%08x, banderas distintas %d (jefes %d, zona 0x2b1c: %d), almas %d/%d, forma %d/%d, "
	            "objetos %d/%d, tendencias %s, mancha de sangre %s, lugar a %.2f m\n",
	            now.map, e.map, d_flags, d_boss, d_flags2, now.souls, e.souls, now.form, e.form, now.items, e.items, same_t ? "iguales" : "DISTINTAS",
	            same_b ? "igual" : "DISTINTA", e.place && now.place ? dist : -1.0f);
	std::fflush(stdout);
	if (now.map != e.map) return fail("otro mapa");
	if (d_boss != 0 || d_flags > 16) return fail("banderas de evento distintas");
	if (now.souls != e.souls || now.form != e.form) return fail("almas o forma distintas");
	// 4. The exact place (the saved one is the place of the game's save at entry): the game's own warp request if > 3 m off.
	if (e.place && now.place && dist > 3.0f) {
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
	std::printf("[bossrush] de vuelta donde estabas sin cerrar el juego (%s)%s\n", why.c_str(), real ? "" : "; AVISO: los guardados siguen desviados hasta que el juego deje de guardar");
	std::fflush(stdout);
	{
		std::lock_guard lock(g_m);
		g_phase = Phase::Off;
		g_queue.clear();
		g_current = -1;
		Say(std::string(I18n::T(why.c_str())) + " " + I18n::T("De vuelta donde estabas; tu partida, como antes."));
	}
	Notice(std::string(I18n::T(why.c_str())) + " · " + I18n::T("De vuelta donde estabas; tu partida, como antes."), 'W');
	if (!real) std::thread([] { while (!Libs::SaveData::SetSandbox(false, 60000)) {} }).detach();
}
void Return(const char* why) { // =2 only (why: Spanish key)
	Phase expected = Phase::Active;
	if (!g_phase.compare_exchange_strong(expected, Phase::Returning)) return;
	{
		std::lock_guard lock(g_m);
		g_panel        = false;
		g_victory_at   = {};
		g_fight        = -1; // (brpos1) no victory read on the way back
		g_leave_text   = std::string(I18n::T(why)) + "\n" + I18n::T("Volviendo a donde estabas...");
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
	if (m.diferencias <= 0) BR::Finish(Root());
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
			std::lock_guard lock(g_m);
			g_mismatch = true;
			g_panel    = true;
			Say(I18n::T("AVISO: la partida sigue siendo la del Boss Rush (no se pudo restaurar al arrancar). Restaura la copia."));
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
			g_mismatch = true;
			g_panel    = true;
			Say(I18n::T("AVISO: las banderas de la partida no coinciden con las de antes del Boss Rush. Puedes restaurar la copia."));
		}
	}
	if (!m.dados && !m.derrotados.empty()) {
		const BR::Marker copy = m;
		Inv::Post([copy] { GiveRewards(copy); });
	} else {
		BR::Write(Root(), m);
		if (diff == 0) BR::Finish(Root());
	}
}

// ---- The rush (overlay thread, 4 times a second) ----
void Tick() {
	if (!Enabled()) return;
	using Clock = std::chrono::steady_clock;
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
	// death event seen by its flag 4047 (or 16700) going 0 -> 1, the fog of the way back 3.5 s after it (the text shown
	// 3.5 of its 3.8 s); if the event is not seen, 5 s after HP 0; at once if the player's place is already gone (the
	// reload began). The game's reload then runs under the fog, and ReturnWorker waits for it (WaitAlive) before
	// cp11_gameLoad, which puts back the souls, the form, the bloodstain, the tendencies and the flags (checked:
	// "comprobacion"). Every save of the game meanwhile goes to the sandbox.
	static Clock::time_point death_at {}, event_at {};
	static int               death_rush = -1, last_ev = -1;
	if (death_rush != g_rush_id.load()) death_rush = g_rush_id.load(), death_at = {}, event_at = {}, last_ev = -1;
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
		} else {
			if (death_at == Clock::time_point {} && chr != 0 && Rd32s(chr + 0x710) <= 0 && Rd32s(chr + 0x718) > 1) {
				death_at = now;
				std::printf("[bossrush] muerte: vida 0 (se deja ver la muerte y \"HAS MUERTO\"; el juego recarga a los 4.0 s de su evento de muerte)\n");
				std::fflush(stdout);
			}
			if (ev_up && event_at == Clock::time_point {} && death_at != Clock::time_point {}) { // (only with HP 0: 4047 is also
				                                                                                    // set by other reloads, e.g. the archstone)
				event_at = now;
				std::printf("[bossrush] muerte: evento de muerte del juego (bandera 4047/16700 a 1) a los %lld ms de la vida 0\n", ms_since(death_at));
				std::fflush(stdout);
			}
			if (death_at != Clock::time_point {}) {
				const bool reload = !place; // (the game's reload already began)
				const bool by_ev  = event_at != Clock::time_point {} && ms_since(event_at) >= 3500;
				const bool by_hp  = event_at == Clock::time_point {} && ms_since(death_at) >= 5000;
				if (reload || by_ev || by_hp) {
					std::printf("[bossrush] muerte: vuelta a los %lld ms de la vida 0 (%s)\n", ms_since(death_at),
					            reload ? "el juego ya empezaba a recargar" : by_ev ? "3.5 s tras el evento de muerte, antes de la recarga del juego" : "5 s, sin evento visto");
					std::fflush(stdout);
					death_at = event_at = {};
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
		if (Mode() == 2) g_victory_at = now; // (brvivo) the next boss or the way back only after the victory is seen (below)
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
		static bool              act_told  = false;
		static float             act_p0[3] {};
		static int32_t           act_hp0   = -1;
		static Clock::time_point act_t0 {};
		if (fb >= 0 && !g_traveling.load()) {
			if (act_fight != fb || act_rush != g_rush_id.load()) {
				act_fight = fb, act_rush = g_rush_id.load(), act_told = false, act_t0 = now, act_hp0 = -1;
				BossState(fb, act_p0, &act_hp0);
			} else if (!act_told) {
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
		}
		if (fb >= 0 && !g_traveling.load()) {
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
		const bool  can  = Mode() == 2 && p == Phase::Off && dead >= 0 && CanTravel(b); // (bossrush2) defeated or not; (bossrush-allant) Allant with KYTY_BOSSRUSH_ALLANT=1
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
		if (act == 'c') g_panel = false, g_confirm = -1;
		if (act != 'e' || g_sel < 0 || g_sel >= n || rows[static_cast<size_t>(g_sel)].action < 0) {
			Bump();
			return;
		}
	}
	Choose(rows[static_cast<size_t>(g_sel)], g_sel);
	Bump();
}
void Toggle() {
	g_panel = !g_panel.load();
	{
		std::lock_guard lock(g_m);
		g_confirm = -1;
		g_sel     = 0;
		std::printf("[bossrush] panel %s\n", g_panel.load() ? "abierto" : "cerrado");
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
			if (k == SDLK_F3 && !online_list && e.key.repeat == 0) return Toggle(), true;
			if (k == SDLK_b && online_list && Invocar::g_panel.load() && e.key.repeat == 0) return Invocar::g_panel = false, Toggle(), true;
			if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && online_list && e.key.repeat == 0 && Invocar::BossRowSelected()) // (bossrush3)
				return Invocar::g_panel = false, Toggle(), true;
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
	if (e.type == SDL_CONTROLLERBUTTONDOWN) {
		const auto          b   = e.cbutton.button;
		SDL_GameController* pad = SDL_GameControllerFromInstanceID(e.cbutton.which);
		if (!g_panel.load()) {
			if (b == SDL_CONTROLLER_BUTTON_RIGHTSTICK && online_list && Invocar::g_panel.load()) return Invocar::g_panel = false, Toggle(), true; // (Square is the voice's mute there)
			if (b == SDL_CONTROLLER_BUTTON_A && online_list && Invocar::BossRowSelected()) return Invocar::g_panel = false, Toggle(), true; // (bossrush3)
			if (b == SDL_CONTROLLER_BUTTON_X && !online_list && pad != nullptr && SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_BACK) == 1)
				return Toggle(), true;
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
void DrawFog(float width, float height, float unit, float a, float tm, float since, bool back) { // (g_m held)
	auto* dl = ImGui::GetForegroundDrawList();
	using DsStyle::C;
	// (bossrush-niebla2) the white fog of crossing a fog gate (ds-niebla.h): on the way out (a falling) it opens from
	// the centre, as when you step through it; the words leave faster than the fog
	static float prev_a = 0.0f, open = 0.0f;
	open   = a < prev_a - 1e-5f ? std::max(open, 1.0f - a) : (a > prev_a + 1e-5f ? 0.0f : open);
	prev_a = a;
	DsNiebla::Wall(dl, width, height, unit, a, open, tm);
	const float ta = a * (1.0f - DsNiebla::Smooth(0.0f, 0.45f, open));
	if (ta <= 0.002f) return;
	// the words: "ACCEDIENDO A LA ARENA" / "VOLVIENDO" large (Cinzel), "BOSS RUSH" above, the boss's name (or where
	// you return) under them, the progress line low
	const float       cy    = std::round(height * 0.45f);
	const std::string title = SoulsUi::Caps(I18n::T(back ? "Volviendo" : "Accediendo a la arena"));
	const std::string head  = SoulsUi::Caps("Boss Rush");
	const auto        tt    = DsNiebla::Title(dl, SoulsUi::TitleFor(title), SoulsUi::TitleFor(head), width, cy, unit, ta, tm, since, title, head,
	                                          SoulsUi::Script(title) == 0);
	a                       = ta * DsNiebla::Smooth(0.7f, 1.5f, since);
	std::string name;
	if (back) {
		name = g_leave_text;
	} else {
		const int b = g_current >= 0 ? g_current : g_fog_boss.load();
		name        = b >= 0 && b < kBossCount ? std::string(I18n::T(kBosses[b].name)) : std::string(I18n::T("Todos los jefes derrotados, en orden"));
	}
	ImFont*     nf = SoulsUi::TextFor(name);
	const float ns = std::round(34 * unit), nw = std::round(900 * unit);
	const float nx = nf->CalcTextSizeA(ns, FLT_MAX, nw, name.c_str()).x;
	SoulsUi::Ink(dl, nf, ns, {std::round(width * 0.5f - nx * 0.5f), std::round(tt.y1 + 22 * unit)}, C(DsStyle::kBone, a), name, nw);
	if (!back && !g_status.empty()) { // what the entry / the travel is doing now (and why, if it failed)
		ImFont*     sf = SoulsUi::TextFor(g_status);
		const float ss = std::round(19 * unit);
		const float sx = sf->CalcTextSizeA(ss, FLT_MAX, nw, g_status.c_str()).x;
		const ImVec2 at {std::round(width * 0.5f - sx * 0.5f), std::round(height * 0.80f)}; // (dark ink on the white fog)
		dl->AddText(sf, ss, {at.x + 1, at.y + 1}, C({255, 255, 255}, a * 0.6f), g_status.c_str(), nullptr, nw);
		dl->AddText(sf, ss, at, C({40, 42, 52}, a * 0.92f), g_status.c_str(), nullptr, nw);
	}
}

// ---- (bossrush-lista) The panel: the soulslike list of every boss, completed (green) or not (red), and the percentage ----
// Top: "BOSS RUSH", what it is, a ring with the percentage of the Boss Rush completed, one notch per boss (green /
// red) and the gold trophy's line. Then the actions and every boss in the game's order under its world, each with its
// lamp (green "Completado", red "Sin completar"; grey "(sin viaje)": King Allant without his travel, not counted), its
// name, its reward's level; the chosen row on a lit plate. Scrolls (eased) when it does not fit.
void DrawPanel(float /*width*/, float height, float unit, float tm, bool opened_now) { // (g_m held)
	using DsStyle::C;
	static double opened_at = 0.0, last = 0.0;
	static float  shown_pct = 0.0f, scroll = 0.0f;
	const double  now = Anim::Now();
	const float   dt  = static_cast<float>(std::clamp(now - last, 0.0, 0.1));
	last              = now;
	if (opened_now) opened_at = now, shown_pct = 0.0f, scroll = 0.0f;
	const float since = static_cast<float>(now - opened_at);
	const Phase p     = g_phase.load();
	auto*       dl    = ImGui::GetForegroundDrawList();
	ImFont*     f     = SoulsUi::Text();
	const auto  rows  = Rows();
	int         done = 0, total = 0;
	Progress(&done, &total);
	const float pct = total > 0 ? 100.0f * static_cast<float>(done) / static_cast<float>(total) : 0.0f;
	shown_pct += (pct - shown_pct) * std::min(1.0f, dt * 3.5f);
	if (std::fabs(pct - shown_pct) < 0.05f) shown_pct = pct;

	const ImU32 green = IM_COL32(96, 214, 128, 255), red = IM_COL32(222, 70, 56, 255);
	auto        with  = [](ImU32 c, float al) { return (c & ~IM_COL32_A_MASK) | (static_cast<ImU32>(255.0f * std::clamp(al, 0.0f, 1.0f)) << IM_COL32_A_SHIFT); };
	const float bs = std::round(21 * unit), pad = std::round(26 * unit), w = std::round(1000 * unit);
	const float row_h = std::round(50 * unit), group_h = std::round(36 * unit), ring = std::round(46 * unit);
	const float hs = std::round(34 * unit);
	// heights: the header, the footer, the list (as much as fits)
	const float header_h = pad + hs + 10 * unit + bs + 10 * unit + bs + 8 * unit + 12 * unit + 16 * unit + 26 * unit + 16 * unit;
	const std::string help = I18n::T("Arriba / Abajo elegir · Intro / Cruz (A) aceptar · Esc / F3 / Círculo (B) cerrar");
	const float       sh   = g_status.empty() ? 0.0f : f->CalcTextSizeA(bs * 0.82f, FLT_MAX, w - pad * 2, g_status.c_str()).y + 8 * unit;
	const float       hh   = f->CalcTextSizeA(bs * 0.78f, FLT_MAX, w - pad * 2, help.c_str()).y;
	const float       footer_h = 4 * unit + 14 * unit + sh + hh + pad;
	struct Item {
		int   row;   // rows index, -1 a world's header
		int   world;
		float y, h;
	};
	std::vector<Item> items;
	float             content = 0.0f;
	int               world   = -100;
	for (int k = 0; k < static_cast<int>(rows.size()); k++) {
		const auto& r = rows[static_cast<size_t>(k)];
		if (r.boss >= 0 && kBosses[r.boss].world != world) {
			world = kBosses[r.boss].world;
			items.push_back({-1, world, content, group_h});
			content += group_h;
		}
		items.push_back({k, r.boss >= 0 ? kBosses[r.boss].world : -1, content, row_h});
		content += row_h;
	}
	const ImVec2 p0 {std::round(40 * unit), std::round(80 * unit)};
	const float  view_h = std::max(row_h * 3, std::min(content, height - p0.y - 30 * unit - header_h - footer_h));
	const ImVec2 p1 {p0.x + w, std::round(p0.y + header_h + view_h + footer_h)};
	const int    first = dl->VtxBuffer.Size;
	SoulsUi::Panel(dl, p0, p1, unit, 1.0f, tm, since);

	// ---- the header ----
	float             y    = p0.y + pad;
	const std::string head = SoulsUi::Caps("Boss Rush");
	SoulsUi::Heading(dl, SoulsUi::TitleFor(head), hs, {p0.x + pad, y}, head, 1.0f, std::round(hs * 0.12f));
	const float text_w = w - pad * 3 - ring * 2 - 12 * unit;
	y += hs + 10 * unit;
	std::string sub = Mode() == 2 ? I18n::T("Cada jefe: 1000 almas y un objeto. Al terminar vuelves a donde estabas. (Experimental)")
	                              : I18n::T("Cada jefe: 1000 almas y un objeto. Tu partida se restaura al salir.");
	if (p == Phase::Active) sub = std::string(I18n::T("En el Boss Rush · jefes derrotados: ")) + std::to_string(g_won);
	SoulsUi::Ink(dl, SoulsUi::TextFor(sub), bs * 0.80f, {p0.x + pad, y}, C(DsStyle::kBoneDim, 0.95f), sub, text_w);
	y += bs + 10 * unit;
	const std::string count = std::to_string(done) + " / " + std::to_string(total) + "  " + I18n::T("jefes completados");
	SoulsUi::Ink(dl, SoulsUi::TextFor(count), bs, {p0.x + pad, y}, C(SoulsUi::kGoldLight, 0.95f), count);
	y += bs + 8 * unit;
	{ // one notch per boss that counts, lit one after another on opening
		const int   n   = std::max(total, 1);
		const float gap = std::round(4 * unit), cw = (text_w - gap * (n - 1)) / n, ch = std::round(12 * unit);
		int         i   = 0;
		for (const auto& b: kBosses) {
			if (!CanTravel(b)) continue;
			const float  in = std::clamp((since - 0.15f - 0.035f * i) / 0.25f, 0.0f, 1.0f);
			const ImVec2 c0 {std::round(p0.x + pad + i * (cw + gap)), y}, c1 {std::round(p0.x + pad + i * (cw + gap) + cw), y + ch};
			const bool   ok = IsDone(b.flag);
			dl->AddRectFilled(c0, c1, C(DsStyle::kInk, 0.85f));
			dl->AddRectFilled({c0.x + 1, c0.y + 1}, {c1.x - 1, c1.y - 1}, with(ok ? green : red, (ok ? 0.85f : 0.40f) * in));
			if (ok) dl->AddRectFilled({c0.x + 1, c0.y + 1}, {c1.x - 1, c0.y + ch * 0.4f}, IM_COL32(255, 255, 255, static_cast<int>(50 * in)));
			dl->AddRect(c0, c1, C(DsStyle::kGold, 0.45f));
			i++;
		}
	}
	y += 12 * unit + 16 * unit;
	{ // the gold trophy
		const int   have = g_trophy_have.load();
		const float cs   = std::round(24 * unit);
		Libs::Trophy::DrawCup(dl, p0.x + pad, y - 3 * unit, cs, Libs::Trophy::CupColor(have == 1 ? 2 : 0), 1.0f);
		const std::string t = I18n::T(have == 1 ? "Trofeo «Boss Rush» (oro): conseguido" : "Trofeo «Boss Rush» (oro): completa todos los jefes con viaje");
		SoulsUi::Ink(dl, SoulsUi::TextFor(t), bs * 0.82f, {p0.x + pad + cs + 10 * unit, y}, have == 1 ? IM_COL32(236, 196, 72, 255) : C(DsStyle::kBoneDim, 0.9f), t);
	}
	{ // the ring: the percentage of the Boss Rush completed
		const ImVec2 c {std::round(p1.x - pad - ring - 6 * unit), std::round(p0.y + pad + ring + 4 * unit)};
		const bool   full = total > 0 && done >= total;
		for (int k = 4; k >= 1; k--) dl->AddCircleFilled(c, ring * (1.0f + 0.10f * k), C(full ? DsStyle::kGoldHi : DsStyle::kSoul, 0.025f * (0.6f + 0.4f * DsStyle::Breath(tm, 1.6f))), 48);
		dl->AddCircleFilled(c, ring, C(DsStyle::kInk, 0.92f), 64);
		dl->AddCircle(c, ring, C(DsStyle::kGold, 0.30f), 64, std::max(1.0f, 6.0f * unit));
		const float a0 = -1.5707963f, a1 = a0 + 6.2831853f * std::clamp(shown_pct / 100.0f, 0.0f, 1.0f);
		if (a1 > a0 + 0.01f) {
			dl->PathArcTo(c, ring, a0, a1, 64);
			dl->PathStroke(C(DsStyle::kGoldHi, 0.22f), 0, 11.0f * unit);
			dl->PathArcTo(c, ring, a0, a1, 64);
			dl->PathStroke(C(SoulsUi::kGoldLight, 0.95f), 0, std::max(1.5f, 4.0f * unit));
			DsStyle::Rhombus(dl, {c.x + std::cos(a1) * ring, c.y + std::sin(a1) * ring}, 5 * unit, C(SoulsUi::kGoldLight, 1));
		}
		if (full) DsStyle::Sparks(dl, c, ring * 1.05f, 1.0f, 0.8f, tm);
		char pc[16];
		std::snprintf(pc, sizeof(pc), "%d%%", static_cast<int>(std::lround(shown_pct)));
		ImFont*     df = SoulsUi::Display();
		const float ps = std::round(28 * unit);
		const float pw = df->CalcTextSizeA(ps, FLT_MAX, 0, pc).x;
		SoulsUi::Heading(dl, df, ps, {std::round(c.x - pw * 0.5f), std::round(c.y - ps * 0.62f)}, pc, 1.0f, 0.0f);
		const std::string lab = SoulsUi::Caps(I18n::T("Completado"));
		ImFont*           lf  = SoulsUi::TitleFor(lab);
		const float       ls  = std::round(11 * unit), ltr = std::round(ls * 0.12f);
		const float       lw  = SoulsUi::Heading(nullptr, lf, ls, {0, 0}, lab, 1, ltr);
		SoulsUi::Heading(dl, lf, ls, {std::round(c.x - lw * 0.5f), std::round(c.y + ps * 0.45f)}, lab, 0.85f, ltr);
	}
	y = p0.y + header_h - 16 * unit;
	DsStyle::DiamondRule(dl, p0.x + pad, p1.x - pad, y, 0.85f, unit);

	// ---- the list (clipped, eased scroll keeping the chosen row in view) ----
	const float top = p0.y + header_h;
	float       target = scroll;
	for (size_t i = 0; i < items.size(); i++) {
		const auto& it = items[i];
		if (it.row != g_sel) continue;
		const float m   = row_h * 0.5f;
		const float up  = i > 0 && items[i - 1].row < 0 ? items[i - 1].y : it.y; // its world's name in view too
		if (up < target + m) target = up - m;
		if (it.y + it.h > target + view_h - m) target = it.y + it.h - view_h + m;
	}
	target = std::clamp(target, 0.0f, std::max(0.0f, content - view_h));
	if (opened_now) scroll = target;
	scroll += (target - scroll) * std::min(1.0f, dt * 12.0f);
	if (std::fabs(target - scroll) < 0.5f) scroll = target;
	dl->PushClipRect({p0.x, top}, {p1.x, top + view_h}, true);
	const float lx0 = p0.x + pad, lx1 = p1.x - pad - (content > view_h ? 12 * unit : 0.0f);
	int         shown_row = 0;
	for (const auto& it: items) {
		const float iy = std::round(top + it.y - scroll);
		if (iy + it.h < top - 2 || iy > top + view_h + 2) {
			shown_row += it.row >= 0;
			continue;
		}
		if (it.row < 0) { // a world: its name in small caps, a fading gold line, and how many of its bosses are completed
			const std::string wn = SoulsUi::Caps(it.world > 0 ? std::to_string(it.world) + " · " + I18n::T(WorldName(it.world)) : std::string(I18n::T(WorldName(0))));
			ImFont*           wf = SoulsUi::TitleFor(wn);
			const float       ws = std::round(16 * unit), wtr = std::round(ws * 0.14f);
			const float       gy = iy + group_h - ws - 8 * unit;
			DsStyle::Rhombus(dl, {lx0 + 5 * unit, gy + ws * 0.55f}, 4 * unit, C(DsStyle::kGoldHi, 0.9f));
			const float tw = SoulsUi::Heading(dl, wf, ws, {lx0 + 16 * unit, gy}, wn, 0.95f, wtr);
			int         wd = 0, wt = 0;
			for (const auto& b: kBosses)
				if (b.world == it.world && CanTravel(b)) wt++, wd += IsDone(b.flag);
			const std::string wc = wt > 0 ? std::to_string(wd) + " / " + std::to_string(wt) : std::string();
			const float       cw = f->CalcTextSizeA(bs * 0.78f, FLT_MAX, 0, wc.c_str()).x;
			const float       lx = lx0 + 16 * unit + tw + 14 * unit, rx = lx1 - cw - 14 * unit;
			if (rx > lx)
				dl->AddRectFilledMultiColor({lx, gy + ws * 0.55f}, {rx, gy + ws * 0.55f + std::max(1.0f, unit)}, C(DsStyle::kGold, 0.55f), C(DsStyle::kGold, 0.0f),
				                            C(DsStyle::kGold, 0.0f), C(DsStyle::kGold, 0.55f));
			if (!wc.empty()) SoulsUi::Ink(dl, f, bs * 0.78f, {lx1 - cw, gy - 1 * unit}, wt > 0 && wd >= wt ? green : C(DsStyle::kBoneDim, 0.85f), wc);
			continue;
		}
		const auto& r   = rows[static_cast<size_t>(it.row)];
		const bool  sel = it.row == g_sel && r.action >= 0;
		const float hot = Anim::Hot(ImHashStr("bossrush-lista", 0, static_cast<ImGuiID>(it.row + 1)), sel);
		const float in  = std::clamp((since - 0.10f - 0.03f * shown_row) / 0.30f, 0.0f, 1.0f); // the rows come in one after another
		const float al  = SoulsUi::Ease(in);
		const float ox  = (1.0f - al) * 18 * unit;
		shown_row++;
		if (hot > 0.01f) DsStyle::CandlePlate(dl, {lx0 - pad * 0.4f + ox, iy + 3 * unit}, {lx1 + pad * 0.4f, iy + it.h - 3 * unit}, hot, hot, al, tm, unit);
		const bool conf = it.row == g_confirm;
		if (r.boss < 0) { // an action
			DsStyle::Rhombus(dl, {lx0 + 10 * unit + ox, iy + it.h * 0.5f}, 5 * unit, C(DsStyle::kGoldHi, al * (0.6f + 0.4f * hot)));
			std::string t = r.text;
			if (conf) t += std::string("  ") + I18n::T("(otra vez para confirmar)");
			const ImU32 col = sel ? C(SoulsUi::kGoldLight, al) : C(DsStyle::kBone, 0.92f * al);
			SoulsUi::Ink(dl, SoulsUi::TextFor(t), bs, {lx0 + 30 * unit + ox, iy + (it.h - bs) * 0.5f - 1 * unit}, col, t);
			continue;
		}
		const Boss& b     = kBosses[r.boss];
		const bool  ok    = IsDone(b.flag);
		const bool  trav  = CanTravel(b);
		const float cy    = iy + it.h * 0.5f;
		const float lampx = lx0 + 14 * unit + ox;
		if (ok) { // green lamp, breathing softly
			const float br = 0.7f + 0.3f * DsStyle::Breath(tm, 1.8f, static_cast<float>(r.boss));
			for (int k = 4; k >= 1; k--) dl->AddCircleFilled({lampx, cy}, (6.0f + 3.5f * k) * unit, with(green, al * 0.05f * br), 24);
			dl->AddCircleFilled({lampx, cy}, 7 * unit, with(green, al), 24);
			dl->AddCircleFilled({lampx - 2 * unit, cy - 2 * unit}, 2.5f * unit, IM_COL32(230, 255, 236, static_cast<int>(200 * al)), 12);
		} else if (trav) { // red lamp, low
			dl->AddCircleFilled({lampx, cy}, 11 * unit, with(red, al * 0.10f), 24);
			dl->AddCircleFilled({lampx, cy}, 6.5f * unit, with(red, al * 0.85f), 24);
			dl->AddCircle({lampx, cy}, 6.5f * unit, IM_COL32(40, 8, 6, static_cast<int>(200 * al)), 24, std::max(1.0f, unit));
		} else { // no travel: an empty grey ring
			dl->AddCircle({lampx, cy}, 6.5f * unit, C(DsStyle::kBoneDim, al * 0.6f), 24, std::max(1.0f, 1.5f * unit));
		}
		const float nx = lx0 + 36 * unit + ox;
		const std::string name = I18n::T(b.name);
		const ImU32       ncol = sel ? C(SoulsUi::kGoldLight, al) : C(trav ? DsStyle::kBone : DsStyle::kBoneDim, (trav ? 0.95f : 0.7f) * al);
		SoulsUi::Ink(dl, SoulsUi::TextFor(name), bs, {nx, iy + 4 * unit}, ncol, name);
		// the subline: the reward's level (1..4 rhombi) and what it is; whether it is defeated in your save; the confirm
		const float sy = iy + 4 * unit + bs + 3 * unit;
		for (int t = 0; t < b.tier; t++) DsStyle::Rhombus(dl, {nx + 4 * unit + t * 9 * unit, sy + bs * 0.36f}, 3.2f * unit, C(DsStyle::kGoldHi, (trav ? 0.9f : 0.4f) * al));
		std::string st = I18n::T(TierText(b.tier));
		if (!trav) st = std::string(I18n::T("(sin viaje)")) + " · " + I18n::T("no cuenta para el porcentaje");
		else if (Mode() == 2 && r.dead == 0) st += std::string("  ·  ") + I18n::T("(aún no derrotado)");
		if (conf) st = I18n::T("(otra vez para confirmar)");
		const ImU32 scol = conf ? C(SoulsUi::kGoldLight, al * (0.65f + 0.35f * DsStyle::Breath(tm, 5.0f))) : C(DsStyle::kBoneDim, 0.85f * al);
		SoulsUi::Ink(dl, SoulsUi::TextFor(st), bs * 0.70f, {nx + 44 * unit, sy}, scol, st);
		// the status, right: COMPLETADO (green) / SIN COMPLETAR (red) / (SIN VIAJE)
		const std::string tag = SoulsUi::Caps(I18n::T(ok ? "Completado" : trav ? "Sin completar" : "(sin viaje)"));
		ImFont*           tf  = SoulsUi::TitleFor(tag);
		const float       ts  = std::round(15 * unit), ttr = std::round(ts * 0.12f);
		const float       tw  = SoulsUi::Heading(nullptr, tf, ts, {0, 0}, tag, 1, ttr);
		const float       tx  = lx1 - tw - 6 * unit;
		if (ok) SoulsUi::Heading(dl, tf, ts, {tx, cy - ts * 0.55f}, tag, al, ttr, DsStyle::Rgb {200, 255, 214}, DsStyle::Rgb {70, 190, 104});
		else if (trav) SoulsUi::Heading(dl, tf, ts, {tx, cy - ts * 0.55f}, tag, al * 0.95f, ttr, DsStyle::Rgb {255, 150, 130}, DsStyle::Rgb {196, 52, 40});
		else DsStyle::TrackedText(dl, tf, ts, {tx, cy - ts * 0.55f}, C(DsStyle::kBoneDim, 0.7f * al), tag.c_str(), ttr);
		DsStyle::Rhombus(dl, {tx - 12 * unit, cy}, 3.5f * unit, ok ? with(green, al) : trav ? with(red, al * 0.9f) : C(DsStyle::kBoneDim, 0.5f * al));
	}
	dl->PopClipRect();
	if (content > view_h + 1) { // more above / below: a fade and a gold rhombus; the bar on the right
		const ImU32 k0 = C(DsStyle::kInk, 0.0f), k1 = C(DsStyle::kInk, 0.85f);
		if (scroll > 1) {
			dl->AddRectFilledMultiColor({p0.x + 6 * unit, top}, {p1.x - 6 * unit, top + 22 * unit}, k1, k1, k0, k0);
			DsStyle::Rhombus(dl, {(p0.x + p1.x) * 0.5f, top + 6 * unit}, 4 * unit, C(DsStyle::kGoldHi, 0.6f + 0.4f * DsStyle::Breath(tm, 3.0f)));
		}
		if (scroll < content - view_h - 1) {
			dl->AddRectFilledMultiColor({p0.x + 6 * unit, top + view_h - 22 * unit}, {p1.x - 6 * unit, top + view_h}, k0, k0, k1, k1);
			DsStyle::Rhombus(dl, {(p0.x + p1.x) * 0.5f, top + view_h - 6 * unit}, 4 * unit, C(DsStyle::kGoldHi, 0.6f + 0.4f * DsStyle::Breath(tm, 3.0f)));
		}
		const float bx = p1.x - pad + 2 * unit, th = std::max(24 * unit, view_h * view_h / content);
		const float ty = top + (view_h - th) * (scroll / std::max(1.0f, content - view_h));
		dl->AddRectFilled({bx, top}, {bx + 3 * unit, top + view_h}, C(DsStyle::kBoneDim, 0.15f), 2 * unit);
		dl->AddRectFilled({bx, ty}, {bx + 3 * unit, ty + th}, C(DsStyle::kGold, 0.8f), 2 * unit);
	}

	// ---- the footer ----
	y = top + view_h + 4 * unit;
	DsStyle::DiamondRule(dl, p0.x + pad, p1.x - pad, y, 0.6f, unit);
	y += 14 * unit;
	if (!g_status.empty()) {
		SoulsUi::Ink(dl, SoulsUi::TextFor(g_status), bs * 0.82f, {p0.x + pad, y}, C(SoulsUi::kGoldLight, 0.95f), g_status, w - pad * 2);
		y += sh;
	}
	SoulsUi::Ink(dl, SoulsUi::TextFor(help), bs * 0.78f, {p0.x + pad, y}, C(DsStyle::kBoneDim, 0.9f), help, w - pad * 2);
	// the entrance: 97 % -> 100 % and a short rise
	const float e = SoulsUi::Ease(since / 0.35f);
	if (e < 1.0f) Anim::ScaleVertices(dl, first, {(p0.x + p1.x) * 0.5f, (p0.y + p1.y) * 0.5f}, 0.97f + 0.03f * e, (1.0f - e) * 12.0f * unit);
}

// The panel (top left) and the fog over the travel / the way back (full screen).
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
	if (last_trav && !trav) hold_until = now + 1.0;
	last_p    = p;
	last_trav = trav;
	bool       back   = false;
	const bool target = FogTarget(&back) || (p == Phase::Active && now < hold_until);
	const float dt    = static_cast<float>(std::clamp(now - fog_last, 0.0, 0.1));
	fog_last          = now;
	float a           = g_fog_alpha.load();
	a                 = std::clamp(a + (target ? dt / 0.45f : -dt / 1.4f), 0.0f, 1.0f);
	g_fog_alpha       = a;
	if (target && !fog_was) {
		fog_since = now;
		fog_back  = back;
		std::printf("[bossrush] niebla: %s\n", back ? "vuelta" : "accediendo a la arena");
		std::fflush(stdout);
	}
	if (target) fog_back = back;
	std::lock_guard lock(g_m);
	if (!target && fog_was) { // dissolving: why, if the travel failed (the panel is closed by then)
		std::printf("[bossrush] niebla: fuera (%s)\n", g_status.c_str());
		std::fflush(stdout);
		const std::string fight = I18n::T("Lucha contra: ");
		if (p == Phase::Active && !g_status.empty() && g_status.compare(0, fight.size(), fight) != 0 &&
		    g_status != I18n::T("Boss Rush: dentro. Al terminar vuelves a donde estabas, sin cerrar el juego."))
			Notice(g_status, 'W');
	}
	fog_was = target;
	static bool panel_was = false;
	const bool  panel     = g_panel.load();
	if (panel) DrawPanel(width, height, unit, tm, !panel_was);
	panel_was = panel;
	if (a > 0.001f) {
		const float k = target ? SoulsUi::Ease(a) : a * a * (3.0f - 2.0f * a);
		DrawFog(width, height, unit, k, tm, static_cast<float>(now - fog_since), fog_back);
	}
	if (panel || a > 0.001f) Bump();
}

} // namespace BossRush
