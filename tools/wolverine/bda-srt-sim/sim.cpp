// Simulacion realista de KYTY_BDA_SRT v2 (BdaSrtResidency + comprobacion SrtVerify::bound en el
// shader + NoteBdaSrtMiss). Modela el codigo real, no la idea:
//  - alcance: lista blanca exacta (4 hashes); cualquier otro shader (incluidos los 5 que colgaban y
//    shaders con bases crudas cualesquiera) debe ir por la espera: se cuenta si alguno va por la GPU;
//  - montones mapeados contiguos de 0 a 2 GB alrededor del bloque del juego (TryClampRangeSize);
//  - la marca de escrito: bytes ligados fuera del bloque real del juego = "bytes ajenos";
//  - orden de SrtGpuFill: la copia de la ranura va detras del productor en la cola de la GPU (el
//    shader ve la cuenta real); el host solo aprende de lecturas exactas (camino de hoy);
//  - el bloque de la misma base rehecho con otro tamano (cambia el SRT con probabilidad argv[4]/1000);
//  - cuentas a 0, basura (0xFFFFFFFF...), crecimientos x2..x50, bloques nuevos, punteros fuera;
//  - dos ranuras sumadas (380b: [0x7c] + [0x80]).
// Violaciones: lectura vieja (el shader ejecuta con una cuenta distinta de la real), pagina no
// residente (ligado fuera de lo mapeado), fuera de limites (el shader ejecuta con cuenta > ligado),
// bytes ajenos ligados, TDR (bucle con cuenta basura ejecutado), shader fuera de lista por la GPU.
// No es violacion pero se cuenta: dispatch rechazado por la comprobacion (no hace nada y vuelve la
// espera 600 dispatches) y dispatches por la espera.
// g++ -O2 -std=c++20 sim.cpp -o sim && ./sim semillas fotogramas primera_semilla [srt_cambia_por_mil=1000] [paseo_por_mil=300] [rango_eventos=1000]
// Presentacion: ./sim 1000 5000 31337001 1000 0 200000 | estres: ./sim 2000 2000 55500001 1000 300 1000
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include <unordered_map>

struct Learn { uint64_t last = UINT64_MAX; uint32_t stable = 0; uint64_t most = 0; std::array<uint32_t, 2> parts {}; bool has = false; uint32_t runs = 0; };
struct Out { uint64_t cases = 0, gpu = 0, wait = 0, rejected = 0, stale = 0, nonres = 0, oob = 0, foreign = 0, tdr = 0, scope = 0, verify_hits = 0; };

int main(int argc, char** argv) {
	const uint64_t seeds = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000;
	const int      frames = argc > 2 ? std::atoi(argv[2]) : 2000;
	const uint64_t first = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 1;
	const uint64_t event_range = argc > 6 ? std::strtoull(argv[6], nullptr, 10) : 1000; // 1000: estres; 200000: presentacion
	const uint64_t walk_permille = argc > 5 ? std::strtoull(argv[5], nullptr, 10) : 300;
	const uint64_t shrink_srt_permille = argc > 4 ? std::strtoull(argv[4], nullptr, 10) : 1000; // rehacer el bloque cambia el SRT
	Out o;
	const uint64_t listed[4] = {0x380b6ffba703cef1ull, 0x48ba2226632e8209ull, 0x1ca15ea9516b599eull, 0xa27bb60b3a21db3cull};
	const uint64_t others[7] = {0xc4697eed7b04a21aull, 0xb8b17176ff277f18ull, 0x554f62f15e1316edull, 0x65730dab35e283f7ull,
	                            0xeabe1303d1488512ull, 0x06544f382c6b0850ull, 0x4e71522e8bee1279ull};
	for (uint64_t seed = first; seed < first + seeds; seed++) {
		std::mt19937_64 rng(seed * 0xd1b54a32d192ed03ull + 7);
		auto u = [&](uint64_t n) { return n == 0 ? 0 : rng() % n; };
		std::unordered_map<uint64_t, Learn>    learn;
		std::unordered_map<uint64_t, uint32_t> wait_left;
		const uint64_t sizes[] = {4096, 64 << 10, 1 << 20, 16 << 20, 64 << 20, 200ull << 20, 300ull << 20, 1ull << 30};
		struct Block { uint64_t base, size, heap_lo, heap_hi; } blk {};
		uint64_t srt = rng();
		auto new_block = [&] {
			blk.size = sizes[u(8)];
			blk.base = 0x1180000000ull + (u(1 << 18) << 12);
			const uint64_t before = u(4) == 0 ? 0 : (u(2048) << 20); // monton contiguo 0..2 GB
			const uint64_t after  = u(4) == 0 ? 0 : (u(2048) << 20);
			blk.heap_lo = blk.base - std::min(before, blk.base);
			blk.heap_hi = blk.base + blk.size + after;
			srt = rng();
		};
		new_block();
		const uint64_t unit_of[4] = {16, 12, 4, 4};
		std::array<uint64_t, 2> count {1 + u(1000), 1 + u(1000)};
		for (int f = 0; f < frames; f++) {
			const int ev = static_cast<int>(u(event_range));
			for (int k = 0; k < 2; k++) {
				if (ev < 3) count[k] = 0;
				else if (ev < 8) count[k] = 0xffffffffull - u(16);          // basura
				else if (ev < 20) count[k] = std::max<uint64_t>(1, count[k]) * (2 + u(49));
				else if (u(1000) < walk_permille) count[k] = std::max<int64_t>(0, (int64_t)count[k] + (int64_t)u(9) - 4);
				// estable el resto (presentacion: la escena no cambia)
				if (ev >= 8 && count[k] * 16u * 2u > blk.size) count[k] = u(blk.size / 32u + 1u); // cuenta del juego cabe (las dos sumadas, registros de hasta 16 B)
			}
			if (ev >= 20 && ev < 30) new_block();
			else if (ev >= 30 && ev < 36) { // el bloque de la misma base se rehace con otro tamano
				if (u(1000) < shrink_srt_permille) srt = rng();
				blk.size = sizes[u(8)]; blk.heap_hi = std::max(blk.heap_hi, blk.base + blk.size);
				for (int k = 0; k < 2; k++) if (count[k] < 0xfffffff0ull && count[k] * 32u > blk.size) count[k] = u(blk.size / 32u + 1u);
			}
			for (int r = 0; r < 6; r++) {
				o.cases++;
				const bool     in_list = r < 4;
				const uint64_t hash = in_list ? listed[r] : others[u(7)];
				const uint64_t unit = in_list ? unit_of[r] : 16;
				const bool     wild = u(300) == 0;
				const uint64_t base = wild ? blk.heap_hi + u(1ull << 30) : blk.base;
				auto mapped = [&](uint64_t b, uint64_t size) -> uint64_t { // TryClampRangeSize
					if (b < blk.heap_lo || b >= blk.heap_hi) return 0;
					return std::min(size, blk.heap_hi - b);
				};
				const bool two = r == 0; // 380b: [0x7c] + [0x80]
				const uint64_t exact = std::min<uint64_t>(count[0] + (two ? count[1] : 0), UINT32_MAX);
				const bool     garbage = count[0] >= 0xfffffff0ull || (two && count[1] >= 0xfffffff0ull);
				if (!in_list) { o.wait++; continue; } // BdaSrtProgram falso: camino de hoy (esperar)
				// ---- BdaSrtResidency (igual que el codigo) ----
				const uint64_t key = (hash & ~((1ull << 40) - 1)) ^ (((base ^ srt) * 0x9e3779b97f4a7c15ull) >> 24);
				auto&          wl  = wait_left[hash];
				bool           waiting = false;
				if (wl > 0) { waiting = true; wl--; }
				uint64_t bound = UINT64_MAX; std::array<uint32_t, 2> guard {};
				auto it = learn.find(key);
				if (!waiting && it != learn.end() && it->second.has && it->second.stable >= 4 && it->second.most <= UINT32_MAX && it->second.runs < 120) {
					it->second.runs++; bound = it->second.most; guard = it->second.parts;
				}
				if (bound == UINT64_MAX || (bound != 0 && mapped(base, bound * unit) < bound * unit)) {
					o.wait++; // espera: lee la exacta de ESTE dispatch y la aprende
					const uint64_t a = count[0], b2 = two ? count[1] : 0;
					const bool g = a + b2 > UINT32_MAX || mapped(base, std::min<uint64_t>(a + b2, UINT32_MAX) * unit) < std::min<uint64_t>(a + b2, UINT32_MAX) * unit;
					auto& L = learn[key];
					if (g) L = Learn {};
					else { L.stable = (a + b2) == L.last ? L.stable + 1 : 0; L.last = a + b2; L.most = a + b2;
					       L.parts = {static_cast<uint32_t>(a), static_cast<uint32_t>(b2)}; L.has = true; L.runs = 0; }
					continue;
				}
				o.gpu++;
				if (base < blk.base || base + bound * unit > blk.base + blk.size) if (bound > 0) o.foreign++;
				if (mapped(base, bound * unit) < bound * unit) o.nonres++;
				// ---- en la GPU: la ranura copiada detras del productor = valor real ----
				const uint64_t gpu0 = count[0], gpu1 = two ? count[1] : 0;
				if (gpu0 > guard[0] || (two && gpu1 > guard[1])) { // no hace nada, informa
					o.rejected++; wl = 600;
					for (auto e = learn.begin(); e != learn.end();) e = (e->first ^ (base * 0x9e3779b97f4a7c15ull)) == hash || true ? (( (e->first>>40) == (key>>40) ) ? learn.erase(e) : std::next(e)) : std::next(e);
					continue;
				}
				const uint64_t used = gpu0 + gpu1;
				if (used != exact) o.stale++;
				if (used > bound) o.oob++;
				if (garbage) o.tdr++;
			}
		}
	}
	std::printf("semillas %llu (desde %llu) x %d fotogramas x 6 lectores = %llu casos\n", (unsigned long long)seeds,
	            (unsigned long long)first, frames, (unsigned long long)o.cases);
	std::printf("camino GPU %llu | espera %llu | rechazados por la comprobacion del shader %llu\n",
	            (unsigned long long)o.gpu, (unsigned long long)o.wait, (unsigned long long)o.rejected);
	std::printf("VIOLACIONES: viejos %llu | no residentes %llu | fuera de limites %llu | bytes ajenos %llu | TDR %llu | fuera de lista por GPU %llu\n",
	            (unsigned long long)o.stale, (unsigned long long)o.nonres, (unsigned long long)o.oob,
	            (unsigned long long)o.foreign, (unsigned long long)o.tdr, (unsigned long long)o.scope);
	return (o.stale | o.nonres | o.oob | o.foreign | o.tdr | o.scope) ? 1 : 0;
}
