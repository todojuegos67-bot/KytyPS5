#ifndef KYTY_COMMON_HOST_EXCEPTION_H_
#define KYTY_COMMON_HOST_EXCEPTION_H_

#include "common/common.h"

#include <utility>

namespace Common::HostException {

enum class ExceptionType { Unknown, AccessViolation, IllegalInstruction };

enum class AccessViolationType { Unknown, Read, Write, Execute };

struct ExceptionInfo {
	ExceptionType       type                   = ExceptionType::Unknown;
	AccessViolationType access_violation_type  = AccessViolationType::Unknown;
	uint64_t            access_violation_vaddr = 0;
	uint64_t            exception_address      = 0;
	uint64_t            rax                    = 0;
	uint64_t            rbx                    = 0;
	uint64_t            rcx                    = 0;
	uint64_t            rdx                    = 0;
	uint64_t            rsi                    = 0;
	uint64_t            rdi                    = 0;
	uint64_t            rbp                    = 0;
	uint64_t            rsp                    = 0;
	uint64_t            r8                     = 0;
	uint64_t            r9                     = 0;
	uint64_t            r10                    = 0;
	uint64_t            r11                    = 0;
	uint64_t            r12                    = 0;
	uint64_t            r13                    = 0;
	uint64_t            r14                    = 0;
	uint64_t            r15                    = 0;
	uint32_t            native_code            = 0;
	// Platform-specific mutable context, valid only for the duration of the handler call.
	void* native_context = nullptr;
};

using Handler = bool (*)(const ExceptionInfo&);

bool InstallHandler(Handler handler);

// KYTY_READBACK_CAUSE: the instruction address of this thread's last access violation (the game's
// code that touched a watched page), read once: TakeLastFaultPc returns it and clears it (0: none).
[[nodiscard]] uint64_t TakeLastFaultPc() noexcept;

// KYTY_WOLV_RING_NATIVE ([ring-native]): write faults inside [begin, end) are counted (first: total
// so far); TakeWriteFaults returns all handled write faults since its last call.
void                                       SetWatchRange(uint64_t begin, uint64_t end) noexcept;
[[nodiscard]] std::pair<uint64_t, uint64_t> WatchRangeFaults() noexcept;
[[nodiscard]] uint64_t                     TakeWriteFaults() noexcept;
// All handled write-watch faults since start (never reset; [mem-census] splits OS faults with it).
[[nodiscard]] uint64_t                     TotalWriteFaults() noexcept;

#if KYTY_PLATFORM == KYTY_PLATFORM_LINUX
bool InitializeThreadSignalStack();
#endif

} // namespace Common::HostException

#endif /* KYTY_COMMON_HOST_EXCEPTION_H_ */
