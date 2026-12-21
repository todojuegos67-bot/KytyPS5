// (lanzador-fx, nubes) The sky mask's guarantee, on random pictures: for every px of the mask, every px within
// kSkyReach x mask (px of a 1365 px wide picture) plus 1 px is sky and inside the picture. Checked by brute force
// (exact distances), not with the mask's own distance transform.
//   g++ -O2 -std=c++20 -fsanitize=address,undefined -I ../../src/port cielo-sim.cpp -o cielo-sim && ./cielo-sim [cases] [reach scale]
#include "ds-fog-fx-cielo.inc"

#include <cstdio>
#include <cstdlib>
#include <random>

int main(int argc, char** argv) {
	const int    cases = argc > 1 ? std::atoi(argv[1]) : 2000;
	const double scale = argc > 2 ? std::atof(argv[2]) : 1.0; // (> 1: an error put in on purpose, which must be caught)
	std::mt19937 rng(12345);
	const auto   rnd = [&](int a, int b) { return a + static_cast<int>(rng() % static_cast<unsigned>(b - a + 1)); };
	long long    found = 0, mask_px = 0, bad = 0, checked = 0;
	for (int c = 0; c < cases; c++) {
		const bool big = c % 50 == 49; // (a picture averaged down by 2)
		const int  w = big ? rnd(2048, 2600) : rnd(256, 900), h = big ? rnd(300, 500) : rnd(128, 520);
		std::vector<unsigned char> px(static_cast<size_t>(w) * h * 4);
		// A soft blue-grey sky, with "buildings": noisy rectangles, discs and thick lines, from below or floating.
		const int base = rnd(60, 200), tint = rnd(5, 40);
		const double fx = (rng() % 1000) / 1000.0 * 0.02, fy = (rng() % 1000) / 1000.0 * 0.02;
		for (int y = 0; y < h; y++)
			for (int x = 0; x < w; x++) {
				const double v = base + 30.0 * std::sin(x * fx) * std::cos(y * fy);
				unsigned char* p = &px[(static_cast<size_t>(y) * w + x) * 4];
				p[0] = static_cast<unsigned char>(std::clamp(v - tint, 0.0, 255.0));
				p[1] = static_cast<unsigned char>(std::clamp(v, 0.0, 255.0));
				p[2] = static_cast<unsigned char>(std::clamp(v + tint, 0.0, 255.0));
				p[3] = 255;
			}
		const int shapes = rnd(0, 14);
		for (int k = 0; k < shapes; k++) {
			const int kind = rnd(0, 2), cx = rnd(0, w - 1), cy = rnd(0, h - 1), rx = rnd(1, w / 5), ry = rnd(1, h / 2), dark = rnd(20, 120);
			for (int y = 0; y < h; y++)
				for (int x = 0; x < w; x++) {
					bool in = false;
					if (kind == 0) in = std::abs(x - cx) <= rx && y >= cy;                    // a tower up from the ground
					if (kind == 1) in = (x - cx) * (x - cx) + (y - cy) * (y - cy) <= rx * rx / 4; // a disc
					if (kind == 2) in = std::abs((x - cx) - (y - cy) * (rx % 5 - 2)) <= 1 + ry % 6; // a spear
					if (!in) continue;
					unsigned char* p = &px[(static_cast<size_t>(y) * w + x) * 4];
					const int      v = dark + static_cast<int>(rng() % 70);
					p[0] = static_cast<unsigned char>(v + 6);
					p[1] = static_cast<unsigned char>(v);
					p[2] = static_cast<unsigned char>(v);
				}
		}
		FogFxSky::Result r;
		if (!FogFxSky::Mask(px.data(), w, h, &r)) continue;
		found++;
		const int    f = w / r.ww;
		const double s = static_cast<double>(r.ww) / 1365.0;
		for (int y = 0; y < h; y++)
			for (int x = 0; x < w; x++) {
				const int m = r.mask[static_cast<size_t>(y) * w + x];
				if (m == 0) continue;
				mask_px++;
				const double reach = FogFxSky::kSkyReach * scale * s * f * (m / 255.0) + 1.0; // (px of this picture)
				const int    rr    = static_cast<int>(std::ceil(reach));
				bool         ok    = true;
				for (int j = -rr; j <= rr && ok; j++)
					for (int i = -rr; i <= rr && ok; i++) {
						if (static_cast<double>(i * i + j * j) > reach * reach) continue;
						checked++;
						const int qx = x + i, qy = y + j;
						if (qx < 0 || qy < 0 || qx >= r.ww * f || qy >= r.wh * f) ok = false;
						else if (r.sky[static_cast<size_t>(qy / f) * r.ww + qx / f] == 0) ok = false;
					}
				if (!ok) bad++;
			}
	}
	std::printf("%d pictures, sky found in %lld; %lld px of mask, %lld samples checked; px whose samples could leave the sky: %lld\n", cases, found, mask_px, checked, bad);
	return bad != 0 ? 1 : 0;
}
