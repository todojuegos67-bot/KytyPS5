#pragma once
// (ocio1, 12-02) Job workers del juego ociosos: menos despertares sin retrasar el trabajo.
//
// Comportamiento original (Ghidra 01.007.000): cada job worker (bucle FUN_0083b520, entrada FUN_00833010) espera trabajo en
// JobSystemScheduler::WaitForJobs (FUN_0083b640: mira los contadores por worker de cada cola, +0x91e0 + idx*4 cada 0x9220,
// y su ranura directa +0xe90; si no hay, lee el TSC y vuelve; tras 2 s solo llama a CheckForDeadlock FUN_0083c5e0, nunca
// se bloquea) y luego intenta coger uno (FUN_0083b880: 2 x 256 ranuras con CAS 1->2). El emulador ya duerme 50 us en cada
// vuelta vacia de las dos esperas (KYTY_SPIN_BACKOFF_US en el TSC de eboot+0x83b707; el 'poll' fallido en eboot+0x83b59b).
// Coste medido: blackbox del 5600X (20261130-024829-530, STALL #1, muestras S2 con 1 s de CPU entre medias): 10 workers
// parados en esa espera (pila eboot+0x833046 -> cueva +0x3b = vuelta de WaitForWork) gastan 0,11-0,27 s de CPU por
// segundo cada uno (~1,6 hilos de 12 en total) solo en despertar cada ~60 us.
//
// KYTY_OCIO (ENCENDIDO por defecto desde modesto2, 12-02; =0 lo apaga; "KYTY_OCIO_AB=1" en una ventana de KYTY_CONVAR_AB
// lo deja solo en esas ventanas). Medido (MODESTO-AB, log 20261202-201214-108, 8 hilos): con ESPERA_LOTE, RESERVA_BARATA
// y el nucleo del render a 8 hilos, render -3.46 ms/fot, fotograma medio -3.31, p99 -1.68 y 0 fotogramas > 33 ms. Un worker que lleva
// >= KYTY_OCIO_VUELTAS vueltas vacias seguidas (16, ~1 ms) duerme KYTY_OCIO_US (300 us) en vez de 50 us, SOLO si hay al
// menos KYTY_OCIO_VIGIAS (2) otros workers vigilando a 50 us ahora mismo (vigilaron hace < 200 us). Cuando un worker coge
// un trabajo (el 'poll' devuelve verdadero) despierta al momento a todos los dormidos largos (un evento por worker), asi
// una oleada de trabajos los encuentra igual que antes: los vigias la ven en <= ~60 us, como hoy, y el resto llega tras
// un SetEvent (~10-30 us). Sin vigias suficientes, nada cambia (50 us). Apagado: el 'poll' con exito hace una carga y una
// comparacion (dormidos largos = 0) y las esperas una carga del interruptor; nada mas.
// Linea "[ocio]" cada 5 s si se pide (KYTY_OCIO=1 o KYTY_OCIO_AB=1 a mano, o KYTY_OCIO_AB en KYTY_CONVAR_AB): despertares por segundo de los
// workers con el interruptor a 0 y a 1, dormidos largos, despertados por trabajo y por tiempo.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace OcioTrabajadores {

constexpr int Slots = 64;

struct alignas(64) Slot {
	std::atomic<uint64_t> vigia_tsc {0}; // ultima vuelta vacia a 50 us (0: no vigila)
	std::atomic<uint32_t> largo {0};     // 1: dormido largo, despertable
	uint64_t              ultima = 0;    // TSC de su ultima vuelta vacia (solo el propio worker)
	uint32_t              racha  = 0;    // vueltas vacias seguidas
	void*                 evento = nullptr;
	void*                 reloj  = nullptr;
	// contadores (solo el propio worker escribe; la linea los suma)
	std::atomic<uint64_t> vueltas[2] {}; // por estado del interruptor
	std::atomic<uint64_t> largas {0}, por_trabajo {0};
};

inline Slot                  g_slots[Slots];
inline std::atomic<int>      g_n {0};
inline std::atomic<uint32_t> g_largos {0}; // dormidos largos ahora (el 'poll' con exito la mira)
inline std::atomic<uint64_t> g_despertares {0};

inline uint64_t Tsc() {
	uint32_t lo = 0, hi = 0;
	__asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
	return (static_cast<uint64_t>(hi) << 32) | lo;
}

inline int EnvInt(const char* name, int fallback, int lo, int hi) {
	const char* v = std::getenv(name);
	if (v == nullptr || v[0] == '\0') return fallback;
	const int n = std::atoi(v);
	return n < lo ? lo : n > hi ? hi : n;
}

struct Config {
	bool     siempre = false, pedido = false, linea = false;
	int      vueltas = 16, vigias = 2, us = 300;
	uint64_t tps = 0; // ticks del TSC por us
};

inline const Config& Cfg() {
	static const Config c = [] {
		Config r;
		const char* o = std::getenv("KYTY_OCIO");
		const char* a = std::getenv("KYTY_OCIO_AB");
		const char* b = std::getenv("KYTY_CONVAR_AB");
		const bool  ventanas = b != nullptr && std::strstr(b, "KYTY_OCIO_AB") != nullptr;
		const bool  apagado  = (o != nullptr && o[0] == '0') || (a != nullptr && a[0] == '0');
		r.siempre     = !apagado && !ventanas; // (modesto2) encendido por defecto
		r.pedido      = r.siempre || (!apagado && ventanas);
		r.linea       = ventanas || (o != nullptr && o[0] == '1') || (a != nullptr && a[0] == '1');
		r.vueltas     = EnvInt("KYTY_OCIO_VUELTAS", 16, 2, 100000);
		r.vigias      = EnvInt("KYTY_OCIO_VIGIAS", 2, 1, Slots - 1);
		r.us          = EnvInt("KYTY_OCIO_US", 300, 60, 2000);
		if (!r.pedido) {
			std::printf("[ocio] KYTY_OCIO=0: apagado (los workers ociosos duermen 50 us, como antes)\n");
			std::fflush(stdout);
			return r;
		}
#ifdef _WIN32
		LARGE_INTEGER f {}, q0 {}, q1 {};
		QueryPerformanceFrequency(&f);
		QueryPerformanceCounter(&q0);
		const uint64_t t0 = Tsc();
		do QueryPerformanceCounter(&q1);
		while (q1.QuadPart - q0.QuadPart < f.QuadPart / 50); // 20 ms, una vez (al instalar, antes de los workers)
		const uint64_t t1 = Tsc();
		const double   us = static_cast<double>(q1.QuadPart - q0.QuadPart) * 1e6 / static_cast<double>(f.QuadPart);
		r.tps             = us > 0 ? static_cast<uint64_t>(static_cast<double>(t1 - t0) / us) : 0;
#endif
		std::printf("[ocio] KYTY_OCIO %s: tras %d vueltas vacias un worker duerme %d us (no 50) si %d o mas vigilan; "
			            "coger trabajo los despierta; TSC %llu ticks/us\n",
			            r.siempre ? "=1 (por defecto)" : "solo en las ventanas KYTY_OCIO_AB=1 de KYTY_CONVAR_AB", r.vueltas, r.us, r.vigias,
			            static_cast<unsigned long long>(r.tps));
		std::fflush(stdout);
		return r;
	}();
	return c;
}

inline bool On() {
	const auto& c = Cfg();
	if (c.siempre) return true;
	if (!c.pedido) return false;
	thread_local std::atomic<int>* cache = nullptr;
	return AbInterruptores::Cached(cache, "KYTY_OCIO_AB") != 0;
}

inline Slot* Mine() {
	thread_local int idx = -2;
	if (idx == -2) {
		idx = g_n.fetch_add(1, std::memory_order_relaxed);
		if (idx >= Slots) idx = -1;
#ifdef _WIN32
		if (idx >= 0) {
			auto& s  = g_slots[idx];
			s.evento = CreateEventW(nullptr, FALSE, FALSE, nullptr);
			s.reloj  = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
			if (s.evento == nullptr || s.reloj == nullptr) idx = -1; // sin ellos, como antes
		}
#endif
	}
	return idx >= 0 ? &g_slots[idx] : nullptr;
}

inline void Linea(uint64_t ahora) {
	static std::atomic<uint64_t> proxima {0};
	static uint64_t              prev[6] {};
	const auto&                  c = Cfg();
	if (c.tps == 0 || !c.linea) return;
	uint64_t p = proxima.load(std::memory_order_relaxed);
	if (p == 0) {
		proxima.compare_exchange_strong(p, ahora + c.tps * 5000000);
		return;
	}
	if (ahora < p || !proxima.compare_exchange_strong(p, ahora + c.tps * 5000000)) return;
	uint64_t     t[6] {};
	const int    n = g_n.load(std::memory_order_relaxed) < Slots ? g_n.load(std::memory_order_relaxed) : Slots;
	for (int i = 0; i < n; i++) {
		t[0] += g_slots[i].vueltas[0].load(std::memory_order_relaxed);
		t[1] += g_slots[i].vueltas[1].load(std::memory_order_relaxed);
		t[2] += g_slots[i].largas.load(std::memory_order_relaxed);
		t[3] += g_slots[i].por_trabajo.load(std::memory_order_relaxed);
	}
	t[4] = g_despertares.load(std::memory_order_relaxed);
	double d[6];
	for (int i = 0; i < 6; i++) d[i] = static_cast<double>(t[i] - prev[i]) / 5.0, prev[i] = t[i];
	std::printf("[ocio] 5 s: %d workers; vueltas vacias/s con KYTY_OCIO_AB=0 %.0f, =1 %.0f (de ellas largas %.0f, "
	            "despertadas por trabajo %.0f); SetEvent/s %.0f\n",
	            n, d[0], d[1], d[2], d[3], d[4]);
	std::fflush(stdout);
}

// Una vuelta vacia de un worker (las dos esperas): duerme base_us como siempre, o largo (ver arriba).
template <class SleepFn>
inline void Vuelta(uint32_t base_us, SleepFn&& dormir) {
	const auto& c = Cfg();
	if (!c.pedido) return dormir(base_us);
	Slot*          s     = Mine();
	const bool     on    = On();
	const uint64_t ahora = Tsc();
	Linea(ahora);
	if (s == nullptr || c.tps == 0 || base_us == 0) return dormir(base_us);
	s->vueltas[on ? 1 : 0].store(s->vueltas[on ? 1 : 0].load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
	// Una vuelta a mas de 300 us de la anterior: entre medias trabajo (o el SO lo quito): racha nueva.
	s->racha  = ahora - s->ultima > 300 * c.tps ? 1u : s->racha + 1;
	s->ultima = ahora;
	if (!on || s->racha < static_cast<uint32_t>(c.vueltas)) {
		s->vigia_tsc.store(ahora, std::memory_order_relaxed);
		dormir(base_us);
		s->ultima = Tsc();
		return;
	}
#ifdef _WIN32
	// Dejar de vigilar ANTES de contar a los demas (dos que lo deciden a la vez se ven el uno al otro a 0).
	s->vigia_tsc.store(0, std::memory_order_seq_cst);
	const uint64_t fresco = 200 * c.tps;
	const int      n      = g_n.load(std::memory_order_relaxed) < Slots ? g_n.load(std::memory_order_relaxed) : Slots;
	int            vigias = 0;
	for (int i = 0; i < n && vigias < c.vigias; i++) {
		if (&g_slots[i] == s) continue;
		const uint64_t v = g_slots[i].vigia_tsc.load(std::memory_order_seq_cst);
		if (v != 0 && ahora - v < fresco && v <= ahora + fresco) vigias++;
	}
	if (vigias < c.vigias) {
		s->vigia_tsc.store(ahora, std::memory_order_relaxed);
		dormir(base_us);
		s->ultima = Tsc();
		return;
	}
	s->largas.store(s->largas.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
	s->largo.store(1, std::memory_order_seq_cst);
	g_largos.fetch_add(1, std::memory_order_seq_cst);
	LARGE_INTEGER due {};
	due.QuadPart = -static_cast<LONGLONG>(c.us) * 10;
	HANDLE h[2] {static_cast<HANDLE>(s->evento), static_cast<HANDLE>(s->reloj)};
	if (SetWaitableTimerEx(h[1], &due, 0, nullptr, nullptr, nullptr, 0) != 0) {
		const DWORD r = WaitForMultipleObjects(2, h, FALSE, 5); // (5 ms: tope de seguridad)
		if (r == WAIT_OBJECT_0) s->por_trabajo.store(s->por_trabajo.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
	} else {
		dormir(base_us);
	}
	// Si el que coge trabajo ya lo puso a 0, su SetEvent queda pendiente: la proxima espera larga vuelve al instante (inocuo).
	if (s->largo.exchange(0, std::memory_order_seq_cst) != 0) g_largos.fetch_sub(1, std::memory_order_seq_cst);
	s->ultima = Tsc();
#else
	dormir(base_us);
#endif
}

// El 'poll' cogio un trabajo y hay dormidos largos (la cueva solo llama si g_largos != 0): despertarlos a todos.
inline void TrabajoCogido() {
#ifdef _WIN32
	const int n = g_n.load(std::memory_order_relaxed) < Slots ? g_n.load(std::memory_order_relaxed) : Slots;
	for (int i = 0; i < n; i++) {
		auto& s = g_slots[i];
		if (s.largo.load(std::memory_order_relaxed) == 0) continue;
		uint32_t uno = 1;
		if (s.largo.compare_exchange_strong(uno, 0, std::memory_order_seq_cst)) {
			g_largos.fetch_sub(1, std::memory_order_seq_cst);
			SetEvent(static_cast<HANDLE>(s.evento));
			g_despertares.fetch_add(1, std::memory_order_relaxed);
		}
	}
#endif
}

} // namespace OcioTrabajadores
