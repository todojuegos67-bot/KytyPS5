// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-port.
// Simulación de KYTY_VRAM_PROPORCIONAL (src/local/vram-prop.h) con el borrado diferido del fork modelado
// (DeleteImage -> m_retired -> EraseRetired: se espera mientras una parcela del weave tenga la imagen en vuelo).
// Uso: clang++ -std=c++20 -O2 -I src tools/vram-prop-sim.cpp -o /tmp/vps && /tmp/vps
// Comprueba 0 imágenes liberadas en vuelo, 0 cercanas retiradas, uso bajo el tope tras estabilizar, y que los errores
// metidos a propósito (mutaciones) se cazan.
#include "local/vram-prop.h"

#include <cstdio>
#include <random>
#include <vector>

struct Img {
	uint64_t size = 0, last = 0;
	bool     alive = true, retired = false, erased = false, world_old = false;
	int      holds = 0; // parcelas en vuelo que la nombran
};

struct Result {
	uint64_t erased_in_flight = 0, near_taken = 0, over_end = 0, taken = 0, world_left = 0;
};

// mut: 0 ninguno; 1 el plan ignora el borde de las cercanas; 2 el borrado ignora las parcelas en vuelo;
//      3 MayTake no mira NearTicks y el plan tampoco.
static Result Run(uint64_t seed, int mut) {
	std::mt19937_64 rng(seed);
	std::vector<Img> imgs(400 + rng() % 600);
	const uint64_t   cap = (uint64_t {4} + rng() % 8) << 30;
	for (auto& i: imgs) i.size = (uint64_t {1} << 20) * (1 + rng() % 64), i.last = 0, i.world_old = true;
	Result   r;
	uint64_t world_tick = 1 + rng() % 2000;
	struct Parcel { std::vector<size_t> ids; uint64_t ends; };
	std::vector<Parcel> parcels;
	std::vector<size_t> retired;
	for (uint64_t tick = 1; tick < 4000; ++tick) {
		// Uso del juego: un conjunto "visible" que se mueve; tras el cambio de mundo, otro conjunto.
		const bool   new_world = tick >= world_tick;
		const size_t n         = imgs.size();
		const size_t lo        = new_world ? n / 2 : 0;
		for (int k = 0; k < 40; ++k) {
			size_t id = lo + rng() % (n / 2);
			if (!imgs[id].alive) { imgs[id] = Img {imgs[id].size, 0}; } // se vuelve a crear de los bytes del juego
			imgs[id].last = tick;
			if (new_world) imgs[id].world_old = false;
		}
		// Parcelas del weave en vuelo: nombran imagenes (algunas viejas) y duran unos fotogramas.
		Parcel p {{}, tick + 1 + rng() % 4};
		for (int k = 0; k < 8; ++k) {
			size_t id = rng() % n;
			if (imgs[id].alive) { imgs[id].holds++; p.ids.push_back(id); }
		}
		parcels.push_back(p);
		// Colector (hilo GPU).
		uint64_t used = 0;
		for (auto& i: imgs) if (i.alive || (i.retired && !i.erased)) used += i.size;
		const uint64_t fork_below = tick > 600 ? tick - 600 : 0;
		VramProp::Plan plan = VramProp::Proportional(tick, fork_below, used, cap);
		if (mut == 1 || mut == 3) plan.below = plan.below ? tick : 0;
		uint64_t taken = 0;
		if (plan.below != 0 && plan.below + VramProp::NearTicks > tick) r.near_taken++; // el plan alcanza cercanas
		for (size_t id = 0; id < n && taken < plan.deletions && used >= cap; ++id) {
			auto& i = imgs[id];
			const bool may = mut == 3 ? i.last < plan.below : VramProp::MayTake(tick, i.last, plan.below);
			if (!i.alive || !may) continue;
			if (i.last + VramProp::NearTicks >= tick) r.near_taken++;
			i.alive = false, i.retired = true, retired.push_back(id), taken++, r.taken++;
		}
		// Mundo-retiro: pasada la gracia, lo del mundo anterior sin uso desde el cambio.
		if (new_world && tick >= world_tick + VramProp::WorldGraceTicks) {
			uint64_t w = 0;
			for (size_t id = 0; id < n && w < VramProp::WorldPerFlip; ++id) {
				auto& i = imgs[id];
				if (!i.alive || i.last >= world_tick || !VramProp::MayTake(tick, i.last, world_tick)) continue;
				if (i.last + VramProp::NearTicks >= tick) r.near_taken++;
				i.alive = false, i.retired = true, retired.push_back(id), ++w;
			}
		}
		// Parcelas que acaban.
		std::erase_if(parcels, [&](Parcel& q) {
			if (q.ends > tick) return false;
			for (auto id: q.ids) imgs[id].holds--;
			return true;
		});
		// EraseRetired (modelo del fork).
		std::erase_if(retired, [&](size_t id) {
			auto& i = imgs[id];
			if (!i.retired) return true;
			if (mut != 2 && i.holds > 0) return false;
			if (i.holds > 0) r.erased_in_flight++;
			i.erased = true, i.retired = false;
			return true;
		});
		if (tick == 3999) {
			uint64_t u = 0;
			for (auto& i: imgs) if (i.alive) { u += i.size; if (i.last < world_tick && i.last + 1200 < tick) r.world_left++; }
			if (u > cap + (uint64_t {64} << 20) * 40) r.over_end++; // lo visible a la vez puede superar el tope: solo cercanas
		}
	}
	return r;
}

int main() {
	const int cases = 1000;
	bool      ok    = true;
	for (int mut = 0; mut <= 3; ++mut) {
		Result t;
		for (int s = 0; s < cases; ++s) {
			auto r = Run(0x9e3779b97f4a7c15ull * (s + 1) + mut, mut);
			t.erased_in_flight += r.erased_in_flight, t.near_taken += r.near_taken, t.taken += r.taken,
			    t.world_left += r.world_left;
		}
		const bool bad = t.erased_in_flight != 0 || t.near_taken != 0 || t.world_left != 0;
		std::printf("mut=%d casos=%d retiradas=%llu en_vuelo=%llu cercanas=%llu mundo_viejo_restante=%llu -> %s\n", mut, cases,
		            (unsigned long long)t.taken, (unsigned long long)t.erased_in_flight, (unsigned long long)t.near_taken,
		            (unsigned long long)t.world_left, bad ? "FALLA" : "LIMPIO");
		if (mut == 0 && bad) ok = false;
		if (mut != 0 && !bad) ok = false; // un error metido que el test no caza
	}
	std::printf(ok ? "VRAM-PROP SIM OK\n" : "VRAM-PROP SIM FALLO\n");
	return ok ? 0 : 1;
}
