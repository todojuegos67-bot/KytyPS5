// Traído de todojuegos67-bot/kytyps5 (GPL-2)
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
// The fog: one 512x512 seamless domain-warped fBm (alpha: density; RGB: brightness, brniebla5), made once on a worker thread the first time the
// screen is wanted (~200 ms, never on the render thread) and registered as an ImGui user texture (1 MB). Drawn as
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
// (brniebla5) more texture, the same one texture (made once on the worker thread, nothing more per frame): 7 octaves
// (down to 2 px), fine ridged filaments (1 - |2n - 1| of a second, more warped fBm: thin wisps along the folds) added to
// the density, and the BRIGHTNESS in RGB (was flat white): an independent fBm and the density's own depth, so every
// layer drawn with it gets lit crests and shaded hollows (the vertex colour multiplies it).
inline std::vector<uint8_t> Make() {
	const size_t       N = static_cast<size_t>(kTex) * kTex;
	std::vector<float> f(N), g(N);
	float              lo = 1e9f, hi = -1e9f, glo = 1e9f, ghi = -1e9f;
	for (int y = 0; y < kTex; y++)
		for (int x = 0; x < kTex; x++) {
			const float u = (static_cast<float>(x) + 0.5f) / kTex, v = (static_cast<float>(y) + 0.5f) / kTex;
			const float wx = Fbm(u, v, 3, 4, 0x1234u) - 0.5f, wy = Fbm(u, v, 3, 4, 0x9876u) - 0.5f;
			const float n  = Fbm(u + wx * 0.55f, v + wy * 0.55f, 4, 7, 0x51u);
			const float rd = Fbm(u + wx * 0.85f + 0.31f, v + wy * 0.85f, 8, 5, 0xA7u); // (the filaments: more warped, finer)
			const float fil = 1.0f - std::fabs(2.0f * rd - 1.0f);
			const float val = n + 0.12f * fil * fil * fil * fil;
			const float lit = Fbm(u - wy * 0.4f, v + wx * 0.4f, 5, 5, 0x3C1u); // (the light: independent of the density)
			f[static_cast<size_t>(y) * kTex + x] = val;
			g[static_cast<size_t>(y) * kTex + x] = lit;
			lo = std::min(lo, val), hi = std::max(hi, val);
			glo = std::min(glo, lit), ghi = std::max(ghi, lit);
		}
	std::vector<uint8_t> px(N * 4);
	for (size_t i = 0; i < N; i++) {
		float n = (f[i] - lo) / std::max(1e-4f, hi - lo);
		n       = std::clamp((n - 0.18f) / 0.72f, 0.0f, 1.0f);
		n       = n * n * (3 - 2 * n);
		const float l  = (g[i] - glo) / std::max(1e-4f, ghi - glo);
		const float b  = std::clamp(0.70f + 0.22f * l + 0.10f * n, 0.0f, 1.0f); // 0.70..1: shaded hollows, lit crests
		const float d  = Rand01(0xD17Bu + static_cast<uint32_t>(i)) + Rand01(0x9E37u + static_cast<uint32_t>(i) * 7u) - 1.0f; // (no banding)
		const auto  bc = static_cast<uint8_t>(std::clamp(b * 255.0f + d, 0.0f, 255.0f));
		px[i * 4 + 0] = px[i * 4 + 1] = bc;
		px[i * 4 + 2] = static_cast<uint8_t>(std::clamp(b * 255.0f + d + 8.0f * (1.0f - b), 0.0f, 255.0f)); // (the hollows a touch colder)
		px[i * 4 + 3] = static_cast<uint8_t>(std::clamp(n * 255.0f + d, 0.0f, 255.0f));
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
	// (brniebla5) the base: no thinning at the corners, only the opening's hole: with alpha 1 (closed) fully opaque,
	// nothing of the game behind it shows; transparent only while it comes in / opens
	float Base(float x, float y) const {
		if (open <= 0.0f) return alpha;
		const float dx = (x - cx) / (W * 0.5f), dy = (y - cy) / (H * 0.5f);
		const float r  = std::sqrt(dx * dx * 0.8f + dy * dy * 1.2f);
		const float edge = open * 1.9f;
		return alpha * Smooth(edge - 0.55f, edge, r);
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

// The dark amber-black veil behind a block of text: a soft elliptical mesh (smooth falloff, ~80 % at its heart, no
// banding), never a flat band. Call it with the font atlas bound (its white texel).
inline void Veil(ImDrawList* dl, ImVec2 c, float rx, float ry, float a, Rgb tint = Rgb {18, 10, 4}) {
	if (a <= 0.002f) return;
	constexpr int S = 56, R = 8;
	const ImVec2  uv = dl->_Data->TexUvWhitePixel;
	const auto    col = [&](float t) {
        const float k = 1.0f - t * t;
        return C(tint, a * 0.80f * k * k);
	};
	dl->PrimReserve(S * 3 + S * (R - 1) * 6, 1 + S * R);
	const ImDrawIdx b = static_cast<ImDrawIdx>(dl->_VtxCurrentIdx);
	dl->PrimWriteVtx(c, uv, col(0.0f));
	for (int r = 1; r <= R; r++)
		for (int s = 0; s < S; s++) {
			const float t = static_cast<float>(r) / R, an = static_cast<float>(s) * 6.2831853f / S;
			dl->PrimWriteVtx({c.x + std::cos(an) * rx * t, c.y + std::sin(an) * ry * t}, uv, col(t));
		}
	const auto V = [&](int r, int s) { return static_cast<ImDrawIdx>(b + 1 + (r - 1) * S + (s % S)); };
	for (int s = 0; s < S; s++) dl->PrimWriteIdx(b), dl->PrimWriteIdx(V(1, s)), dl->PrimWriteIdx(V(1, s + 1));
	for (int r = 1; r < R; r++)
		for (int s = 0; s < S; s++) {
			dl->PrimWriteIdx(V(r, s)), dl->PrimWriteIdx(V(r + 1, s)), dl->PrimWriteIdx(V(r + 1, s + 1));
			dl->PrimWriteIdx(V(r, s)), dl->PrimWriteIdx(V(r + 1, s + 1)), dl->PrimWriteIdx(V(r, s + 1));
		}
}
// The same, white: the light at the heart of the vortex.
inline void VeilGlow(ImDrawList* dl, ImVec2 c, float rx, float ry, float a) { Veil(dl, c, rx, ry, a, Rgb {255, 255, 255}); }

// ---- (bossrush-niebla3) depth: light shafts and the vortex ----
// A quad with a colour per corner (the atlas' white texel: call it with the font atlas bound).
inline void Quad(ImDrawList* dl, const ImVec2* p, const ImU32* c) {
	const ImVec2 uv = dl->_Data->TexUvWhitePixel;
	dl->PrimReserve(6, 4);
	const ImDrawIdx b = static_cast<ImDrawIdx>(dl->_VtxCurrentIdx);
	for (int i = 0; i < 4; i++) dl->PrimWriteVtx(p[i], uv, c[i]);
	dl->PrimWriteIdx(b); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b + 1)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b + 2));
	dl->PrimWriteIdx(b); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b + 2)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b + 3));
}
// Volumetric light: shafts fanning down from behind the gate (above the screen), warm white, swaying and breathing
// slowly, and between them cold blue-grey shafts (the shadow of the fog's folds). Each a wedge, bright mid-screen,
// gone at both ends, softened by a wider faint copy. ~36 quads.
inline void Rays(ImDrawList* dl, float W, float H, const Shape& sh, float tm, float k) {
	if (k <= 0.002f) return;
	(void)W;
	const ImVec2 o {sh.cx, sh.cy - H * 0.95f};
	const float  d0 = H * 0.45f, dm = H * 0.98f, d1 = H * 1.95f;
	for (int i = 0; i < 18; i++) {
		const bool  dark = (i % 3) == 1;
		const float an   = -0.66f + 1.32f * (static_cast<float>(i) + 0.5f) / 18.0f + 0.06f * std::sin(tm * 0.11f + static_cast<float>(i) * 1.3f) +
		                 (DsStyle::Hash(i * 11) - 0.5f) * 0.05f;
		const float wid = (dark ? 0.020f : 0.011f) + 0.016f * DsStyle::Hash(i * 5 + 1);
		const float br  = 0.45f + 0.55f * DsStyle::Breath(tm, 0.31f + 0.35f * DsStyle::Hash(i * 3), static_cast<float>(i) * 2.1f);
		const Rgb   col = dark ? Rgb {104, 116, 146} : Rgb {255, 250, 236};
		const float pk  = k * br * (dark ? 0.16f : 0.30f);
		const ImVec2 dir {std::sin(an), std::cos(an)}, nrm {std::cos(an), -std::sin(an)};
		for (int s = 0; s < 2; s++) { // the faint wide copy, the core
			const float w = wid * (s == 0 ? 2.2f : 1.0f), al = pk * (s == 0 ? 0.35f : 0.65f);
			const auto  P = [&](float d, float side) { return ImVec2 {o.x + dir.x * d + nrm.x * side * w * d, o.y + dir.y * d + nrm.y * side * w * d}; };
			const auto  A = [&](ImVec2 q, float f) { return C(col, al * f * sh.At(q.x, q.y) / std::max(0.001f, sh.alpha)); };
			const ImVec2 a0 = P(d0, -1), a1 = P(d0, 1), b0 = P(dm, -1), b1 = P(dm, 1), c0 = P(d1, -1), c1 = P(d1, 1);
			const ImVec2 q0[4] = {a0, a1, b1, b0}, q1[4] = {b0, b1, c1, c0};
			const ImU32  k0[4] = {A(a0, 0), A(a1, 0), A(b1, 1), A(b0, 1)}, k1[4] = {A(b0, 1), A(b1, 1), A(c1, 0), A(c0, 0)};
			Quad(dl, q0, k0);
			Quad(dl, q1, k1);
		}
	}
}
// The vortex: the fog field mapped in polar coordinates around the middle, flowing INTO the centre (the texture's
// radial coordinate scrolls outwards) and twisting more the nearer it is (a tunnel that draws you in while the arena
// loads). The cells are split at the texture's tile borders (the overlay's sampler clamps). k: its strength; col: its
// tint (a cold grey pass for the shadowed streaks, a white one for the lit).
inline void Vortex(ImDrawList* dl, float H, const Shape& sh, float tm, float k, Rgb col, float speed, float twist, float phase) {
	if (k <= 0.002f) return;
	const float        R = H * 0.66f, ax = 1.32f, r0 = 0.03f, kv = 1.7f, tiles = 3.0f;
	const float        vo = tm * speed + phase;
	std::vector<float> us = Steps(0.0f, 1.0f, 42), rs = Steps(r0, 1.0f, 16);
	for (int n = 1; n < 3; n++) us.push_back(static_cast<float>(n) / tiles);
	for (float v = std::ceil(r0 * kv + vo); ; v += 1.0f) {
		const float r = (v - vo) / kv;
		if (r >= 1.0f) break;
		if (r > r0) rs.push_back(r);
	}
	std::sort(us.begin(), us.end());
	std::sort(rs.begin(), rs.end());
	const float spin = tm * (0.22f + 0.05f * phase);
	const auto  pos  = [&](float u, float r) {
        const float an = u * 6.2831853f + twist / (r + 0.16f) + spin;
        return ImVec2 {sh.cx + std::cos(an) * r * R * ax, sh.cy + std::sin(an) * r * R};
	};
	const auto alpha = [&](float r, ImVec2 p) { return C(col, k * Smooth(r0, 0.24f, r) * (1.0f - Smooth(0.58f, 1.0f, r)) * sh.At(p.x, p.y)); };
	for (size_t j = 0; j + 1 < rs.size(); j++)
		for (size_t i = 0; i + 1 < us.size(); i++) {
			const float u0 = us[i], u1 = us[i + 1], ra = rs[j], rb = rs[j + 1];
			if (u1 <= u0 || rb <= ra) continue;
			const float fu = std::floor((u0 + u1) * 0.5f * tiles), fv = std::floor((ra + rb) * 0.5f * kv + vo);
			const auto  uv = [&](float u, float r) { return ImVec2 {u * tiles - fu, r * kv + vo - fv}; };
			const ImVec2 p00 = pos(u0, ra), p10 = pos(u1, ra), p11 = pos(u1, rb), p01 = pos(u0, rb);
			const ImU32  c00 = alpha(ra, p00), c10 = alpha(ra, p10), c11 = alpha(rb, p11), c01 = alpha(rb, p01);
			if (((c00 | c10 | c11 | c01) & IM_COL32_A_MASK) == 0) continue;
			dl->PrimReserve(6, 4);
			const ImDrawIdx b = static_cast<ImDrawIdx>(dl->_VtxCurrentIdx);
			dl->PrimWriteVtx(p00, uv(u0, ra), c00);
			dl->PrimWriteVtx(p10, uv(u1, ra), c10);
			dl->PrimWriteVtx(p11, uv(u1, rb), c11);
			dl->PrimWriteVtx(p01, uv(u0, rb), c01);
			dl->PrimWriteIdx(b); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b + 1)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b + 2));
			dl->PrimWriteIdx(b); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b + 2)); dl->PrimWriteIdx(static_cast<ImDrawIdx>(b + 3));
		}
}

// (brniebla4) Curl flow: the curl of a stream function made of a few travelling sine waves (analytic: no texture, no
// state), so the displacement is divergence-free (it swirls, it never bunches up or tears) and bounded (no stretch builds
// up over time). Returns the displacement at (x, y) in screen units of `scale`, animated by tm.
inline ImVec2 Curl(float x, float y, float tm, float scale) {
	static constexpr float K[4][5] = { // kx, ky, speed, phase, amplitude
	    {1.3f, 0.9f, 0.23f, 0.0f, 1.00f}, {-0.8f, 1.7f, 0.17f, 1.9f, 0.70f}, {2.3f, -1.4f, 0.31f, 4.1f, 0.40f}, {-2.9f, -2.2f, 0.27f, 2.7f, 0.25f}};
	float dx = 0, dy = 0;
	for (const auto& k: K) {
		const float c = std::cos(k[0] * x / scale + k[1] * y / scale + k[2] * tm + k[3]) * k[4];
		dx += c * k[1]; // d psi / dy
		dy -= c * k[0]; // -d psi / dx
	}
	return {dx, dy};
}

// The fog, full screen. a: 0..1 (shown), open: 0..1 (opening from the centre on the way out), tm: seconds.
inline void Wall(ImDrawList* dl, float W, float H, float unit, float a, float open, float tm) {
	const float pull = a * (1.0f - Smooth(0.0f, 0.6f, open)); // (bossrush-niebla3) the vortex and the rays: while loading, gone as it opens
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
		     const Rgb   c {static_cast<int>(198 + 57 * l), static_cast<int>(204 + 51 * l), static_cast<int>(218 + 37 * l)}; // (bossrush-niebla3) a little deeper edges
		     return Rgba(c, sh.Base(x, y)); // (brniebla5) opaque while closed (was 0.62..0.98: the game showed through)
	     });
	ImTextureData* tex = Texture(tm);
	if (tex != nullptr) {
		const float in = S().have_since ? Smooth(0.0f, 0.6f, tm - S().since) : 1.0f;
		dl->PushTexture(tex->GetTexRef());
		// 2. the swirl: the field over the whole screen, turning slowly around the middle (two layers, opposite ways),
		// twisted more towards the centre (a vortex), breathing in scale
		const float hd = std::sqrt(W * W + H * H) * 0.5f;
		// (brniebla4) volume: the billows' shaded undersides, the same field a little lower-right in cold grey under the
		// white swirl (the light comes from the gate, up-centre), and a third layer advected by the curl flow (billowing)
		{
			const float ang = tm * 0.045f, zm = 0.92f + 0.03f * std::sin(tm * 0.21f), tw = 0.9f + 0.25f * std::sin(tm * 0.13f);
			Mesh(dl, grid_x, grid_y,
			     [&](float x, float y, float, float) {
				     const float dx = (x - sh.cx) / hd, dy = (y - sh.cy) / hd;
				     const float r  = std::sqrt(dx * dx + dy * dy);
				     const float an = ang + tw * (1.0f - r) * (1.0f - r);
				     const float cs = std::cos(an), sn = std::sin(an);
				     return ImVec2 {0.5f + (dx * cs - dy * sn) * 0.48f * zm - 0.012f, 0.5f + (dx * sn + dy * cs) * 0.48f * zm - 0.018f};
			     },
			     [&](float x, float y) { return Rgba(Rgb {112, 122, 150}, sh.At(x, y) * 0.30f * in); });
			// (brniebla5) the lit rims: the same field a little up-left in warm white (towards the gate's light), so each
			// billow gets a bright edge on its lit side over its shaded underside
			Mesh(dl, grid_x, grid_y,
			     [&](float x, float y, float, float) {
				     const float dx = (x - sh.cx) / hd, dy = (y - sh.cy) / hd;
				     const float r  = std::sqrt(dx * dx + dy * dy);
				     const float an = ang + tw * (1.0f - r) * (1.0f - r);
				     const float cs = std::cos(an), sn = std::sin(an);
				     return ImVec2 {0.5f + (dx * cs - dy * sn) * 0.48f * zm + 0.007f, 0.5f + (dx * sn + dy * cs) * 0.48f * zm + 0.010f};
			     },
			     [&](float x, float y) { return Rgba(Rgb {255, 250, 236}, sh.At(x, y) * 0.26f * in); });
		}
		{
			const auto  fx = Steps(0, W, 32), fy = Steps(0, H, 18);
			const float sc = H * 0.55f;
			Mesh(dl, fx, fy,
			     [&](float x, float y, float, float) {
				     const ImVec2 d = Curl(x, y, tm, sc);
				     return ImVec2 {0.5f + (x - sh.cx) / (W * 1.9f) + d.x * 0.035f + tm * 0.004f, 0.5f + (y - sh.cy) / (W * 1.9f) + d.y * 0.035f};
			     },
			     [&](float x, float y) {
				     const ImVec2 d = Curl(x, y, tm + 1.7f, sc); // (brighter where it rises)
				     return Rgba(Rgb {255, 255, 255}, sh.At(x, y) * (0.20f + 0.10f * std::clamp(-d.y, -1.0f, 1.0f)) * in);
			     });
		}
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
		// (bossrush-niebla3) the light shafts through the fog (untextured: the atlas' white texel), then the vortex
		dl->PopTexture();
		Rays(dl, W, H, sh, tm, pull);
		dl->PushTexture(tex->GetTexRef());
		Vortex(dl, H, sh, tm, pull * 0.55f * in, Rgb {122, 134, 166}, 0.16f, 0.55f, 0.0f);
		Vortex(dl, H, sh, tm, pull * 0.60f * in, Rgb {255, 255, 255}, 0.21f, 0.75f, 0.37f);
		dl->PopTexture();
		// the tunnel's light: a white heart the vortex flows into, breathing
		VeilGlow(dl, {sh.cx, sh.cy}, H * 0.50f, H * 0.36f, pull * (0.62f + 0.18f * DsStyle::Breath(tm, 1.3f)));
		// (brniebla4) soft light drifting through the fog: three wide pools wandering slowly, breathing out of phase
		for (int i = 0; i < 3; i++) {
			const float fi = static_cast<float>(i);
			const ImVec2 c {sh.cx + W * 0.30f * std::sin(tm * (0.07f + 0.02f * fi) + fi * 2.1f), sh.cy + H * 0.22f * std::sin(tm * (0.05f + 0.015f * fi) + fi * 1.3f)};
			VeilGlow(dl, c, H * (0.38f + 0.08f * fi), H * (0.24f + 0.05f * fi), a * (1.0f - Smooth(0.0f, 0.7f, open)) * 0.16f * DsStyle::Breath(tm, 0.35f + 0.1f * fi, fi * 2.4f) * sh.At(c.x, c.y) / std::max(0.001f, sh.alpha));
		}
		dl->PushTexture(tex->GetTexRef());
		// 3. the drift: finer veils crossing sideways (tiled, the cells split at the tile borders), three depths (parallax:
		// the nearer, the larger and faster)
		// (brniebla5) and a 4th, far and fine (tile 420): small curls and wisps between the large veils
		for (int L = 0; L < 4; L++) {
			const float tile = (L == 0 ? 760.0f : L == 1 ? 1150.0f : L == 2 ? 1750.0f : 420.0f) * unit;
			const float ox   = (L == 1 || L == 3 ? -1.0f : 1.0f) * tm * (L == 0 ? 38.0f : L == 1 ? 22.0f : L == 2 ? 74.0f : 14.0f) * unit + L * 310.0f * unit;
			const float oy   = std::sin(tm * 0.17f + L) * 40.0f * unit + tm * (L == 0 ? -9.0f : L == 1 ? 5.0f : L == 2 ? -16.0f : 3.0f) * unit;
			std::vector<float> xs = grid_x, ys = grid_y;
			for (float t = -std::fmod(std::fmod(ox, tile) + tile, tile); t < W; t += tile)
				if (t > 0) xs.push_back(t);
			for (float t = -std::fmod(std::fmod(oy, tile) + tile, tile); t < H; t += tile)
				if (t > 0) ys.push_back(t);
			std::sort(xs.begin(), xs.end());
			std::sort(ys.begin(), ys.end());
			const Rgb   col = L == 0 ? Rgb {255, 255, 255} : L == 1 ? Rgb {226, 232, 244} : L == 2 ? Rgb {255, 255, 255} : Rgb {236, 240, 250};
			const float k   = (L == 0 ? 0.42f : L == 1 ? 0.34f : L == 2 ? 0.26f : 0.30f) * in;
			Mesh(dl, xs, ys,
			     [&](float x, float y, float mx, float my) {
				     const float tx = std::floor((mx + ox) / tile), ty = std::floor((my + oy) / tile);
				     return ImVec2 {(x + ox) / tile - tx, (y + oy) / tile - ty};
			     },
			     [&](float x, float y) { return Rgba(col, sh.At(x, y) * k); });
		}
		dl->PopTexture();
	}
	// (bossrush-niebla3) a cold vignette: the gate's frame of darkness, the white light in the middle
	{
		const Rgb   v {66, 74, 96};
		const float k = a * (1.0f - Smooth(0.0f, 0.8f, open));
		const ImU32 d = C(v, k * 0.42f), z = C(v, 0.0f);
		const float ex = std::round(W * 0.30f), ey = std::round(H * 0.34f);
		dl->AddRectFilledMultiColor({0, 0}, {ex, H}, d, z, z, d);
		dl->AddRectFilledMultiColor({W - ex, 0}, {W, H}, z, d, d, z);
		dl->AddRectFilledMultiColor({0, 0}, {W, ey}, d, d, z, z);
		dl->AddRectFilledMultiColor({0, H - ey}, {W, H}, z, z, d, d);
	}
	// (brniebla4) the opening's rim: as the fog opens from the centre, a soft ring of light runs along its edge (the
	// fog lit from the arena behind it), fading as it reaches the screen's edge
	if (open > 0.01f && open < 0.99f) {
		const float edge = open * 1.9f - 0.28f; // (Shape: the hole's soft edge from edge-0.55 to edge)
		const float k    = a * Smooth(0.0f, 0.12f, open) * (1.0f - Smooth(0.55f, 0.95f, open));
		const ImVec2 uv  = dl->_Data->TexUvWhitePixel;
		constexpr int S  = 72;
		const float  rx = W * 0.5f / std::sqrt(0.8f), ry = H * 0.5f / std::sqrt(1.2f);
		const float  w  = 0.16f;
		dl->PrimReserve(S * 12, S * 3);
		const ImDrawIdx b = static_cast<ImDrawIdx>(dl->_VtxCurrentIdx);
		for (int i = 0; i < S; i++) {
			const float an = static_cast<float>(i) * 6.2831853f / S;
			const float wob = 1.0f + 0.03f * std::sin(an * 5.0f + tm * 1.3f) + 0.02f * std::sin(an * 9.0f - tm * 0.9f);
			for (int j = 0; j < 3; j++) {
				const float r = std::max(0.0f, (edge + (static_cast<float>(j) - 1.0f) * w) * wob);
				dl->PrimWriteVtx({sh.cx + std::cos(an) * rx * r, sh.cy + std::sin(an) * ry * r}, uv, C({255, 248, 228}, j == 1 ? k * 0.80f : 0.0f));
			}
		}
		const auto V = [&](int i, int j) { return static_cast<ImDrawIdx>(b + (i % S) * 3 + j); };
		for (int i = 0; i < S; i++)
			for (int j = 0; j < 2; j++) {
				dl->PrimWriteIdx(V(i, j)), dl->PrimWriteIdx(V(i + 1, j)), dl->PrimWriteIdx(V(i + 1, j + 1));
				dl->PrimWriteIdx(V(i, j)), dl->PrimWriteIdx(V(i + 1, j + 1)), dl->PrimWriteIdx(V(i, j + 1));
			}
	}
	// (brniebla4) fine dust in three depths (parallax: the nearer, larger, faster, softer), drifting with the curl flow
	for (int i = 0; i < 90; i++) {
		const int   d  = i % 3;
		const float sp = (0.006f + 0.010f * DsStyle::Hash(i * 5 + 3)) * (1.0f + d);
		const float x0 = W * DsStyle::Hash(i * 5 + 1), y0 = H * DsStyle::Hash(i * 5 + 2);
		const ImVec2 f = Curl(x0, y0, tm * 0.5f, H * 0.4f);
		const float x  = std::fmod(x0 + tm * sp * W * 0.4f + f.x * 30.0f * unit * (1 + d) + W * 4.0f, W);
		const float y  = std::fmod(y0 - tm * sp * H * 0.6f + f.y * 30.0f * unit * (1 + d) + H * 4.0f, H);
		const float k  = sh.At(x, y) * (0.35f + 0.25f * d) * DsStyle::Breath(tm, 0.8f + DsStyle::Hash(i * 5 + 4), static_cast<float>(i));
		const float r  = (0.6f + 0.6f * static_cast<float>(d)) * unit;
		if (d == 2) dl->AddCircleFilled({x, y}, r * 3.0f, C({255, 255, 255}, k * 0.12f), 8);
		dl->AddCircleFilled({x, y}, r, C({255, 255, 255}, k * 0.8f), 6);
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

// ---- (bossrush-niebla3) Blazing letters: readable on the white fog, and spectacular ----
// Saturated gold metal (pale gold at the top, deep amber at the foot) with a bright rim of light on the top edge, a
// thick dark outline, a deep diffuse shadow, a burning halo that breathes, a light running through the letters, a
// flash when they arrive; the embers leaving the letters are drawn apart (BlazeEmbers: not glyph quads).
struct Blaze {
	Rgb   light {255, 248, 214}, mid {255, 198, 64}, deep {178, 96, 18};
	float halo    = 1.0f; // the burning halo
	float outline = 1.0f; // the dark outline's thickness (x the size)
};
// The text (tracked, or wrapped when wrap > 0), every copy laid out the same.
inline void BlazeInk(ImDrawList* dl, ImFont* f, float ts, ImVec2 at, ImU32 col, const char* t, float tr, float wrap) {
	if (wrap > 0.0f) dl->AddText(f, ts, {std::round(at.x), std::round(at.y)}, col, t, nullptr, wrap);
	else DsStyle::TrackedText(dl, f, ts, at, col, t, tr);
}
// The letters. tw: the text's width (the light's run); since: seconds since shown (the flash at ~1 s; the light every
// 3.2 s after 1.2 s). Only glyph quads are added (Reveal / zoom may follow).
inline void BlazeText(ImDrawList* dl, ImFont* f, float ts, ImVec2 at, const char* t, float tr, float wrap, float tw, float a, float tm, float since,
                      const Blaze& st = Blaze {}) {
	if (a <= 0.002f) return;
	const float pulse = 0.75f + 0.25f * DsStyle::Breath(tm, 2.2f);
	const float lh    = ts; // (ImGui's wrapped lines advance by the size)
	// the deep diffuse shadow (low, wide), the burning halo (orange, two rings), the thick dark outline
	for (int d = 0; d < 16; d++) {
		const float an = static_cast<float>(d) * 0.3927f, r = ts * (d % 2 ? 0.045f : 0.028f);
		BlazeInk(dl, f, ts, {at.x + std::cos(an) * r, at.y + ts * 0.045f + std::sin(an) * r}, IM_COL32(0, 0, 0, static_cast<int>(30 * a)), t, tr, wrap);
	}
	if (st.halo > 0.0f)
		for (int d = 0; d < 12; d++) {
			const float an = static_cast<float>(d) * 0.5236f + 0.26f;
			BlazeInk(dl, f, ts, {at.x + std::cos(an) * ts * 0.10f, at.y + std::sin(an) * ts * 0.10f}, C({255, 96, 16}, a * 0.045f * st.halo * pulse), t, tr, wrap);
			BlazeInk(dl, f, ts, {at.x + std::cos(an) * ts * 0.055f, at.y + std::sin(an) * ts * 0.055f}, C({255, 160, 48}, a * 0.085f * st.halo * pulse), t, tr, wrap);
		}
	const float ol = std::max(2.0f, ts * 0.028f * st.outline);
	for (int d = 0; d < 16; d++) {
		const float an = static_cast<float>(d) * 0.3927f;
		BlazeInk(dl, f, ts, {at.x + std::cos(an) * ol, at.y + std::sin(an) * ol}, IM_COL32(14, 8, 2, static_cast<int>(235 * a)), t, tr, wrap);
	}
	BlazeInk(dl, f, ts, {at.x + ol * 0.6f, at.y + ol * 1.4f}, IM_COL32(0, 0, 0, static_cast<int>(230 * a)), t, tr, wrap);
	// the rim of light on the top edge
	BlazeInk(dl, f, ts, {at.x, at.y - std::max(1.0f, ts * 0.016f)}, C({255, 252, 232}, a), t, tr, wrap);
	// the metal: light -> mid -> deep down each line
	const int g0 = dl->VtxBuffer.Size;
	BlazeInk(dl, f, ts, at, IM_COL32(255, 255, 255, static_cast<int>(255 * std::clamp(a, 0.0f, 1.0f))), t, tr, wrap);
	for (int v = g0; v < dl->VtxBuffer.Size; v++) {
		ImDrawVert& q = dl->VtxBuffer[v];
		const float y = std::fmod(std::max(0.0f, q.pos.y - at.y), std::max(1.0f, lh)) / ts;
		const float u = Smooth(0.18f, 0.60f, y), w = Smooth(0.60f, 0.98f, y);
		const auto  ch = [&](int l, int m, int d) { return static_cast<ImU32>(std::clamp(static_cast<float>(l) + (m - l) * u + (d - m) * w, 0.0f, 255.0f)); };
		q.col = (q.col & IM_COL32_A_MASK) | (ch(st.light.r, st.mid.r, st.deep.r) << IM_COL32_R_SHIFT) | (ch(st.light.g, st.mid.g, st.deep.g) << IM_COL32_G_SHIFT) |
		        (ch(st.light.b, st.mid.b, st.deep.b) << IM_COL32_B_SHIFT);
	}
	// the breath, the running light, the flash
	BlazeInk(dl, f, ts, at, C({255, 236, 170}, a * 0.30f * (pulse - 0.75f) * 4.0f), t, tr, wrap);
	const float cyc = std::fmod(std::max(0.0f, since - 1.2f), 3.2f) / 1.4f;
	if (since > 1.2f && cyc < 1.0f) {
		const float sx = at.x - tw * 0.2f + cyc * tw * 1.4f, sw = std::max(1.0f, tw * 0.08f);
		const int   s0 = dl->VtxBuffer.Size;
		BlazeInk(dl, f, ts, at, IM_COL32(255, 253, 244, 255), t, tr, wrap);
		for (int v = s0; v < dl->VtxBuffer.Size; v++) {
			const float d = (dl->VtxBuffer[v].pos.x - sx) / sw;
			ImU32&      c = dl->VtxBuffer[v].col;
			c = (c & ~IM_COL32_A_MASK) | (static_cast<ImU32>(255.0f * std::clamp(a * std::exp(-d * d), 0.0f, 1.0f)) << IM_COL32_A_SHIFT);
		}
	}
	const float flash = std::exp(-std::max(0.0f, since - 1.0f) * 2.2f) * Smooth(0.6f, 1.0f, since);
	if (flash > 0.02f) {
		for (int d = 0; d < 8; d++) {
			const float an = static_cast<float>(d) * 0.785f;
			BlazeInk(dl, f, ts, {at.x + std::cos(an) * ts * 0.05f, at.y + std::sin(an) * ts * 0.05f}, C({255, 236, 180}, a * 0.16f * flash), t, tr, wrap);
		}
		BlazeInk(dl, f, ts, at, IM_COL32(255, 252, 240, static_cast<int>(235 * a * flash)), t, tr, wrap);
	}
}
// Embers and sparks leaving the letters (a rect: x0, y0, w, h), rising and flickering, a cycle each (no state).
inline void BlazeEmbers(ImDrawList* dl, float x0, float y0, float w, float h, float a, float tm, int n, float unit) {
	if (a <= 0.002f) return;
	for (int i = 0; i < n; i++) {
		const float per = 1.3f + 1.4f * DsStyle::Hash(i * 3 + 1);
		const float ph  = tm / per + DsStyle::Hash(i * 3 + 2);
		const float lt  = ph - std::floor(ph);
		const int   cy  = static_cast<int>(std::floor(ph));
		const float sx  = x0 + w * DsStyle::Hash(i * 7 + cy * 131);
		const float sy  = y0 + h * (0.30f + 0.60f * DsStyle::Hash(i * 5 + cy * 71));
		const float x   = sx + std::sin(tm * 2.1f + static_cast<float>(i)) * 9.0f * unit * lt + (DsStyle::Hash(i * 13 + cy) - 0.5f) * 40.0f * unit * lt;
		const float y   = sy - lt * h * (1.1f + 0.9f * DsStyle::Hash(i * 17));
		const float k   = a * std::sin(lt * 3.14159f) * (0.55f + 0.45f * std::sin(tm * (11.0f + 7.0f * DsStyle::Hash(i)) + static_cast<float>(i)));
		const float r   = (1.1f + 1.9f * DsStyle::Hash(i * 19)) * unit;
		dl->AddCircleFilled({x, y}, r * 5.5f, C({255, 110, 24}, k * 0.10f), 12);
		dl->AddCircleFilled({x, y}, r * 2.2f, C({255, 160, 56}, k * 0.45f), 10);
		dl->AddCircleFilled({x, y}, r, C({255, 244, 214}, k), 8);
	}
}
// A name / a line under the title, the same treatment smaller (its veil, a lighter halo, a few embers), centred at cx.
// wrap > 0: wrapped (no tracking), each line left-aligned in the centred block. Returns its height.
inline float Name(ImDrawList* dl, ImFont* f, float ts, float cx, float y, const std::string& text, float a, float tm, float since, float tracking,
                  float wrap, float unit) {
	if (text.empty() || a <= 0.002f) return 0.0f;
	const ImVec2 sz = wrap > 0.0f ? f->CalcTextSizeA(ts, FLT_MAX, wrap, text.c_str()) : ImVec2 {DsStyle::TrackedWidth(f, ts, text.c_str(), tracking), ts};
	const ImVec2 at {std::round(cx - sz.x * 0.5f), std::round(y)};
	Veil(dl, {cx, at.y + sz.y * 0.5f}, sz.x * 0.5f + ts * 2.2f, sz.y * 0.5f + ts * 1.1f, a * 0.85f);
	Blaze st;
	st.halo    = 0.6f;
	st.outline = 1.2f;
	st.light   = {255, 246, 222};
	st.mid     = {250, 214, 132};
	st.deep    = {196, 128, 46};
	BlazeText(dl, f, ts, at, text.c_str(), tracking, wrap, sz.x, a, tm, since, st);
	BlazeEmbers(dl, at.x, at.y, sz.x, sz.y, a * 0.8f, tm + 3.7f, 10, unit);
	return sz.y;
}

struct TitleOut {
	float y0, y1, w; // the title's top, bottom, width (for what goes under it)
};
// The large soulslike title, centred at cy, in blazing gold (BlazeText) over its dark amber veil; it comes in letter by
// letter (each rising and fading in) under a slow zoom 108 % -> 100 %, between two rules with rhombi that open from the
// centre, embers leaving it. `head`: small tracked caps above ("BOSS RUSH"). since: seconds since it appeared; latin: the
// face tracks and is Cinzel (else no tracking).
inline TitleOut Title(ImDrawList* dl, ImFont* tf, ImFont* hf, float W, float cy, float unit, float a, float tm, float since,
                      const std::string& text, const std::string& head, bool latin) {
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
	// the veil: dark amber-black, soft, wider than the words and the rules (and the small caps above)
	Veil(dl, {W * 0.5f, cy - 14 * unit}, tw * 0.5f + ts * 1.1f, ts * 1.05f + 100 * unit, a * in);
	const int v0 = dl->VtxBuffer.Size;
	BlazeText(dl, tf, ts, {x0, ty}, text.c_str(), tr, 0.0f, tw, a, tm, since);
	// letter by letter, each rising into place, under the slow zoom
	Reveal(dl, v0, x0, tw, std::clamp(since / 1.25f, 0.0f, 1.0f), 0.22f, ts * 0.16f);
	const float zoom = 1.0f + 0.08f * (1.0f - in);
	for (int v = v0; v < dl->VtxBuffer.Size; v++) {
		ImVec2& p = dl->VtxBuffer[v].pos;
		p.x       = W * 0.5f + (p.x - W * 0.5f) * zoom;
		p.y       = cy + (p.y - cy) * zoom;
	}
	// the embers leaving the letters (as they are revealed)
	BlazeEmbers(dl, x0, ty, tw * std::clamp(since / 1.25f, 0.0f, 1.0f), ts, a, tm, 46, unit * 1.3f);
	// the rules (opening from the centre, a burning glow under them), and the small caps above
	const float rw = std::max(tw * 0.55f, 300 * unit) * Ease(since / 1.4f);
	const float ra = a * (0.85f + 0.15f * pulse);
	const float r0 = std::round(ty - 26 * unit), r1 = std::round(ty + ts * 1.06f + 18 * unit);
	if (rw > 20 * unit) {
		for (const float ry: {r0, r1}) {
			dl->AddRectFilledMultiColor({W * 0.5f - rw, ry - 3 * unit}, {W * 0.5f, ry + 3 * unit}, C({255, 150, 40}, 0), C({255, 150, 40}, ra * 0.35f),
			                            C({255, 150, 40}, ra * 0.35f), C({255, 150, 40}, 0));
			dl->AddRectFilledMultiColor({W * 0.5f, ry - 3 * unit}, {W * 0.5f + rw, ry + 3 * unit}, C({255, 150, 40}, ra * 0.35f), C({255, 150, 40}, 0),
			                            C({255, 150, 40}, 0), C({255, 150, 40}, ra * 0.35f));
			DsStyle::DiamondRule(dl, W * 0.5f - rw, W * 0.5f + rw, ry, ra, unit * 1.3f);
		}
	}
	if (!head.empty() && hf != nullptr) {
		const float hs = std::round(26 * unit), htr = std::round(hs * 0.34f);
		const float hw = DsStyle::TrackedWidth(hf, hs, head.c_str(), htr);
		const float hx = std::round(W * 0.5f - hw * 0.5f), hy = std::round(r0 - hs - 18 * unit);
		const float ha = a * Smooth(0.2f, 0.9f, since);
		for (int d = 0; d < 8; d++) {
			const float an = static_cast<float>(d) * 0.785f;
			DsStyle::TrackedText(dl, hf, hs, {hx + std::cos(an) * 2.0f, hy + std::sin(an) * 2.0f}, IM_COL32(14, 8, 2, static_cast<int>(220 * ha)), head.c_str(), htr);
		}
		const int h0 = dl->VtxBuffer.Size;
		DsStyle::TrackedText(dl, hf, hs, {hx, hy}, IM_COL32(255, 255, 255, static_cast<int>(255 * std::clamp(ha, 0.0f, 1.0f))), head.c_str(), htr);
		ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, h0, dl->VtxBuffer.Size, {hx, hy + hs * 0.2f}, {hx, hy + hs}, C({255, 240, 196}, 1), C({236, 170, 60}, 1));
	}
	return {ty, r1, tw};
}

} // namespace DsNiebla
