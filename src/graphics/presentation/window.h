#ifndef EMULATOR_INCLUDE_EMULATOR_GRAPHICS_WINDOW_H_
#define EMULATOR_INCLUDE_EMULATOR_GRAPHICS_WINDOW_H_

#include "common/abi.h"
#include "common/common.h"

namespace Libs::Graphics {

class Presenter;

[[nodiscard]] Presenter& WindowInit(uint32_t width, uint32_t height);
void                     WindowRun();
void                     WindowShutdown();
// (pantalla-vivo) A window (not full screen): its client size, on the window's thread. False when full screen.
bool WindowRequestSize(uint32_t width, uint32_t height);
// (teclas-f2) F2 in the game: full screen <-> a framed window (2/3 of the desktop, centred); window thread.
void WindowToggleFullscreen();

} // namespace Libs::Graphics

#endif /* EMULATOR_INCLUDE_EMULATOR_GRAPHICS_WINDOW_H_ */
