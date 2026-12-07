#pragma once
// (bloques-nativo, FASE 1: SOLO MIDE) KYTY_BLOQUES_NATIVO_AB=1 en una ventana de KYTY_CONVAR_AB (o KYTY_BLOQUES_NATIVO=1
// siempre). Imagen identica: no cambia ningun bloque. Cuenta, de los V# de solo lectura que TableBlocks resuelve en cada
// draw/dispatch de tabla (buscar en la cache de buffers, vigilar, copiar a la anilla), cuantos caen enteros en los 4 arenas
// DefaultTagg del juego (TaggedFrameAllocator, 120 MiB; frame-nativo2.h): son los que la GPU podria leer por BDA directo
// del arena importado (device = base del VkBuffer importado + desplazamiento) sin capa del emulador. Linea
// [bloques-nativo] cada 10 s: V#/fot, % en arena, MB/fot de esos rangos, % de draws con TODOS sus V# en arena.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/ab-interruptores.h"
#include "local/frame-nativo2.h"

namespace Libs::Graphics {
void BloquesNativoDiscover(); // (bufferCache.cpp: bases de los arenas desde el asignador del juego)
} // namespace Libs::Graphics

namespace BloquesNativo {

[[nodiscard]] inline bool On() noexcept {
	static const bool always = [] {
		const char* v = std::getenv("KYTY_BLOQUES_NATIVO");
		return v != nullptr && std::atoi(v) != 0;
	}();
	if (always) return true;
	static std::atomic<int>* ab = nullptr;
	if (ab == nullptr) {
		if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
		ab = AbInterruptores::Slot("KYTY_BLOQUES_NATIVO_AB");
	}
	return ab->load(std::memory_order_relaxed) != 0;
}

// Solo el hilo de render (TableBlocks de rol 0).
struct Acc {
	uint64_t calls = 0, calls_all = 0, vs = 0, vs_arena = 0, bytes_arena = 0, vs_null = 0;
};
inline Acc  g;
inline bool g_call_all = true; // el draw en curso: todos sus V# en arena hasta ahora
inline bool g_in_call  = false;

inline void Begin() noexcept {
	g_in_call  = true;
	g_call_all = true;
}
inline void Read(uint64_t address, uint64_t size) noexcept {
	++g.vs;
	if (size == 0) {
		++g.vs_null;
		return;
	}
	bool in = false;
	for (int i = 0; i < FrameNativo2::kArenas; ++i) {
		const uint64_t b = FrameNativo2::Base(i);
		if (b != 0 && address >= b && size <= FrameNativo2::kArenaSize && address - b <= FrameNativo2::kArenaSize - size) {
			in = true;
			break;
		}
	}
	if (in) {
		++g.vs_arena;
		g.bytes_arena += size;
	} else {
		g_call_all = false;
	}
}
inline void End(uint64_t frames_now) noexcept {
	if (!g_in_call) return;
	g_in_call = false;
	++g.calls;
	if (g_call_all) ++g.calls_all;
	static uint64_t f0 = frames_now;
	static auto     t0 = std::chrono::steady_clock::now();
	static auto     td = t0;
	const auto      now = std::chrono::steady_clock::now();
	if (now - td > std::chrono::seconds(1)) { // bases de los arenas (una vez por segundo hasta tener las 4)
		td = now;
		Libs::Graphics::BloquesNativoDiscover();
	}
	if (now - t0 < std::chrono::seconds(10)) return;
	const double f = frames_now > f0 ? static_cast<double>(frames_now - f0) : 1.0;
	const double v = g.vs != 0 ? static_cast<double>(g.vs) : 1.0;
	int          bases = 0;
	for (int i = 0; i < FrameNativo2::kArenas; ++i) bases += FrameNativo2::Base(i) != 0;
	std::printf("[bloques-nativo] fase 1 (solo mide): %.0f llamadas/fot con bloque, V# de solo lectura %.0f/fot: en arena"
	            " DefaultTagg %.1f %% (%.2f MB/fot), nulos %.1f %%; llamadas con TODOS sus V# en arena %.1f %%; arenas"
	            " conocidos %d/%d\n",
	            g.calls / f, g.vs / f, 100.0 * g.vs_arena / v, g.bytes_arena / f / 1e6, 100.0 * g.vs_null / v,
	            g.calls ? 100.0 * g.calls_all / g.calls : 0.0, bases, FrameNativo2::kArenas);
	std::fflush(stdout);
	g  = {};
	f0 = frames_now;
	t0 = now;
}

} // namespace BloquesNativo
