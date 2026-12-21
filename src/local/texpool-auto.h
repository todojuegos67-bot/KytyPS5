#pragma once
// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-port.
// (texpool-auto) KYTY_DS_TEXPOOL_AUTO=1 (el lanzador lo pone en Demon's Souls con el tope total): el pool de streaming de
// texturas DEL PROPIO JUEGO (convar texturePoolSizeMiBs, de fabrica 8192 MiB, la memoria unificada de la PS5) se ajusta
// en marcha para que el juego quepa en su tope de video: el streamer del juego baja primero lo que sobra, como un juego
// de PC. Log 20261221-032711-792 (4K, DLSS): juego 11,5-12,4 GB sobre su tope 9,5-11,3; cercanas 6,5 GB, lejanas 0: la
// cache del emulador no tenia nada que soltar; las texturas comprimidas del juego eran 3,8-4,5 GB de ese uso.
// GHIDRA (imagen base 0x100000 en el proyecto; eboot = Ghidra - 0x100000):
//  - El convar: objeto en Ghidra 0x3069838; su valor, int en 0x3069930 (eboot+0x2f69930), por defecto 0x2000 escrito en
//    0xbd4abb (y en 0x30698a0, eboot+0x2f698a0); el puntero al valor en 0x3069898 (eboot+0x2f69898).
//  - FUN_00bc9d80 (eboot 0xac9d80), la pasada de presupuesto del streamer, llamada en cada actualizacion desde
//    0xa03f70 (gestor = *(eboot+0x2f6a138)): lee el valor CADA VEZ (iVar3 = *_DAT_03069898) y calcula
//    libre = pool<<20 - gestor[0x286048] (lo que el streaming ya tiene), lo guarda en gestor[0x286038]; si lo pedido no
//    cabe: pasada 1 (orden 0xbcc070 modo 3) quita a cada textura los mips que tiene POR ENCIMA del que pide (nada visible)
//    y para en cuanto cabe; pasada 2 (todas a mip 0, la borrosa) solo si aun falta. Sin reintentos: bajar el valor solo
//    hace que las siguientes pasadas suelten; por eso se puede cambiar en marcha, a pasos.
// Politica: con el juego por encima de su tope (mas de 128 MiB), el pool baja a lo que el streaming usa menos lo que
// sobra (como mucho 256 MiB por paso, un paso cada 2 s); con 768 MiB o mas de holgura sube 256 MiB por paso hasta el de
// partida. Nunca por debajo del minimo por resolucion (4K 3072, 1440p 2560, 1080p o menos 2048: con 1536 a 1080p el
// usuario vio borrosas las de cerca, 12-11), para que lo que pida la pasada 1 baste y no se llegue a la borrosa.
// Puro (sin memoria del juego) para simularlo: tests/TexPoolAutoTests.cpp.

#include <algorithm>
#include <cstdint>

namespace TexPoolAuto {

constexpr uint64_t EbootBase     = 0x900000000ull; // (RandoMsb::kEbootBase)
constexpr uint64_t ValueOffset   = 0x2f69930;      // int: el valor del convar
constexpr uint64_t DefaultOffset = 0x2f698a0;      // int: su valor por defecto (0x2000), para reconocerlo
constexpr uint64_t PointerOffset = 0x2f69898;      // puntero al valor (lo pone la inicializacion)
constexpr uint64_t ManagerGlobal = 0x2f6a138;      // puntero al gestor de streaming
constexpr uint64_t UsedOffset    = 0x286048;       // gestor: bytes que el streaming tiene
constexpr uint64_t RoomOffset    = 0x286038;       // gestor: libre en la ultima pasada (puede ser negativo)

constexpr int64_t StepMb    = 256;
constexpr int64_t OverMb    = 128;
constexpr int64_t RoomMb    = 768;
constexpr int64_t FactoryMb = 8192;

inline int64_t FloorMb(uint64_t out_h) {
	return out_h >= 2160 ? 3072 : out_h >= 1440 ? 2560 : 2048;
}

// Siguiente valor del pool. pool: el actual; used: lo que el streaming tiene (MiB); over: el juego sobre su tope de video
// (MiB, negativo = holgura); floor y top: limites.
inline int64_t Next(int64_t pool, int64_t used, int64_t over, int64_t floor, int64_t top) {
	floor = std::min(floor, top);
	if (over > OverMb) {
		const int64_t from   = std::min(pool, used);
		const int64_t target = std::max(floor, from - std::min(StepMb, over));
		return std::min(pool, target);
	}
	if (over < -RoomMb && pool < top) return std::min(top, pool + StepMb);
	return std::clamp(pool, floor, top);
}

} // namespace TexPoolAuto
