#pragma once
// KYTY_CAJA_NEGRA (diagnostico): nucleo sin dependencias del anillo de la caja negra, para que el
// mismo codigo se pruebe fuera del emulador (tools/caja-negra-sim). Ver blackBox.h.
//
// Anillo de eventos de capacidad fija (memoria acotada: Capacity * sizeof(Slot)), escrito por los
// hilos que graban dibujos (varios productores: fetch_add del cursor) y leido en cualquier momento
// por el volcado (F10, deteccion de glitch) sin parar a nadie: cada hueco lleva un numero de
// secuencia (seqlock). Escritura: seq = 2i+1, datos, seq = 2i+2 (release). Lectura del evento i:
// seq == 2i+2 (acquire), copia, seq otra vez igual: si no, el hueco se estaba reescribiendo y el
// evento se descarta (nunca se lee un evento a medias). Todos los campos son atomicos relajados:
// sin carreras de datos en el sentido de C++.
//
// Totales: tabla abierta (clave = motivo, hash A, hash B) con cuenta y ultimo fotograma. Un mismo
// (motivo, shader) se apunta en el anillo una sola vez por fotograma (los demas solo cuentan), asi
// el anillo guarda la variedad y no se llena con miles de repeticiones del mismo dibujo.

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace Kyty::BlackBoxCore {

enum Reason : uint8_t {
	ReasonPlaceholderPending = 0, // textura bindless pendiente: el juego muestrea el hueco de reserva
	ReasonBindlessRejected,       // descriptor bindless rechazado (formato/tipo): hueco de reserva
	ReasonShaderSkipList,         // shader en la lista --skip-shaders: su dibujo no se hace
	ReasonShaderGaveUp,           // shader abandonado (gave-up): su dibujo/dispatch no se hace
	ReasonFirstUse,               // primer uso sin recursos materializados (skip-resources): saltado
	ReasonRefresh,                // recursos no legibles al refrescar: saltado
	ReasonPipelinePending,        // pipeline compilandose: dibujo saltado ese fotograma
	ReasonFallback,               // traduccion por el camino de respaldo (dispatcher CFG)
	ReasonCsFail,                 // pipeline que fallo al crearse (cs-fallo)
	ReasonSuspectShaderDraw,      // dibujo/dispatch de un shader marcado por uno de los anteriores
	ReasonRtSuspect,              // RT0 con formato o tamano sospechoso
	ReasonDraw,                   // (KYTY_CAJA_NEGRA=2) cualquier dibujo, para el volcado F10
	ReasonCount
};

inline const char* ReasonName(uint32_t r) {
	static const char* const names[] = {"reserva-pendiente", "bindless-rechazada", "lista-skip",
	                                    "abandonado",        "primer-uso-saltado", "refresh-saltado",
	                                    "pipeline-pendiente", "respaldo-dispatcher", "cs-fallo",
	                                    "dibujo-shader-marcado", "rt-sospechoso",   "dibujo"};
	return r < ReasonCount ? names[r] : "?";
}

// KYTY_CAJA_SALTO_PUNTUAL=1: un salto de primer uso o de refresco es de UN dibujo/dispatch (el
// siguiente uso del shader ya pasa por el refresco y se hace: pipelineCache.cpp, Get). Sin el flag
// el shader quedaba marcado para siempre y cada dispatch posterior, ya ejecutado, salia como
// "dibujo-shader-marcado (primer-uso-saltado)" en todos los flips (falso positivo del detector).
// Con el flag esos dos motivos solo apuntan el salto en si; el resto sigue marcando como antes.
inline bool MarkSticky(uint32_t reason, bool salto_puntual) {
	if (!salto_puntual) return true;
	return reason != ReasonFirstUse && reason != ReasonRefresh;
}

struct Event {
	uint64_t a      = 0; // VS o CS (o clave bindless)
	uint64_t b      = 0; // PS (o formato/binding)
	uint64_t pass   = 0; // hash del marcador del juego abierto (0: ninguno)
	uint32_t frame  = 0; // flip del juego
	uint32_t extra  = 0; // segun motivo (motivo del shader marcado, formato RT...)
	uint16_t rect[4] = {0, 0, 0, 0}; // x0,y0,x1,y1 en 1/65535 del RT (0,0,0,0: desconocido)
	uint8_t  reason = 0;
	uint8_t  kind   = 0; // 0 dibujo, 1 dispatch, 2 shader/recurso
	uint16_t pad    = 0;
};
static_assert(sizeof(Event) == 48);

inline constexpr uint32_t EventWords = sizeof(Event) / 8u;

template <uint32_t CapacityLog2>
class Ring {
public:
	static constexpr uint64_t Capacity = 1ull << CapacityLog2;

	uint64_t Push(const Event& e) noexcept {
		const uint64_t i = m_head.fetch_add(1, std::memory_order_relaxed);
		Slot&          s = m_slots[i & (Capacity - 1u)];
		s.seq.store(2u * i + 1u, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		uint64_t words[EventWords];
		__builtin_memcpy(words, &e, sizeof(e));
		for (uint32_t w = 0; w < EventWords; w++) {
			s.words[w].store(words[w], std::memory_order_relaxed);
		}
		s.seq.store(2u * i + 2u, std::memory_order_release);
		return i;
	}

	// Numero de eventos escritos (o en escritura) hasta ahora.
	uint64_t Head() const noexcept { return m_head.load(std::memory_order_acquire); }

	// Lee el evento i entero o devuelve false (aun no escrito, sobrescrito o escribiendose).
	bool Read(uint64_t i, Event& out) const noexcept {
		const Slot&    s  = m_slots[i & (Capacity - 1u)];
		const uint64_t q1 = s.seq.load(std::memory_order_acquire);
		if (q1 != 2u * i + 2u) {
			return false;
		}
		uint64_t words[EventWords];
		for (uint32_t w = 0; w < EventWords; w++) {
			words[w] = s.words[w].load(std::memory_order_relaxed);
		}
		std::atomic_thread_fence(std::memory_order_acquire);
		if (s.seq.load(std::memory_order_relaxed) != q1) {
			return false;
		}
		__builtin_memcpy(&out, words, sizeof(out));
		return true;
	}

private:
	struct Slot {
		std::atomic<uint64_t> seq {0};
		std::atomic<uint64_t> words[EventWords] {};
	};
	alignas(64) std::atomic<uint64_t> m_head {0};
	std::array<Slot, Capacity> m_slots {};
};

// Tabla de totales (motivo, a, b): cuenta, ultimo fotograma apuntado en el anillo y pase.
template <uint32_t CapacityLog2>
class Totals {
public:
	static constexpr uint32_t Capacity = 1u << CapacityLog2;

	struct Row {
		uint64_t a, b, pass, count;
		uint32_t reason, extra;
	};

	// Cuenta un caso; devuelve true si es el primero de su clave en este fotograma (va al anillo).
	bool Note(uint32_t reason, uint64_t a, uint64_t b, uint64_t pass, uint32_t extra,
	          uint32_t frame) noexcept {
		const uint64_t key = Key(reason, a, b);
		uint32_t       h   = static_cast<uint32_t>(key ^ (key >> 29u)) & (Capacity - 1u);
		for (uint32_t probe = 0; probe < 256u; probe++, h = (h + 1u) & (Capacity - 1u)) {
			Entry&   e   = m_entries[h];
			uint64_t cur = e.key.load(std::memory_order_acquire);
			if (cur == 0) {
				uint64_t expected = 0;
				if (e.key.compare_exchange_strong(expected, key, std::memory_order_acq_rel)) {
					e.a.store(a, std::memory_order_relaxed);
					e.b.store(b, std::memory_order_relaxed);
					e.pass.store(pass, std::memory_order_relaxed);
					e.reason.store(reason, std::memory_order_relaxed);
					e.extra.store(extra, std::memory_order_relaxed);
					e.ready.store(1, std::memory_order_release);
					cur = key;
				} else {
					cur = expected;
				}
			}
			if (cur != key) {
				continue;
			}
			e.count.fetch_add(1, std::memory_order_relaxed);
			const uint32_t f1   = frame + 1u; // 0: nunca
			uint32_t       last = e.last_frame.load(std::memory_order_relaxed);
			while (last != f1) {
				if (e.last_frame.compare_exchange_weak(last, f1, std::memory_order_relaxed)) {
					return true;
				}
			}
			return false;
		}
		m_full.fetch_add(1, std::memory_order_relaxed);
		return true; // sin hueco: al anillo siempre (nunca se pierde un caso; puede repetirse)
	}

	template <class F>
	void ForEach(F&& f) const {
		for (const Entry& e: m_entries) {
			if (e.ready.load(std::memory_order_acquire) == 0) {
				continue;
			}
			Row r {e.a.load(std::memory_order_relaxed), e.b.load(std::memory_order_relaxed),
			       e.pass.load(std::memory_order_relaxed), e.count.load(std::memory_order_relaxed),
			       e.reason.load(std::memory_order_relaxed), e.extra.load(std::memory_order_relaxed)};
			f(r);
		}
	}
	uint64_t Full() const noexcept { return m_full.load(std::memory_order_relaxed); }

	static uint64_t Key(uint32_t reason, uint64_t a, uint64_t b) noexcept {
		uint64_t k = (a * 0x9e3779b97f4a7c15ull) ^ (b + 0x632be59bd9b4e019ull + (a << 6u)) ^
		             (static_cast<uint64_t>(reason) * 0xff51afd7ed558ccdull);
		k ^= k >> 33u;
		return k | 1u; // nunca 0 (hueco libre)
	}

private:
	struct Entry {
		std::atomic<uint64_t> key {0}, a {0}, b {0}, pass {0}, count {0};
		std::atomic<uint32_t> reason {0}, extra {0}, last_frame {0}, ready {0};
	};
	std::array<Entry, Capacity> m_entries {};
	std::atomic<uint64_t>       m_full {0};
};

// Conjunto de shaders marcados (abandonados, de respaldo, cs-fallo...): hash -> motivo.
// Lectura sin bloqueo en cada dibujo; insercion por CAS (hilos de compilacion).
template <uint32_t CapacityLog2>
class ShaderMarks {
public:
	static constexpr uint32_t Capacity = 1u << CapacityLog2;
	void Mark(uint64_t hash, uint32_t reason) noexcept {
		if (hash == 0) return;
		uint32_t h = Slot(hash);
		for (uint32_t probe = 0; probe < 32u; probe++, h = (h + 1u) & (Capacity - 1u)) {
			uint64_t expected = 0;
			if (m_hash[h].compare_exchange_strong(expected, hash, std::memory_order_acq_rel) ||
			    expected == hash) {
				m_reason[h].store(reason + 1u, std::memory_order_release);
				m_any.store(true, std::memory_order_release);
				return;
			}
		}
	}
	// Motivo + 1, o 0 si no esta marcado.
	uint32_t Find(uint64_t hash) const noexcept {
		if (hash == 0 || !m_any.load(std::memory_order_relaxed)) return 0;
		uint32_t h = Slot(hash);
		for (uint32_t probe = 0; probe < 32u; probe++, h = (h + 1u) & (Capacity - 1u)) {
			const uint64_t cur = m_hash[h].load(std::memory_order_acquire);
			if (cur == hash) return m_reason[h].load(std::memory_order_acquire);
			if (cur == 0) return 0;
		}
		return 0;
	}

private:
	static uint32_t Slot(uint64_t hash) noexcept {
		return static_cast<uint32_t>((hash * 0x9e3779b97f4a7c15ull) >> 40u) & (Capacity - 1u);
	}
	std::array<std::atomic<uint64_t>, Capacity> m_hash {};
	std::array<std::atomic<uint32_t>, Capacity> m_reason {};
	std::atomic<bool>                           m_any {false};
};

// Tiempo de cada fotograma (para "los ultimos 3 s"): anillo de 4096 flips.
class FrameClock {
public:
	static constexpr uint32_t Capacity = 4096;
	void Set(uint32_t frame, uint64_t ms) noexcept {
		m_ms[frame & (Capacity - 1u)].store((static_cast<uint64_t>(frame) << 40u) | (ms & ((1ull << 40u) - 1u)),
		                                    std::memory_order_release);
	}
	// Primer fotograma con hora >= since_ms entre [last - Capacity + 1, last].
	uint32_t FirstSince(uint32_t last, uint64_t since_ms) const noexcept {
		uint32_t first = last;
		for (uint32_t back = 0; back < Capacity - 1u && back <= last; back++) {
			const uint32_t f = last - back;
			const uint64_t v = m_ms[f & (Capacity - 1u)].load(std::memory_order_acquire);
			if ((v >> 40u) != (f & 0xffffffu) || (v & ((1ull << 40u) - 1u)) < since_ms) break;
			first = f;
		}
		return first;
	}

private:
	std::array<std::atomic<uint64_t>, Capacity> m_ms {};
};

} // namespace Kyty::BlackBoxCore
