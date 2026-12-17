// Traído de todojuegos67-bot/kytyps5 (GPL-2). (vram8) Simulacion del tope del colector: g++ -std=c++17 -I src tests/Vram8Tests.cpp
#include "local/vram8.h"

#include <cstdio>
#include <random>

using Fn = uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t);
static uint64_t Real(uint64_t gb, uint64_t t, uint64_t b, uint64_t) { return Vram8::MergeCapMb(Vram8::CardCapMb(gb), t, b); }
// Errores metidos a proposito: la prueba los tiene que cazar.
static uint64_t Viejo(uint64_t, uint64_t t, uint64_t b, uint64_t) { // el codigo anterior: se perdia el de la tarjeta
	uint64_t c = 0;
	for (uint64_t v: {t, b}) if (v > 0) c = c == 0 ? v : (v < c ? v : c);
	return c;
}
static uint64_t Max(uint64_t gb, uint64_t t, uint64_t b, uint64_t) { uint64_t c = Vram8::CardCapMb(gb); if (t > c) c = t; if (b > c) c = b; return c; }
static uint64_t CeroGana(uint64_t gb, uint64_t t, uint64_t b, uint64_t) { return t == 0 || b == 0 ? 0 : Real(gb, t, b, 0); }

static uint64_t Fallos(Fn f, int n) {
	std::mt19937_64 r(1234);
	uint64_t bad = 0;
	for (int i = 0; i < n; i++) {
		const uint64_t gb = r() % 25, t = (r() % 3 == 0) ? 0 : (r() % 3 == 0 ? 7168 : r() % 20000);
		const uint64_t b = (r() % 2 == 0) ? 0 : (r() % 2 == 0 ? 3584 : r() % 20000);
		const uint64_t got = f(gb, t, b, 0);
		const uint64_t card = Vram8::CardCapMb(gb);
		bool ok = true;
		if (gb >= 1 && gb <= 8 && (got == 0 || got > 7168)) ok = false;                 // regla 8 GB: nunca > 7 GB
		for (uint64_t v: {card, t, b}) if (v > 0 && (got == 0 || got > v)) ok = false;    // nunca sobre ninguno
		if (got != 0 && got != card && got != t && got != b) ok = false;                 // solo uno de ellos
		if (gb >= 16 && card != gb * 768) ok = false;                                    // 16+: 3/4 de la tarjeta
		if (gb >= 16 && (card < 12288 || card > gb * 1024 - 2048)) ok = false;           // margen para FG/SR
		if (card == 0 && t == 0 && b == 0 && got != 0) ok = false;
		bad += ok ? 0 : 1;
	}
	return bad;
}

int main() {
	const int n = 2000000;
	const uint64_t real = Fallos(Real, n);
	std::printf("[vram8-sim] %d casos: fallos real=%llu\n", n, (unsigned long long)real);
	int cazados = 0;
	for (Fn f: {Viejo, Max, CeroGana}) cazados += Fallos(f, n) > 0;
	std::printf("[vram8-sim] errores metidos cazados: %d/3\n", cazados);
	return real == 0 && cazados == 3 ? 0 : 1;
}
