#ifndef KYTY_COMMON_VIRTUALMEMORY_H_
#define KYTY_COMMON_VIRTUALMEMORY_H_

#include "common/common.h"

namespace Common {

namespace VirtualMemory {

enum class Mode : uint32_t {
	NoAccess         = 0,
	Read             = 1,
	Write            = 2,
	ReadWrite        = Read | Write,
	Execute          = 4,
	ExecuteRead      = Execute | Read,
	ExecuteWrite     = Execute | Write,
	ExecuteReadWrite = Execute | Read | Write,
};

inline bool IsExecute(Mode mode) {
	return (mode == Mode::Execute || mode == Mode::ExecuteRead || mode == Mode::ExecuteWrite ||
	        mode == Mode::ExecuteReadWrite);
}

void Init();

uint64_t Alloc(uint64_t address, uint64_t size, Mode mode);
uint64_t AllocAligned(uint64_t address, uint64_t size, Mode mode, uint64_t alignment);
bool     AllocFixed(uint64_t address, uint64_t size, Mode mode);
bool     Commit(uint64_t address, uint64_t size, Mode mode);
uint64_t Reserve(uint64_t address, uint64_t size);
uint64_t ReserveAligned(uint64_t address, uint64_t size, uint64_t alignment);
bool     ReserveFixed(uint64_t address, uint64_t size);
bool     Decommit(uint64_t address, uint64_t size);
bool     Free(uint64_t address);
bool     FreeRange(uint64_t address, uint64_t size);
bool     Protect(uint64_t address, uint64_t size, Mode mode);
// (weave, write-guard.h) The same, with the protection the first page had before (old_mode). Copiado/adaptado de
// DevList1454/KytyPS5 (weave-base, GPL-2).
bool     Protect(uint64_t address, uint64_t size, Mode mode, Mode* old_mode);
bool     FlushInstructionCache(uint64_t address, uint64_t size);
// The system's commit limit and what is left of it, in bytes: on Windows RAM plus page file, on
// Linux the strict-overcommit CommitLimit. False where no such limit applies (Linux with heuristic
// overcommit, macOS) or it cannot be read.
bool     QueryCommit(uint64_t& limit, uint64_t& available);

} // namespace VirtualMemory

} // namespace Common

#endif /* KYTY_COMMON_VIRTUALMEMORY_H_ */
