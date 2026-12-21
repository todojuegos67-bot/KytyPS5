// (lanzador-fx3) The sky of the launcher's illustration as a layer BEHIND the scene. Included by ds-fog-fx.inc; plain
// C++ (no Windows, no Direct3D), so tools/lanzador-fx/cielo.cpp builds this very file on Linux and prueba.py renders the
// shaders with what the launcher would make.
//
// Before, the painted clouds were only pushed back and forth (16 px at most, or a tower would have been dragged along):
// it read as a still picture. Now, once, when the illustration becomes a texture:
//  - the matte (ds-fog-fx-cielo-datos.inc, made off-line from the picture: closed-form matting) says how much of each
//    pixel is sky: the walls, the tower, every pinnacle, the giant and its spike, the spear, the shield stay in front,
//    with their painted soft edges;
//  - FogFx's own copy of the art keeps only what is in front: C - m B, B being the painted sky around that edge
//    (filled in under the silhouettes). So the picture over ANY sky is front + m x sky: no halo of the old one, and the
//    clouds can travel as far as they like behind the silhouettes. The alpha of the copy is m;
//  - the clouds the shader moves come from a seamless tile quilted from the painted ones (R: the clouds, G: the same,
//    blurred: how thick the bank around is).
// Only for that picture (its size and 144 samples of it are compared): with another one the sky stays still.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

#include "port/ds-fog-fx-cielo-datos.inc"

namespace FogFxSky {

struct Result {
	std::vector<unsigned char> tile;        // kTileW x kTileH, RGBA
	double                     cover = 0.0; // the mean of the matte, 0..1
	int                        off   = 0;   // the worst difference with the picture's signature
};

// Mean over a (2r+1)^2 window; wrap: the image repeats, else its border does.
inline void Box(std::vector<float>& a, int w, int h, int r, bool wrap, std::vector<float>& tmp) {
	if (r <= 0) return;
	tmp.resize(a.size());
	const auto  at  = [wrap](int i, int n) { return wrap ? (i % n + n) % n : std::clamp(i, 0, n - 1); };
	const float inv = 1.0f / static_cast<float>(2 * r + 1);
	for (int y = 0; y < h; y++) {
		const float* s   = &a[static_cast<size_t>(y) * w];
		float*       d   = &tmp[static_cast<size_t>(y) * w];
		float        sum = 0.0f;
		for (int i = -r; i <= r; i++) sum += s[at(i, w)];
		for (int x = 0; x < w; x++) {
			d[x] = sum * inv;
			sum += s[at(x + r + 1, w)] - s[at(x - r, w)];
		}
	}
	std::vector<float> col(static_cast<size_t>(w), 0.0f);
	for (int i = -r; i <= r; i++) {
		const float* s = &tmp[static_cast<size_t>(at(i, h)) * w];
		for (int x = 0; x < w; x++) col[x] += s[x];
	}
	for (int y = 0; y < h; y++) {
		float*       d  = &a[static_cast<size_t>(y) * w];
		const float* in = &tmp[static_cast<size_t>(at(y + r + 1, h)) * w];
		const float* ou = &tmp[static_cast<size_t>(at(y - r, h)) * w];
		for (int x = 0; x < w; x++) {
			d[x] = col[x] * inv;
			col[x] += in[x] - ou[x];
		}
	}
}

// Is this the picture the data was made from? (a re-saved or slightly graded copy still is)
inline bool Same(const unsigned char* rgba, int w, int h, int* off) {
	*off = 255;
	if (rgba == nullptr || w != FogFxSkyData::kArtW || h != FogFxSkyData::kArtH) return false;
	int worst = 0;
	for (int j = 0; j < 9; j++)
		for (int i = 0; i < 16; i++) {
			const int cx = static_cast<int>((static_cast<double>(i) + 0.5) * w / 16.0), cy = static_cast<int>((static_cast<double>(j) + 0.5) * h / 9.0);
			unsigned  s = 0;
			for (int y = cy - 8; y < cy + 8; y++)
				for (int x = cx - 8; x < cx + 8; x++) {
					const unsigned char* p = rgba + (static_cast<size_t>(y) * w + x) * 4;
					s += p[0] + p[1] + p[2];
				}
			worst = std::max(worst, std::abs(static_cast<int>(s / 768) - static_cast<int>(FogFxSkyData::kSign[j * 16 + i])));
		}
	*off = worst;
	return worst <= 6;
}

// art: the picture, w x h RGBA; copy: FogFx's own copy of it (RGB: what is in front of the sky, pre-multiplied; alpha: the
// sky). matte (kArtW x kArtH) and tile (kTileW x kTileH): the decoded data, one byte per px. False: nothing is changed.
inline bool Prepare(const unsigned char* art, unsigned char* copy, int w, int h, const unsigned char* matte, const unsigned char* tile, Result* out) {
	if (matte == nullptr || tile == nullptr || !Same(art, w, h, &out->off)) return false;
	const size_t n = static_cast<size_t>(w) * h;
	// The rows with sky in them, and 40 more (the fill's widest window needs no more).
	int    y1  = 0;
	double sum = 0.0;
	for (size_t i = 0; i < n; i++)
		if (matte[i] != 0) {
			y1 = static_cast<int>(i / static_cast<size_t>(w));
			sum += matte[i];
		}
	out->cover = sum / (255.0 * static_cast<double>(n));
	const int    H  = std::min(h, y1 + 40);
	const size_t hn = static_cast<size_t>(w) * H;
	// The painted sky under and beside the edges: a normalized fill from what is certainly sky, wide to narrow.
	std::vector<float> wt(hn), pr(hn), pg(hn), pb(hn), fr(hn), fg(hn), fb(hn), tmp;
	for (size_t i = 0; i < hn; i++) {
		const float k = matte[i] >= 253 ? 1.0f : 0.0f;
		wt[i]         = k;
		pr[i]         = k * art[i * 4];
		pg[i]         = k * art[i * 4 + 1];
		pb[i]         = k * art[i * 4 + 2];
	}
	bool first = true;
	for (int r: {28, 9, 4, 2}) {
		std::vector<float> W = wt, R = pr, G = pg, B = pb;
		for (int k = 0; k < 2; k++)
			for (auto* v: {&W, &R, &G, &B}) Box(*v, w, H, r, false, tmp);
		for (size_t i = 0; i < hn; i++) {
			const float a = first ? 1.0f : std::clamp(W[i] * 5.0f, 0.0f, 1.0f), q = 1.0f / std::max(W[i], 1e-5f);
			if (a <= 0.0f) continue;
			fr[i] += (R[i] * q - fr[i]) * a;
			fg[i] += (G[i] * q - fg[i]) * a;
			fb[i] += (B[i] * q - fb[i]) * a;
		}
		first = false;
	}
	// And what stands in front, near its edges: from what is certainly not sky. A soft pixel may not keep more light than
	// that, or the old sky would stay as a thin bright line around the figures when a dark cloud passes behind them.
	std::vector<float> ft(hn), qr(hn), qg(hn), qb(hn);
	for (size_t i = 0; i < hn; i++) {
		const float k = matte[i] <= 3 ? 1.0f : 0.0f;
		ft[i]         = k;
		qr[i]         = k * art[i * 4];
		qg[i]         = k * art[i * 4 + 1];
		qb[i]         = k * art[i * 4 + 2];
	}
	for (int k = 0; k < 2; k++)
		for (auto* v: {&ft, &qr, &qg, &qb}) Box(*v, w, H, 2, false, tmp);
	for (size_t i = 0; i < n; i++) {
		unsigned char* p = copy + i * 4;
		const float    m = static_cast<float>(matte[i]) / 255.0f;
		p[3]             = matte[i];
		if (matte[i] == 0 || i >= hn) continue;
		const float back[3] = {fr[i], fg[i], fb[i]};
		const float q       = ft[i] > 0.004f ? 1.12f / ft[i] : 0.0f;
		const float most[3] = {q > 0.0f ? qr[i] * q : 60.0f, q > 0.0f ? qg[i] * q : 64.0f, q > 0.0f ? qb[i] * q : 68.0f};
		for (int c = 0; c < 3; c++) p[c] = matte[i] == 255 ? 0 : static_cast<unsigned char>(std::clamp(static_cast<float>(art[i * 4 + c]) - m * back[c], 0.0f, std::min(255.0f, most[c]) * (1.0f - m)) + 0.5f);
	}
	// The tile, and its thickness (wrapped blur).
	const size_t       tn = static_cast<size_t>(FogFxSkyData::kTileW) * FogFxSkyData::kTileH;
	std::vector<float> b(tile, tile + tn);
	for (int k = 0; k < 2; k++) Box(b, FogFxSkyData::kTileW, FogFxSkyData::kTileH, 14, true, tmp);
	out->tile.resize(tn * 4);
	for (size_t i = 0; i < tn; i++) {
		out->tile[i * 4]     = tile[i];
		out->tile[i * 4 + 1] = static_cast<unsigned char>(b[i] + 0.5f);
		out->tile[i * 4 + 2] = 0;
		out->tile[i * 4 + 3] = 255;
	}
	return true;
}

// ---- the lightning: a faint glow inside the clouds, one every 15 to 40 s. (prueba.py has the same functions.)
constexpr float kLightning = 1.0f; // 0: never
inline double Hash1(double x) {
	const double v = std::sin(x * 91.7 + 47.3) * 43758.5453;
	return v - std::floor(v);
}
// How bright the glow is now (0..1: a soft double pulse of about a second) and where (x, y in art heights).
inline double Lightning(double t, float* x, float* y) {
	double v = 0.0;
	for (int k = 0; k < 2; k++) { // (this slot's and the one before: it may still be fading)
		const double slot = std::floor(t / 27.5) - k;
		if (slot < 0.0) break;
		const double age = t - (slot * 27.5 + 6.0 + 12.5 * Hash1(slot)); // (6..18.5 s into its slot: 15 to 40 s apart)
		if (age < 0.0 || age > 1.8) continue;
		const auto pulse = [](double a, double up, double down) { return a <= 0.0 ? 0.0 : a < up ? a / up : std::exp(-(a - up) / down); };
		v  = 0.55 * pulse(age, 0.07, 0.10) + pulse(age - 0.26, 0.09, 0.28);
		v *= std::min(1.0, (1.8 - age) / 0.4);
		constexpr double place[3] = {0.67, 1.12, 1.65}; // (over the wall, over the giant, over the cathedral: never behind the shield)
		*x = static_cast<float>(place[static_cast<int>(slot + std::floor(2.0 * Hash1(slot + 0.19))) % 3] + 0.12 * (Hash1(slot + 0.37) - 0.5));
		*y = static_cast<float>(0.06 + 0.16 * Hash1(slot + 0.71));
		break;
	}
	return v * kLightning;
}

} // namespace FogFxSky
