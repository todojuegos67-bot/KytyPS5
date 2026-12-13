#include "common/systemInfo.h"

#include "common/assert.h"
#include "common/hostException.h"
#include "cpuinfo.h"

#include <chrono>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <algorithm>
#include <map>
#include <mutex>
#include <set>
#include <unordered_map>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef PSAPI_VERSION
#define PSAPI_VERSION 2 // GetProcessMemoryInfo from kernel32 (K32GetProcessMemoryInfo)
#endif
#include <windows.h>
#include <psapi.h>
#include <dxgi1_4.h>
#endif

namespace Common {

SystemInfo GetSystemInfo() {
	static const bool initialized = cpuinfo_initialize();
	EXIT_IF(!initialized);

	const auto* package = cpuinfo_get_package(0);
	EXIT_IF(package == nullptr);

	return {package->name};
}

namespace {
struct RamLedger {
	std::mutex                                                     mutex;
	std::unordered_map<uint64_t, std::pair<uint64_t, bool>>        device; // handle -> size, device-local
	std::map<uint64_t, std::pair<uint64_t, const char*>>           ranges; // ptr -> size, tag
};
RamLedger& Ledger() {
	static auto* ledger = new RamLedger;
	return *ledger;
}
} // namespace

void RamNoteDeviceMemory(uint64_t handle, uint64_t size, bool device_local, bool alive) {
	auto&           l = Ledger();
	std::lock_guard lock(l.mutex);
	if (alive) {
		l.device[handle] = {size, device_local};
	} else {
		l.device.erase(handle);
	}
}

void RamNoteRange(const void* ptr, uint64_t size, const char* tag, bool alive) {
	if (ptr == nullptr) {
		return;
	}
	auto&           l = Ledger();
	std::lock_guard lock(l.mutex);
	if (alive) {
		l.ranges[reinterpret_cast<uint64_t>(ptr)] = {size, tag};
	} else {
		l.ranges.erase(reinterpret_cast<uint64_t>(ptr));
	}
}

#ifdef _WIN32
namespace {
// The DXGI adapter with the most dedicated video memory (the one the game renders on), loaded once.
IDXGIAdapter3* VideoAdapter() {
	static IDXGIAdapter3* adapter = [] () -> IDXGIAdapter3* {
		HMODULE dxgi = LoadLibraryA("dxgi.dll");
		if (dxgi == nullptr) {
			return nullptr;
		}
		using CreateFactory = HRESULT(WINAPI*)(REFIID, void**);
		auto create = reinterpret_cast<CreateFactory>(reinterpret_cast<void*>(GetProcAddress(dxgi, "CreateDXGIFactory1")));
		IDXGIFactory1* factory = nullptr;
		if (create == nullptr || FAILED(create(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory)))) {
			return nullptr;
		}
		IDXGIAdapter3* best      = nullptr;
		SIZE_T         best_size = 0;
		IDXGIAdapter1* candidate = nullptr;
		for (UINT i = 0; factory->EnumAdapters1(i, &candidate) != DXGI_ERROR_NOT_FOUND; i++) {
			DXGI_ADAPTER_DESC1 desc {};
			IDXGIAdapter3*     three = nullptr;
			if (SUCCEEDED(candidate->GetDesc1(&desc)) && (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0 &&
			    desc.DedicatedVideoMemory > best_size &&
			    SUCCEEDED(candidate->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&three)))) {
				if (best != nullptr) {
					best->Release();
				}
				best      = three;
				best_size = desc.DedicatedVideoMemory;
			}
			candidate->Release();
		}
		factory->Release();
		return best;
	}();
	return adapter;
}
} // namespace

// [ram-owners]: the big (>= 16 MB) private allocations outside the guest, by owner, with how much of
// each owner is in RAM (working set, sampled every 256 KB with QueryWorkingSetEx) and not only
// committed (charged to the commit limit / page file, but no RAM until touched).
static std::string DescribeRamOwners(const std::vector<std::pair<uint64_t, uint64_t>>& allocs,
                                     const std::vector<uint64_t>&                      alloc_end,
                                     const std::vector<std::pair<uint64_t, uint64_t>>& regions,
                                     const std::vector<size_t>&                        region_of) {
	constexpr uint64_t MB     = 1024ull * 1024;
	constexpr uint64_t BIG    = 16 * MB;
	constexpr uint64_t SAMPLE = 256 * 1024;
	enum Owner : int { Tagged = 0, EchoLocal, EchoHost, Untagged, OwnerCount };
	std::vector<int>         owner(allocs.size(), -1);
	std::vector<const char*> tag(allocs.size(), nullptr);
	std::multiset<std::pair<uint64_t, bool>> device; // size, device-local
	uint64_t device_local_bytes = 0, device_host_bytes = 0;
	{
		auto&           l = Ledger();
		std::lock_guard lock(l.mutex);
		for (const auto& [h, v]: l.device) {
			device.insert(v);
			(v.second ? device_local_bytes : device_host_bytes) += v.first;
		}
		for (size_t i = 0; i < allocs.size(); i++) {
			if (allocs[i].second < BIG) {
				continue;
			}
			auto it = l.ranges.upper_bound(alloc_end[i]);
			while (it != l.ranges.begin()) {
				--it;
				if (it->first < allocs[i].first) {
					break;
				}
				if (it->first < alloc_end[i]) {
					owner[i] = Tagged;
					tag[i]   = it->second.second;
					break;
				}
			}
		}
	}
	// Pair the rest with device memory of the same size (driver rounding up to 2 MB).
	for (size_t i = 0; i < allocs.size(); i++) {
		if (allocs[i].second < BIG || owner[i] != -1) {
			continue;
		}
		const uint64_t sz    = allocs[i].second;
		bool           found = false;
		for (const bool local: {true, false}) {
			auto it = device.upper_bound({sz, local});
			while (it != device.begin()) {
				--it;
				if (sz - it->first >= 2 * MB) {
					break;
				}
				if (it->second == local) {
					owner[i] = local ? EchoLocal : EchoHost;
					device.erase(it);
					found = true;
					break;
				}
			}
			if (found) {
				break;
			}
		}
		if (!found) {
			owner[i] = Untagged;
		}
	}
	// Residency, sampled.
	std::vector<PSAPI_WORKING_SET_EX_INFORMATION> samples;
	std::vector<size_t>                           sample_alloc;
	for (size_t r = 0; r < regions.size(); r++) {
		const auto a = region_of[r];
		if (allocs[a].second < BIG) {
			continue;
		}
		for (uint64_t va = regions[r].first; va < regions[r].first + regions[r].second; va += SAMPLE) {
			PSAPI_WORKING_SET_EX_INFORMATION e {};
			e.VirtualAddress = reinterpret_cast<void*>(va);
			samples.push_back(e);
			sample_alloc.push_back(a);
		}
	}
	std::vector<uint64_t> resident(allocs.size(), 0);
	if (!samples.empty() &&
	    QueryWorkingSetEx(GetCurrentProcess(), samples.data(),
	                      static_cast<DWORD>(samples.size() * sizeof(PSAPI_WORKING_SET_EX_INFORMATION)))) {
		for (size_t k = 0; k < samples.size(); k++) {
			if (samples[k].VirtualAttributes.Valid) {
				resident[sample_alloc[k]] += SAMPLE;
			}
		}
	}
	uint64_t                         bytes[OwnerCount] {}, res[OwnerCount] {};
	size_t                           count[OwnerCount] {};
	std::map<std::string, std::pair<uint64_t, uint64_t>> by_tag;
	for (size_t i = 0; i < allocs.size(); i++) {
		if (owner[i] < 0) {
			continue;
		}
		const auto rr = std::min(resident[i], allocs[i].second);
		bytes[owner[i]] += allocs[i].second;
		res[owner[i]] += rr;
		count[owner[i]]++;
		if (owner[i] == Tagged) {
			by_tag[tag[i]].first += allocs[i].second;
			by_tag[tag[i]].second += rr;
		}
	}
	char text[640];
	std::snprintf(text, sizeof(text),
	              " | owners (MB committed/in RAM): vram-echo %zu allocs %llu/%llu (live device-local memory %llu) | "
	              "host-heap vk %zu allocs %llu/%llu (live host-visible memory %llu) | emulator-tagged %zu allocs %llu/%llu | "
	              "untagged %zu allocs %llu/%llu",
	              count[EchoLocal], static_cast<unsigned long long>(bytes[EchoLocal] / MB),
	              static_cast<unsigned long long>(res[EchoLocal] / MB),
	              static_cast<unsigned long long>(device_local_bytes / MB), count[EchoHost],
	              static_cast<unsigned long long>(bytes[EchoHost] / MB), static_cast<unsigned long long>(res[EchoHost] / MB),
	              static_cast<unsigned long long>(device_host_bytes / MB), count[Tagged],
	              static_cast<unsigned long long>(bytes[Tagged] / MB), static_cast<unsigned long long>(res[Tagged] / MB),
	              count[Untagged], static_cast<unsigned long long>(bytes[Untagged] / MB),
	              static_cast<unsigned long long>(res[Untagged] / MB));
	std::string out = text;
	for (const auto& [t, v]: by_tag) {
		out += " | " + t + " " + std::to_string(v.first / MB) + "/" + std::to_string(v.second / MB);
	}
	// The biggest untagged ones, with their RAM share: what is left to explain.
	std::vector<size_t> rest;
	for (size_t i = 0; i < allocs.size(); i++) {
		if (owner[i] == Untagged) {
			rest.push_back(i);
		}
	}
	std::sort(rest.begin(), rest.end(), [&](size_t a, size_t b) { return allocs[a].second > allocs[b].second; });
	out += " | untagged top:";
	for (size_t k = 0; k < rest.size() && k < 6; k++) {
		char item[64];
		std::snprintf(item, sizeof(item), " %llx=%llu/%llu", static_cast<unsigned long long>(allocs[rest[k]].first),
		              static_cast<unsigned long long>(allocs[rest[k]].second / MB),
		              static_cast<unsigned long long>(std::min(resident[rest[k]], allocs[rest[k]].second) / MB));
		out += item;
	}
	return out;
}

std::string DescribeHostRam(uint64_t guest_lo, uint64_t guest_hi) {
	constexpr uint64_t MB = 1024ull * 1024;
	uint64_t guest_priv = 0, host_priv = 0, mapped = 0, image = 0, host_small = 0;
	std::vector<std::pair<uint64_t, uint64_t>> allocs; // allocation base -> committed private, outside the guest
	std::vector<uint64_t>                      alloc_end;   // end of the last committed region of each
	std::vector<std::pair<uint64_t, uint64_t>> regions;     // committed private regions outside the guest
	std::vector<size_t>                        region_of;   // index into allocs
	uint64_t addr = 0x10000;
	MEMORY_BASIC_INFORMATION mbi {};
	while (VirtualQuery(reinterpret_cast<void*>(addr), &mbi, sizeof(mbi)) == sizeof(mbi)) {
		const auto base = reinterpret_cast<uint64_t>(mbi.BaseAddress);
		const auto size = static_cast<uint64_t>(mbi.RegionSize);
		if (mbi.State == MEM_COMMIT) {
			if (mbi.Type == MEM_MAPPED) {
				mapped += size;
			} else if (mbi.Type == MEM_IMAGE) {
				image += size;
			} else if (base >= guest_lo && base < guest_hi) {
				guest_priv += size;
			} else {
				host_priv += size;
				const auto ab = reinterpret_cast<uint64_t>(mbi.AllocationBase);
				if (!allocs.empty() && allocs.back().first == ab) {
					allocs.back().second += size;
					alloc_end.back() = base + size;
				} else {
					allocs.emplace_back(ab, size);
					alloc_end.push_back(base + size);
				}
				regions.emplace_back(base, size);
				region_of.push_back(allocs.size() - 1);
			}
		}
		if (base + size <= addr) {
			break;
		}
		addr = base + size;
	}
	const std::string owners = DescribeRamOwners(allocs, alloc_end, regions, region_of);
	std::sort(allocs.begin(), allocs.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
	uint64_t big = 0;
	size_t   big_n = 0;
	for (const auto& [ab, sz]: allocs) {
		if (sz >= 16 * MB) {
			big += sz;
			big_n++;
		} else {
			host_small += sz;
		}
	}
	std::string text = "host private " + std::to_string(host_priv / MB) + " MB (" + std::to_string(big_n) +
	                   " allocations >=16 MB hold " + std::to_string(big / MB) + " MB, " + std::to_string(allocs.size() - big_n) +
	                   " small hold " + std::to_string(host_small / MB) + " MB) | guest private " + std::to_string(guest_priv / MB) +
	                   " MB | mapped views " + std::to_string(mapped / MB) + " MB | images " + std::to_string(image / MB) + " MB";
	HANDLE heaps[256];
	const DWORD heap_count = GetProcessHeaps(256, heaps);
	uint64_t heap_committed = 0;
	for (DWORD i = 0; i < heap_count && i < 256; i++) {
		HEAP_SUMMARY hs {};
		hs.cb = sizeof(hs);
		if (HeapSummary(heaps[i], 0, &hs)) {
			heap_committed += hs.cbCommitted;
		}
	}
	text += " | heaps " + std::to_string(heap_count) + " committed " + std::to_string(heap_committed / MB) + " MB | top:";
	for (size_t i = 0; i < allocs.size() && i < 8; i++) {
		char item[48];
		std::snprintf(item, sizeof(item), " %llx=%llu", static_cast<unsigned long long>(allocs[i].first),
		              static_cast<unsigned long long>(allocs[i].second / MB));
		text += item;
	}
	return text + owners;
}

std::string DescribeProcessMemory() {
	constexpr uint64_t MB = 1024ull * 1024;
	char               text[512];
	int                n = 0;
	PROCESS_MEMORY_COUNTERS_EX pmc {};
	pmc.cb = sizeof(pmc);
	static std::mutex mutex;
	std::scoped_lock  lock(mutex);
	static uint64_t   last_faults = 0;
	static auto       last_time   = std::chrono::steady_clock::now();
	if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) {
		const auto   now     = std::chrono::steady_clock::now();
		const double seconds = std::chrono::duration<double>(now - last_time).count();
		const auto   faults  = static_cast<uint64_t>(pmc.PageFaultCount);
		const auto   watched = Common::HostException::TotalWriteFaults();
		static uint64_t last_watched = 0;
		const bool   first   = last_faults == 0 || seconds <= 0;
		const double rate    = first ? 0.0 : static_cast<double>(faults - last_faults) / seconds;
		const double wrate   = first ? 0.0 : static_cast<double>(watched - last_watched) / seconds;
		last_faults          = faults;
		last_watched         = watched;
		last_time            = now;
		// PageFaultCount counts every fault, soft ones included (first touch of newly committed
		// pages, working-set refaults); the write-watch faults of the buffer/texture protection are
		// the part in brackets. The first sample has no interval: "n/a", not 0/s.
		if (first) {
			n += std::snprintf(text + n, sizeof(text) - n,
			                   " | RAM private %" PRIu64 " MB, working set %" PRIu64 " MB (peak %" PRIu64
			                   " MB), page faults n/a",
			                   static_cast<uint64_t>(pmc.PrivateUsage) / MB, static_cast<uint64_t>(pmc.WorkingSetSize) / MB,
			                   static_cast<uint64_t>(pmc.PeakWorkingSetSize) / MB);
		} else {
			n += std::snprintf(text + n, sizeof(text) - n,
			                   " | RAM private %" PRIu64 " MB, working set %" PRIu64 " MB (peak %" PRIu64
			                   " MB), page faults %.0f/s (write-watch %.0f/s)",
			                   static_cast<uint64_t>(pmc.PrivateUsage) / MB, static_cast<uint64_t>(pmc.WorkingSetSize) / MB,
			                   static_cast<uint64_t>(pmc.PeakWorkingSetSize) / MB, rate, wrate);
		}
	}
	MEMORYSTATUSEX status {};
	status.dwLength = sizeof(status);
	if (GlobalMemoryStatusEx(&status) && n < static_cast<int>(sizeof(text))) {
		const uint64_t commit_limit = status.ullTotalPageFile;
		const uint64_t commit_used  = status.ullTotalPageFile - status.ullAvailPageFile;
		const bool     pressure     = status.dwMemoryLoad >= 90 || status.ullAvailPhys < 1024 * MB ||
		                      status.ullAvailPageFile < 2048 * MB;
		n += std::snprintf(text + n, sizeof(text) - n,
		                   " | system commit %" PRIu64 "/%" PRIu64 " MB, RAM free %" PRIu64 "/%" PRIu64
		                   " MB (load %lu%%), pressure %s",
		                   commit_used / MB, commit_limit / MB, static_cast<uint64_t>(status.ullAvailPhys) / MB,
		                   static_cast<uint64_t>(status.ullTotalPhys) / MB, static_cast<unsigned long>(status.dwMemoryLoad),
		                   pressure ? "YES" : "no");
	}
	if (auto* adapter = VideoAdapter(); adapter != nullptr && n < static_cast<int>(sizeof(text))) {
		DXGI_QUERY_VIDEO_MEMORY_INFO local {};
		DXGI_QUERY_VIDEO_MEMORY_INFO shared {};
		if (SUCCEEDED(adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &local)) &&
		    SUCCEEDED(adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &shared))) {
			n += std::snprintf(text + n, sizeof(text) - n,
			                   " | DXGI VRAM %" PRIu64 "/%" PRIu64 " MB, shared (system) %" PRIu64 "/%" PRIu64 " MB%s",
			                   static_cast<uint64_t>(local.CurrentUsage) / MB, static_cast<uint64_t>(local.Budget) / MB,
			                   static_cast<uint64_t>(shared.CurrentUsage) / MB, static_cast<uint64_t>(shared.Budget) / MB,
			                   local.CurrentUsage > local.Budget ? " OVER BUDGET (paging)" : "");
		}
	}
	return n > 0 ? std::string(text) : std::string();
}
#else
std::string DescribeProcessMemory() {
	return {};
}
#endif

} // namespace Common
