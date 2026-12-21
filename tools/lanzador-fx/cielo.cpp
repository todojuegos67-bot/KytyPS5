// (lanzador-fx, nubes) The launcher's sky mask, off-line: builds src/port/ds-fog-fx-cielo.inc (the code the launcher
// runs) and writes the mask of a raw RGBA picture. Used by prueba.py.
//   g++ -O2 -std=c++20 -I ../../src/port cielo.cpp -o cielo && ./cielo <in.rgba> <w> <h> <mask.out> <sky.out> [repeat]
#include "ds-fog-fx-cielo.inc"

#include <chrono>
#include <cstdio>
#include <cstdlib>

int main(int argc, char** argv) {
	if (argc < 6) return 2;
	const int w = std::atoi(argv[2]), h = std::atoi(argv[3]), rep = argc > 6 ? std::atoi(argv[6]) : 1;
	std::vector<unsigned char> px(static_cast<size_t>(w) * h * 4);
	FILE* f = std::fopen(argv[1], "rb");
	if (f == nullptr || std::fread(px.data(), 1, px.size(), f) != px.size()) return 3;
	std::fclose(f);
	FogFxSky::Result r;
	bool             ok = false;
	const auto       t0 = std::chrono::steady_clock::now();
	for (int i = 0; i < rep; i++) ok = FogFxSky::Mask(px.data(), w, h, &r);
	const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / rep;
	if (!ok) r.mask.assign(static_cast<size_t>(w) * h, 0);
	f = std::fopen(argv[4], "wb");
	std::fwrite(r.mask.data(), 1, r.mask.size(), f);
	std::fclose(f);
	f = std::fopen(argv[5], "wb");
	std::fwrite(r.sky.data(), 1, r.sky.size(), f);
	std::fclose(f);
	std::printf("%d %d %d %.4f %.2f\n", ok ? 1 : 0, r.ww, r.wh, r.cover, ms);
	return 0;
}
