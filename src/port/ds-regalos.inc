// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (regalo1) Online rewards (only with KYTY_INVOCAR=1 online; never with cheats, and they never count as a cheat):
//  - the round's cup: each winner (a tie: each of them) gets 200 souls;
//  - the gifts for the online points: each multiple of 50 the account's total crosses (50, 100, 150...) gives one random
//    item the player does not have, from the tier of its total (ds-regalos-tabla.inc: the table, from the game's data).
//    Unique items (weapons, armour, shields, rings, catalysts / talismans, spells, miracles) come once: only if they are
//    neither in the inventory nor in the storage box, and never again after (the server keeps them per account, so
//    selling or dropping one does not bring it back). Consumables (grasses, cures, arrows, stones) may come again. No
//    unique left in the tier: an item of the tier below that the player does not have; none at all: a consumable.
// The server counts what is owed (regalos.json, /kyty/invocar "regalos"); this side picks the item ON THE GAME THREAD (it
// reads the inventory / storage / spells there), gives it through the game's own AddItem / LearnMagic
// (DemonsSoulsInventory::GiveNow) and only then tells the server (op "regalo"), which marks those 50 points as rewarded.
// Included by ds-menu.cpp before ds-invocar.inc (its worker feeds this); logs [regalo] and [ronda].
#include "port/ds-regalos-tabla.inc"

namespace Regalo {
namespace Inv = Loader::DemonsSoulsInventory;

std::mutex            g_m;
int                   g_owed = 0;          // gifts the server still owes
std::set<std::string> g_given;             // unique keys already given (server)
long long             g_points = -1;       // my online points (the tier)
bool                  g_busy = false;      // a pick runs on the game thread, or its "regalo" is not confirmed yet
std::string           g_send;              // the key to send ("W20200|1"), empty: none
bool                  g_sending = false;   // the worker took g_send
int                   g_souls_owed = 0;    // cup souls not given yet (the game was not ready)
bool                  g_souls_busy = false;
std::chrono::steady_clock::time_point g_retry {};
// (regalo2) One gift per threshold: the server's "hasta" (points already rewarded; -1 old server) and the "hasta" a gift
// of this session was given for. While the server still says that same "hasta" (its confirmation not counted yet), no
// second gift: the same confirmation is sent again instead.
long long             g_upto = -1;
long long             g_given_upto = -1;

// The notice of a gift / of the cup souls (drawn by Draw).
struct Notice {
	std::string                           text;
	char                                  kind = 'G';
	std::chrono::steady_clock::time_point at {};
};
std::deque<Notice> g_notices;

// (souls-ui) No sound for the rewards (the cup's fanfare, the lost round's notes and the gift's jingle are gone: the
// user's request; only the summon countdown's bells remain, SoulsUi::Bell).

Inv::Kind KindOf(char k) {
	switch (k) {
		case 'W': return Inv::Kind::Weapon;
		case 'A': return Inv::Kind::Armor;
		case 'R': return Inv::Kind::Ring;
		case 'M': return Inv::Kind::Magic;
		default: return Inv::Kind::Goods;
	}
}
std::string Key(const GiftItem& g) { return std::string(1, g.kind) + std::to_string(g.id); }
int         TierOf(long long pts) { return pts >= 4000 ? 4 : pts >= 3000 ? 3 : pts >= 2000 ? 2 : pts >= 1000 ? 1 : 0; } // Nivel::Medal's

// Game thread (an Inv::Post job). given: the server's unique keys.
void Pick(int tier, std::set<std::string> given, long long upto) {
	static std::mt19937 rng {std::random_device {}()};
	const GiftItem*     pick = nullptr;
	for (int t = tier; t >= 0 && pick == nullptr; t--) { // the tier, else the ones below: an item not held (unique: never given)
		std::vector<const GiftItem*> c;
		for (const auto& g: kGifts) {
			if (g.tier != t) continue;
			if (g.unique && given.count(Key(g)) != 0) continue;
			const int held = Inv::HeldNow(KindOf(g.kind), g.id, g.unique);
			if (held < 0) { // no player data (title screen, loading): later
				std::lock_guard lock(g_m);
				g_busy  = false;
				g_retry = std::chrono::steady_clock::now() + std::chrono::seconds(10);
				return;
			}
			if (held == 0) c.push_back(&g);
		}
		if (!c.empty()) pick = c[std::uniform_int_distribution<size_t>(0, c.size() - 1)(rng)];
		if (pick == nullptr && t == tier) std::printf("[regalo] nivel %d: no queda nada que no tengas, se mira el nivel inferior\n", t);
	}
	if (pick == nullptr) { // everything held: a consumable of the tier or below, even one already held
		std::vector<const GiftItem*> c;
		for (const auto& g: kGifts)
			if (!g.unique && g.tier <= tier) c.push_back(&g);
		if (!c.empty()) pick = c[std::uniform_int_distribution<size_t>(0, c.size() - 1)(rng)];
	}
	if (pick == nullptr || !Inv::GiveNow(KindOf(pick->kind), pick->id, pick->quantity)) {
		std::printf("[regalo] %s no entro en el inventario: se reintenta en 60 s\n", pick ? Key(*pick).c_str() : "(nada)");
		std::fflush(stdout);
		std::lock_guard lock(g_m);
		g_busy  = false;
		g_retry = std::chrono::steady_clock::now() + std::chrono::seconds(60);
		return;
	}
	std::string name;
	if (!Inv::NameNow(KindOf(pick->kind), pick->id, &name)) name = pick->en;
	if (pick->quantity > 1) name += " x" + std::to_string(pick->quantity);
	std::printf("[regalo] DADO nivel %d: %s (%s%s) por los %lld puntos\n", tier, Key(*pick).c_str(), pick->en, pick->unique ? ", unico" : "", upto >= 0 ? upto + 50 : -1LL);
	std::fflush(stdout);
	std::lock_guard lock(g_m);
	g_send       = Key(*pick) + (pick->unique ? "|1" : "|0");
	g_given_upto = upto; // (regalo2) this threshold is given: never a second gift for it
	g_sending = false;
	if (pick->unique) g_given.insert(Key(*pick)); // (until the server's list says it too)
	g_notices.push_back({std::string(I18n::T("Regalo por tus puntos: ")) + name, pick->kind, std::chrono::steady_clock::now()});
}

void TryNow() { // (g_m held) start what is owed, if the game can take it
	const auto now = std::chrono::steady_clock::now();
	if (now < g_retry || !Inv::Ready()) return;
	if (Port::CheatsUsed()) { // never with cheats (online cannot be on then; belt and braces)
		static bool said = false;
		if (!said) std::printf("[regalo] trucos usados en esta sesion: sin regalos ni almas\n"), said = true;
		return;
	}
	if (g_souls_owed > 0 && !g_souls_busy) {
		const int n  = g_souls_owed;
		g_souls_busy = Inv::Post([n] {
			int        before = 0, after = 0;
			const bool ok     = Inv::AddSoulsNow(n, &before, &after);
			std::printf("[ronda] almas: %s+%d (%d -> %d)\n", ok ? "" : "sin datos del jugador, se reintenta: ", n, before, after);
			std::fflush(stdout);
			std::lock_guard lock(g_m);
			g_souls_busy = false;
			if (ok) g_souls_owed -= n;
			else g_retry = std::chrono::steady_clock::now() + std::chrono::seconds(10);
		});
	}
	if (g_owed > 0 && !g_busy && g_send.empty() && g_points >= 0 && g_upto >= 0 && g_upto == g_given_upto) {
		static long long said = -1;
		if (said != g_upto) std::printf("[regalo] IGNORADO: el regalo de los %lld puntos ya se dio en esta sesion (no se repite)\n", g_upto + 50), said = g_upto;
		return;
	}
	if (g_owed > 0 && !g_busy && g_send.empty() && g_points >= 0) {
		const int  tier  = TierOf(g_points);
		const auto given = g_given;
		const long long upto = g_upto;
		g_busy           = Inv::Post([tier, given, upto] { Pick(tier, given, upto); });
		if (g_busy) std::printf("[regalo] %d pendiente(s) por puntos (%lld): eligiendo del nivel %d\n", g_owed, g_points, tier);
	}
}

// The Invocar worker, after each answer of the server (op: the one sent).
void OnState(const Port::Online::InvokeState& st, const std::string& op) {
	std::lock_guard lock(g_m);
	if (op == "regalo") { // confirmed: the next one may go
		if (st.gift_answer == "repetido") std::printf("[regalo] el servidor lo IGNORO: repetido o sin regalo pendiente (no cuenta dos veces)\n");
		else std::printf("[regalo] confirmado por el servidor%s (dados hasta %lld puntos)\n", st.gift_answer.empty() ? " (servidor antiguo)" : "", st.gifts_upto);
		std::fflush(stdout);
		g_send.clear();
		g_sending = false;
		g_busy    = false;
	}
	if (st.gifts_owed >= 0) g_owed = st.gifts_owed;
	for (const auto& k: st.gifts_given) g_given.insert(k);
	if (st.points >= 0) g_points = st.points;
	if (st.gifts_owed >= 0) g_upto = st.gifts_upto; // (regalo2) -1 with an old server (no threshold check then)
	TryNow();
}
void OnFail(const std::string& op) {
	std::lock_guard lock(g_m);
	if (op == "regalo") g_sending = false; // sent again on the next turn
}
// The worker asks for an op to send: the confirmation of a gift given.
bool TakeOp(std::string* arg) {
	std::lock_guard lock(g_m);
	if (g_send.empty() || g_sending) return false;
	g_sending = true;
	*arg      = g_send;
	return true;
}
// A cup arrived where I am one of the winners: 200 souls (once per cup: the server delivers each cup once).
void CupWon() {
	std::lock_guard lock(g_m);
	g_souls_owed += 200;
	std::printf("[ronda] copa ganada: +200 almas\n");
	TryNow();
}

bool Showing() {
	std::lock_guard lock(g_m);
	return !g_notices.empty();
}

// (souls-ui) The notices: one at a time at the top centre (where they were: under the top edge, clear of the HUD),
// 5 s each. Soulslike: the stone panel slides down and fades in, the light runs along its edges, an aged-metal medallion
// with the item's kind (sword, helm, ring, flame for magic, flask) and a candle halo, "REGALO POR TUS PUNTOS" in tracked
// Cinzel over the item's name in Palatino, a few embers rising from the medallion; it fades out at the end.
void Draw(float width, float height) {
	std::lock_guard lock(g_m);
	if (g_notices.empty()) return;
	const auto  now = std::chrono::steady_clock::now();
	const float t   = std::chrono::duration<float>(now - g_notices.front().at).count();
	if (t > 5.0f) {
		g_notices.pop_front();
		if (!g_notices.empty()) g_notices.front().at = now;
		return;
	}
	const auto& n    = g_notices.front();
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	const float in   = SoulsUi::Ease(t / 0.55f), a = std::min(SoulsUi::Smooth(0.0f, 0.45f, t), SoulsUi::Smooth(5.0f, 4.4f, t));
	const float tm   = static_cast<float>(Anim::Now());
	auto*       dl   = ImGui::GetForegroundDrawList();
	// "Regalo por tus puntos: <item>": the header and the item apart (any other text: one line).
	const std::string prefix = I18n::T("Regalo por tus puntos: ");
	std::string       head, item = n.text;
	if (n.text.compare(0, prefix.size(), prefix) == 0) {
		head = prefix.substr(0, prefix.find_last_not_of(" :") + 1);
		item = n.text.substr(prefix.size());
	}
	head              = SoulsUi::Caps(head);
	ImFont*     hf    = SoulsUi::TitleFor(head);
	ImFont*     f     = SoulsUi::TextFor(item);
	const float hs    = std::round(16 * unit), fs = std::round(27 * unit), ic = std::round(30 * unit), pad = std::round(18 * unit);
	const float htr   = std::round(hs * 0.16f);
	const float hw    = head.empty() ? 0.0f : SoulsUi::Heading(nullptr, hf, hs, {0, 0}, head, 1, htr);
	const ImVec2 sz   = f->CalcTextSizeA(fs, FLT_MAX, 0, item.c_str());
	const float  tw   = std::max(sz.x, hw), th = (head.empty() ? 0.0f : hs + 8 * unit) + sz.y;
	const float  w    = std::round(tw + ic * 2 + pad * 3.5f), h = std::round(std::max(th, ic * 2) + pad * 2);
	const float  y    = std::round(height * 0.1f - (1.0f - in) * 24 * unit);
	const ImVec2 p0 {std::round((width - w) * 0.5f), y}, p1 {p0.x + w, y + h};
	SoulsUi::Panel(dl, p0, p1, unit, a, tm, t);
	const ImVec2 c {std::round(p0.x + pad + ic), std::round((p0.y + p1.y) * 0.5f)};
	SoulsUi::Ash(dl, {c.x - ic * 1.4f, c.y - ic * 3.0f}, {c.x + ic * 1.4f, c.y}, a * (1.0f - SoulsUi::Smooth(2.5f, 4.5f, t)), tm, 10, unit);
	DsStyle::Medallion(dl, SoulsUi::IconFor(n.kind), c, ic, a, 0.6f + 0.4f * std::exp(-t * 1.5f), tm, 0.0f);
	const float tx = std::round(c.x + ic + pad), ty = std::round((p0.y + p1.y - th) * 0.5f);
	if (!head.empty()) SoulsUi::Heading(dl, hf, hs, {tx, ty}, head, a * 0.95f, htr, SoulsUi::kGoldLight, DsStyle::kGold);
	SoulsUi::Ink(dl, f, fs, {tx, head.empty() ? ty : ty + hs + 8 * unit}, DsStyle::C(DsStyle::kBone, a), item);
	Bump(); // (the animation)
}

} // namespace Regalo
