#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FOTOBUSCA_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FOTOBUSCA_H_
// (kyty-base-multihilo, paso 6b, docs §28) Emparejar un draw de la serie con su foto (mt/fotoEstado.h). Sin dependencias.
#include <cstddef>
#include <cstdint>

namespace Libs::Graphics::Mt::Foto {

// Tope de fotos por DCB (por encima: esos draws sin foto, contados) y tamano al que se recorta el vector tras una DCB
// grande (sin reservas que se queden para siempre).
inline constexpr size_t TopeFotos = 65536, RecorteFotos = 4096;

// La foto de `paquete` en la serie: la siguiente desde `cursor` con esa direccion. Primero en una ventana; si no esta, el
// resto (la serie se salto mas de una ventana de draws, p. ej. una lista nativa larga): `resync` = true. SIZE_MAX: sin
// foto (cursor igual). Generica (la usa tests/FotoEstadoSim.cpp): V = vector de punteros a algo con `paquete`.
inline constexpr size_t VentanaBusca = 256;
template <class V>
[[nodiscard]] inline size_t Busca(const V& fotos, size_t n, size_t& cursor, const uint32_t* paquete, bool& resync,
                                  bool sin_resync = false /* (solo el control de la simulacion) */) {
	resync   = false;
	size_t i = cursor;
	while (i < n && i < cursor + VentanaBusca && fotos[i]->paquete != paquete) ++i;
	if (i < n && fotos[i]->paquete == paquete) {
		cursor = i + 1;
		return i;
	}
	if (sin_resync) return SIZE_MAX;
	for (; i < n; ++i)
		if (fotos[i]->paquete == paquete) {
			resync = true;
			cursor = i + 1;
			return i;
		}
	return SIZE_MAX;
}

} // namespace Libs::Graphics::Mt::Foto

#endif
