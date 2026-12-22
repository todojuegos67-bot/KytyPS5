// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#ifndef EMULATOR_SRC_PORT_DS_LETRA_H_
#define EMULATOR_SRC_PORT_DS_LETRA_H_

// (lanzador-fx4) Crisp letters for the launcher: a font loader for ImGui (ImFontConfig::FontLoader) that fits every glyph to
// the pixel grid before it is drawn.
//
// Why the letters were soft: ImGui's own loader (stb_truetype) does not hint. The glyphs were baked at the exact size and
// put on whole pixels, but their outlines fell wherever the scale left them: a stem 1.7 px wide starting at 3.4 covers
// three columns, none of them full; the tops of "x", "e", "o" ended between two rows. Every edge was a grey one.
//
// What this does, per font and per size (whole pixels, the size on the screen: the launcher is per-monitor DPI aware and
// ImGui bakes again whenever the size changes):
//  - the font's own heights (base line, x height, capitals, ascenders, figures, descenders) go to whole rows, and what
//    overshoots them (the round letters) goes to the same row;
//  - in each glyph the stems and the bars are found in the outline (straight runs and the extremes of its curves), given a
//    whole width (the font's usual one, never under 1 px) and put on whole columns / rows; the rest of the outline follows
//    in between, so the shapes stay the font's;
//  - the outline is drawn once, with exact coverage (stb_truetype's rasterizer), and the coverage is corrected for light
//    letters on a dark ground (the blending is done on gamma values, which thins them).
// The advances are those of before (rounded to whole pixels, as PixelSnapH does), so no text changes its width.
// Over kMaxPx, or a glyph it cannot read: drawn as it is. No dependency: stb_truetype.h is already in 3rdparty/stb.
// Tried off-line by tools/lanzador-ui (letters at 100-200 %, before and after).

#include "imgui.h"
#include "imgui_internal.h"

#include <algorithm>
#include <assert.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <utility>
#include <vector>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#elif defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4505)
#endif

namespace Port::Letra {

namespace stb {
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#undef STB_TRUETYPE_IMPLEMENTATION
#undef STBTT_STATIC
} // namespace stb

constexpr int kMaxPx = 120; // over this size the grid does not show

struct Zone {
	float flat, over; // font units: the flat height, how far the round ones go past it
	bool  top;        // a top (the ink is under it) or a bottom
};
struct Font {
	stb::stbtt_fontinfo info {};
	float               scale = 0.0f; // of size 1
	std::vector<Zone>   zones;
	float               std_v = 0.0f, std_h = 0.0f; // the usual widths of the stems (x) and of the bars (y), font units
	float               em = 1000.0f;
	bool                fit = true;
};

struct Seg { // a straight run of the outline across an axis: at `at`, from a to b along the other one; dir its sense
	float at, a, b;
	int   dir;
};
struct Stem {
	float lo, hi, len;
	float flo = 0.0f, fhi = 0.0f; // fitted, pixels
	int   fixed = 0;              // 1 lo on a zone, 2 hi
};

// The runs across x (axis 0: vertical ones) or y (axis 1) of an outline.
inline void Runs(const stb::stbtt_vertex* v, int n, int axis, float em, std::vector<Seg>* out) {
	out->clear();
	float px = 0, py = 0, sx = 0, sy = 0;
	const auto line = [&](float x0, float y0, float x1, float y1) {
		const float da = axis == 0 ? x1 - x0 : y1 - y0, dl = axis == 0 ? y1 - y0 : x1 - x0;
		if (std::fabs(dl) < em * 0.012f || std::fabs(da) > std::fabs(dl) * 0.09f) return;
		const float at = axis == 0 ? (x0 + x1) * 0.5f : (y0 + y1) * 0.5f;
		const float a = axis == 0 ? y0 : x0, b = axis == 0 ? y1 : x1;
		if (!out->empty()) { // (the same run going on: a curve's two sides meet at its extreme)
			Seg& l = out->back();
			if (l.dir == (dl > 0 ? 1 : -1) && std::fabs(l.at - at) < em * 0.006f && (std::fabs(l.b - a) < 1.0f || std::fabs(l.a - b) < 1.0f)) {
				l.a = l.dir > 0 ? std::min(l.a, a) : std::max(l.a, a);
				l.b = l.dir > 0 ? std::max(l.b, b) : std::min(l.b, b);
				return;
			}
		}
		out->push_back({at, a, b, dl > 0 ? 1 : -1});
	};
	for (int i = 0; i < n; i++) {
		const auto& k = v[i];
		if (k.type == stb::STBTT_vmove) {
			if (i > 0) line(px, py, sx, sy);
			sx = k.x;
			sy = k.y;
		} else if (k.type == stb::STBTT_vline) {
			line(px, py, k.x, k.y);
		} else if (k.type == stb::STBTT_vcurve) { // (a curve's end is flat where its control point lies level with it)
			line(px, py, k.cx, k.cy);
			line(k.cx, k.cy, k.x, k.y);
		} else {
			line(px, py, k.cx, k.cy);
			line(k.cx1, k.cy1, k.x, k.y);
		}
		px = k.x;
		py = k.y;
	}
	line(px, py, sx, sy);
}

// Twice the outline's area with its sign: which side the ink is.
inline float Area(const stb::stbtt_vertex* v, int n) {
	float s = 0, px = 0, py = 0;
	for (int i = 0; i < n; i++) {
		if (v[i].type != stb::STBTT_vmove) s += px * v[i].y - py * v[i].x;
		px = v[i].x;
		py = v[i].y;
	}
	return s;
}

// The stems across an axis: a run with the ink after it and the nearest one with the ink before it that faces it.
inline void Stems(const std::vector<Seg>& segs, int axis, bool ccw, float max_w, float em, std::vector<Stem>* out) {
	out->clear();
	// (TrueType outlines go clockwise, y up: a run going up has its ink on the right; one going right, under it.)
	int open = axis == 0 ? 1 : -1;
	if (ccw) open = -open;
	std::vector<std::pair<int, int>> pairs;
	for (size_t i = 0; i < segs.size(); i++) {
		if (segs[i].dir != open) continue;
		const float a0 = std::min(segs[i].a, segs[i].b), a1 = std::max(segs[i].a, segs[i].b);
		int         best = -1;
		float       bw   = max_w;
		for (size_t j = 0; j < segs.size(); j++) {
			if (segs[j].dir == open || segs[j].at <= segs[i].at) continue;
			const float b0 = std::min(segs[j].a, segs[j].b), b1 = std::max(segs[j].a, segs[j].b);
			const float both = std::min(a1, b1) - std::max(a0, b0);
			// (the runs of a curve's two sides are short and need not face each other whole: near is enough)
			if (both < -em * 0.02f) continue;
			if (segs[j].at - segs[i].at < bw) {
				bw   = segs[j].at - segs[i].at;
				best = static_cast<int>(j);
			}
		}
		if (best >= 0 && bw > em * 0.008f) out->push_back({segs[i].at, segs[best].at, std::min(a1 - a0, std::fabs(segs[best].b - segs[best].a))});
	}
	std::sort(out->begin(), out->end(), [](const Stem& p, const Stem& q) { return p.lo < q.lo || (p.lo == q.lo && p.hi < q.hi); });
	// The same stem found twice (or two that share ink): one, the longest.
	std::vector<Stem> one;
	for (const Stem& s: *out) {
		if (!one.empty() && s.lo < one.back().hi - em * 0.004f) {
			if (s.len > one.back().len * 1.05f) one.back() = s;
			continue;
		}
		one.push_back(s);
	}
	*out = one;
}

inline float RoundWidth(float px) {
	// (never under a pixel; between one and two, one side on the grid and the weight the font has: a whole one or two would
	// be too thin or too heavy at the sizes of a 1080p screen; from two on, whole)
	if (px <= 1.12f) return 1.0f;
	if (px < 1.80f) return px;
	return std::max(2.0f, std::floor(px + 0.42f)); // (a little to the thin side at the half: light letters on dark look wider)
}

// A map of one axis, font units to pixels: what is at `from` goes to `to`, straight in between, same scale outside.
struct Map {
	std::vector<std::pair<float, float>> k;
	float                                s = 1.0f;
	float At(float v) const {
		if (k.empty()) return v * s;
		if (v <= k.front().first) return k.front().second + (v - k.front().first) * s;
		if (v >= k.back().first) return k.back().second + (v - k.back().first) * s;
		size_t i = 1;
		while (k[i].first < v) i++;
		const auto &p = k[i - 1], &q = k[i];
		return p.second + (q.second - p.second) * (v - p.first) / std::max(q.first - p.first, 0.001f);
	}
	// (kept in order: a key that would turn the outline over is left out)
	void Add(float from, float to) {
		if (!k.empty() && (from <= k.back().first + 0.5f || to < k.back().second)) return;
		k.emplace_back(from, to);
	}
};

inline Map FitY(const Font& f, std::vector<Stem>& st, const std::vector<Seg>& segs, float s) {
	Map m;
	m.s = s;
	const auto zone = [&](float y, bool top, float* px) {
		for (const Zone& z: f.zones)
			if (z.top == top && y >= std::min(z.flat, z.flat + z.over) - f.em * 0.006f && y <= std::max(z.flat, z.flat + z.over) + f.em * 0.006f) {
				*px = std::round(z.flat * s);
				return true;
			}
		return false;
	};
	for (Stem& t: st) {
		float      a = 0, b = 0;
		const bool lo = zone(t.lo, false, &a), hi = zone(t.hi, true, &b);
		float      w = (t.hi - t.lo);
		if (f.std_h > 0 && std::fabs(w - f.std_h) < f.std_h * 0.30f) w = f.std_h;
		w = RoundWidth(w * s);
		if (lo && hi) t.flo = a, t.fhi = std::max(b, a + 1.0f), t.fixed = 3;
		else if (lo) t.flo = a, t.fhi = a + w, t.fixed = 1;
		else if (hi) t.fhi = b, t.flo = b - w, t.fixed = 2;
		else {
			t.flo = std::round((t.lo + t.hi) * 0.5f * s - w * 0.5f);
			t.fhi = t.flo + w;
		}
	}
	// (a bar between two that are held: kept off them by a row at least)
	for (size_t i = 0; i < st.size(); i++) {
		if (st[i].fixed != 0) continue;
		const float w = st[i].fhi - st[i].flo;
		if (i > 0 && st[i].flo < st[i - 1].fhi + 1.0f && (st[i].lo - st[i - 1].hi) * s > 0.6f) st[i].flo = st[i - 1].fhi + 1.0f, st[i].fhi = st[i].flo + w;
		if (i + 1 < st.size() && st[i].fhi > st[i + 1].flo - 1.0f && (st[i + 1].lo - st[i].hi) * s > 0.6f) st[i].fhi = st[i + 1].flo - 1.0f, st[i].flo = st[i].fhi - w;
	}
	// Every flat or round end on one of the font's heights, stem or not (a "v" has none).
	std::vector<std::pair<float, float>> keys;
	for (const Stem& t: st) keys.emplace_back(t.lo, t.flo), keys.emplace_back(t.hi, t.fhi);
	for (const Seg& g: segs) {
		float p = 0;
		if (zone(g.at, true, &p) || zone(g.at, false, &p)) keys.emplace_back(g.at, p);
	}
	std::sort(keys.begin(), keys.end());
	for (const auto& [from, to]: keys) m.Add(from, to);
	return m;
}

inline Map FitX(const Font& f, std::vector<Stem>& st, float s, float xmin, float xmax, float adv) {
	Map m;
	m.s = s;
	for (size_t i = 0; i < st.size(); i++) {
		Stem& t = st[i];
		float w = t.hi - t.lo;
		if (f.std_v > 0 && std::fabs(w - f.std_v) < f.std_v * 0.30f) w = f.std_v;
		const float wp = RoundWidth(w * s);
		if (i == 0) t.flo = std::round((t.lo + t.hi) * 0.5f * s - wp * 0.5f);
		else {
			// (from the stem before: equal gaps stay equal, an "m" keeps its rhythm)
			const Stem& b = st[i - 1];
			t.flo         = std::round((b.flo + b.fhi) * 0.5f + ((t.lo + t.hi) - (b.lo + b.hi)) * 0.5f * s - wp * 0.5f);
			if ((t.lo - b.hi) * s > 0.5f) t.flo = std::max(t.flo, b.fhi + 1.0f);
			else t.flo = std::max(t.flo, b.fhi);
		}
		t.fhi = t.flo + wp;
	}
	// The room at both sides of the letter: as the font has it, so that none touches the next. Stems made wider or moved
	// apart eat it: the last one comes back a column; then the whole letter goes to the side that balances it best.
	if (!st.empty()) {
		const float left = xmin * s, right = (adv - xmax) * s, whole = std::round(adv * s);
		const auto  at   = [&](bool r) {
            const Stem& e = r ? st.back() : st.front();
            return r ? e.fhi + (xmax - e.hi) * s : e.flo + (xmin - e.lo) * s;
		};
		const size_t n = st.size();
		if (n >= 2 && at(false) + whole - at(true) < left + right - 0.70f && st[n - 1].flo - st[n - 2].fhi >= 3.0f) st[n - 1].flo -= 1.0f, st[n - 1].fhi -= 1.0f;
		float best = 1e9f, move = 0.0f;
		for (const float d: {0.0f, -1.0f, 1.0f}) {
			const float l = at(false) + d, r = whole - at(true) - d;
			float       c = (l - left) * (l - left) + (r - right) * (r - right);
			if (r < 0.35f && right > 0.35f) c += 1.0f;
			if (l < 0.35f && left > 0.35f) c += 1.0f;
			if (c < best - 0.01f) best = c, move = d;
		}
		for (Stem& t: st) t.flo += move, t.fhi += move;
	}
	for (const Stem& t: st) m.Add(t.lo, t.flo), m.Add(t.hi, t.fhi);
	return m;
}

// The highest / lowest run of a glyph (a height of the font), or false.
inline bool Extreme(const Font& f, int cp, bool top, float* y) {
	const int g = stb::stbtt_FindGlyphIndex(&f.info, cp);
	int       x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	if (g == 0 || stb::stbtt_GetGlyphBox(&f.info, g, &x0, &y0, &x1, &y1) == 0) return false;
	*y = static_cast<float>(top ? y1 : y0);
	return true;
}

inline void Measure(Font* f) {
	int asc = 0, desc = 0, gap = 0;
	stb::stbtt_GetFontVMetrics(&f->info, &asc, &desc, &gap);
	f->em = 1.0f / stb::stbtt_ScaleForMappingEmToPixels(&f->info, 1.0f);
	const auto add = [&](int flat, int round_, bool top) {
		float a = 0, b = 0;
		if (!Extreme(*f, flat, top, &a)) return;
		if (!Extreme(*f, round_, top, &b) || std::fabs(b - a) > f->em * 0.035f) b = a;
		for (const Zone& z: f->zones)
			if (z.top == top && std::fabs(z.flat - a) < f->em * 0.012f) return; // (the same height)
		f->zones.push_back({a, b - a, top});
	};
	add('x', 'o', false); // the base line
	add('x', 'o', true);
	add('H', 'O', true);
	add('d', 'f', true);
	add('1', '0', true);
	add('p', 'g', false);
	// The usual widths: the stem of "l" / "I", the bar of "H" / "e".
	const auto usual = [&](std::initializer_list<int> cps, int axis) {
		for (const int cp: cps) {
			const int g = stb::stbtt_FindGlyphIndex(&f->info, cp);
			if (g == 0) continue;
			stb::stbtt_vertex* v = nullptr;
			const int          n = stb::stbtt_GetGlyphShape(&f->info, g, &v);
			std::vector<Seg>   segs;
			std::vector<Stem>  st;
			Runs(v, n, axis, f->em, &segs);
			Stems(segs, axis, Area(v, n) > 0, f->em * 0.24f, f->em, &st);
			stb::stbtt_FreeShape(&f->info, v);
			const Stem* best = nullptr;
			for (const Stem& s: st)
				if (best == nullptr || s.len > best->len) best = &s;
			if (best != nullptr) return best->hi - best->lo;
		}
		return 0.0f;
	};
	f->std_v = usual({'n', 'l', 'I', 'H'}, 0);
	f->std_h = usual({'z', 'e', 'E', 'H'}, 1);
}

// The coverage of light letters on a dark ground: the middle greys a little up (x^0.80), the ends as they are.
inline const unsigned char* Curve() {
	static unsigned char t[256];
	static const bool    made = [] {
        for (int i = 0; i < 256; i++) t[i] = static_cast<unsigned char>(std::lround(255.0 * std::pow(i / 255.0, 0.80)));
        return true;
	}();
	(void)made;
	return t;
}

// ---- ImGui's loader ----
inline bool SrcInit(ImFontAtlas* /*atlas*/, ImFontConfig* src) {
	auto*     f   = IM_NEW(Font);
	const int off = stb::stbtt_GetFontOffsetForIndex(static_cast<const unsigned char*>(src->FontData), static_cast<int>(src->FontNo));
	if (off < 0 || stb::stbtt_InitFont(&f->info, static_cast<const unsigned char*>(src->FontData), off) == 0) {
		IM_DELETE(f);
		return false;
	}
	f->scale = stb::stbtt_ScaleForPixelHeight(&f->info, 1.0f);
	Measure(f);
	src->FontLoaderData = f;
	return true;
}
inline void SrcDestroy(ImFontAtlas* /*atlas*/, ImFontConfig* src) {
	auto* f = static_cast<Font*>(src->FontLoaderData);
	IM_DELETE(f);
	src->FontLoaderData = nullptr;
}
inline bool SrcContains(ImFontAtlas* /*atlas*/, ImFontConfig* src, ImWchar cp) {
	return stb::stbtt_FindGlyphIndex(&static_cast<Font*>(src->FontLoaderData)->info, static_cast<int>(cp)) != 0;
}
inline bool BakedInit(ImFontAtlas* /*atlas*/, ImFontConfig* src, ImFontBaked* baked, void* /*data*/) {
	auto* f = static_cast<Font*>(src->FontLoaderData);
	if (!src->MergeMode) {
		int asc = 0, desc = 0, gap = 0;
		stb::stbtt_GetFontVMetrics(&f->info, &asc, &desc, &gap);
		baked->Ascent  = std::ceil(static_cast<float>(asc) * f->scale * baked->Size);
		baked->Descent = std::floor(static_cast<float>(desc) * f->scale * baked->Size);
	}
	return true;
}
inline bool LoadGlyph(ImFontAtlas* atlas, ImFontConfig* src, ImFontBaked* baked, void* /*data*/, ImWchar cp, ImFontGlyph* out, float* out_advance) {
	auto*     f = static_cast<Font*>(src->FontLoaderData);
	const int g = stb::stbtt_FindGlyphIndex(&f->info, static_cast<int>(cp));
	if (g == 0) return false;
	const float s = f->scale * baked->Size;
	int         adv = 0, lsb = 0;
	stb::stbtt_GetGlyphHMetrics(&f->info, g, &adv, &lsb);
	if (out_advance != nullptr) {
		*out_advance = static_cast<float>(adv) * s;
		return true;
	}
	out->Codepoint = cp;
	out->AdvanceX  = static_cast<float>(adv) * s;
	stb::stbtt_vertex* v = nullptr;
	const int          n = stb::stbtt_GetGlyphShape(&f->info, g, &v);
	if (n <= 0 || v == nullptr) return true; // (a space)
	Map mx, my;
	mx.s = my.s = s;
	if (f->fit && baked->Size <= static_cast<float>(kMaxPx)) {
		std::vector<Seg>  segs;
		std::vector<Stem> st;
		const bool        ccw = Area(v, n) > 0;
		Runs(v, n, 1, f->em, &segs);
		Stems(segs, 1, ccw, f->em * 0.20f, f->em, &st);
		my = FitY(*f, st, segs, s);
		Runs(v, n, 0, f->em, &segs);
		Stems(segs, 0, ccw, f->em * 0.24f, f->em, &st);
		// (the little ends of a serif's arms are not stems)
		float longest = 0.0f;
		for (const Stem& t: st) longest = std::max(longest, t.len);
		std::erase_if(st, [&](const Stem& t) { return t.len < longest * 0.16f; });
		int gx0 = 0, gy0 = 0, gx1 = 0, gy1 = 0;
		stb::stbtt_GetGlyphBox(&f->info, g, &gx0, &gy0, &gx1, &gy1);
		mx = FitX(*f, st, s, static_cast<float>(gx0), static_cast<float>(gx1), static_cast<float>(adv));
	}
	float      x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
	const float unit = baked->Size <= 300.0f ? 64.0f : 16.0f; // (the fitted outline's units per pixel: 16 bits hold it)
	const auto  put  = [unit](float p) { return static_cast<short>(std::clamp(std::lround(p * unit), -32000L, 32000L)); };
	const auto box = [&](float x, float y) {
		x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
	};
	for (int i = 0; i < n; i++) {
		auto&       k = v[i];
		const float x = mx.At(k.x), y = my.At(k.y);
		box(x, y);
		if (k.type == stb::STBTT_vcurve || k.type == stb::STBTT_vcubic) {
			const float cx = mx.At(k.cx), cy = my.At(k.cy);
			box(cx, cy);
			k.cx = put(cx), k.cy = put(cy);
		}
		if (k.type == stb::STBTT_vcubic) {
			const float cx = mx.At(k.cx1), cy = my.At(k.cy1);
			box(cx, cy);
			k.cx1 = put(cx), k.cy1 = put(cy);
		}
		k.x = put(x), k.y = put(y);
	}
	const int bx0 = static_cast<int>(std::floor(x0 + 0.01f)), by0 = static_cast<int>(std::floor(-y1 + 0.01f));
	const int w = std::max(1, static_cast<int>(std::ceil(x1 - 0.01f)) - bx0), h = std::max(1, static_cast<int>(std::ceil(-y0 - 0.01f)) - by0);
	const ImFontAtlasRectId id = ImFontAtlasPackAddRect(atlas, w, h);
	if (id == ImFontAtlasRectId_Invalid) {
		stb::stbtt_FreeShape(&f->info, v);
		return false;
	}
	ImTextureRect* r = ImFontAtlasPackGetRect(atlas, id);
	auto&          tmp = atlas->Builder->TempBuffer;
	tmp.resize(w * h);
	std::memset(tmp.Data, 0, static_cast<size_t>(w) * h);
	stb::stbtt__bitmap bmp {};
	bmp.w = w, bmp.h = h, bmp.stride = w, bmp.pixels = tmp.Data;
	stb::stbtt_Rasterize(&bmp, 0.2f, v, n, 1.0f / unit, 1.0f / unit, 0.0f, 0.0f, bx0, by0, 1, nullptr);
	stb::stbtt_FreeShape(&f->info, v);
	const unsigned char* cv = Curve();
	for (int i = 0; i < w * h; i++) tmp.Data[i] = cv[tmp.Data[i]];
	const float up = std::round(baked->Ascent);
	out->X0        = static_cast<float>(bx0) + std::floor(src->GlyphOffset.x + 0.5f);
	out->Y0        = static_cast<float>(by0) + up + std::floor(src->GlyphOffset.y + 0.5f);
	out->X1        = out->X0 + static_cast<float>(w);
	out->Y1        = out->Y0 + static_cast<float>(h);
	out->Visible   = true;
	out->PackId    = id;
	ImFontAtlasBakedSetFontGlyphBitmap(atlas, baked, src, out, r, tmp.Data, ImTextureFormat_Alpha8, w);
	return true;
}

inline const ImFontLoader* Loader() {
	static ImFontLoader l;
	l.Name                 = "ds-letra";
	l.FontSrcInit          = SrcInit;
	l.FontSrcDestroy       = SrcDestroy;
	l.FontSrcContainsGlyph = SrcContains;
	l.FontBakedInit        = BakedInit;
	l.FontBakedLoadGlyph   = LoadGlyph;
	return &l;
}

} // namespace Port::Letra

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif

#endif // EMULATOR_SRC_PORT_DS_LETRA_H_
