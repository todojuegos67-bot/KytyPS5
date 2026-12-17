// Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_SSR (frame-gen.cpp SsrApply / ssr.comp), enganchado en el fork
// después de SSGI y GTAO y antes de la DoF y del reescalador (renderSuperResolution.cpp RunUpscale).
#ifndef EMULATOR_SRC_LOCAL_SSR_H_
#define EMULATOR_SRC_LOCAL_SSR_H_
// KYTY_SSR=0..3 (No / Normal / Alta / Ultra): reflejos en pantalla (agua, charcos, suelos mojados). Lee la copia del
// G-buffer (gbuf-captura.h): los primeros fotogramas calibran qué capa es la normal y cuál la rugosidad; sin copia o
// sin calibrar, una máscara heurística. La cámara (giro mundo -> vista) sale de EfectosViewProj cuando hay. Sin la
// variable o a 0: nada creado ni grabado. KYTY_SSR_STRENGTH (0.8), _THICKNESS (0.25), _UP (y), _ROUGH, _METAL, _NORMAL.
#include "local/frame-gen.h"

namespace Libs::Graphics::FrameGen {

[[nodiscard]] int SsrLevel();
bool SsrApply(vk::CommandBuffer command, UpscaleInputs& inputs, GraphicContext* graphics);
void SsrTakeTiming(double& ms, uint32_t& n);

} // namespace Libs::Graphics::FrameGen

#endif // EMULATOR_SRC_LOCAL_SSR_H_
