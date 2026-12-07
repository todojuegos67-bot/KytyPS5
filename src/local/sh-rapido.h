#pragma once
// (sh-rapido) KYTY_SH_RAPIDO (encendido por defecto; =0 apaga, =2 verificacion). Carril de registros de ProcessPm4
// (graphicsRun.cpp, KYTY_REG_LANE): un SET_SH_REG de user data (SPI_SHADER_USER_DATA_PS/GS/HS_0.., COMPUTE_USER_DATA_0..;
// ~16.600 paquetes/fot, el paquete mas numeroso, [techo] 20261207) se aplica en linea: los mismos SetXxUserSgpr que
// CpOpSetShaderReg -> g_hw_sh_func[] -> HwShSetXxUserSgpr -> UserSgprWriteNum, sin las dos llamadas indirectas ni sus
// comprobaciones. Solo si g_hw_sh_func[offset] ES ese manejador (comparado por puntero) y el rango cabe en la etapa; si
// no, el camino de siempre. Estado resultante identico por construccion (mismos valores, tipo = marcador, count, y el
// marcador vuelve a Unknown).
//   2: el camino rapido y el normal desde el mismo estado; se comparan Vs/Ps/Cs y el marcador (DIFERENCIAS en [sh-rapido]).
// Linea [sh-rapido] cada ~5 s (hilo de render): paquetes tomados, diferencias (=2) y us ahorrados por fotograma estimados
// con una muestra de 1/1024 (rapido frio frente a normal caliente: estimacion por lo bajo).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

namespace ShRapido {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_SH_RAPIDO");
		int         m = v != nullptr ? std::atoi(v) : 1;
		if (m != 1 && m != 2) m = 0;
		std::printf("[sh-rapido] KYTY_SH_RAPIDO=%d (%s)\n", m,
		            m == 0 ? "apagado" : m == 1 ? "encendido: SET_SH_REG de user data en linea" : "verificacion: compara con el camino normal");
		std::fflush(stdout);
		return m;
	}();
	return mode;
}

// Por hilo (el carril corre en el de render; con par1 tambien en el otro): sumas simples.
inline thread_local uint64_t g_hits = 0, g_diffs = 0, g_samples = 0, g_fast_cyc = 0, g_norm_cyc = 0;
inline thread_local uint64_t g_frames_at = 0;

// Una vez cada ~5 s: la linea. `frame` es el numero de fotograma de la GPU (para por fotograma).
inline void Report(uint64_t frame) {
	using Clock = std::chrono::steady_clock;
	static thread_local Clock::time_point last = Clock::now();
	static thread_local uint64_t tsc0 = __rdtsc();
	const auto               now  = Clock::now();
	const double             secs = std::chrono::duration<double>(now - last).count();
	if (secs < 5.0) return;
	const uint64_t tsc   = __rdtsc();
	const double   ghz   = static_cast<double>(tsc - tsc0) / (secs * 1e9);
	const double   fr    = frame > g_frames_at ? static_cast<double>(frame - g_frames_at) : 0.0;
	const double   saved = g_samples != 0 && g_norm_cyc > g_fast_cyc
	                           ? static_cast<double>(g_norm_cyc - g_fast_cyc) / static_cast<double>(g_samples) : 0.0; // ciclos/paquete
	const double us_f = fr > 0 && ghz > 0 ? saved * static_cast<double>(g_hits) / (ghz * 1e3) / fr : 0.0;
	std::printf("[sh-rapido] %.1f s, %.0f fot: SET_SH_REG de user data en linea %.0f/fot | muestra %llu: rapido %.1f ns, normal %.1f ns"
	            " | ahorro ~%.0f us/fot | DIFERENCIAS %llu%s\n",
	            secs, fr, fr > 0 ? static_cast<double>(g_hits) / fr : 0.0, static_cast<unsigned long long>(g_samples),
	            g_samples != 0 && ghz > 0 ? static_cast<double>(g_fast_cyc) / static_cast<double>(g_samples) / ghz : 0.0,
	            g_samples != 0 && ghz > 0 ? static_cast<double>(g_norm_cyc) / static_cast<double>(g_samples) / ghz : 0.0, us_f,
	            static_cast<unsigned long long>(g_diffs), Mode() == 2 ? " (=2: se ejecuto el camino normal)" : "");
	std::fflush(stdout);
	last        = now;
	tsc0        = tsc;
	g_frames_at = frame;
	g_hits = g_samples = g_fast_cyc = g_norm_cyc = 0;
}

} // namespace ShRapido
