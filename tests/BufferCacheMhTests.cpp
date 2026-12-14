// (mh-buffers) Test de concurrencia de local/buffercache-mh.h: un escritor (registra/quita "buferes" en el espejo y los
// destruye cuando BcMh::Reclaimable lo permite) y N lectores sin cerrojo. Comprueba:
//  - ningun lector lee un objeto destruido (cada objeto tiene un canario; el destructor lo pisa);
//  - un id leido del indice siempre es uno publicado (nunca lectura partida index/generation);
//  - los campos leidos son los del objeto publicado con ese id (release/acquire).
// Compilar (TSan): g++ -std=c++20 -O1 -g -fsanitize=thread -Isrc tests/BufferCacheMhTests.cpp -o /tmp/mh_test && /tmp/mh_test
#include "local/buffercache-mh.h"

#include <cstdio>
#include <memory>
#include <random>
#include <thread>
#include <vector>

namespace {
constexpr uint64_t Alive = 0xA11CEA11CEull, Dead = 0xDEADDEADull;
struct Obj {
	std::atomic<uint64_t> canary {Alive};
	uint64_t              begin_page = 0, pages = 0;
	uint32_t              gen        = 0;
	~Obj() { canary.store(Dead, std::memory_order_relaxed); }
};
constexpr uint32_t Slots = 256;
std::atomic<Obj*>  g_slot[Slots]; // (como SlotVector: el objeto vive hasta Reclaimable)
std::atomic<bool>  g_stop {false};
std::atomic<uint64_t> g_bad {0}, g_hits {0}, g_reads {0};
} // namespace

int main() {
	using Idx = BcMh::Index<14, 40, 16>;
	auto           idx = std::make_unique<Idx>();
	constexpr int  Readers = 8;
	constexpr uint64_t Window = 4096; // paginas consultadas

	std::vector<std::thread> readers;
	for (int r = 0; r < Readers; ++r)
		readers.emplace_back([&, r] {
			std::mt19937_64 rng(r + 1);
			while (!g_stop.load(std::memory_order_relaxed)) {
				const BcMh::ReadSection section;
				if (!section.ok()) { g_bad++; return; }
				for (int k = 0; k < 64; ++k) {
					const uint64_t page = rng() % Window, packed = idx->Load(page);
					g_reads.fetch_add(1, std::memory_order_relaxed);
					if (packed == 0) continue;
					const uint32_t i = BcMh::IndexOf(packed), gen = BcMh::GenerationOf(packed);
					if (i >= Slots || gen == 0) { g_bad++; continue; }
					Obj* o = g_slot[i].load(std::memory_order_acquire);
					if (o == nullptr) { g_bad++; continue; } // (un id publicado no se libera mientras haya lector)
					if (o->canary.load(std::memory_order_relaxed) != Alive) { g_bad++; continue; }
					if (o->gen == gen) {
						if (page < o->begin_page || page >= o->begin_page + o->pages) g_bad++;
						g_hits.fetch_add(1, std::memory_order_relaxed);
					}
				}
			}
		});

	// Escritor: el patron de BufferCache (ChangeRegister + DeleteBuffer + EraseRetired).
	std::mt19937_64 rng(42);
	struct Retired { uint32_t slot; uint64_t mark; };
	std::vector<Retired> retired;
	std::vector<uint32_t> live, free_slots;
	for (uint32_t i = 0; i < Slots; ++i) free_slots.push_back(Slots - 1 - i);
	std::vector<uint32_t> gen(Slots, 0);
	std::vector<uint8_t> owner_used(Window, 0);
	uint64_t ops = 0, deferred = 0;
	const auto t_end = std::chrono::steady_clock::now() + std::chrono::seconds(3);
	while (std::chrono::steady_clock::now() < t_end) {
		ops++;
		if (!free_slots.empty() && (live.empty() || rng() % 2)) {
			const uint64_t pages = 1 + rng() % 8, begin = rng() % (Window - pages);
			bool clash = false;
			for (uint64_t p = begin; p < begin + pages; ++p) clash |= owner_used[p] != 0;
			if (clash) continue;
			const uint32_t s = free_slots.back();
			free_slots.pop_back();
			auto* o = new Obj;
			o->begin_page = begin, o->pages = pages, o->gen = ++gen[s] == 0 ? ++gen[s] : gen[s];
			g_slot[s].store(o, std::memory_order_release);
			for (uint64_t p = begin; p < begin + pages; ++p) idx->Store(p, BcMh::Pack(s, o->gen)), owner_used[p] = 1;
			live.push_back(s);
		} else if (!live.empty()) {
			const size_t k = rng() % live.size();
			const uint32_t s = live[k];
			live[k] = live.back(), live.pop_back();
			Obj* o = g_slot[s].load(std::memory_order_relaxed);
			for (uint64_t p = o->begin_page; p < o->begin_page + o->pages; ++p) idx->Store(p, 0), owner_used[p] = 0;
			retired.push_back({s, BcMh::Retire()});
		}
		std::erase_if(retired, [&](const Retired& r) {
			if (!BcMh::Reclaimable(r.mark)) return deferred++, false;
			Obj* o = g_slot[r.slot].exchange(nullptr, std::memory_order_relaxed);
			delete o;
			free_slots.push_back(r.slot);
			return true;
		});
	}
	g_stop = true;
	for (auto& t: readers) t.join();
	std::printf("[mh-buffers test] ops escritor %llu, lecturas %llu, aciertos %llu, borrados aplazados %llu, ERRORES %llu\n",
	            (unsigned long long)ops, (unsigned long long)g_reads.load(), (unsigned long long)g_hits.load(),
	            (unsigned long long)deferred, (unsigned long long)g_bad.load());
	return g_bad.load() == 0 ? 0 : 1;
}
