#pragma once
// (particulas-dormidas, 12-11) KYTY_PARTICULAS_DORMIDAS (APAGADO por defecto; =1 encendido; "KYTY_PARTICULAS_DORMIDAS_AB=1"
// en una ventana de KYTY_CONVAR_AB lo enciende solo en esa ventana): en ParticleUpdate el juego borra por compute los
// contadores de CADA pool de sistemas de particulas (ParticleSystemPool) antes de mirar si el pool tiene algo vivo; con
// el pool dormido (+0x1cc == 0) esos contadores no los usa nadie en el fotograma: el gancho se salta ese borrado (un
// dispatch menos por pool dormido, y su tabla de user data) y deja todo lo demas igual.
//
// Ghidra (eboot 01.007.000, projelf /tmp/pjs25):
//  - 0xa92710 ParticleUpdate (ambito "ParticleUpdate"), lista de pools q[param_4+0x155e0 .. +0x155e8] paso 0x30, pool en
//    +0x28. Por pool: si +0x68 != 1 -> 0xa9dee0(p1, p2, cb, pool+0xd8, 0, [pool+0xe0], 0, "clear per-system-instance
//    particle counters") en 0xa92b01, y SOLO DESPUES `cmp dword [r14+0x1cc],0; jz` (0xa92b0a): con 0 el pool no hace
//    nada mas (ni 0xa8f150, ni spawn, ni args, ni update). 0xa9dee0 = user data de 0x20 B del monton de fotograma +
//    programa fijo (q[q[p1+0x48]+0x68]+0x1e0) + Dispatch 0x1d0a900(cb, (n+63)>>6, 1, 1): solo escribe ceros en el bufer
//    del pool, no toca +0x1cc.
//  - 0xa954d0 (la otra variante, llamada desde 0xa92690 como 0xa92710): lo mismo con 0xa9aa30 en 0xa95906 y el cmp en
//    0xa9590f.
//  - +0x1cc lo escribe solo 0xa8f150 (0xa8f13a: instancias vivas recorridas por el mapa de bits +0x1a8) y lo ponen a 0
//    0xa8dec5 / 0xa9a5d8; +0x1c8 = instancias creadas (CreateInstance 0xa8e6fd inc, 0xa8f73d dec).
//  - Los que leen el bufer +0xd8 de un pool comprueban antes +0x1cc != 0: 0xa93768 -> 0xa93788, 0xa965b6 -> 0xa965cf
//    (dibujo), 0xa92b0a / 0xa9590f (el propio update). Con +0x1cc == 0 nadie lee esos contadores ese fotograma, y el primer
//    fotograma en que el pool despierta el borrado se hace como siempre (va antes del cmp): la imagen no cambia.
//
// Medida: linea "[particulas-dormidas]" cada 5 s: pools vistos/fot, dormidos/fot, borrados saltados/fot (dispatches que
// la GPU y el hilo de render ya no ven) y el modo de la ventana (A/B).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "common/abi.h"
#include "local/ab-interruptores.h"

namespace ParticulasDormidas {

// 0 apagado (por defecto: el juego borra como siempre), 1 encendido, 2 lo deciden las ventanas de KYTY_CONVAR_AB.
[[nodiscard]] inline int Modo() noexcept {
	static const int modo = [] {
		const char* ab = std::getenv("KYTY_CONVAR_AB");
		const char* v  = std::getenv("KYTY_PARTICULAS_DORMIDAS");
		const bool  on = v != nullptr && v[0] == '1';
		const int   m  = (ab != nullptr && std::strstr(ab, "KYTY_PARTICULAS_DORMIDAS_AB") != nullptr) ? 2 : on ? 1 : 0;
		std::printf("[particulas-dormidas] KYTY_PARTICULAS_DORMIDAS=%s: %s\n", v != nullptr ? v : "(sin poner, 0 por defecto)",
		            m == 2   ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_PARTICULAS_DORMIDAS_AB)"
		            : m == 1 ? "ParticleUpdate no borra los contadores de los pools dormidos (+0x1cc == 0)"
		                     : "apagado (el juego borra los contadores de todos los pools)");
		std::fflush(stdout);
		return m;
	}();
	return modo;
}

[[nodiscard]] inline bool On() noexcept {
	const int m = Modo();
	if (m != 2) return m == 1;
	static std::atomic<int>* slot = nullptr;
	return AbInterruptores::Cached(slot, "KYTY_PARTICULAS_DORMIDAS_AB") != 0;
}

// La funcion de borrado del juego: (p1, p2, cb, bufer, valor, cuenta, p7, nombre) (7 en registros/pila + nombre en pila).
using Original = KYTY_SYSV_ABI void (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
inline Original g_original[2] {};

// [ventana 0 = apagado, 1 = encendido]: pools vistos, dormidos, saltados; fotogramas aproximados por el primer pool.
inline std::atomic<uint64_t> g_vistos[2], g_dormidos[2], g_saltados[2], g_llamadas_update[2];

inline void Informe() noexcept {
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
	char         txt[2][200];
	for (int m = 0; m < 2; ++m) {
		const double v = static_cast<double>(g_vistos[m].exchange(0, std::memory_order_relaxed));
		const double d = static_cast<double>(g_dormidos[m].exchange(0, std::memory_order_relaxed));
		const double s = static_cast<double>(g_saltados[m].exchange(0, std::memory_order_relaxed));
		const double u = static_cast<double>(g_llamadas_update[m].exchange(0, std::memory_order_relaxed));
		std::snprintf(txt[m], sizeof(txt[m]), "ParticleUpdate %.1f/s | pools %.1f/upd, dormidos %.1f/upd, borrados saltados %.1f/upd (%.0f/s)",
		              u / seg, u > 0 ? v / u : 0.0, u > 0 ? d / u : 0.0, u > 0 ? s / u : 0.0, s / seg);
	}
	std::printf("[particulas-dormidas] %.1f s, ahora %s | A (apagado) %s | B (encendido) %s\n", seg, On() ? "B" : "A", txt[0], txt[1]);
	std::fflush(stdout);
}

// En lugar de `call 0xa9dee0` (0xa92b01) / `call 0xa9aa30` (0xa95906): mismos registros y pila (los dos ultimos
// argumentos, 0 y el nombre, los empujo el juego).
template <int Sitio>
inline void KYTY_SYSV_ABI Borrar(uint64_t p1, uint64_t p2, uint64_t cb, uint64_t bufer, uint64_t valor, uint64_t cuenta, uint64_t p7,
                                 uint64_t nombre) {
	const bool on   = On();
	const int  w    = on ? 1 : 0;
	const auto pool = bufer - 0xd8u;
	// El primer pool de la lista marca una llamada de ParticleUpdate (la lista se recorre entera cada vez).
	static thread_local uint64_t primero = 0;
	if (primero == 0) primero = pool;
	if (pool == primero) g_llamadas_update[w].fetch_add(1, std::memory_order_relaxed);
	g_vistos[w].fetch_add(1, std::memory_order_relaxed);
	const int32_t vivos = *reinterpret_cast<const volatile int32_t*>(pool + 0x1cc);
	if (vivos == 0) {
		g_dormidos[w].fetch_add(1, std::memory_order_relaxed);
		if (on) {
			g_saltados[w].fetch_add(1, std::memory_order_relaxed);
			Informe();
			return;
		}
	}
	Informe();
	g_original[Sitio](p1, p2, cb, bufer, valor, cuenta, p7, nombre);
}

} // namespace ParticulasDormidas
