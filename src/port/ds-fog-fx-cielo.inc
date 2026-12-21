// (lanzador-fx, nubes) The sky of the launcher's illustration, found in the picture itself: where the clouds may drift.
// Included by ds-fog-fx.inc; plain C++ (no Windows, no Direct3D), so tools/lanzador-fx/cielo.cpp builds this very file
// on Linux and tools/lanzador-fx/prueba.py tests the shaders with the mask the launcher would make.
//
// How the sky is told from the stone and the steel:
//  - the clouds are soft: little fine detail for their brightness (the mean |Laplacian| of the luminance over a 13 px
//    window, divided by the mean luminance). Masonry, armour, the logo's letters: three to ten times more;
//  - blue-grey or bright, and in the upper part of the picture;
//  - small specks of "not sky" inside it (a hard rim of a cloud) are filled;
//  - only what is joined to the top of the picture, through passages wider than 10 px (the hazy sky low between the
//    buildings and the ground fog are left alone);
//  - the mask grows from 0 at 5 px inside the sky's border to 1 at 26 px (px of a 1365 px wide picture). The shader
//    moves its samples by at most kSkyReach x mask px, which is always less than the distance to the border minus
//    2 px: a moved sample never reads a tower, a spire, the helmet, the shield or the spear. The silhouettes cannot
//    wobble or leave a halo by construction (prueba.py --cielo checks it pixel by pixel).
// Once, when the illustration becomes a texture: about 20 ms; the mask travels in the alpha of FogFx's own copy of
// the art (no texture more, no fetch more: it arrives with the colour).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace FogFxSky {

constexpr float kSkyReach = 16.0f; // px (of a 1365 px wide picture) the shader may move a sample where the mask is 1

struct Result {
	std::vector<unsigned char> mask;  // w x h, 0..255
	std::vector<unsigned char> sky;   // work size: 1 where the picture was taken for sky (tests)
	int                        ww = 0, wh = 0; // the work size
	double                     cover = 0.0;    // the mean of the mask, 0..1
};

// Mean over a (2r+1)^2 window, the border repeated.
inline void Box(std::vector<float>& a, int w, int h, int r, std::vector<float>& tmp) {
	if (r <= 0) return;
	tmp.resize(a.size());
	const float inv = 1.0f / static_cast<float>(2 * r + 1);
	for (int y = 0; y < h; y++) {
		const float* s = &a[static_cast<size_t>(y) * w];
		float*       d = &tmp[static_cast<size_t>(y) * w];
		float        sum = 0.0f;
		for (int i = -r; i <= r; i++) sum += s[std::clamp(i, 0, w - 1)];
		for (int x = 0; x < w; x++) {
			d[x] = sum * inv;
			sum += s[std::min(x + r + 1, w - 1)] - s[std::max(x - r, 0)];
		}
	}
	std::vector<float> col(static_cast<size_t>(w));
	for (int x = 0; x < w; x++) col[x] = 0.0f;
	for (int i = -r; i <= r; i++) {
		const float* s = &tmp[static_cast<size_t>(std::clamp(i, 0, h - 1)) * w];
		for (int x = 0; x < w; x++) col[x] += s[x];
	}
	for (int y = 0; y < h; y++) {
		float*       d  = &a[static_cast<size_t>(y) * w];
		const float* in = &tmp[static_cast<size_t>(std::min(y + r + 1, h - 1)) * w];
		const float* ou = &tmp[static_cast<size_t>(std::max(y - r, 0)) * w];
		for (int x = 0; x < w; x++) {
			d[x] = col[x] * inv;
			col[x] += in[x] - ou[x];
		}
	}
}

// False: no believable sky in this picture (the clouds stay still). rgba: w x h x 4.
inline bool Mask(const unsigned char* rgba, int w, int h, Result* out) {
	out->mask.clear();
	out->sky.clear();
	out->cover = 0.0;
	if (rgba == nullptr || w < 256 || h < 128) return false;
	// The work size: about 1365 px wide (a larger picture is averaged down by a whole factor).
	const int f  = std::max(1, (w + 682) / 1365);
	const int ww = w / f, wh = h / f;
	out->ww = ww;
	out->wh = wh;
	const size_t n     = static_cast<size_t>(ww) * wh;
	const int    y_end = static_cast<int>(0.62f * static_cast<float>(wh)); // nothing below this is sky
	const float  s = static_cast<float>(ww) / 1365.0f; // every length below is in px of a 1365 px wide picture
	const int          r6 = std::max(1, static_cast<int>(std::lround(6.0f * s))), r3 = std::max(1, static_cast<int>(std::lround(3.0f * s)));
	const int          fh = std::min(wh, y_end + r6 + 2); // (the rows the windows of the sky's rows reach)
	const size_t       fn = static_cast<size_t>(ww) * fh;
	std::vector<float> lum(fn), br(fn), lap(fn), tmp;
	const float        k = 1.0f / (255.0f * static_cast<float>(f * f));
	for (int y = 0; y < fh; y++) {
		for (int x = 0; x < ww; x++) {
			unsigned r = 0, g = 0, b = 0;
			for (int j = 0; j < f; j++) {
				const unsigned char* p = rgba + (static_cast<size_t>(y * f + j) * w + static_cast<size_t>(x) * f) * 4;
				for (int i = 0; i < f; i++, p += 4) {
					r += p[0];
					g += p[1];
					b += p[2];
				}
			}
			const size_t i = static_cast<size_t>(y) * ww + x;
			lum[i]         = (0.299f * static_cast<float>(r) + 0.587f * static_cast<float>(g) + 0.114f * static_cast<float>(b)) * k;
			br[i]          = (static_cast<float>(b) - static_cast<float>(r)) * k;
		}
	}
	for (int y = 0; y < fh; y++) {
		const int ya = std::max(y - 1, 0), yb = std::min(y + 1, fh - 1);
		for (int x = 0; x < ww; x++) {
			const int    xa = std::max(x - 1, 0), xb = std::min(x + 1, ww - 1);
			const size_t i  = static_cast<size_t>(y) * ww + x;
			lap[i] = std::fabs(4.0f * lum[i] - lum[static_cast<size_t>(y) * ww + xa] - lum[static_cast<size_t>(y) * ww + xb] - lum[static_cast<size_t>(ya) * ww + x] -
			                   lum[static_cast<size_t>(yb) * ww + x]);
		}
	}
	Box(lap, ww, fh, r6, tmp);
	Box(lum, ww, fh, r6, tmp);
	Box(br, ww, fh, r3, tmp);
	std::vector<unsigned char>& sky = out->sky;
	sky.assign(n, 0);
	for (int y = 0; y < y_end; y++) {
		for (int x = 0; x < ww; x++) {
			const size_t i = static_cast<size_t>(y) * ww + x;
			sky[i] = lap[i] < 0.11f * (lum[i] + 0.05f) && (br[i] > 0.01f || lum[i] > 0.45f) && br[i] > -0.02f ? 1 : 0;
		}
	}
	// The specks of "not sky" inside the sky (fewer px than a 39 px square): sky.
	std::vector<int>           stack;
	std::vector<unsigned char> seen(n, 0);
	std::vector<int>           part;
	const size_t               speck = static_cast<size_t>(1500.0f * s * s);
	bool                       low   = false; // the part flooded last reaches the lower limit (it goes on below it)
	const auto                 flood = [&](int start, const auto& inside, std::vector<int>* cells, size_t limit) {
        // (4 neighbours, the rows above y_end only; cells: every px of the part, until it has more than `limit`)
        stack.clear();
        stack.push_back(start);
        seen[static_cast<size_t>(start)] = 1;
        size_t count = 0;
        low          = false;
        while (!stack.empty()) {
            const int i = stack.back();
            stack.pop_back();
            count++;
            if (cells != nullptr && count <= limit) cells->push_back(i);
            const int x = i % ww, y = i / ww;
            const int nb[4] = {x > 0 ? i - 1 : -1, x + 1 < ww ? i + 1 : -1, y > 0 ? i - ww : -1, y + 1 < y_end ? i + ww : -1};
            if (y + 1 >= y_end) low = true;
            for (int j: nb) {
                if (j >= 0 && seen[static_cast<size_t>(j)] == 0 && inside(j)) {
                    seen[static_cast<size_t>(j)] = 1;
                    stack.push_back(j);
                }
            }
        }
        return count;
	};
	for (int y = 0; y < y_end; y++) {
		for (int x = 0; x < ww; x++) {
			const int i = y * ww + x;
			if (sky[static_cast<size_t>(i)] != 0 || seen[static_cast<size_t>(i)] != 0) continue;
			part.clear();
			const size_t count = flood(i, [&](int j) { return sky[static_cast<size_t>(j)] == 0; }, &part, speck);
			if (count < speck && !low) {
				for (int j: part) sky[static_cast<size_t>(j)] = 1;
			}
		}
	}
	// The distance to what is not sky (and to the picture's border), chamfer 3-4: three units per px.
	std::vector<int> dist(n);
	const int        unset_d = 1 << 28;
	for (size_t i = 0; i < n; i++) dist[i] = sky[i] != 0 ? unset_d : 0;
	const auto at = [&](int x, int y) { return x < 0 || y < 0 || x >= ww || y >= y_end ? 0 : dist[static_cast<size_t>(y) * ww + x]; };
	for (int y = 0; y < y_end; y++) {
		for (int x = 0; x < ww; x++) {
			int& d = dist[static_cast<size_t>(y) * ww + x];
			if (d == 0) continue;
			d = std::min({d, at(x - 1, y) + 3, at(x, y - 1) + 3, at(x - 1, y - 1) + 4, at(x + 1, y - 1) + 4});
		}
	}
	for (int y = y_end - 1; y >= 0; y--) {
		for (int x = ww - 1; x >= 0; x--) {
			int& d = dist[static_cast<size_t>(y) * ww + x];
			if (d == 0) continue;
			d = std::min({d, at(x + 1, y) + 3, at(x, y + 1) + 3, at(x + 1, y + 1) + 4, at(x - 1, y + 1) + 4});
		}
	}
	// What is joined to the top of the picture through the sky's inside (more than 5 px from its border).
	const float d0 = 5.0f * s * 3.0f, d1 = 26.0f * s * 3.0f;
	std::fill(seen.begin(), seen.end(), static_cast<unsigned char>(0));
	const int  y_seed = std::min(y_end, static_cast<int>(0.12f * static_cast<float>(wh)));
	const auto core   = [&](int j) { return static_cast<float>(dist[static_cast<size_t>(j)]) > d0; };
	for (int y = 0; y < y_seed; y++) {
		for (int x = 0; x < ww; x++) {
			const int i = y * ww + x;
			if (seen[static_cast<size_t>(i)] == 0 && core(i)) flood(i, core, nullptr, 0);
		}
	}
	std::vector<unsigned char> work(n, 0);
	double                     sum = 0.0;
	for (int y = 0; y < y_end; y++) {
		const float v  = (static_cast<float>(y) + 0.5f) / static_cast<float>(wh);
		const float tv = std::clamp((0.62f - v) / 0.12f, 0.0f, 1.0f); // (fades out towards the lower limit)
		for (int x = 0; x < ww; x++) {
			const size_t i = static_cast<size_t>(y) * ww + x;
			if (seen[i] == 0) continue;
			const float t = std::clamp((static_cast<float>(dist[i]) - d0) / (d1 - d0), 0.0f, 1.0f);
			const float m = t * t * (3.0f - 2.0f * t) * tv * tv * (3.0f - 2.0f * tv);
			work[i]      = static_cast<unsigned char>(m * 255.0f); // (rounded down: never more than the bound allows)
			sum += m;
		}
	}
	out->cover = sum / static_cast<double>(n);
	if (out->cover < 0.01 || out->cover > 0.45) return false; // (no sky to speak of, or the classifier took half the picture)
	// To the picture's size.
	out->mask.assign(static_cast<size_t>(w) * h, 0);
	if (f == 1) {
		for (int y = 0; y < wh; y++) std::copy_n(&work[static_cast<size_t>(y) * ww], ww, &out->mask[static_cast<size_t>(y) * w]);
		return true;
	}
	for (int y = 0; y < h; y++) {
		const float fy = std::clamp((static_cast<float>(y) + 0.5f) / static_cast<float>(f) - 0.5f, 0.0f, static_cast<float>(wh - 1));
		const int   y0 = static_cast<int>(fy), y1 = std::min(y0 + 1, wh - 1);
		const float ty = fy - static_cast<float>(y0);
		for (int x = 0; x < w; x++) {
			const float fx = std::clamp((static_cast<float>(x) + 0.5f) / static_cast<float>(f) - 0.5f, 0.0f, static_cast<float>(ww - 1));
			const int   x0 = static_cast<int>(fx), x1 = std::min(x0 + 1, ww - 1);
			const float tx = fx - static_cast<float>(x0);
			const float a  = static_cast<float>(work[static_cast<size_t>(y0) * ww + x0]) * (1.0f - tx) + static_cast<float>(work[static_cast<size_t>(y0) * ww + x1]) * tx;
			const float b  = static_cast<float>(work[static_cast<size_t>(y1) * ww + x0]) * (1.0f - tx) + static_cast<float>(work[static_cast<size_t>(y1) * ww + x1]) * tx;
			out->mask[static_cast<size_t>(y) * w + x] = static_cast<unsigned char>(a * (1.0f - ty) + b * ty);
		}
	}
	return true;
}

} // namespace FogFxSky
