#ifndef EMULATOR_SRC_LOCAL_BLOQUES_CHK_H_
#define EMULATOR_SRC_LOCAL_BLOQUES_CHK_H_
// (bloques-chk) KYTY_BLOQUES_CHK (apagado por defecto; 1 encendido; 2 A/B cada 5 s bajo KYTY_TECHO=1).
// TableBlocks (table-xpr.inc), V# de solo lectura que hay que resolver: cada bloque preguntaba al rastreador
// IsRegionCpuDirty + IsRegionGpuModified (Iterate + ReadShared del cerrojo de la region, por bloque). Con esto la
// respuesta por pagina de 4 KiB se guarda (hilo de render, sin especulacion) y vale mientras no se mueva:
//  - la epoca CPU de su region de 4 MiB (MemoryTracker::CpuModificationEpoch: se mueve al ensuciar la CPU, al devolver
//    paginas GPU a la CPU y con escrituras del emulador; 0 con protecciones diferidas = no se memoriza),
//  - BloquesChk::g_gpu_set_epoch (cualquier pagina nueva GPU-escrita, despues de marcarla),
//  - la epoca de observacion (PageManager::ObservationEpoch) y el tick del envio.
// Una pagina limpiada (subida) sin mover epoca deja "CPU-sucio" viejo: se lee la memoria del juego, que sigue siendo la
// verdad porque nada GPU la escribio (eso habria movido g_gpu_set_epoch): mismos bytes. Con KYTY_PROT_MENOS o el
// reparto de vigilancia (SplitOn: PolicyBeforeUse cambia estados) no se memoriza nada.
// Ademas, con KYTY_CENSO_BLOQUES=1, el desglose de las comprobaciones por tipo ([censo-bloques] desglose).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

#include "local/bloques-chk-epoch.h"
#include "local/prot-menos.h"
#include "local/reent.h"
#include "local/techo.h"
#include "loader/demonsSoulsWriteAudit.h"

namespace BloquesChk {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_BLOQUES_CHK");
		int         m = v != nullptr ? std::atoi(v) : 0;
		if (m != 1 && m != 2) m = 0;
		if (m == 2 && !Techo::On()) {
			std::printf("[bloques-chk] KYTY_BLOQUES_CHK=2 sin KYTY_TECHO=1: queda en 1\n");
			m = 1;
		}
		if (m != 0) {
			std::printf("[bloques-chk] KYTY_BLOQUES_CHK=%d (%s): memo por pagina de 'CPU-sucio y no GPU' en TableBlocks\n", m,
			            m == 1 ? "encendido" : "A/B cada 5 s, B = encendido");
			std::fflush(stdout);
		}
		return m;
	}();
	return mode;
}
inline std::atomic<bool> g_ab_on {false};
[[nodiscard]] inline bool Active() {
	const int m = Mode();
	return m == 1 || (m == 2 && g_ab_on.load(std::memory_order_relaxed));
}

struct Tag;
enum Cell : uint32_t {
	CHit,      // paginas tomadas de la memo
	CMiss,     // paginas preguntadas (y guardadas)
	CDirect,   // llamadas sin memo (no activo, PROT-MENOS, especulacion, epoca 0, >4 paginas)
	CChecked,  // comprobaciones (TECHO, 1 de cada 32 aciertos) contra la pregunta directa
	CDiff,     // ... inseguras: memo 'copiar' con paginas GPU-escritas (debe ser 0)
	CCycles,   // ciclos de la decision CPU-sucio/no GPU (con o sin memo), solo TECHO
	CCalls,
	NCells
};
inline void Count(Cell c, uint64_t v = 1) { Reent::Add<Tag, NCells>(c, v); }

struct Entry {
	uint64_t page = UINT64_MAX, cpu_epoch = 0, gpu_epoch = 0, observation = 0, tick = 0;
	bool     cpu = false, gpu = false;
};
inline constexpr size_t Entries = 4096;
inline Entry g_table[Entries]; // (solo el hilo de render principal: Role() == 0, sin especulacion)

// cpu_written = IsRegionCpuDirty(address, size) && !IsRegionGpuModified(address, size), con la memo por pagina cuando
// `own` (hilo de render principal, sin especulacion).
template <class Cache>
[[nodiscard]] inline bool CpuWritten(Cache& cache, uint64_t address, uint64_t size, bool own, uint64_t observation,
                                     uint64_t tick) {
	const bool     techo = Techo::On();
	const uint64_t t0    = techo ? __rdtsc() : 0;
	const auto     direct = [&] { return cache.IsRegionCpuDirty(address, size) && !cache.IsRegionGpuModified(address, size); };
	bool           result;
	const uint64_t first = address >> 12u, last = (address + (size == 0 ? 1 : size) - 1) >> 12u;
	if (!own || !Active() || ProtMenos::On() || ::Loader::DemonsSoulsWriteAudit::SplitOn() || last - first > 3) {
		Count(CDirect);
		result = direct();
	} else {
		const uint64_t gpu_epoch = g_gpu_set_epoch.load(std::memory_order_acquire);
		bool           any_cpu = false, any_gpu = false, ok = true, all_hit = true;
		for (uint64_t page = first; ok && page <= last; ++page) {
			const uint64_t epoch = cache.CpuModificationEpoch(page << 12u, 4096);
			if (epoch == 0) {
				ok = false;
				break;
			}
			auto& e = g_table[(page ^ (page >> 12u)) & (Entries - 1)];
			if (e.page == page && e.cpu_epoch == epoch && e.gpu_epoch == gpu_epoch && e.observation == observation &&
			    e.tick == tick) {
				Count(CHit);
			} else {
				all_hit = false;
				Count(CMiss);
				// (Epocas leidas antes de preguntar: un cambio entre medias deja la entrada con la epoca vieja.)
				e = {.page        = page,
				     .cpu_epoch   = epoch,
				     .gpu_epoch   = gpu_epoch,
				     .observation = observation,
				     .tick        = tick,
				     .cpu         = cache.IsRegionCpuDirty(page << 12u, 4096),
				     .gpu         = cache.IsRegionGpuModified(page << 12u, 4096)};
			}
			any_cpu |= e.cpu;
			any_gpu |= e.gpu;
		}
		if (!ok) {
			Count(CDirect);
			result = direct();
		} else {
			result = any_cpu && !any_gpu;
			if (techo && all_hit) {
				static thread_local uint32_t n = 0;
				if ((++n & 31u) == 0) {
					Count(CChecked);
					// (Inseguro solo si la memo manda copiar de la memoria del juego un rango con paginas GPU-escritas.)
					if (result && cache.IsRegionGpuModified(address, size)) Count(CDiff);
				}
			}
		}
	}
	if (techo) {
		Count(CCycles, __rdtsc() - t0);
		Count(CCalls);
	}
	return result;
}

// Ventana de 5 s de [techo] (como BloquesRapido::Window).
inline void Window(double busy_ms, double fps, double frames, bool keep, double ns_per_cycle) {
	const int m = Mode();
	if (m == 0 || frames <= 0) return;
	uint64_t cells[NCells];
	Reent::Take<Tag, NCells>(cells);
	const bool was = g_ab_on.load(std::memory_order_relaxed);
	double     delta = 0, cnt[2] {};
	if (m == 2) {
		struct W {
			bool   b;
			double busy;
		};
		static W      w[4096];
		static size_t k = 0;
		if (keep && k < 4096) w[k++] = {was, busy_ms};
		double sum[2] {};
		for (size_t i = 1; i + 1 < k; ++i)
			if (w[i - 1].b != w[i].b && w[i + 1].b != w[i].b) {
				const double d = w[i].busy - 0.5 * (w[i - 1].busy + w[i + 1].busy);
				sum[w[i].b ? 1 : 0] += d, cnt[w[i].b ? 1 : 0] += 1;
			}
		const double db = cnt[1] > 0 ? sum[1] / cnt[1] : 0, da = cnt[0] > 0 ? sum[0] / cnt[0] : 0;
		delta = (cnt[0] > 0 && cnt[1] > 0) ? 0.5 * (db - da) : cnt[1] > 0 ? db : -da;
	}
	const double calls = static_cast<double>(cells[CCalls]);
	std::printf("[bloques-chk] ventana %s: render ocupado %.2f ms, %.1f fps | decisiones %.0f/fot a %.0f ns (%.3f ms/fot) | "
	            "paginas memo %.0f/fot, preguntadas %.0f/fot, sin memo %.0f/fot | comprobadas %llu DIFERENCIAS %llu",
	            m == 2 ? (was ? "B (encendido)" : "A (normal)") : "encendido", busy_ms, fps, calls / frames,
	            calls > 0 ? cells[CCycles] * ns_per_cycle / calls : 0.0, cells[CCycles] * ns_per_cycle / frames / 1e6,
	            cells[CHit] / frames, cells[CMiss] / frames, cells[CDirect] / frames,
	            static_cast<unsigned long long>(cells[CChecked]), static_cast<unsigned long long>(cells[CDiff]));
	if (m == 2) std::printf(" | ventanas A %.0f B %.0f | delta interpolado B-A %+.3f ms/fot", cnt[0], cnt[1], delta);
	std::printf("\n");
	std::fflush(stdout);
	if (m == 2) g_ab_on.store(!was, std::memory_order_relaxed);
}

} // namespace BloquesChk

#endif
