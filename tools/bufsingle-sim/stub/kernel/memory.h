#pragma once
#include <cstdint>
namespace Libs::LibKernel::Memory {
const uint8_t* FindBacking(uint64_t vaddr, uint64_t size);
bool TexOffloadBackingOk(uint64_t vaddr, uint64_t size);
bool TexOffloadDiscard(uint64_t vaddr, uint64_t size);
bool TryWriteBacking(uint64_t vaddr, const void* data, uint64_t size);
}
