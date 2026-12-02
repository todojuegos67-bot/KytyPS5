// (bossrush-niebla2) The Boss Rush's travel screen: the white fog of crossing a Demon's Souls fog gate, and the large
// soulslike title over it ("ACCEDIENDO A LA ARENA" / "VOLVIENDO"). Header-only, ImGui draw lists only (the game's overlay,
// Vulkan, ImGui 1.92 managed textures): ds-bossrush.inc uses it, and the off-line test (a PNG of a frame) uses this very
// code.
//
// Why drawn and not the game's own effect (Ghidra, eboot 01.007.000): the gate's fog is a map object's particle FX
// (the path prefix "$/particles/fogdoors/" @ 0x0248b5bd is only compared in the particle resource constructor
// FUN_00712860), and the white fill when crossing is the camera passing through those particles during the gate's
// object action (DsUIObjAction @ 0x024e20ca, FUN_0078c100: the "cross" prompt). There is no post-process or screen
// effect to call: it needs a fog-gate object in the loaded map and the player at it, which the travel does not have
// (the arena is still loading). So it is imitated: luminous white, swirling, denser and brighter in the middle, and on
// leaving it OPENS from the centre outwards, as the fog does when you step through.
//
// The fog: one 512x512 seamless domain-warped fBm (alpha only, white), made once on a worker thread the first time the
// screen is wanted (~50 ms, never on the render thread) and registered as an ImGui user texture (1 MB). Drawn as
// meshes with per-vertex alpha: two layers turning slowly in opposite directions with a twist (the swirl), two drifting
// sideways (tiled, split at the tile borders: the overlay's sampler clamps), over a white glow that breathes. ~5 k vertices while
// shown; nothing at all (no vertex, no call) while hidden.
#pragma once

#include "port/ds-style.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace DsNiebla {

using DsStyle::C;
using DsStyle::Rgb;

constexpr int kTex = 512;

struct State {
	std::mutex            m;
	std::vector<uint8_t>  pixels; // the finished field (RGBA), until registered
	bool                  building = false;
	ImTextureData*        tex      = nullptr;
	ImGuiContext*         ctx      = nullptr;
	float                 since    = 0.0f; // the time the texture arrived (its layers fade in)
	bool                  have_since = false;
};
inline State& S() {
	static State s;
	return s;
}

inline uint32_t Hash(uint32_t x) {
	x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
	return x;
}
inline float Rand01(uint32_t x) { return static_cast<float>(Hash(x) & 0xFFFFFFu) / 16777216.0f; }
// Value noise on a lattice of `period` cells that wraps (tileable), quintic interpolation.
inline float Noise(float x, float y, int period, uint32_t seed) {
	const int   xi = static_cast<int>(std::floor(x)), yi = static_cast<int>(std::floor(y));
	const float fx = x - static_cast<float>(xi), fy = y - static_cast<float>(yi);
	const auto  q  = [](float t) { return t * t * t * (t * (t * 6 - 15) + 10); };
	const auto  v  = [&](int a, int b) {
        a = ((a % period) + period) % period;
        b = ((b % period) + period) % period;
        return Rand01(seed ^ (static_cast<uint32_t>(a) * 73856093u) ^ (static_cast<uint32_t>(b) * 19349663u));
	};
	const float u = q(fx), w = q(fy);
	const float a = v(xi, yi) + (v(xi + 1, yi) - v(xi, yi)) * u;
	const float b = v(xi, yi + 1) + (v(xi + 1, yi + 1) - v(xi, yi + 1)) * u;
	return a + (b - a) * w;
}
// fBm in texture space (0..1 wraps), from `base` cells.
inline float Fbm(float x, float y, int base, int oct, uint32_t seed) {
	float sum = 0, amp = 1, norm = 0;
	int   period = base;
	for (int o = 0; o < oct; o++) {
		sum += amp * Noise(x * static_cast<float>(period), y * static_cast<float>(period), period, seed + static_cast<uint32_t>(o) * 977u);
		norm += amp;
		amp *= 0.5f;
		period *= 2;
	}
	return sum / norm;
}
// The field: fBm warped by two other fBm (periodic displacement: still seamless): curling wisps and veils.
inline std::vector<uint8_t> Make() {
	std::vector<float> f(static_cast<size_t>(kTex) * kTex);
	float              lo = 1e9f, hi = -1e9f;
	for (int y = 0; y < kTex; y++)
		for (int x = 0; x < kTex; x++) {
			const float u = (static_cast<float>(x) + 0.5f) / kTex, v = (static_cast<float>(y) + 0.5f) / kTex;
			const float wx = Fbm(u, v, 3, 4, 0x1234u) - 0.5f, wy = Fbm(u, v, 3, 4, 0x9876u) - 0.5f;
			const float n  = Fbm(u + wx * 0.55f, v + wy * 0.55f, 4, 6, 0x51u);
			f[static_cast<size_t>(y) * kTex + x] = n;
			lo = std::min(lo, n);
			hi = std::max(hi, n);
		}
	std::vector<uint8_t> px(static_cast<size_t>(kTex) * kTex * 4);
	for (int i = 0; i < kTex * kTex; i++) {
		float n = (f[static_cast<size_t>(i)] - lo) / std::max(1e-4f, hi - lo);
		n       = std::clamp((n - 0.18f) / 0.72f, 0.0f, 1.0f);
		n       = n * n * (3 - 2 * n);
		const float d = Rand01(0xD17Bu + static_cast<uint32_t>(i)) + Rand01(0x9E37u + static_cast<uint32_t>(i) * 7u) - 1.0f; // (no banding)
		px[static_cast<size_t>(i) * 4 + 0] = px[static_cast<size_t>(i) * 4 + 1] = px[static_cast<size_t>(i) * 4 + 2] = 255;
		px[static_cast<size_t>(i) * 4 + 3] = static_cast<uint8_t>(std::clamp(n * 255.0f + d, 0.0f, 255.0f));
	}
	return px;
}
// Starts the field on a worker thread (once per ImGui context); registers it when ready. Returns the texture (or null).
inline ImTextureData* Texture(float now) {
	State& s = S();
	std::lock_guard lock(s.m);
	if (s.ctx != ImGui::GetCurrentContext()) { // another context: the old one's textures went with it
		s.ctx        = ImGui::GetCurrentContext();
		s.tex        = nullptr;
		s.have_since = false;
	}
	if (s.tex != nullptr) return s.tex;
	if (!s.pixels.empty()) {
		s.tex = IM_NEW(ImTextureData)();
		s.tex->Create(ImTextureFormat_RGBA32, kTex, kTex);
		std::memcpy(s.tex->GetPixels(), s.pixels.data(), s.pixels.size());
		s.tex->UseColors = true;
		ImGui::RegisterUserTexture(s.tex);
		std::vector<uint8_t>().swap(s.pixels);
		s.since      = now;
		s.have_since = true;
		return s.tex;
	}
	if (!s.building) {
		s.building = true;
		std::thread([] {
			auto   px = Make();
			State& st = S();
			std::lock_guard l(st.m);
			st.pixels   = std::move(px);
			st.building = false;
		}).detach();
	}
	return nullptr;
}
// (the off-line test: build the field now, on this thread)
inline void MakeNow() {
	auto px = Make();
	std::lock_guard l(S().m);
	S().pixels = std::move(px);
}

inline float Smooth(float e0, float e1, float x) {
	const float k = std::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
	return k * k * (3.0f - 2.0f * k);
}
inline float Ease(float t) {
	t = std::clamp(t, 0.0f, 1.0f);
	return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
}

// The screen's shape: where the fog is (0..1) at a point. Denser in the middle, a little thinner at the corners; `open`
// (0..1): the hole that opens from the centre as you step through.
struct Shape {
	float W, H, cx, cy, alpha, open;
	float At(float x, float y) const {
		const float dx = (x - cx) / (W * 0.5f), dy = (y - cy) / (H * 0.5f);
		const float r  = std::sqrt(dx * dx * 0.8f + dy * dy * 1.2f);
		float       k  = 1.0f - 0.30f * Smooth(0.25f, 1.35f, r);
		if (open > 0.0f) {
			const float edge = open * 1.9f;
			k *= Smooth(edge - 0.55f, edge, r);
		}
		return alpha * k;
	}
};

// One mesh: cells between xs[] and ys[]; uv(x, y, cell centre x, cell centre y), col(x, y) per vertex.
template <class Uv, class Col>
inline void Mesh(ImDrawList* dl, const std::vector<float>& xs, const std::vector<float>& ys, Uv uv, Col col) {
	for (size_t j = 0; j + 1 < ys.size(); j++)
		for (size_t i = 0; i + 1 < xs.size(); i++) {
			const float x0 = xs[i], x1 = xs[i + 1], y0 = ys[j], y1 = ys[j + 1];
			if (x1 <= x0 || y1 <= y0) continue;
			const float mx = (x0 + x1) * 0.5f, my = (y0 + y1) * 0.5f;
			const ImU32 c00 = col(x0, y0), c10 = col(x1, y0), c11 = col(x1, y1), c01 = col(x0, y1);
			if (((c00 | c10 | c11 | c01) & IM_COL32_A_MASK) == 0) continue;
			dl->PrimReserve(6, 4);
			const ImDrawIdx b = static_cast<ImDrawIdx>(dl->_VtxCurrentIdx);
			dl->PrimWriteVtx({x0, y0}, uv(x0, y0, mx, my), c00);
			dl->PrimWriteVtx({x1, y0}, uv(x1, y0, mx, my), c10);
			dl->PrimWriteVtx({x1, y1}, uv(x1, y1, mx, my), c11);
			dl->PrimWriteVtx({x0, y1}, uv(x0, y1, mx, my), c01);
			dl->PrimWriteIdx(b); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b + 1)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b + 2));
			dl->PrimWriteIdx(b); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b + 2)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b + 3));
		}
}
inline std::vector<float> Steps(float from, float to, int n) {
	std::vector<float> v;
	for (int i = 0; i <= n; i++) v.push_back(from + (to - from) * static_cast<float>(i) / static_cast<float>(n));
	return v;
}
inline ImU32 Rgba(Rgb c, float a) { return C(c, a); }

// The fog, full screen. a: 0..1 (shown), open: 0..1 (opening from the centre on the way out), tm: seconds.
inline void Wall(ImDrawList* dl, float W, float H, float unit, float a, float open, float tm) {
	const Shape sh {W, H, W * 0.5f, H * 0.47f, a, open};
	const auto  grid_x = Steps(0, W, 24), grid_y = Steps(0, H, 14);
	const ImVec2 white = dl->_Data->TexUvWhitePixel;
	// 1. the light: luminous white in the middle (the light behind the gate, breathing slowly), pale blue-grey at the
	// edges; nearly opaque (the travel's loading is under it)
	const float br = 0.85f + 0.15f * DsStyle::Breath(tm, 0.9f);
	Mesh(dl, grid_x, grid_y, [&](float, float, float, float) { return white; },
	     [&](float x, float y) {
		     const float dx = (x - sh.cx) / (W * 0.5f), dy = (y - sh.cy) / (H * 0.5f);
		     const float r  = std::sqrt(dx * dx + dy * dy);
		     const float l  = (1.0f - Smooth(0.0f, 1.3f, r)) * br;
		     const Rgb   c {static_cast<int>(206 + 49 * l), static_cast<int>(211 + 44 * l), static_cast<int>(222 + 33 * l)};
		     return Rgba(c, sh.At(x, y) * (0.88f + 0.10f * l));
	     });
	ImTextureData* tex = Texture(tm);
	if (tex != nullptr) {
		const float in = S().have_since ? Smooth(0.0f, 0.6f, tm - S().since) : 1.0f;
		dl->PushTexture(tex->GetTexRef());
		// 2. the swirl: the field over the whole screen, turning slowly around the middle (two layers, opposite ways),
		// twisted more towards the centre (a vortex), breathing in scale
		const float hd = std::sqrt(W * W + H * H) * 0.5f;
		for (int L = 0; L < 2; L++) {
			const float dir = L == 0 ? 1.0f : -1.0f;
			const float ang = dir * tm * (L == 0 ? 0.045f : 0.032f) + L * 2.1f;
			const float zm  = (L == 0 ? 0.92f : 0.80f) + 0.03f * std::sin(tm * 0.21f + L);
			const float tw  = dir * (0.9f + 0.25f * std::sin(tm * 0.13f + L * 1.7f));
			const Rgb   col = L == 0 ? Rgb {255, 255, 255} : Rgb {170, 180, 202};
			const float k   = (L == 0 ? 0.70f : 0.22f) * in;
			Mesh(dl, grid_x, grid_y,
			     [&](float x, float y, float, float) {
				     const float dx = (x - sh.cx) / hd, dy = (y - sh.cy) / hd;
				     const float r  = std::sqrt(dx * dx + dy * dy);
				     const float an = ang + tw * (1.0f - r) * (1.0f - r);
				     const float cs = std::cos(an), sn = std::sin(an);
				     return ImVec2 {0.5f + (dx * cs - dy * sn) * 0.48f * zm, 0.5f + (dx * sn + dy * cs) * 0.48f * zm};
			     },
			     [&](float x, float y) { return Rgba(col, sh.At(x, y) * k); });
		}
		// 3. the drift: finer veils crossing sideways (tiled, the cells split at the tile borders), two depths
		for (int L = 0; L < 2; L++) {
			const float tile = (L == 0 ? 760.0f : 1150.0f) * unit;
			const float ox   = (L == 0 ? 1.0f : -1.0f) * tm * (L == 0 ? 38.0f : 22.0f) * unit + L * 310.0f * unit;
			const float oy   = std::sin(tm * 0.17f + L) * 40.0f * unit + tm * (L == 0 ? -9.0f : 5.0f) * unit;
			std::vector<float> xs = grid_x, ys = grid_y;
			for (float t = -std::fmod(std::fmod(ox, tile) + tile, tile); t < W; t += tile)
				if (t > 0) xs.push_back(t);
			for (float t = -std::fmod(std::fmod(oy, tile) + tile, tile); t < H; t += tile)
				if (t > 0) ys.push_back(t);
			std::sort(xs.begin(), xs.end());
			std::sort(ys.begin(), ys.end());
			const Rgb   col = L == 0 ? Rgb {255, 255, 255} : Rgb {236, 240, 248};
			const float k   = (L == 0 ? 0.42f : 0.34f) * in;
			Mesh(dl, xs, ys,
			     [&](float x, float y, float mx, float my) {
				     const float tx = std::floor((mx + ox) / tile), ty = std::floor((my + oy) / tile);
				     return ImVec2 {(x + ox) / tile - tx, (y + oy) / tile - ty};
			     },
			     [&](float x, float y) { return Rgba(col, sh.At(x, y) * k); });
		}
		dl->PopTexture();
	}
	// 5. pale soul motes drifting up through it
	for (int i = 0; i < 46; i++) {
		const float sp = 0.012f + 0.02f * DsStyle::Hash(i * 3 + 1);
		const float y  = H * (1.0f - std::fmod(DsStyle::Hash(i * 3 + 2) + tm * sp, 1.0f));
		const float x  = W * DsStyle::Hash(i * 3) + std::sin(tm * 0.5f + static_cast<float>(i)) * 16.0f * unit;
		const float fl = DsStyle::Breath(tm, 1.1f + DsStyle::Hash(i), static_cast<float>(i) * 1.7f);
		const float r  = (1.2f + 2.0f * DsStyle::Hash(i * 7)) * unit;
		const float k  = sh.At(x, y) * fl;
		dl->AddCircleFilled({x, y}, r * 4.0f, C({255, 255, 255}, k * 0.10f), 12);
		dl->AddCircleFilled({x, y}, r, C({255, 255, 255}, k * 0.75f), 8);
	}
}

// ---- The title ----
// Every glyph (4 vertices, ImGui's text quads) from v0 on: its alpha times the reveal at its centre, risen while it comes.
inline void Reveal(ImDrawList* dl, int v0, float x0, float w, float p, float soft, float rise) {
	for (int v = v0; v + 3 < dl->VtxBuffer.Size; v += 4) {
		ImDrawVert* q  = &dl->VtxBuffer[v];
		const float cx = (q[0].pos.x + q[2].pos.x) * 0.5f;
		const float k  = Smooth(0.0f, 1.0f, (p * (1.0f + soft) - (cx - x0) / std::max(1.0f, w)) / soft);
		for (int i = 0; i < 4; i++) {
			const auto al = static_cast<float>((q[i].col >> IM_COL32_A_SHIFT) & 0xFF) * k;
			q[i].col      = (q[i].col & ~IM_COL32_A_MASK) | (static_cast<ImU32>(al + 0.5f) << IM_COL32_A_SHIFT);
			q[i].pos.y += (1.0f - k) * rise;
		}
	}
}

struct TitleOut {
	float y0, y1, w; // the title's top, bottom, width (for what goes under it)
};
// The large soulslike title, centred at cy: a soft dark band under it, a halo of deep gold, the letters shaded from
// pale gold to old metal with a dark shadow (readable on the white fog), a light running through them, a slow breath
// of brightness; it comes in letter by letter (each rising and fading in) under a slow zoom 108 % -> 100 %, between
// two rules with rhombi that open from the centre. `head`: small tracked caps above ("BOSS RUSH"). since: seconds
// since it appeared; latin: the face tracks and is Cinzel (else no tracking).
inline TitleOut Title(ImDrawList* dl, ImFont* tf, ImFont* hf, float W, float cy, float unit, float a, float tm, float since,
                      const std::string& text, const std::string& head, bool latin) {
	const Rgb   light {255, 238, 190}, mid {226, 192, 120}, deep {128, 96, 48};
	const float trem = latin ? 0.10f : 0.02f;
	// the size: ~2.6x the old 54 px (140 px at 1080p), smaller if it does not fit in 88 % of the width
	float       ts = std::round(140.0f * unit);
	{
		const float w = DsStyle::TrackedWidth(tf, ts, text.c_str(), std::round(ts * trem));
		if (w > W * 0.88f) ts = std::floor(ts * W * 0.88f / w);
	}
	const float tr = std::round(ts * trem);
	const float tw = DsStyle::TrackedWidth(tf, ts, text.c_str(), tr);
	const float x0 = std::round(W * 0.5f - tw * 0.5f), ty = std::round(cy - ts * 0.58f);
	const float pulse = 0.80f + 0.20f * DsStyle::Breath(tm, 2.2f);
	const float in    = Ease(since / 1.8f);
	// the band
	{
		const float bw = std::min(W, tw * 1.35f + 200 * unit), bh = ts * 0.80f + 60 * unit;
		const float x0b = W * 0.5f - bw * 0.5f, x1b = W * 0.5f + bw * 0.5f, fade = bw * 0.30f;
		const Rgb   ink {10, 10, 14};
		for (int half = 0; half < 2; half++) {
			const float y0 = half == 0 ? cy - bh : cy, y1 = half == 0 ? cy : cy + bh;
			const ImU32 k0 = C(ink, 0), k1 = C(ink, a * 0.46f * in);
			const ImU32 top = half == 0 ? k0 : k1, bot = half == 0 ? k1 : k0;
			dl->AddRectFilledMultiColor({x0b, y0}, {x0b + fade, y1}, k0, top, bot, k0);
			dl->AddRectFilledMultiColor({x0b + fade, y0}, {x1b - fade, y1}, top, top, bot, bot);
			dl->AddRectFilledMultiColor({x1b - fade, y0}, {x1b, y1}, top, k0, k0, bot);
		}
	}
	const int v0 = dl->VtxBuffer.Size;
	// soft shadow (dark copies around and below), the halo of deep gold
	for (int d = 0; d < 8; d++) {
		const float an = static_cast<float>(d) * 0.785398f, r = ts * 0.022f;
		DsStyle::TrackedText(dl, tf, ts, {x0 + std::cos(an) * r, ty + ts * 0.03f + std::sin(an) * r}, IM_COL32(0, 0, 0, static_cast<int>(38 * a)), text.c_str(), tr);
	}
	for (int d = 0; d < 8; d++) {
		const float an = static_cast<float>(d) * 0.785398f + 0.39f, r = ts * 0.035f;
		DsStyle::TrackedText(dl, tf, ts, {x0 + std::cos(an) * r, ty + std::sin(an) * r}, C(mid, a * 0.10f * pulse), text.c_str(), tr);
	}
	DsStyle::TrackedText(dl, tf, ts, {x0 + std::max(2.0f, ts * 0.025f), ty + std::max(2.0f, ts * 0.035f)}, IM_COL32(0, 0, 0, static_cast<int>(220 * a)), text.c_str(), tr);
	// the letters: pale gold at the top, old metal at the foot (two ramps: light -> mid -> deep)
	{
		const int g0 = dl->VtxBuffer.Size;
		DsStyle::TrackedText(dl, tf, ts, {x0, ty}, IM_COL32(255, 255, 255, static_cast<int>(255 * a)), text.c_str(), tr);
		ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, g0, dl->VtxBuffer.Size, {x0, ty + ts * 0.22f}, {x0, ty + ts * 0.62f}, C(light, 1), C(mid, 1));
		for (int v = g0; v < dl->VtxBuffer.Size; v++) { // the lower half: mid -> deep
			ImDrawVert& q = dl->VtxBuffer[v];
			const float t = Smooth(ty + ts * 0.62f, ty + ts * 0.98f, q.pos.y);
			if (t <= 0.0f) continue;
			const auto lerp = [&](int s) {
				const int m = s == 0 ? mid.r : s == 1 ? mid.g : mid.b, d = s == 0 ? deep.r : s == 1 ? deep.g : deep.b;
				return static_cast<ImU32>(static_cast<float>(m) + static_cast<float>(d - m) * t);
			};
			q.col = (q.col & IM_COL32_A_MASK) | (lerp(0) << IM_COL32_R_SHIFT) | (lerp(1) << IM_COL32_G_SHIFT) | (lerp(2) << IM_COL32_B_SHIFT);
		}
	}
	// the breath: a warm brightening over the letters; the light running through them (every 3.2 s); the flash at start
	DsStyle::TrackedText(dl, tf, ts, {x0, ty}, C(light, a * 0.22f * (pulse - 0.8f) * 5.0f), text.c_str(), tr);
	{
		const float cyc = std::fmod(std::max(0.0f, since - 1.2f), 3.2f) / 1.6f;
		if (since > 1.2f && cyc < 1.0f) {
			const float sx = x0 - tw * 0.2f + cyc * tw * 1.4f, sw = std::max(1.0f, tw * 0.07f);
			const int   s0 = dl->VtxBuffer.Size;
			DsStyle::TrackedText(dl, tf, ts, {x0, ty}, IM_COL32(255, 252, 240, 255), text.c_str(), tr);
			for (int v = s0; v < dl->VtxBuffer.Size; v++) {
				const float d = (dl->VtxBuffer[v].pos.x - sx) / sw;
				ImU32&      c = dl->VtxBuffer[v].col;
				c = (c & ~IM_COL32_A_MASK) | (static_cast<ImU32>(255.0f * std::clamp(a * 0.9f * std::exp(-d * d), 0.0f, 1.0f)) << IM_COL32_A_SHIFT);
			}
		}
		const float flash = std::exp(-std::max(0.0f, since - 1.0f) * 2.5f) * Smooth(0.6f, 1.0f, since);
		if (flash > 0.02f) DsStyle::TrackedText(dl, tf, ts, {x0, ty}, IM_COL32(255, 250, 235, static_cast<int>(150 * a * flash)), text.c_str(), tr);
	}
	// letter by letter, each rising into place, under the slow zoom
	Reveal(dl, v0, x0, tw, std::clamp(since / 1.25f, 0.0f, 1.0f), 0.22f, ts * 0.16f);
	const float zoom = 1.0f + 0.08f * (1.0f - in);
	for (int v = v0; v < dl->VtxBuffer.Size; v++) {
		ImVec2& p = dl->VtxBuffer[v].pos;
		p.x       = W * 0.5f + (p.x - W * 0.5f) * zoom;
		p.y       = cy + (p.y - cy) * zoom;
	}
	// the rules (opening from the centre), and the small caps above
	const float rw = std::max(tw * 0.55f, 300 * unit) * Ease(since / 1.4f);
	const float ra = a * (0.85f + 0.15f * pulse);
	const float r0 = std::round(ty - 26 * unit), r1 = std::round(ty + ts * 1.06f + 18 * unit);
	if (rw > 20 * unit) {
		DsStyle::DiamondRule(dl, W * 0.5f - rw, W * 0.5f + rw, r0, ra, unit * 1.3f);
		DsStyle::DiamondRule(dl, W * 0.5f - rw, W * 0.5f + rw, r1, ra, unit * 1.3f);
	}
	if (!head.empty() && hf != nullptr) {
		const float hs = std::round(24 * unit), htr = std::round(hs * 0.34f);
		const float hw = DsStyle::TrackedWidth(hf, hs, head.c_str(), htr);
		const float hx = std::round(W * 0.5f - hw * 0.5f), hy = std::round(r0 - hs - 18 * unit);
		const float ha = a * Smooth(0.2f, 0.9f, since);
		DsStyle::TrackedText(dl, hf, hs, {hx + 1, hy + 2}, IM_COL32(0, 0, 0, static_cast<int>(200 * ha)), head.c_str(), htr);
		DsStyle::TrackedText(dl, hf, hs, {hx, hy}, C(DsStyle::kGoldHi, ha), head.c_str(), htr);
	}
	return {ty, r1, tw};
}

} // namespace DsNiebla
