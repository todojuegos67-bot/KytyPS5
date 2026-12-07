#pragma once
// (ciclo-gpu) Medida del ciclo GPU escribe -> sin acceso (read-flush) -> liberacion diferida (deferred-release).
// Solo cuenta; no cambia ninguna proteccion. Encendida por defecto; KYTY_CICLO_GPU=0 la apaga.
// Linea [ciclo-gpu] cada 5 s:
//  - liberadas por adelantado (hilo de liberacion) frente a pedidas por la CPU (fallo o espera del juego) antes de que
//    llegara el hilo. Las primeras son la COTA SUPERIOR de "sin uso": tras liberarlas la pagina es legible y una lectura
//    posterior de la CPU ya no se ve. El dato exacto de sin uso sale con KYTY_RAIZ_RELEASE_LAZY=1 (experimento ya existente).
//  - los 5 tramos de 1 MiB con mas paginas liberadas (de donde viene el ciclo).
//  - paginas distintas liberadas en la ventana = tamano maximo del almacen de bytes guardados si no se reinsertasen
//    (cada pagina reescrita sustituiria su copia: el maximo es el conjunto distinto, no el total).
#include "local/raiz.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace CicloGpu {

inline bool On() noexcept {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_CICLO_GPU");
		const bool  r  = v != nullptr && v[0] == '1'; // (12-07) apagada por defecto: ya cumplio; =1 la enciende
		std::printf("[ciclo-gpu] KYTY_CICLO_GPU=%s: medida del ciclo deferred-release %s (solo cuenta)\n", r ? "1" : "0",
		            r ? "ENCENDIDA" : "apagada");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

struct State {
	std::mutex                                     m;
	std::unordered_map<uint64_t, uint64_t>         by_mib;   // tramo de 1 MiB -> paginas liberadas
	std::unordered_set<uint64_t>                   distinct; // paginas distintas (direccion / 4 KiB)
	uint64_t                                       pages = 0, runs = 0, max_distinct = 0;
	uint64_t                                       applied0[Raiz::ApplierCount] = {};
	std::chrono::steady_clock::time_point          t0 = std::chrono::steady_clock::now();
};

inline State& St() noexcept {
	static auto* s = new State();
	return *s;
}

// Llamada en DeferRelease: [begin, end) pasa a liberacion diferida.
inline void Nota(uint64_t begin, uint64_t end) noexcept {
	if (!On() || end <= begin) return;
	auto&                       s = St();
	std::lock_guard<std::mutex> lock(s.m);
	const uint64_t              n = (end - begin) >> 12;
	s.pages += n;
	s.runs++;
	s.by_mib[begin >> 20] += n;
	for (uint64_t p = begin >> 12; p < (end >> 12); ++p) s.distinct.insert(p);
	const auto now  = std::chrono::steady_clock::now();
	const auto secs = std::chrono::duration<double>(now - s.t0).count();
	if (secs < 5.0) return;
	uint64_t a[Raiz::ApplierCount];
	for (uint32_t i = 0; i < Raiz::ApplierCount; ++i) {
		const uint64_t v = Raiz::g_rel_applied_pages[i].load(std::memory_order_relaxed);
		a[i]             = v - s.applied0[i];
		s.applied0[i]    = v;
	}
	s.max_distinct = std::max<uint64_t>(s.max_distinct, s.distinct.size());
	std::vector<std::pair<uint64_t, uint64_t>> top(s.by_mib.begin(), s.by_mib.end());
	const size_t k = std::min<size_t>(5, top.size());
	std::partial_sort(top.begin(), top.begin() + k, top.end(), [](const auto& x, const auto& y) { return x.second > y.second; });
	char buf[512];
	int  o = 0;
	for (size_t i = 0; i < k && o < 480; ++i)
		o += std::snprintf(buf + o, sizeof(buf) - o, " 0x%llx(%.0f%%)", static_cast<unsigned long long>(top[i].first << 20),
		                   s.pages ? 100.0 * static_cast<double>(top[i].second) / static_cast<double>(s.pages) : 0.0);
	buf[o] = 0;
	const double used = static_cast<double>(a[Raiz::ApplierGuest] + a[Raiz::ApplierFault]);
	const double adel = static_cast<double>(a[Raiz::ApplierWorker]);
	std::printf("[ciclo-gpu] %.1f s: liberadas %.0f pag/s (%.0f tramos/s); liberadas por adelantado (cota sup. de sin uso) "
	            "%.0f/s, pedidas por la CPU antes (usadas: espera %.0f + fallo %.0f) %.0f/s = %.1f%% usadas; paginas distintas "
	            "%zu (%.1f MiB) = almacen maximo si no se reinsertasen (pico %.1f MiB); 5 tramos de 1 MiB con mas paginas:%s\n",
	            secs, static_cast<double>(s.pages) / secs, static_cast<double>(s.runs) / secs, adel / secs,
	            a[Raiz::ApplierGuest] / secs, a[Raiz::ApplierFault] / secs, used / secs,
	            used + adel > 0 ? 100.0 * used / (used + adel) : 0.0, s.distinct.size(),
	            static_cast<double>(s.distinct.size()) / 256.0, static_cast<double>(s.max_distinct) / 256.0, buf);
	std::fflush(stdout);
	s.by_mib.clear();
	s.distinct.clear();
	s.pages = s.runs = 0;
	s.t0         = now;
}

} // namespace CicloGpu
