#pragma once
// (12-12 censo-xpr) KYTY_SOMBRAS_XPR_CENSO=1 (apagado por defecto). Solo mide, no cambia nada de lo que se dibuja: los
// DRAW_INDEX_INDIRECT (XPR, 0xab6080 -> 0xa1f290 -> 0xad8bc0 / 0xad92f0 -> 0x1d0b110) que el EMULADOR traduce dentro de
// las cascadas del sol, para decidir el paso 1 de "XPR de sombras por la GPU" con datos:
//  - XPR por fotograma y por cascada; por par VS/PS (hash FNV del codigo hasta s_endpgm, el de render-nativo.h
//    ProgramHash): si el VS es uno de los 4 de los shaders GD (e4c165dc, 616745d3, 9c5f1fe2, bdce6da3) y si el PS ya lo
//    maneja GD (nulo o uno de kPsTex de rn-sombras-puras.cpp);
//  - argumentos (20 B) con bytes escritos por la GPU (cull 0xab6540) o por la CPU (BufferCache::HasGpuDirtyBytes);
//  - coste de resolver con SELLO (PielPuraResolverCacheBda, el de GD) cada rango: argumentos, indices (IB entero),
//    vertices (V# lista[0]+0x10) e instancia (V# lista[2]+0x10, +0x30 en bdce6da3); 1 de cada 8 paquetes, la fijacion
//    se suelta en seguida;
//  - coste real del emulador por XPR de sombra: rdtsc desde despues del censo del paquete hasta el siguiente paquete
//    del recorrido, dividido por los draws que tomo (tandas de TryNativeXprDraws incluidas).
// La cascada: el destino de profundidad del draw (DB_Z_READ_BASE + capa) igual al que sombras-puras publica para cada
// cascada en Destino() [Ghidra 0xa13650 / 0x912080]; si no hay (sin PURAS=2), el tramo de SombrasCascadas (marcas CENS).
// Linea [censo-sombras-xpr] cada 30 s con el top de pares. Apagado: una carga de un bool estatico por paquete XPR.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
#include <vector>

#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

// (rn-sombras-puras.cpp) el PS es uno de los que GD dibuja (kPsTex)
bool SombrasPurasPsGd(uint64_t h, uint32_t dw);

namespace CensoSombrasXpr {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_SOMBRAS_XPR_CENSO");
		const bool  is = v != nullptr && v[0] == '1' && v[1] == '\0';
		if (is) {
			std::printf("[censo-sombras-xpr] KYTY_SOMBRAS_XPR_CENSO=1: XPR de las cascadas por par VS/PS, args CPU/GPU, coste del "
			            "sello por rango y del emulador por draw; linea cada 30 s. Solo mide.\n");
			std::fflush(stdout);
		}
		return is;
	}();
	return on;
}

// ---- destino de cada cascada (hilo del juego, sombras-puras Destino) ----
inline std::atomic<uint64_t> g_z[4] {};    // DB_Z_READ_BASE (0: no publicado)
inline std::atomic<uint32_t> g_capa[4] {}; // capa del destino
inline void Publicar(int c, uint64_t z, uint32_t capa) {
	if (c < 0 || c > 3) return; // (12-12 sesgo-comun: siempre; lo usa tambien sesgo-profundidad.h)
	g_capa[c].store(capa, std::memory_order_relaxed);
	g_z[c].store(z, std::memory_order_release);
}
// -1: no es de ninguna cascada publicada
[[nodiscard]] inline int CascadaDe(uint64_t z, uint32_t capa) {
	if (z == 0) return -1;
	for (int c = 0; c < 4; ++c)
		if (g_z[c].load(std::memory_order_acquire) == z && g_capa[c].load(std::memory_order_relaxed) == capa) return c;
	return -1;
}
[[nodiscard]] inline bool HayPublicadas() {
	for (int c = 0; c < 4; ++c)
		if (g_z[c].load(std::memory_order_relaxed) != 0) return true;
	return false;
}

[[nodiscard]] inline bool VsGd(uint64_t h) {
	return h == 0xe4c165dcd83b4abcull || h == 0x616745d3501f6db6ull || h == 0x9c5f1fe2d67ef309ull || h == 0xbdce6da36e0d4c87ull;
}

[[nodiscard]] inline uint64_t TscPorUs() {
	static const uint64_t f = [] {
		const auto     t0 = std::chrono::steady_clock::now();
		const uint64_t c0 = __rdtsc();
		while (std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(20)) {
		}
		const uint64_t c = __rdtsc() - c0;
		return c / 20000u > 0 ? c / 20000u : 1u;
	}();
	return f;
}

// ---- acumuladores (solo hilo de render) ----
struct Par {
	uint64_t draws = 0, paquetes = 0;
	uint64_t cas[4] {};
	bool     vs_gd = false, ps_gd = false;
};
struct Estado {
	std::unordered_map<uint64_t, std::pair<uint64_t, uint32_t>> prog; // direccion -> (hash, dw); hash 1 = ilegible
	std::unordered_map<uint64_t, Par>                          pares; // clave vs ^ rot(ps)
	std::unordered_map<uint64_t, std::pair<uint64_t, uint64_t>> claves; // clave -> (vs, ps)
	uint64_t cas_draws[4] {}, cas_paq[4] {};
	uint64_t draws = 0, paq = 0, vs_gd = 0, ps_gd = 0, par_gd = 0;
	uint64_t args_gpu = 0, args_cpu = 0, args_ilegibles = 0;
	uint64_t sello_n = 0, sello_ok[4] {}, sello_bda[4] {}, sello_t[4] {}, sello_falta[4] {};
	uint64_t emu_t = 0, emu_draws = 0, emu_desc = 0;
	uint64_t censo_t = 0;
	uint64_t frames = 0, sin_cascada_pub = 0, por_tramo = 0;
	uint32_t muestra = 0;
	// en curso
	uint64_t t0 = 0;
	uint32_t draws_paq = 1;
	Par*     pend_par  = nullptr; // (el paquete en curso: sus draws se suman en Paso)
	int      pend_c    = 0;
	bool     pend_vgd = false, pend_pgd = false;
};
inline Estado& E() {
	static Estado e;
	return e;
}

// Fin del tramo del paquete en curso (al empezar el siguiente paso del recorrido).
inline void Paso() {
	Estado& e = E();
	if (e.pend_par != nullptr) {
		const uint64_t n = e.draws_paq;
		e.pend_par->draws += n;
		e.pend_par->cas[e.pend_c & 3] += n;
		e.draws += n;
		e.cas_draws[e.pend_c & 3] += n;
		if (e.pend_vgd) e.vs_gd += n;
		if (e.pend_pgd) e.ps_gd += n;
		if (e.pend_vgd && e.pend_pgd) e.par_gd += n;
		e.pend_par = nullptr;
	}
	if (e.t0 == 0) return;
	const uint64_t d = __rdtsc() - e.t0;
	e.t0             = 0;
	if (d > 2000ull * TscPorUs()) { // (> 2 ms: el recorrido se suspendio en medio; no es coste del draw)
		++e.emu_desc;
		return;
	}
	e.emu_t += d;
	e.emu_draws += e.draws_paq;
}
// Los draws que tomo la tanda (TryNativeXprDraws: CompleteDraws).
inline void Tanda(uint32_t n) {
	if (!On()) return;
	Estado& e = E();
	if (e.pend_par != nullptr && n != 0) e.draws_paq = n;
}

inline std::atomic<uint64_t> g_frames {0};
// Cada flip (cualquier hilo).
inline void OnFlip() {
	if (On()) g_frames.fetch_add(1, std::memory_order_relaxed);
}
// Hilo de render, al empezar cada paquete XPR de cascada: la linea cada 30 s.
inline void Informe() {
	Estado& e = E();
	if (e.pend_par != nullptr) return; // (nunca con un paquete a medias: su Par apunta a la tabla)
	using Clock = std::chrono::steady_clock;
	static Clock::time_point t0 = Clock::now();
	if (Clock::now() - t0 < std::chrono::seconds(30)) return;
	t0             = Clock::now();
	e.frames       = g_frames.exchange(0, std::memory_order_relaxed);
	const double f = static_cast<double>(e.frames);
	if (f <= 0) return;
	const double us = static_cast<double>(TscPorUs());
	const double dr = e.draws != 0 ? static_cast<double>(e.draws) : 1.0;
	const auto   pc = [&](uint64_t x) { return 100.0 * static_cast<double>(x) / dr; };
	const double an = static_cast<double>(e.args_gpu + e.args_cpu);
	std::printf("[censo-sombras-xpr] %.0f fot: XPR traducidos por el emulador %.1f/f (paquetes %.1f/f) | cascada 0 %.1f, 1 %.1f, 2 %.1f, 3 %.1f "
	            "| VS de GD %.1f %%, PS de GD %.1f %%, par entero GD %.1f %% (%.1f/f) | args escritos por GPU %.1f %% / CPU %.1f %% (ilegibles %llu) "
	            "| emulador %.2f us/XPR (%.1f us/f; descartados %llu) | censo %.2f us/paquete | cascada por destino publicado %s, por tramo CENS %llu, sin cascada %llu\n",
	            f, e.draws / f, e.paq / f, e.cas_draws[0] / f, e.cas_draws[1] / f, e.cas_draws[2] / f, e.cas_draws[3] / f, pc(e.vs_gd), pc(e.ps_gd),
	            pc(e.par_gd), e.par_gd / f, an > 0 ? 100.0 * e.args_gpu / an : 0.0, an > 0 ? 100.0 * e.args_cpu / an : 0.0,
	            static_cast<unsigned long long>(e.args_ilegibles), e.emu_draws != 0 ? e.emu_t / us / static_cast<double>(e.emu_draws) : 0.0,
	            e.emu_t / us / f, static_cast<unsigned long long>(e.emu_desc), e.paq != 0 ? e.censo_t / us / static_cast<double>(e.paq) : 0.0,
	            HayPublicadas() ? "si" : "no", static_cast<unsigned long long>(e.por_tramo), static_cast<unsigned long long>(e.sin_cascada_pub));
	static const char* const kRango[4] = {"args", "indices", "vertices", "instancia"};
	double total = 0.0;
	std::printf("[censo-sombras-xpr] sello por rango (PielPuraResolverCacheBda sello=1, %llu muestras):",
	            static_cast<unsigned long long>(e.sello_n));
	for (int k = 0; k < 4; ++k) {
		const double n = static_cast<double>(e.sello_n - e.sello_falta[k]);
		const double u = n > 0 ? e.sello_t[k] / us / n : 0.0;
		total += u;
		std::printf(" %s %.2f us (resuelto %.0f %%, con direccion %.0f %%, sin rango %llu);", kRango[k], u,
		            n > 0 ? 100.0 * e.sello_ok[k] / n : 0.0, n > 0 ? 100.0 * e.sello_bda[k] / n : 0.0,
		            static_cast<unsigned long long>(e.sello_falta[k]));
	}
	std::printf(" TOTAL %.2f us/XPR\n", total);
	std::vector<std::pair<uint64_t, Par>> v(e.pares.begin(), e.pares.end());
	std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.second.draws > b.second.draws; });
	std::printf("[censo-sombras-xpr] top pares (VS / PS: XPR/f [cascadas 0/1/2/3] VS-GD PS-GD), %zu pares:", v.size());
	for (size_t i = 0; i < v.size() && i < 16; ++i) {
		const auto& [k, p] = v[i];
		const auto  vp     = e.claves[k];
		std::printf(" %08x/%08x %.1f [%.1f/%.1f/%.1f/%.1f] %s %s;", static_cast<uint32_t>(vp.first >> 32u), static_cast<uint32_t>(vp.second >> 32u),
		            p.draws / f, p.cas[0] / f, p.cas[1] / f, p.cas[2] / f, p.cas[3] / f, p.vs_gd ? "si" : "no", p.ps_gd ? "si" : "no");
	}
	std::printf("\n");
	std::fflush(stdout);
	auto prog = std::move(e.prog);
	if (prog.size() > 4096u) prog.clear();
	e      = Estado {};
	e.prog = std::move(prog); // (los hash de los programas siguen valiendo)
}

} // namespace CensoSombrasXpr
