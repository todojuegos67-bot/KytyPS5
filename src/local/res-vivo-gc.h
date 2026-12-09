#pragma once
// (reescalado-vivo 3, 11-30) Log 20261130-032002-001 (8 GB simulados, FSR 4): tras cada cambio de Calidad del reescalado
// / Resolucion 3D la VRAM de "imagenes y resto" de VMA subio de ~2500 a 4207 MiB ([vram-drv] 10239: proceso 8145 /
// presupuesto 7045) y bajo solo a ~32 MiB/s (VRAM_DRV2: 4043, 3250, 2794, 2611 en 25 s): los render targets del tamano
// VIEJO quedan en la cache de texturas (GcProtegida: RT/profundidad/pintados por la GPU nunca salen por edad) mientras el
// juego ya pinta los nuevos. Con la VRAM sobre el presupuesto el driver pagina, las lecturas de vuelta de la GPU se
// eternizan ([parpadeo6] 26913 ms de espera en 5 s) y los fotogramas van a 140-230 ms durante decenas de segundos.
// Aqui: SetRenderHeightLive (demonsSoulsRenderSize.cpp) apunta el cambio (tamano viejo y nuevo); el recolector
// (textureCache.cpp RunGarbageCollector) marca el fotograma T del cambio y, a los T+10, T+60 y T+180, borra sin descarga
// (su contenido es del tamano viejo: el juego ya los rehizo) los RT / profundidades que:
//  - tienen el tamano viejo del 3D dividido por un entero k (1..16, +-2 px), no cuadrados (sombras);
//  - se usaron en los 30 fotogramas antes del cambio y NINGUNA vez desde el (ni las tablas, que tocan cada 8);
//  - y tienen su sustituta: una imagen del mismo formato con el tamano NUEVO / k usada desde el cambio.
// Nada de nativas/dispersas ni VideoOut. Linea [reescalado-vivo] con la VRAM antes, en el pico y despues, y lo liberado.
// KYTY_RES_VIVO_GC=0: apagado.
#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace ResVivoGc {

inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RES_VIVO_GC");
		return v == nullptr || *v != '0';
	}();
	return on;
}

// Pedido del hilo del menu: (ancho << 32 | alto) antes y despues; el recolector lo recoge (generacion distinta).
// (pantalla-vivo, 11-30) Dos canales: 0 = el 3D (Calidad del reescalado), 1 = el fotograma del juego tras el reescalador
// (Resolucion de pantalla: su salida y lo que el juego procesa a ese tamano). Cada canal con sus tamanos y sus sustitutas.
// (vram-reescalador, 12-09) Canal 2: un cambio de reescalador sin cambio de tamano (PedirCambio): sin RT que buscar,
// solo el pool de imagenes poco a poco y la linea [vram-cambio] (antes, pico, despues, liberado por tipo).
constexpr int kCanales = 3;
inline std::atomic<uint64_t> g_viejo[kCanales] {};
inline std::atomic<uint64_t> g_nuevo[kCanales] {};
inline std::atomic<uint64_t> g_pedido[kCanales] {}; // generacion: cambia en cada pedido

inline void Pedir(uint32_t ow, uint32_t oh, uint32_t nw, uint32_t nh, int canal = 0) {
	if (!On() || canal < 0 || canal >= kCanales || ow == 0 || oh == 0 || nw == 0 || nh == 0 || (ow == nw && oh == nh)) return;
	g_viejo[canal].store(static_cast<uint64_t>(ow) << 32u | oh, std::memory_order_relaxed);
	g_nuevo[canal].store(static_cast<uint64_t>(nw) << 32u | nh, std::memory_order_relaxed);
	g_pedido[canal].fetch_add(1, std::memory_order_release);
}

inline void PedirCambio() {
	if (!On()) return;
	g_viejo[2].store(1, std::memory_order_relaxed);
	g_nuevo[2].store(2, std::memory_order_relaxed);
	g_pedido[2].fetch_add(1, std::memory_order_release);
}

// k entero (1..16) con w x h = ceil(ow / k) x ceil(oh / k) (+-2 px); 0 si ninguno.
inline uint32_t Divisor(uint32_t w, uint32_t h, uint32_t ow, uint32_t oh) {
	if (w == 0 || h == 0 || ow == 0 || oh == 0) return 0;
	for (uint32_t k = 1; k <= 16; k++) {
		const int64_t ew = (ow + k - 1) / k, eh = (oh + k - 1) / k;
		const int64_t dw = static_cast<int64_t>(w) - ew, dh = static_cast<int64_t>(h) - eh;
		// (vram-reescalador, 12-09) Log 20261209-100930-699: 0 RT encontrados en cada cambio (856x480, 1704x960...): el
		// juego alinea sus RT hacia arriba; se acepta de -2 px a la alineacion a 64 (+2), no solo +-2.
		const int64_t aw = ((ew + 63) & ~int64_t {63}) - ew, ah = ((eh + 63) & ~int64_t {63}) - eh;
		if (dw >= -2 && dw <= aw + 2 && dh >= -2 && dh <= ah + 2) return k;
	}
	return 0;
}

} // namespace ResVivoGc
