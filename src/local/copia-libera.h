#pragma once
// (copia-libera, 12-02) KYTY_COPIA_LIBERA=1 (APAGADO por defecto; "KYTY_COPIA_LIBERA_AB=1" en una ventana de KYTY_CONVAR_AB
// lo enciende solo en esa ventana): la copia lineal que el hilo de render hace en la CPU (BufferCache::CopyGuestMemory:
// DsLinearCopy y la ruta del dispatch de cs_memset32, eboot+0x912e60) libera para escritura las paginas que va a escribir
// AL MOMENTO (un VirtualProtect solo lectura -> lectura/escritura, que no interrumpe a los demas nucleos), en vez de dejar
// esa liberacion al hilo de liberacion (KYTY_VP_RENDER) y escribir justo despues sobre paginas aun en solo lectura.
//
// Por que (perfil 20261202-092422-814, mapa cbdb24261, hilo de render, ~7.080 fotogramas a ~55 fps): CopyGuestMemory
// escribe con un memcpy sobre la vista del juego (con KYTY_RAIZ no hay vista de respaldo) justo despues de
// InvalidateMemory. Esa InvalidateMemory pasa las paginas a "escritas por la CPU" y, con KYTY_VP_RENDER, solo las marca
// (DeferRelease: marca + cola + _Cnd_signal al hilo de liberacion, 147 muestras en ese sitio); el memcpy de la linea
// siguiente falla en cada tramo aun protegido: excepcion (KiUserExceptionDispatcher -> KytyExceptionHandler ->
// GpuResourceManager::HandleFault -> PageManager::ApplyDeferredAt, que gira en el cerrojo del granulo que el hilo de
// liberacion tiene cogido para esas mismas paginas: SpinLockTake) y el mismo VirtualProtect, pero en la falta. En el
// perfil: CopyGuestMemory+0x3be (el memcpy) 778 muestras, de las que solo ~230 son la copia en si (__NLG_Return2); el
// hilo de render pasa ~1.390 muestras en KiUserExceptionDispatcher (~0,2 ms/fot) y la unica pila completa que llega hasta
// quien fallo es este memcpy. Diferir una liberacion que el propio hilo necesita en la instruccion siguiente no ahorra
// nada: paga la marca, la cola, la senal, la excepcion y la espera al cerrojo, y el VirtualProtect igual.
//
// Correccion: es el camino de antes de KYTY_VP_RENDER (Protect + ClearDeferredAfterProtect en UpdateRegionWatchers),
// solo para las liberaciones de escritura que hace InvalidateMemory dentro de CopyGuestMemory, en el hilo de render.
// Mismas paginas, mismo estado, misma proteccion final; solo cambia QUIEN aplica la proteccion (este hilo, antes de
// escribir, en vez de la falta de este mismo hilo al escribir). Las liberaciones de lectura (KYTY_RAIZ_ASYNC_RELEASE) y
// las demas de escritura siguen diferidas como hoy.
//
// Medida: linea "[copia-libera]" cada 5 s (solo con el interruptor a 1 o en A/B): por modo, tramos escritos por
// CopyGuestMemory que pasaron por InvalidateMemory, us por tramo (InvalidateMemory + memcpy, faltas incluidas), y las
// liberaciones hechas al momento. Ademas [raiz] ASYNC RELEASE "fault" debe bajar en las ventanas encendidas.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

namespace CopiaLibera {

inline std::atomic<int>  g_modo {-1}; // -1 sin leer; 0 apagado; 1 encendido; 2 lo deciden las ventanas de KYTY_CONVAR_AB
inline std::atomic<int>* g_slot = nullptr;
// (Hilo que copia, dentro de la InvalidateMemory de CopyGuestMemory) liberaciones de escritura al momento.
inline thread_local bool t_ahora = false;

[[gnu::noinline]] inline int Leer() {
	const char* v    = std::getenv("KYTY_COPIA_LIBERA");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	int         modo = 0; // (apagado por defecto hasta medirlo)
	if (v != nullptr && v[0] == '1') modo = 1;
	else if (ab != nullptr && std::strstr(ab, "KYTY_COPIA_LIBERA_AB") != nullptr) modo = 2;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[copia-libera] KYTY_COPIA_LIBERA: %s (copia lineal en la CPU: liberacion de escritura al momento, sin "
		            "falta en su memcpy)\n",
		            modo == 1 ? "encendido" : modo == 2 ? "lo deciden las ventanas de KYTY_CONVAR_AB" : "apagado (como antes)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}
[[nodiscard]] inline int Modo() {
	const int m = g_modo.load(std::memory_order_relaxed);
	return m < 0 ? Leer() : m;
}
[[nodiscard]] inline bool On() {
	const int m = Modo();
	if (m != 2) return m == 1;
	return AbInterruptores::Cached(g_slot, "KYTY_COPIA_LIBERA_AB") != 0;
}

// ---- medida (solo con modo != 0) ----
struct alignas(64) Lado {
	std::atomic<uint64_t> tramos {0}, ns {0}, liberados {0}, paginas {0};
};
inline Lado                  g_lado[2];
inline std::atomic<int64_t>  g_ultimo_ns {0};

// (pageManager.cpp) Una liberacion de escritura aplicada al momento por estar dentro del alcance.
inline void NotaLiberada(uint64_t paginas) {
	g_lado[1].liberados.fetch_add(1, std::memory_order_relaxed);
	g_lado[1].paginas.fetch_add(paginas, std::memory_order_relaxed);
}

inline void Imprimir(int64_t ahora_ns) {
	int64_t ultimo = g_ultimo_ns.load(std::memory_order_relaxed);
	if (ultimo == 0) {
		g_ultimo_ns.compare_exchange_strong(ultimo, ahora_ns, std::memory_order_relaxed);
		return;
	}
	if (ahora_ns - ultimo < 5'000'000'000LL) return;
	if (!g_ultimo_ns.compare_exchange_strong(ultimo, ahora_ns, std::memory_order_relaxed)) return;
	uint64_t t[2], n[2], l, p;
	for (int i = 0; i < 2; ++i) {
		t[i] = g_lado[i].tramos.exchange(0, std::memory_order_relaxed);
		n[i] = g_lado[i].ns.exchange(0, std::memory_order_relaxed);
	}
	l = g_lado[1].liberados.exchange(0, std::memory_order_relaxed);
	p = g_lado[1].paginas.exchange(0, std::memory_order_relaxed);
	const double s = static_cast<double>(ahora_ns - ultimo) / 1e9;
	std::printf("[copia-libera] %.1f s, ahora %s: | 0 (diferida, como antes) tramos %llu, %.2f us/tramo, %.3f ms/s | 1 (al "
	            "momento) tramos %llu, %.2f us/tramo, %.3f ms/s, liberaciones al momento %llu (%llu paginas)\n",
	            s, On() ? "1" : "0", static_cast<unsigned long long>(t[0]), t[0] ? static_cast<double>(n[0]) / 1e3 / t[0] : 0.0,
	            static_cast<double>(n[0]) / 1e6 / s, static_cast<unsigned long long>(t[1]),
	            t[1] ? static_cast<double>(n[1]) / 1e3 / t[1] : 0.0, static_cast<double>(n[1]) / 1e6 / s,
	            static_cast<unsigned long long>(l), static_cast<unsigned long long>(p));
	// (A/B) Lo ahorrado en el hilo de render si estuviera siempre encendido: (us/tramo 0 - us/tramo 1) x tramos/s (los
	// dos lados juntos: el ritmo de tramos no depende del lado). ms/fot = este ms/s / los fps de la linea [fps].
	if (t[0] != 0 && t[1] != 0) {
		const double us0 = static_cast<double>(n[0]) / 1e3 / t[0], us1 = static_cast<double>(n[1]) / 1e3 / t[1];
		std::printf("[copia-libera] AHORRO hilo de render: %.3f ms/s (%.2f - %.2f us/tramo x %.0f tramos/s); a 55 fps %.3f ms/fot\n",
		            (us0 - us1) * static_cast<double>(t[0] + t[1]) / s / 1e3, us0, us1, static_cast<double>(t[0] + t[1]) / s,
		            (us0 - us1) * static_cast<double>(t[0] + t[1]) / s / 1e3 / 55.0);
	}
	std::fflush(stdout);
}

// (BufferCache::CopyGuestMemory) Un tramo que pasa por InvalidateMemory y luego el memcpy: el alcance pone t_ahora si
// el interruptor esta encendido (en esta ventana) y, con modo != 0, mide el tramo entero (InvalidateMemory + memcpy).
struct Tramo {
	int                                   lado = -1; // -1: sin medir (modo 0)
	bool                                  antes = false;
	std::chrono::steady_clock::time_point t0;
	Tramo() {
		if (Modo() == 0) return;
		lado  = On() ? 1 : 0;
		antes = t_ahora;
		t_ahora = lado == 1;
		t0      = std::chrono::steady_clock::now();
	}
	// (Tras InvalidateMemory: lo que venga despues, el memcpy, ya no esta dentro.)
	void FinLiberar() {
		if (lado >= 0) t_ahora = antes;
	}
	~Tramo() {
		if (lado < 0) return;
		t_ahora       = antes;
		const auto t1 = std::chrono::steady_clock::now();
		g_lado[lado].tramos.fetch_add(1, std::memory_order_relaxed);
		g_lado[lado].ns.fetch_add(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count()),
		                          std::memory_order_relaxed);
		Imprimir(std::chrono::duration_cast<std::chrono::nanoseconds>(t1.time_since_epoch()).count());
	}
	Tramo(const Tramo&)            = delete;
	Tramo& operator=(const Tramo&) = delete;
};

} // namespace CopiaLibera
