// wolv-weave-b pieza (c): simulacion de las lecturas vigiladas (src/graphics/host_gpu/readWatchMirror.h, el real).
// Hilos "GPU" cambian el estado de paginas bajo el candado de su region (como PageManager::Impl: contadores y luego
// MirrorPages) y, al adueñarse de una pagina, ensucian sus bytes de invitado (la GPU los escribe: lo que hay en RAM ya
// no vale) y los devuelven al soltarla; hilos "juego" escriben paginas no adueñadas; hilos lectores hacen lecturas
// vigiladas (BeginRead, copia, EndRead) y cuentan una lectura vieja aceptada si copiaron un byte ensuciado.
// En fases quietas, el espejo se compara con un modelo aparte: bytes, granulos, AnyOwned y ForEachWatchedRun.
// Uso: sim <operaciones> <hilos lectores> ; sale 1 con cualquier diferencia o lectura vieja aceptada.
#include "graphics/host_gpu/readWatchMirror.h"

#include <cstdio>
#include <algorithm>
#include <cstring>
#include <tuple>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

using namespace Libs::Graphics::WeaveWatch;

namespace {

constexpr uint64_t RegionsN = 4;
constexpr uint64_t Base     = uint64_t {0x123} << REGION_BITS; // regiones 0x123..0x126 (cruces de region y granulo)
constexpr uint64_t Pages    = RegionsN * REGION_PAGES;
constexpr uint64_t Poison   = uint64_t {1} << 63u;

struct Spin {
	std::atomic_flag f = ATOMIC_FLAG_INIT;
	void lock() {
		while (f.test_and_set(std::memory_order_acquire)) {}
	}
	void unlock() { f.clear(std::memory_order_release); }
};

// El estado de pagina de Wolverine (bajo el candado de la region).
struct PageState {
	uint8_t access = 0, write = 0, stale = 0, offload = 0;
};
struct Region {
	Spin                          lock;
	PageState                     pages[REGION_PAGES];
	std::unique_ptr<RegionMirror> mirror = std::make_unique<RegionMirror>();
	bool                          native = false;
};

Granules                              g_granules;
Region                                g_regions[RegionsN];
std::atomic<uint64_t>                 g_data[Pages]; // bytes de invitado de cada pagina: version | Poison
std::atomic<uint64_t>                 g_stale_accepted {0}, g_accepted {0}, g_refused {0}, g_diffs {0};
std::atomic<bool>                     g_stop {false};
std::mutex                            g_gpu_thread; // (los cambios de propiedad, uno a la vez: el hilo GPU)

const RegionMirror* Find(uint64_t region_index) {
	const uint64_t r = region_index - (Base >> REGION_BITS);
	return r < RegionsN ? g_regions[r].mirror.get() : nullptr;
}
bool Native(uint64_t region_index) {
	const uint64_t r = region_index - (Base >> REGION_BITS);
	return r < RegionsN && g_regions[r].native;
}

uint8_t Bits(const PageState& p) { // = PageManager::Impl::MirrorBits
	return (p.access ? Access : 0) | (p.write ? Write : 0) | (p.stale ? Stale : 0) | (p.offload ? Offload : 0);
}
bool Owned(const PageState& p) { return p.access || p.offload; }

void MirrorPages(Region& region, uint64_t region_base, size_t first, size_t last) { // = PageManager::Impl::MirrorPages
	Begin(*region.mirror);
	for (size_t page = first; page < last; page++) Set(g_granules, *region.mirror, region_base, page, Bits(region.pages[page]));
	End(g_granules, *region.mirror, region_base, first, last);
}

// Un hilo GPU: una llamada de seguimiento sobre un tramo de una region, como UpdateRegionWatchers/UpdateOffloadWatchers.
void GpuOp(std::mt19937_64& rng, uint64_t& version) {
	std::lock_guard gpu(g_gpu_thread);
	const uint64_t r     = rng() % RegionsN;
	const size_t   first = rng() % REGION_PAGES;
	const size_t   last  = std::min<size_t>(REGION_PAGES, first + 1 + rng() % 40);
	const int      kind  = static_cast<int>(rng() % 5);
	auto&          region      = g_regions[r];
	const uint64_t region_base = Base + (r << REGION_BITS);
	std::vector<size_t> taken, released;
	// Antes de soltar: la GPU devuelve los bytes (escritura de vuelta) de las paginas que va a soltar.
	region.lock.lock();
	std::vector<size_t> to_release;
	for (size_t p = first; p < last; p++) {
		auto& s = region.pages[p];
		if ((kind == 0 && s.access && !s.offload) || (kind == 2 && s.offload && !s.access)) to_release.push_back(p);
	}
	region.lock.unlock();
	for (const auto p: to_release) g_data[r * REGION_PAGES + p].store(++version, std::memory_order_release);
	region.lock.lock();
	for (size_t p = first; p < last; p++) {
		auto&      s      = region.pages[p];
		const bool before = Owned(s);
		switch (kind) {
			case 0: // lectura vigilada: soltar (solo las devueltas) o poner
				if (s.access) {
					if (std::find(to_release.begin(), to_release.end(), p) != to_release.end() || s.offload) s.access = 0;
				} else {
					s.access = 1;
				}
				break;
			case 1: s.write = s.write ? s.write - 1 + 2 * (rng() & 1) : 1; break; // escritura vigilada
			case 2: // buf-single
				if (s.offload) {
					if (std::find(to_release.begin(), to_release.end(), p) != to_release.end() || s.access) s.offload = 0;
				} else {
					s.offload = 1;
				}
				break;
			case 3: s.stale ^= 1; break; // LazyReadRelease / ResolveStale
			case 4: break;               // sin cambio (masked: paginas no tocadas)
		}
		const bool after = Owned(s);
		if (!before && after) taken.push_back(p);
		(void)released;
	}
	MirrorPages(region, region_base, first, last);
	region.lock.unlock();
	// Ya adueñadas (el espejo lo dice): la GPU escribe, lo que hay en RAM ya no vale.
	for (const auto p: taken) g_data[r * REGION_PAGES + p].store(Poison | ++version, std::memory_order_release);
}

// El juego escribe una pagina no adueñada (una adueñada fallaria y la resolveria el hilo GPU).
void GameOp(std::mt19937_64& rng, uint64_t& version) {
	const uint64_t r = rng() % RegionsN;
	const size_t   p = rng() % REGION_PAGES;
	auto&          region = g_regions[r];
	region.lock.lock();
	if (!Owned(region.pages[p])) g_data[r * REGION_PAGES + p].store(++version, std::memory_order_release);
	region.lock.unlock();
}

void Reader(uint64_t seed) {
	std::mt19937_64 rng(seed);
	while (!g_stop.load(std::memory_order_relaxed)) {
		const uint64_t page0 = rng() % Pages;
		const uint64_t bytes = 1 + rng() % (3 * (uint64_t {1} << PAGE_BITS));
		const uint64_t vaddr = Base + (page0 << PAGE_BITS) + rng() % (uint64_t {1} << PAGE_BITS);
		const uint64_t last  = std::min<uint64_t>(Pages - 1, (vaddr + bytes - 1 - Base) >> PAGE_BITS);
		const uint64_t size  = std::min<uint64_t>(bytes, Base + ((last + 1) << PAGE_BITS) - vaddr);
		uint64_t       stamp = 0;
		if (!BeginRead(g_granules, Find, vaddr, size, &stamp)) {
			g_refused.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		uint64_t copy[4] {};
		size_t   n = 0;
		for (uint64_t p = (vaddr - Base) >> PAGE_BITS; p <= ((vaddr + size - 1 - Base) >> PAGE_BITS); p++)
			copy[n++] = g_data[p].load(std::memory_order_relaxed);
		if (!EndRead(Find, vaddr, size, stamp)) {
			g_refused.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		g_accepted.fetch_add(1, std::memory_order_relaxed);
		for (size_t i = 0; i < n; i++)
			if ((copy[i] & Poison) != 0) g_stale_accepted.fetch_add(1, std::memory_order_relaxed);
	}
}

// Fase quieta: espejo frente al modelo.
uint64_t Check(std::mt19937_64& rng) {
	uint64_t diffs = 0;
	for (uint64_t r = 0; r < RegionsN; r++) {
		g_regions[r].native = (rng() & 3) == 0;
		if ((g_regions[r].mirror->seq.load() & 1u) != 0) diffs++;
		for (size_t p = 0; p < REGION_PAGES; p++)
			if (g_regions[r].mirror->bytes[p].load() != Bits(g_regions[r].pages[p])) diffs++;
	}
	for (uint64_t g = Base >> GRANULE_BITS; g < (Base >> GRANULE_BITS) + RegionsN * (REGION_PAGES / GRANULE_PAGES); g++) {
		bool owned = false;
		for (uint64_t p = 0; p < GRANULE_PAGES; p++) {
			const uint64_t page = ((g << GRANULE_BITS) - Base) / (uint64_t {1} << PAGE_BITS) + p;
			owned |= Owned(g_regions[page / REGION_PAGES].pages[page % REGION_PAGES]);
		}
		if (owned != g_granules.Test(g)) diffs++;
	}
	for (int i = 0; i < 200; i++) {
		const uint64_t vaddr = Base - (uint64_t {1} << PAGE_BITS) + rng() % ((Pages + 2) << PAGE_BITS);
		const uint64_t size  = 1 + rng() % (uint64_t {1} << (rng() % 2 ? 14 : 23));
		bool           owned = false;
		std::vector<std::tuple<uint64_t, uint64_t, Mode>> want, got;
		for (uint64_t a = vaddr >> PAGE_BITS; a <= (vaddr + size - 1) >> PAGE_BITS; a++) {
			if (a < (Base >> PAGE_BITS) || a >= (Base >> PAGE_BITS) + Pages) continue;
			const uint64_t page = a - (Base >> PAGE_BITS);
			const auto&    s    = g_regions[page / REGION_PAGES].pages[page % REGION_PAGES];
			owned |= Owned(s);
			const Mode m = Owned(s) || s.stale ? Mode::NoAccess
			               : (s.write && !g_regions[page / REGION_PAGES].native) ? Mode::Read
			                                                                     : Mode::ReadWrite;
			if (m == Mode::ReadWrite) continue;
			if (!want.empty() && std::get<0>(want.back()) + std::get<1>(want.back()) == (a << PAGE_BITS) &&
			    std::get<2>(want.back()) == m)
				std::get<1>(want.back()) += uint64_t {1} << PAGE_BITS;
			else
				want.emplace_back(a << PAGE_BITS, uint64_t {1} << PAGE_BITS, m);
		}
		if (AnyOwned(g_granules, Find, vaddr, size) != owned) diffs++;
		ForEachWatchedRun(Find, Native, vaddr, size, [&](uint64_t a, uint64_t b, Mode m) { got.emplace_back(a, b, m); });
		if (got != want) diffs++;
	}
	return diffs;
}

} // namespace

int main(int argc, char** argv) {
	const uint64_t ops     = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2000000;
	const int      readers = argc > 2 ? std::atoi(argv[2]) : 4;
	for (auto& d: g_data) d.store(1);
	std::mt19937_64 check_rng(7);
	const uint64_t  rounds = 50;
	uint64_t        done   = 0;
	for (uint64_t round = 0; round < rounds; round++) {
		g_stop = false;
		std::vector<std::thread> threads;
		for (int i = 0; i < readers; i++) threads.emplace_back(Reader, round * 100 + i);
		std::vector<std::thread> writers;
		for (int w = 0; w < 4; w++)
			writers.emplace_back([w, round, ops, rounds] {
				std::mt19937_64 rng(round * 1000 + w);
				uint64_t        version = (static_cast<uint64_t>(w) + 1) << 40u | round << 32u;
				for (uint64_t i = 0; i < ops / rounds / 4; i++) {
					if (w < 2) GpuOp(rng, version);
					else GameOp(rng, version);
				}
			});
		for (auto& t: writers) t.join();
		g_stop = true;
		for (auto& t: threads) t.join();
		done += ops / rounds;
		g_diffs += Check(check_rng);
	}
	std::printf("operaciones %llu, lecturas aceptadas %llu, rechazadas %llu, lecturas viejas aceptadas %llu, "
	            "diferencias con el modelo %llu\n",
	            (unsigned long long)done, (unsigned long long)g_accepted.load(), (unsigned long long)g_refused.load(),
	            (unsigned long long)g_stale_accepted.load(), (unsigned long long)g_diffs.load());
	const bool ok = g_stale_accepted == 0 && g_diffs == 0 && g_accepted > 0 && g_refused > 0;
	std::printf(ok ? "OK\n" : "DIFERENCIAS\n");
	return ok ? 0 : 1;
}
