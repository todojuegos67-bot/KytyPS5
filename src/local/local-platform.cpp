#include "local-platform.h"
#include "guest-lazy-commit.h"
#include "ram-dueno.h" // (ampr-directo)
#include "sim-cpus.h" // (sim-cpus)

#include <algorithm>
#include <bit>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <deque>
#include <filesystem>
#include <iterator>
#include <map>
#include <set>
#include <tuple>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dxgi1_4.h>
#include <psapi.h>
#include <softpub.h>
#include <tlhelp32.h>
#include <wincrypt.h>
#include <wintrust.h>
#include "ram-monton.h" // (ram-monton2)
#pragma comment(lib, "wintrust.lib")
#pragma comment(lib, "crypt32.lib")
#include <atomic>
#include <cstdio>
#include <limits>
#include <fcntl.h>
#include <io.h>
#include <string>
#include <chrono>
#include <thread>
#else
#include <cstdio>
#include <ctime>
#include <dirent.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <string>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <thread>
#include <unistd.h>
#include <x86intrin.h>
#endif

namespace LocalPlatform {

// "1,2,3" or "0,8-15" (a range "a-b" takes a to b, both ends; "15-8" as "8-15") -> bit mask of CPUs 0..63; 0 for an
// empty or invalid list. A range with an end below 0 is skipped; "8-" or "8-x" takes the 8 and stops there. A list with
// no '-' reads as it did before ranges. (Ranges were read as two CPUs before, "0,8-15" as {0, 8}: a Linux tester's
// KYTY_RENDER_CPUS, 16 Nov.)
static uint64_t CpuListMask(const char* list) {
	uint64_t mask = 0;
	if (list == nullptr) return 0;
	for (const char* p = list; *p != '\0';) {
		char* end   = nullptr;
		long  first = std::strtol(p, &end, 10);
		if (end == p) break;
		long last = first;
		if (*end == '-') {
			char*      range_end = nullptr;
			const long to        = std::strtol(end + 1, &range_end, 10);
			if (range_end != end + 1) last = to, end = range_end; // (else the '-' stops the list after `first`)
		}
		if (last < first) std::swap(first, last);
		for (long cpu = first; first >= 0 && cpu <= last && cpu < 64; ++cpu) mask |= uint64_t(1) << cpu;
		p = (*end == ',') ? end + 1 : end;
	}
	return mask;
}

bool LowMemVram() {
	static const bool on = [] {
		const char* text = std::getenv("KYTY_LOWMEM_VRAM");
		return text != nullptr && text[0] == '1';
	}();
	return on;
}

// (up1120, upstream 593ccfc) A CPU list's CPUs as the list gave them, for the start-up lines.
std::string CpuListResolved(const char* list) {
	const uint64_t mask = CpuListMask(list);
	std::string    text;
	for (uint32_t cpu = 0; cpu < 64; ++cpu)
		if ((mask >> cpu) & 1u) text += (text.empty() ? "" : ",") + std::to_string(cpu);
	return text.empty() ? std::string("none") : text;
}

#if defined(_WIN32)

static double FileTimeSeconds(const FILETIME& time) {
	const uint64_t ticks = (uint64_t(time.dwHighDateTime) << 32u) | time.dwLowDateTime;
	return static_cast<double>(ticks) / 1e7;
}

static double HandleCpuSeconds(HANDLE thread) {
	FILETIME creation {}, exit {}, kernel {}, user {};
	if (GetThreadTimes(thread, &creation, &exit, &kernel, &user) == 0) return 0;
	return FileTimeSeconds(kernel) + FileTimeSeconds(user);
}

void SetThreadName(const char* name) {
	wchar_t wide[64] {};
	for (size_t i = 0; name[i] != '\0' && i + 1 < std::size(wide); ++i) wide[i] = static_cast<wchar_t>(name[i]);
	(void)SetThreadDescription(GetCurrentThread(), wide);
}

void ReleaseRedirectedConsole() {
	if (GetConsoleWindow() != nullptr && GetFileType(GetStdHandle(STD_OUTPUT_HANDLE)) == FILE_TYPE_DISK &&
	    GetFileType(GetStdHandle(STD_ERROR_HANDLE)) == FILE_TYPE_DISK)
		(void)FreeConsole();
}

static HANDLE                g_stdout_done = nullptr; // set once the writer has written all the pipe held

void AsyncStdout() {
	const HANDLE original = GetStdHandle(STD_OUTPUT_HANDLE);
	if (original == nullptr || original == INVALID_HANDLE_VALUE || GetFileType(original) != FILE_TYPE_DISK) return;
	// (Its own handle to the file: replacing descriptor 1 closes the one the C runtime holds.)
	HANDLE file = nullptr;
	if (DuplicateHandle(GetCurrentProcess(), original, GetCurrentProcess(), &file, 0, FALSE, DUPLICATE_SAME_ACCESS) == 0)
		return;
	HANDLE read_end = nullptr, write_end = nullptr;
	if (CreatePipe(&read_end, &write_end, nullptr, 4u << 20u) == 0) {
		CloseHandle(file);
		return;
	}
	const int fd = _open_osfhandle(reinterpret_cast<intptr_t>(write_end), _O_TEXT);
	if (fd < 0) {
		CloseHandle(read_end);
		CloseHandle(write_end);
		CloseHandle(file);
		return;
	}
	std::fflush(stdout);
	if (_dup2(fd, _fileno(stdout)) != 0) {
		_close(fd);
		CloseHandle(read_end);
		CloseHandle(file);
		return;
	}
	_close(fd);
	(void)SetStdHandle(STD_OUTPUT_HANDLE, reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(stdout))));
	g_stdout_done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	std::thread([read_end, file] {
		SetThreadName("Kyty.Stdout");
		std::vector<char> buffer(256u << 10u);
		for (DWORD read = 0; ReadFile(read_end, buffer.data(), static_cast<DWORD>(buffer.size()), &read, nullptr) != 0 && read != 0;)
			for (DWORD written = 0, at = 0; at < read; at += written)
				if (WriteFile(file, buffer.data() + at, read - at, &written, nullptr) == 0 || written == 0) break;
		SetEvent(g_stdout_done);
	}).detach();
}

void DrainStdout() {
	static std::atomic<bool> closed {false};
	std::fflush(stdout);
	if (g_stdout_done == nullptr) return;
	// The pipe cannot be polled: a request on its read end waits behind the writer's pending read (a crash report
	// hung there, 10-06). Standard output goes to NUL instead, which closes the pipe's only write end: the writer's
	// read ends once it has taken all the pipe held (not _close: a later write to a closed descriptor would end
	// the process before the writer is done). Bounded: a crash must not hang the end.
	if (!closed.exchange(true)) {
		if (const int nul = _open("NUL", _O_WRONLY); nul >= 0) {
			(void)_dup2(nul, _fileno(stdout));
			_close(nul);
		}
	}
	WaitForSingleObject(g_stdout_done, 2000);
}

uint32_t ThreadId() {
	return static_cast<uint32_t>(GetCurrentThreadId());
}


// (ds-perf-1031) KYTY_VCACHE_PIN (default 1 in the experimental build; 0: off): on a CPU whose L3 caches differ in
// size (Ryzen X3D with two CCDs: 96 MiB vs 32 MiB), KYTY_RENDER_CPUS set, when unset, to the larger cache's CPUs
// without CPU 0's core: the memory-latency-bound render thread there, the background compile/prefetch threads
// (which keep off KYTY_RENDER_CPUS) on the other CCD. Nothing on a CPU with one L3 size.
void AutoVcacheRenderCpus() {
	const char* pin = std::getenv("KYTY_VCACHE_PIN");
	if (pin != nullptr && pin[0] == '0') { std::printf("VCache pin: off (KYTY_VCACHE_PIN=0)\n"); return; }
	if (const char* cpus = std::getenv("KYTY_RENDER_CPUS"); cpus != nullptr && *cpus != '\0') {
		std::printf("VCache pin: KYTY_RENDER_CPUS=%s given: kept\n", cpus);
		return;
	}
	DWORD size = 0;
	(void)GetLogicalProcessorInformationEx(RelationCache, nullptr, &size);
	if (size == 0) return;
	std::vector<uint8_t> buffer(size);
	auto* first = reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buffer.data());
	if (!GetLogicalProcessorInformationEx(RelationCache, first, &size)) return;
	uint64_t best_mask = 0, best_size = 0, min_size = ~uint64_t(0);
	int      l3s = 0;
	for (DWORD offset = 0; offset < size;) {
		const auto* info = reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buffer.data() + offset);
		if (info->Size == 0) break;
		if (info->Relationship == RelationCache && info->Cache.Level == 3 && info->Cache.GroupMask.Group == 0) {
			++l3s;
			const uint64_t bytes = info->Cache.CacheSize;
			min_size = std::min(min_size, bytes);
			if (bytes > best_size) best_size = bytes, best_mask = static_cast<uint64_t>(info->Cache.GroupMask.Mask);
		}
		offset += info->Size;
	}
	if (l3s < 2 || best_size == min_size || best_mask == 0) {
		std::printf("VCache pin: not used (%d L3 caches of one size)\n", l3s);
		return;
	}
	if (best_mask & 1u) best_mask &= ~uint64_t(3); // (CPU 0's core: most interrupts land there)
	std::string list;
	for (int cpu = 0; cpu < 64; ++cpu)
		if ((best_mask >> cpu) & 1u) list += (list.empty() ? "" : ",") + std::to_string(cpu);
	if (list.empty()) return;
	(void)_putenv_s("KYTY_RENDER_CPUS", list.c_str());
	std::printf("VCache pin: render thread on the %llu MiB L3 CPUs %s (other L3: %llu MiB; KYTY_VCACHE_PIN=0: off)\n",
	            static_cast<unsigned long long>(best_size >> 20), list.c_str(), static_cast<unsigned long long>(min_size >> 20));
	std::fflush(stdout);
}

void PinThreadToCpuList(const char* list) {
	if (const auto mask = CpuListMask(list); mask != 0) (void)SetThreadAffinityMask(GetCurrentThread(), DWORD_PTR(mask));
}

bool PinThreadHandleToCpuList(uint64_t handle, const char* list) {
	const auto mask = CpuListMask(list);
	return handle != 0 && mask != 0 &&
	       SetThreadAffinityMask(reinterpret_cast<HANDLE>(handle), DWORD_PTR(mask)) != 0;
}

// CPU set ids of the logical processors in the mask (all of them for mask 0 = no restriction).
static bool SetProcessDefaultCpuMask(uint64_t mask) {
	if (mask == 0) return SetProcessDefaultCpuSets(GetCurrentProcess(), nullptr, 0) != 0;
	ULONG length = 0;
	(void)GetSystemCpuSetInformation(nullptr, 0, &length, GetCurrentProcess(), 0);
	std::vector<uint8_t> buffer(length);
	auto* first = reinterpret_cast<SYSTEM_CPU_SET_INFORMATION*>(buffer.data());
	if (length == 0 || !GetSystemCpuSetInformation(first, length, &length, GetCurrentProcess(), 0)) return false;
	std::vector<ULONG> ids;
	for (ULONG offset = 0; offset < length;) {
		const auto* info = reinterpret_cast<const SYSTEM_CPU_SET_INFORMATION*>(buffer.data() + offset);
		if (info->Type == CpuSetInformation && info->CpuSet.Group == 0 && info->CpuSet.LogicalProcessorIndex < 64 &&
		    (mask >> info->CpuSet.LogicalProcessorIndex) & 1u)
			ids.push_back(info->CpuSet.Id);
		offset += info->Size;
	}
	return !ids.empty() && SetProcessDefaultCpuSets(GetCurrentProcess(), ids.data(), static_cast<ULONG>(ids.size())) != 0;
}

bool SetProcessDefaultCpuList(const char* list) {
	return SetProcessDefaultCpuMask(CpuListMask(list));
}

uint64_t CurrentThreadHandle() {
	HANDLE handle = OpenThread(THREAD_QUERY_INFORMATION | THREAD_SET_INFORMATION | THREAD_SUSPEND_RESUME |
	                               THREAD_GET_CONTEXT,
	                           FALSE, GetCurrentThreadId());
	return reinterpret_cast<uint64_t>(handle);
}

uint64_t OpenThreadForSampling(uint32_t thread_id) {
	HANDLE handle = OpenThread(THREAD_QUERY_INFORMATION | THREAD_SET_INFORMATION | THREAD_SUSPEND_RESUME |
	                               THREAD_GET_CONTEXT,
	                           FALSE, thread_id);
	return reinterpret_cast<uint64_t>(handle);
}

void CloseThreadForSampling(uint64_t handle) {
	if (handle != 0) CloseHandle(reinterpret_cast<HANDLE>(handle));
}

// Unwind tables of the loaded images, collected before sampling: the sampler must not take
// loader or function-table locks (RtlLookupFunctionEntry does) while the sampled thread,
// which may hold them, is suspended. RtlVirtualUnwind itself takes no lock.
namespace {
struct UnwindImage {
	uint64_t                base = 0, end = 0;
	const RUNTIME_FUNCTION* table = nullptr;
	size_t                  count = 0;
};
std::vector<UnwindImage> g_unwind_images;
// PrepareSampling and SampleThread from several diagnostics at once (a live prof, KYTY_STALL_DUMP_MS's watch, the scene
// guard's dump, the black box's stall dump): one at a time, so no walk reads the tables while another rebuilds them.
// Taken before a thread is suspended and released after it is resumed (never waited for while one is suspended).
std::mutex g_sampling_mutex;

const RUNTIME_FUNCTION* FindUnwindEntry(uint64_t pc, uint64_t* image_base) {
	for (const auto& image: g_unwind_images) {
		if (pc < image.base || pc >= image.end) continue;
		const auto rva = static_cast<DWORD>(pc - image.base);
		size_t     lo = 0, hi = image.count;
		while (lo < hi) {
			const size_t mid = (lo + hi) / 2;
			if (image.table[mid].EndAddress <= rva) lo = mid + 1;
			else hi = mid;
		}
		if (lo == image.count || image.table[lo].BeginAddress > rva) return nullptr;
		*image_base = image.base;
		// Chained entries (UNW_FLAG_CHAININFO) are resolved by UnwindFrame.
		return &image.table[lo];
	}
	return nullptr;
}

// One frame of RtlVirtualUnwind's algorithm (epilogue emulation, else the unwind codes of the
// function and its chain) with every stack read inside [low, high): a sample can catch a thread at
// an instruction its unwind data does not describe, and RtlVirtualUnwind then reads wherever a
// stale frame register points (a profiling run died reading 3.6 KiB above the render stack's top).
// XMM saves are not read (they never steer the unwind). False ends the walk.
bool UnwindFrame(uint64_t image_base, const RUNTIME_FUNCTION* entry, CONTEXT* context, uint64_t low, uint64_t high) {
	// x64 unwind operation codes (not in the SDK headers).
	enum : uint32_t {
		UWOP_PUSH_NONVOL      = 0,
		UWOP_ALLOC_LARGE      = 1,
		UWOP_ALLOC_SMALL      = 2,
		UWOP_SET_FPREG        = 3,
		UWOP_SAVE_NONVOL      = 4,
		UWOP_SAVE_NONVOL_FAR  = 5,
		UWOP_SAVE_XMM128      = 8,
		UWOP_SAVE_XMM128_FAR  = 9,
		UWOP_PUSH_MACHFRAME   = 10,
	};
	DWORD64*   registers = &context->Rax;
	const auto read      = [&](uint64_t address, uint64_t* value) {
        if (address < low || high < 8 || address > high - 8) return false;
        *value = *reinterpret_cast<const uint64_t*>(address);
        return true;
	};
	const uint64_t pc    = context->Rip;
	const auto*    info  = reinterpret_cast<const uint8_t*>(image_base + entry->UnwindData);
	const uint32_t count = info[2], frame_register = info[3] & 0x0fu;
	const auto*    codes = reinterpret_cast<const uint16_t*>(info + 4);
	if ((info[0] & 7u) != 1 && (info[0] & 7u) != 2) return false;
	const auto slots = [](uint32_t op, uint32_t op_info) -> uint32_t {
		switch (op) {
			case UWOP_ALLOC_LARGE: return op_info != 0 ? 3 : 2;
			case UWOP_SAVE_NONVOL:
			case UWOP_SAVE_XMM128: return 2;
			case UWOP_SAVE_NONVOL_FAR:
			case UWOP_SAVE_XMM128_FAR: return 3;
			default: return 1; // version 2 epilogue descriptors take one slot each
		}
	};
	auto prolog_offset = static_cast<uint32_t>(pc - (image_base + entry->BeginAddress));
	uint64_t frame     = context->Rsp;
	if (frame_register != 0) {
		bool established = prolog_offset >= info[1] || ((info[0] >> 3) & UNW_FLAG_CHAININFO) != 0;
		for (uint32_t i = 0; !established && i < count; i += slots((codes[i] >> 8) & 0x0fu, codes[i] >> 12)) {
			if (((codes[i] >> 8) & 0x0fu) == UWOP_SET_FPREG) {
				established = prolog_offset >= (codes[i] & 0xffu);
				break;
			}
		}
		if (established) frame = registers[frame_register] - (info[3] >> 4u) * 16ull;
	}
	// An epilogue (add rsp / lea rsp,[fp], pops, then ret or a jump out) is emulated forward.
	const auto* next          = reinterpret_cast<const uint8_t*>(pc);
	const auto  rex           = [](uint8_t byte) { return (byte & 0xf0u) == 0x40u; };
	uint64_t    epilogue_rsp  = context->Rsp;
	if (next[0] == 0x48 && next[1] == 0x83 && next[2] == 0xc4) {
		epilogue_rsp += static_cast<int8_t>(next[3]);
		next += 4;
	} else if (next[0] == 0x48 && next[1] == 0x81 && next[2] == 0xc4) {
		int32_t displacement = 0;
		std::memcpy(&displacement, next + 3, 4);
		epilogue_rsp += displacement;
		next += 7;
	} else if ((next[0] & 0xfeu) == 0x48 && next[1] == 0x8d) {
		const uint32_t base = ((next[0] & 1u) << 3u) | (next[2] & 7u);
		if (base != 0 && base == frame_register) {
			if ((next[2] & 0xf8u) == 0x60) {
				epilogue_rsp = registers[base] + static_cast<int8_t>(next[3]);
				next += 4;
			} else if ((next[2] & 0xf8u) == 0xa0) {
				int32_t displacement = 0;
				std::memcpy(&displacement, next + 3, 4);
				epilogue_rsp = registers[base] + displacement;
				next += 7;
			}
		}
	}
	const auto* pops = next;
	while ((next[0] & 0xf8u) == 0x58 || (rex(next[0]) && (next[1] & 0xf8u) == 0x58)) next += (next[0] & 0xf8u) == 0x58 ? 1 : 2;
	bool epilogue = next[0] == 0xc3 || next[0] == 0xc2 || (next[0] == 0xf3 && next[1] == 0xc3) ||
	                (next[0] == 0xff && next[1] == 0x25) || (rex(next[0]) && next[1] == 0xff && (next[2] & 0x38u) == 0x20);
	if (next[0] == 0xeb || next[0] == 0xe9) {
		// A jump out of the function (or to its start) is a tail call.
		int32_t displacement = 0;
		if (next[0] == 0xeb) displacement = static_cast<int8_t>(next[1]);
		else std::memcpy(&displacement, next + 1, 4);
		const uint64_t target = reinterpret_cast<uint64_t>(next) + (next[0] == 0xeb ? 2 : 5) + displacement - image_base;
		epilogue = target < entry->BeginAddress || target >= entry->EndAddress ||
		           (target == entry->BeginAddress && ((info[0] >> 3) & UNW_FLAG_CHAININFO) == 0);
	}
	if (epilogue) {
		uint64_t rsp = epilogue_rsp;
		for (next = pops; (next[0] & 0xf8u) == 0x58 || (rex(next[0]) && (next[1] & 0xf8u) == 0x58);) {
			const bool     extended = (next[0] & 0xf8u) != 0x58;
			const uint32_t reg      = (extended ? ((next[0] & 1u) << 3u) | (next[1] & 7u) : (next[0] & 7u));
			uint64_t       value    = 0;
			if (!read(rsp, &value)) return false;
			registers[reg] = value;
			rsp += 8;
			next += extended ? 2 : 1;
		}
		uint64_t ret = 0;
		if (!read(rsp, &ret)) return false;
		context->Rip = ret;
		context->Rsp = rsp + 8;
		return true;
	}
	// The unwind codes the thread has executed, through the chain of the function's fragments.
	bool machine_frame = false;
	for (int chain = 0; chain < 32; ++chain) {
		info                 = reinterpret_cast<const uint8_t*>(image_base + entry->UnwindData);
		codes                = reinterpret_cast<const uint16_t*>(info + 4);
		const uint32_t total = info[2];
		prolog_offset        = static_cast<uint32_t>(pc - (image_base + entry->BeginAddress));
		for (uint32_t i = 0; i < total;) {
			const uint32_t op = (codes[i] >> 8) & 0x0fu, op_info = codes[i] >> 12;
			if (prolog_offset < (codes[i] & 0xffu) || op == UWOP_SAVE_XMM128 || op == UWOP_SAVE_XMM128_FAR ||
			    op == 6 /* version 2 epilogue descriptor */) {
				i += slots(op, op_info);
				continue;
			}
			uint64_t value = 0;
			switch (op) {
				case UWOP_PUSH_NONVOL:
					if (!read(context->Rsp, &value)) return false;
					registers[op_info] = value;
					context->Rsp += 8;
					break;
				case UWOP_ALLOC_LARGE:
					if (i + slots(op, op_info) > total) return false;
					context->Rsp += op_info != 0 ? codes[i + 1] | (uint64_t(codes[i + 2]) << 16u) : codes[i + 1] * 8ull;
					break;
				case UWOP_ALLOC_SMALL: context->Rsp += op_info * 8ull + 8; break;
				case UWOP_SET_FPREG: context->Rsp = registers[info[3] & 0x0fu] - (info[3] >> 4u) * 16ull; break;
				case UWOP_SAVE_NONVOL:
				case UWOP_SAVE_NONVOL_FAR: {
					if (i + slots(op, op_info) > total) return false;
					const uint64_t offset = op == UWOP_SAVE_NONVOL ? codes[i + 1] * 8ull
					                                               : codes[i + 1] | (uint64_t(codes[i + 2]) << 16u);
					if (!read(frame + offset, &value)) return false;
					registers[op_info] = value;
					break;
				}
				case UWOP_PUSH_MACHFRAME: {
					const uint64_t base = context->Rsp + (op_info != 0 ? 8 : 0);
					uint64_t       rsp  = 0;
					if (!read(base, &value) || !read(base + 24, &rsp)) return false;
					context->Rip  = value;
					context->Rsp  = rsp;
					machine_frame = true;
					break;
				}
				default: return false;
			}
			i += slots(op, op_info);
		}
		if (((info[0] >> 3) & UNW_FLAG_CHAININFO) == 0) break;
		entry = reinterpret_cast<const RUNTIME_FUNCTION*>(codes + ((total + 1) & ~1u));
	}
	if (machine_frame) return true;
	uint64_t ret = 0;
	if (!read(context->Rsp, &ret)) return false;
	context->Rip = ret;
	context->Rsp += 8;
	return true;
}
} // namespace

void PrepareSampling() {
	std::lock_guard lock(g_sampling_mutex);
	g_unwind_images.clear();
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
	if (snapshot == INVALID_HANDLE_VALUE) return;
	MODULEENTRY32W entry {};
	entry.dwSize = sizeof(entry);
	for (BOOL ok = Module32FirstW(snapshot, &entry); ok; ok = Module32NextW(snapshot, &entry)) {
		const auto base = reinterpret_cast<uint64_t>(entry.modBaseAddr);
		const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
		if (dos->e_magic != IMAGE_DOS_SIGNATURE) continue;
		const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
		if (nt->Signature != IMAGE_NT_SIGNATURE ||
		    nt->OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_EXCEPTION)
			continue;
		const auto& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
		if (directory.VirtualAddress == 0 || directory.Size < sizeof(RUNTIME_FUNCTION)) continue;
		g_unwind_images.push_back({base, base + entry.modBaseSize,
		                           reinterpret_cast<const RUNTIME_FUNCTION*>(base + directory.VirtualAddress),
		                           directory.Size / sizeof(RUNTIME_FUNCTION)});
	}
	CloseHandle(snapshot);
}

bool SampleThread(uint64_t handle, uint64_t stack_low, uint64_t stack_high, uint64_t* out, size_t words) {
	auto* thread = reinterpret_cast<HANDLE>(handle);
	if (thread == nullptr || words < 2) return false;
	std::lock_guard lock(g_sampling_mutex);
	if (SuspendThread(thread) == static_cast<DWORD>(-1)) return false;
	CONTEXT context {};
	context.ContextFlags = CONTEXT_FULL;
	const bool got       = GetThreadContext(thread, &context) != 0;
	if (got && stack_high == 0) {
		// Unknown stack (a guest thread on its own stack): walk only inside the committed
		// region that holds rsp, so no read can fault while the thread is suspended.
		MEMORY_BASIC_INFORMATION region {};
		if (VirtualQuery(reinterpret_cast<const void*>(context.Rsp), &region, sizeof(region)) != 0 &&
		    region.State == MEM_COMMIT) {
			stack_low  = context.Rsp;
			stack_high = reinterpret_cast<uint64_t>(region.BaseAddress) + region.RegionSize;
		}
	}
	if (got) {
		// Layout of the Linux SIGPROF sampler: pc, then callers. With unwind tables
		// (PrepareSampling) the callers come from the unwind codes (UnwindFrame), so frames
		// without a frame pointer (ntdll, the driver, leaf code) are walked too; code without
		// unwind data (guest code) ends the walk with the word at rsp and the frame-pointer chain.
		// Only [rsp, stack top) is read: the pages below rsp may be uncommitted.
		stack_low = std::max(stack_low, static_cast<uint64_t>(context.Rsp));
		for (size_t i = 0; i < words; ++i) out[i] = 0;
		out[0]      = context.Rip;
		size_t next = 1;
		for (int depth = 0; next < words && depth < 64; ++depth) {
			const uint64_t rsp = context.Rsp;
			if (rsp < stack_low || rsp + 8 > stack_high) break;
			uint64_t    image_base = 0;
			const auto* entry      = g_unwind_images.empty() ? nullptr : FindUnwindEntry(context.Rip, &image_base);
			if (entry == nullptr) {
				// No unwind data: the word at rsp (a leaf's caller), then frame pointers.
				if (next < words) out[next++] = *reinterpret_cast<const uint64_t*>(rsp);
				uint64_t rbp = context.Rbp;
				while (next < words) {
					if (rbp < rsp || rbp >= stack_high || stack_high - rbp < 16 || (rbp & 7u) != 0) break;
					const auto* frame = reinterpret_cast<const uint64_t*>(rbp);
					out[next++]       = frame[1];
					rbp               = frame[0] <= rbp ? 0 : frame[0];
				}
				break;
			}
			if (!UnwindFrame(image_base, entry, &context, stack_low, stack_high) || context.Rip == 0 ||
			    context.Rsp <= rsp)
				break;
			out[next++] = context.Rip;
		}
	}
	ResumeThread(thread);
	return got;
}

bool ModuleOf(const void* address, uint64_t* base, char* path, size_t path_size) {
	HMODULE module = nullptr;
	if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
	                       static_cast<LPCSTR>(address), &module) == 0)
		return false;
	*base = reinterpret_cast<uint64_t>(module);
	if (path_size != 0 && GetModuleFileNameA(module, path, static_cast<DWORD>(path_size)) == 0) path[0] = '\0';
	return true;
}

double ThreadCpuSeconds(uint64_t handle) {
	return handle != 0 ? HandleCpuSeconds(reinterpret_cast<HANDLE>(handle)) : 0;
}

uint64_t CurrentThreadCycles() {
	ULONG64 cycles = 0;
	return QueryThreadCycleTime(GetCurrentThread(), &cycles) != 0 ? cycles : 0;
}

int CurrentThreadPriority() {
	return GetThreadPriority(GetCurrentThread());
}

NormalPriority::NormalPriority() {
	m_saved   = GetThreadPriority(GetCurrentThread());
	m_changed = m_saved != THREAD_PRIORITY_ERROR_RETURN && m_saved > THREAD_PRIORITY_NORMAL &&
	          SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL) != 0;
}

NormalPriority::~NormalPriority() {
	if (m_changed) (void)SetThreadPriority(GetCurrentThread(), m_saved);
}

// (tej) The CPU the calling thread runs on; the CPUs of its core (SMT siblings) and of its L3; the calling thread's
// affinity set to a mask (within the process's).
uint32_t CurrentCpu() {
	return static_cast<uint32_t>(GetCurrentProcessorNumber());
}

static uint64_t RelationMaskOfCpu(LOGICAL_PROCESSOR_RELATIONSHIP relation, uint32_t cpu) {
	if (cpu >= 64) return 0;
	DWORD size = 0;
	(void)GetLogicalProcessorInformationEx(relation, nullptr, &size);
	if (size == 0) return 0;
	std::vector<uint8_t> buffer(size);
	if (!GetLogicalProcessorInformationEx(relation, reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buffer.data()),
	                                      &size))
		return 0;
	for (DWORD offset = 0; offset < size;) {
		const auto* info = reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buffer.data() + offset);
		if (info->Size == 0) break;
		uint64_t mask = 0;
		if (info->Relationship == RelationProcessorCore && relation == RelationProcessorCore &&
		    info->Processor.GroupMask[0].Group == 0)
			mask = static_cast<uint64_t>(info->Processor.GroupMask[0].Mask);
		if (info->Relationship == RelationCache && relation == RelationCache && info->Cache.Level == 3 &&
		    info->Cache.GroupMask.Group == 0)
			mask = static_cast<uint64_t>(info->Cache.GroupMask.Mask);
		if ((mask >> cpu) & 1u) return mask;
		offset += info->Size;
	}
	return 0;
}

uint64_t CoreMaskOfCpu(uint32_t cpu) {
	return RelationMaskOfCpu(RelationProcessorCore, cpu);
}

uint64_t L3MaskOfCpu(uint32_t cpu) {
	return RelationMaskOfCpu(RelationCache, cpu);
}

uint64_t CpuListToMask(const char* list) {
	return CpuListMask(list);
}

bool SetCurrentThreadMask(uint64_t mask) {
	DWORD_PTR process = 0, system = 0;
	if (mask == 0 || GetProcessAffinityMask(GetCurrentProcess(), &process, &system) == 0) return false;
	const auto m = static_cast<DWORD_PTR>(mask) & process;
	return m != 0 && SetThreadAffinityMask(GetCurrentThread(), m) != 0;
}

uint64_t PerformanceCpuMask() {
	ULONG length = 0;
	(void)GetSystemCpuSetInformation(nullptr, 0, &length, GetCurrentProcess(), 0);
	if (length == 0) return 0;
	std::vector<uint8_t> buffer(length);
	auto* first = reinterpret_cast<SYSTEM_CPU_SET_INFORMATION*>(buffer.data());
	if (!GetSystemCpuSetInformation(first, length, &length, GetCurrentProcess(), 0)) return 0;
	uint64_t masks[256] {};
	int      best = -1;
	for (ULONG offset = 0; offset < length;) {
		const auto* info = reinterpret_cast<const SYSTEM_CPU_SET_INFORMATION*>(buffer.data() + offset);
		if (info->Size == 0) break;
		if (info->Type == CpuSetInformation && info->CpuSet.Group == 0 && info->CpuSet.LogicalProcessorIndex < 64) {
			const int cls = info->CpuSet.EfficiencyClass;
			masks[cls] |= uint64_t {1} << info->CpuSet.LogicalProcessorIndex;
			best = std::max(best, cls);
		}
		offset += info->Size;
	}
	return best >= 0 ? masks[best] : 0;
}

bool ProcessCpusIdleTime(uint64_t* idle_100ns, uint64_t* cpus) {
	// NtQuerySystemInformation's SystemProcessorPerformanceInformation (8): each processor of the calling thread's group.
	struct ProcessorTimes {
		LARGE_INTEGER idle, kernel, user, dpc, interrupt;
		ULONG         interrupts;
	};
	using Query             = LONG(NTAPI*)(ULONG, PVOID, ULONG, PULONG);
	static const auto query = reinterpret_cast<Query>(
	    reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation")));
	DWORD_PTR process = 0, system = 0;
	if (query == nullptr || GetProcessAffinityMask(GetCurrentProcess(), &process, &system) == 0) return false;
	ProcessorTimes times[64];
	ULONG          returned = 0;
	if (query(8, times, sizeof(times), &returned) < 0) return false;
	uint64_t idle = 0, mask = 0;
	for (size_t i = 0; i < std::min<size_t>(returned / sizeof(ProcessorTimes), 64); ++i) {
		if (((process >> i) & 1u) == 0) continue;
		idle += static_cast<uint64_t>(times[i].idle.QuadPart);
		mask |= uint64_t {1} << i;
	}
	*idle_100ns = idle;
	*cpus       = mask;
	return mask != 0;
}

static std::vector<ULONG> CpuSetIds(uint64_t mask); // (below: ds-pc-port47)

// (nucleo) Each CPU's idle time (100 ns units; NtQuerySystemInformation 8, the calling thread's group), CPUs 0..count-1.
bool CpuIdleTimes(uint64_t* idle_100ns, uint32_t count) {
	struct ProcessorTimes {
		LARGE_INTEGER idle, kernel, user, dpc, interrupt;
		ULONG         interrupts;
	};
	using Query             = LONG(NTAPI*)(ULONG, PVOID, ULONG, PULONG);
	static const auto query = reinterpret_cast<Query>(
	    reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation")));
	if (query == nullptr || idle_100ns == nullptr) return false;
	ProcessorTimes times[64];
	ULONG          returned = 0;
	if (query(8, times, sizeof(times), &returned) < 0) return false;
	const size_t have = std::min<size_t>(returned / sizeof(ProcessorTimes), 64);
	for (uint32_t i = 0; i < count; ++i) idle_100ns[i] = i < have ? static_cast<uint64_t>(times[i].idle.QuadPart) : 0;
	return have != 0;
}

// (nucleo) The process's affinity mask (group 0; 0: unknown).
uint64_t ProcessAffinityCpuMask() {
	DWORD_PTR process = 0, system = 0;
	if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system) == 0) return 0;
	return static_cast<uint64_t>(process);
}

// (nucleo) The process's default CPU set (0: none, every CPU) and the calling thread's own CPU set (0: none, it
// follows the process's default).
bool SetProcessDefaultCpus(uint64_t mask) {
	return SetProcessDefaultCpuMask(mask);
}

bool SetCurrentThreadCpus(uint64_t mask) {
	if (mask == 0) return SetThreadSelectedCpuSets(GetCurrentThread(), nullptr, 0) != 0;
	const auto ids = CpuSetIds(mask);
	return !ids.empty() && SetThreadSelectedCpuSets(GetCurrentThread(), ids.data(), static_cast<ULONG>(ids.size())) != 0;
}

namespace {
struct KeptFile {
	HANDLE   handle     = INVALID_HANDLE_VALUE;
	uint64_t size       = 0;
	bool     prefetched = false;
	bool     ahead      = false; // opened by FollowKeptFiles's threads, not read by the game yet
};
std::mutex                                g_kept_files_mutex;
std::unordered_map<std::string, KeptFile> g_kept_files; // (never closed: the game's files, read-only)

std::wstring WidePath(const std::string& path) {
	const int wide_size = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
	if (wide_size <= 0) return {};
	std::wstring wide(static_cast<size_t>(wide_size), L' ');
	MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wide.data(), wide_size);
	return wide;
}

// PrefetchKeptFile's thread: the files queued, each read through once in 1 MiB pieces at background priority (low I/O
// priority too: the game's own reads go first) and by a handle of its own (a synchronous handle runs one read at a
// time, so the game's next read would wait behind a piece of this one; the cache is the file's, whatever the handle).
std::mutex              g_prefetch_mutex;
std::condition_variable g_prefetch_ready;
std::vector<std::wstring> g_prefetch_queue;

void PrefetchThread() {
	SetThreadName("Kyty.FilePrefetch");
	SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
	std::vector<uint8_t> piece(1u << 20u);
	for (;;) {
		std::wstring path;
		{
			std::unique_lock lock(g_prefetch_mutex);
			g_prefetch_ready.wait(lock, [] { return !g_prefetch_queue.empty(); });
			path = std::move(g_prefetch_queue.front());
			g_prefetch_queue.erase(g_prefetch_queue.begin());
		}
		HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
		                          FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
		if (file == INVALID_HANDLE_VALUE) continue;
		DWORD      got   = 0;
		uint64_t   total = 0;
		const auto begin = std::chrono::steady_clock::now();
		while (ReadFile(file, piece.data(), static_cast<DWORD>(piece.size()), &got, nullptr) != 0 && got != 0) total += got;
		CloseHandle(file);
		// KYTY_APR_LOG (libAmpr.cpp's): each file read through.
		static const bool log_reads = std::getenv("KYTY_APR_LOG") != nullptr;
		if (log_reads)
			std::printf("APRPREFETCH %llu bytes %.1f ms %ls\n", static_cast<unsigned long long>(total),
			            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count(), path.c_str());
	}
}
} // namespace

// FollowKeptFiles: the recorded opens and the files queued for the openers. A 16 GB laptop loading 1-1 opened 28,528
// files for 31,390 reads, one after another on the game's file thread (0.9 ms a read at the median, 11 ms at p90:
// metadata and the antivirus's scan of each first open); its file thread was 60% in CreateFileW over the ~100 s
// loading fog.
struct FileFollow {
	std::mutex                                mutex; // (never held with g_kept_files_mutex)
	std::condition_variable                   ready;
	std::unordered_map<std::string, uint32_t> index; // host path -> place in the recording
	std::vector<const std::string*>           paths; // index's keys in recorded order
	std::vector<uint8_t>                      queued; // per place: queued, opened or opened by the game
	std::deque<uint32_t>                      queue;
	std::string                               root; // (with its separator)
	FILE*                                     out       = nullptr;
	uint32_t                                  unflushed = 0;
	bool                                      on        = false;
};
FileFollow g_follow;
// The opens wait (metadata, the antivirus), each thread one at a time: the 1-1 fog took 28.5-30.7 s with 4 threads and
// windows of 256, 24.3 s with 8 and 512, 17.6-20.6 s with 16 and 1024, 18.8 s with 32 and 2048. (KYTY_FILE_FOLLOW_WINDOW,
// KYTY_FILE_FOLLOW_THREADS: other counts.)
uint32_t g_follow_window = 1024, g_follow_threads = 16;
// (upstream chenxiao07 dfeac9cb, issue #249) The files kept open at most before the openers stop opening ahead (the
// game's own opens are never held back). A player's loads stuck in the fog for good after a world change with 64,481
// files open, about 2^16 (the drive took no more, it seems), and went through with the read-ahead off. Lowered when an
// open of the game's fails (CloseFilesOpenedAhead). KYTY_FILE_OPEN_MAX=<n>: another cap.
// Adapted: no cap until an open of the game's fails (our read-ahead unchanged otherwise); KYTY_FILE_OPEN_MAX=<n> sets one
// from the start (upstream's default: 49152).
std::atomic<size_t> g_kept_open_max {std::numeric_limits<size_t>::max()};
// (preabrir log) Opens of the 16 follow threads under way now / done so far: an APERTURA LENTA with them busy points
// at our own read-ahead competing with the game's open.
std::atomic<uint32_t> g_follow_in_flight {0};
std::atomic<uint64_t> g_follow_opened {0};

void FollowOpenThread() {
	SetThreadName("Kyty.FileOpen");
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
	for (;;) {
		std::string path;
		{
			std::unique_lock lock(g_follow.mutex);
			g_follow.ready.wait(lock, [] { return !g_follow.queue.empty(); });
			path = *g_follow.paths[g_follow.queue.front()];
			g_follow.queue.pop_front();
		}
		{
			const std::lock_guard lock(g_kept_files_mutex);
			if (g_kept_files.contains(path) || g_kept_files.size() >= g_kept_open_max.load(std::memory_order_relaxed)) continue;
		}
		const auto wide = WidePath(path);
		if (wide.empty()) continue;
		g_follow_in_flight.fetch_add(1, std::memory_order_relaxed);
		HANDLE handle = CreateFileW(wide.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
		                            FILE_ATTRIBUTE_NORMAL, nullptr);
		g_follow_in_flight.fetch_sub(1, std::memory_order_relaxed);
		g_follow_opened.fetch_add(1, std::memory_order_relaxed);
		if (handle == INVALID_HANDLE_VALUE) continue; // (a file of an earlier session gone)
		LARGE_INTEGER length {};
		if (GetFileSizeEx(handle, &length) == 0) {
			CloseHandle(handle);
			continue;
		}
		const std::lock_guard lock(g_kept_files_mutex);
		const auto [kept, added] =
		    g_kept_files.try_emplace(path, KeptFile {handle, static_cast<uint64_t>(length.QuadPart), false, true});
		if (!added) CloseHandle(handle);
	}
}

// (preabrir) KYTY_PREABRIR (off by default; =1 on; log 20261207-194541-324: 21297 handles kept, the 24 slow opens all in
// its 5 s wait, so no proof it helps): every recorded file opened once in the background, in recorded order, at
// background priority (CPU and I/O), by two threads of their own, a few seconds after the start. The follow window only
// opens the 1024 files after the one the game reads, so a jump elsewhere (Boss Rush, a warp) opened its files with the
// game waiting: log 20261207-192720-074, 35 SLOW AprRead, 2702 ms, 2242 ms of it open= (files of 748 B-23 KB 57-325 ms
// to open: the antivirus's scan of each first open). Opened here, the scan happens now and the game's open finds the
// handle kept (open=0). Handles kept up to KYTY_PREABRIR_MAX (default 32768; under the 2^16 of issue #249 with room
// for the game's own); past it each file is opened and closed (the antivirus keeps its verdict of an unchanged file,
// so the game's later open is not scanned again).
std::atomic<uint64_t> g_pre_opened {0}, g_pre_touched {0};
std::atomic<uint32_t> g_pre_next {0};
size_t                g_pre_max = 32768;
size_t                g_pre_recorded = 0; // (the recording's files at the start; the game's new ones come after)

void PreOpenThread(uint32_t delay_s) {
	SetThreadName("Kyty.FilePreOpen");
	std::this_thread::sleep_for(std::chrono::seconds(delay_s));
	SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
	const auto begin = std::chrono::steady_clock::now();
	for (;;) {
		std::string path;
		{
			std::lock_guard lock(g_follow.mutex);
			const auto place = g_pre_next.fetch_add(1, std::memory_order_relaxed);
			if (place >= g_follow.paths.size()) break;
			path = *g_follow.paths[place];
		}
		bool keep = true;
		{
			const std::lock_guard lock(g_kept_files_mutex);
			if (g_kept_files.contains(path)) continue;
			keep = g_kept_files.size() < std::min(g_pre_max, g_kept_open_max.load(std::memory_order_relaxed));
		}
		const auto wide = WidePath(path);
		if (wide.empty()) continue;
		HANDLE handle = CreateFileW(wide.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
		                            FILE_ATTRIBUTE_NORMAL, nullptr);
		if (handle == INVALID_HANDLE_VALUE) continue;
		LARGE_INTEGER length {};
		if (!keep || GetFileSizeEx(handle, &length) == 0) {
			CloseHandle(handle);
			g_pre_touched.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		const std::lock_guard lock(g_kept_files_mutex);
		const auto [kept, added] =
		    g_kept_files.try_emplace(path, KeptFile {handle, static_cast<uint64_t>(length.QuadPart), false, true});
		if (!added) CloseHandle(handle);
		else g_pre_opened.fetch_add(1, std::memory_order_relaxed);
	}
	static std::atomic<int> done {0};
	if (done.fetch_add(1) == 1) {
		std::printf("[preabrir] fin: %llu archivos abiertos y guardados, %llu abiertos y cerrados (tope %zu), %.1f s en fondo\n",
		            static_cast<unsigned long long>(g_pre_opened.load()), static_cast<unsigned long long>(g_pre_touched.load()),
		            g_pre_max, std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count());
		std::fflush(stdout);
	}
}

// The game opened (or first read) `path`: the recorded files after it queued, or it recorded.
void FollowFrom(const std::string& path) {
	std::lock_guard lock(g_follow.mutex);
	if (!g_follow.on) return;
	const auto found = g_follow.index.find(path);
	if (found == g_follow.index.end()) {
		const auto place = static_cast<uint32_t>(g_follow.paths.size());
		const auto added = g_follow.index.emplace(path, place).first;
		g_follow.paths.push_back(&added->first);
		g_follow.queued.push_back(1);
		if (g_follow.out != nullptr) {
			const bool under = !g_follow.root.empty() && path.starts_with(g_follow.root);
			std::fprintf(g_follow.out, "%s\n", path.c_str() + (under ? g_follow.root.size() : 0));
			if (++g_follow.unflushed >= 32) {
				std::fflush(g_follow.out);
				g_follow.unflushed = 0;
			}
		}
		return;
	}
	g_follow.queued[found->second] = 1;
	// Ahead of the windows queued before (the game left them, or is past them): the next file first.
	const auto end = std::min<size_t>(size_t {found->second} + 1 + g_follow_window, g_follow.paths.size());
	bool       any = false;
	for (auto place = end; place-- > size_t {found->second} + 1;)
		if (g_follow.queued[place] == 0) {
			g_follow.queued[place] = 1;
			g_follow.queue.push_front(static_cast<uint32_t>(place));
			any = true;
		}
	if (any) g_follow.ready.notify_all();
}

// (upstream dfeac9cb) An open of the game's failed for want of something other than the file: the files opened ahead
// and not taken by the game yet close (`ahead`, under the lock: the game's handles are never among them), the openers
// keep at most three quarters of what was open from then on, and the first few such failures go in the log. The number
// closed (0: none to give back).
size_t CloseFilesOpenedAhead(const std::string& path, DWORD error) {
	std::vector<HANDLE> handles;
	size_t              open = 0;
	{
		const std::lock_guard lock(g_kept_files_mutex);
		open = g_kept_files.size();
		for (auto it = g_kept_files.begin(); it != g_kept_files.end();) {
			if (it->second.ahead) {
				handles.push_back(it->second.handle);
				it = g_kept_files.erase(it);
			} else {
				++it;
			}
		}
		g_kept_open_max.store(std::min(g_kept_open_max.load(std::memory_order_relaxed), std::max<size_t>(open * 3 / 4, 1024)),
		                      std::memory_order_relaxed);
	}
	for (const auto handle: handles)
		CloseHandle(handle);
	static std::atomic<uint32_t> logged {0};
	if (logged.fetch_add(1, std::memory_order_relaxed) < 5) {
		std::printf("Files: opening %s failed (error %lu) with %zu files open: %zu opened ahead closed, the read-ahead keeps at "
		            "most %zu open from now on (issue #249)\n",
		            path.c_str(), static_cast<unsigned long>(error), open, handles.size(),
		            g_kept_open_max.load(std::memory_order_relaxed));
		std::fflush(stdout);
	}
	return handles.size();
}

uint64_t OpenKeptReadFile(const std::string& path, uint64_t* size) {
	{
		std::unique_lock lock(g_kept_files_mutex);
		if (const auto found = g_kept_files.find(path); found != g_kept_files.end()) {
			*size              = found->second.size;
			const auto handle  = reinterpret_cast<uint64_t>(found->second.handle);
			const bool first   = std::exchange(found->second.ahead, false);
			lock.unlock();
			if (first) FollowFrom(path);
			return handle;
		}
	}
	FollowFrom(path);
	// Opened outside the lock: a 16 GB laptop's opens took 100-390 ms while the game streamed a level in, and each
	// read of a file kept open already (an audio stream's next piece) waited for them behind it (open=150-250 ms).
	const auto wide = WidePath(path);
	if (wide.empty()) return 0;
	const auto open = [&] {
		return CreateFileW(wide.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
		                   FILE_ATTRIBUTE_NORMAL, nullptr);
	};
	const auto open_begin = std::chrono::steady_clock::now();
	HANDLE     handle     = open();
	if (const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - open_begin).count();
	    ms >= 10.0) {
		// (preabrir) An open the game waited for: which file, how long, and whether the background had reached it.
		bool recorded = false;
		{
			std::lock_guard lock(g_follow.mutex);
			if (const auto f = g_follow.index.find(path); f != g_follow.index.end())
				recorded = f->second < g_pre_recorded;
		}
		static std::atomic<uint32_t> logged {0};
		if (logged.fetch_add(1, std::memory_order_relaxed) < 200) {
			std::printf("[preabrir] APERTURA LENTA %.1f ms (juego esperando) grabado=%d preabiertos=%llu seguidores_abriendo=%u "
			            "seguidores_abiertos=%llu archivo=%s\n",
			            ms, recorded ? 1 : 0, static_cast<unsigned long long>(g_pre_opened.load() + g_pre_touched.load()),
			            g_follow_in_flight.load(), static_cast<unsigned long long>(g_follow_opened.load()), path.c_str());
			std::fflush(stdout);
		}
	}
	if (handle == INVALID_HANDLE_VALUE) {
		// (Not for a file that is not there: the game asks for some.)
		if (const DWORD error = GetLastError();
		    error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND && CloseFilesOpenedAhead(path, error) != 0)
			handle = open();
		if (handle == INVALID_HANDLE_VALUE) return 0;
	}
	LARGE_INTEGER length {};
	if (GetFileSizeEx(handle, &length) == 0) {
		CloseHandle(handle);
		return 0;
	}
	const std::lock_guard lock(g_kept_files_mutex);
	const auto [kept, added] = g_kept_files.try_emplace(path, KeptFile {handle, static_cast<uint64_t>(length.QuadPart)});
	if (!added) CloseHandle(handle); // (another thread opened it meanwhile: its handle is the one kept)
	*size = kept->second.size;
	return reinterpret_cast<uint64_t>(kept->second.handle);
}

uint32_t ReadOpenFileAt(uint64_t file, uint64_t offset, void* buffer, uint32_t size) {
	// A positional read (the handle is synchronous: it returns when done), so threads share the handle.
	OVERLAPPED at {};
	at.Offset     = static_cast<DWORD>(offset);
	at.OffsetHigh = static_cast<DWORD>(offset >> 32u);
	DWORD got     = 0;
	GuestLazyCommit::Prefault(buffer, size); // (KYTY_GUEST_LAZY_COMMIT: the kernel's write would fail on a reserved page)
	if (ReadFile(reinterpret_cast<HANDLE>(file), buffer, size, &got, &at) == 0) return 0;
	return got;
}

// (lectura-sin-cache) KYTY_LECTURA_SIN_CACHE=1 (off by default): the game's large reads (a call of at least
// KYTY_LECTURA_SIN_CACHE_KB, default 1024: the level's banks and texture packs, read whole once into the game's own
// memory - global_pages.ctxr 335 MB, player_foley.bnk 69 MB, obj_bg_general.bnk 49 MB, log 11-27 00:40 -) through a
// second handle of the file with FILE_FLAG_NO_BUFFERING (ReOpenFile): no copy of them in the Windows file cache, which
// held 1.7-2.1 GB in RAM all the run ("[ram+]" cache de archivos, ResidentSystemCachePage: system-wide, in use, not
// standby) while the scratch files of the shaders were already uncached (KYTY_SPIRV_SIN_CACHE=1 ON in that log).
// Sector-aligned reads into an aligned buffer of the thread's, then copied. The small pieces (audio streams, 16 KiB) keep
// the cached handle and its read-ahead. Cost: a read of the same bytes again goes to the disk. 0 returned: the caller
// reads through the cached handle as before.
namespace {
struct UncachedFiles {
	std::mutex                             mutex;
	std::unordered_map<uint64_t, HANDLE>   twin; // cached handle -> uncached handle (never closed, as the kept files)
	std::atomic<uint64_t>                  bytes {0}, reads {0}, us {0}, failed {0}, printed {0};
};
UncachedFiles& Uncached() {
	static auto* u = new UncachedFiles;
	return *u;
}
} // namespace

uint32_t UncachedReadMinBytes() {
	static const uint32_t min = [] {
		const char* on   = std::getenv("KYTY_LECTURA_SIN_CACHE");
		const char* cero = std::getenv("KYTY_CACHE_CERO"); // (cache-cero: every read of KYTY_CACHE_CERO_KB, default 16)
		const bool  r    = (on != nullptr && on[0] == '1') || (cero == nullptr || cero[0] != '0');
		uint32_t    kb   = 1024;
		if (cero == nullptr || cero[0] != '0') {
			const char* v = std::getenv("KYTY_CACHE_CERO_KB");
			kb = static_cast<uint32_t>(std::clamp<long>(v != nullptr && v[0] != '\0' ? std::strtol(v, nullptr, 10) : 16, 4, 1L << 16));
			std::printf("[cache-cero] ON: lecturas >= %u KiB del juego, del nucleo y de los almacenes de pipelines sin cache de "
			            "Windows; sin lectura adelantada de ficheros enteros\n", kb);
		} else if (const char* v = std::getenv("KYTY_LECTURA_SIN_CACHE_KB"); v != nullptr && v[0] != '\0') {
			kb = static_cast<uint32_t>(std::clamp<long>(std::strtol(v, nullptr, 10), 64, 1L << 20));
		}
		std::printf("[lectura-sin-cache] lecturas grandes del juego (>= %u KiB) sin cache de archivos de Windows: %s "
		            "(KYTY_LECTURA_SIN_CACHE=1 lo enciende)\n",
		            kb, r ? "ON" : "apagado");
		std::fflush(stdout);
		return r ? kb << 10u : 0u;
	}();
	return min;
}

uint64_t AvailablePhysicalBytes() {
	MEMORYSTATUSEX m {};
	m.dwLength = sizeof(m);
	return GlobalMemoryStatusEx(&m) != 0 ? m.ullAvailPhys : 0;
}

uint32_t ReadOpenFileAtUncached(uint64_t file, uint64_t offset, void* buffer, uint32_t size) {
	if (file == 0 || size == 0) return 0;
	auto&  u    = Uncached();
	HANDLE twin = INVALID_HANDLE_VALUE;
	{
		std::lock_guard lock(u.mutex);
		auto found = u.twin.find(file);
		if (found == u.twin.end()) {
			HANDLE h = ReOpenFile(reinterpret_cast<HANDLE>(file), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
			                      FILE_FLAG_NO_BUFFERING);
			found = u.twin.emplace(file, h).first; // (INVALID_HANDLE_VALUE kept too: not tried again)
		}
		twin = found->second;
	}
	if (twin == INVALID_HANDLE_VALUE) return 0;
	constexpr uint64_t Sector = 4096, Bounce = (uint64_t {4} << 20u) + 2 * Sector;
	// (ampr-directo) The 4 MiB sector-aligned bounce buffer comes from a pool shared by the reading threads and goes back
	// to it after the read: before, each thread that ever read >= 16 KiB kept one of its own for good (thread_local, never
	// freed; the game reads from any of its job threads: bpe::File::ReadAsync, eboot 0x8308a0, submits one APR command
	// buffer per read on the calling thread). Now as many as read at once. Labeled in the [ram-emu] line.
	struct BouncePool {
		std::mutex             mutex;
		std::vector<uint8_t*>  free;
		std::atomic<uint32_t>  made {0};
	};
	static auto* pool = new BouncePool; // (never destroyed: reads may run during exit)
	uint8_t* bounce = nullptr;
	{
		std::lock_guard lock(pool->mutex);
		if (!pool->free.empty()) {
			bounce = pool->free.back();
			pool->free.pop_back();
		}
	}
	if (bounce == nullptr) {
		bounce = static_cast<uint8_t*>(VirtualAlloc(nullptr, Bounce, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
		if (bounce == nullptr) return 0;
		RamDueno::Add(reinterpret_cast<uint64_t>(bounce), Bounce, "emu:lector-ampr (anillo compartido)");
		const uint32_t made = pool->made.fetch_add(1, std::memory_order_relaxed) + 1;
		if ((made & (made - 1)) == 0) { // (1, 2, 4, 8...: one line each time the pool doubles)
			std::printf("[ampr-directo] bufer de lectura sin cache %u (4 MiB cada uno, compartidos entre hilos; antes uno "
			            "por hilo para siempre)\n", made);
			std::fflush(stdout);
		}
	}
	struct GiveBack {
		BouncePool* pool;
		uint8_t*    bounce;
		~GiveBack() {
			std::lock_guard lock(pool->mutex);
			pool->free.push_back(bounce);
		}
	} give_back {pool, bounce};
	const auto start = std::chrono::steady_clock::now();
	GuestLazyCommit::Prefault(buffer, size);
	uint32_t done = 0;
	// (apr-directa) Destino y desplazamiento alineados a sector (los bufferes grandes del juego: texturas .ctxc y bancos
	// .bnk, leidos por bpe::File::ReadAsync eboot 0x8308a0 a su propio bufer): el disco escribe directo en la memoria del
	// juego, sin el bufer de rebote ni su memcpy (log 20261204-100835-859: sky_boletarian_01_col.chunk0.ctxc, 64 MiB,
	// read=16-20 + copy=16 ms en el hilo que espera el juego). Si Windows no puede escribir ahi (pagina vigilada:
	// ERROR_NOACCESS) ese trozo se lee de nuevo por el rebote: mismos bytes.
	static const bool apr_directa = [] {
		const char* v = std::getenv("KYTY_APR_DIRECTA");
		return v == nullptr || v[0] != '0';
	}();
	if (apr_directa && (reinterpret_cast<uintptr_t>(buffer) & (Sector - 1)) == 0 && (offset & (Sector - 1)) == 0) {
		constexpr uint64_t Piece = uint64_t {16} << 20u;
		while (size - done >= Sector) {
			const auto  want = static_cast<DWORD>(std::min<uint64_t>((size - done) & ~(Sector - 1), Piece));
			OVERLAPPED  o {};
			const auto  at = offset + done;
			o.Offset       = static_cast<DWORD>(at);
			o.OffsetHigh   = static_cast<DWORD>(at >> 32u);
			DWORD got      = 0;
			if (ReadFile(twin, static_cast<uint8_t*>(buffer) + done, want, &got, &o) == 0) break; // (el rebote, abajo)
			done += got;
			if (got < want) break; // (el final del fichero)
		}
	}
	while (done < size) {
		const uint64_t at    = offset + done;
		const uint64_t begin = at & ~(Sector - 1);
		const uint64_t want  = std::min<uint64_t>(size - done, Bounce - 2 * Sector);
		const uint64_t end   = (at + want + Sector - 1) & ~(Sector - 1);
		OVERLAPPED     o {};
		o.Offset     = static_cast<DWORD>(begin);
		o.OffsetHigh = static_cast<DWORD>(begin >> 32u);
		DWORD got    = 0;
		if (ReadFile(twin, bounce, static_cast<DWORD>(end - begin), &got, &o) == 0) {
			if (GetLastError() != ERROR_HANDLE_EOF) u.failed.fetch_add(1, std::memory_order_relaxed);
			break;
		}
		if (got <= at - begin) break; // (the end of the file)
		const auto n = static_cast<uint32_t>(std::min<uint64_t>(want, got - (at - begin)));
		std::memcpy(static_cast<uint8_t*>(buffer) + done, bounce + (at - begin), n);
		done += n;
		if (n < want) break; // (the end of the file)
	}
	const auto us = static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
	const auto total = u.bytes.fetch_add(done, std::memory_order_relaxed) + done;
	const auto reads = u.reads.fetch_add(1, std::memory_order_relaxed) + 1;
	const auto all   = u.us.fetch_add(us, std::memory_order_relaxed) + us;
	// One line each 256 MiB read this way.
	if (const auto step = total >> 28u; step > u.printed.load(std::memory_order_relaxed) &&
	                                    u.printed.exchange(step, std::memory_order_relaxed) < step) {
		std::printf("[lectura-sin-cache] %llu MiB leidos sin cache de Windows en %llu lecturas, %.1f ms en total (%.0f MB/s), "
		            "fallidas %llu (leidas con cache)\n",
		            static_cast<unsigned long long>(total >> 20u), static_cast<unsigned long long>(reads),
		            static_cast<double>(all) / 1000.0, all == 0 ? 0.0 : static_cast<double>(total) / static_cast<double>(all),
		            static_cast<unsigned long long>(u.failed.load(std::memory_order_relaxed)));
		std::fflush(stdout);
	}
	return done;
}

void FollowKeptFiles(const std::string& recording, const std::string& root) {
	static std::once_flag once;
	std::call_once(once, [&] {
		if (const char* value = std::getenv("KYTY_FILE_FOLLOW"); value != nullptr && std::string_view(value) == "0") return;
		if (const char* value = std::getenv("KYTY_FILE_FOLLOW_WINDOW"); value != nullptr && *value != '\0')
			g_follow_window = std::clamp(static_cast<uint32_t>(std::strtoul(value, nullptr, 10)), 1u, 65536u);
		if (const char* value = std::getenv("KYTY_FILE_FOLLOW_THREADS"); value != nullptr && *value != '\0')
			g_follow_threads = std::clamp(static_cast<uint32_t>(std::strtoul(value, nullptr, 10)), 1u, 64u);
		// KYTY_FILE_OPEN_MAX=<n>: the files kept open before the openers stop (g_kept_open_max; upstream dfeac9cb).
		if (const char* value = std::getenv("KYTY_FILE_OPEN_MAX"); value != nullptr && *value != '\0')
			g_kept_open_max.store(std::max<size_t>(std::strtoull(value, nullptr, 10), 256), std::memory_order_relaxed);
		std::lock_guard lock(g_follow.mutex);
		g_follow.root = root;
		if (!g_follow.root.empty() && g_follow.root.back() != '/' && g_follow.root.back() != '\\') g_follow.root += '/';
		if (FILE* in = std::fopen(recording.c_str(), "rb")) {
			std::string line;
			for (int c; (c = std::fgetc(in)) != EOF;) {
				if (c != '\n') {
					line += static_cast<char>(c);
					continue;
				}
				if (!line.empty() && line.back() == '\r') line.pop_back();
				if (!line.empty()) {
					// (Relative: under the root. Absolute: a drive or a separator first.)
					const bool absolute = line.size() > 1 && (line[1] == ':' || line[0] == '/' || line[0] == '\\');
					auto       full     = absolute ? line : g_follow.root + line;
					const auto place    = static_cast<uint32_t>(g_follow.paths.size());
					if (const auto [added, inserted] = g_follow.index.emplace(std::move(full), place); inserted)
						g_follow.paths.push_back(&added->first);
				}
				line.clear();
			}
			std::fclose(in);
		}
		g_follow.queued.assign(g_follow.paths.size(), 0);
		g_pre_recorded = g_follow.paths.size();
		std::error_code error;
		std::filesystem::create_directories(std::filesystem::path(recording).parent_path(), error);
		g_follow.out = std::fopen(recording.c_str(), "ab");
		g_follow.on  = true;
		for (uint32_t t = 0; t < g_follow_threads; ++t) std::thread(FollowOpenThread).detach();
		// (preabrir) Off by default; KYTY_PREABRIR=1: on (KYTY_PREABRIR_RETRASO=<s>, default 0). KYTY_PREABRIR_MAX=<n>: handles kept at most by it.
		const char* pre = std::getenv("KYTY_PREABRIR");
		if (pre != nullptr && pre[0] == '1') {
			uint32_t delay_s = 0; // (log 20261207-194541-324: all 24 slow opens fell in the old 5 s wait, preabiertos=0)
			if (const char* value = std::getenv("KYTY_PREABRIR_RETRASO"); value != nullptr && *value != '\0')
				delay_s = static_cast<uint32_t>(std::clamp<unsigned long>(std::strtoul(value, nullptr, 10), 0ul, 60ul));
			if (const char* value = std::getenv("KYTY_PREABRIR_MAX"); value != nullptr && *value != '\0')
				g_pre_max = std::clamp<size_t>(std::strtoull(value, nullptr, 10), 0, 60000);
			std::printf("[preabrir] ON (KYTY_PREABRIR=1): %zu archivos grabados se abriran en fondo (2 hilos, prioridad baja, tras %u s), "
			            "tope de handles %zu\n",
			            g_follow.paths.size(), delay_s, g_pre_max);
			std::fflush(stdout);
			for (int t = 0; t < 2; ++t) std::thread(PreOpenThread, delay_s).detach();
		} else {
			std::printf("[preabrir] OFF por defecto (KYTY_PREABRIR=1 lo enciende)\n");
		}
	});
}

void PrefetchKeptFile(const std::string& path) {
	// (cache-cero) Reading whole files ahead fills the Windows file cache on purpose: off with KYTY_CACHE_CERO=1.
	static const bool cero = [] { const char* v = std::getenv("KYTY_CACHE_CERO"); return v == nullptr || v[0] != '0'; }();
	if (cero) return;
	{
		const std::lock_guard lock(g_kept_files_mutex);
		const auto            found = g_kept_files.find(path);
		if (found == g_kept_files.end() || std::exchange(found->second.prefetched, true)) return;
	}
	auto wide = WidePath(path);
	if (wide.empty()) return;
	static std::once_flag started;
	std::call_once(started, [] { std::thread(PrefetchThread).detach(); });
	{
		const std::lock_guard lock(g_prefetch_mutex);
		g_prefetch_queue.push_back(std::move(wide));
	}
	g_prefetch_ready.notify_one();
}

double NamedThreadsCpuSeconds(const char* name) {
	std::wstring wanted;
	for (const char* p = name; *p != '\0'; ++p) wanted.push_back(static_cast<wchar_t>(*p));
	double       total    = 0;
	const DWORD  process  = GetCurrentProcessId();
	HANDLE       snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
	if (snapshot == INVALID_HANDLE_VALUE) return 0;
	THREADENTRY32 entry {};
	entry.dwSize = sizeof(entry);
	for (BOOL more = Thread32First(snapshot, &entry); more != 0; more = Thread32Next(snapshot, &entry)) {
		if (entry.th32OwnerProcessID != process) continue;
		HANDLE thread = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ThreadID);
		if (thread == nullptr) continue;
		PWSTR description = nullptr;
		if (SUCCEEDED(GetThreadDescription(thread, &description)) && description != nullptr) {
			if (wanted == description) total += HandleCpuSeconds(thread);
			LocalFree(description);
		}
		CloseHandle(thread);
	}
	CloseHandle(snapshot);
	return total;
}

std::vector<std::pair<uint32_t, std::string>> ProcessThreads() {
	std::vector<std::pair<uint32_t, std::string>> threads;
	const DWORD process  = GetCurrentProcessId();
	HANDLE      snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
	if (snapshot == INVALID_HANDLE_VALUE) return threads;
	THREADENTRY32 entry {};
	entry.dwSize = sizeof(entry);
	for (BOOL more = Thread32First(snapshot, &entry); more != 0; more = Thread32Next(snapshot, &entry)) {
		if (entry.th32OwnerProcessID != process) continue;
		HANDLE thread = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ThreadID);
		if (thread == nullptr) continue;
		PWSTR       description = nullptr;
		std::string name;
		if (SUCCEEDED(GetThreadDescription(thread, &description)) && description != nullptr) {
			for (const wchar_t* c = description; *c != L'\0'; ++c) name.push_back(*c < 128 ? static_cast<char>(*c) : '?');
			LocalFree(description);
		}
		threads.emplace_back(entry.th32ThreadID, std::move(name));
		CloseHandle(thread);
	}
	CloseHandle(snapshot);
	return threads;
}

bool FlushProcessWriteBuffers() {
	::FlushProcessWriteBuffers();
	return true;
}

bool CurrentThreadStack(uint64_t* low, uint64_t* high) {
	ULONG_PTR stack_low = 0, stack_high = 0;
	GetCurrentThreadStackLimits(&stack_low, &stack_high);
	*low  = stack_low;
	*high = stack_high;
	return stack_high > stack_low;
}

void AvoidCpuList(const char* avoid_cpus) {
	DWORD_PTR process = 0, system = 0;
	if (const auto avoid = static_cast<DWORD_PTR>(CpuListMask(avoid_cpus));
	    avoid != 0 && GetProcessAffinityMask(GetCurrentProcess(), &process, &system) != 0 && (process & ~avoid) != 0)
		(void)SetThreadAffinityMask(GetCurrentThread(), process & ~avoid);
}

void MakeBackgroundThread(const char* avoid_cpus) {
	(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
	AvoidCpuList(avoid_cpus);
}

void MakeBackgroundIoThread() {
	(void)SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
}

void MakeCriticalThread() {
	(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
}

// (ds-pc-port47) The CPU set ids of the CPUs in `mask` (group 0; 0: every CPU of the PC).
static std::vector<ULONG> CpuSetIds(uint64_t mask) {
	std::vector<ULONG> ids;
	ULONG              length = 0;
	(void)GetSystemCpuSetInformation(nullptr, 0, &length, GetCurrentProcess(), 0);
	if (length == 0) return ids;
	std::vector<uint8_t> buffer(length);
	if (!GetSystemCpuSetInformation(reinterpret_cast<PSYSTEM_CPU_SET_INFORMATION>(buffer.data()), length, &length,
	                                GetCurrentProcess(), 0))
		return ids;
	for (ULONG offset = 0; offset < length;) {
		const auto* info = reinterpret_cast<const SYSTEM_CPU_SET_INFORMATION*>(buffer.data() + offset);
		if (info->Size == 0) break;
		if (info->Type == CpuSetInformation && info->CpuSet.Group == 0 &&
		    (mask == 0 || (info->CpuSet.LogicalProcessorIndex < 64 && ((mask >> info->CpuSet.LogicalProcessorIndex) & 1u) != 0)))
			ids.push_back(info->CpuSet.Id);
		offset += info->Size;
	}
	return ids;
}

uint32_t AllCpus() {
	if (const int sim = SimCpus::N(); sim != 0) { // (sim-cpus: the simulated CPU's, as many as the mask holds)
		DWORD_PTR process = 0, system = 0;
		if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system) != 0) {
			const uint64_t m = SimCpus::Mask(static_cast<uint64_t>(system), sim);
			if (m != 0) return static_cast<uint32_t>(std::popcount(m));
		}
	}
	const DWORD n = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
	return n != 0 ? static_cast<uint32_t>(n) : std::max(1u, std::thread::hardware_concurrency());
}

void ApplyGameCpus() {
	const char* list = std::getenv("KYTY_GAME_CPUS");
	if (list == nullptr || *list == '\0') return;
	DWORD_PTR process = 0, system = 0;
	if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system) == 0) return;
	if (const int sim = SimCpus::N(); sim != 0) { // (sim-cpus: never wider than the simulated CPU)
		if (const uint64_t m = SimCpus::Mask(static_cast<uint64_t>(system), sim); m != 0) {
			system = static_cast<DWORD_PTR>(m);
			(void)SetProcessAffinityMask(GetCurrentProcess(), system);
			std::printf("[sim-cpus] KYTY_SIM_CPUS=%d: proceso en la mascara 0x%llx\n", sim,
			            static_cast<unsigned long long>(m));
			std::fflush(stdout);
		}
	}
	const uint64_t game = CpuListMask(list) & system;
	if (game == 0) return;
	const auto ids = CpuSetIds(game);
	if (ids.empty()) {
		std::printf("CPU sets: KYTY_GAME_CPUS=%s sin CPU sets de Windows: nada fijado\n", list);
		std::fflush(stdout);
		return;
	}
	// Every CPU for the process (so the shader workers may use them all), the game's CPUs as the default of its threads.
	(void)SetProcessAffinityMask(GetCurrentProcess(), system);
	const bool ok = SetProcessDefaultCpuSets(GetCurrentProcess(), ids.data(), static_cast<ULONG>(ids.size())) != 0;
	std::printf("CPU sets: game threads on KYTY_GAME_CPUS=%s (%zu CPUs)%s; shader work on all %u CPUs\n", list, ids.size(),
	            ok ? "" : " (failed: every CPU)", AllCpus());
	std::fflush(stdout);
}

// (cpu-vieja, 11-30) KYTY_SIM_CPU_VIEJA=1: the 4 first physical cores (their 8 SMT threads) of the CCD without 3D V-Cache.
namespace {
struct ViejaPick {
	uint64_t    mask     = 0;
	uint64_t    l3_bytes = 0; // the chosen CCD's L3 (0: unknown)
	int         cores    = 0;
	const char* why      = ""; // how the CCD was chosen
};
ViejaPick ViejaCompute(uint64_t system) {
	ViejaPick pick;
	DWORD     len = 0;
	(void)GetLogicalProcessorInformationEx(RelationAll, nullptr, &len);
	if (len == 0) return pick;
	std::vector<uint8_t> buf(len);
	auto*                base = reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buf.data());
	if (GetLogicalProcessorInformationEx(RelationAll, base, &len) == 0) return pick;
	struct Core {
		uint64_t mask;
		int      eff;
	};
	struct L3 {
		uint64_t mask;
		uint64_t bytes;
	};
	std::vector<Core> cores;
	std::vector<L3>   l3s;
	for (DWORD off = 0; off < len;) {
		const auto* e = reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buf.data() + off);
		if (e->Size == 0) break;
		if (e->Relationship == RelationProcessorCore && e->Processor.GroupCount >= 1 && e->Processor.GroupMask[0].Group == 0) {
			const uint64_t m = static_cast<uint64_t>(e->Processor.GroupMask[0].Mask) & system;
			if (m != 0) cores.push_back({m, static_cast<int>(e->Processor.EfficiencyClass)});
		} else if (e->Relationship == RelationCache && e->Cache.Level == 3 && e->Cache.GroupMask.Group == 0) {
			const uint64_t m = static_cast<uint64_t>(e->Cache.GroupMask.Mask) & system;
			if (m != 0) l3s.push_back({m, static_cast<uint64_t>(e->Cache.CacheSize)});
		}
		off += e->Size;
	}
	if (cores.empty()) return pick;
	uint64_t pool = 0;
	// 1) Asymmetric L3 (Ryzen X3D): the smallest L3's CCD (the one without V-Cache).
	if (l3s.size() >= 2) {
		size_t lo = 0, hi = 0;
		for (size_t i = 0; i < l3s.size(); i++) {
			if (l3s[i].bytes < l3s[lo].bytes) lo = i;
			if (l3s[i].bytes > l3s[hi].bytes) hi = i;
		}
		if (l3s[lo].bytes < l3s[hi].bytes) {
			pool          = l3s[lo].mask;
			pick.l3_bytes = l3s[lo].bytes;
			pick.why      = "CCD sin V-Cache (L3 mas pequena)";
		}
	}
	// 2) Hybrid CPU: the lowest EfficiencyClass.
	if (pool == 0) {
		int eff_lo = cores[0].eff, eff_hi = cores[0].eff;
		for (const auto& c: cores) {
			if (c.eff < eff_lo) eff_lo = c.eff;
			if (c.eff > eff_hi) eff_hi = c.eff;
		}
		if (eff_lo != eff_hi) {
			for (const auto& c: cores)
				if (c.eff == eff_lo) pool |= c.mask;
			pick.why = "EfficiencyClass mas baja";
		}
	}
	// 3) Symmetric: the first 4 cores.
	if (pool == 0) {
		pool     = system;
		pick.why = "CPU simetrica: los 4 primeros nucleos";
	}
	std::sort(cores.begin(), cores.end(),
	          [](const Core& a, const Core& b) { return std::countr_zero(a.mask) < std::countr_zero(b.mask); });
	for (const auto& c: cores) {
		if (pick.cores == 4) break;
		if ((c.mask & pool) == c.mask) {
			pick.mask |= c.mask;
			pick.cores++;
		}
	}
	if (pick.cores < 4) { // (the pool had fewer than 4 cores: the first 4 of all)
		pick       = ViejaPick {};
		pick.why   = "menos de 4 nucleos en el CCD: los 4 primeros";
		for (const auto& c: cores) {
			if (pick.cores == 4) break;
			pick.mask |= c.mask;
			pick.cores++;
		}
	}
	if (pick.l3_bytes == 0)
		for (const auto& l: l3s)
			if ((l.mask & pick.mask) != 0) {
				pick.l3_bytes = l.bytes;
				break;
			}
	return pick;
}
uint64_t ViejaMaskHook(uint64_t system) {
	return ViejaCompute(system).mask;
}
[[maybe_unused]] const bool g_vieja_hook = [] {
	SimCpus::g_vieja_mask = &ViejaMaskHook;
	return true;
}();

// The duty cycle: every period the process's other threads run pct % of it and are suspended the rest (a slower clock
// for all of them at once; a short period, so no frame sees a long stop). The thread list is refreshed every 250 ms,
// never while they are suspended (no lock or allocation is taken then).
void ViejaDutyThread(int pct, int period_us) {
	(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
	HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
	if (timer == nullptr) timer = CreateWaitableTimerW(nullptr, TRUE, nullptr);
	if (timer == nullptr) return;
	const DWORD                           self = GetCurrentThreadId();
	const DWORD                           pid  = GetCurrentProcessId();
	std::vector<std::pair<DWORD, HANDLE>> threads;
	std::vector<HANDLE>                   stopped;
	const auto                            wait_us = [&](int us) {
        LARGE_INTEGER due;
        due.QuadPart = -static_cast<LONGLONG>(us) * 10;
        if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE) != 0) (void)WaitForSingleObject(timer, INFINITE);
	};
	const auto refresh = [&]() {
		HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
		if (snap == INVALID_HANDLE_VALUE) return;
		std::vector<std::pair<DWORD, HANDLE>> next;
		THREADENTRY32                         te {};
		te.dwSize = sizeof(te);
		for (BOOL ok = Thread32First(snap, &te); ok != 0; ok = Thread32Next(snap, &te)) {
			if (te.th32OwnerProcessID != pid || te.th32ThreadID == self) continue;
			HANDLE h = nullptr;
			for (auto& t: threads)
				if (t.first == te.th32ThreadID) {
					h        = t.second;
					t.second = nullptr;
				}
			if (h == nullptr) h = OpenThread(THREAD_SUSPEND_RESUME, FALSE, te.th32ThreadID);
			if (h != nullptr) next.emplace_back(te.th32ThreadID, h);
		}
		CloseHandle(snap);
		for (auto& t: threads)
			if (t.second != nullptr) CloseHandle(t.second);
		threads.swap(next);
		stopped.reserve(threads.size());
	};
	const int run_us  = period_us * pct / 100;
	const int stop_us = period_us - run_us;
	auto      last    = std::chrono::steady_clock::now() - std::chrono::seconds(1);
	for (;;) {
		if (const auto now = std::chrono::steady_clock::now(); now - last >= std::chrono::milliseconds(250)) {
			refresh();
			last = now;
		}
		wait_us(run_us);
		stopped.clear();
		for (const auto& t: threads)
			if (SuspendThread(t.second) != static_cast<DWORD>(-1)) stopped.push_back(t.second);
		wait_us(stop_us);
		for (HANDLE h: stopped)
			(void)ResumeThread(h);
	}
}
} // namespace

void StartCpuVieja() {
	if (!SimCpus::Vieja()) return;
	DWORD_PTR process = 0, system = 0;
	(void)GetProcessAffinityMask(GetCurrentProcess(), &process, &system);
	const ViejaPick pick = ViejaCompute(static_cast<uint64_t>(system));
	// Frequency, from inside the process (Windows' power settings untouched): EcoQoS asks for the efficient clock.
	PROCESS_POWER_THROTTLING_STATE eco {};
	eco.Version          = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
	eco.ControlMask      = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
	eco.StateMask        = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
	const bool eco_ok    = SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &eco, sizeof(eco)) != 0;
	int        pct       = 70;
	int        period_us = 1000;
	if (const char* v = std::getenv("KYTY_SIM_CPU_VIEJA_PCT"); v != nullptr && *v != '\0') pct = std::atoi(v);
	if (const char* v = std::getenv("KYTY_SIM_CPU_VIEJA_PERIODO_US"); v != nullptr && *v != '\0') period_us = std::atoi(v);
	pct       = std::clamp(pct, 10, 100);
	period_us = std::clamp(period_us, 500, 20000);
	char   cpus[200] = {};
	size_t at        = 0;
	for (int bit = 0; bit < 64 && at + 4 < sizeof(cpus); bit++)
		if (((pick.mask >> bit) & 1u) != 0)
			at += static_cast<size_t>(std::snprintf(cpus + at, sizeof(cpus) - at, at == 0 ? "%d" : ",%d", bit));
	std::printf("[cpu-vieja] %d nucleos / %d hilos (CPUs %s, mascara 0x%llx; %s) | L3 del CCD %llu MiB | frecuencia: EcoQoS %s"
	            " + ciclo de trabajo %d %% (periodo %d us)%s\n",
	            pick.cores, std::popcount(pick.mask), cpus, static_cast<unsigned long long>(pick.mask), pick.why,
	            static_cast<unsigned long long>(pick.l3_bytes >> 20u), eco_ok ? "puesto" : "fallo", pct, period_us,
	            pct >= 100 ? " (ciclo apagado: 100 %)" : "");
	std::fflush(stdout);
	if (pct < 100) std::thread(ViejaDutyThread, pct, period_us).detach();
}

namespace {
// (cpu-pequena) The shader workers' handles, for BackgroundThreadsMode / BackgroundThreadsCpuMs.
std::mutex          g_bg_mutex;
std::vector<HANDLE> g_bg_threads;
bool                g_bg_on    = false;
uint64_t            g_bg_avoid = 0;
void ApplyBgMode(HANDLE h, bool on, uint64_t avoid) {
	(void)SetThreadPriority(h, on ? THREAD_PRIORITY_LOWEST : THREAD_PRIORITY_BELOW_NORMAL);
	static const std::vector<ULONG> all = CpuSetIds(0);
	if (on && avoid != 0) {
		DWORD_PTR process = 0, system = 0;
		if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system) != 0 && (process & ~avoid) != 0) {
			const auto ids = CpuSetIds(process & ~avoid);
			if (!ids.empty() && SetThreadSelectedCpuSets(h, ids.data(), static_cast<ULONG>(ids.size())) != 0) return;
		}
	}
	if (!all.empty()) (void)SetThreadSelectedCpuSets(h, all.data(), static_cast<ULONG>(all.size()));
}
double ThreadCpuMs(HANDLE h) {
	FILETIME c, e, k, u;
	if (GetThreadTimes(h, &c, &e, &k, &u) == 0) return 0.0;
	return static_cast<double>((uint64_t {k.dwHighDateTime} << 32u | k.dwLowDateTime) + (uint64_t {u.dwHighDateTime} << 32u | u.dwLowDateTime)) / 1e4;
}
} // namespace

void MakeShaderWorkerThread() {
	(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
	static const std::vector<ULONG> all = CpuSetIds(0);
	if (!all.empty()) (void)SetThreadSelectedCpuSets(GetCurrentThread(), all.data(), static_cast<ULONG>(all.size()));
	DWORD_PTR process = 0, system = 0;
	if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system) != 0) (void)SetThreadAffinityMask(GetCurrentThread(), process);
	HANDLE self = nullptr;
	if (DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &self,
	                    THREAD_QUERY_LIMITED_INFORMATION | THREAD_SET_LIMITED_INFORMATION | THREAD_SET_INFORMATION, FALSE, 0) != 0) {
		std::lock_guard lock(g_bg_mutex);
		if (g_bg_on) ApplyBgMode(self, true, g_bg_avoid); // (cpu-pequena: a worker started while it is on)
		g_bg_threads.push_back(self);
	}
}

void ShaderWorkerOffCores(uint64_t avoid_mask) {
	(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
	if (avoid_mask == 0) return;
	DWORD_PTR process = 0, system = 0;
	if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system) == 0 || (process & ~avoid_mask) == 0) return;
	const auto ids = CpuSetIds(process & ~avoid_mask);
	if (!ids.empty()) (void)SetThreadSelectedCpuSets(GetCurrentThread(), ids.data(), static_cast<ULONG>(ids.size()));
}

void BackgroundThreadsMode(bool on, uint64_t avoid_mask) {
	std::lock_guard lock(g_bg_mutex);
	g_bg_on    = on;
	g_bg_avoid = avoid_mask;
	for (HANDLE h: g_bg_threads) ApplyBgMode(h, on, avoid_mask);
}

double BackgroundThreadsCpuMs(int* count) {
	std::lock_guard lock(g_bg_mutex);
	double ms   = 0.0;
	int    live = 0;
	for (HANDLE h: g_bg_threads) {
		DWORD code = 0;
		ms += ThreadCpuMs(h);
		if (GetExitCodeThread(h, &code) != 0 && code == STILL_ACTIVE) ++live;
	}
	if (count != nullptr) *count = live;
	return ms;
}

double CurrentThreadCpuMs() {
	return ThreadCpuMs(GetCurrentThread());
}

double ProcessCpuMs() {
	FILETIME c, e, k, u;
	if (GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u) == 0) return 0.0;
	return static_cast<double>((uint64_t {k.dwHighDateTime} << 32u | k.dwLowDateTime) + (uint64_t {u.dwHighDateTime} << 32u | u.dwLowDateTime)) / 1e4;
}

void SetThreadNormalPriority(uint32_t thread_id, bool normal) {
	if (thread_id == 0) return;
	HANDLE thread = OpenThread(THREAD_SET_LIMITED_INFORMATION | THREAD_SET_INFORMATION, FALSE, thread_id);
	if (thread == nullptr) return;
	(void)SetThreadPriority(thread, normal ? THREAD_PRIORITY_NORMAL : THREAD_PRIORITY_BELOW_NORMAL);
	CloseHandle(thread);
}

namespace {
// d3dkmthk.h (WDK) structures for the display's vertical blank, taken from gdi32 at run time.
using KmtHandle = UINT;
struct KmtOpenAdapterFromGdiDisplayName {
	WCHAR     DeviceName[32];
	KmtHandle hAdapter;
	LUID      AdapterLuid;
	UINT      VidPnSourceId;
};
struct KmtWaitForVerticalBlankEvent {
	KmtHandle hAdapter;
	KmtHandle hDevice;
	UINT      VidPnSourceId;
};
struct KmtCloseAdapter {
	KmtHandle hAdapter;
};
using KmtOpenFn  = LONG(APIENTRY*)(KmtOpenAdapterFromGdiDisplayName*);
using KmtWaitFn  = LONG(APIENTRY*)(const KmtWaitForVerticalBlankEvent*);
using KmtCloseFn = LONG(APIENTRY*)(const KmtCloseAdapter*);

struct DisplayVblanks {
	std::mutex              mutex;
	std::condition_variable changed;
	uint64_t                count = 0;
	std::atomic<HWND>       window {nullptr};
	std::atomic<bool>       started {false};
};
DisplayVblanks g_display_vblanks;

bool MonitorDevice(HWND window, HMONITOR& monitor, MONITORINFOEXW& info) {
	monitor     = MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST);
	info        = {};
	info.cbSize = sizeof(info);
	return monitor != nullptr && GetMonitorInfoW(monitor, &info) != FALSE;
}

void CountDisplayVblanks(KmtOpenFn open, KmtWaitFn wait, KmtCloseFn close) {
	SetThreadName("Kyty.DisplayVblank");
	MakeCriticalThread();
	HMONITOR  monitor = nullptr;
	KmtHandle adapter = 0;
	UINT      source  = 0;
	uint32_t  waits   = 0;
	const auto release = [&] {
		if (adapter != 0) {
			const KmtCloseAdapter request {adapter};
			(void)close(&request);
			adapter = 0;
		}
	};
	for (;;) {
		// The window's display: at the start, after a failed wait and every 120 vblanks (the window may have moved).
		if (adapter == 0 || ++waits >= 120) {
			waits = 0;
			HMONITOR       now = nullptr;
			MONITORINFOEXW info {};
			if (!MonitorDevice(g_display_vblanks.window.load(), now, info)) {
				release();
				Sleep(100);
				continue;
			}
			if (adapter == 0 || now != monitor) {
				release();
				KmtOpenAdapterFromGdiDisplayName request {};
				wcsncpy_s(request.DeviceName, info.szDevice, _TRUNCATE);
				if (open(&request) != 0) {
					Sleep(100);
					continue;
				}
				monitor = now;
				adapter = request.hAdapter;
				source  = request.VidPnSourceId;
			}
		}
		const KmtWaitForVerticalBlankEvent request {adapter, 0, source};
		if (wait(&request) != 0) {
			release();
			Sleep(16);
			continue;
		}
		{
			std::lock_guard lock(g_display_vblanks.mutex);
			g_display_vblanks.count++;
		}
		g_display_vblanks.changed.notify_all();
	}
}
} // namespace

void SleepUntilPrecise(int64_t deadline_ns) {
	using clock = std::chrono::steady_clock;
	const auto deadline = clock::time_point(std::chrono::duration_cast<clock::duration>(std::chrono::nanoseconds(deadline_ns)));
	const auto coarse   = deadline - std::chrono::microseconds(500);
	if (clock::now() < coarse) {
		static thread_local HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 0x00000002 /* HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
		const auto wait_100ns = std::chrono::duration_cast<std::chrono::nanoseconds>(coarse - clock::now()).count() / 100;
		LARGE_INTEGER due {};
		due.QuadPart = -static_cast<LONGLONG>(wait_100ns);
		if (timer != nullptr && wait_100ns > 0 && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) {
			WaitForSingleObject(timer, INFINITE);
		} else if (wait_100ns > 0) {
			std::this_thread::sleep_until(coarse);
		}
	}
	while (clock::now() < deadline) YieldProcessor();
}

void* MonitorHandle(void* window) {
	return window != nullptr ? static_cast<void*>(MonitorFromWindow(static_cast<HWND>(window), MONITOR_DEFAULTTONEAREST)) : nullptr;
}

int DisplayRefreshHz(void* window) {
	HMONITOR       monitor = nullptr;
	MONITORINFOEXW info {};
	if (!MonitorDevice(static_cast<HWND>(window), monitor, info)) return 0;
	DEVMODEW mode {};
	mode.dmSize = sizeof(mode);
	if (EnumDisplaySettingsW(info.szDevice, ENUM_CURRENT_SETTINGS, &mode) == FALSE) return 0;
	return mode.dmDisplayFrequency > 1 ? static_cast<int>(mode.dmDisplayFrequency) : 0;
}

uint32_t DisplayHeight(void* window) {
	HMONITOR monitor = window != nullptr ? MonitorFromWindow(static_cast<HWND>(window), MONITOR_DEFAULTTONEAREST)
	                                     : MonitorFromPoint(POINT {0, 0}, MONITOR_DEFAULTTOPRIMARY);
	MONITORINFOEXW info {};
	info.cbSize = sizeof(info);
	if (monitor == nullptr || GetMonitorInfoW(monitor, &info) == FALSE) return 0;
	DEVMODEW mode {};
	mode.dmSize = sizeof(mode);
	if (EnumDisplaySettingsW(info.szDevice, ENUM_CURRENT_SETTINGS, &mode) == FALSE) return 0;
	return static_cast<uint32_t>(mode.dmPelsHeight);
}

uint32_t DisplayWidth(void* window) {
	HMONITOR monitor = window != nullptr ? MonitorFromWindow(static_cast<HWND>(window), MONITOR_DEFAULTTONEAREST)
	                                     : MonitorFromPoint(POINT {0, 0}, MONITOR_DEFAULTTOPRIMARY);
	MONITORINFOEXW info {};
	info.cbSize = sizeof(info);
	if (monitor == nullptr || GetMonitorInfoW(monitor, &info) == FALSE) return 0;
	DEVMODEW mode {};
	mode.dmSize = sizeof(mode);
	if (EnumDisplaySettingsW(info.szDevice, ENUM_CURRENT_SETTINGS, &mode) == FALSE) return 0;
	return static_cast<uint32_t>(mode.dmPelsWidth);
}

bool StartDisplayVblanks(void* window) {
	g_display_vblanks.window.store(static_cast<HWND>(window));
	if (g_display_vblanks.started.load()) return true;
	HMODULE    gdi   = GetModuleHandleW(L"gdi32.dll");
	if (gdi == nullptr) gdi = LoadLibraryW(L"gdi32.dll");
	const auto open  = gdi != nullptr ? reinterpret_cast<KmtOpenFn>(reinterpret_cast<void*>(
	                                       GetProcAddress(gdi, "D3DKMTOpenAdapterFromGdiDisplayName")))
	                                  : nullptr;
	const auto wait  = gdi != nullptr ? reinterpret_cast<KmtWaitFn>(reinterpret_cast<void*>(
	                                       GetProcAddress(gdi, "D3DKMTWaitForVerticalBlankEvent")))
	                                  : nullptr;
	const auto close = gdi != nullptr ? reinterpret_cast<KmtCloseFn>(reinterpret_cast<void*>(
	                                        GetProcAddress(gdi, "D3DKMTCloseAdapter")))
	                                  : nullptr;
	if (open == nullptr || wait == nullptr || close == nullptr) return false;
	if (!g_display_vblanks.started.exchange(true)) std::thread(CountDisplayVblanks, open, wait, close).detach();
	return true;
}

bool WaitDisplayVblank(uint64_t& seen, uint32_t timeout_us) {
	if (!g_display_vblanks.started.load()) return false;
	std::unique_lock lock(g_display_vblanks.mutex);
	if (seen == 0) seen = g_display_vblanks.count; // (a caller's first wait: the next vblank)
	if (!g_display_vblanks.changed.wait_for(lock, std::chrono::microseconds(timeout_us),
	                                        [&] { return g_display_vblanks.count > seen; })) {
		return false;
	}
	// One vblank a call: those that came while the caller was away are caught up, four at most.
	seen = std::max(seen + 1, g_display_vblanks.count > 4 ? g_display_vblanks.count - 4 : uint64_t {0});
	return true;
}

namespace {
// (spirv-sin-cache) KYTY_SPIRV_SIN_CACHE=1 (off by default): the scratch files (the shader prefetch's ~1.6 GB of
// compressed SPIR-V and its plans, written in the first ~15 s, during the map load) opened with FILE_FLAG_NO_BUFFERING:
// their pages never enter the Windows file cache (log 11-26 23:50: "cache de archivos" 120 -> 2304 MiB in the first 60
// s, beside the game's own +2.7 GB). Every transfer goes through an aligned bounce buffer (4 KiB: any sector size up to
// it); the partial sectors at the edges of a write are read, merged and written back with one lock per process held, so
// two writes sharing a sector cannot lose each other's bytes. Reads take no lock (the bytes they ask for are written
// before anyone reads them; a merge rewrites them unchanged). Cost: each read goes to the disk (no cache).
bool ScratchNoCacheRequested() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_SPIRV_SIN_CACHE");
		const bool  r = v != nullptr && v[0] == '1';
		std::printf("[spirv-sin-cache] ficheros temporales de shaders sin cache de Windows: %s (KYTY_SPIRV_SIN_CACHE=1 lo enciende)\n",
		            r ? "ON" : "apagado");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

struct ScratchNoCacheSet {
	std::mutex         mutex; // (the set only: short)
	std::mutex         merge; // (every edge merge of a write: held over its disk reads and write)
	std::set<uint64_t> files;
};
ScratchNoCacheSet& ScratchNoCache() {
	static auto* set = new ScratchNoCacheSet; // (never destroyed: files may be closed after static destructors)
	return *set;
}

std::atomic<bool> g_scratch_nocache_any {false};
bool IsScratchNoCache(uint64_t file) {
	if (!g_scratch_nocache_any.load(std::memory_order_relaxed)) return false;
	std::lock_guard<std::mutex> lock(ScratchNoCache().mutex);
	return ScratchNoCache().files.count(file) != 0;
}

constexpr uint64_t ScratchSector = 4096;

// Aligned [begin, end) read into `buffer` (aligned); bytes past the end of the file are zero.
bool ScratchAlignedRead(HANDLE file, uint64_t begin, uint8_t* buffer, uint64_t size) {
	std::memset(buffer, 0, size);
	uint64_t at = 0;
	while (at < size) {
		OVERLAPPED o {};
		o.Offset          = static_cast<DWORD>(begin + at);
		o.OffsetHigh      = static_cast<DWORD>((begin + at) >> 32u);
		DWORD      done   = 0;
		const auto length = static_cast<DWORD>(std::min<uint64_t>(size - at, uint64_t {1} << 30u));
		if (ReadFile(file, buffer + at, length, &done, &o) == 0) {
			if (GetLastError() == ERROR_HANDLE_EOF) return true;
			return false;
		}
		if (done == 0) return true; // (end of the file)
		at += done;
	}
	return true;
}

bool ScratchAlignedWrite(HANDLE file, uint64_t begin, const uint8_t* buffer, uint64_t size) {
	uint64_t at = 0;
	while (at < size) {
		OVERLAPPED o {};
		o.Offset          = static_cast<DWORD>(begin + at);
		o.OffsetHigh      = static_cast<DWORD>((begin + at) >> 32u);
		DWORD      done   = 0;
		const auto length = static_cast<DWORD>(std::min<uint64_t>(size - at, uint64_t {1} << 30u));
		if (WriteFile(file, buffer + at, length, &done, &o) == 0 || done == 0) return false;
		at += done;
	}
	return true;
}

struct ScratchBounce {
	uint8_t* data = nullptr;
	explicit ScratchBounce(uint64_t size) {
		data = static_cast<uint8_t*>(VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
	}
	~ScratchBounce() {
		if (data != nullptr) VirtualFree(data, 0, MEM_RELEASE);
	}
	ScratchBounce(const ScratchBounce&)            = delete;
	ScratchBounce& operator=(const ScratchBounce&) = delete;
};

bool ScratchNoCacheRead(uint64_t file, uint64_t offset, void* data, size_t size) {
	if (size == 0) return true;
	const uint64_t begin = offset & ~(ScratchSector - 1);
	const uint64_t end   = (offset + size + ScratchSector - 1) & ~(ScratchSector - 1);
	ScratchBounce  bounce(end - begin);
	if (bounce.data == nullptr || !ScratchAlignedRead(reinterpret_cast<HANDLE>(file), begin, bounce.data, end - begin)) return false;
	std::memcpy(data, bounce.data + (offset - begin), size);
	return true;
}

bool ScratchNoCacheWrite(uint64_t file, uint64_t offset, const void* data, size_t size) {
	if (size == 0) return true;
	const auto     handle = reinterpret_cast<HANDLE>(file);
	const uint64_t begin  = offset & ~(ScratchSector - 1);
	const uint64_t end    = (offset + size + ScratchSector - 1) & ~(ScratchSector - 1);
	ScratchBounce  bounce(end - begin);
	if (bounce.data == nullptr) return false;
	const bool head = offset != begin, tail = offset + size != end;
	if (!head && !tail) {
		std::memcpy(bounce.data, data, size);
		return ScratchAlignedWrite(handle, begin, bounce.data, end - begin);
	}
	std::lock_guard<std::mutex> lock(ScratchNoCache().merge);
	if (head && !ScratchAlignedRead(handle, begin, bounce.data, ScratchSector)) return false;
	if (tail && (end - ScratchSector != begin || !head) &&
	    !ScratchAlignedRead(handle, end - ScratchSector, bounce.data + (end - ScratchSector - begin), ScratchSector))
		return false;
	std::memcpy(bounce.data + (offset - begin), data, size);
	return ScratchAlignedWrite(handle, begin, bounce.data, end - begin);
}
} // namespace

uint64_t OpenScratchFile() {
	wchar_t directory[MAX_PATH + 1] {}, path[MAX_PATH + 1] {};
	if (GetTempPathW(MAX_PATH + 1, directory) == 0 || GetTempFileNameW(directory, L"kyt", 0, path) == 0) return 0;
	// FILE_ATTRIBUTE_TEMPORARY kept every written page dirty in RAM (Windows does not flush a temporary
	// file while memory lasts): the shader prefetch's ~6.7 GB of SPIR-V stayed as modified pages, which
	// is not "available" memory, and Task Manager showed the PC's memory filling. A normal file is
	// written out in the background and its pages become standby cache (reclaimable, still fast to
	// read back). KYTY_SCRATCH_IN_MEMORY=1: the temporary file as before.
	static const bool in_memory = [] {
		const char* value = std::getenv("KYTY_SCRATCH_IN_MEMORY");
		return value != nullptr && *value != '\0' && *value != '0';
	}();
	const bool no_cache = !in_memory && ScratchNoCacheRequested();
	HANDLE file = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
	                          (in_memory ? FILE_ATTRIBUTE_TEMPORARY : FILE_ATTRIBUTE_NORMAL) | FILE_FLAG_DELETE_ON_CLOSE |
	                              (no_cache ? FILE_FLAG_NO_BUFFERING : 0u),
	                          nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		(void)DeleteFileW(path);
		return 0;
	}
	if (no_cache) {
		std::lock_guard<std::mutex> lock(ScratchNoCache().mutex);
		ScratchNoCache().files.insert(reinterpret_cast<uint64_t>(file));
		g_scratch_nocache_any.store(true, std::memory_order_relaxed);
	}
	return reinterpret_cast<uint64_t>(file);
}

// ReadFile or WriteFile at an offset, in pieces a DWORD can count.
template <typename Call, typename Byte>
static bool ScratchTransfer(uint64_t file, uint64_t offset, Byte* data, size_t size, Call call) {
	while (size != 0) {
		OVERLAPPED at {};
		at.Offset         = static_cast<DWORD>(offset);
		at.OffsetHigh     = static_cast<DWORD>(offset >> 32u);
		DWORD      done   = 0;
		const auto length = static_cast<DWORD>(size < (1u << 30u) ? size : (1u << 30u));
		if (call(reinterpret_cast<HANDLE>(file), data, length, &done, &at) == 0 || done == 0) return false;
		data += done;
		offset += done;
		size -= done;
	}
	return true;
}

bool WriteScratchFile(uint64_t file, uint64_t offset, const void* data, size_t size) {
	if (file != 0 && IsScratchNoCache(file)) return ScratchNoCacheWrite(file, offset, data, size);
	return file != 0 && ScratchTransfer(file, offset, static_cast<const uint8_t*>(data), size, WriteFile);
}

bool ReadScratchFile(uint64_t file, uint64_t offset, void* data, size_t size) {
	if (file != 0 && IsScratchNoCache(file)) return ScratchNoCacheRead(file, offset, data, size);
	return file != 0 && ScratchTransfer(file, offset, static_cast<uint8_t*>(data), size, ReadFile);
}

void CloseScratchFile(uint64_t file) {
	if (file != 0 && g_scratch_nocache_any.load(std::memory_order_relaxed)) {
		std::lock_guard<std::mutex> lock(ScratchNoCache().mutex);
		ScratchNoCache().files.erase(file);
	}
	if (file != 0) CloseHandle(reinterpret_cast<HANDLE>(file));
}

uint64_t OpenFileForReading(const char* path) {
	wchar_t wide[MAX_PATH * 2] {};
	if (MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, MAX_PATH * 2) == 0) return 0;
	// (cache-cero) KYTY_CACHE_CERO=1: the pipeline stores (static binaries 6.2 GB, blobs) read without the Windows file
	// cache (FILE_FLAG_RANDOM_ACCESS kept every view of them mapped in the system cache's working set).
	// (27/11) Log 20261127-014257: sin cache, crear pipelines leia el almacen del disco en cada busqueda -> paradas de
	// 1,8-4,9 s en dispatch.pipeline. Los almacenes de pipelines vuelven a la cache; solo con KYTY_CACHE_CERO_PIPES=1.
	static const bool cero = [] { const char* v = std::getenv("KYTY_CACHE_CERO_PIPES"); return v != nullptr && v[0] == '1'; }();
	HANDLE file = CreateFileW(wide, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
	                          cero ? FILE_FLAG_NO_BUFFERING : FILE_FLAG_RANDOM_ACCESS, nullptr);
	if (file != INVALID_HANDLE_VALUE && cero) {
		std::lock_guard<std::mutex> lock(ScratchNoCache().mutex);
		ScratchNoCache().files.insert(reinterpret_cast<uint64_t>(file));
		g_scratch_nocache_any.store(true, std::memory_order_relaxed);
	}
	return file == INVALID_HANDLE_VALUE ? 0 : reinterpret_cast<uint64_t>(file);
}

uint64_t OpenWriteThroughFile(const char* path) {
	wchar_t wide[MAX_PATH * 2] {};
	if (MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, MAX_PATH * 2) == 0) return 0;
	HANDLE file = CreateFileW(wide, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, CREATE_ALWAYS,
	                          FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
	return file == INVALID_HANDLE_VALUE ? 0 : reinterpret_cast<uint64_t>(file);
}

bool FlushWrittenFile(uint64_t file) {
	return file != 0 && FlushFileBuffers(reinterpret_cast<HANDLE>(file)) != 0;
}

SystemMemory SystemMemoryStatus() {
	MEMORYSTATUSEX status {};
	status.dwLength = sizeof(status);
	if (GlobalMemoryStatusEx(&status) == 0) return {};
	SystemMemory memory;
	memory.commit_limit = status.ullTotalPageFile;
	memory.commit       = status.ullTotalPageFile - std::min(status.ullTotalPageFile, status.ullAvailPageFile);
	memory.available    = status.ullAvailPhys;
	return memory;
}

bool WriteHeapHistogram(const char* path) {
	std::vector<HANDLE> heaps(256);
	const DWORD         count = GetProcessHeaps(static_cast<DWORD>(heaps.size()), heaps.data());
	if (count == 0 || count > heaps.size()) return false;
	// Nothing is allocated from a heap while it is walked: blocks under 16 bytes are counted by size in arrays made
	// before, larger ones are recorded (size, first qword) in pages of their own and grouped after.
	constexpr uint64_t Small = 16;
	struct Block {
		uint32_t heap;
		uint64_t size;
		uint64_t first;
	};
	constexpr size_t Capacity = size_t {16} << 20u;
	auto* blocks = static_cast<Block*>(VirtualAlloc(nullptr, Capacity * sizeof(Block), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	if (blocks == nullptr) return false;
	std::vector<std::pair<uint64_t, uint64_t>> by_size(static_cast<size_t>(count) * Small); // heap, size -> blocks, bytes
	size_t recorded = 0, dropped = 0;
	// KYTY_HEAP_SAMPLE=<size>: the bytes of some busy blocks of that size (the first 32, then every 32768th) in
	// <path>.samples.txt, to tell what they are.
	const char*       sample_value = std::getenv("KYTY_HEAP_SAMPLE");
	const uint64_t    sample_size  = sample_value != nullptr ? std::strtoull(sample_value, nullptr, 10) : 0;
	constexpr size_t  SampleCount = 128, SampleBytes = 256;
	struct Sample {
		uint64_t address;
		uint64_t size;
		uint8_t  bytes[SampleBytes];
	};
	auto*  samples = sample_size != 0 ? static_cast<Sample*>(VirtualAlloc(nullptr, SampleCount * sizeof(Sample),
	                                                                       MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE))
	                                  : nullptr;
	size_t sampled = 0, sample_seen = 0;
	// Where the heaps' memory lies: their regions (segments) and blocks of a megabyte or more (each its own
	// allocation): the private allocations of <path>.vm.tsv that are the heaps'.
	constexpr size_t      MaxPlaces = 65536;
	std::vector<uint64_t> places(MaxPlaces);
	size_t                place_count = 0;
	for (DWORD i = 0; i < count; ++i) {
		if (!HeapLock(heaps[i])) continue;
		PROCESS_HEAP_ENTRY entry {};
		while (HeapWalk(heaps[i], &entry)) {
			if ((entry.wFlags & PROCESS_HEAP_REGION) != 0 && place_count < MaxPlaces)
				places[place_count++] = reinterpret_cast<uint64_t>(entry.lpData);
			if ((entry.wFlags & PROCESS_HEAP_ENTRY_BUSY) == 0) continue;
			if (samples != nullptr && entry.cbData == sample_size && sampled < SampleCount &&
			    (sample_seen++ < 32 || sample_seen % 32768 == 0)) {
				samples[sampled].address = reinterpret_cast<uint64_t>(entry.lpData);
				samples[sampled].size    = entry.cbData;
				std::memcpy(samples[sampled].bytes, entry.lpData, std::min<size_t>(entry.cbData, SampleBytes));
				sampled++;
			}
			if (entry.cbData >= (uint64_t {1} << 20u) && place_count < MaxPlaces)
				places[place_count++] = reinterpret_cast<uint64_t>(entry.lpData);
			if (entry.cbData < Small) {
				auto& use = by_size[i * Small + entry.cbData];
				use.first++;
				use.second += entry.cbData;
			} else if (recorded < Capacity) {
				uint64_t first = 0;
				std::memcpy(&first, entry.lpData, sizeof(first));
				blocks[recorded++] = {i, entry.cbData, first};
			} else {
				dropped++;
			}
		}
		HeapUnlock(heaps[i]);
	}
	std::unordered_map<uint64_t, std::pair<uint64_t, uint64_t>> sizes; // block size -> blocks, bytes
	for (size_t i = 0; i < by_size.size(); i++) {
		if (by_size[i].first == 0) continue;
		auto& use = sizes[i % Small];
		use.first += by_size[i].first;
		use.second += by_size[i].second;
	}
	for (size_t i = 0; i < recorded; i++) {
		auto& use = sizes[blocks[i].size];
		use.first++;
		use.second += blocks[i].size;
	}
	FILE* file = std::fopen(path, "w");
	if (file == nullptr) {
		VirtualFree(blocks, 0, MEM_RELEASE);
		return false;
	}
	std::fprintf(file, "size\tcount\tbytes\n");
	for (const auto& [size, use]: sizes)
		std::fprintf(file, "%llu\t%llu\t%llu\n", static_cast<unsigned long long>(size),
		             static_cast<unsigned long long>(use.first), static_cast<unsigned long long>(use.second));
	std::fclose(file);
	if (samples != nullptr) {
		if (FILE* out = std::fopen((std::string(path) + ".samples.txt").c_str(), "w"); out != nullptr) {
			for (size_t i = 0; i < sampled; i++) {
				std::fprintf(out, "%llx %llu:", static_cast<unsigned long long>(samples[i].address),
				             static_cast<unsigned long long>(samples[i].size));
				for (size_t at = 0; at + 8 <= std::min<size_t>(samples[i].size, SampleBytes); at += 8) {
					uint64_t qword = 0;
					std::memcpy(&qword, samples[i].bytes + at, sizeof(qword));
					std::fprintf(out, " %llx", static_cast<unsigned long long>(qword));
				}
				std::fprintf(out, "\n");
			}
			std::fclose(out);
		}
		VirtualFree(samples, 0, MEM_RELEASE);
	}
	// What the blocks are, per heap: <path>.sig.tsv groups blocks of 16 bytes or more by size and first qword: SPIR-V's
	// magic, an address in a module (a vtable: module+offset), zero, else data; groups under 64 KiB and 16 blocks go
	// to "rest" per heap.
	struct Module {
		uint64_t    begin;
		uint64_t    end;
		std::string name;
	};
	std::vector<Module>  modules;
	std::vector<HMODULE> handles(2048);
	DWORD                needed = 0;
	if (EnumProcessModules(GetCurrentProcess(), handles.data(), static_cast<DWORD>(handles.size() * sizeof(HMODULE)),
	                       &needed) != 0) {
		handles.resize(std::min<size_t>(handles.size(), needed / sizeof(HMODULE)));
		for (HMODULE handle: handles) {
			MODULEINFO module {};
			char       name[MAX_PATH] {};
			if (GetModuleInformation(GetCurrentProcess(), handle, &module, sizeof(module)) != 0 &&
			    GetModuleBaseNameA(GetCurrentProcess(), handle, name, MAX_PATH) != 0) {
				const auto begin = reinterpret_cast<uint64_t>(module.lpBaseOfDll);
				modules.push_back({begin, begin + module.SizeOfImage, name});
			}
		}
	}
	std::sort(modules.begin(), modules.end(), [](const Module& a, const Module& b) { return a.begin < b.begin; });
	constexpr int64_t Data = -1, Spirv = -2, Zero = -3;
	// heap, size, kind (module index or Data/Spirv/Zero), offset in the module -> blocks, bytes
	std::map<std::tuple<uint32_t, uint64_t, int64_t, uint64_t>, std::pair<uint64_t, uint64_t>> groups;
	for (size_t i = 0; i < recorded; i++) {
		const uint64_t first  = blocks[i].first;
		int64_t        kind   = Data;
		uint64_t       offset = 0;
		if (static_cast<uint32_t>(first) == 0x07230203u) {
			kind = Spirv;
		} else if (first == 0) {
			kind = Zero;
		} else {
			auto module = std::upper_bound(modules.begin(), modules.end(), first,
			                               [](uint64_t value, const Module& m) { return value < m.begin; });
			if (module != modules.begin() && first < std::prev(module)->end) {
				kind   = std::prev(module) - modules.begin();
				offset = first - std::prev(module)->begin;
			}
		}
		auto& use = groups[{blocks[i].heap, blocks[i].size, kind, offset}];
		use.first++;
		use.second += blocks[i].size;
	}
	VirtualFree(blocks, 0, MEM_RELEASE);
	const std::string sig_path = std::string(path) + ".sig.tsv";
	file                       = std::fopen(sig_path.c_str(), "w");
	if (file == nullptr) return false;
	std::fprintf(file, "heap\tsize\tkind\tcount\tbytes\n");
	std::vector<std::pair<uint64_t, uint64_t>> rest(count); // per heap: blocks, bytes
	for (const auto& [key, use]: groups) {
		const auto& [heap, size, kind, offset] = key;
		if (use.first < 16 && use.second < (uint64_t {64} << 10u)) {
			rest[heap].first += use.first;
			rest[heap].second += use.second;
			continue;
		}
		char text[320];
		if (kind >= 0) {
			std::snprintf(text, sizeof(text), "%s+0x%llx", modules[kind].name.c_str(), static_cast<unsigned long long>(offset));
		} else {
			std::snprintf(text, sizeof(text), "%s", kind == Spirv ? "spirv" : kind == Zero ? "zero" : "data");
		}
		std::fprintf(file, "%lu\t%llu\t%s\t%llu\t%llu\n", static_cast<unsigned long>(heap), static_cast<unsigned long long>(size),
		             text, static_cast<unsigned long long>(use.first), static_cast<unsigned long long>(use.second));
	}
	for (DWORD i = 0; i < count; ++i) {
		uint64_t blocks_small = 0, bytes_small = 0;
		for (uint64_t size = 0; size < Small; size++) {
			blocks_small += by_size[i * Small + size].first;
			bytes_small += by_size[i * Small + size].second;
		}
		if (rest[i].first != 0)
			std::fprintf(file, "%lu\t0\trest\t%llu\t%llu\n", static_cast<unsigned long>(i),
			             static_cast<unsigned long long>(rest[i].first), static_cast<unsigned long long>(rest[i].second));
		if (blocks_small != 0)
			std::fprintf(file, "%lu\t0\tsmall\t%llu\t%llu\n", static_cast<unsigned long>(i),
			             static_cast<unsigned long long>(blocks_small), static_cast<unsigned long long>(bytes_small));
	}
	if (dropped != 0) std::fprintf(file, "-1\t0\tdropped\t%llu\t0\n", static_cast<unsigned long long>(dropped));
	std::fclose(file);
	// Committed private memory per allocation (VirtualAlloc'd pools, heap segments, driver memory): <path>.vm.tsv.
	const std::string vm_path = std::string(path) + ".vm.tsv";
	file                      = std::fopen(vm_path.c_str(), "w");
	if (file == nullptr) return false;
	std::fprintf(file, "base\tcommitted\tregions\theap\n");
	std::set<uint64_t> heap_bases;
	for (size_t i = 0; i < place_count; i++) {
		MEMORY_BASIC_INFORMATION place {};
		if (VirtualQuery(reinterpret_cast<void*>(places[i]), &place, sizeof(place)) == sizeof(place))
			heap_bases.insert(reinterpret_cast<uint64_t>(place.AllocationBase));
	}
	std::map<uint64_t, std::pair<uint64_t, uint64_t>> bases; // allocation base -> committed bytes, regions
	MEMORY_BASIC_INFORMATION                          info {};
	for (uint64_t address = 0x10000; VirtualQuery(reinterpret_cast<void*>(address), &info, sizeof(info)) == sizeof(info);) {
		if (info.State == MEM_COMMIT && info.Type == MEM_PRIVATE) {
			auto& base = bases[reinterpret_cast<uint64_t>(info.AllocationBase)];
			base.first += info.RegionSize;
			base.second++;
		}
		const uint64_t next = reinterpret_cast<uint64_t>(info.BaseAddress) + info.RegionSize;
		if (next <= address) break;
		address = next;
	}
	for (const auto& [base, use]: bases)
		std::fprintf(file, "%llx\t%llu\t%llu\t%d\n", static_cast<unsigned long long>(base),
		             static_cast<unsigned long long>(use.first), static_cast<unsigned long long>(use.second),
		             heap_bases.contains(base) ? 1 : 0);
	std::fclose(file);
	return true;
}

namespace AllocTrace {

// Live blocks of the traced sizes: open addressing by address (tombstones on free), stacks interned by hash. All in
// pages of their own: the hooks never allocate from a heap.
constexpr size_t   MaxSize    = 1u << 20u;
constexpr size_t   BlockSlots = size_t {1} << 22u;
constexpr size_t   StackSlots = size_t {1} << 18u;
constexpr int      Frames     = 20;
constexpr uint64_t Empty = 0, Tombstone = 1;

struct BlockSlot {
	uint64_t address;
	uint32_t stack;
	uint32_t size;
};
struct StackSlot {
	uint64_t hash;
	void*    frames[Frames];
	uint32_t count;
};

using Allocate   = void*(NTAPI*)(void*, ULONG, SIZE_T);
using Free       = BOOLEAN(NTAPI*)(void*, ULONG, void*);
using Reallocate = void*(NTAPI*)(void*, ULONG, void*, SIZE_T);

std::atomic_flag  g_lock       = ATOMIC_FLAG_INIT;
uint8_t*          g_sizes      = nullptr; // MaxSize flags
BlockSlot*        g_blocks     = nullptr;
BlockSlot*        g_scratch    = nullptr; // a rehash's copy of the live blocks
size_t            g_used       = 0;       // slots not empty (live and tombstones)
size_t            g_live       = 0;
StackSlot*        g_stacks     = nullptr;
Allocate          g_allocate   = nullptr;
Free              g_free       = nullptr;
Reallocate        g_reallocate = nullptr;
std::atomic<bool> g_full {false};

struct Guard {
	Guard() {
		while (g_lock.test_and_set(std::memory_order_acquire)) YieldProcessor();
	}
	~Guard() { g_lock.clear(std::memory_order_release); }
};

uint64_t Mix(uint64_t value) {
	value ^= value >> 33u;
	value *= 0xff51afd7ed558ccdull;
	value ^= value >> 33u;
	return value;
}

void Record(void* block, size_t size) {
	void*      frames[Frames] {};
	const auto captured = RtlCaptureStackBackTrace(2, Frames, frames, nullptr);
	uint64_t   hash     = size;
	for (USHORT i = 0; i < captured; i++) hash = Mix(hash ^ reinterpret_cast<uint64_t>(frames[i]));
	if (hash <= Tombstone) hash += 2;
	Guard    guard;
	uint32_t stack = 0;
	for (size_t i = hash % StackSlots, probes = 0; probes < StackSlots; i = (i + 1) % StackSlots, probes++) {
		if (g_stacks[i].hash == hash) {
			stack = static_cast<uint32_t>(i);
			break;
		}
		if (g_stacks[i].hash == Empty) {
			g_stacks[i].hash = hash;
			std::memcpy(g_stacks[i].frames, frames, sizeof(frames));
			stack = static_cast<uint32_t>(i);
			break;
		}
	}
	g_stacks[stack].count++;
	// Half the slots used (tombstones of freed blocks mostly): the live blocks go in again from scratch. (A free racing
	// with it may miss its block's record and leave it listed.)
	if ((g_used + 1) * 2 > BlockSlots) {
		size_t live = 0;
		for (size_t i = 0; i < BlockSlots; i++)
			if (g_blocks[i].address > Tombstone) g_scratch[live++] = g_blocks[i];
		std::memset(g_blocks, 0, BlockSlots * sizeof(BlockSlot));
		for (size_t k = 0; k < live; k++) {
			size_t i = Mix(g_scratch[k].address) % BlockSlots;
			while (g_blocks[i].address != Empty) i = (i + 1) % BlockSlots;
			g_blocks[i] = g_scratch[k];
		}
		g_used = g_live = live;
	}
	const uint64_t address = reinterpret_cast<uint64_t>(block);
	for (size_t i = Mix(address) % BlockSlots, probes = 0; probes < BlockSlots; i = (i + 1) % BlockSlots, probes++) {
		if (g_blocks[i].address <= Tombstone) {
			if (g_blocks[i].address == Empty) g_used++;
			g_live++;
			g_blocks[i] = {address, stack, static_cast<uint32_t>(size)};
			return;
		}
	}
	g_full = true;
}

void Forget(void* block) {
	const uint64_t address = reinterpret_cast<uint64_t>(block);
	// Most blocks freed were never traced: an empty first slot says so without the lock (slots never become empty
	// again, and a traced block's record was written before the block could be freed).
	if (std::atomic_ref<uint64_t>(g_blocks[Mix(address) % BlockSlots].address).load(std::memory_order_relaxed) == Empty)
		return;
	Guard guard;
	for (size_t i = Mix(address) % BlockSlots, probes = 0; probes < BlockSlots; i = (i + 1) % BlockSlots, probes++) {
		if (g_blocks[i].address == address) {
			g_stacks[g_blocks[i].stack].count--;
			g_blocks[i].address = Tombstone;
			g_live--;
			return;
		}
		if (g_blocks[i].address == Empty) return;
	}
}

void* NTAPI HookAllocate(void* heap, ULONG flags, SIZE_T size) {
	void* block = g_allocate(heap, flags, size);
	if (block != nullptr && size < MaxSize && g_sizes[size] != 0) Record(block, size);
	return block;
}

BOOLEAN NTAPI HookFree(void* heap, ULONG flags, void* block) {
	if (block != nullptr) Forget(block);
	return g_free(heap, flags, block);
}

void* NTAPI HookReallocate(void* heap, ULONG flags, void* block, SIZE_T size) {
	void* result = g_reallocate(heap, flags, block, size);
	if (result != nullptr) {
		if (block != nullptr) Forget(block);
		if (size < MaxSize && g_sizes[size] != 0) Record(result, size);
	}
	return result;
}

// Every loaded module's import slots that hold `from` now hold `to`.
int Patch(void* from, void* to) {
	std::vector<HMODULE> handles(2048);
	DWORD                needed = 0;
	if (EnumProcessModules(GetCurrentProcess(), handles.data(), static_cast<DWORD>(handles.size() * sizeof(HMODULE)),
	                       &needed) == 0)
		return 0;
	handles.resize(std::min<size_t>(handles.size(), needed / sizeof(HMODULE)));
	int patched = 0;
	for (HMODULE handle: handles) {
		auto*       base = reinterpret_cast<uint8_t*>(handle);
		const auto* dos  = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
		if (dos->e_magic != IMAGE_DOS_SIGNATURE) continue;
		const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
		if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) continue;
		const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IAT];
		if (dir.VirtualAddress == 0 || dir.Size == 0) continue;
		auto* slots = reinterpret_cast<void**>(base + dir.VirtualAddress);
		for (size_t i = 0; i < dir.Size / sizeof(void*); i++) {
			if (slots[i] != from) continue;
			DWORD old = 0;
			if (VirtualProtect(&slots[i], sizeof(void*), PAGE_READWRITE, &old) == 0) continue;
			slots[i] = to;
			VirtualProtect(&slots[i], sizeof(void*), old, &old);
			patched++;
		}
	}
	return patched;
}

} // namespace AllocTrace

bool StartAllocTrace(const char* sizes) {
	using namespace AllocTrace;
	if (g_sizes == nullptr) {
		HMODULE ntdll = GetModuleHandleA("ntdll.dll");
		g_allocate    = reinterpret_cast<Allocate>(GetProcAddress(ntdll, "RtlAllocateHeap"));
		g_free        = reinterpret_cast<Free>(GetProcAddress(ntdll, "RtlFreeHeap"));
		g_reallocate  = reinterpret_cast<Reallocate>(GetProcAddress(ntdll, "RtlReAllocateHeap"));
		if (g_allocate == nullptr || g_free == nullptr || g_reallocate == nullptr) return false;
		const auto reserve = [](size_t bytes) {
			return VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
		};
		g_sizes  = static_cast<uint8_t*>(reserve(MaxSize));
		g_blocks  = static_cast<BlockSlot*>(reserve(BlockSlots * sizeof(BlockSlot)));
		g_scratch = static_cast<BlockSlot*>(reserve(BlockSlots * sizeof(BlockSlot)));
		g_stacks = static_cast<StackSlot*>(reserve(StackSlots * sizeof(StackSlot)));
		if (g_sizes == nullptr || g_blocks == nullptr || g_scratch == nullptr || g_stacks == nullptr) return false;
	}
	for (const char* text = sizes; *text != '\0';) {
		char*      end  = nullptr;
		const auto size = std::strtoull(text, &end, 10);
		if (end == text) break;
		auto last = size; // "first-last": a range
		if (*end == '-') {
			text = end + 1;
			last = std::strtoull(text, &end, 10);
		}
		for (auto at = size; at <= last && at < MaxSize; at++) g_sizes[at] = 1;
		text = *end == ',' ? end + 1 : end;
	}
	// Frees first: a block traced from here on is forgotten whichever module frees it.
	const int patched = Patch(reinterpret_cast<void*>(g_free), reinterpret_cast<void*>(&HookFree)) +
	                    Patch(reinterpret_cast<void*>(g_reallocate), reinterpret_cast<void*>(&HookReallocate)) +
	                    Patch(reinterpret_cast<void*>(g_allocate), reinterpret_cast<void*>(&HookAllocate));
	std::printf("Alloc trace: %d import slots hooked\n", patched);
	std::fflush(stdout);
	return patched != 0;
}

bool WriteAllocTrace(const char* path) {
	using namespace AllocTrace;
	if (g_stacks == nullptr) return false;
	struct Module {
		uint64_t    begin;
		uint64_t    end;
		std::string name;
	};
	std::vector<Module>  modules;
	std::vector<HMODULE> handles(2048);
	DWORD                needed = 0;
	if (EnumProcessModules(GetCurrentProcess(), handles.data(), static_cast<DWORD>(handles.size() * sizeof(HMODULE)),
	                       &needed) != 0) {
		handles.resize(std::min<size_t>(handles.size(), needed / sizeof(HMODULE)));
		for (HMODULE handle: handles) {
			MODULEINFO module {};
			char       name[MAX_PATH] {};
			if (GetModuleInformation(GetCurrentProcess(), handle, &module, sizeof(module)) != 0 &&
			    GetModuleBaseNameA(GetCurrentProcess(), handle, name, MAX_PATH) != 0) {
				const auto begin = reinterpret_cast<uint64_t>(module.lpBaseOfDll);
				modules.push_back({begin, begin + module.SizeOfImage, name});
			}
		}
	}
	// The live stacks with their blocks' bytes, copied under the lock (no allocation there), written after.
	struct Live {
		uint32_t stack;
		uint64_t count;
		uint64_t bytes;
		uint32_t size;
	};
	std::vector<uint64_t> bytes(StackSlots), counts(StackSlots), sizes(StackSlots);
	std::vector<void*>    frames(StackSlots * Frames);
	{
		Guard guard;
		for (size_t i = 0; i < BlockSlots; i++) {
			if (g_blocks[i].address <= Tombstone) continue;
			bytes[g_blocks[i].stack] += g_blocks[i].size;
			counts[g_blocks[i].stack]++;
			sizes[g_blocks[i].stack] = g_blocks[i].size;
		}
		for (size_t i = 0; i < StackSlots; i++)
			if (counts[i] != 0) std::memcpy(&frames[i * Frames], g_stacks[i].frames, sizeof(g_stacks[i].frames));
	}
	std::vector<Live> live;
	for (uint32_t i = 0; i < StackSlots; i++)
		if (counts[i] != 0) live.push_back({i, counts[i], bytes[i], static_cast<uint32_t>(sizes[i])});
	std::sort(live.begin(), live.end(), [](const Live& a, const Live& b) { return a.bytes > b.bytes; });
	FILE* file = std::fopen(path, "w");
	if (file == nullptr) return false;
	std::fprintf(file, "count\tbytes\tsize\tframes%s\n", g_full ? " (table full: some blocks missing)" : "");
	for (const auto& entry: live) {
		std::fprintf(file, "%llu\t%llu\t%u\t", static_cast<unsigned long long>(entry.count),
		             static_cast<unsigned long long>(entry.bytes), entry.size);
		for (int f = 0; f < Frames; f++) {
			const auto address = reinterpret_cast<uint64_t>(frames[static_cast<size_t>(entry.stack) * Frames + f]);
			if (address == 0) break;
			const Module* found = nullptr;
			for (const auto& module: modules)
				if (address >= module.begin && address < module.end) found = &module;
			if (found != nullptr) {
				std::fprintf(file, "%s%s+0x%llx", f == 0 ? "" : " ", found->name.c_str(),
				             static_cast<unsigned long long>(address - found->begin));
			} else {
				std::fprintf(file, "%s0x%llx", f == 0 ? "" : " ", static_cast<unsigned long long>(address));
			}
		}
		std::fprintf(file, "\n");
	}
	std::fclose(file);
	return true;
}

CommitUse SystemCommit() {
	PERFORMANCE_INFORMATION info {};
	info.cb = sizeof(info);
	if (K32GetPerformanceInfo(&info, sizeof(info)) == 0) return {};
	return {static_cast<uint64_t>(info.CommitTotal) * info.PageSize, static_cast<uint64_t>(info.CommitLimit) * info.PageSize};
}

static std::atomic<uint64_t> g_ram_ballast_bytes {0}; // (sim-ram2)
MemoryUse ProcessMemory() {
	PROCESS_MEMORY_COUNTERS_EX counters {};
	counters.cb = sizeof(counters);
	if (K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
	                            sizeof(counters)) == 0)
		return {};
	// (sim-ram2) Log 20261129-212220-660: 16 GB simulated on 64 GB, 48640 MiB of ballast counted as the game's
	// (private 50646, working set 50307 MiB) -> "RAM simulada agotada" at start. The ballast is left out here.
	const uint64_t ballast = g_ram_ballast_bytes.load(std::memory_order_relaxed);
	const uint64_t priv    = counters.PrivateUsage, ws = counters.WorkingSetSize;
	return {priv - std::min<uint64_t>(priv, ballast), ws - std::min<uint64_t>(ws, ballast)};
}

// Tagged commit (local-platform.h MemoryTag): totals per tag, and the live C++ new blocks of 1 MiB or more (in
// pages of their own, VirtualAlloc'd as the heap would for that size) by caller.
namespace MemoryTags {
std::atomic<int64_t> g_requested[MemoryTagCount] {};
std::atomic<int64_t> g_committed[MemoryTagCount] {};
std::atomic<int64_t> g_count[MemoryTagCount] {};

struct Block {
	uint64_t address; // 0 empty, 1 tombstone
	uint64_t size;
	void*    caller;
};
constexpr size_t Slots = size_t {1} << 16u;
SRWLOCK          g_lock   = SRWLOCK_INIT;
Block*           g_blocks = nullptr;
size_t           g_used   = 0;

inline size_t Hash(uint64_t address) {
	return static_cast<size_t>((address >> 4u) * 0x9E3779B97F4A7C15ull >> 48u) & (Slots - 1);
}
} // namespace MemoryTags

static std::atomic<uint64_t> g_simulation_ballast {0};
void SetSimulationBallast(uint64_t bytes) { g_simulation_ballast = bytes; }
void SetRamBallast(uint64_t bytes) { g_ram_ballast_bytes = bytes; }
uint64_t RamBallastBytes() { return g_ram_ballast_bytes.load(std::memory_order_relaxed); }
static std::atomic<uint64_t> g_ram_ballast_blocks[1024] {}; // (sim-ram3: at most 256 GiB in 256 MiB blocks)
static std::atomic<uint32_t> g_ram_ballast_block_count {0};
void RegisterRamBallastBlock(uint64_t base) {
	const uint32_t i = g_ram_ballast_block_count.load(std::memory_order_relaxed);
	if (i >= 1024) return;
	g_ram_ballast_blocks[i].store(base, std::memory_order_relaxed);
	g_ram_ballast_block_count.store(i + 1, std::memory_order_release);
}
void UnregisterRamBallastBlock(uint64_t base) {
	const uint32_t n = g_ram_ballast_block_count.load(std::memory_order_acquire);
	for (uint32_t i = 0; i < n; i++) {
		uint64_t expected = base;
		if (g_ram_ballast_blocks[i].compare_exchange_strong(expected, 0, std::memory_order_relaxed)) return;
	}
}

// (sim-ram5) The simulated PC's working set limits (local-platform.h SetWorkingSetLimits).
static std::atomic<uint64_t> g_sim_total {0}, g_sim_base_cap {0}, g_sim_hard_min {0};
static uint64_t              g_sim_game_min = 0;          // the last minimum asked (game's terms), under g_sim_mutex
static DWORD                 g_sim_min_flag = QUOTA_LIMITS_HARDWS_MIN_DISABLE;
static std::mutex            g_sim_mutex;
static std::atomic<uint32_t> g_sim_refusals {0};

uint64_t SimRamCap() {
	const uint64_t base = g_sim_base_cap.load(std::memory_order_relaxed);
	if (base == 0) return 0;
	const uint64_t hard = g_sim_hard_min.load(std::memory_order_relaxed);
	return hard != 0 ? std::max<uint64_t>(base, hard + (uint64_t {256} << 20u)) : base;
}
uint64_t SimRamHardMin() { return g_sim_hard_min.load(std::memory_order_relaxed); }

static BOOL SimApplyLocked(uint64_t game_min, uint64_t game_max, DWORD min_flag) {
	const uint64_t ballast = g_ram_ballast_bytes.load(std::memory_order_relaxed);
	if (game_max < (uint64_t {64} << 20u)) game_max = uint64_t {64} << 20u;
	if (game_min + (uint64_t {16} << 20u) > game_max) game_min = game_max - (uint64_t {16} << 20u);
	if (game_min < (uint64_t {1} << 20u)) game_min = uint64_t {1} << 20u;
	// (VirtualLock keeps a little under the minimum: 64 MiB more for the ballast's locked pages.)
	if (ballast != 0) {
		game_min += uint64_t {64} << 20u;
		game_max = std::max(game_max, game_min + (uint64_t {16} << 20u));
	}
	return SetProcessWorkingSetSizeEx(GetCurrentProcess(), static_cast<SIZE_T>(game_min + ballast), static_cast<SIZE_T>(game_max + ballast),
	                                  QUOTA_LIMITS_HARDWS_MAX_ENABLE | min_flag);
}

bool SetWorkingSetLimits(uint64_t minimum, uint64_t maximum, uint32_t flags) {
	if (g_sim_base_cap.load(std::memory_order_acquire) == 0)
		return SetProcessWorkingSetSizeEx(GetCurrentProcess(), static_cast<SIZE_T>(minimum), static_cast<SIZE_T>(maximum), flags) != 0;
	std::lock_guard lock(g_sim_mutex);
	const bool  hard_min = (flags & QUOTA_LIMITS_HARDWS_MIN_ENABLE) != 0;
	const DWORD min_flag = hard_min ? QUOTA_LIMITS_HARDWS_MIN_ENABLE
	                                : ((flags & QUOTA_LIMITS_HARDWS_MIN_DISABLE) != 0 ? QUOTA_LIMITS_HARDWS_MIN_DISABLE : g_sim_min_flag);
	// The simulated PC's Windows refuses a hard minimum it could not keep (its RAM less 4 GiB for itself): as there.
	const uint64_t total = g_sim_total.load(std::memory_order_relaxed);
	if (hard_min && minimum + (uint64_t {4} << 30u) > total) {
		if (g_sim_refusals.fetch_add(1, std::memory_order_relaxed) < 8) {
			std::printf("[sim-ram] minimo en RAM de %llu MiB rechazado: un PC de %llu MiB no lo da (como alli)\n",
			            static_cast<unsigned long long>(minimum >> 20u), static_cast<unsigned long long>(total >> 20u));
			std::fflush(stdout);
		}
		SetLastError(ERROR_NO_SYSTEM_RESOURCES);
		return false;
	}
	const uint64_t old_hard = g_sim_hard_min.load(std::memory_order_relaxed);
	g_sim_hard_min.store(min_flag == QUOTA_LIMITS_HARDWS_MIN_ENABLE ? minimum : 0, std::memory_order_relaxed);
	const uint64_t cap = SimRamCap();
	// The hard maximum always stays: a caller's soft maximum becomes the simulated PC's cap, a hard one (a trim) at most it.
	const uint64_t game_max = (flags & QUOTA_LIMITS_HARDWS_MAX_ENABLE) != 0 ? std::min(maximum, cap) : cap;
	const BOOL     ok       = SimApplyLocked(minimum, game_max, min_flag);
	if (ok != 0) {
		g_sim_game_min = minimum;
		g_sim_min_flag = min_flag;
	} else {
		g_sim_hard_min.store(old_hard, std::memory_order_relaxed);
	}
	return ok != 0;
}

bool SimRamReapply() {
	if (g_sim_base_cap.load(std::memory_order_acquire) == 0) return false;
	std::lock_guard lock(g_sim_mutex);
	return SimApplyLocked(g_sim_game_min, SimRamCap(), g_sim_min_flag) != 0;
}

void SimRamInstall(uint64_t sim_total, uint64_t base_cap) {
	if (sim_total == 0 || base_cap == 0) return;
	{
		std::lock_guard lock(g_sim_mutex);
		SIZE_T wmin = 0, wmax = 0;
		DWORD  flags = 0;
		GetProcessWorkingSetSizeEx(GetCurrentProcess(), &wmin, &wmax, &flags);
		const uint64_t ballast = g_ram_ballast_bytes.load(std::memory_order_relaxed);
		g_sim_game_min = wmin > ballast ? wmin - ballast : (uint64_t {1} << 20u);
		g_sim_min_flag = (flags & QUOTA_LIMITS_HARDWS_MIN_ENABLE) != 0 ? QUOTA_LIMITS_HARDWS_MIN_ENABLE : QUOTA_LIMITS_HARDWS_MIN_DISABLE;
		g_sim_hard_min.store(g_sim_min_flag == QUOTA_LIMITS_HARDWS_MIN_ENABLE ? g_sim_game_min : 0, std::memory_order_relaxed);
		g_sim_total.store(sim_total, std::memory_order_relaxed);
		g_sim_base_cap.store(base_cap, std::memory_order_release);
	}
	SimRamReapply();
}

bool IsRamBallast(uint64_t allocation_base) {
	const uint32_t n = g_ram_ballast_block_count.load(std::memory_order_acquire);
	for (uint32_t i = 0; i < n; i++)
		if (g_ram_ballast_blocks[i].load(std::memory_order_relaxed) == allocation_base) return true;
	return false;
}
uint64_t SimulationBallast() { return g_simulation_ballast.load(); }

bool MemoryTagsEnabled() {
	// KYTY_MEMORY_TAGS=1 (default off): a regression (black screen after the intro video on an RTX) followed the
	// hooks being on by default; off, operator new/delete are plain malloc/free and Vulkan memory is not wrapped.
	static const bool on = [] {
		const char* text = std::getenv("KYTY_MEMORY_TAGS");
		return text != nullptr && text[0] == '1';
	}();
	return on;
}

void MemoryTagAdd(int tag, int64_t requested, int64_t committed) {
	if (tag < 0 || tag >= MemoryTagCount) return;
	MemoryTags::g_requested[tag].fetch_add(requested, std::memory_order_relaxed);
	MemoryTags::g_committed[tag].fetch_add(committed, std::memory_order_relaxed);
	MemoryTags::g_count[tag].fetch_add(requested >= 0 ? 1 : -1, std::memory_order_relaxed);
}

// (Called by the replaced operator new/delete below.) The block comes from malloc as without tags, only recorded
// here: a block of 1 MiB or more given by VirtualAlloc (as before 53e9bfe8's fix) was invalid wherever free(),
// realloc() or another module's allocator released it (a black screen after the intro video on an RTX). A block that
// free() released stays in the table until its address is recorded again (the summary may then overstate it).
void* LargeNewAllocate(size_t size, void* caller) {
	using namespace MemoryTags;
	void* memory = std::malloc(size);
	if (memory == nullptr) return nullptr;
	const auto address = reinterpret_cast<uint64_t>(memory);
	AcquireSRWLockExclusive(&g_lock);
	if (g_blocks == nullptr)
		g_blocks = static_cast<Block*>(VirtualAlloc(nullptr, Slots * sizeof(Block), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	uint64_t replaced = 0;
	bool     recorded = false;
	if (g_blocks != nullptr) {
		size_t tombstone = Slots;
		size_t i         = Hash(address);
		for (size_t n = 0; n < Slots; n++, i = (i + 1) & (Slots - 1)) {
			if (g_blocks[i].address == address) {
				replaced           = g_blocks[i].size; // (a stale entry: its block was released by free())
				g_blocks[i]        = {address, size, caller};
				recorded           = true;
				break;
			}
			if (g_blocks[i].address == 1 && tombstone == Slots) tombstone = i;
			if (g_blocks[i].address == 0) {
				if (tombstone == Slots && g_used >= Slots / 2) break; // full: not tracked
				if (tombstone == Slots) {
					tombstone = i;
					g_used++;
				}
				g_blocks[tombstone] = {address, size, caller};
				recorded            = true;
				break;
			}
		}
	}
	ReleaseSRWLockExclusive(&g_lock);
	if (recorded) {
		if (replaced != 0) MemoryTagAdd(MemoryTagLargeNew, -static_cast<int64_t>(replaced), -static_cast<int64_t>(replaced));
		MemoryTagAdd(MemoryTagLargeNew, static_cast<int64_t>(size), static_cast<int64_t>(size));
	}
	return memory;
}

// Forgets a recorded block (the caller frees it with free() either way).
bool LargeNewFree(void* memory) {
	using namespace MemoryTags;
	const auto address = reinterpret_cast<uint64_t>(memory);
	if (address <= 1 || g_blocks == nullptr) return false;
	// (Most deletes are of small blocks never recorded: a shared look first, so threads do not queue on it.)
	bool found = false;
	AcquireSRWLockShared(&g_lock);
	for (size_t i = Hash(address), n = 0; n < Slots && g_blocks[i].address != 0; i = (i + 1) & (Slots - 1), n++) {
		if (g_blocks[i].address == address) {
			found = true;
			break;
		}
	}
	ReleaseSRWLockShared(&g_lock);
	if (!found) return false;
	uint64_t size = 0;
	AcquireSRWLockExclusive(&g_lock);
	for (size_t i = Hash(address), n = 0; n < Slots && g_blocks[i].address != 0; i = (i + 1) & (Slots - 1), n++) {
		if (g_blocks[i].address == address) {
			size                = g_blocks[i].size;
			g_blocks[i].address = 1;
			break;
		}
	}
	ReleaseSRWLockExclusive(&g_lock);
	if (size == 0) return false;
	MemoryTagAdd(MemoryTagLargeNew, -static_cast<int64_t>(size), -static_cast<int64_t>(size));
	return true;
}

// The module+offset of a code address ("kyty_emulator.exe+0x1c0482"), to look up in the build's .map/.pdb.
static std::string CallerName(void* caller) {
	HMODULE module = nullptr;
	char    name[MAX_PATH] = "?";
	if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
	                       static_cast<LPCSTR>(caller), &module) != 0 && module != nullptr) {
		char path[MAX_PATH] {};
		if (GetModuleFileNameA(module, path, MAX_PATH) != 0) {
			const char* slash = std::strrchr(path, '\\');
			std::snprintf(name, sizeof(name), "%s", slash != nullptr ? slash + 1 : path);
		}
	}
	char text[MAX_PATH + 32];
	std::snprintf(text, sizeof(text), "%s+0x%llx", name,
	              static_cast<unsigned long long>(reinterpret_cast<uint64_t>(caller) - reinterpret_cast<uint64_t>(module)));
	return text;
}

// Live large new blocks summed by caller, largest first; the allocation bases among top_bases annotated.
static std::vector<std::pair<uint64_t, void*>> LargeNewCallers(const std::set<uint64_t>& top_bases, std::string* annotations) {
	using namespace MemoryTags;
	std::vector<std::pair<uint64_t, void*>> callers; // bytes, caller
	std::unordered_map<void*, uint64_t>     sums;
	// (Copied out under the lock into room reserved before it: no new or delete while it is held, as those take it.)
	std::vector<Block> live;
	live.reserve(Slots / 2 + 1);
	AcquireSRWLockShared(&g_lock);
	if (g_blocks != nullptr)
		for (size_t i = 0; i < Slots && live.size() < live.capacity(); i++)
			if (g_blocks[i].address > 1) live.push_back(g_blocks[i]);
	ReleaseSRWLockShared(&g_lock);
	std::vector<std::pair<uint64_t, void*>> blocks; // address, caller (for the annotations)
	for (const auto& block: live) {
		sums[block.caller] += block.size;
		if (annotations != nullptr && block.size >= (uint64_t {64} << 20u)) blocks.emplace_back(block.address, block.caller);
	}
	for (const auto& [address, caller]: blocks) {
		// (malloc's block sits inside the heap's VirtualAlloc of it: the breakdown lists that allocation's base.)
		MEMORY_BASIC_INFORMATION info {};
		if (VirtualQuery(reinterpret_cast<void*>(address), &info, sizeof(info)) != sizeof(info)) continue;
		const auto base = reinterpret_cast<uint64_t>(info.AllocationBase);
		if (top_bases.count(base) == 0) continue;
		*annotations += " 0x";
		char hex[24];
		std::snprintf(hex, sizeof(hex), "%llx", static_cast<unsigned long long>(base));
		*annotations += hex;
		*annotations += "=new@" + CallerName(caller);
	}
	for (const auto& [caller, bytes]: sums) callers.emplace_back(bytes, caller);
	std::sort(callers.begin(), callers.end(), std::greater<>());
	return callers;
}

// " tagged: vulkan device-local N MiB (commit +M MiB, k), ...; new>=1MiB by caller: module+0xrva=N MiB ..."
static int FormatMemoryTags(char* out, size_t room, const std::set<uint64_t>& top_bases, std::string* annotations) {
	using namespace MemoryTags;
	int len = std::snprintf(out, room, "; tagged:");
	for (int t = 0; t < MemoryTagCount && len > 0 && static_cast<size_t>(len) < room; t++)
		len += std::snprintf(out + len, room - len, "%s %lld MiB (commit %+lld MiB, %lld)", t == 0 ? "" : ",",
		                     static_cast<long long>(g_requested[t].load() >> 20), static_cast<long long>(g_committed[t].load() >> 20),
		                     static_cast<long long>(g_count[t].load()));
	const auto callers = LargeNewCallers(top_bases, annotations);
	if (!callers.empty() && len > 0 && static_cast<size_t>(len) < room) len += std::snprintf(out + len, room - len, "; new>=1MiB by caller:");
	for (size_t i = 0; i < callers.size() && i < 6 && len > 0 && static_cast<size_t>(len) < room - 96; i++)
		len += std::snprintf(out + len, room - len, " %s=%lluMiB", CallerName(callers[i].second).c_str(),
		                     static_cast<unsigned long long>(callers[i].first >> 20u));
	return len;
}

// KYTY_MEMORY_TAGS=1: one line a report, "Memory tags (30 s): private P MiB = tagged T + untagged U; top callers:
// name=N MiB ..." - the ten largest holders of private commit known by caller: the Vulkan memory kinds (what their
// vkAllocateMemory calls added to commit, as one caller each) and the call sites of C++ new of 1 MiB or more (live
// bytes). "untagged" is the rest: the driver's own pools (pipelines), heap blocks under 1 MiB, malloc/VirtualAlloc.
static void PrintMemoryTagSummary(unsigned long seconds) {
	using namespace MemoryTags;
	static const char* const names[MemoryTagCount] = {"vulkan-device-local", "vulkan-host", "vulkan-ballast", "new>=1MiB"};
	const uint64_t private_bytes = ProcessMemory().private_bytes;
	std::vector<std::pair<uint64_t, std::string>> top; // bytes, name
	int64_t tagged = 0;
	for (int t = 0; t < MemoryTagCount; t++) {
		const int64_t committed = std::max<int64_t>(g_committed[t].load(), 0);
		tagged += committed;
		if (t != MemoryTagLargeNew && committed > 0) {
			char label[96];
			std::snprintf(label, sizeof(label), "%s(%lld allocations, %lld MiB asked)", names[t],
			              static_cast<long long>(g_count[t].load()), static_cast<long long>(g_requested[t].load() >> 20));
			top.emplace_back(static_cast<uint64_t>(committed), label);
		}
	}
	for (const auto& [bytes, caller]: LargeNewCallers({}, nullptr)) top.emplace_back(bytes, "new@" + CallerName(caller));
	std::sort(top.begin(), top.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
	std::string line;
	char        head[256];
	const auto  untagged = static_cast<int64_t>(private_bytes) - tagged;
	std::snprintf(head, sizeof(head), "Memory tags (%lu s): private %llu MiB = tagged %lld MiB + untagged %lld MiB; top callers:", seconds,
	              static_cast<unsigned long long>(private_bytes >> 20u), static_cast<long long>(tagged >> 20),
	              static_cast<long long>(untagged / (1 << 20)));
	line = head;
	for (size_t i = 0; i < top.size() && i < 10; i++) {
		char tail[48];
		std::snprintf(tail, sizeof(tail), "=%lluMiB", static_cast<unsigned long long>(top[i].first >> 20u));
		line += " " + top[i].second + tail;
	}
	std::printf("%s\n", line.c_str());
	std::fflush(stdout);
}

// (ram4) The process heaps as the last "Private breakdown" walk saw them: [0] bytes committed in heap segments, [1]
// segments, [2] the largest segment's committed bytes, [3] GetTickCount64 at that walk (all 0 before the first).
static std::atomic<uint64_t> g_heap_commit {0}, g_heap_segments {0}, g_heap_largest {0}, g_heap_tick {0};
void RamLineHeap(uint64_t* out, size_t count);
void RamLineHeap(uint64_t* out, size_t count) {
	const uint64_t v[4] = {g_heap_commit.load(std::memory_order_relaxed), g_heap_segments.load(std::memory_order_relaxed),
	                       g_heap_largest.load(std::memory_order_relaxed), g_heap_tick.load(std::memory_order_relaxed)};
	for (size_t i = 0; i < count && i < 4; i++) out[i] = v[i];
}

// (ram5, with KYTY_RAM_LINE=1, from the breakdown thread after its "Heaps:" line) Two answers to "what fills the C++ heap":
// - "Heaps by heap": the commit of each heap (its segments joined by their header's Heap field). The process heap is
//   malloc/new of the emulator and of every DLL built with the UCRT (the driver's user-mode DLLs too); a heap of its own
//   (HeapCreate) is a DLL's or a library's. Costs nothing beyond the walk already made.
// - KYTY_HEAP_HISTOGRAM_SECONDS=<n> (off by default; at least 120): every n seconds the heaps' busy blocks walked
//   (at least 60; the first walk n seconds after the start; WriteHeapHistogram, the live "heapstats": <log>-heap-<k>.tsv, .sig.tsv, .vm.tsv beside the run's log) and the line
//   "Heap blocks": bytes by what a block starts with (an address in a module = a C++ object's vtable: module+offset, found
//   in the .map; SPIR-V; zero; other data) and the largest groups by size. Every heap is locked while it is walked: a
//   stall of the game of up to a few seconds each time (millions of blocks), and up to 384 MiB of commit for the walk's
//   table, given back after. For a measuring session only.
static void RamFiveHeapHistogram();
static void RamFiveHeapLines(const std::set<uint64_t>& heaps, const std::map<uint64_t, uint64_t>& segment_owner,
                             const std::map<uint64_t, std::pair<uint64_t, DWORD>>& bases) {
	std::map<uint64_t, std::pair<uint64_t, uint64_t>> by_heap; // heap -> committed, segments
	for (const auto base: heaps) {
		const auto found = bases.find(base);
		if (found == bases.end()) continue;
		const auto owner = segment_owner.find(base);
		auto&      use   = by_heap[owner != segment_owner.end() && owner->second != 0 ? owner->second : base];
		use.first += found->second.first;
		use.second++;
	}
	std::vector<std::pair<uint64_t, uint64_t>> order; // committed, heap
	for (const auto& [handle, use]: by_heap) order.emplace_back(use.first, handle);
	std::sort(order.begin(), order.end(), std::greater<>());
	const auto process_heap = reinterpret_cast<uint64_t>(GetProcessHeap());
	char       line[1024];
	int        len = std::snprintf(line, sizeof(line), "Heaps by heap (KYTY_RAM_LINE=1): %zu heaps;", order.size());
	for (size_t i = 0; i < order.size() && i < 8 && len > 0 && len < static_cast<int>(sizeof(line)) - 128; i++) {
		const auto handle = order[i].second;
		len += std::snprintf(line + len, sizeof(line) - len, " 0x%llx=%lluMiB/%llu%s", static_cast<unsigned long long>(handle),
		                     static_cast<unsigned long long>(order[i].first >> 20u),
		                     static_cast<unsigned long long>(by_heap[handle].second),
		                     handle == process_heap ? "(process heap: malloc/new)" : "");
	}
	std::printf("%s (MiB committed/segments)\n", line);
	RamFiveHeapHistogram();
}

static void RamFiveHeapHistogram() {
	static const uint64_t period = [] {
		const char* v = std::getenv("KYTY_HEAP_HISTOGRAM_SECONDS");
		const auto  s = v != nullptr ? std::strtoull(v, nullptr, 10) : 0ull;
		return s == 0 ? uint64_t {0} : std::max<uint64_t>(s, 60) * 1000u; // (ram7: at least 60, was 120)
	}();
	if (period == 0) return;
	// (ram7) Counted from the breakdown thread's start (its first line comes 60 s after it), not from its first line: the
	// 21:43 session (2.5 min of play with 300) never got to a walk.
	static uint64_t last = GetTickCount64() - 60000u, walks = 0;
	if (GetTickCount64() - last < period) return;
	last = GetTickCount64();
	std::string prefix;
	if (const char* log = std::getenv("KYTY_RUN_LOG"); log != nullptr && *log != '\0') {
		prefix = log;
		if (const auto dot = prefix.find(".out.log"); dot != std::string::npos) prefix.resize(dot);
		prefix += "-";
	}
	const std::string path  = prefix + "heap-" + std::to_string(++walks) + ".tsv";
	const auto        begin = std::chrono::steady_clock::now();
	// (Every thread allocating waits for the heap lock this thread holds: not at the lowest priority meanwhile.)
	(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
	const bool ok = WriteHeapHistogram(path.c_str());
	(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
	const auto        ms    = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count();
	FILE*             file  = ok ? std::fopen((path + ".sig.tsv").c_str(), "r") : nullptr;
	if (file == nullptr) {
		std::printf("Heap blocks: the walk failed (%s)\n", path.c_str());
		return;
	}
	std::map<std::string, std::pair<uint64_t, uint64_t>> by_kind; // first word -> blocks, bytes
	std::vector<std::tuple<uint64_t, uint64_t, uint64_t, std::string>> groups; // bytes, size, blocks, kind
	uint64_t total = 0, blocks_total = 0;
	char     text[512];
	(void)std::fgets(text, sizeof(text), file); // (header)
	while (std::fgets(text, sizeof(text), file) != nullptr) {
		long               heap = 0;
		unsigned long long size = 0, count = 0, bytes = 0;
		char               kind[320] {};
		if (std::sscanf(text, "%ld\t%llu\t%319[^\t]\t%llu\t%llu", &heap, &size, kind, &count, &bytes) != 5) continue;
		auto& use = by_kind[kind];
		use.first += count;
		use.second += bytes;
		total += bytes;
		blocks_total += count;
		groups.emplace_back(bytes, size, count, kind);
	}
	std::fclose(file);
	std::vector<std::pair<uint64_t, std::string>> kinds;
	for (const auto& [kind, use]: by_kind) kinds.emplace_back(use.second, kind);
	std::sort(kinds.begin(), kinds.end(), std::greater<>());
	std::sort(groups.begin(), groups.end(), std::greater<>());
	char line[2048];
	int  len = std::snprintf(line, sizeof(line), "Heap blocks (%s, walk %lld ms): %llu MiB busy in %llu blocks; by first word:",
	                         path.c_str(), static_cast<long long>(ms), static_cast<unsigned long long>(total >> 20u),
	                         static_cast<unsigned long long>(blocks_total));
	for (size_t i = 0; i < kinds.size() && i < 12 && len > 0 && len < static_cast<int>(sizeof(line)) - 160; i++)
		len += std::snprintf(line + len, sizeof(line) - len, " %s=%lluMiB/%llu", kinds[i].second.c_str(),
		                     static_cast<unsigned long long>(kinds[i].first >> 20u),
		                     static_cast<unsigned long long>(by_kind[kinds[i].second].first));
	if (len > 0 && len < static_cast<int>(sizeof(line)) - 32) len += std::snprintf(line + len, sizeof(line) - len, "; largest groups:");
	for (size_t i = 0; i < groups.size() && i < 10 && len > 0 && len < static_cast<int>(sizeof(line)) - 160; i++) {
		const auto& [bytes, size, count, kind] = groups[i];
		len += std::snprintf(line + len, sizeof(line) - len, " %llux%llu %s=%lluMiB", static_cast<unsigned long long>(count),
		                     static_cast<unsigned long long>(size), kind.c_str(), static_cast<unsigned long long>(bytes >> 20u));
	}
	std::printf("%s\n", line);
}

// KYTY_MEMORY_BREAKDOWN_SECONDS (default 60, 0 off): where the process's private commit is, from a walk of its
// address space on a low-priority thread (a few ms per walk, off the game's threads): private committed by kind
// (process heaps, executable, read-write), mapped (sections: the guest store), and the largest allocations.
void StartMemoryBreakdown() {
	static std::once_flag once;
	std::call_once(once, [] {
		const char* text    = std::getenv("KYTY_MEMORY_BREAKDOWN_SECONDS");
		// (30 s by default with KYTY_MEMORY_TAGS=1, the tagged summary's period.)
		const auto  seconds = text != nullptr ? std::strtoul(text, nullptr, 10) : MemoryTagsEnabled() ? 30ul : 60ul;
		if (seconds == 0) return;
		std::thread([seconds] {
			SetThreadDescription(GetCurrentThread(), L"Kyty.MemoryBreakdown");
			SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
			for (;;) {
				std::this_thread::sleep_for(std::chrono::seconds(seconds));
				std::set<uint64_t> heaps;
				{
					HANDLE handles[256];
					const DWORD n = GetProcessHeaps(256, handles);
					for (DWORD i = 0; i < n && i < 256; i++) {
						MEMORY_BASIC_INFORMATION h {};
						if (VirtualQuery(handles[i], &h, sizeof(h)) == sizeof(h))
							heaps.insert(reinterpret_cast<uint64_t>(h.AllocationBase));
					}
				}
				std::map<uint64_t, std::pair<uint64_t, DWORD>> bases; // allocation base -> committed private, its protection
				uint64_t heap = 0, exec = 0, rw = 0, other = 0, mapped = 0, image = 0, regions = 0;
				uint64_t heap_segments_found = 0; // (ram4: heap segments told by their header, beyond GetProcessHeaps' bases)
				// (ram5) The heap each segment belongs to (its header's Heap field, +0x28 on x64; a heap's first segment is
				// the heap itself): the "Heaps by heap" line.
				std::map<uint64_t, uint64_t> segment_owner;
				static const bool heap_walk = [] {
					const char* v = std::getenv("KYTY_RAM_LINE");
					return v != nullptr && v[0] == '1';
				}();
				// (ram3) KYTY_PRIVATE_RESIDENCY=1 (off by default): which private allocations are in RAM. The working set
				// is sampled once per MiB of every committed private region of 64 KiB or more (K32QueryWorkingSetEx, 2048
				// samples a call, yielding between calls; ~20-30 thousand samples per pass of this lowest-priority
				// thread) and summed per allocation: "Private residency" below.
				static const bool residency = [] {
					const char* v = std::getenv("KYTY_PRIVATE_RESIDENCY");
					return v != nullptr && v[0] == '1';
				}();
				struct ResidentSample {
					uint64_t address = 0, base = 0, weight = 0;
				};
				std::vector<ResidentSample> resident_samples;
				MEMORY_BASIC_INFORMATION info {};
				for (uint64_t at = 0x10000; VirtualQuery(reinterpret_cast<void*>(at), &info, sizeof(info)) == sizeof(info);) {
					const uint64_t size = info.RegionSize;
					regions++;
					if (info.State == MEM_COMMIT) {
						if (info.Type == MEM_PRIVATE) {
							const auto base = reinterpret_cast<uint64_t>(info.AllocationBase);
							// (ram4) A heap's further segments: GetProcessHeaps names only each heap's first allocation, so a
							// heap grown past it counted as "read-write" ("heaps 1 MiB" with gigabytes of C++ heap: logs
							// 11-15, allocations of 1020 MiB - the NT heap's largest segment - and one growing 220 -> 601 MiB).
							// An NT heap segment starts with its header: signature 0xFFEEFFEE at +0x10. Read with
							// ReadProcessMemory (48 bytes of an allocation's first page: no fault whatever is there).
							// Only with KYTY_RAM_LINE=1 (heap_walk): without it the walk and its line are as before.
							if (heap_walk && reinterpret_cast<uint64_t>(info.BaseAddress) == base && heaps.count(base) == 0 && size >= 0x1000 &&
							    info.Protect == PAGE_READWRITE) {
								uint8_t head[0x30] {};
								SIZE_T  got = 0;
								if (ReadProcessMemory(GetCurrentProcess(), info.BaseAddress, head, sizeof(head), &got) != 0 &&
								    got == sizeof(head)) {
									uint32_t signature = 0;
									std::memcpy(&signature, head + 0x10, sizeof(signature));
									if (signature == 0xFFEEFFEEu) {
										heaps.insert(base);
										heap_segments_found++;
										uint64_t owner = 0;
										std::memcpy(&owner, head + 0x28, sizeof(owner));
										segment_owner[base] = owner;
									}
								}
							}
							auto&      entry = bases[base];
							entry.first += size;
							entry.second = info.AllocationProtect;
							if (residency && size >= 0x10000 && (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) == 0 &&
							    resident_samples.size() < (size_t {1} << 17u)) {
								constexpr uint64_t Stride = uint64_t {1} << 20u;
								const uint64_t     first  = reinterpret_cast<uint64_t>(info.BaseAddress);
								for (uint64_t sample = first; sample < first + size; sample += Stride)
									resident_samples.push_back({sample, base, std::min(Stride, first + size - sample)});
							}
							if (heaps.count(base) != 0) heap += size;
							else if ((info.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE)) != 0) exec += size;
							else if ((info.Protect & PAGE_READWRITE) != 0) rw += size;
							else other += size;
						} else if (info.Type == MEM_MAPPED) {
							mapped += size;
						} else if (info.Type == MEM_IMAGE) {
							image += size;
						}
					}
					const uint64_t next = reinterpret_cast<uint64_t>(info.BaseAddress) + size;
					if (next <= at) break;
					at = next;
				}
				std::vector<std::pair<uint64_t, uint64_t>> top; // committed, base
				top.reserve(bases.size());
				for (const auto& [base, entry]: bases) top.emplace_back(entry.first, base);
				// (ram4) The heaps' commit by segment, for the "[ram+]" line (RamLineHeap) and a line of its own.
				if (heap_walk) {
					uint64_t heap_count = 0, heap_largest = 0;
					for (const auto base: heaps) {
						const auto found = bases.find(base);
						if (found == bases.end()) continue;
						heap_count++;
						heap_largest = std::max(heap_largest, found->second.first);
					}
					g_heap_commit.store(heap, std::memory_order_relaxed);
					g_heap_segments.store(heap_count, std::memory_order_relaxed);
					g_heap_largest.store(heap_largest, std::memory_order_relaxed);
					g_heap_tick.store(GetTickCount64(), std::memory_order_relaxed);
					static uint64_t last_heap = 0;
					std::printf("Heaps: %llu MiB committed in %llu segments (%llu told by their header; the largest %llu MiB), "
					            "%+lld MiB since the last line: the emulator's C++ heap (malloc/new under ~508 KiB a block; "
					            "larger blocks are allocations of their own, in \"read-write\")\n",
					            static_cast<unsigned long long>(heap >> 20u), static_cast<unsigned long long>(heap_count),
					            static_cast<unsigned long long>(heap_segments_found), static_cast<unsigned long long>(heap_largest >> 20u),
					            (static_cast<long long>(heap) - static_cast<long long>(last_heap)) / (1 << 20));
					last_heap = heap;
					RamFiveHeapLines(heaps, segment_owner, bases);
				}
				std::sort(top.begin(), top.end(), std::greater<>());
				char line[1024];
				int  len = std::snprintf(line, sizeof(line),
				                         "Private breakdown: heaps %llu MiB, executable %llu MiB, read-write %llu MiB, other %llu "
				                         "MiB (%zu allocations, %llu regions); mapped views %llu MiB (guest store, not commit "
				                         "when file-backed), images %llu MiB; largest:",
				                         static_cast<unsigned long long>(heap >> 20u), static_cast<unsigned long long>(exec >> 20u),
				                         static_cast<unsigned long long>(rw >> 20u), static_cast<unsigned long long>(other >> 20u),
				                         bases.size(), static_cast<unsigned long long>(regions),
				                         static_cast<unsigned long long>(mapped >> 20u), static_cast<unsigned long long>(image >> 20u));
				for (size_t i = 0; i < top.size() && i < 8 && len > 0 && len < static_cast<int>(sizeof(line)) - 64; i++)
					len += std::snprintf(line + len, sizeof(line) - len, " 0x%llx=%lluMiB%s",
					                     static_cast<unsigned long long>(top[i].second),
					                     static_cast<unsigned long long>(top[i].first >> 20u),
					                     heaps.count(top[i].second) != 0 ? "(heap)" : "");
				// Size buckets of the allocations: many mid-size ones are a pool or the driver, one huge one a store.
				uint64_t small_b = 0, mid_b = 0, large_b = 0;
				for (const auto& [committed, base]: top) (committed < (1u << 20u) ? small_b : committed < (64u << 20u) ? mid_b : large_b) += committed;
				std::set<uint64_t> top_bases;
				for (size_t i = 0; i < top.size() && i < 8; i++) top_bases.insert(top[i].second);
				char        tags[1024];
				std::string annotations;
				tags[0] = '\0';
				if (MemoryTagsEnabled() && FormatMemoryTags(tags, sizeof(tags), top_bases, &annotations) <= 0) tags[0] = '\0';
				if (const uint64_t ballast = g_simulation_ballast.load(); ballast != 0) {
					const size_t used = std::strlen(tags);
					std::snprintf(tags + used, sizeof(tags) - used,
					              "; KYTY_SIMULATE_VRAM_MB ballast %llu MiB of video memory held (its driver commit is the "
					              "test's: not a measurement of a real card)",
					              static_cast<unsigned long long>(ballast >> 20u));
				}
				std::printf("%s; by allocation size: <1 MiB %llu MiB, 1-64 MiB %llu MiB, >=64 MiB %llu MiB%s%s%s\n", line,
				            static_cast<unsigned long long>(small_b >> 20u), static_cast<unsigned long long>(mid_b >> 20u),
				            static_cast<unsigned long long>(large_b >> 20u), tags,
				            annotations.empty() ? "" : "; largest that are new:", annotations.c_str());
				std::fflush(stdout);
				if (residency && !resident_samples.empty()) { // (ram3)
					const auto                             t0 = std::chrono::steady_clock::now();
					std::unordered_map<uint64_t, uint64_t> in_ram; // allocation base -> sampled bytes in the working set
					std::vector<PSAPI_WORKING_SET_EX_INFORMATION> entries(2048);
					bool                                   ok = true;
					for (size_t at = 0; at < resident_samples.size() && ok; at += entries.size()) {
						const size_t n = std::min(entries.size(), resident_samples.size() - at);
						for (size_t i = 0; i < n; i++) {
							entries[i]                = {};
							entries[i].VirtualAddress = reinterpret_cast<PVOID>(resident_samples[at + i].address);
						}
						ok = K32QueryWorkingSetEx(GetCurrentProcess(), entries.data(), static_cast<DWORD>(n * sizeof(entries[0]))) != 0;
						for (size_t i = 0; i < n && ok; i++)
							if ((entries[i].VirtualAttributes.Flags & 1u) != 0) in_ram[resident_samples[at + i].base] += resident_samples[at + i].weight;
						SwitchToThread();
					}
					if (ok) {
						uint64_t all = 0, by_size[3] {}, by_commit[3] {}, in_heaps = 0;
						std::vector<std::pair<uint64_t, uint64_t>> most; // in RAM, base
						for (const auto& [base, entry]: bases) {
							const auto     found = in_ram.find(base);
							const uint64_t ram   = found != in_ram.end() ? std::min(found->second, entry.first) : 0;
							const int      slot  = entry.first < (1u << 20u) ? 0 : entry.first < (64u << 20u) ? 1 : 2;
							by_size[slot] += ram;
							by_commit[slot] += entry.first;
							all += ram;
							if (heaps.count(base) != 0) in_heaps += ram;
							if (ram != 0) most.emplace_back(ram, base);
						}
						std::sort(most.begin(), most.end(), std::greater<>());
						char text[1024];
						int  used = std::snprintf(
                            text, sizeof(text),
                            "Private residency (KYTY_PRIVATE_RESIDENCY=1; a sample per MiB, %zu samples, %.1f ms): about %llu MiB of "
                            "the private memory is in RAM (allocations of 64 KiB or more; heaps %llu); by allocation size, in RAM "
                            "/ committed: <1 MiB %llu/%llu, 1-64 MiB %llu/%llu, >=64 MiB %llu/%llu; most in RAM:",
                            resident_samples.size(),
                            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(),
                            static_cast<unsigned long long>(all >> 20u), static_cast<unsigned long long>(in_heaps >> 20u),
                            static_cast<unsigned long long>(by_size[0] >> 20u), static_cast<unsigned long long>(by_commit[0] >> 20u),
                            static_cast<unsigned long long>(by_size[1] >> 20u), static_cast<unsigned long long>(by_commit[1] >> 20u),
                            static_cast<unsigned long long>(by_size[2] >> 20u), static_cast<unsigned long long>(by_commit[2] >> 20u));
						for (size_t i = 0; i < most.size() && i < 12 && used > 0 && used < static_cast<int>(sizeof(text)) - 64; i++)
							used += std::snprintf(text + used, sizeof(text) - used, " 0x%llx=%llu/%lluMiB",
							                      static_cast<unsigned long long>(most[i].second),
							                      static_cast<unsigned long long>(most[i].first >> 20u),
							                      static_cast<unsigned long long>(bases[most[i].second].first >> 20u));
						std::printf("%s\n", text);
					} else {
						std::printf("Private residency: K32QueryWorkingSetEx failed (0x%08x)\n", static_cast<unsigned>(GetLastError()));
					}
					std::fflush(stdout);
				}
				if (MemoryTagsEnabled()) PrintMemoryTagSummary(seconds);
			}
		}).detach();
	});
}

static std::atomic<void (*)(void (*)())> g_trim_runner {nullptr};
static std::atomic<uint64_t>              g_resident_kept_mb {0}; // KYTY_RESIDENT_MB's hard minimum as Windows took it
static std::atomic<bool>                  g_resident_low {false}; // (ram-carga) the lowered minimum in force

void KeepResident() {
	static std::once_flag once;
	std::call_once(once, [] {
		const char* text = std::getenv("KYTY_RESIDENT_MB");
		const auto  mb   = text != nullptr ? std::strtoull(text, nullptr, 10) : 0ull;
		if (mb == 0) return;
		// (picos7) Windows refuses a hard minimum it cannot give now (seen at 8192 on a 16 GB PC): 1 GiB less each time,
		// down to 4 GiB, instead of nothing kept at all.
		unsigned long long kept = mb;
		bool               ok   = false;
		for (; !ok && kept >= 4096; kept -= 1024) {
			const SIZE_T minimum = static_cast<SIZE_T>(kept << 20u);
			// (The maximum soft: the process may grow past it; the minimum hard: Windows keeps that much in RAM.)
			const SIZE_T maximum = minimum + (SIZE_T {512} << 20u);
			ok = SetWorkingSetLimits(minimum, maximum, QUOTA_LIMITS_HARDWS_MIN_ENABLE | QUOTA_LIMITS_HARDWS_MAX_DISABLE); // (sim-ram5)
			if (ok) break;
		}
		if (ok) g_resident_kept_mb.store(kept, std::memory_order_relaxed);
		std::printf("Memory: %llu MiB kept in RAM (KYTY_RESIDENT_MB=%llu)%s\n", ok ? kept : 0ull, static_cast<unsigned long long>(mb),
		            ok ? "" : ": refused by Windows");
		std::fflush(stdout);
	});
}
static SIZE_T g_ws_min = 0, g_ws_max = 0; // the working set sizes the process started with
static std::atomic<uint64_t> g_cap_max {0}, g_cap_min {0};
static std::atomic<bool>     g_cap_ok {false};
bool TrimWorkingSetTo(uint64_t target_bytes, uint64_t min_bytes);

// (ram-carga, 11-27) KYTY_RESIDENT_TRAS_CARGA_MB=<n>: KYTY_RESIDENT_MB's hard minimum (8192 on 16 GB PCs) holds the working
// set at ~8.2 GB for as long as the game runs (log 20261127-064914: ws 8191-8412 MiB for 290 s, 0.5-0.8 GB available;
// at 292 s it fell to 4.8 GB in 2 s with frames as before, 25-34 ms longest a second, and rose only to 5.4 GB in 20 s:
// the game's hot set is ~5 GB). Called once a second by the black box: while loading (no 3D view, or a new map, for
// less than 30 s) the full minimum; once the 3D view and the map have held 30 s, the minimum lowered to n MiB and the
// working set trimmed once to n + 512 MiB inside the guest memory's quiet window (cold pages to the standby list: no
// data lost, they fault back from RAM while the standby list keeps them). A new map or a loading screen: the full
// minimum again. 0 or unset: off.
void ResidentSettle(uint64_t scene_generation, uint32_t frame_kind, int64_t frame_seconds) {
	RamMonton::AtSecond(frame_kind, frame_seconds); // (ram-monton2: KYTY_RAM_MONTON, the heap's free part at a loading screen)
	static const uint64_t low_mb = [] {
		const char* text = std::getenv("KYTY_RESIDENT_TRAS_CARGA_MB");
		return text != nullptr ? std::strtoull(text, nullptr, 10) : 0ull;
	}();
	const uint64_t full_mb = g_resident_kept_mb.load(std::memory_order_relaxed);
	if (low_mb == 0 || full_mb == 0 || low_mb >= full_mb) return;
	static uint64_t generation = ~0ull, settled_for = ~0ull;
	static int64_t  same_for   = 0;
	if (scene_generation != generation) {
		generation = scene_generation;
		same_for   = 0;
	} else {
		same_for++;
	}
	const bool settled = frame_kind == 1 && frame_seconds >= 30 && same_for >= 30;
	static std::atomic<uint64_t> t_run {0};
	static std::atomic<uint64_t> t_busy {0}; // (the run of the glide going on; 0: none)
	// (ram-carga3, logs 20261127-102325 and 20261127-101545) Lowering the hard minimum 8192 -> 5120 in one call let
	// Windows, short of RAM (0.6-0.8 GB available), take 3.4 GB at once (ws 8.9 -> 5.5 GB in 1 s; the stepped trim then
	// found nothing: "0 pasos") and the pages faulted back as 252-437 ms frames. Now the minimum glides with the working
	// set: each step the cap is ws - 64 MiB and the hard minimum 64 MiB under it, so Windows can never take more than a
	// step (the pages it picks are the ones not accessed lately: its own aging; the hot set stays). Two causes start it:
	// the load ended (3D and map 30 s; down to n + 512 MiB), or RAM short while in 3D (available < 1 GiB, any time: until
	// 1.5 GiB available or n + 512 MiB). A load (new map or no 3D) brings the full minimum back and stops it.
	static std::atomic<uint64_t> g_presion_fin_ms {0}; // (RAM-3D-TOPE) fin de la ultima tanda por presion en 3D
	const auto glide = [](const char* why, bool pressure, uint64_t step_mb, int sleep_ms) {
		if (t_busy.load(std::memory_order_acquire) != 0) return;
		constexpr uint64_t PresionCadaS = 20;
		if (pressure) {
			const uint64_t fin = g_presion_fin_ms.load(std::memory_order_acquire);
			if (fin != 0 && GetTickCount64() - fin < PresionCadaS * 1000) return;
		}
		g_resident_low.store(true, std::memory_order_release);
		const uint64_t run = t_run.fetch_add(1, std::memory_order_acq_rel) + 1;
		t_busy.store(run, std::memory_order_release);
		std::thread([run, why, pressure, step_mb, sleep_ms] {
			SetThreadDescription(GetCurrentThread(), L"Kyty.RamCarga");
			const auto t0 = std::chrono::steady_clock::now();
			const auto faults = [] {
				PROCESS_MEMORY_COUNTERS pmc {};
				pmc.cb = sizeof(pmc);
				return GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)) != 0 ? uint64_t {pmc.PageFaultCount} : 0ull;
			};
			const uint64_t before       = ProcessMemory().working_set;
			const uint64_t avail_before = AvailablePhysicalMemory();
			const uint64_t goal         = (low_mb + 512) << 20u;
			const uint64_t step         = step_mb << 20u;
			int            steps        = 0;
			uint64_t       last_min     = 0;
			// (RAM-3D-TOPE, 12-11) Log 20261211-004505-717 (16 GB, sin-tirones): las tandas "poca RAM libre en 3D" recortaron
			// 2159 MiB en 4377 ms (276671 faltas de pagina en 1 s, fotogramas de 414/106 ms), 645 MiB (211350 faltas, 510/174 ms)
			// y 1116 MiB (214/166 ms): Windows mete lo recortado en su compresion (2900-3460 MiB) y el juego lo vuelve a tocar.
			// En 3D: como mucho PresionMaxMiB por tanda y una tanda cada PresionCadaS; la carga/niebla no cambia.
			constexpr uint64_t PresionMaxMiB = 256;
			for (uint64_t ws = before; ws > goal && steps < 200; ++steps) {
				if (t_run.load(std::memory_order_acquire) != run || !g_resident_low.load(std::memory_order_acquire)) break;
				if (pressure && AvailablePhysicalMemory() >= (1536ull << 20u)) break;
				if (pressure && before > ProcessMemory().working_set + (PresionMaxMiB << 20u)) break;
				const uint64_t target  = ws > goal + step ? ws - step : goal;
				const uint64_t minimum = target - step > (low_mb << 20u) ? target - step : (low_mb << 20u);
				if (!TrimWorkingSetTo(target, minimum)) break;
				last_min = minimum;
				std::this_thread::sleep_for(std::chrono::milliseconds(sleep_ms));
				const uint64_t now = ProcessMemory().working_set;
				ws = now < ws ? now : target; // (the game grows meanwhile: go on from the target)
			}
			const uint64_t after       = ProcessMemory().working_set;
			const uint64_t avail_after = AvailablePhysicalMemory();
			const double   ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
			const uint64_t f0 = faults();
			std::this_thread::sleep_for(std::chrono::seconds(1));
			const uint64_t refaults = faults() - f0;
			if (pressure) g_presion_fin_ms.store(GetTickCount64(), std::memory_order_release);
			std::printf("[ram-carga] %s: minimo en RAM -> %llu MiB; working set %llu -> %llu MiB (%llu MiB recortados) en %d pasos "
			            "de %llu MiB; disponible %llu -> %llu MiB; %.0f ms; faltas de pagina 1 s despues %llu\n",
			            why, static_cast<unsigned long long>(last_min >> 20u), static_cast<unsigned long long>(before >> 20u),
			            static_cast<unsigned long long>(after >> 20u),
			            static_cast<unsigned long long>(before > after ? (before - after) >> 20u : 0ull), steps,
			            static_cast<unsigned long long>(step_mb),
			            static_cast<unsigned long long>(avail_before >> 20u), static_cast<unsigned long long>(avail_after >> 20u),
			            ms, static_cast<unsigned long long>(refaults));
			std::fflush(stdout);
			uint64_t mine = run;
			t_busy.compare_exchange_strong(mine, 0, std::memory_order_acq_rel);
		}).detach();
	};
	// (ram-carga4, idea del usuario 11-27) While the load screen / fog is up (no 3D view for 1 s or more) a hitch is not
	// seen: the RAM goes back there, in 256 MiB steps 20 ms apart, down to n + 512 MiB (the 8 GB minimum is no longer put
	// back on a load). In 3D only the 64 MiB steps when RAM is short.
	if (!settled) {
		if (frame_kind != 1) settled_for = ~0ull; // (a loading screen on the same map, e.g. a death: settled again after it)
		if (frame_kind == 2 && frame_seconds >= 1) {
			if (ProcessMemory().working_set > ((low_mb + 512 + 256) << 20u)) glide("carga/niebla (sin vista 3D)", false, 256, 20);
			return;
		}
		if (frame_kind == 1 && AvailablePhysicalMemory() < (1024ull << 20u) &&
		    ProcessMemory().working_set > ((low_mb + 512) << 20u))
			glide("poca RAM libre en 3D", true, 64, 100);
		return;
	}
	if (settled_for == generation) {
		if (AvailablePhysicalMemory() < (1024ull << 20u) && ProcessMemory().working_set > ((low_mb + 512) << 20u))
			glide("poca RAM libre en 3D", true, 64, 100);
		return;
	}
	settled_for = generation;
	t_run.fetch_add(1, std::memory_order_acq_rel); // (a pressure glide hands over: the settled one goes to the goal)
	t_busy.store(0, std::memory_order_release);
	glide("carga terminada (3D y mapa 30 s)", false, 64, 100);
}

bool TrimWorkingSetTo(uint64_t target_bytes, uint64_t min_bytes) {
	if (target_bytes == 0 || min_bytes >= target_bytes) return false;
	g_cap_max.store(target_bytes, std::memory_order_relaxed);
	g_cap_min.store(min_bytes, std::memory_order_relaxed);
	const auto call = [] {
		const auto maximum = static_cast<SIZE_T>(g_cap_max.load(std::memory_order_relaxed));
		const auto  wanted   = static_cast<SIZE_T>(g_cap_min.load(std::memory_order_relaxed));
		const DWORD min_flag = wanted != 0 ? QUOTA_LIMITS_HARDWS_MIN_ENABLE : QUOTA_LIMITS_HARDWS_MIN_DISABLE;
		SIZE_T      minimum  = wanted;
		if (minimum == 0) {
			// (No hard minimum: the soft one the process has, under the maximum.)
			DWORD  flags = 0;
			SIZE_T wmax  = 0;
			GetProcessWorkingSetSizeEx(GetCurrentProcess(), &minimum, &wmax, &flags);
			if (minimum == 0 || minimum >= maximum) minimum = SIZE_T {1} << 20u;
		}
		// Hard maximum: Windows trims down to it now, inside the quiet window. Then soft again at once, so that no
		// page is taken out later while a guest view's protection changes (0x1A, local-platform.h).
		const BOOL ok = SetWorkingSetLimits(minimum, maximum, QUOTA_LIMITS_HARDWS_MAX_ENABLE | min_flag) ? TRUE : FALSE; // (sim-ram5)
		SetWorkingSetLimits(minimum, maximum + (SIZE_T {512} << 20u), QUOTA_LIMITS_HARDWS_MAX_DISABLE | min_flag);
		g_cap_ok.store(ok != FALSE, std::memory_order_relaxed);
	};
	if (auto* runner = g_trim_runner.load(std::memory_order_acquire); runner != nullptr) runner(call);
	else call();
	return g_cap_ok.load(std::memory_order_relaxed);
}
void SetTrimRunner(void (*runner)(void (*call)())) {
	g_trim_runner.store(runner, std::memory_order_release);
}

void RunTrimQuiet(void (*call)()) {
	if (auto* runner = g_trim_runner.load(std::memory_order_acquire); runner != nullptr) runner(call);
	else call();
}

void StartWorkingSetTrim() {
	static std::once_flag once;
	std::call_once(once, [] {
		const char* text    = std::getenv("KYTY_TRIM_RAM_SECONDS");
		const auto  seconds = text != nullptr ? std::strtoul(text, nullptr, 10) : 0ul;
		if (seconds == 0) return;
		// KYTY_SOFT_RELEASE=1: no working set trim at all (it pages out; soft-release.cpp gives RAM back without it).
		if (const char* soft = std::getenv("KYTY_SOFT_RELEASE"); soft != nullptr && soft[0] == '1') {
			std::printf("RAM trim: off (KYTY_SOFT_RELEASE=1)\n");
			std::fflush(stdout);
			return;
		}
		// KYTY_TRIM_RAM_MB (default 8192): only a working set past it is emptied. Emptying it every minute
		// regardless re-faulted the 4-5 GB the game touches in a minute each time (10-10, 1-1 to the boss).
		const char* limit_text = std::getenv("KYTY_TRIM_RAM_MB");
		const auto  limit      = (limit_text != nullptr ? std::strtoull(limit_text, nullptr, 10) : 8192ull) << 20u;
		{
			DWORD flags = 0;
			GetProcessWorkingSetSizeEx(GetCurrentProcess(), &g_ws_min, &g_ws_max, &flags);
		}
		std::thread([seconds, limit] {
			SetThreadDescription(GetCurrentThread(), L"Kyty.TrimRam");
			for (uint32_t count = 0;; ++count) {
				std::this_thread::sleep_for(std::chrono::seconds(seconds));
				const auto before = ProcessMemory().working_set;
				if (before <= limit) continue;
				// In steps of 512 MiB down to half the limit (a hard working set maximum lowered each step, then soft
				// again), each with every guest map, unmap and protection change held off (the guest memory's runner):
				// emptying it at once stalled a frame 135-230 ms (10-19, Turbo 2.0).
				const auto run = [](void (*call)()) {
					if (auto* runner = g_trim_runner.load(std::memory_order_acquire); runner != nullptr) runner(call);
					else call();
				};
				static std::atomic<uint64_t> g_step_target {0};
				const uint64_t               floor = limit / 2;
				for (uint64_t ws = before; ws > floor;) {
					const uint64_t target = ws > floor + (512ull << 20u) ? ws - (512ull << 20u) : floor;
					g_step_target.store(target, std::memory_order_relaxed);
					run([] {
						SetWorkingSetLimits(1u << 20u, g_step_target.load(std::memory_order_relaxed),
						                    QUOTA_LIMITS_HARDWS_MAX_ENABLE | QUOTA_LIMITS_HARDWS_MIN_DISABLE); // (sim-ram5)
					});
					std::this_thread::sleep_for(std::chrono::milliseconds(50));
					const auto now = ProcessMemory().working_set;
					if (now >= ws) break; // (no progress)
					ws = now;
				}
				// (Soft again: the game grows back as it needs.)
				// ((-1, -1) would empty it: the sizes the process started with.)
				SetWorkingSetLimits(g_ws_min, g_ws_max, QUOTA_LIMITS_HARDWS_MAX_DISABLE | QUOTA_LIMITS_HARDWS_MIN_DISABLE); // (sim-ram5)
				if (count < 8 || count % 16 == 0) {
					std::printf("RAM trim: working set %llu -> %llu MiB\n", static_cast<unsigned long long>(before >> 20u),
					            static_cast<unsigned long long>(ProcessMemory().working_set >> 20u));
					std::fflush(stdout);
				}
			}
		}).detach();
	});
}

uint64_t PhysicalMemory() {
	if (const char* simulate = std::getenv("KYTY_SIMULATE_RAM_MB"); simulate != nullptr && *simulate != '\0')
		return std::strtoull(simulate, nullptr, 10) << 20u;
	MEMORYSTATUSEX status {};
	status.dwLength = sizeof(status);
	return GlobalMemoryStatusEx(&status) != 0 ? status.ullTotalPhys : 0;
}

uint64_t AvailablePhysicalMemory() {
	MEMORYSTATUSEX status {};
	status.dwLength = sizeof(status);
	const uint64_t real = GlobalMemoryStatusEx(&status) != 0 ? status.ullAvailPhys : 0;
	// (sim-ram6) The simulated PC (fixed ballast, ram-guard.cpp): what this PC has available is what that PC would have.
	if (const uint64_t sim = g_sim_total.load(std::memory_order_relaxed); sim != 0) return std::min(real, sim);
	return real;
}

void LogAddressSpace(const char* label, uint64_t begin, uint64_t end) {
	struct Allocation {
		uint64_t base = 0, size = 0, committed = 0;
		DWORD    type = 0;
	};
	std::vector<Allocation>                    allocations;
	std::vector<std::pair<uint64_t, uint64_t>> gaps;
	for (uint64_t address = begin; address < end;) {
		MEMORY_BASIC_INFORMATION info {};
		if (VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) == 0) break;
		const auto base = reinterpret_cast<uint64_t>(info.BaseAddress);
		const auto size = std::min<uint64_t>(static_cast<uint64_t>(info.RegionSize), end - base);
		if (info.State == MEM_FREE) {
			if (size >= (uint64_t {1} << 30u)) gaps.emplace_back(base, size);
		} else {
			const auto allocation = reinterpret_cast<uint64_t>(info.AllocationBase);
			if (allocations.empty() || allocations.back().base != allocation)
				allocations.push_back({.base = allocation, .type = info.Type});
			allocations.back().size += size;
			if (info.State == MEM_COMMIT) allocations.back().committed += size;
		}
		address = base + static_cast<uint64_t>(info.RegionSize);
	}
	std::printf("Address space %s (0x%llx-0x%llx):\n", label, static_cast<unsigned long long>(begin),
	            static_cast<unsigned long long>(end));
	uint64_t small_count = 0, small_bytes = 0;
	for (const auto& allocation: allocations) {
		if (allocation.size < (uint64_t {16} << 20u)) {
			++small_count;
			small_bytes += allocation.size;
			continue;
		}
		const char* type = allocation.type == MEM_IMAGE ? "image" : allocation.type == MEM_MAPPED ? "mapped" : "private";
		std::printf("  0x%012llx %9.2f GiB %s, %.2f GiB committed\n", static_cast<unsigned long long>(allocation.base),
		            static_cast<double>(allocation.size) / (1u << 30u), type,
		            static_cast<double>(allocation.committed) / (1u << 30u));
	}
	std::printf("  and %llu allocations under 16 MiB (%.2f GiB)\n", static_cast<unsigned long long>(small_count),
	            static_cast<double>(small_bytes) / (1u << 30u));
	for (const auto& [base, size]: gaps)
		std::printf("  free 0x%012llx %9.2f GiB\n", static_cast<unsigned long long>(base),
		            static_cast<double>(size) / (1u << 30u));
	std::fflush(stdout);
}

static IDXGIAdapter3* g_video_memory_adapter = nullptr;
static LUID           g_video_memory_luid {};

bool OpenVideoMemoryAdapter(const uint8_t* luid) {
	HMODULE dxgi = LoadLibraryA("dxgi.dll");
	if (dxgi == nullptr || g_video_memory_adapter != nullptr) return g_video_memory_adapter != nullptr;
	using CreateFactory = HRESULT(WINAPI*)(REFIID, void**);
	const auto     create  = reinterpret_cast<CreateFactory>(GetProcAddress(dxgi, "CreateDXGIFactory1"));
	IDXGIFactory4* factory = nullptr;
	if (create == nullptr || FAILED(create(__uuidof(IDXGIFactory4), reinterpret_cast<void**>(&factory)))) return false;
	LUID id {};
	std::memcpy(&id, luid, sizeof(id));
	g_video_memory_luid = id;
	if (FAILED(factory->EnumAdapterByLuid(id, __uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&g_video_memory_adapter))))
		g_video_memory_adapter = nullptr;
	factory->Release();
	return g_video_memory_adapter != nullptr;
}

bool QueryVideoMemory(uint64_t* usage, uint64_t* budget) {
	DXGI_QUERY_VIDEO_MEMORY_INFO info {};
	if (g_video_memory_adapter == nullptr ||
	    FAILED(g_video_memory_adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info)))
		return false;
	*usage  = info.CurrentUsage;
	*budget = info.Budget;
	return true;
}

// (VRAM-REAL, 11-24) Dedicated video memory of the whole adapter (every process: this one, the desktop, a browser):
// Windows' counter "\\GPU Adapter Memory(luid_..._phys_N)\\Dedicated Usage" (what Task Manager's performance tab
// shows), read through pdh.dll loaded at run time by a thread every 2 s (a PDH read of the GPU counters can take
// tens of ms). The caller reads the last figure.
static std::atomic<uint64_t> g_adapter_dedicated {0};
static std::atomic<uint64_t> g_adapter_others {0};
static std::atomic<bool>     g_adapter_dedicated_ok {false};
static void AdapterDedicatedThread() {
	HMODULE pdh = LoadLibraryA("pdh.dll");
	if (pdh == nullptr) return;
	using OpenQuery  = LONG(WINAPI*)(LPCWSTR, DWORD_PTR, HANDLE*);
	using AddCounter = LONG(WINAPI*)(HANDLE, LPCWSTR, DWORD_PTR, HANDLE*);
	using Collect    = LONG(WINAPI*)(HANDLE);
	using GetArray   = LONG(WINAPI*)(HANDLE, DWORD, LPDWORD, LPDWORD, void*);
	const auto open    = reinterpret_cast<OpenQuery>(GetProcAddress(pdh, "PdhOpenQueryW"));
	const auto add     = reinterpret_cast<AddCounter>(GetProcAddress(pdh, "PdhAddEnglishCounterW"));
	const auto collect = reinterpret_cast<Collect>(GetProcAddress(pdh, "PdhCollectQueryData"));
	const auto get     = reinterpret_cast<GetArray>(GetProcAddress(pdh, "PdhGetFormattedCounterArrayW"));
	HANDLE     query = nullptr, counter = nullptr;
	if (open == nullptr || add == nullptr || collect == nullptr || get == nullptr || open(nullptr, 0, &query) != 0 ||
	    add(query, L"\\GPU Adapter Memory(*)\\Dedicated Usage", 0, &counter) != 0)
		return;
	wchar_t prefix[64];
	std::swprintf(prefix, 64, L"luid_0x%08X_0x%08X", static_cast<unsigned>(g_video_memory_luid.HighPart),
	              static_cast<unsigned>(g_video_memory_luid.LowPart));
	const size_t      prefix_length = std::wcslen(prefix);
	std::vector<char> items;
	for (;;) {
		if (collect(query) == 0) {
			DWORD bytes = 0, count = 0;
			// PDH_FMT_LARGE 0x400; PDH_MORE_DATA 0x800007D2
			if (static_cast<DWORD>(get(counter, 0x400, &bytes, &count, nullptr)) == 0x800007D2u && bytes != 0) {
				items.resize(bytes);
				if (get(counter, 0x400, &bytes, &count, items.data()) == 0) {
					struct Item {
						LPWSTR name;
						DWORD  status;
						DWORD  pad;
						LONGLONG value;
					};
					static_assert(sizeof(Item) == sizeof(void*) + 16, "PDH_FMT_COUNTERVALUE_ITEM_W");
					uint64_t total = 0;
					bool     found = false;
					const auto* list = reinterpret_cast<const Item*>(items.data());
					for (DWORD i = 0; i < count; i++) {
						if (list[i].name == nullptr || _wcsnicmp(list[i].name, prefix, prefix_length) != 0) continue;
						found = true;
						total += static_cast<uint64_t>(std::max<LONGLONG>(list[i].value, 0));
					}
					uint64_t own = 0, own_budget = 0;
					if (found && QueryVideoMemory(&own, &own_budget)) {
						g_adapter_dedicated.store(total, std::memory_order_relaxed);
						g_adapter_others.store(total > own ? total - own : 0, std::memory_order_relaxed);
						g_adapter_dedicated_ok.store(true, std::memory_order_release);
					}
				}
			}
		}
		Sleep(2000);
	}
}

bool QueryAdapterDedicatedUsage(uint64_t* all, uint64_t* others) {
	if (g_video_memory_adapter == nullptr) return false;
	static std::once_flag started;
	std::call_once(started, [] { std::thread(AdapterDedicatedThread).detach(); });
	if (!g_adapter_dedicated_ok.load(std::memory_order_acquire)) return false;
	*all    = g_adapter_dedicated.load(std::memory_order_relaxed);
	*others = g_adapter_others.load(std::memory_order_relaxed);
	return true;
}

bool QuerySharedGpuMemory(uint64_t* usage) {
	DXGI_QUERY_VIDEO_MEMORY_INFO info {};
	if (g_video_memory_adapter == nullptr ||
	    FAILED(g_video_memory_adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &info)))
		return false;
	*usage = info.CurrentUsage;
	return true;
}

bool IsNvidiaSigned(const std::wstring& path) {
	WINTRUST_FILE_INFO file {};
	file.cbStruct      = sizeof(file);
	file.pcwszFilePath = path.c_str();
	WINTRUST_DATA data {};
	data.cbStruct            = sizeof(data);
	data.dwUIChoice          = WTD_UI_NONE;
	data.fdwRevocationChecks = WTD_REVOKE_NONE;
	data.dwUnionChoice       = WTD_CHOICE_FILE;
	data.pFile               = &file;
	data.dwStateAction       = WTD_STATEACTION_VERIFY;
	data.dwProvFlags         = WTD_CACHE_ONLY_URL_RETRIEVAL;
	GUID       action        = WINTRUST_ACTION_GENERIC_VERIFY_V2;
	const LONG status        = WinVerifyTrust(static_cast<HWND>(INVALID_HANDLE_VALUE), &action, &data);
	bool       nvidia        = false;
	if (status == ERROR_SUCCESS) {
		// The signer: the leaf certificate of the first signature's chain.
		auto* provider = WTHelperProvDataFromStateData(data.hWVTStateData);
		auto* signer   = provider != nullptr ? WTHelperGetProvSignerFromChain(provider, 0, FALSE, 0) : nullptr;
		auto* cert     = signer != nullptr ? WTHelperGetProvCertFromChain(signer, 0) : nullptr;
		wchar_t name[256] {};
		if (cert != nullptr && cert->pCert != nullptr &&
		    CertGetNameStringW(cert->pCert, CERT_NAME_SIMPLE_DISPLAY_TYPE, 0, nullptr, name, 256) > 1)
			nvidia = std::wstring(name) == L"NVIDIA Corporation";
	}
	data.dwStateAction = WTD_STATEACTION_CLOSE;
	(void)WinVerifyTrust(static_cast<HWND>(INVALID_HANDLE_VALUE), &action, &data);
	return nvidia;
}

#else

void SetThreadName(const char* name) {
	(void)pthread_setname_np(pthread_self(), name);
}

uint32_t ThreadId() {
	return static_cast<uint32_t>(syscall(SYS_gettid));
}

static bool MaskToSet(uint64_t mask, cpu_set_t* set) {
	CPU_ZERO(set);
	for (int cpu = 0; cpu < 64; ++cpu)
		if ((mask >> cpu) & 1u) CPU_SET(cpu, set);
	return mask != 0;
}

void AutoVcacheRenderCpus() {}

void PinThreadToCpuList(const char* list) {
	cpu_set_t set;
	if (MaskToSet(CpuListMask(list), &set)) (void)sched_setaffinity(0, sizeof(set), &set);
}

bool PinThreadHandleToCpuList(uint64_t handle, const char* list) {
	cpu_set_t set;
	return handle != 0 && MaskToSet(CpuListMask(list), &set) &&
	       pthread_setaffinity_np(static_cast<pthread_t>(handle), sizeof(set), &set) == 0;
}

bool SetProcessDefaultCpuList(const char* /*list*/) {
	return false;
}

static double ClockSeconds(clockid_t clock) {
	timespec now {};
	if (clock_gettime(clock, &now) != 0) return 0;
	return static_cast<double>(now.tv_sec) + static_cast<double>(now.tv_nsec) / 1e9;
}

uint64_t CurrentThreadHandle() {
	return static_cast<uint64_t>(pthread_self());
}

double ThreadCpuSeconds(uint64_t handle) {
	clockid_t clock {};
	if (pthread_getcpuclockid(static_cast<pthread_t>(handle), &clock) != 0) return 0;
	return ClockSeconds(clock);
}

// The thread's CPU time in TSC ticks, as Windows' thread cycle count is (the slow-frame lines' cpu=: busy wall time well
// over it is time the thread was blocked or not running). The TSC rate is measured once.
uint64_t CurrentThreadCycles() {
	static const double ticks_per_ns = [] {
		const auto     start = std::chrono::steady_clock::now();
		const uint64_t first = __rdtsc();
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
		const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start).count();
		return ns > 0 ? static_cast<double>(__rdtsc() - first) / static_cast<double>(ns) : 0.0;
	}();
	timespec time {};
	if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &time) != 0) return 0;
	return static_cast<uint64_t>((static_cast<double>(time.tv_sec) * 1e9 + static_cast<double>(time.tv_nsec)) * ticks_per_ns);
}

int CurrentThreadPriority() {
	return 0;
}

NormalPriority::NormalPriority() {
	errno           = 0;
	const int value = getpriority(PRIO_PROCESS, static_cast<id_t>(syscall(SYS_gettid)));
	m_saved         = value;
	m_changed = errno == 0 && value < 0 && setpriority(PRIO_PROCESS, static_cast<id_t>(syscall(SYS_gettid)), 0) == 0;
}

NormalPriority::~NormalPriority() {
	if (m_changed) (void)setpriority(PRIO_PROCESS, static_cast<id_t>(syscall(SYS_gettid)), m_saved);
}

uint32_t CurrentCpu() {
#if defined(__linux__)
	const int cpu = sched_getcpu();
	return cpu >= 0 ? static_cast<uint32_t>(cpu) : 0;
#else
	return 0;
#endif
}

uint64_t CoreMaskOfCpu(uint32_t /*cpu*/) {
	return 0;
}

uint64_t L3MaskOfCpu(uint32_t /*cpu*/) {
	return 0;
}

uint64_t CpuListToMask(const char* list) {
	return CpuListMask(list);
}

uint64_t PerformanceCpuMask() {
	return 0;
}

bool SetCurrentThreadMask(uint64_t mask) {
#if defined(__linux__)
	cpu_set_t set;
	return MaskToSet(mask, &set) && sched_setaffinity(0, sizeof(set), &set) == 0;
#else
	(void)mask;
	return false;
#endif
}

bool ProcessCpusIdleTime(uint64_t* idle_100ns, uint64_t* cpus) {
#if defined(__linux__)
	cpu_set_t set;
	CPU_ZERO(&set);
	if (sched_getaffinity(getpid(), sizeof(set), &set) != 0) return false;
	FILE* stat = std::fopen("/proc/stat", "r");
	if (stat == nullptr) return false;
	static const long ticks = sysconf(_SC_CLK_TCK);
	uint64_t          idle = 0, mask = 0;
	char              line[512];
	while (std::fgets(line, sizeof(line), stat) != nullptr) {
		// "cpuN user nice system idle iowait ...": the processors' lines (not the "cpu " total).
		unsigned           cpu = 0;
		unsigned long long user = 0, nice = 0, system = 0, idle_ticks = 0, iowait = 0;
		if (std::strncmp(line, "cpu", 3) != 0 || line[3] < '0' || line[3] > '9' ||
		    std::sscanf(line, "cpu%u %llu %llu %llu %llu %llu", &cpu, &user, &nice, &system, &idle_ticks, &iowait) != 6 ||
		    cpu >= 64 || !CPU_ISSET(cpu, &set))
			continue;
		idle += (idle_ticks + iowait) * 10'000'000ull / static_cast<uint64_t>(ticks > 0 ? ticks : 100);
		mask |= uint64_t {1} << cpu;
	}
	std::fclose(stat);
	*idle_100ns = idle;
	*cpus       = mask;
	return mask != 0;
#else
	(void)idle_100ns;
	(void)cpus;
	return false;
#endif
}

bool CpuIdleTimes(uint64_t* /*idle_100ns*/, uint32_t /*count*/) {
	return false;
}

uint64_t ProcessAffinityCpuMask() {
	return 0;
}

bool SetProcessDefaultCpus(uint64_t /*mask*/) {
	return false;
}

bool SetCurrentThreadCpus(uint64_t /*mask*/) {
	return false;
}

uint64_t OpenKeptReadFile(const std::string& /*path*/, uint64_t* /*size*/) {
	return 0;
}

uint32_t ReadOpenFileAt(uint64_t /*file*/, uint64_t /*offset*/, void* /*buffer*/, uint32_t /*size*/) {
	return 0;
}

void PrefetchKeptFile(const std::string& /*path*/) {}

uint32_t UncachedReadMinBytes() {
	return 0;
}

uint64_t AvailablePhysicalBytes() {
	return 0;
}

uint32_t ReadOpenFileAtUncached(uint64_t /*file*/, uint64_t /*offset*/, void* /*buffer*/, uint32_t /*size*/) {
	return 0;
}

void FollowKeptFiles(const std::string& /*recording*/, const std::string& /*root*/) {}

std::vector<std::pair<uint32_t, std::string>> ProcessThreads() {
	return {};
}

// Windows samples another thread's stack (SuspendThread + GetThreadContext + unwind data). Linux has no such
// cross-thread sampler here: ProcessThreads() is empty, so the diagnostic's per-thread dump stays empty and these
// are never reached; they exist so the callers compile and link.
void PrepareSampling() {}

uint64_t OpenThreadForSampling(uint32_t /*thread_id*/) {
	return 0;
}

void CloseThreadForSampling(uint64_t /*handle*/) {}

bool SampleThread(uint64_t /*handle*/, uint64_t /*stack_low*/, uint64_t /*stack_high*/, uint64_t* /*out*/,
                  size_t /*words*/) {
	return false;
}

double NamedThreadsCpuSeconds(const char* name) {
	double     total = 0;
	const long ticks = sysconf(_SC_CLK_TCK);
	if (auto* dir = opendir("/proc/self/task")) {
		while (auto* entry = readdir(dir)) {
			if (entry->d_name[0] == '.') continue;
			char path[64], comm[32] {};
			std::snprintf(path, sizeof(path), "/proc/self/task/%s/comm", entry->d_name);
			if (auto* f = std::fopen(path, "re")) {
				if (std::fgets(comm, sizeof(comm), f)) comm[std::strcspn(comm, "\n")] = 0;
				std::fclose(f);
			}
			if (std::strcmp(comm, name) != 0) continue;
			std::snprintf(path, sizeof(path), "/proc/self/task/%s/stat", entry->d_name);
			if (auto* f = std::fopen(path, "re")) {
				char line[1024] {};
				if (std::fgets(line, sizeof(line), f)) {
					const char*        rest  = std::strrchr(line, ')');
					unsigned long long utime = 0, stime = 0;
					if (rest && std::sscanf(rest + 2, "%*c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %llu %llu",
					                        &utime, &stime) == 2)
						total += static_cast<double>(utime + stime) / static_cast<double>(ticks);
				}
				std::fclose(f);
			}
		}
		closedir(dir);
	}
	return total;
}

bool FlushProcessWriteBuffers() {
	return false;
}

bool CurrentThreadStack(uint64_t* low, uint64_t* high) {
	pthread_attr_t attr;
	bool           found = false;
	if (pthread_getattr_np(pthread_self(), &attr) == 0) {
		void*  stack = nullptr;
		size_t size  = 0;
		if (pthread_attr_getstack(&attr, &stack, &size) == 0) {
			*low  = reinterpret_cast<uint64_t>(stack);
			*high = *low + size;
			found = true;
		}
		pthread_attr_destroy(&attr);
	}
	return found;
}

void AvoidCpuList(const char* avoid_cpus) {
	cpu_set_t set;
	if (const auto avoid = CpuListMask(avoid_cpus); avoid != 0 && sched_getaffinity(0, sizeof(set), &set) == 0) {
		for (int cpu = 0; cpu < 64; ++cpu)
			if ((avoid >> cpu) & 1u) CPU_CLR(cpu, &set);
		if (CPU_COUNT(&set) != 0) (void)sched_setaffinity(0, sizeof(set), &set);
	}
}

void MakeBackgroundThread(const char* avoid_cpus) {
	(void)setpriority(PRIO_PROCESS, static_cast<id_t>(ThreadId()), 10);
	AvoidCpuList(avoid_cpus);
}

void MakeBackgroundIoThread() {
	(void)setpriority(PRIO_PROCESS, static_cast<id_t>(ThreadId()), 19);
}

void MakeCriticalThread() {}

uint32_t AllCpus() {
	return std::max(1u, std::thread::hardware_concurrency());
}
void ApplyGameCpus() {}
void StartCpuVieja() {}
void MakeShaderWorkerThread() {
	MakeBackgroundThread(nullptr);
}
void   BackgroundThreadsMode(bool /*on*/, uint64_t /*avoid_mask*/) {}
void   ShaderWorkerOffCores(uint64_t /*avoid_mask*/) {}
double BackgroundThreadsCpuMs(int* count) {
	if (count != nullptr) *count = 0;
	return 0.0;
}
double CurrentThreadCpuMs() {
	return 0.0;
}
double ProcessCpuMs() {
	return 0.0;
}

void SetThreadNormalPriority(uint32_t /*thread_id*/, bool /*normal*/) {}

void SleepUntilPrecise(int64_t deadline_ns) {
	using clock = std::chrono::steady_clock;
	const auto deadline = clock::time_point(std::chrono::duration_cast<clock::duration>(std::chrono::nanoseconds(deadline_ns)));
	const auto coarse   = deadline - std::chrono::microseconds(500);
	if (clock::now() < coarse) std::this_thread::sleep_until(coarse);
	while (clock::now() < deadline) {}
}

void* MonitorHandle(void* /*window*/) {
	return nullptr;
}

int DisplayRefreshHz(void* /*window*/) {
	return 0;
}

uint32_t DisplayHeight(void* /*window*/) {
	return 0;
}

uint32_t DisplayWidth(void* /*window*/) {
	return 0;
}

bool StartDisplayVblanks(void* /*window*/) {
	return false;
}

bool WaitDisplayVblank(uint64_t& /*seen*/, uint32_t /*timeout_us*/) {
	return false;
}

// Handles are the file descriptor + 1 (0: none).
uint64_t OpenScratchFile() {
	const char* directory = std::getenv("TMPDIR");
	std::string path      = std::string(directory != nullptr && *directory != '\0' ? directory : "/tmp") + "/kyty-XXXXXX";
	const int   fd        = mkstemp(path.data());
	if (fd < 0) return 0;
	(void)unlink(path.c_str());
	return static_cast<uint64_t>(fd) + 1;
}

bool WriteScratchFile(uint64_t file, uint64_t offset, const void* data, size_t size) {
	for (const auto* bytes = static_cast<const uint8_t*>(data); file != 0 && size != 0;) {
		const auto done = pwrite(static_cast<int>(file - 1), bytes, size, static_cast<off_t>(offset));
		if (done <= 0) return false;
		bytes += done;
		offset += static_cast<uint64_t>(done);
		size -= static_cast<size_t>(done);
	}
	return file != 0;
}

bool ReadScratchFile(uint64_t file, uint64_t offset, void* data, size_t size) {
	for (auto* bytes = static_cast<uint8_t*>(data); file != 0 && size != 0;) {
		const auto done = pread(static_cast<int>(file - 1), bytes, size, static_cast<off_t>(offset));
		if (done <= 0) return false;
		bytes += done;
		offset += static_cast<uint64_t>(done);
		size -= static_cast<size_t>(done);
	}
	return file != 0;
}

void CloseScratchFile(uint64_t file) {
	if (file != 0) close(static_cast<int>(file - 1));
}

uint64_t OpenFileForReading(const char* path) {
	const int fd = open(path, O_RDONLY | O_CLOEXEC);
	return fd < 0 ? 0 : static_cast<uint64_t>(fd) + 1;
}

uint64_t OpenWriteThroughFile(const char* path) {
	const int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_DSYNC | O_CLOEXEC, 0644);
	return fd < 0 ? 0 : static_cast<uint64_t>(fd) + 1;
}

bool FlushWrittenFile(uint64_t file) {
	return file != 0 && fsync(static_cast<int>(file - 1)) == 0;
}

SystemMemory SystemMemoryStatus() {
	SystemMemory memory;
	memory.available = AvailablePhysicalMemory();
	return memory;
}

bool WriteHeapHistogram(const char*) {
	return false;
}

bool StartAllocTrace(const char*) {
	return false;
}

bool WriteAllocTrace(const char*) {
	return false;
}

CommitUse SystemCommit() {
	return {};
}

MemoryUse ProcessMemory() {
	// statm: total, resident, shared pages; private resident = resident - shared.
	MemoryUse use;
	if (FILE* file = std::fopen("/proc/self/statm", "r"); file != nullptr) {
		unsigned long long total = 0, resident = 0, shared = 0;
		if (std::fscanf(file, "%llu %llu %llu", &total, &resident, &shared) == 3) {
			const auto page   = static_cast<uint64_t>(sysconf(_SC_PAGESIZE));
			use.working_set   = resident * page;
			use.private_bytes = (resident - std::min(resident, shared)) * page;
		}
		std::fclose(file);
	}
	return use;
}

void StartWorkingSetTrim() {}
void KeepResident() {}
bool TrimWorkingSetTo(uint64_t, uint64_t) { return false; }
void ResidentSettle(uint64_t, uint32_t, int64_t) {}
void StartMemoryBreakdown() {}
void SetSimulationBallast(uint64_t) {}
void SetRamBallast(uint64_t) {}
uint64_t RamBallastBytes() { return 0; }
void RegisterRamBallastBlock(uint64_t) {}
void UnregisterRamBallastBlock(uint64_t) {}
bool IsRamBallast(uint64_t) { return false; }
bool SetWorkingSetLimits(uint64_t, uint64_t, uint32_t) { return false; }
void SimRamInstall(uint64_t, uint64_t) {}
uint64_t SimRamCap() { return 0; }
uint64_t SimRamHardMin() { return 0; }
bool SimRamReapply() { return false; }
uint64_t SimulationBallast() { return 0; }
bool MemoryTagsEnabled() { return false; }
void MemoryTagAdd(int, int64_t, int64_t) {}
void SetTrimRunner(void (*)(void (*)())) {}
void RunTrimQuiet(void (*call)()) {
	call();
}

uint64_t PhysicalMemory() {
	if (const char* simulate = std::getenv("KYTY_SIMULATE_RAM_MB"); simulate != nullptr && *simulate != '\0')
		return std::strtoull(simulate, nullptr, 10) << 20u;
	const long pages = sysconf(_SC_PHYS_PAGES);
	const long size  = sysconf(_SC_PAGESIZE);
	return pages > 0 && size > 0 ? static_cast<uint64_t>(pages) * static_cast<uint64_t>(size) : 0;
}

void LogAddressSpace(const char* /*label*/, uint64_t /*begin*/, uint64_t /*end*/) {}

uint64_t AvailablePhysicalMemory() {
	uint64_t available = 0;
	if (FILE* file = std::fopen("/proc/meminfo", "r")) {
		char line[256];
		while (std::fgets(line, sizeof(line), file) != nullptr) {
			unsigned long long kib = 0;
			if (std::sscanf(line, "MemAvailable: %llu kB", &kib) == 1) {
				available = static_cast<uint64_t>(kib) << 10u;
				break;
			}
		}
		std::fclose(file);
	}
	return available;
}

bool OpenVideoMemoryAdapter(const uint8_t* /*luid*/) {
	return false;
}

bool QueryVideoMemory(uint64_t* /*usage*/, uint64_t* /*budget*/) {
	return false;
}

bool QuerySharedGpuMemory(uint64_t* /*usage*/) {
	return false;
}

bool QueryAdapterDedicatedUsage(uint64_t* /*all*/, uint64_t* /*others*/) {
	return false;
}

bool IsNvidiaSigned(const std::wstring& /*path*/) {
	return false;
}

#endif

size_t ReadableBytes(const void* address, size_t size) noexcept {
#if defined(_WIN32)
	MEMORY_BASIC_INFORMATION info {};
	if (VirtualQuery(address, &info, sizeof(info)) == 0 || info.State != MEM_COMMIT || info.Protect == 0 ||
	    (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0)
		return 0;
	const auto end = reinterpret_cast<const uint8_t*>(info.BaseAddress) + info.RegionSize;
	return std::min<size_t>(size, static_cast<size_t>(end - static_cast<const uint8_t*>(address)));
#else
	return size;
#endif
}
} // namespace LocalPlatform

#if defined(_WIN32)
// C++ new of 1 MiB or more, tracked by caller for the breakdown (LocalPlatform::MemoryTagAdd): its own pages, as the
// heap gives a block that big anyway (a VirtualAlloc per block); delete tells such a block by its 64 KiB alignment
// and the table. The aligned forms are left to the runtime.
#include <intrin.h>
#include <new>
#include "local/ram-dueno.h" // (ram-diag)
#include "local/monton-censo.h" // (monton-censo: new/delete sampled by caller, KYTY_RAM_DIAG=1 / KYTY_MONTON_CENSO=1)
namespace LocalPlatform {
void* LargeNewAllocate(size_t size, void* caller);
bool  LargeNewFree(void* memory);
} // namespace LocalPlatform

// (ram4) KYTY_MEMORY_TAGS_MIN_KB=<n> (with KYTY_MEMORY_TAGS=1; default 1024, at least 16): the smallest C++ new recorded
// by caller. The C++ heap is the emulator's largest private memory (the "Heaps:" line) and blocks of 1 MiB or more are a
// small part of it; 64 names the callers of most of it (the table holds 32768 live blocks; the lines still say
// "new>=1MiB").
static size_t KytyNewTagBytes() {
	static const size_t bytes = [] {
		size_t      kib  = 1024;
		const char* text = std::getenv("KYTY_MEMORY_TAGS_MIN_KB");
		if (text != nullptr && text[0] != '\0') {
			const unsigned long long asked = std::strtoull(text, nullptr, 10);
			if (asked >= 16 && asked <= 1024) kib = static_cast<size_t>(asked);
		}
		return kib << 10u;
	}();
	return bytes;
}

static void* KytyNew(size_t size, void* caller, bool nothrow) {
	if (size >= (size_t {16} << 10u) && LocalPlatform::MemoryTagsEnabled() && size >= KytyNewTagBytes()) {
		if (void* memory = LocalPlatform::LargeNewAllocate(size, caller); memory != nullptr) {
			MontonCenso::OnNew(memory, size, caller); // (monton-censo)
			return memory;
		}
	}
	for (;;) {
		if (void* memory = std::malloc(size != 0 ? size : 1); memory != nullptr) {
			// (ram-diag) A block of 1 MiB or more noted with its caller, always (lock-free ring, ram-dueno.h: one atomic
			// add and four stores, only for these rare big blocks), so the ones made at start are named too.
			if (size >= (size_t {1} << 20u))
				RamDueno::AddNew(reinterpret_cast<uint64_t>(memory), size, reinterpret_cast<uint64_t>(caller));
			MontonCenso::OnNew(memory, size, caller); // (monton-censo: off, one relaxed load)
			return memory;
		}
		std::new_handler handler = std::get_new_handler();
		if (handler == nullptr) {
			if (nothrow) return nullptr;
			throw std::bad_alloc();
		}
		handler();
	}
}
static void KytyDelete(void* memory) {
	if (memory == nullptr) return;
	MontonCenso::OnDelete(memory); // (monton-censo: off, one relaxed load)
	if (LocalPlatform::MemoryTagsEnabled()) (void)LocalPlatform::LargeNewFree(memory);
	std::free(memory);
}

void* operator new(size_t size) { return KytyNew(size, _ReturnAddress(), false); }
void* operator new[](size_t size) { return KytyNew(size, _ReturnAddress(), false); }
void* operator new(size_t size, const std::nothrow_t&) noexcept {
	try {
		return KytyNew(size, _ReturnAddress(), true);
	} catch (...) {
		return nullptr;
	}
}
void* operator new[](size_t size, const std::nothrow_t&) noexcept {
	try {
		return KytyNew(size, _ReturnAddress(), true);
	} catch (...) {
		return nullptr;
	}
}
void operator delete(void* memory) noexcept { KytyDelete(memory); }
void operator delete[](void* memory) noexcept { KytyDelete(memory); }
void operator delete(void* memory, size_t) noexcept { KytyDelete(memory); }
void operator delete[](void* memory, size_t) noexcept { KytyDelete(memory); }
void operator delete(void* memory, const std::nothrow_t&) noexcept { KytyDelete(memory); }
void operator delete[](void* memory, const std::nothrow_t&) noexcept { KytyDelete(memory); }
#endif

// --- Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): CoreCounts y ReleaseRenderCore para el weave. ---
namespace LocalPlatform {
namespace {
struct WeaveCore {
	uint64_t cpus;
	uint32_t efficiency;
};
std::vector<WeaveCore> WeaveMachineCores(uint64_t& allowed) {
	std::vector<WeaveCore> cores;
	allowed = 0;
#if defined(_WIN32)
	DWORD length = 0;
	(void)GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &length);
	std::vector<uint8_t> buffer(length);
	if (length != 0 && GetLogicalProcessorInformationEx(
	                       RelationProcessorCore,
	                       reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buffer.data()), &length) != 0)
		for (DWORD offset = 0; offset < length;) {
			const auto* info = reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buffer.data() + offset);
			if (info->Relationship == RelationProcessorCore)
				for (WORD group = 0; group < info->Processor.GroupCount; ++group)
					if (const auto& mask = info->Processor.GroupMask[group]; mask.Group == 0 && mask.Mask != 0)
						cores.push_back({static_cast<uint64_t>(mask.Mask), info->Processor.EfficiencyClass});
			offset += info->Size;
		}
	DWORD_PTR process = 0, system = 0;
	if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system) != 0) {
		allowed = static_cast<uint64_t>(process);
	} else {
		for (const auto& core: cores)
			allowed |= core.cpus;
	}
#else
	const uint32_t n = std::min<uint32_t>(64, std::max(1u, std::thread::hardware_concurrency()));
	for (uint32_t c = 0; c < n; ++c) {
		cores.push_back({uint64_t {1} << c, 0});
		allowed |= uint64_t {1} << c;
	}
#endif
	return cores;
}
} // namespace

void CoreCounts(uint32_t& performance_cores, uint32_t& performance_logical, uint32_t& logical) {
	uint64_t   allowed = 0;
	const auto cores   = WeaveMachineCores(allowed);
	uint32_t   fastest = 0;
	for (const auto& core: cores)
		if ((core.cpus & allowed) != 0) fastest = std::max(fastest, core.efficiency);
	performance_cores = performance_logical = logical = 0;
	if (cores.empty()) return;
	for (const auto& core: cores)
		if ((core.cpus & allowed) != 0 && core.efficiency == fastest) {
			++performance_cores;
			performance_logical += static_cast<uint32_t>(std::popcount(core.cpus & allowed));
		}
	logical = static_cast<uint32_t>(std::popcount(allowed));
}

// Nuestro fork no reserva el núcleo del render por defecto (su KeepRenderCoreAlone): nada que soltar.
void ReleaseRenderCore() {}
} // namespace LocalPlatform
