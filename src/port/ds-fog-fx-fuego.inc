// (lanzador-fx2) The four fires of the launcher's illustration, made ready once for the procedural flames of
// ds-fog-fx.inc. Plain C++ (no Windows, no Direct3D): tools/lanzador-fx/fuego.cpp builds this very file on Linux and
// tools/lanzador-fx/prueba.py renders the shaders with what the launcher would make.
//
// The picture's flames are painted: animating them (resampling them through a noise) only makes them wobble. So they
// are taken out of FogFx's own copy of the art, once, and the shader draws real flames in their place:
//  - where a flame of the picture is (bright, warm, inside the fire's own ellipse; grown 2 px and feathered), its
//    pixels are replaced by the wall behind it, filled from the pixels around (normalized blurs from wide to narrow,
//    the dark railings in front left out so they do not smear into the wall) and warmed a little (the wall right
//    behind a fire is the brightest);
//  - what stands in front of the fire (the railing, its posts, the top of the wall: dark, at or below the flames'
//    base) is kept in a mask: the new flames are drawn behind it, never over it;
//  - both masks go in a small atlas (one 128 x 128 tile per fire, its box in the art), the only texture this adds.
// About 10 ms, when the illustration becomes a texture. Nothing outside the four boxes is changed.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace FogFxFire {

// The flames of fondo-launcher.jpg: the middle of their base in the art (0..1), their height and width (art heights),
// read off the picture (1365 x 768: fire 0 at the left edge on the top of the wall, 1 on the balcony below it, 2 in
// the middle of the castle, 3 on the right). The shader's flames are a little taller than the painted ones.
struct Fire {
	float x, y, h, w;
	float slope; // of what they stand on (down to the right: positive)
	float wide;  // the new flames' width against the painted one's
};
constexpr Fire kFires[4] = {{0.0147f, 0.5221f, 0.060f, 0.042f, 0.35f, 1.20f}, {0.0780f, 0.6075f, 0.040f, 0.024f, 0.32f, 0.98f}, {0.4396f, 0.6778f, 0.034f, 0.023f, 0.10f, 1.34f}, {0.9692f, 0.7060f, 0.030f, 0.023f, -0.10f, 1.55f}};
constexpr int  kTile     = 128; // the atlas: 4 tiles of kTile x kTile (RGBA8: R in front of the fire, G where the painting was changed, B how much painted flame there was)

struct Box {
	float x0 = 0, y0 = 0, w = 0, h = 0; // in the art, 0..1
};
struct Result {
	std::vector<unsigned char> atlas; // (4 kTile) x kTile, RGBA
	Box                        box[4];
	int                        changed = 0; // px of the art replaced
};

// The box of fire i, in px of a w x h picture: the flames, the heat above them and a margin (the shader fades its
// work out towards the border, so the copy and the picture SDL draws meet without a seam).
inline void BoxPx(const Fire& f, int w, int h, int* x0, int* y0, int* x1, int* y1) {
	const float bx = f.x * static_cast<float>(w), by = f.y * static_cast<float>(h);
	const float H = f.h * static_cast<float>(h), Wd = f.w * static_cast<float>(h);
	const float half = std::max(1.8f * Wd, 1.15f * H);
	*x0 = std::clamp(static_cast<int>(std::floor(bx - half)), 0, w - 1);
	*x1 = std::clamp(static_cast<int>(std::ceil(bx + half)), *x0 + 1, w);
	*y0 = std::clamp(static_cast<int>(std::floor(by - 3.0f * H)), 0, h - 1);
	*y1 = std::clamp(static_cast<int>(std::ceil(by + 0.55f * H)), *y0 + 1, h);
}

inline float Smooth(float a, float b, float x) {
	const float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

// Separable box blur of radius r over a bw x bh grid (the border repeated).
inline void Blur(std::vector<float>& a, int bw, int bh, int r) {
	if (r <= 0) return;
	std::vector<float> tmp(a.size());
	const float        inv = 1.0f / static_cast<float>(2 * r + 1);
	for (int y = 0; y < bh; y++) {
		const float* s   = &a[static_cast<size_t>(y) * bw];
		float*       d   = &tmp[static_cast<size_t>(y) * bw];
		float        sum = 0.0f;
		for (int i = -r; i <= r; i++) sum += s[std::clamp(i, 0, bw - 1)];
		for (int x = 0; x < bw; x++) {
			d[x] = sum * inv;
			sum += s[std::min(x + r + 1, bw - 1)] - s[std::max(x - r, 0)];
		}
	}
	for (int x = 0; x < bw; x++) {
		float sum = 0.0f;
		for (int i = -r; i <= r; i++) sum += tmp[static_cast<size_t>(std::clamp(i, 0, bh - 1)) * bw + x];
		for (int y = 0; y < bh; y++) {
			a[static_cast<size_t>(y) * bw + x] = sum * inv;
			sum += tmp[static_cast<size_t>(std::min(y + r + 1, bh - 1)) * bw + x] - tmp[static_cast<size_t>(std::max(y - r, 0)) * bw + x];
		}
	}
}
inline void Blur2(std::vector<float>& a, int bw, int bh, int r) { // (twice: close to a Gaussian)
	Blur(a, bw, bh, r);
	Blur(a, bw, bh, r);
}

// rgba: FogFx's own copy of the art (its RGB is changed in the four boxes; the alpha, the sky's mask, is not).
inline bool Prepare(unsigned char* rgba, int w, int h, Result* out) {
	out->atlas.assign(static_cast<size_t>(4 * kTile) * kTile * 4, 0);
	out->changed = 0;
	if (rgba == nullptr || w < 64 || h < 64) return false;
	for (int i = 0; i < 4; i++) {
		const Fire& f = kFires[i];
		int         x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		BoxPx(f, w, h, &x0, &y0, &x1, &y1);
		const int bw = x1 - x0, bh = y1 - y0;
		out->box[i]  = {static_cast<float>(x0) / static_cast<float>(w), static_cast<float>(y0) / static_cast<float>(h), static_cast<float>(bw) / static_cast<float>(w),
		                static_cast<float>(bh) / static_cast<float>(h)};
		const size_t        n = static_cast<size_t>(bw) * bh;
		std::vector<float>  r(n), g(n), b(n), lum(n), flame(n), front(n);
		const float         bx = f.x * static_cast<float>(w), by = f.y * static_cast<float>(h);
		const float         H = f.h * static_cast<float>(h), Wd = f.w * static_cast<float>(h);
		for (int y = 0; y < bh; y++)
			for (int x = 0; x < bw; x++) {
				const size_t         k = static_cast<size_t>(y) * bw + x;
				const unsigned char* p = rgba + (static_cast<size_t>(y0 + y) * w + (x0 + x)) * 4;
				r[k]                   = p[0] / 255.0f;
				g[k]                   = p[1] / 255.0f;
				b[k]                   = p[2] / 255.0f;
				lum[k]                 = 0.299f * r[k] + 0.587f * g[k] + 0.114f * b[k];
				// The painted flame: bright and warm, inside the fire's ellipse (the lit wall around it stays).
				const float px = static_cast<float>(x0 + x) + 0.5f, py = static_cast<float>(y0 + y) + 0.5f;
				const float ex = (px - bx) / (0.95f * Wd), ey = (py - (by - 0.45f * H)) / (0.78f * H);
				const float ell = 1.0f - Smooth(0.75f, 1.15f, std::sqrt(ex * ex + ey * ey));
				// (white-hot counts too: the core of a painted flame is barely warm)
				const float warm = std::max(std::clamp((r[k] - b[k]) * 2.6f - 0.15f, 0.0f, 1.0f), Smooth(0.72f, 0.90f, lum[k]));
				flame[k]         = Smooth(0.36f, 0.62f, lum[k]) * warm * ell;
			}
		// In front of the fire: near and below the flames' base, what is clearly darker than the brightest flame
		// within 4 px (the railing, its posts: a silhouette against the fire) or simply dark; below the base,
		// anything that is not flame.
		std::vector<float> lmax(n, 0.0f);
		for (int y = 0; y < bh; y++)
			for (int x = 0; x < bw; x++) {
				float v = 0.0f;
				for (int dy = -4; dy <= 4; dy++)
					for (int dx = -4; dx <= 4; dx++) {
						const int xx = x + dx, yy = y + dy;
						if (xx < 0 || yy < 0 || xx >= bw || yy >= bh || dx * dx + dy * dy > 17) continue;
						v = std::max(v, lum[static_cast<size_t>(yy) * bw + xx]);
					}
				lmax[static_cast<size_t>(y) * bw + x] = v;
			}
		for (int y = 0; y < bh; y++)
			for (int x = 0; x < bw; x++) {
				const size_t k    = static_cast<size_t>(y) * bw + x;
				const float  py   = static_cast<float>(y0 + y) + 0.5f;
				const float  up   = (by + f.slope * (static_cast<float>(x0 + x) + 0.5f - bx) - py) / H; // flame heights above the base
				const float  rel  = lum[k] / std::max(lmax[k], 0.05f);
				const float  sil  = (1.0f - Smooth(0.42f, 0.68f, rel)) * Smooth(0.45f, 0.80f, lmax[k]);
				const float  dark = (1.0f - Smooth(0.20f, 0.34f, lum[k])) * (1.0f - Smooth(0.30f, 0.60f, flame[k]));
				const float  band = 1.0f - Smooth(0.30f, 0.50f, up);
				const float  below = (1.0f - Smooth(-0.12f, -0.03f, up)) * (1.0f - Smooth(0.30f, 0.60f, flame[k]));
				front[k]           = std::max(std::max(sil, dark) * band, below);
			}
		// The flame grown by 2 px (and more where it is strong), then feathered.
		std::vector<float> m(n, 0.0f);
		for (int y = 0; y < bh; y++)
			for (int x = 0; x < bw; x++) {
				float v = 0.0f;
				for (int dy = -2; dy <= 2; dy++)
					for (int dx = -2; dx <= 2; dx++) {
						const int xx = x + dx, yy = y + dy;
						if (xx < 0 || yy < 0 || xx >= bw || yy >= bh || dx * dx + dy * dy > 5) continue;
						v = std::max(v, flame[static_cast<size_t>(yy) * bw + xx]);
					}
				m[static_cast<size_t>(y) * bw + x] = std::clamp(v * 1.6f, 0.0f, 1.0f);
			}
		Blur(m, bw, bh, 1);
		// The wall behind: a normalized fill from the pixels around (not flame, not in front), wide to narrow.
		std::vector<float> wt(n), pr(n), pg(n), pb(n);
		for (size_t k = 0; k < n; k++) {
			const float glow = Smooth(0.45f, 0.70f, lum[k]) * std::clamp((r[k] - b[k]) * 2.6f, 0.0f, 1.0f); // (a flame's bright halo: not wall)
			wt[k]            = (1.0f - std::min(1.0f, m[k] * 4.0f)) * (1.0f - front[k]) * (1.0f - 0.9f * glow) + 0.0001f;
			pr[k] = r[k] * wt[k];
			pg[k] = g[k] * wt[k];
			pb[k] = b[k] * wt[k];
		}
		std::vector<float> fr(n, 0.0f), fg(n, 0.0f), fb(n, 0.0f);
		bool               first = true;
		for (int rad: {12, 6, 3, 1}) {
			std::vector<float> W2 = wt, R2 = pr, G2 = pg, B2 = pb;
			Blur2(W2, bw, bh, rad);
			Blur2(R2, bw, bh, rad);
			Blur2(G2, bw, bh, rad);
			Blur2(B2, bw, bh, rad);
			for (size_t k = 0; k < n; k++) {
				const float iw = 1.0f / std::max(W2[k], 1e-5f);
				const float a  = first ? 1.0f : std::clamp(W2[k] * 3.0f - 0.3f, 0.0f, 1.0f);
				fr[k]          = fr[k] + (R2[k] * iw - fr[k]) * a;
				fg[k]          = fg[k] + (G2[k] * iw - fg[k]) * a;
				fb[k]          = fb[k] + (B2[k] * iw - fb[k]) * a;
			}
			first = false;
		}
		// The fill is smooth: the masonry's fine detail comes from the wall above (one and a bit flame heights up, out of
		// the fire), as a relative change of brightness.
		const int  dy      = static_cast<int>(std::lround(1.15f * H));
		const auto lum_at  = [&](int x, int y) {
            const unsigned char* p = rgba + (static_cast<size_t>(std::clamp(y, 0, h - 1)) * w + std::clamp(x, 0, w - 1)) * 4;
            return 0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2];
		};
		std::vector<float> paint(n, 0.0f); // how much flame the painting has here (the shader's flames start from it)
		for (int y = 0; y < bh; y++)
			for (int x = 0; x < bw; x++) {
				const size_t k = static_cast<size_t>(y) * bw + x;
				const float  a = m[k] * (1.0f - front[k]);
				if (a <= 0.002f) continue;
				const float lf = 0.299f * fr[k] + 0.587f * fg[k] + 0.114f * fb[k];
				paint[k]       = a * std::clamp((lum[k] - lf) / std::max(0.95f - lf, 0.1f), 0.0f, 1.0f);
				const int sx = x0 + x, sy = y0 + y - dy;
				float     mean = 0.0f;
				for (int j = -3; j <= 3; j++)
					for (int i2 = -3; i2 <= 3; i2++) mean += lum_at(sx + i2, sy + j);
				mean /= 49.0f;
				const float detail = std::clamp((lum_at(sx, sy) - mean) / std::max(mean, 8.0f), -0.45f, 0.45f);
				// (the wall right behind the fire: warmed and a little brighter towards the flames' core)
				const float  core = (1.0f + 0.22f * a) * (1.0f + 0.9f * detail);
				unsigned char* p  = rgba + (static_cast<size_t>(y0 + y) * w + (x0 + x)) * 4;
				const float    nr = std::min(1.0f, fr[k] * core * 1.04f), ng = std::min(1.0f, fg[k] * core * 0.97f), nb = std::min(1.0f, fb[k] * core * 0.88f);
				p[0]               = static_cast<unsigned char>(std::lround((r[k] + (nr - r[k]) * a) * 255.0f));
				p[1]               = static_cast<unsigned char>(std::lround((g[k] + (ng - g[k]) * a) * 255.0f));
				p[2]               = static_cast<unsigned char>(std::lround((b[k] + (nb - b[k]) * a) * 255.0f));
				out->changed++;
			}
		// The tile: the box resampled (bilinear) to kTile x kTile.
		for (int ty = 0; ty < kTile; ty++)
			for (int tx = 0; tx < kTile; tx++) {
				const float sx = (static_cast<float>(tx) + 0.5f) / kTile * bw - 0.5f, sy = (static_cast<float>(ty) + 0.5f) / kTile * bh - 0.5f;
				const int   ix = std::clamp(static_cast<int>(std::floor(sx)), 0, bw - 1), iy = std::clamp(static_cast<int>(std::floor(sy)), 0, bh - 1);
				const int   jx = std::min(ix + 1, bw - 1), jy = std::min(iy + 1, bh - 1);
				const float fx = std::clamp(sx - static_cast<float>(ix), 0.0f, 1.0f), fy = std::clamp(sy - static_cast<float>(iy), 0.0f, 1.0f);
				const auto  bil = [&](const std::vector<float>& v) {
                    const float a = v[static_cast<size_t>(iy) * bw + ix] + (v[static_cast<size_t>(iy) * bw + jx] - v[static_cast<size_t>(iy) * bw + ix]) * fx;
                    const float c = v[static_cast<size_t>(jy) * bw + ix] + (v[static_cast<size_t>(jy) * bw + jx] - v[static_cast<size_t>(jy) * bw + ix]) * fx;
                    return a + (c - a) * fy;
				};
				unsigned char* q = &out->atlas[(static_cast<size_t>(ty) * (4 * kTile) + static_cast<size_t>(i * kTile + tx)) * 4];
				q[0]             = static_cast<unsigned char>(std::lround(std::clamp(bil(front), 0.0f, 1.0f) * 255.0f));
				q[1]             = static_cast<unsigned char>(std::lround(std::clamp(bil(m), 0.0f, 1.0f) * 255.0f));
				q[2]             = static_cast<unsigned char>(std::lround(std::clamp(bil(paint), 0.0f, 1.0f) * 255.0f));
				q[3]             = 255;
			}
	}
	return true;
}

} // namespace FogFxFire
