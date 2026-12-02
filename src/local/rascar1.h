#pragma once
// (rascar1, 12-02) Dos lecturas de reloj del hilo de render que no hacen falta tantas veces. Perfil 20261202-065711-495
// (KYTY_SIM_CPUS=12, mapa e76932354, 79.676 muestras de 1 ms, ~17,7 ms/fot): RtlQueryPerformanceCounter 1,4 % propio.
//  - KYTY_TIMELINE_RALO: CommandScheduler::PopPendingOperations (cada draw y dispatch) leia el timeline de Vulkan
//    (getSemaphoreCounterValue: el driver lee QPC y toma su cerrojo) cada vez que la operacion diferida mas vieja estaba
//    entregada al driver y aun no terminada: [fps+] timeline_queries_render ~145.000/s (~2.500/fot);
//    MasterSemaphore::Refresh 459 muestras inclusivas (0,58 % = ~0,10 ms/fot), casi todas desde PopPendingOperations (453).
//    Ahora, si tras leerlo sigue sin terminar, las 15 llamadas siguientes de ese hilo no lo vuelven a leer: la operacion
//    (liberar recursos que la GPU ya no usa) se retira como mucho 16 draws/dispatches despues (~25 us). Nada espera a esa
//    cola: quien necesita que la GPU termine llama a Wait/IsFree+Refresh por su cuenta (no cambia).
//  - KYTY_SELLO_BDA: el sello de "uso real" de los bufferes leidos por punteros (BDA-RETIRO: BdaRetiro::Usado en
//    EnsureBdaReadable por pagina retenida, y TouchBufferNow) leia steady_clock::now() (QPC) en cada uso aunque BDA-RETIRO
//    este apagado (por defecto): 160 muestras de QPC con EnsureBdaReadable de llamador en las 200 pilas mayores, mas las de
//    TouchBufferNow. Ahora el sello es el milisegundo del ultimo fotograma (BufferCache::RunGarbageCollector lo apunta,
//    mismo reloj steady_clock): solo lo leen la retirada (120 s de umbral) y la linea [buf-mem] (bda frio, 30 s). Con
//    KYTY_BDA_RETIRO=1 sigue el reloj exacto.
// Valor: encendido por defecto (rascar1-def, medido); =0 apagado. Dentro de KYTY_CONVAR_AB, "KYTY_TIMELINE_RALO_AB=1" /
// "KYTY_SELLO_BDA_AB=1" en una ventana lo encienden solo ahi (las bases como antes). Una linea [rascar1] al arrancar.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

namespace Rascar1 {

enum Cual : int { TimelineRalo = 0, SelloBda = 1, Cuantos = 2 };
inline constexpr const char* kEnv[Cuantos] = {"KYTY_TIMELINE_RALO", "KYTY_SELLO_BDA"};
inline constexpr const char* kAb[Cuantos]  = {"KYTY_TIMELINE_RALO_AB", "KYTY_SELLO_BDA_AB"};
inline std::atomic<int>      g_modo[Cuantos] {-1, -1}; // -1 sin leer; 0 apagado, 1 encendido, 2 lo deciden las ventanas
inline std::atomic<int>*     g_slot[Cuantos] {};

[[gnu::noinline]] inline int LeerModo(int cual) noexcept {
	const char* v    = std::getenv(kEnv[cual]);
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	// (rascar1-def, 12-02) Encendido por defecto: dos A/B con 12 hilos dieron CPU del render -0,13 y -0,15 ms/fot en los 4
	// ciclos, picos neutros. =0 lo apaga; dentro de KYTY_CONVAR_AB con su _AB lo deciden las ventanas (para volver a medir).
	int         modo = 1;
	if (v != nullptr && v[0] == '0') modo = 0;
	else if (ab != nullptr && std::strstr(ab, kAb[cual]) != nullptr) modo = 2;
	// (SELLO_BDA) Con la retirada de BDA-RETIRO encendida el sello decide que se borra: reloj exacto, como antes.
	if (cual == SelloBda) {
		const char* r = std::getenv("KYTY_BDA_RETIRO");
		if (r != nullptr && r[0] == '1') modo = 0;
	}
	int esperado = -1;
	if (g_modo[cual].compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[rascar1] %s: %s\n", kEnv[cual],
		            modo == 1   ? "encendido (por defecto)"
		            : modo == 2 ? "lo deciden las ventanas de KYTY_CONVAR_AB"
		                        : "apagado (=0)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}

[[nodiscard]] inline bool Activo(int cual) noexcept {
	int modo = g_modo[cual].load(std::memory_order_relaxed);
	if (modo < 0) modo = LeerModo(cual);
	if (modo != 2) return modo == 1;
	return AbInterruptores::Cached(g_slot[cual], kAb[cual]) != 0;
}

// (SELLO_BDA) Milisegundos de steady_clock del ultimo fotograma (0: aun ninguno).
inline std::atomic<int64_t> g_ms_fotograma {0};
[[nodiscard]] inline int64_t MsExacto() noexcept {
	return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
// Una vez por fotograma (BufferCache::RunGarbageCollector, hilo de render).
inline void AnotarFotograma() noexcept { g_ms_fotograma.store(MsExacto(), std::memory_order_relaxed); }
// El sello de uso de un bufer BDA: el del fotograma (encendido) o el reloj (apagado / sin fotograma aun).
[[nodiscard]] inline int64_t SelloMs() noexcept {
	if (Activo(SelloBda)) {
		const int64_t ms = g_ms_fotograma.load(std::memory_order_relaxed);
		if (ms != 0) return ms;
	}
	return MsExacto();
}

} // namespace Rascar1
