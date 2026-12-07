#pragma once
// (PROT-MENOS2) KYTY_PROT_MENOS (default: on with native memory, off without it; =0 off, =1 on): pages the game writes again and again stop being
// write-protected ("hot" pages, RegionManager).
//
// Why (log 20261124-054756-507: 73,600 protect_calls/s on average, [fps+]; earlier logs: cpuheap 39-80 % of them):
// the general heap (cpuheap) shares pages between data the GPU reads and engine objects the CPU rewrites every frame.
// Ghidra (eboot 01.007.000): the top writer of cpuheap pages GPU work reads ([anuncio] "VETADA antes", 106 M refusals
// in the logs) is eboot+0xab4939 in FUN_00ab46f0, a per-frame loop over the draw objects of a list (param_3+0x28..0x30,
// each object's sub-list at +0xa0..+0xa8) that stores a distance fade/LOD factor at object+0x178 (and +0x174/+0x17c)
// for every object, every frame. Those fields are CPU bookkeeping, but they live on the same 4 KiB pages as bytes the
// GPU reads, so every frame: write fault (unprotect) -> upload -> reprotect, for each such page.
//
// What changes: a page that takes a second CPU write fault inside a 500 ms window becomes hot. A hot page is never
// write-protected again; instead it is made CPU-dirty again before EVERY submission (MemoryTracker::HotRedirty, same
// point as KYTY_VOLATILE), so whatever GPU work uses it uploads the current bytes - no stale data (the window is the
// one KYTY_VOLATILE has: a write landing during a submission's own work is taken at the next submission). Every 2 s a
// region's hot pages go back to the normal watch (dirty first, so nothing is lost); pages still written every frame
// become hot again after two faults. At most kMaxHotPages pages are hot (the rest stay as today).
//
// (PROT-MENOS2) Log 20261124-063947-246: making EVERY clean hot page dirty before every submission re-uploaded ~14,800
// pages ~7 times a frame (3.5 M pages/s, upload_bytes ~480 MB/frame, frame 13 -> 27.6 ms). Now, with native memory
// (KYTY_RAIZ=1: guest memory is MEM_WRITE_WATCH), HotStep reads the write watch (GetWriteWatch + reset, one call per run
// of hot pages) and makes dirty only the clean hot pages written since the last read: what a write fault did before,
// without the faults. Clean hot pages not written stay clean (no upload) and are looked at again next submission.
// Without native memory (or KYTY_PROT_MENOS_WW=0) the PROT-MENOS behaviour (all of them dirty).
// A demoted page still clean is write-protected again (normal watch) and the write watch read once more after that,
// so a write landing in between makes it dirty as a fault would.
#include "local/buf-dinamico.h" // (buf-dinamico)
#include "local/frame-nativo.h"
#include "local/prot-crece.h" // (prot-caliente: VirtualProtect de todos los hilos para la linea [prot-caliente])

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// (PROT-MENOS2) kernel/memory.h (declared here: regionManager.h includes this header).
namespace Libs::LibKernel::Memory {
bool     NativeMemoryEnabled();
uint64_t NativeTakeWritten(uint64_t vaddr, uint64_t size, uint64_t* pages, uint64_t max, bool* failed);
uint64_t NativePeekWritten(uint64_t vaddr, uint64_t size, uint64_t* pages, uint64_t max, bool* failed); // (PROT-MENOS4)
} // namespace Libs::LibKernel::Memory

namespace Loader::DemonsSoulsWriteAudit {
[[nodiscard]] uint64_t StaleUsesTotal() noexcept; // (PROT-MENOS7: the stale check's total, KYTY_PROT_MENOS_V7=2)
} // namespace Loader::DemonsSoulsWriteAudit

namespace ProtMenos {

constexpr uint64_t kWindowMs    = 500;
// (prot-caliente3) 30 s -> 2 s: con 30 s (log 035156) se quedaban calientes 62-78K paginas escritas de vez en cuando, y
// cada una obliga a leer su region en cada envio. Ahora solo quedan las escritas en la ultima ventana de 2 s (las del
// ping-pong: escritas cada fotograma). Sin vaiven para ellas: una pagina escrita cada fotograma nunca se degrada; una
// escrita cada pocos segundos vuelve a la vigilancia normal (1 fallo + 1 re-proteccion por escritura, lo de siempre).
constexpr uint64_t kDemoteMs    = 2000;
// (buf-dinamico) Con KYTY_BUF_DINAMICO, 10 s (histeresis: una pagina dinamica sale tras 10 s sin escrituras halladas).
[[nodiscard]] inline uint64_t DemoteMs() noexcept { return BufDinamico::On() ? 10000 : kDemoteMs; }
constexpr int64_t  kMaxHotPages = 262144; // (prot-caliente2: 32768 -> 262144, 1 GiB; el coste de lectura va por region, no por pagina)
constexpr size_t   kMaxRegions  = 1u << 16u;

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		// (PROT-MENOS2) Encendido por defecto con memoria nativa (KYTY_NATIVE_MEMORY: MEM_WRITE_WATCH, solo se resube lo
		// escrito). Sin ella, apagado (log 063947: 480 MB/frame). KYTY_PROT_MENOS=0 lo apaga, =1 lo fuerza.
		const char* v = std::getenv("KYTY_PROT_MENOS");
		if (v != nullptr && v[0] == '0') return false;
		// (buf-dinamico, 12-07) Las paginas calientes son las dinamicas: encendido con KYTY_BUF_DINAMICO (por defecto),
		// sin GetWriteWatch (comparacion con la sombra de lo subido, buf-dinamico.h). No necesita memoria nativa.
		if (BufDinamico::On()) return true;
		if (v != nullptr && v[0] == '1') return true;
		// (prot-caliente, 12-06) Encendido por defecto con memoria nativa (KYTY_PROT_CALIENTE=0 lo apaga). Log
		// 20261206-223116-265, linea [prot-crece]: todo el reapply viene de la re-proteccion tras subir (subida_epoca,
		// 25K llamadas/s, 100K paginas/s) y VirtualProtect de todos los hilos sube a 108K/s y 520-640 ms/s, con paginas
		// vigiladas planas (~900K): ping-pong fallo -> liberar -> subir -> re-proteger de las paginas que el juego
		// escribe cada fotograma. Las paginas calientes (2 fallos de escritura en 500 ms) ya no se re-protegen; antes de
		// cada uso se lee su write watch (MEM_WRITE_WATCH de la memoria nativa) y solo lo escrito se sube (V7 + V8: por
		// rango, en todos los hilos y BDA, relectura dentro del mismo envio). Sin memoria nativa sigue apagado (el modo
		// viejo resubia todo: 480 MB/frame, log 063947).
		const char* c = std::getenv("KYTY_PROT_CALIENTE");
		if (c != nullptr && c[0] == '0') return false;
		// (12-07) APAGADO otra vez por defecto: log 20261207-031950-382 con el encendido (V7+V8): GetWriteWatch 13159
		// llamadas por fotograma, vaiven promover/degradar ~1000/s, VirtualProtect aun 30K/s, 30 fps.
		// (prot-caliente2) Rediseno (regionManager.h HotStep/HotDemote/HotLazy): una lectura por region y envio, sin
		// relecturas; degradar a los 2 s (prot-caliente3); sin bloqueos. Sigue APAGADO por defecto hasta medirlo: KYTY_PROT_CALIENTE=1.
		return c != nullptr && c[0] == '1' && ::Libs::LibKernel::Memory::NativeMemoryEnabled();
	}();
	return on;
}

// (PROT-MENOS2) Only the written hot pages made dirty (write watch). Needs native memory (MEM_WRITE_WATCH).
[[nodiscard]] inline bool WatchOn() noexcept {
	static const bool on = [] {
		// (PROT-MENOS3, 11-24) Antes devolvia false siempre: con KYTY_PROT_MENOS=1 corria el modo viejo (todas las
		// paginas calientes sucias antes de CADA envio). Log 20261124-082011-604 (intro, mismo tramo que 081541/080436):
		// [fps] cpu 14.5 ms/frame frente a 1.3-1.4 sin PROT-MENOS, frame 21-27 ms frente a 16.7; SLOW Frame queue_run
		// ~24 ms con 4-14 comandos y draw_us <100 us (tiempo en HotStep/BDA, no en dibujar). Ahora sigue a On():
		// solo se resube lo que la vigilancia de escritura dice escrito (ab46f0 escribe +0x174..+0x193 una vez por frame).
		// Necesita memoria nativa (MEM_WRITE_WATCH). KYTY_PROT_MENOS_WW=0 vuelve al modo viejo.
		const char* v = std::getenv("KYTY_PROT_MENOS_WW");
		if (v != nullptr && v[0] == '0') return false;
		if (BufDinamico::On()) return false; // (buf-dinamico: nada de GetWriteWatch)
		return On() && ::Libs::LibKernel::Memory::NativeMemoryEnabled();
	}();
	return on;
}

// (PROT-MENOS7) KYTY_PROT_MENOS_V7 (default 0 = as PROT-MENOS6; =1 on). Log 20261127-002348-707 (KYTY_PROT_MENOS=1):
// HotRedirty 3.5 ms/frame = full scans (8.8/frame x ~210 regions = ~1,560 peeks, ~1.4 ms) + lazy HotSteps (944/frame,
// 2.07 ms, ~2.2 us each); 3,254 GetWriteWatch/frame (~1.06 us each); 16,384 hot pages (the cap) of which only ~1,230
// written per frame (resubido 4.8 MiB/frame) and 129K clean-hot page looks/frame; promoted ~= demoted (thrash).
// With it:
//  1. Lazy check gated by the QUERY RANGE: a region's write watch is read for a submission only when the query's own
//     pages hold clean hot pages (before: any query on the region). Exact: a query reads only its range.
//  2. Lazy check on every thread (not only the GPU thread; never inside an upload callback) and before BDA reads
//     (GpuResourceManager::PrepareBdaReadRanges / PrepareBda, MemoryTracker::HotLazyListed): every reader of tracker
//     state is covered, so the full scan runs once per flip only (the burst of FUN_00a56270), not every 2 ms.
//  3. Benefit-capped hot set: at each demotion pass (2 s) a region whose found writes x kFaultUs (fault + unprotect +
//     reprotect spared) do not pay its write-watch calls x kCallUs goes back to the normal watch whole and is banned
//     from promotion for kBanMs (no promote/demote thrash); otherwise only pages written in >= 2 of the 4 500 ms
//     sub-windows (sustained writers) stay hot.
constexpr uint64_t kSubMs   = 500;
constexpr uint64_t kBanMs   = 10000;
constexpr uint64_t kFaultUs = 5; // (fault round trip + VirtualProtect open + reprotect)
constexpr uint64_t kCallUs  = 1; // (3.5 ms / 3,254 GetWriteWatch per frame, log 002348)
[[nodiscard]] inline bool V7() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PROT_MENOS_V7");
		// (prot-caliente) Por defecto V7 encendido (=0 vuelve al modo PROT-MENOS6). =2: + comprobacion de datos viejos.
		const bool  y = On() && !(v != nullptr && v[0] == '0');
		if (On()) {
			std::printf("[prot-caliente] diseno 2: lectura del write watch 1 vez por region y envio (con reset, por tramos "
			            "contiguos), sin relecturas; degradar a los %llu s sin escrituras; tope %lld paginas\n",
			            static_cast<unsigned long long>(kDemoteMs / 1000), static_cast<long long>(kMaxHotPages));
			std::fflush(stdout);
		}
		return y;
	}();
	return on;
}
inline std::atomic<uint64_t> g_gate_skip {0}; // (V7) lazy checks skipped: no clean hot page in the query range
inline std::atomic<uint64_t> g_bda_lazy {0};  // (V7) BDA prepares that ran the lazy check
inline std::atomic<uint64_t> g_banned {0};    // (V7) regions demoted whole for not paying
inline std::atomic<uint64_t> g_other_thread {0}; // (V7) lazy HotSteps done off the GPU thread
inline std::atomic<uint64_t> g_recheck {0};     // (PROT-MENOS8) write-watch re-reads of a query's clean hot pages
inline std::atomic<uint64_t> g_recheck_hit {0}; // (PROT-MENOS8) pages they found written (missed before: stale)
inline std::atomic<uint64_t> g_nopromo {0};     // (PROT-MENOS8) promotions refused: page demoted < 10-20 s ago
inline std::atomic<uint64_t> g_avoided {0};     // (prot-caliente) paginas calientes que quedaron limpias SIN re-proteger

[[nodiscard]] inline uint64_t NowMs() noexcept {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

inline std::atomic<int64_t>  g_hot_pages {0};      // now
inline std::atomic<uint64_t> g_promoted {0};       // pages made hot (total)
inline std::atomic<uint64_t> g_refused {0};        // pages refused by the cap (total)
inline std::atomic<uint64_t> g_redirty_pages {0};  // pages made CPU-dirty again before submissions (total)
inline std::atomic<uint64_t> g_demoted {0};        // pages given back to the normal watch (total)
// (PROT-MENOS2) Totals: GetWriteWatch reads (and those refused: the run taken as written), clean hot pages left clean
// (not written: no re-upload), pages made dirty by the read after a demotion, microseconds in HotRedirty.
inline std::atomic<uint64_t> g_ww_calls {0};
inline std::atomic<uint64_t> g_ww_failed {0};
inline std::atomic<uint64_t> g_ww_unchanged {0};
inline std::atomic<uint64_t> g_ww_late {0};
inline std::atomic<uint64_t> g_step_us {0};

// (PROT-MENOS4) For the [prot-menos] line (Report, every 5 s, always with KYTY_PROT_MENOS=1): game frames (flips),
// HotRedirty calls (one per submission), its time and HotStep's (under the lock), span reads without reset, CPU write
// faults over tracked pages, hot pages kept at a demotion because they were written in the last window.
inline std::atomic<uint64_t> g_frames {0};
inline std::atomic<uint64_t> g_hot_calls {0};
inline std::atomic<uint64_t> g_redirty_us {0};
inline std::atomic<uint64_t> g_peek_calls {0};
inline std::atomic<uint64_t> g_cpu_writes {0};
inline std::atomic<uint64_t> g_kept {0};
inline std::atomic<size_t>   g_hot_regions {0};

inline void NoteFlip() noexcept { g_frames.fetch_add(1, std::memory_order_relaxed); }

// (PROT-MENOS5) Log 20261124-105007-224: 298.8 submissions/frame x ~51 regions = 15,335 GetWriteWatch/frame, HotRedirty
// 29.9 ms/frame (frame 26-30 ms against ~14 ms without PROT-MENOS). Ghidra (eboot 01.007.000): the hot fields
// (+0x170..+0x19f of each draw object, vmovss at 0xa55a8f..0xa55add in FUN_00a558e0) are written in ONE burst per frame:
// FUN_00a56270 walks the frame's update list once (+0x229160..+0x229168) and calls FUN_00a558e0 per object; it is called
// once, from the per-frame update stage FUN_00a227d0, before that stage queues the frame's jobs and builds
// (0xa10c80, 0xac5fc0, 0xa345f0, 0xa41340, 0xab90f0). So the write watch is read (HotStep over every region) at the
// first submission after each flip and then at most once every GAP us (KYTY_PROT_MENOS_GAP_US, default 2000; 0 = every
// submission, the PROT-MENOS4 behaviour). No write is lost: a clean hot page stays clean and its watch bit set until a
// scan takes it; a skipped scan only delays it <= GAP us, the same kind of window KYTY_VOLATILE has.
inline std::atomic<uint64_t> g_scans {0};

// (PROT-MENOS6) Lazy check at use. ScanDue (PROT-MENOS5) left the submissions between two scans reading hot pages the
// game wrote after the last scan (log 20261124-110544-630: 1.1 scans for ~300 submissions per frame, then GPU device
// lost and broken graphics). Every submission now moves g_submit_gen (HotRedirty, one fetch_add); the GPU thread's
// tracker queries (CpuModificationEpoch, IsRegionCpuModified, IsRegionFullyCpuModified, ForEachUploadRange) run
// RegionManager::HotLazy on each region they touch: the region's write watch is read once per submission, and only
// when that submission's work asks about it and it has clean hot pages. No write between two submissions is missed.
inline std::atomic<uint64_t> g_submit_gen {1};
inline std::atomic<uint64_t> g_lazy_calls {0}; // lazy HotSteps (a region read for a submission)
inline std::atomic<uint64_t> g_lazy_ns {0};
inline thread_local bool     t_gpu_thread = false; // (set by HotRedirty: lazy checks only on the GPU thread)
[[nodiscard]] inline bool LazyOn() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PROT_MENOS_LAZY");
		if (v != nullptr && v[0] == '0') return false;
		return On();
	}();
	return on;
} // full scans (HotStep over the regions), for [prot-menos]

[[nodiscard]] inline uint64_t GapUs() noexcept {
	static const uint64_t gap = [] {
		const char* v = std::getenv("KYTY_PROT_MENOS_GAP_US");
		if (v != nullptr && v[0] >= '0' && v[0] <= '9') return static_cast<uint64_t>(std::strtoull(v, nullptr, 10));
		return static_cast<uint64_t>(2000);
	}();
	return gap;
}
[[nodiscard]] inline uint64_t NowUs() noexcept {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}
// One thread (HotRedirty, GPU thread).
[[nodiscard]] inline bool ScanDue() noexcept {
	static uint64_t last_frame = ~0ull;
	const uint64_t  frame      = g_frames.load(std::memory_order_relaxed);
	if (frame == last_frame) return false; // (prot-caliente2: once per flip: the demotion pass only)
	last_frame = frame;
	g_scans.fetch_add(1, std::memory_order_relaxed);
	return true;
}

// Regions that ever had hot pages (RegionManager*, never freed by the tracker). Appended under the region's lock.
inline std::atomic<void*>  g_regions[kMaxRegions] {};
inline std::atomic<size_t> g_region_count {0};

[[nodiscard]] inline bool ListRegion(void* manager) noexcept {
	const size_t i = g_region_count.fetch_add(1, std::memory_order_acq_rel);
	if (i >= kMaxRegions) {
		g_region_count.fetch_sub(1, std::memory_order_acq_rel);
		return false;
	}
	g_regions[i].store(manager, std::memory_order_release);
	return true;
}

// Takes up to `want` pages of the cap; returns how many were granted.
[[nodiscard]] inline int64_t Reserve(int64_t want) noexcept {
	int64_t cur = g_hot_pages.load(std::memory_order_relaxed);
	for (;;) {
		const int64_t room = (BufDinamico::On() ? static_cast<int64_t>(BufDinamico::kSlots) : kMaxHotPages) - cur;
		if (room <= 0) return 0;
		const int64_t take = want < room ? want : room;
		if (g_hot_pages.compare_exchange_weak(cur, cur + take, std::memory_order_acq_rel)) return take;
	}
}
inline void Release(int64_t pages) noexcept { g_hot_pages.fetch_sub(pages, std::memory_order_acq_rel); }

// (PROT-MENOS4) One thread (HotRedirty, GPU thread). Every 5 s, independent of the write audit.
inline void Report() noexcept {
	struct Snap {
		uint64_t frames, calls, redirty_us, step_us, ww, peek, pages, cpu_writes, promoted, demoted, kept, late, failed, unchanged, scans, lazy, lazy_ns, skip, other, bda, banned, recheck, rhit, nopromo;
	};
	static uint64_t last_ms = 0;
	static Snap     last {};
	const uint64_t  now = NowMs();
	if (last_ms == 0) {
		last_ms = now;
		return;
	}
	if (now - last_ms < 5000) return;
	const auto ld = [](const std::atomic<uint64_t>& a) { return a.load(std::memory_order_relaxed); };
	const Snap cur {ld(g_frames), ld(g_hot_calls), ld(g_redirty_us), ld(g_step_us), ld(g_ww_calls), ld(g_peek_calls),
	                ld(g_redirty_pages), ld(g_cpu_writes), ld(g_promoted), ld(g_demoted), ld(g_kept), ld(g_ww_late),
	                ld(g_ww_failed), ld(g_ww_unchanged), ld(g_scans), ld(g_lazy_calls), ld(g_lazy_ns), ld(g_gate_skip),
	                ld(g_other_thread), ld(g_bda_lazy), ld(g_banned), ld(g_recheck), ld(g_recheck_hit), ld(g_nopromo)};
	const double secs   = static_cast<double>(now - last_ms) / 1000.0;
	const double frames = cur.frames > last.frames ? static_cast<double>(cur.frames - last.frames) : 1.0;
	const auto   pf     = [&](uint64_t a, uint64_t b) { return static_cast<double>(a - b) / frames; };
	std::printf("[prot-menos] %.1f s: %.0f frames, envios/frame %.1f, HotRedirty %.0f us/frame (HotStep %.0f), GetWriteWatch "
	            "%.1f/frame (lecturas %.1f + reset %.1f, fallidas %llu), calientes %lld pag (%.1f MiB, %zu regiones), "
	            "resubido %.2f MiB/frame, sin escribir %.0f pag/frame, fallos escritura CPU %.0f/s, promovidas %llu, "
	            "degradadas %llu, mantenidas %llu, tardias %llu, ww=%d, lecturas completas/frame %.1f (gap %llu us), perezosas %.1f/frame %.0f us/frame (lazy=%d); v7=%d: saltadas por rango %.1f/frame, fuera del hilo GPU %.1f/frame, BDA %.1f/frame, regiones sin beneficio %llu; v8: relecturas %.1f/frame (paginas escritas halladas %llu), re-promociones evitadas %llu\n",
	            secs, frames, pf(cur.calls, last.calls), pf(cur.redirty_us, last.redirty_us), pf(cur.step_us, last.step_us),
	            pf(cur.ww + cur.peek, last.ww + last.peek), pf(cur.peek, last.peek), pf(cur.ww, last.ww),
	            static_cast<unsigned long long>(cur.failed - last.failed),
	            static_cast<long long>(g_hot_pages.load(std::memory_order_relaxed)),
	            static_cast<double>(g_hot_pages.load(std::memory_order_relaxed)) * 4096.0 / (1024.0 * 1024.0),
	            g_hot_regions.load(std::memory_order_relaxed), pf(cur.pages, last.pages) * 4096.0 / (1024.0 * 1024.0),
	            pf(cur.unchanged, last.unchanged), static_cast<double>(cur.cpu_writes - last.cpu_writes) / secs,
	            static_cast<unsigned long long>(cur.promoted - last.promoted),
	            static_cast<unsigned long long>(cur.demoted - last.demoted), static_cast<unsigned long long>(cur.kept - last.kept),
	            static_cast<unsigned long long>(cur.late - last.late), WatchOn() ? 1 : 0,
	            pf(cur.scans, last.scans), static_cast<unsigned long long>(GapUs()), pf(cur.lazy, last.lazy),
	            pf(cur.lazy_ns, last.lazy_ns) / 1000.0, LazyOn() ? 1 : 0, V7() ? 1 : 0, pf(cur.skip, last.skip),
	            pf(cur.other, last.other), pf(cur.bda, last.bda), static_cast<unsigned long long>(cur.banned - last.banned), pf(cur.recheck, last.recheck),
	            static_cast<unsigned long long>(cur.rhit - last.rhit), static_cast<unsigned long long>(cur.nopromo - last.nopromo));
	{ // (prot-caliente) resumen: lo que corta el ping-pong de proteccion
		static uint64_t lvp = 0, lvp_ns = 0, lav = 0;
		const uint64_t  vp = ProtCrece::g_vp_calls.load(std::memory_order_relaxed), vp_ns = ProtCrece::g_vp_ns.load(std::memory_order_relaxed);
		const uint64_t  av = g_avoided.load(std::memory_order_relaxed);
		std::printf("[prot-caliente] %.1f s: GetWriteWatch %.1f/frame (objetivo <100), lectura %.0f us/frame (objetivo <300; "
		            "lecturas de region %.1f/frame), paginas calientes %lld (tope %lld, rechazadas %llu), promovidas %.0f/s, "
		            "degradadas %.0f/s, VirtualProtect todos los hilos %.0f/s %.2f ms/s, fallos escritura CPU %.0f/s, "
		            "re-protecciones evitadas %.0f pag/s, subido por write watch %.2f MB/s, envios/frame %.1f\n",
		            secs, pf(cur.ww + cur.peek, last.ww + last.peek), pf(cur.redirty_us, last.redirty_us) + pf(cur.lazy_ns, last.lazy_ns) / 1000.0,
		            pf(cur.lazy, last.lazy), static_cast<long long>(g_hot_pages.load(std::memory_order_relaxed)),
		            static_cast<long long>(kMaxHotPages), static_cast<unsigned long long>(g_refused.load(std::memory_order_relaxed)),
		            static_cast<double>(cur.promoted - last.promoted) / secs, static_cast<double>(cur.demoted - last.demoted) / secs,
		            static_cast<double>(vp - lvp) / secs, static_cast<double>(vp_ns - lvp_ns) / 1e6 / secs,
		            static_cast<double>(cur.cpu_writes - last.cpu_writes) / secs, static_cast<double>(av - lav) / secs,
		            static_cast<double>(cur.pages - last.pages) * 4096.0 / (1024.0 * 1024.0) / secs, pf(cur.calls, last.calls));
		if (BufDinamico::On()) BufDinamico::Report(secs, frames, av, vp); // (buf-dinamico)
		lvp = vp;
		lvp_ns = vp_ns;
		lav = av;
	}
	if (const char* v = std::getenv("KYTY_PROT_MENOS_V7"); v != nullptr && v[0] == '2')
		std::printf("[prot-menos] COMPROBACION (V7=2): usos con datos viejos %llu desde el arranque (paginas sin vigilancia y "
		            "calientes, muestreo 1/64; tiene que ser 0)\n",
		            static_cast<unsigned long long>(::Loader::DemonsSoulsWriteAudit::StaleUsesTotal()));
	std::fflush(stdout);
	last    = cur;
	last_ms = now;
}

} // namespace ProtMenos
