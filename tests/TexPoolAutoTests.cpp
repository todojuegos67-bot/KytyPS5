// Traído de todojuegos67-bot/kytyps5 (GPL-2). (texpool-auto) Simulacion del pool de streaming del juego en marcha:
//   g++ -std=c++17 -O2 -I src tests/TexPoolAutoTests.cpp -o /tmp/tp && /tmp/tp
// Modelo del juego (Ghidra FUN_00bc9d80): el streaming quiere W MiB (lo que pide la escena), de los que N son de cerca
// (lo que la pasada 1 no puede quitar sin emborronar). Con pool P el streaming se queda en min(W, P); si P < N, la pasada
// 2 emborrona (cuenta como fallo). Video del juego = resto + streaming * k (no todo lo que el juego tiene esta subido).
// Reglas: nunca por debajo del minimo, sin vaiven (cambios acotados), y si cabe, el juego acaba en su tope.
#include "local/texpool-auto.h"

#include <cstdio>
#include <random>

int main() {
	std::mt19937_64 r(21);
	int             fails = 0;
	uint64_t        cases = 0, over_end = 0, blur = 0, ups_downs = 0;
	for (int c = 0; c < 200000; c++) {
		const uint64_t h      = (r() % 3 == 0) ? 2160 : (r() % 2 ? 1440 : 1080);
		const int64_t  floor  = TexPoolAuto::FloorMb(h);
		const int64_t  top    = (r() % 4 == 0) ? 2048 : 8192;
		const int64_t  near   = 1000 + static_cast<int64_t>(r() % 2000); // de cerca, en MiB de streaming
		const int64_t  want   = near + static_cast<int64_t>(r() % 4000);
		const double   k      = 0.6 + (r() % 50) / 100.0;
		const int64_t  rest   = 4000 + static_cast<int64_t>(r() % 5000);
		const int64_t  limit  = 7000 + static_cast<int64_t>(r() % 5000);
		int64_t        pool   = top, last = pool;
		int            flips  = 0;
		bool           blurry = false;
		for (int step = 0; step < 400; step++) {
			const int64_t used = std::min(want, pool);
			const int64_t vram = rest + static_cast<int64_t>(used * k);
			const int64_t next = TexPoolAuto::Next(pool, used, vram - limit, floor, top);
			if (next < std::min(floor, top) || next > top) { fails++; break; }
			const int now = (next > pool) - (next < pool), before = (pool > last) - (pool < last);
			if (now != 0 && before != 0 && now != before) flips++;
			last = pool;
			pool = next;
			if (pool < near && pool < want) blurry = true;
		}
		cases++;
		const int64_t used = std::min(want, pool), vram = rest + static_cast<int64_t>(used * k);
		// Si el juego cabe en el tope bajando el pool hasta el minimo, debe acabar a no mas de 128 MiB de su tope.
		const bool fits = rest + static_cast<int64_t>(std::min(want, std::min(floor, top)) * k) <= limit - TexPoolAuto::OverMb;
		if (fits && vram > limit + TexPoolAuto::OverMb) over_end++;
		if (blurry && near <= std::min(floor, top)) blur++; // (emborronaria con un minimo que ya cubre lo de cerca: fallo)
		if (flips > 4) ups_downs++;
	}
	std::printf("casos %llu: fuera del tope al final (pudiendo caber) %llu, borrosas con minimo suficiente %llu, vaiven (>4 cambios de "
	            "sentido) %llu, limites rotos %d\n",
	            (unsigned long long)cases, (unsigned long long)over_end, (unsigned long long)blur, (unsigned long long)ups_downs, fails);
	fails += over_end != 0 || blur != 0 || ups_downs != 0;
	// Errores metidos a proposito (tienen que fallar): sin minimo; sube sin holgura (vaiven).
	{
		uint64_t bad = 0;
		for (int c = 0; c < 2000; c++) {
			int64_t pool = 8192;
			for (int s = 0; s < 100; s++) pool = std::max<int64_t>(0, std::min(pool, int64_t {3000}) - 256); // sin minimo
			bad += pool < TexPoolAuto::FloorMb(2160);
		}
		std::printf("error metido 'sin minimo': %s\n", bad ? "cazado" : "NO CAZADO");
		fails += bad == 0;
	}
	{
		int64_t pool = 4096, last = pool;
		int     flips = 0;
		for (int s = 0; s < 400; s++) {
			const int64_t used = std::min<int64_t>(5000, pool), vram = 6000 + used;
			const int64_t over = vram - 10000;
			const int64_t next = over > 0 ? pool - 256 : pool + 256; // sin banda de holgura
			const int now = (next > pool) - (next < pool), before = (pool > last) - (pool < last);
			if (now != 0 && before != 0 && now != before) flips++;
			last = pool;
			pool = next;
		}
		std::printf("error metido 'sin banda de holgura': %s (%d cambios de sentido)\n", flips > 4 ? "cazado" : "NO CAZADO", flips);
		fails += flips <= 4;
	}
	std::printf(fails == 0 ? "TODO BIEN\n" : "FALLOS: %d\n", fails);
	return fails == 0 ? 0 : 1;
}
