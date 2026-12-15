// Simulacion del anillo de la caja negra (blackBoxCore.h), el mismo codigo que el emulador.
// clang++ -std=c++20 -O2 -pthread -I../../src sim_anillo.cpp -o sim_anillo && ./sim_anillo [fotogramas]
// Comprueba, con millones de fotogramas sinteticos:
//  1) que no se pierde ningun evento sospechoso (distinto por fotograma) de los ultimos 3 s;
//  2) que un volcado (F10) en cualquier momento, tambien a mitad de fotograma y con el productor
//     escribiendo, nunca devuelve un evento a medias ni le falta uno ya completo de la ventana;
//  3) que la memoria esta acotada (tamano fijo, no crece con los fotogramas);
//  4) con 4 productores a la vez: ninguna lectura rota.
#include "graphics/host_gpu/renderer/blackBoxCore.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <random>
#include <thread>
#include <unordered_set>
#include <vector>

using namespace Kyty::BlackBoxCore;
using RingT   = Ring<17>;
using TotalsT = Totals<16>;

static uint64_t Mix(uint64_t x) {
	x ^= x >> 31; x *= 0x7fb5d329728ea185ull; x ^= x >> 27; x *= 0x81dadef823b2c3d5ull; x ^= x >> 33;
	return x;
}
// Contenido verificable de un evento a partir de (fotograma, n de caso).
static Event Make(uint32_t frame, uint32_t k, uint32_t reason, uint64_t a, uint64_t b) {
	Event e;
	e.a = a; e.b = b; e.frame = frame; e.reason = static_cast<uint8_t>(reason);
	e.pass  = Mix(a ^ b ^ reason);
	e.extra = static_cast<uint32_t>(Mix(e.pass + 7));
	e.rect[0] = static_cast<uint16_t>(e.pass); e.rect[1] = static_cast<uint16_t>(e.pass >> 16);
	e.rect[2] = static_cast<uint16_t>(e.pass >> 32); e.rect[3] = static_cast<uint16_t>(e.pass >> 48);
	e.kind = static_cast<uint8_t>(k & 1u);
	return e;
}
static bool Check(const Event& e) {
	const uint64_t pass = Mix(e.a ^ e.b ^ e.reason);
	return e.pass == pass && e.extra == static_cast<uint32_t>(Mix(pass + 7)) &&
	       e.rect[0] == static_cast<uint16_t>(pass) && e.rect[3] == static_cast<uint16_t>(pass >> 48);
}

int main(int argc, char** argv) {
	const uint32_t frames = argc > 1 ? static_cast<uint32_t>(std::atoi(argv[1])) : 3000000u;
	uint64_t       errors = 0;
	auto ring   = std::make_unique<RingT>();
	auto totals = std::make_unique<TotalsT>();
	auto clock  = std::make_unique<FrameClock>();
	std::printf("memoria fija: anillo %zu B (%llu eventos), totales %zu B, reloj %zu B\n", sizeof(RingT),
	            static_cast<unsigned long long>(RingT::Capacity), sizeof(TotalsT), sizeof(FrameClock));

	// Productor: fotogramas a 30-240 fps; cada fotograma 0-400 casos sospechosos de un repertorio
	// de shaders (muchas repeticiones del mismo), rafagas de 4000 algunos fotogramas.
	std::atomic<uint64_t> completed {0};   // eventos ya escritos del todo
	std::atomic<uint32_t> cur_frame {0};
	std::atomic<bool>     done {false};
	// Para comprobar la ventana: por fotograma, los casos distintos esperados (se guardan los de
	// los ultimos 4096 fotogramas).
	std::vector<std::vector<uint64_t>> expected(4096);
	std::vector<uint64_t>              frame_ms(4096);
	std::atomic<uint64_t> dumps {0}, dump_events {0}, window_checks {0};

	std::thread dumper([&] {
		std::mt19937_64 rng(12345);
		while (!done.load(std::memory_order_acquire)) {
			// F10 en cualquier momento: lee todo el anillo con el productor escribiendo.
			const uint64_t c0 = completed.load(std::memory_order_acquire);
			std::vector<std::pair<uint64_t, Event>> got;
			const uint64_t h0  = ring->Head();
			const uint64_t low = h0 > RingT::Capacity ? h0 - RingT::Capacity : 0;
			for (uint64_t i = h0; i > low; i--) {
				Event e;
				if (ring->Read(i - 1, e)) {
					if (!Check(e)) errors++, std::printf("ERROR: evento roto %llu\n", (unsigned long long)(i - 1));
					got.emplace_back(i - 1, e);
				}
			}
			const uint64_t h1 = ring->Head();
			// Los completos antes de empezar y no sobrescritos durante la lectura deben estar todos.
			const uint64_t safe_low = h1 > RingT::Capacity ? h1 - RingT::Capacity : 0;
			std::unordered_set<uint64_t> have;
			for (auto& g: got) have.insert(g.first);
			for (uint64_t i = std::max(safe_low, low); i < c0; i++) {
				if (!have.count(i)) {
					errors++;
					if (errors < 10) std::printf("ERROR: falta el evento %llu (completo y en ventana)\n", (unsigned long long)i);
				}
			}
			dumps++;
			dump_events += got.size();
			std::this_thread::sleep_for(std::chrono::microseconds(rng() % 300));
		}
	});

	std::mt19937_64 rng(777);
	uint64_t ms = 0, pushed = 0, noted = 0, max_window = 0, dup_total = 0;
	for (uint32_t f = 1; f <= frames; f++) {
		const uint32_t fps = 30u + static_cast<uint32_t>((f / 5000u) % 8u) * 30u;
		ms += 1000u / fps;
		clock->Set(f, ms);
		frame_ms[f & 4095] = ms;
		auto& exp = expected[f & 4095];
		exp.clear();
		uint32_t n = static_cast<uint32_t>(rng() % 60u);
		if (rng() % 1000 == 0) n = 4000; // rafaga (carga)
		std::unordered_set<uint64_t> uniq;
		for (uint32_t k = 0; k < n; k++) {
			const uint32_t reason = static_cast<uint32_t>(rng() % 11u);
			const uint64_t a      = 1000u + rng() % (n > 1000 ? 6000u : 300u); // repertorio
			const uint64_t b      = reason == 9 ? a * 3u : 0u;
			noted++;
			if (totals->Note(reason, a, b, 0, 0, f)) {
				const Event e = Make(f, k, reason, a, b);
				ring->Push(e);
				pushed++;
				completed.store(pushed, std::memory_order_release);
				exp.push_back(TotalsT::Key(reason, a, b));
			}
			uniq.insert(TotalsT::Key(reason, a, b));
		}
		if (exp.size() > uniq.size()) dup_total += exp.size() - uniq.size();
		if (exp.size() < uniq.size()) { // perdido: error
			errors++;
			std::printf("ERROR: fotograma %u: %zu casos distintos y %zu al anillo\n", f, uniq.size(), exp.size());
		}
		cur_frame.store(f, std::memory_order_release);
		// Cada 997 fotogramas, el volcado "F10" de verdad: los ultimos 3 s completos.
		if (f % 997 == 0) {
			const uint32_t from = clock->FirstSince(f, ms > 3000 ? ms - 3000 : 0);
			if (f - from + 1 > 4000) { errors++; std::printf("ERROR: ventana de %u fotogramas\n", f - from + 1); }
			uint64_t in_window = 0;
			for (uint32_t g = from; g <= f; g++) in_window += expected[g & 4095].size();
			max_window = std::max(max_window, in_window);
			std::unordered_set<uint64_t> seen;
			const uint64_t h = ring->Head();
			for (uint64_t i = h; i > (h > RingT::Capacity ? h - RingT::Capacity : 0); i--) {
				Event e;
				if (!ring->Read(i - 1, e)) continue;
				if (e.frame < from) break;
				seen.insert((static_cast<uint64_t>(e.frame) << 40) ^ TotalsT::Key(e.reason, e.a, e.b));
			}
			for (uint32_t g = from; g <= f; g++) {
				for (const auto key: expected[g & 4095]) {
					if (!seen.count((static_cast<uint64_t>(g) << 40) ^ key)) {
						errors++;
						if (errors < 10) std::printf("ERROR: falta un caso del fotograma %u (ventana %u..%u)\n", g, from, f);
					}
				}
			}
			window_checks++;
		}
	}
	done.store(true, std::memory_order_release);
	dumper.join();

	// 4 productores a la vez + lector: ninguna lectura rota.
	{
		auto r2 = std::make_unique<RingT>();
		std::atomic<bool> stop {false};
		std::atomic<uint64_t> reads {0};
		std::vector<std::thread> ps;
		for (int p = 0; p < 4; p++) {
			ps.emplace_back([&, p] {
				for (uint32_t i = 0; i < 4000000u; i++) r2->Push(Make(i, i, i % 11u, i * 4u + p, p));
			});
		}
		std::thread rd([&] {
			while (!stop.load()) {
				const uint64_t h = r2->Head();
				for (uint64_t i = h; i > (h > 4096 ? h - 4096 : 0); i--) {
					Event e;
					if (r2->Read(i - 1, e)) { reads++; if (!Check(e)) { errors++; std::printf("ERROR: lectura rota (4 productores)\n"); } }
				}
			}
		});
		for (auto& t: ps) t.join();
		stop.store(true);
		rd.join();
		std::printf("4 productores: 16M eventos, %llu lecturas comprobadas\n", (unsigned long long)reads.load());
	}

	std::printf("fotogramas %u, casos %llu, al anillo %llu (distintos por fotograma), volcados concurrentes %llu (%llu eventos leidos), ventanas de 3 s comprobadas %llu, maximo de eventos en 3 s %llu de %llu de capacidad, tabla llena %llu\n",
	            frames, (unsigned long long)noted, (unsigned long long)pushed, (unsigned long long)dumps.load(),
	            (unsigned long long)dump_events.load(), (unsigned long long)window_checks.load(),
	            (unsigned long long)max_window, (unsigned long long)RingT::Capacity, (unsigned long long)totals->Full());
	std::printf("repetidos en el anillo por tabla de totales llena (no es perdida): %llu\n", (unsigned long long)dup_total);
	std::printf("ERRORES: %llu\n", (unsigned long long)errors);
	return errors == 0 ? 0 : 1;
}
