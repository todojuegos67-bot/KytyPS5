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

// (vram-fijo, 21/12) Reserva FIJA para el resto del PC (Windows y los demas programas), de la que sale el tope del juego
// = total - reserva, que ya no se mueve con el ruido del contador. Log 20261221-125542-559 (RTX 5080, 4K, DLSS calidad):
// el "sistema" de cada momento iba 3322 3392 3380 3327 4604 4369 4113 5544 3008 MiB, el tope del juego con el mayor de
// 60 s entre 7767 y 9990 MiB, y el juego soltaba (expulsadas 1021 MiB en 10 s) y luego recargaba (848 MiB): el sube y
// baja. En la ultima muestra el juego bajo 1280 MiB y el "sistema" subio 1431 con la tarjeta casi igual: el contador de
// la tarjeta va por detras del uso del juego (DXGI), no son otros programas. Reglas (MiB y ms):
//  - Primera muestra: la reserva es lo que usan los demas + 256, redondeado a 256 (al arrancar el juego usa poco).
//  - Sube solo si los demas pasan de la reserva SIN PARAR durante 10 s: entonces al menor de ese rato + 256. Un salto
//    del contador de unos segundos no la mueve.
//  - Baja solo si los demas estan 768 o mas por debajo durante 5 min seguidos: al mayor de ese rato + 256.
// Puro (sin Windows) para simularlo: tests/VramTotalTests.cpp.
struct FixedReserve {
	uint64_t reserve = 0; // 0 = aun sin dato
	bool     up = false, down = false;
	uint64_t up_since = 0, up_min = 0, down_since = 0, down_max = 0;
	uint32_t changes = 0;
};
constexpr uint64_t ReserveRoundMb  = 256;
constexpr uint64_t ReserveMarginMb = 256;
constexpr uint64_t ReserveUpMs     = 10000;
constexpr uint64_t ReserveDownMs   = 300000;
constexpr uint64_t ReserveDownGap  = 768;
inline uint64_t ReserveFor(uint64_t others) {
	return (others + ReserveMarginMb + ReserveRoundMb - 1) / ReserveRoundMb * ReserveRoundMb;
}
// Una muestra de los demas (MiB) en now_ms. true si la reserva cambio.
inline bool StepReserve(FixedReserve& s, uint64_t others, uint64_t now_ms) {
	if (s.reserve == 0) {
		s.reserve = ReserveFor(others);
		return true;
	}
	if (others > s.reserve) {
		if (!s.up) {
			s.up       = true;
			s.up_since = now_ms;
			s.up_min   = others;
		}
		s.up_min = others < s.up_min ? others : s.up_min;
		if (now_ms >= s.up_since + ReserveUpMs) {
			s.reserve = ReserveFor(s.up_min);
			s.up = s.down = false;
			s.changes++;
			return true;
		}
	} else {
		s.up = false;
	}
	if (others + ReserveDownGap < s.reserve) {
		if (!s.down) {
			s.down       = true;
			s.down_since = now_ms;
			s.down_max   = others;
		}
		s.down_max = others > s.down_max ? others : s.down_max;
		if (now_ms >= s.down_since + ReserveDownMs) {
			s.down                 = false;
			const uint64_t lowered = ReserveFor(s.down_max);
			if (lowered < s.reserve) {
				s.reserve = lowered;
				s.changes++;
				return true;
			}
		}
	} else {
		s.down = false;
	}
	return false;
}

// (vram-fijo) Con el juego a menos del 10 % de su tope no se rellena nada de lo soltado (el pool de streaming del juego
// no sube): el hueco minimo para volver a subir, en MiB.
inline uint64_t RefillRoomMb(uint64_t limit_mb, uint64_t min_room_mb) {
	return limit_mb / 10 > min_room_mb ? limit_mb / 10 : min_room_mb;
}

// Cuanto liberar del pool de imagenes muertas (MiB): lo que el juego pasa de su tope, mas 64 MiB de margen; 0 si no pasa.
inline uint64_t PoolTrimMb(uint64_t used, uint64_t limit) {
	return limit != 0 && used + 64 > limit ? used + 64 - limit : 0;
}

// (gc-reposo, 22/12) El presupuesto con el que las caches de texturas y de buferes fijan UNA VEZ, al arrancar, desde
// donde sueltan (MiB; menos el margen de GetTotalMemoryBudget: 1/8, 1 GiB como mucho). Era el que Windows daba en ese
// instante: con otro programa ocupando la grafica al abrir el juego (log 20261222-200949-871: 7424 -> 4315 MiB durante
// el arranque) el umbral se quedaba en 3776 MiB toda la partida, con el juego en 5100 y 7168 permitidos: 2736 texturas
// expulsadas y 2202 vueltas a cargar en 5 minutos. Ahora, el mayor entre ese y el de la tarjeta en reposo (29/32 de su
// memoria, lo que Windows da en una de 8 GB sin nada mas abierto). El de cada momento sigue bajandolo (el colector usa el
// menor de los dos), asi que con la grafica ocupada de verdad se suelta igual que antes, y al quedar libre se recupera.
inline uint64_t PresupuestoReposoMb(uint64_t now_mb, uint64_t card_mb) {
	const uint64_t windows = card_mb / 32 * 29;
	const uint64_t rest    = windows - (windows / 8 < GiB ? windows / 8 : GiB);
	return now_mb > rest ? now_mb : rest;
}

} // namespace VramTotal
