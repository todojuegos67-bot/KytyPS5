#pragma once
// GENERADO por tools/rn/escena/gen.py (NO EDITAR A MANO) desde el log 20261209-113849-693.out.log.
// Por programa: punteros (0 = la tabla de usuario del draw), datos al UBO, V# (fila / flujo), T#/S#. Ver rn-escena-pura.cpp.
#include <cstdint>
#if __has_include("gpu_blit_shaders/gpu_escena_vs_02141df2_spv.h")
#include "gpu_blit_shaders/gpu_escena_ps_0fa76dcd_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_2d6edca1_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_3ab9aab6_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_5ce352f6_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_6149f4b7_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_69377197_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_6e9b9bdf_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_7060f8c0_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_81e7fa2d_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_8a91c798_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_8c1465c8_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_97ff5cd5_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_a117a07b_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_bdbb42aa_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_befcd0c9_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_d13d086f_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_d648c075_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_dd82a136_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_e34eb189_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_ec30e150_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_02141df2_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_1ce3a015_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_3d54893f_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_6f21e029_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_701c81c7_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_9bac8ec6_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_9ded19b5_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_bd5db1a6_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_f19b3abe_spv.h"
#define ESCENA_PURA_SPV 1
#endif
namespace EscenaPuraT {
struct Ptr { uint8_t base; uint16_t off; };
struct Dato { uint8_t ptr; uint16_t off; uint16_t ubo; };
struct Vsh { uint8_t ptr; uint16_t off; uint8_t fila; uint8_t w0; uint16_t ubo; uint16_t bytes; uint8_t fmt; uint8_t flujo; };
struct Tsh { uint8_t tptr; uint16_t toff; uint8_t sptr; uint16_t soff; uint8_t dim; };
struct Prog { uint64_t fnv; uint32_t dw; const Ptr* p; uint8_t np; const Dato* d; uint8_t nd; const Vsh* v; uint8_t nv; const Tsh* t; uint8_t nt; uint16_t ubo_dw, ubo_s10; uint8_t flujos; const uint32_t* spv; uint32_t spv_bytes; uint8_t mrt; };
// PS 0fa76dcdd446b76d
inline constexpr Ptr kP_ps_0fa76dcd[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_0fa76dcd[] = {{2, 0x104, 0}, {2, 0x108, 1}, {2, 0xc8, 2}, {2, 0xcc, 3}, {2, 0xb8, 4}, {2, 0x168, 5}, {2, 0x16c, 6}, {2, 0x78, 7}, {2, 0xf8, 8}, {2, 0x158, 9}, {2, 0x38, 10}, {3, 0x6b4, 11}, {3, 0x6b8, 12}, {2, 0x1cc, 13}, {2, 0x1e0, 14}, {2, 0x1e4, 15}, {2, 0x68, 16}, {2, 0x130, 17}, {2, 0x50, 18}, {2, 0x54, 19}, {2, 0x58, 20}, {2, 0x6c, 21}, {2, 0x90, 22}, {2, 0x94, 23}, {2, 0xbc, 24}, {2, 0xa0, 25}, {2, 0xa4, 26}, {2, 0xa8, 27}, {2, 0xe0, 28}, {2, 0xe4, 29}, {2, 0xe8, 30}, {3, 0x300, 31}, {3, 0x970, 32}, {2, 0x128, 33}, {2, 0x12c, 34}, {2, 0x120, 35}, {2, 0x15c, 36}, {2, 0x140, 37}, {2, 0x144, 38}, {2, 0x148, 39}, {2, 0x1d0, 40}, {2, 0x1d4, 41}, {3, 0x2d8, 42}, {2, 0x1b0, 43}, {2, 0x1b4, 44}, {3, 0x2d0, 45}, {3, 0x2d4, 46}, {2, 0x1a0, 47}, {2, 0x1a4, 48}, {2, 0x1a8, 49}, {2, 0x190, 50}, {2, 0x194, 51}, {2, 0x198, 52}, {2, 0x1c0, 53}, {2, 0x20, 54}, {3, 0x2a8, 55}, {3, 0x2ac, 56}};
inline constexpr Vsh kV_ps_0fa76dcd[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_0fa76dcd[] = {{2, 0x210, 1, 0x170, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x250, 1, 0xb0, 2}, {2, 0x230, 1, 0xb0, 2}, {2, 0x270, 1, 0x160, 2}, {2, 0x290, 1, 0xb0, 2}, {2, 0x2b0, 1, 0xb0, 2}, {2, 0x2d0, 1, 0x170, 2}, {2, 0x2f0, 1, 0xb0, 2}};
// PS 2d6edca10f0add46
inline constexpr Ptr kP_ps_2d6edca1[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_2d6edca1[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_2d6edca1[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_2d6edca1[] = {{2, 0x30, 1, 0xb0, 2}, {2, 0x50, 1, 0x160, 2}, {2, 0x10, 1, 0xb0, 2}};
// PS 3ab9aab6c6e453a8
inline constexpr Ptr kP_ps_3ab9aab6[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_3ab9aab6[] = {{2, 0x40, 0}, {4, 0x300, 1}, {2, 0x38, 2}, {2, 0x44, 3}, {2, 0x48, 4}, {2, 0x4c, 5}, {2, 0x50, 6}, {2, 0x54, 7}, {2, 0xa8, 8}, {2, 0x70, 9}, {2, 0x74, 10}, {2, 0x78, 11}, {2, 0x80, 12}, {2, 0x84, 13}, {2, 0x88, 14}, {2, 0x8c, 15}, {2, 0xac, 16}, {2, 0xb0, 17}, {2, 0x98, 18}, {2, 0x9c, 19}, {2, 0xa0, 20}, {2, 0xa4, 21}, {4, 0x970, 22}, {2, 0xd8, 23}, {4, 0x2a8, 24}, {4, 0x2ac, 25}};
inline constexpr Vsh kV_ps_3ab9aab6[] = {{3, 0x10, 1, 1, 26, 128, 0, 255}};
inline constexpr Tsh kT_ps_3ab9aab6[] = {{2, 0xf0, 1, 0xb0, 2}, {2, 0x150, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}, {2, 0x170, 1, 0xb0, 2}, {2, 0x190, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x230, 1, 0x160, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x210, 1, 0x140, 2}, {2, 0x130, 1, 0xb0, 2}, {2, 0x110, 1, 0xb0, 2}};
// PS 5ce352f6230a9c09
inline constexpr Ptr kP_ps_5ce352f6[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_5ce352f6[] = {{1, 0x174, 0}, {1, 0x178, 1}, {1, 0x38, 2}, {1, 0x1a0, 3}, {1, 0x210, 4}, {1, 0x214, 5}, {1, 0x138, 6}, {1, 0x13c, 7}, {1, 0xa0, 8}, {1, 0xa4, 9}, {1, 0x88, 10}, {1, 0x8c, 11}, {3, 0x6b4, 12}, {3, 0x6b8, 13}, {3, 0x2d0, 14}, {3, 0x2d4, 15}, {1, 0x1fc, 16}, {1, 0x128, 17}, {1, 0x168, 18}, {1, 0xa8, 19}, {1, 0x90, 20}, {1, 0xe8, 21}, {1, 0xd8, 22}, {3, 0x2d8, 23}, {1, 0x60, 24}, {1, 0x64, 25}, {1, 0x68, 26}, {1, 0x70, 27}, {1, 0x74, 28}, {1, 0x78, 29}, {1, 0xc0, 30}, {1, 0xc4, 31}, {1, 0xc8, 32}, {1, 0xdc, 33}, {1, 0x100, 34}, {1, 0x104, 35}, {1, 0x12c, 36}, {1, 0x110, 37}, {1, 0x114, 38}, {1, 0x118, 39}, {1, 0x150, 40}, {1, 0x154, 41}, {1, 0x158, 42}, {3, 0x300, 43}, {3, 0x970, 44}, {1, 0x198, 45}, {1, 0x19c, 46}, {1, 0x190, 47}, {1, 0x200, 48}, {1, 0x204, 49}, {1, 0x1e0, 50}, {1, 0x1e4, 51}, {1, 0x1d0, 52}, {1, 0x1d4, 53}, {1, 0x1d8, 54}, {1, 0x1c0, 55}, {1, 0x1c4, 56}, {1, 0x1c8, 57}, {1, 0x1f0, 58}, {1, 0x20, 59}, {3, 0x2a8, 60}, {3, 0x2ac, 61}};
inline constexpr Vsh kV_ps_5ce352f6[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_5ce352f6[] = {{1, 0x240, 2, 0x170, 2}, {1, 0x220, 2, 0xb0, 2}, {1, 0x2a0, 2, 0xb0, 2}, {1, 0x260, 2, 0xb0, 2}, {1, 0x2e0, 2, 0xb0, 2}, {1, 0x2c0, 2, 0x160, 2}, {1, 0x300, 2, 0xb0, 2}, {1, 0x320, 2, 0xb0, 2}, {1, 0x340, 2, 0x170, 2}, {1, 0x360, 2, 0xb0, 2}};
// PS 6149f4b7d4592cfe
inline constexpr Ptr kP_ps_6149f4b7[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_6149f4b7[] = {{2, 0x40, 0}, {2, 0x44, 1}, {3, 0x2a8, 2}, {3, 0x2ac, 3}};
inline constexpr Vsh kV_ps_6149f4b7[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_6149f4b7[] = {{2, 0xc0, 1, 0xb0, 2}, {2, 0x80, 1, 0xb0, 2}, {2, 0x60, 1, 0xb0, 2}, {2, 0xe0, 1, 0x160, 2}, {2, 0xa0, 1, 0x140, 2}};
// PS 693771979822e702
inline constexpr Ptr kP_ps_69377197[] = {{0, 0x8}, {0, 0x28}, {0, 0x18}, {0, 0x10}};
inline constexpr Dato kD_ps_69377197[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {3, 0x40, 2}, {3, 0x44, 3}, {3, 0x20, 4}, {3, 0x60, 5}, {3, 0xc8, 6}, {1, 0x300, 7}, {1, 0x2d8, 8}, {3, 0xf8, 9}, {3, 0x58, 10}, {3, 0x64, 11}, {3, 0x68, 12}, {3, 0x6c, 13}, {3, 0x70, 14}, {3, 0x74, 15}, {3, 0x90, 16}, {3, 0x94, 17}, {3, 0x98, 18}, {3, 0xa0, 19}, {3, 0xa4, 20}, {3, 0xa8, 21}, {3, 0xac, 22}, {3, 0xcc, 23}, {3, 0xd0, 24}, {3, 0xb8, 25}, {3, 0xbc, 26}, {3, 0xc0, 27}, {3, 0xc4, 28}, {1, 0x970, 29}, {1, 0x2a8, 30}, {1, 0x2ac, 31}};
inline constexpr Vsh kV_ps_69377197[] = {{4, 0x10, 1, 1, 32, 128, 0, 255}};
inline constexpr Tsh kT_ps_69377197[] = {{3, 0x170, 2, 0x160, 2}, {3, 0x110, 2, 0xb0, 2}, {3, 0x150, 2, 0xb0, 2}, {3, 0x130, 2, 0xb0, 2}, {3, 0x190, 2, 0xb0, 2}, {3, 0x210, 2, 0xb0, 2}, {3, 0x1b0, 2, 0xb0, 2}, {3, 0x1d0, 2, 0xb0, 2}, {3, 0x1f0, 2, 0xb0, 2}, {3, 0x270, 2, 0x160, 2}, {3, 0x230, 2, 0xb0, 2}, {3, 0x250, 2, 0x140, 2}};
// PS 6e9b9bdf94525063
inline constexpr Ptr kP_ps_6e9b9bdf[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_6e9b9bdf[] = {{1, 0xec, 0}, {1, 0xf0, 1}, {1, 0x118, 2}, {1, 0x11c, 3}, {1, 0x120, 4}, {1, 0x124, 5}, {1, 0x10, 6}, {1, 0x14, 7}, {1, 0x18, 8}, {1, 0x1c, 9}, {1, 0x20, 10}, {1, 0x24, 11}, {1, 0x28, 12}, {1, 0x2c, 13}, {1, 0x34, 14}, {1, 0x38, 15}, {1, 0x3c, 16}, {1, 0x40, 17}, {1, 0x44, 18}, {1, 0x48, 19}, {1, 0x4c, 20}, {1, 0x78, 21}, {1, 0x7c, 22}, {1, 0x60, 23}, {1, 0x64, 24}, {1, 0xa8, 25}, {1, 0xac, 26}, {1, 0x138, 27}, {1, 0x13c, 28}, {1, 0xe0, 29}, {1, 0xfc, 30}, {1, 0x54, 31}, {3, 0x2d0, 32}, {3, 0x2d4, 33}, {3, 0x2d8, 34}, {1, 0x80, 35}, {1, 0xb0, 36}, {1, 0x128, 37}, {3, 0x660, 38}, {3, 0x664, 39}, {3, 0x668, 40}, {3, 0x66c, 41}, {3, 0x640, 42}, {3, 0x644, 43}, {3, 0x648, 44}, {3, 0x64c, 45}, {1, 0xe4, 46}, {1, 0xe8, 47}, {1, 0xd0, 48}, {1, 0xd4, 49}, {1, 0xd8, 50}, {1, 0xf8, 51}, {1, 0x100, 52}, {1, 0x12c, 53}, {1, 0x50, 54}, {3, 0x2a8, 55}, {3, 0x2ac, 56}};
inline constexpr Vsh kV_ps_6e9b9bdf[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_6e9b9bdf[] = {{1, 0x230, 2, 0x160, 2}, {1, 0x1d0, 2, 0x160, 2}, {1, 0x2f0, 2, 0x160, 2}, {1, 0x290, 2, 0x160, 2}, {1, 0x150, 2, 0xc0, 2}, {1, 0x190, 2, 0xb0, 2}, {1, 0x1b0, 2, 0xb0, 2}, {1, 0x1f0, 2, 0xb0, 2}, {1, 0x210, 2, 0xb0, 2}, {1, 0x250, 2, 0xb0, 2}, {1, 0x270, 2, 0xb0, 2}, {3, 0xb60, 2, 0xc0, 2}, {1, 0x2b0, 2, 0xb0, 2}, {1, 0x2d0, 2, 0xb0, 2}};
// PS 7060f8c0688bc6cd
inline constexpr Ptr kP_ps_7060f8c0[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_7060f8c0[] = {{2, 0x40, 0}, {4, 0x300, 1}, {2, 0x38, 2}, {2, 0x44, 3}, {2, 0x48, 4}, {2, 0x4c, 5}, {2, 0x50, 6}, {2, 0x54, 7}, {2, 0xa8, 8}, {2, 0x70, 9}, {2, 0x74, 10}, {2, 0x78, 11}, {2, 0x80, 12}, {2, 0x84, 13}, {2, 0x88, 14}, {2, 0x8c, 15}, {2, 0xac, 16}, {2, 0xb0, 17}, {2, 0x98, 18}, {2, 0x9c, 19}, {2, 0xa0, 20}, {2, 0xa4, 21}, {4, 0x970, 22}, {2, 0xd8, 23}, {4, 0x2a8, 24}, {4, 0x2ac, 25}};
inline constexpr Vsh kV_ps_7060f8c0[] = {{3, 0x10, 1, 1, 26, 128, 0, 255}};
inline constexpr Tsh kT_ps_7060f8c0[] = {{2, 0xf0, 1, 0xb0, 2}, {2, 0x170, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x190, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}, {2, 0x250, 1, 0x160, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x230, 1, 0x140, 2}, {2, 0x130, 1, 0xb0, 2}, {2, 0x150, 1, 0x160, 2}, {2, 0x110, 1, 0xb0, 2}};
// PS 81e7fa2d8b2d5cc3
inline constexpr Ptr kP_ps_81e7fa2d[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_81e7fa2d[] = {{2, 0x40, 0}, {4, 0x300, 1}, {2, 0x38, 2}, {2, 0x44, 3}, {2, 0x48, 4}, {2, 0x4c, 5}, {2, 0x50, 6}, {2, 0x54, 7}, {2, 0xa8, 8}, {2, 0x70, 9}, {2, 0x74, 10}, {2, 0x78, 11}, {2, 0x80, 12}, {2, 0x84, 13}, {2, 0x88, 14}, {2, 0x8c, 15}, {2, 0xac, 16}, {2, 0xb0, 17}, {2, 0x98, 18}, {2, 0x9c, 19}, {2, 0xa0, 20}, {2, 0xa4, 21}, {4, 0x970, 22}, {2, 0xd8, 23}, {4, 0x2a8, 24}, {4, 0x2ac, 25}};
inline constexpr Vsh kV_ps_81e7fa2d[] = {{3, 0x10, 1, 1, 26, 128, 0, 255}};
inline constexpr Tsh kT_ps_81e7fa2d[] = {{2, 0xf0, 1, 0xb0, 2}, {2, 0x170, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x190, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}, {2, 0x250, 1, 0x160, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x230, 1, 0x140, 2}, {2, 0x130, 1, 0xb0, 2}, {2, 0x150, 1, 0x160, 2}, {2, 0x110, 1, 0xb0, 2}};
// PS 8a91c79862ab7cf9
inline constexpr Ptr kP_ps_8a91c798[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_8a91c798[] = {{1, 0x1cc, 0}, {1, 0x1e0, 1}, {1, 0x1e4, 2}, {1, 0xc8, 3}, {1, 0xcc, 4}, {1, 0xb8, 5}, {1, 0x168, 6}, {1, 0x16c, 7}, {1, 0xf8, 8}, {1, 0x104, 9}, {1, 0x108, 10}, {1, 0x38, 11}, {1, 0x78, 12}, {3, 0x6b4, 13}, {3, 0x6b8, 14}, {1, 0x158, 15}, {1, 0x130, 16}, {1, 0x68, 17}, {1, 0x50, 18}, {1, 0x54, 19}, {1, 0x58, 20}, {1, 0x6c, 21}, {1, 0x90, 22}, {1, 0x94, 23}, {1, 0xbc, 24}, {1, 0xa0, 25}, {1, 0xa4, 26}, {1, 0xa8, 27}, {1, 0xe0, 28}, {1, 0xe4, 29}, {1, 0xe8, 30}, {3, 0x300, 31}, {3, 0x970, 32}, {1, 0x128, 33}, {1, 0x12c, 34}, {1, 0x120, 35}, {1, 0x15c, 36}, {1, 0x140, 37}, {1, 0x144, 38}, {1, 0x148, 39}, {1, 0x1d0, 40}, {1, 0x1d4, 41}, {3, 0x2d8, 42}, {1, 0x1b0, 43}, {1, 0x1b4, 44}, {3, 0x2d0, 45}, {3, 0x2d4, 46}, {1, 0x1a0, 47}, {1, 0x1a4, 48}, {1, 0x1a8, 49}, {1, 0x190, 50}, {1, 0x194, 51}, {1, 0x198, 52}, {1, 0x1c0, 53}, {1, 0x20, 54}, {3, 0x2a8, 55}, {3, 0x2ac, 56}};
inline constexpr Vsh kV_ps_8a91c798[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_8a91c798[] = {{1, 0x210, 2, 0x170, 2}, {1, 0x1f0, 2, 0xb0, 2}, {1, 0x250, 2, 0xb0, 2}, {1, 0x230, 2, 0xb0, 2}, {1, 0x270, 2, 0x160, 2}, {1, 0x290, 2, 0xb0, 2}, {1, 0x2b0, 2, 0xb0, 2}, {1, 0x2d0, 2, 0x170, 2}, {1, 0x2f0, 2, 0xb0, 2}};
// PS 8c1465c85a4e7707
inline constexpr Ptr kP_ps_8c1465c8[] = {{0, 0x8}, {0, 0x28}, {0, 0x18}};
inline constexpr Dato kD_ps_8c1465c8[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {3, 0x20, 2}, {3, 0x24, 3}, {1, 0x2d8, 4}, {3, 0x10, 5}, {3, 0x28, 6}, {1, 0x2a8, 7}, {1, 0x2ac, 8}};
inline constexpr Vsh kV_ps_8c1465c8[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_8c1465c8[] = {{3, 0x70, 2, 0x160, 2}, {3, 0x50, 2, 0xb0, 2}, {3, 0x30, 2, 0xb0, 2}};
// PS 97ff5cd58c1114e1
inline constexpr Ptr kP_ps_97ff5cd5[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_97ff5cd5[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_97ff5cd5[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_97ff5cd5[] = {{2, 0x30, 1, 0xb0, 2}, {2, 0x50, 1, 0x160, 2}, {2, 0x10, 1, 0xb0, 2}};
// PS a117a07b1ea0c651
inline constexpr Ptr kP_ps_a117a07b[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_a117a07b[] = {{2, 0x40, 0}, {4, 0x300, 1}, {2, 0x38, 2}, {2, 0x44, 3}, {2, 0x48, 4}, {2, 0x4c, 5}, {2, 0x50, 6}, {2, 0x54, 7}, {2, 0xa8, 8}, {2, 0x70, 9}, {2, 0x74, 10}, {2, 0x78, 11}, {2, 0x80, 12}, {2, 0x84, 13}, {2, 0x88, 14}, {2, 0x8c, 15}, {2, 0xac, 16}, {2, 0xb0, 17}, {2, 0x98, 18}, {2, 0x9c, 19}, {2, 0xa0, 20}, {2, 0xa4, 21}, {4, 0x970, 22}, {2, 0xd8, 23}, {4, 0x2a8, 24}, {4, 0x2ac, 25}};
inline constexpr Vsh kV_ps_a117a07b[] = {{3, 0x10, 1, 1, 26, 128, 0, 255}};
inline constexpr Tsh kT_ps_a117a07b[] = {{2, 0xf0, 1, 0xb0, 2}, {2, 0x170, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x190, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}, {2, 0x250, 1, 0x160, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x230, 1, 0x140, 2}, {2, 0x130, 1, 0xb0, 2}, {2, 0x150, 1, 0x160, 2}, {2, 0x110, 1, 0xb0, 2}};
// PS bdbb42aa8adcf8b3
inline constexpr Ptr kP_ps_bdbb42aa[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_bdbb42aa[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_bdbb42aa[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_bdbb42aa[] = {{2, 0x60, 1, 0xb0, 2}, {2, 0x80, 1, 0x160, 2}, {2, 0x20, 1, 0xb0, 2}};
// PS befcd0c98a006dda
inline constexpr Ptr kP_ps_befcd0c9[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_befcd0c9[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_befcd0c9[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_befcd0c9[] = {{2, 0x30, 1, 0xb0, 2}, {2, 0x50, 1, 0x160, 2}, {2, 0x10, 1, 0xb0, 2}};
// PS d13d086f9764624c
inline constexpr Ptr kP_ps_d13d086f[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_d13d086f[] = {{2, 0xd8, 0}, {2, 0xdc, 1}, {2, 0x114, 2}, {2, 0x118, 3}, {2, 0x108, 4}, {2, 0x178, 5}, {2, 0x17c, 6}, {2, 0x1dc, 7}, {2, 0x88, 8}, {2, 0xc8, 9}, {2, 0x1f0, 10}, {2, 0x1f4, 11}, {2, 0x38, 12}, {2, 0x140, 13}, {3, 0x6b4, 14}, {3, 0x6b8, 15}, {2, 0x168, 16}, {2, 0x78, 17}, {2, 0x60, 18}, {2, 0x64, 19}, {2, 0x68, 20}, {2, 0x7c, 21}, {2, 0xa0, 22}, {2, 0xa4, 23}, {2, 0xcc, 24}, {2, 0xb0, 25}, {2, 0xb4, 26}, {2, 0xb8, 27}, {2, 0xf0, 28}, {2, 0xf4, 29}, {2, 0xf8, 30}, {3, 0x300, 31}, {3, 0x970, 32}, {2, 0x138, 33}, {2, 0x13c, 34}, {2, 0x130, 35}, {2, 0x16c, 36}, {2, 0x150, 37}, {2, 0x154, 38}, {2, 0x158, 39}, {2, 0x1e0, 40}, {2, 0x1e4, 41}, {3, 0x2d8, 42}, {2, 0x1c0, 43}, {2, 0x1c4, 44}, {3, 0x2d0, 45}, {3, 0x2d4, 46}, {2, 0x1b0, 47}, {2, 0x1b4, 48}, {2, 0x1b8, 49}, {2, 0x1a0, 50}, {2, 0x1a4, 51}, {2, 0x1a8, 52}, {2, 0x1d0, 53}, {2, 0x20, 54}, {3, 0x2a8, 55}, {3, 0x2ac, 56}};
inline constexpr Vsh kV_ps_d13d086f[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_d13d086f[] = {{2, 0x220, 1, 0x170, 2}, {2, 0x280, 1, 0xb0, 2}, {2, 0x200, 1, 0xb0, 2}, {2, 0x2a0, 1, 0x160, 2}, {2, 0x240, 1, 0xb0, 2}, {2, 0x2c0, 1, 0xb0, 2}, {2, 0x2e0, 1, 0xb0, 2}, {2, 0x300, 1, 0x170, 2}, {2, 0x320, 1, 0xb0, 2}};
// PS d648c07528912fff
inline constexpr Ptr kP_ps_d648c075[] = {{0, 0x18}, {0, 0x8}, {0, 0x28}};
inline constexpr Dato kD_ps_d648c075[] = {{1, 0x70, 0}, {1, 0x74, 1}, {1, 0x78, 2}, {1, 0x7c, 3}, {2, 0x300, 4}, {2, 0x2d0, 5}, {2, 0x2d4, 6}, {2, 0x2d8, 7}, {1, 0x80, 8}, {1, 0x84, 9}, {1, 0x20, 10}, {1, 0x24, 11}, {1, 0x28, 12}, {1, 0x2c, 13}, {1, 0x30, 14}, {1, 0x34, 15}, {1, 0x38, 16}, {1, 0x3c, 17}, {1, 0x40, 18}, {1, 0x44, 19}, {1, 0x48, 20}, {1, 0x4c, 21}, {1, 0x58, 22}, {1, 0x5c, 23}, {2, 0x2a8, 24}, {2, 0x2ac, 25}, {1, 0x50, 26}, {2, 0x970, 27}, {1, 0x60, 28}, {1, 0x64, 29}, {1, 0x10, 30}};
inline constexpr Vsh kV_ps_d648c075[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_d648c075[] = {{1, 0x190, 3, 0x160, 2}, {1, 0x170, 3, 0xb0, 2}, {1, 0x110, 3, 0x160, 2}, {1, 0x130, 3, 0xb0, 2}, {1, 0x150, 3, 0xb0, 2}, {1, 0xb0, 3, 0xb0, 2}, {1, 0xf0, 3, 0x160, 2}, {1, 0x90, 3, 0xb0, 2}, {1, 0xd0, 3, 0x140, 2}};
// PS dd82a13689526371
inline constexpr Ptr kP_ps_dd82a136[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_dd82a136[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_dd82a136[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_dd82a136[] = {{2, 0x30, 1, 0xb0, 2}, {2, 0x10, 1, 0xb0, 2}, {2, 0x50, 1, 0x160, 2}};
// PS e34eb189ce3af4c5
inline constexpr Ptr kP_ps_e34eb189[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_e34eb189[] = {{2, 0x40, 0}, {4, 0x300, 1}, {2, 0x38, 2}, {2, 0x44, 3}, {2, 0x48, 4}, {2, 0x4c, 5}, {2, 0x50, 6}, {2, 0x54, 7}, {2, 0xa8, 8}, {2, 0x70, 9}, {2, 0x74, 10}, {2, 0x78, 11}, {2, 0x80, 12}, {2, 0x84, 13}, {2, 0x88, 14}, {2, 0x8c, 15}, {2, 0xac, 16}, {2, 0xb0, 17}, {2, 0x98, 18}, {2, 0x9c, 19}, {2, 0xa0, 20}, {2, 0xa4, 21}, {4, 0x970, 22}, {2, 0xd8, 23}, {4, 0x2a8, 24}, {4, 0x2ac, 25}};
inline constexpr Vsh kV_ps_e34eb189[] = {{3, 0x10, 1, 1, 26, 128, 0, 255}};
inline constexpr Tsh kT_ps_e34eb189[] = {{2, 0xf0, 1, 0xb0, 2}, {2, 0x170, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x190, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}, {2, 0x250, 1, 0x160, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x230, 1, 0x140, 2}, {2, 0x130, 1, 0xb0, 2}, {2, 0x150, 1, 0x160, 2}, {2, 0x110, 1, 0xb0, 2}};
// PS ec30e150854ffa60
inline constexpr Ptr kP_ps_ec30e150[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_ec30e150[] = {{2, 0x50, 0}, {2, 0x54, 1}, {2, 0x58, 2}, {2, 0x5c, 3}, {3, 0x300, 4}, {3, 0x2a8, 5}, {3, 0x2ac, 6}, {2, 0x6c, 7}, {2, 0x70, 8}, {2, 0x60, 9}, {2, 0x64, 10}, {2, 0x40, 11}, {2, 0x80, 12}, {3, 0x970, 13}};
inline constexpr Vsh kV_ps_ec30e150[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_ec30e150[] = {{2, 0xe0, 1, 0xb0, 2}, {2, 0xc0, 1, 0xb0, 2}, {2, 0xa0, 1, 0xb0, 2}, {2, 0x100, 1, 0x160, 2}, {2, 0x140, 1, 0x160, 2}, {2, 0x120, 1, 0xb0, 2}, {2, 0x160, 1, 0x140, 2}};
// VS 02141df2d7095667
inline constexpr Ptr kP_vs_02141df2[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_02141df2[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}};
inline constexpr Vsh kV_vs_02141df2[] = {{1, 0x10, 1, 1, 31, 100, 0, 255}, {2, 0x10, 0, 0, 56, 0, 1, 0}, {3, 0x80, 0, 0, 60, 0, 1, 1}, {3, 0x10, 0, 0, 64, 0, 1, 2}, {3, 0x40, 0, 0, 68, 0, 1, 3}};
inline constexpr Tsh kT_vs_02141df2[] = {{0, 0, 0, 0, 0}};
// VS 1ce3a015332382b6
inline constexpr Ptr kP_vs_1ce3a015[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_1ce3a015[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}};
inline constexpr Vsh kV_vs_1ce3a015[] = {{1, 0x10, 1, 1, 31, 100, 0, 255}, {2, 0x10, 0, 0, 56, 0, 1, 0}, {3, 0x80, 0, 0, 60, 0, 1, 1}, {3, 0x10, 0, 0, 64, 0, 1, 2}, {3, 0x40, 0, 0, 68, 0, 1, 3}};
inline constexpr Tsh kT_vs_1ce3a015[] = {{0, 0, 0, 0, 0}};
// VS 3d54893fd90d18ee
inline constexpr Ptr kP_vs_3d54893f[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_3d54893f[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_3d54893f[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0xa0, 0, 0, 72, 0, 1, 3}, {3, 0x40, 0, 0, 76, 0, 1, 4}};
inline constexpr Tsh kT_vs_3d54893f[] = {{0, 0, 0, 0, 0}};
// VS 6f21e0295b16db87
inline constexpr Ptr kP_vs_6f21e029[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_6f21e029[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_6f21e029[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0x40, 0, 0, 72, 0, 1, 3}};
inline constexpr Tsh kT_vs_6f21e029[] = {{0, 0, 0, 0, 0}};
// VS 701c81c76d68a772
inline constexpr Ptr kP_vs_701c81c7[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_701c81c7[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_701c81c7[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0x90, 0, 0, 72, 0, 1, 3}, {3, 0xa0, 0, 0, 76, 0, 1, 4}, {3, 0x40, 0, 0, 80, 0, 1, 5}};
inline constexpr Tsh kT_vs_701c81c7[] = {{0, 0, 0, 0, 0}};
// VS 9bac8ec6d8970cab
inline constexpr Ptr kP_vs_9bac8ec6[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_9bac8ec6[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x1c0, 17}, {4, 0x1c4, 18}, {4, 0x170, 19}, {4, 0x174, 20}, {4, 0x178, 21}, {4, 0x17c, 22}, {4, 0x140, 23}, {4, 0x144, 24}, {4, 0x148, 25}, {4, 0x14c, 26}, {4, 0x150, 27}, {4, 0x154, 28}, {4, 0x158, 29}, {4, 0x15c, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_9bac8ec6[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x10, 0, 0, 64, 0, 1, 1}, {3, 0x80, 0, 0, 68, 0, 1, 2}, {3, 0x30, 0, 0, 72, 0, 1, 3}, {3, 0x40, 0, 0, 76, 0, 1, 4}};
inline constexpr Tsh kT_vs_9bac8ec6[] = {{0, 0, 0, 0, 0}};
// VS 9ded19b588540a3a
inline constexpr Ptr kP_vs_9ded19b5[] = {{0, 0x0}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_vs_9ded19b5[] = {{3, 0xc0, 0}, {3, 0xc4, 1}, {3, 0xc8, 2}, {3, 0xcc, 3}, {3, 0xd0, 4}, {3, 0xd4, 5}, {3, 0xd8, 6}, {3, 0xdc, 7}, {3, 0xe0, 8}, {3, 0xe4, 9}, {3, 0xe8, 10}, {3, 0xec, 11}, {3, 0xf0, 12}, {3, 0xf4, 13}, {3, 0xf8, 14}, {3, 0xfc, 15}, {3, 0x140, 16}, {3, 0x144, 17}, {3, 0x148, 18}, {3, 0x14c, 19}, {3, 0x150, 20}, {3, 0x154, 21}, {3, 0x158, 22}, {3, 0x15c, 23}, {3, 0x170, 24}, {3, 0x174, 25}, {3, 0x178, 26}, {3, 0x17c, 27}, {3, 0x1c0, 28}, {3, 0x1c4, 29}, {3, 0x2d0, 30}, {3, 0x2d4, 31}, {3, 0x2d8, 32}};
inline constexpr Vsh kV_vs_9ded19b5[] = {{1, 0x80, 0, 0, 48, 0, 1, 0}, {2, 0x10, 1, 1, 33, 48, 0, 255}, {1, 0x10, 0, 0, 52, 0, 1, 1}, {1, 0x40, 0, 0, 56, 0, 1, 2}};
inline constexpr Tsh kT_vs_9ded19b5[] = {{0, 0, 0, 0, 0}};
// VS bd5db1a6f2fda561
inline constexpr Ptr kP_vs_bd5db1a6[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_bd5db1a6[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_bd5db1a6[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0x40, 0, 0, 72, 0, 1, 3}};
inline constexpr Tsh kT_vs_bd5db1a6[] = {{0, 0, 0, 0, 0}};
// VS f19b3abebdceb91f
inline constexpr Ptr kP_vs_f19b3abe[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_f19b3abe[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_f19b3abe[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0x90, 0, 0, 72, 0, 1, 3}, {3, 0xa0, 0, 0, 76, 0, 1, 4}, {3, 0x40, 0, 0, 80, 0, 1, 5}};
inline constexpr Tsh kT_vs_f19b3abe[] = {{0, 0, 0, 0, 0}};
#if defined(ESCENA_PURA_SPV)
#define SPV_(x) x
#define SPVB_(x) static_cast<uint32_t>(sizeof(x))
#else
#define SPV_(x) nullptr
#define SPVB_(x) 0u
#endif
inline constexpr Prog kProgs[] = {
    {0x0fa76dcdd446b76dull, 865, kP_ps_0fa76dcd, 3, kD_ps_0fa76dcd, 57, kV_ps_0fa76dcd, 0, kT_ps_0fa76dcd, 9, 60, 57, 0, SPV_(GPU_ESCENA_PS_0FA76DCD_SPV), SPVB_(GPU_ESCENA_PS_0FA76DCD_SPV), 0x3f}, // ps 0fa76dcdd446b76d
    {0x2d6edca10f0add46ull, 345, kP_ps_2d6edca1, 3, kD_ps_2d6edca1, 2, kV_ps_2d6edca1, 0, kT_ps_2d6edca1, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_2D6EDCA1_SPV), SPVB_(GPU_ESCENA_PS_2D6EDCA1_SPV), 0x1f}, // ps 2d6edca10f0add46
    {0x3ab9aab6c6e453a8ull, 567, kP_ps_3ab9aab6, 4, kD_ps_3ab9aab6, 26, kV_ps_3ab9aab6, 1, kT_ps_3ab9aab6, 11, 60, 58, 0, SPV_(GPU_ESCENA_PS_3AB9AAB6_SPV), SPVB_(GPU_ESCENA_PS_3AB9AAB6_SPV), 0x3f}, // ps 3ab9aab6c6e453a8
    {0x5ce352f6230a9c09ull, 932, kP_ps_5ce352f6, 3, kD_ps_5ce352f6, 62, kV_ps_5ce352f6, 0, kT_ps_5ce352f6, 10, 64, 62, 0, SPV_(GPU_ESCENA_PS_5CE352F6_SPV), SPVB_(GPU_ESCENA_PS_5CE352F6_SPV), 0x3f}, // ps 5ce352f6230a9c09
    {0x6149f4b7d4592cfeull, 364, kP_ps_6149f4b7, 3, kD_ps_6149f4b7, 4, kV_ps_6149f4b7, 0, kT_ps_6149f4b7, 5, 8, 4, 0, SPV_(GPU_ESCENA_PS_6149F4B7_SPV), SPVB_(GPU_ESCENA_PS_6149F4B7_SPV), 0x3f}, // ps 6149f4b7d4592cfe
    {0x693771979822e702ull, 644, kP_ps_69377197, 4, kD_ps_69377197, 32, kV_ps_69377197, 1, kT_ps_69377197, 12, 68, 64, 0, SPV_(GPU_ESCENA_PS_69377197_SPV), SPVB_(GPU_ESCENA_PS_69377197_SPV), 0x3f}, // ps 693771979822e702
    {0x6e9b9bdf94525063ull, 1155, kP_ps_6e9b9bdf, 3, kD_ps_6e9b9bdf, 57, kV_ps_6e9b9bdf, 0, kT_ps_6e9b9bdf, 14, 60, 57, 0, SPV_(GPU_ESCENA_PS_6E9B9BDF_SPV), SPVB_(GPU_ESCENA_PS_6E9B9BDF_SPV), 0x1f}, // ps 6e9b9bdf94525063
    {0x7060f8c0688bc6cdull, 568, kP_ps_7060f8c0, 4, kD_ps_7060f8c0, 26, kV_ps_7060f8c0, 1, kT_ps_7060f8c0, 12, 60, 58, 0, SPV_(GPU_ESCENA_PS_7060F8C0_SPV), SPVB_(GPU_ESCENA_PS_7060F8C0_SPV), 0x3f}, // ps 7060f8c0688bc6cd
    {0x81e7fa2d8b2d5cc3ull, 573, kP_ps_81e7fa2d, 4, kD_ps_81e7fa2d, 26, kV_ps_81e7fa2d, 1, kT_ps_81e7fa2d, 12, 60, 58, 0, SPV_(GPU_ESCENA_PS_81E7FA2D_SPV), SPVB_(GPU_ESCENA_PS_81E7FA2D_SPV), 0x3f}, // ps 81e7fa2d8b2d5cc3
    {0x8a91c79862ab7cf9ull, 887, kP_ps_8a91c798, 3, kD_ps_8a91c798, 57, kV_ps_8a91c798, 0, kT_ps_8a91c798, 9, 60, 57, 0, SPV_(GPU_ESCENA_PS_8A91C798_SPV), SPVB_(GPU_ESCENA_PS_8A91C798_SPV), 0x3f}, // ps 8a91c79862ab7cf9
    {0x8c1465c85a4e7707ull, 400, kP_ps_8c1465c8, 3, kD_ps_8c1465c8, 9, kV_ps_8c1465c8, 0, kT_ps_8c1465c8, 3, 12, 9, 0, SPV_(GPU_ESCENA_PS_8C1465C8_SPV), SPVB_(GPU_ESCENA_PS_8C1465C8_SPV), 0x1f}, // ps 8c1465c85a4e7707
    {0x97ff5cd58c1114e1ull, 335, kP_ps_97ff5cd5, 3, kD_ps_97ff5cd5, 2, kV_ps_97ff5cd5, 0, kT_ps_97ff5cd5, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_97FF5CD5_SPV), SPVB_(GPU_ESCENA_PS_97FF5CD5_SPV), 0x1f}, // ps 97ff5cd58c1114e1
    {0xa117a07b1ea0c651ull, 587, kP_ps_a117a07b, 4, kD_ps_a117a07b, 26, kV_ps_a117a07b, 1, kT_ps_a117a07b, 12, 60, 58, 0, SPV_(GPU_ESCENA_PS_A117A07B_SPV), SPVB_(GPU_ESCENA_PS_A117A07B_SPV), 0x3f}, // ps a117a07b1ea0c651
    {0xbdbb42aa8adcf8b3ull, 334, kP_ps_bdbb42aa, 3, kD_ps_bdbb42aa, 2, kV_ps_bdbb42aa, 0, kT_ps_bdbb42aa, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_BDBB42AA_SPV), SPVB_(GPU_ESCENA_PS_BDBB42AA_SPV), 0x1f}, // ps bdbb42aa8adcf8b3
    {0xbefcd0c98a006ddaull, 327, kP_ps_befcd0c9, 3, kD_ps_befcd0c9, 2, kV_ps_befcd0c9, 0, kT_ps_befcd0c9, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_BEFCD0C9_SPV), SPVB_(GPU_ESCENA_PS_BEFCD0C9_SPV), 0x1f}, // ps befcd0c98a006dda
    {0xd13d086f9764624cull, 880, kP_ps_d13d086f, 3, kD_ps_d13d086f, 57, kV_ps_d13d086f, 0, kT_ps_d13d086f, 9, 60, 57, 0, SPV_(GPU_ESCENA_PS_D13D086F_SPV), SPVB_(GPU_ESCENA_PS_D13D086F_SPV), 0x3f}, // ps d13d086f9764624c
    {0xd648c07528912fffull, 486, kP_ps_d648c075, 3, kD_ps_d648c075, 31, kV_ps_d648c075, 0, kT_ps_d648c075, 9, 32, 31, 0, SPV_(GPU_ESCENA_PS_D648C075_SPV), SPVB_(GPU_ESCENA_PS_D648C075_SPV), 0x3f}, // ps d648c07528912fff
    {0xdd82a13689526371ull, 324, kP_ps_dd82a136, 3, kD_ps_dd82a136, 2, kV_ps_dd82a136, 0, kT_ps_dd82a136, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_DD82A136_SPV), SPVB_(GPU_ESCENA_PS_DD82A136_SPV), 0x1f}, // ps dd82a13689526371
    {0xe34eb189ce3af4c5ull, 582, kP_ps_e34eb189, 4, kD_ps_e34eb189, 26, kV_ps_e34eb189, 1, kT_ps_e34eb189, 12, 60, 58, 0, SPV_(GPU_ESCENA_PS_E34EB189_SPV), SPVB_(GPU_ESCENA_PS_E34EB189_SPV), 0x3f}, // ps e34eb189ce3af4c5
    {0xec30e150854ffa60ull, 393, kP_ps_ec30e150, 3, kD_ps_ec30e150, 14, kV_ps_ec30e150, 0, kT_ps_ec30e150, 7, 16, 14, 0, SPV_(GPU_ESCENA_PS_EC30E150_SPV), SPVB_(GPU_ESCENA_PS_EC30E150_SPV), 0x3f}, // ps ec30e150854ffa60
    {0x02141df2d7095667ull, 224, kP_vs_02141df2, 4, kD_vs_02141df2, 31, kV_vs_02141df2, 5, kT_vs_02141df2, 0, 76, 72, 4, SPV_(GPU_ESCENA_VS_02141DF2_SPV), SPVB_(GPU_ESCENA_VS_02141DF2_SPV), 0x0}, // vs 02141df2d7095667
    {0x1ce3a015332382b6ull, 226, kP_vs_1ce3a015, 4, kD_vs_1ce3a015, 31, kV_vs_1ce3a015, 5, kT_vs_1ce3a015, 0, 76, 72, 4, SPV_(GPU_ESCENA_VS_1CE3A015_SPV), SPVB_(GPU_ESCENA_VS_1CE3A015_SPV), 0x0}, // vs 1ce3a015332382b6
    {0x3d54893fd90d18eeull, 236, kP_vs_3d54893f, 4, kD_vs_3d54893f, 34, kV_vs_3d54893f, 6, kT_vs_3d54893f, 0, 84, 80, 5, SPV_(GPU_ESCENA_VS_3D54893F_SPV), SPVB_(GPU_ESCENA_VS_3D54893F_SPV), 0x0}, // vs 3d54893fd90d18ee
    {0x6f21e0295b16db87ull, 230, kP_vs_6f21e029, 4, kD_vs_6f21e029, 34, kV_vs_6f21e029, 5, kT_vs_6f21e029, 0, 80, 76, 4, SPV_(GPU_ESCENA_VS_6F21E029_SPV), SPVB_(GPU_ESCENA_VS_6F21E029_SPV), 0x0}, // vs 6f21e0295b16db87
    {0x701c81c76d68a772ull, 260, kP_vs_701c81c7, 4, kD_vs_701c81c7, 34, kV_vs_701c81c7, 7, kT_vs_701c81c7, 0, 88, 84, 6, SPV_(GPU_ESCENA_VS_701C81C7_SPV), SPVB_(GPU_ESCENA_VS_701C81C7_SPV), 0x0}, // vs 701c81c76d68a772
    {0x9bac8ec6d8970cabull, 251, kP_vs_9bac8ec6, 4, kD_vs_9bac8ec6, 34, kV_vs_9bac8ec6, 6, kT_vs_9bac8ec6, 0, 84, 80, 5, SPV_(GPU_ESCENA_VS_9BAC8EC6_SPV), SPVB_(GPU_ESCENA_VS_9BAC8EC6_SPV), 0x0}, // vs 9bac8ec6d8970cab
    {0x9ded19b588540a3aull, 206, kP_vs_9ded19b5, 3, kD_vs_9ded19b5, 33, kV_vs_9ded19b5, 4, kT_vs_9ded19b5, 0, 64, 60, 3, SPV_(GPU_ESCENA_VS_9DED19B5_SPV), SPVB_(GPU_ESCENA_VS_9DED19B5_SPV), 0x0}, // vs 9ded19b588540a3a
    {0xbd5db1a6f2fda561ull, 229, kP_vs_bd5db1a6, 4, kD_vs_bd5db1a6, 34, kV_vs_bd5db1a6, 5, kT_vs_bd5db1a6, 0, 80, 76, 4, SPV_(GPU_ESCENA_VS_BD5DB1A6_SPV), SPVB_(GPU_ESCENA_VS_BD5DB1A6_SPV), 0x0}, // vs bd5db1a6f2fda561
    {0xf19b3abebdceb91full, 263, kP_vs_f19b3abe, 4, kD_vs_f19b3abe, 34, kV_vs_f19b3abe, 7, kT_vs_f19b3abe, 0, 88, 84, 6, SPV_(GPU_ESCENA_VS_F19B3ABE_SPV), SPVB_(GPU_ESCENA_VS_F19B3ABE_SPV), 0x0}, // vs f19b3abebdceb91f
};
inline constexpr uint32_t ProgsN = 29;
struct Par { uint64_t vs, ps; uint8_t vi, pi; };
inline constexpr Par kPares[] = {
    {0x02141df2d7095667ull, 0x3ab9aab6c6e453a8ull, 20, 2}, // b15b, 75827 draws en el log
    {0x02141df2d7095667ull, 0x7060f8c0688bc6cdull, 20, 7}, // b15b, 41721 draws en el log
    {0x6f21e0295b16db87ull, 0x693771979822e702ull, 23, 5}, // b35b, 31115 draws en el log
    {0x02141df2d7095667ull, 0x81e7fa2d8b2d5cc3ull, 20, 8}, // b15b, 29707 draws en el log
    {0x3d54893fd90d18eeull, 0x8a91c79862ab7cf9ull, 22, 9}, // b15b, 28525 draws en el log
    {0x02141df2d7095667ull, 0xbdbb42aa8adcf8b3ull, 20, 13}, // b35b, 27015 draws en el log
    {0xbd5db1a6f2fda561ull, 0x8c1465c85a4e7707ull, 27, 10}, // b15b, 23179 draws en el log
    {0x1ce3a015332382b6ull, 0xdd82a13689526371ull, 21, 17}, // b15b, 18624 draws en el log
    {0x02141df2d7095667ull, 0xe34eb189ce3af4c5ull, 20, 18}, // b15b, 15829 draws en el log
    {0x701c81c76d68a772ull, 0x8a91c79862ab7cf9ull, 24, 9}, // b15b, 15096 draws en el log
    {0x1ce3a015332382b6ull, 0xbefcd0c98a006ddaull, 21, 14}, // b35b, 12954 draws en el log
    {0x1ce3a015332382b6ull, 0x97ff5cd58c1114e1ull, 21, 11}, // b35b, 12733 draws en el log
    {0x02141df2d7095667ull, 0x2d6edca10f0add46ull, 20, 1}, // b15b, 6129 draws en el log
    {0x9ded19b588540a3aull, 0xd648c07528912fffull, 26, 16}, // b15b, 6083 draws en el log
    {0x02141df2d7095667ull, 0xa117a07b1ea0c651ull, 20, 12}, // b15b, 5930 draws en el log
    {0x701c81c76d68a772ull, 0x0fa76dcdd446b76dull, 24, 0}, // b15b, 5417 draws en el log
    {0xf19b3abebdceb91full, 0x5ce352f6230a9c09ull, 28, 3}, // b15b, 4463 draws en el log
    {0x9bac8ec6d8970cabull, 0x6e9b9bdf94525063ull, 25, 6}, // b35b, 3585 draws en el log
    {0x1ce3a015332382b6ull, 0xec30e150854ffa60ull, 21, 19}, // b15b, 2430 draws en el log
    {0x701c81c76d68a772ull, 0xd13d086f9764624cull, 24, 15}, // b15b, 2422 draws en el log
    {0x1ce3a015332382b6ull, 0x6149f4b7d4592cfeull, 21, 4}, // b15b, 2370 draws en el log
};
inline constexpr uint32_t ParesN = 21;
#undef SPV_
#undef SPVB_
} // namespace EscenaPuraT
