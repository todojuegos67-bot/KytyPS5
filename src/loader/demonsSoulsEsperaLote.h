// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once

namespace Loader {
struct Program;
// (espera-lote) KYTY_ESPERA_LOTE (encendido por defecto, =0 apagado): la espera del hilo del juego a sus lotes de trabajos
// (eboot 01.007.000, 0xb0d2e0 -> 0x8351b0 con r8b=0, giro sin pause) gira con pause y luego duerme (local/espera-lote.h).
namespace DemonsSoulsEsperaLote {
void Install(Program* program);
} // namespace DemonsSoulsEsperaLote
} // namespace Loader
