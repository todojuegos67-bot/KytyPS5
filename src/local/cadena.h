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
constexpr int                Kinds         = 10; // 0 sema 1 cond 2 mutex 3 flag 4 equeue 5 sleep 6 join 7 rwlock 8 disco 9 suspend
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
inline void WaitEnd(uint64_t t0, int kind, const void* ret) {
	if (t0 == 0 || kind < 0 || kind >= Kinds) return;
	const uint64_t now = __rdtsc(), d = now - t0;
	g_gw_sum[kind].fetch_add(d, std::memory_order_relaxed);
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
inline void Suspend(bool entering) {
	if (!g_on.load(std::memory_order_relaxed)) return;
	t_submitter = true;
	if (entering) t_suspend_tsc = __rdtsc();
	else if (t_suspend_tsc != 0) WaitEnd(t_suspend_tsc, 9, nullptr), t_suspend_tsc = 0;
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
		if (us > 200000) tpus = static_cast<double>(now - r0) / us;
	}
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
	static const char* const kind_name[Kinds] = {"sema", "cond", "mutex", "flag", "equeue", "sleep", "join", "rwlock", "disco", "suspend(GuestGpu::Done)"};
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
