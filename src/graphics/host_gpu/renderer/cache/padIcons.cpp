// (iconos-xbox) See padIcons.h.
#include "common/inputDevice.h"
#include "graphics/host_gpu/renderer/cache/padIcons.h"

#include "common/portHooks.h"

#include <algorithm>
#include <iterator>
#include <utility>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <unordered_map>
#include <unordered_set>

namespace Kyty::Graphics::PadIcons {

namespace {

// Built-in table: hash of the guest bytes of a texture -> its icons. Filled from a KYTY_WOLV_ICON_DUMP run (the
// hashes are numbers, not game data). "iconos-xbox.txt" beside the exe adds or overrides entries without a rebuild:
//   <hash hex> <name>                     the whole texture is one icon
//   <hash hex> <x> <y> <w> <h> <name>     one icon of an atlas (mip-0 texels); several lines per hash
struct BuiltIn {
	uint64_t    hash;
	uint32_t    x, y, w, h;
	const char* name;
};
constexpr BuiltIn kBuiltIn[] = {
    // From the KYTY_WOLV_ICON_DUMP run (395 textures), identified by eye after decoding. 76x76 BC7 prompts:
    {0xa3c0c25dd2eb2c04, 0, 0, 0, 0, "a"},      // cross
    {0x89dd4a70e9e964d1, 0, 0, 0, 0, "b"},      // circle
    {0xfa58464d2247cdf0, 0, 0, 0, 0, "x"},      // square
    {0xd16f57c409132a9e, 0, 0, 0, 0, "y"},      // triangle
    {0xf8f4e9134706dbbb, 0, 0, 0, 0, "y"},      // triangle (green-marked variant)
    {0xb123fabeabd1ceb0, 0, 0, 0, 0, "l"},      // L (left stick)
    {0x2b34bd0b8e72f3a1, 0, 0, 0, 0, "r"},      // R (right stick)
    {0x72bf560035b635df, 0, 0, 0, 0, "ls"},     // L3
    {0xa224083ffb164a7b, 0, 0, 0, 0, "rs"},     // R3
    {0xca81bcd4489a7b00, 0, 0, 0, 0, "dup"},    // d-pad up
    {0x1b5d0e80687fc77d, 0, 0, 0, 0, "ddown"},  // d-pad down
    {0x569ed2835d375fb1, 0, 0, 0, 0, "dleft"},  // d-pad left
    {0x93838bd0c0507b63, 0, 0, 0, 0, "dright"}, // d-pad right
    {0xf3659701b02f4de9, 0, 0, 0, 0, "menu"},   // OPTIONS
    // 88x56 BC7 shoulder tabs:
    {0x192e545956b36616, 0, 0, 0, 0, "lb"}, // L1
    {0x992e4a34d0df14a0, 0, 0, 0, 0, "rb"}, // R1
    {0x4653e877608dd98b, 0, 0, 0, 0, "lt"}, // L2
    {0x272497dff2315629, 0, 0, 0, 0, "rt"}, // R2
    // Others:
    {0x3bf9f1b21c0de920, 0, 0, 0, 0, "a"},      // 74x74 RGBA cross (accessibility prompt, blue mark)
    {0xdb968364752c9a4c, 0, 0, 0, 0, "view"},   // 80x64 BC7 touch pad (pause menu)
    {0xe0a06bd3b8afd5a8, 0, 0, 0, 0, "rs"},     // 128x128 BC7 R3 (large cap)
    {0x087150601eb2b0ef, 0, 0, 86, 56, "lt"},   // 196x56 RGBA "L2 / R2" atlas
    {0x087150601eb2b0ef, 86, 0, 24, 56, "slash"},
    {0x087150601eb2b0ef, 110, 0, 86, 56, "rt"},
    // The pad picture of Opciones -> Controles: ui/loaded/authored/art/textures/systemmenu/ps5_controller.texture
    // (toc: archive d/0/tex_ui, 1477x831 R8G8B8A8, premultiplied white lines), from the 2048 dump run.
    {0xee049a8680861e1a, 0, 0, 0, 0, "pad"},
};
// Big textures (over 1024) hashed only at these sizes: the pad picture, so no other big upload is hashed in play.
constexpr std::pair<uint32_t, uint32_t> kLargeSizes[] = {{1477, 831}};

std::once_flag                                      g_once;
std::unordered_map<uint64_t, std::vector<Entry>>    g_table;
std::mutex                                          g_dump_mutex;
std::unordered_set<uint64_t>                        g_dump_seen;
bool                                                g_has_large = false;
bool                                                g_large_any = false; // a "pad" line in iconos-xbox.txt: any size

void LoadTable() {
	for (const auto& b: kBuiltIn) {
		if (b.name != nullptr) g_table[b.hash].push_back({b.x, b.y, b.w, b.h, b.name});
	}
	for (const auto& [h, v]: g_table) {
		if (IsPad(v)) g_has_large = true;
	}
	FILE* f = std::fopen("iconos-xbox.txt", "r");
	if (f == nullptr) return;
	std::unordered_set<uint64_t> replaced;
	char line[256];
	while (std::fgets(line, sizeof(line), f) != nullptr) {
		if (line[0] == '#' || line[0] == '\n') continue;
		unsigned long long hash = 0;
		unsigned x = 0, y = 0, w = 0, h = 0;
		char name[32] = {};
		Entry e;
		if (std::sscanf(line, "%llx %u %u %u %u %31s", &hash, &x, &y, &w, &h, name) == 6) {
			e = {x, y, w, h, name};
		} else if (std::sscanf(line, "%llx %31s", &hash, name) == 2) {
			e.name = name;
		} else {
			continue;
		}
		if (replaced.insert(hash).second) g_table[hash].clear(); // the file overrides the built-in entry
		if (e.name == "pad") g_large_any = true;
		g_table[hash].push_back(e);
	}
	std::fclose(f);
	g_has_large = false;
	for (const auto& [h, v]: g_table) {
		if (IsPad(v)) g_has_large = true;
	}
	std::fprintf(stderr, "[iconos-xbox] %zu textures in the table%s\n", g_table.size(), g_has_large ? " (with pad)" : "");
}

// ---- Drawing: RGBA in [0,1], coverage by 4x4 supersampling over a unit square. ----
struct Rgba {
	float r = 0, g = 0, b = 0, a = 0;
};
struct Seg {
	float x0, y0, x1, y1;
};
float SegDist(float px, float py, const Seg& s) {
	const float dx = s.x1 - s.x0, dy = s.y1 - s.y0;
	const float l2 = dx * dx + dy * dy;
	float       t  = l2 > 0 ? ((px - s.x0) * dx + (py - s.y0) * dy) / l2 : 0;
	t              = std::clamp(t, 0.0f, 1.0f);
	const float ex = px - (s.x0 + t * dx), ey = py - (s.y0 + t * dy);
	return std::sqrt(ex * ex + ey * ey);
}
// A stroke font of our own, in a box x 0..1, y 0..1 (y down): A-Z, 0-9 and a few signs (the key labels).
void Glyph(char c, std::vector<Seg>& out) {
	auto L = [&](float a, float b, float d, float e) { out.push_back({a, b, d, e}); };
	auto P = [&](std::initializer_list<float> v) { // a polyline x0 y0 x1 y1 ...
		const float* p = v.begin();
		for (size_t i = 2; i + 1 < v.size(); i += 2) L(p[i - 2], p[i - 1], p[i], p[i + 1]);
	};
	auto arc = [&](float cx, float cy, float rx, float ry, float a0, float a1) {
		const int n = 10;
		for (int i = 0; i < n; i++) {
			const float t0 = a0 + (a1 - a0) * i / n, t1 = a0 + (a1 - a0) * (i + 1) / n;
			L(cx + rx * std::cos(t0), cy + ry * std::sin(t0), cx + rx * std::cos(t1), cy + ry * std::sin(t1));
		}
	};
	constexpr float kPi = 3.14159265f;
	if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
	switch (c) {
		case 'A': L(0.0f, 1, 0.5f, 0); L(0.5f, 0, 1, 1); L(0.22f, 0.6f, 0.78f, 0.6f); break;
		case 'B':
			L(0.1f, 0, 0.1f, 1); L(0.1f, 0, 0.6f, 0); L(0.1f, 0.48f, 0.65f, 0.48f); L(0.1f, 1, 0.65f, 1);
			arc(0.6f, 0.24f, 0.28f, 0.24f, -kPi / 2, kPi / 2); arc(0.65f, 0.74f, 0.3f, 0.26f, -kPi / 2, kPi / 2);
			break;
		case 'C': arc(0.55f, 0.5f, 0.45f, 0.5f, kPi * 0.25f, kPi * 1.75f); break;
		case 'D': L(0.1f, 0, 0.1f, 1); L(0.1f, 0, 0.45f, 0); L(0.1f, 1, 0.45f, 1); arc(0.45f, 0.5f, 0.5f, 0.5f, -kPi / 2, kPi / 2); break;
		case 'E': P({0.9f, 0, 0.1f, 0, 0.1f, 1, 0.9f, 1}); L(0.1f, 0.5f, 0.7f, 0.5f); break;
		case 'F': P({0.9f, 0, 0.1f, 0, 0.1f, 1}); L(0.1f, 0.5f, 0.7f, 0.5f); break;
		case 'G': arc(0.55f, 0.5f, 0.45f, 0.5f, kPi * 0.25f, kPi * 1.85f); P({0.55f, 0.55f, 0.95f, 0.55f, 0.95f, 0.85f}); break;
		case 'H': L(0.1f, 0, 0.1f, 1); L(0.9f, 0, 0.9f, 1); L(0.1f, 0.5f, 0.9f, 0.5f); break;
		case 'I': L(0.5f, 0, 0.5f, 1); L(0.25f, 0, 0.75f, 0); L(0.25f, 1, 0.75f, 1); break;
		case 'J': P({0.85f, 0, 0.85f, 0.7f}); arc(0.5f, 0.7f, 0.35f, 0.3f, 0, kPi); break;
		case 'K': L(0.1f, 0, 0.1f, 1); P({0.9f, 0, 0.1f, 0.6f}); L(0.35f, 0.42f, 0.9f, 1); break;
		case 'L': L(0.15f, 0, 0.15f, 1); L(0.15f, 1, 0.9f, 1); break;
		case 'M': P({0.05f, 1, 0.05f, 0, 0.5f, 0.6f, 0.95f, 0, 0.95f, 1}); break;
		case 'N': P({0.1f, 1, 0.1f, 0, 0.9f, 1, 0.9f, 0}); break;
		case 'O': arc(0.5f, 0.5f, 0.45f, 0.5f, 0, 2 * kPi); break;
		case 'P': P({0.1f, 1, 0.1f, 0, 0.6f, 0}); L(0.1f, 0.52f, 0.6f, 0.52f); arc(0.6f, 0.26f, 0.3f, 0.26f, -kPi / 2, kPi / 2); break;
		case 'Q': arc(0.5f, 0.5f, 0.45f, 0.5f, 0, 2 * kPi); L(0.6f, 0.7f, 0.95f, 1.05f); break;
		case 'R':
			L(0.1f, 0, 0.1f, 1); L(0.1f, 0, 0.6f, 0); L(0.1f, 0.52f, 0.6f, 0.52f);
			arc(0.6f, 0.26f, 0.3f, 0.26f, -kPi / 2, kPi / 2); L(0.5f, 0.52f, 0.95f, 1);
			break;
		case 'S':
			arc(0.5f, 0.26f, 0.4f, 0.26f, -0.1f, -kPi * 1.5f + 0.0f);
			arc(0.5f, 0.74f, 0.4f, 0.26f, -kPi / 2, kPi * 0.9f);
			break;
		case 'T': L(0.0f, 0, 1, 0); L(0.5f, 0, 0.5f, 1); break;
		case 'U': P({0.1f, 0, 0.1f, 0.6f}); P({0.9f, 0, 0.9f, 0.6f}); arc(0.5f, 0.6f, 0.4f, 0.4f, 0, kPi); break;
		case 'V': P({0.0f, 0, 0.5f, 1, 1, 0}); break;
		case 'W': P({0.0f, 0, 0.25f, 1, 0.5f, 0.4f, 0.75f, 1, 1, 0}); break;
		case 'X': L(0.05f, 0, 0.95f, 1); L(0.95f, 0, 0.05f, 1); break;
		case 'Y': L(0.0f, 0, 0.5f, 0.5f); L(1, 0, 0.5f, 0.5f); L(0.5f, 0.5f, 0.5f, 1); break;
		case 'Z': P({0.1f, 0, 0.9f, 0, 0.1f, 1, 0.9f, 1}); break;
		case '0': arc(0.5f, 0.5f, 0.4f, 0.5f, 0, 2 * kPi); L(0.75f, 0.15f, 0.25f, 0.85f); break;
		case '1': P({0.25f, 0.2f, 0.55f, 0, 0.55f, 1}); L(0.25f, 1, 0.85f, 1); break;
		case '2': arc(0.5f, 0.28f, 0.4f, 0.28f, -kPi, 0.35f); P({0.85f, 0.42f, 0.1f, 1, 0.9f, 1}); break;
		case '3': arc(0.5f, 0.26f, 0.38f, 0.26f, -kPi * 0.9f, kPi / 2); arc(0.5f, 0.74f, 0.4f, 0.26f, -kPi / 2, kPi * 0.9f); break;
		case '4': P({0.7f, 1, 0.7f, 0, 0.05f, 0.7f, 0.95f, 0.7f}); break;
		case '5': P({0.85f, 0, 0.2f, 0, 0.15f, 0.45f, 0.5f, 0.42f}); arc(0.5f, 0.7f, 0.4f, 0.28f, -kPi / 2, kPi * 0.85f); break;
		case '6': arc(0.5f, 0.7f, 0.4f, 0.3f, 0, 2 * kPi); P({0.1f, 0.7f, 0.2f, 0.3f, 0.45f, 0.02f, 0.8f, 0}); break;
		case '7': P({0.1f, 0, 0.9f, 0, 0.35f, 1}); break;
		case '8': arc(0.5f, 0.26f, 0.34f, 0.26f, 0, 2 * kPi); arc(0.5f, 0.74f, 0.4f, 0.26f, 0, 2 * kPi); break;
		case '9': arc(0.5f, 0.3f, 0.4f, 0.3f, 0, 2 * kPi); P({0.9f, 0.3f, 0.8f, 0.7f, 0.55f, 0.98f, 0.2f, 1}); break;
		case '-': L(0.15f, 0.5f, 0.85f, 0.5f); break;
		case '+': L(0.1f, 0.5f, 0.9f, 0.5f); L(0.5f, 0.1f, 0.5f, 0.9f); break;
		case '.': L(0.45f, 0.95f, 0.55f, 0.95f); break;
		case ',': L(0.55f, 0.85f, 0.4f, 1.1f); break;
		case '/': L(0.85f, 0, 0.15f, 1); break;
		case '^': P({0.15f, 0.45f, 0.5f, 0.05f, 0.85f, 0.45f}); break;   // arrow up (head)
		case '<': P({0.85f, 0.1f, 0.2f, 0.5f, 0.85f, 0.9f}); break;
		case '>': P({0.15f, 0.1f, 0.8f, 0.5f, 0.15f, 0.9f}); break;
		case '\x01': // shift: an outlined up arrow
			P({0.5f, 0, 0.98f, 0.5f, 0.72f, 0.5f, 0.72f, 1, 0.28f, 1, 0.28f, 0.5f, 0.02f, 0.5f, 0.5f, 0});
			break;
		case '\x02': // arrow up
			L(0.5f, 0.05f, 0.5f, 0.95f); P({0.15f, 0.4f, 0.5f, 0.05f, 0.85f, 0.4f}); break;
		case '\x03': // arrow down
			L(0.5f, 0.05f, 0.5f, 0.95f); P({0.15f, 0.6f, 0.5f, 0.95f, 0.85f, 0.6f}); break;
		case '\x04': // arrow left
			L(0.05f, 0.5f, 0.95f, 0.5f); P({0.45f, 0.15f, 0.05f, 0.5f, 0.45f, 0.85f}); break;
		case '\x05': // arrow right
			L(0.05f, 0.5f, 0.95f, 0.5f); P({0.55f, 0.15f, 0.95f, 0.5f, 0.55f, 0.85f}); break;
		case '\x06': // enter
			P({0.9f, 0.05f, 0.9f, 0.65f, 0.1f, 0.65f}); P({0.4f, 0.35f, 0.1f, 0.65f, 0.4f, 0.95f}); break;
		case '\x07': // space bar: an open bracket
			P({0.0f, 0.55f, 0.0f, 0.85f, 1.0f, 0.85f, 1.0f, 0.55f}); break;
		default: break;
	}
}

struct Canvas {
	uint32_t          w, h;
	std::vector<Rgba> px;
	Canvas(uint32_t w_, uint32_t h_): w(w_), h(h_), px(size_t {w_} * h_) {}
	// Paints `inside(u, v)` (u, v in 0..1 of the rect) with colour c over the rect, alpha by coverage.
	template <typename F>
	void Paint(float rx, float ry, float rw, float rh, Rgba c, F inside) {
		const int x0 = std::max(0, static_cast<int>(std::floor(rx))), y0 = std::max(0, static_cast<int>(std::floor(ry)));
		const int x1 = std::min<int>(w, static_cast<int>(std::ceil(rx + rw)));
		const int y1 = std::min<int>(h, static_cast<int>(std::ceil(ry + rh)));
		for (int y = y0; y < y1; y++) {
			for (int x = x0; x < x1; x++) {
				int hit = 0;
				for (int sy = 0; sy < 4; sy++) {
					for (int sx = 0; sx < 4; sx++) {
						const float u = (x + (sx + 0.5f) / 4 - rx) / rw, v = (y + (sy + 0.5f) / 4 - ry) / rh;
						if (u >= 0 && u <= 1 && v >= 0 && v <= 1 && inside(u, v)) hit++;
					}
				}
				if (hit == 0) continue;
				const float a = c.a * hit / 16.0f;
				auto&       d = px[size_t {static_cast<uint32_t>(y)} * w + x];
				const float o = a + d.a * (1 - a);
				if (o > 0) {
					d.r = (c.r * a + d.r * d.a * (1 - a)) / o;
					d.g = (c.g * a + d.g * d.a * (1 - a)) / o;
					d.b = (c.b * a + d.b * d.a * (1 - a)) / o;
				}
				d.a = o;
			}
		}
	}
};

// Colours sampled from the game's own prompts (76x76 / 88x56 BC7 icons): navy body, warm beige ring and glyph,
// grey-beige stick lip, muted outline. Stored as they are (the game keeps these bytes in UNORM textures).
constexpr Rgba C8(int r, int g, int b, float a = 1) {
	return {r / 255.0f, g / 255.0f, b / 255.0f, a};
}
constexpr Rgba kNavy = C8(3, 30, 43), kNavyA = C8(3, 30, 43, 0.82f), kBeige = C8(207, 201, 175),
               kLip = C8(156, 158, 142), kArm = C8(80, 94, 93), kEdge = C8(104, 101, 89, 0.5f), kWhite = C8(255, 255, 255);
// The face letters keep the usual Xbox hues, toned down to sit with the game's palette.
constexpr Rgba kGreen = C8(132, 184, 108), kRed = C8(214, 112, 100), kBlue = C8(106, 154, 214), kYellow = C8(226, 194, 98);

void Text(Canvas& cv, float rx, float ry, float rw, float rh, const char* text, Rgba c, float cx, float cy,
          float size, float weight = 0.12f) {
	const size_t n   = std::strlen(text);
	const float  k   = rh / rw; // glyph widths in u, heights in v: keep the glyphs upright in non-square rects
	const float  gw  = size * 0.62f * k, gap = size * 0.2f * k;
	const float  tw  = n * gw + (n - 1) * gap;
	const float  sx0 = cx - tw / 2, sy0 = cy - size / 2;
	std::vector<Seg> segs;
	for (size_t i = 0; i < n; i++) {
		std::vector<Seg> g;
		Glyph(text[i], g);
		for (auto s: g) {
			const float ox = sx0 + i * (gw + gap);
			segs.push_back({ox + s.x0 * gw, sy0 + s.y0 * size, ox + s.x1 * gw, sy0 + s.y1 * size});
		}
	}
	// Strokes measured in pixels so non-square rects keep round strokes.
	const float stroke = size * weight * std::min(rw, rh);
	cv.Paint(rx, ry, rw, rh, c, [&](float u, float v) {
		for (const auto& s: segs) {
			const Seg p {s.x0 * rw, s.y0 * rh, s.x1 * rw, s.y1 * rh};
			if (SegDist(u * rw, v * rh, p) <= stroke) return true;
		}
		return false;
	});
}

bool InCircle(float u, float v, float r, float cx = 0.5f, float cy = 0.5f) {
	const float dx = u - cx, dy = v - cy;
	return dx * dx + dy * dy <= r * r;
}
// Rounded rectangle with its own radius per corner (tl, tr, br, bl), all in pixels.
bool InCorners(float X, float Y, float x0, float y0, float x1, float y1, float tl, float tr, float br, float bl) {
	if (X < x0 || X > x1 || Y < y0 || Y > y1) return false;
	auto corner = [&](float cx, float cy, float r, bool left, bool top) {
		const bool inBox = (left ? X < cx : X > cx) && (top ? Y < cy : Y > cy);
		return !inBox || (X - cx) * (X - cx) + (Y - cy) * (Y - cy) <= r * r;
	};
	return corner(x0 + tl, y0 + tl, tl, true, true) && corner(x1 - tr, y0 + tr, tr, false, true) &&
	       corner(x1 - br, y1 - br, br, false, false) && corner(x0 + bl, y1 - bl, bl, true, false);
}

// ---- Line drawing (the pad picture): coverage by 4x4 supersampling, each segment only over its own box. ----
struct Lines {
	uint32_t           w, h;
	std::vector<float> cov;
	Lines(uint32_t w_, uint32_t h_): w(w_), h(h_), cov(size_t {w_} * h_) {}
	void Seg(float x0, float y0, float x1, float y1, float r) { // pixels
		const int bx0 = std::max(0, static_cast<int>(std::floor(std::min(x0, x1) - r - 1)));
		const int by0 = std::max(0, static_cast<int>(std::floor(std::min(y0, y1) - r - 1)));
		const int bx1 = std::min<int>(w, static_cast<int>(std::ceil(std::max(x0, x1) + r + 1)));
		const int by1 = std::min<int>(h, static_cast<int>(std::ceil(std::max(y0, y1) + r + 1)));
		const Kyty::Graphics::PadIcons::Seg s {x0, y0, x1, y1};
		for (int y = by0; y < by1; y++) {
			for (int x = bx0; x < bx1; x++) {
				int hit = 0;
				for (int sy = 0; sy < 4; sy++) {
					for (int sx = 0; sx < 4; sx++) {
						if (SegDist(x + (sx + 0.5f) / 4, y + (sy + 0.5f) / 4, s) <= r) hit++;
					}
				}
				float& c = cov[size_t {static_cast<uint32_t>(y)} * w + x];
				c        = std::max(c, hit / 16.0f);
			}
		}
	}
};
struct P2 {
	float x, y;
};
// Smooth closed (or open) curve through the points: Catmull-Rom, 12 steps a span.
std::vector<P2> Spline(const std::vector<P2>& p, bool closed) {
	std::vector<P2> out;
	const int       n     = static_cast<int>(p.size());
	const int       spans = closed ? n : n - 1;
	auto at = [&](int i) { return closed ? p[(i % n + n) % n] : p[std::clamp(i, 0, n - 1)]; };
	for (int i = 0; i < spans; i++) {
		const P2 a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2);
		for (int k = 0; k < 12; k++) {
			const float t = k / 12.0f, t2 = t * t, t3 = t2 * t;
			out.push_back({0.5f * (2 * b.x + (-a.x + c.x) * t + (2 * a.x - 5 * b.x + 4 * c.x - d.x) * t2 + (-a.x + 3 * b.x - 3 * c.x + d.x) * t3),
			               0.5f * (2 * b.y + (-a.y + c.y) * t + (2 * a.y - 5 * b.y + 4 * c.y - d.y) * t2 + (-a.y + 3 * b.y - 3 * c.y + d.y) * t3)});
		}
	}
	out.push_back(closed ? out.front() : p.back());
	return out;
}

// Our own front view of a pad with Xbox markings (A B X Y, LB RB LT RT, View / Menu, no logo, no touch pad), drawn in
// the pixel frame of the game's ps5_controller.texture (1477x831 RGBA, ui/loaded/authored/art/textures/systemmenu):
// every control sits where the game's picture has the same function, so the guide lines of Opciones -> Controles
// (drawn by the menu at fixed spots over the picture) still land on the right control. Thin premultiplied white
// lines on transparent, like the game's (its texels are r = g = b = a).
void DrawPad(Canvas& cv, float rx, float ry, float rw, float rh) {
	const float kx = rw / 1477.0f, ky = rh / 831.0f; // design units = the original's texels
	Lines       ln(cv.w, cv.h);
	const float lw = std::max(0.6f, 1.25f * std::min(kx, ky));
	auto X = [&](float x) { return rx + x * kx; };
	auto Y = [&](float y) { return ry + y * ky; };
	auto poly = [&](const std::vector<P2>& q, float width) {
		for (size_t i = 1; i < q.size(); i++) ln.Seg(X(q[i - 1].x), Y(q[i - 1].y), X(q[i].x), Y(q[i].y), width);
	};
	auto mirror = [](std::vector<P2> q) {
		for (auto& p: q) p.x = 1477.0f - p.x;
		return q;
	};
	auto circle = [&](float cx, float cy, float r, float width) {
		std::vector<P2> q;
		for (int i = 0; i <= 72; i++) q.push_back({cx + r * std::cos(i * 6.2831853f / 72), cy + r * std::sin(i * 6.2831853f / 72)});
		poly(q, width);
	};
	auto text = [&](const char* t, float cx, float cy, float size) {
		const size_t n  = std::strlen(t);
		const float  gw = size * 0.62f, gap = size * 0.22f, tw = n * gw + (n - 1) * gap;
		for (size_t i = 0; i < n; i++) {
			std::vector<Seg> g;
			Glyph(t[i], g);
			for (auto sg: g) {
				const float x0 = cx - tw / 2 + i * (gw + gap);
				poly({{x0 + sg.x0 * gw, cy - size / 2 + sg.y0 * size}, {x0 + sg.x1 * gw, cy - size / 2 + sg.y1 * size}}, lw);
			}
		}
	};
	// Body: one smooth outline, wide shoulders and two rounded grips, within the original's frame (4..1472, 96..829).
	const std::vector<P2> half = {{738, 118}, {560, 112}, {400, 104}, {270, 118}, {175, 160}, {110, 225}, {62, 320},
	                              {26, 450}, {8, 590}, {14, 710}, {60, 800}, {140, 826}, {225, 800}, {300, 760},
	                              {380, 745}, {500, 762}, {620, 752}, {700, 742}};
	std::vector<P2> body = half;
	body.push_back({738, 742});
	for (int i = static_cast<int>(half.size()) - 1; i >= 1; i--) body.push_back({1477.0f - half[i].x, half[i].y});
	poly(Spline(body, true), lw * 1.3f);
	// Bumpers over the shoulders (the original's L1 / R1 spot) and triggers behind them (L2 / R2).
	const std::vector<P2> lb = {{168, 168}, {200, 122}, {262, 92}, {340, 84}, {378, 98}, {372, 124}};
	const std::vector<P2> lt = {{205, 96}, {200, 44}, {228, 12}, {290, 4}, {340, 18}, {356, 56}, {352, 88}};
	for (const auto& q: {lb, lt}) {
		poly(Spline(q, false), lw);
		poly(Spline(mirror(q), false), lw);
	}
	text("LB", 320, 108, 22);
	text("RB", 1157, 108, 22);
	text("LT", 290, 50, 26);
	text("RT", 1187, 50, 26);
	// D-pad where the original has its arrows (centre 262, 436): a plus in a round well.
	{
		const float cx = 262, cy = 436, a = 26, l = 74;
		circle(cx, cy, 96, lw * 0.9f);
		poly({{cx - a, cy - l}, {cx + a, cy - l}, {cx + a, cy - a}, {cx + l, cy - a}, {cx + l, cy + a}, {cx + a, cy + a},
		      {cx + a, cy + l}, {cx - a, cy + l}, {cx - a, cy + a}, {cx - l, cy + a}, {cx - l, cy - a}, {cx - a, cy - a},
		      {cx - a, cy - l}},
		     lw);
	}
	// Face buttons on the original's four spots: Y top, X left, B right, A bottom.
	circle(1214, 340, 46, lw); text("Y", 1214, 340, 34);
	circle(1100, 436, 46, lw); text("X", 1100, 436, 34);
	circle(1324, 432, 46, lw); text("B", 1324, 432, 34);
	circle(1208, 532, 46, lw); text("A", 1208, 532, 34);
	// Sticks on the original's spots: rim, cap, the cap's inner dish.
	for (const float cx: {496.0f, 980.0f}) {
		circle(cx, 624, 98, lw);
		circle(cx, 624, 70, lw);
		circle(cx, 624, 50, lw * 0.8f);
	}
	// View (two overlapping boxes) on the Share spot, Menu (three lines) on the Options spot.
	circle(376, 282, 30, lw);
	poly({{360, 268}, {382, 268}, {382, 286}, {360, 286}, {360, 268}}, lw);
	poly({{370, 278}, {392, 278}, {392, 296}, {370, 296}, {370, 278}}, lw);
	circle(1101, 282, 30, lw);
	for (const float y: {270.0f, 282.0f, 294.0f}) poly({{1087, y}, {1115, y}}, lw);
	// Centre, below where the touch pad was: a small round share-style button; nothing else, no logo.
	poly(Spline({{708, 470}, {768, 470}, {776, 482}, {768, 494}, {708, 494}, {700, 482}}, true), lw);
	// Composite: premultiplied white like the game's texels.
	for (uint32_t y = 0; y < cv.h; y++) {
		for (uint32_t x = 0; x < cv.w; x++) {
			const float a = ln.cov[size_t {y} * cv.w + x] * 0.62f;
			if (a <= 0) continue;
			auto&       d = cv.px[size_t {y} * cv.w + x];
			const float o = a + d.a * (1 - a);
			d.r = d.g = d.b = d.a = o;
		}
	}
}

void DrawIcon(Canvas& cv, const std::string& name, float rx, float ry, float rw, float rh) {
	if (name == "pad") {
		DrawPad(cv, rx, ry, rw, rh);
		return;
	}
	// Shoulder buttons use the whole rect (the game's are 88x56 tabs); the rest a centred square.
	if (name == "lb" || name == "rb" || name == "lt" || name == "rt") {
		const bool  trig = name[1] == 't', right = name[0] == 'r';
		const float W = rw, H = rh, big = H * 0.42f, small = H * 0.16f, sweep = H * 0.85f;
		auto shape = [&](float inset) {
			return [=](float u, float v) {
				const float X = u * W, Y = v * H, x0 = W * 0.04f + inset, y0 = H * 0.08f + inset, x1 = W * 0.96f - inset,
				            y1 = H * 0.92f - inset;
				if (!trig) return InCorners(X, Y, x0, y0, x1, y1, big - inset, big - inset, small, small);
				return InCorners(X, Y, x0, y0, x1, y1, small, small, right ? sweep - inset : small, right ? small : sweep - inset);
			};
		};
		cv.Paint(rx, ry, rw, rh, kEdge, shape(0));
		cv.Paint(rx, ry, rw, rh, kNavy, shape(std::max(1.0f, H * 0.05f)));
		const char* t = name == "lb" ? "LB" : name == "rb" ? "RB" : name == "lt" ? "LT" : "RT";
		Text(cv, rx, ry, rw, rh, t, kBeige, trig ? (right ? 0.44f : 0.56f) : 0.5f, 0.52f, 0.42f, 0.11f);
		return;
	}
	if (name == "slash") {
		cv.Paint(rx, ry, rw, rh, kBeige, [&](float u, float v) {
			const Seg s {0.62f * rw, 0.3f * rh, 0.38f * rw, 0.7f * rh};
			return SegDist(u * rw, v * rh, s) <= std::max(1.0f, rh * 0.035f);
		});
		return;
	}
	const float s = std::min(rw, rh);
	rx += (rw - s) / 2;
	ry += (rh - s) / 2;
	rw = rh = s;
	auto disc = [&](Rgba c, float r, float cx = 0.5f, float cy = 0.5f) {
		cv.Paint(rx, ry, rw, rh, c, [=](float u, float v) { return InCircle(u, v, r, cx, cy); });
	};
	auto ring = [&](Rgba c, float r0, float r1) {
		cv.Paint(rx, ry, rw, rh, c, [=](float u, float v) { return InCircle(u, v, r1) && !InCircle(u, v, r0); });
	};
	// Face button like the game's: dark disc, thin beige ring, the glyph in the middle.
	auto face = [&](const char* letter, Rgba c) {
		disc(kNavyA, 0.43f);
		ring(kBeige, 0.405f, 0.445f);
		Text(cv, rx, ry, rw, rh, letter, c, 0.5f, 0.5f, 0.40f, 0.13f);
	};
	// Stick like the game's L/R/L3/R3: a dark cap over a grey-beige lip.
	auto stick = [&](const char* t) {
		disc(kLip, 0.42f, 0.5f, 0.56f);
		disc(kNavy, 0.40f, 0.5f, 0.47f);
		Text(cv, rx, ry, rw, rh, t, kBeige, 0.5f, 0.47f, t[1] != 0 ? 0.26f : 0.32f, 0.14f);
	};
	auto dpad = [&](int lit) { // lit: 0 none, 1 up, 2 down, 3 left, 4 right
		disc(kNavyA, 0.44f);
		ring(kLip, 0.42f, 0.46f);
		auto arm = [](int which, float u, float v) {
			const float a = 0.12f;
			switch (which) {
				case 1: return InCorners(u, v, 0.5f - a, 0.12f, 0.5f + a, 0.5f, 0.04f, 0.04f, 0, 0);
				case 2: return InCorners(u, v, 0.5f - a, 0.5f, 0.5f + a, 0.88f, 0, 0, 0.04f, 0.04f);
				case 3: return InCorners(u, v, 0.12f, 0.5f - a, 0.5f, 0.5f + a, 0.04f, 0, 0, 0.04f);
				default: return InCorners(u, v, 0.5f, 0.5f - a, 0.88f, 0.5f + a, 0, 0.04f, 0.04f, 0);
			}
		};
		for (int i = 1; i <= 4; i++) {
			cv.Paint(rx, ry, rw, rh, i == lit ? kBeige : kArm, [=](float u, float v) { return arm(i, u, v); });
		}
	};
	if (name == "a") face("A", kGreen);
	else if (name == "b") face("B", kRed);
	else if (name == "x") face("X", kBlue);
	else if (name == "y") face("Y", kYellow);
	else if (name == "ls" || name == "l3") stick("LS");
	else if (name == "rs" || name == "r3") stick("RS");
	else if (name == "l") stick("L");
	else if (name == "r") stick("R");
	else if (name == "dpad") dpad(0);
	else if (name == "dup") dpad(1);
	else if (name == "ddown") dpad(2);
	else if (name == "dleft") dpad(3);
	else if (name == "dright") dpad(4);
	else if (name == "menu") {
		disc(kNavyA, 0.43f);
		ring(kBeige, 0.405f, 0.445f);
		cv.Paint(rx, ry, rw, rh, kBeige, [](float u, float v) {
			return InCorners(u, v, 0.31f, 0.33f, 0.69f, 0.39f, 0.03f, 0.03f, 0.03f, 0.03f) ||
			       InCorners(u, v, 0.31f, 0.47f, 0.69f, 0.53f, 0.03f, 0.03f, 0.03f, 0.03f) ||
			       InCorners(u, v, 0.31f, 0.61f, 0.69f, 0.67f, 0.03f, 0.03f, 0.03f, 0.03f);
		});
	} else if (name == "view") {
		disc(kNavyA, 0.43f);
		ring(kBeige, 0.405f, 0.445f);
		auto box = [](float u, float v, float x0, float y0) {
			const float x1 = x0 + 0.26f, y1 = y0 + 0.22f;
			const bool  in = u >= x0 && u <= x1 && v >= y0 && v <= y1;
			const bool  hole = u >= x0 + 0.05f && u <= x1 - 0.05f && v >= y0 + 0.05f && v <= y1 - 0.05f;
			return in && !hole;
		};
		cv.Paint(rx, ry, rw, rh, kBeige, [box](float u, float v) { return box(u, v, 0.28f, 0.32f) || box(u, v, 0.44f, 0.46f); });
	}
}

// ---- (kbm) Keyboard / mouse icons: the keys of the current map (InputDevice::KeyFor), drawn in the game's style
// (navy key top, beige edge and label, like its own prompts). Our own drawings, no game or vendor art. ----

// The icon name (a, b, lb, ...) -> the pad action whose key it shows.
const char* ActionOf(const std::string& name) {
	if (name == "a") return "Cross";
	if (name == "b") return "Circle";
	if (name == "x") return "Square";
	if (name == "y") return "Triangle";
	if (name == "lb") return "L1";
	if (name == "rb") return "R1";
	if (name == "lt") return "L2";
	if (name == "rt") return "R2";
	if (name == "ls" || name == "l3") return "L3";
	if (name == "rs" || name == "r3") return "R3";
	if (name == "dup") return "Up";
	if (name == "ddown") return "Down";
	if (name == "dleft") return "Left";
	if (name == "dright") return "Right";
	if (name == "menu") return "Options";
	if (name == "view") return "TouchPad";
	return nullptr;
}

// An SDL key name -> the label on the key top (special keys as signs: \x01 shift, \x02-\x05 arrows, \x06 enter,
// \x07 space). Mouse buttons: "" (drawn as a mouse).
std::string KeyLabel(const std::string& key) {
	auto has = [&](const char* t) { return key.find(t) != std::string::npos; };
	if (key.empty() || key.starts_with("Mouse:")) return "";
	if (key == "Space") return "\x07";
	if (has("Shift")) return "\x01";
	if (has("Ctrl")) return "CTRL";
	if (has("Alt")) return "ALT";
	if (key == "Escape") return "ESC";
	if (key == "Tab") return "TAB";
	if (key == "Return" || key == "Keypad Enter") return "\x06";
	if (key == "Backspace") return "\x04";
	if (key == "Up") return "\x02";
	if (key == "Down") return "\x03";
	if (key == "Left") return "\x04";
	if (key == "Right") return "\x05";
	if (key.starts_with("Keypad ") && key.size() == 8) return key.substr(7);
	std::string out;
	for (char c: key) {
		if (c == ' ') continue;
		out += static_cast<char>(c >= 'a' && c <= 'z' ? c - 32 : c);
		if (out.size() == 4) break;
	}
	return out;
}

std::string CurrentKey(const char* action) {
	static std::mutex  m;
	static uint32_t    rev = ~0u;
	static std::string user;
	std::scoped_lock   lock {m};
	const uint32_t     now = InputDevice::g_map_rev.load(std::memory_order_acquire);
	if (now != rev) {
		rev  = now;
		user = InputDevice::GetMap();
	}
	return InputDevice::KeyFor(action, user);
}

// The label's text size (v units) so it fits the key top's width (u units, 0..1 of the rect).
float LabelSize(const std::string& t, float k, float room, float max) {
	const float n = static_cast<float>(std::max<size_t>(t.size(), 1));
	return std::min(max, room / (k * (0.62f * n + 0.2f * (n - 1))));
}

// One key top over the rect (whole rect, rounded), its label centred.
void KeyCap(Canvas& cv, float rx, float ry, float rw, float rh, const std::string& label) {
	const float r = std::min(rw, rh) * 0.2f;
	auto shape = [=](float inset) {
		return [=](float u, float v) {
			return InCorners(u * rw, v * rh, inset, inset, rw - inset, rh - inset, r - inset * 0.5f, r - inset * 0.5f,
			                 r - inset * 0.5f, r - inset * 0.5f);
		};
	};
	const float edge = std::max(1.0f, std::min(rw, rh) * 0.045f);
	cv.Paint(rx, ry, rw, rh, kBeige, shape(std::min(rw, rh) * 0.06f));
	cv.Paint(rx, ry, rw, rh, kNavy, shape(std::min(rw, rh) * 0.06f + edge));
	const float k = rh / rw;
	if (label == "\x07") { // space: a wide bracket
		Text(cv, rx, ry, rw, rh, "\x07", kBeige, 0.5f, 0.42f, LabelSize("\x07", k, 0.7f, 0.6f), 0.08f);
		return;
	}
	Text(cv, rx, ry, rw, rh, label.c_str(), kBeige, 0.5f, 0.52f, LabelSize(label, k, 0.66f, 0.46f), 0.11f);
}

// A mouse, the given button lit (Mouse:Left / Right / Middle / WheelUp / WheelDown / X1 / X2, or "move": arrows).
void MouseIcon(Canvas& cv, float rx, float ry, float rw, float rh, const std::string& key) {
	const float s = std::min(rw, rh);
	rx += (rw - s) / 2;
	ry += (rh - s) / 2;
	const float x0 = 0.29f, x1 = 0.71f, y0 = 0.1f, y1 = 0.9f, split = 0.42f;
	auto body = [=](float inset) {
		return [=](float u, float v) {
			return InCorners(u * s, v * s, (x0 + inset) * s, (y0 + inset) * s, (x1 - inset) * s, (y1 - inset) * s,
			                 (0.2f - inset) * s, (0.2f - inset) * s, (0.2f - inset) * s, (0.2f - inset) * s);
		};
	};
	cv.Paint(rx, ry, s, s, kBeige, body(0));
	cv.Paint(rx, ry, s, s, kNavy, body(0.035f));
	const bool left = key == "Mouse:Left", right = key == "Mouse:Right";
	if (left || right) {
		cv.Paint(rx, ry, s, s, kBeige, [=](float u, float v) {
			return body(0.035f)(u, v) && v < split && (left ? u < 0.49f : u > 0.51f);
		});
	}
	const float lw = 0.018f;
	cv.Paint(rx, ry, s, s, kBeige, [=](float u, float v) {
		return (std::abs(v - split) < lw && u > x0 && u < x1) || (std::abs(u - 0.5f) < lw && v > y0 && v < split);
	});
	const bool wheel = key.starts_with("Mouse:Wheel") || key == "Mouse:Middle";
	cv.Paint(rx, ry, s, s, wheel ? kBeige : kLip, [=](float u, float v) {
		return InCorners(u, v, 0.455f, 0.19f, 0.545f, 0.35f, 0.04f, 0.04f, 0.04f, 0.04f);
	});
	if (key == "Mouse:WheelUp") Text(cv, rx, ry, s, s, "\x02", kBeige, 0.86f, 0.22f, 0.22f, 0.12f);
	if (key == "Mouse:WheelDown") Text(cv, rx, ry, s, s, "\x03", kBeige, 0.86f, 0.3f, 0.22f, 0.12f);
	if (key == "Mouse:X1" || key == "Mouse:X2") {
		const float yy = key == "Mouse:X1" ? 0.6f : 0.47f;
		cv.Paint(rx, ry, s, s, kBeige, [=](float u, float v) { return u > 0.22f && u < 0.29f && v > yy && v < yy + 0.1f; });
	}
	if (key == "move") {
		Text(cv, rx, ry, s, s, "\x04", kBeige, 0.13f, 0.5f, 0.2f, 0.12f);
		Text(cv, rx, ry, s, s, "\x05", kBeige, 0.87f, 0.5f, 0.2f, 0.12f);
	}
}

// One icon of the game's in the keyboard set.
void DrawKeyIcon(Canvas& cv, const std::string& name, float rx, float ry, float rw, float rh) {
	if (name == "slash") {
		DrawIcon(cv, name, rx, ry, rw, rh);
		return;
	}
	if (name == "r") { // the camera: the mouse
		MouseIcon(cv, rx, ry, rw, rh, "move");
		return;
	}
	if (name == "l") { // moving: the four movement keys, W over A S D
		const float s = std::min(rw, rh), x = rx + (rw - s) / 2, y = ry + (rh - s) / 2, k = s * 0.33f, g = s * 0.005f;
		const float top = y + s * 0.14f;
		KeyCap(cv, x + (s - k) / 2, top, k - g, k - g, KeyLabel(CurrentKey("LeftStickUp")));
		for (int i = 0; i < 3; i++) {
			static const char* kAct[3] = {"LeftStickLeft", "LeftStickDown", "LeftStickRight"};
			KeyCap(cv, x + s * 0.005f + i * k, top + k, k - g, k - g, KeyLabel(CurrentKey(kAct[i])));
		}
		return;
	}
	const char* action = ActionOf(name);
	if (action == nullptr) {
		DrawIcon(cv, name, rx, ry, rw, rh); // nothing of the map (shouldn't happen): the Xbox one
		return;
	}
	const std::string key = CurrentKey(action);
	if (key.starts_with("Mouse:")) {
		MouseIcon(cv, rx, ry, rw, rh, key);
		return;
	}
	const std::string label = KeyLabel(key);
	// Wide rects (the 88x56 shoulder tabs) take the whole rect; long labels and space a wide key; the rest square.
	const bool wide = rw > rh * 1.2f || label.size() > 1 || label == "\x07";
	float      w = rw, h = rh;
	if (!wide) w = h = std::min(rw, rh) * 0.86f;
	else {
		w = rw * 0.96f;
		h = std::min(rh, rw * 0.62f) * 0.86f;
	}
	KeyCap(cv, rx + (rw - w) / 2, ry + (rh - h) / 2, w, h, label.empty() ? "?" : label);
}

// The picture of Opciones -> Controles in the keyboard set: a key top (or the mouse, or W A S D) on each spot where the
// game's pad picture has that control, so the menu's guide lines still land on them; thin white lines like the game's.
void DrawKeysPad(Canvas& cv, float rx, float ry, float rw, float rh) {
	const float kx = rw / 1477.0f, ky = rh / 831.0f;
	Lines       ln(cv.w, cv.h);
	const float lw = std::max(0.6f, 1.25f * std::min(kx, ky));
	auto X = [&](float x) { return rx + x * kx; };
	auto Y = [&](float y) { return ry + y * ky; };
	auto poly = [&](const std::vector<P2>& q, float width) {
		for (size_t i = 1; i < q.size(); i++) ln.Seg(X(q[i - 1].x), Y(q[i - 1].y), X(q[i].x), Y(q[i].y), width);
	};
	auto text = [&](const std::string& t, float cx, float cy, float size) {
		const size_t n  = t.size();
		const float  gw = size * 0.62f, gap = size * 0.22f, tw = n * gw + (n - 1) * gap;
		for (size_t i = 0; i < n; i++) {
			std::vector<Seg> g;
			Glyph(t[i], g);
			for (auto sg: g) {
				const float x0 = cx - tw / 2 + i * (gw + gap);
				poly({{x0 + sg.x0 * gw, cy - size / 2 + sg.y0 * size}, {x0 + sg.x1 * gw, cy - size / 2 + sg.y1 * size}}, lw);
			}
		}
	};
	auto rrect = [&](float x0, float y0, float x1, float y1, float r) {
		std::vector<P2> q;
		const float cx[4] = {x1 - r, x1 - r, x0 + r, x0 + r}, cy[4] = {y0 + r, y1 - r, y1 - r, y0 + r};
		for (int c = 0; c < 4; c++) {
			for (int i = 0; i <= 8; i++) {
				const float a = (-90.0f + c * 90.0f + i * 90.0f / 8) * 3.14159265f / 180.0f;
				q.push_back({cx[c] + r * std::cos(a), cy[c] + r * std::sin(a)});
			}
		}
		q.push_back(q.front());
		poly(q, lw);
	};
	auto mouse = [&](float cx, float cy, const std::string& key) {
		rrect(cx - 62, cy - 100, cx + 62, cy + 100, 52);
		poly({{cx - 62, cy - 18}, {cx + 62, cy - 18}}, lw);
		poly({{cx, cy - 100}, {cx, cy - 18}}, lw);
		rrect(cx - 9, cy - 78, cx + 9, cy - 40, 8);
		if (key == "Mouse:Left") text("L", cx - 30, cy - 55, 26);
		if (key == "Mouse:Right") text("R", cx + 30, cy - 55, 26);
		if (key == "move") {
			text("\x04", cx - 100, cy, 34);
			text("\x05", cx + 100, cy, 34);
		}
	};
	auto cap = [&](const char* action, float cx, float cy, float w, float h) {
		const std::string key = CurrentKey(action);
		if (key.starts_with("Mouse:")) {
			rrect(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, 14);
			// a small mouse inside, its button marked
			rrect(cx - 16, cy - 26, cx + 16, cy + 26, 14);
			poly({{cx - 16, cy - 4}, {cx + 16, cy - 4}}, lw);
			poly({{cx, cy - 26}, {cx, cy - 4}}, lw);
			if (key == "Mouse:Left") poly({{cx - 12, cy - 16}, {cx - 4, cy - 16}}, lw * 2.5f);
			if (key == "Mouse:Right") poly({{cx + 4, cy - 16}, {cx + 12, cy - 16}}, lw * 2.5f);
			if (key.starts_with("Mouse:Wheel") || key == "Mouse:Middle") poly({{cx, cy - 20}, {cx, cy - 10}}, lw * 2.5f);
			return;
		}
		std::string label = KeyLabel(key);
		if (label.empty()) label = "?";
		rrect(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, 14);
		const float n = static_cast<float>(label.size());
		text(label, cx, cy, std::min(h * 0.45f, (w * 0.78f) / (0.62f * n + 0.22f * (n - 1))));
	};
	// A keyboard's outline behind the keys (left and middle) and the mouse on the right stick's spot.
	rrect(40, 150, 1420, 800, 40);
	cap("L2", 290, 44, 96, 62);
	cap("R2", 1187, 44, 96, 62);
	cap("L1", 320, 116, 96, 62);
	cap("R1", 1157, 116, 96, 62);
	cap("Up", 262, 366, 64, 64);
	cap("Down", 262, 506, 64, 64);
	cap("Left", 192, 436, 64, 64);
	cap("Right", 332, 436, 64, 64);
	cap("Triangle", 1214, 340, 92, 80);
	cap("Square", 1100, 436, 92, 80);
	cap("Circle", 1324, 432, 92, 80);
	cap("Cross", 1208, 532, 92, 80);
	cap("TouchPad", 376, 282, 92, 60);
	cap("Options", 1101, 282, 92, 60);
	cap("L3", 496, 744, 120, 56);
	cap("R3", 980, 760, 96, 56);
	// Moving: W over A S D on the left stick's spot.
	cap("LeftStickUp", 496, 590, 64, 64);
	cap("LeftStickLeft", 426, 660, 64, 64);
	cap("LeftStickDown", 496, 660, 64, 64);
	cap("LeftStickRight", 566, 660, 64, 64);
	mouse(980, 624, "move");
	for (uint32_t y = 0; y < cv.h; y++) {
		for (uint32_t x = 0; x < cv.w; x++) {
			const float a = ln.cov[size_t {y} * cv.w + x] * 0.62f;
			if (a <= 0) continue;
			auto&       d = cv.px[size_t {y} * cv.w + x];
			const float o = a + d.a * (1 - a);
			d.r = d.g = d.b = d.a = o;
		}
	}
}

// ---- Encoders ----
struct Px8 {
	uint8_t r, g, b, a;
};
Px8 To8(const Rgba& c, bool srgb) {
	auto ch = [srgb](float v) {
		v = std::clamp(v, 0.0f, 1.0f);
		(void)srgb; // stored as drawn: the game keeps its UI colours as these bytes (UNORM and sRGB alike)
		return static_cast<uint8_t>(std::lround(v * 255));
	};
	const uint8_t a = static_cast<uint8_t>(std::lround(std::clamp(c.a, 0.0f, 1.0f) * 255));
	return {ch(c.r), ch(c.g), ch(c.b), a};
}
uint16_t To565(const Px8& p) {
	return static_cast<uint16_t>(((p.r >> 3) << 11) | ((p.g >> 2) << 5) | (p.b >> 3));
}
Px8 From565(uint16_t v) {
	const uint8_t r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31;
	return {static_cast<uint8_t>(r << 3 | r >> 2), static_cast<uint8_t>(g << 2 | g >> 4), static_cast<uint8_t>(b << 3 | b >> 2), 255};
}
void EncodeBc1Color(const Px8* p, bool punch, uint8_t* out) {
	Px8 lo {255, 255, 255, 0}, hi {0, 0, 0, 0};
	bool any = false;
	for (int i = 0; i < 16; i++) {
		if (punch && p[i].a < 128) continue;
		any  = true;
		lo   = {std::min(lo.r, p[i].r), std::min(lo.g, p[i].g), std::min(lo.b, p[i].b), 0};
		hi   = {std::max(hi.r, p[i].r), std::max(hi.g, p[i].g), std::max(hi.b, p[i].b), 0};
	}
	if (!any) lo = hi = {0, 0, 0, 0};
	uint16_t c0 = To565(hi), c1 = To565(lo);
	const bool three = punch; // 3-colour mode (c0 <= c1) keeps index 3 transparent
	if (three ? c0 > c1 : c0 < c1) std::swap(c0, c1);
	if (!three && c0 == c1) c1 = c0 > 0 ? c0 - 1 : 0, c0 = c0 > 0 ? c0 : 1;
	const Px8 e0 = From565(c0), e1 = From565(c1);
	Px8       pal[4];
	pal[0] = e0;
	pal[1] = e1;
	if (c0 > c1) {
		pal[2] = {static_cast<uint8_t>((2 * e0.r + e1.r) / 3), static_cast<uint8_t>((2 * e0.g + e1.g) / 3), static_cast<uint8_t>((2 * e0.b + e1.b) / 3), 255};
		pal[3] = {static_cast<uint8_t>((e0.r + 2 * e1.r) / 3), static_cast<uint8_t>((e0.g + 2 * e1.g) / 3), static_cast<uint8_t>((e0.b + 2 * e1.b) / 3), 255};
	} else {
		pal[2] = {static_cast<uint8_t>((e0.r + e1.r) / 2), static_cast<uint8_t>((e0.g + e1.g) / 2), static_cast<uint8_t>((e0.b + e1.b) / 2), 255};
		pal[3] = {0, 0, 0, 0};
	}
	uint32_t idx = 0;
	for (int i = 0; i < 16; i++) {
		int best = 0, bd = INT32_MAX;
		if (punch && p[i].a < 128) {
			best = 3;
		} else {
			for (int k = 0; k < (c0 > c1 ? 4 : 3); k++) {
				const int dr = p[i].r - pal[k].r, dg = p[i].g - pal[k].g, db = p[i].b - pal[k].b;
				const int d = dr * dr + dg * dg + db * db;
				if (d < bd) bd = d, best = k;
			}
		}
		idx |= static_cast<uint32_t>(best) << (2 * i);
	}
	std::memcpy(out, &c0, 2);
	std::memcpy(out + 2, &c1, 2);
	std::memcpy(out + 4, &idx, 4);
}
void EncodeBc4Alpha(const Px8* p, uint8_t* out) {
	uint8_t lo = 255, hi = 0;
	for (int i = 0; i < 16; i++) lo = std::min(lo, p[i].a), hi = std::max(hi, p[i].a);
	if (hi == lo) hi = lo < 255 ? lo + 1 : lo, lo = hi - 1;
	int pal[8] = {hi, lo};
	for (int k = 1; k < 7; k++) pal[k + 1] = ((7 - k) * hi + k * lo) / 7;
	uint64_t bits = 0;
	for (int i = 0; i < 16; i++) {
		int best = 0, bd = 1 << 30;
		for (int k = 0; k < 8; k++) {
			const int d = std::abs(p[i].a - pal[k]);
			if (d < bd) bd = d, best = k;
		}
		bits |= static_cast<uint64_t>(best) << (3 * i);
	}
	out[0] = hi;
	out[1] = lo;
	for (int i = 0; i < 6; i++) out[2 + i] = static_cast<uint8_t>(bits >> (8 * i));
}
// BC7 mode 6: RGBA 7.7.7.7 + p-bit endpoints, 4-bit indices.
void EncodeBc7(const Px8* p, uint8_t* out) {
	int lo[4] = {255, 255, 255, 255}, hi[4] = {0, 0, 0, 0};
	for (int i = 0; i < 16; i++) {
		const int c[4] = {p[i].r, p[i].g, p[i].b, p[i].a};
		for (int k = 0; k < 4; k++) lo[k] = std::min(lo[k], c[k]), hi[k] = std::max(hi[k], c[k]);
	}
	int e0[4], e1[4]; // 7-bit, p-bit 0 for e0 and 1 for e1 picked per rounding below
	int p0 = 0, p1 = 1;
	for (int k = 0; k < 4; k++) e0[k] = std::min(127, lo[k] >> 1), e1[k] = std::min(127, hi[k] >> 1);
	auto full = [](int v7, int pb) { return (v7 << 1) | pb; };
	static constexpr int kW[16] = {0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64};
	int idx[16];
	for (int i = 0; i < 16; i++) {
		const int c[4] = {p[i].r, p[i].g, p[i].b, p[i].a};
		int       best = 0, bd = 1 << 30;
		for (int w = 0; w < 16; w++) {
			int d = 0;
			for (int k = 0; k < 4; k++) {
				const int v = ((64 - kW[w]) * full(e0[k], p0) + kW[w] * full(e1[k], p1) + 32) >> 6;
				d += (v - c[k]) * (v - c[k]);
			}
			if (d < bd) bd = d, best = w;
		}
		idx[i] = best;
	}
	if (idx[0] >= 8) { // the anchor index's top bit is implicit 0: swap the endpoints
		std::swap(e0, e1);
		std::swap(p0, p1);
		for (int& v: idx) v = 15 - v;
	}
	std::memset(out, 0, 16);
	int  pos = 0;
	auto put = [&](uint32_t v, int n) {
		for (int b = 0; b < n; b++, pos++) {
			if ((v >> b) & 1u) out[pos >> 3] |= static_cast<uint8_t>(1u << (pos & 7));
		}
	};
	put(1u << 6, 7);
	for (int k = 0; k < 4; k++) put(e0[k], 7), put(e1[k], 7);
	put(p0, 1);
	put(p1, 1);
	put(idx[0], 3);
	for (int i = 1; i < 16; i++) put(idx[i], 4);
}

enum class Kind { None, Rgba8, Bgra8, Bc1, Bc2, Bc3, Bc7 };
Kind KindOf(vk::Format f, bool* srgb) {
	using F = vk::Format;
	*srgb   = false;
	switch (f) {
		case F::eR8G8B8A8Srgb: *srgb = true; [[fallthrough]];
		case F::eR8G8B8A8Unorm: return Kind::Rgba8;
		case F::eB8G8R8A8Srgb: *srgb = true; [[fallthrough]];
		case F::eB8G8R8A8Unorm: return Kind::Bgra8;
		case F::eBc1RgbaSrgbBlock: case F::eBc1RgbSrgbBlock: *srgb = true; [[fallthrough]];
		case F::eBc1RgbaUnormBlock: case F::eBc1RgbUnormBlock: return Kind::Bc1;
		case F::eBc2SrgbBlock: *srgb = true; [[fallthrough]];
		case F::eBc2UnormBlock: return Kind::Bc2;
		case F::eBc3SrgbBlock: *srgb = true; [[fallthrough]];
		case F::eBc3UnormBlock: return Kind::Bc3;
		case F::eBc7SrgbBlock: *srgb = true; [[fallthrough]];
		case F::eBc7UnormBlock: return Kind::Bc7;
		default: return Kind::None;
	}
}

} // namespace

bool Enabled() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_WOLV_XBOX_ICONS");
		return (v == nullptr || v[0] != '0') && std::getenv("KYTY_WOLV_PAD_TYPE") != nullptr; // the port only
	}();
	return on;
}
bool DumpEnabled() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_WOLV_ICON_DUMP");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
bool WantXbox() {
	const int v = PortHooks::g_pad_xbox.load(std::memory_order_relaxed);
	// -1: the port's menu has not synced Tipo de mando yet (first frames of the first menu) = Automático, not "PS".
	if (v == 0 || v == 1 || v == 3) return v == 1;
	// Automático: Xbox icons ONLY with an Xbox / compatible pad detected; a PlayStation pad or no pad: the game's own.
	const int a = InputDevice::Active();
	if (a == InputDevice::kPadXbox || a == InputDevice::kPadPs) return a == InputDevice::kPadXbox;
	return InputDevice::g_last_pad.load(std::memory_order_relaxed) == InputDevice::kPadXbox;
}
int WantSet() {
	const int v = PortHooks::g_pad_xbox.load(std::memory_order_relaxed);
	const int keys = 2 + 4 * static_cast<int>(InputDevice::g_map_rev.load(std::memory_order_relaxed) & 0xffffff);
	if (v == 3) return keys; // Tipo de mando = Teclado
	// Automatic: the keyboard / mouse in use (and keyboard play on) shows its keys; otherwise as WantXbox.
	if ((v == 2 || v == -1) && InputDevice::Active() == InputDevice::kKeyboard &&
	    InputDevice::g_kbm_enabled.load(std::memory_order_relaxed)) {
		return keys;
	}
	return WantXbox() ? 1 : 0;
}
const std::vector<Entry>* Lookup(uint64_t hash) {
	std::call_once(g_once, LoadTable);
	const auto it = g_table.find(hash);
	return it == g_table.end() ? nullptr : &it->second;
}
bool HasLarge() {
	std::call_once(g_once, LoadTable);
	return g_has_large;
}
void LogReplaced(uint64_t hash, const std::vector<Entry>& entries) {
	static std::mutex                   m;
	static std::unordered_set<uint64_t> logged;
	std::scoped_lock                    lock {m};
	if (!logged.insert(hash).second) return;
	std::string names;
	for (const auto& e: entries) names += (names.empty() ? "" : "+") + e.name;
	std::fprintf(stderr, "[iconos-xbox] sustituido %s (%016llx)\n", names.c_str(), static_cast<unsigned long long>(hash));
}
bool LargeSize(uint32_t w, uint32_t h) {
	std::call_once(g_once, LoadTable);
	if (!g_has_large) return false;
	if (g_large_any) return true;
	return std::any_of(std::begin(kLargeSizes), std::end(kLargeSizes), [&](const auto& s) { return s.first == w && s.second == h; });
}
bool IsPad(const std::vector<Entry>& entries) {
	return std::any_of(entries.begin(), entries.end(), [](const Entry& e) { return e.name == "pad"; });
}
const std::vector<Entry>* PadBySize(uint32_t w, uint32_t h, vk::Format format, uint64_t* hash) {
	std::call_once(g_once, LoadTable);
	bool srgb = false;
	if (KindOf(format, &srgb) != Kind::Rgba8 ||
	    !std::any_of(std::begin(kLargeSizes), std::end(kLargeSizes), [&](const auto& s) { return s.first == w && s.second == h; })) {
		return nullptr;
	}
	for (const auto& [hh, v]: g_table) {
		if (IsPad(v)) {
			*hash = hh;
			return &v;
		}
	}
	return nullptr;
}
bool FormatSupported(vk::Format format) {
	bool srgb = false;
	return KindOf(format, &srgb) != Kind::None;
}
uint64_t LevelBytes(vk::Format format, uint32_t w, uint32_t h, uint32_t row_texels) {
	bool       srgb = false;
	const auto k    = KindOf(format, &srgb);
	const auto row  = std::max(row_texels, w);
	if (k == Kind::Rgba8 || k == Kind::Bgra8) return uint64_t {row} * h * 4;
	const uint64_t blocks = uint64_t {(row + 3) / 4} * ((h + 3) / 4);
	return blocks * (k == Kind::Bc1 ? 8 : 16);
}
void Render(const std::vector<Entry>& entries, vk::Format format, uint32_t w, uint32_t h, uint32_t row_texels,
            uint32_t scale_x, uint32_t scale_y, uint8_t* dst, int set) {
	bool       srgb = false;
	const auto k    = KindOf(format, &srgb);
	Canvas     cv(std::max(w, 1u), std::max(h, 1u));
	const bool keys = set >= 2;
	auto draw = [&](const std::string& name, float x, float y, float ww, float hh) {
		if (!keys) DrawIcon(cv, name, x, y, ww, hh);
		else if (name == "pad") DrawKeysPad(cv, x, y, ww, hh);
		else DrawKeyIcon(cv, name, x, y, ww, hh);
	};
	for (const auto& e: entries) {
		if (e.w == 0) {
			draw(e.name, 0, 0, static_cast<float>(w), static_cast<float>(h));
		} else {
			draw(e.name, static_cast<float>(e.x) / scale_x, static_cast<float>(e.y) / scale_y,
			     static_cast<float>(e.w) / scale_x, static_cast<float>(e.h) / scale_y);
		}
	}
	const auto row = std::max(row_texels, w);
	if (k == Kind::Rgba8 || k == Kind::Bgra8) {
		for (uint32_t y = 0; y < h; y++) {
			for (uint32_t x = 0; x < w; x++) {
				const Px8 p = To8(cv.px[size_t {y} * w + x], srgb);
				uint8_t*  d = dst + (size_t {y} * row + x) * 4;
				d[0] = k == Kind::Rgba8 ? p.r : p.b;
				d[1] = p.g;
				d[2] = k == Kind::Rgba8 ? p.b : p.r;
				d[3] = p.a;
			}
		}
		return;
	}
	const uint32_t bw = (row + 3) / 4, bh = (h + 3) / 4;
	const uint32_t bsize = k == Kind::Bc1 ? 8 : 16;
	for (uint32_t by = 0; by < bh; by++) {
		for (uint32_t bx = 0; bx < bw; bx++) {
			Px8 blk[16];
			for (int i = 0; i < 16; i++) {
				const uint32_t x = std::min(bx * 4 + (i & 3), w - 1), y = std::min(by * 4 + (i >> 2), h - 1);
				blk[i] = To8(cv.px[size_t {y} * w + x], srgb);
			}
			uint8_t* out = dst + (size_t {by} * bw + bx) * bsize;
			switch (k) {
				case Kind::Bc1: EncodeBc1Color(blk, true, out); break;
				case Kind::Bc2: {
					uint64_t a = 0;
					for (int i = 0; i < 16; i++) a |= static_cast<uint64_t>(blk[i].a >> 4) << (4 * i);
					std::memcpy(out, &a, 8);
					EncodeBc1Color(blk, false, out + 8);
					break;
				}
				case Kind::Bc3: EncodeBc4Alpha(blk, out); EncodeBc1Color(blk, false, out + 8); break;
				default: EncodeBc7(blk, out); break;
			}
		}
	}
}

bool DumpFirstSeen(uint64_t hash) {
	std::scoped_lock lock {g_dump_mutex};
	return g_dump_seen.size() < 3000 && g_dump_seen.insert(hash).second;
}
void DumpWrite(uint64_t hash, uint32_t w, uint32_t h, uint32_t levels, uint32_t layers, vk::Format format,
               uint32_t guest_format, uint32_t tile, const uint8_t* host, uint64_t host_bytes, uint32_t row_texels) {
	std::scoped_lock lock {g_dump_mutex};
	std::error_code  ec;
	std::filesystem::create_directories("_ShaderDump/iconos", ec);
	char file[128];
	std::snprintf(file, sizeof(file), "_ShaderDump/iconos/%016llx.bin", static_cast<unsigned long long>(hash));
	if (FILE* f = std::fopen(file, "wb"); f != nullptr) {
		std::fwrite(host, 1, host_bytes, f);
		std::fclose(f);
	}
	if (FILE* f = std::fopen("_ShaderDump/iconos/index.txt", "a"); f != nullptr) {
		std::fprintf(f, "%016llx w=%u h=%u row=%u mips=%u layers=%u vkfmt=%d guestfmt=%u tile=%u bytes=%llu\n",
		             static_cast<unsigned long long>(hash), w, h, row_texels, levels, layers, static_cast<int>(format),
		             guest_format, tile, static_cast<unsigned long long>(host_bytes));
		std::fclose(f);
	}
}

} // namespace Kyty::Graphics::PadIcons
