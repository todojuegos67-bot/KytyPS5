#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FLIPS_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FLIPS_H_
// (kyty-base-multihilo, paso 5-1b punto 3b) Las imagenes de flip, publicadas sin cerrojo para el extractor
// (docs/DISENO-MULTIHILO.md §19). FrameGen (sin cambiar una linea) decide la composicion del flip (FlipSlot ->
// UpscaleComposite/BeforeFlipDraw) y la copia HUD-less (AfterDraw, en el pase de flip) por la IDENTIDAD de la imagen
// destino (FlipOf: imagen + direccion de g_flips, sus 4 ultimas registradas en PrepareInputs). Un traductor no tiene ids,
// pero si las direcciones de sus destinos: una draw cuyo destino de color SOLAPA un flip publicado aqui se corta
// (PaseNativo). Superconjunto de FlipOf: aqui estan las 8 ultimas direcciones registradas (por ultimo registro), por
// rango; cualquier imagen que FindImage de para ese destino solapa su rango. Las demas draws siguen (ganchos diferidos).
// Seqlock: el hilo de render (unico escritor, junto a FrameGen::PrepareInputs, solo con KYTY_MT=1) sube la epoca a impar,
// cambia y la sube a par. El traductor apunta la epoca en el plan; la M descarta la draw si la epoca cambio (un flip
// registrado entre la traduccion y la materializacion).
#include <array>
#include <atomic>
#include <cstdint>

namespace Libs::Graphics::Mt::Flips {

constexpr uint32_t N = 8;

struct Tabla {
	std::array<std::atomic<uint64_t>, N> dir {};
	std::array<std::atomic<uint64_t>, N> tam {};
	std::atomic<uint64_t>                epoca {0};
	std::array<uint64_t, N>              uso {}; // (solo el escritor)
	uint64_t                             reloj = 0;
};

[[nodiscard]] inline Tabla& G() {
	static Tabla t;
	return t;
}

// Hilo de render: el flip `dir`/`tam` se acaba de registrar (FrameGen::PrepareInputs).
inline void Publica(uint64_t dir, uint64_t tam, Tabla& t = G()) {
	++t.reloj;
	uint32_t libre = 0;
	for (uint32_t i = 0; i < N; ++i) {
		if (t.dir[i].load(std::memory_order_relaxed) == dir && t.tam[i].load(std::memory_order_relaxed) == tam) {
			t.uso[i] = t.reloj; // (ya estaba: solo su edad; nada cambia para los lectores)
			return;
		}
		if (t.uso[i] < t.uso[libre]) libre = i;
	}
	t.epoca.fetch_add(1, std::memory_order_seq_cst); // impar: escribiendo
	t.tam[libre].store(tam, std::memory_order_seq_cst);
	t.dir[libre].store(dir, std::memory_order_seq_cst);
	t.uso[libre] = t.reloj;
	t.epoca.fetch_add(1, std::memory_order_seq_cst); // par
}

// T. ¿Solapa [dir, dir+tam) algun flip? `epoca`: la de la lectura (la apunta el plan). Lector de seqlock: si el escritor
// cambia la tabla a la vez, se vuelve a leer (el escritor solo escribe en un flip del juego).
[[nodiscard]] inline bool Solapa(uint64_t dir, uint64_t tam, uint64_t& epoca, const Tabla& t = G()) {
	for (;;) {
		epoca = t.epoca.load(std::memory_order_seq_cst);
		if ((epoca & 1u) != 0) continue;
		bool si = false;
		for (uint32_t i = 0; i < N && !si; ++i) {
			const uint64_t d = t.dir[i].load(std::memory_order_seq_cst);
			const uint64_t s = t.tam[i].load(std::memory_order_seq_cst);
			si = s != 0 && tam != 0 && dir < d + s && d < dir + tam;
		}
		if (t.epoca.load(std::memory_order_seq_cst) == epoca) return si;
	}
}

[[nodiscard]] inline uint64_t Epoca(const Tabla& t = G()) {
	return t.epoca.load(std::memory_order_seq_cst);
}

} // namespace Libs::Graphics::Mt::Flips

#endif
