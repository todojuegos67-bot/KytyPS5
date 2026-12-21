// Traído de todojuegos67-bot/kytyps5 (GPL-2). (vram-cache) Prueba de la linea [vram-cache] (local/vram-cache.h):
//   g++ -std=c++20 -O2 -I src tests/VramCacheTests.cpp -o /tmp/vc && /tmp/vc
// 1) Millones de imagenes al azar contra las reglas: cada byte en una sola clase y una sola edad; los "mips que el juego
//    no tiene" nunca de render targets, profundidad, storage ni escritas por la GPU (su contenido solo esta en la GPU),
//    nunca mas que la imagen, crecientes con el BASE_LEVEL, y el de la vista mas baja <= el de la mas alta. Con errores
//    metidos a proposito que la prueba tiene que cazar.
// 2) Casos exactos: la textura BC de 4096x4096 del comentario de textureCache ("sampled from level 3, which of a
//    4096x4096 BC texture is 0.4 of its 21 MiB") y una cache armada con los numeros del log 20261221-125542-559.
#include "local/vram-cache.h"

#include <cstdio>
#include <cstring>
#include <random>

using namespace VramCache;
using HighFn = uint64_t (*)(const ImageFacts&, uint32_t);

// Errores metidos a proposito.
static uint64_t SinClase(const ImageFacts& f, uint32_t base) { // cuenta tambien las escritas por la GPU
	ImageFacts g = f;
	g.gpu_modified = g.render_target = g.depth = g.storage = false;
	return HighLevelBytes(g, base);
}
static uint64_t UnoDeMas(const ImageFacts& f, uint32_t base) { // un nivel de mas
	return HighLevelBytes(f, base == UINT32_MAX ? base : base + 1);
}
static uint64_t SinProporcion(const ImageFacts& f, uint32_t base) { // bytes del juego en vez de los de video
	if (Classify(f) > KindColor || base == 0 || base == UINT32_MAX || f.levels <= 1) return 0;
	uint64_t g = 0;
	for (uint32_t l = 0; l < base && l < f.levels; ++l) g += f.level_bytes[l];
	return g;
}
static uint64_t TodoNivel(const ImageFacts& f, uint32_t base) { // todos los niveles (la imagen entera)
	return HighLevelBytes(f, base) == 0 ? 0 : f.bytes;
}

static ImageFacts Random(std::mt19937_64& rng) {
	ImageFacts f;
	const auto bit = [&](int one_in) { return rng() % one_in == 0; };
	f.levels       = 1 + rng() % 14;
	uint64_t edge  = uint64_t {1} << (rng() % 14);
	const uint64_t bpb = 1 + rng() % 16;
	f.guest_size   = 0;
	for (uint32_t l = 0; l < f.levels; ++l) {
		const uint64_t e = std::max<uint64_t>(edge >> l, 1);
		f.level_bytes[l] = std::max<uint64_t>(e * e * bpb, 256);
		f.guest_size += f.level_bytes[l];
	}
	if (bit(50)) f.guest_size += rng() % 65536; // relleno
	f.bytes = f.guest_size + (bit(4) ? rng() % 65536 : 0);
	if (bit(200)) f.bytes = (uint64_t {1} << 34) + rng() % (uint64_t {1} << 30); // enormes
	f.registered    = !bit(20);
	f.texture       = !bit(5);
	f.render_target = bit(10);
	f.depth         = bit(15);
	f.storage       = bit(15);
	f.gpu_modified  = bit(8);
	f.block         = bit(2);
	f.array_pool    = bit(30);
	f.alias         = bit(25);
	f.vaiven_held   = bit(6);
	f.last_use      = rng() % 100000;
	if (!bit(5)) {
		const uint32_t a = rng() % (f.levels + 2), b = rng() % (f.levels + 2);
		f.min_base = std::min(a, b);
		f.max_base = std::max(a, b);
	}
	return f;
}

// Comprueba las reglas con una funcion de "mips altos"; devuelve los fallos.
static uint64_t Check(HighFn high, uint64_t cases, uint64_t seed) {
	std::mt19937_64 rng(seed);
	uint64_t        fails = 0;
	for (uint64_t i = 0; i < cases; ++i) {
		const auto     f    = Random(rng);
		const uint32_t kind = Classify(f);
		const uint64_t lo   = high(f, f.min_base);
		const uint64_t hi   = high(f, f.max_base);
		// Nunca de lo que solo tiene la GPU ni de targets/profundidad/storage.
		if ((f.gpu_modified || f.render_target || f.depth || f.storage || f.array_pool) && (lo | hi) != 0) ++fails;
		// Nunca mas que la imagen; nunca todo (algun nivel queda).
		if (lo > f.bytes || hi > f.bytes || (lo != 0 && lo >= f.bytes)) ++fails;
		// Creciente con el nivel; la vista mas baja <= la mas alta.
		if (lo > hi) ++fails;
		if (f.min_base != UINT32_MAX && f.min_base > 0 && f.min_base < 16 && high(f, f.min_base - 1) > lo) ++fails;
		// Exacto: guest de los niveles bajo la base / guest_size de la imagen, con error de redondeo <= 1 KiB + 1/65536.
		if ((kind == KindBc || kind == KindColor) && f.min_base != UINT32_MAX && f.min_base > 0 && f.levels > 1) {
			uint64_t g = 0;
			for (uint32_t l = 0; l < std::min(f.min_base, f.levels - 1); ++l) g += f.level_bytes[l]; // (la ultima siempre queda)
			if (g < f.guest_size) {
				const long double want = static_cast<long double>(f.bytes) * g / f.guest_size;
				const long double err  = want > lo ? want - lo : lo - want;
				if (err > 16.0L + want / 1e12L) ++fails;
			}
		}
		// Totales: cada byte en una sola clase y una edad.
		Totals t;
		Add(t, f, 100000);
		uint64_t ks = 0;
		for (auto b: t.kind_bytes) ks += b;
		if (ks != f.bytes || t.age_near + t.age_mid + t.age_old != f.bytes || t.total != f.bytes) ++fails;
		if (t.vaiven > f.bytes || (100000 - f.last_use < NearTicks && t.vaiven != 0)) ++fails;
	}
	return fails;
}

int main() {
	int bad = 0;
	// 1) Al azar.
	const uint64_t cases = 2000000;
	const auto     fails = Check(&HighLevelBytes, cases, 1);
	std::printf("al azar: %llu imagenes, %llu fallos\n", static_cast<unsigned long long>(cases), static_cast<unsigned long long>(fails));
	if (fails != 0) bad++;
	const struct {
		const char* name;
		HighFn      fn;
	} injected[] = {{"cuenta las escritas por la GPU", &SinClase},
	                {"un nivel de mas", &UnoDeMas},
	                {"bytes del juego en vez de video", &SinProporcion},
	                {"la imagen entera", &TodoNivel}};
	for (const auto& e: injected) {
		const auto caught = Check(e.fn, 200000, 2);
		std::printf("error metido '%s': %s (%llu fallos)\n", e.name, caught != 0 ? "cazado" : "NO CAZADO",
		            static_cast<unsigned long long>(caught));
		if (caught == 0) bad++;
	}
	// 2a) La textura de 4096x4096 BC7 (1 byte por texel), 13 niveles, muestreada desde el nivel 3: 0,33 MiB de 21,3.
	{
		ImageFacts f;
		f.texture = f.block = true;
		f.levels          = 13;
		for (uint32_t l = 0; l < 13; ++l) {
			const uint64_t e = std::max<uint64_t>(4096 >> l, 4);
			f.level_bytes[l] = e * e; // (bloques de 4x4 de 16 bytes)
			f.guest_size += f.level_bytes[l];
		}
		f.bytes    = f.guest_size;
		f.min_base = f.max_base = 3;
		const uint64_t high     = HighLevelBytes(f, 3);
		const uint64_t want     = (uint64_t {16} << 20) + (uint64_t {4} << 20) + (uint64_t {1} << 20);
		std::printf("4096x4096 BC desde el nivel 3: imagen %.2f MiB, mips que el juego no tiene %.2f MiB, queda %.2f MiB\n",
		            f.bytes / 1048576.0, high / 1048576.0, (f.bytes - high) / 1048576.0);
		if (high + 1024 < want || high > want + 1024) bad++;
		// La misma con una vista desde el nivel 0 (el juego la tiene entera): nada.
		if (HighLevelBytes(f, 0) != 0) bad++;
		// Escrita por la GPU: nada (su contenido solo esta en la GPU).
		f.gpu_modified = true;
		if (HighLevelBytes(f, 3) != 0) bad++;
	}
	// 2b) Cache armada con el log 20261221-125542-559 (muestra 60: comprimidas 5362 MiB ocupadas, el resto de imagenes
	// 3587 MiB, el streaming del juego 2986 MiB): 1000 texturas BC de 2048x2048 (5,33 MiB) con el juego en el nivel 1 y
	// el resto (render targets y sin comprimir) cercano. Los mips altos han de salir ~3/4 de las BC.
	{
		Totals         t;
		const uint64_t tick = 50000;
		for (int i = 0; i < 1000; ++i) {
			ImageFacts f;
			f.texture = f.block = true;
			f.levels          = 12;
			for (uint32_t l = 0; l < 12; ++l) {
				const uint64_t e = std::max<uint64_t>(2048 >> l, 4);
				f.level_bytes[l] = e * e;
				f.guest_size += f.level_bytes[l];
			}
			f.bytes    = f.guest_size;
			f.min_base = 1;
			f.max_base = 2;
			f.last_use = tick - (i % 3 == 0 ? 10 : 300);
			Add(t, f, tick);
		}
		for (int i = 0; i < 40; ++i) {
			ImageFacts f;
			f.render_target = true;
			f.bytes = f.guest_size = uint64_t {64} << 20;
			f.last_use             = tick - 1;
			Add(t, f, tick);
		}
		char line[1024];
		std::array<uint64_t, FreedCount> freed {1ull << 30, 2ull << 30, 0, 300ull << 20, 0};
		const int n = Format(line, sizeof(line), t, freed);
		std::printf("%s\n", line);
		const double bc = t.kind_bytes[KindBc] / 1048576.0, hi = t.high_min / 1048576.0;
		std::printf("log: BC %.0f MiB, mips que el juego no tiene %.0f MiB (%.1f %%), render targets %llu MiB\n", bc, hi,
		            100.0 * hi / bc, static_cast<unsigned long long>(t.kind_bytes[KindTarget] >> 20));
		if (n <= 0 || static_cast<size_t>(n) >= sizeof(line) || hi / bc < 0.74 || hi / bc > 0.76 || t.high_count != 1000 ||
		    t.high_max < t.high_min || t.kind_bytes[KindTarget] != (uint64_t {40} * 64 << 20))
			bad++;
	}
	// 2c) La linea nunca se sale del bufer, ni con todo al maximo.
	{
		Totals t;
		for (auto& b: t.kind_bytes) b = UINT64_MAX;
		for (auto& c: t.kind_count) c = UINT32_MAX;
		t.age_near = t.age_mid = t.age_old = t.vaiven = t.alias = t.unregistered = t.high_min = t.high_max = t.total = UINT64_MAX;
		t.high_count = UINT32_MAX;
		std::array<uint64_t, FreedCount> freed {};
		freed.fill(UINT64_MAX);
		char line[1024];
		std::memset(line, 'x', sizeof(line));
		const int n = Format(line, sizeof(line), t, freed);
		if (n <= 0 || std::strlen(line) >= sizeof(line)) bad++;
		std::printf("linea al maximo: %d caracteres (bufer %zu)\n", n, sizeof(line));
	}
	std::printf(bad == 0 ? "TODO BIEN: 0 fallos\n" : "FALLOS: %d\n", bad);
	return bad == 0 ? 0 : 1;
}
