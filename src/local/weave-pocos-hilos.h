#pragma once
// (weave-pocos-hilos) El weave en CPUs de 6, 8 y 10 hilos: cuantos workers, su prioridad y el arbitro que lo apaga solo
// si no gana. Todo lo de aqui es puro (sin el emulador): weave.cpp lo usa y tools/weave-pocos-hilos-test.cpp lo prueba.
//
// Datos (logs 20261220-213620-557 y 192647-913, 12 hilos simulados, 4 workers; tools/weave-sim-pocos-hilos.py):
// - el hilo GPU haciendo un draw el mismo cuesta ~0,58 us; un worker gasta ~1,7 us (1,5-2,0) por draw empalmado y el
//   lector ~0,17 us por draw leido: el weave gasta ~3 veces la CPU que le quita al hilo GPU. Solo gana con CPU libre.
// - con el spin gate cerrado quedan 5,3-11,3 de 12 CPUs libres: el proceso sin los giros usa ~3-6 CPUs logicas, de ellas
//   ~1,2 los workers y el lector y ~0,5-0,8 el hilo GPU. Lo demas (juego, grabacion, subidas, driver) ~1,5-4,7.
// - un hilo del weave en el hermano SMT del nucleo del hilo GPU lo frena mas de lo que le quita (el modelo pierde con
//   cualquier freno SMT del 10 al 30 %): el nucleo del hilo GPU sigue entero para el.
// Modelo, ms del hilo GPU por fotograma con 10.000-13.000 draws (sin weave 11,6-13,3 ms): 16 hilos 8 workers -2,6/-4,0;
// 12 hilos 4 workers -2,6/-3,8; 10 hilos 3 workers -1,9/-3,4 (2 workers -1,5/-2,3); 8 hilos 2 workers -0,8/-2,3
// (1 worker -0,4/-0,7); 6 hilos 2 workers +0,4/-1,0 segun cuanto llenen el juego las 4 CPUs que le quedan, y ahi ademas
// el nucleo guardado para el hilo GPU le deja al juego 4 CPUs de 6 (sin weave, ~5,3): no esta demostrado, se aparta
// (KYTY_WEAVE_WORKERS lo fuerza). Con 8-11 el arbitro (abajo) mide en la partida si gana y, si no, lo apaga.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <vector>

namespace Weave::PocosHilos {

// Los workers por las CPUs logicas de la clase de rendimiento (antes de guardar el nucleo del hilo GPU). `pocos`: la
// tabla de pocos hilos (Windows; Linux sigue con la de antes). 12 o mas: como antes (las logicas menos 8, como mucho 8).
// Con la tabla de pocos hilos: 10-11 -> 3, 8-9 -> 2, menos de 8 -> 0 (se aparta). Sin ella: 10-11 -> 2-3 y menos de 10
// -> 0, como antes.
[[nodiscard]] constexpr uint32_t AutoWorkers(uint32_t cpus, bool pocos, uint32_t max_workers = 8) noexcept {
	if (cpus >= 12) return std::min(max_workers, cpus - 8);
	if (!pocos) return cpus > 8 ? std::min(max_workers, cpus - 8) : 0u; // (la de antes: 10-11 -> 2-3, si no 0)
	if (cpus >= 10) return std::min(max_workers, 3u);
	if (cpus >= 8) return std::min(max_workers, 2u);
	return 0;
}
// Con pocos hilos (la tabla de pocos y menos de 12 CPUs): workers con prioridad baja y el arbitro encendido por defecto.
[[nodiscard]] constexpr bool Pocos(uint32_t cpus, bool pocos) noexcept {
	return pocos && cpus < 12;
}

// La subida de prioridad de un worker mientras alguien le espera dentro de un draw (Hold::Open, Pause): con prioridad baja
// un hilo del juego puede quitarle la CPU a mitad de un draw y el hilo GPU, que espera a que salga, se quedaria parado un
// turno entero del planificador (un tiron). Cuenta las esperas: la primera la sube (`set(worker, true)`), la ultima la
// baja (`set(worker, false)`), bajo un cerrojo por worker para que dos esperas a la vez no crucen sus llamadas.
template <uint32_t Workers>
class Boosts {
public:
	template <typename Set>
	void Up(uint32_t worker, Set&& set) {
		const std::lock_guard lock(m_mutex[worker]);
		if (m_count[worker]++ == 0) set(worker, true);
	}
	template <typename Set>
	void Down(uint32_t worker, Set&& set) {
		const std::lock_guard lock(m_mutex[worker]);
		if (m_count[worker] != 0 && --m_count[worker] == 0) set(worker, false);
	}
	[[nodiscard]] uint32_t Count(uint32_t worker) {
		const std::lock_guard lock(m_mutex[worker]);
		return m_count[worker];
	}

private:
	std::array<std::mutex, Workers> m_mutex;
	std::array<uint32_t, Workers>   m_count {};
};

// --- El arbitro (KYTY_WEAVE_ARBITRO) ---
//
// En la partida, con carga de verdad (al menos `min_draws` draws de tabla por fotograma), alterna ventanas sin weave y con
// weave (pares ABBA, para que una deriva de la escena no favorezca a ninguno) y mide en cada una el hilo de render: su
// tiempo ocupado por fotograma (el fotograma menos su espera de trabajo del juego) y el fotograma. Con `pairs` pares
// validos decide: se queda encendido si la mediana de lo que gana el hilo de render es al menos `min_gain` y el
// fotograma no empeora mas de `max_frame_loss`; si no, apagado el resto de la sesion. Un par vale si sus dos ventanas
// tienen carga, ningun fotograma pasa de `slow_ms` (cargas, tirones) y sus draws por fotograma no difieren mas de
// `max_draw_diff`. Con poca carga espera encendido (menus, cargas: el weave ahi apenas cambia nada).
struct Settings {
	uint32_t warm_frames   = 1800; // fotogramas desde el arranque del weave antes de mirar (precarga, primeras cargas)
	uint32_t look_frames   = 60;   // ventana para ver si hay carga antes de empezar un par
	uint32_t window_frames = 90;   // cada ventana del par
	uint32_t skip_frames   = 20;   // los primeros de cada ventana no cuentan (el lector se pone al paso)
	uint32_t pairs         = 4;    // pares validos para decidir
	uint32_t max_bad_pairs = 24;   // pares no validos antes de rendirse (se queda como esta, encendido)
	double   min_draws      = 6000.0; // (escenas pesadas: donde el hilo de render manda; en las ligeras da casi igual)
	double   min_gain       = 0.03;
	double   max_frame_loss = 0.01;
	double   max_draw_diff  = 0.15;
	double   slow_ms        = 50.0;
};

// Lo que el hilo GPU le da en cada envio de la cola 0: su reloj, los fotogramas (flips), su tiempo esperando trabajo del
// juego y los draws de tabla, todo acumulado.
struct Sample {
	int64_t  now_ns  = 0;
	uint64_t flips   = 0;
	int64_t  idle_ns = 0;
	uint64_t draws   = 0;
};

struct Window {
	double busy_ms = 0, frame_ms = 0, draws = 0, max_frame_ms = 0;
};

enum class Phase : uint8_t { Warm, Looking, Testing, KeptOn, TurnedOff, GaveUp };
enum class Event : uint8_t { None, PairDone, PairBad, DecidedOn, DecidedOff, GaveUp };

class Arbiter {
public:
	explicit Arbiter(Settings settings = {}) noexcept: m_s(settings) {}

	// Un envio: si el weave debe ir encendido ahora. `max_frame(from, to)`: el fotograma mas largo (ns) entre los flips
	// from y to (los del anillo de flips). Lo que pasa queda en LastEvent() hasta la siguiente llamada.
	template <typename MaxFrame>
	bool Feed(const Sample& s, MaxFrame&& max_frame) {
		m_event = Event::None;
		switch (m_phase) {
			case Phase::KeptOn:
			case Phase::GaveUp: return true;
			case Phase::TurnedOff: return false;
			case Phase::Warm:
				if (!m_started) {
					m_started = true;
					m_warm_from = s.flips;
				}
				if (s.flips - m_warm_from >= m_s.warm_frames) Look(s);
				return true;
			case Phase::Looking:
				if (s.flips - m_mark.flips >= m_s.look_frames) {
					const auto w = Measure(m_mark, s, max_frame);
					if (w.draws >= m_s.min_draws && w.max_frame_ms <= m_s.slow_ms) {
						m_window = 0;
						BeginWindow(s);
					} else {
						Look(s);
					}
				}
				return true;
			case Phase::Testing: return Test(s, max_frame);
		}
		return true;
	}

	[[nodiscard]] Phase Current() const noexcept { return m_phase; }
	[[nodiscard]] Event LastEvent() const noexcept { return m_event; }
	// El ultimo par (sin weave, con weave) y las medianas de la decision.
	[[nodiscard]] const Window& Off() const noexcept { return m_last_off; }
	[[nodiscard]] const Window& On() const noexcept { return m_last_on; }
	[[nodiscard]] double BusyGain() const noexcept { return m_busy_gain; }
	[[nodiscard]] double FrameGain() const noexcept { return m_frame_gain; }
	[[nodiscard]] uint32_t GoodPairs() const noexcept { return static_cast<uint32_t>(m_gains.size()); }
	[[nodiscard]] uint32_t BadPairs() const noexcept { return m_bad; }
	[[nodiscard]] const Settings& Config() const noexcept { return m_s; }
	// Si la ventana en curso del par es sin weave (para el registro).
	[[nodiscard]] bool WindowOff() const noexcept { return WantOff(m_window); }

	// Mediana (la de dos centrales en medio).
	[[nodiscard]] static double Median(std::vector<double> v) {
		if (v.empty()) return 0.0;
		std::sort(v.begin(), v.end());
		const size_t n = v.size();
		return n % 2 != 0 ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
	}

private:
	// El orden ABBA: par par = sin, con; par impar = con, sin. `window` 0 o 1 del par.
	[[nodiscard]] bool WantOff(uint32_t window) const noexcept {
		const bool even = (m_gains.size() + m_bad) % 2 == 0;
		return even ? window == 0 : window == 1;
	}
	void Look(const Sample& s) {
		m_phase = Phase::Looking;
		m_mark  = s;
	}
	void BeginWindow(const Sample& s) {
		m_phase       = Phase::Testing;
		m_window_from = s.flips;
		m_measuring   = false;
	}
	template <typename MaxFrame>
	Window Measure(const Sample& a, const Sample& b, MaxFrame&& max_frame) const {
		Window     w;
		const auto frames = static_cast<double>(std::max<uint64_t>(b.flips - a.flips, 1));
		const auto wall   = static_cast<double>(std::max<int64_t>(b.now_ns - a.now_ns, 0));
		const auto idle   = static_cast<double>(std::max<int64_t>(b.idle_ns - a.idle_ns, 0));
		w.frame_ms        = wall / frames / 1e6;
		w.busy_ms         = std::max(wall - idle, 0.0) / frames / 1e6;
		w.draws           = static_cast<double>(b.draws - a.draws) / frames;
		w.max_frame_ms    = static_cast<double>(max_frame(a.flips, b.flips)) / 1e6;
		return w;
	}
	template <typename MaxFrame>
	bool Test(const Sample& s, MaxFrame&& max_frame) {
		const bool off = WantOff(m_window);
		if (!m_measuring) {
			if (s.flips - m_window_from >= m_s.skip_frames) {
				m_measuring = true;
				m_mark      = s;
			}
			return !off;
		}
		if (s.flips - m_window_from < m_s.window_frames) return !off;
		const Window w = Measure(m_mark, s, max_frame);
		(off ? m_off : m_on) = w;
		if (m_window == 0) {
			m_window = 1;
			BeginWindow(s);
			return !WantOff(1);
		}
		// El par completo.
		const bool good = m_off.draws >= m_s.min_draws && m_on.draws >= m_s.min_draws &&
		                  m_off.max_frame_ms <= m_s.slow_ms && m_on.max_frame_ms <= m_s.slow_ms &&
		                  std::abs(m_on.draws - m_off.draws) <= m_s.max_draw_diff * std::max(m_on.draws, m_off.draws) &&
		                  m_off.busy_ms > 0.0 && m_off.frame_ms > 0.0;
		m_last_off = m_off;
		m_last_on  = m_on;
		if (good) {
			m_gains.push_back((m_off.busy_ms - m_on.busy_ms) / m_off.busy_ms);
			m_frame_gains.push_back((m_off.frame_ms - m_on.frame_ms) / m_off.frame_ms);
			m_event = Event::PairDone;
		} else {
			++m_bad;
			m_event = Event::PairBad;
		}
		if (m_gains.size() >= m_s.pairs) {
			m_busy_gain  = Median(m_gains);
			m_frame_gain = Median(m_frame_gains);
			const bool on = m_busy_gain >= m_s.min_gain && m_frame_gain >= -m_s.max_frame_loss;
			m_phase       = on ? Phase::KeptOn : Phase::TurnedOff;
			m_event       = on ? Event::DecidedOn : Event::DecidedOff;
			return on;
		}
		if (m_bad >= m_s.max_bad_pairs) {
			m_phase = Phase::GaveUp;
			m_event = Event::GaveUp;
			return true;
		}
		// Otro par cuando vuelva a haber carga (encendido mientras mira).
		Look(s);
		return true;
	}

	Settings            m_s;
	Phase               m_phase = Phase::Warm;
	Event               m_event = Event::None;
	bool                m_started = false, m_measuring = false;
	uint64_t            m_warm_from = 0, m_window_from = 0;
	uint32_t            m_window = 0, m_bad = 0;
	Sample              m_mark;
	Window              m_off, m_on, m_last_off, m_last_on;
	std::vector<double> m_gains, m_frame_gains;
	double              m_busy_gain = 0.0, m_frame_gain = 0.0;
};

} // namespace Weave::PocosHilos
