// Simulacion de KYTY_BDA_SRT (decision de residencia de BdaSrtResidency, ResourceMaterialization.cpp)
// frente al camino KYTY_SRT_GPU_380B anterior. g++ -O2 -std=c++20 sim.cpp -o sim && ./sim [semillas] [fotogramas]
// Modelo sacado de los logs (buferes-20261215-053812, srt-20261214-22*): por fotograma un productor
// escribe la cuenta plana [0x7c]/[0x80] en la GPU y la leen 5 shaders de la cadena (380b, 48ba,
// 1ca15ea9, a27bb60b, 06544f38) con bases = punteros tal cual; ~4,3 esperas por fotograma.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <random>
#include <vector>

struct Alloc { uint64_t base, size; };
struct Stats { uint64_t cases = 0, gpu = 0, wait = 0, stale = 0, nonres = 0, oob = 0, invalid = 0, verify_fail = 0; };

static constexpr uint64_t kCap = 262144ull * 1024ull;  // KYTY_BDA_SRT_MAX_KB
static constexpr uint64_t kOld = 65536ull * 1024ull;   // KYTY_SRT_GPU_380B_KB

// Igual que BdaSrtResidency: R = tramo mapeado desde la base si cabe en el tope; si no, espera.
// Devuelve true si va por la GPU; records = cuenta ligada.
bool NewPath(uint64_t run, uint64_t unit, uint64_t exact, uint64_t& records) {
	if (run > kCap || run < unit) { records = exact; return false; }
	records = std::min<uint64_t>(run / unit, UINT32_MAX);
	return true;
}
// Camino anterior (KYTY_SRT_GPU_380B): cota = max(64 MB, 2x mayor vista), el enlace se recorta a lo mapeado.
uint64_t OldPath(uint64_t run, uint64_t unit, uint64_t most) {
	const uint64_t b = std::clamp<uint64_t>(most * unit * 2u, kOld, std::max<uint64_t>(262144ull * 1024ull, kOld));
	return std::min<uint64_t>(b, run) / unit;
}

int main(int argc, char** argv) {
	const int      seeds  = argc > 1 ? std::atoi(argv[1]) : 2000;
	const int      frames = argc > 2 ? std::atoi(argv[2]) : 5000;
	Stats          now, before;
	for (int seed = 1; seed <= seeds; seed++) {
		std::mt19937_64 rng(seed * 0x9e3779b97f4a7c15ull);
		auto            u = [&](uint64_t n) { return n == 0 ? 0 : rng() % n; };
		// Bloque del BVH: tamano de 4 KB a 1 GB (tambien > tope, para forzar la espera).
		const uint64_t sizes[] = {4096, 1 << 20, 16 << 20, 64 << 20, 200ull << 20, 300ull << 20, 1ull << 30};
		Alloc          alloc {0x1180000000ull + (u(1 << 20) << 12), sizes[u(7)]};
		uint64_t       count = 1 + u(5000), most = 0, peek = 0;
		const uint64_t strides[] = {4, 12, 16, 32, 64};
		for (int f = 0; f < frames; f++) {
			// Cuenta que escribe la GPU este fotograma: paseo, saltos al cargar zona (x2..x50), 0, basura.
			const int ev = static_cast<int>(u(1000));
			if (ev < 5) count = 0;
			else if (ev < 15) count = 0xffffffffull - u(16);            // basura
			else if (ev < 45) count = std::max<uint64_t>(1, count) * (2 + u(49));
			else if (ev < 60) alloc = {0x1180000000ull + (u(1 << 20) << 12), sizes[u(7)]}; // nuevo bloque
			else count = std::max<int64_t>(0, static_cast<int64_t>(count) + static_cast<int64_t>(u(201)) - 100);
			// La cuenta del juego cabe en su bloque salvo basura (registros de 16 B, el mayor habitual).
			if (ev >= 15 && count * 16u > alloc.size) count = u(alloc.size / 16u + 1u);
			// Orden escritura/lectura: el lector se graba en el host antes de que la GPU escriba
			// (peek = valor de un fotograma anterior, a veces aun 0).
			if (u(4) != 0) peek = count;
			for (int r = 0; r < 5; r++) {
				const uint64_t unit = strides[u(5)];
				// Base: dentro del bloque, a veces fuera de lo mapeado (puntero fuera de rango).
				const bool     wild = u(200) == 0;
				const uint64_t off  = wild ? alloc.size + u(1ull << 32) : (u(alloc.size / unit) * unit);
				const uint64_t base = alloc.base + off;
				const uint64_t run  = base >= alloc.base + alloc.size ? 0 : alloc.base + alloc.size - base;
				const uint64_t exact = count;
				const bool     valid = exact * unit <= run; // la cuenta del juego cabe en su bloque
				for (Stats* st: {&now, &before}) st->cases++;
				if (!valid) { now.invalid++; before.invalid++; }
				// --- ahora ---
				uint64_t rec = 0;
				const bool gpu = NewPath(std::min(run, kCap + unit), unit, exact, rec);
				(gpu ? now.gpu : now.wait)++;
				const uint64_t used = gpu ? exact /* el shader lee la ranura rellenada en la GPU */ : exact;
				if (used != exact) now.stale++;
				if (rec * unit > run && !(gpu == false && !valid)) now.nonres++; // ligado fuera de lo mapeado
				if (valid && exact > rec) now.oob++;
				if (gpu && valid && exact > rec) now.verify_fail++;
				// --- antes ---
				most = std::max<uint64_t>(most, std::min<uint64_t>(peek, UINT32_MAX));
				const uint64_t old = OldPath(run, unit, most);
				before.gpu++;
				if (valid && exact > old) before.oob++;           // lo que pasa de la cota se lee como 0
				if (peek != exact && valid && exact > old) before.stale++; // cota decidida con un valor viejo y corta
			}
		}
	}
	auto pr = [](const char* n, const Stats& s) {
		std::printf("%s: casos %llu gpu %llu espera %llu | viejos %llu no-residentes %llu fuera-de-limites %llu | cuentas invalidas del juego %llu | verify-fallos %llu\n", n,
		            (unsigned long long)s.cases, (unsigned long long)s.gpu, (unsigned long long)s.wait,
		            (unsigned long long)s.stale, (unsigned long long)s.nonres, (unsigned long long)s.oob,
		            (unsigned long long)s.invalid, (unsigned long long)s.verify_fail);
	};
	std::printf("semillas %d x %d fotogramas x 5 lectores\n", seeds, frames);
	pr("antes (KYTY_SRT_GPU_380B)", before);
	pr("ahora (KYTY_BDA_SRT)     ", now);
	return (now.stale | now.nonres | now.oob) ? 1 : 0;
}
