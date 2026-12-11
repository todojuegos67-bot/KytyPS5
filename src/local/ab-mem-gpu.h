#pragma once
// (12-11, nativo-limpio-ab) Acumuladores que [convar-ab] lee por ventana (deltas): GPU ocupada y por grupo (gpu-tiempo,
// KYTY_TECHO=1) y una muestra de RAM privada / VRAM en uso del proceso (la pone quien sepa medirla: rn-sombras-puras).
// Sin quien escriba, todo 0 y la linea [ab-mem-gpu] dice "sin dato".
#include <atomic>
#include <cstdint>

namespace AbMemGpu {
constexpr int Grupos = 16;
inline std::atomic<uint64_t> g_gpu_frames {0};
inline std::atomic<uint64_t> g_gpu_busy_us {0};
inline std::atomic<uint64_t> g_gpu_grupo_us[Grupos] {};
inline const char* const*    g_nombres = nullptr; // (kGroupName de gpu-tiempo)
inline std::atomic<int>      g_ngrupos {0};
using Muestra = void (*)(uint64_t* ram_mib, uint64_t* vram_mib);
inline std::atomic<Muestra> g_muestra {nullptr};
} // namespace AbMemGpu
