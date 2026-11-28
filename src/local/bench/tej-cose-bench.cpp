// Banco offline (tej-cose, KYTY_TEJ=4 paso B): coste en el hilo de render del camino de cose por paquete de 64 draws.
// Modela lo que hace TejCose::Try en el render: comprobaciones (estado de ~12 imagenes, sets anotados, F2p con pocos
// efectos), pre-pasada de la lista por el dispatcher de descarte (parseo + hash por llamada, como el stub) y la grabacion
// real por el dispatcher de grabacion (copia de cada llamada/paquete al anillo de 64 KiB de la cola de grabacion, como
// Stream::Enqueue/Writer). NO mide el driver: eso lo hace el hilo de grabacion, fuera del render (igual que hoy).
// Lista sintetica con la forma de la del trabajador: por draw @draw (3 palabras) + paquete de draw (cabecera 4 + ~3
// segmentos de 96..256 bytes) y cada 8 draws un bind de pipeline + push constants de 128 bytes + estado dinamico.
// g++ -O2 -std=c++20 tej-cose-bench.cpp && ./a.out
#include <x86intrin.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

static uint64_t Mix(uint64_t h, uint64_t v) { h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); return h * 0x100000001b3ull; }
enum : uint32_t { KDraw = 1, KPacket = 2, KCall = 3 };
struct Sink { // la cola de grabacion: trozos de 64 KiB, cada comando = cabecera + copia de sus argumentos
	std::vector<uint8_t> chunk = std::vector<uint8_t>(64 * 1024);
	size_t used = 0; uint64_t cmds = 0;
	void Put(const void* p, size_t n) {
		const size_t need = (n + 24 + 15) & ~size_t {15};
		if (used + need > chunk.size()) used = 0; // (otro trozo)
		std::memcpy(chunk.data() + used + 24, p, n);
		used += need, ++cmds;
	}
};
int main() {
	std::mt19937_64 rng(7);
	std::vector<uint64_t> cap;
	constexpr int Draws = 64;
	for (int d = 0; d < Draws; ++d) {
		cap.insert(cap.end(), {KDraw, 1, uint64_t(d) << 8});
		if (d % 8 == 0) {
			cap.insert(cap.end(), {KCall, 3, 0, 0x1234, 0}); // bind pipeline
			cap.push_back(KCall), cap.push_back(18);
			for (int i = 0; i < 18; ++i) cap.push_back(rng()); // push 128 bytes + layout/stages/offset
			for (int k = 0; k < 4; ++k) cap.insert(cap.end(), {KCall, 2, rng(), rng()}); // estado dinamico
		}
		const size_t hdr = cap.size();
		cap.insert(cap.end(), {KPacket, 0, 0xdeadbeef, 3});
		for (int s = 0; s < 3; ++s) {
			const uint64_t bytes = 96 + rng() % 160;
			cap.push_back(bytes);
			for (uint64_t w = 0; w < (bytes + 7) / 8; ++w) cap.push_back(rng());
		}
		cap[hdr + 1] = cap.size() - hdr - 2;
	}
	std::vector<uint64_t> sets(40), bound(8);
	for (auto& s : sets) s = rng();
	for (size_t i = 0; i < bound.size(); ++i) bound[i] = sets[(i * 5) % sets.size()];
	struct Img { uint32_t layout, access, stage, guest; std::vector<uint32_t> sub; };
	std::vector<Img> mine(12), theirs(12);
	for (int i = 0; i < 12; ++i) mine[i] = theirs[i] = {uint32_t(i), 2, 3, 1, std::vector<uint32_t>(i % 3 ? 0 : 6, 5)};
	Sink sink;
	constexpr int Reps = 20000;
	uint64_t chk = 0, pre = 0, real = 0, hsum = 0;
	for (int r = 0; r < Reps; ++r) {
		uint64_t t0 = __rdtsc();
		bool ok = true; // comprobaciones
		for (int i = 0; i < 12; ++i) ok &= mine[i].layout == theirs[i].layout && mine[i].access == theirs[i].access &&
		                                     mine[i].stage == theirs[i].stage && mine[i].sub == theirs[i].sub;
		for (auto b : bound) ok &= std::find(sets.begin(), sets.end(), b) != sets.end();
		uint64_t t1 = __rdtsc();
		uint64_t h = 0; // pre-pasada (stub: parseo + hash por llamada)
		for (const uint64_t *p = cap.data(), *e = p + cap.size(); p < e;) {
			const uint64_t n = p[1];
			for (uint64_t i = 0; i < std::min<uint64_t>(n, 6); ++i) h = Mix(h, p[2 + i]);
			p += 2 + n;
		}
		uint64_t t2 = __rdtsc();
		for (const uint64_t *p = cap.data(), *e = p + cap.size(); p < e;) { // grabacion real: copia a la cola
			const uint64_t n = p[1];
			if (p[0] != KDraw) sink.Put(p + 2, n * 8);
			p += 2 + n;
		}
		uint64_t t3 = __rdtsc();
		chk += t1 - t0, pre += t2 - t1, real += t3 - t2, hsum += h + ok;
	}
	const auto c0 = std::chrono::steady_clock::now(); const uint64_t r0 = __rdtsc();
	while (std::chrono::steady_clock::now() - c0 < std::chrono::milliseconds(50)) {}
	const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - c0).count() / double(__rdtsc() - r0);
	const double per = ns / Reps / Draws;
	std::printf("lista %zu palabras/pk | por draw: comprobar %.3f us, pre-pasada %.3f us, grabar %.3f us, TOTAL %.3f us/draw"
	            " (%.1f us/paquete) | (chk %llu, %llu cmds)\n",
	            cap.size(), chk * per / 1e3, pre * per / 1e3, real * per / 1e3, (chk + pre + real) * per / 1e3,
	            (chk + pre + real) * ns / Reps / 1e3, (unsigned long long)(hsum & 1), (unsigned long long)sink.cmds);
}
