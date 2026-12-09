#include "common/systemInfo.h"

#include "common/assert.h"
#include "cpuinfo.h"

#include <chrono>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <mutex>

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
		const double rate    = last_faults != 0 && seconds > 0 ? static_cast<double>(faults - last_faults) / seconds : 0.0;
		last_faults          = faults;
		last_time            = now;
		n += std::snprintf(text + n, sizeof(text) - n,
		                   " | RAM private %" PRIu64 " MB, working set %" PRIu64 " MB (peak %" PRIu64
		                   " MB), page faults %.0f/s",
		                   static_cast<uint64_t>(pmc.PrivateUsage) / MB, static_cast<uint64_t>(pmc.WorkingSetSize) / MB,
		                   static_cast<uint64_t>(pmc.PeakWorkingSetSize) / MB, rate);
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
