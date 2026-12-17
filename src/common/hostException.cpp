#include "common/hostException.h"
#include "common/guardedCopy.h"

#include "common/sampler.h"

#include <atomic>
#include <cstdio>

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
#include <windows.h> // IWYU pragma: keep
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

static thread_local uint64_t t_last_fault_pc = 0;
uint64_t TakeLastFaultPc() noexcept {
	const uint64_t pc = t_last_fault_pc;
	t_last_fault_pc   = 0;
	return pc;
}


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

// A stack overflow kills the process with no trace in the log. Report the faulting address and
// the code addresses found on the stack (emulator-relative "e+", guest "g:") to stderr, using as
// little stack as possible: the handler runs on what is left of it.
static char g_overflow_report[16384];
static void ReportStackOverflow(const CONTEXT* context) noexcept {
	static std::atomic_bool reported {false};
	if (reported.exchange(true)) {
		return;
	}
	const auto base = reinterpret_cast<uint64_t>(GetModuleHandleW(nullptr));
	const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
	const auto* nt  = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
	const auto  end = base + nt->OptionalHeader.SizeOfImage;
	size_t      at  = 0;
	auto        put = [&](const char* text) {
        while (*text != '\0' && at + 1 < sizeof(g_overflow_report)) g_overflow_report[at++] = *text++;
	};
	auto hex = [&](uint64_t value) {
		char digits[17];
		for (int i = 15; i >= 0; i--) {
			digits[i] = "0123456789abcdef"[value & 15u];
			value >>= 4u;
		}
		digits[16] = '\0';
		put(digits);
	};
	put("[stack-overflow] rip=");
	const auto rip = context->Rip;
	if (rip >= base && rip < end) {
		put("e+");
		hex(rip - base);
	} else {
		hex(rip);
	}
	put(" rsp=");
	hex(context->Rsp);
	put(" frames:");
	const auto* stack = reinterpret_cast<const uint64_t*>(context->Rsp);
	MEMORY_BASIC_INFORMATION region {};
	VirtualQuery(stack, &region, sizeof(region));
	const auto region_end =
	    reinterpret_cast<uint64_t>(region.BaseAddress) + static_cast<uint64_t>(region.RegionSize);
	int shown = 0;
	for (uint64_t i = 0; i < 8192 && shown < 160; i++) {
		if (context->Rsp + (i + 1) * 8 > region_end) {
			break;
		}
		const auto value = stack[i];
		if (value >= base && value < end) {
			put(" e+");
			hex(value - base);
			shown++;
		} else if (value >= 0x800000000ull && value < 0x1000000000ull) {
			put(" g:");
			hex(value);
			shown++;
		}
	}
	put("\n");
	DWORD written = 0;
	WriteFile(GetStdHandle(STD_ERROR_HANDLE), g_overflow_report, static_cast<DWORD>(at), &written,
	          nullptr);
	WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), g_overflow_report, static_cast<DWORD>(at), &written,
	          nullptr);
}

namespace {
std::atomic<uint64_t> g_watch_begin {0}, g_watch_end {0}, g_watch_faults {0}, g_write_faults {0};
inline void NoteWatchedWrite(uint64_t vaddr) noexcept {
	g_write_faults.fetch_add(1, std::memory_order_relaxed);
	if (vaddr >= g_watch_begin.load(std::memory_order_relaxed) && vaddr < g_watch_end.load(std::memory_order_relaxed)) {
		g_watch_faults.fetch_add(1, std::memory_order_relaxed);
	}
}
} // namespace

void SetWatchRange(uint64_t begin, uint64_t end) noexcept {
	g_watch_end.store(0);
	g_watch_begin.store(begin);
	g_watch_end.store(end);
}
std::pair<uint64_t, uint64_t> WatchRangeFaults() noexcept {
	return {g_watch_faults.load(), g_write_faults.load()};
}
uint64_t TakeWriteFaults() noexcept {
	return g_write_faults.exchange(0);
}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
// KYTY_FAULT_PCS=1 (off by default): which guest instructions cause the write faults.
// Lock-free open-addressing table keyed by the faulting PC; [fault-pcs] top 20 every 5 s.
namespace FaultPcs {
constexpr uint32_t kSlots      = 4096;
constexpr uint64_t kGuestBase  = 0x900000000ull;
struct Slot {
	std::atomic<uint64_t> pc {0};
	std::atomic<uint64_t> count {0};
	std::atomic<uint64_t> lo {~0ull};
	std::atomic<uint64_t> hi {0};
};
static Slot                  g_slots[kSlots];
static std::atomic<int>      g_enabled {-1};
static std::atomic<uint64_t> g_next_report {0};
static std::atomic<uint64_t> g_total {0};
static std::atomic_flag      g_reporting = ATOMIC_FLAG_INIT;

// Names found with Ghidra (guest offsets, base 0). Filled as functions are identified.
struct Known { uint64_t begin, end; const char* name; };
static const Known g_known[] = {
#include "common/faultPcsNames.inc"
    {0, 0, nullptr}};

static const char* NameOf(uint64_t off) {
	for (const auto& k: g_known) {
		if (k.name != nullptr && off >= k.begin && off < k.end) return k.name;
	}
	return "?";
}

static bool Enabled() {
	int e = g_enabled.load(std::memory_order_relaxed);
	if (e < 0) {
		char buf[8] {};
		e = (GetEnvironmentVariableA("KYTY_FAULT_PCS", buf, sizeof(buf)) > 0 && buf[0] == '1') ? 1 : 0;
		g_enabled.store(e, std::memory_order_relaxed);
		g_next_report.store(GetTickCount64() + 5000);
	}
	return e == 1;
}

static void AtomicMin(std::atomic<uint64_t>& a, uint64_t v) {
	uint64_t c = a.load(std::memory_order_relaxed);
	while (v < c && !a.compare_exchange_weak(c, v, std::memory_order_relaxed)) {}
}
static void AtomicMax(std::atomic<uint64_t>& a, uint64_t v) {
	uint64_t c = a.load(std::memory_order_relaxed);
	while (v > c && !a.compare_exchange_weak(c, v, std::memory_order_relaxed)) {}
}

static void Report(uint64_t now) {
	if (g_reporting.test_and_set(std::memory_order_acquire)) return;
	struct Row { uint64_t pc, count, lo, hi; };
	Row top[20] {};
	uint32_t n = 0;
	uint32_t used = 0;
	for (auto& s: g_slots) {
		const uint64_t pc = s.pc.load(std::memory_order_relaxed);
		if (pc == 0) continue;
		used++;
		const uint64_t c = s.count.exchange(0, std::memory_order_relaxed);
		const uint64_t lo = s.lo.exchange(~0ull, std::memory_order_relaxed);
		const uint64_t hi = s.hi.exchange(0, std::memory_order_relaxed);
		if (c == 0) continue;
		uint32_t i = (n < 20 ? n++ : 20);
		if (i == 20) {
			if (c <= top[19].count) continue;
			i = 19;
		}
		while (i > 0 && top[i - 1].count < c) { top[i] = top[i - 1]; i--; }
		top[i] = {pc, c, lo, hi};
	}
	const double total = static_cast<double>(g_total.exchange(0)) / 5.0;
	std::fprintf(stderr, "[fault-pcs] write faults %.0f/s, distinct PCs %u (top %u):\n", total, used, n);
	for (uint32_t i = 0; i < n; i++) {
		const auto& r   = top[i];
		const bool guest = r.pc >= kGuestBase && r.pc < kGuestBase + 0x100000000ull;
		const uint64_t off = guest ? r.pc - kGuestBase : r.pc;
		std::fprintf(stderr, "[fault-pcs] %2u %s%09llx %8.0f/s  mem %012llx-%012llx (%.1f MB)  %s\n", i + 1,
		             guest ? "game+" : "host ", static_cast<unsigned long long>(off),
		             static_cast<double>(r.count) / 5.0, static_cast<unsigned long long>(r.lo),
		             static_cast<unsigned long long>(r.hi),
		             static_cast<double>(r.hi - r.lo) / (1024.0 * 1024.0), guest ? NameOf(off) : "-");
	}
	g_next_report.store(now + 5000, std::memory_order_relaxed);
	g_reporting.clear(std::memory_order_release);
}

static void Record(uint64_t pc, uint64_t vaddr) {
	if (!Enabled()) return;
	g_total.fetch_add(1, std::memory_order_relaxed);
	uint32_t h = static_cast<uint32_t>((pc * 0x9E3779B97F4A7C15ull) >> 52) & (kSlots - 1);
	for (uint32_t probe = 0; probe < 32; probe++, h = (h + 1) & (kSlots - 1)) {
		auto& s = g_slots[h];
		uint64_t cur = s.pc.load(std::memory_order_relaxed);
		if (cur == 0 && s.pc.compare_exchange_strong(cur, pc, std::memory_order_relaxed)) cur = pc;
		if (cur != pc) continue;
		s.count.fetch_add(1, std::memory_order_relaxed);
		AtomicMin(s.lo, vaddr);
		AtomicMax(s.hi, vaddr);
		break;
	}
	const uint64_t now = GetTickCount64();
	if (now >= g_next_report.load(std::memory_order_relaxed)) Report(now);
}
} // namespace FaultPcs
#endif

static LONG WINAPI ExceptionFilter(PEXCEPTION_POINTERS exception) noexcept {
	auto* exception_record = exception->ExceptionRecord;

	if (exception_record->ExceptionCode == EXCEPTION_STACK_OVERFLOW) {
		ReportStackOverflow(exception->ContextRecord);
		return EXCEPTION_CONTINUE_SEARCH;
	}

	// The sampler's stack unwinder catches its own faults (Common::Sampler::UnwindStack).
	if (Common::Sampler::InUnwind()) {
		return EXCEPTION_CONTINUE_SEARCH;
	}

	if (exception_record->ExceptionCode == DBG_PRINTEXCEPTION_C ||
	    exception_record->ExceptionCode == DBG_PRINTEXCEPTION_WIDE_C) {
		return EXCEPTION_CONTINUE_SEARCH;
	}

	if (exception_record->ExceptionCode == 0x406D1388) {
		// Set a thread name.
		return EXCEPTION_CONTINUE_EXECUTION;
	}

	ExceptionInfo info {};
	info.exception_address = reinterpret_cast<uint64_t>(exception_record->ExceptionAddress);
	info.native_code       = exception_record->ExceptionCode;
	info.native_context    = exception->ContextRecord;

	// (weave) Una copia protegida (Common::GuardedCopy) que llego a una pagina sin acceso se para ahi: nunca es un fallo
	// del juego. Solo compara RIP con la etiqueta de la copia: sin GuardedCopy en marcha (weave apagado) nunca coincide.
	// Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2).
	if (exception_record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && Common::ResumeGuardedCopy(exception->ContextRecord)) {
		return EXCEPTION_CONTINUE_EXECUTION;
	}

	if (exception_record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION) {
		info.type = ExceptionType::AccessViolation;
		switch (exception_record->ExceptionInformation[0]) {
			case 0: info.access_violation_type = AccessViolationType::Read; break;
			case 1: info.access_violation_type = AccessViolationType::Write; break;
			case 8: info.access_violation_type = AccessViolationType::Execute; break;
			default: info.access_violation_type = AccessViolationType::Unknown; break;
		}
		info.access_violation_vaddr = exception_record->ExceptionInformation[1];
		t_last_fault_pc             = info.exception_address;
	} else if (exception_record->ExceptionCode == EXCEPTION_ILLEGAL_INSTRUCTION) {
		info.type = ExceptionType::IllegalInstruction;
	} else {
		return EXCEPTION_CONTINUE_SEARCH;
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
		if (info.access_violation_type == AccessViolationType::Write) {
			NoteWatchedWrite(info.access_violation_vaddr);
			FaultPcs::Record(info.exception_address, info.access_violation_vaddr);
		}
		return EXCEPTION_CONTINUE_EXECUTION;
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
constexpr uint64_t PAGE_FAULT_ERROR_WRITE       = 0x02;
constexpr uint64_t PAGE_FAULT_ERROR_INSTRUCTION = 0x10;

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

} // namespace Common::HostException
