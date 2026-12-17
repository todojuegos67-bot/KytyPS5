// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
// (espera-lote, 12-02) KYTY_ESPERA_LOTE (ENCENDIDO por defecto desde modesto2: MODESTO-AB 20261202-201214-108, con OCIO,
// RESERVA_BARATA y el nucleo a 8 hilos, render -3.46 ms/fot y 0 fotogramas > 33 ms; =0 apagado; "KYTY_ESPERA_LOTE_AB=1" en una
// ventana de KYTY_CONVAR_AB lo enciende solo en esa ventana): la espera del hilo del juego a que acaben los trabajos de
// cada lote (eboot 01.007.000, fase 0x18 de 0xb0d2e0) deja de girar sin pausa: gira con `pause` KYTY_ESPERA_LOTE_GIRO_US
// (20 us por defecto) y luego duerme a trozos de KYTY_ESPERA_LOTE_DORMIR_US (50 us por defecto, como la espera de
// trabajo de los workers) hasta que el lote acaba.
//
// Desensamblado (objdump de eboot.raw, archivo = VA + 0xbdb0) y Ghidra 12.2 (decompilado de FUN_008351b0 y FUN_00832d90):
//   0x8351b0(rdi = gestor q[0x2ee6550], rsi = puntero, rdx = valor, ecx = comparacion, r8b = modo): si rsi == 0 vuelve;
//     si no, compara *(int64*)rsi con rdx por 0x83a760 (ecx: 0 ==, 1 >, 2 <, 3 >=, 4 <=; solo `cmp rsi,rdx; setcc`,
//     sin escrituras) y vuelve si se cumple. Si no: lee fs:[-0xe0] (bit 0x8000 = hilo worker de trabajos, lo pone
//     0x832d90 desde la entrada de los workers 0x838a00); con r8b != 0 un worker con permiso AYUDA con trabajos
//     (0x839d80) y los demas giran con `pause` y sceKernelUsleep(1) (0x8416e0) cada 1001 vueltas; con r8b == 0 el bucle
//     0x835230-0x835246 relee *rsi y llama a 0x83a760 SIN pause ni descanso hasta que se cumple.
//   Los tres sitios (todos en 0xb0d2e0, con edx = ecx = r8d = 0 puestos justo antes: espera *(int64*)(lote+0x40) == 0,
//   el contador de trabajos pendientes del lote):
//     0xb0d445 (lea rax,[rip+..] = 0x2ee6550; add r13,0x40; xor edx; xor ecx; xor r8d; mov rsi,r13; mov rdi,[rax]; call)
//     0xb0d674 (igual con r12)            0xb0dae9 (mov rsi,[rbp-0x40]; ...; call) desde 0xb0dd4a <- 0xb0d54e
//   El hilo que espera es el del bucle principal (0xb27c30 -> tick 0xb27ec0 -> 0xb0e390 -> 0xb0d2e0) que corre como
//   trabajo en un hilo worker (pila ... 0x83c47e 0x83b57b 0x833046): pasar r8b = 1 lo haria AYUDAR con trabajos (cambia
//   quien hace cada trabajo), asi que no se toca r8b: se cambia solo COMO se espera.
//
// Por que (perfil-juego 20261202-075019-264, hilos del juego 1412 ms CPU/s): el giro sin pause de 0x8351b0 desde esos
// tres sitios gasta ~56 ms/s de CPU (inclusivo por direccion de vuelta: 0xb0d679 36,3 ms/s, 0xb0daee 14,1, 0xb0d44a 5,8).
// No marca el ritmo: la prueba de causalidad (log 20261202-084136-857, KYTY_RETARDO_AB) metio 1 ms una vez por fotograma
// antes de 0xb0e390 (juego-fase18) y despues de esta espera (juego-tras-espera): fotograma -0,03 / +0,02 ms (ruido). Lo
// que se ahorra es CPU que en una CPU de pocos hilos queda para el render y Windows.
//
// Correccion: la espera solo lee *(int64*)rsi (carga de x86 = adquirir, igual que el `mov` del juego) y vuelve cuando vale
// lo pedido; no escribe nada, no toma cerrojos, no cambia quien hace los trabajos. Solo los sitios con comparacion 0 y
// r8b 0 (los tres lo ponen como constantes); cualquier otra cosa va a la funcion original. Apagado (o la ventana BASE del
// A/B): llama a 0x8351b0 tal cual.
//
// Medida: linea "[espera-lote]" cada 5 s, por modo (0 juego / 1 cede): esperas/s, las ya acabadas al llegar, espera media
// y maxima (us, reloj), milisegundos/s girando y durmiendo (dormido = CPU que se deja libre) y siestas/s.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <x86intrin.h>

#include "common/abi.h"
#include "common/threads.h"
#include "local/ab-interruptores.h"

namespace EsperaLote {

// 0 apagado (como antes), 1 encendido (por defecto), 2 lo deciden las ventanas de KYTY_CONVAR_AB.
[[nodiscard]] inline int Modo() noexcept {
	static const int modo = [] {
		const char* ab  = std::getenv("KYTY_CONVAR_AB");
		const char* v   = std::getenv("KYTY_ESPERA_LOTE");
		const bool  off = v != nullptr && v[0] == '0';
		const int   m   = off ? 0 : (ab != nullptr && std::strstr(ab, "KYTY_ESPERA_LOTE_AB") != nullptr) ? 2 : 1;
		std::printf("[espera-lote] KYTY_ESPERA_LOTE=%s: %s\n", v != nullptr ? v : "(sin poner, 1 por defecto)",
		            m == 2   ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_ESPERA_LOTE_AB)"
		            : m == 1 ? "la espera de los lotes del juego (0xb0d2e0) gira con pause y luego duerme"
		                     : "apagado (como antes: el giro del juego sin pause)");
		std::fflush(stdout);
		return m;
	}();
	return modo;
}

[[nodiscard]] inline bool On() noexcept {
	const int m = Modo();
	if (m != 2) return m == 1;
	static std::atomic<int>* slot = nullptr;
	return AbInterruptores::Cached(slot, "KYTY_ESPERA_LOTE_AB") != 0;
}

inline uint32_t EnvUs(const char* name, uint32_t def, uint32_t max) noexcept {
	const char* v = std::getenv(name);
	if (v == nullptr || v[0] == '\0') return def;
	const unsigned long n = std::strtoul(v, nullptr, 10);
	return n > max ? max : static_cast<uint32_t>(n);
}

struct Cfg {
	uint32_t giro_us   = 20;
	uint32_t dormir_us = 50;
	uint64_t giro_tsc  = 0; // giro_us en ticks de TSC
};
inline Cfg g_cfg;

using Original = KYTY_SYSV_ABI uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
inline Original g_original = nullptr;

// Al instalar (antes de que corran los hilos del juego): parametros y TSC (20 ms contra steady_clock).
inline void Preparar(Original original) noexcept {
	g_original      = original;
	g_cfg.giro_us   = EnvUs("KYTY_ESPERA_LOTE_GIRO_US", 20, 1000);
	g_cfg.dormir_us = EnvUs("KYTY_ESPERA_LOTE_DORMIR_US", 50, 1000);
	if (g_cfg.dormir_us == 0) g_cfg.dormir_us = 1;
	const auto     t0 = std::chrono::steady_clock::now();
	const uint64_t c0 = __rdtsc();
	while (std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(20)) _mm_pause();
	const uint64_t c1 = __rdtsc();
	const double   s  = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
	const double   hz = s > 0 ? static_cast<double>(c1 - c0) / s : 0;
	g_cfg.giro_tsc    = static_cast<uint64_t>(hz * g_cfg.giro_us / 1e6);
	std::printf("[espera-lote] gira con pause %u us y luego duerme a trozos de %u us (TSC %.0f MHz)\n", g_cfg.giro_us,
	            g_cfg.dormir_us, hz / 1e6);
	std::fflush(stdout);
}

// [modo]: esperas, ya acabadas al llegar, ns de reloj en total, ns maximo, ns durmiendo, siestas.
inline std::atomic<uint64_t> g_n[2], g_listas[2], g_ns[2], g_max[2], g_dormido[2], g_siestas[2];

// La linea cada 5 s solo si se pide (KYTY_ESPERA_LOTE=1 a mano o las ventanas de KYTY_CONVAR_AB).
[[nodiscard]] inline bool Linea() noexcept {
	static const bool v = [] {
		const char* e = std::getenv("KYTY_ESPERA_LOTE");
		return Modo() == 2 || (e != nullptr && e[0] == '1');
	}();
	return v;
}

inline void Informe() noexcept {
	if (!Linea()) return;
	using Clock = std::chrono::steady_clock;
	static std::atomic<int64_t> ultimo {0};
	const int64_t               ahora = Clock::now().time_since_epoch().count();
	int64_t                     antes = ultimo.load(std::memory_order_relaxed);
	if (antes == 0) {
		ultimo.compare_exchange_strong(antes, ahora);
		return;
	}
	if (ahora - antes < std::chrono::duration_cast<Clock::duration>(std::chrono::seconds(5)).count() ||
	    !ultimo.compare_exchange_strong(antes, ahora))
		return;
	const double seg = std::chrono::duration<double>(Clock::duration(ahora - antes)).count();
	char         txt[2][256];
	for (int m = 0; m < 2; ++m) {
		const uint64_t n = g_n[m].exchange(0, std::memory_order_relaxed), l = g_listas[m].exchange(0, std::memory_order_relaxed);
		const uint64_t ns = g_ns[m].exchange(0, std::memory_order_relaxed), mx = g_max[m].exchange(0, std::memory_order_relaxed);
		const uint64_t dn = g_dormido[m].exchange(0, std::memory_order_relaxed), si = g_siestas[m].exchange(0, std::memory_order_relaxed);
		const uint64_t gi = ns > dn ? ns - dn : 0;
		std::snprintf(txt[m], sizeof(txt[m]),
		              "esperas %.0f/s (ya acabadas %.0f/s), espera media %.1f us max %.1f us, girando %.2f ms/s, durmiendo "
		              "%.2f ms/s (%.0f siestas/s)",
		              static_cast<double>(n) / seg, static_cast<double>(l) / seg,
		              n != 0 ? static_cast<double>(ns) / 1000.0 / static_cast<double>(n) : 0.0, static_cast<double>(mx) / 1000.0,
		              static_cast<double>(gi) / 1e6 / seg, static_cast<double>(dn) / 1e6 / seg, static_cast<double>(si) / seg);
	}
	std::printf("[espera-lote] %.1f s, ahora %s: | 0 (giro del juego) %s | 1 (cede) %s\n", seg, On() ? "1" : "0", txt[0], txt[1]);
	std::fflush(stdout);
}

inline void Nota(int m, bool lista, uint64_t ns, uint64_t dormido, uint64_t siestas) noexcept {
	g_n[m].fetch_add(1, std::memory_order_relaxed);
	if (lista) g_listas[m].fetch_add(1, std::memory_order_relaxed);
	g_ns[m].fetch_add(ns, std::memory_order_relaxed);
	uint64_t mx = g_max[m].load(std::memory_order_relaxed);
	while (ns > mx && !g_max[m].compare_exchange_weak(mx, ns, std::memory_order_relaxed)) {}
	if (dormido != 0) g_dormido[m].fetch_add(dormido, std::memory_order_relaxed);
	if (siestas != 0) g_siestas[m].fetch_add(siestas, std::memory_order_relaxed);
	Informe();
}

// La llamada de los tres sitios (en lugar de `call 0x8351b0`, mismos registros).
inline uint64_t KYTY_SYSV_ABI Esperar(uint64_t gestor, uint64_t puntero, uint64_t valor, uint64_t cmp, uint64_t modo_r8) {
	using Clock = std::chrono::steady_clock;
	const bool on = On();
	if (puntero == 0 || static_cast<uint32_t>(cmp) != 0 || static_cast<uint8_t>(modo_r8) != 0) // (no es la de los sitios)
		return g_original(gestor, puntero, valor, cmp, modo_r8);
	const auto* p     = reinterpret_cast<const std::atomic<int64_t>*>(puntero);
	const auto  hecho = [&] { return static_cast<uint64_t>(p->load(std::memory_order_acquire)) == valor; };
	const bool  lista = hecho();
	if (lista) {
		Nota(on ? 1 : 0, true, 0, 0, 0);
		return 1;
	}
	const auto t0 = Clock::now();
	if (!on) {
		const uint64_t r = g_original(gestor, puntero, valor, cmp, modo_r8);
		Nota(0, false, static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - t0).count()), 0, 0);
		return r;
	}
	// 1) giro corto con pause (una espera corta no duerme: sin latencia nueva).
	const uint64_t c0 = __rdtsc();
	bool           ok = false;
	while (!(ok = hecho()) && __rdtsc() - c0 < g_cfg.giro_tsc) _mm_pause();
	// 2) siestas cortas hasta que el lote acaba.
	uint64_t dormido = 0, siestas = 0;
	while (!ok) {
		const auto s0 = Clock::now();
		Common::Thread::SleepMicroWithoutSpinning(g_cfg.dormir_us);
		dormido += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - s0).count());
		++siestas;
		ok = hecho();
	}
	Nota(1, false, static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - t0).count()), dormido,
	     siestas);
	return 1;
}

} // namespace EsperaLote
