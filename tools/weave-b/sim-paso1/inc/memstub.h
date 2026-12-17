#pragma once
#include <cstdint>
namespace Libs::LibKernel::Memory {
const uint8_t* TryGetBackingPointer(uint64_t vaddr, uint64_t size);
bool BackingView(uint64_t* base, uint64_t* size);
uint64_t BackingMappingEnd(uint64_t vaddr);
}
