#pragma once
// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-port.
// (vram-total) KYTY_VRAM_TOTAL_MIB: tope de la VRAM TOTAL de la tarjeta (el juego + Windows + los demas programas), no
// solo la del juego. Log 20261220-224253-683 (RTX 5080 16 GB, 4K por DSR): con la tarjeta entera por encima de ~14,8 GB
// (el juego a 11,4-12,1 GB y los demas programas a 3,0-3,8 GB) la GPU se vuelve lenta (el juego espera sus lecturas
// 22-94 ms por fotograma en vez de 2-3: 44-56 fps), y por debajo de ~14,5 GB nunca pasa; el usuario: "cuando la grafica
// llega a 15 GB empieza a ir mal"; en 4K, 13 GB en total. El tope del juego es entonces el
// total menos lo que usan los demas en cada momento: si otro programa sube su VRAM, el juego baja (texturas lejanas y
// el pool de imagenes muertas; las cercanas nunca, como en vram-prop.h).
// Politica pura (sin Windows ni Vulkan) para poder simularla: tests/VramTotalTests.cpp.

#include <cstdint>

namespace VramTotal {

constexpr uint64_t GiB = 1024; // en MiB

// Tope total por defecto de una tarjeta de card_mb MiB: la tarjeta menos max(1 GiB, 1/8). 16 GB -> 14336 (14 GB),
// 12 GB -> 10752, 10 GB -> 8960, 8 GB -> 7168 (la regla de 8 GB: nunca mas de 7 GB), 6 GB -> 5120.
inline uint64_t DefaultTotalCapMb(uint64_t card_mb) {
	if (card_mb == 0) return 0;
	const uint64_t keep = card_mb / 8 > GiB ? card_mb / 8 : GiB;
	return card_mb > keep ? card_mb - keep : card_mb / 2;
}

// El del lanzador (todo TOTAL: el juego + el sistema): tarjeta de card_gb GB (redondeada) y salida de out_h lineas.
// 20/12, el usuario: 4K 13 GB ("en 4K el juego nunca debe pasar de 13 GB en total el sistema", "digo el total. Juego mas
// sistema"), 1440p 12 GB, 1080p o menos 9,5 GB; y nunca mas que el de la tarjeta (8 GB -> 7 GB, 12 GB -> 10,5 GB).
inline uint64_t ResolutionTotalCapMb(uint64_t out_h) {
	return out_h >= 2160 ? 13 * GiB : out_h >= 1440 ? 12 * GiB : 9 * GiB + GiB / 2;
}
inline uint64_t LauncherTotalCapMb(uint64_t card_gb, uint64_t out_h) {
	const uint64_t card   = DefaultTotalCapMb(card_gb * GiB);
	const uint64_t by_res = ResolutionTotalCapMb(out_h);
	return card == 0 ? 0 : (by_res < card ? by_res : card);
}

// Lo que usan de la tarjeta los demas programas (MiB). card_used: la tarjeta entera (contador de Windows "GPU Adapter
// Memory\Dedicated Usage", lo que suma el Administrador de tareas; 0 = sin dato) y ours: el juego (DXGI). Sin el
// contador: la memoria de la tarjeta menos el presupuesto que Windows da al juego (lo que Windows no le deja: los
// demas y su reserva; nunca menos de lo que dejan ver).
inline uint64_t Others(uint64_t card_used, uint64_t ours, uint64_t heap, uint64_t budget) {
	if (card_used != 0) return card_used > ours ? card_used - ours : 0;
	return heap > budget ? heap - budget : 0;
}

// Tope del juego (MiB): el total menos los demas, nunca por debajo de la mitad del total (un dato loco no vacia la VRAM
// del juego; las cercanas, en todo caso, no se tocan nunca). total_cap 0 = apagado -> 0.
inline uint64_t ProcessLimit(uint64_t total_cap, uint64_t others) {
	if (total_cap == 0) return 0;
	const uint64_t floor = total_cap / 2;
	const uint64_t limit = total_cap > others ? total_cap - others : 0;
	return limit > floor ? limit : floor;
}

// Cuanto liberar del pool de imagenes muertas (MiB): lo que el juego pasa de su tope, mas 64 MiB de margen; 0 si no pasa.
inline uint64_t PoolTrimMb(uint64_t used, uint64_t limit) {
	return limit != 0 && used + 64 > limit ? used + 64 - limit : 0;
}

} // namespace VramTotal
