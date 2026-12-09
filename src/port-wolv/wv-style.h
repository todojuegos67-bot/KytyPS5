#ifndef EMULATOR_SRC_PORT_WOLV_WV_STYLE_H_
#define EMULATOR_SRC_PORT_WOLV_WV_STYLE_H_

// Marvel's Wolverine PC port: the look of the launcher and the F1 menu, all in one place (colors, fonts, background).
// Black, Wolverine yellow / amber, steel, red accents; claw marks drawn by code. No logos, characters or game art.

#include "imgui.h"

#include <algorithm>
#include <cmath>

namespace Port::Style {

// ---- Colors (RGBA 0..1) ----
inline constexpr ImVec4 kBlack      {0.035f, 0.035f, 0.040f, 1.00f};
inline constexpr ImVec4 kPanel      {0.070f, 0.072f, 0.080f, 0.92f};
inline constexpr ImVec4 kPanelLight {0.120f, 0.124f, 0.135f, 0.95f};
inline constexpr ImVec4 kSteel      {0.560f, 0.600f, 0.650f, 1.00f};
inline constexpr ImVec4 kSteelDark  {0.240f, 0.255f, 0.280f, 1.00f};
inline constexpr ImVec4 kAmber      {0.980f, 0.760f, 0.090f, 1.00f}; // Wolverine yellow
inline constexpr ImVec4 kAmberDim   {0.700f, 0.520f, 0.050f, 1.00f};
inline constexpr ImVec4 kRed        {0.780f, 0.110f, 0.090f, 1.00f};
inline constexpr ImVec4 kText       {0.920f, 0.925f, 0.930f, 1.00f};
inline constexpr ImVec4 kTextDim    {0.580f, 0.600f, 0.630f, 1.00f};
inline constexpr ImVec4 kDisabled   {0.380f, 0.390f, 0.410f, 1.00f};

// ---- Background ----
// An image the player puts next to Wolverine.exe (optional); without it, the gradient + claw marks below.
inline constexpr const char* kBackgroundImage = "fondo-wolverine.jpg";
inline constexpr ImVec4      kBgTop    {0.090f, 0.085f, 0.075f, 1.0f};
inline constexpr ImVec4      kBgBottom {0.015f, 0.015f, 0.020f, 1.0f};
inline constexpr ImVec4      kBgGlow   {0.980f, 0.700f, 0.080f, 0.10f}; // amber glow, top right

// ---- Fonts (Windows fonts folder; the first that exists, else ImGui's own) ----
inline constexpr const char* kFontText[]  = {"segoeui.ttf", "arial.ttf"};
inline constexpr const char* kFontSemi[]  = {"seguisb.ttf", "segoeuib.ttf", "arialbd.ttf"};           // buttons, labels
inline constexpr const char* kFontTitle[] = {"bahnschrift.ttf", "segoeuib.ttf", "arialbd.ttf"}; // industrial, not gothic
inline constexpr float       kFontTextSize  = 20.0f;
inline constexpr float       kFontTitleSize = 54.0f;

// ---- Texts ----
inline constexpr const char* kTitle    = "MARVEL'S WOLVERINE";
inline constexpr const char* kSubtitle = "PC";
inline constexpr const char* kWindowTitle = "Marvel's Wolverine PC";

inline ImU32 Col(const ImVec4& c, float alpha_mul = 1.0f) {
	return ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, c.w * alpha_mul));
}

// Three claw slashes (tapered quads) from `from` along `dir`, `len` long, `gap` apart.
inline void DrawClaws(ImDrawList* dl, ImVec2 from, ImVec2 dir, float len, float gap, float width, ImU32 color) {
	const float n = std::sqrt(dir.x * dir.x + dir.y * dir.y);
	if (n <= 0.0f) return;
	const ImVec2 d {dir.x / n, dir.y / n};
	const ImVec2 perp {-d.y, d.x};
	for (int i = -1; i <= 1; i++) {
		const float  l = len * (i == 0 ? 1.0f : 0.86f);
		const ImVec2 a {from.x + perp.x * gap * i + d.x * (i == 0 ? 0.0f : len * 0.06f), from.y + perp.y * gap * i + d.y * (i == 0 ? 0.0f : len * 0.06f)};
		const ImVec2 mid {a.x + d.x * l * 0.45f, a.y + d.y * l * 0.45f};
		const ImVec2 b {a.x + d.x * l, a.y + d.y * l};
		const float  w = width * (i == 0 ? 1.0f : 0.8f);
		dl->AddQuadFilled(a, ImVec2(mid.x + perp.x * w, mid.y + perp.y * w), b, ImVec2(mid.x - perp.x * w, mid.y - perp.y * w), color);
	}
}

// The code-drawn background: vertical gradient, an amber glow, a red edge line, faint claw marks.
inline void DrawBackground(ImDrawList* dl, ImVec2 p0, ImVec2 p1) {
	dl->AddRectFilledMultiColor(p0, p1, Col(kBgTop), Col(kBgTop), Col(kBgBottom), Col(kBgBottom));
	const float w = p1.x - p0.x, h = p1.y - p0.y;
	for (int i = 0; i < 6; i++) {
		dl->AddCircleFilled(ImVec2(p1.x - w * 0.12f, p0.y + h * 0.18f), w * (0.10f + 0.07f * i), Col(kBgGlow, 0.35f), 64);
	}
	DrawClaws(dl, ImVec2(p0.x + w * 0.58f, p0.y + h * 0.10f), ImVec2(0.42f, 1.0f), h * 0.80f, w * 0.045f, w * 0.006f, Col(kSteel, 0.10f));
	DrawClaws(dl, ImVec2(p0.x + w * 0.60f, p0.y + h * 0.12f), ImVec2(0.42f, 1.0f), h * 0.76f, w * 0.045f, w * 0.0025f, Col(kAmber, 0.18f));
	dl->AddRectFilled(ImVec2(p0.x, p1.y - 4.0f), p1, Col(kRed, 0.85f));
}

// ImGui colors of both menus.
inline void Apply(ImGuiStyle& s) {
	ImGui::StyleColorsDark(&s);
	s.WindowRounding = 2.0f;
	s.FrameRounding  = 2.0f;
	s.GrabRounding   = 2.0f;
	s.TabRounding    = 2.0f;
	s.WindowBorderSize = 1.0f;
	s.FramePadding   = ImVec2(10.0f, 6.0f);
	s.ItemSpacing    = ImVec2(10.0f, 8.0f);
	ImVec4* c = s.Colors;
	c[ImGuiCol_Text]            = kText;
	c[ImGuiCol_TextDisabled]    = kDisabled;
	c[ImGuiCol_WindowBg]        = kPanel;
	c[ImGuiCol_ChildBg]         = ImVec4(0, 0, 0, 0);
	c[ImGuiCol_PopupBg]         = kPanelLight;
	c[ImGuiCol_Border]          = kSteelDark;
	c[ImGuiCol_FrameBg]         = kPanelLight;
	c[ImGuiCol_FrameBgHovered]  = ImVec4(kAmberDim.x, kAmberDim.y, kAmberDim.z, 0.35f);
	c[ImGuiCol_FrameBgActive]   = ImVec4(kAmber.x, kAmber.y, kAmber.z, 0.45f);
	c[ImGuiCol_Button]          = kPanelLight;
	c[ImGuiCol_ButtonHovered]   = ImVec4(kAmberDim.x, kAmberDim.y, kAmberDim.z, 0.70f);
	c[ImGuiCol_ButtonActive]    = kAmber;
	c[ImGuiCol_Header]          = ImVec4(kAmberDim.x, kAmberDim.y, kAmberDim.z, 0.45f);
	c[ImGuiCol_HeaderHovered]   = ImVec4(kAmber.x, kAmber.y, kAmber.z, 0.55f);
	c[ImGuiCol_HeaderActive]    = kAmber;
	c[ImGuiCol_Tab]             = kPanelLight;
	c[ImGuiCol_TabHovered]      = ImVec4(kAmber.x, kAmber.y, kAmber.z, 0.60f);
	c[ImGuiCol_TabSelected]     = kAmberDim;
	c[ImGuiCol_CheckMark]       = kAmber;
	c[ImGuiCol_SliderGrab]      = kAmberDim;
	c[ImGuiCol_SliderGrabActive] = kAmber;
	c[ImGuiCol_Separator]       = kSteelDark;
	c[ImGuiCol_PlotHistogram]   = kAmber;
	c[ImGuiCol_NavCursor]       = ImVec4(0, 0, 0, 0); // the menus draw their own focus (animated)
	c[ImGuiCol_ScrollbarBg]     = ImVec4(0, 0, 0, 0);
	c[ImGuiCol_ScrollbarGrab]   = kSteelDark;
}

// =====================================================================================================================
// Animation and drawing helpers of both menus (launcher and F1). All stateless: a pure function of the time, so they
// cost nothing when not drawn and keep no memory.
// =====================================================================================================================

inline float Clamp01(float t) {
	return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
}
inline float EaseOut(float t) { // cubic
	t = Clamp01(t);
	return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
}
inline float EaseInOut(float t) {
	t = Clamp01(t);
	return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
}
inline float Lerp(float a, float b, float t) {
	return a + (b - a) * t;
}
inline ImVec4 Mix(const ImVec4& a, const ImVec4& b, float t) {
	return ImVec4(Lerp(a.x, b.x, t), Lerp(a.y, b.y, t), Lerp(a.z, b.z, t), Lerp(a.w, b.w, t));
}
inline float Hash01(unsigned int s) {
	s ^= s >> 16;
	s *= 0x7feb352dU;
	s ^= s >> 15;
	s *= 0x846ca68bU;
	s ^= s >> 16;
	return static_cast<float>(s & 0xFFFFFFu) / 16777215.0f;
}

// A plate with chamfered corners (top-left and bottom-right cut, like a forged steel tag).
inline void ChamferPath(ImDrawList* dl, ImVec2 a, ImVec2 b, float cut) {
	dl->PathLineTo(ImVec2(a.x + cut, a.y));
	dl->PathLineTo(ImVec2(b.x, a.y));
	dl->PathLineTo(ImVec2(b.x, b.y - cut));
	dl->PathLineTo(ImVec2(b.x - cut, b.y));
	dl->PathLineTo(ImVec2(a.x, b.y));
	dl->PathLineTo(ImVec2(a.x, a.y + cut));
}
inline void ChamferFill(ImDrawList* dl, ImVec2 a, ImVec2 b, float cut, ImU32 col) {
	ChamferPath(dl, a, b, cut);
	dl->PathFillConvex(col);
}
inline void ChamferStroke(ImDrawList* dl, ImVec2 a, ImVec2 b, float cut, ImU32 col, float thick) {
	ChamferPath(dl, a, b, cut);
	dl->PathStroke(col, ImDrawFlags_Closed, thick);
}

// Brushed dark steel panel: gradient body, fine horizontal grain, amber top edge, steel border.
inline void SteelPanel(ImDrawList* dl, ImVec2 a, ImVec2 b, float alpha, float unit) {
	const float cut = 14.0f * unit;
	ChamferFill(dl, a, b, cut, Col(ImVec4(0.045f, 0.046f, 0.052f, 0.90f), alpha));
	dl->PushClipRect(a, b, true);
	dl->AddRectFilledMultiColor(a, ImVec2(b.x, a.y + (b.y - a.y) * 0.45f), Col(kSteel, 0.07f * alpha), Col(kSteel, 0.03f * alpha),
	                            Col(kSteel, 0.0f), Col(kSteel, 0.0f));
	const float step = std::max(3.0f, 4.0f * unit);
	int         i    = 0;
	for (float y = a.y + step; y < b.y; y += step, i++)
		dl->AddLine(ImVec2(a.x, y), ImVec2(b.x, y), Col(kSteel, (0.012f + 0.014f * Hash01(static_cast<unsigned>(i) * 977u)) * alpha), 1.0f);
	dl->PopClipRect();
	ChamferStroke(dl, a, b, cut, Col(kSteelDark, 0.9f * alpha), std::max(1.0f, unit));
	dl->AddRectFilled(ImVec2(a.x + cut, a.y), ImVec2(a.x + (b.x - a.x) * 0.45f, a.y + std::max(2.0f, 3.0f * unit)), Col(kAmber, alpha));
	dl->AddRectFilledMultiColor(ImVec2(a.x + (b.x - a.x) * 0.45f, a.y), ImVec2(b.x, a.y + std::max(2.0f, 3.0f * unit)), Col(kAmber, alpha),
	                            Col(kAmber, 0.0f), Col(kAmber, 0.0f), Col(kAmber, alpha));
}

// Three claw slashes that are being drawn: `progress` 0..1 grows them from their start along `dir`.
inline void ClawSlash(ImDrawList* dl, ImVec2 from, ImVec2 dir, float len, float gap, float width, float progress, ImU32 color) {
	progress = Clamp01(progress);
	if (progress <= 0.001f) return;
	const float n = std::sqrt(dir.x * dir.x + dir.y * dir.y);
	if (n <= 0.0f) return;
	const ImVec2 d {dir.x / n, dir.y / n};
	const ImVec2 perp {-d.y, d.x};
	for (int i = -1; i <= 1; i++) {
		// the outer claws follow the middle one slightly late
		const float  p = Clamp01(progress * 1.15f - (i == 0 ? 0.0f : 0.15f));
		const float  l = len * (i == 0 ? 1.0f : 0.84f) * EaseOut(p);
		const ImVec2 a {from.x + perp.x * gap * i + d.x * (i == 0 ? 0.0f : len * 0.07f), from.y + perp.y * gap * i + d.y * (i == 0 ? 0.0f : len * 0.07f)};
		const ImVec2 mid {a.x + d.x * l * 0.42f, a.y + d.y * l * 0.42f};
		const ImVec2 b {a.x + d.x * l, a.y + d.y * l};
		const float  w = width * (i == 0 ? 1.0f : 0.8f);
		dl->AddQuadFilled(a, ImVec2(mid.x + perp.x * w, mid.y + perp.y * w), b, ImVec2(mid.x - perp.x * w, mid.y - perp.y * w), color);
	}
}

// Metal sparks (short hot streaks flying up and falling, white -> amber -> red) and slow steel dust.
// Stateless: every particle is a function of its seed and the time.
inline void Sparks(ImDrawList* dl, ImVec2 a, ImVec2 b, float alpha, float time, float unit, int sparks = 34, int dust = 60) {
	if (alpha <= 0.01f) return;
	const float W = b.x - a.x, H = b.y - a.y;
	for (int i = 0; i < dust; i++) {
		const unsigned s  = 0x51u + static_cast<unsigned>(i) * 131u;
		const float    z  = Hash01(s);
		const float    sp = 0.3f + 0.7f * z;
		float          x  = Hash01(s + 1) * W + time * (4.0f + 8.0f * Hash01(s + 2)) * sp * unit + std::sin(time * 0.3f + z * 6.28f) * 14.0f * unit;
		float          y  = Hash01(s + 3) * H - time * (3.0f + 7.0f * Hash01(s + 4)) * sp * unit;
		x                 = std::fmod(x, W);
		y                 = std::fmod(y, H);
		if (x < 0) x += W;
		if (y < 0) y += H;
		const float r  = (0.8f + 2.2f * z * z) * unit;
		const float al = (0.06f + 0.16f * z) * alpha * (0.85f + 0.15f * std::sin(time * 0.7f + z * 20.0f));
		dl->AddCircleFilled(ImVec2(a.x + x, a.y + y), r, Col(Mix(kSteel, kAmber, Hash01(s + 5) < 0.2f ? 0.6f : 0.0f), al), 8);
	}
	for (int i = 0; i < sparks; i++) {
		const unsigned s      = 0x9E37u + static_cast<unsigned>(i) * 7919u;
		const float    period = 2.2f + 2.6f * Hash01(s);
		const float    cycle  = time / period + Hash01(s + 1);
		const float    ph     = cycle - std::floor(cycle);
		const unsigned gen    = static_cast<unsigned>(std::floor(cycle));
		// a new origin every cycle: sparks come from the lower part of the area, burst up and arc down
		const float x0 = a.x + W * Hash01(s + gen * 31u + 2u);
		const float y0 = a.y + H * (0.70f + 0.30f * Hash01(s + gen * 31u + 3u));
		const float vx = (Hash01(s + gen * 31u + 4u) - 0.5f) * 260.0f * unit;
		const float vy = -(160.0f + 260.0f * Hash01(s + gen * 31u + 5u)) * unit;
		const float g  = 330.0f * unit;
		const float t  = ph * period * 0.55f;
		if (ph > 0.55f) continue; // the rest of the cycle: waiting
		const ImVec2 p {x0 + vx * t, y0 + vy * t + 0.5f * g * t * t};
		const float  dt = 0.035f;
		const ImVec2 q {p.x - vx * dt, p.y - (vy + g * t) * dt};
		const float  life = ph / 0.55f;
		const float  al   = alpha * std::pow(1.0f - life, 1.4f) * 0.9f;
		const ImVec4 hot  = life < 0.3f ? Mix(ImVec4(1.0f, 0.97f, 0.85f, 1.0f), kAmber, life / 0.3f) : Mix(kAmber, kRed, (life - 0.3f) / 0.7f);
		dl->AddLine(q, p, Col(hot, al), std::max(1.0f, 1.6f * unit));
		dl->AddCircleFilled(p, std::max(1.0f, 1.3f * unit), Col(ImVec4(1.0f, 0.95f, 0.8f, 1.0f), al), 6);
	}
}

// A glint that runs along [a, b] (p 0..1), for borders and bars.
inline void Glint(ImDrawList* dl, ImVec2 a, ImVec2 b, float p, float alpha, float thick) {
	if (p <= 0.0f || p >= 1.0f || alpha <= 0.01f) return;
	const ImVec2 c {Lerp(a.x, b.x, p), Lerp(a.y, b.y, p)};
	const float  w = 0.12f;
	const ImVec2 c0 {Lerp(a.x, b.x, std::max(0.0f, p - w)), Lerp(a.y, b.y, std::max(0.0f, p - w))};
	dl->AddLine(c0, c, Col(ImVec4(1.0f, 0.92f, 0.6f, 1.0f), alpha * 0.8f), thick);
	dl->AddCircleFilled(c, thick * 1.6f, Col(ImVec4(1.0f, 0.97f, 0.85f, 1.0f), alpha), 10);
}

// The animated code-drawn background (without fondo-wolverine.jpg): DrawBackground + slow glints on the claw marks.
inline void DrawBackgroundAnimated(ImDrawList* dl, ImVec2 p0, ImVec2 p1, float time) {
	DrawBackground(dl, p0, p1);
	const float w = p1.x - p0.x, h = p1.y - p0.y;
	const float p = std::fmod(time / 5.0f, 1.0f) * 1.6f - 0.3f;
	for (int i = -1; i <= 1; i++) {
		const ImVec2 d {0.42f, 1.0f};
		const float  n = std::sqrt(d.x * d.x + d.y * d.y);
		const ImVec2 u {d.x / n, d.y / n}, perp {-u.y, u.x};
		const ImVec2 a {p0.x + w * 0.60f + perp.x * w * 0.045f * i, p0.y + h * 0.12f + perp.y * w * 0.045f * i};
		const ImVec2 b {a.x + u.x * h * 0.76f, a.y + u.y * h * 0.76f};
		Glint(dl, a, b, p - 0.08f * i, 0.35f, std::max(1.0f, w * 0.0012f));
	}
}

} // namespace Port::Style

#endif // EMULATOR_SRC_PORT_WOLV_WV_STYLE_H_
