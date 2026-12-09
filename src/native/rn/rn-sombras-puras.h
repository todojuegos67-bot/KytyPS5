#pragma once
// (sombras-puras =2) Lo que comparten el gancho de 0xab57d0 (rn-sombras-puras.cpp, hilo del juego) y el grabador de
// rn-sombras.cpp. Mapa de Ghidra: docs/sombras-nativas-ghidra.md.
#include <cstdint>

namespace RnSombras {

// Una entrada de 0x20 bytes de una lista de sombra (0xab3360) y lo que el juego le pondria en la tabla R (0xab57d0).
struct PurasEnt {
	uint64_t inst = 0;  // [e+8]
	uint64_t mesh = 0;  // inst[2]
	uint64_t mat  = 0;  // (*inst)+0x20
	uint64_t r1f  = 0;  // rc[0x1f] del draw = 48 bits de [inst[5]+8] (0xabc100 -> 0xa2c160): constantes de instancia
	uint64_t r17  = 0;  // rc[0x17] (constantes de vista del pase, 0xa00eb0)
	uint32_t sub = 0, flags = 0, lista = 0, cascada = 0;
};

// Clave estable de un draw de sombra (malla, submalla, banderas, material, cascada, lista).
[[nodiscard]] inline uint64_t PurasClave(const PurasEnt& e) {
	uint64_t h = 0xcbf29ce484222325ull;
	const auto mx = [&](uint64_t x) { h = (h ^ x) * 0x100000001b3ull; h ^= h >> 31u; };
	mx(e.mesh), mx(e.sub), mx(e.flags), mx(e.mat), mx(e.cascada), mx(e.lista);
	return h | 1u;
}

// Aprendizaje: el juego va a emitir la entrada `e` en la DCB `cb` entre `lo` y `hi` (cursor antes/despues). OnDraw de
// rn-sombras empareja el draw descrito del PM4 que cae en ese rango con la entrada. Solo el hilo que escribe la DCB.
void PurasRango(const void* cb, const uint32_t* lo, const uint32_t* hi, const PurasEnt& e);
// =2: de `n` entradas de una lista, decide cuales se dibujan nativas (nativa[i] = true: el juego NO debe emitirla);
// escribe la marca NOP en la DCB y anade esos draws a la captura de la cascada. 0 nativas: no escribe nada.
uint32_t PurasInyectar(void* cb, uint32_t cascada, const PurasEnt* e, uint32_t n, bool* nativa);
// Linea de contadores (la llama el gancho).
void PurasInforme();

} // namespace RnSombras
