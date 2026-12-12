#ifndef EMULATOR_SRC_KERNEL_GAMESETTINGSGUARD_H_
#define EMULATOR_SRC_KERNEL_GAMESETTINGSGUARD_H_

#include <cstdint>
#include <string>

// Wolverine port: the launcher's "Imagen" values written straight into the game's settings sections in guest memory,
// and kept there (the game's PerfSpecs / modes / defaults can rewrite them). Ghidra (eboot PPSA03671 v01.001.005,
// image base 0): FUN_03a147b0 (the `{ Seccion.Campo=valor }` setter) finds a section in the sorted table
// [_DAT_0addbf28] (count _DAT_0addbf20, 16-byte entries {u32 crc, u64 entry}); entry+8 = instance, entry+0x10 = type;
// type+0x18 u16 field count, +0x58 u32 field crcs, +0x68 u8 kinds (08 float, 06 int32, 02 uint32), +0x88 u32 offsets.
// CRC: start 0xedb88320, table at 0x07e1e0d0 (read from the game itself).
// KYTY_GAME_SETTINGS="Render.Campo=valor;...": the values. KYTY_GAME_SETTINGS_GUARD=0: only check and log, never write.
// KYTY_WOLV_UNCAP=1: the game's frame pacer kept at mode 0 (no fps cap; addresses in the .cpp), log [fps].
// KYTY_WOLV_PLAYER="61=1;79=0;...": the game's player options (PlayerSettings 0x0a917ea8) kept at these values.
// "RT.ApagarTodo=1" in KYTY_GAME_SETTINGS (launcher: ray_tracing=0 with KYTY_WOLV_RT_OFF_ALL=1): the game's whole ray
// tracing off through its global view settings 0x0beab428 (addresses in the .cpp); "=0" puts the game's values back. Log [rt].
// KYTY_WOLV_SKIP_INTRO=1: the boot movie (logos / notices) cut like the game's own movie skip (entity +0x170 = 2); log [intro].
// Bool fields (kind 0x0f) are written as one byte.
namespace Kernel::GameSettingsGuard {

void OnModuleLoaded(const char* name, uint64_t base);
void SetTargets(const std::string& spec);
void NoteLoadFrame(); // renderer: a load frame (>= 8000 dispatches); [tex-stream] logs the streaming job's values for 5 s // F1 menu: new values, applied at the next pass (<= 0.2 s)

} // namespace Kernel::GameSettingsGuard

#endif
