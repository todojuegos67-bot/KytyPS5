#pragma once
// (medir-lotes) KYTY_MEDIR_LOTES=1 (apagado por defecto; SOLO MIDE, no cambia nada de lo que se dibuja). Va con
// KYTY_MEDIR_FASES=1 (usa su muestra de 1 de cada 64). Da los tres numeros que faltan para decidir con datos la fase 1 del
// plan de zonas (evaluar las tablas de varios draws seguidos POR LOTES, para que sus fallos de cache se solapen):
//  A) frio / templado: en la llamada muestreada de medir-fases, TableEvaluate se repite al momento (mismas lecturas, ya en
//     cache; sin efectos: captura de trusted-depth apagada, sin port-r ni sondas). frio - templado = tiempo esperando a la
//     memoria (fallos de cache y de TLB). Lo repetido NO cuenta en las fases de [medir-fases] (se resta de su reloj).
//     Tambien niveles (lecturas que dependen de un puntero leido antes) y tramos leidos por evaluacion.
//  B) paginas: 2 fotogramas seguidos de cada 32, las paginas de 4 KiB y regiones de 2 MiB distintas que leen las tablas
//     (mapa de bits con hash: cuenta de menos si chocan) y cuantas de las del segundo ya leyo el primero.
//  C) lotes: evaluaciones de draw seguidas sin nada entre medias que escriba memoria del juego (WRITE_DATA, COPY_DATA,
//     DMA_DATA, etiquetas EOP/RELEASE_MEM, dispatches): las que un lote podria evaluar juntas sin cambiar el resultado.
// Linea [medir-lotes] cada 300 flips. Apagado: una carga relajada por evaluacion, por tramo localizado y por paquete
// que escribe memoria.
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

namespace MedirLotes {

inline std::atomic<int8_t> g_on {-1};
[[gnu::noinline]] inline bool LeerOn() {
	const char* v        = std::getenv("KYTY_MEDIR_LOTES");
	const bool  is       = v != nullptr && v[0] == '1';
	int8_t      esperado = -1;
	if (g_on.compare_exchange_strong(esperado, is ? 1 : 0, std::memory_order_relaxed)) {
		if (is) {
			std::printf("[medir-lotes] KYTY_MEDIR_LOTES=1: frio/templado de la evaluacion de tablas (con KYTY_MEDIR_FASES=1), "
			            "paginas por fotograma y lotes posibles de draws (solo mide)\n");
			std::fflush(stdout);
		}
		return is;
	}
	return esperado > 0;
}
[[nodiscard, gnu::always_inline]] inline bool On() {
	const int8_t v = g_on.load(std::memory_order_relaxed);
	if (v >= 0) [[likely]]
		return v != 0;
	return LeerOn();
}

enum Kind : uint32_t { KDraw, KDispatch, Kinds };

// ---- A) frio / templado (hilo de render; la muestra de medir-fases)
struct Acc {
	uint64_t n = 0, cold = 0, warm = 0, levels = 0, runs = 0;
};
inline Acc g_acc[Kinds];
inline void NoteSample(uint32_t kind, uint64_t cold, uint64_t warm, uint32_t levels, uint32_t runs) {
	auto& a = g_acc[kind];
	++a.n;
	a.cold += cold;
	a.warm += warm;
	a.levels += levels;
	a.runs += runs;
}

// Niveles (lecturas que esperan a un puntero leido antes) y tramos de una evaluacion: de la forma plana del par si la hay,
// si no de los niveles de sus tramos.
template <class Pair>
inline void Shape(const Pair& pair, uint32_t stages, uint32_t& levels, uint32_t& runs) {
	levels = runs = 0;
	for (uint32_t st = 0; st < stages; ++st) {
		const auto& form = pair.packed[st];
		const auto& list = pair.runs[st];
		runs += static_cast<uint32_t>(list.size());
		if (form.valid) {
			levels += static_cast<uint32_t>(form.level_ends.size());
		} else {
			uint32_t distinct = 0;
			for (size_t i = 0; i < list.size(); ++i)
				if (i == 0 || list[i].level != list[i - 1].level) ++distinct;
			levels += distinct;
		}
	}
}

// ---- B) paginas distintas por fotograma (2 seguidos de cada 32)
constexpr uint32_t PageBits   = 21; // 2^21 bits = 256 KiB por mapa
constexpr uint32_t RegionBits = 16;
inline std::array<uint64_t, (1u << PageBits) / 64u>   g_pages[2] {};
inline std::array<uint64_t, (1u << RegionBits) / 64u> g_regions {};
inline bool     g_track     = false; // este fotograma se cuenta (solo lo escribe el hilo de render, en el flip)
inline uint32_t g_track_now = 0;     // 0 el primero del par, 1 el segundo
inline uint64_t g_pages_n[2] {}, g_regions_n[2] {}, g_reused = 0;
inline uint64_t g_page_frames = 0, g_page_sum = 0, g_region_sum = 0, g_reused_sum = 0, g_second_sum = 0;
[[nodiscard]] inline uint32_t Hash(uint64_t v, uint32_t bits) {
	return static_cast<uint32_t>((v * 0x9e3779b97f4a7c15ull) >> (64u - bits));
}
[[nodiscard, gnu::always_inline]] inline bool Track() { return g_track; }
inline void NoteRange(uint64_t address, uint64_t bytes) {
	if (bytes == 0) return;
	auto& cur = g_pages[g_track_now];
	for (uint64_t page = address >> 12u; page <= (address + bytes - 1) >> 12u; ++page) {
		const uint32_t h   = Hash(page, PageBits);
		uint64_t&      w   = cur[h >> 6u];
		const uint64_t bit = 1ull << (h & 63u);
		if ((w & bit) != 0) continue;
		w |= bit;
		++g_pages_n[g_track_now];
		if (g_track_now == 1 && (g_pages[0][h >> 6u] & bit) != 0) ++g_reused;
	}
	for (uint64_t region = address >> 21u; region <= (address + bytes - 1) >> 21u; ++region) {
		const uint32_t h   = Hash(region, RegionBits);
		uint64_t&      w   = g_regions[h >> 6u];
		const uint64_t bit = 1ull << (h & 63u);
		if ((w & bit) != 0) continue;
		w |= bit;
		++g_regions_n[g_track_now];
	}
}

// ---- C) lotes de draws: evaluaciones seguidas sin escritura de memoria del juego entre medias
inline std::atomic<uint64_t> g_breaks {0};
inline uint64_t              g_seen_breaks = UINT64_MAX;
inline uint32_t g_run = 0;
constexpr uint32_t Buckets = 5;
inline constexpr const char* kBucket[Buckets] = {"1", "2-3", "4-7", "8-15", "16+"};
inline uint64_t g_in_bucket[Buckets] {}; // evaluaciones de draw por longitud del lote en que caen
inline uint64_t g_evals[Kinds] {};
[[nodiscard]] inline uint32_t BucketOf(uint32_t n) { return n <= 1 ? 0u : n <= 3 ? 1u : n <= 7 ? 2u : n <= 15 ? 3u : 4u; }
inline void CloseRun() {
	if (g_run != 0) g_in_bucket[BucketOf(g_run)] += g_run;
	g_run = 0;
}
// Algo que escribe memoria del juego al traducir (o un dispatch): corta el lote en curso. Solo el hilo de la GPU.
[[gnu::always_inline]] inline void Break() {
	if (!On()) [[likely]]
		return;
	g_breaks.fetch_add(1, std::memory_order_relaxed);
}
// Una evaluacion de tablas del hilo de render (draw o dispatch), antes de evaluar.
inline void NoteEval(uint32_t kind) {
	++g_evals[kind];
	if (kind != KDraw) {
		g_breaks.fetch_add(1, std::memory_order_relaxed); // (un dispatch puede escribir memoria del juego al traducirse)
		return;
	}
	if (const uint64_t now = g_breaks.load(std::memory_order_relaxed); now != g_seen_breaks) {
		CloseRun();
		g_seen_breaks = now;
	}
	++g_run;
}

// Cada flip (hilo de render), desde LiveControl, junto a MedirFases::OnFlip.
inline void OnFlip() {
	if (!On()) return;
	using Clock = std::chrono::steady_clock;
	static Clock::time_point w0    = Clock::now();
	static uint64_t          c0    = __rdtsc();
	static uint64_t          flips = 0;
	++flips;
	CloseRun();
	g_seen_breaks = UINT64_MAX;
	// Paginas: termina el fotograma contado y prepara el siguiente.
	if (g_track) {
		if (g_track_now == 1) {
			++g_page_frames;
			g_page_sum += g_pages_n[1];
			g_region_sum += g_regions_n[1];
			g_reused_sum += g_reused;
			g_second_sum += g_pages_n[1];
			g_track = false;
		} else {
			g_track_now = 1;
			g_pages_n[1] = g_regions_n[1] = g_reused = 0;
			g_pages[1].fill(0);
			g_regions.fill(0);
		}
	} else if ((flips & 31u) == 0) {
		g_track      = true;
		g_track_now  = 0;
		g_pages_n[0] = g_regions_n[0] = 0;
		g_pages[0].fill(0);
		g_regions.fill(0);
	}
	if ((flips % 300u) != 0) return;
	const auto     now     = Clock::now();
	const uint64_t c1      = __rdtsc();
	const double   ns_tick = c1 > c0 ? std::chrono::duration<double, std::nano>(now - w0).count() / static_cast<double>(c1 - c0) : 0.0;
	w0                     = now;
	c0                     = c1;
	const double frames    = 300.0;
	std::printf("[medir-lotes] %.0f fot:", frames);
	for (uint32_t k = 0; k < Kinds; ++k) {
		auto&        a     = g_acc[k];
		const double n     = static_cast<double>(a.n);
		const double cold  = n > 0 ? static_cast<double>(a.cold) * ns_tick / n : 0.0;
		const double warm  = n > 0 ? static_cast<double>(a.warm) * ns_tick / n : 0.0;
		const double evals = static_cast<double>(g_evals[k]) / frames;
		const double stall = cold > warm ? cold - warm : 0.0;
		std::printf(" | %s: evaluaciones %.0f/fot, frio %.0f ns, templado %.0f ns, espera a memoria %.0f ns (%.0f %%) = %.2f ms/fot, "
		            "niveles %.2f, tramos %.1f (%llu muestras)",
		            k == KDraw ? "draws" : "dispatches", evals, cold, warm, stall, cold > 0 ? 100.0 * stall / cold : 0.0,
		            stall * evals / 1e6, n > 0 ? static_cast<double>(a.levels) / n : 0.0,
		            n > 0 ? static_cast<double>(a.runs) / n : 0.0, static_cast<unsigned long long>(a.n));
		if (k == KDraw) {
			uint64_t total = 0;
			for (uint32_t b = 0; b < Buckets; ++b) total += g_in_bucket[b];
			std::printf("; lotes posibles (evaluaciones de draw por largo del lote):");
			for (uint32_t b = 0; b < Buckets; ++b)
				std::printf(" %s %.0f%%", kBucket[b], total > 0 ? 100.0 * static_cast<double>(g_in_bucket[b]) / static_cast<double>(total) : 0.0);
			// Techo de la fase 1 (estimacion, no medida): la espera de las evaluaciones en lotes de >=4 se solapa de 4 en 4
			// (se queda 1/4). Lo que esta en lotes de 2-3, de 2 en 2.
			const double share4 = total > 0 ? static_cast<double>(g_in_bucket[2] + g_in_bucket[3] + g_in_bucket[4]) / static_cast<double>(total) : 0.0;
			const double share2 = total > 0 ? static_cast<double>(g_in_bucket[1]) / static_cast<double>(total) : 0.0;
			std::printf("; techo estimado de evaluar por lotes %.2f ms/fot", stall * evals / 1e6 * (share4 * 0.75 + share2 * 0.5));
		}
		a = Acc {};
		g_evals[k] = 0;
	}
	for (auto& b: g_in_bucket) b = 0;
	if (g_page_frames > 0) {
		const double f = static_cast<double>(g_page_frames);
		std::printf(" | paginas que leen las tablas por fotograma: 4 KiB %.0f (%.1f MiB), regiones de 2 MiB %.0f; del fotograma "
		            "anterior %.0f %% (%.0f fotogramas medidos)",
		            static_cast<double>(g_page_sum) / f, static_cast<double>(g_page_sum) / f * 4096.0 / 1048576.0,
		            static_cast<double>(g_region_sum) / f,
		            g_second_sum > 0 ? 100.0 * static_cast<double>(g_reused_sum) / static_cast<double>(g_second_sum) : 0.0, f);
		g_page_frames = g_page_sum = g_region_sum = g_reused_sum = g_second_sum = 0;
	}
	std::printf("\n");
	std::fflush(stdout);
}

} // namespace MedirLotes
