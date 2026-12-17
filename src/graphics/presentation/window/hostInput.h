#ifndef KYTY_GRAPHICS_PRESENTATION_WINDOW_HOST_INPUT_H_
#define KYTY_GRAPHICS_PRESENTATION_WINDOW_HOST_INPUT_H_

#include <cstdint>

union SDL_Event;

namespace Libs::Graphics {

void               HostInputInit();
// Traído de todojuegos67-bot/kytyps5 (GPL-2): teclado y ratón del port (KYTY_KBM=1, hostInputKbm.cpp). The menu's mouse
// sensitivity (factor of the launch's) and anti-dead-zone, live; the window's focus (capture / release); mouse motion
// (true when it took it). HostPadMapSetLive: the pad map live (window.cpp).
void HostInputKbmSetLive(float sens_factor, float antidz);
[[nodiscard]] bool HostInputKbmEnabled();
void HostInputFocus(bool focused);
bool HostInputMouseMotion(int dx, int dy);
void HostPadMapSetLive(const char* map);
// (Traído de kytyps5, GPL-2) KYTY_KBM_WARP: at a guest flip, the game-frame pad reads it shows; at the present, the turn
// those reads do not show yet, in the camera's degrees as learned (false: keyboard and mouse off or not captured).
[[nodiscard]] uint64_t HostInputKbmOnFlip();
[[nodiscard]] bool     HostInputKbmWarpDegrees(uint64_t shown_seq, double* yaw, double* pitch);
void               HostInputKey(int key_code, bool down);
// The keymap (--keymap) gives that key to a control of the pad, alone or in a combo.
[[nodiscard]] bool HostInputMapsKey(int key_code);
// Whether the keyboard's default keys count (false in the Steam Deck build unless KYTY_DECK_KEYBOARD=1: there Steam's
// desktop layout sends keys for the Deck's own buttons).
[[nodiscard]] bool HostInputDefaultKeysUsed();
// The keymap's held mouse buttons, and its held keys too with `keys`, let go of the controls they pressed, as if
// released (their releases will not come here); a wheel notch's press under way goes up, and the notches queued go.
void               HostInputReleaseHeld(bool keys);
void               HostInputMouseButton(uint8_t mouse_button, bool down);
// Wheel notches (up > 0, down < 0) on the controls mapped to Mouse:WheelUp / Mouse:WheelDown: a short press each.
void               HostInputMouseWheel(int notches);
void               HostInputToggleMouseToJoystick();
[[nodiscard]] bool HostInputWaitEvent(SDL_Event* event);

} // namespace Libs::Graphics

#endif /* KYTY_GRAPHICS_PRESENTATION_WINDOW_HOST_INPUT_H_ */
