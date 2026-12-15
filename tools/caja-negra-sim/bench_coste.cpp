// Arnes de coste de la caja negra en el hilo de render: el codigo real (blackBox.cpp) con un
// fotograma tipo de Wolverine (5000 dibujos con scissor, 2500 dispatches, 40 marcadores de pase,
// 30 shaders marcados entre 2000, 120 claves bindless pendientes). Mide ms por fotograma.
// clang++ -std=c++20 -O2 -pthread -I../../src bench_coste.cpp ../../src/graphics/host_gpu/renderer/blackBox.cpp -o bench && KYTY_CAJA_NEGRA=1 ./bench
#include "graphics/host_gpu/renderer/blackBox.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <algorithm>
#include <vector>

using namespace Libs::Graphics;

int main() {
	std::printf("KYTY_CAJA_NEGRA=%d\n", BlackBox::On() ? 1 : 0);
	std::mt19937_64 rng(5);
	std::vector<uint64_t> shaders(2000);
	for (auto& s: shaders) s = rng();
	for (int i = 0; i < 30; i++) BlackBox::NoteShader(i % 3 == 0 ? "gave-up" : i % 3 == 1 ? "fallback" : "first-use", shaders[i * 61]);
	const char* passes[] = {"Landscape", "ApplyLighting", "Volumetric", "Water", "DecalForward", "VisualEffect"};
	const int frames = 3000;
	double worst = 0, total = 0;
	std::vector<double> all;
	for (int f = 1; f <= frames; f++) {
		const auto a = std::chrono::steady_clock::now();
		for (int p = 0; p < 40; p++) {
			BlackBox::PushMarker(passes[p % 6], 64);
			for (int d = 0; d < 125; d++) {
				const uint64_t vs = shaders[(f * 7 + p * 131 + d) % 2000], ps = shaders[(p * 17 + d * 3) % 2000];
				BlackBox::NoteScissor(d, d, 1920, 1080, 2560, 1440);
				BlackBox::NoteDraw(vs, ps, 10, 2560, 1440, true);
			}
			for (int c = 0; c < 62; c++) BlackBox::NoteDispatch(shaders[(f + p * 29 + c * 7) % 2000]);
			BlackBox::PopMarker();
		}
		for (int k = 0; k < 120; k++) BlackBox::NoteBindless(false, 1000u + static_cast<uint32_t>(k), 1, 495, 256, 256);
		BlackBox::AtFlip(static_cast<uint64_t>(f));
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
		total += ms;
		all.push_back(ms);
		worst = ms > worst ? ms : worst;
		if (f == frames / 2 && std::getenv("SIN_F10") == nullptr) BlackBox::RequestDump();
	}
	std::sort(all.begin(), all.end());
	std::printf("coste por fotograma (5000 dibujos, 2500 dispatches): media %.3f ms, mediana %.3f, p99 %.3f, peor %.3f ms\n", total / frames, all[all.size() / 2], all[all.size() * 99 / 100], worst);
	return 0;
}
