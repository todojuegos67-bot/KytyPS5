// Traído de todojuegos67-bot/kytyps5 (GPL-2). (vram-total) Prueba y simulacion del tope de la VRAM total de la tarjeta:
//   g++ -std=c++17 -O2 -I src tests/VramTotalTests.cpp -o /tmp/vt && /tmp/vt
// 1) Millones de casos al azar contra las reglas del usuario (TOTAL juego + sistema: 4K 13 GB, 1440p 12 GB, 1080p 9,5 GB,
//    8 GB nunca > 7 GB; el juego + los demas nunca por encima del total salvo el suelo), con errores metidos a proposito
//    que la prueba tiene que cazar.
// 2) El historial real de [vram] del log 20261220-224253-683 (RTX 5080 16 GB, 4K por DSR): el tope de antes y el nuevo.
#include "local/vram-total.h"

#include <algorithm>
#include <cstdio>
#include <random>

struct Pol {
	const char* name;
	uint64_t (*def)(uint64_t);
	uint64_t (*launcher)(uint64_t, uint64_t);
	uint64_t (*others)(uint64_t, uint64_t, uint64_t, uint64_t);
	uint64_t (*limit)(uint64_t, uint64_t);
};
// Errores metidos a proposito.
static uint64_t DefSinMinimo(uint64_t c) { return c - c / 8; }                                       // pequeñas: menos de 1 GiB libre
static uint64_t LanzSinRes(uint64_t gb, uint64_t) { return VramTotal::DefaultTotalCapMb(gb * 1024); } // ignora la resolucion
static uint64_t LanzViejo(uint64_t gb, uint64_t h) { return gb >= 16 && h >= 2160 ? 14848 : VramTotal::LauncherTotalCapMb(gb, h); }
static uint64_t Lanz14(uint64_t gb, uint64_t h) { return gb >= 16 && h >= 2160 ? 14336 : VramTotal::LauncherTotalCapMb(gb, h); }
static uint64_t LanzSinTarjeta(uint64_t gb, uint64_t h) { return gb == 0 ? 0 : VramTotal::ResolutionTotalCapMb(h); } // 8 GB a 9,5
static uint64_t Lanz1080Juego(uint64_t gb, uint64_t h) { return gb >= 16 && h < 1440 ? VramTotal::DefaultTotalCapMb(gb * 1024) : VramTotal::LauncherTotalCapMb(gb, h); }
static uint64_t OtrosAlReves(uint64_t card, uint64_t ours, uint64_t heap, uint64_t budget) { return card != 0 ? ours : (budget > heap ? budget - heap : 0); }
static uint64_t OtrosSinContador(uint64_t, uint64_t, uint64_t heap, uint64_t budget) { return heap > budget ? heap - budget : 0; }
static uint64_t LimiteSinSuelo(uint64_t t, uint64_t o) { return t > o ? t - o : 0; }
static uint64_t LimiteSinOtros(uint64_t t, uint64_t) { return t; }

static uint64_t Fallos(const Pol& p, uint64_t n) {
	std::mt19937_64 r(20261220);
	uint64_t bad = 0;
	for (uint64_t i = 0; i < n; i++) {
		const uint64_t gb = 2 + r() % 31, h = (r() % 4 == 0) ? 480 + r() % 3000 : (r() % 3 == 0 ? 2160 : r() % 2 ? 1440 : 1080);
		const uint64_t card_mb = gb * 1024;
		const uint64_t lt = p.launcher(gb, h);
		const uint64_t res = h >= 2160 ? 13312 : h >= 1440 ? 12288 : 9728;
		bool ok = true;
		if (gb <= 8 && (lt == 0 || lt > 7168)) ok = false;                                      // 8 GB: nunca > 7 GB
		if (lt == 0 || lt > res) ok = false;                                                    // 4K 13, 1440p 12, 1080p 9,5 (total)
		if (gb >= 16 && lt != res) ok = false;                                                  // 16 GB o mas: exactamente esos
		if (lt + 1024 > card_mb || lt + card_mb / 8 > card_mb) ok = false;                      // siempre deja >= max(1 GiB, 1/8)
		const uint64_t dt = p.def(card_mb);
		if (dt + 1024 > card_mb || dt + card_mb / 8 > card_mb) ok = false;
		// Los demas: con contador, tarjeta - juego; sin el, tarjeta - presupuesto.
		const uint64_t ours = r() % card_mb, other_real = r() % card_mb, cnt = (r() % 3 == 0) ? 0 : ours + other_real;
		const uint64_t budget = r() % (card_mb + 1);
		const uint64_t o = p.others(cnt, ours, card_mb, budget);
		if (cnt != 0 && o != other_real) ok = false;
		if (cnt == 0 && o != (card_mb > budget ? card_mb - budget : 0)) ok = false;
		const uint64_t lim = p.limit(lt, o);
		if (lim < lt / 2) ok = false;                                                           // suelo
		if (o <= lt / 2 && lim + o != lt) ok = false;                                           // juego + sistema = total
		if (o > lt / 2 && lim != lt / 2) ok = false;
		if (lim >= lt && o != 0) ok = false;                                                    // el juego solo nunca llega al total
		if (p.limit(0, o) != 0) ok = false;                                                     // apagado = 0
		const uint64_t used = r() % card_mb;
		const uint64_t trim = VramTotal::PoolTrimMb(used, lim);
		if ((used + 64 > lim) != (trim != 0) || (trim != 0 && used + 64 - trim != lim)) ok = false;
		if (VramTotal::PoolTrimMb(used, 0) != 0) ok = false;
		bad += ok ? 0 : 1;
	}
	return bad;
}

struct Row {
	uint64_t used, budget;
	double   tick; // 'tick de la copia y copia' mayor de las dos lineas [lecturas-gpu] de esa ventana (ms/fot)
};
static const Row kLog[] = {
	{2878, 15209, 1.8},
	{4367, 15209, 0.68},
	{10306, 12473, 38.72},
	{11452, 12980, 48.97},
	{11471, 12933, 49.91},
	{11983, 12979, 52.24},
	{11627, 13000, 42.04},
	{11627, 13064, 46.88},
	{11627, 12982, 28.17},
	{11627, 12900, 53.42},
	{11467, 12922, 81.58},
	{11381, 12549, 51.18},
	{11381, 12515, 93.59},
	{11381, 12513, 79.5},
	{11355, 12520, 53.64},
	{11355, 12794, 46.26},
	{11355, 12550, 38.24},
	{11355, 12554, 45.41},
	{11355, 12555, 52.1},
	{11355, 12438, 33.09},
	{11355, 12512, 86.71},
	{11355, 12485, 93.08},
	{11355, 12473, 79.71},
	{11355, 12465, 83.05},
	{11340, 12463, 84.21},
	{11340, 12477, 89.52},
	{11340, 12474, 88.23},
	{11340, 12479, 88.72},
	{11340, 12505, 43.11},
	{11342, 12536, 8.73},
	{11598, 12932, 9.61},
	{11598, 12949, 4.53},
	{11582, 12986, 9.15},
	{11582, 12949, 2.86},
	{11582, 13046, 11.76},
	{11582, 12939, 5.63},
	{11582, 13039, 3.56},
	{11582, 12954, 2.9},
	{11544, 12937, 3.12},
	{11443, 12966, 6.58},
	{11443, 12983, 41.83},
	{11450, 12988, 53.46},
	{11450, 12960, 12.94},
	{11450, 14307, 3.15},
	{11551, 14300, 7.47},
	{11551, 13231, 21.13},
	{11551, 14308, 2.57},
	{11551, 14301, 3.39},
	{11551, 13456, 4.21},
	{11807, 14308, 2.55},
	{11807, 14308, 2.99},
	{11802, 14308, 3.03},
	{11802, 13830, 3.15},
	{11802, 13645, 2.92},
	{11699, 13670, 3.07},
	{11699, 13670, 3.1},
	{11699, 13670, 2.97},
	{11699, 13670, 2.33},
	{11800, 13661, 2.41},
	{11544, 13661, 2.67},
	{11544, 13633, 7.46},
	{11824, 13442, 7.81},
	{12080, 13232, 45.49},
	{12060, 13256, 39.54},
	{12060, 13249, 48.76},
	{12060, 13228, 40.98},
	{12060, 14322, 2.08},
	{12060, 13702, 2.6}
};

// (vram-fijo) La reserva fija del resto del PC (VramTotal::StepReserve), con errores metidos a proposito.
using StepFn = bool (*)(VramTotal::FixedReserve&, uint64_t, uint64_t);
static bool StepAlMomento(VramTotal::FixedReserve& s, uint64_t o, uint64_t) { // (lo de antes: sigue al contador)
	const uint64_t r = VramTotal::ReserveFor(o);
	const bool c = r != s.reserve;
	s.reserve = r;
	return c;
}
static bool StepNuncaSube(VramTotal::FixedReserve& s, uint64_t o, uint64_t) {
	if (s.reserve == 0) s.reserve = VramTotal::ReserveFor(o);
	return false;
}
static bool StepBajaRapido(VramTotal::FixedReserve& s, uint64_t o, uint64_t t) {
	const bool c = VramTotal::StepReserve(s, o, t);
	if (o + VramTotal::ReserveDownGap < s.reserve) { s.reserve = VramTotal::ReserveFor(o); return true; }
	return c;
}
// Fallos de una politica: (a) picos de menos de 10 s no mueven la reserva; (b) subida sostenida 12 s: la reserva cubre a
// los demas; (c) bajada: nada antes de 5 min; despues baja. Muestras cada 500 ms, como el hilo del contador.
static uint64_t FallosReserva(StepFn step, uint64_t n) {
	std::mt19937_64 r(20261221);
	uint64_t bad = 0;
	for (uint64_t i = 0; i < n; i++) {
		VramTotal::FixedReserve s;
		const uint64_t base = 500 + r() % 5000;
		uint64_t t = 0;
		for (int k = 0; k < 20; k++, t += 500) step(s, base + r() % 200, t);
		const uint64_t r0 = s.reserve;
		bool ok = r0 >= base + 200 - 1 + 0; // (cubre lo de arranque: base..base+199 + margen)
		// (a) un pico de hasta 9,5 s, luego normal
		const uint64_t spike = 500 + r() % 3000, len = 1 + r() % 19;
		for (uint64_t k = 0; k < len; k++, t += 500) step(s, base + spike, t);
		for (int k = 0; k < 10; k++, t += 500) step(s, base + r() % 200, t);
		ok = ok && s.reserve == r0;
		// (b) subida sostenida 12 s
		const uint64_t high = std::max(base + 600, r0 + 1) + r() % 3000; // (todas las muestras por encima de la reserva)
		for (int k = 0; k < 24; k++, t += 500) step(s, high + r() % 100, t);
		ok = ok && s.reserve >= high + 100 - 1;
		const uint64_t r1 = s.reserve;
		// (c) los demas bajan mucho: 4 min nada, a los 5,5 min ha bajado
		const uint64_t low = base;
		for (int k = 0; k < 480; k++, t += 500) step(s, low, t);
		ok = ok && s.reserve == r1;
		for (int k = 0; k < 180; k++, t += 500) step(s, low, t);
		ok = ok && s.reserve < r1 && s.reserve >= low;
		bad += !ok;
	}
	return bad;
}
static int PruebaReserva() {
	int fails = 0;
	const uint64_t n = 200000;
	const uint64_t b0 = FallosReserva(VramTotal::StepReserve, n);
	std::printf("[vram-fijo] reserva real: %llu fallos de %llu casos\n", (unsigned long long)b0, (unsigned long long)n);
	fails += b0 != 0;
	const struct { const char* name; StepFn f; } errs[] = {{"sigue al contador", StepAlMomento}, {"nunca sube", StepNuncaSube}, {"baja al momento", StepBajaRapido}};
	for (const auto& e: errs) {
		const uint64_t f = FallosReserva(e.f, 2000);
		std::printf("[vram-fijo] error metido '%s': %s (%llu fallos)\n", e.name, f != 0 ? "cazado" : "NO CAZADO", (unsigned long long)f);
		fails += f == 0;
	}
	// El "sistema" real del log 20261221-125542-559 (una linea cada 10 s; 20 muestras de 500 ms por linea): el tope del
	// juego antes (el mayor de 60 s) y ahora (fijo).
	const uint64_t sys[] = {3322, 3392, 3392, 3380, 3380, 3327, 3326, 3326, 4604, 4369, 4113, 5544, 3008};
	const uint64_t T = 13312;
	VramTotal::FixedReserve s;
	uint64_t t = 0, cmin = UINT64_MAX, cmax = 0, changes = 0, last = 0, omin = UINT64_MAX, omax = 0;
	uint64_t hist[13] {};
	for (size_t i = 0; i < 13; i++) {
		hist[i] = sys[i];
		for (int k = 0; k < 20; k++, t += 500) {
			VramTotal::StepReserve(s, sys[i], t);
			const uint64_t cap = VramTotal::ProcessLimit(T, s.reserve);
			if (last != 0 && cap != last) changes++;
			last = cap;
			cmin = std::min(cmin, cap);
			cmax = std::max(cmax, cap);
		}
		uint64_t peak = 0;
		for (size_t j = i >= 6 ? i - 5 : 0; j <= i; j++) peak = std::max(peak, hist[j]);
		const uint64_t old = VramTotal::ProcessLimit(T, peak);
		omin = std::min(omin, old);
		omax = std::max(omax, old);
	}
	std::printf("[vram-fijo] log 20261221-125542-559: tope del juego antes %llu-%llu MiB; ahora %llu-%llu MiB, %llu cambio(s) en 130 s\n",
	            (unsigned long long)omin, (unsigned long long)omax, (unsigned long long)cmin, (unsigned long long)cmax, (unsigned long long)changes);
	fails += changes > 1;
	// El hueco para rellenar: 10 % del tope, nunca menos de 768.
	fails += VramTotal::RefillRoomMb(9728, 768) != 972 || VramTotal::RefillRoomMb(5000, 768) != 768;
	return fails;
}

int main() {
	using namespace VramTotal;
	const Pol real {"real", DefaultTotalCapMb, LauncherTotalCapMb, Others, ProcessLimit};
	const Pol bugs[] = {
	    {"def sin minimo de 1 GiB", DefSinMinimo, LauncherTotalCapMb, Others, ProcessLimit},
	    {"lanzador sin resolucion", DefaultTotalCapMb, LanzSinRes, Others, ProcessLimit},
	    {"lanzador 4K 14,5 (viejo)", DefaultTotalCapMb, LanzViejo, Others, ProcessLimit},
	    {"lanzador 4K 14", DefaultTotalCapMb, Lanz14, Others, ProcessLimit},
	    {"lanzador sin el de la tarjeta", DefaultTotalCapMb, LanzSinTarjeta, Others, ProcessLimit},
	    {"lanzador 1080p sin 9,5", DefaultTotalCapMb, Lanz1080Juego, Others, ProcessLimit},
	    {"otros al reves", DefaultTotalCapMb, LauncherTotalCapMb, OtrosAlReves, ProcessLimit},
	    {"otros sin contador siempre", DefaultTotalCapMb, LauncherTotalCapMb, OtrosSinContador, ProcessLimit},
	    {"limite sin suelo", DefaultTotalCapMb, LauncherTotalCapMb, Others, LimiteSinSuelo},
	    {"limite sin restar el sistema", DefaultTotalCapMb, LauncherTotalCapMb, Others, LimiteSinOtros},
	};
	const uint64_t n = 3000000;
	int fails = 0;
	const uint64_t b0 = Fallos(real, n);
	std::printf("politica real: %llu fallos de %llu casos\n", (unsigned long long)b0, (unsigned long long)n);
	fails += b0 != 0;
	for (const auto& b: bugs) {
		const uint64_t f = Fallos(b, 200000);
		std::printf("error metido '%s': %s (%llu fallos)\n", b.name, f != 0 ? "cazado" : "NO CAZADO", (unsigned long long)f);
		fails += f == 0;
	}
	const struct { uint64_t gb, h, want; } fixed[] = {{16, 2160, 13312}, {16, 1440, 12288}, {16, 1080, 9728}, {24, 2160, 13312},
	                                                 {8, 2160, 7168}, {8, 1080, 7168}, {12, 1440, 10752}, {12, 1080, 9728},
	                                                 {10, 1080, 8960}, {6, 1080, 5120}};
	for (const auto& f: fixed) {
		const uint64_t got = LauncherTotalCapMb(f.gb, f.h);
		if (got != f.want) { std::printf("FALLO lanzador %llu GB %llup: %llu (quiero %llu)\n", (unsigned long long)f.gb, (unsigned long long)f.h, (unsigned long long)got, (unsigned long long)f.want); fails++; }
	}

	// 2) Simulacion con el historial del log. Tarjeta 16303 MiB (RTX 5080; sin contador en ese log: el sistema = tarjeta -
	// presupuesto). El colector de antes: el menor de 30 s de (presupuesto - min(presupuesto/8, 1 GiB)) y 14848; el nuevo,
	// ademas, 13312 (lanzador, 4K) y el total 13312 menos el sistema. El juego baja hasta su tope (lejanas y pool).
	const uint64_t H = 16303, T = LauncherTotalCapMb(16, 2160);
	const size_t   rows = sizeof(kLog) / sizeof(kLog[0]);
	uint64_t old_w[3] {}, new_w[3] {};
	double   worst_good_total = 0, best_bad_total = 1e9;
	uint64_t max_free = 0, over_after = 0, bad_rows = 0, bad_fixed = 0, min_game = UINT64_MAX, max_game = 0, min_sys = UINT64_MAX, max_sys = 0;
	for (size_t i = 0; i < rows; i++) {
		const auto&    r      = kLog[i];
		const uint64_t others = Others(0, r.used, H, r.budget);
		const uint64_t head   = std::min<uint64_t>(r.budget / 8, 1024);
		const uint64_t oldt   = std::min<uint64_t>(r.budget - head, 14848);
		const uint64_t newt   = std::min({r.budget - head, uint64_t {13312}, ProcessLimit(T, others)});
		old_w[i % 3] = oldt;
		new_w[i % 3] = newt;
		uint64_t old_trig = oldt, new_trig = newt;
		for (int k = 0; k < 3 && k <= static_cast<int>(i); k++) {
			old_trig = std::min(old_trig, old_w[k]);
			new_trig = std::min(new_trig, new_w[k]);
		}
		if (r.used < 10000) continue; // (carga del principio)
		const uint64_t total_old = r.used + others;
		const uint64_t used_new  = std::min(r.used, new_trig);
		const uint64_t total_new = used_new + others;
		const bool     bad       = r.tick >= 15.0;
		if (bad) { bad_rows++; best_bad_total = std::min<double>(best_bad_total, total_old); }
		else if (r.tick <= 5.0) worst_good_total = std::max<double>(worst_good_total, total_old);
		if (bad && total_new <= T) bad_fixed++;
		if (total_new > T) over_after++;
		max_free = std::max(max_free, r.used - used_new);
		min_game = std::min(min_game, new_trig);
		max_game = std::max(max_game, new_trig);
		min_sys  = std::min(min_sys, others);
		max_sys  = std::max(max_sys, others);
		std::printf("juego %5llu presup %5llu sistema %4llu | total antes %5llu (tope colector %5llu) -> juego %5llu total %5llu (tope juego %5llu) | lecturas %5.1f ms/fot%s\n",
		            (unsigned long long)r.used, (unsigned long long)r.budget, (unsigned long long)others, (unsigned long long)total_old,
		            (unsigned long long)old_trig, (unsigned long long)used_new, (unsigned long long)total_new, (unsigned long long)new_trig, r.tick,
		            bad ? "  <- GPU lenta" : "");
	}
	std::printf("ventanas con la GPU lenta (>=15 ms/fot): %llu; su total mas bajo %.0f MiB; el total mas alto sin problema (<=5 ms/fot) %.0f MiB\n",
	            (unsigned long long)bad_rows, best_bad_total, worst_good_total);
	std::printf("con el tope nuevo: %llu de %llu ventanas lentas quedan <= %llu MiB en total; ventanas por encima del total: %llu; "
	            "lo maximo a soltar: %llu MiB; sistema %llu-%llu MiB -> tope del juego %llu-%llu MiB\n",
	            (unsigned long long)bad_fixed, (unsigned long long)bad_rows, (unsigned long long)T, (unsigned long long)over_after,
	            (unsigned long long)max_free, (unsigned long long)min_sys, (unsigned long long)max_sys, (unsigned long long)min_game,
	            (unsigned long long)max_game);
	fails += bad_fixed != bad_rows || over_after != 0;
	fails += PruebaReserva();
	std::printf(fails == 0 ? "TODO BIEN\n" : "FALLOS: %d\n", fails);
	return fails == 0 ? 0 : 1;
}
