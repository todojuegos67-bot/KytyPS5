#pragma once
// (espera-giro) Esperas activas de cerrojos que ceden de verdad, solo con PocasCpus::Activo() (16 CPUs o menos;
// KYTY_ESPERA_DORMIR=0 lo apaga). Paradas de 4.6-7.2 s con 8 CPUs simuladas: el render (HIGHEST) gasta CPU durante la
// parada y las faltas del hilo de envio tardan ~1 ms. Inversion de prioridad: quien espera gira con _mm_pause o cede con
// SwitchToThread / this_thread::yield, que solo dejan correr a otro hilo listo en la MISMA CPU (yield: de igual o mayor
// prioridad); el dueno, quitado de la CPU dentro del cerrojo, no vuelve hasta el empujon anti-inanicion de Windows (~4 s).
// Aqui: 512 PAUSE, 64 cesiones y despues Sleep(1) hasta el cerrojo. Inactivo: cada sitio hace lo de antes.
// (aparcar1, 12-02) Los dos cerrojos de la coherencia (el de cada 64 KiB del gestor de paginas, SpinLockTake, y
// TrackingSpinLock: cache de texturas y regiones) ya no duermen Sleep(1) sino que APARCAN en la direccion del cerrojo
// (WaitOnAddress, plazo 1 ms) y quien lo suelta los despierta (WakeByAddressAll solo si hay alguien aparcado). Perfil
// 20261202-052536-635 (12 hilos simulados, build e955a9835): el hilo de render pasa el 2,75 % del tiempo en
// NtDelayExecution (~0,46 ms/fot) y TODO sale de esos dos cerrojos (UpdatePageWatchersForRegion<1,0> 327 muestras,
// TrackingSpinLock::lock <- IsSampledImageCurrent 301, IsRegionGpuModified 107, SpinLockTake <- ApplyDeferredAt 106 /
// UpdateRegionWatchers 100, IsRegionCpuModified 39); [raiz] PROTECT COST: render 6/fot 0,21-0,33 ms, hilos del juego
// 47/fot 4,1-4,5 ms esperando ese cerrojo. Sleep(1) dura >= 1 ms aunque el dueno suelte a los pocos us; aparcado, el
// que espera despierta al soltarse (y deja la CPU al dueno igual que dormido: la inversion de prioridad sigue resuelta).
// Nunca peor que antes: el plazo de 1 ms es el mismo Sleep(1) si un despertar se pierde. KYTY_APARCAR=0 lo apaga (Sleep(1)
// como antes); "KYTY_APARCAR_AB=1" en una ventana de KYTY_CONVAR_AB lo enciende solo ahi (las bases duermen como antes).
// Solo actua con EsperaGiro::On() (16 CPUs o menos): con mas CPUs nadie aparca y soltar es una carga relajada.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <thread>
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <immintrin.h>
#endif

#include "local/ab-interruptores.h"
#include "local/pocas-cpus.h"

// (cerrojo-emu, 12-07) KYTY_ESPERAS: el tiempo que un hilo del juego (el que llama a sceAgcSuspendPoint) pasa dormido o
// aparcado en estos cerrojos del emulador sale en "[esperas]"/"[pico-causa]" como "cerrojo-emu" (antes caia en
// "expulsado/cerrojo-sin-gancho"). Sin KYTY_ESPERAS: un if de un bool estatico. Definido en f0-measure.cpp.
namespace F0Measure {
int64_t CerrojoInicio() noexcept;          // 0 si no se mide en este hilo
void    CerrojoFin(int64_t t0) noexcept;
} // namespace F0Measure

namespace EsperaGiro {
[[nodiscard]] inline bool On() noexcept {
	static const bool on = PocasCpus::Activo();
	return on;
}
inline std::atomic<uint64_t> g_dormidas {0};
inline std::atomic<uint64_t> g_aparcadas {0}; // (aparcar1) esperas aparcadas en la direccion del cerrojo
// (aparcar1) Definidas en pageManager.cpp (Windows: WaitOnAddress / WakeByAddressAll de KernelBase; otro sistema o sin
// ellas: AparcarEn devuelve false y se duerme 1 ms como antes).
bool AparcarEn(volatile void* addr, const void* compare, size_t size) noexcept; // espera <= 1 ms mientras *addr == compare
void DespertarEn(void* addr) noexcept;
// (aparcar1) 1 aparcar, 0 Sleep(1) como antes.
[[nodiscard]] inline bool AparcarActivo() noexcept {
	static const int modo = [] {
		const char* v = std::getenv("KYTY_APARCAR");
		if (v != nullptr && v[0] == '0') return 0;
		const char* ab = std::getenv("KYTY_CONVAR_AB");
		if (ab != nullptr && std::strstr(ab, "KYTY_APARCAR_AB") != nullptr) return 2; // lo deciden las ventanas
		return 1;
	}();
	if (modo != 2) return modo == 1;
	static std::atomic<int>* slot = nullptr;
	return AbInterruptores::Cached(slot, "KYTY_APARCAR_AB") != 0;
}
inline void Paso(uint32_t& vuelta) noexcept {
	++vuelta;
	if (vuelta < 512) {
		_mm_pause();
	} else if (vuelta < 512 + 64) {
		std::this_thread::yield();
	} else {
		g_dormidas.fetch_add(1, std::memory_order_relaxed);
		const int64_t t0 = F0Measure::CerrojoInicio();
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		if (t0 != 0) F0Measure::CerrojoFin(t0);
	}
}
// (aparcar1) Como Paso, pero pasadas las vueltas de giro y de cesion aparca en `flag` (un cerrojo atomic_flag tomado)
// hasta que su dueno lo suelte (DespertarTras) o 1 ms. `esperan`: aparcados en este cerrojo (o en su familia), lo que
// mira quien suelta.
inline void PasoCerrojo(uint32_t& vuelta, std::atomic_flag& flag, std::atomic<uint32_t>& esperan) noexcept {
	if (vuelta + 1 < 512 + 64 || !AparcarActivo()) {
		Paso(vuelta);
		return;
	}
	++vuelta;
	static_assert(sizeof(std::atomic_flag) == 1 || sizeof(std::atomic_flag) == 2 || sizeof(std::atomic_flag) == 4 ||
	              sizeof(std::atomic_flag) == 8);
	esperan.fetch_add(1, std::memory_order_seq_cst);
	alignas(8) unsigned char tomado[8] {};
	std::memcpy(tomado, static_cast<const void*>(&flag), sizeof(std::atomic_flag)); // (su valor tomado: se compara al aparcar)
	bool hecho = true;
	const int64_t t0 = F0Measure::CerrojoInicio();
	if (flag.test(std::memory_order_seq_cst)) {
		hecho = AparcarEn(static_cast<volatile void*>(&flag), tomado, sizeof(std::atomic_flag));
		if (hecho) g_aparcadas.fetch_add(1, std::memory_order_relaxed);
	}
	esperan.fetch_sub(1, std::memory_order_relaxed);
	if (!hecho) { // (sin WaitOnAddress: como antes)
		g_dormidas.fetch_add(1, std::memory_order_relaxed);
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	if (t0 != 0) F0Measure::CerrojoFin(t0);
}
// (aparcar1) Tras soltar `flag` (clear): despierta a los aparcados, si los hay. Sin nadie aparcado: una carga relajada.
// (Una carga adelantada al clear puede perder un despertar: el aparcado espera entonces su plazo, 1 ms, como antes.)
inline void DespertarTras(std::atomic_flag& flag, const std::atomic<uint32_t>& esperan) noexcept {
	if (esperan.load(std::memory_order_relaxed) != 0) DespertarEn(static_cast<void*>(&flag));
}
} // namespace EsperaGiro
