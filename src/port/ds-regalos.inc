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

// The notice of a gift / of the cup souls (drawn by Draw).
struct Notice {
	std::string                           text;
	char                                  kind = 'G';
	std::chrono::steady_clock::time_point at {};
};
std::deque<Notice> g_notices;

// (regalo1) Short sounds of the port's own (no game audio): a list of notes made into a WAV in memory, played as Beep.
struct Note {
	float freq, start, dur, amp;
};
void PlayNotes(const std::vector<Note>& notes, std::vector<uint8_t>* cache) {
#if defined(_WIN32)
	auto& w = *cache;
	if (w.empty()) {
		const int rate = 44100;
		float     end  = 0;
		for (const auto& n: notes) end = std::max(end, n.start + n.dur);
		const int          count = static_cast<int>((end + 0.25f) * rate);
		std::vector<float> mix(static_cast<size_t>(count), 0.0f);
		for (const auto& n: notes) {
			const int s0 = static_cast<int>(n.start * rate), len = static_cast<int>((n.dur + 0.25f) * rate);
			for (int i = 0; i < len && s0 + i < count; i++) {
				const float t   = static_cast<float>(i) / rate;
				const float env = std::min(1.0f, t * 200.0f) * (t < n.dur ? 1.0f - 0.35f * t / n.dur : 0.65f * std::exp(-(t - n.dur) * 14.0f));
				mix[static_cast<size_t>(s0 + i)] += n.amp * env *
				                                     (std::sin(6.2831853f * n.freq * t) + 0.35f * std::sin(6.2831853f * n.freq * 2 * t) +
				                                      0.12f * std::sin(6.2831853f * n.freq * 3 * t));
			}
		}
		std::vector<int16_t> pcm(static_cast<size_t>(count));
		for (int i = 0; i < count; i++) pcm[static_cast<size_t>(i)] = static_cast<int16_t>(std::clamp(mix[static_cast<size_t>(i)], -1.0f, 1.0f) * 32767);
		auto put32 = [&](uint32_t v) { for (int k = 0; k < 4; k++) w.push_back(static_cast<uint8_t>(v >> (8 * k))); };
		auto put16 = [&](uint16_t v) { w.push_back(static_cast<uint8_t>(v)); w.push_back(static_cast<uint8_t>(v >> 8)); };
		const uint32_t bytes = static_cast<uint32_t>(count * 2);
		for (char c: std::string("RIFF")) w.push_back(static_cast<uint8_t>(c));
		put32(36 + bytes);
		for (char c: std::string("WAVEfmt ")) w.push_back(static_cast<uint8_t>(c));
		put32(16); put16(1); put16(1); put32(rate); put32(rate * 2); put16(2); put16(16);
		for (char c: std::string("data")) w.push_back(static_cast<uint8_t>(c));
		put32(bytes);
		const auto* b = reinterpret_cast<const uint8_t*>(pcm.data());
		w.insert(w.end(), b, b + bytes);
	}
	PlaySoundW(reinterpret_cast<LPCWSTR>(w.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
#else
	(void)notes;
	(void)cache;
#endif
}
// The cup's fanfare: C5 E5 G5 rising, then a held C major chord with the C6 on top (about 1.3 s).
void Fanfare() {
	static std::vector<uint8_t> wav;
	PlayNotes({{523.3f, 0.00f, 0.13f, 0.16f}, {659.3f, 0.13f, 0.13f, 0.16f}, {784.0f, 0.26f, 0.13f, 0.16f},
	           {523.3f, 0.42f, 0.80f, 0.10f}, {659.3f, 0.42f, 0.80f, 0.10f}, {784.0f, 0.42f, 0.80f, 0.10f}, {1046.5f, 0.42f, 0.80f, 0.14f}},
	          &wav);
}
// (perder1) A lost round: two low falling notes (E4, C4), soft.
void Lost() {
	static std::vector<uint8_t> wav;
	PlayNotes({{329.6f, 0.0f, 0.22f, 0.12f}, {261.6f, 0.26f, 0.45f, 0.12f}}, &wav);
}
// A gift: two bright notes (G5, C6).
void Jingle() {
	static std::vector<uint8_t> wav;
	PlayNotes({{784.0f, 0.0f, 0.09f, 0.16f}, {1046.5f, 0.10f, 0.22f, 0.16f}}, &wav);
}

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
void Pick(int tier, std::set<std::string> given) {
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
	std::printf("[regalo] nivel %d: %s (%s%s) dado\n", tier, Key(*pick).c_str(), pick->en, pick->unique ? ", unico" : "");
	std::fflush(stdout);
	std::lock_guard lock(g_m);
	g_send    = Key(*pick) + (pick->unique ? "|1" : "|0");
	g_sending = false;
	if (pick->unique) g_given.insert(Key(*pick)); // (until the server's list says it too)
	g_notices.push_back({std::string(I18n::T("Regalo por tus puntos: ")) + name, pick->kind, std::chrono::steady_clock::now()});
	Jingle();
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
	if (g_owed > 0 && !g_busy && g_send.empty() && g_points >= 0) {
		const int  tier  = TierOf(g_points);
		const auto given = g_given;
		g_busy           = Inv::Post([tier, given] { Pick(tier, given); });
		if (g_busy) std::printf("[regalo] %d pendiente(s) por puntos (%lld): eligiendo del nivel %d\n", g_owed, g_points, tier);
	}
}

// The Invocar worker, after each answer of the server (op: the one sent).
void OnState(const Port::Online::InvokeState& st, const std::string& op) {
	std::lock_guard lock(g_m);
	if (op == "regalo") { // confirmed: the next one may go
		g_send.clear();
		g_sending = false;
		g_busy    = false;
	}
	if (st.gifts_owed >= 0) g_owed = st.gifts_owed;
	for (const auto& k: st.gifts_given) g_given.insert(k);
	if (st.points >= 0) g_points = st.points;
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

// A small glyph for the item's kind, gold on dark (no game art).
void Glyph(ImDrawList* dl, ImVec2 c, float r, char kind, ImU32 col) {
	const float t = std::max(1.0f, r * 0.16f);
	switch (kind) {
		case 'W': // a sword
			dl->AddLine({c.x - r * 0.7f, c.y + r * 0.7f}, {c.x + r * 0.75f, c.y - r * 0.75f}, col, t * 1.3f);
			dl->AddLine({c.x - r * 0.65f, c.y + r * 0.05f}, {c.x - r * 0.05f, c.y + r * 0.65f}, col, t);
			break;
		case 'A': // a helmet
			dl->PathArcTo(c, r * 0.75f, 3.14159f, 6.28318f);
			dl->PathStroke(col, 0, t * 1.2f);
			dl->AddLine({c.x - r * 0.75f, c.y}, {c.x - r * 0.75f, c.y + r * 0.6f}, col, t);
			dl->AddLine({c.x + r * 0.75f, c.y}, {c.x + r * 0.75f, c.y + r * 0.6f}, col, t);
			dl->AddLine({c.x - r * 0.4f, c.y + r * 0.1f}, {c.x + r * 0.4f, c.y + r * 0.1f}, col, t);
			break;
		case 'R': // a ring with a stone
			dl->AddCircle({c.x, c.y + r * 0.15f}, r * 0.6f, col, 24, t * 1.2f);
			dl->AddCircleFilled({c.x, c.y - r * 0.5f}, r * 0.22f, col);
			break;
		case 'M': { // a spark
			ImVec2 p[8];
			for (int i = 0; i < 8; i++) {
				const float a = i * 0.785398f, rr = (i % 2 == 0 ? 0.85f : 0.3f) * r;
				p[i]          = {c.x + std::cos(a) * rr, c.y + std::sin(a) * rr};
			}
			dl->AddConcavePolyFilled(p, 8, col);
			break;
		}
		default: // a flask
			dl->AddCircle({c.x, c.y + r * 0.25f}, r * 0.5f, col, 20, t);
			dl->AddRect({c.x - r * 0.18f, c.y - r * 0.75f}, {c.x + r * 0.18f, c.y - r * 0.2f}, col, 0, 0, t);
			break;
	}
}

// The notices: a small card at the top centre, 5 s each (one at a time), fading in and out.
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
	const float a    = std::min(std::clamp(t / 0.3f, 0.0f, 1.0f), std::clamp((5.0f - t) / 0.5f, 0.0f, 1.0f));
	auto*       dl   = ImGui::GetForegroundDrawList();
	ImFont*     f    = g_font_semi != nullptr ? g_font_semi : ImGui::GetFont();
	const float fs   = std::round(26 * unit), ic = 22 * unit, pad = 16 * unit;
	const ImVec2 sz  = f->CalcTextSizeA(fs, FLT_MAX, 0, n.text.c_str());
	const float  w   = sz.x + ic * 2 + pad * 3, h = std::max(sz.y, ic * 2) + pad * 2;
	const float  y   = std::round(height * 0.1f - (1.0f - a) * 20 * unit);
	const ImVec2 p0 {std::round((width - w) * 0.5f), y}, p1 {p0.x + w, y + h};
	const int    A   = static_cast<int>(255 * a);
	dl->AddRectFilled({p0.x + 3 * unit, p0.y + 5 * unit}, {p1.x + 3 * unit, p1.y + 5 * unit}, IM_COL32(0, 0, 0, 60 * A / 255), 12 * unit);
	dl->AddRectFilledMultiColor(p0, p1, IM_COL32(30, 28, 34, 235 * A / 255), IM_COL32(22, 21, 26, 235 * A / 255), IM_COL32(14, 14, 18, 235 * A / 255),
	                            IM_COL32(20, 19, 24, 235 * A / 255));
	dl->AddRect(p0, p1, IM_COL32(222, 196, 140, 210 * A / 255), 10 * unit, 0, std::max(1.0f, 1.6f * unit));
	const ImVec2 c {p0.x + pad + ic, (p0.y + p1.y) * 0.5f};
	const float  glow = 0.5f + 0.5f * std::sin(t * 5.0f);
	dl->AddCircleFilled(c, ic * (1.05f + 0.1f * glow), IM_COL32(240, 206, 120, static_cast<int>(50 * a)));
	dl->AddCircleFilled(c, ic, IM_COL32(60, 48, 30, A));
	dl->AddCircle(c, ic, IM_COL32(222, 196, 140, A), 32, std::max(1.0f, 1.4f * unit));
	Glyph(dl, c, ic * 0.62f, n.kind, IM_COL32(240, 214, 150, A));
	dl->AddText(f, fs, {c.x + ic + pad, (p0.y + p1.y - sz.y) * 0.5f}, IM_COL32(240, 230, 210, A), n.text.c_str());
}

} // namespace Regalo
