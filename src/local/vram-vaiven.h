#pragma once
// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-port.
// (vram-vaiven) Fin del vaiven de la VRAM. Logs 20261221-014852-678 (4K, 16 GB) y 20261221-021153-372 (8 GB simulados):
// con el juego por encima de su tope, el colector expulsaba todo lo que llevaba 2 s sin usarse y el juego lo volvia a
// pedir al girar la camara: 9479 texturas y 21 GB expulsados en ~12 min a 4K (289 MiB cada 10 s) y otro tanto vuelto a
// crear, el uso subiendo y bajando entre 11,0 y 12,9 GB con el tope quieto en 10,8-11,2 GB, y huecos en los bloques.
// Expulsar lo que vuelve no baja nada: solo sube texturas de mas y trocea la memoria.
//  - Lo que se expulsa se apunta con su ultimo uso; si se vuelve a crear en menos de 10 min, cuenta como RECARGADA y
//    aprende su hueco (cuanto llevaba sin usarse cuando volvio): esa textura ya no se expulsa hasta llevar el DOBLE de
//    ese hueco sin usarse (hasta 1 h). Cada una con su plazo: no caducan todas a la vez (eso seria otro vaiven).
//  - Lo que nunca vuelve sale como siempre (2 s sin uso, la regla de vram-prop). (Una edad minima global que se
//    doblaba cuando muchas volvian se probo en la simulacion y no cambiaba nada: el plazo por textura ya lo hace.)
//  - Con la memoria de video del proceso casi agotada (critico) nada de esto frena al colector: como antes.
// Las cercanas (ultimos VramProp::NearTicks) siguen sin tocarse nunca: esto solo quita candidatas, no anade ninguna.
// Politica pura (sin Vulkan) para simularla: tests/VramVaivenTests.cpp.

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <unordered_map>

namespace VramVaiven {

constexpr uint64_t TrackTicks  = 36000;  // 10 min a 60 fps: vuelve antes -> recargada
constexpr uint64_t MaxIdleTicks = 216000; // 1 h: el plazo mas largo de una textura

inline uint64_t Key(uint64_t address, uint64_t size) {
	return address ^ (size * 0x9E3779B97F4A7C15ull);
}

struct State {
	struct Guard {
		uint64_t min_idle = 0; // no se expulsa hasta llevar esto sin usarse
		uint64_t stamp    = 0; // cuando se aprendio (para olvidarla)
	};
	std::unordered_map<uint64_t, uint64_t> expelled; // clave -> su ultimo uso al salir
	std::unordered_map<uint64_t, Guard>    guarded;  // clave -> su plazo
	// La ventana (10 s) y los totales.
	uint64_t w_expelled = 0, w_expelled_bytes = 0, w_reloaded = 0, w_reloaded_bytes = 0, w_skipped = 0;
	uint64_t t_expelled = 0, t_expelled_bytes = 0, t_reloaded = 0, t_reloaded_bytes = 0;

	// El colector expulso esta textura (no la compactacion, que la rehace a proposito). last_use: su ultimo uso.
	void NoteExpelled(uint64_t key, uint64_t bytes, uint64_t last_use) {
		expelled[key] = last_use;
		w_expelled++;
		w_expelled_bytes += bytes;
		t_expelled++;
		t_expelled_bytes += bytes;
	}

	uint64_t last_gap = 0; // (de la ultima que volvio: fotogramas entre su ultimo uso y ahora)

	// Se crea una textura: true si es una expulsada que vuelve (aprende su plazo: el doble del hueco).
	bool NoteCreated(uint64_t key, uint64_t bytes, uint64_t tick) {
		const auto it = expelled.find(key);
		if (it == expelled.end()) return false;
		const uint64_t gap = tick > it->second ? tick - it->second : 0;
		expelled.erase(it);
		last_gap = gap;
		if (gap >= TrackTicks) return false;
		auto& guard    = guarded[key];
		guard.min_idle = std::max(guard.min_idle, std::min(gap * 2, MaxIdleTicks));
		guard.stamp    = tick;
		w_reloaded++;
		w_reloaded_bytes += bytes;
		t_reloaded++;
		t_reloaded_bytes += bytes;
		return true;
	}

	// ¿Puede el colector expulsarla? No si lleva sin usarse menos que su plazo. critical: como antes.
	bool Allows(uint64_t key, uint64_t last_use, uint64_t tick, bool critical) {
		if (critical) return true;
		const auto it = guarded.find(key);
		if (it != guarded.end() && last_use + it->second.min_idle >= tick) {
			w_skipped++;
			return false;
		}
		return true;
	}

	// Lo mismo sin contar (para clasificar lejanas por bloque).
	[[nodiscard]] bool Holds(uint64_t key, uint64_t last_use, uint64_t tick) const {
		const auto it = guarded.find(key);
		return it != guarded.end() && last_use + it->second.min_idle >= tick;
	}

	[[nodiscard]] uint64_t Guarded() const { return guarded.size(); }

	// Fin de la ventana de 10 s: olvida lo viejo y pone a cero la ventana.
	void EndWindow(uint64_t tick) {
		for (auto it = expelled.begin(); it != expelled.end();) it = tick >= it->second + TrackTicks ? expelled.erase(it) : std::next(it);
		// (Un plazo se olvida 1 h despues del doble de si mismo sin volver a aprenderse.)
		for (auto it = guarded.begin(); it != guarded.end();)
			it = tick >= it->second.stamp + 2 * it->second.min_idle + MaxIdleTicks ? guarded.erase(it) : std::next(it);
		w_expelled = w_expelled_bytes = w_reloaded = w_reloaded_bytes = w_skipped = 0;
	}
};

} // namespace VramVaiven
