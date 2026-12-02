#pragma once
// (diag-barato, 12-02) Las comprobaciones de diagnostico del hilo de render con todo apagado: una carga relajada de una
// linea de cache que solo se escribe al arrancar. Perfil 20261202-065711-495 (KYTY_SIM_CPUS=12, mapa e76932354, 79.676
// muestras de 1 ms, ~17,7 ms/fot) con todos los diagnosticos apagados: MedirFases::Mark 493 muestras, LiveCensus::Scope
// 590 + ~Scope 222, Mdraw::Mode 233 (217 en UNA instruccion: la carga de g_mode), RenderStatsOn 198, Render5Flags 173.
// Causa, en el mapa: (1) comparticion falsa: Mdraw::g_mode (0x2a212c8) en la misma linea de cache que
// BdaDirtyRegions::g_generation (0x2a212c0, lo escriben otros hilos al ensuciar paginas); el estatico de
// MedirFases::On (0x4182590) en la de Tiron1::g_native_store_skipped / g_store_us / g_native_kept y RetardoAb::g_hits_*;
// Render5Flags::g_cached (0x2a595e8) junto a PortR::g_rec_mutex (0x2a595f0). Cada escritura de otro nucleo invalida la
// linea y la siguiente comprobacion del hilo de render es un fallo de cache (~100 ns). (2) Estaticos con guarda
// (RenderStatsOn, Wanted, MedirFases::On): cada llamada lee la epoca de TLS de la guarda. (3) Funciones no en linea
// (Mark, Mode, Scope) aunque apagadas solo comprueban una bandera.
// Aqui: las banderas en una linea propia (alignas 64, escrita una vez), la comprobacion en linea y el trabajo real
// (encendido) fuera de linea. Mismos valores, misma lectura perezosa (en el primer uso) y las mismas lineas en el log.
//
// (reloj-tsc) LiveCounters::ScopedUs (BufferSyncUs, RegionSyncUs, DrawUs, ... de la linea SLOW Frame) leia
// steady_clock::now() = QueryPerformanceCounter dos veces por ambito (RtlQueryPerformanceCounter 1,4 % propio del hilo de
// render; EnsureBdaReadable/SynchronizeRegionRequest entre sus llamadores principales). Con TSC invariante (CPUID
// 0x80000007 EDX bit 8; QPC de Windows lee el mismo TSC) un ambito lee __rdtsc() y convierte a microsegundos con la
// frecuencia medida contra steady_clock en el primer segundo de uso (hasta entonces, steady_clock como antes): mismos
// microsegundos (truncados por ambito, como duration_cast). KYTY_RELOJ_TSC=0: steady_clock siempre (como antes).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <cpuid.h>
#include <x86intrin.h>
#endif

namespace DiagBarato {

// Solo lectura tras el arranque: nada mas comparte su linea.
struct alignas(64) Flags {
	std::atomic<int8_t>  medir_fases {-1};   // MedirFases::On (KYTY_MEDIR_FASES); -1 sin leer
	std::atomic<int8_t>  render_stats {-1};  // LiveCensus::RenderStatsOn (KYTY_RENDER_STATS, KYTY_TECHO)
	std::atomic<int8_t>  census_wanted {-1}; // LiveCensus::Wanted
	std::atomic<int8_t>  reloj_tsc {-1};     // ScopedUs: -1 sin leer, 0 steady_clock, 1 calibrando, 2 TSC
	std::atomic<int32_t> mdraw {-1};         // LiveCensus::Mdraw (KYTY_MDRAW_STATS / KYTY_MDRAW_SKIP)
	std::atomic<double>  us_per_tick {0.0};  // reloj-tsc: microsegundos por tick de TSC
};
static_assert(sizeof(Flags) == 64, "diag-barato: una linea de cache");
inline Flags g_flags;

// --- reloj-tsc ---
// La calibracion (solo hasta tenerla; escrita por quien la consiga): su propia linea.
struct alignas(64) Calibracion {
	std::atomic<int>     estado {0}; // 0 sin primer sello, 1 escribiendo, 2 primer sello, 3 hecha
	std::atomic<int64_t> ns0 {0};
	std::atomic<uint64_t> tsc0 {0};
};
inline Calibracion g_cal;
constexpr int64_t kCalibrarNs = 1000000000; // 1 s entre los dos sellos: error < 1e-5 con sellos de < 1 us

[[nodiscard]] inline int64_t SteadyNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

[[nodiscard]] inline bool TscInvariante() noexcept {
#ifdef _MSC_VER
	int r[4] {};
	__cpuid(r, 0x80000000);
	if (static_cast<unsigned>(r[0]) < 0x80000007u) return false;
	__cpuid(r, 0x80000007);
	return (static_cast<unsigned>(r[3]) & (1u << 8u)) != 0;
#else
	unsigned a = 0, b = 0, c = 0, d = 0;
	if (__get_cpuid_max(0x80000000u, nullptr) < 0x80000007u) return false;
	__get_cpuid(0x80000007u, &a, &b, &c, &d);
	return (d & (1u << 8u)) != 0;
#endif
}

[[gnu::noinline]] inline int LeerRelojTsc() noexcept {
	const char* v    = std::getenv("KYTY_RELOJ_TSC");
	const bool  off  = v != nullptr && v[0] == '0';
	const bool  inv  = TscInvariante();
	const int   modo = off || !inv ? 0 : 1;
	int8_t      esperado = -1;
	if (g_flags.reloj_tsc.compare_exchange_strong(esperado, static_cast<int8_t>(modo), std::memory_order_relaxed)) {
		std::printf("[diag-barato] ScopedUs: %s\n", modo == 1 ? "TSC (se calibra contra steady_clock en el primer segundo)"
		                                            : off     ? "steady_clock (KYTY_RELOJ_TSC=0, como antes)"
		                                                      : "steady_clock (TSC no invariante)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}

// Un sello (steady_clock, TSC) leidos juntos: sin expropiacion en medio (si la hubo, false y se intenta en otro ambito).
[[nodiscard]] inline bool Sello(int64_t& ns, uint64_t& tsc) noexcept {
	const uint64_t a = __rdtsc();
	ns               = SteadyNs();
	const uint64_t b = __rdtsc();
	if (b < a || b - a > 20000) return false; // (> ~5 us: interrumpido)
	tsc = a + (b - a) / 2;
	return true;
}

// Mientras no hay calibracion: en el destructor de cada ScopedUs que uso steady_clock.
[[gnu::noinline]] inline void Calibrar() noexcept {
	int e = g_cal.estado.load(std::memory_order_acquire);
	if (e == 1 || e == 3) return;
	int64_t  ns  = 0;
	uint64_t tsc = 0;
	if (e == 0) {
		if (!Sello(ns, tsc)) return;
		if (!g_cal.estado.compare_exchange_strong(e, 1, std::memory_order_acquire)) return;
		g_cal.ns0.store(ns, std::memory_order_relaxed);
		g_cal.tsc0.store(tsc, std::memory_order_relaxed);
		g_cal.estado.store(2, std::memory_order_release);
		return;
	}
	// e == 2
	const int64_t ns0 = g_cal.ns0.load(std::memory_order_relaxed);
	if (SteadyNs() - ns0 < kCalibrarNs) return;
	if (!Sello(ns, tsc)) return;
	const uint64_t tsc0 = g_cal.tsc0.load(std::memory_order_relaxed);
	if (!g_cal.estado.compare_exchange_strong(e, 1, std::memory_order_acquire)) return;
	if (tsc <= tsc0 || ns <= ns0) { // (imposible con TSC invariante: se queda en steady_clock)
		g_cal.estado.store(3, std::memory_order_release);
		g_flags.reloj_tsc.store(0, std::memory_order_relaxed);
		return;
	}
	const double us = static_cast<double>(ns - ns0) / 1000.0 / static_cast<double>(tsc - tsc0);
	g_flags.us_per_tick.store(us, std::memory_order_relaxed);
	g_cal.estado.store(3, std::memory_order_release);
	g_flags.reloj_tsc.store(2, std::memory_order_release);
	std::printf("[diag-barato] ScopedUs: TSC calibrado, %.1f MHz\n", 1.0 / us);
	std::fflush(stdout);
}

// Al abrir un ScopedUs: true = TSC (start en ticks), false = steady_clock (start en ns).
[[gnu::always_inline]] inline bool RelojTsc() noexcept {
	const int8_t m = g_flags.reloj_tsc.load(std::memory_order_acquire);
	return m == 2;
}
[[gnu::always_inline]] inline bool RelojCalibrando() noexcept {
	int8_t m = g_flags.reloj_tsc.load(std::memory_order_relaxed);
	if (m < 0) m = static_cast<int8_t>(LeerRelojTsc());
	return m == 1;
}

} // namespace DiagBarato
