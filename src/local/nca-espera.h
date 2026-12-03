#pragma once
// (nca-espera, 03-12) KYTY_NCA_ESPERA=1 (APAGADO por defecto): la espera de la mezcla de audio a su ayudante no deja la
// fibra de la mezcla clavada a un worker que luego se queda 2 s en otro trabajo largo.
//
// Ghidra 12.2 (eboot 01.007.000):
//   NCAJobSys::NCATaskQueue::ProcessJobArray (0x8ce740, trabajo con banderas 0x118 |= 9) recorre los grupos de tareas de
//   sonido (+0x40..+0x48, 0x18 cada uno); por grupo encola un ayudante "NCATaskQueue::ProcessJob" (0x8cee50) con
//   0x834c40 y contador, hace su parte (indice atomico +0x10) y espera al ayudante: 0x8ced3f `call 0x834ce0` (rdi =
//   q[0x2ee6550], rsi = &contador, edx = ecx = 0, r8d = 1) -> 0x8351b0 con r8b = 1: en un worker sin la bandera 2, AYUDA
//   (0x839d80): mete el trabajo en el array de afinidad de su grupo (+0x85e0/+0x8de0, condicion contador == 0) y cambia
//   de fibra (0x839b90 + 0x841fa0 -> sceFiberSwitch). Con la bandera 8 (0x83c1e0: +0x128 = 1 << indice del worker) la
//   fibra solo la reanuda ESE worker (0x83b880: `(+0x128 & 1 << idx) != 0`), y solo cuando vuelve a ChooseJobToRun.
//   Si ese worker coge entretanto ResourceFactory::ProcessLoadingThreadLoop (0x8ab340, un trabajo que gira mientras haya
//   cargas: 0x8ae390 sobre cada recurso, sale cuando +0xa0 == 0), la mezcla queda parada mientras dure la carga.
// Dato (log 20261203-090300-329, build 78a5ec3, [audio-hueco] 2284 ms a los 218,6 s, llegada al Penetrador, 4293
// lecturas APR / 691 MB): en las 6 muestras (44..2006 ms) un worker esta SIEMPRE en 0x8ab5dd..0x8ab5e8 (bucle de
// 0x8ab340 <- 0x83c47e), ProcessJobArray entregado con 11 grupos y nadie en codigo de sonido; el resto de workers
// duerme en las esperas del emulador (0x1ad6cd0 = SleepMicro, 0x149d740 = ocio) sin nada que puedan coger.
// En la PS5 los workers giran y el ayudante empieza en ~1 us (la mezcla casi nunca llega a esperar); aqui los workers
// ociosos duermen 50-300 us, asi que ProcessJobArray acaba su parte antes y se suspende en casi cada grupo.
//
// Correccion (nativa, sin tocar el codigo del juego mas que el destino de esa llamada): la espera de 0x8ced3f la hace el
// emulador en el propio hilo: despierta a los workers dormidos largos (ocio) para que el ayudante empiece ya, gira con
// pause KYTY_NCA_ESPERA_GIRO_US (30) y luego duerme a trozos de KYTY_NCA_ESPERA_DORMIR_US (20) hasta que el contador
// vale 0, y entonces llama a 0x834ce0 (lo encuentra cumplido: solo libera el contador, sin cambiar de fibra). Si en
// KYTY_NCA_ESPERA_MAX_US (5000) no acaba (ningun worker libre), llama a 0x834ce0 tal cual (la espera del juego de
// siempre): sin bloqueo posible. Solo lee el contador (carga = adquirir, como el `mov` del juego); no escribe nada.
// Apagado: no se parchea nada.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <x86intrin.h>

#include "common/abi.h"
#include "common/threads.h"

namespace NcaEspera {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_NCA_ESPERA");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

struct Cfg {
	uint32_t giro_us = 30, dormir_us = 20, max_us = 5000;
	uint64_t giro_tsc = 0, max_tsc = 0;
};
inline Cfg g_cfg;

using Original = KYTY_SYSV_ABI uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
inline Original g_original = nullptr;
// Despertar a los workers dormidos largos (ocio): lo pone demonsSoulsIdle.cpp (OcioTrabajadores::TrabajoCogido si hay).
inline void (*g_despertar)() = nullptr;

// Contadores (los lee [audio-hueco] y la linea [nca-espera] cada 10 s): esperas, ya acabadas al llegar, acabadas en la
// espera nativa, devueltas al juego por tiempo, us maximo.
inline std::atomic<uint64_t> g_esperas {0}, g_listas {0}, g_nativas {0}, g_al_juego {0}, g_max_us {0};

inline uint32_t EnvUs(const char* name, uint32_t def, uint32_t lo, uint32_t hi) noexcept {
	const char* v = std::getenv(name);
	if (v == nullptr || v[0] == '\0') return def;
	const unsigned long n = std::strtoul(v, nullptr, 10);
	return n < lo ? lo : n > hi ? hi : static_cast<uint32_t>(n);
}

// Al instalar (antes de que corran los hilos del juego).
inline void Preparar(Original original) noexcept {
	g_original      = original;
	g_cfg.giro_us   = EnvUs("KYTY_NCA_ESPERA_GIRO_US", 30, 0, 1000);
	g_cfg.dormir_us = EnvUs("KYTY_NCA_ESPERA_DORMIR_US", 20, 1, 1000);
	g_cfg.max_us    = EnvUs("KYTY_NCA_ESPERA_MAX_US", 5000, 100, 100000);
	const auto     t0 = std::chrono::steady_clock::now();
	const uint64_t c0 = __rdtsc();
	while (std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(20)) _mm_pause();
	const uint64_t c1 = __rdtsc();
	const double   s  = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
	const double   hz = s > 0 ? static_cast<double>(c1 - c0) / s : 0;
	g_cfg.giro_tsc    = static_cast<uint64_t>(hz * g_cfg.giro_us / 1e6);
	g_cfg.max_tsc     = static_cast<uint64_t>(hz * g_cfg.max_us / 1e6);
}

inline void Linea() noexcept {
	using Clock = std::chrono::steady_clock;
	static std::atomic<int64_t> ultimo {0};
	static uint64_t             prev[4] {};
	const int64_t               ahora = Clock::now().time_since_epoch().count();
	int64_t                     antes = ultimo.load(std::memory_order_relaxed);
	if (antes == 0) {
		ultimo.compare_exchange_strong(antes, ahora);
		return;
	}
	if (ahora - antes < std::chrono::duration_cast<Clock::duration>(std::chrono::seconds(10)).count() ||
	    !ultimo.compare_exchange_strong(antes, ahora))
		return;
	const uint64_t t[4] = {g_esperas.load(std::memory_order_relaxed), g_listas.load(std::memory_order_relaxed),
	                       g_nativas.load(std::memory_order_relaxed), g_al_juego.load(std::memory_order_relaxed)};
	std::printf("[nca-espera] 10 s: esperas de la mezcla a su ayudante %llu (ya acabadas %llu, en el emulador %llu, devueltas "
	            "al juego por pasar de %u us %llu); maxima %llu us\n",
	            static_cast<unsigned long long>(t[0] - prev[0]), static_cast<unsigned long long>(t[1] - prev[1]),
	            static_cast<unsigned long long>(t[2] - prev[2]), g_cfg.max_us, static_cast<unsigned long long>(t[3] - prev[3]),
	            static_cast<unsigned long long>(g_max_us.exchange(0, std::memory_order_relaxed)));
	std::fflush(stdout);
	for (int i = 0; i < 4; ++i) prev[i] = t[i];
}

// En lugar de `call 0x834ce0` en 0x8ced3f (mismos registros: q, &contador, 0, 0, 1).
inline uint64_t KYTY_SYSV_ABI Esperar(uint64_t q, uint64_t pcontador, uint64_t a2, uint64_t a3, uint64_t a4) {
	g_esperas.fetch_add(1, std::memory_order_relaxed);
	const uint64_t c = pcontador != 0 ? *reinterpret_cast<const volatile uint64_t*>(pcontador) : 0;
	if (c == 0) {
		g_listas.fetch_add(1, std::memory_order_relaxed);
		return g_original(q, pcontador, a2, a3, a4);
	}
	const auto* p     = reinterpret_cast<const std::atomic<int64_t>*>(c);
	const auto  hecho = [&] { return p->load(std::memory_order_acquire) == 0; };
	if (hecho()) {
		g_listas.fetch_add(1, std::memory_order_relaxed);
		return g_original(q, pcontador, a2, a3, a4);
	}
	// El ayudante esta encolado: que los workers dormidos largos lo vean ya.
	if (g_despertar != nullptr) g_despertar();
	const uint64_t t0 = __rdtsc();
	bool           ok = false;
	while (!(ok = hecho()) && __rdtsc() - t0 < g_cfg.giro_tsc) _mm_pause();
	while (!ok && __rdtsc() - t0 < g_cfg.max_tsc) {
		Common::Thread::SleepMicroWithoutSpinning(g_cfg.dormir_us);
		ok = hecho();
	}
	const uint64_t us = g_cfg.max_tsc != 0 ? (__rdtsc() - t0) * g_cfg.max_us / g_cfg.max_tsc : 0;
	uint64_t       mx = g_max_us.load(std::memory_order_relaxed);
	while (us > mx && !g_max_us.compare_exchange_weak(mx, us, std::memory_order_relaxed)) {}
	(ok ? g_nativas : g_al_juego).fetch_add(1, std::memory_order_relaxed);
	Linea();
	// Cumplido: 0x834ce0 solo libera el contador. Si no: la espera del juego de siempre.
	return g_original(q, pcontador, a2, a3, a4);
}

} // namespace NcaEspera
