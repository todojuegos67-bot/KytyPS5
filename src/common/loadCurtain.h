#ifndef EMULATOR_SRC_COMMON_LOADCURTAIN_H_
#define EMULATOR_SRC_COMMON_LOADCURTAIN_H_

#include "common/floorStats.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// KYTY_LOAD_CURTAIN=1 (apagado por defecto): cortina de carga. Al salir de una pantalla de carga,
// la imagen de carga se sigue presentando (el juego no se bloquea: su flip se completa, solo no se
// muestra) hasta que las texturas que piden los primeros dibujos del 3D estan residentes y
// publicadas. Asi no se ve ninguna textura de reserva.
//
// Deteccion (texturas-20261214-095645, partida-20261214-222958, texturas-20261214-092213, [long-frame]):
// la pantalla de carga tiene 2-30 dibujos por fotograma, 150-900 ms y crea 100-1200 MB de texturas;
// el 3D tiene 950-3700 dibujos siempre, tambien en los tirones de juego (1247 dibujos a 272 ms).
// - Fotograma 2D: menos de 128 dibujos. Fotograma 3D: 400 o mas.
// - Se abre en el primer fotograma 3D tras una racha 2D con 4 fotogramas de mas de 100 ms, o con
//   8 fotogramas y 512 MB de texturas creadas. Un menu de pausa (2D, rapido, sin texturas nuevas) no
//   la abre; un tiron de juego (3D) tampoco.
// - Se cierra con 3 fotogramas 3D retenidos y 8 fotogramas seguidos con rondas sin claves pendientes ni
//   rafaga (2 claves nuevas como mucho), o a los KYTY_LOAD_CURTAIN_MS (por defecto 30000).
// Mientras esta puesta, el recorte de VRAM libera hasta 1024 MB/s (textureCache.cpp).
// Sin el contador de dibujos (KYTY_FLOOR_LOG=0) todo cuenta como 2D y nunca se abre.
namespace Common::LoadCurtain {

[[nodiscard]] inline bool Enabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_LOAD_CURTAIN");
		return value != nullptr && value[0] == '1';
	}();
	return enabled;
}

struct State {
	std::atomic<bool>     holding {false};
	std::atomic<uint32_t> calm {0}; // rondas seguidas sin pendientes (hilo de la GPU)
	// estadisticas ([cortina])
	std::atomic<uint64_t> holds {0}, timeouts {0}, held_frames {0}, last_ms {0};
};

inline State& Get() {
	static State state;
	return state;
}

[[nodiscard]] inline bool Holding() {
	return Get().holding.load(std::memory_order_acquire);
}

// Hilo de la GPU, tras cada ronda de feedback mientras la cortina esta puesta.
// Cuenta como mucho una ronda tranquila por fotograma presentado (hasta 4 rondas por fotograma:
// lo resuelto en una se publica en el siguiente).
inline void NoteRound(uint64_t frame, uint64_t left, uint64_t new_keys, uint64_t bytes) {
	auto& s = Get();
	if (!s.holding.load(std::memory_order_relaxed)) {
		return;
	}
	static uint64_t calm_frame = UINT64_MAX;
	// Ronda tranquila: nada pendiente, 2 claves nuevas como mucho y 32 MB subidos como mucho (el fotograma
	// en que se quita la cortina no carga mas de lo que sube el juego normal).
	if (left == 0 && new_keys <= 2u && bytes <= (32ull << 20u)) {
		if (frame != calm_frame) {
			calm_frame = frame;
			s.calm.fetch_add(1, std::memory_order_acq_rel);
		}
	} else {
		calm_frame = UINT64_MAX;
		s.calm.store(0, std::memory_order_release);
	}
}

// Hilo de presentacion, en cada flip que toca mostrar: true = retener (repetir la imagen anterior).
inline bool OnFlip() {
	using Clock = std::chrono::steady_clock;
	static uint64_t          last_draws = 0, last_tex = 0;
	static Clock::time_point last_time {}, hold_start {};
	static bool              first = true;
	static uint32_t          run2d = 0, run_slow = 0, held3d = 0;
	static uint64_t          run_tex = 0;
	static const uint64_t    limit_ms = [] {
		const char* value  = std::getenv("KYTY_LOAD_CURTAIN_MS");
		const auto  parsed = value != nullptr ? std::strtoull(value, nullptr, 10) : 0ull;
		return parsed != 0 ? parsed : 30000ull;
	}();
	auto&          c     = FloorStats::Get();
	auto&          s     = Get();
	const uint64_t draws = c.draws.load(std::memory_order_relaxed);
	const uint64_t tex   = c.tex_created_bytes.load(std::memory_order_relaxed);
	const auto     now   = Clock::now();
	const uint64_t d     = draws - last_draws;
	const uint64_t t     = tex - last_tex;
	const auto     ms    = first ? 0 : std::chrono::duration_cast<std::chrono::milliseconds>(now - last_time).count();
	first      = false;
	last_draws = draws;
	last_tex   = tex;
	last_time  = now;
	bool holding = s.holding.load(std::memory_order_relaxed);
	if (d < 128u) {
		run2d++;
		run_tex += t;
		run_slow += ms > 100 ? 1u : 0u;
	} else if (d >= 400u) {
		if (!holding && (run_slow >= 4u || (run2d >= 8u && run_tex >= (512ull << 20u)))) {
			holding    = true;
			held3d     = 0;
			hold_start = now;
			s.calm.store(0, std::memory_order_release);
			s.holds.fetch_add(1, std::memory_order_relaxed);
			s.holding.store(true, std::memory_order_release);
			std::fprintf(stderr, "[cortina] puesta: racha 2D de %u fotogramas (%u lentos, %llu MB de texturas nuevas)\n",
			             run2d, run_slow, static_cast<unsigned long long>(run_tex >> 20u));
		}
		run2d = run_slow = 0;
		run_tex          = 0;
	}
	if (!holding) {
		return false;
	}
	held3d += d >= 400u ? 1u : 0u;
	const auto held_ms = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now - hold_start).count());
	const bool ready   = held3d >= 3u && s.calm.load(std::memory_order_acquire) >= 8u;
	if (ready || held_ms > limit_ms) {
		s.holding.store(false, std::memory_order_release);
		s.last_ms.store(held_ms, std::memory_order_relaxed);
		if (!ready) {
			s.timeouts.fetch_add(1, std::memory_order_relaxed);
		}
		std::fprintf(stderr, "[cortina] quitada: %s tras %llu ms, %u fotogramas 3D retenidos\n",
		             ready ? "texturas listas" : "TOPE DE TIEMPO", static_cast<unsigned long long>(held_ms), held3d);
		return false;
	}
	s.held_frames.fetch_add(1, std::memory_order_relaxed);
	return true;
}

} // namespace Common::LoadCurtain

#endif // EMULATOR_SRC_COMMON_LOADCURTAIN_H_
