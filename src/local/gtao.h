// Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_GTAO (gtao.comp, de frame-gen.cpp GtaoApply), enganchado en el fork
// antes de la DoF y del reescalador (renderSuperResolution.cpp RunUpscale).
#ifndef EMULATOR_SRC_LOCAL_GTAO_H_
#define EMULATOR_SRC_LOCAL_GTAO_H_
// KYTY_GTAO=0..3 (No / Normal / Alta / Ultra): oclusión ambiental avanzada (GTAO, portado de Intel XeGTAO, MIT) sobre
// el color a la resolución 3D, con la profundidad, los vectores de movimiento y la proyección que ya recibe el
// reescalador: solo lectura de lo que el hilo de GPU ya empalmó, nada del weave ni de guest_gpu. Normales sacadas de
// la profundidad (sin copia del G-buffer, por eso sin oclusión especular). Sin la variable o a 0: nada creado ni
// grabado, comportamiento idéntico.
#include "local/frame-gen.h"

namespace Libs::Graphics::FrameGen {

[[nodiscard]] int GtaoLevel();
// inputs.color pasa a ser la copia oscurecida. False: nada hecho.
bool GtaoApply(vk::CommandBuffer command, UpscaleInputs& inputs, GraphicContext* graphics);
// [efectos]: la línea de arranque (una vez) y el contador cada 5 s; se llama una vez por fotograma desde RunUpscale.
struct EfectosHechos {
	bool ssgi = false, gtao = false, ssr = false, godrays = false;
};
void EfectosTick(const EfectosHechos& done);

} // namespace Libs::Graphics::FrameGen

#endif // EMULATOR_SRC_LOCAL_GTAO_H_
