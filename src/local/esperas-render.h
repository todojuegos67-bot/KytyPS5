#pragma once
// (esperas-render, 12-08) Esperas del hilo de render (tiempo PARADO esperando, no trabajando) por tipo, y el calentado
// de los pipelines del arranque (KYTY_WARM_ARRANQUE, encendido por defecto; =0 como antes).
//
// Censo del log 20261208-212937-050 (build 22aee5e; lineas SLOW Frame, [async-compute], [sparse-hilo] y las pilas del
// render de [tiron-pila]):
//   - Retenciones de dispatches de compute cuyo pipeline aun compila (RenderExecutor::DispatchDirect ->
//     PipelineCache::TryCreateComputePipelineAsync(Block)): 113 en el arranque = 196.3 ms (titulo; tiron de 662 ms: 83
//     muestras del render en DispatchDirect), 5 = 11.2 ms en la primera carga, 11 = 20.8 ms en Boletaria. La mayor
//     espera del render de la partida. En el log 20261208-100008-253: 107 = 76.9 ms y 15 = 29.4 ms, igual.
//   - Causa: el calentado por escenas (scene-tags.h) solo hace los pipelines de los MAPAS; los del titulo, menus y la
//     primera pantalla de carga (escena None) "los hace el juego donde los necesita" (pipelineCache.cpp RunWarmup), y
//     el pipeline de compute que falta lo espera el hilo de render dispatch a dispatch, en serie (114 compilados en los
//     trabajadores en 114 ms, pero el render espera cada uno antes de pedir el siguiente). Ademas no se apuntaban: la
//     generacion de escenas empieza en 0 y BindPipelineHandle tomaba 0 como "ya apuntado".
//   - Arreglo: lo que se liga antes del primer mapa se apunta en la pseudo-escena "arranque" (SceneTags::Boot); en la
//     siguiente sesion el hilo de calentado traduce PRIMERO solo esos shaders (cientos, no los 12.6K) y hace esos
//     pipelines en paralelo (16 hilos) antes del titulo; despues sigue con todo lo demas como antes. El juego, al llegar,
//     los encuentra hechos (m_compute_pipelines / m_graphics_pipelines por la misma clave que el calentado por escenas).
//     La primera sesion con esta version solo apunta (sin cambio); desde la segunda: 0 retenciones en el arranque.
//
// Linea "[esperas-render]" cada 5 s (solo si hubo alguna espera): ms de espera del render en esos 5 s y desde el inicio,
// por tipo: compute (retenciones + espera de presupuesto), subidas (Drain del trabajador de subida), gpu (valla),
// lectura de vuelta, descarga sincrona, compilacion en el render, grabador (Kyty.Record), pipelines de draw (espera de
// presupuesto), ligados dispersos (SparseFlushPendingBinds). Y el arranque: pipelines calentados antes del titulo y las
// retenciones de compute antes del primer mapa (antes, log 212937: 196.3 ms en 113).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace EsperasRender {

[[nodiscard]] inline bool WarmArranqueOn() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_WARM_ARRANQUE");
		const bool  r = !(v != nullptr && v[0] == '0');
		std::printf("[esperas-render] KYTY_WARM_ARRANQUE=%d: pipelines del titulo/menus/primera carga %s (=0 como antes: los "
		            "hace el render al usarlos)\n",
		            r ? 1 : 0, r ? "calentados antes del titulo (apuntados en la sesion anterior)" : "NO calentados");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

// Retenciones de compute (dispatch esperando su pipeline), en total y antes del primer mapa (escena None).
inline std::atomic<uint64_t> g_compute_us {0}, g_compute_n {0}, g_compute_boot_us {0}, g_compute_boot_n {0};
// Espera del render a que el hilo de ligados dispersos envie lo encolado (sparseImage.cpp).
inline std::atomic<uint64_t> g_sparse_us {0};
// Calentado del arranque: 0 sin hacer, 1 hecho, 2 nada apuntado aun (primera sesion), 3 apagado.
inline std::atomic<int>      g_arranque_estado {0};
inline std::atomic<uint64_t> g_arranque_hechos {0}, g_arranque_recetas {0}, g_arranque_ms {0};

// Hilo de render (LiveControl::Flip). `waits_ns`: LiveCensus::g_waits_ns (gpu, lectura, descarga, compilacion, grabador);
// `upload_us`: Raiz::g_up_wait_us; `draw_us`: LiveCounters AsyncDrawWaitUs.
inline void Report(const int64_t* waits_ns, uint64_t upload_us, uint64_t draw_us) {
	constexpr int Tipos = 9;
	static const char* const nombres[Tipos] = {"compute", "subidas", "gpu", "lectura", "descarga", "compilacion",
	                                           "grabador", "draw-pipeline", "dispersos"};
	static auto     last = std::chrono::steady_clock::now();
	static uint64_t prev[Tipos] {};
	const auto      now = std::chrono::steady_clock::now();
	if (now - last < std::chrono::seconds(5)) return;
	const double secs = std::chrono::duration<double>(now - last).count();
	last              = now;
	const uint64_t cur[Tipos] = {g_compute_us.load(std::memory_order_relaxed),
	                             upload_us,
	                             static_cast<uint64_t>(waits_ns[0] / 1000),
	                             static_cast<uint64_t>(waits_ns[1] / 1000),
	                             static_cast<uint64_t>(waits_ns[2] / 1000),
	                             static_cast<uint64_t>(waits_ns[3] / 1000),
	                             static_cast<uint64_t>(waits_ns[4] / 1000),
	                             draw_us,
	                             g_sparse_us.load(std::memory_order_relaxed)};
	uint64_t suma = 0, total = 0;
	for (int i = 0; i < Tipos; ++i) {
		suma += cur[i] - prev[i];
		total += cur[i];
	}
	if (suma == 0) return;
	std::printf("[esperas-render] %.1f s: render parado esperando %.1f ms (%.1f ms/s) | por tipo, ms ahora (desde el inicio):",
	            secs, static_cast<double>(suma) / 1000.0, static_cast<double>(suma) / 1000.0 / secs);
	for (int i = 0; i < Tipos; ++i)
		std::printf(" %s %.1f (%.0f)", nombres[i], static_cast<double>(cur[i] - prev[i]) / 1000.0,
		            static_cast<double>(cur[i]) / 1000.0);
	static const char* const estados[4] = {"aun no", "hecho", "nada apuntado aun (se apunta en esta sesion)", "apagado"};
	const int estado = g_arranque_estado.load(std::memory_order_relaxed);
	std::printf(" | arranque (KYTY_WARM_ARRANQUE): %s, %llu pipelines de %llu recetas en %llu ms; retenciones de compute "
	            "antes del primer mapa %llu = %.1f ms (antes, log 20261208-212937: 113 = 196.3 ms)\n",
	            estados[estado < 0 || estado > 3 ? 0 : estado],
	            static_cast<unsigned long long>(g_arranque_hechos.load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(g_arranque_recetas.load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(g_arranque_ms.load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(g_compute_boot_n.load(std::memory_order_relaxed)),
	            static_cast<double>(g_compute_boot_us.load(std::memory_order_relaxed)) / 1000.0);
	std::fflush(stdout);
	for (int i = 0; i < Tipos; ++i) prev[i] = cur[i];
	(void)total;
}

} // namespace EsperasRender
