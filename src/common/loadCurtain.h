#ifndef EMULATOR_SRC_COMMON_LOADCURTAIN_H_
#define EMULATOR_SRC_COMMON_LOADCURTAIN_H_

#include "common/floorStats.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// KYTY_LOAD_CURTAIN=1 (apagado por defecto): cortina de carga. Al salir de una pantalla de carga,
// la imagen de carga se sigue presentando (el flip del juego se completa: no se bloquea, solo no se
// muestra) hasta que las texturas que piden los primeros dibujos del 3D estan residentes y publicadas.
//
// Deteccion ([long-frame] de texturas-20261214-095645, -092213 y partida-20261214-222958): la pantalla
// de carga tiene 2-30 dibujos por fotograma, 50-900 ms, crea 100-1200 MB de texturas y hace lotes de
// AMM (0-29 por fotograma); el 3D tiene siempre 950-3700 dibujos, tambien en los tirones de juego.
// Una racha 2D es una serie de fotogramas de menos de 128 dibujos; cualquier fotograma de 128 o mas la
// corta. La cortina se pone en el primer fotograma de 400 dibujos o mas si la racha tuvo una carga:
// 3 o mas fotogramas SEGUIDOS de mas de 50 ms (en [ft] de la carga: 223 134 215 59.9 150) que entre
// ellos crearon 512 MB de texturas e hicieron 8 lotes de AMM (senal positiva: un menu no los crea).
// Se quita cuando hay 9 fotogramas 3D retenidos (el 3D pide algunas texturas de la escena unos fotogramas tarde) y 4 fotogramas seguidos con una ronda tranquila de
// bindless (nada pendiente, 2 claves nuevas como mucho, 32 MB subidos como mucho), o a los
// KYTY_LOAD_CURTAIN_MS (por defecto 5000: el juego sigue corriendo detras de la imagen).
// Frame generation: mientras esta puesta no se genera contra la imagen retenida (FSR: repeticion =
// copia; DLSS-G: sin fotograma nuevo) y los 2 primeros fotogramas reales van con reset (TakeFgReset).
// Mientras esta puesta, el recorte de VRAM libera hasta KYTY_LOAD_CURTAIN_TRIM_MB_PER_S (4096).
// Sin el contador de dibujos (KYTY_FLOOR_LOG=0) todo cuenta como 2D y nunca se pone.
namespace Common::LoadCurtain {

[[nodiscard]] inline bool Enabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_LOAD_CURTAIN");
		return value != nullptr && value[0] == '1';
	}();
	return enabled;
}

inline uint64_t EnvU64(const char* name, uint64_t fallback) {
	const char* value  = std::getenv(name);
	const auto  parsed = value != nullptr ? std::strtoull(value, nullptr, 10) : 0ull;
	return parsed != 0 ? parsed : fallback;
}

struct State {
	std::atomic<bool>     holding {false};
	std::atomic<uint32_t> calm {0};     // fotogramas seguidos con ronda tranquila (hilo de la GPU)
	std::atomic<uint32_t> fg_reset {0}; // presentaciones reales que aun van con reset de la FG
	std::atomic<uint64_t> holds {0}, timeouts {0}, held_frames {0}, last_ms {0};
};

inline State& Get() {
	static State state;
	return state;
}

[[nodiscard]] inline bool Holding() {
	return Get().holding.load(std::memory_order_acquire);
}

// Presentador (hilo de presentacion), en cada presentacion real: true = esta va con reset de la FG.
[[nodiscard]] inline bool TakeFgReset() {
	auto& s = Get();
	auto  n = s.fg_reset.load(std::memory_order_acquire);
	while (n != 0 && !s.fg_reset.compare_exchange_weak(n, n - 1, std::memory_order_acq_rel)) {
	}
	return n != 0;
}

// Ronda de bindless con la cortina puesta (no hay fotograma a la vista): tope por tiempo (500 ms entre el coste medido por MB) y
// nunca por encima del presupuesto de VRAM menos 256 MB. Lo que no cabe sigue pendiente.
struct Gate {
	uint64_t room = 0, cap = 0, spent = 0;
	static Gate Make(uint64_t budget, uint64_t used, double ms_per_mb) {
		Gate       g;
		const auto top = budget > (256ull << 20u) ? budget - (256ull << 20u) : 0ull;
		g.room         = top > used ? top - used : 0u;
		g.cap          = static_cast<uint64_t>(500.0 / std::max(ms_per_mb, 0.05) * 1048576.0);
		return g;
	}
	[[nodiscard]] bool Admit(uint64_t bytes) const { return bytes <= room && (spent == 0 || spent + bytes <= cap); }
	void               Charge(uint64_t bytes) {
        spent += bytes;
        room -= std::min(room, bytes);
	}
};
inline double UpdateMsPerMb(double current, double round_ms, uint64_t bytes) {
	return bytes < (8u << 20u) ? current : 0.8 * current + 0.2 * (round_ms / (static_cast<double>(bytes) / 1048576.0));
}

// Recorte de VRAM (textureCache.cpp): bytes por segundo, mas con la cortina puesta.
inline uint64_t TrimBytesPerSecond(uint64_t normal) {
	static const uint64_t curtain = EnvU64("KYTY_LOAD_CURTAIN_TRIM_MB_PER_S", 4096) << 20u;
	return Enabled() && Holding() ? std::max(normal, curtain) : normal;
}

// Hilo de la GPU, tras cada ronda de feedback mientras la cortina esta puesta. Cuenta como mucho un
// fotograma tranquilo por fotograma presentado (hasta 4 rondas por fotograma: lo resuelto en una se
// publica en el siguiente).
inline void NoteRound(uint64_t frame, uint64_t left, uint64_t new_keys, uint64_t bytes) {
	auto& s = Get();
	if (!s.holding.load(std::memory_order_relaxed)) {
		return;
	}
	static uint64_t calm_frame = UINT64_MAX;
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
	static uint64_t          last_draws = 0, last_tex = 0, last_amm = 0;
	static Clock::time_point last_time {}, hold_start {};
	static bool              first = true;
	static uint32_t          run2d = 0, slow_seq = 0, held3d = 0;
	static uint64_t          seq_tex = 0, seq_amm = 0;
	static bool              loaded = false; // la racha 2D tuvo una carga (ver arriba)
	static const uint64_t    limit_ms = EnvU64("KYTY_LOAD_CURTAIN_MS", 5000);
	auto&                    c        = FloorStats::Get();
	auto&                    s        = Get();
	const uint64_t           draws    = c.draws.load(std::memory_order_relaxed);
	const uint64_t           tex      = c.tex_created_bytes.load(std::memory_order_relaxed);
	const uint64_t           amm      = c.amm_batches.load(std::memory_order_relaxed);
	const auto               now      = Clock::now();
	const uint64_t           d        = draws - last_draws;
	const auto ms = first ? int64_t {0} : static_cast<int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now - last_time).count());
	const uint64_t t = tex - last_tex;
	const uint64_t a = amm - last_amm;
	first      = false;
	last_draws = draws;
	last_tex   = tex;
	last_amm   = amm;
	last_time  = now;
	bool holding = s.holding.load(std::memory_order_relaxed);
	if (d < 128u) {
		run2d++;
		if (ms > 50) {
			slow_seq++;
			seq_tex += t;
			seq_amm += a;
		} else {
			slow_seq = 0;
			seq_tex = seq_amm = 0;
		}
		loaded = loaded || (slow_seq >= 3u && seq_tex >= (512ull << 20u) && seq_amm >= 8u);
	} else {
		if (d >= 400u && !holding && loaded) {
			holding    = true;
			held3d     = 0;
			hold_start = now;
			s.calm.store(0, std::memory_order_release);
			s.holds.fetch_add(1, std::memory_order_relaxed);
			s.holding.store(true, std::memory_order_release);
			std::fprintf(stderr, "[cortina] puesta: racha 2D de %u fotogramas con carga\n", run2d);
		}
		run2d = slow_seq = 0;
		seq_tex = seq_amm = 0;
		loaded  = false;
	}
	if (!holding) {
		return false;
	}
	held3d += d >= 400u ? 1u : 0u;
	const auto held_ms = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now - hold_start).count());
	const bool ready   = held3d >= 9u && s.calm.load(std::memory_order_acquire) >= 4u;
	if (ready || held_ms > limit_ms) {
		s.holding.store(false, std::memory_order_release);
		s.fg_reset.store(2, std::memory_order_release); // los 2 primeros reales, sin interpolar contra la carga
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
