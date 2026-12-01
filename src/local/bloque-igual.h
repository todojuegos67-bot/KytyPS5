#pragma once
// (bloque-igual) KYTY_BLOQUE_IGUAL_AB=1 (convar-ab; apagado = igual que hoy): un bloque de etapa (slots + V#s resueltos)
// byte a byte IGUAL al ultimo que este hilo copio al anillo, en el MISMO command buffer (handle y generacion) y el mismo
// anillo, no se copia otra vez: el draw toma la direccion de esa copia (sigue viva: su command buffer aun no se envio).
// No es una cache: solo se compara con el anterior inmediato; la comparacion son los propios bytes (sin estado que
// pueda quedar viejo). Contadores: [bloque-igual] junto a la linea [medir-fases] (con KYTY_MEDIR_FASES=1).
#include "local/ab-interruptores.h"

#include <atomic>
#include <cstdint>
#include <cstring>

namespace BloqueIgual {

[[nodiscard]] inline bool On() {
	static std::atomic<int>* s = nullptr;
	if (s == nullptr) {
		if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
		s = AbInterruptores::Slot("KYTY_BLOQUE_IGUAL_AB");
	}
	return s->load(std::memory_order_relaxed) != 0;
}

constexpr uint32_t MaxDwords = 256;
struct Last {
	uint64_t command = 0, generation = 0, tick = 0, ring = 0, device = 0;
	uint32_t dwords  = 0;
	uint32_t data[MaxDwords] {};
};
inline thread_local Last t_last[2];
inline std::atomic<uint64_t> g_hits {0}, g_copies {0};

// Igual al ultimo del hilo (misma etapa, command, anillo): su direccion; 0 si no.
[[nodiscard]] inline uint64_t Find(uint32_t st, uint64_t command, uint64_t generation, uint64_t tick, uint64_t ring, const uint32_t* data,
                                   uint32_t dwords) {
	const auto& l = t_last[st & 1u];
	if (l.device == 0 || l.command != command || l.generation != generation || l.tick != tick || l.ring != ring || l.dwords != dwords ||
	    std::memcmp(l.data, data, uint64_t {dwords} * 4u) != 0) {
		g_copies.fetch_add(1, std::memory_order_relaxed);
		return 0;
	}
	g_hits.fetch_add(1, std::memory_order_relaxed);
	return l.device;
}
inline void Note(uint32_t st, uint64_t command, uint64_t generation, uint64_t tick, uint64_t ring, const uint32_t* data, uint32_t dwords,
                 uint64_t device) {
	auto& l = t_last[st & 1u];
	if (dwords > MaxDwords) {
		l.device = 0;
		return;
	}
	l.command = command, l.generation = generation, l.tick = tick, l.ring = ring, l.dwords = dwords, l.device = device;
	std::memcpy(l.data, data, uint64_t {dwords} * 4u);
}

} // namespace BloqueIgual
