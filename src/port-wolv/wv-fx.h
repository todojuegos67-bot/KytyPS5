#pragma once
// (lanzador-fx) The launcher's living background: volumetric smoke, embers, dust in a light beam, and effects on the
// player's own image (fondo-wolverine.jpg). Nothing of the image is drawn or invented: it is only warped very slightly
// ("breathing" around the subject), lit (fire flicker on its highlights, an animated rim on its bright edges) and given
// short glints on its brightest points, all found automatically by luminance / contrast when the image is loaded.
//
// Everything runs on the GPU through the SDL renderer (ImGui's SDLRenderer3 backend draws SDL_RenderGeometry): the
// smoke is two tileable fractal noise textures (domain-warped fBm, 256x256, dithered so there are no bands) scrolled
// in several parallax layers over a small mesh whose UVs swirl (curl-like advection); additive effects use textures
// with SDL_BLENDMODE_ADD. The CPU only moves ~500 particles and writes a few thousand vertices per frame.
// Levels: 0 Apagado (the still image), 1 Bajo, 2 Alto (Sistema > Efectos del lanzador).

#include "imgui.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace Fx {

inline float Sat(float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }
inline float Smooth(float a, float b, float x) {
	const float t = Sat((x - a) / (b - a));
	return t * t * (3.0f - 2.0f * t);
}
inline ImTextureRef Ref(SDL_Texture* t) { return ImTextureRef(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(t))); }
inline ImU32        Col(float r, float g, float b, float a) {
    return IM_COL32(static_cast<int>(Sat(r) * 255.0f + 0.5f), static_cast<int>(Sat(g) * 255.0f + 0.5f), static_cast<int>(Sat(b) * 255.0f + 0.5f),
	                       static_cast<int>(Sat(a) * 255.0f + 0.5f));
}

struct Rng {
	uint32_t s = 0x9E3779B9u;
	uint32_t Next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float F() { return static_cast<float>(Next() >> 8) * (1.0f / 16777216.0f); } // [0,1)
	float R(float a, float b) { return a + (b - a) * F(); }
};

// ---- tileable value noise / fBm (period in lattice cells) --------------------------------------------------------
inline float Hash(int x, int y, uint32_t seed) {
	uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + seed * 2246822519u;
	h          = (h ^ (h >> 13)) * 1274126177u;
	return static_cast<float>((h ^ (h >> 16)) & 0xFFFFFF) * (1.0f / 16777215.0f);
}
inline float Noise(float x, float y, int period, uint32_t seed) {
	const float fx = std::floor(x), fy = std::floor(y);
	const int   ix = static_cast<int>(fx), iy = static_cast<int>(fy);
	float       tx = x - fx, ty = y - fy;
	tx             = tx * tx * tx * (tx * (tx * 6.0f - 15.0f) + 10.0f);
	ty             = ty * ty * ty * (ty * (ty * 6.0f - 15.0f) + 10.0f);
	auto w         = [period](int i) { return ((i % period) + period) % period; };
	const float a = Hash(w(ix), w(iy), seed), b = Hash(w(ix + 1), w(iy), seed);
	const float c = Hash(w(ix), w(iy + 1), seed), d = Hash(w(ix + 1), w(iy + 1), seed);
	return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty;
}
// u, v in [0,1): periodic in both
inline float Fbm(float u, float v, int base, int octaves, uint32_t seed) {
	float sum = 0.0f, amp = 0.5f, norm = 0.0f;
	int   p   = base;
	for (int o = 0; o < octaves; o++) {
		sum += amp * Noise(u * static_cast<float>(p), v * static_cast<float>(p), p, seed + static_cast<uint32_t>(o) * 101u);
		norm += amp;
		amp *= 0.5f;
		p *= 2;
	}
	return sum / norm;
}

// ---- the image analysis ------------------------------------------------------------------------------------------
struct Analysis {
	bool               valid         = false;
	bool               subject_right = true;  // default: the panel on the left, the subject on the right
	float              sx = 0.65f, sy = 0.45f; // the subject's centre (image UV)
	float              sr            = 0.28f; // its radius (fraction of the image width)
	std::vector<ImVec2> glints;               // bright points on the subject (image UV)
};

struct Ember {
	ImVec2 p, v;
	float  life, max_life, size, phase, heat;
};
struct Mote {
	float x, y, z, vx, vy, phase;
};
struct Bokeh {
	ImVec2 p, v;
	float  size, alpha, phase;
};
struct GlintEv {
	int   i;
	float t0, dur, size;
};

struct Scene {
	SDL_Texture* smoke[2] = {nullptr, nullptr};
	SDL_Texture* glow     = nullptr; // soft gaussian, additive
	SDL_Texture* bokeh    = nullptr; // soft disc with a faint ring, additive
	SDL_Texture* edges    = nullptr; // the image's bright edges (rim), additive
	SDL_Texture* lights   = nullptr; // the image's highlights (fire reflection), additive
	Analysis     a;
	std::vector<Ember>   embers;
	std::vector<Mote>    dust;
	std::vector<Bokeh>   bok;
	std::vector<GlintEv> glint_ev;
	float                next_glint = 1.0f;
	Rng                  rng;
	// the image's rectangle on screen this frame (for the warp and the glints)
	ImVec2 img0 {0, 0}, img1 {1, 1};
	float  t = 0.0f, unit = 1.0f;
	int    level = 2;

	static SDL_Texture* Make(SDL_Renderer* r, int w, int h, const std::vector<uint8_t>& rgba, SDL_BlendMode mode) {
		SDL_Texture* tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
		if (tex == nullptr) return nullptr;
		SDL_UpdateTexture(tex, nullptr, rgba.data(), w * 4);
		SDL_SetTextureBlendMode(tex, mode);
		SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_LINEAR);
		return tex;
	}

	// White texture whose alpha is f(x, y), x, y in [0,1); dithered (triangular noise of 1 LSB) so gradients have no bands.
	template <class F>
	SDL_Texture* MakeAlpha(SDL_Renderer* r, int w, int h, SDL_BlendMode mode, F f) {
		std::vector<uint8_t> px(static_cast<size_t>(w) * h * 4);
		Rng                  d {0x1234567u};
		for (int y = 0; y < h; y++)
			for (int x = 0; x < w; x++) {
				const float a = Sat(f((static_cast<float>(x) + 0.5f) / w, (static_cast<float>(y) + 0.5f) / h));
				const float q = a * 255.0f + (d.F() - d.F());
				uint8_t*    p = &px[(static_cast<size_t>(y) * w + x) * 4];
				p[0] = p[1] = p[2] = 255;
				p[3]               = static_cast<uint8_t>(std::clamp(q + 0.5f, 0.0f, 255.0f));
			}
		return Make(r, w, h, px, mode);
	}

	// `px`: the image's RGBA pixels (may be null: no image)
	void Init(SDL_Renderer* r, const uint8_t* px, int w, int h) {
		// smoke: domain-warped fBm, wispy (soft threshold), tileable
		for (int k = 0; k < 2; k++) {
			const uint32_t seed = 17u + static_cast<uint32_t>(k) * 7919u;
			smoke[k]            = MakeAlpha(r, 256, 256, SDL_BLENDMODE_ADD, [k, seed](float u, float v) {
                const float qx = Fbm(u, v, 3, 4, seed + 1), qy = Fbm(u, v, 3, 4, seed + 2);
                const float wu = u + (qx - 0.5f) * 0.35f, wv = v + (qy - 0.5f) * 0.35f;
                float       n  = Fbm(wu - std::floor(wu), wv - std::floor(wv), k == 0 ? 4 : 6, 5, seed);
                n              = Smooth(0.38f, 0.82f, n);
                return n * n * (3.0f - 2.0f * n) * 0.9f;
			});
		}
		glow  = MakeAlpha(r, 64, 64, SDL_BLENDMODE_ADD, [](float u, float v) {
            const float d2 = ((u - 0.5f) * (u - 0.5f) + (v - 0.5f) * (v - 0.5f)) * 4.0f;
            return std::exp(-d2 * 4.5f) * (1.0f - Smooth(0.85f, 1.0f, d2));
		});
		bokeh = MakeAlpha(r, 64, 64, SDL_BLENDMODE_ADD, [](float u, float v) {
			const float d = std::sqrt((u - 0.5f) * (u - 0.5f) + (v - 0.5f) * (v - 0.5f)) * 2.0f;
			return (0.55f + 0.45f * Smooth(0.6f, 0.92f, d)) * (1.0f - Smooth(0.9f, 1.0f, d));
		});
		if (px != nullptr && w > 8 && h > 8) Analyze(r, px, w, h);
		Reset();
	}

	void Analyze(SDL_Renderer* r, const uint8_t* px, int w, int h) {
		// luminance at <= 512 px wide (box filter)
		const int gw = std::min(w, 512), gh = std::max(1, static_cast<int>(static_cast<int64_t>(h) * gw / w));
		std::vector<float> L(static_cast<size_t>(gw) * gh);
		for (int y = 0; y < gh; y++)
			for (int x = 0; x < gw; x++) {
				const int x0 = x * w / gw, x1 = std::max(x0 + 1, (x + 1) * w / gw);
				const int y0 = y * h / gh, y1 = std::max(y0 + 1, (y + 1) * h / gh);
				float     s  = 0.0f;
				int       n  = 0;
				for (int yy = y0; yy < y1; yy += 2)
					for (int xx = x0; xx < x1; xx += 2) {
						const uint8_t* p = px + (static_cast<size_t>(yy) * w + xx) * 4;
						s += (0.2126f * p[0] + 0.7152f * p[1] + 0.0722f * p[2]) / 255.0f;
						n++;
					}
				L[static_cast<size_t>(y) * gw + x] = s / static_cast<float>(std::max(n, 1));
			}
		auto at = [&](int x, int y) { return L[static_cast<size_t>(std::clamp(y, 0, gh - 1)) * gw + std::clamp(x, 0, gw - 1)]; };
		// gradient magnitude (Sobel)
		std::vector<float> G(L.size());
		for (int y = 0; y < gh; y++)
			for (int x = 0; x < gw; x++) {
				const float gx = (at(x + 1, y - 1) + 2 * at(x + 1, y) + at(x + 1, y + 1)) - (at(x - 1, y - 1) + 2 * at(x - 1, y) + at(x - 1, y + 1));
				const float gy = (at(x - 1, y + 1) + 2 * at(x, y + 1) + at(x + 1, y + 1)) - (at(x - 1, y - 1) + 2 * at(x, y - 1) + at(x + 1, y - 1));
				G[static_cast<size_t>(y) * gw + x] = std::sqrt(gx * gx + gy * gy) * 0.25f;
			}
		// the subject: where the contrast energy is, on a coarse 32x18 grid of per-cell standard deviation (large
		// structures count, fine text and grain much less), weighting the middle band in height a little more
		constexpr int CW = 32, CH = 18;
		float         E[CH][CW] {};
		for (int cy = 0; cy < CH; cy++)
			for (int cx = 0; cx < CW; cx++) {
				const int x0 = cx * gw / CW, x1 = (cx + 1) * gw / CW, y0 = cy * gh / CH, y1 = (cy + 1) * gh / CH;
				double    s = 0, s2 = 0, ge = 0;
				int       n = 0;
				for (int y = y0; y < y1; y++)
					for (int x = x0; x < x1; x++) {
						const float l = at(x, y);
						s += l;
						s2 += l * l;
						ge += G[static_cast<size_t>(y) * gw + x];
						n++;
					}
				if (n == 0) continue;
				const double m   = s / n;
				const double var = std::max(0.0, s2 / n - m * m);
				const float  vy  = (static_cast<float>(cy) + 0.5f) / CH;
				E[cy][cx]        = static_cast<float>(std::sqrt(var) * 0.7 + (ge / n) * 0.3 + m * 0.15) * (0.6f + 0.4f * std::exp(-(vy - 0.5f) * (vy - 0.5f) * 6.0f));
			}
		double left = 0, right = 0;
		for (int cy = 0; cy < CH; cy++)
			for (int cx = 0; cx < CW; cx++) (cx < CW / 2 ? left : right) += E[cy][cx];
		a.subject_right = !(left > right * 1.08); // near a tie: the default (subject right)
		double wx = 0, wy = 0, ws = 0;
		for (int cy = 0; cy < CH; cy++)
			for (int cx = 0; cx < CW; cx++) {
				if ((cx >= CW / 2) != a.subject_right) continue;
				const double e = std::pow(static_cast<double>(E[cy][cx]), 2.0);
				wx += e * (cx + 0.5) / CW;
				wy += e * (cy + 0.5) / CH;
				ws += e;
			}
		if (ws > 0) {
			a.sx = static_cast<float>(wx / ws);
			a.sy = static_cast<float>(wy / ws);
		} else {
			a.sx = a.subject_right ? 0.7f : 0.3f;
			a.sy = 0.45f;
		}
		double sd = 0;
		for (int cy = 0; cy < CH; cy++)
			for (int cx = 0; cx < CW; cx++) {
				if ((cx >= CW / 2) != a.subject_right) continue;
				const double dx = (cx + 0.5) / CW - a.sx, dy = ((cy + 0.5) / CH - a.sy) * gh / gw;
				sd += std::pow(static_cast<double>(E[cy][cx]), 2.0) * (dx * dx + dy * dy);
			}
		a.sr = ws > 0 ? std::clamp(static_cast<float>(std::sqrt(sd / ws)) * 1.6f, 0.12f, 0.4f) : 0.28f;

		// the highlights (fire reflection) and the bright edges (rim), at the luminance map's size, dithered
		{
			std::vector<uint8_t> hi(L.size() * 4), ed(L.size() * 4);
			Rng                  d {0xABCDEFu};
			for (size_t i = 0; i < L.size(); i++) {
				const float l  = L[i];
				const float ha = std::pow(Smooth(0.42f, 0.95f, l), 1.5f);
				const float ea = Sat(G[i] * 2.2f) * Smooth(0.18f, 0.6f, l);
				hi[i * 4] = hi[i * 4 + 1] = hi[i * 4 + 2] = 255;
				ed[i * 4] = ed[i * 4 + 1] = ed[i * 4 + 2] = 255;
				hi[i * 4 + 3] = static_cast<uint8_t>(std::clamp(ha * 255.0f + d.F() - d.F() + 0.5f, 0.0f, 255.0f));
				ed[i * 4 + 3] = static_cast<uint8_t>(std::clamp(ea * 255.0f + d.F() - d.F() + 0.5f, 0.0f, 255.0f));
			}
			lights = Make(r, gw, gh, hi, SDL_BLENDMODE_ADD);
			edges  = Make(r, gw, gh, ed, SDL_BLENDMODE_ADD);
		}
		// glints: local maxima that are very bright and stand out from their surroundings, near the subject
		{
			std::vector<float> sorted(L);
			std::nth_element(sorted.begin(), sorted.begin() + static_cast<ptrdiff_t>(sorted.size() * 995 / 1000), sorted.end());
			const float thr = std::max(0.72f, sorted[sorted.size() * 995 / 1000] - 0.02f);
			struct C {
				float s;
				int   x, y;
			};
			std::vector<C> c;
			for (int y = 3; y < gh - 3; y++)
				for (int x = 3; x < gw - 3; x++) {
					const float l = at(x, y);
					if (l < thr) continue;
					bool  peak = true;
					float ring = 0.0f;
					for (int dy = -3; dy <= 3 && peak; dy++)
						for (int dx = -3; dx <= 3; dx++) {
							if (dx == 0 && dy == 0) continue;
							const float o = at(x + dx, y + dy);
							if (o > l) {
								peak = false;
								break;
							}
							if (std::abs(dx) == 3 || std::abs(dy) == 3) ring += o;
						}
					if (!peak) continue;
					const float contrast = l - ring / 24.0f;
					const float u = (x + 0.5f) / gw, v = (y + 0.5f) / gh;
					const float dx = u - a.sx, dy = (v - a.sy) * gh / gw;
					const float near = std::exp(-(dx * dx + dy * dy) / (a.sr * a.sr * 2.0f));
					if (contrast < 0.12f || near < 0.15f) continue;
					c.push_back({contrast * near * l, x, y});
				}
			std::sort(c.begin(), c.end(), [](const C& p, const C& q) { return p.s > q.s; });
			for (const auto& k: c) {
				const ImVec2 uv((k.x + 0.5f) / gw, (k.y + 0.5f) / gh);
				bool         far = true;
				for (const auto& g: a.glints)
					if (std::abs(g.x - uv.x) < 0.02f && std::abs(g.y - uv.y) < 0.02f) far = false;
				if (far) a.glints.push_back(uv);
				if (a.glints.size() >= 24) break;
			}
		}
		a.valid = true;
	}

	void Destroy() {
		for (SDL_Texture* tex: {smoke[0], smoke[1], glow, bokeh, edges, lights})
			if (tex != nullptr) SDL_DestroyTexture(tex);
		smoke[0] = smoke[1] = glow = bokeh = edges = lights = nullptr;
	}

	void Reset() {
		embers.clear();
		dust.clear();
		bok.clear();
	}

	// ---- the image, warped: "breathing" (a scale of a few per mille around the subject, fading out with distance)
	// and a very slow wave in its middle; the same warp for the image, its highlights and its edges, so they stay aligned.
	ImVec2 Warp(ImVec2 p) const {
		if (level == 0) return p;
		const float w = img1.x - img0.x, h = img1.y - img0.y;
		const float cx = img0.x + a.sx * w, cy = img0.y + a.sy * h, rr = a.sr * w;
		const float dx = p.x - cx, dy = p.y - cy;
		const float m  = std::exp(-(dx * dx + dy * dy) / (rr * rr * 1.6f));
		const float br = (0.0055f * std::sin(t * 1.25f) + 0.002f * std::sin(t * 0.43f + 1.0f)) * m;
		const float wave = w * 0.0012f * m * std::sin(t * 0.8f + dy / std::max(rr, 1.0f) * 3.0f);
		return ImVec2(p.x + dx * br + wave, p.y + dy * br * 1.4f - h * 0.0015f * m * (0.5f + 0.5f * std::sin(t * 1.25f)));
	}

	// a textured grid; f(u, v, ImVec2& pos, ImVec2& uv, ImU32& col)
	template <class F>
	static void Grid(ImDrawList* dl, SDL_Texture* tex, int nx, int ny, F f) {
		if (tex == nullptr) return;
		dl->PushTexture(Ref(tex));
		const int vn = (nx + 1) * (ny + 1);
		dl->PrimReserve(nx * ny * 6, vn);
		const ImDrawIdx base = static_cast<ImDrawIdx>(dl->_VtxCurrentIdx);
		for (int j = 0; j <= ny; j++)
			for (int i = 0; i <= nx; i++) {
				ImVec2 pos, uv;
				ImU32  col;
				f(static_cast<float>(i) / nx, static_cast<float>(j) / ny, pos, uv, col);
				dl->PrimWriteVtx(pos, uv, col);
			}
		for (int j = 0; j < ny; j++)
			for (int i = 0; i < nx; i++) {
				const ImDrawIdx a0 = static_cast<ImDrawIdx>(base + j * (nx + 1) + i), a1 = static_cast<ImDrawIdx>(a0 + 1);
				const ImDrawIdx b0 = static_cast<ImDrawIdx>(a0 + nx + 1), b1 = static_cast<ImDrawIdx>(b0 + 1);
				dl->PrimWriteIdx(a0);
				dl->PrimWriteIdx(a1);
				dl->PrimWriteIdx(b1);
				dl->PrimWriteIdx(a0);
				dl->PrimWriteIdx(b1);
				dl->PrimWriteIdx(b0);
			}
		dl->PopTexture();
	}

	// a quad of `tex` centred at c, `along` its long axis direction (unit), half sizes hl (along) / hw (across)
	static void Streak(ImDrawList* dl, SDL_Texture* tex, ImVec2 c, ImVec2 along, float hl, float hw, ImU32 col) {
		const ImVec2 ax(along.x * hl, along.y * hl), ac(-along.y * hw, along.x * hw);
		dl->AddImageQuad(Ref(tex), ImVec2(c.x - ax.x - ac.x, c.y - ax.y - ac.y), ImVec2(c.x + ax.x - ac.x, c.y + ax.y - ac.y),
		                 ImVec2(c.x + ax.x + ac.x, c.y + ax.y + ac.y), ImVec2(c.x - ax.x + ac.x, c.y - ax.y + ac.y), ImVec2(0, 0), ImVec2(1, 0), ImVec2(1, 1),
		                 ImVec2(0, 1), col);
	}
	static void Sprite(ImDrawList* dl, SDL_Texture* tex, ImVec2 c, float r, ImU32 col) {
		dl->AddImage(Ref(tex), ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r), ImVec2(0, 0), ImVec2(1, 1), col);
	}

	// the fire's flicker (several incommensurate sines: no visible period)
	float Flicker(float k = 0.0f) const {
		return 0.62f + 0.18f * std::sin(t * 7.3f + k) + 0.11f * std::sin(t * 13.1f + 1.7f + k * 2.0f) + 0.09f * std::sin(t * 2.3f + 0.4f + k);
	}

	// The image and what lies on it: image (warped mesh), fire light on its highlights, animated rim on its edges.
	void DrawImage(ImDrawList* dl, SDL_Texture* bg, ImVec2 p0, ImVec2 p1, float time, float u, int lvl) {
		t     = time;
		unit  = u;
		level = lvl;
		img0  = p0;
		img1  = p1;
		const int nx = level == 2 ? 40 : 20, ny = level == 2 ? 24 : 12;
		auto      pos = [&](float uu, float vv) { return Warp(ImVec2(p0.x + (p1.x - p0.x) * uu, p0.y + (p1.y - p0.y) * vv)); };
		if (level == 0) {
			dl->AddImage(Ref(bg), p0, p1);
			return;
		}
		Grid(dl, bg, nx, ny, [&](float uu, float vv, ImVec2& p, ImVec2& uv, ImU32& c) {
			p  = pos(uu, vv);
			uv = ImVec2(uu, vv);
			c  = IM_COL32_WHITE;
		});
		const float fl = Flicker();
		// fire light from below / the subject's side: warm, flickering, stronger low in the frame
		Grid(dl, lights, nx, ny, [&](float uu, float vv, ImVec2& p, ImVec2& uv, ImU32& c) {
			p              = pos(uu, vv);
			uv             = ImVec2(uu, vv);
			const float lo = 0.35f + 0.65f * Smooth(0.15f, 1.0f, vv);
			c              = Col(1.0f, 0.55f + 0.1f * fl, 0.22f, 0.22f * fl * lo);
		});
		// rim: a slow band of light sweeping across the bright edges, warm on the fire side, cold on the other
		Grid(dl, edges, nx, ny, [&](float uu, float vv, ImVec2& p, ImVec2& uv, ImU32& c) {
			p                 = pos(uu, vv);
			uv                = ImVec2(uu, vv);
			const float sweep = 0.5f + 0.5f * std::sin(t * 0.55f - (uu * 3.0f + vv * 1.5f) * 2.2f);
			const float warm  = Smooth(0.2f, 0.9f, vv);
			c = Col(0.55f + 0.45f * warm, 0.62f + 0.05f * warm, 0.85f - 0.6f * warm, (0.10f + 0.30f * sweep * sweep) * (0.75f + 0.25f * fl));
		});
	}

	// Smoke: `layers` of noise over a swirling mesh; depth 0 far (slow, small, faint) .. 1 near (fast, big)
	void DrawSmoke(ImDrawList* dl, ImVec2 size, bool near_layers, float alpha) {
		if (level == 0) return;
		const int   n   = level == 2 ? 3 : 1;
		const float asp = size.x / std::max(size.y, 1.0f);
		for (int l = 0; l < n; l++) {
			const float depth = near_layers ? 0.55f + 0.45f * l / std::max(1, n - 1) : 0.1f + 0.3f * l / std::max(1, n - 1);
			const float scale = 0.55f + 0.9f * (1.0f - depth); // texture repeats across the screen height
			const float spd   = 0.006f + 0.02f * depth;
			const float ox = t * spd * (l % 2 == 0 ? 1.0f : -0.7f) + l * 0.37f, oy = -t * spd * 0.55f + l * 0.21f;
			// additive (it only adds light: the image keeps its brightness and contrast), so fainter than the old blended layer
			const float a  = alpha * (near_layers ? 0.07f + 0.03f * (1.0f - depth) : 0.09f);
			SDL_Texture* tex = smoke[l % 2];
			Grid(dl, tex, level == 2 ? 16 : 8, level == 2 ? 9 : 5, [&](float uu, float vv, ImVec2& p, ImVec2& uv, ImU32& c) {
				p = ImVec2(uu * size.x, vv * size.y);
				// curl-like swirl: a divergence-poor pair of sines (the gradient of one field turned 90 degrees)
				const float ph = t * (0.12f + 0.1f * depth) + l * 1.9f;
				const float sx = std::cos(vv * 5.0f + ph) * 0.035f, sy = -std::cos(uu * 4.0f * asp * 0.6f - ph * 0.8f) * 0.035f;
				uv             = ImVec2(uu * asp * scale + ox + sx, vv * scale + oy + sy);
				// light: warm low (the fire), cold high; thicker near the bottom; thin in the panel-free middle
				const float warm = Smooth(0.25f, 1.0f, vv);
				const float dens = (0.35f + 0.65f * Smooth(0.0f, 0.95f, vv)) * (0.75f + 0.25f * std::sin(ph * 0.7f + uu * 3.0f));
				const float fl   = 0.85f + 0.15f * Flicker(uu * 2.0f);
				c = Col((0.52f + 0.48f * warm * fl), (0.58f + 0.0f * warm) * (0.75f + 0.25f * (1.0f - warm)) + 0.08f * warm, 0.72f - 0.48f * warm, a * dens);
			});
		}
	}

	// ---- particles ----------------------------------------------------------------------------------------------
	void SpawnEmber(Ember& e, ImVec2 size, bool anywhere) {
		e.p        = ImVec2(rng.R(-0.05f, 1.05f) * size.x, anywhere ? rng.R(0.2f, 1.05f) * size.y : size.y + rng.R(0.0f, 40.0f) * unit);
		e.v        = ImVec2(rng.R(-20.0f, 20.0f) * unit, -rng.R(40.0f, 140.0f) * unit);
		e.max_life = rng.R(3.0f, 8.0f);
		e.life     = anywhere ? rng.R(0.0f, e.max_life) : 0.0f;
		e.size     = rng.R(1.0f, 2.6f) * unit;
		e.phase    = rng.R(0.0f, 6.28f);
		e.heat     = rng.R(0.5f, 1.0f);
	}

	void Update(ImVec2 size, float dt, int ember_n, int dust_n, int bokeh_n) {
		if (static_cast<int>(embers.size()) != ember_n) {
			embers.resize(static_cast<size_t>(ember_n));
			for (auto& e: embers) SpawnEmber(e, size, true);
		}
		if (static_cast<int>(dust.size()) != dust_n) {
			dust.resize(static_cast<size_t>(dust_n));
			for (auto& m: dust) m = {rng.F(), rng.F(), rng.F(), rng.R(-0.004f, 0.004f), rng.R(-0.003f, 0.002f), rng.R(0.0f, 6.28f)};
		}
		if (static_cast<int>(bok.size()) != bokeh_n) {
			bok.resize(static_cast<size_t>(bokeh_n));
			for (auto& b: bok)
				b = {ImVec2(rng.F() * size.x, rng.F() * size.y), ImVec2(rng.R(-8, 8) * unit, -rng.R(6, 22) * unit), rng.R(22, 70) * unit, rng.R(0.05f, 0.14f),
				     rng.R(0, 6.28f)};
		}
		const float wind = (18.0f + 14.0f * std::sin(t * 0.21f)) * unit;
		for (auto& e: embers) {
			e.life += dt;
			const float tz = std::sin(e.p.y * 0.012f / unit + t * 1.3f + e.phase) * 60.0f * unit; // turbulence
			e.v.x += (wind + tz - e.v.x * 0.6f) * dt;
			e.v.y += (-30.0f * unit * e.heat - e.v.y * 0.25f) * dt; // buoyancy against drag
			e.p.x += e.v.x * dt;
			e.p.y += e.v.y * dt;
			if (e.life > e.max_life || e.p.y < -30.0f * unit || e.p.x > size.x + 40 * unit || e.p.x < -40 * unit) SpawnEmber(e, size, false);
		}
		for (auto& m: dust) {
			m.x += (m.vx + 0.002f * std::sin(t * 0.3f + m.phase)) * dt;
			m.y += (m.vy + 0.0015f * std::cos(t * 0.27f + m.phase * 1.3f)) * dt;
			m.x -= std::floor(m.x);
			m.y -= std::floor(m.y);
		}
		for (auto& b: bok) {
			b.p.x += (b.v.x + wind * 0.3f) * dt;
			b.p.y += b.v.y * dt;
			if (b.p.y < -b.size) b.p.y += size.y + 2 * b.size;
			if (b.p.x > size.x + b.size) b.p.x -= size.x + 2 * b.size;
			if (b.p.x < -b.size) b.p.x += size.x + 2 * b.size;
		}
	}

	// the light beam: from high on the subject's side, falling diagonally (dust shines inside it)
	void Beam(ImVec2 size, ImVec2* o, ImVec2* d) const {
		const bool r = a.subject_right;
		*o           = ImVec2(size.x * (r ? 0.78f : 0.22f), -size.y * 0.15f);
		const float dx = r ? -0.38f : 0.38f, n = std::sqrt(dx * dx + 1.0f);
		*d = ImVec2(dx / n, 1.0f / n);
	}

	// Everything in front of the image: beam, dust, near smoke, embers, glints, foreground bokeh.
	void DrawFront(ImDrawList* dl, ImVec2 size, float dt, float alpha) {
		if (level == 0) return;
		const bool hi = level == 2;
		Update(size, dt, hi ? 150 : 55, hi ? 240 : 80, hi ? 12 : 4);
		const float fl = Flicker();
		// beam
		ImVec2 bo, bd;
		Beam(size, &bo, &bd);
		const float blen = size.y * 1.4f;
		Streak(dl, glow, ImVec2(bo.x + bd.x * blen * 0.5f, bo.y + bd.y * blen * 0.5f), bd, blen * 0.6f, size.x * 0.10f, Col(0.85f, 0.88f, 1.0f, 0.07f * alpha));
		// dust: depth z (0 far .. 1 near), focus at z 0.4: farther or nearer = bigger and fainter (depth of field)
		for (const auto& m: dust) {
			const ImVec2 p(m.x * size.x, m.y * size.y);
			const float  along = (p.x - bo.x) * bd.x + (p.y - bo.y) * bd.y;
			const float  dist  = std::abs((p.x - bo.x) * bd.y - (p.y - bo.y) * bd.x);
			const float  bw    = size.x * (0.05f + 0.08f * Sat(along / blen));
			const float  lit   = std::exp(-(dist / bw) * (dist / bw));
			const float  blur  = std::abs(m.z - 0.4f);
			const float  r     = (1.2f + 2.5f * m.z + 9.0f * blur * blur) * unit;
			const float  tw    = 0.75f + 0.25f * std::sin(t * 1.7f + m.phase);
			const float  aa    = (0.05f + 0.75f * lit) * tw * (0.9f - 0.6f * blur) * alpha * (1.0f / (1.0f + blur * 3.0f));
			if (aa < 0.01f) continue;
			Sprite(dl, glow, p, r * 2.2f, Col(1.0f, 0.95f, 0.85f, aa));
		}
		// near smoke over the image (thin)
		DrawSmoke(dl, size, true, alpha);
		// embers: a streak along the velocity (motion trail) plus a hot core; additive
		for (const auto& e: embers) {
			const float k   = e.life / e.max_life;
			const float fad = Smooth(0.0f, 0.08f, k) * (1.0f - Smooth(0.6f, 1.0f, k));
			const float fli = 0.65f + 0.35f * std::sin(t * (9.0f + e.phase * 2.0f) + e.phase);
			const float hot = e.heat * (1.0f - k * 0.6f);
			const float aa  = fad * fli * alpha * (0.6f + 0.4f * fl);
			if (aa < 0.01f) continue;
			const ImU32 c   = Col(1.0f, 0.35f + 0.5f * hot, 0.08f + 0.35f * hot * hot, aa);
			const float spd = std::sqrt(e.v.x * e.v.x + e.v.y * e.v.y);
			if (hi && spd > 1.0f) {
				const ImVec2 dir(e.v.x / spd, e.v.y / spd);
				const float  tl = std::min(spd * 0.07f, 26.0f * unit) + e.size;
				Streak(dl, glow, ImVec2(e.p.x - dir.x * tl * 0.5f, e.p.y - dir.y * tl * 0.5f), dir, tl, e.size * 1.4f, c);
			}
			Sprite(dl, glow, e.p, e.size * 3.2f, c);
			Sprite(dl, glow, e.p, e.size * 1.1f, Col(1.0f, 0.95f, 0.7f, aa));
		}
		// glints on the image's brightest points: brief four-point stars, at random
		if (a.valid && !a.glints.empty()) {
			if (t >= next_glint) {
				glint_ev.push_back({static_cast<int>(rng.Next() % a.glints.size()), t, rng.R(0.25f, 0.55f), rng.R(10.0f, 22.0f) * unit});
				next_glint = t + rng.R(hi ? 0.5f : 1.2f, hi ? 2.0f : 3.5f);
			}
			for (size_t i = 0; i < glint_ev.size();) {
				const auto& g = glint_ev[i];
				const float k = (t - g.t0) / g.dur;
				if (k >= 1.0f) {
					glint_ev.erase(glint_ev.begin() + static_cast<ptrdiff_t>(i));
					continue;
				}
				const ImVec2 uv = a.glints[static_cast<size_t>(g.i)];
				const ImVec2 p  = Warp(ImVec2(img0.x + (img1.x - img0.x) * uv.x, img0.y + (img1.y - img0.y) * uv.y));
				const float  s  = std::sin(k * 3.14159f);
				const float  rot = 0.35f + k * 0.4f;
				const ImU32  c   = Col(1.0f, 0.97f, 0.9f, s * alpha);
				Streak(dl, glow, p, ImVec2(std::cos(rot), std::sin(rot)), g.size * s, g.size * 0.06f + unit, c);
				Streak(dl, glow, p, ImVec2(-std::sin(rot), std::cos(rot)), g.size * s * 0.7f, g.size * 0.05f + unit, c);
				Sprite(dl, glow, p, g.size * 0.35f * s, Col(1.0f, 0.9f, 0.75f, s * alpha));
				i++;
			}
		}
		// foreground bokeh (embers out of focus, very close to the camera)
		for (const auto& b: bok) {
			const float tw = 0.7f + 0.3f * std::sin(t * 0.9f + b.phase);
			Sprite(dl, bokeh, b.p, b.size, Col(1.0f, 0.55f, 0.2f, b.alpha * tw * alpha));
		}
	}
};

} // namespace Fx
