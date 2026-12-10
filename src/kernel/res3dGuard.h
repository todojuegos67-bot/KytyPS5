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

// Display size of the game (Ghidra: FUN_03b0d1c0 writes the constant 3840x2160 (movabs 0x87000000f00) to its display
// state +0x14/+0x18 (and +0x60/+0x64, the display buffers' real size), then calls FUN_03f0b740(..., 0xf00, 0x870) that
// creates the display buffers (FUN_03f60a40 -> FUN_05e723a0 -> sceVideoOutSetBufferAttribute2 / RegisterBuffers2).
// The display states are 8 entries of 0xe50 bytes at 0x0bea3d50 (current index 0x0bea3d48, vtable 0x092610c0, static
// init FUN_03f2f820); +0x14/+0x18 (0x0bea3d64) sizes the Mfsr2 output (FUN_03ec4100), the 2/3 target made right after
// (FUN_03b0d1c0 at 0x03b0d3d4) and the view constants (0x03fb1317). Called from sceVideoOutSetBufferAttribute2, i.e.
// after the constant is written and before anything reads it: rewrites +0x14/+0x18 of every entry that holds 3840x2160
// to w x h (the display buffers themselves keep their 4K memory, +0x60). Returns the entries at w x h afterwards.
int SetDisplaySize(uint32_t w, uint32_t h);

// Pro minimo (KYTY_WOLV_PRO_MINIMAL=1 para activarlo, APAGADO por defecto, solo con --trinity): el juego arranca en modo base
// (GetOperationMode = 2) y la marca Pro 0xad13be5 vale 1 solo entre sceSystemServiceHideSplashScreen
// (0x3cc57f0, unica llamada, init del render) y la primera llamada Mfsr2 tras Initialize (despues de los
// dos lectores de FUN_03ec4100: 0x3ec4125 y 0x3ec417c). El dispatch (FUN_03ec4720, 0x3ec4742) solo mira
// 0xbdfa6e0 (contexto creado), no la marca.
bool ProMinimal();
// The eboot's load base (0 before it is loaded) and a fault-safe read of guest memory (taa-upscale, renderPssr.cpp).
uint64_t EbootBase();
bool     ReadGuest(uint64_t addr, void* out, size_t n);
void SetProFlag(uint8_t v, const char* phase);
// Agranda el presupuesto de RenderGpuWcLarge (tabla 0xaddf468) antes de que se cree el heap (0x3cc5929).
// KYTY_WOLV_PRO_WC_EXTRA_MB (512 por defecto).
void GrowWcLargeBudget(const char* phase);

} // namespace Kernel::Res3dGuard

#endif
