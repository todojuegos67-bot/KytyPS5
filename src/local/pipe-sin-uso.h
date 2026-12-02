#pragma once
// (pipe-sin-uso, 12-02) KYTY_PIPE_SIN_USO=1 (A/B; apagado por defecto hasta medirlo en la fase de 16 GB): los pipelines de
// compute que la precarga hizo ANTES de jugar (Tiron6, PipelineCache::Tiron1WarmCompute / WarmPipelines) y que el juego
// no ha enlazado NUNCA en esta sesion, pasados KYTY_PIPE_SIN_USO_S segundos (por defecto 120) en el mapa actual, dejan
// la RAM del driver: su VkPipeline se destruye en un hilo aparte de prioridad minima (el hilo de render solo pone el
// puntero a null: cero coste en el fotograma). El objeto Pipeline sigue en el mapa con su `remake`: si el juego lo enlaza
// despues, BindPipelineHandle lo rehace como cualquier expulsado (contado aqui: cuantos, ms total y el mayor).
//
// Por que (datos): [ram-emu] log 20261202-122939 (64 GB): las arenas de 1 GiB del driver de NVIDIA (0x8a30000000,
// 0x9014000000, 0x8bab000000, 0x9055e20000; "desconocido (driver?)") suman 2.55 GB de los 4.9 GB del EMULADOR; crecen con
// los pipelines vivos ([drv-pipe] 6346 -> 8832: +480 MiB en las arenas = ~0.2 MiB por pipeline). En 16 GB (log
// 20261202-020139, comentario de tiron6-uso.h): 1779 recetas precreadas antes de jugar costaron +1162 MiB residentes
// (0.65 MiB cada una: driver + programa). Destruir pipelines SI devuelve esa RAM del driver (comentario de
// EvictIdlePipelines: 16 GB, seis mundos, pools del driver 2.01 -> 0.98 GB al barrer los mundos dejados).
// Arreglo previo que no llegaba: KYTY_RECURSOS_JUSTOS daba `remake` a los de la precarga solo si SceneTags::Generation()
// != 0 (KeepsRemake), y Tiron6 v2 los hace ANTES del primer mapa (generacion 0): ninguno era expulsable, ni al barrer
// los mundos dejados. Con este interruptor los de compute de la precarga llevan `remake` siempre que el barrido de
// mundos este activo (<= 20 GiB de RAM, SweepsWorldsLeft).
//
// Linea "[pipe-sin-uso]": al expulsar (mapa, cuantos, privado y residente del proceso antes/despues medidos por el hilo
// que destruye, ms de destruccion) y cada 30 s si alguno se rehizo (rehechos, ms total, el mayor).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

namespace PipeSinUso {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PIPE_SIN_USO");
		const bool  r = v != nullptr && v[0] == '1';
		std::printf("[pipe-sin-uso] KYTY_PIPE_SIN_USO=%d: %s\n", r ? 1 : 0,
		            r ? "pipelines de compute precreados y nunca enlazados fuera de la RAM del driver tras asentarse el mapa"
		              : "apagado (como antes)");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

// Segundos en el mapa actual antes de expulsar (min 30).
[[nodiscard]] inline int64_t Seconds() {
	static const int64_t s = [] {
		const char* v = std::getenv("KYTY_PIPE_SIN_USO_S");
		const long long n = v != nullptr && *v != '\0' ? std::atoll(v) : 120;
		return static_cast<int64_t>(n < 30 ? 30 : n);
	}();
	return s;
}

inline std::atomic<uint64_t> g_evicted {0};      // expulsados en total
inline std::atomic<uint64_t> g_remade {0};       // de ellos, rehechos al volver a enlazarse
inline std::atomic<uint64_t> g_remade_us {0};
inline std::atomic<uint64_t> g_remade_max_us {0};
inline std::atomic<int>      g_destroying {0}; // hilos que aun destruyen (~PipelineCache los espera)

// ~PipelineCache: espera (hasta 3 s) a que el hilo que destruye acabe antes de que el dispositivo se vaya.
inline void WaitDestroyers() {
	for (int i = 0; i < 300 && g_destroying.load(std::memory_order_acquire) != 0; ++i)
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
}

// BindPipelineHandle, hilo de render: uno de los expulsados por esto rehecho en `us`.
inline void NoteRemade(uint64_t us) {
	g_remade.fetch_add(1, std::memory_order_relaxed);
	g_remade_us.fetch_add(us, std::memory_order_relaxed);
	uint64_t prev = g_remade_max_us.load(std::memory_order_relaxed);
	while (us > prev && !g_remade_max_us.compare_exchange_weak(prev, us, std::memory_order_relaxed)) {
	}
}

// Cada 30 s como mucho (hilo de render, barato): la linea de rehechos si cambio.
inline void ReportRemakes() {
	static std::atomic<int64_t> last_ms {0};
	static uint64_t            last_remade = 0;
	const int64_t now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	if (now_ms - last_ms.load(std::memory_order_relaxed) < 30000) return;
	last_ms.store(now_ms, std::memory_order_relaxed);
	const uint64_t remade = g_remade.load(std::memory_order_relaxed);
	if (remade == last_remade) return;
	last_remade = remade;
	std::printf("[pipe-sin-uso] rehechos al volver a enlazarse: %llu de %llu expulsados, %.1f ms en total, el mayor %.2f ms\n",
	            static_cast<unsigned long long>(remade), static_cast<unsigned long long>(g_evicted.load(std::memory_order_relaxed)),
	            static_cast<double>(g_remade_us.load(std::memory_order_relaxed)) / 1000.0,
	            static_cast<double>(g_remade_max_us.load(std::memory_order_relaxed)) / 1000.0);
	std::fflush(stdout);
}

} // namespace PipeSinUso
