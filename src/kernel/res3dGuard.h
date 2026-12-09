#ifndef EMULATOR_SRC_KERNEL_RES3DGUARD_H_
#define EMULATOR_SRC_KERNEL_RES3DGUARD_H_

#include <cstdint>

// Wolverine port: the launcher's "Resolución 3D" imposed on the game's own dynamic resolution (DRS), in guest memory.
// Ghidra (eboot PPSA03671 v01.001.005, image base 0):
//  - FUN_03f02760 (renderer init): allocates one render-target set (0x1c6f0 bytes) per DRS level of the table
//    [0x0beab038] (stride 0x14: int w, int h, float budget x3; level count [0x0beab128]); sets base [0x0be9f520],
//    DAT_0be9f540 = 1, current level [0x09b7ba54], current set [0x0be800c0].
//  - FUN_03f02f10 (every frame): the DRS controller. GPU time history [0x0bead990] (8 floats, written by FUN_03f37890
//    from the GPU timestamp pair read in FUN_03f0d070) against the frame budget (FUN_03cc6710) moves the level.
//    If DAT_0beab728 != 0 (fixed resolution) it instead sets level = clamp(bias [0x0beab72c] + default, 0, count-1)
//    + offset, per mode: [0x0beaaff0] == 0 -> offset 0, count [0x0beab12c], default [0x0beab140];
//    else DAT_0beab14c == 0 -> offset [0x0beab138], count [0x0beab130], default [0x0beab144];
//    else offset [0x0beab13c], count [0x0beab134], default [0x0beab148].
//  - FUN_03f3e2f0 (each view, every frame): render size = level set +0x1c608 (short w, h) -> viewport; that set's
//    colour target (+0x45d0, size at +0x479c) is what FUN_03ec4720 hands to libPsml Mfsr2 GetDispatchPackets
//    (x,y,width,height at +0x34..+0x40 of its parameters; PLT 0x05f21e70 via thunk 0x8e0).
// KYTY_WOLV_RES3D_EXACT=1 (default from wv-settings): before the renderer builds its level sets, every entry of the
// table is rewritten with the asked WxH, so that exact size is rendered (the game aligns render targets to 8 and caps
// them at its output target, FUN_03f042a0). Log "[res3d] exacta WxH (tabla nivel ... reescrita)".
// KYTY_WOLV_RES3D_WH=WxH: the level of that size (or the nearest one) is fixed with the game's own "fixed" path, so
// its DRS no longer moves it. Log lines "[res3d] ...".
namespace Kernel::Res3dGuard {

void OnModuleLoaded(const char* name, uint64_t base);

} // namespace Kernel::Res3dGuard

#endif
