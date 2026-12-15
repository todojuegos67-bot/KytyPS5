#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FOTOBUSCA_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FOTOBUSCA_H_
// (kyty-base-multihilo, paso 6b, docs §28) Emparejar un draw de la serie con su foto (mt/fotoEstado.h). Sin dependencias.
#include <cstddef>
#include <cstdint>

namespace Libs::Graphics::Mt::Foto {

// La foto de `paquete` en la serie: la siguiente desde `cursor` con esa direccion, dentro de una ventana (un tramo que la
// serie no recorre por este camino, p. ej. una lista nativa, deja fotos sin usar). SIZE_MAX: sin foto (cursor igual).
// Generica (la usa tests/FotoEstadoSim.cpp): V = vector de punteros a algo con `paquete`.
inline constexpr size_t VentanaBusca = 256;
template <class V>
[[nodiscard]] inline size_t Busca(const V& fotos, size_t n, size_t& cursor, const uint32_t* paquete) {
	size_t i = cursor;
	while (i < n && i < cursor + VentanaBusca && fotos[i]->paquete != paquete) ++i;
	if (i >= n || fotos[i]->paquete != paquete) return SIZE_MAX;
	cursor = i + 1;
	return i;
}

} // namespace Libs::Graphics::Mt::Foto

#endif
