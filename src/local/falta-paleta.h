#ifndef EMULATOR_SRC_LOCAL_FALTA_PALETA_H_
#define EMULATOR_SRC_LOCAL_FALTA_PALETA_H_
// (falta-paleta, solo KYTY_TECHO=1: medida) Las faltas de escritura del sitio 0xf7488f (FUN_00f74620: escribe la paleta
// de huesos 3x4, 0x30 B por hueso, en el bufer de FUN_009f40c0; Ghidra). Por falta: la pagina segun RECICLADO (sin
// entrada / muerta entera / parcial y cuantos granulos de 8 B muertos), si la GPU marco el granulo exacto que se escribe
// y si marco la pagina. Responde: la parte "viva" es de la GPU de verdad o el marcado es mas grueso que lo escrito.
#include <atomic>
#include <bit>
#include <cstdint>
#include <cstdio>

#include "local/faltas-reciclado.h"

namespace FaltaPaleta {

inline constexpr uint64_t Site = 0xf7488f;
inline thread_local bool  t_on = false; // (la falta en curso es del sitio)
enum Cell : uint32_t { CN, CNoEntry, CDead, CPartial, CDeadGranules, CGpuGranule, CGpuPage, NCells };
inline std::atomic<uint64_t> g[NCells] {};

// En el manejador de la falta (pagina de 4 KiB, direccion escrita), con `gpu_granule`/`gpu_page` del rastreador.
inline void Note(uint64_t page, bool gpu_granule, bool gpu_page) noexcept {
	g[CN].fetch_add(1, std::memory_order_relaxed);
	if (gpu_granule) g[CGpuGranule].fetch_add(1, std::memory_order_relaxed);
	if (gpu_page) g[CGpuPage].fetch_add(1, std::memory_order_relaxed);
	auto* e = FaltasReciclado::Find(page >> 12u, false);
	if (e == nullptr) {
		g[CNoEntry].fetch_add(1, std::memory_order_relaxed);
		return;
	}
	uint64_t dead = 0;
	for (auto& w: e->bits) dead += static_cast<uint64_t>(std::popcount(w.load(std::memory_order_acquire)));
	g[CDeadGranules].fetch_add(dead, std::memory_order_relaxed);
	g[dead == 512 ? CDead : CPartial].fetch_add(1, std::memory_order_relaxed);
}

inline void Window(double frames) {
	if (frames <= 0) return;
	static uint64_t last[NCells] {};
	uint64_t        v[NCells];
	for (uint32_t i = 0; i < NCells; ++i) v[i] = g[i].load(std::memory_order_relaxed);
	const auto   d  = [&](Cell c) { return static_cast<double>(v[c] - last[c]); };
	const double n  = d(CN);
	const double en = d(CDead) + d(CPartial);
	std::printf("[falta-paleta] 0xf7488f: %.1f faltas/fot | reciclado: sin entrada %.1f, muerta %.1f, parcial %.1f "
	            "(granulos muertos de 512: media %.0f) | GPU marco el granulo escrito %.1f, la pagina %.1f\n",
	            n / frames, d(CNoEntry) / frames, d(CDead) / frames, d(CPartial) / frames,
	            en > 0 ? d(CDeadGranules) / en : 0.0, d(CGpuGranule) / frames, d(CGpuPage) / frames);
	std::fflush(stdout);
	for (uint32_t i = 0; i < NCells; ++i) last[i] = v[i];
}

} // namespace FaltaPaleta

#endif
