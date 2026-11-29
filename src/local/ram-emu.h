#pragma once
// (ram-emu) The "[ram-emu]" line, every 5 s (Windows; KYTY_RAM_EMU=0 turns it off): the process's private memory in RAM
// split into the GAME's (committed pages inside the guest's reserved ranges, kernel/memoryAddressSpace.inc m_owned) and
// the EMULATOR's own (every other committed private page: C++ heap, large malloc/new blocks, Vulkan driver memory, JIT,
// stacks, rings), the emulator's part by consumer, and its largest allocations with their growth since the last line.
// Why: the "[ram16]" line's "emulador: privado en RAM" is the whole process (game included); this tells how much of it is
// the emulator's and where, so a cut is decided with data. Cost: one VirtualQuery walk and K32QueryWorkingSetEx (the
// emulator's pages one sample per 64 KiB, the game's one per MiB), on its own lowest-priority thread, read-only.
#include <windows.h>
#include "ram-dueno.h"
#include "cmd-mem.h"
#include "pipe-commit.h"
#include "local-platform.h" // (sim-ram3: IsRamBallast)
#include <psapi.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Libs::LibKernel::Memory {
size_t RamEmuGuestRanges(uint64_t* out, size_t max_pairs); // (memory.cpp)
}
namespace Libs::Graphics {
bool RamLineVulkan(uint64_t* video_blocks, uint64_t* system_blocks, uint64_t* ballast); // (vma.cpp)
}

namespace RamEmu {

inline bool On() {
	static const bool on = [] {
		// (parada-ram-emu, 11-29) OFF by default (=1 on). Logs 20261129-214451-775 and 203947-818 (8 CPUs simulated): the
		// game stopped 4.6-6.9 s eight times (SLOW Frame 5112 / 6926 / 5930 / 5428 / 6874 / 5179 / 5726 / 4634 ms: the
		// render waiting for the upload worker, the game's submit thread's faults at 1.3-1.7 ms each) and every stop ended
		// just before this line printed (55-65 log lines). This walk (VirtualQuery over the whole address space and
		// K32QueryWorkingSetEx of ~250000 samples) ran at THREAD_PRIORITY_LOWEST: on CPUs the game keeps busy it was
		// preempted inside the memory manager, every VirtualProtect / page fault of the process waited behind it, and only
		// Windows' starvation boost (~4 s) let it finish. A diagnostic: off; on, at normal priority (below).
		const char* v = std::getenv("KYTY_RAM_EMU");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

struct Sample {
	uint64_t address, weight;
	uint32_t slot; // index into the allocations
};

inline void Line(std::unordered_map<uint64_t, uint64_t>* last_ram) {
	const auto t0 = std::chrono::steady_clock::now();
	static uint64_t guest[2 * 4096];
	const size_t    guest_n = Libs::LibKernel::Memory::RamEmuGuestRanges(guest, 4096);
	if (guest_n == 0) return;
	std::vector<std::pair<uint64_t, uint64_t>> owned;
	owned.reserve(guest_n);
	for (size_t i = 0; i < guest_n; i++) owned.emplace_back(guest[2 * i], guest[2 * i] + guest[2 * i + 1]);
	std::sort(owned.begin(), owned.end());
	const auto is_guest = [&](uint64_t a) {
		auto it = std::upper_bound(owned.begin(), owned.end(), std::make_pair(a, UINT64_MAX));
		if (it == owned.begin()) return false;
		--it;
		return a >= it->first && a < it->second;
	};
	std::unordered_set<uint64_t> heaps;
	{
		HANDLE list[256];
		const DWORD n = GetProcessHeaps(256, list);
		for (DWORD i = 0; i < n && i < 256; i++) heaps.insert(reinterpret_cast<uint64_t>(list[i]));
	}
	struct Alloc {
		uint64_t base = 0, commit = 0, ram = 0;
		DWORD    protect = 0;
		bool     heap = false, exec = false;
	};
	std::vector<Alloc>                     allocs;
	std::unordered_map<uint64_t, uint32_t> index;
	std::vector<Sample>                    host_samples, guest_samples;
	uint64_t                               guest_commit = 0;
	MEMORY_BASIC_INFORMATION               info {};
	for (uint64_t at = 0x10000; VirtualQuery(reinterpret_cast<void*>(at), &info, sizeof(info)) == sizeof(info);) {
		const uint64_t begin = reinterpret_cast<uint64_t>(info.BaseAddress), size = info.RegionSize;
		if (info.State == MEM_COMMIT && info.Type == MEM_PRIVATE && (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) == 0) {
			if (is_guest(begin)) {
				guest_commit += size;
				for (uint64_t s = begin; s < begin + size && guest_samples.size() < (size_t {1} << 18u); s += uint64_t {1} << 20u)
					guest_samples.push_back({s, std::min<uint64_t>(uint64_t {1} << 20u, begin + size - s), 0});
			} else {
				const uint64_t base = reinterpret_cast<uint64_t>(info.AllocationBase);
				if (LocalPlatform::IsRamBallast(base)) goto next_region; // (sim-ram3: the test's ballast)
				auto [it, fresh]    = index.try_emplace(base, static_cast<uint32_t>(allocs.size()));
				if (fresh) {
					Alloc a;
					a.base    = base;
					a.protect = info.AllocationProtect;
					if (heaps.count(base) != 0) a.heap = true;
					else if (begin == base && info.Protect == PAGE_READWRITE && size >= 0x1000) {
						// (an NT heap's further segment: header signature 0xFFEEFFEE at +0x10, as local-platform.cpp ram4)
						uint8_t head[0x18] {};
						SIZE_T  got = 0;
						uint32_t sig = 0;
						if (ReadProcessMemory(GetCurrentProcess(), info.BaseAddress, head, sizeof(head), &got) != 0 && got == sizeof(head)) {
							std::memcpy(&sig, head + 0x10, sizeof(sig));
							a.heap = sig == 0xFFEEFFEEu;
						}
					}
					allocs.push_back(a);
				}
				Alloc& a = allocs[it->second];
				a.commit += size;
				if ((info.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE)) != 0) a.exec = true;
				for (uint64_t s = begin; s < begin + size && host_samples.size() < (size_t {1} << 19u); s += 0x10000)
					host_samples.push_back({s, std::min<uint64_t>(0x10000, begin + size - s), it->second});
			}
		}
	next_region: // (sim-ram3)
		const uint64_t next = begin + size;
		if (next <= at) break;
		at = next;
	}
	std::vector<PSAPI_WORKING_SET_EX_INFORMATION> e(4096);
	uint64_t                                      guest_ram = 0;
	const auto query = [&](std::vector<Sample>& samples, bool host) {
		for (size_t at = 0; at < samples.size(); at += e.size()) {
			const size_t n = std::min(e.size(), samples.size() - at);
			for (size_t i = 0; i < n; i++) {
				e[i]                = {};
				e[i].VirtualAddress = reinterpret_cast<PVOID>(samples[at + i].address);
			}
			if (K32QueryWorkingSetEx(GetCurrentProcess(), e.data(), static_cast<DWORD>(n * sizeof(e[0]))) == 0) return false;
			for (size_t i = 0; i < n; i++)
				if ((e[i].VirtualAttributes.Flags & 1u) != 0) {
					if (host) allocs[samples[at + i].slot].ram += samples[at + i].weight;
					else guest_ram += samples[at + i].weight;
				}
			SwitchToThread();
		}
		return true;
	};
	if (!query(host_samples, true) || !query(guest_samples, false)) return;
	uint64_t host_ram = 0, host_commit = 0, heap_ram = 0, exec_ram = 0, small_ram = 0, mid_ram = 0, big_ram = 0;
	uint64_t small_n = 0, mid_n = 0, big_n = 0, small_c = 0, mid_c = 0, big_c = 0, heap_c = 0, exec_c = 0;
	for (const auto& a: allocs) {
		host_ram += a.ram;
		host_commit += a.commit;
		if (a.heap) heap_ram += a.ram, heap_c += a.commit;
		else if (a.exec) exec_ram += a.ram, exec_c += a.commit;
		else if (a.commit < (uint64_t {1} << 20u)) small_ram += a.ram, small_n++, small_c += a.commit;
		else if (a.commit < (uint64_t {64} << 20u)) mid_ram += a.ram, mid_n++, mid_c += a.commit;
		else big_ram += a.ram, big_n++, big_c += a.commit;
	}
	uint64_t vk_video = 0, vk_system = 0, ballast = 0;
	(void)Libs::Graphics::RamLineVulkan(&vk_video, &vk_system, &ballast);
	std::vector<uint32_t> top(allocs.size());
	for (uint32_t i = 0; i < top.size(); i++) top[i] = i;
	const size_t k = std::min<size_t>(8, top.size());
	std::partial_sort(top.begin(), top.begin() + static_cast<std::ptrdiff_t>(k), top.end(),
	                  [&](uint32_t x, uint32_t y) { return allocs[x].ram > allocs[y].ram; });
	constexpr double MiB = 1024.0 * 1024.0;
	char             text[2400];
	int              used = std::snprintf(
        text, sizeof(text),
        "[ram-emu] 5 s, MiB en RAM (commit): juego %.0f (%.0f) | EMULADOR %.0f (%.0f) = monton C++ %.0f + codigo JIT/ejecutable %.0f "
        "+ bloques <1 MiB %.0f (%llu) + 1-64 MiB %.0f (%llu) + >=64 MiB %.0f (%llu); Vulkan en RAM del sistema (VMA) %.0f; mayores "
        "(base=RAM/commit, +crecido desde la linea anterior):",
        guest_ram / MiB, guest_commit / MiB, host_ram / MiB, host_commit / MiB, heap_ram / MiB, exec_ram / MiB, small_ram / MiB,
        static_cast<unsigned long long>(small_n), mid_ram / MiB, static_cast<unsigned long long>(mid_n), big_ram / MiB,
        static_cast<unsigned long long>(big_n), vk_system / MiB);
	std::unordered_map<uint64_t, uint64_t> now;
	for (size_t i = 0; i < allocs.size(); i++)
		if (allocs[i].ram >= (uint64_t {16} << 20u)) now[allocs[i].base] = allocs[i].ram;
	for (size_t i = 0; i < k && used > 0 && used < static_cast<int>(sizeof(text)) - 96; i++) {
		const Alloc&   a    = allocs[top[i]];
		const auto     prev = last_ram->find(a.base);
		const long long d   = prev == last_ram->end() ? 0 : (static_cast<long long>(a.ram) - static_cast<long long>(prev->second)) / (1 << 20);
		const char* owner = a.heap ? "monton" : a.exec ? "exec" : RamDueno::Find(a.base);
		used += std::snprintf(text + used, sizeof(text) - used, " 0x%llx=%.0f/%.0f[%s]%s%+lld", static_cast<unsigned long long>(a.base),
		                      a.ram / MiB, a.commit / MiB, owner != nullptr ? owner : "desconocido (driver?)",
		                      prev == last_ram->end() ? "(nuevo)" : "", d);
	}
	last_ram->swap(now);
	std::printf("%s; %zu+%zu muestras, %.1f ms\n", text, host_samples.size(), guest_samples.size(),
	            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
	// (ram-commit) The emulator's commit that is NOT in RAM (what a 16 GB PC with a small page file must still back):
	// commit by class and the 8 allocations with the most of it, with owner and allocation protection. Data to decide which
	// reservation to make reserve-only / commit-on-demand (log 20261129-004150-744: EMULADOR 6.2 GB in RAM of 16.3 GB commit).
	{
		std::vector<uint32_t> idle(allocs.size());
		for (uint32_t i = 0; i < idle.size(); i++) idle[i] = i;
		const auto cold = [&](uint32_t i) { return allocs[i].commit > allocs[i].ram ? allocs[i].commit - allocs[i].ram : 0; };
		const size_t kc = std::min<size_t>(8, idle.size());
		std::partial_sort(idle.begin(), idle.begin() + static_cast<std::ptrdiff_t>(kc), idle.end(),
		                  [&](uint32_t x, uint32_t y) { return cold(x) > cold(y); });
		char c2[1600];
		int  u2 = std::snprintf(c2, sizeof(c2),
		                        "[ram-commit] EMULADOR commit %.0f MiB, fuera de RAM %.0f: monton %.0f, exec %.0f, <1 MiB %.0f, 1-64 MiB %.0f, >=64 MiB %.0f; "
		                        "mas commit sin RAM (base=sin RAM/commit[dueno] prot):",
		                        host_commit / MiB, (host_commit > host_ram ? host_commit - host_ram : 0) / MiB, heap_c / MiB, exec_c / MiB,
		                        small_c / MiB, mid_c / MiB, big_c / MiB);
		for (size_t i = 0; i < kc && u2 > 0 && u2 < static_cast<int>(sizeof(c2)) - 96; i++) {
			const Alloc& a     = allocs[idle[i]];
			const char*  owner = a.heap ? "monton" : a.exec ? "exec" : RamDueno::Find(a.base);
			u2 += std::snprintf(c2 + u2, sizeof(c2) - u2, " 0x%llx=%.0f/%.0f[%s] 0x%lx", static_cast<unsigned long long>(a.base),
			                    cold(idle[i]) / MiB, a.commit / MiB, owner != nullptr ? owner : "desconocido (driver?)",
			                    static_cast<unsigned long>(a.protect));
		}
		if (u2 > 0 && u2 < static_cast<int>(sizeof(c2)) - 96)
			u2 += std::snprintf(c2 + u2, sizeof(c2) - u2, "; command pools %lld, command buffers %lld (cola principal %lld)",
			                    static_cast<long long>(CmdMem::g_pools.load()), static_cast<long long>(CmdMem::g_buffers.load()),
			                    static_cast<long long>(CmdMem::g_main_buffers.load()));
		std::printf("%s\n", c2);
		std::printf("[pipe-commit] %s: pipelines vivos %lld, creados en %llu llamadas (%.0f ms), commit crecido dentro %.0f MiB; destruidos %llu, commit devuelto al destruirlos %.0f MiB (%.2f MiB por pipeline)\n",
		            PipeCommit::g_on.load() ? "envoltorio puesto" : "envoltorio NO puesto", static_cast<long long>(PipeCommit::g_live.load()),
		            static_cast<unsigned long long>(PipeCommit::g_calls.load()), static_cast<double>(PipeCommit::g_us.load()) / 1000.0,
		            static_cast<double>(PipeCommit::g_grown.load()) / MiB, static_cast<unsigned long long>(PipeCommit::g_destroyed.load()),
		            static_cast<double>(PipeCommit::g_freed.load()) / MiB,
		            PipeCommit::g_destroyed.load() != 0 ? static_cast<double>(PipeCommit::g_freed.load()) / MiB / static_cast<double>(PipeCommit::g_destroyed.load()) : 0.0);
		std::fflush(stdout);
	}
}

inline void Start() {
	if (!On()) return;
	static bool started = false;
	if (started) return;
	started = true;
	std::thread([] {
		SetThreadDescription(GetCurrentThread(), L"Kyty.RamEmu");
		// (parada-ram-emu) Normal, not lowest: it must not be preempted for seconds inside the memory manager.
		(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
		std::unordered_map<uint64_t, uint64_t> last;
		for (;;) {
			std::this_thread::sleep_for(std::chrono::seconds(5));
			Line(&last);
		}
	}).detach();
}

} // namespace RamEmu
