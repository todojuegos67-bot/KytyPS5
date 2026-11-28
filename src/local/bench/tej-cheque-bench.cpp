// Banco offline (tej-cheque, KYTY_TEJ=4 paso B): coste de COMPROBAR un paquete candidato en el hilo de render con las
// tablas de epocas (tej-epoca.h), con los tamanos reales del log 20261128-195107: 36 paquetes/fot, ~60 draws/paquete,
// ~3200 efectos del render/fot. Por paquete: apuntar los efectos nuevos (parte proporcional), contrastar sus cubos
// (imagenes, lecturas, copias, buffers, sets), estado de ~12 imagenes bajo su cerrojo y RenderingWith (comparacion de
// ~24 palabras). Ademas comprueba que NO hay falsos negativos frente a la interseccion exacta (seguridad).
// FALLA (codigo 1) si la comprobacion pasa de 5 us/paquete o si hay un solo falso negativo.
// g++ -O2 -std=c++20 -I../.. tej-cheque-bench.cpp && ./a.out
#include <x86intrin.h>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <random>

#include "local/tej-epoca.h"

using namespace TejEpoca;
struct Rg {
	uint64_t b, e;
};
struct Eff {
	int      kind;
	uint64_t a, n;
};
struct Img {
	std::mutex m;
	uint32_t   layout = 2, access = 0x100, guest = 1;
	uint64_t   stage = 0x400;
};

int main() {
	std::mt19937_64 rng(11);
	constexpr int   Frames = 300, PkF = 36, EffF = 3200, Imgs = 12;
	const uint64_t  heap   = 0x200000000ull; // 4 GiB de espacio guest
	const auto      small  = [&] { return heap + (rng() % (1ull << 32)) / 16 * 16; };
	// paquetes: rangos como los del trabajador
	std::vector<Pk>               pk(PkF);
	std::vector<std::vector<Rg>> ph(PkF), pg(PkF), pb(PkF);
	std::vector<std::vector<uint64_t>> psets(PkF);
	for (int i = 0; i < PkF; ++i) {
		auto& g = pk[i];
		for (int k = 0; k < 15; ++k) { // imagenes 1..16 MiB
			const uint64_t b = heap + (rng() % 4096) * (1ull << 20);
			const Rg r {b, b + (1ull << 20) * (1 + rng() % 16)};
			ph[i].push_back(r), g.lh.Add(r.b, r.e);
		}
		for (int k = 0; k < 60; ++k) { // lecturas limpias
			const uint64_t b = small();
			const Rg r {b, b + 16 + rng() % 512};
			ph[i].push_back(r), pg[i].push_back(r), g.lh.Add(r.b, r.e), g.lg.Add(r.b, r.e);
		}
		for (int k = 0; k < 2; ++k) {
			const uint64_t b = small();
			const Rg r {b, b + 4096};
			pg[i].push_back(r), g.lg.Add(r.b, r.e);
		}
		for (int k = 0; k < 120; ++k) { // buffers
			const uint64_t b = small();
			const Rg r {b, b + 256 + rng() % 65536};
			pb[i].push_back(r), g.lb.Add(r.b, r.e);
		}
		for (int k = 0; k < 60; ++k) {
			const uint64_t s = rng() | 1;
			psets[i].push_back(s), g.sets.push_back(static_cast<uint16_t>(H(s, SetBits)));
		}
		g.lh.Finish(), g.lg.Finish(), g.lb.Finish();
		std::sort(g.sets.begin(), g.sets.end());
		g.sets.erase(std::unique(g.sets.begin(), g.sets.end()), g.sets.end());
		g.sset = psets[i];
		std::sort(g.sset.begin(), g.sset.end());
		g.ok = true;
	}
	// destinos del render: anillo de constantes de 2 MiB y 40 destinos GPU, fuera de lo que leen los paquetes salvo
	// 1 de cada 8 paquetes, que lee una constante del anillo (solape real: debe ir al recorrido completo)
	const uint64_t ring = heap + (1ull << 33);
	uint64_t       gdst[40];
	for (auto& d: gdst) d = heap + (1ull << 34) + (rng() % 1024) * (1ull << 25);
	for (int i = 0; i < PkF; i += 8) {
		const Rg r {ring + 4096, ring + 4096 + 256};
		ph[i].push_back(r), pg[i].push_back(r), pk[i].lh.Add(r.b, r.e), pk[i].lg.Add(r.b, r.e);
		pk[i].lh.Finish(), pk[i].lg.Finish();
	}
	std::vector<Img> img(Imgs);
	uint64_t rs_cur[24], rs_w[24];
	for (int k = 0; k < 24; ++k) rs_cur[k] = rs_w[k] = rng();

	static State st;
	std::vector<Eff> log;
	log.reserve(size_t(Frames) * EffF);
	uint64_t ticks = 0, ns_total = 0, checks = 0, fneg = 0, fpos = 0, hits = 0, sink = 0;
	const auto ov = [](const std::vector<Rg>& v, uint64_t a, uint64_t n) {
		for (const auto& r: v)
			if (a < r.e && r.b < a + n) return true;
		return false;
	};
	uint64_t base = 0; // inicio del registro vivo (el render poda a 32 DCB: ~1 fotograma atras)
	for (int f = 0; f < Frames; ++f) {
		const uint64_t from = log.size(); // la DCB del trabajador empieza con el fotograma
		for (int i = 0; i < PkF; ++i) {
			// efectos del render entre paquetes (EffF por fotograma)
			for (int k = 0; k < EffF / PkF; ++k) {
				const uint64_t x = rng() % 100;
				// (forma real: las escrituras CPU del render van a anillos de constantes, las GPU a ~40 destinos fijos)
				if (x < 70) log.push_back({1, ring + (rng() % (2ull << 20)) / 16 * 16, 16 + rng() % 256}); // WRITE_DATA
				else if (x < 95) log.push_back({0, gdst[rng() % 40], (1ull << 16) << (rng() % 10)});         // GPU 64 KiB..32 MiB
				else log.push_back({2, rng() | 1, 0});                                            // set retirado
			}
			const auto t0 = std::chrono::steady_clock::now();
			const uint64_t c0 = __rdtsc();
			// 1) apuntar efectos nuevos
			st.Prepare(base, log.size());
			for (; st.scan < log.size(); ++st.scan) st.Feed(st.scan, log[st.scan].kind, log[st.scan].a, log[st.scan].n);
			// 2) contraste por epocas
			const auto ck = st.Check(pk[i], from);
			// 3) estado de imagen (cerrojo + 4 campos) y 4) RenderingWith
			bool same = true;
			for (auto& im: img) {
				std::lock_guard l(im.m);
				same &= im.layout == 2 && im.access == 0x100 && im.stage == 0x400 && im.guest == 1;
			}
			same &= std::memcmp(rs_cur, rs_w, sizeof(rs_cur)) == 0;
			ticks += __rdtsc() - c0;
			ns_total += std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count();
			sink += same + ck.hit_h + ck.hit_g + ck.hit_b + ck.hit_s;
			++checks;
			// seguridad: interseccion exacta (fuera del tiempo)
			bool eh = false, eg = false, eb = false, es = false;
			for (uint64_t j = from; j < log.size(); ++j) {
				const auto& e = log[j];
				if (e.kind == 1) eh |= ov(ph[i], e.a, e.n), eb |= ov(pb[i], e.a, e.n);
				else if (e.kind == 0) eg |= ov(pg[i], e.a, e.n);
				else es |= std::find(psets[i].begin(), psets[i].end(), e.a) != psets[i].end();
			}
			if ((eh && !ck.hit_h) || (eg && !ck.hit_g) || (eb && !ck.hit_b) || (es && !ck.hit_s)) ++fneg;
			hits += ck.hit_h || ck.hit_g || ck.hit_s;
			fpos += (ck.hit_h && !eh) || (ck.hit_g && !eg) || (ck.hit_s && !es);
		}
		base = from;
	}
	const double us = double(ns_total) / 1e3 / double(checks);
	std::printf("tej-cheque: %llu paquetes, %.2f us/paquete (objetivo <= 5), %.0f ticks/paquete, falsos negativos %llu,"
	            " al recorrido completo %.1f %% (falsos positivos %.1f %%)%.0llu\n",
	            (unsigned long long)checks, us, double(ticks) / double(checks), (unsigned long long)fneg,
	            100.0 * double(hits) / double(checks), 100.0 * double(fpos) / double(checks), (unsigned long long)(sink & 0));
	if (fneg != 0) return std::printf("FALLA: falso negativo\n"), 1;
	if (us > 5.0) return std::printf("FALLA: comprobacion > 5 us/paquete\n"), 1;
	std::printf("OK\n");
	return 0;
}
