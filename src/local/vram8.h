#pragma once
// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-next.
// (vram8) Tope del colector de texturas del fork (KYTY_GC_BUDGET_CAP_MB) en un solo sitio: el menor de
//  - el tope por tarjeta (8 GB -> 6450, 10 -> 7680, 12 -> 10240, 16+ -> 14848 (nuestro port); la regla de 8 GB: nunca mas de 7 GB),
//  - KYTY_VRAM_TOPE_MIB (modos de memoria con <= 8 GB: 7168) y KYTY_VRAM_BUDGET_MB (equipo modesto: 3584).
// Antes el segundo bloque de ds-settings.cpp ponia el tope a "" si no habia TOPE/BUDGET (el de la tarjeta se perdia:
// 8 GB sin tope en los modos normales) y con TOPE_MIB=7168 lo subia sobre el de la tarjeta (6450). Nada se borra aqui:
// es solo el numero que lee KytyGcLiveBudgetValue; el colector sigue por DeleteImage -> RetireImage -> EraseRetired.
// Una clave en extra= (KYTY_GC_BUDGET_CAP_MB=) manda sobre todo. Puro, sin Windows: tests/Vram8Tests.cpp.
#include <cstdint>
#include <initializer_list>

namespace Vram8 {

// Tope por tarjeta (GiB redondeados), 0 = sin dato.
inline uint64_t CardCapMb(uint64_t gb) {
	// Traido de todojuegos67-bot/kytyps5 (GPL-2): como nuestro port (vma.cpp GetMemoryBudget, 11-26), 16 GB y mas -> 14848.
	return gb == 0 ? 0 : gb <= 8 ? 6450 : gb <= 10 ? 7680 : gb <= 12 ? 10240 : 14848;
}

// El menor de los que no son 0 (0 = sin tope).
inline uint64_t MergeCapMb(uint64_t card, uint64_t tope, uint64_t budget) {
	uint64_t cap = 0;
	for (const uint64_t v: {card, tope, budget})
		if (v > 0) cap = cap == 0 ? v : (v < cap ? v : cap);
	return cap;
}

} // namespace Vram8
