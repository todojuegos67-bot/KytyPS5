#pragma once
// (gpu-recorte, 12-14) KYTY_GPU_RECORTE=1 (apagado por defecto; KYTY_LIGERA=1 lo enciende; "KYTY_GPU_RECORTE_AB=1" en una
// ventana de KYTY_CONVAR_AB lo enciende solo en esa ventana).
//
// Que quita: la barrera ALL_COMMANDS -> ALL_COMMANDS (memoria lectura/escritura -> lectura/escritura) que el emulador
// graba en cada corte de lote del hilo de render (CommandScheduler::CompleteDispatch cada 32..256 dispatches y
// CompleteDraws cada 256..2048 draws) justo antes de entregar el buffer. El juego no tiene ninguna barrera ahi: el corte
// lo decide el emulador (para dar trabajo pronto a la GPU), y la barrera hace que NADA del lote siguiente empiece hasta
// que el anterior se vacia entero (el propio comentario del codigo: "lets no part of the next batch begin before this
// one drains"; ~8 us de GPU parada por corte, medido alli, mas el solape perdido).
//
// Por que es redundante (especificacion de Vulkan): en una misma cola el orden de envio es el orden de grabacion; partir
// la secuencia en dos buffers/entregas no crea ningun hazard nuevo, y todas las dependencias que el emulador traduce del
// juego (EmitGlobalBarrier de los partial flush / eventos de cache / RELEASE_MEM, la barrera de fin de cadena de compute
// ShaderAccessBarrier, las de las tiradas de copias, las transiciones de imagen) siguen grabadas en el mismo sitio de la
// secuencia. Lo pendiente del buffer se sigue vaciando antes de entregarlo (CommandBuffer::Handle: la barrera de fin de
// cadena de compute y la de la tirada de copias). Quien espera al lote desde la CPU u otra cola lo hace por la senal del
// semaforo de linea de tiempo de la entrega, cuyo primer ambito son TODOS los comandos anteriores con toda su memoria
// disponible: no depende de esta barrera. Prueba practica: los trozos que traducen los trabajadores (t_recorder,
// corte-par: ~49 trozos por fotograma) nunca llevaron esta barrera (CompleteDispatch/CompleteDraws vuelven antes) y se
// ven bien; tampoco la llevan los cortes por cull-flush ni por FlushedDeferred.
// No toca: barreras de imagen, de copias, de subidas, globales del juego, generacion de fotogramas ni presentacion.
// Medida: linea "[gpu-recorte]" cada 5 s: cortes de lote por fotograma (dispatch / draw) y barreras quitadas.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

namespace GpuRecorte {

inline std::atomic<int>  g_modo {-1}; // -1 sin leer; 0 apagado; 1 encendido; 2 ventanas de KYTY_CONVAR_AB
inline std::atomic<int>* g_slot = nullptr;

[[gnu::noinline]] inline int Leer() {
	const char* v    = std::getenv("KYTY_GPU_RECORTE");
	const char* l    = std::getenv("KYTY_LIGERA");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	int         modo = 0;
	if (v != nullptr && v[0] == '1') modo = 1;
	else if (v != nullptr && v[0] == '0') modo = 0;
	else if (ab != nullptr && std::strstr(ab, "KYTY_GPU_RECORTE_AB") != nullptr) modo = 2;
	else if (l != nullptr && l[0] == '1') modo = 1;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[gpu-recorte] KYTY_GPU_RECORTE: %s\n",
		            modo == 1   ? "encendido (sin la barrera ALL->ALL del emulador en cada corte de lote)"
		            : modo == 2 ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_GPU_RECORTE_AB)"
		                        : "apagado (barrera ALL->ALL en cada corte de lote, como antes)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}
[[nodiscard]] inline bool On() {
	int m = g_modo.load(std::memory_order_relaxed);
	if (m < 0) m = Leer();
	if (m != 2) return m == 1;
	return AbInterruptores::Cached(g_slot, "KYTY_GPU_RECORTE_AB") != 0;
}

struct Cuentas {
	std::atomic<uint64_t> cortes_dispatch {0}, cortes_draw {0}, quitadas {0};
};
inline Cuentas              g_c;
inline std::atomic<int64_t> g_informe_ns {0};

// Un corte de lote (solo el hilo de render). `quitada`: sin la barrera.
inline void Nota(bool dispatch, bool quitada, uint64_t flips) {
	(dispatch ? g_c.cortes_dispatch : g_c.cortes_draw).fetch_add(1, std::memory_order_relaxed);
	if (quitada) g_c.quitadas.fetch_add(1, std::memory_order_relaxed);
	static uint64_t flips0 = 0;
	const int64_t now = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	int64_t       prev = g_informe_ns.load(std::memory_order_relaxed);
	if (prev == 0) {
		g_informe_ns.store(now, std::memory_order_relaxed);
		flips0 = flips;
		return;
	}
	if (now - prev < 5'000'000'000LL) return;
	g_informe_ns.store(now, std::memory_order_relaxed);
	const uint64_t fot = flips > flips0 ? flips - flips0 : 0;
	flips0             = flips;
	const uint64_t d = g_c.cortes_dispatch.exchange(0), w = g_c.cortes_draw.exchange(0), q = g_c.quitadas.exchange(0);
	const double   f = fot != 0 ? static_cast<double>(fot) : 1.0;
	std::printf("[gpu-recorte] %s 5 s, %llu fot: cortes de lote %.2f/fot (dispatch %.2f, draw %.2f), barreras ALL->ALL quitadas "
	            "%.2f/fot (~8 us de GPU parada cada una, medido en commandScheduler.cpp)\n",
	            On() ? "ENCENDIDO" : "apagado", static_cast<unsigned long long>(fot), static_cast<double>(d + w) / f,
	            static_cast<double>(d) / f, static_cast<double>(w) / f, static_cast<double>(q) / f);
	std::fflush(stdout);
}

} // namespace GpuRecorte
