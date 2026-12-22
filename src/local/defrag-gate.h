#pragma once
// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-port.
// (vram-huecos) Cuando se compacta el pool de los buferes del juego (BufferCache::Defragment) y como.
// Log 20261221-125542-559 (RTX 5080 16 GB, 4K, Boletaria):
//  - La compactacion de 2697 dejo 275 MiB libres en 1667 ("Game buffers compacted: ... 1 blocks freed (256 MiB); 275 MiB
//    of 1667 MiB free"). La puerta de antes pedia 256 MiB MAS de lo que quedo (531): los huecos del pool fueron luego
//    374-462 MiB (lineas [vram-total] "buferes del juego 1858 MiB en bloques, ocupado 1396-1484") y no se volvio a
//    compactar en minutos. Esa regla es para cuando la anterior NO libero nada (lo que quedo no se puede mover); si libero
//    un bloque, basta con que los huecos crezcan 64 MiB sobre lo que quedo (y haya al menos un bloque y 64 MiB).
//  - El coste: "a flip's pass took 4.24 ms (34 moves ...; VMA's pass begin 3.99 ms)" (lineas 9646-9649): casi todo es el
//    calculo de VMA (BALANCED busca ademas dentro de cada bloque con MIN_OFFSET), no las copias (34 en 0,25 ms). Con VMA
//    real sobre lavapipe (tests/DefragGateTests.cpp y la simulacion del commit) BALANCED 64 tarda hasta 1-18 ms por
//    pasada y FAST 32 0,05-0,5 ms, liberando los mismos bloques (FAST solo mueve entre bloques: lo que vacia bloques).
// Politica pura (sin Vulkan) para probarla: tests/DefragGateTests.cpp.

#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace DefragGate {

constexpr uint64_t MiB             = uint64_t {1} << 20u;
constexpr uint64_t MinFree         = 256 * MiB; // un bloque de VMA de este pool (el de 16 GB; en 8 GB son 64: de sobra)
constexpr uint64_t Margin          = 64 * MiB;
constexpr uint32_t PassAllocations = 32;        // con FAST: <= ~0,5 ms de calculo + ~0,25 ms de copias por fotograma
constexpr uint64_t PassBytes       = 32 * MiB;

struct State {
	bool     ran          = false; // ya hubo una compactacion
	bool     fruitless    = false; // la ultima no libero ningun bloque
	uint64_t free_after   = 0;     // bytes libres en el pool al terminar la ultima
	uint32_t runs         = 0;
	uint32_t fruitless_n  = 0;
	uint64_t freed_bytes  = 0;     // lo devuelto al driver por todas (para la linea [vram-ahorro])
};

// La puerta de antes (KYTY_VRAM_HUECOS=0): free >= 256 MiB + lo que quedo tras la anterior.
inline bool OldShouldStart(uint64_t free_after, uint64_t free) { return free >= MinFree + free_after; }

// La nueva: la primera vez y tras una sin fruto, como antes; tras una que libero bloques, cuando los huecos pasan de un
// bloque + 64 MiB y de lo que quedo + 64 MiB.
inline bool ShouldStart(const State& s, uint64_t free, uint64_t block = MinFree) {
	if (free < block) return false;
	if (!s.ran) return true;
	if (s.fruitless) return free >= block + s.free_after;
	const uint64_t need = block + Margin > s.free_after + Margin ? block + Margin : s.free_after + Margin;
	return free >= need;
}

inline void Finished(State& s, uint64_t free_after, uint64_t blocks_freed, uint64_t bytes_freed = 0) {
	s.ran        = true;
	s.fruitless  = blocks_freed == 0;
	s.free_after = free_after;
	s.runs++;
	if (blocks_freed == 0) s.fruitless_n++;
	s.freed_bytes += bytes_freed;
}

// (mem-22) Una pasada repartida entre fotogramas. Log 20261222-001148-755: "a flip's pass took 15.57 ms (32 moves, 0
// ignored; VMA's pass begin 0.05 ms)", y la linea SLOW de ese fotograma da record_wait=11.8: cada movimiento creaba su
// bufer con el vkCreateBuffer envuelto (vulkan-recording), que espera a que el hilo de grabacion termine TODO lo pendiente
// (y el movimiento anterior acaba de dejarle una copia): 32 esperas en un fotograma. Ahora el bufer se crea por VMA, como
// todos los demas (sin esperar), y la pasada va por pasos: por fotograma, hasta PasoMovimientos / PasoBytes / PasoNs (al
// menos uno), y ninguno en un fotograma que ya va tarde ni en una rafaga de carga. KYTY_COMPACTA_PASO=0: como antes.
constexpr uint32_t PasoMovimientos = 8;
constexpr uint64_t PasoBytes       = 8 * MiB;
constexpr int64_t  PasoNs          = 300'000;
constexpr uint32_t CalmaInicio     = 3;   // fotogramas buenos seguidos para empezar una pasada (para seguirla, uno)
constexpr uint32_t EsperaMaxima    = 60;  // sin poder seguir una abierta: se cierra con lo hecho (retiene lo que se suelta)
constexpr uint32_t EsperaUrgente   = 600; // sin un fotograma bueno y sin sitio en la tarjeta: a dos movimientos por fotograma
constexpr uint32_t PasoUrgente     = 2;
constexpr uint64_t RafagaRegistros = 48;  // altas y bajas de buferes del juego en un fotograma (jugando, 0-30)
constexpr uint64_t SitioJusto      = 512 * MiB;

inline bool PorPasos() {
	static const bool si = [] {
		const char* texto = std::getenv("KYTY_COMPACTA_PASO");
		return !(texto != nullptr && std::strcmp(texto, "0") == 0);
	}();
	return si;
}

struct Ritmo {
	int64_t  ultimo_ns = 0;
	int64_t  media_ns  = 0; // del intervalo entre fotogramas; uno largo cuenta como mucho 1,3 veces la media
	uint64_t registros = 0;
	uint32_t calma     = 0; // fotogramas buenos seguidos
	uint32_t espera    = 0; // fotogramas seguidos con trabajo pendiente y sin poder hacerlo (Abandona lo pone a cero)
	uint32_t sequia    = 0; // lo mismo desde el ultimo fotograma bueno
	uint64_t aplazados = 0;
};

// Una vez por fotograma. `registros`: el contador de altas y bajas; `propios`: las que hizo la compactacion en el anterior.
inline void Fotograma(Ritmo& r, int64_t ahora_ns, uint64_t registros, uint64_t propios) {
	const int64_t  intervalo = r.ultimo_ns != 0 ? ahora_ns - r.ultimo_ns : 0;
	const uint64_t altas     = registros - r.registros;
	const bool     primero   = r.ultimo_ns == 0;
	r.ultimo_ns = ahora_ns;
	r.registros = registros;
	if (primero || intervalo <= 0) {
		r.calma = 0;
		return;
	}
	if (r.media_ns == 0) r.media_ns = intervalo;
	const int64_t techo  = r.media_ns + r.media_ns * 3 / 10;
	const bool    tarde  = intervalo > techo;
	const bool    rafaga = altas > propios + RafagaRegistros;
	r.media_ns += ((tarde ? techo : intervalo) - r.media_ns) / 16;
	r.calma = tarde || rafaga ? 0 : r.calma + 1;
}

// Cuantos movimientos caben en este fotograma (0: ninguno). `abierta`: hay una pasada a medias; `justo`: sin sitio en la
// tarjeta (solo se mira pasada EsperaUrgente).
inline uint32_t Movimientos(Ritmo& r, bool abierta, bool justo) {
	if (r.calma >= (abierta ? 1u : CalmaInicio)) {
		r.espera = r.sequia = 0;
		return PasoMovimientos;
	}
	r.espera++;
	r.sequia++;
	if (justo && r.sequia >= EsperaUrgente) {
		r.espera = 0;
		return PasoUrgente;
	}
	r.aplazados++;
	return 0;
}
// Tras un 0 con una pasada abierta: si se cierra ya con lo hecho.
inline bool Abandona(Ritmo& r) {
	if (r.espera < EsperaMaxima) return false;
	r.espera = 0;
	return true;
}

// Se para antes de otro movimiento de `bytes`: con `hechos` (y `movidos` bytes) y `gastado_ns` en este fotograma.
inline bool PasoLleno(uint32_t hechos, uint64_t movidos, uint64_t bytes, int64_t gastado_ns, uint32_t tope) {
	if (hechos == 0) return false;
	return hechos >= tope || movidos + bytes > PasoBytes || gastado_ns >= PasoNs;
}

} // namespace DefragGate
