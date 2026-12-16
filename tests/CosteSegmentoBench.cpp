// (int-tramos 3, docs §41) Microbenchmark de las piezas de CPU del coste POR SEGMENTO que no necesitan GPU: Copia::IgualEntre
// (DCB con ~1,74 tablas por draw, segmento de 4,5 draws) y PurgaDinamico::Purga (numero de vkCmdSet*, con un registrador que
// solo cuenta). vkCmdExecuteCommands, la prevalidacion y la union necesitan el driver: van medidas en el juego ([mt-serie]).
// g++ -std=c++20 -O2 -I src tests/CosteSegmentoBench.cpp -o /tmp/costeseg && /tmp/costeseg
#include "graphics/guest_gpu/mt/purgaDinamico.h"
#include "graphics/guest_gpu/mt/reparto.h"
#include <chrono>
#include <cstdio>
#include <vector>
namespace R = Libs::Graphics::Mt::Reparto;
struct Cuenta {
	uint64_t n = 0;
	void Viewport(float) { ++n; } void Scissor(int32_t) { ++n; } void LineWidth(float) { ++n; } void BlendConstants(float) { ++n; }
	void DepthTest(bool) { ++n; } void DepthWrite(bool) { ++n; } void DepthCompare(uint32_t) { ++n; } void DepthBiasEnable(bool) { ++n; }
	void DepthBias(float) { ++n; } void StencilCompareMask(uint32_t) { ++n; } void StencilWriteMask(uint32_t) { ++n; }
	void StencilReference(uint32_t) { ++n; } void ColorWrite(uint32_t, bool) { ++n; }
};
int main() {
	std::vector<uint32_t> mem(2 * 64, 7), cmds;
	std::vector<size_t>   draws;
	for (int d = 0; d < 3000; ++d) {
		for (int t = 0; t < (d % 4 == 0 ? 1 : 2); ++t) {
			const auto a = reinterpret_cast<uint64_t>(mem.data() + 2 * ((d * 7 + t) % 64));
			cmds.insert(cmds.end(), {0xC0036300u, static_cast<uint32_t>(a & 0xfffffffcu), static_cast<uint32_t>(a >> 32u), 0u, 1u});
		}
		draws.push_back(cmds.size());
		cmds.insert(cmds.end(), {0xC0012D00u, 3u, 0u});
	}
	R::Copia c;
	if (!c.Toma(cmds.data(), cmds.size(), nullptr, [](uint64_t, uint32_t) { return true; })) return 1;
	const int reps = 200;
	uint64_t  ok = 0, segs = 0;
	const auto t0 = std::chrono::steady_clock::now();
	for (int r = 0; r < reps; ++r)
		for (size_t i = 0; i + 5 < draws.size(); i += 4) ok += c.IgualEntre(cmds.data() + draws[i], cmds.data() + draws[i + 4]), ++segs;
	const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / static_cast<double>(segs);
	Cuenta k;
	Libs::Graphics::Mt::PurgaDinamico::Purga(k, 8u);
	std::printf("IgualEntre: %.0f ns por segmento de 4 draws (~7 tablas comparadas; %llu iguales de %llu)\n", ns,
	            static_cast<unsigned long long>(ok), static_cast<unsigned long long>(segs));
	std::printf("Purga: %llu vkCmdSet* por segmento (antes 26); a 15-40 ns por llamada en el driver: %.2f-%.2f us (antes %.2f-%.2f)\n",
	            static_cast<unsigned long long>(k.n), k.n * 0.015, k.n * 0.040, 26 * 0.015, 26 * 0.040);
	return 0;
}
