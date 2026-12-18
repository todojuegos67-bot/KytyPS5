// wolv-weave-b (2f): simulacion del cuerpo del worker con el codigo REAL de weave.h/weave.cpp (Refuse/Refused,
// DrawScope, Hold, KeepsOut, TakeDistrust, t_thread, g_active) y de weave-walk.h (Classify + Run, el mismo texto que
// weave-draw.cpp). Modelo:
//  - Un lector (hilo principal) genera paquetes PM4 con cabeceras reales (registros, NOP, marcadores, draws, y paquetes
//    que solo hace el hilo GPU: CLEAR_STATE, predicados, flips) y corta parcelas con el estado del procesador en su
//    primer paquete (cp_state).
//  - 8 workers: procesador propio restaurado del cp_state, Walk::Run, cada draw en DrawScope con try/catch de
//    Weave::Refused; busquedas en las caches (buferes, pipelines) SIN crear: si falta -> Weave::Refuse (throw) desde un
//    marco con RAII (candado y contador de profundidad: se comprueba que el unwind los suelta); oclusion por registros
//    -> KeepsOut; diagnostico tras !OffGpuThread; deudas (CompleteDraw, cuenta de oclusion) solo en el hilo GPU.
//  - Hilo GPU: en orden; con la parcela del worker entera, revalida (versiones de las paginas leidas y generacion de
//    cada entrada usada) y acepta (graba lo del worker, paga las deudas); si no, la traduce el (creando). Antes de cada
//    parcela crea/expulsa entradas bajo Weave::Hold con un calendario fijo.
//  - Hilo del juego: escribe, libera y vuelve a mapear paginas.
//  - Referencia: un hilo, todo en orden, con su propia cache y el mismo calendario.
// Exige: grabacion == referencia, contadores (deudas, oclusion, diag) == referencia, caches finales == referencia,
// 0 candados/destructores perdidos en los throws.
#include "local/weave.h"
#include "local/weave-walk.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <optional>
#include <string>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <vector>
#ifndef BUGX
#define BUGX 0
#endif
using namespace Weave;
static constexpr uint32_t Pages = 64, PageWords = 32, Regs = 32, NWorkers = 8, Keys = 40;
struct Page { std::atomic<uint32_t> w[PageWords]; std::atomic<uint32_t> version {0}; std::atomic<bool> mapped {true}; };
static Page g_mem[Pages];
static std::mutex g_game;
static uint32_t Mix(uint32_t a, uint32_t b) { a ^= b + 0x9e3779b9u + (a << 6) + (a >> 2); return a * 0x5bd1e995u; }

struct CP { uint32_t regs[Regs] {}; uint32_t marker = 0, index_type = 0, instances = 1; };
struct Cache { // como las caches: estructura del hilo GPU, cambios bajo Hold; lectores del weave en DrawScope
	std::unordered_map<uint32_t, uint64_t> buf, pipe; // clave -> generacion
	std::mutex m; uint64_t serial = 0;
	bool operator==(const Cache& o) const { return buf == o.buf && pipe == o.pipe; }
};
struct Counters { uint64_t complete = 0, occl = 0, diag = 0; };
struct Use { uint8_t kind; uint32_t key; uint64_t gen; };
struct Read { uint32_t page, version; };
struct Ctx { Cache& cache; Counters& cnt; bool worker; std::vector<Read>* reads; std::vector<Use>* uses; };

static thread_local int t_depth = 0, t_locks = 0;     // marcos con RAII abiertos (deben volver a 0 tras un throw)
struct Depth { Depth() { ++t_depth; } ~Depth() { --t_depth; } };
static std::atomic<uint64_t> g_lost {0}; // candados o destructores perdidos

static const uint64_t* Lookup(Ctx& c, std::unordered_map<uint32_t, uint64_t>& map, uint8_t kind, uint32_t key, const char* why) {
	const Depth d;
	if (c.worker) {
		const uint64_t* found = nullptr;
		{
			std::lock_guard l(c.cache.m); // el candado de la cache, soltado al salir (tambien al lanzar mas arriba)
			struct Held { Held() { ++t_locks; } ~Held() { --t_locks; } } held;
			auto it = map.find(key);
			if (it != map.end()) found = &it->second;
		}
		if (found == nullptr) {
#if BUGX == 1
			std::lock_guard l(c.cache.m); auto& g = map[key]; g = ++c.cache.serial; return &g; // el worker crea
#else
			Weave::Refuse(why);
#endif
		}
		c.uses->push_back({kind, key, *found});
		return found;
	}
	auto it = map.find(key);
	if (it == map.end()) { const Hold h; it = map.emplace(key, ++c.cache.serial).first; }
	return &it->second;
}
// La traduccion de un draw (la misma en worker, hilo GPU y referencia).
static uint32_t Translate(const CP& cp, uint32_t count, Ctx& c) {
	const Depth d;
	uint32_t h = Mix(cp.marker, Mix(cp.index_type, Mix(cp.instances, count)));
	for (uint32_t r = 0; r < 8; ++r) h = Mix(h, cp.regs[r]);
	const uint32_t page = cp.regs[5] % Pages, word = cp.regs[9] % PageWords;
	auto& p = g_mem[page];
	const uint32_t v0 = p.version.load(std::memory_order_acquire);
	if (!p.mapped.load(std::memory_order_acquire)) { if (c.worker) Weave::Refuse("memoria"); h = Mix(h, 0xdead); }
	else { h = Mix(h, p.w[word].load(std::memory_order_relaxed)); if (c.reads) c.reads->push_back({page, v0}); }
	h = Mix(h, uint32_t(*Lookup(c, c.cache.buf, 0, cp.regs[3] % Keys, "bufer-no-creado")));
	h = Mix(h, uint32_t(*Lookup(c, c.cache.pipe, 1, (h ^ cp.regs[1]) % Keys, "pipeline-no-creado")));
	if ((cp.regs[6] & 7) == 0) { // la oclusion cuenta (registros): estado del hilo GPU
#if BUGX == 3
		c.cnt.occl++;
#else
		if (!Weave::KeepsOut("oclusion")) c.cnt.occl++;
#endif
	}
	if (!Weave::OffGpuThread()) c.cnt.diag++;
	return h;
}
// Los manejadores (registros y draw) sobre el procesador; los dwords que toma.
static uint32_t Apply(CP& cp, const uint32_t* p, Ctx& c, std::vector<uint32_t>& out) {
	const uint32_t hdr = p[0], op = Walk::Opcode(hdr), n = Walk::Length(hdr);
	if ((hdr & 1u) != 0) return n; // predicado falso en el hilo GPU (no hace nada)
	switch (op) {
	case Walk::OpSetContextReg: for (uint32_t i = 2; i < n; ++i) cp.regs[(p[1] + i - 2) % Regs] = p[i]; break;
	case Walk::OpSetShReg: for (uint32_t i = 2; i < n; ++i) cp.regs[(16 + p[1] + i - 2) % Regs] = p[i]; break;
	case Walk::OpIndexType: cp.index_type = p[1]; break;
	case Walk::OpNumInstances: cp.instances = p[1]; break;
	case Walk::OpNop: if (n >= 2 && (p[1] & 0xffff0000u) == Walk::MarkerTag) { const uint32_t id = p[1] & 0xfff; if (id == 4 || id == 0xd) cp.marker = id; if (id == 0x777) cp.marker = 0x777; } break;
	case 0x12: for (auto& r: cp.regs) r = 0; break; // CLEAR_STATE: solo hilo GPU
	case Walk::OpDrawIndexAuto: case Walk::OpDrawIndex2:
		out.push_back(Translate(cp, p[1], c));
#if BUGX == 4
		c.cnt.complete++; // el worker paga la deuda (doble)
#else
		if (!Weave::OffGpuThread()) c.cnt.complete++; // CompleteDraw: deuda del empalme
#endif
		break;
	default: break;
	}
	return n;
}
static uint32_t H(uint32_t op, uint32_t n) { return (3u << 30) | ((n - 2) << 16) | (op << 8); }
static void Gen(std::vector<uint32_t>& c, std::mt19937_64& r, uint32_t& draws) {
	switch (r() % 24) {
	case 0: case 1: case 2: case 3: case 4: case 5: { const uint32_t k = 1 + r() % 3; c.push_back(H(Walk::OpSetContextReg, 2 + k)); c.push_back(r() % Regs); for (uint32_t i = 0; i < k; ++i) c.push_back(uint32_t(r() % 300)); break; }
	case 6: case 7: c.push_back(H(Walk::OpSetShReg, 3)); c.push_back(r() % 16); c.push_back(uint32_t(r() % 300)); break;
	case 8: c.push_back(H(Walk::OpIndexType, 3)); c.push_back(r() % 3); c.push_back(0); break;
	case 9: c.push_back(H(Walk::OpNumInstances, 2)); c.push_back(1 + r() % 4); break;
	case 10: c.push_back(H(Walk::OpNop, 3)); c.push_back(1); c.push_back(2); break;
	case 11: c.push_back(H(Walk::OpNop, 2)); c.push_back(Walk::MarkerTag | (r() % 2 ? 4u : 0xdu)); break;
	case 12: if (r() % 40 == 0) { c.push_back(H(0x12, 2)); c.push_back(0); } break;                 // CLEAR_STATE
	case 13: if (r() % 40 == 0) { c.push_back(H(Walk::OpSetContextReg, 3) | 1u); c.push_back(1); c.push_back(7); } break; // predicado
	case 14: if (r() % 80 == 0) { c.push_back(H(Walk::OpNop, 2)); c.push_back(Walk::MarkerTag | 0x777u); } break; // flip
	default: c.push_back(H(Walk::OpDrawIndexAuto, 3)); c.push_back(1 + r() % 100); c.push_back(0); ++draws;
	}
}
struct ParcelW {
	std::vector<uint32_t> cmds; CP start; std::vector<uint32_t> rec; std::vector<Read> reads; std::vector<Use> uses;
	const char* reason = nullptr; bool spoiled = false; std::atomic<int> state {0};
};
struct Ops {
	ParcelW& p; CP& cp; Ctx& c; uint32_t worker;
	bool Dropped() const { return false; }
	void Marker(uint32_t id) { if (id == 4 || id == 0xd) cp.marker = id; }
	uint32_t Run1(const uint32_t* q, const char*& why, bool draw) {
		uint32_t taken = 0;
		{
			std::optional<DrawScope> s; if (draw) s.emplace(worker);
#if BUGX == 2
			try { taken = Apply(cp, q, c, p.rec); } catch (const Refused&) { taken = Walk::Length(q[0]); } // sigue sin desconfiar
#else
			try { taken = Apply(cp, q, c, p.rec); } catch (const Refused& e) { why = e.what; }
#endif
		}
		if (t_depth != 0) { g_lost++; t_depth = 0; }
		if (t_locks != 0) { g_lost++; t_locks = 0; }
		const char* d = TakeDistrust(); if (!why) why = d;
		return why ? 0 : taken;
	}
	uint32_t Register(const uint32_t* q, uint64_t, const char*& why) { return Run1(q, why, false); }
	// (Este generador no hace registros indirectos: los cubre sim-camino.)
	uint32_t Indirect(const uint32_t*, uint64_t, const char*& why) {
		why = "registro-indirecto";
		return 0;
	}
	// (18/12: los vaciados parciales los cubre sim-camino.)
	uint32_t Flush(const uint32_t*, uint64_t, const char*& why) {
		why = "evento";
		return 0;
	}
	uint32_t Draw(const uint32_t* q, uint64_t, const char*& why) { return Run1(q, why, true); }
	void Made(const uint32_t*, uint32_t) {}
	void Progress(const uint32_t*) {}
};
int main(int argc, char** argv) {
	const uint64_t parcels = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200000;
	const bool off = argc > 2 && argv[2][0] == 'o';
	for (auto& p: g_mem) for (auto& w: p.w) w = 1;
	std::vector<ParcelW> ring(2048);
	std::atomic<uint64_t> cut {0}, next_take {0};
	std::atomic<bool> stop {false};
	Cache cache, ref_cache; Counters cnt, ref_cnt, wcnt;
	if (!off) g_active.store(true);
	std::vector<std::thread> workers;
	for (uint32_t wi = 0; wi < NWorkers && !off; ++wi) workers.emplace_back([&, wi] {
		t_thread = Thread::Worker;
		for (;;) {
			uint64_t n = next_take.load();
			if (n >= cut.load(std::memory_order_acquire)) { if (stop.load()) return; std::this_thread::yield(); continue; }
			if (!next_take.compare_exchange_weak(n, n + 1)) continue;
			auto& p = ring[n % ring.size()];
			CP cp = p.start; // el procesador propio restaurado del cp_state
			Ctx c {cache, wcnt, true, &p.reads, &p.uses};
			Ops ops {p, cp, c, wi};
#if BUGX == 5
			// el recorrido no corta en los paquetes del hilo GPU (los salta)
			const char* why = nullptr;
			for (const uint32_t* q = p.cmds.data(); q < p.cmds.data() + p.cmds.size();) {
				const auto k = Walk::Classify(q, p.cmds.data() + p.cmds.size() - q);
				const uint32_t n2 = Walk::Length(q[0]);
				if (k.kind == Walk::Kind::Draw || k.kind == Walk::Kind::Register) { if (!ops.Run1(q, why, k.kind == Walk::Kind::Draw)) break; }
				q += n2;
			}
#else
			const char* why = Walk::Run(p.cmds.data(), p.cmds.data() + p.cmds.size(), ops);
#endif
			p.spoiled = why != nullptr; p.reason = why;
			p.state.store(2, std::memory_order_release);
		}
	});
	std::thread game([&] {
		std::mt19937_64 r(99);
		while (!stop.load()) {
			std::this_thread::sleep_for(std::chrono::microseconds(20));
			std::lock_guard l(g_game);
			auto& p = g_mem[r() % Pages];
			switch (r() % 8) {
			case 0: if (r() % 64) break; p.mapped.store(false, std::memory_order_release); p.version.fetch_add(1, std::memory_order_release); break;
			case 1: p.mapped.store(true, std::memory_order_release); p.version.fetch_add(1, std::memory_order_release); break;
			default: p.w[r() % PageWords].store(uint32_t(r()), std::memory_order_relaxed); p.version.fetch_add(1, std::memory_order_release);
			}
		}
	});
	std::mt19937_64 rs(7);
	CP reader; // el estado del lector (el del hilo GPU en el primer paquete de cada parcela)
	std::vector<uint32_t> out, ref_out;
	uint64_t accepted = 0, distrusted = 0, diffs = 0, total_draws = 0;
	std::map<std::string, uint64_t> reasons;
	auto schedule = [&](Cache& k, uint64_t n) { // calendario fijo de expulsiones (hilo GPU, bajo Hold)
		if (n % 211 != 0) return;
		const Hold h;
		for (auto* m: {&k.buf, &k.pipe}) for (auto it = m->begin(); it != m->end();) it = (it->first + n) % 11 == 0 ? m->erase(it) : std::next(it);
	};
	auto splice = [&](uint64_t k) {
		auto& q = ring[k % ring.size()];
		if (!off) while (q.state.load(std::memory_order_acquire) != 2) std::this_thread::yield();
		std::lock_guard l(g_game);
		schedule(cache, k); schedule(ref_cache, k);
		{ CP rcp = q.start; Ctx rc {ref_cache, ref_cnt, false, nullptr, nullptr};
		  for (const uint32_t* p = q.cmds.data(); p < q.cmds.data() + q.cmds.size();) p += Apply(rcp, p, rc, ref_out); }
		bool ok = !off && !q.spoiled;
#if BUGX != 6
		if (ok) for (const auto& rd: q.reads) if (g_mem[rd.page].version.load() != rd.version || !g_mem[rd.page].mapped.load()) { ok = false; break; }
		if (ok) for (const auto& u: q.uses) { auto& m = u.kind ? cache.pipe : cache.buf; auto it = m.find(u.key); if (it == m.end() || it->second != u.gen) { ok = false; break; } }
#endif
		if (ok) {
			++accepted; out.insert(out.end(), q.rec.begin(), q.rec.end());
			for (const uint32_t* p = q.cmds.data(); p < q.cmds.data() + q.cmds.size(); p += Walk::Length(p[0])) // deudas
				if (Walk::Classify(p, q.cmds.data() + q.cmds.size() - p).kind == Walk::Kind::Draw) { cnt.complete++; cnt.diag++; CP tmp; (void)tmp; }
			// la oclusion de un draw que cuenta nunca llega aceptada (KeepsOut): nada que pagar
		} else {
			++distrusted; if (q.reason) reasons[q.reason]++;
			CP cp = q.start; Ctx c {cache, cnt, false, nullptr, nullptr};
			for (const uint32_t* p = q.cmds.data(); p < q.cmds.data() + q.cmds.size();) p += Apply(cp, p, c, out);
			if (TakeDistrust() != nullptr) ++diffs;
		}
		if (out.size() != ref_out.size()) { ++diffs; out.resize(ref_out.size()); }
	};
	for (uint64_t n = 0; n < parcels; ++n) {
		auto& p = ring[n % ring.size()];
		p.cmds.clear(); p.rec.clear(); p.reads.clear(); p.uses.clear(); p.spoiled = false; p.reason = nullptr;
		p.start = reader;
		uint32_t draws = 0;
		while (draws < 16) Gen(p.cmds, rs, draws);
		total_draws += draws;
		{ Cache dummy; Counters dc; Ctx c {dummy, dc, false, nullptr, nullptr}; std::vector<uint32_t> o; // el lector solo sigue registros
		  for (const uint32_t* q = p.cmds.data(); q < p.cmds.data() + p.cmds.size();) { const uint32_t op = Walk::Opcode(q[0]); if (op == Walk::OpDrawIndexAuto) { q += Walk::Length(q[0]); continue; } q += Apply(reader, q, c, o); } }
		p.state.store(1);
		if (!off) cut.store(n + 1, std::memory_order_release);
		if (n >= 64) splice(n - 64);
		if (n + 1 == parcels) for (uint64_t k = n >= 63 ? n - 63 : 0; k <= n; ++k) splice(k);
	}
	stop.store(true);
	for (auto& t: workers) t.join();
	game.join();
	for (size_t i = 0; i < out.size(); ++i) diffs += out[i] != ref_out[i];
	cnt.complete += wcnt.complete; cnt.occl += wcnt.occl; // lo que hubieran sumado los workers (debe ser 0)
	const uint64_t cdiff = (cnt.complete != ref_cnt.complete) + (cnt.occl != ref_cnt.occl) + (cnt.diag != ref_cnt.diag) + !(cache == ref_cache);
	std::printf("%s parcelas %llu draws %llu: aceptadas %llu, desconfiadas %llu, DIFERENCIAS grabacion %llu, contadores/caches %llu, "
	            "perdidos %llu, deudas %llu/%llu\n", off ? "APAGADO" : "weave", (unsigned long long)parcels, (unsigned long long)total_draws,
	            (unsigned long long)accepted, (unsigned long long)distrusted, (unsigned long long)diffs, (unsigned long long)cdiff,
	            (unsigned long long)g_lost.load(), (unsigned long long)cnt.complete, (unsigned long long)ref_cnt.complete);
	for (auto& [k, v]: reasons) std::printf("   motivo %s: %llu\n", k.c_str(), (unsigned long long)v);
	return diffs || cdiff || g_lost ? 1 : 0;
}
