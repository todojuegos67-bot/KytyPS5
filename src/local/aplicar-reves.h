#pragma once
// (aplicar-reves, 12-02) KYTY_APLICAR_REVES (ENCENDIDO por defecto desde cpu4 12-02; =0 lo apaga; "KYTY_APLICAR_REVES_AB=1" en
// una ventana de KYTY_CONVAR_AB lo enciende solo en esa ventana): el hilo del juego que espero una lectura de vuelta
// aplica las liberaciones diferidas de su ventana (KYTY_RAIZ_ASYNC_RELEASE) de ATRAS hacia DELANTE, granulo de 64 KiB a
// granulo, en vez de hacia delante.
//
// Por que (logs 20261202-065711-495 / 071702-593, 12 hilos): las liberaciones que el hilo de render deja al terminar una
// lectura de vuelta (FinishGuestReadback -> DeferRelease) van a la cola del hilo de liberacion Y las aplica el hilo del
// juego que esperaba (BufferCache::ReadMemory -> PageManager::ApplyDeferredReleases). Los dos recorrian la ventana (hasta
// 512 KiB, ~85 paginas por lectura: 30.124 paginas/s del juego en ~350 lecturas/s) en el MISMO orden, ascendente: el que
// va detras espera el cerrojo del granulo del que va delante, lo encuentra hecho y vuelve a esperar en el siguiente (un
// convoy). El juego acababa pagando la ventana entera en serie: "ASYNC RELEASE ... guest thread 3069 runs/s 30124
// pages/s 1.86 ms/frame", hilo de liberacion 0.74 ms/frame, "region lock 81 waits 1.7 ms/frame" en los hilos que no son
// el render. Cada pagina cuesta ~3,4 us (put-in de los bytes guardados de la GPU por CAS de 16 bytes + VirtualProtect).
// Ahora el juego empieza por el final y el hilo de liberacion (lote ordenado, ascendente) por el principio: se reparten
// la ventana y se cruzan una vez.
//
// Correccion: es la misma funcion (ApplyRegionDeferred) con los mismos cerrojos, marcas y put-in; solo cambia el orden
// entre granulos (protecciones de paginas disjuntas no dependen de su orden). El juego sigue sin volver hasta que TODAS
// las paginas que pidio estan aplicadas: una marca se borra solo despues de su VirtualProtect y su put-in, bajo el
// cerrojo de su granulo, y el juego aplica toda pagina que encuentre aun marcada. Un solo cerrojo de granulo a la vez
// (cada granulo con su RegionLocker): sin riesgo de interbloqueo con quien los toma en orden ascendente.
//
// Resultado (A/B 20261202-083657-156 RAM real y 081934-273 16 GB simulados, 2 ciclos cada uno, 4 ventanas con el modo 1
// en cada log): espera de aplicacion del hilo del juego 95-101 -> 66-70 us por lectura de vuelta (-30 %, en TODAS las
// ventanas), ~1.270 lecturas/s -> ~-38 ms/s de espera del juego; el total de paginas por lectura no cambia (40 -> 36), el
// hilo de liberacion se queda con su mitad en vez de esperar el convoy. CPU del proceso -135 / -15 ms/s; maximo del
// ocupado -2,15 / +1,00 ms (ruido: la ventana BASE varia +-2 ms; el render no toca este camino). Encendido por defecto.
//
// Medida: linea "[aplicar-reves]" cada 5 s: por modo (0 antes / 1 al reves) la espera de aplicacion del hilo del juego
// por lectura de vuelta (us) y que parte de las paginas aplica el juego frente al hilo de liberacion.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

namespace AplicarReves {

// 0 apagado (como antes), 1 encendido, 2 lo deciden las ventanas de KYTY_CONVAR_AB.
[[nodiscard]] inline int Modo() noexcept {
	static const int modo = [] {
		const char* ab = std::getenv("KYTY_CONVAR_AB");
		const char* v  = std::getenv("KYTY_APLICAR_REVES");
		const int   m  = (ab != nullptr && std::strstr(ab, "KYTY_APLICAR_REVES_AB") != nullptr) ? 2 : (v != nullptr && v[0] == '0' ? 0 : 1);
		std::printf("[aplicar-reves] KYTY_APLICAR_REVES=%s: %s\n", v != nullptr ? v : "(sin poner, 1)",
		            m == 2 ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_APLICAR_REVES_AB)"
		            : m == 1 ? "el hilo del juego aplica las liberaciones de su lectura de vuelta de atras hacia delante"
		                     : "apagado con KYTY_APLICAR_REVES=0 (como antes: hacia delante)");
		std::fflush(stdout);
		return m;
	}();
	return modo;
}

[[nodiscard]] inline bool On() noexcept {
	const int m = Modo();
	if (m != 2) return m == 1;
	static std::atomic<int>* slot = nullptr;
	return AbInterruptores::Cached(slot, "KYTY_APLICAR_REVES_AB") != 0;
}

// [modo]: lecturas de vuelta cuyo hilo aplico, su tiempo de aplicacion (ns), paginas aplicadas por el juego / por el
// hilo de liberacion.
inline std::atomic<uint64_t> g_lecturas[2], g_ns[2], g_pag_juego[2], g_pag_liberacion[2];

inline void NotaPaginas(bool juego, uint64_t paginas) noexcept {
	if (paginas == 0) return;
	const int m = On() ? 1 : 0;
	(juego ? g_pag_juego[m] : g_pag_liberacion[m]).fetch_add(paginas, std::memory_order_relaxed);
}

// Cada 5 s, de cualquier hilo (el primero que llega).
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
	uint64_t     n[2], ns[2], pj[2], pl[2];
	for (int m = 0; m < 2; ++m) {
		n[m]  = g_lecturas[m].exchange(0, std::memory_order_relaxed);
		ns[m] = g_ns[m].exchange(0, std::memory_order_relaxed);
		pj[m] = g_pag_juego[m].exchange(0, std::memory_order_relaxed);
		pl[m] = g_pag_liberacion[m].exchange(0, std::memory_order_relaxed);
	}
	const auto us_por = [&](int m) { return n[m] != 0 ? static_cast<double>(ns[m]) / 1000.0 / static_cast<double>(n[m]) : 0.0; };
	const auto parte  = [&](int m) {
        return pj[m] + pl[m] != 0 ? 100.0 * static_cast<double>(pj[m]) / static_cast<double>(pj[m] + pl[m]) : 0.0;
	};
	std::printf("[aplicar-reves] %.1f s, ahora %s: | 0 (hacia delante) lecturas de vuelta %llu, espera de aplicacion del juego "
	            "%.1f us por lectura (%.2f ms en total), paginas juego %llu / hilo de liberacion %llu (juego %.0f %%) | 1 (al "
	            "reves) lecturas %llu, %.1f us por lectura (%.2f ms), paginas juego %llu / liberacion %llu (juego %.0f %%)\n",
	            seg, On() ? "1" : "0", static_cast<unsigned long long>(n[0]), us_por(0), static_cast<double>(ns[0]) / 1e6,
	            static_cast<unsigned long long>(pj[0]), static_cast<unsigned long long>(pl[0]), parte(0),
	            static_cast<unsigned long long>(n[1]), us_por(1), static_cast<double>(ns[1]) / 1e6,
	            static_cast<unsigned long long>(pj[1]), static_cast<unsigned long long>(pl[1]), parte(1));
	std::fflush(stdout);
}

// El tramo de aplicacion de una lectura de vuelta en el hilo del juego (BufferCache::ReadMemory).
struct Tramo {
	int                                   modo;
	std::chrono::steady_clock::time_point t0;
	Tramo(): modo(On() ? 1 : 0), t0(std::chrono::steady_clock::now()) {}
	~Tramo() {
		const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count();
		g_lecturas[modo].fetch_add(1, std::memory_order_relaxed);
		g_ns[modo].fetch_add(static_cast<uint64_t>(ns), std::memory_order_relaxed);
		Informe();
	}
	Tramo(const Tramo&)            = delete;
	Tramo& operator=(const Tramo&) = delete;
};

} // namespace AplicarReves
