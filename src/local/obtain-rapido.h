#pragma once
// (obtain-rapido) BufferCache::ObtainBuffer, camino normal de lectura pequena (<= CACHING_PAGESIZE):
//  - antes: IsRegionGpuModified + IsRegionCpuModified en ObtainBuffer y OTRA VEZ IsRegionCpuModified en SynchronizeBuffer
//    (cada una recorre el tracker y toma el candado de su region). Ahora la segunda se omite si la primera salio limpia.
//    Mismo resultado (ver bufferCache.cpp). KYTY_OBTAIN_RAPIDO=0 la vuelve a hacer.
//  - Medida (siempre, muestreada 1 de cada 64 usos por hilo, ~2 relojes/64 usos): linea [obtain-rapido] cada 5 s con
//    usos/s, ns medios por uso de ObtainBuffer entero y consultas dobles evitadas/s.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace ObtainRapido {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_OBTAIN_RAPIDO");
		return v == nullptr || std::atoi(v) != 0;
	}();
	return on;
}

inline std::atomic<uint64_t> g_dobles {0}, g_muestras {0}, g_muestras_ns {0}, g_usos {0}, g_ultimo_ns {0};

[[nodiscard]] inline uint64_t AhoraNs() {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

inline void Informe(uint64_t ahora) {
	uint64_t ult = g_ultimo_ns.load(std::memory_order_relaxed);
	if (ult == 0) {
		g_ultimo_ns.compare_exchange_strong(ult, ahora);
		return;
	}
	if (ahora - ult < 5'000'000'000ull || !g_ultimo_ns.compare_exchange_strong(ult, ahora)) return;
	const double   s  = static_cast<double>(ahora - ult) / 1e9;
	const uint64_t m  = g_muestras.exchange(0), mns = g_muestras_ns.exchange(0);
	const uint64_t u  = g_usos.exchange(0), d = g_dobles.exchange(0);
	const double   ns = m != 0 ? static_cast<double>(mns) / static_cast<double>(m) : 0.0;
	std::printf("[obtain-rapido] %s %.1f s: usos %.0f/s, ObtainBuffer %.0f ns/uso (muestra 1/64) = %.2f ms/s | consulta CPU "
	            "doble evitada %.0f/s\n",
	            On() ? "ON" : "OFF (KYTY_OBTAIN_RAPIDO=0)", s, static_cast<double>(u) / s, ns,
	            ns * static_cast<double>(u) / s / 1e6, static_cast<double>(d) / s);
	std::fflush(stdout);
}

// En la cabeza de ObtainBuffer: cuenta y, 1 de cada 64 usos del hilo, mide el uso entero.
struct Muestra {
	uint64_t t0 = 0;
	Muestra() {
		thread_local uint32_t n = 0;
		if ((++n & 63u) == 0) {
			g_usos.fetch_add(64, std::memory_order_relaxed);
			t0 = AhoraNs();
		}
	}
	~Muestra() {
		if (t0 == 0) return;
		const uint64_t t1 = AhoraNs();
		g_muestras.fetch_add(1, std::memory_order_relaxed);
		g_muestras_ns.fetch_add(t1 - t0, std::memory_order_relaxed);
		Informe(t1);
	}
	Muestra(const Muestra&)            = delete;
	Muestra& operator=(const Muestra&) = delete;
};

} // namespace ObtainRapido
