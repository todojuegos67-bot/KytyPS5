// (lanzador-fx2) The launcher's fires, off-line: builds src/port/ds-fog-fx-fuego.inc (the code the launcher runs),
// takes the painted flames out of a raw RGBA picture and writes the picture and the fires' atlas. Used by prueba.py.
//   g++ -O2 -std=c++20 -I ../../src/port fuego.cpp -o fuego && ./fuego <in.rgba> <w> <h> <out.rgba> <atlas.rgba>
// stdout: the px changed, the ms, then the four boxes (x0 y0 w h in the art, 0..1).
#include "ds-fog-fx-fuego.inc"

#include <chrono>
#include <cstdio>
#include <cstdlib>

int main(int argc, char** argv) {
	if (argc < 6) return 2;
	const int                  w = std::atoi(argv[2]), h = std::atoi(argv[3]);
	std::vector<unsigned char> px(static_cast<size_t>(w) * h * 4);
	FILE*                      f = std::fopen(argv[1], "rb");
	if (f == nullptr || std::fread(px.data(), 1, px.size(), f) != px.size()) return 3;
	std::fclose(f);
	FogFxFire::Result r;
	const auto        t0 = std::chrono::steady_clock::now();
	const bool        ok = FogFxFire::Prepare(px.data(), w, h, &r);
	const double      ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
	if (!ok) return 4;
	f = std::fopen(argv[4], "wb");
	std::fwrite(px.data(), 1, px.size(), f);
	std::fclose(f);
	f = std::fopen(argv[5], "wb");
	std::fwrite(r.atlas.data(), 1, r.atlas.size(), f);
	std::fclose(f);
	std::printf("%d %.2f", r.changed, ms);
	for (const auto& b: r.box) std::printf(" %.6f %.6f %.6f %.6f", b.x0, b.y0, b.w, b.h);
	std::printf("\n");
	return 0;
}
