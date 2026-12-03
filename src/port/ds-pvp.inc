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
std::vector<std::pair<int, int>>      g_items_owed;         // prize items not given yet (id, quantity)
bool                                  g_item_busy = false;
std::chrono::steady_clock::time_point g_item_retry {};
constexpr float                       kResLen = 11.0f;      // the final screen, seconds

// The zones the host can reach, as the server's mask (bit i = ds-online-core.inc kZonasPvp[i]).
int ZoneMask() {
	std::vector<uint8_t> f;
	const bool           phalanx = BossRush::ReadFlags(&f) && BossRush::Bit(f, BossRush::kBosses[0].flag) == 1;
	return phalanx ? 31 : 1;
}

// The list's rows in the "Sala PVP" tab (Invocar::g_m held by the caller; m taken here).
size_t RowCount() {
	std::lock_guard lock(m);
	return 1 + (g_st.mine ? 0 : g_st.rooms.size());
}
std::string RowText(size_t i) {
	std::lock_guard lock(m);
	if (i == 0) {
		if (!g_st.known) return I18n::T("Sala PVP: el servidor no la tiene todavía (actualízalo)");
		if (!g_st.mine) return I18n::T("Crear una sala PVP (escenario al azar)");
		if (g_st.i_host) {
			if (!g_st.open) return std::string(I18n::T("Viajando al escenario: ")) + g_st.zone + "...";
			return std::string(I18n::T("Cerrar mi sala")) + " · " + g_st.zone + " · " + std::to_string(g_st.total) + "/" + std::to_string(g_st.max);
		}
		return std::string(I18n::T("Estás en la sala de ")) + g_st.host + " · " + g_st.zone;
	}
	if (i - 1 >= g_st.rooms.size()) return "";
	const auto& r = g_st.rooms[i - 1];
	return std::string(I18n::T("Sala de ")) + r.host + " · " + r.zone + " · " + std::to_string(r.players) + "/" + std::to_string(r.max) + " · " +
	       I18n::T(r.running ? "en curso" : "abierta");
}
bool RowFull(size_t i) {
	std::lock_guard lock(m);
	return i >= 1 && i - 1 < g_st.rooms.size() && g_st.rooms[i - 1].players >= g_st.rooms[i - 1].max;
}
// Enter on a row (Invocar::g_m held: Invocar::Queue).
void Choose(size_t i) {
	PS st;
	{
		std::lock_guard lock(m);
		st = g_st;
	}
	if (!st.known) return;
	if (i == 0) {
		if (!st.mine) {
			if (Invocar::g_net_state.load() != 0) {
				Invocar::g_error = I18n::T("Para crear una sala PVP no puedes estar en una sesión (vuelve a tu mundo o despide a los invitados)");
				return;
			}
			const int mask = ZoneMask();
			Invocar::Queue("pvp_crear", std::to_string(mask), false);
			std::printf("[pvp] crear sala (zonas posibles: mascara %d)\n", mask);
		} else if (st.i_host) {
			Invocar::Queue("pvp_cerrar", "", false);
			std::printf("[pvp] cerrar mi sala\n");
		}
	} else if (i - 1 < st.rooms.size() && !st.mine) {
		if (Invocar::g_net_state.load() != 0) {
			Invocar::g_error = I18n::T("Para entrar en una sala PVP no puedes estar en una sesión");
			return;
		}
		Invocar::Queue("pvp_entrar", st.rooms[i - 1].host, false);
		Invocar::g_panel = false;
		std::printf("[pvp] pedir entrar en la sala de %s\n", st.rooms[i - 1].host.c_str());
	}
	std::fflush(stdout);
}

// Host: the travel to the scenario, then the sala opens (or closes if the travel failed). Own thread.
void Travel(int area, int sect, int spawn, std::string zone) {
	using namespace std::chrono_literals;
	std::printf("[pvp] viaje al escenario %s: WarpNextStage(%d,%d,0,0,%d) del juego\n", zone.c_str(), area, sect, spawn);
	std::fflush(stdout);
	bool ok = Inv::Ready() && BossRush::GameWarp(area, sect, spawn) && BossRush::WaitLoad();
	if (ok) std::this_thread::sleep_for(3s); // standing there (as Boss Rush after a load)
	ok = ok && (BossRush::MapUid() >> 24u) == static_cast<uint32_t>(area);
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
void GiveItems() {
	const auto now = std::chrono::steady_clock::now();
	if (g_items_owed.empty() || g_item_busy || now < g_item_retry || !Inv::Ready()) return;
	const auto [id, qty] = g_items_owed.front();
	g_item_busy          = Inv::Post([id = id, qty = qty] {
        const bool ok = Inv::GiveNow(Inv::Kind::Goods, id, qty);
        std::printf("[pvp] premio: objeto %d x%d %s\n", id, qty, ok ? "dado" : "rechazado por el juego, se reintenta");
        std::fflush(stdout);
        std::lock_guard lock(m);
        g_item_busy = false;
        if (ok && !g_items_owed.empty()) g_items_owed.erase(g_items_owed.begin());
        else if (!ok) g_item_retry = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    });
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
	if (!had && st.mine) std::printf("[pvp] en la sala de %s (%s)%s\n", st.host.c_str(), st.zone.c_str(), st.i_host ? ", soy el anfitrion" : "");
	if (st.mine && st.kills > g_last_kills) {
		g_kill_at = g_st_at;
		std::printf("[pvp] baja: llevas %d (premio x%d)\n", st.kills, st.qty);
	}
	g_last_kills = st.mine ? st.kills : 0;
	// host: the travel to the scenario (once per sala), the reds to bring
	if (st.mine && st.i_host && !st.open && !g_traveling && g_travel_for != st.zone + "|" + st.host) {
		g_travel_for = st.zone + "|" + st.host;
		g_traveling  = true;
		std::thread(Travel, st.area, st.sect, st.spawn, st.zone).detach();
	}
	if (!st.mine) g_travel_for.clear();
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
				if (r.item_id > 0 && r.qty > 0) g_items_owed.push_back({r.item_id, r.qty});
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
	return (g_st.mine && (g_st.running || g_st.i_host)) || !g_results.empty() || g_hud_on;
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
		const float w = std::round(560 * unit), h = std::round(150 * unit);
		const ImVec2 p0 {std::round(width * 0.5f - w * 0.5f), std::round(24 * unit - drop)}, p1 {p0.x + w, p0.y + h};
		SoulsUi::Panel(dl, p0, p1, unit, a * 0.95f, tm, since);
		const float pad = 18 * unit;
		const std::string head = SoulsUi::Caps(I18n::T("Sala PVP")) + "  ·  " + g_st.zone;
		SoulsUi::Heading(dl, SoulsUi::TitleFor(head), std::round(18 * unit), {p0.x + pad, p0.y + pad}, head, a, std::round(18 * unit * 0.10f));
		// the time: big, centre right; pulsing red under 10 s
		char tt[16];
		std::snprintf(tt, sizeof(tt), "%d:%02d", left / 60, left % 60);
		const bool  hurry = g_st.running && left <= 10;
		const float pulse = hurry ? 0.5f + 0.5f * std::sin(tm * 6.2832f) : 0.0f;
		const float ts    = std::round(46 * unit * (1.0f + 0.08f * pulse));
		ImFont*     df    = SoulsUi::Display();
		const ImVec2 tsz  = df->CalcTextSizeA(ts, FLT_MAX, 0, tt);
		const ImVec2 tat {std::round(p1.x - pad - tsz.x), std::round(p0.y + h * 0.5f - tsz.y * 0.5f + 6 * unit)};
		if (hurry) dl->AddCircleFilled({tat.x + tsz.x * 0.5f, tat.y + tsz.y * 0.5f}, tsz.x * 0.75f, DsStyle::C(SoulsUi::kBlood, a * 0.18f * pulse), 32);
		SoulsUi::Ink(dl, df, ts, tat, hurry ? DsStyle::C(SoulsUi::kBloodHi, a) : DsStyle::C(DsStyle::kBone, a), g_st.running ? std::string(tt) : std::string("--:--"));
		const float bs = std::round(19 * unit);
		float       y  = p0.y + pad + 30 * unit;
		const std::string l1 = g_st.running ? std::string(I18n::T("Jugadores en pie: ")) + std::to_string(g_st.alive) + "/" + std::to_string(g_st.max)
		                                    : std::string(I18n::T("Esperando jugadores: ")) + std::to_string(g_st.total) + "/" + std::to_string(g_st.max);
		SoulsUi::Ink(dl, f, bs, {p0.x + pad, y}, DsStyle::C(DsStyle::kBone, a * 0.9f), l1);
		y += bs * 1.35f;
		SoulsUi::Ink(dl, f, bs, {p0.x + pad, y}, DsStyle::C(DsStyle::kBone, a * 0.9f), std::string(I18n::T("Tus bajas: ")) + std::to_string(g_st.kills));
		y += bs * 1.35f;
		const float glow = std::exp(-std::chrono::duration<float>(now - g_kill_at).count() * 1.2f);
		const std::string prize = std::string(I18n::T("Premio: 200 almas + ")) + std::to_string(g_st.qty) + " x " + I18n::T(g_st.item.c_str());
		Glow(dl, f, bs, {p0.x + pad, y}, prize, g_kill_at.time_since_epoch().count() != 0 ? glow : 0.0f, a);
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
	const float row = std::round(40 * unit), pw = std::round(820 * unit);
	const float ph  = std::round(110 * unit + row * static_cast<float>(r.ranking.size()));
	const float pa  = a * SoulsUi::Smooth(1.0f, 1.8f, t);
	const ImVec2 p0 {cx - pw * 0.5f, std::round(cy + 110 * unit + (1.0f - SoulsUi::Ease((t - 1.0f) / 0.8f)) * 24 * unit)}, p1 {p0.x + pw, p0.y + ph};
	SoulsUi::Panel(dl, p0, p1, unit, pa, tm, t - 1.0f);
	const float pad = 24 * unit, bs = std::round(20 * unit);
	const std::string sub = r.res_zone + "  ·  " + I18n::T(r.res_why.c_str());
	SoulsUi::Ink(dl, SoulsUi::TextFor(sub), bs * 0.85f, {p0.x + pad, p0.y + pad}, DsStyle::C(DsStyle::kBoneDim, pa), sub);
	float y = p0.y + pad + 34 * unit;
	SoulsUi::Ink(dl, f, bs * 0.8f, {p0.x + pad, y}, DsStyle::C(DsStyle::kGold, pa * 0.9f), I18n::T("Puesto    Jugador"));
	SoulsUi::Ink(dl, f, bs * 0.8f, {p0.x + pad + 360 * unit, y}, DsStyle::C(DsStyle::kGold, pa * 0.9f), I18n::T("Bajas"));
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
		SoulsUi::Ink(dl, f, bs, {p0.x + pad + 370 * unit, y}, col, std::to_string(e.kills));
		const std::string pz = e.winner ? std::to_string(e.souls) + " " + I18n::T("almas") + " + " + std::to_string(e.qty) + " x " + I18n::T(e.item.c_str()) : std::string("—");
		SoulsUi::Ink(dl, SoulsUi::TextFor(pz), bs * 0.9f, {p0.x + pad + 450 * unit, y + bs * 0.05f}, col, pz);
		y += row;
	}
}
} // namespace Pvp
