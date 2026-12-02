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
//     - During the rush the player cannot die: the character's own "no dead" bit (ChrIns+0x57e bit 20 = byte +0x580 |=
//       0x10, read by FUN_00325890 "set HP": HP stays at 1); HP 1 = defeat. A death that skips it (FUN_00328570 "kill",
//       some falls) is waited out (the game respawns the player) and undone the same way.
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
// the Old King's set, pure stones), by the fight's difficulty. world / level: the archstone travel of =2 (0: none).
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
bool Visible() { return Enabled() && (g_panel.load() || Carded() || Regalo::Showing()); }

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

// ---- Travel (=2, EXPERIMENTAL) ----
// The game thread: the boss's defeated flag to 0 in the global area (FUN_002a7550's layout), then the level reloaded by
// the game's own command; once the player is back in the world, the character of the boss's strength nearest to the
// archstone (max HP >= 2500) is looked for and the player is put 10 m from it, facing it (the warp request). Every
// step logged. Not verified in the game: the boss's Lua may need more flags than the defeated one (fog, fight start).
void TravelWorker(int b) {
	using namespace std::chrono_literals;
	struct Flag {
		Flag() { g_traveling = true; }
		~Flag() { g_traveling = false; }
	} traveling; // (bossrush2) no defeat read while the level loads
	const Boss& boss = kBosses[b];
	std::atomic<int> cleared {0};
	Inv::Post([&cleared, f = boss.flag] {
		const uint64_t bits = Rd64(RandoTrofeos::kFlagsPtr);
		if (bits < 0x10000) { cleared = -1; return; }
		auto* p = reinterpret_cast<volatile uint8_t*>(bits + (f >> 3u));
		*p      = static_cast<uint8_t>(*p & ~(1u << (f & 7u)));
		cleared = 1;
	});
	for (int i = 0; i < 50 && cleared.load() == 0; i++) std::this_thread::sleep_for(100ms);
	const bool allant = boss.flag == kAllantFlag; // (bossrush-allant) the Nexus below the stone pillar, see AllantGo
	char cmd[96];
	if (allant) std::snprintf(cmd, sizeof(cmd), "WarpNextStage(1,0,0,0,2101) del juego");
	else std::snprintf(cmd, sizeof(cmd), "+cp11_loadLevel %d %d forceReload=true unlockArchstones=false", boss.world, boss.level);
	std::printf("[bossrush] viaje (experimental) a %s: bandera %u a 0 (%s), %s\n", boss.name, boss.flag, cleared.load() == 1 ? "hecho" : "FALLO", cmd);
	std::fflush(stdout);
	if (cleared.load() != 1 || (allant ? !AllantGo() : !Loader::DemonsSoulsWarp::QueueCommand(cmd))) {
		std::lock_guard lock(g_m);
		Say(I18n::T("No se pudo viajar a la arena (experimental)."));
		return;
	}
	float xyz[3] {}, yaw = 0;
	if (!allant) WaitLoad(); // the load: the player's place unreadable, then readable again
	std::this_thread::sleep_for(4s);
	const uint64_t man = Rd64(kEb + 0x27cf378), me = PlayerChr(), arr = man ? Rd64(man + 0x18) : 0;
	const int32_t  n   = man ? Rd32s(man + 0x24) : 0;
	uint64_t       best = 0;
	int32_t        best_hp = 0;
	float          bpos[3] {};
	if (allant) { // (bossrush-allant) the boss by its event entity (821), not by its strength (the Nexus has strong NPCs)
		const uint64_t c = ChrByEntity(kAllantEntity), ctrl = c ? Rd64(c + 0x38) : 0, body = ctrl ? Rd64(ctrl + 0x20) : 0;
		const int32_t  hp = c ? Rd32s(c + 0x710) : 0, mx = c ? Rd32s(c + 0x718) : 0;
		if (c != 0 && c != me && hp > 0 && body != 0 && Gr(body + 0x20, bpos, 12)) best = c, best_hp = mx;
		std::printf("[bossrush]   Rey Allant (entidad %d): %s vida %d/%d en %.1f %.1f %.1f\n", kAllantEntity, best ? "encontrado," : "NO encontrado", hp, mx, bpos[0], bpos[1], bpos[2]);
	}
	for (int32_t i = 0; i < n && i < 4096 && arr != 0 && !allant; i++) {
		const uint64_t c = Rd64(arr + 8u * static_cast<uint64_t>(i));
		if (c == 0 || c == me) continue;
		const int32_t hp = Rd32s(c + 0x710), mx = Rd32s(c + 0x718);
		const uint64_t ctrl = Rd64(c + 0x38), body = ctrl ? Rd64(ctrl + 0x20) : 0;
		float          pos[3] {};
		if (hp <= 0 || mx < 2500 || body == 0 || !Libs::LibKernel::Memory::NativeGuardedRead(pos, reinterpret_cast<const void*>(body + 0x20), 12)) continue;
		std::printf("[bossrush]   personaje fuerte: vida %d/%d en %.1f %.1f %.1f\n", hp, mx, pos[0], pos[1], pos[2]);
		if (mx > best_hp) best = c, best_hp = mx, std::memcpy(bpos, pos, sizeof(bpos));
	}
	if (best == 0) {
		std::printf("[bossrush] %s: no hay ningun personaje con vida maxima >= 2500 tras la carga (%d personajes)\n", boss.name, n);
		std::fflush(stdout);
		std::lock_guard lock(g_m);
		Say(I18n::T("El jefe no apareció (experimental). Abandona el Boss Rush para volver."));
		return;
	}
	Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw);
	float dx = xyz[0] - bpos[0], dz = xyz[2] - bpos[2];
	const float d = std::sqrt(dx * dx + dz * dz);
	if (d > 0.1f) dx /= d, dz /= d;
	else dx = 0, dz = 1;
	const float to[3] = {bpos[0] + dx * 10.0f, bpos[1] + 0.5f, bpos[2] + dz * 10.0f};
	const float face  = std::atan2(-dx, -dz);
	Inv::Post([to, face] {
		const uint64_t chr = PlayerChr(), ctrl = chr ? Rd64(chr + 0x38) : 0, body = ctrl ? Rd64(ctrl + 0x20) : 0;
		float          ang[4] {};
		if (body == 0 || !Libs::LibKernel::Memory::NativeGuardedRead(ang, reinterpret_cast<const void*>(body + 0x10), 16)) return;
		ang[1]               = face;
		const float pos[4]   = {to[0], to[1], to[2], 1.0f};
		auto*       request  = reinterpret_cast<uint8_t*>(ctrl);
		std::memcpy(request + 0x100, pos, sizeof(pos));
		std::memcpy(request + 0x110, ang, sizeof(ang));
		std::atomic_signal_fence(std::memory_order_seq_cst);
		*reinterpret_cast<volatile uint16_t*>(request + 0xfc) = 1;
	});
	std::printf("[bossrush] %s: jefe (vida max %d) en %.1f %.1f %.1f; jugador puesto a 10 m\n", boss.name, best_hp, bpos[0], bpos[1], bpos[2]);
	std::fflush(stdout);
	std::lock_guard lock(g_m);
	Say(std::string(I18n::T("Lucha contra: ")) + I18n::T(boss.name));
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
	const int                   hp_floor = Mode() == 2 ? 1 : 0; // (bossrush2) =2: "no dead" keeps HP at 1: that is the defeat
	if (Mode() == 2 && chr != 0) PostNoDead();
	if (g_traveling.load()) dead = 0;
	else if (chr != 0) dead = Rd32s(chr + 0x710) <= hp_floor && Rd32s(chr + 0x718) > 1 ? dead + 1 : 0;
	if (dead >= 2) { // (twice in a row, 0.5 s)
		dead = 0;
		End(Mode() == 2 ? "Has caído en el Boss Rush." : "Has muerto en el Boss Rush.");
		return;
	}
	if (const int st = NetState(); st == 3 || st == 6) {
		Leave("Sesión online: el Boss Rush termina.");
		return;
	}
	if (!ReadFlags(&f, &ptr)) return;
	int changed = 0;
	if (ptr == prev_ptr && prev.size() == f.size())
		for (size_t i = 0; i < 0x8d0; i++) changed += std::popcount(static_cast<uint8_t>(prev[i] ^ f[i]));
	if (ptr == prev_ptr && prev.size() == f.size() && changed <= 64) { // (a load changes many at once: no kill)
		for (const auto& b: kBosses) {
			if (Bit(prev, b.flag) != 0 || Bit(f, b.flag) != 1) continue;
			std::lock_guard lock(g_m);
			g_won++;
			const bool saved = BR::AddDefeated(Root(), b.flag, b.tier);
			std::printf("[bossrush] JEFE DERROTADO: %s (bandera %u, nivel %d)%s\n", b.name, b.flag, b.tier, saved ? "" : " - NO apuntado en la marca");
			Say(std::string(I18n::T("Jefe derrotado: ")) + I18n::T(b.name));
			Notice(std::string(I18n::T("Jefe derrotado: ")) + I18n::T(b.name) + " · " + I18n::T("1000 almas y un objeto al volver"), 'W');
			if (Mode() == 2) {
				if (!g_queue.empty()) TravelNext();
				else g_victory_at = now;
			}
		}
	}
	prev     = std::move(f);
	prev_ptr = ptr;
	if (g_victory_at != Clock::time_point {} && now - g_victory_at > std::chrono::seconds(8)) {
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
		if (Confirmed(index, ask)) Enter(row.action == 1 ? row.boss : -1);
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
	std::lock_guard lock(g_m);
	g_confirm = -1;
	g_sel     = 0;
	std::printf("[bossrush] panel %s\n", g_panel.load() ? "abierto" : "cerrado");
	std::fflush(stdout);
	Bump();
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

// The panel (soulslike: the F3 list's look, top left) and the leaving card (centre).
void Draw(float width, float height) {
	if (!Enabled()) return;
	const Phase p = g_phase.load();
	if (!g_panel.load() && !Carded()) return;
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	ImFont*     f    = SoulsUi::Text();
	const float bs = std::round(21 * unit), pad = std::round(24 * unit), tm = static_cast<float>(Anim::Now());
	auto*       dl = ImGui::GetForegroundDrawList();
	std::lock_guard lock(g_m);
	if (p == Phase::Leaving || p == Phase::Returning) {
		const std::string t  = g_leave_text;
		const float       w  = std::round(760 * unit);
		const float       th = f->CalcTextSizeA(bs, FLT_MAX, w - pad * 2, t.c_str()).y;
		const ImVec2      p0 {std::round((width - w) * 0.5f), std::round(height * 0.38f)}, p1 {p0.x + w, p0.y + th + pad * 2};
		SoulsUi::Panel(dl, p0, p1, unit, 1.0f, tm);
		SoulsUi::Ink(dl, SoulsUi::TextFor(t), bs, {p0.x + pad, p0.y + pad}, DsStyle::C(DsStyle::kBone, 1.0f), t, w - pad * 2);
		Bump();
		return;
	}
	const auto        rows = Rows();
	const float       w = std::round(860 * unit), row = std::round(36 * unit);
	const std::string head = SoulsUi::Caps("Boss Rush");
	ImFont*           hf   = SoulsUi::TitleFor(head);
	const float       hs   = std::round(28 * unit), htr = std::round(hs * 0.10f);
	std::string       sub  = Mode() == 2 ? I18n::T("Cada jefe: 1000 almas y un objeto. Al terminar vuelves a donde estabas. (Experimental)")
	                                     : I18n::T("Cada jefe: 1000 almas y un objeto. Tu partida se restaura al salir.");
	if (p == Phase::Active) sub = std::string(I18n::T("En el Boss Rush · jefes derrotados: ")) + std::to_string(g_won);
	const std::string help = I18n::T("Arriba / Abajo elegir · Intro / Cruz (A) aceptar · Esc / F3 / Círculo (B) cerrar");
	const float       sh   = f->CalcTextSizeA(bs * 0.82f, FLT_MAX, w - pad * 2, g_status.c_str()).y;
	const float       h    = pad * 2 + hs + 10 * unit + bs + 22 * unit + rows.size() * row + 20 * unit + (g_status.empty() ? 0 : sh + 8 * unit) + bs;
	const ImVec2      p0 {std::round(40 * unit), std::round(96 * unit)}, p1 {p0.x + w, p0.y + h};
	SoulsUi::Panel(dl, p0, p1, unit, 1.0f, tm);
	float y = p0.y + pad;
	SoulsUi::Heading(dl, hf, hs, {p0.x + pad, y}, head, 1.0f, htr);
	y += hs + 10 * unit;
	SoulsUi::Ink(dl, SoulsUi::TextFor(sub), bs * 0.82f, {p0.x + pad, y}, DsStyle::C(DsStyle::kBoneDim, 0.95f), sub);
	y += bs + 4 * unit;
	DsStyle::DiamondRule(dl, p0.x + pad, p1.x - pad, y, 0.85f, unit);
	y += 18 * unit;
	for (size_t k = 0; k < rows.size(); k++) {
		const auto& r   = rows[k];
		const bool  sel = static_cast<int>(k) == g_sel && r.action >= 0;
		if (sel) DsStyle::CandlePlate(dl, {p0.x + pad * 0.6f, y - 5 * unit}, {p1.x - pad * 0.6f, y + row - 7 * unit}, 1.0f, 1.0f, 1.0f, tm, unit);
		if (r.boss >= 0) { // the reward's level: 1..4 small rhombi
			for (int t = 0; t < kBosses[r.boss].tier; t++)
				DsStyle::Rhombus(dl, {p0.x + pad + 4 * unit + t * 9 * unit, y + bs * 0.55f}, 3.5f * unit, DsStyle::C(DsStyle::kGoldHi, r.dim ? 0.35f : 0.9f));
		}
		std::string t = r.text;
		if (static_cast<int>(k) == g_confirm) t += std::string("  ") + I18n::T("(otra vez para confirmar)");
		const ImU32 col = sel ? DsStyle::C(SoulsUi::kGoldLight, 1.0f) : DsStyle::C(r.dim ? DsStyle::kBoneDim : DsStyle::kBone, r.dim ? 0.6f : 0.92f);
		SoulsUi::Ink(dl, SoulsUi::TextFor(t), r.boss >= 0 ? bs * 0.9f : bs, {p0.x + pad + 44 * unit, y}, col, t);
		y += row;
	}
	y += 4 * unit;
	DsStyle::DiamondRule(dl, p0.x + pad, p1.x - pad, y, 0.6f, unit);
	y += 14 * unit;
	if (!g_status.empty()) {
		SoulsUi::Ink(dl, SoulsUi::TextFor(g_status), bs * 0.82f, {p0.x + pad, y}, DsStyle::C(SoulsUi::kGoldLight, 0.95f), g_status, w - pad * 2);
		y += sh + 8 * unit;
	}
	SoulsUi::Ink(dl, SoulsUi::TextFor(help), bs * 0.78f, {p0.x + pad, y}, DsStyle::C(DsStyle::kBoneDim, 0.9f), help, w - pad * 2);
	Bump();
}

} // namespace BossRush
