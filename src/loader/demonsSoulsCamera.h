// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
#include <cstdint>

namespace Loader {
struct Program;
// (10-25) Demon's Souls' free camera (ChrExFollowCam) speeds a full-tilt horizontal right stick up from its base turn
// rate to a higher one over a ramp; with keyboard and mouse (KYTY_KBM=1) that ramp is removed (KYTY_KBM_NO_RAMP,
// demonsSoulsCamera.cpp).
namespace DemonsSoulsCamera {
// KYTY_KBM_NO_RAMP as asked: 0 the game's ramp, 1 no ramp and the yaw at the game's top rate x stick (the default with
// KYTY_KBM=1 or KYTY_KBM_CALIBRATE=1), 2 no ramp and the yaw at the game's base rate x stick. 0 without keyboard and mouse.
int  NoRampMode();
void InstallNoRamp(Program* program);
// (11-10) Direct mouse camera (KYTY_KBM_DIRECT, default on with KYTY_KBM=1): the mouse turns the free camera by its
// angle (demonsSoulsCamera.cpp). Wanted: asked for; Installed: the hooks are in; TakesMouse: mouse counts go to
// DirectAddMouse (the free camera running, the stick signs known) instead of the emulated stick.
bool DirectWanted();
bool DirectInstalled();
bool DirectTakesMouse();
void DirectAddMouse(int dx, int dy);
// (11-11) KYTY_KBM_EQUAL_AXES=1: the horizontal degrees the emulated stick path paid this game frame (sign as the
// mouse's X), turned by the hook exactly, so the horizontal has the vertical's top rate and carry.
void DirectAddDegrees(double deg);
// The game's free camera full-stick rates the hook last read (deg/s; 0 until the hook ran): yaw (the linear branch's
// rate, cd+0x208 with KYTY_KBM_NO_RAMP=1) and pitch (cd+0x1ec). Logs only.
float DirectGameYawRateDeg();
float DirectGamePitchRateDeg();
// (11-10c) While the mouse turned the camera in the last KYTY_KBM_HOLD_MS (default 400), the emulated right stick's X
// is held off centre (HoldStickX, 0..255; 128 = none) so the game sees camera input and its auto-follow behind a running
// player stays off; the hook cancels that held stick's own turn (yaw stick = 0 in frames without counts).
int  DirectHoldStickX();
void DirectNoteStickRouted(int64_t counts); // mouse counts that went to the emulated stick path (log)
void DirectSetStick(int x, int y);    // the emulated right stick last sent (0..255), to learn the signs
bool Cam1Active();                      // (raton2) KYTY_CAM1=1
void Cam1SetSens(double x, double y);   // (raton2) KYTY_CAM1_SENS_X / _Y, live
void Cam1GetSens(double* x, double* y);
void DirectSetDegPerCount(float deg); // degrees per mouse count (deg per count * sensitivity)
// (Traído de kytyps5, GPL-2) KYTY_KBM_WARP's calibration with the direct mouse camera: the hook turns the camera by exactly
// counts x degrees per count. DirectTurnedMark: the yaw the hook has turned so far (1e-6 deg, the mouse's sign), taken
// at a guest flip. DirectWarpYawDeg: the yaw not shown yet by the frame of that mark (turned since + counts and degrees
// still pending); false while the direct camera does not take the mouse.
int64_t DirectTurnedMark();
bool    DirectWarpYawDeg(int64_t shown_mark, double* yaw);
// (fork-weave-warp) KYTY_KBM_WARP with the pad. HookNs: the free camera's last game frame (steady clock ns; 0: none),
// taken at a guest flip. WarpNotePad: the host pad's right stick after its dead zone (-1..1, + right / down), from the
// window's events. PadWarpDeg: the turn the game's camera makes with the pad after the frame of `frame_hook_ns` until
// `now_ns` (its input x its full-stick rate x the time, scaled by the stick now; the mouse's signs); false: none.
int64_t HookNs();
void    WarpNotePad(float x, float y);
bool    PadWarpDeg(int64_t frame_hook_ns, int64_t now_ns, double* yaw, double* pitch);
// (mouse1) Native mouse camera (KYTY_DS_MOUSE_NATIVE=1 with KYTY_KBM=1; off by default: nothing below runs and the code
// above is unchanged). The mouse's counts become the camera's own stick input, in angle units, where the game reads it
// (ChrExFollowCam eboot+0x18bd93 and the aim camera eboot+0x1766f7): both axes turn by exactly counts x degrees per
// count, no stick, no dead zone, no top rate, nothing dropped (demonsSoulsCamera.cpp). Wanted: asked for; Installed: the
// hooks are in (the bytes matched); TakesMouse: a camera that reads the hook ran in the last 100 ms with its input on
// and the stick signs known, so the counts go to NativeAddMouse instead of the emulated stick (lock-on, menus: the
// stick, as before). The degrees per count are DirectSetDegPerCount's.
bool NativeWanted();
bool NativeInstalled();
bool NativeTakesMouse();
void NativeAddMouse(int dx, int dy);
void NativeNoteStickRouted(int64_t counts); // counts that went to the emulated stick while the hooks exist (stats)
} // namespace DemonsSoulsCamera
} // namespace Loader
