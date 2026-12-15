// Fuzz model of tex-offload (wolv-base-v2: textureCache.cpp Offload*, texOffload.cpp Worker, memory.cpp hooks).
// Fake device validates each recorded command; a shadow "truth" checks every CPU/emulator access sees the right
// bytes. Interleaves game CPU reads/writes (faults), emulator backing reads/writes, GPU writes (guards), deletes,
// unmaps, AMM/APR busy windows, worker compare/drop steps, submits and fence completions at random points.
#include <algorithm>
#include <functional>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <map>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>
using u64 = uint64_t;
static const u64 RING = 64ull << 20, BUDGET = 8ull << 20, PAGE = 4096, QUIET = 120, ARMS = 32;
static std::map<std::string, u64> V; static u64 C_spfail=0,C_cleanok=0,C_discard=0,C_inj=0,C_ooo=0,C_drop=0,C_rest=0,C_cancel=0,C_check=0;
#define VIOL(m) (V[m]++)
enum Layout { UNDEF, RO, GENERAL, XFER };
enum class St { Arming, Dropped, Restoring, Cancelled };
struct Img { u64 id, addr, size; bool comp, vol, bindless, helper = false, helper_marked = false; Layout layout, bound; int state = 0; u64 epoch = 0, quiet = 0, content, skip = ~0ull; };
struct Entry { u64 begin, end, img; St st; u64 hash; };
struct Check { u64 token, id, epoch, tick, off, bytes, pad; bool posted = false, answered = false; };
struct Restore { u64 tick, content, img; };
struct Sim {
	std::mt19937_64 rng;
	u64 tick = 1, done = 0, head = 0, tail = 0, token = 0, frame = 0, nid = 0;
	std::unordered_map<u64, Img> imgs;
	std::unordered_map<u64, u64> ram;           // img -> bytes in guest RAM (value), or DROP
	std::unordered_map<u64, bool> watched;      // img -> pages no-access
	std::unordered_map<u64, u64> ring_val;      // ring offset -> downloaded content (valid when tick done)
	std::vector<std::pair<u64, std::pair<u64, u64>>> pending_ring; // tick, off, content
	std::deque<Check> checks;
	std::deque<Check*> results; // (punteros a checks: deque estable en pop_front)                 // worker answered (FIFO)
	std::deque<std::pair<Entry*, u64>> worker_drops;
	std::map<u64, Entry*> entries;              // by img (one entry per image range)
	std::map<u64, Restore> restoring;
	bool in_render = false, amm_busy = false;
	static const u64 DROP = ~0ull;
	u64 R(u64 n) { return rng() % n; }
	bool P(double p) { return (rng() >> 11) * (1.0 / 9007199254740992.0) < p; }
	// --- fake device
	u64 open_cmds = 0;
	void submit() { gpu_waits_helpers(); done = tick; tick++; open_cmds = 0;
		for (auto it = pending_ring.begin(); it != pending_ring.end();) { if (it->first <= done) { ring_val[it->second.first] = it->second.second; it = pending_ring.erase(it); } else ++it; } }
	bool record(Img& im, bool ring, u64 off, u64 bufsize, u64* content) {
		if (im.layout == UNDEF) return false;                 // OffloadRecordDownload refuses
		Layout prev = im.layout;
		if (in_render) { /* EndRendering */ in_render = false; }
		u64 fs = (im.size + 3) & ~3ull;
		if (off % 4) VIOL("fill desalineado");
		if (off + fs > bufsize) VIOL("fill fuera del bufer");
		if (im.comp || im.vol) VIOL("descarga por camino no probado");
		if (off + im.size > bufsize) VIOL("copia fuera del bufer");
		im.layout = XFER;                                       // Image::Download
		if (im.layout != prev) im.layout = prev;                // Transit back
		open_cmds++;
		*content = im.content;
		if (ring) pending_ring.push_back({tick, {off, im.content}});
		return true;
	}
	void sample(Img& im) { if (im.bindless && im.layout != im.bound && im.layout != UNDEF) VIOL("bindless muestreada en otro layout"); }
	// --- truth checks
	void cpu_access(Img& im, bool write) {
		// fault path: HandleTexOffloadFault -> restore (wait) before access
		if (watched[im.id]) restore_range(im, 0, true);
		if (ram[im.id] == DROP) VIOL("CPU lee pagina soltada");
		else if (!write && ram[im.id] != im.content && im.state != -1) VIOL("CPU lee bytes incorrectos");
		if (write) { guard(im, false); im.content = rng(); ram[im.id] = im.content; }
	}
	void emu_access(Img& im) { if (entries.count(im.id)) restore_range(im, 1, true); if (ram[im.id] == DROP) VIOL("emulador lee pagina soltada"); }
	// --- texture cache logic
	void forget(u64 id) { auto it = entries.find(id); if (it == entries.end()) return; gen++; watched[id] = false; imgs[id].state = imgs[id].state == 2 ? 0 : imgs[id].state; delete it->second; entries.erase(it); }
	bool start_restore(Img& im) {
		if (restoring.count(im.id)) return true;
		auto it = entries.find(im.id); if (it == entries.end()) return false;
		Entry* e = it->second;
		gpu_waits_entry_mutex();
		if (e->st != St::Dropped) { C_cancel++; e->st = St::Cancelled; forget(im.id); return true; }
		u64 c; if (!record(im, false, 0, (im.size + 3) & ~3ull, &c)) { VIOL("vuelta sin descarga posible"); return false; }
		C_rest++; e->st = St::Restoring; restoring[im.id] = {tick, c, im.id}; im.state = 0; return true;
	}
	void finish(u64 id, bool wait) {
		auto it = restoring.find(id); if (it == restoring.end()) return;
		if (it->second.tick > done) { if (!wait) return; submit(); }
		ram[id] = it->second.content; watched[id] = false;
		auto e = entries.find(id); if (e != entries.end()) { delete e->second; entries.erase(e); gen++; }
		restoring.erase(it);
	}
	void restore_range(Img& im, int, bool wait) { if (!restoring.count(im.id)) start_restore(im); finish(im.id, wait); if (entries.count(im.id) && !restoring.count(im.id)) VIOL("entrada colgada"); }
	void guard(Img& im, bool del) { im.epoch++; im.quiet = frame; if (im.state == 2) start_restore(im); im.state = 0; (void)del; }
	bool eligible(Img& im, u64 f) {
		if (im.state != 0 || im.layout == UNDEF || f < im.quiet + QUIET || im.skip == im.epoch) return false;
		u64 b = (im.addr + PAGE - 1) / PAGE * PAGE, e = (im.addr + im.size) / PAGE * PAGE;
		if (im.comp || im.vol || e <= b || ((im.size + 255) & ~255ull) > RING || im.helper_marked) { im.skip = im.epoch; return false; }
		return !entries.count(im.id);
	}
	void worker_step() {
		if (results.size() >= 2 && P(.0001)) { std::swap(results[0], results[1]); C_inj++; } // (desorden inyectado)
		if (!checks.empty() && P(.7)) { for (auto& c : checks) if (c.posted && !c.answered) { c.answered = true; results.push_back(&c); break; } }
		if (!worker_drops.empty() && P(.7)) {
			auto [e, h] = worker_drops.front();
			if (!e_flipped) { e_old = clean_epoch++; e_flipped = true; }
			worker_waits_readers();
			if (active[e_old & 1] != 0) return;            // WaitCleanReaders: espera (sin bloquear al hilo de la GPU)
			e_flipped = false; worker_drops.pop_front();
			auto it = entries.find(e->img);
			if (it == entries.end() || it->second != e) { delete_if_orphan(e); return; }
			if (e->st == St::Arming) {
				// protection applied (drain); hash RAM vs staging hash
				if (ram[e->img] == h && !amm_busy) { e->st = St::Dropped; ram[e->img] = DROP; C_drop++; }
				else { e->st = St::Cancelled; cancelled.push_back(e->img); }
			}
		}
	}
	u64 gen = 0, clean_epoch = 0, active[2] = {0, 0}; u64 C_cleanok_unused = 0;
	struct Walker { u64 id; bool mapped; u64 epoch; u64 left; };
	std::vector<Walker> walkers;
	void walkers_step() {
		for (size_t i = 0; i < walkers.size();) { auto& w = walkers[i];
			auto it = imgs.find(w.id);
			if (w.mapped && it != imgs.end() && ram[w.id] == DROP) VIOL("recorrido SRT lee por puntero una pagina soltada");
			if (w.left-- == 0) { active[w.epoch & 1]--; walkers[i] = walkers.back(); walkers.pop_back(); } else ++i; } }
	// Grafo de espera entre hilos: G (GPU), S (StagePrep), D (delegado: DrawPrepScanner / CP sin renderizador),
	// H (ayudantes), W (trabajador), C (juego). wait[a][b] = a espera a b en este instante.
	enum Th { G, S, D, H, W, C, NT };
	bool wait[NT][NT] = {};
	bool Cycle() { // DFS
		int color[NT] = {};
		std::function<bool(int)> dfs = [&](int u) { color[u] = 1; for (int v = 0; v < NT; v++) if (wait[u][v]) { if (color[v] == 1) return true; if (!color[v] && dfs(v)) return true; } color[u] = 2; return false; };
		for (int u = 0; u < NT; u++) if (!color[u] && dfs(u)) return true; return false; }
	void CheckWaits(const char* what) { if (Cycle()) VIOL(what); }
	// StagePrep: el hilo de la GPU espera su Join con el renderizador tomado mientras el trabajo lee.
	void stage_prep_job(Img& im) {
		wait[G][S] = true;
		bool dropped = entries.count(im.id) || restoring.count(im.id);
		if (dropped) {
#ifdef OLD_STAGEPREP
			wait[S][G] = true; CheckWaits("ciclo de espera G->S->G (StagePrep pide la vuelta con el Join)"); wait[S][G] = false;
			restore_range(im, 1, true);
#else
			C_spfail++; // lectura rechazada: el recorrido se repite en el hilo de la GPU (que si restaura)
#endif
		} else {
			// lectura validada: si a media lectura se arma o suelta, falla
			u64 g0 = gen; if (P(.3)) { worker_step(); arm_results(); worker_step(); }
			bool ok = g0 == gen && !(entries.count(im.id) || restoring.count(im.id));
			if (ok && ram[im.id] == DROP) VIOL("StagePrep lee pagina soltada");
			if (!ok) C_spfail++;
		}
		wait[G][S] = false;
		// el hilo de la GPU repite el recorrido por el camino exacto: restaura si hace falta
		if (entries.count(im.id)) restore_range(im, 1, true);
		if (ram[im.id] == DROP) VIOL("recorrido exacto lee pagina soltada");
	}
	// Delegado D (fallo directo): D espera a G por SendCommandSync; G nunca espera a D.
	void delegate_fault(Img& im) { wait[D][G] = true; CheckWaits("ciclo de espera con el delegado"); restore_range(im, 0, true); wait[D][G] = false; }
	// Trabajador: espera a los recorridos limpios (S, D, G) sin tener el mutex de la entrada; G solo espera ese
	// mutex mientras W hace hash+soltar (sin esperar a nadie).
	void worker_waits_readers() { wait[W][S] = wait[W][D] = wait[W][G] = true; CheckWaits("ciclo de espera con el trabajador (lectores)"); wait[W][S] = wait[W][D] = wait[W][G] = false; }
	void gpu_waits_entry_mutex() { wait[G][W] = true; CheckWaits("ciclo de espera con el trabajador (mutex)"); wait[G][W] = false; }
	void gpu_waits_helpers() { wait[G][H] = true; CheckWaits("ciclo de espera con ayudantes"); wait[G][H] = false; }
	// Dos procesadores de comandos (CP 0 grafico, CP 1 async: KYTY_ASYNC_THREAD) que se pasan el renderizador; los
	// dos son "hilo de la GPU" (g_gpu_thread). Uno con el renderizador soltado (ventana fuera de cerrojo) puede
	// pedir una vuelta. Grabar en el cmdbuf del planificador sin tener el renderizador = grabacion concurrente si
	// el otro CP lo tiene.
	int  renderer_owner = 0;           // -1 libre, 0 o 1
	bool released[2]    = {false, false};
	void cp_record(int cp, const char* what) { if (renderer_owner != cp) VIOL(what); }
	void cp_restore_request(int cp, Img& im) {
		// TexOffloadRestore desde el CP `cp`, que tiene el renderizador soltado (released) o no
		bool is_gpu_thread = true, holds = renderer_owner == cp;
#ifdef OLD_CP_ORDER
		if (is_gpu_thread || holds) { cp_record(cp, "grabacion concurrente: vuelta sin el renderizador (CP soltado)"); restore_range(im, 0, true); return; }
		if (released[cp]) { int prev = renderer_owner; renderer_owner = cp; cp_record(cp, "x"); restore_range(im, 0, true); renderer_owner = prev; return; }
#else
		if (released[cp]) { // ReacquireScope: espera a que el otro CP lo suelte y lo toma
			int prev = renderer_owner; renderer_owner = cp; cp_record(cp, "grabacion concurrente (ReacquireScope)");
			restore_range(im, 0, true); renderer_owner = prev; return; }
		if (is_gpu_thread || holds) { cp_record(cp, "grabacion concurrente: vuelta sin el renderizador (CP soltado)"); restore_range(im, 0, true); return; }
#endif
	}
	void cp_step(Img& im) {
		u64 k = R(4);
		if (k == 0) { // el CP dueno suelta el renderizador (ventana fuera de cerrojo) y el otro lo toma
			int o = renderer_owner; if (o >= 0) { released[o] = true; renderer_owner = 1 - o; released[1 - o] = false; }
		} else if (k == 1) { // un CP graba un draw/dispatch: solo el dueno
			cp_record(renderer_owner, "grabacion sin dueno");
		} else { // un CP en su ventana soltada toca una textura soltada (fallo o lectura del respaldo)
			int cp = released[0] ? 0 : released[1] ? 1 : -1;
			if (cp >= 0 && (entries.count(im.id) || restoring.count(im.id))) cp_restore_request(cp, im);
		}
	}
	std::deque<u64> cancelled; std::vector<Entry*> orphans; bool e_flipped = false; u64 e_old = 0;
	void delete_if_orphan(Entry*) {}
	u64 last_front = 0, stuck = 0;
	void arm_results() {
		u64 armed = 0;
		while (!results.empty() && armed < ARMS) {
			Check* rp = results.front(); results.pop_front();
			u64 rtok = rp->token; (void)rp;
			if (checks.empty() || rtok < checks.front().token) continue;      // ya descartada: se ignora
			while (!checks.empty() && checks.front().token < rtok) {           // sin respuesta: descartar
				C_discard++; Check h = checks.front(); checks.pop_front(); tail += h.bytes;
				auto hi = imgs.find(h.id); if (hi != imgs.end() && hi->second.state == 1) hi->second.state = 0; }
			if (checks.empty() || checks.front().token != rtok) continue;
			Check c = checks.front(); checks.pop_front(); tail += c.bytes; armed++;
			auto it = imgs.find(c.id); if (it == imgs.end()) continue;
			Img& im = it->second;
			bool same = im.state == 1 && im.epoch == c.epoch; if (im.state == 1) im.state = 0;
			if (!same) continue;
			auto rv = ring_val.find(c.off);
			bool exact = rv != ring_val.end() && rv->second == im.content && ram[im.id] == im.content;
			if (!exact) { if (ram[im.id] == im.content) VIOL("comparacion fallida con datos iguales"); continue; }
			if (!eligible(im, ~0ull >> 1) && !(im.quiet + QUIET > frame)) continue;
			Entry* e = new Entry {0, 0, im.id, St::Arming, im.content};
			entries[im.id] = e; gen++; watched[im.id] = true; im.state = 2; worker_drops.push_back({e, im.content});
		}
	}
	void run_offload_arm_only() { // los resultados listos se arman ya (como en el hilo de la GPU) y el trabajador suelta
		for (auto& c : checks) { if (c.posted) continue; if (c.tick > done) break; c.posted = true; }
		worker_step(); arm_results(); worker_step(); worker_step(); }
	void run_offload() {
		if (!checks.empty() && checks.front().token == last_front) { if (++stuck > 2000) { VIOL("anillo atascado"); stuck = 0; } } else { stuck = 0; last_front = checks.empty() ? 0 : checks.front().token; }
		for (auto it = restoring.begin(); it != restoring.end();) { u64 id = it->first; ++it; finish(id, false); }
		while (!cancelled.empty()) { u64 id = cancelled.front(); cancelled.pop_front(); auto it = entries.find(id); if (it != entries.end() && it->second->st == St::Cancelled) forget(id); }
		for (auto& c : checks) { if (c.posted) continue; if (c.tick > done) break; c.posted = true; }
		arm_results();
		u64 rec = 0;
		std::vector<u64> ids; for (auto& [id, im] : imgs) ids.push_back(id);
		for (u64 id : ids) {
			if (rec >= BUDGET) break;
			Img& im = imgs[id]; if (!eligible(im, frame)) continue;
			u64 b = (im.size + 255) & ~255ull, at = head % RING, pad = at + b > RING ? RING - at : 0;
			if (head + pad + b - tail > RING) break;
			if (pad) at = 0;
			if (at + b > RING) VIOL("hueco fuera del anillo");
			for (auto& c : checks) { u64 lo = c.off, hi = c.off + c.bytes - c.pad; if (at < hi && lo < at + b) VIOL("hueco pisa comprobacion en vuelo"); }
			u64 cont; if (!record(im, true, at, RING, &cont)) continue;
			C_check++; head += pad + b; im.state = 1; checks.push_back({++token, id, im.epoch, tick, at, pad + b, pad}); rec += b;
		}
	}
	void step() {
		walkers_step();
		u64 r = R(1000);
		if (imgs.empty() || (r < 30 && imgs.size() < 400)) {
			Img im; im.id = ++nid; u64 k = R(3); im.size = k == 0 ? PAGE * (1 + R(64)) : k == 1 ? 1 + R(1 << 20) : (1ull << 20) + R(80ull << 20);
			im.addr = 0x1000000000ull + im.id * (128ull << 20) + (R(3) == 0 ? 256 : 0); im.comp = P(.4); im.vol = P(.05); im.bindless = P(.5); im.helper = P(.1); im.helper_marked = im.helper;
			im.layout = P(.2) ? UNDEF : RO; im.bound = RO; im.quiet = frame; im.content = rng(); imgs[im.id] = im; ram[im.id] = im.content; return;
		}
		auto it = imgs.begin(); std::advance(it, R(imgs.size()));
		Img& im = it->second;
		if (r < 200) { if (P(.05)) cpu_access(im, P(.3)); }
		else if (r < 300) { if (P(.05)) emu_access(im); }
		else if (r < 330 && P(.1)) { if (entries.count(im.id) || restoring.count(im.id)) restore_range(im, 2, true); guard(im, false); im.content = rng(); ram[im.id] = im.content; } // GPU write via buffer: ObtainBuffer pre-restore, then GPU+download writes RAM
		else if (r < 345 && P(.1)) { guard(im, true); if (restoring.count(im.id)) finish(im.id, true); if (entries.count(im.id)) VIOL("borrada con entrada viva"); imgs.erase(it); }
		else if (r < 355) { amm_busy = !amm_busy; }
		else if (r < 380) { // hilo ayudante A: subida/descarga de un bufer sobre esa memoria (el hilo de la GPU la devuelve antes)
			if (P(.05)) { if (entries.count(im.id) || restoring.count(im.id)) restore_range(im, 1, true); im.helper_marked = true;
				if (ram[im.id] == DROP) VIOL("ayudante A lee pagina soltada"); }
		}
		else if (r < 390) { // ayudante C (delegado: DrawPrepScanner / CP sin renderizador) sobre una textura cualquiera,
			// a menudo justo la que se esta armando o ya esta soltada (lo mas peligroso)
			Img* pick = &im;
			if (!checks.empty() && P(.4)) { auto f = imgs.find(checks[R(checks.size())].id); if (f != imgs.end()) pick = &f->second; }
			else if (!entries.empty() && P(.6)) { auto e = entries.begin(); std::advance(e, R(entries.size())); auto f = imgs.find(e->first); if (f != imgs.end()) pick = &f->second; }
			Img& im = *pick;
			if (P(.3)) { // lectura limpia validada: falla si solapa o si el registro cambio durante la lectura
				u64 gen0 = gen; bool ov = entries.count(im.id) || restoring.count(im.id);
				if (!ov) { if (P(.5)) { worker_step(); run_offload_arm_only(); } u64 v = ram[im.id]; // (alta y soltar a media lectura)
					bool ok = gen == gen0 && !(entries.count(im.id) || restoring.count(im.id));
					if (ok && v != im.content && im.state != -1) VIOL("ayudante C lectura limpia incorrecta"); C_cleanok += ok; }
			} else if (P(.5)) { // acceso directo: fallo -> vuelta (SendCommandSync / ReacquireScope)
				if (watched[im.id]) delegate_fault(im);
				if (ram[im.id] == DROP) VIOL("ayudante C lee pagina soltada");
			} else { // recorrido SRT con puntero guardado (GuestPageReadCache) durante varios pasos
				walkers.push_back({im.id, (entries.count(im.id) || restoring.count(im.id)) ? false : true, clean_epoch, R(20)}); active[clean_epoch & 1]++;
			}
		}
		else if (r < 392) { // CP grafico / async alternandose el renderizador
			Img* pick = &im;
			if (!entries.empty() && P(.6)) { auto e = entries.begin(); std::advance(e, R(entries.size())); auto f = imgs.find(e->first); if (f != imgs.end()) pick = &f->second; }
			cp_step(*pick);
		}
		else if (r < 395) { // StagePrep (KYTY_STAGE_PREP_PARALLEL) lee esa memoria, a menudo una textura soltada
			Img* pick = &im;
			if (!entries.empty() && P(.6)) { auto e = entries.begin(); std::advance(e, R(entries.size())); auto f = imgs.find(e->first); if (f != imgs.end()) pick = &f->second; }
			stage_prep_job(*pick);
		}
		else if (r < 400) { // hilo ayudante B (delegado): lee cada fotograma la memoria que marco desde su creacion
			if (im.helper) { im.helper_marked = true; if (ram[im.id] == DROP) VIOL("ayudante B lee pagina soltada"); }
		}
		else if (r < 600) { if (im.layout == UNDEF && P(.5)) im.layout = RO; sample(im); }
		else if (r < 900) worker_step();
		else if (r < 990) { /* draw */ in_render = P(.5); }
		else { frame++; run_offload(); submit(); }
		// global invariant: dropped RAM only behind a live Dropped entry with watched pages
		if (r % 97 == 0) for (auto& [id, v] : ram) if (v == DROP) { auto e = entries.find(id); if (e == entries.end() || (e->second->st != St::Dropped && e->second->st != St::Restoring) || !watched[id]) VIOL("RAM soltada sin vigilancia/entrada"); }
	}
};
int main(int argc, char** argv) {
	u64 seeds = argc > 1 ? std::strtoull(argv[1], 0, 10) : 100, steps = argc > 2 ? std::strtoull(argv[2], 0, 10) : 100000, first = argc > 3 ? std::strtoull(argv[3], 0, 10) : 1;
	u64 frames = 0, cases = 0;
	for (u64 s = first; s < first + seeds; s++) { Sim sim; sim.rng.seed(s); for (u64 i = 0; i < steps; i++) sim.step(); frames += sim.frame; cases += steps; }
	std::printf("semillas %llu..%llu casos %llu fotogramas %llu\n", (unsigned long long)first, (unsigned long long)(first + seeds - 1), (unsigned long long)cases, (unsigned long long)frames);
	if (C_discard > C_inj) VIOL("mas cabezas descartadas que desordenes inyectados");
	u64 t = 0; for (auto& [k, v] : V) { std::printf("  %s: %llu\n", k.c_str(), (unsigned long long)v); t += v; }
	std::printf("lecturas StagePrep rechazadas %llu ",(unsigned long long)C_spfail); std::printf("desordenes inyectados %llu cabezas descartadas %llu lecturas limpias ok %llu ",(unsigned long long)C_inj,(unsigned long long)C_discard,(unsigned long long)C_cleanok); if (C_discard > C_inj) VIOL("mas descartes que desordenes"); std::printf("comprobaciones %llu soltadas %llu vueltas %llu anuladas %llu\n",(unsigned long long)C_check,(unsigned long long)C_drop,(unsigned long long)C_rest,(unsigned long long)C_cancel); std::printf("violaciones %llu\n", (unsigned long long)t);
	return t != 0;
}
