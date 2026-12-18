// Simulacion del censo de dispatches (wolv-weave-c) con la cabecera REAL src/local/weave-dispatch-census.h.
// Dos hilos (cola grafica y cola de computo) ejecutan flujos al azar de dispatches: rt, suspendidos por SRT (y
// repetidos despues), lecturas del SRT con bytes de la GPU o limpios, indirectos (y el indirecto que llama al directo),
// saltados; mas draws entre medias con lecturas del SRT (no deben contar). Un tercer hilo saca informes a la vez.
// Referencia: el modelo calcula cada clase por su cuenta. 0 diferencias = OK. BUGX=n mete errores.
#include "local/weave-dispatch-census.h"
#include <cstdlib>
#include <random>
#include <thread>
#include <vector>
using namespace Weave::DispatchCensus;
static int BUGX = 0;
struct Ref { uint64_t n[2][KCount] {}, sampled[2] {}, sgpu[2] {}, reads = 0, rgpu = 0; };
static std::atomic<bool> g_active{true};

// Un dispatch como lo hace graphicsRun/renderCompute/pipelineCache con los ganchos.
static void Dispatch(std::mt19937_64& r, bool compute, Ref& ref, bool active) {
	const int  kind    = static_cast<int>(r() % 100);
	const bool indirect = (r() & 3) == 0;
	const bool nested  = indirect && (r() % 5 == 0); // KYTY_INDIRECT_THREADS_ON_CPU: indirecto -> directo
	const bool deferred = kind < 15, rt = kind >= 15 && kind < 25, skipped = kind >= 25 && kind < 30;
	const int  reads   = static_cast<int>(r() % 12);
	std::vector<bool> gpu(reads);
	for (auto&& g: gpu) g = (r() % 9) == 0;
	const uint64_t seq_before = t_state.seq;
	{
		Scope outer(active, indirect, compute);
		std::optional<Scope> inner;
		if (nested) inner.emplace((r() & 1) ? active : false, false, compute);
		const bool probing = Probing();
		bool any_gpu = false;
		if (!deferred) {
			for (int i = 0; i < reads; i++) {
				if (BUGX == 1 ? true : Probing()) NoteSrtRead(gpu[i]);
				any_gpu |= gpu[i];
			}
			if (!skipped) NoteRan();
			if (rt && BUGX != 2) NoteRt();
		} else {
			for (int i = 0; i < reads / 2; i++) if (Probing()) NoteSrtRead(gpu[i]);
			if (BUGX != 3) NoteDeferred();
		}
		if (!active) return;
		// referencia
		const bool probe = (seq_before % SampleEvery) == 0;
		if (probe != probing && BUGX == 0) { std::fprintf(stderr, "DIF muestra\n"); std::exit(1); }
		bool sgpu = false;
		if (probe) {
			const int nr = deferred ? reads / 2 : reads;
			for (int i = 0; i < nr; i++) { ref.reads++; if (gpu[i]) { ref.rgpu++; sgpu = true; } }
		}
		Kind k = rt && !deferred ? KRt : deferred ? KSrtWait : skipped ? KSkipped : sgpu ? KSrtGpu : indirect ? KIndirect : KClean;
		const int q = compute ? 1 : 0;
		ref.n[q][k]++;
		if (probe && k != KRt && k != KSrtWait && k != KSkipped) { ref.sampled[q]++; if (sgpu) ref.sgpu[q]++; }
		(void)any_gpu;
	}
	if (BUGX == 4) t_state.depth = 1; // dejar la profundidad colgada
}
static void Draw(std::mt19937_64& r) { // un draw lee el SRT: fuera del censo
	for (int i = 0; i < 4; i++) if (Probing()) NoteSrtRead((r() & 1) != 0);
}

int main(int argc, char** argv) {
	if (const char* b = std::getenv("BUGX")) BUGX = std::atoi(b);
	const uint64_t N = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const uint64_t seed = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	Ref ref[2];
	uint64_t got_n[2][KCount] {}, got_s[2] {}, got_g[2] {}, got_reads = 0, got_rgpu = 0;
	std::atomic<int> running {2};
	std::mutex m;
	// el informe saca los contadores a la vez (exchange): se acumulan aqui
	auto drain = [&] {
		std::lock_guard l(m);
		auto& c = g_counters;
		for (int q = 0; q < 2; q++) {
			for (uint32_t k = 0; k < KCount; k++) { got_n[q][k] += c.n[q][k].exchange(0); c.ns[q][k].exchange(0); }
			got_s[q] += c.sampled[q].exchange(0); got_g[q] += c.sampled_gpu[q].exchange(0);
		}
		got_reads += c.srt_reads.exchange(0); got_rgpu += c.srt_reads_gpu.exchange(0);
		c.wait_ns.exchange(0); c.waits.exchange(0);
	};
	auto run = [&](int who) {
		std::mt19937_64 r(seed * 7 + who);
		for (uint64_t i = 0; i < N; i++) {
			const bool active = (i / 5000) % 7 != 3; // tramos con el weave apagado: nada cuenta
			if (r() % 3 == 0) Draw(r);
			Dispatch(r, who == 1, ref[who], active);
			if (t_state.depth != 0 && BUGX != 4) { std::fprintf(stderr, "profundidad colgada\n"); std::exit(1); }
			if (r() % 50 == 0) NoteSrtWait(1000);
		}
		running--;
	};
	std::thread a(run, 0), b(run, 1);
	std::thread rep([&] { while (running.load()) { drain(); std::this_thread::yield(); } });
	a.join(); b.join(); rep.join(); drain();
	// el informe de verdad, sobre contadores vacios, no debe romper
	FILE* devnull = std::fopen("/dev/null", "w"); Report(0.0, devnull); std::fclose(devnull);
	uint64_t dif = 0, total = 0;
	Ref sum; for (int w = 0; w < 2; w++) { for (int q = 0; q < 2; q++) { for (uint32_t k = 0; k < KCount; k++) sum.n[q][k] += ref[w].n[q][k]; sum.sampled[q] += ref[w].sampled[q]; sum.sgpu[q] += ref[w].sgpu[q]; } sum.reads += ref[w].reads; sum.rgpu += ref[w].rgpu; }
	for (int q = 0; q < 2; q++) { for (uint32_t k = 0; k < KCount; k++) { dif += got_n[q][k] != sum.n[q][k]; total += got_n[q][k]; } dif += got_s[q] != sum.sampled[q]; dif += got_g[q] != sum.sgpu[q]; }
	dif += got_reads != sum.reads; dif += got_rgpu != sum.rgpu;
	std::printf("dispatches contados %llu; clases g: rt %llu espera %llu srt-gpu %llu ind %llu limpio %llu salt %llu; muestra %llu (gpu %llu); lecturas %llu; DIFERENCIAS %llu\n",
	    (unsigned long long)total, (unsigned long long)got_n[0][KRt], (unsigned long long)got_n[0][KSrtWait], (unsigned long long)got_n[0][KSrtGpu],
	    (unsigned long long)got_n[0][KIndirect], (unsigned long long)got_n[0][KClean], (unsigned long long)got_n[0][KSkipped],
	    (unsigned long long)got_s[0], (unsigned long long)got_g[0], (unsigned long long)got_reads, (unsigned long long)dif);
	return dif == 0 ? 0 : 1;
}
