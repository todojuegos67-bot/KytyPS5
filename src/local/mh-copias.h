#pragma once
// (MH-COPIAS, 12-14) Contrato T de kyty-mh-copias para el render multihilo (docs/DISENO-MULTIHILO.md §8, docs/MH-COPIAS.md).
// CanReadGuestDirect: se llama desde un hilo de traduccion (solo cargas atomicas: sin cerrojos, sin mprotect, sin Vulkan).
// Devuelve el arena importado (lectura en el sitio por BDA, sin copia al anillo) solo si se cumplen las tres condiciones
// que dan la semantica del PS5:
//  1) KYTY_MH_LECTURA_DIRECTA=1 (APAGADO por defecto hasta validarlo con KYTY_MT_VERIFICA=1 a 0 diferencias);
//  2) FRAME-NATIVO2 en modo VIVO con algun arena importado (FrameNativo2::Active(): etiquetas de fin escritas cuando la
//     GPU acaba de verdad, como en el PS5; con etiquetas al traducir el juego reescribe antes de que la GPU lea);
//  3) el rango entero dentro de un arena importado y lejos del final (FindSafe).
// Si no: "copia necesaria" (RingCopy en el subanillo del hilo, como hoy). Simulacion del protocolo:
// tools/mh-copias/sim-etiquetas.cpp (0 diferencias con etiquetas al acabar la GPU; diferencias con etiquetas al traducir).
#include <cstdint>
#include <cstdlib>

#include "local/frame-nativo2.h"

namespace MhCopias {

[[nodiscard]] inline bool LecturaDirectaOn() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MH_LECTURA_DIRECTA");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

struct Directa {
	int      arena  = -1; // indice del arena importado (FrameNativo2): su VkBuffer
	uint64_t offset = 0;  // bytes desde la base del arena
	explicit operator bool() const noexcept { return arena >= 0; }
};

// T (hilo de traduccion). Vacia = copia necesaria.
[[nodiscard]] inline Directa CanReadGuestDirect(uint64_t vaddr, uint64_t size) noexcept {
	if (!LecturaDirectaOn() || size == 0 || !FrameNativo2::Active()) return {};
	const int i = FrameNativo2::FindSafe(vaddr, size);
	if (i < 0) return {};
	return Directa {i, vaddr - FrameNativo2::Base(i)};
}

} // namespace MhCopias
