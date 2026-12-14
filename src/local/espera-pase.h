#pragma once
// (espera-pase, 12-13) Traduccion paralela (KYTY_SPECULATE=4 / KYTY_PAR_RENDER): el hilo de render no se queda con la
// cola entera de una DCB por ir por delante de la pasada de estado.
//
// CAUSA (log 20261213-184729-429, ventanas KYTY_PAR_RENDER_AB=1): el render baja 3.45 ms de CPU por fotograma pero el
// fotograma solo 0.81 ms. El fotograma lo limita el tiempo de PARED del hilo de render (ocupado 15.40 + parado esperando
// al juego 2.3 = 17.7 ms; GPU ocupada 4.0 ms/fot: no limita; flips sin suelo de vblank). En la region paralela el render
// pasa 11.71 ms/fot: commit 2.27 + huecos 1.27 + esperas a los trabajadores 1.87 + "rest" 5.03 ms = traduccion por el
// camino normal. Speculation::CommitReady: cuando el render llega a un trozo que la pasada de estado (UN hilo, en serie)
// aun no ha cortado, take() no sabe donde acaba ese trozo y marca la DCB entera como tomada (m_taken_chunk = UINT32_MAX):
// el render traduce TODA la cola de la DCB a velocidad de un hilo y los trabajadores no tocan nada de ella. Pasa justo
// cuando el render va al dia con el juego (acaba de llegar la DCB: idle 2.3 ms/fot), ~1.4 veces por fotograma.
// ARREGLO (KYTY_PAR_ESPERA_PASE=1, o en una ventana de KYTY_CONVAR_AB; APAGADO por defecto): en ese caso, si la pasada
// esta en esta misma DCB (o es la siguiente que pasara), el render espera a que corte ese trozo (como mucho
// KYTY_PAR_ESPERA_PASE_US, 1000 us por defecto, una vez por llamada) y sigue por el camino de siempre: trozo ya cortado ->
// lo traduce un trabajador o el render SOLO ese trozo (fin conocido) y los siguientes vuelven a los hilos. Mismo orden,
// mismas comprobaciones de commit (SameState/SamePosition), mismo resultado; no toca la generacion de fotogramas.
// (12-13b) CORREGIDO: la condicion pedia entry->pass == m_pass, pero la pasada solo lo pone al empujar su PRIMER trozo; con
// la DCB recien llegada (render al dia con el juego) aun no hay ninguno -> nunca casaba (log 20261213-195854-823: colas
// enteras 1.08/fot, esperas 0.00). Ahora espera si la pasada esta en esta DCB o la siguiente que empezara es esta (tambien
// tras resincronizar: pasada atras o rota en una DCB que el render ya hizo). Linea nueva [espera-pase] por que no estaba
// cortado, y [fuera-region] (tiempo del hilo de render fuera de la region paralela por tipo de envio y Done).
// Medida: linea [espera-pase] con cada informe de la especulacion (colas enteras al render, ms normales en la region,
// esperas a la pasada, cortes llegados a tiempo y plazos agotados), con el arreglo puesto o no.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

namespace EsperaPase {

// 0 apagado, 1 encendido, 3 lo deciden las ventanas de KYTY_CONVAR_AB.
inline std::atomic<int>  g_modo {-1};
inline std::atomic<int>* g_slot = nullptr;
[[gnu::noinline]] inline int Leer() {
	const char* v    = std::getenv("KYTY_PAR_ESPERA_PASE");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	int         modo = 0;
	if (ab != nullptr && std::strstr(ab, "KYTY_PAR_ESPERA_PASE") != nullptr) modo = 3;
	else if (v != nullptr && v[0] == '1') modo = 1;
	else if (v == nullptr) { // (velo2) Con KYTY_CORTE_PAR, encendido por defecto (plazo corto: PlazoNs); =0 lo quita.
		// (adelanta) Y en el modo 4 solo (KYTY_PAR_RENDER=N): COLA ENTERA 1.04/fot en el log 20261214-055251-490.
		const char* par = std::getenv("KYTY_CORTE_PAR");
		const char* pr  = std::getenv("KYTY_PAR_RENDER");
		if ((par != nullptr && par[0] == '1') || (pr != nullptr && std::strtol(pr, nullptr, 10) > 0)) modo = 1;
	}
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[espera-pase] KYTY_PAR_ESPERA_PASE: %s\n",
		            modo == 0   ? "0 (como antes: el render traduce la cola entera de la DCB si va por delante de la pasada)"
		            : modo == 1 ? "1 (el render espera a que la pasada corte el trozo, y sigue en paralelo)"
		                        : "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_PAR_ESPERA_PASE=1)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}
[[nodiscard]] inline bool On() {
	int modo = g_modo.load(std::memory_order_relaxed);
	if (modo < 0) modo = Leer();
	if (modo != 3) return modo == 1;
	return AbInterruptores::Cached(g_slot, "KYTY_PAR_ESPERA_PASE") != 0;
}
[[nodiscard]] inline int64_t PlazoNs() {
	static const int64_t ns = [] {
		const char* v = std::getenv("KYTY_PAR_ESPERA_PASE_US");
		const long  k = v != nullptr ? std::strtol(v, nullptr, 10) : 0;
		// (velo2) Con KYTY_CORTE_PAR, 300 us por defecto: con la pasada dedicada casi siempre corta antes; si no, el
		// render no pierde mas de 0.3 ms antes de traducir la cola el mismo.
		const char* par = std::getenv("KYTY_CORTE_PAR");
		const char* pr  = std::getenv("KYTY_PAR_RENDER"); // (adelanta: pasada dedicada tambien en el modo 4 solo)
		const long  def = (par != nullptr && par[0] == '1') || (pr != nullptr && std::strtol(pr, nullptr, 10) > 0) ? 300 : 1000;
		return static_cast<int64_t>(k > 0 && k <= 20000 ? k : def) * 1000;
	}();
	return ns;
}

} // namespace EsperaPase
