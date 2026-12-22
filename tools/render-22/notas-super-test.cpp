// KYTY_NOTAS_SUPER (ResultSnapshots::EachMarkedPage): pasar de una vez los tramos de 4 MiB sin lecturas del juego da las
// mismas paginas, en el mismo orden, que preguntar bloque a bloque. Fotogramas, lecturas y escrituras al azar, con
// direcciones apretadas para que las tablas choquen, y Reset de vez en cuando.
//   notas-super-test [pasos] [mutante]   mutante 1: el tramo olvida las marcas de hace mas de 6 fotogramas
//                                        mutante 2: el tramo salta un bloque de mas     (los dos tienen que fallar)
#include "local/result-snapshots.h"

#include <chrono>
#include <memory>
#include <random>

int main(int argc, char** argv) {
	const uint64_t pasos   = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 3'000'000;
	const int      mutante = argc > 2 ? std::atoi(argv[2]) : 0;
	using RS               = ResultSnapshots;
	auto            snaps  = std::make_unique<RS>();
	std::mt19937_64 azar(7);
	const uint64_t  base   = 0x1000000000ull;
	uint64_t        mal = 0, paginas = 0, escrituras = 0, topes = 0;
	std::vector<uint64_t> a, b, leidas;
	const auto dir = [&]() -> uint64_t {
		// (Mitad en 64 MiB, mitad repartida en 64 GiB; la mitad cerca de una lectura reciente.)
		if (!leidas.empty() && azar() % 2 == 0) return leidas[azar() % leidas.size()] + azar() % 0x40000 - 0x20000;
		return base + (azar() % 2 == 0 ? azar() % (64ull << 20u) : azar() % (64ull << 30u));
	};
	for (uint64_t i = 0; i < pasos; ++i) {
		const auto r = azar() % 100;
		if (r < 6) {
			snaps->NewFrame();
		} else if (r < 40) {
			const auto d = dir();
			snaps->MarkRead(d);
			snaps->MarkReadPage(d);
			if (leidas.size() < 64) leidas.push_back(d);
			else leidas[azar() % 64] = d;
		} else if (r == 99 && azar() % 2000 == 0) {
			snaps->Reset();
		} else {
			const uint64_t tam = 0x10000 + (azar() % 4 == 0 ? azar() % (200ull << 20u) : azar() % (8ull << 20u));
			const uint64_t lo = (dir() - azar() % tam) & ~RS::PageMask, hi = (lo + tam) & ~RS::PageMask;
			const uint64_t tope = azar() % 3 == 0 ? 1 + azar() % 8 : 256;
			a.clear(), b.clear();
			snaps->EachMarkedPage(lo, hi, tope, false, [&](uint64_t p) { a.push_back(p); });
			if (mutante == 0) {
				snaps->EachMarkedPage(lo, hi, tope, true, [&](uint64_t p) { b.push_back(p); });
			} else {
				constexpr uint64_t Block = 1ull << RS::BlockBits, Super = 1ull << RS::SuperBits;
				for (uint64_t k = lo & ~(Block - 1); k < hi && b.size() < tope; k += Block) {
					const bool vacio = mutante == 1 ? snaps->frame - snaps->super_marks[RS::SuperHome(k >> RS::SuperBits)] > 6
					                                : snaps->SuperUnmarked(k);
					if (vacio) {
						k = (k | (Super - 1)) + 1 - (mutante == 2 ? 0 : Block);
						continue;
					}
					if (!snaps->Marked(k)) continue;
					for (uint64_t p = std::max(k, lo); p < std::min(k + Block, hi) && b.size() < tope; p += RS::PageSize)
						if (snaps->PageMarked(p)) b.push_back(p);
				}
			}
			mal += a != b;
			topes += a.size() == tope;
			paginas += a.size(), ++escrituras;
		}
	}
	std::printf("notas-super-test mutante %d: %llu escrituras, %llu paginas, %llu al tope, %llu distintas\n", mutante,
	            static_cast<unsigned long long>(escrituras), static_cast<unsigned long long>(paginas),
	            static_cast<unsigned long long>(topes), static_cast<unsigned long long>(mal));
	if (mutante == 0) { // coste: 32 escrituras de 32 MiB por vuelta, 25 lecturas por fotograma
		for (int k = 0; k < 200; ++k) snaps->MarkRead(base + (k * 7919ull << 16u) % (4ull << 30u));
		for (const bool super: {false, true}) {
			uint64_t   n = 0;
			const auto t = std::chrono::steady_clock::now();
			for (int v = 0; v < 2000; ++v)
				for (int e = 0; e < 32; ++e)
					snaps->EachMarkedPage(base + (uint64_t(e) << 27u), base + (uint64_t(e) << 27u) + (32ull << 20u), 256, super,
					                      [&](uint64_t) { ++n; });
			std::printf("  %s: %.0f ns por escritura de 32 MiB (%llu)\n", super ? "por tramos " : "por bloques",
			            std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t).count() / 64000,
			            static_cast<unsigned long long>(n));
		}
	}
	return mutante == 0 ? mal != 0 : mal == 0;
}
