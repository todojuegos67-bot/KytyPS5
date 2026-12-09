// (escena-pura 6) Fuentes de la cola 0xabe120 (vertices por fotograma copiados desde la CPU) para otros pases.
// Las anota el gancho de la entrada de 0xabe120 que pone rn-sombras-puras.cpp (KYTY_SOMBRAS_PURAS=2): GanchoCola / FuenteDe.
// Este contrato NO cambia nada alli: quien tenga FuenteDe la publica con
//     RnColaFuentes::g_fuente.store(&FuenteDe, std::memory_order_release);
// (una linea al instalar el gancho de la cola). Mientras nadie la publique, FuenteCola devuelve 0 y las animadas de CPU
// van al juego, de forma estable (retencion continua del que pregunta).
//
// [Ghidra 0xabe120] entrada tipo 0xb: +8 malla, +0x10 FUENTE (memoria de la CPU), +0x1c bytes, +0x20 submalla, +0x21
// ranura (1 = posicion). [Ghidra 0x9f8380] la cola copia la fuente (DMA_DATA via 0x914b90) al bufer de posicion de la
// copia k de la submalla (*(sub+0x30) + k*0x60 -> CBuffer de su ranura) y sube su sello (anim+0x1c / +0x20 = fotograma).
#pragma once
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

namespace RnColaFuentes {
// fuente de la POSICION de la submalla `sub` escrita en el fotograma `sello` (0: no se tiene; se pide para la proxima vez
// que el juego la escriba). `fot` = fotograma del que pregunta (la fuente del juego solo vale en su fotograma; si no, la
// copia propia hecha en el gancho, que `hold` mantiene viva). `vbytes` = bytes de la posicion (nverts * stride).
using Fn = uint64_t (*)(uint64_t sub, uint32_t sello, uint32_t fot, uint64_t vbytes, std::shared_ptr<std::vector<uint8_t>>& hold);
inline std::atomic<Fn> g_fuente {nullptr};

inline uint64_t FuenteCola(uint64_t sub, uint32_t sello, uint32_t fot, uint64_t vbytes, std::shared_ptr<std::vector<uint8_t>>& hold) {
	const Fn f = g_fuente.load(std::memory_order_acquire);
	return f != nullptr ? f(sub, sello, fot, vbytes, hold) : 0;
}
} // namespace RnColaFuentes
