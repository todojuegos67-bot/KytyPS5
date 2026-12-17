// Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_SSGI (frame-gen.cpp SsgiApply / ssgi.comp), enganchado en el fork
// antes de GTAO, la DoF y el reescalador (renderSuperResolution.cpp RunUpscale).
#ifndef EMULATOR_SRC_LOCAL_SSGI_H_
#define EMULATOR_SRC_LOCAL_SSGI_H_
// KYTY_SSGI=0..3 ("Luz RT": No / Normal / Alto / Ultra): iluminación global + AO trazadas en pantalla sobre el color a
// la resolución 3D (1: media resolución, 1 rayo; 2: completa, 3 rayos; 3: completa, 5 rayos), con filtro SVGF.
// KYTY_SSGI_EMISSIVE (0..4; 1 por defecto desde el nivel 2): antorchas, hogueras y lava como luces de área, con el
// albedo del G-buffer (gbuf-captura.h) cuando hay copia. Sin la variable o a 0: nada creado ni grabado.
#include "local/frame-gen.h"

namespace Libs::Graphics::FrameGen {

[[nodiscard]] int SsgiLevel();
bool SsgiApply(vk::CommandBuffer command, UpscaleInputs& inputs, GraphicContext* graphics);
// [efectos]: GPU ms medios desde la última llamada (y cuántos fotogramas), luego a cero.
void SsgiTakeTiming(double& ms, uint32_t& n);

} // namespace Libs::Graphics::FrameGen

#endif // EMULATOR_SRC_LOCAL_SSGI_H_
