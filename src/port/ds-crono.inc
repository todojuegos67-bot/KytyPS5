// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (crono1) CONTRARRELOJ: 20 minutes, 4 phases of 5 minutes, as many points as you can. F6 (twice within 3 s: confirm)
// starts it in your own world (no session, not in a Boss Rush). Each phase: the fog-gate fog of the Boss Rush's travel
// (ds-niebla.h, drawn: the game has no screen effect to call, see there) and the game's own archstone warp
// WarpNextStage FUN_00216300 (BossRush::GameWarp, the same guarded call) to an archstone spot the player can already
// reach (global_event.lua gBPWarpSpots), chosen at random without repeating. Nothing of the game is patched.
//  - Kills: the existing read-only hit hook (inmortal1 0x32cf8a; Loader::DemonsSoulsInmortal::PollKills: an enemy the
//    player hit whose HP chr+0x710 reached 0) and its max HP chr+0x718 for the kind (the online level's cut). When the
//    online level is on it polls them first and passes each kill here (Crono::OnKill), so none is lost.
//  - Prizes: the game's AddItem 0x432be0 through Pvp's queue (DemonsSoulsInventory::GiveNow, cards), souls pgd+0x80
//    (Regalo, as the cup). Medals stored apart: _SaveData/contrarreloj.json (best points and medals; not trophies.json).
// The timer: small, top right (Demon's Souls' HUD: HP / MP / stamina top left, items bottom left, souls bottom right).
// Logs [crono].
namespace Crono {
namespace Inv = Loader::DemonsSoulsInventory;

struct Spot {
	int         area, sect, spawn;
	uint32_t    need; // a boss flag that must be set (0: always)
	const char* name;
};
// gBPWarpSpots (global_event.lua) and the bosses' defeated flags (BossRush::kBosses): an archstone opens with the boss
// before it; the other worlds open with the Phalanx (the Nexus).
constexpr Spot kSpots[] = {
    {2, 0, 999, 0, "Boletaria 1-1"},       {2, 1, 997, 4096, "Boletaria 1-2"},  {2, 2, 996, 4224, "Boletaria 1-3"},   {2, 3, 995, 4360, "Boletaria 1-4"},
    {6, 0, 999, 4096, "Colmillo de Piedra 2-1"}, {6, 1, 997, 6174, "Colmillo de Piedra 2-2"}, {6, 2, 996, 6272, "Colmillo de Piedra 2-3"},
    {4, 0, 999, 4096, "Torre de Latria 3-1"}, {4, 1, 997, 5123, "Torre de Latria 3-2"}, {4, 2, 996, 5251, "Torre de Latria 3-3"},
    {3, 1, 999, 4096, "Santuario de las Tormentas 4-1"}, {5, 0, 999, 4096, "Valle de la Corrupción 5-1"},
};
constexpr int    kPhases = 4;
constexpr double kPhaseLen = 300.0, kTotal = kPhases * kPhaseLen;
// Points by the enemy's max HP (chr+0x718): the online level's cut.
int PointsFor(int max_hp) { return max_hp >= 2500 ? 200 : max_hp >= 1000 ? 50 : max_hp >= 300 ? 25 : 10; }
constexpr int kBronze = 500, kSilver = 1200, kGold = 2500;
int MedalOf(int pts) { return pts >= kGold ? 3 : pts >= kSilver ? 2 : pts >= kBronze ? 1 : 0; }
// Prizes for kills during the run (ds-regalos-tabla.inc ids). kind 'W' = a weapon of that tier the player lacks.
struct Hito {
	int  kills;
	char kind;
	int  id, qty, rarity;
};
constexpr Hito kHitos[] = {
    {10, 'G', 1001, 3, 0},  // Hierba de la media luna x3
    {20, 'G', 2000, 3, 0},  // Frag. de Piedra dura x3
    {30, 'G', 1003, 3, 1},  // Hierba de la luna llena x3
    {40, 'G', 2001, 2, 1},  // Frag. Piedra dura grande x2
    {50, 'W', 2, 1, 1},     // un arma comun que no tengas
    {60, 'G', 2002, 2, 1},  // Trozo de Piedra dura x2
    {80, 'W', 3, 1, 2},     // un arma rara que no tengas
    {100, 'G', -1, 1, 2},   // una piedra pura al azar
};

std::mutex                            m;
std::atomic<bool>                     g_active {false};
bool                                  g_confirm = false; // (crono3) "¿Abandonar el Contrarreloj?" open
int                                   g_confirm_yes = 0; // 1 Sí, 0 No (No by default)
std::chrono::steady_clock::time_point g_confirm_at {};
std::atomic<bool>                     g_leaving {false};  // (crono3) the way to the Nexus after abandoning
std::chrono::steady_clock::time_point g_t0 {}, g_ask {};
int                                   g_phase = 0, g_points = 0, g_kills = 0, g_next_hito = 0;
std::vector<int>                      g_route;           // spots of the 4 phases
std::atomic<bool>                     g_traveling {false};
float                                 g_fog = 0.0f;      // 0..1
std::chrono::steady_clock::time_point g_fog_at {};
std::string                           g_fog_text;
std::chrono::steady_clock::time_point g_point_at {};     // the last points (a glow)
// the final screen
bool                                  g_end = false;
std::chrono::steady_clock::time_point g_end_at {};
int                                   g_end_points = 0, g_end_kills = 0, g_end_medal = 0, g_end_souls = 0;
std::vector<std::string>              g_end_prizes;
constexpr float                       kEndLen = 14.0f;

bool FlagSet(uint32_t f) {
	if (f == 0) return true;
	std::vector<uint8_t> v;
	return BossRush::ReadFlags(&v) && BossRush::Bit(v, f) == 1;
}
// The medals saved apart (for the launcher): best points, how many of each medal.
void Save(int pts, int medal) {
	std::error_code       ec;
	const auto            p = std::filesystem::current_path(ec) / "_SaveData" / "contrarreloj.json";
	int                   best = 0, n[4] {};
	if (FILE* f = std::fopen(p.string().c_str(), "rb")) {
		char buf[256] {};
		std::fread(buf, 1, sizeof(buf) - 1, f);
		std::fclose(f);
		std::sscanf(buf, "{\"mejor\":%d,\"bronce\":%d,\"plata\":%d,\"oro\":%d", &best, &n[1], &n[2], &n[3]);
	}
	best = std::max(best, pts);
	if (medal > 0) n[medal]++;
	if (FILE* f = std::fopen(p.string().c_str(), "wb")) {
		std::fprintf(f, "{\"mejor\":%d,\"bronce\":%d,\"plata\":%d,\"oro\":%d}\n", best, n[1], n[2], n[3]);
		std::fclose(f);
	}
	std::printf("[crono] guardado %s: mejor %d, medallas %d/%d/%d\n", p.string().c_str(), best, n[1], n[2], n[3]);
}
void Owe(char kind, int id, int qty, int rarity) { // (Crono::m held) through Pvp's queue: AddItem and a card each
	std::lock_guard pl(Pvp::m);
	if (kind == 'G' && id < 0) { // a random pure stone (tier 4 'G' 2003..2050 of the gifts' table)
		std::vector<int> pure;
		for (const auto& g: kGifts)
			if (g.tier == 4 && g.kind == 'G' && g.id >= 2003 && g.id <= 2050) pure.push_back(g.id);
		id = pure.empty() ? 2003 : pure[std::random_device {}() % pure.size()];
	}
	Pvp::g_items_owed.push_back({kind, id, qty, rarity});
}

// Phase travel (own thread): the fog in, the game's warp, the load, the fog out.
void Travel(int phase) {
	using namespace std::chrono_literals;
	const Spot& s = kSpots[g_route[static_cast<size_t>(phase)]];
	{
		std::lock_guard lock(m);
		g_fog_text = std::string(I18n::T("Fase ")) + std::to_string(phase + 1) + "/4  ·  " + s.name;
		g_fog_at   = std::chrono::steady_clock::now();
	}
	std::this_thread::sleep_for(1500ms); // the fog covers the screen first
	const bool ok = BossRush::GameWarp(s.area, s.sect, s.spawn) && BossRush::WaitLoad();
	std::this_thread::sleep_for(1500ms);
	std::printf("[crono] fase %d/4: %s, WarpNextStage(%d,%d,0,0,%d) del juego: %s (mapa 0x%08x)\n", phase + 1, s.name, s.area, s.sect, s.spawn,
	            ok ? "hecho" : "FALLO (sigues donde estabas)", BossRush::MapUid());
	std::fflush(stdout);
	g_traveling = false;
}

void Start() {
	std::vector<int> can;
	for (int i = 0; i < static_cast<int>(sizeof(kSpots) / sizeof(kSpots[0])); i++)
		if (FlagSet(kSpots[i].need)) can.push_back(i);
	std::mt19937 rng {std::random_device {}()};
	std::shuffle(can.begin(), can.end(), rng);
	std::lock_guard lock(m);
	g_route.clear();
	for (int k = 0; k < kPhases; k++) g_route.push_back(can[static_cast<size_t>(k) % can.size()]); // fewer than 4 open: they repeat
	g_t0 = std::chrono::steady_clock::now();
	g_phase = 0, g_points = 0, g_kills = 0, g_next_hito = 0, g_end = false;
	Tendencia::Guardar("Contrarreloj"); // (tendencia1)
	g_active    = true;
	g_traveling = true;
	std::printf("[crono] CONTRARRELOJ 20:00 empieza: %zu zonas abiertas, ruta", can.size());
	for (int r: g_route) std::printf(" | %s", kSpots[r].name);
	std::printf("\n");
	std::fflush(stdout);
	std::thread(Travel, 0).detach();
}

// A kill (from Tick or from the online level's poll).
void OnKill(int max_hp) {
	if (!g_active.load()) return;
	std::lock_guard lock(m);
	const int pts = PointsFor(max_hp);
	g_points += pts, g_kills++;
	g_point_at = std::chrono::steady_clock::now();
	std::printf("[crono] baja (vida max %d): +%d = %d puntos, %d bajas\n", max_hp, pts, g_points, g_kills);
	while (g_next_hito < static_cast<int>(sizeof(kHitos) / sizeof(kHitos[0])) && g_kills >= kHitos[g_next_hito].kills) {
		const Hito& h = kHitos[g_next_hito++];
		Owe(h.kind, h.id, h.qty, h.rarity);
		std::printf("[crono] hito de %d bajas: premio %c %d x%d\n", h.kills, h.kind, h.id, h.qty);
	}
	std::fflush(stdout);
}

void Finish() { // (m held)
	g_active     = false;
	Tendencia::Devolver("Contrarreloj"); // (tendencia1)
	g_end        = true;
	g_end_at     = std::chrono::steady_clock::now();
	g_end_points = g_points, g_end_kills = g_kills, g_end_medal = MedalOf(g_points);
	g_end_prizes.clear();
	// the final prize by the medal
	static const int souls[4] = {0, 1000, 3000, 10000};
	g_end_souls = souls[g_end_medal];
	if (g_end_medal >= 1) Owe('G', 2001, 3, 1), g_end_prizes.push_back(I18n::T("Frag. Piedra dura grande x3"));
	if (g_end_medal >= 2) Owe('G', 2002, 2, 1), Owe('W', 3, 1, 2), g_end_prizes.push_back(I18n::T("Trozo de Piedra dura x2")), g_end_prizes.push_back(I18n::T("Arma rara"));
	if (g_end_medal >= 3) Owe('G', -1, 2, 2), Owe('W', 4, 1, 2), g_end_prizes.push_back(I18n::T("Piedra pura x2")), g_end_prizes.push_back(I18n::T("Arma rara única"));
	if (g_end_souls > 0) {
		{
			std::lock_guard pl(Pvp::m);
			Pvp::g_items_owed.push_back({'S', 0, g_end_souls, g_end_medal >= 3 ? 2 : 1});
		}
		std::lock_guard rl(Regalo::g_m);
		Regalo::g_souls_owed += g_end_souls;
		Regalo::TryNow();
	}
	std::printf("[crono] FIN: %d puntos, %d bajas, medallon %d, %d almas\n", g_end_points, g_end_kills, g_end_medal, g_end_souls);
	Save(g_end_points, g_end_medal);
	std::fflush(stdout);
}

// Every frame (overlay thread).
void Start();
// (crono2) KYTY_CONTRARRELOJ=1 (the launcher's "Modo Contrarreloj" with the randomizer): it starts by itself, once per
// launch, when a world (not the Nexus, not the title) has been loaded and the game thread is ready for 8 s.
void AutoStart() {
	static const bool want = [] { const char* v = std::getenv("KYTY_CONTRARRELOJ"); return v != nullptr && v[0] == '1'; }();
	static bool       done = false;
	static auto       since = std::chrono::steady_clock::now();
	if (!want || done || g_active.load()) return;
	const uint32_t uid   = BossRush::MapUid();
	const bool     world = Inv::Ready() && uid != 0 && uid != 0xFFFFFFFFu && (uid >> 24u) >= 2u && (uid >> 24u) <= 6u && Invocar::g_net_state.load() == 0 &&
	                   !BossRush::Active();
	if (!world) { since = std::chrono::steady_clock::now(); return; }
	if (std::chrono::steady_clock::now() - since < std::chrono::seconds(8)) return;
	done = true;
	std::printf("[crono] modo Contrarreloj del lanzador: empieza solo (mapa 0x%08x)\n", uid);
	Start();
}
void Tick() {
	AutoStart();
	{ // the prizes still owed (also after the run's end: the final prize)
		std::lock_guard pl(Pvp::m);
		Pvp::GiveItems();
	}
	if (!g_active.load()) return;
	if (!Nivel::Enabled()) { // offline: the kills polled here (online: Nivel::Tick polls and calls OnKill)
		Loader::DemonsSoulsInmortal::Kill k[16];
		const int n = Loader::DemonsSoulsInmortal::PollKills(k, 16);
		for (int i = 0; i < n; i++) OnKill(k[i].max_hp);
	}
	std::lock_guard lock(m);
	const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - g_t0).count();
	if (el >= kTotal) return Finish();
	const int ph = static_cast<int>(el / kPhaseLen);
	if (ph != g_phase && !g_traveling.load()) {
		g_phase     = ph;
		g_traveling = true;
		std::thread(Travel, ph).detach();
	}
}

// (crono3) Abandoning: the game's own travel to the Nexus (the engine command "+cp11_loadLevel 0 1 forceReload=true
// unlockArchstones=false" through Loader::DemonsSoulsWarp::QueueCommand, the way Boss Rush returns to the Nexus) under
// the port's fog; the final screen shows what was won until then. Own thread.
void LeaveToNexus() {
	using namespace std::chrono_literals;
	{
		std::lock_guard lock(m);
		g_fog_text = I18n::T("Volviendo al Nexo");
		g_fog_at   = std::chrono::steady_clock::now();
	}
	g_traveling = true;
	std::this_thread::sleep_for(1500ms);
	const bool ok = Loader::DemonsSoulsWarp::QueueCommand("+cp11_loadLevel 0 1 forceReload=true unlockArchstones=false") && BossRush::WaitLoad();
	std::this_thread::sleep_for(1500ms);
	std::printf("[crono] abandono: viaje al Nexo %s (mapa 0x%08x)\n", ok ? "hecho" : "FALLO", BossRush::MapUid());
	std::fflush(stdout);
	g_traveling = false;
	g_leaving   = false;
	std::lock_guard lock(m);
	Finish();
}
void Answer(bool yes) { // (m held)
	g_confirm = false;
	if (!yes || !g_active.load()) return;
	std::printf("[crono] abandonado (confirmado): niebla y viaje al Nexo\n");
	g_active  = false;
	g_leaving = true;
	std::thread(LeaveToNexus).detach();
}
// F6: out of a run, twice within 3 s starts it (as before); during a run, once opens "¿Abandonar el Contrarreloj?"
// (Sí / No, No chosen; keyboard Left / Right + Enter, S / N, Esc = No; pad D-pad + A, B = No).
bool OnEvent(const SDL_Event& e) {
	const auto now = std::chrono::steady_clock::now();
	{
		std::lock_guard lock(m);
		if (g_confirm) {
			if (e.type == SDL_KEYDOWN) {
				if (e.key.repeat != 0) return true;
				switch (e.key.keysym.sym) {
					case SDLK_LEFT:
					case SDLK_RIGHT: g_confirm_yes ^= 1; break;
					case SDLK_RETURN:
					case SDLK_KP_ENTER: Answer(g_confirm_yes == 1); break;
					case SDLK_s: Answer(true); break;
					case SDLK_n:
					case SDLK_ESCAPE:
					case SDLK_F6: Answer(false); break;
					default: break;
				}
				return true;
			}
			if (e.type == SDL_CONTROLLERBUTTONDOWN) {
				switch (e.cbutton.button) {
					case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
					case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: g_confirm_yes ^= 1; break;
					case SDL_CONTROLLER_BUTTON_A: Answer(g_confirm_yes == 1); break;
					case SDL_CONTROLLER_BUTTON_B: Answer(false); break;
					default: break;
				}
				return true;
			}
			return false;
		}
	}
	if (e.type != SDL_KEYDOWN || e.key.repeat != 0 || e.key.keysym.sym != SDLK_F6) return false;
	if (g_active.load()) {
		std::lock_guard lock(m);
		g_confirm     = true;
		g_confirm_yes = 0;
		g_confirm_at  = now;
		return true;
	}
	if (g_leaving.load()) return true;
	if (Invocar::g_net_state.load() != 0 || BossRush::Active() || !Inv::Ready()) {
		std::printf("[crono] no se puede empezar ahora (en sesion online, en Boss Rush o sin partida cargada)\n");
		std::fflush(stdout);
		return true;
	}
	if (now - g_ask < std::chrono::seconds(3)) {
		g_ask = {};
		Start();
	} else {
		g_ask = now;
	}
	return true;
}

bool Visible() {
	std::lock_guard lock(m);
	const auto now = std::chrono::steady_clock::now();
	return g_active.load() || g_end || g_confirm || g_leaving.load() || now - g_ask < std::chrono::seconds(3) || g_fog > 0.001f;
}

// A spinning medal: a coin seen at an angle (its width by |cos|), the metal's glow.
void Medal(ImDrawList* dl, ImVec2 c, float r, int medal, float spin, float glow, float alpha = 1.0f) {
	static const DsStyle::Rgb face[4] = {{90, 90, 96}, {176, 112, 60}, {200, 204, 214}, {236, 194, 84}};
	static const DsStyle::Rgb rim[4]  = {{50, 50, 56}, {100, 60, 30}, {110, 114, 124}, {150, 110, 30}};
	const float w = std::max(0.06f, std::fabs(std::cos(spin)));
	for (int k = 4; k >= 1; k--) dl->AddCircleFilled(c, r * (1.0f + 0.25f * k), DsStyle::C(face[medal], 0.05f * glow * alpha), 48);
	dl->AddEllipseFilled(c, {r * w, r}, DsStyle::C(rim[medal], alpha), 0.0f, 48);
	dl->AddEllipseFilled(c, {r * 0.82f * w, r * 0.82f}, DsStyle::C(face[medal], alpha), 0.0f, 48);
	dl->AddEllipse(c, {r * 0.6f * w, r * 0.6f}, DsStyle::C(rim[medal], alpha), 0.0f, 48, std::max(1.0f, r * 0.06f));
	if (w > 0.4f) DsStyle::Rhombus(dl, c, r * 0.22f * w, DsStyle::C(rim[medal], 0.9f * alpha)); // the demon's-soul rhombus in its middle
	dl->AddEllipseFilled({c.x - r * 0.3f * w, c.y - r * 0.32f}, {r * 0.16f * w, r * 0.12f}, IM_COL32(255, 255, 255, static_cast<int>((110 + 100 * glow) * alpha)), 0.0f, 16);
}

void Draw(float width, float height) {
	std::lock_guard lock(m);
	const auto  now  = std::chrono::steady_clock::now();
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	const float tm   = static_cast<float>(Anim::Now());
	auto*       dl   = ImGui::GetForegroundDrawList();
	ImFont*     f    = SoulsUi::Text();
	ImFont*     df   = SoulsUi::Display();
	if (!g_active.load() && !g_end && now - g_ask < std::chrono::seconds(3)) { // the confirmation
		const std::string t = I18n::T("Pulsa F6 otra vez para empezar el CONTRARRELOJ 20:00");
		const ImVec2      z = f->CalcTextSizeA(std::round(22 * unit), FLT_MAX, 0, t.c_str());
		SoulsUi::Panel(dl, {width - z.x - 70 * unit, 40 * unit}, {width - 30 * unit, 40 * unit + z.y + 30 * unit}, unit, 0.95f, tm);
		SoulsUi::Ink(dl, f, std::round(22 * unit), {width - z.x - 50 * unit, 55 * unit}, DsStyle::C(DsStyle::kBone, 1), t);
	}
	// the fog of the phase change
	{
		const float since = std::chrono::duration<float>(now - g_fog_at).count();
		const float want  = g_traveling.load() ? 1.0f : 0.0f;
		g_fog             = want > g_fog ? std::min(1.0f, g_fog + ImGui::GetIO().DeltaTime / 1.2f) : std::max(0.0f, g_fog - ImGui::GetIO().DeltaTime / 1.6f);
		if (g_fog > 0.001f) {
			static float open = 0.0f;
			open              = want < 0.5f ? std::min(1.0f, open + ImGui::GetIO().DeltaTime / 1.6f) : 0.0f;
			DsNiebla::Wall(dl, width, height, unit, g_fog, open, tm);
			const std::string title = SoulsUi::Caps(I18n::T("Contrarreloj"));
			const std::string head  = SoulsUi::Caps(g_fog_text);
			DsNiebla::Title(dl, SoulsUi::TitleFor(head), SoulsUi::TitleFor(title), width, std::round(height * 0.45f), unit, g_fog * (1.0f - open), tm, since, head,
			                title, SoulsUi::Script(head) == 0);
		}
	}
	const float el   = g_active.load() ? std::chrono::duration<float>(now - g_t0).count() : static_cast<float>(kTotal);
	const int   left = std::max(0, static_cast<int>(kTotal - el));
	// ---- the small timer, (hud-br) bottom-right, semi-transparent, sized from its text
	if (g_active.load()) {
		char tt[16];
		std::snprintf(tt, sizeof(tt), "%d:%02d", left / 60, left % 60);
		const bool  hurry = left <= 10 || (static_cast<int>(el) % 300) >= 290;
		const float pulse = hurry ? 0.5f + 0.5f * std::sin(tm * 6.2832f) : 0.0f;
		const float ia = SoulsUi::kHudInk, pad = std::round(12 * unit), ts = std::round(30 * unit);
		const std::string ph = std::string(I18n::T("Fase ")) + std::to_string(std::min(g_phase + 1, kPhases)) + "/4";
		const std::string pt = std::to_string(g_points) + " " + I18n::T("pts");
		const int nm = MedalOf(g_points);
		const int need = nm == 0 ? kBronze : nm == 1 ? kSilver : nm == 2 ? kGold : 0;
		const std::string nx = need > 0 ? std::string(I18n::T("siguiente: ")) + std::to_string(need) : std::string(I18n::T("oro conseguido"));
		const ImVec2 tz = df->CalcTextSizeA(ts, FLT_MAX, 0, "00:00");
		const float  pw = f->CalcTextSizeA(std::round(15 * unit), FLT_MAX, 0, ph.c_str()).x;
		const float  lw = std::max(f->CalcTextSizeA(std::round(18 * unit), FLT_MAX, 0, pt.c_str()).x + 30 * unit, f->CalcTextSizeA(std::round(14 * unit), FLT_MAX, 0, nx.c_str()).x);
		const float  w  = std::round(pad * 2 + std::max(tz.x + 16 * unit + pw, lw));
		const float  h  = std::round(pad * 2 + tz.y + 4 * unit + 18 * unit * 1.3f + 14 * unit * 1.2f);
		const ImVec2 p0 = SoulsUi::CornerSlot(width, height, w, h, unit), p1 {p0.x + w, p0.y + h};
		SoulsUi::Panel(dl, p0, p1, unit * 0.7f, SoulsUi::kHudPanel, tm);
		SoulsUi::Ink(dl, df, ts, {p0.x + pad, p0.y + pad}, hurry ? DsStyle::C(SoulsUi::kBloodHi, ia * (0.75f + 0.25f * pulse)) : DsStyle::C(DsStyle::kBone, ia), tt);
		SoulsUi::Ink(dl, f, std::round(15 * unit), {std::round(p1.x - pad - pw), std::round(p0.y + pad + (tz.y - 15 * unit) * 0.5f)}, DsStyle::C(DsStyle::kBoneDim, ia), ph);
		float y = std::round(p0.y + pad + tz.y + 4 * unit);
		const float glow = std::exp(-std::chrono::duration<float>(now - g_point_at).count() * 1.5f);
		Pvp::Glow(dl, f, std::round(18 * unit), {p0.x + pad, y}, pt, g_point_at.time_since_epoch().count() != 0 ? glow : 0.0f, ia);
		Medal(dl, {p1.x - pad - 10 * unit, y + 9 * unit}, 10 * unit, nm, 0.0f, 0.3f);
		y += std::round(18 * unit * 1.3f);
		SoulsUi::Ink(dl, f, std::round(14 * unit), {p0.x + pad, y}, DsStyle::C(DsStyle::kBoneDim, ia), nx);
	}
	// ---- (crono3) "¿Abandonar el Contrarreloj?" — centred stone panel, two candle-lit plates (No chosen first)
	if (g_confirm) {
		const float since = std::chrono::duration<float>(now - g_confirm_at).count();
		const float a     = SoulsUi::Smooth(0.0f, 0.25f, since);
		DsStyle::Vignette(dl, {0, 0}, {width, height}, a * 0.45f);
		const float  w = std::round(640 * unit), h = std::round(200 * unit);
		const ImVec2 p0 {std::round(width * 0.5f - w * 0.5f), std::round(height * 0.42f - h * 0.5f + (1.0f - SoulsUi::Ease(since / 0.3f)) * 16 * unit)}, p1 {p0.x + w, p0.y + h};
		SoulsUi::Panel(dl, p0, p1, unit, a, tm, since);
		const std::string q  = SoulsUi::Caps(I18n::T("¿Abandonar el Contrarreloj?"));
		ImFont*           qf = SoulsUi::TitleFor(q);
		const float       qs = std::round(26 * unit), qtr = std::round(qs * 0.08f);
		const float       qw = SoulsUi::Heading(nullptr, qf, qs, {0, 0}, q, 1, qtr);
		SoulsUi::Heading(dl, qf, qs, {std::round(p0.x + (w - qw) * 0.5f), p0.y + 34 * unit}, q, a, qtr);
		const std::string sub = std::string(I18n::T("Llevas ")) + std::to_string(g_points) + " " + I18n::T("puntos") + ". " + I18n::T("Volverás al Nexo con lo conseguido.");
		const ImVec2      sz  = f->CalcTextSizeA(std::round(17 * unit), FLT_MAX, 0, sub.c_str());
		SoulsUi::Ink(dl, f, std::round(17 * unit), {std::round(p0.x + (w - sz.x) * 0.5f), p0.y + 78 * unit}, DsStyle::C(DsStyle::kBoneDim, a), sub);
		const char* opt[2] = {I18n::T("Sí"), I18n::T("No")};
		for (int k = 0; k < 2; k++) {
			const bool   sel = (k == 0) == (g_confirm_yes == 1);
			const float  bw = std::round(150 * unit), bh = std::round(44 * unit);
			const float  bx = std::round(width * 0.5f + (k == 0 ? -bw - 20 * unit : 20 * unit));
			const ImVec2 b0 {bx, p1.y - bh - 26 * unit}, b1 {bx + bw, p1.y - 26 * unit};
			DsStyle::CandlePlate(dl, b0, b1, sel ? 1.0f : 0.0f, sel ? 1.0f : 0.15f, a, tm, unit);
			const ImVec2 oz = f->CalcTextSizeA(std::round(22 * unit), FLT_MAX, 0, opt[k]);
			SoulsUi::Ink(dl, f, std::round(22 * unit), {std::round(b0.x + (bw - oz.x) * 0.5f), std::round(b0.y + (bh - oz.y) * 0.5f)},
			             sel ? DsStyle::C(SoulsUi::kGoldLight, a) : DsStyle::C(DsStyle::kBone, a * 0.75f), opt[k]);
		}
	}
	// ---- the final screen
	if (!g_end) return;
	const float t = std::chrono::duration<float>(now - g_end_at).count();
	if (t > kEndLen) { g_end = false; return; }
	const float a  = SoulsUi::Smooth(0.0f, 0.5f, t) * (1.0f - SoulsUi::Smooth(kEndLen - 0.8f, kEndLen, t));
	DsStyle::Vignette(dl, {0, 0}, {width, height}, a * 0.7f);
	const float cx = width * 0.5f;
	// 1. the timer flies from the corner to the centre and becomes the scoreboard (0..0.9 s)
	const float fly = SoulsUi::Ease(t / 0.9f);
	const ImVec2 from {width * 0.97f - 100 * unit, height * 0.97f - 50 * unit}, to {cx, height * 0.28f};
	const ImVec2 at {from.x + (to.x - from.x) * fly, from.y + (to.y - from.y) * fly};
	const float  bw = (230 + 470 * fly) * unit, bh = (108 + 92 * fly) * unit;
	SoulsUi::Panel(dl, {at.x - bw * 0.5f, at.y - bh * 0.5f}, {at.x + bw * 0.5f, at.y + bh * 0.5f}, unit, a, tm, t);
	// 2. the points count up (0.9..2.6 s)
	const int  shown = static_cast<int>(std::round(g_end_points * SoulsUi::Ease((t - 0.9f) / 1.7f)));
	const std::string ps = std::to_string(std::max(0, shown));
	const float  ps_s = std::round(64 * unit * (0.5f + 0.5f * fly));
	const ImVec2 pz = df->CalcTextSizeA(ps_s, FLT_MAX, 0, ps.c_str());
	SoulsUi::Ink(dl, df, ps_s, {std::round(at.x - pz.x * 0.5f), std::round(at.y - pz.y * 0.62f)}, DsStyle::C(SoulsUi::kGoldLight, a), ps);
	const std::string sub = std::to_string(g_end_kills) + " " + I18n::T("bajas") + "  ·  " + I18n::T("CONTRARRELOJ");
	const ImVec2      sz  = f->CalcTextSizeA(std::round(18 * unit), FLT_MAX, 0, sub.c_str());
	SoulsUi::Ink(dl, f, std::round(18 * unit), {std::round(at.x - sz.x * 0.5f), std::round(at.y + bh * 0.5f - 34 * unit)}, DsStyle::C(DsStyle::kBoneDim, a * fly), sub);
	// 3. the medal spins in with its metal's glow (2.4..4.0 s)
	if (t > 2.4f) {
		const float k = SoulsUi::Ease((t - 2.4f) / 1.6f);
		const float spin = (1.0f - k) * 6.2832f * 3.0f;
		const float r = 70 * unit * (0.4f + 0.6f * k);
		Medal(dl, {cx, height * 0.5f}, r, g_end_medal, spin, k * (0.6f + 0.4f * DsStyle::Breath(tm, 2.0f)));
		const std::string mn = SoulsUi::Caps(I18n::T(g_end_medal == 3 ? "Medallón de oro" : g_end_medal == 2 ? "Medallón de plata" : g_end_medal == 1 ? "Medallón de bronce" : "Sin medallón"));
		const float mw = SoulsUi::Heading(nullptr, SoulsUi::TitleFor(mn), std::round(24 * unit), {0, 0}, mn, 1, std::round(24 * unit * 0.12f));
		SoulsUi::Heading(dl, SoulsUi::TitleFor(mn), std::round(24 * unit), {std::round(cx - mw * 0.5f), std::round(height * 0.5f + 84 * unit)}, mn, a * k, std::round(24 * unit * 0.12f));
	}
	// 4. the prizes fall as a fan of small cards (4.0 s ..)
	std::vector<std::string> cards = g_end_prizes;
	if (g_end_souls > 0) cards.insert(cards.begin(), std::to_string(g_end_souls) + " " + I18n::T("almas"));
	for (size_t i = 0; i < cards.size(); i++) {
		const float k   = SoulsUi::Ease((t - 4.0f - 0.18f * static_cast<float>(i)) / 0.7f);
		if (k <= 0.0f) continue;
		const float n   = static_cast<float>(cards.size());
		const float ang = (static_cast<float>(i) - (n - 1) * 0.5f) * 0.16f; // the fan
		const ImVec2 c {cx + std::sin(ang) * 520 * unit, height * 0.78f - (1.0f - k) * 260 * unit + (1.0f - std::cos(ang)) * 300 * unit};
		const float cw = 150 * unit, ch = 96 * unit, ca = std::cos(ang), sa = std::sin(ang);
		const auto  R  = [&](float x, float y) { return ImVec2 {c.x + x * ca - y * sa, c.y + x * sa + y * ca}; };
		dl->AddQuadFilled(R(-cw / 2, -ch / 2), R(cw / 2, -ch / 2), R(cw / 2, ch / 2), R(-cw / 2, ch / 2), DsStyle::C(DsStyle::kInk, a * k * 0.95f));
		dl->AddQuad(R(-cw / 2, -ch / 2), R(cw / 2, -ch / 2), R(cw / 2, ch / 2), R(-cw / 2, ch / 2), DsStyle::C(DsStyle::kGold, a * k), std::max(1.0f, 1.5f * unit));
		const ImVec2 tz = f->CalcTextSizeA(std::round(15 * unit), FLT_MAX, cw - 16 * unit, cards[i].c_str());
		SoulsUi::Ink(dl, f, std::round(15 * unit), {std::round(c.x - std::min(tz.x, cw - 16 * unit) * 0.5f), std::round(c.y - tz.y * 0.5f)}, DsStyle::C(DsStyle::kBone, a * k), cards[i], cw - 16 * unit);
	}
	// 5. the winner, a golden fade (solo: you)
	if (t > 5.5f) {
		const float       k  = SoulsUi::Smooth(5.5f, 7.0f, t);
		const std::string wn = std::string(I18n::T("Ganador: ")) + (g_saved.online_name.empty() ? std::string(I18n::T("tú")) : g_saved.online_name);
		const std::string cw = SoulsUi::Caps(wn);
		ImFont*           wf = SoulsUi::TitleFor(cw);
		const float       ws = std::round(30 * unit);
		const float       ww = SoulsUi::Heading(nullptr, wf, ws, {0, 0}, cw, 1, std::round(ws * 0.1f));
		SoulsUi::Heading(dl, wf, ws, {std::round(cx - ww * 0.5f), std::round(height * 0.13f)}, cw, a * k, std::round(ws * 0.1f));
	}
}
} // namespace Crono
