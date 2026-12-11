#pragma once
// (SOMBRAS-VRAM, 12-11, el usuario: "cosas raras en las SOMBRAS" con la VRAM a 7,8 GB de 8) Las texturas que muestrean
// los draws de sombra (T# que pasan por SombrasTex::g_buscar, rn-sombras-tex.h: recorte alfa de follaje/rejas/telas) no
// eran ni RT ni profundidad: GcProtegida no las cubria y tex-stream podia quitarles el trozo de mas detalle. Con la VRAM
// al limite, el vaciado/recolector las expulsaba y volvian (re-subida) o salian con otro mip: la silueta de la sombra
// cambiaba de un fotograma a otro. Aqui, la tabla de direcciones usadas por las sombras en los ultimos VentanaMs: el
// recolector (todas sus rutas), el vaciado y tex-stream no las tocan. Contadores: expulsadas y re-subidas (tienen que
// ser 0), protegidas por el recolector y por tex-stream. Linea [sombras-vram] cada 30 s (textureCache.cpp).
#include <atomic>
#include <chrono>
#include <cstdint>

namespace SombrasVram {

constexpr uint64_t VentanaMs = 120000; // 2 min sin usarla una sombra: vuelve a ser una textura normal
constexpr uint32_t Slots     = 1u << 15u;
constexpr uint32_t Sondeo    = 16;

struct Entrada {
	std::atomic<uint64_t> dir {0};
	std::atomic<uint64_t> ms {0};
	std::atomic<uint32_t> expulsada {0};
};
inline Entrada g_tabla[Slots];

inline std::atomic<uint64_t> c_marcadas {0}, c_expulsadas {0}, c_expulsadas_bytes {0}, c_resubidas {0}, c_resubidas_bytes {0};
inline std::atomic<uint64_t> c_gc_protegidas {0}, c_gc_protegidas_bytes {0}, c_ts_protegidas {0}, c_sin_imagen {0};

inline uint64_t AhoraMs() {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}
inline uint32_t Hash(uint64_t a) { return static_cast<uint32_t>(((a >> 8u) * 0x9E3779B97F4A7C15ull) >> 49u) & (Slots - 1u); }

inline Entrada* Busca(uint64_t a) {
	if (a == 0) return nullptr;
	uint32_t h = Hash(a);
	for (uint32_t i = 0; i < Sondeo; i++, h = (h + 1u) & (Slots - 1u))
		if (g_tabla[h].dir.load(std::memory_order_relaxed) == a) return &g_tabla[h];
	return nullptr;
}

// Hilo de sombras (rn-sombras-tex.h -> NatTexturaBuscar): el T# de un draw de sombra.
inline void Marcar(uint64_t a) {
	if (a == 0) return;
	const uint64_t ahora = AhoraMs();
	uint32_t       h = Hash(a), viejo = h;
	uint64_t       viejo_ms = ~uint64_t {0};
	for (uint32_t i = 0; i < Sondeo; i++, h = (h + 1u) & (Slots - 1u)) {
		auto&    e = g_tabla[h];
		uint64_t d = e.dir.load(std::memory_order_relaxed);
		if (d == a) {
			e.ms.store(ahora, std::memory_order_relaxed);
			return;
		}
		if (d == 0 && e.dir.compare_exchange_strong(d, a, std::memory_order_relaxed)) {
			e.expulsada.store(0, std::memory_order_relaxed);
			e.ms.store(ahora, std::memory_order_relaxed);
			c_marcadas.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		if (d == a) {
			e.ms.store(ahora, std::memory_order_relaxed);
			return;
		}
		const uint64_t m = e.ms.load(std::memory_order_relaxed);
		if (m < viejo_ms) viejo_ms = m, viejo = h;
	}
	// Llena en su sondeo: sustituye la mas vieja si ya salio de la ventana (si no, la nueva no queda protegida; raro).
	if (ahora - viejo_ms >= VentanaMs) {
		auto& e = g_tabla[viejo];
		e.dir.store(a, std::memory_order_relaxed);
		e.expulsada.store(0, std::memory_order_relaxed);
		e.ms.store(ahora, std::memory_order_relaxed);
		c_marcadas.fetch_add(1, std::memory_order_relaxed);
	}
}

// La usa una sombra (en los ultimos VentanaMs).
inline bool Es(uint64_t a) {
	const auto* e = Busca(a);
	return e != nullptr && AhoraMs() - e->ms.load(std::memory_order_relaxed) < VentanaMs;
}

// Recolector: protegida (no sale).
inline bool Protege(uint64_t a, uint64_t bytes) {
	if (!Es(a)) return false;
	c_gc_protegidas.fetch_add(1, std::memory_order_relaxed);
	c_gc_protegidas_bytes.fetch_add(bytes, std::memory_order_relaxed);
	return true;
}

// Cualquier expulsion de la cache (VramReparto::Evicted y las demas rutas): si era de sombras, cuenta (tiene que ser 0).
inline void Expulsada(uint64_t a, uint64_t bytes) {
	auto* e = Busca(a);
	if (e == nullptr || AhoraMs() - e->ms.load(std::memory_order_relaxed) >= VentanaMs) return;
	e->expulsada.store(1, std::memory_order_relaxed);
	c_expulsadas.fetch_add(1, std::memory_order_relaxed);
	c_expulsadas_bytes.fetch_add(bytes, std::memory_order_relaxed);
}

// Creacion de una imagen (VramReparto::Created): si una sombra la uso y se expulso, es una re-subida.
inline void Creada(uint64_t a, uint64_t bytes) {
	auto* e = Busca(a);
	if (e == nullptr || e->expulsada.exchange(0, std::memory_order_relaxed) == 0) return;
	c_resubidas.fetch_add(1, std::memory_order_relaxed);
	c_resubidas_bytes.fetch_add(bytes, std::memory_order_relaxed);
}

} // namespace SombrasVram
