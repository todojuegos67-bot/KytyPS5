// Traído de todojuegos67-bot/kytyps5 (GPL-2)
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
// twice; regalo2: only after the save settled, right after a fight, once per flag and session). The thresholds are a first cut: every [nivel] line has the enemy's max HP to tune them.
// Points: the server, per account (op "puntos" of /kyty/invocar, niveles.json). Medals: 1000 bronze, 2000 silver,
// 3000 gold, 4000 the medal of honour.
namespace Crono { void OnKill(int max_hp); } // (crono1) ds-crono.inc: each kill also counts for a running CONTRARRELOJ
namespace Regalo { void BossKilled(uint32_t flag); } // (regalo3) ds-regalos.inc: a zone boss defeated gives its own gift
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
			if (On::Invoke(host, name, OnlinePass::Get(pass), "puntos", std::string(), std::to_string(p.points) + "|" + p.what, false, &st, &err)) {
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
		Crono::OnKill(hp); // (crono1)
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
	// (regalo2) A flag counts only when it goes 0 -> 1 DURING play: the published version took its "alive" base from
	// the title / the loading (the flag area still empty, same pointer) and then counted a boss killed long ago in the
	// save as a new kill on every load (logs 20261202-011758 / 075631: "+100 jefe de zona (bandera 4096)" with no boss
	// fought, then gifts). Now: the base is taken only after the whole flag area (0x4680 bits at *(0x27bf328),
	// FUN_002a7550) has been non-empty and without a big change (a load: > 64 bits at once) for 15 s; a flip counts only
	// if this player hit an enemy in the last 3 min (the hit hook 0x32cf8a, a fight); and each flag once per session
	// (the server also: once per account and flag in 24 h, for the old clients).
	static constexpr uint32_t kBossFlags[] = {4096, 4224, 4360, 4480, 6174, 6272, 6400, 5123, 5251, 5380, 4756, 4895, 4992, 5650, 5770, 5889, 16952};
	constexpr size_t          kN = sizeof(kBossFlags) / sizeof(kBossFlags[0]);
	static uint8_t            state[kN] {}; // 0 unknown, 1 alive, 2 dead
	static bool               counted[kN] {}; // already counted in this session
	static uint64_t           bits_seen = 0;
	static int                pop_seen  = -1;
	static Clock::time_point  stable_since {};
	static Clock::time_point  last_read {};
	if (now - last_read < std::chrono::seconds(1)) return;
	last_read = now;
	uint64_t bits = 0;
	static uint8_t area[RandoTrofeos::kFlagLimit / 8];
	if (!Libs::LibKernel::Memory::NativeGuardedRead(&bits, reinterpret_cast<const void*>(RandoTrofeos::kFlagsPtr), 8) || bits < 0x10000 ||
	    !Libs::LibKernel::Memory::NativeGuardedRead(area, reinterpret_cast<const void*>(bits), sizeof(area))) {
		bits_seen = 0;
		pop_seen  = -1;
		std::memset(state, 0, sizeof(state));
		return;
	}
	int pop = 0;
	for (uint8_t b: area) pop += std::popcount(b);
	const bool load = bits != bits_seen || pop == 0 || pop_seen < 0 || (pop > pop_seen ? pop - pop_seen : pop_seen - pop) > 64;
	if (load) { // another save (title, load): everything known again from scratch after 15 s, nothing counted
		if (pop != 0 && pop_seen != pop) std::printf("[nivel] banderas: partida cargada o cambiada (%d -> %d activas), base de jefes de nuevo en 15 s\n", pop_seen, pop);
		bits_seen    = bits;
		stable_since = now;
		std::memset(state, 0, sizeof(state));
	}
	pop_seen = pop;
	if (pop == 0 || now - stable_since < std::chrono::seconds(15)) return; // (title / still loading)
	const bool fight = Loader::DemonsSoulsInmortal::MsSinceLastHit() < 180000;
	for (size_t k = 0; k < kN; k++) {
		const uint32_t f        = kBossFlags[k];
		const uint8_t  now_state = ((area[f >> 3u] >> (f & 7u)) & 1u) != 0 ? 2 : 1;
		if (state[k] == 1 && now_state == 2) {
			if (counted[k] || !fight) {
				std::printf("[nivel] jefe de zona (bandera %u) IGNORADO: %s\n", f, counted[k] ? "ya contado en esta sesion" : "sin combate en los ultimos 3 min (no es una muerte nueva)");
				std::fflush(stdout);
			} else if (now - last_boss_points >= std::chrono::seconds(10)) {
				last_boss_points = now;
				counted[k]       = true;
				char what[64];
				std::snprintf(what, sizeof(what), "jefe de zona (bandera %u)", f);
				Count(100, what, "jefe");
				Regalo::BossKilled(f); // (regalo3) the boss's own gift (ds-regalos.inc)
			}
		}
		state[k] = now_state;
	}
}

// (ranking1) The launcher's ranking: loaded once in the background when the launcher is drawn (the server's
// /kyty/ranking, read only, no login); the top 5 (place, name, points, medal) and my place if I am not among them;
// "Sin conexión" if the server does not answer. A dark card under the key hints, the launcher's look.
std::mutex                   g_rank_m;
Port::Online::RankingState   g_rank;
std::atomic<int>             g_rank_state {0}; // 0 not asked, 1 loading, 2 ready, 3 no connection

// (lanzador-centro1) the ONLINE header's width (the launcher lays its row out with it)
float HeaderWidth(ImFont* f, float unit) {
	const float hs = std::max(11.0f, std::round(14 * unit)), hp = std::round(8 * unit);
	return f->CalcTextSizeA(hs, FLT_MAX, 0, (std::string("v  ") + I18n::T("ONLINE")).c_str()).x + hp * 2;
}
void DrawRanking(ImDrawList* fg, ImFont* f, float right_x, float y, float unit, float hx, float hy) {
	if (fg == nullptr || f == nullptr) return;
	if (int expected = 0; g_rank_state.compare_exchange_strong(expected, 1)) { // first draw: load it once
		const std::string name = g_saved.online_name;
		std::thread([name] {
			Port::Online::RankingState st;
			const bool ok = Port::Online::Ranking(Port::Online::ServerHost() + ":" + std::to_string(Port::Online::kDefaultPort), name, &st);
			{
				std::lock_guard lock(g_rank_m);
				g_rank = st;
			}
			g_rank_state = ok ? 2 : 3;
			std::printf("[ranking] %s: %zu en el top%s\n", ok ? "cargado" : "sin conexion", st.top.size(),
			            ok && st.me.place > 0 ? (", tu puesto " + std::to_string(st.me.place)).c_str() : "");
			std::fflush(stdout);
			Bump();
		}).detach();
	}
	// (online-plegable1) Folded by default: only a small "ONLINE" header (the key plates' look); a click opens the
	// whole card under it (ranking, duels, group password), another click folds it.
	static bool open = false;
	{
		const float  hs  = std::max(11.0f, std::round(14 * unit)), hp = std::round(8 * unit);
		const std::string lbl = std::string(open ? "v  " : ">  ") + I18n::T("ONLINE");
		const ImVec2 ts2 = f->CalcTextSizeA(hs, FLT_MAX, 0, lbl.c_str());
		const float  wv  = std::round(280 * unit);
		const ImVec2 h0 {hx, hy}, h1 {hx + ts2.x + hp * 2, hy + ts2.y + hp * 1.4f};
		(void)wv;
		const ImVec2 mp  = ImGui::GetIO().MousePos;
		const bool   hot = mp.x >= h0.x && mp.x <= h1.x && mp.y >= h0.y && mp.y <= h1.y;
		if (hot && ImGui::IsMouseClicked(0)) open = !open, Bump();
		fg->AddRectFilled(h0, h1, IM_COL32(6, 7, 10, hot ? 230 : 190), 6 * unit);
		fg->AddRect(h0, h1, IM_COL32(204, 176, 122, hot ? 230 : 160), 6 * unit, 0, std::max(1.0f, 1.2f * unit));
		fg->AddText(f, hs, {h0.x + hp + 1, h0.y + hp * 0.7f + 1}, IM_COL32(0, 0, 0, 220), lbl.c_str());
		fg->AddText(f, hs, {h0.x + hp, h0.y + hp * 0.7f}, IM_COL32(250, 220, 150, 255), lbl.c_str());
		if (!open) return;
	}
	const int   state = g_rank_state.load();
	// (lanzador-der1) compact and legible: brighter text, bigger rows, a more opaque card, fixed columns
	const float ts = std::max(11.0f, std::round(16 * unit)), bs = std::max(11.0f, std::round(15 * unit));
	const float w = std::round(280 * unit), row = std::round(bs + 7 * unit), pad = std::round(10 * unit);
	const char* help = I18n::T("Para jugar solo con un amigo, poned los dos la misma contraseña en Ajustes > Red.");
	const float help_h = f->CalcTextSizeA(bs * 0.82f, FLT_MAX, w - pad * 2, help).y;
	std::lock_guard lock(g_rank_m);
	const bool  me_extra = state == 2 && g_rank.me.place > 5;
	const int   drows    = state == 2 && !g_rank.duels.empty() ? static_cast<int>(g_rank.duels.size()) + 1 : 0; // (duelo2) title + rows
	const int   rows     = (state == 2 ? std::max<int>(1, static_cast<int>(g_rank.top.size())) + (me_extra ? 1 : 0) : 1) + drows;
	const float pw_h     = 12 * unit + bs + help_h; // (grupo1, grupo2) the group password lines under the ranking
	const float h        = pad * 2 + ts + 8 * unit + rows * row + (me_extra ? 6 * unit : 0) + pw_h;
	const ImVec2 p0 {right_x - w, y}, p1 {right_x, y + h};
	for (int i = 3; i >= 1; i--) {
		const float g = static_cast<float>(i) * 3 * unit;
		fg->AddRectFilled({p0.x - g, p0.y - g}, {p1.x + g, p1.y + g}, IM_COL32(4, 5, 8, 34), 10 * unit + g);
	}
	fg->AddRectFilled(p0, p1, IM_COL32(6, 7, 10, 205), 10 * unit);
	fg->AddRect(p0, p1, IM_COL32(204, 176, 122, 120), 10 * unit, 0, std::max(1.0f, 1.2f * unit));
	const auto text = [&](float size, ImVec2 at, ImU32 col, const char* t) {
		fg->AddText(f, size, {at.x + 1, at.y + 1}, IM_COL32(0, 0, 0, 235), t);
		fg->AddText(f, size, {at.x + 1.5f, at.y + 1.5f}, IM_COL32(0, 0, 0, 130), t);
		fg->AddText(f, size, at, col, t);
	};
	const ImU32 gold = IM_COL32(250, 220, 150, 255), ink = IM_COL32(252, 246, 232, 255), dim = IM_COL32(222, 214, 196, 245);
	{ // (grupo1, grupo2) under the ranking, always (also without a connection): the public group password, and how to play
	  // only with a friend (both the same password in the game's Settings > Network)
		const float py = p1.y - pad - (bs + 4 * unit + help_h);
		fg->AddLine({p0.x + pad, py - 4 * unit}, {p1.x - pad, py - 4 * unit}, IM_COL32(204, 176, 122, 60), 1.0f);
		const char*  lbl = I18n::T("Contraseña grupal:");
		const ImVec2 ls  = f->CalcTextSizeA(bs, FLT_MAX, 0, lbl);
		text(bs, {p0.x + pad, py}, dim, lbl);
		text(bs, {p0.x + pad + ls.x + 6 * unit, py}, gold, "todojuegos67");
		fg->AddText(f, bs * 0.82f, {p0.x + pad + 1, py + bs + 5 * unit}, IM_COL32(0, 0, 0, 220), help, nullptr, w - pad * 2);
		fg->AddText(f, bs * 0.82f, {p0.x + pad, py + bs + 4 * unit}, dim, help, nullptr, w - pad * 2);
	}
	float       yy   = p0.y + pad;
	text(ts, {p0.x + pad, yy}, gold, I18n::T("Clasificación online"));
	yy += ts + 8 * unit;
	if (state != 2) {
		text(bs, {p0.x + pad, yy}, dim, state == 3 ? I18n::T("Sin conexión") : I18n::T("Cargando..."));
		return;
	}
	if (g_rank.top.empty()) {
		text(bs, {p0.x + pad, yy}, dim, I18n::T("Aún nadie tiene puntos."));
		return;
	}
	const auto line = [&](const Port::Online::RankingEntry& e, bool mine) {
		char a[16], b[48];
		std::snprintf(a, sizeof(a), "%d.", e.place);
		std::snprintf(b, sizeof(b), "%lld %s", e.points, I18n::T("pts"));
		const ImU32 col = mine ? gold : ink;
		text(bs, {p0.x + pad, yy}, e.place <= 3 ? gold : dim, a);
		text(bs, {p0.x + pad + 30 * unit, yy}, col, e.name.c_str());
		const ImVec2 sz = f->CalcTextSizeA(bs, FLT_MAX, 0, b);
		const int    m  = Medal(e.points);
		text(bs, {p1.x - pad - sz.x - 24 * unit, yy}, col, b);
		DrawMedal(fg, {p1.x - pad - 8 * unit, yy + bs * 0.55f}, 7 * unit, m);
		yy += row;
	};
	for (const auto& e: g_rank.top) line(e, e.name == g_rank.me.name && !e.name.empty());
	if (me_extra) {
		fg->AddLine({p0.x + pad, yy}, {p1.x - pad, yy}, IM_COL32(204, 176, 122, 60), 1.0f);
		yy += 6 * unit;
		line(g_rank.me, true);
	}
	if (!g_rank.duels.empty()) { // (duelo2) the duels: wins (and defeats) of the top 5
		text(bs, {p0.x + pad, yy + 2 * unit}, IM_COL32(240, 150, 130, 255), I18n::T("Duelos"));
		yy += row;
		for (const auto& e: g_rank.duels) {
			char a[16], b[64];
			std::snprintf(a, sizeof(a), "%d.", e.place);
			std::snprintf(b, sizeof(b), "%lld %s / %lld %s", e.points, I18n::T("vict."), e.defeats, I18n::T("derr."));
			const ImU32 col = e.name == g_rank.me.name ? gold : ink;
			text(bs, {p0.x + pad, yy}, e.place <= 3 ? gold : dim, a);
			text(bs, {p0.x + pad + 30 * unit, yy}, col, e.name.c_str());
			const ImVec2 sz = f->CalcTextSizeA(bs, FLT_MAX, 0, b);
			text(bs, {p1.x - pad - sz.x, yy}, col, b);
			yy += row;
		}
	}
}

} // namespace Nivel
