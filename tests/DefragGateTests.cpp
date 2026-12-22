// Traído de todojuegos67-bot/kytyps5 (GPL-2). (vram-huecos) Prueba de la puerta de compactacion del pool de los buferes
// del juego (local/defrag-gate.h):
//   g++ -std=c++17 -O2 -I src tests/DefragGateTests.cpp -o /tmp/dg && /tmp/dg
// 1) Millones de casos al azar contra las reglas (nunca por debajo de un bloque; la primera y tras una sin fruto, como la
//    puerta de antes; tras una con fruto, un bloque + 64 MiB y lo que quedo + 64 MiB; monotona en los huecos), con errores
//    metidos a proposito que la prueba tiene que cazar.
// 2) El caso del log 20261221-125542-559: tras "275 MiB of 1667 MiB free" (1 bloque liberado) los huecos de 374-462 MiB
//    no se compactaban (la de antes pedia 531); ahora si.
// 3) (mem-22) La pasada por pasos (Ritmo, Movimientos, PasoLleno, Abandona): partidas al azar con fotogramas largos,
//    rafagas de carga y cambios de 60 a 30, contra una cuenta hecha aparte; 9 errores metidos.
// La parte con VMA real de la pasada por pasos: tests/DefragPasoVmaSim.cpp.
// La parte con VMA real (bloques de 256 frente a 64, BALANCED frente a FAST): tests/DefragGateVmaSim.cpp (lavapipe).
#include "local/defrag-gate.h"

#include <cstdio>
#include <random>
#include <vector>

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

// (3) Partidas de la pasada por pasos. `error`: 0 la buena; 1-9 metidos.
struct Resultado { uint64_t fallos = 0, movs = 0, peor_ns = 0, abandonos = 0, urgentes = 0; };
static Resultado Partidas(int error, int partidas) {
	Resultado out;
	std::mt19937_64 r(22);
	for (int p = 0; p < partidas; p++) {
		Ritmo    m {};
		int64_t  ahora = 1'000'000'000, base = 16'670'000;
		uint64_t regs = r() % 1000, propios = 0;
		uint32_t cursor = 0, total = 0;
		bool     abierta = false;
		std::vector<uint64_t> tam;
		std::vector<int64_t>  coste;
		// La cuenta aparte: la media con los intervalos recortados, y las esperas.
		double   media = 0;
		uint32_t calma = 0, espera = 0, sequia = 0;
		const bool justo    = p % 16 == 0;
		int      parado = 0;
		for (int f = 0; f < 3000; f++) {
			const bool infierno = p % 8 == 0 && (justo ? f > 1000 : f / 250 % 2 == 1); // (rachas sin calma)
			if (f == 1500 && p % 5 == 0) base = 33'340'000;
			// En el infierno, todos con rafaga y uno de cada dos largo.
			const bool largo = infierno ? f % 2 == 0 : r() % 40 == 0, carga = infierno || r() % 40 == 0;
			const int64_t  dt    = base * int64_t(970 + r() % 60) / 1000 + (largo ? base : 0);
			const uint64_t altas = r() % 48 + (carga ? 60 + r() % 200 : 0);
			ahora += dt;
			regs += altas + propios;
			// Lo que tiene que dar.
			if (f == 0) calma = 0;
			else {
				if (media == 0) media = double(dt);
				const bool tarde = double(dt) > media * 1.3 + 2;
				media += ((tarde ? media * 1.3 : double(dt)) - media) / 16;
				calma = tarde || altas > RafagaRegistros ? 0 : calma + 1;
			}
			if (error == 1) { const auto u = m.ultimo_ns; Fotograma(m, u != 0 ? u + 16'670'000 : ahora, regs, propios); m.ultimo_ns = ahora; }
			else if (error == 2) Fotograma(m, ahora, m.registros, 0);
			else if (error == 3) Fotograma(m, ahora, regs, 0);
			else Fotograma(m, ahora, regs, propios);
			if (error == 3) m.registros = regs;
			if (error == 2) m.registros = regs;
			propios = 0;
			const bool pendiente = abierta || f % 700 < 500;
			if (!pendiente) continue;
			uint32_t tope = Movimientos(m, abierta, justo);
			if (error == 4 && tope == 0) tope = 1;
			const bool buena = calma >= (abierta ? 1u : CalmaInicio);
			if (buena) espera = sequia = 0; else { espera++; sequia++; }
			const bool     urge = !buena && justo && sequia >= EsperaUrgente;
			const uint32_t debe = buena ? PasoMovimientos : (urge ? PasoUrgente : 0);
			if (urge) espera = 0;
			if (tope != debe) out.fallos++;
			if (tope == PasoUrgente) out.urgentes++;
			if (tope == 0) {
				const bool deja = abierta && error != 5 && Abandona(m);
				if (abierta && deja != (espera >= EsperaMaxima)) out.fallos++;
				if (abierta && deja) { abierta = false; espera = 0; out.abandonos++; }
				parado = abierta ? parado + 1 : 0;
				if (parado > int(EsperaMaxima)) { out.fallos++; break; }
				continue;
			}
			parado = 0;
			if (!abierta) {
				abierta = true; cursor = 0; total = 1 + uint32_t(r() % PassAllocations);
				tam.clear(); coste.clear();
				for (uint32_t i = 0; i < total; i++) {
					tam.push_back(r() % 10 == 0 ? r() % (32 * MiB) + 1 : r() % MiB + 1);
					coste.push_back(int64_t(r() % 20 == 0 ? 200'000 + r() % 400'000 : 5'000 + r() % 30'000));
				}
			}
			uint32_t hechos = 0; uint64_t movidos = 0; int64_t gastado = 50'000;
			for (; cursor < total; cursor++) {
				bool lleno = PasoLleno(hechos, movidos, tam[cursor], gastado, tope);
				if (error == 6) lleno = PasoLleno(hechos, movidos, tam[cursor], 0, tope);
				if (error == 7) lleno = PasoLleno(hechos, 0, 0, gastado, tope);
				if (error == 8) lleno = PasoLleno(hechos, movidos, tam[cursor], gastado, UINT32_MAX);
				if (error == 9) lleno = hechos == 0 ? tam[cursor] > PasoBytes : lleno; // (uno grande no pasaria nunca)
				if (lleno) break;
				// Nunca otro pasado el tiempo, los bytes o la cuenta.
				if (hechos != 0 && (gastado >= PasoNs || movidos + tam[cursor] > PasoBytes || hechos >= tope)) out.fallos++;
				hechos++; movidos += tam[cursor]; gastado += coste[cursor]; propios += 2;
			}
			if (hechos == 0) out.fallos++; // (siempre avanza)
			out.movs += hechos;
			out.peor_ns = out.peor_ns > uint64_t(gastado) ? out.peor_ns : uint64_t(gastado);
			if (cursor == total) abierta = false;
		}
	}
	return out;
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
	const auto paso = Partidas(0, 4000);
	std::printf("por pasos: %llu fallos, %llu movimientos, peor fotograma %.2f ms (movimientos de hasta 0,60), %llu pasadas cerradas a "
	            "medias, %llu urgentes\n",
	            (unsigned long long)paso.fallos, (unsigned long long)paso.movs, double(paso.peor_ns) / 1e6, (unsigned long long)paso.abandonos,
	            (unsigned long long)paso.urgentes);
	if (paso.fallos != 0 || paso.movs == 0 || paso.abandonos == 0 || paso.urgentes == 0 || paso.peor_ns > uint64_t(PasoNs) + 600'000) ko++;
	const char* que[] = {"", "no mira si va tarde", "no mira la rafaga", "cuenta las suyas como rafaga", "siempre mueve uno", "no la cierra nunca",
	                     "sin tope de tiempo", "sin tope de bytes", "sin tope de movimientos", "uno grande no pasa"};
	for (int e = 1; e <= 9; e++) {
		const auto f = Partidas(e, 200);
		std::printf("error metido '%s': %llu fallos (%s)\n", que[e], (unsigned long long)f.fallos, f.fallos != 0 ? "cazado" : "NO CAZADO");
		if (f.fallos == 0) ko++;
	}
	std::printf("%s\n", ko == 0 ? "TODO BIEN (0 errores, todos los errores metidos cazados)" : "FALLA");
	return ko == 0 ? 0 : 1;
}
