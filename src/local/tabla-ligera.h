#pragma once
// (tabla-ligera, 12-02) KYTY_TABLA_LIGERA=1 (ENCENDIDO por defecto desde el A/B 20261202-192506-486, =0 lo apaga; KYTY_TABLA_LIGERA_AB=1 en una ventana de KYTY_CONVAR_AB
// lo enciende solo en ella): en la forma plana de TableEvaluate, cada tramo se localiza y se lee sin los ganchos de
// diagnostico por tramo (render-desglose, medir-lotes, trust1/draw1, port-r) cuando ninguno esta encendido en esa
// evaluacion: se mira una vez por evaluacion, no ~20 veces (una por tramo, ~140.000 tramos/fot quieto).
// Perfil 20261202-122939-017 + mapa 5498d4f2a: read_light (<lambda_79>, 0x14106e3a0) 4604 muestras propias, todas
// sobrecarga: prologo con estado de excepciones, la guarda de Techo::On() (static con TLS: 0x143d9e6d8 y gs:0x58, 530
// en +0x49), la de TrustedDepth::t_capture (thread_local con inicializacion: 480 en +0xa4), PortR; locate (<lambda_77>,
// 0x14106ddf0) 8751, de ellas ~800 en la misma guarda de Techo y en medir-lotes. Mismas lecturas, mismas direcciones y
// mismas palabras: cambia solo por donde pasa el codigo. Apagado (=0): como antes.
#include "local/ab-interruptores.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace TablaLigera {

inline std::atomic<int>  g_modo {-1};
inline std::atomic<int>* g_slot = nullptr;

[[gnu::noinline, gnu::cold]] inline int Leer() {
	const char* v    = std::getenv("KYTY_TABLA_LIGERA");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	// (12-02, A/B 20261202-192506-486, 7 ciclos quieto, 12 hilos: los dos juntos -1.23 ms/fot de render, 6/6 ciclos,
	// p99 -1.62, max -1.55) Encendido por defecto; =0 lo apaga; KYTY_*_AB en KYTY_CONVAR_AB sigue alternandolo.
	int         modo = 1;
	if (ab != nullptr && std::strstr(ab, "KYTY_TABLA_LIGERA_AB") != nullptr) modo = 2;
	if (v != nullptr && v[0] == '0') modo = 0;
	else if (v != nullptr && v[0] == '1') modo = 1;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[tabla-ligera] KYTY_TABLA_LIGERA: %s\n",
		            modo == 1   ? "encendido (lecturas de tabla sin ganchos de diagnostico por tramo)"
		            : modo == 2 ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_TABLA_LIGERA_AB=1)"
		                        : "apagado (como antes)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}

[[nodiscard, gnu::always_inline]] inline bool On() {
	int modo = g_modo.load(std::memory_order_relaxed);
	if (modo < 0) [[unlikely]]
		modo = Leer();
	if (modo != 2) return modo == 1;
	return AbInterruptores::Cached(g_slot, "KYTY_TABLA_LIGERA_AB") != 0;
}

} // namespace TablaLigera
