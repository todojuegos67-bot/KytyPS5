#pragma once
// (cola-viva, 03-12) KYTY_COLA_VIVA=1 (APAGADO por defecto): un worker ocioso del juego empieza un trabajo recien encolado
// en ~1 us en vez de tras la siesta del emulador (50-300 us, hasta 5 ms en la de ocio). Solo en las esperas del EMULADOR
// (WaitForWork / SpinBackoff de demonsSoulsIdle.cpp); el codigo del juego no se toca y la memoria del juego solo se lee.
//
// Por que (Ghidra 12.2, eboot 01.007.000; log 20261203-090300-329, [audio-hueco] 2284 ms en la llegada al Penetrador):
//   NCATaskQueue::ProcessJobArray (0x8ce740) encola su ayudante "NCATaskQueue::ProcessJob" (0x8cee50, con 0x834c40) y
//   espera su contador en 0x834ce0 -> 0x8351b0 (r8b = 1). Si el ayudante no ha acabado, 0x839d80 suspende la fibra de
//   la mezcla en el array de afinidad; con la bandera 8 (0x83c1e0: +0x128 = 1 << idx) solo la reanuda ESE worker
//   (0x83b880). Si ese worker coge ResourceFactory::ProcessLoadingThreadLoop (0x8ab340, gira mientras haya cargas) la
//   mezcla se para toda la carga (en las 6 muestras del hueco un worker estaba en 0x8ab5dd..0x8ab5e8 y los demas
//   dormian en SleepMicro exe+0x1ad6cd0 y en la espera de ocio exe+0x149d740). En la PS5 los workers giran y el ayudante
//   empieza al momento, asi la mezcla casi nunca llega a suspenderse; aqui duermen, y la mezcla acaba su parte antes.
//
// Encendido: antes de dormir, el worker mira las colas del planificador (q[0x2ee6550] + 8; +0xf08 grupos desde +0xf10,
// 0x9220 cada uno; 15 colas por grupo de 0x820, fondo +0x10 y cima +0x18: hay trabajo si fondo > cima, como lee
// 0x83b880). Si hay, no duerme (vuelve a mirar al momento) y despierta a los dormidos largos de ocio. Si no, UN worker a
// la vez (el guardian) gira con pause mirando las colas hasta KYTY_COLA_VIVA_US (200) antes de su siesta normal; los
// demas duermen como siempre. Coste: como mucho un hilo girando con pause mientras haya workers ociosos.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <x86intrin.h>

namespace ColaViva {

inline std::atomic<uint64_t> g_q_addr {0};    // eboot + 0x2ee6550 (lo pone la instalacion de demonsSoulsIdle.cpp)
inline std::atomic<uint32_t> g_guardian {0};  // 1: un worker gira mirando las colas
inline uint64_t              g_giro_tsc = 0;  // KYTY_COLA_VIVA_US en ticks
inline std::atomic<uint64_t> g_vistos {0}, g_al_girar {0}, g_giros {0}; // contadores (los lee [audio-hueco])

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_COLA_VIVA");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

// Al instalar (antes de que corran los workers): direccion de q y el giro en ticks (tps: ticks del TSC por us).
inline void Preparar(uint64_t eboot_base, uint64_t tps) noexcept {
	if (!On()) return;
	uint32_t    us = 200;
	const char* v  = std::getenv("KYTY_COLA_VIVA_US");
	if (v != nullptr && v[0] != '\0') us = static_cast<uint32_t>(std::strtoul(v, nullptr, 10));
	if (us > 5000) us = 5000;
	g_giro_tsc = tps * us;
	g_q_addr.store(eboot_base + 0x2ee6550, std::memory_order_release);
	std::printf("[cola-viva] KYTY_COLA_VIVA=1: un worker ocioso mira las colas del juego antes de dormir; uno a la vez gira "
	            "%u us con pause (TSC %llu ticks/us)\n",
	            us, static_cast<unsigned long long>(tps));
	std::fflush(stdout);
}

// Hay un trabajo en alguna cola (solo lecturas; la memoria del planificador es fija mientras corre el juego).
[[nodiscard]] inline bool HayTrabajo() noexcept {
	const uint64_t qa = g_q_addr.load(std::memory_order_relaxed);
	if (qa == 0) return false;
	const uint64_t q = *reinterpret_cast<const volatile uint64_t*>(qa);
	if (q == 0) return false;
	const uint64_t sch = *reinterpret_cast<const volatile uint64_t*>(q + 8);
	if (sch == 0) return false;
	const uint32_t ng     = *reinterpret_cast<const volatile uint32_t*>(sch + 0xf08);
	const uint64_t grupos = *reinterpret_cast<const volatile uint64_t*>(sch + 0xf10);
	if (grupos == 0) return false;
	for (uint32_t g = 0; g < ng && g < 8; ++g) {
		const uint64_t base = grupos + static_cast<uint64_t>(g) * 0x9220;
		for (uint32_t d = 0; d < 15; ++d) {
			const uint64_t c     = base + static_cast<uint64_t>(d) * 0x820;
			const int64_t  fondo = *reinterpret_cast<const volatile int64_t*>(c + 0x10);
			const int64_t  cima  = *reinterpret_cast<const volatile int64_t*>(c + 0x18);
			if (fondo > cima) return true;
		}
	}
	return false;
}

// Antes de la siesta de un worker ocioso. Devuelve true si hay trabajo (no dormir: volver a mirar). despertar: los
// dormidos largos de ocio.
template <class Despertar>
[[nodiscard]] inline bool AntesDeDormir(Despertar&& despertar) noexcept {
	if (HayTrabajo()) {
		g_vistos.fetch_add(1, std::memory_order_relaxed);
		despertar();
		return true;
	}
	uint32_t libre = 0;
	if (g_giro_tsc == 0 || !g_guardian.compare_exchange_strong(libre, 1, std::memory_order_acq_rel)) return false;
	g_giros.fetch_add(1, std::memory_order_relaxed);
	const uint64_t t0 = __rdtsc();
	bool           hay = false;
	while (__rdtsc() - t0 < g_giro_tsc) {
		for (int i = 0; i < 16; ++i) _mm_pause();
		if ((hay = HayTrabajo())) break;
	}
	g_guardian.store(0, std::memory_order_release);
	if (hay) {
		g_al_girar.fetch_add(1, std::memory_order_relaxed);
		despertar();
	}
	return hay;
}

} // namespace ColaViva
