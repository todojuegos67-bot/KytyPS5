// (bossrush1) BOSS RUSH (KYTY_BOSSRUSH, off by default). Included by ds-menu.cpp after ds-invocar.inc.
//   KYTY_BOSSRUSH=1: the sandbox (ds-bossrush.h): copy of the save on entering, the bosses defeated during the rush
//     rewarded, the save put back exactly as it was on leaving (won, died, abandoned; a crash: at the next start).
//     No travel: the player fights a boss that is still alive in its save, where it is.
//   KYTY_BOSSRUSH=2: also the EXPERIMENTAL travel to an already defeated boss (not verified in the game, see below).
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
		const char* v = std::getenv("KYTY_BOSSRUSH");
		return v == nullptr ? 0 : v[0] == '2' ? 2 : v[0] == '1' ? 1 : 0;
	}();
	return m;
}
bool Enabled() { return Mode() != 0; }

enum class Phase { Off, Entering, Active, Leaving, Return };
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
bool Active() { const Phase p = g_phase.load(); return p == Phase::Entering || p == Phase::Active || p == Phase::Leaving; }
bool Visible() { return Enabled() && (g_panel.load() || g_phase.load() == Phase::Leaving || Regalo::Showing()); }

// Why entering is refused now ("" allowed).
std::string Refusal() {
	if (!Inv::Ready() || PlayerChr() == 0) return "Entra en la partida primero.";
	const int st = NetState();
	if (st == 3 || st == 6) return "No disponible en una sesión online con otros jugadores.";
	if (Invocar::InTutorial()) return "No disponible en el tutorial.";
	if (Resume::SaveAndQuitActive()) return "El juego se está cerrando.";
	return "";
}

// ---- Travel (=2, EXPERIMENTAL) ----
// The game thread: the boss's defeated flag to 0 in the global area (FUN_002a7550's layout), then the level reloaded by
// the game's own command; once the player is back in the world, the character of the boss's strength nearest to the
// archstone (max HP >= 2500) is looked for and the player is put 10 m from it, facing it (the warp request). Every
// step logged. Not verified in the game: the boss's Lua may need more flags than the defeated one (fog, fight start).
void TravelWorker(int b) {
	using namespace std::chrono_literals;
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
	char cmd[96];
	std::snprintf(cmd, sizeof(cmd), "+cp11_loadLevel %d %d forceReload=true unlockArchstones=false", boss.world, boss.level);
	std::printf("[bossrush] viaje (experimental) a %s: bandera %u a 0 (%s), %s\n", boss.name, boss.flag, cleared.load() == 1 ? "hecho" : "FALLO", cmd);
	std::fflush(stdout);
	if (cleared.load() != 1 || !Loader::DemonsSoulsWarp::QueueCommand(cmd)) {
		std::lock_guard lock(g_m);
		Say(I18n::T("No se pudo viajar a la arena (experimental)."));
		return;
	}
	// The load: the player's place unreadable, then readable again.
	float xyz[3] {}, yaw = 0;
	bool  gone = false;
	for (int i = 0; i < 600; i++) {
		const bool here = Loader::DemonsSoulsWarp::PlayerPlace(xyz, &yaw);
		if (!here) gone = true;
		if (gone && here) break;
		if (i == 100 && !gone) break; // (10 s and it never went: the command did nothing visible)
		std::this_thread::sleep_for(100ms);
	}
	std::this_thread::sleep_for(4s);
	const uint64_t man = Rd64(kEb + 0x27cf378), me = PlayerChr(), arr = man ? Rd64(man + 0x18) : 0;
	const int32_t  n   = man ? Rd32s(man + 0x24) : 0;
	uint64_t       best = 0;
	int32_t        best_hp = 0;
	float          bpos[3] {};
	for (int32_t i = 0; i < n && i < 4096 && arr != 0; i++) {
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
				if (kBosses[i].world != 0 && Bit(f, kBosses[i].flag) == 1) g_queue.push_back(i);
		}
		Say(I18n::T("Boss Rush: dentro. Tu partida está a salvo en la copia."));
		Notice(I18n::T("Boss Rush: dentro. Tu partida está a salvo en la copia."), 'W');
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
	if (chr != 0) dead = Rd32s(chr + 0x710) == 0 ? dead + 1 : 0;
	if (dead >= 2) { // (HP 0 twice in a row, 0.5 s)
		dead = 0;
		Leave("Has muerto en el Boss Rush.");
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
		Leave("¡Boss Rush completado!");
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
	if (p == Phase::Active) r.push_back({2, -1, I18n::T("Abandonar el Boss Rush (volver como estabas)"), false});
	if (p == Phase::Off) {
		if (Mode() == 1) r.push_back({0, -1, I18n::T("Entrar: lucha contra un jefe que aún esté vivo en tu partida"), false});
		else r.push_back({0, -1, I18n::T("Todos los jefes derrotados, en orden"), false});
	}
	for (int i = 0; i < kBossCount; i++) {
		const auto& b    = kBosses[i];
		const int   dead = have ? Bit(f, b.flag) : -1;
		std::string t    = std::string(I18n::T(b.name)) + "  ·  " + I18n::T(TierText(b.tier));
		const bool  can  = Mode() == 2 && p == Phase::Off && dead == 1 && b.world != 0;
		if (Mode() == 2 && dead == 0) t += std::string("  ") + I18n::T("(aún no derrotado)");
		if (Mode() == 2 && b.world == 0) t += std::string("  ") + I18n::T("(sin viaje)");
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
		if (Confirmed(index, "Se hará una copia de tu partida; al salir se restaura y el juego se cierra. Intro / Cruz otra vez para entrar."))
			Enter(row.action == 1 ? row.boss : -1);
	} else if (row.action == 2) {
		if (Confirmed(index, "Intro / Cruz otra vez para abandonar (tu partida vuelve a como estaba).")) Leave("Boss Rush abandonado.");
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
	if (g_phase.load() == Phase::Leaving && (e.type == SDL_KEYDOWN || e.type == SDL_CONTROLLERBUTTONDOWN)) return true; // (closing)
	const bool online_list = Invocar::Enabled();
	if (e.type == SDL_KEYDOWN) {
		const auto k = e.key.keysym.sym;
		if (!g_panel.load()) {
			if (k == SDLK_F3 && !online_list && e.key.repeat == 0) return Toggle(), true;
			if (k == SDLK_b && online_list && Invocar::g_panel.load() && e.key.repeat == 0) return Invocar::g_panel = false, Toggle(), true;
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
	if (!g_panel.load() && p != Phase::Leaving) return;
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	ImFont*     f    = SoulsUi::Text();
	const float bs = std::round(21 * unit), pad = std::round(24 * unit), tm = static_cast<float>(Anim::Now());
	auto*       dl = ImGui::GetForegroundDrawList();
	std::lock_guard lock(g_m);
	if (p == Phase::Leaving) {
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
	std::string       sub  = Mode() == 2 ? I18n::T("Cada jefe: 1000 almas y un objeto. Tu partida se restaura al salir. (Viaje experimental)")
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
