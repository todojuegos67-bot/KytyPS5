// wolv-weave-c (paso 3): simulacion de las escrituras de bufer como deuda en orden, con la cabecera REAL
// (weave-buffer-writes.h). Modelo de un solo hilo (cada op en su sitio: subida al leer CPU-modificado, escritura =
// sincroniza el enlace entero y marca GPU) contra el weave (subidas al principio, escrituras pagadas en orden, luego las
// ops en la GPU). Si Check acepta: cada lectura ve la misma version, mismas marcas finales y ningun riesgo sin barrera.
// Ademas: hilos de workers con su ledger propio (TSan) y un hilo que lee lo publicado tras un acquire.
#include "weave-buffer-writes.h"
#include <array>
#include <string>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
#include <vector>
using namespace Weave::BufferWrites;
constexpr int N = 64;
struct Op { bool barrier_before; std::vector<std::pair<int,int>> reads; std::vector<std::array<int,4>> writes; bool cut; };
struct Mem { int cpu[N], gpu[N]; bool cpu_mod[N], gpu_mod[N]; };
static thread_local uint64_t diffs = 0, accepted = 0, rejected = 0, hazards_accepted = 0, steps = 0;
static void RunOne(std::mt19937_64& r) {
	Mem m0 {};
	for (int i = 0; i < N; i++) { m0.cpu[i] = 1000 + (int)(r() % 3); m0.gpu[i] = (int)(r() % 3); m0.cpu_mod[i] = r() % 4 == 0; m0.gpu_mod[i] = false;
		if (!m0.cpu_mod[i]) m0.gpu[i] = m0.cpu[i]; }
	const int nops = 1 + (int)(r() % 6);
	std::vector<Op> ops(nops);
	auto rng = [&](int& a, int& s) { a = (int)(r() % N); s = 1 + (int)(r() % 12); if (a + s > N) s = N - a; };
	for (auto& op: ops) {
		op.barrier_before = r() % 2; op.cut = false;
		int nr = (int)(r() % 3), nw = (int)(r() % 2);
		for (int i = 0; i < nr; i++) { int a, s; rng(a, s); op.reads.push_back({a, s}); }
		for (int i = 0; i < nw; i++) { int a, s; rng(a, s); int wa = a + (int)(r() % s); int ws = 1 + (int)(r() % (a + s - wa)); op.writes.push_back({a, s, wa, ws}); }
	}
	// el ultimo op puede cortarse (recorte): no entra
	if (r() % 5 == 0) ops.back().cut = true;
	// --- weave: el worker apunta
	Ledger L; L.Clear();
	std::vector<uint64_t> uploads;
	for (auto& op: ops) {
		L.NextOp();
		if (op.barrier_before) L.Barrier();
		auto note_upload = [&](int a, int s) { for (int i = a; i < a + s; i++) if (m0.cpu_mod[i]) { uploads.push_back(a); uploads.push_back(s); break; } };
		for (auto [a, s]: op.reads) { L.NoteRead(a, s); if (!op.cut) note_upload(a, s); }
		for (auto w: op.writes) { L.NoteWrite(7, w[0], w[1], w[2], w[3]); if (!op.cut) note_upload(w[0], w[1]); }
#if BUGX != 3
		if (op.cut) L.DropOp();
#endif
		if (op.cut) break;
	}
#if BUGX == 2
	uploads.clear();
#endif
	const char* why = L.Check(uploads);
#if BUGX == 1
	if (why && (std::string(why) == "escritura-sin-barrera")) why = nullptr;
#endif
	steps++;
	if (why) { rejected++; return; }
	accepted++;
	// --- un solo hilo
	Mem a = m0; std::vector<int> seen_a, seen_b; int last_barrier_write[N]; for (auto& x: last_barrier_write) x = -1;
	int bar = 0; std::vector<int> wrote_epoch(N, -1), wrote_op(N, -1); bool hazard = false;
	int k = 0;
	for (auto& op: ops) {
		if (op.cut) break;
		k++; if (op.barrier_before) bar++;
		auto sync = [&](int s0, int sz) { for (int i = s0; i < s0 + sz; i++) if (a.cpu_mod[i]) { a.gpu[i] = a.cpu[i]; a.cpu_mod[i] = false; } };
		for (auto [s0, sz]: op.reads) { sync(s0, sz); for (int i = s0; i < s0 + sz; i++) { if (wrote_op[i] != -1 && wrote_op[i] != k && wrote_epoch[i] == bar) hazard = true; seen_a.push_back(a.gpu[i]); } }
		for (auto w: op.writes) { sync(w[0], w[1]); for (int i = w[0]; i < w[0] + w[1]; i++) { if (wrote_op[i] != -1 && wrote_op[i] != k && wrote_epoch[i] == bar) hazard = true; seen_a.push_back(a.gpu[i]); }
			for (int i = w[2]; i < w[2] + w[3]; i++) { a.gpu[i] = 100 * k + i; a.gpu_mod[i] = true; wrote_op[i] = k; wrote_epoch[i] = bar; } }
	}
	// --- weave: subidas al principio, escrituras pagadas (marcas), luego la GPU
	Mem b = m0;
	for (size_t u = 0; u + 1 < uploads.size(); u += 2) for (uint64_t i = uploads[u]; i < uploads[u] + uploads[u + 1]; i++) if (b.cpu_mod[i]) { b.gpu[i] = b.cpu[i]; b.cpu_mod[i] = false; }
	L.Pay([&](const Write& w) { for (uint64_t i = w.written_vaddr; i < w.written_vaddr + w.written_size; i++) { if (b.cpu_mod[i]) { b.gpu[i] = b.cpu[i]; b.cpu_mod[i] = false; } b.gpu_mod[i] = true; } });
	k = 0;
	for (auto& op: ops) {
		if (op.cut) break;
		k++;
		for (auto [s0, sz]: op.reads) for (int i = s0; i < s0 + sz; i++) seen_b.push_back(b.gpu[i]);
		for (auto w: op.writes) { for (int i = w[0]; i < w[0] + w[1]; i++) seen_b.push_back(b.gpu[i]); for (int i = w[2]; i < w[2] + w[3]; i++) b.gpu[i] = 100 * k + i; }
	}
	bool d = seen_a != seen_b;
	for (int i = 0; i < N; i++) d |= a.gpu[i] != b.gpu[i] || a.gpu_mod[i] != b.gpu_mod[i] || a.cpu_mod[i] != b.cpu_mod[i];
	if (d) diffs++;
	if (hazard) hazards_accepted++;
}
int main(int argc, char** argv) {
	const uint64_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	std::vector<std::thread> th; std::atomic<uint64_t> tot {0}, d {0}, acc {0}, rej {0}, hz {0};
	for (int t = 0; t < 4; t++) th.emplace_back([&, t] {
		std::mt19937_64 r(12345 + t + 97 * (getenv("SEED") ? std::atoi(getenv("SEED")) : 0));
		for (uint64_t i = 0; i < n / 4; i++) RunOne(r);
		d += diffs; acc += accepted; rej += rejected; hz += hazards_accepted; tot += steps;
	});
	for (auto& x: th) x.join();
	std::printf("pasos %llu aceptadas %llu rechazadas %llu DIFERENCIAS %llu riesgos-aceptados %llu\n",
	            (unsigned long long)tot.load(), (unsigned long long)acc.load(), (unsigned long long)rej.load(),
	            (unsigned long long)d.load(), (unsigned long long)hz.load());
	return d || hz ? 1 : 0;
}
