#pragma once
// (cpu5, 12-02) KYTY_RESERVA_BARATA: el gancho de las reservas del asignador de frame del juego mas barato en los hilos
// del juego, sin cambiar lo que anota.
// Perfil de los hilos del juego 20261202-075019-264 (build ee06c3c4f, 87,9 s, 1.412 ms de CPU/s en esos hilos):
// DemonsSoulsWriteAudit::OnFrameAllocAfter 7,29 % propio (~103 ms/s):
//   exe+0x168f63f 3,19 % = la instruccion tras `lock orq %r8, 0x10(%rdx,%r15,8)` (exe+0x168f639): FaltasReciclado::Apply,
//     un OR atomico por palabra de 64 granulos (8 por pagina entera) aunque la palabra ya este entera a 1;
//   exe+0x168f590 1,37 % = la carga de la clave en FaltasReciclado::Find (sonda de la tabla de 10 MiB);
//   exe+0x168f38b 1,24 % = la carga de la clave en FaNotePage (sonda de la tabla de 32 MiB);
//   el CAS del reloj de la pagina (exe+0x168f411) 0,35 %, el lock xadd de g_fa_clock 0,18 %, los Count 0,14 %.
// El lock orq (uno por palabra) pesa ~9 veces el CAS (uno por pagina): el coste va por palabra/pagina, no por reserva.
// Ghidra (eboot 01.007.000) FUN_00811f60 = TaggedFrameAllocator::Allocate(this, bytes, align): cursor "bump" por hilo
// (this+0xb8 + FUN_00832c80()*0x30: [+0] cursor, [+8] lo que queda, [+0x20] trozos, [+0x28] reservas; hilo >= 0x14:
// this+0x478 con el cerrojo de this+0x80); al acabarse el trozo el resto (> 0x17 B) va a la lista libre del hueco (nodo
// escrito dentro: +0x10 tamano, +0/+8 enlaces) y saca otro de la lista o uno nuevo (vtable de this+0x88, +0xd0 tamano
// del trozo, +0xf8 reservar; TaggedFrameAllocator.cpp linea 0x128). Las reservas de un hilo avanzan por su trozo: muchas
// caen en la misma pagina que la anterior del mismo hilo.
// Con el interruptor (mismo resultado en las tablas, menos trabajo):
//  1) FaltasReciclado::Reserved: palabra entera cubierta -> si ya esta a ~0 no se escribe; si no, store(~0) (sin lock);
//     palabra en parte -> solo si le faltan bits, fetch_or. Es lo mismo que el fetch_or en cualquier orden con el
//     fetch_and de GpuWrite (el resultado de fetch_or(~0) no depende del valor de antes).
//  2) Cada hilo recuerda su ultima pagina en las dos tablas (Entry* / FaPage*): las claves nunca se borran ni cambian
//     una vez puestas (solo CAS desde 0; tablas que no se liberan), asi que el puntero sigue valiendo.
//  3) Los contadores FAllocs/FAllocPages (dos lock add globales por reserva) solo cuando alguien los imprime
//     (politica de frame o auditoria de frame).
// Valor (modesto2, 12-02): sin poner = ENCENDIDO por defecto (MODESTO-AB 20261202-201214-108, con OCIO, ESPERA_LOTE y el
// nucleo a 8 hilos: render -3.46 ms/fot, 0 fotogramas > 33 ms); 0 = apagado (como antes; una carga relajada); 1 = encendido
// y medido; dentro de KYTY_CONVAR_AB, "KYTY_RESERVA_BARATA_AB=1" en una ventana lo enciende solo ahi. Solo si se pide
// (=1, =2 o las ventanas): 1 de cada 16 reservas de cada hilo se cronometra (rdtsc) y la linea [reserva-barata] cada ~10 s
// da ns por reserva con y sin, reservas/s y ms/s ahorrados. Por defecto, encendido sin cronometrar.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

#include "local/ab-interruptores.h"

namespace ReservaBarata {

inline std::atomic<int>  g_modo {-1}; // -1 sin leer; 0 apagado, 1 encendido, 2 lo deciden las ventanas
inline std::atomic<bool> g_medir {false}; // (modesto2) cronometrar 1 de cada 16: solo si se pidio (=1, =2, ventanas)
inline std::atomic<int>* g_slot = nullptr;

[[gnu::noinline]] inline int LeerModo() noexcept {
	const char* v    = std::getenv("KYTY_RESERVA_BARATA");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	int         modo = 1; // (modesto2) encendido por defecto
	bool        medir = true;
	if (v != nullptr && v[0] == '0') modo = 0;
	else if (v != nullptr && v[0] == '1') modo = 1;
	else if (v != nullptr && v[0] == '2') modo = 2;
	else if (ab != nullptr && std::strstr(ab, "KYTY_RESERVA_BARATA_AB") != nullptr) modo = 2;
	else medir = false; // (sin poner: encendido, sin cronometrar)
	g_medir.store(medir, std::memory_order_relaxed);
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[reserva-barata] KYTY_RESERVA_BARATA: %s\n",
		            modo == 1   ? (medir ? "encendido y medido (gancho de reservas de frame sin OR atomicos repetidos ni sondas repetidas)"
		                                 : "encendido por defecto (gancho de reservas de frame sin OR atomicos repetidos ni sondas repetidas)")
		            : modo == 2 ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_RESERVA_BARATA_AB=1)"
		                        : "apagado (como antes)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}
[[nodiscard]] inline int Modo() noexcept {
	const int modo = g_modo.load(std::memory_order_relaxed);
	return modo >= 0 ? modo : LeerModo();
}
// Para esta reserva: encendido o no.
[[nodiscard]] inline bool Activo(int modo) noexcept {
	if (modo != 2) return modo == 1;
	return AbInterruptores::Cached(g_slot, "KYTY_RESERVA_BARATA_AB") != 0;
}

// ---- La medida (solo con modo 1 o 2) ----
// [0] apagado, [1] encendido: ciclos y reservas cronometradas, paginas de esas reservas.
inline std::atomic<uint64_t> g_ciclos[2] {}, g_medidas[2] {}, g_paginas[2] {};
// Sondas que se ahorro la cache de la ultima pagina (de las reservas cronometradas, encendido) / paginas vistas.
inline std::atomic<uint64_t> g_cache_aciertos {0}, g_cache_paginas {0};
inline thread_local uint32_t t_cuenta = 0;
inline thread_local uint64_t t_aciertos = 0, t_vistas = 0; // (encendido: acumulado por el hilo, se vuelca al medir)

// Las paginas de la cache de este hilo (ver Reserved / FaNotePage).
inline void NotarCache(bool acierto) noexcept {
	t_vistas++;
	if (acierto) t_aciertos++;
}

// 1 de cada 16 reservas de cada hilo: true -> cronometrar esta (solo si se pidio la medida).
[[nodiscard]] inline bool Muestrear() noexcept {
	return g_medir.load(std::memory_order_relaxed) && (++t_cuenta & 15u) == 0;
}

inline void Informe() noexcept;

inline void Anotar(bool on, uint64_t ciclos, uint64_t paginas) noexcept {
	const int i = on ? 1 : 0;
	g_ciclos[i].fetch_add(ciclos, std::memory_order_relaxed);
	g_medidas[i].fetch_add(1, std::memory_order_relaxed);
	g_paginas[i].fetch_add(paginas, std::memory_order_relaxed);
	if (t_vistas != 0) {
		g_cache_aciertos.fetch_add(t_aciertos, std::memory_order_relaxed);
		g_cache_paginas.fetch_add(t_vistas, std::memory_order_relaxed);
		t_aciertos = t_vistas = 0;
	}
	Informe();
}

// Cada ~10 s (el primer hilo que mide despues): ns por reserva con y sin, reservas/s, ms/s ahorrados.
inline void Informe() noexcept {
	using Reloj = std::chrono::steady_clock;
	static std::atomic<uint64_t> ultimo_tsc {0};
	static std::atomic<int64_t>  ultimo_ns {0};
	static uint64_t              antes[6] {}; // (bajo el CAS de ultimo_tsc: un solo hilo informa)
	const uint64_t               ahora = __rdtsc();
	uint64_t                     l     = ultimo_tsc.load(std::memory_order_relaxed);
	if (l == 0) {
		if (ultimo_tsc.compare_exchange_strong(l, ahora))
			ultimo_ns.store(std::chrono::duration_cast<std::chrono::nanoseconds>(Reloj::now().time_since_epoch()).count());
		return;
	}
	if (ahora - l < 20'000'000'000ull || !ultimo_tsc.compare_exchange_strong(l, ahora)) return; // (~5-10 s segun el TSC)
	const int64_t ns_ahora = std::chrono::duration_cast<std::chrono::nanoseconds>(Reloj::now().time_since_epoch()).count();
	const int64_t ns_antes = ultimo_ns.exchange(ns_ahora);
	const double  seg      = static_cast<double>(ns_ahora - ns_antes) / 1e9;
	if (seg <= 0.0) return;
	const double tsc_hz = static_cast<double>(ahora - l) / seg;
	uint64_t     v[6]   = {g_ciclos[0].load(), g_medidas[0].load(), g_paginas[0].load(),
	                       g_ciclos[1].load(), g_medidas[1].load(), g_paginas[1].load()};
	uint64_t     d[6];
	for (int i = 0; i < 6; ++i) d[i] = v[i] - antes[i], antes[i] = v[i];
	const uint64_t ca = g_cache_aciertos.exchange(0), cp = g_cache_paginas.exchange(0);
	const double   ns_off = d[1] != 0 ? static_cast<double>(d[0]) / static_cast<double>(d[1]) * 1e9 / tsc_hz : 0.0;
	const double   ns_on  = d[4] != 0 ? static_cast<double>(d[3]) / static_cast<double>(d[4]) * 1e9 / tsc_hz : 0.0;
	const double   res_s  = static_cast<double>((d[1] + d[4]) * 16u) / seg; // (todas las reservas, de la muestra 1/16)
	const double   pag_r  = (d[1] + d[4]) != 0 ? static_cast<double>(d[2] + d[5]) / static_cast<double>(d[1] + d[4]) : 0.0;
	char           ahorro[96];
	if (d[1] != 0 && d[4] != 0)
		std::snprintf(ahorro, sizeof(ahorro), "AHORRO %.1f ms/s de CPU de los hilos del juego", (ns_off - ns_on) * res_s / 1e6);
	else
		std::snprintf(ahorro, sizeof(ahorro), "ahorro: falta medir %s", d[4] == 0 ? "encendido" : "apagado");
	std::printf("[reserva-barata] %.1f s: reservas de frame %.0f/s (%.2f paginas cada una); gancho OnFrameAllocAfter: apagado %.0f ns "
	            "(%llu medidas, %.1f ms/s si todo fuese asi), encendido %.0f ns (%llu medidas, %.1f ms/s); %s; cache de ultima "
	            "pagina %.0f%% de %llu paginas\n",
	            seg, res_s, pag_r, ns_off, static_cast<unsigned long long>(d[1]), ns_off * res_s / 1e6, ns_on,
	            static_cast<unsigned long long>(d[4]), ns_on * res_s / 1e6, ahorro, cp != 0 ? 100.0 * static_cast<double>(ca) / static_cast<double>(cp) : 0.0,
	            static_cast<unsigned long long>(cp));
	std::fflush(stdout);
}

} // namespace ReservaBarata
