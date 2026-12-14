#pragma once
// (envio-junto, 12-14) KYTY_ENVIO_JUNTO=1 (apagado por defecto; KYTY_LIGERA=1 ya no lo enciende; "KYTY_ENVIO_JUNTO_AB=1" en una
// ventana de KYTY_CONVAR_AB). Logs 20261214-024958-726 (ciclos 3-4) / 033251-232, zona ligera: ~49 vkQueueSubmit por
// fotograma, GPU parada ~1.4 ms de 10, de ellos ~0.53 ms huecos del driver entre entregas (63 huecos).
// Que cambia: el grabador (Kyty.Record) que va retrasado (el siguiente trozo ya esta publicado) y con la GPU aun
// ocupada con lo entregado antes NO llama a vkQueueSubmit por cada entrega: guarda hasta 8 entregas seguidas y las da en
// UNA llamada vkQueueSubmit con un VkSubmitInfo por entrega (cada una con sus mismas esperas, señales, buffers y orden).
// Por la especificacion de Vulkan eso es lo mismo que N llamadas seguidas en la misma cola (orden de envio = orden de
// los lotes dentro de la llamada); solo hay menos llamadas al driver / al kernel (WDDM) y menos huecos.
// Nada se ve antes de tiempo ni con otro orden: el contador de entregas hechas (WaitDeferredSubmits), m_driver_tick y
// las notas de la caja negra se ponen al entregar de verdad. Se entrega todo lo guardado: al acabar el ultimo trozo
// publicado (antes de marcarlo hecho: un Drain siempre lo ve entregado), antes de cualquier otro paquete diferido
// (Begin de un buffer reutilizado, copias de lectura, destrucciones, copias indirectas, otra entrega ajena), antes de
// esperar a Kyty.Upload, si la GPU ya acabo lo entregado (no se la deja sin trabajo), con 8 lotes o con 1 ms guardado.
// No toca la generacion de fotogramas ni la presentacion.
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

namespace EnvioJunto {

inline std::atomic<int>  g_modo {-1}; // -1 sin leer; 0 apagado; 1 encendido; 2 lo deciden las ventanas de KYTY_CONVAR_AB
inline std::atomic<int>* g_slot = nullptr;

[[gnu::noinline]] inline int Leer() {
	const char* v    = std::getenv("KYTY_ENVIO_JUNTO");
	const char* l    = std::getenv("KYTY_LIGERA");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	int         modo = 0;
	if (v != nullptr && v[0] == '1') modo = 1;
	else if (v != nullptr && v[0] == '0') modo = 0;
	else if (ab != nullptr && std::strstr(ab, "KYTY_ENVIO_JUNTO_AB") != nullptr) modo = 2;
	// (corte-verifica, 12-14) KYTY_LIGERA ya NO lo enciende: log 20261214-043608-963, 1.00 entregas por llamada en todos
	// los informes (lo guardado se entrega antes del siguiente paquete diferido en el 76 %, al acabar los trozos en el
	// 16 %, con la GPU libre en el 8 %; nunca 8 lotes ni 1 ms): ninguna llamada ahorrada y un vkGetSemaphoreCounterValue
	// mas por entrega. Solo con KYTY_ENVIO_JUNTO=1 explicito (medida).
	(void)l;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[envio-junto] KYTY_ENVIO_JUNTO: %s\n",
		            modo == 1   ? "encendido (entregas seguidas del grabador en una sola vkQueueSubmit, mismo orden)"
		            : modo == 2 ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_ENVIO_JUNTO_AB)"
		                        : "apagado (una vkQueueSubmit por entrega, como antes)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}
[[nodiscard]] inline bool On() {
	int m = g_modo.load(std::memory_order_relaxed);
	if (m < 0) m = Leer();
	if (m != 2) return m == 1;
	return AbInterruptores::Cached(g_slot, "KYTY_ENVIO_JUNTO_AB") != 0;
}

// Medida (cada 5 s, linea [envio-junto]): entregas, llamadas vkQueueSubmit, y por que se entrego lo guardado.
struct Cuentas {
	std::atomic<uint64_t> entregas {0}, llamadas {0}, fin_trozo {0}, otro_paquete {0}, gpu_libre {0}, lleno {0}, tiempo {0},
	    subida {0};
};
inline Cuentas g_c;

} // namespace EnvioJunto
