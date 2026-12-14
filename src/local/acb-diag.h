#pragma once
// (acb-diag, 12-14) KYTY_ACB_DIAG=1: SOLO MEDIDA (nada cambia lo que hace el emulador). Para el cuelgue/crash 0x9a44c8 con
// las ACB traducidas por los trabajadores del modo 4 (KYTY_PAR_RENDER=N KYTY_BC_PAR=1 KYTY_CORTE_ACB=1). Ghidra: FUN_9a4330
// copia cada fotograma (FUN_909970) el bufer de oclusion que escribe el computo de la GPU (ranura frame%3, V# en
// this+0x1e0+slot*0x28) y lee floats basura. Lineas:
//  [acb-diag-lect]  (a) lecturas del juego por 0x909970 (gancho de readback): direccion/bytes, ultima escritura GPU del
//                   rango segun el emulador (cola, serie, tick, trabajador o render), tick GPU completado al leer, si el
//                   gancho descargo, 4 primeras palabras. Las 32 primeras desde el juego y toda la que empieza > 0x10000.
//  [acb-diag-etiq]  (b) etiquetas (EOP/RELEASE_MEM/WRITE_DATA): escrita ya (inmediata) o al completar (diferida); tick del
//                   trabajo de antes vs tick completado; ADELANTADA = visible para la CPU antes de que la GPU acabe lo
//                   anterior Y con escrituras GPU de esa cola sin completar desde la etiqueta anterior.
//  [acb-diag-copia] (c) copias lineales (CopyLinear, la ACB de 0x914e10): dst/src/bytes, rama (CPU/GPU/directa/trabajador),
//                   ultima escritura GPU del origen y si estaba completada al copiar.
//  [acb-diag-cuelgue] (d) sin flips > 2 s (una vez por parada): hilo de render (que envio, espera), trabajadores, cabezas
//                   de cola, esperas WAIT_REG_MEM no cumplidas, ultimas etiquetas y confirmaciones.
//  [acb-diag] cada 5 s: contadores.
// Apagado: una carga de un bool estatico por punto.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>

namespace AcbDiag {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_ACB_DIAG");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
inline int64_t NowNs() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline int64_t g_t0 = NowNs();
inline double  Ms(int64_t t) { return static_cast<double>(t - g_t0) / 1e6; }

// Ticks de la GPU (MasterSemaphore, puesto por CommandScheduler).
inline const void* g_master = nullptr;
inline uint64_t (*g_cur_fn)(const void*)   = nullptr;
inline uint64_t (*g_known_fn)(const void*) = nullptr;
inline uint64_t CurTick() { return g_master != nullptr && g_cur_fn != nullptr ? g_cur_fn(g_master) : 0; }
inline uint64_t KnownTick() { return g_master != nullptr && g_known_fn != nullptr ? g_known_fn(g_master) : 0; }

// Juego empezado (vista 3D): lo pone el llamador (Blackbox::g_scene_frame == 1).
inline std::atomic<bool> g_game {false};

// Contexto: que envio se traduce/ejecuta en este hilo. Render: el envio sacado de su cola. Trabajador: su trozo.
struct Ctx {
	uint32_t queue  = 0xffff; // queue_id del render (0 grafica, 1.. computo); trabajador: 0 grafica / 1 computo
	uint64_t serial = 0;
	uint32_t worker = 0xffff; // indice del trabajador (0xffff: hilo de render)
	uint32_t chunk  = 0;
};
inline thread_local Ctx t_ctx;

inline std::mutex g_mutex;
struct Write {
	uint64_t begin = 0, end = 0, tick = 0, seq = 0;
	Ctx      ctx {};
	int64_t  ns = 0;
	bool     spec = false, upload = false; // (acb-diag2) traducida especulativamente; subida CPU->GPU (no escritura de shader)
};
// (acb-diag2) BufferCache::UploadDirtyRanges: la nota que sigue es la subida de bytes de la CPU, no una escritura de la GPU.
inline thread_local bool t_upload = false;
constexpr size_t      WriteRing = 8192;
inline Write          g_writes[WriteRing];
inline uint64_t       g_write_n = 0;
inline std::atomic<uint64_t> g_seq {0};

// Escrituras GPU por cola pendientes desde la ultima etiqueta de esa cola (render: queue_id; trabajadores aparte).
constexpr uint32_t    Queues = 64;
inline uint64_t       g_q_last_write_tick[Queues] {};
inline uint64_t       g_q_writes_since_label[Queues] {};

inline void NoteWrite(uint64_t vaddr, uint64_t size, bool spec) {
	if (!On() || size == 0) return;
	const uint64_t tick = CurTick();
	std::lock_guard lock(g_mutex);
	auto& w = g_writes[g_write_n++ % WriteRing];
	w       = {vaddr, vaddr + size, tick, g_seq.fetch_add(1, std::memory_order_relaxed), t_ctx, NowNs(), spec, t_upload};
	// (acb-diag2) Antes: ctx.worker |= 0x8000 y "TRABAJADOR" si ese bit; el hilo de render tiene worker 0xffff (bit puesto):
	// TODA escritura salia como "TRABAJADOR". Ahora: especulativa aparte (spec) y quien la tradujo (render / trabajador).
	if (!spec && !t_upload && t_ctx.queue < Queues) {
		g_q_last_write_tick[t_ctx.queue] = tick;
		g_q_writes_since_label[t_ctx.queue]++;
	}
}
// La escritura mas reciente que toca [a, a+n) (bajo g_mutex). false: ninguna en el anillo.
inline bool LastWriteLocked(uint64_t a, uint64_t n, Write* out, bool render_only = false) {
	const uint64_t count = g_write_n < WriteRing ? g_write_n : WriteRing;
	for (uint64_t i = 0; i < count; ++i) {
		const auto& w = g_writes[(g_write_n - 1 - i) % WriteRing];
		if (render_only && w.spec) continue;
		if (w.begin < a + n && a < w.end) {
			*out = w;
			return true;
		}
	}
	return false;
}
inline void FormatWrite(char* s, size_t n, bool found, const Write& w, uint64_t known) {
	if (!found) {
		std::snprintf(s, n, "ultima-escritura-GPU: ninguna en el anillo");
		return;
	}
	std::snprintf(s, n, "ultima-escritura-GPU: [0x%llx,+0x%llx) %s%s%s cola %u serie %llu trozo %u tick %llu (%s) hace %.2f ms",
	              static_cast<unsigned long long>(w.begin), static_cast<unsigned long long>(w.end - w.begin),
	              w.upload ? "SUBIDA-CPU " : "", w.spec ? "ESPECULATIVA " : "", w.ctx.worker == 0xffff ? "render" : "TRABAJADOR", w.ctx.queue, static_cast<unsigned long long>(w.ctx.serial),
	              w.ctx.chunk, static_cast<unsigned long long>(w.tick), w.tick <= known ? "COMPLETADA" : "SIN COMPLETAR",
	              static_cast<double>(NowNs() - w.ns) / 1e6);
}

struct Counters {
	std::atomic<uint64_t> reads {0}, reads_bad {0}, reads_dl {0}, reads_prot {0}, reads_f1e10 {0};
	std::atomic<uint64_t> lab_imm[2] {}, lab_def[2] {}, lab_adel[2] {}, lab_spec {0};
	std::atomic<uint64_t> copies[4] {}, copies_src_pending {0};
	std::atomic<uint64_t> commits {0}, commit_blocked {0}, commit_none {0};
	std::atomic<uint64_t> waits_unsat {0};
};
inline Counters g;

// ---- (acb-diag3) copias de memoria hechas en la CPU (cuando de verdad se copian los bytes) -----------------------
// kind: 0 rama CPU del hilo de render (CopyBuffer), 1 copia de un trabajador hecha en su entrega en la CPU (copia-orden),
// 2 copia de un trabajador re-decidida a la GPU en su entrega. src_gpu: el origen estaba escrito por la GPU al copiar
// (IsRegionGpuModified); src_img: imagen sobre el origen. w0/w1: primeras palabras del origen al copiar (valid).
struct CopyRec {
	uint64_t dst = 0, src = 0, size = 0, tick = 0;
	Ctx      ctx {};
	int64_t  ns = 0;
	uint32_t w0 = 0, w1 = 0;
	uint8_t  kind = 0;
	bool     valid = false, src_gpu = false, src_img = false;
};
constexpr size_t CopyRing = 4096;
inline CopyRec   g_cpcopies[CopyRing];
inline uint64_t  g_cpcopy_n = 0;
inline void NoteCopyDone(uint64_t dst, uint64_t src, uint64_t size, uint8_t kind, bool src_gpu, bool src_img, bool readable) {
	if (!On() || size == 0) return;
	CopyRec r {dst, src, size, CurTick(), t_ctx, NowNs(), 0, 0, kind, readable && size >= 8, src_gpu, src_img};
	if (r.valid) std::memcpy(&r.w0, reinterpret_cast<const void*>(src), 4), std::memcpy(&r.w1, reinterpret_cast<const void*>(src + 4), 4);
	std::lock_guard lock(g_mutex);
	g_cpcopies[g_cpcopy_n++ % CopyRing] = r;
}
// Historia de quien escribio [a, a+n): ultimas escrituras GPU del anillo y ultimas copias CPU con destino ahi; de cada
// copia, lo mismo de su origen (un nivel mas). Bajo g_mutex.
inline void HistoryLocked(uint64_t a, uint64_t n, int depth, const char* pre) {
	const int64_t  now = NowNs();
	const uint64_t known = KnownTick();
	const uint64_t wc = g_write_n < WriteRing ? g_write_n : WriteRing;
	int shown = 0;
	for (uint64_t i = 0; i < wc && shown < 4; ++i) {
		const auto& w = g_writes[(g_write_n - 1 - i) % WriteRing];
		if (!(w.begin < a + n && a < w.end)) continue;
		char s[256];
		FormatWrite(s, sizeof(s), true, w, known);
		std::printf("[acb-diag-hist] %s escritura GPU: %s\n", pre, s);
		++shown;
	}
	if (shown == 0) std::printf("[acb-diag-hist] %s escritura GPU: ninguna en el anillo (%llu notas)\n", pre, (unsigned long long) wc);
	const uint64_t cc = g_cpcopy_n < CopyRing ? g_cpcopy_n : CopyRing;
	static const char* kinds[] = {"render CPU", "ENTREGA de trabajador en CPU", "entrega de trabajador re-decidida a GPU"};
	shown = 0;
	for (uint64_t i = 0; i < cc && shown < 4; ++i) {
		const auto& c = g_cpcopies[(g_cpcopy_n - 1 - i) % CopyRing];
		if (!(c.dst < a + n && a < c.dst + c.size)) continue;
		++shown;
		std::printf("[acb-diag-hist] %s copia %s dst 0x%llx src 0x%llx bytes %llu cola %u serie %llu %s tick %llu hace %.2f ms | origen "
		            "escrito por la GPU al copiar: %s, imagen: %s | origen palabras %08x %08x%s\n",
		            pre, c.kind < 3 ? kinds[c.kind] : "?", (unsigned long long) c.dst, (unsigned long long) c.src, (unsigned long long) c.size,
		            c.ctx.queue, (unsigned long long) c.ctx.serial, c.ctx.worker == 0xffff ? "render" : "trabajador",
		            (unsigned long long) c.tick, static_cast<double>(now - c.ns) / 1e6, c.src_gpu ? "SI" : "no", c.src_img ? "SI" : "no",
		            c.w0, c.w1, c.valid ? "" : " (no leidas)");
		if (depth > 0) {
			char p2[64];
			std::snprintf(p2, sizeof(p2), "%s  <-origen", pre);
			HistoryLocked(c.src, c.size, depth - 1, p2);
		}
	}
	if (shown == 0) std::printf("[acb-diag-hist] %s copia CPU con destino ahi: ninguna en el anillo (%llu copias)\n", pre, (unsigned long long) cc);
}

// ---- (a) lecturas -----------------------------------------------------------------------------------------------
// needed: la lectura iba a fallar (paginas de GPU); downloaded: TryReadbackRange la descargo. words: 4 palabras leidas
// (valid=false: el rango seguia protegido y no se leyo, para no provocar un fallo extra).
// (acb-diag2) gpu_dirty: al salir del gancho la cache aun tiene bytes de la GPU sin bajar en el rango (HasGpuDirtyBytes).
// PERDIDA = gpu_dirty y nadie los bajaria (ni el gancho los descargo ni una lectura fallaria): el juego lee bytes viejos.
// Antes "INVALIDA" era palabra0 > 0x10000: 0x501502f9 es el float 1.0e10 (centinela legitimo), no basura.
inline void Read(uint64_t address, uint64_t bytes, bool needed, bool downloaded, bool valid, const uint32_t* words,
                 bool gpu_dirty = false, bool faults_after = false) {
	if (!On() || !g_game.load(std::memory_order_relaxed)) return;
	const uint64_t n   = g.reads.fetch_add(1, std::memory_order_relaxed);
	const bool     bad = gpu_dirty && !downloaded && !faults_after; // (acb-diag2: perdida real)
	if (valid && words[0] == 0x501502f9u) g.reads_f1e10.fetch_add(1, std::memory_order_relaxed);
	if (downloaded) g.reads_dl.fetch_add(1, std::memory_order_relaxed);
	if (!valid) g.reads_prot.fetch_add(1, std::memory_order_relaxed);
	if (bad) g.reads_bad.fetch_add(1, std::memory_order_relaxed);
	// (acb-diag3) Bufer con cuenta + pares de 8 bytes (FUN_9a4330: bytes = n*8+8, cuenta = palabra 0): cuenta mayor que su
	// capacidad = la basura que tumba 0x9a44c8. Siempre se escribe (hasta 64) con la historia de quien escribio el rango.
	const bool cuenta_mala = valid && bytes >= 16 && (bytes % 8) == 0 && words[0] != 0x501502f9u && words[0] > (bytes - 8) / 8;
	static std::atomic<uint32_t> bad_lines {0}, mala_lines {0};
	if (cuenta_mala && mala_lines.fetch_add(1, std::memory_order_relaxed) < 64) {
		std::printf("[acb-diag-lect] %.1f ms CUENTA-MALA addr 0x%llx bytes %llu: palabra0 0x%08x > capacidad %llu (n del V# bien: "
		            "bytes = n*8+8) | palabras %08x %08x %08x %08x | bytes GPU sin bajar %s | tick completado %llu actual %llu\n",
		            Ms(NowNs()), (unsigned long long) address, (unsigned long long) bytes, words[0], (unsigned long long) ((bytes - 8) / 8),
		            words[0], words[1], words[2], words[3], gpu_dirty ? "SI" : "no", (unsigned long long) KnownTick(),
		            (unsigned long long) CurTick());
		std::lock_guard lock(g_mutex);
		HistoryLocked(address, bytes, 2, "bufer");
		std::fflush(stdout);
	}
	if (n >= 32 && !(bad && bad_lines.fetch_add(1, std::memory_order_relaxed) < 200)) return;
	const uint64_t known = KnownTick(), cur = CurTick();
	Write          w {};
	bool           found = false;
	{
		std::lock_guard lock(g_mutex);
		found = LastWriteLocked(address, bytes, &w);
	}
	char last[256];
	FormatWrite(last, sizeof(last), found, w, known);
	std::printf("[acb-diag-lect] %.1f ms #%llu%s addr 0x%llx bytes %llu | %s | tick completado %llu actual %llu | bytes GPU sin bajar: %s | "
	            "gancho: %s | palabras %s %08x %08x %08x %08x\n",
	            Ms(NowNs()), static_cast<unsigned long long>(n), bad ? " PERDIDA" : "", static_cast<unsigned long long>(address),
	            static_cast<unsigned long long>(bytes), last, static_cast<unsigned long long>(known), static_cast<unsigned long long>(cur),
	            gpu_dirty ? "SI" : "no", downloaded ? "DESCARGO" : needed ? "habia que descargar y NO pudo" : "nada que descargar (sin paginas de GPU)",
	            valid ? "" : "(protegida, no leidas)", valid ? words[0] : 0, valid ? words[1] : 0, valid ? words[2] : 0, valid ? words[3] : 0);
	std::fflush(stdout);
}

// ---- (b) etiquetas ----------------------------------------------------------------------------------------------
struct Label {
	uint64_t addr = 0, value = 0, pend = 0, known = 0;
	uint32_t queue = 0, kind = 0, intr = 0;
	bool     deferred = false, spec = false, adel = false;
	int64_t  ns = 0;
};
constexpr size_t LabelRing = 16;
inline Label     g_labels[LabelRing];
inline uint64_t  g_label_n = 0;
// kind: 0 EOP, 1 WRITE_DATA. intr: interrupt_event_id del procesador (>= 0x20 computo). deferred: escrita al completar.
inline void NoteLabel(uint32_t kind, uint64_t addr, uint64_t value, bool deferred, uint32_t intr, bool spec) {
	if (!On()) return;
	const bool     compute = intr >= 0x20;
	const uint64_t pend = CurTick(), known = KnownTick();
	Label          l {addr, value, pend, known, t_ctx.queue, kind, intr, deferred, spec, false, NowNs()};
	uint64_t       writes = 0, wtick = 0;
	{
		std::lock_guard lock(g_mutex);
		if (!spec && t_ctx.queue < Queues) {
			writes = g_q_writes_since_label[t_ctx.queue];
			wtick  = g_q_last_write_tick[t_ctx.queue];
			g_q_writes_since_label[t_ctx.queue] = 0;
		}
		l.adel = !deferred && writes != 0 && wtick > known;
		g_labels[g_label_n++ % LabelRing] = l;
	}
	if (spec) g.lab_spec.fetch_add(1, std::memory_order_relaxed);
	(deferred ? g.lab_def : g.lab_imm)[compute].fetch_add(1, std::memory_order_relaxed);
	if (l.adel) g.lab_adel[compute].fetch_add(1, std::memory_order_relaxed);
	static std::atomic<uint32_t> lines {0};
	if (!g_game.load(std::memory_order_relaxed)) return;
	if (!(l.adel && compute) && !spec) return; // (solo las de computo adelantadas y las escritas desde un trabajador)
	if (lines.fetch_add(1, std::memory_order_relaxed) >= 64) return;
	std::printf("[acb-diag-etiq] %.1f ms %s%s %s 0x%llx = 0x%llx cola %u (anillo 0x%x) serie %llu | %s | escrituras GPU de la cola "
	            "desde la anterior %llu, ultima tick %llu; tick del trabajo %llu, completado %llu\n",
	            Ms(l.ns), l.adel ? "ADELANTADA " : "", spec ? "EN TRABAJADOR " : "", kind == 0 ? "EOP" : "WRITE_DATA",
	            static_cast<unsigned long long>(addr), static_cast<unsigned long long>(value), t_ctx.queue, intr,
	            static_cast<unsigned long long>(t_ctx.serial), deferred ? "diferida (al completar)" : "inmediata",
	            static_cast<unsigned long long>(writes), static_cast<unsigned long long>(wtick), static_cast<unsigned long long>(pend),
	            static_cast<unsigned long long>(known));
	std::fflush(stdout);
}

// ---- (c) copias lineales ----------------------------------------------------------------------------------------
// branch: 0 sin GPU (CopyBuffer CPU), 1 GPU (CopyBuffer GPU), 2 directa (escritura del origen en el bufer), 3 en trabajador.
inline void NoteCopy(uint64_t dst, uint64_t src, uint64_t bytes, int branch) {
	if (!On() || branch < 0 || branch > 3) return;
	g.copies[branch].fetch_add(1, std::memory_order_relaxed);
	const uint64_t known = KnownTick();
	Write          w {};
	bool           found = false;
	{
		std::lock_guard lock(g_mutex);
		found = LastWriteLocked(src, bytes, &w);
	}
	const bool pending = found && !w.upload && w.tick > known && branch == 0; // (acb-diag2: solo copias CPU de escrituras reales)
	if (pending) g.copies_src_pending.fetch_add(1, std::memory_order_relaxed);
	static std::atomic<uint32_t> lines {0};
	if (!g_game.load(std::memory_order_relaxed)) return;
	const uint32_t at = lines.fetch_add(1, std::memory_order_relaxed);
	if (at >= 48 && !(pending && at < 160)) return;
	static const char* names[] = {"CPU", "GPU", "directa", "trabajador"};
	char last[256];
	FormatWrite(last, sizeof(last), found, w, known);
	std::printf("[acb-diag-copia] %.1f ms %s dst 0x%llx src 0x%llx bytes %llu | cola %u serie %llu %s | origen %s | tick actual %llu "
	            "completado %llu\n",
	            Ms(NowNs()), names[branch], static_cast<unsigned long long>(dst), static_cast<unsigned long long>(src),
	            static_cast<unsigned long long>(bytes), t_ctx.queue, static_cast<unsigned long long>(t_ctx.serial),
	            t_ctx.worker == 0xffff ? "render" : "trabajador", last, static_cast<unsigned long long>(CurTick()),
	            static_cast<unsigned long long>(known));
	std::fflush(stdout);
}

// ---- (d) estado para el volcado de cuelgue ----------------------------------------------------------------------
struct Head {
	std::atomic<uint64_t> serial {0}, size {0};
	std::atomic<uint32_t> blocked {0}, type {0};
};
inline Head g_heads[Queues];
inline void NoteHead(uint32_t q, uint64_t serial, uint64_t size, bool blocked, uint32_t type) {
	if (q >= Queues) return;
	g_heads[q].serial.store(serial, std::memory_order_relaxed);
	g_heads[q].size.store(size, std::memory_order_relaxed);
	g_heads[q].blocked.store(blocked ? 1 : 0, std::memory_order_relaxed);
	g_heads[q].type.store(type, std::memory_order_relaxed);
}
// Render: que hace ahora. phase: 0 ocioso/eligiendo, 1 procesando envio, 2 confirmando ACB del trabajador, 3 envio
// devuelto a su cola (bloqueado).
struct Render {
	std::atomic<uint32_t> phase {0}, queue {0}, type {0}, last_outcome {0};
	std::atomic<uint64_t> serial {0};
	std::atomic<int64_t>  since {0};
};
inline Render g_render;
inline void RenderPhase(uint32_t phase, uint32_t queue, uint64_t serial, uint32_t type) {
	if (!On()) return;
	g_render.phase.store(phase, std::memory_order_relaxed);
	g_render.queue.store(queue, std::memory_order_relaxed);
	g_render.serial.store(serial, std::memory_order_relaxed);
	g_render.type.store(type, std::memory_order_relaxed);
	g_render.since.store(NowNs(), std::memory_order_relaxed);
	if (phase == 1) t_ctx = {queue, serial, 0xffff, 0};
}
struct Commit {
	uint32_t queue = 0, outcome = 0;
	uint64_t serial = 0, tick = 0, wait_ns = 0;
	bool     resumed = false;
	int64_t  ns = 0;
};
constexpr size_t CommitRing = 16;
inline Commit    g_commits[CommitRing];
inline uint64_t  g_commit_n = 0;
// outcome: Speculation::Outcome (0 Whole, 1 Partly, 2 None, 3 Blocked, 4 Chunk).
inline void NoteCommit(uint32_t queue, uint64_t serial, uint32_t outcome, bool resumed, uint64_t wait_ns) {
	if (!On()) return;
	g.commits.fetch_add(1, std::memory_order_relaxed);
	if (outcome == 3) g.commit_blocked.fetch_add(1, std::memory_order_relaxed);
	if (outcome == 2) g.commit_none.fetch_add(1, std::memory_order_relaxed);
	g_render.last_outcome.store(outcome, std::memory_order_relaxed);
	std::lock_guard lock(g_mutex);
	g_commits[g_commit_n++ % CommitRing] = {queue, outcome, serial, CurTick(), wait_ns, resumed, NowNs()};
}
struct Wait {
	std::atomic<uint64_t> addr {0}, value {0}, ref {0}, mask {0}, serial {0};
	std::atomic<uint32_t> func {0}, intr {0};
	std::atomic<int64_t>  ns {0}, met_ns {0};
};
inline Wait g_waits[Queues];
inline void NoteWaitUnsat(uint32_t intr, uint64_t addr, uint64_t value, uint64_t ref, uint64_t mask, uint32_t func) {
	if (!On()) return;
	g.waits_unsat.fetch_add(1, std::memory_order_relaxed);
	const uint32_t q = t_ctx.queue < Queues ? t_ctx.queue : Queues - 1;
	auto&          w = g_waits[q];
	w.addr.store(addr), w.value.store(value), w.ref.store(ref), w.mask.store(mask), w.func.store(func), w.intr.store(intr);
	w.serial.store(t_ctx.serial), w.ns.store(NowNs()), w.met_ns.store(0);
}
// (acb-diag4) La espera de esa cola se cumplio despues (en el render): la entrada deja de ser "no cumplida" (antes quedaba
// para siempre y el volcado mostraba esperas viejas ya pasadas como si siguieran colgadas).
inline void NoteWaitMet(uint64_t addr) {
	if (!On()) return;
	const uint32_t q = t_ctx.queue < Queues ? t_ctx.queue : Queues - 1;
	auto&          w = g_waits[q];
	if (w.ns.load(std::memory_order_relaxed) != 0 && w.addr.load(std::memory_order_relaxed) == addr && w.met_ns.load() == 0)
		w.met_ns.store(NowNs());
}
// (acb-diag4) Volcado de las colas reales (cabezas, epocas, bloqueos, E1) desde graphicsRun.cpp, con su cerrojo.
inline void (*g_dump_queues)() = nullptr;
constexpr uint32_t Workers = 32;
struct Worker {
	std::atomic<uint32_t> busy {0}, compute {0}, chunk {0}, pass {0};
	std::atomic<uint64_t> serial {0};
	std::atomic<int64_t>  since {0};
};
inline Worker g_workers[2][Workers];
inline void WorkerBegin(bool compute, uint32_t index, uint64_t serial, uint32_t chunk, bool pass) {
	if (!On()) return;
	t_ctx = {compute ? 1u : 0u, serial, index, chunk};
	if (index >= Workers) return;
	auto& w = g_workers[compute ? 1 : 0][index];
	w.serial.store(serial), w.chunk.store(chunk), w.pass.store(pass ? 1 : 0), w.since.store(NowNs()), w.busy.store(1);
}
inline void WorkerEnd(bool compute, uint32_t index) {
	if (!On() || index >= Workers) return;
	g_workers[compute ? 1 : 0][index].busy.store(0);
}

inline void Dump(const char* why, int64_t stalled_ns, uint32_t render_wait, int64_t render_wait_since) {
	const int64_t now = NowNs();
	std::printf("[acb-diag-cuelgue] %.1f ms %s: sin flips %.2f s | tick actual %llu completado %llu\n", Ms(now), why,
	            static_cast<double>(stalled_ns) / 1e9, static_cast<unsigned long long>(CurTick()),
	            static_cast<unsigned long long>(KnownTick()));
	static const char* phases[] = {"ocioso/eligiendo envio", "procesando envio", "confirmando ACB del trabajador", "envio devuelto a su cola",
	                               "OCIOSO con envios en cola que no puede tomar (bucle de 100 us)", "terminado el envio (completo)"};
	const uint32_t ph = g_render.phase.load();
	std::printf("[acb-diag-cuelgue]   render: %s cola %u serie %llu tipo %u desde hace %.2f s; ultima confirmacion outcome %u; "
	            "espera del render (Blackbox) %u%s hace %.2f s\n",
	            ph < 6 ? phases[ph] : "?", g_render.queue.load(), static_cast<unsigned long long>(g_render.serial.load()),
	            g_render.type.load(), static_cast<double>(now - g_render.since.load()) / 1e9, g_render.last_outcome.load(),
	            render_wait, render_wait == 0 ? " (traduciendo, sin espera)" : "",
	            render_wait_since != 0 ? static_cast<double>(now - render_wait_since) / 1e9 : 0.0);
	for (int c = 0; c < 2; ++c)
		for (uint32_t i = 0; i < Workers; ++i) {
			const auto& w = g_workers[c][i];
			if (w.since.load() == 0) continue;
			std::printf("[acb-diag-cuelgue]   trabajador %s %u: %s serie %llu trozo %u%s (desde hace %.2f s)\n", c ? "computo" : "grafica", i,
			            w.busy.load() ? "TRADUCE" : "libre, ultimo", static_cast<unsigned long long>(w.serial.load()), w.chunk.load(),
			            w.pass.load() ? " (pasada de estado)" : "", static_cast<double>(now - w.since.load()) / 1e9);
		}
	for (uint32_t q = 0; q < Queues; ++q) {
		const auto& h = g_heads[q];
		if (h.size.load() == 0 && h.serial.load() == 0) continue;
		std::printf("[acb-diag-cuelgue]   cola %u: %llu envios, cabeza serie %llu tipo %u%s\n", q, static_cast<unsigned long long>(h.size.load()),
		            static_cast<unsigned long long>(h.serial.load()), h.type.load(), h.blocked.load() ? " BLOQUEADA" : "");
	}
	for (uint32_t q = 0; q < Queues; ++q) {
		const auto& w = g_waits[q];
		if (w.ns.load() == 0) continue;
		// (acb-diag4) El valor AHORA en memoria del juego (relectura directa) y si se cumplio despues.
		const uint64_t a   = w.addr.load();
		const uint64_t cur = a != 0 ? static_cast<uint64_t>(*reinterpret_cast<const volatile uint32_t*>(a)) : 0;
		const int64_t  met = w.met_ns.load();
		char           met_s[64];
		if (met != 0) std::snprintf(met_s, sizeof(met_s), "CUMPLIDA despues (hace %.2f s)", static_cast<double>(now - met) / 1e9);
		else std::snprintf(met_s, sizeof(met_s), "sin cumplir en el render");
		std::printf("[acb-diag-cuelgue]   WAIT_REG_MEM no cumplida cola %u (anillo 0x%x) serie %llu: addr 0x%llx valor 0x%llx ref 0x%llx "
		            "mascara 0x%llx func %u, hace %.2f s | %s | memoria AHORA 0x%llx\n",
		            q, w.intr.load(), static_cast<unsigned long long>(w.serial.load()), static_cast<unsigned long long>(a),
		            static_cast<unsigned long long>(w.value.load()), static_cast<unsigned long long>(w.ref.load()),
		            static_cast<unsigned long long>(w.mask.load()), w.func.load(), static_cast<double>(now - w.ns.load()) / 1e9, met_s,
		            static_cast<unsigned long long>(cur));
	}
	if (g_dump_queues != nullptr) g_dump_queues(); // (acb-diag4)
	std::lock_guard lock(g_mutex);
	for (uint64_t i = g_label_n > LabelRing ? g_label_n - LabelRing : 0; i < g_label_n; ++i) {
		const auto& l = g_labels[i % LabelRing];
		std::printf("[acb-diag-cuelgue]   etiqueta %s 0x%llx = 0x%llx cola %u anillo 0x%x %s%s%s tick %llu/%llu hace %.2f s\n",
		            l.kind == 0 ? "EOP" : "WRITE_DATA", static_cast<unsigned long long>(l.addr), static_cast<unsigned long long>(l.value),
		            l.queue, l.intr, l.deferred ? "diferida" : "inmediata", l.spec ? " TRABAJADOR" : "", l.adel ? " ADELANTADA" : "",
		            static_cast<unsigned long long>(l.pend), static_cast<unsigned long long>(l.known), static_cast<double>(now - l.ns) / 1e9);
	}
	for (uint64_t i = g_commit_n > CommitRing ? g_commit_n - CommitRing : 0; i < g_commit_n; ++i) {
		const auto& c = g_commits[i % CommitRing];
		std::printf("[acb-diag-cuelgue]   confirmacion ACB cola %u serie %llu outcome %u%s espera %.3f ms tick %llu hace %.2f s\n", c.queue,
		            static_cast<unsigned long long>(c.serial), c.outcome, c.resumed ? " (reanudada)" : "",
		            static_cast<double>(c.wait_ns) / 1e6, static_cast<unsigned long long>(c.tick), static_cast<double>(now - c.ns) / 1e9);
	}
	std::fflush(stdout);
}

// Vigilante (un hilo, cada 250 ms): sin flips > 2 s con el juego empezado -> Dump una vez (se rearma cuando vuelven).
// Cada 5 s la linea [acb-diag].
inline void StartWatchdog(const std::atomic<uint64_t>* flips, const std::atomic<uint32_t>* render_wait,
                          const std::atomic<int64_t>* render_wait_since, const std::atomic<uint32_t>* scene,
                          const std::atomic<bool>* paused) {
	if (!On()) return;
	static std::atomic<bool> started {false};
	if (started.exchange(true)) return;
	std::printf("[acb-diag] KYTY_ACB_DIAG=1: SOLO MEDIDA. Lineas [acb-diag-lect] (a), [acb-diag-etiq] (b), [acb-diag-copia] (c), "
	            "[acb-diag-cuelgue] (d, sin flips > 2 s) y [acb-diag] cada 5 s.\n");
	std::thread([=] {
		uint64_t last_flips = 0;
		int64_t  last_change = NowNs(), last_report = NowNs();
		bool     dumped = false;
		for (;;) {
			std::this_thread::sleep_for(std::chrono::milliseconds(250));
			const int64_t  now = NowNs();
			const uint64_t f   = flips->load(std::memory_order_relaxed);
			if (!g_game.load(std::memory_order_relaxed) && scene->load(std::memory_order_relaxed) == 1) g_game.store(true);
			if (f != last_flips) last_flips = f, last_change = now, dumped = false;
			if (!dumped && g_game.load() && !paused->load() && now - last_change > 2000000000) {
				dumped = true;
				Dump("CUELGUE", now - last_change, render_wait->load(), render_wait_since->load());
			}
			if (now - last_report >= 5000000000) {
				last_report = now;
				std::printf("[acb-diag] 5 s: lecturas %llu (PERDIDAS %llu, descargadas %llu, protegidas %llu, float 1e10 %llu) | etiquetas grafica inm %llu dif %llu "
				            "ADEL %llu, computo inm %llu dif %llu ADEL %llu, en trabajador %llu | copias CPU %llu GPU %llu directa %llu trabajador "
				            "%llu, CPU con origen GPU sin completar %llu | confirmaciones ACB %llu (bloqueadas %llu, nada %llu) | esperas no cumplidas %llu\n",
				            (unsigned long long) g.reads.load(), (unsigned long long) g.reads_bad.load(), (unsigned long long) g.reads_dl.load(),
				            (unsigned long long) g.reads_prot.load(), (unsigned long long) g.reads_f1e10.load(), (unsigned long long) g.lab_imm[0].load(), (unsigned long long) g.lab_def[0].load(),
				            (unsigned long long) g.lab_adel[0].load(), (unsigned long long) g.lab_imm[1].load(), (unsigned long long) g.lab_def[1].load(),
				            (unsigned long long) g.lab_adel[1].load(), (unsigned long long) g.lab_spec.load(), (unsigned long long) g.copies[0].load(),
				            (unsigned long long) g.copies[1].load(), (unsigned long long) g.copies[2].load(), (unsigned long long) g.copies[3].load(),
				            (unsigned long long) g.copies_src_pending.load(), (unsigned long long) g.commits.load(),
				            (unsigned long long) g.commit_blocked.load(), (unsigned long long) g.commit_none.load(),
				            (unsigned long long) g.waits_unsat.load());
				std::fflush(stdout);
			}
		}
	}).detach();
}

} // namespace AcbDiag
