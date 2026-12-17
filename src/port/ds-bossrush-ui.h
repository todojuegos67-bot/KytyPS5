// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (bossrush-ui) The Boss Rush panel's look: a cinematic list of every boss, drawn with ImGui draw lists only (the game's
// overlay; nothing in the render). Header-only and free of the game: ds-bossrush.inc fills a View from its rows / flags /
// texts (BossRush::DrawPanel) and calls Draw; the off-line test (a PNG of a frame, ImGui + a software rasterizer) calls
// this very code with made-up rows.
//
// What it draws (unit = 1 at 1080p):
//  - the whole screen darkened (ink + vignette) with embers and soul motes rising;
//  - a large centred panel: dark stone, a bone hairline and two gold ones, gothic filigree in the corners, the crest on
//    the top edge, a light running along the border now and then;
//  - the header: "BOSS RUSH" large in blazing gold (ds-niebla.h BlazeText: dark outline, burning halo, a light running
//    through it, letter by letter on opening, embers leaving it), what it is, the completed count on the left, the ring
//    of the percentage on the right (sparks running along the arc), one notch per boss (the chosen one outlined), the
//    gold trophy's line;
//  - the list, grouped by world under a header (the world's rune, its name, X / Y and a mini bar); every boss a card: its
//    medallion (a rune per world, drawn: a keep, a flame in the mountain, an eye, a lightning bolt, a drop, a crown), its
//    name, the reward's level in four rhombi, the state on the right (COMPLETADO green with a drawn check, SIN COMPLETAR
//    a dim red that breathes, SIN VIAJE grey);
//  - the chosen row: a lit plate that slides between rows (eased), fire licking its lower edge and embers rising in it,
//    the row a little larger and opened to its details (the reward, +1000 souls, "Intro / Cruz: entrar" or the confirm);
//  - the rows come in one after another (sliding and fading) on opening; the panel opens / closes with a zoom and a
//    fade (vis); the list scrolls eased.
// Font sizes are fixed per resolution (the animated scales move vertices, never a new glyph size).
#pragma once

#include "libs/trophy-cup.h"
#include "port/ds-niebla.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace DsBossRushUi {

using DsStyle::C;
using DsStyle::Rgb;
using DsNiebla::Ease;
using DsNiebla::Smooth;

constexpr Rgb kGreen {96, 214, 128}, kGreenHi {206, 255, 218}, kGreenDeep {52, 150, 84};
constexpr Rgb kRed {222, 70, 56}, kRedHi {255, 156, 136}, kRedDeep {170, 40, 30};
constexpr Rgb kGoldLight {255, 236, 186};

struct Fonts {
	ImFont* (*text_for)(const std::string&);    // names and text (by script)
	ImFont* (*title_for)(const std::string&);   // the titles' face (Cinzel for Latin)
	std::string (*caps)(const std::string&);    // capitals (Latin only)
	bool (*latin)(const std::string&);          // Cinzel draws it (tracked)
	ImFont* display;                             // Cinzel (the numbers)
};
struct Row {
	int         kind = 0; // 0 an action, 1 a boss
	int         icon = 0; // an action: 0 enter (all in order / the sandbox), 1 abandon, 2 restore the copy
	std::string name;
	int         world = 0, tier = 0;
	std::string tier_text, note; // note: "(aún no derrotado)" and such
	int         status     = 0;  // a boss: 2 completed, 1 not completed, 0 no travel (not counted)
	bool        selectable = false, confirm = false;
};
struct View {
	std::vector<Row> rows;
	int              sel = 0, done = 0, total = 0, trophy = -1;
	std::string      world_name[6];
	int              world_done[6] {}, world_total[6] {};
	std::string title, sub, count_label, trophy_text, ring_label, tag_done, tag_todo, tag_none, reward, souls, enter, confirm, not_counted, help, status;
};
struct State {
	double             opened_at = 0.0, last = 0.0;
	float              shown_pct = 0.0f, scroll = 0.0f, plate_y = 0.0f, plate_h = 0.0f;
	bool               plate_init = false;
	std::vector<float> grow;
};

// ---- small helpers ----
inline ImU32 With(Rgb c, float a) { return C(c, a); }
inline void  Fade(ImDrawList* dl, int v0, float k) { // every vertex from v0: alpha x k
	if (k >= 0.999f) return;
	for (int v = v0; v < dl->VtxBuffer.Size; v++) {
		ImU32&      c = dl->VtxBuffer[v].col;
		const float a = static_cast<float>((c >> IM_COL32_A_SHIFT) & 0xFF) * std::clamp(k, 0.0f, 1.0f);
		c             = (c & ~IM_COL32_A_MASK) | (static_cast<ImU32>(a + 0.5f) << IM_COL32_A_SHIFT);
	}
}
inline void Move(ImDrawList* dl, int v0, ImVec2 c, float s, ImVec2 off) { // every vertex from v0: scaled around c, moved
	for (int v = v0; v < dl->VtxBuffer.Size; v++) {
		ImVec2& p = dl->VtxBuffer[v].pos;
		p         = {c.x + (p.x - c.x) * s + off.x, c.y + (p.y - c.y) * s + off.y};
	}
}
// Tracked capitals shaded light -> deep, a dark shadow; dl == nullptr: only measured.
inline float Head(ImDrawList* dl, ImFont* f, float size, ImVec2 at, const std::string& t, float a, float tr, Rgb light = kGoldLight,
                  Rgb deep = DsStyle::kGold) {
	if (dl == nullptr) return DsStyle::TrackedWidth(f, size, t.c_str(), tr);
	at = {std::round(at.x), std::round(at.y)};
	DsStyle::TrackedText(dl, f, size, {at.x + std::max(1.0f, size * 0.06f), at.y + std::max(1.0f, size * 0.08f)}, IM_COL32(0, 0, 0, static_cast<int>(220 * a)),
	                     t.c_str(), tr);
	const int v0 = dl->VtxBuffer.Size;
	DsStyle::TrackedText(dl, f, size, at, IM_COL32(255, 255, 255, static_cast<int>(255 * std::clamp(a, 0.0f, 1.0f))), t.c_str(), tr);
	ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, dl->VtxBuffer.Size, {at.x, at.y + size * 0.15f}, {at.x, at.y + size}, C(light, 1), C(deep, 1));
	return DsStyle::TrackedWidth(f, size, t.c_str(), tr);
}
inline void Ink(ImDrawList* dl, ImFont* f, float size, ImVec2 at, ImU32 col, const std::string& t, float wrap = 0.0f) {
	at              = {std::round(at.x), std::round(at.y)};
	const int alpha = static_cast<int>((col >> IM_COL32_A_SHIFT) & 0xFF);
	dl->AddText(f, size, {at.x + 1, at.y + 2}, IM_COL32(0, 0, 0, alpha * 4 / 5), t.c_str(), nullptr, wrap);
	dl->AddText(f, size, at, col, t.c_str(), nullptr, wrap);
}
inline void Glow(ImDrawList* dl, ImVec2 c, float r, Rgb col, float a, int rings = 5) {
	for (int k = rings; k >= 1; k--) dl->AddCircleFilled(c, r * (0.55f + 0.18f * static_cast<float>(k)), C(col, a * 0.05f), 32);
}

// ---- the runes (one per world, one per action): solid parts in `col`, cut-outs in `hole` ----
inline void RuneSolid(ImDrawList* dl, int k, ImVec2 c, float h, ImU32 col) {
	const auto P = [&](float x, float y) { return ImVec2 {c.x + x * h, c.y + y * h}; };
	const auto R = [&](float x0, float y0, float x1, float y1) { dl->AddRectFilled(P(x0, y0), P(x1, y1), col); };
	const auto T = [&](float ax, float ay, float bx, float by, float cx, float cy) { dl->AddTriangleFilled(P(ax, ay), P(bx, by), P(cx, cy), col); };
	switch (k) {
		case 1: // Boletaria: a keep with two towers
			R(-0.72f, -0.48f, -0.30f, 0.80f), R(0.30f, -0.48f, 0.72f, 0.80f), R(-0.30f, -0.08f, 0.30f, 0.80f);
			R(-0.72f, -0.70f, -0.59f, -0.48f), R(-0.43f, -0.70f, -0.30f, -0.48f), R(0.30f, -0.70f, 0.43f, -0.48f), R(0.59f, -0.70f, 0.72f, -0.48f);
			R(-0.30f, -0.24f, -0.18f, -0.08f), R(-0.06f, -0.24f, 0.06f, -0.08f), R(0.18f, -0.24f, 0.30f, -0.08f);
			break;
		case 2: T(-0.86f, 0.76f, 0.0f, -0.80f, 0.86f, 0.76f); break; // Stonefang: the mountain (a flame cut in it)
		case 3: { // Latria: the eye
			ImVec2 pts[26];
			for (int i = 0; i < 13; i++) {
				const float t = static_cast<float>(i) / 12.0f, x = -0.92f + 1.84f * t, y = 0.56f * std::sin(3.14159f * t);
				pts[i]      = P(x, -y);
				pts[25 - i] = P(x, y);
			}
			dl->AddConvexPolyFilled(pts, 26, col);
			break;
		}
		case 4: T(0.48f, -0.96f, -0.46f, 0.14f, 0.14f, 0.14f), T(-0.14f, -0.12f, 0.46f, -0.12f, -0.48f, 0.96f); break; // Storms: the bolt
		case 5: dl->AddCircleFilled(P(0.0f, 0.28f), 0.52f * h, col, 28), T(-0.49f, 0.10f, 0.49f, 0.10f, 0.0f, -0.92f); break; // Valley: the drop
		case 0: // the Nexus: the crown
			R(-0.72f, 0.22f, 0.72f, 0.62f);
			T(-0.72f, 0.24f, -0.34f, 0.24f, -0.72f, -0.52f), T(-0.30f, 0.24f, 0.30f, 0.24f, 0.0f, -0.82f), T(0.34f, 0.24f, 0.72f, 0.24f, 0.72f, -0.52f);
			dl->AddCircleFilled(P(-0.72f, -0.60f), 0.12f * h, col, 12), dl->AddCircleFilled(P(0.0f, -0.90f), 0.12f * h, col, 12),
			    dl->AddCircleFilled(P(0.72f, -0.60f), 0.12f * h, col, 12);
			break;
		case 10: // enter: two crossed swords
			for (int s = -1; s <= 1; s += 2) {
				dl->AddLine(P(-0.70f * s, -0.80f), P(0.48f * s, 0.46f), col, 0.17f * h);
				dl->AddLine(P(0.22f * s, 0.62f), P(0.66f * s, 0.18f), col, 0.13f * h);
				dl->AddLine(P(0.48f * s, 0.46f), P(0.74f * s, 0.74f), col, 0.11f * h);
				dl->AddCircleFilled(P(0.80f * s, 0.80f), 0.11f * h, col, 12);
			}
			break;
		case 11: // abandon: the arrow back
			dl->PathArcTo(P(0.0f, 0.1f), 0.56f * h, -3.14159f, 0.9f, 20);
			dl->PathStroke(col, 0, 0.16f * h);
			T(-0.92f, 0.02f, -0.20f, 0.02f, -0.56f, 0.52f);
			break;
		default: // restore: the circular arrow
			dl->PathArcTo(c, 0.58f * h, -2.4f, 2.6f, 24);
			dl->PathStroke(col, 0, 0.16f * h);
			T(-0.80f, -0.20f, -0.10f, -0.62f, -0.70f, -0.82f);
			break;
	}
}
inline void RuneHoles(ImDrawList* dl, int k, ImVec2 c, float h, ImU32 hole) {
	const auto P = [&](float x, float y) { return ImVec2 {c.x + x * h, c.y + y * h}; };
	switch (k) {
		case 1: dl->AddRectFilled(P(-0.14f, 0.38f), P(0.14f, 0.80f), hole), dl->AddCircleFilled(P(0.0f, 0.38f), 0.14f * h, hole, 14); break;
		case 2: dl->AddCircleFilled(P(0.0f, 0.42f), 0.21f * h, hole, 16), dl->AddTriangleFilled(P(-0.20f, 0.40f), P(0.20f, 0.40f), P(0.05f, -0.12f), hole); break;
		case 3:
			dl->AddCircleFilled(c, 0.32f * h, hole, 20);
			dl->AddCircleFilled(c, 0.13f * h, IM_COL32(255, 236, 186, (hole >> IM_COL32_A_SHIFT) & 0xFF), 12);
			break;
		case 5: dl->AddCircleFilled(P(-0.18f, 0.34f), 0.16f * h, hole, 14); break;
		case 0: DsStyle::Rhombus(dl, P(0.0f, 0.42f), 0.13f * h, hole); break;
		default: break;
	}
}
// The medallion: a soft halo by state, a bevelled ring (gold / bronze / grey), a deep recess, the rune in metal (gold top
// light -> bronze), a running shimmer; completed: a slow ring of rhombi and a small green check seal.
inline void Medal(ImDrawList* dl, int k, ImVec2 c, float r, int status, float hot, float a, float tm, float unit) {
	c              = {std::round(c.x), std::round(c.y)};
	const bool  gr = status == 0;
	const float br = DsStyle::Breath(tm, 1.6f, c.y * 0.013f);
	if (status == 2) Glow(dl, c, r * 1.25f, kGreen, a * (0.8f + 0.2f * br));
	else if (status == 1) Glow(dl, c, r * 1.18f, kRed, a * (0.35f + 0.35f * DsStyle::Breath(tm, 1.1f, c.y * 0.02f)));
	else if (status == 3) Glow(dl, c, r * 1.25f, DsStyle::kSoul, a * (0.6f + 0.4f * br));
	if (hot > 0.01f) Glow(dl, c, r * 1.45f, DsStyle::kCandle, a * hot * (0.9f + 0.1f * br), 6);
	dl->AddCircleFilled({c.x + r * 0.06f, c.y + r * 0.10f}, r * 1.03f, IM_COL32(0, 0, 0, static_cast<int>(170 * a)), 40);
	const int v0 = dl->VtxBuffer.Size;
	dl->AddCircleFilled(c, r, IM_COL32(255, 255, 255, static_cast<int>(255 * a)), 48);
	const Rgb rim = gr ? Rgb {120, 118, 112} : status == 1 ? Rgb {176, 128, 76} : (hot > 0.5f ? DsStyle::kGoldHi : DsStyle::kGold);
	ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, dl->VtxBuffer.Size, {c.x - r, c.y - r}, {c.x + r, c.y + r}, C(rim, 1), C(DsStyle::kInk, 1));
	const int v1 = dl->VtxBuffer.Size;
	dl->AddCircleFilled(c, r * 0.84f, IM_COL32(255, 255, 255, static_cast<int>(255 * a)), 48);
	ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v1, dl->VtxBuffer.Size, {c.x - r, c.y - r}, {c.x + r, c.y + r}, C(DsStyle::kInk, 1), C(DsStyle::kStoneHi, 1));
	dl->AddCircle(c, r * 0.84f, IM_COL32(0, 0, 0, static_cast<int>(200 * a)), 48, std::max(1.0f, r * 0.04f));
	dl->AddCircle(c, r * 0.76f, C(gr ? DsStyle::kBoneDim : DsStyle::kGold, a * (0.22f + 0.4f * hot)), 48, 1.0f);
	// the rune in metal
	const float h  = r * 0.50f * (1.0f + 0.06f * hot);
	RuneSolid(dl, k, {c.x + h * 0.07f, c.y + h * 0.09f}, h, IM_COL32(0, 0, 0, static_cast<int>(190 * a)));
	const int r0 = dl->VtxBuffer.Size;
	RuneSolid(dl, k, c, h, IM_COL32(255, 255, 255, static_cast<int>(255 * a)));
	const Rgb top = gr ? Rgb {170, 166, 156} : Rgb {255, 232, 170}, bot = gr ? Rgb {80, 78, 74} : status == 1 ? Rgb {140, 84, 40} : DsStyle::kBronze;
	ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, r0, dl->VtxBuffer.Size, {c.x - h, c.y - h}, {c.x + h, c.y + h}, C(top, 1), C(bot, 1));
	const float cyc = std::fmod(tm * 0.32f + c.y * 0.0011f, 1.0f) * 3.2f - 1.1f; // the shimmer, along the diagonal
	for (int v = r0; v < dl->VtxBuffer.Size && !gr; v++) {
		ImDrawVert& q = dl->VtxBuffer[v];
		const float d = ((q.pos.x - c.x) + (q.pos.y - c.y)) / (4.0f * h) + 0.5f;
		const float b = std::max(0.0f, 1.0f - std::fabs(d - cyc) * 5.0f) * (0.4f + 0.6f * hot);
		if (b <= 0.0f) continue;
		int rr = (q.col >> IM_COL32_R_SHIFT) & 0xff, gg = (q.col >> IM_COL32_G_SHIFT) & 0xff, bb = (q.col >> IM_COL32_B_SHIFT) & 0xff;
		rr = std::min(255, rr + static_cast<int>((255 - rr) * b * 0.8f));
		gg = std::min(255, gg + static_cast<int>((250 - gg) * b * 0.8f));
		bb = std::min(255, bb + static_cast<int>((230 - bb) * b * 0.8f));
		q.col = IM_COL32(rr, gg, bb, (q.col >> IM_COL32_A_SHIFT) & 0xff);
	}
	RuneHoles(dl, k, c, h, C(DsStyle::kInk, a * 0.98f));
	if (status == 2) { // the ring of rhombi turning, the green seal
		for (int i = 0; i < 8; i++) {
			const float an = tm * 0.35f + static_cast<float>(i) * 0.785f;
			DsStyle::Rhombus(dl, {c.x + std::cos(an) * r * 1.16f, c.y + std::sin(an) * r * 1.16f}, 1.8f * unit, C(kGreenHi, a * 0.55f));
		}
		const ImVec2 s {c.x + r * 0.70f, c.y + r * 0.70f};
		const float  sr = std::max(6.0f * unit, r * 0.30f);
		dl->AddCircleFilled(s, sr + 1.5f * unit, C(DsStyle::kInk, a), 20);
		dl->AddCircleFilled(s, sr, C(kGreenDeep, a), 20);
		dl->AddCircle(s, sr, C(kGreenHi, a * 0.9f), 20, std::max(1.0f, unit));
		dl->PathLineTo({s.x - sr * 0.50f, s.y + sr * 0.02f});
		dl->PathLineTo({s.x - sr * 0.12f, s.y + sr * 0.42f});
		dl->PathLineTo({s.x + sr * 0.55f, s.y - sr * 0.40f});
		dl->PathStroke(C({240, 255, 244}, a), 0, std::max(1.5f, sr * 0.28f));
	}
	if (hot > 0.01f) dl->AddCircle(c, r * (1.0f + 0.05f * DsStyle::Breath(tm, 3.0f)), C(DsStyle::kGoldHi, a * hot * 0.45f), 48, 2.0f * unit);
}
// A check drawn as it appears (p 0..1), with a glow.
inline void Check(ImDrawList* dl, ImVec2 c, float s, float p, ImU32 col, ImU32 glow, float thick) {
	if (p <= 0.0f) return;
	const ImVec2 a {c.x - s * 0.55f, c.y + s * 0.02f}, b {c.x - s * 0.15f, c.y + s * 0.42f}, d {c.x + s * 0.62f, c.y - s * 0.48f};
	const float  p1 = std::min(1.0f, p * 2.2f), p2 = std::clamp(p * 2.2f - 1.0f, 0.0f, 1.0f);
	const ImVec2 e {a.x + (b.x - a.x) * p1, a.y + (b.y - a.y) * p1}, g {b.x + (d.x - b.x) * p2, b.y + (d.y - b.y) * p2};
	for (int pass = 0; pass < 2; pass++) {
		const ImU32 cc = pass == 0 ? glow : col;
		const float th = pass == 0 ? thick * 3.0f : thick;
		dl->AddLine(a, e, cc, th);
		if (p2 > 0.0f) dl->AddLine(b, g, cc, th);
	}
}
// Embers rising inside a rect (a fixed cycle each, no state).
inline void RectEmbers(ImDrawList* dl, ImVec2 a, ImVec2 b, float alpha, float tm, int n, float unit, int seed) {
	for (int i = 0; i < n; i++) {
		const float r0 = DsStyle::Hash(seed + i * 3 + 1), r1 = DsStyle::Hash(seed + i * 3 + 2);
		const float ph = std::fmod(r1 + tm * (0.35f + 0.4f * r0), 1.0f);
		const float x  = a.x + (b.x - a.x) * r0 + std::sin(tm * (1.2f + r1) + static_cast<float>(i)) * 8.0f * unit;
		const float y  = b.y - (b.y - a.y) * ph * 1.15f;
		const float k  = alpha * std::sin(ph * 3.14159f) * (0.55f + 0.45f * std::sin(tm * (9.0f + 5.0f * r1) + static_cast<float>(i)));
		const float r  = (0.8f + 1.3f * r1) * unit;
		dl->AddCircleFilled({x, y}, r * 3.4f, C(DsStyle::kCandle, k * 0.16f), 10);
		dl->AddCircleFilled({x, y}, r, C({255, 238, 204}, k), 8);
	}
}

// ---- the frame ----
inline void Frame(ImDrawList* dl, ImVec2 a, ImVec2 b, float unit, float tm, float since) {
	a             = {std::round(a.x), std::round(a.y)};
	b             = {std::round(b.x), std::round(b.y)};
	const float t = std::max(1.0f, std::round(unit));
	for (int k = 5; k >= 1; k--) {
		const float e = static_cast<float>(k) * 5.0f * unit;
		dl->AddRectFilled({a.x - e, a.y - e + 8 * unit}, {b.x + e, b.y + e + 10 * unit}, IM_COL32(0, 0, 0, 26), e);
	}
	dl->AddRectFilledMultiColor(a, b, C({26, 28, 36}, 0.95f), C({26, 28, 36}, 0.95f), C({8, 9, 12}, 0.97f), C({8, 9, 12}, 0.97f));
	const float hh = std::min(160.0f * unit, (b.y - a.y) * 0.4f);
	dl->AddRectFilledMultiColor(a, {b.x, a.y + hh}, C({130, 138, 162}, 0.08f), C({130, 138, 162}, 0.08f), C({130, 138, 162}, 0), C({130, 138, 162}, 0));
	{ // a warm light from below the middle (the candles' glow), breathing
		const float cx = (a.x + b.x) * 0.5f, w = (b.x - a.x) * 0.5f, k = 0.05f + 0.02f * DsStyle::Breath(tm, 0.8f);
		dl->AddRectFilledMultiColor({cx - w, b.y - hh}, {cx, b.y}, C(DsStyle::kCandle, 0), C(DsStyle::kCandle, 0), C(DsStyle::kCandle, k), C(DsStyle::kCandle, 0));
		dl->AddRectFilledMultiColor({cx, b.y - hh}, {cx + w, b.y}, C(DsStyle::kCandle, 0), C(DsStyle::kCandle, 0), C(DsStyle::kCandle, 0), C(DsStyle::kCandle, k));
	}
	dl->AddRect(a, b, C(DsStyle::kBoneDim, 0.60f), 0, 0, t);
	dl->AddRect({a.x + 6 * t, a.y + 6 * t}, {b.x - 6 * t, b.y - 6 * t}, C(DsStyle::kGold, 0.50f), 0, 0, t);
	dl->AddRect({a.x + 11 * t, a.y + 11 * t}, {b.x - 11 * t, b.y - 11 * t}, C(DsStyle::kGold, 0.16f), 0, 0, t);
	const float fs = std::round(118 * unit);
	for (int q = 0; q < 4; q++) {
		const float sx = q & 1 ? -1.0f : 1.0f, sy = q & 2 ? -1.0f : 1.0f;
		DsStyle::Filigree(dl, {q & 1 ? b.x - 6 * t : a.x + 6 * t, q & 2 ? b.y - 6 * t : a.y + 6 * t}, fs, sx, sy, 0.85f, tm, unit);
	}
	DsStyle::Crest(dl, {(a.x + b.x) * 0.5f, a.y}, std::round(170 * unit), 1.0f, tm, unit);
	// the running light: once on appearing, then every 7 s, along the top edge and back along the bottom one
	const float cyc = since < 1.8f ? since - 0.3f : std::fmod(tm, 7.0f);
	if (const float p = cyc / 1.5f; p > 0.0f && p < 1.0f) {
		const float k = std::sin(p * 3.14159f), len = std::min(160 * unit, (b.x - a.x) * 0.25f);
		for (int e = 0; e < 2; e++) {
			const float y = e == 0 ? a.y : b.y, xc = e == 0 ? a.x + (b.x - a.x) * p : b.x - (b.x - a.x) * p;
			const float x0 = std::max(a.x, xc - len), x1 = std::min(b.x, xc + len);
			dl->AddRectFilledMultiColor({x0, y - 4 * t}, {xc, y + 4 * t}, C(DsStyle::kGoldHi, 0), C(DsStyle::kGoldHi, k * 0.25f), C(DsStyle::kGoldHi, k * 0.25f), C(DsStyle::kGoldHi, 0));
			dl->AddRectFilledMultiColor({xc, y - 4 * t}, {x1, y + 4 * t}, C(DsStyle::kGoldHi, k * 0.25f), C(DsStyle::kGoldHi, 0), C(DsStyle::kGoldHi, 0), C(DsStyle::kGoldHi, k * 0.25f));
			dl->AddRectFilledMultiColor({x0, y - 0.5f * t}, {xc, y + 0.5f * t}, C(kGoldLight, 0), C(kGoldLight, k), C(kGoldLight, k), C(kGoldLight, 0));
			dl->AddRectFilledMultiColor({xc, y - 0.5f * t}, {x1, y + 0.5f * t}, C(kGoldLight, k), C(kGoldLight, 0), C(kGoldLight, 0), C(kGoldLight, k));
		}
	}
}

// ---- the selection plate: lit, fire on its lower edge, embers in it ----
inline void Plate(ImDrawList* dl, ImVec2 a, ImVec2 b, float tm, float unit) {
	const float br = 0.8f + 0.2f * DsStyle::Breath(tm, 1.7f);
	for (int k = 4; k >= 1; k--) {
		const float e = static_cast<float>(k) * 4.0f * unit;
		dl->AddRectFilled({a.x - e, a.y - e}, {b.x + e, b.y + e}, C(DsStyle::kCandle, 0.022f * br), e);
	}
	DsStyle::CandlePlate(dl, a, b, 1.0f, 1.0f, 1.0f, tm, unit);
	const float h = b.y - a.y;
	// the soul-gold bar on the left, the fire licking the lower edge
	dl->AddRectFilledMultiColor({a.x, a.y}, {a.x + 4 * unit, b.y}, C(kGoldLight, 0.95f), C(kGoldLight, 0.95f), C(DsStyle::kCandle, 0.95f), C(DsStyle::kCandle, 0.95f));
	dl->AddRectFilledMultiColor({a.x + 4 * unit, a.y}, {a.x + 40 * unit, b.y}, C(DsStyle::kCandle, 0.16f * br), C(DsStyle::kCandle, 0), C(DsStyle::kCandle, 0), C(DsStyle::kCandle, 0.16f * br));
	dl->AddRectFilledMultiColor({a.x, b.y - h * 0.35f}, {b.x, b.y}, C(DsStyle::kCandle, 0), C(DsStyle::kCandle, 0), C(DsStyle::kCandle, 0.12f * br), C(DsStyle::kCandle, 0.12f * br));
	const float step = 16 * unit;
	for (float x = a.x + step * 0.5f; x < b.x - 2 * unit; x += step) {
		const int   i  = static_cast<int>((x - a.x) / step);
		const float fl = 0.5f + 0.5f * std::sin(tm * (5.0f + 3.0f * DsStyle::Hash(i)) + static_cast<float>(i) * 1.9f);
		const float hh = std::min(h * 0.45f, (7.0f + 13.0f * fl * DsStyle::Hash(i * 7 + 3)) * unit);
		const float sw = std::sin(tm * 2.3f + static_cast<float>(i)) * 3.0f * unit;
		const float ed = std::min(1.0f, std::min(x - a.x, b.x - x) / (60 * unit)); // lower at the ends
		const ImVec2 t0 {x - 10 * unit, b.y}, t1 {x + 10 * unit, b.y}, t2 {x + sw, b.y - hh * ed};
		const ImVec2 uv = dl->_Data->TexUvWhitePixel;
		dl->PrimReserve(3, 3);
		const ImDrawIdx i0 = static_cast<ImDrawIdx>(dl->_VtxCurrentIdx);
		dl->PrimWriteVtx(t0, uv, C({255, 210, 120}, 0.10f + 0.10f * fl));
		dl->PrimWriteVtx(t1, uv, C({255, 210, 120}, 0.10f + 0.10f * fl));
		dl->PrimWriteVtx(t2, uv, C({255, 140, 40}, 0.0f));
		dl->PrimWriteIdx(i0), dl->PrimWriteIdx(static_cast<ImDrawIdx>(i0 + 1)), dl->PrimWriteIdx(static_cast<ImDrawIdx>(i0 + 2));
	}
	RectEmbers(dl, {a.x + 8 * unit, a.y}, {b.x - 8 * unit, b.y}, 0.9f, tm, 18, unit, 77);
}

// ---- the whole panel ----
// vis: 0..1 (opening / closing: the zoom and the fade). Called every frame while it is on screen.
inline void Draw(ImDrawList* dl, State& st, const View& v, const Fonts& f, float W, float H, float unit, double now, float vis, bool opened_now) {
	const float tm = static_cast<float>(now);
	const float dt = static_cast<float>(std::clamp(now - st.last, 0.0, 0.1));
	st.last        = now;
	if (opened_now) st.opened_at = now, st.shown_pct = 0.0f, st.scroll = 0.0f, st.plate_init = false, st.grow.clear();
	const float since = static_cast<float>(now - st.opened_at);
	const float pct   = v.total > 0 ? 100.0f * static_cast<float>(v.done) / static_cast<float>(v.total) : 0.0f;
	if (since > 0.35f) st.shown_pct += (pct - st.shown_pct) * std::min(1.0f, dt * 3.0f);
	if (std::fabs(pct - st.shown_pct) < 0.05f) st.shown_pct = pct;
	const int n = static_cast<int>(v.rows.size());
	st.grow.resize(static_cast<size_t>(n), 0.0f);

	// ---- the screen behind: darkened, a vignette, embers and soul motes rising ----
	dl->AddRectFilled({0, 0}, {W, H}, C(DsStyle::kInk, 0.66f * vis));
	DsStyle::Vignette(dl, {0, 0}, {W, H}, 0.85f * vis);
	DsStyle::Embers(dl, {0, 0}, {W, H}, 0.9f * vis, tm, 70);

	const int    first = dl->VtxBuffer.Size;
	const float  pad = std::round(46 * unit);
	const float  pw  = std::round(std::min(1360.0f * unit, W - 60.0f * unit));
	const float  py  = std::round(std::max(34.0f * unit, H * 0.045f));
	const ImVec2 p0 {std::round((W - pw) * 0.5f), py}, p1 {p0.x + pw, H - py};
	const float  cx = std::round((p0.x + p1.x) * 0.5f);
	Frame(dl, p0, p1, unit, tm, since);

	// ---- the header ----
	float y = p0.y + std::round(40 * unit);
	{ // BOSS RUSH, blazing, letter by letter
		ImFont*     tf = f.title_for(v.title);
		const float ts = std::round(66 * unit), tr = f.latin(v.title) ? std::round(ts * 0.16f) : 0.0f;
		const float tw = DsStyle::TrackedWidth(tf, ts, v.title.c_str(), tr);
		const float tx = std::round(cx - tw * 0.5f);
		DsNiebla::Blaze bs;
		bs.halo    = 0.8f;
		bs.outline = 0.8f;
		const int t0 = dl->VtxBuffer.Size;
		DsNiebla::BlazeText(dl, tf, ts, {tx, y}, v.title.c_str(), tr, 0.0f, tw, 1.0f, tm, since + 0.4f, bs);
		DsNiebla::Reveal(dl, t0, tx, tw, std::clamp(since / 0.8f, 0.0f, 1.0f), 0.25f, ts * 0.14f);
		DsNiebla::BlazeEmbers(dl, tx, y, tw * std::clamp(since / 0.8f, 0.0f, 1.0f), ts, 0.9f, tm, 16, unit);
		y += ts + std::round(8 * unit);
	}
	const float bs = std::round(19 * unit);
	{ // what it is
		ImFont*      sf = f.text_for(v.sub);
		const float  ww = std::round(780 * unit);
		const ImVec2 sz = sf->CalcTextSizeA(bs, FLT_MAX, ww, v.sub.c_str());
		Ink(dl, sf, bs, {cx - sz.x * 0.5f, y}, C(DsStyle::kBoneDim, 0.95f * Smooth(0.2f, 0.6f, since)), v.sub, ww);
		y += sz.y + std::round(18 * unit);
	}
	{ // one notch per boss that counts (the chosen one outlined), lit one after another
		const float bw = std::round(pw - pad * 2 - 2 * 250 * unit), bx = std::round(cx - bw * 0.5f);
		const int   cnt = std::max(v.total, 1);
		const float gap = std::round(5 * unit), cw = (bw - gap * static_cast<float>(cnt - 1)) / static_cast<float>(cnt), ch = std::round(14 * unit);
		int         i   = 0;
		for (int r = 0; r < n; r++) {
			const Row& row = v.rows[static_cast<size_t>(r)];
			if (row.kind != 1 || row.status == 0) continue;
			const float  in = Smooth(0.0f, 1.0f, (since - 0.25f - 0.04f * static_cast<float>(i)) / 0.3f);
			const ImVec2 c0 {std::round(bx + static_cast<float>(i) * (cw + gap)), y}, c1 {std::round(bx + static_cast<float>(i) * (cw + gap) + cw), y + ch};
			const bool   ok = row.status == 2;
			dl->AddRectFilled(c0, c1, C(DsStyle::kInk, 0.9f));
			if (ok) {
				dl->AddRectFilled({c0.x - 2 * unit, c0.y - 2 * unit}, {c1.x + 2 * unit, c1.y + 2 * unit}, C(kGreen, 0.10f * in));
				dl->AddRectFilledMultiColor({c0.x + 1, c0.y + 1}, {c1.x - 1, c1.y - 1}, C(kGreenHi, 0.95f * in), C(kGreenHi, 0.95f * in), C(kGreenDeep, 0.95f * in),
				                            C(kGreenDeep, 0.95f * in));
			} else {
				const float b = 0.30f + 0.12f * DsStyle::Breath(tm, 1.2f, static_cast<float>(i));
				dl->AddRectFilledMultiColor({c0.x + 1, c0.y + 1}, {c1.x - 1, c1.y - 1}, C(kRed, b * in), C(kRed, b * in), C(kRedDeep, b * in), C(kRedDeep, b * in));
			}
			const bool sel = r == v.sel;
			dl->AddRect(c0, c1, sel ? C(kGoldLight, 0.7f + 0.3f * DsStyle::Breath(tm, 4.0f)) : C(DsStyle::kGold, 0.45f), 0, 0, sel ? 2.0f * unit : 1.0f);
			i++;
		}
		y += ch + std::round(16 * unit);
	}
	{ // the gold trophy
		ImFont*     tf = f.text_for(v.trophy_text);
		const float ts = std::round(17 * unit), cs = std::round(26 * unit);
		const float tw = tf->CalcTextSizeA(ts, FLT_MAX, 0, v.trophy_text.c_str()).x;
		const float x  = std::round(cx - (tw + cs + 10 * unit) * 0.5f);
		const float a  = Smooth(0.4f, 0.8f, since);
		if (v.trophy == 1) Glow(dl, {x + cs * 0.5f, y + cs * 0.4f}, cs * 0.9f, DsStyle::kGoldHi, a * (0.7f + 0.3f * DsStyle::Breath(tm, 2.0f)));
		Libs::Trophy::DrawCup(dl, x, y - 3 * unit, cs, Libs::Trophy::CupColor(v.trophy == 1 ? 2 : 0), a);
		Ink(dl, tf, ts, {x + cs + 10 * unit, y + 2 * unit}, v.trophy == 1 ? IM_COL32(240, 200, 76, static_cast<int>(255 * a)) : C(DsStyle::kBoneDim, 0.9f * a), v.trophy_text);
		y += std::round(34 * unit);
	}
	const float header_end = y;
	{ // the completed count, left
		const ImVec2 c {std::round(p0.x + pad + 125 * unit), std::round(p0.y + 128 * unit)};
		char         num[32];
		std::snprintf(num, sizeof(num), "%d/%d", v.done, v.total);
		const float ns = std::round(54 * unit), nw = DsStyle::TrackedWidth(f.display, ns, num, std::round(ns * 0.04f));
		const float a  = Smooth(0.15f, 0.55f, since);
		Glow(dl, {c.x, c.y}, 80 * unit, DsStyle::kGold, a * 0.35f);
		Head(dl, f.display, ns, {c.x - nw * 0.5f, c.y - ns * 0.62f}, num, a, std::round(ns * 0.04f), kGoldLight, DsStyle::kGold);
		const std::string lab = f.caps(v.count_label);
		ImFont*           lf  = f.title_for(lab);
		const float       ls = std::round(13 * unit), ltr = f.latin(lab) ? std::round(ls * 0.18f) : 0.0f;
		const float       lw = Head(nullptr, lf, ls, {0, 0}, lab, 1, ltr);
		Head(dl, lf, ls, {c.x - lw * 0.5f, c.y + ns * 0.42f}, lab, a * 0.9f, ltr, DsStyle::kBone, DsStyle::kBoneDim);
		DsStyle::DiamondRule(dl, c.x - 90 * unit, c.x + 90 * unit, c.y + ns * 0.42f + ls + 12 * unit, a * 0.8f, unit);
	}
	{ // the ring of the percentage, right: sparks running along the arc, the head a lit rhombus
		const float  ring = std::round(62 * unit);
		const ImVec2 c {std::round(p1.x - pad - 125 * unit), std::round(p0.y + 126 * unit)};
		const bool   full = v.total > 0 && v.done >= v.total;
		const float  a    = Smooth(0.1f, 0.5f, since);
		Glow(dl, c, ring * 1.45f, full ? DsStyle::kGoldHi : DsStyle::kSoul, a * (0.45f + 0.25f * DsStyle::Breath(tm, 1.6f)), 6);
		dl->AddCircleFilled(c, ring + 6 * unit, C(DsStyle::kInk, 0.95f * a), 64);
		dl->AddCircle(c, ring + 6 * unit, C(DsStyle::kGold, 0.55f * a), 64, std::max(1.0f, unit));
		dl->AddCircle(c, ring, C(DsStyle::kStoneHi, a), 64, 8.0f * unit);
		for (int i = 0; i < std::max(v.total, 1); i++) { // a tick per boss
			const float an = -1.5707963f + 6.2831853f * static_cast<float>(i) / static_cast<float>(std::max(v.total, 1));
			const float r0 = ring + 9 * unit, r1 = ring + 14 * unit;
			dl->AddLine({c.x + std::cos(an) * r0, c.y + std::sin(an) * r0}, {c.x + std::cos(an) * r1, c.y + std::sin(an) * r1}, C(DsStyle::kGold, 0.7f * a), std::max(1.0f, unit));
		}
		const float a0 = -1.5707963f, a1 = a0 + 6.2831853f * std::clamp(st.shown_pct / 100.0f, 0.0f, 1.0f);
		if (a1 > a0 + 0.01f) {
			dl->PathArcTo(c, ring, a0, a1, 64);
			dl->PathStroke(C(DsStyle::kGoldHi, 0.18f * a), 0, 16.0f * unit);
			const int v0 = dl->VtxBuffer.Size;
			dl->PathArcTo(c, ring, a0, a1, 64);
			dl->PathStroke(C(kGoldLight, a), 0, std::max(2.0f, 5.0f * unit));
			(void)v0;
			for (int i = 0; i < 14; i++) { // sparks running along the arc
				const float fr = std::fmod(tm * (0.18f + 0.10f * DsStyle::Hash(i * 3)) + DsStyle::Hash(i * 5), 1.0f);
				const float an = a0 + (a1 - a0) * fr, rr = ring + (DsStyle::Hash(i * 7) - 0.5f) * 8.0f * unit;
				const float k  = a * std::sin(fr * 3.14159f) * (0.6f + 0.4f * std::sin(tm * 17.0f + static_cast<float>(i)));
				const ImVec2 p {c.x + std::cos(an) * rr, c.y + std::sin(an) * rr};
				dl->AddCircleFilled(p, 4.0f * unit, C(DsStyle::kCandle, k * 0.25f), 10);
				dl->AddCircleFilled(p, 1.4f * unit, C({255, 246, 220}, k), 6);
			}
			const ImVec2 hd {c.x + std::cos(a1) * ring, c.y + std::sin(a1) * ring};
			Glow(dl, hd, 14 * unit, DsStyle::kGoldHi, a);
			DsStyle::Rhombus(dl, hd, 7 * unit, C(kGoldLight, a));
			DsStyle::Sparks(dl, hd, 6 * unit, 0.8f, a * 0.8f, tm);
		}
		if (full) DsStyle::Sparks(dl, c, ring * 1.05f, 1.0f, 0.9f * a, tm);
		char pc[16];
		std::snprintf(pc, sizeof(pc), "%d%%", static_cast<int>(std::lround(st.shown_pct)));
		const float ps = std::round(34 * unit), pw2 = f.display->CalcTextSizeA(ps, FLT_MAX, 0, pc).x;
		Head(dl, f.display, ps, {std::round(c.x - pw2 * 0.5f), std::round(c.y - ps * 0.66f)}, pc, a, 0.0f);
		const std::string lab = f.caps(v.ring_label);
		ImFont*           lf  = f.title_for(lab);
		const float       ls = std::round(11 * unit), ltr = f.latin(lab) ? std::round(ls * 0.14f) : 0.0f;
		const float       lw = Head(nullptr, lf, ls, {0, 0}, lab, 1, ltr);
		Head(dl, lf, ls, {std::round(c.x - lw * 0.5f), std::round(c.y + ps * 0.42f)}, lab, a * 0.85f, ltr);
	}
	DsStyle::DiamondRule(dl, p0.x + pad, p1.x - pad, header_end, 0.9f, unit);

	// ---- the footer's height ----
	const float fw = pw - pad * 2;
	ImFont*     hf = f.text_for(v.help);
	const float hs = std::round(16 * unit);
	const float sh = v.status.empty() ? 0.0f : f.text_for(v.status)->CalcTextSizeA(bs * 0.9f, FLT_MAX, fw, v.status.c_str()).y + 6 * unit;
	const float hh = hf->CalcTextSizeA(hs, FLT_MAX, fw, v.help.c_str()).y;
	const float footer_h = std::round(20 * unit + sh + hh + 30 * unit);

	// ---- the list: the items' heights (eased growth of the chosen row), the scroll, the plate ----
	const float row_h = std::round(76 * unit), act_h = std::round(62 * unit), grow_h = std::round(58 * unit), group_h = std::round(54 * unit);
	struct Item {
		int   row; // -1 a world's header
		int   world;
		float y, h;
	};
	std::vector<Item> items;
	float             content = 0.0f;
	int               world   = -100;
	for (int k = 0; k < n; k++) {
		const Row& r   = v.rows[static_cast<size_t>(k)];
		const bool sel = k == v.sel;
		float&     g   = st.grow[static_cast<size_t>(k)];
		g += ((sel ? 1.0f : 0.0f) - g) * std::min(1.0f, dt * 11.0f);
		if (std::fabs((sel ? 1.0f : 0.0f) - g) < 0.002f) g = sel ? 1.0f : 0.0f;
		if (opened_now) g = sel ? 1.0f : 0.0f;
		if (r.kind == 1 && r.world != world) {
			world = r.world;
			items.push_back({-1, world, content, group_h});
			content += group_h;
		}
		const float h = (r.kind == 1 ? row_h : act_h) + std::round(grow_h * Ease(g));
		items.push_back({k, r.kind == 1 ? r.world : -1, content, h});
		content += h;
	}
	const float top    = header_end + std::round(16 * unit);
	const float view_h = std::max(row_h * 2, p1.y - footer_h - top);
	float       target = st.scroll;
	float       sel_y = 0.0f, sel_h = 0.0f;
	for (size_t i = 0; i < items.size(); i++) {
		const auto& it = items[i];
		if (it.row != v.sel) continue;
		sel_y = it.y, sel_h = it.h;
		const float m  = row_h * 0.6f;
		const float up = i > 0 && items[i - 1].row < 0 ? items[i - 1].y : it.y; // its world's header in view too
		if (up < target + m) target = up - m;
		if (it.y + it.h > target + view_h - m) target = it.y + it.h - view_h + m;
	}
	target = std::clamp(target, 0.0f, std::max(0.0f, content - view_h));
	if (opened_now) st.scroll = target;
	st.scroll += (target - st.scroll) * std::min(1.0f, dt * 10.0f);
	if (std::fabs(target - st.scroll) < 0.5f) st.scroll = target;
	if (!st.plate_init || opened_now) st.plate_y = sel_y, st.plate_h = sel_h, st.plate_init = true;
	st.plate_y += (sel_y - st.plate_y) * std::min(1.0f, dt * 14.0f);
	st.plate_h += (sel_h - st.plate_h) * std::min(1.0f, dt * 14.0f);

	const float lx0 = p0.x + pad, lx1 = p1.x - pad - (content > view_h ? 14 * unit : 0.0f);
	dl->PushClipRect({p0.x + 8 * unit, top}, {p1.x - 8 * unit, top + view_h}, true);
	if (sel_h > 0.0f && v.sel >= 0 && v.sel < n && v.rows[static_cast<size_t>(v.sel)].selectable) {
		const float pa = Smooth(0.25f, 0.6f, since);
		const int   q0 = dl->VtxBuffer.Size;
		Plate(dl, {lx0 - 14 * unit, std::round(top + st.plate_y - st.scroll + 3 * unit)}, {lx1 + 14 * unit, std::round(top + st.plate_y - st.scroll + st.plate_h - 3 * unit)}, tm,
		      unit);
		Fade(dl, q0, pa);
	}
	int order = 0;
	for (const auto& it: items) {
		const float iy = std::round(top + it.y - st.scroll);
		const float in = Smooth(0.0f, 1.0f, (since - 0.22f - 0.045f * static_cast<float>(order)) / 0.40f); // one after another
		order++;
		if (iy + it.h < top - 2 || iy > top + view_h + 2) continue;
		const int v0 = dl->VtxBuffer.Size;
		if (it.row < 0) { // a world: its rune, its name, X / Y and a mini bar
			const int         w    = std::clamp(it.world, 0, 5);
			const std::string wn   = f.caps(v.world_name[w]);
			ImFont*           wf   = f.title_for(wn);
			const float       ws   = std::round(19 * unit), wtr = f.latin(wn) ? std::round(ws * 0.16f) : 0.0f;
			const float       gy   = iy + group_h - ws - 10 * unit;
			const int         wd   = v.world_done[w], wt = v.world_total[w];
			const bool        full = wt > 0 && wd >= wt;
			Medal(dl, w, {lx0 + 18 * unit, gy + ws * 0.5f}, 15 * unit, full ? 2 : wt > 0 ? 1 : 0, 0.0f, 1.0f, tm, unit);
			const float tw = Head(dl, wf, ws, {lx0 + 46 * unit, gy}, wn, 1.0f, wtr, full ? kGreenHi : kGoldLight, full ? kGreenDeep : DsStyle::kGold);
			// the count and the mini bar on the right
			const std::string wc = wt > 0 ? std::to_string(wd) + " / " + std::to_string(wt) : std::string("—");
			ImFont*           cf = f.display;
			const float       cs = std::round(18 * unit), cw = cf->CalcTextSizeA(cs, FLT_MAX, 0, wc.c_str()).x;
			const float       seg = std::round(22 * unit), sg = std::round(4 * unit), bw = wt > 0 ? seg * wt + sg * (wt - 1) : 0.0f;
			const float       bx = lx1 - bw, cx2 = bx - cw - 14 * unit;
			for (int s = 0; s < wt; s++) {
				const ImVec2 a {bx + s * (seg + sg), gy + ws * 0.5f - 3 * unit}, b {a.x + seg, a.y + 6 * unit};
				dl->AddRectFilled(a, b, C(DsStyle::kInk, 0.9f));
				if (s < wd) dl->AddRectFilledMultiColor({a.x + 1, a.y + 1}, {b.x - 1, b.y - 1}, C(kGreenHi, 1), C(kGreenHi, 1), C(kGreenDeep, 1), C(kGreenDeep, 1));
				dl->AddRect(a, b, C(DsStyle::kGold, 0.5f));
			}
			Head(dl, cf, cs, {cx2, gy + ws * 0.5f - cs * 0.62f}, wc, 1.0f, 0.0f, full ? kGreenHi : DsStyle::kBone, full ? kGreen : DsStyle::kBoneDim);
			const float lx = lx0 + 46 * unit + tw + 16 * unit, rx = cx2 - 16 * unit;
			if (rx > lx) {
				const Rgb lc = full ? kGreen : DsStyle::kGold;
				dl->AddRectFilledMultiColor({lx, gy + ws * 0.5f}, {rx, gy + ws * 0.5f + std::max(1.0f, unit)}, C(lc, 0.7f), C(lc, 0.0f), C(lc, 0.0f), C(lc, 0.7f));
				DsStyle::Rhombus(dl, {lx, gy + ws * 0.5f}, 3 * unit, C(lc, 0.9f));
			}
			Fade(dl, v0, in);
			Move(dl, v0, {0, 0}, 1.0f, {-(1.0f - Ease(in)) * 40 * unit, 0});
			continue;
		}
		const Row&  r    = v.rows[static_cast<size_t>(it.row)];
		const float g    = Ease(st.grow[static_cast<size_t>(it.row)]);
		const bool  sel  = it.row == v.sel && r.selectable;
		const float base = r.kind == 1 ? row_h : act_h;
		const float cy   = iy + base * 0.5f;
		// the card (the plate is the chosen one's)
		if (!sel) {
			dl->AddRectFilledMultiColor({lx0, iy + 4 * unit}, {lx1, iy + it.h - 4 * unit}, C(DsStyle::kStone, 0.30f), C(DsStyle::kStone, 0.30f), C(DsStyle::kInk, 0.45f),
			                            C(DsStyle::kInk, 0.45f));
			dl->AddRect({lx0, iy + 4 * unit}, {lx1, iy + it.h - 4 * unit}, C(DsStyle::kBoneDim, 0.13f), 0, 0, 1.0f);
		}
		if (r.kind == 1) {
			const Rgb sc = r.status == 2 ? kGreen : r.status == 1 ? kRed : DsStyle::kBoneDim;
			dl->AddRectFilled({lx0, iy + 4 * unit}, {lx0 + 3 * unit, iy + it.h - 4 * unit}, C(sc, r.status == 2 ? 0.85f : r.status == 1 ? 0.5f : 0.25f));
		}
		const float mx = lx0 + std::round(46 * unit), mr = std::round((r.kind == 1 ? 26 : 22) * unit);
		Medal(dl, r.kind == 1 ? r.world : 10 + r.icon, {mx, cy}, mr, r.kind == 1 ? r.status : 3, sel ? 1.0f : 0.0f, 1.0f, tm, unit);
		const float nx = lx0 + std::round(92 * unit);
		ImFont*     nf = f.text_for(r.name);
		const float ns = std::round((r.kind == 1 ? 26 : 23) * unit);
		const ImU32 nc = sel ? C(kGoldLight, 1) : r.kind == 1 && r.status == 0 ? C(DsStyle::kBoneDim, 0.75f) : C(DsStyle::kBone, 0.96f);
		float       right = lx1 - 10 * unit; // where the name must stop
		if (r.kind == 1) {
			// the state on the right: a badge
			const std::string tag = f.caps(r.status == 2 ? v.tag_done : r.status == 1 ? v.tag_todo : v.tag_none);
			ImFont*           tf  = f.title_for(tag);
			const float       ts = std::round(15 * unit), ttr = f.latin(tag) ? std::round(ts * 0.14f) : 0.0f;
			const float       tw = Head(nullptr, tf, ts, {0, 0}, tag, 1, ttr);
			const float       chk = r.status == 2 ? 26 * unit : 0.0f;
			const float       bw = std::round(tw + 36 * unit + chk), bh = std::round(32 * unit);
			const ImVec2      b0 {std::round(lx1 - 14 * unit - bw), std::round(cy - bh * 0.5f)}, b1 {b0.x + bw, b0.y + bh};
			right = b0.x - 14 * unit;
			if (r.status == 2) {
				const float br = 0.75f + 0.25f * DsStyle::Breath(tm, 1.8f, static_cast<float>(it.row));
				for (int k = 3; k >= 1; k--) {
					const float e = static_cast<float>(k) * 3.0f * unit;
					dl->AddRectFilled({b0.x - e, b0.y - e}, {b1.x + e, b1.y + e}, C(kGreen, 0.05f * br), bh * 0.5f + e);
				}
				dl->AddRectFilledMultiColor(b0, b1, C({30, 84, 48}, 0.9f), C({30, 84, 48}, 0.9f), C({12, 40, 22}, 0.9f), C({12, 40, 22}, 0.9f));
				dl->AddRect(b0, b1, C(kGreen, 0.85f), 0, 0, std::max(1.0f, unit));
				const float p = Smooth(0.0f, 1.0f, (since - 0.45f - 0.045f * static_cast<float>(order)) / 0.45f);
				Check(dl, {b0.x + 18 * unit, cy}, 9 * unit, p, C(kGreenHi, 1), C(kGreen, 0.25f), std::max(1.5f, 2.6f * unit));
				Head(dl, tf, ts, {b0.x + 18 * unit + chk, cy - ts * 0.58f}, tag, 1.0f, ttr, kGreenHi, kGreen);
				// a shimmer crossing the badge every 4 s
				const float sc = std::fmod(tm * 0.25f + static_cast<float>(it.row) * 0.13f, 1.0f) * 2.0f - 0.5f;
				if (sc > 0.0f && sc < 1.0f) {
					const float sx = b0.x + bw * sc, sw2 = 18 * unit;
					dl->AddRectFilledMultiColor({std::max(b0.x, sx - sw2), b0.y + 1}, {sx, b1.y - 1}, C({255, 255, 255}, 0), C({255, 255, 255}, 0.16f),
					                            C({255, 255, 255}, 0.16f), C({255, 255, 255}, 0));
					dl->AddRectFilledMultiColor({sx, b0.y + 1}, {std::min(b1.x, sx + sw2), b1.y - 1}, C({255, 255, 255}, 0.16f), C({255, 255, 255}, 0),
					                            C({255, 255, 255}, 0), C({255, 255, 255}, 0.16f));
				}
			} else if (r.status == 1) {
				const float br = 0.55f + 0.45f * DsStyle::Breath(tm, 1.3f, static_cast<float>(it.row) * 0.7f);
				dl->AddRectFilled({b0.x - 3 * unit, b0.y - 3 * unit}, {b1.x + 3 * unit, b1.y + 3 * unit}, C(kRed, 0.05f * br), bh * 0.5f);
				dl->AddRectFilledMultiColor(b0, b1, C({70, 18, 14}, 0.75f), C({70, 18, 14}, 0.75f), C({34, 8, 6}, 0.8f), C({34, 8, 6}, 0.8f));
				dl->AddRect(b0, b1, C(kRed, 0.35f + 0.35f * br), 0, 0, std::max(1.0f, unit));
				Head(dl, tf, ts, {b0.x + 18 * unit, cy - ts * 0.58f}, tag, 0.75f + 0.25f * br, ttr, kRedHi, kRedDeep);
			} else {
				dl->AddRect(b0, b1, C(DsStyle::kBoneDim, 0.35f), 0, 0, std::max(1.0f, unit));
				DsStyle::TrackedText(dl, tf, ts, {b0.x + 18 * unit, cy - ts * 0.58f}, C(DsStyle::kBoneDim, 0.7f), tag.c_str(), ttr);
			}
			// the name, and under it the reward's level (four rhombi) and what it is
			Ink(dl, nf, ns, {nx, iy + 10 * unit}, nc, r.name);
			const float sy = iy + 10 * unit + ns + 6 * unit;
			for (int t = 0; t < 4; t++) {
				const ImVec2 rc {nx + 5 * unit + static_cast<float>(t) * 11 * unit, sy + 7 * unit};
				if (t < r.tier) DsStyle::Rhombus(dl, rc, 4 * unit, C(r.status == 0 ? DsStyle::kBoneDim : DsStyle::kGoldHi, 0.95f));
				else DsStyle::Rhombus(dl, rc, 4 * unit, C(DsStyle::kGold, 0.40f), false);
			}
			std::string line = r.tier_text;
			if (!r.note.empty()) line += "  ·  " + r.note;
			ImFont* lf = f.text_for(line);
			dl->PushClipRect({nx, iy}, {right, iy + it.h}, true);
			Ink(dl, lf, std::round(16 * unit), {nx + 52 * unit, sy}, C(DsStyle::kBoneDim, 0.9f), line);
			dl->PopClipRect();
		} else {
			Ink(dl, nf, ns, {nx, cy - ns * 0.55f}, nc, r.name);
		}
		// the details of the chosen row (opening with it)
		if (g > 0.01f) {
			const float dy = iy + base;
			dl->PushClipRect({lx0, dy}, {lx1, iy + it.h - 4 * unit}, true);
			const int d0 = dl->VtxBuffer.Size;
			dl->AddRectFilledMultiColor({nx, dy + 2 * unit}, {lx1 - 20 * unit, dy + 3 * unit}, C(DsStyle::kGold, 0.6f), C(DsStyle::kGold, 0.0f), C(DsStyle::kGold, 0.0f),
			                            C(DsStyle::kGold, 0.6f));
			const float ly = dy + 16 * unit, ls = std::round(17 * unit);
			float       x  = nx;
			if (r.kind == 1) {
				const std::string lab = f.caps(v.reward);
				ImFont*           lf  = f.title_for(lab);
				const float       lsz = std::round(13 * unit), ltr = f.latin(lab) ? std::round(lsz * 0.16f) : 0.0f;
				x += Head(dl, lf, lsz, {x, ly + 3 * unit}, lab, 1.0f, ltr) + 12 * unit;
				Ink(dl, f.text_for(r.tier_text), ls, {x, ly}, C(DsStyle::kBone, 0.95f), r.tier_text);
				x += f.text_for(r.tier_text)->CalcTextSizeA(ls, FLT_MAX, 0, r.tier_text.c_str()).x + 30 * unit;
				// the souls: a soul orb
				const ImVec2 oc {x + 8 * unit, ly + ls * 0.55f};
				Glow(dl, oc, 14 * unit, DsStyle::kSoul, 0.9f);
				dl->AddCircleFilled(oc, 6 * unit, C(DsStyle::kSoul, 0.95f), 16);
				dl->AddCircleFilled({oc.x - 2 * unit, oc.y - 2 * unit}, 2.5f * unit, C({255, 255, 255}, 0.9f), 10);
				Ink(dl, f.text_for(v.souls), ls, {x + 22 * unit, ly}, C({214, 228, 255}, 0.95f), v.souls);
			}
			// right: enter / confirm / not counted
			const std::string& act = r.confirm ? v.confirm : r.selectable ? v.enter : v.not_counted;
			ImFont*            af  = f.text_for(act);
			const float        aw  = af->CalcTextSizeA(ls, FLT_MAX, 0, act.c_str()).x;
			const float        ax  = std::max(x + 60 * unit, lx1 - 44 * unit - aw);
			const ImU32 ac = r.confirm ? C(kGoldLight, 0.6f + 0.4f * DsStyle::Breath(tm, 6.0f)) : r.selectable ? C(DsStyle::kGoldHi, 0.95f) : C(DsStyle::kBoneDim, 0.8f);
			if (r.selectable) DsStyle::Rhombus(dl, {ax - 12 * unit, ly + ls * 0.55f}, 4 * unit, ac);
			Ink(dl, af, ls, {ax, ly}, ac, act);
			Fade(dl, d0, Smooth(0.35f, 1.0f, g));
			dl->PopClipRect();
		}
		// the row: in one after another (sliding from the left, fading in); the chosen one a little larger
		Fade(dl, v0, in);
		Move(dl, v0, {lx0, cy}, 1.0f + 0.02f * g, {-(1.0f - Ease(in)) * 50 * unit, 0});
	}
	dl->PopClipRect();
	if (content > view_h + 1) { // more above / below: a fade and a gold rhombus; the bar on the right
		const ImU32 k0 = C({8, 9, 12}, 0.0f), k1 = C({8, 9, 12}, 0.92f);
		if (st.scroll > 1) {
			dl->AddRectFilledMultiColor({p0.x + 12 * unit, top}, {p1.x - 12 * unit, top + 28 * unit}, k1, k1, k0, k0);
			DsStyle::Rhombus(dl, {cx, top + 7 * unit}, 5 * unit, C(DsStyle::kGoldHi, 0.6f + 0.4f * DsStyle::Breath(tm, 3.0f)));
		}
		if (st.scroll < content - view_h - 1) {
			dl->AddRectFilledMultiColor({p0.x + 12 * unit, top + view_h - 28 * unit}, {p1.x - 12 * unit, top + view_h}, k0, k0, k1, k1);
			DsStyle::Rhombus(dl, {cx, top + view_h - 7 * unit}, 5 * unit, C(DsStyle::kGoldHi, 0.6f + 0.4f * DsStyle::Breath(tm, 3.0f)));
		}
		const float bx = p1.x - pad + 4 * unit, th = std::max(30 * unit, view_h * view_h / content);
		const float ty = top + (view_h - th) * (st.scroll / std::max(1.0f, content - view_h));
		dl->AddRectFilled({bx, top}, {bx + 4 * unit, top + view_h}, C(DsStyle::kBoneDim, 0.15f), 2 * unit);
		dl->AddRectFilled({bx, ty}, {bx + 4 * unit, ty + th}, C(DsStyle::kGold, 0.85f), 2 * unit);
		DsStyle::Rhombus(dl, {bx + 2 * unit, ty + th * 0.5f}, 4 * unit, C(kGoldLight, 0.9f));
	}

	// ---- the footer ----
	y = top + view_h + 8 * unit;
	DsStyle::DiamondRule(dl, p0.x + pad, p1.x - pad, y, 0.7f, unit);
	y += 18 * unit;
	if (!v.status.empty()) {
		ImFont*      sf = f.text_for(v.status);
		const ImVec2 sz = sf->CalcTextSizeA(bs * 0.9f, FLT_MAX, fw, v.status.c_str());
		Ink(dl, sf, bs * 0.9f, {std::round(cx - sz.x * 0.5f), y}, C(kGoldLight, 0.95f), v.status, fw);
		y += sh;
	}
	{
		const ImVec2 sz = hf->CalcTextSizeA(hs, FLT_MAX, fw, v.help.c_str());
		Ink(dl, hf, hs, {std::round(cx - sz.x * 0.5f), y}, C(DsStyle::kBoneDim, 0.9f), v.help, fw);
	}
	// the opening / closing: a zoom 94 % -> 100 % and a fade, a short rise
	if (vis < 0.999f) {
		const float e = Ease(vis);
		Move(dl, first, {cx, (p0.y + p1.y) * 0.5f}, 0.94f + 0.06f * e, {0, (1.0f - e) * 18.0f * unit});
		Fade(dl, first, e);
	}
}

} // namespace DsBossRushUi
