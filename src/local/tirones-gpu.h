#pragma once
// (tirones-gpu, 12-05) KYTY_TIRONES_GPU (encendido por defecto; =0 como antes). Log 20261205-065259-540 (8e0949f, mina):
//   - 140.9 ms: el hilo de render espero 121.2 ms al grabador (Kyty.Record): "SLOW UpscalePass ParticleMvMeasure 120.2 ms"
//     = el pipeline del pase de vectores de particulas creado en el primer fotograma de juego. Arreglo: en un hilo aparte
//     (particle-mv.cpp EnsurePipeline); ese pase se salta hasta que este listo.
//   - 125.9 ms (jugando): "SLOW ObtainBufferForImage 69.8 ms ... map=69.8": el anillo de staging lleno (478 MB subidos en
//     el fotograma) y Map espera a la GPU. Aqui solo se cuenta (linea [tirones-gpu]): esperas de Map > 1 ms y la mayor.
// Linea "[tirones-gpu]" cada 5 s.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace TironesGpu {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_TIRONES_GPU");
		const bool  r = !(v != nullptr && v[0] == '0');
		std::printf("[tirones-gpu] KYTY_TIRONES_GPU=%d (pipeline del pase de particulas FG en hilo aparte; cuenta las esperas del "
		            "anillo de staging)\n", r ? 1 : 0);
		std::fflush(stdout);
		return r;
	}();
	return on;
}

inline std::atomic<int64_t>  g_pipe_us {-1};
inline std::atomic<uint64_t> g_pase_saltado {0};
inline std::atomic<uint64_t> g_map_esperas {0}, g_map_us {0}, g_map_max_us {0};
inline std::atomic<int64_t>  g_last_ns {0};

inline void NotePipelineAparte(int64_t us) noexcept { g_pipe_us.store(us, std::memory_order_relaxed); }
inline void NotePaseSaltado() noexcept { g_pase_saltado.fetch_add(1, std::memory_order_relaxed); }

inline void MaybeReport() noexcept {
	const int64_t now = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	int64_t       last = g_last_ns.load(std::memory_order_relaxed);
	if (last == 0) { g_last_ns.compare_exchange_strong(last, now); return; }
	if (now - last < 5'000'000'000ll || !g_last_ns.compare_exchange_strong(last, now)) return;
	const uint64_t n = g_map_esperas.exchange(0), us = g_map_us.exchange(0), mx = g_map_max_us.exchange(0);
	const uint64_t sk = g_pase_saltado.exchange(0);
	std::printf("[tirones-gpu] 5 s: pipeline particulas FG en hilo aparte %lld ms (fotogramas sin el pase mientras: %llu) | "
	            "anillo de staging lleno (Map > 1 ms): %llu esperas, %.1f ms, la mayor %.1f ms\n",
	            static_cast<long long>(g_pipe_us.load() / 1000), static_cast<unsigned long long>(sk),
	            static_cast<unsigned long long>(n), us / 1000.0, mx / 1000.0);
	std::fflush(stdout);
}

inline void NoteMap(uint64_t us) noexcept {
	if (us > 1000) {
		g_map_esperas.fetch_add(1, std::memory_order_relaxed);
		g_map_us.fetch_add(us, std::memory_order_relaxed);
		uint64_t m = g_map_max_us.load(std::memory_order_relaxed);
		while (us > m && !g_map_max_us.compare_exchange_weak(m, us)) {}
	}
	MaybeReport();
}

} // namespace TironesGpu
