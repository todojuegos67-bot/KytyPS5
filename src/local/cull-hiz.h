#pragma once
// (cull-hiz, 12-03) Interfaz de la HiZ en la CPU para el cull nativo (cull-nativo.h, KYTY_CULL_HIZ_CPU).
// La copia de la HiZ de la GPU a la CPU la implementa otro modulo (definicion fuerte de CullHiz_Obtener); aqui solo la
// struct y un stub debil (cull-hiz-stub.cpp) que devuelve nullptr para que compile solo: sin HiZ, todo sigue como hoy.
//
// Formato que espera cull-nativo.h:
//   - mip[k]: ancho_k * alto_k floats (fila a fila), ancho_k = max(1, ancho >> k), alto_k = max(1, alto >> k); profundidad
//     invertida como la HiZ del juego (1 = cerca), con el MINIMO (lo mas lejano) de cada bloque, igual que muestrea el
//     shader del cull (cs_f133d4a008c3259d, pc 0x844..0x87c).
//   - ancho/alto: los del mip 0, los mismos que el CB del cull pone en +272/+276.
//   - vp_prev: la matriz con la que se hizo esa HiZ (fotograma N-1), en el MISMO formato que el CB del cull en +288
//     (4x4, filas X, Y, Z, W, ya en UV de la HiZ). Sin ella (todo ceros) no se descarta nada.
// El puntero devuelto tiene que seguir valido mientras se calcula un dispatch (hasta la siguiente llamada del mismo hilo).
#include <cstdint>

struct HizCpu {
	uint32_t     ancho = 0;
	uint32_t     alto  = 0;
	uint32_t     mips  = 0;
	const float* mip[16] {};
	float        vp_prev[16] {};
};

// nullptr = no hay HiZ en la CPU (el cull va a la GPU como siempre).
const HizCpu* CullHiz_Obtener();
