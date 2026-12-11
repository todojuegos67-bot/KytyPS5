#pragma once
// (12-11, parpadeo-detector) Detector GENERAL de parpadeos de un fotograma, ENCENDIDO por defecto (KYTY_PARPADEO_DETECTOR=0 lo
// apaga). Mide la luminancia media (4 cuadrantes) de la imagen final del 3D ANTES de la FG: el pase de exposicion del
// reescalado (sr-exposure.comp, que ya lee cada pixel) suma 1 muestra por grupo de 8x8 con un atomico por grupo (coste
// despreciable). Un fotograma real que se aparta mucho del anterior Y del siguiente (oscuro/negro o claro/blanco de un solo
// fotograma) sale en una linea [parpadeo-detector] con hora, n.o de fotograma y lo que pudo causarlo en ese fotograma
// (contadores que marcan los sitios sospechosos; aqui solo se guardan). Resumen cada 30 s. No toca la FG ni la imagen.
#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace ParpadeoDetector {
[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PARPADEO_DETECTOR");
		return v == nullptr || v[0] != '0';
	}();
	return on;
}
// Contadores acumulados (el detector toma la diferencia por fotograma).
enum Causa : int {
	CullServido = 0,  // cull-anterior: secciones servidas con los bits de N-1
	CullGrandes,      // ... de ellas con >= 64 palabras (>= 4096 trozos: mallas/terreno grandes)
	SombrasCascada,   // sombras-puras: cascada devuelta entera al juego
	Compactacion,     // compactar-calma: compactacion del pool de bufferes empieza
	MundoCambio,      // mundo-retiro: cambio de mundo
	MenuAjuste,       // ds-menu: ajuste aplicado en vivo
	NCausas
};
inline std::atomic<uint64_t> g_c[NCausas] {};
inline void Marca(Causa c, uint64_t n = 1) noexcept { g_c[c].fetch_add(n, std::memory_order_relaxed); }
// Estado (no acumulado): nivel de tex-stream (texturas lejanas reducidas) y atasco-gpu activo.
inline std::atomic<int>  g_tex_nivel {0};
inline std::atomic<bool> g_atasco {false};
} // namespace ParpadeoDetector
