#include "local/mem-guard.h" // Traído de todojuegos67-bot/kytyps5 (GPL-2)
#include "common/hostException.h"

#include "common/guardedCopy.h"
#include "common/platform/sysVirtual.h"

#include <atomic>
#include <cstdio>

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
#include <windows.h> // IWYU pragma: keep

#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <intrin.h> // __fastfail
#include <stdlib.h> // _set_invalid_parameter_handler
#else
#include <algorithm>
#include <csignal>
#include <cstdlib>
#include <initializer_list>
#include <unistd.h>
#if defined(__APPLE__)
#include <sys/ucontext.h>
#else
#include <ucontext.h> // IWYU pragma: keep
#endif
#endif

// IWYU pragma: no_include <errhandlingapi.h>
// IWYU pragma: no_include <excpt.h>
// IWYU pragma: no_include <minwinbase.h>
// IWYU pragma: no_include <minwindef.h>
// IWYU pragma: no_include <wtypes.h>

namespace Common::HostException {

#if !defined(__APPLE__)

static std::atomic<Handler> g_handler {nullptr};
static std::atomic_uint32_t g_install_state {0};

static_assert(decltype(g_handler)::is_always_lock_free);
static_assert(decltype(g_install_state)::is_always_lock_free);
#endif

#if KYTY_PLATFORM == KYTY_PLATFORM_LINUX

// macOS uses the same POSIX platform setting and needs a signal stack too.
class ThreadSignalStack {
public:
	ThreadSignalStack() {
		const auto page_size = static_cast<size_t>(::getpagesize());
		const auto stack_size =
		    (std::max<size_t>(64 * 1024, MINSIGSTKSZ) + page_size - 1) & ~(page_size - 1);
		if (::posix_memalign(&m_memory, page_size, stack_size) != 0) {
			return;
		}

		stack_t stack {};
		stack.ss_sp   = m_memory;
		stack.ss_size = stack_size;
		if (::sigaltstack(&stack, &m_previous) != 0) {
			std::free(m_memory);
			m_memory = nullptr;
		}
	}

	~ThreadSignalStack() {
		if (m_memory != nullptr && ::sigaltstack(&m_previous, nullptr) == 0) {
			std::free(m_memory);
		}
	}

	[[nodiscard]] bool IsInitialized() const { return m_memory != nullptr; }

	KYTY_CLASS_NO_COPY(ThreadSignalStack)

private:
	void*   m_memory = nullptr;
	stack_t m_previous {};
};

bool InitializeThreadSignalStack() {
	// Keep fault handling off guest stacks, which GPU tracking can make read-only.
	thread_local ThreadSignalStack signal_stack;
	return signal_stack.IsInitialized();
}

#endif

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS

static std::atomic<GuardPageHandler> g_guard_page_handler {nullptr};

void SetGuardPageHandler(GuardPageHandler handler) {
	g_guard_page_handler.store(handler, std::memory_order_release);
}

static std::atomic<ReadGuardArm>    g_read_guard_arm {nullptr};
static std::atomic<ReadGuardSettle> g_read_guard_settle {nullptr};

void SetReadGuardHandlers(ReadGuardArm arm, ReadGuardSettle settle) {
	g_read_guard_settle.store(settle, std::memory_order_release);
	g_read_guard_arm.store(arm, std::memory_order_release);
}

static std::atomic<ProbeHandler> g_probe_handler {nullptr};

void SetProbeHandler(ProbeHandler handler) {
	g_probe_handler.store(handler, std::memory_order_release);
}

// RunOnGuestStack (pthread.cpp) runs guest code with the TEB's stack range set to the guest stacks' region
// (KYTY_GUEST_TEB_STACK_RANGE_ASM; zeros where the host stack is not above it). Windows cannot dispatch an exception
// through the guest frames there (guest code has no unwind data): the process ends with the exception's code, whatever
// a frame would have done with it.
static bool OnGuestStack() {
	const auto* tib   = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
	const auto  base  = reinterpret_cast<uint64_t>(tib->StackBase);
	const auto  limit = reinterpret_cast<uint64_t>(tib->StackLimit);
	return (base == 0 && limit == 0) || (base == GuestStacksHigh && limit == GuestStacksLow);
}

// "module+0xoffset" of a code address (or the bare address).
static void DescribeAddress(uint64_t address, char* out, size_t size) {
	HMODULE module = nullptr;
	char    path[MAX_PATH] {};
	if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
	                       reinterpret_cast<LPCSTR>(address), &module) != 0 &&
	    GetModuleFileNameA(module, path, MAX_PATH) != 0) {
		const char* name = path;
		for (const char* at = path; *at != '\0'; at++)
			if (*at == '\\' || *at == '/') name = at + 1;
		std::snprintf(out, size, "%s+0x%llx", name,
		              static_cast<unsigned long long>(address - reinterpret_cast<uint64_t>(module)));
	} else {
		std::snprintf(out, size, "0x%llx", static_cast<unsigned long long>(address));
	}
}

// A debug print (OutputDebugString raises DBG_PRINTEXCEPTION_C / _WIDE_C, which its own handler takes when no debugger
// does) from a host library on a guest thread ended the emulator: SDL's disk audio driver logs when it opens, on the
// game's audio thread (exit code 0x4001000A). There it continues as if a debugger had taken it (a debugger sees it
// first anyway).
[[gnu::noinline]] static LONG DebugPrintDisposition() {
	return OnGuestStack() ? EXCEPTION_CONTINUE_EXECUTION : EXCEPTION_CONTINUE_SEARCH;
}

// A C++ exception's (0xE06D7363) type as the compiler names it: its ThrowInfo (image-relative on x64: parameter 2, the
// image base 3) lists the types it can be caught as, the thrown type first. "" for other exceptions.
static const char* CxxTypeName(const EXCEPTION_RECORD* record) {
	if (record->ExceptionCode != 0xE06D7363u || record->NumberParameters < 4) return "";
	const auto base       = static_cast<uint64_t>(record->ExceptionInformation[3]);
	const auto throw_info = static_cast<uint64_t>(record->ExceptionInformation[2]);
	if (base == 0 || throw_info == 0) return "";
	const auto catchables = base + *reinterpret_cast<const uint32_t*>(throw_info + 12);
	if (*reinterpret_cast<const int32_t*>(catchables) <= 0) return "";
	const auto catchable = base + *reinterpret_cast<const uint32_t*>(catchables + 4);
	return reinterpret_cast<const char*>(base + *reinterpret_cast<const uint32_t*>(catchable + 4) + 16);
}

// Any other exception this handler leaves to the frames: on a guest stack the process ends with no word from the
// emulator, so the log gets one first (code, where, and a C++ exception's type).
[[gnu::noinline]] static LONG UndeliverableDisposition(const EXCEPTION_RECORD* record) {
	static std::atomic_uint32_t reports {0};
	if (!OnGuestStack() || reports.fetch_add(1, std::memory_order_relaxed) >= 8) return EXCEPTION_CONTINUE_SEARCH;
	char where[MAX_PATH + 32] {};
	DescribeAddress(reinterpret_cast<uint64_t>(record->ExceptionAddress), where, sizeof(where));
	const char* type = CxxTypeName(record);
	for (FILE* stream: {stdout, stderr}) {
		std::fprintf(stream,
		             "Host exception 0x%08lx at %s on a guest stack (thread %lu)%s%s: Windows cannot deliver it there, "
		             "the emulator will end\n",
		             record->ExceptionCode, where, GetCurrentThreadId(), *type != '\0' ? ", C++ type " : "", type);
		std::fflush(stream);
	}
	return EXCEPTION_CONTINUE_SEARCH;
}

// The ways the process ends with no word from the emulator, a fail fast (0xC0000409) for most: an exception nothing
// handles (the C++ runtime's filter then calls std::terminate and abort), abort itself, a C runtime function's invalid
// parameter. Each writes what and where to the log first (issue #56: an RTX 3080 PC ended at start-up with an empty log).
static std::atomic_bool             g_fatal_reported {false};
static LPTOP_LEVEL_EXCEPTION_FILTER g_previous_unhandled_filter = nullptr;

static void ReportFatal(const char* what) {
	g_fatal_reported.store(true, std::memory_order_relaxed);
	void*      frames[32] {};
	const auto count = RtlCaptureStackBackTrace(1, 32, frames, nullptr);
	for (FILE* stream: {stdout, stderr}) {
		std::fprintf(stream, "Fatal: %s (thread %lu%s)\n", what, GetCurrentThreadId(),
		             OnGuestStack() ? ", on a guest stack" : "");
		for (USHORT i = 0; i < count; i++) {
			char where[MAX_PATH + 32] {};
			DescribeAddress(reinterpret_cast<uint64_t>(frames[i]), where, sizeof(where));
			std::fprintf(stream, "  #%u %s\n", static_cast<unsigned>(i), where);
		}
		// Traído de todojuegos67-bot/kytyps5 (GPL-2): the memory state in the crash log (MemGuard).
		char memory[256];
		MemGuard::FormatState(memory, sizeof(memory));
		std::fprintf(stream, "Memory: %s%s\n", memory,
		             MemGuard::SystemNearlyOut() ? " (the system is nearly out of memory: the likely cause)" : "");
		std::fflush(stream);
	}
}

static LONG WINAPI OnUnhandledException(PEXCEPTION_POINTERS exception) {
	const auto* record = exception->ExceptionRecord;
	char        where[MAX_PATH + 32] {};
	DescribeAddress(reinterpret_cast<uint64_t>(record->ExceptionAddress), where, sizeof(where));
	const char* type = CxxTypeName(record);
	char        what[2 * MAX_PATH + 96] {};
	std::snprintf(what, sizeof(what), "an exception nothing handled, code 0x%08lx at %s%s%s", record->ExceptionCode,
	              where, *type != '\0' ? ", C++ type " : "", type);
	ReportFatal(what);
	MemGuard::NoteFatalExit();
	return g_previous_unhandled_filter != nullptr ? g_previous_unhandled_filter(exception) : EXCEPTION_CONTINUE_SEARCH;
}

static void OnAbort(int) {
	if (!g_fatal_reported.load(std::memory_order_relaxed)) ReportFatal("abort");
}

static void OnInvalidParameter(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, uintptr_t) {
	ReportFatal("a C runtime function got an invalid parameter");
	__fastfail(FAST_FAIL_INVALID_ARG);
}

static void InstallFatalReports() {
	g_previous_unhandled_filter = SetUnhandledExceptionFilter(OnUnhandledException);
	std::signal(SIGABRT, OnAbort);
	_set_invalid_parameter_handler(OnInvalidParameter);
}

// (ThreadExceptions: every exception the filter enters on this thread, whatever becomes of it.)
static thread_local uint64_t t_exceptions = 0;

uint64_t ThreadExceptions() noexcept {
	return t_exceptions;
}

static LONG WINAPI ExceptionFilter(PEXCEPTION_POINTERS exception) noexcept {
	auto* exception_record = exception->ExceptionRecord;
	++t_exceptions;

	// A guest page's read guard (KYTY_READ_GUARD): served as the access violation no access raises.
	bool read_guard = false;
	if (exception_record->ExceptionCode == STATUS_GUARD_PAGE_VIOLATION) {
		// (First: guest stacks, whose guards the guard-page handler takes, lie among guest memory's addresses but are
		// private memory, no view's.)
		const auto arm = g_read_guard_arm.load(std::memory_order_acquire);
		if (arm != nullptr && exception_record->NumberParameters >= 2 && arm(exception_record->ExceptionInformation[1])) {
			read_guard = true;
		} else {
			// A guarded copy that reached a guard page (a guest stack's, through a stale pointer) stops there, as at a page
			// without access: before the guard-page handler, which would report it as that stack's overflow.
			if (exception_record->NumberParameters >= 2 &&
			    ResumeGuardedCopyAtGuard(exception->ContextRecord, exception_record->ExceptionInformation[1])) {
				return EXCEPTION_CONTINUE_EXECUTION;
			}
			const auto handler = g_guard_page_handler.load(std::memory_order_acquire);
			return handler != nullptr && exception_record->NumberParameters >= 2 &&
			               handler(exception_record->ExceptionInformation[1], exception->ContextRecord)
			           ? EXCEPTION_CONTINUE_EXECUTION
			           : EXCEPTION_CONTINUE_SEARCH;
		}
	}
	const bool access_violation = exception_record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION || read_guard;
	const auto served           = [&] {
		if (read_guard) g_read_guard_settle.load(std::memory_order_acquire)(exception_record->ExceptionInformation[1]);
		return EXCEPTION_CONTINUE_EXECUTION;
	};

	// A guarded copy reached a page without access: it stops there (never the guest's fault). (A read guard stays armed.)
	if (access_violation && ResumeGuardedCopy(exception->ContextRecord)) {
		return EXCEPTION_CONTINUE_EXECUTION;
	}
	if (access_violation && exception_record->NumberParameters >= 2) {
		if (const auto probe = g_probe_handler.load(std::memory_order_acquire);
		    probe != nullptr &&
		    probe(exception_record->ExceptionInformation[1], exception->ContextRecord->Rip, exception->ContextRecord,
		          exception_record->ExceptionInformation[0] == 1))
			return served();
	}

	if (exception_record->ExceptionCode == DBG_PRINTEXCEPTION_C ||
	    exception_record->ExceptionCode == DBG_PRINTEXCEPTION_WIDE_C) {
		return DebugPrintDisposition();
	}

	if (exception_record->ExceptionCode == 0x406D1388) {
		// Set a thread name.
		return EXCEPTION_CONTINUE_EXECUTION;
	}

	ExceptionInfo info {};
	info.exception_address = reinterpret_cast<uint64_t>(exception_record->ExceptionAddress);
	info.native_code       = exception_record->ExceptionCode;
	info.native_context    = exception->ContextRecord;

	if (access_violation) {
		info.type = ExceptionType::AccessViolation;
		switch (exception_record->ExceptionInformation[0]) {
			case 0: info.access_violation_type = AccessViolationType::Read; break;
			case 1: info.access_violation_type = AccessViolationType::Write; break;
			case 8: info.access_violation_type = AccessViolationType::Execute; break;
			default: info.access_violation_type = AccessViolationType::Unknown; break;
		}
		info.access_violation_vaddr = exception_record->ExceptionInformation[1];
	} else if (exception_record->ExceptionCode == EXCEPTION_ILLEGAL_INSTRUCTION) {
		info.type = ExceptionType::IllegalInstruction;
	} else {
		return UndeliverableDisposition(exception_record);
	}

	info.rax = exception->ContextRecord->Rax;
	info.rbx = exception->ContextRecord->Rbx;
	info.rcx = exception->ContextRecord->Rcx;
	info.rdx = exception->ContextRecord->Rdx;
	info.rsi = exception->ContextRecord->Rsi;
	info.rdi = exception->ContextRecord->Rdi;
	info.rbp = exception->ContextRecord->Rbp;
	info.rsp = exception->ContextRecord->Rsp;
	info.r8  = exception->ContextRecord->R8;
	info.r9  = exception->ContextRecord->R9;
	info.r10 = exception->ContextRecord->R10;
	info.r11 = exception->ContextRecord->R11;
	info.r12 = exception->ContextRecord->R12;
	info.r13 = exception->ContextRecord->R13;
	info.r14 = exception->ContextRecord->R14;
	info.r15 = exception->ContextRecord->R15;

	const auto handler = g_handler.load(std::memory_order_acquire);
	if (handler != nullptr && handler(info)) {
		return served();
	}
	return EXCEPTION_CONTINUE_SEARCH;
}

#elif defined(__APPLE__)

static std::atomic<Handler> g_handler {nullptr};
static std::atomic_uint32_t g_install_state {0};

static_assert(decltype(g_handler)::is_always_lock_free);
static_assert(decltype(g_install_state)::is_always_lock_free);

// Translate the x86-64 page-fault error code (mcontext __es.__err) into an access type.
// bit 1 (0x2) = write, bit 4 (0x10) = instruction fetch, otherwise a read.
static AccessViolationType DecodeAccess(uint64_t err) {
	if ((err & 0x10u) != 0) {
		return AccessViolationType::Execute;
	}
	if ((err & 0x2u) != 0) {
		return AccessViolationType::Write;
	}
	return AccessViolationType::Read;
}

// POSIX signal handler that mirrors the Windows vectored handler: build an ExceptionInfo
// from the mcontext and dispatch. A resolved fault (handler returns true) simply returns,
// re-executing the faulting instruction against the now-fixed protection. An unresolved
// fault restores the default disposition so the retry terminates the process.
static void SignalHandler(int sig, siginfo_t* si, void* uctx) {
	auto*       uc = static_cast<ucontext_t*>(uctx);
	const auto* mc = uc->uc_mcontext;
	const auto& ss = mc->__ss;

	ExceptionInfo info {};
	info.exception_address = ss.__rip;
	info.native_code       = static_cast<uint32_t>(si->si_code);
	info.native_context    = uctx;

	if (sig == SIGILL) {
		info.type = ExceptionType::IllegalInstruction;
	} else {
		info.type                   = ExceptionType::AccessViolation;
		info.access_violation_type  = DecodeAccess(mc->__es.__err);
		info.access_violation_vaddr = reinterpret_cast<uint64_t>(si->si_addr);
	}

	info.rax = ss.__rax;
	info.rbx = ss.__rbx;
	info.rcx = ss.__rcx;
	info.rdx = ss.__rdx;
	info.rsi = ss.__rsi;
	info.rdi = ss.__rdi;
	info.rbp = ss.__rbp;
	info.rsp = ss.__rsp;
	info.r8  = ss.__r8;
	info.r9  = ss.__r9;
	info.r10 = ss.__r10;
	info.r11 = ss.__r11;
	info.r12 = ss.__r12;
	info.r13 = ss.__r13;
	info.r14 = ss.__r14;
	info.r15 = ss.__r15;

	const auto handler = g_handler.load(std::memory_order_acquire);
	if (handler != nullptr && handler(info)) {
		return; // retry the faulting instruction against the fixed mapping
	}

	// Unresolved: restore the default action so the re-executed instruction terminates.
	struct sigaction dfl {};
	dfl.sa_handler = SIG_DFL;
	sigemptyset(&dfl.sa_mask);
	sigaction(sig, &dfl, nullptr);
}

#else

// x86-64 page-fault error bits.
constexpr uint64_t PAGE_FAULT_ERROR_PRESENT     = 0x01;
constexpr uint64_t PAGE_FAULT_ERROR_WRITE       = 0x02;
constexpr uint64_t PAGE_FAULT_ERROR_INSTRUCTION = 0x10;

static std::atomic<ProbeHandler> g_probe_handler {nullptr};

void SetProbeHandler(ProbeHandler handler) {
	g_probe_handler.store(handler, std::memory_order_release);
}

// Let the kernel handle an unresolved fault on retry.
static void ChainToDefault(int signal_number) noexcept {
	struct sigaction restore {};
	restore.sa_handler = SIG_DFL;
	sigemptyset(&restore.sa_mask);
	restore.sa_flags = 0;
	::sigaction(signal_number, &restore, nullptr);
}

static void SignalHandler(int signal_number, siginfo_t* signal_info, void* native_context) {
	auto* context = static_cast<ucontext_t*>(native_context);
	auto* gregs   = context->uc_mcontext.gregs;

	ExceptionInfo info {};
	info.exception_address = static_cast<uint64_t>(gregs[REG_RIP]);
	info.native_code       = static_cast<uint32_t>(signal_number);
	info.native_context    = context;

	if (signal_number == SIGSEGV || signal_number == SIGBUS) {
		info.type             = ExceptionType::AccessViolation;
		const auto error_code = static_cast<uint64_t>(gregs[REG_ERR]);
		// A minor-mode page's missing PTE first (sysLinuxVirtual.cpp, KYTY_UFFD_MINOR): mapped again, the access runs again;
		// so does a write whose page the kernel write-protects while its bits say none.
		if (signal_number == SIGBUS &&
		    SysVirtualResolveMinorFault(reinterpret_cast<uint64_t>(signal_info->si_addr),
		                                (error_code & PAGE_FAULT_ERROR_PRESENT) != 0,
		                                (error_code & PAGE_FAULT_ERROR_WRITE) != 0))
			return;
		// The texture offload's pages next, as on Windows: true runs the access again.
		if (const auto probe = g_probe_handler.load(std::memory_order_acquire);
		    probe != nullptr && probe(reinterpret_cast<uint64_t>(signal_info->si_addr),
		                              static_cast<uint64_t>(gregs[REG_RIP]), context,
		                              (error_code & PAGE_FAULT_ERROR_WRITE) != 0))
			return;
		if ((error_code & PAGE_FAULT_ERROR_INSTRUCTION) != 0) {
			info.access_violation_type = AccessViolationType::Execute;
		} else if ((error_code & PAGE_FAULT_ERROR_WRITE) != 0) {
			info.access_violation_type = AccessViolationType::Write;
		} else {
			info.access_violation_type = AccessViolationType::Read;
		}
		info.access_violation_vaddr = reinterpret_cast<uint64_t>(signal_info->si_addr);
	} else if (signal_number == SIGILL) {
		info.type = ExceptionType::IllegalInstruction;
	} else {
		ChainToDefault(signal_number);
		return;
	}

	info.rax = static_cast<uint64_t>(gregs[REG_RAX]);
	info.rbx = static_cast<uint64_t>(gregs[REG_RBX]);
	info.rcx = static_cast<uint64_t>(gregs[REG_RCX]);
	info.rdx = static_cast<uint64_t>(gregs[REG_RDX]);
	info.rsi = static_cast<uint64_t>(gregs[REG_RSI]);
	info.rdi = static_cast<uint64_t>(gregs[REG_RDI]);
	info.rbp = static_cast<uint64_t>(gregs[REG_RBP]);
	info.rsp = static_cast<uint64_t>(gregs[REG_RSP]);
	info.r8  = static_cast<uint64_t>(gregs[REG_R8]);
	info.r9  = static_cast<uint64_t>(gregs[REG_R9]);
	info.r10 = static_cast<uint64_t>(gregs[REG_R10]);
	info.r11 = static_cast<uint64_t>(gregs[REG_R11]);
	info.r12 = static_cast<uint64_t>(gregs[REG_R12]);
	info.r13 = static_cast<uint64_t>(gregs[REG_R13]);
	info.r14 = static_cast<uint64_t>(gregs[REG_R14]);
	info.r15 = static_cast<uint64_t>(gregs[REG_R15]);

	const auto handler = g_handler.load(std::memory_order_acquire);
	if (handler != nullptr && handler(info)) {
		return;
	}

	ChainToDefault(signal_number);
}

#endif

#if KYTY_PLATFORM != KYTY_PLATFORM_WINDOWS
// (The signal frame keeps the whole extended state: nothing to count.)
uint64_t ThreadExceptions() noexcept {
	return 0;
}
#endif

bool InstallHandler(Handler handler) {
	if (handler == nullptr) {
		return false;
	}

	uint32_t expected_state = 0;
	if (!g_install_state.compare_exchange_strong(expected_state, 1, std::memory_order_acq_rel)) {
		return expected_state == 2 && g_handler.load(std::memory_order_acquire) == handler;
	}

	g_handler.store(handler, std::memory_order_release);

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	if (AddVectoredExceptionHandler(0, ExceptionFilter) == nullptr) {
		g_handler.store(nullptr, std::memory_order_release);
		g_install_state.store(0, std::memory_order_release);
		printf("AddVectoredExceptionHandler() failed\n");
		return false;
	}
	InstallFatalReports();
#elif defined(__APPLE__)
	struct sigaction sa {};
	sa.sa_sigaction = SignalHandler;
	sa.sa_flags     = SA_SIGINFO | SA_ONSTACK;
	sigemptyset(&sa.sa_mask);
	// The guest signal-dispatch path (KernelRaiseException) interrupts threads with
	// SIGUSR1; block it while a fault is being resolved so a stop-the-world request
	// cannot preempt the handler between the protection fix and the retry.
	sigaddset(&sa.sa_mask, SIGUSR1);

	// macOS raises SIGBUS for protection faults on some paths and SIGSEGV on others;
	// SIGILL covers instructions the host cannot execute (routed to the x64 emulator).
	bool ok = sigaction(SIGSEGV, &sa, nullptr) == 0 && sigaction(SIGBUS, &sa, nullptr) == 0 &&
	          sigaction(SIGILL, &sa, nullptr) == 0;
	if (!ok) {
		g_handler.store(nullptr, std::memory_order_release);
		g_install_state.store(0, std::memory_order_release);
		printf("sigaction() failed to install the host fault handler\n");
		return false;
	}
#else
	struct sigaction action {};
	action.sa_sigaction = SignalHandler;
	sigemptyset(&action.sa_mask);
	action.sa_flags = SA_SIGINFO | SA_RESTART | SA_ONSTACK;

	for (const int signal_number: {SIGSEGV, SIGBUS, SIGILL}) {
		if (::sigaction(signal_number, &action, nullptr) != 0) {
			g_handler.store(nullptr, std::memory_order_release);
			g_install_state.store(0, std::memory_order_release);
			printf("sigaction(%d) failed\n", signal_number);
			return false;
		}
	}
#endif

	g_install_state.store(2, std::memory_order_release);
	return true;
}

#if defined(__APPLE__)
void SetProbeHandler(ProbeHandler /*handler*/) {}
#endif

} // namespace Common::HostException
