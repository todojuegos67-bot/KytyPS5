#pragma once
// (sombras-lejanas) KYTY_SOMBRAS_CASCADAS=1 (apagado por defecto). Solo mide: draws y ms del hilo de render POR CASCADA
// del sol, para saber que pesa mas, lo cercano o lo lejano.
//
// Ghidra (projelf_par1): CascadedShadows FUN_00a11220 graba las 4 cascadas cada fotograma, en el orden 3, 2, 1, 0
// (bucle lVar6 0..-3, indice lVar6 + 3; un trabajo "RenderShadowCascade" FUN_00a13650 por cascada, antes el de
// "IndexBufferCullShadowCascade" si toca). Cada una pone su destino (FUN_00912080, descriptor [ctx+0x38]+0x758+(i+41)*0x50)
// y FUN_00a13e60 dibuja: listas 0xab57d0 cubos 0 y 1, VirtualGeometry FUN_00a57af0 (solo si i < cfg+0xa00), lista cubo 3,
// XPR FUN_00ab6080 pases i e i+4. Los limites (FUN_009e15c0, cada fotograma): fin_i = M * dist_i / dist3 (ds-settings.cpp
// SunCascades). De serie 0-6,5 / 5,5-20 / 18-60 / 56-250 m.
//
// Como se separa: el gancho de 0xab57d0 (loader/demonsSoulsNativoSombras.inc, el de KYTY_NATIVO_PASE_ESCENA; esta
// variable lo enciende) pone una marca CENS con el pase (= la cascada, 0..3; 4..7 = "extra") delante de los draws de
// cada cubo. En el hilo de render: la marca de inicio de una cascada abre su tramo; el primer draw fija su destino de
// profundidad (z_write + capa); todo draw siguiente con ese mismo destino (listas, VirtualGeometry y XPR, que no tienen
// marca) cuenta para esa cascada, y su tiempo es el del hilo entre medias (rdtsc solo en los bordes). Un dispatch, el fin
// de una lista de comandos o el flip pausan el tramo (no se cuentan); un draw con otro destino o la marca de otro pase
// lo cierran. Linea [sombras-cascadas] cada 300 flips: por cascada draws/fot, ms/fot, us/draw y tamano del destino.
// Apagado: una carga de un bool estatico por paquete de draw / dispatch y por CompleteDraws.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/medir-fases.h" // (render-ab: con KYTY_CONVAR_AB, una linea por ventana)
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

namespace SombrasCascadas {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_SOMBRAS_CASCADAS");
		const char* c  = std::getenv("KYTY_CENSO_NATIVO"); // (censo-nativo: su parte de sombras usa este tramo)
		const char* x  = std::getenv("KYTY_SOMBRAS_XPR_MEDIR"); // (sombras-xpr-args: la misma deteccion de la cascada)
		const bool  is = (v != nullptr && v[0] == '1' && v[1] == '\0') || (c != nullptr && c[0] == '1' && c[1] == '\0') ||
		                (x != nullptr && x[0] == '1' && x[1] == '\0');
		if (is) {
			std::printf("[sombras-cascadas] KYTY_SOMBRAS_CASCADAS=1: draws y ms del hilo de render por cascada del sol (orden de "
			            "grabado 3, 2, 1, 0; 0 = la mas cercana). Solo mide.\n");
			std::fflush(stdout);
		}
		return is;
	}();
	return on;
}

constexpr uint32_t Slots = 8; // cascadas 0..3 y pases extra 4..7 (los de 0xab57d0 con pase >= 4)

struct Acc {
	std::atomic<uint64_t> draws {0}, ticks {0}, opened {0};
	std::atomic<uint32_t> w {0}, h {0}, slice {0};
};
inline Acc g_acc[Slots];
// (12-08b) Draws de las cascadas SUSTITUIDOS por la lista nativa (rn-sombras, KYTY_SOMBRAS_NATIVAS=1): el hilo de render
// no los traduce; su ejecucion es la de una lista secundaria. Se cuentan aparte para ver cuanto queda emulado.
inline std::atomic<uint64_t> g_nat_draws[Slots] {};
inline void NotaNativo(uint32_t c, uint32_t draws) {
	if (On() && c < Slots) g_nat_draws[c].fetch_add(draws, std::memory_order_relaxed);
}

struct State {
	int      cur   = -1; // cascada en curso (-1: ninguna)
	uint64_t key   = 0;  // su destino de profundidad (0: aun sin draw)
	uint64_t t0    = 0;  // rdtsc al abrir el tramo (0: pausado)
};
inline thread_local State t_state;

inline void Pause() {
	State& s = t_state;
	if (s.cur >= 0 && s.t0 != 0) {
		g_acc[s.cur].ticks.fetch_add(__rdtsc() - s.t0, std::memory_order_relaxed);
		s.t0 = 0;
	}
}

// Marca CENS de inicio (hilo de render). `slot`: el de DsCensoEscena (sombra = ShadowFirst + pase).
inline void OnBeginMark(uint32_t slot, uint32_t shadow_first) {
	if (!On()) return;
	Pause();
	State& s = t_state;
	if (slot >= shadow_first && slot < shadow_first + Slots) {
		const int c = static_cast<int>(slot - shadow_first);
		if (c != s.cur) {
			s.cur = c;
			s.key = 0;
			g_acc[c].opened.fetch_add(1, std::memory_order_relaxed);
		}
		s.t0 = __rdtsc();
	} else {
		s.cur = -1;
	}
}

// Cada paquete de draw del recorrido (antes de traducirlo): destino de profundidad y su tamano.
inline void OnDrawPacket(uint64_t z_addr, uint32_t slice, uint32_t w, uint32_t h) {
	if (!On()) return;
	State& s = t_state;
	if (s.cur < 0) return;
	const uint64_t key = z_addr ^ (uint64_t {slice} << 48u);
	if (s.key == 0) {
		s.key = key;
		g_acc[s.cur].w.store(w, std::memory_order_relaxed);
		g_acc[s.cur].h.store(h, std::memory_order_relaxed);
		g_acc[s.cur].slice.store(slice, std::memory_order_relaxed);
	}
	if (key != s.key) { // (otro destino: la cascada acabo)
		Pause();
		s.cur = -1;
		return;
	}
	if (s.t0 == 0) s.t0 = __rdtsc();
}

inline void OnDispatchPacket() {
	if (On()) Pause();
}

// CommandScheduler::CompleteDraws (los draws de verdad, tambien los de una tanda XPR entera).
inline void OnDraws(uint32_t n) {
	if (!On()) return;
	const State& s = t_state;
	if (s.cur >= 0 && s.t0 != 0) g_acc[s.cur].draws.fetch_add(n, std::memory_order_relaxed);
}

// Al salir del recorrido de una lista (ProcessPm4): lo que espere el hilo despues no es de la cascada.
struct WalkScope {
	~WalkScope() {
		if (On()) Pause();
	}
};

// Cada flip, hilo de render.
inline void OnFlip() {
	if (!On()) return;
	Pause();
	using Clock = std::chrono::steady_clock;
	static Clock::time_point w0     = Clock::now();
	static uint64_t          c0     = __rdtsc();
	static uint32_t          flips  = 0;
	static uint64_t          prev[Slots][3] {};
	static uint64_t          prev_nat[Slots] {}; // (12-08b)
	// (render-ab) Con ventanas de KYTY_CONVAR_AB (lado 3..18 / asiento): una linea por ventana al cambiar; el asiento se tira.
	static int   shown = 2;
	const int    side  = MedirFases::g_bda_side.load(std::memory_order_relaxed);
	const bool   ab    = side >= 3 || shown >= 3;
	int          window = -1; // (la ventana que termina)
	if (ab) {
		if (side == shown) {
			++flips;
			return;
		}
		const int was = shown;
		shown         = side;
		if (was == MedirFases::Asiento || was < 3) {
			for (uint32_t i = 0; i < Slots; ++i) {
				prev[i][0] = g_acc[i].draws.load(std::memory_order_relaxed);
				prev[i][1] = g_acc[i].ticks.load(std::memory_order_relaxed);
				prev[i][2] = g_acc[i].opened.load(std::memory_order_relaxed);
			}
			flips = 0;
			w0    = Clock::now();
			c0    = __rdtsc();
			return;
		}
		window = was - 3;
		if (flips == 0) return;
	} else if (++flips < 300) return;
	const auto     now = Clock::now();
	const uint64_t c1  = __rdtsc();
	const double   ns_tick =
	    c1 > c0 ? std::chrono::duration<double, std::nano>(now - w0).count() / static_cast<double>(c1 - c0) : 0.0;
	const double frames = static_cast<double>(flips);
	char         line[2048];
	int          at = ab ? std::snprintf(line, sizeof(line), "[sombras-cascadas] ventana %d, %u fot:", window, flips)
	                     : std::snprintf(line, sizeof(line), "[sombras-cascadas] %u fot:", flips);
	double       total_ms = 0, total_draws = 0;
	for (uint32_t i = 0; i < Slots; ++i) {
		const uint64_t d = g_acc[i].draws.load(std::memory_order_relaxed), t = g_acc[i].ticks.load(std::memory_order_relaxed),
		               o = g_acc[i].opened.load(std::memory_order_relaxed);
		const double draws = static_cast<double>(d - prev[i][0]) / frames;
		const double ms    = static_cast<double>(t - prev[i][1]) * ns_tick / 1e6 / frames;
		const double opens = static_cast<double>(o - prev[i][2]) / frames;
		prev[i][0] = d;
		prev[i][1] = t;
		prev[i][2] = o;
		const uint64_t n   = g_nat_draws[i].load(std::memory_order_relaxed);
		const double   nat = static_cast<double>(n - prev_nat[i]) / frames;
		prev_nat[i]        = n;
		if (draws == 0 && ms == 0 && nat == 0) continue;
		total_ms += ms;
		total_draws += draws;
		if (at > 0 && at < static_cast<int>(sizeof(line)))
			at += std::snprintf(line + at, sizeof(line) - static_cast<size_t>(at),
			                    " | %s %u: %.0f draws/fot %.3f ms/fot (%.2f us/draw, %.1f veces/fot, destino %ux%u capa %u; NATIVOS sin traducir "
			                    "%.0f draws/fot = %.0f %%)",
			                    i < 4 ? "cascada" : "extra", i, draws, ms, draws > 0 ? ms * 1000.0 / draws : 0.0, opens,
			                    g_acc[i].w.load(std::memory_order_relaxed), g_acc[i].h.load(std::memory_order_relaxed),
			                    g_acc[i].slice.load(std::memory_order_relaxed), nat, draws + nat > 0 ? 100.0 * nat / (draws + nat) : 0.0);
	}
	std::printf("%s | total %.0f draws/fot %.3f ms/fot (0 = la mas cercana, 3 = la mas lejana)\n", line, total_draws, total_ms);
	std::fflush(stdout);
	flips = 0;
	w0    = now;
	c0    = c1;
}

} // namespace SombrasCascadas
