// (iconos-xbox) Los simbolos de los botones del juego al estilo de un mando Xbox (A/B/X/Y de colores, LB/RB, LT/RT,
// LS/RS, Menu, View), sin tocar el codigo del juego: se sustituyen las texturas que el juego ya carga. Header-only;
// lo incluyen kernel/fileSystem.cpp y libs/libAmpr.cpp (lecturas de archivos), port/ds-i18n.cpp (los textos del port)
// y graphics/presentation/window/window.cpp (que tipo de mando hay).
//
// [Ghidra, eboot 01.007.000; archivos del juego del usuario]
// * Todos los iconos de botones del juego (avisos, menus, tutoriales, carteles de ayuda, iconos dentro del texto) son
//   UNA textura por boton: ui/scripts/_cmn/uiglobal.cgpr tiene GlobalHandler/ButtonIcon_<X|Circle|Square|Triangle|L1|
//   ...|TouchPad_SwipeRight> (24 nodos), cada uno UI/Element 32 x 32 + UIBehavior/Quad con Const_texture
//   "$/ui/textures/buttonicons/****/ps4_<boton>.ctxr" (**** = _ps5). Los textos los insertan con etiquetas
//   "#e<hash>#" (text/common/_cmn/ui.global.ctxt: UI_BUTTON_CODE_PS4_*, p. ej. ...CROSS = #e3751945857#) que apuntan a
//   esos nodos: no hay glifos privados en la fuente (menu-default.cfon) ni un juego de iconos alternativo.
// * Cargador: FUN_00aa4220 registra el recurso "Texture" (etiqueta 'TXTR', extension 'ctxr' 0x63747872) con
//   FUN_00aa43b0 / FUN_00aa4500 (alta / baja en el gestor de texturas, _DAT_02f6a138); el contenido va tal cual a la GPU.
// * ps4_*.ctxr (los 24 iguales salvo los pixeles, 131149 bytes): 65 bytes de cabecera (descriptor de imagen GFX10 en
//   +0x21: formato 130 = 8_8_8_8 sRGB, 128 x 128, 8 mips, SW_64KB_S, tipo 2D), 131072 bytes de datos y 12 de cola
//   ("RTXT..."). Datos: bloque de 64 KiB con la cola de mips (mip 1..7 en +0x8000, +0x4000, +0x2000, +0x1000, +0x800,
//   +0x600, +0x500: la tabla de AddrLib en unidades de 256 B) y despues el mip 0 (64 KiB). Mosaico "standard" de 64 KiB
//   para 4 bytes (gpu_tiler_standard64.inc). Alfa premultiplicado en sRGB (blanco en un borde: 16,16,16,16).
// Aqui: la misma cabecera y cola, y los pixeles de iconos dibujados por el port (originales, estilo generico de mando
// Xbox; sin arte de Microsoft) con el mismo tamano, margenes y suavizado que los originales. Las cruceta (dpad) se
// quedan como estan (son iguales en los dos mandos).
// Opcion: KYTY_BUTTON_ICONS = auto (por defecto: Xbox si el mando abierto no es de PlayStation), playstation, xbox
// (settings.ini iconos_botones). El estilo se fija la primera vez que el juego lee un icono (los carga una vez).
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace ButtonIcons {

constexpr int kPs = 1, kXbox = 2;
inline std::atomic<int> g_pad_kind {0}; // el ultimo mando abierto: 0 ninguno, kPs PlayStation, kXbox otro (XInput, Xbox...)
inline std::atomic<int> g_latched {0};  // el estilo con el que el juego cargo sus iconos (0: aun no)

// settings.ini iconos_botones -> KYTY_BUTTON_ICONS: auto (0), playstation (kPs), xbox (kXbox).
inline int ParseStyle(const char* v) {
	if (v == nullptr) return 0;
	const std::string s(v);
	if (s == "xbox") return kXbox;
	if (s == "playstation" || s == "ps") return kPs;
	return 0;
}
// (Read each time until the icons are loaded: the launcher sets it in this same process just before the game starts.)
inline int Forced() { return ParseStyle(std::getenv("KYTY_BUTTON_ICONS")); }
// Xbox o PlayStation ahora: forzado; si no, el de los iconos ya cargados; si no, el mando conectado.
inline bool UseXbox() {
	if (const int l = g_latched.load(std::memory_order_relaxed); l != 0) return l == kXbox;
	if (const int f = Forced(); f != 0) return f == kXbox;
	return g_pad_kind.load(std::memory_order_relaxed) == kXbox;
}

namespace Detail {

constexpr int    kSide = 128, kHeader = 65, kData = 131072, kTrailer = 12, kFileSize = kHeader + kData + kTrailer;
constexpr int    kMips = 8;
constexpr int    kTailOffsets[kMips] = {0x10000, 0x8000, 0x4000, 0x2000, 0x1000, 0x800, 0x600, 0x500};
// The header and trailer of every ps4_*.ctxr of 01.007.000 (checked: the 24 files are identical there).
constexpr uint8_t kHeaderBytes[kHeader] = {
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x08, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0xc8, 0x1f, 0xc0, 0x1f,
    0x80, 0xac, 0x0f, 0x97, 0x90, 0x00, 0x00, 0x00, 0x00, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
constexpr uint8_t kTrailerBytes[kTrailer] = {0x52, 0x54, 0x58, 0x54, 0x6e, 0x00, 0x00, 0x01, 0x41, 0x00, 0x02, 0x00};

inline uint32_t Swizzle64(uint32_t x, uint32_t y) { // standard 64 KiB, 4-byte elements (gpu_tiler_standard64.inc)
	return ((x << 2) & 0x00cu) ^ ((x << 5) & 0x080u) ^ ((x << 6) & 0x200u) ^ ((x << 7) & 0x800u) ^ ((x << 8) & 0x2000u) ^ ((x << 9) & 0x8000u) ^
	       ((y << 4) & 0x070u) ^ ((y << 5) & 0x100u) ^ ((y << 6) & 0x400u) ^ ((y << 7) & 0x1000u) ^ ((y << 8) & 0x4000u);
}

inline float ToLinear(float c) { return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f); }
inline float ToSrgb(float c) { return c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f; }

struct Rgb {
	float r, g, b; // sRGB 0..1
};
inline Rgb Hex(uint32_t v) { return {((v >> 16) & 255) / 255.0f, ((v >> 8) & 255) / 255.0f, (v & 255) / 255.0f}; }
inline Rgb Mix(Rgb a, Rgb b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }

// A picture: premultiplied linear RGBA, kSide x kSide.
struct Canvas {
	std::vector<float> px = std::vector<float>(static_cast<size_t>(kSide) * kSide * 4, 0.0f);
	// Paints `color(y)` (sRGB) with opacity `alpha` where `inside` holds, 4 x 4 samples a pixel (the edges' smoothing).
	template <typename Inside, typename Color>
	void Paint(const Inside& inside, const Color& color, float alpha = 1.0f) {
		for (int y = 0; y < kSide; y++)
			for (int x = 0; x < kSide; x++) {
				int n = 0;
				for (int sy = 0; sy < 4; sy++)
					for (int sx = 0; sx < 4; sx++)
						if (inside(x + (sx + 0.5f) / 4.0f, y + (sy + 0.5f) / 4.0f)) n++;
				if (n == 0) continue;
				const float a = alpha * n / 16.0f;
				const Rgb   c = color(y + 0.5f);
				float*      p = &px[(static_cast<size_t>(y) * kSide + x) * 4];
				p[0] = ToLinear(c.r) * a + p[0] * (1 - a);
				p[1] = ToLinear(c.g) * a + p[1] * (1 - a);
				p[2] = ToLinear(c.b) * a + p[2] * (1 - a);
				p[3] = a + p[3] * (1 - a);
			}
	}
	template <typename Inside>
	void Fill(const Inside& inside, Rgb c, float alpha = 1.0f) {
		Paint(inside, [c](float) { return c; }, alpha);
	}
};

// Shapes (pixel units, y down).
inline auto Circle(float cx, float cy, float r) {
	return [=](float x, float y) { return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r; };
}
inline auto Ring(float cx, float cy, float r0, float r1) {
	return [=](float x, float y) {
		const float d = (x - cx) * (x - cx) + (y - cy) * (y - cy);
		return d >= r0 * r0 && d <= r1 * r1;
	};
}
// A rectangle with its own radius at each corner (top-left, top-right, bottom-right, bottom-left), grown by `grow`.
inline auto RoundRect(float x0, float y0, float x1, float y1, float tl, float tr, float br, float bl, float grow = 0) {
	return [=](float x, float y) {
		const float gx0 = x0 - grow, gy0 = y0 - grow, gx1 = x1 + grow, gy1 = y1 + grow;
		if (x < gx0 || x > gx1 || y < gy0 || y > gy1) return false;
		const auto corner = [&](float cx, float cy, float r) { return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r; };
		const float a = tl + grow, b = tr + grow, c = br + grow, d = bl + grow;
		if (x < gx0 + a && y < gy0 + a) return corner(gx0 + a, gy0 + a, a);
		if (x > gx1 - b && y < gy0 + b) return corner(gx1 - b, gy0 + b, b);
		if (x > gx1 - c && y > gy1 - c) return corner(gx1 - c, gy1 - c, c);
		if (x < gx0 + d && y > gy1 - d) return corner(gx0 + d, gy1 - d, d);
		return true;
	};
}
inline bool InTriangle(float x, float y, float ax, float ay, float bx, float by, float cx, float cy) {
	const float d1 = (x - bx) * (ay - by) - (ax - bx) * (y - by);
	const float d2 = (x - cx) * (by - cy) - (bx - cx) * (y - cy);
	const float d3 = (x - ax) * (cy - ay) - (cx - ax) * (y - ay);
	return !(((d1 < 0) || (d2 < 0) || (d3 < 0)) && ((d1 > 0) || (d2 > 0) || (d3 > 0)));
}

// Strokes: segments and arcs of a given width, round ends (the letters).
struct Stroke {
	bool  arc = false;
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0; // a segment; an arc: centre (x0, y0), radius x1
	float a0 = 0, a1 = 0;                 // an arc's angles (degrees, y down, a0 < a1)
};
inline float SegDist2(float px, float py, float ax, float ay, float bx, float by) {
	const float vx = bx - ax, vy = by - ay, wx = px - ax, wy = py - ay;
	const float l = vx * vx + vy * vy;
	float       t = l > 0 ? (wx * vx + wy * vy) / l : 0;
	t             = std::clamp(t, 0.0f, 1.0f);
	const float dx = px - (ax + t * vx), dy = py - (ay + t * vy);
	return dx * dx + dy * dy;
}
inline bool InStroke(const Stroke& s, float x, float y, float half) {
	if (!s.arc) return SegDist2(x, y, s.x0, s.y0, s.x1, s.y1) <= half * half;
	const float dx = x - s.x0, dy = y - s.y0, d = std::sqrt(dx * dx + dy * dy);
	float       ang = std::atan2(dy, dx) * 57.29578f;
	while (ang < s.a0) ang += 360.0f;
	if (ang <= s.a1 && std::fabs(d - s.x1) <= half) return true;
	for (const float e: {s.a0, s.a1}) { // round ends
		const float ex = s.x0 + s.x1 * std::cos(e / 57.29578f), ey = s.y0 + s.x1 * std::sin(e / 57.29578f);
		if ((x - ex) * (x - ex) + (y - ey) * (y - ey) <= half * half) return true;
	}
	return false;
}

// The letters, 1 unit high (y 0 top .. 1 bottom), each with its width.
struct Glyph {
	float               width;
	std::vector<Stroke> strokes;
};
inline Stroke Seg(float x0, float y0, float x1, float y1) { return {false, x0, y0, x1, y1, 0, 0}; }
inline Stroke Arc(float cx, float cy, float r, float a0, float a1) { return {true, cx, cy, r, 0, a0, a1}; }
inline Glyph GlyphOf(char c) {
	switch (c) {
		case 'A': return {0.80f, {Seg(0.02f, 1, 0.40f, 0), Seg(0.40f, 0, 0.78f, 1), Seg(0.17f, 0.66f, 0.63f, 0.66f)}};
		case 'B':
			return {0.62f,
			        {Seg(0, 0, 0, 1), Seg(0, 0, 0.32f, 0), Arc(0.32f, 0.235f, 0.235f, -90, 90), Seg(0.32f, 0.47f, 0, 0.47f), Seg(0, 0.47f, 0.35f, 0.47f),
			         Arc(0.35f, 0.735f, 0.265f, -90, 90), Seg(0.35f, 1, 0, 1)}};
		case 'X': return {0.74f, {Seg(0.02f, 0, 0.72f, 1), Seg(0.72f, 0, 0.02f, 1)}};
		case 'Y': return {0.76f, {Seg(0.02f, 0, 0.38f, 0.52f), Seg(0.74f, 0, 0.38f, 0.52f), Seg(0.38f, 0.52f, 0.38f, 1)}};
		case 'L': return {0.50f, {Seg(0, 0, 0, 1), Seg(0, 1, 0.50f, 1)}};
		case 'R':
			return {0.62f, {Seg(0, 0, 0, 1), Seg(0, 0, 0.33f, 0), Arc(0.33f, 0.25f, 0.25f, -90, 90), Seg(0.33f, 0.5f, 0, 0.5f), Seg(0.28f, 0.5f, 0.62f, 1)}};
		case 'T': return {0.62f, {Seg(0, 0, 0.62f, 0), Seg(0.31f, 0, 0.31f, 1)}};
		case 'S': return {0.60f, {Arc(0.30f, 0.255f, 0.255f, 100, 340), Arc(0.30f, 0.745f, 0.255f, -90, 150), Seg(0.30f, 0.49f, 0.30f, 0.51f)}};
		default: return {0.5f, {}};
	}
}
// `text` centred on (cx, cy), letters `h` pixels high with strokes `w` pixels wide.
inline auto Text(const std::string& text, float cx, float cy, float h, float w, float spacing = 0.20f) {
	std::vector<std::pair<float, Glyph>> glyphs;
	const float                          gap   = spacing * h + w * 0.5f;
	float                                total = 0;
	for (const char c: text) {
		Glyph g = GlyphOf(c);
		if (!glyphs.empty()) total += gap;
		glyphs.emplace_back(total, g);
		total += g.width * h;
	}
	const float left = cx - total / 2, top = cy - h / 2;
	std::vector<Stroke> all;
	for (const auto& [x, g]: glyphs)
		for (Stroke s: g.strokes) {
			if (s.arc) {
				s.x0 = left + x + s.x0 * h, s.y0 = top + s.y0 * h, s.x1 *= h;
			} else {
				s.x0 = left + x + s.x0 * h, s.y0 = top + s.y0 * h, s.x1 = left + x + s.x1 * h, s.y1 = top + s.y1 * h;
			}
			all.push_back(s);
		}
	const float half = w / 2;
	return [all, half](float x, float y) {
		for (const auto& s: all)
			if (InStroke(s, x, y, half)) return true;
		return false;
	};
}
inline auto Strokes(std::vector<Stroke> all, float w) {
	const float half = w / 2;
	return [all = std::move(all), half](float x, float y) {
		for (const auto& s: all)
			if (InStroke(s, x, y, half)) return true;
		return false;
	};
}
template <typename F>
inline auto Shifted(F f, float dx, float dy) {
	return [f, dx, dy](float x, float y) { return f(x - dx, y - dy); };
}

const Rgb kWhite = {1, 1, 1}, kDark = Hex(0x23282c), kDarkHi = Hex(0x3a4047), kBlack = {0, 0, 0};

// A / B / X / Y: the white outer ring of the originals (diameter 112, 8..119), a thin dark edge and the coloured
// button with a soft top-to-bottom shade; the letter white with a faint shadow.
inline void FaceButton(Canvas& c, char letter, Rgb color) {
	const float cx = 63.5f, cy = 63.5f;
	c.Fill(Circle(cx, cy, 56.0f), kWhite);
	c.Fill(Circle(cx, cy, 51.0f), Mix(color, kBlack, 0.45f));
	const Rgb top = Mix(color, kWhite, 0.18f), bottom = Mix(color, kBlack, 0.18f);
	c.Paint(Circle(cx, cy, 48.5f), [=](float y) { return Mix(top, bottom, std::clamp((y - 15.0f) / 97.0f, 0.0f, 1.0f)); });
	const auto t = Text(std::string(1, letter), cx, cy + 0.5f, 50.0f, 11.0f);
	c.Fill(Shifted(t, 1.5f, 2.5f), kBlack, 0.30f);
	c.Fill(t, kWhite);
}
// The round dark base of the sticks, Menu and View (white ring, diameter 100: 14..113, as L3 / R3 / L / R).
inline void DarkBase(Canvas& c, float cx = 63.5f, float cy = 63.5f, float r = 50.0f) {
	c.Fill(Circle(cx, cy, r), kWhite);
	c.Paint(Circle(cx, cy, r - 4.5f), [=](float y) { return Mix(kDarkHi, kDark, std::clamp((y - (cy - r)) / (2 * r), 0.0f, 1.0f)); });
}
inline void Stick(Canvas& c, const char* text, bool pressed) {
	DarkBase(c);
	c.Fill(Ring(63.5f, 63.5f, 35.5f, 38.5f), pressed ? kWhite : Hex(0x5a636b), pressed ? 0.85f : 1.0f);
	const auto t = Text(text, 63.5f, 64.0f, 27.0f, 6.0f, 0.16f);
	c.Fill(Shifted(t, 1.0f, 1.5f), kBlack, 0.35f);
	c.Fill(t, kWhite);
}
// LB / RB (the originals' L1 / R1 box: 14..113 x 37..90) and LT / RT (L2 / R2: 12..113 x 17..104): white edge, dark
// body, the outer top corner rounder (the shoulder's side).
inline void Shoulder(Canvas& c, const char* text, bool right, bool trigger) {
	const float x0 = trigger ? 13.0f : 14.0f, x1 = 113.5f, y0 = trigger ? 17.0f : 37.0f, y1 = trigger ? 104.5f : 90.5f;
	const float outer = trigger ? 40.0f : 24.0f, inner = trigger ? 16.0f : 10.0f, low = trigger ? 14.0f : 10.0f;
	const float tl = right ? inner : outer, tr = right ? outer : inner;
	c.Fill(RoundRect(x0, y0, x1, y1, tl, tr, low, low), kWhite);
	c.Paint(RoundRect(x0 + 4.5f, y0 + 4.5f, x1 - 4.5f, y1 - 4.5f, std::max(2.0f, tl - 4.5f), std::max(2.0f, tr - 4.5f), low - 4.5f, low - 4.5f),
	        [=](float y) { return Mix(kDarkHi, kDark, std::clamp((y - y0) / (y1 - y0), 0.0f, 1.0f)); });
	const float cy = trigger ? (y0 + y1) / 2 + 6.0f : (y0 + y1) / 2 + 0.5f;
	const auto  t  = Text(text, (x0 + x1) / 2, cy, trigger ? 31.0f : 27.0f, trigger ? 6.8f : 6.2f, 0.16f);
	c.Fill(Shifted(t, 1.0f, 1.5f), kBlack, 0.35f);
	c.Fill(t, kWhite);
}
inline void MenuButton(Canvas& c) {
	DarkBase(c);
	c.Fill(Strokes({Seg(45, 50, 82, 50), Seg(45, 63.5f, 82, 63.5f), Seg(45, 77, 82, 77)}, 7.0f), kWhite);
}
// View: two overlapping squares, the front one filled.
inline void ViewGlyph(Canvas& c, float cx, float cy, float s, Rgb base) {
	const float h = 15.0f * s, off = 8.0f * s, r = 4.0f * s, w = 4.5f * s;
	const float bx = cx - off, by = cy - off, fx = cx + off, fy = cy + off;
	const auto  back = [=](float x, float y) {
        return RoundRect(bx - h, by - h, bx + h, by + h, r, r, r, r)(x, y) &&
               !RoundRect(bx - h + w, by - h + w, bx + h - w, by + h - w, r * 0.5f, r * 0.5f, r * 0.5f, r * 0.5f)(x, y);
	};
	c.Fill(back, kWhite);
	c.Fill(RoundRect(fx - h, fy - h, fx + h, fy + h, r, r, r, r, 3.5f * s), base);
	c.Fill(RoundRect(fx - h, fy - h, fx + h, fy + h, r, r, r, r), kWhite);
}
inline void ViewButton(Canvas& c) {
	DarkBase(c);
	ViewGlyph(c, 63.5f, 63.5f, 1.0f, Mix(kDarkHi, kDark, 0.55f));
}
// Share: an arrow up out of a tray.
inline void ShareButton(Canvas& c) {
	DarkBase(c);
	c.Fill(Strokes({Seg(45, 64, 45, 82), Seg(45, 82, 82, 82), Seg(82, 82, 82, 64)}, 6.5f), kWhite);
	c.Fill(Strokes({Seg(63.5f, 72, 63.5f, 46)}, 6.5f), kWhite);
	c.Fill([](float x, float y) { return InTriangle(x, y, 49, 51, 78, 51, 63.5f, 34); }, kWhite);
}
// The swipe: View smaller (the originals' 11..114 x 28..123) and an arrow under it.
inline void SwipeButton(Canvas& c) {
	DarkBase(c, 63.5f, 63.0f, 38.0f);
	ViewGlyph(c, 63.5f, 63.0f, 0.76f, Mix(kDarkHi, kDark, 0.55f));
	const Rgb green = Hex(0x2fae5a);
	c.Fill(RoundRect(24, 112.5f, 92, 118.5f, 3, 3, 3, 3), Mix(green, kBlack, 0.35f), 0.6f);
	c.Fill(RoundRect(24, 111.5f, 92, 117.5f, 3, 3, 3, 3), green);
	c.Fill([](float x, float y) { return InTriangle(x, y, 88, 104.5f, 88, 124.5f, 107, 114.5f); }, green);
}

// The picture of a button by its file name (ps4_<name>.ctxr); false: not one of ours (the D-pad stays).
inline bool Draw(const std::string& name, Canvas& c) {
	if (name == "button_cross") FaceButton(c, 'A', Hex(0x5cb230));
	else if (name == "button_circle") FaceButton(c, 'B', Hex(0xe0412f));
	else if (name == "button_square") FaceButton(c, 'X', Hex(0x2f7fe0));
	else if (name == "button_triangle") FaceButton(c, 'Y', Hex(0xe8ab12));
	else if (name == "l1") Shoulder(c, "LB", false, false);
	else if (name == "r1") Shoulder(c, "RB", true, false);
	else if (name == "l2") Shoulder(c, "LT", false, true);
	else if (name == "r2") Shoulder(c, "RT", true, true);
	else if (name == "l3") Stick(c, "LS", true);
	else if (name == "r3") Stick(c, "RS", true);
	else if (name == "stick_l") Stick(c, "LS", false);
	else if (name == "stick_r") Stick(c, "RS", false);
	else if (name == "options") MenuButton(c);
	else if (name == "share") ShareButton(c);
	else if (name == "touchpad" || name == "touchpad_left" || name == "touchpad_right") ViewButton(c);
	else if (name == "touchpad_swipe") SwipeButton(c);
	else return false;
	return true;
}

// The whole .ctxr (kFileSize bytes): header, the 64 KiB block of mips 1..7, mip 0, trailer.
inline std::vector<uint8_t> Ctxr(const Canvas& c) {
	std::vector<uint8_t> out(kFileSize, 0);
	std::memcpy(out.data(), kHeaderBytes, kHeader);
	std::memcpy(out.data() + kHeader + kData, kTrailerBytes, kTrailer);
	std::vector<float> level = c.px;
	int                side  = kSide;
	for (int m = 0; m < kMips; m++) {
		uint8_t* base = out.data() + kHeader + kTailOffsets[m];
		for (int y = 0; y < side; y++)
			for (int x = 0; x < side; x++) {
				const float* p = &level[(static_cast<size_t>(y) * side + x) * 4];
				const float  a = std::clamp(p[3], 0.0f, 1.0f);
				uint8_t*     d = base + Swizzle64(static_cast<uint32_t>(x), static_cast<uint32_t>(y));
				for (int k = 0; k < 3; k++) {
					const float straight = a > 0 ? std::clamp(p[k] / a, 0.0f, 1.0f) : 0.0f;
					d[k]                 = static_cast<uint8_t>(std::lround(ToSrgb(straight) * a * 255.0f));
				}
				d[3] = static_cast<uint8_t>(std::lround(a * 255.0f));
			}
		if (side == 1) break;
		const int          half = side / 2;
		std::vector<float> next(static_cast<size_t>(half) * half * 4);
		for (int y = 0; y < half; y++)
			for (int x = 0; x < half; x++)
				for (int k = 0; k < 4; k++)
					next[(static_cast<size_t>(y) * half + x) * 4 + k] =
					    (level[((2 * y) * side + 2 * x) * 4 + k] + level[((2 * y) * side + 2 * x + 1) * 4 + k] +
					     level[((2 * y + 1) * side + 2 * x) * 4 + k] + level[((2 * y + 1) * side + 2 * x + 1) * 4 + k]) * 0.25f;
		level = std::move(next);
		side  = half;
	}
	return out;
}

inline std::string Lower(std::string s) {
	for (auto& ch: s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
	return s;
}
// "…/ui/textures/buttonicons/_ps5/ps4_<name>.ctxr" -> <name>; "" for any other file.
inline std::string IconName(const std::filesystem::path& real) {
	const auto        u8 = real.generic_u8string();
	const std::string p  = Lower(std::string(u8.begin(), u8.end()));
	static constexpr std::string_view kDir = "ui/textures/buttonicons/_ps5/ps4_";
	const auto        at = p.rfind(kDir);
	if (at == std::string::npos || p.size() < 5 || p.compare(p.size() - 5, 5, ".ctxr") != 0) return {};
	return p.substr(at + kDir.size(), p.size() - 5 - (at + kDir.size()));
}
inline std::map<std::string, std::filesystem::path>& Cache() {
	static std::map<std::string, std::filesystem::path> c;
	return c;
}
inline std::mutex& CacheMutex() {
	static std::mutex m;
	return m;
}

} // namespace Detail

// A read of one of the game's button icons: the path of the Xbox copy (empty: read the game's own file).
inline std::filesystem::path RedirectRead(const std::filesystem::path& real) {
	const std::string name = Detail::IconName(real);
	if (name.empty()) return {};
	std::scoped_lock lock(Detail::CacheMutex());
	if (g_latched.load() == 0) {
		const int forced = Forced();
		const int pad    = g_pad_kind.load();
		g_latched        = forced != 0 ? forced : pad == kXbox ? kXbox : kPs;
		std::printf("[iconos-botones] estilo %s (%s; mando: %s)\n", g_latched.load() == kXbox ? "Xbox" : "PlayStation",
		            forced != 0 ? "elegido en el lanzador" : "automatico", pad == kXbox ? "Xbox / XInput" : pad == kPs ? "PlayStation" : "ninguno");
		std::fflush(stdout);
	}
	if (g_latched.load() != kXbox) return {};
	if (auto it = Detail::Cache().find(name); it != Detail::Cache().end()) return it->second;
	std::filesystem::path out_path;
	std::error_code       ec;
	const auto            size = std::filesystem::file_size(real, ec);
	Detail::Canvas        canvas;
	if (!ec && size == static_cast<uintmax_t>(Detail::kFileSize) && Detail::Draw(name, canvas)) {
		const auto bytes = Detail::Ctxr(canvas);
		const auto dir   = std::filesystem::temp_directory_path(ec) / "kyty-iconos-xbox";
		std::filesystem::create_directories(dir, ec);
		static const std::string run = std::to_string(static_cast<unsigned long long>(
		    std::chrono::steady_clock::now().time_since_epoch().count() & 0xffffffffffull));
		static bool cleaned = false; // the copies of earlier runs (a locked one stays)
		if (!cleaned) {
			cleaned = true;
			for (const auto& e: std::filesystem::directory_iterator(dir, ec))
				if (e.path().filename().string().rfind(run + "-", 0) != 0) std::filesystem::remove(e.path(), ec);
		}
		out_path = dir / (run + "-ps4_" + name + ".ctxr");
		std::ofstream o(out_path, std::ios::binary | std::ios::trunc);
		o.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
		if (!o.good()) out_path.clear();
	}
	std::printf("[iconos-botones] ps4_%s.ctxr: %s\n", name.c_str(),
	            !out_path.empty() ? "icono Xbox" : ec ? "SIN cambios (no se pudo leer o escribir)" : size != static_cast<uintmax_t>(Detail::kFileSize) ? "SIN cambios (tamano distinto: otra version del juego)" : "el del juego (cruceta)");
	std::fflush(stdout);
	Detail::Cache()[name] = out_path;
	return out_path;
}

// The port's own texts (F1 / F2 / F3, avisos): the PlayStation names of the buttons as Xbox's, when Xbox is in use.
// Only whole words, and the face buttons only beside a separator ("Cruz (A)", "Círculo / Esc", "Cuadrado:"): a word
// like "Croix" in "Croix gauche" (the French D-pad) stays.
inline std::string XboxText(const std::string& in) {
	struct Rep {
		const char* from;
		const char* to;
		bool        face; // needs a separator after it
	};
	static const Rep reps[] = {
	    {"Cruz", "A", true}, {"Cross", "A", true}, {"Croix", "A", true}, {"Croce", "A", true}, {"Kreuz", "A", true}, {"Xis", "A", true},
	    {"C\xC3\xADrculo", "B", true}, {"Circle", "B", true}, {"Rond", "B", true}, {"Cerchio", "B", true}, {"Kreis", "B", true},
	    {"Cuadrado", "X", true}, {"Square", "X", true}, {"Carr\xC3\xA9", "X", true}, {"Quadrato", "X", true}, {"Quadrat", "X", true}, {"Quadrado", "X", true},
	    {"Tri\xC3\xA1ngulo", "Y", true}, {"Triangle", "Y", true}, {"Triangolo", "Y", true}, {"Dreieck", "Y", true}, {"Tri\xC3\xA2ngulo", "Y", true},
	    {"L1", "LB", false}, {"R1", "RB", false}, {"L2", "LT", false}, {"R2", "RT", false}, {"L3", "LS", false}, {"R3", "RS", false},
	    {"OPTIONS", "MENU", false}, {"Options", "Menu", false}, {"Select", "View", false}, {"Panel t\xC3\xA1" "ctil", "View", false}, {"Touchpad", "View", false}};
	const auto word = [](unsigned char ch) { return std::isalnum(ch) != 0 || ch >= 0x80; };
	for (const auto& r: reps) // a bare name ("Cross", "L1") may be an id (control maps), not a text: kept
		if (in == r.from) return in;
	std::string out;
	out.reserve(in.size());
	for (size_t i = 0; i < in.size();) {
		bool done = false;
		if (i == 0 || !word(static_cast<unsigned char>(in[i - 1]))) {
			for (const auto& r: reps) {
				const size_t n = std::strlen(r.from);
				if (in.compare(i, n, r.from) != 0) continue;
				const size_t e = i + n;
				if (e < in.size() && word(static_cast<unsigned char>(in[e]))) continue;
				if (r.face) {
					// "Name (A)" -> "A"; else only before a separator (or at the end).
					const std::string paren = std::string(" (") + r.to + ")";
					if (in.compare(e, paren.size(), paren) == 0) {
						out += r.to;
						i = e + paren.size(), done = true;
						break;
					}
					const bool sep = e == in.size() || in[e] == '/' || in[e] == ':' || in[e] == ')' || in[e] == ',' ||
					                 (in[e] == ' ' && e + 1 < in.size() && (in[e + 1] == '/' || in[e + 1] == ':' || in[e + 1] == '(' || in[e + 1] == '+')) ||
					                 in.compare(e, 3, " \xC2\xB7") == 0 || in.compare(e, 6, " para ") == 0 || in.compare(e, 4, " to ") == 0 ||
					                 in.compare(e, 4, " et ") == 0 || in.compare(e, 3, " o ") == 0 || in.compare(e, 4, " or ") == 0 || in.compare(e, 3, " y ") == 0;
					if (!sep) continue;
				}
				out += r.to;
				i = e, done = true;
				break;
			}
		}
		if (!done) out += in[i++];
	}
	return out;
}

} // namespace ButtonIcons
