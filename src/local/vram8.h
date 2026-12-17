#pragma once
// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-next.
// (vram8) Tope del colector de texturas del fork (KYTY_GC_BUDGET_CAP_MB) en un solo sitio: el menor de
//  - el tope por tarjeta (8 GB -> 6450, 10 -> 7680, 12 -> 10240, 16+ -> 3/4 de la tarjeta; la regla de 8 GB: nunca mas de 7 GB),
//  - KYTY_VRAM_TOPE_MIB (modos de memoria con <= 8 GB: 7168) y KYTY_VRAM_BUDGET_MB (equipo modesto: 3584).
// Antes el segundo bloque de ds-settings.cpp ponia el tope a "" si no habia TOPE/BUDGET (el de la tarjeta se perdia:
// 8 GB sin tope en los modos normales) y con TOPE_MIB=7168 lo subia sobre el de la tarjeta (6450). Nada se borra aqui:
// es solo el numero que lee KytyGcLiveBudgetValue; el colector sigue por DeleteImage -> RetireImage -> EraseRetired.
// Una clave en extra= (KYTY_GC_BUDGET_CAP_MB=) manda sobre todo. Puro, sin Windows: tests/Vram8Tests.cpp.
#include <cstdint>
#include <initializer_list>

namespace Vram8 {

// Tope por tarjeta (GiB redondeados), 0 = sin dato.
// (dlssg-fix 17/12) 16 GB o mas: 3/4 de la tarjeta (16 -> 12288, 24 -> 18432) en vez de 10240 fijo. Log 20261217-055353 (RTX
// 5080, DLSS-G 4K): el juego pedia 10.5-10.7 GB con presupuesto de Windows 14185 MiB; con tope 10240 el colector echo 1226
// lejanas que volvian a subirse (~10 MB/fotograma) y los SLOW Frame pasaron de 6 (FG sin expulsar) a 85. El uso medido ya
// incluye la memoria de DLSS-G/DLSS (driver 2.3 GB), y KytyGcLiveBudgetValue sigue sin pasar nunca del presupuesto real.
inline uint64_t CardCapMb(uint64_t gb) {
	return gb == 0 ? 0 : gb <= 8 ? 6450 : gb <= 10 ? 7680 : gb < 16 ? 10240 : gb * 1024 * 3 / 4;
}

// El menor de los que no son 0 (0 = sin tope).
inline uint64_t MergeCapMb(uint64_t card, uint64_t tope, uint64_t budget) {
	uint64_t cap = 0;
	for (const uint64_t v: {card, tope, budget})
		if (v > 0) cap = cap == 0 ? v : (v < cap ? v : cap);
	return cap;
}

} // namespace Vram8
