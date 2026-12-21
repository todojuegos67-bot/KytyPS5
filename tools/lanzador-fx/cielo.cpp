// (lanzador-fx3) The launcher's sky, off-line: builds src/port/ds-fog-fx-cielo.inc (the code the launcher runs) and does
// with a raw RGBA picture what the launcher does once: its copy without the sky, and the clouds' tile. Used by prueba.py.
//   g++ -O2 -std=c++20 -I ../../src cielo.cpp -o cielo && ./cielo datos <matte.png> <tile.jpg>   (writes the data out)
//   ./cielo <in.rgba> <w> <h> <matte.raw> <tile.raw> <copy.rgba> <tile.rgba>
//   ./cielo rayos <seconds> <step>   (the lightning's times, to check them)
#include "port/ds-fog-fx-cielo.inc"

#include <chrono>
#include <cstdio>
#include <cstring>

namespace {
std::vector<unsigned char> Read(const char* p, size_t n) {
	std::vector<unsigned char> v(n);
	FILE*                      f = std::fopen(p, "rb");
	if (f == nullptr || std::fread(v.data(), 1, n, f) != n) std::exit(3);
	std::fclose(f);
	return v;
}
void Write(const char* p, const void* d, size_t n) {
	FILE* f = std::fopen(p, "wb");
	if (f == nullptr || std::fwrite(d, 1, n, f) != n) std::exit(3);
	std::fclose(f);
}
} // namespace

int main(int argc, char** argv) {
	namespace D = FogFxSkyData;
	if (argc == 4 && std::strcmp(argv[1], "datos") == 0) {
		Write(argv[2], D::kMatte, D::kMatteBytes);
		Write(argv[3], D::kTile, D::kTileBytes);
		return 0;
	}
	if (argc == 4 && std::strcmp(argv[1], "rayos") == 0) {
		float x = 0, y = 0;
		for (double t = 0, e = std::atof(argv[2]), s = std::atof(argv[3]); t < e; t += s) std::printf("%.3f %.4f %.3f %.3f\n", t, FogFxSky::Lightning(t, &x, &y), x, y);
		return 0;
	}
	if (argc < 8) return 2;
	const int          w = std::atoi(argv[2]), h = std::atoi(argv[3]);
	const auto         px = Read(argv[1], static_cast<size_t>(w) * h * 4);
	const auto         matte = Read(argv[4], static_cast<size_t>(D::kArtW) * D::kArtH), tile = Read(argv[5], static_cast<size_t>(D::kTileW) * D::kTileH);
	auto               copy = px;
	FogFxSky::Result   r;
	const auto         t0 = std::chrono::steady_clock::now();
	const bool         ok = FogFxSky::Prepare(px.data(), copy.data(), w, h, matte.data(), tile.data(), &r);
	const double       ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
	if (ok) {
		Write(argv[6], copy.data(), copy.size());
		Write(argv[7], r.tile.data(), r.tile.size());
	}
	std::printf("%d %.4f %.2f %d %d %d\n", ok ? 1 : 0, r.cover, ms, r.off, D::kTileW, D::kTileH);
	return 0;
}
