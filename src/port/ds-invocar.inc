// (invocar1) KYTY_INVOCAR=1 (off by default): F3 in the game opens the list of the players who are in the game right now
// (same server as the chat: only account names, never an IP); Enter invites the chosen one. The other player gets a
// notice "<name> te pide ayuda en su mundo. ¿Aceptas?  Sí / No" that stays until answered. The answer comes back to the
// inviter as a notice. Phase 1 (this file): the lobby and the invitation, nothing in the game changes yet. Phase 2 (to
// do, Ghidra): on "Sí" the guest's game joins the host's game session through the game's own invite path (BP_Invite
// @0x13b8000 -> RESERVED member, FetchSessionInvitesJob @0x13a7b20), with its fog loading screen.
// Included by ds-menu.cpp after ChatUi (uses its Toast, the account in g_saved and the overlay's fonts).
// Keys: F3 list (only when the game's own menu is not open: then F3 is the native menu panel's), Up/Down choose, Enter
// invite, Supr cancel your invitation, Esc/F3 close. Notice: Left/Right + Enter, or S / N (pad: D-pad + A).
namespace Invocar {
namespace On = Port::Online;

std::mutex                     g_m;
std::vector<std::string>       g_online;          // in the game now (others)
std::deque<On::Invitation>     g_inbox;           // invitations waiting for my answer (the first one is shown)
std::string                    g_sent_id, g_sent_to; // my invitation waiting for an answer
std::deque<std::array<std::string, 3>> g_ops;     // op, to/id, "1"/"0"
std::string                    g_error;
std::atomic<bool>              g_panel {false}, g_started {false}, g_have_list {false};
int                            g_sel = 0, g_choice = 0; // the list's row; the notice's button (0 Sí, 1 No)

bool Enabled() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_INVOCAR");
		return v != nullptr && v[0] == '1';
	}();
	return on && g_saved.multiplayer && !g_saved.online_name.empty() && !g_saved.online_password.empty();
}
bool Prompting() {
	std::lock_guard lock(g_m);
	return !g_inbox.empty();
}
bool Visible() { return Enabled() && (g_panel.load() || Prompting()); }

void Queue(const char* op, const std::string& arg, bool yes = false) { // (g_m held)
	g_ops.push_back({op, arg, yes ? "1" : "0"});
}

// The worker: one call every 2 s ("lista"), or at once for an invitation / an answer.
void Start() {
	if (!Enabled() || g_started.exchange(true)) return;
	const std::string name = g_saved.online_name, pass = g_saved.online_password;
	std::printf("[invocar] activo (KYTY_INVOCAR=1): F3 lista de jugadores en el juego, cuenta %s\n", name.c_str());
	std::fflush(stdout);
	std::thread([name, pass] {
		const std::string host = On::ServerHost() + ":" + std::to_string(On::kDefaultPort);
		size_t            last_count = static_cast<size_t>(-1);
		for (;;) {
			std::array<std::string, 3> op {"lista", "", "0"};
			{
				std::lock_guard lock(g_m);
				if (!g_ops.empty()) {
					op = g_ops.front();
					g_ops.pop_front();
				}
			}
			const bool        invite = op[0] == "invitar";
			On::InvokeState   st;
			std::string       err;
			const bool        ok = On::Invoke(host, name, pass, op[0], invite ? op[1] : std::string(), invite ? std::string() : op[1], op[2] == "1", &st, &err);
			bool              more = false;
			{
				std::lock_guard lock(g_m);
				if (!ok) {
					g_error = err;
					if (invite) g_sent_id.clear(), g_sent_to.clear();
					std::printf("[invocar] %s: %s\n", op[0].c_str(), err.c_str());
				} else {
					g_error.clear();
					g_online = st.online;
					g_have_list = true;
					if (invite) {
						g_sent_id = st.id;
						std::printf("[invocar] invitacion enviada a %s\n", op[1].c_str());
					}
					if (op[0] == "cancelar") g_sent_id.clear(), g_sent_to.clear();
					// the inbox: the server's list (an answered one is gone there too); keep the order of arrival
					std::deque<On::Invitation> next;
					for (const auto& i: st.invitations) {
						bool known = false;
						for (const auto& o: g_inbox) known = known || o.id == i.id;
						if (!known) {
							std::printf("[invocar] %s te pide ayuda (aviso en pantalla hasta que contestes)\n", i.from.c_str());
							std::lock_guard tl(ChatUi::g_cm);
							ChatUi::Chime(false);
						}
					}
					for (const auto& o: g_inbox)
						for (const auto& i: st.invitations)
							if (o.id == i.id) next.push_back(o);
					for (const auto& i: st.invitations) {
						bool have = false;
						for (const auto& o: next) have = have || o.id == i.id;
						if (!have) next.push_back(i);
					}
					g_inbox = std::move(next);
					for (const auto& a: st.answers) {
						std::printf("[invocar] %s %s tu invocacion\n", a.who.c_str(), a.yes ? "acepta" : "rechaza");
						std::lock_guard tl(ChatUi::g_cm);
						ChatUi::Toast(a.who, a.yes ? I18n::T("Ha aceptado tu invocación") : I18n::T("Ha rechazado tu invocación"), a.yes);
						if (a.id == g_sent_id) g_sent_id.clear(), g_sent_to.clear();
					}
					if (st.online.size() != last_count) {
						last_count = st.online.size();
						std::string names;
						for (const auto& n: st.online) names += (names.empty() ? "" : ", ") + n;
						std::printf("[invocar] en el juego ahora: %zu (%s)\n", st.online.size(), names.c_str());
					}
				}
				std::fflush(stdout);
				more = !g_ops.empty();
			}
			Bump();
			std::this_thread::sleep_for(std::chrono::milliseconds(more ? 100 : 2000));
		}
	}).detach();
}

void Answer(bool yes) { // (g_m held)
	if (g_inbox.empty()) return;
	const On::Invitation i = g_inbox.front();
	g_inbox.pop_front();
	g_choice = 0;
	Queue("responder", i.id, yes);
	std::printf("[invocar] respondes %s a %s\n", yes ? "SI" : "NO", i.from.c_str());
	std::fflush(stdout);
	std::lock_guard tl(ChatUi::g_cm);
	if (yes) ChatUi::Toast(i.from, I18n::T("Aceptado. Fase 1: la entrada en su mundo llega en la fase 2."), true);
}

// Window thread. true: the event is ours (it does not reach the game).
bool OnEvent(const SDL_Event& e) {
	if (!Enabled()) return false;
	std::lock_guard lock(g_m);
	const bool prompt = !g_inbox.empty();
	if (e.type == SDL_KEYDOWN) {
		const auto k = e.key.keysym.sym;
		if (prompt) { // the notice first: it stays until answered
			if (e.key.repeat != 0 && (k == SDLK_s || k == SDLK_y || k == SDLK_n || k == SDLK_RETURN)) return true;
			if (k == SDLK_s || k == SDLK_y) { Answer(true); Bump(); return true; }
			if (k == SDLK_n) { Answer(false); Bump(); return true; }
			if (k == SDLK_LEFT || k == SDLK_RIGHT) { g_choice ^= 1; Bump(); return true; }
			if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { Answer(g_choice == 0); Bump(); return true; }
		}
		if (k == SDLK_F3) {
			if (e.key.repeat == 0) {
				g_panel = !g_panel.load();
				g_sel   = 0;
				std::printf("[invocar] lista %s\n", g_panel.load() ? "abierta" : "cerrada");
				std::fflush(stdout);
			}
			Bump();
			return true;
		}
		if (!g_panel.load() || prompt) return false;
		const int n = static_cast<int>(g_online.size());
		switch (k) {
			case SDLK_UP: g_sel = n > 0 ? (g_sel + n - 1) % n : 0; break;
			case SDLK_DOWN: g_sel = n > 0 ? (g_sel + 1) % n : 0; break;
			case SDLK_RETURN:
			case SDLK_KP_ENTER:
				if (e.key.repeat == 0 && g_sent_id.empty() && g_sent_to.empty() && g_sel >= 0 && g_sel < n) {
					g_sent_to = g_online[static_cast<size_t>(g_sel)];
					Queue("invitar", g_sent_to);
				}
				break;
			case SDLK_DELETE:
				if (!g_sent_id.empty()) Queue("cancelar", g_sent_id);
				break;
			case SDLK_ESCAPE: g_panel = false; break;
			default: return false;
		}
		Bump();
		return true;
	}
	if (e.type == SDL_CONTROLLERBUTTONDOWN && prompt) {
		const auto b = e.cbutton.button;
		if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT || b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) { g_choice ^= 1; Bump(); return true; }
		if (b == SDL_CONTROLLER_BUTTON_A) { Answer(g_choice == 0); Bump(); return true; }
	}
	return false;
}

// A dark stone card with a gold edge (the chat notices' look), drawn on the foreground list: no ImGui input needed.
void Card(ImDrawList* dl, ImVec2 p0, ImVec2 p1, float unit) {
	const float r = 12 * unit;
	for (int k = 3; k >= 1; k--)
		dl->AddRectFilled({p0.x - k * 3 * unit, p0.y - k * 2 * unit}, {p1.x + k * 3 * unit, p1.y + k * 5 * unit}, IM_COL32(0, 0, 0, 40), r + k * 3 * unit);
	dl->AddRectFilledMultiColor(p0, p1, IM_COL32(30, 28, 34, 240), IM_COL32(22, 21, 26, 240), IM_COL32(14, 14, 18, 240), IM_COL32(20, 19, 24, 240));
	dl->AddRect(p0, p1, IM_COL32(222, 196, 140, 210), r, 0, std::max(1.0f, 1.6f * unit));
	dl->AddRect({p0.x + 4 * unit, p0.y + 4 * unit}, {p1.x - 4 * unit, p1.y - 4 * unit}, IM_COL32(222, 196, 140, 60), r * 0.7f, 0, 1.0f);
}

void Draw(float width, float height) {
	if (!Visible()) return;
	std::lock_guard lock(g_m);
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	ImFont*     f    = g_font_semi != nullptr ? g_font_semi : ImGui::GetFont();
	auto*       dl   = ImGui::GetForegroundDrawList();
	const ImU32 gold = IM_COL32(236, 206, 140, 255), ink = IM_COL32(232, 226, 214, 235), dim = IM_COL32(170, 164, 150, 220);
	const float ts = std::round(30 * unit), bs = std::round(23 * unit), pad = std::round(22 * unit);
	if (!g_inbox.empty()) { // the notice, centred: stays until answered
		const On::Invitation& i = g_inbox.front();
		const std::string     title = i.from + I18n::T(" te pide ayuda en su mundo.");
		const float           w = std::round(760 * unit), h = std::round(220 * unit);
		const ImVec2          p0 {std::round((width - w) * 0.5f), std::round(height * 0.30f)}, p1 {p0.x + w, p0.y + h};
		Card(dl, p0, p1, unit);
		dl->AddText(f, ts, {p0.x + pad, p0.y + pad}, gold, title.c_str(), nullptr, w - pad * 2);
		dl->AddText(f, bs, {p0.x + pad, p0.y + pad + ts + 10 * unit}, ink, I18n::T("¿Aceptas?"));
		const float bw = std::round(220 * unit), bh = std::round(56 * unit), by = p1.y - pad - bh;
		for (int k = 0; k < 2; k++) {
			const ImVec2 b0 {p0.x + w * 0.5f + (k == 0 ? -bw - 20 * unit : 20 * unit), by}, b1 {b0.x + bw, by + bh};
			const bool   hot = g_choice == k;
			dl->AddRectFilled(b0, b1, hot ? IM_COL32(120, 98, 58, 235) : IM_COL32(40, 37, 44, 235), 8 * unit);
			dl->AddRect(b0, b1, hot ? gold : IM_COL32(222, 196, 140, 110), 8 * unit, 0, std::max(1.0f, 1.4f * unit));
			const char*  t  = k == 0 ? I18n::T("Sí (S)") : I18n::T("No (N)");
			const ImVec2 sz = f->CalcTextSizeA(bs, FLT_MAX, 0, t);
			dl->AddText(f, bs, {b0.x + (bw - sz.x) * 0.5f, b0.y + (bh - sz.y) * 0.5f}, hot ? gold : ink, t);
		}
		Bump();
		return;
	}
	// the list, top left
	const float w = std::round(520 * unit), row = std::round(40 * unit);
	const size_t n = g_online.size();
	const float  h = pad * 2 + ts + 14 * unit + std::max<size_t>(n, 1) * row + 14 * unit + bs * 2.4f;
	const ImVec2 p0 {std::round(40 * unit), std::round(96 * unit)}, p1 {p0.x + w, p0.y + h};
	Card(dl, p0, p1, unit);
	float y = p0.y + pad;
	dl->AddText(f, ts, {p0.x + pad, y}, gold, I18n::T("Invocar a un jugador"));
	y += ts + 14 * unit;
	if (!g_have_list) {
		dl->AddText(f, bs, {p0.x + pad, y}, dim, I18n::T("Conectando con el servidor..."));
		y += row;
	} else if (n == 0) {
		dl->AddText(f, bs, {p0.x + pad, y}, dim, I18n::T("No hay nadie más en el juego ahora."));
		y += row;
	}
	for (size_t k = 0; k < n; k++) {
		const bool sel = static_cast<int>(k) == g_sel;
		if (sel) dl->AddRectFilled({p0.x + pad * 0.5f, y - 4 * unit}, {p1.x - pad * 0.5f, y + row - 6 * unit}, IM_COL32(120, 98, 58, 150), 6 * unit);
		dl->AddCircleFilled({p0.x + pad + 8 * unit, y + bs * 0.55f}, 6 * unit, IM_COL32(120, 230, 140, 255));
		std::string line = g_online[k];
		if (line == g_sent_to) line += I18n::T("  (esperando respuesta...)");
		dl->AddText(f, bs, {p0.x + pad + 26 * unit, y}, sel ? gold : ink, line.c_str());
		y += row;
	}
	y += 14 * unit;
	const std::string help = !g_error.empty() ? g_error
	                       : !g_sent_to.empty() ? std::string(I18n::T("Supr: retirar la invitación  -  Esc / F3: cerrar"))
	                                            : std::string(I18n::T("Arriba / Abajo: elegir  -  Intro: invocar  -  Esc / F3: cerrar"));
	dl->AddText(f, bs * 0.9f, {p0.x + pad, y}, g_error.empty() ? dim : IM_COL32(240, 150, 120, 255), help.c_str(), nullptr, w - pad * 2);
	Bump();
}

} // namespace Invocar
