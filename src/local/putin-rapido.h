#pragma once
// (putin-rapido, 12-02) KYTY_PUTIN_RAPIDO (apagado por defecto hasta medirlo; =1 encendido; "KYTY_PUTIN_RAPIDO_AB=1" en una
// ventana de KYTY_CONVAR_AB lo enciende solo en esa ventana): el put-in de los bytes guardados de la GPU
// (NativePendingMergeOpenFast, crash-ba2b1f / raiz11) sin el trabajo escalar por palabra en las paginas cuya mascara es
// entera (los 4096 bytes escritos por la GPU).
//
// Por que (logs 20261202-065711-495 / 071702-593, [raiz] MERGE): 18.486 paginas/s iguales + 21.342 distintas,
// 8,27 M palabras/s por CAS (4,03 M CAS de 16 bytes): ~388 de 512 palabras cambian en cada pagina distinta, asi que el CAS
// ya se hace SOLO en las palabras que difieren y las paginas iguales ya se saltan (paso 1). Lo que sobraba: por cada
// palabra (512 por pagina, en el paso 1 y en el paso 2) se sacaba su byte de mascara, se construia la mascara de 8 bytes
// (NativeByteMask) y se mezclaba (old & ~m) | (kept & m), con ramas impredecibles. Con mascara entera eso es identico a
// comparar los bytes: paso 1 = memcmp de la pagina contra los guardados; paso 2 = comparar 4 palabras a la vez (AVX2,
// 32 bytes) y saltar los bloques iguales; en los demas, por cada par (16 bytes) el MISMO codigo de CAS de antes.
// Microbanco (Xeon 2,3 GHz, 76 % de palabras distintas): 3,6 -> 2,2 us por pagina distinta; pagina igual 0,7 -> 0,35 us.
//
// Correccion (palabra a palabra igual que antes): con mascara entera desired = kept y change = kept != old, lo mismo que
// daba la mezcla; los pares con las dos palabras distintas van por CAS de 16 bytes con expected = old, con una sola por
// CAS de 8 bytes de esa palabra, y un fallo cae en el mismo camino palabra a palabra (la escritura del juego gana), con
// las mismas marcas `ours`, `before`, putin-seguro y comprobacion despues. Las paginas con mascara parcial siguen por el
// camino de antes. La comparacion del paso 1 se hace con la pagina en solo lectura (nadie escribe), como antes.
//
// Medida: linea "[putin-rapido]" cada 5 s, por modo (0 antes / 1 rapido): paginas con mascara entera, paginas iguales
// saltadas, palabras comparadas y saltadas en bloques iguales, palabras por CAS, y us por pagina del trabajo en la pagina
// (comparar + CAS, sin VirtualProtect) y de la llamada entera (con VirtualProtect).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(__AVX2__)
#include <immintrin.h>
#endif

#include "local/ab-interruptores.h"

namespace PutinRapido {

// 0 apagado (como antes), 1 encendido, 2 lo deciden las ventanas de KYTY_CONVAR_AB.
[[nodiscard]] inline int Modo() noexcept {
	static const int modo = [] {
		const char* ab = std::getenv("KYTY_CONVAR_AB");
		const char* v  = std::getenv("KYTY_PUTIN_RAPIDO");
		const int   m  = (ab != nullptr && std::strstr(ab, "KYTY_PUTIN_RAPIDO_AB") != nullptr) ? 2 : (v != nullptr && v[0] == '1' ? 1 : 0);
		std::printf("[putin-rapido] KYTY_PUTIN_RAPIDO=%s: %s\n", v != nullptr ? v : "(sin poner, 0)",
		            m == 2   ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_PUTIN_RAPIDO_AB)"
		            : m == 1 ? "put-in de paginas con mascara entera por memcmp / bloques de 32 bytes, CAS solo en lo que difiere"
		                     : "apagado (como antes: mascara palabra a palabra)");
		std::fflush(stdout);
		return m;
	}();
	return modo;
}

[[nodiscard]] inline bool On() noexcept {
	const int m = Modo();
	if (m != 2) return m == 1;
	static std::atomic<int>* slot = nullptr;
	return AbInterruptores::Cached(slot, "KYTY_PUTIN_RAPIDO_AB") != 0;
}

// Si los 64 bits de mascara de los 4096 bytes estan todos puestos.
[[nodiscard]] inline bool MascaraEntera(const uint64_t* mask) noexcept {
	uint64_t full = ~uint64_t {0};
	for (int i = 0; i < 64; ++i) full &= mask[i];
	return full == ~uint64_t {0};
}

// Bits 0..3: cual de las 4 palabras de 8 bytes de `a` difiere de `b` (b sin alinear).
[[nodiscard]] inline uint32_t Distintas4(const uint64_t* a, const uint8_t* b) noexcept {
#if defined(__AVX2__)
	const __m256i x = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(a));
	const __m256i y = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(b));
	return ~static_cast<uint32_t>(_mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpeq_epi64(x, y)))) & 0xfu;
#else
	uint64_t v[4];
	std::memcpy(v, b, 32);
	return (a[0] != v[0] ? 1u : 0u) | (a[1] != v[1] ? 2u : 0u) | (a[2] != v[2] ? 4u : 0u) | (a[3] != v[3] ? 8u : 0u);
#endif
}

// [modo]: llamadas, paginas aplicadas, paginas con mascara entera, iguales saltadas, palabras comparadas en el paso 2,
// palabras saltadas en bloques iguales, palabras por CAS, ns en la pagina (comparar + CAS), ns de la llamada entera.
inline std::atomic<uint64_t> g_llamadas[2], g_paginas[2], g_enteras[2], g_iguales[2], g_comparadas[2], g_saltadas[2], g_cas[2],
    g_ns_pagina[2], g_ns_total[2];

inline void Informe() noexcept {
	using Clock = std::chrono::steady_clock;
	static std::atomic<int64_t> ultimo {0};
	const int64_t               ahora = Clock::now().time_since_epoch().count();
	int64_t                     antes = ultimo.load(std::memory_order_relaxed);
	if (antes == 0) {
		ultimo.compare_exchange_strong(antes, ahora);
		return;
	}
	if (ahora - antes < std::chrono::duration_cast<Clock::duration>(std::chrono::seconds(5)).count() ||
	    !ultimo.compare_exchange_strong(antes, ahora))
		return;
	const double seg = std::chrono::duration<double>(Clock::duration(ahora - antes)).count();
	uint64_t     ll[2], pg[2], en[2], ig[2], co[2], sa[2], ca[2], np[2], nt[2];
	for (int m = 0; m < 2; ++m) {
		ll[m] = g_llamadas[m].exchange(0, std::memory_order_relaxed);
		pg[m] = g_paginas[m].exchange(0, std::memory_order_relaxed);
		en[m] = g_enteras[m].exchange(0, std::memory_order_relaxed);
		ig[m] = g_iguales[m].exchange(0, std::memory_order_relaxed);
		co[m] = g_comparadas[m].exchange(0, std::memory_order_relaxed);
		sa[m] = g_saltadas[m].exchange(0, std::memory_order_relaxed);
		ca[m] = g_cas[m].exchange(0, std::memory_order_relaxed);
		np[m] = g_ns_pagina[m].exchange(0, std::memory_order_relaxed);
		nt[m] = g_ns_total[m].exchange(0, std::memory_order_relaxed);
	}
	const auto ps  = [&](uint64_t v) { return static_cast<double>(v) / seg; };
	const auto usp = [&](uint64_t ns, uint64_t n) { return n != 0 ? static_cast<double>(ns) / 1000.0 / static_cast<double>(n) : 0.0; };
	std::printf("[putin-rapido] %.1f s, ahora %s: | 0 (antes) llamadas %.0f/s, paginas %.0f/s (mascara entera %.0f/s, iguales "
	            "%.0f/s), palabras CAS %.0f/s, en la pagina %.2f us/pag (%.3f ms/s), llamada %.2f us/pag (%.3f ms/s) | 1 (rapido) "
	            "llamadas %.0f/s, paginas %.0f/s (mascara entera %.0f/s, iguales saltadas %.0f/s), palabras comparadas %.0f/s, "
	            "saltadas en bloques iguales %.0f/s, palabras CAS %.0f/s, en la pagina %.2f us/pag (%.3f ms/s), llamada %.2f "
	            "us/pag (%.3f ms/s)\n",
	            seg, On() ? "1" : "0", ps(ll[0]), ps(pg[0]), ps(en[0]), ps(ig[0]), ps(ca[0]), usp(np[0], pg[0]),
	            static_cast<double>(np[0]) / 1e6 / seg, usp(nt[0], pg[0]), static_cast<double>(nt[0]) / 1e6 / seg, ps(ll[1]),
	            ps(pg[1]), ps(en[1]), ps(ig[1]), ps(co[1]), ps(sa[1]), ps(ca[1]), usp(np[1], pg[1]),
	            static_cast<double>(np[1]) / 1e6 / seg, usp(nt[1], pg[1]), static_cast<double>(nt[1]) / 1e6 / seg);
	std::fflush(stdout);
}

[[nodiscard]] inline uint64_t Ns() noexcept {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

} // namespace PutinRapido
