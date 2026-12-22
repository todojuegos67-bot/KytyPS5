// (gc-reposo) Umbral del colector de texturas y de los buferes con otro programa ocupando la grafica al arrancar:
//   g++ -std=c++20 -O2 -I src tests/GcReposoTests.cpp -o /tmp/gr && /tmp/gr
// 1) Millones de casos: nunca por encima del presupuesto de cada momento, nunca pegado al hueco del arranque, y con la
//    grafica libre al arrancar, identico a antes. 2) El log 20261222-200949-871. Con errores metidos que tiene que cazar.
#include "local/vram-total.h"

#include <algorithm>
#include <cstdio>
#include <random>

using Reposo = uint64_t (*)(uint64_t, uint64_t);
static uint64_t Menos(uint64_t b) { return b - std::min<uint64_t>(b / 8, 1024); } // GetTotalMemoryBudget
static uint64_t Umbral(uint64_t live, uint64_t start, bool corta) { return corta ? std::min(live, start) : live; }
static uint64_t Antes(uint64_t now, uint64_t) { return now; }
static uint64_t Tarjeta(uint64_t, uint64_t card) { return card / 32 * 29 - std::min<uint64_t>(card / 32 * 29 / 8, 1024); } // baja el de una libre
static uint64_t Entera(uint64_t now, uint64_t card) { return std::max(now, card); }                                       // sin margen

static uint64_t Fallos(Reposo f, uint64_t n) {
	std::mt19937_64 r(20261222);
	uint64_t        bad = 0;
	for (uint64_t i = 0; i < n; i++) {
		const uint64_t card = (4 + r() % 29) * 1024, libre = card - card / 32 * (1 + r() % 3); // lo que da Windows sin nadie
		const uint64_t start_now = Menos(r() % 2 ? libre : r() % (libre + 1)), live = Menos(r() % 4 ? libre : r() % (libre + 1));
		const uint64_t start = f(start_now, card), t = Umbral(live, start, true);
		bool           ok    = t <= live && start >= start_now && Umbral(live, start, false) == live;
		if (start_now >= Menos(card / 32 * 29)) ok = ok && start == start_now;    // libre al arrancar: identico
		if (live <= Menos(card / 32 * 29)) ok = ok && t == live;                  // sigue a Windows, sin pegarse
		ok = ok && start <= std::max(start_now, Menos(card / 32 * 29));           // nunca mas que la tarjeta en reposo
		bad += !ok;
	}
	return bad;
}

int main() {
	int            mal  = 0;
	const uint64_t real = Fallos(VramTotal::PresupuestoReposoMb, 20'000'000);
	std::printf("real: %llu fallos de 20000000\n", (unsigned long long)real);
	mal += real != 0;
	const struct { const char* n; Reposo f; } errores[] = {{"como antes", Antes}, {"solo la tarjeta", Tarjeta}, {"sin margen", Entera}};
	for (const auto& e: errores) {
		const uint64_t b = Fallos(e.f, 200'000);
		std::printf("error metido '%s': %s\n", e.n, b != 0 ? "cazado" : "NO CAZADO");
		mal += b == 0;
	}
	// El log: Windows da 4315 al arrancar, 0 un momento y luego 6798 y 6694; KYTY_GC_BUDGET_CAP_MB 6450; el juego 5100.
	const uint64_t windows[] = {4315, 4330, 0, 7424, 6798, 6694, 6904};
	const uint64_t uso[]     = {28, 472, 1900, 2772, 5229, 4909, 5201};
	for (int i = 0; i < 7; i++) {
		const uint64_t live = std::min<uint64_t>(Menos(windows[i]), 6450);
		const uint64_t a = Umbral(live, Menos(4315), true), d = Umbral(live, VramTotal::PresupuestoReposoMb(Menos(4315), 8192), true);
		std::printf("Windows %llu, juego %llu: umbral antes %llu%s, ahora %llu%s\n", (unsigned long long)windows[i], (unsigned long long)uso[i],
		            (unsigned long long)a, uso[i] > a ? " (suelta)" : "", (unsigned long long)d, uso[i] > d ? " (suelta)" : "");
		if (i >= 3) mal += uso[i] > d || d > windows[i];
	}
	std::printf(mal == 0 ? "TODO BIEN\n" : "MAL\n");
	return mal != 0;
}
