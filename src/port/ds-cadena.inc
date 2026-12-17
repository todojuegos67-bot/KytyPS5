// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (cadena1) CADENA DE BOTS (KYTY_PVP_BOTS=1): the game's own black phantoms as bots (local/pvp-bots.h kSpecs: 1-1
// Miralda la Negra, 3-1 the black phantom before the association, 4-1 Satsuki la Negra), one after another. Started from
// F3 > Sala PVP > "Cadena de bots". Each victory: souls and an item that grow with the victory number N (cards), then,
// 4 s later, the fog and the game's own archstone warp (WarpNextStage FUN_00216300, BossRush::GameWarp) to the next
// world with a bot, in a random loop among the reachable archstones (pvp-bots11: 1-1, 1-2, 2-3, 3-1, 4-1, 4-2, 4-3, 5-3; kSpecs) (3-1 and 4-1 open with the Phalanx dead,
// flag 4096; without it only 1-1, and the chain stays there). Each bot: another class (no repeat until the 10 are
// used), another face / hair and another name (DressBot, at each map load), stronger with each victory. The player's death
// ends the run (pvp-bots10: result card, then the Nexus). F6: "¿Abandonar la cadena?" Sí / No (No first); Sí: the fog and the Nexus
// ("+cp11_loadLevel 0 1", as Boss Rush). The counter: small, top right. Logs [cadena].
namespace Cadena {
namespace Inv = Loader::DemonsSoulsInventory;

std::mutex                            m;
std::atomic<bool>                     g_active {false}, g_travel {false};
std::vector<int>                      g_broken_sites; // (pvp-bots13) kSpecs indices broken for the whole session
int                                   g_n = 0, g_best = 0, g_route_i = 0;
std::vector<int>                      g_route;                 // indexes into PvpBots::kSpecs
std::chrono::steady_clock::time_point g_next_at {};            // the travel after a victory
bool                                  g_next = false, g_leave_after = false;
bool                                  g_confirm = false;
int                                   g_confirm_yes = 0;
std::chrono::steady_clock::time_point g_confirm_at {}, g_fog_at {}, g_win_at {};
std::string                           g_fog_text, g_last_name;
float                                 g_fog = 0.0f;
int                                   g_end_n = -1;           // (pvp-bots10) the result card after a death
std::chrono::steady_clock::time_point g_end_at {};
bool                                  g_end_pending = false;  // waiting for the game's respawn, then the Nexus

// The prize of victory N: souls 200 x 2^(N-1), at most 6400 (N >= 6); the item climbs with N.
int Souls(int n) { return std::min(200 << std::min(std::max(n, 1) - 1, 5), 6400); }
struct Item {
	char        kind;
	int         id, qty, rarity;
	const char* text;
};
Item ItemFor(int n) {
	switch (std::max(n, 1)) {
		case 1: return {'G', 1003, 3, 0, "Hierba de la luna llena x3"};
		case 2: return {'G', 2000, 3, 0, "Frag. de Piedra dura x3"};
		case 3: return {'G', 2001, 2, 1, "Frag. Piedra dura grande x2"};
		case 4: return {'G', 2002, 2, 1, "Trozo de Piedra dura x2"};
		case 5: return {'G', -1, 1, 2, "Una piedra pura"};
		case 6: return {'W', 2, 1, 1, "Un arma que no tengas"};
		case 7: return {'W', 3, 1, 2, "Un arma rara que no tengas"};
		default: return {'W', 4, 1, 2, "Un arma rara unica que no tengas"};
	}
}

// (pvp-bots11) Each archstone opens with the boss before it (Spec::need, BossRush::kBosses' flags); the first spot of
// the other worlds with the Phalanx (4096), as before.
bool Reachable(const PvpBots::Spec& s) {
	const uint32_t need = s.need != 0 ? s.need : s.area == 2 ? 0u : 4096u;
	if (need == 0) return true;
	std::vector<uint8_t> f;
	// (pvp-bots17) the flags read failing (not yet loaded) used to leave only 1-1 in the route: retried before giving up
	for (int t = 0; t < 10; t++) {
		if (BossRush::ReadFlags(&f)) return BossRush::Bit(f, need) == 1;
		std::this_thread::sleep_for(std::chrono::milliseconds(50));
	}
	std::printf("[cadena] banderas del juego ilegibles: %s fuera de la ruta\n", s.world);
	return false;
}
void Travel(int spec_i) { // own thread
	using namespace std::chrono_literals;
	const auto& s = PvpBots::kSpecs[spec_i];
	{
		std::lock_guard lock(m);
		g_fog_text = std::string(I18n::T("Siguiente rival: ")) + s.world;
		g_fog_at   = std::chrono::steady_clock::now();
	}
	g_travel = true;
	PvpBots::g_target = spec_i; // (pvp-bots11) the MSB part goes to this archstone's spot (two spots can share a map)
	std::this_thread::sleep_for(1500ms);
	const bool ok = BossRush::GameWarp(s.area, s.block, s.ev) && BossRush::WaitLoad();
	std::this_thread::sleep_for(1500ms);
	std::printf("[cadena] viaje a %s: WarpNextStage(%d,%d,0,0,%d) del juego: %s (mapa 0x%08x)\n", s.world, s.area, s.block, s.ev, ok ? "hecho" : "FALLO",
	            BossRush::MapUid());
	std::fflush(stdout);
	if (ok) Pvp::SitioAbierto(); // (pvp-sitio1) to an open place of this map, the bot 4.5 m away
	g_travel = false;
}
void LeaveToNexus() { // own thread
	using namespace std::chrono_literals;
	{
		std::lock_guard lock(m);
		g_fog_text = I18n::T("Volviendo al Nexo");
		g_fog_at   = std::chrono::steady_clock::now();
	}
	g_travel = true;
	PvpBots::g_target = -1; // (pvp-bots11)
	PvpBots::g_open_site = -1; // (pvp-sitio1)
	std::this_thread::sleep_for(1500ms);
	const bool ok = Loader::DemonsSoulsWarp::QueueCommand("+cp11_loadLevel 0 1 forceReload=true unlockArchstones=false") && BossRush::WaitLoad();
	std::this_thread::sleep_for(1500ms);
	std::printf("[cadena] abandono: viaje al Nexo %s\n", ok ? "hecho" : "FALLO");
	std::fflush(stdout);
	g_travel = false;
	Tendencia::Devolver("Bot aleatorio"); // (tendencia1) death, abandon, no sites: all end here
}

// (pvp-bots11) 1-1 / 1-2 and 4-1 / 4-2 share a map: never one right after the other (the next bot must come from a
// fresh load of its map, not a warp inside the map that just lost its phantom).
bool SameMapNext(const std::vector<int>& r) {
	for (size_t i = 0; i + 1 < r.size(); i++)
		if (std::strcmp(PvpBots::kSpecs[r[i]].map, PvpBots::kSpecs[r[i + 1]].map) == 0) return true;
	return false;
}
void Start() {
	if (!Pvp::BotsAvailable()) return;
	std::lock_guard lock(m);
	g_route.clear();
	for (int i = 0; i < PvpBots::kSpecCount; i++)
		if (Reachable(PvpBots::kSpecs[i]) && std::find(g_broken_sites.begin(), g_broken_sites.end(), i) == g_broken_sites.end()) g_route.push_back(i);
	g_n = 0, g_next = false, g_active = true;
	Tendencia::Guardar("Bot aleatorio"); // (tendencia1)
	PvpBots::g_run = true; // (pvp-bots14) the game data edits / hooks only from here (the travel below reloads the map)
	PvpBots::g_level = 0; // (pvp-bots10) the first bot as it is
	// (cadena2) a random world first (any of them, from anywhere), then the others in a random order without repeating
	// (pvp-bots16) seeded with random_device + clock + counter (PvpBots::Reseed): MinGW's random_device alone can give
	// the same numbers every run, which gave the same first world (and bot) each time.
	const uint64_t seed = PvpBots::Reseed();
	auto&          rng  = PvpBots::Rng();
	// (pvp-bots17) never the same first scenario as the last run (when there are two or more)
	static int last_first = -1;
	for (int t = 0; t < 200; t++) {
		std::shuffle(g_route.begin(), g_route.end(), rng);
		if (!SameMapNext(g_route) && (g_route.size() < 2 || g_route.front() != last_first)) break;
	}
	if (!g_route.empty()) last_first = g_route.front();
	std::printf("[pvp-bot] semilla de la partida %016llx, orden de escenarios:", static_cast<unsigned long long>(seed));
	for (int r: g_route) std::printf(" %s", PvpBots::kSpecs[r].world);
	std::printf("\n");
	g_route_i = 0;
	std::printf("[cadena] BOT ALEATORIO empieza: %zu mundos con bot, orden:", g_route.size());
	for (int r: g_route) std::printf(" %s", PvpBots::kSpecs[r].world);
	{ // (pvp-bots18) the Phalanx (flag 4096) gates the other worlds' archstones: shown in the log, nothing changes
		std::vector<uint8_t> f;
		const int            ph = BossRush::ReadFlags(&f) ? BossRush::Bit(f, 4096) : -1;
		std::printf(" [Falange %s]", ph == 1 ? "muerta: mundos abiertos" : ph == 0 ? "VIVA: solo Boletaria 1-1" : "bandera ilegible");
	}
	std::printf("%s\n", g_route.size() < 2 ? " (sin la Falange muerta solo hay Boletaria 1-1; cada piedra intermedia se abre con su jefe)" : "");
	std::fflush(stdout);
	if (!g_route.empty()) std::thread(Travel, g_route[0]).detach();
}

// (cadena2) Log 20261204-033221-877: "Fatal: abort" right after "ha caido": OnBotDead was called from Pvp::Draw, which
// holds Pvp::m, and it locked Pvp::m again (std::mutex relocked by the same thread: std::system_error, abort). Now the
// death is only noted there (no lock) and handled here, in Tick.
std::mutex  g_dead_m;
std::string g_dead_name;
bool        g_dead = false;
void QueueBotDead(const std::string& name) {
	std::lock_guard lock(g_dead_m);
	g_dead      = true;
	g_dead_name = name;
}
// (pvp-bots13) A site whose bot never comes alive (QUIETO after 8 retries, or no chr): out of the route for this
// session and straight to another site, without ending the run nor counting anything against the player.
std::atomic<bool> g_broken_q {false};
std::string       g_broken_why;
void QueueSiteBroken(const char* why) {
	if (!g_active.load() || g_travel.load() || g_broken_q.load()) return;
	{
		std::lock_guard lock(g_dead_m);
		g_broken_why = why;
	}
	g_broken_q = true;
}
void OnBotDead(const std::string& name) {
	if (!g_active.load()) return;
	std::lock_guard lock(m);
	g_n++;
	g_best      = std::max(g_best, g_n);
	PvpBots::g_level = g_n; // (pvp-bots10) the next bot: +9 % HP and attack per victory (x2 at most)
	g_win_at    = std::chrono::steady_clock::now();
	g_last_name = name;
	const int  souls = Souls(g_n);
	const Item it    = ItemFor(g_n);
	{
		std::lock_guard pl(Pvp::m);
		Pvp::g_items_owed.push_back({'S', 0, souls, g_n >= 6 ? 2 : g_n >= 3 ? 1 : 0});
		int id = it.id;
		if (it.kind == 'G' && id < 0) {
			std::vector<int> pure;
			for (const auto& g: kGifts)
				if (g.tier == 4 && g.kind == 'G' && g.id >= 2003 && g.id <= 2050) pure.push_back(g.id);
			id = pure.empty() ? 2003 : pure[PvpBots::Rng()() % pure.size()];
		}
		Pvp::g_items_owed.push_back({it.kind, id, it.qty, it.rarity});
		if (g_n >= 8) Pvp::g_items_owed.push_back({'G', 2003 + static_cast<int>(PvpBots::Rng()() % 4) * 3, 1, 2}); // + a pure stone
	}
	{
		std::lock_guard rl(Regalo::g_m);
		Regalo::g_souls_owed += souls;
		Regalo::TryNow();
	}
	std::printf("[cadena] victoria %d contra %s: %d almas + %s; siguiente mundo en 4 s\n", g_n, name.c_str(), souls, it.text);
	std::fflush(stdout);
	g_next    = true;
	g_next_at = std::chrono::steady_clock::now() + std::chrono::seconds(4);
}

void Tick() {
	{ // (modos-aislados1) back at the title (no map for 20 s) with the run still on: it ends here, so the edits / hooks
	  // (PvpBots::g_run: MSB part, map scripts, damage scale) never reach the normal game loaded next.
		static auto    map_seen = std::chrono::steady_clock::now();
		const uint32_t mp       = BossRush::MapUid();
		if (mp != 0 && mp != 0xFFFFFFFFu) map_seen = std::chrono::steady_clock::now();
		if ((g_active.load() || PvpBots::g_run.load()) && !g_travel.load() && std::chrono::steady_clock::now() - map_seen > std::chrono::seconds(20)) {
			std::lock_guard lock(m);
			g_active = false, g_next = false, g_confirm = false, g_end_pending = false, PvpBots::g_run = false, PvpBots::g_target = -1;
			Loader::DemonsSoulsInmortal::SetBotScale(0, 1.0f);
			std::printf("[modos-aislados] cadena de bots cerrada: 20 s sin mapa (vuelta al titulo); nada del modo sigue activo en la partida normal\n");
			std::fflush(stdout);
			Tendencia::Devolver("Bot aleatorio");
		}
	}
	{
		std::string dn;
		bool        d = false;
		{
			std::lock_guard lock(g_dead_m);
			d = g_dead, dn = g_dead_name, g_dead = false;
		}
		if (d) OnBotDead(dn);
	}
	// (pvp-bots10) the player's death ENDS the run: the counter stops, the result card is shown, and once the game has
	// brought the player back (its own death reload: HP > 0 again, chr +0x710 of PlayerIns *(*(eboot+0x27cf378)+0x258))
	// the game's own way to the Nexus, the same as F6 (LeaveToNexus: "+cp11_loadLevel 0 1", as Boss Rush).
	const uint64_t man = BossRush::Rd64(BossRush::kEb + 0x27cf378), me = man ? BossRush::Rd64(man + 0x258) : 0;
	const int      hp  = me ? BossRush::Rd32s(me + 0x710) : -1;
	if (g_end_pending && !g_travel.load()) {
		static bool saw_dead = false;
		if (hp == 0) saw_dead = true;
		const bool back    = saw_dead && hp > 0;
		const bool timeout = std::chrono::steady_clock::now() - g_end_at > std::chrono::seconds(25);
		if (back || timeout) {
			g_end_pending = false, saw_dead = false;
			std::printf("[cadena] de vuelta tras caer (%s): viaje al Nexo\n", back ? "vida > 0" : "25 s sin volver");
			std::fflush(stdout);
			std::thread(LeaveToNexus).detach();
		}
	}
	if (!g_active.load()) return;
	{
		std::lock_guard pl(Pvp::m);
		Pvp::GiveItems();
	}
	std::lock_guard lock(m);
	if (hp == 0 && !g_travel.load()) { // once: g_active goes false right here
		std::printf("[cadena] has caido: fin del bot aleatorio con %d victorias (mejor %d); vuelta al Nexo\n", g_n, g_best);
		std::fflush(stdout);
		g_end_n = g_n, g_end_at = std::chrono::steady_clock::now(), g_end_pending = true;
		g_active = false, g_next = false, g_confirm = false, PvpBots::g_run = false, Loader::DemonsSoulsInmortal::SetBotScale(0, 1.0f); // (pvp-bots14) edits and damage hook off
		g_n = 0, PvpBots::g_level = 0, PvpBots::g_target = -1;
		return;
	}
	if (g_broken_q.load() && !g_travel.load() && !g_next) { // (pvp-bots13)
		g_broken_q   = false;
		const int bt = PvpBots::g_target.load();
		std::string why;
		{
			std::lock_guard dl(g_dead_m);
			why = g_broken_why;
		}
		if (bt >= 0 && bt < PvpBots::kSpecCount && g_route_i >= 0 && g_route_i < static_cast<int>(g_route.size()) && g_route[static_cast<size_t>(g_route_i)] == bt) {
			g_broken_sites.push_back(bt);
			g_route.erase(g_route.begin() + g_route_i);
			std::printf("[cadena] sitio roto %s (%s): fuera para esta sesion; quedan %zu mundos; otro mundo sin penalizar\n", PvpBots::kSpecs[bt].world, why.c_str(), g_route.size());
			std::fflush(stdout);
			if (g_route.empty()) {
				std::printf("[cadena] sin mundos validos: vuelta al Nexo (victorias %d se conservan)\n", g_n);
				std::fflush(stdout);
				g_active = false, g_next = false, PvpBots::g_run = false, Loader::DemonsSoulsInmortal::SetBotScale(0, 1.0f); // (pvp-bots14) edits and damage hook off
				std::thread(LeaveToNexus).detach();
				return;
			}
			g_route_i = (g_route_i + static_cast<int>(g_route.size()) - 1) % static_cast<int>(g_route.size()); // the step below goes to the one that followed
			g_next = true, g_next_at = std::chrono::steady_clock::now();
		}
	}
	if (g_next && std::chrono::steady_clock::now() >= g_next_at && !g_travel.load()) {
		g_next = false;
		if (!g_route.empty()) {
			g_route_i = (g_route_i + 1) % static_cast<int>(g_route.size());
			if (g_route_i == 0 && g_route.size() > 2) { // a new random round, not starting where the last one ended
				const int last = g_route.back();
				const uint64_t seed = PvpBots::Reseed(); // (pvp-bots16)
				auto&          rng  = PvpBots::Rng();
				for (int t = 0; t < 200; t++) {
					std::shuffle(g_route.begin(), g_route.end(), rng);
					if (g_route.front() != last && std::strcmp(PvpBots::kSpecs[g_route.front()].map, PvpBots::kSpecs[last].map) != 0 && !SameMapNext(g_route)) break;
				}
				std::printf("[pvp-bot] nueva ronda, semilla %016llx, orden de escenarios:", static_cast<unsigned long long>(seed));
				for (int r: g_route) std::printf(" %s", PvpBots::kSpecs[r].world);
				std::printf("\n");
			}
			std::thread(Travel, g_route[static_cast<size_t>(g_route_i)]).detach();
		}
	}
}

void Answer(bool yes) { // (m held)
	g_confirm = false;
	if (!yes) return;
	std::printf("[cadena] abandonada (confirmado) con %d victorias\n", g_n);
	g_active = false, g_next = false, PvpBots::g_run = false, Loader::DemonsSoulsInmortal::SetBotScale(0, 1.0f); // (pvp-bots14) edits and damage hook off
	std::thread(LeaveToNexus).detach();
}
bool OnEvent(const SDL_Event& e) {
	if (!g_active.load()) return false;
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
	if (e.type == SDL_KEYDOWN && e.key.repeat == 0 && e.key.keysym.sym == SDLK_F6) {
		g_confirm = true, g_confirm_yes = 0, g_confirm_at = std::chrono::steady_clock::now();
		return true;
	}
	return false;
}
bool Visible() { return g_active.load() || g_travel.load() || g_fog > 0.001f || (g_end_n >= 0 && std::chrono::steady_clock::now() - g_end_at < std::chrono::seconds(9)); }

void Draw(float width, float height) {
	std::lock_guard lock(m);
	const auto  now  = std::chrono::steady_clock::now();
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	const float tm   = static_cast<float>(Anim::Now());
	auto*       dl   = ImGui::GetForegroundDrawList();
	ImFont*     f    = SoulsUi::Text();
	{ // the fog of the travel
		const float want = g_travel.load() ? 1.0f : 0.0f;
		g_fog            = want > g_fog ? std::min(1.0f, g_fog + ImGui::GetIO().DeltaTime / 1.2f) : std::max(0.0f, g_fog - ImGui::GetIO().DeltaTime / 1.6f);
		if (g_fog > 0.001f) {
			static float open = 0.0f;
			open              = want < 0.5f ? std::min(1.0f, open + ImGui::GetIO().DeltaTime / 1.6f) : 0.0f;
			DsNiebla::Wall(dl, width, height, unit, g_fog, open, tm);
			const std::string head = SoulsUi::Caps(g_fog_text), title = SoulsUi::Caps(I18n::T("Bot aleatorio"));
			DsNiebla::Title(dl, SoulsUi::TitleFor(head), SoulsUi::TitleFor(title), width, std::round(height * 0.45f), unit, g_fog * (1.0f - open), tm,
			                std::chrono::duration<float>(now - g_fog_at).count(), head, title, SoulsUi::Script(head) == 0);
		}
	}
	if (g_end_n >= 0) { // (pvp-bots10) the result card after the player's death: 9 s, fading
		const float since = std::chrono::duration<float>(now - g_end_at).count();
		if (since < 9.0f) {
			const float  a  = SoulsUi::Smooth(0.0f, 0.6f, since) * (1.0f - SoulsUi::Smooth(7.5f, 9.0f, since));
			const float  cw = std::round(560 * unit), ch = std::round(170 * unit);
			const ImVec2 c0 {std::round(width * 0.5f - cw * 0.5f), std::round(height * 0.18f)}, c1 {c0.x + cw, c0.y + ch};
			SoulsUi::Panel(dl, c0, c1, unit, a, tm, since);
			const std::string q  = SoulsUi::Caps(I18n::T("Fin del bot aleatorio"));
			ImFont*           qf = SoulsUi::TitleFor(q);
			const float       qs = std::round(26 * unit), qtr = std::round(qs * 0.08f);
			const float       qw = SoulsUi::Heading(nullptr, qf, qs, {0, 0}, q, 1, qtr);
			SoulsUi::Heading(dl, qf, qs, {std::round(c0.x + (cw - qw) * 0.5f), c0.y + 28 * unit}, q, a, qtr);
			const std::string l1 = std::string(I18n::T("Victorias: ")) + std::to_string(g_end_n) + "   " + I18n::T("mejor: ") + std::to_string(g_best);
			const std::string l2 = I18n::T("Volviendo al Nexo");
			for (int k = 0; k < 2; k++) {
				const std::string& t  = k == 0 ? l1 : l2;
				const float        fs = std::round((k == 0 ? 22 : 16) * unit);
				const ImVec2       tz = f->CalcTextSizeA(fs, FLT_MAX, 0, t.c_str());
				SoulsUi::Ink(dl, f, fs, {std::round(c0.x + (cw - tz.x) * 0.5f), c0.y + (k == 0 ? 82 : 120) * unit},
				             k == 0 ? DsStyle::C(SoulsUi::kGoldLight, a) : DsStyle::C(DsStyle::kBoneDim, a), t);
			}
		}
	}
	if (!g_active.load()) return;
	// the counter, (hud-br) bottom-right, semi-transparent, sized from its text
	const float ia = SoulsUi::kHudInk, pad = std::round(12 * unit);
	const std::string hd = SoulsUi::Caps(I18n::T("Bot aleatorio"));
	const std::string vt = std::string(I18n::T("Victorias: ")) + std::to_string(g_n) + "   " + I18n::T("mejor: ") + std::to_string(g_best);
	const Item        nx = ItemFor(g_n + 1);
	const std::string nt = std::string(I18n::T("Siguiente: ")) + std::to_string(Souls(g_n + 1)) + " " + I18n::T("almas") + " + " + I18n::T(nx.text);
	const float hw = SoulsUi::Heading(nullptr, SoulsUi::TitleFor(hd), std::round(15 * unit), {0, 0}, hd, 1, std::round(15 * unit * 0.1f));
	const float vw = f->CalcTextSizeA(std::round(17 * unit), FLT_MAX, 0, vt.c_str()).x;
	const float nw = SoulsUi::TextFor(nt)->CalcTextSizeA(std::round(14 * unit), FLT_MAX, 0, nt.c_str()).x;
	const float  w = std::round(pad * 2 + std::min(std::max({hw, vw, nw}), 420 * unit)), h = std::round(pad * 2 + 15 * unit + 6 * unit + 17 * unit * 1.3f + 14 * unit * 1.2f);
	const ImVec2 p0 = SoulsUi::CornerSlot(width, height, w, h, unit), p1 {p0.x + w, p0.y + h};
	SoulsUi::Panel(dl, p0, p1, unit * 0.7f, SoulsUi::kHudPanel, tm);
	SoulsUi::Heading(dl, SoulsUi::TitleFor(hd), std::round(15 * unit), {p0.x + pad, p0.y + pad}, hd, ia, std::round(15 * unit * 0.1f));
	const float glow = std::exp(-std::chrono::duration<float>(now - g_win_at).count() * 1.2f);
	Pvp::Glow(dl, f, std::round(17 * unit), {p0.x + pad, std::round(p0.y + pad + 21 * unit)}, vt, g_win_at.time_since_epoch().count() ? glow : 0.0f, ia);
	SoulsUi::Ink(dl, SoulsUi::TextFor(nt), std::round(14 * unit), {p0.x + pad, std::round(p0.y + pad + 21 * unit + 17 * unit * 1.3f)}, DsStyle::C(DsStyle::kBoneDim, ia), nt, w - 2 * pad);
	// the confirmation
	if (g_confirm) {
		const float since = std::chrono::duration<float>(now - g_confirm_at).count();
		const float a     = SoulsUi::Smooth(0.0f, 0.25f, since);
		DsStyle::Vignette(dl, {0, 0}, {width, height}, a * 0.45f);
		const float  cw = std::round(640 * unit), ch = std::round(190 * unit);
		const ImVec2 c0 {std::round(width * 0.5f - cw * 0.5f), std::round(height * 0.42f - ch * 0.5f)}, c1 {c0.x + cw, c0.y + ch};
		SoulsUi::Panel(dl, c0, c1, unit, a, tm, since);
		const std::string q  = SoulsUi::Caps(I18n::T("¿Abandonar el bot aleatorio?"));
		ImFont*           qf = SoulsUi::TitleFor(q);
		const float       qs = std::round(26 * unit), qtr = std::round(qs * 0.08f);
		const float       qw = SoulsUi::Heading(nullptr, qf, qs, {0, 0}, q, 1, qtr);
		SoulsUi::Heading(dl, qf, qs, {std::round(c0.x + (cw - qw) * 0.5f), c0.y + 32 * unit}, q, a, qtr);
		const char* opt[2] = {I18n::T("Sí"), I18n::T("No")};
		for (int k = 0; k < 2; k++) {
			const bool   sel = (k == 0) == (g_confirm_yes == 1);
			const float  bw = std::round(150 * unit), bh = std::round(44 * unit);
			const float  bx = std::round(width * 0.5f + (k == 0 ? -bw - 20 * unit : 20 * unit));
			const ImVec2 b0 {bx, c1.y - bh - 26 * unit}, b1 {bx + bw, c1.y - 26 * unit};
			DsStyle::CandlePlate(dl, b0, b1, sel ? 1.0f : 0.0f, sel ? 1.0f : 0.15f, a, tm, unit);
			const ImVec2 oz = f->CalcTextSizeA(std::round(22 * unit), FLT_MAX, 0, opt[k]);
			SoulsUi::Ink(dl, f, std::round(22 * unit), {std::round(b0.x + (bw - oz.x) * 0.5f), std::round(b0.y + (bh - oz.y) * 0.5f)},
			             sel ? DsStyle::C(SoulsUi::kGoldLight, a) : DsStyle::C(DsStyle::kBone, a * 0.75f), opt[k]);
		}
	}
}
} // namespace Cadena
