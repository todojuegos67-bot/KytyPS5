#pragma once
// (lecturas-gpu, 12-20) KYTY_LECTURAS_GPU: lo que esperan los hilos del juego cuando LEEN memoria que escribio la GPU.
//
// Por que (log 20261220-213620-557, 12 hilos simulados, puente del dragon de Boletaria quieto): en las ventanas en que pasa
// el dragon el juego cae a 54-58 fps. perfil-juego "fotograma-reloj-despues-del-envio" (570 s): el hilo del fotograma pasa
// el 12,6 % de su reloj en GpuResourceManager::HandleFault y el 11,3 % en BufferCache::ReadMemory (en los primeros 190 s,
// antes del puente, era el 4,5 %): ~120 ms/s de reloj, ~2 ms por fotograma de media en la era del puente. Las pilas:
// eboot+0xad8c20 (FUN_00ad8bc0, Ghidra: recorre un bitset de visibilidad por vista, u64 a u64, y por cada bit emite el
// draw indirecto u*0x14 del lote) <- 0xa1f290 <- 0xab630f, y eboot+0xadac62 <- 0xab6e1e. El bitset lo escribe la GPU
// (sistema de visibilidad "CP11 Visibility System"); la lectura de la CPU cae en una pagina que la cache tiene como escrita
// por la GPU y espera: la orden al hilo GPU (SendCommandSync, ~4,6 %), el tick de la GPU de la copia (MasterSemaphore::Wait,
// ~3,2 %) y la cola de lecturas (ReadbackQueue::Wait, ~1,5 %).
//
// Esta linea dice, cada 5 s, cuanto espera el juego por esas lecturas, en que parte y en que sitio del eboot, y como se
// sirvieron (copia anticipada, instantanea de resultados, lectura asincrona o sincrona), para decidir el arreglo con datos.
// No cambia nada de lo que se lee ni de cuando: solo mide.
//   KYTY_LECTURAS_GPU=1 la enciende; =0 la apaga; sin poner: encendida con KYTY_PERFIL_JUEGO=1 (MEDIR.cmd), si no apagada.
// Apagada: ni relojes ni contadores nuevos (una carga de un bool estatico en el fallo de lectura).
#include "live-counters.h"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <x86intrin.h>

namespace LecturasGpu {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_LECTURAS_GPU");
		bool        r = false;
		if (v != nullptr && v[0] != '\0') {
			r = v[0] != '0';
		} else {
			const char* p = std::getenv("KYTY_PERFIL_JUEGO");
			r             = p != nullptr && p[0] == '1';
		}
		std::printf("[lecturas-gpu] KYTY_LECTURAS_GPU=%s: %s\n", v != nullptr ? v : "(sin poner: la de KYTY_PERFIL_JUEGO)",
		            r ? "encendida (linea cada 5 s: esperas del juego al leer memoria escrita por la GPU)" : "apagada");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

// Como se sirvio una lectura (ReadMemory de un hilo del juego).
enum Como : uint32_t {
	SinServir = 0, // (no llego a ReadMemory: otra cosa la resolvio en HandleFault)
	AutoServida,   // KYTY_SELF_SERVE: en el propio hilo, de una copia ya hecha
	CopiaAnticipada, // copy feedback: de una copia ya hecha, en el hilo GPU
	InstantaneaYa,   // KYTY_RESULT_SNAPSHOTS: de la instantanea, con su tick ya hecho
	InstantaneaEspera, // ... esperando el tick de la instantanea
	LecturaAsincrona,  // BeginGuestReadback: una copia nueva y esperar su tick
	LecturaSincrona,   // ReadMemoryOnGpu: el hilo GPU espera a la GPU y descarga
	NadaQueCopiar,     // (las paginas ya no eran de la GPU)
	Comos
};
inline constexpr const char* ComoNombre[Comos] = {"otra",       "autoservida", "copia-anticipada", "instantanea-ya",
                                                  "instantanea-espera", "asincrona", "sincrona", "nada"};

// Lo que el hilo del juego anota de su lectura en curso (ReadMemory lo rellena; el fallo lo recoge).
struct Fase {
	uint32_t como       = SinServir;
	uint64_t orden1_ns  = 0; // la primera orden al hilo GPU (cola + ejecucion + despertar)
	uint64_t copia_ns   = 0; // CopyGuestReadback: esperar el tick de la copia y copiar
	uint64_t orden2_ns  = 0; // la segunda orden (terminar la lectura)
};
inline thread_local Fase t_fase;

[[nodiscard]] inline uint64_t AhoraNs() noexcept {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

constexpr uint64_t EbootBegin = 0x900000000ull, EbootEnd = 0x904000000ull; // (01.007.000, como perfil-juego)
constexpr size_t   Sitios     = 64;

struct Sitio {
	std::atomic<uint64_t> rip {0};
	std::atomic<uint64_t> n {0};
	std::atomic<uint64_t> ns {0};
};
inline std::array<Sitio, Sitios> g_sitios;

struct Totales {
	std::atomic<uint64_t> fallos {0}, ns {0}, max_ns {0}, sin_sitio {0};
	std::atomic<uint64_t> orden1_ns {0}, copia_ns {0}, orden2_ns {0};
	std::array<std::atomic<uint64_t>, Comos> como_n {}, como_ns {};
	std::atomic<uint64_t> escrituras_grandes {0}, escritura_grande_max {0};
	std::atomic<uint64_t> envios_adelantados {0}; // KYTY_SNAP_ENVIO
	std::atomic<uint64_t> grandes_paginas {0};    // KYTY_SNAP_GRANDES
};
inline Totales g_t;

inline void Max(std::atomic<uint64_t>& a, uint64_t v) noexcept {
	uint64_t m = a.load(std::memory_order_relaxed);
	while (v > m && !a.compare_exchange_weak(m, v, std::memory_order_relaxed)) {}
}

// Al empezar un fallo de lectura de un hilo del juego.
inline void Empieza() noexcept {
	t_fase = {};
}

// Al acabar: su reloj entero (ns) y la direccion de la instruccion que fallo.
inline void Acaba(uint64_t rip, uint64_t ns) noexcept {
	g_t.fallos.fetch_add(1, std::memory_order_relaxed);
	g_t.ns.fetch_add(ns, std::memory_order_relaxed);
	Max(g_t.max_ns, ns);
	const auto& f = t_fase;
	g_t.orden1_ns.fetch_add(f.orden1_ns, std::memory_order_relaxed);
	g_t.copia_ns.fetch_add(f.copia_ns, std::memory_order_relaxed);
	g_t.orden2_ns.fetch_add(f.orden2_ns, std::memory_order_relaxed);
	const uint32_t c = f.como < Comos ? f.como : 0u;
	g_t.como_n[c].fetch_add(1, std::memory_order_relaxed);
	g_t.como_ns[c].fetch_add(ns, std::memory_order_relaxed);
	// El sitio: tabla abierta de 64, la primera vez se queda con su casilla.
	size_t h = static_cast<size_t>((rip ^ (rip >> 17u)) * 0x9E3779B97F4A7C15ull >> 58u);
	for (size_t i = 0; i < Sitios; ++i, h = (h + 1) % Sitios) {
		auto&    s   = g_sitios[h];
		uint64_t key = s.rip.load(std::memory_order_relaxed);
		if (key == 0 && s.rip.compare_exchange_strong(key, rip, std::memory_order_relaxed)) key = rip;
		if (key == rip) {
			s.n.fetch_add(1, std::memory_order_relaxed);
			s.ns.fetch_add(ns, std::memory_order_relaxed);
			return;
		}
	}
	g_t.sin_sitio.fetch_add(1, std::memory_order_relaxed);
}

// KYTY_RESULT_SNAPSHOTS no apunta escrituras de la GPU de mas de 64 KiB en bloques que el juego lee: cuantas y la mayor.
inline void EscrituraGrande(uint64_t bytes) noexcept {
	g_t.escrituras_grandes.fetch_add(1, std::memory_order_relaxed);
	Max(g_t.escritura_grande_max, bytes);
}

// KYTY_SNAP_ENVIO: un buffer enviado en cuanto tuvo copias de resultados que el juego lee (se cuenta aunque la linea este
// apagada: un incremento en el hilo GPU, pocas veces por fotograma).
inline void EnvioAdelantado() noexcept {
	g_t.envios_adelantados.fetch_add(1, std::memory_order_relaxed);
}

// KYTY_SNAP_GRANDES: paginas apuntadas de escrituras grandes (en el hilo GPU, pocas veces por fotograma).
inline void GrandeApuntada(uint64_t pages) noexcept {
	g_t.grandes_paginas.fetch_add(pages, std::memory_order_relaxed);
}

// Hilo de render, en cada flip (`flips`: los de la sesion): la linea cada 5 s.
inline void Informe(uint64_t flips) noexcept {
	if (!On()) return;
	using Clock = std::chrono::steady_clock;
	static Clock::time_point antes {};
	static uint64_t          flips_antes = 0;
	static std::array<uint64_t, LiveCounters::Count> base {};
	static uint64_t                                  tsc_antes = 0;
	// Contadores del emulador que explican el camino (por fotograma en la linea).
	static constexpr std::array<LiveCounters::Id, 18> ids {
	    LiveCounters::ReadFault,       LiveCounters::AsyncReadbacks,   LiveCounters::SyncReadsGuest,
	    LiveCounters::ReadbackEvictions, LiveCounters::RbRejectSize,   LiveCounters::RbRejectBacking,
	    LiveCounters::RbRejectImage,   LiveCounters::RbRejectCapacity, LiveCounters::ReadbackRegions,
	    LiveCounters::SnapMarks,       LiveCounters::SnapNotes,        LiveCounters::SnapPages,
	    LiveCounters::SnapNoSlot,      LiveCounters::SnapCloseDropped, LiveCounters::SnapServedNow,
	    LiveCounters::SnapServedWait,  LiveCounters::SnapDeclined,     LiveCounters::SelfServed};
	static constexpr std::array<LiveCounters::Id, 3> kt {LiveCounters::GuestSyncQueueKt, LiveCounters::GuestSyncRunKt,
	                                                     LiveCounters::GuestSyncWakeKt};
	const auto ahora = Clock::now();
	if (antes == Clock::time_point {}) {
		antes       = ahora;
		flips_antes = flips;
		tsc_antes   = __rdtsc();
		for (const auto id: ids) base[id] = LiveCounters::Value(id);
		for (const auto id: kt) base[id] = LiveCounters::Value(id);
		return;
	}
	const double seg = std::chrono::duration<double>(ahora - antes).count();
	if (seg < 5.0) return;
	const double fot = flips > flips_antes ? static_cast<double>(flips - flips_antes) : 1.0;
	const uint64_t tsc = __rdtsc();
	const double   tsc_hz = static_cast<double>(tsc - tsc_antes) / seg; // (ticks del TSC por segundo en la ventana)
	tsc_antes        = tsc;
	antes            = ahora;
	flips_antes      = flips;
	const auto ms    = [&](std::atomic<uint64_t>& a) { return static_cast<double>(a.exchange(0, std::memory_order_relaxed)) / 1e6; };
	const uint64_t n = g_t.fallos.exchange(0, std::memory_order_relaxed);
	const double total = ms(g_t.ns), mx = ms(g_t.max_ns), o1 = ms(g_t.orden1_ns), cp = ms(g_t.copia_ns), o2 = ms(g_t.orden2_ns);
	char linea[2048];
	int  at = std::snprintf(linea, sizeof(linea),
	                        "[lecturas-gpu] %.1f s (%.0f fot): el juego leyo memoria escrita por la GPU %llu veces (%.1f/fot), "
	                        "esperando %.2f ms/fot (max %.2f ms una) | orden al hilo GPU %.2f, tick de la copia y copia %.2f, "
	                        "orden final %.2f ms/fot | como:",
	                        seg, fot, static_cast<unsigned long long>(n), static_cast<double>(n) / fot, total / fot, mx,
	                        o1 / fot, cp / fot, o2 / fot);
	for (uint32_t c = 0; c < Comos; ++c) {
		const uint64_t cn = g_t.como_n[c].exchange(0, std::memory_order_relaxed);
		const double   cm = ms(g_t.como_ns[c]);
		if (cn != 0 && at > 0 && static_cast<size_t>(at) < sizeof(linea))
			at += std::snprintf(linea + at, sizeof(linea) - static_cast<size_t>(at), " %s %llu (%.2f ms/fot)", ComoNombre[c],
			                    static_cast<unsigned long long>(cn), cm / fot);
	}
	// Los 4 sitios que mas esperan.
	struct Top {
		uint64_t rip = 0, n = 0, ns = 0;
	};
	std::array<Top, 4> top {};
	for (auto& s: g_sitios) {
		const uint64_t sn = s.ns.exchange(0, std::memory_order_relaxed), cn = s.n.exchange(0, std::memory_order_relaxed);
		if (cn == 0) continue;
		const Top t {s.rip.load(std::memory_order_relaxed), cn, sn};
		for (size_t i = 0; i < top.size(); ++i)
			if (t.ns > top[i].ns) {
				for (size_t j = top.size() - 1; j > i; --j) top[j] = top[j - 1];
				top[i] = t;
				break;
			}
	}
	if (at > 0 && static_cast<size_t>(at) < sizeof(linea))
		at += std::snprintf(linea + at, sizeof(linea) - static_cast<size_t>(at), " | sitios:");
	for (const auto& t: top) {
		if (t.n == 0 || at <= 0 || static_cast<size_t>(at) >= sizeof(linea)) continue;
		if (t.rip >= EbootBegin && t.rip < EbootEnd)
			at += std::snprintf(linea + at, sizeof(linea) - static_cast<size_t>(at), " eboot+0x%llx %llu (%.2f ms/fot)",
			                    static_cast<unsigned long long>(t.rip - EbootBegin), static_cast<unsigned long long>(t.n),
			                    static_cast<double>(t.ns) / 1e6 / fot);
		else
			at += std::snprintf(linea + at, sizeof(linea) - static_cast<size_t>(at), " 0x%llx %llu (%.2f ms/fot)",
			                    static_cast<unsigned long long>(t.rip), static_cast<unsigned long long>(t.n),
			                    static_cast<double>(t.ns) / 1e6 / fot);
	}
	if (const uint64_t sin = g_t.sin_sitio.exchange(0, std::memory_order_relaxed); sin != 0 && at > 0 &&
	                                                                               static_cast<size_t>(at) < sizeof(linea))
		at += std::snprintf(linea + at, sizeof(linea) - static_cast<size_t>(at), " (+%llu sin casilla)",
		                    static_cast<unsigned long long>(sin));
	if (at > 0 && static_cast<size_t>(at) < sizeof(linea))
		at += std::snprintf(linea + at, sizeof(linea) - static_cast<size_t>(at), " | por fot:");
	for (const auto id: ids) {
		const uint64_t v = LiveCounters::Value(id), d = v - base[id];
		base[id]         = v;
		if (d != 0 && at > 0 && static_cast<size_t>(at) < sizeof(linea))
			at += std::snprintf(linea + at, sizeof(linea) - static_cast<size_t>(at), " %s %.1f", LiveCounters::Names[id],
			                    static_cast<double>(d) / fot);
	}
	// Las ordenes sincronas al hilo GPU de todos los hilos (lecturas, mapeos...): kilo-ticks del TSC -> ms por fotograma.
	if (at > 0 && static_cast<size_t>(at) < sizeof(linea))
		at += std::snprintf(linea + at, sizeof(linea) - static_cast<size_t>(at), " | ordenes sincronas al hilo GPU (ms/fot):");
	for (const auto id: kt) {
		const uint64_t v = LiveCounters::Value(id), d = v - base[id];
		base[id]         = v;
		if (d != 0 && d < (uint64_t {1} << 40u) && at > 0 && static_cast<size_t>(at) < sizeof(linea)) // (un salto absurdo del contador: fuera)
			at += std::snprintf(linea + at, sizeof(linea) - static_cast<size_t>(at), " %s %.2f", LiveCounters::Names[id],
			                    tsc_hz > 0 ? static_cast<double>(d) * 1024.0 * 1000.0 / tsc_hz / fot : 0.0);
	}
	if (const uint64_t g = g_t.escrituras_grandes.exchange(0, std::memory_order_relaxed); g != 0 && at > 0 &&
	                                                                                        static_cast<size_t>(at) < sizeof(linea))
		at += std::snprintf(linea + at, sizeof(linea) - static_cast<size_t>(at),
		                    " | instantaneas: %llu escrituras de la GPU de mas de 64 KiB en bloques leidos (mayor %llu KiB), sin apuntar",
		                    static_cast<unsigned long long>(g),
		                    static_cast<unsigned long long>(g_t.escritura_grande_max.exchange(0, std::memory_order_relaxed) >> 10u));
	if (const uint64_t e = g_t.envios_adelantados.exchange(0, std::memory_order_relaxed); at > 0 && static_cast<size_t>(at) < sizeof(linea))
		at += std::snprintf(linea + at, sizeof(linea) - static_cast<size_t>(at), " | envios adelantados (KYTY_SNAP_ENVIO) %.1f/fot",
		                    static_cast<double>(e) / fot);
	std::printf("%s\n", linea);
	std::fflush(stdout);
}

} // namespace LecturasGpu
