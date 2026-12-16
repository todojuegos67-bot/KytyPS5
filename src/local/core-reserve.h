// Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2). Copyright de sus autores; se distribuye bajo GPL-2 (ver LICENSE).
#pragma once
// The core reservation (Windows; tools/core-reserve, kyty_core_reserve.exe): what the emulator and the helper share.
//
// The weave keeps a processor core for the render thread (LocalPlatform::KeepRenderCoreAlone), which keeps the
// emulator's own threads off it and nobody else's. The helper, started by run-windows.ps1 -ReserveCore with
// administrator rights (the Windows launcher's Experimental page passes it), keeps
// every other program and Windows' own threads off it too, by moving the core into a CPU partition while the game runs.
// The helper makes a section and an event in the session's namespace; the emulator, finding them, writes its process
// id and the core it kept into the section and sets the event. Without a helper neither name exists, and the emulator
// does nothing.

#include <cstdint>

namespace CoreReserve {

inline constexpr wchar_t SECTION_NAME[] = L"Local\\KytyCoreReserve";
inline constexpr wchar_t EVENT_NAME[]   = L"Local\\KytyCoreReserveChanged";
inline constexpr uint32_t VERSION       = 1;

// The helper's state: waiting for a core, the core reserved, ended (the core returned), or a partition call failed
// (the core returned; `status` holds the call's answer).
enum State : uint32_t { WAITING = 0, RESERVED = 1, ENDED = 2, FAILED = 3 };

struct Shared {
	// Written by the helper.
	uint32_t version;       // VERSION
	uint32_t helper_pid;
	uint32_t state;         // State
	int32_t  status;        // the last partition call's NTSTATUS
	uint64_t reserved;      // the CPUs in the partition now (bit n: CPU n of processor group 0)
	// Written by the emulator, then the event set.
	uint32_t emulator_pid;
	uint32_t announcements; // counted up with each
	uint64_t core;          // the render thread's core (bit n: CPU n of processor group 0); 0: none kept
	uint64_t unused[3];
};
static_assert(sizeof(Shared) == 64);

} // namespace CoreReserve
