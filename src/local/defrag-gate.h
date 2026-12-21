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

} // namespace DefragGate
