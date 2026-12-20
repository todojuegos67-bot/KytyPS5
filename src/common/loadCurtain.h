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
// Tramo sin 3D: fotogramas de menos de 400 dibujos (la pantalla de carga tiene fotogramas de hasta 188
// en reaparecer-20261215-092816). La cortina se pone en el primer fotograma 3D si en ese tramo hubo
// una carga: en una ventana de 3 s (por tiempo, no por fotogramas seguidos) se crearon 1 GB de
// texturas y hubo 16 lotes de AMM. Un menu o una pausa no crean eso; un tiron de juego es 3D.
// Se quita cuando hay 9 fotogramas 3D retenidos (el 3D pide algunas texturas de la escena unos fotogramas tarde) y 4 fotogramas seguidos con una ronda tranquila de
// bindless (nada pendiente, 32 MB subidos como mucho) y la ultima sin claves nuevas (o 16 fotogramas 3D retenidos), o a los
// KYTY_LOAD_CURTAIN_MS (por defecto 5000: el juego sigue corriendo detras de la imagen).
// Frame generation: mientras esta puesta no se genera contra la imagen retenida (FSR: repeticion =
// copia; DLSS-G: sin fotograma nuevo) y los 2 primeros fotogramas reales van con reset (TakeFgReset).
// Si se agota el tope, lo que quedo pendiente sube despues sin rafagas: como mucho 1 ms por ronda
// (DrainGate), y una clave mayor que eso sola, cuando la ronda no ha subido nada mas.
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

inline bool AllScreens() {
	static const bool enabled = [] {
		const char* v = std::getenv("KYTY_LOAD_ALL_SCREENS");
		return v && v[0] == '1';
	}();
	return enabled;
}

struct State {
	std::atomic<uint64_t> burst {0};
	std::atomic<bool>     holding {false};
	std::atomic<uint32_t> calm {0};
	std::atomic<uint64_t> last_new {1}; // claves nuevas de la ultima ronda     // fotogramas seguidos con ronda tranquila (hilo de la GPU)
	std::atomic<uint32_t> fg_reset {0}; // presentaciones reales que aun van con reset de la FG
	std::atomic<bool>     drain {false}; // tras el tope: lo pendiente de la cortina sube sin rafagas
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
		g.cap          = static_cast<uint64_t>(500.0 / (std::max)(ms_per_mb, 0.05) * 1048576.0);
		return g;
	}
	[[nodiscard]] bool Admit(uint64_t bytes) const { return bytes <= room && (spent == 0 || spent + bytes <= cap); }
	void               Charge(uint64_t bytes) {
        spent += bytes;
        room -= (std::min)(room, bytes);
	}
};
// Tras el tope: claves pedidas antes de quitar la cortina, como mucho 1 ms de subida por ronda.
struct DrainGate {
	uint64_t cap = 0, spent = 0;
	static DrainGate Make(double ms_per_mb) {
		DrainGate g;
		g.cap = static_cast<uint64_t>(1.0 / (std::max)(ms_per_mb, 0.05) * 1048576.0);
		return g;
	}
	[[nodiscard]] bool Admit(uint64_t bytes) const { return spent == 0 || spent + bytes <= cap; }
	void               Charge(uint64_t bytes) { spent += bytes; }
};
inline double UpdateMsPerMb(double current, double round_ms, uint64_t bytes) {
	return bytes < (8u << 20u) ? current : 0.8 * current + 0.2 * (round_ms / (static_cast<double>(bytes) / 1048576.0));
}

// Recorte de VRAM (textureCache.cpp): bytes por segundo, mas con la cortina puesta.
inline uint64_t TrimBytesPerSecond(uint64_t normal) {
	static const uint64_t curtain = EnvU64("KYTY_LOAD_CURTAIN_TRIM_MB_PER_S", 4096) << 20u;
	return Enabled() && Holding() ? (std::max)(normal, curtain) : normal;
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
	// El streaming normal trae 0-5 claves por fotograma: no corta la calma, pero la cortina solo se
	// quita tras una ronda sin claves nuevas (nada pedido en el ultimo fotograma retenido).
	s.last_new.store(new_keys, std::memory_order_release);
	if (left == 0 && bytes <= (32ull << 20u)) {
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
	static uint32_t          held3d = 0;
	static bool              loaded = false; // el tramo sin 3D tuvo una carga
	struct Sample {
		int64_t  ms;
		uint64_t tex, amm;
	};
	static Sample   window[256];
	static uint32_t w_head = 0, w_count = 0;
	static int64_t  w_ms = 0;
	static uint64_t w_tex = 0, w_amm = 0;
	static const uint64_t limit_ms = EnvU64("KYTY_LOAD_CURTAIN_MS", 5000);
	auto&                 c        = FloorStats::Get();
	auto&                 s        = Get();
	const uint64_t        draws    = c.draws.load(std::memory_order_relaxed);
	const uint64_t        tex      = c.tex_created_bytes.load(std::memory_order_relaxed);
	const uint64_t        amm      = c.amm_batches.load(std::memory_order_relaxed);
	const auto            now      = Clock::now();
	const uint64_t        d        = draws - last_draws;
	const auto ms = first ? int64_t {0} : static_cast<int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now - last_time).count());
	const uint64_t t = tex - last_tex;
	const uint64_t a = amm - last_amm;
	first      = false;
	last_draws = draws;
	last_tex   = tex;
	last_amm   = amm;
	last_time  = now;
	bool holding = s.holding.load(std::memory_order_relaxed);
	// A menu or area can start populating textures without a preceding loading scene.
	// Only new requests can arm this hold. Do not retrigger on a stale backlog.
	static bool from_queue = false;
	static auto rearm = Clock::time_point {};
	const auto burst = AllScreens() ? s.burst.exchange(0, std::memory_order_acq_rel) : 0ull;
	if (!holding && burst && now >= rearm) {
		from_queue = true;
		holding = true;
		held3d = 0;
		hold_start = now;
		s.calm.store(0, std::memory_order_release);
		s.last_new.store(1, std::memory_order_release);
		s.holds.fetch_add(1, std::memory_order_relaxed);
		s.holding.store(true, std::memory_order_release);
		std::fprintf(stderr, "[cortina] cola nueva: %llu claves, %llu dibujos\n",
		             static_cast<unsigned long long>(burst), static_cast<unsigned long long>(d));
	}
	if (d < 400u) {
		// Tramo sin 3D: ventana de los ultimos 3 s (por tiempo, no por fotogramas seguidos).
		if (w_count == 256u) {
			const auto& old = window[(w_head + 256u - w_count) % 256u];
			w_ms -= old.ms;
			w_tex -= old.tex;
			w_amm -= old.amm;
			w_count--;
		}
		window[w_head] = {ms, t, a};
		w_head         = (w_head + 1u) % 256u;
		w_count++;
		w_ms += ms;
		w_tex += t;
		w_amm += a;
		while (w_count > 1u && w_ms - window[(w_head + 256u - w_count) % 256u].ms >= 3000) {
			const auto& old = window[(w_head + 256u - w_count) % 256u];
			w_ms -= old.ms;
			w_tex -= old.tex;
			w_amm -= old.amm;
			w_count--;
		}
		loaded = loaded || (w_tex >= (1024ull << 20u) && w_amm >= 16u);
	} else {
		// KYTY_LOAD_CURTAIN_EARLY=1: a veces la carga de texturas llega en el
		// primer fotograma 3D, no en la pantalla de carga (031614: 184 MiB
		// y 3791 dibujos tras 33 lotes AMM). Exigir el tramo previo sin 3D
		// evita activar la cortina en una rafaga de streaming durante la partida.
		static const bool early = [] {
			const char* value = std::getenv("KYTY_LOAD_CURTAIN_EARLY");
			return value != nullptr && value[0] == '1' && value[1] == 0;
		}();
		const bool first_3d_load = early && w_count != 0 && w_amm >= 16u && d >= 900u && t >= (128ull << 20u);
		if (!holding && (loaded || first_3d_load)) {
			holding    = true;
			held3d     = 0;
			hold_start = now;
			s.calm.store(0, std::memory_order_release);
			s.last_new.store(1, std::memory_order_release);
			s.holds.fetch_add(1, std::memory_order_relaxed);
			s.holding.store(true, std::memory_order_release);
			if (loaded) {
				std::fprintf(stderr, "[cortina] puesta: carga sin 3D con 1 GB de texturas y 16 lotes AMM en 3 s\n");
			} else {
				std::fprintf(stderr, "[cortina] puesta: primer 3D, %llu dibujos, %llu MiB de texturas tras %llu lotes AMM\n",
				             static_cast<unsigned long long>(d), static_cast<unsigned long long>(t >> 20u),
				             static_cast<unsigned long long>(w_amm));
			}
		}
		loaded  = false;
		w_count = 0;
		w_ms    = 0;
		w_tex = w_amm = 0;
	}
	if (!holding) {
		return false;
	}
	held3d += (from_queue || d >= 400u) ? 1u : 0u;
	const auto held_ms = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now - hold_start).count());
	// Pasados 16 fotogramas 3D la rafaga de la carga ya llego (llega en los 8 primeros): lo nuevo es
	// streaming normal y no hace falta esperar a una ronda sin claves nuevas.
	const auto calm    = s.calm.load(std::memory_order_acquire);
	const bool ready   = calm >= 4u && held3d >= 9u && (s.last_new.load(std::memory_order_acquire) == 0u || held3d >= 16u);
	if (ready || held_ms > limit_ms) {
		from_queue = false;
		rearm = now + std::chrono::milliseconds(750);
		s.holding.store(false, std::memory_order_release);
		s.fg_reset.store(2, std::memory_order_release); // los 2 primeros reales, sin interpolar contra la carga
		s.last_ms.store(held_ms, std::memory_order_relaxed);
		if (!ready) {
			s.timeouts.fetch_add(1, std::memory_order_relaxed);
			s.drain.store(true, std::memory_order_release);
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
