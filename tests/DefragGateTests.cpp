// Traído de todojuegos67-bot/kytyps5 (GPL-2). (vram-huecos) Prueba de la puerta de compactacion del pool de los buferes
// del juego (local/defrag-gate.h):
//   g++ -std=c++17 -O2 -I src tests/DefragGateTests.cpp -o /tmp/dg && /tmp/dg
// 1) Millones de casos al azar contra las reglas (nunca por debajo de un bloque; la primera y tras una sin fruto, como la
//    puerta de antes; tras una con fruto, un bloque + 64 MiB y lo que quedo + 64 MiB; monotona en los huecos), con errores
//    metidos a proposito que la prueba tiene que cazar.
// 2) El caso del log 20261221-125542-559: tras "275 MiB of 1667 MiB free" (1 bloque liberado) los huecos de 374-462 MiB
//    no se compactaban (la de antes pedia 531); ahora si.
// La parte con VMA real (bloques de 256 frente a 64, BALANCED frente a FAST): tests/DefragGateVmaSim.cpp (lavapipe).
#include "local/defrag-gate.h"

#include <cstdio>
#include <random>

using namespace DefragGate;
using Gate = bool (*)(const State&, uint64_t, uint64_t);

static bool Buena(const State& s, uint64_t f, uint64_t b) { return ShouldStart(s, f, b); }
// Errores metidos a proposito.
static bool SinFruto(const State& s, uint64_t f, uint64_t b) { State t = s; t.fruitless = false; return ShouldStart(t, f, b); }
static bool SinResto(const State& s, uint64_t f, uint64_t b) { State t = s; t.free_after = 0; return ShouldStart(t, f, b); }
static bool Siempre(const State&, uint64_t, uint64_t) { return true; }
static bool SinMargen(const State& s, uint64_t f, uint64_t b) {
	if (f < b) return false;
	if (!s.ran) return true;
	if (s.fruitless) return f >= b + s.free_after;
	return f >= (b > s.free_after ? b : s.free_after);
}
static bool Vieja(const State& s, uint64_t f, uint64_t) { return OldShouldStart(s.free_after, f); }
static bool MedioBloque(const State& s, uint64_t f, uint64_t b) { return ShouldStart(s, f, b / 2); }

static uint64_t Fallos(Gate g, uint64_t n) {
	std::mt19937_64 r(20261221);
	uint64_t bad = 0;
	for (uint64_t i = 0; i < n; i++) {
		const uint64_t b    = (r() % 2 ? 64 : 256) * MiB;
		State          s {};
		s.ran        = r() % 4 != 0;
		s.fruitless  = s.ran && r() % 3 == 0;
		s.free_after = s.ran ? (r() % 600) * MiB + r() % MiB : 0;
		const uint64_t f = (r() % 1200) * MiB + r() % MiB;
		const bool     got = g(s, f, b);
		bool           want;
		if (f < b) want = false;
		else if (!s.ran) want = true;
		else if (s.fruitless) want = f >= b + s.free_after;
		else want = f >= b + Margin && f >= s.free_after + Margin;
		// Monotona: con mas huecos nunca deja de empezar.
		const bool mono = !got || g(s, f + (r() % 256) * MiB, b);
		if (got != want || !mono) bad++;
	}
	return bad;
}

int main() {
	const uint64_t n  = 4000000;
	int            ko = 0;
	const uint64_t buena = Fallos(Buena, n);
	std::printf("puerta nueva: %llu fallos en %llu casos\n", (unsigned long long)buena, (unsigned long long)n);
	if (buena != 0) ko++;
	struct E { const char* n; Gate g; } errores[] = {{"ignora la sin fruto", SinFruto}, {"ignora lo que quedo", SinResto},
	                                                {"siempre", Siempre}, {"sin margen", SinMargen}, {"la vieja", Vieja},
	                                                {"medio bloque", MedioBloque}};
	for (const auto& e: errores) {
		const uint64_t f = Fallos(e.g, n / 8);
		std::printf("error metido '%s': %llu fallos (%s)\n", e.n, (unsigned long long)f, f != 0 ? "cazado" : "NO CAZADO");
		if (f == 0) ko++;
	}
	// El log: bloques de 256, la compactacion libero 1 bloque y dejo 275 MiB; luego huecos 374-462.
	State s {};
	Finished(s, 275 * MiB, 1, 256 * MiB);
	bool log_ok = true;
	for (uint64_t h: {374, 418, 462}) {
		const bool vieja = OldShouldStart(s.free_after, h * MiB), nueva = ShouldStart(s, h * MiB, 256 * MiB);
		std::printf("log: huecos %llu MiB tras dejar 275: antes %s, ahora %s\n", (unsigned long long)h, vieja ? "compacta" : "NO compacta",
		            nueva ? "compacta" : "NO compacta");
		log_ok = log_ok && !vieja && nueva;
	}
	// Bloques de 64: tras dejar 90 MiB, empieza en 154 y no en 153.
	State t {};
	Finished(t, 90 * MiB, 2, 128 * MiB);
	log_ok = log_ok && ShouldStart(t, 154 * MiB, 64 * MiB) && !ShouldStart(t, 153 * MiB, 64 * MiB);
	// Tras una sin fruto con 90 MiB: hasta 154 (64 + 90) como la vieja.
	Finished(t, 90 * MiB, 0);
	log_ok = log_ok && ShouldStart(t, 154 * MiB, 64 * MiB) && !ShouldStart(t, 153 * MiB, 64 * MiB) && t.fruitless_n == 1 && t.runs == 2 &&
	         t.freed_bytes == 128 * MiB;
	if (!log_ok) ko++;
	std::printf("%s\n", ko == 0 ? "TODO BIEN (0 errores, todos los errores metidos cazados)" : "FALLA");
	return ko == 0 ? 0 : 1;
}
