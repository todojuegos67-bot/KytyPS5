// wolv-weave-b (2a): simulacion de la busqueda de pipelines sin crear con el codigo REAL (weavePipelineLookup.h y
// weave.cpp: Hold/DrawScope). Workers traducen parcelas de draws en paralelo (busqueda bajo DrawScope); el hilo GPU crea,
// deja pendientes y termina pipelines (Publish/Finish bajo Hold) y empalma en orden; un hilo "juego" escribe y libera
// memoria de invitado (de donde salen las claves de los draws) a la vez. Referencia: la misma traduccion en un hilo.
#include "graphics/host_gpu/renderer/pipeline/weavePipelineLookup.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <memory>
#include <random>
#include <thread>
#include <unordered_map>
#include <vector>
using namespace Libs::Graphics;
struct Pending { int job = 0; };
struct Pipe { uint64_t pipeline = 0; std::unique_ptr<Pending> pending; };
using Map = std::unordered_map<uint64_t, std::unique_ptr<Pipe>>;
static constexpr uint32_t Draws = 16, Keys = 512, Pages = 256;
static uint64_t Handle(uint64_t key) { return key * 0x9E3779B97F4A7C15ull | 1; }
// Memoria de invitado: por pagina, version (impar = el juego escribe o libera) y claves.
struct Page { std::atomic<uint32_t> seq {0}; std::atomic<uint32_t> keys[Draws]; std::atomic<bool> freed {false}; };
static Page g_mem[Pages];
struct Parcel {
	uint32_t page = 0; uint32_t seq = 0; std::atomic<uint64_t> serial {~0ull};
	std::atomic<int> state {0}; // 0 libre, 1 cortada, 2 hecha
	bool trusted = false; uint64_t keys[Draws] {}; uint64_t got[Draws] {}; WeavePipeline::Miss miss {};
};
int main(int argc, char** argv) {
	const uint64_t parcels = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const uint32_t workers = 8;
	Weave::g_active.store(true);
	Map map;
	for (auto& p : g_mem) for (auto& k : p.keys) k.store(0);
	std::atomic<bool> stop {false};
	// Hilo del juego: escribe claves nuevas y libera/reutiliza paginas (seqlock por pagina).
	std::thread game([&] {
		std::mt19937_64 r(7);
		std::vector<std::unique_ptr<uint8_t[]>> heap;
		while (!stop.load(std::memory_order_relaxed)) {
			auto& p = g_mem[r() % Pages];
			p.seq.fetch_add(1, std::memory_order_acq_rel);
			const bool free_it = (r() & 7) == 0;
			p.freed.store(free_it, std::memory_order_relaxed);
			for (auto& k : p.keys) k.store(free_it ? 0xDEADu : static_cast<uint32_t>(r() % Keys), std::memory_order_relaxed);
			p.seq.fetch_add(1, std::memory_order_release);
			heap.emplace_back(new uint8_t[(r() % 4096) + 1]); // memoria del juego que se pide y se suelta
			if (heap.size() > 64) heap.erase(heap.begin() + static_cast<long>(r() % heap.size()));
			std::this_thread::sleep_for(std::chrono::microseconds(20));
		}
	});
	constexpr uint32_t Ring = 1024;
	std::vector<Parcel> ring(Ring);
	std::atomic<uint64_t> cut {0}, next_take {0};
	std::vector<std::thread> pool;
	for (uint32_t w = 0; w < workers; ++w)
		pool.emplace_back([&, w] {
			Weave::t_thread = Weave::Thread::Worker;
			for (;;) {
				const uint64_t s = next_take.fetch_add(1);
				if (s >= parcels) return;
				auto& pc = ring[s % Ring];
				while (pc.state.load(std::memory_order_acquire) != 1 || pc.serial.load(std::memory_order_relaxed) != s) std::this_thread::sleep_for(std::chrono::microseconds(5));
				// Lectura vigilada de la memoria del juego: si cambio o estaba liberada, desconfiada.
				auto& pg = g_mem[pc.page];
				const uint32_t s0 = pg.seq.load(std::memory_order_acquire);
				bool ok = (s0 & 1) == 0 && !pg.freed.load(std::memory_order_relaxed);
				for (uint32_t d = 0; d < Draws; ++d) pc.keys[d] = pg.keys[d].load(std::memory_order_relaxed);
				std::atomic_thread_fence(std::memory_order_acquire);
				ok = ok && pg.seq.load(std::memory_order_relaxed) == s0;
				pc.seq = s0;
				pc.miss = WeavePipeline::Miss::None;
				for (uint32_t d = 0; ok && d < Draws; ++d) {
					const Weave::DrawScope scope(w);
					WeavePipeline::Lookup lookup;
					const Pipe* p = WeavePipeline::FindNoCreate(map, pc.keys[d], lookup);
					if (p == nullptr) { ok = false; pc.miss = lookup.miss; break; }
					pc.got[d] = p->pipeline;
				}
				pc.trusted = ok;
				pc.state.store(2, std::memory_order_release);
			}
		});
	// Hilo GPU: corta parcelas, crea/termina pipelines y empalma en orden.
	std::mt19937_64 r(11);
	uint64_t accepted = 0, distrusted = 0, absent = 0, pending = 0, diffs = 0, reread = 0;
	std::vector<uint64_t> pend;
	auto gpu_get = [&](uint64_t key) -> uint64_t { // el camino de un hilo (crea si falta; pendiente = salta el draw)
		auto it = map.find(key);
		if (it == map.end()) {
			auto p = std::make_unique<Pipe>();
			if ((r() & 7) == 0) { p->pending = std::make_unique<Pending>(); pend.push_back(key); }
			else p->pipeline = Handle(key);
			it = WeavePipeline::Publish(map, key, std::move(p)).first;
		}
		return it->second->pending ? 0 : it->second->pipeline;
	};
	uint64_t spliced = 0;
	for (uint64_t s = 0; s < parcels || spliced < parcels;) {
		if (s < parcels && s - spliced < Ring) {
			auto& pc = ring[s % Ring]; pc.page = static_cast<uint32_t>(r() % Pages); pc.serial.store(s, std::memory_order_relaxed); pc.state.store(1, std::memory_order_release); ++s; continue;
		}
		auto& pc = ring[spliced % Ring];
		if (pc.state.load(std::memory_order_acquire) != 2) {
			// Mientras espera: termina pipelines pendientes (Finish bajo Hold) y crea alguno nuevo.
			if (!pend.empty()) {
				const auto k = pend.back(); pend.pop_back();
				WeavePipeline::Finish(*map.at(k), Handle(k));
			} else if ((r() & 15) == 0) gpu_get(r() % Keys);
			else std::this_thread::sleep_for(std::chrono::microseconds(5));
			continue;
		}
		// Empalme: la parcela vale si su lectura sigue vigente (mismo seq) y todos sus draws tenian pipeline.
		auto& pg = g_mem[pc.page];
		const bool same = pc.trusted && pg.seq.load(std::memory_order_acquire) == pc.seq;
		if (same) {
			++accepted;
			for (uint32_t d = 0; d < Draws; ++d) { // la referencia de un hilo para esas mismas claves
				const uint64_t ref = gpu_get(pc.keys[d]);
				if (ref != pc.got[d] || ref != Handle(pc.keys[d])) ++diffs;
			}
		} else {
			++distrusted;
			if (pc.trusted) ++reread; else if (pc.miss == WeavePipeline::Miss::Absent) ++absent; else if (pc.miss == WeavePipeline::Miss::Pending) ++pending;
			for (uint32_t d = 0; d < Draws; ++d) gpu_get(pg.keys[d].load(std::memory_order_relaxed) % Keys);
		}
		pc.state.store(0, std::memory_order_release);
		++spliced;
	}
	for (auto& t : pool) t.join();
	stop = true; game.join();
	// Estado final: cada pipeline del mapa es el de su clave o esta pendiente sin handle.
	uint64_t bad = 0;
	for (auto& [k, p] : map) if (p->pending ? p->pipeline != 0 : p->pipeline != Handle(k)) ++bad;
	std::printf("parcelas %llu draws %llu: aceptadas %llu, desconfiadas %llu (no-creado %llu, compilando %llu, memoria cambiada %llu, resto lectura), diferencias %llu, estado malo %llu, pipelines %zu\n",
	            (unsigned long long)parcels, (unsigned long long)parcels * Draws, (unsigned long long)accepted, (unsigned long long)distrusted,
	            (unsigned long long)absent, (unsigned long long)pending, (unsigned long long)reread, (unsigned long long)diffs, (unsigned long long)bad, map.size());
	return diffs == 0 && bad == 0 ? 0 : 1;
}
