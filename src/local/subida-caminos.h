#pragma once
// (subida-caminos, 12-02, diagnostico; apagado salvo KYTY_RAM_DIAG=1 o KYTY_SUBIDA_DIAG=1) Por que la copia del trabajador de
// subida va a ~3,5 GB/s en el fotograma de entrada al mundo (log 20261202-071702-593: 580 MB, upload_busy 132,7 ms, 143 guard
// stops, 158 piezas dispersas; TIRON8 da 13-27 GB/s dentro de sus ventanas el resto del tiempo) y el hilo de render espera
// 81,5 ms en StreamBuffer::Map de la imagen de 180 MiB (0x3dda00000, 360 capas: el anillo de 768 MiB da la vuelta y espera a
// las entregas que esperan a esas copias).
// Separa el tiempo del trabajador por camino (async-upload.h):
//   t8  TIRON8: ventanas (NativeWindowRun) - total, de ello copiando (los 8 hilos dentro) y el resto: la puerta de
//       protecciones y abrir/cerrar las paginas sin acceso; y por residencia de la memoria del juego ANTES de copiar
//       (K32QueryWorkingSetEx, 64 muestras por ventana de 8 MiB): <10 % en RAM, 10-90 %, >=90 %. Paginas fuera de RAM =
//       fallos de pagina (cero o de disco) dentro de la copia: si el camino lento es el <10 %, la causa es esa.
//   pool  copias del CopyPool (lo que TIRON8 no toma: tramos de <1 MiB o con huecos).
//   dir   copias pequenas en el propio trabajador (<1 MiB por tanda).
//   gr    NativeGuardedRead tras un guard stop (una pieza: la puerta tomada sola).
//   cero  piezas sin memoria (huecos de un pool dispersos): memset.
//   prot  protecciones, llamadas (ReadMappedOrZero...).
// Linea "[subida-caminos]" cada 5 s (por segundo: MB, ms y GB/s de cada camino) y "[subida-lenta]" (las 24 primeras) por
// cada ventana o tanda de 4 MiB o mas a menos de 4 GB/s: direccion, MiB, ms, GB/s, % en RAM antes, unix_ms (para cuadrarla
// con la linea SLOW Frame). Apagado: una carga relajada de una linea propia por tanda/ventana; nada del hilo de render.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace Libs::LibKernel::Memory {
double NativeResidentShare(const void* guest, uint64_t size, uint32_t samples); // (kernel/memory.h)
} // namespace Libs::LibKernel::Memory

namespace SubidaCaminos {

struct alignas(64) Linea {
	std::atomic<int8_t> on {-1}; // -1 sin leer
};
inline Linea g_linea;

[[gnu::noinline]] inline bool Leer() {
	const auto set = [](const char* name) {
		const char* v = std::getenv(name);
		return v != nullptr && v[0] != '\0' && v[0] != '0';
	};
	const bool on       = set("KYTY_SUBIDA_DIAG") || set("KYTY_RAM_DIAG");
	int8_t     expected = -1;
	if (g_linea.on.compare_exchange_strong(expected, on ? 1 : 0, std::memory_order_relaxed)) {
		std::printf("[subida-caminos] %s\n", on ? "ON (KYTY_RAM_DIAG / KYTY_SUBIDA_DIAG): tiempo del trabajador de subida por camino y "
		                                          "residencia antes de copiar; lineas [subida-caminos] cada 5 s y [subida-lenta]"
		                                        : "off");
		std::fflush(stdout);
		return on;
	}
	return expected > 0;
}
[[nodiscard, gnu::always_inline]] inline bool On() {
	const int8_t v = g_linea.on.load(std::memory_order_relaxed);
	if (v >= 0) [[likely]]
		return v != 0;
	return Leer();
}

enum Camino : uint32_t { T8Baja, T8Media, T8Alta, Pool, Directo, Guarded, Cero, Prot, Caminos };
inline constexpr const char* Nombres[Caminos] = {"t8<10%RAM", "t8 10-90%", "t8>=90%", "pool", "dir", "gr", "cero", "prot"};
struct alignas(64) Contador {
	std::atomic<uint64_t> n {0}, bytes {0}, us {0};
};
inline Contador g_c[Caminos];
inline std::atomic<uint64_t> g_t8_copia_us {0}; // de las ventanas: dentro, los hilos copiando (el resto: puerta y protecciones)

[[nodiscard]] inline uint64_t Ahora() {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}
inline void Sumar(Camino c, uint64_t bytes, uint64_t us) {
	g_c[c].n.fetch_add(1, std::memory_order_relaxed);
	g_c[c].bytes.fetch_add(bytes, std::memory_order_relaxed);
	g_c[c].us.fetch_add(us, std::memory_order_relaxed);
}
[[nodiscard]] inline Camino PorResidencia(double share) {
	return share < 0.0 ? T8Alta : share < 0.10 ? T8Baja : share < 0.90 ? T8Media : T8Alta;
}
// Una ventana o tanda lenta (>= 4 MiB a < 4 GB/s): las 24 primeras.
inline void Lenta(const char* camino, uint64_t guest, uint64_t bytes, uint64_t us, double share, uint64_t copia_us) {
	if (bytes < (uint64_t {4} << 20u) || us == 0 || static_cast<double>(bytes) / 1e3 / static_cast<double>(us) >= 4.0) return;
	static std::atomic<uint32_t> dichas {0};
	if (dichas.fetch_add(1, std::memory_order_relaxed) >= 24) return;
	const auto unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
	std::printf("[subida-lenta] %s 0x%llx %.1f MiB en %.2f ms (%.2f GB/s; copiando %.2f ms) en RAM antes %.0f%% unix_ms=%lld\n", camino,
	            static_cast<unsigned long long>(guest), static_cast<double>(bytes) / 1048576.0, static_cast<double>(us) / 1e3,
	            static_cast<double>(bytes) / 1e3 / static_cast<double>(us), static_cast<double>(copia_us) / 1e3,
	            share < 0.0 ? -1.0 : share * 100.0, static_cast<long long>(unix_ms));
	std::fflush(stdout);
}
// Trabajador de subida: la linea cada 5 s (si hubo algo).
inline void Informe() {
	using Clock = std::chrono::steady_clock;
	static Clock::time_point last = Clock::now();
	static uint64_t          prev[Caminos][3] {};
	static uint64_t          prev_copia = 0;
	const auto               now  = Clock::now();
	if (now - last < std::chrono::seconds(5)) return;
	const double secs = std::chrono::duration<double>(now - last).count();
	char         text[1024];
	int          at    = 0;
	uint64_t     total = 0;
	for (uint32_t c = 0; c < Caminos; ++c) {
		const uint64_t cur[3] {g_c[c].n.load(), g_c[c].bytes.load(), g_c[c].us.load()};
		const double   mb = static_cast<double>(cur[1] - prev[c][1]) / 1e6 / secs, ms = static_cast<double>(cur[2] - prev[c][2]) / 1e3 / secs;
		total += cur[0] - prev[c][0];
		if (cur[0] != prev[c][0] && at < static_cast<int>(sizeof(text)) - 96)
			at += std::snprintf(text + at, sizeof(text) - static_cast<size_t>(at), " | %s %.1f/s %.1f MB/s %.1f ms/s %.2f GB/s", Nombres[c],
			                    static_cast<double>(cur[0] - prev[c][0]) / secs, mb, ms, ms > 0.0 ? mb / ms : 0.0);
		for (int i = 0; i < 3; ++i) prev[c][i] = cur[i];
	}
	const uint64_t copia = g_t8_copia_us.load();
	if (total != 0) {
		std::printf("[subida-caminos] (%.1f s)%s | t8 copiando %.1f ms/s (el resto de las ventanas: puerta + protecciones)\n", secs, text,
		            static_cast<double>(copia - prev_copia) / 1e3 / secs);
		std::fflush(stdout);
	}
	prev_copia = copia;
	last       = now;
}

} // namespace SubidaCaminos
