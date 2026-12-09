#ifndef EMULATOR_SRC_PORT_WOLV_WV_STYLE_H_
#define EMULATOR_SRC_PORT_WOLV_WV_STYLE_H_

// Marvel's Wolverine PC port: the look of the launcher and the F1 menu, all in one place (colors, fonts, background).
// Black, Wolverine yellow / amber, steel, red accents; claw marks drawn by code. No logos, characters or game art.

#include "imgui.h"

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
	c[ImGuiCol_NavCursor]       = kRed;
}

} // namespace Port::Style

#endif // EMULATOR_SRC_PORT_WOLV_WV_STYLE_H_
