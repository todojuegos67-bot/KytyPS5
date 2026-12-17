// wolv-weave-b pieza (e): simulacion de los executors por hilo (weave-executors.h real). Parcelas traducidas en
// paralelo por T workers, cada uno con sus executors, comparadas con la traduccion en un solo hilo; el hilo GPU traduce
// a la vez lo suyo en los executors del renderizador. Las parcelas leen memoria del juego que otro hilo escribe y libera
// mientras tanto (version por pagina, como las lecturas vigiladas): al empalmar, una lectura que cambio desconfia de la
// parcela y el hilo GPU la traduce en orden. Errores metidos: -DBUG=1..3 (y 4..5 por run.sh sobre el codigo real).
#include "weave-executors.h"

#include <atomic>
#include <mutex>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
#include <vector>

extern "C" {
volatile std::atomic_uint32_t kyty_local_weave_mode {0};
volatile std::atomic_uint32_t kyty_local_weave_workers {0};
volatile std::atomic_uint32_t kyty_local_weave_calls {0};
}

#ifndef BUG
#define BUG 0
#endif

using Libs::Graphics::RenderContext;

static constexpr uint32_t Pages = 1u << 16;
static std::mutex         g_quiet; // el hilo GPU lo toma al empalmar: la memoria quieta en ese instante
static std::atomic<uint64_t> g_ver[Pages];  // impar mientras cambia; +2 por escritura o liberacion
static std::atomic<uint64_t> g_val[Pages];  // valor (0xdead... liberada)

struct Read {
	uint32_t page;
	uint64_t ver;
};
struct Parcel {
	std::vector<uint64_t> keys;
	std::vector<uint32_t> pages;
	// resultado del worker
	std::vector<uint64_t> out;
	std::vector<Read>     reads;
	bool                  bad = false; // lectura en curso de cambio: desconfiada ya en el worker
	std::atomic<bool>     done {false};
};

static void MakeParcel(uint64_t i, Parcel& p) {
	std::mt19937_64 r(i * 0x9e3779b97f4a7c15ull + 1);
	const uint32_t  n = 1 + static_cast<uint32_t>(r() % 128);
	p.keys.resize(n);
	p.pages.resize(n);
	for (uint32_t k = 0; k < n; k++) {
		p.keys[k]  = r() % 24;
		p.pages[k] = static_cast<uint32_t>(r() % Pages);
	}
}

// Una parcela traducida con los executors del hilo (los que RenderContext da a este hilo).
static void Translate(RenderContext& ctx, Parcel& p, bool record_reads) {
	p.out.clear();
	p.reads.clear();
	p.bad = false;
	for (size_t k = 0; k < p.keys.size(); k++) {
		const uint32_t pg = p.pages[k];
		const uint64_t v1 = g_ver[pg].load(std::memory_order_acquire);
		const uint64_t val = g_val[pg].load(std::memory_order_acquire);
		if (record_reads) {
			const uint64_t v2 = g_ver[pg].load(std::memory_order_acquire);
			if ((v1 & 1) != 0 || v1 != v2) p.bad = true;
			p.reads.push_back({pg, v1});
		}
		ctx.GetRenderExecutor().Draw((p.keys[k] ^ (val & 0xff)) % 24 + (val == 0xdeadull ? 1000 : 0), p.out);
	}
}

int main(int argc, char** argv) {
	const uint64_t parcels = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2000000;
	const uint32_t workers = argc > 2 ? static_cast<uint32_t>(std::atoi(argv[2])) : 8;
	RenderContext  ctx;
	for (uint32_t i = 0; i < Pages; i++) g_val[i] = i * 7;

	// --- Apagado: con KYTY_WEAVE a 0, un hilo con executors puestos sigue usando los del renderizador.
	uint64_t off_wrong = 0;
	{
		Weave::WorkerExecutors w(ctx);
		Weave::WorkerExecutors::Bind b(w, true, false);
		for (int i = 0; i < 1000; i++)
			if (&ctx.GetRenderExecutor() != &ctx.DefaultRenderExecutor() ||
			    &ctx.GetComputeRenderExecutor() != &ctx.DefaultComputeRenderExecutor())
				off_wrong++;
	}
	if (RenderContext::ThreadExecutors() != nullptr) off_wrong++;
	kyty_local_weave_mode = 1;

	std::vector<Parcel> ps(parcels);

	std::atomic<uint64_t> next {0};
	std::atomic<bool>     stop {false};
	// El juego: escribe y libera paginas mientras el lector/los workers van por delante.
	std::thread game([&] {
		std::mt19937_64 r(77);
		while (!stop.load(std::memory_order_relaxed)) {
			const uint32_t pg = static_cast<uint32_t>(r() % 4096); // el juego escribe sobre todo en unas pocas paginas
			std::lock_guard quiet(g_quiet);
			g_ver[pg].fetch_add(1, std::memory_order_acq_rel); // impar
			g_val[pg].store((r() & 3) == 0 ? 0xdeadull : r(), std::memory_order_release);
			g_ver[pg].fetch_add(1, std::memory_order_acq_rel);
			std::this_thread::yield();
		}
	});
	std::vector<std::thread> ws;
	uint64_t wrong_exec = 0;
	std::atomic<uint64_t> wrong_exec_a {0};
	for (uint32_t t = 0; t < workers; t++)
		ws.emplace_back([&] {
			Weave::WorkerExecutors mine(ctx);
			for (;;) {
				const uint64_t i = next.fetch_add(1, std::memory_order_relaxed);
				if (i >= parcels) break;
				MakeParcel(i, ps[i]);
#if BUG == 3
				Translate(ctx, ps[i], true); // sin executors propios: comparte los del renderizador
#else
				{
					Weave::WorkerExecutors::Bind b(mine, BUG != 1, false);
					if (&ctx.GetRenderExecutor() != &mine.Draw()) wrong_exec_a++;
					Translate(ctx, ps[i], true);
				}
				if (RenderContext::ThreadExecutors() != nullptr) wrong_exec_a++;
#endif
				ps[i].done.store(true, std::memory_order_release);
			}
		});

	// El hilo GPU: empalma en orden; traduce a la vez lo suyo en el executor del renderizador (y lo compara con un
	// executor de referencia de un solo hilo); una parcela desconfiada la traduce el mismo, en orden.
	Weave::WorkerExecutors ref(ctx), redo(ctx);
	Libs::Graphics::RenderExecutor gpu_ref(ctx);
	std::vector<uint64_t> gpu_out, gpu_ref_out;
	uint64_t commands = 0, seq_hash = 0xcbf29ce484222325ull;
	uint64_t diffs = 0, accepted = 0, distrusted = 0, gpu_diffs = 0;
	for (uint64_t i = 0; i < parcels; i++) {
		while (!ps[i].done.load(std::memory_order_acquire)) std::this_thread::yield();
		Parcel& p = ps[i];
		gpu_out.clear();
		ctx.GetRenderExecutor().Draw(i % 24, gpu_out);
		gpu_ref_out.clear();
		gpu_ref.Draw(i % 24, gpu_ref_out);
		if (gpu_out != gpu_ref_out) gpu_diffs++;
		// La comprobacion de confianza del empalme (y su referencia de un solo hilo) con la memoria quieta: el juego
		// no escribe dentro (en el emulador, el hilo GPU empalma entre escrituras observadas por las versiones).
		std::lock_guard quiet(g_quiet);
		bool ok = !p.bad;
#if BUG != 2
		for (const Read& r: p.reads)
			if (g_ver[r.page].load(std::memory_order_acquire) != r.ver) ok = false;
#endif
		// Referencia: la parcela traducida en un solo hilo ahora, con lo que la memoria vale ahora.
		Parcel q;
		q.keys  = p.keys;
		q.pages = p.pages;
		{
			Weave::WorkerExecutors::Bind b(ref, true, false);
			Translate(ctx, q, true);
		}
		if (q.bad) diffs++; // (imposible con la memoria quieta)
		const std::vector<uint64_t>* got = &p.out;
		if (ok) {
			accepted++;
		} else {
			distrusted++;
			Parcel z;
			z.keys  = p.keys;
			z.pages = p.pages;
			Weave::WorkerExecutors::Bind b(redo, true, false);
			Translate(ctx, z, false);
			p.out = z.out;
		}
		if (*got != q.out) diffs++;
		commands += q.out.size();
		for (uint64_t c: q.out) seq_hash = (seq_hash ^ c) * 0x100000001b3ull;
		std::vector<uint64_t>().swap(p.out);
		std::vector<uint64_t>().swap(p.keys);
		std::vector<uint32_t>().swap(p.pages);
		std::vector<Read>().swap(p.reads);
	}
	stop = true;
	game.join();
	for (auto& t: ws) t.join();
	wrong_exec = wrong_exec_a.load();
	std::printf("parcelas=%" PRIu64 " workers=%u aceptadas=%" PRIu64 " desconfiadas=%" PRIu64 " comandos=%" PRIu64 " hash=%016" PRIx64 "\n", parcels,
	            workers, accepted, distrusted, commands, seq_hash);
	std::printf("diferencias=%" PRIu64 " hilo_gpu_diferencias=%" PRIu64 " executor_equivocado=%" PRIu64 " apagado_mal=%" PRIu64 "\n",
	            diffs, gpu_diffs, wrong_exec, off_wrong);
	const bool fail = diffs != 0 || gpu_diffs != 0 || wrong_exec != 0 || off_wrong != 0;
	std::printf("%s\n", fail ? "DIFERENCIAS" : "0 DIFERENCIAS");
	return fail ? 1 : 0;
}
