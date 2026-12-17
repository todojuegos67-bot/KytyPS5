// wolv-weave-b (2e): simulacion de las puertas de las estaticas del draw con el codigo REAL de weave.h/weave.cpp
// (OffGpuThread, KeepsOut, Distrust, TakeDistrust, t_thread, g_active). Modelo de los sitios: cada uno con su
// estatica NO atomica como en la maquina. Sitios de ESTADO (memo de sync, last_key, presupuestos, flip, sondeo
// bindless...): `if (!Weave::KeepsOut(..)) { usa y cambia la estatica; aporta a la grabacion }`. Sitios de
// DIAGNOSTICO: `if (!Weave::OffGpuThread()) { contador++, linea }` (sin aporte a la grabacion).
// Camino: un scout corta parcelas de draws; 8 workers las traducen por delante (lecturas de la memoria del juego con
// sus versiones, grabacion propia, TakeDistrust tras cada draw); el hilo GPU empalma en orden: acepta si ningun draw
// se desconfio y las versiones de lo leido siguen igual; si no, traduce el mismo. Hilo del juego: escribe, libera y
// vuelve a mapear paginas a la vez. Referencia de un hilo: cada draw traducido en su turno, con la memoria de ese
// momento y sus propias estaticas. Se exige: grabacion final == referencia y estaticas de estado == referencia.
#include "local/weave.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <random>
#include <thread>
#include <vector>
#ifndef BUGX
#define BUGX 0
#endif
static constexpr uint32_t Pages = 64, PageWords = 32, Draws = 16, StateSites = 20, DiagSites = 20, Workers = 8;
struct Page { std::atomic<uint32_t> w[PageWords]; std::atomic<uint32_t> version {0}; std::atomic<bool> mapped {true}; };
static Page g_mem[Pages];
static std::mutex g_game;
static uint32_t Mix(uint32_t a, uint32_t b) { a ^= b + 0x9e3779b9u + (a << 6) + (a >> 2); return a * 0x5bd1e995u; }
// Las estaticas de los sitios (como las del codigo: no atomicas, sin candado).
struct Sites { uint32_t memo[StateSites] {}; uint64_t diag[DiagSites] {}; };
static Sites g_sites;  // las del juego (las del hilo GPU)
struct Draw { uint32_t page[3], word[3]; uint32_t state_mask, diag_mask; };
struct Read { uint32_t page, version; };
// Puertas: las reales salvo con un error metido.
static bool GateState(const char* why) {
#if BUGX == 1
	(void)why; return false;                                       // el worker entra en la estatica
#elif BUGX == 2
	return Weave::OffGpuThread();                                  // sale pero no desconfia
#else
	return Weave::KeepsOut(why);
#endif
}
static bool GateDiag() {
#if BUGX == 4
	return true;                                                   // diagnostico sin puerta
#else
	return !Weave::OffGpuThread();
#endif
}
// La traduccion de un draw (la misma funcion en workers, hilo GPU y referencia, con sus estaticas).
static bool Translate(const Draw& d, Sites& s, bool gated, std::vector<uint32_t>& out, std::vector<Read>* reads) {
	uint32_t h = 0;
	for (int i = 0; i < 3; ++i) {
		auto& p = g_mem[d.page[i]];
		const uint32_t v0 = p.version.load(std::memory_order_acquire);
		if (!p.mapped.load(std::memory_order_acquire)) { if (gated && Weave::OffGpuThread()) Weave::Distrust("memoria"); return false; }
		const uint32_t w = p.w[d.word[i]].load(std::memory_order_relaxed);
		if (reads) reads->push_back({d.page[i], v0});
		h = Mix(h, w);
	}
	for (uint32_t k = 0; k < StateSites; ++k) if (d.state_mask >> k & 1) {
		if (gated && GateState("estado")) continue;
		const bool changed = s.memo[k] != h; s.memo[k] = h; h = Mix(h, changed ? k + 1 : 0);
	}
	for (uint32_t k = 0; k < DiagSites; ++k) if (d.diag_mask >> k & 1) {
		if (gated && !GateDiag()) continue;
		s.diag[k]++;
	}
	out.push_back(h);
	return true;
}
struct ParcelW { std::vector<Draw> draws; std::vector<uint32_t> rec; std::vector<Read> reads; std::atomic<int> state {0}; bool distrusted = false; };
int main(int argc, char** argv) {
	const uint64_t parcels = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200000;
	const bool off = argc > 2 && argv[2][0] == 'o'; // apagado: sin weave, el hilo GPU traduce todo con las puertas
	for (auto& p: g_mem) for (auto& w: p.w) w = 1;
	std::vector<ParcelW> ring(4096);
	std::atomic<uint64_t> cut {0}, next_take {0}, spliced {0};
	std::atomic<bool> stop {false};
	std::mt19937_64 rs(7);
	auto make = [&](ParcelW& p, std::mt19937_64& r) {
		p.draws.resize(Draws); p.rec.clear(); p.reads.clear(); p.distrusted = false;
		const bool stateful = r() % 8 == 0; // 1 de cada 8 parcelas toca un sitio de estado
		for (auto& d: p.draws) {
			for (int i = 0; i < 3; ++i) { d.page[i] = r() % Pages; d.word[i] = r() % PageWords; }
			d.state_mask = stateful && r() % 4 == 0 ? 1u << (r() % StateSites) : 0;
			d.diag_mask = r() % 2 ? 1u << (r() % DiagSites) : 0;
		}
	};
	if (!off) Weave::g_active.store(true);
	std::vector<std::thread> workers;
	for (uint32_t wi = 0; wi < Workers && !off; ++wi) workers.emplace_back([&, wi] {
		Weave::t_thread = Weave::Thread::Worker;
		Sites own {}; // nunca deberian usarse (el worker no entra en las estaticas): se pasan las del juego
		(void)own;
		for (;;) {
			uint64_t n = next_take.load();
			if (n >= cut.load(std::memory_order_acquire)) { if (stop.load()) return; std::this_thread::yield(); continue; }
			if (!next_take.compare_exchange_weak(n, n + 1)) continue;
			auto& p = ring[n % ring.size()];
			bool bad = false;
			for (const auto& d: p.draws) {
				if (!Translate(d, g_sites, true, p.rec, &p.reads)) bad = true;
#if BUGX == 3
				if (&d == &p.draws.front() && Weave::TakeDistrust()) bad = true; // solo mira el primer draw
#else
				if (Weave::TakeDistrust() != nullptr) bad = true;
#endif
			}
#if BUGX == 3
			(void)Weave::TakeDistrust();
#endif
			p.distrusted = bad;
			p.state.store(2, std::memory_order_release);
		}
	});
	std::thread game([&] {
		std::mt19937_64 r(99);
		while (!stop.load()) {
			std::this_thread::sleep_for(std::chrono::microseconds(20)); // el juego va a su ritmo, no en bucle cerrado
			std::lock_guard l(g_game);
			auto& p = g_mem[r() % Pages];
			switch (r() % 8) {
			case 0: if (r() % 64) break; p.mapped.store(false, std::memory_order_release); p.version.fetch_add(1, std::memory_order_release); break;
			case 1: p.mapped.store(true, std::memory_order_release); p.version.fetch_add(1, std::memory_order_release); break;
			default: p.w[r() % PageWords].store(uint32_t(r()), std::memory_order_relaxed); p.version.fetch_add(1, std::memory_order_release);
			}
		}
	});
	Sites ref {};
	std::vector<uint32_t> out, ref_out;
	uint64_t accepted = 0, distrusted = 0, diffs = 0, ref_state_draws = 0;
	for (uint64_t n = 0; n < parcels; ++n) {
		auto& p = ring[n % ring.size()];
		if (n >= ring.size()) { /* el hueco ya se empalmo */ }
		make(p, rs);
		p.state.store(1);
		if (!off) cut.store(n + 1, std::memory_order_release);
		// el hilo GPU va unas parcelas por detras del scout: empalma la n - 64
		auto splice = [&](uint64_t k) {
			auto& q = ring[k % ring.size()];
			if (!off) while (q.state.load(std::memory_order_acquire) != 2) std::this_thread::yield();
			std::lock_guard l(g_game);
			bool ok = !off && !q.distrusted;
			if (ok) for (const auto& rd: q.reads) if (g_mem[rd.page].version.load() != rd.version) { ok = false; break; }
#if BUGX == 5
			if (!off && !q.distrusted) ok = true;              // el empalme no revalida lo leido
#endif
			std::vector<uint32_t> mine;
			for (const auto& d: q.draws) {
				ref_state_draws += d.state_mask != 0;
				if (!Translate(d, ref, false, ref_out, nullptr)) ref_out.push_back(0xdead);
			}
			if (ok) { ++accepted; out.insert(out.end(), q.rec.begin(), q.rec.end()); }
			else {
				++distrusted; (void)Weave::TakeDistrust();
				for (const auto& d: q.draws) if (!Translate(d, g_sites, true, out, nullptr)) out.push_back(0xdead);
				if (Weave::TakeDistrust() != nullptr) ++diffs; // el hilo GPU nunca desconfia
			}
			if (out.size() != ref_out.size()) { ++diffs; out.resize(ref_out.size()); }
		};
		if (n >= 64) splice(n - 64);
		if (n + 1 == parcels) for (uint64_t k = n >= 63 ? n - 63 : 0; k <= n; ++k) splice(k);
	}
	stop.store(true);
	for (auto& t: workers) t.join();
	game.join();
	for (size_t i = 0; i < out.size(); ++i) diffs += out[i] != ref_out[i];
	uint64_t state_diffs = 0, diag_seen = 0;
	for (uint32_t k = 0; k < StateSites; ++k) state_diffs += g_sites.memo[k] != ref.memo[k];
	for (uint32_t k = 0; k < DiagSites; ++k) { diag_seen += g_sites.diag[k]; if (g_sites.diag[k] > ref.diag[k]) ++state_diffs; }
	std::printf("%s parcelas %llu draws %llu: aceptadas %llu, desconfiadas %llu, draws con estado %llu, DIFERENCIAS grabacion %llu, "
	            "estaticas %llu (diag vistos %llu de %llu)\n", off ? "APAGADO" : "weave",
	            (unsigned long long)parcels, (unsigned long long)(parcels * Draws), (unsigned long long)accepted,
	            (unsigned long long)distrusted, (unsigned long long)ref_state_draws, (unsigned long long)diffs,
	            (unsigned long long)state_diffs, (unsigned long long)diag_seen, 0ull + [&] { uint64_t s = 0; for (auto v: ref.diag) s += v; return s; }());
	if (off && (accepted != 0 || diag_seen != [&] { uint64_t s = 0; for (auto v: ref.diag) s += v; return s; }())) return 1;
	return diffs || state_diffs ? 1 : 0;
}
