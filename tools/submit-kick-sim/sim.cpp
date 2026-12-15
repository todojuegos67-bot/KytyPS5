// Simulacion de KYTY_SUBMIT_KICK (src/graphics/guest_gpu/submitKick.h, el mismo archivo que usa el
// emulador). Modelo: el hilo de render graba paquetes del juego (draws/dispatches/otros) en el
// cmdbuf abierto; se envia al final de cada envio del juego y en cada espera SRT (flush + esperar a
// la GPU). Con el flag, ademas, antes de un draw/dispatch si la GPU ya termino lo enviado.
// Comprueba en cada caso:
//   1. la secuencia de comandos que llega a la GPU (concatenacion de cmdbufs) es identica byte a
//      byte a la del camino normal (0 diferencias);
//   2. los limites de cmdbuf del camino normal siguen todos (solo se anaden);
//   3. solo se envia antes con la GPU ociosa;
//   4. apagado (every = 0): mismos cmdbufs exactos que el camino normal;
// y estima los ms con los numeros del perfil del 15-12.
// Errores a proposito (--bug N): la prueba tiene que fallar.
#include "graphics/guest_gpu/submitKick.h"

#include <algorithm>
#include <atomic>
#include <mutex>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

using namespace Libs::Graphics;

static int g_bug = 0;

struct Packet {
	uint32_t id;
	uint8_t  kind; // 0 otro, 1 draw/dispatch
	bool     srt_wait;  // antes de este paquete el hilo espera a la GPU (descarga SRT)
	bool     end_sub;   // fin de un envio del juego despues de este paquete
	double   cpu_us, gpu_us;
};

struct Result {
	std::vector<uint32_t>              stream;     // ids en orden de llegada a la GPU
	std::vector<size_t>                boundaries; // posicion en stream de cada envio
	uint64_t                           kicks = 0, kicks_not_idle = 0;
	double                             cpu_end = 0, gpu_idle = 0, cpu_wait = 0;
};

static Result Run(const std::vector<Packet>& pk, uint32_t every, double submit_us) {
	Result               r;
	SubmitKick::State    st;
	double               cpu = 0, gpu_free = 0; // instante en que la GPU acaba lo enviado
	std::vector<uint32_t> open;
	double               open_gpu = 0;
	auto submit = [&](bool kick) {
		if (open.empty()) {
			return;
		}
		if (kick && g_bug == 2 && open.size() > 1) {
			std::swap(open[open.size() - 1], open[open.size() - 2]); // bug: reordena
		}
		r.stream.insert(r.stream.end(), open.begin(), open.end());
		r.boundaries.push_back(r.stream.size());
		const double start = std::max(cpu + submit_us, gpu_free);
		if (cpu + submit_us > gpu_free) r.gpu_idle += cpu + submit_us - gpu_free;
		gpu_free = start + open_gpu;
		open.clear();
		open_gpu = 0;
	};
	for (const auto& p: pk) {
		const bool gpu_idle = gpu_free <= cpu;
		bool       checked_idle = false;
		const bool kick = SubmitKick::Step(st, g_bug == 4 && every == 0 ? 32u : every, p.kind == 1, [&] {
			checked_idle = true;
			return g_bug == 3 ? true : gpu_idle; // bug 3: ignora si la GPU esta ocupada
		});
		if (kick) {
			r.kicks++;
			if (!gpu_idle) r.kicks_not_idle++;
			submit(true);
			if (g_bug == 1) continue; // bug: se pierde el paquete
		}
		(void)checked_idle;
		if (p.srt_wait) {
			submit(false);
			if (gpu_free > cpu) {
				r.cpu_wait += gpu_free - cpu;
				cpu = gpu_free;
			}
		}
		open.push_back(p.id);
		open_gpu += p.gpu_us;
		cpu += p.cpu_us;
		if (p.end_sub) submit(false);
	}
	submit(false);
	r.cpu_end = std::max(cpu, gpu_free);
	return r;
}

// Un fotograma con los numeros del perfil: 3456 paquetes, 46 envios, 2 esperas SRT.
static std::vector<Packet> Frame(std::mt19937_64& rng, uint32_t n, uint32_t subs, uint32_t waits, double cpu_ms,
                                 double gpu_ms) {
	std::vector<Packet> pk(n);
	std::exponential_distribution<double> ex(1.0);
	double cs = 0, gs = 0;
	for (uint32_t i = 0; i < n; i++) {
		pk[i].id     = i;
		pk[i].kind   = (rng() % 100) < 35 ? 1 : 0;
		pk[i].cpu_us = ex(rng);
		pk[i].gpu_us = pk[i].kind ? ex(rng) * 2.0 : ex(rng) * 0.1;
		cs += pk[i].cpu_us;
		gs += pk[i].gpu_us;
	}
	for (auto& p: pk) {
		p.cpu_us *= cpu_ms * 1000.0 / cs;
		p.gpu_us *= gpu_ms * 1000.0 / gs;
	}
	for (uint32_t i = 0; i < subs; i++) pk[rng() % n].end_sub = true;
	pk[n - 1].end_sub = true;
	for (uint32_t i = 0; i < waits; i++) pk[1 + rng() % (n - 1)].srt_wait = true;
	return pk;
}

static bool Check(const std::vector<Packet>& pk, uint32_t every, uint64_t& errors) {
	const auto base = Run(pk, 0, 30);
	const auto on   = Run(pk, every, 30);
	bool       ok   = true;
	if (on.stream != base.stream) ok = false;                  // 1
	for (auto b: base.boundaries)                                // 2
		if (!std::binary_search(on.boundaries.begin(), on.boundaries.end(), b)) ok = false;
	if (on.kicks_not_idle != 0) ok = false;                      // 3
	if (every != 0 && on.boundaries.size() != base.boundaries.size() + on.kicks) {
		// cada envio adelantado es exactamente un limite nuevo (o vacio: no hay paquetes, no cuenta)
		if (on.boundaries.size() > base.boundaries.size() + on.kicks) ok = false;
	}
	const auto off = Run(pk, 0, 30);                             // 4
	if (off.stream != base.stream || off.boundaries != base.boundaries || off.kicks != 0) ok = false;
	if (!ok) errors++;
	return ok;
}


// Dos CP (graficos y async) con el planificador compartido y el mutex del renderer. Cada uno graba
// paquetes; los del juego toman el mutex (como RendererScope); el envio adelantado llama Flush.
// Cuenta los Flush hechos sin tener el mutex. --old: la condicion anterior (sin mirar el async).
struct SharedSched {
	std::mutex            mutex;
	std::atomic<int>      owner {-1};
	std::atomic<uint64_t> flush_unlocked {0}, flushes {0}, records {0};
	void Flush(int who) {
		flushes++;
		if (owner.load() != who) flush_unlocked++;
	}
	void Record(int who) {
		records++;
		if (owner.load() != who) flush_unlocked++; // grabar sin el mutex tambien es carrera
	}
};
static bool g_old = false;
static uint64_t RaceRun(uint64_t seed, bool async_configured, uint64_t& flushes) {
	SharedSched sh;
	auto cp = [&](int who, bool async_thread) {
		std::mt19937_64 rng(seed * 31 + who);
		SubmitKick::State st;
		const bool allowed = g_old ? (true /* IsGpuThread() es true en los dos */)
		                           : SubmitKick::Allowed(true, async_thread, async_configured, false);
		const uint32_t every = allowed ? 1 + rng() % 8 : 0;
		for (int i = 0; i < 20000; i++) {
			if (SubmitKick::Step(st, every, rng() & 1, [&] { return (rng() & 3) == 0; })) {
				if (g_old) {
					sh.Flush(who); // codigo anterior: entre paquetes, sin RendererScope
				} else {
					std::lock_guard l(sh.mutex); // RendererScope (con async) 
					sh.owner = who;
					sh.Flush(who);
					sh.owner = -1;
				}
			}
			std::lock_guard l(sh.mutex);
			sh.owner = who;
			sh.Record(who);
			sh.owner = -1;
		}
	};
	if (async_configured) {
		std::thread a(cp, 1, true);
		cp(0, false);
		a.join();
	} else {
		cp(0, false);
	}
	flushes += sh.flushes;
	return sh.flush_unlocked;
}

int main(int argc, char** argv) {
	uint64_t seed   = 0x5eed2026121501ull;
	uint32_t frames = 20000;
	for (int i = 1; i < argc; i++) {
		if (!std::strcmp(argv[i], "--bug") && i + 1 < argc) g_bug = std::atoi(argv[++i]);
		else if (!std::strcmp(argv[i], "--seed") && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 0);
		else if (!std::strcmp(argv[i], "--old")) g_old = true;
		else if (!std::strcmp(argv[i], "--frames") && i + 1 < argc) frames = std::atoi(argv[++i]);
	}
	// Step frente a una referencia escrita aparte, millones de llamadas.
	uint64_t step_err = 0, steps = 0;
	{
		std::mt19937_64 rng(seed ^ 1);
		for (uint32_t c = 0; c < 2000; c++) {
			const uint32_t every = rng() % 70;
			SubmitKick::State st;
			uint32_t ref_since = 0;
			for (uint32_t i = 0; i < 2000; i++, steps++) {
				const bool dd = rng() & 1, idle = rng() & 1;
				bool called = false;
				const bool got = SubmitKick::Step(st, g_bug == 5 ? every + 1 : every, dd, [&] { called = true; return idle; });
				bool want = false, want_call = false;
				if (every != 0 && dd && ++ref_since >= every) { ref_since = 0; want_call = true; want = idle; }
				if (got != want || called != want_call) step_err++;
			}
		}
		const char* bad[] = {"", "0", "-3", "abc", "12x", "0x10"};
		for (auto* b: bad) if (SubmitKick::ParseEvery(b) != 0) step_err++;
		if (SubmitKick::ParseEvery(nullptr) != 0 || SubmitKick::ParseEvery("32") != 32 ||
		    SubmitKick::ParseEvery("999999") != 4096) step_err++;
	}
	uint64_t race = 0, race_flushes = 0;
	for (uint32_t c = 0; c < 200; c++) race += RaceRun(seed + c, c % 2 == 0, race_flushes);
	std::printf("[sim] dos CP (graficos + async, mutex compartido)%s: %" PRIu64 " Flush adelantados, %" PRIu64
	            " sin el mutex\n", g_old ? " [codigo anterior]" : "", race_flushes, race);
	// Fotogramas: semillas nuevas, 4 hilos (TSan: cada hilo su estado, como el thread_local real).
	const uint32_t   threads = 4;
	std::vector<uint64_t> errs(threads), packets(threads);
	std::vector<double> idle_b(threads), idle_o(threads), wait_b(threads), wait_o(threads), t_b(threads), t_o(threads);
	std::vector<std::thread> pool;
	for (uint32_t t = 0; t < threads; t++) {
		pool.emplace_back([&, t] {
			std::mt19937_64 rng(seed + 0x9e3779b97f4a7c15ull * (t + 1));
			for (uint32_t f = t; f < frames; f += threads) {
				const uint32_t every = (f % 5 == 0) ? 0u : (1u + rng() % 128);
				// perfil 15-12: CPU sin esperas 24,6 ms/f, GPU 23,7 ms/f, 46 envios, 2 esperas SRT
				const bool profile = (f % 2 == 0);
				auto pk = profile ? Frame(rng, 3456, 46, 2, 24.6, 23.7)
				                  : Frame(rng, 50 + rng() % 4000, rng() % 80, rng() % 6, 1 + (rng() % 300) / 10.0,
				                          1 + (rng() % 300) / 10.0);
				Check(pk, every, errs[t]);
				packets[t] += pk.size();
				if (profile && every == 0) {
					auto b = Run(pk, 0, 30), o = Run(pk, 32, 30);
					idle_b[t] += b.gpu_idle; idle_o[t] += o.gpu_idle;
					wait_b[t] += b.cpu_wait; wait_o[t] += o.cpu_wait;
					t_b[t] += b.cpu_end; t_o[t] += o.cpu_end;
				}
			}
		});
	}
	for (auto& th: pool) th.join();
	uint64_t e = 0, p = 0;
	double ib = 0, io = 0, wb = 0, wo = 0, tb = 0, to = 0;
	for (uint32_t t = 0; t < threads; t++) {
		e += errs[t]; p += packets[t]; ib += idle_b[t]; io += idle_o[t]; wb += wait_b[t]; wo += wait_o[t];
		tb += t_b[t]; to += t_o[t];
	}
	const double nf = frames / 10.0; // fotogramas de perfil con every = 0 (f % 10 == 0)
	std::printf("[sim] semilla 0x%" PRIx64 " bug %d | Step: %" PRIu64 " llamadas, %" PRIu64
	            " errores | fotogramas %u, paquetes %" PRIu64 ", fotogramas con diferencias %" PRIu64 "\n",
	            seed, g_bug, steps, step_err, frames, p, e);
	std::printf("[sim] modelo del perfil (K=32): GPU ociosa %.2f -> %.2f ms/f, espera CPU %.2f -> %.2f ms/f, "
	            "fotograma %.2f -> %.2f ms\n",
	            ib / nf / 1000, io / nf / 1000, wb / nf / 1000, wo / nf / 1000, tb / nf / 1000, to / nf / 1000);
	return (e == 0 && step_err == 0 && race == 0) ? 0 : 1;
}
