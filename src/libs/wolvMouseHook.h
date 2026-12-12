#ifndef EMULATOR_SRC_LIBS_WOLVMOUSEHOOK_H_
#define EMULATOR_SRC_LIBS_WOLVMOUSEHOOK_H_

#include <cstdint>

// Wolverine port: mouse camera written AFTER the game's right-stick dead zone (KYTY_WOLV_MOUSE_POSTDZ, on by default;
// =0 goes back to the old virtual-stick path with its 0.18 anti-dead-zone, hostInput.cpp KbmSample).
// Ghidra (eboot PPSA03671, image base 0, runtime +base):
//  - FUN_03b0bab0 (every frame, pads 0..3 in ebx): scePadReadState, then the stick bytes -> floats and
//    FUN_03c4a3f0(pad, stick, axisX, axisY, magIdx, xmm0 = x, xmm1 = y). Left stick: call at 0x03b0bcaa (1, ...);
//    right stick: call at 0x03b0bcd6 (esi = 1, edx = 0x14, ecx = 0x15, r8d = 0x16), bytes e8 15 e7 13 00.
//  - FUN_03c4a3f0: entry = 0x0adf8030 + pad*0xf0 (pad < 4); stores x, y at +0x28 + axis*4, applies the dead zone by
//    the flags at +0x88 + stick*0x28 + 8 (bit 1 radial FUN_03c4a090, bit 2 FUN_03c49e90, bit 3 callback), then the
//    magnitude sqrt(x*x + y*y) at +0x28 + magIdx*4 and the direction bits in +0x10.
//    Right stick result: X at +0x78, Y at +0x7c, magnitude at +0x80; read by the action mapper 0x03be2d1a..0x03be2e15
//    ("look") and the UI (0x01fc1e36, 0x01fc1e74, 0x0173a2e7).
// The patch: the right-stick call 0x03b0bcd6 is redirected (rel32) to a 12-byte stub in a guest page allocated next to
// the eboot (movabs rax, Hook; jmp rax). Hook (sysv) calls the original FUN_03c4a3f0 and then, for pad 0 while the
// keyboard/mouse is the active device and the mouse is captured, overwrites X / Y / magnitude with the mouse motion
// since the previous frame (counts per ms * KYTY_WOLV_MOUSE_GAIN * 10 * sensitivity, linear, no anti-dead-zone,
// radial clamp KYTY_WOLV_MOUSE_POSTDZ_MAX, default 1). With a pad, or no mouse motion, nothing is touched.
// Camera speed with the mouse (KYTY_WOLV_CAM_BOOST, on by default): the game's CameraStickConfig assets (vtable
// 0x092e7818; constructed by FUN_016c48c0 / reset by FUN_016c4990, both hooked to record the instance) get
// Max{Horizontal,Vertical}{,Accel}Speed x KYTY_WOLV_CAM_SPEEDMUL (4) and TurnAccel/Decel/AccelAccel/AccelMin x100
// while the keyboard/mouse drives the camera; the hook divides the mouse stick value by the same factor (same feel for
// slow moves, ceiling N times higher, no ramp). With a pad the game's values come back. Details in the .cpp.
// Installed on the first scePadReadState (the eboot code is loaded and relocated by then), only if the bytes match.
namespace Libs::WolvMouseHook {

void OnModuleLoaded(const char* name, uint64_t base, uint64_t size);
void InstallOnce();

} // namespace Libs::WolvMouseHook

#endif // EMULATOR_SRC_LIBS_WOLVMOUSEHOOK_H_
