// kyty_core_reserve.exe (Windows): while the game runs, keeps every other program and Windows' own threads off the
// processor core the emulator keeps for its render thread (src/local/core-reserve.h; run-windows.ps1 -ReserveCore, which
// the Windows launcher's Experimental page passes, starts it with administrator rights before the game).
//
// It does one thing. It waits for an emulator to say which core it kept, moves that core's logical CPUs out of
// Windows' system CPU partition into a partition of its own, and closes that partition when the emulator ends: the
// CPUs are the system's again at once. Threads that may run anywhere then never run on the core; the render thread,
// which the emulator pins to it, still does. Nothing is installed and nothing outlasts this process: the partition is
// not permanent, so Windows deletes it with this process's handle, however the process ends, and a restart of the PC
// always does.
//
// It runs with administrator rights (only an elevated process may create a CPU partition) and is told what to do by a
// process without them, so it takes little on trust:
// - Its only arguments are --dry and --minutes <n>: no path, no program, no command.
// - The announcement must come from a process named kyty_emulator.exe, the first one to announce.
// - The mask must be exactly the logical CPUs of one physical core, not CPU 0's, on a PC with four cores or more.
// - After the move both partitions are read back; anything unexpected closes the partition and ends the helper.
//
// The CPU partition calls are ntdll.dll's, in Windows 11 version 24H2 and later. Microsoft does not document them:
// their argument layouts were read from the kernel (ntoskrnl.exe 10.0.26100), and a malformed call is refused before it
// changes anything.
//
//   kyty_core_reserve [--dry] [--minutes <n>]
//     --dry           everything but the partition calls (needs no administrator rights): to test the hand-over
//     --minutes <n>   how long to wait for an emulator, 1 to 60 (default 5)
//   Exit codes: 0 the emulator ended (or the window was closed); 1 usage; 2 not run as administrator; 3 this Windows
//   has no CPU partitions; 4 another copy is running; 5 its section or event could not be made; 6 a partition call
//   failed; 7 no emulator announced a core.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <sddl.h>
#include <winternl.h>

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#include <iterator>

#include "core-reserve.h"

namespace {

// ---- ntdll.dll's CPU partition calls ----
using NtCreateCpuPartition_t           = LONG(NTAPI*)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, PVOID, ULONG);
using NtSetInformationCpuPartition_t   = LONG(NTAPI*)(HANDLE, ULONG, PVOID, ULONG, PVOID, ULONG, PULONG);
using NtQueryInformationCpuPartition_t = LONG(NTAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);

NtCreateCpuPartition_t           g_create = nullptr;
NtSetInformationCpuPartition_t   g_set    = nullptr;
NtQueryInformationCpuPartition_t g_query  = nullptr;

// (The handle -1 names the system partition, which holds every CPU no other partition has.)
const HANDLE          SYSTEM_PARTITION = reinterpret_cast<HANDLE>(static_cast<intptr_t>(-1));
constexpr ACCESS_MASK PARTITION_ACCESS = 0x3; // read its CPUs 1, move CPUs 2

#pragma pack(push, 8)
struct CpuPartitionMove {      // NtSetInformationCpuPartition, class 0
	HANDLE         source;      // the partition the CPUs leave
	ULONG          reserved;    // 0
	USHORT         count;       // GROUP_AFFINITY entries that follow
	USHORT         pad;
	GROUP_AFFINITY cpus[1];
};
#pragma pack(pop)
static_assert(sizeof(CpuPartitionMove) == 32 && offsetof(CpuPartitionMove, count) == 0xc &&
              offsetof(CpuPartitionMove, cpus) == 0x10);

bool                         g_dry       = false;
HANDLE                       g_partition = nullptr;
uint64_t                     g_reserved  = 0; // the CPUs in the partition (--dry: that would be)
uint64_t                     g_system    = 0; // the system partition's CPUs before the move
int                          g_made      = 0; // partitions made, for their names
volatile CoreReserve::Shared* g_shared   = nullptr;
HANDLE                       g_quit      = nullptr; // the console window closed, Ctrl+C
HANDLE                       g_done      = nullptr; // the core is back: the console handler may return

void Say(const char* format, ...) {
	SYSTEMTIME now;
	GetLocalTime(&now);
	std::printf("%02d:%02d:%02d  ", now.wHour, now.wMinute, now.wSecond);
	va_list arguments;
	va_start(arguments, format);
	std::vprintf(format, arguments);
	va_end(arguments);
	std::printf("\n");
	std::fflush(stdout);
}

void Title(const wchar_t* text) {
	SetConsoleTitleW(text);
}

void Publish(CoreReserve::State state, LONG status) {
	g_shared->reserved = g_reserved;
	g_shared->status   = status;
	g_shared->state    = state;
}

bool Elevated() {
	HANDLE token = nullptr;
	if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token) == 0) return false;
	TOKEN_ELEVATION elevation {};
	DWORD           size = 0;
	const bool      yes  = GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size) != 0 &&
	                       elevation.TokenIsElevated != 0;
	CloseHandle(token);
	return yes;
}

// A partition's CPUs of processor group 0.
LONG PartitionCpus(HANDLE partition, uint64_t& cpus) {
	GROUP_AFFINITY groups[8] {};
	ULONG          size = 0;
	cpus                = 0;
	const LONG status   = g_query(partition, 0, groups, sizeof(groups), &size);
	if (status < 0) return status;
	for (ULONG i = 0; i < size / sizeof(GROUP_AFFINITY) && i < 8; ++i)
		if (groups[i].Group == 0) cpus = static_cast<uint64_t>(groups[i].Mask);
	return status;
}

// Why a mask is not a core this helper reserves, or null: exactly the logical CPUs of one physical core of processor
// group 0, not CPU 0's (Windows sends most interrupts there, and the emulator never keeps it), on a PC with four cores
// or more (the rest of the PC keeps at least three).
const char* CoreRefusal(uint64_t mask) {
	DWORD length = 0;
	GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &length);
	if (length == 0) return "the processor's cores could not be read";
	auto* buffer = static_cast<BYTE*>(std::malloc(length));
	if (buffer == nullptr) return "out of memory";
	int  cores = 0;
	bool match = false;
	if (GetLogicalProcessorInformationEx(RelationProcessorCore,
	                                     reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buffer), &length) != 0)
		for (DWORD offset = 0; offset < length;) {
			const auto* info = reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buffer + offset);
			if (info->Relationship == RelationProcessorCore) {
				++cores;
				for (WORD group = 0; group < info->Processor.GroupCount; ++group)
					if (const auto& cpus = info->Processor.GroupMask[group]; cpus.Group == 0 && cpus.Mask == mask) match = true;
			}
			if (info->Size == 0) break;
			offset += info->Size;
		}
	std::free(buffer);
	if (!match) return "it is not exactly one processor core";
	if ((mask & 1u) != 0) return "it is CPU 0's core";
	if (cores < 4) return "this PC has fewer than four cores";
	return nullptr;
}

// The process that announced, opened to wait for its end, or null: only the kyty_emulator.exe in this program's own
// folder (any program may be named so, and the section is every interactive user's to write).
HANDLE AdoptEmulator(DWORD pid) {
	const HANDLE process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
	if (process == nullptr) {
		Say("Ignored: process %lu could not be opened (error %lu).", pid, GetLastError());
		return nullptr;
	}
	wchar_t path[1024];
	DWORD   size = static_cast<DWORD>(std::size(path));
	if (QueryFullProcessImageNameW(process, 0, path, &size) == 0) size = 0;
	path[size] = L'\0';
	// (This program's own path in the same form, so a subst or mapped drive or a short name compares alike.)
	wchar_t own[1024];
	DWORD   own_size = static_cast<DWORD>(std::size(own));
	if (QueryFullProcessImageNameW(GetCurrentProcess(), 0, own, &own_size) == 0) own_size = 0;
	own[own_size] = L'\0';
	wchar_t* folder = std::wcsrchr(own, L'\\');
	if (folder != nullptr) folder[1] = L'\0';
	const std::wstring expected = std::wstring(own) + L"kyty_emulator.exe";
	if (folder == nullptr || size == 0 || _wcsicmp(path, expected.c_str()) != 0) {
		Say("Ignored: process %lu is not the kyty_emulator.exe beside this program.", pid);
		CloseHandle(process);
		return nullptr;
	}
	return process;
}

// The partition closed and, with it, deleted: its CPUs go back to the system partition. Waits (a second at most) to
// read them there.
void Release() {
	if (g_reserved == 0) return;
	const uint64_t core = g_reserved;
	g_reserved          = 0;
	if (g_partition != nullptr) {
		CloseHandle(g_partition);
		g_partition     = nullptr;
		uint64_t system = 0;
		for (int i = 0; i < 100; ++i) {
			if (PartitionCpus(SYSTEM_PARTITION, system) >= 0 && system == g_system) break;
			Sleep(10);
		}
		if (system == g_system) Say("CPUs 0x%llx returned to every program.", static_cast<unsigned long long>(core));
		else
			Say("CPUs 0x%llx were not read back in the system partition (it holds 0x%llx): restart Windows to return them.",
			    static_cast<unsigned long long>(core), static_cast<unsigned long long>(system));
	} else {
		Say("(--dry) CPUs 0x%llx would be returned.", static_cast<unsigned long long>(core));
	}
	Title(L"Kyty core reservation: waiting");
}

// The core moved into a new partition and both partitions read back. False: a call failed or answered something
// unexpected; the partition is closed.
bool Reserve(uint64_t core) {
	if (g_dry) {
		g_reserved = core;
		Publish(CoreReserve::RESERVED, 0);
		Say("(--dry) CPUs 0x%llx would be reserved.", static_cast<unsigned long long>(core));
		return true;
	}
	LONG status = PartitionCpus(SYSTEM_PARTITION, g_system);
	if (status < 0 || (g_system & core) != core) {
		Say("The system partition does not hold CPUs 0x%llx (it holds 0x%llx, status 0x%08lx): nothing was changed.",
		    static_cast<unsigned long long>(core), static_cast<unsigned long long>(g_system), static_cast<unsigned long>(status));
		Publish(CoreReserve::FAILED, status);
		return false;
	}
	wchar_t name[96];
	std::swprintf(name, std::size(name), L"\\KernelObjects\\CpuPartitions\\KytyCoreReserve-%lu-%d", GetCurrentProcessId(), ++g_made);
	UNICODE_STRING text;
	text.Buffer        = name;
	text.Length        = static_cast<USHORT>(std::wcslen(name) * sizeof(wchar_t));
	text.MaximumLength = text.Length;
	OBJECT_ATTRIBUTES attributes;
	InitializeObjectAttributes(&attributes, &text, OBJ_CASE_INSENSITIVE, nullptr, nullptr);
	HANDLE partition = nullptr;
	status           = g_create(&partition, PARTITION_ACCESS, &attributes, nullptr, 0);
	if (status < 0) {
		Say("The partition could not be made (status 0x%08lx): nothing was changed.", static_cast<unsigned long>(status));
		Publish(CoreReserve::FAILED, status);
		return false;
	}
	g_partition = partition;
	g_reserved  = core; // (Release closes it from here on)
	CpuPartitionMove move {};
	move.source        = SYSTEM_PARTITION;
	move.count         = 1;
	move.cpus[0].Mask  = static_cast<KAFFINITY>(core);
	move.cpus[0].Group = 0;
	ULONG returned     = 0;
	status             = g_set(partition, 0, &move, sizeof(move), nullptr, 0, &returned);
	uint64_t mine = 0, system = 0;
	LONG     read = status;
	if (status >= 0) read = PartitionCpus(partition, mine);
	if (read >= 0) read = PartitionCpus(SYSTEM_PARTITION, system);
	if (status < 0 || read < 0 || mine != core || system != (g_system & ~core)) {
		Say("The move answered status 0x%08lx; the partition holds 0x%llx and the system's 0x%llx (read 0x%08lx).",
		    static_cast<unsigned long>(status), static_cast<unsigned long long>(mine), static_cast<unsigned long long>(system),
		    static_cast<unsigned long>(read));
		Release();
		Publish(CoreReserve::FAILED, status < 0 ? status : read);
		return false;
	}
	Publish(CoreReserve::RESERVED, status);
	Say("CPUs 0x%llx reserved for the render thread. Closing this window returns them.", static_cast<unsigned long long>(core));
	Title(L"Kyty core reservation: reserved (close to return the core)");
	return true;
}

// Ctrl+C or the window closed: the main thread returns the core; wait for it (Windows ends the process a few seconds
// after this returns, and would return the core then anyway).
BOOL WINAPI OnConsole(DWORD) {
	SetEvent(g_quit);
	WaitForSingleObject(g_done, 4000);
	return TRUE;
}

// A named object every interactive user's programs may open with `access` (the emulator runs without administrator
// rights, at medium integrity), and the system and administrators fully.
bool Security(const wchar_t* access, SECURITY_ATTRIBUTES& attributes) {
	wchar_t text[160];
	std::swprintf(text, std::size(text), L"D:(A;;GA;;;SY)(A;;GA;;;BA)(A;;%ls;;;IU)S:(ML;;NW;;;ME)", access);
	attributes = {sizeof(attributes), nullptr, FALSE};
	return ConvertStringSecurityDescriptorToSecurityDescriptorW(text, SDDL_REVISION_1, &attributes.lpSecurityDescriptor, nullptr) != 0;
}

int Usage() {
	std::printf("usage: kyty_core_reserve [--dry] [--minutes <1-60>]\n"
	            "Keeps other programs off the emulator's render thread's core while the game runs.\n"
	            "run-windows.ps1 -ReserveCore starts it (the Windows launcher's Experimental page); it needs administrator\n"
	            "rights.\n");
	return 1;
}

} // namespace

int main(int argc, char** argv) {
	int minutes = 5;
	for (int i = 1; i < argc; ++i) {
		if (std::strcmp(argv[i], "--dry") == 0) g_dry = true;
		else if (std::strcmp(argv[i], "--minutes") == 0 && i + 1 < argc) {
			char* end = nullptr;
			minutes   = static_cast<int>(std::strtol(argv[++i], &end, 10));
			if (*end != '\0' || minutes < 1 || minutes > 60) return Usage();
		} else
			return Usage();
	}
	Title(L"Kyty core reservation");
	if (!g_dry) {
		const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
		g_create = reinterpret_cast<NtCreateCpuPartition_t>(reinterpret_cast<void*>(GetProcAddress(ntdll, "NtCreateCpuPartition")));
		g_set    = reinterpret_cast<NtSetInformationCpuPartition_t>(
		    reinterpret_cast<void*>(GetProcAddress(ntdll, "NtSetInformationCpuPartition")));
		g_query = reinterpret_cast<NtQueryInformationCpuPartition_t>(
		    reinterpret_cast<void*>(GetProcAddress(ntdll, "NtQueryInformationCpuPartition")));
		if (g_create == nullptr || g_set == nullptr || g_query == nullptr) {
			Say("This Windows has no CPU partitions (Windows 11 version 24H2 or later): nothing was changed.");
			return 3;
		}
		if (!Elevated()) {
			Say("Not run as administrator: nothing was changed. (run-windows.ps1 -ReserveCore starts this program; --dry tests it "
			    "without.)");
			return 2;
		}
	}

	// The section and the event, made here and nowhere else: a name that exists already is another copy, or not ours.
	SECURITY_ATTRIBUTES section_security {}, event_security {};
	if (!Security(L"0x20007", section_security) || !Security(L"0x100002", event_security)) { // map and read; set
		Say("The security descriptors could not be made (error %lu).", GetLastError());
		return 5;
	}
	// (The event first: an emulator that finds the section then finds the event too, and its announcement is seen.)
	const HANDLE changed     = CreateEventW(&event_security, FALSE, FALSE, CoreReserve::EVENT_NAME);
	const DWORD  event_error = GetLastError();
	const HANDLE section     = changed != nullptr && event_error != ERROR_ALREADY_EXISTS
	                               ? CreateFileMappingW(INVALID_HANDLE_VALUE, &section_security, PAGE_READWRITE, 0,
	                                                    sizeof(CoreReserve::Shared), CoreReserve::SECTION_NAME)
	                               : nullptr;
	const DWORD section_error = changed != nullptr && event_error != ERROR_ALREADY_EXISTS ? GetLastError() : 0;
	// (Access denied: the name exists and this process may not open it fully, as a copy without administrator rights
	// finds an elevated copy's.)
	if (event_error == ERROR_ALREADY_EXISTS || (changed == nullptr && event_error == ERROR_ACCESS_DENIED) ||
	    (section != nullptr && section_error == ERROR_ALREADY_EXISTS) ||
	    (changed != nullptr && section == nullptr && section_error == ERROR_ACCESS_DENIED)) {
		Say("Another copy is running (or its names are taken): nothing was changed.");
		return 4;
	}
	g_shared = section != nullptr
	               ? static_cast<volatile CoreReserve::Shared*>(MapViewOfFile(section, FILE_MAP_WRITE, 0, 0, sizeof(CoreReserve::Shared)))
	               : nullptr;
	g_quit   = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	g_done   = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	if (changed == nullptr || g_shared == nullptr || g_quit == nullptr || g_done == nullptr) {
		Say("The section or the event could not be made (errors %lu, %lu).", section_error, event_error);
		return 5;
	}
	g_shared->version    = CoreReserve::VERSION;
	g_shared->helper_pid = GetCurrentProcessId();
	Publish(CoreReserve::WAITING, 0);
	SetConsoleCtrlHandler(OnConsole, TRUE);
	Say("Waiting for the emulator to name its render thread's core (%d minutes at most).%s", minutes, g_dry ? " (--dry)" : "");
	Title(L"Kyty core reservation: waiting");

	HANDLE          emulator = nullptr;
	DWORD           pid      = 0;
	int             code     = 0;
	const ULONGLONG deadline = GetTickCount64() + static_cast<ULONGLONG>(minutes) * 60000;
	for (;;) {
		// (The emulator's end ahead of the announcements: the lowest signalled handle wakes the wait, so announcements
		// made over and over can't hold the core past the game.)
		const HANDLE    handles[3] = {g_quit, emulator != nullptr ? emulator : changed, changed};
		const DWORD     count      = emulator != nullptr ? 3 : 2;
		const DWORD     at_changed = count - 1;
		const ULONGLONG now        = GetTickCount64();
		const DWORD     wait       = emulator != nullptr ? INFINITE : now < deadline ? static_cast<DWORD>(deadline - now) : 0;
		const DWORD     woke       = WaitForMultipleObjects(count, handles, FALSE, wait);
		if (woke == WAIT_OBJECT_0) {
			Say("Closed.");
			break;
		}
		if (woke == WAIT_TIMEOUT) {
			Say("No emulator named a core.");
			code = 7;
			break;
		}
		if (emulator != nullptr && woke == WAIT_OBJECT_0 + 1) {
			Say("The emulator ended.");
			break;
		}
		if (woke != WAIT_OBJECT_0 + at_changed) {
			Say("The wait failed (error %lu).", GetLastError());
			code = 5;
			break;
		}
		// An announcement: read once, then checked.
		const DWORD    announced = g_shared->emulator_pid;
		const uint64_t core      = g_shared->core;
		if (emulator == nullptr) {
			// (One that keeps no core is adopted too: this program then reserves nothing and ends with it.)
			emulator = AdoptEmulator(announced);
			if (emulator == nullptr) continue;
			pid = announced;
			Say("Emulator: process %lu.", pid);
		} else if (announced != pid) {
			Say("Ignored: process %lu is not the emulator this helper serves (%lu).", announced, pid);
			continue;
		}
		if (core == g_reserved) {
			if (core == 0) Say("The emulator keeps no core for its render thread: nothing to reserve.");
			continue;
		}
		Release();
		Publish(CoreReserve::WAITING, 0);
		if (core == 0) {
			Say("The emulator let its render thread's core go.");
			continue;
		}
		if (const char* refusal = CoreRefusal(core); refusal != nullptr) {
			Say("CPUs 0x%llx not reserved: %s.", static_cast<unsigned long long>(core), refusal);
			continue;
		}
		if (!Reserve(core)) {
			code = 6;
			break;
		}
	}
	Release();
	if (code != 6) Publish(CoreReserve::ENDED, 0);
	SetEvent(g_done);
	return code;
}
