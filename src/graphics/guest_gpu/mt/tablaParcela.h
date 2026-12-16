#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_TABLAPARCELA_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_TABLAPARCELA_H_
// (int-weave2-b) Puente B -> C: lo que el worker resolvio por mt/tablaPolitica.h se publica con Weave::Constructor
// (mt/weaveParcela.h, parte C). Por V#: Lee las paginas que la draw lee (la prueba de C encuentra una escritura de la GPU
// posterior) y Escribe las que marca escritas (van al Anillo al empalmar). El gancho de copia lineal (0x141) es
// Clase::Accion: el worker lo graba EN SU SITIO como un hecho sin draw, con sus paginas destino escritas; NO es hueco.
#include "graphics/guest_gpu/mt/tablaPolitica.h"
#include "graphics/guest_gpu/mt/weaveParcela.h"

namespace Libs::Graphics::Mt::TablaPol {

inline constexpr uint32_t PaqueteCopiaLineal = 0x141; // (corteT.h: 0x140 + 1, el gancho de copia lineal)
[[nodiscard]] constexpr Weave::Clase ClaseGancho(uint32_t op) noexcept {
	return op == PaqueteCopiaLineal ? Weave::Clase::Accion : Weave::Clase::Hueco;
}

// Una draw de tabla resuelta entera por el worker. false: sin sitio (dejar la parcela).
template <class C>
[[nodiscard]] bool PublicaDraw(C& c, const Slot* s, uint32_t n, uint32_t seg, uint32_t fin, uint64_t salida) {
	for (uint32_t i = 0; i < n; ++i) {
		if (s[i].tam == 0) continue;
		for (uint64_t p = s[i].dir >> 12; p <= (s[i].dir + s[i].tam - 1) >> 12; ++p) {
			c.Lee(p);
			if (s[i].marca && !c.Escribe(p, 1)) return false;
		}
	}
	return c.Hecho(seg, fin, true, salida);
}

// El gancho de copia lineal como Accion: lee el origen, escribe el destino (en orden al empalmar).
template <class C>
[[nodiscard]] bool PublicaCopiaLineal(C& c, uint64_t dst, uint64_t src, uint64_t bytes, uint32_t seg, uint32_t fin,
                                      uint64_t salida) {
	if (bytes == 0) return c.Hecho(seg, fin, false, salida);
	for (uint64_t p = src >> 12; p <= (src + bytes - 1) >> 12; ++p) c.Lee(p);
	for (uint64_t p = dst >> 12; p <= (dst + bytes - 1) >> 12; ++p)
		if (!c.Escribe(p, 1)) return false;
	return c.Hecho(seg, fin, false, salida);
}

} // namespace Libs::Graphics::Mt::TablaPol
#endif
