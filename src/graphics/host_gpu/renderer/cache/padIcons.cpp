// (iconos-xbox) See padIcons.h.
#include "graphics/host_gpu/renderer/cache/padIcons.h"

#include "common/portHooks.h"

#include <algorithm>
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
    {0, 0, 0, 0, 0, nullptr}, // (empty until the dump: see the report)
};

std::once_flag                                      g_once;
std::unordered_map<uint64_t, std::vector<Entry>>    g_table;
std::mutex                                          g_dump_mutex;
std::unordered_set<uint64_t>                        g_dump_seen;

void LoadTable() {
	for (const auto& b: kBuiltIn) {
		if (b.name != nullptr) g_table[b.hash].push_back({b.x, b.y, b.w, b.h, b.name});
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
		g_table[hash].push_back(e);
	}
	std::fclose(f);
	std::fprintf(stderr, "[iconos-xbox] %zu textures in the table\n", g_table.size());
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
// A stroke font of our own, in a box x 0..1, y 0..1 (y down).
void Glyph(char c, std::vector<Seg>& out) {
	auto L = [&](float a, float b, float d, float e) { out.push_back({a, b, d, e}); };
	auto arc = [&](float cx, float cy, float rx, float ry, float a0, float a1) {
		const int n = 10;
		for (int i = 0; i < n; i++) {
			const float t0 = a0 + (a1 - a0) * i / n, t1 = a0 + (a1 - a0) * (i + 1) / n;
			L(cx + rx * std::cos(t0), cy + ry * std::sin(t0), cx + rx * std::cos(t1), cy + ry * std::sin(t1));
		}
	};
	constexpr float kPi = 3.14159265f;
	switch (c) {
		case 'A': L(0.0f, 1, 0.5f, 0); L(0.5f, 0, 1, 1); L(0.22f, 0.6f, 0.78f, 0.6f); break;
		case 'B':
			L(0.1f, 0, 0.1f, 1); L(0.1f, 0, 0.6f, 0); L(0.1f, 0.48f, 0.65f, 0.48f); L(0.1f, 1, 0.65f, 1);
			arc(0.6f, 0.24f, 0.28f, 0.24f, -kPi / 2, kPi / 2); arc(0.65f, 0.74f, 0.3f, 0.26f, -kPi / 2, kPi / 2);
			break;
		case 'X': L(0.05f, 0, 0.95f, 1); L(0.95f, 0, 0.05f, 1); break;
		case 'Y': L(0.0f, 0, 0.5f, 0.5f); L(1, 0, 0.5f, 0.5f); L(0.5f, 0.5f, 0.5f, 1); break;
		case 'L': L(0.15f, 0, 0.15f, 1); L(0.15f, 1, 0.9f, 1); break;
		case 'R':
			L(0.1f, 0, 0.1f, 1); L(0.1f, 0, 0.6f, 0); L(0.1f, 0.52f, 0.6f, 0.52f);
			arc(0.6f, 0.26f, 0.3f, 0.26f, -kPi / 2, kPi / 2); L(0.5f, 0.52f, 0.95f, 1);
			break;
		case 'T': L(0.0f, 0, 1, 0); L(0.5f, 0, 0.5f, 1); break;
		case 'S':
			arc(0.5f, 0.26f, 0.4f, 0.26f, -0.1f, -kPi * 1.5f + 0.0f);
			arc(0.5f, 0.74f, 0.4f, 0.26f, -kPi / 2, kPi * 0.9f);
			break;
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

constexpr Rgba kBody {0.13f, 0.13f, 0.14f, 1}, kRim {0.55f, 0.56f, 0.58f, 1}, kWhite {0.95f, 0.95f, 0.95f, 1};
constexpr Rgba kGreen {0.36f, 0.78f, 0.25f, 1}, kRed {0.90f, 0.22f, 0.20f, 1}, kBlue {0.20f, 0.50f, 0.95f, 1},
               kYellow {0.98f, 0.78f, 0.12f, 1};

void Text(Canvas& cv, float rx, float ry, float rw, float rh, const char* text, Rgba c, float cx, float cy,
          float size) {
	const size_t n   = std::strlen(text);
	const float  gw  = size * 0.62f, gap = size * 0.18f;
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
	const float stroke = size * 0.11f;
	cv.Paint(rx, ry, rw, rh, c, [&](float u, float v) {
		for (const auto& s: segs) {
			if (SegDist(u, v, s) <= stroke) return true;
		}
		return false;
	});
}

bool InCircle(float u, float v, float r) {
	const float dx = u - 0.5f, dy = v - 0.5f;
	return dx * dx + dy * dy <= r * r;
}
bool InRound(float u, float v, float x0, float y0, float x1, float y1, float rad) {
	const float cx = std::clamp(u, x0 + rad, x1 - rad), cy = std::clamp(v, y0 + rad, y1 - rad);
	return (u - cx) * (u - cx) + (v - cy) * (v - cy) <= rad * rad;
}

void DrawIcon(Canvas& cv, const std::string& name, float rx, float ry, float rw, float rh) {
	// Square area centred in the rect.
	const float s = std::min(rw, rh);
	rx += (rw - s) / 2;
	ry += (rh - s) / 2;
	rw = rh = s;
	auto disc = [&](Rgba c, float r) { cv.Paint(rx, ry, rw, rh, c, [r](float u, float v) { return InCircle(u, v, r); }); };
	auto face = [&](const char* letter, Rgba c) {
		disc(kRim, 0.48f);
		disc(kBody, 0.44f);
		Text(cv, rx, ry, rw, rh, letter, c, 0.5f, 0.5f, 0.42f);
	};
	auto bumper = [&](const char* t, bool trigger) {
		cv.Paint(rx, ry, rw, rh, kRim, [trigger](float u, float v) {
			return trigger ? InRound(u, v, 0.18f, 0.06f, 0.82f, 0.94f, 0.22f) : InRound(u, v, 0.02f, 0.24f, 0.98f, 0.76f, 0.16f);
		});
		cv.Paint(rx, ry, rw, rh, kBody, [trigger](float u, float v) {
			return trigger ? InRound(u, v, 0.22f, 0.1f, 0.78f, 0.9f, 0.19f) : InRound(u, v, 0.06f, 0.28f, 0.94f, 0.72f, 0.13f);
		});
		Text(cv, rx, ry, rw, rh, t, kWhite, 0.5f, 0.5f, trigger ? 0.26f : 0.26f);
	};
	auto stick = [&](const char* t) {
		disc(kRim, 0.48f);
		disc(kBody, 0.44f);
		cv.Paint(rx, ry, rw, rh, kRim, [](float u, float v) { return InCircle(u, v, 0.3f) && !InCircle(u, v, 0.26f); });
		Text(cv, rx, ry, rw, rh, t, kWhite, 0.5f, 0.5f, t[1] != 0 ? 0.24f : 0.3f);
	};
	auto dpad = [&](int lit) { // lit: 0 none, 1 up, 2 down, 3 left, 4 right
		auto arm = [](float u, float v) {
			return (u >= 0.36f && u <= 0.64f && v >= 0.06f && v <= 0.94f) || (v >= 0.36f && v <= 0.64f && u >= 0.06f && u <= 0.94f);
		};
		cv.Paint(rx, ry, rw, rh, kRim, arm);
		cv.Paint(rx, ry, rw, rh, kBody, [](float u, float v) {
			return (u >= 0.4f && u <= 0.6f && v >= 0.1f && v <= 0.9f) || (v >= 0.4f && v <= 0.6f && u >= 0.1f && u <= 0.9f);
		});
		if (lit != 0) {
			cv.Paint(rx, ry, rw, rh, kWhite, [lit](float u, float v) {
				switch (lit) {
					case 1: return u >= 0.4f && u <= 0.6f && v >= 0.1f && v <= 0.36f;
					case 2: return u >= 0.4f && u <= 0.6f && v >= 0.64f && v <= 0.9f;
					case 3: return v >= 0.4f && v <= 0.6f && u >= 0.1f && u <= 0.36f;
					default: return v >= 0.4f && v <= 0.6f && u >= 0.64f && u <= 0.9f;
				}
			});
		}
	};
	if (name == "a") face("A", kGreen);
	else if (name == "b") face("B", kRed);
	else if (name == "x") face("X", kBlue);
	else if (name == "y") face("Y", kYellow);
	else if (name == "lb") bumper("LB", false);
	else if (name == "rb") bumper("RB", false);
	else if (name == "lt") bumper("LT", true);
	else if (name == "rt") bumper("RT", true);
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
		disc(kRim, 0.48f);
		disc(kBody, 0.44f);
		cv.Paint(rx, ry, rw, rh, kWhite, [](float u, float v) {
			return u >= 0.3f && u <= 0.7f && ((v >= 0.33f && v <= 0.39f) || (v >= 0.47f && v <= 0.53f) || (v >= 0.61f && v <= 0.67f));
		});
	} else if (name == "view") {
		disc(kRim, 0.48f);
		disc(kBody, 0.44f);
		auto box = [](float u, float v, float x0, float y0) {
			const float x1 = x0 + 0.26f, y1 = y0 + 0.22f;
			const bool  in = u >= x0 && u <= x1 && v >= y0 && v <= y1;
			const bool  hole = u >= x0 + 0.05f && u <= x1 - 0.05f && v >= y0 + 0.05f && v <= y1 - 0.05f;
			return in && !hole;
		};
		cv.Paint(rx, ry, rw, rh, kWhite, [box](float u, float v) { return box(u, v, 0.28f, 0.32f) || box(u, v, 0.44f, 0.46f); });
	}
}

// ---- Encoders ----
struct Px8 {
	uint8_t r, g, b, a;
};
Px8 To8(const Rgba& c, bool srgb) {
	auto ch = [srgb](float v) {
		v = std::clamp(v, 0.0f, 1.0f);
		if (!srgb) v = v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); // drawn in sRGB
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
	return PortHooks::g_pad_xbox.load(std::memory_order_relaxed) == 1;
}
const std::vector<Entry>* Lookup(uint64_t hash) {
	std::call_once(g_once, LoadTable);
	const auto it = g_table.find(hash);
	return it == g_table.end() ? nullptr : &it->second;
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
            uint32_t scale_x, uint32_t scale_y, uint8_t* dst) {
	bool       srgb = false;
	const auto k    = KindOf(format, &srgb);
	Canvas     cv(std::max(w, 1u), std::max(h, 1u));
	for (const auto& e: entries) {
		if (e.w == 0) {
			DrawIcon(cv, e.name, 0, 0, static_cast<float>(w), static_cast<float>(h));
		} else {
			DrawIcon(cv, e.name, static_cast<float>(e.x) / scale_x, static_cast<float>(e.y) / scale_y,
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
