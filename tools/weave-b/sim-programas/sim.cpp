// wolv-weave-b (2d): simulacion de la busqueda de programas sin crear con el codigo REAL (weaveProgramLookup.h:
// Find, ReadLog, MaybeHold; weave.cpp: Hold/DrawScope). Camino completo: un "scout" corta parcelas de draws (programa +
// direccion de su SRT en la memoria del juego), 8 workers las traducen por delante (Find bajo DrawScope, recorrido del
// plan con su walk_mutex por try_lock hacia los recursos del worker, lecturas apuntadas en el ReadLog), y el hilo GPU
// empalma en orden: acepta solo si nada falto y ReadLog::Still (las lecturas dan hoy los mismos bytes); si no, hace los
// draws el mismo (crea entradas, permutaciones, anota planes, marca no soportados bajo MaybeHold). Hilo del juego:
// escribe, libera y vuelve a mapear paginas a la vez; el hilo GPU ademas marca paginas como escritas por la GPU.
// Referencia (un solo hilo): en el turno de cada draw aceptado, el hilo GPU calcula lo que haria Get con la memoria de
// ese momento (bajo el candado del juego); cualquier diferencia de permutacion o de recursos = DIFERENCIA.
#include "graphics/host_gpu/renderer/pipeline/weaveProgramLookup.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <deque>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace Libs::Graphics;
#ifndef BUGX
#define BUGX 0
#endif
static constexpr uint32_t Pages = 128, PageWords = 64, Programs = 96, Draws = 16, Reads = 6;
// Memoria del juego: palabras atomicas (el juego escribe mientras los workers leen, como en la maquina) y estado por
// pagina: mapeada y escrita-por-GPU (el lector de sondeo no sirve ninguna de las dos).
struct Page { std::atomic<uint32_t> w[PageWords]; std::atomic<bool> mapped {true}; std::atomic<bool> gpu {false}; };
static Page g_mem[Pages];
static std::mutex g_game; // el juego escribe con el; el empalme lo coge para comprobar+referencia sin carreras
static bool Probe(uint64_t address, uint32_t* out, uint64_t bytes) {
	for (uint64_t i = 0; i < bytes / 4; ++i) {
		const uint64_t a = address / 4 + i; auto& p = g_mem[(a / PageWords) % Pages];
		if (!p.mapped.load(std::memory_order_acquire) || p.gpu.load(std::memory_order_acquire)) return false;
		out[i] = p.w[a % PageWords].load(std::memory_order_relaxed);
	}
	return true;
}
// El plan: lecturas fijas relativas a la base del SRT y memoria mutable (memo) que solo se puede tocar con walk_mutex.
struct Plan { uint32_t offs[Reads]; mutable std::vector<uint32_t> memo_in, memo_out; };
struct Snapshot { std::vector<uint32_t> values; bool operator==(const Snapshot&) const = default; };
struct Spec { uint32_t bits = 0; bool operator==(const Spec&) const = default; };
struct Perm { Spec spec; uint64_t handle; };
struct Source {
	explicit Source(uint32_t id) { for (uint32_t i = 0; i < Reads; ++i) resource_plan.offs[i] = (id * 7 + i * 13) % 40; resource_plan.memo_in.assign(Reads, ~0u); resource_plan.memo_out.assign(Reads, 0); }
	Plan resource_plan; Snapshot resources; Spec specialization; std::deque<Perm> permutations; std::mutex walk_mutex; bool plan_reads_noted = false;
};
using Map = std::unordered_map<uint32_t, Source>;
static uint32_t Derive(uint32_t v) { v ^= v >> 13; v *= 0x5bd1e995u; return v ^ (v >> 15); }
// El recorrido (como MaterializeResources): lee con `read`, usa y actualiza la memo del plan (sin cambiar el resultado).
template <class Read> static bool WalkPlan(const Plan& plan, uint64_t base, Snapshot& snap, Spec& spec, Read&& read) {
	snap.values.resize(Reads); uint32_t sum = 0;
	for (uint32_t i = 0; i < Reads; ++i) {
		uint32_t v; if (!read(base + plan.offs[i] * 4, &v, 4)) return false;
		if (plan.memo_in[i] != v) { plan.memo_in[i] = v; plan.memo_out[i] = Derive(v); }
		snap.values[i] = plan.memo_out[i]; sum += v;
	}
	spec.bits = sum % 3; return true;
}
static bool Fits(const Perm& p, const Spec& s) {
#if BUGX == 6
	(void)p; (void)s; return true; // error: cualquier modulo vale
#else
	return p.spec == s;
#endif
}
struct Draw { uint32_t program; uint64_t base; bool notes; };
struct Got { const Perm* perm = nullptr; Snapshot res; };
struct Parcel { std::atomic<int> state {0}; Draw d[Draws]; Got got[Draws]; bool ok = false; WeaveProgram::Miss miss {}; WeaveProgram::Worker worker; };
static Map g_programs; static std::unordered_set<uint32_t> g_unsupported; static uint64_t g_next_handle = 1;
// Hilo GPU: Get de la base (crea lo que falte). Devuelve la permutacion y deja los recursos en la entrada.
static const Perm* GpuGet(const Draw& d, Snapshot& out) {
	if (g_unsupported.contains(d.program)) return nullptr;
	auto it = g_programs.find(d.program);
	if (it == g_programs.end()) {
		if (d.program == 5) { const WeaveProgram::MaybeHold h(true); g_unsupported.insert(d.program); return nullptr; }
		const WeaveProgram::MaybeHold h(true);
		it = g_programs.try_emplace(d.program, d.program).first;
	}
	auto& s = it->second;
	{ std::lock_guard l(s.walk_mutex);
	  if (!WalkPlan(s.resource_plan, d.base, s.resources, s.specialization, [](uint64_t a, uint32_t* o, uint64_t b) { // camino exacto: lee aunque la GPU escribiera
		  for (uint64_t i = 0; i < b / 4; ++i) { const uint64_t x = a / 4 + i; auto& p = g_mem[(x / PageWords) % Pages]; if (!p.mapped.load()) return false; o[i] = p.w[x % PageWords].load(std::memory_order_relaxed); } return true; })) return nullptr; }
	out = s.resources;
	for (const auto& p : s.permutations) if (p.spec == s.specialization) {
		if (d.notes && !s.plan_reads_noted) { const WeaveProgram::MaybeHold h(true); s.plan_reads_noted = true; }
		return &p; }
	{
#if BUGX != 4
		const WeaveProgram::MaybeHold h(true);
#endif
		s.permutations.push_back({s.specialization, g_next_handle++});
	}
	if (d.notes && !s.plan_reads_noted) { const WeaveProgram::MaybeHold h(true); s.plan_reads_noted = true; }
	return &s.permutations.back();
}
static bool WeaveProgramReadsStillSim(const WeaveProgram::ReadLog& reads) {
	return reads.Still([](uint64_t a, void* o, uint64_t b) { return Probe(a, static_cast<uint32_t*>(o), b); });
}
int main(int argc, char** argv) {
	const uint64_t parcels = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200000;
	const uint32_t workers = 8;
	Weave::g_active.store(true);
	for (auto& p : g_mem) for (auto& w : p.w) w.store(1);
	std::atomic<bool> stop {false};
	std::thread game([&] {
		std::mt19937_64 r(11);
		while (!stop.load(std::memory_order_relaxed)) {
			{ std::lock_guard l(g_game); auto& p = g_mem[r() % Pages];
			  const uint32_t k = r() % 4096;
			  if (k == 0) p.mapped.store(false, std::memory_order_release); // libera
			  else if (k < 256) { for (auto& w : p.w) w.store(static_cast<uint32_t>(r()), std::memory_order_relaxed); p.mapped.store(true, std::memory_order_release); } // vuelve a mapear con otro contenido
			  else p.w[r() % PageWords].store(static_cast<uint32_t>(r() % 5), std::memory_order_relaxed); } // escribe
			std::this_thread::sleep_for(std::chrono::microseconds(20));
		}
	});
	constexpr uint32_t Ring = 256;
	std::vector<std::unique_ptr<Parcel>> ring(Ring);
	for (auto& p : ring) p = std::make_unique<Parcel>();
	std::atomic<uint64_t> cut {0}, next_take {0}, done_gpu {0};
	// Scout: corta parcelas en el anillo, como mucho Ring por delante del hilo GPU.
	std::thread scout([&] {
		std::mt19937_64 r(3);
		for (uint64_t s = 0; s < parcels; ++s) {
			while (s >= done_gpu.load(std::memory_order_acquire) + Ring) std::this_thread::yield();
			auto& p = *ring[s % Ring];
			for (auto& d : p.d) d = {static_cast<uint32_t>(r() % Programs), (r() % (Pages * PageWords - 256)) * 4, (r() & 3) == 0};
			p.state.store(1, std::memory_order_release);
			cut.store(s + 1, std::memory_order_release);
		}
	});
	std::atomic<uint64_t> misses[16] {};
	std::vector<std::thread> pool;
	for (uint32_t w = 0; w < workers; ++w)
		pool.emplace_back([&, w] {
			Weave::t_thread = Weave::Thread::Worker;
			for (;;) {
				const uint64_t s = next_take.fetch_add(1);
				if (s >= parcels) return;
				while (cut.load(std::memory_order_acquire) <= s) std::this_thread::yield();
				auto& p = *ring[s % Ring];
				int expect = 1;
				if (!p.state.compare_exchange_strong(expect, 2)) continue; // el hilo GPU ya la cogio
				p.worker.BeginParcel(); p.ok = true; p.miss = {};
				for (uint32_t i = 0; i < Draws && p.ok; ++i) {
					const Weave::DrawScope scope(w);
					WeaveProgram::Lookup lk;
					const auto f = WeaveProgram::Find<std::pair<Snapshot, Spec>>(g_programs, g_unsupported, p.d[i].program, p.worker, p.d[i].notes, lk,
					    [&](const Plan& plan, std::pair<Snapshot, Spec>& st) {
#if BUGX == 3
						    auto& src = const_cast<Source&>(g_programs.find(p.d[i].program)->second); // error: recorre hacia la entrada compartida
						    if (!WalkPlan(plan, p.d[i].base, src.resources, src.specialization, Probe)) return WeaveProgram::Walk::Unreadable;
						    st.first = src.resources; st.second = src.specialization; return WeaveProgram::Walk::Ok;
#else
						    const bool ok = WalkPlan(plan, p.d[i].base, st.first, st.second, [&](uint64_t a, uint32_t* o, uint64_t b) {
							    if (!Probe(a, o, b)) return false;
#if BUGX != 1
							    p.worker.reads.Note(a, o, b / 4);
#endif
							    return true; });
						    return ok ? WeaveProgram::Walk::Ok : WeaveProgram::Walk::Unreadable;
#endif
					    },
					    [](const Perm& c, const std::pair<Snapshot, Spec>& st) { return Fits(c, st.second); });
					if (f.permutation == nullptr) { p.ok = false; p.miss = lk.miss; break; }
					p.got[i].perm = f.permutation; p.got[i].res = f.state->first;
				}
				p.state.store(3, std::memory_order_release);
			}
		});
	// Hilo GPU: empalma en orden.
	uint64_t accepted = 0, distrusted = 0, stale = 0, diffs = 0, draws_ok = 0, own = 0;
	std::mt19937_64 r(5);
	std::deque<uint32_t> gpu_pages;
	for (uint64_t s = 0; s < parcels; ++s) {
		while (cut.load(std::memory_order_acquire) <= s) std::this_thread::yield();
		auto& p = *ring[s % Ring];
		int expect = 1;
		if (p.state.compare_exchange_strong(expect, 4)) own++;
		else while (p.state.load(std::memory_order_acquire) != 3) std::this_thread::yield();
		bool take = p.state.load() == 3 && p.ok;
		if (p.state.load() == 3 && !p.ok) misses[static_cast<int>(p.miss)]++;
		if (take) {
			std::lock_guard l(g_game);
#if BUGX == 2
			const bool still = true; // error: no revalida las lecturas
#else
			const bool still = WeaveProgramReadsStillSim(p.worker.reads);
#endif
			if (!still) { take = false; stale++; }
			else for (uint32_t i = 0; i < Draws; ++i) {
				Snapshot ref; const Perm* rp = GpuGet(p.d[i], ref); // referencia: lo que haria el hilo GPU ahora, en orden
				if (rp != p.got[i].perm || !(ref == p.got[i].res)) diffs++;
				else draws_ok++;
			}
		}
		if (take) accepted++;
		else { distrusted++; std::lock_guard l(g_game); for (auto& d : p.d) { Snapshot tmp; GpuGet(d, tmp); } }
		// La GPU escribe en paginas (y luego se descargan): el lector de sondeo no las sirve.
		if ((r() & 63) == 0) { const uint32_t pg = r() % Pages; g_mem[pg].gpu.store(true, std::memory_order_release); gpu_pages.push_back(pg); }
		if (gpu_pages.size() > 1) { g_mem[gpu_pages.front()].gpu.store(false, std::memory_order_release); gpu_pages.pop_front(); } // descargada
		p.state.store(0, std::memory_order_release);
		done_gpu.store(s + 1, std::memory_order_release);
	}
	stop = true; game.join(); scout.join(); for (auto& t : pool) t.join();
	std::printf("parcelas %llu: aceptadas %llu (%llu draws comprobados), desconfiadas %llu (lecturas cambiadas %llu, sin worker a tiempo %llu)\n",
	            (unsigned long long)parcels, (unsigned long long)accepted, (unsigned long long)draws_ok, (unsigned long long)distrusted, (unsigned long long)stale, (unsigned long long)own);
	std::printf("motivos:");
	for (int m = 1; m < 12; ++m) if (misses[m]) std::printf(" %s=%llu", WeaveProgram::MissName(static_cast<WeaveProgram::Miss>(m)), (unsigned long long)misses[m].load());
	std::printf("\nDIFERENCIAS %llu\n", (unsigned long long)diffs);
	return diffs != 0 ? 1 : 0;
}
