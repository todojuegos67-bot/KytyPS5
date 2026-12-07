#pragma once

#include <atomic>
#include <cstdint>

namespace Loader { struct Program; }
// ---- (CBUF-GPU) KYTY_CBUF_GPU=1 (apagado por defecto hasta validar) -------------------------------------------------
// Ghidra/objdump (eboot 01.007.000; archivo = juego + 0xbdb0):
//  - CBuffer::Create 0x909460 (archivo 0x915210)(this, fmt esi, stride edx, n ecx, flags r8d, datos r9): +0x18 flags
//    (| (flags&2)<<11), +0x1c fmt, +0x20 bytes = stride*n. 0x800 -> externo (sin reserva). Alineacion: 0x10 + (flags&0x10)
//    (16/32 B), 0x10000 solo con 0x2000. (flags<<11)&0x1000 -> 0x9094f3: con datos categoria 0x2f643f0 (2a llamada 0x909537).
//    Si no: 0x9094e4 `test $1,%r8b`: 1 -> lea 0x2ea0d00 (GPUMemory, 0x9094fd), 0 -> lea 0x2ea0d18 (CPUMemory = cpuheap,
//    0x9094ea); call 0x7f9cf0(bytes, categoria, alin, 0) en 0x909509; con datos memcpy 0x1e73d00 en 0x90954b.
//  - Destructor/liberacion: 0x909410 (archivo 0x9151c0): si +0x10 y no (flags & 0x400) -> 0x903460(*0x2f65f58, base)
//    (liberacion diferida por puntero; llega a 0x7fa380, que libera por PUNTERO sin mirar la categoria) y pone a 0
//    +0x10/+0x18/+0x20. No hay que tocar el destructor: un bloque de GPUMemory se libera igual.
// (PICOS) KYTY_CBUF_GPU=2: el mismo puente sin exigir flag 4 ni r9 == 0: TODO CBuffer de categoria CPUMemory va a GPUMemory
// en paginas propias (489 llamadas a 0x909460: flag 0 con datos 52, flag 4 sin datos 85, con datos 17, 0x14 12...).
// Criterio (CBuffer escrito por la GPU): flags & 4, sin flag 1, sin datos (r9 == 0), en la llamada 0x909509 (ya sin
// 0x800 ni 0x1000) y con categoria CPUMemory. Se cambia a GPUMemory y se redondea a paginas de 4 KiB enteras (inicio y
// fin) para que ningun objeto de CPU comparta pagina. La CPU no los escribe (no hay datos iniciales; solo los lee el
// emulador/las devoluciones). Nada mas: sin vigilancia nueva ni copias.
namespace Loader::DemonsSoulsCbufGpu {
// Contadores del puente (memoria del puente, escritos por el codigo del juego): [0] bufferes redirigidos, [1] bytes.
inline std::atomic<const volatile uint64_t*> g_stats {nullptr};
inline std::atomic<int> g_mode {0}; // (PICOS) 0 apagado, 1 flag 4 sin datos, 2 todo CPUMemory
void Install(Program* program);
void Clear();
} // namespace Loader::DemonsSoulsCbufGpu
