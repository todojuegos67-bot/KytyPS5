#pragma once
// (textura-final) Simulador: lo que textura-final.cpp usa de kernel/memory.h, sobre la memoria simulada (sim.cpp).
#include <cstdint>
#include <utility>
#include <vector>
namespace Libs::LibKernel::Memory {
bool TryGetBackingPieces(uint64_t vaddr, uint64_t size, std::vector<std::pair<const uint8_t*, uint64_t>>& pieces);
bool IsUniqueGuestBackingRangeAcrossMappings(uint64_t vaddr, uint64_t size);
bool GuestRangeWatched(uint64_t vaddr, uint64_t size);
void DropHotReadsBacking(uint64_t backing, uint64_t size);
void TrimGuestRange(uint64_t vaddr, uint64_t size);
} // namespace Libs::LibKernel::Memory
