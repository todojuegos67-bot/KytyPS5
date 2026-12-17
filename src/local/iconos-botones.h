// Traído de todojuegos67-bot/kytyps5 (GPL-2)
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
// Xbox o de teclado y raton; sin arte de Microsoft) con el mismo tamano, margenes y suavizado que los originales.
// Opcion: KYTY_BUTTON_ICONS = auto (por defecto: el ultimo dispositivo usado), playstation, xbox, teclado (settings.ini
// iconos_botones).
// (iconos-teclado) Cambio en caliente: [Ghidra] el cuerpo de la textura va a memoria de GPU del juego (FUN_007f9cf0,
// alineada a 64 KiB) por InputStream::Read (FUN_00813130, en 0x8fed14 dentro de la carga de CTexture): o leida directa
// del archivo o copiada del bufer del flujo. El juego no la vuelve a leer (uiglobal siempre cargado). Por eso: cada copia
// lleva en los 0x500 primeros bytes del bloque de cola (nunca usados por los mips: el mas pequeno empieza en +0x500;
// ceros en los 24 originales) una marca 'BTNI' + numero de icono; el registro de imagenes de la cache de texturas
// (TextureCache::RegisterImage) ve la marca y apunta la direccion. Al cambiar de dispositivo, un hilo aparte escribe
// los 128 KiB del estilo nuevo en esas direcciones con la escritura del host del emulador (PrepareHostOverwrite /
// FinishHostOverwrite, la de las lecturas de archivos): la cache tira la copia de la GPU y la vuelve a subir al usarla.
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
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace ButtonIcons {

constexpr int kPs = 1, kXbox = 2, kKbm = 3;
inline std::atomic<int> g_pad_kind {0}; // el ultimo mando abierto o usado: 0 ninguno, kPs PlayStation, kXbox otro
inline std::atomic<int> g_device {0};   // el ultimo dispositivo usado: 0 ninguno aun, kPs / kXbox (mando), kKbm teclado y raton
inline std::atomic<int> g_shown {0};    // el estilo de los iconos en la memoria del juego ahora (0: aun sin cargar)
inline std::atomic<bool> g_active {false}; // Automatico con nuestras copias cargadas: se miran los registros de texturas

// settings.ini iconos_botones -> KYTY_BUTTON_ICONS: auto (0), playstation (kPs), xbox (kXbox), teclado (kKbm).
inline int ParseStyle(const char* v) {
	if (v == nullptr) return 0;
	const std::string s(v);
	if (s == "xbox") return kXbox;
	if (s == "playstation" || s == "ps") return kPs; // (tipo-mando) Tipo de mando: PS5 en el lanzador
	if (s == "teclado" || s == "kbm") return kKbm;
	return 0;
}
// (Read each time until the icons are loaded: the launcher sets it in this same process just before the game starts.)
inline int Forced() { return ParseStyle(std::getenv("KYTY_BUTTON_ICONS")); }
inline bool KbmOn() {
	const char* v = std::getenv("KYTY_KBM");
	return v != nullptr && v[0] == '1';
}
// (iconos-xbox4) Automatico = Xbox siempre (decision del usuario: "dejalo ya siempre asi"); no depende del mando
// detectado ni del ultimo dispositivo tocado (antes: teclado si KYTY_KBM y se tocaba una tecla, PlayStation sin mando).
// Solo "teclado" elegido a mano en el lanzador cambia el estilo; PlayStation ya no existe.
// (12-11, el usuario) Con teclado o raton, sus simbolos, en la misma partida (cambio en caliente); con mando, Xbox.
// (12-11 mando-ps, el usuario) Con un mando de PlayStation (DualShock 3/4, DualSense, Edge: tipo PS3/PS4/PS5 de SDL o
// fabricante Sony 0x054C) los iconos originales del juego y el DualSense de Ajustes > Controles; con cualquier otro
// mando, Xbox; con teclado o raton, teclado. En caliente: g_device / g_pad_kind cambian con el ultimo mando usado
// (window.cpp NoteInputDevice, solo en eventos de entrada: nada en el hilo de render).
inline int DeviceStyle() {
	const int d = g_device.load(std::memory_order_relaxed);
	if (d == kKbm) return kKbm;
	if (d == kPs || d == kXbox) return d;
	return g_pad_kind.load(std::memory_order_relaxed) == kPs ? kPs : kXbox; // nada usado aun: el mando conectado
}
// The pad's style (for a pad's own drawings even when the keyboard is the last device): kPs or kXbox.
inline int PadStyle() {
	const int f = Forced(); // (tipo-mando) PS5 o Xbox elegido en el lanzador manda sobre el mando conectado
	if (f == kPs || f == kXbox) return f;
	return g_pad_kind.load(std::memory_order_relaxed) == kPs ? kPs : kXbox;
}
inline int TargetStyle() {
	const int f = Forced();
	return f != 0 ? f : DeviceStyle();
}
// The style of the port's texts (F1 / F3, online, avisos): the target at once (iconos-xbox2: it followed g_shown, which
// stayed on the first style when the hot swap could not run, so the online menus kept the keyboard's / PS names).
inline int TextStyle() { return TargetStyle(); }
inline bool UseXbox() { return TextStyle() == kXbox; }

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

// Strokes: segments and arcs (of ellipses) of a given width, round ends (the letters).
struct Stroke {
	bool  arc = false;
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0; // a segment; an arc: centre (x0, y0), radii x1 / y1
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
	const float rx = s.x1, ry = s.y1 > 0 ? s.y1 : s.x1;
	const float qx = (x - s.x0) / rx, qy = (y - s.y0) / ry, k = std::sqrt(qx * qx + qy * qy);
	float       ang = std::atan2(qy, qx) * 57.29578f;
	while (ang < s.a0) ang += 360.0f;
	if (k > 0 && ang <= s.a1) {
		const float ex = s.x0 + qx / k * rx, ey = s.y0 + qy / k * ry; // the ellipse's point on the ray (radial distance)
		if ((x - ex) * (x - ex) + (y - ey) * (y - ey) <= half * half) return true;
	}
	for (const float e: {s.a0, s.a1}) { // round ends
		const float ex = s.x0 + rx * std::cos(e / 57.29578f), ey = s.y0 + ry * std::sin(e / 57.29578f);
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
inline Stroke Arc(float cx, float cy, float r, float a0, float a1) { return {true, cx, cy, r, r, a0, a1}; }
inline Stroke Ell(float cx, float cy, float rx, float ry, float a0, float a1) { return {true, cx, cy, rx, ry, a0, a1}; }
inline Glyph GlyphOf(char c) {
	switch (c) {
		case 'A': return {0.80f, {Seg(0.02f, 1, 0.40f, 0), Seg(0.40f, 0, 0.78f, 1), Seg(0.17f, 0.66f, 0.63f, 0.66f)}};
		case 'B':
			return {0.62f,
			        {Seg(0, 0, 0, 1), Seg(0, 0, 0.32f, 0), Arc(0.32f, 0.235f, 0.235f, -90, 90), Seg(0.32f, 0.47f, 0, 0.47f), Seg(0, 0.47f, 0.35f, 0.47f),
			         Arc(0.35f, 0.735f, 0.265f, -90, 90), Seg(0.35f, 1, 0, 1)}};
		case 'C': return {0.62f, {Ell(0.34f, 0.5f, 0.34f, 0.5f, 45, 315)}};
		case 'D': return {0.64f, {Seg(0, 0, 0, 1), Seg(0, 0, 0.2f, 0), Seg(0, 1, 0.2f, 1), Ell(0.2f, 0.5f, 0.44f, 0.5f, -90, 90)}};
		case 'E': return {0.52f, {Seg(0, 0, 0, 1), Seg(0, 0, 0.52f, 0), Seg(0, 0.5f, 0.44f, 0.5f), Seg(0, 1, 0.52f, 1)}};
		case 'F': return {0.50f, {Seg(0, 0, 0, 1), Seg(0, 0, 0.50f, 0), Seg(0, 0.5f, 0.42f, 0.5f)}};
		case 'G': return {0.68f, {Ell(0.35f, 0.5f, 0.35f, 0.5f, 40, 320), Seg(0.40f, 0.56f, 0.66f, 0.56f), Seg(0.66f, 0.56f, 0.66f, 0.82f)}};
		case 'H': return {0.60f, {Seg(0, 0, 0, 1), Seg(0.60f, 0, 0.60f, 1), Seg(0, 0.5f, 0.60f, 0.5f)}};
		case 'I': return {0.0f, {Seg(0, 0, 0, 1)}};
		case 'J': return {0.44f, {Seg(0.44f, 0, 0.44f, 0.72f), Ell(0.22f, 0.72f, 0.22f, 0.28f, 0, 180)}};
		case 'K': return {0.60f, {Seg(0, 0, 0, 1), Seg(0.58f, 0, 0, 0.62f), Seg(0.20f, 0.44f, 0.60f, 1)}};
		case 'L': return {0.50f, {Seg(0, 0, 0, 1), Seg(0, 1, 0.50f, 1)}};
		case 'M': return {0.76f, {Seg(0, 1, 0, 0), Seg(0, 0, 0.38f, 0.66f), Seg(0.38f, 0.66f, 0.76f, 0), Seg(0.76f, 0, 0.76f, 1)}};
		case 'N': return {0.62f, {Seg(0, 1, 0, 0), Seg(0, 0, 0.62f, 1), Seg(0.62f, 1, 0.62f, 0)}};
		case 'O': return {0.72f, {Ell(0.36f, 0.5f, 0.36f, 0.5f, 0, 360)}};
		case 'P': return {0.58f, {Seg(0, 0, 0, 1), Seg(0, 0, 0.32f, 0), Arc(0.32f, 0.26f, 0.26f, -90, 90), Seg(0.32f, 0.52f, 0, 0.52f)}};
		case 'Q': return {0.74f, {Ell(0.36f, 0.5f, 0.36f, 0.5f, 0, 360), Seg(0.46f, 0.72f, 0.74f, 1.0f)}};
		case 'R':
			return {0.62f, {Seg(0, 0, 0, 1), Seg(0, 0, 0.33f, 0), Arc(0.33f, 0.25f, 0.25f, -90, 90), Seg(0.33f, 0.5f, 0, 0.5f), Seg(0.28f, 0.5f, 0.62f, 1)}};
		case 'S': return {0.60f, {Arc(0.30f, 0.255f, 0.255f, 100, 340), Arc(0.30f, 0.745f, 0.255f, -90, 150), Seg(0.30f, 0.49f, 0.30f, 0.51f)}};
		case 'T': return {0.62f, {Seg(0, 0, 0.62f, 0), Seg(0.31f, 0, 0.31f, 1)}};
		case 'U': return {0.60f, {Seg(0, 0, 0, 0.68f), Seg(0.60f, 0, 0.60f, 0.68f), Ell(0.30f, 0.68f, 0.30f, 0.32f, 0, 180)}};
		case 'V': return {0.70f, {Seg(0, 0, 0.35f, 1), Seg(0.35f, 1, 0.70f, 0)}};
		case 'W': return {0.90f, {Seg(0, 0, 0.21f, 1), Seg(0.21f, 1, 0.45f, 0.34f), Seg(0.45f, 0.34f, 0.69f, 1), Seg(0.69f, 1, 0.90f, 0)}};
		case 'X': return {0.74f, {Seg(0.02f, 0, 0.72f, 1), Seg(0.72f, 0, 0.02f, 1)}};
		case 'Y': return {0.76f, {Seg(0.02f, 0, 0.38f, 0.52f), Seg(0.74f, 0, 0.38f, 0.52f), Seg(0.38f, 0.52f, 0.38f, 1)}};
		case 'Z': return {0.60f, {Seg(0, 0, 0.60f, 0), Seg(0.60f, 0, 0, 1), Seg(0, 1, 0.60f, 1)}};
		case '0': return {0.60f, {Ell(0.30f, 0.5f, 0.30f, 0.5f, 0, 360)}};
		case '1': return {0.34f, {Seg(0.30f, 0, 0.30f, 1), Seg(0.30f, 0, 0.04f, 0.22f)}};
		case '2': return {0.60f, {Ell(0.29f, 0.28f, 0.29f, 0.28f, 195, 375), Seg(0.565f, 0.35f, 0, 1), Seg(0, 1, 0.60f, 1)}};
		case '3': return {0.58f, {Arc(0.28f, 0.255f, 0.255f, 200, 450), Arc(0.28f, 0.745f, 0.255f, -90, 160)}};
		case '4': return {0.62f, {Seg(0.46f, 1, 0.46f, 0), Seg(0.46f, 0, 0, 0.70f), Seg(0, 0.70f, 0.62f, 0.70f)}};
		case '5': return {0.60f, {Seg(0.54f, 0, 0.08f, 0), Seg(0.08f, 0, 0.04f, 0.44f), Ell(0.29f, 0.68f, 0.31f, 0.32f, -130, 150)}};
		case '6': return {0.60f, {Ell(0.30f, 0.70f, 0.30f, 0.30f, 0, 360), Seg(0.50f, 0, 0.04f, 0.62f)}};
		case '7': return {0.58f, {Seg(0, 0, 0.58f, 0), Seg(0.58f, 0, 0.18f, 1)}};
		case '8': return {0.58f, {Ell(0.29f, 0.25f, 0.25f, 0.25f, 0, 360), Ell(0.29f, 0.74f, 0.29f, 0.26f, 0, 360)}};
		case '9': return {0.60f, {Ell(0.30f, 0.30f, 0.30f, 0.30f, 0, 360), Seg(0.56f, 0.38f, 0.10f, 1)}};
		case '+': return {0.56f, {Seg(0, 0.52f, 0.56f, 0.52f), Seg(0.28f, 0.24f, 0.28f, 0.80f)}};
		case '-': return {0.44f, {Seg(0, 0.52f, 0.44f, 0.52f)}};
		case '.': return {0.0f, {Seg(0, 0.96f, 0, 0.97f)}};
		case '/': return {0.44f, {Seg(0.44f, 0, 0, 1)}};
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
				s.x0 = left + x + s.x0 * h, s.y0 = top + s.y0 * h, s.x1 *= h, s.y1 *= h;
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

// ---- (iconos-teclado) Keyboard and mouse: the keys and mouse buttons of the port's map (hostInput.cpp: KBM_DEFAULTS,
// then KYTY_KBM_MAP; a control the user maps loses its defaults, an input the user takes leaves its default control).
constexpr std::string_view kKbmDefaults =
    "LeftStickUp=W;LeftStickDown=S;LeftStickLeft=A;LeftStickRight=D;Walk=Left Ctrl;"
    "R1=Mouse:Left;L1=Mouse:Right;R2=Shift+Mouse:Left;L2=Shift+Mouse:Right;"
    "R3=Mouse:Middle;R3=Mouse:WheelUp;R3=Mouse:WheelDown;"
    "Circle=Space;Square=E;Cross=F;Triangle=G;Left=Q;Right=R;"
    "Up=1;Down=2;Left=3;Right=4;Options=Tab;TouchPad=Backspace";
inline std::vector<std::pair<std::string, std::string>> KbmBindings() {
	std::vector<std::pair<std::string, std::string>> out;
	const auto add = [&out](std::string_view list, bool user) {
		std::set<std::string> replaced;
		while (!list.empty()) {
			const auto end   = list.find(';');
			const auto entry = list.substr(0, end);
			list             = end == std::string_view::npos ? std::string_view {} : list.substr(end + 1);
			const auto eq    = entry.find('=');
			if (eq == std::string_view::npos) continue;
			const std::string control(entry.substr(0, eq)), host(entry.substr(eq + 1));
			if (user && replaced.insert(control).second) std::erase_if(out, [&](const auto& b) { return b.first == control; });
			if (host.empty() || host == "None") continue;
			if (user) std::erase_if(out, [&](const auto& b) { return b.first != control && b.second == host; });
			out.emplace_back(control, host);
		}
	};
	add(kKbmDefaults, false);
	if (const char* map = std::getenv("KYTY_KBM_MAP"); map != nullptr) add(map, true);
	return out;
}
inline std::string KbmHost(const std::string& control) { // its first input ("" none)
	for (const auto& [c, h]: KbmBindings())
		if (c == control) return h;
	return {};
}

// What an input looks like: a key (its label or a symbol) or a mouse button, maybe with Shift.
enum Sym { kSymText, kSymSpace, kSymBack, kSymEnter, kSymShift, kSymUp, kSymDown, kSymLeft, kSymRight };
struct KeySpec {
	int         kind = 0; // 0 none, 1 key, 2 mouse
	std::string label;
	int         sym   = kSymText;
	int         mouse = 0; // 1 left, 2 middle, 3 right, 4 wheel, 5 X1, 6 X2
	bool        shift = false;
};
inline KeySpec Spec(std::string host) {
	KeySpec k;
	if (host.rfind("Shift+", 0) == 0) k.shift = true, host = host.substr(6);
	if (host.empty()) return k;
	if (host.rfind("Mouse:", 0) == 0) {
		const std::string b = host.substr(6);
		k.kind  = 2;
		k.mouse = b == "Left" ? 1 : b == "Middle" ? 2 : b == "Right" ? 3 : (b == "WheelUp" || b == "WheelDown") ? 4 : b == "X1" ? 5 : b == "X2" ? 6 : 1;
		return k;
	}
	k.kind = 1;
	static const std::map<std::string, std::pair<int, const char*>> named = {
	    {"Space", {kSymSpace, ""}},     {"Backspace", {kSymBack, ""}}, {"Return", {kSymEnter, ""}},    {"Enter", {kSymEnter, ""}},
	    {"Left Shift", {kSymShift, ""}}, {"Right Shift", {kSymShift, ""}}, {"Shift", {kSymShift, ""}}, {"Up", {kSymUp, ""}},
	    {"Down", {kSymDown, ""}},       {"Left", {kSymLeft, ""}},      {"Right", {kSymRight, ""}},     {"Escape", {kSymText, "ESC"}},
	    {"Tab", {kSymText, "TAB"}},     {"Left Ctrl", {kSymText, "CTRL"}}, {"Right Ctrl", {kSymText, "CTRL"}}, {"Left Alt", {kSymText, "ALT"}},
	    {"Right Alt", {kSymText, "ALT"}}, {"Delete", {kSymText, "DEL"}}, {"Insert", {kSymText, "INS"}}, {"Home", {kSymText, "HOME"}},
	    {"End", {kSymText, "END"}},     {"PageUp", {kSymText, "PGUP"}}, {"PageDown", {kSymText, "PGDN"}}, {"CapsLock", {kSymText, "CAPS"}}};
	if (const auto it = named.find(host); it != named.end()) {
		k.sym   = it->second.first;
		k.label = it->second.second;
		return k;
	}
	std::string label;
	for (const char ch: host)
		if (std::isalnum(static_cast<unsigned char>(ch)) != 0 || ch == '+' || ch == '-' || ch == '.' || ch == '/')
			label += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
	if (host.rfind("Keypad ", 0) == 0) label = "KP" + label.substr(std::min<size_t>(label.size(), 6));
	k.label = label.substr(0, 4);
	if (k.label.empty()) k.kind = 0;
	return k;
}

inline float TextWidth(const std::string& text, float h, float w, float spacing = 0.20f) {
	float total = 0;
	for (size_t i = 0; i < text.size(); i++) total += GlyphOf(text[i]).width * h + (i > 0 ? spacing * h + w * 0.5f : 0.0f);
	return total + w;
}
// `text` as Text, made smaller to fit `maxw` pixels.
inline auto FitText(const std::string& text, float cx, float cy, float h, float w, float maxw) {
	const float s = std::min(1.0f, maxw / std::max(1.0f, TextWidth(text, h, w, 0.16f)));
	return Text(text, cx, cy, h * s, w * std::max(0.7f, s), 0.16f);
}
// A key: white edge, dark body with a darker lip at the bottom (the key's side), like LB / RB.
inline void Keycap(Canvas& c, float x0, float y0, float x1, float y1, float r) {
	const float e = std::max(2.5f, 4.5f * (y1 - y0) / 100.0f);
	c.Fill(RoundRect(x0, y0, x1, y1, r, r, r, r), kWhite);
	const float lip = (y1 - y0) * 0.10f;
	c.Fill(RoundRect(x0 + e, y0 + e, x1 - e, y1 - e, std::max(1.0f, r - e), std::max(1.0f, r - e), std::max(1.0f, r - e), std::max(1.0f, r - e)),
	       Mix(kDark, kBlack, 0.45f));
	c.Paint(RoundRect(x0 + e, y0 + e, x1 - e, y1 - e - lip, std::max(1.0f, r - e), std::max(1.0f, r - e), std::max(1.0f, r - e), std::max(1.0f, r - e)),
	        [=](float y) { return Mix(kDarkHi, kDark, std::clamp((y - y0) / (y1 - y0), 0.0f, 1.0f)); });
}
inline void Arrow(Canvas& c, float cx, float cy, float s, int dir, Rgb col) { // a filled triangle pointing dir (kSymUp..kSymRight)
	const float a = 0.5f * s, b = 0.42f * s;
	c.Fill(
	    [=](float x, float y) {
		    switch (dir) {
			    case kSymUp: return InTriangle(x, y, cx, cy - a, cx - b, cy + a * 0.6f, cx + b, cy + a * 0.6f);
			    case kSymDown: return InTriangle(x, y, cx, cy + a, cx - b, cy - a * 0.6f, cx + b, cy - a * 0.6f);
			    case kSymLeft: return InTriangle(x, y, cx - a, cy, cx + a * 0.6f, cy - b, cx + a * 0.6f, cy + b);
			    default: return InTriangle(x, y, cx + a, cy, cx - a * 0.6f, cy - b, cx - a * 0.6f, cy + b);
		    }
	    },
	    col);
}
// A key's label or symbol inside the box (x0, y0)-(x1, y1).
inline void KeyLabel(Canvas& c, const KeySpec& k, float x0, float y0, float x1, float y1) {
	const float s = y1 - y0, cx = (x0 + x1) / 2, cy = (y0 + y1) / 2 - s * 0.04f, w = std::max(3.0f, s * 0.075f);
	switch (k.sym) {
		case kSymSpace:
			c.Fill(Strokes({Seg(cx - 0.30f * s, cy - 0.04f * s, cx - 0.30f * s, cy + 0.12f * s), Seg(cx - 0.30f * s, cy + 0.12f * s, cx + 0.30f * s, cy + 0.12f * s),
			                Seg(cx + 0.30f * s, cy + 0.12f * s, cx + 0.30f * s, cy - 0.04f * s)},
			               w),
			       kWhite);
			return;
		case kSymBack:
			c.Fill(Strokes({Seg(cx - 0.16f * s, cy, cx + 0.28f * s, cy)}, w), kWhite);
			Arrow(c, cx - 0.20f * s, cy, 0.36f * s, kSymLeft, kWhite);
			return;
		case kSymEnter:
			c.Fill(Strokes({Seg(cx + 0.24f * s, cy - 0.22f * s, cx + 0.24f * s, cy + 0.08f * s), Seg(cx + 0.24f * s, cy + 0.08f * s, cx - 0.12f * s, cy + 0.08f * s)}, w),
			       kWhite);
			Arrow(c, cx - 0.18f * s, cy + 0.08f * s, 0.32f * s, kSymLeft, kWhite);
			return;
		case kSymShift: {
			const float pts[][2] = {{0, -0.30f}, {0.27f, -0.01f}, {0.12f, -0.01f}, {0.12f, 0.26f}, {-0.12f, 0.26f}, {-0.12f, -0.01f}, {-0.27f, -0.01f}, {0, -0.30f}};
			std::vector<Stroke> st;
			for (int i = 0; i + 1 < 8; i++) st.push_back(Seg(cx + pts[i][0] * s, cy + pts[i][1] * s, cx + pts[i + 1][0] * s, cy + pts[i + 1][1] * s));
			c.Fill(Strokes(st, w * 0.85f), kWhite);
			return;
		}
		case kSymUp:
		case kSymDown:
		case kSymLeft:
		case kSymRight: Arrow(c, cx, cy, 0.46f * s, k.sym, kWhite); return;
		default: break;
	}
	const bool one = k.label.size() == 1;
	const auto t   = FitText(k.label, cx, cy, s * (one ? 0.46f : 0.30f), s * (one ? 0.095f : 0.068f), (x1 - x0) * 0.74f);
	c.Fill(Shifted(t, s * 0.012f, s * 0.018f), kBlack, 0.35f);
	c.Fill(t, kWhite);
}
inline void KeyIcon(Canvas& c, const KeySpec& k, float x0 = 14, float y0 = 14, float x1 = 113.5f, float y1 = 113.5f) {
	Keycap(c, x0, y0, x1, y1, (y1 - y0) * 0.16f);
	KeyLabel(c, k, x0, y0, x1, y1 - (y1 - y0) * 0.08f);
}
// A mouse: white edge, dark body; `button` (1 left, 2 wheel, 3 right, 4 wheel, 5 / 6 side) lit white.
inline void Mouse(Canvas& c, float cx, float cy, float scale, int button) {
	const float hw = 28 * scale, hh = 54 * scale, e = 4.5f * scale, r = 28 * scale;
	const float x0 = cx - hw, x1 = cx + hw, y0 = cy - hh, y1 = cy + hh, split = y0 + 44 * scale;
	c.Fill(RoundRect(x0, y0, x1, y1, r, r, r, r), kWhite);
	const auto inner = RoundRect(x0 + e, y0 + e, x1 - e, y1 - e, r - e, r - e, r - e, r - e);
	c.Paint(inner, [=](float y) { return Mix(kDarkHi, kDark, std::clamp((y - y0) / (y1 - y0), 0.0f, 1.0f)); });
	if (button == 1 || button == 3) {
		const bool left = button == 1;
		c.Fill([=](float x, float y) { return inner(x, y) && y < split && (left ? x < cx : x > cx); }, kWhite);
	}
	c.Fill(Strokes({Seg(x0 + e, split, x1 - e, split), Seg(cx, y0 + e, cx, split)}, 3.5f * scale), kWhite);
	const float wy0 = y0 + 14 * scale, wy1 = y0 + 34 * scale, ww = 6 * scale;
	const bool  wheel = button == 2 || button == 4;
	c.Fill(RoundRect(cx - ww - 2.5f * scale, wy0 - 2.5f * scale, cx + ww + 2.5f * scale, wy1 + 2.5f * scale, ww + 2.5f * scale, ww + 2.5f * scale, ww + 2.5f * scale,
	                 ww + 2.5f * scale),
	       kWhite);
	c.Fill(RoundRect(cx - ww, wy0, cx + ww, wy1, ww, ww, ww, ww), wheel ? kWhite : kDark);
	if (button == 4) {
		Arrow(c, cx, wy0 - 9 * scale, 9 * scale, kSymUp, kWhite);
		Arrow(c, cx, wy1 + 9 * scale, 9 * scale, kSymDown, kWhite);
	}
	if (button == 5 || button == 6) c.Fill(RoundRect(x0 - 1, split + (button == 5 ? 10 : 26) * scale, x0 + 9 * scale, split + (button == 5 ? 22 : 38) * scale, 3, 3, 3, 3), kWhite);
}
// One input on a whole icon; with Shift, a Shift key at the bottom right.
inline void InputIcon(Canvas& c, const KeySpec& k) {
	if (!k.shift) {
		if (k.kind == 2) Mouse(c, 63.5f, 64.0f, 1.0f, k.mouse);
		else KeyIcon(c, k);
		return;
	}
	if (k.kind == 2) Mouse(c, 46.0f, 60.0f, 0.92f, k.mouse);
	else KeyIcon(c, k, 8, 8, 84, 84);
	KeySpec sh;
	sh.kind = 1, sh.sym = kSymShift;
	KeyIcon(c, sh, 70, 66, 122, 118);
}
// Two keys side by side (the D-pad's left / right and up / down).
inline void TwoKeys(Canvas& c, const KeySpec& a, const KeySpec& b) {
	KeyIcon(c, a, 8, 38, 60, 90);
	KeyIcon(c, b, 68, 38, 120, 90);
}
// The left stick: W A S D.
inline void Wasd(Canvas& c, const KeySpec& up, const KeySpec& left, const KeySpec& down, const KeySpec& right) {
	KeyIcon(c, up, 46.5f, 24, 81.5f, 59);
	KeyIcon(c, left, 6.5f, 65, 41.5f, 100);
	KeyIcon(c, down, 46.5f, 65, 81.5f, 100);
	KeyIcon(c, right, 86.5f, 65, 121.5f, 100);
}
// The right stick: the mouse moved.
inline void MouseMove(Canvas& c) {
	Mouse(c, 63.5f, 64.0f, 0.70f, 0);
	Arrow(c, 18, 64, 18, kSymLeft, kWhite);
	Arrow(c, 109, 64, 18, kSymRight, kWhite);
	Arrow(c, 63.5f, 13, 16, kSymUp, kWhite);
	Arrow(c, 63.5f, 115, 16, kSymDown, kWhite);
}

// The keyboard picture of a button by its file name; false: no input mapped to it (the pad's icon stays).
inline bool DrawKbm(const std::string& name, Canvas& c) {
	const auto one = [&](const char* control) {
		const KeySpec k = Spec(KbmHost(control));
		if (k.kind == 0) return false;
		InputIcon(c, k);
		return true;
	};
	const auto two = [&](const char* a, const char* b) {
		const KeySpec ka = Spec(KbmHost(a)), kb = Spec(KbmHost(b));
		if (ka.kind != 1 || kb.kind != 1) return false;
		TwoKeys(c, ka, kb);
		return true;
	};
	if (name == "button_cross") return one("Cross");
	if (name == "button_circle") return one("Circle");
	if (name == "button_square") return one("Square");
	if (name == "button_triangle") return one("Triangle");
	if (name == "l1") return one("L1");
	if (name == "r1") return one("R1");
	if (name == "l2") return one("L2");
	if (name == "r2") return one("R2");
	if (name == "l3") return one("L3");
	if (name == "r3") return one("R3");
	if (name == "options") return one("Options");
	if (name == "touchpad" || name == "touchpad_left") return one("TouchPad");
	if (name == "touchpad_right") return one("TouchPadRight") || one("TouchPad");
	if (name == "dpad_u") return one("Up");
	if (name == "dpad_d") return one("Down");
	if (name == "dpad_l") return one("Left");
	if (name == "dpad_r") return one("Right");
	if (name == "dpad_lr") return two("Left", "Right");
	if (name == "dpad_ud") return two("Up", "Down");
	if (name == "stick_r") return MouseMove(c), true;
	if (name == "stick_l") {
		const KeySpec u = Spec(KbmHost("LeftStickUp")), l = Spec(KbmHost("LeftStickLeft")), d = Spec(KbmHost("LeftStickDown")), r = Spec(KbmHost("LeftStickRight"));
		if (u.kind != 1 || l.kind != 1 || d.kind != 1 || r.kind != 1) return false;
		Wasd(c, u, l, d, r);
		return true;
	}
	if (name == "touchpad_swipe") {
		const KeySpec k = Spec(KbmHost("TouchPad"));
		if (k.kind != 1) return false;
		KeyIcon(c, k, 26, 22, 101, 97);
		const Rgb green = Hex(0x2fae5a);
		c.Fill(RoundRect(24, 111.5f, 92, 117.5f, 3, 3, 3, 3), green);
		c.Fill([](float x, float y) { return InTriangle(x, y, 88, 104.5f, 88, 124.5f, 107, 114.5f); }, green);
		return true;
	}
	return false; // share: nothing mapped to it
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
inline const std::vector<std::string>& Names() { // the 24 icons (uiglobal.cgpr's ButtonIcon_*), by index
	static const std::vector<std::string> n = {"button_cross", "button_circle", "button_square", "button_triangle", "l1", "r1", "l2", "r2",
	                                           "l3", "r3", "stick_l", "stick_r", "options", "share", "touchpad", "touchpad_left",
	                                           "touchpad_right", "touchpad_swipe", "dpad_u", "dpad_d", "dpad_l", "dpad_r", "dpad_lr", "dpad_ud"};
	return n;
}
inline int NameIndex(const std::string& name) {
	const auto& n = Names();
	const auto  it = std::find(n.begin(), n.end(), name);
	return it == n.end() ? -1 : static_cast<int>(it - n.begin());
}
constexpr uint8_t kMark[4] = {'B', 'T', 'N', 'I'}; // in the tail block's first 0x500 bytes: no mip uses them (zeros in the game's)

struct State {
	std::filesystem::path                      dir;   // the game's buttonicons/_ps5 folder (empty: no icon read yet)
	std::map<std::string, std::filesystem::path> files; // name -> the copy served at load
	std::map<uint64_t, std::pair<int, int>>    where; // guest address of an icon's texture -> its index, the style there
	std::map<int, std::vector<uint8_t>>        bodies; // (style << 8 | index) -> its 128 KiB (the hot swaps')
	std::map<uint64_t, uint64_t>               bases; // (iconos-nativas) icon address -> its CTexture's T# base (0: none known)
};
inline State& St() {
	static State s;
	return s;
}
inline std::mutex& Mx() {
	static std::mutex m;
	return m;
}

// Icon `index`'s 128 KiB in `style` (with the mark): drawn, or the game's own (PlayStation, the D-pad with Xbox, an
// unmapped key with the keyboard: the last pad's style). Empty: the game's file cannot be read as expected.
inline std::vector<uint8_t> Body(int index, int style) {
	const std::string& name = Names()[static_cast<size_t>(index)];
	Canvas             c;
	bool               drawn = false;
	if (style == kKbm) drawn = DrawKbm(name, c);
	if (!drawn && (style == kXbox || (style == kKbm && g_pad_kind.load() == kXbox))) drawn = Draw(name, c);
	std::vector<uint8_t> body;
	if (drawn) {
		const auto file = Ctxr(c);
		body.assign(file.begin() + kHeader, file.begin() + kHeader + kData);
	} else {
		std::ifstream in(St().dir / ("ps4_" + name + ".ctxr"), std::ios::binary);
		std::vector<uint8_t> file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
		if (file.size() != static_cast<size_t>(kFileSize) || std::memcmp(file.data(), kHeaderBytes, kHeader) != 0) return {};
		body.assign(file.begin() + kHeader, file.begin() + kHeader + kData);
	}
	std::memcpy(body.data(), kMark, 4);
	body[4] = static_cast<uint8_t>(index);
	body[5] = static_cast<uint8_t>(style);
	return body;
}
inline const char* StyleName(int s) { return s == kXbox ? "Xbox" : s == kKbm ? "teclado y raton" : "PlayStation"; }

} // namespace Detail

// The emulator's host write of guest memory (libAmpr.cpp: PrepareHostOverwrite, the bytes, FinishHostOverwrite).
// (iconos-nativas) `base`: the CTexture's T# base when known (a native texture's bytes go to the GPU, not to the RAM).
inline std::atomic<void (*)(uint64_t address, const uint8_t* data, uint64_t size, uint64_t base)> g_write {nullptr};

// A read of one of the game's button icons: the path of the port's copy (empty: read the game's own file).
inline std::filesystem::path RedirectRead(const std::filesystem::path& real) {
	const std::string name  = Detail::IconName(real);
	const int         index = Detail::NameIndex(name);
	if (index < 0) return {};
	std::scoped_lock lock(Detail::Mx());
	auto&            st = Detail::St();
	if (st.dir.empty()) {
		st.dir           = real.parent_path();
		const int forced = Forced();
		g_shown          = TargetStyle();
		g_active         = forced == 0;
		const int pad = g_pad_kind.load();
		std::printf("[iconos] mando detectado %s | iconos del juego: %s (%s)\n",
		            pad == kPs ? "PlayStation" : pad == kXbox ? "Xbox/XInput" : "ninguno aun", Detail::StyleName(g_shown.load()),
		            forced != 0 ? "elegido a mano en el lanzador" : "automatico: segun el mando usado");
		std::fflush(stdout);
	}
	if (Forced() == kPs) return {}; // nothing to change, ever
	if (auto it = st.files.find(name); it != st.files.end()) return it->second;
	std::filesystem::path out_path;
	std::error_code       ec;
	const auto            size = std::filesystem::file_size(real, ec);
	if (!ec && size == static_cast<uintmax_t>(Detail::kFileSize)) {
		const auto body = Detail::Body(index, g_shown.load());
		if (!body.empty()) {
			const auto dir = std::filesystem::temp_directory_path(ec) / "kyty-iconos-xbox";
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
			o.write(reinterpret_cast<const char*>(Detail::kHeaderBytes), Detail::kHeader);
			o.write(reinterpret_cast<const char*>(body.data()), Detail::kData);
			o.write(reinterpret_cast<const char*>(Detail::kTrailerBytes), Detail::kTrailer);
			if (!o.good()) out_path.clear();
		}
	}
	if (out_path.empty()) {
		std::printf("[iconos-botones] ps4_%s.ctxr: SIN cambios (%s)\n", name.c_str(),
		            ec ? "no se pudo leer o escribir" : "tamano o cabecera distintos: otra version del juego");
		std::fflush(stdout);
	}
	st.files[name] = out_path;
	return out_path;
}

inline void Kick();
// (iconos-teclado) Where the icons' textures are in guest memory: (1) the file read straight into the texture (AMPR,
// the 128 KiB body from file offset 65 to a 64 KiB-aligned address: CTexture's memory, FUN_007f9cf0 align 0x10000);
// (2) TextureCache::RegisterImage of a 128 KiB image whose bytes carry our mark (the body copied from the stream's
// buffer). An icon there in another style than the screen's (first shown after a switch) is rewritten at once.
inline void Note(uint64_t address, int index, int style, uint64_t base = 0) {
	bool stale = false;
	{
		std::scoped_lock lock(Detail::Mx());
		auto&            w = Detail::St().where[address];
		w                  = {index, style};
		if (base != 0 || Detail::St().bases.count(address) == 0) Detail::St().bases[address] = base;
		stale              = style != g_shown.load();
	}
	if (stale) Kick();
}
inline void NoteRead(const std::filesystem::path& real, uint64_t file_offset, uint64_t destination, uint64_t size) {
	if (!g_active.load(std::memory_order_relaxed) || file_offset != static_cast<uint64_t>(Detail::kHeader) || size < static_cast<uint64_t>(Detail::kData) ||
	    (destination & 0xffffu) != 0)
		return;
	const int index = Detail::NameIndex(Detail::IconName(real));
	if (index < 0) return;
	const auto* p = reinterpret_cast<const uint8_t*>(destination);
	if (std::memcmp(p, Detail::kMark, 4) != 0 || p[4] != index) return;
	Note(destination, index, p[5]);
}
inline void NoteImage(uint64_t address, uint64_t size) {
	if (size != static_cast<uint64_t>(Detail::kData) || !g_active.load(std::memory_order_relaxed) || (address & 0xffffu) != 0) return;
	const auto* p = reinterpret_cast<const uint8_t*>(address);
	if (std::memcmp(p, Detail::kMark, 4) != 0 || p[4] >= Detail::Names().size()) return;
	Note(address, p[4], p[5]);
}

// (iconos-nativas) [Ghidra] The game reads each ps4_*.ctxr whole (AprRead offset 0, log 20261209-092946-330) into a
// stream buffer and CTexture::SetCurrentStreamingChunk (0x901330) copies the body with the memcpy at 0x901459 into the
// texture (VirtualMemo, 64 KiB aligned). With KYTY_TEX_NATIVA (on by default) that copy goes straight to the GPU and
// never reaches the RAM (demonsSoulsCopy.cpp, TexDirecta::NativeChunkCopy): NoteRead (offset 65) and NoteImage (the
// mark read in the RAM) saw nothing -> "0 iconos reescritos". Here the copy's SOURCE carries the mark.
inline void NoteCopy(const void* destination, const void* source, uint64_t size, uint64_t base) {
	const auto d = reinterpret_cast<uint64_t>(destination);
	if ((d & 0xffffu) != 0 || size < 6 || source == nullptr || !g_active.load(std::memory_order_relaxed)) return;
	const auto* p = static_cast<const uint8_t*>(source);
	if (std::memcmp(p, Detail::kMark, 4) != 0 || p[4] >= Detail::Names().size() || p[5] > 3) return;
	Note(d, p[4], p[5], base);
}

// The icons in guest memory rewritten in the style the last device asks for (a thread of its own).
inline void SwapNow() {
	for (int round = 0; round < 8; round++) {
		const int target = TargetStyle(), shown = g_shown.load();
		if (g_write.load() == nullptr) { // (iconos-xbox2) said once; the textures keep their style, the texts follow anyway
			static std::atomic<bool> said {false};
			if (!said.exchange(true)) std::printf("[iconos-botones] cambio en caliente imposible: sin escritor de memoria\n"), std::fflush(stdout);
			g_shown = target;
			return;
		}
		std::vector<std::pair<uint64_t, int>> todo;
		std::map<uint64_t, uint64_t>          bases;
		{
			std::scoped_lock lock(Detail::Mx());
			for (const auto& [address, w]: Detail::St().where)
				if (w.second != target) todo.emplace_back(address, w.first);
			bases = Detail::St().bases;
		}
		if (todo.empty() && target == shown) return;
		const auto t0 = std::chrono::steady_clock::now();
		// (Drawn outside Mx: the render thread's NoteImage never waits for a drawing.)
		static std::mutex                        bodies_mutex;
		std::scoped_lock                         lock(bodies_mutex);
		size_t                                   written = 0;
		for (const auto& [address, index]: todo) {
			auto& b = Detail::St().bodies[target << 8 | index];
			if (b.empty()) b = Detail::Body(index, target);
			if (!b.empty()) {
				g_write.load()(address, b.data(), static_cast<uint64_t>(Detail::kData), bases.count(address) != 0 ? bases[address] : 0);
				written++;
			}
			std::scoped_lock wl(Detail::Mx()); // (one that cannot be drawn is not tried again)
			Detail::St().where[address] = {index, target};
		}
		g_shown = target;
		std::printf("[iconos-botones] cambio en caliente: %s -> %s, %zu iconos reescritos en memoria (%.1f ms)\n", Detail::StyleName(shown),
		            Detail::StyleName(target), written, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
		std::fflush(stdout);
	}
}
inline std::atomic<bool> g_busy {false};
// The swap thread, if none is running (it sees later changes in its loop).
inline void Kick() {
	if (!g_active.load() || g_shown.load() == 0 || g_write.load() == nullptr || g_busy.exchange(true)) return; // (iconos-xbox2)
	std::thread([] {
		for (;;) {
			std::this_thread::sleep_for(std::chrono::milliseconds(120)); // a burst of input: one switch, not one per event
			SwapNow();
			g_busy = false;
			bool stale = TargetStyle() != g_shown.load();
			{
				std::scoped_lock lock(Detail::Mx());
				for (const auto& [address, w]: Detail::St().where) stale = stale || w.second != g_shown.load();
			}
			if (!stale || g_busy.exchange(true)) return;
		}
	}).detach();
}
// window.cpp: a device was used (kPs / kXbox: a pad of that kind; kKbm: the keyboard or the mouse).
inline void NoteDevice(int device) {
	if (device == kPs || device == kXbox) g_pad_kind.store(device, std::memory_order_relaxed);
	if (g_device.exchange(device, std::memory_order_relaxed) == device) return;
	if (g_shown.load() != 0 && TargetStyle() != g_shown.load()) Kick();
}

// (iconos-teclado) An input's name in the port's texts (Spanish or English).
inline std::string KeyName(std::string host, bool es) {
	std::string pre;
	if (host.rfind("Shift+", 0) == 0) pre = es ? "May\xC3\xBAs + " : "Shift + ", host = host.substr(6);
	static const std::map<std::string, std::pair<const char*, const char*>> names = {
	    {"Mouse:Left", {"Clic izq.", "Left click"}},       {"Mouse:Right", {"Clic der.", "Right click"}},
	    {"Mouse:Middle", {"Clic central", "Middle click"}}, {"Mouse:WheelUp", {"Rueda", "Wheel"}},
	    {"Mouse:WheelDown", {"Rueda", "Wheel"}},           {"Mouse:X1", {"Rat\xC3\xB3n 4", "Mouse 4"}},
	    {"Mouse:X2", {"Rat\xC3\xB3n 5", "Mouse 5"}},       {"Space", {"Espacio", "Space"}},
	    {"Backspace", {"Retroceso", "Backspace"}},          {"Return", {"Intro", "Enter"}},
	    {"Escape", {"Esc", "Esc"}},                         {"Left Ctrl", {"Ctrl izq.", "Left Ctrl"}},
	    {"Left Shift", {"May\xC3\xBAs izq.", "Left Shift"}}, {"Up", {"Flecha arriba", "Up arrow"}},
	    {"Down", {"Flecha abajo", "Down arrow"}},           {"Left", {"Flecha izq.", "Left arrow"}},
	    {"Right", {"Flecha der.", "Right arrow"}}};
	if (const auto it = names.find(host); it != names.end()) return pre + (es ? it->second.first : it->second.second);
	return pre + host;
}

// The port's own texts (F1 / F2 / F3, avisos): the PlayStation names of the buttons as the style's (Xbox's, or with the
// keyboard the keys of the map). Only whole words, and the face buttons only beside a separator ("Cruz (A)",
// "Círculo / Esc", "Cuadrado:"): a word like "Croix" in "Croix gauche" (the French D-pad) stays. With the keyboard a
// pad name beside " / " goes (the text already names the key: "Intro / Cruz (A)" -> "Intro"), else it becomes its key.
inline std::string StyleText(const std::string& in, int style, bool es) {
	if (style != kXbox && style != kKbm) return in;
	struct Rep {
		const char* from;
		const char* to;
		bool        face;    // needs a separator after it
		const char* control; // hostInput.cpp's name (the keyboard map)
	};
	static const Rep reps[] = {
	    {"Cruz", "A", true, "Cross"}, {"Cross", "A", true, "Cross"}, {"Croix", "A", true, "Cross"}, {"Croce", "A", true, "Cross"},
	    {"Kreuz", "A", true, "Cross"}, {"Xis", "A", true, "Cross"}, {"C\xC3\xADrculo", "B", true, "Circle"}, {"Circle", "B", true, "Circle"},
	    {"Rond", "B", true, "Circle"}, {"Cerchio", "B", true, "Circle"}, {"Kreis", "B", true, "Circle"}, {"Cuadrado", "X", true, "Square"},
	    {"Square", "X", true, "Square"}, {"Carr\xC3\xA9", "X", true, "Square"}, {"Quadrato", "X", true, "Square"}, {"Quadrat", "X", true, "Square"},
	    {"Quadrado", "X", true, "Square"}, {"Tri\xC3\xA1ngulo", "Y", true, "Triangle"}, {"Triangle", "Y", true, "Triangle"},
	    {"Triangolo", "Y", true, "Triangle"}, {"Dreieck", "Y", true, "Triangle"}, {"Tri\xC3\xA2ngulo", "Y", true, "Triangle"},
	    {"L1", "LB", false, "L1"}, {"R1", "RB", false, "R1"}, {"L2", "LT", false, "L2"}, {"R2", "RT", false, "R2"}, {"L3", "LS", false, "L3"},
	    {"R3", "RS", false, "R3"}, {"OPTIONS", "MENU", false, "Options"}, {"Options", "Menu", false, "Options"}, {"Select", "View", false, "TouchPad"},
	    {"Panel t\xC3\xA1" "ctil", "View", false, "TouchPad"}, {"Touchpad", "View", false, "TouchPad"}};
	const auto word = [](unsigned char ch) { return std::isalnum(ch) != 0 || ch >= 0x80; };
	for (const auto& r: reps) // a bare name ("Cross", "L1") may be an id (control maps), not a text: kept
		if (in == r.from) return in;
	std::vector<std::pair<std::string, std::string>> kbm;
	if (style == kKbm) {
		for (const char* pad: {"Mando", "Controller", "Manette", "Controle"}) // a line about the pad itself stays
			if (in.rfind(pad, 0) == 0) return in;
		kbm = Detail::KbmBindings();
	}
	const auto starts_pad = [&](size_t at) {
		for (const auto& r: reps)
			if (in.compare(at, std::strlen(r.from), r.from) == 0) return true;
		return false;
	};
	size_t pad_end = std::string::npos; // out's size after the last pad name written as a key
	std::string out;
	out.reserve(in.size());
	for (size_t i = 0; i < in.size();) {
		bool done = false;
		if (i == 0 || !word(static_cast<unsigned char>(in[i - 1]))) {
			for (const auto& r: reps) {
				const size_t n = std::strlen(r.from);
				if (in.compare(i, n, r.from) != 0) continue;
				size_t e = i + n;
				if (e < in.size() && word(static_cast<unsigned char>(in[e]))) continue;
				bool paren = false;
				if (r.face) {
					// "Name (A)": the name and its Xbox letter; else only before a separator (or at the end).
					const std::string p = std::string(" (") + r.to + ")";
					paren               = in.compare(e, p.size(), p) == 0;
					const bool sep = paren || e == in.size() || in[e] == '/' || in[e] == ':' || in[e] == ')' || in[e] == ',' ||
					                 (in[e] == ' ' && e + 1 < in.size() && (in[e + 1] == '/' || in[e + 1] == ':' || in[e + 1] == '(' || in[e + 1] == '+')) ||
					                 in.compare(e, 3, " \xC2\xB7") == 0 || in.compare(e, 6, " para ") == 0 || in.compare(e, 4, " to ") == 0 ||
					                 in.compare(e, 4, " et ") == 0 || in.compare(e, 3, " o ") == 0 || in.compare(e, 4, " or ") == 0 || in.compare(e, 3, " y ") == 0;
					if (!sep) continue;
					if (paren) e += p.size();
				}
				if (style == kXbox) {
					out += r.to;
				} else {
					if (out.size() >= 3 && out.compare(out.size() - 3, 3, " / ") == 0 && pad_end != out.size() - 3) {
						out.resize(out.size() - 3); // "Intro / Cruz (A)" -> "Intro"
					} else if (in.compare(e, 3, " / ") == 0 && !starts_pad(e + 3)) {
						e += 3; // "Círculo / Esc" -> "Esc"
					} else {
						std::string host;
						for (const auto& [c, h]: kbm)
							if (c == r.control) {
								host = h;
								break;
							}
						out += host.empty() ? std::string(in, i, e - i) : KeyName(host, es);
						pad_end = out.size();
					}
				}
				i = e, done = true;
				break;
			}
		}
		if (!done) out += in[i++];
	}
	return out;
}
inline std::string XboxText(const std::string& in) { return StyleText(in, kXbox, true); }

} // namespace ButtonIcons
