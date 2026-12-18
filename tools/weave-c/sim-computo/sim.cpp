// wolv-weave-c (paso 2): simulacion de la busqueda de computo sin crear con el codigo REAL (weaveComputeLookup.h y
// weave.cpp: Hold/DrawScope). Workers buscan pipelines de computo y claves listas bajo DrawScope; el hilo GPU publica
// pipelines (hechos, compilando en un hilo constructor con build_ready, o de trazado), retira (borra) los de trazado,
// marca y vacia claves listas; un hilo constructor termina compilaciones (pipeline y luego build_ready con release).
// Modelo: lo que el worker acepta es exactamente el pipeline terminado de esa clave (mismo handle), nunca trazado ni
// compilando; una clave lista solo si el hilo GPU la marco y no la vacio despues (epoca).
#include "graphics/host_gpu/renderer/pipeline/weaveComputeLookup.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <vector>
namespace LocalPlatform {
void SetThreadName(const char*) {}
void CoreCounts(uint32_t& c, uint32_t& p, uint32_t& l) { c = p = l = 32; }
void AvoidCpuList(const char*) {}
bool ProcessCpusIdleTime(uint64_t* idle, uint64_t* total) { *idle = *total = 0; return false; }
} // namespace LocalPlatform
using namespace Libs::Graphics;
struct Pipe {
	uint64_t pipeline = 0; uint64_t key = 0;
	std::shared_ptr<std::atomic<bool>> rt_ready, rt_dropped, build_ready;
};
using Map = std::unordered_map<uint64_t, std::unique_ptr<Pipe>>;
static uint64_t Handle(uint64_t k) { return k * 0x9E3779B97F4A7C15ull | 1; }
int main(int argc, char** argv) {
	const uint64_t steps = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const uint32_t workers = 8, Keys = 4096;
	Weave::g_active.store(true);
	Map map; WeaveCompute::Ready ready;
	std::atomic<uint64_t> marked_epoch[Keys]; // epoca de vaciado en que el hilo GPU marco la clave (0: nunca)
	for (auto& m : marked_epoch) m.store(0);
	std::atomic<uint64_t> epoch {1};
	std::mutex jm; std::deque<Pipe*> jobs; std::atomic<bool> stop {false};
	std::thread builder([&] {
		for (;;) {
			Pipe* p = nullptr;
			{ std::lock_guard l(jm); if (!jobs.empty()) { p = jobs.front(); jobs.pop_front(); } }
			if (p == nullptr) { if (stop.load()) return; std::this_thread::yield(); continue; }
			p->pipeline = Handle(p->key);
#if BUGX == 5
			p->build_ready->store(true, std::memory_order_relaxed);
#else
			p->build_ready->store(true, std::memory_order_release);
#endif
		}
	});
	std::atomic<uint64_t> diffs {0}, accepted {0}, misses {0}, ready_hits {0}, ready_wrong {0};
	std::atomic<bool> done {false};
	std::vector<std::thread> pool;
	for (uint32_t w = 0; w < workers; ++w)
		pool.emplace_back([&, w] {
			Weave::t_thread = Weave::Thread::Worker;
			std::mt19937_64 r(100 + w);
			while (!done.load(std::memory_order_relaxed)) {
#if BUGX != 2
				const Weave::DrawScope scope(w);
#endif
				const uint64_t k = r() % Keys;
				WeaveCompute::Lookup lookup;
				const Pipe* p = WeaveCompute::FindPipelineNoCreate(map, k, lookup);
				if (p != nullptr) {
					accepted.fetch_add(1, std::memory_order_relaxed);
					if (p->pipeline != Handle(k) || p->rt_ready != nullptr ||
					    (p->build_ready != nullptr && !p->build_ready->load(std::memory_order_acquire)))
						diffs.fetch_add(1);
				} else misses.fetch_add(1, std::memory_order_relaxed);
				// Clave lista: dentro del DrawScope el hilo GPU no marca ni vacia; lo que se ve es coherente con la epoca.
				const uint64_t e = epoch.load(std::memory_order_acquire);
				if (ready.Contains(k)) {
					ready_hits.fetch_add(1, std::memory_order_relaxed);
					if (marked_epoch[k].load(std::memory_order_acquire) != e) ready_wrong.fetch_add(1);
				}
			}
		});
	std::mt19937_64 r(11);
	std::vector<uint64_t> rt_keys;
	for (uint64_t s = 0; s < steps; ++s) {
		const uint64_t k = r() % Keys; const uint32_t op = r() % 16;
		if (op < 6 && !map.contains(k)) {
			auto p = std::make_unique<Pipe>(); p->key = k;
			const uint32_t kind = r() % 4;
			if (kind == 0) { p->build_ready = std::make_shared<std::atomic<bool>>(false); }
			else if (kind == 1) { p->rt_ready = std::make_shared<std::atomic<bool>>(true); p->rt_dropped = std::make_shared<std::atomic<bool>>(false); p->pipeline = Handle(k); rt_keys.push_back(k); }
			else p->pipeline = Handle(k);
			Pipe* raw = p.get();
#if BUGX == 3
			map.emplace(k, std::move(p));
#else
			WeaveCompute::Publish(map, k, std::move(p));
#endif
			if (kind == 0) { std::lock_guard l(jm); jobs.push_back(raw); }
		} else if (op < 8 && !rt_keys.empty()) { // retiro de un pipeline de trazado (NoteRtDispatch)
			const uint64_t rk = rt_keys.back(); rt_keys.pop_back();
#if BUGX == 4
			map.erase(rk);
#else
			{ const Weave::Hold hold; map.erase(rk); }
#endif
		} else if (op < 13) {
			{ const Weave::Hold hold; marked_epoch[k].store(epoch.load()); }
			ready.Mark(true, k);
		} else if (op == 13) {
			ready.Clear(true);
			const Weave::Hold hold; epoch.fetch_add(1, std::memory_order_release);
		} else std::this_thread::yield();
	}
	done.store(true); for (auto& t : pool) t.join(); stop.store(true); builder.join();
	std::printf("pasos %llu: aceptados %llu, cortados %llu, claves listas vistas %llu | DIFERENCIAS pipeline %llu, clave %llu\n",
	            (unsigned long long)steps, (unsigned long long)accepted.load(), (unsigned long long)misses.load(),
	            (unsigned long long)ready_hits.load(), (unsigned long long)diffs.load(), (unsigned long long)ready_wrong.load());
	return diffs.load() + ready_wrong.load() == 0 ? 0 : 1;
}
