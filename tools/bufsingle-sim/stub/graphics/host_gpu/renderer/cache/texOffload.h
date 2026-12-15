#pragma once
#include <cstdint>
namespace Libs { bool TexOffloadAmprBusy(uint64_t vaddr, uint64_t size, int* why); }
namespace Libs::Graphics::TexOffload {
inline thread_local bool t_restoring = false;
inline thread_local bool t_helper = false;
inline bool Overlaps(uint64_t, uint64_t) noexcept { return false; }
}
