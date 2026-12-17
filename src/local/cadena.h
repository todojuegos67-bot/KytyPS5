// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
// (cadena) KYTY_CADENA=1 (apagado por defecto; apagado = una carga relajada en cada LiveTrace::Event): la cadena del
// fotograma juego -> render -> GPU, para saber que gobierna el ritmo cuando el render espera trabajo ~2 ms por fotograma.
// Ancla: el flip del hilo de render (LiveControl::Flip). Por fotograma, en us desde el flip anterior:
//   envios del juego (Submit): cuantos, el primero y el ultimo; GuestDone (fin de fotograma del juego)
//   esperas del hilo de render por trabajo (RenderIdle): total, cuantas, y donde empieza / acaba la mas larga
//   esperas de eventos del juego (EqueueWait, sceKernelWaitEqueue): total por fotograma del hilo que mas espera, y donde
//   acaba su ultima espera; trabajos de la GPU terminados (TickDone): cuantos y el ultimo; FlipComplete (EOP del flip)
// Linea [cadena] cada 5 s con las medias. Lectura: si la espera larga del render acaba justo despues del primer envio, y
// ese envio llega justo despues de que acaba la espera de eventos del juego, y esta acaba con un TickDone / FlipComplete,
// el juego espera a la GPU (EOP) y el render al juego: el ritmo lo marca la latencia de la GPU, no la CPU.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>

#include "local/local-platform.h"
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

namespace Cadena {

inline std::atomic<bool> g_on {false};
[[nodiscard]] inline bool Init() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_CADENA");
		const bool  is = v != nullptr && v[0] == '1';
		if (is) {
			g_on.store(true, std::memory_order_relaxed);
			std::printf("[cadena] KYTY_CADENA=1: cadena juego -> render -> GPU por fotograma, linea cada 5 s\n");
			std::fflush(stdout);
		}
		return is;
	}();
	return on;
}

// Tipos de LiveTrace (live-trace.h).
enum : uint32_t { TSubmit = 1, TGuestDone = 2, TEqueueWait = 7, TFlipComplete = 9, TRenderIdle = 14, TTickDone = 20 };

inline std::atomic<uint64_t> g_frame_tsc {0};
// Del fotograma en curso (TSC absolutos; 0 = nada).
inline std::atomic<uint64_t> g_sub_n {0}, g_sub_first {0}, g_sub_last {0}, g_guest_done {0}, g_tick_n {0}, g_tick_last {0},
    g_flip_done {0};
inline std::atomic<uint64_t> g_idle_sum {0}, g_idle_n {0}, g_idle_max {0}, g_idle_max_begin {0};
inline thread_local uint64_t t_idle_begin = 0, t_wait_begin = 0;
// (cadena 2) Los hilos del juego que envian trabajo (Submit en ese hilo): sus esperas (F0Measure::WaitScope, por tipo y por
// sitio del eboot) y su espera en AgcSuspendPoint (GuestGpu::Done), por fotograma.
inline thread_local bool     t_submitter   = false;
inline thread_local uint64_t t_suspend_tsc = 0;
// 0 sema 1 cond 2 mutex 3 flag 4 equeue 5 sleep 6 join 7 rwlock 8 disco 9 suspend; (paso-largo) 10 gpu (MasterSemaphore::Wait)
// 11 falta (manejador de fallos de pagina) 12 bits (asentado 0xa1f290) 13 ticket (TicketBackoff, 0xbed690) 14 espera-jobs
// (SpinBackoff, 0x83b6fd) 15 ocio (WaitForWork) 16 flip (FlipQueue::Wait) 17 disco de OTROS hilos (lecturas/Ampr de hilos que
// no envian) 18 sync (GuestGpu::SendCommandSync: el juego espera su turno en el hilo de render)
constexpr int                Kinds         = 19;
constexpr int                KGpu = 10, KFalta = 11, KBits = 12, KTicket = 13, KJobs = 14, KOcio = 15, KFlip = 16, KDiscoOtros = 17,
                             KSync = 18;
inline std::atomic<uint64_t> g_gw_sum[Kinds] {}, g_gw_n {0}, g_gw_last_end {0}, g_gw_first_begin {0};
struct Site {
	uintptr_t ret  = 0;
	int       kind = 0;
	uint64_t  ticks = 0, n = 0;
};
inline std::mutex g_site_mutex;
inline Site       g_sites[32];
constexpr int                WaitSlots    = 8;
struct WaitSlot {
	std::atomic<uint32_t> tid {0};
	std::atomic<uint64_t> sum {0}, n {0}, last_end {0};
};
inline WaitSlot g_wait[WaitSlots];

// ---- (paso-largo) Por PASO DEL JUEGO (de una salida de sceAgcSuspendPoint a la siguiente, en el hilo que sea): lo que
// esperaron los hilos del juego que envian, por tipo (suma, veces, la mayor con su sitio y su hilo), el ocio del render, los
// envios y las lecturas de fichero de cualquier hilo. Un paso de mas de KYTY_PASO_LARGO_MS (25) deja un registro que el hilo
// de render escribe como linea [paso-largo] en el flip siguiente (nada se escribe en el hilo del juego).
struct PasoKind {
	std::atomic<uint64_t>  sum {0}, n {0}, max {0};
	std::atomic<uintptr_t> max_ret {0};
	std::atomic<uint32_t>  max_tid {0};
};
inline PasoKind              g_paso[Kinds];
inline std::atomic<uint64_t> g_paso_idle {0}, g_paso_idle_max {0}, g_paso_sub_n {0}, g_paso_sub_first {0}, g_paso_sub_last {0};
inline std::atomic<uint64_t> g_paso_last_exit {0}, g_paso_enter {0};
inline std::atomic<double>   g_tpus {0.0}; // ticks del TSC por us (OnFlip)
inline uint32_t              CachedTid() {
	thread_local uint32_t tid = LocalPlatform::ThreadId();
	return tid;
}
inline void PasoNote(int kind, uint64_t d, const void* ret) {
	auto& p = g_paso[kind];
	p.sum.fetch_add(d, std::memory_order_relaxed);
	p.n.fetch_add(1, std::memory_order_relaxed);
	uint64_t m = p.max.load(std::memory_order_relaxed);
	while (d > m) {
		if (p.max.compare_exchange_weak(m, d, std::memory_order_relaxed)) {
			p.max_ret.store(reinterpret_cast<uintptr_t>(ret), std::memory_order_relaxed);
			p.max_tid.store(CachedTid(), std::memory_order_relaxed);
			break;
		}
	}
}
// Un registro de paso largo (doubles en ms; el hilo de render lo escribe).
struct PasoRec {
	double   step = 0, build = 0, idle = 0, idle_max = 0, sub_first = -1, sub_last = -1;
	uint64_t sub_n = 0;
	double   sum[Kinds] {}, max[Kinds] {};
	uint64_t n[Kinds] {};
	uintptr_t ret[Kinds] {};
	uint32_t  tid[Kinds] {};
	uint64_t  begin_tsc = 0, end_tsc = 0;
};
inline std::mutex           g_paso_mutex;
inline PasoRec              g_paso_ring[32];
inline uint32_t             g_paso_count = 0; // (bajo g_paso_mutex)
inline std::atomic<uint64_t> g_paso_steps {0}, g_paso_long {0}, g_paso_dropped {0};
inline double               PasoUmbralMs() {
	static const double ms = [] {
		const char* v = std::getenv("KYTY_PASO_LARGO_MS");
		const double r = v != nullptr && v[0] != '\0' ? std::atof(v) : 25.0;
		return r > 1.0 ? r : 25.0;
	}();
	return ms;
}
// Fallos de pagina DUROS: un hilo aparte cada 2 ms anota (TSC, lecturas de pagina del sistema, fallos y residente del
// proceso) en un anillo; el registro de un paso largo saca las diferencias de su tramo (sin coste en el hilo del juego).
struct MemSample {
	uint64_t tsc = 0, page_reads = 0, page_read_ios = 0, faults = 0, ws_mb = 0;
};
inline MemSample             g_mem_ring[2048];
inline std::atomic<uint64_t> g_mem_next {0};
bool                         MemSamplerStart(); // (local/cadena-mem.cpp)
inline bool                  MemAt(uint64_t tsc, MemSample* out) { // la muestra mas reciente anterior o igual a tsc
	const uint64_t next = g_mem_next.load(std::memory_order_acquire);
	const uint64_t n    = next < 2048 ? next : 2048;
	for (uint64_t i = 1; i <= n; ++i) {
		const MemSample& m = g_mem_ring[(next - i) % 2048];
		if (m.tsc != 0 && m.tsc <= tsc) {
			*out = m;
			return true;
		}
	}
	return false;
}

inline void MinStore(std::atomic<uint64_t>& a, uint64_t v) {
	uint64_t cur = a.load(std::memory_order_relaxed);
	while ((cur == 0 || v < cur) && !a.compare_exchange_weak(cur, v, std::memory_order_relaxed)) {}
}

// Desde LiveTrace::Event (cualquier hilo).
inline void Note(uint32_t type, uint64_t a, uint32_t tid) {
	const uint64_t now = __rdtsc();
	switch (type) {
		case TSubmit:
			t_submitter = true;
			g_sub_n.fetch_add(1, std::memory_order_relaxed);
			MinStore(g_sub_first, now);
			g_sub_last.store(now, std::memory_order_relaxed);
			g_paso_sub_n.fetch_add(1, std::memory_order_relaxed); // (paso-largo)
			MinStore(g_paso_sub_first, now);
			g_paso_sub_last.store(now, std::memory_order_relaxed);
			break;
		case TGuestDone: g_guest_done.store(now, std::memory_order_relaxed); break;
		case TFlipComplete: g_flip_done.store(now, std::memory_order_relaxed); break;
		case TTickDone:
			g_tick_n.fetch_add(1, std::memory_order_relaxed);
			g_tick_last.store(now, std::memory_order_relaxed);
			break;
		case TRenderIdle:
			if (a == 1) {
				t_idle_begin = now;
			} else if (t_idle_begin != 0) {
				const uint64_t d = now - t_idle_begin;
				g_idle_sum.fetch_add(d, std::memory_order_relaxed);
				g_idle_n.fetch_add(1, std::memory_order_relaxed);
				g_paso_idle.fetch_add(d, std::memory_order_relaxed); // (paso-largo)
				if (d > g_paso_idle_max.load(std::memory_order_relaxed)) g_paso_idle_max.store(d, std::memory_order_relaxed);
				if (d > g_idle_max.load(std::memory_order_relaxed)) {
					g_idle_max.store(d, std::memory_order_relaxed);
					g_idle_max_begin.store(t_idle_begin, std::memory_order_relaxed);
				}
				t_idle_begin = 0;
			}
			break;
		case TEqueueWait:
			if (a == 1) {
				t_wait_begin = now;
			} else if (t_wait_begin != 0) {
				const uint64_t d = now - t_wait_begin;
				t_wait_begin     = 0;
				for (auto& s: g_wait) {
					uint32_t cur = s.tid.load(std::memory_order_relaxed);
					if (cur == 0 && s.tid.compare_exchange_strong(cur, tid, std::memory_order_relaxed)) cur = tid;
					if (cur != tid) continue;
					s.sum.fetch_add(d, std::memory_order_relaxed);
					s.n.fetch_add(1, std::memory_order_relaxed);
					s.last_end.store(now, std::memory_order_relaxed);
					break;
				}
			}
			break;
		default: break;
	}
}

// Hilo del juego que envia: una espera (F0Measure::WaitScope) empieza / acaba.
[[nodiscard]] inline uint64_t WaitBegin() {
	return g_on.load(std::memory_order_relaxed) && t_submitter ? __rdtsc() : 0;
}
// (paso-largo) Las lecturas de fichero (kind 8) se miden en cualquier hilo: en uno que no envia cuentan como KDiscoOtros.
[[nodiscard]] inline uint64_t WaitBeginKind(int* kind) {
	if (!g_on.load(std::memory_order_relaxed)) return 0;
	if (t_submitter) return __rdtsc();
	if (*kind == 8) {
		*kind = KDiscoOtros;
		return __rdtsc();
	}
	return 0;
}
inline void WaitEnd(uint64_t t0, int kind, const void* ret) {
	if (t0 == 0 || kind < 0 || kind >= Kinds) return;
	const uint64_t now = __rdtsc(), d = now - t0;
	g_gw_sum[kind].fetch_add(d, std::memory_order_relaxed);
	PasoNote(kind, d, ret);
	if (kind >= 10) return; // (paso-largo: sus tipos nuevos solo van al paso; la linea de 5 s los suma arriba)
	g_gw_n.fetch_add(1, std::memory_order_relaxed);
	g_gw_last_end.store(now, std::memory_order_relaxed);
	MinStore(g_gw_first_begin, t0);
	if (d < 10000) return; // (~3 us: el trabajo de un cerrojo sin contienda)
	std::lock_guard lock(g_site_mutex);
	const auto a = reinterpret_cast<uintptr_t>(ret);
	Site*      free = nullptr;
	for (auto& site: g_sites) {
		if (site.ret == a && site.kind == kind) {
			site.ticks += d, ++site.n;
			return;
		}
		if (site.ret == 0 && free == nullptr) free = &site;
	}
	if (free != nullptr) *free = {a, kind, d, 1};
}
// AgcSuspendPoint del juego (entering antes de GuestGpu::Done, false despues).
// (paso-largo) Fin de un paso del juego (salida de sceAgcSuspendPoint): cierra sus cuentas; si fue largo, un registro.
inline void PasoFin(uint64_t now) {
	const uint64_t last  = g_paso_last_exit.exchange(now, std::memory_order_relaxed);
	const uint64_t enter = g_paso_enter.load(std::memory_order_relaxed);
	const double   tpus  = g_tpus.load(std::memory_order_relaxed);
	const bool     keep  = last != 0 && tpus > 0 && now > last &&
	                  static_cast<double>(now - last) / tpus > PasoUmbralMs() * 1000.0 && static_cast<double>(now - last) / tpus < 5e6;
	if (last != 0) g_paso_steps.fetch_add(1, std::memory_order_relaxed);
	PasoRec r;
	auto    ms = [tpus](uint64_t t) { return tpus > 0 ? static_cast<double>(t) / tpus / 1000.0 : 0.0; };
	for (int k = 0; k < Kinds; ++k) {
		auto& p = g_paso[k];
		// (barato: solo los tipos que se usaron en el paso)
		if (p.n.load(std::memory_order_relaxed) == 0) continue;
		r.sum[k] = ms(p.sum.exchange(0, std::memory_order_relaxed));
		r.n[k]   = p.n.exchange(0, std::memory_order_relaxed);
		r.max[k] = ms(p.max.exchange(0, std::memory_order_relaxed));
		r.ret[k] = p.max_ret.load(std::memory_order_relaxed);
		r.tid[k] = p.max_tid.load(std::memory_order_relaxed);
	}
	r.idle            = ms(g_paso_idle.exchange(0, std::memory_order_relaxed));
	r.idle_max        = ms(g_paso_idle_max.exchange(0, std::memory_order_relaxed));
	r.sub_n           = g_paso_sub_n.exchange(0, std::memory_order_relaxed);
	const uint64_t sf = g_paso_sub_first.exchange(0, std::memory_order_relaxed), sl = g_paso_sub_last.exchange(0, std::memory_order_relaxed);
	if (!keep) return;
	r.step      = ms(now - last);
	r.build     = enter > last ? ms(enter - last) : -1.0;
	r.sub_first = sf > last ? ms(sf - last) : -1.0;
	r.sub_last  = sl > last ? ms(sl - last) : -1.0;
	r.begin_tsc = last, r.end_tsc = now;
	g_paso_long.fetch_add(1, std::memory_order_relaxed);
	std::lock_guard lock(g_paso_mutex);
	if (g_paso_count < std::size(g_paso_ring)) g_paso_ring[g_paso_count++] = r;
	else g_paso_dropped.fetch_add(1, std::memory_order_relaxed);
}
// AgcSuspendPoint del juego (entering antes de GuestGpu::Done, false despues).
inline void Suspend(bool entering) {
	if (!g_on.load(std::memory_order_relaxed)) return;
	t_submitter = true;
	if (entering) {
		t_suspend_tsc = __rdtsc();
		g_paso_enter.store(t_suspend_tsc, std::memory_order_relaxed);
	} else {
		if (t_suspend_tsc != 0) WaitEnd(t_suspend_tsc, 9, nullptr), t_suspend_tsc = 0;
		PasoFin(__rdtsc());
	}
}
// (paso-largo) Una espera de un tipo nuevo en un hilo del juego que envia (nada en los demas ni con KYTY_CADENA apagado).
class Espera {
public:
	Espera(int kind, const void* ret) noexcept: m_t0(WaitBegin()), m_kind(kind), m_ret(ret) {}
	~Espera() {
		if (m_t0 != 0) WaitEnd(m_t0, m_kind, m_ret);
	}
	Espera(const Espera&)            = delete;
	Espera& operator=(const Espera&) = delete;

private:
	uint64_t    m_t0;
	int         m_kind;
	const void* m_ret;
};
// El manejador de fallos de pagina en un hilo del juego que envia: su tiempo, y la instruccion que fallo (una espera a la GPU
// dentro del fallo lleva ese sitio).
inline thread_local uintptr_t t_falta_rip = 0;
class FaltaScope {
public:
	explicit FaltaScope(uint64_t rip) noexcept: m_t0(WaitBegin()), m_rip(rip) {
		if (m_t0 != 0) m_prev = t_falta_rip, t_falta_rip = static_cast<uintptr_t>(rip);
	}
	~FaltaScope() {
		if (m_t0 == 0) return;
		t_falta_rip = m_prev;
		WaitEnd(m_t0, KFalta, reinterpret_cast<const void*>(static_cast<uintptr_t>(m_rip)));
	}
	FaltaScope(const FaltaScope&)            = delete;
	FaltaScope& operator=(const FaltaScope&) = delete;

private:
	uint64_t  m_t0;
	uint64_t  m_rip;
	uintptr_t m_prev = 0;
};

inline const char* const g_kind_name[Kinds] = {"sema", "cond", "mutex", "flag", "equeue", "sleep", "join", "rwlock", "disco",
                                               "suspend(GuestGpu::Done)", "gpu", "falta", "bits 0xa1f290", "ticket 0xbed690",
                                               "espera-jobs 0x83b6fd", "ocio", "flip", "disco OTROS hilos", "sync hilo render"};

// (paso-largo) El hilo de render escribe los registros de pasos largos (como mucho 25 por 5 s).
inline void PasoPrint() {
	PasoRec recs[std::size(g_paso_ring)];
	uint32_t n = 0;
	{
		std::lock_guard lock(g_paso_mutex);
		n = g_paso_count;
		std::copy(g_paso_ring, g_paso_ring + n, recs);
		g_paso_count = 0;
	}
	static uint32_t printed = 0;
	static uint64_t window  = 0;
	const double    tpus    = g_tpus.load(std::memory_order_relaxed);
	const uint64_t  w       = tpus > 0 ? static_cast<uint64_t>(static_cast<double>(__rdtsc()) / tpus / 5e6) : 0;
	if (w != window) window = w, printed = 0;
	auto site = [](uintptr_t a, char* out, size_t size) {
		if (a >= 0x900000000ull && a < 0x904000000ull) std::snprintf(out, size, " en eboot+0x%llx", static_cast<unsigned long long>(a - 0x900000000ull));
		else if (a != 0) std::snprintf(out, size, " en 0x%llx", static_cast<unsigned long long>(a));
		else out[0] = 0;
	};
	for (uint32_t i = 0; i < n; ++i) {
		if (printed >= 25) {
			g_paso_dropped.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		++printed;
		const PasoRec& r = recs[i];
		std::printf("[paso-largo] paso del juego %.1f ms (umbral %.0f; construir %.1f, el resto en sceAgcSuspendPoint) | render ocioso %.1f ms "
		            "(la espera mas larga %.1f) | envios %llu, primero +%.1f ultimo +%.1f ms | esperas de los hilos que envian (ms total/veces, "
		            "la mayor):",
		            r.step, PasoUmbralMs(), r.build, r.idle, r.idle_max, static_cast<unsigned long long>(r.sub_n), r.sub_first, r.sub_last);
		int    top    = -1;
		for (int k = 0; k < Kinds; ++k) {
			if (r.n[k] == 0 || (r.sum[k] < 0.3 && r.max[k] < 0.3)) continue;
			char s[48];
			site(r.ret[k], s, sizeof(s));
			std::printf(" %s %.1f/%llu (max %.2f%s hilo %u);", g_kind_name[k], r.sum[k], static_cast<unsigned long long>(r.n[k]), r.max[k], s,
			            r.tid[k]);
			if (k != KOcio && k != 9 && (top < 0 || r.max[k] > r.max[top])) top = k;
		}
		if (top >= 0) std::printf(" | LA MAYOR ESPERA: %s %.1f ms", g_kind_name[top], r.max[top]);
		MemSample a, b;
		if (MemAt(r.begin_tsc, &a) && MemAt(r.end_tsc, &b) && b.tsc > a.tsc)
			std::printf(" | memoria en el paso: lecturas de pagina del disco (todo el sistema) %llu en %llu E/S, fallos del proceso %llu, "
			            "residente %llu -> %llu MiB",
			            static_cast<unsigned long long>(b.page_reads - a.page_reads), static_cast<unsigned long long>(b.page_read_ios - a.page_read_ios),
			            static_cast<unsigned long long>(b.faults - a.faults), static_cast<unsigned long long>(a.ws_mb),
			            static_cast<unsigned long long>(b.ws_mb));
		std::printf("\n");
	}
	if (n != 0) std::fflush(stdout);
}

struct Avg {
	double sum = 0;
	uint64_t n = 0;
	void   Add(double v) { sum += v, ++n; }
	[[nodiscard]] double Get() const { return n ? sum / static_cast<double>(n) : -1.0; }
};

// Cada flip, hilo de render.
inline void OnFlip() {
	if (!g_on.load(std::memory_order_relaxed)) return;
	static double  tpus = 0; // ticks por us
	static auto    c0   = std::chrono::steady_clock::now();
	static uint64_t r0  = __rdtsc();
	static Avg     frame, sub_n, sub_first, sub_last, guest_done, idle_sum, idle_n, idle_max, idle_max_begin, idle_max_end, tick_n,
	    tick_last, flip_done, wait_sum[WaitSlots], wait_end[WaitSlots];
	static uint64_t report_tsc = 0;
	const uint64_t  now        = __rdtsc();
	const uint64_t  f0         = g_frame_tsc.exchange(now, std::memory_order_relaxed);
	if (tpus == 0) {
		const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - c0).count();
		if (us > 200000) {
			tpus = static_cast<double>(now - r0) / us;
			g_tpus.store(tpus, std::memory_order_relaxed); // (paso-largo)
			(void)MemSamplerStart();
			std::printf("[paso-largo] ON con KYTY_CADENA=1: una linea por paso del juego de mas de %.0f ms (KYTY_PASO_LARGO_MS) con lo que "
			            "esperaron sus hilos, el ocio del render, los envios y las lecturas de pagina del disco en ese tramo\n",
			            PasoUmbralMs());
			std::fflush(stdout);
		}
	}
	PasoPrint(); // (paso-largo)
	auto rel = [&](uint64_t t) { return t != 0 && f0 != 0 && t >= f0 ? static_cast<double>(t - f0) / tpus : -1.0; };
	auto add = [](Avg& avg, double v) {
		if (v >= 0) avg.Add(v);
	};
	const uint64_t sn = g_sub_n.exchange(0), sf = g_sub_first.exchange(0), sl = g_sub_last.exchange(0), gd = g_guest_done.exchange(0),
	               tn = g_tick_n.exchange(0), tl = g_tick_last.exchange(0), fd = g_flip_done.exchange(0), is = g_idle_sum.exchange(0),
	               in = g_idle_n.exchange(0), im = g_idle_max.exchange(0), imb = g_idle_max_begin.exchange(0);
	static Avg gw_kind[Kinds], gw_end, gw_begin;
	for (int k = 0; k < Kinds; ++k) gw_kind[k].Add(static_cast<double>(g_gw_sum[k].exchange(0, std::memory_order_relaxed)));
	const uint64_t gwe = g_gw_last_end.exchange(0), gwb = g_gw_first_begin.exchange(0);
	uint64_t ws[WaitSlots], we[WaitSlots];
	for (int i = 0; i < WaitSlots; ++i) ws[i] = g_wait[i].sum.exchange(0), we[i] = g_wait[i].last_end.exchange(0);
	if (tpus == 0 || f0 == 0) {
		for (auto& a: gw_kind) a = Avg {};
		return;
	}
	if (gwe != 0) gw_end.Add(rel(gwe) >= 0 ? rel(gwe) : 0);
	if (gwb != 0) gw_begin.Add(rel(gwb) >= 0 ? rel(gwb) : 0);
	const double fr = static_cast<double>(now - f0) / tpus;
	if (fr > 100000) return; // (cargas, pausas)
	frame.Add(fr);
	sub_n.Add(static_cast<double>(sn));
	add(sub_first, rel(sf));
	add(sub_last, rel(sl));
	add(guest_done, rel(gd));
	tick_n.Add(static_cast<double>(tn));
	add(tick_last, rel(tl));
	add(flip_done, rel(fd));
	idle_sum.Add(static_cast<double>(is) / tpus);
	idle_n.Add(static_cast<double>(in));
	idle_max.Add(static_cast<double>(im) / tpus);
	add(idle_max_begin, rel(imb));
	if (imb != 0) add(idle_max_end, rel(imb + im));
	for (int i = 0; i < WaitSlots; ++i) {
		wait_sum[i].Add(static_cast<double>(ws[i]) / tpus);
		add(wait_end[i], rel(we[i]));
	}
	if (report_tsc == 0) report_tsc = now;
	if (static_cast<double>(now - report_tsc) / tpus < 5e6) return;
	report_tsc = now;
	std::printf("[cadena] %llu fot, us desde el flip anterior (fotograma %.0f): envios del juego %.1f/fot primero %.0f ultimo %.0f, "
	            "GuestDone %.0f | render espera trabajo %.0f us en %.1f esperas, la mas larga %.0f (de %.0f a %.0f) | GPU termina "
	            "%.1f trabajos/fot, el ultimo %.0f, FlipComplete %.0f | esperas de eventos por hilo (us/fot, fin de la ultima):",
	            static_cast<unsigned long long>(frame.n), frame.Get(), sub_n.Get(), sub_first.Get(), sub_last.Get(), guest_done.Get(),
	            idle_sum.Get(), idle_n.Get(), idle_max.Get(), idle_max_begin.Get(), idle_max_end.Get(), tick_n.Get(), tick_last.Get(),
	            flip_done.Get());
	const char* const* kind_name = g_kind_name;
	std::printf(" | hilo del juego que envia, esperas us/fot:");
	for (int k = 0; k < Kinds; ++k)
		if (gw_kind[k].Get() / tpus > 20) std::printf(" %s %.0f", kind_name[k], gw_kind[k].Get() / tpus);
	std::printf(" (primera empieza %.0f, ultima acaba %.0f) sitios:", gw_begin.Get(), gw_end.Get());
	{
		std::lock_guard lock(g_site_mutex);
		Site sorted[32];
		std::copy(std::begin(g_sites), std::end(g_sites), sorted);
		std::sort(std::begin(sorted), std::end(sorted), [](const Site& a, const Site& b) { return a.ticks > b.ticks; });
		for (int i = 0; i < 6 && sorted[i].ret + sorted[i].ticks != 0; ++i) {
			const uintptr_t a = sorted[i].ret;
			if (a >= 0x900000000ull && a < 0x904000000ull)
				std::printf(" eboot+0x%llx", static_cast<unsigned long long>(a - 0x900000000ull));
			else
				std::printf(" 0x%llx", static_cast<unsigned long long>(a));
			std::printf("(%s) %.0f us/fot x%.1f;", kind_name[sorted[i].kind], static_cast<double>(sorted[i].ticks) / tpus / frame.n,
			            static_cast<double>(sorted[i].n) / frame.n);
		}
		for (auto& site: g_sites) site = Site {};
	}
	for (int i = 0; i < WaitSlots; ++i)
		if (const uint32_t tid = g_wait[i].tid.load(std::memory_order_relaxed); tid != 0 && wait_sum[i].Get() > 50)
			std::printf(" hilo %u %.0f fin %.0f;", tid, wait_sum[i].Get(), wait_end[i].Get());
	std::printf(" | (paso-largo) pasos del juego %llu, de mas de %.0f ms %llu, registros sin escribir %llu",
	            static_cast<unsigned long long>(g_paso_steps.exchange(0)), PasoUmbralMs(), static_cast<unsigned long long>(g_paso_long.exchange(0)),
	            static_cast<unsigned long long>(g_paso_dropped.exchange(0)));
	std::printf("\n");
	std::fflush(stdout);
	for (Avg* a: {&frame, &sub_n, &sub_first, &sub_last, &guest_done, &idle_sum, &idle_n, &idle_max, &idle_max_begin, &idle_max_end,
	              &tick_n, &tick_last, &flip_done})
		*a = Avg {};
	for (int i = 0; i < WaitSlots; ++i) wait_sum[i] = Avg {}, wait_end[i] = Avg {};
	for (auto& a: gw_kind) a = Avg {};
	gw_end = gw_begin = Avg {};
}

} // namespace Cadena
