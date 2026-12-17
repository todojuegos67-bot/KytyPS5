#pragma once
// Traído de todojuegos67-bot/kytyps5 (GPL-2), (pocas-cpus 11-30 + espera-giro + aparcar1 12-02), adaptado al fork.
// Esperas de cerrojo de giro que ceden de verdad, solo con 16 CPUs logicas o menos (las simuladas con KYTY_SIM_CPUS
// cuentan). Motivo (logs 20261129-203947-818 / 214451-775, 8 CPUs simuladas: paradas de 4.6-7.2 s): quien espera gira
// con _mm_pause o cede con SwitchToThread, que solo deja correr a otro hilo listo en la MISMA CPU; el dueno, quitado de la
// CPU dentro del cerrojo, no vuelve hasta el empujon anti-inanicion de Windows (~4 s). Aqui: 512 PAUSE, 64 cesiones y
// despues APARCA en la direccion del cerrojo (WaitOnAddress, plazo 1 ms) hasta que quien lo suelta lo despierta
// (WakeByAddressAll solo si hay alguien aparcado). Perfil 20261202-052536-635 (12 hilos): el render perdia ~0,46 ms/fot
// en Sleep(1) de estos cerrojos; aparcado despierta al soltarse. Nunca peor que antes: el plazo de 1 ms es el Sleep(1).
// Con 17+ CPUs nada cambia (en 32 hilos espera-giro empeoro): cada sitio hace lo de antes y soltar es una carga relajada.
// KYTY_ESPERA_DORMIR=0 lo apaga, =1 lo enciende con cualquier CPU; KYTY_APARCAR=0: Sleep(1) en vez de aparcar.
// Solo cerrojos del emulador (gestor de paginas, TrackingSpinLock); no toca los del weave ni nada por draw.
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

#include "local/sim-cpus.h"

namespace EsperaGiro {
// CPUs logicas que ve el proceso (las simuladas si KYTY_SIM_CPUS).
[[nodiscard]] inline unsigned Cpus() noexcept {
	const unsigned real = std::thread::hardware_concurrency();
	return SimCpus::Logical(real != 0 ? real : 1);
}
[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_ESPERA_DORMIR");
		if (v != nullptr && v[0] == '0') return false;
		if (v != nullptr && v[0] == '1') return true;
		return Cpus() <= 16;
	}();
	return on;
}
[[nodiscard]] inline bool AparcarActivo() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_APARCAR");
		return v == nullptr || v[0] != '0';
	}();
	return on;
}
inline std::atomic<uint64_t> g_dormidas {0};
inline std::atomic<uint64_t> g_aparcadas {0};
// Definidas en pageManager.cpp (Windows: WaitOnAddress / WakeByAddressAll de KernelBase; si no: false / nada).
bool AparcarEn(volatile void* addr, const void* compare, size_t size) noexcept; // espera <= 1 ms mientras *addr == compare
void DespertarEn(void* addr) noexcept;

inline void Paso(uint32_t& vuelta) noexcept {
	++vuelta;
	if (vuelta < 512) {
		_mm_pause();
	} else if (vuelta < 512 + 64) {
		std::this_thread::yield();
	} else {
		g_dormidas.fetch_add(1, std::memory_order_relaxed);
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}
// Como Paso, pero pasadas las vueltas de giro y de cesion aparca en `flag` (tomado) hasta que lo suelten o 1 ms.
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
	std::memcpy(tomado, static_cast<const void*>(&flag), sizeof(std::atomic_flag));
	bool hecho = true;
	if (flag.test(std::memory_order_seq_cst)) {
		hecho = AparcarEn(static_cast<volatile void*>(&flag), tomado, sizeof(std::atomic_flag));
		if (hecho) g_aparcadas.fetch_add(1, std::memory_order_relaxed);
	}
	esperan.fetch_sub(1, std::memory_order_relaxed);
	if (!hecho) {
		g_dormidas.fetch_add(1, std::memory_order_relaxed);
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}
// Tras soltar `flag`: despierta a los aparcados, si los hay (sin nadie: una carga relajada; un despertar perdido cuesta
// el plazo de 1 ms, como antes).
inline void DespertarTras(std::atomic_flag& flag, const std::atomic<uint32_t>& esperan) noexcept {
	if (esperan.load(std::memory_order_relaxed) != 0) DespertarEn(static_cast<void*>(&flag));
}
} // namespace EsperaGiro
