#pragma once
// GENERADO por tools/rn/escena/gen.py (NO EDITAR A MANO) desde el log 20261209-111926-104.out.log,20261209-113849-693.out.log,20261209-124112-177.out.log,20261209-130829-348.out.log,20261209-132025-404.out.log,20261209-202452-679.out.log,20261209-204827-290.out.log,20261209-220012-713.out.log,20261209-223126-014.out.log,20261210-012219-459.out.log,20261210-015554-218.out.log,20261210-020700-042.out.log,20261210-025755-668.out.log,20261210-044324-770.out.log,20261210-054430-611.out.log,20261210-062234-521.out.log,20261210-065741-709.out.log.
// Por programa: punteros (0 = la tabla de usuario del draw), datos al UBO, V# (fila / flujo), T#/S#. Ver rn-escena-pura.cpp.
#include <cstdint>
#if __has_include("gpu_blit_shaders/gpu_escena_vs_02141df2_spv.h")
#include "gpu_blit_shaders/gpu_escena_ps_022fef50_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_0c4ed83f_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_0c6fa3b2_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_0cb89492_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_0eb99f97_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_0fa76dcd_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_101cebb2_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_113d9c41_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_16aa67b3_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_184e45e3_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_18f4d811_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_1bd3f3bd_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_1c561113_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_1f3cea5f_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_24794912_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_2aeba283_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_2d6edca1_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_2ec6fb6b_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_30fdab2f_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_3225f6de_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_3262ecb0_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_33444803_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_339fb3e2_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_35aa8b86_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_3ab9aab6_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_3fa7a31c_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_43169f2c_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_479feb82_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_4961813e_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_4b763fb6_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_4ecdc9e3_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_537c5d76_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_5906ba45_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_5a3a134f_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_5ce352f6_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_5d8eb752_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_5e60be4e_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_5f783ab3_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_6149f4b7_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_624cb8b5_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_63c585b3_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_653a4617_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_66f1a46c_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_69377197_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_6d38616b_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_6e9b9bdf_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_7060f8c0_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_7750b0ac_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_7811cd55_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_78a2a08b_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_7f471ab7_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_7f78ca29_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_8027de87_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_81e7fa2d_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_8a91c798_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_8c1465c8_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_8c3b18ff_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_8cf9ce26_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_92b663c0_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_97ff5cd5_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_9b2a02de_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_9cb2f066_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_9cec6031_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_a0e0c660_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_a117a07b_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_a39726c3_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_a3ee9d64_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_a459a508_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_a7aa417b_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_a8484c5c_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_a8e4594e_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_aa6b374e_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_af25c582_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_af91c302_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_b0e40dae_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_b1ece361_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_b4dfa3ee_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_b5d856ab_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_b718631c_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_b7248bb9_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_bb485db6_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_bdbb42aa_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_be19ab57_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_befcd0c9_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_bfd63378_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_c039a48e_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_c345553b_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_c5d109b9_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_cabd8595_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_cbe32b14_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_d13d086f_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_d648c075_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_dd045076_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_dd82a136_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_e1eeb795_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_e26290c4_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_e34eb189_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_e6e4a358_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_e951a81a_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_e9aab451_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_ea80755d_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_eb05d697_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_ec30e150_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_ec65ab85_spv.h"
#include "gpu_blit_shaders/gpu_escena_ps_ffbad51e_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_02141df2_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_050c22b2_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_0bca5951_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_1ce3a015_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_247091cb_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_3bde4408_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_3c6eb063_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_3d54893f_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_4181a264_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_560fab28_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_6155fbf8_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_65017112_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_68789224_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_6c30c115_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_6f21e029_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_701c81c7_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_709d2795_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_71d8248c_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_7c09bd10_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_82dabad5_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_84308d97_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_9bac8ec6_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_9ded19b5_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_ab2ce2e6_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_ae96574d_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_bd5db1a6_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_be236674_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_c0f535f5_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_d9084c29_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_d92243f4_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_ec970f9d_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_ef0eaf0a_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_f19b3abe_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_f6ff8800_spv.h"
#include "gpu_blit_shaders/gpu_escena_vs_fab38ae6_spv.h"
#define ESCENA_PURA_SPV 1
#endif
namespace EscenaPuraT {
struct Ptr { uint8_t base; uint16_t off; };
struct Dato { uint8_t ptr; uint16_t off; uint16_t ubo; };
struct Vsh { uint8_t ptr; uint16_t off; uint8_t fila; uint8_t w0; uint16_t ubo; uint16_t bytes; uint8_t fmt; uint8_t flujo; };
struct Tsh { uint8_t tptr; uint16_t toff; uint8_t sptr; uint16_t soff; uint8_t dim; };
struct Prog { uint64_t fnv; uint32_t dw; const Ptr* p; uint8_t np; const Dato* d; uint8_t nd; const Vsh* v; uint8_t nv; const Tsh* t; uint8_t nt; uint16_t ubo_dw, ubo_s10; uint8_t flujos; const uint32_t* spv; uint32_t spv_bytes; uint8_t mrt; };
// PS 022fef50e55ad48b
inline constexpr Ptr kP_ps_022fef50[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_022fef50[] = {{2, 0xd8, 0}, {2, 0xdc, 1}, {2, 0x114, 2}, {2, 0x118, 3}, {2, 0x178, 4}, {2, 0x17c, 5}, {2, 0xc8, 6}, {2, 0x108, 7}, {2, 0x168, 8}, {2, 0x90, 9}, {2, 0x78, 10}, {2, 0x1dc, 11}, {2, 0x1f0, 12}, {2, 0x1f4, 13}, {2, 0x40, 14}, {2, 0x140, 15}, {3, 0x6b4, 16}, {3, 0x6b8, 17}, {2, 0x50, 18}, {2, 0x60, 19}, {2, 0x64, 20}, {2, 0x68, 21}, {2, 0x7c, 22}, {2, 0x80, 23}, {2, 0x84, 24}, {2, 0xa0, 25}, {2, 0xa4, 26}, {2, 0xcc, 27}, {2, 0xb0, 28}, {2, 0xb4, 29}, {2, 0xb8, 30}, {2, 0xf0, 31}, {2, 0xf4, 32}, {2, 0xf8, 33}, {3, 0x970, 34}, {3, 0x300, 35}, {2, 0x138, 36}, {2, 0x13c, 37}, {2, 0x130, 38}, {2, 0x16c, 39}, {2, 0x150, 40}, {2, 0x154, 41}, {2, 0x158, 42}, {3, 0x2d0, 43}, {3, 0x2d4, 44}, {2, 0x1c4, 45}, {3, 0x2d8, 46}, {2, 0x1b0, 47}, {2, 0x1b4, 48}, {2, 0x1b8, 49}, {2, 0x1a0, 50}, {2, 0x1a4, 51}, {2, 0x1a8, 52}, {2, 0x1d0, 53}, {2, 0x20, 54}, {3, 0x2a8, 55}, {3, 0x2ac, 56}, {2, 0x30, 57}, {2, 0x24, 58}};
inline constexpr Vsh kV_ps_022fef50[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_022fef50[] = {{2, 0x200, 1, 0xb0, 2}, {2, 0x2a0, 1, 0xb0, 2}, {2, 0x280, 1, 0xb0, 2}, {2, 0x220, 1, 0x170, 2}, {2, 0x240, 1, 0xb0, 2}, {2, 0x260, 1, 0x160, 2}, {2, 0x2c0, 1, 0xb0, 2}, {2, 0x2e0, 1, 0xb0, 2}, {2, 0x300, 1, 0x170, 2}};
// PS 0c4ed83f78366139
inline constexpr Ptr kP_ps_0c4ed83f[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_0c4ed83f[] = {{2, 0x40, 0}, {3, 0x2a8, 1}, {3, 0x2ac, 2}};
inline constexpr Vsh kV_ps_0c4ed83f[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_0c4ed83f[] = {{2, 0x80, 1, 0xb0, 2}, {2, 0x60, 1, 0xb0, 2}};
// PS 0c6fa3b2c1f412b4
inline constexpr Ptr kP_ps_0c6fa3b2[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_0c6fa3b2[] = {{1, 0x94, 0}, {1, 0x98, 1}, {1, 0x88, 2}, {1, 0x38, 3}, {1, 0x70, 4}, {1, 0x74, 5}, {1, 0x78, 6}, {1, 0xd8, 7}, {1, 0xdc, 8}, {1, 0xc8, 9}, {1, 0xcc, 10}, {1, 0xb0, 11}, {1, 0xb4, 12}, {1, 0xb8, 13}, {1, 0x13c, 14}, {1, 0x150, 15}, {1, 0x154, 16}, {3, 0x300, 17}, {1, 0x140, 18}, {1, 0x144, 19}, {1, 0x120, 20}, {1, 0x124, 21}, {1, 0x110, 22}, {1, 0x114, 23}, {1, 0x100, 24}, {1, 0x104, 25}, {1, 0x108, 26}, {1, 0x130, 27}, {3, 0x2d0, 28}, {3, 0x2d4, 29}, {3, 0x2d8, 30}, {1, 0x118, 31}, {3, 0x970, 32}, {3, 0x2a8, 33}, {3, 0x2ac, 34}, {1, 0x20, 35}, {1, 0x50, 36}, {1, 0x54, 37}, {1, 0x58, 38}, {1, 0x60, 39}};
inline constexpr Vsh kV_ps_0c6fa3b2[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_0c6fa3b2[] = {{1, 0x160, 2, 0xb0, 2}, {1, 0x1c0, 2, 0xb0, 2}, {1, 0x1a0, 2, 0xb0, 2}};
// PS 0cb89492df90bdb2
inline constexpr Ptr kP_ps_0cb89492[] = {{0, 0x8}, {0, 0x28}, {0, 0x18}};
inline constexpr Dato kD_ps_0cb89492[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {3, 0x38, 2}, {3, 0x3c, 3}, {3, 0x20, 4}, {3, 0x24, 5}, {1, 0x2d8, 6}, {3, 0x40, 7}, {2, 0x0, 8}, {2, 0x4, 9}, {3, 0x14, 10}, {3, 0x78, 11}, {3, 0x70, 12}, {3, 0x74, 13}, {3, 0x7c, 14}, {3, 0x80, 15}, {1, 0x2a8, 16}, {1, 0x2ac, 17}};
inline constexpr Vsh kV_ps_0cb89492[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_0cb89492[] = {{3, 0xe0, 2, 0x160, 2}, {3, 0x140, 2, 0x160, 2}, {3, 0xa0, 2, 0xb0, 2}, {3, 0xc0, 2, 0xb0, 2}, {3, 0x100, 2, 0xb0, 2}, {3, 0x120, 2, 0xb0, 2}, {3, 0x180, 2, 0xb0, 2}, {3, 0x1a0, 2, 0x160, 2}, {3, 0x160, 2, 0xb0, 2}};
// PS 0eb99f974a2da25a
inline constexpr Ptr kP_ps_0eb99f97[] = {{0, 0x8}, {0, 0x28}, {0, 0x18}};
inline constexpr Dato kD_ps_0eb99f97[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {3, 0x20, 2}, {3, 0x24, 3}, {1, 0x2d8, 4}, {3, 0x10, 5}, {3, 0x30, 6}, {3, 0x34, 7}, {3, 0x38, 8}, {3, 0x3c, 9}, {1, 0x2a8, 10}, {1, 0x2ac, 11}, {1, 0x300, 12}, {3, 0x28, 13}};
inline constexpr Vsh kV_ps_0eb99f97[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_0eb99f97[] = {{3, 0xe0, 2, 0x160, 2}, {3, 0xc0, 2, 0xb0, 2}, {3, 0x40, 2, 0xb0, 2}, {3, 0x60, 2, 0xb0, 2}, {3, 0x80, 2, 0xb0, 2}, {3, 0xa0, 2, 0xb0, 2}};
// PS 0fa76dcdd446b76d
inline constexpr Ptr kP_ps_0fa76dcd[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_0fa76dcd[] = {{2, 0x104, 0}, {2, 0x108, 1}, {2, 0xc8, 2}, {2, 0xcc, 3}, {2, 0xb8, 4}, {2, 0x168, 5}, {2, 0x16c, 6}, {2, 0x78, 7}, {2, 0xf8, 8}, {2, 0x158, 9}, {2, 0x38, 10}, {3, 0x6b4, 11}, {3, 0x6b8, 12}, {2, 0x1cc, 13}, {2, 0x1e0, 14}, {2, 0x1e4, 15}, {2, 0x68, 16}, {2, 0x130, 17}, {2, 0x50, 18}, {2, 0x54, 19}, {2, 0x58, 20}, {2, 0x6c, 21}, {2, 0x90, 22}, {2, 0x94, 23}, {2, 0xbc, 24}, {2, 0xa0, 25}, {2, 0xa4, 26}, {2, 0xa8, 27}, {2, 0xe0, 28}, {2, 0xe4, 29}, {2, 0xe8, 30}, {3, 0x300, 31}, {3, 0x970, 32}, {2, 0x128, 33}, {2, 0x12c, 34}, {2, 0x120, 35}, {2, 0x15c, 36}, {2, 0x140, 37}, {2, 0x144, 38}, {2, 0x148, 39}, {2, 0x1d0, 40}, {2, 0x1d4, 41}, {3, 0x2d8, 42}, {2, 0x1b0, 43}, {2, 0x1b4, 44}, {3, 0x2d0, 45}, {3, 0x2d4, 46}, {2, 0x1a0, 47}, {2, 0x1a4, 48}, {2, 0x1a8, 49}, {2, 0x190, 50}, {2, 0x194, 51}, {2, 0x198, 52}, {2, 0x1c0, 53}, {2, 0x20, 54}, {3, 0x2a8, 55}, {3, 0x2ac, 56}};
inline constexpr Vsh kV_ps_0fa76dcd[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_0fa76dcd[] = {{2, 0x210, 1, 0x170, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x250, 1, 0xb0, 2}, {2, 0x230, 1, 0xb0, 2}, {2, 0x270, 1, 0x160, 2}, {2, 0x290, 1, 0xb0, 2}, {2, 0x2b0, 1, 0xb0, 2}, {2, 0x2d0, 1, 0x170, 2}, {2, 0x2f0, 1, 0xb0, 2}};
// PS 101cebb271aafb5a
inline constexpr Ptr kP_ps_101cebb2[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_101cebb2[] = {{2, 0x124, 0}, {2, 0x128, 1}, {2, 0xe8, 2}, {2, 0xec, 3}, {2, 0x98, 4}, {2, 0xd8, 5}, {2, 0x1c0, 6}, {2, 0x1c4, 7}, {2, 0x3c, 8}, {2, 0x150, 9}, {2, 0x50, 10}, {2, 0x54, 11}, {2, 0x58, 12}, {2, 0x5c, 13}, {2, 0x64, 14}, {3, 0x6b4, 15}, {3, 0x6b8, 16}, {2, 0x118, 17}, {2, 0x88, 18}, {2, 0x1ac, 19}, {2, 0x70, 20}, {2, 0x74, 21}, {2, 0x78, 22}, {2, 0x8c, 23}, {2, 0xb0, 24}, {2, 0xb4, 25}, {2, 0xdc, 26}, {2, 0xc0, 27}, {2, 0xc4, 28}, {2, 0xc8, 29}, {2, 0x100, 30}, {2, 0x104, 31}, {2, 0x108, 32}, {3, 0x300, 33}, {3, 0x970, 34}, {2, 0x148, 35}, {2, 0x14c, 36}, {2, 0x140, 37}, {2, 0x1b0, 38}, {2, 0x1b4, 39}, {3, 0x2d8, 40}, {2, 0x190, 41}, {2, 0x194, 42}, {3, 0x2d0, 43}, {3, 0x2d4, 44}, {2, 0x180, 45}, {2, 0x184, 46}, {2, 0x188, 47}, {2, 0x170, 48}, {2, 0x174, 49}, {2, 0x178, 50}, {2, 0x1a0, 51}, {2, 0x20, 52}, {3, 0x2a8, 53}, {3, 0x2ac, 54}, {2, 0x68, 55}, {2, 0x60, 56}, {2, 0x2c, 57}};
inline constexpr Vsh kV_ps_101cebb2[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_101cebb2[] = {{2, 0x1d0, 1, 0xb0, 2}, {2, 0x230, 1, 0xb0, 2}, {2, 0x250, 1, 0xb0, 2}, {2, 0x1f0, 1, 0x170, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x270, 1, 0x160, 2}, {2, 0x290, 1, 0xb0, 2}, {2, 0x2b0, 1, 0xb0, 2}, {2, 0x2d0, 1, 0x170, 2}, {2, 0x2f0, 1, 0xb0, 2}};
// PS 113d9c41f5c91230
inline constexpr Ptr kP_ps_113d9c41[] = {{0, 0x8}, {0, 0x28}, {0, 0x18}};
inline constexpr Dato kD_ps_113d9c41[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {1, 0x2d8, 2}, {3, 0x38, 3}, {3, 0x3c, 4}, {3, 0x40, 5}, {3, 0x44, 6}, {3, 0x50, 7}, {3, 0x48, 8}, {3, 0x4c, 9}, {3, 0x10, 10}, {3, 0x78, 11}, {3, 0x20, 12}, {3, 0x24, 13}, {3, 0x28, 14}, {3, 0x7c, 15}, {1, 0x2a8, 16}, {1, 0x2ac, 17}};
inline constexpr Vsh kV_ps_113d9c41[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_113d9c41[] = {{3, 0xa0, 2, 0xb0, 2}, {3, 0x140, 2, 0x160, 2}, {3, 0xe0, 2, 0xb0, 2}, {3, 0x100, 2, 0x160, 2}, {3, 0xc0, 2, 0xb0, 2}, {3, 0x120, 2, 0xb0, 2}, {3, 0x160, 2, 0xb0, 2}};
// PS 16aa67b3f6be2168
inline constexpr Ptr kP_ps_16aa67b3[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_16aa67b3[] = {{1, 0xd8, 0}, {1, 0xdc, 1}, {1, 0xe0, 2}, {1, 0x30, 3}, {1, 0x34, 4}, {1, 0x20, 5}, {1, 0x24, 6}, {1, 0x28, 7}, {1, 0x2c, 8}, {1, 0xc8, 9}, {1, 0xcc, 10}, {1, 0xd0, 11}, {1, 0xd4, 12}, {1, 0x60, 13}, {1, 0x90, 14}, {2, 0x0, 15}, {2, 0x4, 16}, {1, 0x58, 17}, {1, 0x5c, 18}, {1, 0x88, 19}, {1, 0x8c, 20}, {1, 0x14, 21}, {3, 0x2d0, 22}, {3, 0x2d4, 23}, {3, 0x2d8, 24}, {1, 0x40, 25}, {1, 0x44, 26}, {1, 0x48, 27}, {1, 0xb0, 28}, {1, 0xb4, 29}, {1, 0xb8, 30}, {3, 0x2a8, 31}, {3, 0x2ac, 32}};
inline constexpr Vsh kV_ps_16aa67b3[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_16aa67b3[] = {{1, 0x140, 2, 0x160, 2}, {1, 0x1a0, 2, 0x160, 2}, {1, 0x200, 2, 0x160, 2}, {1, 0x260, 2, 0x160, 2}, {1, 0x100, 2, 0xb0, 2}, {1, 0x120, 2, 0xb0, 2}, {1, 0x160, 2, 0xb0, 2}, {1, 0x180, 2, 0xb0, 2}, {1, 0x1c0, 2, 0xb0, 2}, {1, 0x1e0, 2, 0xb0, 2}, {1, 0x240, 2, 0xb0, 2}, {1, 0x220, 2, 0xb0, 2}};
// PS 184e45e3e92e6ac7
inline constexpr Ptr kP_ps_184e45e3[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_184e45e3[] = {{2, 0x78, 0}, {2, 0x7c, 1}, {2, 0x68, 2}, {2, 0x6c, 3}, {2, 0x70, 4}, {2, 0x74, 5}, {2, 0x80, 6}, {2, 0xb8, 7}, {2, 0xbc, 8}, {2, 0xa8, 9}, {2, 0xac, 10}, {2, 0xb0, 11}, {2, 0xb4, 12}, {2, 0xc0, 13}, {2, 0x38, 14}, {2, 0x3c, 15}, {2, 0x20, 16}, {2, 0x24, 17}, {2, 0xf0, 18}, {2, 0x10c, 19}, {2, 0x40, 20}, {2, 0xfc, 21}, {2, 0x100, 22}, {3, 0x2d8, 23}, {3, 0x660, 24}, {3, 0x664, 25}, {3, 0x668, 26}, {3, 0x66c, 27}, {3, 0x2d0, 28}, {3, 0x2d4, 29}, {3, 0x640, 30}, {3, 0x644, 31}, {3, 0x648, 32}, {3, 0x64c, 33}, {2, 0xf4, 34}, {2, 0xf8, 35}, {2, 0xe0, 36}, {2, 0xe4, 37}, {2, 0xe8, 38}, {2, 0x108, 39}, {2, 0x110, 40}, {3, 0x2a8, 41}, {3, 0x2ac, 42}};
inline constexpr Vsh kV_ps_184e45e3[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_184e45e3[] = {{2, 0x160, 1, 0x160, 2}, {2, 0x1c0, 1, 0x160, 2}, {2, 0x220, 1, 0x160, 2}, {2, 0x280, 1, 0x160, 2}, {2, 0x120, 1, 0xb0, 2}, {2, 0x140, 1, 0xb0, 2}, {2, 0x180, 1, 0xb0, 2}, {2, 0x1a0, 1, 0xb0, 2}, {2, 0x1e0, 1, 0xb0, 2}, {2, 0x200, 1, 0xb0, 2}, {2, 0x240, 1, 0xb0, 2}, {2, 0x260, 1, 0xb0, 2}, {3, 0xb60, 1, 0xc0, 2}};
// PS 18f4d81108c7d018
inline constexpr Ptr kP_ps_18f4d811[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_18f4d811[] = {{1, 0x3c, 0}, {1, 0x80, 1}, {1, 0x70, 2}, {1, 0x74, 3}, {1, 0x78, 4}, {1, 0x20, 5}, {1, 0x24, 6}, {1, 0x50, 7}, {1, 0x54, 8}, {1, 0x58, 9}, {1, 0x60, 10}, {1, 0x64, 11}, {1, 0x68, 12}, {3, 0x2a8, 13}, {3, 0x2ac, 14}, {3, 0x970, 15}};
inline constexpr Vsh kV_ps_18f4d811[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_18f4d811[] = {{1, 0xb0, 2, 0xb0, 2}, {1, 0x90, 2, 0xb0, 2}, {1, 0xd0, 2, 0x160, 2}};
// PS 1bd3f3bddd8f484e
inline constexpr Ptr kP_ps_1bd3f3bd[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_1bd3f3bd[] = {{1, 0x1d8, 0}, {1, 0x1e4, 1}, {1, 0x1e8, 2}, {1, 0x3c, 3}, {1, 0x1c0, 4}, {1, 0x1c4, 5}, {1, 0x1c8, 6}, {1, 0x98, 7}, {1, 0x9c, 8}, {1, 0xa0, 9}, {1, 0xa4, 10}, {1, 0xac, 11}, {1, 0xb0, 12}, {1, 0x108, 13}, {1, 0x10c, 14}, {1, 0x110, 15}, {1, 0x114, 16}, {1, 0x11c, 17}, {1, 0x120, 18}, {1, 0x178, 19}, {1, 0x17c, 20}, {1, 0x180, 21}, {1, 0x184, 22}, {1, 0x18c, 23}, {1, 0x190, 24}, {1, 0xc8, 25}, {1, 0x1a8, 26}, {1, 0x138, 27}, {3, 0x970, 28}, {1, 0x24c, 29}, {1, 0x260, 30}, {1, 0x264, 31}, {3, 0x2d8, 32}, {1, 0x250, 33}, {1, 0x254, 34}, {1, 0x220, 35}, {1, 0x224, 36}, {1, 0x210, 37}, {1, 0x214, 38}, {1, 0x218, 39}, {3, 0x2d0, 40}, {3, 0x2d4, 41}, {1, 0x240, 42}, {3, 0x300, 43}, {1, 0x230, 44}, {1, 0x234, 45}, {1, 0x228, 46}, {1, 0x20, 47}, {1, 0x24, 48}, {1, 0x78, 49}, {1, 0x50, 50}, {1, 0x54, 51}, {1, 0x58, 52}, {1, 0xe8, 53}, {1, 0x158, 54}, {1, 0x60, 55}, {3, 0x2a8, 56}, {3, 0x2ac, 57}};
inline constexpr Vsh kV_ps_1bd3f3bd[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_1bd3f3bd[] = {{1, 0x330, 2, 0xb0, 2}, {1, 0x370, 2, 0xb0, 2}, {1, 0x3b0, 2, 0xb0, 2}, {1, 0x2d0, 2, 0xb0, 2}, {1, 0x270, 2, 0xb0, 2}, {1, 0x3f0, 2, 0xb0, 2}, {1, 0x2f0, 2, 0x160, 2}, {1, 0x350, 2, 0x160, 2}, {1, 0x310, 2, 0xb0, 2}, {1, 0x390, 2, 0x160, 2}, {1, 0x290, 2, 0xb0, 2}, {1, 0x3d0, 2, 0x160, 2}, {1, 0x2b0, 2, 0xb0, 2}};
// PS 1c56111301df75c3
inline constexpr Ptr kP_ps_1c561113[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}, {0, 0x10}};
inline constexpr Dato kD_ps_1c561113[] = {{3, 0x2d8, 0}, {3, 0x2d0, 1}, {3, 0x2d4, 2}, {2, 0x58, 3}, {2, 0x68, 4}, {2, 0x30, 5}, {2, 0x34, 6}, {2, 0x38, 7}, {2, 0x40, 8}, {2, 0x44, 9}, {2, 0x48, 10}, {2, 0x80, 11}, {2, 0x84, 12}, {2, 0x90, 13}, {2, 0xa4, 14}, {2, 0x88, 15}, {2, 0x8c, 16}, {2, 0x94, 17}, {2, 0x98, 18}, {2, 0xdc, 19}, {2, 0xb0, 20}, {2, 0xb4, 21}, {2, 0xb8, 22}, {2, 0xc0, 23}, {2, 0xc4, 24}, {2, 0xc8, 25}, {2, 0x12c, 26}, {2, 0x100, 27}, {2, 0x104, 28}, {2, 0x108, 29}, {2, 0x110, 30}, {2, 0x114, 31}, {2, 0x118, 32}, {2, 0x20, 33}, {2, 0x158, 34}, {3, 0x2a8, 35}, {3, 0x2ac, 36}};
inline constexpr Vsh kV_ps_1c561113[] = {{4, 0x10, 0, 0, 40, 124, 0, 0}};
inline constexpr Tsh kT_ps_1c561113[] = {{2, 0x190, 1, 0xb0, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x170, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}, {2, 0x1f0, 1, 0x160, 2}};
// PS 1f3cea5fa3e08920
inline constexpr Ptr kP_ps_1f3cea5f[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}, {0, 0x10}};
inline constexpr Dato kD_ps_1f3cea5f[] = {{2, 0x58, 0}, {2, 0x68, 1}, {3, 0x2d0, 2}, {3, 0x2d4, 3}, {3, 0x2d8, 4}, {2, 0x30, 5}, {2, 0x34, 6}, {2, 0x38, 7}, {2, 0x40, 8}, {2, 0x44, 9}, {2, 0x48, 10}, {2, 0xbc, 11}, {2, 0x90, 12}, {2, 0x94, 13}, {2, 0x98, 14}, {2, 0xa0, 15}, {2, 0xa4, 16}, {2, 0xa8, 17}, {2, 0x10c, 18}, {2, 0xe0, 19}, {2, 0xe4, 20}, {2, 0xe8, 21}, {2, 0xf0, 22}, {2, 0xf4, 23}, {2, 0xf8, 24}, {2, 0x80, 25}, {2, 0x84, 26}, {2, 0x88, 27}, {2, 0x8c, 28}, {2, 0x138, 29}, {3, 0x2a8, 30}, {3, 0x2ac, 31}};
inline constexpr Vsh kV_ps_1f3cea5f[] = {{4, 0x10, 0, 0, 32, 124, 0, 0}};
inline constexpr Tsh kT_ps_1f3cea5f[] = {{2, 0x170, 1, 0xb0, 2}, {2, 0x150, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x1d0, 1, 0x160, 2}, {2, 0x210, 1, 0x160, 2}};
// PS 24794912975b02e5
inline constexpr Ptr kP_ps_24794912[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_24794912[] = {{2, 0x188, 0}, {2, 0x18c, 1}, {2, 0x164, 2}, {2, 0x1c4, 3}, {2, 0x1c8, 4}, {2, 0x248, 5}, {2, 0x24c, 6}, {2, 0x50, 7}, {2, 0x54, 8}, {2, 0x58, 9}, {2, 0x40, 10}, {2, 0x2c0, 11}, {2, 0x2c4, 12}, {2, 0x70, 13}, {2, 0x74, 14}, {2, 0x78, 15}, {2, 0x7c, 16}, {2, 0x80, 17}, {2, 0x84, 18}, {2, 0x88, 19}, {2, 0x8c, 20}, {2, 0x9c, 21}, {2, 0x1f0, 22}, {3, 0x6b4, 23}, {3, 0x6b8, 24}, {2, 0x1b8, 25}, {2, 0xd4, 26}, {2, 0x224, 27}, {2, 0x94, 28}, {2, 0x98, 29}, {2, 0xf8, 30}, {2, 0x2ac, 31}, {2, 0x60, 32}, {2, 0xb0, 33}, {2, 0xb4, 34}, {2, 0xb8, 35}, {2, 0xc0, 36}, {2, 0xcc, 37}, {2, 0xd0, 38}, {2, 0xd8, 39}, {2, 0xdc, 40}, {2, 0xe0, 41}, {2, 0xe4, 42}, {2, 0xe8, 43}, {2, 0xec, 44}, {2, 0x68, 45}, {2, 0x6c, 46}, {2, 0x130, 47}, {2, 0x134, 48}, {2, 0x110, 49}, {2, 0x114, 50}, {2, 0x118, 51}, {2, 0x11c, 52}, {2, 0x120, 53}, {2, 0x124, 54}, {2, 0x128, 55}, {2, 0x12c, 56}, {2, 0x138, 57}, {2, 0x168, 58}, {2, 0x16c, 59}, {2, 0x170, 60}, {2, 0x174, 61}, {2, 0x15c, 62}, {2, 0x160, 63}, {2, 0x178, 64}, {2, 0x17c, 65}, {2, 0x150, 66}, {2, 0x140, 67}, {2, 0x144, 68}, {2, 0x148, 69}, {2, 0x1a0, 70}, {2, 0x1a4, 71}, {2, 0x1a8, 72}, {3, 0x300, 73}, {3, 0x970, 74}, {2, 0x1e8, 75}, {2, 0x1ec, 76}, {2, 0x1e0, 77}, {2, 0x228, 78}, {2, 0x22c, 79}, {2, 0x230, 80}, {2, 0x234, 81}, {2, 0x21c, 82}, {2, 0x220, 83}, {2, 0x238, 84}, {2, 0x23c, 85}, {2, 0x210, 86}, {2, 0x200, 87}, {2, 0x204, 88}, {2, 0x208, 89}, {2, 0x2b0, 90}, {2, 0x2b4, 91}, {3, 0x2d8, 92}, {2, 0x290, 93}, {2, 0x294, 94}, {3, 0x2d0, 95}, {3, 0x2d4, 96}, {2, 0x280, 97}, {2, 0x284, 98}, {2, 0x288, 99}, {2, 0x270, 100}, {2, 0x274, 101}, {2, 0x278, 102}, {2, 0x2a0, 103}, {3, 0x2a8, 104}, {3, 0x2ac, 105}, {2, 0x20, 106}, {2, 0x64, 107}, {2, 0x24, 108}, {2, 0x28, 109}};
inline constexpr Vsh kV_ps_24794912[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_24794912[] = {{2, 0x390, 1, 0x170, 2}, {2, 0x370, 1, 0xb0, 2}, {2, 0x330, 1, 0x160, 2}, {2, 0x350, 1, 0xb0, 2}, {2, 0x2f0, 1, 0x170, 2}, {2, 0x2d0, 1, 0xb0, 2}, {2, 0x3b0, 1, 0xb0, 2}, {2, 0x3d0, 1, 0xb0, 2}, {2, 0x3f0, 1, 0x170, 2}, {2, 0x410, 1, 0xb0, 2}};
// PS 2aeba283bac38704
inline constexpr Ptr kP_ps_2aeba283[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_2aeba283[] = {{2, 0x74, 0}, {2, 0x78, 1}, {2, 0x68, 2}, {2, 0x38, 3}, {2, 0x50, 4}, {2, 0x54, 5}, {2, 0x58, 6}, {2, 0xdc, 7}, {2, 0xf0, 8}, {2, 0xf4, 9}, {3, 0x2d8, 10}, {2, 0xe0, 11}, {2, 0xe4, 12}, {2, 0xb0, 13}, {2, 0xb4, 14}, {2, 0xa0, 15}, {2, 0xa4, 16}, {2, 0xa8, 17}, {2, 0xd0, 18}, {3, 0x2d0, 19}, {3, 0x2d4, 20}, {3, 0x300, 21}, {2, 0xc0, 22}, {2, 0xc4, 23}, {2, 0xb8, 24}, {3, 0x970, 25}, {2, 0x20, 26}, {3, 0x2a8, 27}, {3, 0x2ac, 28}};
inline constexpr Vsh kV_ps_2aeba283[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_2aeba283[] = {{2, 0x100, 1, 0xb0, 2}, {2, 0x140, 1, 0xb0, 2}, {2, 0x180, 1, 0xb0, 2}, {2, 0x120, 1, 0xb0, 2}, {2, 0x160, 1, 0x160, 2}};
// PS 2d6edca10f0add46
inline constexpr Ptr kP_ps_2d6edca1[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_2d6edca1[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_2d6edca1[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_2d6edca1[] = {{2, 0x30, 1, 0xb0, 2}, {2, 0x50, 1, 0x160, 2}, {2, 0x10, 1, 0xb0, 2}};
// PS 2ec6fb6b79e0fd33
inline constexpr Ptr kP_ps_2ec6fb6b[] = {{0, 0x8}, {0, 0x18}, {0, 0x10}, {0, 0x28}};
inline constexpr Dato kD_ps_2ec6fb6b[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {2, 0x40, 2}, {2, 0x44, 3}, {2, 0x30, 4}, {2, 0x34, 5}, {2, 0x38, 6}, {2, 0x3c, 7}, {1, 0x2d8, 8}, {4, 0x0, 9}, {4, 0x4, 10}, {2, 0x14, 11}, {2, 0x20, 12}, {2, 0x24, 13}, {2, 0x28, 14}, {1, 0x2a8, 15}, {1, 0x2ac, 16}};
inline constexpr Vsh kV_ps_2ec6fb6b[] = {{3, 0x10, 0, 0, 20, 48, 0, 0}};
inline constexpr Tsh kT_ps_2ec6fb6b[] = {{2, 0x90, 4, 0x160, 2}, {2, 0x70, 4, 0xb0, 2}, {2, 0x50, 4, 0xb0, 2}};
// PS 30fdab2ffc3f5920
inline constexpr Ptr kP_ps_30fdab2f[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_30fdab2f[] = {{2, 0x20, 0}, {2, 0x10, 1}, {2, 0x14, 2}, {2, 0x18, 3}, {3, 0x2a8, 4}, {3, 0x2ac, 5}};
inline constexpr Vsh kV_ps_30fdab2f[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_30fdab2f[] = {{2, 0x50, 1, 0xb0, 2}, {2, 0x30, 1, 0xb0, 2}, {2, 0x70, 1, 0x160, 2}};
// PS 3225f6de71cc1991
inline constexpr Ptr kP_ps_3225f6de[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_3225f6de[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_3225f6de[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_3225f6de[] = {{2, 0x40, 1, 0xb0, 2}, {2, 0x60, 1, 0x160, 2}, {2, 0x20, 1, 0xb0, 2}};
// PS 3262ecb0b5cecbf6
inline constexpr Ptr kP_ps_3262ecb0[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_3262ecb0[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}, {2, 0x20, 2}, {2, 0x50, 3}};
inline constexpr Vsh kV_ps_3262ecb0[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_3262ecb0[] = {{2, 0xc0, 1, 0xb0, 2}, {2, 0x80, 1, 0xb0, 2}, {2, 0xa0, 1, 0xb0, 2}, {2, 0xe0, 1, 0x160, 2}};
// PS 334448030809eedf
inline constexpr Ptr kP_ps_33444803[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_33444803[] = {{2, 0xf4, 0}, {2, 0xf8, 1}, {2, 0xe8, 2}, {2, 0x1d0, 3}, {2, 0x1d4, 4}, {2, 0xb8, 5}, {2, 0xbc, 6}, {2, 0x158, 7}, {2, 0x15c, 8}, {2, 0x78, 9}, {2, 0x68, 10}, {2, 0x38, 11}, {2, 0x120, 12}, {3, 0x6b4, 13}, {2, 0x1bc, 14}, {2, 0xa8, 15}, {2, 0x148, 16}, {2, 0x50, 17}, {2, 0x54, 18}, {2, 0x58, 19}, {2, 0x6c, 20}, {2, 0xac, 21}, {2, 0x90, 22}, {2, 0x94, 23}, {2, 0x98, 24}, {2, 0xd0, 25}, {2, 0xd4, 26}, {2, 0xd8, 27}, {3, 0x300, 28}, {3, 0x970, 29}, {2, 0x118, 30}, {2, 0x11c, 31}, {2, 0x110, 32}, {2, 0x14c, 33}, {2, 0x130, 34}, {2, 0x134, 35}, {2, 0x138, 36}, {2, 0x1c0, 37}, {2, 0x1c4, 38}, {3, 0x2d8, 39}, {2, 0x1a0, 40}, {2, 0x1a4, 41}, {2, 0x190, 42}, {2, 0x194, 43}, {2, 0x180, 44}, {2, 0x184, 45}, {2, 0x188, 46}, {2, 0x1b0, 47}, {3, 0x2d0, 48}, {3, 0x2d4, 49}, {2, 0x198, 50}, {2, 0x20, 51}, {3, 0x2a8, 52}, {3, 0x2ac, 53}};
inline constexpr Vsh kV_ps_33444803[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_33444803[] = {{2, 0x220, 1, 0xb0, 2}, {2, 0x200, 1, 0xb0, 2}, {2, 0x1e0, 1, 0xb0, 2}, {2, 0x240, 1, 0x160, 2}, {2, 0x260, 1, 0xb0, 2}, {2, 0x280, 1, 0xb0, 2}, {2, 0x2a0, 1, 0x170, 2}, {2, 0x2c0, 1, 0xb0, 2}};
// PS 339fb3e23b7f47c9
inline constexpr Ptr kP_ps_339fb3e2[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_339fb3e2[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_339fb3e2[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_339fb3e2[] = {{2, 0x30, 1, 0xb0, 2}, {2, 0x10, 1, 0xb0, 2}};
// PS 35aa8b863dbcae32
inline constexpr Ptr kP_ps_35aa8b86[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_35aa8b86[] = {{1, 0x1d8, 0}, {1, 0x1e4, 1}, {1, 0x1e8, 2}, {1, 0x3c, 3}, {1, 0x1c0, 4}, {1, 0x1c4, 5}, {1, 0x1c8, 6}, {1, 0x98, 7}, {1, 0x9c, 8}, {1, 0xa0, 9}, {1, 0xa4, 10}, {1, 0xac, 11}, {1, 0xb0, 12}, {1, 0x108, 13}, {1, 0x10c, 14}, {1, 0x110, 15}, {1, 0x114, 16}, {1, 0x11c, 17}, {1, 0x120, 18}, {1, 0xc8, 19}, {1, 0x178, 20}, {1, 0x17c, 21}, {1, 0x180, 22}, {1, 0x184, 23}, {1, 0x18c, 24}, {1, 0x190, 25}, {1, 0x138, 26}, {1, 0x1a8, 27}, {1, 0x78, 28}, {3, 0x2a8, 29}, {3, 0x2ac, 30}, {1, 0x50, 31}, {1, 0x54, 32}, {1, 0x58, 33}, {1, 0xe8, 34}, {1, 0x158, 35}, {3, 0x970, 36}, {1, 0x60, 37}, {1, 0x20, 38}, {1, 0x24, 39}};
inline constexpr Vsh kV_ps_35aa8b86[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_35aa8b86[] = {{1, 0x260, 2, 0xb0, 2}, {1, 0x2c0, 2, 0xb0, 2}, {1, 0x200, 2, 0xb0, 2}, {1, 0x300, 2, 0xb0, 2}, {1, 0x340, 2, 0xb0, 2}, {1, 0x2e0, 2, 0x160, 2}, {1, 0x360, 2, 0x160, 2}, {1, 0x320, 2, 0x160, 2}, {1, 0x280, 2, 0x160, 2}, {1, 0x220, 2, 0xb0, 2}, {1, 0x240, 2, 0xb0, 2}, {1, 0x2a0, 2, 0xb0, 2}};
// PS 3ab9aab6c6e453a8
inline constexpr Ptr kP_ps_3ab9aab6[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_3ab9aab6[] = {{2, 0x40, 0}, {4, 0x300, 1}, {2, 0x38, 2}, {2, 0x44, 3}, {2, 0x48, 4}, {2, 0x4c, 5}, {2, 0x50, 6}, {2, 0x54, 7}, {2, 0xa8, 8}, {2, 0x70, 9}, {2, 0x74, 10}, {2, 0x78, 11}, {2, 0x80, 12}, {2, 0x84, 13}, {2, 0x88, 14}, {2, 0x8c, 15}, {2, 0xac, 16}, {2, 0xb0, 17}, {2, 0x98, 18}, {2, 0x9c, 19}, {2, 0xa0, 20}, {2, 0xa4, 21}, {4, 0x970, 22}, {2, 0xd8, 23}, {4, 0x2a8, 24}, {4, 0x2ac, 25}};
inline constexpr Vsh kV_ps_3ab9aab6[] = {{3, 0x10, 1, 1, 26, 128, 0, 255}};
inline constexpr Tsh kT_ps_3ab9aab6[] = {{2, 0xf0, 1, 0xb0, 2}, {2, 0x150, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}, {2, 0x170, 1, 0xb0, 2}, {2, 0x190, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x230, 1, 0x160, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x210, 1, 0x140, 2}, {2, 0x130, 1, 0xb0, 2}, {2, 0x110, 1, 0xb0, 2}};
// PS 3fa7a31c4ecd9f62
inline constexpr Ptr kP_ps_3fa7a31c[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_3fa7a31c[] = {{1, 0x38, 0}, {1, 0x130, 1}, {1, 0x1e0, 2}, {1, 0x1e4, 3}, {1, 0x104, 4}, {1, 0x108, 5}, {1, 0x168, 6}, {1, 0x16c, 7}, {1, 0xc8, 8}, {1, 0xcc, 9}, {3, 0x6b4, 10}, {3, 0x6b8, 11}, {1, 0x1cc, 12}, {1, 0x78, 13}, {1, 0x68, 14}, {1, 0xb8, 15}, {1, 0x158, 16}, {1, 0xf8, 17}, {1, 0x50, 18}, {1, 0x54, 19}, {1, 0x58, 20}, {1, 0x6c, 21}, {1, 0x90, 22}, {1, 0x94, 23}, {1, 0xbc, 24}, {1, 0xa0, 25}, {1, 0xa4, 26}, {1, 0xa8, 27}, {1, 0xe0, 28}, {1, 0xe4, 29}, {1, 0xe8, 30}, {3, 0x300, 31}, {3, 0x970, 32}, {1, 0x128, 33}, {1, 0x12c, 34}, {1, 0x120, 35}, {1, 0x15c, 36}, {1, 0x140, 37}, {1, 0x144, 38}, {1, 0x148, 39}, {1, 0x1d0, 40}, {1, 0x1d4, 41}, {3, 0x2d8, 42}, {1, 0x1b0, 43}, {1, 0x1b4, 44}, {3, 0x2d0, 45}, {3, 0x2d4, 46}, {1, 0x1a0, 47}, {1, 0x1a4, 48}, {1, 0x1a8, 49}, {1, 0x190, 50}, {1, 0x194, 51}, {1, 0x198, 52}, {1, 0x1c0, 53}, {1, 0x20, 54}, {3, 0x2a8, 55}, {3, 0x2ac, 56}};
inline constexpr Vsh kV_ps_3fa7a31c[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_3fa7a31c[] = {{1, 0x210, 2, 0x170, 2}, {1, 0x1f0, 2, 0xb0, 2}, {1, 0x250, 2, 0xb0, 2}, {1, 0x230, 2, 0xb0, 2}, {1, 0x270, 2, 0x160, 2}, {1, 0x290, 2, 0xb0, 2}, {1, 0x2b0, 2, 0xb0, 2}, {1, 0x2d0, 2, 0x170, 2}, {1, 0x2f0, 2, 0xb0, 2}};
// PS 43169f2c2550ccd7
inline constexpr Ptr kP_ps_43169f2c[] = {{0, 0x10}, {0, 0x8}, {0, 0x18}, {0, 0x28}};
inline constexpr Dato kD_ps_43169f2c[] = {{2, 0x2d0, 0}, {2, 0x2d4, 1}, {3, 0x30, 2}, {3, 0x34, 3}, {3, 0x38, 4}, {3, 0x3c, 5}, {3, 0x40, 6}, {3, 0x44, 7}, {2, 0x2d8, 8}, {4, 0x0, 9}, {4, 0x4, 10}, {3, 0x14, 11}, {3, 0x20, 12}, {3, 0x24, 13}, {3, 0x28, 14}, {2, 0x2a8, 15}, {2, 0x2ac, 16}};
inline constexpr Vsh kV_ps_43169f2c[] = {{1, 0x10, 0, 0, 20, 36, 0, 0}};
inline constexpr Tsh kT_ps_43169f2c[] = {{3, 0x90, 4, 0x160, 2}, {3, 0x70, 4, 0xb0, 2}, {3, 0x50, 4, 0xb0, 2}};
// PS 479feb8210f1c377
inline constexpr Ptr kP_ps_479feb82[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_479feb82[] = {{1, 0x88, 0}, {1, 0x94, 1}, {1, 0x98, 2}, {1, 0x3c, 3}, {1, 0x70, 4}, {1, 0x74, 5}, {1, 0x78, 6}, {1, 0xfc, 7}, {3, 0x970, 8}, {1, 0x110, 9}, {1, 0x114, 10}, {3, 0x2d8, 11}, {1, 0x100, 12}, {1, 0x104, 13}, {1, 0xd0, 14}, {1, 0xd4, 15}, {1, 0xc0, 16}, {1, 0xc4, 17}, {1, 0xc8, 18}, {1, 0xf0, 19}, {3, 0x2d0, 20}, {3, 0x2d4, 21}, {3, 0x300, 22}, {1, 0xe0, 23}, {1, 0xe4, 24}, {1, 0xd8, 25}, {3, 0x2a8, 26}, {3, 0x2ac, 27}, {1, 0x60, 28}, {1, 0x50, 29}, {1, 0x54, 30}, {1, 0x58, 31}, {1, 0x20, 32}, {1, 0x24, 33}};
inline constexpr Vsh kV_ps_479feb82[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_479feb82[] = {{1, 0x160, 2, 0xb0, 2}, {1, 0x1a0, 2, 0xb0, 2}, {1, 0x120, 2, 0xb0, 2}, {1, 0x140, 2, 0xb0, 2}, {1, 0x180, 2, 0x160, 2}};
// PS 4961813ef7eac284
inline constexpr Ptr kP_ps_4961813e[] = {{0, 0x18}, {0, 0x8}, {0, 0x28}};
inline constexpr Dato kD_ps_4961813e[] = {{1, 0x108, 0}, {2, 0x2d0, 1}, {2, 0x2d4, 2}, {1, 0x178, 3}, {1, 0x17c, 4}, {1, 0xd8, 5}, {1, 0xdc, 6}, {1, 0x114, 7}, {1, 0x118, 8}, {1, 0x38, 9}, {1, 0x50, 10}, {1, 0x54, 11}, {2, 0x970, 12}, {2, 0x6b4, 13}, {2, 0x6b8, 14}, {1, 0x140, 15}, {1, 0x168, 16}, {2, 0x2d8, 17}, {1, 0x1dc, 18}, {1, 0x1f0, 19}, {1, 0x1f4, 20}, {1, 0xc8, 21}, {1, 0x88, 22}, {1, 0x78, 23}, {1, 0x58, 24}, {1, 0x60, 25}, {1, 0x64, 26}, {1, 0x68, 27}, {1, 0x7c, 28}, {1, 0xa0, 29}, {1, 0xa4, 30}, {1, 0xcc, 31}, {1, 0xb0, 32}, {1, 0xb4, 33}, {1, 0xb8, 34}, {1, 0xf0, 35}, {1, 0xf4, 36}, {1, 0xf8, 37}, {2, 0x300, 38}, {1, 0x138, 39}, {1, 0x13c, 40}, {1, 0x130, 41}, {1, 0x16c, 42}, {1, 0x150, 43}, {1, 0x154, 44}, {1, 0x158, 45}, {1, 0x1e0, 46}, {1, 0x1e4, 47}, {1, 0x1c0, 48}, {1, 0x1c4, 49}, {1, 0x1b0, 50}, {1, 0x1b4, 51}, {1, 0x1b8, 52}, {1, 0x1a0, 53}, {1, 0x1a4, 54}, {1, 0x1a8, 55}, {1, 0x1d0, 56}, {1, 0x20, 57}, {2, 0x2a8, 58}, {2, 0x2ac, 59}};
inline constexpr Vsh kV_ps_4961813e[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_4961813e[] = {{1, 0x260, 3, 0xb0, 2}, {1, 0x200, 3, 0xb0, 2}, {1, 0x280, 3, 0xb0, 2}, {1, 0x220, 3, 0x170, 2}, {1, 0x240, 3, 0xb0, 2}, {1, 0x2a0, 3, 0x160, 2}, {1, 0x2c0, 3, 0xb0, 2}, {1, 0x2e0, 3, 0xb0, 2}, {1, 0x300, 3, 0x170, 2}, {1, 0x320, 3, 0xb0, 2}};
// PS 4b763fb69c05e319
inline constexpr Ptr kP_ps_4b763fb6[] = {{0, 0x18}, {0, 0x8}, {0, 0x28}};
inline constexpr Dato kD_ps_4b763fb6[] = {{1, 0x38, 0}, {1, 0x80, 1}, {2, 0x300, 2}, {2, 0x970, 3}, {1, 0x78, 4}, {1, 0x7c, 5}, {1, 0x70, 6}, {1, 0xb8, 7}, {1, 0xbc, 8}, {1, 0xa8, 9}, {1, 0xac, 10}, {1, 0x90, 11}, {1, 0x94, 12}, {1, 0x98, 13}, {1, 0x11c, 14}, {1, 0x130, 15}, {1, 0x134, 16}, {1, 0x120, 17}, {1, 0x124, 18}, {1, 0x100, 19}, {1, 0x104, 20}, {1, 0xf0, 21}, {1, 0xf4, 22}, {1, 0xe0, 23}, {1, 0xe4, 24}, {1, 0xe8, 25}, {1, 0x110, 26}, {2, 0x2d0, 27}, {2, 0x2d4, 28}, {2, 0x2d8, 29}, {1, 0xf8, 30}, {1, 0x50, 31}, {1, 0x54, 32}, {1, 0x58, 33}, {2, 0x2a8, 34}, {2, 0x2ac, 35}, {1, 0x20, 36}, {1, 0x60, 37}};
inline constexpr Vsh kV_ps_4b763fb6[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_4b763fb6[] = {{1, 0x1a0, 3, 0xb0, 2}, {1, 0x1c0, 3, 0x170, 2}, {1, 0x140, 3, 0xb0, 2}, {1, 0x1e0, 3, 0xb0, 2}, {1, 0x180, 3, 0xb0, 2}};
// PS 4ecdc9e367e9a07a
inline constexpr Ptr kP_ps_4ecdc9e3[] = {{0, 0x10}, {0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_4ecdc9e3[] = {{2, 0x28, 0}, {2, 0x2c, 1}, {2, 0x30, 2}, {2, 0x34, 3}, {4, 0x2a8, 4}, {4, 0x2ac, 5}};
inline constexpr Vsh kV_ps_4ecdc9e3[] = {{1, 0x10, 0, 0, 8, 36, 0, 0}};
inline constexpr Tsh kT_ps_4ecdc9e3[] = {{2, 0x60, 3, 0xb0, 2}, {2, 0x80, 3, 0x160, 2}, {2, 0x40, 3, 0xb0, 2}};
// PS 537c5d761c203972
inline constexpr Ptr kP_ps_537c5d76[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_537c5d76[] = {{1, 0x114, 0}, {1, 0x118, 1}, {1, 0x178, 2}, {1, 0x17c, 3}, {1, 0x168, 4}, {1, 0x108, 5}, {1, 0xd8, 6}, {1, 0xdc, 7}, {1, 0x88, 8}, {1, 0x38, 9}, {1, 0x140, 10}, {1, 0x50, 11}, {1, 0x54, 12}, {1, 0x58, 13}, {1, 0xc8, 14}, {1, 0x1dc, 15}, {3, 0x6b4, 16}, {3, 0x6b8, 17}, {1, 0x1f0, 18}, {1, 0x1f4, 19}, {1, 0x78, 20}, {1, 0x60, 21}, {1, 0x64, 22}, {1, 0x68, 23}, {1, 0x7c, 24}, {1, 0xa0, 25}, {1, 0xa4, 26}, {1, 0xcc, 27}, {1, 0xb0, 28}, {1, 0xb4, 29}, {1, 0xb8, 30}, {1, 0xf0, 31}, {1, 0xf4, 32}, {1, 0xf8, 33}, {3, 0x300, 34}, {3, 0x970, 35}, {1, 0x138, 36}, {1, 0x13c, 37}, {1, 0x130, 38}, {1, 0x16c, 39}, {1, 0x150, 40}, {1, 0x154, 41}, {1, 0x158, 42}, {1, 0x1e0, 43}, {1, 0x1e4, 44}, {3, 0x2d8, 45}, {1, 0x1c0, 46}, {1, 0x1c4, 47}, {3, 0x2d0, 48}, {3, 0x2d4, 49}, {1, 0x1b0, 50}, {1, 0x1b4, 51}, {1, 0x1b8, 52}, {1, 0x1a0, 53}, {1, 0x1a4, 54}, {1, 0x1a8, 55}, {1, 0x1d0, 56}, {1, 0x20, 57}, {3, 0x2a8, 58}, {3, 0x2ac, 59}};
inline constexpr Vsh kV_ps_537c5d76[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_537c5d76[] = {{1, 0x240, 2, 0xb0, 2}, {1, 0x200, 2, 0xb0, 2}, {1, 0x220, 2, 0x170, 2}, {1, 0x280, 2, 0x160, 2}, {1, 0x260, 2, 0xb0, 2}, {1, 0x2a0, 2, 0xb0, 2}, {1, 0x2c0, 2, 0xb0, 2}, {1, 0x2e0, 2, 0x170, 2}, {1, 0x300, 2, 0xb0, 2}};
// PS 5906ba4566e7bc03
inline constexpr Ptr kP_ps_5906ba45[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_5906ba45[] = {{2, 0xd8, 0}, {2, 0xe8, 1}, {2, 0xec, 2}, {2, 0x124, 3}, {2, 0x128, 4}, {2, 0x98, 5}, {2, 0x3c, 6}, {2, 0x60, 7}, {2, 0x64, 8}, {2, 0x150, 9}, {2, 0x50, 10}, {2, 0x54, 11}, {2, 0x58, 12}, {3, 0x6b8, 13}, {2, 0x1ac, 14}, {2, 0x1c0, 15}, {2, 0x1c4, 16}, {2, 0x118, 17}, {2, 0x88, 18}, {2, 0x70, 19}, {2, 0x74, 20}, {2, 0x78, 21}, {2, 0x8c, 22}, {2, 0xb0, 23}, {2, 0xb4, 24}, {2, 0xdc, 25}, {2, 0xc0, 26}, {2, 0xc4, 27}, {2, 0xc8, 28}, {2, 0x100, 29}, {2, 0x104, 30}, {2, 0x108, 31}, {3, 0x300, 32}, {3, 0x970, 33}, {2, 0x148, 34}, {2, 0x14c, 35}, {2, 0x140, 36}, {2, 0x1b0, 37}, {2, 0x1b4, 38}, {3, 0x2d8, 39}, {2, 0x190, 40}, {2, 0x194, 41}, {3, 0x2d0, 42}, {3, 0x2d4, 43}, {2, 0x180, 44}, {2, 0x184, 45}, {2, 0x188, 46}, {2, 0x170, 47}, {2, 0x174, 48}, {2, 0x178, 49}, {2, 0x1a0, 50}, {2, 0x20, 51}, {3, 0x2a8, 52}, {3, 0x2ac, 53}, {2, 0x24, 54}};
inline constexpr Vsh kV_ps_5906ba45[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_5906ba45[] = {{2, 0x1d0, 1, 0xb0, 2}, {2, 0x250, 1, 0x160, 2}, {2, 0x1f0, 1, 0x170, 2}, {2, 0x230, 1, 0xb0, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x270, 1, 0xb0, 2}, {2, 0x290, 1, 0xb0, 2}, {2, 0x2b0, 1, 0x170, 2}, {2, 0x2d0, 1, 0xb0, 2}};
// PS 5a3a134f0603384d
inline constexpr Ptr kP_ps_5a3a134f[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_5a3a134f[] = {{2, 0x98, 0}, {2, 0x9c, 1}, {2, 0x88, 2}, {2, 0x38, 3}, {2, 0x8c, 4}, {2, 0x70, 5}, {2, 0x74, 6}, {2, 0x78, 7}, {2, 0xd4, 8}, {2, 0xd8, 9}, {2, 0xc8, 10}, {2, 0xb0, 11}, {2, 0xb4, 12}, {2, 0xb8, 13}, {2, 0x100, 14}, {3, 0x300, 15}, {3, 0x970, 16}, {2, 0xf8, 17}, {2, 0xfc, 18}, {2, 0xf0, 19}, {2, 0x15c, 20}, {2, 0x170, 21}, {2, 0x174, 22}, {3, 0x2d8, 23}, {2, 0x130, 24}, {2, 0x134, 25}, {2, 0x120, 26}, {2, 0x124, 27}, {2, 0x128, 28}, {2, 0x150, 29}, {3, 0x2d0, 30}, {3, 0x2d4, 31}, {2, 0x160, 32}, {2, 0x164, 33}, {2, 0x140, 34}, {2, 0x144, 35}, {2, 0x138, 36}, {2, 0x50, 37}, {2, 0x54, 38}, {2, 0x58, 39}, {2, 0x20, 40}, {3, 0x2a8, 41}, {3, 0x2ac, 42}};
inline constexpr Vsh kV_ps_5a3a134f[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_5a3a134f[] = {{2, 0x180, 1, 0xb0, 2}, {2, 0x200, 1, 0xb0, 2}, {2, 0x220, 1, 0x170, 2}, {2, 0x1c0, 1, 0xb0, 2}, {2, 0x240, 1, 0xb0, 2}, {2, 0x1a0, 1, 0xb0, 2}, {2, 0x1e0, 1, 0x160, 2}};
// PS 5ce352f6230a9c09
inline constexpr Ptr kP_ps_5ce352f6[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_5ce352f6[] = {{1, 0x174, 0}, {1, 0x178, 1}, {1, 0x38, 2}, {1, 0x1a0, 3}, {1, 0x210, 4}, {1, 0x214, 5}, {1, 0x138, 6}, {1, 0x13c, 7}, {1, 0xa0, 8}, {1, 0xa4, 9}, {1, 0x88, 10}, {1, 0x8c, 11}, {3, 0x6b4, 12}, {3, 0x6b8, 13}, {3, 0x2d0, 14}, {3, 0x2d4, 15}, {1, 0x1fc, 16}, {1, 0x128, 17}, {1, 0x168, 18}, {1, 0xa8, 19}, {1, 0x90, 20}, {1, 0xe8, 21}, {1, 0xd8, 22}, {3, 0x2d8, 23}, {1, 0x60, 24}, {1, 0x64, 25}, {1, 0x68, 26}, {1, 0x70, 27}, {1, 0x74, 28}, {1, 0x78, 29}, {1, 0xc0, 30}, {1, 0xc4, 31}, {1, 0xc8, 32}, {1, 0xdc, 33}, {1, 0x100, 34}, {1, 0x104, 35}, {1, 0x12c, 36}, {1, 0x110, 37}, {1, 0x114, 38}, {1, 0x118, 39}, {1, 0x150, 40}, {1, 0x154, 41}, {1, 0x158, 42}, {3, 0x300, 43}, {3, 0x970, 44}, {1, 0x198, 45}, {1, 0x19c, 46}, {1, 0x190, 47}, {1, 0x200, 48}, {1, 0x204, 49}, {1, 0x1e0, 50}, {1, 0x1e4, 51}, {1, 0x1d0, 52}, {1, 0x1d4, 53}, {1, 0x1d8, 54}, {1, 0x1c0, 55}, {1, 0x1c4, 56}, {1, 0x1c8, 57}, {1, 0x1f0, 58}, {1, 0x20, 59}, {3, 0x2a8, 60}, {3, 0x2ac, 61}};
inline constexpr Vsh kV_ps_5ce352f6[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_5ce352f6[] = {{1, 0x240, 2, 0x170, 2}, {1, 0x220, 2, 0xb0, 2}, {1, 0x2a0, 2, 0xb0, 2}, {1, 0x260, 2, 0xb0, 2}, {1, 0x2e0, 2, 0xb0, 2}, {1, 0x2c0, 2, 0x160, 2}, {1, 0x300, 2, 0xb0, 2}, {1, 0x320, 2, 0xb0, 2}, {1, 0x340, 2, 0x170, 2}, {1, 0x360, 2, 0xb0, 2}};
// PS 5d8eb752206f6fbd
inline constexpr Ptr kP_ps_5d8eb752[] = {{0, 0x8}, {0, 0x28}, {0, 0x18}, {0, 0x10}};
inline constexpr Dato kD_ps_5d8eb752[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {3, 0x40, 2}, {3, 0x44, 3}, {1, 0x300, 4}, {1, 0x2d8, 5}, {3, 0x60, 6}, {3, 0xc8, 7}, {3, 0x20, 8}, {3, 0xf8, 9}, {3, 0x58, 10}, {3, 0x64, 11}, {3, 0x68, 12}, {3, 0x6c, 13}, {3, 0x70, 14}, {3, 0x74, 15}, {3, 0x48, 16}, {3, 0x90, 17}, {3, 0x94, 18}, {3, 0x98, 19}, {3, 0xa0, 20}, {3, 0xa4, 21}, {3, 0xa8, 22}, {3, 0xac, 23}, {3, 0xcc, 24}, {3, 0xd0, 25}, {3, 0xb8, 26}, {3, 0xbc, 27}, {3, 0xc0, 28}, {3, 0xc4, 29}, {1, 0x970, 30}, {1, 0x2a8, 31}, {1, 0x2ac, 32}};
inline constexpr Vsh kV_ps_5d8eb752[] = {{4, 0x10, 1, 1, 33, 128, 0, 255}};
inline constexpr Tsh kT_ps_5d8eb752[] = {{3, 0x170, 2, 0x160, 2}, {3, 0x110, 2, 0xb0, 2}, {3, 0x150, 2, 0xb0, 2}, {3, 0x130, 2, 0xb0, 2}, {3, 0x190, 2, 0xb0, 2}, {3, 0x210, 2, 0xb0, 2}, {3, 0x1b0, 2, 0xb0, 2}, {3, 0x1d0, 2, 0xb0, 2}, {3, 0x1f0, 2, 0xb0, 2}, {3, 0x270, 2, 0x160, 2}, {3, 0x230, 2, 0xb0, 2}, {3, 0x250, 2, 0x140, 2}};
// PS 5e60be4edcf58ef6
inline constexpr Ptr kP_ps_5e60be4e[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_5e60be4e[] = {{2, 0xac, 0}, {2, 0x38, 1}, {2, 0xc0, 2}, {2, 0xc4, 3}, {3, 0x970, 4}, {3, 0x2d8, 5}, {2, 0xb0, 6}, {2, 0xb4, 7}, {2, 0x80, 8}, {2, 0x84, 9}, {2, 0x70, 10}, {2, 0x74, 11}, {2, 0x78, 12}, {2, 0xa0, 13}, {3, 0x2d0, 14}, {3, 0x2d4, 15}, {3, 0x300, 16}, {2, 0x90, 17}, {2, 0x94, 18}, {2, 0x88, 19}, {2, 0x20, 20}, {3, 0x2a8, 21}, {3, 0x2ac, 22}, {2, 0x50, 23}, {2, 0x54, 24}};
inline constexpr Vsh kV_ps_5e60be4e[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_5e60be4e[] = {{2, 0x110, 1, 0xb0, 2}, {2, 0x150, 1, 0xb0, 2}, {2, 0xf0, 1, 0xb0, 2}, {2, 0x130, 1, 0x160, 2}, {2, 0xd0, 1, 0xb0, 2}};
// PS 5f783ab301a3fbcf
inline constexpr Ptr kP_ps_5f783ab3[] = {{0, 0x8}, {0, 0x28}, {0, 0x18}};
inline constexpr Dato kD_ps_5f783ab3[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {3, 0x68, 2}, {3, 0x6c, 3}, {3, 0x70, 4}, {3, 0x74, 5}, {3, 0x20, 6}, {3, 0x24, 7}, {3, 0x38, 8}, {3, 0x3c, 9}, {3, 0x14, 10}, {1, 0x2d8, 11}, {3, 0x78, 12}, {3, 0x40, 13}, {2, 0x0, 14}, {2, 0x4, 15}, {3, 0x98, 16}, {3, 0x9c, 17}, {1, 0x2a8, 18}, {1, 0x2ac, 19}};
inline constexpr Vsh kV_ps_5f783ab3[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_5f783ab3[] = {{3, 0x120, 2, 0x160, 2}, {3, 0x180, 2, 0x160, 2}, {3, 0x1e0, 2, 0x160, 2}, {3, 0xc0, 2, 0xb0, 2}, {3, 0xe0, 2, 0xb0, 2}, {3, 0x100, 2, 0xb0, 2}, {3, 0x140, 2, 0xb0, 2}, {3, 0x160, 2, 0xb0, 2}, {3, 0x1a0, 2, 0xb0, 2}, {3, 0x1c0, 2, 0xb0, 2}, {3, 0x200, 2, 0xb0, 2}};
// PS 6149f4b7d4592cfe
inline constexpr Ptr kP_ps_6149f4b7[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_6149f4b7[] = {{2, 0x40, 0}, {2, 0x44, 1}, {3, 0x2a8, 2}, {3, 0x2ac, 3}};
inline constexpr Vsh kV_ps_6149f4b7[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_6149f4b7[] = {{2, 0xc0, 1, 0xb0, 2}, {2, 0x80, 1, 0xb0, 2}, {2, 0x60, 1, 0xb0, 2}, {2, 0xe0, 1, 0x160, 2}, {2, 0xa0, 1, 0x140, 2}};
// PS 624cb8b59c63953b
inline constexpr Ptr kP_ps_624cb8b5[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_624cb8b5[] = {{2, 0x94, 0}, {2, 0x98, 1}, {2, 0x88, 2}, {2, 0x38, 3}, {2, 0x70, 4}, {2, 0x74, 5}, {2, 0x78, 6}, {2, 0xfc, 7}, {2, 0x110, 8}, {2, 0x114, 9}, {3, 0x300, 10}, {2, 0x100, 11}, {2, 0x104, 12}, {2, 0xe0, 13}, {2, 0xe4, 14}, {2, 0xd0, 15}, {2, 0xd4, 16}, {2, 0xc0, 17}, {2, 0xc4, 18}, {2, 0xc8, 19}, {2, 0xf0, 20}, {3, 0x2d0, 21}, {3, 0x2d4, 22}, {3, 0x2d8, 23}, {2, 0xd8, 24}, {3, 0x970, 25}, {2, 0x50, 26}, {2, 0x54, 27}, {2, 0x58, 28}, {3, 0x2a8, 29}, {3, 0x2ac, 30}, {2, 0x20, 31}, {2, 0x60, 32}};
inline constexpr Vsh kV_ps_624cb8b5[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_624cb8b5[] = {{2, 0x120, 1, 0xb0, 2}, {2, 0x180, 1, 0xb0, 2}, {2, 0x160, 1, 0xb0, 2}};
// PS 63c585b3e739c989
inline constexpr Ptr kP_ps_63c585b3[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_63c585b3[] = {{1, 0x88, 0}, {1, 0x8c, 1}, {1, 0x90, 2}, {1, 0x94, 3}, {1, 0x9c, 4}, {1, 0xa0, 5}, {1, 0xf8, 6}, {1, 0xfc, 7}, {1, 0x100, 8}, {1, 0x104, 9}, {1, 0x10c, 10}, {1, 0x110, 11}, {1, 0x168, 12}, {1, 0x16c, 13}, {1, 0x170, 14}, {1, 0x174, 15}, {1, 0x17c, 16}, {1, 0x180, 17}, {1, 0xb8, 18}, {1, 0x128, 19}, {1, 0x3c, 20}, {1, 0x198, 21}, {1, 0x1fc, 22}, {1, 0x210, 23}, {1, 0x214, 24}, {3, 0x2d8, 25}, {1, 0x200, 26}, {1, 0x204, 27}, {1, 0x1d0, 28}, {1, 0x1d4, 29}, {1, 0x1c0, 30}, {1, 0x1c4, 31}, {1, 0x1c8, 32}, {1, 0x1f0, 33}, {3, 0x2d0, 34}, {3, 0x2d4, 35}, {3, 0x300, 36}, {1, 0x1e0, 37}, {1, 0x1e4, 38}, {1, 0x1d8, 39}, {3, 0x970, 40}, {1, 0x68, 41}, {1, 0xd8, 42}, {1, 0x148, 43}, {1, 0x50, 44}, {1, 0x54, 45}, {1, 0x58, 46}, {1, 0x20, 47}, {1, 0x24, 48}, {3, 0x2a8, 49}, {3, 0x2ac, 50}};
inline constexpr Vsh kV_ps_63c585b3[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_63c585b3[] = {{1, 0x2c0, 2, 0xb0, 2}, {1, 0x260, 2, 0xb0, 2}, {1, 0x300, 2, 0xb0, 2}, {1, 0x220, 2, 0xb0, 2}, {1, 0x340, 2, 0xb0, 2}, {1, 0x380, 2, 0xb0, 2}, {1, 0x2e0, 2, 0x160, 2}, {1, 0x320, 2, 0x160, 2}, {1, 0x280, 2, 0x160, 2}, {1, 0x360, 2, 0x160, 2}, {1, 0x2a0, 2, 0xb0, 2}, {1, 0x240, 2, 0xb0, 2}};
// PS 653a4617bbef3587
inline constexpr Ptr kP_ps_653a4617[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_653a4617[] = {{2, 0x88, 0}, {2, 0x8c, 1}, {2, 0x78, 2}, {2, 0x38, 3}, {2, 0x7c, 4}, {2, 0x60, 5}, {2, 0x64, 6}, {2, 0x68, 7}, {2, 0xc4, 8}, {2, 0xc8, 9}, {2, 0xb8, 10}, {2, 0xa0, 11}, {2, 0xa4, 12}, {2, 0xa8, 13}, {2, 0xf0, 14}, {3, 0x300, 15}, {3, 0x970, 16}, {2, 0xe8, 17}, {2, 0xec, 18}, {2, 0xe0, 19}, {2, 0x14c, 20}, {2, 0x160, 21}, {2, 0x164, 22}, {3, 0x2d8, 23}, {2, 0x120, 24}, {2, 0x124, 25}, {2, 0x110, 26}, {2, 0x114, 27}, {2, 0x118, 28}, {2, 0x140, 29}, {3, 0x2d0, 30}, {3, 0x2d4, 31}, {2, 0x150, 32}, {2, 0x154, 33}, {2, 0x130, 34}, {2, 0x134, 35}, {2, 0x128, 36}, {2, 0x50, 37}, {2, 0x54, 38}, {2, 0x58, 39}, {2, 0x20, 40}, {3, 0x2a8, 41}, {3, 0x2ac, 42}};
inline constexpr Vsh kV_ps_653a4617[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_653a4617[] = {{2, 0x170, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x210, 1, 0x170, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x230, 1, 0xb0, 2}, {2, 0x190, 1, 0xb0, 2}, {2, 0x1d0, 1, 0x160, 2}};
// PS 66f1a46c0bb360a0
inline constexpr Ptr kP_ps_66f1a46c[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_66f1a46c[] = {{2, 0x104, 0}, {2, 0x108, 1}, {2, 0xf8, 2}, {2, 0x1e0, 3}, {2, 0x1e4, 4}, {2, 0xc8, 5}, {2, 0xcc, 6}, {2, 0x168, 7}, {2, 0x16c, 8}, {2, 0x88, 9}, {2, 0x78, 10}, {2, 0x38, 11}, {2, 0x130, 12}, {3, 0x6b4, 13}, {2, 0x1cc, 14}, {2, 0xb8, 15}, {2, 0x158, 16}, {2, 0x60, 17}, {2, 0x64, 18}, {2, 0x68, 19}, {2, 0x7c, 20}, {2, 0xbc, 21}, {2, 0xa0, 22}, {2, 0xa4, 23}, {2, 0xa8, 24}, {2, 0xe0, 25}, {2, 0xe4, 26}, {2, 0xe8, 27}, {3, 0x300, 28}, {3, 0x970, 29}, {2, 0x128, 30}, {2, 0x12c, 31}, {2, 0x120, 32}, {2, 0x15c, 33}, {2, 0x140, 34}, {2, 0x144, 35}, {2, 0x148, 36}, {2, 0x1d0, 37}, {2, 0x1d4, 38}, {3, 0x2d8, 39}, {2, 0x1b0, 40}, {2, 0x1b4, 41}, {2, 0x1a0, 42}, {2, 0x1a4, 43}, {2, 0x190, 44}, {2, 0x194, 45}, {2, 0x198, 46}, {2, 0x1c0, 47}, {3, 0x2d0, 48}, {3, 0x2d4, 49}, {2, 0x1a8, 50}, {2, 0x20, 51}, {3, 0x2a8, 52}, {3, 0x2ac, 53}};
inline constexpr Vsh kV_ps_66f1a46c[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_66f1a46c[] = {{2, 0x230, 1, 0xb0, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x250, 1, 0x160, 2}, {2, 0x270, 1, 0xb0, 2}, {2, 0x290, 1, 0xb0, 2}, {2, 0x2b0, 1, 0x170, 2}, {2, 0x2d0, 1, 0xb0, 2}};
// PS 693771979822e702
inline constexpr Ptr kP_ps_69377197[] = {{0, 0x8}, {0, 0x28}, {0, 0x18}, {0, 0x10}};
inline constexpr Dato kD_ps_69377197[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {3, 0x40, 2}, {3, 0x44, 3}, {3, 0x20, 4}, {3, 0x60, 5}, {3, 0xc8, 6}, {1, 0x300, 7}, {1, 0x2d8, 8}, {3, 0xf8, 9}, {3, 0x58, 10}, {3, 0x64, 11}, {3, 0x68, 12}, {3, 0x6c, 13}, {3, 0x70, 14}, {3, 0x74, 15}, {3, 0x90, 16}, {3, 0x94, 17}, {3, 0x98, 18}, {3, 0xa0, 19}, {3, 0xa4, 20}, {3, 0xa8, 21}, {3, 0xac, 22}, {3, 0xcc, 23}, {3, 0xd0, 24}, {3, 0xb8, 25}, {3, 0xbc, 26}, {3, 0xc0, 27}, {3, 0xc4, 28}, {1, 0x970, 29}, {1, 0x2a8, 30}, {1, 0x2ac, 31}};
inline constexpr Vsh kV_ps_69377197[] = {{4, 0x10, 1, 1, 32, 128, 0, 255}};
inline constexpr Tsh kT_ps_69377197[] = {{3, 0x170, 2, 0x160, 2}, {3, 0x110, 2, 0xb0, 2}, {3, 0x150, 2, 0xb0, 2}, {3, 0x130, 2, 0xb0, 2}, {3, 0x190, 2, 0xb0, 2}, {3, 0x210, 2, 0xb0, 2}, {3, 0x1b0, 2, 0xb0, 2}, {3, 0x1d0, 2, 0xb0, 2}, {3, 0x1f0, 2, 0xb0, 2}, {3, 0x270, 2, 0x160, 2}, {3, 0x230, 2, 0xb0, 2}, {3, 0x250, 2, 0x140, 2}};
// PS 6d38616b0836b0e0
inline constexpr Ptr kP_ps_6d38616b[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_6d38616b[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_6d38616b[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_6d38616b[] = {{2, 0x40, 1, 0xb0, 2}, {2, 0x60, 1, 0x160, 2}, {2, 0x20, 1, 0xb0, 2}};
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
// PS 7750b0ace46d81e3
inline constexpr Ptr kP_ps_7750b0ac[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_7750b0ac[] = {{1, 0x60, 0}, {1, 0x64, 1}, {1, 0x48, 2}, {1, 0x4c, 3}, {1, 0x50, 4}, {1, 0x68, 5}, {3, 0x2d0, 6}, {3, 0x2d4, 7}, {3, 0x2d8, 8}, {1, 0x20, 9}, {1, 0x24, 10}, {1, 0x28, 11}, {1, 0x30, 12}, {1, 0x34, 13}, {1, 0x38, 14}, {1, 0x54, 15}, {1, 0x10, 16}, {3, 0x2a8, 17}, {3, 0x2ac, 18}};
inline constexpr Vsh kV_ps_7750b0ac[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_7750b0ac[] = {{1, 0x80, 2, 0xb0, 2}, {1, 0xe0, 2, 0xb0, 2}, {1, 0xa0, 2, 0xb0, 2}, {1, 0xc0, 2, 0x160, 2}};
// PS 7811cd55ff656e70
inline constexpr Ptr kP_ps_7811cd55[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_7811cd55[] = {{2, 0x74, 0}, {2, 0x78, 1}, {2, 0x68, 2}, {2, 0x40, 3}, {2, 0x50, 4}, {2, 0x54, 5}, {2, 0x58, 6}, {2, 0xdc, 7}, {2, 0xf0, 8}, {2, 0xf4, 9}, {3, 0x2d8, 10}, {2, 0xe0, 11}, {2, 0xe4, 12}, {2, 0xb0, 13}, {2, 0xb4, 14}, {2, 0xa0, 15}, {2, 0xa4, 16}, {2, 0xa8, 17}, {2, 0xd0, 18}, {3, 0x2d0, 19}, {3, 0x2d4, 20}, {3, 0x300, 21}, {2, 0xc0, 22}, {2, 0xc4, 23}, {2, 0xb8, 24}, {3, 0x970, 25}, {2, 0x20, 26}, {2, 0x24, 27}, {2, 0x30, 28}, {3, 0x2a8, 29}, {3, 0x2ac, 30}};
inline constexpr Vsh kV_ps_7811cd55[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_7811cd55[] = {{2, 0x100, 1, 0xb0, 2}, {2, 0x160, 1, 0xb0, 2}, {2, 0x1a0, 1, 0xb0, 2}, {2, 0x180, 1, 0x160, 2}, {2, 0x140, 1, 0xb0, 2}};
// PS 78a2a08b044c7d8a
inline constexpr Ptr kP_ps_78a2a08b[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_78a2a08b[] = {{2, 0xf8, 0}, {2, 0x78, 1}, {2, 0xc8, 2}, {2, 0xcc, 3}, {2, 0x104, 4}, {2, 0x108, 5}, {3, 0x6b4, 6}, {3, 0x6b8, 7}, {2, 0x38, 8}, {2, 0x130, 9}, {2, 0xb8, 10}, {2, 0x68, 11}, {2, 0x50, 12}, {2, 0x54, 13}, {2, 0x58, 14}, {2, 0x6c, 15}, {2, 0x90, 16}, {2, 0x94, 17}, {2, 0xbc, 18}, {2, 0xa0, 19}, {2, 0xa4, 20}, {2, 0xa8, 21}, {2, 0xe0, 22}, {2, 0xe4, 23}, {2, 0xe8, 24}, {3, 0x300, 25}, {2, 0x128, 26}, {2, 0x12c, 27}, {3, 0x970, 28}, {2, 0x120, 29}, {2, 0x20, 30}, {3, 0x2a8, 31}, {3, 0x2ac, 32}};
inline constexpr Vsh kV_ps_78a2a08b[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_78a2a08b[] = {{2, 0x140, 1, 0xb0, 2}, {2, 0x1c0, 1, 0x160, 2}, {2, 0x160, 1, 0x170, 2}, {2, 0x180, 1, 0xb0, 2}, {2, 0x1a0, 1, 0xb0, 2}, {2, 0x1e0, 1, 0xb0, 2}, {2, 0x200, 1, 0xb0, 2}, {2, 0x220, 1, 0x170, 2}};
// PS 7f471ab792dae9ca
inline constexpr Ptr kP_ps_7f471ab7[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_7f471ab7[] = {{2, 0x94, 0}, {2, 0x98, 1}, {2, 0x88, 2}, {2, 0x38, 3}, {2, 0x70, 4}, {2, 0x74, 5}, {2, 0x78, 6}, {2, 0xc0, 7}, {3, 0x300, 8}, {3, 0x970, 9}, {2, 0xb8, 10}, {2, 0xbc, 11}, {2, 0xb0, 12}, {2, 0x11c, 13}, {2, 0x130, 14}, {2, 0x134, 15}, {3, 0x2d8, 16}, {2, 0xf0, 17}, {2, 0xf4, 18}, {2, 0xe0, 19}, {2, 0xe4, 20}, {2, 0xe8, 21}, {2, 0x110, 22}, {3, 0x2d0, 23}, {3, 0x2d4, 24}, {2, 0x120, 25}, {2, 0x124, 26}, {2, 0x100, 27}, {2, 0x104, 28}, {2, 0xf8, 29}, {2, 0x50, 30}, {2, 0x54, 31}, {2, 0x58, 32}, {2, 0x20, 33}, {3, 0x2a8, 34}, {3, 0x2ac, 35}};
inline constexpr Vsh kV_ps_7f471ab7[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_7f471ab7[] = {{2, 0x140, 1, 0xb0, 2}, {2, 0x1e0, 1, 0xb0, 2}, {2, 0x200, 1, 0x170, 2}, {2, 0x1a0, 1, 0xb0, 2}, {2, 0x220, 1, 0xb0, 2}, {2, 0x160, 1, 0xb0, 2}, {2, 0x1c0, 1, 0x160, 2}};
// PS 7f78ca292b70a29c
inline constexpr Ptr kP_ps_7f78ca29[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_7f78ca29[] = {{1, 0x88, 0}, {1, 0x8c, 1}, {1, 0x90, 2}, {1, 0x94, 3}, {1, 0x9c, 4}, {1, 0xa0, 5}, {1, 0xf8, 6}, {1, 0xfc, 7}, {1, 0x100, 8}, {1, 0x104, 9}, {1, 0x10c, 10}, {1, 0x110, 11}, {1, 0xb8, 12}, {1, 0x168, 13}, {1, 0x16c, 14}, {1, 0x170, 15}, {1, 0x174, 16}, {1, 0x128, 17}, {1, 0x198, 18}, {1, 0x68, 19}, {1, 0xd8, 20}, {1, 0x148, 21}, {1, 0x50, 22}, {1, 0x54, 23}, {1, 0x58, 24}, {1, 0x17c, 25}, {1, 0x180, 26}, {1, 0x1fc, 27}, {1, 0x210, 28}, {1, 0x214, 29}, {1, 0x3c, 30}, {3, 0x2d8, 31}, {1, 0x200, 32}, {1, 0x204, 33}, {1, 0x1d0, 34}, {1, 0x1d4, 35}, {1, 0x1c0, 36}, {1, 0x1c4, 37}, {1, 0x1c8, 38}, {1, 0x1f0, 39}, {3, 0x300, 40}, {3, 0x2d0, 41}, {3, 0x2d4, 42}, {1, 0x1e0, 43}, {1, 0x1e4, 44}, {1, 0x1d8, 45}, {3, 0x970, 46}, {3, 0x2a8, 47}, {3, 0x2ac, 48}, {1, 0x20, 49}, {1, 0x24, 50}};
inline constexpr Vsh kV_ps_7f78ca29[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_7f78ca29[] = {{1, 0x260, 2, 0xb0, 2}, {1, 0x300, 2, 0x160, 2}, {1, 0x2e0, 2, 0xb0, 2}, {1, 0x2c0, 2, 0x160, 2}, {1, 0x220, 2, 0xb0, 2}, {1, 0x2a0, 2, 0xb0, 2}, {1, 0x280, 2, 0x160, 2}, {1, 0x240, 2, 0xb0, 2}, {1, 0x320, 2, 0xb0, 2}, {1, 0x340, 2, 0x160, 2}, {1, 0x360, 2, 0xb0, 2}};
// PS 8027de8779211db4
inline constexpr Ptr kP_ps_8027de87[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_8027de87[] = {{2, 0x84, 0}, {2, 0x88, 1}, {2, 0x78, 2}, {2, 0x40, 3}, {2, 0x60, 4}, {2, 0x64, 5}, {2, 0x68, 6}, {2, 0xec, 7}, {2, 0x100, 8}, {2, 0x104, 9}, {3, 0x2d8, 10}, {2, 0xf0, 11}, {2, 0xf4, 12}, {2, 0xc0, 13}, {2, 0xc4, 14}, {2, 0xb0, 15}, {2, 0xb4, 16}, {2, 0xb8, 17}, {2, 0xe0, 18}, {3, 0x2d0, 19}, {3, 0x2d4, 20}, {3, 0x300, 21}, {2, 0xd0, 22}, {2, 0xd4, 23}, {2, 0xc8, 24}, {3, 0x970, 25}, {2, 0x30, 26}, {2, 0x50, 27}, {2, 0x54, 28}, {2, 0x20, 29}, {2, 0x24, 30}, {3, 0x2a8, 31}, {3, 0x2ac, 32}};
inline constexpr Vsh kV_ps_8027de87[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_8027de87[] = {{2, 0x110, 1, 0xb0, 2}, {2, 0x170, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x150, 1, 0xb0, 2}, {2, 0x190, 1, 0x160, 2}};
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
// PS 8c3b18ff89876b38
inline constexpr Ptr kP_ps_8c3b18ff[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_8c3b18ff[] = {{2, 0x10, 0}, {2, 0x14, 1}, {2, 0x18, 2}, {3, 0x2a8, 3}, {3, 0x2ac, 4}};
inline constexpr Vsh kV_ps_8c3b18ff[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_8c3b18ff[] = {{2, 0x50, 1, 0xb0, 2}, {2, 0x30, 1, 0xb0, 2}, {2, 0x70, 1, 0x160, 2}};
// PS 8cf9ce26d7042fca
inline constexpr Ptr kP_ps_8cf9ce26[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_8cf9ce26[] = {{2, 0xa0, 0}, {2, 0xa4, 1}, {2, 0x124, 2}, {2, 0x128, 3}, {2, 0xe8, 4}, {2, 0xec, 5}, {2, 0xa8, 6}, {2, 0x88, 7}, {2, 0x8c, 8}, {2, 0x38, 9}, {2, 0x150, 10}, {2, 0x90, 11}, {2, 0x118, 12}, {2, 0xd8, 13}, {3, 0x2d0, 14}, {3, 0x2d4, 15}, {2, 0x60, 16}, {2, 0x64, 17}, {2, 0x68, 18}, {2, 0x70, 19}, {2, 0x74, 20}, {2, 0x78, 21}, {3, 0x2d8, 22}, {2, 0xdc, 23}, {2, 0xc0, 24}, {2, 0xc4, 25}, {2, 0xc8, 26}, {2, 0x100, 27}, {2, 0x104, 28}, {2, 0x108, 29}, {3, 0x300, 30}, {2, 0x148, 31}, {2, 0x14c, 32}, {3, 0x970, 33}, {2, 0x140, 34}, {2, 0x20, 35}, {3, 0x2a8, 36}, {3, 0x2ac, 37}};
inline constexpr Vsh kV_ps_8cf9ce26[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_8cf9ce26[] = {{2, 0x160, 1, 0xb0, 2}, {2, 0x220, 1, 0xb0, 2}, {2, 0x1e0, 1, 0xb0, 2}, {2, 0x1a0, 1, 0xb0, 2}, {2, 0x200, 1, 0x160, 2}, {2, 0x240, 1, 0xb0, 2}, {2, 0x260, 1, 0x170, 2}};
// PS 92b663c0e5fd53f8
inline constexpr Ptr kP_ps_92b663c0[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_92b663c0[] = {{1, 0x114, 0}, {1, 0x118, 1}, {1, 0xd8, 2}, {1, 0xdc, 3}, {1, 0x108, 4}, {1, 0x88, 5}, {1, 0x38, 6}, {3, 0x6b4, 7}, {3, 0x6b8, 8}, {1, 0x140, 9}, {1, 0xc8, 10}, {1, 0x78, 11}, {1, 0x50, 12}, {1, 0x54, 13}, {1, 0x60, 14}, {1, 0x64, 15}, {1, 0x68, 16}, {1, 0x7c, 17}, {1, 0xa0, 18}, {1, 0xa4, 19}, {1, 0xcc, 20}, {1, 0xb0, 21}, {1, 0xb4, 22}, {1, 0xb8, 23}, {1, 0xf0, 24}, {1, 0xf4, 25}, {1, 0xf8, 26}, {3, 0x300, 27}, {1, 0x138, 28}, {1, 0x13c, 29}, {3, 0x970, 30}, {1, 0x130, 31}, {1, 0x20, 32}, {3, 0x2a8, 33}, {3, 0x2ac, 34}};
inline constexpr Vsh kV_ps_92b663c0[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_92b663c0[] = {{1, 0x1d0, 2, 0x160, 2}, {1, 0x150, 2, 0xb0, 2}, {1, 0x170, 2, 0x170, 2}, {1, 0x1b0, 2, 0xb0, 2}, {1, 0x190, 2, 0xb0, 2}, {1, 0x1f0, 2, 0xb0, 2}, {1, 0x210, 2, 0xb0, 2}, {1, 0x230, 2, 0x170, 2}};
// PS 97ff5cd58c1114e1
inline constexpr Ptr kP_ps_97ff5cd5[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_97ff5cd5[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_97ff5cd5[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_97ff5cd5[] = {{2, 0x30, 1, 0xb0, 2}, {2, 0x50, 1, 0x160, 2}, {2, 0x10, 1, 0xb0, 2}};
// PS 9b2a02de28b618df
inline constexpr Ptr kP_ps_9b2a02de[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_9b2a02de[] = {{2, 0xa0, 0}, {2, 0xa4, 1}, {2, 0x138, 2}, {2, 0x13c, 3}, {2, 0x174, 4}, {2, 0x178, 5}, {2, 0x128, 6}, {2, 0x1d8, 7}, {2, 0x1dc, 8}, {2, 0x88, 9}, {2, 0x8c, 10}, {2, 0xe8, 11}, {2, 0x250, 12}, {2, 0x254, 13}, {2, 0x38, 14}, {2, 0x1a0, 15}, {3, 0x2d0, 16}, {3, 0x2d4, 17}, {2, 0x168, 18}, {2, 0x1c8, 19}, {2, 0x90, 20}, {3, 0x6b4, 21}, {3, 0x6b8, 22}, {2, 0xd8, 23}, {3, 0x2d8, 24}, {2, 0xa8, 25}, {2, 0x23c, 26}, {2, 0x60, 27}, {2, 0x64, 28}, {2, 0x68, 29}, {2, 0x70, 30}, {2, 0x74, 31}, {2, 0x78, 32}, {2, 0xc0, 33}, {2, 0xc4, 34}, {2, 0xc8, 35}, {2, 0xdc, 36}, {2, 0x100, 37}, {2, 0x104, 38}, {2, 0x12c, 39}, {2, 0x110, 40}, {2, 0x114, 41}, {2, 0x118, 42}, {2, 0x150, 43}, {2, 0x154, 44}, {2, 0x158, 45}, {3, 0x300, 46}, {3, 0x970, 47}, {2, 0x198, 48}, {2, 0x19c, 49}, {2, 0x190, 50}, {2, 0x1cc, 51}, {2, 0x1b0, 52}, {2, 0x1b4, 53}, {2, 0x1b8, 54}, {2, 0x240, 55}, {2, 0x244, 56}, {2, 0x220, 57}, {2, 0x224, 58}, {2, 0x210, 59}, {2, 0x214, 60}, {2, 0x218, 61}, {2, 0x200, 62}, {2, 0x204, 63}, {2, 0x208, 64}, {2, 0x230, 65}, {2, 0x20, 66}, {3, 0x2a8, 67}, {3, 0x2ac, 68}};
inline constexpr Vsh kV_ps_9b2a02de[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_9b2a02de[] = {{2, 0x300, 1, 0xb0, 2}, {2, 0x280, 1, 0x170, 2}, {2, 0x260, 1, 0xb0, 2}, {2, 0x2c0, 1, 0xb0, 2}, {2, 0x2a0, 1, 0xb0, 2}, {2, 0x2e0, 1, 0x160, 2}, {2, 0x320, 1, 0xb0, 2}, {2, 0x340, 1, 0xb0, 2}, {2, 0x360, 1, 0x170, 2}, {2, 0x380, 1, 0xb0, 2}};
// PS 9cb2f0666bb11bc3
inline constexpr Ptr kP_ps_9cb2f066[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_9cb2f066[] = {{2, 0x60, 0}, {4, 0x300, 1}, {2, 0x58, 2}, {2, 0x64, 3}, {2, 0x68, 4}, {2, 0x6c, 5}, {2, 0x70, 6}, {2, 0x74, 7}, {2, 0xc8, 8}, {2, 0x90, 9}, {2, 0x94, 10}, {2, 0x98, 11}, {2, 0xa0, 12}, {2, 0xa4, 13}, {2, 0xa8, 14}, {2, 0xac, 15}, {2, 0xcc, 16}, {2, 0xd0, 17}, {2, 0xb8, 18}, {2, 0xbc, 19}, {2, 0xc0, 20}, {2, 0xc4, 21}, {4, 0x970, 22}, {2, 0xf8, 23}, {2, 0x30, 24}, {2, 0x34, 25}, {2, 0x38, 26}, {4, 0x2a8, 27}, {4, 0x2ac, 28}};
inline constexpr Vsh kV_ps_9cb2f066[] = {{3, 0x10, 1, 1, 29, 128, 0, 255}};
inline constexpr Tsh kT_ps_9cb2f066[] = {{2, 0x110, 1, 0xb0, 2}, {2, 0x190, 1, 0xb0, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x270, 1, 0x160, 2}, {2, 0x230, 1, 0xb0, 2}, {2, 0x250, 1, 0x140, 2}, {2, 0x150, 1, 0xb0, 2}, {2, 0x170, 1, 0x160, 2}, {2, 0x130, 1, 0xb0, 2}};
// PS 9cec60315478b655
inline constexpr Ptr kP_ps_9cec6031[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_9cec6031[] = {{2, 0x50, 0}, {4, 0x300, 1}, {2, 0x48, 2}, {2, 0x54, 3}, {2, 0x58, 4}, {2, 0x5c, 5}, {2, 0x60, 6}, {2, 0x64, 7}, {2, 0xb8, 8}, {2, 0x80, 9}, {2, 0x84, 10}, {2, 0x88, 11}, {2, 0x90, 12}, {2, 0x94, 13}, {2, 0x98, 14}, {2, 0x9c, 15}, {2, 0xbc, 16}, {2, 0xc0, 17}, {2, 0xa8, 18}, {2, 0xac, 19}, {2, 0xb0, 20}, {2, 0xb4, 21}, {4, 0x970, 22}, {2, 0xe8, 23}, {4, 0x2a8, 24}, {4, 0x2ac, 25}};
inline constexpr Vsh kV_ps_9cec6031[] = {{3, 0x10, 1, 1, 26, 128, 0, 255}};
inline constexpr Tsh kT_ps_9cec6031[] = {{2, 0x100, 1, 0xb0, 2}, {2, 0x1a0, 1, 0xb0, 2}, {2, 0x220, 1, 0xb0, 2}, {2, 0x1c0, 1, 0xb0, 2}, {2, 0x1e0, 1, 0xb0, 2}, {2, 0x200, 1, 0xb0, 2}, {2, 0x280, 1, 0x160, 2}, {2, 0x240, 1, 0xb0, 2}, {2, 0x260, 1, 0x140, 2}, {2, 0x160, 1, 0xb0, 2}, {2, 0x180, 1, 0x160, 2}, {2, 0x120, 1, 0xb0, 2}};
// PS a0e0c6606da95f57
inline constexpr Ptr kP_ps_a0e0c660[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_a0e0c660[] = {{2, 0x188, 0}, {2, 0x18c, 1}, {2, 0x178, 2}, {2, 0xe8, 3}, {2, 0xec, 4}, {2, 0x124, 5}, {2, 0x128, 6}, {2, 0x98, 7}, {2, 0x200, 8}, {2, 0x204, 9}, {2, 0x118, 10}, {2, 0x50, 11}, {2, 0x54, 12}, {2, 0x58, 13}, {2, 0x5c, 14}, {2, 0x3c, 15}, {2, 0x150, 16}, {3, 0x6b4, 17}, {3, 0x6b8, 18}, {2, 0xd8, 19}, {2, 0x88, 20}, {2, 0x1ec, 21}, {2, 0x64, 22}, {2, 0x70, 23}, {2, 0x74, 24}, {2, 0x78, 25}, {2, 0x8c, 26}, {2, 0xb0, 27}, {2, 0xb4, 28}, {2, 0xdc, 29}, {2, 0xc0, 30}, {2, 0xc4, 31}, {2, 0xc8, 32}, {2, 0x100, 33}, {2, 0x104, 34}, {2, 0x108, 35}, {3, 0x300, 36}, {3, 0x970, 37}, {2, 0x148, 38}, {2, 0x14c, 39}, {2, 0x140, 40}, {2, 0x17c, 41}, {2, 0x160, 42}, {2, 0x164, 43}, {2, 0x168, 44}, {2, 0x1f0, 45}, {2, 0x1f4, 46}, {3, 0x2d8, 47}, {2, 0x1d0, 48}, {2, 0x1d4, 49}, {3, 0x2d0, 50}, {3, 0x2d4, 51}, {2, 0x1c0, 52}, {2, 0x1c4, 53}, {2, 0x1c8, 54}, {2, 0x1b0, 55}, {2, 0x1b4, 56}, {2, 0x1b8, 57}, {2, 0x1e0, 58}, {2, 0x20, 59}, {3, 0x2a8, 60}, {3, 0x2ac, 61}, {2, 0x68, 62}, {2, 0x60, 63}, {2, 0x2c, 64}};
inline constexpr Vsh kV_ps_a0e0c660[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_a0e0c660[] = {{2, 0x270, 1, 0xb0, 2}, {2, 0x250, 1, 0xb0, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x290, 1, 0xb0, 2}, {2, 0x230, 1, 0x170, 2}, {2, 0x2b0, 1, 0x160, 2}, {2, 0x2d0, 1, 0xb0, 2}, {2, 0x2f0, 1, 0xb0, 2}, {2, 0x310, 1, 0x170, 2}, {2, 0x330, 1, 0xb0, 2}};
// PS a117a07b1ea0c651
inline constexpr Ptr kP_ps_a117a07b[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_a117a07b[] = {{2, 0x40, 0}, {4, 0x300, 1}, {2, 0x38, 2}, {2, 0x44, 3}, {2, 0x48, 4}, {2, 0x4c, 5}, {2, 0x50, 6}, {2, 0x54, 7}, {2, 0xa8, 8}, {2, 0x70, 9}, {2, 0x74, 10}, {2, 0x78, 11}, {2, 0x80, 12}, {2, 0x84, 13}, {2, 0x88, 14}, {2, 0x8c, 15}, {2, 0xac, 16}, {2, 0xb0, 17}, {2, 0x98, 18}, {2, 0x9c, 19}, {2, 0xa0, 20}, {2, 0xa4, 21}, {4, 0x970, 22}, {2, 0xd8, 23}, {4, 0x2a8, 24}, {4, 0x2ac, 25}};
inline constexpr Vsh kV_ps_a117a07b[] = {{3, 0x10, 1, 1, 26, 128, 0, 255}};
inline constexpr Tsh kT_ps_a117a07b[] = {{2, 0xf0, 1, 0xb0, 2}, {2, 0x170, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x190, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}, {2, 0x250, 1, 0x160, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x230, 1, 0x140, 2}, {2, 0x130, 1, 0xb0, 2}, {2, 0x150, 1, 0x160, 2}, {2, 0x110, 1, 0xb0, 2}};
// PS a39726c3f4c44f6a
inline constexpr Ptr kP_ps_a39726c3[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_a39726c3[] = {{1, 0x38, 0}, {1, 0x140, 1}, {1, 0x1f0, 2}, {1, 0x1f4, 3}, {1, 0xd8, 4}, {1, 0xdc, 5}, {1, 0x178, 6}, {1, 0x17c, 7}, {1, 0x114, 8}, {1, 0x118, 9}, {3, 0x6b4, 10}, {3, 0x6b8, 11}, {1, 0x1dc, 12}, {1, 0x88, 13}, {1, 0x78, 14}, {1, 0x168, 15}, {1, 0xc8, 16}, {1, 0x108, 17}, {1, 0x60, 18}, {1, 0x64, 19}, {1, 0x68, 20}, {1, 0x7c, 21}, {1, 0xa0, 22}, {1, 0xa4, 23}, {1, 0xcc, 24}, {1, 0xb0, 25}, {1, 0xb4, 26}, {1, 0xb8, 27}, {1, 0xf0, 28}, {1, 0xf4, 29}, {1, 0xf8, 30}, {3, 0x300, 31}, {3, 0x970, 32}, {1, 0x138, 33}, {1, 0x13c, 34}, {1, 0x130, 35}, {1, 0x16c, 36}, {1, 0x150, 37}, {1, 0x154, 38}, {1, 0x158, 39}, {1, 0x1e0, 40}, {1, 0x1e4, 41}, {3, 0x2d8, 42}, {1, 0x1c0, 43}, {1, 0x1c4, 44}, {3, 0x2d0, 45}, {3, 0x2d4, 46}, {1, 0x1b0, 47}, {1, 0x1b4, 48}, {1, 0x1b8, 49}, {1, 0x1a0, 50}, {1, 0x1a4, 51}, {1, 0x1a8, 52}, {1, 0x1d0, 53}, {1, 0x20, 54}, {3, 0x2a8, 55}, {3, 0x2ac, 56}};
inline constexpr Vsh kV_ps_a39726c3[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_a39726c3[] = {{1, 0x220, 2, 0x170, 2}, {1, 0x200, 2, 0xb0, 2}, {1, 0x280, 2, 0xb0, 2}, {1, 0x240, 2, 0xb0, 2}, {1, 0x2a0, 2, 0x160, 2}, {1, 0x2c0, 2, 0xb0, 2}, {1, 0x2e0, 2, 0xb0, 2}, {1, 0x300, 2, 0x170, 2}, {1, 0x320, 2, 0xb0, 2}};
// PS a3ee9d644e109bd8
inline constexpr Ptr kP_ps_a3ee9d64[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_a3ee9d64[] = {{2, 0x58, 0}, {2, 0x68, 1}, {3, 0x2d0, 2}, {3, 0x2d4, 3}, {3, 0x2d8, 4}, {2, 0x30, 5}, {2, 0x34, 6}, {2, 0x38, 7}, {2, 0x40, 8}, {2, 0x44, 9}, {2, 0x48, 10}, {2, 0x80, 11}, {2, 0x84, 12}, {2, 0x88, 13}, {2, 0x8c, 14}, {3, 0x2a8, 15}, {3, 0x2ac, 16}};
inline constexpr Vsh kV_ps_a3ee9d64[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_a3ee9d64[] = {{2, 0x90, 1, 0xb0, 2}, {2, 0xd0, 1, 0xb0, 2}, {2, 0x110, 1, 0xb0, 2}, {2, 0xf0, 1, 0x160, 2}, {2, 0x130, 1, 0x160, 2}};
// PS a459a5082d2a8df8
inline constexpr Ptr kP_ps_a459a508[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_a459a508[] = {{1, 0x1dc, 0}, {1, 0x1f0, 1}, {1, 0x1f4, 2}, {1, 0xd8, 3}, {1, 0xdc, 4}, {1, 0xc8, 5}, {1, 0x178, 6}, {1, 0x17c, 7}, {1, 0x108, 8}, {1, 0x114, 9}, {1, 0x118, 10}, {1, 0x38, 11}, {1, 0x88, 12}, {3, 0x6b4, 13}, {3, 0x6b8, 14}, {1, 0x168, 15}, {1, 0x140, 16}, {1, 0x78, 17}, {1, 0x60, 18}, {1, 0x64, 19}, {1, 0x68, 20}, {1, 0x7c, 21}, {1, 0xa0, 22}, {1, 0xa4, 23}, {1, 0xcc, 24}, {1, 0xb0, 25}, {1, 0xb4, 26}, {1, 0xb8, 27}, {1, 0xf0, 28}, {1, 0xf4, 29}, {1, 0xf8, 30}, {3, 0x300, 31}, {3, 0x970, 32}, {1, 0x138, 33}, {1, 0x13c, 34}, {1, 0x130, 35}, {1, 0x16c, 36}, {1, 0x150, 37}, {1, 0x154, 38}, {1, 0x158, 39}, {1, 0x1e0, 40}, {1, 0x1e4, 41}, {3, 0x2d8, 42}, {1, 0x1c0, 43}, {1, 0x1c4, 44}, {3, 0x2d0, 45}, {3, 0x2d4, 46}, {1, 0x1b0, 47}, {1, 0x1b4, 48}, {1, 0x1b8, 49}, {1, 0x1a0, 50}, {1, 0x1a4, 51}, {1, 0x1a8, 52}, {1, 0x1d0, 53}, {1, 0x20, 54}, {3, 0x2a8, 55}, {3, 0x2ac, 56}};
inline constexpr Vsh kV_ps_a459a508[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_a459a508[] = {{1, 0x220, 2, 0x170, 2}, {1, 0x200, 2, 0xb0, 2}, {1, 0x260, 2, 0xb0, 2}, {1, 0x240, 2, 0xb0, 2}, {1, 0x280, 2, 0x160, 2}, {1, 0x2a0, 2, 0xb0, 2}, {1, 0x2c0, 2, 0xb0, 2}, {1, 0x2e0, 2, 0x170, 2}, {1, 0x300, 2, 0xb0, 2}};
// PS a7aa417bbee55ea8
inline constexpr Ptr kP_ps_a7aa417b[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_a7aa417b[] = {{1, 0x48, 0}, {1, 0x4c, 1}, {1, 0x50, 2}, {1, 0x54, 3}, {1, 0x58, 4}, {1, 0x5c, 5}, {1, 0x60, 6}, {1, 0xa0, 7}, {3, 0x2d8, 8}, {1, 0x30, 9}, {1, 0x34, 10}, {1, 0x98, 11}, {1, 0x9c, 12}, {1, 0xdc, 13}, {1, 0xe0, 14}, {1, 0xd0, 15}, {1, 0xec, 16}, {1, 0x14, 17}, {2, 0x0, 18}, {2, 0x4, 19}, {3, 0x2d0, 20}, {3, 0x2d4, 21}, {1, 0x20, 22}, {1, 0x24, 23}, {1, 0x28, 24}, {1, 0x80, 25}, {1, 0x84, 26}, {1, 0x88, 27}, {3, 0x660, 28}, {3, 0x664, 29}, {3, 0x668, 30}, {3, 0x66c, 31}, {3, 0x640, 32}, {3, 0x644, 33}, {3, 0x648, 34}, {3, 0x64c, 35}, {1, 0xd4, 36}, {1, 0xd8, 37}, {1, 0xc0, 38}, {1, 0xc4, 39}, {1, 0xc8, 40}, {1, 0xe8, 41}, {1, 0xf0, 42}, {3, 0x2a8, 43}, {3, 0x2ac, 44}};
inline constexpr Vsh kV_ps_a7aa417b[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_a7aa417b[] = {{1, 0x1a0, 2, 0x160, 2}, {1, 0x200, 2, 0x160, 2}, {1, 0x140, 2, 0x160, 2}, {1, 0x100, 2, 0xb0, 2}, {1, 0x120, 2, 0xb0, 2}, {1, 0x160, 2, 0xb0, 2}, {1, 0x180, 2, 0xb0, 2}, {1, 0x1c0, 2, 0xb0, 2}, {1, 0x1e0, 2, 0xb0, 2}, {3, 0xb60, 2, 0xc0, 2}};
// PS a8484c5cb70b9ac3
inline constexpr Ptr kP_ps_a8484c5c[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_a8484c5c[] = {{2, 0x98, 0}, {2, 0x88, 1}, {3, 0x6b4, 2}, {2, 0x38, 3}, {2, 0x70, 4}, {2, 0x74, 5}, {2, 0x78, 6}, {2, 0x8c, 7}, {2, 0xd8, 8}, {2, 0xdc, 9}, {2, 0xc8, 10}, {2, 0xcc, 11}, {2, 0xb0, 12}, {2, 0xb4, 13}, {2, 0xb8, 14}, {2, 0x114, 15}, {2, 0x118, 16}, {2, 0x108, 17}, {2, 0xf0, 18}, {2, 0xf4, 19}, {2, 0xf8, 20}, {2, 0x140, 21}, {3, 0x300, 22}, {2, 0x138, 23}, {2, 0x13c, 24}, {3, 0x970, 25}, {2, 0x130, 26}, {2, 0x50, 27}, {2, 0x54, 28}, {2, 0x58, 29}, {3, 0x2a8, 30}, {3, 0x2ac, 31}, {2, 0x60, 32}, {2, 0x20, 33}};
inline constexpr Vsh kV_ps_a8484c5c[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_a8484c5c[] = {{2, 0x150, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x230, 1, 0x170, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x1d0, 1, 0x160, 2}, {2, 0x170, 1, 0xb0, 2}};
// PS a8e4594efb9fe991
inline constexpr Ptr kP_ps_a8e4594e[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_a8e4594e[] = {{2, 0x9c, 0}, {2, 0xa0, 1}, {2, 0xb8, 2}, {2, 0x68, 3}, {2, 0xd8, 4}, {2, 0xf8, 5}, {2, 0xfc, 6}, {2, 0x100, 7}, {2, 0x104, 8}, {2, 0x168, 9}, {2, 0x16c, 10}, {2, 0x170, 11}, {2, 0x174, 12}, {2, 0x88, 13}, {2, 0x8c, 14}, {2, 0x90, 15}, {2, 0x94, 16}, {2, 0x10c, 17}, {2, 0x110, 18}, {2, 0x17c, 19}, {2, 0x180, 20}, {2, 0x128, 21}, {2, 0x198, 22}, {2, 0x1fc, 23}, {2, 0x50, 24}, {2, 0x54, 25}, {2, 0x58, 26}, {2, 0x210, 27}, {2, 0x214, 28}, {2, 0x148, 29}, {2, 0x3c, 30}, {3, 0x2d8, 31}, {2, 0x200, 32}, {2, 0x204, 33}, {2, 0x1d0, 34}, {2, 0x1d4, 35}, {2, 0x1c0, 36}, {2, 0x1c4, 37}, {2, 0x1c8, 38}, {2, 0x1f0, 39}, {3, 0x300, 40}, {3, 0x2d0, 41}, {3, 0x2d4, 42}, {2, 0x1e0, 43}, {2, 0x1e4, 44}, {2, 0x1d8, 45}, {3, 0x970, 46}, {3, 0x2a8, 47}, {3, 0x2ac, 48}, {2, 0x20, 49}, {2, 0x24, 50}};
inline constexpr Vsh kV_ps_a8e4594e[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_a8e4594e[] = {{2, 0x260, 1, 0xb0, 2}, {2, 0x220, 1, 0xb0, 2}, {2, 0x2a0, 1, 0xb0, 2}, {2, 0x2c0, 1, 0x160, 2}, {2, 0x2e0, 1, 0xb0, 2}, {2, 0x300, 1, 0x160, 2}, {2, 0x280, 1, 0x160, 2}, {2, 0x320, 1, 0xb0, 2}, {2, 0x340, 1, 0x160, 2}, {2, 0x240, 1, 0xb0, 2}, {2, 0x360, 1, 0xb0, 2}};
// PS aa6b374ea5200de5
inline constexpr Ptr kP_ps_aa6b374e[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_aa6b374e[] = {{2, 0x174, 0}, {2, 0x178, 1}, {2, 0x168, 2}, {2, 0x138, 3}, {2, 0x13c, 4}, {2, 0xa8, 5}, {2, 0x88, 6}, {2, 0x8c, 7}, {2, 0xe8, 8}, {2, 0x38, 9}, {2, 0x1a0, 10}, {3, 0x6b4, 11}, {3, 0x6b8, 12}, {2, 0xa0, 13}, {2, 0xa4, 14}, {2, 0x128, 15}, {2, 0xd8, 16}, {2, 0x90, 17}, {3, 0x2d0, 18}, {3, 0x2d4, 19}, {2, 0x60, 20}, {2, 0x64, 21}, {2, 0x68, 22}, {2, 0x70, 23}, {2, 0x74, 24}, {2, 0x78, 25}, {3, 0x2d8, 26}, {2, 0xc0, 27}, {2, 0xc4, 28}, {2, 0xc8, 29}, {2, 0xdc, 30}, {2, 0x100, 31}, {2, 0x104, 32}, {2, 0x12c, 33}, {2, 0x110, 34}, {2, 0x114, 35}, {2, 0x118, 36}, {2, 0x150, 37}, {2, 0x154, 38}, {2, 0x158, 39}, {3, 0x300, 40}, {2, 0x198, 41}, {2, 0x19c, 42}, {3, 0x970, 43}, {2, 0x190, 44}, {2, 0x20, 45}, {3, 0x2a8, 46}, {3, 0x2ac, 47}};
inline constexpr Vsh kV_ps_aa6b374e[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_aa6b374e[] = {{2, 0x1b0, 1, 0xb0, 2}, {2, 0x270, 1, 0xb0, 2}, {2, 0x1d0, 1, 0x170, 2}, {2, 0x230, 1, 0xb0, 2}, {2, 0x250, 1, 0x160, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x290, 1, 0xb0, 2}, {2, 0x2b0, 1, 0xb0, 2}, {2, 0x2d0, 1, 0x170, 2}};
// PS af25c5828c0c9545
inline constexpr Ptr kP_ps_af25c582[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_af25c582[] = {{2, 0x188, 0}, {2, 0x18c, 1}, {2, 0x164, 2}, {2, 0x1c4, 3}, {2, 0x1c8, 4}, {2, 0x248, 5}, {2, 0x24c, 6}, {2, 0x50, 7}, {2, 0x54, 8}, {2, 0x58, 9}, {2, 0x40, 10}, {2, 0x2c0, 11}, {2, 0x2c4, 12}, {2, 0x70, 13}, {2, 0x74, 14}, {2, 0x78, 15}, {2, 0x7c, 16}, {2, 0x80, 17}, {2, 0x84, 18}, {2, 0x88, 19}, {2, 0x8c, 20}, {2, 0x9c, 21}, {2, 0x1f0, 22}, {3, 0x6b4, 23}, {3, 0x6b8, 24}, {2, 0x1b8, 25}, {2, 0xd4, 26}, {2, 0x224, 27}, {2, 0x94, 28}, {2, 0x98, 29}, {2, 0xf8, 30}, {2, 0x2ac, 31}, {2, 0x60, 32}, {2, 0xb0, 33}, {2, 0xb4, 34}, {2, 0xb8, 35}, {2, 0xc0, 36}, {2, 0xcc, 37}, {2, 0xd0, 38}, {2, 0xd8, 39}, {2, 0xdc, 40}, {2, 0xe0, 41}, {2, 0xe4, 42}, {2, 0xe8, 43}, {2, 0xec, 44}, {2, 0x68, 45}, {2, 0x6c, 46}, {2, 0x130, 47}, {2, 0x134, 48}, {2, 0x110, 49}, {2, 0x114, 50}, {2, 0x118, 51}, {2, 0x11c, 52}, {2, 0x120, 53}, {2, 0x124, 54}, {2, 0x128, 55}, {2, 0x12c, 56}, {2, 0x138, 57}, {2, 0x168, 58}, {2, 0x16c, 59}, {2, 0x170, 60}, {2, 0x174, 61}, {2, 0x15c, 62}, {2, 0x160, 63}, {2, 0x178, 64}, {2, 0x17c, 65}, {2, 0x150, 66}, {2, 0x140, 67}, {2, 0x144, 68}, {2, 0x148, 69}, {2, 0x1a0, 70}, {2, 0x1a4, 71}, {2, 0x1a8, 72}, {3, 0x300, 73}, {3, 0x970, 74}, {2, 0x1e8, 75}, {2, 0x1ec, 76}, {2, 0x1e0, 77}, {2, 0x228, 78}, {2, 0x22c, 79}, {2, 0x230, 80}, {2, 0x234, 81}, {2, 0x21c, 82}, {2, 0x220, 83}, {2, 0x238, 84}, {2, 0x23c, 85}, {2, 0x210, 86}, {2, 0x200, 87}, {2, 0x204, 88}, {2, 0x208, 89}, {2, 0x2b0, 90}, {2, 0x2b4, 91}, {3, 0x2d8, 92}, {2, 0x290, 93}, {2, 0x294, 94}, {3, 0x2d0, 95}, {3, 0x2d4, 96}, {2, 0x280, 97}, {2, 0x284, 98}, {2, 0x288, 99}, {2, 0x270, 100}, {2, 0x274, 101}, {2, 0x278, 102}, {2, 0x2a0, 103}, {3, 0x2a8, 104}, {3, 0x2ac, 105}, {2, 0x20, 106}, {2, 0x64, 107}, {2, 0x24, 108}, {2, 0x28, 109}};
inline constexpr Vsh kV_ps_af25c582[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_af25c582[] = {{2, 0x390, 1, 0x170, 2}, {2, 0x370, 1, 0xb0, 2}, {2, 0x330, 1, 0x160, 2}, {2, 0x350, 1, 0xb0, 2}, {2, 0x2f0, 1, 0x170, 2}, {2, 0x2d0, 1, 0xb0, 2}, {2, 0x3b0, 1, 0xb0, 2}, {2, 0x3d0, 1, 0xb0, 2}, {2, 0x3f0, 1, 0x170, 2}, {2, 0x410, 1, 0xb0, 2}};
// PS af91c3027c8274c0
inline constexpr Ptr kP_ps_af91c302[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_af91c302[] = {{1, 0x48, 0}, {1, 0x58, 1}, {3, 0x2d0, 2}, {3, 0x2d4, 3}, {1, 0x20, 4}, {1, 0x24, 5}, {1, 0x28, 6}, {1, 0x30, 7}, {1, 0x34, 8}, {1, 0x38, 9}, {1, 0x4c, 10}, {3, 0x2d8, 11}, {1, 0x10, 12}, {3, 0x2a8, 13}, {3, 0x2ac, 14}};
inline constexpr Vsh kV_ps_af91c302[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_af91c302[] = {{1, 0x70, 2, 0xb0, 2}, {1, 0xb0, 2, 0xb0, 2}};
// PS b0e40dae1aa29344
inline constexpr Ptr kP_ps_b0e40dae[] = {{0, 0x8}, {0, 0x18}, {0, 0x28}};
inline constexpr Dato kD_ps_b0e40dae[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {2, 0x30, 2}, {2, 0x34, 3}, {2, 0x108, 4}, {2, 0x10c, 5}, {2, 0x110, 6}, {2, 0xf8, 7}, {2, 0xfc, 8}, {2, 0x100, 9}, {2, 0x104, 10}, {2, 0x20, 11}, {2, 0x24, 12}, {2, 0x28, 13}, {2, 0x2c, 14}, {2, 0x58, 15}, {2, 0x5c, 16}, {2, 0xb0, 17}, {2, 0xb4, 18}, {2, 0xb8, 19}, {2, 0xbc, 20}, {1, 0x2d8, 21}, {2, 0x68, 22}, {3, 0x0, 23}, {3, 0x4, 24}, {2, 0x14, 25}, {2, 0xc0, 26}, {2, 0x40, 27}, {2, 0x44, 28}, {2, 0x48, 29}, {2, 0x90, 30}, {2, 0x94, 31}, {2, 0x98, 32}, {2, 0xe0, 33}, {2, 0xe4, 34}, {2, 0xe8, 35}, {1, 0x2a8, 36}, {1, 0x2ac, 37}};
inline constexpr Vsh kV_ps_b0e40dae[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_b0e40dae[] = {{2, 0x2b0, 3, 0x160, 2}, {2, 0x190, 3, 0x160, 2}, {2, 0x1f0, 3, 0x160, 2}, {2, 0x250, 3, 0x160, 2}, {2, 0x150, 3, 0xb0, 2}, {2, 0x170, 3, 0xb0, 2}, {2, 0x1b0, 3, 0xb0, 2}, {2, 0x1d0, 3, 0xb0, 2}, {2, 0x210, 3, 0xb0, 2}, {2, 0x230, 3, 0xb0, 2}, {2, 0x290, 3, 0xb0, 2}, {2, 0x270, 3, 0xb0, 2}};
// PS b1ece3612feb0188
inline constexpr Ptr kP_ps_b1ece361[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_b1ece361[] = {{2, 0x10, 0}, {3, 0x2a8, 1}, {3, 0x2ac, 2}};
inline constexpr Vsh kV_ps_b1ece361[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_b1ece361[] = {{2, 0x40, 1, 0xb0, 2}, {2, 0x20, 1, 0xb0, 2}};
// PS b4dfa3ee6cfb710d
inline constexpr Ptr kP_ps_b4dfa3ee[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_b4dfa3ee[] = {{2, 0xb8, 0}, {2, 0xc8, 1}, {2, 0xcc, 2}, {2, 0x104, 3}, {2, 0x108, 4}, {2, 0x78, 5}, {3, 0x6b4, 6}, {3, 0x6b8, 7}, {2, 0x1a0, 8}, {2, 0x1a4, 9}, {2, 0x38, 10}, {2, 0x130, 11}, {2, 0xf8, 12}, {2, 0x68, 13}, {2, 0x18c, 14}, {2, 0x50, 15}, {2, 0x54, 16}, {2, 0x58, 17}, {2, 0x6c, 18}, {2, 0x90, 19}, {2, 0x94, 20}, {2, 0xbc, 21}, {2, 0xa0, 22}, {2, 0xa4, 23}, {2, 0xa8, 24}, {2, 0xe0, 25}, {2, 0xe4, 26}, {2, 0xe8, 27}, {3, 0x300, 28}, {3, 0x970, 29}, {2, 0x128, 30}, {2, 0x12c, 31}, {2, 0x120, 32}, {2, 0x190, 33}, {2, 0x194, 34}, {3, 0x2d8, 35}, {2, 0x170, 36}, {2, 0x174, 37}, {2, 0x160, 38}, {2, 0x164, 39}, {2, 0x150, 40}, {2, 0x154, 41}, {2, 0x158, 42}, {2, 0x180, 43}, {3, 0x2d0, 44}, {3, 0x2d4, 45}, {2, 0x168, 46}, {2, 0x20, 47}, {3, 0x2a8, 48}, {3, 0x2ac, 49}};
inline constexpr Vsh kV_ps_b4dfa3ee[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_b4dfa3ee[] = {{2, 0x1b0, 1, 0xb0, 2}, {2, 0x1d0, 1, 0x170, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x230, 1, 0x160, 2}, {2, 0x250, 1, 0xb0, 2}, {2, 0x270, 1, 0xb0, 2}, {2, 0x290, 1, 0x170, 2}, {2, 0x2b0, 1, 0xb0, 2}};
// PS b5d856ab6804285b
inline constexpr Ptr kP_ps_b5d856ab[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_b5d856ab[] = {{2, 0x10, 0}, {2, 0x14, 1}, {2, 0x18, 2}, {3, 0x2a8, 3}, {3, 0x2ac, 4}};
inline constexpr Vsh kV_ps_b5d856ab[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_b5d856ab[] = {{2, 0x40, 1, 0xb0, 2}, {2, 0x60, 1, 0x160, 2}, {2, 0x20, 1, 0xb0, 2}};
// PS b718631cb67942fe
inline constexpr Ptr kP_ps_b718631c[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_b718631c[] = {{1, 0xc8, 0}, {1, 0xcc, 1}, {1, 0x104, 2}, {1, 0x108, 3}, {1, 0x168, 4}, {1, 0x16c, 5}, {1, 0xb8, 6}, {1, 0x1e0, 7}, {1, 0x1e4, 8}, {1, 0x88, 9}, {1, 0x38, 10}, {1, 0x50, 11}, {1, 0x130, 12}, {1, 0xf8, 13}, {1, 0x158, 14}, {3, 0x6b4, 15}, {1, 0x78, 16}, {1, 0x1cc, 17}, {1, 0x60, 18}, {1, 0x64, 19}, {1, 0x68, 20}, {1, 0x7c, 21}, {1, 0xbc, 22}, {1, 0xa0, 23}, {1, 0xa4, 24}, {1, 0xa8, 25}, {1, 0xe0, 26}, {1, 0xe4, 27}, {1, 0xe8, 28}, {3, 0x300, 29}, {3, 0x970, 30}, {1, 0x128, 31}, {1, 0x12c, 32}, {1, 0x120, 33}, {1, 0x15c, 34}, {1, 0x140, 35}, {1, 0x144, 36}, {1, 0x148, 37}, {1, 0x1d0, 38}, {1, 0x1d4, 39}, {3, 0x2d8, 40}, {1, 0x1b0, 41}, {1, 0x1b4, 42}, {1, 0x1a0, 43}, {1, 0x1a4, 44}, {1, 0x190, 45}, {1, 0x194, 46}, {1, 0x198, 47}, {1, 0x1c0, 48}, {3, 0x2d0, 49}, {3, 0x2d4, 50}, {1, 0x1a8, 51}, {1, 0x20, 52}, {3, 0x2a8, 53}, {3, 0x2ac, 54}};
inline constexpr Vsh kV_ps_b718631c[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_b718631c[] = {{1, 0x250, 2, 0xb0, 2}, {1, 0x210, 2, 0x170, 2}, {1, 0x1f0, 2, 0xb0, 2}, {1, 0x230, 2, 0xb0, 2}, {1, 0x270, 2, 0x160, 2}, {1, 0x290, 2, 0xb0, 2}, {1, 0x2b0, 2, 0xb0, 2}, {1, 0x2d0, 2, 0xb0, 2}, {1, 0x2f0, 2, 0x170, 2}, {1, 0x310, 2, 0xb0, 2}};
// PS b7248bb99186a495
inline constexpr Ptr kP_ps_b7248bb9[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_b7248bb9[] = {{2, 0x88, 0}, {2, 0x78, 1}, {2, 0x38, 2}, {2, 0x60, 3}, {2, 0x64, 4}, {2, 0x68, 5}, {2, 0x7c, 6}, {2, 0xc8, 7}, {2, 0xcc, 8}, {2, 0xb8, 9}, {2, 0xbc, 10}, {2, 0xa0, 11}, {2, 0xa4, 12}, {2, 0xa8, 13}, {2, 0x104, 14}, {2, 0x108, 15}, {2, 0xf8, 16}, {2, 0xe0, 17}, {2, 0xe4, 18}, {2, 0xe8, 19}, {2, 0x130, 20}, {3, 0x300, 21}, {2, 0x128, 22}, {2, 0x12c, 23}, {3, 0x970, 24}, {2, 0x120, 25}, {3, 0x2a8, 26}, {3, 0x2ac, 27}, {2, 0x20, 28}};
inline constexpr Vsh kV_ps_b7248bb9[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_b7248bb9[] = {{2, 0x140, 1, 0xb0, 2}, {2, 0x1e0, 1, 0xb0, 2}, {2, 0x200, 1, 0xb0, 2}, {2, 0x220, 1, 0x170, 2}, {2, 0x1a0, 1, 0xb0, 2}, {2, 0x180, 1, 0xb0, 2}, {2, 0x1c0, 1, 0x160, 2}};
// PS bb485db62595e4d7
inline constexpr Ptr kP_ps_bb485db6[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_bb485db6[] = {{1, 0x50, 0}, {1, 0x54, 1}, {3, 0x2d0, 2}, {3, 0x2d4, 3}, {1, 0x20, 4}, {3, 0x2d8, 5}, {1, 0x60, 6}, {1, 0x64, 7}, {1, 0x68, 8}, {1, 0x6c, 9}, {1, 0x70, 10}, {1, 0x74, 11}, {1, 0x78, 12}, {1, 0x7c, 13}, {1, 0x90, 14}, {1, 0x94, 15}, {3, 0x974, 16}, {1, 0x80, 17}, {1, 0x84, 18}, {1, 0x88, 19}, {1, 0xfc, 20}, {1, 0x40, 21}, {1, 0x110, 22}, {1, 0x114, 23}, {3, 0x300, 24}, {1, 0x100, 25}, {1, 0x104, 26}, {1, 0xd0, 27}, {1, 0xd4, 28}, {1, 0xc0, 29}, {1, 0xc4, 30}, {1, 0xc8, 31}, {1, 0xf0, 32}, {1, 0xe0, 33}, {1, 0xe4, 34}, {1, 0xd8, 35}, {3, 0x970, 36}, {1, 0x9c, 37}, {1, 0xa0, 38}, {1, 0xa4, 39}, {1, 0x30, 40}, {1, 0x24, 41}, {3, 0x2a8, 42}, {3, 0x2ac, 43}};
inline constexpr Vsh kV_ps_bb485db6[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_bb485db6[] = {{1, 0x1a0, 2, 0xc0, 2}, {1, 0x180, 2, 0xc0, 2}, {1, 0x1c0, 2, 0xc0, 2}, {1, 0x160, 2, 0x160, 2}, {1, 0x1e0, 2, 0xb0, 2}};
// PS bdbb42aa8adcf8b3
inline constexpr Ptr kP_ps_bdbb42aa[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_bdbb42aa[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_bdbb42aa[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_bdbb42aa[] = {{2, 0x60, 1, 0xb0, 2}, {2, 0x80, 1, 0x160, 2}, {2, 0x20, 1, 0xb0, 2}};
// PS be19ab578e431d63
inline constexpr Ptr kP_ps_be19ab57[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_be19ab57[] = {{2, 0x50, 0}, {4, 0x300, 1}, {2, 0x48, 2}, {2, 0x54, 3}, {2, 0x58, 4}, {2, 0x5c, 5}, {2, 0x60, 6}, {2, 0x64, 7}, {2, 0xb8, 8}, {2, 0x80, 9}, {2, 0x84, 10}, {2, 0x88, 11}, {2, 0x90, 12}, {2, 0x94, 13}, {2, 0x98, 14}, {2, 0x9c, 15}, {2, 0xbc, 16}, {2, 0xc0, 17}, {2, 0xa8, 18}, {2, 0xac, 19}, {2, 0xb0, 20}, {2, 0xb4, 21}, {4, 0x970, 22}, {2, 0xe8, 23}, {4, 0x2a8, 24}, {4, 0x2ac, 25}};
inline constexpr Vsh kV_ps_be19ab57[] = {{3, 0x10, 1, 1, 26, 128, 0, 255}};
inline constexpr Tsh kT_ps_be19ab57[] = {{2, 0x100, 1, 0xb0, 2}, {2, 0x180, 1, 0xb0, 2}, {2, 0x200, 1, 0xb0, 2}, {2, 0x1a0, 1, 0xb0, 2}, {2, 0x1c0, 1, 0xb0, 2}, {2, 0x1e0, 1, 0xb0, 2}, {2, 0x260, 1, 0x160, 2}, {2, 0x220, 1, 0xb0, 2}, {2, 0x240, 1, 0x140, 2}, {2, 0x140, 1, 0xb0, 2}, {2, 0x160, 1, 0x160, 2}, {2, 0x120, 1, 0xb0, 2}};
// PS befcd0c98a006dda
inline constexpr Ptr kP_ps_befcd0c9[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_befcd0c9[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_befcd0c9[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_befcd0c9[] = {{2, 0x30, 1, 0xb0, 2}, {2, 0x50, 1, 0x160, 2}, {2, 0x10, 1, 0xb0, 2}};
// PS bfd6337884112f9d
inline constexpr Ptr kP_ps_bfd63378[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_bfd63378[] = {{1, 0x38, 0}, {1, 0x80, 1}, {3, 0x300, 2}, {1, 0x78, 3}, {1, 0x7c, 4}, {3, 0x970, 5}, {1, 0x70, 6}, {1, 0x50, 7}, {1, 0x54, 8}, {1, 0x58, 9}, {1, 0x20, 10}, {3, 0x2a8, 11}, {3, 0x2ac, 12}};
inline constexpr Vsh kV_ps_bfd63378[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_bfd63378[] = {{1, 0xf0, 2, 0xb0, 2}, {1, 0x110, 2, 0x170, 2}, {1, 0xb0, 2, 0xb0, 2}, {1, 0xd0, 2, 0x160, 2}, {1, 0x90, 2, 0xb0, 2}};
// PS c039a48e10a4e023
inline constexpr Ptr kP_ps_c039a48e[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_c039a48e[] = {{2, 0x40, 0}, {4, 0x300, 1}, {2, 0x38, 2}, {2, 0x44, 3}, {2, 0x48, 4}, {2, 0x4c, 5}, {2, 0x50, 6}, {2, 0x54, 7}, {2, 0xa8, 8}, {2, 0x70, 9}, {2, 0x74, 10}, {2, 0x78, 11}, {2, 0x80, 12}, {2, 0x84, 13}, {2, 0x88, 14}, {2, 0x8c, 15}, {2, 0xac, 16}, {2, 0xb0, 17}, {2, 0x98, 18}, {2, 0x9c, 19}, {2, 0xa0, 20}, {2, 0xa4, 21}, {4, 0x970, 22}, {2, 0xd8, 23}, {4, 0x2a8, 24}, {4, 0x2ac, 25}};
inline constexpr Vsh kV_ps_c039a48e[] = {{3, 0x10, 1, 1, 26, 128, 0, 255}};
inline constexpr Tsh kT_ps_c039a48e[] = {{2, 0xf0, 1, 0xb0, 2}, {2, 0x170, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x190, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}, {2, 0x250, 1, 0x160, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x230, 1, 0x140, 2}, {2, 0x130, 1, 0xb0, 2}, {2, 0x150, 1, 0x160, 2}, {2, 0x110, 1, 0xb0, 2}};
// PS c345553b8e046eac
inline constexpr Ptr kP_ps_c345553b[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_c345553b[] = {{1, 0x188, 0}, {1, 0x18c, 1}, {1, 0x124, 2}, {1, 0x128, 3}, {1, 0xe8, 4}, {1, 0xec, 5}, {1, 0x200, 6}, {1, 0x204, 7}, {1, 0xa0, 8}, {1, 0x40, 9}, {1, 0x150, 10}, {1, 0x50, 11}, {1, 0x54, 12}, {1, 0x58, 13}, {1, 0x88, 14}, {1, 0x178, 15}, {3, 0x6b4, 16}, {3, 0x6b8, 17}, {1, 0xd8, 18}, {1, 0x118, 19}, {1, 0x1ec, 20}, {1, 0x60, 21}, {1, 0x70, 22}, {1, 0x74, 23}, {1, 0x78, 24}, {1, 0x8c, 25}, {1, 0x90, 26}, {1, 0x94, 27}, {1, 0xb0, 28}, {1, 0xb4, 29}, {1, 0xdc, 30}, {1, 0xc0, 31}, {1, 0xc4, 32}, {1, 0xc8, 33}, {1, 0x100, 34}, {1, 0x104, 35}, {1, 0x108, 36}, {3, 0x970, 37}, {3, 0x300, 38}, {1, 0x148, 39}, {1, 0x14c, 40}, {1, 0x140, 41}, {1, 0x17c, 42}, {1, 0x160, 43}, {1, 0x164, 44}, {1, 0x168, 45}, {3, 0x2d0, 46}, {3, 0x2d4, 47}, {1, 0x1d4, 48}, {3, 0x2d8, 49}, {1, 0x1c0, 50}, {1, 0x1c4, 51}, {1, 0x1c8, 52}, {1, 0x1b0, 53}, {1, 0x1b4, 54}, {1, 0x1b8, 55}, {1, 0x1e0, 56}, {1, 0x20, 57}, {3, 0x2a8, 58}, {3, 0x2ac, 59}, {1, 0x64, 60}, {1, 0x24, 61}, {1, 0x30, 62}};
inline constexpr Vsh kV_ps_c345553b[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_c345553b[] = {{1, 0x230, 2, 0x170, 2}, {1, 0x210, 2, 0xb0, 2}, {1, 0x250, 2, 0xb0, 2}, {1, 0x2b0, 2, 0x160, 2}, {1, 0x270, 2, 0xb0, 2}, {1, 0x290, 2, 0x160, 2}, {1, 0x2d0, 2, 0xb0, 2}, {1, 0x2f0, 2, 0xb0, 2}, {1, 0x310, 2, 0x170, 2}};
// PS c5d109b9c4fdd76a
inline constexpr Ptr kP_ps_c5d109b9[] = {{0, 0x8}, {0, 0x28}, {0, 0x18}};
inline constexpr Dato kD_ps_c5d109b9[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {1, 0x2d8, 2}, {3, 0x10, 3}, {3, 0x14, 4}, {3, 0x18, 5}, {3, 0x1c, 6}, {3, 0x20, 7}, {3, 0x24, 8}, {3, 0x28, 9}, {3, 0x2c, 10}, {3, 0x34, 11}, {3, 0x38, 12}, {3, 0x3c, 13}, {3, 0x40, 14}, {3, 0x44, 15}, {3, 0x48, 16}, {3, 0x4c, 17}, {3, 0xf8, 18}, {3, 0xfc, 19}, {3, 0x100, 20}, {3, 0x104, 21}, {3, 0x88, 22}, {3, 0x8c, 23}, {3, 0x70, 24}, {3, 0x74, 25}, {3, 0x90, 26}, {3, 0xcc, 27}, {3, 0xd0, 28}, {3, 0xc0, 29}, {3, 0xdc, 30}, {3, 0x118, 31}, {3, 0x11c, 32}, {3, 0x54, 33}, {3, 0x108, 34}, {3, 0x60, 35}, {3, 0x64, 36}, {3, 0x68, 37}, {1, 0x660, 38}, {1, 0x664, 39}, {1, 0x668, 40}, {1, 0x66c, 41}, {1, 0x640, 42}, {1, 0x644, 43}, {1, 0x648, 44}, {1, 0x64c, 45}, {3, 0xc4, 46}, {3, 0xc8, 47}, {3, 0xb0, 48}, {3, 0xb4, 49}, {3, 0xb8, 50}, {3, 0xd8, 51}, {3, 0xe0, 52}, {3, 0x10c, 53}, {3, 0x50, 54}, {1, 0x2a8, 55}, {1, 0x2ac, 56}};
inline constexpr Vsh kV_ps_c5d109b9[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_c5d109b9[] = {{3, 0x210, 2, 0x160, 2}, {3, 0x1b0, 2, 0x160, 2}, {3, 0x270, 2, 0x160, 2}, {3, 0x130, 2, 0xc0, 2}, {3, 0x170, 2, 0xb0, 2}, {3, 0x190, 2, 0xb0, 2}, {3, 0x1d0, 2, 0xb0, 2}, {3, 0x1f0, 2, 0xb0, 2}, {1, 0xb60, 2, 0xc0, 2}, {3, 0x230, 2, 0xb0, 2}, {3, 0x250, 2, 0xb0, 2}};
// PS cabd8595c1990a77
inline constexpr Ptr kP_ps_cabd8595[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_cabd8595[] = {{1, 0x38, 0}, {1, 0x1a0, 1}, {1, 0x250, 2}, {1, 0x254, 3}, {1, 0x174, 4}, {1, 0x178, 5}, {1, 0x1d8, 6}, {1, 0x1dc, 7}, {1, 0x138, 8}, {1, 0x13c, 9}, {1, 0x88, 10}, {1, 0x8c, 11}, {3, 0x6b4, 12}, {3, 0x6b8, 13}, {3, 0x2d0, 14}, {3, 0x2d4, 15}, {1, 0x23c, 16}, {1, 0xe8, 17}, {1, 0xd8, 18}, {1, 0x128, 19}, {1, 0x168, 20}, {1, 0x1c8, 21}, {1, 0xa0, 22}, {1, 0xa4, 23}, {1, 0x90, 24}, {1, 0xa8, 25}, {3, 0x2d8, 26}, {1, 0x60, 27}, {1, 0x64, 28}, {1, 0x68, 29}, {1, 0x70, 30}, {1, 0x74, 31}, {1, 0x78, 32}, {1, 0xc0, 33}, {1, 0xc4, 34}, {1, 0xc8, 35}, {1, 0xdc, 36}, {1, 0x100, 37}, {1, 0x104, 38}, {1, 0x12c, 39}, {1, 0x110, 40}, {1, 0x114, 41}, {1, 0x118, 42}, {1, 0x150, 43}, {1, 0x154, 44}, {1, 0x158, 45}, {3, 0x300, 46}, {3, 0x970, 47}, {1, 0x198, 48}, {1, 0x19c, 49}, {1, 0x190, 50}, {1, 0x1cc, 51}, {1, 0x1b0, 52}, {1, 0x1b4, 53}, {1, 0x1b8, 54}, {1, 0x240, 55}, {1, 0x244, 56}, {1, 0x220, 57}, {1, 0x224, 58}, {1, 0x210, 59}, {1, 0x214, 60}, {1, 0x218, 61}, {1, 0x200, 62}, {1, 0x204, 63}, {1, 0x208, 64}, {1, 0x230, 65}, {1, 0x20, 66}, {3, 0x2a8, 67}, {3, 0x2ac, 68}};
inline constexpr Vsh kV_ps_cabd8595[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_cabd8595[] = {{1, 0x280, 2, 0x170, 2}, {1, 0x260, 2, 0xb0, 2}, {1, 0x2a0, 2, 0xb0, 2}, {1, 0x300, 2, 0x160, 2}, {1, 0x320, 2, 0xb0, 2}, {1, 0x2e0, 2, 0xb0, 2}, {1, 0x340, 2, 0xb0, 2}, {1, 0x360, 2, 0xb0, 2}, {1, 0x380, 2, 0x170, 2}, {1, 0x3a0, 2, 0xb0, 2}};
// PS cbe32b144e402536
inline constexpr Ptr kP_ps_cbe32b14[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_cbe32b14[] = {{2, 0x2c, 0}, {4, 0x300, 1}, {2, 0x20, 2}, {2, 0x24, 3}, {4, 0x2a8, 4}, {4, 0x2ac, 5}, {2, 0x10, 6}, {2, 0x14, 7}, {2, 0x18, 8}, {2, 0x28, 9}};
inline constexpr Vsh kV_ps_cbe32b14[] = {{3, 0x10, 1, 1, 10, 48, 0, 255}};
inline constexpr Tsh kT_ps_cbe32b14[] = {{2, 0xc0, 1, 0xb0, 2}, {2, 0xe0, 1, 0x160, 2}, {2, 0x40, 1, 0xb0, 2}, {2, 0x60, 1, 0xb0, 2}, {2, 0xa0, 1, 0x160, 2}, {2, 0x80, 1, 0x140, 2}};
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
// PS dd04507681b48e94
inline constexpr Ptr kP_ps_dd045076[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_dd045076[] = {{2, 0x40, 0}, {4, 0x300, 1}, {2, 0x38, 2}, {2, 0x44, 3}, {2, 0x48, 4}, {2, 0x4c, 5}, {2, 0x50, 6}, {2, 0x54, 7}, {2, 0xa8, 8}, {2, 0x70, 9}, {2, 0x74, 10}, {2, 0x78, 11}, {2, 0x80, 12}, {2, 0x84, 13}, {2, 0x88, 14}, {2, 0x8c, 15}, {2, 0xac, 16}, {2, 0xb0, 17}, {2, 0x98, 18}, {2, 0x9c, 19}, {2, 0xa0, 20}, {2, 0xa4, 21}, {4, 0x970, 22}, {2, 0xd8, 23}, {4, 0x2a8, 24}, {4, 0x2ac, 25}};
inline constexpr Vsh kV_ps_dd045076[] = {{3, 0x10, 1, 1, 26, 128, 0, 255}};
inline constexpr Tsh kT_ps_dd045076[] = {{2, 0xf0, 1, 0xb0, 2}, {2, 0x150, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}, {2, 0x170, 1, 0xb0, 2}, {2, 0x190, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x230, 1, 0x160, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x210, 1, 0x140, 2}, {2, 0x130, 1, 0x160, 2}, {2, 0x110, 1, 0xb0, 2}};
// PS dd82a13689526371
inline constexpr Ptr kP_ps_dd82a136[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_dd82a136[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_dd82a136[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_dd82a136[] = {{2, 0x30, 1, 0xb0, 2}, {2, 0x10, 1, 0xb0, 2}, {2, 0x50, 1, 0x160, 2}};
// PS e1eeb7950eabbc83
inline constexpr Ptr kP_ps_e1eeb795[] = {{0, 0x8}, {0, 0x18}, {0, 0x28}};
inline constexpr Dato kD_ps_e1eeb795[] = {{1, 0x2d8, 0}, {1, 0x2d0, 1}, {1, 0x2d4, 2}, {2, 0x50, 3}, {2, 0x54, 4}, {2, 0x58, 5}, {2, 0x5c, 6}, {2, 0x60, 7}, {2, 0x64, 8}, {2, 0x68, 9}, {2, 0x6c, 10}, {1, 0x300, 11}, {2, 0x80, 12}, {2, 0x70, 13}, {2, 0x74, 14}, {2, 0x78, 15}, {2, 0x7c, 16}, {2, 0xf8, 17}, {1, 0x6b4, 18}, {1, 0x6b8, 19}, {2, 0x158, 20}, {2, 0x15c, 21}, {2, 0x194, 22}, {2, 0x198, 23}, {2, 0x108, 24}, {2, 0x3c, 25}, {2, 0x1c0, 26}, {2, 0x88, 27}, {2, 0x8c, 28}, {2, 0x148, 29}, {2, 0x188, 30}, {1, 0x970, 31}, {2, 0x21c, 32}, {2, 0x230, 33}, {2, 0x234, 34}, {2, 0xa0, 35}, {2, 0xa4, 36}, {2, 0xa8, 37}, {2, 0xac, 38}, {2, 0xb0, 39}, {2, 0xb4, 40}, {2, 0xb8, 41}, {2, 0xbc, 42}, {2, 0xc4, 43}, {2, 0xc8, 44}, {2, 0xcc, 45}, {2, 0xd0, 46}, {2, 0xe0, 47}, {2, 0xe4, 48}, {2, 0xe8, 49}, {2, 0xfc, 50}, {2, 0x120, 51}, {2, 0x124, 52}, {2, 0x14c, 53}, {2, 0x130, 54}, {2, 0x134, 55}, {2, 0x138, 56}, {2, 0x170, 57}, {2, 0x174, 58}, {2, 0x178, 59}, {2, 0x1b8, 60}, {2, 0x1bc, 61}, {2, 0x1b0, 62}, {2, 0x220, 63}, {2, 0x224, 64}, {2, 0x200, 65}, {2, 0x204, 66}, {2, 0x1f0, 67}, {2, 0x1f4, 68}, {2, 0x1f8, 69}, {2, 0x1e0, 70}, {2, 0x1e4, 71}, {2, 0x1e8, 72}, {2, 0x210, 73}, {2, 0x20, 74}, {1, 0x2a8, 75}, {1, 0x2ac, 76}, {2, 0x90, 77}, {2, 0x94, 78}, {2, 0x2c, 79}};
inline constexpr Vsh kV_ps_e1eeb795[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_e1eeb795[] = {{2, 0x300, 3, 0x160, 2}, {2, 0x240, 3, 0xb0, 2}, {2, 0x260, 3, 0x170, 2}, {2, 0x2e0, 3, 0x160, 2}, {2, 0x280, 3, 0xb0, 2}, {2, 0x2a0, 3, 0xb0, 2}, {2, 0x2c0, 3, 0x140, 2}, {2, 0x380, 3, 0x160, 2}, {2, 0x360, 3, 0xb0, 2}, {2, 0x340, 3, 0xb0, 2}, {2, 0x320, 3, 0xb0, 2}, {2, 0x3a0, 3, 0xb0, 2}, {2, 0x3c0, 3, 0xb0, 2}, {2, 0x3e0, 3, 0x170, 2}, {2, 0x400, 3, 0xb0, 2}};
// PS e26290c499bf27e5
inline constexpr Ptr kP_ps_e26290c4[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_e26290c4[] = {{1, 0x38, 0}, {1, 0x60, 1}, {1, 0x150, 2}, {1, 0x200, 3}, {1, 0x204, 4}, {1, 0x124, 5}, {1, 0x128, 6}, {1, 0x188, 7}, {1, 0x18c, 8}, {1, 0xe8, 9}, {1, 0xec, 10}, {3, 0x6b4, 11}, {3, 0x6b8, 12}, {1, 0x1ec, 13}, {1, 0x98, 14}, {1, 0x88, 15}, {1, 0xd8, 16}, {1, 0x118, 17}, {1, 0x178, 18}, {1, 0x70, 19}, {1, 0x74, 20}, {1, 0x78, 21}, {1, 0x8c, 22}, {1, 0xb0, 23}, {1, 0xb4, 24}, {1, 0xdc, 25}, {1, 0xc0, 26}, {1, 0xc4, 27}, {1, 0xc8, 28}, {1, 0x100, 29}, {1, 0x104, 30}, {1, 0x108, 31}, {3, 0x300, 32}, {3, 0x970, 33}, {1, 0x148, 34}, {1, 0x14c, 35}, {1, 0x140, 36}, {1, 0x17c, 37}, {1, 0x160, 38}, {1, 0x164, 39}, {1, 0x168, 40}, {1, 0x1f0, 41}, {1, 0x1f4, 42}, {3, 0x2d8, 43}, {1, 0x1d0, 44}, {1, 0x1d4, 45}, {3, 0x2d0, 46}, {3, 0x2d4, 47}, {1, 0x1c0, 48}, {1, 0x1c4, 49}, {1, 0x1c8, 50}, {1, 0x1b0, 51}, {1, 0x1b4, 52}, {1, 0x1b8, 53}, {1, 0x1e0, 54}, {1, 0x20, 55}, {3, 0x2a8, 56}, {3, 0x2ac, 57}};
inline constexpr Vsh kV_ps_e26290c4[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_e26290c4[] = {{1, 0x230, 2, 0x170, 2}, {1, 0x210, 2, 0xb0, 2}, {1, 0x270, 2, 0xb0, 2}, {1, 0x250, 2, 0xb0, 2}, {1, 0x290, 2, 0x160, 2}, {1, 0x2b0, 2, 0xb0, 2}, {1, 0x2d0, 2, 0xb0, 2}, {1, 0x2f0, 2, 0xb0, 2}, {1, 0x310, 2, 0x170, 2}, {1, 0x330, 2, 0xb0, 2}};
// PS e34eb189ce3af4c5
inline constexpr Ptr kP_ps_e34eb189[] = {{0, 0x28}, {0, 0x18}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_ps_e34eb189[] = {{2, 0x40, 0}, {4, 0x300, 1}, {2, 0x38, 2}, {2, 0x44, 3}, {2, 0x48, 4}, {2, 0x4c, 5}, {2, 0x50, 6}, {2, 0x54, 7}, {2, 0xa8, 8}, {2, 0x70, 9}, {2, 0x74, 10}, {2, 0x78, 11}, {2, 0x80, 12}, {2, 0x84, 13}, {2, 0x88, 14}, {2, 0x8c, 15}, {2, 0xac, 16}, {2, 0xb0, 17}, {2, 0x98, 18}, {2, 0x9c, 19}, {2, 0xa0, 20}, {2, 0xa4, 21}, {4, 0x970, 22}, {2, 0xd8, 23}, {4, 0x2a8, 24}, {4, 0x2ac, 25}};
inline constexpr Vsh kV_ps_e34eb189[] = {{3, 0x10, 1, 1, 26, 128, 0, 255}};
inline constexpr Tsh kT_ps_e34eb189[] = {{2, 0xf0, 1, 0xb0, 2}, {2, 0x170, 1, 0xb0, 2}, {2, 0x1f0, 1, 0xb0, 2}, {2, 0x190, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}, {2, 0x250, 1, 0x160, 2}, {2, 0x210, 1, 0xb0, 2}, {2, 0x230, 1, 0x140, 2}, {2, 0x130, 1, 0xb0, 2}, {2, 0x150, 1, 0x160, 2}, {2, 0x110, 1, 0xb0, 2}};
// PS e6e4a35883df6036
inline constexpr Ptr kP_ps_e6e4a358[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_e6e4a358[] = {{1, 0x38, 0}, {1, 0x160, 1}, {1, 0x1d0, 2}, {1, 0x1d4, 3}, {1, 0xf8, 4}, {1, 0xfc, 5}, {1, 0x98, 6}, {1, 0x9c, 7}, {1, 0x134, 8}, {1, 0x138, 9}, {1, 0x50, 10}, {1, 0x54, 11}, {1, 0x58, 12}, {3, 0x2d8, 13}, {1, 0x1bc, 14}, {1, 0xa0, 15}, {1, 0xb8, 16}, {1, 0xb0, 17}, {1, 0xb4, 18}, {1, 0xe8, 19}, {1, 0x128, 20}, {3, 0x2d0, 21}, {3, 0x2d4, 22}, {1, 0x70, 23}, {1, 0x74, 24}, {1, 0x78, 25}, {1, 0x80, 26}, {1, 0x84, 27}, {1, 0x88, 28}, {1, 0xec, 29}, {1, 0xd0, 30}, {1, 0xd4, 31}, {1, 0xd8, 32}, {1, 0x110, 33}, {1, 0x114, 34}, {1, 0x118, 35}, {3, 0x300, 36}, {3, 0x970, 37}, {1, 0x158, 38}, {1, 0x15c, 39}, {1, 0x150, 40}, {1, 0x1c0, 41}, {1, 0x1c4, 42}, {1, 0x190, 43}, {1, 0x194, 44}, {1, 0x180, 45}, {1, 0x184, 46}, {1, 0x188, 47}, {1, 0x1b0, 48}, {1, 0x1a0, 49}, {1, 0x1a4, 50}, {1, 0x198, 51}, {1, 0x20, 52}, {3, 0x2a8, 53}, {3, 0x2ac, 54}};
inline constexpr Vsh kV_ps_e6e4a358[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_e6e4a358[] = {{1, 0x200, 2, 0xb0, 2}, {1, 0x1e0, 2, 0xb0, 2}, {1, 0x280, 2, 0xb0, 2}, {1, 0x240, 2, 0xb0, 2}, {1, 0x260, 2, 0x160, 2}, {1, 0x2a0, 2, 0xb0, 2}, {1, 0x2c0, 2, 0x170, 2}, {1, 0x2e0, 2, 0xb0, 2}};
// PS e951a81af977f43e
inline constexpr Ptr kP_ps_e951a81a[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_e951a81a[] = {{3, 0x6b8, 0}, {2, 0x44, 1}, {2, 0x50, 2}, {2, 0x54, 3}, {2, 0x58, 4}, {2, 0x90, 5}, {2, 0xc8, 6}, {2, 0xcc, 7}, {2, 0xb8, 8}, {2, 0xa0, 9}, {2, 0xa4, 10}, {2, 0xa8, 11}, {2, 0x12c, 12}, {2, 0x140, 13}, {2, 0x144, 14}, {3, 0x2d8, 15}, {2, 0x130, 16}, {2, 0x134, 17}, {2, 0x100, 18}, {2, 0x104, 19}, {2, 0xf0, 20}, {2, 0xf4, 21}, {2, 0xf8, 22}, {2, 0x120, 23}, {3, 0x300, 24}, {3, 0x2d0, 25}, {3, 0x2d4, 26}, {2, 0x110, 27}, {2, 0x114, 28}, {2, 0x108, 29}, {3, 0x970, 30}, {2, 0x7c, 31}, {2, 0x80, 32}, {2, 0x20, 33}, {2, 0x24, 34}, {2, 0x28, 35}, {2, 0x60, 36}, {2, 0x64, 37}, {2, 0x68, 38}, {2, 0x6c, 39}, {2, 0x70, 40}, {2, 0x74, 41}, {3, 0x2a8, 42}, {3, 0x2ac, 43}};
inline constexpr Vsh kV_ps_e951a81a[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_e951a81a[] = {{2, 0x170, 1, 0x170, 2}, {2, 0x150, 1, 0xb0, 2}, {2, 0x1b0, 1, 0xb0, 2}, {2, 0x1d0, 1, 0xb0, 2}};
// PS e9aab451080b1551
inline constexpr Ptr kP_ps_e9aab451[] = {{0, 0x8}, {0, 0x28}, {0, 0x18}};
inline constexpr Dato kD_ps_e9aab451[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {3, 0x74, 2}, {3, 0x78, 3}, {3, 0xc8, 4}, {3, 0xcc, 5}, {3, 0x104, 6}, {3, 0x108, 7}, {3, 0x50, 8}, {3, 0x54, 9}, {3, 0x38, 10}, {1, 0x6b8, 11}, {1, 0x970, 12}, {3, 0x130, 13}, {1, 0x2d8, 14}, {3, 0xb8, 15}, {3, 0x68, 16}, {3, 0xf8, 17}, {3, 0x90, 18}, {3, 0x94, 19}, {3, 0xbc, 20}, {3, 0xa0, 21}, {3, 0xa4, 22}, {3, 0xa8, 23}, {3, 0xe0, 24}, {3, 0xe4, 25}, {3, 0xe8, 26}, {3, 0x120, 27}, {3, 0x128, 28}, {3, 0x12c, 29}, {1, 0x300, 30}, {3, 0x20, 31}, {1, 0x2a8, 32}, {1, 0x2ac, 33}};
inline constexpr Vsh kV_ps_e9aab451[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_e9aab451[] = {{3, 0x140, 2, 0xb0, 2}, {3, 0x1c0, 2, 0xb0, 2}, {3, 0x160, 2, 0x170, 2}, {3, 0x1e0, 2, 0x160, 2}, {3, 0x180, 2, 0xb0, 2}, {3, 0x1a0, 2, 0xb0, 2}, {3, 0x200, 2, 0xb0, 2}, {3, 0x220, 2, 0x170, 2}};
// PS ea80755d93bde018
inline constexpr Ptr kP_ps_ea80755d[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_ea80755d[] = {{1, 0x88, 0}, {1, 0x8c, 1}, {1, 0x90, 2}, {1, 0x94, 3}, {1, 0x9c, 4}, {1, 0xa0, 5}, {1, 0xf8, 6}, {1, 0xfc, 7}, {1, 0x100, 8}, {1, 0x104, 9}, {1, 0x10c, 10}, {1, 0x110, 11}, {1, 0x17c, 12}, {1, 0x180, 13}, {1, 0xb8, 14}, {1, 0x198, 15}, {1, 0x128, 16}, {1, 0x3c, 17}, {1, 0x168, 18}, {1, 0x16c, 19}, {1, 0x170, 20}, {1, 0x174, 21}, {1, 0x1fc, 22}, {1, 0x210, 23}, {1, 0x214, 24}, {3, 0x2d8, 25}, {1, 0x200, 26}, {1, 0x204, 27}, {1, 0x1d0, 28}, {1, 0x1d4, 29}, {1, 0x1c0, 30}, {1, 0x1c4, 31}, {1, 0x1c8, 32}, {1, 0x1f0, 33}, {3, 0x2d0, 34}, {3, 0x2d4, 35}, {3, 0x300, 36}, {1, 0x1e0, 37}, {1, 0x1e4, 38}, {1, 0x1d8, 39}, {3, 0x970, 40}, {1, 0x68, 41}, {1, 0x50, 42}, {1, 0x54, 43}, {1, 0x58, 44}, {1, 0xd8, 45}, {1, 0x148, 46}, {1, 0x20, 47}, {1, 0x24, 48}, {3, 0x2a8, 49}, {3, 0x2ac, 50}};
inline constexpr Vsh kV_ps_ea80755d[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_ea80755d[] = {{1, 0x260, 2, 0xb0, 2}, {1, 0x220, 2, 0xb0, 2}, {1, 0x2c0, 2, 0xb0, 2}, {1, 0x300, 2, 0xb0, 2}, {1, 0x340, 2, 0xb0, 2}, {1, 0x380, 2, 0xb0, 2}, {1, 0x280, 2, 0x160, 2}, {1, 0x2e0, 2, 0x160, 2}, {1, 0x320, 2, 0x160, 2}, {1, 0x360, 2, 0x160, 2}, {1, 0x240, 2, 0xb0, 2}, {1, 0x2a0, 2, 0xb0, 2}};
// PS eb05d697a9a397ba
inline constexpr Ptr kP_ps_eb05d697[] = {{0, 0x18}, {0, 0x28}, {0, 0x8}};
inline constexpr Dato kD_ps_eb05d697[] = {{1, 0xd8, 0}, {1, 0xdc, 1}, {1, 0x108, 2}, {1, 0x114, 3}, {1, 0x118, 4}, {1, 0x1b0, 5}, {1, 0x1b4, 6}, {1, 0x88, 7}, {1, 0x38, 8}, {1, 0x140, 9}, {3, 0x6b4, 10}, {3, 0x6b8, 11}, {1, 0x19c, 12}, {1, 0x78, 13}, {1, 0xc8, 14}, {1, 0x50, 15}, {1, 0x54, 16}, {1, 0x60, 17}, {1, 0x64, 18}, {1, 0x68, 19}, {1, 0x7c, 20}, {1, 0xa0, 21}, {1, 0xa4, 22}, {1, 0xcc, 23}, {1, 0xb0, 24}, {1, 0xb4, 25}, {1, 0xb8, 26}, {1, 0xf0, 27}, {1, 0xf4, 28}, {1, 0xf8, 29}, {3, 0x300, 30}, {3, 0x970, 31}, {1, 0x138, 32}, {1, 0x13c, 33}, {1, 0x130, 34}, {1, 0x1a0, 35}, {1, 0x1a4, 36}, {3, 0x2d8, 37}, {1, 0x180, 38}, {1, 0x184, 39}, {3, 0x2d0, 40}, {3, 0x2d4, 41}, {1, 0x170, 42}, {1, 0x174, 43}, {1, 0x178, 44}, {1, 0x160, 45}, {1, 0x164, 46}, {1, 0x168, 47}, {1, 0x190, 48}, {1, 0x20, 49}, {3, 0x2a8, 50}, {3, 0x2ac, 51}, {1, 0x58, 52}, {1, 0x5c, 53}};
inline constexpr Vsh kV_ps_eb05d697[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_eb05d697[] = {{1, 0x1c0, 2, 0xb0, 2}, {1, 0x1e0, 2, 0x170, 2}, {1, 0x220, 2, 0xb0, 2}, {1, 0x240, 2, 0x160, 2}, {1, 0x200, 2, 0xb0, 2}, {1, 0x260, 2, 0xb0, 2}, {1, 0x280, 2, 0xb0, 2}, {1, 0x2a0, 2, 0x170, 2}, {1, 0x2c0, 2, 0xb0, 2}};
// PS ec30e150854ffa60
inline constexpr Ptr kP_ps_ec30e150[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_ec30e150[] = {{2, 0x50, 0}, {2, 0x54, 1}, {2, 0x58, 2}, {2, 0x5c, 3}, {3, 0x300, 4}, {3, 0x2a8, 5}, {3, 0x2ac, 6}, {2, 0x6c, 7}, {2, 0x70, 8}, {2, 0x60, 9}, {2, 0x64, 10}, {2, 0x40, 11}, {2, 0x80, 12}, {3, 0x970, 13}};
inline constexpr Vsh kV_ps_ec30e150[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_ec30e150[] = {{2, 0xe0, 1, 0xb0, 2}, {2, 0xc0, 1, 0xb0, 2}, {2, 0xa0, 1, 0xb0, 2}, {2, 0x100, 1, 0x160, 2}, {2, 0x140, 1, 0x160, 2}, {2, 0x120, 1, 0xb0, 2}, {2, 0x160, 1, 0x140, 2}};
// PS ec65ab85897233d0
inline constexpr Ptr kP_ps_ec65ab85[] = {{0, 0x28}, {0, 0x18}, {0, 0x8}};
inline constexpr Dato kD_ps_ec65ab85[] = {{3, 0x2a8, 0}, {3, 0x2ac, 1}};
inline constexpr Vsh kV_ps_ec65ab85[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_ec65ab85[] = {{2, 0x30, 1, 0xb0, 2}, {2, 0x50, 1, 0x160, 2}, {2, 0x10, 1, 0xb0, 2}};
// PS ffbad51ea327aa8c
inline constexpr Ptr kP_ps_ffbad51e[] = {{0, 0x8}, {0, 0x28}, {0, 0x18}};
inline constexpr Dato kD_ps_ffbad51e[] = {{1, 0x2d0, 0}, {1, 0x2d4, 1}, {3, 0x20, 2}, {3, 0x24, 3}, {1, 0x2d8, 4}, {3, 0x10, 5}, {1, 0x2a8, 6}, {1, 0x2ac, 7}};
inline constexpr Vsh kV_ps_ffbad51e[] = {{0, 0, 0, 0, 0, 0, 0, 0}};
inline constexpr Tsh kT_ps_ffbad51e[] = {{3, 0x70, 2, 0x160, 2}, {3, 0x50, 2, 0xb0, 2}, {3, 0x30, 2, 0xb0, 2}};
// VS 02141df2d7095667
inline constexpr Ptr kP_vs_02141df2[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_02141df2[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}};
inline constexpr Vsh kV_vs_02141df2[] = {{1, 0x10, 1, 1, 31, 100, 0, 255}, {2, 0x10, 0, 0, 56, 0, 1, 0}, {3, 0x80, 0, 0, 60, 0, 1, 1}, {3, 0x10, 0, 0, 64, 0, 1, 2}, {3, 0x40, 0, 0, 68, 0, 1, 3}};
inline constexpr Tsh kT_vs_02141df2[] = {{0, 0, 0, 0, 0}};
// VS 050c22b24fb78c6a
inline constexpr Ptr kP_vs_050c22b2[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_050c22b2[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}};
inline constexpr Vsh kV_vs_050c22b2[] = {{1, 0x10, 1, 1, 31, 100, 0, 255}, {2, 0x10, 0, 0, 56, 0, 1, 0}, {3, 0x80, 0, 0, 60, 0, 1, 1}, {3, 0x10, 0, 0, 64, 0, 1, 2}, {3, 0x90, 0, 0, 68, 0, 1, 3}, {3, 0x50, 0, 0, 72, 0, 1, 4}, {3, 0x40, 0, 0, 76, 0, 1, 5}};
inline constexpr Tsh kT_vs_050c22b2[] = {{0, 0, 0, 0, 0}};
// VS 0bca5951d8a47f0c
inline constexpr Ptr kP_vs_0bca5951[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_0bca5951[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}};
inline constexpr Vsh kV_vs_0bca5951[] = {{1, 0x10, 1, 1, 31, 100, 0, 255}, {2, 0x10, 0, 0, 56, 0, 1, 0}, {3, 0x80, 0, 0, 60, 0, 1, 1}, {3, 0xa0, 0, 0, 64, 0, 1, 2}, {3, 0x10, 0, 0, 68, 0, 1, 3}, {3, 0x40, 0, 0, 72, 0, 1, 4}};
inline constexpr Tsh kT_vs_0bca5951[] = {{0, 0, 0, 0, 0}};
// VS 1ce3a015332382b6
inline constexpr Ptr kP_vs_1ce3a015[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_1ce3a015[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}};
inline constexpr Vsh kV_vs_1ce3a015[] = {{1, 0x10, 1, 1, 31, 100, 0, 255}, {2, 0x10, 0, 0, 56, 0, 1, 0}, {3, 0x80, 0, 0, 60, 0, 1, 1}, {3, 0x10, 0, 0, 64, 0, 1, 2}, {3, 0x40, 0, 0, 68, 0, 1, 3}};
inline constexpr Tsh kT_vs_1ce3a015[] = {{0, 0, 0, 0, 0}};
// VS 247091cbd6abf5ac
inline constexpr Ptr kP_vs_247091cb[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_247091cb[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_247091cb[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0x90, 0, 0, 72, 0, 1, 3}, {3, 0x40, 0, 0, 76, 0, 1, 4}};
inline constexpr Tsh kT_vs_247091cb[] = {{0, 0, 0, 0, 0}};
// VS 3bde440878f2ad60
inline constexpr Ptr kP_vs_3bde4408[] = {{0, 0x8}, {0, 0x0}, {0, 0x10}, {0, 0x20}};
inline constexpr Dato kD_vs_3bde4408[] = {{4, 0x0, 0}, {1, 0xc0, 1}, {1, 0xc4, 2}, {1, 0xc8, 3}, {1, 0xcc, 4}, {1, 0xd0, 5}, {1, 0xd4, 6}, {1, 0xd8, 7}, {1, 0xdc, 8}, {1, 0xe0, 9}, {1, 0xe4, 10}, {1, 0xe8, 11}, {1, 0xec, 12}, {1, 0xf0, 13}, {1, 0xf4, 14}, {1, 0xf8, 15}, {1, 0xfc, 16}, {1, 0x140, 17}, {1, 0x144, 18}, {1, 0x148, 19}, {1, 0x14c, 20}, {1, 0x150, 21}, {1, 0x154, 22}, {1, 0x158, 23}, {1, 0x15c, 24}, {1, 0x170, 25}, {1, 0x174, 26}, {1, 0x178, 27}, {1, 0x17c, 28}, {1, 0x1c0, 29}, {1, 0x1c4, 30}, {1, 0x2d0, 31}, {1, 0x2d4, 32}, {1, 0x2d8, 33}};
inline constexpr Vsh kV_vs_3bde4408[] = {{1, 0xc50, 0, 0, 60, 12, 0, 0}, {2, 0x0, 0, 0, 64, 0, 1, 1}, {2, 0x80, 0, 0, 68, 0, 1, 2}, {2, 0x10, 0, 0, 72, 0, 1, 3}, {2, 0x40, 0, 0, 76, 0, 1, 4}, {2, 0x30, 0, 0, 80, 0, 1, 5}, {3, 0x10, 1, 1, 34, 100, 0, 255}, {4, 0x10, 0, 0, 84, 0, 1, 6}};
inline constexpr Tsh kT_vs_3bde4408[] = {{0, 0, 0, 0, 0}};
// VS 3c6eb0639ace5768
inline constexpr Ptr kP_vs_3c6eb063[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_3c6eb063[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}};
inline constexpr Vsh kV_vs_3c6eb063[] = {{1, 0x10, 1, 1, 31, 100, 0, 255}, {2, 0x10, 0, 0, 56, 0, 1, 0}, {3, 0x80, 0, 0, 60, 0, 1, 1}, {3, 0x10, 0, 0, 64, 0, 1, 2}, {3, 0x90, 0, 0, 68, 0, 1, 3}, {3, 0xa0, 0, 0, 72, 0, 1, 4}, {3, 0x40, 0, 0, 76, 0, 1, 5}};
inline constexpr Tsh kT_vs_3c6eb063[] = {{0, 0, 0, 0, 0}};
// VS 3d54893fd90d18ee
inline constexpr Ptr kP_vs_3d54893f[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_3d54893f[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_3d54893f[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0xa0, 0, 0, 72, 0, 1, 3}, {3, 0x40, 0, 0, 76, 0, 1, 4}};
inline constexpr Tsh kT_vs_3d54893f[] = {{0, 0, 0, 0, 0}};
// VS 4181a264bc79e571
inline constexpr Ptr kP_vs_4181a264[] = {{0, 0x0}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_vs_4181a264[] = {{3, 0xc0, 0}, {3, 0xc4, 1}, {3, 0xc8, 2}, {3, 0xcc, 3}, {3, 0xd0, 4}, {3, 0xd4, 5}, {3, 0xd8, 6}, {3, 0xdc, 7}, {3, 0xe0, 8}, {3, 0xe4, 9}, {3, 0xe8, 10}, {3, 0xec, 11}, {3, 0xf0, 12}, {3, 0xf4, 13}, {3, 0xf8, 14}, {3, 0xfc, 15}, {3, 0x140, 16}, {3, 0x144, 17}, {3, 0x148, 18}, {3, 0x14c, 19}, {3, 0x150, 20}, {3, 0x154, 21}, {3, 0x158, 22}, {3, 0x15c, 23}, {3, 0x170, 24}, {3, 0x174, 25}, {3, 0x178, 26}, {3, 0x17c, 27}, {3, 0x2d0, 28}, {3, 0x2d4, 29}, {3, 0x2d8, 30}, {3, 0x1c0, 31}, {3, 0x1c4, 32}};
inline constexpr Vsh kV_vs_4181a264[] = {{1, 0x20, 0, 0, 48, 0, 1, 0}, {2, 0x10, 1, 1, 33, 48, 0, 255}, {1, 0x10, 0, 0, 52, 0, 1, 1}, {1, 0x80, 0, 0, 56, 0, 1, 2}, {1, 0x40, 0, 0, 60, 0, 1, 3}};
inline constexpr Tsh kT_vs_4181a264[] = {{0, 0, 0, 0, 0}};
// VS 560fab281faf231e
inline constexpr Ptr kP_vs_560fab28[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_560fab28[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_560fab28[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0x90, 0, 0, 72, 0, 1, 3}, {3, 0x50, 0, 0, 76, 0, 1, 4}, {3, 0x40, 0, 0, 80, 0, 1, 5}};
inline constexpr Tsh kT_vs_560fab28[] = {{0, 0, 0, 0, 0}};
// VS 6155fbf8b60e3f9a
inline constexpr Ptr kP_vs_6155fbf8[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_6155fbf8[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_6155fbf8[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0x30, 0, 0, 72, 0, 1, 3}, {3, 0x40, 0, 0, 76, 0, 1, 4}};
inline constexpr Tsh kT_vs_6155fbf8[] = {{0, 0, 0, 0, 0}};
// VS 650171125f72a8b8
inline constexpr Ptr kP_vs_65017112[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_65017112[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}};
inline constexpr Vsh kV_vs_65017112[] = {{1, 0x10, 1, 1, 31, 100, 0, 255}, {2, 0x10, 0, 0, 56, 0, 1, 0}, {3, 0x80, 0, 0, 60, 0, 1, 1}, {3, 0x10, 0, 0, 64, 0, 1, 2}, {3, 0x90, 0, 0, 68, 0, 1, 3}, {3, 0x40, 0, 0, 72, 0, 1, 4}};
inline constexpr Tsh kT_vs_65017112[] = {{0, 0, 0, 0, 0}};
// VS 687892241b441c48
inline constexpr Ptr kP_vs_68789224[] = {{0, 0x0}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_vs_68789224[] = {{3, 0xc0, 0}, {3, 0xc4, 1}, {3, 0xc8, 2}, {3, 0xcc, 3}, {3, 0xd0, 4}, {3, 0xd4, 5}, {3, 0xd8, 6}, {3, 0xdc, 7}, {3, 0xe0, 8}, {3, 0xe4, 9}, {3, 0xe8, 10}, {3, 0xec, 11}, {3, 0xf0, 12}, {3, 0xf4, 13}, {3, 0xf8, 14}, {3, 0xfc, 15}, {3, 0x140, 16}, {3, 0x144, 17}, {3, 0x148, 18}, {3, 0x14c, 19}, {3, 0x150, 20}, {3, 0x154, 21}, {3, 0x158, 22}, {3, 0x15c, 23}, {3, 0x170, 24}, {3, 0x174, 25}, {3, 0x178, 26}, {3, 0x17c, 27}, {3, 0x1c0, 28}, {3, 0x1c4, 29}, {3, 0x2d0, 30}, {3, 0x2d4, 31}, {3, 0x2d8, 32}};
inline constexpr Vsh kV_vs_68789224[] = {{1, 0x80, 0, 0, 60, 0, 1, 0}, {2, 0x10, 1, 1, 33, 96, 0, 255}, {1, 0x10, 0, 0, 64, 0, 1, 1}, {1, 0x90, 0, 0, 68, 0, 1, 2}, {1, 0x40, 0, 0, 72, 0, 1, 3}};
inline constexpr Tsh kT_vs_68789224[] = {{0, 0, 0, 0, 0}};
// VS 6c30c11534c6d633
inline constexpr Ptr kP_vs_6c30c115[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_6c30c115[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_6c30c115[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x30, 0, 0, 68, 0, 1, 2}, {3, 0x10, 0, 0, 72, 0, 1, 3}, {3, 0x40, 0, 0, 76, 0, 1, 4}};
inline constexpr Tsh kT_vs_6c30c115[] = {{0, 0, 0, 0, 0}};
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
// VS 709d27950dbb8f5e
inline constexpr Ptr kP_vs_709d2795[] = {{0, 0x0}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_vs_709d2795[] = {{3, 0xc0, 0}, {3, 0xc4, 1}, {3, 0xc8, 2}, {3, 0xcc, 3}, {3, 0xd0, 4}, {3, 0xd4, 5}, {3, 0xd8, 6}, {3, 0xdc, 7}, {3, 0xe0, 8}, {3, 0xe4, 9}, {3, 0xe8, 10}, {3, 0xec, 11}, {3, 0xf0, 12}, {3, 0xf4, 13}, {3, 0xf8, 14}, {3, 0xfc, 15}, {3, 0x140, 16}, {3, 0x144, 17}, {3, 0x148, 18}, {3, 0x14c, 19}, {3, 0x150, 20}, {3, 0x154, 21}, {3, 0x158, 22}, {3, 0x15c, 23}, {3, 0x170, 24}, {3, 0x174, 25}, {3, 0x178, 26}, {3, 0x17c, 27}, {3, 0x1c0, 28}, {3, 0x1c4, 29}, {3, 0x2d0, 30}, {3, 0x2d4, 31}, {3, 0x2d8, 32}};
inline constexpr Vsh kV_vs_709d2795[] = {{1, 0x80, 0, 0, 48, 0, 1, 0}, {2, 0x10, 1, 1, 33, 48, 0, 255}, {1, 0x10, 0, 0, 52, 0, 1, 1}, {1, 0xa0, 0, 0, 56, 0, 1, 2}, {1, 0x40, 0, 0, 60, 0, 1, 3}};
inline constexpr Tsh kT_vs_709d2795[] = {{0, 0, 0, 0, 0}};
// VS 71d8248c241bff8a
inline constexpr Ptr kP_vs_71d8248c[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_71d8248c[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_71d8248c[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0x90, 0, 0, 72, 0, 1, 3}, {3, 0x50, 0, 0, 76, 0, 1, 4}, {3, 0x40, 0, 0, 80, 0, 1, 5}};
inline constexpr Tsh kT_vs_71d8248c[] = {{0, 0, 0, 0, 0}};
// VS 7c09bd10c9429f02
inline constexpr Ptr kP_vs_7c09bd10[] = {{0, 0x8}, {0, 0x0}, {0, 0x10}, {0, 0x20}};
inline constexpr Dato kD_vs_7c09bd10[] = {{4, 0x0, 0}, {1, 0xc0, 1}, {1, 0xc4, 2}, {1, 0xc8, 3}, {1, 0xcc, 4}, {1, 0xd0, 5}, {1, 0xd4, 6}, {1, 0xd8, 7}, {1, 0xdc, 8}, {1, 0xe0, 9}, {1, 0xe4, 10}, {1, 0xe8, 11}, {1, 0xec, 12}, {1, 0xf0, 13}, {1, 0xf4, 14}, {1, 0xf8, 15}, {1, 0xfc, 16}, {1, 0x140, 17}, {1, 0x144, 18}, {1, 0x148, 19}, {1, 0x14c, 20}, {1, 0x150, 21}, {1, 0x154, 22}, {1, 0x158, 23}, {1, 0x15c, 24}, {1, 0x170, 25}, {1, 0x174, 26}, {1, 0x178, 27}, {1, 0x17c, 28}, {1, 0x1c0, 29}, {1, 0x1c4, 30}, {1, 0x2d0, 31}, {1, 0x2d4, 32}, {1, 0x2d8, 33}};
inline constexpr Vsh kV_vs_7c09bd10[] = {{1, 0xc50, 0, 0, 60, 12, 0, 0}, {2, 0x0, 0, 0, 64, 0, 1, 1}, {2, 0x80, 0, 0, 68, 0, 1, 2}, {2, 0x10, 0, 0, 72, 0, 1, 3}, {2, 0x40, 0, 0, 76, 0, 1, 4}, {3, 0x10, 1, 1, 34, 100, 0, 255}, {4, 0x10, 0, 0, 80, 0, 1, 5}};
inline constexpr Tsh kT_vs_7c09bd10[] = {{0, 0, 0, 0, 0}};
// VS 82dabad5b4c5c05f
inline constexpr Ptr kP_vs_82dabad5[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_82dabad5[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_82dabad5[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0x90, 0, 0, 72, 0, 1, 3}, {3, 0x40, 0, 0, 76, 0, 1, 4}};
inline constexpr Tsh kT_vs_82dabad5[] = {{0, 0, 0, 0, 0}};
// VS 84308d971d6208b6
inline constexpr Ptr kP_vs_84308d97[] = {{0, 0x8}, {0, 0x0}, {0, 0x10}, {0, 0x20}};
inline constexpr Dato kD_vs_84308d97[] = {{4, 0x0, 0}, {1, 0xc0, 1}, {1, 0xc4, 2}, {1, 0xc8, 3}, {1, 0xcc, 4}, {1, 0xd0, 5}, {1, 0xd4, 6}, {1, 0xd8, 7}, {1, 0xdc, 8}, {1, 0xe0, 9}, {1, 0xe4, 10}, {1, 0xe8, 11}, {1, 0xec, 12}, {1, 0xf0, 13}, {1, 0xf4, 14}, {1, 0xf8, 15}, {1, 0xfc, 16}, {1, 0x140, 17}, {1, 0x144, 18}, {1, 0x148, 19}, {1, 0x14c, 20}, {1, 0x150, 21}, {1, 0x154, 22}, {1, 0x158, 23}, {1, 0x15c, 24}, {1, 0x170, 25}, {1, 0x174, 26}, {1, 0x178, 27}, {1, 0x17c, 28}, {1, 0x1c0, 29}, {1, 0x1c4, 30}, {1, 0x2d0, 31}, {1, 0x2d4, 32}, {1, 0x2d8, 33}};
inline constexpr Vsh kV_vs_84308d97[] = {{1, 0xc50, 0, 0, 60, 12, 0, 0}, {2, 0x0, 0, 0, 64, 0, 1, 1}, {2, 0x80, 0, 0, 68, 0, 1, 2}, {2, 0x10, 0, 0, 72, 0, 1, 3}, {2, 0x40, 0, 0, 76, 0, 1, 4}, {2, 0x30, 0, 0, 80, 0, 1, 5}, {3, 0x10, 1, 1, 34, 100, 0, 255}, {4, 0x10, 0, 0, 84, 0, 1, 6}};
inline constexpr Tsh kT_vs_84308d97[] = {{0, 0, 0, 0, 0}};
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
// VS ab2ce2e6bbd6cd81
inline constexpr Ptr kP_vs_ab2ce2e6[] = {{0, 0x0}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_vs_ab2ce2e6[] = {{3, 0xc0, 0}, {3, 0xc4, 1}, {3, 0xc8, 2}, {3, 0xcc, 3}, {3, 0xd0, 4}, {3, 0xd4, 5}, {3, 0xd8, 6}, {3, 0xdc, 7}, {3, 0xe0, 8}, {3, 0xe4, 9}, {3, 0xe8, 10}, {3, 0xec, 11}, {3, 0xf0, 12}, {3, 0xf4, 13}, {3, 0xf8, 14}, {3, 0xfc, 15}, {3, 0x140, 16}, {3, 0x144, 17}, {3, 0x148, 18}, {3, 0x14c, 19}, {3, 0x150, 20}, {3, 0x154, 21}, {3, 0x158, 22}, {3, 0x15c, 23}, {3, 0x170, 24}, {3, 0x174, 25}, {3, 0x178, 26}, {3, 0x17c, 27}, {3, 0x1c0, 28}, {3, 0x1c4, 29}, {3, 0x2d0, 30}, {3, 0x2d4, 31}, {3, 0x2d8, 32}};
inline constexpr Vsh kV_vs_ab2ce2e6[] = {{1, 0x80, 0, 0, 60, 0, 1, 0}, {1, 0x10, 0, 0, 64, 0, 1, 1}, {2, 0x10, 1, 1, 33, 96, 0, 255}, {1, 0x90, 0, 0, 68, 0, 1, 2}, {1, 0xa0, 0, 0, 72, 0, 1, 3}, {1, 0x40, 0, 0, 76, 0, 1, 4}};
inline constexpr Tsh kT_vs_ab2ce2e6[] = {{0, 0, 0, 0, 0}};
// VS ae96574daf55bc14
inline constexpr Ptr kP_vs_ae96574d[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_ae96574d[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_ae96574d[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0xa0, 0, 0, 72, 0, 1, 3}, {3, 0x40, 0, 0, 76, 0, 1, 4}};
inline constexpr Tsh kT_vs_ae96574d[] = {{0, 0, 0, 0, 0}};
// VS bd5db1a6f2fda561
inline constexpr Ptr kP_vs_bd5db1a6[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_bd5db1a6[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_bd5db1a6[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0x40, 0, 0, 72, 0, 1, 3}};
inline constexpr Tsh kT_vs_bd5db1a6[] = {{0, 0, 0, 0, 0}};
// VS be23667464373085
inline constexpr Ptr kP_vs_be236674[] = {{0, 0x0}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_vs_be236674[] = {{3, 0xc0, 0}, {3, 0xc4, 1}, {3, 0xc8, 2}, {3, 0xcc, 3}, {3, 0xd0, 4}, {3, 0xd4, 5}, {3, 0xd8, 6}, {3, 0xdc, 7}, {3, 0xe0, 8}, {3, 0xe4, 9}, {3, 0xe8, 10}, {3, 0xec, 11}, {3, 0xf0, 12}, {3, 0xf4, 13}, {3, 0xf8, 14}, {3, 0xfc, 15}, {3, 0x140, 16}, {3, 0x144, 17}, {3, 0x148, 18}, {3, 0x14c, 19}, {3, 0x150, 20}, {3, 0x154, 21}, {3, 0x158, 22}, {3, 0x15c, 23}, {3, 0x170, 24}, {3, 0x174, 25}, {3, 0x178, 26}, {3, 0x17c, 27}, {3, 0x1c0, 28}, {3, 0x1c4, 29}, {3, 0x2d0, 30}, {3, 0x2d4, 31}, {3, 0x2d8, 32}};
inline constexpr Vsh kV_vs_be236674[] = {{1, 0x20, 0, 0, 60, 0, 1, 0}, {1, 0x80, 0, 0, 64, 0, 1, 1}, {2, 0x10, 1, 1, 33, 96, 0, 255}, {1, 0xa0, 0, 0, 68, 0, 1, 2}, {1, 0x10, 0, 0, 72, 0, 1, 3}, {1, 0x90, 0, 0, 76, 0, 1, 4}, {1, 0x40, 0, 0, 80, 0, 1, 5}};
inline constexpr Tsh kT_vs_be236674[] = {{0, 0, 0, 0, 0}};
// VS c0f535f576d4d500
inline constexpr Ptr kP_vs_c0f535f5[] = {{0, 0x0}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_vs_c0f535f5[] = {{3, 0x140, 0}, {3, 0x144, 1}, {3, 0x148, 2}, {3, 0x14c, 3}, {3, 0x150, 4}, {3, 0x154, 5}, {3, 0x158, 6}, {3, 0x15c, 7}, {3, 0x2d0, 8}, {3, 0x2d4, 9}, {3, 0xc0, 10}, {3, 0xc4, 11}, {3, 0xc8, 12}, {3, 0xcc, 13}, {3, 0xd0, 14}, {3, 0xd4, 15}, {3, 0xd8, 16}, {3, 0xdc, 17}, {3, 0xe0, 18}, {3, 0xe4, 19}, {3, 0xe8, 20}, {3, 0xec, 21}, {3, 0xf0, 22}, {3, 0xf4, 23}, {3, 0xf8, 24}, {3, 0xfc, 25}, {3, 0x170, 26}, {3, 0x174, 27}, {3, 0x178, 28}, {3, 0x17c, 29}, {3, 0x2d8, 30}, {3, 0x1c0, 31}, {3, 0x1c4, 32}};
inline constexpr Vsh kV_vs_c0f535f5[] = {{1, 0x20, 0, 0, 60, 0, 1, 0}, {1, 0x80, 0, 0, 64, 0, 1, 1}, {2, 0x10, 1, 1, 33, 96, 0, 255}, {1, 0x10, 0, 0, 68, 0, 1, 2}, {1, 0x90, 0, 0, 72, 0, 1, 3}, {1, 0x40, 0, 0, 76, 0, 1, 4}};
inline constexpr Tsh kT_vs_c0f535f5[] = {{0, 0, 0, 0, 0}};
// VS d9084c294d5e79cf
inline constexpr Ptr kP_vs_d9084c29[] = {{0, 0x0}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_vs_d9084c29[] = {{3, 0xc0, 0}, {3, 0xc4, 1}, {3, 0xc8, 2}, {3, 0xcc, 3}, {3, 0xd0, 4}, {3, 0xd4, 5}, {3, 0xd8, 6}, {3, 0xdc, 7}, {3, 0xe0, 8}, {3, 0xe4, 9}, {3, 0xe8, 10}, {3, 0xec, 11}, {3, 0xf0, 12}, {3, 0xf4, 13}, {3, 0xf8, 14}, {3, 0xfc, 15}, {3, 0x140, 16}, {3, 0x144, 17}, {3, 0x148, 18}, {3, 0x14c, 19}, {3, 0x150, 20}, {3, 0x154, 21}, {3, 0x158, 22}, {3, 0x15c, 23}, {3, 0x170, 24}, {3, 0x174, 25}, {3, 0x178, 26}, {3, 0x17c, 27}, {3, 0x1c0, 28}, {3, 0x1c4, 29}, {3, 0x2d0, 30}, {3, 0x2d4, 31}, {3, 0x2d8, 32}};
inline constexpr Vsh kV_vs_d9084c29[] = {{1, 0x80, 0, 0, 60, 0, 1, 0}, {2, 0x10, 1, 1, 33, 96, 0, 255}, {1, 0x10, 0, 0, 64, 0, 1, 1}, {1, 0x90, 0, 0, 68, 0, 1, 2}, {1, 0xa0, 0, 0, 72, 0, 1, 3}, {1, 0x30, 0, 0, 76, 0, 1, 4}, {1, 0x40, 0, 0, 80, 0, 1, 5}};
inline constexpr Tsh kT_vs_d9084c29[] = {{0, 0, 0, 0, 0}};
// VS d92243f496d8876c
inline constexpr Ptr kP_vs_d92243f4[] = {{0, 0x8}, {0, 0x0}, {0, 0x10}, {0, 0x20}};
inline constexpr Dato kD_vs_d92243f4[] = {{4, 0x0, 0}, {1, 0xc0, 1}, {1, 0xc4, 2}, {1, 0xc8, 3}, {1, 0xcc, 4}, {1, 0xd0, 5}, {1, 0xd4, 6}, {1, 0xd8, 7}, {1, 0xdc, 8}, {1, 0xe0, 9}, {1, 0xe4, 10}, {1, 0xe8, 11}, {1, 0xec, 12}, {1, 0xf0, 13}, {1, 0xf4, 14}, {1, 0xf8, 15}, {1, 0xfc, 16}, {1, 0x140, 17}, {1, 0x144, 18}, {1, 0x148, 19}, {1, 0x14c, 20}, {1, 0x150, 21}, {1, 0x154, 22}, {1, 0x158, 23}, {1, 0x15c, 24}, {1, 0x170, 25}, {1, 0x174, 26}, {1, 0x178, 27}, {1, 0x17c, 28}, {1, 0x1c0, 29}, {1, 0x1c4, 30}, {1, 0x2d0, 31}, {1, 0x2d4, 32}, {1, 0x2d8, 33}};
inline constexpr Vsh kV_vs_d92243f4[] = {{1, 0xc50, 0, 0, 60, 12, 0, 0}, {2, 0x0, 0, 0, 64, 0, 1, 1}, {2, 0x80, 0, 0, 68, 0, 1, 2}, {2, 0x10, 0, 0, 72, 0, 1, 3}, {2, 0x40, 0, 0, 76, 0, 1, 4}, {2, 0x50, 0, 0, 80, 0, 1, 5}, {2, 0x30, 0, 0, 84, 0, 1, 6}, {3, 0x10, 1, 1, 34, 100, 0, 255}, {4, 0x10, 0, 0, 88, 0, 1, 7}};
inline constexpr Tsh kT_vs_d92243f4[] = {{0, 0, 0, 0, 0}};
// VS ec970f9db75e0486
inline constexpr Ptr kP_vs_ec970f9d[] = {{0, 0x8}, {0, 0x0}, {0, 0x10}, {0, 0x20}};
inline constexpr Dato kD_vs_ec970f9d[] = {{4, 0x0, 0}, {1, 0xc0, 1}, {1, 0xc4, 2}, {1, 0xc8, 3}, {1, 0xcc, 4}, {1, 0xd0, 5}, {1, 0xd4, 6}, {1, 0xd8, 7}, {1, 0xdc, 8}, {1, 0xe0, 9}, {1, 0xe4, 10}, {1, 0xe8, 11}, {1, 0xec, 12}, {1, 0xf0, 13}, {1, 0xf4, 14}, {1, 0xf8, 15}, {1, 0xfc, 16}, {1, 0x140, 17}, {1, 0x144, 18}, {1, 0x148, 19}, {1, 0x14c, 20}, {1, 0x150, 21}, {1, 0x154, 22}, {1, 0x158, 23}, {1, 0x15c, 24}, {1, 0x170, 25}, {1, 0x174, 26}, {1, 0x178, 27}, {1, 0x17c, 28}, {1, 0x1c0, 29}, {1, 0x1c4, 30}, {1, 0x2d0, 31}, {1, 0x2d4, 32}, {1, 0x2d8, 33}};
inline constexpr Vsh kV_vs_ec970f9d[] = {{1, 0xc50, 0, 0, 60, 12, 0, 0}, {2, 0x0, 0, 0, 64, 0, 1, 1}, {2, 0x80, 0, 0, 68, 0, 1, 2}, {2, 0x10, 0, 0, 72, 0, 1, 3}, {2, 0x40, 0, 0, 76, 0, 1, 4}, {2, 0x30, 0, 0, 80, 0, 1, 5}, {3, 0x10, 1, 1, 34, 100, 0, 255}, {4, 0x10, 0, 0, 84, 0, 1, 6}};
inline constexpr Tsh kT_vs_ec970f9d[] = {{0, 0, 0, 0, 0}};
// VS ef0eaf0af78f902e
inline constexpr Ptr kP_vs_ef0eaf0a[] = {{0, 0x0}, {0, 0x10}, {0, 0x8}};
inline constexpr Dato kD_vs_ef0eaf0a[] = {{3, 0xc0, 0}, {3, 0xc4, 1}, {3, 0xc8, 2}, {3, 0xcc, 3}, {3, 0xd0, 4}, {3, 0xd4, 5}, {3, 0xd8, 6}, {3, 0xdc, 7}, {3, 0xe0, 8}, {3, 0xe4, 9}, {3, 0xe8, 10}, {3, 0xec, 11}, {3, 0xf0, 12}, {3, 0xf4, 13}, {3, 0xf8, 14}, {3, 0xfc, 15}, {3, 0x140, 16}, {3, 0x144, 17}, {3, 0x148, 18}, {3, 0x14c, 19}, {3, 0x150, 20}, {3, 0x154, 21}, {3, 0x158, 22}, {3, 0x15c, 23}, {3, 0x170, 24}, {3, 0x174, 25}, {3, 0x178, 26}, {3, 0x17c, 27}, {3, 0x1c0, 28}, {3, 0x1c4, 29}, {3, 0x2d0, 30}, {3, 0x2d4, 31}, {3, 0x2d8, 32}};
inline constexpr Vsh kV_vs_ef0eaf0a[] = {{1, 0x80, 0, 0, 48, 0, 1, 0}, {2, 0x10, 1, 1, 33, 48, 0, 255}, {1, 0x10, 0, 0, 52, 0, 1, 1}, {1, 0xa0, 0, 0, 56, 0, 1, 2}, {1, 0x50, 0, 0, 60, 0, 1, 3}, {1, 0x40, 0, 0, 64, 0, 1, 4}};
inline constexpr Tsh kT_vs_ef0eaf0a[] = {{0, 0, 0, 0, 0}};
// VS f19b3abebdceb91f
inline constexpr Ptr kP_vs_f19b3abe[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_f19b3abe[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}, {4, 0x2d0, 31}, {4, 0x2d4, 32}, {4, 0x2d8, 33}};
inline constexpr Vsh kV_vs_f19b3abe[] = {{1, 0x10, 1, 1, 34, 100, 0, 255}, {2, 0x10, 0, 0, 60, 0, 1, 0}, {3, 0x80, 0, 0, 64, 0, 1, 1}, {3, 0x10, 0, 0, 68, 0, 1, 2}, {3, 0x90, 0, 0, 72, 0, 1, 3}, {3, 0xa0, 0, 0, 76, 0, 1, 4}, {3, 0x40, 0, 0, 80, 0, 1, 5}};
inline constexpr Tsh kT_vs_f19b3abe[] = {{0, 0, 0, 0, 0}};
// VS f6ff8800b0cdfc76
inline constexpr Ptr kP_vs_f6ff8800[] = {{0, 0x8}, {0, 0x0}, {0, 0x10}, {0, 0x20}};
inline constexpr Dato kD_vs_f6ff8800[] = {{1, 0xc0, 0}, {1, 0xc4, 1}, {1, 0xc8, 2}, {1, 0xcc, 3}, {1, 0xd0, 4}, {1, 0xd4, 5}, {1, 0xd8, 6}, {1, 0xdc, 7}, {1, 0xe0, 8}, {1, 0xe4, 9}, {1, 0xe8, 10}, {1, 0xec, 11}, {1, 0xf0, 12}, {1, 0xf4, 13}, {1, 0xf8, 14}, {1, 0xfc, 15}, {1, 0x170, 16}, {1, 0x174, 17}, {1, 0x178, 18}, {1, 0x17c, 19}, {1, 0x140, 20}, {1, 0x144, 21}, {1, 0x148, 22}, {1, 0x14c, 23}, {1, 0x150, 24}, {1, 0x154, 25}, {1, 0x158, 26}, {1, 0x15c, 27}, {1, 0x1c0, 28}, {1, 0x1c4, 29}, {4, 0x0, 30}};
inline constexpr Vsh kV_vs_f6ff8800[] = {{1, 0xc50, 0, 0, 56, 12, 0, 0}, {2, 0x0, 0, 0, 60, 0, 1, 1}, {3, 0x10, 1, 1, 31, 100, 0, 255}, {2, 0x80, 0, 0, 64, 0, 1, 2}, {2, 0x10, 0, 0, 68, 0, 1, 3}, {2, 0x40, 0, 0, 72, 0, 1, 4}, {4, 0x10, 0, 0, 76, 0, 1, 5}};
inline constexpr Tsh kT_vs_f6ff8800[] = {{0, 0, 0, 0, 0}};
// VS fab38ae6cd9122ea
inline constexpr Ptr kP_vs_fab38ae6[] = {{0, 0x10}, {0, 0x20}, {0, 0x0}, {0, 0x8}};
inline constexpr Dato kD_vs_fab38ae6[] = {{2, 0x0, 0}, {4, 0xc0, 1}, {4, 0xc4, 2}, {4, 0xc8, 3}, {4, 0xcc, 4}, {4, 0xd0, 5}, {4, 0xd4, 6}, {4, 0xd8, 7}, {4, 0xdc, 8}, {4, 0xe0, 9}, {4, 0xe4, 10}, {4, 0xe8, 11}, {4, 0xec, 12}, {4, 0xf0, 13}, {4, 0xf4, 14}, {4, 0xf8, 15}, {4, 0xfc, 16}, {4, 0x140, 17}, {4, 0x144, 18}, {4, 0x148, 19}, {4, 0x14c, 20}, {4, 0x150, 21}, {4, 0x154, 22}, {4, 0x158, 23}, {4, 0x15c, 24}, {4, 0x170, 25}, {4, 0x174, 26}, {4, 0x178, 27}, {4, 0x17c, 28}, {4, 0x1c0, 29}, {4, 0x1c4, 30}};
inline constexpr Vsh kV_vs_fab38ae6[] = {{1, 0x10, 1, 1, 31, 100, 0, 255}, {2, 0x10, 0, 0, 56, 0, 1, 0}, {3, 0x80, 0, 0, 60, 0, 1, 1}, {3, 0x10, 0, 0, 64, 0, 1, 2}, {3, 0x90, 0, 0, 68, 0, 1, 3}, {3, 0x40, 0, 0, 72, 0, 1, 4}};
inline constexpr Tsh kT_vs_fab38ae6[] = {{0, 0, 0, 0, 0}};
#if defined(ESCENA_PURA_SPV)
#define SPV_(x) x
#define SPVB_(x) static_cast<uint32_t>(sizeof(x))
#else
#define SPV_(x) nullptr
#define SPVB_(x) 0u
#endif
inline constexpr Prog kProgs[] = {
    {0x022fef50e55ad48bull, 907, kP_ps_022fef50, 3, kD_ps_022fef50, 59, kV_ps_022fef50, 0, kT_ps_022fef50, 9, 60, 59, 0, SPV_(GPU_ESCENA_PS_022FEF50_SPV), SPVB_(GPU_ESCENA_PS_022FEF50_SPV), 0x3f}, // ps 022fef50e55ad48b
    {0x0c4ed83f78366139ull, 322, kP_ps_0c4ed83f, 3, kD_ps_0c4ed83f, 3, kV_ps_0c4ed83f, 0, kT_ps_0c4ed83f, 2, 4, 3, 0, SPV_(GPU_ESCENA_PS_0C4ED83F_SPV), SPVB_(GPU_ESCENA_PS_0C4ED83F_SPV), 0x1f}, // ps 0c4ed83f78366139
    {0x0c6fa3b2c1f412b4ull, 598, kP_ps_0c6fa3b2, 3, kD_ps_0c6fa3b2, 40, kV_ps_0c6fa3b2, 0, kT_ps_0c6fa3b2, 3, 44, 40, 0, SPV_(GPU_ESCENA_PS_0C6FA3B2_SPV), SPVB_(GPU_ESCENA_PS_0C6FA3B2_SPV), 0x3f}, // ps 0c6fa3b2c1f412b4
    {0x0cb89492df90bdb2ull, 641, kP_ps_0cb89492, 3, kD_ps_0cb89492, 18, kV_ps_0cb89492, 0, kT_ps_0cb89492, 9, 20, 18, 0, SPV_(GPU_ESCENA_PS_0CB89492_SPV), SPVB_(GPU_ESCENA_PS_0CB89492_SPV), 0x1f}, // ps 0cb89492df90bdb2
    {0x0eb99f974a2da25aull, 450, kP_ps_0eb99f97, 3, kD_ps_0eb99f97, 14, kV_ps_0eb99f97, 0, kT_ps_0eb99f97, 6, 16, 14, 0, SPV_(GPU_ESCENA_PS_0EB99F97_SPV), SPVB_(GPU_ESCENA_PS_0EB99F97_SPV), 0x3f}, // ps 0eb99f974a2da25a
    {0x0fa76dcdd446b76dull, 865, kP_ps_0fa76dcd, 3, kD_ps_0fa76dcd, 57, kV_ps_0fa76dcd, 0, kT_ps_0fa76dcd, 9, 60, 57, 0, SPV_(GPU_ESCENA_PS_0FA76DCD_SPV), SPVB_(GPU_ESCENA_PS_0FA76DCD_SPV), 0x3f}, // ps 0fa76dcdd446b76d
    {0x101cebb271aafb5aull, 802, kP_ps_101cebb2, 3, kD_ps_101cebb2, 58, kV_ps_101cebb2, 0, kT_ps_101cebb2, 10, 60, 58, 0, SPV_(GPU_ESCENA_PS_101CEBB2_SPV), SPVB_(GPU_ESCENA_PS_101CEBB2_SPV), 0x3f}, // ps 101cebb271aafb5a
    {0x113d9c41f5c91230ull, 609, kP_ps_113d9c41, 3, kD_ps_113d9c41, 18, kV_ps_113d9c41, 0, kT_ps_113d9c41, 7, 20, 18, 0, SPV_(GPU_ESCENA_PS_113D9C41_SPV), SPVB_(GPU_ESCENA_PS_113D9C41_SPV), 0x1f}, // ps 113d9c41f5c91230
    {0x16aa67b3f6be2168ull, 853, kP_ps_16aa67b3, 3, kD_ps_16aa67b3, 33, kV_ps_16aa67b3, 0, kT_ps_16aa67b3, 12, 36, 33, 0, SPV_(GPU_ESCENA_PS_16AA67B3_SPV), SPVB_(GPU_ESCENA_PS_16AA67B3_SPV), 0x1f}, // ps 16aa67b3f6be2168
    {0x184e45e3e92e6ac7ull, 990, kP_ps_184e45e3, 3, kD_ps_184e45e3, 43, kV_ps_184e45e3, 0, kT_ps_184e45e3, 13, 44, 43, 0, SPV_(GPU_ESCENA_PS_184E45E3_SPV), SPVB_(GPU_ESCENA_PS_184E45E3_SPV), 0x1f}, // ps 184e45e3e92e6ac7
    {0x18f4d81108c7d018ull, 400, kP_ps_18f4d811, 3, kD_ps_18f4d811, 16, kV_ps_18f4d811, 0, kT_ps_18f4d811, 3, 20, 16, 0, SPV_(GPU_ESCENA_PS_18F4D811_SPV), SPVB_(GPU_ESCENA_PS_18F4D811_SPV), 0x3f}, // ps 18f4d81108c7d018
    {0x1bd3f3bddd8f484eull, 764, kP_ps_1bd3f3bd, 3, kD_ps_1bd3f3bd, 58, kV_ps_1bd3f3bd, 0, kT_ps_1bd3f3bd, 13, 60, 58, 0, SPV_(GPU_ESCENA_PS_1BD3F3BD_SPV), SPVB_(GPU_ESCENA_PS_1BD3F3BD_SPV), 0x3f}, // ps 1bd3f3bddd8f484e
    {0x1c56111301df75c3ull, 689, kP_ps_1c561113, 4, kD_ps_1c561113, 37, kV_ps_1c561113, 1, kT_ps_1c561113, 5, 48, 44, 1, SPV_(GPU_ESCENA_PS_1C561113_SPV), SPVB_(GPU_ESCENA_PS_1C561113_SPV), 0x3f}, // ps 1c56111301df75c3
    {0x1f3cea5fa3e08920ull, 642, kP_ps_1f3cea5f, 4, kD_ps_1f3cea5f, 32, kV_ps_1f3cea5f, 1, kT_ps_1f3cea5f, 6, 40, 36, 1, SPV_(GPU_ESCENA_PS_1F3CEA5F_SPV), SPVB_(GPU_ESCENA_PS_1F3CEA5F_SPV), 0x3f}, // ps 1f3cea5fa3e08920
    {0x24794912975b02e5ull, 1221, kP_ps_24794912, 3, kD_ps_24794912, 110, kV_ps_24794912, 0, kT_ps_24794912, 10, 112, 110, 0, SPV_(GPU_ESCENA_PS_24794912_SPV), SPVB_(GPU_ESCENA_PS_24794912_SPV), 0x3f}, // ps 24794912975b02e5
    {0x2aeba283bac38704ull, 580, kP_ps_2aeba283, 3, kD_ps_2aeba283, 29, kV_ps_2aeba283, 0, kT_ps_2aeba283, 5, 32, 29, 0, SPV_(GPU_ESCENA_PS_2AEBA283_SPV), SPVB_(GPU_ESCENA_PS_2AEBA283_SPV), 0x3f}, // ps 2aeba283bac38704
    {0x2d6edca10f0add46ull, 345, kP_ps_2d6edca1, 3, kD_ps_2d6edca1, 2, kV_ps_2d6edca1, 0, kT_ps_2d6edca1, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_2D6EDCA1_SPV), SPVB_(GPU_ESCENA_PS_2D6EDCA1_SPV), 0x1f}, // ps 2d6edca10f0add46
    {0x2ec6fb6b79e0fd33ull, 449, kP_ps_2ec6fb6b, 4, kD_ps_2ec6fb6b, 17, kV_ps_2ec6fb6b, 1, kT_ps_2ec6fb6b, 3, 28, 24, 1, SPV_(GPU_ESCENA_PS_2EC6FB6B_SPV), SPVB_(GPU_ESCENA_PS_2EC6FB6B_SPV), 0x1f}, // ps 2ec6fb6b79e0fd33
    {0x30fdab2ffc3f5920ull, 351, kP_ps_30fdab2f, 3, kD_ps_30fdab2f, 6, kV_ps_30fdab2f, 0, kT_ps_30fdab2f, 3, 8, 6, 0, SPV_(GPU_ESCENA_PS_30FDAB2F_SPV), SPVB_(GPU_ESCENA_PS_30FDAB2F_SPV), 0x1f}, // ps 30fdab2ffc3f5920
    {0x3225f6de71cc1991ull, 335, kP_ps_3225f6de, 3, kD_ps_3225f6de, 2, kV_ps_3225f6de, 0, kT_ps_3225f6de, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_3225F6DE_SPV), SPVB_(GPU_ESCENA_PS_3225F6DE_SPV), 0x1f}, // ps 3225f6de71cc1991
    {0x3262ecb0b5cecbf6ull, 356, kP_ps_3262ecb0, 3, kD_ps_3262ecb0, 4, kV_ps_3262ecb0, 0, kT_ps_3262ecb0, 4, 8, 4, 0, SPV_(GPU_ESCENA_PS_3262ECB0_SPV), SPVB_(GPU_ESCENA_PS_3262ECB0_SPV), 0x3f}, // ps 3262ecb0b5cecbf6
    {0x334448030809eedfull, 815, kP_ps_33444803, 3, kD_ps_33444803, 54, kV_ps_33444803, 0, kT_ps_33444803, 8, 56, 54, 0, SPV_(GPU_ESCENA_PS_33444803_SPV), SPVB_(GPU_ESCENA_PS_33444803_SPV), 0x3f}, // ps 334448030809eedf
    {0x339fb3e23b7f47c9ull, 317, kP_ps_339fb3e2, 3, kD_ps_339fb3e2, 2, kV_ps_339fb3e2, 0, kT_ps_339fb3e2, 2, 4, 2, 0, SPV_(GPU_ESCENA_PS_339FB3E2_SPV), SPVB_(GPU_ESCENA_PS_339FB3E2_SPV), 0x1f}, // ps 339fb3e23b7f47c9
    {0x35aa8b863dbcae32ull, 623, kP_ps_35aa8b86, 3, kD_ps_35aa8b86, 40, kV_ps_35aa8b86, 0, kT_ps_35aa8b86, 12, 44, 40, 0, SPV_(GPU_ESCENA_PS_35AA8B86_SPV), SPVB_(GPU_ESCENA_PS_35AA8B86_SPV), 0x3f}, // ps 35aa8b863dbcae32
    {0x3ab9aab6c6e453a8ull, 567, kP_ps_3ab9aab6, 4, kD_ps_3ab9aab6, 26, kV_ps_3ab9aab6, 1, kT_ps_3ab9aab6, 11, 60, 58, 0, SPV_(GPU_ESCENA_PS_3AB9AAB6_SPV), SPVB_(GPU_ESCENA_PS_3AB9AAB6_SPV), 0x3f}, // ps 3ab9aab6c6e453a8
    {0x3fa7a31c4ecd9f62ull, 898, kP_ps_3fa7a31c, 3, kD_ps_3fa7a31c, 57, kV_ps_3fa7a31c, 0, kT_ps_3fa7a31c, 9, 60, 57, 0, SPV_(GPU_ESCENA_PS_3FA7A31C_SPV), SPVB_(GPU_ESCENA_PS_3FA7A31C_SPV), 0x3f}, // ps 3fa7a31c4ecd9f62
    {0x43169f2c2550ccd7ull, 438, kP_ps_43169f2c, 4, kD_ps_43169f2c, 17, kV_ps_43169f2c, 1, kT_ps_43169f2c, 3, 28, 24, 1, SPV_(GPU_ESCENA_PS_43169F2C_SPV), SPVB_(GPU_ESCENA_PS_43169F2C_SPV), 0x1f}, // ps 43169f2c2550ccd7
    {0x479feb8210f1c377ull, 574, kP_ps_479feb82, 3, kD_ps_479feb82, 34, kV_ps_479feb82, 0, kT_ps_479feb82, 5, 36, 34, 0, SPV_(GPU_ESCENA_PS_479FEB82_SPV), SPVB_(GPU_ESCENA_PS_479FEB82_SPV), 0x3f}, // ps 479feb8210f1c377
    {0x4961813ef7eac284ull, 938, kP_ps_4961813e, 3, kD_ps_4961813e, 60, kV_ps_4961813e, 0, kT_ps_4961813e, 10, 64, 60, 0, SPV_(GPU_ESCENA_PS_4961813E_SPV), SPVB_(GPU_ESCENA_PS_4961813E_SPV), 0x3f}, // ps 4961813ef7eac284
    {0x4b763fb69c05e319ull, 595, kP_ps_4b763fb6, 3, kD_ps_4b763fb6, 38, kV_ps_4b763fb6, 0, kT_ps_4b763fb6, 5, 40, 38, 0, SPV_(GPU_ESCENA_PS_4B763FB6_SPV), SPVB_(GPU_ESCENA_PS_4B763FB6_SPV), 0x3f}, // ps 4b763fb69c05e319
    {0x4ecdc9e367e9a07aull, 340, kP_ps_4ecdc9e3, 4, kD_ps_4ecdc9e3, 6, kV_ps_4ecdc9e3, 1, kT_ps_4ecdc9e3, 3, 16, 12, 1, SPV_(GPU_ESCENA_PS_4ECDC9E3_SPV), SPVB_(GPU_ESCENA_PS_4ECDC9E3_SPV), 0x1f}, // ps 4ecdc9e367e9a07a
    {0x537c5d761c203972ull, 894, kP_ps_537c5d76, 3, kD_ps_537c5d76, 60, kV_ps_537c5d76, 0, kT_ps_537c5d76, 9, 64, 60, 0, SPV_(GPU_ESCENA_PS_537C5D76_SPV), SPVB_(GPU_ESCENA_PS_537C5D76_SPV), 0x3f}, // ps 537c5d761c203972
    {0x5906ba4566e7bc03ull, 821, kP_ps_5906ba45, 3, kD_ps_5906ba45, 55, kV_ps_5906ba45, 0, kT_ps_5906ba45, 9, 56, 55, 0, SPV_(GPU_ESCENA_PS_5906BA45_SPV), SPVB_(GPU_ESCENA_PS_5906BA45_SPV), 0x3f}, // ps 5906ba4566e7bc03
    {0x5a3a134f0603384dull, 694, kP_ps_5a3a134f, 3, kD_ps_5a3a134f, 43, kV_ps_5a3a134f, 0, kT_ps_5a3a134f, 7, 44, 43, 0, SPV_(GPU_ESCENA_PS_5A3A134F_SPV), SPVB_(GPU_ESCENA_PS_5A3A134F_SPV), 0x3f}, // ps 5a3a134f0603384d
    {0x5ce352f6230a9c09ull, 932, kP_ps_5ce352f6, 3, kD_ps_5ce352f6, 62, kV_ps_5ce352f6, 0, kT_ps_5ce352f6, 10, 64, 62, 0, SPV_(GPU_ESCENA_PS_5CE352F6_SPV), SPVB_(GPU_ESCENA_PS_5CE352F6_SPV), 0x3f}, // ps 5ce352f6230a9c09
    {0x5d8eb752206f6fbdull, 647, kP_ps_5d8eb752, 4, kD_ps_5d8eb752, 33, kV_ps_5d8eb752, 1, kT_ps_5d8eb752, 12, 68, 65, 0, SPV_(GPU_ESCENA_PS_5D8EB752_SPV), SPVB_(GPU_ESCENA_PS_5D8EB752_SPV), 0x3f}, // ps 5d8eb752206f6fbd
    {0x5e60be4edcf58ef6ull, 539, kP_ps_5e60be4e, 3, kD_ps_5e60be4e, 25, kV_ps_5e60be4e, 0, kT_ps_5e60be4e, 5, 28, 25, 0, SPV_(GPU_ESCENA_PS_5E60BE4E_SPV), SPVB_(GPU_ESCENA_PS_5E60BE4E_SPV), 0x3f}, // ps 5e60be4edcf58ef6
    {0x5f783ab301a3fbcfull, 754, kP_ps_5f783ab3, 3, kD_ps_5f783ab3, 20, kV_ps_5f783ab3, 0, kT_ps_5f783ab3, 11, 24, 20, 0, SPV_(GPU_ESCENA_PS_5F783AB3_SPV), SPVB_(GPU_ESCENA_PS_5F783AB3_SPV), 0x1f}, // ps 5f783ab301a3fbcf
    {0x6149f4b7d4592cfeull, 364, kP_ps_6149f4b7, 3, kD_ps_6149f4b7, 4, kV_ps_6149f4b7, 0, kT_ps_6149f4b7, 5, 8, 4, 0, SPV_(GPU_ESCENA_PS_6149F4B7_SPV), SPVB_(GPU_ESCENA_PS_6149F4B7_SPV), 0x3f}, // ps 6149f4b7d4592cfe
    {0x624cb8b59c63953bull, 546, kP_ps_624cb8b5, 3, kD_ps_624cb8b5, 33, kV_ps_624cb8b5, 0, kT_ps_624cb8b5, 3, 36, 33, 0, SPV_(GPU_ESCENA_PS_624CB8B5_SPV), SPVB_(GPU_ESCENA_PS_624CB8B5_SPV), 0x3f}, // ps 624cb8b59c63953b
    {0x63c585b3e739c989ull, 743, kP_ps_63c585b3, 3, kD_ps_63c585b3, 51, kV_ps_63c585b3, 0, kT_ps_63c585b3, 12, 52, 51, 0, SPV_(GPU_ESCENA_PS_63C585B3_SPV), SPVB_(GPU_ESCENA_PS_63C585B3_SPV), 0x3f}, // ps 63c585b3e739c989
    {0x653a4617bbef3587ull, 694, kP_ps_653a4617, 3, kD_ps_653a4617, 43, kV_ps_653a4617, 0, kT_ps_653a4617, 7, 44, 43, 0, SPV_(GPU_ESCENA_PS_653A4617_SPV), SPVB_(GPU_ESCENA_PS_653A4617_SPV), 0x3f}, // ps 653a4617bbef3587
    {0x66f1a46c0bb360a0ull, 815, kP_ps_66f1a46c, 3, kD_ps_66f1a46c, 54, kV_ps_66f1a46c, 0, kT_ps_66f1a46c, 8, 56, 54, 0, SPV_(GPU_ESCENA_PS_66F1A46C_SPV), SPVB_(GPU_ESCENA_PS_66F1A46C_SPV), 0x3f}, // ps 66f1a46c0bb360a0
    {0x693771979822e702ull, 644, kP_ps_69377197, 4, kD_ps_69377197, 32, kV_ps_69377197, 1, kT_ps_69377197, 12, 68, 64, 0, SPV_(GPU_ESCENA_PS_69377197_SPV), SPVB_(GPU_ESCENA_PS_69377197_SPV), 0x3f}, // ps 693771979822e702
    {0x6d38616b0836b0e0ull, 340, kP_ps_6d38616b, 3, kD_ps_6d38616b, 2, kV_ps_6d38616b, 0, kT_ps_6d38616b, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_6D38616B_SPV), SPVB_(GPU_ESCENA_PS_6D38616B_SPV), 0x1f}, // ps 6d38616b0836b0e0
    {0x6e9b9bdf94525063ull, 1155, kP_ps_6e9b9bdf, 3, kD_ps_6e9b9bdf, 57, kV_ps_6e9b9bdf, 0, kT_ps_6e9b9bdf, 14, 60, 57, 0, SPV_(GPU_ESCENA_PS_6E9B9BDF_SPV), SPVB_(GPU_ESCENA_PS_6E9B9BDF_SPV), 0x1f}, // ps 6e9b9bdf94525063
    {0x7060f8c0688bc6cdull, 568, kP_ps_7060f8c0, 4, kD_ps_7060f8c0, 26, kV_ps_7060f8c0, 1, kT_ps_7060f8c0, 12, 60, 58, 0, SPV_(GPU_ESCENA_PS_7060F8C0_SPV), SPVB_(GPU_ESCENA_PS_7060F8C0_SPV), 0x3f}, // ps 7060f8c0688bc6cd
    {0x7750b0ace46d81e3ull, 496, kP_ps_7750b0ac, 3, kD_ps_7750b0ac, 19, kV_ps_7750b0ac, 0, kT_ps_7750b0ac, 4, 20, 19, 0, SPV_(GPU_ESCENA_PS_7750B0AC_SPV), SPVB_(GPU_ESCENA_PS_7750B0AC_SPV), 0x1f}, // ps 7750b0ace46d81e3
    {0x7811cd55ff656e70ull, 529, kP_ps_7811cd55, 3, kD_ps_7811cd55, 31, kV_ps_7811cd55, 0, kT_ps_7811cd55, 5, 32, 31, 0, SPV_(GPU_ESCENA_PS_7811CD55_SPV), SPVB_(GPU_ESCENA_PS_7811CD55_SPV), 0x3f}, // ps 7811cd55ff656e70
    {0x78a2a08b044c7d8aull, 634, kP_ps_78a2a08b, 3, kD_ps_78a2a08b, 33, kV_ps_78a2a08b, 0, kT_ps_78a2a08b, 8, 36, 33, 0, SPV_(GPU_ESCENA_PS_78A2A08B_SPV), SPVB_(GPU_ESCENA_PS_78A2A08B_SPV), 0x3f}, // ps 78a2a08b044c7d8a
    {0x7f471ab792dae9caull, 633, kP_ps_7f471ab7, 3, kD_ps_7f471ab7, 36, kV_ps_7f471ab7, 0, kT_ps_7f471ab7, 7, 40, 36, 0, SPV_(GPU_ESCENA_PS_7F471AB7_SPV), SPVB_(GPU_ESCENA_PS_7F471AB7_SPV), 0x3f}, // ps 7f471ab792dae9ca
    {0x7f78ca292b70a29cull, 725, kP_ps_7f78ca29, 3, kD_ps_7f78ca29, 51, kV_ps_7f78ca29, 0, kT_ps_7f78ca29, 11, 52, 51, 0, SPV_(GPU_ESCENA_PS_7F78CA29_SPV), SPVB_(GPU_ESCENA_PS_7F78CA29_SPV), 0x3f}, // ps 7f78ca292b70a29c
    {0x8027de8779211db4ull, 554, kP_ps_8027de87, 3, kD_ps_8027de87, 33, kV_ps_8027de87, 0, kT_ps_8027de87, 5, 36, 33, 0, SPV_(GPU_ESCENA_PS_8027DE87_SPV), SPVB_(GPU_ESCENA_PS_8027DE87_SPV), 0x3f}, // ps 8027de8779211db4
    {0x81e7fa2d8b2d5cc3ull, 573, kP_ps_81e7fa2d, 4, kD_ps_81e7fa2d, 26, kV_ps_81e7fa2d, 1, kT_ps_81e7fa2d, 12, 60, 58, 0, SPV_(GPU_ESCENA_PS_81E7FA2D_SPV), SPVB_(GPU_ESCENA_PS_81E7FA2D_SPV), 0x3f}, // ps 81e7fa2d8b2d5cc3
    {0x8a91c79862ab7cf9ull, 887, kP_ps_8a91c798, 3, kD_ps_8a91c798, 57, kV_ps_8a91c798, 0, kT_ps_8a91c798, 9, 60, 57, 0, SPV_(GPU_ESCENA_PS_8A91C798_SPV), SPVB_(GPU_ESCENA_PS_8A91C798_SPV), 0x3f}, // ps 8a91c79862ab7cf9
    {0x8c1465c85a4e7707ull, 400, kP_ps_8c1465c8, 3, kD_ps_8c1465c8, 9, kV_ps_8c1465c8, 0, kT_ps_8c1465c8, 3, 12, 9, 0, SPV_(GPU_ESCENA_PS_8C1465C8_SPV), SPVB_(GPU_ESCENA_PS_8C1465C8_SPV), 0x1f}, // ps 8c1465c85a4e7707
    {0x8c3b18ff89876b38ull, 333, kP_ps_8c3b18ff, 3, kD_ps_8c3b18ff, 5, kV_ps_8c3b18ff, 0, kT_ps_8c3b18ff, 3, 8, 5, 0, SPV_(GPU_ESCENA_PS_8C3B18FF_SPV), SPVB_(GPU_ESCENA_PS_8C3B18FF_SPV), 0x1f}, // ps 8c3b18ff89876b38
    {0x8cf9ce26d7042fcaull, 675, kP_ps_8cf9ce26, 3, kD_ps_8cf9ce26, 38, kV_ps_8cf9ce26, 0, kT_ps_8cf9ce26, 7, 40, 38, 0, SPV_(GPU_ESCENA_PS_8CF9CE26_SPV), SPVB_(GPU_ESCENA_PS_8CF9CE26_SPV), 0x3f}, // ps 8cf9ce26d7042fca
    {0x92b663c0e5fd53f8ull, 646, kP_ps_92b663c0, 3, kD_ps_92b663c0, 35, kV_ps_92b663c0, 0, kT_ps_92b663c0, 8, 36, 35, 0, SPV_(GPU_ESCENA_PS_92B663C0_SPV), SPVB_(GPU_ESCENA_PS_92B663C0_SPV), 0x3f}, // ps 92b663c0e5fd53f8
    {0x97ff5cd58c1114e1ull, 335, kP_ps_97ff5cd5, 3, kD_ps_97ff5cd5, 2, kV_ps_97ff5cd5, 0, kT_ps_97ff5cd5, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_97FF5CD5_SPV), SPVB_(GPU_ESCENA_PS_97FF5CD5_SPV), 0x1f}, // ps 97ff5cd58c1114e1
    {0x9b2a02de28b618dfull, 1008, kP_ps_9b2a02de, 3, kD_ps_9b2a02de, 69, kV_ps_9b2a02de, 0, kT_ps_9b2a02de, 10, 72, 69, 0, SPV_(GPU_ESCENA_PS_9B2A02DE_SPV), SPVB_(GPU_ESCENA_PS_9B2A02DE_SPV), 0x3f}, // ps 9b2a02de28b618df
    {0x9cb2f0666bb11bc3ull, 580, kP_ps_9cb2f066, 4, kD_ps_9cb2f066, 29, kV_ps_9cb2f066, 1, kT_ps_9cb2f066, 12, 64, 61, 0, SPV_(GPU_ESCENA_PS_9CB2F066_SPV), SPVB_(GPU_ESCENA_PS_9CB2F066_SPV), 0x3f}, // ps 9cb2f0666bb11bc3
    {0x9cec60315478b655ull, 578, kP_ps_9cec6031, 4, kD_ps_9cec6031, 26, kV_ps_9cec6031, 1, kT_ps_9cec6031, 12, 60, 58, 0, SPV_(GPU_ESCENA_PS_9CEC6031_SPV), SPVB_(GPU_ESCENA_PS_9CEC6031_SPV), 0x3f}, // ps 9cec60315478b655
    {0xa0e0c6606da95f57ull, 869, kP_ps_a0e0c660, 3, kD_ps_a0e0c660, 65, kV_ps_a0e0c660, 0, kT_ps_a0e0c660, 10, 68, 65, 0, SPV_(GPU_ESCENA_PS_A0E0C660_SPV), SPVB_(GPU_ESCENA_PS_A0E0C660_SPV), 0x3f}, // ps a0e0c6606da95f57
    {0xa117a07b1ea0c651ull, 587, kP_ps_a117a07b, 4, kD_ps_a117a07b, 26, kV_ps_a117a07b, 1, kT_ps_a117a07b, 12, 60, 58, 0, SPV_(GPU_ESCENA_PS_A117A07B_SPV), SPVB_(GPU_ESCENA_PS_A117A07B_SPV), 0x3f}, // ps a117a07b1ea0c651
    {0xa39726c3f4c44f6aull, 895, kP_ps_a39726c3, 3, kD_ps_a39726c3, 57, kV_ps_a39726c3, 0, kT_ps_a39726c3, 9, 60, 57, 0, SPV_(GPU_ESCENA_PS_A39726C3_SPV), SPVB_(GPU_ESCENA_PS_A39726C3_SPV), 0x3f}, // ps a39726c3f4c44f6a
    {0xa3ee9d644e109bd8ull, 501, kP_ps_a3ee9d64, 3, kD_ps_a3ee9d64, 17, kV_ps_a3ee9d64, 0, kT_ps_a3ee9d64, 5, 20, 17, 0, SPV_(GPU_ESCENA_PS_A3EE9D64_SPV), SPVB_(GPU_ESCENA_PS_A3EE9D64_SPV), 0x1f}, // ps a3ee9d644e109bd8
    {0xa459a5082d2a8df8ull, 887, kP_ps_a459a508, 3, kD_ps_a459a508, 57, kV_ps_a459a508, 0, kT_ps_a459a508, 9, 60, 57, 0, SPV_(GPU_ESCENA_PS_A459A508_SPV), SPVB_(GPU_ESCENA_PS_A459A508_SPV), 0x3f}, // ps a459a5082d2a8df8
    {0xa7aa417bbee55ea8ull, 982, kP_ps_a7aa417b, 3, kD_ps_a7aa417b, 45, kV_ps_a7aa417b, 0, kT_ps_a7aa417b, 10, 48, 45, 0, SPV_(GPU_ESCENA_PS_A7AA417B_SPV), SPVB_(GPU_ESCENA_PS_A7AA417B_SPV), 0x1f}, // ps a7aa417bbee55ea8
    {0xa8484c5cb70b9ac3ull, 595, kP_ps_a8484c5c, 3, kD_ps_a8484c5c, 34, kV_ps_a8484c5c, 0, kT_ps_a8484c5c, 7, 36, 34, 0, SPV_(GPU_ESCENA_PS_A8484C5C_SPV), SPVB_(GPU_ESCENA_PS_A8484C5C_SPV), 0x3f}, // ps a8484c5cb70b9ac3
    {0xa8e4594efb9fe991ull, 705, kP_ps_a8e4594e, 3, kD_ps_a8e4594e, 51, kV_ps_a8e4594e, 0, kT_ps_a8e4594e, 11, 52, 51, 0, SPV_(GPU_ESCENA_PS_A8E4594E_SPV), SPVB_(GPU_ESCENA_PS_A8E4594E_SPV), 0x3f}, // ps a8e4594efb9fe991
    {0xaa6b374ea5200de5ull, 822, kP_ps_aa6b374e, 3, kD_ps_aa6b374e, 48, kV_ps_aa6b374e, 0, kT_ps_aa6b374e, 9, 52, 48, 0, SPV_(GPU_ESCENA_PS_AA6B374E_SPV), SPVB_(GPU_ESCENA_PS_AA6B374E_SPV), 0x3f}, // ps aa6b374ea5200de5
    {0xaf25c5828c0c9545ull, 1221, kP_ps_af25c582, 3, kD_ps_af25c582, 110, kV_ps_af25c582, 0, kT_ps_af25c582, 10, 112, 110, 0, SPV_(GPU_ESCENA_PS_AF25C582_SPV), SPVB_(GPU_ESCENA_PS_AF25C582_SPV), 0x3f}, // ps af25c5828c0c9545
    {0xaf91c3027c8274c0ull, 485, kP_ps_af91c302, 3, kD_ps_af91c302, 15, kV_ps_af91c302, 0, kT_ps_af91c302, 2, 16, 15, 0, SPV_(GPU_ESCENA_PS_AF91C302_SPV), SPVB_(GPU_ESCENA_PS_AF91C302_SPV), 0x1f}, // ps af91c3027c8274c0
    {0xb0e40dae1aa29344ull, 827, kP_ps_b0e40dae, 3, kD_ps_b0e40dae, 38, kV_ps_b0e40dae, 0, kT_ps_b0e40dae, 12, 40, 38, 0, SPV_(GPU_ESCENA_PS_B0E40DAE_SPV), SPVB_(GPU_ESCENA_PS_B0E40DAE_SPV), 0x1f}, // ps b0e40dae1aa29344
    {0xb1ece3612feb0188ull, 323, kP_ps_b1ece361, 3, kD_ps_b1ece361, 3, kV_ps_b1ece361, 0, kT_ps_b1ece361, 2, 4, 3, 0, SPV_(GPU_ESCENA_PS_B1ECE361_SPV), SPVB_(GPU_ESCENA_PS_B1ECE361_SPV), 0x1f}, // ps b1ece3612feb0188
    {0xb4dfa3ee6cfb710dull, 830, kP_ps_b4dfa3ee, 3, kD_ps_b4dfa3ee, 50, kV_ps_b4dfa3ee, 0, kT_ps_b4dfa3ee, 9, 52, 50, 0, SPV_(GPU_ESCENA_PS_B4DFA3EE_SPV), SPVB_(GPU_ESCENA_PS_B4DFA3EE_SPV), 0x3f}, // ps b4dfa3ee6cfb710d
    {0xb5d856ab6804285bull, 337, kP_ps_b5d856ab, 3, kD_ps_b5d856ab, 5, kV_ps_b5d856ab, 0, kT_ps_b5d856ab, 3, 8, 5, 0, SPV_(GPU_ESCENA_PS_B5D856AB_SPV), SPVB_(GPU_ESCENA_PS_B5D856AB_SPV), 0x1f}, // ps b5d856ab6804285b
    {0xb718631cb67942feull, 888, kP_ps_b718631c, 3, kD_ps_b718631c, 55, kV_ps_b718631c, 0, kT_ps_b718631c, 10, 56, 55, 0, SPV_(GPU_ESCENA_PS_B718631C_SPV), SPVB_(GPU_ESCENA_PS_B718631C_SPV), 0x3f}, // ps b718631cb67942fe
    {0xb7248bb99186a495ull, 590, kP_ps_b7248bb9, 3, kD_ps_b7248bb9, 29, kV_ps_b7248bb9, 0, kT_ps_b7248bb9, 7, 32, 29, 0, SPV_(GPU_ESCENA_PS_B7248BB9_SPV), SPVB_(GPU_ESCENA_PS_B7248BB9_SPV), 0x3f}, // ps b7248bb99186a495
    {0xbb485db62595e4d7ull, 844, kP_ps_bb485db6, 3, kD_ps_bb485db6, 44, kV_ps_bb485db6, 0, kT_ps_bb485db6, 5, 48, 44, 0, SPV_(GPU_ESCENA_PS_BB485DB6_SPV), SPVB_(GPU_ESCENA_PS_BB485DB6_SPV), 0x3f}, // ps bb485db62595e4d7
    {0xbdbb42aa8adcf8b3ull, 334, kP_ps_bdbb42aa, 3, kD_ps_bdbb42aa, 2, kV_ps_bdbb42aa, 0, kT_ps_bdbb42aa, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_BDBB42AA_SPV), SPVB_(GPU_ESCENA_PS_BDBB42AA_SPV), 0x1f}, // ps bdbb42aa8adcf8b3
    {0xbe19ab578e431d63ull, 587, kP_ps_be19ab57, 4, kD_ps_be19ab57, 26, kV_ps_be19ab57, 1, kT_ps_be19ab57, 12, 60, 58, 0, SPV_(GPU_ESCENA_PS_BE19AB57_SPV), SPVB_(GPU_ESCENA_PS_BE19AB57_SPV), 0x3f}, // ps be19ab578e431d63
    {0xbefcd0c98a006ddaull, 327, kP_ps_befcd0c9, 3, kD_ps_befcd0c9, 2, kV_ps_befcd0c9, 0, kT_ps_befcd0c9, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_BEFCD0C9_SPV), SPVB_(GPU_ESCENA_PS_BEFCD0C9_SPV), 0x1f}, // ps befcd0c98a006dda
    {0xbfd6337884112f9dull, 411, kP_ps_bfd63378, 3, kD_ps_bfd63378, 13, kV_ps_bfd63378, 0, kT_ps_bfd63378, 5, 16, 13, 0, SPV_(GPU_ESCENA_PS_BFD63378_SPV), SPVB_(GPU_ESCENA_PS_BFD63378_SPV), 0x3f}, // ps bfd6337884112f9d
    {0xc039a48e10a4e023ull, 593, kP_ps_c039a48e, 4, kD_ps_c039a48e, 26, kV_ps_c039a48e, 1, kT_ps_c039a48e, 12, 60, 58, 0, SPV_(GPU_ESCENA_PS_C039A48E_SPV), SPVB_(GPU_ESCENA_PS_C039A48E_SPV), 0x3f}, // ps c039a48e10a4e023
    {0xc345553b8e046eacull, 852, kP_ps_c345553b, 3, kD_ps_c345553b, 63, kV_ps_c345553b, 0, kT_ps_c345553b, 9, 64, 63, 0, SPV_(GPU_ESCENA_PS_C345553B_SPV), SPVB_(GPU_ESCENA_PS_C345553B_SPV), 0x3f}, // ps c345553b8e046eac
    {0xc5d109b9c4fdd76aull, 1016, kP_ps_c5d109b9, 3, kD_ps_c5d109b9, 57, kV_ps_c5d109b9, 0, kT_ps_c5d109b9, 11, 60, 57, 0, SPV_(GPU_ESCENA_PS_C5D109B9_SPV), SPVB_(GPU_ESCENA_PS_C5D109B9_SPV), 0x1f}, // ps c5d109b9c4fdd76a
    {0xcabd8595c1990a77ull, 974, kP_ps_cabd8595, 3, kD_ps_cabd8595, 69, kV_ps_cabd8595, 0, kT_ps_cabd8595, 10, 72, 69, 0, SPV_(GPU_ESCENA_PS_CABD8595_SPV), SPVB_(GPU_ESCENA_PS_CABD8595_SPV), 0x3f}, // ps cabd8595c1990a77
    {0xcbe32b144e402536ull, 402, kP_ps_cbe32b14, 4, kD_ps_cbe32b14, 10, kV_ps_cbe32b14, 1, kT_ps_cbe32b14, 6, 24, 22, 0, SPV_(GPU_ESCENA_PS_CBE32B14_SPV), SPVB_(GPU_ESCENA_PS_CBE32B14_SPV), 0x3f}, // ps cbe32b144e402536
    {0xd13d086f9764624cull, 880, kP_ps_d13d086f, 3, kD_ps_d13d086f, 57, kV_ps_d13d086f, 0, kT_ps_d13d086f, 9, 60, 57, 0, SPV_(GPU_ESCENA_PS_D13D086F_SPV), SPVB_(GPU_ESCENA_PS_D13D086F_SPV), 0x3f}, // ps d13d086f9764624c
    {0xd648c07528912fffull, 486, kP_ps_d648c075, 3, kD_ps_d648c075, 31, kV_ps_d648c075, 0, kT_ps_d648c075, 9, 32, 31, 0, SPV_(GPU_ESCENA_PS_D648C075_SPV), SPVB_(GPU_ESCENA_PS_D648C075_SPV), 0x3f}, // ps d648c07528912fff
    {0xdd04507681b48e94ull, 551, kP_ps_dd045076, 4, kD_ps_dd045076, 26, kV_ps_dd045076, 1, kT_ps_dd045076, 11, 60, 58, 0, SPV_(GPU_ESCENA_PS_DD045076_SPV), SPVB_(GPU_ESCENA_PS_DD045076_SPV), 0x3f}, // ps dd04507681b48e94
    {0xdd82a13689526371ull, 324, kP_ps_dd82a136, 3, kD_ps_dd82a136, 2, kV_ps_dd82a136, 0, kT_ps_dd82a136, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_DD82A136_SPV), SPVB_(GPU_ESCENA_PS_DD82A136_SPV), 0x1f}, // ps dd82a13689526371
    {0xe1eeb7950eabbc83ull, 972, kP_ps_e1eeb795, 3, kD_ps_e1eeb795, 80, kV_ps_e1eeb795, 0, kT_ps_e1eeb795, 15, 84, 80, 0, SPV_(GPU_ESCENA_PS_E1EEB795_SPV), SPVB_(GPU_ESCENA_PS_E1EEB795_SPV), 0x3f}, // ps e1eeb7950eabbc83
    {0xe26290c499bf27e5ull, 931, kP_ps_e26290c4, 3, kD_ps_e26290c4, 58, kV_ps_e26290c4, 0, kT_ps_e26290c4, 10, 60, 58, 0, SPV_(GPU_ESCENA_PS_E26290C4_SPV), SPVB_(GPU_ESCENA_PS_E26290C4_SPV), 0x3f}, // ps e26290c499bf27e5
    {0xe34eb189ce3af4c5ull, 582, kP_ps_e34eb189, 4, kD_ps_e34eb189, 26, kV_ps_e34eb189, 1, kT_ps_e34eb189, 12, 60, 58, 0, SPV_(GPU_ESCENA_PS_E34EB189_SPV), SPVB_(GPU_ESCENA_PS_E34EB189_SPV), 0x3f}, // ps e34eb189ce3af4c5
    {0xe6e4a35883df6036ull, 788, kP_ps_e6e4a358, 3, kD_ps_e6e4a358, 55, kV_ps_e6e4a358, 0, kT_ps_e6e4a358, 8, 56, 55, 0, SPV_(GPU_ESCENA_PS_E6E4A358_SPV), SPVB_(GPU_ESCENA_PS_E6E4A358_SPV), 0x3f}, // ps e6e4a35883df6036
    {0xe951a81af977f43eull, 744, kP_ps_e951a81a, 3, kD_ps_e951a81a, 44, kV_ps_e951a81a, 0, kT_ps_e951a81a, 4, 48, 44, 0, SPV_(GPU_ESCENA_PS_E951A81A_SPV), SPVB_(GPU_ESCENA_PS_E951A81A_SPV), 0x3f}, // ps e951a81af977f43e
    {0xe9aab451080b1551ull, 646, kP_ps_e9aab451, 3, kD_ps_e9aab451, 34, kV_ps_e9aab451, 0, kT_ps_e9aab451, 8, 36, 34, 0, SPV_(GPU_ESCENA_PS_E9AAB451_SPV), SPVB_(GPU_ESCENA_PS_E9AAB451_SPV), 0x3f}, // ps e9aab451080b1551
    {0xea80755d93bde018ull, 722, kP_ps_ea80755d, 3, kD_ps_ea80755d, 51, kV_ps_ea80755d, 0, kT_ps_ea80755d, 12, 52, 51, 0, SPV_(GPU_ESCENA_PS_EA80755D_SPV), SPVB_(GPU_ESCENA_PS_EA80755D_SPV), 0x3f}, // ps ea80755d93bde018
    {0xeb05d697a9a397baull, 780, kP_ps_eb05d697, 3, kD_ps_eb05d697, 54, kV_ps_eb05d697, 0, kT_ps_eb05d697, 9, 56, 54, 0, SPV_(GPU_ESCENA_PS_EB05D697_SPV), SPVB_(GPU_ESCENA_PS_EB05D697_SPV), 0x3f}, // ps eb05d697a9a397ba
    {0xec30e150854ffa60ull, 393, kP_ps_ec30e150, 3, kD_ps_ec30e150, 14, kV_ps_ec30e150, 0, kT_ps_ec30e150, 7, 16, 14, 0, SPV_(GPU_ESCENA_PS_EC30E150_SPV), SPVB_(GPU_ESCENA_PS_EC30E150_SPV), 0x3f}, // ps ec30e150854ffa60
    {0xec65ab85897233d0ull, 340, kP_ps_ec65ab85, 3, kD_ps_ec65ab85, 2, kV_ps_ec65ab85, 0, kT_ps_ec65ab85, 3, 4, 2, 0, SPV_(GPU_ESCENA_PS_EC65AB85_SPV), SPVB_(GPU_ESCENA_PS_EC65AB85_SPV), 0x1f}, // ps ec65ab85897233d0
    {0xffbad51ea327aa8cull, 398, kP_ps_ffbad51e, 3, kD_ps_ffbad51e, 8, kV_ps_ffbad51e, 0, kT_ps_ffbad51e, 3, 12, 8, 0, SPV_(GPU_ESCENA_PS_FFBAD51E_SPV), SPVB_(GPU_ESCENA_PS_FFBAD51E_SPV), 0x1f}, // ps ffbad51ea327aa8c
    {0x02141df2d7095667ull, 224, kP_vs_02141df2, 4, kD_vs_02141df2, 31, kV_vs_02141df2, 5, kT_vs_02141df2, 0, 76, 72, 4, SPV_(GPU_ESCENA_VS_02141DF2_SPV), SPVB_(GPU_ESCENA_VS_02141DF2_SPV), 0x0}, // vs 02141df2d7095667
    {0x050c22b24fb78c6aull, 253, kP_vs_050c22b2, 4, kD_vs_050c22b2, 31, kV_vs_050c22b2, 7, kT_vs_050c22b2, 0, 84, 80, 6, SPV_(GPU_ESCENA_VS_050C22B2_SPV), SPVB_(GPU_ESCENA_VS_050C22B2_SPV), 0x0}, // vs 050c22b24fb78c6a
    {0x0bca5951d8a47f0cull, 228, kP_vs_0bca5951, 4, kD_vs_0bca5951, 31, kV_vs_0bca5951, 6, kT_vs_0bca5951, 0, 80, 76, 5, SPV_(GPU_ESCENA_VS_0BCA5951_SPV), SPVB_(GPU_ESCENA_VS_0BCA5951_SPV), 0x0}, // vs 0bca5951d8a47f0c
    {0x1ce3a015332382b6ull, 226, kP_vs_1ce3a015, 4, kD_vs_1ce3a015, 31, kV_vs_1ce3a015, 5, kT_vs_1ce3a015, 0, 76, 72, 4, SPV_(GPU_ESCENA_VS_1CE3A015_SPV), SPVB_(GPU_ESCENA_VS_1CE3A015_SPV), 0x0}, // vs 1ce3a015332382b6
    {0x247091cbd6abf5acull, 252, kP_vs_247091cb, 4, kD_vs_247091cb, 34, kV_vs_247091cb, 6, kT_vs_247091cb, 0, 84, 80, 5, SPV_(GPU_ESCENA_VS_247091CB_SPV), SPVB_(GPU_ESCENA_VS_247091CB_SPV), 0x0}, // vs 247091cbd6abf5ac
    {0x3bde440878f2ad60ull, 554, kP_vs_3bde4408, 4, kD_vs_3bde4408, 34, kV_vs_3bde4408, 8, kT_vs_3bde4408, 0, 92, 88, 7, SPV_(GPU_ESCENA_VS_3BDE4408_SPV), SPVB_(GPU_ESCENA_VS_3BDE4408_SPV), 0x0}, // vs 3bde440878f2ad60
    {0x3c6eb0639ace5768ull, 253, kP_vs_3c6eb063, 4, kD_vs_3c6eb063, 31, kV_vs_3c6eb063, 7, kT_vs_3c6eb063, 0, 84, 80, 6, SPV_(GPU_ESCENA_VS_3C6EB063_SPV), SPVB_(GPU_ESCENA_VS_3C6EB063_SPV), 0x0}, // vs 3c6eb0639ace5768
    {0x3d54893fd90d18eeull, 236, kP_vs_3d54893f, 4, kD_vs_3d54893f, 34, kV_vs_3d54893f, 6, kT_vs_3d54893f, 0, 84, 80, 5, SPV_(GPU_ESCENA_VS_3D54893F_SPV), SPVB_(GPU_ESCENA_VS_3D54893F_SPV), 0x0}, // vs 3d54893fd90d18ee
    {0x4181a264bc79e571ull, 293, kP_vs_4181a264, 3, kD_vs_4181a264, 33, kV_vs_4181a264, 5, kT_vs_4181a264, 0, 68, 64, 4, SPV_(GPU_ESCENA_VS_4181A264_SPV), SPVB_(GPU_ESCENA_VS_4181A264_SPV), 0x0}, // vs 4181a264bc79e571
    {0x560fab281faf231eull, 259, kP_vs_560fab28, 4, kD_vs_560fab28, 34, kV_vs_560fab28, 7, kT_vs_560fab28, 0, 88, 84, 6, SPV_(GPU_ESCENA_VS_560FAB28_SPV), SPVB_(GPU_ESCENA_VS_560FAB28_SPV), 0x0}, // vs 560fab281faf231e
    {0x6155fbf8b60e3f9aull, 242, kP_vs_6155fbf8, 4, kD_vs_6155fbf8, 34, kV_vs_6155fbf8, 6, kT_vs_6155fbf8, 0, 84, 80, 5, SPV_(GPU_ESCENA_VS_6155FBF8_SPV), SPVB_(GPU_ESCENA_VS_6155FBF8_SPV), 0x0}, // vs 6155fbf8b60e3f9a
    {0x650171125f72a8b8ull, 249, kP_vs_65017112, 4, kD_vs_65017112, 31, kV_vs_65017112, 6, kT_vs_65017112, 0, 80, 76, 5, SPV_(GPU_ESCENA_VS_65017112_SPV), SPVB_(GPU_ESCENA_VS_65017112_SPV), 0x0}, // vs 650171125f72a8b8
    {0x687892241b441c48ull, 225, kP_vs_68789224, 3, kD_vs_68789224, 33, kV_vs_68789224, 5, kT_vs_68789224, 0, 80, 76, 4, SPV_(GPU_ESCENA_VS_68789224_SPV), SPVB_(GPU_ESCENA_VS_68789224_SPV), 0x0}, // vs 687892241b441c48
    {0x6c30c11534c6d633ull, 245, kP_vs_6c30c115, 4, kD_vs_6c30c115, 34, kV_vs_6c30c115, 6, kT_vs_6c30c115, 0, 84, 80, 5, SPV_(GPU_ESCENA_VS_6C30C115_SPV), SPVB_(GPU_ESCENA_VS_6C30C115_SPV), 0x0}, // vs 6c30c11534c6d633
    {0x6f21e0295b16db87ull, 230, kP_vs_6f21e029, 4, kD_vs_6f21e029, 34, kV_vs_6f21e029, 5, kT_vs_6f21e029, 0, 80, 76, 4, SPV_(GPU_ESCENA_VS_6F21E029_SPV), SPVB_(GPU_ESCENA_VS_6F21E029_SPV), 0x0}, // vs 6f21e0295b16db87
    {0x701c81c76d68a772ull, 260, kP_vs_701c81c7, 4, kD_vs_701c81c7, 34, kV_vs_701c81c7, 7, kT_vs_701c81c7, 0, 88, 84, 6, SPV_(GPU_ESCENA_VS_701C81C7_SPV), SPVB_(GPU_ESCENA_VS_701C81C7_SPV), 0x0}, // vs 701c81c76d68a772
    {0x709d27950dbb8f5eull, 211, kP_vs_709d2795, 3, kD_vs_709d2795, 33, kV_vs_709d2795, 5, kT_vs_709d2795, 0, 68, 64, 4, SPV_(GPU_ESCENA_VS_709D2795_SPV), SPVB_(GPU_ESCENA_VS_709D2795_SPV), 0x0}, // vs 709d27950dbb8f5e
    {0x71d8248c241bff8aull, 257, kP_vs_71d8248c, 4, kD_vs_71d8248c, 34, kV_vs_71d8248c, 7, kT_vs_71d8248c, 0, 88, 84, 6, SPV_(GPU_ESCENA_VS_71D8248C_SPV), SPVB_(GPU_ESCENA_VS_71D8248C_SPV), 0x0}, // vs 71d8248c241bff8a
    {0x7c09bd10c9429f02ull, 520, kP_vs_7c09bd10, 4, kD_vs_7c09bd10, 34, kV_vs_7c09bd10, 7, kT_vs_7c09bd10, 0, 88, 84, 6, SPV_(GPU_ESCENA_VS_7C09BD10_SPV), SPVB_(GPU_ESCENA_VS_7C09BD10_SPV), 0x0}, // vs 7c09bd10c9429f02
    {0x82dabad5b4c5c05full, 251, kP_vs_82dabad5, 4, kD_vs_82dabad5, 34, kV_vs_82dabad5, 6, kT_vs_82dabad5, 0, 84, 80, 5, SPV_(GPU_ESCENA_VS_82DABAD5_SPV), SPVB_(GPU_ESCENA_VS_82DABAD5_SPV), 0x0}, // vs 82dabad5b4c5c05f
    {0x84308d971d6208b6ull, 533, kP_vs_84308d97, 4, kD_vs_84308d97, 34, kV_vs_84308d97, 8, kT_vs_84308d97, 0, 92, 88, 7, SPV_(GPU_ESCENA_VS_84308D97_SPV), SPVB_(GPU_ESCENA_VS_84308D97_SPV), 0x0}, // vs 84308d971d6208b6
    {0x9bac8ec6d8970cabull, 251, kP_vs_9bac8ec6, 4, kD_vs_9bac8ec6, 34, kV_vs_9bac8ec6, 6, kT_vs_9bac8ec6, 0, 84, 80, 5, SPV_(GPU_ESCENA_VS_9BAC8EC6_SPV), SPVB_(GPU_ESCENA_VS_9BAC8EC6_SPV), 0x0}, // vs 9bac8ec6d8970cab
    {0x9ded19b588540a3aull, 206, kP_vs_9ded19b5, 3, kD_vs_9ded19b5, 33, kV_vs_9ded19b5, 4, kT_vs_9ded19b5, 0, 64, 60, 3, SPV_(GPU_ESCENA_VS_9DED19B5_SPV), SPVB_(GPU_ESCENA_VS_9DED19B5_SPV), 0x0}, // vs 9ded19b588540a3a
    {0xab2ce2e6bbd6cd81ull, 231, kP_vs_ab2ce2e6, 3, kD_vs_ab2ce2e6, 33, kV_vs_ab2ce2e6, 6, kT_vs_ab2ce2e6, 0, 84, 80, 5, SPV_(GPU_ESCENA_VS_AB2CE2E6_SPV), SPVB_(GPU_ESCENA_VS_AB2CE2E6_SPV), 0x0}, // vs ab2ce2e6bbd6cd81
    {0xae96574daf55bc14ull, 236, kP_vs_ae96574d, 4, kD_vs_ae96574d, 34, kV_vs_ae96574d, 6, kT_vs_ae96574d, 0, 84, 80, 5, SPV_(GPU_ESCENA_VS_AE96574D_SPV), SPVB_(GPU_ESCENA_VS_AE96574D_SPV), 0x0}, // vs ae96574daf55bc14
    {0xbd5db1a6f2fda561ull, 229, kP_vs_bd5db1a6, 4, kD_vs_bd5db1a6, 34, kV_vs_bd5db1a6, 5, kT_vs_bd5db1a6, 0, 80, 76, 4, SPV_(GPU_ESCENA_VS_BD5DB1A6_SPV), SPVB_(GPU_ESCENA_VS_BD5DB1A6_SPV), 0x0}, // vs bd5db1a6f2fda561
    {0xbe23667464373085ull, 342, kP_vs_be236674, 3, kD_vs_be236674, 33, kV_vs_be236674, 7, kT_vs_be236674, 0, 88, 84, 6, SPV_(GPU_ESCENA_VS_BE236674_SPV), SPVB_(GPU_ESCENA_VS_BE236674_SPV), 0x0}, // vs be23667464373085
    {0xc0f535f576d4d500ull, 303, kP_vs_c0f535f5, 3, kD_vs_c0f535f5, 33, kV_vs_c0f535f5, 6, kT_vs_c0f535f5, 0, 84, 80, 5, SPV_(GPU_ESCENA_VS_C0F535F5_SPV), SPVB_(GPU_ESCENA_VS_C0F535F5_SPV), 0x0}, // vs c0f535f576d4d500
    {0xd9084c294d5e79cfull, 241, kP_vs_d9084c29, 3, kD_vs_d9084c29, 33, kV_vs_d9084c29, 7, kT_vs_d9084c29, 0, 88, 84, 6, SPV_(GPU_ESCENA_VS_D9084C29_SPV), SPVB_(GPU_ESCENA_VS_D9084C29_SPV), 0x0}, // vs d9084c294d5e79cf
    {0xd92243f496d8876cull, 575, kP_vs_d92243f4, 4, kD_vs_d92243f4, 34, kV_vs_d92243f4, 9, kT_vs_d92243f4, 0, 96, 92, 8, SPV_(GPU_ESCENA_VS_D92243F4_SPV), SPVB_(GPU_ESCENA_VS_D92243F4_SPV), 0x0}, // vs d92243f496d8876c
    {0xec970f9db75e0486ull, 549, kP_vs_ec970f9d, 4, kD_vs_ec970f9d, 34, kV_vs_ec970f9d, 8, kT_vs_ec970f9d, 0, 92, 88, 7, SPV_(GPU_ESCENA_VS_EC970F9D_SPV), SPVB_(GPU_ESCENA_VS_EC970F9D_SPV), 0x0}, // vs ec970f9db75e0486
    {0xef0eaf0af78f902eull, 214, kP_vs_ef0eaf0a, 3, kD_vs_ef0eaf0a, 33, kV_vs_ef0eaf0a, 6, kT_vs_ef0eaf0a, 0, 72, 68, 5, SPV_(GPU_ESCENA_VS_EF0EAF0A_SPV), SPVB_(GPU_ESCENA_VS_EF0EAF0A_SPV), 0x0}, // vs ef0eaf0af78f902e
    {0xf19b3abebdceb91full, 263, kP_vs_f19b3abe, 4, kD_vs_f19b3abe, 34, kV_vs_f19b3abe, 7, kT_vs_f19b3abe, 0, 88, 84, 6, SPV_(GPU_ESCENA_VS_F19B3ABE_SPV), SPVB_(GPU_ESCENA_VS_F19B3ABE_SPV), 0x0}, // vs f19b3abebdceb91f
    {0xf6ff8800b0cdfc76ull, 510, kP_vs_f6ff8800, 4, kD_vs_f6ff8800, 31, kV_vs_f6ff8800, 7, kT_vs_f6ff8800, 0, 84, 80, 6, SPV_(GPU_ESCENA_VS_F6FF8800_SPV), SPVB_(GPU_ESCENA_VS_F6FF8800_SPV), 0x0}, // vs f6ff8800b0cdfc76
    {0xfab38ae6cd9122eaull, 250, kP_vs_fab38ae6, 4, kD_vs_fab38ae6, 31, kV_vs_fab38ae6, 6, kT_vs_fab38ae6, 0, 80, 76, 5, SPV_(GPU_ESCENA_VS_FAB38AE6_SPV), SPVB_(GPU_ESCENA_VS_FAB38AE6_SPV), 0x0}, // vs fab38ae6cd9122ea
};
inline constexpr uint32_t ProgsN = 140;
struct Par { uint64_t vs, ps; uint8_t vi, pi; };
inline constexpr Par kPares[] = {
    {0x02141df2d7095667ull, 0x3ab9aab6c6e453a8ull, 105, 24}, // b15b, 3559567 draws en el log
    {0x701c81c76d68a772ull, 0x8a91c79862ab7cf9ull, 120, 54}, // b15b, 2805843 draws en el log
    {0x02141df2d7095667ull, 0x7060f8c0688bc6cdull, 105, 46}, // b15b, 2400344 draws en el log
    {0xf19b3abebdceb91full, 0x5ce352f6230a9c09ull, 137, 34}, // b15b, 1727352 draws en el log
    {0x02141df2d7095667ull, 0xbdbb42aa8adcf8b3ull, 105, 81}, // b35b, 1481224 draws en el log
    {0x701c81c76d68a772ull, 0xb4dfa3ee6cfb710dull, 120, 76}, // b15b, 1444362 draws en el log
    {0xab2ce2e6bbd6cd81ull, 0xeb05d697a9a397baull, 128, 101}, // b15b, 1395677 draws en el log
    {0x6f21e0295b16db87ull, 0x693771979822e702ull, 119, 43}, // b35b, 1246954 draws en el log
    {0x1ce3a015332382b6ull, 0xdd82a13689526371ull, 108, 93}, // b15b, 1174196 draws en el log
    {0xbd5db1a6f2fda561ull, 0x8c1465c85a4e7707ull, 130, 55}, // b15b, 1131853 draws en el log
    {0x3d54893fd90d18eeull, 0x8a91c79862ab7cf9ull, 112, 54}, // b15b, 910054 draws en el log
    {0x701c81c76d68a772ull, 0xd13d086f9764624cull, 120, 90}, // b15b, 898485 draws en el log
    {0x02141df2d7095667ull, 0x81e7fa2d8b2d5cc3ull, 105, 53}, // b35b, 892916 draws en el log
    {0x02141df2d7095667ull, 0x2d6edca10f0add46ull, 105, 16}, // b15b, 884942 draws en el log
    {0x02141df2d7095667ull, 0x81e7fa2d8b2d5cc3ull, 105, 53}, // b15b, 648477 draws en el log
    {0x02141df2d7095667ull, 0xe34eb189ce3af4c5ull, 105, 96}, // b15b, 555121 draws en el log
    {0x1ce3a015332382b6ull, 0xbefcd0c98a006ddaull, 108, 83}, // b35b, 548165 draws en el log
    {0x1ce3a015332382b6ull, 0x97ff5cd58c1114e1ull, 108, 59}, // b35b, 532933 draws en el log
    {0x1ce3a015332382b6ull, 0x97ff5cd58c1114e1ull, 108, 59}, // b15b, 515198 draws en el log
    {0x1ce3a015332382b6ull, 0xb5d856ab6804285bull, 108, 77}, // b15b, 451422 draws en el log
    {0x247091cbd6abf5acull, 0x7750b0ace46d81e3ull, 109, 47}, // b15b, 425017 draws en el log
    {0x82dabad5b4c5c05full, 0xaf91c3027c8274c0ull, 124, 73}, // b15b, 425017 draws en el log
    {0x701c81c76d68a772ull, 0x0fa76dcdd446b76dull, 120, 5}, // b15b, 415197 draws en el log
    {0x02141df2d7095667ull, 0xa117a07b1ea0c651ull, 105, 64}, // b15b, 393795 draws en el log
    {0x650171125f72a8b8ull, 0xbe19ab578e431d63ull, 116, 82}, // b15b, 372840 draws en el log
    {0x82dabad5b4c5c05full, 0x5d8eb752206f6fbdull, 124, 35}, // b15b, 362718 draws en el log
    {0x650171125f72a8b8ull, 0x9cec60315478b655ull, 116, 62}, // b35b, 357599 draws en el log
    {0xf19b3abebdceb91full, 0x3fa7a31c4ecd9f62ull, 137, 25}, // b15b, 335249 draws en el log
    {0x1ce3a015332382b6ull, 0xec65ab85897233d0ull, 108, 103}, // b15b, 310035 draws en el log
    {0x247091cbd6abf5acull, 0x8c1465c85a4e7707ull, 109, 55}, // b15b, 304458 draws en el log
    {0x687892241b441c48ull, 0x7811cd55ff656e70ull, 117, 48}, // b15b, 266644 draws en el log
    {0x247091cbd6abf5acull, 0x624cb8b59c63953bull, 109, 39}, // b15b, 266644 draws en el log
    {0x687892241b441c48ull, 0x8027de8779211db4ull, 117, 52}, // b15b, 247665 draws en el log
    {0x650171125f72a8b8ull, 0x7060f8c0688bc6cdull, 116, 46}, // b15b, 241552 draws en el log
    {0x6f21e0295b16db87ull, 0x693771979822e702ull, 119, 43}, // b15b, 217097 draws en el log
    {0x7c09bd10c9429f02ull, 0x43169f2c2550ccd7ull, 123, 26}, // b35b, 191706 draws en el log
    {0x02141df2d7095667ull, 0x9cb2f0666bb11bc3ull, 105, 61}, // b15b, 186307 draws en el log
    {0x82dabad5b4c5c05full, 0x693771979822e702ull, 124, 43}, // b35b, 181262 draws en el log
    {0xfab38ae6cd9122eaull, 0x8c3b18ff89876b38ull, 139, 56}, // b15b, 166840 draws en el log
    {0x650171125f72a8b8ull, 0xcbe32b144e402536ull, 116, 89}, // b15b, 151564 draws en el log
    {0xab2ce2e6bbd6cd81ull, 0xc345553b8e046eacull, 128, 86}, // b15b, 145350 draws en el log
    {0xc0f535f576d4d500ull, 0xbb485db62595e4d7ull, 132, 80}, // b15b, 144833 draws en el log
    {0xd9084c294d5e79cfull, 0x022fef50e55ad48bull, 133, 0}, // b15b, 140641 draws en el log
    {0x247091cbd6abf5acull, 0x2aeba283bac38704ull, 109, 15}, // b15b, 135886 draws en el log
    {0x701c81c76d68a772ull, 0x4961813ef7eac284ull, 120, 28}, // b15b, 135866 draws en el log
    {0x7c09bd10c9429f02ull, 0x2ec6fb6b79e0fd33ull, 123, 17}, // b35b, 127362 draws en el log
    {0x1ce3a015332382b6ull, 0xbefcd0c98a006ddaull, 108, 83}, // b15b, 117142 draws en el log
    {0x1ce3a015332382b6ull, 0xb1ece3612feb0188ull, 108, 75}, // b15b, 100149 draws en el log
    {0xf6ff8800b0cdfc76ull, 0x4ecdc9e367e9a07aull, 138, 30}, // b35b, 99599 draws en el log
    {0x3c6eb0639ace5768ull, 0x78a2a08b044c7d8aull, 111, 49}, // b15b, 93443 draws en el log
    {0x1ce3a015332382b6ull, 0xec30e150854ffa60ull, 108, 102}, // b15b, 88949 draws en el log
    {0x650171125f72a8b8ull, 0xc039a48e10a4e023ull, 116, 85}, // b15b, 88754 draws en el log
    {0x9ded19b588540a3aull, 0xd648c07528912fffull, 127, 91}, // b15b, 88434 draws en el log
    {0x1ce3a015332382b6ull, 0x6149f4b7d4592cfeull, 108, 38}, // b15b, 84007 draws en el log
    {0x247091cbd6abf5acull, 0xea80755d93bde018ull, 109, 100}, // b15b, 80024 draws en el log
    {0x247091cbd6abf5acull, 0x0c6fa3b2c1f412b4ull, 109, 2}, // b15b, 73153 draws en el log
    {0x71d8248c241bff8aull, 0x63c585b3e739c989ull, 122, 40}, // b15b, 65632 draws en el log
    {0x82dabad5b4c5c05full, 0x693771979822e702ull, 124, 43}, // b15b, 64066 draws en el log
    {0x650171125f72a8b8ull, 0x3ab9aab6c6e453a8ull, 116, 24}, // b15b, 59872 draws en el log
    {0x1ce3a015332382b6ull, 0x339fb3e23b7f47c9ull, 108, 22}, // b15b, 57012 draws en el log
    {0xab2ce2e6bbd6cd81ull, 0xa0e0c6606da95f57ull, 128, 63}, // b15b, 55012 draws en el log
    {0xec970f9db75e0486ull, 0x184e45e3e92e6ac7ull, 135, 9}, // b35b, 51063 draws en el log
    {0x650171125f72a8b8ull, 0xe34eb189ce3af4c5ull, 116, 96}, // b15b, 47579 draws en el log
    {0x247091cbd6abf5acull, 0x653a4617bbef3587ull, 109, 41}, // b15b, 45728 draws en el log
    {0x247091cbd6abf5acull, 0x1bd3f3bddd8f484eull, 109, 11}, // b15b, 40012 draws en el log
    {0x247091cbd6abf5acull, 0xa8e4594efb9fe991ull, 109, 70}, // b15b, 40012 draws en el log
    {0x247091cbd6abf5acull, 0x479feb8210f1c377ull, 109, 27}, // b15b, 40012 draws en el log
    {0x0bca5951d8a47f0cull, 0x78a2a08b044c7d8aull, 107, 49}, // b15b, 39536 draws en el log
    {0xab2ce2e6bbd6cd81ull, 0x101cebb271aafb5aull, 128, 6}, // b15b, 38525 draws en el log
    {0x247091cbd6abf5acull, 0x5e60be4edcf58ef6ull, 109, 36}, // b15b, 36237 draws en el log
    {0x71d8248c241bff8aull, 0x7f78ca292b70a29cull, 122, 51}, // b15b, 32816 draws en el log
    {0xfab38ae6cd9122eaull, 0x3262ecb0b5cecbf6ull, 139, 20}, // b15b, 32816 draws en el log
    {0xfab38ae6cd9122eaull, 0x18f4d81108c7d018ull, 139, 10}, // b15b, 32816 draws en el log
    {0x050c22b24fb78c6aull, 0x35aa8b863dbcae32ull, 106, 23}, // b15b, 32816 draws en el log
    {0x247091cbd6abf5acull, 0x7f471ab792dae9caull, 109, 50}, // b15b, 31754 draws en el log
    {0xbe23667464373085ull, 0xe951a81af977f43eull, 131, 98}, // b15b, 29943 draws en el log
    {0x247091cbd6abf5acull, 0x66f1a46c0bb360a0ull, 109, 42}, // b15b, 28925 draws en el log
    {0x9bac8ec6d8970cabull, 0x6e9b9bdf94525063ull, 126, 45}, // b35b, 28625 draws en el log
    {0xbd5db1a6f2fda561ull, 0xffbad51ea327aa8cull, 130, 104}, // b35b, 28572 draws en el log
    {0x247091cbd6abf5acull, 0x334448030809eedfull, 109, 21}, // b15b, 26106 draws en el log
    {0xd92243f496d8876cull, 0xb0e40dae1aa29344ull, 134, 74}, // b35b, 24067 draws en el log
    {0x560fab281faf231eull, 0x1c56111301df75c3ull, 114, 12}, // b15b, 23712 draws en el log
    {0x247091cbd6abf5acull, 0x4b763fb69c05e319ull, 109, 29}, // b15b, 20409 draws en el log
    {0x701c81c76d68a772ull, 0xe9aab451080b1551ull, 120, 99}, // b15b, 19851 draws en el log
    {0x701c81c76d68a772ull, 0x5906ba4566e7bc03ull, 120, 32}, // b15b, 19732 draws en el log
    {0x02141df2d7095667ull, 0xcbe32b144e402536ull, 105, 89}, // b15b, 19362 draws en el log
    {0x1ce3a015332382b6ull, 0x3225f6de71cc1991ull, 108, 19}, // b15b, 18704 draws en el log
    {0xec970f9db75e0486ull, 0x16aa67b3f6be2168ull, 135, 8}, // b35b, 17266 draws en el log
    {0xfab38ae6cd9122eaull, 0xbefcd0c98a006ddaull, 139, 83}, // b15b, 16201 draws en el log
    {0x02141df2d7095667ull, 0xbe19ab578e431d63ull, 105, 82}, // b15b, 16004 draws en el log
    {0x650171125f72a8b8ull, 0x81e7fa2d8b2d5cc3ull, 116, 53}, // b35b, 15819 draws en el log
    {0x84308d971d6208b6ull, 0x0cb89492df90bdb2ull, 125, 3}, // b35b, 15702 draws en el log
    {0x701c81c76d68a772ull, 0xa459a5082d2a8df8ull, 120, 67}, // b15b, 14092 draws en el log
    {0x701c81c76d68a772ull, 0xb718631cb67942feull, 120, 78}, // b15b, 13334 draws en el log
    {0xab2ce2e6bbd6cd81ull, 0xe1eeb7950eabbc83ull, 128, 94}, // b15b, 13334 draws en el log
    {0x3bde440878f2ad60ull, 0x5f783ab301a3fbcfull, 110, 37}, // b35b, 13261 draws en el log
    {0x1ce3a015332382b6ull, 0x0c4ed83f78366139ull, 108, 1}, // b15b, 11457 draws en el log
    {0x560fab281faf231eull, 0x1f3cea5fa3e08920ull, 114, 13}, // b15b, 10992 draws en el log
    {0xfab38ae6cd9122eaull, 0xb7248bb99186a495ull, 139, 79}, // b15b, 10128 draws en el log
    {0x701c81c76d68a772ull, 0x9b2a02de28b618dfull, 120, 60}, // b15b, 10058 draws en el log
    {0x3d54893fd90d18eeull, 0x5906ba4566e7bc03ull, 112, 32}, // b15b, 9210 draws en el log
    {0x6155fbf8b60e3f9aull, 0xc5d109b9c4fdd76aull, 115, 87}, // b35b, 8744 draws en el log
    {0xbd5db1a6f2fda561ull, 0x66f1a46c0bb360a0ull, 130, 42}, // b15b, 8659 draws en el log
    {0xbd5db1a6f2fda561ull, 0x334448030809eedfull, 130, 21}, // b15b, 8659 draws en el log
    {0x1ce3a015332382b6ull, 0xa8484c5cb70b9ac3ull, 108, 69}, // b15b, 8575 draws en el log
    {0xbd5db1a6f2fda561ull, 0x5a3a134f0603384dull, 130, 33}, // b15b, 8546 draws en el log
    {0xbd5db1a6f2fda561ull, 0x653a4617bbef3587ull, 130, 41}, // b15b, 8546 draws en el log
    {0x1ce3a015332382b6ull, 0xbfd6337884112f9dull, 108, 84}, // b15b, 8546 draws en el log
    {0x3d54893fd90d18eeull, 0x9b2a02de28b618dfull, 112, 60}, // b15b, 7701 draws en el log
    {0x650171125f72a8b8ull, 0xa117a07b1ea0c651ull, 116, 64}, // b15b, 7395 draws en el log
    {0xbd5db1a6f2fda561ull, 0x8cf9ce26d7042fcaull, 130, 57}, // b15b, 7329 draws en el log
    {0x82dabad5b4c5c05full, 0xe6e4a35883df6036ull, 124, 97}, // b15b, 7322 draws en el log
    {0xfab38ae6cd9122eaull, 0xbefcd0c98a006ddaull, 139, 83}, // b35b, 7100 draws en el log
    {0x3d54893fd90d18eeull, 0xaa6b374ea5200de5ull, 112, 71}, // b15b, 5670 draws en el log
    {0x9ded19b588540a3aull, 0x8027de8779211db4ull, 127, 52}, // b15b, 5417 draws en el log
    {0x0bca5951d8a47f0cull, 0x92b663c0e5fd53f8ull, 107, 58}, // b15b, 5415 draws en el log
    {0xfab38ae6cd9122eaull, 0x30fdab2ffc3f5920ull, 139, 18}, // b15b, 5349 draws en el log
    {0xf19b3abebdceb91full, 0xe26290c499bf27e5ull, 137, 95}, // b15b, 5054 draws en el log
    {0x6c30c11534c6d633ull, 0x113d9c41f5c91230ull, 118, 7}, // b35b, 4206 draws en el log
    {0xf19b3abebdceb91full, 0xcabd8595c1990a77ull, 137, 88}, // b15b, 3918 draws en el log
    {0x6f21e0295b16db87ull, 0xa3ee9d644e109bd8ull, 119, 66}, // b15b, 3404 draws en el log
    {0x1ce3a015332382b6ull, 0x6d38616b0836b0e0ull, 108, 44}, // b15b, 3404 draws en el log
    {0xef0eaf0af78f902eull, 0x24794912975b02e5ull, 136, 14}, // b15b, 2941 draws en el log
    {0x701c81c76d68a772ull, 0x537c5d761c203972ull, 120, 31}, // b15b, 2826 draws en el log
    {0xae96574daf55bc14ull, 0xa39726c3f4c44f6aull, 129, 65}, // b15b, 2727 draws en el log
    {0xef0eaf0af78f902eull, 0xaf25c5828c0c9545ull, 136, 72}, // b15b, 2727 draws en el log
    {0x4181a264bc79e571ull, 0xbb485db62595e4d7ull, 113, 80}, // b15b, 2689 draws en el log
    {0x247091cbd6abf5acull, 0x8cf9ce26d7042fcaull, 109, 57}, // b15b, 2609 draws en el log
    {0x247091cbd6abf5acull, 0x0eb99f974a2da25aull, 109, 4}, // b15b, 2608 draws en el log
    {0x650171125f72a8b8ull, 0x81e7fa2d8b2d5cc3ull, 116, 53}, // b15b, 2296 draws en el log
    {0xec970f9db75e0486ull, 0xa7aa417bbee55ea8ull, 135, 68}, // b35b, 1368 draws en el log
    {0x247091cbd6abf5acull, 0x5a3a134f0603384dull, 109, 33}, // b15b, 612 draws en el log
    {0x701c81c76d68a772ull, 0xaa6b374ea5200de5ull, 120, 71}, // b15b, 420 draws en el log
    {0x02141df2d7095667ull, 0xdd04507681b48e94ull, 105, 92}, // b15b, 49 draws en el log
    {0xae96574daf55bc14ull, 0x5ce352f6230a9c09ull, 129, 34}, // b15b, 44 draws en el log
    {0x3d54893fd90d18eeull, 0xb4dfa3ee6cfb710dull, 112, 76}, // b15b, 30 draws en el log
    {0x709d27950dbb8f5eull, 0xeb05d697a9a397baull, 121, 101}, // b15b, 29 draws en el log
    {0xbd5db1a6f2fda561ull, 0x7f471ab792dae9caull, 130, 50}, // b15b, 20 draws en el log
    {0x3d54893fd90d18eeull, 0xd13d086f9764624cull, 112, 90}, // b15b, 11 draws en el log
};
inline constexpr uint32_t ParesN = 139;
#undef SPV_
#undef SPVB_
} // namespace EscenaPuraT
