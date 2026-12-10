#pragma once
// (prot-crece) Medida de por que el trabajo de proteccion de paginas crece con el tiempo de juego en la misma zona.
// Log 20261206-050739-761 (37 min, una sola zona): VirtualProtect del hilo de render 0.87 -> 18.5 ms/s, reapply
// 151K -> 420K paginas/s, write-release 56K -> 172K paginas/s, y los picos >25 ms 0.16 -> 14 por 1000 fotogramas.
// Ningun contador decia QUE crece. Esta linea [prot-crece] cada 5 s (encendida; KYTY_PROT_CRECE=0 la apaga) da:
//  - paginas con write_watchers>0 y con access_watchers>0 (contadores que se mueven en las transiciones 0<->1),
//  - registros de vigilancia vivos (altas - bajas de UpdatePageWatchers/UpdateReadWatchers: buffers y texturas),
//  - llamadas y paginas de ReapplyProtection por origen (KernelMprotect del juego, subida/epoca de regionManager,
//    fin de pausa de gpuResourceManager, otros),
//  - VirtualProtect de todos los hilos (llamadas y ms) en la ventana, y el peor fotograma: su ms total, ms de
//    VirtualProtect (todos los hilos) y ms de liberaciones aplicadas por fallos/hilo del juego.
// Coste: un contador relajado por cambio y una lectura de reloj por VirtualProtect (ya caro, ~20-50 us).

#include "loader/demonsSoulsCbufGpu.h" // (PICOS) modo de KYTY_CBUF_GPU para la linea [picos]

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <x86intrin.h>

namespace ProtCrece {

inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PROT_CRECE");
		return !(v != nullptr && v[0] == '0');
	}();
	return on;
}

enum ReapplyOrigin : uint32_t { OrigOtros = 0, OrigMprotect = 1, OrigSubida = 2, OrigPausa = 3, OrigCount = 4 };
inline constexpr const char* OrigNames[OrigCount] = {"otros", "mprotect_juego", "subida_epoca", "fin_pausa"};

inline std::atomic<int64_t>  g_write_pages {0};  // paginas con write_watchers > 0
inline std::atomic<int64_t>  g_access_pages {0}; // paginas con access_watchers > 0
inline std::atomic<int64_t>  g_overlap_pages {0}; // paginas con write_watchers >= 2 (objetos solapados)
// (PICOS) escrituras de la CPU rechazadas por "VETADA antes" (gpuResourceManager, why 3), siempre contadas: con
// KYTY_CBUF_GPU=2 deben caer de ~7700/s (log 073919: mediana 38411 por 5 s) a casi 0; lo que quede es otra estructura.
inline std::atomic<uint64_t> g_vetadas {0};
inline std::atomic<int64_t>  g_regs_write {0};   // altas - bajas de UpdatePageWatchers
inline std::atomic<int64_t>  g_regs_read {0};    // altas - bajas de UpdateReadWatchers
inline std::atomic<uint64_t> g_reapply_calls[OrigCount];
inline std::atomic<uint64_t> g_reapply_bytes[OrigCount];
inline std::atomic<uint64_t> g_vp_calls {0}, g_vp_ns {0};
inline std::atomic<uint64_t> g_fault_us {0}; // liberaciones aplicadas por un fallo o por el hilo del juego (raiz8)

// (prot-hilo) Lo mismo por hilo: [0] hilo de render (LiveCensus::g_render), [1] el resto. VirtualProtect del gestor de
// paginas (ProtectHost), fallos de pagina atendidos (GpuResourceManager::HandleFault, todo el manejador) y
// re-protecciones tras subir (RegionManager::ApplyDeferredProtection). Un rdtsc y dos add relajados por evento; el
// paso a ms se calibra en cada ventana de 5 s (rdtsc / steady_clock). Linea [prot-hilo] junto a [picos].
struct alignas(64) Hilo {
	std::atomic<uint64_t> vp_n {0}, vp_t {0}, fallo_n {0}, fallo_t {0}, reap_n {0}, reap_t {0};
};
inline Hilo g_hilo[2];
struct HiloScope { // (fallos y re-protecciones)
	std::atomic<uint64_t>* n;
	std::atomic<uint64_t>* t;
	uint64_t               t0;
	HiloScope(std::atomic<uint64_t>& n_, std::atomic<uint64_t>& t_) noexcept: n(&n_), t(&t_), t0(__rdtsc()) {}
	~HiloScope() {
		n->fetch_add(1, std::memory_order_relaxed);
		t->fetch_add(__rdtsc() - t0, std::memory_order_relaxed);
	}
};

inline thread_local uint32_t t_origin = OrigOtros;
struct OriginScope {
	uint32_t saved;
	explicit OriginScope(uint32_t o) noexcept: saved(t_origin) { t_origin = o; }
	~OriginScope() { t_origin = saved; }
};

inline void NoteReapply(uint64_t size) noexcept {
	const uint32_t o = t_origin < OrigCount ? t_origin : OrigOtros;
	g_reapply_calls[o].fetch_add(1, std::memory_order_relaxed);
	g_reapply_bytes[o].fetch_add(size, std::memory_order_relaxed);
}

inline int64_t NowNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Hilo de render, una vez por fotograma (flip a flip).
inline void NoteFrame(double ms, std::chrono::steady_clock::time_point now) {
	if (!On()) return;
	static std::chrono::steady_clock::time_point start {};
	static uint64_t last_vp_ns = 0, last_fault_us = 0, win_vp_ns0 = 0, win_vp_calls0 = 0, win_fault0 = 0;
	static uint64_t last_calls[OrigCount] {}, last_bytes[OrigCount] {};
	static double   worst_ms = 0.0, worst_vp = 0.0, worst_fault = 0.0;
	static uint32_t frames = 0, over25 = 0, over33 = 0;
	const uint64_t vp_ns = g_vp_ns.load(std::memory_order_relaxed), fault_us = g_fault_us.load(std::memory_order_relaxed);
	if (start == std::chrono::steady_clock::time_point {}) {
		start = now;
		last_vp_ns = win_vp_ns0 = vp_ns;
		last_fault_us = win_fault0 = fault_us;
		win_vp_calls0 = g_vp_calls.load(std::memory_order_relaxed);
		for (uint32_t i = 0; i < OrigCount; ++i) {
			last_calls[i] = g_reapply_calls[i].load(std::memory_order_relaxed);
			last_bytes[i] = g_reapply_bytes[i].load(std::memory_order_relaxed);
		}
		return;
	}
	frames++;
	if (ms > 25.0) over25++;
	if (ms > 33.4) over33++;
	if (ms > worst_ms) {
		worst_ms    = ms;
		worst_vp    = static_cast<double>(vp_ns - last_vp_ns) / 1e6;
		worst_fault = static_cast<double>(fault_us - last_fault_us) / 1e3;
	}
	last_vp_ns    = vp_ns;
	last_fault_us = fault_us;
	if (now - start < std::chrono::seconds(5)) return;
	const double   secs     = std::chrono::duration<double>(now - start).count();
	const uint64_t vp_calls = g_vp_calls.load(std::memory_order_relaxed);
	const uint64_t subida0  = last_calls[OrigSubida];
	static uint64_t vetadas0 = 0;
	const uint64_t  vetadas  = g_vetadas.load(std::memory_order_relaxed);
	std::printf("[prot-crece] %.1f s, %u fotogramas: paginas vigiladas escritura %lld (por 2+ objetos %lld) lectura %lld; registros vivos "
	            "escritura %lld lectura %lld; reapply por origen (llamadas/s paginas/s):",
	            secs, frames, static_cast<long long>(g_write_pages.load()), static_cast<long long>(g_overlap_pages.load()),
	            static_cast<long long>(g_access_pages.load()),
	            static_cast<long long>(g_regs_write.load()), static_cast<long long>(g_regs_read.load()));
	for (uint32_t i = 0; i < OrigCount; ++i) {
		const uint64_t c = g_reapply_calls[i].load(std::memory_order_relaxed), b = g_reapply_bytes[i].load(std::memory_order_relaxed);
		std::printf(" %s %.0f %.0f", OrigNames[i], static_cast<double>(c - last_calls[i]) / secs,
		            static_cast<double>(b - last_bytes[i]) / 16384.0 / secs);
		last_calls[i] = c;
		last_bytes[i] = b;
	}
	std::printf("; VirtualProtect todos los hilos %.0f/s %.2f ms/s; liberaciones por fallo/hilo del juego %.2f ms/s; peor "
	            "fotograma %.1f ms (VirtualProtect %.2f ms, fallo/juego %.2f ms)\n",
	            static_cast<double>(vp_calls - win_vp_calls0) / secs, static_cast<double>(vp_ns - win_vp_ns0) / 1e6 / secs,
	            static_cast<double>(fault_us - win_fault0) / 1e3 / secs, worst_ms, worst_vp, worst_fault);
	{ // (PICOS) resumen corto: antes (log 20261207-073919-713, sin aislar los CBuffer): VirtualProtect ~90K/s 500 ms/s, reapply
	  // subida_epoca ~21K llamadas/s, liberaciones por fallo ~110 ms/s, picos >25 ms 0-16 por 5 s.
		const double vps = static_cast<double>(vp_calls - win_vp_calls0) / secs;
		std::printf("[picos] %.1f s (KYTY_CBUF_GPU=%d): protecciones VirtualProtect/s antes (log 073919) ~90000 -> ahora %.0f (%.0f ms/s, "
		            "antes ~500); re-proteccion tras subir antes ~21000 llamadas/s -> ahora %.0f; liberaciones por fallo antes ~110 ms/s "
		            "-> ahora %.1f; escrituras VETADA antes ~7700/s -> ahora %.0f; fotogramas %u, de mas de 25 ms %u, de mas de 33 ms %u, "
		            "peor %.1f ms\n",
		            secs, Loader::DemonsSoulsCbufGpu::g_mode.load(std::memory_order_relaxed), vps,
		            static_cast<double>(vp_ns - win_vp_ns0) / 1e6 / secs,
		            static_cast<double>(g_reapply_calls[OrigSubida].load(std::memory_order_relaxed) - subida0) / secs,
		            static_cast<double>(fault_us - win_fault0) / 1e3 / secs, static_cast<double>(vetadas - vetadas0) / secs, frames,
		            over25, over33, worst_ms);
		vetadas0 = vetadas;
	}
	{ // (prot-hilo) por hilo; render por fotograma, resto por segundo
		static uint64_t tsc0 = 0, prev[2][6] {};
		static std::chrono::steady_clock::time_point at0 {};
		const uint64_t tsc = __rdtsc();
		if (tsc0 != 0) {
			const double ns_tick = std::chrono::duration<double, std::nano>(now - at0).count() / static_cast<double>(tsc - tsc0);
			double       d[2][6];
			for (int h = 0; h < 2; ++h) {
				std::atomic<uint64_t>* c[6] = {&g_hilo[h].vp_n, &g_hilo[h].vp_t, &g_hilo[h].fallo_n, &g_hilo[h].fallo_t,
				                               &g_hilo[h].reap_n, &g_hilo[h].reap_t};
				for (int k = 0; k < 6; ++k) {
					const uint64_t v = c[k]->load(std::memory_order_relaxed);
					d[h][k]          = static_cast<double>(v - prev[h][k]) * ((k & 1) != 0 ? ns_tick / 1e6 : 1.0);
					prev[h][k]       = v;
				}
			}
			const double f = frames != 0 ? static_cast<double>(frames) : 1.0;
			std::printf("[prot-hilo] %.1f s: HILO DE RENDER por fotograma: VirtualProtect %.1f (%.3f ms), fallos atendidos %.1f (%.3f "
			            "ms), re-protecciones tras subir %.1f (%.3f ms), total %.3f ms | RESTO por segundo: VirtualProtect %.0f (%.1f "
			            "ms), fallos %.0f (%.1f ms), re-protecciones %.0f (%.1f ms)\n",
			            secs, d[0][0] / f, d[0][1] / f, d[0][2] / f, d[0][3] / f, d[0][4] / f, d[0][5] / f,
			            (d[0][1] + d[0][3] + d[0][5]) / f, d[1][0] / secs, d[1][1] / secs, d[1][2] / secs, d[1][3] / secs,
			            d[1][4] / secs, d[1][5] / secs);
		} else {
			for (int h = 0; h < 2; ++h) {
				prev[h][0] = g_hilo[h].vp_n.load(); prev[h][1] = g_hilo[h].vp_t.load(); prev[h][2] = g_hilo[h].fallo_n.load();
				prev[h][3] = g_hilo[h].fallo_t.load(); prev[h][4] = g_hilo[h].reap_n.load(); prev[h][5] = g_hilo[h].reap_t.load();
			}
		}
		tsc0 = tsc;
		at0  = now;
	}
	std::fflush(stdout);
	start         = now;
	win_vp_ns0    = vp_ns;
	win_vp_calls0 = vp_calls;
	win_fault0    = fault_us;
	frames        = 0;
	over25 = over33 = 0;
	worst_ms = worst_vp = worst_fault = 0.0;
}

} // namespace ProtCrece
