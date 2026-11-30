// (nivel1) The online level: points for the enemies this player kills while playing online (online and cheats exclude
// each other: CheatsUsed). Included by ds-menu.cpp after ds-invocar.inc; Tick() runs every frame (overlay thread).
//
// How a kill is seen (no change to the game's code): the hit hook that already exists at eboot+0x32cf8a (inmortal1,
// FUN_0032cf20 "apply hit": rdi = the chr hit, rsi = the attacker ChrIns, rdx = the hit) now also passes the attacker;
// a hit by the local player (*(*(0x27cf378)+0x258)) on a living enemy is remembered, and when that enemy's HP
// (chr+0x710) reaches 0 within 5 s of our last hit it is our kill (Loader::DemonsSoulsInmortal::PollKills). As a guest
// the same: each game applies the hits of its own character, so the kill counts for whoever lands the blows.
// The kind, from the enemy's own maximum HP (chr+0x718, the value the game shows in its HP logic): < 300 small (1),
// < 1000 medium (10), < 2500 large (20), >= 2500 a boss (100). Zone bosses also by their flag (the trophies' table,
// FUN_002a7550 on *(0x27bf328)): flag 0 -> 1 while playing = +100, once (a big kill within 10 s of it is not counted
// twice). The thresholds are a first cut: every [nivel] line has the enemy's max HP to tune them.
// Points: the server, per account (op "puntos" of /kyty/invocar, niveles.json). Medals: 1000 bronze, 2000 silver,
// 3000 gold, 4000 the medal of honour.
namespace Nivel {
namespace On = Port::Online;

struct Pending {
	int         points;
	std::string what;
};
std::mutex          g_m;
std::deque<Pending> g_out;          // to the server
std::atomic<long long> g_total {-1}; // mine (the server's answer; -1 unknown)
std::atomic<bool>   g_started {false};

bool Enabled() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_ONLINE");
		return v != nullptr && v[0] == '1';
	}();
	return on && g_saved.multiplayer && !g_saved.online_name.empty() && !g_saved.online_password.empty();
}

int Medal(long long pts) { return pts >= 4000 ? 4 : pts >= 3000 ? 3 : pts >= 2000 ? 2 : pts >= 1000 ? 1 : 0; }
const char* MedalName(int m) {
	switch (m) {
		case 1: return I18n::T("Bronce");
		case 2: return I18n::T("Plata");
		case 3: return I18n::T("Oro");
		case 4: return I18n::T("Medalla de honor");
		default: return "";
	}
}

// A small medal, the menu's look: a coin with a darker rim and a light spot (honour: gold with a red ribbon).
void DrawMedal(ImDrawList* dl, ImVec2 c, float r, int m) {
	if (m <= 0) return;
	static const ImU32 face[5] = {0, IM_COL32(176, 112, 60, 255), IM_COL32(196, 200, 210, 255), IM_COL32(232, 190, 80, 255), IM_COL32(240, 200, 90, 255)};
	static const ImU32 rim[5]  = {0, IM_COL32(100, 60, 30, 255), IM_COL32(110, 114, 124, 255), IM_COL32(150, 110, 30, 255), IM_COL32(160, 30, 30, 255)};
	if (m == 4) { // the ribbon
		dl->AddTriangleFilled({c.x - r * 0.7f, c.y - r * 2.0f}, {c.x - r * 0.1f, c.y - r * 2.0f}, {c.x - r * 0.2f, c.y - r * 0.6f}, IM_COL32(170, 30, 30, 255));
		dl->AddTriangleFilled({c.x + r * 0.7f, c.y - r * 2.0f}, {c.x + r * 0.1f, c.y - r * 2.0f}, {c.x + r * 0.2f, c.y - r * 0.6f}, IM_COL32(130, 20, 20, 255));
	}
	dl->AddCircleFilled(c, r, rim[m], 24);
	dl->AddCircleFilled(c, r * 0.78f, face[m], 24);
	dl->AddCircle(c, r * 0.58f, rim[m], 24, std::max(1.0f, r * 0.12f));
	dl->AddCircleFilled({c.x - r * 0.3f, c.y - r * 0.3f}, r * 0.18f, IM_COL32(255, 255, 255, 120), 12);
}

// The F3 list's text for a player: "1234 pts  Bronce".
std::string Label(long long pts) {
	char b[96];
	const int m = Medal(pts);
	std::snprintf(b, sizeof(b), "%lld %s%s%s", pts, I18n::T("pts"), m > 0 ? "  " : "", MedalName(m));
	return b;
}

void Start() {
	if (!Enabled() || g_started.exchange(true)) return;
	const std::string name = g_saved.online_name, pass = g_saved.online_password;
	std::printf("[nivel] activo: puntos por enemigos matados jugando online (cuenta %s)\n", name.c_str());
	std::fflush(stdout);
	std::thread([name, pass] {
		const std::string host = On::ServerHost() + ":" + std::to_string(On::kDefaultPort);
		for (;;) {
			Pending p {0, {}};
			{
				std::lock_guard lock(g_m);
				if (!g_out.empty()) p = g_out.front();
			}
			if (p.points == 0) {
				std::this_thread::sleep_for(std::chrono::milliseconds(500));
				continue;
			}
			On::InvokeState st;
			std::string     err;
			if (On::Invoke(host, name, pass, "puntos", std::string(), std::to_string(p.points) + "|" + p.what, false, &st, &err)) {
				{
					std::lock_guard lock(g_m);
					if (!g_out.empty()) g_out.pop_front();
				}
				if (st.points >= 0) g_total = st.points;
				std::printf("[nivel] +%d %s: total %lld\n", p.points, p.what.c_str(), st.points);
				std::fflush(stdout);
			} else {
				std::this_thread::sleep_for(std::chrono::seconds(5)); // the server is not there: kept, sent later
			}
		}
	}).detach();
}

void Count(int points, const std::string& what, const char* kind) {
	std::printf("[nivel] muerte contada: %s, tipo %s, %d puntos\n", what.c_str(), kind, points);
	std::fflush(stdout);
	std::lock_guard lock(g_m);
	if (g_out.size() < 500) g_out.push_back({points, what});
}

void Tick() {
	if (!Enabled()) return;
	Start();
	using Clock = std::chrono::steady_clock;
	static Clock::time_point last_boss_points {};
	const auto               now = Clock::now();
	Loader::DemonsSoulsInmortal::Kill kills[16];
	const int                         n = Loader::DemonsSoulsInmortal::PollKills(kills, 16);
	for (int i = 0; i < n; i++) {
		const int   hp = kills[i].max_hp;
		const char* kind;
		int         pts;
		if (hp >= 2500) kind = "jefe", pts = 100;
		else if (hp >= 1000) kind = "grande", pts = 20;
		else if (hp >= 300) kind = "mediano", pts = 10;
		else kind = "pequeno", pts = 1;
		if (pts == 100) {
			if (now - last_boss_points < std::chrono::seconds(10)) continue; // its flag already gave the 100
			last_boss_points = now;
		}
		char what[96];
		std::snprintf(what, sizeof(what), "enemigo id %d vida max %d", kills[i].id, hp);
		Count(pts, what, kind);
	}
	// Zone bosses by their flag (the trophies' table, libs/trophy.cpp kRandoBosses).
	static constexpr uint32_t kBossFlags[] = {4096, 4224, 4360, 4480, 6174, 6272, 6400, 5123, 5251, 5380, 4756, 4895, 4992, 5650, 5770, 5889, 16952};
	static uint8_t            state[sizeof(kBossFlags) / sizeof(kBossFlags[0])] {}; // 0 unknown, 1 alive, 2 dead
	static uint64_t           bits_seen = 0;
	static Clock::time_point  last_read {};
	if (now - last_read < std::chrono::seconds(1)) return;
	last_read = now;
	uint64_t bits = 0;
	if (!Libs::LibKernel::Memory::NativeGuardedRead(&bits, reinterpret_cast<const void*>(RandoTrofeos::kFlagsPtr), 8) || bits < 0x10000) {
		bits_seen = 0;
		return;
	}
	if (bits != bits_seen) { // another save (title, load): everything known again from scratch, nothing counted
		bits_seen = bits;
		std::memset(state, 0, sizeof(state));
	}
	for (size_t k = 0; k < sizeof(kBossFlags) / sizeof(kBossFlags[0]); k++) {
		uint8_t byte = 0;
		if (!Libs::LibKernel::Memory::NativeGuardedRead(&byte, reinterpret_cast<const void*>(bits + (kBossFlags[k] >> 3u)), 1)) continue;
		const uint8_t now_state = ((byte >> (kBossFlags[k] & 7u)) & 1u) != 0 ? 2 : 1;
		if (state[k] == 1 && now_state == 2) {
			if (now - last_boss_points >= std::chrono::seconds(10)) {
				last_boss_points = now;
				char what[64];
				std::snprintf(what, sizeof(what), "jefe de zona (bandera %u)", kBossFlags[k]);
				Count(100, what, "jefe");
			}
		}
		state[k] = now_state;
	}
}

} // namespace Nivel
