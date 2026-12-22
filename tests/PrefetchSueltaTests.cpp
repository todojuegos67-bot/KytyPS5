// (ram-23) El reparto de las entradas de la precarga de shaders (pipelineCache.cpp ReleaseInputs, KYTY_PREFETCH_SUELTA) con hilos de
// verdad: obreros en orden, ayudantes que se adelantan y el juego que coge programas, como RunGroup, PrefetchWork, FollowWork y
// PrefetchedGroup. Cada entrada la lee solo quien traduce su grupo, y al acabar todas estan sueltas y la cuenta da 0.
// g++ -std=c++20 -O1 -g -fsanitize=thread tests/PrefetchSueltaTests.cpp -pthread    (-DFALLO=1: se suelta sin ser el dueno;
// -DFALLO=2: antes de traducir)
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <random>
#include <thread>
#include <vector>
#ifndef FALLO
#define FALLO 0
#endif
enum : uint8_t { Pending, Running, Done, Taken };
struct Grupo {
	std::vector<uint32_t> records;
	std::atomic<uint8_t>  state {Pending};
	uint64_t              suma = 0, debe = 0;
};
struct P {
	std::vector<std::vector<uint32_t>>  records;
	std::vector<std::unique_ptr<Grupo>> groups;
	std::atomic<size_t>                 next {0}, finished {0};
	std::atomic<uint64_t>               bytes {0};
	std::atomic<uint64_t>               mal {0};
	std::atomic<bool>                   fin {false};
};
static void Suelta(P& p, const Grupo& g) {
	uint64_t n = 0;
	for (auto i: g.records) {
		n += p.records[i].capacity() * 4;
		std::vector<uint32_t>().swap(p.records[i]);
	}
	p.bytes.fetch_sub(n, std::memory_order_relaxed);
}
static bool Corre(P& p, Grupo& g) {
	uint8_t espera = Pending;
	if (!g.state.compare_exchange_strong(espera, Running, std::memory_order_acq_rel)) {
#if FALLO == 1
		Suelta(p, g);
#endif
		return false;
	}
#if FALLO == 2
	Suelta(p, g);
#endif
	for (auto i: g.records) for (auto w: p.records[i]) g.suma += w;
	Suelta(p, g);
	g.state.store(Done, std::memory_order_release);
	g.state.notify_all();
	return true;
}
int main() {
	uint64_t casos = 0, mal = 0;
	for (int vuelta = 0; vuelta < 300; vuelta++) {
		std::mt19937_64 az(vuelta);
		P               p;
		const size_t    n = 200 + az() % 200;
		uint64_t        bytes = 0;
		for (size_t k = 0; k < n; k++) {
			auto& g = *p.groups.emplace_back(std::make_unique<Grupo>());
			for (size_t r = 0, m = 1 + az() % 3; r < m; r++) {
				std::vector<uint32_t> w(1 + az() % 64);
				for (auto& x: w) { x = static_cast<uint32_t>(az()); g.debe += x; }
				bytes += w.capacity() * 4;
				g.records.push_back(static_cast<uint32_t>(p.records.size()));
				p.records.push_back(std::move(w));
			}
		}
		p.bytes = bytes;
		for (auto& g: p.groups) if (az() % 5 == 0) { g->suma = g->debe; g->state = Done; Suelta(p, *g); } // (los de la cache)
		std::vector<std::thread> h;
		for (int t = 0; t < 2; t++) h.emplace_back([&] {
			for (;;) {
				const size_t k = p.next.fetch_add(1);
				if (k >= n) break;
				auto& g = *p.groups[k];
				Corre(p, g);
				for (auto s = g.state.load(std::memory_order_acquire); s == Running; s = g.state.load(std::memory_order_acquire))
					g.state.wait(Running, std::memory_order_acquire);
				Suelta(p, g);
				if (p.finished.fetch_add(1) + 1 == n) { std::vector<std::vector<uint32_t>>().swap(p.records); p.fin = true; }
			}
		});
		for (int t = 0; t < 2; t++) h.emplace_back([&, t] { // ayudantes
			std::mt19937_64 a(vuelta * 7 + t);
			while (p.finished.load() < n / 2) { const size_t k = a() % n; if (p.next.load() < n / 2 && k > n / 2) Corre(p, *p.groups[k]); std::this_thread::yield(); }
		});
		h.emplace_back([&] { // el juego
			std::mt19937_64 a(vuelta * 13);
			while (p.finished.load() < n) {
				auto&   g = *p.groups[a() % n];
				uint8_t s = Pending;
				if (a() % 4 == 0 && g.state.compare_exchange_strong(s, Taken, std::memory_order_acq_rel)) continue; // la traduce el
				s = Done;
				if (g.state.load(std::memory_order_acquire) == Done && g.suma != g.debe) p.mal++;
				std::this_thread::yield();
			}
		});
		for (auto& t: h) t.join();
		casos += n;
		for (auto& g: p.groups) if (g->state == Done && g->suma != g->debe) mal++;
		mal += p.mal;
		if (p.bytes.load() != 0 || !p.fin) mal++;
	}
	std::printf("fallo %d: %llu grupos, %llu mal\n", FALLO, (unsigned long long)casos, (unsigned long long)mal);
	return mal != 0;
}
