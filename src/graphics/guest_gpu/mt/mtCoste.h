#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_MTCOSTE_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_MTCOSTE_H_
// (16/12, int-weave-c, docs §40) [mt-coste]: lo que cuesta KYTY_MT=1 en la serie AUNQUE no se ejecute nada en T, por
// pieza, en ms por fotograma. Cada pieza cuenta TODAS sus llamadas y mide el tiempo de 1 de cada 8 (rdtsc, ~10 ciclos)
// para que la medida no cueste lo que mide; el total se escala x8. Solo con KYTY_MT=1 (Activo()); con KYTY_MT=0 no se
// llama a nada de esto (cada sitio va detras de algo que solo existe con KYTY_MT=1).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

namespace MtCoste {

enum Pieza : uint32_t {
	DescComprueba = 0, // ResolveTexture: ¿el hueco desc-mt ya tiene esta entrada? (en cada acierto de la serie)
	DescPublica,       // DescMtPublishTexture (copia inmutable + cambio atomico + retirada EBR)
	MhSello,           // SynchronizeBuffer -> MhPublishClean (sellos de paginas limpias, §13)
	MhIndice,          // indice mh de buferes al registrar/borrar + marca EBR del borrado
	VistaPublica,      // TextureCache::MtPublicarVista (tabla de vistas sin cerrojo)
	ImagenMt,          // FindImage: FindImageMt de la serie (indice sin cerrojo) antes de la busqueda con cerrojo
	Num
};
inline constexpr const char* kNombre[Num] = {"desc-comprueba", "desc-publica", "mh-sellos", "mh-indice+EBR",
                                             "vistas", "imagen-mt"};
inline constexpr uint32_t    kMuestra   = 8; // (1 de cada 8 llamadas se cronometra)

struct alignas(64) Contador {
	std::atomic<uint64_t> llamadas {0}, ticks {0};
};
inline Contador g_c[Num];

[[nodiscard]] inline uint64_t Tsc() noexcept { return __rdtsc(); }

[[nodiscard]] inline bool Activo() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MT");
		return v != nullptr && v[0] == '1' && v[1] == '\0';
	}();
	return on;
}

// RAII: un sitio caliente. Sin muestra: un incremento de un contador del hilo y una rama.
class Mide {
public:
	explicit Mide(Pieza p) noexcept: m_p(p) {
		thread_local uint32_t t_k = 0;
		if ((++t_k & (kMuestra - 1)) == 0) m_t0 = Tsc();
	}
	~Mide() {
		if (m_t0 == 0) return;
		auto& c = g_c[m_p];
		c.ticks.fetch_add(Tsc() - m_t0, std::memory_order_relaxed);
		c.llamadas.fetch_add(kMuestra, std::memory_order_relaxed);
	}
	Mide(const Mide&)            = delete;
	Mide& operator=(const Mide&) = delete;

private:
	Pieza    m_p;
	uint64_t m_t0 = 0;
};

// Ciclos del TSC por ns: calibrado contra steady_clock desde la primera llamada (a los 5 s ya es exacto al 0,1 %).
[[nodiscard]] inline double TicksPorNs() {
	static const uint64_t                              t0 = Tsc();
	static const std::chrono::steady_clock::time_point c0 = std::chrono::steady_clock::now();
	const double ns = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - c0).count());
	return ns > 1e6 ? static_cast<double>(Tsc() - t0) / ns : 3.0;
}

// (hilo de render, con la linea [mt-foto]) Una linea por intervalo y reinicia.
inline void Log(uint32_t frames) {
	if (!Activo()) return;
	const double tpn = TicksPorNs();
	const double f   = frames != 0 ? static_cast<double>(frames) : 1.0;
	double       tot = 0;
	std::printf("[mt-coste] %u fot, coste de KYTY_MT=1 en la serie (ms/fot; llamadas/fot; ns por llamada):", frames);
	for (uint32_t i = 0; i < Num; ++i) {
		const uint64_t n  = g_c[i].llamadas.exchange(0, std::memory_order_relaxed);
		const uint64_t tk = g_c[i].ticks.exchange(0, std::memory_order_relaxed);
		const double   ms = static_cast<double>(tk) * kMuestra / tpn / 1e6 / f;
		tot += ms;
		std::printf(" %s %.3f (%.0f; %.0f)", kNombre[i], ms, static_cast<double>(n) / f,
		            n != 0 ? static_cast<double>(tk) * kMuestra / tpn / static_cast<double>(n) : 0.0);
	}
	std::printf(" | TOTAL %.3f ms/fot (lanzar/escanear/copiar la DCB: en [mt-foto])\n", tot);
}

} // namespace MtCoste

#endif
