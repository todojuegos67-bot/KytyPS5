// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
// (BOSSRUSH-SOLTAR, KYTY_BOSSRUSH_SOLTAR=1; apagado por defecto hasta probarlo)
// Log 20261204-072128-905 (Boss Rush, 4 viajes): [vram-pres] "expulsiones totales 0" en toda la partida y la VRAM usada
// sube de 8646 a ~11200 MiB: el recolector solo actua sobre el presupuesto (14185 MiB) y el de cambio de mundo
// (vram-tope) no estaba activo; las imagenes de la cache del mundo dejado (texturas subidas desde la RAM del juego) se
// quedan en VRAM. En el Boss Rush nunca se vuelve a ese mundo.
// Uso: el hilo del viaje (ds-bossrush.inc TravelWorker) llama Pedir() justo antes del WarpNextStage y Llegado() con el
// jefe ya en su arena. El hilo de render (TextureCache::RunGarbageCollector -> BossRushSoltarPass) apunta su marca del
// LRU al ver el pedido y, LlegadaTicks fotogramas despues de la llegada, borra de una vez las imagenes no usadas desde
// esa marca. Nada usado por el mundo nuevo, el HUD o el jugador tras el viaje tiene marca anterior: no se toca.
#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace BossRushSoltar {
inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_BOSSRUSH_SOLTAR");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
constexpr uint64_t LlegadaTicks = 120; // ~2 s del mundo nuevo dibujando antes de soltar (sus imagenes ya marcadas)
inline std::atomic<uint64_t> g_pedido {0};  // generacion del viaje (cambia en cada Pedir)
inline std::atomic<uint64_t> g_llegado {0}; // generacion cuya llegada ya se vio
inline void Pedir() {
	if (On()) g_pedido.fetch_add(1, std::memory_order_acq_rel);
}
inline void Llegado() {
	if (On()) g_llegado.store(g_pedido.load(std::memory_order_acquire), std::memory_order_release);
}
} // namespace BossRushSoltar

// (12-08 recarga) agc.cpp: vacia el estado del cull nativo al cambiar de mundo (CullNativo::ReiniciarMundo).
void CullNativoReiniciarMundo(const char* por);
