#pragma once
// (reciclado-leer, 12-02) KYTY_RECICLADO_LEER (apagado por defecto hasta medirlo; =1 encendido; "KYTY_RECICLADO_LEER_AB=1"
// en una ventana de KYTY_CONVAR_AB lo enciende solo en esa ventana): la marca de "muerto" de FaltasReciclado::Reserved
// (cada reserva del TaggedFrameAllocator, gancho de eboot+0x811f60 -> OnFrameAllocAfter) lee cada palabra de 64 granulos
// antes de su `lock or` y se lo salta si ya tiene todos los bits que pondria.
//
// Por que (perfil-juego 20261202-075019-264, build ee06c3c4f, hilos del juego "fotograma-cpu" 1412 ms CPU/s):
// OnFrameAllocAfter es la funcion del emulador con mas CPU propia de los hilos del juego, 7,29 % (~103 ms/s). Con el exe
// de esa build desensamblado (llvm-objdump, mapa ee06c3c4f): exe+0x168f63f, la instruccion tras el `lock orq` de
// Apply (bucle exe+0x168f600..0x168f645), 3,19 % (~45 ms/s, la direccion del emulador mas caliente de esos hilos);
// la sonda de Find (exe+0x168f590) 1,37 %; la sonda de FaNotePage (exe+0x168f38b) 1,24 %. Cada pagina reservada hacia
// hasta 8 `lock or` (512 granulos de 8 B) con acq_rel: cada uno vacia el bufer de escritura y no deja solapar el fallo de
// cache de la pagina siguiente. La memoria de frame se vuelve a reservar cada fotograma; una palabra solo pierde sus
// bits cuando la GPU escribe en ella (GpuWrite), asi que en la mayoria ya estan todos.
//
// Correccion: saltarse un fetch_or cuyos bits ya estan es igual a hacerlo en el instante de la carga (fetch_or no cambia
// nada si ya estan). Un GpuWrite que borra a la vez queda despues, igual que con el fetch_or: solo puede haber MENOS
// marcas (mas lecturas de vuelta, lo seguro), nunca marcas sobre bytes vivos. Las palabras sin todos los bits siguen con
// el mismo fetch_or acq_rel de antes.
//
// Medida: linea "[reciclado-leer]" cada 5 s: palabras por modo (0 antes / 1 leer) y cuantas se saltaron; contadores por
// hilo (thread_local) volcados cada 4096 reservas, sin atomicos compartidos nuevos en el camino caliente.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

namespace RecicladoLeer {

// 0 apagado (como antes), 1 encendido, 2 lo deciden las ventanas de KYTY_CONVAR_AB.
[[nodiscard]] inline int Modo() noexcept {
	static const int modo = [] {
		const char* ab = std::getenv("KYTY_CONVAR_AB");
		const char* v  = std::getenv("KYTY_RECICLADO_LEER");
		const int   m  = (ab != nullptr && std::strstr(ab, "KYTY_RECICLADO_LEER_AB") != nullptr) ? 2 : (v != nullptr && v[0] == '1' ? 1 : 0);
		std::printf("[reciclado-leer] KYTY_RECICLADO_LEER=%s: %s\n", v != nullptr ? v : "(sin poner, 0)",
		            m == 2   ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_RECICLADO_LEER_AB)"
		            : m == 1 ? "la marca de reserva lee cada palabra y no hace el lock or si ya tiene sus bits"
		                     : "apagado (como antes: lock or en cada palabra)");
		std::fflush(stdout);
		return m;
	}();
	return modo;
}

[[nodiscard]] inline bool On() noexcept {
	const int m = Modo();
	if (m != 2) return m == 1;
	static std::atomic<int>* slot = nullptr;
	return AbInterruptores::Cached(slot, "KYTY_RECICLADO_LEER_AB") != 0;
}

// [modo]: reservas, palabras, palabras saltadas (ya tenian sus bits).
inline std::atomic<uint64_t> g_reservas[2], g_palabras[2], g_saltadas[2];

struct Local {
	uint64_t reservas[2] {}, palabras[2] {}, saltadas[2] {};
	uint32_t n = 0;
};
inline thread_local Local t_local;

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
	uint64_t     re[2], pa[2], sa[2];
	for (int m = 0; m < 2; ++m) {
		re[m] = g_reservas[m].exchange(0, std::memory_order_relaxed);
		pa[m] = g_palabras[m].exchange(0, std::memory_order_relaxed);
		sa[m] = g_saltadas[m].exchange(0, std::memory_order_relaxed);
	}
	const auto ps = [&](uint64_t v) { return static_cast<double>(v) / seg; };
	std::printf("[reciclado-leer] %.1f s, ahora %s: | 0 (antes) reservas %.0f/s, palabras lock-or %.0f/s | 1 (leer) reservas "
	            "%.0f/s, palabras %.0f/s, saltadas %.0f/s (%.1f %%), lock-or %.0f/s\n",
	            seg, On() ? "1" : "0", ps(re[0]), ps(pa[0]), ps(re[1]), ps(pa[1]), ps(sa[1]),
	            pa[1] != 0 ? 100.0 * static_cast<double>(sa[1]) / static_cast<double>(pa[1]) : 0.0, ps(pa[1] - sa[1]));
	std::fflush(stdout);
}

// Una reserva hecha (modo, palabras, saltadas): cuenta en el hilo; cada 4096 la vuelca y mira el informe.
inline void Cuenta(int modo, uint64_t palabras, uint64_t saltadas) noexcept {
	Local& l = t_local;
	l.reservas[modo]++;
	l.palabras[modo] += palabras;
	l.saltadas[modo] += saltadas;
	if (++l.n < 4096) return;
	l.n = 0;
	for (int m = 0; m < 2; ++m) {
		if (l.reservas[m] != 0) g_reservas[m].fetch_add(l.reservas[m], std::memory_order_relaxed);
		if (l.palabras[m] != 0) g_palabras[m].fetch_add(l.palabras[m], std::memory_order_relaxed);
		if (l.saltadas[m] != 0) g_saltadas[m].fetch_add(l.saltadas[m], std::memory_order_relaxed);
		l.reservas[m] = l.palabras[m] = l.saltadas[m] = 0;
	}
	Informe();
}

} // namespace RecicladoLeer
