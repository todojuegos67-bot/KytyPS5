// Simulacion de las reglas de exportacion de color (src/graphics/guest_gpu/colorExport.h) contra un
// modelo de referencia de RDNA (gfx10+): SPI_SHADER_COL_FORMAT, EN del exp, CB_TARGET_MASK,
// CB_SHADER_MASK y comp_swap (tabla real de textureCommon.cpp). Compara el contenido final de cada
// canal fisico del render target. g++ -std=c++20 -O2 -I../../src sim.cpp -o sim && ./sim
#include "graphics/guest_gpu/colorExport.h"
#include "graphics/guest_gpu/gpu_defs.h"

#include <cstdio>
#include <random>

using namespace Libs::Graphics::Prospero;

static const ColorComponentMapping kMaps[4][4] = {
    {ColorMappingRgba, ColorMappingRgba, ColorMappingRgba, ColorMappingRgba},
    {ColorMappingGr, ColorMappingRabg, ColorMappingRgab, ColorMappingBgra},
    {ColorMappingBgra, ColorMappingGr, ColorMappingBgra, ColorMappingAbgr},
    {ColorMappingAgba, ColorMappingArbg, ColorMappingAgbr, ColorMappingArgb},
};

// Referencia RDNA: componente logico c -> palabra de exportacion que lo lleva (-1: no lo lleva).
static int RefDword(uint32_t fmt, uint32_t c) {
	switch (fmt) {
		case kColFormat32R: return c == 0 ? 0 : -1;
		case kColFormat32GR: return c < 2 ? int(c) : -1;
		case kColFormat32AR: return c == 0 ? 0 : (c == 3 ? 1 : -1); // gfx10+: A en la 2a palabra
		case kColFormat32Abgr: return int(c);
		default: return -1;
	}
}
static uint32_t FormatMask(uint32_t fmt) {
	switch (fmt) {
		case kColFormat32R: return 0x1; case kColFormat32GR: return 0x3; case kColFormat32AR: return 0x9;
		case kColFormat32Abgr: return 0xf; default: return 0;
	}
}

int main() {
	// Fuera de 32_AR la regla nueva elige exactamente la misma palabra que antes (palabra c si EN la activa).
	uint32_t same_rule_bad = 0;
	for (uint32_t fmt = 0; fmt < 16; fmt++)
		for (uint32_t en = 0; en < 16; en++)
			for (uint32_t c = 0; c < 4; c++)
				if (fmt != kColFormat32AR && ExportDwordForComponent(fmt, en, c) != (((en >> c) & 1u) ? int(c) : -1)) same_rule_bad++;
	std::printf("formatos distintos de 32_AR con palabra distinta a la de antes: %u (de 960)\n", same_rule_bad);
	const uint32_t fmts[] = {kColFormat32R, kColFormat32GR, kColFormat32AR, kColFormat32Abgr};
	uint64_t same_bad = 0, ar_old = 0, mask_old = 0, cases = 0, valid = 0, bad_old = 0, bad_new = 0, bad_new_all = 0;
	std::mt19937 rng(12345);
	for (int round = 0; round < 16; round++) {
		for (auto fmt: fmts)
			for (uint32_t en = 0; en < 16; en++)
				for (uint32_t tmask = 0; tmask < 16; tmask++)
					for (uint32_t smask = 0; smask < 16; smask++)
						for (int row = 0; row < 4; row++)
							for (int col = 0; col < 4; col++) {
								const auto map = kMaps[row][col];
								uint32_t d[4], mem0[4];
								for (int i = 0; i < 4; i++) { d[i] = 1000 + rng() % 1000; mem0[i] = 5000 + rng() % 1000; }
								// Dominio valido: la mascara del shader cabe en el formato y cada
								// componente que escribe tiene su palabra activada en EN.
								bool in_domain = (smask & ~FormatMask(fmt)) == 0;
								for (uint32_t c = 0; c < 4 && in_domain; c++)
									if ((smask >> c) & 1u) in_domain = RefDword(fmt, c) >= 0 && ((en >> RefDword(fmt, c)) & 1u);
								uint32_t ref[4], oldv[4], newv[4];
								for (uint32_t p = 0; p < 4; p++) {
									const uint32_t c = map.Map(p);
									// referencia: el CB escribe c si TARGET y SHADER lo activan
									ref[p] = ((tmask & smask) >> c & 1u) ? d[RefDword(fmt, c)] : mem0[p];
									// antes: solo TARGET, componente c = palabra c si EN la activa
									const uint32_t old_mask = map.ApplyMask(tmask);
									const uint32_t old_val  = ((en >> c) & 1u) ? d[c] : (c == 3 ? 1u : 0u);
									oldv[p] = (old_mask >> p & 1u) ? old_val : mem0[p];
									// ahora: reglas de colorExport.h
									const uint32_t new_mask = map.ApplyMask(EffectiveMrtWriteMask(tmask, smask, true));
									const int dw            = ExportDwordForComponent(fmt, en, c);
									const uint32_t new_val  = dw >= 0 ? d[dw] : (c == 3 ? 1u : 0u);
									newv[p] = (new_mask >> p & 1u) ? new_val : mem0[p];
								}
								bool eo = false, en_ = false;
								for (int p = 0; p < 4; p++) { eo |= ref[p] != oldv[p]; en_ |= ref[p] != newv[p]; }
								cases++;
								bad_new_all += en_;
								if (in_domain) { valid++; bad_old += eo; bad_new += en_; if (eo && fmt != kColFormat32AR && (tmask & ~smask) == 0) same_bad++;
									if (eo) { if (fmt == kColFormat32AR) ar_old++; else mask_old++; } }
							}
	}
	std::printf("casos %llu, validos %llu | discrepancias antes %llu, ahora %llu | ahora fuera de dominio %llu\n",
	            (unsigned long long)cases, (unsigned long long)valid, (unsigned long long)bad_old,
	            (unsigned long long)bad_new, (unsigned long long)(bad_new_all - bad_new));
	std::printf("antes, por causa: 32_AR %llu, CB_SHADER_MASK parcial %llu\n", (unsigned long long)ar_old, (unsigned long long)mask_old);
	std::printf("casos donde la mascara del shader no recorta nada y el formato no es 32_AR (ya iban bien): fallos antes %llu\n", (unsigned long long)same_bad);
	return bad_new != 0;
}
