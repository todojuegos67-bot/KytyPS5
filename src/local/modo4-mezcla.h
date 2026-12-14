#pragma once
// (modo4-mezcla, 12-14) KYTY_MODO4_MEZCLA: los draws con mezcla de color (CB_BLEND*_CONTROL.enable en un objetivo activo,
// sin blend_bypass) fuera del adelanto del modo 4 (KYTY_PAR_RENDER=6): el trabajador deja un hueco y el hilo de render los
// traduce en orden en la entrega, con el estado de las caches de ESE momento. Motivo: los parpadeos solo en transparencias.
//   0 (defecto): nada.  1: solo cuenta (draws del trabajador con mezcla / total).  2: hueco para los de mezcla.
// El informe sale con la linea [par-verifica] de resumen y en Speculation::Report ([modo4-mezcla]).
#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace Modo4Mezcla {
[[nodiscard]] inline int Mode() noexcept {
	static const int m = [] {
		const char* v = std::getenv("KYTY_MODO4_MEZCLA");
		return v == nullptr ? 0 : std::atoi(v);
	}();
	return m;
}
inline std::atomic<uint64_t> g_blend {0}, g_draws {0};
} // namespace Modo4Mezcla
